/******************************************************************************
 *
 * meta_stb.c -- XTV Services (Metadata) STB-specific source file
 *
 * This file  contains functions that implements STB-specific services for XTV
 * Services (Metadata).  Most of these services are the same for all platforms;
 * where a different definition is required, an ifdef may be used in this file.
 *
 * NPT support is available only for iXTV builds, as specified by the
 * META_BUILD_IXTV definition.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 27-12-04 18:39 $
 *					 $Revision: 144 $
 *
 ******************************************************************************/

/*
  Define macros for standard and NDS-UK identification strings.
 */

#define MODULE_NAME				"Metadata Indexer"
#define MODULE_NAME_NDSUK		"XTVSvcMeta"

#define FILE_NAME				"meta_stb.c"

#define FILE_DATE				__DATE__" " __TIME__
#define FILE_DATE_NDSUK			__DATE__

/*
  Get macros values from XTV Services, or specify default values.
 */
#ifdef META_BUILD_INC_XTVSERV
	#include "xtvser_common.h"
	#define BUILD_PROCESSOR			XTVSER_CONFIG_CPU_NAME
	#define BUILD_MESSAGE			XTVSER_BUILD_TYPE
#else
	#define BUILD_PROCESSOR			"UnknownProc"
	#define BUILD_MESSAGE			"DEBUG"
#endif

#ifdef META_BUILD_IFRAME_DET
	#define IFRAME_DET				"(ID)"
#else
	#ifdef META_BUILD_IFRAME_DSS
		#define IFRAME_DSS			"(IS)"
	#endif
	#ifdef META_BUILD_IFRAME_ATSC
		#define IFRAME_ATSC			"(IT)"
	#endif

	#ifdef META_BUILD_IFRAME_A3
		#define IFRAME_A3			"(A3)"
	#endif

	#ifdef META_BUILD_IFRAME_AVC_SKYHD
		#define IFRAME_AVC_SKYHD			"(IH)"
	#endif
#endif

#ifndef META_BUILD_HN_CLIENT
	#ifdef META_BUILD_IXTV
		#define IXTV					"(iX)"
	#endif
#endif

#ifndef IFRAME_DET
	#define IFRAME_DET			""
#endif

#ifndef IFRAME_DSS
	#define IFRAME_DSS			""
#endif

#ifndef IFRAME_ATSC
	#define IFRAME_ATSC			""
#endif

#ifndef IFRAME_A3
	#define IFRAME_A3			""
#endif

#ifndef IFRAME_AVC_SKYHD
	#define IFRAME_AVC_SKYHD	""
#endif

#ifndef IXTV
	#define IXTV				""
#endif

/*
  Define identification strings for the What utility, for the Hello message, and
  for NDS UK.
 */

#include "meta_str.h"

#ifndef META_BUILD_INC_XTVSERV
static const char *MDI_VersionString	= "@(#)"MODULE_NAME" "MODULE_VERSION" "IFRAME_DET" "IFRAME_DSS" "IFRAME_ATSC" "IFRAME_A3" "IFRAME_AVC_SKYHD" "IXTV" "FILE_DATE;
#else
const char *MDI_VersionString	= XTVSER_VERSION_STRING(MODULE_NAME, MODULE_VERSION);
#endif
static const char *helloString	= FILE_NAME;

static const char *RcsId			= \
	"@@"MODULE_NAME_NDSUK"@ObjectVer@"MODULE_VERSION_NDSUK"@"BUILD_PROCESSOR"@"BUILD_MESSAGE"@"FILE_DATE_NDSUK"@";
#ifdef META_BUILD_FUSION
#include "meta_mfs_int.h"
#endif
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_man.h"
#include "meta_sup.h"
#include "meta_srv.h"
#include "meta_sri.h"
#include "meta_mw.h"
#include "meta_rpl.h"
#include "meta_rpi.h"
#include "meta_rsp.h"
#include "meta_params.h"
#include "meta_prp_int.h"
#include "meta_mem.h"
#include "meta_tvc.h"
#include "meta_alm.h"
#ifdef META_BUILD_MHA
#include "meta_clone.h"
#endif
#ifdef META_BUILD_LEGACY
#include "meta_ver.h"
#endif

#if (defined META_BUILD_FUSION) || (defined META_BUILD_CUNIT)
#include "msm_indexer_int.h"
#endif

#ifdef META_BUILD_FUSION
#include "msm_rasp_int.h"
#include "meta_utc.h"
#include "meta_cfg.h"
#include "meta_export.h"
#endif

#ifdef META_BUILD_IFRAME_DET
#include "meta_ifd.h"
#endif

#ifdef META_BUILD_IFRAME_DSS
#include "meta_ids.h"
#endif

#ifdef META_BUILD_IFRAME_ATSC
#include "meta_idt.h"
#endif

#ifdef META_BUILD_IFRAME_A3
#include "meta_ida.h"
#endif

#ifdef META_BUILD_IFRAME_AVC_SKYHD
#include "meta_idv.h"
#endif

#ifdef META_BUILD_ES_PES_INDEXING
#include "meta_iup.h"
#include "meta_aud.h"
#endif

#ifdef META_BUILD_HN
#include "meta_net.h"
#endif

#ifndef META_BUILD_HN_CLIENT
#ifdef META_BUILD_IXTV
#include "meta_npt.h"
#include "meta_atc.h"
#include "meta_dtc.h"
#endif
#endif

#ifdef META_PDL
#include "meta_pdi.h"
#endif

#include "mil_debug_api.h"	/* for Milestones debug */
#include "mil_xtv_mdi_milestones.h"	/* for Milestones debug */

#include "meta_stb.h"		/* STB-independent include file for this module */

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_STB_FILE_ID, "META_STB");

/******************** TYPE DEFINITIONS ****************************************/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

#if defined (META_BUILD_FUSION) || defined (META_BUILD_MHA)
static META_STATUS updateStbParams	(XULONG mblockMinTimeMinutes,XULONG extraPlaybackValueBufferSize);
#endif

static META_STATUS printIncludeHello	(void);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  Define constants used to compute Record and Play parameters.
 */
#ifdef HR20
#define INDEXES_PER_MIN				(30 * 60)
			/* average of 2 Indexing entries per second						*/
#define ASSIGNS_PER_MIN				(2 * 12)
			/* max 2 Assignments (PECM and Polarity Change) every 5 seconds	*/
#define VALUE_BYTES_PER_MIN			(200 * 12)
			/* average 200 bytes for those 2 Assignments					*/
#define GROUP_LEVELS				2
			/* 2 levels of Groups, as required by meta_ver					*/
#define MAX_GROUPS					10
			/* allow up to 10 Groups, more than currently required			*/
#define MAX_VARIABLES				60
			/* allow up to 60 Variables, 2 for each CA component plus ...	*/
#define RECORD_CACHE_MIN			1
			/* 1 minute of cached data in buffers during Record time		*/
#define PLAY_CACHE_MIN				4
			/* 4 minutes of cached data in buffers during Play time			*/
#define ASSIGN_RECORD_CACHE_MIN		5
			/* 5 minutes of Assignments in Record Assignments Buffer		*/
#define ASSIGN_PLAY_CACHE_MIN		25
			/* 25 minutes of cached Assignments in buffers during Play		*/
#define MAX_PECM_PREPARE			3

#else
#define INDEXES_PER_MIN			(2 * 60)
			/* average of 2 Indexing entries per second						*/
#define ASSIGNS_PER_MIN			(2 * 12)
			/* max 2 Assignments (PECM and Polarity Change) every 5 seconds	*/
#define VALUE_BYTES_PER_MIN		(200 * 12)
			/* average 200 bytes for those 2 Assignments					*/
#define GROUP_LEVELS			2
			/* 2 levels of Groups, as required by meta_ver					*/
#define MAX_GROUPS					5
			/* in order to support legacy recording that contian 4 groups 		*/
#define MAX_VARIABLES				25
			/* allow up to 25 Variables									*/
#define RECORD_CACHE_MIN		1
			/* 1 minute of cached data in buffers during Record time		*/
#define PLAY_CACHE_MIN			4
			/* 4 minutes of cached data in buffers during Play time			*/
#define CLEAR_PLAY_CACHE_MIN	1
			/* 1 minutes of cached data in buffers during Play time			*/
#define ASSIGN_RECORD_CACHE_MIN	5
			/* 5 minutes of Assignments in Record Assignments Buffer		*/
#define ASSIGN_PLAY_CACHE_MIN	25
			/* 25 minutes of cached Assignments in buffers during Play		*/
#ifdef META_ENLARGED_PMT
#define PMT_BYTES				20000
#else
#define PMT_BYTES				0
#endif

#define INDEX_MIT    25 /* max index mblocks that can be loaded to memory */
#define ASSIGN_MIT   25 /* max assign mblocks that can be loaded to memory */

#ifdef META_AD_SMART
#define EXTRA_RECORD_VALUE_BUFFER_SIZE	8192
/* for adSmart: two roles - up to two ads per minutes = 2*4K */
/*for META_BIG_ASSIGNMENTS: this value shoould be enough for normal case */

/* memory for playback is allocated by the config file - recomended size is: one ad break -> 10 rules = 10*4K */
#else
#define EXTRA_RECORD_VALUE_BUFFER_SIZE	0
#endif

/* it should have been define only for WP2605, but there is no define for it, so it alwas big*/
#define EXTRA_PDL_VALUE_BUFFER_SIZE	8192

/*
   in meta_ver from HR20 (which is the meta_ver for XTV6) we have noticed that in some
   cases the MDI prepare one more KP than defined. So for the moment we define the maximum
   to 5 since in non-HR20 platforms, the number of max prepared PECM was 6.
*/
#define MAX_PECM_PREPARE			5

#endif

/* assumption for size of values for clear recording	*/
#define VALUE_BYTES_FOR_CLEAR	512

/* assumption for number of assignment for clear recording	*/
#define ASSIGNS_FOR_CLAER		10

/* Define the number of events that may be buffered at the RASP High Level. */
#define RASP_BUFFERED_EVENTS		400

/* Define the max length of variable name - relevant also for group name */
#define MAX_VAR_NAME_LEN			30

/* Define the standard Record, PDL, and Play parameters, using the constants defined above */
static STB_RECORD_PARAMS		standardRecordParams =
{
	(INDEXES_PER_MIN * RECORD_CACHE_MIN),			/* indexWinWid		*/
	GROUP_LEVELS,									/* groupLevels		*/
	MAX_GROUPS,										/* maxGroups		*/
	MAX_VARIABLES,									/* maxVars			*/
	((MAX_GROUPS+MAX_VARIABLES) * MAX_VAR_NAME_LEN),/* nameBlockLen		*/
	(ASSIGNS_PER_MIN * ASSIGN_RECORD_CACHE_MIN),	/* assignBufWid		*/
	(ASSIGNS_PER_MIN * RECORD_CACHE_MIN),			/* assignWinWid		*/
	((VALUE_BYTES_PER_MIN * RECORD_CACHE_MIN)
	+ EXTRA_RECORD_VALUE_BUFFER_SIZE),	/* valueWinWid */
	(INDEX_MIT),			                /* indexMblocksInBuffer  */
	(ASSIGN_MIT)		                        /* assignMblocksInBuffer */
											/* versionId set below		*/
};
static STB_RECORD_PARAMS		standardPDLParams =
{
	(INDEXES_PER_MIN * RECORD_CACHE_MIN * 4),		/* indexWinWid		*/
	GROUP_LEVELS,									/* groupLevels		*/
	MAX_GROUPS,										/* maxGroups		*/
	MAX_VARIABLES,									/* maxVars			*/
	((MAX_GROUPS+MAX_VARIABLES) * MAX_VAR_NAME_LEN),/* nameBlockLen		*/
	(ASSIGNS_PER_MIN * ASSIGN_RECORD_CACHE_MIN),	/* assignBufWid		*/
	(ASSIGNS_PER_MIN * RECORD_CACHE_MIN),			/* assignWinWid		*/
	((VALUE_BYTES_PER_MIN * RECORD_CACHE_MIN)
	+ EXTRA_PDL_VALUE_BUFFER_SIZE)	/* valueWinWid */
											/* versionId set below		*/
};
static STB_PLAY_PARAMS		standardPlayParams =
{
	(INDEXES_PER_MIN * PLAY_CACHE_MIN),			/* indexWinWid		*/
	(ASSIGNS_PER_MIN * ASSIGN_PLAY_CACHE_MIN),	/* assignWinWid		*/
	((VALUE_BYTES_PER_MIN * PLAY_CACHE_MIN)	+ PMT_BYTES),/* valueWinWid - in fusion we can have migration of recordings with large pmt, so we add PMT_BYTES only for standardPlayParams where this could happand */
	(INDEX_MIT),			                	/* indexMblocksInBuffer  */
	(ASSIGN_MIT)		                        /* assignMblocksInBuffer */
};
static STB_PLAY_PARAMS		standardClearPlayParams =
{
	(INDEXES_PER_MIN * CLEAR_PLAY_CACHE_MIN),	/* indexWinWid		*/
	ASSIGNS_FOR_CLAER,							/* assignWinWid		*/
	VALUE_BYTES_FOR_CLEAR,						/* valueWinWid 		*/
	INDEX_MIT,			 		               	/* indexMblocksInBuffer  */
	ASSIGN_MIT		            	            /* assignMblocksInBuffer */
};

/*
  A flag that signs whether the Metadata is initialized.
  It is turned on in MetaInit and turned off in MetaShutdown
  (in the future, meanwhile MetaShutdown is a stub).
 */
static XBOOL					isAlreadyInitialized = XFALSE;
static XULONG					*PMaxContexts;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaInit	(META_MESSAGE_LEVEL		messageLevel)
{
	META_DEBUG_DEFINE_FUNC("MetaInit");
	META_STATUS				status;
#ifdef META_BUILD_FUSION
	XULONG		*pMaxAssignSizeForMsmIndexer;
#endif
	XULONG		mblockMinTimeMinutes;
	XULONG		extraPlaybackValueBufferSize;

	/* for compilers that may optimize away variables that are not used (RcsId) */
	char				   *temp	= (char*)RcsId;

	/* for compilers that warn about unused variable (temp) */
	if (temp)
	{
	temp = (char*)helloString;
	}

	/* MetaInit should only be called once. If it is called more than once
	   this is an error so an error message is printed but we return
       META_SUCCESS because the MDI is already initialized and we don't want
       to cause a failure.
	*/
	if(isAlreadyInitialized == XTRUE)
	{
		META_PRINT_DEBUG_0( "MetaInit is called again");
		return(META_SUCCESS);
	}

	isAlreadyInitialized = XTRUE;

#ifdef META_MESSAGE_DEFAULT
	if (META_MESSAGE_DEFAULT > messageLevel)
	{
       messageLevel = (META_MESSAGE_LEVEL)META_MESSAGE_DEFAULT;
	}
#endif
	if ((status = MetaUtlPrintfSetLevel(messageLevel)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2( "MetaUtlPrintfSetLevel(%u) returned status %u.",
					  messageLevel,
					  status);
	}

	/*
	  The component signon message is REQUIRED.  The module one need be printed
	  only if Debug messages are being printed.
	 */
	META_PRINT_WARN_1( "%s", MDI_VersionString);
	META_PRINT_DEBUG_1( "%s", helloString);
	printIncludeHello();

	standardRecordParams.versionId = MDI_VersionString;
	standardPDLParams.versionId = MDI_VersionString;

	if ((status = MetaCfgInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		META_PRINT_DEBUG_1( "MetaCfgInit failed with status %d", status);
	}

	status = MetaParamsInit(&standardRecordParams,
							&standardPDLParams,
							&standardPlayParams,
							&standardClearPlayParams,
							MAX_VAR_NAME_LEN,
							(XULONG*) &mblockMinTimeMinutes,
							(XULONG*) &extraPlaybackValueBufferSize);

	if (status != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		META_PRINT_DEBUG_1( "MetaParamsInit failed with status %d", status);
	}

	/* updating stb params as soon as possible since, the clients may use them
		this funcion can't be called earlier since we need the mblock length for it. */
	status = updateStbParams(mblockMinTimeMinutes, extraPlaybackValueBufferSize);
	if (status != META_SUCCESS)
	{
		return status;
	}

	status = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	if (status != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaParGetParameter returned status %d", status);
		return (status);
	}

	META_PRINT_WARN_1( "Milestone : Meta max contexts %lu", *PMaxContexts);

	if ((status = MetaMemoryInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		META_PRINT_DEBUG_2( "MetaMemoryInit failed with status %s[%d]", MetaUtlStatusToString(status),status);
		return(status);
	}

	if ((status = MetaSupportInit(&standardRecordParams, &standardPDLParams, &standardPlayParams, &standardClearPlayParams)) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}

#ifdef META_BUILD_FUSION
	status = MetaParGetParameter( META_PARAMS_TYPE_MAX_ASSIGNMENT_SIZE_FOR_CACHING_AND_NOTIFYING,(void**)&pMaxAssignSizeForMsmIndexer);
	if (status != META_SUCCESS)
	{
		return(status);
	}

	status = MSMIndexerInit(	(META_VARIABLE)(standardRecordParams.maxVars), *pMaxAssignSizeForMsmIndexer);
	if (status != META_SUCCESS)
	{
		return(status);
	}
#endif

	if ((status = MetaMwInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}

#ifdef META_BUILD_HN
	if ((status = MetaNetInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(META_FAILURE);
	}
#endif
#ifndef META_BUILD_HN_CLIENT
/*	if ((status = MetaRaspInit(RASP_BUFFERED_EVENTS)) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}*/
#endif

#ifdef META_BUILD_LEGACY
	if ((status = MetaVerifierInit(MAX_PECM_PREPARE)) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}

#endif

#ifdef META_BUILD_MHA
	if ((status = MetaCloneInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}
#endif

	if ((status = MetaServicesInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}
	if ((status = MetaRecordPlayInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}

#ifdef META_BUILD_IFRAME_DET
	if ((status = MetaDetectInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(META_FAILURE);
	}
#endif

#ifdef META_BUILD_IFRAME_DSS
	if ((status = MetaIFrameDSSInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(META_FAILURE);
	}
#endif

#ifdef	META_BUILD_IFRAME_ATSC
	if ((status = MetaIFrameATSCInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(META_FAILURE);
	}
#endif

#ifdef	META_BUILD_IFRAME_A3
	if ((status = MetaIFrameA3Init()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(META_FAILURE);
	}
#endif

#ifdef	META_BUILD_IFRAME_AVC_SKYHD
	if ((status = MetaIFrameAVCInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(META_FAILURE);
	}
#endif

#if (defined META_BUILD_ES_PES_INDEXING) && (!defined META_IGNORE_IFRAME_DETECTION)
	if ((status = MetaIFrameUPCInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(META_FAILURE);
	}
	if ((status = MetaAudInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(META_FAILURE);
	}
#endif

#ifndef META_BUILD_HN_CLIENT
#ifdef META_BUILD_IXTV
	if ((status = NptMonInit()) != XSTATUS_OK)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(META_FAILURE);
	}
	if ((status = MetaDtcInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(META_FAILURE);
	}
	if ((status = MetaAtcInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(META_FAILURE);
	}
#endif
#endif

#ifdef META_PDL
	if ((status = MetaPdlInit()) != META_SUCCESS)
	{
		/* TBD: if PDL will have milesotnes, add here a call to MIL_LOG_1 */
		return(META_FAILURE);
	}
#endif

#ifdef XTVSER_CONFIG_XDAT_ON
	if ((status = MetaXdatInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}
#endif

#ifdef META_MFS_PLATFORM
	if ((status = MetaMfsInit()) != META_SUCCESS)
	{
		return(status);
	}
#endif

#ifdef META_BUILD_FUSION
	if ((status = MSMRaspInit()) != META_SUCCESS)
	{
		return(status);
	}
	if ((status = MetaUtcInit()) != META_SUCCESS)
	{
		return(status);
	}
#ifdef META_SHARED_PLANNER
	if ((status = MetaExportInit()) != META_SUCCESS)
	{
		return(status);
	}
#endif
#endif

	status = MetaAlmInit();
	if (status != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}



	/* allocate the memory according to the all component request */
	/* This assumes that all modules already requested their memory at Init time above */
	status = MetaMemAllocAllBuffers();
	if (status != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}

	status = MetaSupportSecondInit();
	if (status != META_SUCCESS)
	{
		META_PRINT_WARN_2 ("Milestone : INIT_MDI__MESSAGE_LEVEL_%d, status=%s", messageLevel, MetaUtlStatusToString(status));
		return(META_FAILURE);
	}

#if defined (META_BUILD_FUSION) || defined (META_BUILD_CUNIT)
		status = MSMIndexerSecondInit();
		if (status != META_SUCCESS)
		{
			META_PRINT_WARN_2 ("Milestone : INIT_MDI__MESSAGE_LEVEL_%d, status=%s", messageLevel, MetaUtlStatusToString(status));
			return(META_FAILURE);
		}
#endif
	status = MetaMwSecondInit();
	if (status != META_SUCCESS)
	{
		META_PRINT_WARN_2 ("Milestone : INIT_MDI__MESSAGE_LEVEL_%d, status=%s", messageLevel, MetaUtlStatusToString(status));
		return(META_FAILURE);
	}

	/*status = MetaRaspSecondInit();
	if (status != META_SUCCESS)
	{
		META_PRINT_WARN_2 ("Milestone : INIT_MDI__MESSAGE_LEVEL_%d, status=%s", messageLevel, MetaUtlStatusToString(status));
		return(META_FAILURE);
	}*/

	status = MetaServicesSecondInit();
	if (status != META_SUCCESS)
	{
		META_PRINT_WARN_2 ("Milestone : INIT_MDI__MESSAGE_LEVEL_%d, status=%s", messageLevel, MetaUtlStatusToString(status));
		return(META_FAILURE);
	}

	status = MetaRecordPlaySecondInit();
	if (status != META_SUCCESS)
	{
		META_PRINT_WARN_2 ("Milestone : INIT_MDI__MESSAGE_LEVEL_%d, status=%s", messageLevel, MetaUtlStatusToString(status));
		return(META_FAILURE);
	}

#if (defined META_BUILD_ES_PES_INDEXING) && (!defined META_IGNORE_IFRAME_DETECTION)
	status = MetaAudSecondInit();
	if (status != META_SUCCESS)
	{
		META_PRINT_WARN_2 ("Milestone : INIT_MDI__MESSAGE_LEVEL_%d, status=%s", messageLevel, MetaUtlStatusToString(status));
		return(META_FAILURE);
	}
#endif
#ifdef	META_BUILD_IFRAME_AVC_SKYHD
	status = MetaIFrameAVCSecondInit();
	if (status != META_SUCCESS)
	{
		META_PRINT_WARN_2 ("Milestone : INIT_MDI__MESSAGE_LEVEL_%d, status=%s", messageLevel, MetaUtlStatusToString(status));
		return(META_FAILURE);
	}
#endif
#if (defined META_BUILD_ES_PES_INDEXING) && (!defined META_IGNORE_IFRAME_DETECTION)
	status = MetaIFrameUPCSecondInit();
	if (status != META_SUCCESS)
	{
		META_PRINT_WARN_2 ("Milestone : INIT_MDI__MESSAGE_LEVEL_%d, status=%s", messageLevel, MetaUtlStatusToString(status));
		return(META_FAILURE);
	}
#endif
#ifdef META_PDL
	status = MetaPdlSecondInit();
	if (status != META_SUCCESS)
	{
		META_PRINT_WARN_2 ("Milestone : INIT_MDI__MESSAGE_LEVEL_%d, status=%s", messageLevel, MetaUtlStatusToString(status));
		return(META_FAILURE);
	}
#endif
	status = MetaMfsSecondInit();
	if (status != META_SUCCESS)
	{
		META_PRINT_WARN_2 ("Milestone : INIT_MDI__MESSAGE_LEVEL_%d, status=%s", messageLevel, MetaUtlStatusToString(status));
		return(META_FAILURE);
	}
#ifdef META_BUILD_FUSION
		status = MSMRaspSecondInit();
		if (status != META_SUCCESS)
		{
			META_PRINT_WARN_2 ("Milestone : INIT_MDI__MESSAGE_LEVEL_%d, status=%s", messageLevel, MetaUtlStatusToString(status));
			return(META_FAILURE);
		}
#endif
#if defined (META_SHARED_PLANNER) && defined (META_BUILD_FUSION)
	status = MetaExportSecondInit();
	if (status != META_SUCCESS)
	{
		META_PRINT_WARN_2 ("Milestone : INIT_MDI__MESSAGE_LEVEL_%d, status=%s", messageLevel, MetaUtlStatusToString(status));
		return(META_FAILURE);
	}
#endif
	status = MetaAlmSecondInit();
	if (status != META_SUCCESS)
	{
		META_PRINT_WARN_2 ("Milestone : INIT_MDI__MESSAGE_LEVEL_%d, status=%s", messageLevel, MetaUtlStatusToString(status));
		return(META_FAILURE);
	}

	/*
	  Release the Context Control Semaphore, allowing created tasks to start
	  processing.
	 */
	status = MetaUtlReleaseContextSem(META_NULL_HANDLE);
	if (status != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}

	MIL_LOG_1(META_SUCCESS, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);

	return(META_SUCCESS);
}
/*===========================================================================*/
#if 0
META_STATUS MetaEnableRasp()
{
	META_DEBUG_DEFINE_FUNC("MetaEnableRasp");

	META_STATUS		status;

	status = MetaRaspEnableRasp();
	if (status != META_SUCCESS)
	{
		META_PRINT_WARN_1("MetaRaspEnableRasp failed, returned status=0x%x, ligitimate only for digibox",status);
	}

	return status;
}
#endif

/*===========================================================================*/

META_STATUS MetaShutdown (void)
{
	META_DEBUG_DEFINE_FUNC("MetaShutdown");

	META_STATUS metaStatus;

	metaStatus = MetaAlmShutdown();
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_0 ("MetaAlmShutdown failed");
	}

#ifdef META_BUILD_FUSION
	metaStatus = MetaUtcShutdown();
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_0 ("MetaUtcShutdown failed");
	}
#endif

#if 0
#ifdef META_BUILD_FUSION
	metaStatus = MSMRaspShutdown();
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_0 ("MSMRaspShutdown failed");
	}
#endif
#endif

	metaStatus = MetaPrpShutdown();
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_0 ("MetaPrpShutdown failed");
	}

	metaStatus = MetaServicesShutdown();
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_0 ("MetaServicesShutdown failed");
	}

/*	metaStatus = MetaRaspShutdown();
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_0 ("MetaRaspShutdown failed");
	}*/

	metaStatus = MSMIndexerShutdown();
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_0 ("MSMIndexerShutdown failed");
	}

	/* meta_sup shut down meta_utl via meta_man */
	metaStatus = MetaSupportShutdown();
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_0 ("MetaSupportShutdown failed");
	}

	metaStatus = MetaMemoryShutdown();
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_0 ("MetaMemoryShutdown failed");
	}

	return metaStatus;
}

/******************** LOCAL FUNCTIONS *****************************************/

#if defined (META_BUILD_FUSION) || defined (META_BUILD_MHA)
/******************************************************************************
 *
 * updateStbParams -- update the STB PARAMS struct according to mBlock size
 *
 * the buffer cann't incluse more than two files (since only the current and
 * prev mblock are opened.
 * verifying that the buffer is not mare than half of mblcok, otherwise
 * correct it.
 *
 * INPUTS
 *		mblockMinTimeMinutes	mblock length
 *
 * OUTPUTS
 *		returns					META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS updateStbParams	(XULONG mblockMinTimeMinutes,XULONG extraPlaybackValueBufferSize)
{
	META_DEBUG_DEFINE_FUNC("updateStbParams");
	META_STATUS	metaStatus;
	XULONG	halfOfMblock;

	metaStatus = META_SUCCESS;
	META_PRINT_DEBUG_2 ("updating play valueWinWid from %lu, to %lu "
		"(addign EXTRA_PLAYBACK_VALUE_BUFFER_SIZE from the config file)",
		standardPlayParams.valueWinWid,
		standardPlayParams.valueWinWid + extraPlaybackValueBufferSize);
	standardPlayParams.valueWinWid += extraPlaybackValueBufferSize;

	halfOfMblock = (XULONG)(mblockMinTimeMinutes/2);
	if (halfOfMblock == 0U)
	{
		/*	if the mblock is 0, there won't be buffers at all.
			at the refresh, refresh won't occurred if the files are too small */
		halfOfMblock = 1U;
	}

	if (RECORD_CACHE_MIN>halfOfMblock)
	{
		META_PRINT_WARN_3 ("RECORD_CACHE_MIN>(mblockMinTimeMinutes/2), [%d>%lu] "
			"setting it to %lu",
			RECORD_CACHE_MIN,
			halfOfMblock,
			halfOfMblock);

		META_PRINT_WARN_2 ("updating record indexWinWid from %lu, to %lu",
			standardRecordParams.indexWinWid,
			INDEXES_PER_MIN*halfOfMblock);
		standardRecordParams.indexWinWid	= INDEXES_PER_MIN*halfOfMblock;

		META_PRINT_WARN_2 ("updating record assignWinWid from %lu, to %lu",
			standardRecordParams.assignWinWid,
			ASSIGNS_PER_MIN*halfOfMblock);
		standardRecordParams.assignWinWid	= ASSIGNS_PER_MIN*halfOfMblock;

		/* assuming META_FOXTEL_IQ2 is not defined (not exist in fusion) */
		META_PRINT_WARN_2 ("updating record valueWinWid from %lu, to %lu",
			standardRecordParams.valueWinWid,
			VALUE_BYTES_PER_MIN*halfOfMblock);
		standardRecordParams.valueWinWid	= VALUE_BYTES_PER_MIN*halfOfMblock;
	}

	if (ASSIGN_RECORD_CACHE_MIN>halfOfMblock)
	{
		META_PRINT_WARN_3 ("ASSIGN_RECORD_CACHE_MIN>(mblockMinTimeMinutes/2), [%u>%lu] "
			"setting it to %lu",
			ASSIGN_RECORD_CACHE_MIN,
			halfOfMblock,
			halfOfMblock);

		META_PRINT_WARN_2 ("updating record assignBufWid from %lu, to %lu",
			standardRecordParams.assignBufWid,
			ASSIGNS_PER_MIN*halfOfMblock);
		standardRecordParams.assignBufWid	= ASSIGNS_PER_MIN*halfOfMblock;
	}

	if (PLAY_CACHE_MIN>halfOfMblock)
	{
		META_PRINT_WARN_3 ("PLAY_CACHE_MIN>(mblockMinTimeMinutes/2), [%u>%lu]"
			"setting it to %lu",
			PLAY_CACHE_MIN,
			halfOfMblock,
			halfOfMblock);

		META_PRINT_WARN_2 ("updating play indexWinWid from %lu, to %lu",
			standardPlayParams.indexWinWid,
			INDEXES_PER_MIN*halfOfMblock);
		standardPlayParams.indexWinWid	= INDEXES_PER_MIN*halfOfMblock;

		META_PRINT_WARN_2 ("updating clear play indexWinWid from %lu, to %lu",
			standardClearPlayParams.indexWinWid,
			INDEXES_PER_MIN*halfOfMblock);
		standardClearPlayParams.indexWinWid	= INDEXES_PER_MIN*halfOfMblock;

		META_PRINT_WARN_2 ("updating play valueWinWid from %lu, to %lu",
			standardPlayParams.valueWinWid,
			VALUE_BYTES_PER_MIN*halfOfMblock+PMT_BYTES);
		standardPlayParams.valueWinWid	= VALUE_BYTES_PER_MIN*halfOfMblock+PMT_BYTES;
		if (standardPlayParams.valueWinWid < extraPlaybackValueBufferSize)
		{

			META_PRINT_ERROR_2 ("standardPlayParams.valueWinWid < extraPlaybackValueBufferSize, %lu<%lu. "
								"pls update the MDI params",
								standardPlayParams.valueWinWid,
								VALUE_BYTES_PER_MIN*halfOfMblock);
			metaStatus = META_FAILURE;
		}
	}


	if (ASSIGN_PLAY_CACHE_MIN>halfOfMblock)
	{
		META_PRINT_WARN_3 ("ASSIGN_PLAY_CACHE_MIN>(mblockMinTimeMinutes/2), [%u>%lu] "
			"setting it to %lu",
			ASSIGN_PLAY_CACHE_MIN,
			halfOfMblock,
			halfOfMblock);

		META_PRINT_WARN_2 ("updating play indexWinWid from %lu, to %lu",
			standardPlayParams.assignWinWid,
			ASSIGNS_PER_MIN*halfOfMblock);
		standardPlayParams.assignWinWid	= ASSIGNS_PER_MIN*halfOfMblock;
	}
	return metaStatus;
}
#endif

/******************************************************************************
 *
 * printIncludeHello -- print include file messages
 *
 * This function prints the Hello messages of any include files that have
 * defined them.  This helps to ensure compatibility of files distributed
 * outside NDS.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS printIncludeHello	(void)
{
	META_DEBUG_DEFINE_FUNC("printIncludeHello");

#ifdef _INC_META_DEF_HELLO
	META_PRINT_DEBUG_1( "%s", _INC_META_DEF_HELLO);
#endif
#ifdef _INC_META_UTL_HELLO
	META_PRINT_DEBUG_1( "%s", _INC_META_UTL_HELLO);
#endif
#ifdef _INC_META_MAN_HELLO
	META_PRINT_DEBUG_1( "%s", _INC_META_MAN_HELLO);
#endif
#ifdef _INC_META_SUP_HELLO
	META_PRINT_DEBUG_1( "%s", _INC_META_SUP_HELLO);
#endif
#ifdef _INC_META_SRV_HELLO
	META_PRINT_DEBUG_1( "%s", _INC_META_SRV_HELLO);
#endif
#ifdef _INC_META_MW_HELLO
	META_PRINT_DEBUG_1( "%s", _INC_META_MW_HELLO);
#endif
#ifdef _INC_META_RPL_HELLO
	META_PRINT_DEBUG_1( "%s", _INC_META_RPL_HELLO);
#endif
#ifdef _INC_META_RSP_HELLO
	META_PRINT_DEBUG_1( "%s", _INC_META_RSP_HELLO);
#endif
#ifdef _INC_META_VER_HELLO
	META_PRINT_DEBUG_1( "%s", _INC_META_VER_HELLO);
#endif
#ifdef _INC_META_NPT_HELLO
	META_PRINT_DEBUG_1( "%s", _INC_META_NPT_HELLO);
#endif
#ifdef _INC_META_NET_HELLO
	META_PRINT_DEBUG_1( "%s", _INC_META_NET_HELLO);
#endif
#ifdef _INC_META_STB_HELLO
	META_PRINT_DEBUG_1( "%s", _INC_META_STB_HELLO);
#endif

	return(META_SUCCESS);
}

/******************** TEST FUNCTIONS ******************************************/

#ifndef META_NON_DEBUG
#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
void MetaRecordStat	(META_CONTEXT			masterConHandle,
							 int					fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaRecordStat");

	META_STATUS			metaStatus;


	META_PRINT_WARN_1( "%s", MDI_VersionString);
	META_PRINT_DEBUG_1( "%s", helloString);
	printIncludeHello();

	META_PRINT_DEBUG_2( "MetaStat: %u-minute Record cache; %u-minute Play cache.",
				  RECORD_CACHE_MIN,
				  PLAY_CACHE_MIN);

	if ((metaStatus = MetaSupPrintRecordStatus(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaSupPrintRecordStatus(%lu,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}
	if ((metaStatus = MetaMwPrintStatus(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaMwPrintStatus(%lu,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}
	if ((metaStatus = MetaSrvPrintRecordStatus(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaSrvPrintRecordStatus(%lu,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}
	if ((metaStatus = MetaContextStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaContextStat(%lu,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}
/*	if ((metaStatus = MetaRaspStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaRaspStat(%lu,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}*/

#ifdef META_BUILD_LEGACY
	if ((metaStatus = MetaVerifierRecordStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaVerifierRecordStat(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}
#endif


#ifdef META_BUILD_IFRAME_DET
	if ((metaStatus = MetaDetectContextStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaDetectContextStat(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}
#endif

#ifdef META_BUILD_IFRAME_DSS
	if ((metaStatus = MetaIFrameDSSStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaIFrameDSSStat(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}
#endif

#ifdef META_BUILD_IFRAME_ATSC
	if ((metaStatus = MetaIFrameATSCStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaIFrameATSCStat(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}

#endif

#ifdef META_BUILD_IFRAME_A3
	if ((metaStatus = MetaIFrameA3Stat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaIFrameA3Stat(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}
#endif

#ifdef META_BUILD_IFRAME_AVC_SKYHD

	if ((metaStatus = MetaIFrameAVCStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaIFrameAVCStat(%lu,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}
#endif


#ifndef META_BUILD_HN_CLIENT
#ifdef META_BUILD_IXTV
	if ((metaStatus = MetaNptPrintStatus(masterConHandle, fullStat)) != XSTATUS_OK)
	{
		META_PRINT_FATAL_3( "MetaNptPrintStatus(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}
	if ((metaStatus = MetaAtcContextStatus(masterConHandle, fullStat)) != XSTATUS_OK)
	{
		META_PRINT_FATAL_3( "MetaAtcContextStatus(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}
	if ((metaStatus = MetaDtcContextStatus(masterConHandle, fullStat)) != XSTATUS_OK)
	{
		META_PRINT_FATAL_3( "MetaDtcContextStatus(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}
#endif
#endif
}
#endif
#endif	/* #ifndef META_NON_DEBUG */

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaPlayStat	(META_CONTEXT			playConHandle,
							 int					fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaPlayStat");
	META_STATUS			finalStatus;
	META_STATUS			tempStatus;
#ifdef META_BUILD_IXTV
	XSTATUS				xStatus;
#endif

	META_PRINT_WARN_1( "%s", MDI_VersionString);
	META_PRINT_DEBUG_1( "%s", helloString);
	printIncludeHello();

	META_PRINT_DEBUG_2( "MetaStat: %u-minute Record cache; %u-minute Play cache.",
				  RECORD_CACHE_MIN,
				  PLAY_CACHE_MIN);

	if ((finalStatus = MetaSupPrintPlayStatus(playConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaSupPrintPlayStatus(%lu,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  finalStatus);
	}
	if ((tempStatus = MetaMwPrintStatus(playConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaMwPrintStatus(%lu,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaSrvPrintPlayStatus(playConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaSrvPrintPlayStatus(%lu,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaContextStat(playConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaContextStat(%lu,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}

#ifdef META_BUILD_LEGACY
	if ((tempStatus = MetaVerifierPlayStat(playConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaVerifierPlayStat(%u,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
#endif

#ifndef META_BUILD_HN_CLIENT
#ifdef META_BUILD_IXTV
	if ((xStatus = NptMonPlayStatus(playConHandle, fullStat)) != XSTATUS_OK)
	{
		META_PRINT_FATAL_3( "NptMonPrintStatus(%u,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  xStatus);
		finalStatus = META_FAILURE;
	}
#endif
#endif

#ifdef META_BUILD_HN
	if ((tempStatus = MetaNetStat(playConHandle, fullStat)) != XSTATUS_OK)
	{
		META_PRINT_FATAL_3( "MetaNetStat(%u,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = META_FAILURE;
	}
#endif

	return(finalStatus);
}
#endif	/* #ifndef META_NON_DEBUG */

