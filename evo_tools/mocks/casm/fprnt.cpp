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
 * fprnt.cpp
 * ============================
 *
 * @brief Mock implementation for security/casm fingerprint L1 tests.
 *        Provides C-level wrappers that delegate to the mock class for
 *        all external dependency functions of fprnt.c.
 */

#include "fprntMock.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Global variable stubs required by fprnt.c but defined externally.
 */
UBYTE *fp_font[] = { NULL };
OS_EVENT *CASM_EV_QUEUE = NULL;

/* -----------------------------------------------------------------------
 * Mocked functions — delegate to SecurityCasm_FprntMock instance
 * ----------------------------------------------------------------------- */

int CORE_PostApplicationEvent(ULONG event, void *payload, int payload_length)
{
    return (GetInstance<SecurityCasm_FprntMock>().CORE_PostApplicationEvent(
                event, payload, payload_length));
}

BOOLEAN CORE_IsFullScreenOSD(void)
{
    return (GetInstance<SecurityCasm_FprntMock>().CORE_IsFullScreenOSD());
}

BOOLEAN CORE_IsInteractiveAppRunning(void)
{
    return (GetInstance<SecurityCasm_FprntMock>().CORE_IsInteractiveAppRunning());
}

HANDLE CORE_MAlloc(ULONG num_bytes)
{
    return (GetInstance<SecurityCasm_FprntMock>().CORE_MAlloc(num_bytes));
}

HANDLE CORE_MLock(const HANDLE handle)
{
    return (GetInstance<SecurityCasm_FprntMock>().CORE_MLock(handle));
}

void CORE_MUnlock(const HANDLE handle)
{
    GetInstance<SecurityCasm_FprntMock>().CORE_MUnlock(handle);
}

void CORE_MFree(const HANDLE handle)
{
    GetInstance<SecurityCasm_FprntMock>().CORE_MFree(handle);
}

void CORE_CancelAlarm(HANDLE handle)
{
    GetInstance<SecurityCasm_FprntMock>().CORE_CancelAlarm(handle);
}

HANDLE CORE_SetAlarm(ULONG delay, void (*AlarmCallback)(HANDLE))
{
    return (GetInstance<SecurityCasm_FprntMock>().CORE_SetAlarm(
                delay, (AlarmCallbackFn)AlarmCallback));
}

TAG CORE_DisplayBitmap(USHORT x, USHORT y, const UBYTE *bitmap)
{
    return (GetInstance<SecurityCasm_FprntMock>().CORE_DisplayBitmap(
                x, y, bitmap));
}

void CORE_ClearBitmap(TAG tag)
{
    GetInstance<SecurityCasm_FprntMock>().CORE_ClearBitmap(tag);
}

UBYTE CORE_GetFrameTime(void)
{
    return (GetInstance<SecurityCasm_FprntMock>().CORE_GetFrameTime());
}

void CORE_GuiAddSimpleGraphicObjectToListFromParms(TAG *object,
                                                   USHORT *parms,
                                                   BOOLEAN fp_scroll,
                                                   FP_ANIM_PROPS *fp_scroll_props)
{
    GetInstance<SecurityCasm_FprntMock>().CORE_GuiAddSimpleGraphicObjectToListFromParms(
        object, parms, fp_scroll, fp_scroll_props);
}

USHORT CORE_GuiDisplayGraphicObject(TAG go_tag)
{
    return (GetInstance<SecurityCasm_FprntMock>().CORE_GuiDisplayGraphicObject(
                go_tag));
}

void *CORE_GuiGetGraphicObjectMemory(TAG go_tag)
{
    return (GetInstance<SecurityCasm_FprntMock>().CORE_GuiGetGraphicObjectMemory(
                go_tag));
}

USHORT CORE_GuiRemoveGraphicObject(TAG go_tag)
{
    return (GetInstance<SecurityCasm_FprntMock>().CORE_GuiRemoveGraphicObject(
                go_tag));
}

int SendCasmEvent(ULONG event_id, void *payload, UBYTE payload_size)
{
    return (GetInstance<SecurityCasm_FprntMock>().SendCasmEvent(
                event_id, payload, payload_size));
}

OS_STATUS OSQPostPayload_dbg(OS_EVENT *pevent, ULONG event, void *payload,
                             USHORT payload_size, const char *func, ULONG line)
{
    return (GetInstance<SecurityCasm_FprntMock>().OSQPostPayload_dbg(
                pevent, event, payload, payload_size, func, line));
}

OS_STATUS OSQPostPayload(OS_EVENT *pevent, ULONG event, void *payload,
                         USHORT payload_size)
{
    return (GetInstance<SecurityCasm_FprntMock>().OSQPostPayload(
                pevent, event, payload, payload_size));
}

UBYTE ReadUbyte(UBYTE *inbytes, USHORT *bits_processed)
{
    return (GetInstance<SecurityCasm_FprntMock>().ReadUbyte(
                inbytes, bits_processed));
}

void WriteUbyte(UBYTE *outbytes, USHORT *bits_processed, UBYTE data)
{
    GetInstance<SecurityCasm_FprntMock>().WriteUbyte(outbytes, bits_processed,
                                                     data);
}

NDS_STATUS FingerprintCanceled(REASON reason)
{
    return (GetInstance<SecurityCasm_FprntMock>().FingerprintCanceled(reason));
}

NDS_STATUS GetFingerprintDelay(NDS_BYTE algorithm_id, NDS_USHORT *delay)
{
    return (GetInstance<SecurityCasm_FprntMock>().GetFingerprintDelay(
                algorithm_id, delay));
}

#ifdef __cplusplus
}
#endif
