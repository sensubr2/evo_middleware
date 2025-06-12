/*
  Copyright (c) NDS Limited 2016

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef _AVCU_CDM_COMMON_H_
#define _AVCU_CDM_COMMON_H_

/*CRT*/
#include <semaphore.h>

#include "avcu_cdm_api.h"
#include "avcu_common.h"

#include "diag_log.h"
#include "system_common.h"
#include "systemutil_sync.h"


/* AVCU */

#define RAISE_ABORT_CDM                         goto exception_handler_label
#define RAISE_REPORT_ERR_CDM(report)            DIAG_LOG_ERROR( AVCU_CDM_DIAG_SEG_ID, report )
#define RAISE_REPORT_WRN_CDM(report)            DIAG_LOG_WARN(  AVCU_CDM_DIAG_SEG_ID, report )
#define RAISE_SET_ERR_CDM(variable, status)     (variable) = (status)

/* Don't allow key to be updated with a new key to keep legacy behaviour */
#define AVCU_CDM_DISABLE_KEY_UPDATE

/* Can support more if required, with the code change */
#define AVCU_CDM_KEY_SYSTEM_SUPPORTED_NAME_MAX_LENGTH              (64)

/* License request has been cancelled by player, set cdm instance state machine to error */
#define LICENSE_REQUEST_CANCELLED_CODE 100

/*
  Note : Ignore MISRA 960
  In the following macros - there is no problem of singed unsigned mismatch in the condition check
*/
#define COND_CHECK_REPORT_WRN_CDM(              cond, report)    if (/*lint -e960 */ (cond)==0) /*lint +e960 */ {RAISE_REPORT_WRN_CDM(report);}(void)0
#define STAT_CHECK_REPORT_WRN_CDM(              stat, report)    COND_CHECK_REPORT_WRN_CDM((SYSTEM_STATUS_IS_OK(stat) != 0), report )
#define COND_CHECK_REPORT_ERR_CDM(              cond, report)    if (/*lint -e960 */ (cond)==0) /*lint +e960 */ {RAISE_REPORT_ERR_CDM(report);}(void)0
#define STAT_CHECK_REPORT_ERR_CDM(              stat, report)    COND_CHECK_REPORT_ERR_CDM((SYSTEM_STATUS_IS_OK(stat) != 0), report )
#define COND_CHECK_ABORT_REPORT_WRN_CDM(        cond, report)    if (/*lint -e960 */ (cond)==0) /*lint +e960 */    {RAISE_REPORT_WRN_CDM(report); RAISE_ABORT_CDM;}(void)0
#define STAT_CHECK_ABORT_REPORT_WRN_CDM(        stat, report)    COND_CHECK_ABORT_REPORT_WRN_CDM((SYSTEM_STATUS_IS_OK(stat) != 0), report)
#define COND_CHECK_ABORT_REPORT_ERR_CDM(        cond, report)    if (/*lint -e960 */ (cond)==0) /*lint +e960 */    {RAISE_REPORT_ERR_CDM(report); RAISE_ABORT_CDM;}(void)0
#define STAT_CHECK_ABORT_REPORT_ERR_CDM(        stat, report)    COND_CHECK_ABORT_REPORT_ERR_CDM((SYSTEM_STATUS_IS_OK(stat) != 0), report)

#define COND_CHECK_SET_ERR_REPORT_WRN_CDM(cond, variable, status, report)           if (/*lint -e960 */ (cond)==0) /*lint +e960 */ {RAISE_REPORT_WRN_CDM(report); {RAISE_SET_ERR_CDM(variable, status);}}(void)0
#define STAT_CHECK_SET_ERR_REPORT_WRN_CDM(stat, variable, status, report)           COND_CHECK_SET_ERR_REPORT_WRN_CDM((SYSTEM_STATUS_IS_OK(stat) != 0), variable, status, report)
#define COND_CHECK_SET_ERR_REPORT_ERR_CDM(cond, variable, status, report)           if (/*lint -e960 */ (cond)==0) /*lint +e960 */ {RAISE_REPORT_ERR_CDM(report); {RAISE_SET_ERR_CDM(variable, status);}}(void)0
#define STAT_CHECK_SET_ERR_REPORT_ERR_CDM(stat, variable, status, report)           COND_CHECK_SET_ERR_REPORT_ERR_CDM((SYSTEM_STATUS_IS_OK(stat) != 0), variable, status, report)
#define COND_CHECK_ABORT_SET_ERR_REPORT_WRN_CDM(cond, variable, status, report)    if (/*lint -e960 */ (cond)==0) /*lint +e960 */ {RAISE_REPORT_WRN_CDM(report); {RAISE_SET_ERR_CDM(variable, status); RAISE_ABORT_CDM;}}(void)0
#define STAT_CHECK_ABORT_SET_ERR_REPORT_WRN_CDM(stat, variable, status, report)    COND_CHECK_ABORT_SET_ERR_REPORT_WRN_CDM((SYSTEM_STATUS_IS_OK(stat) != 0), variable, status, report)
#define COND_CHECK_ABORT_SET_ERR_REPORT_ERR_CDM(cond, variable, status, report)    if (/*lint -e960 */ (cond)==0) /*lint +e960 */ {RAISE_REPORT_ERR_CDM(report); {RAISE_SET_ERR_CDM(variable, status); RAISE_ABORT_CDM;}}(void)0
#define STAT_CHECK_ABORT_SET_ERR_REPORT_ERR_CDM(stat, variable, status, report)    COND_CHECK_ABORT_SET_ERR_REPORT_ERR_CDM((SYSTEM_STATUS_IS_OK(stat) != 0), variable, status, report)


#define COND_CHECK_SET_ERR_REPORT_ERR_CDM_NEW(cond, variable, status, report)           if (/*lint -e960 */ (cond)==0) /*lint +e960 */ {RAISE_REPORT_ERR_CDM(report); {RAISE_SET_ERR_CDM(variable, status);}}(void)0
#define STAT_CHECK_SET_ERR_REPORT_ERR_CDM_NEW(stat, variable, status, report)           COND_CHECK_SET_ERR_REPORT_ERR_CDM_NEW((SYSTEM_STATUS_IS_OK(stat) != 0), variable, status, report)


#ifdef DASH_DEBUG_WITH_PRINTF
#define AVCU_CDM_DIAG_LOG_FN_ENTRY(msg)   do{ printf("[AVCU_CDM_ENTRY]:%s :%s Line:%ld ",__FILE__, __FUNCTION__, __LINE__); printf (msg); printf("\n"); }while(0)
#define AVCU_CDM_DIAG_LOG_PARAMS(msg)     do{ printf("[AVCU_CDM_PARAMS]:%s :%s Line:%ld ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n"); }while(0)
#define AVCU_CDM_DIAG_LOG_RETURN(msg)     do{ printf("[AVCU_CDM_RET]:%s :%s Line:%ld ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n"); }while(0)
#define AVCU_CDM_DIAG_LOG_FN_EXIT(value)  do{ printf("[AVCU_CDM_EXIT]:%s :%s Line:%ld ",__FILE__, __FUNCTION__, __LINE__); printf ("%d",value); printf("\n"); }while(0)
#define AVCU_CDM_DIAG_LOG_EVENT(msg)      do{ printf("[AVCU_CDM_EVT]:%s :%s Line:%ld ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n"); }while(0)
#define AVCU_CDM_DIAG_LOG_INFO(msg)       do{ printf("[AVCU_CDM_INFO]:%s :%s Line:%ld ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n"); }while(0)
#define AVCU_CDM_DIAG_LOG_WARN(msg)       do{ printf("[AVCU_CDM_WARN]:%s :%s Line:%ld ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n"); }while(0)
#define AVCU_CDM_DIAG_LOG_ERROR(msg)      do{ printf("[AVCU_CDM_ERROR]:%s :%s Line:%ld ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n"); }while(0)
#define AVCU_CDM_DIAG_LOG_FATAL(msg)      do{ printf("[AVCU_CDM_FAT]:%s :%s Line:%ld ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n"); }while(0)
#define AVCU_CDM_DIAG_LOG_MIL(msg)        do{ printf("[AVCU_CDM_MIL]:%s :%s Line:%ld ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n"); }while(0)
#else
#define AVCU_CDM_DIAG_LOG_FN_ENTRY(msg)   DIAG_DECLARE_FUNCTION(msg);do{DIAG_LOG_FN_ENTRY(AVCU_CDM_DIAG_SEG_ID);}while(0)
#define AVCU_CDM_DIAG_LOG_PARAMS(msg)     do{DIAG_LOG_PARAMS(AVCU_CDM_DIAG_SEG_ID, msg);}while(0)
#define AVCU_CDM_DIAG_LOG_RETURN(msg)     do{DIAG_LOG_RETURN(AVCU_CDM_DIAG_SEG_ID, msg);}while(0)
#define AVCU_CDM_DIAG_LOG_FN_EXIT(value)  do{DIAG_LOG_FN_EXIT(AVCU_CDM_DIAG_SEG_ID, value);}while(0)
#define AVCU_CDM_DIAG_LOG_EVENT(msg)      do{DIAG_LOG_EVENT(AVCU_CDM_DIAG_SEG_ID, msg);}while(0)
#define AVCU_CDM_DIAG_LOG_INFO(msg)       do{DIAG_LOG_INFO(AVCU_CDM_DIAG_SEG_ID, msg);}while(0)
#define AVCU_CDM_DIAG_LOG_WARN(msg)       do{DIAG_LOG_WARN(AVCU_CDM_DIAG_SEG_ID, msg);}while(0)
#define AVCU_CDM_DIAG_LOG_ERROR(msg)      do{DIAG_LOG_ERROR(AVCU_CDM_DIAG_SEG_ID, msg);}while(0)
#define AVCU_CDM_DIAG_LOG_FATAL(msg)      do{DIAG_LOG_FATAL(AVCU_CDM_DIAG_SEG_ID, msg);}while(0)
#define AVCU_CDM_DIAG_LOG_MIL(msg)        do{DIAG_LOG_MIL(AVCU_CDM_DIAG_SEG_ID, msg);}while(0)
#endif



#define AVCU_CDM_MAX_NAME_LEN   128U

#define MEDIA_KEY_SYSTEM_CLEARKEY_NAME "org.w3.clearkey"
#define MEDIA_KEY_SYSTEM_PLAYREADY_NAME "com.microsoft.playready"
#define MEDIA_KEY_SYSTEM_VGCDRM_NAME "VGCDRM"
#define MEDIA_KEY_SYSTEM_NETFLIX_PLAYREADY_NAME "com.microsoft.netflix.playready"
#define MEDIA_KEY_SYSTEM_WIDEVINE_NAME "com.widevine.alpha"

#define MAX_CDM_SESSION_INSTANCES   (MAX_NUMBER_OF_CDM_INSTANCES * MAX_CDM_DECRYPTER_SESSION)

#define AVCU_CDM_INSTANCE_PREFIX 0x88000000
#define AVCU_CDM_INSTANCE_INDEX_MASK 0x000000FF
#define AVCU_CDM_INSTANCE_INVALID_IDX 0xFFFFFFFF

#define AVCU_CDM_INSTANCE_HANDLE_SET(index) ((AVCU_CDM_INSTANCE_PREFIX) | ((index) & AVCU_CDM_INSTANCE_INDEX_MASK))

#define AVCU_CDM_INSTANCE_HANDLE_GET(value) (((value) & ~AVCU_CDM_INSTANCE_INDEX_MASK) == AVCU_CDM_INSTANCE_PREFIX) ? \
                                ((value) & AVCU_CDM_INSTANCE_INDEX_MASK) : \
                                AVCU_CDM_INSTANCE_INVALID_IDX

#define AVCU_CDM_SESSION_PREFIX 0x22000000
/* Session instance handle is made up of the Prefix for CDM session, the media key system type and a unique value from the counter */
#define AVCU_CDM_SESSION_INSTANCE_HANDLE(type,index) ((AVCU_CDM_SESSION_PREFIX) | ((type << 16)&(0x00FF0000)) | (index & 0x0000FFFF))

#define AVCU_CDM_PLAYREADY_DRM_STORAGE_PATH_MIN_LEN (2U)
#define AVCU_CDM_PLAYREADY_DRM_STORAGE_PATH_MAX_LEN (128U)
#define AVCU_CDM_PLAYREADY_DRM_STORAGE_FILENAME_MAX_LEN (255U)


typedef enum  {
    AVCU_CDM_PathAccessMode_Owner_ReadOnly            = 0x001,
    AVCU_CDM_PathAccessMode_Owner_WriteOnly           = 0x002,
    AVCU_CDM_PathAccessMode_Owner_ExecuteOnly         = 0x004,
    AVCU_CDM_PathAccessMode_Owner_ReadWrite           = 0x003,
    AVCU_CDM_PathAccessMode_Owner_ReadExecute         = 0x005,
    AVCU_CDM_PathAccessMode_Owner_WriteExecute        = 0x006,
    AVCU_CDM_PathAccessMode_Owner_ReadWriteExecute    = 0x007,
    AVCU_CDM_PathAccessMode_Group_ReadOnly            = 0x010,
    AVCU_CDM_PathAccessMode_Group_WriteOnly           = 0x020,
    AVCU_CDM_PathAccessMode_Group_ExecuteOnly         = 0x040,
    AVCU_CDM_PathAccessMode_Group_ReadWrite           = 0x030,
    AVCU_CDM_PathAccessMode_Group_ReadExecute         = 0x050,
    AVCU_CDM_PathAccessMode_Group_WriteExecute        = 0x060,
    AVCU_CDM_PathAccessMode_Group_ReadWriteExecute    = 0x070,
    AVCU_CDM_PathAccessMode_Other_ReadOnly            = 0x100,
    AVCU_CDM_PathAccessMode_Other_WriteOnly           = 0x200,
    AVCU_CDM_PathAccessMode_Other_ExecuteOnly         = 0x400,
    AVCU_CDM_PathAccessMode_Other_ReadWrite           = 0x300,
    AVCU_CDM_PathAccessMode_Other_ReadExecute         = 0x500,
    AVCU_CDM_PathAccessMode_Other_WriteExecute        = 0x600,
    AVCU_CDM_PathAccessMode_Other_ReadWriteExecute    = 0x700
}AVCU_CDM_PathAccessMode;

typedef struct _avcu_cdm_diagnostics_
{
    uint32_t drm_provision_complete;
    uint32_t license_request_timestamp;
    uint32_t license_response_timestamp;
    uint32_t license_fetch_time_avg;
    uint32_t license_fetch_last_error;
    uint32_t license_fetch_num_failures;
    double decryption_time_average;
}AVCU_CDM_DIAGNOSTICS;

/* ======== Initialise ======== */
/*
 * status                       : to check before executing function fn_to_execute, and
 *                                to hold return value from fn_to_execute
 * fn_to_execute                : function with parameters that will do the initialization of the component
 * components_bmask             : containing info on which components initialization is already complete
 * bit_to_be_set_on_success     : flag to be set into the bitmask
 * err_msg                      : error message to be printed on DIAG when fn_to_execute fails
 *                                note that err_msg must be enclosed in single brackets otherwise it would fail
 */
 #define STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status, fn_to_execute, components_bmask, bit_to_be_set_on_success, err_msg)         \
    STATUSCHK_EXECFN_SETPASSBIT_REPORT((status), (fn_to_execute), (components_bmask), (bit_to_be_set_on_success), err_msg, ERR)

#define STATUSCHK_EXECFN_SETPASSBIT_REPORT_WRN(status, fn_to_execute, components_bmask, bit_to_be_set_on_success, err_msg)          \
    STATUSCHK_EXECFN_SETPASSBIT_REPORT((status), (fn_to_execute), (components_bmask), (bit_to_be_set_on_success), err_msg, WRN)

 #define EXECFN_SETPASSBIT_REPORT_ERR(status, fn_to_execute, components_bmask, bit_to_be_set_on_success, err_msg)                   \
    EXECFN_SETPASSBIT_REPORT((status), (fn_to_execute), (components_bmask), (bit_to_be_set_on_success), err_msg, ERR)

#define EXECFN_SETPASSBIT_REPORT_WRN(status, fn_to_execute, components_bmask, bit_to_be_set_on_success, err_msg)                    \
    EXECFN_SETPASSBIT_REPORT((status), (fn_to_execute), (components_bmask), (bit_to_be_set_on_success), err_msg, WRN)

#define STATUSCHK_EXECFN_SETPASSBIT_REPORT(status, fn_to_execute, components_bmask, bit_to_be_set_on_success, err_msg, err_lvl)     \
    if( SYSTEM_STATUS_IS_OK(status) )                                               \
    {                                                                               \
        EXECFN_SETPASSBIT_REPORT((status), (fn_to_execute), (components_bmask), (bit_to_be_set_on_success), err_msg, err_lvl)       \
    }

#define EXECFN_SETPASSBIT_REPORT(status, fn_to_execute, components_bmask, bit_to_be_set_on_success, err_msg, err_lvl)               \
    {                                                                               \
        status = fn_to_execute;                                                     \
                                                                                    \
        if( SYSTEM_STATUS_IS_OK(status) )                                           \
        {                                                                           \
            SETBIT_IN_BMASK(components_bmask, bit_to_be_set_on_success);            \
        }                                                                           \
        else                                                                        \
        {                                                                           \
            RAISE_REPORT_##err_lvl##_CDM(err_msg);                                  \
        }                                                                           \
    }

#define SETBIT_IN_BMASK(components_bmask, bit_to_be_set)     (components_bmask) |= (1 << (bit_to_be_set))

/* Terminate/cleanup if component is initialised */
#define TERM_IF_INITIALISED(components_bmask, component_bit, fn_to_execute)         \
    if( AVCU_CDM_COMP_IS_INIT(components_bmask, component_bit) )                    \
    {                                                                               \
        ((void) (fn_to_execute));                                                   \
    }

/* check if component was initialized */
#define AVCU_CDM_COMP_IS_INIT(components_bmask, bit_to_chk)                         \
    ( (components_bmask) & (1<<(bit_to_chk)) )


/* ======== Terminate ======== */
/*
 * status                       : status to hold return value from fn_to_execute
 * fn_to_execute                : function with parameters to be executed
 * components_bmask             : containing info on which components initialization is already complete
 * bit_to_be_set_on_failure     : flag to be set into the bitmask
 * err_msg                      : error message to be printed on DIAG when fn_to_execute fails
 */
 #define STATUSCHK_EXECFN_SETFAILBIT_REPORT_ERR(status, fn_to_execute, components_bmask, bit_to_be_set_on_failure, err_msg)         \
    STATUSCHK_EXECFN_SETFAILBIT_REPORT((status), (fn_to_execute), (components_bmask), (bit_to_be_set_on_failure), err_msg, ERR)

#define STATUSCHK_EXECFN_SETFAILBIT_REPORT_WRN(status, fn_to_execute, components_bmask, bit_to_be_set_on_failure, err_msg)          \
    STATUSCHK_EXECFN_SETFAILBIT_REPORT((status), (fn_to_execute), (components_bmask), (bit_to_be_set_on_failure), err_msg, WRN)

 #define EXECFN_SETFAILBIT_REPORT_ERR(status, fn_to_execute, components_bmask, bit_to_be_set_on_failure, err_msg)                   \
    EXECFN_SETFAILBIT_REPORT((status), (fn_to_execute), (components_bmask), (bit_to_be_set_on_failure), err_msg, ERR)

#define EXECFN_SETFAILBIT_REPORT_WRN(status, fn_to_execute, components_bmask, bit_to_be_set_on_failure, err_msg)                    \
    EXECFN_SETFAILBIT_REPORT((status), (fn_to_execute), (components_bmask), (bit_to_be_set_on_failure), err_msg, WRN)

#define STATUSCHK_EXECFN_SETFAILBIT_REPORT(status, fn_to_execute, components_bmask, bit_to_be_set_on_failure, err_msg, err_lvl)     \
    if( !SYSTEM_STATUS_IS_OK(status) )                                              \
    {                                                                               \
        EXECFN_SETFAILBIT_REPORT((status), (fn_to_execute), (components_bmask), (bit_to_be_set_on_failure), err_msg, err_lvl)       \
    }
#define EXECFN_SETFAILBIT_REPORT(status, fn_to_execute, components_bmask, bit_to_be_set_on_failure, err_msg, err_lvl)               \
    {                                                                               \
        status = fn_to_execute;                                                     \
                                                                                    \
        if( !SYSTEM_STATUS_IS_OK(status) )                                          \
        {                                                                           \
            SETBIT_IN_BMASK(components_bmask, bit_to_be_set_on_failure);            \
            RAISE_REPORT_##err_lvl##_CDM(err_msg);                                  \
        }                                                                           \
    }

#ifdef AVCU_CDM_DBG_ENABLE_KID_KEY_HEX_PRINTS
    #define AVCU_CDM_DIAG_LOG_INFO_PRINT_HEX(pUserStringToPrint, pData, size)       \
    {                                                                               \
        char *pOutHexString = NULL;                                                 \
        if( AVCU_CDM_API_STATUS_OK == AVCU_CDM_Cvt_Bin2Hex(&pOutHexString, (pData), (size)) )  \
        {                                                                           \
            AVCU_CDM_DIAG_LOG_INFO(("%s%s", pUserStringToPrint, pOutHexString));    \
            AVCU_CDM_MEM_free(pOutHexString);                                       \
        }                                                                           \
    }
#else
    #define AVCU_CDM_DIAG_LOG_INFO_PRINT_HEX(pUserStringToPrint, pData, size)
#endif

#ifdef AVCU_CDM_PERFORM_MEMPOOL_CHK
#define AVCU_CDM_CHK_MEMPOOL_INIT(mempool, lvl)                                     \
    {                                                                               \
        uint32_t i_mem_free##lvl = 0U;                                              \
        uint32_t e_mem_free##lvl = 0U;                                              \
                                                                                    \
        i_mem_free##lvl = MEMMAN_API_GetMemorySizeP(mempool, MEMMAN_API_MemInfoPoolFreeSize);\
        AVCU_CDM_DIAG_LOG_INFO(("At_Init: Mem_Used: %d", i_mem_free##lvl));

#define AVCU_CDM_CHK_MEMPOOL_PRINT(mempool, lvl, dbgmsg)                            \
        e_mem_free##lvl = MEMMAN_API_GetMemorySizeP(mempool, MEMMAN_API_MemInfoPoolFreeSize);    \
        AVCU_CDM_DIAG_LOG_INFO(("%s: Mem_Used: %d, bef: %d, aft: %d", dbgmsg, i_mem_free##lvl - e_mem_free##lvl, i_mem_free##lvl, e_mem_free##lvl  ));

#define AVCU_CDM_CHK_MEMPOOL_TERM(mempool, lvl)                                     \
        AVCU_CDM_CHK_MEMPOOL_PRINT(mempool, lvl, "At_Term");                        \
    }
#else
#define AVCU_CDM_CHK_MEMPOOL_INIT(mempool, lvl)
#define AVCU_CDM_CHK_MEMPOOL_PRINT(mempool, lvl, dbgmsg)
#define AVCU_CDM_CHK_MEMPOOL_TERM(mempool, lvl)
#endif

/* pFn for Malloc */
typedef  void* (*pfnMalloc_T)(unsigned int    size);

/* Memory returned in pp_buffout to be freed by the caller when status returned is OK */
SYSTEM_STATUS AVCU_CDM_Cvt_Bin2Hex_X(char **pp_buffout, uint8_t* buffin, uint32_t buffin_length, pfnMalloc_T pfnMalloc);

#endif /* _AVCU_CDM_COMMON_H_ */

