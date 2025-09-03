/****************************************************************************
 *  Copyright (c) 2005-2011, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: hdivideo_impl.h $
 *  $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1 $
 *  $brcm_Date: 12/7/11 10:49p $
 *  $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1 $
 *  $brcm_Date: 12/7/11 10:49p $
 *
 *  Module Description:
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/video/hdivideo_impl.h $
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   12/7/11 10:49p ksk
 * CSP478984: VBI is newly implemented.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/3   5/7/10 1:58p ksk
 * CSP313314: Moving RGB/YC enable from hdivideo to hdiscart
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/2   5/6/10 8:01p ksk
 * CSP313314: Adding BCMVIDEO_EnableScartRGB() and
 * BCMVIDEO_EnableScartYC()
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   4/17/10 3:17a ksk
 * CSP308693: To notify if videodcoder is started
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/7   4/29/09 3:58p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/6   9/25/08 3:03p cnovak
 * CSP179514: Remove deprecated function names.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/M3_NDS_HDI4/3   9/19/08 12:39p agadre
 * CSP175308: Code cleanup.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/M3_NDS_HDI4/2   9/18/08 3:30p agadre
 * CSP175308: Add function declarations.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/M3_NDS_HDI4/1   9/15/08 1:03p agadre
 * CSP175308: Code cleanup
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/4   9/3/08 1:22p cnovak
 * CSP179517: Remove hdivideo_IsVideoPlaneEnable
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/3   9/2/08 1:14p cnovak
 * CSP179514: Add calls to enable/disable the video decoder. Generic HDI
 * calls have been moved to hdidemux. Move the namespace around on more
 * local functions.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/2   8/27/08 6:38p cnovak
 * CSP179514: Change names for consistency.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   8/19/08 3:10p cnovak
 * CSP179514: Change HDIVideoInit to BCMVideoInit.
 *
 * 97454_NDS_HDI4_Integration/agadre_97454_NDS_HDI4/1   3/28/08 10:28a agadre
 * CSP155395: Add prototype to export the video handle.
 *
 * cnovak_97454_NDS_HDI4/2   9/23/07 4:52p cnovak
 * CSP114980: Check point. Initial development.
 *
 * cnovak_97454_NDS_HDI4/1   9/17/07 3:35p cnovak
 * CSP114793:
 *
 ***************************************************************************/

#ifndef _HDI_VIDEO_IMPLEMENTATION_
#define _HDI_VIDEO_IMPLEMENTATION_

#include "type.h"        /* DEVICE_NO */
#include "hditype.h"    /* HDI_STATUS */
#include "xtvtypes.h"    /* XCONNECTION */

#include "hdivideo.h"

typedef enum WssBitMaskMode
{
    WssBitMaskMode_Arc = 0,
    WssBitMaskMode_Film,
    WssBitMaskMode_Color,
    WssBitMaskMode_Helper,
    WssBitMaskMode_Sutintx,
    WssBitMaskMode_SutMode,
    WssBitMaskMode_SoundMode,
    WssBitMaskMode_Copy
} WssBitMaskMode;

typedef enum CgmsBitMaskMode
{
    CgmsBitMaskMode_Arc = 0,/*01:00 RATIO (WORD0) Aspect-ratio information: 0 = AR_4_3_VIDEO, Aspect ratio 4:3 video signal. 1 = AR_16_9_VIDEO, Aspect ratio 16:9 video signal.
                                    2 = AR_4_3_LETTERBOX, Aspect ratio 4:3 letterbox signal. 3 = reserved*/
    CgmsBitMaskMode_Format, /*05:02 FORMAT (WORD1) WORD2 format: 0 = CGMS_A, CGMS-A information. 15 = NO_CGMS_A, No information.*/
    CgmsBitMaskMode_Copy1, /*07:06 CGMS (WORD2 part1) CGMS: 0 = NO_CONDITION, Copy enable with no condition.  1 = ONE_GENERATION, Copy enabled only for one generation.
                                2 = reserved, 3 = PROHIBITED, Copy prohibited.*/
    CgmsBitMaskMode_Copy2,/*9:8 COPY_CONTROL (WORD2 part2) Copy control: 0 = NO_CONDITION, Copy valid with no condition.  1 = FALSE_SYNC_PLUS2, False sync pulse plus two lines of opposite burst insertion.
                                2 = FALSE_SYNC, False sync pulse applied. 3 = FALSE_SYNC_PLUS4, False sync pulse plus four lines of opposite burst insertion.*/
    CgmsBitMaskMode_Max
} CgmsBitMaskMode;



/****************************************************************************
****************************************************************************/
HDI_STATUS    VIDEO_Init(void);

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMVIDEO_IsValidAVDevice(DEVICE_NO decoder);

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMVIDEO_IsEnabledAVDevice(DEVICE_NO decoder);

/****************************************************************************
****************************************************************************/
bool VIDEO_IsDecoderStarted(DEVICE_NO decoder);

/****************************************************************************
    Allow control of the STB operating mode
****************************************************************************/
HDI_STATUS
BCMVIDEO_SetOperatingMode(OPERATING_MODES mode);

/****************************************************************************
    Match the video decoder with an xconnection and mark it as enabled.
    NOTE: The decoder number is ordinal and zero-based. We can use
    it as an array index
****************************************************************************/
HDI_STATUS
VIDEO_EnableDecoder(XCONNECTION xconn, DEVICE_NO decoder);

/****************************************************************************
    Disable the video decoder
****************************************************************************/
HDI_STATUS
VIDEO_DisableDecoder(DEVICE_NO decoder);

/****************************************************************************
    Teletext data callback.
****************************************************************************/
void
BCMVIDEO_TeletextData_Callback(void *context, int param);
/****************************************************************************
    return true is teletext is enabled.
****************************************************************************/
BOOLEAN BCMVIDEO_IsTeletextEnabled();

/****************************************************************************
    Initialize VBI stuff
****************************************************************************/
void BCMVIDEO_Vbi_Init();

/****************************************************************************
    Enable/disable the anti-taping mechanism
****************************************************************************/
HDI_STATUS
BCMVIDEO_Vbi_PreventTaping(BOOLEAN taping_prevented);

/****************************************************************************
    Set anti taping parameters.
****************************************************************************/
HDI_STATUS
BCMVIDEO_Vbi_SetAntiTapingParams(ANTI_TAPING_PARAMS * anti_taping_p);

/******************************************************************************

******************************************************************************/
HDI_STATUS
BCMVIDEO_Vbi_SetWssData(WssBitMaskMode mode, uint8_t data);

/******************************************************************************

******************************************************************************/
HDI_STATUS
BCMVIDEO_Vbi_WssEnable(WssBitMaskMode mode, bool enable);


/****************************************************************************
    Set the CGMS data based on the CGMS type
****************************************************************************/
HDI_STATUS
BCMVIDEO_Vbi_SetCgmsData(CgmsBitMaskMode mode,  uint8_t data);

/******************************************************************************

******************************************************************************/
HDI_STATUS
BCMVIDEO_Vbi_CgmsEnable(bool enable);


/****************************************************************************
    Get the CGMS type supported based on the display NTSC/PAL
****************************************************************************/
bool
BCMVIDEO_Vbi_IsCgmsWithWss(NEXUS_VideoFormat format);


#endif /* !defined( _HDI_VIDEO_IMPLEMENTATION_ ) */

