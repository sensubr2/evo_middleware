/*
 * Copyright (c) 2013: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: ContentDownloaderStub.h 9673 2014-06-19 14:09:04Z chambero $
 */

#ifndef __CONTENT_DOWNLOADER_STUB_H__
#define __CONTENT_DOWNLOADER_STUB_H__

#include "BandwidthPolicy.h"
#include "BufferReceiver.h"
#include "ContentDownloader.h"

namespace abr {
namespace stubs {

class ContentDownloaderStub : public HttpDownloadCallback {
public:
    void setBandwidthPolicy(abr::BaseBandwidthPolicy &bandwidthPolicy) {}
    void setDeliveryClock(abr::deliverer::DeliveryClock &deliveryClock) {}
    void setBufferReceiver(abr::BufferReceiver &bufferReceiver) {}
    void setDeliveryMode(abr::DeliveryMode &deliveryMode) {}
    virtual ABR_HTTP_HANDLE createHttpContentDownload(const unsigned long maximumMemoryPoolSize) { return 0; }
    virtual void destroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) {}
    virtual void setRequestTimeout(ABR_HTTP_HANDLE downloadHandle, const unsigned int millisecondTimeout) {}
#ifdef ABR_BYTE_RANGE_SUPPORTED
    virtual ABR_DOWNLOAD_STATUS downloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData, const abr_uint64_t *byteRangeOffset, const abr_uint64_t *byteRangeLength) { return (ABR_DOWNLOAD_STATUS)0; }
#else
    virtual ABR_DOWNLOAD_STATUS downloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData) { return (ABR_DOWNLOAD_STATUS)0; }
#endif
    virtual void freeCyclicObjectData(ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry) {}
    virtual ABR_DOWNLOAD_STATUS continueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *totalObjectSize) { return (ABR_DOWNLOAD_STATUS)0; }
    virtual int getPendingDownloadCyclicObjectSize(ABR_HTTP_HANDLE downloadHandle, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) { return 0; }
    virtual int downloadObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char** objectData, unsigned long* objectDataLength) { return 0; }
    virtual void freeObjectData(char* objectData) {}
    virtual void cancelDownload(ABR_HTTP_HANDLE downloadHandle) {}
    virtual void waitForshutdownCalled() {}
    virtual void shutdownCalled() {}
#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
    virtual ABR_HEADER_PARSE_STATUS getResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char* const responseHeader, const char** const responseValue) { return ABR_HEADER_PARSING_NOT_SUPPORTED; }
#endif
};

} //namespace stubs
} //namespace abr

#endif //__CONTENT_DOWNLOADER_STUB_H__
