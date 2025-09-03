/****************************************************************************
 *  Copyright (c) 2007-2010, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: hdiscart_impl.h $
 *  $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1 $
 *  $brcm_Date: 5/7/10 1:59p $
 *
 *  Module Description:
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/video/hdiscart_impl.h $
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   5/7/10 1:59p ksk
 * CSP313314: Moving RGB/YC enable from hdivideo to hdiscart
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/4   10/15/09 1:53p cnovak
 * CSP263370: Add function that allow the audio driver to configure the
 * correct audio connection in the RFM. Add a function for mute control.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/3   4/29/09 3:57p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/M3_NDS_HDI4/1   1/23/09 2:24p agadre
 * CSP196177: Add support for SCART/Rfm in the HDI4 drivers using the
 * NEXUS Rfn module.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   8/27/08 6:36p cnovak
 * CSP179514: Change names for consistency.
 * 
 * cnovak_97454_NDS_HDI4/3   11/15/07 4:16p cnovak
 * CSP141270: Add BCMRfmSetVideoStandard.
 * 
 * cnovak_97454_NDS_HDI4/2   11/2/07 2:37p cnovak
 * CSP115844: Add BCMRfmAudioSetLevel.
 * 
 * cnovak_97454_NDS_HDI4/1   10/26/07 1:32p cnovak
 * CSP115844: Initial Revision
 * 
 ***************************************************************************/

#ifndef _HDI_SCART_IMPLEMENTATION_
#define _HDI_SCART_IMPLEMENTATION_

#include "hditype.h"    /* HDI_STATUS */

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMSCART_Init(void);

/****************************************************************************
    Attach RFM's "Nexus Audio Connector" to the supplied audio input
****************************************************************************/
HDI_STATUS 
BCMSCART_AddAudioInput(NEXUS_AudioInput audioInput);

/****************************************************************************
    Remove RFM's "Nexus Audio Connector" to the supplied audio input
****************************************************************************/
HDI_STATUS 
BCMSCART_RemoveAudioInput(NEXUS_AudioInput audioInput);

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMSCART_SetAudioMute(BOOLEAN mute);

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMSCART_EnableVideo(BOOLEAN bEnable);


#endif /* _HDI_SCART_IMPLEMENTATION_ */


