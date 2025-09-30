/*****************************************************************************
*  Copyright (c) 2015  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*
******************************************************************************/

#ifndef _INCLUDE_HSA_INT_DEFINED_
#define _INCLUDE_HSA_INT_DEFINED_

#include <stdint.h>
#include <stdbool.h>
#include "httpserver_types.h"
#include "hsa_api.h"
#include "hsa_diag_util.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#define HSA_LOG_MSG(MSG...)                      MSG

#ifndef HSA_DEBUG_LEVEL
#define HSA_DEBUG_LEVEL                         (0)
#endif

#if (HSA_DEBUG_LEVEL > 0)
#define HSA_FUNCTION_NAME              HSA_FUNCTION_Name
#define HSA_DECLARE_FUNCTION(function) char *HSA_FUNCTION_Name = function
#else
#define HSA_DECLARE_FUNCTION(function)
#endif

#if (HSA_DEBUG_LEVEL >= HSA_DIAG_ENTRY_LOG_LEVEL)
#define HSA_ENTRY() \
            HSA_DIAG_UTIL_LogMsg (HSA_DIAG_ENTRY_LOG_LEVEL, HSA_FUNCTION_NAME, __FILE__, __LINE__, "Entry")

#else
#define HSA_ENTRY() //printf("\n%s[%d]: Entry\n",__FUNCTION__,__LINE__)
#endif


#if (HSA_DEBUG_LEVEL >= HSA_DIAG_EXIT_LOG_LEVEL)
#define HSA_EXIT(status) \
            HSA_DIAG_UTIL_LogMsg (HSA_DIAG_EXIT_LOG_LEVEL, HSA_FUNCTION_NAME, __FILE__, __LINE__, "return status: %u", status)
#else
#define HSA_EXIT(status) //printf("\n%s[%d]: return status: %u\n",__FUNCTION__,__LINE__,status)
#endif


#if (HSA_DEBUG_LEVEL >= HSA_DIAG_DBG_LOW_LOG_LEVEL)
#define HSA_DBG_LOW(X)   \
            HSA_DIAG_UTIL_LogMsg (HSA_DIAG_DBG_LOW_LOG_LEVEL, HSA_FUNCTION_NAME, __FILE__, __LINE__, HSA_LOG_MSG X)
#else
#define HSA_DBG_LOW(X) //printf("\n%s[%d][LOW]",__FUNCTION__,__LINE__); printf X; printf("\n");
#endif

#if (HSA_DEBUG_LEVEL >= HSA_DIAG_DBG_HIGH_LOG_LEVEL)
#define HSA_DBG_HIGH(X)  \
            HSA_DIAG_UTIL_LogMsg (HSA_DIAG_DBG_HIGH_LOG_LEVEL, HSA_FUNCTION_NAME, __FILE__, __LINE__, HSA_LOG_MSG X)
#else
#define HSA_DBG_HIGH(X) //printf("\n%s[%d][HIGH]",__FUNCTION__,__LINE__); printf X; printf("\n");
#endif


#if (HSA_DEBUG_LEVEL >= HSA_DIAG_WARN_LOG_LEVEL)
#define HSA_WARN(X)  \
            HSA_DIAG_UTIL_LogMsg (HSA_DIAG_WARN_LOG_LEVEL, HSA_FUNCTION_NAME, __FILE__, __LINE__, HSA_LOG_MSG X)
#else
#define HSA_WARN(X) //printf("\n%s[%d][WARN]",__FUNCTION__,__LINE__); printf X; printf("\n");
#endif


#if (HSA_DEBUG_LEVEL >= HSA_DIAG_ERROR_LOG_LEVEL)
#define HSA_ERROR(X)  \
            HSA_DIAG_UTIL_LogMsg (HSA_DIAG_ERROR_LOG_LEVEL, HSA_FUNCTION_NAME, __FILE__, __LINE__, HSA_LOG_MSG X)
#else
#define HSA_ERROR(X) //printf("\n%s[%d][ERROR]",__FUNCTION__,__LINE__); printf X; printf("\n");
#endif


typedef struct _HSA_STRING_PARAM
{
    uint8_t *p_data;        /*!< @brief Pointer to string data */
    uint16_t length;        /*!< @brief Length of string data */
}HSA_STRING_PARAM;

typedef struct _HSA_RANGE_PARAM
{
    unsigned long startOffset;
    unsigned long endOffset;
    bool isStartOffsetValid;
    bool isEndOffsetValid;
}HSA_RANGE_PARAM;


/*! @brief Enumeration listing the various status information returned by HSA APIs.  */
typedef enum HSA_INT_STATUS_
{
    HSA_INT_STATUS_OK,                        /*!< @brief Successful API execution */
    HSA_INT_STATUS_ERROR,                     /*!< @brief Unsuccessful API execution */
    HSA_INT_STATUS_INVALID_PARAM,             /*!< @brief Invalid/Bad API parameters */
    HSA_INT_STATUS_ILLEGAL_OPERATION,         /*!< @brief Illegal Operation */
    HSA_INT_STATUS_OUT_OF_MEMORY,             /*!< @brief No Memory */
    HSA_INT_STATUS_FEATURE_NOT_SUPPORTED,     /*!< @brief Feature not supported */
    HSA_INT_STATUS_ASYNC                      /*!< @brief Asynchronous Operation */
}HSA_INT_STATUS;

/*******************************************************************************
 *
 *  Function Name : HSA_INT_StreamInit
 *  Description   : initializes stream functionalities.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_INT_StreamInit(void);


/*******************************************************************************
 *
 *  Function Name : HSA_INT_StreamTerm
 *  Description   : Terminates stream functionalities.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_INT_StreamTerm(void);

#ifdef __cplusplus
}
#endif

#endif /* _INCLUDE_HSA_INT_DEFINED_*/
