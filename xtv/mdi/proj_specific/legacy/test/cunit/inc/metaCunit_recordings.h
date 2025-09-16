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

#ifndef _INC_META_CUNIT_RECORDINGS
#define _INC_META_CUNIT_RECORDINGS

#include "meta_def.h"
#include "ndstypes.h"

/******************** TYPE DEFINITIONS ****************************************/
#define BDL_XCON 555
/******************* GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Simulates a BDL reocrding
  */
/*===========================================================================*/
META_STATUS McRec_BDL(
									 XCONNECTION				xconRecord,
									 char						*pDirectorySpec,
									 char						*pInputDbName,
									 META_PACKET_NUM			packetNum,
									 XI64						zero64,
									 XTIME						currentTime,
									 XSTREAM_TRANSPORT_TYPE		transportType,
									 XSTREAM_SYSTEM_TYPE		systemType,
									 XSTREAM_ENCODING_TYPE		encodingType,
									 XSTREAM_DEFINITION_TYPE	definitionType,
									 XUSHORT					videoPid,
									 XUSHORT					audioPid,
									 MW_XSTREAM_TYPE			streamType,
									 TRIGGER_EXECUTOR			triggerExecuter,
									 XUSHORT					eventHighWatermark,
									 XUSHORT					timeHighWatermark,
									 F_RASP_EV_MASK				pidIndependentEvents,
									 F_RASP_EV_MASK				eventMask,
									 F_RASP_EV_MASK				payloadMask,
									 TEST_VAR					*pVars,
									 XSTATUS					retValRaspReset,
									 XSTATUS					retValRaspEventNotifyFunc,
									 XSTATUS					retValRaspOverflowFunc,
									 XSTATUS					retValRaspCofigure,
									 XSTATUS					retValRaspStart,
									 XSTATUS					retValRaspSetEventMask,
									 XSTATUS					retValRaspGetTimerAndPkt,
									 XSTATUS					retValXmwGetCurrent,
									 XSTATUS					retValXmwGetFromTag,
									 XSTATUS					retValXmwGetStreamComp,
									 int						retValGetFixedData);

/*===========================================================================*/
/** @brief Simulates a ~30 seconds of full clear recording
 *
 *
 */
/*===========================================================================*/
META_STATUS McRec_R3000_ClrRec_30Sec(	
										XCONNECTION				xconRecord,
										char					*pDirectorySpec,
										char					*pInputDbName,
										META_PACKET_NUM			packetNum,
										XI64					zero64,
										XTIME					currentTime,
										XSTREAM_TRANSPORT_TYPE	transportType,
										XSTREAM_SYSTEM_TYPE		systemType,
										XSTREAM_ENCODING_TYPE	encodingType,
										XSTREAM_DEFINITION_TYPE	definitionType,
										XUSHORT                  videoPid,
										XUSHORT					audioPid,
										MW_XSTREAM_TYPE			streamType,
										TRIGGER_EXECUTOR		triggerExecuter,
										XUSHORT					eventHighWatermark,
										XUSHORT					timeHighWatermark,
										F_RASP_EV_MASK			pidIndependentEvents,
										TEST_VAR				*pVars,
										XSTATUS					retValRaspReset,
										XSTATUS					retValRaspEventNotifyFunc,
										XSTATUS					retValRaspOverflowFunc,
										XSTATUS					retValRaspCofigure,
										XSTATUS					retValRaspStart,
										XSTATUS					retValRaspGetTimerAndPkt,
										XSTATUS					retValXmwGetCurrent,
										XSTATUS					retValXmwGetFromTag,
										XSTATUS					retValXmwGetStreamComp,
										int						retValGetFixedData);


/*===========================================================================*/
/** @brief Simulates a transcoding
 *
 *
 */
/*===========================================================================*/
META_STATUS McRec_Transcoding();

/*===========================================================================*/
/** @brief Simulates a full scrambled recording
 *
 *
 */
/*===========================================================================*/
META_STATUS McRec_R5000_ScrRec(	
								XCONNECTION				xconRecord,
								char					*pDirectorySpec,
								char					*pInputDbName,
								META_PACKET_NUM			packetNum,
								XI64					zero64,
								XTIME					currentTime,
								XSTREAM_TRANSPORT_TYPE	transportType,
								XSTREAM_SYSTEM_TYPE		systemType,
								XSTREAM_ENCODING_TYPE	encodingType,
								XSTREAM_DEFINITION_TYPE	definitionType,
								XUSHORT                 videoPid,
								XUSHORT					audioPid,
								int						numOfKPs,
								XUSHORT					ecmPid,
								int						*pRecPolarity,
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
								XSTATUS					retValRaspStart,
								XSTATUS					retValRaspSetEventMask,
								XSTATUS					retValRaspGetTimerAndPkt,
								XSTATUS					retValXmwGetCurrent,
								XSTATUS					retValXmwGetFromTag,
								XSTATUS					retValXmwGetStreamComp,
								int						retValGetFixedData,
								XBOOL					bCallStopRec);


/** @} 
    * End of group belonging
    */

#endif /* _INC_META_CUNIT_RECORDINGS */
