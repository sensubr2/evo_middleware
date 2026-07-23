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
 * OSQPostPayload is conditionally available because some builds map it to
 * OSQPostPayload_dbg via a macro in ucos.h.
 */
#ifndef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
OS_STATUS OSQPostPayload(OS_EVENT *pevent, ULONG event, void *payload,
                          USHORT payload_size)
{
    return GetInstance<ucos_wrapCommonMock>().OSQPostPayload(pevent, event, payload, payload_size);
}
#endif

OS_STATUS OSQPostPayload_dbg(OS_EVENT *pevent, ULONG event, void *payload,
                              USHORT payload_size, const char *func, ULONG line)
{
    return GetInstance<ucos_wrapCommonMock>().OSQPostPayload_dbg(pevent, event, payload, payload_size, func, line);
}

} /* extern "C" */
