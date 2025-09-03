/***************************************************************************
*     Copyright (c) 2004-2009, Broadcom Corporation
*     All Rights Reserved
*     Confidential Property of Broadcom Corporation
*
*  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
*  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
*  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
*
* $brcm_Workfile: hdifront_dttv.c $
* $brcm_Revision: 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/2 $
* $brcm_Date: 4/29/09 3:56p $
*
* Module Description: HDI 4.0 RF Front End for DTTV
*
* Created: 04/19/2004 by LinCheng Wang
*
* Revision History:
*
* $brcm_Log: /HDI/Hdi_4/frontend/hdifront_dttv.c $
* 
* 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/2   4/29/09 3:56p cnovak
* CSP226228: Move towards a standard naming convention for our functions.
* 
* 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   8/27/08 6:31p cnovak
* CSP179515: Change names in hopes of some consistency.
* 
* cnovak_97454_NDS_HDI4/3   9/27/07 2:42p cnovak
* CSP115844: Add stubs for remaining HDIDTTV functions.
* 
* cnovak_97454_NDS_HDI4/2   9/20/07 12:48p cnovak
* CSP114980: HDI 4 implementation
* 
* cnovak_97454_NDS_HDI4/1   9/17/07 5:59p cnovak
* CSP114793:
* 
***************************************************************************/

#include "ucos.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdifront_impl.h"

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMFRONT_Dttv_Init(int *num_dttv_frontends)
{
    *num_dttv_frontends = 0;
    return OK;
}

HDI_STATUS 
BCMFRONT_Dttv_FrontEndReport(void)
{
    return OK;
}

/************************************************************************
 ***********************************************************************/
BOOLEAN 
BCMFRONT_Dttv_IsDeviceValid(DEVICE_NO device_no)
{
    return FALSE;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMFRONT_Dttv_GetRfSignalStrengthXt(DEVICE_NO device_no, UBYTE *signal_strength_p)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMFRONT_Dttv_GetSignalBERXt(DEVICE_NO device_no, ULONG *error_count_p, ULONG *count_window_p)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMFRONT_Dttv_ActivateRfFrontEndXt(XCONNECTION xconnection, DEVICE_NO device_no)
{
    return HARDWARE_RESTRICTION;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMFRONT_Dttv_DeactivateRfFrontEndXt(XCONNECTION xconnection, DEVICE_NO device_no)
{
    return HARDWARE_RESTRICTION;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMFRONT_Dttv_RequestDigitalLockXt(DEVICE_NO device_no, ATSC_TUNE_REQUEST *pATSCReq)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMFRONT_Dttv_SelectLnbPolarisationControlXt(DEVICE_NO device_no, POLARISATION_MODES mode)
{
    return HARDWARE_RESTRICTION;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMFRONT_Dttv_SetLnbPolarisationXt(DEVICE_NO device_no, POLARISATION signal_polarisation)
{
    return HARDWARE_RESTRICTION;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMFRONT_Dttv_ActivateLnb22KHzToneXt(DEVICE_NO device_no, BOOLEAN state)
{
    return HARDWARE_RESTRICTION;
}

/****************************************************************************
    These are DTTV-specific; they don't route through our top-level 
    hdifront.c
****************************************************************************/

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIDTTVRequestDigitalLockXt(DEVICE_NO device_no, ATSC_TUNE_REQUEST *pATSCReq)
{
    return HARDWARE_RESTRICTION;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIRequestDTTVLockXt(DEVICE_NO device_no, DTTV_MODULATION_PARAMS *modulation_p)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIRequestDTTVStatusXt(DEVICE_NO device_no, DTTV_LOCK_STATUS *dttv_status_p, DTTV_MODULATION_PARAMS *dttv_params_p)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIGetDTTVInfoXt(DEVICE_NO device_no, DTTV_INFO *dttv_info_p)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIGetDTTVAFCOffsetXt(DEVICE_NO device_no, LONG *dttv_offset_p)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISetDTTVHierarchyStreamXt(DEVICE_NO device_no, DTTV_HIERARCHY_STREAM selected_stream)
{
    return FEATURE_NOT_SUPPORTED;
}

