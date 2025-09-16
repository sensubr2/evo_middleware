/******************************************************************************
*
* meta_rpl.c -- XTV Services (Metadata) Record/Play source file
*
* This file contains the source code that implements the XTV Services
* (Metadata) component's interface to the Record and Play Drivers.
*
* Copyright (C) 2000 NDS.  All rights reserved.
*
*	last modified by Eric Goldstein
*					 $Date: 24-02-04 14:47 $
*					 $Revision: 67 $
*
******************************************************************************/

/*
Define identification string for the Hello message.
*/

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_rpl.c"
static const char *helloString		= FILE_NAME;
#endif

#include <string.h>

#include "meta_def.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_man.h"
#include "meta_stb.h"
#include "meta_sup.h"
#include "meta_srv.h"
#include "meta_rpl.h"
#include "meta_rpi.h"
#ifdef META_BUILD_MHA
#include "meta_clone_int.h"
#endif

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_RPL_FILE_ID, "META_RPL");

/******************** MODULE-LEVEL DATA ***************************************/
#ifdef META_BUILD_LEGACY
static const char				   *pmtVariableName	= "xmdPmtVariable";
#endif

/******************** GLOBAL FUNCTIONS ****************************************/



/*===========================================================================*/
META_STATUS MetaSetPlaybackPacketNumber	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		packetNumber)
{
	META_DEBUG_DEFINE_FUNC("MetaSetPlaybackPacketNumber");

	META_STATUS				status;
#ifdef META_BUILD_MHA
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_PACKET_NUM			lastRecPacket;
	META_PACKET_NUM			absPktNum;
#endif
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(helloString);
#endif

	status = META_SUCCESS;

	META_ENSURE_PLAY(contextHandle);

#ifdef META_BUILD_MHA

	/*	MetaCloneConvertRelativePktToAbsolutePkt might need to call meta_ind
		in case we are in active recording and the given packet is
		at the active segment we are recording now.
		in order to prevent meta_clone internal API to call MDI again
		we supply this information up front, even if it will not be needed eventually
	*/
	status = MetaUtlGetPlayContextInfo(contextHandle, &playConInfo);
	META_GO(status == META_SUCCESS);

	status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle,
										XTRUE,
										&masterConInfo);
	META_GO(status == META_SUCCESS);

	MetaUtlSetInvalidUI64(&lastRecPacket);
	if (masterConInfo.actionType & META_ACTION_TYPE_RECORD)
	{
		status = MetaIndexGetLastRecordedPacketAndTimeByMaster(
										masterConInfo.masterConHandle,
										&lastRecPacket,
										NULL);
		META_GO(status == META_SUCCESS);
	}

	/*	Convert packetNumber from relative to absolute value */
	status =  MetaCloneConvertRelativePktToAbsolutePkt(
										contextHandle,
										packetNumber,
										lastRecPacket,
										&absPktNum);

	META_GO(	(status == META_SUCCESS)
			||	(status == META_WARN_AFTER_END)
			||	(status == META_WARN_BEFORE_BEGIN));

	status = META_SUCCESS;
	XI64Set(&packetNumber, &absPktNum);
#endif

	META_GO(status == META_SUCCESS);
	META_PRINT_DEBUG_2( "MetaSetPlaybackPacketNumber(con=0x%lx, packet=%s)",
						contextHandle,
						MetaUtlXi64ToHex(packetNumber, hex64Buffer));
	status = MetaSupSetPlaybackPacket(contextHandle, packetNumber);

META_EXIT_POINT:

	return(status);
}

/*===========================================================================*/
META_STATUS MetaSetPlaybackTime	(META_CONTEXT			contextHandle,
								 int					timeOrigin,
								 META_TIME				timeOffset,
								 META_TIME			   *pNewTime,
								 META_PACKET_NUM	   *pPacketNumber)
{
	META_DEBUG_DEFINE_FUNC("MetaSetPlaybackTime");

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;
	META_TIME				absoluteTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	status = META_SUCCESS;

	META_ENSURE_PLAY(contextHandle);

	if (status == META_SUCCESS)
	{
		META_PRINT_DEBUG_3( "MetaSetPlaybackTime(con=0x%lx, origin=%d, offset=%s)",
			contextHandle,
			timeOrigin,
			MetaUtlXi64ToHex(timeOffset, hex64Buffer));

		/*
		invalidate the current position in order to get the boundaries of the entire vfile
		when MetaIndexGtOffset will call MetaMfsGetBoundaries.
		*/
		status = MetaSupInvalidateCurPos	(contextHandle);

		if (status != META_SUCCESS)
		{
			return (status);
		}

		/*
		Update the current position in meta_var so it won't be
		limited by segment boundaries
		*/
		status = MetaSupUpdateCurPos (contextHandle);
		if (status != META_SUCCESS)
		{
			return (status);
		}

		/*	Convert the time to an absolute time and return it (if requested).
		In MHA, MetaSupConvertTime expects to get relative Time and returns absolute Packet */
		status = MetaSupConvertTime(contextHandle, timeOrigin, timeOffset, &absoluteTime, NULL);
	}



	if ( (status != META_SUCCESS)
		&& (status != META_WARN_AFTER_END)
		&& (status != META_WARN_BEFORE_BEGIN))
	{
		return(status);
	}


	if (pNewTime)
	{
		*pNewTime = absoluteTime;
	}

	/*
	Set the position and return the packet number (if requested).
	*/
	if ((status = MetaSupSetPlaybackTime(contextHandle, absoluteTime, pPacketNumber)) != META_SUCCESS)
	{
		return(status);
	}

#ifdef META_BUILD_MHA
	/*	Change back to relative values before returning to caller */
	status = MetaCloneConvertAbsolutePktAndTimeToRelative(
		contextHandle,
		*pPacketNumber,
		*pNewTime,
		pPacketNumber,
		pNewTime);
	if (	(status == META_WARN_AFTER_END)
		||	(status == META_WARN_BEFORE_BEGIN)
		)
	{
		status = META_SUCCESS;
	}

#endif

	META_PRINT_DEBUG_5( "MetaSetPlaybackTime returning status=%s, %s=%s, %s=%s.",
		MetaUtlStatusToString(status),
		((pNewTime) ? "time" : "NULL"),
		((pNewTime) ? MetaUtlXi64ToHex(absoluteTime, hex64Buffer) : "0"),
		((pPacketNumber) ? "packet" : "NULL"),
		((pPacketNumber) ? MetaUtlXi64ToHex(*pPacketNumber, hex64Buffer2) : "0"));

	return(status);
#endif
}

/*===========================================================================*/
#ifdef META_BUILD_LEGACY
META_STATUS MetaSetPlaybackTimeByType	(META_CONTEXT			contextHandle,
										 int					timeOrigin,
										 META_TIME				timeOffset,
										 META_ENTRY_TYPE		type,
										 META_ENTRY			    *pEntry)
{
	META_DEBUG_DEFINE_FUNC("MetaSetPlaybackTimeByType");

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;
	META_TIME				absoluteTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif

	status = META_SUCCESS;

	META_ENSURE_PLAY(contextHandle);

	if (status == META_SUCCESS)
	{
		META_PRINT_DEBUG_4( "MetaSetPlaybackTimeByType(con=0x%lx, origin=%d, offset=%s, type=%d)",
			contextHandle,
			timeOrigin,
			MetaUtlXi64ToHex(timeOffset, hex64Buffer),
			type);

		/*
		Convert the time to an absolute time and return it (if requested).
		*/

		status = MetaSupConvertTime(contextHandle, timeOrigin, timeOffset, &absoluteTime, NULL);
	}

	if ( (status != META_SUCCESS)
		&& (status != META_WARN_AFTER_END)
		&& (status != META_WARN_BEFORE_BEGIN))
	{
		return(status);
	}



	/*
	Set the position and return the packet number (if requested).
	*/
	status = MetaSupSetPlaybackTimeByType(contextHandle, absoluteTime, type, pEntry);

	META_PRINT_DEBUG_7( "MetaSetPlaybackTimeByType ret status=%d, %s=%s, %s=%s, %s=%d.",
		status,
		((pEntry) ? "time" : "NULL"),
		((pEntry) ? MetaUtlXi64ToHex(pEntry->time, hex64Buffer) : "0"),
		((pEntry) ? "packet" : "NULL"),
		((pEntry) ? MetaUtlXi64ToHex(pEntry->packetNum, hex64Buffer2) : "0"),
		((pEntry) ? "type" : "NULL"),
		((pEntry) ? pEntry->type : 0));

	return(status);
#endif
}
#endif

/*===========================================================================*/
#ifdef META_BUILD_LEGACY
META_STATUS MetaGetPlaybackTimeByType	(META_CONTEXT			contextHandle,
										 int					timeOrigin,
										 META_TIME				timeOffset,
										 META_ENTRY_TYPE		type,
										 META_ENTRY			    *pEntry)
{
	META_DEBUG_DEFINE_FUNC("MetaGetPlaybackTimeByType");

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;
	META_TIME				absoluteTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif

	META_PRINT_DEBUG_4( "MetaGetPlaybackTimeByType(con=%u, origin=%d, offset=%s, type=%d)",
		contextHandle,
		timeOrigin,
		MetaUtlXi64ToHex(timeOffset, hex64Buffer),
		type);

	/*
	Convert the time to an absolute time and return it (if requested).
	*/
	if ((status = MetaSupConvertTime(contextHandle, timeOrigin, timeOffset, &absoluteTime, NULL)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	Get the position and return the packet number (if requested).
	*/
	status = MetaSupGetPlaybackTimeByType(contextHandle, absoluteTime, type, pEntry);

	META_PRINT_DEBUG_7( "MetaGetPlaybackTimeByType ret status=%d, %s=%s, %s=%s, %s=%d.",
		status,
		((pEntry) ? "time" : "NULL"),
		((pEntry) ? MetaUtlXi64ToHex(pEntry->time, hex64Buffer) : "0"),
		((pEntry) ? "packet" : "NULL"),
		((pEntry) ? MetaUtlXi64ToHex(pEntry->packetNum, hex64Buffer2) : "0"),
		((pEntry) ? "type" : "NULL"),
		((pEntry) ? pEntry->type : 0));

	return(status);
#endif
}
#endif

/*===========================================================================*/
#ifdef META_BUILD_LEGACY
META_STATUS MetaConvertTime	(META_CONTEXT			contextHandle,
							 int					timeOrigin,
							 META_TIME				timeOffset,
							 META_TIME			   *pNewTime,
							 META_PACKET_NUM	   *pPacketNumber)
{
	META_DEBUG_DEFINE_FUNC("MetaConvertTime");

	META_STATUS  status;

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif

	status = META_SUCCESS;

	META_ENSURE_PLAY(contextHandle);

	if (status == META_SUCCESS)
	{
		META_PRINT_DEBUG_3( "MetaConvertTime(con=0x%lx, origin=%d, offset=%s)",
			contextHandle,
			timeOrigin,
			MetaUtlXi64ToHex(timeOffset, hex64Buffer));

		status = MetaSupConvertTime(contextHandle, timeOrigin, timeOffset, pNewTime, pPacketNumber);
	}

	if ( (status != META_SUCCESS)
		&& (status != META_WARN_AFTER_END)
		&& (status != META_WARN_BEFORE_BEGIN) )
	{
		return(status);
	}
	else
	{
		return(META_SUCCESS);
	}

#endif
}
#endif

/*===========================================================================*/
META_STATUS MetaConvertPacket (META_CONTEXT        contextHandle,
							   META_PACKET_NUM     packetNumber,
							   META_TIME          *pTime,
							   META_PACKET_NUM    *pNewPacketNumber)
{
	META_DEBUG_DEFINE_FUNC("MetaConvertPacket");

	META_STATUS			metaStatus;
	META_STATUS			tempStatus;
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
#ifdef META_BUILD_MHA
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_PACKET_NUM			lastRecPacket;
	META_PACKET_NUM			absPkt;
#endif
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	META_HEX64			hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	META_PRINT_DEBUG_2( "MetaConvertPacket(con=0x%lx, pkt=%s)",
		contextHandle,
		MetaUtlXi64ToHex(packetNumber, hex64Buffer));

	metaStatus = META_SUCCESS;

#ifdef META_BUILD_MHA

	/*	MetaCloneConvertRelativePktToAbsolutePkt might need to call meta_ind
		in case we are in active recording we need to check that we don't
		return packet that is AFTER the current lastRecPacket.
		in order to prevent meta_clone internal API to call MDI again
		we supply this information up front, even if it will not be needed eventually
	*/
	metaStatus = MetaUtlGetPlayContextInfo(contextHandle, &playConInfo);
	META_GO(metaStatus == META_SUCCESS);

	metaStatus = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle,
											XTRUE,
											&masterConInfo);
	META_GO(metaStatus == META_SUCCESS);

	/*	In case it is not an active recording - metaClone will get
		an invalid value in lastRecPacket and will know not to use it */
	MetaUtlSetInvalidUI64(&lastRecPacket);
	if (masterConInfo.actionType & META_ACTION_TYPE_RECORD)
	{
		metaStatus = MetaIndexGetLastRecordedPacketAndTimeByMaster(
											masterConInfo.masterConHandle,
											&lastRecPacket,
											NULL);
		META_GO(metaStatus == META_SUCCESS);
	}

	metaStatus = MetaCloneConvertRelativePktToAbsolutePkt(contextHandle, packetNumber, lastRecPacket, &absPkt);

	META_GO(	(metaStatus == META_SUCCESS)
			||	(metaStatus == META_WARN_AFTER_END)
			||	(metaStatus == META_WARN_BEFORE_BEGIN));

	XI64Set(&packetNumber, &absPkt);
#endif

	tempStatus = MetaSupConvertPacket(contextHandle, packetNumber, pTime, pNewPacketNumber);
	if (	(tempStatus != META_SUCCESS)
		&&	(tempStatus != META_WARN_AFTER_END)
		&&	(tempStatus != META_WARN_BEFORE_BEGIN)
		)
	{
		metaStatus=tempStatus;
		META_GO_IMMEDIATE();
	}
	else if (tempStatus != META_SUCCESS)
	{
		metaStatus = tempStatus;
	}
	else
	{
		/* the returned status is META_SUCCESS */
	}

#ifdef META_BUILD_MHA
	/*	Change back to relative values before returning to caller */
	tempStatus = MetaCloneConvertAbsolutePktAndTimeToRelative(
												contextHandle,
												*pNewPacketNumber,
												*pTime,
												pNewPacketNumber,
												pTime);
	/*	Keep the original status (important in case of AFTER_END or BEFORE_BEGIN)	*/
	if (tempStatus != META_SUCCESS)
	{
		metaStatus = tempStatus;
	}
#endif

META_EXIT_POINT:

	META_PRINT_WARN_5( "Milestone : (con=%#x) packet=%s returning metaStatus=%d, time=%s, packet=%s",
		contextHandle,
		MetaUtlXi64ToHex(packetNumber, hex64Buffer),
		metaStatus,
		(pTime ? MetaUtlXi64ToHex(*pTime, hex64Buffer2) : "-"),
		(pNewPacketNumber ? MetaUtlXi64ToHex(*pNewPacketNumber, hex64Buffer3) : "-"));

	return(metaStatus);
#endif
}

/*===========================================================================*/
META_STATUS MetaGetNextEntriesByType	(META_CONTEXT			contextHandle,
										 unsigned int			requestedEntryCount,
										 META_ENTRY_TYPE		type,
										 META_CONDITION         *pCondition,
										 int                    timeOrigin,
										 META_TIME              timeOffset,
										 META_ENTRY			   *pEntryArray,
										 unsigned int		   *pReturnedEntryCount)
{
	META_DEBUG_DEFINE_FUNC("MetaGetNextEntriesByType");
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;
	META_PACKET_NUM			newPositionPcktNum;
#ifdef META_BUILD_MHA
	META_PACKET_NUM			segmentStartPkt;
	META_TIME				segmentStartTime;
	META_PACKET_NUM			segmentEndPkt;
	META_TIME				segmentEndTime;
	META_PACKET_NUM			segmentEndRelPkt;
	unsigned int			tempRetEntryCount;
	int						i;
	XBOOL					bContinueLoop;
	META_ENTRY			   	*pArray;
	unsigned int			segmentNum;
#endif
#ifdef HR20
	META_PACKET_NUM			polEndPacketNum;
	XI64					one64;
#endif
	unsigned int			populatedEntryCount;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	status = META_SUCCESS;

	META_ENSURE_PLAY(contextHandle);

	if (status == META_SUCCESS)
	{
		*pReturnedEntryCount = 0;

		/* In MHA, MetaSupConvertTime expects to get relative Time and returns absolute Packet */
		status = MetaSupConvertTime(contextHandle,
									timeOrigin,
									timeOffset,
									NULL,
									&newPositionPcktNum);
	}

	if (	(status == META_WARN_AFTER_END)
		||	(status == META_WARN_BEFORE_BEGIN)
		)
	{
		/* mask as success so we will continue on in function*/
		status = META_SUCCESS;
	}

	if (status == META_SUCCESS)
	{
		if (pCondition != NULL)
		{
			switch (pCondition->conditionType)
			{
#ifdef HR20
				case META_CONDITION_ADVISE_SCAN_MODE:
					do
					{
						status = MetaSupGetNextEntriesByTypePacketNum(contextHandle,
							requestedEntryCount,
							type,
							pCondition,
							&newPositionPcktNum,
							pEntryArray,
							pReturnedEntryCount,
							&populatedEntryCount);
						if (status == META_SUCCESS)
						{
							if (*pReturnedEntryCount < pCondition->conditionParams.scanMode.minEntryCount)
							{
								if ((status = MetaSupGetPolByPacketNum(contextHandle, newPositionPcktNum, NULL, NULL, &polEndPacketNum)) != META_SUCCESS)
								{
									META_PRINT_FATAL_1( "MetaGetNextEntriesByType failed to get pol for packet num =%s",
										MetaUtlXi64ToHex(newPositionPcktNum, hex64Buffer));
								}
								else
								{
									XI64SetLong(&one64, 0, 1);
									XI64Add(&newPositionPcktNum, &polEndPacketNum, &one64);
								}
							}
							/* if populatedEntryCount == 0, there are no entries at all so quit,
							if there are entries but non are valid for this query, try next KP */
						}
					} while (	(populatedEntryCount != 0)
						&& (*pReturnedEntryCount < pCondition->conditionParams.scanMode.minEntryCount)
						&& (status == META_SUCCESS)
						);
					break;
#endif
				default:
					META_PRINT_FATAL_1( "MetaGetNextEntriesByType conditionType: %d",
						pCondition->conditionType);
					status = META_FAILURE;
					break;
			}/* switch end */
		}/* if (pCondition != NULL) */

		else
		{
#ifdef META_BUILD_MHA
			status = MetaCloneGetSegmentBoundariesByPktOrTime(
													contextHandle,
													XFALSE,
													&newPositionPcktNum,
													NULL,
													&segmentStartPkt,
													&segmentStartTime,
													&segmentEndPkt,
													&segmentEndTime,
													&segmentNum);
			META_GO(status == META_SUCCESS);

			tempRetEntryCount = 0;
			bContinueLoop = XTRUE;
			pArray = pEntryArray;

			while (bContinueLoop == XTRUE)
			{
				pEntryArray += tempRetEntryCount;

				status = MetaSupGetNextEntriesByTypePacketNum(
														contextHandle,
														requestedEntryCount,
														type,
														pCondition,
														&newPositionPcktNum,
														pEntryArray,
														&tempRetEntryCount,
														&populatedEntryCount);
				META_GO(status == META_SUCCESS);
				*pReturnedEntryCount += tempRetEntryCount;

				if(MetaUtlTestInvalidUI64(&segmentEndPkt))
				{
					/*	This is an open segment (i.e. active recording), no need to
						continue the search and look for the next segment */
					bContinueLoop = XFALSE;
				}
				else if (tempRetEntryCount < requestedEntryCount)
				{
					/*	There MIGHT be is another segment, look for entries in this segment */
					segmentNum++;
					status = MetaCloneGetSegmentBoundariesBySegmentNum(
														contextHandle,
														segmentNum,
														&segmentStartPkt,
														&segmentStartTime,
														&segmentEndPkt,
														&segmentEndTime);
					META_GO(status == META_SUCCESS);

					if (!MetaUtlTestInvalidUI64(&segmentStartPkt))
					{
						XI64Set(&newPositionPcktNum, &segmentStartPkt);
						requestedEntryCount = requestedEntryCount - tempRetEntryCount;
					}
					else
					{
						bContinueLoop = XFALSE;
					}
				}
				else
				{
					bContinueLoop = XFALSE;
				}
			}	/*	while  */

			pEntryArray = pArray;

			/*	Convert all the returned entries packet and time to relative values */
			for (i = 0; i < *pReturnedEntryCount; i++, pEntryArray++)
			{
				status = MetaCloneConvertAbsolutePktAndTimeToRelative(contextHandle,
																	pEntryArray->packetNum,
																	pEntryArray->time,
																	&pEntryArray->packetNum,
																	&pEntryArray->time);
				META_GO(status == META_SUCCESS);
			}
#else
			status = MetaSupGetNextEntriesByTypePacketNum(	contextHandle,
															requestedEntryCount,
															type,
															pCondition,
															&newPositionPcktNum,
															pEntryArray,
															pReturnedEntryCount,
															&populatedEntryCount);
			META_GO(status == META_SUCCESS); /* This is mainly to silence thw wornings */
#endif
		}
	}/* if (status == META_SUCCESS) */

META_EXIT_POINT:

	META_PRINT_DEBUG_5(
					"MetaGetNextEntriesByType returning status=%d,"
					"con=0x%lx, origin=%d, offset=%s, returnCount=%d",
					status,
					contextHandle,
					timeOrigin,
					MetaUtlXi64ToHex(timeOffset, hex64Buffer),
					*pReturnedEntryCount);

	return (status);
#endif
}

/*===========================================================================*/
META_STATUS MetaGetPreviousEntriesByType	(META_CONTEXT			contextHandle,
											 unsigned int			requestedEntryCount,
											 META_ENTRY_TYPE		type,
											 META_CONDITION         *pCondition,
											 int                    timeOrigin,
											 META_TIME              timeOffset,
											 META_ENTRY			   *pEntryArray,
											 unsigned int		   *pReturnedEntryCount)
{
	META_DEBUG_DEFINE_FUNC("MetaGetPreviousEntriesByType");
#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS				status;
	META_PACKET_NUM			newPositionPcktNum;
#ifdef META_BUILD_MHA
	META_PACKET_NUM			segmentStartPkt;
	META_TIME				segmentStartTime;
	META_PACKET_NUM			segmentEndPkt;
	META_TIME				segmentEndTime;
	META_PACKET_NUM			segmentStartRelPkt;
	unsigned int			tempRetEntryCount;
	int						i;
	XBOOL					bContinueLoop;
	META_ENTRY				*pArray;
	unsigned int			segmentNum;
#endif
#ifdef HR20
	META_PACKET_NUM			polStartPacketNum;
	XI64					one64;
#endif
	unsigned int			populatedEntryCount;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	status = META_SUCCESS;

	META_ENSURE_PLAY(contextHandle);

	if (status == META_SUCCESS)
	{
		*pReturnedEntryCount = 0;

		/* In MHA, MetaSupConvertTime expects to get relative Time and returns absolute Packet */
		status = MetaSupConvertTime(contextHandle,
									timeOrigin,
									timeOffset,
									NULL,
									&newPositionPcktNum);
	}

	if (	(status == META_WARN_AFTER_END)
		||	(status == META_WARN_BEFORE_BEGIN)
		)
	{
		/* mask as success so we will continue on in function*/
		status = META_SUCCESS;
	}

	if (status == META_SUCCESS)
	{
		if (pCondition != NULL)
		{
			switch (pCondition->conditionType)
			{
#ifdef HR20
				case META_CONDITION_ADVISE_SCAN_MODE:
					do
					{
						status = MetaSupGetPreviousEntriesByTypePacketNum(contextHandle,
							requestedEntryCount,
							type,
							pCondition,
							&newPositionPcktNum,
							pEntryArray,
							pReturnedEntryCount,
							&populatedEntryCount);
						if (status == META_SUCCESS)
						{
							if (*pReturnedEntryCount < pCondition->conditionParams.scanMode.minEntryCount)
							{
								if ((status = MetaSupGetPolByPacketNum(contextHandle, newPositionPcktNum, NULL, &polStartPacketNum, NULL)) != META_SUCCESS)
								{
									META_PRINT_FATAL_1( "MetaGetPreviousEntriesByType failed to get pol for packet num =%s",
										MetaUtlXi64ToHex(newPositionPcktNum, hex64Buffer));
								}
								else
								{
									XI64SetLong(&one64, 0, 1);
									XI64Sub(&newPositionPcktNum, &polStartPacketNum, &one64);
								}
							}
						}
						/* if populatedEntryCount == 0, there are no entries at all so quit,
						if there are entries but non are valid for this query, try next KP */
					} while (	(populatedEntryCount != 0)
						&& (*pReturnedEntryCount < pCondition->conditionParams.scanMode.minEntryCount)
						&& (status == META_SUCCESS)
						);
					break;
#endif
				default:
					META_PRINT_FATAL_1( "MetaGetPreviousEntriesByType conditionType: %d",
						pCondition->conditionType);
					status = META_FAILURE;
					break;
			}/* switch end */
		}/* if (pCondition != NULL) */
		else
		{
#ifdef META_BUILD_MHA
			status = MetaCloneGetSegmentBoundariesByPktOrTime(
													contextHandle,
													XFALSE,
													&newPositionPcktNum,
													NULL,
													&segmentStartPkt,
													&segmentStartTime,
													&segmentEndPkt,
													&segmentEndTime,
													&segmentNum);
			META_GO(status == META_SUCCESS);

			tempRetEntryCount = 0;
			bContinueLoop = XTRUE;
			pArray = pEntryArray;

			while (bContinueLoop == XTRUE)
			{
				pEntryArray += tempRetEntryCount;

				status = MetaSupGetPreviousEntriesByTypePacketNum(
															contextHandle,
															requestedEntryCount,
															type,
															pCondition,
															&newPositionPcktNum,
															pEntryArray,
															&tempRetEntryCount,
															&populatedEntryCount);
				META_GO(status == META_SUCCESS);
				*pReturnedEntryCount += tempRetEntryCount;

				if(segmentNum == 0)
				{
					/*	This is the first segment, no need to continue the search and
						look for the previous segment */
					bContinueLoop = XFALSE;
				}
				else if (tempRetEntryCount < requestedEntryCount)
				{
					/*	There is another segment, look for entries in this segment */
					segmentNum--;
					status = MetaCloneGetSegmentBoundariesBySegmentNum(
																contextHandle,
																segmentNum,
																&segmentStartPkt,
																&segmentStartTime,
																&segmentEndPkt,
																&segmentEndTime);
					META_GO(status == META_SUCCESS);

					XI64Set(&newPositionPcktNum, &segmentEndPkt);
					requestedEntryCount = requestedEntryCount - tempRetEntryCount;
				}
				else
				{
					bContinueLoop = XFALSE;
				}
			}	/*	while  */

			pEntryArray = pArray;

			/*	Convert all the returned entries packet and time to relative values */
			for (i = 0; i < *pReturnedEntryCount; i++, pEntryArray++)
			{
				status = MetaCloneConvertAbsolutePktAndTimeToRelative(contextHandle,
																	pEntryArray->packetNum,
																	pEntryArray->time,
																	&pEntryArray->packetNum,
																	&pEntryArray->time);
				META_GO(status == META_SUCCESS);
			}
#else
			status = MetaSupGetPreviousEntriesByTypePacketNum(
														contextHandle,
														requestedEntryCount,
														type,
														pCondition,
														&newPositionPcktNum,
														pEntryArray,
														pReturnedEntryCount,
														&populatedEntryCount);
			META_GO(status == META_SUCCESS);

			/* CQ1587109: In case client askes PreviousEntries for iframe in time 0 and we have the following entries
				TimeBase: Time=0, Packet=0
				Iframe	: Time=0, Packet>0
				the conversion to packet will return 0 and so the function MetaSupGetPreviousEntriesByTypePacketNum will return 0 entries despite of an iframe
				being found in time 0. The following code checks for this case and return this iframe If found 	*/
			if (	(*pReturnedEntryCount==0)
				&&	(type & META_ENTRY_TYPE_IFRAME)
				&&	(XI64Equal0(&newPositionPcktNum)))
			{
				status = MetaSupGetNextEntriesByTypePacketNum(
														contextHandle,
														1,
														type,
														pCondition,
														&newPositionPcktNum,
														pEntryArray,
														pReturnedEntryCount,
														&populatedEntryCount);
				if (status != META_SUCCESS)
				{
					*pReturnedEntryCount=0;
					 META_PRINT_WARN_2("con=0x%lx: MetaSupGetNextEntriesByTypePacketNum returning status=%d,",contextHandle,status);
				}
				else if (	*pReturnedEntryCount == 1
						&& !XI64Equal0(&pEntryArray[0].time))
				{
					/* we found an iframe but it's not at time 0 - dont return it*/
					*pReturnedEntryCount=0;
				}
				else
				{
					/* We either found an iframe at time 0 or no iframe was found at all - return what you got from MetaSupGetNextEntriesByTypePacketNum */
				}
			}
#endif
		}
	}/* if (status == META_SUCCESS) */

META_EXIT_POINT:

	META_PRINT_DEBUG_5(
					"MetaGetPreviousEntriesByType returning status=%d,"
					"con=0x%lx, origin=%d, offset=%s, returnCount=%d",
					status,
					contextHandle,
					timeOrigin,
					MetaUtlXi64ToHex(timeOffset, hex64Buffer),
					*pReturnedEntryCount);

	return (status);

#endif
}

/*===========================================================================*/
#ifdef META_BUILD_LEGACY
META_STATUS MetaGetPlaybackPosition	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM	   *pCurrentPacketNumber,
									 META_TIME			   *pCurrentTime)
{
	META_DEBUG_DEFINE_FUNC("MetaGetPlaybackPosition	");

	META_STATUS				status;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	status = META_SUCCESS;

	META_ENSURE_PLAY(contextHandle);

	if (status == META_SUCCESS)
	{
		status = MetaSupGetPlaybackPosition(contextHandle, pCurrentPacketNumber, pCurrentTime);
		META_PRINT_DEBUG_5( "MetaGetPlayPosition (con=0x%lx): %s=%s, %s=%s",
			contextHandle,
			((pCurrentTime) ? "time" : "NULL"),
			((pCurrentTime) ? MetaUtlXi64ToHex(*pCurrentTime, hex64Buffer) : "0"),
			((pCurrentPacketNumber) ? "packet" : "NULL"),
			((pCurrentPacketNumber) ?  MetaUtlXi64ToHex(*pCurrentPacketNumber, hex64Buffer2) : "0"));
	}

	return(status);
}
#endif

/*===========================================================================*/
#ifdef META_BUILD_LEGACY
META_STATUS MetaGetPmtVarName(const char      **ppPmtVarName)
{
	*ppPmtVarName = pmtVariableName;
	return META_SUCCESS;
}
#endif

/******************** TEST FUNCTIONS ******************************************/

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaContextStat	(META_CONTEXT		contextHandle,
							 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaContextStat");

	META_PRINT_DEBUG_1( "%s", helloString);

	return(META_SUCCESS);
}
#endif

