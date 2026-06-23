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
 * fprntMock.h
 * ============================
 *
 * @brief Mock header for security/casm fingerprint L1 tests.
 *        Provides mock class for all external dependencies of fprnt.c.
 */

#ifndef FPRNT_MOCK_H
#define FPRNT_MOCK_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "apicagen.h"
#include "_n3t008.h"
#include "ca_core.h"
#include "gca_int.h"
#include "ucos.h"
#include "n3t044.h"

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

/* Typedef for alarm callback function pointer used in CORE_SetAlarm */
typedef void (*AlarmCallbackFn)(HANDLE);

/* Mock class for all external dependencies of fprnt.c */
class SecurityCasm_FprntMock : public EvoModuleMock
{
public:
    virtual ~SecurityCasm_FprntMock() {}

    MOCK_METHOD(int, CORE_PostApplicationEvent,
                (ULONG event, void *payload, int payload_length), ());
    MOCK_METHOD(BOOLEAN, CORE_IsFullScreenOSD, (), ());
    MOCK_METHOD(BOOLEAN, CORE_IsInteractiveAppRunning, (), ());
    MOCK_METHOD(HANDLE, CORE_MAlloc, (ULONG num_bytes), ());
    MOCK_METHOD(HANDLE, CORE_MLock, (const HANDLE handle), ());
    MOCK_METHOD(void, CORE_MUnlock, (const HANDLE handle), ());
    MOCK_METHOD(void, CORE_MFree, (const HANDLE handle), ());
    MOCK_METHOD(void, CORE_CancelAlarm, (HANDLE handle), ());
    MOCK_METHOD(HANDLE, CORE_SetAlarm,
                (ULONG delay, AlarmCallbackFn AlarmCallback), ());
    MOCK_METHOD(TAG, CORE_DisplayBitmap,
                (USHORT x, USHORT y, const UBYTE *bitmap), ());
    MOCK_METHOD(void, CORE_ClearBitmap, (TAG tag), ());
    MOCK_METHOD(UBYTE, CORE_GetFrameTime, (), ());
    MOCK_METHOD(void, CORE_GuiAddSimpleGraphicObjectToListFromParms,
                (TAG *object, USHORT *parms,
                 BOOLEAN fp_scroll, FP_ANIM_PROPS *fp_scroll_props), ());
    MOCK_METHOD(USHORT, CORE_GuiDisplayGraphicObject, (TAG go_tag), ());
    MOCK_METHOD(void *, CORE_GuiGetGraphicObjectMemory, (TAG go_tag), ());
    MOCK_METHOD(USHORT, CORE_GuiRemoveGraphicObject, (TAG go_tag), ());
    MOCK_METHOD(int, SendCasmEvent,
                (ULONG event_id, void *payload, UBYTE payload_size), ());
    MOCK_METHOD(OS_STATUS, OSQPostPayload_dbg,
                (OS_EVENT *pevent, ULONG event, void *payload,
                 USHORT payload_size, const char *func, ULONG line), ());
    MOCK_METHOD(OS_STATUS, OSQPostPayload,
                (OS_EVENT *pevent, ULONG event, void *payload,
                 USHORT payload_size), ());
    MOCK_METHOD(UBYTE, ReadUbyte,
                (UBYTE *inbytes, USHORT *bits_processed), ());
    MOCK_METHOD(void, WriteUbyte,
                (UBYTE *outbytes, USHORT *bits_processed, UBYTE data), ());
    MOCK_METHOD(NDS_STATUS, FingerprintCanceled, (REASON reason), ());
    MOCK_METHOD(NDS_STATUS, GetFingerprintDelay,
                (NDS_BYTE algorithm_id, NDS_USHORT *delay), ());
};

#endif /* FPRNT_MOCK_H */
