/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "HttpAsyncContentDownload.h"

#include "AsyncHandle.h"
#include "HttpCurlUtils.h"
#include "ParallelTransferManager.h"

using namespace abr;

curl::AsyncHandle::AsyncHandle(abr::porting::shared_ptr<IMemoryPool>& pool)
    : InternalHandle(RequiredType)
    , m_memoryPool(pool)
    , m_activePool(MEMORY_POOL)
    , m_context(NULL)
{
    LOG_LOW("Constructed Async Handle: " + porting::lexical_cast<porting::string>(this));
}
curl::AsyncHandle::~AsyncHandle() {
    LOG_LOW("Destroyed Async Handle: " + porting::lexical_cast<porting::string>(this));
}

bool curl::AsyncHandle::freeData(const OBJECT_TYPE type, porting::vector<ABR_HTTP_TRANSFER_PIECE> &objectData, bool notify) {
    bool freed = false;
    size_t totalByteCount = 0;
    for(porting::vector<ABR_HTTP_TRANSFER_PIECE>::const_iterator piece = objectData.begin(); piece != objectData.end(); ++piece) {
        totalByteCount += piece->dataByteCount;
    }
    {
        porting::mutex::scoped_lock lock(m_mutex);

        switch(type) {
        case MEMORY_POOL:
            freed = m_memoryPool->releaseFromPool(objectData);
            break;
        case INTERMEDIATE_BUFFER: // nothing to do
            freed = true;
            break;
        };
        LOG_LOW("Freed: " + porting::lexical_cast<porting::string>(totalByteCount) +
            " OoM=" + porting::lexical_cast<porting::string>(m_outOfMemory) +
            " Paused=" + porting::lexical_cast<porting::string>(m_isPaused));
        // we have freed some memory, check if we can resume a blocked transfer
        if(m_outOfMemory) {
            // make sure we only send one unpause request to avoid spamming the job queue
            m_outOfMemory = false;
            if(m_isPaused) {
                if(m_easy.get() != NULL) {
                    ParallelTransferManager::getInstance().requestUnpause(this);
                } else {
                    // already finished transfer, can't continue
                }
            } else {
                // should never get here, can't be out of memory but not paused?
                LOG_ERROR("AutoResume of blocked transfer failed!");
            }
        }
    }
    if(notify) {
        ::AbrAsyncObjectDataFreed(m_session, toExternalHandle(), type, totalByteCount);
    }
    return freed;
}

bool curl::AsyncHandle::headersComplete(long statusCode) {
    // called without lock held!
    size_t preferedChunkSize = ::AbrAsyncHttpResponseReceived(m_session, toExternalHandle(), m_context, statusCode);
    LOG_LOW("AbrAsyncHttpResponseReceived returned: " + porting::lexical_cast<porting::string>(preferedChunkSize));
    return (preferedChunkSize > 0);
}

bool curl::AsyncHandle::headersCompleteLocked(abr::porting::mutex::scoped_lock &lock, long statusCode) {
    bool ok = false;
    lock.unlock();
    ok = headersComplete(statusCode);
    lock.lock();
    if(!m_easy) {
        LOG_LOW("easy cancelled while handling headersComplete");
        ok = false;
    }
    return ok;
}

void curl::AsyncHandle::startingDataTransfer() {
    // called with lock held!
    m_headers.clear();
    // The pool aligner ensures the pieces we deliver are aligned for decryption
    m_poolAligner.initialise();
    // The pool ensures blocks are aligned for delivery after removing padding
    // If you are not using a circular buffer then these two alignments conflict if the padding is non-zero
    m_memoryPool->prepareForNewDownload(m_initialPadding);
}

size_t curl::AsyncHandle::dataReceived(ABR_HTTP_TRANSFER_PIECE piece) {

    IMemoryPool::Pieces poolData;
    size_t dataHandled = 0;

    abr::porting::mutex::scoped_lock lock(m_mutex);

    LOG_LOW("Curl dataReceived: " + porting::lexical_cast<porting::string>(piece.dataByteCount));

    switch(m_activePool) {
    case MEMORY_POOL:
        if(m_poolAligner.addData(piece, m_memoryPool)) {
            m_outOfMemory = true;
            LOG_LOW("pausing http request, out of memory while allocating: " + porting::lexical_cast<porting::string>(piece.dataByteCount));
            m_isPaused = true;
            lock.unlock();
            ::AbrAsyncHttpDataReceived(m_session, toExternalHandle(), m_context, NULL, ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE);
            dataHandled = CURL_WRITEFUNC_PAUSE;
        } else {
            poolData = m_poolAligner.getPendingPoolData();
            if(!poolData.empty()) {
                LOG_LOW("Remaindered bytes: " + porting::lexical_cast<porting::string>(m_poolAligner.storedBytes()));
                lock.unlock();
                const size_t lastPiece = poolData.size() - 1;
                for(size_t pos = 0; pos < lastPiece; ++pos) {
                    ::AbrAsyncHttpDataReceived(m_session, toExternalHandle(), m_context, &poolData[pos], ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME);
                }
                ::AbrAsyncHttpDataReceived(m_session, toExternalHandle(), m_context, &poolData[lastPiece], ABR_ASYNC_PROGRESS_IO_PENDING);
            } else {
                // data got stored, but nothing to deliver yet
                LOG_LOW("Stored bytes: " + porting::lexical_cast<porting::string>(m_poolAligner.storedBytes()));
            }
            dataHandled = piece.dataByteCount;
        }
        break;
    case INTERMEDIATE_BUFFER: // directly use data from curl, don't store it here
        lock.unlock();
        ::AbrAsyncHttpDataReceived(m_session, toExternalHandle(), m_context, &piece, ABR_ASYNC_PROGRESS_IO_PENDING);
        dataHandled = piece.dataByteCount;
        break;
    }
    return dataHandled;
}

ABR_HTTP_REQUEST_CONTEXT curl::AsyncHandle::finishDownload() {
    IMemoryPool::Pieces poolData;
    abr::porting::mutex::scoped_lock lock(m_mutex);

    switch(m_activePool) {
    case MEMORY_POOL:
        if(m_poolAligner.hasPendingData()) {
            poolData = m_poolAligner.finalise(m_memoryPool);
            // should always have room here, since space is checked in dataReceived/addData
            assert(!poolData.empty());
            if(poolData.empty()) {
                // failed to deliver data!
                // broken!
                // transfer is complete, can't wait for memory to be freed!
                LOG_ERROR("Can't deliver data but transfer finished, dropping data! " + porting::lexical_cast<porting::string>(m_poolAligner.storedBytes()));
            } else {
                // deliver the data at the end of the function, so we can unlock the mutex
                LOG_LOW("Delivering remaining bytes: " + porting::lexical_cast<porting::string>(m_poolAligner.storedBytes()));
            }
        }
        m_memoryPool->finishDownload();
        break;
    case INTERMEDIATE_BUFFER:
        // nothing to do
        break;
    };

    m_easy.reset();
    
    m_wasCancelled = true;

    ABR_HTTP_REQUEST_CONTEXT context = m_context;
    m_context = NULL;
    
    // deliver last bit of unaligned data
    if(!poolData.empty()) {
        lock.unlock();
        const size_t lastPiece = poolData.size() - 1;
        for(size_t pos = 0; pos < lastPiece; ++pos) {
            ::AbrAsyncHttpDataReceived(m_session, toExternalHandle(), context, &poolData[pos], ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME);
        }
        ::AbrAsyncHttpDataReceived(m_session, toExternalHandle(), context, &poolData[lastPiece], ABR_ASYNC_PROGRESS_IO_PENDING);
    }
    return context;
}

ABR_ASYNC_RESULT mapCurlToAsyncResult(CURLcode status);

ABR_ASYNC_RESULT mapCurlToAsyncResult(CURLcode status) {
    ABR_ASYNC_RESULT asyncResult;
    switch(status)
    {
    case CURLE_OK:
        asyncResult = ABR_ASYNC_RESULT_COMPLETE;
        break;
    case CURLE_URL_MALFORMAT:
    case CURLE_COULDNT_RESOLVE_HOST:
        asyncResult = ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED;
        break;
    case CURLE_ABORTED_BY_CALLBACK: // read callback aborted request
    case CURLE_WRITE_ERROR:         // write callback aborted the request
        asyncResult = ABR_ASYNC_RESULT_CANCELLED;
        break;
    case CURLE_FAILED_INIT:
    case CURLE_NOT_BUILT_IN:
    case CURLE_INTERFACE_FAILED:
        // Curl has no conclusive network availability check?
        // need to use platform specific network checks?
        asyncResult = ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE;
        break;
    case CURLE_COULDNT_RESOLVE_PROXY:
        // technically, this means the proxy DNS lookup failed
        // curl has no mechanism to distinguish between connection to proxy failing and connection to host failing
        asyncResult = ABR_ASYNC_RESULT_PROXY_UNREACHABLE;
        break;
    case CURLE_OPERATION_TIMEDOUT:
    case CURLE_TOO_MANY_REDIRECTS:
    case CURLE_COULDNT_CONNECT:
    default:
        asyncResult = ABR_ASYNC_RESULT_SERVER_UNREACHABLE;
        break;
    }
    LOG_LOW("Mapped Curl code " + porting::lexical_cast<porting::string>(status) + " (" + porting::string(curl_easy_strerror(status)) + ") to ASYNC_RESULT " + porting::lexical_cast<porting::string>(asyncResult));
    return asyncResult;
}

void curl::AsyncHandle::transferComplete(CURLcode status) {
    // m_context gets cleared while holding lock in finishDownload
    ABR_HTTP_REQUEST_CONTEXT context = finishDownload();

    const ABR_ASYNC_RESULT asyncResult = mapCurlToAsyncResult(status);
    switch(asyncResult)
    {
    case ABR_ASYNC_RESULT_COMPLETE:
    default:
        LOG_LOW("Http transfer complete OK");
        break;
    case ABR_ASYNC_RESULT_CANCELLED:
        LOG_LOW("Http transfer cancelled");
        break;
    case ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE:
        LOG_LOW("Http transfer failed network");
        break;
    case ABR_ASYNC_RESULT_SERVER_UNREACHABLE:
        LOG_LOW("Http transfer failed server");
        break;
    case ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED:
        LOG_LOW("Http transfer failed dns/host");
        break;
    case ABR_ASYNC_RESULT_PROXY_UNREACHABLE:
        LOG_LOW("Http transfer failed proxy");
        break;
    }

    ::AbrAsyncTransferComplete(m_session, toExternalHandle(), context, asyncResult);
}

bool curl::AsyncHandle::wasCancelled(ABR_HTTP_REQUEST_CONTEXT& context) {
    abr::porting::mutex::scoped_lock lock(m_mutex);
    context = m_context;
    return m_wasCancelled;
}

bool curl::AsyncHandle::transferContinuing() {
    ABR_HTTP_REQUEST_CONTEXT context;
    if(!wasCancelled(context)) {
        ::AbrAsyncHttpDataReceived(m_session, toExternalHandle(), context, NULL, ABR_ASYNC_PROGRESS_IO_PENDING);
        return InternalHandle::transferContinuing();
    } else {
        return false;
    }
}

void curl::AsyncHandle::transferReportProgress() {
    ABR_HTTP_REQUEST_CONTEXT context;
    if(!wasCancelled(context)) {
        ::AbrAsyncHttpDataReceived(m_session, toExternalHandle(), context, NULL, ABR_ASYNC_PROGRESS_IO_PENDING);
    }
}
