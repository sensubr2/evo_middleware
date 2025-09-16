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
*  Project Name             :    Generic VG Session and VG DRM Interface
*  Task/Module Name    :    SAC Initialisation and Configuration
*  File Name                  :    vg_common.h
*  Author                      :    Ramesh Arsam
*  Originated                 :
*
*  Description                :    This file contains the CASM configuration
*                                  :    functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:     $$Author:     $$Date:     $
*
******************************************************************************/
#ifndef VG_COMMON_INCLUDED
#define VG_COMMON_INCLUDED

/*Macros*/

/*enums*/
typedef enum vg_drm_object_type
{
    VG_DRM_OBJECT_TYPE_MAINTENANCE,
    VG_DRM_OBJECT_TYPE_SESSION,
    VG_DRM_OBJECT_TYPE_CREDENTIAL,
    VG_DRM_OBJECT_TYPE_LICENSE,
    VG_DRM_OBJECT_TYPE_CONTENT,
    VG_DRM_OBJECT_TYPE_MAX
}VG_DRM_OBJECT_TYPE;

/*Structures*/

void VGDRM_Initialise(void);
void VGDRM_ActionCreateSAC(void);
void VGDRM_ActionDestroySAC(void);
void VGDRM_InitialiseSAC(void);
void VGDRM_ProcessDRMObject(void *payload);
void VGDRM_GetSACStatus(VGDRM_SAC_STATUS_INFO *sgw_sac_info);
#endif /*VG_COMMON_INCLUDED*/

