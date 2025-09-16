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

#ifndef _INC_META_CUNIT_RECORD_UTL
#define _INC_META_CUNIT_RECORD_UTL

#include "meta_def.h"
#include "ndstypes.h"

/******************** TYPE DEFINITIONS ****************************************/

/******************* GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
META_STATUS McRecUtlStartRecord(XBOOL					bIsClear,
								XBOOL					bIsBDL,
								XCONNECTION				xconRecord,
								char					*pDirectorySpec,
								META_PACKET_NUM			packetNum,
								XI64					zero64,
								XTIME					currentTime,
								XSTREAM_TRANSPORT_TYPE	transportType,
								XSTREAM_SYSTEM_TYPE		systemType,
								XSTREAM_ENCODING_TYPE	encodingType,
								XSTREAM_DEFINITION_TYPE	definitionType,
								XUSHORT					videoPid,
								XUSHORT					audioPid,
								MW_XSTREAM_TYPE			streamType,
								TRIGGER_EXECUTOR		triggerExecuter,
								XUSHORT					eventHighWatermark,
								XUSHORT					timeHighWatermark,
								F_RASP_EV_MASK			pidIndependentEvents,
								F_RASP_EV_MASK			eventMask,
								F_RASP_EV_MASK			payloadMask,
								TEST_VAR				*pVars,
								XSTATUS					retValRaspReset,
								XSTATUS					retValRaspEventNotifyFunc,
								XSTATUS					retValRaspOverflowFunc,
								XSTATUS					retValRaspCofigure,
								XSTATUS					retValRaspSetEventMask,
								XSTATUS					retValRaspStart,
								XSTATUS					retValXmwGetCurrent,
								XSTATUS					retValXmwGetFromTag,
								XSTATUS					retValXmwGetStreamComp,
								int						retValGetFixedData,
								META_CONTEXT			*pRecordContextHandle);

/*===========================================================================*/
/* 
	for clear recording - notifyStopRecord will be called - hence bNotifyStop should be XTRUE
	for scrambled recording - it depends on the scenario:
		if CAMETA_RemoveCaComponent is called BEFORE MetaStopRecord - then bNotifyStop should be XTRUE
		if CAMETA_RemoveCaComponent is called AFTER MetaStopRecord - then bNotifyStop should be XFALSE
*/
/*===========================================================================*/
META_STATUS McRecUtlStopRecord(
						XCONNECTION			xconRecord,
						META_CONTEXT		recordContextHandle,
						XSTATUS				retValRaspReset,
						XSTATUS				retValRaspGetTimerAndPkt,
						XBOOL				bNotifyStop);

/*===========================================================================*/
/* 


*/
/*===========================================================================*/
META_STATUS McRecUtlTranscoding(ASSIGNMENT_DATA			*aAssignmentData,int const numOfAssignmentData);

/*===========================================================================*/
/*
	for scrambled recording - it depends on the scenario:
		if CAMETA_RemoveCaComponent is called BEFORE MetaStopRecord - then bNotifyStop should be XFALSE
		if CAMETA_RemoveCaComponent is called AFTER MetaStopRecord - then bNotifyStop should be XTRUE
*/
/*===========================================================================*/
META_STATUS	McRecUtlRemCa(
						META_CONTEXT		recordContextHandle,
						XULONG				recordVerContext,
						XUSHORT				ecmPid,
						XBOOL				bNotifyStop);

/*===========================================================================*/
/*
	represent x number of complete Odd or Even KP. 
	The initial polarity is decided by the test.
	Inside this function, it will call in a loop (i = numOfKPs, starting 
	from the polarity supplied by the caller)
		1.	McRecUtlStorePecm
		2.	McRecUtlSendRaspEvent - for tick events
				2.1 - raspEventDescriptor = INTERNAL_RASP_TICK 
				2.2 - numOfEvents = numOfTickEvents
		3.	McRecUtlSendRaspEvent - for SP
				3.1 - numOfEvents = 1, 
				3.2 - raspEventDescriptor - alternating between 
				CHANGES_ES_TO_EVEN_SCRAMBLED and CHANGES_ES_TO_ODD_SCRAMBLED
		4.	McRecUtlSendRaspEvent - for tick events
				4.1 - raspEventDescriptor = INTERNAL_RASP_TICK
				4.2 - numOfEvents = numOfTickEvents

	audioPid	  -	if not NULL, SP will be sent on audio as well
	raspPacketToAdd -	number of packets to add for record packet number every time
						tick is saved
	numOfTickEvents - number of ticks to send after the SP was sent
	*pRecPolarity - is in/out parameter, will be the initial polarity
					and when the function returns, it will contain the 
					next polarity to be used
*/
/*===========================================================================*/
META_STATUS McRecUtlKp(
				    META_CONTEXT	recordContextHandle,
				   	XULONG			recordVerContext,
					XCONNECTION		xconRecord,
					XUSHORT			ecmPid,
					XUSHORT			videoPid,
					XUSHORT			audioPid,
					XULONG			raspPacketToAdd,
					int				numOfTickEvents,
					int				numOfKPs,
					XULONG			*pRecPktNumber,
					XULONG			*pRecTimer,
					int				*pRecPolarity);

/*===========================================================================*/
/* 
	Inside the function, the following will be defined:
		NDS_BYTE		controlPkt[512];
		int				controlPktLength;
		NDS_BYTE		tag[8];
		int				tagLength;
		XULONG			indexInfo; 
		int				indexInfoLength;

	will call McRecUtlIncreasRaspPktAndTime - to update the packet number
	will call CAMETA_StoreControlPacket - tag will be the recPktNumber
*/
/*===========================================================================*/
META_STATUS McRecUtlStorePecm(
							  XCONNECTION		xconRecord,
							  XULONG			recordVerContext,
							  XUSHORT			ecmPid,
							  XUCHAR			ecmPolarity,
							  XULONG			*pRecPktNumber);

/*===========================================================================*/
META_STATUS McRecUtlSendRaspEvent(
							XCONNECTION		xconRecord,
							XUSHORT			esPid,
							XULONG			raspEventDescriptor,
							XULONG			raspPacketToAdd,
							int				numOfEvents,
							XULONG			*pRecPktNumber,
							XULONG			*pRecTimer);

/*===========================================================================*/
void McRecUtlIncreasRaspPktAndTime(XULONG	raspPacketToAdd,
								   XULONG	*pRecPktNumber,
								   XULONG	*pRecTimer);

/*===========================================================================*/
META_STATUS McRecUtlSavePmtData(META_CONTEXT		recConHandle,
								NDS_BYTE			*pPmtData,
								int					pmtDataLength,
								META_PACKET_NUM		packetNumber);
#ifdef META_SUPPORT_STORE_DRM_DATA
META_STATUS McRecUtlStoreSubLicenseData(META_CONTEXT		recConHandle,								
								int					pmtDataLength,
								NDS_BYTE			*plicenseData);

META_STATUS McRecUtlStoreSubLicenseDatabyPacket(META_CONTEXT		recConHandle,								
								int					licenseDataLength,
								NDS_BYTE			*plicenseData,
								META_PACKET_NUM	pRecPktNumber);
#endif


/** @} 
    * End of group belonging
    */

#endif /* _INC_META_CUNIT_RECORD_UTL */
