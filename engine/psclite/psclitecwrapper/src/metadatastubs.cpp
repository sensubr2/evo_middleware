/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  MetadataStubs.cpp
*  Author              :  ibriskma
*  Originated          :  2005/05/19 15:22:31 GMT
*
******************************************************************************/

extern "C"
{
#include "xtvtypes.h"
/*#include "xtype.h"*/

typedef enum
{
	META_ERROR_CONTEXT_FAILURE
} META_ERROR_TYPE;

typedef int         META_STATUS;

enum T_META_STATUS
{
  META_SUCCESS = 0,
  META_FAILURE,
  META_FAIL_INTERNAL,
  META_NOT_READY,
  META_FAIL_FILE_SYSTEM,
  META_FAIL_NO_AVAIL_CONTEXT,
  META_FAIL_INVALID_CONTEXT,
  META_FAIL_RTOS,
  META_WARN_BEFORE_BEGIN,
  META_WARN_AFTER_END
};

typedef XULONG        META_FILE_DIR;
typedef XULONG        META_CONTEXT;   /* Context Handle     */
typedef XI64          META_TIME;      /* time, in milliseconds  */
typedef XI64          META_PACKET_NUM;  /* (content) Packet Number  */

/*
  Define a type for the available entry types. Type is a bit mask.
 */
typedef enum
{
	META_ENTRY_TYPE_UNDEFINED	= 0,    /* undefined type, shouldn't be used */
    META_ENTRY_TYPE_TIME        = 1,    /* time-based (periodic) generation  */
	META_ENTRY_TYPE_IFRAME		= 2,	/* start of I-frame (GOP)			 */
	META_ENTRY_TYPE_APOINT		= 4,	/* access point in the stream,
										   identified by random access
										   indicator in MPEG4				 */
	META_ENTRY_TYPE_PFRAME		= 8,	/* start of P-frame					 */
}META_ENTRY_TYPE;

/*
  Define a type for the position of an entry in the stream.
 */
typedef struct
{
	META_PACKET_NUM		packetNum;
	META_TIME			time;
	XULONG				frameLength;	/* length, in packets */
	META_ENTRY_TYPE   	type;
	XUSHORT             reserved;
} META_ENTRY;

/*
  Define a type for the condition types of entry queries.
 */
typedef enum
{
	META_CONDITION_UNDEFINED		= 0,    /* undefined type, shouldn't be used */
	META_CONDITION_ADVISE_SCAN_MODE,
} META_CONDITION_TYPE;

/*
  Define a type for the scan mode condition of entry queries.
 */
typedef struct
{
	META_PACKET_NUM					basePacketNumber;
	unsigned int					minEntryCount;
} META_CONDITION_SCAN_MODE;

/*
  Define a type for the condition of entry queries.
 */
typedef struct
{
	META_CONDITION_TYPE				conditionType;
	union
	{
		META_CONDITION_SCAN_MODE	scanMode;
	} conditionParams;
}META_CONDITION;

typedef void (*META_FN_ERROR_NOTIFY)  (META_CONTEXT     contextHandle,
                     META_ERROR_TYPE    errorType,
                     META_STATUS      errorStatus,
                     META_PACKET_NUM    packetNumber,
                     META_TIME        time);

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

typedef void (*META_FN_RECORD_START_NOTIFY)	(META_CONTEXT			contextHandle);

typedef void (*META_FN_RECORD_STOP_NOTIFY)	(META_CONTEXT			contextHandle);

META_STATUS MetaRecordPlayInit	(void);

META_STATUS MetaRegPlayPmtNotify	(META_FN_PMT_NOTIFY			fnPmtNotify);

META_STATUS MetaRegPlayRangeNotify	(META_FN_RANGE_NOTIFY		fnRangeNotify);

META_STATUS MetaRegPlayCutNotify	(META_FN_CUT_NOTIFY			fnCutNotify);

META_STATUS MetaRegRecordErrorNotify	(META_FN_ERROR_NOTIFY		fnErrorNotify);

META_STATUS MetaRegPlayErrorNotify	(META_FN_ERROR_NOTIFY		fnErrorNotify);

META_STATUS MetaStartRecord	(META_FILE_DIR			directoryHandle,
							 XCONNECTION			connectionHandle,
							 META_PACKET_NUM		appendOffset,
							 META_TIME				cycleTime,
							 META_CONTEXT		   *pContextHandle);

META_STATUS MetaStartPlayback	(META_FILE_DIR			directoryHandle,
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

META_STATUS MetaRequestPlaybackRange	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		rangeStart,
										 META_PACKET_NUM		rangeLength);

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
META_STATUS MetaRegRecordStartNotify	(META_FN_RECORD_START_NOTIFY	fnRecordStartNotify);

META_STATUS MetaConvertPacketToTime	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber,
									 META_TIME			   *pTime,
									 META_PACKET_NUM       *pPktNum);

META_STATUS MetaRegRecordStopNotify		(META_FN_RECORD_STOP_NOTIFY		fnRecordStopNotify);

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

META_STATUS MetaSrvGetPacketSizeByDir	(META_FILE_DIR			directoryHandle,
										 unsigned int		   *pLen);

/*META_STATUS MetaSrvGetVideoEncodingTypeByDir	(META_FILE_DIR			directoryHandle,
												 XSTREAM_ENCODING_TYPE *pVideoEncodingType);*/
}

/*META_STATUS MetaSrvGetVideoEncodingTypeByDir	(META_FILE_DIR			directoryHandle,
												 XSTREAM_ENCODING_TYPE *pVideoEncodingType)
{
	return META_FAILURE;
}*/

META_STATUS MetaSrvGetPacketSizeByDir	(META_FILE_DIR			directoryHandle,
										 unsigned int		   *pLen)
{
 	  return META_FAILURE;
}

META_STATUS MetaRegRecordStopNotify		(META_FN_RECORD_STOP_NOTIFY		fnRecordStopNotify)
{
	  return META_SUCCESS;
}

META_STATUS MetaGetNextEntriesByType	(META_CONTEXT			contextHandle,
										 unsigned int			requestedEntryCount,
										 META_ENTRY_TYPE		type,
										 META_CONDITION        *pCondition,
										 int                    timeOrigin,
										 META_TIME              timeOffset,
										 META_ENTRY			   *pEntryArray,
										 unsigned int		   *pReturnedEntryCount)
{
	return META_FAILURE;
}


META_STATUS MetaGetPreviousEntriesByType	(META_CONTEXT			contextHandle,
											 unsigned int			requestedEntryCount,
											 META_ENTRY_TYPE		type,
											 META_CONDITION        *pCondition,
										     int                    timeOrigin,
										     META_TIME              timeOffset,
											 META_ENTRY			   *pEntryArray,
											 unsigned int		   *pReturnedEntryCount)
{
	return META_FAILURE;
}

META_STATUS MetaStartRecord (META_FILE_DIR      /*directoryHandle*/,
               XCONNECTION      /*connectionHandle*/,
               META_PACKET_NUM    /*appendOffset*/,
               META_TIME        /*cycleTime*/,
               META_CONTEXT      * /*pContextHandle*/)
{
  return META_FAILURE;
}

META_STATUS MetaStopRecord  (META_CONTEXT     /*contextHandle*/)
{
  return META_FAILURE;
}

META_STATUS MetaSavePmtData (META_CONTEXT     /*contextHandle*/,
               const void        * /*pPmtData*/,
               int          /*dataLength*/,
               META_PACKET_NUM    /*startPacketNumber*/)
{
  return META_FAILURE;
}

META_STATUS MetaRegRecordErrorNotify  (META_FN_ERROR_NOTIFY   /*fnErrorNotify*/)
{
  return META_FAILURE;
}

META_STATUS MetaStartPlayback (META_FILE_DIR      /*directoryHandle*/,
                 XCONNECTION      /*connectionHandle*/,
                 META_CONTEXT      * /*pContextHandle*/)
{
  return META_FAILURE;
}

META_STATUS MetaStopPlayback  (META_CONTEXT     /*contextHandle*/)
{
  return META_FAILURE;
}

META_STATUS MetaSetPlaybackPacketNumber (META_CONTEXT     /*contextHandle*/,
                     META_PACKET_NUM    /*packetNumber*/)
{
  return META_FAILURE;
}

META_STATUS MetaSetPlaybackTime (META_CONTEXT     /*contextHandle*/,
                 int          /*timeOrigin*/,
                 META_TIME        /*timeOffset*/,
                 META_TIME         * /*pNewTime*/,
                 META_PACKET_NUM     * /*pPacketNumber*/)
{
  return META_FAILURE;
}

META_STATUS MetaGetPlaybackPosition (META_CONTEXT     /*contextHandle*/,
                   META_PACKET_NUM     * /*pCurrentPacketNumber*/,
                   META_TIME         * /*pCurrentTime*/)
{
  return META_FAILURE;
}

META_STATUS MetaConvertTime (META_CONTEXT     /*contextHandle*/,
               int          /*timeOrigin*/,
               META_TIME        /*timeOffset*/,
               META_TIME         * /*pNewTime*/,
               META_PACKET_NUM     * /*pPacketNumber*/)
{
  return META_FAILURE;
}

META_STATUS MetaReportPlaybackSpeed (META_CONTEXT     /*contextHandle*/,
                   int          /*playbackSpeed*/)
{
  return META_FAILURE;
}

META_STATUS MetaRequestPlaybackRange  (META_CONTEXT     /*contextHandle*/,
                     META_PACKET_NUM    /*rangeStart*/,
                     META_PACKET_NUM    /*rangeLength*/)
{
  return META_FAILURE;
}

META_STATUS MetaRegPlayPmtNotify  (META_FN_PMT_NOTIFY     /*fnPmtNotify*/)
{
  return META_SUCCESS;
}

META_STATUS MetaRegPlayRangeNotify  (META_FN_RANGE_NOTIFY   /*fnRangeNotify*/)
{
  return META_FAILURE;
}

META_STATUS MetaRegPlayCutNotify  (META_FN_CUT_NOTIFY     /*fnCutNotify*/)
{
  return META_FAILURE;
}

META_STATUS MetaRegPlayErrorNotify  (META_FN_ERROR_NOTIFY   /*fnErrorNotify*/)
{
  return META_FAILURE;
}

META_STATUS MetaRegRecordStartNotify	(META_FN_RECORD_START_NOTIFY	fnRecordStartNotify)
{
	return META_FAILURE;
}

META_STATUS MetaConvertPacketToTime	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber,
									 META_TIME			   *pTime,
									 META_PACKET_NUM       *pPktNum)
{
	return META_FAILURE;
}