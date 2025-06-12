/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef FAKEASYCHDOWNLOADREQUEST_H
#define FAKEASYCHDOWNLOADREQUEST_H

#include "AbrCommon.h"
#include "HttpTypesAsync.h"
#include "AsyncEventTestFramework.h"

#include <string>
#include <map>

namespace abr {
    namespace test {

        struct IHttpHeaderSetter
        {
            virtual ~IHttpHeaderSetter() {}

            virtual void setHeader(const std::string& headerField, const std::string& headerValue) = 0;
        };
        /**
         * Main interface for providing download data as if a web request was made
         */
        struct IContentProvider
        {
            virtual ~IContentProvider() {}
            
            /**
             * Notification that a new request is starting, used for dynamic content that is not finalised until the request is made
             * @param now Current timestamp
             * @param url Url being requested
             */
            virtual void startingDownloadRequest(AbsoluteTimeValue now, const porting::string& url) = 0;

            virtual void setExtraHeaders(IHttpHeaderSetter& headerSetter) = 0;

            virtual bool noLatency() = 0;

            /**
             * @returns HTTP status code to provide in response
             */
            virtual int getResponseStatusCode() = 0;
            /**
             * @returns Content length, used to generate Content-Length header
             */
            virtual abr_uint64_t getContentLength() = 0;

            /**
             * @returns result to use in AbrAsyncHttpTransferComplete
             */
            virtual ABR_ASYNC_RESULT getTransferResult() = 0;
            
            /**
             * @returns A block of data to provide to the ABR Client
             * @param allocateData True if this request is using the MEMORY_POOL and the piece needs to be freed
             * @param startPosition Initial starting point
             * @param requestSize Total data requested, or zero for all the content
             * @param alreadyProvided Data provided in previous calls to getNextPiece
             */
            virtual ABR_HTTP_TRANSFER_PIECE getNextPiece(bool allocateData, const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) = 0;
            /**
             * @returns The size of the next block of data that will be provided in a getNextPiece call
             * @param startPosition Initial starting point
             * @param requestSize Total data requested, or zero for all the content
             * @param alreadyProvided Data provided in previous calls to getNextPiece
             */
            virtual size_t getNextPieceSize(const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) = 0; 
            /**
             * @returns True if we have provided all the data requested
             * @param requestSize Total data requested, or zero for all the content
             * @param alreadyProvided Data provided in previous calls to getNextPiece
             */
            virtual bool gotAllData(const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) = 0;

            typedef porting::shared_ptr<IContentProvider> Ptr;
            virtual Ptr clone() = 0;
        };

        class TransferSimulation {
            Primitive<porting::int64_t> m_bitsInRequestBlock;
        public:
            /**
             * @returns true if this transfer wants to receive some data
             */
            bool transferInProgress() { return m_bitsInRequestBlock > 0; }
            /**
             * @param bitsRequested Simulate the request for a block of data to be transferred
             * @returns true if this transfer can immediately use the current bandwidth
             */
            bool requestTransferOfBlock(porting::int64_t bitsRequested) { return (m_bitsInRequestBlock += bitsRequested) <= 0; }
            /**
             * @param bitsToTransfer Simulate bits arriving to fill up a requested block
             * @returns true if this block is now completely transferred
             */
            bool doTransfer(porting::int64_t bitsToTransfer) { return (m_bitsInRequestBlock -= bitsToTransfer) <= 0; }
        };
        
        class WebServerBase;

        class ActiveDownloadObject : public TransferSimulation, public IHttpHeaderSetter {
        public:
            typedef porting::shared_ptr<ActiveDownloadObject> Ptr;
        private:
            IContentProvider::Ptr m_contentProvider;
            EventExecutor* m_executor;
    
            const ABR_HTTP_HANDLE m_handle;
            const ABR_HTTP_REQUEST_CONTEXT m_context; /* the context to pass back to requestor with each callback for this request */
            const Primitive<bool> m_allocateData;
            const porting::string m_objectUrl;          /* the request url */
            const abr_uint64_t m_startPosition;     /* the byte offset to use for a ranged HTTP request */
            const abr_uint64_t m_requestSize;       /* the number of bytes from that offset to request */
            std::map<std::string, std::string> m_headers; /* Http headers that the request produced */
            abr_uint64_t m_alreadyProvided;
            Primitive<bool> m_cancelled;
            Primitive<bool> m_networkError;
            Primitive<bool> m_complete;

            static porting::string getContentLength(const IContentProvider::Ptr& contentProvider, abr_uint64_t requestSize);
            
            void requestDataBlock(const Ptr& self, int byteCount);
        public:
            static Ptr queueDownloadStart(const IContentProvider::Ptr& contentProvider, EventExecutor* ee, const WebServerBase* webServer, ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails);
            static void queueDataReceived(const Ptr& download);
            static void doDownloadComplete(ABR_HTTP_HANDLE downloadHandle, ABR_HTTP_REQUEST_CONTEXT context, ABR_ASYNC_RESULT result, AbsoluteTimeValue now);
            static void queueNetworkError(const Ptr& download);

            ActiveDownloadObject(const IContentProvider::Ptr& contentProvider, EventExecutor* ee, const WebServerBase * webServer, ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails);
            
            void responseReceived(const Ptr& self);
            void dataReceived(const Ptr& self);
            void transferComplete(const Ptr& self);
            
            virtual void setHeader(const std::string& headerField, const std::string& headerValue);
            ABR_HEADER_PARSE_STATUS getHeader(const std::string& headerField, const char ** const responseValue);

            void cancel(const Ptr& self);
        };

        extern void ActiveDownloadObjectFinishedDownload(ABR_HTTP_HANDLE downloadHandle);

    } // namespace test
}// namespace abr

#endif // FAKEASYCHDOWNLOADREQUEST_H
