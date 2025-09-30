/**
 ******************************************************************
 *
 * @file ncm_wanip.h
 *
 * Copyright (c) NDS Limited 2010-2011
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
 *
 ******************************************************************
 */


#ifndef _NCM_WANIP_H_
#define _NCM_WANIP_H_

#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @addtogroup  NCM_WANIP
 * @{
 */


/**************************/
/*        Include         */
/**************************/
#include <ncm.h>
#include <ncm_types.h>                    /* NCM_IF_Name_t, ...        */



/***************************************************************************
 *          Defines
 ***************************************************************************/

/***************************************************************************
 *          Enums
 ***************************************************************************/

/*!
 * @brief Current status of the connection.
 */
typedef enum
{
    NCM_WANIP_STATUS_UNDEF              = (0U), /* Not used */
    NCM_WANIP_STATUS_UNCONFIGURED       = (1U),
    NCM_WANIP_STATUS_CONNECTING         = (2U),
    NCM_WANIP_STATUS_CONNECTED          = (3U),
    NCM_WANIP_STATUS_DISCONNECTING      = (4U),
    NCM_WANIP_STATUS_DISCONNECTED       = (5U),
    NCM_WANIP_STATUS_LASTVALUE          = (6U)  /* Not used */
} NCM_WANIP_ConnectionStatus_t;


/*!
 * @brief The cause of failure for the last connection setup attempt.
 */
typedef enum
{
    NCM_WANIP_ERROR_UNDEF                       = (0U), /* Not used */
    NCM_WANIP_ERROR_NONE                        = (1U),
    NCM_WANIP_ERROR_COMMAND_ABORTED             = (2U),
    NCM_WANIP_ERROR_NOT_ENABLED_FOR_INTERNET    = (3U),
    NCM_WANIP_ERROR_USER_DISCONNECT             = (4U),
    NCM_WANIP_ERROR_ISP_DISCONNECT              = (5U),
    NCM_WANIP_ERROR_IDLE_DISCONNECT             = (6U),
    NCM_WANIP_ERROR_FORCED_DISCONNECT           = (7U),
    NCM_WANIP_ERROR_NO_CARRIER                  = (8U),
    NCM_WANIP_ERROR_IP_CONFIGURATION            = (9U),
    NCM_WANIP_ERROR_UNKNOWN                     = (10U),
    NCM_WANIP_ERROR_LASTVALUE                   = (11U) /* Not used */
} NCM_WANIP_ConnectionError_t;



/***************************************************************************
 *          Structures
 ***************************************************************************/




/***************************************************************************
 *          Functions
 ***************************************************************************/


/*!
 * @brief Retrieve the WAN interface connection status.
 */
SYSTEM_STATUS NCM_WANIP_GetConnectionStatus(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_WANIP_ConnectionStatus_t * connectionStatus);


/*!
 * @brief Retrieve the cause of failure for the last connection setup attempt.
 */
SYSTEM_STATUS NCM_WANIP_GetLastConnectionError(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_WANIP_ConnectionError_t * lastConnectionError);


/*! @} */ /* NCM_WANIP */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_WANIP_H_ */

