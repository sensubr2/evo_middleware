/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     : MDM Commong
*  File Name            : mdm_api_common.h
*  Author               : Sirajbabu S
*  Originated           : 09/05/2012
*
*  Description          : All common api header files
*
*******************************************************************************/
#ifndef __INC_MDM_API_COMMONG__
#define __INC_MDM_API_COMMONG__

 /* payload to pass the poster locator info from MDM to ENC */
 typedef struct _ENC_PL_POSTER_INFO_
 {
     API_MDM_POSTER_INFO *poster_info_array;
     uint32_t num_posters;
 } ENC_PL_POSTER_INFO;

 typedef struct _MDM_COMMON_CONFIG_PARAM_
 {
    int32_t    subscriber_type;
 } MDM_COMMON_CONFIG_PARAM;

 #endif /* __INC_MDM_API_COMMONG__ */

