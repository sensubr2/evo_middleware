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

#define FILE_NAME			"meta_stb.c"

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

#include "mdi_version.h"

#ifndef META_BUILD_INC_XTVSERV
static const char *MDI_VersionString	= "@(#)"MODULE_NAME" "MDI_VERSION" "IFRAME_DET" "IFRAME_DSS" "IFRAME_ATSC" "IFRAME_A3" "IFRAME_AVC_SKYHD" "IXTV" "FILE_DATE;
#else
const char *MDI_VersionString	= XTVSER_VERSION_STRING(MODULE_NAME, MDI_VERSION);
#endif
static const char *helloString	= FILE_NAME;

static const char *RcsId			= \
	"@@"MODULE_NAME_NDSUK"@ObjectVer@"MDI_VERSION_NDSUK"@"BUILD_PROCESSOR"@"BUILD_MESSAGE"@"FILE_DATE_NDSUK"@";

#include "meta_def.h"
#include "meta_utl.h"
#include "meta_man.h"
#include "meta_sup.h"
#include "meta_srv.h"
#include "meta_sri.h"
#include "meta_mw.h"
#include "meta_rpi.h"
#include "meta_rsp.h"
#include "meta_var.h"
#include "meta_ver.h"

#ifdef META_SUPPORT_STORE_DRM_DATA
#include "meta_sublicense_index.h"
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

#ifdef META_BDL
#include "meta_ext_rasp_int.h"
#endif

#include "mil_debug_api.h"	/* for Milestones debug */
#include "mil_xtv_mdi_milestones.h"	/* for Milestones debug */

#include "meta_stb.h"		/* STB-independent include file for this module */
#include "porting.h"		/* For NDS_OS_InitPortingLayer */

/******************** TYPE DEFINITIONS ****************************************/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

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
#define MAX_GROUPS					10
			/* allow up to 10 Groups, more than currently required			*/
#define MAX_VARIABLES				60
			/* allow up to 60 Variables, 2 for each CA component plus ...	*/
#define RECORD_CACHE_MIN		1
			/* 1 minute of cached data in buffers during Record time		*/
#define PLAY_CACHE_MIN			4
			/* 4 minutes of cached data in buffers during Play time			*/
#define ASSIGN_RECORD_CACHE_MIN	5
			/* 5 minutes of Assignments in Record Assignments Buffer		*/
#define ASSIGN_PLAY_CACHE_MIN	25
			/* 25 minutes of cached Assignments in buffers during Play		*/
#ifdef XTVSER_FEATURE_MDI_ENLARGED_PMT
#define PMT_BYTES				20000
#endif
			/* for Foxtel_IQ2 the PMT is very big (20Kb)				*/


/*
   in meta_ver from HR20 (which is the meta_ver for XTV6) we have noticed that in some
   cases the MDI prepare one more KP than defined. So for the moment we define the maximum
   to 5 since in non-HR20 platforms, the number of max prepared PECM was 6.
*/
#define MAX_PECM_PREPARE			5

#endif


/*
  Define the number of events that may be buffered at the RASP High Level.
 */
#define RASP_BUFFERED_EVENTS		400


/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
#endif

/*
  Define the standard Record, PDL, and Play parameters, using the constants defined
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
#ifdef XTVSER_FEATURE_MDI_ENLARGED_PMT
	((VALUE_BYTES_PER_MIN * RECORD_CACHE_MIN) + PMT_BYTES),	/* valueWinWid */
#else
	(VALUE_BYTES_PER_MIN * RECORD_CACHE_MIN),		/* valueWinWid		*/
#endif
	""												/* versionId set here to
														avoid compiler warning,
														will be changed in Init */
};
static STB_RECORD_PARAMS		standardPDLParams =
{
	(INDEXES_PER_MIN * RECORD_CACHE_MIN * 4),		/* indexWinWid		*/
	GROUP_LEVELS,									/* groupLevels		*/
	MAX_GROUPS,										/* maxGroups		*/
	MAX_VARIABLES,									/* maxVars			*/
	((MAX_GROUPS + MAX_VARIABLES) * 30),			/* nameBlockLen		*/
	(ASSIGNS_PER_MIN * ASSIGN_RECORD_CACHE_MIN),	/* assignBufWid		*/
	(ASSIGNS_PER_MIN * RECORD_CACHE_MIN),			/* assignWinWid		*/
#ifdef XTVSER_FEATURE_MDI_ENLARGED_PMT
	((VALUE_BYTES_PER_MIN * RECORD_CACHE_MIN) + PMT_BYTES),	/* valueWinWid */
#else
	(VALUE_BYTES_PER_MIN * RECORD_CACHE_MIN),		/* valueWinWid		*/
#endif
	""												/* versionId set here to
														avoid compiler warning,
														will be changed in Init */
};
static STB_PLAY_PARAMS		standardPlayParams =
{
	(INDEXES_PER_MIN * PLAY_CACHE_MIN),				/* indexWinWid		*/
	(ASSIGNS_PER_MIN * ASSIGN_PLAY_CACHE_MIN),		/* assignWinWid		*/
#ifdef XTVSER_FEATURE_MDI_ENLARGED_PMT
	((VALUE_BYTES_PER_MIN * PLAY_CACHE_MIN) + PMT_BYTES)	/* valueWinWid */
#else
	(VALUE_BYTES_PER_MIN * PLAY_CACHE_MIN)			/* valueWinWid		*/
#endif
};

/*
  Allocate space for the Memory Allocation Pool, which is passed to module
  meta_mw at initialization.  We allocate 170 KB, which should be enough for all
  current requirements.
 */
static XULONG					MemAllocPool[MEM_POOL_LW + DISK_SECTOR_UNIT];

/*
  A flag that signs whether the Metadata is initialized.
  It is turned on in MetaInit and turned off in MetaShutdown
  (in the future, meanwhile MetaShutdown is a stub).
 */
static XBOOL					isAlreadyInitialized = XFALSE;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaInit	(META_MESSAGE_LEVEL		messageLevel)
{
	META_STATUS				status;
	int					osStatus;
#ifndef META_NON_DEBUG
	XBOOL					bStack20kDefined;
	XBOOL					b4SrDefined;
	XBOOL					bEnlargedPmtDefined;
	XBOOL					bMpeg4Defined;
	XBOOL					bSupport4k;
	XBOOL					bBdlDefined;
#endif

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
		META_PRINT_0  (moduleDebug, "MetaInit is called again");
		return(META_SUCCESS);
	}

	isAlreadyInitialized = XTRUE;

#ifndef META_NON_DEBUG
#ifdef	XTVSER_CONFIG_MIN_STACK_20K
		bStack20kDefined	= XTRUE;
#else
		bStack20kDefined	= XFALSE;
#endif
#ifdef	XTVSER_FEATURE_SUPPORT_4SR
		b4SrDefined		= XTRUE;
#else
		b4SrDefined		= XFALSE;
#endif
#ifdef	XTVSER_FEATURE_MDI_ENLARGED_PMT
		bEnlargedPmtDefined = XTRUE;
#else
		bEnlargedPmtDefined = XFALSE;
#endif
#ifdef	XTVSER_FEATURE_MDI_MPEG4
		bMpeg4Defined		= XTRUE;
#else
		bMpeg4Defined		= XFALSE;
#endif
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
		bSupport4k		= XTRUE;
#else
		bSupport4k		= XFALSE;
#endif
#ifdef META_BDL
		bBdlDefined	= XTRUE;
#else
		bBdlDefined	= XFALSE;
#endif

	META_PRINT_6  (META_MESSAGE_WARN,
		"mdi defines: XTVSER_CONFIG_MIN_STACK_20K=%s, XTVSER_FEATURE_SUPPORT_4SR"
		"=%s, XTVSER_FEATURE_MDI_ENLARGED_PMT=%s, XTVSER_FEATURE_MDI_MPEG4=%s, "
		"XTVSER_FEATURE_SUPPORT_4K_DRIVE=%s, META_BDL=%s",
		bStack20kDefined==XTRUE?"on":"off",
		b4SrDefined==XTRUE?"on":"off",
		bEnlargedPmtDefined==XTRUE?"on":"off",
		bMpeg4Defined==XTRUE?"on":"off",
		bSupport4k==XTRUE?"on":"off",
		bBdlDefined==XTRUE?"on":"off");

#endif /*META_NON_DEBUG*/

#ifdef META_MESSAGE_DEFAULT
	if (META_MESSAGE_DEFAULT > messageLevel)
	{
       messageLevel = (META_MESSAGE_LEVEL)META_MESSAGE_DEFAULT;
	}
#endif

#ifdef META_INIT_PORTING_LAYER
	if ((osStatus = NDS_OS_InitPortingLayer()) != NDS_OS_STATUS_OK)
	{
			META_PRINT_1  (META_MESSAGE_FATAL, "NDS_OS_InitPortingLayer returned status %u.",
							osStatus);
			return(META_FAIL_RTOS);
	}
#endif
	/*
	  Now initialize other modules in the Meta Manager.
	  This must be the first one as it initializes XDEBUG
	 */
	if ((status = MetaUtlInit()) != META_SUCCESS)
	{
		return(status);
	}

	if ((status = MetaUtlPrintfSetLevel(messageLevel)) != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaUtlPrintfSetLevel(%u) returned status %u.",
					  messageLevel,
					  status);
	}

	/*
	  The component signon message is REQUIRED.  The module one need be printed
	  only if Debug messages are being printed.
	 */
	META_PRINT_1  (META_MESSAGE_REQUIRED, "%s", MDI_VersionString);
	META_PRINT_1  (moduleDebug, "%s", helloString);
	printIncludeHello();
	META_PRINT_4  (moduleDebug, "Meta max contexts %u max ver rec con %u max ver play con %u memory pool %u",
				  META_MAX_CONTEXTS,
				  VER_MAX_RECORD_CONTEXTS,
				  VER_MAX_PLAY_CONTEXTS,
				  MEM_POOL_LW*sizeof(XULONG));

	standardRecordParams.versionId = MDI_VersionString;
	standardPDLParams.versionId = MDI_VersionString;
	if ((status = MetaSupportInit(&standardRecordParams, &standardPDLParams, &standardPlayParams)) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}
	
	if ((status = MetaMstInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}
	
	if ((status = MetaMwInit(MemAllocPool, MEM_POOL_LW)) != META_SUCCESS)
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
#if (!defined META_BUILD_HN_CLIENT) && (!defined FOSH_NO_RASP_DEVICE)
	if ((status = MetaRaspInit(RASP_BUFFERED_EVENTS)) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}
#endif
	if ((status = MetaVerifierInit(MAX_PECM_PREPARE)) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}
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

#ifdef	META_BUILD_ES_PES_INDEXING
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

#ifdef META_SUPPORT_STORE_DRM_DATA
if ((status = MetaSubLicense_Index_Init()) != XSTATUS_OK)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(META_FAILURE);
	}
#endif

#ifdef META_PDL
	if ((status = MetaPdlInit()) != META_SUCCESS)
	{
		/* TBD: if PDL will have milesotnes, add here a call to MIL_LOG_1 */
		return(META_FAILURE);
	}
#endif

#ifdef META_BDL
	if ((status = MetaExtRaspInit()) != META_SUCCESS)
	{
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
	/* must be the last one to register for start/stop notification to be able
	to provide service to other components during their start/stop notifies */
	if ((status = MetaMwPostInit()) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(META_FAILURE);
	}
	/*
	  Release the Context Control Semaphore, allowing created tasks to start
	  processing.
	 */
	if ((status = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		MIL_LOG_1(status, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);
		return(status);
	}

	MIL_LOG_1(META_SUCCESS, INIT_MDI__MESSAGE_LEVEL_d, messageLevel);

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
	META_PRINT_1  (moduleDebug, "%s", _INC_META_DEF_HELLO);
#endif
#ifdef _INC_META_UTL_HELLO
	META_PRINT_1  (moduleDebug, "%s", _INC_META_UTL_HELLO);
#endif
#ifdef _INC_META_MAN_HELLO
	META_PRINT_1  (moduleDebug, "%s", _INC_META_MAN_HELLO);
#endif
#ifdef _INC_META_SUP_HELLO
	META_PRINT_1  (moduleDebug, "%s", _INC_META_SUP_HELLO);
#endif
#ifdef _INC_META_SRV_HELLO
	META_PRINT_1  (moduleDebug, "%s", _INC_META_SRV_HELLO);
#endif
#ifdef _INC_META_MW_HELLO
	META_PRINT_1  (moduleDebug, "%s", _INC_META_MW_HELLO);
#endif
#ifdef _INC_META_RPL_HELLO
	META_PRINT_1  (moduleDebug, "%s", _INC_META_RPL_HELLO);
#endif
#ifdef _INC_META_RSP_HELLO
	META_PRINT_1  (moduleDebug, "%s", _INC_META_RSP_HELLO);
#endif
#ifdef _INC_META_VER_HELLO
	META_PRINT_1  (moduleDebug, "%s", _INC_META_VER_HELLO);
#endif
#ifdef _INC_META_NPT_HELLO
	META_PRINT_1  (moduleDebug, "%s", _INC_META_NPT_HELLO);
#endif
#ifdef _INC_META_NET_HELLO
	META_PRINT_1  (moduleDebug, "%s", _INC_META_NET_HELLO);
#endif
#ifdef _INC_META_STB_HELLO
	META_PRINT_1  (moduleDebug, "%s", _INC_META_STB_HELLO);
#endif

	return(META_SUCCESS);
}

/******************** TEST FUNCTIONS ******************************************/

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaRecordStat	(META_CONTEXT			masterConHandle,
							 int					fullStat)
{
	META_STATUS			finalStatus;
	META_STATUS			tempStatus;


	META_PRINT_1  (moduleDebug, "%s", MDI_VersionString);
	META_PRINT_1  (moduleDebug, "%s", helloString);
	printIncludeHello();

	META_PRINT_2  (moduleDebug, "MetaStat: %u-minute Record cache; %u-minute Play cache.",
				  RECORD_CACHE_MIN,
				  PLAY_CACHE_MIN);

	if ((finalStatus = MetaSupPrintRecordStatus(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaSupPrintRecordStatus(%#x,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  finalStatus);
	}
	if ((tempStatus = MetaMwPrintStatus(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaMwPrintStatus(%#x,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaSrvPrintRecordStatus(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaSrvPrintRecordStatus(%#x,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaContextStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaContextStat(%#x,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaRaspStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaRaspStat(%#x,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaVerifierRecordStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaVerifierRecordStat(%#x,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}


#ifdef META_BUILD_IFRAME_DET
	if ((tempStatus = MetaDetectContextStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaDetectContextStat(%#x,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
#endif

#ifdef META_BUILD_IFRAME_DSS
	if ((tempStatus = MetaIFrameDSSStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaIFrameDSSStat(%#x,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
#endif

#ifdef META_BUILD_IFRAME_ATSC
	if ((tempStatus = MetaIFrameATSCStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaIFrameATSCStat(%#x,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}

#endif

#ifdef META_BUILD_IFRAME_A3
	if ((tempStatus = MetaIFrameA3Stat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaIFrameA3Stat(%#x,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;

	}
#endif

#ifdef META_BUILD_IFRAME_AVC_SKYHD

	if ((tempStatus = MetaIFrameAVCStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaIFrameAVCStat(%#x,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;

	}
#endif


#ifndef META_BUILD_HN_CLIENT
#ifdef META_BUILD_IXTV
	if ((tempStatus = MetaNptPrintStatus(masterConHandle, fullStat)) != XSTATUS_OK)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaNptPrintStatus(%#x,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaAtcContextStatus(masterConHandle, fullStat)) != XSTATUS_OK)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaAtcContextStatus(%#x,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaDtcContextStatus(masterConHandle, fullStat)) != XSTATUS_OK)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaDtcContextStatus(%#x,%u) returned status %u.",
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

/*===========================================================================*/
META_STATUS MetaPlayStat	(META_CONTEXT			playConHandle,
							 int					fullStat)
{
	META_STATUS			finalStatus;
	META_STATUS			tempStatus;
#ifdef META_BUILD_IXTV
	XSTATUS				xStatus;
#endif

	META_PRINT_1  (moduleDebug, "%s", MDI_VersionString);
	META_PRINT_1  (moduleDebug, "%s", helloString);
	printIncludeHello();

	META_PRINT_2  (moduleDebug, "MetaStat: %u-minute Record cache; %u-minute Play cache.",
				  RECORD_CACHE_MIN,
				  PLAY_CACHE_MIN);

	if ((finalStatus = MetaSupPrintPlayStatus(playConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaSupPrintPlayStatus(%#x,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  finalStatus);
	}
	if ((tempStatus = MetaSrvPrintPlayStatus(playConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaSrvPrintPlayStatus(%#x,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}
	if ((tempStatus = MetaContextStat(playConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaContextStat(%#x,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}

	if ((tempStatus = MetaVerifierPlayStat(playConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaVerifierPlayStat(%#x,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = tempStatus;
	}

#ifndef META_BUILD_HN_CLIENT
#ifdef META_BUILD_IXTV
	if ((xStatus = NptMonPlayStatus(playConHandle, fullStat)) != XSTATUS_OK)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "NptMonPrintStatus(%#x,%u) returned status %u.",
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
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaNetStat(%#x,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  tempStatus);
		finalStatus = META_FAILURE;
	}
#endif

	return(finalStatus);
}
