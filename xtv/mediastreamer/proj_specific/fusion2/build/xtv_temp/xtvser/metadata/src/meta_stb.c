/******************************************************************************
 *
 * meta_stb.c -- XTV Services (Metadata) STB-specific source file
 *
 * This file contains functions that implements STB-specific services for XTV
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
#define MODULE_VERSION			"XTV5.4.2.13"
								/*
								  Version labeling as per XT-P198A:
								  3		-- major version number
								  .nn	-- minor version number
								  a		-- revision
								 */
#define MODULE_VERSION_NDSUK	"4.02.13"
								/*
								  Same, but as per NDS-UK requirements.
								 */

#define FILE_NAME				"$Workfile: Meta_stb.c $"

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

#define MODULE_OPTIONS			""

#ifdef META_BUILD_IFRAME_DET
	#define MODULE_OPTIONS			"MODULE_OPTIONS" " (ID)"
#else
	#ifdef META_BUILD_IFRAME_DSS
		#define MODULE_OPTIONS			"MODULE_OPTIONS" "(IS)"
	#endif
	#ifdef META_BUILD_IFRAME_ATSC  
		#define MODULE_OPTIONS			"MODULE_OPTIONS" "(IT)"
	#endif

#ifdef META_BUILD_IFRAME_A3  
		#define MODULE_OPTIONS			"MODULE_OPTIONS" "(A3)"
#endif

	#ifdef META_BUILD_IFRAME_AVC_SKYHD  
	#define MODULE_OPTIONS			"(IH)"
	#endif

#endif

#ifndef META_BUILD_HN_CLIENT
#ifdef META_BUILD_IXTV
	#define MODULE_OPTIONS			"MODULE_OPTIONS" "(iX)"
#endif
#endif

/*
  Define identification strings for the What utility, for the Hello message, and
  for NDS UK.
 */
static const char *whatString		= "@(#)"MODULE_NAME" "MODULE_VERSION" "MODULE_OPTIONS" "FILE_DATE;
static const char *helloString		= FILE_NAME;
static const char RcsId[]			= \
	"@@"MODULE_NAME_NDSUK"@ObjectVer@"MODULE_VERSION_NDSUK"@"BUILD_PROCESSOR"@"BUILD_MESSAGE"@"FILE_DATE_NDSUK"@";

#include "meta_def.h"
#include "meta_utl.h"
#include "meta_man.h"
#include "meta_sup.h"
#include "meta_srv.h"
#include "meta_mw.h"
#include "meta_rpl.h"
#include "meta_rsp.h"
#include "meta_ver.h"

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

#include "meta_stb.h"		/* STB-independent include file for this module */


/******************** TYPE DEFINITIONS ****************************************/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static META_STATUS printIncludeHello	(void);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  Define constants used to compute Record and Play parameters.
 */
#define INDEXES_PER_MIN				(10 * 60)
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

/*
  Define the number of events that may be buffered at the RASP High Level.
 */
#define RASP_BUFFERED_EVENTS		400

#define MAX_PECM_PREPARE			3

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;

/*
  Define the standard Record and Play parameters, using the constants defined
  above.
 */
static STB_RECORD_PARAMS		standardRecordParams =
{
	(INDEXES_PER_MIN * RECORD_CACHE_MIN),			/* indexWinWid		*/
	GROUP_LEVELS,									/* groupLevels		*/
	MAX_GROUPS,										/* maxGroups		*/
	MAX_VARIABLES,									/* maxVars			*/
	((MAX_GROUPS + MAX_VARIABLES) * 30),			/* nameBlockLen		*/
	(ASSIGNS_PER_MIN * ASSIGN_RECORD_CACHE_MIN),	/* assignBufWid		*/
	(ASSIGNS_PER_MIN * RECORD_CACHE_MIN),			/* assignWinWid		*/
	(VALUE_BYTES_PER_MIN * RECORD_CACHE_MIN)		/* valueWinWid		*/
											/* versionId set below		*/
};
static STB_PLAY_PARAMS		standardPlayParams =
{
	(INDEXES_PER_MIN * PLAY_CACHE_MIN),				/* indexWinWid		*/
	(ASSIGNS_PER_MIN * ASSIGN_PLAY_CACHE_MIN),		/* assignWinWid		*/
	(VALUE_BYTES_PER_MIN * PLAY_CACHE_MIN)			/* valueWinWid		*/
};

/*
  Allocate space for the Memory Allocation Pool, which is passed to module
  meta_mw at initialization.  We allocate 170 KB, which should be enough for all
  current requirements.
 */
static XULONG					MemAllocPool[MEM_POOL_LW];

/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaInit -- XTV Services (Metadata) initialization
 *
 * This function initializes XTV Services (Metadata).  This involves
 * initialization of basic Services (Record and Play), followed by
 * initialization of additional Services.
 *
 * INPUTS
 *		messageLevel		the minimum level of messages to be printed,
 *							unless overwritten by META_MESSAGE_DEFAULT
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaInit	(META_MESSAGE_LEVEL		messageLevel)
{
	META_STATUS				status;

#ifdef META_MESSAGE_DEFAULT
	if (META_MESSAGE_DEFAULT > messageLevel)
	{
       messageLevel = META_MESSAGE_DEFAULT;
	}
#endif
	if ((status = MetaUtlPrintfSetLevel(messageLevel)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlPrintfSetLevel(%u) returned status %u.",
					  messageLevel,
					  status);
	}

	/*
	  The component signon message is REQUIRED.  The module one need be printed
	  only if Debug messages are being printed.
	 */
	MetaUtlPrintf(META_MESSAGE_REQUIRED, whatString);
	MetaUtlPrintf(moduleDebug, helloString);
	printIncludeHello();
	MetaUtlPrintf(moduleDebug, "Meta max contexts %u max ver rec con %u max ver play con %u memory pool %u",
				  META_MAX_CONTEXTS,
				  VER_MAX_RECORD_CONTEXTS,
				  VER_MAX_PLAY_CONTEXTS,
				  MEM_POOL_LW*sizeof(XULONG));

	standardRecordParams.versionId = whatString;
	if ((status = MetaSupportInit(&standardRecordParams, &standardPlayParams)) != META_SUCCESS)
	{
		return(status);
	}
	if ((status = MetaMwInit(MemAllocPool, MEM_POOL_LW)) != META_SUCCESS)
	{
		return(status);
	}
#ifdef META_BUILD_HN
	if ((status = MetaNetInit()) != META_SUCCESS)
	{
		return(META_FAILURE);
	}
#endif
#ifndef META_BUILD_HN_CLIENT
	if ((status = MetaRaspInit(RASP_BUFFERED_EVENTS)) != META_SUCCESS)
	{
		return(status);
	}
#endif
	if ((status = MetaVerifierInit(MAX_PECM_PREPARE)) != META_SUCCESS)
	{
		return(status);
	}
	if ((status = MetaServicesInit()) != META_SUCCESS)
	{
		return(status);
	}
	if ((status = MetaRecordPlayInit()) != META_SUCCESS)
	{
		return(status);
	}

#ifdef META_BUILD_IFRAME_DET
	if ((status = MetaDetectInit()) != META_SUCCESS)
	{
		return(META_FAILURE);
	}
#endif

#ifdef META_BUILD_IFRAME_DSS
	if ((status = MetaIFrameDSSInit()) != META_SUCCESS)
	{
		return(META_FAILURE);
	}
#endif

#ifdef	META_BUILD_IFRAME_ATSC	
	if ((status = MetaIFrameATSCInit()) != META_SUCCESS)
	{
		return(META_FAILURE);
	}
#endif

#ifdef	META_BUILD_IFRAME_A3	
	if ((status = MetaIFrameA3Init()) != META_SUCCESS)
	{
		return(META_FAILURE);
	}
#endif

#ifdef	META_BUILD_IFRAME_AVC_SKYHD
	if ((status = MetaIFrameAVCInit()) != META_SUCCESS)
	{
		return(META_FAILURE);
	}
#endif

#ifndef META_BUILD_HN_CLIENT
#ifdef META_BUILD_IXTV
	if ((status = NptMonInit()) != X_OK)
	{
		return(META_FAILURE);
	}
	if ((status = MetaDtcInit()) != META_SUCCESS)
	{
		return(META_FAILURE);
	}
	if ((status = MetaAtcInit()) != META_SUCCESS)
	{
		return(META_FAILURE);
	}
#endif
#endif

	/* must be the last one to register for start/stop notification to be able 
	to provide service to other components during their start/stop notifies */
	if ((status = MetaMwPostInit()) != META_SUCCESS)
	{
		return(META_FAILURE);
	}
	/*
	  Release the Context Control Semaphore, allowing created tasks to start
	  processing.
	 */
	if ((status = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(status);
	}

	return(META_SUCCESS);
}

/******************** LOCAL FUNCTIONS *****************************************/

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

#ifdef _INC_META_DEF_HELLO
	MetaUtlPrintf(moduleDebug, _INC_META_DEF_HELLO);
#endif
#ifdef _INC_META_UTL_HELLO
	MetaUtlPrintf(moduleDebug, _INC_META_UTL_HELLO);
#endif
#ifdef _INC_META_MAN_HELLO
	MetaUtlPrintf(moduleDebug, _INC_META_MAN_HELLO);
#endif
#ifdef _INC_META_SUP_HELLO
	MetaUtlPrintf(moduleDebug, _INC_META_SUP_HELLO);
#endif
#ifdef _INC_META_SRV_HELLO
	MetaUtlPrintf(moduleDebug, _INC_META_SRV_HELLO);
#endif
#ifdef _INC_META_MW_HELLO
	MetaUtlPrintf(moduleDebug, _INC_META_MW_HELLO);
#endif
#ifdef _INC_META_RPL_HELLO
	MetaUtlPrintf(moduleDebug, _INC_META_RPL_HELLO);
#endif
#ifdef _INC_META_RSP_HELLO
	MetaUtlPrintf(moduleDebug, _INC_META_RSP_HELLO);
#endif
#ifdef _INC_META_VER_HELLO
	MetaUtlPrintf(moduleDebug, _INC_META_VER_HELLO);
#endif
#ifdef _INC_META_NPT_HELLO
	MetaUtlPrintf(moduleDebug, _INC_META_NPT_HELLO);
#endif
#ifdef _INC_META_NET_HELLO
	MetaUtlPrintf(moduleDebug, _INC_META_NET_HELLO);
#endif
#ifdef _INC_META_STB_HELLO
	MetaUtlPrintf(moduleDebug, _INC_META_STB_HELLO);
#endif

	return(META_SUCCESS);
}

/******************** TEST FUNCTIONS ******************************************/

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaRecordStat -- print information about a recording
 *
 * This function shows the current status of a context.  This involves showing
 * the current status of all of the components initialized in MetaInit.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		fullStat			indicates detail of status information requested
 *
 * OUTPUTS
 *		returns			status of functions called
 *
 ******************************************************************************/

META_STATUS MetaRecordStat	(META_CONTEXT			masterConHandle,
							 int					fullStat)
{
	META_STATUS			finalStatus;
	META_STATUS			tempStatus;


	MetaUtlPrintf(moduleDebug, whatString);
	MetaUtlPrintf(moduleDebug, helloString);
	printIncludeHello();

	MetaUtlPrintf(moduleDebug, "MetaStat: %u-minute Record cache; %u-minute Play cache.",
				  RECORD_CACHE_MIN,
				  PLAY_CACHE_MIN);

	if ((finalStatus = MetaSupPrintRecordStatus(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupPrintRecordStatus(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  finalStatus);
	}
	if ((tempStatus = MetaMwPrintStatus(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaMwPrintStatus(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaSrvPrintRecordStatus(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSrvPrintRecordStatus(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaContextStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaContextStat(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaRaspStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaRaspStat(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaVerifierRecordStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVerifierRecordStat(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}


#ifdef META_BUILD_IFRAME_DET
	if ((tempStatus = MetaDetectContextStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaDetectContextStat(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
#endif

#ifdef META_BUILD_IFRAME_DSS
	if ((tempStatus = MetaIFrameDSSStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIFrameDSSStat(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
#endif

#ifdef META_BUILD_IFRAME_ATSC
	if ((tempStatus = MetaIFrameATSCStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIFrameATSCStat(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	
#endif

#ifdef META_BUILD_IFRAME_A3
	if ((tempStatus = MetaIFrameA3Stat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIFrameA3Stat(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
		
	}
#endif

#ifdef META_BUILD_IFRAME_AVC_SKYHD

	if ((tempStatus = MetaIFrameAVCStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIFrameAVCStat(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
		
	}
#endif


#ifndef META_BUILD_HN_CLIENT
#ifdef META_BUILD_IXTV
	if ((tempStatus = MetaNptPrintStatus(masterConHandle, fullStat)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaNptPrintStatus(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaAtcContextStatus(masterConHandle, fullStat)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaAtcContextStatus(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaDtcContextStatus(masterConHandle, fullStat)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaDtcContextStatus(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
#endif
#endif

	return(finalStatus);
}
#endif

/******************************************************************************
 *
 * MetaPlayStat -- print information about a playback
 *
 * This function shows the current status of a context.  This involves showing
 * the current status of all of the components initialized in MetaInit.
 *
 * INPUTS
 *		playConHandle				Context number
 *		fullStat			indicates detail of status information requested
 *
 * OUTPUTS
 *		returns			status of functions called
 *
 ******************************************************************************/

META_STATUS MetaPlayStat	(META_CONTEXT			playConHandle,
							 int					fullStat)
{
	META_STATUS			finalStatus;
	META_STATUS			tempStatus;
#ifdef META_BUILD_IXTV
	XSTATUS				xStatus;
#endif

	MetaUtlPrintf(moduleDebug, whatString);
	MetaUtlPrintf(moduleDebug, helloString);
	printIncludeHello();

	MetaUtlPrintf(moduleDebug, "MetaStat: %u-minute Record cache; %u-minute Play cache.",
				  RECORD_CACHE_MIN,
				  PLAY_CACHE_MIN);

	if ((finalStatus = MetaSupPrintPlayStatus(playConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupPrintPlayStatus(%u,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  finalStatus);
	}
	if ((tempStatus = MetaMwPrintStatus(playConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaMwPrintStatus(%u,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaSrvPrintPlayStatus(playConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSrvPrintPlayStatus(%u,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaContextStat(playConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaContextStat(%u,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	
	if ((tempStatus = MetaVerifierPlayStat(playConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVerifierPlayStat(%u,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}

#ifndef META_BUILD_HN_CLIENT
#ifdef META_BUILD_IXTV
	if ((xStatus = NptMonPlayStatus(playConHandle, fullStat)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "NptMonPrintStatus(%u,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  xStatus);
		finalStatus = META_FAILURE;
	}
#endif
#endif

#ifdef META_BUILD_HN
	if ((tempStatus = MetaNetStat(playConHandle, fullStat)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaNetStat(%u,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = META_FAILURE;
	}
#endif

	return(finalStatus);
}
