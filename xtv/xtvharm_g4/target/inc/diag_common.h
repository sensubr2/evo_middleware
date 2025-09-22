/**
 * Copyright (c) NDS Limited 2005-2008
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

#ifndef _DIAG_CMN_H_
#define _DIAG_CMN_H_

/**
 * @defgroup DIAG_CMN		DIAG_CMN : Global component definitions and utilities
 */

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/

#include <stdint.h>
#include <time.h>

#include <stdbool.h>
#include <pthread.h>

#include "system_common_avds.h"

/******************************************************************************/
/*** M A C R O S **************************************************************/
/******************************************************************************/

#ifdef __cplusplus
extern  "C"
{
#endif

    /** 
     * @addtogroup DIAG_CMN
     *
     * This header file contains global definitions.
     *  @{
     */

    /** @brief Level of the traces */
    typedef enum _DIAG_CMN_eTraceLevel_t
    {
        DIAG_CMN_TRACE_NONE = 0x00000000UL,     /* !< Bit for marking no traces at all */
        DIAG_CMN_TRACE_FATAL = 0x00000001UL,    /* !< Bit for marking trace messages that are fatal */
        DIAG_CMN_TRACE_ERROR = 0x00000002UL,    /* !< Bit for marking trace messages that are errors */
        DIAG_CMN_TRACE_INFO = 0x00000004UL,     /* !< Bit for marking trace messages that are informational */
        DIAG_CMN_TRACE_FN_ENTRY = 0x00000008UL, /* !< Bit for marking trace messages that are function entry points */
        DIAG_CMN_TRACE_FN_EXIT = 0x00000010UL,  /* !< Bit for marking trace messages that are function exit points */
        DIAG_CMN_TRACE_EVENT = 0x00000020UL,    /* !< Bit for marking trace referring to events */
        DIAG_CMN_TRACE_PARAMS = 0x00000040UL,   /* !< Bit for marking trace referring to parameter messages */
        DIAG_CMN_TRACE_RETURN = 0x00000080UL,   /* !< Bit for marking trace messages detailing return values */
        DIAG_CMN_TRACE_WARN = 0x00000100UL,     /* !< Bit for marking trace messages with a warning */
        DIAG_CMN_TRACE_ASSERT = 0x00000200UL,   /* !< Bit for marking trace messages with an assert */
		DIAG_CMN_TRACE_MILESTONE = 0x00000400UL,  /* !< Bit for marking trace messages that are milestones */
		DIAG_CMN_TRACE_API_ENTRY = 0x00000800UL,  /* !< Bit for marking trace messages that are api entry */
		DIAG_CMN_TRACE_API_EXIT = 0x00001000UL,  /* !< Bit for marking trace messages that are api exit */
		DIAG_CMN_TRACE_CB_ENTRY = 0x00002000UL,  /* !< Bit for marking trace messages that are callback entry */
		DIAG_CMN_TRACE_CB_EXIT = 0x00004000UL,  /* !< Bit for marking trace messages that are callback exit */
        DIAG_CMN_TRACE_DETAIL_DEFAULT = 0x00000000UL,   /* !< Default trace level detail */
        DIAG_CMN_TRACE_DETAIL_LOW = 0x00010000UL,       /* !< Not implemented */
        DIAG_CMN_TRACE_DETAIL_MED = 0x00020000UL,       /* !< Not implemented */
        DIAG_CMN_TRACE_DETAIL_HIGH = 0x00040000UL       /* !< Not implemented */
    } DIAG_CMN_eTraceLevel_t;

    /** @brief State of traces */
    typedef enum _DIAG_CMN_eTraceState_t
    {
        DIAG_CMN_TRACE_ENABLED,        /* !< Depending on the trace level, the traces are displayed 
                                        */
        DIAG_CMN_TRACE_DISABLED        /* !< No more traces are displayed */
    } DIAG_CMN_eTraceState_t;

    /** @brief Maximum length of the segment name */
#define DIAG_CMN_SEGMENT_NAME_STRLEN		(32UL)

    /**
     * @cond PRIVATE_API
     */

    /******************************************************************************/
    /******************************************************************************/
    /******************************************************************************/

#define __DIAG_COMP_NAME	"DIAG"
#define __DIAG_DATE		__DATE__	
#define __DIAG_MAJOR_VERSION	"0"
#define __DIAG_MINOR_VERSION	"0"
#define __DIAG_PATCH_VERSION	"0"
#define __DIAG_VERSION		__DIAG_MAJOR_VERSION "." __DIAG_MINOR_VERSION "." __DIAG_PATCH_VERSION

    /******************************************************************************/
    /******************************************************************************/
    /******************************************************************************/

    /**
     * @def __DIAG_FCN_CLASS
     * 
     * Define the class of the string __DIAG_FUNCTION.
     */

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define __DIAG_FCN_CLASS	const
#elif (defined(DIAG_RELEASE) || defined(__DIAG_RELEASE))
#  define __DIAG_FCN_CLASS	static
#else
#  define __DIAG_FCN_CLASS
#endif

    /**
     * @def __DIAG_FUNCTION
     * 
     * String representing the name of the current function declared by __DIAG_DECLARE_FUNCTION macro.
     */
#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define __DIAG_FUNCTION	pFunctionName
#else
# define __DIAG_FUNCTION	"<null>"
#endif

    /**
     * @def __DIAG_DECLARE_FUNCTION
     * 
     * Declare the function name to the DIAG component.
     * Must be used after the variable declaration block of the caller
     */
#if (!defined(DIAG_DISABLE_FN_ENTRY_EXIT_TRACES))

#if ((defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)))

# if defined(__FUNCTION__)
#  define __DIAG_DECLARE_FUNCTION(fcn)	/*lint -esym(550,tDiagTickTime)  --e(582) -esym(529,pFunctionName) */ struct timespec tDiagTickTime[2]; \
    __DIAG_FCN_CLASS char * __DIAG_FUNCTION = __FUNCTION__;		\
    __DIAG_FUNCTION = __DIAG_FUNCTION ;\
    tDiagTickTime[0].tv_sec = 0;  tDiagTickTime[0].tv_nsec = 0;		\
    tDiagTickTime[1].tv_sec = 0;  tDiagTickTime[1].tv_nsec = 0
# else
#  define __DIAG_DECLARE_FUNCTION(fcn)	/*lint -esym(550,tDiagTickTime) --e(582) -esym(529,pFunctionName) */ struct timespec tDiagTickTime[2]; \
    __DIAG_FCN_CLASS char * __DIAG_FUNCTION = fcn;			\
    __DIAG_FUNCTION = __DIAG_FUNCTION ;\
    tDiagTickTime[0].tv_sec = 0;  tDiagTickTime[0].tv_nsec = 0;		\
    tDiagTickTime[1].tv_sec = 0;  tDiagTickTime[1].tv_nsec = 0
# endif                                /* __FUNCTION__ */

#else
# define __DIAG_DECLARE_FUNCTION(fcn)	((void) (0))
#endif                                 /* DIAG_DEBUG || DIAG_RELEASE_DBG */

#else                                  /* DIAG_DISABLE_FN_ENTRY_EXIT_TRACES */

#if ((defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)))

# if defined(__FUNCTION__)
#  define __DIAG_DECLARE_FUNCTION(fcn)	/*lint --e(582) -esym(529,pFunctionName) */ \
    __DIAG_FCN_CLASS char * __DIAG_FUNCTION = __FUNCTION__;		\
    __DIAG_FUNCTION = __DIAG_FUNCTION ;
# else
#  define __DIAG_DECLARE_FUNCTION(fcn)	/*lint --e(582) -esym(529,pFunctionName) */ \
    __DIAG_FCN_CLASS char * __DIAG_FUNCTION = fcn;	\
    __DIAG_FUNCTION = __DIAG_FUNCTION ;
# endif                                /* __FUNCTION__ */

#else
# define __DIAG_DECLARE_FUNCTION(fcn)	((void) (0))
#endif                                 /* DIAG_DEBUG || DIAG_RELEASE_DBG */

#endif                                 /* DIAG_DISABLE_FN_ENTRY_EXIT_TRACES */

    /******************************************************************************/
    /******************************************************************************/
    /******************************************************************************/

    /** 
     * @def DIAG_CMN_ID	
     *
     * Definition of interface id for DIAG.
     */
#define DIAG_CMN_ID				(1)

    /**
     * @def DIAG_CMN_E_SUCCESS
     */
#define DIAG_CMN_E_SUCCESS	(0)     /**< Successful return status */

    /**
     * @def DIAG_CMN_E_MEM
     */
#define DIAG_CMN_E_MEM		(1)     /**< No memory available */

    /**
     * @def DIAG_CMN_E_CNX
     */
#define DIAG_CMN_E_CNX		(2)     /**< Client/Server connection failure */

    /**
     * @def DIAG_CMN_E_NOT_FOUND
     */
#define DIAG_CMN_E_NOT_FOUND    (3)     /**< Requested object not found */

    /**
     * @def DIAG_CMN_E_BAD_PARAM
     */
#define DIAG_CMN_E_BAD_PARAM    (4)     /**< Unexpected input parameters */

    /**
     * @def DIAG_CMN_E_ARDY_DONE
     */
#define DIAG_CMN_E_ARDY_DONE    (5)     /**< Re-call a singleton method */

    /**
     * @def DIAG_CMN_E_ARDY_EXIST
     */
#define DIAG_CMN_E_ARDY_EXIST   (6)     /**< Object already exists */

    /**
     * @def DIAG_CMN_E_INTERNAL
     */
#define DIAG_CMN_E_INTERNAL     (7)     /**< Internal/private failures */

    /**
     * @def DIAG_CMN_E_BAD_VERSION
     */
#define DIAG_CMN_E_BAD_VERSION  (8)     /**< Invalid object version */

    /******************************************************************************/
    /******************************************************************************/
    /******************************************************************************/

    /**
     * @def DIAG_DECLARE_FUNCTION
     * 
     * Declare the function name to the DIAG component.
     *
     * Must be declared just after variable declaration block:
     * @code
     * void fn(int arg)
     * {
     *	int ivar;
     *      short svar;
     *	DIAG_DECLARE_FUNCTION("fn");
     *	[...]
     * }
     * @endcode
     * and, avoid:
     * @code
     * void fn(int arg)
     * {
     *	DIAG_DECLARE_FUNCTION("fn");
     *	int ivar;
     *      short svar;
     *	[...]
     * }
     * @endcode 
     */
#define DIAG_DECLARE_FUNCTION(fcn)	__DIAG_DECLARE_FUNCTION(fcn)

    /******************************************************************************/
    /******************************************************************************/
    /******************************************************************************/

#define DIAG_CMN_MAX(a, b)	(((a) > (b)) ? (a) : (b))
#define DIAG_CMN_MIN(a, b)	(((a) > (b)) ? (b) : (a))
#define DIAG_CMN_ABS(x)		(((x) < 0) : (-x) : (x))

    /**
     * Sometimes libraries allow to pass "user data" to a callback, in a form of a void pointer.
     * From time to time we need to pass an integer instead of a pointer. We have to allocate an integer.
     * This is inconvenient to have to free this litte amount of memory at some later time.
     *
     * These macros only allow storing integers in pointers, and only preserver 32-bits of integer,
     * value outside the range of a 32-bit integer will be mangled.
     */
#define DIAG_CMN_INT_TO_POINTER(u)	((void *)	((long) (u)))
#define DIAG_CMN_POINTER_TO_INT(p)	((int)		((long) (p)))
#define DIAG_CMN_UINT_TO_POINTER(u)	((void *)	((long) (u)))
#define DIAG_CMN_POINTER_TO_UINT(p)	((uint32_t)     ((long) (p)))

#define DIAG_CMN_INVALID_VALUE		(0xFFFFFFFF)
#define DIAG_CMN_INVALID_CLIENTID	(0xFFFFFFFF)

    /******************************************************************************/
    /******************************************************************************/
    /******************************************************************************/

    /**
     * @def DIAG_CMN_ALIGN
     *
     * Make a value or an address multiple of __DIAG_ALIGNMENT
     */
#ifndef __DIAG_ALIGNMENT
#define __DIAG_ALIGNMENT	(4U)
#endif

#define DIAG_CMN_ALIGN(x)	(((x) + (__DIAG_ALIGNMENT-1)) &~ (__DIAG_ALIGNMENT-1))

    /******************************************************************************/
    /*** L I M I T S **************************************************************/
    /******************************************************************************/

    /**
     * @def DIAG_CMN_NB_MW_PROCESSES
     *
     * Number of processes in the middleware
     *
     */
#define DIAG_CMN_NB_MW_PROCESSES		(4UL)

    /**
     * @def DIAG_CMN_QUEUE_SIZE_LIMIT
     *
     * Maximum number of element in queue
     */
#define DIAG_CMN_QUEUE_SIZE_LIMIT		(512UL)

    /**
     * @def DIAG_CMN_SEGMENT_TABLE_SIZE_LIMIT
     *
     * Maximum number of segments in table
     */
#define DIAG_CMN_SEGMENT_TABLE_SIZE_LIMIT	DIAG_CMN_QUEUE_SIZE_LIMIT

    /**
     * @def DIAG_CMN_SEGMENT_TABLE_SIZE_LIMIT
     *
     * Number of segments reserved for internal use
     */
#define  DIAG_CMN_SEGMENT_TABLE_SIZE_RESERVED       1UL

    /**
     * @def DIAG_CMN_SEGMENT_TABLE_SIZE_LIMIT
     *
     * Maximum number of segments available for external use
     */
#define  DIAG_CMN_SEGMENT_TABLE_SIZE_AVAILABLE      (DIAG_CMN_SEGMENT_TABLE_SIZE_LIMIT - DIAG_CMN_SEGMENT_TABLE_SIZE_RESERVED)

    /**
     * @def DIAG_CMN_SEGMENT_TABLE_CHUNKSZ
     *
     * Maximum number of segments in table
     */
#define DIAG_CMN_SEGMENT_TABLE_CHUNKSZ		(DIAG_CMN_SEGMENT_TABLE_SIZE_LIMIT / 4)

    /******************************************************************************/
    /*** S T R I N G S  L E N G T H ***********************************************/
    /******************************************************************************/

    /**
     * @def DIAG_CMN_RPC_DESCRIPTION_STRLEN
     *
     * Length of the string describing a RPC function. (i.e : "Get COMP memory free size").
     */
#define DIAG_CMN_RPC_DESCRIPTION_STRLEN		(128UL)

    /**
     * @def DIAG_CMN_RPC_NAME_STRLEN
     *
     * Length of the name of the RPC method (i.e : "COMP_P_MyRPCFunction").
     */
#define DIAG_CMN_RPC_NAME_STRLEN		(64UL)

    /**
     * @def DIAG_CMN_RPC_ARGS_STRLEN
     *
     * Length of the name of the arguments of a RPC method (i.e : "size", "time").
     */
#define DIAG_CMN_RPC_ARGS_STRLEN		(16UL)

    /**
     * @def DIAG_CMN_FMTOBJ_STRLEN
     *
     * Length of optional format strings (i.e : file name, function name...).
     */
#define DIAG_CMN_FMTOBJ_STRLEN			(64UL)

    /**
     * @def DIAG_CMN_FMTPATTERN_STRLEN
     *
     * Length of the printf-like string pattern passed to 
     */
#define DIAG_CMN_FMTPATTERN_STRLEN		(64UL)

    /**
     * @def DIAG_CMN_HEXDIGIT_STRLEN
     *
     * Length of a stringified hexadecimal number (i.e. "ABCDEF01").
     */
#define DIAG_CMN_HEXDIGIT_STRLEN		(8UL)

    /**
     * @def DIAG_CMN_DECDIGIT_STRLEN
     *
     * Length of a stringified decimal number (i.e. "65635").
     */
#define DIAG_CMN_DECDIGIT_STRLEN		(5UL)

    /**
     * @def DIAG_CMN_OPTIONAL_TRACEHEADER_STRLEN
     *
     * Length of the greatest optional trace header (i.e : "<A:diag_log_ft_tests F:DIAG_LOG_TST_PrinterThread L:126   M:diag_log_functional_tests.c P:0x00001c96 T:0xb7595bb0 >")
     */
#define DIAG_CMN_OPTIONAL_TRACEHEADER_STRLEN	(4*DIAG_CMN_FMTOBJ_STRLEN+2*DIAG_CMN_HEXDIGIT_STRLEN+8+3)       /* 160 bytes max : cf. NDS document LQ-350B */

    /**
     * @def DIAG_CMN_MANDATORY_TRACEHEADER_STRLEN
     *
     * Length of the greatest optional trace header (i.e : "NDS: ^1170336230"342.936 !1   -L0P7318  ")
     */
#define DIAG_CMN_MANDATORY_TRACEHEADER_STRLEN	(48UL)

    /**
     * @def DIAG_CMN_TRACEBUFFER_STRLEN
     *
     * Circular chunck buffers = DIAG_CMN_TRACEBUFFER_NBENTRIES * chunk
     *
     * Chunk buffer format :
     *
     * @verbatim
     *
     *  |<------------------------------------------- DIAG_CMN_TRACEBUFFER_STRLEN ------------------------------------------------->|
     *  |                                                                                                                           |
     *  |<- DIAG_CMN_MANDATORY_TRACEHEADER_STRLEN ->|<---- DIAG_CMN_OPTIONAL_TRACEHEADER_STRLEN ----->|<- DIAG_CMN_USERMSG_STRLEN ->|
     *  |                                           |                                                 |                             |
     *  +===========================================+=================================================+=============================+
     *  | NDS:^1170336230342.936 !1 -L0P7318        | <F:MyFunction L:126 P:0x00001c96 T:0xb7595bb0 > | This a user message         |
     *  +===========================================+=================================================+=============================+
     * 
     * @endverbatim
     *
     * Maximum length of a trace line (mandatory/optional header field + user message)
     * Size _must_ be a multiple of 4
     */
#define DIAG_CMN_TRACEBUFFER_STRLEN		(512UL)

    /**
     * @def DIAG_CMN_USERMSG_STRLEN
     *
     * Maximum length of the user message.
     */
#define DIAG_CMN_USERMSG_STRLEN			(DIAG_CMN_TRACEBUFFER_STRLEN-(DIAG_CMN_MANDATORY_TRACEHEADER_STRLEN))

    /******************************************************************************/
    /******************************************************************************/
    /******************************************************************************/

    /**
     * @brief Function that can be remotely invoked by an operator (this is a Remote Procedure Call : RPC).
     *        An operator could be an user who wants request component information via a CLI (Command Line Interface) on a PC.
     *
     * @param[in]	ppArgv			An array of null-terminated string containing 'uiArgc' entries.
     * @param[in]	uiArgc			Number of arguments that must be parsed in the list of arguments.
     * @param[out]	ppReturnMessageStr	A pointer on a string buffer containing the return message of the RPC (i.e. : "Size = 4096" or "Invalid parameters").
     * @param[out]	puiReturnMessageStrLen	Length of the string buffer 'ppReturnMessageStr'.
     *
     * @return	An allocated string buffer containing information requested by an operator.
     *
     * This is the responsability of the invokable function to convert arguments.

     * The following code presents an example to implement a RPC that returns information about the memory use:
     * @code
     * SYSTEM_STATUS COMP_P_RPCGetMemorySize(char ** ppArgumentsStringList, 
     *                                       uint32_t iNbArguments, 
     *                                       char ** ppExpectedInformation, 
     *                                       uint32_t * puiExpectedInformationLen)
     * {
     *
     *   #define OUTPUT_STRLEN	32
     *
     *   uint32_t uiMemorySize;
     *   int iMemInfo;
     *
     *   if(   iNbArguments != 1 
     *      || !ppArgumentsStringList 
     *      || !ppExpectedInformation 
     *      || !puiExpectedInformationLen) return COMP_STATUS_ERROR;			// Unexpected input parameters
     *   
     *   iMemInfo = atoi(ppArgumentsStringList[0]);						// Convert string into integer
     *   if(iMemInfo <= MEMMAN_API_MemInfoUNDEF || iMemInfo >= MEMMAN_API_MemInfoLastValue)
     *	return COMP_STATUS_ERROR;							// Convertion error
     *
     *  *ppExpectedInformation = MEMMAN_API_CallocStatic(OUTPUT_STRLEN, sizeof **ppExpectedInformation);
     *  if(!*ppExpectedInformation) return COMP_STATUS_ERROR;
     *
     *  uiMemorySize = MEMMAN_API_GetMemorySize(((MEMMAN_API_MemInfo)) iMemInfo);
     *
     *  switch(iMemInfo)
     *  {
     *	case MEMMAN_API_MemInfoPoolTotalSize:
     *		sprintf(*ppExpectedInformation, "Total size = %d", uiMemorySize);
     *		break;
     *	[...]
     *  }
     *  
     *  *puiExpectedInformationLen = strlen(*ppExpectedInformation);
     *
     *  return COMP_STATUS_SUCCESS;
     * }
     *
     * @endcode
     */
    typedef SYSTEM_STATUS (*DIAG_CMN_pfRPCFunction_t) (uint32_t uiArgc,
                                                      char **ppArgv,
                                                      char **ppReturnMessageStr,
                                                      uint32_t * puiReturnMessageStrLen);

    /**
     * @typedef DIAG_CMN_tRPCLookupObject_t
     *
     * Object containing pertinent RPC entry information to look for.
     */
    typedef struct _DIAG_CMN_tRPCLookupObject_t
    {
        uint32_t uiRPCLookupObjectIndex;
        char   *pRPCLookupObjectName;
    } DIAG_CMN_tRPCLookupObject_t;

    /**
     * @brief Pointer on a function able to compare RPC entries.
     *
     * @return	When entries matches, the comparaison function shall return 0, otherwise not 0.
     * 
     * @code
     *
     * int objectcmp(DIAG_CMN_tRPCLookupObject_t * pvInnerObject, DIAG_CMN_tRPCLookupObject_t * pvObject)
     * {
     *   char * s1 = DIAG_CMN_GetRPCLookupObjectName(pvInnerObject);
     *   char * s2 = DIAG_CMN_GetRPCLookupObjectName(pvObject);
     *   if(s1 == NULL || s2 == NULL) return -1;
     *   return strcmp(s1, s2);
     * }
     *
     * @endcode
     *
     */
    typedef int (*DIAG_CMN_pfRPCEntryCmpFunction_t) (DIAG_CMN_tRPCLookupObject_t * pvWantedObj,
                                                     DIAG_CMN_tRPCLookupObject_t * pvTableObj);

    /******************************************************************************/

    /**
     * @typedef DIAG_CMN_tRPCEntry_t
     *
     * Define a RPC entry
     *
     * A RPC entry have to be created by DIAG_CMN_RPCEntryCreate() call.
     */
    typedef struct _DIAG_CMN_tRPCEntry_t
    {
        uint32_t uiEntryIdx;
        char    acRPCEntryName[DIAG_CMN_RPC_NAME_STRLEN];       /**< Name of the RPC function (i.e. : __FUNCTION__) : a NULL-terminated string */
        char    acRPCEntryDescription[DIAG_CMN_RPC_DESCRIPTION_STRLEN];
                                                                    /**< Short description of the RPC (i.e : "Get component free memory size") : a NULL-terminated string */
        DIAG_CMN_pfRPCFunction_t  pfRPCFunction;                 /**< Function pointer to a remote callable function */
        uint32_t uiRPCEntryArgumentsCount;                              /**< Number of arguments of the RPC function */
        char  **ppRPCEntryArguments;                            /**< Table of arguments as NULL-terminated string (i.e : {"<flag>", "<size>"}) 
                                                     * used to print a usage message for the oprator (i.e. : "RPCGetMemorySize <flags> <size>") 
                                                     */
        pthread_mutex_t oLock;
    } DIAG_CMN_tRPCEntry_t;

    /******************************************************************************/

    /**
     * @typedef DIAG_CMN_tRPCTable_t
     * 
     * Table of RPC entries
     *
     * A RPC table have to be created by DIAG_CMN_RPCTableCreate() call.
     */
    typedef struct _DIAG_CMN_tRPCTable_t
    {
        uint32_t uiRPCTableCapacity;                    /**< Maximun number of RPC entries that the RPC table can contains */
        uint32_t uiRPCTableNbEntries;                   /**< The current number of RPC entries in the RPC table */
        DIAG_CMN_tRPCEntry_t **pptRPCEntries;           /**< Table of RPC entries */
        pthread_mutex_t oLock;
    } DIAG_CMN_tRPCTable_t;

    /******************************************************************************/
    /*** P U B L I C  A P I *******************************************************/
    /******************************************************************************/

    /**
     * @brief	Create a new RPC table
     * 
     * @param[in]	uiRPCTableCapacity	Maximum number of RPC entries that the RPC table can contains.
     *
     * @return	A successfull call returns a pointer to a new RPC table, otherwise NULL.
     *
     * @see	DIAG_CMN_RPCTableGetCapacity(), DIAG_CMN_RPCTableGetSize(), DIAG_CMN_RPCEntryCreate(), DIAG_CMN_RPCEntryInsert()
     */
    extern DIAG_CMN_tRPCTable_t *__DIAG_CMN_RPCTableCreate(uint32_t uiRPCTableCapacity);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_CMN_RPCTableCreate			__DIAG_CMN_RPCTableCreate
#else
# define DIAG_CMN_RPCTableCreate(uiRPCTableCapacity)	((DIAG_CMN_tRPCTable_t *) 0)
#endif

    /******************************************************************************/

    /**
     * @brief	Get a RPC entry by its index in the RPC table.
     * 
     * @param[in]	ptRPCTable	A pointer to a RPC table previously created by DIAG_CMN_RPCTableCreate().
     * @param[in]	uiIndex		Index of the RPC entry in the table.
     *
     * @return	A successfull call returns a pointer to the RPC entry, otherwise NULL.
     *
     * @see DIAG_CMN_RPCTableCreate()
     */
    extern DIAG_CMN_tRPCEntry_t *__DIAG_CMN_RPCTableGetEntryByIndex(DIAG_CMN_tRPCTable_t *
                                                                    ptRPCTable, uint32_t uiIndex);
#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_CMN_RPCTableGetEntryByIndex			__DIAG_CMN_RPCTableGetEntryByIndex
#else
# define DIAG_CMN_RPCTableGetEntryByIndex(ptRPCTable, uiIndex)	((DIAG_CMN_tRPCEntry_t *) 0)
#endif

    /******************************************************************************/

    /**
     * @brief	Get the maximun number of RPC entries that the RPC table can contains.
     * 
     * @param[in]	ptRPCTable	A pointer to a RPC table previously created by DIAG_CMN_RPCTableCreate().
     *
     * @return	A successfull call returns the capacity of the RPC table, otherwise DIAG_CMN_INVALID_VALUE.
     *
     * @see DIAG_CMN_RPCTableCreate()
     */
    extern uint32_t __DIAG_CMN_RPCTableGetCapacity(DIAG_CMN_tRPCTable_t * ptRPCTable);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_CMN_RPCTableGetCapacity			__DIAG_CMN_RPCTableGetCapacity
#else
# define DIAG_CMN_RPCTableGetCapacity(ptRPCTable)	((uint32_t) DIAG_CMN_INVALID_VALUE)
#endif

    /******************************************************************************/

    /**
     * @brief	Get the current number of RPC entries in the RPC table.
     * 
     * @param[in]	ptRPCTable	A pointer to a RPC table previously created by DIAG_CMN_RPCTableCreate().
     *
     * @return	A successfull call returns the current number of RPC entries in the RPC table, otherwise DIAG_CMN_INVALID_VALUE.
     *
     * @see DIAG_CMN_RPCTableCreate()
     */
    extern uint32_t __DIAG_CMN_RPCTableGetSize(DIAG_CMN_tRPCTable_t * ptRPCTable);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_CMN_RPCTableGetSize		__DIAG_CMN_RPCTableGetSize
#else
# define DIAG_CMN_RPCTableGetSize(ptRPCTable)	((uint32_t) DIAG_CMN_INVALID_VALUE)
#endif

    /******************************************************************************/

    /**
     * @brief	Retrieve the description of a RPC callback.
     * 
     * @param[in]	ptRPCEntry	A pointer to a RPC entry previously created by DIAG_CMN_RPCEntryCreate().
     *
     * @return	A successfull call returns a NULL-terminated string, otherwise NULL.
     *
     * @see DIAG_CMN_RPCEntryCreate()
     */

    extern char *__DIAG_CMN_RPCEntryGetDescription(DIAG_CMN_tRPCEntry_t * ptRPCEntry);
#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_CMN_RPCEntryGetDescription		__DIAG_CMN_RPCEntryGetDescription
#else
# define DIAG_CMN_RPCEntryGetDescription(ptRPCEntry)	((char *) "(nil)")
#endif

    /******************************************************************************/

    /**
     * @brief	Retrieve the name of a RPC callback.
     * 
     * @param[in]	ptRPCEntry	A pointer to a RPC entry previously created by DIAG_CMN_RPCEntryCreate().
     *
     * @return	A successfull call returns a NULL-terminated string, otherwise NULL.
     *
     * @see DIAG_CMN_RPCEntryCreate()
     */

    extern char *__DIAG_CMN_RPCEntryGetName(DIAG_CMN_tRPCEntry_t * ptRPCEntry);
#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_CMN_RPCEntryGetName		__DIAG_CMN_RPCEntryGetName
#else
# define DIAG_CMN_RPCEntryGetName(ptRPCTable)	((char *) "(nil)")
#endif
    /******************************************************************************/

    /**
     * @brief	Create a new RPC table.
     * 
     * @param[in]	acRPCEntryName			Name of the RPC entry as a NULL-terminated string.
     * @param[in]	acRPCEntryDescription		Description of the RPC entry as a NULL-terminated string.
     * @param[in]	pfRPCFunction			A remotly callable function : the RPC.
     * @param[in]	uiRPCEntryArgumentsCount	Number of argument of the RPC function.
     * @param[in]	ppRPCEntryArguments		Table of arguments (as NULL-terminated string) of the RPC function.
     *
     * @return	A successfull call returns a pointer to a new RPC entry, otherwise NULL.
     *
     * @see	DIAG_CMN_RPCEntryExtract(), DIAG_CMN_RPCEntryInsert()
     */
    extern DIAG_CMN_tRPCEntry_t *__DIAG_CMN_RPCEntryCreate(char
                                                           acRPCEntryName[DIAG_CMN_RPC_NAME_STRLEN],
                                                           char
                                                           acRPCEntryDescription
                                                           [DIAG_CMN_RPC_DESCRIPTION_STRLEN],
                                                           DIAG_CMN_pfRPCFunction_t pfRPCFunction,
                                                           uint32_t uiRPCEntryArgumentsCount,
                                                           char **ppRPCEntryArguments);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_CMN_RPCEntryCreate	__DIAG_CMN_RPCEntryCreate
#else
# define DIAG_CMN_RPCEntryCreate(acRPCEntryName, acRPCEntryDescription, pfRPCFunction, uiRPCEntryArgumentsCount, ppRPCEntryArguments) ((DIAG_CMN_tRPCEntry_t *) 0)
#endif

    /******************************************************************************/

    /**
     * @brief	Destroy a RPC entry previously extracted from the RPC table.
     * 
     * @param[in]	ptRPCEntry	A pointer to a RPC entry previously created by DIAG_CMN_RPCEntryCreate().
     *
     * @see DIAG_CMN_RPCTableCreate(), DIAG_CMN_RPCEntryCreate(), DIAG_CMN_RPCEntryInsert(), DIAG_CMN_RPCEntryExtract()
     */
    extern void __DIAG_CMN_RPCEntryDestroy(DIAG_CMN_tRPCEntry_t * ptRPCEntry);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_CMN_RPCEntryDestroy		__DIAG_CMN_RPCEntryDestroy
#else
# define DIAG_CMN_RPCEntryDestroy(ptRPCEntry)	((void) (0))
#endif

    /******************************************************************************/

    /**
     * @brief	Insert a new entry in the RPC table.
     *
     * @param[in]	ptRPCTable	A pointer to a RPC table previously created by DIAG_CMN_RPCTableCreate().
     * @param[in]	ptRPCEntry	A pointer to a RPC entry previously created by DIAG_CMN_RPCEntryCreate().
     *
     * @return	A successfull call returns a pointer on the inserted RPC entry, otherwise NULL
     *
     * @see DIAG_CMN_RPCTableCreate(), DIAG_CMN_RPCEntryCreate()
     */
    extern DIAG_CMN_tRPCEntry_t *__DIAG_CMN_RPCEntryInsert(DIAG_CMN_tRPCTable_t * ptRPCTable,
                                                           DIAG_CMN_tRPCEntry_t * ptRPCEntry);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_CMN_RPCEntryInsert				__DIAG_CMN_RPCEntryInsert
#else
# define DIAG_CMN_RPCEntryInsert(ptRPCTable, ptRPCEntry)	((DIAG_CMN_tRPCEntry_t *) 0)
#endif

    /******************************************************************************/

    /**
     * @brief	Extract an inserted entry from the RPC table.
     *
     * @param[in]	ptRPCTable	A pointer to a RPC table previously created by DIAG_CMN_RPCTableCreate().
     * @param[in]	ptRPCEntry	A pointer to a RPC entry previously created by DIAG_CMN_RPCEntryCreate().
     *
     * @return	A successfull call returns a pointer on the extracted RPC entry, otherwise NULL.
     *
     * @see DIAG_CMN_RPCTableCreate(), DIAG_CMN_RPCEntryCreate(), DIAG_CMN_RPCEntryInsert()
     */
    extern DIAG_CMN_tRPCEntry_t *__DIAG_CMN_RPCEntryExtract(DIAG_CMN_tRPCTable_t * ptRPCTable,
                                                            DIAG_CMN_tRPCEntry_t * ptRPCEntry);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_CMN_RPCEntryExtract				__DIAG_CMN_RPCEntryExtract
#else
# define DIAG_CMN_RPCEntryExtract(ptRPCTable, ptRPCEntry)	((DIAG_CMN_tRPCEntry_t *) 0)
#endif

    /******************************************************************************/

    /**
     * @brief	Get the index of a RPC entry inside the RPC table.
     *
     * @param[in]	ptRPCEntry	A pointer to a RPC entry previously created by DIAG_CMN_RPCEntryCreate().
     *
     * @return	A successfull call returns the index of the RPC entry in the RPC table, otherwise DIAG_CMN_INVALID_VALUE.
     *
     * @see DIAG_CMN_RPCTableCreate(), DIAG_CMN_RPCEntryCreate(), DIAG_CMN_RPCEntryInsert()
     */
    extern uint32_t __DIAG_CMN_RPCEntryGetIndex(DIAG_CMN_tRPCEntry_t * ptRPCEntry);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_CMN_RPCEntryGetIndex				__DIAG_CMN_RPCEntryGetIndex
#else
# define DIAG_CMN_RPCEntryGetIndex(ptRPCEntry)			((uint32_t) DIAG_CMN_INVALID_VALUE)
#endif

    /******************************************************************************/

    /**
     * @brief Instanciate a look up object to find a RPC entry.
     *
     * @param[out] ptRPCLookupObject  Search object to instanciate.
     * @param[in]	 uiRPCLookupObjectIndex		Index value to look for in RPC table entries.
     * @param[in]	 pRPCLookupObjectName			Entries name to look for in RPC table.
     * 
     * @see DIAG_CMN_RPCEntryLookup()
     */
    extern void __DIAG_CMN_SetRPCLookupObject(DIAG_CMN_tRPCLookupObject_t * ptRPCLookupObject,
                                              uint32_t uiRPCLookupObjectIndex,
                                              char *pRPCLookupObjectName);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
#define DIAG_CMN_SetRPCLookupObject	__DIAG_CMN_SetRPCLookupObject
#else
#define DIAG_CMN_SetRPCLookupObject(ptRPCLookupObject, uiRPCLookupObjectIndex, pRPCLookupObjectName)	((void) 0)
#endif

    /******************************************************************************/

    /**
     * @brief Get RPC entry name from a look up object.
     *
     * @param[in] ptRPCLookupObject  Search object instanciated by DIAG_CMN_SetRPCLookupObject() call.
     *
     * @return On success, this call returns the RPC entry name, otherwise NULL.
     *
     * @see DIAG_CMN_SetRPCLookupObject()
     */
    extern char *__DIAG_CMN_GetRPCLookupObjectName(DIAG_CMN_tRPCLookupObject_t * ptRPCLookupObject);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
#define DIAG_CMN_GetRPCLookupObjectName	__DIAG_CMN_GetRPCLookupObjectName
#else
#define DIAG_CMN_GetRPCLookupObjectName(ptRPCLookupObject)	((char *) "(nil)")
#endif

    /******************************************************************************/

    /**
     * @brief Get RPC entry index from a look up object.
     *
     * @param[in] ptRPCLookupObject  Search object instanciated by DIAG_CMN_SetRPCLookupObject() call.
     *
     * @return On success, this call return the RPC entry index, otherwise DIAG_CMN_INVALID_VALUE.
     *
     * @see DIAG_CMN_SetRPCLookupObject()
     */
    extern uint32_t __DIAG_CMN_GetRPCLookupObjectIndex(DIAG_CMN_tRPCLookupObject_t *
                                                       ptRPCLookupObject);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
#define DIAG_CMN_GetRPCLookupObjectIndex	__DIAG_CMN_GetRPCLookupObjectIndex
#else
#define DIAG_CMN_GetRPCLookupObjectIndex(ptRPCLookupObject)	((uint32_t) DIAG_CMN_INVALID_VALUE)
#endif

    /******************************************************************************/

    /**
     * @brief	Look for a RPC entry by its function name inside the RPC table.
     *
     * @param[in]	ptRPCTable						A pointer to a RPC table previously created by DIAG_CMN_RPCTableCreate().
     * @param[in] ptRPCLookupObject			A pointer on data to look for in a RPC entry.
     * @param[in]	pfRPCEntryCmpFunction	A function pointer on a function to compare RPC entries.
     *
     * @return	A successfull call returns a pointer to an existing RPC entry, otherwise NULL.
     *
     * @see DIAG_CMN_RPCTableCreate(), DIAG_CMN_RPCEntryCreate()
     */
    extern DIAG_CMN_tRPCEntry_t *__DIAG_CMN_RPCEntryLookup(DIAG_CMN_tRPCTable_t * ptRPCTable,
                                                           DIAG_CMN_tRPCLookupObject_t *
                                                           ptRPCLookupObject,
                                                           DIAG_CMN_pfRPCEntryCmpFunction_t
                                                           pfRPCEntryCmpFunction);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_CMN_RPCEntryLookup	__DIAG_CMN_RPCEntryLookup
#else
# define DIAG_CMN_RPCEntryLookup(ptRPCTable, ptRPCLookupObject, pfRPCEntryCmpFunction)	((DIAG_CMN_tRPCEntry_t *) 0)
#endif

    /******************************************************************************/

    /**
     * @brief	Destroy a RPC table and all its RPC entries.
     *
     * @param[in]	ptRPCTable	A pointer to a RPC table previously created by DIAG_CMN_RPCTableCreate().
     * 
     * @post	The behavior of calls to DIAG_CMN_RPC*() functions is undefined after calling DIAG_CMN_RPCTableDestroy().
     *
     * @see DIAG_CMN_RPCTableCreate()
     */
    extern void __DIAG_CMN_RPCTableDestroy(DIAG_CMN_tRPCTable_t * ptRPCTable);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_CMN_RPCTableDestroy		__DIAG_CMN_RPCTableDestroy
#else
# define DIAG_CMN_RPCTableDestroy(ptRPCTable)	((void) 0)
#endif

    /******************************************************************************/

    /**
     * @brief	Invoke a RPC callback.
     * 
     * @param[in]	 ptRPCEntry		A pointer to a RPC entry previously created by DIAG_CMN_RPCEntryCreate().
     * @param[out] ppReturnMessageStr	Callback returned message.
     * @param[out] puiReturnMessageStrLen String length of the callback returned message.
     *
     * @return	A successfull call returns a valid SYSTEM_STATUS value, otherwise SYSTEM_STATUS object is set with 0x000000FF.
     *
     * @see DIAG_CMN_RPCEntryCreate()
     */

    extern SYSTEM_STATUS __DIAG_CMN_RPCEntryInvoke(DIAG_CMN_tRPCEntry_t * ptRPCEntry,
                                                   char **ppReturnMessageStr,
                                                   uint32_t * puiReturnMessageStrLen);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_CMN_RPCEntryInvoke		__DIAG_CMN_RPCEntryInvoke
#else
# define DIAG_CMN_RPCEntryInvoke(ptRPCEntry, ppReturnMessageStr, puiReturnMessageStrLen)	((SYSTEM_STATUS) 0)
#endif

    /******************************************************************************/

    /**
     * @brief	Convert a byte buffer into a string representing a dump.
     *
     * @param[in]	pOutputBuffer		Pointer to a memory area where there is a string buffer representing a dumped byte buffer.
     * @param[in]	puiInputBuffer		Pointer to the byte buffer to dump.
     * @param[in]	uiInputBufferLen        Length of the byte buffer to dump.
     * 
     * @return	0	byte buffer successfully converted.
     * @return	-1	invalid parameters or no more memory.
     */
    extern int __DIAG_CMN_DumpBuffer(char *pOutputBuffer, uint8_t * puiInputBuffer,
                                     uint32_t uiInputBufferLen);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_CMN_DumpBuffer							__DIAG_CMN_DumpBuffer
#else
# define DIAG_CMN_DumpBuffer(pOutputBuffer, puiInputBuffer, uiInputBufferLen)	((int) (-1))
#endif

/**
 * @endcond 
 */

    /******************************************************************************/

    /**
     * @brief Returns component version string
     *
     * Retrieves the standard component's version string, whose length cannot exceed COMPONENT_MAX_VERSION_STRING_LENGTH 
     *
     * @param[out] pStaticVersionString null terminated version string 
     *
     * @retval #DIAG_STATUS_SUCCESS 
     *
     */
    extern SYSTEM_STATUS DIAG_GetVersionString(char *pStaticVersionString);

/** @brief Define all pertinent information about a segment (or client) */
    typedef struct _DIAG_CMN_tSegmentProperties_t
    {
        uint32_t uiClientId;                            /** Registered client identifier (database primary key) */
        uint8_t acSegment[DIAG_CMN_SEGMENT_NAME_STRLEN];/** Trace segment string */
        uint32_t uiSegmentLen;                          /** Length of the null-terminated string */
        uint32_t uiTraceBitPattern;                     /** DIAG_CMN_TRACE_* bit mask */
        DIAG_CMN_eTraceState_t eTraceState;     /** Status of the traces (active or not) */
        DIAG_CMN_tRPCTable_t *ptRPCTable;       /** Pointer on a function table (not implemented) */
    } DIAG_CMN_tSegmentProperties_t;

#ifdef __cplusplus
}
#endif

/** 
 * @}
 */

#endif                                 /* DIAG_CMN_H_ */
