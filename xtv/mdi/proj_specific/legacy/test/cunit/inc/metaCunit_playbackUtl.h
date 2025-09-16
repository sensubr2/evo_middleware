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

#ifndef _INC_META_CUNIT_PLAYBACK_UTL
#define _INC_META_CUNIT_PLAYBACK_UTL

#include "meta_def.h"
#include "ndstypes.h"
#include "metaCunit_playbacks.h"

/******************** TYPE DEFINITIONS ****************************************/

/******************* GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
META_STATUS McPlayUtlSetPlaybackTime(XCONNECTION		xconPlay,
									 TEST_VAR			*pVars,
									 META_PACKET_NUM	rangeStartPktNum,
									 META_PACKET_NUM	rangeEndPktNum,
									 int				timeOrigin,
									 META_TIME			timeOffset,
									 int				retValGiveFixedData,
									 META_CONTEXT		playContextHandle,
									 META_TIME			*pPlaybackCurrTime,
									 META_PACKET_NUM	*pPlaybackCurrPktNum);

/*===========================================================================*/
 /** @brief	McPlayUtlSetPlaybackPktNum
 *
 *  Active Call:	MetaSetPlaybackPacketNumber
 *	Passive call/s: All the following are optional, depends on the 
 *					specific playback:
 *						prepareCW, applyCW, fnrange, pmtNotify, fixedData
 *
 *  This API allows the user to call MetaSetPlaybackPacketNumber in a loop
 *	or call it once. It can stop at a specific packet given by the caller, or
 *	when the packet reached in the loop is > the packet given by caller.
 *
 *	!!!!! In case one or more of the passive calls is expected - the user should  
 *	call this API with params to call MetaSetPlaybackPacketNumber once and 
 *	NOT in a loop!!!!!
 *
 *
 *  @param[in]  xconPlay				Play xconnection
 *  @param[in]  playContextHandle	    Play Context number
 *  @param[in]  playVerContext			Verifier play context
 *  @param[in]  hopPacket				Packets to add to current pkt
 *  @param[in]  stopLimitPktNum			The maximum pkt to reach to
 *  @param[in]  *pPlaybackCurrPktNum	A pointer to currentPktNumber
 *  @param[in]  direction				0 - REW
 *										1 - FF
 *  @param[in]  stopItPkt				XTRUE - Stops exactly at stopLimitPktNum
 *										XTRUE - Stops 1st time it reaches to 
 *												pkt > stopLimitPktNum
 *  @param[in]  *pPlaybackKP			Array of KPs - going over the array 
 *										from start to end and calls PrepareCw 
 *										for pecms with  
 *										(pecmStatus = TEST_PECM_UNPREPARED && bPreparePecm = XTRUE)
 *										and ApplyCW for pecms with 
 *										(pecmStatus = TEST_PECM_PREPARED && bApplyPecm = XTRUE)
 *  @param[in]  numOfKP					Number of KPs in pPlaybackKP array
 *  @param[in]  ecmPid					The ECM pid
 *  @param[in]  rangeStartPktNum		Start of range ,in case range notify is expected
 *	@param[in]  rangeEndPktNum			End of range ,in case range notify is expected
 *  @param[in]  *pVars					Array of all vars (like: pmt, fixedData), to be used
 *										in case pmtNotify and/or fixed data is expected 
 *  @param[in]  bFnRange				XTRUE - fnRange passive call is expected.
 *										if (bCalcRange == XFALSE) then rangeStartPktNum and 
 *										rangeEndPktNum should be used.
 *  @param[in]  bFixedData				XTRUE - fixedDataNotify passive call is expected,
 *										pVars should have valid values
 *  @param[in]  bPmtNotify				XTRUE - pmtNotify passive call is expected,
 *										pVars should have valid values
 *  @param[in]  bCalcRange				XTRUE - calculate range by using
 *										the KP array (only if bFnRange is XTRUE)
 *  @param[in]  retValGiveFixedData		Set the return value for METACA_PlayGiveFixedData
 *
 *  @return 	META_SUCCESS			if all ok
 *				META_FAILURE			Otherwise
 */
/*===========================================================================*/
META_STATUS McPlayUtlSetPlaybackPktNum(
									XCONNECTION			xconPlay,
									META_CONTEXT		playContextHandle,
									XULONG				playVerContext,
									META_PACKET_NUM     hopPacket,
									META_PACKET_NUM     stopLimitPktNum,
									META_PACKET_NUM     *pPlaybackCurrPktNum,											
									int					direction,
									XBOOL				stopItPkt,
									PLAYBACK_KEY_PERIOD	*pPlaybackKP,
									int					numOfKP,
									XUSHORT				ecmPid,
									META_PACKET_NUM		rangeStartPktNum,
									META_PACKET_NUM		rangeEndPktNum,
									TEST_VAR			*pVars,
									XBOOL				bFnRange,
									XBOOL				bFixedData,
									XBOOL				bPmtNotify,
									XBOOL				bCalcRange,
									int					retValGiveFixedData);

/*===========================================================================*/
 /** @brief	McPlayUtlRequestPlaybackRange
 *
 *  Active Call:	MetaRequestPlaybackRange
 *	Passive call/s: All the following are optional, depends on the 
 *					specific playback:
 *						prepareCW, applyCW, fnrange
 *
 *  @param[in]  playContextHandle	    Play Context number
 *  @param[in]  playVerContext			Verifier play context
 *  @param[in]  reqRangeStartPktNum		Start of playback requested range
 *	@param[in]  reqRangeEndPktNum		Length requested range
 *  @param[in]  *pPlaybackKP			Array of KPs - going over the array 
 *										from start to end and calls PrepareCw 
 *										for pecms with  
 *										(pecmStatus = TEST_PECM_UNPREPARED && bPreparePecm = XTRUE)
 *										and ApplyCW for pecms with 
 *										(pecmStatus = TEST_PECM_PREPARED && bApplyPecm = XTRUE)
 *  @param[in]  numOfKP					Number of KPs in pPlaybackKP array
 *  @param[in]  ecmPid					The ECM pid
 *  @param[in]  rangeStartPktNum		Start of range ,in case range notify is expected
 *	@param[in]  rangeEndPktNum			End of range ,in case range notify is expected
 *  @param[in]  bFnRange				XTRUE - fnRange passive call is expected.
 *										if (bCalcRange == XFALSE) then rangeStartPktNum and 
 *										rangeEndPktNum should be used.
 *  @param[in]  bCalcRange				XTRUE - calculate range by using
 *										the KP array (only if bFnRange is XTRUE)
 *
 *  @return 	META_SUCCESS			if all ok
 *				META_FAILURE			Otherwise
 */
/*===========================================================================*/
META_STATUS McPlayUtlRequestPlaybackRange(
									META_CONTEXT		playContextHandle,
									XULONG				playVerContext,
									META_PACKET_NUM		reqRangeStartPktNum,
									META_PACKET_NUM		reqRangeLength,								
									PLAYBACK_KEY_PERIOD	*pPlaybackKP,
									int					numOfKP,
									XUSHORT				ecmPid,
									META_PACKET_NUM		rangeStartPktNum,
									META_PACKET_NUM		rangeEndPktNum,
									XBOOL				bFnRange,
									XBOOL				bCalcRange);

/*===========================================================================*/
 /** @brief	McPlayUtlAddCaComponent
 *
 *  Active Call:	CAMETA_AddCaComponent
 *	Passive call/s: All the following are optional, depends on the 
 *					specific playback:
 *						prepareCW, applyCW, fnrange
 *
 *	This API should be called at the beginning of playback, after 
 *	CAMETA_ReqCaComponentHandles was already called and before calling 
 *	McUtlPlayAddStreamComponent
 *
 *  @param[in]  playContextHandle	    Play Context number
 *  @param[in]  playVerContext			Verifier play context
 *  @param[in]  operation				CAMETA_READ
 *  @param[in]  ecmPid					The ECM pid
 *  @param[in]  rangeStartPktNum		Start of range ,in case range notify is expected
 *	@param[in]  rangeEndPktNum			End of range ,in case range notify is expected
 *  @param[in]  *pPlaybackKP			Array of KPs - going over the array 
 *										from start to end and calls PrepareCw 
 *										for pecms with status = TEST_PECM_UNPREPARED 
 *										and ApplyCW for pecms with status = TEST_PECM_PREPARED
 *  @param[in]  numOfKP					Number of KPs in pPlaybackKP array
 *  @param[in]  bFnRange				XTRUE - fnRange passive call is expected.
 *										if (bCalcRange== XFALSE) then rangeStartPktNum and 
 *										rangeEndPktNum should be used.
 *  @param[in]  bCalcRange				XTRUE - calculate range by using
 *										the KP array (only if bFnRange is XTRUE)
 *
 *  @return 	META_SUCCESS			if all ok
 *				META_FAILURE			Otherwise
 */
/*===========================================================================*/
META_STATUS McPlayUtlAddCaComponent(
									META_CONTEXT		playContextHandle,
									XULONG				playVerContext,
									XULONG				operation,
									XUSHORT				ecmPid,
									META_PACKET_NUM		rangeStartPktNum,
									META_PACKET_NUM		rangeEndPktNum,
									PLAYBACK_KEY_PERIOD	*pPlaybackKP,
									int					numOfKP,
									XBOOL				bFnRange,
									XBOOL				bCalcRange);

/*===========================================================================*/
 /** @brief	McUtlPlayAddStreamComponent
 *
 *  Active Call:	CAMETA_AddStreamComponent
 *	Passive call/s: The following passive calls will be called ONLY when this API
 *					is called with video elementary stream:
 *						XMW_CONN_GetFromTag
 *						XMW_CONN_GetStreamComponentInfo
 *
 *	This API should be called at the beginning of playback, after McPlayUtlAddCaComponent
 *	was already called. It should be called for each elementary stream separately.
 *
 *  @param[in]  xconPlay				play xconnection, for XMW_CONN_GetFromTag
 *  @param[in]  playVerContext			Verifier play context
 *  @param[in]  ecmPid					The ECM pid
 *  @param[in]  esPid					XVIDEO_T or XAUDIO_T
 *  @param[in]  transportType			For XMW_CONN_GetStreamComponentInfo
 *  @param[in]  systemType				For XMW_CONN_GetStreamComponentInfo
 *  @param[in]  encodingType			For XMW_CONN_GetStreamComponentInfo
 *  @param[in]  definitionType			For XMW_CONN_GetStreamComponentInfo
 *  @param[in]  streamType				For XMW_CONN_GetStreamComponentInfo
 *  @param[in]  retValXmwGetFromTag		Return value for XMW_CONN_GetFromTag
 *  @param[in]  retValXmwGetStreamComp	Return value for XMW_CONN_GetStreamComponentInfo
 *
 *  @return 	META_SUCCESS			if all ok
 *				META_FAILURE			Otherwise
 */
/*===========================================================================*/
META_STATUS McUtlPlayAddStreamComponent(
									XCONNECTION				xconPlay,
									XULONG					playVerContext,
									XUSHORT					ecmPid,
									XUSHORT					esPid,
									XSTREAM_TRANSPORT_TYPE	transportType,
									XSTREAM_SYSTEM_TYPE		systemType,
									XSTREAM_ENCODING_TYPE	encodingType,
									XSTREAM_DEFINITION_TYPE	definitionType,
									MW_XSTREAM_TYPE			streamType,
									XSTATUS					retValXmwGetFromTag,
									XSTATUS					retValXmwGetStreamComp);

/*===========================================================================*/
 /** @brief	McUtlPlayCpProcessed
 *
 *  Active Call:	CAMETA_ControlPacketProcessed
 *	Passive call/s: All the following are optional, depends on the 
 *					specific playback:
 *						applyCW, fnrange
 *
 *	This API should be called for each pecm for which the preoareCW was called 
 *	with return value of CAMETA_IN_PROGRESS
 * The order is important - should be the same as the prepare was called
 *
 *  @param[in]  playContextHandle	    Play Context number
 *  @param[in]  playVerContext			Verifier play context
 *  @param[in]  ecmPid					The ECM pid
 *  @param[in]  rangeStartPktNum		Start of range ,in case range notify is expected
 *	@param[in]  rangeEndPktNum			End of range ,in case range notify is expected
 *  @param[in]  *pPlaybackKP			Array of KPs - going over the array 
 *										from start to end and calls CAMETA_ControlPacketProcessed
 *										for pecms with 
 *										(pecmStatus = TEST_PECM_PREPARING) && (bPreparePecm == XFALSE)
 *										it will apply pecm that are
 *										(pecmStatus = TEST_PECM_PREPARED) && (bApplyPecm == XTRUE)
 *  @param[in]  numOfKP					Number of KPs in pPlaybackKP array
 *  @param[in]  bFnRange				XTRUE - fnRange passive call is expected.
 *										if (bCalcRange== XFALSE) then rangeStartPktNum and 
 *										rangeEndPktNum should be used.
 *  @param[in]  bCalcRange				XTRUE - calculate range by using
 *										the KP array (only if bFnRange is XTRUE)
 *
 *  @return 	META_SUCCESS			if all ok
 *				META_FAILURE			Otherwise
 */
/*===========================================================================*/
META_STATUS McUtlPlayCpProcessed(
							META_CONTEXT		playContextHandle,
							XULONG				playVerContext,
							XUSHORT				ecmPid,
							META_PACKET_NUM		rangeStartPktNum,
							META_PACKET_NUM		rangeEndPktNum,
							PLAYBACK_KEY_PERIOD	*pPlaybackKP,
							int					numOfKP,
							XBOOL				bFnRange,
							XBOOL				bCalcRange);
									

/** @} 
    * End of group belonging
    */

#endif /* _INC_META_CUNIT_PLAYBACK_UTL */