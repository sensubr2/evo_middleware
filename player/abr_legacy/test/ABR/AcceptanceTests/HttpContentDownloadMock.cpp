/*
 * Copyright (c) 2011: NDS Limited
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
 * $Id: $
 */
#include "AcceptanceTests.h"
#include "Sequence.h"
#include "CancelDownloadExpectation.h"
#include "DownloadCyclicObjectExpectation.h"
#include "DownloadObjectExpectation.h"
#include "FreeCyclicObjectExpectation.h"
#include "FreeObjectDataExpectation.h"
#include "SetRequestTimeoutExpectation.h"

ABR_HTTP_HANDLE AbrCreateHttpContentDownload(ABR_SESSION session, const unsigned long maximumMemoryPoolSize) {
    return (ABR_HTTP_HANDLE)AbrGetUserData(session);
}

void AbrDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) {
}

void AbrSetRequestTimeout(ABR_HTTP_HANDLE downloadHandle, const unsigned int millisecondTimeout) {
    abr::test::SetRequestTimeoutExpectation e(millisecondTimeout);
    CHECK(e, downloadHandle);
}

ABR_DOWNLOAD_STATUS AbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY* objectData) {
    const std::string uri(objectURI);
    abr::test::DownloadCyclicObjectExpectation e(uri);

    const abr::test::DownloadCyclicObjectExpectation *const d = CHECK(e, downloadHandle);

    if(d != 0) {
        *objectData = d->getEntry();
    }

    return d != 0 ? d->getReturnCode() : ABR_DOWNLOAD_NOT_CONNECTED;
}

void AbrFreeCyclicObjectData(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY* objectData) {
    abr::test::FreeCyclicObjectExpectation e(*objectData);

    CHECK_DEMUX(e, ::AbrGetUserData(session));
}

int AbrDownloadObject(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength) {
    abr::test::DownloadObjectExpectation e(objectURI);

    const abr::test::DownloadObjectExpectation *const d = CHECK(e, downloadHandle);


    if(d != 0) {
        *objectData = (char*)d->getData();
        *objectDataLength = d->getDataLength();
    }

    return d != 0 ? d->getReturnCode() : ABR_DOWNLOAD_NOT_CONNECTED;
}

void AbrFreeObjectData(ABR_SESSION session, char *objectData) {
    abr::test::FreeObjectDataExpectation e(objectData);

    CHECK(e, ::AbrGetUserData(session));
}

void AbrCancelDownload(ABR_HTTP_HANDLE downloadHandle) {
    abr::test::CancelDownloadExpectation e;

    if(CHECK(e, downloadHandle)) {
        reinterpret_cast<abr::test::Sequence *>(downloadHandle)->cancelDownload();
    }
}

ABR_DOWNLOAD_STATUS AbrContinueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long minimumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) {
    return ABR_DOWNLOAD_BAD_HTTP_HANDLE;
}

int AbrGetPendingDownloadCyclicObjectSize(ABR_HTTP_HANDLE downloadHandle, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) {
    return 0;
}
