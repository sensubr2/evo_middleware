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
 * ucos_wrapCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 08-01-2026
 *
 * @brief This file contains the Mock Class for GTest L2 Test cases
    for ucos_wrap OS APIs. It uses Unique class object to handle C to CPP call transition.
 */

#include "ucos_wrapCommonMock.h"

/* Non-null dummy OS_EVENT used as the default return value for OSSemCreate()
 * and OSQCreate() so tests that do not override these mocks receive a valid
 * handle instead of nullptr. */
OS_EVENT g_ucosWrapDummyEvent = {};

extern "C"
{

void OSTimeDly(USHORT ticks)
{
    GetInstance<ucos_wrapCommonMock>().OSTimeDly(ticks);
}

ULONG OSTimeGet()
{
    return GetInstance<ucos_wrapCommonMock>().OSTimeGet();
}

OS_STATUS OSAddTask(void (*task)(void *pd), UBYTE priority, ULONG *stack_start, USHORT stack_size)
{
    return GetInstance<ucos_wrapCommonMock>().OSAddTask(task, priority, stack_start, stack_size);
}

/* Mock Function Implementation - Semaphore Functions */
OS_EVENT *OSSemCreate(USHORT value)
{
    return GetInstance<ucos_wrapCommonMock>().OSSemCreate(value);
}

OS_STATUS OSSemDestroy(OS_EVENT *pEvent)
{
    return GetInstance<ucos_wrapCommonMock>().OSSemDestroy(pEvent);
}

OS_STATUS OSSemPost(OS_EVENT *pevent)
{
    return GetInstance<ucos_wrapCommonMock>().OSSemPost(pevent);
}

void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    GetInstance<ucos_wrapCommonMock>().OSSemPend(pevent, timeout, err);
}

/* Mock Function Implementation - Timezone Functions */
OS_STATUS OSSetTimeZone(const char *softLinkPath, const char *timeZone)
{
    return GetInstance<ucos_wrapCommonMock>().OSSetTimeZone(softLinkPath, timeZone);
}

/* Mock Function Implementation - OS Queue Posting Functions.
 * OSQPostPayload, OSQCreate, OSQPend and OSSyncResponse are conditionally
 * available because some builds map them to *_dbg variants via macros in
 * ucos.h.  Guard each implementation with the same #ifndef used in the
 * header so the linker only sees one definition.
 */
#ifndef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
OS_STATUS OSQPostPayload(OS_EVENT *pevent, ULONG event, void *payload,
                          USHORT payload_size)
{
    return GetInstance<ucos_wrapCommonMock>().OSQPostPayload(pevent, event, payload, payload_size);
}

OS_EVENT *OSQCreate(void **start, UBYTE size)
{
    return GetInstance<ucos_wrapCommonMock>().OSQCreate(start, size);
}

void *OSQPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    return GetInstance<ucos_wrapCommonMock>().OSQPend(pevent, timeout, err);
}

OS_STATUS OSSyncResponse(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                          UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                          USHORT mb_count)
{
    return GetInstance<ucos_wrapCommonMock>().OSSyncResponse(payload, payload_size,
                                                              pevent, source_id, dest_id,
                                                              msg_ev, mb_count);
}

OS_STATUS OSQEasyPostSyncTimeout(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                                 UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                                 ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz,
                                 USHORT timeout)
{
    return GetInstance<ucos_wrapCommonMock>().OSQEasyPostSyncTimeout(payload, payload_size,
                                                                     pevent, source_id,
                                                                     dest_id, msg_ev,
                                                                     ret_ev, ret_pl,
                                                                     ret_pl_sz, timeout);
}
#endif

/* Mock Function Implementation - Debug (_dbg) Queue Functions.
 * These are only compiled when UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is defined,
 * i.e. when ucos.h redirects OSQPostPayload/OSQCreate/OSQPend/OSSyncResponse
 * to their *_dbg counterparts via macros.
 */
#ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
OS_STATUS OSQPostPayload_dbg(OS_EVENT *pevent, ULONG event, void *payload,
                              USHORT payload_size, const char *func, ULONG line)
{
    return GetInstance<ucos_wrapCommonMock>().OSQPostPayload_dbg(pevent, event, payload, payload_size, func, line);
}

OS_EVENT *OSQCreate_dbg(void **start, UBYTE size, char *queue_name, ULONG line)
{
    return GetInstance<ucos_wrapCommonMock>().OSQCreate_dbg(start, size, queue_name, line);
}

void *OSQPend_dbg(OS_EVENT *pevent, USHORT timeout, UBYTE *err, const char *func, ULONG line)
{
    return GetInstance<ucos_wrapCommonMock>().OSQPend_dbg(pevent, timeout, err, func, line);
}

OS_STATUS OSSyncResponse_dbg(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                              UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                              USHORT mb_count, const char *func, ULONG line)
{
    return GetInstance<ucos_wrapCommonMock>().OSSyncResponse_dbg(payload, payload_size,
                                                                 pevent, source_id, dest_id,
                                                                 msg_ev, mb_count, func, line);
}

OS_STATUS OSQEasyPostSyncTimeout_dbg(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                                    UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                                    ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz,
                                    USHORT timeout, const char *func, ULONG line)
{
    return GetInstance<ucos_wrapCommonMock>().OSQEasyPostSyncTimeout_dbg(payload, payload_size,
                                                                        pevent, source_id,
                                                                        dest_id, msg_ev,
                                                                        ret_ev, ret_pl,
                                                                        ret_pl_sz, timeout,
                                                                        func, line);
}
#endif /* UCOS_WRAP_DBG_RESOURCE_SNAPSHOT */

/* Mock Function Implementations - OS Queue/Task functions (always real in ucos.h). */
UBYTE OSGetTaskID(void)
{
    return GetInstance<ucos_wrapCommonMock>().OSGetTaskID();
}

OSMsg *OSGetMsgBuffer(USHORT length, UBYTE *err)
{
    return GetInstance<ucos_wrapCommonMock>().OSGetMsgBuffer(length, err);
}

void OSFreeMsgBuffer(OSMsg *msg)
{
    GetInstance<ucos_wrapCommonMock>().OSFreeMsgBuffer(msg);
}

OS_STATUS OSQPostToCore(ULONG event, void *payload, USHORT payload_size)
{
    return GetInstance<ucos_wrapCommonMock>().OSQPostToCore(event, payload, payload_size);
}

#ifndef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
USHORT OSQPost(OS_EVENT *pevent, void *msg, UBYTE source_id, UBYTE dest_id, ULONG message_id)
{
    return GetInstance<ucos_wrapCommonMock>().OSQPost(pevent, msg, source_id, dest_id, message_id);
}
#endif

/*
 * task_sync_sem: global semaphore handle declared extern in secore.c.
 * Defined here so any L2 test linking ucos_wrapCommonMock resolves the
 * symbol without needing to start the SE task.
 */
OS_EVENT *task_sync_sem = NULL;

} /* extern "C" */
