/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef HTTP_HANDLE_WRAPPER_H
#define HTTP_HANDLE_WRAPPER_H

#include "HttpAsyncDownloadCallback.h"
#include "AbrCommon.h"

namespace abr {
    // forward declaration of callback adaptor for DownloadableSegment
    struct HttpCallbackAdaptor;

    typedef porting::vector<ABR_HTTP_TRANSFER_PIECE> Fragment;

    // RTTI wrapper to combine callback functions and handle, more useful for passing between classes than raw handle
    class HttpHandleWrapper : public porting::noncopyable, public Allocatable
    {
        // @FIXME: the lifetime of this reference is not strongly tied to this object, potential for disaster?
        HttpAsyncDownloadClient& m_client;
        const ABR_HTTP_HANDLE m_handle;
        const MemoryPoolType m_pool;
        const int m_supportedUsage;
        /// counter to distinguish current and old references to requests, updated whenever a new request is started
        unsigned int m_currentRequestId;
        porting::shared_ptr<HttpCallbackAdaptor> m_adaptor;
        const size_t m_maxBufferSize;
        const unsigned int m_payloadThreshold;

        HttpHandleWrapper(HttpAsyncDownloadClient& client, ABR_HTTP_HANDLE handle, MemoryPoolType pool, int supportedUsage, size_t maxSize, unsigned int payloadThreshold);
    public:
        typedef porting::shared_ptr<HttpHandleWrapper> Ptr;

        static Ptr create(HttpAsyncDownloadClient& client, MemoryPoolType pool, size_t maxSize, unsigned int payloadThreshold) {
            int supportedUsage = 0;
            ABR_HTTP_HANDLE handle = client.createAsyncHttpContentDownload(maxSize, pool, &supportedUsage);
            if( ! ABR_IS_VALID_HTTP_HANDLE(handle) ) {
                LOG_ERROR("Failed to create HTTP Client, unable to download content");
            }
            return Ptr(new HttpHandleWrapper(client, handle, pool, supportedUsage, maxSize, payloadThreshold));
        }

        ABR_HTTP_HANDLE getHttpHandle() const { return m_handle; }

        MemoryPoolType getPool() const { return m_pool; }

        unsigned int getCurrentRequestId() const { return m_currentRequestId; }
        bool matchingRequestId(unsigned int id) const { return m_currentRequestId == id; }

        bool isCircular() const { return (m_supportedUsage & ABR_HTTP_POOL_IS_CIRCULAR) == ABR_HTTP_POOL_IS_CIRCULAR; }

        ~HttpHandleWrapper();

        HttpCallbackAdaptor* getAdaptor();

        size_t getMaxBufferSize() const { return m_maxBufferSize; }
        unsigned int getPayloadThreshold() const { return m_payloadThreshold; }


        /**
         * @see {AbrAsyncIssueHttpRequest}.
         */
        ABR_ASYNC_ACTION_RESULT issueAsyncHttpRequest(OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails) {
            m_currentRequestId += 1;
            return m_client.issueAsyncHttpRequest(m_handle, type, requestDetails);
        }

        /**
         * @see {AbrGetResponseHeader}.
         */
        ABR_HEADER_PARSE_STATUS getResponseHeader(const char *const headerField, const char ** const responseValue) {
            return m_client.getResponseHeader(m_handle, headerField, responseValue);
        }

        /**
         * @see {AbrAsyncUpdateDataReceived}.
         */
        ABR_ASYNC_ACTION_RESULT updateAsyncDataReceived() {
            return m_client.updateAsyncDataReceived(m_handle);
        }

        /**
         * @see {AbrAsyncCancelHttpRequest}.
         */
        ABR_ASYNC_ACTION_RESULT cancelAsyncHttpRequest() {
            return m_client.cancelAsyncHttpRequest(m_handle);
        }

        /**
         * @see {AbrAsyncFreeMultipleObjectData}.
         */
        ABR_ASYNC_ACTION_RESULT freeAsyncMultipleObjectData(const OBJECT_TYPE type, const ABR_HTTP_TRANSFER_PIECE *objectData, size_t objectCount) {
            return m_client.freeAsyncMultipleObjectData(m_handle, type, objectData, objectCount);
        }

        /**
         * Helper for freeing fragments of type MEMORY_POOL
         * Fragments are freed in order if they have just been delivered
         * @param fragment List of fragments to free
         */
        ABR_ASYNC_ACTION_RESULT freeFragment(const Fragment& fragment) {
            ABR_ASYNC_ACTION_RESULT result = ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
            if(!fragment.empty()) {
                result = freeAsyncMultipleObjectData(MEMORY_POOL, &fragment[0], fragment.size());
            }
            return result;
        }

        /**
         * Helper for freeing fragments of type MEMORY_POOL
         * Fragments are freed in reverse if they have just been downloaded
         * @param fragment List of fragments to free in reverse order
         */
        ABR_ASYNC_ACTION_RESULT freeFragmentReverse(const Fragment& fragment) {
            Fragment reversed(fragment.rbegin(), fragment.rend());
            return freeFragment(reversed);
        }

    };
} // namespace abr
#endif // HTTP_HANDLE_WRAPPER_H
