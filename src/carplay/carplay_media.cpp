#include "carplay/carplay_session_impl.h"

#include "inputs/vita_input.h"
#include "logger/vita_log.h"
#include "video/h264_annexb.h"
#include "video/video_pipeline.h"

#include <algorithm>

namespace carplay {
namespace {

// Media (stream 102) is set up with audioLatencyMs=1000 and arrives up to that far ahead in bursts.
constexpr uint32_t AUDIO_BUFFER_MS[3] = {400, 250, 1000};
constexpr uint32_t MIC_CAPTURE_RATE = 16000;
constexpr uint64_t MIC_SILENT_START_US = 500000;

} // namespace

void Session::Impl::on_config(core::VideoCodec codec, const uint8_t* record, size_t length)
{
    ++videoConfigs;
    if (codec != core::VideoCodec::H264) {
        vitaLog("carplay: video codec is not H.264; the Vita cannot decode it");
        return;
    }
    Bytes annexB;
    if (!core::avcc_to_annex_b(record, length, annexB)) {
        vitaLog("carplay: video config record is malformed");
        return;
    }
    parameterSets.assign(annexB.data(), annexB.data() + annexB.size());
    sendParameterSets = true;
    vitaLog("carplay: video config received (%u bytes of parameter sets)",
            static_cast<unsigned>(parameterSets.size()));
}

void Session::Impl::on_frame(const uint8_t* annexB, size_t length, uint64_t senderNanos)
{
    if (length == 0)
        return;
    const bool key = sendParameterSets || video::containsIdr(annexB, length);
    frameBuffer.clear();
    if (key && !parameterSets.empty())
        frameBuffer.insert(frameBuffer.end(), parameterSets.begin(), parameterSets.end());
    frameBuffer.insert(frameBuffer.end(), annexB, annexB + length);
    sendParameterSets = false;

    video::pipeline::Frame frame;
    frame.timestamp = senderNanos / 1000;
    frame.data = frameBuffer.data();
    frame.size = frameBuffer.size();
    frame.rxFirstCompletedAtUs = nowUs();
    frame.rxLastCompletedAtUs = frame.rxFirstCompletedAtUs;
    frame.parsedAtUs = frame.rxFirstCompletedAtUs;
    video::pipeline::acceptFrame(frame, videoSequence, videoFrames, "carplay");
    if (!videoLogged) {
        videoLogged = true;
        vitaLog("carplay: first video frame (%u bytes%s)", static_cast<unsigned>(length),
                key ? ", key frame" : "");
        inputs::setReady(true); // Touch starts once there is a picture to touch.
    }
}

void Session::Impl::on_audio(int streamType, uint32_t rtpTimestamp, const uint8_t* payload, size_t length)
{
    if (conn == nullptr)
        return;
    const int index = streamType == core::kStreamAltAudio ? 1
                    : streamType == core::kStreamMainHighAudio ? 2 : 0;
    const core::AudioFormatInfo format =
        conn->media.audio(core::audio_channel(streamType)).format();
    // CarPlay's PCM is big-endian.
    const audio::Encoding encoding =
        format.codec == core::AudioCodec::AacLc ? audio::Encoding::AacLc : audio::Encoding::Pcm16Be;
    const bool playable = format.codec == core::AudioCodec::Pcm || format.codec == core::AudioCodec::AacLc;
    if (!playable || !audioStreams[index].configure(encoding, format.sample_rate,
                                                    static_cast<uint8_t>(format.channels), AUDIO_BUFFER_MS[index])) {
        if (++audioUnsupported == 1)
            vitaLog("carplay: audio stream %d is %s, which the Vita does not decode yet; it stays silent",
                    streamType, format.codec == core::AudioCodec::Opus ? "Opus" : "an unknown format");
        return;
    }
    // RTP timestamps count samples. A packet not ahead of the last one is a repeat: playing it again
    // is an audible jump and pushes the queue past its cap. More than 2 s either way is a new position.
    const int32_t span = static_cast<int32_t>(format.sample_rate * 2);
    if (audioHasRtp[index]) {
        const int32_t ahead = static_cast<int32_t>(rtpTimestamp - audioLastRtp[index]);
        if (ahead <= 0 && ahead > -span) {
            ++audioRepeats;
            return;
        }
        if (ahead > span || ahead <= -span)
            ++audioJumps;
    }
    audioHasRtp[index] = true;
    audioLastRtp[index] = rtpTimestamp;
    audioStreams[index].push(payload, length);
    audioPeakMs = std::max(audioPeakMs, audioStreams[index].queuedMs());
}

void Session::Impl::on_buffered(uint32_t rtpTimestamp, const uint8_t* payload, size_t length)
{
    music.push(rtpTimestamp, payload, length);
}

void Session::Impl::buffered_control(const char* method, const core::Plist& body, core::Plist& reply)
{
    if (conn == nullptr || !music.active())
        return;
    int64_t value = 0;
    if (std::strcmp(method, "GETANCHOR") == 0) {
        music.anchor(reply);
    } else if (std::strcmp(method, "FLUSHBUFFERED") == 0) {
        const core::Plist* until = body.get("flushUntilTS");
        const bool hasUntil = until != nullptr && until->to_int(value);
        music.flush(hasUntil, static_cast<uint32_t>(value));
    } else {
        const core::Plist* rate = body.get("rate");
        int64_t rateValue = 0;
        if (rate != nullptr)
            rate->to_int(rateValue);
        const core::Plist* rtpTime = body.get("rtpTime");
        const bool hasRtpTime = rtpTime != nullptr && rtpTime->to_int(value);
        music.setRate(hasRtpTime, static_cast<uint32_t>(value), static_cast<int>(rateValue), nowUs(),
                      conn->media.clock().synced_ntp(timingNowNs()), reply);
    }
}

void Session::Impl::stopMicrophone()
{
    if (micOn)
        microphone.setEnabled(false);
    micOn = false;
    micStarted = false;
    micGeneration = 0;
    if (micSent != 0 || micFailed != 0)
        vitaLog("carplay: microphone sent %u packets (%u failed, %u frames dropped)",
                static_cast<unsigned>(micSent), static_cast<unsigned>(micFailed),
                static_cast<unsigned>(microphone.droppedFrames()));
    micSent = micFailed = 0;
}

void Session::Impl::resampleMicrophone(const int16_t* in, size_t count, uint32_t rate, uint32_t channels)
{
    const uint32_t step = (MIC_CAPTURE_RATE << 16) / rate;
    uint32_t pos = micResamplePos;
    while ((pos >> 16) < count) {
        const uint32_t i = pos >> 16;
        const int32_t a = i == 0 ? micLast : in[i - 1];
        const int32_t b = in[i];
        const int16_t sample =
            static_cast<int16_t>(a + static_cast<int32_t>((static_cast<int64_t>(b - a) * (pos & 0xffff)) >> 16));
        for (uint32_t c = 0; c < channels; ++c)
            micPcm.push_back(sample);
        pos += step;
    }
    micResamplePos = pos - (static_cast<uint32_t>(count) << 16);
    micLast = in[count - 1];
}

void Session::Impl::pumpMicrophone(uint64_t now)
{
    core::MicrophoneSender* sender = conn != nullptr ? &conn->media.microphone() : nullptr;
    if (sender == nullptr || !sender->active() || fds[UdpAudioMain] < 0 || conn->peer.s_addr == 0) {
        if (micGeneration != 0)
            stopMicrophone();
        return;
    }
    const core::AudioFormatInfo& format = sender->format();
    if (sender->generation() != micGeneration) {
        micGeneration = sender->generation();
        micSetupUs = now;
        micStarted = false;
        micPcm.clear();
        micResamplePos = 0;
        micLast = 0;
        vitaLog("carplay: phone asks for the microphone: %u Hz, %u channel(s), %u frames per packet",
                static_cast<unsigned>(format.sample_rate), static_cast<unsigned>(format.channels),
                static_cast<unsigned>(sender->frames_per_packet()));
    }
    if (!micStarted) {
        const bool downlink = conn->media.audio(core::MediaChannel::AudioMain).packets() > 0;
        if (!downlink && !(sender->starts_without_downlink() && now - micSetupUs >= MIC_SILENT_START_US))
            return;
        micStarted = true;
    }
    if (!micOn) {
        if (!microphone.setEnabled(true)) {
            if (++micFailed == 1)
                vitaLog("carplay: microphone did not start (0x%08x %s)",
                        static_cast<unsigned>(microphone.lastError()), microphone.lastErrorName());
            return;
        }
        micOn = true;
    }

    SceNetSockaddrIn to{};
    to.sin_len = sizeof(to);
    to.sin_family = SCE_NET_AF_INET;
    to.sin_port = sceNetHtons(sender->port());
    to.sin_addr = conn->peer;
    const size_t packetSamples = static_cast<size_t>(sender->frames_per_packet()) * format.channels;
    if (packetSamples == 0)
        return;
    audio::MicrophoneInput::Frame frame;
    while (microphone.pop(frame)) {
        resampleMicrophone(frame.samples.data(), frame.samples.size(), format.sample_rate, format.channels);
        size_t offset = 0;
        for (; micPcm.size() - offset >= packetSamples; offset += packetSamples) {
            if (!sender->seal(micPcm.data() + offset, micPacket)) {
                ++micFailed;
                continue;
            }
            const int sent = sceNetSendto(fds[UdpAudioMain], micPacket.data(), micPacket.size(), 0,
                                          reinterpret_cast<SceNetSockaddr*>(&to), sizeof(to));
            if (sent < 0) {
                if (++micFailed == 1)
                    vitaLog("carplay: microphone send failed 0x%08x", static_cast<unsigned>(sent));
            } else if (++micSent == 1) {
                vitaLog("carplay: microphone streaming to the phone (%u bytes per packet)",
                        static_cast<unsigned>(micPacket.size()));
            }
        }
        micPcm.erase(micPcm.begin(), micPcm.begin() + static_cast<std::ptrdiff_t>(offset));
    }
}

} // namespace carplay
