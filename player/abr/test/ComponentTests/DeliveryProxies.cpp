#include "DeliveryProxies.h"


namespace abr {

::testing::AssertionResult twoPtsValuesAreInSync(ABR_PTS_90_KHZ pts1, ABR_PTS_90_KHZ pts2, DurationMs rangeInMs) {
    iso13818_1::PCR pcr1(pts1, 0);
    iso13818_1::PCR pcr2(pts2, 0);

    if (pcr1.isValid() && pcr2.isValid()) {
        DurationMs ptsDiffInMS = rangeInMs; // If this is not changed, the result is false
        ptsDiffInMS = abs((pcr1 - pcr2).toMilliseconds());
        if (ptsDiffInMS < rangeInMs) {
            return ::testing::AssertionSuccess() << ptsDiffInMS << "ms is < " << rangeInMs << "ms";
        }
        else {
            return ::testing::AssertionFailure() << ptsDiffInMS << "ms is >= " << rangeInMs << "ms";
        }
    }
    else {
        if (!pcr1.isValid()) {
            return ::testing::AssertionFailure() << "pts1 is invalid";
        }
        else {
            return ::testing::AssertionFailure() << "pts2 is invalid";
        }
    }
}

// -----------------------------StartOfChunkPtsTrack-----------------------------

StartOfChunkPtsTrack::StartOfChunkPtsTrack(int audioStreamId)
    : m_videoStreamId(0), m_audioStreamId(audioStreamId) {
}
void StartOfChunkPtsTrack::execute(ABR_SESSION session, const ABR_CHUNK_INFO* const chunkInfo) {
    if (chunkInfo != 0) {
        porting::mutex::scoped_lock l(m_mutex);

        // Track the pre-processing referencePts by preference
        ABR_PTS_90_KHZ ptsToAdd = chunkInfo->_info.referencePts;
        if (ptsToAdd == ABR_PTS_90_KHZ_UNDEFINED) {
            ptsToAdd = chunkInfo->_firstPTS;
        }

        if (chunkInfo->_info.streamId == m_videoStreamId) {
            m_videoChunksSeen.push_back(ChunkTrackData(ptsToAdd,
                true,
                chunkInfo->_info.streamId,
                chunkInfo->_msFromStart));
        }
        else if (chunkInfo->_info.streamId == m_audioStreamId) {
            m_audioChunksSeen.push_back(ChunkTrackData(ptsToAdd,
                false,
                chunkInfo->_info.streamId,
                chunkInfo->_msFromStart));
        }
        else {
            LOG_ERROR("Unexpected streamId = " + porting::lexical_cast<porting::string>(chunkInfo->_info.streamId));
        }
        m_condition.notify_all();
    }
}

// check if non-video chunks seen. Assumption that if it is not video it must be audio
bool StartOfChunkPtsTrack::audioSeen(unsigned long maxWaitTimeoutMs) {
    porting::mutex::scoped_lock l(m_mutex);
    return (maxWaitTimeoutMs > 0) ? m_condition.timed_wait(l, porting::milliseconds(maxWaitTimeoutMs), porting::make_until_not_empty(m_audioChunksSeen)) : !m_audioChunksSeen.empty();
}

ABR_PTS_90_KHZ StartOfChunkPtsTrack::getVideoPts(unsigned int index) {
    porting::mutex::scoped_lock l(m_mutex);
    return m_videoChunksSeen.empty() ? ABR_PTS_90_KHZ_UNDEFINED : m_videoChunksSeen[index].m_pts;
}

ABR_PTS_90_KHZ StartOfChunkPtsTrack::getLastVideoPts() {
    porting::mutex::scoped_lock l(m_mutex);
    return m_videoChunksSeen.empty() ? ABR_PTS_90_KHZ_UNDEFINED : m_videoChunksSeen.back().m_pts;
}

ABR_PTS_90_KHZ StartOfChunkPtsTrack::getAudioPts(unsigned int index) {
    porting::mutex::scoped_lock l(m_mutex);
    return m_audioChunksSeen.empty() ? ABR_PTS_90_KHZ_UNDEFINED : m_audioChunksSeen[index].m_pts;
}

ABR_PTS_90_KHZ StartOfChunkPtsTrack::getLastAudioPts() {
    porting::mutex::scoped_lock l(m_mutex);
    return m_audioChunksSeen.empty() ? ABR_PTS_90_KHZ_UNDEFINED : m_audioChunksSeen.back().m_pts;
}

int StartOfChunkPtsTrack::getLastVideoSegmentId() {
    return m_videoChunksSeen.empty() ? -1 : m_videoChunksSeen.back().m_streamID;
}

int StartOfChunkPtsTrack::getLastAudioSegmentId() {
    return m_audioChunksSeen.empty() ? -1 : m_audioChunksSeen.back().m_streamID;
}

bool StartOfChunkPtsTrack::checkSubtitleAndVideoPtsAndOrder(int rangeInMs, ABR_PTS_90_KHZ subtitlePts) {
    porting::mutex::scoped_lock l(m_mutex);
    return twoPtsValuesAreInSync(m_videoChunksSeen.back().m_pts, subtitlePts, rangeInMs);
}

bool StartOfChunkPtsTrack::audioAndVideoSeen(unsigned long maxWaitTimeoutMs) {
    porting::mutex::scoped_lock l(m_mutex);
    struct predicate : public porting::ConditionPredicate::Predicate {
        StartOfChunkPtsTrack& self;
        predicate(StartOfChunkPtsTrack& _self) :self(_self) {}
        bool operator ()() {
            return self.audioAndVideoChunkSeen();
        }
    };
    predicate p(*this);
    return (maxWaitTimeoutMs > 0) ? m_condition.timed_wait(l, porting::milliseconds(maxWaitTimeoutMs), porting::ConditionPredicate(p)) : p();
}

bool StartOfChunkPtsTrack::NAudiosSeen(size_t N_Audio, unsigned long maxWaitTimeoutMs) {
    porting::mutex::scoped_lock l(m_mutex);
    struct predicate : public porting::ConditionPredicate::Predicate {
        StartOfChunkPtsTrack& self;
        const size_t m_N_Audio;
        predicate(StartOfChunkPtsTrack& _self,const size_t _N_Audio) :self(_self),m_N_Audio(_N_Audio) {}
        bool operator ()() {
            return self.m_audioChunksSeen.size() >= m_N_Audio;
        }
    };
    predicate p(*this, N_Audio);
    return (maxWaitTimeoutMs > 0) ? m_condition.timed_wait(l, porting::milliseconds(maxWaitTimeoutMs), porting::ConditionPredicate(p)) : p();
}

bool StartOfChunkPtsTrack::NVideosSeen(size_t N_Video, unsigned long maxWaitTimeoutMs) {
    porting::mutex::scoped_lock l(m_mutex);
    struct predicate : public porting::ConditionPredicate::Predicate {
        StartOfChunkPtsTrack& self;
        const size_t m_N_Video;
        predicate(StartOfChunkPtsTrack& _self,const size_t _N_Video) :self(_self),m_N_Video(_N_Video) {}
        bool operator ()() {
            return self.m_videoChunksSeen.size() >= m_N_Video;
        }
    };
    predicate p(*this, N_Video);
    return (maxWaitTimeoutMs > 0) ? m_condition.timed_wait(l, porting::milliseconds(maxWaitTimeoutMs), porting::ConditionPredicate(p)) : p();
}

bool StartOfChunkPtsTrack::NVideosAndMAudiosSeen(size_t N_Video, size_t M_Audio, unsigned long maxWaitTimeoutMs) {
    porting::mutex::scoped_lock l(m_mutex);
    struct predicate : public porting::ConditionPredicate::Predicate {
        StartOfChunkPtsTrack& self;
        const size_t m_N_Video;
        const size_t m_M_Audio;
        predicate(StartOfChunkPtsTrack& _self,const size_t _N_Video,const size_t _M_Audio) :self(_self),m_N_Video(_N_Video),m_M_Audio(_M_Audio) {}
        bool operator ()() {
            return self.m_videoChunksSeen.size() >= m_N_Video  && self.m_audioChunksSeen.size() >= m_M_Audio;
        }
    };
    predicate p(*this, N_Video, M_Audio);
    return (maxWaitTimeoutMs > 0) ? m_condition.timed_wait(l, porting::milliseconds(maxWaitTimeoutMs), porting::ConditionPredicate(p)) : p();
}

void StartOfChunkPtsTrack::reset() {
    porting::mutex::scoped_lock l(m_mutex);
    m_videoChunksSeen.clear();
    m_audioChunksSeen.clear();
}

void StartOfChunkPtsTrack::setExpectedAudioStreamId(int audioStreamId) {
    porting::mutex::scoped_lock l(m_mutex);
    m_audioStreamId = audioStreamId;
}

int StartOfChunkPtsTrack::numVideoChunksSeen() const {
    return m_videoChunksSeen.size();
}
int StartOfChunkPtsTrack::numAudioChunksSeen() const {
    return m_audioChunksSeen.size();
}

size_t StartOfChunkPtsTrack::numChunksSeen() const {
    return m_videoChunksSeen.size() + m_audioChunksSeen.size();
}
bool StartOfChunkPtsTrack::audioAndVideoChunkSeen() const {
    return !m_videoChunksSeen.empty() && !m_audioChunksSeen.empty();
}

// -----------------------------StartOfChunkWaitingFor-----------------------------

StartOfChunkWaitingFor::StartOfChunkWaitingFor() {
}
void StartOfChunkWaitingFor::execute(ABR_SESSION session, const ABR_CHUNK_INFO* const chunkInfo) {
    porting::mutex::scoped_lock l(m_lock);
    EXPECT_TRUE(chunkInfo != NULL) << " underflow is not allowed, executed for " << m_executedTimes;
    ++m_executedTimes;
    if (m_executedTimes >= m_times || chunkInfo == NULL) {
        m_executedTimes = m_times;
        m_cond.notify_one();
    }
}
bool StartOfChunkWaitingFor::wait(int timeout, unsigned times) {
    porting::mutex::scoped_lock l(m_lock);
    m_executedTimes = 0;
    m_times = times;
    struct predicate : public porting::ConditionPredicate::Predicate {
        StartOfChunkWaitingFor& self;
        predicate(StartOfChunkWaitingFor& _self) :self(_self) {}
        bool operator ()() {
            return self.m_executedTimes >= self.m_times;
        }
    };
    predicate p(*this);
    return m_cond.timed_wait(l, porting::milliseconds(timeout), porting::ConditionPredicate(p));
}

// -----------------------------startOfChunkFrameCountChecker-----------------------------

startOfChunkFrameCountChecker::startOfChunkFrameCountChecker(FrameTracker *tracker, unsigned short expectedVideoSampleNumber, unsigned short expectedAudioSampleNumber) :
    m_tracker(tracker)
    , m_expectedAudioFrames(expectedAudioSampleNumber)
    , m_expectedVideoFrames(expectedVideoSampleNumber)
    , m_isFirstV(true)
    , m_isFirstA(true)
    , m_ignoreMissingChunk(false) {

}
void startOfChunkFrameCountChecker::execute(ABR_SESSION session, const ABR_CHUNK_INFO* const chunkInfo) {
    // Check the nubmer of trames are as expected, then reset for the next segment
    if (chunkInfo) {
        // The first start of chunk will be before we have received any segments
        if (chunkInfo->_info.streamId == 0) {
            if (m_isFirstV) {
                m_isFirstV = false;
            }
            else {
                ASSERT_EQ(m_tracker->_videoFrameCount, m_expectedVideoFrames);
                m_totalFrames += m_tracker->_videoFrameCount;
                m_tracker->_videoFrameCount = 0;
            }
        }
        else if (chunkInfo->_info.streamId == 1) {
            if (m_isFirstA) {
                m_isFirstA = false;
            }
            else {
                ASSERT_EQ(m_tracker->_audioFrameCount, m_expectedAudioFrames);
                m_totalFrames += m_tracker->_audioFrameCount;
                m_tracker->_audioFrameCount = 0;

            }
        }
    }
    else if (m_ignoreMissingChunk){
        LOG_MESSAGE("Ignoring missing chunk");
    }
    else {
        FAIL() << "Received unexpected stream id or an empty chunkInfo.";
    }
}

unsigned short startOfChunkFrameCountChecker::getTotalFrames() const {
    return m_totalFrames;
}


// -----------------------------statusCheckRenderDataCatcher-----------------------------

void statusCheckRenderDataCatcher::execute(ABR_SESSION session, const enum ABR_RENDER_TYPE renderType) {
    porting::mutex::scoped_lock l(m_lockRenderNotification);
    m_renderCallbacks.push_back(renderType);
}

bool statusCheckRenderDataCatcher::checkRenderNotification(const enum ABR_RENDER_TYPE expected, bool fromEnd) {
    bool satisfied = false;
    porting::mutex::scoped_lock l(m_lockRenderNotification);
    if (fromEnd) {
        for (porting::vector<ABR_RENDER_TYPE>::reverse_iterator it = m_renderCallbacks.rbegin(); it != m_renderCallbacks.rend(); it++) {
            if (*it == expected) {
                satisfied = true;
                // Get rid of the signalled event (and all that came before it) if we have seen it
                m_renderCallbacks.erase(m_renderCallbacks.begin(), it.base());
                break;
            }
        }
    }
    else {
        for (porting::vector<ABR_RENDER_TYPE>::iterator it = m_renderCallbacks.begin(); it != m_renderCallbacks.end(); it++) {
            if (*it == expected) {
                satisfied = true;
                // Get rid of the signalled event (and all that came before it) if we have seen it
                m_renderCallbacks.erase(it);
                break;
            }
        }
    }
    return satisfied;
}

// -----------------------------SyncByteChecker-----------------------------

SyncByteChecker::SyncByteChecker() {}

void SyncByteChecker::execute(ABR_SESSION session, const char* const data, const unsigned long dataLength, const unsigned int streamInfo) {
    if (dataLength % 188 != 0) {
        m_unsyncedDataFound = true;
    }
    else {
        for (unsigned int i = 0; i < dataLength && !m_unsyncedDataFound; i++) {
            if (i % 188 == 0) {
                if (data[i] != 'G') {
                    m_unsyncedDataFound = true;
                }
            }
        }
    }
}

bool SyncByteChecker::dataWasSynced() {
    return !m_unsyncedDataFound;
}

// -----------------------------StreamInfoFlagChecker-----------------------------

#ifdef ABR_USE_STREAM_FLAGS
void StreamInfoFlagChecker::execute(ABR_SESSION, const char* const, const unsigned long, unsigned int streamInfo) {
    if (streamInfo & ABR_STREAM_INFO_AT_START_OF_CHUNK) {
        EXPECT_TRUE(m_expectingStartFlag);
        m_seenStartFlag = true;
        m_expectingStartFlag = false;
    }
    if (streamInfo & ABR_STREAM_INFO_AT_END_OF_CHUNK) {
        EXPECT_TRUE(m_seenStartFlag);
        m_seenEndFlag = true;
        m_expectingStartFlag = true;
    }
}
#else
void StreamInfoFlagChecker::execute(ABR_SESSION, const char* const, const unsigned long) {
    // no stream flags, nothing to check
}
#endif
bool StreamInfoFlagChecker::seenAnyFlags() {
#ifdef ABR_USE_STREAM_FLAGS
    return m_seenStartFlag || m_seenEndFlag;
#else
    return true;
#endif
}

// -----------------------------SubtitleCatcher-----------------------------

SubtitleCatcher::SubtitleCatcher()
    : seenSubtitles(false)
    , lastSeenSubtitlePts(ABR_PTS_90_KHZ_UNDEFINED) {}

bool SubtitleCatcher::subtitlesSeen(unsigned long maxWaitTimeoutMs) {
    porting::mutex::scoped_lock l(m_mutex);
    return (maxWaitTimeoutMs > 0) ? m_condition.timed_wait(l, porting::milliseconds(maxWaitTimeoutMs), porting::make_until_true(seenSubtitles)) : seenSubtitles;
}

void SubtitleCatcher::resetSubtitlesSeen() {
    porting::mutex::scoped_lock l(m_mutex);
    seenSubtitles = false;
}
#ifdef ABR_USE_STREAM_FLAGS
void SubtitleCatcher::execute(ABR_SESSION session, const ABR_PES *const data, const unsigned int streamFlags)
#else
void SubtitleCatcher::execute(ABR_SESSION session, const ABR_PES *const data)
#endif
{
    ASSERT_GT(data->_id, 0x1FFF);
    porting::mutex::scoped_lock l(m_mutex);
    if (!seenSubtitles) {
        if (data->_dataCount > 0) {
            if (data->_data[0]._dataLength > 6) {
                if (strncmp("WEBVTT", reinterpret_cast<const char* const>(data->_data[0]._data), 6) == 0) {
                    seenSubtitles = true;
                    lastSeenSubtitlePts = data->_pts;
                    m_condition.notify_all();
                }
                else {
                    if (data->_data[0]._dataLength > 9) {
                        if (strncmp("WEBVTT", reinterpret_cast<const char* const>(data->_data[0]._data + 3), 6) == 0) {
                            seenSubtitles = true;
                            lastSeenSubtitlePts = data->_pts;
                            m_condition.notify_all();
                        }
                    }
                }
            }
        }
    }
}

// -----------------------------PesCatcher-----------------------------

PesCatcher::PesCatcher(FrameTracker *tracker) :
    m_frameTracker(tracker) {

}

#ifdef ABR_USE_STREAM_FLAGS
void PesCatcher::execute(ABR_SESSION session, const ABR_PES *const data, const unsigned int streamFlags)
#else
void PesCatcher::execute(ABR_SESSION session, const ABR_PES *const data)
#endif
{
    ++m_callbackCount;
    porting::mutex::scoped_lock l(m_mutex);
    if (data->_dataCount > 0) {
        if (data->_data[0]._dataLength > 0) {
            porting::map<abr_uint16_t, ABR_PTS_90_KHZ>::iterator res = m_idMap.find(data->_id);
            if (res == m_idMap.end()) {
                m_idMap.insert(porting::pair<int, ABR_PTS_90_KHZ>(data->_id, data->_pts));
                m_condition.notify_all();
            }
        }
    }
#ifdef ABR_USE_STREAM_FLAGS
    if ((streamFlags & ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY) == ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY) {
        m_discontinuityDetected = true;
    }
#endif

    //NOTE: clock provider? was in original test for using decoder clock
    if (data->_id == 0) { // Video
                         // The sample should begin with a start code
        if (data->_data->_data != NULL) {
            if (data->_data->_dataLength < 4 ||
                data->_data->_data[0] != 0x00 ||
                data->_data->_data[1] != 0x00 ||
                data->_data->_data[2] != 0x00 ||
                data->_data->_data[3] != 0x01) {

                FAIL() << "Video sample doesn't start with 00 00 00 01.";
            }

            if (m_frameTracker != NULL) {
                m_frameTracker->_videoFrameCount++;
            }
        }
    }
    else if (data->_id == 1) { // Audio
        if (data->_data->_data != NULL && m_frameTracker != NULL) { // We add an empty audio PES entry for each au, let's not count these
            m_frameTracker->_audioFrameCount++;
        }
    }
}

bool PesCatcher::idSeen(abr_uint16_t id, ABR_PTS_90_KHZ &firstPts) {
    porting::mutex::scoped_lock l(m_mutex);
    bool found = false;
    porting::map<abr_uint16_t, ABR_PTS_90_KHZ>::iterator res = m_idMap.find(id);
    if (res != m_idMap.end()) {
        found = true;
        firstPts = res->second;
    }
    return found;
}

bool PesCatcher::waitForId(abr_uint16_t id, unsigned long timeoutMs) {
    porting::mutex::scoped_lock l(m_mutex);
    struct predicate : public porting::ConditionPredicate::Predicate {
        PesCatcher& self;
        const abr_uint16_t m_id;
        predicate(PesCatcher& _self, const abr_uint16_t _id) :self(_self), m_id(_id) {}
        bool operator ()() {
            return self.m_idMap.find(m_id) != self.m_idMap.end();
        }
    };
    predicate p(*this, id);
    return m_condition.timed_wait(l, porting::milliseconds(timeoutMs), porting::ConditionPredicate(p));
}

bool PesCatcher::waitToDetectDiscontinuity(unsigned long timeoutMs) {
    porting::mutex::scoped_lock l(m_mutex);
    return m_condition.timed_wait(l, porting::milliseconds(timeoutMs), porting::make_until_true(m_discontinuityDetected));
}

int PesCatcher::getCallbackCount() const {
    return m_callbackCount;
}


// -----------------------------checkChunkInfo-----------------------------

checkChunkInfo::checkChunkInfo(bool decryptSuccessful)
    : m_decryptSuccessful(decryptSuccessful) {
}

void checkChunkInfo::execute(ABR_SESSION, const ABR_CHUNK_INFO * const chunk, const int followingFlush, const int followingEcmPsiChange) {
    ASSERT_NE(static_cast<ABR_CHUNK_INFO*>(NULL), chunk);
    if (m_decryptSuccessful) {
        EXPECT_NE(static_cast<unsigned char *>(NULL), chunk->_pat);
        EXPECT_NE(static_cast<unsigned char *>(NULL), chunk->_pmt);
    }
    else {
        EXPECT_EQ(static_cast<unsigned char *>(NULL), chunk->_pat);
        EXPECT_EQ(static_cast<unsigned char *>(NULL), chunk->_pmt);
    }
}

int checkChunkInfo::getFollowingFlushValue() {
    return m_followingFlush;
}
int checkChunkInfo::getFollowingEcmPsiChangeValue() {
    return m_followingEcmPsiChange;
}

// -----------------------------BufferLevelStatusCatcher-----------------------------

void BufferLevelStatusCatcher::execute(ABR_SESSION session, const enum ABR_STATUS statusCode) {
    if (ABR_STATUS_BUFFER_HAS_DATA == statusCode) {
        bufferHasDataStatusRaised = true;
    }
    if (ABR_STATUS_BUFFER_IS_EMPTY == statusCode) {
        bufferIsEmptyStatusRaised = true;
    }
}

// -----------------------------HandleDemuxReadyCallbackProxy-----------------------------

HandleDemuxReadyCallbackProxy::HandleDemuxReadyCallbackProxy()
    : m_CallbackIsCalled(false) {
}

void HandleDemuxReadyCallbackProxy::execute(ABR_SESSION session, const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
    m_CallbackIsCalled = true;
}

bool HandleDemuxReadyCallbackProxy::wasCalled() const {
    return m_CallbackIsCalled;
}

// -----------------------------ID3PesCatcher-----------------------------

ID3PesCatcher::ID3PesCatcher() :
    hasID3Header(false),
    callbackIsCalled(false) {}

#ifdef ABR_USE_STREAM_FLAGS
void ID3PesCatcher::execute(ABR_SESSION session, const ABR_PES *const data, const unsigned int streamFlags)
#else
void ID3PesCatcher::execute(ABR_SESSION session, const ABR_PES *const data)
#endif
{
    const unsigned char ID3[] = { 0x49, 0x44, 0x33 }; // This is {'I','D','3'}
    if (0 == memcmp((void*)&data->_data->_data[0], (void*)&ID3[0], 3)) {
        hasID3Header = true;
    }
    callbackIsCalled = true;
    m_condition.notify_all();
}

bool ID3PesCatcher::waitForAllPesCallback(porting::milliseconds timeoutMs) {
    porting::mutex::scoped_lock l(m_mutex);
    return m_condition.timed_wait(l, timeoutMs, porting::make_until_true(callbackIsCalled));
}

bool ID3PesCatcher::wasCalled() const {
    return callbackIsCalled;
}

bool ID3PesCatcher::gotID3Header() const {
    return hasID3Header;
}

}
