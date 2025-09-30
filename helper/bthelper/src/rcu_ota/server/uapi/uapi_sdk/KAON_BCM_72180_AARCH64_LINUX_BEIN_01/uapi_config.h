/*****************************************************************************
        Copyright (c) Synamedia Limited
        P R O P R I E T A R Y & C O N F I D E N T I A L
        The copyright of this code and related documentation together with
        any other associated intellectual property rights are vested in
        Synamedia Limited and may not be used except in accordance with the terms
        of the licence that you have entered into with Synamedia Limited.
        Use of this material without an express license from Synamedia Limited
        shall be an infringement of copyright and any other intellectual
        property rights that may be incorporated with this material.
*******************************************************************************
* Task/Module Name         : BT HELPER
* File Name                : uapi_config.h
* Author                   : Ramesh Babu H
* Description              : RCU OTA Configuration values for UAPI.
***********************************************************************/

#ifndef __UAPI_CONFIG_H__
#define __UAPI_CONFIG_H__
#ifdef __cplusplus
extern "C"
{
#endif


/*! \def UAPI_SET_PKT_INTERVAL
 *  *   The UAPI delay to be provided between packet transfer
 *   */
#define UAPI_SET_PKT_INTERVAL        (0x0)

/*! \def BT_UAPI_MTU_VAL
 *  *   The UAPI MTU value to be configured for 200 (0xC8) bytes for each packet transfer
  *   */
#define BT_UAPI_MTU_VAL                 (0xC8)

#ifdef __cplusplus
}
#endif

#endif
