/*
Copyright (c) NDS Limited 2005-2008

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef _SYSTEM_ITC_COMMON_H_
#define _SYSTEM_ITC_COMMON_H_

/*****************************************************************************/
/************************* I N C L U D E S ***********************************/
/*****************************************************************************/
#include "system_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************/
/*************************** M A C R O S  ************************************/
/*****************************************************************************/

/**
 * @addtogroup SYSTEMITC_API
 * @{
 */

#define SYSTEMITC_COMMON_ID (1U) /*!< @brief Common API ID for SYSTEMITC error codes. */

#ifndef SYSTEMITC_COMP_ID
#define SYSTEMITC_COMP_ID (99U) /*!< @brief Component ID for SYSTEMITC. */
#endif /* SYSTEMITC_COMP_ID */

#define SYSTEMITC_OK	 (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMITC_COMP_ID, SYSTEMITC_COMMON_ID, SEVERITY_NONE,	  0)) /*!< @brief Default return for success. */
#define SYSTEMITC_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMITC_COMP_ID, SYSTEMITC_COMMON_ID, SEVERITY_WARNING,   1)) /*!< @brief Error return where there is not a more suitable specific error values available. */
#define SYSTEMITC_ERR_PARAMETER (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMITC_COMP_ID, SYSTEMITC_COMMON_ID, SEVERITY_WARNING,   2)) /*!< @brief A bad parameter has been passed to one of the SYSTEMITC functions.  Often caused when a NULL queue pointer is passed. */
#define SYSTEMITC_TIMEOUT (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMITC_COMP_ID, SYSTEMITC_COMMON_ID, SEVERITY_WARNING,   3))/*!< @brief This return value indicates that #SYSTEMITC_API_PendEvent() has timed out without a message having been received. */

/*****************************************************************************/
/************************** P U B L I C  A P I *******************************/
/*****************************************************************************/

/** @brief Returns the SYSTEMITC version string.
  * Retrieves the standard component version string, whose length cannot
  * exceed COMPONENT_MAX_VERSION_STRING_LENGTH.
  * @param[out] pStaticVersionString null terminated version string.
  * @retval #SYSTEMITC_OK
  */
SYSTEM_STATUS SYSTEMITC_GetVersionString(char *pStaticVersionString);

/**
 * @}
 */

#ifdef __cplusplus
}
#endif

#endif /* _SYSTEM_ITC_COMMON_H_ */

