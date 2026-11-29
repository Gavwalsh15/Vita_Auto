#include "audio.h"

#include "common/byte_order.h"

#include "screen.h"

namespace carplay::core {

namespace {

const size_t kNonceBytes = 8;

// A 1,500-byte link MTU less the IPv6 and UDP headers.
const size_t kMaxUdpPayload = 1500 - 40 - 8;
const size_t kSealOverhead = kRtpHeaderBytes + kAeadTagBytes + kNonceBytes;

bool same_text(const char *a, const char *b) {
    for (;; ++a, ++b) {
        const char x = *a >= 'A' && *a <= 'Z' ? static_cast<char>(*a + 32) : *a;
        const char y = *b >= 'A' && *b <= 'Z' ? static_cast<char>(*b + 32) : *b;
        if (x != y) return false;
        if (x == 0) return true;
    }
}

bool plist_int(const Plist &dict, const char *key, int64_t &value) {
    const Plist *item = dict.get(key);
    return item && item->to_int(value);
}

bool records(const char *audio_type, const Plist &stream) {
    if (same_text(audio_type, "telephony") || same_text(audio_type, "speechRecognition")) return true;
    if (!same_text(audio_type, "default") && !same_text(audio_type, "compatibility")) return false;
    const Plist *input = stream.get("input");
    if (input && input->is(Plist::Type::Bool)) return input->as_bool();
    int64_t value = 0;
    if (input && input->to_int(value)) return value != 0;
    return plist_int(stream, "dataPort", value) && value > 0 && value < 65536;
}

} // namespace

AudioFormatInfo audio_format_info(uint64_t bits) {
    AudioFormatInfo info;
    if (bits & 0x70000000ull) {
        info.codec = AudioCodec::Opus;
        info.sample_rate = 48000;
        info.channels = 1;
        return info;
    }
    if (bits & (0x400000ull | 0x800000ull)) {
        info.codec = AudioCodec::AacLc;
        info.sample_rate = bits & 0x800000ull ? 48000 : 44100;
        return info;
    }

    static const struct {
        uint32_t bit, rate, channels;
    } kPcm[] = {{0x4, 8000, 1},     {0x8, 8000, 2},     {0x10, 16000, 1},   {0x20, 16000, 2},
                {0x40, 24000, 1},   {0x80, 24000, 2},   {0x100, 32000, 1},  {0x200, 32000, 2},
                {0x400, 44100, 1},  {0x800, 44100, 2},  {0x4000, 48000, 1}, {0x8000, 48000, 2}};
    for (const auto &entry : kPcm)
        if (bits == entry.bit) {
            info.sample_rate = entry.rate;
            info.channels = entry.channels;
        }
    return info;
}

void AudioPacketReceiver::reset(int stream_type, const uint8_t key[32], uint64_t format_bits) {
    memcpy(key_, key, sizeof key_);
    type_ = stream_type;
    format_ = audio_format_info(format_bits);
    active_ = true;
    packets_ = rejected_ = 0;
}

void AudioPacketReceiver::feed(const uint8_t *datagram, size_t length) {
    if (!active_ || length < kRtpHeaderBytes + kAeadTagBytes + kNonceBytes) {
        ++rejected_;
        return;
    }
    uint8_t nonce[12] = {};
    memcpy(nonce + 4, datagram + length - kNonceBytes, kNonceBytes);
    payload_.clear();
    if (!aead_open(key_, nonce, datagram + 4, kRtpHeaderBytes - 4, datagram + kRtpHeaderBytes,
                   length - kRtpHeaderBytes - kNonceBytes, payload_)) {
        ++rejected_;
        return;
    }
    ++packets_;
    sink_.on_audio(type_, common::readBe32(datagram + 4), payload_.data(), payload_.size());
}

bool MicrophoneSender::configure(const uint8_t shared_secret[32], const Plist &stream) {
    reset();
    const Plist *type = stream.get("audioType");
    const char *audio_type = type && type->is(Plist::Type::String) ? type->as_string() : "";
    int64_t value = 0;
    if (!records(audio_type, stream) || !plist_int(stream, "dataPort", value) || value <= 0 || value > 65535)
        return false;
    port_ = static_cast<uint16_t>(value);
    int64_t bits = 0;
    plist_int(stream, "audioFormat", bits);
    format_ = audio_format_info(static_cast<uint64_t>(bits));
    if (format_.codec != AudioCodec::Pcm) return false;
    if (plist_int(stream, "framesPerPacket", value) && value > 0 && value <= 4096) {
        frames_ = static_cast<uint32_t>(value);
    } else {
        for (uint32_t ms : {20u, 10u, 5u}) {
            frames_ = format_.sample_rate * ms / 1000;
            if (kSealOverhead + frames_ * format_.channels * 2 <= kMaxUdpPayload) break;
        }
    }
    int64_t connection_id = 0;
    plist_int(stream, "streamConnectionID", connection_id);
    data_stream_input_key(shared_secret, static_cast<uint64_t>(connection_id), key_);
    telephony_ = same_text(audio_type, "telephony");
    sequence_ = 0;
    timestamp_ = 0;
    nonce_ = 0;
    ++generation_;
    active_ = true;
    return true;
}

void MicrophoneSender::reset() {
    active_ = false;
    memset(key_, 0, sizeof key_);
}

bool MicrophoneSender::seal(const int16_t *samples, Bytes &packet) {
    if (!active_) return false;
    const size_t count = static_cast<size_t>(frames_) * format_.channels;
    body_.clear();
    uint8_t *pcm = body_.extend(count * 2);
    if (!pcm) return false;
    for (size_t i = 0; i < count; ++i) {
        const uint16_t sample = static_cast<uint16_t>(samples[i]);
        pcm[2 * i] = static_cast<uint8_t>(sample >> 8);
        pcm[2 * i + 1] = static_cast<uint8_t>(sample);
    }
    uint8_t header[kRtpHeaderBytes] = {0x80, static_cast<uint8_t>(kStreamMainAudio & 0x7f),
                                       static_cast<uint8_t>(sequence_ >> 8), static_cast<uint8_t>(sequence_)};
    common::writeBe32(header + 4, timestamp_);
    uint8_t nonce[12];
    nonce_counter(nonce_, nonce);
    packet.clear();
    if (!packet.append(header, sizeof header) ||
        !aead_seal(key_, nonce, header + 4, kRtpHeaderBytes - 4, body_.data(), body_.size(), packet) ||
        !packet.append(nonce + 4, kNonceBytes))
        return false;
    ++sequence_;
    timestamp_ += frames_;
    ++nonce_;
    return true;
}

BufferedAudioReceiver::~BufferedAudioReceiver() { close(); }

void BufferedAudioReceiver::reset(const uint8_t key[32], uint64_t format_bits) {
    memcpy(key_, key, sizeof key_);
    format_ = audio_format_info(format_bits);
    pending_.clear();
    active_ = true;
    packets_ = rejected_ = 0;
}

void BufferedAudioReceiver::close() {
    active_ = false;
    memset(key_, 0, sizeof key_);
    pending_.clear();
}

bool BufferedAudioReceiver::feed(const uint8_t *data, size_t length) {
    if (!active_) return true;
    if (!pending_.append(data, length)) return false;
    size_t at = 0;
    while (pending_.size() - at >= 2) {
        const uint8_t *frame = pending_.data() + at;
        const size_t size = static_cast<size_t>(frame[0]) << 8 | frame[1];
        if (size < 2 + kSealOverhead) return false;
        if (pending_.size() - at < size) break;
        const uint8_t *body = frame + 2;
        const size_t body_length = size - 2;
        uint8_t nonce[12] = {};
        memcpy(nonce + 4, body + body_length - kNonceBytes, kNonceBytes);
        payload_.clear();
        if (body[0] != 0x80 || !aead_open(key_, nonce, body + 4, kRtpHeaderBytes - 4, body + kRtpHeaderBytes,
                                          body_length - kRtpHeaderBytes - kNonceBytes, payload_)) {
            ++rejected_;
        } else {
            ++packets_;
            sink_.on_buffered(common::readBe32(body + 4), payload_.data(), payload_.size());
        }
        at += size;
    }
    if (at == 0) return true;
    Bytes rest;
    if (!rest.assign(pending_.data() + at, pending_.size() - at)) return false;
    pending_ = std::move(rest);
    return true;
}

} // namespace carplay::core
