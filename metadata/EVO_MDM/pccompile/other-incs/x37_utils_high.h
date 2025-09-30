/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: XUTILS part of XTT037 interface for XTV Services
\*****************************************************************************/

#ifndef _X37_UTILS_HIGH_H_
#define _X37_UTILS_HIGH_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"  /* general type information */
#include "x37_common.h"  /* Common 37 API definitions */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************/
/** @addtogroup x37_module_error_values */
/* @{ */
/* Module-specific error codes section */
/* XKEYWORDS error codes */
/* @} */


/*****************************************************************************/
/* XTV Services notifications section */
/** @addtogroup x37_notify_types */
/* @{ */

/* @} */
/*****************************************************************************/
/* XKEYWORDS definitions section */
/** @addtogroup x37_util  */
/* @{ */

/* Version string */
#define X37_UTILS_HIGH_VERSION "X37_UTILS_HIGH (A) 1.0.0"  /*!< @brief API version string. Can be used by clients in their "what.com" strings so that integrators can
								verify compatibility.*/
/* @} */

/*****************************************************************************/
/* XUTIL definitions section */
/** @addtogroup x37_util  */
/* @{ */

#define XUTIL_DISK_TEST_MAX_DATA_LEN    (64) /*!< @brief Maximum length of the data passed to the XUTIL_DISK_ExecuteTest() function. */

#define XUTIL_DRIVE_NAME_MAX_LEN	(2)  /*!< @brief Maximum length of disk name (drive_id) passed to the XUTIL_DISK_ExecuteTest() function.  */

#define XUTIL_MAX_FATAL_ERROR_STATUS 	(3)  /*!< @brief Maximum length of fatal error data passed from the XUTIL_GetFatalErrorStatus() function.  */

#define XUTIL_MAX_VERSION_STR_LEN 	(100)  /*!< @brief Maximum length of version string received from function XUTIL_GetVersionString(). */

/* @} */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************/
/* XKEYWORDS functions section */

/*****************************************************************************/
/* General utility functions section */

/** @addtogroup x37_util  */
/* @{ */

/*===========================================================================*/
/** @brief Executes a hard disk format.
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	The STB automatically restarts after the disk format ends.
*/
PUBFUNC XSTATUS XUTIL_DriveFormat(_in_ XCHAR *drvString);
/*==========================================================================*/


/* @} */

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_UTILS_HIGH_H_ */

