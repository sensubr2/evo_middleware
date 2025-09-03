/***************************************************************************
*     Copyright (c) 2004-2009, Broadcom Corporation
*     All Rights Reserved
*     Confidential Property of Broadcom Corporation
*
*  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
*  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
*  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
*
* $brcm_Workfile: hdifront_mem.c $
* $brcm_Revision: cnovak_NDS_HDI4_M3/1 $
* $brcm_Date: 4/28/09 1:56p $
*
* Module Description: HDI 4.0 RF Front End for DTTV
*
* Created: 04/19/2004 by LinCheng Wang
*
* Revision History:
*
* $brcm_Log: /HDI/Hdi_4/frontend/hdifront_mem.c $
* 
* cnovak_NDS_HDI4_M3/1   4/28/09 1:56p cnovak
* CSP226608: Add stub for memory frontend.
* 
***************************************************************************/

#include "type.h"
#include "xtype.h"
#include "hditype.h"
#include "hdiipstr.h"

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISendDataToDemuxXt(DEVICE_NO demux, UBYTE *data_buffer, ULONG size)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIFlushDemuxInputBufferXt(DEVICE_NO demux)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISetDemuxInputThresholdXt(DEVICE_NO demux, ULONG high_threshold, ULONG low_threshold)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIGetDemuxInputBufferSizeXt(DEVICE_NO demux, ULONG *size)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIGetVideoPTSXt(DEVICE_NO decoder, PTS *video_pts)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIGetAudioPTSXt(DEVICE_NO decoder, PTS *audeo_pts)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIGetVideoDecoderBufferSizeXt(DEVICE_NO decoder, ULONG *size)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIGetAudioDecoderBufferSizeXt(DEVICE_NO decoder, ULONG *size)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISetVideoDecoderThresholdXt(DEVICE_NO decoder, ULONG high_threshold, ULONG low_threshold)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISetAudioDecoderThresholdXt(DEVICE_NO decoder, ULONG high_threshold, ULONG low_threshold)
{
    return FEATURE_NOT_SUPPORTED;
}


