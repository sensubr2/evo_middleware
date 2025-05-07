/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef  _MEMLOG_H_
#define  _MEMLOG_H_

#include <string.h>


#include "systemutil_libc.h"

#ifndef MEMORY_DECL_RQ
#define MEMORY_DECL_RQ
#endif /* MEMORY_DECL_RQ */

#ifndef MEMORY_DFUNC_IN
#define MEMORY_DFUNC_IN(MESSAGE)
#endif /* MEMORY_DFUNC_IN */

#ifndef MEMORY_DFUNC_RQ
#define MEMORY_DFUNC_RQ(MESSAGE)   MEMORY_DECL_RQ MEMORY_DFUNC(MESSAGE)
#endif /* MEMORY_DFUNC_RQ */

#ifndef MEMORY_LOG_RQ
#ifdef MEMMAN_LOG_PARAMS
#define MEMORY_LOG_RQ(MESSAGE)     MEMMAN_RQ_Print MESSAGE
#else /* MEMMAN_LOG_PARAMS */
#define MEMORY_LOG_RQ(MESSAGE)
#endif /* MEMMAN_LOG_PARAMS */
#endif /* MEMORY_LOG_RQ */

#if defined(MEMMAN_BREAK_ON_WARN)
#define BREAK_W MEMMAN_BREAKPOINT
#elif defined(MEMMAN_ASSERT_ON_WARN)
#define BREAK_W DIAG_LOG_ASSERT_TRUE(MEMMAN_segId, 0)
#else
#define BREAK_W
#endif /* MEMMAN_BREAK_ON_WARN | MEMMAN_ASSERT_ON_WARN */

#if defined(MEMMAN_BREAK_ON_ERROR)
#define BREAK_E MEMMAN_BREAKPOINT
#elif defined(MEMMAN_ASSERT_ON_ERROR)
#define BREAK_E DIAG_LOG_ASSERT_TRUE(MEMMAN_segId, 0)
#else
#define BREAK_E
#endif /* MEMMAN_BREAK_ON_ERROR | MEMMAN_ASSERT_ON_ERROR */

#if defined(MEMMAN_BREAK_ON_FATAL)
#define BREAK_F MEMMAN_BREAKPOINT
#elif defined(MEMMAN_ASSERT_ON_FATAL)
#define BREAK_F DIAG_LOG_ASSERT_TRUE(MEMMAN_segId, 0)
#else
#define BREAK_F
#endif /* MEMMAN_BREAK_ON_FATAL | MEMMAN_ASSERT_ON_FATAL */

#if (!defined(DIAG_RELEASE) && !defined(__DIAG_RELEASE))

#ifndef MEMMAN_USE_PRINTF

#include "diag_log.h"

extern DIAG_LOG_uiSegmentId_t MEMMAN_segId;
#ifdef MONITOR_AND_LOG_SIZE
extern DIAG_LOG_uiSegmentId_t MEMMAN_sizeSegId;
#endif /* MONITOR_AND_LOG_SIZE */

#ifdef  MEMMAN_MEMBUSTER
extern DIAG_LOG_uiSegmentId_t MEMBUSTER_segId;
#endif  // MEMMAN_MEMBUSTER

extern uint32_t MEMMAN_Memstatus2DiagLevel(uint32_t mask);

#define MEMORY_DFUNC(MESSAGE)   DIAG_DECLARE_FUNCTION(MESSAGE)

#define MEMORY_PRINT_M(MESSAGE) DIAG_LOG_MIL(MEMMAN_segId, MESSAGE)
#define MEMORY_PRINT_I(MESSAGE) DIAG_LOG_INFO(MEMMAN_segId, MESSAGE)
#define MEMORY_PRINT_W(MESSAGE) DIAG_LOG_WARN(MEMMAN_segId, MESSAGE);  BREAK_W
#define MEMORY_PRINT_E(MESSAGE) DIAG_LOG_ERROR(MEMMAN_segId, MESSAGE); BREAK_E
#define MEMORY_PRINT_F(MESSAGE) DIAG_LOG_FATAL(MEMMAN_segId, MESSAGE); BREAK_F

#define MEMORY_PRINT_FN_ENTRY(MESSAGE) DIAG_LOG_FN_ENTRY(MEMMAN_segId)
#define MEMORY_PRINT_FN_EXIT(MESSAGE)  DIAG_LOG_FN_EXIT(MEMMAN_segId, MEMMAN_API_STATUS_OK)
#define MEMORY_PRINT_PARAMS(MESSAGE)  DIAG_LOG_PARAMS(MEMMAN_segId, MESSAGE)

#define MEMORY_PRINT_S(MESSAGE) DIAG_LOG_INFO(MEMMAN_sizeSegId, MESSAGE)

#ifdef  MEMMAN_MEMBUSTER
#define MEMBUSTER_PRINT_M(MESSAGE) DIAG_LOG_MIL(MEMBUSTER_segId, MESSAGE)
#define MEMBUSTER_PRINT_I(MESSAGE) DIAG_LOG_INFO(MEMBUSTER_segId, MESSAGE)
#define MEMBUSTER_PRINT_W(MESSAGE) DIAG_LOG_WARN(MEMBUSTER_segId, MESSAGE);
#define MEMBUSTER_PRINT_E(MESSAGE) DIAG_LOG_ERROR(MEMBUSTER_segId, MESSAGE);
#define MEMBUSTER_PRINT_F(MESSAGE) DIAG_LOG_FATAL(MEMBUSTER_segId, MESSAGE);

#define MEMBUSTER_PRINT_FN_ENTRY(MESSAGE) DIAG_DECLARE_FUNCTION(MESSAGE); DIAG_LOG_FN_ENTRY(MEMBUSTER_segId)
#define MEMBUSTER_PRINT_FN_EXIT(MESSAGE)  DIAG_LOG_FN_EXIT(MEMBUSTER_segId, MEMMAN_API_STATUS_OK)
#define MEMBUSTER_PRINT_PARAMS(MESSAGE)   DIAG_LOG_PARAMS(MEMBUSTER_segId, MESSAGE)
#endif  // MEMMAN_MEMBUSTER

#else /* MEMMAN_USE_PRINTF */

#define MEMORY_DFUNC(MESSAGE)

#define MEMORY_PRINT_M(MESSAGE) { printf MESSAGE; printf("\n"); }
#define MEMORY_PRINT_I(MESSAGE) { printf MESSAGE; printf("\n"); }
#define MEMORY_PRINT_W(MESSAGE) { printf MESSAGE; printf("\n"); BREAK_W}
#define MEMORY_PRINT_E(MESSAGE) { printf MESSAGE; printf("\n"); BREAK_E}
#define MEMORY_PRINT_F(MESSAGE) { printf MESSAGE; printf("\n"); BREAK_F}

#define MEMORY_PRINT_S(MESSAGE) { printf MESSAGE; printf("\n"); }

#define MEMORY_PRINT_FN_ENTRY(MESSAGE)
#define MEMORY_PRINT_FN_EXIT(MESSAGE)
#define MEMORY_PRINT_PARAMS(MESSAGE)   { printf MESSAGE; printf("\n"); }

#endif /* MEMMAN_USE_PRINTF */

#ifdef MEMMAN_LOG_PARAMS
void MEMMAN_RQ_Print(uint8_t req_type, ...);
#endif /* MEMMAN_LOG_PARAMS */

#else /* DIAG_RELEASE */

#define MEMORY_DFUNC(MESSAGE)

#define MEMORY_PRINT_M(MESSAGE)
#define MEMORY_PRINT_I(MESSAGE)
#define MEMORY_PRINT_W(MESSAGE) BREAK_W
#define MEMORY_PRINT_E(MESSAGE) BREAK_E
#define MEMORY_PRINT_F(MESSAGE) BREAK_F

#define MEMORY_PRINT_S(MESSAGE)

#define MEMORY_PRINT_FN_ENTRY(MESSAGE)
#define MEMORY_PRINT_FN_EXIT(MESSAGE)
#define MEMORY_PRINT_PARAMS(MESSAGE)

#endif /* DIAG_RELEASE */

uint32_t MEMMAN_Memstatus2DiagLevel(uint32_t mask);
void MEMMAN_RQ_Init(void);

#ifdef MEMMAN_LOG_BACKTRACE
#define PRINT_MEMMAN_STACK {\
    uint32_t i, framecount;\
    uint8_t *bt[MEMBLOCK_BACKTRACE_LEVEL];\
\
    SYSTEMUTIL_LIBC_Backtrace( bt, MEMBLOCK_BACKTRACE_LEVEL, &framecount );\
\
    for ( i = framecount ; i < MEMBLOCK_BACKTRACE_LEVEL ; i++ )\
        bt[i] = 0U;\
\
    MEMMAN_RQ_Print(RQ_PrintStack,\
        bt[0],\
        bt[1],\
        bt[2],\
        bt[3],\
        bt[4]);\
}
#else
#define PRINT_MEMMAN_STACK
#endif

#endif  /* _MEMLOG_H_ */
