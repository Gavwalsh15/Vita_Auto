#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <vector>

#include "audio/audio_stream.h"
#include "carplay/core/airplay.h"
#include "carplay/core/bplist.h"

namespace carplay {

class BufferedMusic {
public:
    static constexpr uint32_t BUFFER_BYTES = core::kBufferedAudioBytes;

    BufferedMusic() : stream_("buffered") {}

    void open(uint32_t sampleRate, uint8_t channels);
    void close();
    bool active() const { return open_; }

    void push(uint32_t timestamp, const uint8_t* payload, size_t length);
    bool full() const;

    void setRate(bool hasRtpTime, uint32_t rtpTime, int rate, uint64_t nowUs, uint64_t nowNtp, core::Plist& anchor);
    void anchor(core::Plist& out) const;
    void flush(bool hasUntil, uint32_t untilTimestamp);

    void pump(uint64_t nowUs);
    void setDucked(bool ducked, uint8_t percent);

    uint32_t queuedMs() const;
    void logStats(const char* prefix) const;

private:
    struct Frame {
        uint32_t timestamp;
        std::vector<uint8_t> data;
    };

    bool position(uint64_t nowUs, uint32_t& out) const;
    void retire(uint64_t nowUs);
    void dropBefore(uint32_t timestamp);
    void restartOutput();

    audio::Stream stream_;
    std::deque<Frame> queue_;
    size_t next_ = 0; 
    size_t bytes_ = 0;
    uint32_t sampleRate_ = 44100;
    uint8_t channels_ = 2;
    bool open_ = false;
    int rate_ = 0;
    bool hasFlushUntil_ = false;
    uint32_t flushUntil_ = 0;
    bool hasAnchor_ = false;
    uint32_t anchorRtp_ = 0;
    uint64_t anchorNtp_ = 0;
    uint64_t playAtUs_ = 0;
    bool feeding_ = false;
    uint32_t feedStartTimestamp_ = 0;
    uint64_t feedStartUs_ = 0;
    uint64_t fedSamples_ = 0;
    bool ducked_ = false;
    uint8_t duckPercent_ = 100;
    uint32_t frames_ = 0, flushed_ = 0;
};

} // namespace carplay
