/*  ================================================================================================
    Copyright © 2014-2015 by Cisco Systems, Inc. All rights reserved
    ================================================================================================
    Product Name:       Videoguard DRM
    Component Name:     DRM Agent

    @brief              Platform Abstraction Layer [PAL] header file for network notify 
    ============================================================================================= */

#ifndef PAL_NETWORK_H
#define PAL_NETWORK_H

#include <stdint.h>
#include "pal_common.h" /* for PAL_STATUS */

/**
* @mainpage external interface
*
* @version 1.0.1
* @file pal_network.h 
* @brief Platform Abstraction Layer [PAL] header file for registering a function to receive notifications of change in network connection status.
*
* This file contains the definitions and function implemented by platform owners for the usage of the VideoGuard DRM Client when the status
* of the network connection has changed. 
*/

/** @addtogroup PAL_NETWORK_InterfaceControl INTERFACE CONTROL CLASS
*@{
*/

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum {
    PAL_NETWORK_UP     = 1, /* middleware is no longer able to support DRM related I/O over a connected network */ 	
    PAL_NETWORK_DOWN   = 2  /* middleware is capable of supporting DRM related I/O over a connected network */
                            /* this enum could be extended to monitor other network related events */
} PAL_NETWORK_STATE;

typedef enum {
    NETWORK_STATE_UNDEFINED = -1,
    NETWORK_STATE_UP     = 1,
    NETWORK_STATE_DOWN   = 2
    /* this enum could be extended to monitor other network related events */
    } NETWORK_STATE;


typedef void (*PAL_NETWORK_STATUS_NOTIFY_FN) (PAL_NETWORK_STATE network_state); /* id of monitored event (or bitmap of events) being notified */

/*===========================================================================*/
/**  @brief   This routine is called by the DRM Agent to registering a function
              to receive notifications of change in network connection status.
    Thread-safe:   DRM Agent may call this routine from multiple threads
    @param[in] p_notify_func - the notify function which will be called upon change in status of the network connection. 

    @retval #PAL_STATUS_OK   - the request succeeded
    @retval #PAL_STATUS_FAIL - the request failed
===========================================================================*/
int32_t PAL_NETWORK_SetStatusNotify ( PAL_NETWORK_STATUS_NOTIFY_FN p_notify_func );

/*===========================================================================*/
/**  @brief   This routine is called by CA process when it receives NW state
              notifications from MW process
    @param[in] nw_state 
    @retval void
===========================================================================*/
void UpdateAndNotify_NW_Status(NETWORK_STATE nw_state);


#ifdef __cplusplus
}
#endif



/** @}
* End of PAL_NETWORK_InterfaceControl group belonging
**/
#endif /* PAL_NETWORK_H */




