/*
Copyright (c) NDS Limited 2007

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

#ifndef _RNC_ERR_H_
#define _RNC_ERR_H_

#include "system_common.h"
//#define DIAG_DEBUG_LEVEL 5
#include "diag_log.h"

/**Enable following macro
 * ENABLE_RNC_LOGS_WITHOUT_DIAG to enable debugs in RNC with printf
 */
#ifdef ENABLE_RNC_LOGS_WITHOUT_DIAG
#undef DIAG_LOG_FN_ENTRY
#undef DIAG_LOG_FN_EXIT
#undef DIAG_LOG_INFO
#undef DIAG_LOG_MIL
#undef DIAG_LOG_WARN
#undef DIAG_LOG_ERROR
#undef DIAG_LOG_FATAL
#undef DIAG_LOG_PARAMS
#define DIAG_LOG_FN_ENTRY(DIAG_ID)  printf("[ENTRY]F:%s L:%ld\n", __FUNCTION__, __LINE__)
#define DIAG_LOG_FN_EXIT(DIAG_ID, STATUS)   printf("[EXIT]F:%s L:%ld exited with status = 0x%X\n", __FUNCTION__, __LINE__, STATUS)
#define DIAG_LOG_INFO(DIAG_ID, MSG) printf("[INFO]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_MIL(DIAG_ID, MSG) printf("[MIL]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_WARN(DIAG_ID, MSG) printf("[WARN]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_ERROR(DIAG_ID, MSG) printf("[ERROR]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_FATAL(DIAG_ID, MSG) printf("[FATAL]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_PARAMS(DIAG_ID, MSG) printf("[PARAMS]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#endif

#ifndef COMP_DIAG_HANDLE
    #define COMP_DIAG_HANDLE g_rnc_diag_handle
#endif

#if 0 /* SPECIAL_RELEASE_TRACES have errors!!! */
#  define SPECIAL_RELEASE_TRACES
#endif

#define API_PREFIX(API_NAME) "[RNC_API::" API_NAME "] "

#if defined(SPECIAL_RELEASE_TRACES)
#  define SPECIAL_ASSERT(expression) do{ \
            printf("@@@>>> ASSERT if FALSE. %s:%d, on:%s\n",__FILE__,__LINE__,expression?"true":"false"); \
            }while(0)
#  define SPECIAL_STATUS_OUT(stat) do{ \
            printf("@@@>>> %s:%d stat:0x%08X\n",__FILE__,__LINE__,stat);}while(0)
#  define SPECIAL_CND_OUT(cond)     do{ \
            printf("@@@>>> %s:%d CND:%s\n",__FILE__,__LINE__,(cond)?"true":"false");}while(0)
#  define SPECIAL_LOG_BG(msg)    do{ \
            printf("@@@>>> %s:%d",__FILE__,__LINE__); printf msg ; printf("\n");}while(0)
#  define SPECIAL_CALL_EXT_API(API_NAME,FUNC_NAME)  do{ \
            printf("@@@>>> %s:%d " API_PREFIX(API_NAME) FUNC_NAME " call.\n",__FILE__,__LINE__);}while(0)
#  define SPECIAL_EXT_API_RET(API_NAME,FUNC_NAME,RET_VAL)  do{ \
            printf("@@@>>> %s:%d " API_PREFIX(API_NAME) FUNC_NAME " return 0x%08X\n",__FILE__,__LINE__,RET_VAL); \
            }while(0)
#  define SPECIAL_CALLBACK_FROM(API_NAME) do{ \
            printf("@@@>>> %s:%d [" API_NAME "::RNC_API] Callback!!!\n",__FILE__,__LINE__);}while(0)
#else
#  define SPECIAL_ASSERT(expression)                        ((void)0)
#  define SPECIAL_STATUS_OUT(stat)                            ((void)0)
#  define SPECIAL_CND_OUT(cond)                                ((void)0)
#  define SPECIAL_LOG_BG(msg)                                ((void)0)
#  define SPECIAL_CALL_EXT_API(API_NAME,FUNC_NAME)            ((void)0)
#  define SPECIAL_EXT_API_RET(API_NAME,FUNC_NAME,RET_VAL)    ((void)0)
#  define SPECIAL_CALLBACK_FROM(API_NAME)                    ((void)0)
#endif

#include "rnc_main.h"
#define DIAG_DEBUG
#define IS_DIAG_OUTPUT (defined(DIAG_DEBUG)||defined(__DIAG_DEBUG)||defined(DIAG_RELEASE_DBG)||defined(__DIAG_RELEASE_DBG)||(DIAG_DEBUG_LEVEL>0))
/*****************************************************************************\
Control flow macros
\*****************************************************************************/
/* The following macros should be used with the label E_EXIT
   The macros enable jumping to this label when an error occurs

Example usage:

func0(){
    ...

    stat = func1(); E(stat); -->> if stat is not ok goto exit point
    stat = func2(); E_AB(stat); -->> if stat is not ok abort and goto exit point
    E(stat = func3()); -->> if stat is not ok goto exit point
    p1 = func4(); E_CND(p!=NULL);  -->> if p==null goto exit point
    p2 = func5(); E_AB_CND(p!=NULL);  -->> if p==null abort and goto exit point
    p3 = func6(); E_SET(p!=NULL, stat, RNC_MSG_STATUS_FAILURE); -->> if p==null put error status to stat and goto exit point
    p4 = func7(); E_AB_SET(p!=NULL, stat, RNC_MSG_STATUS_FAILURE); -->> if p==null put error status to stat, abort and goto exit point
    stat = func8();
    if (!IS_OK(stat)){
        a = 5;
        b = 7;
        c = 2;
        stat = RNC_MSG_STATUS_FAILURE;
        E_GO_ERR; -->> print an error msg to the log and goto exit point
    }
    ...

E_EXIT:
    if (!IS_OK(stat)){
        do cleanup
        ...
    }
    return stat;
}
*/

/* assert: if expression evaluates to false, log fatal and Abort if IsReallyAssert() */
#if IS_DIAG_OUTPUT
#  define RNC_DIAG_ASSERT(expression) do{if(!(expression)){ \
    DIAG_LOG_FATAL(COMP_DIAG_HANDLE, \
    ("~~~~~~~~~~~~ RNC_DIAG_ASSERT at file=<%s>, line=%d, failed on: " #expression,__FILE__,__LINE__)); \
    }}while(0)
#  define E_AB_EXIT_LABEL E_EXIT:
#else
#  define RNC_DIAG_ASSERT(expression) SPECIAL_ASSERT(expression)
#  define E_AB_EXIT_LABEL
#endif

#define RNC_DIAG_ASSERT_STAT_IS_OK(stat) RNC_DIAG_ASSERT(IS_OK((stat)))

/* shorter macro for SYSTEM_STATUS_IS_OK, ... */
#define IS_OK(stat) SYSTEM_STATUS_IS_OK(stat)
#define IS_WARN(stat) (SYSTEM_STATUS_GET_SEVERITY(stat)==SEVERITY_WARNING)
#define IS_ERR(stat) (SYSTEM_STATUS_GET_SEVERITY(stat)>SEVERITY_WARNING)

/* goto the function exit point */
#define E_GO do {goto E_EXIT;} while(0)

/* print an error msg to the log and goto the function exit point */
#define E_GO_ERR do {DIAG_LOG_ERROR(COMP_DIAG_HANDLE, ("RNC ERR in " __FILE__ ":%d",__LINE__)); E_GO;} while(0)
#define E_GO_INFO do {DIAG_LOG_INFO(COMP_DIAG_HANDLE, ("RNC GOTO in " __FILE__ ":%d",__LINE__)); E_GO;} while(0)
#define E_GO_WARN do {DIAG_LOG_WARN(COMP_DIAG_HANDLE, ("RNC WARN in " __FILE__ ":%d",__LINE__)); E_GO;} while(0)
#define E_GO_WARN_MSG(MSG) do {DIAG_LOG_WARN(COMP_DIAG_HANDLE, (MSG " In " __FILE__ ":%d",__LINE__)); E_GO;} while(0)

/* check the condition expression, if its false goto the function exit point */
#define E_CND(cond) do {if (!(cond)) {E_GO_ERR;} } while(0)
#define E_CND_INFO(cond) do {if (!(cond)) {E_GO_INFO;} } while(0)
#define E_CND_SILENTLY(cond) do {if (!(cond)) {E_GO;} } while(0)
/* check the condition expression, if its false print warning */
#if IS_DIAG_OUTPUT
#  define E_CND_PRINT_WARN(cond) do {if (!(cond)) {    DIAG_LOG_WARN(COMP_DIAG_HANDLE, \
    ("at file=<%s>, line=%d, CND: " #cond,__FILE__,__LINE__));} } while(0)
#else
#  define E_CND_PRINT_WARN(cond) SPECIAL_CND_OUT(cond)
#endif

/* check the status, if it is not ok goto the function exit point */
#if IS_DIAG_OUTPUT
#  define E(stat) do { \
    if (!IS_OK(stat)) { \
        if(IS_WARN(stat)) \
        {DIAG_LOG_WARN(COMP_DIAG_HANDLE,("status 0x%08X",stat));E_GO_WARN;} \
        else \
        {DIAG_LOG_ERROR(COMP_DIAG_HANDLE,("status 0x%08X",stat));E_GO_ERR;} \
    } \
  } while(0)
#else
#  define E(stat) do{if(!IS_OK(stat)){E_GO;}}while(0)
#endif

#if IS_DIAG_OUTPUT
    /* check the condition expression, if its false, abort and goto the function exit point */
# define E_AB_CND(cond) do {RNC_DIAG_ASSERT(cond); E_CND(cond);} while(0)
    /* check the status, if it is not ok, abort and goto the function exit point */
# define E_AB(stat) do {RNC_DIAG_ASSERT(!IS_ERR(stat)); E(stat);} while(0)
#else
# define E_AB_CND(cond)    SPECIAL_CND_OUT(cond)
# define E_AB(stat)        SPECIAL_STATUS_OUT(stat)
#endif /* IS_DIAG_OUTPUT */

/* same as above, only reverse the condition (makes it unnecessary to have double-negatives in the code itself) */
#define EXIT_WITH_ASSERTION_IF(cond) E_AB_CND(!(cond))

/* check the status, if it is not ok, log the stat, abort and goto the function exit point */
#define EXIT_WITH_ASSERTION_IF_STAT_NOT_OK(stat) do {RNC_DIAG_ASSERT_STAT_IS_OK(stat); E(stat);} while(0)

/* check the condition expression, if its false, set 'value' into 'var' and goto the function exit point */
#define E_SET(cond, var, value) do {if (!(cond)) {(var)=(value); E_GO_ERR;}} while(0)
#define E_SET_WARN(cond, var, value) do {if (!(cond)) {(var)=(value); E_GO_WARN;}} while(0)
#define E_SET_WARN_MSG(cond, var, value, msg) do {if (!(cond)) {(var)=(value); E_GO_WARN_MSG(msg);}} while(0)
#define E_SET_INFO(cond, var, value) do {if (!(cond)) {(var)=(value); E_GO_INFO;}} while(0)
#define E_SET_SILENTLY(cond, var, value) do {if (!(cond)) {(var)=(value); E_GO;}} while(0)

/* check the condition expression, if its false, set 'value' into 'var', abort and goto the function exit point */
#if IS_DIAG_OUTPUT
# define E_AB_SET(cond, var, value) do {RNC_DIAG_ASSERT(cond); E_SET(cond, var, value);} while(0)
#else
# define E_AB_SET(cond, var, value)    SPECIAL_CND_OUT(cond)
#endif

#if IS_DIAG_OUTPUT
#  define LOG_F_ENDED(var) \
    do{if( IS_OK((var))){DIAG_LOG_INFO(COMP_DIAG_HANDLE, ("ended. stat = 0x%08X", (var)));} \
        else if( IS_WARN((var))){DIAG_LOG_WARN(COMP_DIAG_HANDLE, ("warn. stat = 0x%08X", (var)));} \
        else{DIAG_LOG_ERROR(COMP_DIAG_HANDLE, ("failed. stat = 0x%08X", (var)));}}while(0)
#  define LOG_F_ENDED_IW(var) \
    do{if( IS_OK((var))){DIAG_LOG_INFO(COMP_DIAG_HANDLE, ("ended. stat = 0x%08X", (var)));} \
        else {DIAG_LOG_WARN(COMP_DIAG_HANDLE, ("stat = 0x%08X", (var)));}}while(0)
#else
#  define LOG_F_ENDED(var) SPECIAL_STATUS_OUT(var)
#  define LOG_F_ENDED_IW(var) LOG_F_ENDED(var)
#endif

#if (true == BG_TRACE)
    #define LOG_BG(msg)    do{DIAG_LOG_INFO(COMP_DIAG_HANDLE, msg);}while(0)
#else /* BG_TRACE */
    #define LOG_BG(msg)    SPECIAL_LOG_BG((msg))
#endif /* BG_TRACE */

#if IS_DIAG_OUTPUT
#  define DO_CALL(func) func
# else
#  define DO_CALL(func) ((void)0)
# endif

#if IS_DIAG_OUTPUT
#  define CALL_EXT_API(API_NAME,FUNC_NAME) do{DIAG_LOG_INFO(COMP_DIAG_HANDLE, (API_PREFIX(API_NAME) FUNC_NAME " call."));}while(0)
#  define EXT_API_RET(API_NAME,FUNC_NAME,RET_VAL) \
    do{if( IS_OK((RET_VAL))){DIAG_LOG_INFO(COMP_DIAG_HANDLE, (API_PREFIX(API_NAME) FUNC_NAME " return 0x%08X", (RET_VAL)));} \
        else if( IS_WARN((RET_VAL))){DIAG_LOG_WARN(COMP_DIAG_HANDLE, (API_PREFIX(API_NAME) FUNC_NAME " return warn 0x%08X", (RET_VAL)));} \
        else{DIAG_LOG_ERROR(COMP_DIAG_HANDLE, (API_PREFIX(API_NAME) FUNC_NAME " failed. 0x%08X", (RET_VAL)));}}while(0)
#  define EXT_API_RET_INFO(API_NAME,FUNC_NAME,RET_VAL) \
    do{if( IS_OK((RET_VAL))){DIAG_LOG_INFO(COMP_DIAG_HANDLE, (API_PREFIX(API_NAME) FUNC_NAME " return 0x%08X", (RET_VAL)));} \
        else if( IS_WARN((RET_VAL))){DIAG_LOG_INFO(COMP_DIAG_HANDLE, (API_PREFIX(API_NAME) FUNC_NAME " return warn 0x%08X", (RET_VAL)));} \
        else{DIAG_LOG_INFO(COMP_DIAG_HANDLE, (API_PREFIX(API_NAME) FUNC_NAME " failed. 0x%08X", (RET_VAL)));}}while(0)
#  define EXT_API_RET_WARN(API_NAME,FUNC_NAME,RET_VAL) \
    do{if( IS_OK((RET_VAL))){DIAG_LOG_INFO(COMP_DIAG_HANDLE, (API_PREFIX(API_NAME) FUNC_NAME " return 0x%08X", (RET_VAL)));} \
        else if( IS_WARN((RET_VAL))){DIAG_LOG_WARN(COMP_DIAG_HANDLE, (API_PREFIX(API_NAME) FUNC_NAME " return warn 0x%08X", (RET_VAL)));} \
        else{DIAG_LOG_WARN(COMP_DIAG_HANDLE, (API_PREFIX(API_NAME) FUNC_NAME " failed. 0x%08X", (RET_VAL)));}}while(0)
#  define CALLBACK_FROM(API_NAME)  do{DIAG_LOG_INFO(COMP_DIAG_HANDLE, ("[" API_NAME "::RNC_API] Callback!!!"));}while(0)
#else
#  define CALL_EXT_API(API_NAME,FUNC_NAME)                SPECIAL_CALL_EXT_API(API_NAME,FUNC_NAME)
#  define EXT_API_RET(API_NAME,FUNC_NAME,RET_VAL)        SPECIAL_EXT_API_RET(API_NAME,FUNC_NAME,RET_VAL)
#  define EXT_API_RET_INFO(API_NAME,FUNC_NAME,RET_VAL)  SPECIAL_EXT_API_RET(API_NAME,FUNC_NAME,RET_VAL)
#  define EXT_API_RET_WARN(API_NAME,FUNC_NAME,RET_VAL)  SPECIAL_EXT_API_RET(API_NAME,FUNC_NAME,RET_VAL)
#  define CALLBACK_FROM(API_NAME)                        SPECIAL_CALLBACK_FROM(API_NAME)
#endif

#endif /* _RNC_ERR_H_ */

