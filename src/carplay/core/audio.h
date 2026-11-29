// Ported from DiPlay's AudioStream/AudioStreamCodec (GPL-3.0). Feed/emit, no I/O.
#pragma once

#include "airplay.h"
#include "bplist.h"
#include "crypto.h"

namespace carplay::core {

constexpr size_t kRtpHeaderBytes = 12;

enum class AudioCodec { Pcm, AacLc, Opus };

struct AudioFormatInfo {
    AudioCodec codec = AudioCodec::Pcm;
    uint32_t sample_rate = 44100;
    uint32_t channels = 2;
};

AudioFormatInfo audio_format_info(uint64_t format_bits);

class AudioPacketReceiver {
public:
    explicit AudioPacketReceiver(MediaHost &sink) : sink_(sink) {}
    void reset(int stream_type, const uint8_t key[32], uint64_t format_bits);
    void feed(const uint8_t *datagram, size_t length);
    bool active() const { return active_; }
    int stream_type() const { return type_; }
    AudioFormatInfo format() const { return format_; }
    uint32_t packets() const { return packets_; }
    uint32_t rejected() const { return rejected_; }

private:
    MediaHost &sink_;
    Bytes payload_;
    uint8_t key_[32] = {};
    int type_ = 0;
    AudioFormatInfo format_;
    bool active_ = false;
    uint32_t packets_ = 0, rejected_ = 0;
};

class BufferedAudioReceiver {
public:
    explicit BufferedAudioReceiver(MediaHost &sink) : sink_(sink) {}
    ~BufferedAudioReceiver();
    void reset(const uint8_t key[32], uint64_t format_bits);
    void close();
    bool active() const { return active_; }
    AudioFormatInfo format() const { return format_; }
    bool feed(const uint8_t *data, size_t length);
    uint32_t packets() const { return packets_; }
    uint32_t rejected() const { return rejected_; }

private:
    MediaHost &sink_;
    Bytes pending_, payload_;
    uint8_t key_[32] = {};
    AudioFormatInfo format_;
    bool active_ = false;
    uint32_t packets_ = 0, rejected_ = 0;
};


class MicrophoneSender {
public:
    bool configure(const uint8_t shared_secret[32], const Plist &stream);
    void reset();
    bool active() const { return active_; }
    uint32_t generation() const { return generation_; }
    uint16_t port() const { return port_; }
    const AudioFormatInfo &format() const { return format_; }
    uint32_t frames_per_packet() const { return frames_; }
    bool starts_without_downlink() const { return !telephony_; }
    bool seal(const int16_t *samples, Bytes &packet);

private:
    Bytes body_;
    uint8_t key_[32] = {};
    AudioFormatInfo format_;
    uint32_t frames_ = 0, generation_ = 0, timestamp_ = 0;
    uint64_t nonce_ = 0;
    uint16_t port_ = 0, sequence_ = 0;
    bool telephony_ = false, active_ = false;
};

} // namespace carplay::core
