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
#define IS_STATUS_SET(status, field)    (status & (field))
#define SET_STATUS_BIT(status, field)   ((status) | (field))
#define VG_TARGET_SERVER_TYPE_DRMS        "DRMS"

/*enums*/
typedef enum vgds_object_type
{
    VGDS_OBJECT_TYPE_MAINTENANCE,
    VGDS_OBJECT_TYPE_SESSION,
    VGDS_OBJECT_TYPE_STATUS,
    VGDS_OBJECT_TYPE_MAX
}VGDS_OBJECT_TYPE;

/*Structures*/

void VGDRM_Support_ProcessDRMObject(void *payload);

BOOLEAN VGDRM_Support_IsDRMAStatusActive(void);
#endif /*VG_COMMON_INCLUDED*/
