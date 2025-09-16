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

#ifndef META_NON_DEBUG
#define FILE_NAME			"metaCunit_playbackUtl.c"
static const char *helloString		= FILE_NAME;
#endif

#ifdef _MSC_VER
#include <windows.h>
#endif

#include "CUnit.h"
#include "Automated.h"

#include "ndstypes.h"
#include "ca_meta.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_rpl.h"
#include "metaCunit_testQueue.h"
#include "metaCunit_writeToQueue.h"
#include "metaCunit_playbacks.h"
#include "metaCunit_playbackUtl.h"

#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif


/******************** LOCAL FUNCTION PROTOTYPES *******************************/



/******************** MODULE-LEVEL DATA ***************************************/



/******************** GLOBAL FUNCTIONS ****************************************/
META_STATUS McPlayUtlSetPlaybackTime(XCONNECTION		xconPlay,
									 TEST_VAR			*pVars,
									 META_PACKET_NUM	rangeStartPktNum,
									 META_PACKET_NUM	rangeEndPktNum,
									 int				timeOrigin,
									 META_TIME			timeOffset,
									 int				retValGiveFixedData,
									 META_CONTEXT		playContextHandle,
									 META_TIME			*pPlaybackCurrTime,
									 META_PACKET_NUM	*pPlaybackCurrPktNum)
{
	META_STATUS			metaStatus;

	metaStatus = McQAcquireSynchTestSem();
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	if (metaStatus == META_SUCCESS)
	{
		if (pVars[FIXED_DATA_VAR].varType == FIXED_DATA_VAR)
		{
			metaStatus = McWTQMetacaPlayGiveFixedDataEvent(
											xconPlay,
											pVars[FIXED_DATA_VAR].pVarData,
											pVars[FIXED_DATA_VAR].varDataLength,
											retValGiveFixedData);
		}
		else
		{
			metaStatus = META_FAILURE;
		}
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		
		if (pVars[PMT_VAR].varType == PMT_VAR)
		{
			metaStatus = McWTQPlayPmtNotifyEvent(
											playContextHandle,
											pVars[PMT_VAR].pVarData,
											pVars[PMT_VAR].varDataLength);
		}
		else
		{
			metaStatus = META_FAILURE;
		}
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		metaStatus = McWTQPlayRangeNotifyEvent(
										playContextHandle,
										rangeStartPktNum,
										rangeEndPktNum);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		
		/* ACTIVE CALL - MetaSetPlaybackTime */
		metaStatus = MetaSetPlaybackTime(
								playContextHandle,
								timeOrigin,
								timeOffset,
								pPlaybackCurrTime,
								pPlaybackCurrPktNum);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McQAcquireSynchTestSem();
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = McQReleaseSynchTestSem();
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_0(META_MESSAGE_ERROR,
							 "McPlayUtlSetPlaybackTime: McQReleaseSynchTestSem failed");
			}
		}
	}
	return (metaStatus);
}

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
									int					retValGiveFixedData)

{
	int					metaStatus;
	int					i;
	XBOOL				bSemAcquired;
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	META_HEX64			hex64Buffer3;
	
	/*
	META_PRINT_5(
			moduleDebug,
			"McPlayUtlSetPlaybackPktNum: con=%#x playbackCurrPktNum=%s, "
			"direction=%d, stopLimitPktNum=%s, hopPacket=%s ",
			playContextHandle,
			MetaUtlXi64ToHex(*pPlaybackCurrPktNum, hex64Buffer),
			direction,
			MetaUtlXi64ToHex(stopLimitPktNum, hex64Buffer2),
			MetaUtlXi64ToHex(hopPacket, hex64Buffer3));	
	*/
	
	metaStatus = META_SUCCESS;
	bSemAcquired = XFALSE;

	if (direction == 1)
	{
		if (!XI64GE(&stopLimitPktNum, pPlaybackCurrPktNum))
		{
			META_PRINT_3(
						moduleDebug,
						"McPlayUtlSetPlaybackPktNum: con=%#x pktNum=%s is bigger then stopPkt=%s ",
						playContextHandle,
						MetaUtlXi64ToHex(*pPlaybackCurrPktNum, hex64Buffer),
						MetaUtlXi64ToHex(stopLimitPktNum, hex64Buffer2));
			metaStatus = META_FAILURE;
		}
	}
	else
	{
		if (!XI64GE(pPlaybackCurrPktNum, &stopLimitPktNum))
		{
			META_PRINT_3(
						moduleDebug,
						"McPlayUtlSetPlaybackPktNum: con=%#x stopPkt=%s is bigger then pktNum=%s ",
						playContextHandle,
						MetaUtlXi64ToHex(stopLimitPktNum, hex64Buffer),
						MetaUtlXi64ToHex(*pPlaybackCurrPktNum, hex64Buffer2));
			metaStatus = META_FAILURE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if (bPmtNotify == XTRUE)
		{
			metaStatus = McQAcquireSynchTestSem();
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			if (metaStatus == META_SUCCESS)
			{
				bSemAcquired = XTRUE;
				if (pVars[PMT_VAR].varType == PMT_VAR)
				{
					metaStatus = McWTQPlayPmtNotifyEvent(
											playContextHandle,
											pVars[PMT_VAR].pVarData,
											pVars[PMT_VAR].varDataLength);
				}
				else
				{
					metaStatus = META_FAILURE;
				}
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
			}
		}
	}
	
	if (metaStatus == META_SUCCESS)
	{
		for(i=0; (i<numOfKP) && (i<5); i++)
		{
			if (	(pPlaybackKP[i].pecmStatus == TEST_PECM_UNPREPARED)
				&&	(pPlaybackKP[i].bPreparePecm == XTRUE)
				)
			{
				if (bSemAcquired == XFALSE)
				{
					metaStatus = McQAcquireSynchTestSem();
					CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

					if (metaStatus == META_SUCCESS)
					{
						bSemAcquired = XTRUE;
					}
				}
				if (bSemAcquired == XTRUE)
				{
					metaStatus = McWTQPrepareCw(
										playVerContext,
										ecmPid,
										pPlaybackKP[i].polarity,
										pPlaybackKP[i].pecmPacketNum,
										pPlaybackKP[i].indexInfo,
										pPlaybackKP[i].retValPrepareCw);
					CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

					if (pPlaybackKP[i].retValPrepareCw == CAMETA_IN_PROGRESS)
					{
						pPlaybackKP[i].pecmStatus = TEST_PECM_PREPARING;
					}
					else
					{
						pPlaybackKP[i].pecmStatus = TEST_PECM_PREPARED;
					}
				}
			}

			if (	(pPlaybackKP[i].pecmStatus == TEST_PECM_PREPARED)
				&&	(pPlaybackKP[i].bApplyPecm == XTRUE)
				)
			{
			if (bSemAcquired == XFALSE)
			{
				metaStatus = McQAcquireSynchTestSem();
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

				if (metaStatus == META_SUCCESS)
					{
						bSemAcquired = XTRUE;
					}
				}
				if (bSemAcquired == XTRUE)
				{
					metaStatus = McWTQApplyCw(
										playVerContext,
										ecmPid,
										pPlaybackKP[i].polarity,
										pPlaybackKP[i].pecmPacketNum,
										pPlaybackKP[i].indexInfo);
					CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

					pPlaybackKP[i].pecmStatus = TEST_PECM_APPLIED;
				}
			}
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if (bFnRange == XTRUE)
		{
			if (bSemAcquired == XFALSE)
			{
				metaStatus = McQAcquireSynchTestSem();
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

				if (metaStatus == META_SUCCESS)
				{
					bSemAcquired = XTRUE;
				}
			}

			if (bSemAcquired == XTRUE)
			{
				/*
					Need to implement - calculating the range
					from the KP array - using the spPacketNumber
				if (bCalcRange == XTRUE)
				{
	
				}
				*/
				metaStatus = McWTQPlayRangeNotifyEvent(
										playContextHandle,
										rangeStartPktNum,
										rangeEndPktNum);
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
			}
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if (bFixedData == XTRUE)
		{
			if (bSemAcquired == XFALSE)
			{
				metaStatus = McQAcquireSynchTestSem();
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

				if (metaStatus == META_SUCCESS)
				{
					bSemAcquired = XTRUE;
				}
			}

			if (bSemAcquired == XTRUE)
			{
				if (pVars[FIXED_DATA_VAR].varType == FIXED_DATA_VAR)
				{
					metaStatus = McWTQMetacaPlayGiveFixedDataEvent(
													xconPlay,
													pVars[FIXED_DATA_VAR].pVarData,
													pVars[FIXED_DATA_VAR].varDataLength,
													retValGiveFixedData);
				}
				else
				{
					metaStatus = META_FAILURE;
				}
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
			}
		}
	}
	
	if (metaStatus == META_SUCCESS)
	{
		if (direction == 1)
		{
			while (XI64GE(&stopLimitPktNum, pPlaybackCurrPktNum))
			{	
				if (metaStatus == META_SUCCESS)
				{
					if (XI64Equal(&stopLimitPktNum, pPlaybackCurrPktNum))
					{
						metaStatus = MetaSetPlaybackPacketNumber(playContextHandle, *pPlaybackCurrPktNum);
						break;
					}
					XI64Add(pPlaybackCurrPktNum, pPlaybackCurrPktNum, &hopPacket);
					if (stopItPkt && (XI64GE(pPlaybackCurrPktNum, &stopLimitPktNum)))
					{
						metaStatus = MetaSetPlaybackPacketNumber(playContextHandle, stopLimitPktNum);
						break;
					}
					metaStatus = MetaSetPlaybackPacketNumber(playContextHandle, *pPlaybackCurrPktNum);
				}
				else
				{
					break;
				}
			}
		}
		else
		{
			while (XI64GE(pPlaybackCurrPktNum, &stopLimitPktNum))
			{
				if (metaStatus == META_SUCCESS)
				{
					if (XI64Equal(&stopLimitPktNum, pPlaybackCurrPktNum))
					{
						metaStatus = MetaSetPlaybackPacketNumber(playContextHandle, *pPlaybackCurrPktNum);
						break;
					}
					XI64Sub(pPlaybackCurrPktNum, pPlaybackCurrPktNum, &hopPacket);
					if (XI64Negative(pPlaybackCurrPktNum))
					{
						XI64SetLong(pPlaybackCurrPktNum, 0, 0);
						metaStatus = MetaSetPlaybackPacketNumber(playContextHandle, *pPlaybackCurrPktNum);
						break;
					}
					if (stopItPkt && (XI64GE(&stopLimitPktNum, pPlaybackCurrPktNum)))
					{
						metaStatus = MetaSetPlaybackPacketNumber(playContextHandle, stopLimitPktNum);
						break;
					}
					metaStatus = MetaSetPlaybackPacketNumber(playContextHandle, *pPlaybackCurrPktNum);
				}
				else
				{
					break;
				}
			}
		}
	}	

	if (bSemAcquired == XTRUE)
	{
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = McQAcquireSynchTestSem();
			if (metaStatus == META_SUCCESS)
			{
				metaStatus = McQReleaseSynchTestSem();
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_0(META_MESSAGE_ERROR,
								 "McPlayUtlSetPlaybackPktNum: McQReleaseSynchTestSem failed");
				}
			}
		}
	}

	META_PRINT_2(
			moduleDebug,
			"McPlayUtlSetPlaybackPktNum: con=%#x pPlaybackCurrPktNum=%s",
			playContextHandle,
			MetaUtlXi64ToHex(*pPlaybackCurrPktNum, hex64Buffer));

	return (metaStatus);
}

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
									XBOOL				bCalcRange)
{
	int					metaStatus;
	int					i;
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	META_HEX64			hex64Buffer3;

	/*
	META_PRINT_3(
			moduleDebug,
			"McPlayUtlRequestPlaybackRange: con=%#x reqRangeStartPktNum=%s, "
			"reqRangeLength=%s",
			playContextHandle,
			MetaUtlXi64ToHex(reqRangeStartPktNum, hex64Buffer),
			MetaUtlXi64ToHex(reqRangeLength, hex64Buffer2));	
	*/

	metaStatus = McQAcquireSynchTestSem();
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	if (metaStatus == META_SUCCESS)
	{
		for(i = numOfKP; i >= 0; i--)
		{
			if (	(pPlaybackKP[i].pecmStatus == TEST_PECM_PREPARED)
				&&	(pPlaybackKP[i].bApplyPecm == XTRUE)
				)
			{
				metaStatus = McWTQApplyCw(
								playVerContext,
								ecmPid,
								pPlaybackKP[i].polarity,
								pPlaybackKP[i].pecmPacketNum,
								pPlaybackKP[i].indexInfo);
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

				pPlaybackKP[i].pecmStatus = TEST_PECM_APPLIED;
			}
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if (bFnRange == XTRUE)
		{
			/*
				Need to implement - calculating the range
				from the KP array - using the spPacketNumber
				if (bCalcRange == XTRUE)
				{

				}
			*/
			if (bCalcRange == XFALSE)
			{
				metaStatus = McWTQPlayRangeNotifyEvent(
					playContextHandle,
					rangeStartPktNum,
					rangeEndPktNum);
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
			}
		}
	}

	/* ACTIVE CALL - MetaRequestPlaybackRange */
	metaStatus = MetaRequestPlaybackRange(
							playContextHandle,
							reqRangeStartPktNum,
							reqRangeLength);

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McQAcquireSynchTestSem();
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = McQReleaseSynchTestSem();
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_0(META_MESSAGE_ERROR,
					"McPlayUtlRequestPlaybackRange: McQReleaseSynchTestSem failed");
			}
		}
	}

	return (metaStatus);
}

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
									XBOOL				bCalcRange)
{
	int				metaStatus;
	int				caStatus;
	int				i;
		
	metaStatus = McQAcquireSynchTestSem();
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	if (metaStatus == META_SUCCESS)
	{
		for(i=0; (i<numOfKP) && (i<5); i++)
		{
			if (	(pPlaybackKP[i].pecmStatus == TEST_PECM_UNPREPARED)
				&&	(pPlaybackKP[i].bPreparePecm == XTRUE)
				)
			{
				metaStatus = McWTQPrepareCw(
									playVerContext,
									ecmPid,
									pPlaybackKP[i].polarity,
									pPlaybackKP[i].pecmPacketNum,
									pPlaybackKP[i].indexInfo,
									pPlaybackKP[i].retValPrepareCw);
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

				if (pPlaybackKP[i].retValPrepareCw == CAMETA_IN_PROGRESS)
				{
					pPlaybackKP[i].pecmStatus = TEST_PECM_PREPARING;
				}
				else
				{
					pPlaybackKP[i].pecmStatus = TEST_PECM_PREPARED;
				}
			}

			if (	(pPlaybackKP[i].pecmStatus == TEST_PECM_PREPARED)
				&&	(pPlaybackKP[i].bApplyPecm == XTRUE)
				)
			{
				metaStatus = McWTQApplyCw(
									playVerContext,
									ecmPid,
									pPlaybackKP[i].polarity,
									pPlaybackKP[i].pecmPacketNum,
									pPlaybackKP[i].indexInfo);
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

				pPlaybackKP[i].pecmStatus = TEST_PECM_APPLIED;
			}
		}

		if (bFnRange == XTRUE)
		{
			metaStatus = McWTQPlayRangeNotifyEvent(
										playContextHandle,
										rangeStartPktNum,
										rangeEndPktNum);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}

		/* ACTIVE CALL - CAMETA_AddCaComponent */
		caStatus = CAMETA_AddCaComponent(playVerContext, CAMETA_READ, ecmPid);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
		if (caStatus != CAMETA_OK)
		{
			metaStatus = META_FAILURE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McQAcquireSynchTestSem();
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = McQReleaseSynchTestSem();
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_0(META_MESSAGE_ERROR,
							 "McPlayUtlAddCaComponent: McQReleaseSynchTestSem failed");
			}
		}
	}
	return (metaStatus);
}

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
									XSTATUS					retValXmwGetStreamComp)
{
	int				metaStatus;
	int				caStatus;

	metaStatus = META_SUCCESS;
	if (streamType == XVIDEO_T)
	{
		metaStatus = McQAcquireSynchTestSem();
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = McQSetPassiveCallQueueToReadFrom(
						GET_FROM_TAG_QUEUE_TO_READ_FROM,
						XMD_VER_TASK_TEST_QUEUE);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			/* EVENT_XMW_CONN_GET_FROM_TAG */
			metaStatus = McWTQXmwConnGetFromTagEvent(xconPlay, retValXmwGetFromTag);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			metaStatus = McQSetPassiveCallQueueToReadFrom(
						GET_STREAM_COMP_INFO_QUEUE_TO_READ_FROM,
						XMD_VER_TASK_TEST_QUEUE);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			/* EVENT_XMW_CONN_GET_STREAM_COMP_INFO */
			metaStatus = McWTQXmwConnGetStreamCompInfoEvent(
													xconPlay,
													transportType,
													systemType,
													encodingType,
													definitionType,
													esPid,
													streamType,
													XTRUE,
													retValXmwGetStreamComp);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}
	
	/* ACTIVE CALL - CAMETA_AddStreamComponent */
	caStatus = CAMETA_AddStreamComponent(playVerContext, esPid, ecmPid);
	CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	if (caStatus != CAMETA_OK)
	{
		metaStatus = META_FAILURE;
	}
	
	if (	(metaStatus == META_SUCCESS)
		&&	(streamType == XVIDEO_T)
		)
	{
		metaStatus = McQAcquireSynchTestSem();
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = McQReleaseSynchTestSem();
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_0(META_MESSAGE_ERROR,
							 "McUtlPlayAddStreamComponent: McQReleaseSynchTestSem failed");
			}
		}
	}
	return (metaStatus);
}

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
							XBOOL				bCalcRange)
{
	META_STATUS			metaStatus;
	int					caStatus;
	XBOOL				bSemAcquired;
	int					i;

	metaStatus = META_SUCCESS;
	bSemAcquired = XFALSE;

	for(i=0; (i<numOfKP) && (i<5); i++)
	{
		if (	(pPlaybackKP[i].pecmStatus == TEST_PECM_PREPARING)
			&&	(pPlaybackKP[i].bPreparePecm == XFALSE)
			)
		{
			caStatus = CAMETA_ControlPacketProcessed(
											playVerContext,
											ecmPid,
											pPlaybackKP[i].polarity,
											&pPlaybackKP[i].pecmPacketNum,
											sizeof(pPlaybackKP[i].pecmPacketNum),
											&pPlaybackKP[i].indexInfo,
											sizeof(pPlaybackKP[i].indexInfo),
											0xFF);
			
			if (caStatus != CAMETA_OK)
			{
				META_PRINT_1(META_MESSAGE_ERROR,
							 "McUtlPlayCpProcessed: CAMETA_ControlPacketProcessed "
							 "returned status %d!",
							 caStatus);
				metaStatus = META_FAILURE;
			}
			else
			{
				pPlaybackKP[i].pecmStatus = TEST_PECM_PREPARED;	
			}
			CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
		}

		if (	(pPlaybackKP[i].pecmStatus == TEST_PECM_PREPARED)
			&&	(pPlaybackKP[i].bApplyPecm == XTRUE)
			)
		{
			if (bSemAcquired == XFALSE)
			{
				metaStatus = McQAcquireSynchTestSem();
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
				
				if (metaStatus == META_SUCCESS)
				{
					bSemAcquired = XTRUE;
				}
			}

			if (bSemAcquired == XTRUE)
			{
				metaStatus = McWTQApplyCw(
									playVerContext,
									ecmPid,
									pPlaybackKP[i].polarity,
									pPlaybackKP[i].pecmPacketNum,
									pPlaybackKP[i].indexInfo);
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

				pPlaybackKP[i].pecmStatus = TEST_PECM_APPLIED;
			}
		}
	}


	if (metaStatus == META_SUCCESS)
	{
		if (bFnRange == XTRUE)
		{
			if (bCalcRange == XFALSE)
			{
				if (bSemAcquired == XFALSE)
				{
					metaStatus = McQAcquireSynchTestSem();
					CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
					
					if (metaStatus == META_SUCCESS)
					{
						bSemAcquired = XTRUE;
					}
				}

				if (bSemAcquired == XTRUE)
				{
					metaStatus = McQSetPassiveCallQueueToReadFrom(
									FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
									XMD_VER_TASK_TEST_QUEUE);
					CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

					if (metaStatus == META_SUCCESS)
					{
						metaStatus = McWTQPlayRangeNotifyEvent(
											playContextHandle,
											rangeStartPktNum,
											rangeEndPktNum);
						CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
					}
				}
			}
			/*
			else
			{
				Need to implement - calculating the range
				from the KP array - using the spPacketNumber
			}
			*/
		}
	}

	if (bSemAcquired == XTRUE)
	{
		McQPrintAllTestQueues();

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = McQAcquireSynchTestSem();
			if (metaStatus == META_SUCCESS)
			{
				metaStatus = McQReleaseSynchTestSem();
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_0(META_MESSAGE_ERROR,
								 "McUtlPlayCpProcessed: McQReleaseSynchTestSem failed");
				}
			}
		}
	}
	return (metaStatus);
}