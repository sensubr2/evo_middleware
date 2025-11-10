/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :    DRM Hardening Interfaces for Widevne CDM15 specific
*  Task/Module Name         :    VGDRM HARDENING for WVCDM ver.15
*  File Name                :    vg_drm_hardening.c
*  Author                   :    Dhinakaran Kishorekumar
*  Originated               :
*
*  Description                :    This file contains the VGDRM Support (VGDS) functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:    $$Author:     $$Date:     $
*
******************************************************************************/

/* General includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* API includes */
#include "apicagen.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "_n3t008.h"
#include "netutils.h"
#include "vgc_drm.h"
#include "vgc_drm_hardening.h"
#include "vgc_drm_status.h"
#include "xt_t048.h"


/* Intramodule includes */
#include "ca_core.h"
#include "vg_common.h"
#include "vg_drm_hardening.h"
#include "casm_ev.h"
#include "cautil.h"

/* Generic */
#define IS_VALID(obj_handle) (obj_handle == 0)?FALSE:TRUE


/* Global variable declarations */

/*static variables*/
static VGC_DRM_HANDLE wv_viewing_restriction_obj;
static VIEWING_DEVICE_CAPS f_hdcp_caps,f_analog_caps;
static bool setHdcpCaps_pending,setAnalogCaps_pending;


/*Function declarations */


/*******************************************************************************
*                            Static Functions                                  *
*******************************************************************************/

STATUS VGDRM_Support_Hardening_CreateWVViewingRestrictionObject(void)
{
    VGC_DRM_STATUS drm_status = VGC_DRM_STATUS_FAIL;
    STATUS status = OK;

    drm_status = VGC_DRM_HARDENING_CreateObject (&wv_viewing_restriction_obj);
    if(drm_status != VGC_DRM_STATUS_OK)
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_Hardening_CreateWVViewingRestrictionObject",
                  "status = 0x%x", drm_status));
    }

    drm_status = VGC_DRM_HARDENING_SetService(wv_viewing_restriction_obj, VGC_DRM_HRDN_SERVICE_WIDEVINE);
    if(drm_status != VGC_DRM_STATUS_OK)
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_Hardening_CreateWVViewingRestrictionObject",
                  "status = 0x%x", drm_status));
    }

    drm_status = VGC_DRM_HARDENING_PrepareService(wv_viewing_restriction_obj);
    if(drm_status != VGC_DRM_STATUS_OK)
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_Hardening_CreateWVViewingRestrictionObject",
                  "status = 0x%x", drm_status));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Hardening_WV_SetViewingDeviceCaps
 *  Description   : 
 *                  
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
STATUS VGDRM_Hardening_WV_SetViewingDeviceCaps(VIEWING_DEVICE_CAPS *device_caps)
{
    STATUS status = OK;
#ifdef ENABLE_DRM_SUPPORT
    if(device_caps != NULL)
    {
        status = (STATUS)SendCasmEvent(CA_EV_VG_DRM_HRDNG_WV_VIEWRESTRICT_DEVICE_CAPS, device_caps, sizeof(VIEWING_DEVICE_CAPS));
        if(status != OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Hardening_WV_SetViewingDeviceCaps",
                    "Sending VGDRM_Hardening_WV_SetViewingDeviceCaps failed"));
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Hardening_WV_SetViewingDeviceCaps", "device_caps Info is not available"));
    }
#endif /* ENABLE_DRM_SUPPORT */
    return status;
}

VGC_DRM_STATUS VGDRM_Support_Hardening_SetViewingDeviceCaps(void *payload)
{
    VGC_DRM_STATUS drm_status = VGC_DRM_STATUS_FAIL;
    uint32_t capability_flags = 0;
    VIEWING_DEVICE_CAPS *device_caps = (VIEWING_DEVICE_CAPS *) payload;

    if(!IS_VALID(wv_viewing_restriction_obj))
    {
        if (device_caps->device_type == E_DEVICE_HDCP)
        {
            memcpy(&f_hdcp_caps,device_caps,sizeof(VIEWING_DEVICE_CAPS));
            setHdcpCaps_pending = TRUE;
        }
        else if (device_caps->device_type == E_DEVICE_ANALOG)
        {
            memcpy(&f_analog_caps,device_caps,sizeof(VIEWING_DEVICE_CAPS));
            setAnalogCaps_pending = TRUE;
        }
    }
    else if(device_caps->device_type == E_DEVICE_HDCP)
    {
        if(device_caps->device.hdcp_caps.is_supported)
            capability_flags |= VGC_DRM_HDCP_CAPABILITY_SUPPORT_OUTPUT;
        else
            capability_flags |= VGC_DRM_HDCP_CAPABILITY_NO_OUTPUT;

        if(device_caps->device.hdcp_caps.is_srm_supported)
            capability_flags |= VGC_DRM_HDCP_CAPABILITY_SUPPORT_SRM;

        drm_status = VGC_DRM_HARDENING_SetHdcpCapability(wv_viewing_restriction_obj,
                                                       capability_flags,
                                                       device_caps->device.hdcp_caps.major,
                                                       device_caps->device.hdcp_caps.major);
        if(drm_status != VGC_DRM_STATUS_OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_Hardening_SetViewingDeviceCaps",
                      "Set HDCP caps failed. status = 0x%x", drm_status));
        }
    }
    else if(device_caps->device_type == E_DEVICE_ANALOG)
    {
        if(device_caps->device.analog_caps.is_supported)
            capability_flags |= VGC_DRM_ANALOG_CAPABILITY_SUPPORT_OUTPUT;
        else
            capability_flags |= VGC_DRM_ANALOG_CAPABILITY_NO_OUTPUT;

        if(device_caps->device.analog_caps.is_cgms_supported)
            capability_flags |= VGC_DRM_ANALOG_CAPABILITY_SUPPORT_CGMSA;

        if(device_caps->device.analog_caps.is_disable_supported)
            capability_flags |= VGC_DRM_ANALOG_CAPABILITY_CAN_DISABLE_OUTPUT;

        drm_status = VGC_DRM_HARDENING_SetAnalogCapability(wv_viewing_restriction_obj,
                                                       capability_flags);
        if(drm_status != VGC_DRM_STATUS_OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_Hardening_SetViewingDeviceCaps",
                      "Set Analog caps failed. status = 0x%x", drm_status));
        }

        drm_status = VGC_DRM_HARDENING_SetAnalogRestrictionNotify (wv_viewing_restriction_obj,
                                                            device_caps->device.analog_caps.restrictionCB);
        if(drm_status != VGC_DRM_STATUS_OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_Hardening_SetViewingDeviceCaps",
                      "Set Analog caps failed. status = 0x%x", drm_status));
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_Hardening_SetViewingDeviceCaps",
                  "Unkown device. status = 0x%x", drm_status));
    }

    return drm_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Hardening_WV_SetHDCPStatus
 *  Description   :
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS VGDRM_Hardening_WV_SetHDCPStatus(DRM_HDCP_INFO *hdcp_info)
{
    STATUS status = OK;
#ifdef ENABLE_DRM_SUPPORT
    if(hdcp_info != NULL)
    {
        status = (STATUS)SendCasmEvent(CA_EV_VG_DRM_HRDNG_WV_VIEWRESTRICT_HDCP_STATUS, hdcp_info, sizeof(DRM_HDCP_INFO));
        if(status != OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Hardening_WV_SetHDCPStatus",
                    "Sending VGDRM_Hardening_WV_SetHDCPStatus failed"));
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Hardening_WV_SetHDCPStatus", "hdcp_status Info is not available"));
    }
#endif /* ENABLE_DRM_SUPPORT */
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_Hardening_SetHDCPStatus
 *  Description   :
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
VGC_DRM_STATUS VGDRM_Support_Hardening_SetHDCPStatus(void *payload)
{
    VGC_DRM_STATUS drm_status = VGC_DRM_STATUS_OK;
    DRM_HDCP_INFO *hdcp_device = (DRM_HDCP_INFO *) payload;

    if(setHdcpCaps_pending == TRUE)
    {
        drm_status = VGDRM_Support_Hardening_SetViewingDeviceCaps(&f_hdcp_caps);
        if(drm_status == VGC_DRM_STATUS_OK)
        {
            setHdcpCaps_pending = FALSE;
        }
    }

    if(setAnalogCaps_pending == TRUE)
    {
        drm_status = VGDRM_Support_Hardening_SetViewingDeviceCaps(&f_analog_caps);
        if(drm_status == VGC_DRM_STATUS_OK)
        {
            setAnalogCaps_pending = FALSE;
        }
    }

    if((drm_status == VGC_DRM_STATUS_OK) && (IS_VALID(wv_viewing_restriction_obj)))
    {
        drm_status = VGC_DRM_HARDENING_SetHdcpStatus (wv_viewing_restriction_obj,
                                                   hdcp_device->connection_status,
                                                   hdcp_device->major,
                                                   hdcp_device->minor,
                                                   hdcp_device->srm_version);
        if(drm_status != VGC_DRM_STATUS_OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Hardening_SetHDCPStatus",
                      "status = 0x%x", drm_status));
        }
    }
    return drm_status;
}

