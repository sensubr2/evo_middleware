
/***************************************************************************
 *  Copyright (c) 2004-2008, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile:
 *  $brcm_Revision:
 *  $brcm_Date:
 *
 *  Module Description:
 *
 *  Revision History:
 *
 *  $brcm_Log:
 * 
 * 
 ***************************************************************************/


#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hx_vcr.h"
#include "xtvtypes.h"
#include "ucos.h"			/* OSPostToCore */

/* Audio includes */

#include "brap.h"
#include "brap_img.h"
#include "brap.h"
#include "brap_dspchn.h"
#include "brap_op.h"

#include "bxvd.h"
#include "bxpt.h"
#include "bgio.h"
#include "burt.h"

/* HSM includes */
#include "bxpt.h"
/*#include "bhsm_keyladder.h"*/
#include "bhsm_datatypes.h"

/* From Aegis */
#include "bsp_s_commands.h"
#include "bsp_s_keycommon.h"




#include "bhsm_datatypes.h"
#include "bhsm_priv.h"
#include "bhsm.h"

/* For locks */
#include "brcm_lock.h"


#define BRCM_XTV_LITE_MAX_SYSTEM_THROUGHPUT_BIT_RATE_PER_SECOND_C   80000000
/* uaiod uses 0, still uses 1, so lets use 2 */
#define VCR_PLAYBACK_CHANNEL_NUMBER	2

void BCMVcrInit_priv();

BERR_Code BCMVcr_OpenRecordXt(XCONNECTION xconnection, UBYTE *path, 
	FILE_OPEN_MODE mode, TAG *tag_p);
BERR_Code BCMVcr_StartRecordXt(TAG handle);
BERR_Code BCMVcr_StopRecordXt(TAG handle);

BERR_Code BCMVcr_OpenPlayXt(XCONNECTION xconnection, UBYTE *path_p, TAG *tag_p);
BERR_Code BCMVcr_StartPlayXt(TAG handle);
BERR_Code BCMVcr_StopPlayXt(TAG handle);

BERR_Code BCMVcr_SetPlaySpeedXt(TAG handle, LONG speed);
BERR_Code BCMVcr_SetPlayPositionXt(TAG handle, OFFSET_TYPE offset_type, LONG offset);
BERR_Code BCMVcr_GetPlayPositionXt(TAG handle, ULONG *offset_p);
BERR_Code BCMVcr_GetFileDurationXt(TAG handle, ULONG *offset_p);

BERR_Code BCMVcr_CloseFileXt(TAG handle);

BRAP_ChannelHandle  GetBRAP_Channel(uint32_t uIndex, int f_secondary);
BRAP_Handle GetBRAP(void);
BXVD_Handle GetBXVD(uint32_t uIndex);
BXVD_ChannelHandle GetBXVD_Channel( uint32_t id );

void BCMEndOfDiskFile(XCONNECTION Xconn);
void BCMBeginOfDiskFile(XCONNECTION Xconn);
void BCMVcrTimerExpired(uint32_t Bitmap);
void BCMVcrDecoderIsActive();
void BCMVcrEndOfDecoderDataDetected();
void BCMVcrCreateDecoderLocks();
BrcmLock_State_ht * BCMVcrGetVideoDecoderLock();
BrcmLock_State_ht * BCMVcrGetAudioDecoderLock();


BERR_Code BCMVcr_SavePmtData
(
	XCONNECTION 	xconnection, 
	USHORT 			data_length, 
	UBYTE 			*pPmtData
);
