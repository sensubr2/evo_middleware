#ifndef __INC_CMCF_DIAG__
#define __INC_CMCF_DIAG__

#include <assert.h>
#include <string.h>
#include "type.h"
#include "stdbool.h"
#include "apitype.h"
#include "apixdbg.h"
#include "system_common.h"
#include "diag_common.h"

#ifdef ENABLE_MULTI_PROCESS_SUPPORT
/** \brief Process ID for debug messages */
extern uint32_t g_pid;
#endif

/** \addtogroup CMCF_EVOLUTION_DIAGNOSTICS
  * \{
  */

/**
  * \defgroup DIAG_LOG
  */

/** \addtogroup DIAG_LOG
  * \{
  */

#define DIAG_LOG_ID     (1)

/** \brief Indicates invalid segment id */
#define DIAG_LOG_INVALID_SEGMENTID   (0x00BEDEADUL)

#define DIAG_LOG_DEFAULT_TRACE_LEVEL   ((uint32_t)DIAG_CMN_TRACE_FATAL      | \
                                        (uint32_t)DIAG_CMN_TRACE_ERROR      | \
                                        (uint32_t)DIAG_CMN_TRACE_WARN       | \
                                        (uint32_t)DIAG_CMN_TRACE_INFO       | \
                                        (uint32_t)DIAG_CMN_TRACE_FN_ENTRY   | \
                                        (uint32_t)DIAG_CMN_TRACE_FN_EXIT    | \
                                        (uint32_t)DIAG_CMN_TRACE_API_ENTRY  | \
                                        (uint32_t)DIAG_CMN_TRACE_API_EXIT   | \
                                        (uint32_t)DIAG_CMN_TRACE_CB_ENTRY   | \
                                        (uint32_t)DIAG_CMN_TRACE_CB_EXIT    | \
                                        (uint32_t)DIAG_CMN_TRACE_EVENT      | \
                                        (uint32_t)DIAG_CMN_TRACE_PARAMS     | \
                                        (uint32_t)DIAG_CMN_TRACE_ASSERT     | \
                                        (uint32_t)DIAG_CMN_TRACE_MILESTONE  | \
                                        (uint32_t)DIAG_CMN_TRACE_RETURN)

/** \brief Status returned when an action is successfully performed */
#define DIAG_LOG_STATUS_SUCCESS 0x0U

/** \brief Failed to register */
#define DIAG_LOG_STATUS_FAILURE 0x1U

/**
 * \brief Following trace levels are used by CMCF.
 *
 */
#define DIAG_TRACE_FN_ENTRY          (CORE_SEVERITY_ENTRY) /* Entry level */
#define DIAG_TRACE_FN_EXIT           (CORE_SEVERITY_EXIT)  /* Exit level */
#define DIAG_TRACE_PARAMS            (CORE_SEVERITY_ENTRY) /* function parameters */
#define DIAG_TRACE_RETURN            (CORE_SEVERITY_EXIT) /* return status */
#define DIAG_TRACE_EVENT             (CORE_SEVERITY_MILESTONE) /* To report major events in normal flow */
#define DIAG_TRACE_INFO              (CORE_SEVERITY_LOW_REPORT) /* Should be used for any unexpected flow */
#define DIAG_TRACE_WARN              (CORE_SEVERITY_WARNING) /* Intended for errors from which the component can recover */
#define DIAG_TRACE_ERROR             (CORE_SEVERITY_CRITICAL) /* Critical errors from which there is no recovery code */
#define DIAG_TRACE_FATAL             (CORE_SEVERITY_FATAL) /* Anything from which the STB cannot recover */

/** \brief Macro to get file name */
#define DIAG_FILE_NAME __FILE__

/** \brief Macro to get line number */
#define DIAG_LINE_NUMBER __LINE__

/**
 * \brief DIAG_LOG_TRACE should be defined to log the trace prints.
 * It has following syntax:
 * DIAG_LOG_TRACE( id, file, function_name, line, flags, log message, ...)
 * id - Number: Component id.
 * file - String: File name.
 * function_name - String: Function name
 * line - Number: Line number.
 * Flags - Number: It has trace levels.
 * log message - String: Log message followed by the data.
 */
 #ifdef ENABLE_MULTI_PROCESS_SUPPORT
 #define DIAG_LOG_TRACE(__X__) (void)CMCF_DIAGDebug __X__
 #else
 #define DIAG_LOG_TRACE(__X__) (void)APIDebug __X__
 #endif

/** \brief Internal macro to increase readability. */
/* CQ 981408:[CMC-F] Need to remove PC lint warning from CMC-F*/
#ifdef ENABLE_MULTI_PROCESS_SUPPORT
#define DIAG_INFO(id)              (UBYTE)id, (ULONG)g_pid, DIAG_FILE_NAME, \
                                        DIAG_FUNCTION_NAME, DIAG_LINE_NUMBER
#else
#define DIAG_INFO(id)              (UBYTE)id, DIAG_FILE_NAME, \
                                        DIAG_FUNCTION_NAME, DIAG_LINE_NUMBER
#endif

#define DIAG_TRACE_INFO_FATAL(id)       DIAG_INFO(id), DIAG_TRACE_FATAL
#define DIAG_TRACE_INFO_ERROR(id)       DIAG_INFO(id), DIAG_TRACE_ERROR
#define DIAG_TRACE_INFO_WARN(id)        DIAG_INFO(id), DIAG_TRACE_WARN
#define DIAG_TRACE_INFO_INFO(id)        DIAG_INFO(id), DIAG_TRACE_INFO
#define DIAG_TRACE_INFO_EVENT(id)       DIAG_INFO(id), DIAG_TRACE_EVENT
#define DIAG_TRACE_INFO_RETURN(id)      DIAG_INFO(id), DIAG_TRACE_RETURN
#define DIAG_TRACE_INFO_PARAMS(id)      DIAG_INFO(id), DIAG_TRACE_PARAMS


/** @brief Status returned when an object query fails */
#define DIAG_LOG_STATUS_QUERY_FAILURE    SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_SEVERE, DIAG_CMN_E_NOT_FOUND)

#define DIAG_LOG_STATUS_ADONE_FAILURE    SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_WARNING, DIAG_CMN_E_ARDY_DONE)

/** @brief Status returned when an object is already present in the component */
#define DIAG_LOG_STATUS_AEXIST_FAILURE   SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_WARNING, DIAG_CMN_E_ARDY_EXIST)

/** @brief Status returned when an object version is invalid */
#define DIAG_LOG_STATUS_VERSION_FAILURE  SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_LOG_ID, SEVERITY_WARNING, DIAG_CMN_E_BAD_VERSION)

/** \brief Log for function entry with param values. */
/*lint -e553*/
#if DIAG_DEBUG_LEVEL >= 9
#define DIAG_LOG_PARAMS(id, message) \
    { \
        if(DIAG_LOG_ValidTrace(id, DIAG_CMN_TRACE_PARAMS)) \
        { \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_PARAMS(id), __ExpandLog message)); \
        } \
    }
#else
#define DIAG_LOG_PARAMS(id, message)
#endif

/** \brief Logs for function exit with return status. */
#if DIAG_DEBUG_LEVEL >= 8
#define DIAG_LOG_RETURN(id, message) \
    { \
        if(DIAG_LOG_ValidTrace(id, DIAG_CMN_TRACE_RETURN)) \
        { \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_RETURN(id), __ExpandLog message)); \
        } \
    }
#else
#define DIAG_LOG_RETURN(id, message)
#endif

/** \brief Log for function entry. */
#if DIAG_DEBUG_LEVEL >= 7
#define DIAG_LOG_FN_ENTRY(id) \
    { \
        if(DIAG_LOG_ValidTrace(id, DIAG_CMN_TRACE_FN_ENTRY)) \
        { \
            DIAG_LOG_TRACE((DIAG_INFO(id), DIAG_TRACE_FN_ENTRY , "Entry ")); \
        } \
    }
#define DIAG_LOG_API_ENTRY(id) \
    { \
        if(DIAG_LOG_ValidTrace(id, DIAG_CMN_TRACE_API_ENTRY)) \
        { \
            DIAG_LOG_TRACE((DIAG_INFO(id), DIAG_TRACE_FN_ENTRY , "API Entry ")); \
        } \
    }
#define DIAG_LOG_CB_ENTRY(id) \
    { \
        if(DIAG_LOG_ValidTrace(id, DIAG_CMN_TRACE_CB_ENTRY)) \
        { \
            DIAG_LOG_TRACE((DIAG_INFO(id), DIAG_TRACE_FN_ENTRY , "CallBack Entry ")); \
        } \
    }
#else
#define DIAG_LOG_FN_ENTRY(id)
#define DIAG_LOG_API_ENTRY(id)
#define DIAG_LOG_CB_ENTRY(id)
#endif

/** \brief Logs for function exit */
#if DIAG_DEBUG_LEVEL >= 6
#define DIAG_LOG_FN_EXIT(id, status) \
    { \
        if(DIAG_LOG_ValidTrace(id, DIAG_CMN_TRACE_FN_EXIT)) \
        { \
            DIAG_LOG_TRACE((DIAG_INFO(id), DIAG_TRACE_FN_EXIT ,\
            "return_status = 0x%08x",(unsigned int) status)); \
        } \
    }
#define DIAG_LOG_API_EXIT(id, status) \
    { \
        if(DIAG_LOG_ValidTrace(id, DIAG_CMN_TRACE_API_EXIT)) \
        { \
            DIAG_LOG_TRACE((DIAG_INFO(id), DIAG_TRACE_FN_EXIT ,\
            "API return_status = 0x%08x",(unsigned int) status)); \
        } \
    }
#define DIAG_LOG_CB_EXIT(id, status) \
    { \
        if(DIAG_LOG_ValidTrace(id, DIAG_CMN_TRACE_CB_EXIT)) \
        { \
            DIAG_LOG_TRACE((DIAG_INFO(id), DIAG_TRACE_FN_EXIT ,\
            "CallBack return_status = 0x%08x",(unsigned int) status)); \
        } \
    }
#else
#define DIAG_LOG_FN_EXIT(id, status)
#define DIAG_LOG_API_EXIT(id, status)
#define DIAG_LOG_CB_EXIT(id, status)
#endif

/** \brief  Logs for reporting an event. */
#if DIAG_DEBUG_LEVEL >= 5
#define DIAG_LOG_EVENT(id, message)  \
    { \
        if(DIAG_LOG_ValidTrace(id, DIAG_CMN_TRACE_EVENT)) \
        { \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_EVENT(id), __ExpandLog message)); \
        } \
    }
#else
#define DIAG_LOG_EVENT(id, message)
#endif

/** \brief  Normal Log messages. */
#if DIAG_DEBUG_LEVEL >= 4
#define DIAG_LOG_INFO(id, message) \
    { \
        if(DIAG_LOG_ValidTrace(id, DIAG_CMN_TRACE_INFO)) \
        { \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_INFO(id), __ExpandLog message)); \
        } \
    }
#else
#define DIAG_LOG_INFO(id, message)
#endif

/** \brief  Log for warning case. */
#if DIAG_DEBUG_LEVEL >= 3
#define DIAG_LOG_WARN(id, message) \
    { \
        if(DIAG_LOG_ValidTrace(id, DIAG_CMN_TRACE_WARN)) \
        { \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_WARN(id), __ExpandLog message)); \
        } \
    }
#else
#define DIAG_LOG_WARN(id, message)
#endif

/** \brief  Logs for vital case. */
#if DIAG_DEBUG_LEVEL >= 2
#define DIAG_LOG_ERROR(id, message) \
    { \
        if(DIAG_LOG_ValidTrace(id, DIAG_CMN_TRACE_ERROR)) \
        { \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_ERROR(id), __ExpandLog message)); \
        } \
    }
#else
#define DIAG_LOG_ERROR(id, message)
#endif

/** \brief  Log for deadly case. */
#if DIAG_DEBUG_LEVEL >= 1
#define DIAG_LOG_FATAL(id, message) \
    { \
        if(DIAG_LOG_ValidTrace(id, DIAG_CMN_TRACE_FATAL)) \
        { \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_FATAL(id), __ExpandLog message)); \
        } \
    }
#else
#define DIAG_LOG_FATAL(id, message)
#endif

/** \brief  Milestone Info Log messages. */
#if DIAG_DEBUG_LEVEL >= 4
#define DIAG_LOG_MIL(id, message) \
   { \
       if(DIAG_LOG_ValidTrace(id, DIAG_CMN_TRACE_MILESTONE)) \
       { \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_INFO(id), __ExpandLog message)); \
       } \
   }
#else
#define DIAG_LOG_MIL(id, message)
#endif

/** \brief  Normal Log messages. */
#if DIAG_DEBUG_LEVEL >= 1
#define DIAG_LOG_TRACE_INFO(id, message) \
    { \
        if(DIAG_LOG_ValidTrace(id, DIAG_CMN_TRACE_INFO)) \
        { \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_INFO(id), __ExpandLog message)); \
        } \
    }
#else
#define DIAG_LOG_TRACE_INFO(id, message)
#endif

/** \brief
  * DIAG Assert :
  * Enable it only in Debug mode
  * Disable it in Release Mode
  * DIAG_ENABLE_ASSERT switch gets aded from makefile in debug mode default
  */
#ifdef DIAG_ENABLE_ASSERT
#define DIAG_LOG_ASSERT(id, expression)     assert(expression)
#else
#define DIAG_LOG_ASSERT(id, expression)
#endif

/** \brief Assert if the value is equal to zero */
#define DIAG_LOG_ASSERT_TRUE(id, value)                                   DIAG_LOG_ASSERT((id), (value) != 0)
/** \brief Assert if the value is not equal to zero */
#define DIAG_LOG_ASSERT_FALSE(id, value)                                  DIAG_LOG_ASSERT((id), (value) == 0)
/** \brief Assert if both the values are not equal */
#define DIAG_LOG_ASSERT_EQUAL(id, actual, expected)                       DIAG_LOG_ASSERT((id), (actual) == (expected))
/** \brief Assert if both the values are equal */
#define DIAG_LOG_ASSERT_NOT_EQUAL(id, actual, expected)                   DIAG_LOG_ASSERT((id), (actual) != (expected))
/** \brief Assert if both the pointers are not equal */
#define DIAG_LOG_ASSERT_PTR_EQUAL(id, actual, expected)                   DIAG_LOG_ASSERT((id), (void *) (actual) == (void *) (expected))
/** \brief Assert if both the values are equal */
#define DIAG_LOG_ASSERT_PTR_NOT_EQUAL(id, actual, expected)               DIAG_LOG_ASSERT((id), (void *) (actual) != (void *) (expected))
/** \brief Assert if pointer is not NULL */
#define DIAG_LOG_ASSERT_PTR_NULL(id, value)                               DIAG_LOG_ASSERT_PTR_EQUAL((id), (void *) (value), NULL)
/** \brief Assert if pointer is NULL */
#define DIAG_LOG_ASSERT_PTR_NOT_NULL(id, value)                           DIAG_LOG_ASSERT_PTR_NOT_EQUAL((id), (void *) (value), NULL)
/** \brief Assert if strings are not equal */
#define DIAG_LOG_ASSERT_STRING_EQUAL(id, actual, expected)                DIAG_LOG_ASSERT((id), strcmp((const char *) (actual), (const char *) (expected)) == 0)
/** \brief Assert if strings are equal */
#define DIAG_LOG_ASSERT_STRING_NOT_EQUAL(id, actual, expected)            DIAG_LOG_ASSERT((id), strcmp((const char *) (actual), (const char *) (expected)) != 0)
/** \brief Assert if number of characters in both strings are not equal */
#define DIAG_LOG_ASSERT_NSTRING_EQUAL(id, actual, expected, count)        DIAG_LOG_ASSERT((id), strncmp((const char *) (actual), (const char *) (expected), (size_t) (count)) == 0)
/** \brief Assert if number of characters in both strings are equal */
#define DIAG_LOG_ASSERT_NSTRING_NOT_EQUAL(id, actual, expected, count)    DIAG_LOG_ASSERT((id), strncmp((const char *) (actual), (const char *) (expected), (size_t) (count)) != 0)


/*lint +e553*/
/** \brief Trace segment identifier type */
typedef uint32_t DIAG_LOG_uiSegmentId_t;

/** \brief Table of RPC entries. Not implemented */
typedef void DIAG_CMN_tRPCTable_t;

/*===========================================================================*/
/**
 * \brief Initialize all ressources needed by the client library.
 *
 * \param[in] None.
 *
 * \retval  #DIAG_LOG_STATUS_SUCCESS Nothing to be done in evolution.
 *                                   Just return success.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS DIAG_LOG_Init(void);

/*===========================================================================*/
/**
 * \brief Destroy all ressources needed by the client library.
 *
 * \param[in] None.
 *
 * \retval  #DIAG_LOG_STATUS_SUCCESS Nothing to be done in evolution.
 *                                   Just return success.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS DIAG_LOG_Term(void);

/*===========================================================================*/
/**
 * \brief   Add a segment name into the database of registered clients and
 * returns a trace segment identifier <b>SegmentId</b>.
 *
 * \param[in]   pSegmentName    Pointer to a string containing the segment name.
 * \param[in]   uiSegmentLength Length of the string in bytes,
 *              not including the null terminator.(zero can be passed for evolution)
 * \param[in]   ptRPCTable   NULL (not yet implemented).
 * \param[out]  SegmentId   Segment identifier returned .
 *
 * \retval  #DIAG_LOG_STATUS_SUCCESS  A new trace segment have been registered.
 *                                    The client is able to output traces.
 * \retval  #DIAG_LOG_STATUS_FAILURE  Registration failed.
 * \pre     Segment does not exist.
 * \post    Segment is added to the list of available tracing regions.
 *
 * This method registers a name with the Diagnostics Library
 * that is used to output trace.
 * It returns a handle ( <b>SegmentId</b> )that will be used to configure and
 * output the traces. All the traces output with a segment id will  be printed
 * using the segment name associated with its identifier.
 */
/*===========================================================================*/
SYSTEM_STATUS DIAG_LOG_RegisterTraceSegment (
                        const char * pSegmentName,
                        uint32_t uiSegmentLength,
                        DIAG_CMN_tRPCTable_t * ptRPCTable,
                        DIAG_LOG_uiSegmentId_t * SegmentId );
/*===========================================================================*/
/**
 * \brief Remove an existing segment name from the database of registered client.
 *
 * \param[in] uiSegmentId Identifier of the segment being examined obtained by
 *            DIAG_LOG_RegisterTraceSegment() call.
 *
 * \retval  #DIAG_LOG_STATUS_SUCCESS Nothing to be done in evolution.
 *                                   Just return success.
 *
 * This method unregisters a segment identifier from the client database.
 * The segment becomes unknown for the DIAG component.
 */
/*===========================================================================*/
SYSTEM_STATUS DIAG_LOG_UnregisterTraceSegment(DIAG_LOG_uiSegmentId_t uiSegmentId);

/*===========================================================================*/
/**
 * \brief Set bit pattern for enabled traces.
 *
 * The value in \a puiTraceBitPattern will be made up from DIAG_CMN_TRACE_X bit-values.
 *
 * \param[in] uiSegmentId		Identifier of the segment being examined obtained by DIAG_LOG_RegisterTraceSegment() call.
 * \param[in] uiTraceBitPattern		Traces to enable.
 *
 * \par Overriding trace level in configuration file
 *
 * It is possible to override trace level per segment name.
 * To override it, put this section in the configuration file <b>diag.cfg</b> :
 *
 * \code
 * [OVERRIDDEN_VALUES]
 * TRACE_LEVEL_MEMMAN = "FEW"
 * TRACE_LEVEL_FDM = "FEWIW!<>M"
 * \endcode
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
 * \retval  #DIAG_LOG_STATUS_SUCCESS		Trace settings successfully modified.
 * \retval  #DIAG_LOG_STATUS_QUERY_FAILURE	Client not found into database (e.g. invalid identifier).
 *
 */
/*===========================================================================*/
SYSTEM_STATUS DIAG_LOG_SetTraceSettings(DIAG_LOG_uiSegmentId_t uiSegmentId,
                                          uint32_t uiTraceBitPattern);

/*===========================================================================*/
/**
 * \brief	Format trace string to print optional informations (thread identifier, source line number...) about a component.
 *		The expanded string is in the trace header fragment.
 *
 * \param[in] uiSegmentId	Identifier of the segment being examined obtained by DIAG_LOG_RegisterTraceSegment() call.
 * \param[in] pProcessName	Name of the current process (used to distinguish traces from a same component in several processes : i.e. "MW", "SCD", "SC"...).
 * \param[in] pModuleName	Module/class of a component (i.e : API, SYS, MGR...).
 * \param[in] pFormat		String format
 *
 * \retval  #DIAG_LOG_STATUS_SUCCESS		The string pattern is valid and will be used to format traces.
 * \retval  #DIAG_LOG_STATUS_PARAM_FAILURE        One or more parameter(s) is(are) invalid (e.g. NULL-pointer).
 *
 * \par About the trace format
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
 * \code
 * DIAG_LOG_uiSegmentId_t mySegmentId;
 * [...]
 * DIAG_LOG_RegisterTraceSegment("COMP", 4, , NULL, &mySegmentId);
 * DIAG_LOG_FormatTraceSegment(mySegmentId, "SCD", "API", "%p %t %m %f@%l"); // Full debug
 * DIAG_LOG_FormatTraceSegment(mySegmentId, "SCD", "API", ""); // No extra information, only segment name & timestamp will be displayed
 * [...]
 * \endcode
 *
 * \par Overriding trace format for all segments
 *
 * It is possible to override trace format for all components and thus have a more coherent trace output.
 * To override it, put this section in the configuration file <b>diag.cfg</b> :
 *
 * \code
 * [OVERRIDDEN_VALUES]
 * TRACE_FORMAT_FOR_ALL=" %p %t %P %T %m %f %l "
 * \endcode
 *
 * \return DIAG_LOG_STATUS_SUCCESS	Optional header trace format successfully set.
 */
/*===========================================================================*/
SYSTEM_STATUS DIAG_LOG_FormatTraceSegment(DIAG_LOG_uiSegmentId_t uiSegmentId,
                                            const char *pProcessName,
                                            const char *pModuleName,
                                            const char *pFormat);

/*===========================================================================*/
/**
 * \brief Check that the segment identifier is valid.
 *
 * \param[in] uiSegmentId	Segment identifier.
 *            eLevel		Trace level.
 *
 * \retval  #true Nothing to be done in evolution.
 *
 */
/*===========================================================================*/
bool DIAG_LOG_ValidTrace( DIAG_LOG_uiSegmentId_t uiSegmentId,
                          DIAG_CMN_eTraceLevel_t eLevel);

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
 *
 * \retval  Nothing to be done in evolution.
 */
/*===========================================================================*/
void DIAG_LOG_FormatAndLogTraceBuffer( uint32_t uiSegmentId, char *pFilename,
                                       char *pFunction, uint32_t uiLine,
                                       DIAG_CMN_eTraceLevel_t eTraceLevel,
                                       uint32_t uiBufferIdx);

/******************************************************************************/

/**
 * @brief Store user trace buffer into internal circular buffer.
 *
 * @param[in]	puiTraceBuffer	String format as printf() function.
 *
 * \retval  #DIAG_LOG_STATUS_SUCCESS Nothing to be done in evolution.
 *                                   Just return success.
 */
/*===========================================================================*/
uint32_t DIAG_LOG_GetExpandedTraceBufferIdx(const char *puiTraceFmtBuffer, ...);

/** \}
   */
/** \}
*/

/******************************************************************************
*  Function Name : CMCF_DIAGDebug
*****************************************************************************/
/*!
*  \brief      It formats the debug strings as per the XDEBUG standard
*
* param[in]    comp_id - component identifier
* param[in]    pid - process identifier
* param[in]    file_name - name of debug file
* param[in]    func_name - debug function name
* param[in]    line - debug line number in debug file
* param[in]    severity - WARNING/FATEL/SEVERE, etc
* param[in]    msg - additional info to be displayed
*
 *  \return        OK or NOT_OK
 *
 *****************************************************************************/
STATUS CMCF_DIAGDebug(uint8_t comp_id, uint32_t pid, char *file_name, char *func_name, uint32_t line, uint32_t severity, const char *msg, ...);


#endif      /* __INC_CMCF_DIAG__ */

