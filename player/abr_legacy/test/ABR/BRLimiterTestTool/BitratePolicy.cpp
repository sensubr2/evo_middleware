#include "BitratePolicy.h"

#include "HttpTestControls.h"

#include <typeinfo>
#include <cassert>

BitrateEntry::BitrateEntry(const int timeoutMs) : m_timeoutMs(timeoutMs) {
}

int BitrateEntry::getTimeoutMs() const {
    return m_timeoutMs;
}


bool AssertBufferNotEmpty::check(const int currentlySelectedBitrate, const int currentBufferLevel) {
    if (currentBufferLevel > 0) {
        m_seenBufferNotEmpty = true;
    }

    return m_seenBufferNotEmpty == false || currentBufferLevel != 0;
}

AssertBitrateBelowLimit::AssertBitrateBelowLimit(const int assertionLimit) : m_assertionLimit(assertionLimit) {
}

bool AssertBitrateBelowLimit::check(const int currentlySelectedBitrate, const int currentBufferLevel) {
    return currentlySelectedBitrate / 1000 <= m_assertionLimit;
}


AssertBitrateLowerThreshold::AssertBitrateLowerThreshold(const int assertionLimit) : m_assertionLimit(assertionLimit) {
}

bool AssertBitrateLowerThreshold::check(const int currentlySelectedBitrate, const int currentBufferLevel) {
    bool ok = true;
    if (!m_lowerThresholdMet) {
        m_lowerThresholdMet = currentlySelectedBitrate > m_assertionLimit;
    } else {
        ok = currentlySelectedBitrate > m_assertionLimit;
    }
    return ok;
}

ConstantBitrate::ConstantBitrate(const int timeoutMs, const int bitrate) : BitrateEntry(timeoutMs), m_bitrate(bitrate) {
}


long ConstantBitrate::getBitrate(const unsigned long) {
    return m_bitrate;
}

void ConstantBitrate::start() {
    LOG_MILESTONE("Constant bitrate set to " + abr::porting::lexical_cast<abr::porting::string>(m_bitrate) + "kbps.");
}

AdjustBitrate::AdjustBitrate(const int timeoutMs, const int startBitrate, const int endBitrate) :
    BitrateEntry(timeoutMs),
        m_startBitrate(startBitrate),
        m_endBitrate(endBitrate) {
}

void AdjustBitrate::start() {
    LOG_MILESTONE("Adjusting bitrate from " + abr::porting::lexical_cast<abr::porting::string>(m_startBitrate) + 
        " to " + abr::porting::lexical_cast<abr::porting::string>(m_endBitrate) + " over " + abr::porting::lexical_cast<abr::porting::string>(getTimeoutMs()) + "ms.");
}

long AdjustBitrate::getBitrate(const unsigned long currentTime) {
    if (!m_startTime) {
        m_startTime = currentTime;
    }

    unsigned long elapsedTime = currentTime - m_startTime;
    int bitrateRange = m_endBitrate - m_startBitrate;

    return m_startBitrate + (bitrateRange * static_cast<int>(elapsedTime) / static_cast<int>(getTimeoutMs()));
}

EndTest::EndTest() : BitrateEntry(0) {
}

long EndTest::getBitrate(const unsigned long) {
    return -1;
}

void BitratePolicy::add(abr::porting::shared_ptr<BitrateEntry> entry) {
    m_stages.push_back(entry);
}

void BitratePolicy::add(abr::porting::shared_ptr<PlaybackAssertion> entry) {
    m_playbackAssertions.push_back(entry);
}


void BitratePolicy::apply(const unsigned long currentTime) {
    if (m_stageStartTime == 0) {
        m_stageStartTime = currentTime;
        if (m_stages.size()) {
            m_stages[m_currentStage]->start();
        }
    }

    if (m_currentStage < m_stages.size()) {
        if (currentTime > m_stageStartTime + m_stages[m_currentStage]->getTimeoutMs()) {
            ++m_currentStage;
            m_stageStartTime = currentTime;

            if (m_currentStage < m_stages.size()) {
                m_stages[m_currentStage]->start();
            }
        }

        if (m_currentStage < m_stages.size()) {
            long newBitrate = m_stages[m_currentStage]->getBitrate(currentTime);
            if (_brLimit != newBitrate) {
                LOG_LOW("Bitrate adjusted from " + 
                    abr::porting::lexical_cast<abr::porting::string>(_brLimit) +
                    " to " + 
                    abr::porting::lexical_cast<abr::porting::string>(newBitrate));
                _brLimit = newBitrate;
            }
        }
    }
}

void BitratePolicy::checkAssertions(const int currentlySelectedBitrate, const int currentBufferLevel) {
    for (
        abr::porting::vector<abr::porting::shared_ptr<PlaybackAssertion> >::iterator i = m_playbackAssertions.begin();
        i != m_playbackAssertions.end();
        ++i) {
        if (!(*i)->check(currentlySelectedBitrate, currentBufferLevel)) {
            LOG_ERROR("Failed assertion " + typeid(**i).name());
#ifndef NDEBUG
            bool playbackAssertionFailed = false;
#endif
            assert(playbackAssertionFailed);
        }
    }
}

