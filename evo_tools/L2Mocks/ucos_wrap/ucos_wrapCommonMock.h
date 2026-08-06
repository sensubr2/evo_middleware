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
 * ucos_wrapCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 08-01-2026
 *
 * @brief This file contains the Mock Class header file for GTest L2 Test cases
    for ucos_wrap OS API interfaces. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef UCOS_WRAP_MOCK_HEADER
#define UCOS_WRAP_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "ucos.h"

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

/* Dummy OS_EVENT handle returned by default from OSSemCreate() and OSQCreate().
 * Declared here so that the default ON_CALL actions in the constructor can
 * take its address.  Defined once in ucos_wrapCommonMock.cpp. */
extern OS_EVENT g_ucosWrapDummyEvent;

class ucos_wrapCommonMock : public EvoModuleMock
{
public:
    ucos_wrapCommonMock()
    {
        /* Return a non-null dummy handle by default so that callers that treat
         * a NULL return as a hard failure (e.g. SHIMInitializeAudioDecoder,
         * SHIMPcmPlayerWriteTask) do not bail out prematurely in tests that do
         * not care about OS-primitive creation results. */
        ON_CALL(*this, OSSemCreate(_))
            .WillByDefault(Return(&g_ucosWrapDummyEvent));
        #ifndef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
        ON_CALL(*this, OSQCreate(_, _))
            .WillByDefault(Return(&g_ucosWrapDummyEvent));
        #endif
    }
    virtual ~ucos_wrapCommonMock(){}

    /* Mock API for OS functions */
    MOCK_METHOD(void, OSTimeDly, (USHORT ticks), ());
    MOCK_METHOD(ULONG, OSTimeGet, (), ());
    MOCK_METHOD(OS_STATUS, OSAddTask, (void (*task)(void *pd), UBYTE priority, ULONG *stack_start, USHORT stack_size), ());
    
    /* Mock API for semaphore functions */
    MOCK_METHOD(OS_EVENT*, OSSemCreate, (USHORT value), ());
    MOCK_METHOD(OS_STATUS, OSSemDestroy, (OS_EVENT *pEvent), ());
    MOCK_METHOD(OS_STATUS, OSSemPost, (OS_EVENT *pevent), ());
    MOCK_METHOD(void, OSSemPend, (OS_EVENT *pevent, USHORT timeout, UBYTE *err), ());
    
    /* Mock API for timezone functions */
    MOCK_METHOD(OS_STATUS, OSSetTimeZone, (const char *softLinkPath, const char *timeZone), ());

    /* When UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is defined in ucos.h,
     * OSQPostPayload, OSQCreate, OSQPend and OSSyncResponse macro-expand to
     * their *_dbg counterparts.  Keep the non-dbg mocks under #ifndef so
     * gMock only sees the real (non-macro) symbols.  The *_dbg variants are
     * guarded with #ifdef so they are only compiled in debug-snapshot builds.
     */
    #ifndef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
    MOCK_METHOD(OS_STATUS, OSQPostPayload, (OS_EVENT *pevent, ULONG event, void *payload, USHORT payload_size), ());
    MOCK_METHOD(OS_EVENT*, OSQCreate, (void **start, UBYTE size), ());
    MOCK_METHOD(void*, OSQPend, (OS_EVENT *pevent, USHORT timeout, UBYTE *err), ());
    MOCK_METHOD(OS_STATUS, OSSyncResponse, (void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, USHORT mb_count), ());
    MOCK_METHOD(OS_STATUS, OSQEasyPostSyncTimeout,
                (void *payload, UBYTE payload_size, OS_EVENT *pevent,
                 UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                 ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout), ());
    #endif
    /* Mock API for OS queue/task functions (always real functions in ucos.h). */
    MOCK_METHOD(UBYTE, OSGetTaskID, (), ());
    MOCK_METHOD(OSMsg*, OSGetMsgBuffer, (USHORT length, UBYTE *err), ());
    MOCK_METHOD(void, OSFreeMsgBuffer, (OSMsg *msg), ());
    MOCK_METHOD(OS_STATUS, OSQPostToCore, (ULONG event, void *payload, USHORT payload_size), ());

    /* OSQPost is a real function when UCOS_WRAP_DBG_RESOURCE_SNAPSHOT is not
     * defined; with the flag it becomes a macro expanding to OSQPost_dbg. */
    #ifndef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
    MOCK_METHOD(USHORT, OSQPost, (OS_EVENT *pevent, void *msg, UBYTE source_id, UBYTE dest_id, ULONG message_id), ());
    #endif

    #ifdef UCOS_WRAP_DBG_RESOURCE_SNAPSHOT
    MOCK_METHOD(OS_STATUS, OSQPostPayload_dbg, (OS_EVENT *pevent, ULONG event, void *payload, USHORT payload_size, const char *func, ULONG line), ());
    MOCK_METHOD(OS_EVENT*, OSQCreate_dbg, (void **start, UBYTE size, char *queue_name, ULONG line), ());
    MOCK_METHOD(void*, OSQPend_dbg, (OS_EVENT *pevent, USHORT timeout, UBYTE *err, const char *func, ULONG line), ());
    MOCK_METHOD(OS_STATUS, OSSyncResponse_dbg, (void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, USHORT mb_count, const char *func, ULONG line), ());
    MOCK_METHOD(OS_STATUS, OSQEasyPostSyncTimeout_dbg,
                (void *payload, UBYTE payload_size, OS_EVENT *pevent,
                 UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                 ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout,
                 const char *func, ULONG line), ());
    #endif
};

#endif // UCOS_WRAP_MOCK_HEADER
