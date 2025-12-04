/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * natqrcodeMock.h
 * ============================
 *
 * @brief This file contains the Mock Class header file for GTest L1 Test
 *        cases for natqrcode.c file. It uses unique class object to handle
 *        C to CPP call transition.
 */

#ifndef NATQRCODE_MOCK_HEADER
#define NATQRCODE_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/* ANSI includes */
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Include natQrCode.h stub header which provides all type definitions needed for L1 testing */
#include "natQrCode.h"

/* Function prototypes for natqrcode.c functions under test */
NATEXPORT jint NATCALL NATQRCODE_natRequestQRCode(NatEnv *env,
    jclass thisClass, jint jRequestType, jbyteArray data, jint len);

NATEXPORT void NATCALL NATQRCODE_natAddQRCodeListener(NatEnv *env,
    jclass thisClass, jobject listener);

NATEXPORT jint NATCALL NATQRCODE_natGetNativeCanvasReference(NatEnv *env,
    jclass thisClass, jobject obj);

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

class epgEngine_natqrcodeMock : public EvoModuleMock
{
public:
    virtual ~epgEngine_natqrcodeMock() {}

    /* Mock methods for external functions */
    MOCK_METHOD(STATUS, ENGAPIRequestQRCode,
        (_in_ USHORT request_type, _in_ UBYTE* data, _in_ USHORT data_length),
        ());
    MOCK_METHOD(void, ENGAPIRegisterQRCodeBMResponseHandler,
        (_in_ QRCodeBMResponseHandler handler, USHORT requestType), ());
    MOCK_METHOD(void, ENGAPIdRegisterQRCodeBMResponseHandler,
        (_in_ QRCodeBMResponseHandler handler, USHORT requestType), ());
    MOCK_METHOD(STATUS, APIDavinci_DestroyCanvas,
        (DavinciCanvas **canvas), ());
};

#endif /* NATQRCODE_MOCK_HEADER */
