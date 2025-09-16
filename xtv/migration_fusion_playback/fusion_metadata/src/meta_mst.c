/******************************************************************************
 *
 * meta_mst.c -- API MetaData Indexer / MediaStreamer source code
 *
 * This file contains the source code that implements the interface between the
 * MetaData Indexer and the MediaStreamer.
 *
 *
 *	last modified by Stephane Khelifi
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_mst.c"
static const char *helloString		= FILE_NAME;
#endif

#include <string.h>

#include "meta_def.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_sup.h"
#include "meta_mst.h"
#include "meta_rsp.h"
#include "meta_sri.h" /* for MetaSrvGetVideoEncodingType */
#ifdef META_BUILD_MHA
#include "meta_clone_int.h"
#endif

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_MST_FILE_ID, "META_MST");


/******************** TYPE DEFINITIONS ****************************************/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

/******************** MODULE-LEVEL DATA ***************************************/

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaMstInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaMstInit");

	META_PRINT_DEBUG_1( "%s", helloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
#endif

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaMstConvertTime	(META_CONTEXT			contextHandle,
							 int					timeOrigin,
							 META_TIME				timeOffset,
							 META_TIME			   *pNewTime,
							 META_PACKET_NUM	   *pPacketNumber)
{
	META_DEBUG_DEFINE_FUNC("MetaMstConvertTime");

	META_STATUS				status;
#ifdef META_BUILD_MHA
	META_STATUS				tempStatus;
#endif

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	status = META_SUCCESS;

	META_ENSURE_PLAY(contextHandle);

	if (status == META_SUCCESS)
	{
		META_PRINT_DEBUG_3( "con=%lx, origin=%d, offset=%s)",
					  contextHandle,
					  timeOrigin,
					  MetaUtlXi64ToHex(timeOffset, hex64Buffer));

		/* In MHA, MetaSupConvertTime expects to get relative Time and returns absolute Packet */
		status = MetaSupConvertTime(contextHandle, timeOrigin, timeOffset, pNewTime, pPacketNumber);
	}

#ifdef META_BUILD_MHA
	if (	(status == META_SUCCESS)
		||	(status == META_WARN_AFTER_END)
		||	(status == META_WARN_BEFORE_BEGIN)
		)
	{
	    /*	Change back to relative values before returning to caller */
	    tempStatus = MetaCloneConvertAbsolutePktAndTimeToRelative(
												    contextHandle,
												    *pPacketNumber,
												    *pNewTime,
												    pPacketNumber,
												    pNewTime);
	    /*	Keep the original status (important in case of AFTER_END or BEFORE_BEGIN)	*/
	    if (tempStatus != META_SUCCESS)
	    {
		    status = tempStatus;
	    }
	}
#endif

	return(status);

#endif
}

#ifdef META_BUILD_FUSION
/*===========================================================================*/
META_STATUS MetaMstSetNumberOfAddedPackets (META_CONTEXT		contextHandle,
											META_PACKET_NUM		lastOrigRecordedPkt,
											META_PACKET_NUM     numPktsAdded)
{
	META_DEBUG_DEFINE_FUNC("MetaMstSetNumberOfAddedPackets");

	META_STATUS				status;
	META_PACKET_NUM			lastPktBeforePadding;
	META_PACKET_NUM			lastPktAfterPadding;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	status = META_SUCCESS;

	META_ENSURE_MASTER(contextHandle);

	if (status == META_SUCCESS)
	{
		META_PRINT_DEBUG_3( "con=%lx,"
					"lastOrigRecordedPkt=%s, numPktsAdded=%s",
					  contextHandle,
					  MetaUtlXi64ToHex(lastOrigRecordedPkt, hex64Buffer),
					  MetaUtlXi64ToHex(numPktsAdded, hex64Buffer2));

		/* Update meta_ind */
		status = MetaIndexSetNumPacketsToAdd(	contextHandle,
												lastOrigRecordedPkt,
												numPktsAdded,
												&lastPktBeforePadding,
												&lastPktAfterPadding);
		if (status == META_SUCCESS)
		{
			status = MetaVarUpdateAppendPacketOffset(contextHandle,
													 lastPktBeforePadding,
													 lastPktAfterPadding);
		}
	}

	return(status);
}
#endif /* META_BUILD_FUSION */

/*===========================================================================*/
META_STATUS MetaMstGetLastRecordedPacketAndTime	(META_CONTEXT		contextHandle,
												 META_PACKET_NUM	*pLastPacket,
												 META_TIME			*pLastTime)
{
	META_DEBUG_DEFINE_FUNC("MetaMstGetLastRecordedPacketAndTime");

	META_STATUS				status;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	status = META_SUCCESS;

	META_ENSURE_MASTER(contextHandle);

	if (status == META_SUCCESS)
	{
		status = MetaIndexGetLastRecordedPacketAndTimeByMaster(
														contextHandle,
														pLastPacket,
														pLastTime);

		META_PRINT_DEBUG_3( "con=%lx,"
					"lastPacket=%s, lastTime=%s",
					  contextHandle,
					  MetaUtlXi64ToHex(*pLastPacket, hex64Buffer),
					  MetaUtlXi64ToHex(*pLastTime, hex64Buffer2));
	}

	return(status);
}


#if (defined META_BUILD_FUSION) || (defined META_BUILD_CUNIT)
/*===========================================================================*/
META_STATUS MetaMstTruncateByPacket	(META_CONTEXT		contextHandle,
									 META_PACKET_NUM	lastPacket,
									 META_TIME			*pLastTime)
{
	META_DEBUG_DEFINE_FUNC("MetaMstTruncateByPacket");

	META_STATUS		status;
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	status = META_SUCCESS;

	META_ENSURE_MASTER(contextHandle);

	if (status == META_SUCCESS)
	{
		META_PRINT_DEBUG_2( "con=%lx,"
					  "lastPacket=%s",
					  contextHandle,
					  MetaUtlXi64ToHex(lastPacket, hex64Buffer));

		status = MetaSupTruncateByPacket(contextHandle, lastPacket, pLastTime);
	}

	return(status);
}

#endif /* META_BUILD_FUSION */

#ifdef META_BUILD_MHA
META_STATUS MetaMstReportPlaybackSpeed	(META_CONTEXT		contextHandle,
										 int				playbackSpeed)
{
	/* 	only needed by meta_ver, and in MHA all recording are clear, no need to implement
		in case of merging XTV6 code base - need to implement this API	*/
	return META_SUCCESS;
}
#endif

/*===========================================================================*/
META_STATUS MetaMstGetSupportedFeatures(
						_in_  META_CONTEXT    playConHandle,
					    _out_ int             *pFeaturesVersion, /* future use. for now 0 */
					    _out_ XULONG          *pFeaturesBitmask)
{
	META_DEBUG_DEFINE_FUNC("MetaMstGetSupportedFeatures");

	META_STATUS						metaStatus;
	META_ENTRY_TYPE					entryTypeMask;
	XBOOL							bIframeIndexingSupported;
	XBOOL							bPtsIndexingSupported;
	META_ENCODING_STREAM_TYPE		encType;

	*pFeaturesBitmask = 0U;
	*pFeaturesVersion = 0; /* future use. for now 0 */
	bIframeIndexingSupported 	= XFALSE;
	bPtsIndexingSupported		= XFALSE;

	metaStatus = MetaIndexGetRecordedEntryTypes (playConHandle, &entryTypeMask);
	META_GO(metaStatus == META_SUCCESS);


	/*	MSCQ1085671:MDI:MetaMstGetSupportedFeatures called when no records exist and returns an error:
	  *	When near live playback is starting, and no records exist yet, supported features will be acquired from the RASP capabilites.
	  *	This will happen if (entryTypeMask == META_ENTRY_TYPE_UNDEFINED) and (metaStatus == META_SUCCESS)
	  */
	if (entryTypeMask == META_ENTRY_TYPE_UNDEFINED)
	{
		/*	Since MS calls this API each playback, we need to check
			the encoding type per context.
			We assume the following:
			If this is MPEG2 - return the config file settings, i.e the rasp caps
			If this is MPEG4 - iframe indexing is supported.
			If this is Audio only - I-frame indexing is NOT supported :-)	*/
		metaStatus = MetaSrvGetVideoEncodingType(playConHandle, &encType);
		META_GO_ERROR_1(metaStatus == META_SUCCESS,
						"MetaMwGetEncodingStreamType failed for con=0x%lx",playConHandle);

		switch(encType)
		{
			case META_ENCODING_STREAM_UNDEF:
			{
				metaStatus = META_FAILURE;
				META_PRINT_FATAL_1( "Encoding Stream is unknown, p.con=0x%lx",playConHandle);
				META_GO_IMMEDIATE();
			}
			break;
			case META_ENCODING_STREAM_MPEG2:
#ifdef META_BUILD_ES_PES_INDEXING
			{
				metaStatus = MetaRspIsIframeIndexingSupported(&bIframeIndexingSupported);
				META_GO_ERROR_2(metaStatus == META_SUCCESS,
								"MetaRspIsIframeIndexingSupported p.con=0x%lx returned status = %d",
								playConHandle,
								metaStatus);

				if (bIframeIndexingSupported == XTRUE)
				{
					entryTypeMask |= (META_ENTRY_TYPE_IFRAME | META_ENTRY_TYPE_APOINT);
				}
			}
#endif
 			break;
			case META_ENCODING_STREAM_AVC:
			{
				entryTypeMask |= (META_ENTRY_TYPE_IFRAME | META_ENTRY_TYPE_APOINT);
			}
			break;
			case META_ENCODING_STREAM_AUDIO:
			break;
			default:
			{
				metaStatus = META_FAILURE;
				META_PRINT_ERROR_2(
					"MetaSrvGetVideoEncodingType returned unknown encType=%u for p.con=0x%lx",
					encType,
					playConHandle);
				META_GO_IMMEDIATE();
			}
		}

		/* meta_idv.c is always compiled, MPEG2 and AUDIO modules for ES_PES_INDEXING
		    are not always compiled */
		if 	(	(encType == META_ENCODING_STREAM_AVC)
#ifdef META_BUILD_ES_PES_INDEXING
			||	(encType == META_ENCODING_STREAM_MPEG2)
			||	(encType == META_ENCODING_STREAM_AUDIO)
#endif
			)
		{
			metaStatus = MetaRspIsPtsIndexingSupported(&bPtsIndexingSupported);
			META_GO_ERROR_2(metaStatus == META_SUCCESS,
							"MetaRspIsPtsIndexingSupported con=0x%lx returned status = %d",
							playConHandle,
							metaStatus);
			if (bPtsIndexingSupported == XTRUE)
			{
				entryTypeMask |= META_ENTRY_TYPE_PTS;
			}
		}
	}

	if (entryTypeMask & (META_ENTRY_TYPE_IFRAME | META_ENTRY_TYPE_APOINT))
	{
			*pFeaturesBitmask |= META_FEATURE_IFRAME_INDEXING;
	}

	if (entryTypeMask & META_ENTRY_TYPE_PTS)
	{
		*pFeaturesBitmask |= META_FEATURE_PTS_INDEXING;
	}

META_EXIT_POINT:
	META_PRINT_DEBUG_3(
				"returned metaStatus=%d, *pFeaturesBitmask=0x%lx, *pFeaturesVersion=%d",
				metaStatus,
				*pFeaturesBitmask			,
				*pFeaturesVersion);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMstConvertPtsToTimeAndPacket (
						_in_  META_CONTEXT        	contextHandle,
					   	_in_  META_PTS             	*pPts,
					   	_in_  META_PLAYBACK_ORIGIN     	origin,
					   	_in_  META_TIME           	*pTimeOffset, /* time relative to origin (pos/neg) */
					   	_in_  META_PACKET_NUM     	*pPacketOffset, /* packet relative to origin (pos/neg) */
					   	_in_  XBOOL               	isSearchForward, /* XTRUE=search forwards, XFALSE=backward */
					   	_in_  XULONG				maxSearchTime, /* how long to search from origin point */
					   	_out_ META_TIME          	*pOutTime,
					   	_out_ META_PACKET_NUM    	*pOutPacketNumber)

{
	META_DEBUG_DEFINE_FUNC("MetaMstConvertPtsToTimeAndPacket");

	META_STATUS	metaStatus;
#ifdef META_BUILD_ES_PES_INDEXING

#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_DEBUG_4("con=0x%lx, *pPts=%s, direction=%s, maxSearchTime=%lu",
					contextHandle,
					MetaUtlXi64ToHex(*pPts, hex64Buffer),
					(isSearchForward==XTRUE)?"forward":"backward",
					maxSearchTime);

	metaStatus = META_SUCCESS;

	if (origin != META_PLAYBACK_ORIGIN_INJECTION_POSITION)
	{
		META_PRINT_WARN_1( "origin = %d not currently supported",
					  origin);

		metaStatus = META_FAIL_INVALID_PARAM;
	}

	if (	(pOutTime == NULL)
		&&	(pOutPacketNumber == NULL)
		)
	{
		META_PRINT_WARN_0( "pOutTime and pOutPacketNumber mustn’t be both null");
		metaStatus = META_FAIL_INVALID_PARAM;
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSupConvertPtsToTimeAndPacket(contextHandle,
											pPts,
											origin,
											pTimeOffset,
											pPacketOffset,
											isSearchForward,
											maxSearchTime,
											pOutTime,
											pOutPacketNumber);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_2( "MetaSupConvertPtsToTimeAndPacket con=0x%lx returned status = %d",
						  contextHandle,
						  metaStatus);
		}
		else
		{
			META_PRINT_DEBUG_2("pOutTime=%s, pOutPacketNumber=%s",
							MetaUtlXi64ToHex(*pOutTime, hex64Buffer),
							MetaUtlXi64ToHex(*pOutPacketNumber, hex64Buffer2));
		}
	}
#else
	META_PRINT_ERROR_0( "MDI API for MetaMstConvertPtsToTimeAndPacket isn't supported in this profile");
	metaStatus = META_FAILURE;
#endif
	return(metaStatus);
}

#ifdef META_BUILD_ES_PES_INDEXING
/*===========================================================================*/
META_STATUS MetaMstConvertPositionToPts (_in_  META_CONTEXT        contextHandle,
				      _in_  META_ORIGIN         origin,
				      _in_  META_TIME           *pTimeOffset,
				      _in_  META_PACKET_NUM     *pPacketOffset,
				      _out_ XI64                *pPts)

{
	META_DEBUG_DEFINE_FUNC("MetaMstConvertPositionToPts");

	/* Currently not supported */

	META_PRINT_WARN_0( "This function is currently not supported!");

	return(META_FAILURE);
}
#endif
#ifdef META_RASP_SHARING
/*===========================================================================*/
META_STATUS MetaMstCoordinateFirstAvailablePacket (
						_in_  	META_CONTEXT 	   	contextHandle,
						_in_  	META_PACKET_NUM	   	*pSuggestedPacket,
						_in_  	XULONG 				pktInterval,
						_out_	META_PACKET_NUM 	*pFinalPacket)
{
	META_DEBUG_DEFINE_FUNC("MetaMstCoordinateFirstAvailablePacket");

	META_STATUS 	status;

	META_PRINT_DEBUG_3( "con=0x%lx, MS suggested packet=%d, MS interval=%d",
		  contextHandle,
		  *pSuggestedPacket,
		  pktInterval);

	status = META_SUCCESS;

	META_ENSURE_MASTER(contextHandle);

	if (status == META_SUCCESS)
	{
		status = MetaRspCoordinateFirstAvailablePacket( contextHandle,
														pSuggestedPacket,
														pktInterval,
														pFinalPacket);

		META_PRINT_DEBUG_2( "MetaRspCoordinateFirstAvailablePacket stat=%s, final packet=0x%lx",
					  ((status == META_SUCCESS) ? "META_SUCCESS" : "META_FAILURE"),
					  *pFinalPacket);
	}

	return(status);
}
#endif

#ifdef META_RASP_SHARING
/*===========================================================================*/
META_STATUS MetaMstStopRecAtLastRaspEvent (
						_in_	META_CONTEXT				contextHandle,
						_in_	META_FN_STOP_PACKET_NOTIFY	fnStopPacketNotify)
{
	META_DEBUG_DEFINE_FUNC("MetaMstStopRecAtLastRaspEvent");

	META_STATUS 	status;

	META_PRINT_DEBUG_1( "con=0x%lx", contextHandle);

	status = META_SUCCESS;

	META_ENSURE_MASTER(contextHandle);

	if (status == META_SUCCESS)
	{
		status = MetaRspStopRecAtLastRaspEvent( contextHandle,
												fnStopPacketNotify);
	}

	return(status);
}
#endif

