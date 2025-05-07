#ifndef __INC_CMCF_DIAG__
#define __INC_CMCF_DIAG__

#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "system_common.h"
#include "diag_common.h"

/** \addtogroup CMCF_DIAG
  * \{
  */

#define DIAG_LOG_INVALID_SEGMENTID   (0x00BEDEADUL)
/*!< \brief Status returned when an action is successfully performed */
#define DIAG_LOG_STATUS_SUCCESS 0x0U

/*!< \brief Failed to register */
#define DIAG_LOG_STATUS_FAILURE 0x1U

/**
 * \brief Following trace levels are used by CMCF.
 *
 */
/* Entry level */
#define DIAG_TRACE_FN_ENTRY          (CORE_SEVERITY_ENTRY)
/* Exit level */
#define DIAG_TRACE_FN_EXIT           (CORE_SEVERITY_EXIT)
/* function parameters */
#define DIAG_TRACE_PARAMS            (CORE_SEVERITY_ENTRY)
/* return status */
#define DIAG_TRACE_RETURN            (CORE_SEVERITY_EXIT)
/* To report major events in normal flow */
#define DIAG_TRACE_EVENT             (CORE_SEVERITY_MILESTONE)
/* Should be used for any unexpected flow */
#define DIAG_TRACE_INFO              (CORE_SEVERITY_LOW_REPORT)
/* Intended for errors from which the component can recover */
#define DIAG_TRACE_WARN              (CORE_SEVERITY_WARNING)
/* Critical errors from which there is no recovery code */
#define DIAG_TRACE_ERROR             (CORE_SEVERITY_CRITICAL)
/* Anything from which the STB cannot recover */
#define DIAG_TRACE_FATAL             (CORE_SEVERITY_FATAL)

/*!< \brief Macro to get file name */
#define DIAG_FILE_NAME __FILE__

/*!< \brief Macro to get line number */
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
 #define DIAG_LOG_TRACE(__X__) (void)APIDebug __X__


/*!< \brief Internal macro to increase readability. */
#define DIAG_INFO(id)                   id,DIAG_FILE_NAME, \
                                        DIAG_FUNCTION_NAME, DIAG_LINE_NUMBER

#define DIAG_TRACE_INFO_FATAL(id)       DIAG_INFO(id), DIAG_TRACE_FATAL
#define DIAG_TRACE_INFO_ERROR(id)       DIAG_INFO(id), DIAG_TRACE_ERROR
#define DIAG_TRACE_INFO_WARN(id)        DIAG_INFO(id), DIAG_TRACE_WARN
#define DIAG_TRACE_INFO_INFO(id)        DIAG_INFO(id), DIAG_TRACE_INFO
#define DIAG_TRACE_INFO_EVENT(id)       DIAG_INFO(id), DIAG_TRACE_EVENT
#define DIAG_TRACE_INFO_RETURN(id)      DIAG_INFO(id), DIAG_TRACE_RETURN
#define DIAG_TRACE_INFO_PARAMS(id)      DIAG_INFO(id), DIAG_TRACE_PARAMS

/*!< \brief Log for function entry with param values. */
#if DIAG_DEBUG_LEVEL >= 9
#define DIAG_LOG_PARAMS(id, message) \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_PARAMS(id), __ExpandLog message))
#else
#define DIAG_LOG_PARAMS(id, message)
#endif

/*!< \brief Logs for function exit with return status. */
#if DIAG_DEBUG_LEVEL >= 8
#define DIAG_LOG_RETURN(id, message) \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_RETURN(id), __ExpandLog message))
#else
#define DIAG_LOG_RETURN(id, message)
#endif

/*!< \brief Log for function entry. */
#if DIAG_DEBUG_LEVEL >= 7
#define DIAG_LOG_FN_ENTRY(id) \
            DIAG_LOG_TRACE((DIAG_INFO(id), DIAG_TRACE_FN_ENTRY , "Entry "))
#else
#define DIAG_LOG_FN_ENTRY(id)
#endif

/*!< \brief Logs for function exit */
#if DIAG_DEBUG_LEVEL >= 6
#define DIAG_LOG_FN_EXIT(id, status) \
            DIAG_LOG_TRACE((DIAG_INFO(id), DIAG_TRACE_FN_EXIT ,\
            "return_status = 0x%08x",(unsigned int) status))
#else
#define DIAG_LOG_FN_EXIT(id, status)
#endif

/*!< \brief  Logs for reporting an event. */
#if DIAG_DEBUG_LEVEL >= 5
#define DIAG_LOG_EVENT(id, message)  \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_EVENT(id), __ExpandLog message))

#else
#define DIAG_LOG_EVENT(id, message)
#endif

/*!< \brief  Normal Log messages. */
#if DIAG_DEBUG_LEVEL >= 4
#define DIAG_LOG_INFO(id, message) \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_INFO(id), __ExpandLog message))
#else
#define DIAG_LOG_INFO(id, message)
#endif

/*!< \brief  Log for warning case. */
#if DIAG_DEBUG_LEVEL >= 3
#define DIAG_LOG_WARN(id, message) \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_WARN(id), __ExpandLog message))

#else
#define DIAG_LOG_WARN(id, message)
#endif

/*!< \brief  Logs for vital case. */
#if DIAG_DEBUG_LEVEL >= 2
#define DIAG_LOG_ERROR(id, message) \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_ERROR(id), __ExpandLog message))

#else
#define DIAG_LOG_ERROR(id, message)
#endif

/*!< \brief  Log for deadly case. */
#if DIAG_DEBUG_LEVEL >= 1
#define DIAG_LOG_FATAL(id, message) \
           DIAG_LOG_TRACE((DIAG_TRACE_INFO_FATAL(id), __ExpandLog message))

#else
#define DIAG_LOG_FATAL(id, message)
#endif

/*!< \brief Trace segment identifier type */
typedef uint32_t DIAG_LOG_uiSegmentId_t;

/*!< \brief Table of RPC entries. Not implemented */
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
#define DIAG_LOG_Init()             ((SYSTEM_STATUS) DIAG_LOG_STATUS_SUCCESS)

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
#define DIAG_LOG_Term()             ((SYSTEM_STATUS) DIAG_LOG_STATUS_SUCCESS)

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
#define DIAG_LOG_UnregisterTraceSegment(uiSegmentId)  \
                                     ((SYSTEM_STATUS) DIAG_LOG_STATUS_SUCCESS)

/** \}
   */
#endif      /* __INC_CMCF_DIAG__ */

