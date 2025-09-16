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
#include <stdio.h>		/* to call data formatting functions */

#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_sup.h"
#include "meta_mst.h"
#include "meta_rsp.h"
#include "meta_sri.h"

/******************** TYPE DEFINITIONS ****************************************/
typedef struct _MST_MASTER_CONTEXT
{
	META_CONTEXT		masterConHandle;
	META_TIME			timeOffset;
	META_PACKET_NUM		packetNumber;
} MST_MASTER_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/
static META_STATUS getMasterContext	(META_CONTEXT			masterConHandle,
									 MST_MASTER_CONTEXT		**ppMasterContext);

static void startRecordNotify (META_CONTEXT           contextHandle,                                    
							   XCONNECTION            connectionHandle,
							   META_FILE_DIR		  src_url);

static void stopRecordNotify	(META_CONTEXT			contextHandle);
/******************** MODULE-LEVEL DATA ***************************************/

static MST_MASTER_CONTEXT		MstMasterContext[META_MAX_CONTEXTS];

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
#endif

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaMstInit	(void)
{
	int			i;
	META_STATUS	metaStauts;

	META_PRINT_1  (moduleDebug, "%s", helloString);

	/* Initialize the Context Descriptors */
	for (i = 0U; i < META_MAX_CONTEXTS; i++)
	{
		MstMasterContext[i].masterConHandle = META_NULL_HANDLE;		
	}

	if ((metaStauts = MetaRegAppRecordNotify(startRecordNotify, stopRecordNotify)) != META_SUCCESS)
	{
		META_PRINT_1( META_MESSAGE_ERROR, "MetaRegAppRecordNotify returned status %d", metaStauts);
		return(metaStauts);
	}

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaMstConvertTime	(META_CONTEXT			contextHandle,
							 int					timeOrigin,
							 META_TIME				timeOffset,
							 META_TIME			   *pNewTime,
							 META_PACKET_NUM	   *pPacketNumber)
{
	META_STATUS  status;	

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif
	META_ENSURE_PLAY(contextHandle);

	META_PRINT_3  (moduleDebug, "MetaMstConvertTime(con=%#x, origin=%d, offset=%s)",
				  contextHandle,
				  timeOrigin,
				  MetaUtlXi64ToHex(timeOffset, hex64Buffer));

	status = MetaSupConvertTime(contextHandle, timeOrigin, timeOffset, pNewTime, pPacketNumber);

	return(status);

#endif
}

/*===========================================================================*/
META_STATUS MetaMstReportPlaybackSpeed	(META_CONTEXT		contextHandle,
										 int				playbackSpeed)
{
	META_STATUS  status;

	META_ENSURE_PLAY(contextHandle);

	META_PRINT_2 (moduleDebug, "MetaMstReportPlaybackSpeed(con=%#x, speed=%d)",
				  contextHandle,
				  playbackSpeed);

	/* For MS, we don't reset the request range */
	status = MetaSupNotifyPlaySpeedReport(contextHandle, playbackSpeed, XFALSE);

	return(status);
}

/*===========================================================================*/
META_STATUS MetaMstGetSupportedFeatures(
						_in_  META_CONTEXT    playConHandle,
					    _out_ int             *pFeaturesVersion, /* future use. for now 0 */
					    _out_ XULONG          *pFeaturesBitmask)
{
	META_STATUS					metaStatus;
	META_ENTRY_TYPE				entryTypeMask;
	XBOOL						bIframeIndexingSupported;
	XBOOL						bPtsIndexingSupported;
	META_ENCODING_STREAM_TYPE	encType;
	PLAY_CONTEXT_INFO			playConInfo;
	
	*pFeaturesBitmask = 0U;
	*pFeaturesVersion = 0; /* future use. for now 0 */
	bIframeIndexingSupported 	= XFALSE;
	bPtsIndexingSupported		= XFALSE;

	metaStatus = MetaIndexGetRecordedEntryTypes (playConHandle, &entryTypeMask);
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSrvGetEncodingType(playConHandle, &encType);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_1(	META_MESSAGE_ERROR, 
							"MetaSrvGetEncodingType failed for playConHandle=0x%x", 
							playConHandle);
		}
	}
	/*	MSCQ1091755: CLONE of 1085671: MDI:MetaMstGetSupportedFeatures called when no records exist and returns an error:
	  * When near live playback is starting, and no records exist yet, supported features will be acquired from the RASP capabilites.
	  * This will happen if (entryTypeMask == META_ENTRY_TYPE_UNDEFINED) and (metaStatus == META_SUCCESS)
	  */
	if (metaStatus == META_SUCCESS && entryTypeMask == META_ENTRY_TYPE_UNDEFINED)
	{
		/*	Since MS calls this API each playback, we need to check 
			the encoding type per context.
			We assume the following:
			If this is MPEG2 - return the config file settings, i.e the rasp caps
			If this is MPEG4 - iframe indexing is supported.
			If this is Audio only - I-frame indexing is NOT supported :-)	*/
		metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_1(META_MESSAGE_ERROR, "MetaUtlGetPlayContextInfo failed for con=0x%x", playConHandle);
		}

		if (metaStatus == META_SUCCESS)
		{
			switch(encType)
			{		
				case META_ENCODING_STREAM_UNDEF:
				{
					metaStatus = META_FAILURE;
					META_PRINT_1( META_MESSAGE_ERROR, "Encoding Stream is unknown, p.con=0x%x", playConHandle);
				}
				break;
				case META_ENCODING_STREAM_MPEG2:
#ifdef META_BUILD_ES_PES_INDEXING
				{
					metaStatus = MetaRspIsIframeIndexingSupported(&bIframeIndexingSupported);
					if (metaStatus != META_SUCCESS)
					{
						META_PRINT_2(	META_MESSAGE_ERROR,
										"MetaRspIsIframeIndexingSupported p.con=0x%x returned status = %d",
										playConHandle,
										metaStatus);
					}
					else if (bIframeIndexingSupported == XTRUE)
					{
						entryTypeMask |= (META_ENTRY_TYPE_IFRAME | META_ENTRY_TYPE_APOINT);
					}
				}
#endif
				break;
				case META_ENCODING_STREAM_AVC:
				case META_ENCODING_STREAM_HEVC:
				{
					entryTypeMask |= (META_ENTRY_TYPE_IFRAME | META_ENTRY_TYPE_APOINT);
				}
				break;
				case META_ENCODING_STREAM_AUDIO:
				break;
				default:
				{
					metaStatus = META_FAILURE;
					META_PRINT_2( 	META_MESSAGE_ERROR,
									"MetaSrvGetVideoEncodingType returned unknown encType=%d for p.con=0x%x",
									playConHandle,
									encType);
				}
			}
		}

	
		/* meta_idv.c is always compiled, MPEG2 and AUDIO modules for ES_PES_INDEXING
			are not always compiled */
		if	(	(metaStatus == META_SUCCESS)
			 &&	(	((encType == META_ENCODING_STREAM_AVC) || (encType == META_ENCODING_STREAM_HEVC))
#ifdef META_BUILD_ES_PES_INDEXING
			 	||	(encType == META_ENCODING_STREAM_MPEG2)
			 	||	(encType == META_ENCODING_STREAM_AUDIO)
#endif
				)
			)
		{
			metaStatus = MetaRspIsPtsIndexingSupported(&bPtsIndexingSupported);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_2(	META_MESSAGE_ERROR,
								"MetaRspIsPtsIndexingSupported con=0x%x returned status = %d",
								playConHandle,
								metaStatus);
			}
			else if (bPtsIndexingSupported == XTRUE)
			{
				entryTypeMask |= META_ENTRY_TYPE_PTS;
			}
		}
	
	}

	/* MSCQ1579534: EVOLUTION requirement is for MPEG-2 assets irrespective of type of indexes (I FRAME /TIME based) stored in metadata.
		MDI needs to report to MS that only TIME based indexing is supported case  */
	if (metaStatus == META_SUCCESS )
	{
#ifndef META_BUILD_ES_PES_INDEXING		
		if ((encType == META_ENCODING_STREAM_AVC) || (encType == META_ENCODING_STREAM_HEVC))
		{
#endif
			if (entryTypeMask & (META_ENTRY_TYPE_IFRAME | META_ENTRY_TYPE_APOINT))
			{
				*pFeaturesBitmask |= META_FEATURE_IFRAME_INDEXING;
			}

			if (entryTypeMask & META_ENTRY_TYPE_PTS)
			{
				*pFeaturesBitmask |= META_FEATURE_PTS_INDEXING;
			}
#ifndef META_BUILD_ES_PES_INDEXING		
		}
#endif
	}

	META_PRINT_3(
			moduleDebug,
			"returned metaStatus=%d, *pFeaturesBitmask=%#x, *pFeaturesVersion=%d",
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
	META_STATUS		metaStatus;
	XI64			zero64;
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
#endif

	metaStatus = META_SUCCESS;
	XI64SetLong(&zero64, 0, 0);

	META_PRINT_4(moduleDebug,
				"MetaMstConvertPtsToTimeAndPacket: con=%#x, *pPts=%s, "
				"origin=%d, maxSearchTime=%lu",
				contextHandle,
				MetaUtlXi64ToHex(*pPts, hex64Buffer),
				origin,
				maxSearchTime);

	if (origin != META_PLAYBACK_ORIGIN_INJECTION_POSITION)
	{
		META_PRINT_1(META_MESSAGE_ERROR, 
			"MetaMstConvertPtsToTimeAndPacket: origin = %d "
			"not currently supported", 
			origin);

		metaStatus = META_FAIL_INVALID_PARAM;
	}

	if (isSearchForward != XFALSE)
	{
		META_PRINT_1(META_MESSAGE_ERROR, 
					"MetaMstConvertPtsToTimeAndPacket: isSearchForward = %s "
					"not currently supported",
					isSearchForward==XTRUE?"XTRUE":"XFALSE");

		metaStatus = META_FAIL_INVALID_PARAM;
	}

	if (	(pTimeOffset == NULL)
		&&	(pPacketOffset == NULL)
		)
	{
		META_PRINT_0(META_MESSAGE_ERROR, 
					"MetaMstConvertPtsToTimeAndPacket: pTimeOffset and "
					"pPacketOffset cannot both be NULL");
		metaStatus = META_FAIL_INVALID_PARAM;
	}

	if (	(pTimeOffset != NULL)
		&&	(pPacketOffset != NULL)
		)
	{
		META_PRINT_0(META_MESSAGE_ERROR,
					"MetaMstConvertPtsToTimeAndPacket: Only one of pTimeOffset "
					"and pPacketOffset can have a "
					"value, the other must be NULL");
		metaStatus = META_FAIL_INVALID_PARAM;
	}

	if (	(pTimeOffset != NULL)
		&&	(!(XI64Equal(pTimeOffset, &zero64)))
		)
	{
		META_PRINT_0(META_MESSAGE_ERROR, 
					"MetaMstConvertPtsToTimeAndPacket: if pTimeOffset is not "
					"null, it must be 0");
		metaStatus = META_FAIL_INVALID_PARAM;
	}

	if (	(pPacketOffset != NULL)
		&&	(!(XI64Equal(pPacketOffset, &zero64)))
		)
	{
		META_PRINT_0(META_MESSAGE_ERROR, 
					"MetaMstConvertPtsToTimeAndPacket: if pPacketOffset is not null, it must be 0");
		metaStatus = META_FAIL_INVALID_PARAM;
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSupConvertPtsToTimeAndPacket(
											contextHandle,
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
			META_PRINT_2(META_MESSAGE_ERROR,
						"MetaMstConvertPtsToTimeAndPacket: MetaSupConvertPtsToTimeAndPacket"
						"con=%#x returned status = %d",
						contextHandle,
						metaStatus);
		}		
		else
		{
			META_PRINT_2(moduleDebug,
						"MetaMstConvertPtsToTimeAndPacket: pOutTime=%s, pOutPacketNumber=%s",
						MetaUtlXi64ToHex(*pOutTime, hex64Buffer),
						MetaUtlXi64ToHex(*pOutPacketNumber, hex64Buffer2));			
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMstConvertPositionToPts (_in_  META_CONTEXT        contextHandle,
				      _in_  META_ORIGIN         origin, 
				      _in_  META_TIME           *pTimeOffset, 
				      _in_  META_PACKET_NUM     *pPacketOffset,
				      _out_ XI64                *pPts)
{

	/* UNUSED_ARGUMENT macro bellow is intended to silence the compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(contextHandle);
	UNUSED_ARGUMENT(origin);
	UNUSED_ARGUMENT(pTimeOffset);
	UNUSED_ARGUMENT(pPacketOffset);
	UNUSED_ARGUMENT(pPts);

	/* Currently not supported */
	META_PRINT_0 (META_MESSAGE_FATAL,"MetaMstConvertPositionToPts is currently not supported!");

	return(META_FAILURE);
}

/*===========================================================================*/
META_STATUS MetaMstRecordIndexEntry (
							_in_	 META_CONTEXT			contextHandle,
							_in_	 META_TIME				timeOffset,
							_in_	 META_PACKET_NUM		packetNumber,
							_in_	 META_ENTRY_TYPE		type,
							_in_	 XULONG 				frameLength,
							_in_	 XBOOL					isLast)
{
	META_STATUS 		status;
	MST_MASTER_CONTEXT	*pMasterContext;	
	META_PACKET_NUM		lastRecordedPacket;
	META_TIME			lastRecordedTime;
	XI64				invalid64;
	XI64				zero64;
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	META_HEX64			hex64Buffer3;
	META_HEX64			hex64Buffer4;
#endif

	status = META_SUCCESS;
	MetaUtlSetInvalidUI64(&invalid64);	
	XI64SetLong(&zero64, 0, 0);

	META_ENSURE_MASTER(contextHandle);
	status = getMasterContext(contextHandle, &pMasterContext);
	if (status != META_SUCCESS)
	{
		META_PRINT_1(META_MESSAGE_ERROR, "con=0x%lx getMasterContext returned an error", contextHandle);
		return status;
	}
	
/* if it's the first event and it is not 0,0 then store manually at 0,0 */
/* 1. MetaIndexWasFirstEntryRecordedAfterStart */
/* 2. If it is true, call MetaIndexrecordEntry with params passed from MS */
/* 3. If false, call MetaIndexrecordEntry with packet=0,time=0 and then again call MetaIndexrecordEntry with packet, time passed from MS */

	XBOOL bFirstEntryWasRecorded = XFALSE;
	status = MetaIndexWasFirstEntryRecordedAfterStart(
		contextHandle,
		&bFirstEntryWasRecorded);
	if (status != META_SUCCESS)
	{
		META_PRINT_1(META_MESSAGE_ERROR,
					 "meta_mst MetaMstRecordIndexEntry (con=%u): MetaIndexWasFirstEntryRecordedAfterStart failed.",
					 contextHandle);
	}
	else if(bFirstEntryWasRecorded == XFALSE)
	{

		if (MetaIndexRecordEntry (contextHandle,
								  zero64,
								  zero64,
								  (XULONG)META_ENTRY_TYPE_TIME,
								  0U,
								  invalid64) != META_SUCCESS)
		{
			META_PRINT_1  (META_MESSAGE_ERROR, "meta_mst MetaMstRecordIndexEntry (con=%#x): failed to record the first event.",
						   contextHandle);
		}
		else
		{
			pMasterContext->packetNumber = zero64;
			pMasterContext->timeOffset = zero64;
		}
	}
	else /*  do nothing */ 
	{
/* 		META_PRINT_1(moduleDebug, */
/* 					 "meta_mst MetaMstRecordIndexEntry (con=%#x): bFirstEntryWasRecorded is XTRUE, " */
/* 					 "not saving time base entry at packet zero", */
/* 					 contextHandle); */
	}

	if (isLast == XTRUE)
	{
		lastRecordedPacket = pMasterContext->packetNumber;
		lastRecordedTime = pMasterContext->timeOffset;	
		
		if (!XI64Equal(&packetNumber, &lastRecordedPacket))			
		{
			status = MetaIndexRecordEntry(	contextHandle, 
											timeOffset, 
											packetNumber, 
											type, 
											frameLength, 
											invalid64);
			if (status != META_SUCCESS)
			{
				META_PRINT_1(META_MESSAGE_ERROR, "con=0x%lx MetaIndexRecordEntry returned an error", contextHandle);
				return status;
			}

			META_PRINT_3(META_MESSAGE_DEBUG, "con=0x%x MS last event recorded. Packet = %s, Time = %s.",
								contextHandle,
								MetaUtlXi64ToHex(packetNumber, hex64Buffer),
								MetaUtlXi64ToHex(timeOffset, hex64Buffer2));
		}
		else
		{
			META_PRINT_3(META_MESSAGE_DEBUG,
						"con=0x%x MS last event recorded skipped, cause packet has been saved previously. Packet = %s, Time = %s.",
						contextHandle,
						MetaUtlXi64ToHex(packetNumber, hex64Buffer),
						MetaUtlXi64ToHex(timeOffset, hex64Buffer2));
		}
	}
	else
	{
		if ((XI64GR(&packetNumber, &(pMasterContext->packetNumber)))
			&&(XI64GE(&timeOffset, &(pMasterContext->timeOffset))))
		{
			status = MetaIndexRecordEntry(	contextHandle, 
											timeOffset, 
											packetNumber, 
											type, 
											frameLength, 
											invalid64);
			if (status != META_SUCCESS)
			{
				META_PRINT_3(META_MESSAGE_ERROR, "con=0x%x MetaIndexRecordEntry returned an error. Packet = %s, Time = %s",
							 contextHandle,
							 MetaUtlXi64ToHex(packetNumber, hex64Buffer),
							 MetaUtlXi64ToHex(timeOffset, hex64Buffer2));
				return status;
			}

			pMasterContext->packetNumber = packetNumber;
			pMasterContext->timeOffset = timeOffset;
		}
		else
		{
			META_PRINT_5(META_MESSAGE_ERROR, "con=0x%x Packet value is not grater than previous / Time value is not grater or equal than previous. "
						 "Packet = %s, Time = %s. Previous packet = %s, Previous time = %s",
						 contextHandle,
						 MetaUtlXi64ToHex(packetNumber, hex64Buffer),
						 MetaUtlXi64ToHex(timeOffset, hex64Buffer2),
						 MetaUtlXi64ToHex(pMasterContext->packetNumber, hex64Buffer3),
						 MetaUtlXi64ToHex(pMasterContext->timeOffset, hex64Buffer4));
			return META_FAILURE;
		}
		META_PRINT_3(META_MESSAGE_DEBUG, "con=0x%x MS event received. Packet = %s, Time = %s.",
					contextHandle,
					MetaUtlXi64ToHex(packetNumber, hex64Buffer),
					MetaUtlXi64ToHex(timeOffset, hex64Buffer2));
	}

	return(status);
}

/******************************************************************************
*
* getMasterContext -- get pointer to a Master Context
*
* This function returns a pointer to a Master Context Descriptor, after 
* checking that the Master Context Handle is valid. 
*
* INPUTS
*		masterConHandle		Master Context number
*
* OUTPUTS
*		returns			META_SUCCESS if successful,
*						failure status if an error occurred
*		ppMasterContext		-> Context Master Descriptor if successful
*
******************************************************************************/
static META_STATUS getMasterContext(META_CONTEXT			masterConHandle,
									MST_MASTER_CONTEXT		**ppMasterContext)
{
	META_STATUS				status;
	META_CONTEXT_OFF		contextOff;

	/* Get the Master Context's Offset, returning failure if the Handle is not in the array */
	status = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);
	if (status == META_SUCCESS)
	{
		*ppMasterContext = &MstMasterContext[contextOff];
	}

	return status;
}

/******************************************************************************
 *
 * startRecordNotify -- init the module recorde context
 *
 *
 * INPUTS
 *		contextHandle		Metadata Context for the recording or playback
 *		connectionHandle	X-Connection for the Record/Play
 *		src_url			source of data
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void startRecordNotify (META_CONTEXT           masterConHandle,                                    
							   XCONNECTION            connectionHandle,
							   META_FILE_DIR		  src_url)
{
	META_STATUS						metaStatus;
	MST_MASTER_CONTEXT			   *pMasterContext;

	UNUSED_ARGUMENT(connectionHandle);
	UNUSED_ARGUMENT(src_url);
	metaStatus = getMasterContext(masterConHandle, &pMasterContext);
	if (metaStatus == META_SUCCESS)
	{
		pMasterContext->masterConHandle = masterConHandle;
		MetaUtlSetInvalidUI64(&(pMasterContext->timeOffset));
		MetaUtlSetInvalidUI64(&(pMasterContext->packetNumber));
	}
	else
	{
		META_PRINT_1(META_MESSAGE_ERROR, "con=0x%lx getMasterContext returned an error", masterConHandle);
	}
}

/******************************************************************************
 *
 * stopRecordNotify -- reset the module record context
 *
 * This function is called when the metadata stops a recording 
 *
 * INPUTS
 *		contextHandle		Metadata Context for the recording or playback
 *
 * OUTPUTS
 *		returns			none
 *
 ******************************************************************************/
static void stopRecordNotify	(META_CONTEXT			masterConHandle)
{
	META_STATUS						metaStatus;
	MST_MASTER_CONTEXT			   *pMasterContext;

	metaStatus = getMasterContext(masterConHandle, &pMasterContext);
	if (metaStatus == META_SUCCESS)
	{
		pMasterContext->masterConHandle = META_NULL_HANDLE;
	}
	else
	{
		META_PRINT_1(META_MESSAGE_ERROR, "con=0x%lx getMasterContext returned an error", masterConHandle);
	}
}

