/*===========================================================================*/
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
/*===========================================================================*/

#ifndef _INC_META_CUNIT_WRITE_TO_QUEUE
#define _INC_META_CUNIT_WRITE_TO_QUEUE

#include "meta_def.h"
#include "ndstypes.h"

/******************** TYPE DEFINITIONS ****************************************/

/******************* GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
META_STATUS	McWTQMetacaRecGetFixedDataEvent(
									XCONNECTION		xconRecord,
									NDS_BYTE		*pFixedData,
									int				fixedDataLength,
									int				retValGetFixedData);

/*===========================================================================*/
META_STATUS	McWTQMetacaPlayGiveFixedDataEvent(
									XCONNECTION		xconPlay,
									NDS_BYTE		*pFixedData,
									int				fixedDataLength,
									int				retValGiveFixedData);

/*===========================================================================*/
META_STATUS	McWTQRaspldiResetEvent(
							XCONNECTION		xconRecord,
							XSTATUS			retValRaspReset);

/*===========================================================================*/
META_STATUS	McWTQRaspldiConfigureEvent(
									XCONNECTION				xconRecord,
									TRIGGER_EXECUTOR		triggerExecuter,
									XUSHORT					eventHighWatermark,
									XUSHORT					timeHighWatermark,
									F_RASP_EV_MASK			pidIndependentEvents,
									XSTATUS					retValRaspCofigure);

/*===========================================================================*/
META_STATUS McWTQRaspldiSetEventMask(	
								XCONNECTION			xconRecord,
								XUSHORT				pid,
								F_RASP_EV_MASK		eventMask,
								F_RASP_EV_MASK		payloadMask,
								XSTATUS				retValRaspSetEventMask);

/*===========================================================================*/
META_STATUS	McWTQRaspldiSetEventNotifyFunc(
									XCONNECTION		xconRecord,
									XSTATUS			retValRaspEventNotifyFunc);

/*===========================================================================*/
META_STATUS	McWTQRaspldiSetOverflowFuncEvent(
									XCONNECTION		xconRecord,
									XSTATUS			retValRaspOverflowFunc);

/*===========================================================================*/
META_STATUS	McWTQRaspldiStartEvent(
							XCONNECTION		xconRecord,
							XSTATUS			retValRaspStart);

/*===========================================================================*/
META_STATUS	McWTQRaspldiGetTimerAndPacketNumber(
										XCONNECTION		xconRecord,
										XSTATUS			retValRaspGetTimerAndPkt);

/*===========================================================================*/
META_STATUS	McWTQXmwConnGetFromTagEvent(
									XCONNECTION		xconnection,
									XSTATUS			retValXmwGetFromTag);

/*===========================================================================*/
META_STATUS	McWTQXmwConnGetStreamCompInfoEvent(
									XCONNECTION				xconnection,
									XSTREAM_TRANSPORT_TYPE	transportType,
									XSTREAM_SYSTEM_TYPE		systemType,
									XSTREAM_ENCODING_TYPE	encodingType,
									XSTREAM_DEFINITION_TYPE	definitionType,
									XUSHORT					esPid,
									MW_XSTREAM_TYPE			streamType,
									XBOOL        			bIsRunning,
									XSTATUS					retValXmwGetStreamComp);

/*===========================================================================*/
META_STATUS	McWTQXmwTimeGetCurrentEvent(
									XTIME			currentTime,
									XSTATUS			retValXmwGetCurrent);

/*===========================================================================*/
META_STATUS	McWTQRecStartNotify();

/*===========================================================================*/
META_STATUS McWTQRecStopNotify(META_CONTEXT		contextHandle);

/*===========================================================================*/
META_STATUS	McWTQPlayPmtNotifyEvent(
								META_CONTEXT		contextHandle,
								char				*pPmtData,
								int					pmtDataLength);

/*===========================================================================*/
META_STATUS	McWTQPlayRangeNotifyEvent(
								META_CONTEXT		contextHandle,
								META_PACKET_NUM		rangeStartPktNum,
								META_PACKET_NUM		rangeEndPktNum);

/*===========================================================================*/
META_STATUS	McWTQPrepareCw(
					XULONG				playVerContextHandle,
					XUSHORT				ecmPid,
					int					pecmPolarity,
					META_PACKET_NUM		pecmPacketNum,
					NDS_BYTE			indexInfo,
					int					retValuePrepareCw);

/*===========================================================================*/
META_STATUS	McWTQApplyCw(
					XULONG				playVerContextHandle,
					XUSHORT				ecmPid,
					int					pecmPolarity,
					META_PACKET_NUM		pecmPacketNum,
					NDS_BYTE			indexInfo);

/*===========================================================================*/
META_STATUS McWTQGetRaspEvent(	
								META_EXT_RASP_HANDLE	raspHandle,
								META_EXT_RASP_USER_COOKIE	cookie);

/** @} 
    * End of group belonging
    */

#endif /* _INC_META_CUNIT_WRITE_TO_QUEUE */
