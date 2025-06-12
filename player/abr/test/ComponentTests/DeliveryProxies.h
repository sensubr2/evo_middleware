/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef DELIVERY_PROXIES
#define DELIVERY_PROXIES

#include "gtest/gtest.h"
#include "Primitive.h"
#include "ABR.h"
#include "ProxyDefinitions.h"
#include "PCR.h"

namespace abr {

    /* tracking data for chunk start */
    struct ChunkTrackData {
        ChunkTrackData(ABR_PTS_90_KHZ pts, bool isVideo, int streamID, DurationMs duration) :
            m_pts(pts), m_isVideo(isVideo), m_streamID(streamID), m_duration(duration) {}

        ABR_PTS_90_KHZ m_pts;
        bool m_isVideo;
        int m_streamID;
        DurationMs m_duration;
    };

    ::testing::AssertionResult twoPtsValuesAreInSync(ABR_PTS_90_KHZ pts1, ABR_PTS_90_KHZ pts2, DurationMs rangeInMs);

    /**
    * @brief The StartOfChunkPtsTrack class
    *
    *  Track the audio and video pts of chunks
    *
    */
    class StartOfChunkPtsTrack : public StartOfChunkProxy {
    public:
        StartOfChunkPtsTrack(int audioStreamId);

        void execute(ABR_SESSION session, const ABR_CHUNK_INFO* const chunkInfo);
        bool audioSeen(unsigned long maxWaitTimeoutMs = 0);

        ABR_PTS_90_KHZ getVideoPts(unsigned int index = 0);
        ABR_PTS_90_KHZ getLastVideoPts();

        ABR_PTS_90_KHZ getAudioPts(unsigned int index = 0);
        ABR_PTS_90_KHZ getLastAudioPts();

        int getLastVideoSegmentId();
        int getLastAudioSegmentId();

        bool checkSubtitleAndVideoPtsAndOrder(int rangeInMs, ABR_PTS_90_KHZ subtitlePts);

        bool audioAndVideoSeen(unsigned long maxWaitTimeoutMs = 0);
        bool NAudiosSeen(size_t N_Audio, unsigned long maxWaitTimeoutMs = 0);

        bool NVideosSeen(size_t N_Video, unsigned long maxWaitTimeoutMs = 0);
        bool NVideosAndMAudiosSeen(size_t N_Video, size_t M_Audio, unsigned long maxWaitTimeoutMs = 0);

        void reset();

        void setExpectedAudioStreamId(int audioStreamId);

        int numVideoChunksSeen() const;
        int numAudioChunksSeen() const;

    private:
        size_t numChunksSeen() const;
        bool audioAndVideoChunkSeen()const;

        int m_videoStreamId;
        int m_audioStreamId;

        porting::vector<ChunkTrackData> m_videoChunksSeen;
        porting::vector<ChunkTrackData> m_audioChunksSeen;

        porting::mutex m_mutex;
        porting::condition m_condition;
    };

    class StartOfChunkWaitingFor : public StartOfChunkProxy {
    public:
        StartOfChunkWaitingFor();
        void execute(ABR_SESSION session, const ABR_CHUNK_INFO* const chunkInfo);
        bool wait(int timeout, unsigned times);
    private:
        porting::condition m_cond;
        porting::mutex m_lock;
        Primitive<unsigned, 0> m_executedTimes;
        Primitive<unsigned, 10> m_times;
    };

    struct FrameTracker {

        unsigned short _audioFrameCount;
        unsigned short _videoFrameCount;
        FrameTracker() :_audioFrameCount(0), _videoFrameCount(0){}
    };

    class startOfChunkFrameCountChecker : public StartOfChunkProxy {
    public:
        startOfChunkFrameCountChecker(FrameTracker *tracker, unsigned short expectedVideoSampleNumber, unsigned short expectedAudioSampleNumber);
        void execute(ABR_SESSION session, const ABR_CHUNK_INFO* const chunkInfo);
        unsigned short getTotalFrames() const;
        void setIgnoreMissingChunk(bool bIgnoreMissingChunk){m_ignoreMissingChunk = bIgnoreMissingChunk;}
    private:
        FrameTracker *m_tracker;
        Primitive<unsigned short> m_expectedAudioFrames;
        Primitive<unsigned short> m_expectedVideoFrames;
        Primitive<bool> m_isFirstV;
        Primitive<bool> m_isFirstA;
        Primitive<bool> m_ignoreMissingChunk;
        Primitive<unsigned short> m_totalFrames;
    };

    // add handler to check render data callbacks
    class statusCheckRenderDataCatcher : public RenderDataProxy {
    public:
        void execute(ABR_SESSION session, const enum ABR_RENDER_TYPE renderType);

        bool checkRenderNotification(const enum ABR_RENDER_TYPE expected, bool fromEnd = true);
    private:
        porting::vector<ABR_RENDER_TYPE> m_renderCallbacks;
        porting::mutex m_lockRenderNotification;
    };

    /*
    * Check that data is packed-aligned (data length is divisible by 188) and that packets contain sync bytes.
    */
    class SyncByteChecker : public HandleDataProxy {
    public:
        SyncByteChecker();
        void execute(ABR_SESSION session, const char* const data, const unsigned long dataLength, const unsigned int streamInfo);
        bool dataWasSynced();
    private:
        Primitive<bool, false> m_unsyncedDataFound;

    };

    class StreamInfoFlagChecker : public HandleDataProxy
    {
    public:
#ifdef ABR_USE_STREAM_FLAGS
        virtual void execute(ABR_SESSION, const char* const, const unsigned long, unsigned int streamInfo);
#else
        virtual void execute(ABR_SESSION, const char* const, const unsigned long);
#endif
        bool seenAnyFlags();
    private:
        Primitive<bool, true> m_expectingStartFlag;
        Primitive<bool> m_seenStartFlag;
        Primitive<bool> m_seenEndFlag;
    };

    class SubtitleCatcher : public HandleAllPESProxy {
        bool seenSubtitles;

        porting::mutex m_mutex;
        porting::condition m_condition;
    public:
        SubtitleCatcher();

        bool subtitlesSeen(unsigned long maxWaitTimeoutMs = 0);
        void resetSubtitlesSeen();
#ifdef ABR_USE_STREAM_FLAGS
        void execute(ABR_SESSION session, const ABR_PES *const data, const unsigned int streamFlags);
#else
        void execute(ABR_SESSION session, const ABR_PES *const data);
#endif
        ABR_PTS_90_KHZ lastSeenSubtitlePts;
    };

    // Proxy to record first PTS value of each different Elementary Stream
    class PesCatcher : public HandleAllPESProxy {
    public:
        PesCatcher(FrameTracker *tracker = NULL);
#ifdef ABR_USE_STREAM_FLAGS
        void execute(ABR_SESSION session, const ABR_PES *const data, const unsigned int streamFlags);
#else
        void execute(ABR_SESSION session, const ABR_PES *const data);
#endif

        bool idSeen(abr_uint16_t id, ABR_PTS_90_KHZ &firstPts);
        bool waitForId(abr_uint16_t id, unsigned long timeoutMs);
        bool waitToDetectDiscontinuity(unsigned long timeoutMs);

        int getCallbackCount() const;
    private:
        porting::mutex m_mutex;
        porting::condition m_condition;
    public:
        Primitive<bool, false> m_discontinuityDetected;
        // maps between id and the first PTS. Value is inserted to the map only if the data is not null
        // we can extend it to add some other values, like first bytes of data or anything else needed for analysis
        porting::map<abr_uint16_t, ABR_PTS_90_KHZ> m_idMap;
        FrameTracker *m_frameTracker;
        Primitive<int> m_callbackCount;

    };

    class checkChunkInfo : public StreamingReadyProxy
    {
    public:
        checkChunkInfo(bool decryptSuccessful = true);
        void execute(ABR_SESSION, const ABR_CHUNK_INFO * const chunk, const int followingFlush, const int followingEcmPsiChange);
        int getFollowingFlushValue();
        int getFollowingEcmPsiChangeValue();
    private:
        bool m_decryptSuccessful;
        Primitive<int> m_followingFlush;
        Primitive<int> m_followingEcmPsiChange;
    };

    class BufferLevelStatusCatcher : public StatusCatcherProxy {
    public:
        void execute(ABR_SESSION session, const enum ABR_STATUS statusCode);

        Primitive<bool, false> bufferHasDataStatusRaised;
        Primitive<bool, false> bufferIsEmptyStatusRaised;
    };

    class HandleDemuxReadyCallbackProxy : public HandleReadyProxy {
    public:

        HandleDemuxReadyCallbackProxy();
        void execute(ABR_SESSION session, const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig);
        bool wasCalled() const;
    private:
        bool m_CallbackIsCalled;
    };


    // Struct to check if the ID3 headers are passed through the handleAllPes callback
    class ID3PesCatcher : public HandleAllPESProxy
    {
    public:
        ID3PesCatcher();
#ifdef ABR_USE_STREAM_FLAGS
        void execute(ABR_SESSION session, const ABR_PES *const data, const unsigned int streamFlags);
#else
        void execute(ABR_SESSION session, const ABR_PES *const data);
#endif

        bool waitForAllPesCallback(porting::milliseconds timeoutMs);
        bool wasCalled() const;
        bool gotID3Header() const;
    private:
        bool hasID3Header;
        bool callbackIsCalled;
        porting::mutex m_mutex;
        porting::condition m_condition;
    };



}
#endif // DELIVERY_PROXIES
