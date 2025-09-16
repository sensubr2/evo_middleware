/******************************************************************************
 *
 * meta_params.c -- XTV Services (Metadata) memory management
 *
 * This file contains parameters for the metadata.
 *	some of the parameters are hard coded and some are read from config file
 *	by meta_cfg
 *
 * Copyright (C) 2011 NDS.  All rights reserved.
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */
#include "meta_def.h"
#include "meta_params.h"
#include "meta_ind.h"
#include "meta_var.h"
#include "meta_man.h"
#include "meta_mit.h"
#include "meta_cfg.h"

#include "mil_debug_api.h"	/* for Milestones debug */
#include "mil_xtv_mdi_milestones.h"	/* for Milestones debug */

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_PARAMS_FILE_ID, "META_PARAMS");

#ifdef META_ENLARGED_PMT
/* value was taken from legacy XTVSER_FEATURE_MDI_ENLARGED_PMT */
#define ENLARGED_PMT				20000
#endif

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_params.c"
static const char *helloString		= FILE_NAME;
#endif

/* define the string of META_PARAMS_TYPE for debug printing */
#ifndef META_NON_DEBUG
static const char * aMetaParamsTypeStrings[]={
	"META_PARAMS_TYPE_INVALID",
	"META_PARAMS_TYPE_STB_STD_RECORD_PARAMS",
	"META_PARAMS_TYPE_STB_STD_PDL_PARAMS",
	"META_PARAMS_TYPE_STB_STD_PLAY_PARAMS",
	"META_PARAMS_TYPE_STB_STD_CLEAR_PLAY_PARAMS",
	"META_PARAMS_TYPE_NUM_OF_PLAYBACK",
	"META_PARAMS_TYPE_NUM_OF_RECORDING",
	"META_PARAMS_TYPE_NUM_OF_IMPORT_SESSION",
	"META_PARAMS_TYPE_NUM_OF_GC_SESSION",
	"META_PARAMS_TYPE_NUM_OF_CONVERSION_SESSION",
	"META_PARAMS_TYPE_NUM_OF_BDL_SESSION",
	"META_PARAMS_TYPE_NUM_OF_PLAYBACK_TO_NETWORK",
	"META_PARAMS_TYPE_NUM_OF_LIVE_TO_CLIENT",
	"META_PARAMS_TYPE_NUM_OF_GC",
	"META_PARAMS_TYPE_NUM_OF_MINIMAL_PLAY",
	"META_PARAMS_TYPE_MAX_ASSIGNMENT_SIZE",
	"META_PARAMS_TYPE_MAX_ASSIGNMENT_SIZE_FOR_CACHING_AND_NOTIFYING",
	"META_PARAMS_TYPE_MBLOCK_MIN_TIME_MINUTES",
	"META_PARAMS_TYPE_RECORD_SEGMENT_SIZE",
	"META_PARAMS_TYPE_PLAY_SEGMENT_SIZE",
	"META_PARAMS_TYPE_MPEG_2_I_FRAME_INDEXING_ENABLED",
	"META_PARAMS_TYPE_PTS_INDEXING_ENABLED",
	"META_PARAMS_TYPE_MAX_SUBSTITUTED_PLAYBACKS",
	"META_PARAMS_TYPE_MAX_VAR_NAME_LEN",
	"EXTRA_PLAYBACK_VALUE_BUFFER_SIZE",
	"META_PARAMS_TYPE_CONTEXTS_AMOUNT",
	"META_PARAMS_TYPE_LAST"
};
#endif

static STB_RECORD_PARAMS const	*PStbStdRecordParams;
static STB_RECORD_PARAMS const	*PStbStdPDLParams;
static STB_PLAY_PARAMS const	*PStbStdPlayParams;
static STB_PLAY_PARAMS const	*PStbStdClearPlayParams;
static XULONG					NumOfPlayback;
static XULONG					NumOfRecording;
static XULONG					NumOfImportSession;
static XULONG					NumOfGcSession;
static XULONG					NumOfConversionSession;
static XULONG					NumOfBdlSession;
static XULONG					NumOfGC;
static XULONG					NumOfMinPlay;
static XULONG					NumOfPlayToNetwork;
static XULONG					MaxAssignmentSize;
static XULONG					MaxAssignmentSizeForCachingAndNotifying;
static XULONG					MaxSubstitutedPlaybacks;
static XULONG					MblockTimeMinutes;
static XULONG					RecordSegmentSize;
static XULONG					PlaySegmentSize;
static XULONG					MaxVarNameLen;
static XULONG					ExtraPlaybackValueBufferSize;
static XULONG					ContextsAmount;
static XULONG					NumOfLiveToClient;
static XULONG					MaxConcurrentConnections;
static XBOOL					bMpeg2IframeIndexingEnabledInCfgFile;
static XBOOL					bPtsIndexingEnabledInCfgFile;

META_STATUS MetaParamsInit	(const STB_RECORD_PARAMS const		*pStbStdRecordParams,
							 const STB_RECORD_PARAMS const		*pStbStdPDLParams,
							 const STB_PLAY_PARAMS const		*pStbStdPlayParams,
							 const STB_PLAY_PARAMS const 	    *pStbStdClearPlayParams,
							 const XULONG						maxVarNameLen,
							 XULONG								*pMblockTimeMinutes,
							 XULONG								*pExtraPlaybackValueBufferSize)
{
	META_DEBUG_DEFINE_FUNC("MetaParamsInit");

	META_STATUS		metaStatus;
	XULONG		numOfLocalPlay;

	META_PRINT_DEBUG_1 ("starting %s", helloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
#endif

	PStbStdRecordParams		= pStbStdRecordParams;
	PStbStdPDLParams		= pStbStdPDLParams;
	PStbStdPlayParams		= pStbStdPlayParams;
	PStbStdClearPlayParams	= pStbStdClearPlayParams;

	/* The limitation is due to stack size in msm_dispatcher */
	NumOfGC				= 1U;
	NumOfMinPlay		= 2U;
	MaxAssignmentSize	= 2560U;
	MaxAssignmentSizeForCachingAndNotifying	= 2560U;
#ifdef META_ENLARGED_PMT
	MaxAssignmentSizeForCachingAndNotifying	+= ENLARGED_PMT;
#endif
	RecordSegmentSize	= 512U;
	PlaySegmentSize		= 512U;
	MaxVarNameLen		= (XULONG)maxVarNameLen;

#ifdef META_SHARED_PLANNER
	NumOfMinPlay++;
	NumOfGC++;
#endif

	metaStatus = MetaCfgGetValueUnsignedInt32(
						MDI_CONFIGURATION_SECTION_NAME,
						MBLOCK_TIME_MINUTES_VAR_NAME,
						(XULONG*)&MblockTimeMinutes);
	META_GO_ERROR_2(metaStatus == META_SUCCESS, "MetaCfgGetValueUnsignedInt32 failed, status= %s [%d]", MetaUtlStatusToString(metaStatus), metaStatus);

	metaStatus = MetaCfgGetValueUnsignedInt32(
					MDI_CONFIGURATION_SECTION_NAME,
					MAX_CONCURRENT_CONNECTIONS,
					(XULONG*)&MaxConcurrentConnections);
	META_GO_ERROR_2(metaStatus == META_SUCCESS, "MetaCfgGetValueUnsignedInt32 failed, status= %s [%d]", MetaUtlStatusToString(metaStatus), metaStatus);

	metaStatus = MetaCfgGetValueUnsignedInt32(
					SYSTEM_COMMON_MAX_MEDIA_CONNECTIONS_SECTION_NAME,
					MAX_LOCAL_PLAYBACKS,
					(XULONG*)&numOfLocalPlay);
	META_GO_ERROR_2(metaStatus == META_SUCCESS, "MetaCfgGetValueUnsignedInt32 failed, status= %s [%d]", MetaUtlStatusToString(metaStatus), metaStatus);

	metaStatus = MetaCfgGetValueUnsignedInt32(
					SYSTEM_COMMON_MAX_MEDIA_CONNECTIONS_SECTION_NAME,
					MAX_PLAYBACKS_TO_NETWORK,
					(XULONG*)&NumOfPlayToNetwork);
	META_GO_ERROR_2(metaStatus == META_SUCCESS, "MetaCfgGetValueUnsignedInt32 failed, status= %s [%d]", MetaUtlStatusToString(metaStatus), metaStatus);

	metaStatus = MetaCfgGetValueUnsignedInt32(
					SYSTEM_COMMON_MAX_MEDIA_CONNECTIONS_SECTION_NAME,
					MAX_LOCAL_RECORDINGS,
					(XULONG*)&NumOfRecording);
	META_GO_ERROR_2(metaStatus == META_SUCCESS, "MetaCfgGetValueUnsignedInt32 failed, status= %s [%d]", MetaUtlStatusToString(metaStatus), metaStatus);

#ifdef META_BDL
	metaStatus = MetaCfgGetValueUnsignedInt32(
					SYSTEM_COMMON_MAX_MEDIA_CONNECTIONS_SECTION_NAME,
					MAX_SUBSTITUTED_PLAYBACKS,
					(XULONG*)&MaxSubstitutedPlaybacks);
	META_GO_ERROR_2(metaStatus == META_SUCCESS, "MetaCfgGetValueUnsignedInt32 failed, status= %s [%d]", MetaUtlStatusToString(metaStatus), metaStatus);
#else
	MaxSubstitutedPlaybacks = 0u;
#endif

	metaStatus = MetaCfgGetValueUnsignedInt32(
					MDI_CONFIGURATION_SECTION_NAME,
					MAX_BDL_SESSION,
					(XULONG*)&NumOfBdlSession);
	META_GO_ERROR_2(metaStatus == META_SUCCESS, "MetaCfgGetValueUnsignedInt32 failed, status= %s [%d]", MetaUtlStatusToString(metaStatus), metaStatus);

	metaStatus = MetaCfgGetValueUnsignedInt32(
					MDI_CONFIGURATION_SECTION_NAME,
					MAX_IMPORT_SESSION,
					(XULONG*)&NumOfImportSession);
	META_GO_ERROR_2(metaStatus == META_SUCCESS, "MetaCfgGetValueUnsignedInt32 failed, status= %s [%d]", MetaUtlStatusToString(metaStatus), metaStatus);

#ifdef META_BDL
	metaStatus = MetaCfgGetValueUnsignedInt32(
					MDI_CONFIGURATION_SECTION_NAME,
					MAX_GC_SESSION,
					(XULONG*)&NumOfGcSession);
	META_GO_ERROR_2(metaStatus == META_SUCCESS, "MetaCfgGetValueUnsignedInt32 failed, status= %s [%d]", MetaUtlStatusToString(metaStatus), metaStatus);

	metaStatus = MetaCfgGetValueUnsignedInt32(
					MDI_CONFIGURATION_SECTION_NAME,
					MAX_CONVERSION_SESSION,
					(XULONG*)&NumOfConversionSession);
	META_GO_ERROR_2(metaStatus == META_SUCCESS, "MetaCfgGetValueUnsignedInt32 failed, status= %s [%d]", MetaUtlStatusToString(metaStatus), metaStatus);

	metaStatus = MetaCfgGetValueUnsignedInt32(
					MDI_CONFIGURATION_SECTION_NAME,
					EXTRA_PLAYBACK_VALUE_BUFFER_SIZE,
					(XULONG*)&ExtraPlaybackValueBufferSize);
	META_GO_ERROR_2(metaStatus == META_SUCCESS, "MetaCfgGetValueUnsignedInt32 failed, status= %s [%d]", MetaUtlStatusToString(metaStatus), metaStatus);
#else
	ExtraPlaybackValueBufferSize = 0u;
#endif

	metaStatus = MetaCfgGetValueUnsignedInt32(
					SYSTEM_COMMON_MAX_MEDIA_CONNECTIONS_SECTION_NAME,
					MAX_LIVE_TO_NETWORK,
					(XULONG*)&NumOfLiveToClient);
	META_GO_ERROR_2(metaStatus == META_SUCCESS, "MetaCfgGetValueUnsignedInt32 failed, status= %s [%d]", MetaUtlStatusToString(metaStatus), metaStatus);

	metaStatus = MetaCfgGetValueBool(	MDI_CONFIGURATION_SECTION_NAME,
										ENABLE_MPEG2_IFRAME_INDEXING_VAR_NAME,
										&bMpeg2IframeIndexingEnabledInCfgFile);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_WARN_2("Error getting value for sectionName=%s, VarName=%s "
						  "setting default value of bMpeg2IframeIndexingEnabledInCfgFile to false",
						  MDI_CONFIGURATION_SECTION_NAME,
						  ENABLE_MPEG2_IFRAME_INDEXING_VAR_NAME);
		bMpeg2IframeIndexingEnabledInCfgFile = XFALSE;
		META_GO_IMMEDIATE();
	}

	metaStatus = MetaCfgGetValueBool(	MDI_CONFIGURATION_SECTION_NAME,
								ENABLE_PTS_INDEXING_VAR_NAME,
								&bPtsIndexingEnabledInCfgFile);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_WARN_2("Error getting value for sectionName=%s, VarName=%s "
						  "setting default value of bPtsIndexingEnabledInCfgFile to false",
						  MDI_CONFIGURATION_SECTION_NAME,
						  ENABLE_PTS_INDEXING_VAR_NAME);
		bPtsIndexingEnabledInCfgFile = XFALSE;
		META_GO_IMMEDIATE();
	}


#ifdef META_CA_VIDEOGUARD
	/*if there is CA (non upc) there is need in double buffers for recording for late pecm */
	NumOfRecording *= 2u;
#endif

#ifndef META_BUILD_ES_PES_INDEXING
	if (bMpeg2IframeIndexingEnabledInCfgFile == XTRUE
		|| bPtsIndexingEnabledInCfgFile == XTRUE )
	{
		META_PRINT_FATAL_2("Conflict between metadata defines and config file. "
							"makefile does not define es pes indexing but according to config file Pts or iframe indexing is enabled "
							"ENABLE_MPEG2_IFRAME_INDEXING = %s , ENABLE_PTS_INDEXING = %s",
						   (bMpeg2IframeIndexingEnabledInCfgFile == XTRUE)? "TRUE":"FALSE",
	   					   (bPtsIndexingEnabledInCfgFile == XTRUE)? "TRUE":"FALSE");
		META_ASSERT;
	}
#endif

	META_PRINT_WARN_7 ("Milestone : %lu recording, %lu local playback, %lu network playback, "
						"%lu substituted playback, mblock length= %lu min, %lu import, %lu BDL",
							NumOfRecording,
							numOfLocalPlay,
							NumOfPlayToNetwork,
							MaxSubstitutedPlaybacks,
							MblockTimeMinutes,
							NumOfImportSession,
							NumOfBdlSession);
	META_PRINT_WARN_3	("Milestone : %lu max concurrent connections, %lu GC, %lu conversion",
							MaxConcurrentConnections,
							NumOfGcSession,
							NumOfConversionSession);

	META_PRINT_WARN_2 ("Milestone: bMpeg2IframeIndexingEnabledInCfgFile = %s, bPtsIndexingEnabledInCfgFile = %s",
					   (bMpeg2IframeIndexingEnabledInCfgFile == XTRUE)? "TRUE":"FALSE",
   					   (bPtsIndexingEnabledInCfgFile == XTRUE)? "TRUE":"FALSE");

	NumOfPlayback = numOfLocalPlay + NumOfPlayToNetwork;

	/*ContextsAmount = NumOfRecording * 2 + NumOfPlayback + NumOfGC + NumOfImportSession + NumOfBdlSession + MaxSubstitutedPlaybacks + 2;*/
	ContextsAmount = MaxConcurrentConnections + NumOfGcSession + NumOfConversionSession;

	if (pMblockTimeMinutes != NULL)
	{
		*pMblockTimeMinutes = MblockTimeMinutes;
	}

	if (pExtraPlaybackValueBufferSize!= NULL)
	{
		*pExtraPlaybackValueBufferSize = ExtraPlaybackValueBufferSize;
	}
META_EXIT_POINT:

	return metaStatus;
}

META_STATUS MetaParGetParameter	(const META_PARAMS_TYPE	paramsType,
								 void ** value)
{
	META_DEBUG_DEFINE_FUNC("MetaParGetParameter");
	META_STATUS		metaStatus;

	META_PRINT_DEBUG_2 ("paramsType = %s [%d]",
						MetaParamsTypeToString(paramsType),
						paramsType);

	metaStatus	= META_SUCCESS;

	switch (paramsType)
	{
		case META_PARAMS_TYPE_STB_STD_RECORD_PARAMS:
			*value = (void*)PStbStdRecordParams;
			break;
		case META_PARAMS_TYPE_STB_STD_PDL_PARAMS:
			*value = (void*)PStbStdPDLParams;
			break;
		case META_PARAMS_TYPE_STB_STD_PLAY_PARAMS:
			*value = (void*)PStbStdPlayParams;
			break;
		case META_PARAMS_TYPE_STB_STD_CLEAR_PLAY_PARAMS:
			*value = (void*)PStbStdClearPlayParams;
			break;
		case META_PARAMS_TYPE_NUM_OF_PLAYBACK:
			*value = &NumOfPlayback;
			break;
		case META_PARAMS_TYPE_NUM_OF_RECORDING:
			*value = &NumOfRecording;
			break;
		case META_PARAMS_TYPE_NUM_OF_IMPORT_SESSION:
			*value = &NumOfImportSession;
			break;
		case META_PARAMS_TYPE_NUM_OF_GC_SESSION:
			*value = &NumOfGcSession;
			break;
		case META_PARAMS_TYPE_NUM_OF_CONVERSION_SESSION:
			*value = &NumOfConversionSession;
			break;
		case META_PARAMS_TYPE_NUM_OF_BDL_SESSION:
			*value = &NumOfBdlSession;
			break;
		case META_PARAMS_TYPE_NUM_OF_PLAYBACK_TO_NETWORK:
			*value = &NumOfPlayToNetwork;
			break;
		case META_PARAMS_TYPE_NUM_OF_LIVE_TO_CLIENT:
			*value = &NumOfLiveToClient;
			break;
		case META_PARAMS_TYPE_NUM_OF_GC:
			*value = &NumOfGC;
			break;
		case META_PARAMS_TYPE_NUM_OF_MINIMAL_PLAY:
			*value = &NumOfMinPlay;
			break;
		case META_PARAMS_TYPE_MAX_ASSIGNMENT_SIZE:
			*value = &MaxAssignmentSize;
			break;
		case META_PARAMS_TYPE_MAX_ASSIGNMENT_SIZE_FOR_CACHING_AND_NOTIFYING:
			*value = &MaxAssignmentSizeForCachingAndNotifying;
			break;
		case META_PARAMS_TYPE_MBLOCK_MIN_TIME_MINUTES:
			*value = &MblockTimeMinutes;
			break;
		case META_PARAMS_TYPE_RECORD_SEGMENT_SIZE:
			*value = &RecordSegmentSize;
			break;
		case META_PARAMS_TYPE_PLAY_SEGMENT_SIZE:
			*value = &PlaySegmentSize;
			break;
		case META_PARAMS_TYPE_MPEG_2_I_FRAME_INDEXING_ENABLED:
			*value = &bMpeg2IframeIndexingEnabledInCfgFile;
			break;
		case META_PARAMS_TYPE_PTS_INDEXING_ENABLED:
			*value = &bPtsIndexingEnabledInCfgFile;
			break;
		case META_PARAMS_TYPE_MAX_SUBSTITUTED_PLAYBACKS:
			*value = &MaxSubstitutedPlaybacks;
			break;
		case META_PARAMS_TYPE_MAX_VAR_NAME_LEN:
			*value = &MaxVarNameLen;
			break;
		case META_PARAMS_TYPE_EXTRA_PLAYBACK_VALUE_BUFFER_SIZE:
			*value = &ExtraPlaybackValueBufferSize;
			break;
		case META_PARAMS_TYPE_CONTEXTS_AMOUNT:
			*value = &ContextsAmount;
			break;
		default:
			*value = NULL;
			META_PRINT_ERROR_1("paramsType %d, is not supported", paramsType);
			metaStatus = META_FAILURE;
			break;
	}

	return metaStatus;
}

/*===========================================================================*/
#ifndef META_NON_DEBUG
const char *MetaParamsTypeToString(META_PARAMS_TYPE paramsType)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlParamsTypeToString");

	const char	*returnString;

	if (   (paramsType < META_PARAMS_TYPE_INVALID)
		|| (paramsType > META_PARAMS_TYPE_LAST)
	   )
	{
		META_PRINT_ERROR_1(
					 "invalid parameter = %d",
					 paramsType);

		returnString = "unknownString";
	}
	else
	{
		returnString = aMetaParamsTypeStrings[paramsType];
	}

	return (returnString);
}
#endif
