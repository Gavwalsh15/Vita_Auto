#include "carplay/buffered_music.h"

#include "logger/vita_log.h"

namespace carplay {
namespace {

constexpr uint32_t SAMPLES_PER_FRAME = 1024;
constexpr uint32_t MAX_QUEUE_MS = 60000;
constexpr uint32_t LEAD_MS = 600;
constexpr uint32_t OUTPUT_BUFFER_MS = 400;
constexpr uint32_t START_LATENCY_MS = 400;
// The anchor's networkTimeSecs counts from 1970; NTP counts from 1900.
constexpr int64_t NTP_UNIX_OFFSET = 2208988800ll;

bool before(uint32_t a, uint32_t b) { return static_cast<uint32_t>(a - b) >= 0x80000000u; }

uint64_t millisToNtp(uint64_t ms) { return (ms << 32) / 1000; }

} // namespace

void BufferedMusic::open(uint32_t sampleRate, uint8_t channels)
{
    close();
    sampleRate_ = sampleRate != 0 ? sampleRate : 44100;
    channels_ = channels == 1 ? 1 : 2;
    open_ = true;
    vitaLog("carplay: buffered music stream open (%u Hz, %u channel(s))", static_cast<unsigned>(sampleRate_),
            static_cast<unsigned>(channels_));
}

void BufferedMusic::close()
{
    if (open_)
        logStats("carplay");
    restartOutput();
    queue_.clear();
    next_ = 0;
    bytes_ = 0;
    open_ = false;
    rate_ = 0;
    hasFlushUntil_ = false;
    hasAnchor_ = false;
    frames_ = flushed_ = 0;
}

void BufferedMusic::push(uint32_t timestamp, const uint8_t* payload, size_t length)
{
    if (!open_ || length == 0)
        return;
    if (hasFlushUntil_ && before(timestamp, flushUntil_)) {
        ++flushed_;
        return;
    }
    queue_.push_back(Frame{timestamp, std::vector<uint8_t>(payload, payload + length)});
    bytes_ += length;
    ++frames_;
}

bool BufferedMusic::full() const { return bytes_ >= BUFFER_BYTES || queuedMs() >= MAX_QUEUE_MS; }

uint32_t BufferedMusic::queuedMs() const
{
    return static_cast<uint32_t>(static_cast<uint64_t>(queue_.size() - next_) * SAMPLES_PER_FRAME * 1000 /
                                 sampleRate_);
}

bool BufferedMusic::position(uint64_t nowUs, uint32_t& out) const
{
    if (feeding_ && rate_ > 0) {
        const uint64_t playedMs = (nowUs - feedStartUs_) / 1000;
        out = feedStartTimestamp_ + static_cast<uint32_t>(playedMs * sampleRate_ / 1000);
        return true;
    }
    out = anchorRtp_;
    return hasAnchor_;
}

void BufferedMusic::retire(uint64_t nowUs)
{
    uint32_t now = 0;
    if (!position(nowUs, now))
        return;
    while (next_ > 0) {
        const uint32_t end = queue_.front().timestamp + SAMPLES_PER_FRAME;
        if (end != now && !before(end, now))
            break;
        bytes_ -= queue_.front().data.size();
        queue_.pop_front();
        --next_;
    }
}

void BufferedMusic::dropBefore(uint32_t timestamp)
{
    hasFlushUntil_ = true;
    flushUntil_ = timestamp;
    while (!queue_.empty() && before(queue_.front().timestamp, timestamp)) {
        bytes_ -= queue_.front().data.size();
        queue_.pop_front();
        ++flushed_;
    }
}

void BufferedMusic::restartOutput()
{
    stream_.logStats("carplay");
    stream_.reset();
    feeding_ = false;
    fedSamples_ = 0;
    next_ = 0;
}

void BufferedMusic::setRate(bool hasRtpTime, uint32_t rtpTime, int rate, uint64_t nowUs, uint64_t nowNtp,
                            core::Plist& anchor)
{
    if (!open_)
        return;
    uint32_t start = 0;
    bool known = false;
    if (rate > 0) {
        if (hasRtpTime) {
            start = rtpTime;
            known = true;
        } else {
            known = position(nowUs, start);
            if (!known && !queue_.empty()) {
                start = queue_.front().timestamp;
                known = true;
            }
        }
        restartOutput();
        if (known)
            dropBefore(start);
        anchorNtp_ = nowNtp + millisToNtp(START_LATENCY_MS);
        playAtUs_ = nowUs + START_LATENCY_MS * 1000ull;
    } else {
        known = position(nowUs, start);
        restartOutput();
        if (known)
            dropBefore(start);
        anchorNtp_ = nowNtp;
    }
    if (known) {
        anchorRtp_ = start;
        hasAnchor_ = true;
    }
    rate_ = rate > 0 ? 1 : 0;
    vitaLog("carplay: buffered music %s at %u (%u ms queued)", rate_ ? "plays" : "paused",
            static_cast<unsigned>(anchorRtp_), static_cast<unsigned>(queuedMs()));
    this->anchor(anchor);
}

void BufferedMusic::anchor(core::Plist& out) const
{
    if (!hasAnchor_)
        return;
    out = core::Plist::dict();
    out.set("rtpTime", core::Plist::integer(anchorRtp_))
        .set("networkTimeSecs", core::Plist::integer(static_cast<int64_t>(anchorNtp_ >> 32) - NTP_UNIX_OFFSET))
        .set("networkTimeFrac", core::Plist::unsigned_integer((anchorNtp_ & 0xffffffffull) << 32))
        .set("rate", core::Plist::integer(rate_));
}

void BufferedMusic::flush(bool hasUntil, uint32_t untilTimestamp)
{
    if (!open_)
        return;
    restartOutput();
    if (hasUntil) {
        dropBefore(untilTimestamp);
    } else {
        flushed_ += static_cast<uint32_t>(queue_.size());
        queue_.clear();
        bytes_ = 0;
        hasFlushUntil_ = false;
        hasAnchor_ = false;
    }
    vitaLog("carplay: buffered music flushed before %u", static_cast<unsigned>(hasUntil ? untilTimestamp : 0));
}

void BufferedMusic::pump(uint64_t nowUs)
{
    if (!open_ || rate_ == 0 || nowUs < playAtUs_)
        return;
    retire(nowUs);
    while (next_ < queue_.size()) {
        if (feeding_) {
            const int64_t fedMs = static_cast<int64_t>(fedSamples_ * 1000 / sampleRate_);
            const int64_t playedMs = static_cast<int64_t>((nowUs - feedStartUs_) / 1000);
            if (fedMs - playedMs >= static_cast<int64_t>(LEAD_MS))
                break;
        } else {
            if (!stream_.configure(audio::Encoding::AacLc, sampleRate_, channels_, OUTPUT_BUFFER_MS))
                return;
            stream_.setDucked(ducked_, duckPercent_);
            feeding_ = true;
            feedStartTimestamp_ = queue_[next_].timestamp;
            feedStartUs_ = nowUs;
            fedSamples_ = 0;
        }
        const Frame& frame = queue_[next_];
        stream_.push(frame.data.data(), frame.data.size());
        ++next_;
        fedSamples_ += SAMPLES_PER_FRAME;
    }
}

void BufferedMusic::setDucked(bool ducked, uint8_t percent)
{
    ducked_ = ducked;
    duckPercent_ = percent;
    stream_.setDucked(ducked, percent);
}

void BufferedMusic::logStats(const char* prefix) const
{
    vitaLog("%s: buffered music %u frames, %u flushed, %u ms queued", prefix, static_cast<unsigned>(frames_),
            static_cast<unsigned>(flushed_), static_cast<unsigned>(queuedMs()));
}

} // namespace carplay
