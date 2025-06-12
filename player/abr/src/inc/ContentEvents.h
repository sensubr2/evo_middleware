/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CONTENTEVENTS_H
#define CONTENTEVENTS_H

#include "ContentCommonTypes.h"

#include "ContentEventQueue.h"
#include "Protocol.h"
#include "ProtocolSelector.h"
#include "FragmentRequesterCallbacks.h"
#include "SyncContext.h"
#include "TrickModeConfiguration.h"
#include "UtcTimeBounds.h"
#include "SeekPosition.h"

namespace abr {

    struct State;
    struct Action;

    /// External request to change Source URI
    struct ExSetUrl : public Event {
        enum RequestMode { FULL_TUNE, QUERY_ONLY };
    private:
        const porting::string m_url;
        const RequestMode m_mode;
    public:

        ExSetUrl(const porting::string& url, RequestMode mode)
            : m_url(url)
            , m_mode(mode)
        {}

        const porting::string& getUrl() const { return m_url; }

        RequestMode getRequestMode() const { return m_mode; }

        bool isQueryOnly() const { return m_mode == QUERY_ONLY; }

        virtual const porting::string getName() const { return "ExSetUrl"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /// Internal request to retry last Source URI (uses last ExSetUrl value)
    struct ERetrySetUrl : public Event {
    public:
        int m_retryCount;
        ERetrySetUrl(int retryCount = 0) : m_retryCount(retryCount) {}

        virtual const porting::string getName() const { return "ERetrySetUrl"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /// External request to change position
    struct ExSeekRequest : public Event {
    private:
        SeekPosition m_position;
        const trick_mode::TrickModeConfiguration m_trickMode;
        Primitive<bool> m_skipFlush;
        Primitive<bool> m_seekToDate;
    public:

        ExSeekRequest(DurationMs position, ABR_POSITION_TYPE mode = ABR_POSITION_START_POINT)
            : m_position(position, mode)
        {}

        ExSeekRequest(DurationMs position, ABR_POSITION_TYPE mode, const trick_mode::TrickModeConfiguration& trickMode)
            : m_position(position, mode)
            , m_trickMode(trickMode)
        {}

        ExSeekRequest(abr_uint64_t absolutePosition, const trick_mode::TrickModeConfiguration& trickMode, const bool seekToDate = false)
            : m_position(absolutePosition)
            , m_trickMode(trickMode)
            , m_seekToDate(seekToDate)
        {}

        ExSeekRequest(const ExSeekRequest& o)
            : m_position(o.m_position)
            , m_trickMode(o.m_trickMode)
            , m_skipFlush(o.m_skipFlush)
            , m_seekToDate(o.m_seekToDate)
        {}

        SeekPosition getPosition() const { return m_position; }

        bool getSkipFlush() const { return m_skipFlush; }
        const trick_mode::TrickModeConfiguration& getTrickModeConfiguration() const { return m_trickMode; }

        void skipFlush(bool skip = true) { m_skipFlush = skip; }

        virtual const porting::string getName() const { return "ExSeekRequest"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /// External request to set seek bounds
    struct ExSetSeekBounds : public Event {
    private:
        const UtcTimeBounds m_bounds;
    public:
        ExSetSeekBounds(const UtcTimeInstant begin, const UtcTimeInstant end)
            : m_bounds(begin, end)
        {}

        ExSetSeekBounds(const ExSetSeekBounds& o)
            : m_bounds(o.m_bounds)
        {}

        UtcTimeInstant getBegin() const { return m_bounds.m_start; }
        UtcTimeInstant getEnd() const { return m_bounds.m_end; }
        UtcTimeBounds getBounds() const { return m_bounds; }

        virtual const porting::string getName() const { return "ExSetSeekBounds"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /// Structure to pass result of ExQueryAttainedPosition back to event creator
    class AttainedSeekPosition
    {
        ABR_POSITION_TYPE m_mode;
        DurationMs m_position;
        ABR_SEEK_BOUNDARY_CLIPPING m_clipping;
        bool m_valid;
    public:
        /**
         * Construct an invalid position response
         */
        AttainedSeekPosition()
            : m_mode(ABR_POSITION_START_POINT)
            , m_position(0)
            , m_clipping(ABR_SEEK_FAILED)
            , m_valid(false)
        {}

        /**
         * Copy Constructor
         * @param o Other AttainedSeekPosition to copy from
         */
        AttainedSeekPosition(const AttainedSeekPosition& o)
            : m_mode(o.m_mode)
            , m_position(o.m_position)
            , m_clipping(o.m_clipping)
            , m_valid(o.m_valid)
        {}

        /**
         * Assignment operator
         * @param o Other AttainedSeekPosition to copy from
         * @returns reference to this AttainedSeekPosition
         */
        AttainedSeekPosition& operator=(const AttainedSeekPosition& o) {
            m_mode = o.m_mode;
            m_position = o.m_position;
            m_clipping = o.m_clipping;
            m_valid = o.m_valid;
            return *this;
        }

        /// @returns true if setSeekPosition has been called to provide a position
        bool isValid() const { return m_valid; }
        /// @returns Operating mode for the seek, set by setSeekPosition
        ABR_POSITION_TYPE getMode() const { return m_mode; }
        /// @returns Position of Seek, set by setSeekPosition
        DurationMs getPosition() const { return m_position; }
        /// @returns clipping status for Seek, set by setSeekPosition
        ABR_SEEK_BOUNDARY_CLIPPING getClipping() const { return m_clipping; }

        /**
         * @param mode Positioning mode used for Seek
         * @param position Position after Seek completed
         * @param clipping Clipping status after Seek completed
         * @param valid true if seek hasn't failed or the timeout
         *        of getLastSeekPosition is not expired. False otherwise.
         */
        void setSeekPosition(ABR_POSITION_TYPE mode, DurationMs position, ABR_SEEK_BOUNDARY_CLIPPING clipping, bool valid = true) {
            m_mode = mode;
            m_position = position;
            m_clipping = clipping;
            m_valid = valid;
        }
    };

    /// External request to get resulting position after a seek
    struct ExQueryAttainedPosition : public Event {

        porting::promise<AttainedSeekPosition> attainedPosition;

        virtual const porting::string getName() const { return "ExQueryAttainedPosition"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /// External request to furnish IFrame details
    struct ExQueryIframeDetails : public Event {

        ABR_URI_REQUEST_INFO m_uriRequestInfo;
        porting::vector<unsigned long> m_segmentQueryList;

        ExQueryIframeDetails() {}

        virtual const porting::string getName() const { return "ExQueryIframeDetails"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /// Structure to pass result of ExQueryCurrentPosition back to event creator
    class PositionResponse
    {
        ABR_POSITION_TYPE m_mode;
        DurationMs m_position;
        bool m_valid;
    public:
        /**
         * Construct an invalid position response with the given mode
         * @param mode Operating mode for the position response
         */
        PositionResponse(ABR_POSITION_TYPE mode)
            : m_mode(mode)
            , m_position(0)
            , m_valid(false)
        {}

        /**
         * Copy Constructor
         * @param o Other PositionResponse to copy from
         */
        PositionResponse(const PositionResponse& o)
            : m_mode(o.m_mode)
            , m_position(o.m_position)
            , m_valid(o.m_valid)
        {}

        /**
         * Assignment operator
         * @param o Other PositionResponse to copy from
         * @returns reference to this PositionResponse
         */
        PositionResponse& operator=(const PositionResponse& o) {
            m_mode = o.m_mode;
            m_position = o.m_position;
            m_valid = o.m_valid;
            return *this;
        }

        /// @returns true if setCurrentPosition has been called to provide a position
        bool isValid() const { return m_valid; }
        /// @returns Operating mode for the position, set by constructor
        ABR_POSITION_TYPE getMode() const { return m_mode; }
        /// @returns Position, set by setCurrentPosition
        DurationMs getPosition() const { return m_position; }

        /**
         * @param position Position calculated using operating mode
         * @post isValid() == true
         */
        void setCurrentPosition(DurationMs position) {
            m_position = position;
            m_valid = true;
        }
    };

    /// Structure to encapsulate request for position, operating mode and the promise for returning the result
    class PositionRequest : private porting::noncopyable
    {
        friend class OptionalPositionRequest;
        ABR_POSITION_TYPE m_mode;
        porting::promise<PositionResponse> currentPosition;
    public:
        /**
         * Constructs a new PositionRequest
         * @param mode Operating mode for the position request
         */
        PositionRequest(ABR_POSITION_TYPE mode = ABR_POSITION_START_POINT)
            : m_mode(mode)
        {}

        /// @returns Operating mode, set at construction
        ABR_POSITION_TYPE getMode() const { return m_mode; }

        /**
         * @returns future that can be waited on for completion of this request
         * @note Use OptionalPositionRequest to store a PositionRequest after the future has be returned so that the link between the future and the promise is preserved.
         */
        porting::unique_future<PositionResponse> getResponse() {
            return currentPosition.get_future();
        }

        /**
         * @param position Sets a position based on the current mode and completes the pending future
         */
        void setCurrentPosition(DurationMs position) {
            PositionResponse response(m_mode);
            response.setCurrentPosition(position);
            currentPosition.set_value(response);
        }

        /**
         * Completes the pending future with an invalid position to indicate the request could not be processed
         */
        void setInvalidPosition() {
            PositionResponse response(m_mode);
            currentPosition.set_value(response);
        }
    };

    /// Structure that can store a PositionRequest structure, used to hold events until processing is possible
    /// Optional because it may not hold a PositionRequest
    class OptionalPositionRequest : private porting::noncopyable
    {
        // internals of a PositionRequest, enough to allow reconstruction on demand
        ABR_POSITION_TYPE m_mode;
        OptionalPromise<PositionResponse> m_response;
    public:
        /**
         * Constructor
         * @post hasRequest() == false
         */
        OptionalPositionRequest() : m_mode(static_cast<ABR_POSITION_TYPE>(ABR_POSITION_INVALID)) {}

        /// @returns true if a request has been stored and not yet retrieved
        bool hasRequest() const { return m_response.hasPromise(); }

        /**
         * Passes ownership of the request into this object, no other request should be stored here already
         * @param[in] request PositionRequest to store in this object
         * @pre hasRequest() == false
         * @post hasRequest() == true
         * @returns true if the request was stored
         */
        bool setRequest(PositionRequest& request) {
            // extract internals from request and store
            m_mode = request.getMode();
            return m_response.setPromise(request.currentPosition);
        }

        /**
         * Passes ownership of the request out of this object
         * @param[out] request PositionRequest to receive the stored request from this object, must be an empty request on input!
         * @pre hasRequest() == true
         * @post hasRequest() == false
         */
        void releaseRequest(PositionRequest& request) {
            request.m_mode = m_mode;
            m_response.releasePromise(request.currentPosition);
        }

        /**
         * Swaps stored request with another OptionalPositionRequest
         * Ownership of request is moved to other OptionalPositionRequest
         * Prefer this to sequences of setRequest/releaseRequest as this call preserves the empty OptionalPositionRequest state
         * @param[in/out] o Other OptionalPositionRequest
         */
        void swap(OptionalPositionRequest& o) {
            ABR_POSITION_TYPE tempMode = m_mode;
            m_mode = o.m_mode;
            o.m_mode = tempMode;

            m_response.swap(o.m_response);
        }
    };

    /// External request to get current playback position
    struct ExQueryCurrentPosition : public Event {

        PositionRequest requestPosition;

        ExQueryCurrentPosition(ABR_POSITION_TYPE mode = ABR_POSITION_START_POINT) : requestPosition(mode) {}

        virtual const porting::string getName() const { return "ExQueryCurrentPosition"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /// External request to refresh the subchannels
    struct ExRefreshSubchannels : public Event {

        ExRefreshSubchannels() {}

        virtual const porting::string getName() const { return "ExRefreshSubchannels"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /// External request to refresh the streams
    struct ExRefreshStreams : public Event {

        ExRefreshStreams() {}

        virtual const porting::string getName() const { return "ExRefreshStreams"; }

        virtual EventResult accept(EventVisitor& v);
    };

    void failQueryAttainedPosition(OptionalPromise<AttainedSeekPosition>& query, const porting::string& reason);
    void failQueryCurrentPosition(OptionalPositionRequest& query, const porting::string& reason);

    /**
     * Internal event for TransferRedirected
     */
    struct ETransferRedirected : public Event {
        const MemoryPoolType m_pool;
        porting::string m_newLocation;
        HttpHandleWrapper::Ptr m_handle;
        TransferHandler* m_handler;

        ETransferRedirected(MemoryPoolType pool, const porting::string& newLocation, const HttpHandleWrapper::Ptr& handle, TransferHandler* handler)
            : m_pool(pool)
            , m_newLocation(newLocation)
            , m_handle(handle)
            , m_handler(handler)
        {}

        virtual const porting::string getName() const { return "ETransferRedirected"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for TimeoutCheck
     */
    struct ETimeoutCheck : public Event {
        const MemoryPoolType m_pool;
        const bool m_repeatingCheck;

        ETimeoutCheck(MemoryPoolType pool, bool repeatCheckAfterRemainingTime = true)
            : m_pool(pool)
            , m_repeatingCheck(repeatCheckAfterRemainingTime)
        {}

        virtual const porting::string getName() const { return "ETimeoutCheck"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for CancelSingleTransfer
     * Uses transferId to detect stale events
     * (where new transfer has started before this cancel request can be processed)
     */
    struct ECancelSingleTransfer : public Event {
        const MemoryPoolType m_pool;
        const unsigned int m_transferId;

        ECancelSingleTransfer(MemoryPoolType pool, unsigned int transferId)
            : m_pool(pool), m_transferId(transferId) {}

        virtual const porting::string getName() const { return "ECancelSingleTransfer"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for ProtocolSelectionComplete
     */
    struct EProtocolSelectionComplete : public Event {
        bool successful;
        porting::shared_ptr<Protocol> protocol;

        virtual const porting::string getName() const { return "EProtocolSelectionComplete"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for TuneComplete
     */
    struct ETuneComplete : public Event {
    private:
        bool m_successful;
        porting::shared_ptr<Protocol> m_protocol;
    public:
        ETuneComplete(bool successful)
            : m_successful(successful)
        {}
        bool isSuccessful() const { return m_successful; }
        porting::shared_ptr<Protocol> getProtocol() const { return m_protocol; }
        void setProtocol(const porting::shared_ptr<Protocol>& protocol) { m_protocol = protocol; }

        virtual const porting::string getName() const { return "ETuneComplete"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * External event for license acquisition completing
     */
    struct ExLicenseAcquired : public Event {
    private:
        ABR_LICENSE_ACQUISITION_RESULT m_result;
        AbsoluteTimeValue m_now;
    public:
        ExLicenseAcquired(ABR_LICENSE_ACQUISITION_RESULT result_, AbsoluteTimeValue now)
            : m_result(result_)
        {}

        ABR_LICENSE_ACQUISITION_RESULT result() const { return m_result; }

        AbsoluteTimeValue getCompletionTime() const { return m_now;}

        virtual const porting::string getName() const { return "ExLicenseAcquired"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for PositionComplete
     */
    struct EPositionComplete : public Event {
        bool successful;
        porting::shared_ptr<Protocol> protocol;

        virtual const porting::string getName() const { return "EPositionComplete"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for EndOfStream
     */
    struct EEndOfStream : public Event {
        virtual const porting::string getName() const { return "EEndOfStream"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event to move from a state to a different/earlier state after stopping all current transfers.
     * First transition to Cancelling state, then once all transfers have completed go to the next state.
     */
    struct ECancelAllTransfers : public Event {
    private:
        /// Copy of protocol saved to ensure it lasts until we finish cancelling
        porting::shared_ptr<Protocol> m_protocol;
    public:
        porting::auto_ptr<ContentState> nextState;
        porting::auto_ptr<Action> postCancelAction;

        /**
         * @param protocol Reference to protocol that needs to stay alive until cancellation completes
         */
        ECancelAllTransfers(const porting::shared_ptr<Protocol>& protocol);
        ~ECancelAllTransfers();

        porting::shared_ptr<Protocol> getProtocol() const { return m_protocol; }

        virtual const porting::string getName() const { return "ECancelAllTransfers"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * External request to stop / shutdown
     * First transition to Stopping state, then once all transfers have completed go to Idle, SeekableIdle or Shutdown state.
     */
    struct ExGracefulStop : public Event {
        /// Copy of protocol saved to ensure it lasts until we finish stopping - Idle state resets the protocol
        porting::shared_ptr<Protocol> protocol;
        /// Promise is fulfilled once the stop is complete
        porting::promise<void> complete;

        /// end up in Shutdown state
        Primitive<bool> stopIsFinal;
        /// end up in idle state instead of seekable idle state
        Primitive<bool> requireChannelChangeToResume;
        /// flush deliverer, fails if no protocol is available, eg starting in Idle state
        Primitive<bool> flushDelivererBuffer;
        /// context for deliverer flush
        SyncContext flushContext;
        /// Deliverer callback for notification
        DelivererCallback& notificationCallback;
        /// True if any pending seek must be used when it goes to idle state
        bool m_usePendingSeek;

        /**
         * @param callback Callback for notifying host when flushContext is completed
         * @param usePendingSeek true if any pending seek must be used when it goes to idle state
         */
        ExGracefulStop(DelivererCallback& callback, const bool usePendingSeek = true)
            : notificationCallback(callback)
            , m_usePendingSeek(usePendingSeek)
        {}
        ~ExGracefulStop() {
            /// @TODO check if promise was completed?
        }

        /**
         * Creates a new event that completes when the Shutdown state is reached
         * @param callback Callback for notifying host when flushContext is completed
         * @returns new event
         */
        static porting::shared_ptr<ExGracefulStop> makeShutdownRequest(DelivererCallback& callback) {
            bool usePendingSeek = false;
            porting::shared_ptr<ExGracefulStop> newEvent(new ExGracefulStop(callback, usePendingSeek));
            newEvent->stopIsFinal = true;
            newEvent->requireChannelChangeToResume = true;
            newEvent->flushDelivererBuffer = true;
            return newEvent;
        }

        /**
         * Creates a new event that completes when the Idle/SeekableIdle state is reached
         * @param callback Callback for notifying host when context is completed
         * @param discardBuffered Set to true if the deliverer buffer should be flushed
         * @param discardMetadata Set to true if the playlist should be discarded, ends in Idle state instead of SeekableIdle state
         * @param context SyncContext for the deliverer to flush
         * @returns new event
         */
        static porting::shared_ptr<ExGracefulStop> makeStopRequest(DelivererCallback& callback, bool discardBuffered, bool discardMetadata, SyncContext context, const bool usePendingSeek = true) {
            porting::shared_ptr<ExGracefulStop> newEvent(new ExGracefulStop(callback, usePendingSeek));
            newEvent->stopIsFinal = false;
            newEvent->requireChannelChangeToResume = discardMetadata;
            newEvent->flushDelivererBuffer = discardBuffered;
            newEvent->flushContext = context;
            return newEvent;
        }

        /**
         * Makes a copy of this event, and moves the promise into the new event.
         * @returns new event that owns the promise linked to the original future.
         */
        porting::shared_ptr<ExGracefulStop> move() {
            porting::shared_ptr<ExGracefulStop> newEvent(new ExGracefulStop(notificationCallback, m_usePendingSeek));
            newEvent->protocol = protocol;
            // moves promise to new event
            newEvent->complete.swap(complete);

            newEvent->stopIsFinal = stopIsFinal;
            newEvent->requireChannelChangeToResume = requireChannelChangeToResume;
            newEvent->flushDelivererBuffer = flushDelivererBuffer;
            newEvent->flushContext = flushContext;
            return newEvent;
        }

        /**
         * @returns a future object that is completed when the event is finished with
         */
        porting::unique_future<void> getFuture() { return complete.get_future(); }

        /**
         * Complete the event, waking up the originator
         */
        void finaliseEvent() { complete.set_value(); }

        /**
         * Notifies Host when flush is complete, normally performed by deliverer.
         * This function is called if the protocol is unavailable.
         */
        void notifySyncContext() {
            flushContext.notifyComplete(notificationCallback);
        }

        virtual const porting::string getName() const { return "ExGracefulStop"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for StartDocumentTransfer
     */
    struct EStartDocumentTransfer : public Event {
    private:
        Uri m_parentUrl;
        UriPair m_requestUrl;
        const MemoryPoolType m_pool;
        IDocumentRequesterProgressNotificator * const m_notificator;
    public:
        EStartDocumentTransfer(MemoryPoolType pool, const UriPair& requestUrl, const Uri& parentUrl, IDocumentRequesterProgressNotificator* notificator)
            : m_parentUrl(parentUrl)
            , m_requestUrl(requestUrl)
            , m_pool(pool)
            , m_notificator(notificator)
        {}
        EStartDocumentTransfer(MemoryPoolType pool, IDocumentRequesterProgressNotificator* notificator)
            : m_pool(pool)
            , m_notificator(notificator)
        {}

        virtual const porting::string getName() const { return "EStartDocumentTransfer"; }

        void setRequestUrl(const UriPair& requestUrl) { m_requestUrl = requestUrl; }
        void setParentUrl(const Uri& parentUrl) { m_parentUrl = parentUrl; }

        const UriPair& getRequestUrl() const { return m_requestUrl; }
        const Uri& getParentUrl() const { return m_parentUrl; }
        MemoryPoolType getPoolType() const { return m_pool; }
        IDocumentRequesterProgressNotificator* getNotificator() const { return m_notificator; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for StartFragmentTransfer
     */
    struct EStartFragmentTransfer : public Event {
    private:
        const MemoryPoolType m_pool;
        IFragmentRequesterProgressNotificator * const m_notificator;
    public:
        Uri parentUrl;
        ByteRangeUri requestUrl;
        PreprocessInfo preprocess;
        State* previousStateToReturn;
        porting::string uniqueIdString;

        EStartFragmentTransfer(MemoryPoolType pool, IFragmentRequesterProgressNotificator* notificator)
            : m_pool(pool)
            , m_notificator(notificator)
            , previousStateToReturn(NULL)
            , uniqueIdString()
        {}

        virtual const porting::string getName() const { return "EStartFragmentTransfer"; }

        MemoryPoolType getPoolType() const { return m_pool; }
        IFragmentRequesterProgressNotificator* getNotificator() const { return m_notificator; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for FragmentPieceReceived
     */
    struct EFragmentPieceReceived : public Event {
        PreprocessContext m_context;

        EFragmentPieceReceived(const PreprocessContext& context, const bool transferIsCompleted = false)
            : m_context(context) {
        }

        virtual const porting::string getName() const { return "EFragmentPieceReceived"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for TransferComplete
     */
    struct ETransferComplete : public Event {
    private:
        const MemoryPoolType m_pool;
        const AbsoluteTimeValue m_completionTime;
        const ABR_ASYNC_RESULT m_reason;
        const int m_statusCode;
        UriRedirection m_urlState;
    public:
        ETransferComplete(MemoryPoolType pool, AbsoluteTimeValue completionTime, ABR_ASYNC_RESULT reason, int statusCode, const UriRedirection& urlState)
            : m_pool(pool)
            , m_completionTime(completionTime)
            , m_reason(reason)
            , m_statusCode(statusCode)
            , m_urlState(urlState)
        {}

        MemoryPoolType getPool() const { return m_pool; }
        AbsoluteTimeValue getCompletionTime() const { return m_completionTime; }
        ABR_ASYNC_RESULT getCompletionReason() const { return m_reason; }
        int getStatusCode() const { return m_statusCode; }
        const UriRedirection& getUrlState() const { return m_urlState; }

        bool successful() const { return m_reason == ABR_ASYNC_RESULT_COMPLETE; }

        porting::string logTransferStatus() {
            bool addStatusCode = false;
            porting::string reason;

            switch(getCompletionReason())
            {
            case ABR_ASYNC_RESULT_COMPLETE:
                addStatusCode = true;
                break;
            case ABR_ASYNC_RESULT_CANCELLED:
                reason = porting::string(" [reason CANCELLED]");
                addStatusCode = true;
                break;
            case ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE:
                reason = porting::string(" [reason NETWORK_UNAVAILABLE]");
                break;
            case ABR_ASYNC_RESULT_SERVER_UNREACHABLE:
                reason = porting::string(" [reason SERVER_UNREACHABLE]");
                break;
            case ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED:
                reason = porting::string(" [reason DNS_LOOKUP_FAILED]");
                break;
            case ABR_ASYNC_RESULT_PROXY_UNREACHABLE:
                reason = porting::string(" [reason PROXY_UNREACHABLE]");
                break;
            default:
                reason = porting::string(" [reason UNKNOWN]");
                break;
            }

            porting::string result = (successful() ? porting::string("Complete for ") : porting::string("Failed for ")) + getUrlState().toString() + reason;
            if(addStatusCode) {
                result += porting::string(" [status code ") + porting::lexical_cast<porting::string>(getStatusCode()) + " ]";
            }
            return result;
        }
    };

    /**
     * Internal event for DocumentTransferComplete
     */
    struct EDocumentTransferComplete : public ETransferComplete {
    private:
        porting::vector<char> m_document;
        IDocumentRequesterProgressNotificator* m_progressNotificator;
    public:

        EDocumentTransferComplete(MemoryPoolType pool,
                                    const AbsoluteTimeValue completionTime,
                                    int statusCode,
                                    const UriRedirection& urlState,
                                    const porting::vector<char>& doc,
                                    IDocumentRequesterProgressNotificator* notifier)
            : ETransferComplete(pool, completionTime, ABR_ASYNC_RESULT_COMPLETE, statusCode, urlState)
            , m_document(doc)
            , m_progressNotificator(notifier)
        {}

        const porting::vector<char>& getDocument() const { return m_document; }
        IDocumentRequesterProgressNotificator* getNotificator() const { return m_progressNotificator; }

        virtual const porting::string getName() const { return "EDocumentTransferComplete"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for DocumentTransferFailed
     */
    struct EDocumentTransferFailed : public ETransferComplete {
    private:
        IDocumentRequesterProgressNotificator* m_progressNotificator;
    public:
        /// @TODO: combine with EDocumentTransferComplete ?

        EDocumentTransferFailed(MemoryPoolType pool,
                                const AbsoluteTimeValue completionTime,
                                ABR_ASYNC_RESULT reason,
                                int statusCode,
                                const UriRedirection& urlState,
                                IDocumentRequesterProgressNotificator* notifier)
            : ETransferComplete(pool, completionTime, reason, statusCode, urlState)
            , m_progressNotificator(notifier)
        {}

        IDocumentRequesterProgressNotificator* getNotificator() const { return m_progressNotificator; }

        virtual const porting::string getName() const { return "EDocumentTransferFailed"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for FragmentTransferComplete
     */
    struct EFragmentTransferComplete : public ETransferComplete {
    private:
        HttpHandleWrapper::Ptr m_handle;
        Fragment m_fragmentPieces;
        BitsPerSecond m_transferRate;
        BitsPerSecond m_Xbitrate;
        IFragmentRequesterProgressNotificator* m_progressNotificator;
        porting::shared_ptr<CsmLicense> m_csmLicense;
        crypt::InitializationVector m_ivOverride;
        Primitive<bool> m_httpDiscontinuityRaised;
    public:
        EFragmentTransferComplete(MemoryPoolType pool,
                                    const AbsoluteTimeValue completionTime,
                                    const HttpHandleWrapper::Ptr& handle,
                                    const UriRedirection& urlState,
                                    int statusCode,
                                    const Fragment& pieces,
                                    const BitsPerSecond transferRate,
                                    const BitsPerSecond xBitrate,
                                    IFragmentRequesterProgressNotificator* notifier,
                                    const porting::shared_ptr<CsmLicense>& license,
                                    crypt::InitializationVector ivOverride,
                                    bool httpDiscontinuityRaised)
            : ETransferComplete(pool, completionTime, ABR_ASYNC_RESULT_COMPLETE, statusCode, urlState)
            , m_handle(handle)
            , m_fragmentPieces(pieces)
            , m_transferRate(transferRate)
            , m_Xbitrate(xBitrate)
            , m_progressNotificator(notifier)
            , m_csmLicense(license)
            , m_ivOverride(ivOverride)
            , m_httpDiscontinuityRaised(httpDiscontinuityRaised)
        {
            LOG_ASSERT(getNotificator() != NULL, getName() + " must have a Notificator");
        }

        HttpHandleWrapper::Ptr getHandle() const { return m_handle; }
        const Fragment& getFragment() const { return m_fragmentPieces; }
        BitsPerSecond getTransferRate() const { return m_transferRate; }
        BitsPerSecond getXBitrate() const { return m_Xbitrate; }
        IFragmentRequesterProgressNotificator* getNotificator() const { return m_progressNotificator; }
        const porting::shared_ptr<CsmLicense>& getCsmLicense() const { return m_csmLicense; }

        virtual const porting::string getName() const { return "EFragmentTransferComplete"; }

        void notifyComplete(const Padding& padding) {
            getNotificator()->fragmentTransferComplete(getCompletionTime(), getHandle(), getFragment(), getTransferRate(), getXBitrate(), padding, getCsmLicense(), m_ivOverride, m_httpDiscontinuityRaised);
        }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for FragmentTransferFailed
     */
    struct EFragmentTransferFailed : public ETransferComplete {
    private:
        HttpHandleWrapper::Ptr m_handle;
        Fragment m_fragmentPieces;
        BitsPerSecond m_transferRate;
        IFragmentRequesterProgressNotificator* m_progressNotificator;
        porting::shared_ptr<CsmLicense> m_csmLicense;
        Primitive<bool> m_internalCancelSizeIssue;
    public:
        /// @TODO: combine with EFragmentTransferComplete ?
        EFragmentTransferFailed(MemoryPoolType pool,
                                AbsoluteTimeValue completionTime,
                                const HttpHandleWrapper::Ptr& handle,
                                const UriRedirection& urlState,
                                ABR_ASYNC_RESULT reason,
                                int statusCode,
                                const Fragment& pieces,
                                const BitsPerSecond transferRate,
                                IFragmentRequesterProgressNotificator* notifier,
                                const porting::shared_ptr<CsmLicense>& license,
                                bool internalCancelSizeIssue)
            : ETransferComplete(pool, completionTime, reason, statusCode, urlState)
            , m_handle(handle)
            , m_fragmentPieces(pieces)
            , m_transferRate(transferRate)
            , m_progressNotificator(notifier)
            , m_csmLicense(license)
            , m_internalCancelSizeIssue(internalCancelSizeIssue)
        {
            LOG_ASSERT(getNotificator() != NULL, getName() + " must have a Notificator");
        }

        HttpHandleWrapper::Ptr getHandle() const { return m_handle; }
        const Fragment& getFragment() const { return m_fragmentPieces; }
        BitsPerSecond getTransferRate() const { return m_transferRate; }
        IFragmentRequesterProgressNotificator* getNotificator() const { return m_progressNotificator; }
        const porting::shared_ptr<CsmLicense>& getCsmLicense() const { return m_csmLicense; }

        virtual const porting::string getName() const { return "EFragmentTransferFailed"; }

        bool getSizeIssueStatus() { return m_internalCancelSizeIssue; }

        void notifyFailed() {
            getNotificator()->fragmentTransferFailed(getCompletionTime(), getHandle(), getCompletionReason(), getStatusCode(), getCsmLicense(), getSizeIssueStatus());
            freeFragment();
        }

        void freeFragment() {
            // failed transfers are freed in reverse order !
            getHandle()->freeFragmentReverse(m_fragmentPieces);
            m_fragmentPieces.clear();
        }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for PreprocessComplete
     */
    class EPreprocessComplete : public Event {
        Primitive<int, PREPROCESSING_NO_CALLBACK> m_callbackResult;
        Primitive<ABR_PREPROCESS_RESULT, ABR_PREPROCESS_RESULT_SUCCESS> m_preprocessStatus;
        // bits we extract from preprocess result;
        Primitive<unsigned int, 0> m_streamId;
        Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> m_referencePts;
        crypt::InitializationVector m_iv;
        //PreprocessInfo preProcessingInfo;
        Primitive<size_t> m_newDataLength;
    public:
        void initialise(const PreprocessInfo& original, size_t length) {
            m_newDataLength = length;
            m_streamId = original.getStreamID();
            m_referencePts = original.getReferencePts();
            m_iv = original.getIV();
        }
        void initialise(const ABR_PREPROCESS_INFO* const afterPreprocess, size_t length) {
            m_newDataLength = length;
            LOG_ASSERT(afterPreprocess != NULL, "Can't have NULL ABR_PREPROCESS_INFO");
            m_streamId = afterPreprocess->streamId;

            PreprocessInfo cleanPreprocess;
            cleanPreprocess.setStreamID(m_streamId);
            cleanPreprocess.updateAfterPreprocess(afterPreprocess);
            // Copy reference PTS
            m_referencePts = cleanPreprocess.getReferencePts();
            // Copy the initialisation vector, it may have changed for bulk-encrypted content
            m_iv = cleanPreprocess.getIV();
        }

        void setStatus(ABR_PREPROCESS_RESULT status, int callbackResult) {
            m_preprocessStatus = status;
            m_callbackResult = callbackResult;
        }
        void setReferencePts(ABR_PTS_90_KHZ pts) { m_referencePts = pts; }

        unsigned int getStreamID() const { return m_streamId; }
        ABR_PTS_90_KHZ getReferencePts() const { return m_referencePts; }
        size_t getNewDataLength() const { return m_newDataLength; }
        ABR_PREPROCESS_RESULT getPreprocessStatus() const { return m_preprocessStatus; }
        const crypt::InitializationVector& getIV() const { return m_iv; }

        int getCallbackResult() const { return m_callbackResult; }

        virtual const porting::string getName() const { return "EPreprocessComplete"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for ReloadPlaylist
     */
    struct EReloadPlaylist : public Event {
        Uri m_parentUrl;
        UriPair m_requestUrl;
        const MemoryPoolType m_pool;
        IDocumentRequesterProgressNotificator * const m_notificator;

        EReloadPlaylist(MemoryPoolType pool, const UriPair& requestUrl, const Uri& parentUrl, IDocumentRequesterProgressNotificator* notificator)
            : m_parentUrl(parentUrl)
            , m_requestUrl(requestUrl)
            , m_pool(pool)
            , m_notificator(notificator)
        {}
        EReloadPlaylist(MemoryPoolType pool, IDocumentRequesterProgressNotificator* notificator)
            : m_pool(pool)
            , m_notificator(notificator)
        {}

        virtual const porting::string getName() const { return "EReloadPlaylist"; }

        void setRequestUrl(const UriPair& requestUrl) { m_requestUrl = requestUrl; }
        void setParentUrl(const Uri& parentUrl) { m_parentUrl = parentUrl; }

        const UriPair& getRequestUrl() const { return m_requestUrl; }
        const Uri& getParentUrl() const { return m_parentUrl; }
        MemoryPoolType getPoolType() const { return m_pool; }
        IDocumentRequesterProgressNotificator* getNotificator() const { return m_notificator; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for network off period
     */
    struct ENetworkOffPeriod : public Event {
        ENetworkOffPeriod() {}
        virtual const porting::string getName() const { return "ENetworkOffPeriod"; }
        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event to check the cancellation completion in case there is no other queued event
     * after protocol has started cancelling the active transfers
     */
    struct ECheckCancelCompletion : public Event {
        virtual const porting::string getName() const { return "ECheckCancelCompletion"; }
        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for sending an Iframe for consumption
     */
    struct EDispatchFrame : public Event {
        HttpHandleWrapper::Ptr handle;

        EDispatchFrame(const HttpHandleWrapper::Ptr& h): handle(h) {}

        virtual const porting::string getName() const { return "EDispatchFrame"; }
        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * External request to handle delivery mode change notifications
     * Protocol will be called with the new mode
     */
    struct ExDeliveryModeChange : public Event {
    private:
        const ABR_DELIVERY_MODE m_deliveryMode;
    public:

        ExDeliveryModeChange(ABR_DELIVERY_MODE deliveryMode) : m_deliveryMode(deliveryMode)
        {}

        ABR_DELIVERY_MODE getMode() const { return m_deliveryMode; }

        virtual const porting::string getName() const { return "ExDeliveryModeChange"; }

        virtual EventResult accept(EventVisitor& v);
    };

    /**
     * Internal event for resetting redirection information for an old playlist when we switch to a new bitrate
     */
    struct EResetRedirection : public Event {
        const Uri uri;

        EResetRedirection(const UriPair& u) : uri(u.absoluteUri) {}
        EResetRedirection(const Uri& u): uri(u) {}

        virtual const porting::string getName() const { return "EResetRedirection"; }
        virtual EventResult accept(EventVisitor& v);
    };
}

#endif // CONTENTEVENTS_H
