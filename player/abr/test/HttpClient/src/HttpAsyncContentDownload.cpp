/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include <fstream>
#include <vector>

#include "HttpTestControls.h"

#include "HttpAsyncContentDownloadInternal.h"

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
        const size_t dataProcessed = h->dataReceived(piece);
        if(dataProcessed != CURL_WRITEFUNC_PAUSE) {
            memset(piece.data, 0xDD, piece.dataByteCount); // ensure this buffer is not used after this call, overwrite it
        } else {
            // this buffer will be stored by curl and reused, can't overwrite it!
        }
        return dataProcessed;
    }
    return 0;
}

int g_httpAsyncUsageFlags = ABR_TEST_HTTP_USE_CIRCULAR_MEMORY | ABR_TEST_HTTP_FREE_ALWAYS_SYNC;

bool useCircularBufferPool() { return (g_httpAsyncUsageFlags & ABR_TEST_HTTP_USE_CIRCULAR_MEMORY) == ABR_TEST_HTTP_USE_CIRCULAR_MEMORY; }
bool useSyncFreeCall() { return (g_httpAsyncUsageFlags & ABR_TEST_HTTP_FREE_ALWAYS_SYNC) == ABR_TEST_HTTP_FREE_ALWAYS_SYNC; }
bool useAsyncFreeCall() { return (g_httpAsyncUsageFlags & ABR_TEST_HTTP_FREE_ALWAYS_ASYNC) == ABR_TEST_HTTP_FREE_ALWAYS_ASYNC; }

extern "C" {

void TestEnableHttpAsyncControl(int flags) {
    curl::LogCurlVersion();
    g_httpAsyncUsageFlags = flags;
    LOG_MILESTONE("Setting usage flags: CircularBuffer=" + (useCircularBufferPool() ? "true" : "false") + " AsyncFree=" + (useAsyncFreeCall() ? "true" : "false"));
}

}


ABR_HTTP_HANDLE DoAbrAsyncCreateHttpContentDownload(const ABR_SESSION session, const unsigned long maximumMemoryPoolSize, 
                                                  const MemoryPoolType memoryPoolType, int *supportedUsage) 
{
    LOG_ASSERT(memoryPoolType != InvalidMemoryPool, "MemoryPoolType must be valid");
    if (memoryPoolType == InvalidMemoryPool) {
        return NULL;
    }

    int usage = 0;
    abr::porting::shared_ptr<IMemoryPool> pool;
    static porting::string poolTypeName[3] = { "Video", "Audio", "Subtitle" };

    curl::LogCurlVersion();
    LOG_MILESTONE("AsyncCreate Http handle for " + poolTypeName[memoryPoolType % 3] + " with size " + porting::lexical_cast<porting::string>(maximumMemoryPoolSize));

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

    return handle->toExternalHandle();
}

ABR_ASYNC_ACTION_RESULT DoAbrAsyncDestroyHttpContentDownload(ABR_HTTP_HANDLE handle) {
    ABR_ASYNC_ACTION_RESULT res = ABR_ASYNC_ACTION_INVALID_HANDLE;

    curl::AsyncHandle* h = curl::GetFromHttpHandle<curl::AsyncHandle>(handle);
    LOG_ASSERT(h != NULL, "AsyncDestroy with null handle");

    if(h != NULL) {
        LOG_MILESTONE("AsyncDestroy Http handle " + porting::lexical_cast<porting::string>(h));
        ParallelTransferManager::getInstance().stop();
        h->removeRef();
        res = ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
    }
    return res;
}

ABR_ASYNC_ACTION_RESULT DoAbrAsyncIssueHttpRequest(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *requestDetails){
    ABR_ASYNC_ACTION_RESULT ret = ABR_ASYNC_ACTION_INVALID_HANDLE;
    
    LOG_ASSERT(requestDetails != NULL, "AsyncRequest with null request");
    if(requestDetails != NULL) {
        curl::AsyncHandle* h = curl::GetFromHttpHandle<curl::AsyncHandle>(handle);
        LOG_ASSERT(h != NULL, "AsyncRequest with null handle");

        if(h != NULL) {
            abr::porting::mutex::scoped_lock lock(h->m_mutex);
            LOG_LOW("AsyncRequest Http handle " + porting::lexical_cast<porting::string>(h) + " url: " + porting::string(requestDetails->objectUrl));
            LOG_ASSERT(h->m_easy.get() == NULL, "AsyncRequest while request in progress");
            if(h->m_easy.get() == NULL) {
                h->m_wasCancelled = false;
                h->m_activePool = type;
                h->m_context = requestDetails->context;
                h->m_initialPadding = requestDetails->initialPadding;
                // create easy, pass to http thread
                createBasicEasyGetRequest(requestDetails->objectUrl, handle, dataReceivedCallback, headersReceivedThreadedCallback, NULL);

                // asynchronous code is expecting to get normal headers on HTTP errors
                *h->m_easy << curl::EasyBoolOptionSetter<CURLOPT_FAILONERROR, false>();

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

                ParallelTransferManager::getInstance().startNewRequest(h);
                ret = ABR_ASYNC_ACTION_PENDING;
            }
        }
    }
    return ret;
}

ABR_ASYNC_ACTION_RESULT DoAbrAsyncCancelHttpRequest(ABR_HTTP_HANDLE handle) {
    ABR_ASYNC_ACTION_RESULT res = ABR_ASYNC_ACTION_INVALID_HANDLE;
    // pass cancellation to http thread, interrupt if sleeping
    curl::AsyncHandle* h = curl::GetFromHttpHandle<curl::AsyncHandle>(handle);
    LOG_ASSERT(h != NULL, "AsyncCancel with null handle");

    if (h) {
        abr::porting::mutex::scoped_lock lock(h->m_mutex);
        if(!h->m_wasCancelled) {
            if(h->m_easy.get()) {
                LOG_LOW("AsyncCancel Http handle " + porting::lexical_cast<porting::string>(h));
                LOG_ASSERT(ParallelTransferManager::getInstance().get_id() != porting::this_thread::get_id(), "Cancellation of Http request came from the same thread");
                h->m_wasCancelled = true;
                ParallelTransferManager::getInstance().requestCancellation(h);
            } else {
                LOG_MESSAGE("AsyncCancel already finished for Http handle " + porting::lexical_cast<porting::string>(h));
            }
        } else {
            LOG_MESSAGE("AsyncCancel duplicate request for Http handle " + porting::lexical_cast<porting::string>(h));
        }
        res = ABR_ASYNC_ACTION_PENDING;
    }
    return res;
}

ABR_ASYNC_ACTION_RESULT DoAbrAsyncUpdateDataReceived(ABR_HTTP_HANDLE handle) {
    ABR_ASYNC_ACTION_RESULT res = ABR_ASYNC_ACTION_INVALID_HANDLE;
    // flag request for update, interrupt http thread if sleeping
    curl::AsyncHandle* h = curl::GetFromHttpHandle<curl::AsyncHandle>(handle);
    LOG_ASSERT(h != NULL, "AsyncUpdate with null handle");

    if (h) {
        abr::porting::mutex::scoped_lock lock(h->m_mutex);
        LOG_LOW("AsyncUpdate Http handle " + porting::lexical_cast<porting::string>(h));
        ParallelTransferManager::getInstance().requestUpdate(h);
        res = ABR_ASYNC_ACTION_PENDING;
    }
    return res;
}


ABR_ASYNC_ACTION_RESULT DoAbrAsyncFreeMultipleObjectData(ABR_HTTP_HANDLE downloadHandle, const OBJECT_TYPE type, const ABR_HTTP_TRANSFER_PIECE *objectData, size_t objectCount) {
    ABR_ASYNC_ACTION_RESULT res = ABR_ASYNC_ACTION_INVALID_HANDLE;
    curl::AsyncHandle* h = curl::GetFromHttpHandle<curl::AsyncHandle>(downloadHandle);
    LOG_ASSERT(h != NULL, "AsyncFree with null handle");
    LOG_ASSERT(objectData != NULL, "AsyncFree with null objectData");
    LOG_ASSERT(objectCount != 0, "AsyncFree with zero objectCount");

    if(objectData != NULL) {
        for(size_t i = 0; i < objectCount; ++i) {
            if(objectData[i].data != NULL) {
                // shouldn't use this data once the call is made, overwrite to make it obvious if someone still has a pointer to this data
                memset(objectData[i].data, 0xAA, objectData[i].dataByteCount);
            }
        }
    }

    if(h != NULL && objectData != NULL && objectCount > 0) {
        if(useAsyncFreeCall()) {
            LOG_LOW("AsyncFree completing asynchronously with Http handle " + porting::lexical_cast<porting::string>(h));
            // queue free for other thread
            abr::porting::mutex::scoped_lock lock(h->m_mutex);
            ParallelTransferManager::getInstance().requestTriggerFree(h, type, objectData, objectCount);
            res = ABR_ASYNC_ACTION_PENDING;
        } else {
            LOG_LOW("AsyncFree completing synchronously with Http handle " + porting::lexical_cast<porting::string>(h));
            porting::vector<ABR_HTTP_TRANSFER_PIECE> pieces(objectData, objectData + objectCount);
            if(!h->freeData(type, pieces, false)) {
                LOG_ERROR("AsyncFree failed! Http handle " + porting::lexical_cast<porting::string>(h));
            }
            // what if it failed?
            res = ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
        }
    }
    return res;
}

ABR_ASYNC_ACTION_RESULT DoAbrAsyncIssueLocalHttpRequest(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *requestDetails){
    ABR_ASYNC_ACTION_RESULT ret = ABR_ASYNC_ACTION_INVALID_HANDLE;
    LOG_ASSERT(requestDetails != NULL, "AsyncRequest with null request");
    if(requestDetails != NULL) {
        curl::AsyncHandle* h = curl::GetFromHttpHandle<curl::AsyncHandle>(handle);
        LOG_ASSERT(h != NULL, "AsyncRequest with null handle");

        if(h != NULL) {
            ret = ABR_ASYNC_ACTION_PENDING;

            // Open the file
            std::string filename(requestDetails->objectUrl);
            filename = filename.substr(7, filename.length() - 7);
            std::ifstream file(filename.c_str(), std::ios::binary);

            h->m_wasCancelled = false;
            h->m_activePool = type;
            h->m_context = requestDetails->context;

            if (file) {
                // seek to the end of the file to get its length
                file.seekg (0, std::ios::end);
                size_t fileSize = static_cast<size_t>(file.tellg());

                // limit the amount read if request has limit
                if (requestDetails->requestSize != 0) {
                    fileSize = std::min<size_t>(fileSize, requestDetails->requestSize);
                }

                // Go back to the beginning
                file.seekg (requestDetails->startPosition, std::ios::beg);

                // read data as a block:
                std::vector<char> fileBuffer(fileSize);
                file.read(&fileBuffer[0], fileSize);

                // Close the file
                file.close();

                // fake Content-Length header to tell caller how large the file is
                h->m_headers.push_back(abr::porting::make_pair("Content-Length", abr::porting::lexical_cast<abr::porting::string>(fileSize)));

                if(h->headersComplete(200)) {
                    // Trigger transfer complete
                    h->startingDataTransfer();
                    size_t dataProcessed = dataReceivedCallback(&fileBuffer[0], fileSize, 1, h);
                    if(dataProcessed == CURL_WRITEFUNC_PAUSE) {
                        // not enough memory!
                        LOG_ERROR("File doesn't fit in memory pool " + filename.c_str());
                        // stuck
                        h->transferComplete(CURLE_OPERATION_TIMEDOUT);
                    } else {
                        h->transferComplete(CURLE_OK);
                    }
                } else {
                    h->m_headers.clear();
                    h->transferComplete(CURLE_WRITE_ERROR);
                }

            } else {
                LOG_ERROR("Cannot read the file " + filename.c_str());

                // not found response
                h->headersComplete(404);
                // Trigger transfer complete
                h->transferComplete(CURLE_WRITE_ERROR);
            }
        }
    }
    return ret;
}

ABR_HEADER_PARSE_STATUS DoAbrAsyncGetResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue) {
    ABR_HEADER_PARSE_STATUS result = ABR_HEADER_MISSING;
    if (findHeader(downloadHandle,responseHeader,responseValue)) {
        result = ABR_HEADER_PRESENT;
    }
    return result;
}


