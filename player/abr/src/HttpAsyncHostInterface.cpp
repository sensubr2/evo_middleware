/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "HttpAsyncContentDownload.h"
#include "AsyncBridgeBase.h"
#include "SessionLogGuard.h"

// This file implements the Host callbacks for the Consumer lib
extern "C" {
    // forward the call up to the Content Receiver and then enqueue them

    size_t AbrAsyncHttpResponseReceived(ABR_SESSION session, ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, const int statusCode) {
        using namespace abr;
        SessionLogGuard logGuard(session, "HTTP");
        FrequentUserCallLogger logCall("AbrAsyncHttpResponseReceived", session, handle, context, statusCode);
        AsyncBridgeBase* base = reinterpret_cast<AsyncBridgeBase*>(session);
        size_t rv = base->asyncHttpResponseReceived(handle, context, statusCode);
        return logCall.returnValue(rv);
    }

    void AbrAsyncHttpDataReceived(ABR_SESSION session, ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
        using namespace abr;
        SessionLogGuard logGuard(session, "HTTP");
        FrequentUserCallLogger logCall("AbrAsyncHttpDataReceived", session, handle, context, objectData, status);
        AsyncBridgeBase* base = reinterpret_cast<AsyncBridgeBase*>(session);
        base->asyncHttpDataReceived(handle, context, objectData, status);
    }

    void AbrAsyncTransferComplete(ABR_SESSION session, ABR_HTTP_HANDLE handle, ABR_HTTP_REQUEST_CONTEXT context, const ABR_ASYNC_RESULT reason) {
        using namespace abr;
        SessionLogGuard logGuard(session, "HTTP");
        FrequentUserCallLogger logCall("AbrAsyncTransferComplete", session, handle, context, reason);
        AsyncBridgeBase* base = reinterpret_cast<AsyncBridgeBase*>(session);
        base->asyncTransferComplete(handle, context, reason);
    }


    void AbrAsyncObjectDataFreed(ABR_SESSION session, ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const size_t sizeFreed) {
        using namespace abr;
        SessionLogGuard logGuard(session, "HTTP");
        FrequentUserCallLogger logCall("AbrAsyncObjectDataFreed", session, handle, type, sizeFreed);
        AsyncBridgeBase* base = reinterpret_cast<AsyncBridgeBase*>(session);
        base->asyncObjectDataFreed(handle, type, sizeFreed);
    }

} // extern "C" // LCOV_EXCL_LINE
