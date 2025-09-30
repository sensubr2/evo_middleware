#ifndef _DIAG_CMN_H_
#define _DIAG_CMN_H_

/**
 * \def DIAG_CMN_E_SUCCESS
 */
#define DIAG_CMN_E_SUCCESS  (0) /*!< \brief Successful return status */


/*!< \brief Function name declarations only if debug is enabled */
#if DIAG_DEBUG_LEVEL > 0
#define DIAG_FUNCTION_NAME                   DIAG_function_name
#define DIAG_DECLARE_FUNCTION(function)  char *DIAG_function_name = function
#else
#define DIAG_FUNCTION_NAME
#define DIAG_DECLARE_FUNCTION(function)
#endif

/*!< \brief Maximum length of the user message */
#define DIAG_CMN_USERMSG_STRLEN 2048

char* __ExpandLog(const char * traceBuffer, ...);
#endif

