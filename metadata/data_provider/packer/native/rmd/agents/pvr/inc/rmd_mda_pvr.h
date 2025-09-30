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
*  Project Name         : RMD
*  Task/Module Name     : Internal RMD - MDA defines
*  File Name            : rmd_mda_pvr.h
*  Author               : sirajbabu S
*  Originated           :
*
*  Description          :  Internal MDA-PVR Defines
*
*******************************************************************************/
#ifndef __INC_RMD_MDA_PVR_INTERNAL__
#define __INC_RMD_MDA_PVR_INTERNAL__

/*! \file rmd_mda_pvr.h
 *  \brief  Internal header file for RMD - MDA PVR component. It provides all the
 *          exposed data structures and interfaces for CM - MDA PVR inetraction.
 */

#ifdef __cplusplus
extern "C" {
#endif

DP_RMD_STATUS RMD_MDA_PVR_DestroyRequest(
                                    DP_RMD_REQUEST_INFO_NODE *  request_node);

#ifdef __cplusplus
}
#endif

#endif /*! __INC_RMD_MDA_PVR_INTERNAL__ */

