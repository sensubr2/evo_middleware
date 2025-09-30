#ifndef _DIAG_CMN_H_
#define _DIAG_CMN_H_

/**
  * \addtogroup CMCF_EVOLUTION_DIAGNOSTICS
  * \{
 */

/**
  * \defgroup DIAG_COMMON
  */

/**
  * \addtogroup DIAG_COMMON
  * \{
  */

#define DIAG_CMN_E_SUCCESS  (0) /*!< \brief Successful return status */


/** \brief Function name declarations only if debug is enabled */
/*lint -e553*/
#if DIAG_DEBUG_LEVEL > 0
#define DIAG_FUNCTION_NAME                   DIAG_function_name
#define DIAG_DECLARE_FUNCTION(function)  char *DIAG_function_name = function

#else
#define DIAG_FUNCTION_NAME
/*
 * The below STBS switch to be removed by identifying proper fix.
 * This has been provided to give immediate solution to STBS
 * CQ used for check in is ULive01302596
 */
#ifdef STBS
#define DIAG_DECLARE_FUNCTION(function) char stbs_dummy_var = 100
#else
#define DIAG_DECLARE_FUNCTION(function)
#endif
#endif
/*lint +e553*/

/** \brief Maximum length of the user message */
#define DIAG_CMN_USERMSG_STRLEN 256

/** @brief Level of the traces */
typedef enum _DIAG_CMN_eTraceLevel_t
{
    DIAG_CMN_TRACE_NONE = 0x00000000UL,     /*!< brief Bit for marking no traces at all */
    DIAG_CMN_TRACE_FATAL = 0x00000001UL,    /*!< brief Bit for marking trace messages that are fatal */
    DIAG_CMN_TRACE_ERROR = 0x00000002UL,    /*!< brief Bit for marking trace messages that are errors */
    DIAG_CMN_TRACE_INFO = 0x00000004UL,     /*!< brief Bit for marking trace messages that are informational */
    DIAG_CMN_TRACE_FN_ENTRY = 0x00000008UL, /*!< brief Bit for marking trace messages that are function entry points */
    DIAG_CMN_TRACE_FN_EXIT = 0x00000010UL,  /*!< brief Bit for marking trace messages that are function exit points */
    DIAG_CMN_TRACE_EVENT = 0x00000020UL,    /*!< brief Bit for marking trace referring to events */
    DIAG_CMN_TRACE_PARAMS = 0x00000040UL,   /*!< brief Bit for marking trace referring to parameter messages */
    DIAG_CMN_TRACE_RETURN = 0x00000080UL,   /*!< brief Bit for marking trace messages detailing return values */
    DIAG_CMN_TRACE_WARN = 0x00000100UL,     /*!< brief Bit for marking trace messages with a warning */
    DIAG_CMN_TRACE_ASSERT = 0x00000200UL,   /*!< brief Bit for marking trace messages with an assert */
    DIAG_CMN_TRACE_MILESTONE = 0x00000400UL,  /*!< brief Bit for marking trace messages that are milestones */
    DIAG_CMN_TRACE_API_ENTRY = 0x00000800UL,  /*!< brief Bit for marking trace messages that are api entry */
    DIAG_CMN_TRACE_API_EXIT = 0x00001000UL,  /*!< brief Bit for marking trace messages that are api exit */
    DIAG_CMN_TRACE_CB_ENTRY = 0x00002000UL,  /*!< brief Bit for marking trace messages that are callback entry */
    DIAG_CMN_TRACE_CB_EXIT = 0x00004000UL,  /*!< brief Bit for marking trace messages that are callback exit */
    DIAG_CMN_TRACE_DETAIL_DEFAULT = 0x00000000UL,   /*!< brief Default trace level detail */
    DIAG_CMN_TRACE_DETAIL_LOW = 0x00010000UL,       /*!< brief Not implemented */
    DIAG_CMN_TRACE_DETAIL_MED = 0x00020000UL,       /*!< brief Not implemented */
    DIAG_CMN_TRACE_DETAIL_HIGH = 0x00040000UL       /*!< brief Not implemented */
} DIAG_CMN_eTraceLevel_t;

char* __ExpandLog(const char * traceBuffer, ...);
/******************************************************************************/
/**
 * @def DIAG_CMN_E_BAD_VERSION
 */
#define DIAG_CMN_E_BAD_VERSION  (8)     /**< Invalid object version */
/**
 * @def DIAG_CMN_E_ARDY_EXIST
 */
#define DIAG_CMN_E_ARDY_EXIST   (6)     /**< Object already exists */
/**
 * @def DIAG_CMN_E_ARDY_DONE
 */
#define DIAG_CMN_E_ARDY_DONE    (5)     /**< Re-call a singleton method */

#define DIAG_CMN_E_INTERNAL     (7)     /**< Internal/private failures */

/**
 * @def DIAG_CMN_E_NOT_FOUND
 */
#define DIAG_CMN_E_NOT_FOUND    (3)     /**< Requested object not found */

/******************************************************************************/

/**
* @}
*/
/**
* @}
*/

#endif

