#ifndef BITRATEPOLICY_H
#define BITRATEPOLICY_H

#include "AbrCommon.h"
#include "Primitive.h"


class PlaybackAssertion {
public:
    virtual ~PlaybackAssertion() {}
    virtual bool check(const int currentlySelectedBitrate, const int currentBufferLevel) = 0;
};

class AssertBufferNotEmpty : public PlaybackAssertion {
public:
    virtual bool check(const int currentlySelectedBitrate, const int currentBufferLevel);
private:
    Primitive<bool> m_seenBufferNotEmpty;
};

class AssertBitrateBelowLimit : public PlaybackAssertion {
public:
    AssertBitrateBelowLimit(const int assertionLimit);
    virtual bool check(const int currentlySelectedBitrate, const int currentBufferLevel);
private:
    Primitive<int> m_assertionLimit;
};

class AssertBitrateLowerThreshold : public PlaybackAssertion {
public:
    AssertBitrateLowerThreshold(const int assertionLimit);
    virtual bool check(const int currentlySelectedBitrate, const int currentBufferLevel);
private:
    Primitive<int> m_assertionLimit;
    Primitive<bool> m_lowerThresholdMet;
};

class BitrateEntry {
public:
    virtual ~BitrateEntry() {}
    virtual void start() = 0;
    virtual long getBitrate(const AbsoluteTimeValue timeOffsetMs) = 0;
    DurationMs getTimeoutMs() const;
protected:
    BitrateEntry(const int timeoutMs);
private:
    const DurationMs m_timeoutMs;
};

class ConstantBitrate : public BitrateEntry {
public:
    ConstantBitrate(const int timeoutMs, const int bitrate);
    virtual void start();
    virtual long getBitrate(const AbsoluteTimeValue);
private:
    Primitive<int> m_bitrate;
};

class AdjustBitrate : public BitrateEntry {
public:
    AdjustBitrate(const int timeoutMs, const int startBitrate, const int endBitrate);
    virtual void start();
    virtual long getBitrate(const AbsoluteTimeValue);
private:
    Primitive<AbsoluteTimeValue> m_startTime;
    Primitive<int> m_startBitrate;
    Primitive<int> m_endBitrate;
};

class EndTest : public BitrateEntry {
public:
    EndTest();
    virtual void start();
    virtual long getBitrate(const AbsoluteTimeValue);
};

class BitratePolicy {
public:
    void add(abr::porting::shared_ptr<BitrateEntry> entry);
    void add(abr::porting::shared_ptr<PlaybackAssertion> entry);
    void apply(const AbsoluteTimeValue currentTime);
    void checkAssertions(const int currentlySelectedBitrate, const int currentBufferLevel);
private:
    abr::porting::vector<abr::porting::shared_ptr<BitrateEntry> > m_stages;
    Primitive<unsigned long> m_currentStage;
    Primitive<AbsoluteTimeValue> m_stageStartTime;
    abr::porting::vector<abr::porting::shared_ptr<PlaybackAssertion> > m_playbackAssertions;
};

#endif
