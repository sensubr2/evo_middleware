/****************************************************************************
 *  Copyright (c) 2005-2011, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: hdiaudio_impl.h $
 *  $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1 $
 *  $brcm_Date: 10/13/11 1:17a $
 *
 *  Module Description:
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/audio/hdiaudio_impl.h $
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   10/13/11 1:17a ksk
 * CSP463699: Check Audio optional feature.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   4/17/10 3:17a ksk
 * CSP308693: To notify if audio decoder is started
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3/6   11/12/09 4:10p cnovak
 * CSP260629: Fix syntax error.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3/5   11/12/09 3:55p cnovak
 * CSP260629: Add BCMAUDIO_VideoIsRunning.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3/4   10/15/09 1:58p cnovak
 * CSP263370: Remove unnecessary includes. Remove BCMAUDIO_AddRfmOutput --
 * the RFM driver is now subordinate to the audio driver.
 * 
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/6   6/4/09 11:26a agadre
 * CSP234076: Change logic so that audio decoder handle is not exported.
 * Instead the audio driver will add the audio to the RFM output.
 * 
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/5   6/3/09 10:53a agadre
 * CSP234076: Add declaration for BCMAUDIO_GetAudioDecoderConnector.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3/1   4/29/09 3:55p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/3   9/9/08 12:00p agadre
 * CSP175308: Fix compile problem with the xconnection define.
 * 
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/2   9/3/08 12:41p agadre
 * CSP179518: Update function prototypes.
 * 
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/1   8/28/08 3:33p agadre
 * CSP179518: Clean up.
 * 
 * 97454_NDS_HDI4_Integration/agadre_97454_NDS_HDI4/1   3/28/08 9:24a agadre
 * CSP155395: Add functions declarations to export raptor handles. Needed
 * by XTV.
 * 
 * HDI97401_Integration/cnovak_97401_NDS_HDI42/4   1/18/07 2:45p cnovak
 * Remove unused functions.
 * 
 * HDI97401_Integration/97401_NDS_HDI42_Integration/fcwu_97401_NDS_HDI42/2   8/18/06 10:24a fcwu
 * Add a new qurry function for HDISetConsumerPidsXt
 * 
 * HDI97401_Integration/97401_NDS_HDI42_Integration/fcwu_97401_NDS_HDI42/1   7/14/06 3:01p fcwu
 * Add two APIs for other modules
 * 
 * HDI97401_Integration/cnovak_97401_NDS_HDI42/1   6/15/06 8:36a cnovak
 * Consistent names for public functions. Add hdiaudio_SetOperatingMode.
 * 
 ***************************************************************************/

#ifndef _HDI_AUDIO_IMPLEMENTATION_
#define _HDI_AUDIO_IMPLEMENTATION_

#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"

/****************************************************************************
****************************************************************************/
HDI_STATUS	AUDIO_Init(void);

/****************************************************************************
****************************************************************************/
HDI_STATUS	AUDIO_SetOperatingMode(OPERATING_MODES mode);

/****************************************************************************
****************************************************************************/
HDI_STATUS	AUDIO_DisableDecoder(DEVICE_NO decoder);

/****************************************************************************
****************************************************************************/
HDI_STATUS	AUDIO_EnableDecoder(XCONNECTION xconn, DEVICE_NO decoder);

/****************************************************************************
****************************************************************************/
HDI_STATUS	AUDIO_VideoIsRunning(BOOLEAN bRunning);

/****************************************************************************
****************************************************************************/
bool	AUDIO_IsDecoderStarted(void);

/****************************************************************************
****************************************************************************/
HDI_STATUS	AUDIO_GenerateTone(UBYTE duration);


#endif /* !defined( _HDI_AUDIO_IMPLEMENTATION_ ) */



