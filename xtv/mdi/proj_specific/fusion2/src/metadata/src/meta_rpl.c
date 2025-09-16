/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/


/******************************************************************************\
  \Include files
\******************************************************************************/
#include "meta_def.h"
#include "meta_rpl.h"
#include "meta_rpl.h"


/******************************************************************************\
  \Definitions
\******************************************************************************/


/******************************************************************************\
  \Constants
\******************************************************************************/


/******************************************************************************\
  \Functions prototypes
\******************************************************************************/



/******************************************************************************\
  \Variables
\******************************************************************************/
META_FN_RECORD_START_NOTIFY	g_fnRecordStartNotify;
META_FN_RECORD_STOP_NOTIFY  g_fnRecordStopNotify;

/******************************************************************************\
  \Functions bodies
\******************************************************************************/


/*----------------------------------------------------------------------------*\
  meta_rpl.h functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
META_STATUS MetaRegPlayPmtNotify	(META_FN_PMT_NOTIFY			fnPmtNotify)
{
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaRegPlayRangeNotify	(META_FN_RANGE_NOTIFY		fnRangeNotify)
{
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaRegPlayCutNotify	(META_FN_CUT_NOTIFY			fnCutNotify)
{
	return META_SUCCESS;
}


/*===========================================================================*/
META_STATUS MetaRegRecordErrorNotify	(META_FN_ERROR_NOTIFY		fnErrorNotify)
{
	return META_SUCCESS;
}


/*===========================================================================*/
META_STATUS MetaRegRecordStartNotify	(META_FN_RECORD_START_NOTIFY	fnRecordStartNotify)
{
	g_fnRecordStartNotify = fnRecordStartNotify;
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaRegRecordStopNotify		(META_FN_RECORD_STOP_NOTIFY		fnRecordStopNotify)
{
	g_fnRecordStopNotify = fnRecordStopNotify;
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaRegPlayErrorNotify	(META_FN_ERROR_NOTIFY		fnErrorNotify)
{
	return META_SUCCESS;
}


/*===========================================================================*/
META_STATUS MetaStartRecord	(META_FILE_DIR			directoryHandle,
							 XCONNECTION			connectionHandle,
							 META_PACKET_NUM		appendOffset,
							 META_TIME				cycleTime,
							 META_CONTEXT		   *pContextHandle)

{
	*pContextHandle = 1;
	(*g_fnRecordStartNotify)(*pContextHandle);
	return META_SUCCESS;
}


/*===========================================================================*/
META_STATUS MetaStartPlayback	(META_FILE_DIR			directoryHandle,
								 XCONNECTION			connectionHandle,
								 META_CONTEXT		   *pContextHandle)

{
	return META_SUCCESS;
}


/*===========================================================================*/
META_STATUS MetaStartPlaybackEx	(char					*url,
								 XCONNECTION			connectionHandle,
								 META_CONTEXT		   *pContextHandle)

{
	return META_SUCCESS;
}


/*===========================================================================*/
META_STATUS MetaSavePmtData	(META_CONTEXT			contextHandle,
							 const void			   *pPmtData,
							 int					dataLength,
							 META_PACKET_NUM		startPacketNumber)
{
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaSetPlaybackPacketNumber	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		packetNumber)
{
	return META_SUCCESS;
}



/*===========================================================================*/
META_STATUS MetaConvertTime	(META_CONTEXT			contextHandle,
							 int					timeOrigin,
							 META_TIME				timeOffset,
							 META_TIME			   *pNewTime,
							 META_PACKET_NUM	   *pPacketNumber)
{
	return META_SUCCESS;
}


/*===========================================================================*/
META_STATUS MetaSetPlaybackTime	(META_CONTEXT			contextHandle,
								 int					timeOrigin,
								 META_TIME				timeOffset,
								 META_TIME			   *pNewTime,
								 META_PACKET_NUM	   *pPacketNumber)
{
 
	return META_SUCCESS;
}


/*===========================================================================*/
META_STATUS MetaSetPlaybackTimeByType	(META_CONTEXT			contextHandle,
										 int					timeOrigin,
										 META_TIME				timeOffset,
										 META_ENTRY_TYPE		type,
										 META_ENTRY			   *pEntry)
{
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaRequestPlaybackRange	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		rangeStart,
										 META_PACKET_NUM		rangeLength)
{
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaGetAdviseModeMinJump	(META_CONTEXT			contextHandle,
										 META_TIME			   *pMinJump)
{
	return META_SUCCESS;
}


/*===========================================================================*/
META_STATUS MetaSetPlaybackRangeMode	(META_CONTEXT				contextHandle,
										 META_PLAYBACK_RANGE_MODE	mode)
{
	return META_SUCCESS;
}
									 


/*===========================================================================*/
META_STATUS MetaAdviseRange				(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		rangeStart,
										 META_PACKET_NUM		rangeLength)
{
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaGetNextEntriesByType	(META_CONTEXT			contextHandle,
										 unsigned int			requestedEntryCount,
										 META_ENTRY_TYPE		type,
										 META_CONDITION        *pCondition,
										 int                    timeOrigin,
										 META_TIME              timeOffset,
										 META_ENTRY			   *pEntryArray,
										 unsigned int		   *pReturnedEntryCount)
{
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaGetPreviousEntriesByType	(META_CONTEXT			contextHandle,
											 unsigned int			requestedEntryCount,
											 META_ENTRY_TYPE		type,
											 META_CONDITION        *pCondition,
										     int                    timeOrigin,
										     META_TIME              timeOffset,
											 META_ENTRY			   *pEntryArray,
											 unsigned int		   *pReturnedEntryCount)
{
	return META_SUCCESS;
}



/*===========================================================================*/
META_STATUS MetaGetPlaybackPosition	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM	   *pCurrentPacketNumber,
									 META_TIME			   *pCurrentTime)
{
	return META_SUCCESS;
}


/*===========================================================================*/
META_STATUS MetaReportPlaybackSpeed	(META_CONTEXT			contextHandle,
									 int					playbackSpeed)
{
 
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaRecordCutByPacket	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber,
									 META_TIME			   *pTime)
{
 
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaRecordDivideByPacket	(META_CONTEXT			sourceContext,
										 META_FILE_DIR			destDirectory,
										 META_PACKET_NUM		sourcePacket,
										 META_CONTEXT		   *pDestContext,
										 META_TIME			   *pSourceTime)
{
 
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaStopRecord	(META_CONTEXT			contextHandle)
{
	(*g_fnRecordStopNotify)(contextHandle);
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaStopPlayback	(META_CONTEXT			contextHandle)
{
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaContextStat	(META_CONTEXT		contextHandle,
							 int				fullStat)
{
	return META_SUCCESS;
}


/*===========================================================================*/
META_STATUS MetaGetLastError (META_CONTEXT		 contextHandle,
							  META_ERROR_REASON *pErrorReason)
{
	return META_SUCCESS;
}

/*----------------------------------------------------------------------------*\
  meta_srv.h functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
META_STATUS MetaSrvGetPacketSizeByDir	(META_FILE_DIR			directoryHandle,
										 unsigned int		   *pLen)
{
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaSrvGetVideoEncodingTypeByDir	(META_FILE_DIR			directoryHandle,
												 XSTREAM_ENCODING_TYPE *pVideoEncodingType)
{
	return META_SUCCESS;
}

/*----------------------------------------------------------------------------*\
  meta_mst.h functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
META_STATUS MetaMstInit	(void)
{
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaConvertPacketToTime	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber,
									 META_TIME			   *pTime,
									 META_PACKET_NUM       *pPktNum)
{
	return META_SUCCESS;
}

/* EOF */

