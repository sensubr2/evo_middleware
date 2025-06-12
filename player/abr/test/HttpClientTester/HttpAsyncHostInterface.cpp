/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "HttpAsyncContentDownload.h"
#include "HttpClientTester.h"

// This file overrides the default implementation of the Host callbacks in Consumer lib

#ifdef __cplusplus
extern "C" {
#endif

size_t AbrAsyncHttpResponseReceived(ABR_SESSION s, ABR_HTTP_HANDLE h, ABR_HTTP_REQUEST_CONTEXT context, const int statusCode) {
    HandleDetails* hd = reinterpret_cast<HandleDetails*>(s);
    return hd->responseReceived(statusCode);
}

void AbrAsyncHttpDataReceived(ABR_SESSION s, ABR_HTTP_HANDLE h, ABR_HTTP_REQUEST_CONTEXT context, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
    HandleDetails* hd = reinterpret_cast<HandleDetails*>(s);
    hd->dataReceived(objectData, status);
}

void AbrAsyncTransferComplete(ABR_SESSION s, ABR_HTTP_HANDLE h, ABR_HTTP_REQUEST_CONTEXT context, const ABR_ASYNC_RESULT reason) {
    HandleDetails* hd = reinterpret_cast<HandleDetails*>(s);
    hd->transferComplete(reason);
}

void AbrAsyncObjectDataFreed(ABR_SESSION s, ABR_HTTP_HANDLE h, const OBJECT_TYPE type, const size_t sizeFreed) {
    HandleDetails* hd = reinterpret_cast<HandleDetails*>(s);
    hd->dataFreed(type, sizeFreed);
}

#ifdef __cplusplus
}
#endif
