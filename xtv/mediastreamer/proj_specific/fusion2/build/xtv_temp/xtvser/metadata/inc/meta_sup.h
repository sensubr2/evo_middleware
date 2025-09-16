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
 *					 $Date: 15-06-04 16:39 $
 *					 $Revision: 11 $
 *
 ******************************************************************************/


#include "meta_srv.h"
#include "meta_rpl.h"

/******************** TYPE DEFINITIONS ****************************************/

/*
  Define the events that can be sent to a Conversion Handler.
 */
typedef enum
{
	CONVERT_HANDLER_START,
	CONVERT_HANDLER_STOP
} CONVERT_HANDLER_EVENT;

typedef void (*META_FN_OPEN_REC_NOTIFY)	(META_CONTEXT			contextHandle,
										XCONNECTION			connectionHandle,
										META_FILE_DIR			src_url);

typedef void (*META_FN_OPEN_PLAY_NOTIFY)	(META_CONTEXT			contextHandle,
									 XCONNECTION			connectionHandle,
									 META_FILE_DIR			src_url,
									 const char			   *dest_url);

typedef void (*META_FN_CLOSE_NOTIFY)	(META_CONTEXT			contextHandle);

typedef void (*META_FN_CONVERT_HANDLER)	(META_CONTEXT			masterConHandle,
										 CONVERT_HANDLER_EVENT	convertEvent);

typedef META_STATUS (*META_FN_MIN_JUMP_HANDLER)	(META_CONTEXT		playConHandle,
												 META_TIME		   *pMinJump);

typedef void (*META_FN_PL_RANGE_MODE_NOTIFY)	(META_CONTEXT				playConHandle,
												META_PLAYBACK_RANGE_MODE	mode);

typedef void (*META_FN_PL_ADVISE_RANGE_NOTIFY)	(META_CONTEXT			playConHandle,
												 META_PACKET_NUM		startPacketNumber,
												 META_PACKET_NUM		rangeLength);

typedef META_STATUS (*META_FN_POL_BY_PACKET_NUM)		(META_CONTEXT			playConHandle,
														 META_PACKET_NUM		refPacketNum,
														 int			       *pPolarity,
														 META_PACKET_NUM	   *pKeyPeriodStart,
														 META_PACKET_NUM	   *pKeyPeriodEnd);

typedef void (*META_FN_PL_RANGE_NOTIFY)	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		startPacketNumber,
										 META_PACKET_NUM		rangeLength);
typedef void (*META_FN_PL_SPEED_NOTIFY)	(META_CONTEXT			playConHandle,
										 int					playbackSpeed);

typedef void (*META_FN_PL_POS_NOTIFY)	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		packetNumber);

typedef void (*META_FN_RC_CUT_NOTIFY)	(META_CONTEXT			masterConHandle,
										 META_PACKET_NUM		packetNumber);

typedef struct
{
	META_FN_PL_RANGE_MODE_NOTIFY	fnPlayRangeModeNotify;
	META_FN_PL_ADVISE_RANGE_NOTIFY	fnPlayAdviseRangeNotify;
	META_FN_PL_RANGE_NOTIFY		fnPlayRangeNotify;
	META_FN_PL_SPEED_NOTIFY		fnPlaySpeedNotify;
	META_FN_PL_POS_NOTIFY		fnPlayPositionNotify;
} META_PLAY_NOTIFY_FUNCS;

typedef struct
{
	META_FN_RC_CUT_NOTIFY		fnCutNotify;
} META_RECORD_NOTIFY_FUNCS;

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaSupportInit	(const void				   *pStbStdRecordParams,
							 const void				   *pStbStdPlayParams);

META_STATUS MetaRegAppRecordNotify	(META_FN_OPEN_REC_NOTIFY		fnOpenRecordNotify,
									 META_FN_CLOSE_NOTIFY		fnCloseRecordNotify);

META_STATUS MetaRegAppPlayNotify	(META_FN_OPEN_PLAY_NOTIFY		fnOpenPlayNotify,
									 META_FN_CLOSE_NOTIFY		fnClosePlayNotify);

META_STATUS MetaRegConvertHandler	(META_FN_CONVERT_HANDLER	fnConvertHandler);

META_STATUS MetaRegMinJumpHandler	(META_FN_MIN_JUMP_HANDLER	fnMinJumpHandler);

META_STATUS MetaSupGetPolByPacketNum	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM	    refPacketNumber,
										 int				   *pPolarity,
										 META_PACKET_NUM	   *pKeyPeriodStart,
										 META_PACKET_NUM	   *pKeyPeriodEnd);

META_STATUS MetaRegGetPolByPacketNumHandler	(META_FN_POL_BY_PACKET_NUM	fnPolByPacketNumHandler);

META_STATUS MetaRegPlayNotify	(META_PLAY_NOTIFY_FUNCS	   *pPlayNotifyFuncs);

META_STATUS MetaRegRecordNotify	(META_RECORD_NOTIFY_FUNCS   *pRecordNotifyFuncs);

META_STATUS MetaSupStartRecord	(XCONNECTION			   *pConnectionHandle,
								 META_FILE_DIR				directoryHandle,
								 META_PACKET_NUM			appendOffset,
								 META_FN_RECORD_START_NOTIFY	fnRecordStartNotify,
								 META_FN_RECORD_STOP_NOTIFY		fnRecordStopNotify,
								 META_FN_ERROR_NOTIFY		fnErrorNotify,
								 META_CONTEXT			   *pMasterConHandle);

META_STATUS MetaSupStartPlayback	(XCONNECTION			   *pConnectionHandle,
									 META_FILE_DIR				src_url,
									 const char				   *dest_url,
									 META_FN_ERROR_NOTIFY		fnErrorNotify,
									 META_FN_RANGE_NOTIFY		fnRangeNotify,
									 META_CONTEXT			   *pPlayConHandle);

META_STATUS MetaSupDivideRecord	(META_CONTEXT			srcMasterConHandle,
								 META_FILE_DIR			destDirectory,
								 META_PACKET_NUM		sourcePacket,
								 META_CONTEXT		   *pDstMasterConHandle);

META_STATUS MetaSupStartConversion	(META_FILE_DIR				directoryHandle,
									 META_FN_CONVERT_END		fnConvertEnd,
									 META_FN_CONVERT_PROG		fnConvertProgress,
									 META_CONTEXT			   *pMasterConHandle);

META_STATUS MetaSupAttachRecordData	(META_FILE_DIR				directoryHandle,
									 META_CONTEXT			   *pMasterConHandle);

META_STATUS MetaSupConvertFileTime	(META_FILE_DIR				directoryHandle,
									 int						timeOrigin,
									 META_TIME					timeOffset,
									 META_TIME				   *pNewTime,
									 META_PACKET_NUM		   *pPacketNumber);

META_STATUS MetaSupGetPacketSizeByDir(META_FILE_DIR				directoryHandle,
									  unsigned int			   *pLen);

META_STATUS MetaSupGetVideoEncodingTypeByDir(META_FILE_DIR				directoryHandle,
											 XSTREAM_ENCODING_TYPE	   *pVEncType);

META_STATUS MetaSupCutRecordStart	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		packetNumber);

META_STATUS MetaSupStopRecord	(META_CONTEXT				masterConHandle);

META_STATUS MetaSupStopPlayback	(META_CONTEXT				playConHandle);

META_STATUS MetaSupStopConversion	(META_CONTEXT			masterConHandle,
									 XBOOL					resumeLater);

META_STATUS MetaAbortRecord	(META_CONTEXT			masterConHandle,
								 META_ERROR_TYPE		errorType,
								 META_STATUS			errorStatus,
								 META_PACKET_NUM		packetNumber,
								 META_TIME				time);

META_STATUS MetaAbortPlay	(META_CONTEXT			playConHandle,
								 META_ERROR_TYPE		errorType,
								 META_STATUS			errorStatus,
								 META_PACKET_NUM		packetNumber,
								 META_TIME				time);

META_STATUS MetaSupAdviseRange	(META_CONTEXT			playConHandle,
								 META_PACKET_NUM		rangeStart,
								 META_PACKET_NUM		rangeLength);

META_STATUS MetaSupGetNextEntriesByTypePacketNum	(META_CONTEXT			playConHandle,
														 unsigned int			requestedEntryCount,
														 META_ENTRY_TYPE		type,
														 META_CONDITION        *pCondition,
														 META_PACKET_NUM	   *pPacketNum,
														 META_ENTRY			   *pEntryArray,
														 unsigned int		   *pReturnedEntryCount,
														 unsigned int		   *pPolulatedEntryCount);

META_STATUS MetaSupGetPreviousEntriesByTypePacketNum	(META_CONTEXT			playConHandle,
														 unsigned int			requestedEntryCount,
														 META_ENTRY_TYPE		type,
														 META_CONDITION        *pCondition,
														 META_PACKET_NUM	   *pPacketNum,
														 META_ENTRY			   *pEntryArray,
														 unsigned int		   *pReturnedEntryCount,
														 unsigned int		   *pPopulatedEntryCount);

META_STATUS MetaSupSetPlaybackRangeMode	(META_CONTEXT				playConHandle,
										 META_PLAYBACK_RANGE_MODE	mode);

META_STATUS MetaSupNotifyPlayRangeRequest	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		rangeStart,
										 META_PACKET_NUM		rangeLength);

META_STATUS MetaSupNotifyPlaySpeedReport	(META_CONTEXT			playConHandle,
										 int					playbackSpeed);

META_STATUS MetaSupSetPlaybackPacket	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		packetNumber);

META_STATUS MetaSupSetPlaybackTime	(META_CONTEXT			playConHandle,
									 META_TIME				time,
									 META_PACKET_NUM	   *pPacketNumber);

META_STATUS MetaSupSetPlaybackTimeByType   (META_CONTEXT			playConHandle,
											META_TIME				time,
											META_ENTRY_TYPE			type,
											META_ENTRY			   *pEntry);


META_STATUS MetaSupGetNextEntriesByType   (META_CONTEXT		playConHandle,
								           unsigned int		requestedEntryCount,
									       META_ENTRY_TYPE	type,
										   META_PACKET_NUM  packetNumber,
									       META_ENTRY		*pEntryArray,
									       unsigned int		*pReturnedEntryCount);


META_STATUS MetaSupGetPreviousEntriesByType   (META_CONTEXT		playConHandle,
										       unsigned int		requestedEntryCount,
										       META_ENTRY_TYPE	type,
											   META_PACKET_NUM  packetNumber,	
										       META_ENTRY		*pEntryArray,
										       unsigned int		*pReturnedEntryCount);

META_STATUS MetaSupConvertTime	(META_CONTEXT			playConHandle,
								 int					timeOrigin,
								 META_TIME				timeOffset,
								 META_TIME			   *pNewTime,
								 META_PACKET_NUM	   *pPacketNumber);

META_STATUS MetaSupGetAdviseModeMinJump	(META_CONTEXT			playConHandle,
										 META_TIME			   *pMinJump);

META_STATUS MetaSupGetPlaybackPosition	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM	   *pCurrentPacket,
										 META_TIME			   *pCurrentTime);

META_STATUS MetaReportRecordStarted	(META_CONTEXT			masterConHandle);

META_STATUS MetaReportRecordStopped	(META_CONTEXT			masterConHandle);

META_STATUS MetaReportVerifierRange	(META_CONTEXT			playConHandle,
									 META_PACKET_NUM		startPacketNumber,
									 META_PACKET_NUM		endPacketNumber);

META_STATUS MetaRepConversionProgress	(META_CONTEXT			masterConHandle,
										 META_PACKET_NUM		conversionPacket,
										 META_STATUS			conversionStatus);

META_STATUS MetaRepConversionEnd	(META_CONTEXT			masterConHandle,
									 META_STATUS			conversionStatus);

META_STATUS MetaRecordAttach	(META_CONTEXT			masterConHandle);

META_STATUS MetaPlayAttach	(META_CONTEXT			playConHandle);

META_STATUS MetaRecordDetach	(META_CONTEXT			masterConHandle);

META_STATUS MetaPlayDetach	(META_CONTEXT			playConHandle);

META_STATUS MetaSupPrintRecordStatus	(META_CONTEXT		masterConHandle,
										 int				fullStat);

META_STATUS MetaSupPrintPlayStatus	(META_CONTEXT		playConHandle,
								 int				fullStat);
