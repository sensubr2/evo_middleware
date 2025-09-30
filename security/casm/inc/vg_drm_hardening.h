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
*  Task/Module Name    :    SAC Initialisation and Configuration
*  File Name                  :    vg_drm_hardening.h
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
*  $Revision:     $$Author:     $$Date:    $
*
******************************************************************************/
#ifndef VG_DRM_HARDENING_INCLUDED
#define VG_DRM_HARDENING_INCLUDED

// vgc_drm_hardening header is needed as dependency on CDM 15 compiled version.
#include "vgc_drm_hardening.h"

/*Macros*/


/*Enums*/
typedef enum device_type {
    E_DEVICE_UNDEF = 0,
    E_DEVICE_HDCP,
    E_DEVICE_ANALOG,
    E_DEVICE_LAST
} DEVICE_TYPE;


/*Structures*/
typedef struct hdcp_device_caps
{
    BOOLEAN is_supported;
    BOOLEAN is_srm_supported;
    USHORT major;
    USHORT minor;
}HDCP_DEVICE_CAPS;

typedef struct drm_hdcp_info
{
    ULONG connection_status;
    ULONG srm_version;
    ULONG major;
    ULONG minor;
}DRM_HDCP_INFO;

typedef struct analog_device_caps
{
    BOOLEAN is_supported;
    BOOLEAN is_disable_supported;
    BOOLEAN is_cgms_supported;
    VGC_DRM_HARDENING_AnalogRestrictionNotify *restrictionCB;
}ANALOG_DEVICE_CAPS;

typedef struct viewing_device_caps
{
    DEVICE_TYPE device_type;
    union viewing_device {
        ANALOG_DEVICE_CAPS  analog_caps;
        HDCP_DEVICE_CAPS    hdcp_caps;
    } device;
}VIEWING_DEVICE_CAPS;


/*Function Prototypes*/
STATUS VGDRM_Support_Hardening_CreateWVViewingRestrictionObject(void);
STATUS VGDRM_Hardening_WV_SetViewingDeviceCaps(VIEWING_DEVICE_CAPS *device_caps);
STATUS VGDRM_Hardening_WV_SetHDCPStatus(DRM_HDCP_INFO *hdcp_info);
VGC_DRM_STATUS VGDRM_Support_Hardening_WV_SetHDCPStatus(void *payload);
VGC_DRM_STATUS VGDRM_Support_Hardening_SetViewingDeviceCaps(void *payload);

#endif /*VG_DRM_HARDENING_INCLUDED*/

