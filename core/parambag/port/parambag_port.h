

/*###############################################################################
#               NAVIGATOR Diagnostics Configuration Area                            #
###############################################################################
******************************************************************************/
/*!
 *  \brief   This section lists the defines that will be used to diagnosis purpose.
 *           All of this defines are optional and are required only if debug
 *           level is greater than 0 (PARAMBAG_DEBUG_LEVEL > 0).
 *           The values of the following defines can be overridden through
 *           PARAMBAG_config.h file of middleware.
 */


/*!
*  \brief   This is the lowest priority (trace / severity) level of the logs.
*           Default value is 0.
*/
#ifndef PARAMBAG_TRACE_NONE
#define PARAMBAG_TRACE_NONE (0)          /*!< No severity is required. */
#endif

/*!
 *  \brief   This is the entry level (trace / severity) of the logs.
 *           This level is used to log function entry prints.
 *           In combination with exit logs, can be used to check the complete
 *           functional flow with in MHC.Default value is 1.
 */
#ifndef PARAMBAG_TRACE_ENTRY
#define PARAMBAG_TRACE_ENTRY (0x1)       /*!< Entry level. */
#endif

/*!
 *  \brief   This is the exit level (trace / severity) of the logs.
 *           This level is used to log function exit prints.
 *           It would print the final status returned by the function.
 *           In combination with entry logs, can be used to check the complete
 *           functional flow with in MHC.Default value is 2.
 */
#ifndef PARAMBAG_TRACE_EXIT
#define PARAMBAG_TRACE_EXIT (0x2)        /*!< Exit level. */
#endif

/*!
 *  \brief   This is the high report level (trace / severity) of the logs.
 *           This level is used to log high priority information.
 *           Default value is 3.
 */
#ifndef PARAMBAG_TRACE_HIGH_REPORT
#define PARAMBAG_TRACE_HIGH_REPORT (0x3) /*!< High prioriy information messages. */
#endif

/*!
 *  \brief   This is the low report level (trace / severity) of the logs.
 *           This level is used to log low priority information.Default value 4.
 */
#ifndef PARAMBAG_TRACE_LOW_REPORT
#define PARAMBAG_TRACE_LOW_REPORT (0x4)  /*!< Low prioriy information messages.  */
#endif

/*!
 *  \brief   This is the milestone level (trace / severity) of the logs.
 *           This level is used to log major state change or flow change.
 *           Default value is 5.
 */
#ifndef PARAMBAG_TRACE_MILESTONE
#define PARAMBAG_TRACE_MILESTONE (0x5)   /*!< To report major events in normal
                                         flow.*/
#endif

/*!
 *  \brief   This is the caution level (trace / severity) of the logs.
 *           This level is used to log low priority warnings in the code flow.
 *           Default value is 6.
 */
#ifndef PARAMBAG_TRACE_CAUTION
#define PARAMBAG_TRACE_CAUTION (0x6)     /*!< Should be used for any unexpected
                                         flow.*/
#endif

/*!
 *  \brief   This is the caution level (trace / severity) of the logs.
 *           This level is used to log warnings in the code flow.
 *           Intended for errors from which the component can recover
 *           Default value is 7.
 */
#ifndef PARAMBAG_TRACE_WARNING
#define PARAMBAG_TRACE_WARNING (0x7)     /*!< Intended for errors from which the
                                         component can recover. */
#endif

/*!
 *  \brief   This is the error level (trace / severity) of the logs.
 *           This level is used to log error in the code flow.
 *           Critical errors from which there is no recovery code.
 *           Default value is 8.
 */
#ifndef PARAMBAG_TRACE_CRITICAL
#define PARAMBAG_TRACE_CRITICAL (0x8)    /*!< Critical errors from which there is no
                                         recovery code. */
#endif

/*!
 *  \brief   This is the fatal level (trace / severity) of the logs.
 *           This level is used to log fatal errors in the code flow.
 *           Critical error due to which, MHC cannot proceed further.
 *           Default value is 9.
 */

#ifndef PARAMBAG_TRACE_FATAL
#define PARAMBAG_TRACE_FATAL (0x9)       /*!< Anything from which the STB cannot
                                         recover. */
#endif

/*!
 *  \brief   Define to get file name as string.
 *           Default value is __FILE__ as support by most of the compilers.
 */
#ifndef PARAMBAG_FILE_NAME
#define PARAMBAG_FILE_NAME __FILE__      /*!< Get the file name as string. */
#endif

/*!
 *  \brief   Define to get line number.
 *           Default value is __LINE__ as support by most of the compilers.
 */
#ifndef PARAMBAG_LINE_NUMBER
#define PARAMBAG_LINE_NUMBER __LINE__    /*!< Get the line number. */
#endif


/*!
 *  \brief   PARAMBAG_LOG_TRACE should be defined to print all trace logs.
 *           It must point to the function which has following syntax.
 *           Functionn Syntax:
 *               void MHCDebug (
 *                    UBYTE comp_id,
 *                    UBYTE * file_name,
 *                    UBYTE * func_name,
 *                    ULONG line,
 *                    ULONG flags,
 *                    const char *format,
 *                    ...);
 *                comp_id   - Number: Component id.
 *                file_name - String: File name.
 *                func_name - String: Function name
 *                line      - Number: Line number.
 *                Flags     - Number: It has trace levels.
 *                log message - String: Log message followed by the  data of
 *                              variable parameter list.Variable length data as
 *                              per format string.
 *
 *           Note:
 *           If debug level is greater than 0 then this defines is
 *           mandatory, otherwise it is optional.
 */
#ifndef PARAMBAG_LOG_TRACE
#define PARAMBAG_LOG_TRACE(__X__) PARAMBAG_Debug __X__
#endif

/*! @} */

/**************Memory port **************/

void* PARAMBAG_PORT_memcpy( void *dest_mem,
                       void *src_mem,
                       PARAMBAG_ULONG num_of_bytes );
                       

void* PARAMBAG_PORT_memset( void *mem_addr,
                       PARAMBAG_ULONG val,
                       PARAMBAG_ULONG num_of_bytes );
                       
void* PARAMBAG_PORT_malloc(PARAMBAG_ULONG num_of_bytes);

void PARAMBAG_PORT_free(void *mem_addr);

PARAMBAG_USHORT PARAMBAG_PORT_StringLen(PARAMBAG_UBYTE *str);

PARAMBAG_API_STATUS PARAMBAG_PORT_StringCopy(PARAMBAG_UBYTE *dest_str, PARAMBAG_UBYTE  *source_str, PARAMBAG_ULONG  str_len);

PARAMBAG_ULONG PARAMBAG_PORT_StringCmp( PARAMBAG_UBYTE *str1, PARAMBAG_UBYTE *str2 );

void PARAMBAG_Debug(const char* Filename, const char * fun_name, PARAMBAG_LONG nLine, PARAMBAG_ULONG flags,const char *msg, ...);
/***************OS related functions ****************/

PARAMBAG_API_STATUS PARAMBAG_Port_TaskCreate(void (*task)(void *pd), PARAMBAG_UBYTE priority, PARAMBAG_ULONG *stack_start, PARAMBAG_USHORT stack_size);


