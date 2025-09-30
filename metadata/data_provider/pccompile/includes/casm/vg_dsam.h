/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :    Generic DRM Interface
*  Task/Module Name    :    DSAM Object related functions
*  File Name                  :    vg_dsam.h
*  Author                      :    Ramesh Arsam
*  Originated                 :
*
*  Description                :    This file contains the DSAM support functions
*                                  :    
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:     $$Author:     $$Date:    $
*
******************************************************************************/
#ifndef VG_DSAM_INCLUDED
#define VG_DSAM_INCLUDED

/*Macros*/

/*Enums*/

/*Structures*/
typedef struct dsam_object
{
    uint32_t handle;
}DSAM_OBJECT;

typedef struct activation_sac_status
{
    uint32_t sac_status;
    uint32_t sac_error;
    uint32_t sac_extended_error;
}ACTIVATION_SAC_STATUS;

void VGDRM_Support_InitActivationObject(void);
STATUS VGDRM_Support_DestroyActivationObj(void);
void VGDRM_Support_ResetActivationObjectInfo(void);
void VGDRM_Support_ProcessActivationObj(void *payload);
void VGDRM_Support_DsamSetSGWAddress(void);
STATUS VGDRM_Support_GetActivationStatus(VGDRM_DRMA_STATUS *p_app_status);
#endif /*VG_DSAM_INCLUDED*/

