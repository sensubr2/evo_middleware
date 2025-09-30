
/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :
*  File Name           :  xplay.h
*  Author              :  Reuven Wachtfogel
*  Originated          :  01/06/00  09:52:51
*
*  Description         : play glue to OTV
*					   :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 3 $$Author: Snovogro $$Date: 30/05/02 3:23p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/PSCSer/CorePorting_SkyPlus/Inc/xplay.h $Author:
*$Date: 30/05/02 3:23p $
*$Modtime: 29/05/02 8:41p $
*$Revision: 3 $
*$Workfile: xplay.h $
*$History: xplay.h $
 * 
 * *****************  Version 3  *****************
 * User: Snovogro     Date: 30/05/02   Time: 3:23p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * Added play_init and play_MessageHandler
 *
 * *****************  Version 2  *****************
 * User: Snovogro     Date: 7/03/02    Time: 5:40p
 * Updated in $/NEW/PVR1/SkyPlus/PACE_NEC_OpenTV/XTVSer/CorePorting_SkyPlus/Inc
 * changed  PLAY_SKYGetSubtitleInfo to  PLAY_SKYGetStreamInfo for general
 * stream.
 *
 * *****************  Version 1  *****************
 * User: Snovogro     Date: 18/12/01   Time: 8:47p
 * Created in $/NEW/PVR1/SkyPlus/PACE_NEC_OpenTV/XTVSer/CorePorting_SkyPlus/Inc
 *
 * *****************  Version 2  *****************
 * User: Ninbari      Date: 12/13/01   Time: 3:54p
 * Updated in $/NEW/Modules/XTVSer/Include
 *
 * *****************  Version 1  *****************
 * User: Ninbari      Date: 11/20/01   Time: 2:43p
 * Created in $/NEW/Modules/PSC/Include
 *
 * *****************  Version 11  *****************
 * User: Snovogro     Date: 24-10-01   Time: 4:18p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/INCLUDE
 * returned to previous version
 *
 * *****************  Version 9  *****************
 * User: Snovogro     Date: 23-10-01   Time: 6:57p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/INCLUDE
 * Added offset_type to play_start.
 *
 * *****************  Version 8  *****************
 * User: Snovogro     Date: 30-09-01   Time: 9:05p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/INCLUDE
 * Added function PLAY_HandleReachedStoredPositionData.
 * Added types for interruption payload.
 *
 * *****************  Version 7  *****************
 * User: Snovogro     Date: 20-05-01   Time: 1:55p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/INCLUDE
 *
 * *****************  Version 6  *****************
 * User: Snovogro     Date: 25-04-01   Time: 4:06p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/INCLUDE
 * changed play_warn_unknown to play_err_unknown
 *
 * *****************  Version 5  *****************
 * User: Snovogro     Date: 1-04-01    Time: 3:24p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/INCLUDE
 *
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 3/19/01    Time: 3:45p
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/include
 * added headers to public h files
******************************************************************/
#ifndef XPLAY_H
#define XPLAY_H

XSTATUS PLAY_PlayInit(void);
XSTATUS PLAY_Term(void);

XSTATUS PLAY_GetCAText(
	XconnectionId	conn_id			_in_,	/* must be CON_PLAYBACK*/
	char			*text			_in_out_);
XSTATUS PLAY_SKYGetStreamInfo(XconnectionId conn_id, XSTREAM_TYPE stream_type, XBOOL *is_present, XULONG *pr_handle, XULONG *tag);/* function for MetaData to notify about reaching append point */
/*
void PLAY_HandleReachedStoredPositionData    (META_CONTEXT           contextHandle,
										 XCONNECTION			connectionHandle,
										 const char			   *dataBuffer,
										 unsigned int			dataLength,
                                         META_TIME              dataOffset,
                                         META_PACKET_NUM        dataPacketNumber);
*/

/*************************************/
/* PLAY messages. Defines and Macros */
/*************************************/

typedef XMSG PLAY_NOTIFY_PARAMS;

typedef XSTATUS (PLAY_NotifyFunc) (PLAY_NOTIFY_PARAMS *params);

XSTATUS PLAY_SetNotify(
	PLAY_NotifyFunc *func
);

#define PLAY_MSG_CLASS(msg)			(msg)->class
#define PLAY_MSG_TYPE(msg)			(msg)->type
#define PLAY_MSG_REASON(msg)		(msg)->PVR_MSG_REASON
#define PLAY_MSG_SPEED(msg)         (msg)->PVR_MSG_SPEED
#define PLAY_MSG_OFFSET(msg)        (msg)->PVR_MSG_OFFSET
#define PLAY_MSG_CONNECTION(msg)	(msg)->PVR_MSG_CONNECTION_ID

#define PLAY_MSG_SHORT_CONNECTION(msg) (msg)->PVR_MSG_SHORT_CONNECTION_ID
#define PLAY_MSG_SHORT_REASON(msg)  (msg)->PVR_MSG_SHORT_REASON

XSTATUS PLAY_Init(void);
void PLAY_MessageHandler ( optv_message *msg _in_);

#endif

