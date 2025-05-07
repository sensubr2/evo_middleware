#ifndef SYSTEMUTIL_CTX_H_
#define SYSTEMUTIL_CTX_H_

#include <system_common.h>

/**
  * \defgroup SYSTEMUTIL SYSTEMUTIL
  */

/**
  * \addtogroup SYSTEMUTIL
  * \{
  */

/** \defgroup SYSTEMUTIL_CONTEXT

  */

/** \addtogroup SYSTEMUTIL_CONTEXT

    A SYSTEMUTIL Context contains memory allocation/deallocation functions and
    message/error log functions.

    A SYSTEMUTIL Context must be created prior to using any SYSTEMUTIL library.

    In most cases, one context per client component is sufficient, however multiple
    contexts can be used:
    - to allocate memory from different locations
    - to set different log outputs (one context which dumps all logs, one with no logs,
      one which only logs failures, etc.)

    \par Example Code
    \par
    Creating a SYSTEMUTIL context:
    \code

    // gMyOwnMemoryPool is a MEMMAN Memory Pool global to the component.
    // gMyOwnSegmentId is a DIAG segment id global to the component.

    void *myOwnMalloc(uint32_t size)
    {
       return MEMMAN_API_AllocStaticP(gMyOwnMemoryPool, size);
    }

    SYSTEM_STATUS myOwnFree(void *ptr)
    {
       return MEMMAN_API_FreeStaticP(gMyOwnMemoryPool, ptr);
    }

    int myOwnPrintMsg(char *msg)
    {
       DIAG_DECLARE_FUNCTION("myPrintMsg");
       DIAG_LOG_FN_ENTRY(gMyOwnSegmentId);

       DIAG_LOG_INFO(gMyOwnSegmentId, ("%s", msg));

       DIAG_LOG_RETURN(gMyOwnSegmentId, (""));

       return 0;
    }

    int myOwnPrintError(char *msg)
    {
       DIAG_DECLARE_FUNCTION("myPrintError");
       DIAG_LOG_FN_ENTRY(gMyOwnSegmentId);

       DIAG_LOG_ERROR(gMyOwnSegmentId, ("%s", msg));

       DIAG_LOG_RETURN(gMyOwnSegmentId, (""));

       return 0;
    }

    SYSTEMUTIL_CTX_Context gContext;

    SYSTEMUTIL_CTX_ContextCreate(&gContext,
                                 myOwnMalloc,
                                 myOwnFree,
                                 myOwnPrintMsg,
                                 myOwnPrintError
                                );
    \endcode

    \par
    Changing the message log function of a SYSTEMUTIL context:
    \code

    // gMyOwnSegmentId is a DIAG segment id global to the component.

    SYSTEMUTIL_CTX_Context myOwnContext;

    int myOwnPrintMsg(char *msg)
    {
         DIAG_DECLARE_FUNCTION("myPrintMsg");
         DIAG_LOG_FN_ENTRY(gMyOwnSegmentId);

         DIAG_LOG_INFO(gMyOwnSegmentId, ("%s", msg));

         DIAG_LOG_RETURN(gMyOwnSegmentId, (""));

         return 0;
    }

    SYSTEMUTIL_CTX_ContextSetPrintMsgFunc(myOwnContext, myOwnPrintMsg);

    \endcode
    \par
    Changing the error log function of a SYSTEMUTIL context:
    \code

    // gMyOwnSegmentId is a DIAG segment id global to the component.

    SYSTEMUTIL_CTX_Context myOwnContext;

    int myOwnPrintError(char *msg)
    {
       DIAG_DECLARE_FUNCTION("myPrintError");
       DIAG_LOG_FN_ENTRY(gMyOwnSegmentId);

       DIAG_LOG_ERROR(gMyOwnSegmentId, ("%s", msg));

       DIAG_LOG_RETURN(gMyOwnSegmentId, (""));

       return 0;
    }

    SYSTEMUTIL_CTX_ContextSetPrintErrFunc(myOwnContext, myOwnPrintError);

    \endcode

    \{
 */

/*===========================================================================*/
/**
 * \brief POSIX-compatible allocation function type used by all
 *  SYSTEMUTIL libraries.
 *
 * \param[in] size requested block size.
 */
/*===========================================================================*/
typedef void *(*SYSTEMUTIL_CTX_AllocMemFunc) (uint32_t size);

/*===========================================================================*/
/**
 * \brief POSIX-compatible deallocation function type used by all SYSTEMUTIL libraries.
 *
 * \param[in] ptr pointer to the block to deallocate.
 */
/*===========================================================================*/
typedef SYSTEM_STATUS(*SYSTEMUTIL_CTX_FreeMemFunc) (void *ptr);

/*===========================================================================*/
/**
 * \brief printf-compatible Message log function type used by all SYSTEMUTIL libraries,
 *        but only takes a string argument, not a format string.
 *
 * \param[in] msg address of the message buffer to print.
 */
/*===========================================================================*/
typedef int (*SYSTEMUTIL_CTX_PrintMsgFunc) (char *msg);

/*===========================================================================*/
/**
 * \brief printf-compatible Error log function type used by all SYSTEMUTIL libraries,
 *        but only takes a string argument, not a format string.
 *
 * \param[in] msg address of the message buffer to print.
 */
/*===========================================================================*/
typedef int (*SYSTEMUTIL_CTX_PrintErrFunc) (char *msg);

/**
* @brief Private definition of SYSTEMUTIL context structure. WP1384 made this structure public. */
struct SYSTEMUTIL_CTX_ContextTag
{
    uint32_t magic;
    SYSTEMUTIL_CTX_AllocMemFunc allocFn;
    SYSTEMUTIL_CTX_FreeMemFunc freeFn;
    SYSTEMUTIL_CTX_PrintMsgFunc printMsgFn;
    SYSTEMUTIL_CTX_PrintErrFunc printErrFn;
};

/**
* @brief SYSTEMUTIL Context. */
typedef struct SYSTEMUTIL_CTX_ContextTag * SYSTEMUTIL_CTX_Context;

/** \brief Maximum number of simultaneous contexts. */
#define SYSTEMUTIL_CTX_NCONTEXTS_MAX 128UL

/*===========================================================================*/
/**
 *  \brief Create a SYSTEMUTIL Context.
 *  \param[out] context pointer to the SYSTEMUTIL context.
 *  \param[in] allocMemFunc pointer to the memory allocation function. Mandatory.
 *  \param[in] freeMemFunc pointer to the memory deallocation function. Mandatory.
 *  \param[in] printMsgFunc pointer to the message log function. Can be NULL.
 *  \param[in] printErrFunc pointer to the error log function. Can be NULL.
 *  \retval #SYSTEMUTIL_STATUS_OK successful.
 *  \retval #SYSTEMUTIL_STATUS_NULL_POINTER context, allocMemFunc or freeMemfunc
 *                                         is a null pointer.
 *  \retval #SYSTEMUTIL_STATUS_NO_SPACE no more available contexts.
 *
 *  \code
 *
 *  // gMyOwnMemoryPool is a MEMMAN Memory Pool global to the component.
 *  // gMyOwnSegmentId is a DIAG segment id global to the component.
 *
 *  void *myOwnMalloc(uint32_t size)
 *  {
 *     return MEMMAN_API_AllocStaticP(gMyOwnMemoryPool, size);
 *  }
 *
 *  SYSTEM_STATUS myOwnFree(void *ptr)
 *  {
 *     return MEMMAN_API_FreeStaticP(gMyOwnMemoryPool, ptr);
 *  }
 *
 *  int myOwnPrintMsg(char *msg)
 *  {
 *     DIAG_DECLARE_FUNCTION("myPrintMsg");
 *     DIAG_LOG_FN_ENTRY(gMyOwnSegmentId);
 *
 *     DIAG_LOG_INFO(gMyOwnSegmentId, ("%s", msg));
 *
 *     DIAG_LOG_RETURN(gMyOwnSegmentId, (""));
 *
 *     return 0;
 *  }
 *
 *  int myOwnPrintError(char *msg)
 *  {
 *     DIAG_DECLARE_FUNCTION("myPrintError");
 *     DIAG_LOG_FN_ENTRY(gMyOwnSegmentId);
 *
 *     DIAG_LOG_ERROR(gMyOwnSegmentId, ("%s", msg));
 *
 *     DIAG_LOG_RETURN(gMyOwnSegmentId, (""));
 *
 *     return 0;
 *  }
 *
 *  SYSTEMUTIL_CTX_Context gContext;
 *
 *  SYSTEMUTIL_CTX_ContextCreate(&gContext,
 *                               myOwnMalloc,
 *                               myOwnFree,
 *                               myOwnPrintMsg,
 *                               myOwnPrintError
 *                              );
 *
 *  \endcode
 *
 *  Create a SYSTEMUTIL Context. A SYSTEMUTIL Context must be created before
 *  using any SYSTEMUTIL interface. Several contexts can be created per
 *  client component.
 *
 *  A SYSTEMUTIL Context contains pointers to the functions used by
 *  SYSTEMUTIL for memory allocation and log output.
 *
 *  Only the allocMemFunc and freeMemFunc parameters are mandatory.
 *  If printMsgFunc and/or printErrFunc are NULL, no message/error logs
 *  will be printed.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextCreate(SYSTEMUTIL_CTX_Context * context,
                                          SYSTEMUTIL_CTX_AllocMemFunc allocMemFunc,
                                          SYSTEMUTIL_CTX_FreeMemFunc freeMemFunc,
                                          SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc,
                                          SYSTEMUTIL_CTX_PrintErrFunc printErrFunc);

/*===========================================================================*/
/**
 * \brief Destroy a SYSTEMUTIL Context.
 *
 * \param[in] context pointer to the SYSTEMUTIL context.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_INVALID_OBJECT invalid context.
 *
 * Destroy a SYSTEMUTIL Context.
 **/
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextDestroy(SYSTEMUTIL_CTX_Context  context);

/*===========================================================================*/
/**
 * \brief Set the message log function.
 *
 * \param[in] context pointer to the SYSTEMUTIL context.
 * \param[in] printMsgFunc pointer to the message log function.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_INVALID_OBJECT invalid context.
 *
 * \code
 *
 * // gMyOwnSegmentId is a DIAG segment id global to the component.
 *
 * SYSTEMUTIL_CTX_Context myOwnContext;
 *
 * int myOwnPrintMsg(char *msg)
 * {
 *      DIAG_DECLARE_FUNCTION("myPrintMsg");
 *      DIAG_LOG_FN_ENTRY(gMyOwnSegmentId);
 *
 *      DIAG_LOG_INFO(gMyOwnSegmentId, ("%s", msg));
 *
 *      DIAG_LOG_RETURN(gMyOwnSegmentId, (""));
 *
 *      return 0;
 * }
 *
 * SYSTEMUTIL_CTX_ContextSetPrintMsgFunc(myOwnContext, myOwnPrintMsg);
 *
 * \endcode
 *
 * Dynamically change the message log function of a SYSTEMUTIL Context.
 * If printMsgFunc is NULL, no message logs will be printed.
 **/
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextSetPrintMsgFunc(SYSTEMUTIL_CTX_Context  context,
                                               SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc);

/*===========================================================================*/
/**
 * \brief Set the error log function.
 * \param[in] context pointer to the SYSTEMUTIL context.
 * \param[in] printErrFunc pointer to the error log function.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_INVALID_OBJECT invalid context.
 *
 * \code
 *
 * // gMyOwnSegmentId is a DIAG segment id global to the component.
 *
 * SYSTEMUTIL_CTX_Context myOwnContext;
 *
 * int myOwnPrintError(char *msg)
 * {
 *    DIAG_DECLARE_FUNCTION("myPrintError");
 *    DIAG_LOG_FN_ENTRY(gMyOwnSegmentId);
 *
 *    DIAG_LOG_ERROR(gMyOwnSegmentId, ("%s", msg));
 *
 *    DIAG_LOG_RETURN(gMyOwnSegmentId, (""));
 *
 *    return 0;
 * }
 *
 * SYSTEMUTIL_CTX_ContextSetPrintErrFunc(myOwnContext, myOwnPrintError);
 *
 * \endcode
 *
 * Dynamically change the error log function of a SYSTEMUTIL Context.
 * If printErrFunc is NULL, no error logs will be printed.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextSetPrintErrFunc(SYSTEMUTIL_CTX_Context  context,
                                               SYSTEMUTIL_CTX_PrintErrFunc printErrFunc);

 /** 
   * \}
   */

 /** 
   * \}
   */

#endif         /* SYSTEMUTIL_CTX_H_ */

