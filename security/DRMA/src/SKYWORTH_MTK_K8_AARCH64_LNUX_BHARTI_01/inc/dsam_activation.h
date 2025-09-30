/*  ================================================================================================
	Copyright © 2018-2019 by Synamedia. All rights reserved

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation is vested in NDS Limited and may not be 
    used except in accordance with the terms of the license that you have entered into with NDS 
    Limited. Use of this material without an express license from NDS Limited shall be an 
    infringement of copyright and any other intellectual property rights that may be incorporated 
    with this material. This software is intended for internal use only and is supplied "AS-IS" with 
    no other warranty expressed or implied.
    ================================================================================================

    Product Name:       Videoguard DRM
    Component Name:     DRM SAC and Activation Monitor (DSAM)

    @brief              dsam_activation.h 
                        Activation object API interface exported by DSAM

    ============================================================================================= */

#ifndef H_DSAMACTIVATION
#define H_DSAMACTIVATION

#ifdef __cplusplus
extern "C"
{
#endif

#include "vgc_dsam.h" /* import VGC_DSAM_ definitions */

int32_t DSAM_Activation_CreateObject(uint32_t *handle);
int32_t DSAM_Activation_DestroyObject(uint32_t handle);

int32_t DSAM_Activation_GetStatus(uint32_t handle, uint32_t *activation_status);
int32_t DSAM_Activation_GetLastReceptionData(uint32_t handle, uint32_t *reception_time, uint32_t *reception_type);
int32_t DSAM_Activation_GetLastDeactivationData(uint32_t handle, VGC_DSAM_DEACTIVATION_REASON_E *p_deactivation_reason, SYSTEMTIME_TIMEDATE *p_deactivation_time);
int32_t DSAM_Activation_GetServices(uint32_t handle, uint32_t *active_services);
int32_t DSAM_Activation_GetSacStatus(uint32_t handle, uint32_t *sac_status, uint32_t *sac_error, uint32_t *sac_extended_error);
int32_t DSAM_Activation_GetError(uint32_t handle, uint32_t *error_code);
int32_t DSAM_Activation_SetNotify(uint32_t handle, VGC_DSAM_Activation_NotifyStatus* notify_func, uintptr_t client_cookie);

int32_t DSAM_Activation_PerformOperation(uint32_t handle, VGC_DSAM_OPERATION_TYPE operation);

#ifdef __cplusplus
}
#endif

#endif

