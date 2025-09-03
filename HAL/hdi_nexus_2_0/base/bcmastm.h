/****************************************************************************
 *     Copyright (c) 2003-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: bcmastm.h $
 * $brcm_Revision: M3_NDS_HDI4/1 $
 * $brcm_Date: 8/11/09 11:20a $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/base/bcmastm.h $
 * 
 * M3_NDS_HDI4/1   8/11/09 11:20a agadre
 * CSP246185: Add ASTM entry functions.
 * 
 ***************************************************************************/
#ifndef _BCMASTM_H_
#define _BCMASTM_H_

/* NDS include files */
#include "hditype.h"
#include "xtvtypes.h"

#include "bstd.h"
#include "type.h"
#include "nexus_simple_stc_channel.h"

typedef enum BCMAstm_DecoderControl
{
    BCMAstm_DecoderControl_None,
    BCMAstm_DecoderControl_Audio,
     BCMAstm_DecoderControl_Video,
     BCMAstm_DecoderControl_Force,
} BCMAstm_DecoderControl;

HDI_STATUS BCMASTM_Init();
HDI_STATUS BCMASTM_Open();
HDI_STATUS BCMASTM_SetStcChannel(NEXUS_SimpleStcChannelHandle stcChannel);
HDI_STATUS BCMASTM_Start(BCMAstm_DecoderControl decoderControl);
HDI_STATUS BCMASTM_Stop(BCMAstm_DecoderControl decoderControl);

#endif

