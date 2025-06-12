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

#include "HttpAsyncContentDownload.h"

#include "AsyncHandle.h"
#include "HttpCurlUtils.h"
#include "ParallelTransferManager.h"

using namespace abr;

curl::AsyncHandle::AsyncHandle(abr::porting::shared_ptr<IMemoryPool>& pool)
    : InternalHandle(RequiredType)
    , m_memoryPool(pool)
    , m_activePool(MEMORY_POOL)
{
    LOG_LOW("Constructed Async Handle: " + porting::lexical_cast<porting::string>(this));
}
curl::AsyncHandle::~AsyncHandle() {
    LOG_LOW("Destroyed Async Handle: " + porting::lexical_cast<porting::string>(this));
}

bool curl::AsyncHandle::freeData(const OBJECT_TYPE type, ABR_HTTP_TRANSFER_PIECE *objectData, bool notify) {
    bool freed = false;
    {
        porting::mutex::scoped_lock lock(m_mutex);
        switch(type) {
        case MEMORY_POOL:
            freed = m_memoryPool->releaseFromPool(*objectData);
            break;
        case INTERMEDIATE_BUFFER: // nothing to do
            freed = true;
            break;
        };
        if(m_outOfMemory) {
            ParallelTransferManager::getInstance().requestUnpause(this);
        }
    }
    if(notify) {
        ::AbrAsyncObjectDataFreed(m_session, toHandle(), type, objectData->dataByteCount);
    }
    return freed;
}

bool curl::AsyncHandle::headersComplete() {
    long statusCode = 0;
    {
        abr::porting::mutex::scoped_lock lock(m_mutex);
        m_easy->getResult<CURLINFO_RESPONSE_CODE>(&statusCode);
    }
    size_t preferedChunkSize = ::AbrAsyncHttpResponseReceived(m_session, toHandle(), statusCode);
    LOG_LOW("AbrAsyncHttpResponseReceived returned: " + porting::lexical_cast<porting::string>(preferedChunkSize));
    {
        abr::porting::mutex::scoped_lock lock(m_mutex);
        m_headers.clear();
        if(preferedChunkSize > 0) {
            // limit curl internal buffer size, the write function will be called with small amount of data each time
            setBufferSize(toHandle(), preferedChunkSize);
        }
    }
    return (preferedChunkSize > 0);
}

size_t curl::AsyncHandle::dataReceived(ABR_HTTP_TRANSFER_PIECE piece) {

    IMemoryPool::Pieces poolData;
    abr::porting::mutex::scoped_lock lock(m_mutex);
    LOG_LOW("http request got " + porting::lexical_cast<porting::string>(piece.dataByteCount) + " bytes starting from " + porting::lexical_cast<porting::string>(static_cast<void*>(piece.data)));

    switch(m_activePool) {
    case MEMORY_POOL:
        poolData = m_memoryPool->copyIntoPool(piece.data, piece.dataByteCount);
        break;
    case INTERMEDIATE_BUFFER: // directly use data from curl, don't store it here
        {
            poolData.push_back(piece);
        }
        break;
    };

    if(poolData.empty()) {
        m_outOfMemory = true;
        LOG_LOW("pausing http request, out of memory");
        m_isPaused = true;
        lock.unlock();
        ::AbrAsyncHttpDataReceived(m_session, toHandle(), NULL, ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE);
        return CURL_WRITEFUNC_PAUSE;
    } else {
        m_outOfMemory = false;
        lock.unlock();
        const size_t lastPiece = poolData.size() - 1;
        for(size_t pos = 0; pos < lastPiece; ++pos) {
            ::AbrAsyncHttpDataReceived(m_session, toHandle(), &poolData[pos], ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME);
        }
        ::AbrAsyncHttpDataReceived(m_session, toHandle(), &poolData[lastPiece], ABR_ASYNC_PROGRESS_IO_PENDING);
        return piece.dataByteCount;
    }
}

void curl::AsyncHandle::finishDownload() {
    abr::porting::mutex::scoped_lock lock(m_mutex);

    switch(m_activePool) {
    case MEMORY_POOL:
        m_memoryPool->finishDownload();
        break;
    case INTERMEDIATE_BUFFER:
        // nothing to do
        break;
    };
}

void curl::AsyncHandle::transferComplete(CURLcode status) {
    finishDownload();

    switch(status)
    {
    case CURLE_OK:
        LOG_LOW("Http transfer complete OK");
        ::AbrAsyncTransferComplete(m_session, toHandle(), ABR_ASYNC_RESULT_COMPLETE);
        break;
    case CURLE_URL_MALFORMAT:
    case CURLE_COULDNT_RESOLVE_PROXY:
    case CURLE_COULDNT_RESOLVE_HOST:
        LOG_LOW("Http transfer failed dns/host");
        ::AbrAsyncTransferComplete(m_session, toHandle(), ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED);
        break;
    case CURLE_ABORTED_BY_CALLBACK: // read callback aborted request
    case CURLE_WRITE_ERROR:         // write callback aborted the request
        LOG_LOW("Http transfer cancelled");
        ::AbrAsyncTransferComplete(m_session, toHandle(), ABR_ASYNC_RESULT_CANCELLED);
        break;
    case CURLE_FAILED_INIT:
    case CURLE_NOT_BUILT_IN:
    case CURLE_COULDNT_CONNECT:
    case CURLE_INTERFACE_FAILED:
        LOG_LOW("Http transfer failed network");
        ::AbrAsyncTransferComplete(m_session, toHandle(), ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE);
        break;
    case CURLE_OPERATION_TIMEDOUT:
    case CURLE_TOO_MANY_REDIRECTS:
    default:
        LOG_LOW("Http transfer failed server");
        ::AbrAsyncTransferComplete(m_session, toHandle(), ABR_ASYNC_RESULT_SERVER_UNREACHABLE);
        break;
    };
}

bool curl::AsyncHandle::transferContinuing() {
    ::AbrAsyncHttpDataReceived(m_session, toHandle(), NULL, ABR_ASYNC_PROGRESS_IO_PENDING);
    return InternalHandle::transferContinuing();
}

void curl::AsyncHandle::transferReportProgress() {
    ::AbrAsyncHttpDataReceived(m_session, toHandle(), NULL, ABR_ASYNC_PROGRESS_IO_PENDING);
}
