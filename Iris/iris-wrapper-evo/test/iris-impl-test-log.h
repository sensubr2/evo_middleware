/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IRIS-IMPL
*  Task/Module Name    :  test
*  File Name           :  iris-impl-test-log.h
*  Author              :
*  Originated          :
*  Description         :
*
******************************************************************************/

#ifndef _IRIS_IMPL_TEST_LOG_H_
#define _IRIS_IMPL_TEST_LOG_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include <stdio.h>      /* For 'printf' */


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/



/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

/* TODO: SafeC not yet supported, so replace 'printf_s' with 'printf' */
#define printf_s printf

/* utility logging macros for use in test */
#define TEST_PRINTF_NOCRLF(LOG_LEVEL, FMT, ...) printf_s("TEST: !%s M:%s F:%s L:%d > " FMT, LOG_LEVEL, __FILE__, __FUNCTION__, __LINE__, ## __VA_ARGS__)
#define TEST_PRINTF(LOG_LEVEL, FMT, ...) TEST_PRINTF_NOCRLF(LOG_LEVEL, FMT, ##__VA_ARGS__); printf("\n")

#define TEST_LOG_INFO(FMT, ...) TEST_PRINTF("INFO", FMT, ##__VA_ARGS__)
#define TEST_LOG_MIL(FMT, ...) printf_s("\033[0;32m"); TEST_PRINTF_NOCRLF("MIL", FMT, ##__VA_ARGS__); printf_s("\033[0m"); printf_s("\n")
#define TEST_LOG_WARN(FMT, ...) printf_s("\033[0;31m"); TEST_PRINTF_NOCRLF("WARN", FMT, ##__VA_ARGS__); printf_s("\033[0m"); printf_s("\n")
#define TEST_LOG_ERROR(FMT, ...) printf_s("\033[0;101m"); TEST_PRINTF_NOCRLF("ERROR", FMT, ##__VA_ARGS__); printf_s("\033[0m"); printf_s("\n")
#define TEST_LOG_FATAL(FMT, ...) \
    do { \
        int *null_ptr = NULL;                                                   \
        printf_s("\033[0;101m");                                                \
        TEST_PRINTF_NOCRLF("FATAL", FMT, ##__VA_ARGS__);                        \
        printf_s("\033[0m");                                                    \
        printf_s("\n");                                                         \
        printf_s("\nFORCING CRASH for TEST_LOG_FATAL\n\n");                     \
        *null_ptr = 0; /* CRASH */                                              \
    } while(0)

#define MAX_MARK_LENGTH (80u)
#define TEST_LOG_MARKER(prefix, name) \
    do {                                                                                \
        uint32_t mark_idx = 0u;                                                         \
        char mark_buf[MAX_MARK_LENGTH];                                                 \
        /* #@Skip SafeC@#: For readability. all params literal string so safe */        \
        uint32_t mark_len = strlen("=== ") + strlen(prefix) + strlen(": ") +            \
        /* #@Skip SafeC@#: For readability. all params literal string so safe */        \
                            strlen(name) + strlen(" ===");                              \
        mark_len = (mark_len >= sizeof(mark_buf)) ? (sizeof(mark_buf) - 1) : mark_len;  \
        for (mark_idx = 0u; mark_idx < mark_len; mark_idx++)                            \
            mark_buf[mark_idx] = '=';                                                   \
        mark_buf[mark_len] = '\0';                                                      \
                                                                                        \
        printf_s("\n%s\n=== %s: %s ===\n%s\n\n", mark_buf, prefix, name, mark_buf);     \
    } while(0)

#define TEST_LOG_START()            TEST_LOG_MARKER("StartTest", __func__)
#define TEST_LOG_END()              TEST_LOG_MARKER("EndTest", __func__)
#define TEST_LOG_SUITE_START(name)  TEST_LOG_MARKER("StartSuite", name)
#define TEST_LOG_SUITE_END(name)    TEST_LOG_MARKER("EndSuite", name)

/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/


#ifdef __cplusplus
}
#endif


#endif /* #ifndef _IRIS_IMPL_TEST_LOG_H_ */
