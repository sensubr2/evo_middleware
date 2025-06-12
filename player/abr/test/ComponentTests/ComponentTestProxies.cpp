#include "gtest/gtest.h"
#include "ComponentTestProxies.h"


#include <cmath>

#include "UtcTimeInstant.h"

#include "ITransferHandler.h"



namespace abr {

StatisticsCatcher::StatisticsCatcher() :
    m_hasAcquiredBytesCountBeenReset(false),
    m_bytesChanged(false),
    m_bufferFullnessPercentageHasGrown(false),
    m_feedbackCounter(0),
    m_attainedPlaybackSpeed(-1),
    m_newBitrateSeen(false),
    m_privateHeaderSeen(false) {

    memset(&m_previousFeedback, 0, sizeof(ABR_FEEDBACK_DETAIL));
}

void StatisticsCatcher::execute(ABR_SESSION session, const ABR_FEEDBACK_DETAIL* feedback) {
    porting::mutex::scoped_lock l2(m_lockStatistics);
    m_feedbackCounter++;

    // Clear the previous privateHeaders received
    m_customPrivateHeaders.clear();

    if (feedback->_activePlaylistUriList != NULL && feedback->_activePlaylistUriList->uri != NULL) {
        m_uri = feedback->_activePlaylistUriList->uri;

        if (feedback->_activePlaylistUriList->requestedPrivateHeaders != NULL) {
            m_customPrivateHeadersSeen.clear(); // if we get new headers, let's clear the old ones
            ABR_FEEDBACK_HEADER *header = feedback->_activePlaylistUriList->requestedPrivateHeaders;
            while (header != NULL) {
                m_customPrivateHeaders.push_back(porting::make_pair(porting::string(header->header), porting::string(header->value)));

                // Also save the headers in m_customPrivateHeadersSeen - this will not be cleared on each statistics call
                m_customPrivateHeadersSeen.push_back(porting::make_pair(porting::string(header->header), porting::string(header->value)));
                header = header->nextHeader;
                m_privateHeaderSeen = true;
            }
        }
    }

    if (m_previousFeedback._bufferFullnessPercentage == 0 && feedback->_bufferFullnessPercentage > 0) {
        m_bufferFullnessPercentageHasGrown = true;
    }

    if (m_previousFeedback._acquiredByteCount>feedback->_acquiredByteCount) {
        m_hasAcquiredBytesCountBeenReset = true;
    }

    if (m_previousFeedback._acquiredByteCount != feedback->_acquiredByteCount) {
        m_bytesChanged = true;
    }

    if (m_previousFeedback._downloadedChunkBitrate != feedback->_downloadedChunkBitrate || m_downloadedChunkBitrates.empty()) {
        m_downloadedChunkBitrates.push_back(feedback->_downloadedChunkBitrate);
        m_newBitrateSeen = true;
    }

    m_attainedPlaybackSpeed = feedback->_attainedPlaybackSpeed;

    LOG_MESSAGE("old acquired byte count = " + porting::lexical_cast<porting::string>(m_previousFeedback._acquiredByteCount) +
        " new acquired byte count = " + porting::lexical_cast<porting::string>(feedback->_acquiredByteCount));
    LOG_MESSAGE("old buffer fullness = " + porting::lexical_cast<porting::string>(m_previousFeedback._bufferFullnessPercentage) +
        ", new buffer fullness = " + porting::lexical_cast<porting::string>(feedback->_bufferFullnessPercentage));
    LOG_MESSAGE("old attained playback speed = " + porting::lexical_cast<porting::string>(m_previousFeedback._attainedPlaybackSpeed) +
        ", new attained playback speed = " + porting::lexical_cast<porting::string>(feedback->_attainedPlaybackSpeed));

    m_previousFeedback = *feedback;
    m_condStatistics.notify_all();
}

bool StatisticsCatcher::waitAcquiredBytesChange(int timeout) {
    // We do not want to set m_bytesChanged to false before we start waiting because we want to start monitoring earlier.
    porting::mutex::scoped_lock lock(m_lockStatistics);
    bool result = m_condStatistics.timed_wait(lock, porting::milliseconds(timeout), porting::make_until_true(m_bytesChanged));
    m_bytesChanged = false; // reset this now, so the next wait covers any changes since the previous wait finished
    return result;
}

bool StatisticsCatcher::waitNewBitrateSeen(int timeout) {
    porting::mutex::scoped_lock lock(m_lockStatistics);
    return m_condStatistics.timed_wait(lock, porting::milliseconds(timeout), porting::make_until_true(m_newBitrateSeen));
}

bool StatisticsCatcher::waitSeenBitrateHigherThan(BitsPerSecond br, int timeout) {

    struct predicate : public porting::ConditionPredicate::Predicate {
        StatisticsCatcher& self;
        BitsPerSecond m_br;
        predicate(StatisticsCatcher& _self, const BitsPerSecond br) :self(_self), m_br(br) {}
        bool operator ()() {
            bool seen = false;
            for (unsigned int i = 0; i < self.m_downloadedChunkBitrates.size() && !seen; i++) {
                if (self.m_downloadedChunkBitrates.at(i) > m_br) {
                    seen = true;
                }
            }
            return seen;
        }
    };
    predicate p(*this, br);
    porting::mutex::scoped_lock l(m_lockStatistics);
    return m_condStatistics.timed_wait(l, porting::milliseconds(timeout), porting::ConditionPredicate(p));
}

bool StatisticsCatcher::waitSeenSoManyBitrates(unsigned int number, int timeout) {
    struct predicate : public porting::ConditionPredicate::Predicate {
        StatisticsCatcher& self;
        unsigned int m_number;
        predicate(StatisticsCatcher& _self, const unsigned int number) :self(_self), m_number(number) {}
        bool operator ()() {
            bool seen = false;
            if (self.m_downloadedChunkBitrates.size() >= m_number) {
                seen = true;
            }
            return seen;
        }
    };
    predicate p(*this, number);
    porting::mutex::scoped_lock l(m_lockStatistics);
    return m_condStatistics.timed_wait(l, porting::milliseconds(timeout), porting::ConditionPredicate(p));
}

bool StatisticsCatcher::waitSeenThisBitrate(BitsPerSecond bitrate, int timeout) {
    struct predicate : public porting::ConditionPredicate::Predicate {
        StatisticsCatcher& self;
        BitsPerSecond m_bitrate;
        predicate(StatisticsCatcher& _self, const BitsPerSecond bitrate) :self(_self), m_bitrate(bitrate) {}
        bool operator ()() {
            bool seen = false;
            for (unsigned int i = 0; i < self.m_downloadedChunkBitrates.size(); i++) {
                if (self.m_downloadedChunkBitrates.at(i) == m_bitrate) {
                    seen = true;
                    break;
                }
            }
            return seen;
        }
    };
    predicate p(*this, bitrate);
    porting::mutex::scoped_lock l(m_lockStatistics);
    return m_condStatistics.timed_wait(l, porting::milliseconds(timeout), porting::ConditionPredicate(p));
}

porting::vector<BitsPerSecond>* StatisticsCatcher::getDownloadedChunkBitrates() {
    return &m_downloadedChunkBitrates;
}

void StatisticsCatcher::clearDownloadedChunkBitrates() {
    m_newBitrateSeen = false;
    m_downloadedChunkBitrates.clear();
}

porting::vector<porting::pair<porting::string, porting::string> >& StatisticsCatcher::getCustomPrivateHeaders() {
    return m_customPrivateHeaders;
}

porting::vector<porting::pair<porting::string, porting::string> >& StatisticsCatcher::getCustomPrivateHeadersSeen() {
    return m_customPrivateHeadersSeen;
}

void StatisticsCatcher::clearCustomPrivateHeaders() {
    m_privateHeaderSeen = false;
    m_customPrivateHeaders.clear();
}

bool StatisticsCatcher::waitNewPrivateHeaderSeen(int timeout) {
    porting::mutex::scoped_lock lock(m_lockStatistics);
    return m_condStatistics.timed_wait(lock, porting::milliseconds(timeout), porting::make_until_true(m_privateHeaderSeen));
}

// -----------------------------ComponentTestsFreeCyclicObjectData-----------------------------


void ComponentTestsFreeCyclicObjectData::execute(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY* objectData) {}



}
