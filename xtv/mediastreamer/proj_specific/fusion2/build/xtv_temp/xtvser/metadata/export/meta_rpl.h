/*******************************************************************************
 *
 * meta_rpl.h -- XTV Services (Metadata) public include file
 *
 * This file contains all definitions required for access to the XTV Services
 * (Metadata) component's interface to the Record and Play Drivers.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 20-01-04 10:20 $
 *					 $Revision: 35 $
 *
 ******************************************************************************/


#ifndef _INC_META_RPL
#define _INC_META_RPL

/*
  Define identification string for the Hello message.
 */
#define _INC_META_RPL_HELLO	"$Workfile: Meta_rpl.h $"


/******************** TYPE DEFINITIONS ****************************************/

typedef void (*META_FN_PMT_NOTIFY)	(META_CONTEXT			contextHandle,
									 const void			   *pPmtData,
									 int					dataLength,
									 META_PACKET_NUM		startPacketNumber);

typedef void (*META_FN_RANGE_NOTIFY)	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		startPacketNumber,
										 META_PACKET_NUM		endPacketNumber,
										 META_PACKET_NUM		currentPacketNumber,
										 META_TIME				currentTime);

typedef void (*META_FN_CUT_NOTIFY)	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		cutPacketNumber,
									 META_TIME				cutTime);

typedef void (*META_FN_ERROR_NOTIFY)	(META_CONTEXT			contextHandle,
										 META_ERROR_TYPE		errorType,
										 META_STATUS			errorStatus,
										 META_PACKET_NUM		packetNumber,
										 META_TIME				time);

typedef void (*META_FN_RECORD_START_NOTIFY)	(META_CONTEXT		contextHandle);

typedef void (*META_FN_RECORD_STOP_NOTIFY)	(META_CONTEXT		contextHandle);

/*
  Define possible values for timeOrigin parameter below.
 */
enum
{
	META_ORIGIN_FILE_BEGIN,
	META_ORIGIN_BEGINNING = META_ORIGIN_FILE_BEGIN,
	META_ORIGIN_END,
	META_ORIGIN_FORWARD,
	META_ORIGIN_BACKWARD,
	META_ORIGIN_RECORD_BEGIN
};

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaRecordPlayInit	(void);

META_STATUS MetaRegPlayPmtNotify	(META_FN_PMT_NOTIFY			fnPmtNotify);

META_STATUS MetaRegPlayRangeNotify	(META_FN_RANGE_NOTIFY		fnRangeNotify);

META_STATUS MetaRegPlayCutNotify	(META_FN_CUT_NOTIFY			fnCutNotify);

META_STATUS MetaRegRecordErrorNotify	(META_FN_ERROR_NOTIFY		fnErrorNotify);

META_STATUS MetaRegRecordStartNotify	(META_FN_RECORD_START_NOTIFY	fnRecordStartNotify);

META_STATUS MetaRegRecordStopNotify		(META_FN_RECORD_STOP_NOTIFY		fnRecordStopNotify);

META_STATUS MetaRegPlayErrorNotify	(META_FN_ERROR_NOTIFY		fnErrorNotify);

META_STATUS MetaStartRecord	(META_FILE_DIR			directoryHandle,
							 XCONNECTION			connectionHandle,
							 META_PACKET_NUM		appendOffset,
							 META_TIME				cycleTime,
							 META_CONTEXT		   *pContextHandle);

META_STATUS MetaStartPlayback	(META_FILE_DIR			directoryHandle,
								 XCONNECTION			connectionHandle,
								 META_CONTEXT		   *pContextHandle);

META_STATUS MetaStartPlaybackEx	(char					*url,
								 XCONNECTION			connectionHandle,
								 META_CONTEXT		   *pContextHandle);

META_STATUS MetaSavePmtData	(META_CONTEXT			contextHandle,
							 const void			   *pPmtData,
							 int					dataLength,
							 META_PACKET_NUM		startPacketNumber);

META_STATUS MetaSetPlaybackPacketNumber	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		packetNumber);

META_STATUS MetaConvertTime	(META_CONTEXT			contextHandle,
							 int					timeOrigin,
							 META_TIME				timeOffset,
							 META_TIME			   *pNewTime,
							 META_PACKET_NUM	   *pPacketNumber);

META_STATUS MetaSetPlaybackTime	(META_CONTEXT			contextHandle,
								 int					timeOrigin,
								 META_TIME				timeOffset,
								 META_TIME			   *pNewTime,
								 META_PACKET_NUM	   *pPacketNumber);


META_STATUS MetaSetPlaybackTimeByType	(META_CONTEXT			contextHandle,
										 int					timeOrigin,
										 META_TIME				timeOffset,
										 META_ENTRY_TYPE		type,
										 META_ENTRY			   *pEntry);

META_STATUS MetaRequestPlaybackRange	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		rangeStart,
										 META_PACKET_NUM		rangeLength);

META_STATUS MetaGetAdviseModeMinJump	(META_CONTEXT			contextHandle,
										 META_TIME			   *pMinJump);

META_STATUS MetaSetPlaybackRangeMode	(META_CONTEXT				contextHandle,
										 META_PLAYBACK_RANGE_MODE	mode);

META_STATUS MetaAdviseRange				(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		rangeStart,
										 META_PACKET_NUM		rangeLength);


META_STATUS MetaGetNextEntriesByType	(META_CONTEXT			contextHandle,
										 unsigned int			requestedEntryCount,
										 META_ENTRY_TYPE		type,
										 META_CONDITION        *pCondition,
										 int                    timeOrigin,
										 META_TIME              timeOffset,
										 META_ENTRY			   *pEntryArray,
										 unsigned int		   *pReturnedEntryCount);


META_STATUS MetaGetPreviousEntriesByType	(META_CONTEXT			contextHandle,
											 unsigned int			requestedEntryCount,
											 META_ENTRY_TYPE		type,
											 META_CONDITION        *pCondition,
										     int                    timeOrigin,
										     META_TIME              timeOffset,
											 META_ENTRY			   *pEntryArray,
											 unsigned int		   *pReturnedEntryCount);

META_STATUS MetaGetPlaybackPosition	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM	   *pCurrentPacketNumber,
									 META_TIME			   *pCurrentTime);

META_STATUS MetaReportPlaybackSpeed	(META_CONTEXT			contextHandle,
									 int					playbackSpeed);

META_STATUS MetaRecordCutByPacket	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber,
									 META_TIME			   *pTime);

META_STATUS MetaRecordDivideByPacket	(META_CONTEXT			sourceContext,
										 META_FILE_DIR			destDirectory,
										 META_PACKET_NUM		sourcePacket,
										 META_CONTEXT		   *pDestContext,
										 META_TIME			   *pSourceTime);

META_STATUS MetaStopRecord	(META_CONTEXT			contextHandle);

META_STATUS MetaStopPlayback	(META_CONTEXT			contextHandle);

META_STATUS MetaContextStat	(META_CONTEXT		contextHandle,
							 int				fullStat);

#endif  /* _INC_META_RPL */
