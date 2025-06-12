/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef CONTENT_RETRIEVAL_PROXIES
#define CONTENT_RETRIEVAL_PROXIES

#include "ABR.h"
#include "Primitive.h"
#include "gtest/gtest.h"
#include "Frameworks/CallbackProxySingleton.h"
#include "UtcTimeInstant.h"
#include "ITransferHandler.h"
#include "RedirectionHelpers.h"
#include "HttpAsyncContentDownloadInternal.h"

namespace abr {


    class ProxyTimer : porting::noncopyable
    {
    public:
        ProxyTimer();

        /**
        * Starts timer
        */
        void start();

        /**
        * Acts as if timer was started delay milliseconds ago
        * @param delay Number of milliseconds since timer started
        */
        void simulateDelay(DurationMs delay);

        /**
        * Stops timer
        */
        void reset();

        /**
        * @returns Number of milliseconds since timer started
        */
        DurationMs elapsedMilli() const;

        /**
        * @returns Number of seconds since timer started
        */
        float elapsedSec() const;

        /**
        * @returns Number of milliseconds since timer started, excludes simulated delay
        */
        DurationMs realElapsedMilli() const;

        /**
        * @returns Number of seconds since timer started, excludes simulated delay
        */
        float realElapsedSec() const;
    private:
        mutable porting::mutex m_lockTimer;
        Primitive<unsigned long> m_mark;
        Primitive<DurationMs> m_offset;
        Primitive<bool> m_started;
    };


    class networkLossStorage {
    public:
        static networkLossStorage* instance();
        ~networkLossStorage();

        /**
        * @returns true if the network is available
        */
        bool isNetworkAvailable() const;

        void setNetworkState(bool available);

        void resetNetworkLossSeen();

        bool wasNetworkLossSeen() const;

        /**
        * @param timeout Number of milliseconds to wait for network to become unavailable
        * @returns the same as isNetworkAvailable()
        */
        bool waitForUnavailable(DurationMs timeout);

        /**
        * @param timeout Number of milliseconds to wait for network to become available
        * @returns the same as isNetworkAvailable()
        */
        bool waitForAvailable(DurationMs timeout);
    private:
        networkLossStorage() {}
        networkLossStorage(networkLossStorage &n) : m_isNetworkAvailable(n.isNetworkAvailable()) {}
        Primitive<bool, true> m_isNetworkAvailable;
        static networkLossStorage* nls;
        Primitive<bool, false> m_networkLossSeen;

        porting::condition m_conditionNetworkUnavailable;
        porting::condition m_conditionNetworkAvailable;
        mutable porting::mutex m_lockNetworkStatus;
    };

    /**
    * Waits for the global networkLossStorage::instance() to be updated with a network unavailable status
    * Standalone version of NetworkLossDownloadObjectProxy::waitForNetworkUnavailable()
    * @param timeoutSec Number of seconds to wait for the network to stop being available
    * @returns true if the network is unavailable
    */
    bool WaitForNetworkUnavailable(int timeoutSec);
    /**
    * Waits for the global networkLossStorage::instance() to be updated with a network available status
    * Standalone version of NetworkLossDownloadObjectProxy::waitForNetworkAvailable()
    * @param timeoutSec Number of seconds to wait for the network to become available
    * @returns true if the network is available
    */
    bool WaitForNetworkAvailable(int timeoutSec);

    enum DownloadResult {
        DOWNLOADED,
        NOT_DOWNLOADED
    };

    // A vector is used in order to store the successful and failed
    // downloads in order according to when the download callbacks are called.
    typedef porting::vector<porting::pair<porting::string, DownloadResult> > DetailsVector;

    /// Storage to record number of successful and failed downloads
    struct DownloadRecorderCommon {
    private:
        DetailsVector m_recordedDownloads;
        /// mutex to protect map from multiple thread accesses
        mutable porting::mutex m_mutex;
    public:

        void recordSuccess(const porting::string& url);
        void recordFailure(const porting::string& url);

        int getDownloadCount(const porting::string& url) const;
        int getSuccessCount(const porting::string& url) const;
        int getFailureCount(const porting::string& url) const;

        const DetailsVector& getDetailsVector() const;
    };


    class DownloadResponseHeaderProxy : public CallbackProxy {
    public:
        virtual int execute(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue,
            ABR_HEADER_PARSE_STATUS previousStatus = ABR_HEADER_PARSING_NOT_SUPPORTED);

        virtual ~DownloadResponseHeaderProxy();
    };

    class ResponseHeaderProxy : public DownloadResponseHeaderProxy {
    public:
        UrlRedirectionHeaderInterface &m_redirection;
        bool m_triggerIvOverride;
        porting::string m_newIv;
        Primitive<int, 0> m_counter;
        bool m_triggerDiscontinuity;
        porting::string m_discFlag;

        ResponseHeaderProxy(UrlRedirectionHeaderInterface &redirection, bool ivOverride = false, bool disc = false);

        int execute(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue,
            ABR_HEADER_PARSE_STATUS previousStatus = ABR_HEADER_PARSING_NOT_SUPPORTED);

        ~ResponseHeaderProxy();
    };

    class ComponentTestsGetResponseHeader : public DownloadResponseHeaderProxy {
    public:
        int execute(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue,
            ABR_HEADER_PARSE_STATUS previousStatus = ABR_HEADER_PARSING_NOT_SUPPORTED);

        ~ComponentTestsGetResponseHeader();
    };


    /**
    * Helper for accessing contents of a download request
    */
    class AsyncRequestDetails
    {
    public:
        AsyncRequestDetails(MemoryPoolType memoryPoolType, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetail);

        const porting::string& getUrl() const;
        abr_uint64_t getStartPosition() const;
        abr_uint64_t getRequestSize() const;
        HttpCompressionRequirement getContentEncoding() const;
        OBJECT_TYPE getObjectType() const;
        MemoryPoolType getMemoryPoolType() const;
    private:
        const porting::string m_url;
        const abr_uint64_t m_startPosition;
        const abr_uint64_t m_requestSize;
        const HttpCompressionRequirement m_contentEncoding;
        const OBJECT_TYPE m_type;
        const MemoryPoolType m_memoryPool;
    };

    /**
    * Async request callbacks from the HttpClient pass through a series of ChainedAsyncRequest structures
    * Values can be captured or filtered during this chaining process
    */
    class ChainedAsyncRequest
    {
    public:
        typedef porting::shared_ptr<ChainedAsyncRequest> Ptr;
        typedef porting::list<ChainedAsyncRequest::Ptr> PtrList;
    protected:
        /// reference to the next entry in the chain, set by cloneForNewRequest()
        Ptr m_nextInChain;
    public:
        virtual ~ChainedAsyncRequest() {}

        /**
        * Called when a Async HttpClient request is first made.
        * Constructs a copy of this object that will live for the duration of the request.
        * @param nextInList Ptr to object to store as the next entry in the chain
        * @returns new object linked to nextInList that can be used for a fresh request
        */
        virtual Ptr cloneForNewRequest(Ptr nextInList) = 0;

        /**
        * Called when Http response headers are available, default implementation calls next entry in chain
        * @param request Request details for the active request
        * @param arrivedTime Time this function was called
        * @param handle The underlying HttpClient handle
        * @param statusCode The Http Status Code
        * @return true if you want the request to continue
        */
        virtual bool responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode);
        /**
        * Called when Http data arrives, default implementation calls next entry in chain
        * @param request Request details for the active request
        * @param arrivedTime Time this function was called
        * @param handle The underlying HttpClient handle
        * @param objectData The Data from the Http response
        * @param status The HttpClient status
        */
        virtual void dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);
        /**
        * Called when Http response finishes, default implementation calls next entry in chain
        * @param request Request details for the active request
        * @param arrivedTime Time this function was called
        * @param handle The underlying HttpClient handle
        * @param reason The result of the transfer
        */
        virtual void transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason);
    };

    class OriginalAsyncRequest : public ChainedAsyncRequest
    {
    public:
        OriginalAsyncRequest(ITransferHandler *handler);

        virtual Ptr cloneForNewRequest(Ptr nextInList);

        virtual bool responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode);
        virtual void dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);
        virtual void transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason);
    private:
        ITransferHandler *m_originalHandler;
    };

    class InterceptingAsyncRequest : public abr::ITransferHandler, public AsyncRequestDetails
    {
    public:
        InterceptingAsyncRequest(MemoryPoolType memoryPoolType, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetail);

        void assignRequestChain(ChainedAsyncRequest::PtrList& before, ChainedAsyncRequest::PtrList& after);

        virtual ~InterceptingAsyncRequest();

        DOWNLOAD_REQUEST_DETAIL makeDetail();

        virtual size_t responseReceived(ABR_HTTP_HANDLE handle, const int statusCode, const AbsoluteTimeValue arrivedTime);
        virtual void dataReceived(ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status, const AbsoluteTimeValue arrivedTime);
        virtual void transferComplete(ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason, const AbsoluteTimeValue arrivedTime);
    private:
        ChainedAsyncRequest::Ptr m_requestChain;
        OriginalAsyncRequest m_originalRequest;
    };

    class ChainedAsyncDownloadRecorder : public ChainedAsyncRequest
    {
    public:
        ChainedAsyncDownloadRecorder(porting::shared_ptr<DownloadRecorderCommon> recorder);

        virtual Ptr cloneForNewRequest(Ptr nextInList);
        virtual bool responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode);
        virtual void transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason);

    private:
        porting::shared_ptr<DownloadRecorderCommon> m_recorder;
        int m_statusCode;

    };

    class AsyncIssueHttpRequestProxy : public CallbackProxy {
    public:
        void linkPoolToHandle(const MemoryPoolType memoryPoolType, ABR_HTTP_HANDLE handle);
        void unlinkHandle(ABR_HTTP_HANDLE handle);

        virtual ABR_ASYNC_ACTION_RESULT startRequest(ABR_HTTP_HANDLE handle, MemoryPoolType memoryPoolType, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetail);
        virtual ABR_ASYNC_ACTION_RESULT execute(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetail);

        virtual ~AsyncIssueHttpRequestProxy();
    private:
        porting::map<ABR_HTTP_HANDLE, MemoryPoolType> m_handleType;
    };

    class ComponentTestsAsyncIssueHttpRequest : public AsyncIssueHttpRequestProxy {
    public:
        /**
        * Initialises a new request object, wrapping the ABR Client handler inside the test handlers
        * Starts a download request, or performs a file request
        */
        virtual ABR_ASYNC_ACTION_RESULT startRequest(ABR_HTTP_HANDLE handle, MemoryPoolType memoryPoolType, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetail);
        /// hard coded return of invalid handle
        virtual ABR_ASYNC_ACTION_RESULT execute(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetail);
        /**
        * Adds a Download request recorder object to the chain of request processors, after the ABR Client handler
        */
        void addDownloadRecorder(porting::shared_ptr<DownloadRecorderCommon> recorder);
        /**
        * Adds a custom request object to the chain of request processors, before the ABR Client handler
        */
        void appendChainedAsyncRequestBeforeAbr(ChainedAsyncRequest::Ptr request);
        /**
        * Adds a custom request object to the chain of request processors, after the ABR Client handler
        */
        void appendChainedAsyncRequestAfterAbr(ChainedAsyncRequest::Ptr request);

        ~ComponentTestsAsyncIssueHttpRequest();
    protected:
        ChainedAsyncRequest::PtrList m_beforeOriginalChain;
        ChainedAsyncRequest::PtrList m_afterOriginalChain;
    };

    /**
    * Converts VOD playlists to Live playlists
    */
    class LivePlaylistAsyncRequest : public ChainedAsyncRequest
    {
    public:
        LivePlaylistAsyncRequest(ProxyTimer &timer,
            int numSegments,
            int segmentsBeforeSequenceJump = 0,
            int sequenceJumpAmount = 0,
            Primitive<int> *internalDiscontinuityCounter = NULL,
            bool *internalDiscontinuityCounterReset = NULL,
            bool simulatePlaylistAdvance = false,
            int simulatePlaylistAdvanceAmount = 0,
            int simulatePlaylistAdvanceDelay = 0,
            unsigned int *currentLiveSegmentId = NULL);

        virtual Ptr cloneForNewRequest(Ptr nextInList);

        virtual void dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);

        virtual void transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason);
    protected:
        ProxyTimer& m_timer;
        const int m_numberOfSegments;
        Primitive<bool> m_dataReceived;
        AbsoluteTimeValue m_initialArrivalTime;
        porting::vector<char> m_playlist;

        Primitive<int> m_startSegmentId;

        struct segment {
            float accumulated_duration;
            float segment_duration;
            porting::string segment_uri;
        };

        porting::string convertPlaylist();

        virtual bool timeForGap(int segCount);
        virtual DurationMs gapSize();

        virtual bool generateProgramDateTag(UtcTimeInstant &timestamp) const;

        int m_segmentsBeforeSequenceJump;

        int m_sequenceJumpAmount;

        Primitive<int> *m_internalDiscontinuityCounter;

        bool *m_internalDiscontinuityCounterReset;

        // Flag meaning that playlist will be advanced forward, so that we fall behind live point.
        bool m_simulatePlaylistAdvance;

        // By how many segments the playlist will be advanced
        int m_simulatePlaylistAdvanceAmount;

        // When to start advancing playlist
        int m_simulatePlaylistAdvanceDelay;

        // Current live segment id
        unsigned int *m_currentLiveSegmentId;
    };

    /**
    * Set EXT-X-PROGRAM-DATE-TIME in live playlist
    */
    class LivePlaylistUtcAsyncRequest : public LivePlaylistAsyncRequest
    {
    public:
        LivePlaylistUtcAsyncRequest(ProxyTimer& timer, int numSegments, UtcTimeInstant timestamp);
    protected:
        virtual bool generateProgramDateTag(UtcTimeInstant &timestamp) const;
        virtual Ptr cloneForNewRequest(Ptr nextInList);

        UtcTimeInstant m_timestamp;
    };


    class LivePlaylistUtcWithGapAsyncRequest : public LivePlaylistUtcAsyncRequest
    {
    public:
        LivePlaylistUtcWithGapAsyncRequest(ProxyTimer& timer, int numSegments, UtcTimeInstant timestamp, DurationMs gapSizeMs, int gapOffset);

        virtual bool timeForGap(int segCount);
        virtual DurationMs gapSize();
        virtual Ptr cloneForNewRequest(Ptr nextInList);
    protected:
        /// Size in milliseconds of the gap to make
        Primitive<DurationMs> m_gapSizeMs;
        /// how many segments from the start to place the gap
        Primitive<int> m_positionForGap;
    };


    /**
    * Converts VOD playlists to Event playlists
    */
    class EventPlaylistAsyncRequest : public ChainedAsyncRequest
    {
    public:
        EventPlaylistAsyncRequest(ProxyTimer &timer, DurationMs startingDuration);

        virtual Ptr cloneForNewRequest(Ptr nextInList);
        virtual void dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);
        virtual void transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason);
    private:
        porting::string convertPlaylist();
        virtual bool generateProgramDateTag(UtcTimeInstant &timestamp) const;
    private:
        ProxyTimer& m_timer;
        const DurationMs m_startingDuration;
        Primitive<bool> m_dataReceived;
        AbsoluteTimeValue m_initialArrivalTime;
        porting::vector<char> m_playlist;

        Primitive<int> m_startSegmentId;

        struct segment {
            float accumulated_duration;
            float segment_duration;
            porting::string segment_uri;
        };
    };

    /**
    * Simulates network connection losses using networkLossStorage::instance()
    */
    class NetworkLossAsyncRequest : public ChainedAsyncRequest
    {
    public:
        NetworkLossAsyncRequest(ProxyTimer &timer, DurationMs networkLossStart, DurationMs networkLossEnd);

        virtual Ptr cloneForNewRequest(Ptr nextInList);

        virtual bool responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode);
        virtual void dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);
        virtual void transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason);
    private:
        bool inNetworkLossRange() const;

        ProxyTimer& m_timer;
        const DurationMs m_networkLossStart;
        const DurationMs m_networkLossEnd;
        Primitive<bool> m_reportNetworkLoss;
        Primitive<bool> m_cancelledRequest;

    };

    class NetworkLossTriggerBySegmentAsyncRequest : public ChainedAsyncRequest
    {
    public:
        NetworkLossTriggerBySegmentAsyncRequest(ProxyTimer &timer, porting::string fileName, DurationMs downTime);

        virtual Ptr cloneForNewRequest(Ptr nextInList);

        virtual bool responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode);
        virtual void dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);
        virtual void transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason);
    private:
        ProxyTimer& m_timer;
        const porting::string m_fileNameToTrigger;
        const DurationMs m_downPeriodMs;
        Primitive<bool> m_reportNetworkLoss;
        Primitive<bool> m_cancelledRequest;

    };

    class DelayResponseReceivedInAsyncRequest : public ChainedAsyncRequest {
    public:
        DelayResponseReceivedInAsyncRequest(const DurationMs delayMs);

        virtual Ptr cloneForNewRequest(Ptr nextInList);
        virtual bool responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode);
        virtual void transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason);
    private:
        // The delay to add to each request
        const DurationMs m_delayMs;
    };


    // Containers for saving byte ranges from playlists
    typedef porting::vector<porting::pair<abr_uint64_t, abr_uint64_t> > ByteRanges;
    typedef porting::map<porting::string, ByteRanges> ByteRangeMap;

    /**
    * Extract byte ranges from the playlist and save them into a ByteRangeMap structure.
    */
    class ExtractByteRangesFromPlaylist : public ChainedAsyncRequest
    {
    public:
        ExtractByteRangesFromPlaylist(ByteRangeMap *map, porting::string *data);

        virtual Ptr cloneForNewRequest(Ptr nextInList);
        virtual bool responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode);
        virtual void dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);
        virtual void transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason);
    private:
        ByteRangeMap *m_map;
        porting::string *m_unprocessedData;
    };

    /**
    * Check that the byte ranges in the request contain the byte ranges in the playlist:
    * start of byte range in request is before start of byte range in playlist, and
    * end of byte range in request is after or the same as end of byte range in playlist.
    */
    class CheckRequestedByteRangesProxy : public ChainedAsyncRequest {
    public:
        CheckRequestedByteRangesProxy(porting::map<porting::string, ByteRanges> *byteRangesMap, bool *rangeTooShort);
        virtual void transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason);
        virtual void dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);
        virtual ChainedAsyncRequest::Ptr cloneForNewRequest(Ptr nextInList);
    private:
        porting::map<porting::string, ByteRanges>* m_byteRangesMap;
        bool* m_rangeTooShort;
    };

    /**
    * Record all the playlists that we download and the number of downloads for each playlist.
    */
    class RecordDownloadedPlaylistsProxy : public ChainedAsyncRequest {
    public:
        RecordDownloadedPlaylistsProxy(porting::map<porting::string, int> *downloadedPlaylists, int *counter, bool *playlistsSeen, int expectedPlaylistNumber);
        virtual void transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason);
        virtual void dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);
        virtual ChainedAsyncRequest::Ptr cloneForNewRequest(Ptr nextInList);
        bool waitUntilPlaylistsSeen(DurationMs timeout);
    private:
        porting::map<porting::string, int>* m_downloadedPlaylists;
        int* m_playlistCounter;
        bool *m_playlistsSeen;
        porting::condition m_playlistsCondition;
        mutable porting::mutex m_playlistsLock;
        int m_expectedPlaylistsNumber;
    };

    class ChangeDataForSegment : public ChainedAsyncRequest {
    public:
        ChangeDataForSegment(porting::string url, porting::string dataPath);

        virtual Ptr cloneForNewRequest(Ptr nextInList);
        virtual void dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);
    private:
        porting::string m_urlToChange;
        porting::string m_segToLoadAndSend;
        Primitive<int> m_offset;
    };

    class ObjectNotFoundOnFileName : public ChainedAsyncRequest {
    public:
        ObjectNotFoundOnFileName(porting::string fileName, int* notFoundCounter);

        virtual Ptr cloneForNewRequest(Ptr nextInList);
        virtual bool responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode);
    private:
        ObjectNotFoundOnFileName(const ObjectNotFoundOnFileName& copy);

        porting::string m_fileNameToNotFind;
        int* m_notFoundCounter;
    };


    struct retrievalFailureStateHolder {
        Primitive<bool> m_triggered;
        Primitive<unsigned long> m_recoveryTime;
        retrievalFailureStateHolder() {}
        retrievalFailureStateHolder(const retrievalFailureStateHolder& r) :
            m_triggered(r.m_triggered),
            m_recoveryTime(r.m_recoveryTime)
        {}
    };

    // Allows the test to define what sort of error to generate by providing an HTTP error type to return
    class GenericRetrievalErrorProxy : public ChainedAsyncRequest {
    public:
        GenericRetrievalErrorProxy(porting::string fileName, int httpErrorType, DurationMs downTime, retrievalFailureStateHolder* state);

        virtual Ptr cloneForNewRequest(Ptr nextInList);
        virtual bool responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode);

        bool downPeriodActive();
    private:
        GenericRetrievalErrorProxy(const GenericRetrievalErrorProxy& copy);

        porting::string m_fileNameToTrigger;
        Primitive<int> m_httpErrorToSend;
        Primitive<DurationMs> m_downPeriodMs;
        retrievalFailureStateHolder* m_state;
    };

    class RedirectionUpdateProxy : public ChainedAsyncRequest{
    public:
        RedirectionUpdateProxy(porting::shared_ptr<UrlRedirectionHeaderInterface> redirector);

        virtual Ptr cloneForNewRequest(Ptr nextInList);
        virtual bool responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode);
    private:
        RedirectionUpdateProxy(const RedirectionUpdateProxy& copy);

        porting::shared_ptr<UrlRedirectionHeaderInterface> m_redirector;
    };

    const DurationMs MAX_PTS_DIFF_MS = 1000;
    // For the assets used in ComponentTestsVodSubtitlesAudio tests (http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/testSubtitlesAndAudio/index.m3u8) and ComponentTestsVodWebVTT tests (http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/testWebVTT/one_subtitle.m3u8)
    // 2 seconds is a good margin. This was determined by inspecting PTS values in chunks in these particular assets. If another asset is used, this value might need to be changed.
    const DurationMs MAX_PTS_DIFF_MS_FOR_SUBTITLES = 2000;

    class WebVTTBlockProxy {
    public:
        void eraseCaptions(char **objectData, unsigned long *objectDataLength);
    };

    struct WebVTTBlockingSecondSubtitleWaitInterface
    {
        virtual ~WebVTTBlockingSecondSubtitleWaitInterface();
        virtual bool waitUntilSubtitlesBlocked(porting::milliseconds timeoutMs) = 0;
    };

    /**
    * Intercepting proxy to erase webvtt captions during download
    * Downloads are buffered and at the end any captions are overwritten with null bytes, if whole ABR_HTTP_TRANSFER_PIECE is overwritten it is deleted instead.
    */
    class WebVTTAsyncBlockProxy: public ChainedAsyncRequest, WebVTTBlockProxy{ /* Will be called when subtitle file needs to be downloaded. */
    public:
        WebVTTAsyncBlockProxy();
        virtual ~WebVTTAsyncBlockProxy();

        virtual void dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);
        virtual void transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason);
    protected:
        virtual bool eraseCaptionsInThisWebVTT() = 0;

        bool isWebVTTRequest(const AsyncRequestDetails* request) const;
    private:
        Primitive<bool> m_dataReceived;
        AbsoluteTimeValue m_initialArrivalTime;
        porting::vector<char> m_caption;
        porting::vector<ABR_HTTP_TRANSFER_PIECE> m_pieces;
    };

    struct WebVTTAsyncBlockingEveryOtherProxySharedState
    {
        bool makeEmpty;
        WebVTTAsyncBlockingEveryOtherProxySharedState(bool firstIsEmpty);
    };

    /**
    * Alternates between erasing and passing subtitles through
    */
    class WebVTTAsyncBlockingEveryOtherProxy : public WebVTTAsyncBlockProxy { /* Will be called when subtitle file needs to be downloaded. */
    public:
        WebVTTAsyncBlockingEveryOtherProxy(bool firstIsEmpty);
        virtual Ptr cloneForNewRequest(Ptr nextInList);
    protected:
        WebVTTAsyncBlockingEveryOtherProxy(porting::shared_ptr<WebVTTAsyncBlockingEveryOtherProxySharedState>& otherState);
        virtual bool eraseCaptionsInThisWebVTT();
    private:
        porting::shared_ptr<WebVTTAsyncBlockingEveryOtherProxySharedState> m_state;
    };

    struct WebVTTAsyncBlockingSecondSubtitleSharedState
    {
        porting::mutex m_mutex;
        porting::condition m_condition;
        int m_counter;
        bool m_subtitlesBlocked;

        WebVTTAsyncBlockingSecondSubtitleSharedState();
    };

    /**
    * The second subtitle download has captions erased
    */
    struct WebVTTAsyncBlockingSecondSubtitleDownloadProxy : public WebVTTAsyncBlockProxy, WebVTTBlockingSecondSubtitleWaitInterface { /* Will be called when subtitle file needs to be downloaded. */
    private:
        porting::shared_ptr<WebVTTAsyncBlockingSecondSubtitleSharedState> m_state;
    protected:
        WebVTTAsyncBlockingSecondSubtitleDownloadProxy(porting::shared_ptr<WebVTTAsyncBlockingSecondSubtitleSharedState>& otherState);

        virtual bool eraseCaptionsInThisWebVTT();
    public:
        WebVTTAsyncBlockingSecondSubtitleDownloadProxy();

        virtual Ptr cloneForNewRequest(Ptr nextInList);

        bool waitUntilSubtitlesBlocked(porting::milliseconds timeoutMs);
    };

    // Helper proxy so the PositionFromEndReportedCorrectlyWhilePaused test can wait for playlist downloads
    class WaitableProxy {
    public:
        void downloadSeen();
        void waitDownload();
    private:
        Primitive<bool, false> m_downloadSeen;
        porting::mutex m_mutex;
        porting::condition m_condition;
    };

    /// helper function to wake up test once a playlist download has been seen
    class WaitableAsyncPlaylistRequest : public ChainedAsyncRequest
    {
    public:
        WaitableAsyncPlaylistRequest(const porting::shared_ptr<WaitableProxy>& proxy);

        virtual ChainedAsyncRequest::Ptr cloneForNewRequest(ChainedAsyncRequest::Ptr nextInList);
        virtual void transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason);
    private:
        porting::shared_ptr<WaitableProxy> m_waitableProxy;
    };

    class AsyncBlockDownloadProxy : public ChainedAsyncRequest {
    
    public:
        AsyncBlockDownloadProxy();
        virtual ~AsyncBlockDownloadProxy();
        virtual bool responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode);
    protected:
        virtual bool blockThisRequest(const AsyncRequestDetails* request) = 0;
    };

    class BlockingEveryOtherAudioAsyncState
    {
    public:      
        BlockingEveryOtherAudioAsyncState(bool firstIsEmpty);
        bool blockUri(const porting::string& uri);
    private:
        bool makeEmpty;
        porting::list<porting::string> m_blockedUris;

    };

    class BlockingEveryOtherAudioAsyncProxy : public AsyncBlockDownloadProxy { /* Will be called when audio file needs to be downloaded. */
    public:
        BlockingEveryOtherAudioAsyncProxy(bool firstIsEmpty);

        virtual Ptr cloneForNewRequest(Ptr nextInList);
        virtual bool blockThisRequest(const AsyncRequestDetails* request);
    private:
        porting::shared_ptr<BlockingEveryOtherAudioAsyncState> m_state;
        BlockingEveryOtherAudioAsyncProxy(porting::shared_ptr<BlockingEveryOtherAudioAsyncState>& state);
    };

    /**
    * When N unique downloads have been made, this records the Nth download URI
    * The Nth download URI will then fail with a NOT_FOUND error forever more
    * Once we have blocked a single URI no other URIs are blocked
    */
    class BlockingNthAudioAsyncState
    {
    public:
        bool blockUri(const porting::string& uri, const size_t blockNum);
    private:

        porting::string m_blockedUri;
        typedef porting::set<porting::string> UriTracker;
        /// records seen URIs so repeated downloads for same URI are not counted
        UriTracker m_uriTracker;
    };


    class BlockingNthAudioAsyncProxy : public AsyncBlockDownloadProxy { /* Will be called when audio file needs to be downloaded. */
   
    public:
        BlockingNthAudioAsyncProxy(int noToBlock);

        virtual Ptr cloneForNewRequest(Ptr nextInList);
        virtual bool blockThisRequest(const AsyncRequestDetails* request);
    private:
        BlockingNthAudioAsyncProxy(porting::shared_ptr<BlockingNthAudioAsyncState>& state);
        porting::shared_ptr<BlockingNthAudioAsyncState> m_state;
        int m_noToBlock;
    };

    class BlockingVideoAsyncState
    {
    public:

        BlockingVideoAsyncState(unsigned int min, unsigned int max);
        bool blockUri();
    private:
        const int m_min;
        const int m_max;
        int m_counter;
    };

    class BlockingVideoAsyncProxy : public AsyncBlockDownloadProxy { /* Will be called when video file needs to be downloaded. */
    public:
        // accepted min starting from 1
        // accepted max starting from 1 or -1 to block all chunks after min
        BlockingVideoAsyncProxy(unsigned int min, unsigned int max);

        virtual Ptr cloneForNewRequest(Ptr nextInList);
        virtual bool blockThisRequest(const AsyncRequestDetails* request);
    private:
        porting::shared_ptr<BlockingVideoAsyncState> m_state;

        BlockingVideoAsyncProxy(porting::shared_ptr<BlockingVideoAsyncState>& state);

    };

    class CatchPlaylistDownload : public ChainedAsyncRequest {
        porting::string m_url;
        int *m_count;
    public:
        CatchPlaylistDownload(porting::string url, int *count) : m_url(url), m_count(count) {}
        virtual Ptr cloneForNewRequest(Ptr nextInList);
        virtual void dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);
        virtual void transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason);
        virtual bool responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode);
    };
}

#endif
