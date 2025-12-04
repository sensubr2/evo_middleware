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
 * natqrcode.cpp
 * ============================
 *
 * @brief This file contains the Mock implementation for GTest L1 Test cases
 *        for natqrcode.c file.
 */

#include "natqrcodeMock.h"

extern "C" {

/* Stub for signal_exception function used by NAT_SIGNAL_EXCEPTION macro */
void signal_exception(Globals *gp, i16 exception_id, MCError info)
{
    /* Stub implementation - does nothing in unit tests */
    (void)gp;
    (void)exception_id;
    (void)info;
}

STATUS ENGAPIRequestQRCode(_in_ USHORT request_type, _in_ UBYTE* data,
    _in_ USHORT data_length)
{
    return GetInstance<epgEngine_natqrcodeMock>()
        .ENGAPIRequestQRCode(request_type, data, data_length);
}

void ENGAPIRegisterQRCodeBMResponseHandler(
    _in_ QRCodeBMResponseHandler handler, USHORT requestType)
{
    GetInstance<epgEngine_natqrcodeMock>()
        .ENGAPIRegisterQRCodeBMResponseHandler(handler, requestType);
}

void ENGAPIdRegisterQRCodeBMResponseHandler(
    _in_ QRCodeBMResponseHandler handler, USHORT requestType)
{
    GetInstance<epgEngine_natqrcodeMock>()
        .ENGAPIdRegisterQRCodeBMResponseHandler(handler, requestType);
}

STATUS APIDavinci_DestroyCanvas(DavinciCanvas **canvas)
{
    return GetInstance<epgEngine_natqrcodeMock>()
        .APIDavinci_DestroyCanvas(canvas);
}

} /* extern "C" */
