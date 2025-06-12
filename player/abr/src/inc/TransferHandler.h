/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef TRANSFERHANDLER_H
#define TRANSFERHANDLER_H

#include "MemoryManagement.h"

#include "ITransferHandler.h"
#include "UriRedirection.h"
#include "TimeoutModel.h"
#include "TrickModeConfiguration.h"

#include "ByteRangeUri.h"
#include "HttpHandleWrapper.h"

#include "ITransferHandler.h"

namespace abr {
    /// Base abstraction for asynchronous Http transfers
    class TransferHandler
        : public ITransferHandler
        , public Allocatable
    {
        friend class FragmentTransferHandlerTest;

    protected:
        /**
         * Called when headers indicate status code in range [200-299]
         * Subclasses should override and implement extra checks for Http Headers
         * @param handle The Http Handle making this request
         * @param arrivedTime The timestamp when the HttpClient notified us
         * @returns true if the request should contine, false to abort the request
         * @warning Called on HTTP thread(s)
         */
        virtual bool processSuccessful(ABR_HTTP_HANDLE handle, const AbsoluteTimeValue arrivedTime) { return true; }

        /**
         * Called when headers indicate status code in range [300-399]
         * Implements redirection handling
         * @param handle The Http Handle making this request
         * @param arrivedTime The timestamp when the HttpClient notified us
         * @returns true if the request should contine, false to abort the request
         * @warning Called on HTTP thread(s)
         */
        bool processRedirection(ABR_HTTP_HANDLE handle, const int statusCode);

        /**
         * @param handle The Http Handle making this request
         * @param arrivedTime The timestamp when the HttpClient notified us
         * @param statusCode Http Status code from the server
         * @returns true if the request should contine and the body should be downloaded, false to abort the request
         * @warning Called on HTTP thread(s)
         */
        bool filterStatusCode(const AbsoluteTimeValue& arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode);

        /**
         * Resets state in preparation for a new request - used by issueRequest()
         * @param currentTime The timestamp when the request is issued
         * @param compression Type of compression to request
         */
        void prepareForNewRequest(const AbsoluteTimeValue currentTime, HttpCompressionRequirement compression);
        /**
         * Starts a new HTTP transfer
         * @see {AbrAsyncIssueHttpRequest}
         * @param currentTime The timestamp when the request is issued
         * @param type Type of object to download
         * @param compression Type of compression to request
         * @returns ABR_ASYNC_ACTION_PENDING if the request was issued
         */
        ABR_ASYNC_ACTION_RESULT issueRequest(const AbsoluteTimeValue currentTime, OBJECT_TYPE type, HttpCompressionRequirement compression);

        /**
         * A wrapper around HttpHandleWrapper::getResponseHeader
         * only call from responseReceived() or functions called by responseReceived()
         * @param headerName Name of a Http header
         * @param[out] headerValue string that will receive the value of the header, cleared if no header present
         * @returns true if a header value was found
         */
        bool getResponseHeader(const char * const headerName, porting::string& headerValue);

        /// Connection to Async HttpClient
        HttpHandleWrapper::Ptr m_httpClientHandle;

        /// stores redirection information across multiple requests (allowing for multiple redirects)
        UriRedirection m_redirectionState;
        /// Location from redirection response, or empty string if not redirected
        abr::porting::string m_location;
        /// flag for transfer in progress
        Primitive<bool> m_transferInProgress;
        /// Status code from last response, or 0 if no response received
        Primitive<int> m_lastStatusCode;
        /// flag that is set to true if we get a call to responseReceived() and return non-zero, we expect to get data, if false we should not receive data 
        Primitive<bool> m_expectResponse;

        /// Time the request was issued
        Primitive<AbsoluteTimeValue> m_startTime;
        /// Delta between issuing the request and getting Http response back (latency of HttpClient and remote server)
        Primitive<DurationMs> m_requestLatency;

        /// Prefered buffer size for each data transfer callback from Http Client 
        Primitive<size_t, 16384> m_blockSize;

        /// Timeout controller
        porting::auto_ptr<TimeoutModel> m_timeoutModel;

        porting::string m_dateHeader;
        porting::string m_lastModifiedHeader;
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > m_customPrivateHeaders;
        Primitive<porting::uint64_t, 0>  m_contentLength;
        /// Expected size from content length (or from byte-range length if no content length)
        Primitive<porting::uint64_t, 0>  m_expectedDownloadSize;
        /// Total amount downloaded and stored
        Primitive<porting::uint64_t, 0>  m_totalDownloadedSize;
        /// Track the trick mode state for logging purposes
        trick_mode::TrickModeConfiguration m_trickmode;
        /// The minimum time between iframes
        DurationMs m_minTimeBetweenIframes;
        /// Flag if we asked for compressed response
        Primitive<bool> m_compressionRequested;
        /// The current delivery mode
        Primitive<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE_DELIVERING> m_deliveryMode;
        /// Flag which determines if cancellation was due to payload size.
        Primitive<bool, false> m_internalCancelFragmentSizeIssue;
        /// Current download object type.
        Primitive<ABR_DOWNLOAD_OBJECT_TYPE, ABR_DOWNLOAD_OTHER> m_downloadObjectType;

        /**
         * Ends transfer, records statistics in log, corrects completion reasons
         * @param reason Result from HttpClient
         * @param finishedTime Time transfer completed
         * @param[out] transferRate  Final transfer rate
         * @returns Adjusted result
         */
        ABR_ASYNC_RESULT transferFinished(ABR_ASYNC_RESULT reason, AbsoluteTimeValue finishedTime, BitsPerSecond &transferRate);
    
        /**
         * Performs same tests as checkTimeout(), except it will not cancel the request and it will not calculate a time to recheck cancellation
         * @param arrivedTime Time latest piece of data arrived, or current time for timeout check
         * @returns true if a timeout is necessary
         */
        bool isTimeoutRequired(const AbsoluteTimeValue& arrivedTime);
    public:
        // HTTP Headers you might be interested in
        /// Content-Length (http://tools.ietf.org/html/rfc7230#section-3.3.2)
        static const char * const CONTENT_LENGTH;
        /// Location (http://tools.ietf.org/html/rfc7231#section-7.1.2)
        static const char * const LOCATION;
        /// Date (http://tools.ietf.org/html/rfc7231#section-7.1.1.2)
        static const char * const DATE;
        /// Last-Modified (http://tools.ietf.org/html/rfc7232#section-2.2)
        static const char * const LAST_MODIFIED;
        /// X-Bitrate (Octoshape extension)
        static const char * const X_BITRATE;
        /// VGDRM CSM extensions
        /// License (base64 encoded)
        static const char * const X_VGDRM_License;
        /// PTS (decimal integer value giving PTS in 90 KHz clock)
        static const char * const X_VGDRM_PTS;
        /// Indicator for a new IV that shouls now be used in place of the one in the source
        static const char * const X_VGConnect_IV;
        /// Flag to indicate the current pat/pmt/iv should no longer be used and new ones will be sent
        static const char * const X_HN_Discontinuity;

        TransferHandler(const HttpHandleWrapper::Ptr& handle, 
                        porting::auto_ptr<TimeoutModel> model, 
                        trick_mode::TrickModeConfiguration trickmode, 
                        DurationMs minTimeBetweenIframes, 
                        ABR_DELIVERY_MODE deliveryMode = ABR_DELIVERY_MODE_DELIVERING)
            : m_httpClientHandle(handle)
            , m_timeoutModel(model)
            , m_trickmode(trickmode)
            , m_minTimeBetweenIframes(minTimeBetweenIframes)
            , m_deliveryMode(deliveryMode)
        {
        }
        virtual ~TransferHandler() {}

        /// @returns current redirection information for this transfer
        /// @TODO_TechDebt: find better way to store this? 
        UriRedirection& urlState() { return m_redirectionState; }

        /// @returns the status code from last response, or 0 if no response received
        int getLastStatusCode() const { return m_lastStatusCode; }

        /**
         * Checks the current timeout status and cancels the transfer if timeout reached
         * @param arrivedTime Time latest piece of data arrived, or current time for timeout check
         * @returns remaining time until timeout, or -1 if the timeout is overdue
         */
        DurationMs checkTimeout(const AbsoluteTimeValue& arrivedTime);

        /**
         * Get the UTC time from the response associated with this transfer handler (if available)
         * @return said value as a string
         */
        porting::string getResponseTime();

        /**
         * Get the vector of private headers that have been retrieved from the reponse header associated with this transfer (if available)
         * @return said value as a vector of strings
         */
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > getCustomPrivateHeaders();

        /**
         * Notification that the delivery mode has been changed.
         * Used to update whether or not transfer timeouts need to 
         * be checked. */
        void deliveryModeChanged(ABR_DELIVERY_MODE newDeliveryMode);

        /**
         * Starts download with urlState().m_tokenisedUri and the given byte range
         * Queues Cancelled event if request was not started successfully
         * In success and failure cases the final result of the transfer will be signalled through queued events
         * @param currentTime Time the transfer is being started
         * @returns true if the request was issued
         */
        virtual bool beginTransfer(const AbsoluteTimeValue& currentTime) = 0;

        /**
         * Inject failure case into transfer handler - called instead of beginTransfer if request can not be started
         * @param currentTime Time the transfer is being started
         * @param reason Reason given for the transfer failure
         * @param statusCode Status code to deliver in case of Cancelled reason
         */
        virtual bool failTransfer(const AbsoluteTimeValue& currentTime, ABR_ASYNC_RESULT reason, const int statusCode) = 0;

        /**
         * Implements standard handling of redirects and other errors
         * If timeout has elapsed request will be cancelled
         * @see {ITransferHandler::responseReceived}
         * @warning Called on HTTP thread(s)
         */
        virtual size_t responseReceived(ABR_HTTP_HANDLE handle, const int statusCode, const AbsoluteTimeValue arrivedTime);

        /**
         * Implements handling of completed request
         * @see {ITransferHandler::transferComplete}
         * Called on Event thread
         */
        virtual void transferComplete(ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason, const AbsoluteTimeValue arrivedTime) = 0;
    };
}

#endif // URIREDIRECTION_H
