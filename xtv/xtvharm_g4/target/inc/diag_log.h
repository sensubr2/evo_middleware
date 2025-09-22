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

#ifndef _DIAG_LOG_H_
#define _DIAG_LOG_H_
#define DIAG_USE_PRINTF
/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/

#if ((defined(DIAG_RELEASE) || defined(__DIAG_RELEASE)) && ((defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))))
#error --- Both DIAG_RELEASE_DBG and DIAG_RELEASE are defined
#endif

#if ((defined(DIAG_RELEASE) || defined(__DIAG_RELEASE)) && ((defined(DIAG_DEBUG) || defined(__DIAG_DEBUG))))
#error --- Both DIAG_DEBUG and DIAG_RELEASE are defined
#endif

#if ((defined(DIAG_DEBUG) || defined(__DIAG_DEBUG)) && ((defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))))
#error --- Both DIAG_RELEASE_DBG and DIAG_DEBUG are defined
#endif

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) && !(defined(DIAG_LOG_NDEBUG) || defined(__DIAG_LOG_NDEBUG))
#include <stdlib.h>
#include <string.h>
#endif

#include "diag_common.h"

#ifdef DIAG_BINARY_MODE
	#include "diag_binary.h"
#endif	

/******************************************************************************/
/*** P U B L I C  A P I *******************************************************/
/******************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup DIAG_LOG		DIAG_LOG : Diagnostics library API (Logger)
 */

/******************************************************************************/
/*** M A C R O S **************************************************************/
/******************************************************************************/

/** 
 * @addtogroup DIAG_LOG
 * 
 * This library provides methods to log traces into standard output or to route them via the Controller (a log server) whether it is running.
 *
 * A client which uses this library shall be able:
 *	- to format traces with helpful information,
 *	- to output traces into standard output or route them via the Controller.
 *
 * @par Example code how to initialize diag and output a trace:
 *
 * @code
 * DIAG_LOG_uiSegmentId_t seg_id;
 *
 * DIAG_DECLARE_FUNCTION("My_Function_Name");
 * 
 * // Initialize library
 * if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
 * {
 *    // error
 * }
 *
 * // Register a segment to ouput traces
 * if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment("COMP", 4, NULL, &seg_id))
 * {
 *    // error
 * }
 *
 * // Print an information message
 * DIAG_LOG_INFO(seg_id,("Diag is now intialized for component %s","COMP"));
 * @endcode
 * 
 * @par Macro expansion
 *
 * All diag calls are macros. Here is a summary of macro expansion per build type:
 * - DEBUG: All diag macros are expanded.
 * - RELEASE_DBG: Only FATAL, ERROR, WARN, MILESTONE and ASSERT macros are expanded, all others are emptied.
 * - RELEASE: No diag at all. All macros are emptied.
 * 
 * It is also possible to empty some macros in debug build in order to reduce binary size or have better performance. To do so, use these defines when building:
 *
 * - DIAG_DISABLE_INFO_TRACES
 * - DIAG_DISABLE_FN_ENTRY_EXIT_TRACES
 * - DIAG_DISABLE_API_ENTRY_EXIT_TRACES
* - DIAG_DISABLE_CB_ENTRY_EXIT_TRACES
 * - DIAG_DISABLE_EVENT_TRACES
 * - DIAG_DISABLE_PARAMS_TRACES
 * - DIAG_DISABLE_RETURN_TRACES
 * - DIAG_DISABLE_HEXDUMP_TRACES
 * 
 * @{
 */

#define DIAG_LOG_ID     (1)

/** @brief Status returned when an action is successfully performed */
#define DIAG_LOG_STATUS_SUCCESS			SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_NONE, DIAG_CMN_E_SUCCESS)

/** @brief Status returned when a IPC connection failed */
#define DIAG_LOG_STATUS_CNX_FAILURE		SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_FATAL, DIAG_CMN_E_CNX)

/** @brief Status returned when a memory allocation fails */
#define DIAG_LOG_STATUS_MEM_FAILURE		SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_FATAL, DIAG_CMN_E_MEM)

/** @brief Status returned when an object query fails */
#define DIAG_LOG_STATUS_QUERY_FAILURE		SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_SEVERE, DIAG_CMN_E_NOT_FOUND)

/** @brief Status returned when invalid parameters are set */
#define DIAG_LOG_STATUS_PARAM_FAILURE		SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_SEVERE, DIAG_CMN_E_BAD_PARAM)

/** @brief Status returned when an internal function fails */
#define DIAG_LOG_STATUS_INTERN_FAILURE		SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_SEVERE, DIAG_CMN_E_INTERNAL)

/** @brief Status returned when a singleton method is recalled (ie : DIAG_LOG_Init()) */
#define DIAG_LOG_STATUS_ADONE_FAILURE		SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_WARNING, DIAG_CMN_E_ARDY_DONE)
#define DIAG_LOG_STATUS_ADONE_WARNING		SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_WARNING, DIAG_CMN_E_ARDY_DONE)

/** @brief Status returned when an object is already present in the component */
#define DIAG_LOG_STATUS_AEXIST_FAILURE		SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_WARNING, DIAG_CMN_E_ARDY_EXIST)
#define DIAG_LOG_STATUS_AEXIST_WARNING		SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_WARNING, DIAG_CMN_E_ARDY_EXIST)

/** @brief Status returned when an object version is invalid */
#define DIAG_LOG_STATUS_VERSION_FAILURE		SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_WARNING, DIAG_CMN_E_BAD_VERSION)
#define DIAG_LOG_STATUS_VERSION_WARNING		SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_WARNING, DIAG_CMN_E_BAD_VERSION)

/******************************************************************************/

/** @brief Trace segment identifier type */
    typedef uint32_t DIAG_LOG_uiSegmentId_t;

/**
 * @cond PRIVATE_API
 */

#define DIAG_LOG_INVALID_BUFFER_IDX	(0xFFFFFFFFUL)
#define DIAG_LOG_INVALID_SEGMENTID	(0x00BEDEADUL)

    /*lint -esym(960,16.1) var arg list matches printf - OK S. Taylor 11-Nov-09*/
    extern void __DIAG_LOG_Write(uint32_t uiSegmentId, DIAG_CMN_eTraceLevel_t eTraceLevel,
    		char *pFilename, char *pFunction, uint32_t uiLine, ...);
    /*lint +esym(960,16.1) */

#if ((defined(DIAG_MIN_FOOTPRINT)) && ((defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))))
# define __DIAG_LOG_WRITE(segId, level, flieName, functionName, line, ...) \
	 __DIAG_LOG_Write(segId, level, flieName, functionName, line, __VA_ARGS__)

# define __DIAG_EXPAND_BUF(...) __VA_ARGS__

# if (defined (DIAG_BINARY_MODE))
#  define __DIAG_LOG_BINARY_WRITE(fleId, line, segId, level, ...) __DIAG_LOG_Binary_Write(fleId, line, segId, level, __VA_ARGS__)

# endif /* DIAG_BINARY_MODE */
#endif /* DIAG_MIN_FOOTPRINT */

/**
 * @brief Wrap libc abort() call for DIAG_LOG_ASSERT_* macros.
 */
#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) && !(defined(DIAG_LOG_NDEBUG) || defined(__DIAG_LOG_NDEBUG))
#define __DIAG_LOG_Abort	abort
#else
#define __DIAG_LOG_Abort() ((void) (0))
#endif

/**
 * @def DIAG_LOG_F2S_PRINT
 * 
 * @param[in] id 		 Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] type	 Type of the content of the trace buffer (must be DIAG_CMN_TEXT).
 * @param[in] level	 Level of traces.
 * @param[in]	detail Mask.
 * @param[in]	buf		 Pointer on a trace buffer.
 * 
 * Format and output a text trace buffer.
 */
#if (defined(DIAG_USE_PRINTF) || defined(__DIAG_USE_PRINTF))
# define DIAG_LOG_F2S_PRINT(id, level, detail, buf)	do {    \
    printf buf;							\
    printf("\n");						\
} while(0)
#else
# if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
#  if (defined(DIAG_MIN_FOOTPRINT))
#   define DIAG_LOG_F2S_PRINT(id, level, detail, buf) do { \
		__DIAG_LOG_WRITE(id, (DIAG_CMN_eTraceLevel_t) ((uint32_t)(detail) | (uint32_t)(level)), (char *) __FILE__, (char *) __DIAG_FUNCTION, (uint32_t) __LINE__, __DIAG_EXPAND_BUF buf);\
		} while(0)
#  else
#   define DIAG_LOG_F2S_PRINT(id, level, detail, buf) 	 do {		\
    if(DIAG_LOG_ValidTrace((id), (level)))				\
    {									\
        uint32_t uiBufferIndex = (uint32_t) DIAG_LOG_INVALID_BUFFER_IDX;						\
        if(((uint32_t) DIAG_LOG_INVALID_BUFFER_IDX) != (uiBufferIndex  = DIAG_LOG_GetExpandedTraceBufferIdx(buf))) \
        {								\
            DIAG_LOG_FormatAndLogTraceBuffer((id), (char *) __FILE__, (char *) __DIAG_FUNCTION, (uint32_t) __LINE__, (DIAG_CMN_eTraceLevel_t) ((uint32_t)(detail) | (uint32_t)(level)), uiBufferIndex); \
        }								\
    }									\
} while(0)
#  endif /* DIAG_MIN_FOOTPRINT */
# else
#  define DIAG_LOG_F2S_PRINT(id, level, detail, buf)	((void) (0))
# endif /* DIAG_DEBUG */
#endif

/**
 * @def DIAG_LOG_B2H_PRINT
 * 
 * @param[in] id 		 Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] type	 Type of the content of the trace buffer (must be DIAG_CMN_HEXDUMP).
 * @param[in] level	 Level of traces.
 * @param[in]	detail Mask.
 * @param[in] size	 Size of the trace buffer.
 * @param[in]	buf		 Pointer on a trace buffer.
 * 
 * Convert and output a binary buffer into a string buffer.
 */
#if (defined(DIAG_USE_PRINTF) || defined(__DIAG_USE_PRINTF))
# define DIAG_LOG_B2H_PRINT(id, level, detail, size, buf)	do {    \
    char acStrBuffer[DIAG_CMN_USERMSG_STRLEN];				\
    if(DIAG_CMN_DumpBuffer(&acStrBuffer[0], (uint8_t *) (buf), (uint32_t) (size))) break; \
    printf("%s\n", &acStrBuffer[0]);					\
} while(0)
#else
# if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
#  define DIAG_LOG_B2H_PRINT(id, level, detail, size, buf)	do {	\
    if(DIAG_LOG_ValidTrace((id), (level)))				\
    {									\
        char acStrBuffer[DIAG_CMN_USERMSG_STRLEN];			\
        uint32_t uiBufferIndex = (uint32_t) DIAG_LOG_INVALID_BUFFER_IDX;						\
        if(!DIAG_CMN_DumpBuffer(&acStrBuffer[0], (uint8_t *) (buf), (uint32_t) (size))) \
        {								\
            uiBufferIndex = DIAG_LOG_GetExpandedTraceBufferIdx((acStrBuffer)); \
            if(((uint32_t) DIAG_LOG_INVALID_BUFFER_IDX) != uiBufferIndex) \
            {								\
                DIAG_LOG_FormatAndLogTraceBuffer((id), (char *) __FILE__, (char *) __DIAG_FUNCTION, (uint32_t) __LINE__, (DIAG_CMN_eTraceLevel_t) ((uint32_t)(detail) | (uint32_t)(level)), uiBufferIndex); \
            }								\
        }								\
    }									\
} while(0)
# else
#  define DIAG_LOG_B2H_PRINT(id, level, detail, size, buf)	((void) (0))
# endif
#endif

/**
 * @def DIAG_LOG_F2B_WRITE
 * 
 * @param[in] id 		 Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] level	 	 Level of traces.
 * @param[in] buf		 Pointer on a trace buffer.
 * 
 * Format and output a text trace buffer.
 */
 
 /* !!!!!!!!!!!!! For test only, if DIAG_BINARY_AND_REGULAR is defined,
 the binary mode will also allows the regular DIAG prints  */
 
# if (defined (DIAG_BINARY_MODE) && (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)))
	# ifdef DIAG_BINARY_AND_REGULAR 
		#  define DIAG_LOG_F2B_WRITE(id, level, buf) 	 do {		\
			if(DIAG_LOG_ValidTrace((id), (level)))				\
			{									\
				uint32_t headerIndexBuffer = DIAG_LOG_BinaryWriteParams buf; \
					DIAG_LOG_BinaryWriteHeader (DIAG_FILE_ID, __LINE__, level, id, headerIndexBuffer);			\
				DIAG_LOG_F2S_PRINT((id), level, DIAG_CMN_TRACE_DETAIL_DEFAULT, buf);   \
			}									\
		} while(0)
	#elif defined(DIAG_CI_MIXED_MODE)
		#  define DIAG_LOG_F2B_WRITE(id, level, buf) 	 do {		\
			if(DIAG_LOG_ValidTrace((id), (level)))				\
			{									\
				uint32_t headerIndexBuffer = DIAG_LOG_BinaryWriteParams buf; \
					DIAG_LOG_BinaryWriteHeader (DIAG_FILE_ID, __LINE__, level, id, headerIndexBuffer);			\
				if ((DIAG_CMN_TRACE_FATAL == level) || (DIAG_CMN_TRACE_ERROR == level) || (DIAG_CMN_TRACE_WARN == level)  || \
					   	(DIAG_CMN_TRACE_ASSERT == level)) { \
					DIAG_LOG_F2S_PRINT((id), level, DIAG_CMN_TRACE_DETAIL_DEFAULT, buf);   \
				} \
			}									\
		} while(0)
	#elif (defined (DIAG_BINARY_CPP) || (!defined(DIAG_MIN_FOOTPRINT)))
		#  define DIAG_LOG_F2B_WRITE(id, level, buf) 	 do {		\
			if(DIAG_LOG_ValidTrace((id), (level)))				\
			{									\
				uint32_t headerIndexBuffer = DIAG_LOG_BinaryWriteParams buf;  \
				DIAG_LOG_BinaryWriteHeader (DIAG_FILE_ID, __LINE__, level, id, headerIndexBuffer);	\
			}									\
		} while(0)
	#else
		#  define DIAG_LOG_F2B_WRITE(id, level, buf)  do {		\
			__DIAG_LOG_BINARY_WRITE(DIAG_FILE_ID, __LINE__, id, level, __DIAG_EXPAND_BUF buf); \
		} while(0)
	#endif	
# else
#  define DIAG_LOG_F2B_WRITE(id, level, buf)	((void) (0))
# endif


/**
 * @endcond
 */

/******************************************************************************/

/** 
 * @brief Print a FATAL message.
 *
 * @param[in] id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] msg 	printf() formatted message.
 *
 * Output a Fatal unrecoverable trace message msg with recorded in the id segment.
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_FATAL(id, ("%i", intvar));
 * @endcode
 * @pre
 * 
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#ifdef DIAG_BINARY_MODE
#define DIAG_LOG_FATAL(id, msg)		DIAG_LOG_F2B_WRITE((id), DIAG_CMN_TRACE_FATAL, msg)
#else
#define DIAG_LOG_FATAL(id, msg)		DIAG_LOG_F2S_PRINT((id), DIAG_CMN_TRACE_FATAL, DIAG_CMN_TRACE_DETAIL_DEFAULT, msg)
#endif


/** 
 * @brief Print a MILESTONE message.
 *
 * @param[in] id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] msg 	printf() formatted message.
 *
 * Output a Milestone trace message msg with recorded in the id segment.
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_MIL(id, ("%i", intvar));
 * @endcode
 * @pre
 * 
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#if (defined(DIAG_RELEASE) || defined(__DIAG_RELEASE))
	#define DIAG_LOG_MIL(id, msg)		((void) (0))
#elif  defined(DIAG_RELEASE_MIL)
	#define DIAG_LOG_MIL(id, msg)		do {\
					        struct timespec tTime          = {0, 0};	\
																\
				                clock_gettime(CLOCK_REALTIME, &tTime);		\
					        printf("(%.010lu.%.06lu) ", tTime.tv_sec, tTime.tv_nsec / 1000); \
					        printf msg; \
					        printf("\n");	\
					        } while(0)
#elif defined(DIAG_BINARY_MODE)
#define DIAG_LOG_MIL(id, msg)		DIAG_LOG_F2B_WRITE((id), DIAG_CMN_TRACE_MILESTONE, msg)
#else
#define DIAG_LOG_MIL(id, msg)		DIAG_LOG_F2S_PRINT((id), DIAG_CMN_TRACE_MILESTONE, DIAG_CMN_TRACE_DETAIL_DEFAULT, msg)
#endif

/**
 * @brief Print an ERROR message.
 *
 * Output trace message of class Error.
 *
 * @param[in] id 		Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] msg 	printf() formatted message.
 *
 * Output trace message \a msg using segment \a id indicating a recoverable error.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_ERROR(id, ("%i", intvar));
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#ifdef DIAG_BINARY_MODE
#define DIAG_LOG_ERROR(id, msg)		DIAG_LOG_F2B_WRITE((id), DIAG_CMN_TRACE_ERROR, msg)
#else
#define DIAG_LOG_ERROR(id, msg)		DIAG_LOG_F2S_PRINT((id), DIAG_CMN_TRACE_ERROR, DIAG_CMN_TRACE_DETAIL_DEFAULT, msg)
#endif

/** 
 * @brief Print a WARN message.
 *
 * Output trace message of class Warn.
 *
 * @param[in] id 		Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] msg 	printf() formatted message.
 *
 * Output trace message \a msg using segment \a id indicating an significant run-time issue .
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_WARN(id, ("%i", intvar));
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#ifdef DIAG_BINARY_MODE
#define DIAG_LOG_WARN(id, msg)		DIAG_LOG_F2B_WRITE((id), DIAG_CMN_TRACE_WARN, msg)
#else
#define DIAG_LOG_WARN(id, msg)		DIAG_LOG_F2S_PRINT((id), DIAG_CMN_TRACE_WARN, DIAG_CMN_TRACE_DETAIL_DEFAULT, msg)
#endif

/**
 * @brief Print an INFO message.
 *
 * Output trace message of class Info.
 *
 * @param[in] id 		Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] msg 	printf() formatted message.
 *
 * Output an informational log message \a msg using segment \a id.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_INFO(id, ("%i", intvar));   
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */

#if (defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) || defined(DIAG_DISABLE_INFO_TRACES)
	#define DIAG_LOG_INFO(id, msg)		((void) (0))
#else
	#ifdef DIAG_BINARY_MODE
		#define DIAG_LOG_INFO(id, msg)		DIAG_LOG_F2B_WRITE((id), DIAG_CMN_TRACE_INFO, msg)
	#else
		#define DIAG_LOG_INFO(id, msg)		 DIAG_LOG_F2S_PRINT((id), DIAG_CMN_TRACE_INFO, DIAG_CMN_TRACE_DETAIL_DEFAULT, msg)
	#endif	
#endif


/** 
 * @brief Output trace message of detailing function entry.
 *
 * @param[in] id 		Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 *
 * Output a function entry log message \a msg in segment \a id.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_FN_ENTRY(id);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */

/**
 * @cond PRIVATE_API
 */
#ifdef DIAG_BINARY_MODE
#define __DIAG_LOG_FN_ENTRY(id, msg)   DIAG_LOG_F2B_WRITE((id), DIAG_CMN_TRACE_FN_ENTRY, msg)
#else
#define __DIAG_LOG_FN_ENTRY(id, msg)   DIAG_LOG_F2S_PRINT((id), DIAG_CMN_TRACE_FN_ENTRY, DIAG_CMN_TRACE_DETAIL_DEFAULT, msg)
#endif
/**
 * @endcond
 */


#if (defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) || defined(DIAG_DISABLE_FN_ENTRY_EXIT_TRACES)
	# define DIAG_LOG_FN_ENTRY(id)		((void) (0))
# elif (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG))
	#ifdef DIAG_BINARY_MODE
		#define DIAG_LOG_FN_ENTRY(id)   do {__DIAG_LOG_FN_ENTRY(id, (""));  } while(0)
	#elif (defined(DIAG_USE_PRINTF) || defined(__DIAG_USE_PRINTF))
		#define DIAG_LOG_FN_ENTRY(id)		do {  __DIAG_LOG_FN_ENTRY(id, ("--> %s",(char*)(__DIAG_FUNCTION)));  } while(0)
	#else
		#define DIAG_LOG_FN_ENTRY(id)		do {			\
			(void) clock_gettime(CLOCK_REALTIME, &tDiagTickTime[0]);		\
			__DIAG_LOG_FN_ENTRY(id, ("%s",(char*)(__DIAG_FUNCTION)));	\
		} while(0)
	#endif
#else
    #ifdef DIAG_BINARY_MODE
		#define DIAG_LOG_FN_ENTRY(id)   do {__DIAG_LOG_FN_ENTRY(id, (""));  } while(0)
	#else	
		#define DIAG_LOG_FN_ENTRY(id)		__DIAG_LOG_FN_ENTRY(id, ("%s", (char*)__DIAG_FUNCTION) )
	#endif
#endif

/** 
 * @brief Output trace message of detailing api entry.
 *
 * @param[in] id 		Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 *
 * Output a api entry log message \a msg in segment \a id.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_API_ENTRY(id);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The api name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */

/**
 * @cond PRIVATE_API
 */
#ifdef DIAG_BINARY_MODE
#define __DIAG_LOG_API_ENTRY(id, msg)   DIAG_LOG_F2B_WRITE((id), DIAG_CMN_TRACE_API_ENTRY, msg)
#else
#define __DIAG_LOG_API_ENTRY(id, msg)   DIAG_LOG_F2S_PRINT((id), DIAG_CMN_TRACE_API_ENTRY, DIAG_CMN_TRACE_DETAIL_DEFAULT, msg)
#endif
/**
 * @endcond
 */


#if (defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) || defined(DIAG_DISABLE_API_ENTRY_EXIT_TRACES)
	# define DIAG_LOG_API_ENTRY(id)		((void) (0))
# elif (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG))
	#ifdef DIAG_BINARY_MODE
		#define DIAG_LOG_API_ENTRY(id)   do {__DIAG_LOG_API_ENTRY(id, (""));  } while(0)
	#elif (defined(DIAG_USE_PRINTF) || defined(__DIAG_USE_PRINTF))
		#define DIAG_LOG_API_ENTRY(id)		do {  __DIAG_LOG_API_ENTRY(id, ("--> %s",(char*)(__DIAG_FUNCTION)));  } while(0)
	#else
		#define DIAG_LOG_API_ENTRY(id)		do {			\
			(void) clock_gettime(CLOCK_REALTIME, &tDiagTickTime[0]);		\
			__DIAG_LOG_API_ENTRY(id, ("%s",(char*)(__DIAG_FUNCTION)));	\
		} while(0)
	#endif
#else
    #ifdef DIAG_BINARY_MODE
		#define DIAG_LOG_API_ENTRY(id)   do {__DIAG_LOG_API_ENTRY(id, (""));  } while(0)
	#else	
		#define DIAG_LOG_API_ENTRY(id)		__DIAG_LOG_API_ENTRY(id, ("%s", (char*)__DIAG_FUNCTION) )
	#endif
#endif

/** 
 * @brief Output trace message of detailing callback entry.
 *
 * @param[in] id 		Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 *
 * Output a callback entry log message \a msg in segment \a id.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_CB_ENTRY(id);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The callback name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */

/**
 * @cond PRIVATE_API
 */
#ifdef DIAG_BINARY_MODE
#define __DIAG_LOG_CB_ENTRY(id, msg)   DIAG_LOG_F2B_WRITE((id), DIAG_CMN_TRACE_CB_ENTRY, msg)
#else
#define __DIAG_LOG_CB_ENTRY(id, msg)   DIAG_LOG_F2S_PRINT((id), DIAG_CMN_TRACE_CB_ENTRY, DIAG_CMN_TRACE_DETAIL_DEFAULT, msg)
#endif
/**
 * @endcond
 */


#if (defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) || defined(DIAG_DISABLE_CB_ENTRY_EXIT_TRACES)
	# define DIAG_LOG_CB_ENTRY(id)		((void) (0))
# elif (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG))
	#ifdef DIAG_BINARY_MODE
		#define DIAG_LOG_CB_ENTRY(id)   do {__DIAG_LOG_CB_ENTRY(id, (""));  } while(0)
	#elif (defined(DIAG_USE_PRINTF) || defined(__DIAG_USE_PRINTF))
		#define DIAG_LOG_CB_ENTRY(id)		do {  __DIAG_LOG_CB_ENTRY(id, ("--> %s",(char*)(__DIAG_FUNCTION)));  } while(0)
	#else
		#define DIAG_LOG_CB_ENTRY(id)		do {			\
			(void) clock_gettime(CLOCK_REALTIME, &tDiagTickTime[0]);		\
			__DIAG_LOG_CB_ENTRY(id, ("%s",(char*)(__DIAG_FUNCTION)));	\
		} while(0)
	#endif
#else
    #ifdef DIAG_BINARY_MODE
		#define DIAG_LOG_CB_ENTRY(id)   do {__DIAG_LOG_CB_ENTRY(id, (""));  } while(0)
	#else	
		#define DIAG_LOG_CB_ENTRY(id)		__DIAG_LOG_CB_ENTRY(id, ("%s", (char*)__DIAG_FUNCTION) )
	#endif
#endif


/** @brief Output trace message of detailing function exit.
 *
 * @param[in] id 			Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] status 	SYSTEM_STATUS value.
 *
 * Output a function exit log message \a msg using segment \a id.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_FN_EXIT(id, status);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */

/**
 * @cond PRIVATE_API
 */
#ifdef DIAG_BINARY_MODE
#define __DIAG_LOG_FN_EXIT(id, msg)		DIAG_LOG_F2B_WRITE((id), DIAG_CMN_TRACE_FN_EXIT, msg)
#else
#define __DIAG_LOG_FN_EXIT(id, status)	DIAG_LOG_F2S_PRINT((id), DIAG_CMN_TRACE_FN_EXIT, DIAG_CMN_TRACE_DETAIL_DEFAULT, status)
#endif
/**
 * @endcond
 */


#if (defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) || defined(DIAG_DISABLE_FN_ENTRY_EXIT_TRACES)
	# define DIAG_LOG_FN_EXIT(id, status)		((void) (0))
#elif (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG))
	#ifdef DIAG_BINARY_MODE
		#define DIAG_LOG_FN_EXIT(id, status)		do { __DIAG_LOG_FN_EXIT(id, ("%d", status));  } while(0)
	#elif (defined(DIAG_USE_PRINTF) || defined(__DIAG_USE_PRINTF))
		#define DIAG_LOG_FN_EXIT(id, status) do {  __DIAG_LOG_FN_ENTRY(id, ("<-- %s",(char*)(__DIAG_FUNCTION)));  } while(0)
	#else
		#define DIAG_LOG_FN_EXIT(id, status)	do {			\
			uint32_t d_sec;							\
			uint32_t d_nsec;							\
			(void) clock_gettime(CLOCK_REALTIME, &tDiagTickTime[1]);			\
			if(tDiagTickTime[1].tv_nsec < tDiagTickTime[0].tv_nsec)		\
			{									\
				tDiagTickTime[1].tv_nsec += (1000*1000*1000);			\
				tDiagTickTime[1].tv_sec--;					\
			}									\
			d_sec = ((uint32_t)tDiagTickTime[1].tv_sec - (uint32_t)tDiagTickTime[0].tv_sec); \
			d_nsec = ((uint32_t)tDiagTickTime[1].tv_nsec - (uint32_t)tDiagTickTime[0].tv_nsec); \
			__DIAG_LOG_FN_EXIT(id, ("%s : return_status = 0x%08x (duration = %d\"%03d.%03d)", \
						(char *) __DIAG_FUNCTION,			\
						(unsigned int) status,			\
						d_sec,					\
						d_nsec / (1000UL*1000UL),			\
						(d_nsec % (1000UL*1000UL)) / 1000UL));		\
		} while(0)
	#endif
#else
	#ifdef DIAG_BINARY_MODE	
		#define DIAG_LOG_FN_EXIT(id, status)		do { __DIAG_LOG_FN_EXIT(id, ("%d", status));  } while(0)
	#else	
		#define DIAG_LOG_FN_EXIT(id, status)		 __DIAG_LOG_FN_EXIT(id, ("%s: return_status = 0x%08x", (char *)__DIAG_FUNCTION, (unsigned int) status))
	#endif
#endif

/** @brief Output trace message of detailing api exit.
 *
 * @param[in] id 			Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] status 	SYSTEM_STATUS value.
 *
 * Output a function exit log message \a msg using segment \a id.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_API_EXIT(id, status);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The api name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */

/**
 * @cond PRIVATE_API
 */
#ifdef DIAG_BINARY_MODE
#define __DIAG_LOG_API_EXIT(id, msg)		DIAG_LOG_F2B_WRITE((id), DIAG_CMN_TRACE_API_EXIT, msg)
#else
#define __DIAG_LOG_API_EXIT(id, status)	DIAG_LOG_F2S_PRINT((id), DIAG_CMN_TRACE_API_EXIT, DIAG_CMN_TRACE_DETAIL_DEFAULT, status)
#endif
/**
 * @endcond
 */


#if (defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) || defined(DIAG_DISABLE_API_ENTRY_EXIT_TRACES)
	# define DIAG_LOG_API_EXIT(id, status)		((void) (0))
#elif (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG))
	#ifdef DIAG_BINARY_MODE
		#define DIAG_LOG_API_EXIT(id, status)		do { __DIAG_LOG_API_EXIT(id, (" ", status));  } while(0)
	#elif (defined(DIAG_USE_PRINTF) || defined(__DIAG_USE_PRINTF))
		#define DIAG_LOG_API_EXIT(id, status) do {  __DDIAG_LOG_API_EXIT(id, ("<-- %s",(char*)(__DIAG_FUNCTION)));  } while(0)
	#else
		#define DIAG_LOG_API_EXIT(id, status)	do {			\
			uint32_t d_sec;							\
			uint32_t d_nsec;							\
			(void) clock_gettime(CLOCK_REALTIME, &tDiagTickTime[1]);			\
			if(tDiagTickTime[1].tv_nsec < tDiagTickTime[0].tv_nsec)		\
			{									\
				tDiagTickTime[1].tv_nsec += (1000*1000*1000);			\
				tDiagTickTime[1].tv_sec--;					\
			}									\
			d_sec = ((uint32_t)tDiagTickTime[1].tv_sec - (uint32_t)tDiagTickTime[0].tv_sec); \
			d_nsec = ((uint32_t)tDiagTickTime[1].tv_nsec - (uint32_t)tDiagTickTime[0].tv_nsec); \
			__DIAG_LOG_API_EXIT(id, ("%s : return_status = 0x%08x (duration = %d\"%03d.%03d)", \
						(char *) __DIAG_FUNCTION,			\
						(unsigned int) status,			\
						d_sec,					\
						d_nsec / (1000UL*1000UL),			\
						(d_nsec % (1000UL*1000UL)) / 1000UL));		\
		} while(0)
	#endif
#else
	#ifdef DIAG_BINARY_MODE	
		#define DIAG_LOG_API_EXIT(id, status)		do { __DIAG_LOG_API_EXIT(id, ("%d", status));  } while(0)
	#else	
		#define DIAG_LOG_API_EXIT(id, status)		 __DIAG_LOG_API_EXIT(id, ("%s: return_status = 0x%08x", (char *)__DIAG_FUNCTION, (unsigned int) status))
	#endif
#endif

/** @brief Output trace message of detailing callback exit.
 *
 * @param[in] id 			Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] status 	SYSTEM_STATUS value.
 *
 * Output a callback exit log message \a msg using segment \a id.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_CB_EXIT(id, status);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The callback name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */

/**
 * @cond PRIVATE_API
 */
#ifdef DIAG_BINARY_MODE
#define __DIAG_LOG_CB_EXIT(id, msg)		DIAG_LOG_F2B_WRITE((id), DIAG_CMN_TRACE_CB_EXIT, msg)
#else
#define __DIAG_LOG_CB_EXIT(id, status)	DIAG_LOG_F2S_PRINT((id), DIAG_CMN_TRACE_CB_EXIT, DIAG_CMN_TRACE_DETAIL_DEFAULT, status)
#endif
/**
 * @endcond
 */


#if (defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) || defined(DIAG_DISABLE_CB_ENTRY_EXIT_TRACES)
	# define DIAG_LOG_CB_EXIT(id, status)		((void) (0))
#elif (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG))
	#ifdef DIAG_BINARY_MODE
		#define DIAG_LOG_CB_EXIT(id, status)		do { __DIAG_LOG_CB_EXIT(id, ("%d", status));  } while(0)
	#elif (defined(DIAG_USE_PRINTF) || defined(__DIAG_USE_PRINTF))
		#define DIAG_LOG_CB_EXIT(id, status) do {  __DIAG_LOG_CB_EXIT(id, ("<-- %s",(char*)(__DIAG_FUNCTION)));  } while(0)
	#else
		#define DIAG_LOG_CB_EXIT(id, status)	do {			\
			uint32_t d_sec;							\
			uint32_t d_nsec;							\
			(void) clock_gettime(CLOCK_REALTIME, &tDiagTickTime[1]);			\
			if(tDiagTickTime[1].tv_nsec < tDiagTickTime[0].tv_nsec)		\
			{									\
				tDiagTickTime[1].tv_nsec += (1000*1000*1000);			\
				tDiagTickTime[1].tv_sec--;					\
			}									\
			d_sec = ((uint32_t)tDiagTickTime[1].tv_sec - (uint32_t)tDiagTickTime[0].tv_sec); \
			d_nsec = ((uint32_t)tDiagTickTime[1].tv_nsec - (uint32_t)tDiagTickTime[0].tv_nsec); \
			__DIAG_LOG_CB_EXIT(id, ("%s : return_status = 0x%08x (duration = %d\"%03d.%03d)", \
						(char *) __DIAG_FUNCTION,			\
						(unsigned int) status,			\
						d_sec,					\
						d_nsec / (1000UL*1000UL),			\
						(d_nsec % (1000UL*1000UL)) / 1000UL));		\
		} while(0)
	#endif
#else
	#ifdef DIAG_BINARY_MODE	
		#define DIAG_LOG_CB_EXIT(id, status)		do { __DIAG_LOG_CB_EXIT(id, (" ", status));  } while(0)
	#else	
		#define DIAG_LOG_CB_EXIT(id, status)		 __DIAG_LOG_CB_EXIT(id, ("%s: return_status = 0x%08x", (char *)__DIAG_FUNCTION, (unsigned int) status))
	#endif
#endif
/**
 * @brief Output trace message of detailing events.
 *
 * @param[in] id 		Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] event printf() formatted message.
 *
 * Output a log message \a event associated with \a event using segment id.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_EVENT(id, ("%i", intvar));
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#if (defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) || defined(DIAG_DISABLE_EVENT_TRACES)
	#define DIAG_LOG_EVENT(id, event)		((void) (0))
#else
	#ifdef DIAG_BINARY_MODE
		#define DIAG_LOG_EVENT(id, event)	DIAG_LOG_F2B_WRITE((id), DIAG_CMN_TRACE_EVENT, event)
	#else
		#define DIAG_LOG_EVENT(id, event)	DIAG_LOG_F2S_PRINT((id), DIAG_CMN_TRACE_EVENT, DIAG_CMN_TRACE_DETAIL_DEFAULT, event)
	#endif	
#endif


/**
 * Print a PARAMS message.
 *
 * Output trace message detailing function arguments.
 *
 * @param[in] id 		Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] msg 	printf() formatted message.
 *
 * Output a log message \a msg detailing parameters passed into methods. Mark the trace message using segment \a id.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_PARAMS(id, ("%i", intvar));
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */

#if (defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) || defined(DIAG_DISABLE_PARAMS_TRACES)
	#define DIAG_LOG_PARAMS(id, msg)		((void) (0))
#else
	#ifdef DIAG_BINARY_MODE
		#define DIAG_LOG_PARAMS(id, msg)		DIAG_LOG_F2B_WRITE((id), DIAG_CMN_TRACE_PARAMS, msg)
	#else	
		#define DIAG_LOG_PARAMS(id, msg)	DIAG_LOG_F2S_PRINT((id), DIAG_CMN_TRACE_PARAMS, DIAG_CMN_TRACE_DETAIL_DEFAULT, msg)
	#endif	
#endif

/**
 * Print a RETURN message.
 *
 * Output trace message detailing function return values.
 *
 * @param[in] id 		Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] msg 	printf() formatted message.
 *
 * Output a log message \a msg detailing the values returned from a method. 
 * Mark it in the trace as being in segment \a id.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_RETURN(id, ("%i", intvar));
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */

#if (defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) || defined(DIAG_DISABLE_RETURN_TRACES)
	#define DIAG_LOG_RETURN(id, msg)		((void) (0))
#else
	#ifdef DIAG_BINARY_MODE
		#define DIAG_LOG_RETURN(id, msg)	DIAG_LOG_F2B_WRITE((id), DIAG_CMN_TRACE_RETURN, msg)
	#else
		#define DIAG_LOG_RETURN(id, msg)	DIAG_LOG_F2S_PRINT((id), DIAG_CMN_TRACE_RETURN, DIAG_CMN_TRACE_DETAIL_DEFAULT, msg)
	#endif
#endif

/**
 * @brief Convert and output binary data into hexadecimal dump message.
 *
 * @param[in] id 		Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] level	Level of the traces.
 * @param[in] buf		Pointer to a binary content.
 * @param[in] size	Length of the binary content to dump.
 *
 * Output a hexadecimal dump message.
 * 
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_HEXDUMP(id, DIAG_CMN_TRACE_INFO, aBinaryArray, sizeof(aBinaryArray));
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#if (defined(DIAG_BINARY_MODE) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG)) || defined(DIAG_DISABLE_HEXDUMP_TRACES)
#define DIAG_LOG_HEXDUMP(id, level, buf, size)	((void) (0))
#else
#define DIAG_LOG_HEXDUMP(id, level, buf, size)	 DIAG_LOG_B2H_PRINT((id), (level), DIAG_CMN_TRACE_DETAIL_DEFAULT, (size), (buf))
#endif

/**
 * @brief Assert that <b>expression</b> is TRUE (non-zero).
 *
 * @param[in] id 		Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] expression Expression to evaluate (i.e. : a == b, a != b...).
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_ASSERT(ptr == NULL);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */

# if defined(NDS_GCOV_ENABLED)
	#define DIAG_LOG_ASSERT(id, expression)     ((void) (0))
# else
	#ifdef DIAG_BINARY_MODE
		#define DIAG_LOG_ASSERT(id, expression)			do {    \
			if(!(expression))							\
			{									\
				DIAG_LOG_F2B_WRITE((id), DIAG_CMN_TRACE_ASSERT, (" ")); \
				__DIAG_LOG_Abort();						\
			}									\
		} while(0)
	
	#else 
		#define DIAG_LOG_ASSERT(id, expression)			do {    \
			if(!(expression))							\
			{									\
				DIAG_LOG_F2S_PRINT((id), DIAG_CMN_TRACE_ASSERT, DIAG_CMN_TRACE_DETAIL_DEFAULT, ("/!\\ Assertion failed : ( " #expression " ) at " __FILE__ " @ %d", __LINE__ )); \
				__DIAG_LOG_Abort();						\
			}									\
		} while(0)
	#endif
#endif

/**
 * @brief Assert that <b>value</b> is TRUE (non-zero).
 *
 * @param[in] id 		Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] value Integer or boolean value to evaluate.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_ASSERT_TRUE(is_true);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#define DIAG_LOG_ASSERT_TRUE(id, value)				DIAG_LOG_ASSERT((id), (value) != 0)			

/**
 * @brief Assert that <b>value</b> is FALSE (zero).
 *
 * @param[in] id 		Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] value Integer or boolean value to evaluate.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_ASSERT_FALSE(is_false);
 * @endcode
 */
#define DIAG_LOG_ASSERT_FALSE(id, value)			DIAG_LOG_ASSERT((id), (value) == 0)

/**
 * @brief Assert that <b>actual</b> == <b>expected</b>.
 *
 * @param[in] id 			 Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] actual   Actual integer value to evaluate.
 * @param[in] expected Reference integer value to compare with <b>actual</b> value.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_ASSERT_EQUAL(ret, -1);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#define DIAG_LOG_ASSERT_EQUAL(id, actual, expected)		DIAG_LOG_ASSERT((id), (actual) == (expected))

/**
 * @brief Assert that <b>actual</b> != <b>expected</b>.
 *
 * @param[in] id 			 Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] actual   Actual integer value to evaluate.
 * @param[in] expected Reference integer value to compare with <b>actual</b> value.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_ASSERT_NOT_EQUAL(ret, 0);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#define DIAG_LOG_ASSERT_NOT_EQUAL(id, actual, expected)		DIAG_LOG_ASSERT((id), (actual) != (expected))

/**
 * @brief Assert that pointers <b>actual</b> == <b>expected</b>.
 *
 * @param[in] id 			 Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] actual   Actual pointer value to evaluate.
 * @param[in] expected Reference pointer value to compare with <b>actual</b> pointer.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_ASSERT_PTR_EQUAL(ptr, NULL);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#define DIAG_LOG_ASSERT_PTR_EQUAL(id, actual, expected)		DIAG_LOG_ASSERT((id), (void *) (actual) == (void *) (expected))

/**
 * @brief Assert that pointers <b>actual</b> != <b>expected</b>.
 *
 * @param[in] id 			 Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] actual   Actual pointer value to evaluate.
 * @param[in] expected Reference pointer value to compare with <b>actual</b> pointer.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_ASSERT_PTR_NOT_EQUAL(ptr, NULL);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#define DIAG_LOG_ASSERT_PTR_NOT_EQUAL(id, actual, expected)	 DIAG_LOG_ASSERT((id), (void *) (actual) != (void *) (expected))

/**
 * @brief Assert that pointer <b>value</b> == NULL.
 *
 * @param[in] id 			Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] value   Pointer to compare with NULL-pointer.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_ASSERT_PTR_NULL(ptr);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#define DIAG_LOG_ASSERT_PTR_NULL(id, value)			 DIAG_LOG_ASSERT_PTR_EQUAL((id), (void *) (value), NULL)

/**
 * @brief Assert that pointer <b>value</b> != NULL.
 *
 * @param[in] id 			Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] value   Pointer to compare with NULL-pointer.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_ASSERT_PTR_NOT_NULL(ptr);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#define DIAG_LOG_ASSERT_PTR_NOT_NULL(id, value)			 DIAG_LOG_ASSERT_PTR_NOT_EQUAL((id), (void *) (value), NULL)

/**
 * @brief Assert that strings <b>actual</b> and <b>expected</b> are equivalent.
 *
 * @param[in] id 			 Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] actual   Actual NULL-terminated string value to evaluate.
 * @param[in] expected Reference NULL-terminated string to compare with <b>actual</b> string.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_ASSERT_STRING_EQUAL(msg, "Hello, World !");
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#define DIAG_LOG_ASSERT_STRING_EQUAL(id, actual, expected)	 DIAG_LOG_ASSERT((id), strcmp((const char *) (actual), (const char *) (expected)) == 0)

/**
 * @brief Assert that strings <b>actual</b> and <b>expected</b> differ.
 *
 * @param[in] id 			 Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.  
 * @param[in] actual   Actual NULL-terminated string value to evaluate.
 * @param[in] expected Reference NULL-terminated string to compare with <b>actual</b> string.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_ASSERT_STRING_NOT_EQUAL(msg, "Hello, World !");
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#define DIAG_LOG_ASSERT_STRING_NOT_EQUAL(id, actual, expected)	DIAG_LOG_ASSERT((id), strcmp((const char *) (actual), (const char *) (expected)) != 0)

/**
 * @brief Assert that 1st <b>count</b> chars of <b>actual</b> and <b>expected</b> are the same.
 *
 * @param[in] id 			 Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] actual   Actual NULL-terminated string value to evaluate.
 * @param[in] expected Reference NULL-terminated string to compare with <b>actual</b> string.
 * @param[in] count    Number of characters to compare from the beginning of <b>actual</b> string.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_ASSERT_NSTRING_EQUAL(msg, "Hello, World !", 11);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#define DIAG_LOG_ASSERT_NSTRING_EQUAL(id, actual, expected, count)	 DIAG_LOG_ASSERT((id), strncmp((const char *) (actual), (const char *) (expected), (size_t) (count)) == 0)

/**
 * @brief Assert that 1st <b>count</b> chars of <b>actual</b> and <b>expected</b> differ.
 *
 * @param[in] id 			 Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] actual   Actual NULL-terminated string value to evaluate.
 * @param[in] expected Reference NULL-terminated string to compare with <b>actual</b> string.
 * @param[in] count    Number of characters to compare from the beginning of <b>actual</b> string.
 *
 * This macro is to be used in the form:
 * @code
 * DIAG_LOG_ASSERT_NSTRING_NOT_EQUAL(msg, "Hello, World !", 11);
 * @endcode
 * @pre
 *
 * - The <b>id</b> must have been initialized with DIAG_LOG_RegisterTraceSegment().
 * - The function name has been declared with DIAG_DECLARE_FUNCTION().
 * 
 * @note This macro must not be used in recursive calls
 */
#define DIAG_LOG_ASSERT_NSTRING_NOT_EQUAL(id, actual, expected, count)	 DIAG_LOG_ASSERT((id), strncmp((const char *) (actual), (const char *) (expected), (size_t) (count)) != 0)

/******************************************************************************/
/*** P U B L I C  A P I *******************************************************/
/******************************************************************************/

/**
 * @brief Initialize all ressources needed by the client library.
 *
 * @retval  #DIAG_LOG_STATUS_SUCCESS		Logger successfully configured.
 * @retval  #DIAG_LOG_STATUS_INTERN_FAILURE       Logger internal failure (objects creation - i.e: pool, threads...).
 * @retval  #DIAG_LOG_STATUS_ADONE_FAILURE	Logger already configured.
 * @retval  #DIAG_LOG_STATUS_CNX_FAILURE		Logger can not configure IPC and/or SSM components.
 *
 */
    extern SYSTEM_STATUS	__DIAG_LOG_Init(void);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_LOG_Init		__DIAG_LOG_Init
#else
# define DIAG_LOG_Init()	/*lint --e(506) */ ((SYSTEM_STATUS) DIAG_LOG_STATUS_SUCCESS)
#endif

/******************************************************************************/

/**
 * @brief Destroy all ressources needed by the client library.
 *
 * @retval  #DIAG_LOG_STATUS_SUCCESS		Logger successfully terminated.
 * @retval  #DIAG_LOG_STATUS_INTERN_FAILURE       Logger internal failure (objects destruction - i.e: pool, threads...).
 * @retval  #DIAG_LOG_STATUS_CNX_FAILURE		A termination message can not be sent to the DIAG server.
 * @retval  #DIAG_LOG_STATUS_MEM_FAILURE		Not enough memory to initialize library.
 *
 */

    extern SYSTEM_STATUS	__DIAG_LOG_Term(void);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_LOG_Term		__DIAG_LOG_Term
#else
# define DIAG_LOG_Term()	/*lint --e(506) */ ((SYSTEM_STATUS) DIAG_LOG_STATUS_SUCCESS)
#endif

/******************************************************************************/

/**  
 * @brief	Add a segment name into the database of registered clients and returns a trace segment identifier <b>SegmentId</b>.
 *
 * @param[in]	pSegmentName	Pointer to a string containing the segment name.
 * @param[in]	uiSegmentLength	Length of the string in bytes, not including the null terminator.
 * @param[in]	ptRPCTable   NULL (not yet implemented).
 * @param[out]	SegmentId	Segment identifier returned .
 *
 * @retval  #DIAG_LOG_STATUS_SUCCESS		A new trace segment have been registered. The client is able to output traces.
 * @retval  #DIAG_LOG_STATUS_CNX_FAILURE		A registration message can not be sent to the DIAG server.
 * @retval  #DIAG_LOG_STATUS_AEXIST_FAILURE	The segment name is already present into registered client database.
 * @retval  #DIAG_LOG_STATUS_PARAM_FAILURE        One or more parameter(s) is(are) invalid (e.g. NULL-pointer).
 *
 * @pre
 * Segment does not exist, and the Diagnostics Library has been initialised with DIAG_LOG_Init().
 * @post Segment is added to the list of available tracing regions.
 *
 * This method registers a name with the Diagnostics Library that is used to output trace. It returns 
 * a handle ( <b>SegmentId</b> )that will be used to configure and output the traces. 
 * All the traces output with a segment id will will be printed using the segment name associated with its identifier.
 */

    extern SYSTEM_STATUS	__DIAG_LOG_RegisterTraceSegment(const char * pSegmentName, uint32_t uiSegmentLength, DIAG_CMN_tRPCTable_t * ptRPCTable, DIAG_LOG_uiSegmentId_t * SegmentId);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_LOG_RegisterTraceSegment								__DIAG_LOG_RegisterTraceSegment
#else
# define DIAG_LOG_RegisterTraceSegment(pSegmentName, uiSegmentLength, ptRPCTable, SegmentId)	/*lint --e(506)  --e(582) -esym(529,pSegmentName) -esym(529,uiSegmentLength) -esym(529,ptRPCTable) -esym(529,SegmentId)  */ ((SYSTEM_STATUS) DIAG_LOG_STATUS_SUCCESS)
#endif

/******************************************************************************/

/**  
 * @brief	Remove an existing segment name from the database of registered client.
 *
 * @param[in] uiSegmentId	Identifier of the segment being examined obtained by DIAG_LOG_RegisterTraceSegment() call.
 *
 * @retval  #DIAG_LOG_STATUS_SUCCESS		The client is unregistered and is not able to output traces anymore.
 * @retval  #DIAG_LOG_STATUS_CNX_FAILURE		An unregistration message can not be sent to the DIAG server.
 * @retval  #DIAG_LOG_STATUS_QUERY_FAILURE	Client not found into database.
 *
 * @pre
 *		The Diagnostics Library has been initialised and the segment identifier shall exist.
 *
 * @post	Segment is removed from the list of registered clients.
 *
 * This method unregisters a segment identifier from the client database.
 * The segment becomes unknown for the DIAG component.
 */
    extern SYSTEM_STATUS	__DIAG_LOG_UnregisterTraceSegment(DIAG_LOG_uiSegmentId_t uiSegmentId);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_LOG_UnregisterTraceSegment		__DIAG_LOG_UnregisterTraceSegment
#else
# define DIAG_LOG_UnregisterTraceSegment(uiSegmentId)	/*lint --e(506)  --e(582) -esym(529,uiSegmentId) */ ((SYSTEM_STATUS) DIAG_LOG_STATUS_SUCCESS)
#endif

/******************************************************************************/

/**
 * @brief	Format trace string to print optional informations (thread identifier, source line number...) about a component.
 *		The expanded string is in the trace header fragment.
 * 
 * @param[in] uiSegmentId	Identifier of the segment being examined obtained by DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] pProcessName	Name of the current process (used to distinguish traces from a same component in several processes : i.e. "MW", "SCD", "SC"...).
 * @param[in] pModuleName	Module/class of a component (i.e : API, SYS, MGR...).
 * @param[in] pFormat		String format
 * 
 * @retval  #DIAG_LOG_STATUS_SUCCESS		The string pattern is valid and will be used to format traces.
 * @retval  #DIAG_LOG_STATUS_PARAM_FAILURE        One or more parameter(s) is(are) invalid (e.g. NULL-pointer).
 * 
 * @par About the trace format
 *
 * The string format uses the following key to (optionally) display component information:
 *	- %m	: file name 			(string is truncated after 32 characters),
 *	- %f	: function name			(string is truncated after 32 characters),
 *	- %p	: process identifier	(hexadecimal format),
 *	- %P	: print process name	(string is truncated to 16 chars)   
 *	- %t	: thread identifier		(hexadecimal format),
 *	- %T	: thread name		    (string, available only when thread is created using SYSTEMUTIL),
 *	- %l	: source line number	(decimal number),
 *	- %%	: print '%' character.
 *
 * The following string format :
 *	- "%P %p" becomes "P:SCD P:0x12345678",
 *	- "%P,%p" becomes "P:SCD,P:0x12345678",
 *	- "%P %p %t %f@%m@%l" becomes "P:SCD p:0x12345678 t:0xDEADBEEF F:foobar.c@M:COMP_API_MyFunc@L:124".
 * 
 * @code
 * DIAG_LOG_uiSegmentId_t mySegmentId;
 * [...]
 * DIAG_LOG_RegisterTraceSegment("COMP", 4, , NULL, &mySegmentId);
 * DIAG_LOG_FormatTraceSegment(mySegmentId, "SCD", "API", "%p %t %m %f@%l"); // Full debug
 * DIAG_LOG_FormatTraceSegment(mySegmentId, "SCD", "API", ""); // No extra information, only segment name & timestamp will be displayed
 * [...]
 * @endcode
 *
 * @par Overriding trace format for all segments
 *
 * It is possible to override trace format for all components and thus have a more coherent trace output.
 * To override it, put this section in the configuration file <b>diag.cfg</b> :
 *
 * @code
 * [OVERRIDDEN_VALUES]
 * TRACE_FORMAT_FOR_ALL=" %p %t %P %T %m %f %l "
 * @endcode
 *
 * @return DIAG_LOG_STATUS_SUCCESS	Optional header trace format successfully set.
 */
    extern SYSTEM_STATUS	__DIAG_LOG_FormatTraceSegment(DIAG_LOG_uiSegmentId_t uiSegmentId, const char * pProcessName, const char * pModuleName, const char * pFormat);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_LOG_FormatTraceSegment							__DIAG_LOG_FormatTraceSegment
#else
# define DIAG_LOG_FormatTraceSegment(uiSegmentId, pProcessName, pModuleName, pFormat)	/*lint --e(506)  --e(582) -esym(529,uiSegmentId) -esym(529,pProcessName) -esym(529,pModuleName) -esym(529,pFormat) */ ((SYSTEM_STATUS) DIAG_LOG_STATUS_SUCCESS)
#endif

/******************************************************************************/

/**
 * @brief Retrieve current bit pattern for enabled traces.
 * 
 * The value in \a puiTraceBitPattern will be made up from DIAG_CMN_TRACE_X bit-values.
 *
 * @param[in] uiSegmentId		Identifier of the segment being examined obtained by DIAG_LOG_RegisterTraceSegment() call.
 * @param[out] puiTraceBitPattern	The current enabled trace levels.
 *			
 * @retval  #DIAG_LOG_STATUS_SUCCESS		Trace settings successfully retrieve.
 * @retval  #DIAG_LOG_STATUS_PARAM_FAILURE        One or more parameter(s) is(are) invalid (e.g. NULL-pointer).
 * @retval  #DIAG_LOG_STATUS_QUERY_FAILURE	Client not found into database (e.g. invalid identifier).
 */
    extern SYSTEM_STATUS	__DIAG_LOG_GetTraceSettings(DIAG_LOG_uiSegmentId_t uiSegmentId, uint32_t * puiTraceBitPattern);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_LOG_GetTraceSettings					__DIAG_LOG_GetTraceSettings
#else
# define DIAG_LOG_GetTraceSettings(uiSegmentId, puiTraceBitPattern)	/*lint --e(506)  --e(582) -esym(529,uiSegmentId) -esym(529,puiTraceBitPattern) */ ((SYSTEM_STATUS) DIAG_LOG_STATUS_SUCCESS)
#endif

/******************************************************************************/

/**
 * @brief Set bit pattern for enabled traces.
 *
 * The value in \a puiTraceBitPattern will be made up from DIAG_CMN_TRACE_X bit-values. 
 * 
 * @param[in] uiSegmentId		Identifier of the segment being examined obtained by DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] uiTraceBitPattern		Traces to enable.
 *
 * @par Overriding trace level in configuration file
 *
 * It is possible to override trace level per segment name.
 * To override it, put this section in the configuration file <b>diag.cfg</b> :
 *
 * @code
 * [OVERRIDDEN_VALUES]
 * TRACE_LEVEL_MEMMAN = "FEW"
 * TRACE_LEVEL_FDM = "FEWIW!<>M"
 * @endcode
 *
 * The different levels available are:
 * - F Fatal
 * - E Error
 * - W warn
 * - P Parameter
 * - R Return
 * - I Information
 * - ! Event
 * - > Function entry
 * - < Function exit
 * - M Milestone
 * - ] API entry
 * - [ API exit
 * - ] CB entry
 * - [ CB exit
 *			
 * @retval  #DIAG_LOG_STATUS_SUCCESS		Trace settings successfully modified.
 * @retval  #DIAG_LOG_STATUS_QUERY_FAILURE	Client not found into database (e.g. invalid identifier).
 *
 */
    extern SYSTEM_STATUS	__DIAG_LOG_SetTraceSettings(DIAG_LOG_uiSegmentId_t uiSegmentId, uint32_t uiTraceBitPattern);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_LOG_SetTraceSettings				__DIAG_LOG_SetTraceSettings
#else
# define DIAG_LOG_SetTraceSettings(uiSegmentId, uiTraceBitPattern)	/*lint --e(506)  --e(582) -esym(529,uiSegmentId) -esym(529,uiTraceBitPattern) */ ((SYSTEM_STATUS) DIAG_LOG_STATUS_SUCCESS)
#endif

/******************************************************************************/

/**
 * @brief Enable traces, traces are output into standard output or routed via the Controller.
 * 
 * @param[in] uiSegmentId	Identifier of the segment being examined obtained by DIAG_LOG_RegisterTraceSegment() call.
 *		
 * @retval  #DIAG_LOG_STATUS_SUCCESS		Traces are correctly output.
 * @retval  #DIAG_LOG_STATUS_QUERY_FAILURE	Client not found into database (e.g. invalid identifier).
 */
    extern SYSTEM_STATUS	__DIAG_LOG_EnableTraces(DIAG_LOG_uiSegmentId_t uiSegmentId);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_LOG_EnableTraces			__DIAG_LOG_EnableTraces
#else
# define DIAG_LOG_EnableTraces(uiSegmentId)	/*lint --e(506)  --e(582) -esym(529,uiSegmentId) */ ((SYSTEM_STATUS) DIAG_LOG_STATUS_SUCCESS)
#endif

/******************************************************************************/

/**   
 * @brief Disable all traces, no more traces are output.
 * 
 * @param[in] uiSegmentId	Identifier of the segment being examined obtained by DIAG_LOG_RegisterTraceSegment() call.
 *			
 * @retval  #DIAG_LOG_STATUS_SUCCESS		No more traces are output.
 * @retval  #DIAG_LOG_STATUS_QUERY_FAILURE	Client not found into database (e.g. invalid identifier).
 */
    extern SYSTEM_STATUS	__DIAG_LOG_DisableTraces(DIAG_LOG_uiSegmentId_t uiSegmentId);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_LOG_DisableTraces			__DIAG_LOG_DisableTraces
#else
# define DIAG_LOG_DisableTraces(uiSegmentId)	/*lint --e(506)  --e(582) -esym(529,uiSegmentId) */ ((SYSTEM_STATUS) DIAG_LOG_STATUS_SUCCESS)
#endif

/**
 * @} 
 */

/**
 * @cond PRIVATE_API
 */

/******************************************************************************/

/**
 * @brief Store user trace buffer into internal circular buffer.
 * 
 * @param[in]	puiTraceBuffer	String format as printf() function.
 * 
 * @return	When succeed this function returns the index of the stored buffer into the circular buffer, otherwise -1.
 */
/*lint -esym(960,16.1) var arg list matches printf - OK S. Taylor 11-Nov-09*/   
    extern uint32_t __DIAG_LOG_GetExpandedTraceBufferIdx(const char * puiTraceBuffer, ...);
/*lint +esym(960,16.1) */  

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_LOG_GetExpandedTraceBufferIdx(lArgs)	__DIAG_LOG_GetExpandedTraceBufferIdx lArgs
#else
# define DIAG_LOG_GetExpandedTraceBufferIdx(lArgs)	((uint32_t) 0)
#endif

/******************************************************************************/

/**
 * @brief Check that the segment identifier is valid.
 *
 * @param[in]	uiSegmentId	Segment identifier.
 * @param[in]	eLevel		Trace level.
 *
 * @return	When succeed this function returns true, otherwise false.
 */
    extern bool __DIAG_LOG_ValidTrace(DIAG_LOG_uiSegmentId_t uiSegmentId, DIAG_CMN_eTraceLevel_t eLevel);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_LOG_ValidTrace				__DIAG_LOG_ValidTrace
#else
# define DIAG_LOG_ValidTrace(uiSegmentId, eLevel)	((bool) true)
#endif

/******************************************************************************/

/**
 * @brief	Output trace buffer.
 * 
 * @param[in]	uiSegmentId		Segment identifier.
 * @param[in]	pFileName		Source file name.
 * @param[in]	pFunction		Current function.
 * @param[in]	uiLine			Current line in the source file.
 * @param[in]	eTraceLevel		Trace level.
 * @param[in]	uiBufferIndex	Buffer index returns by DIAG_LOG_GetExpandedTraceBufferIdx().
 */
    extern void __DIAG_LOG_FormatAndLogTraceBuffer(DIAG_LOG_uiSegmentId_t uiSegmentId, char * pFileName, char * pFunction, uint32_t uiLine, DIAG_CMN_eTraceLevel_t eTraceLevel, uint32_t uiBufferIndex);

#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
# define DIAG_LOG_FormatAndLogTraceBuffer	__DIAG_LOG_FormatAndLogTraceBuffer
#else
# define DIAG_LOG_FormatAndLogTraceBuffer(uiSegmentId, pFileName, pFunction, uiLine, eTraceLevel, uiBufferIndex)	((void) 0)
#endif


/** @endcond */

#ifdef __cplusplus
    }
#endif

#endif /* _DIAG_LOG_H_ */

