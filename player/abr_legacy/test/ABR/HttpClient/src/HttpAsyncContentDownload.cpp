/*
 * Copyright (c) 2014: Cisco Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the license that you
 * have entered into with Cisco Limited. Use of this material without an express
 * license from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "HttpAsyncContentDownloadInternal.h"

#include "HttpTestControls.h"

#include "AsyncHandle.h"
#include "HttpCurlUtils.h"
#include "ParallelTransferManager.h"

#include "MallocMemoryPool.h"
#include "CircularBufferMemoryPool.h"

using namespace abr;

/**
 * The CURLOPT_WRITEFUNCTION to use for async downloads
 */
size_t dataReceivedCallback(char *ptr, size_t size, size_t nmemb, void *userData) {
    curl::InternalHandle* h = reinterpret_cast<curl::InternalHandle*>(userData);
    if(h != NULL) {
        ABR_HTTP_TRANSFER_PIECE piece = {reinterpret_cast<unsigned char*>(ptr), size*nmemb};
        return h->dataReceived(piece);
    }
    return 0;
}

int g_httpAsyncUsageFlags = ABR_TEST_HTTP_USE_CIRCULAR_MEMORY | ABR_TEST_HTTP_FREE_ALWAYS_SYNC;

extern "C" {

void TestEnableHttpAsyncControl(int flags) {
    g_httpAsyncUsageFlags = flags;
}

}

bool useCircularBufferPool() { return (g_httpAsyncUsageFlags & ABR_TEST_HTTP_USE_CIRCULAR_MEMORY) == ABR_TEST_HTTP_USE_CIRCULAR_MEMORY; }
bool useSyncFreeCall() { return (g_httpAsyncUsageFlags & ABR_TEST_HTTP_FREE_ALWAYS_SYNC) == ABR_TEST_HTTP_FREE_ALWAYS_SYNC; }
bool useAsyncFreeCall() { return (g_httpAsyncUsageFlags & ABR_TEST_HTTP_FREE_ALWAYS_ASYNC) == ABR_TEST_HTTP_FREE_ALWAYS_ASYNC; }

ABR_HTTP_HANDLE DoAbrAsyncCreateHttpContentDownload(const ABR_SESSION session, const unsigned long maximumMemoryPoolSize, 
                                                  const MemoryPoolType memoryPoolType, int *supportedUsage) 
{
    int usage = 0;
    abr::porting::shared_ptr<IMemoryPool> pool;
    static porting::string poolTypeName[3] = {"Video", "Audio", "Subtitle"};

    LOG_MESSAGE("AsyncCreate Http handle for " + poolTypeName[memoryPoolType % 3] + " with size " + porting::lexical_cast<porting::string>(maximumMemoryPoolSize));

    if(useCircularBufferPool()) {
        usage = ABR_HTTP_POOL_IS_CIRCULAR;
        pool.reset(new CircularMemoryPool(maximumMemoryPoolSize));
    } else {
        usage = 0;
        pool.reset(new MallocMemoryPool());
    }

    if (supportedUsage){
        (*supportedUsage) = usage;
    }

    curl::AsyncHandle* handle = new curl::AsyncHandle(pool);

    handle->m_session = session;

    ParallelTransferManager::getInstance().start();

    return reinterpret_cast<ABR_HTTP_HANDLE>(handle);
}

ABR_ASYNC_ACTION_RESULT DoAbrAsyncDestroyHttpContentDownload(ABR_HTTP_HANDLE handle) {
    ABR_ASYNC_ACTION_RESULT res = ABR_ASYNC_ACTION_INVALID_HANDLE;

    curl::AsyncHandle* h = curl::GetFromHttpHandle<curl::AsyncHandle>(handle);
    if(h != NULL) {
        LOG_MESSAGE("AsyncDestroy Http handle " + porting::lexical_cast<porting::string>(h));
        ParallelTransferManager::getInstance().stop();
        h->removeRef();
        res = ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
    } else {
        LOG_ERROR("AsyncDestroy with null handle");
    }
    return res;
}

ABR_ASYNC_ACTION_RESULT DoAbrAsyncIssueHttpRequest(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *requestDetails){
    ABR_ASYNC_ACTION_RESULT ret = ABR_ASYNC_ACTION_INVALID_HANDLE;
    
    if(requestDetails != NULL) {
        curl::AsyncHandle* h = curl::GetFromHttpHandle<curl::AsyncHandle>(handle);
        if(h != NULL) {
            abr::porting::mutex::scoped_lock lock(h->m_mutex);
            LOG_MESSAGE("AsyncRequest Http handle " + porting::lexical_cast<porting::string>(h) + " url: " + porting::string(requestDetails->objectUrl));
            
            h->m_wasCancelled = false;
            h->m_activePool = type;
            // create easy, pass to http thread
            createBasicEasyGetRequest(requestDetails->objectUrl, handle, dataReceivedCallback, headersReceivedCallback, NULL);
            
            if (requestDetails->requestSize != 0) {
                setRequestRange(handle, requestDetails->startPosition, requestDetails->requestSize);
            }

            if(requestDetails->contentEncoding == HttpCompressionGzip && curl::CompressionSupported()) {
                // don't bother with deflate support (not clearly speced) (http://www.gzip.org/zlib/zlib_faq.html#faq38)
                *h->m_easy << curl::EasyOptionSetter<CURLOPT_ACCEPT_ENCODING, const char*>("gzip");
            } else {
                if(requestDetails->contentEncoding == HttpCompressionGzip) {
                    LOG_LOW("Unable to support HTTP Gzip Compression, need to compile curl with zlib support");
                }
                *h->m_easy << curl::EasyOptionSetter<CURLOPT_ACCEPT_ENCODING, const char*>("identity");
            }

            h->m_memoryPool->prepareForNewDownload();
            ParallelTransferManager::getInstance().startNewRequest(h);
            ret = ABR_ASYNC_ACTION_PENDING;
        } else {
            LOG_ERROR("AsyncRequest with null handle");
        }
    } else {
        LOG_ERROR("AsyncRequest with null request");
    }
    return ret;
}

ABR_ASYNC_ACTION_RESULT DoAbrAsyncCancelHttpRequest(ABR_HTTP_HANDLE handle) {
    ABR_ASYNC_ACTION_RESULT res = ABR_ASYNC_ACTION_PENDING;
    // pass cancellation to http thread, interrupt if sleeping
    curl::AsyncHandle* h = curl::GetFromHttpHandle<curl::AsyncHandle>(handle);
    if (h) {
        abr::porting::mutex::scoped_lock lock(h->m_mutex);
        if(!h->m_wasCancelled) {
            LOG_MESSAGE("AsyncCancel Http handle " + porting::lexical_cast<porting::string>(h));
            h->m_wasCancelled = true;
            ParallelTransferManager::getInstance().requestCancellation(h);
        } else {
            LOG_MESSAGE("AsyncCancel duplicate request for Http handle " + porting::lexical_cast<porting::string>(h));
        }
    } else {
        LOG_ERROR("AsyncCancel with null handle");
        res = ABR_ASYNC_ACTION_INVALID_HANDLE;
    }
    return res;
}

ABR_ASYNC_ACTION_RESULT DoAbrAsyncUpdateDataReceived(ABR_HTTP_HANDLE handle) {
    ABR_ASYNC_ACTION_RESULT res = ABR_ASYNC_ACTION_PENDING;
    // flag request for update, interrupt http thread if sleeping
    curl::AsyncHandle* h = curl::GetFromHttpHandle<curl::AsyncHandle>(handle);
    if (h) {
        abr::porting::mutex::scoped_lock lock(h->m_mutex);
        LOG_MESSAGE("AsyncUpdate Http handle " + porting::lexical_cast<porting::string>(h));
        ParallelTransferManager::getInstance().requestUpdate(h);
    } else{
        LOG_ERROR("AsyncUpdate with null handle");
        res = ABR_ASYNC_ACTION_INVALID_HANDLE;
    }
    return res;
}


ABR_ASYNC_ACTION_RESULT DoAbrAsyncFreeObjectData(ABR_HTTP_HANDLE downloadHandle, const OBJECT_TYPE type, ABR_HTTP_TRANSFER_PIECE *objectData){
    ABR_ASYNC_ACTION_RESULT res = ABR_ASYNC_ACTION_INVALID_HANDLE;
    curl::AsyncHandle* h = curl::GetFromHttpHandle<curl::AsyncHandle>(downloadHandle);
    if(h != NULL && objectData != NULL) {
        if(useAsyncFreeCall()) {
            LOG_MESSAGE("AsyncFree completing asynchronously with Http handle " + porting::lexical_cast<porting::string>(h));
            // queue free for other thread
            abr::porting::mutex::scoped_lock lock(h->m_mutex);
            ParallelTransferManager::getInstance().requestTriggerFree(h, type, *objectData);
            res = ABR_ASYNC_ACTION_PENDING;
        } else {
            LOG_MESSAGE("AsyncFree completing synchronously with Http handle " + porting::lexical_cast<porting::string>(h));
            bool freedData = h->freeData(type, objectData, false);
            if(!freedData) {
            }
            // what if it failed?
            res = ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
        }
    } else {
        LOG_ERROR("AsyncFree with null handle");
    }
    return res;
}

