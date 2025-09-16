/*******************************************************************************
 *
 * meta_sup.h -- XTV Services (Metadata) support include file
 *
 * This file contains definitions for access to various support functions used
 * within the XTV Services (Metadata) component.
 *
 * Copyright (C) 2002 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 11-02-04 15:26 $
 *					 $Revision: 10 $
 *
 ******************************************************************************/


#include "meta_rpl.h"

/******************** TYPE DEFINITIONS ****************************************/

typedef void (*META_FN_OPEN_NOTIFY)	(META_CONTEXT			contextHandle,
									 META_CONTEXT_MODES		contextMode,
									 XCONNECTION			connectionHandle,
									 META_FILE_DIR			directoryHandle);

typedef void (*META_FN_CLOSE_NOTIFY)	(META_CONTEXT			contextHandle,
										 META_CONTEXT_MODES		contextMode);

typedef void (*META_FN_PL_RANGE_NOTIFY)	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		startPacketNumber,
										 META_PACKET_NUM		endPacketNumber);

typedef void (*META_FN_PL_SPEED_NOTIFY)	(META_CONTEXT			contextHandle,
										 int					playbackSpeed);

typedef void (*META_FN_PL_POS_NOTIFY)	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		packetNumber);

typedef void (*META_FN_PL_CUT_NOTIFY)	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		packetNumber);

typedef struct
{
	META_FN_PL_RANGE_NOTIFY		fnPlayRangeNotify;
	META_FN_PL_SPEED_NOTIFY		fnPlaySpeedNotify;
	META_FN_PL_POS_NOTIFY		fnPlayPositionNotify;
	META_FN_PL_CUT_NOTIFY		fnCutNotify;
} META_PLAY_NOTIFY_FUNCS;

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaSupportInit	(const void				   *pStbStdRecordParams,
							 const void				   *pStbStdPlayParams);

META_STATUS MetaRegAppNotify	(META_FN_OPEN_NOTIFY		fnOpenNotify,
								 META_FN_CLOSE_NOTIFY		fnCloseNotify);

META_STATUS MetaRegPlayNotify	(META_PLAY_NOTIFY_FUNCS	   *pPlayNotifyFuncs);

META_STATUS MetaSupStartRecord	(XCONNECTION			   *pConnectionHandle,
								 META_FILE_DIR				directoryHandle,
								 META_PACKET_NUM			appendOffset,
								 META_FN_ERROR_NOTIFY		fnErrorNotify,
								 META_CONTEXT			   *pContextHandle);

META_STATUS MetaSupStartPlayback	(XCONNECTION			   *pConnectionHandle,
									 META_FILE_DIR				directoryHandle,
									 META_FN_ERROR_NOTIFY		fnErrorNotify,
									 META_FN_RANGE_NOTIFY		fnRangeNotify,
									 META_CONTEXT			   *pContextHandle);

META_STATUS MetaSupDivideRecord	(META_CONTEXT			sourceContext,
								 META_FILE_DIR			destDirectory,
								 META_PACKET_NUM		sourcePacket,
								 META_CONTEXT		   *pDestContext);

META_STATUS MetaSupAttachRecordData	(META_FILE_DIR				directoryHandle,
									 META_CONTEXT			   *pContextHandle);

META_STATUS MetaSupAttachPlaybackData	(META_FILE_DIR				directoryHandle,
										 META_CONTEXT			   *pContextHandle,
										 META_CONTEXT_MODES		   *pDetachMode);

META_STATUS MetaSupCutRecordStart	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber);

META_STATUS MetaSupStopRecord	(META_CONTEXT				contextHandle);

META_STATUS MetaSupStopPlayback	(META_CONTEXT				contextHandle);

META_STATUS MetaAbortRecordPlay	(META_CONTEXT			contextHandle,
								 META_CONTEXT_MODES		contextMode,
								 META_ERROR_TYPE		errorType,
								 META_STATUS			errorStatus,
								 META_PACKET_NUM		packetNumber,
								 META_TIME				time);

META_STATUS MetaSupNotPlayRangeRequest	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		rangeStart,
										 META_PACKET_NUM		rangeLength);

META_STATUS MetaSupNotPlaySpeedReport	(META_CONTEXT			contextHandle,
										 int					playbackSpeed);

META_STATUS MetaSupSetPlaybackPacket	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		packetNumber);

META_STATUS MetaSupSetPlaybackTime	(META_CONTEXT			contextHandle,
									 META_TIME				time,
									 META_PACKET_NUM	   *pPacketNumber);

META_STATUS MetaSupSetPlaybackIFrameTime	(META_CONTEXT			contextHandle,
											META_TIME				time,
											META_PACKET_TIME	   *pPacketTime);

META_STATUS MetaSupGetNextIFrames(	META_CONTEXT		contextHandle,
									unsigned int		requestedIFrameCount,
									META_PACKET_TIME	*pIFrameArray,
									unsigned int		*pReturnedIFrameCount);

META_STATUS MetaSupGetPreviousIFrames(	META_CONTEXT		contextHandle,
										unsigned int		requestedIFrameCount,
										META_PACKET_TIME	*pIFrameArray,
										unsigned int		*pReturnedIFrameCount);

META_STATUS MetaSupGetPlaybackPosition	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM	   *pCurrentPacket,
										 META_TIME			   *pCurrentTime);

META_STATUS MetaReportVerifierRange	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		startPacketNumber,
									 META_PACKET_NUM		endPacketNumber);

META_STATUS MetaRecordPlayAttach	(META_CONTEXT			contextHandle,
									 META_CONTEXT_MODES		contextMode);

META_STATUS MetaRecordPlayDetach	(META_CONTEXT			contextHandle,
									 META_CONTEXT_MODES		contextMode);

META_STATUS MetaSupPrintStatus	(META_CONTEXT		contextHandle,
								 int				fullStat);
