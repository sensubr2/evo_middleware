/****************************************************************************
 *     Copyright (c) 2003-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdivideo_hdtv.c $
 * $brcm_Revision: NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/1 $
 * $brcm_Date: 10/12/11 11:04p $
 * $brcm_Revision: NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/1 $
 * $brcm_Date: 10/12/11 11:04p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/video/hdivideo_hdtv.c $
 * 
 * NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/1   10/12/11 11:04p ksk
 * CSP463699: Check Video optional feature.
 * 
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/1   5/4/09 2:59p agadre
 * CSP227800: Updated with stubs of unsupported functions
 * HDISetAntiTapingParams, HDIPreventTaping.
 * 
 * cnovak_NDS_HDI4_M3/7   4/28/09 11:00a cnovak
 * CSP226608: Add additional video related stub functions. Not all of
 * these are HDTV related -- we can move them if they get implemented.
 * 
 * cnovak_NDS_HDI4_M3/6   3/24/09 2:33p cnovak
 * CSP207421: Removed old code and header files. When these functions are
 * needed, they will have to be implemented from scratch.
 * 
 * cnovak_NDS_HDI4_M3/5   9/25/08 3:03p cnovak
 * CSP179514: Update deprecated function names.
 * 
 * cnovak_NDS_HDI4_M3/4   9/19/08 1:09p cnovak
 * CSP179514: Fix build warnings.
 * 
 * cnovak_NDS_HDI4_M3/3   9/11/08 12:13p cnovak
 * CSP179961: Remove balgraphic.h
 * 
 * cnovak_NDS_HDI4_M3/2   9/9/08 10:04a cnovak
 * CSP179514: Clear compiler warnings until this module can be ported.
 * 
 * cnovak_NDS_HDI4_M3/1   8/21/08 2:51p cnovak
 * CSP179514:
 * 
 ***************************************************************************/

#include "type.h"
#include "hditype.h"
#include "hdivideo.h"

#include "bstd.h"              /* standard types */
#include "bkni.h"

#include "bspcfg.h"         /* Platform specific defines */

BDBG_MODULE(hdivideo);

/****************************************************************************
    Macros, Defines and Enums
****************************************************************************/

/****************************************************************************
    HDIVIDEO Object Context
****************************************************************************/

/****************************************************************************
    Global Variables
****************************************************************************/

/****************************************************************************
    Reserve an AV output port for use
****************************************************************************/
HDI_STATUS 
HDIReserveHDPortXt(DEVICE_NO decoder, AV_PORT port, BOOLEAN reserve)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
    Set the HD resolution on a display port
****************************************************************************/
HDI_STATUS 
HDISetHDResolutionXt(DEVICE_NO decoder, AV_PORT port, HD_RESOLUTION * resolution, VIDEO_SCAN_MODE scan_mode)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
    Set the Aspect Ratio for a given port
****************************************************************************/
HDI_STATUS 
HDISetHDTVAspectRatioXt(DEVICE_NO decoder, AV_PORT port, ASPECT_RATIOS ratio)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}


/******************************************************************************
    Allows the CORE to control aspect ratio correction
******************************************************************************/
HDI_STATUS 
HDIEnableHDLetterPillarboxXt(DEVICE_NO decoder, AV_PORT port, BOOLEAN letterbox_mode, BOOLEAN pillarbox_mode)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
    Return the HD video status
****************************************************************************/
HDI_STATUS 
HDIGetHDVideoStatusXt (DEVICE_NO decoder, AV_PORT port, HD_RESOLUTION * resolution, 
    ASPECT_RATIOS * aspect_ratio, VIDEO_SCAN_MODE * scan_mode)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIGetEEDIDBlockXt(DEVICE_NO decoder, AV_PORT port, USHORT block_number)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
    Set the constrained image size
****************************************************************************/
HDI_STATUS 
HDISetHDConstrainedImageSize(USHORT horizontal, USHORT vertical)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
    HDI HDCP FUNCTIONS
****************************************************************************/
/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIEnableHDCPXt(DEVICE_NO decoder, AV_PORT port)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIDisableHDCPXt(DEVICE_NO decoder, AV_PORT port)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
    xmit_state is the HDCP Transmitter Link State (figure 2-5 of HDCP 1.1 spec)
****************************************************************************/
HDI_STATUS
HDIGetHDCPStatusXt (DEVICE_NO decoder, AV_PORT port, HDCP_STATE *xmit_state, USHORT *bstatus, BOOLEAN *copy_protected)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDISendSRMList(void *srm, ULONG size)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIConstrainHDImageSizeXt(DEVICE_NO decoder, AV_PORT port, BOOLEAN constrain)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIMoveHDOutputVideoWindowXt(DEVICE_NO decoder, AV_PORT port, USHORT x, USHORT y, USHORT width, USHORT height, USHORT steps)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIEnableHDIOVideoWindowsXt(DEVICE_NO decoder, AV_PORT port, BOOLEAN input_enable, BOOLEAN output_enable)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISetHDOutputVideoWindowXt(DEVICE_NO decoder, AV_PORT port, USHORT x, USHORT y, USHORT width, USHORT height)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISetHDInputVideoWindowXt(DEVICE_NO decoder, AV_PORT port, USHORT pan_horz, USHORT pan_vert, USHORT width, USHORT height)
{
    BSPCFG_FEATURE_CHECK(HDOutput);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

