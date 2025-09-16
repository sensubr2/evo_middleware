/******************************************************************************
 *
 * meta_srv.c -- XTV Services (Metadata) general functions
 *
 * This file contains various functions provided by XTV Services (Metadata),
 * for use within XTV Services.
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 5-12-04 9:27 $
 *					 $Revision: 34 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */
#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_srv.c"
static const char *helloString		= FILE_NAME;
#endif

#include <stddef.h>
#include <string.h>
#include <time.h>

#if (!defined META_BUILD_MHA) || (defined META_BUILD_CUNIT)
#include "porting.h"
#else
#include "MHA_porting.h"
#endif

#include "meta_def.h"
#include "meta_def_nds.h"
#include "meta_utl.h"
#include "meta_mem.h"
#include "meta_mw.h"
#include "meta_params.h"
#include "meta_stb.h"
#include "meta_ind.h"
#include "meta_var.h"
#include "meta_sup.h"
#include "meta_rpi.h"
#include "meta_srv.h"
#include "meta_sri.h"
#ifdef META_BUILD_MHA
#include "meta_clone.h"
#include "meta_clone_int.h"
#endif

#ifndef META_BUILD_MHA
#include "meta_srv_prj.h"
#endif

#include "mil_debug_api.h"	/* for Milestones debug */
#include "mil_xtv_mdi_milestones.h"	/* for Milestones debug */

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_SRV_FILE_ID, "META_SRV");

/*
  The following should be defined to time the Cut and Divide functions.
  It prints the time for each, suppressing debug messages.
 */
/* #define TIME_CUT_DIVIDE */

/*
  Define a special What message if compiled for the OpenTV Test Application,
  because of the conditional compilation below.
 */
#ifdef META_REVB_TEST_APP
static const char *whatString		= "@(#)XTV Services (Metadata) for OpenTV Review Buffer test app";
#endif

/*
  Define the maximum number of Components that may store Record Start Data.
 */
#define MAX_RECSTART_COMPS		10

/*
  Define the maximum length of a Component's ID String, and of a unit of
  Record Start Data.
 */
#define RECSTART_ID_STRING_MAX	32

#ifdef META_FOXTEL_IQ2
#define RECSTART_DATA_MAX		20000 /* In foxtel IQ2 the PMT may be very big (20Kb) */
#else
#ifdef META_BUILD_MHA
#define RECSTART_DATA_MAX  1024
#else
#define RECSTART_DATA_MAX		1000
#endif
#endif

#define RECSTART_DATA_MIN       1000 /* This is in use for the buffer which is allocated
										in startRecordNotify
									  */


#define META_MAX_CONVERSION_CLIENTS		1	/*	max number of client that can
												register for conversion
											*/

/******************** TYPE DEFINITIONS ****************************************/
typedef enum _SRV_STATE
{
	SRV_PREPARE,
	SRV_RUNNING
} SRV_STATE;

typedef struct _RECSTART_DESC
{
	META_FN_GET_RS_DATA			fnGetRecStartData;
	META_FN_NOTIFY_RS_DATA		fnNotifyRecStartData;
	META_FN_CLEANUP_RS_DATA		fnCleanupStartData;
	char						idString[RECSTART_ID_STRING_MAX];
	SRV_STATE							stateToGetRecStartData;
} RECSTART_DESC;

/*
  Define a descriptor to store the time at which a recording was made, and the
  fields that we store in it.
 */
typedef struct _RECORD_TIME_DESC
{
	META_TIME					timeOffsetMsec;
	XULONG						recordTimeAnsiSec;
	XUCHAR                      timeData[10]; /* since this is a field of type VAR,
											  the data length is stored in the first byte
											  of the array */
	int                         dataType;
} RECORD_TIME_DESC;
enum
{
	FIELD_RECTIME_OFFSET = STRUCT_FIELD_INT_BASE,
	FIELD_RECTIME_ANSI,
	FIELD_TIME_DATA = STRUCT_FIELD_TYPE_VAR,
	FIELD_DATA_TYPE = STRUCT_FIELD_OPT_BASE,
};

/*
  Define a Context Descriptor for Record.
 */
typedef struct _SRV_RECORD_CONTEXT
{
	META_CONTEXT				masterConHandle;
	XCONNECTION					connectionHandle;
	META_TRANSPORT_STREAM_TYPE	tsType;
	META_ENCODING_STREAM_TYPE	encType;
} SRV_RECORD_CONTEXT;

/*
  Define a Context Descriptor for Playback.
 */
typedef struct _SRV_PLAY_CONTEXT
{
	META_CONTEXT				playConHandle;
	XCONNECTION					connectionHandle;
	RECORD_TIME_DESC			recordTimeDesc;
} SRV_PLAY_CONTEXT;

#ifdef META_PDL
typedef enum _META_SESSION_TYPE
{
	META_SESSION_TYPE_UNDEF			= 0,	   /*!< @brief undefined session type			*/
	META_SESSION_TYPE_MINIMAL_PLAY	= 1,	   /*!< @brief minimal playback session type	*/
	META_SESSION_TYPE_CONVERSION	= 2,	   /*!< @brief conversion type					*/
	META_SESSION_TYPE_LAST					   /*!< @brief Last value						*/
} META_SESSION_TYPE;


typedef struct _SRV_SESSION_DESC
{
	META_SESSION					sessionHandle;
	META_CONTEXT					playConHandle;
	META_PACKET_NUM					packetSize;
	META_SESSION_TYPE				sessionType;
	META_FN_CONTROL_FUNC_NOTIFY		fnControlNotify;
	META_USER_COOKIE				cookie;
} SRV_SESSION_DESC;
#endif

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static META_STATUS openRecordNotify	(META_CONTEXT				masterConHandle,
									 XCONNECTION				connectionHandle,
									 META_FILE_DIR			src_url);

static META_STATUS prepareRecordNotify	(META_CONTEXT			masterConHandle,
										 META_PREPARE_ACTIVITY	prepareActivity);

static META_STATUS closeRecordNotify	(META_CONTEXT				masterConHandle);

static META_STATUS recordRunningNotify	(META_CONTEXT				masterConHandle);

static META_STATUS openPlayNotify	(META_CONTEXT				playConHandle,
									 XCONNECTION				connectionHandle,
									 META_FILE_DIR				src_url,
									 const char				   *dest_url);

static META_STATUS closePlayNotify	(META_CONTEXT				playConHandle);

static void fnRecStartAssignNotify	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_ASSIGNMENT		assignHandle);

static void fnAssignNotifyCallback	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_ASSIGNMENT		assignHandle);

static META_STATUS fnAssignRecStartData	(META_CONTEXT				masterConHandle,
										 const char				   *variableName,
										 META_GROUP					groupHandle,
										 META_VALUE_LENGTH			dataLength,
										 const void				   *pData,
										 META_PACKET_NUM			assignPacket);

static void fnRecTransGetDataToCache	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 char				   *pDataBuffer,
								 unsigned int			bufferLength,
								 unsigned int		   *pDataLength);

static void fnRecEncGetDataToCache	(META_CONTEXT			masterConHandle,
							 XCONNECTION			connectionHandle,
							 char				   *pDataBuffer,
							 unsigned int			bufferLength,
							 unsigned int		   *pDataLength);

static void fnRecTransSaveData	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 char				   *pDataBuffer,
								 unsigned int			bufferLength,
								 unsigned int		   *pDataLength);

static void fnRecEncSaveData	(META_CONTEXT			masterConHandle,
							 XCONNECTION			connectionHandle,
							 char				   *pDataBuffer,
							 unsigned int			bufferLength,
							 unsigned int		   *pDataLength);

static void fnRecTransCleanup	(META_CONTEXT			masterConHandle);

static void fnRecEncCleanup	(META_CONTEXT			masterConHandle);

#ifndef META_BUILD_MHA
static void fnRecTimeGetData	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 char				   *pDataBuffer,
								 unsigned int			bufferLength,
								 unsigned int		   *pDataLength);

static void fnRecTimeNotify	(META_CONTEXT			playConHandle,
							 XCONNECTION			connectionHandle,
							 const char			   *dataBuffer,
							 unsigned int			dataLength,
							 META_TIME				dataTime,
							 META_PACKET_NUM		dataPacketNumber);
#endif

static META_STATUS getFirstAssignValue	(META_CONTEXT		playConHandle,
										const char		   *varName,
										char			   *pDataBuffer,
										unsigned int		bufferLength,
										unsigned int	   *pDataLength);

static META_STATUS getRecordContext	(META_CONTEXT				masterConHandle,
									 SRV_RECORD_CONTEXT		  **ppRecordContext);

static META_STATUS getPlayContext	(META_CONTEXT				playConHandle,
									 SRV_PLAY_CONTEXT		  **ppPlayContext);
#ifdef META_PDL
static META_STATUS getSessionDescBySession	(
									META_SESSION	sessionHandle,
									SRV_SESSION_DESC		  **ppSessionDesc);

static META_STATUS allocSessionHandle	(SRV_SESSION_DESC  **ppSessionDesc);

static META_STATUS acquireSessionSem(void);

static META_STATUS releaseSessionSem(void);

static void fnControlFunctionNotify(
								META_SESSION		sessionHandle,
								META_STATUS		    status,
								META_USER_COOKIE	cookie,
								META_REQUEST_TYPE	requestType,
								XULONG				requestParamsLen,
								void			   *pRequestParams,
								XULONG				additionalDescriptorsLen,
								XUCHAR			   *pAdditionalDescriptors);
#endif

static META_STATUS getValueOfUtcAssign(META_CONTEXT				playConHandle,
									   META_ASSIGNMENT          assignHandle,
									   const char                    *pAssign_data,
									   XULONG                  *pAssign_data_len,
									   META_TIME               *pAssignTime);

META_STATUS regRecStartData			(META_FN_GET_RS_DATA		fnGetRecStartData,
									 META_FN_NOTIFY_RS_DATA		fnNotifyRecStartData,
									 META_FN_CLEANUP_RS_DATA	fnCleanupStartData,
									 const char				   *idString,
									 SRV_STATE						stateToGetRecStartData);

#ifndef META_NON_DEBUG
static META_STATUS printPlayStatus	(META_CONTEXT	playConHandle,
							 int			fullStat);
#endif
/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
#endif

static META_REC_STATE_NOTIFY_FUNCS	recNotifyFuncs	= {
															openRecordNotify,
															prepareRecordNotify,
															NULL,
															NULL,
															NULL,
															closeRecordNotify,
															XFALSE /* Do not wait for callback */
														   };

static META_REC_RUNNING_NOTIFY_FUNCS	recRunningNotifyFuncs = {
																	recordRunningNotify
																};

static META_PLAY_STATE_NOTIFY_FUNCS	playNotifyFuncs	= {
																openPlayNotify,
																NULL,
																NULL,
														NULL,
														NULL,
														closePlayNotify,
																XFALSE /* Do not wait for callback */
};

static const char			   *recStartGroupName = "xmdSrvGroup";

/*
  Define the Record Time Variable name
 */
static const char				   *recTimeVariableName	= "xmdRecTimeVar";

/*
  Define the transport type variable name and encoding type variable name.
 */
static const char				   *recTransportVarName	= "xmdTransTypeVar";
static const char				   *recVideoEncVarName	= "xmdVideoEncTypeVar";

static unsigned int					RecTimeMsbHeadLen;
static XUCHAR						RecTimeMsbHead[10];
static unsigned int					RecTimeAssignLen;

static RECSTART_DESC				RecStartDescriptors[MAX_RECSTART_COMPS];
static int							numRecStartRegistered = 0;

static SRV_RECORD_CONTEXT		*ContextRecordDesc;
static SRV_PLAY_CONTEXT			*ContextPlayDesc;
static XULONG					*PMaxContexts;

#ifdef META_PDL
static XULONG						nextSessionHandle;

static META_OS_SEMAPHORE			sessionSem = NULL;
static SRV_SESSION_DESC				*SessionDesc;
#endif

/*
AssignNotifyDataBuffer is now global - not a problem in this case since only play position
task is using it although few playbacks are possible.
*/
static char                         AssignNotifyDataBuffer[RECSTART_DATA_MAX];

/*
  Define the Record Time Variable name and the RECORD_TIME_DESC fields that we
  store in each Assignment.  Also define variables to store MSB info.
 */
static const STRUCT_FIELD_DESC		RecTimeFieldDescs[] =
{
	{FIELD_RECTIME_OFFSET,		sizeof(ContextPlayDesc->recordTimeDesc.timeOffsetMsec),		offsetof(RECORD_TIME_DESC, timeOffsetMsec)},
	{FIELD_RECTIME_ANSI,		sizeof(ContextPlayDesc->recordTimeDesc.recordTimeAnsiSec),	offsetof(RECORD_TIME_DESC, recordTimeAnsiSec)},
	{FIELD_TIME_DATA,			sizeof(ContextPlayDesc->recordTimeDesc.timeData),				offsetof(RECORD_TIME_DESC, timeData)},
	{FIELD_DATA_TYPE,			sizeof(ContextPlayDesc->recordTimeDesc.dataType),				offsetof(RECORD_TIME_DESC, dataType)},
	{META_NULL_HANDLE,0,0}
};


static  META_FN_COMPARE_UTC_DATA		functionCompareUtcData;
static  META_FN_UTC_SAVED_NOTIFY		functionSavingUtcData;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaServicesInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaServicesInit");

	META_STATUS					metaStatus;
#ifdef META_PDL
	int							osStatus;
#endif

	META_PRINT_DEBUG_1( "%s", helloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
#endif

	metaStatus = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaParGetParameter returned status %d", metaStatus);

	/*	  Request memory block for ContextRecordDesc, ContextPlayDesc and SessionDesc.	 */
	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(SRV_RECORD_CONTEXT)));
	META_PRINT_DEBUG_2(	"sizeof(SRV_RECORD_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(SRV_RECORD_CONTEXT), (*PMaxContexts * sizeof(SRV_RECORD_CONTEXT)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(SRV_PLAY_CONTEXT)));
	META_PRINT_DEBUG_2(	"sizeof(SRV_PLAY_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(SRV_PLAY_CONTEXT), (*PMaxContexts * sizeof(SRV_PLAY_CONTEXT)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

#ifdef META_PDL
	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(SRV_SESSION_DESC)));
	META_PRINT_DEBUG_2(	"sizeof(SRV_SESSION_DESC) = %lu, total requested: %lu", (unsigned long)sizeof(SRV_SESSION_DESC), (*PMaxContexts * sizeof(SRV_SESSION_DESC)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	/*initialize nextSessionHandle */
	nextSessionHandle = META_BASE_SESSION;

	if ((osStatus = NDS_OS_CreateSemaphore(&sessionSem, 1)) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1( "MetaServicesInit: NDS_OS_CreateSemaphore returned status %d!",
					  osStatus);
		return(META_FAIL_RTOS);
	}

#ifndef META_BUILD_MHA
	if ((metaStatus = MetaSrvProjInit()) != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "MetaServicesInit: MetaSrvProjInit returned error!");
		return(metaStatus);
	}
#endif
#endif


	/*
	  Get the Record Time MSB length and header.  Compute the length of the
	  corresponding Assignment.
	 */
	if ((metaStatus = MetaUtlStructToMsbHead(RecTimeFieldDescs,
											 RecTimeMsbHead,
											 sizeof(RecTimeMsbHead),
											 &RecTimeMsbHeadLen,
											 &RecTimeAssignLen)) != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "MetaServicesInit: Record Time Head MSB error!");
		return(metaStatus);
	}
	RecTimeAssignLen += RecTimeMsbHeadLen + 1;


	/*
	  Register for notification of Start/Stop of Playback.
	 */
	if ((metaStatus = MetaRegAppPlayNotify(&playNotifyFuncs)) != META_SUCCESS)
	{
		return(metaStatus);
	}

#ifndef META_BUILD_HN_CLIENT
	/*
	  Register for notification of Start of Recording
	 */
	if ((metaStatus = MetaRegAppRecordNotify(&recNotifyFuncs)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Register for notification of Record Running
	 */
	if ((metaStatus = MetaRegAppRecordRunningNotify(&recRunningNotifyFuncs)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Register Record Time as Record Start Data, with the callback functions
	  for start of Record and Assignment change during Playback.
	 */
#ifndef META_BUILD_MHA
	if ((metaStatus = regRecStartData(fnRecTimeGetData, fnRecTimeNotify, NULL, recTimeVariableName, SRV_RUNNING)) != META_SUCCESS)
	{
		return(metaStatus);
	}
#endif

	/*
	  Register transport type and encoding type as Record Start Data, with the callback functions
	  for storing it in cache until the actual start of Record.
	 */
	if ((metaStatus = regRecStartData(fnRecTransGetDataToCache, NULL, NULL, recTransportVarName, SRV_PREPARE)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if ((metaStatus = regRecStartData(fnRecEncGetDataToCache, NULL, NULL, recVideoEncVarName, SRV_PREPARE)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Register transport type and encoding type as Record Start Data, with the callback functions
	  for start of Record to take from cache and write to file.
	 */
	if ((metaStatus = regRecStartData(fnRecTransSaveData, NULL, fnRecTransCleanup, recTransportVarName, SRV_RUNNING)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if ((metaStatus = regRecStartData(fnRecEncSaveData, NULL, fnRecEncCleanup, recVideoEncVarName, SRV_RUNNING)) != META_SUCCESS)
	{
		return(metaStatus);
	}
#endif

	functionCompareUtcData = NULL;
	functionSavingUtcData = NULL;

META_EXIT_POINT:
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaServicesShutdown(void)
{
#ifdef META_PDL
	if (sessionSem)
	{
		NDS_OS_DestroySemaphore(sessionSem);
	}
#endif
	return META_SUCCESS;
}
/*===========================================================================*/
META_STATUS MetaServicesSecondInit(void)
{

META_DEBUG_DEFINE_FUNC("MetaServicesSecondInit");

	META_STATUS 		metaStatus;
	unsigned int				i;

	/*	  Allocate and initialize the playContext and recordContext.	 */
	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(SRV_RECORD_CONTEXT)), META_NULL_HANDLE, (void **) &ContextRecordDesc);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(SRV_PLAY_CONTEXT)), META_NULL_HANDLE, (void **) &ContextPlayDesc);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);
#ifdef META_PDL
	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(SRV_SESSION_DESC)), META_NULL_HANDLE, (void **) &SessionDesc);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);
#endif
	for (i = 0; i < *PMaxContexts; i++)
	{
#ifdef META_PDL
		SessionDesc[i].sessionHandle	= META_SESSION_INVALID;
		SessionDesc[i].playConHandle	= META_NULL_HANDLE;
		XI64SetLong(&SessionDesc[i].packetSize, 0, 0);
		SessionDesc[i].sessionType = META_SESSION_TYPE_UNDEF;
		SessionDesc[i].fnControlNotify	= NULL;
		SessionDesc[i].cookie			= 0;
#endif
		ContextRecordDesc[i].masterConHandle = META_NULL_HANDLE;

		ContextPlayDesc[i].playConHandle	= META_NULL_HANDLE;
		ContextPlayDesc[i].recordTimeDesc.dataType = META_ANSI_TYPE_DATA_UNDEF;
		ContextPlayDesc[i].recordTimeDesc.recordTimeAnsiSec = 0;
		/* no resetting the connectionHandle since there is no invalid value for it */
	}

META_EXIT_POINT:
	return (metaStatus);
}

/*===========================================================================*/
#if	(defined META_BUILD_LEGACY) || (defined META_BUILD_MHA)
META_STATUS MetaSrvRegRecStartData	(META_FN_GET_RS_DATA		fnGetRecStartData,
									 META_FN_NOTIFY_RS_DATA		fnNotifyRecStartData,
									 const char				   *idString)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvRegRecStartData");

	META_PRINT_DEBUG_1( "MetaSrvRegRecStartData (idString=%s) ...",
				  idString);

	return (regRecStartData(fnGetRecStartData,
							fnNotifyRecStartData,
							NULL,
							idString,
							SRV_PREPARE));
}
#endif

/*===========================================================================*/
META_STATUS MetaSrvRegCompareUtcData	(META_FN_COMPARE_UTC_DATA		fnCompareUtcData)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvRegCompareUtcData");

	if (functionCompareUtcData != NULL)
	{
		META_PRINT_FATAL_0( "MetaSrvRegCompareUtcData: a function is already registered!");
		return(META_FAILURE);
	}
	functionCompareUtcData = fnCompareUtcData;

	return(META_SUCCESS);
}

#ifndef META_BUILD_MHA
/*===========================================================================*/
META_STATUS MetaSrvRegSavingUtcData	(META_FN_UTC_SAVED_NOTIFY		fnSavingUtcData)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvRegSavingUtcData");

	if (functionSavingUtcData != NULL)
	{
		META_PRINT_FATAL_0( "MetaSrvRegSavingUtcData: a function is already registered!");
		return(META_FAILURE);
	}
	functionSavingUtcData = fnSavingUtcData;

	return(META_SUCCESS);
}
#endif

#ifdef META_BUILD_FUSION
/*===========================================================================*/
META_STATUS MetaSrvOpenWriteContext	(META_FILE_DIR			directoryHandle,
									META_CONTEXT		   *pContextHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvOpenWriteContext");

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else

	META_PRINT_DEBUG_1( "MetaSrvOpenWriteContext(%s) ...",
		(char*)directoryHandle);
	META_PRINT_TO_SERIAL_AND_DISK_1(moduleDebug, "MetaSrvOpenWriteContext(%s) ...",
		directoryHandle);

	return(MetaSupAttachRecordData(directoryHandle,pContextHandle));
#endif
}
#endif

/*===========================================================================*/
#if (defined META_BUILD_LEGACY) || (defined META_BUILD_MHA)
META_STATUS MetaSrvStoreRecStartData	(META_CONTEXT			contextHandle,
										 const char			   *idString,
										 const char			   *dataBuffer,
										 unsigned int			dataLength,
										 META_PACKET_NUM		dataPacketNumber)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvStoreRecStartData");

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else

	META_STATUS					status;
	META_GROUP					groupHandle;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif
	status = META_SUCCESS;

	META_ENSURE_MASTER(contextHandle);

	if (status == META_SUCCESS)
	{

		META_PRINT_DEBUG_3( "MetaSrvStoreRecStartData(con=0x%lx): id %s packet %s",
					  contextHandle,
					  idString,
					  MetaUtlXi64ToHex(dataPacketNumber, hex64Buffer));
	}

	/*
	  First get the group handle.
	 */
	if (status == META_SUCCESS)
	{
		status = MetaDefineGroup(contextHandle,
										 strlen(recStartGroupName),
										 recStartGroupName,
										 META_NULL_HANDLE,
										 &groupHandle);

		if (status != META_SUCCESS)
		{
			META_PRINT_FATAL_2( "MetaSrvStoreRecStartData: Failed to define group %s for Context %u!",
						  recStartGroupName,
						  contextHandle);
		}
	}

	/*
	  Then store the data.
	 */
	if (status == META_SUCCESS)
	{
		status = fnAssignRecStartData(contextHandle, idString, groupHandle, dataLength, dataBuffer, dataPacketNumber);
		if (status != META_SUCCESS)
		{
			META_PRINT_FATAL_2( "MetaSrvStoreRecStartData: Failed to Assign Record Start Data for Component %s for Context %u!",
						  idString,
						  contextHandle);
		}
	}

	return(status);
#endif
}
#endif

#if defined(META_BUILD_LEGACY) || defined(META_BUILD_MHA)
/*===========================================================================*/
META_STATUS MetaSrvGetDuration	(META_FILE_DIR			directoryHandle,
								 META_TIME			   *pDuration)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvGetDuration");

#ifdef META_BUILD_HN_CLIENT
	MIL_LOG_1(META_FAIL_NO_CLIENT_SUPPORT, GET_DURATION__DIRECTORY_HANDLE_s, (char*) directoryHandle);
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else

	META_TIME				timeOffset;

	META_STATUS				metaStatus;

	META_PRINT_DEBUG_1( "MetaSrvGetDuration(%s) ...",
				  directoryHandle);

	XI64SetLong(&timeOffset, 0, 0);

	metaStatus = MetaSupConvertFileTime(directoryHandle, META_ORIGIN_END, timeOffset, pDuration, NULL);

	MIL_LOG_1(metaStatus, GET_DURATION__DIRECTORY_HANDLE_s, (char*) directoryHandle);

	return(metaStatus);
#endif
}
#endif



/*===========================================================================*/
META_STATUS MetaSrvGetPacketSizeByDir	(META_FILE_DIR			directoryHandle,
										 unsigned int		   *pLen)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvGetPacketSizeByDir");

	META_STATUS		metaStatus;
#ifdef META_BUILD_MHA
	char			grecDirName[MHA_MAX_DIR_NAME];
#endif

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else

	META_PRINT_DEBUG_1( "MetaSrvGetPacketSizeByDir (%s) ...",
				  (char*)directoryHandle);

#ifdef META_BUILD_MHA
	metaStatus = MetaCloneGetGrecDirName((char *)directoryHandle, grecDirName);
	META_GO(metaStatus == META_SUCCESS);

	metaStatus = MetaSupGetPacketSizeByDir(grecDirName, pLen);
#else
	metaStatus = MetaSupGetPacketSizeByDir(directoryHandle, pLen);
#endif

META_GO_IMMEDIATE(); /* To silence worning since META_GO_IMMEDIATE(); is called in this function inside the ifdef */
META_EXIT_POINT:

	META_PRINT_DEBUG_1( "return: MetaSrvGetPacketSizeByDir (%s)...",
						(char*)directoryHandle);

	return (metaStatus);
#endif
}


#if defined(META_BUILD_LEGACY) || defined(META_BUILD_MHA)
/*===========================================================================*/
META_STATUS MetaSrvGetVideoEncodingTypeByDir	(META_FILE_DIR			directoryHandle,
												 XSTREAM_ENCODING_TYPE *pVideoEncodingType)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvGetVideoEncodingTypeByDir");

	META_STATUS		metaStatus;
#ifdef META_BUILD_MHA
	char			grecDirName[MHA_MAX_DIR_NAME];
#endif

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else

	META_PRINT_DEBUG_1( "MetaSrvGetVideoEncodingTypeByDir (%s) ...",
				  directoryHandle);

#ifdef META_BUILD_MHA
	metaStatus = MetaCloneGetGrecDirName((char *)directoryHandle, grecDirName);
	META_GO(metaStatus == META_SUCCESS);
	metaStatus = MetaSupGetVideoEncodingTypeByDir(grecDirName, pVideoEncodingType);
#else

	metaStatus = MetaSupGetVideoEncodingTypeByDir(directoryHandle, pVideoEncodingType);
#endif

META_EXIT_POINT:

	return (metaStatus);
#endif
}
#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaStartCaConversion	(META_FILE_DIR				directoryHandle,
									 XCONNECTION				connectionHandle,
									 XBOOL						resumeAllowed,
									 META_FN_CONVERT_END		fnCaConvertEnd,
									 META_FN_CONVERT_PROG		fnCaConvertProgress,
									 META_CONTEXT			   *pContextHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaStartCaConversion");

#ifdef META_BUILD_HN_CLIENT
	MIL_LOG_2(META_FAIL_NO_CLIENT_SUPPORT, START_PECM_CONVERSION__DIRECTORY_HANDLE_s_CONTEXT_HANDLE_x,
		(char*) directoryHandle, META_NULL_HANDLE);
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else

	META_STATUS					metaStatus;

	META_PRINT_DEBUG_1( "MetaStartCaConversion(%s) ...",
				  directoryHandle);

	metaStatus = MetaSupStartConversion(directoryHandle,
								  fnCaConvertEnd,
								  fnCaConvertProgress,
								  pContextHandle);

	MIL_LOG_2(metaStatus, START_PECM_CONVERSION__DIRECTORY_HANDLE_s_CONTEXT_HANDLE_x,
		(char*) directoryHandle, pContextHandle);

	return (metaStatus);
#endif
}
#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaStopCaConversion	(META_CONTEXT				contextHandle,
									 XBOOL						resumeAllowed)
{
	META_DEBUG_DEFINE_FUNC("MetaStopCaConversion");

#ifdef META_BUILD_HN_CLIENT
	MIL_LOG_1(META_FAIL_NO_CLIENT_SUPPORT, STOP_PECM_CONVERSION__CONTEXT_HANDLE_x, contextHandle);
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else

	META_STATUS					status;

	status = META_SUCCESS;

	META_ENSURE_MASTER(contextHandle);

	if (status == META_SUCCESS)
	{

		META_PRINT_DEBUG_1( "MetaStopCaConversion(con=0x%lx) ...",
					  contextHandle);

		status = MetaSupStopConversion(contextHandle, resumeAllowed);
	}

	MIL_LOG_1(status, STOP_PECM_CONVERSION__CONTEXT_HANDLE_x, contextHandle);

	return (status);
#endif
}
#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaGetPlaybackRecordTime	(META_CONTEXT			contextHandle,
										 META_TIME			   *pTimeOffsetMsec,
										 XULONG				   *pRecordTimeAnsiSec)
{
	META_DEBUG_DEFINE_FUNC("MetaGetPlaybackRecordTime");

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else

	META_STATUS					status;
	SRV_PLAY_CONTEXT		   *pPlayContext;
	RECORD_TIME_DESC			recordTimeDesc;
	META_TIME					timeOffset64;
	XI64						msecPerSec;
	XULONG						timeOffsetUlong;
	XLONG						tmpHigh;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif

	status = META_SUCCESS;

	META_ENSURE_PLAY(contextHandle);

	if (status == META_SUCCESS)
	{
		status = getPlayContext(contextHandle, &pPlayContext);
	}

	if (status == META_SUCCESS)
	{
		/*
		  Now get the current Record Time Descriptor, returning error if none.
		 */
		NDS_OS_Enter_Critical();
		recordTimeDesc = pPlayContext->recordTimeDesc;
		NDS_OS_Exit_Critical();
		if (recordTimeDesc.recordTimeAnsiSec == 0)
		{
			return(META_FAIL_NO_RECORD_TIME);
		}

		/*
		  Get the current Playback position and return it (if caller wants it).
		 */
		if ((status = MetaSupGetPlaybackPosition(contextHandle,
													 NULL,
													 &timeOffset64)) != META_SUCCESS)
		{
			return(status);
		}
		if (pTimeOffsetMsec)
		{
			*pTimeOffsetMsec = timeOffset64;
		}

		/*
		  If the caller wants the Current Position's Record Time, take the time from
		  the Record Time Descriptor and add the Current Position's offset from it.
		 */
		if (pRecordTimeAnsiSec)
		{
			*pRecordTimeAnsiSec = recordTimeDesc.recordTimeAnsiSec;
			if (XI64GE(&timeOffset64, &recordTimeDesc.timeOffsetMsec))
			{
				XI64Sub(&timeOffset64, &timeOffset64, &recordTimeDesc.timeOffsetMsec);
				XI64SetLong(&msecPerSec, 0, 1000);
				XI64Div(&timeOffset64, &timeOffset64, &msecPerSec);
				XI64GetLong(&timeOffset64, &tmpHigh, &timeOffsetUlong);
				if (tmpHigh != 0)
				{
					META_PRINT_FATAL_1( "MetaGetPlaybackRecordTime: Unexpected non-zero high value; offset=%s",
								  MetaUtlXi64ToHex(timeOffset64, hex64Buffer));
					return(META_FAIL_INTERNAL);
				}
				*pRecordTimeAnsiSec += timeOffsetUlong;
			}
		}
	}

	return(status);
#endif
}

#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaSrvResetTimeBase	(META_FILE_DIR			directoryHandle,
									 META_TIME			   *pBaseOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvResetTimeBase");

#ifdef META_BUILD_HN_CLIENT
	MIL_LOG_1(META_FAIL_NO_CLIENT_SUPPORT, RESET_TIME_BASE__DIRECTORY_HANDLE_s, (char*) directoryHandle);
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else

	META_STATUS					status;
	META_STATUS					tempStatus;
	META_CONTEXT				masterConHandle;
	META_TIME					timeOffset;
	MASTER_CONTEXT_INFO			masterConInfo;

	META_PRINT_DEBUG_1( "MetaSrvResetTimeBase(%s) ...",
				  directoryHandle);

	/*
	  Attach to an active recording, or open for record if not already active.
	 */
	if ((status = MetaSupAttachRecordData(directoryHandle, &masterConHandle)) != META_SUCCESS)
	{
		MIL_LOG_1(status, RESET_TIME_BASE__DIRECTORY_HANDLE_s, (char*) directoryHandle);
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		MIL_LOG_1(status, RESET_TIME_BASE__DIRECTORY_HANDLE_s, (char*) directoryHandle);
		return(status);
	}

	/*
	  Get the current time of the new base, if requested.
	 */
	if (pBaseOffset)
	{
		XI64SetLong(&timeOffset, 0, 0);

		status = MetaSupConvertTime(masterConInfo.playConHandle,
										 META_ORIGIN_FILE_BEGIN,
										 timeOffset,
										 pBaseOffset,
										 NULL);
		if ( (status != META_SUCCESS)
			&& (status != META_WARN_AFTER_END)
			&& (status != META_WARN_BEFORE_BEGIN))
		{
			MIL_LOG_1(status, RESET_TIME_BASE__DIRECTORY_HANDLE_s, (char*) directoryHandle);
			return(status);
		}
		else
		{
			status = META_SUCCESS;
		}
	}

#ifdef META_BUILD_LEGACY
	/*
	  Reset the Time Base, saving the return status.
	 */
	status = MetaIndexResetTimeBase(masterConHandle);
#endif

	/*
	  Detach from the Context, closing it if we opened it above.
	 */
	if ((tempStatus = MetaRecordDetach(masterConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	MIL_LOG_1(status, RESET_TIME_BASE__DIRECTORY_HANDLE_s, (char*) directoryHandle);

	return(status);
#endif
}

#endif

#if defined (META_BUILD_LEGACY) || defined (META_BUILD_MHA)
/*===========================================================================*/
META_STATUS MetaSrvConvertFileOffset	(META_FILE_DIR			directoryHandle,
										 META_TIME				timeOffset,
										 int					fromStart,
										 META_PACKET_NUM	   *pPacketOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvConvertFileOffset");

#if (!defined META_NON_DEBUG)||(defined XDEBUG_MILESTONES)
	META_HEX64					hex64Buffer;
#endif
#ifdef META_BUILD_HN_CLIENT
	MIL_LOG_3(META_FAIL_NO_CLIENT_SUPPORT, TIME_TO_PACKET_BY_DIRECTORY__DIRECTORY_HANDLE_s_TIME_OFFSET_s_FROM_d,
			(char*) directoryHandle, MetaUtlXi64ToHex(timeOffset, hex64Buffer), fromStart);
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					status;

#ifdef TIME_CUT_DIVIDE
	META_STATUS					tempStatus;
	XULONG						elapsedTimer;
#endif

	META_PRINT_DEBUG_3( "MetaSrvConvertFileOffset(%s): %s from %s ...",
				  directoryHandle,
				  MetaUtlXi64ToHex(timeOffset, hex64Buffer),
				  ((fromStart) ? "start" : "end"));

	if (fromStart)
	{
#ifdef META_REVB_TEST_APP
		fromStart = META_ORIGIN_FILE_BEGIN;
#else
		fromStart = META_ORIGIN_RECORD_BEGIN;
#endif
	}
	else
	{
		fromStart = META_ORIGIN_END;
	}

#ifdef TIME_CUT_DIVIDE
	if ((tempStatus = MetaUtlPrintfSetLevel(META_MESSAGE_FATAL)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2( "MetaUtlPrintfSetLevel(%u) returned status %u.",
					  META_MESSAGE_FATAL,
					  tempStatus);
	}
	MetaUtlMsecSinceLast(&elapsedTimer);
#endif

	status = MetaSupConvertFileTime(directoryHandle, fromStart, timeOffset, NULL, pPacketOffset);

#ifdef TIME_CUT_DIVIDE
	if ((tempStatus = MetaUtlPrintfSetLevel(META_MESSAGE_DEBUG)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2( "MetaUtlPrintfSetLevel(%u) returned status %u.",
					  META_MESSAGE_DEBUG,
					  tempStatus);
	}
	META_PRINT_DEBUG_1( "MetaSrvConvertFileOffset: time = %u msec.",
				  MetaUtlMsecSinceLast(&elapsedTimer));
#endif

	MIL_LOG_3(status, TIME_TO_PACKET_BY_DIRECTORY__DIRECTORY_HANDLE_s_TIME_OFFSET_s_FROM_d,
			(char*) directoryHandle, MetaUtlXi64ToHex(timeOffset, hex64Buffer), fromStart);

	return(status);
#endif
}

#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaSrvTimeToPacket	(META_CONTEXT			contextHandle,
								 META_TIME				timeOffset,
								 int					fromStart,
								 META_PACKET_NUM	   *pPacketOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvTimeToPacket");

#if (!defined META_NON_DEBUG)||(defined XDEBUG_MILESTONES)
	META_HEX64					hex64Buffer;
#endif
#ifdef META_BUILD_HN_CLIENT
	MIL_LOG_3(META_FAIL_NO_CLIENT_SUPPORT, TIME_TO_PACKET_BY_CONTEXT__CONTEXT_HANDLE_x_TIME_OFFSET_s_FROM_d,
		contextHandle, MetaUtlXi64ToHex(timeOffset, hex64Buffer), fromStart);
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					status;

	MASTER_CONTEXT_INFO			masterConInfo;

	status = META_SUCCESS;

	META_ENSURE_MASTER(contextHandle);

	if (status == META_SUCCESS)
	{
		META_PRINT_DEBUG_3( "MetaSrvTimeToPacket(con=0x%lx): %s from %s ...",
					  contextHandle,
					  MetaUtlXi64ToHex(timeOffset, hex64Buffer),
					  ((fromStart) ? "start" : "end"));

		/*
		  Get the Master Context Info, returning failure on error.
		 */
		if ((status = MetaUtlGetMasterContextInfo(contextHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
		{
			MIL_LOG_3(status, TIME_TO_PACKET_BY_CONTEXT__CONTEXT_HANDLE_x_TIME_OFFSET_s_FROM_d,
				contextHandle, MetaUtlXi64ToHex(timeOffset, hex64Buffer), fromStart);
			return(status);
		}

		if (fromStart)
		{
#ifdef META_REVB_TEST_APP
			fromStart = META_ORIGIN_FILE_BEGIN;
#else
			fromStart = META_ORIGIN_RECORD_BEGIN;
#endif
		}
		else
		{
			fromStart = META_ORIGIN_END;
		}


		status = MetaSupConvertTime(masterConInfo.playConHandle, fromStart, timeOffset, NULL, pPacketOffset);

		if ( (status != META_SUCCESS)
				&& (status != META_WARN_AFTER_END)
				&& (status != META_WARN_BEFORE_BEGIN))
		{
			MIL_LOG_3(status, TIME_TO_PACKET_BY_CONTEXT__CONTEXT_HANDLE_x_TIME_OFFSET_s_FROM_d,
				contextHandle, MetaUtlXi64ToHex(timeOffset, hex64Buffer), fromStart);
			return(status);
		}
		else
		{
			MIL_LOG_3(0, TIME_TO_PACKET_BY_CONTEXT__CONTEXT_HANDLE_x_TIME_OFFSET_s_FROM_d,
				contextHandle, MetaUtlXi64ToHex(timeOffset, hex64Buffer), fromStart);
			return(META_SUCCESS);
		}
	}

	return(status);

#endif
}

#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaSrvConvertPacket	(META_FILE_DIR		 directoryHandle,
									 META_PACKET_NUM     packetNumber,
									 META_TIME          *pTime,
									 META_PACKET_NUM    *pNewPacketNumber)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvConvertPacket");

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
#ifndef META_NON_DEBUG
	META_HEX64		hex64Buffer;
#endif

	META_PRINT_DEBUG_2(
				 "MetaSrvConvertPacket(dir=%s, pkt=%s)",
				 (char*)directoryHandle,
				 MetaUtlXi64ToHex(packetNumber, hex64Buffer));

	return(MetaSupConvertPacketByDir(directoryHandle, packetNumber, pTime, pNewPacketNumber));
#endif
}
#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaSrvCutRecordingFile	(META_FILE_DIR			directoryHandle,
									 META_PACKET_NUM		packetOffset,
									 META_TIME			   *pTimeOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvCutRecordingFile");

#if (!defined META_NON_DEBUG)||(defined XDEBUG_MILESTONES)
	META_HEX64					hex64Buffer;
#endif

#ifdef META_BUILD_HN_CLIENT
	MIL_LOG_2(META_FAIL_NO_CLIENT_SUPPORT, CUT_REVIEW_BUFFER__DIRECTORY_HANDLE_s_PACKET_OFFSET_s,
		(char*) directoryHandle, MetaUtlXi64ToHex(packetOffset, hex64Buffer));
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					status;
	META_STATUS					tempStatus;
	META_CONTEXT				masterConHandle;

#ifdef TIME_CUT_DIVIDE
	XULONG						elapsedTimer;
#endif

	MetaUtlPrintToSerialAndDisk(moduleDebug, "MetaSrvCutRecordingFile(%s): packetOffset=%s ...",
				  directoryHandle,
				  MetaUtlXi64ToHex(packetOffset, hex64Buffer));

#ifdef TIME_CUT_DIVIDE
	if ((tempStatus = MetaUtlPrintfSetLevel(META_MESSAGE_FATAL)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2( "MetaUtlPrintfSetLevel(%u) returned status %u.",
					  META_MESSAGE_FATAL,
					  tempStatus);
	}
	MetaUtlMsecSinceLast(&elapsedTimer);
#endif

	/*
	  Attach to an active recording, or open for record if not already active.
	 */
	if ((status = MetaSupAttachRecordData(directoryHandle, &masterConHandle)) != META_SUCCESS)
	{
		MIL_LOG_2(status, CUT_REVIEW_BUFFER__DIRECTORY_HANDLE_s_PACKET_OFFSET_s,
			(char*) directoryHandle, MetaUtlXi64ToHex(packetOffset, hex64Buffer));
		return(status);
	}

	/*
	  Cut the recording, saving the return status.
	 */
	status = MetaRecordCutByPacket(masterConHandle, packetOffset, pTimeOffset);

	/* Flush to disk */
	if ((tempStatus = MetaSupFlushRecord(masterConHandle)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSupFlushRecord returned status %u.",
					  tempStatus);
		status = tempStatus;
	}

	/*
	  Detach from the Context, closing it if we opened it above.
	 */
	if ((tempStatus = MetaRecordDetach(masterConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

#ifdef TIME_CUT_DIVIDE
	if ((tempStatus = MetaUtlPrintfSetLevel(META_MESSAGE_DEBUG)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2( "MetaUtlPrintfSetLevel(%u) returned status %u.",
					  META_MESSAGE_DEBUG,
					  tempStatus);
	}
	MetaUtlPrintToSerialAndDisk(META_MESSAGE_DEBUG, "MetaSrvCutRecordingFile: time = %u msec.",
				  MetaUtlMsecSinceLast(&elapsedTimer));
#endif

	MIL_LOG_2(status, CUT_REVIEW_BUFFER__DIRECTORY_HANDLE_s_PACKET_OFFSET_s,
			(char*) directoryHandle, MetaUtlXi64ToHex(packetOffset, hex64Buffer));

	return(status);
#endif
}

#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaSrvCutStart	(META_CONTEXT			contextHandle,
							 META_PACKET_NUM		packetOffset,
							 META_TIME			   *pTimeOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvCutStart");

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif
	META_STATUS					status;

	status = META_SUCCESS;

	META_ENSURE_MASTER(contextHandle);

	if (status == META_SUCCESS)
	{
		MetaUtlPrintToSerialAndDisk(moduleDebug, "MetaSrvCutStart(con=%u): packetOffset=%s ...",
				  contextHandle,
				  MetaUtlXi64ToHex(packetOffset, hex64Buffer));

		status = MetaRecordCutByPacket(contextHandle, packetOffset, pTimeOffset);
	}

	return(status);
#endif
}

#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaSrvDivideFile	(META_FILE_DIR			sourceDirectory,
								 META_FILE_DIR			destDirectory,
								 META_PACKET_NUM		packetOffset,
								 META_TIME			   *pTimeOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvDivideFile");

#if (!defined META_NON_DEBUG)||(defined XDEBUG_MILESTONES)
	META_HEX64					hex64Buffer;
#endif
#ifdef META_BUILD_HN_CLIENT
	MIL_LOG_3(META_FAIL_NO_CLIENT_SUPPORT, DIVIDE_REVIEW_BUFFER__SOURCE_DIRECTORY_s_DEST_DIRECTORY_s_PACKET_OFFSET_s,
		(char*) sourceDirectory, (char*) destDirectory, MetaUtlXi64ToHex(packetOffset, hex64Buffer));
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					status;
	META_STATUS					tempStatus;
	META_CONTEXT				srcMstrConHandle;
	META_CONTEXT				dstMstrConHandle;

#ifdef TIME_CUT_DIVIDE
	XULONG						elapsedTimer;
#endif

	MetaUtlPrintToSerialAndDisk(moduleDebug, "MetaSrvDivideFile(%s -> %s): packetOffset=%s ...",
				  sourceDirectory,
				  destDirectory,
				  MetaUtlXi64ToHex(packetOffset, hex64Buffer));

#ifdef TIME_CUT_DIVIDE
	if ((tempStatus = MetaUtlPrintfSetLevel(META_MESSAGE_FATAL)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2( "MetaUtlPrintfSetLevel(%u) returned status %u.",
					  META_MESSAGE_FATAL,
					  tempStatus);
	}
	MetaUtlMsecSinceLast(&elapsedTimer);
#endif

	/*
	  Attach to an active recording, or open for record if not already active.
	 */
	if ((status = MetaSupAttachRecordData(sourceDirectory, &srcMstrConHandle)) != META_SUCCESS)
	{
		MIL_LOG_3(status, DIVIDE_REVIEW_BUFFER__SOURCE_DIRECTORY_s_DEST_DIRECTORY_s_PACKET_OFFSET_s,
			(char*) sourceDirectory, (char*) destDirectory, MetaUtlXi64ToHex(packetOffset, hex64Buffer));
		return(status);
	}

#ifndef META_NON_DEBUG
	/*
	  For debug purposes, print all of the source Context information.
	 */
	MetaRecordStat(srcMstrConHandle, 1);
#endif

	/*
	  Divide the recording, saving the return status.
	 */
	status = MetaRecordDivideByPacket(srcMstrConHandle,
									  destDirectory,
									  packetOffset,
									  &dstMstrConHandle,
									  pTimeOffset);

	/* Flush to disk */
	if (status == META_SUCCESS)
	{
		if ((tempStatus = MetaSupFlushRecord(srcMstrConHandle)) != META_SUCCESS)
		{
			META_PRINT_ERROR_1( "MetaSupFlushRecord returned status %u.",
							tempStatus);
			status = tempStatus;
		}
	}

#ifndef META_NON_DEBUG
	/*
	  For debug purposes, print all of both Contexts information.
	 */
	if(status == META_SUCCESS)
	{
		MetaRecordStat(srcMstrConHandle, 1);
		MetaRecordStat(dstMstrConHandle, 1);
	}
#endif

	/*
	  Detach from the Contexts, saving the status on error.
	 */
	if ((tempStatus = MetaRecordDetach(srcMstrConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}
	if ((tempStatus = MetaRecordDetach(dstMstrConHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

#ifdef TIME_CUT_DIVIDE
	if ((tempStatus = MetaUtlPrintfSetLevel(META_MESSAGE_DEBUG)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2( "MetaUtlPrintfSetLevel(%u) returned status %u.",
					  META_MESSAGE_DEBUG,
					  tempStatus);
	}
	MetaUtlPrintToSerialAndDisk(META_MESSAGE_DEBUG, "MetaSrvDivideFile: time = %u msec.",
				  MetaUtlMsecSinceLast(&elapsedTimer));
#endif

	MIL_LOG_3(status, DIVIDE_REVIEW_BUFFER__SOURCE_DIRECTORY_s_DEST_DIRECTORY_s_PACKET_OFFSET_s,
			(char*) sourceDirectory, (char*) destDirectory, MetaUtlXi64ToHex(packetOffset, hex64Buffer));

	return(status);
#endif
}

#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaSrvDivide	(META_CONTEXT			sourceContext,
							 META_FILE_DIR			destDirectory,
							 META_PACKET_NUM		packetOffset,
							 META_TIME			   *pTimeOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvDivide");

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					status;
	META_STATUS					tempStatus;
	META_CONTEXT				dstMstrConHandle;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif
	status = META_SUCCESS;

	META_ENSURE_MASTER(sourceContext);

	if (status == META_SUCCESS)
	{
		MetaUtlPrintToSerialAndDisk(moduleDebug, "MetaSrvDivide(con=%u -> %s): packetOffset=%s ...",
					  sourceContext,
					  destDirectory,
					  MetaUtlXi64ToHex(packetOffset, hex64Buffer));

#ifndef META_NON_DEBUG
		/*
		  For debug purposes, print all of the source Context information.
		 */
		MetaRecordStat(sourceContext, 1);
#endif

		/*
		  Divide the recording, saving the return status.
		 */
		status = MetaRecordDivideByPacket(sourceContext, destDirectory, packetOffset, &dstMstrConHandle, pTimeOffset);

	if (status == META_SUCCESS)
	{
		if ((tempStatus = MetaSupFlushRecord(sourceContext)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupFlushRecord returned status %u.",
							tempStatus);
			status = tempStatus;
		}
	}


#ifndef META_NON_DEBUG
		/*
		  For debug purposes, print all of both Contexts information.
		 */
		if(status == META_SUCCESS)
		{
			MetaRecordStat(sourceContext, 1);
			MetaRecordStat(dstMstrConHandle, 1);
		}
#endif

		/*
		  Detach from the Destination Context, saving the status on error.
		 */
		if ((tempStatus = MetaRecordDetach(dstMstrConHandle)) != META_SUCCESS)
		{
			status = tempStatus;
		}
	}

	return(status);
#endif
}

#endif

/*===========================================================================*/
META_STATUS MetaSrvCloseWriteContext	(META_CONTEXT			contextHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvCloseWriteContext");

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_STATUS					status;
	META_STATUS					tempStatus;
	MASTER_CONTEXT_INFO			masterConInfo;

	status		= META_SUCCESS;
	tempStatus	= META_SUCCESS;

	META_ENSURE_MASTER(contextHandle);

	if (status == META_SUCCESS)
	{
		META_PRINT_TO_SERIAL_AND_DISK_1(moduleDebug, "MetaSrvCloseWriteContext(con=0x%lx) ...",
					  contextHandle);
		META_PRINT_DEBUG_1( "MetaSrvCloseWriteContext(con=0x%lx) ...",
					contextHandle);
		status = MetaUtlGetMasterContextInfo(contextHandle, XFALSE, &masterConInfo);
	}

	if (status == META_SUCCESS)
	{
		if ((tempStatus = MetaSupFlushRecord(masterConInfo.masterConHandle)) != META_SUCCESS)
		{
			META_PRINT_ERROR_1( "MetaSupFlushRecord returned status %u.",
						  tempStatus);
		}

		status = MetaRecordDetach(contextHandle, META_ACTION_TYPE_RECORD);
	}

	return(status);
#endif
}

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaSrvTerm	(META_FN_TERM_NOTIFY	fnTermNotify,
						 void				   *pNotifyData)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvTerm");

	META_PRINT_DEBUG_0( "MetaSrvTerm");

	return(MetaSupRegTermNotify(fnTermNotify, pNotifyData));
}

#endif

/*===========================================================================*/
META_STATUS MetaSrvGetTransportType	(META_CONTEXT					playConHandle,
									 META_TRANSPORT_STREAM_TYPE    *pTransportStreamType)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvGetTransportType");

	META_STATUS						metaStatus;
	char							dataBuffer[10];
	PLAY_CONTEXT_INFO	   		    playConInfo;
	META_VALUE_LENGTH				assignBuffLength;
	META_TRANSPORT_STREAM_TYPE      transportStreamType;
	SRV_RECORD_CONTEXT		  	   *pRecordContext;

	*pTransportStreamType = META_TRANSPORT_STREAM_UNDEF;

	/*
	  Extract master conext from playConHandle.
	 */
	if ((metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1  (
						"meta_srv MetaSrvGetTransportType could not get"
						" record context for playConHandle 0x%lx",
						playConHandle);

		return(metaStatus);
	}

	if ((metaStatus = getRecordContext(playConInfo.masterConHandle, &pRecordContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if(		(playConInfo.masterConHandle == pRecordContext->masterConHandle)
		&&	(pRecordContext->tsType != META_TRANSPORT_STREAM_UNDEF)
	  )
	{
		/*
		  In case we didn't get into running state, return it from master desriptor
		  As we don't save this variable till get into running state(streaming started)
		*/
		META_PRINT_DEBUG_2  (
					   "meta_srv MetaSrvGetTransportType returned from cache"
					   " playConHandle 0x%lx, tsTspe 0x%x",
						playConHandle,
						pRecordContext->tsType);

		*pTransportStreamType = pRecordContext->tsType;

		return (META_SUCCESS);
	}

	if ((metaStatus = getFirstAssignValue(playConHandle,
										  recTransportVarName,
										  dataBuffer,
										  10,
										  (unsigned int*)&assignBuffLength)) != META_SUCCESS)
	{
		if (metaStatus == META_FAIL_INVALID_VARIABLE)
		{
			/*
			  In old recordings, this variable doesn't exist.
			  For BACKWARD COMPATIBILITY we currently assume META_TRANSPORT_STREAM_MPEG2.

			  THIS IS NOT A FULL SUPPORT FOR BACKWARD COMPATIBILITY!!!!!!!!!!!!!!!!!!!!!!!
			 */
			META_PRINT_DEBUG_1( "MetaSrvGetTransportType: (con=0x%lx) old recording, no transport variable",
						  playConHandle);
			*pTransportStreamType = META_TRANSPORT_STREAM_MPEG2;
			return(META_SUCCESS);
		}
		else
		{
			META_PRINT_ERROR_1( "MetaSrvGetTransportType: (con=0x%lx) Could not get first assignment's value",
						  playConHandle);
			return(metaStatus);
		}
	}


	/*
	  Convert the transport type to MSB format.
	 */
	if ((metaStatus = MetaUtlMsbToInt((const XUCHAR*)dataBuffer,
									  (unsigned int)assignBuffLength,
									  &transportStreamType,
									  sizeof(META_TRANSPORT_STREAM_TYPE))) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSrvGetTransportType: (con=0x%lx) Could not convert to int",
					  playConHandle);
		return(metaStatus);
	}

	*pTransportStreamType = transportStreamType;

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaSrvGetVideoEncodingType	(META_CONTEXT				 playConHandle,
										 META_ENCODING_STREAM_TYPE	*pVideoEncodingType)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvGetVideoEncodingType");

	META_STATUS						metaStatus;
	char							dataBuffer[10];
	META_VALUE_LENGTH				assignBuffLength;
	META_ENCODING_STREAM_TYPE		videoEncodingType;

	*pVideoEncodingType = META_ENCODING_STREAM_UNDEF;

	if ((metaStatus = getFirstAssignValue(playConHandle,
										  recVideoEncVarName,
										  dataBuffer,
										  10,
										  (unsigned int*)&assignBuffLength)) != META_SUCCESS)
	{

		if (metaStatus == META_FAIL_INVALID_VARIABLE)
		{
			/*
			  In old recordings, this variable doesn't exist.
			  For BACKWARD COMPATIBILITY we currently assume META_ENCODING_STREAM_MPEG2.

			  THIS IS NOT A FULL SUPPORT FOR BACKWARD COMPATIBILITY!!!!!!!!!!!!!!!!!!!!!!!
			 */
			META_PRINT_DEBUG_1( "MetaSrvGetVideoEncodingType: (con=0x%lx) old recording, no encoding variable",
						  playConHandle);
			*pVideoEncodingType = META_ENCODING_STREAM_MPEG2;
			return(META_SUCCESS);
		}
		else
		{
			META_PRINT_ERROR_1( "MetaSrvGetVideoEncodingType: (con=0x%lx) Could not get first assignment's value",
						  playConHandle);
			return(metaStatus);
		}
	}


	/*
	  Convert the transport type to MSB format.
	 */
	if ((metaStatus = MetaUtlMsbToInt((const XUCHAR*)dataBuffer,
									  (unsigned int)assignBuffLength,
									  &videoEncodingType,
									  sizeof(META_ENCODING_STREAM_TYPE))) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSrvGetVideoEncodingType: (con=0x%lx) Could not convert to int",
					  playConHandle);
		return(metaStatus);
	}

	*pVideoEncodingType = videoEncodingType;

	return(metaStatus);

}

#ifdef META_XDAT
/*===========================================================================*/
META_STATUS MetaGetSrvGroupName	(const char		**ppRecStartGroupName)
{
	*ppRecStartGroupName = recStartGroupName;
	return META_SUCCESS;
}


#endif
/*===========================================================================*/
#ifdef META_BUILD_LEGACY
META_STATUS MetaSrvGetPmtByTime	(META_CONTEXT		contextHandle,
								 META_PACKET_NUM    packetOffset,
								 char				*PmtVarName)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvGetPmtByTime");

	META_STATUS					metaStatus;
	META_VARIABLE				PmtDataVariable;
	META_ASSIGNMENT				assignHandle;
	META_GROUP					groupHandle;


	META_PRINT_DEBUG_1( "MetaSrvGetPmtByTime(con=%u)", contextHandle);

	if ((metaStatus = MetaGetGroupHandle(contextHandle, strlen(recStartGroupName), recStartGroupName, META_NULL_HANDLE, &groupHandle)) != META_SUCCESS)
	{
		META_PRINT_ERROR_2( "MetaSrvGetPmtByTime: Group %s not defined for Context %u!",
						  recStartGroupName,
						  contextHandle);
		return (metaStatus);
	}

	if ((metaStatus = MetaGetVariableHandle(contextHandle, strlen(PmtVarName), PmtVarName, groupHandle, &PmtDataVariable)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSrvGetPmtByTime: Can't get Variable handle for Context %u!",contextHandle);
		return (metaStatus);
	}

	if ((metaStatus = MetaVariableGetAssignByPacket(contextHandle, PmtDataVariable, packetOffset,&assignHandle)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSrvGetPmtByTime: get the Variable's First Assignment for Context %u!",contextHandle);
		return (metaStatus);
	}

	fnAssignNotifyCallback(contextHandle,PmtDataVariable,assignHandle);


	return (META_SUCCESS);
}
#endif

/*===========================================================================*/
META_STATUS MetaGetSafeLastTimeAndPacket (META_FILE_DIR		directoryHandle,
										  META_TIME		   *pLastTime,
										  META_PACKET_NUM  *pLastPacket)
{
	META_DEBUG_DEFINE_FUNC("MetaGetSafeLastTimeAndPacket");

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_PRINT_DEBUG_1(
				 "MetaGetSafeLastTimeAndPacket(directory=%s)",
				 (char*)directoryHandle);

	return(MetaSupGetSafeLastTimeAndPacket(directoryHandle,pLastTime,pLastPacket));
#endif

}

/*===========================================================================*/
META_STATUS MetaTruncateByPacket	(META_FILE_DIR			directoryHandle,
									 META_PACKET_NUM		truncateOffset,
									 META_TIME			   *pTime)
{
	META_DEBUG_DEFINE_FUNC("MetaTruncateByPacket");

#ifdef META_BUILD_HN_CLIENT
	return(META_FAIL_NO_CLIENT_SUPPORT);
#else
	META_PRINT_DEBUG_1(
				 "MetaTruncateByPacket(directory=%s)",
				 (char*)directoryHandle);

	return(MetaSupTruncateByPacketByDir(directoryHandle, truncateOffset, pTime));
#endif
}


#if (defined META_PDL) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
META_STATUS MetaSrvOpenSessionByDir(META_FILE_DIR    directoryHandle,
                                    META_SESSION	 *pSessionHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvOpenSessionByDir");

	META_STATUS			metaStatus;
	META_STATUS			semStatus;
	META_URL			dest_url;
	META_CONTEXT	    playConHandle;
	unsigned int		pLen;
	SRV_SESSION_DESC   *pSessionDesc;
	XBOOL				bSemAcquired;

	META_PRINT_DEBUG_1( "MetaSrvOpenSessionByDir(dir=%s)",
				  directoryHandle);

	*pSessionHandle = META_SESSION_INVALID;
	pSessionDesc	= NULL;
	bSemAcquired	= XFALSE;

	metaStatus = acquireSessionSem();

	if (metaStatus == META_SUCCESS)
	{
		bSemAcquired	= XTRUE;
		metaStatus = allocSessionHandle(&pSessionDesc);
	}

	if (metaStatus == META_SUCCESS)
	{
		strcpy(dest_url, "localhost");

		metaStatus = MetaSupOpenPlayback(NULL,
										 directoryHandle,
										 dest_url,
										 NULL, /* error notify func */
										 NULL, /* range notify func */
										 META_ACTION_TYPE_GENERAL,
										 NULL, /* state notify func */
										 NULL, /* stop notify func */
										 &playConHandle);

		/*Get the transport packet size*/
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaSupGetTransportPacketSize(playConHandle, &pLen);
		}

		/*
		  Initializing the session Descriptor
		 */
		if (metaStatus == META_SUCCESS)
		{
			pSessionDesc->playConHandle		= playConHandle;
			XI64SetLong(&pSessionDesc->packetSize, 0, (XULONG)pLen);
			pSessionDesc->sessionType		= META_SESSION_TYPE_MINIMAL_PLAY;

			/*	all the rest of the parameter in SRV_SESSION_DESC are
				not in used when opening a session by dir
			*/
			pSessionDesc->fnControlNotify	= NULL;
			pSessionDesc->cookie			= 0;

			*pSessionHandle = pSessionDesc->sessionHandle;
		}

		if	(metaStatus != META_SUCCESS)
		{
			pSessionDesc->sessionHandle = META_SESSION_INVALID;
		}
	}

	if (bSemAcquired == XTRUE)
	{
		semStatus = releaseSessionSem();
		if (semStatus != META_SUCCESS)
		{
			metaStatus = semStatus;
		}
	}
	return(metaStatus);
}
#endif

#if (defined META_PDL) && (!defined META_BUILD_MHA)
/*===========================================================================*/
META_STATUS MetaSrvOpenSession(META_SESSION	     *pSessionHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvOpenSession");

	META_STATUS			metaStatus;
	META_STATUS			semStatus;
	SRV_SESSION_DESC   *pSessionDesc;
	XBOOL				bSemAcquired;


	META_PRINT_DEBUG_0( "MetaSrvOpenSession");

	*pSessionHandle = META_SESSION_INVALID;
	pSessionDesc	= NULL;
	bSemAcquired	= XFALSE;

	metaStatus = acquireSessionSem();

	if (metaStatus == META_SUCCESS)
	{
		bSemAcquired = XTRUE;
		metaStatus = allocSessionHandle(&pSessionDesc);
		}

	if (metaStatus == META_SUCCESS)
	{
		pSessionDesc->sessionType		= META_SESSION_TYPE_CONVERSION;
		/*	The following will be initialize when the cient
			will call to register a callback function
		*/
		pSessionDesc->fnControlNotify	= NULL;
		pSessionDesc->cookie			= 0;

		/*	all the rest of the parameter in SRV_SESSION_DESC are
			not in used when opening a session NOT by dir
		*/
		pSessionDesc->playConHandle		= META_NULL_HANDLE;
		XI64SetLong(&pSessionDesc->packetSize, 0, 0);

		*pSessionHandle = pSessionDesc->sessionHandle;

		metaStatus = MetaSrvProjOpenSession(pSessionDesc->sessionHandle);

		if	(	(metaStatus != META_SUCCESS)
			&&	(pSessionDesc->sessionHandle != META_SESSION_INVALID)
			)
		{
			pSessionDesc->sessionHandle = META_SESSION_INVALID;
		}
	}

	if (bSemAcquired == XTRUE)
	{
		semStatus = releaseSessionSem();
		if (semStatus != META_SUCCESS)
		{
			metaStatus = semStatus;
		}
	}

	return(metaStatus);
}
#endif

#if (defined META_PDL) && (!defined META_BUILD_MHA)
/*===========================================================================*/
META_STATUS MetaSrvCloseSession(META_SESSION    sessionHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvCloseSession");

	META_STATUS				metaStatus;
	META_STATUS				semStatus;
	SRV_SESSION_DESC	   *pSessionDesc;
	XBOOL					bSemAcquired;


	META_PRINT_DEBUG_1( "MetaSrvCloseSession(session handle=%lu)",
				  sessionHandle);

	pSessionDesc	= NULL;
	bSemAcquired	= XFALSE;

	metaStatus = acquireSessionSem();

	if (metaStatus == META_SUCCESS)
	{
		bSemAcquired = XTRUE;
		metaStatus = getSessionDescBySession(sessionHandle, &pSessionDesc);
	}

	if	(	(metaStatus == META_SUCCESS)
		&&	(pSessionDesc->sessionType & META_SESSION_TYPE_CONVERSION)
		)
	{
		metaStatus = MetaSrvProjCloseSession(sessionHandle);
	}

	/*	Call MetaSupStopPlayback in case the session was opened
		only by calling MetaSrvOpenSessionByDir
	*/
	if (	(metaStatus == META_SUCCESS)
		&&	((pSessionDesc->sessionType) & (META_SESSION_TYPE_MINIMAL_PLAY))
		)
	{
		metaStatus = MetaSupStopPlayback(pSessionDesc->playConHandle);
	}

	/* Should it be inside an if - or do it anyway - evne if metasupstopplayback failed?*/
	if (metaStatus == META_SUCCESS)
	{
		pSessionDesc->sessionHandle						= META_SESSION_INVALID;
		pSessionDesc->playConHandle						= META_NULL_HANDLE;
		XI64SetLong(&pSessionDesc->packetSize, 0, 0);
		pSessionDesc->sessionType						= META_SESSION_TYPE_UNDEF;
		pSessionDesc->fnControlNotify					= NULL;
		pSessionDesc->cookie							= 0;
	}

	if (bSemAcquired == XTRUE)
	{
		semStatus = releaseSessionSem();
		if (semStatus != META_SUCCESS)
		{
			metaStatus = semStatus;
		}
	}

	return(metaStatus);
}
#endif

#if (defined META_PDL) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
META_STATUS MetaSrvConvertTimeToBytes(META_SESSION    sessionHandle,
									  META_TIME       timeOffset,
									  META_TIME		  *pTime,
									  XI64            *pByte)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvConvertTimeToBytes");

	META_STATUS			metaStatus;
	SRV_SESSION_DESC   *pSessionDesc;
	META_PACKET_NUM	    packetNumber;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif


	META_PRINT_DEBUG_2(
				   "MetaSrvConvertTimeToBytes(session handle=%u), time = %s",
					sessionHandle,
					MetaUtlXi64ToHex(timeOffset, hex64Buffer));

	metaStatus = getSessionDescBySession(sessionHandle, &pSessionDesc);

	if (metaStatus == META_SUCCESS)
	{
		if (!(pSessionDesc->sessionType & META_SESSION_TYPE_MINIMAL_PLAY))
		{
			/*	this session didn't open a minimal playback as required	*/
			metaStatus = META_FAIL_WRONG_SESSION;

			META_PRINT_ERROR_2(
						 "MetaSrvConvertTimeToBytes (session handle=%u): "
						 "wrong session type. sessionType=%i",
						 sessionHandle,
						 pSessionDesc->sessionType);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSupConvertTime	(
									pSessionDesc->playConHandle,
									META_ORIGIN_RECORD_BEGIN,
									timeOffset,
									pTime,
									&packetNumber);
	}

	if (   (metaStatus == META_SUCCESS)
		|| (metaStatus == META_WARN_AFTER_END)
		|| (metaStatus == META_WARN_BEFORE_BEGIN) )
	{
		/*convert the result to Bytes*/
		XI64Mul(pByte, &pSessionDesc->packetSize, &packetNumber);
	}

	return(metaStatus);
}
#endif

#if (defined META_PDL) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
META_STATUS MetaSrvConvertBytesToTime(META_SESSION    sessionHandle,
									  XI64            byteOffset,
									  META_TIME		  *pTime,
									  XI64            *pByte)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvConvertBytesToTime");

	META_STATUS			metaStatus;
	SRV_SESSION_DESC   *pSessionDesc;
	META_PACKET_NUM	    packetNumber;
	META_PACKET_NUM	    returnPacketNum;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif


	META_PRINT_DEBUG_2(
			   "MetaSrvConvertBytesToTime(session handle=%u), byte offset = %s",
				sessionHandle,
				MetaUtlXi64ToHex(byteOffset, hex64Buffer));

	metaStatus = getSessionDescBySession(sessionHandle, &pSessionDesc);

	if (metaStatus == META_SUCCESS)
	{
		if (!(pSessionDesc->sessionType & META_SESSION_TYPE_MINIMAL_PLAY))
		{
			/*	this session didn't open a minimal playback as required	*/
			metaStatus = META_FAIL_WRONG_SESSION;

			META_PRINT_ERROR_2(
						 "MetaSrvConvertBytesToTime (session handle=%u): "
						 "wrong session type. sessionType=%i",
						 sessionHandle,
						 pSessionDesc->sessionType);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		/*convert the given offset (in bytes) to packet*/
		XI64Div(&packetNumber, &byteOffset, &pSessionDesc->packetSize);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSupConvertPacket	(
									pSessionDesc->playConHandle,
									packetNumber,
									pTime,
									&returnPacketNum);
	}

	if (   (metaStatus == META_SUCCESS)
		|| (metaStatus == META_WARN_AFTER_END)
		|| (metaStatus == META_WARN_BEFORE_BEGIN) )
	{
		/*convert the result to Bytes*/
		XI64Mul(pByte, &pSessionDesc->packetSize, &returnPacketNum);
	}

	return(metaStatus);
}
#endif

#if (defined META_PDL) && (!defined META_BUILD_MHA)
/*===========================================================================*/
META_STATUS MetaSrvBindPdlSession(META_SESSION	sessionHandle,
								  META_CONTEXT	contextHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvBindPdlSession");

	/*	THIS API IS CURRENTLY NOT IMPLEMENTED	*/

	META_PRINT_DEBUG_0( "MetaSrvBindPdlSession is NOT implemented");

	return (META_SUCCESS);
}
#endif

#if (defined META_PDL) && (!defined META_BUILD_MHA)
/*===========================================================================*/
META_STATUS MetaSrvRegControlFunctionNotify(
						META_SESSION					sessionHandle,
						META_FN_CONTROL_FUNC_NOTIFY		fnControlNotify,
						META_USER_COOKIE				cookie)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvRegControlFunctionNotify");

	META_STATUS			metaStatus;
	META_STATUS			semStatus;
	SRV_SESSION_DESC   *pSessionDesc;
	XBOOL				bSemAcquired;


	META_PRINT_DEBUG_2(
				 "MetaSrvRegControlFunctionNotify "
				 "(session handle=%lu, cookie=%lu )",
				 sessionHandle,
				 cookie);
	bSemAcquired = XFALSE;

	metaStatus = acquireSessionSem();

	if (metaStatus == META_SUCCESS)
	{
		bSemAcquired = XTRUE;
		metaStatus = getSessionDescBySession(sessionHandle, &pSessionDesc);
	}

	if (metaStatus == META_SUCCESS)
	{
			pSessionDesc->fnControlNotify	= fnControlNotify;
			pSessionDesc->cookie			= cookie;
			metaStatus = MetaSrvProjRegControlFuncNotify(
													sessionHandle,
													fnControlFunctionNotify);
	}

	if (bSemAcquired == XTRUE)
	{
		semStatus = releaseSessionSem();
		if (semStatus != META_SUCCESS)
		{
			metaStatus = semStatus;
		}
	}
	return(metaStatus);
}
#endif

#if (defined META_PDL) && (!defined META_BUILD_MHA)
/*===========================================================================*/
META_STATUS MetaSrvControlFunction (
							META_SESSION		sessionHandle,
							META_REQUEST_TYPE	requestType,
							XULONG				requestParamsLength,
							void			   *pRequestParams,
							XULONG				additionalDescriptorsLen,
							XUCHAR			   *pAdditionalDescriptors)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvControlFunction");

	META_STATUS			metaStatus;
	SRV_SESSION_DESC   *pSessionDesc;

	metaStatus = getSessionDescBySession(sessionHandle, &pSessionDesc);

	if (metaStatus == META_SUCCESS)
	{
		if (!(pSessionDesc->sessionType & META_SESSION_TYPE_CONVERSION))
		{
			/*	this session is not from conversion type	*/
			metaStatus = META_FAIL_WRONG_SESSION;

			META_PRINT_ERROR_2(
						 "MetaSrvControlFunction (session handle=%lu): "
						 "wrong session type. sessionType=%i",
						 sessionHandle,
						 pSessionDesc->sessionType);
		}

		if ((metaStatus == META_SUCCESS) && (pSessionDesc->fnControlNotify == NULL))
		{
			metaStatus = META_FAIL_NO_CALLBACK_REG;

			META_PRINT_ERROR_1(
				"MetaSrvControlFunction (session handle=%lu): "
				"there is no registered callback function for this session",
				sessionHandle);

		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSrvProjControlFunc(
											sessionHandle,
											requestType,
											requestParamsLength,
   										    pRequestParams,
											additionalDescriptorsLen,
										    pAdditionalDescriptors);
	}

	return(metaStatus);
}
#endif

#ifdef META_PDL
/*===========================================================================*/
META_STATUS MetaSrvStoreTransportType(META_CONTEXT				    masterConHandle,
									  META_TRANSPORT_STREAM_TYPE    transportStreamType)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvStoreTransportType");

	META_STATUS					status;
	XUCHAR						dataBuffer[RECSTART_DATA_MAX];
	unsigned int				dataLength;
	XI64						zero64;
	META_GROUP					groupHandle;

	status = META_SUCCESS;

	META_ENSURE_MASTER(masterConHandle);


	META_PRINT_DEBUG_2(
			   "MetaSrvStoreTransportType(context=0x%lx,transport type=%d)",
				masterConHandle,
				transportStreamType);

	if(status == META_SUCCESS)
	{
	/*
	  Convert the transport type to MSB format.
	 */
		status = MetaUtlIntToMsb(&transportStreamType,
									 (XUCHAR *)&dataBuffer,
									 sizeof(transportStreamType));
	}

	if(status == META_SUCCESS)
	{
		dataLength = sizeof(transportStreamType);

		if(dataLength > 0)
		{
			/*
			  We call MetaDefineGroup and not MetaGetGroupHandle since the
			  group is defined on in prepareRecordNotify which is not called
			  in PDL. Pls note that if the group already exists it won't be
			  defined again.
			 */
			if ((status = MetaDefineGroup(
										 masterConHandle,
										 strlen(recStartGroupName),
										 recStartGroupName,
										 META_NULL_HANDLE,
										 &groupHandle)) != META_SUCCESS)
			{
				META_PRINT_FATAL_2(
					"meta_srv MetaSrvStoreTransportType: Failed to define"
					" group %s for Context %lu!",
					recStartGroupName,
					masterConHandle);
			}

			if(status == META_SUCCESS)
			{
				/*
					store the data.
				 */
				XI64SetLong(&zero64, 0, 0);

				status = fnAssignRecStartData(masterConHandle,
												  recTransportVarName,
												  groupHandle,
												  dataLength,
												  dataBuffer,
												  zero64);

				if(status == META_SUCCESS)
				{
					META_PRINT_DEBUG_2(
								  "MetaSrvStoreTransportType(context=0x%lx, "
								  "transport type=%u): data storing "
								  "succeeded",
								  masterConHandle,
								  transportStreamType);
				}
				else
				{
					META_PRINT_ERROR_3(
						"MetaSrvStoreTransportType(context=0x%lx, "
						"transport type=%d, status=%d): "
						"Failed to store the data",
						masterConHandle,
						transportStreamType,
						status);
				}
			}
		}
	}

	return (status);
}
#endif

#ifdef META_PDL
/*===========================================================================*/
META_STATUS MetaSrvStoreVideoEncodingType(META_CONTEXT				   masterConHandle,
										  META_ENCODING_STREAM_TYPE    videoEncodingType)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvStoreVideoEncodingType");

	META_STATUS					status;
	XUCHAR						dataBuffer[RECSTART_DATA_MAX];
	unsigned int				dataLength;
	XI64						zero64;
	META_GROUP					groupHandle;

	status = META_SUCCESS;

	META_ENSURE_MASTER(masterConHandle);


	META_PRINT_DEBUG_2(
			   "MetaSrvStoreVideoEncodingType(context=0x%lx, encoding type=%d)",
				masterConHandle,
				videoEncodingType);

	if(status == META_SUCCESS)
	{
	/*
	  Convert the encoding type to MSB format.
	 */
		status = MetaUtlIntToMsb(&videoEncodingType,
									 (XUCHAR *)&dataBuffer,
									 sizeof(videoEncodingType));
	}

	if(status == META_SUCCESS)
	{
		dataLength = sizeof(videoEncodingType);

		if(dataLength > 0)
		{
			/*
			  We call MetaDefineGroup and not MetaGetGroupHandle since the
			  group is defined on in prepareRecordNotify which is not called
			  in PDL. Pls note that if the group already exists it won't be
			  defined again.
			 */
			if ((status = MetaDefineGroup(
										  masterConHandle,
										  strlen(recStartGroupName),
										  recStartGroupName,
										  META_NULL_HANDLE,
										  &groupHandle)) != META_SUCCESS)
			{
				META_PRINT_FATAL_2(
					"meta_srv MetaSrvStoreVideoEncodingType: Failed to define"
					" group %s for Context %lu!",
					recStartGroupName,
					masterConHandle);
			}

			if(status == META_SUCCESS)
			{
				/*
					store the data.
				 */
				XI64SetLong(&zero64, 0, 0);

				status = fnAssignRecStartData(masterConHandle,
												  recVideoEncVarName,
												  groupHandle,
												  dataLength,
												  dataBuffer,
												  zero64);

				if(status == META_SUCCESS)
				{
					META_PRINT_DEBUG_2(
								  "MetaSrvStoreVideoEncodingType"
								  "(context=0x%lx, encoding type=%u): data"
								  " storing succeeded",
								  masterConHandle,
								  videoEncodingType);
				}
				else
				{
					META_PRINT_ERROR_3(
								  "MetaSrvStoreVideoEncodingType"
								  "(context=0x%lx, encoding type=%d, status=%d): "
								  "Failed to store the data",
								  masterConHandle,
								  videoEncodingType,
								  status);
				}
			}
		}
	}

	return (status);
}
#endif

/*===========================================================================*/
META_STATUS MetaSrvGetUtcTimeByTime (META_CONTEXT			playConHandle,
										 int				timeOrigin,
										 META_TIME			timeOffset,
										 void			   *pUtcTimeData,
										 XULONG            *pDataLen,
										 META_TIME         *pAbsTimeOffset,
										 META_TIME         *pAssignTime)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvGetUtcTimeByTime");

	META_STATUS  metaStatus;
#ifndef META_NON_DEBUG
		META_HEX64				hex64Buffer;
		UNUSED_ARGUMENT(hex64Buffer);
#endif

	metaStatus = MetaSupGetUtcAssignByTime (playConHandle,
											timeOrigin,
											timeOffset,
											*pDataLen,
											pUtcTimeData,
											pDataLen,
											pAbsTimeOffset,
											pAssignTime);

 	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaSrvGetUtcTimeByTime failed to get the UTC assignment by time (org=%d, offset=%s) , status = %d",
					  timeOrigin,
					  MetaUtlXi64ToHex(timeOffset, hex64Buffer),
					  metaStatus);
	}


	return metaStatus;
}

/*===========================================================================*/
META_STATUS MetaSrvGetUtcDataByPacket (META_CONTEXT			playConHandle,
									   META_PACKET_NUM		packetNumber,
									   XULONG               dataBufferLen,
									   const char		   *pDataBuffer,
									   XULONG   		   *pDataLength,
									   META_TIME           *pAssignTime)

{
	META_DEBUG_DEFINE_FUNC("MetaSrvGetUtcDataByPacket");

	META_STATUS			metaStatus;
	META_GROUP			groupHandle;
	META_VARIABLE		varHandle;
	META_ASSIGNMENT	    assignHandle;

#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	if ( (metaStatus = MetaGetGroupHandle	(playConHandle,
									 strlen(recStartGroupName),
								     recStartGroupName,
									 META_NULL_HANDLE,
									 &groupHandle)) != META_SUCCESS)
	{

		META_PRINT_FATAL_3( "MetaSrvGetUtcDataByPacket(con=0x%lx) failed to get the group handle (group = %s), status = %d",
					  playConHandle,
					  recStartGroupName,
					  metaStatus);

		return(metaStatus);
	}

	if( (metaStatus = MetaGetVariableHandle	(playConHandle,
										 strlen(recTimeVariableName),
										 recTimeVariableName,
										 groupHandle,
										 &varHandle)) != META_SUCCESS)
	{
		if (metaStatus != META_SUCCESS)
		{
			if (metaStatus != META_FAIL_INVALID_VARIABLE)
			{
				META_PRINT_FATAL_3(
					"MetaSrvGetUtcDataByPacket(con=0x%lx) failed to get the "
					"variable handle (var = %s), status = %d",
					playConHandle,
					recTimeVariableName,
					metaStatus);
			}
			else
			{
				/*
					This means that they requested UTC before recording
					began and thus we don't have the first UTC entry.
				*/
				metaStatus = META_INFO_NOT_AVAILABLE;
				META_PRINT_WARN_3(
					"MetaSrvGetUtcDataByPacket(con=0x%lx) Info not available"
					" (var = %s), status = %d",
					playConHandle,
					recTimeVariableName,
					metaStatus);
			}
		}

		return(metaStatus);
	}

	if( (metaStatus = MetaVariableGetAssignByPacket (playConHandle,
											   varHandle,
											   packetNumber,
											   &assignHandle)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaSrvGetUtcDataByPacket(con=0x%lx) failed to get the assignment for packet = %s, status = %d",
					  playConHandle,
					  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
					  metaStatus);

		return(metaStatus);
	}

	metaStatus = getValueOfUtcAssign(playConHandle, assignHandle, pDataBuffer, pDataLength, pAssignTime);
	if( metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaSrvGetUtcDataByPacket(con=0x%lx) failed to getValueOfUtcAssign. assignHandle=%lu, status=%d",
					  playConHandle,
					  assignHandle,
					  metaStatus);

		return(metaStatus);
	}

	return(metaStatus);

}

/*===========================================================================*/
META_STATUS MetaSrvGetTimeByUtc (META_CONTEXT		   playConHandle,
								 void				  *pUtcTimeData,
								 XULONG                dataLen,
								 META_TIME	          *pAssignTime)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvGetTimeByUtc");

	META_STATUS			metaStatus;
	META_GROUP			groupHandle;
	META_VARIABLE		variableHandle;
	META_ASSIGNMENT	    currentAssignHandle;
	META_ASSIGNMENT     nextAssignHandle;
	int					curCompResult;
	int                 nextCompResult;
	XULONG				curCompAbsResult;
	XBOOL               found;

	char                currentAssignUtcData[8];
	XULONG              currentAssignUtcDataLen;
	META_TIME           currentAssignTime;

	char                nextAssignUtcData[8];
	XULONG              nextAssignUtcDataLen;
	META_TIME           nextAssignTime;

	META_PACKET_NUM		pktNum;
	META_TIME			endTime;
	META_TIME			calculatedUtcMSTime;
	META_TIME			diffInMsTime64;

	XUCHAR	           pAssignUtcData[8];

	XI64				one64;

#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif


	currentAssignHandle = META_NULL_HANDLE;
	nextAssignHandle	= META_NULL_HANDLE;
	curCompResult = 0;
	curCompAbsResult = 0U;
	found = XFALSE;

	MetaUtlSetInvalidUI64(&pktNum);
	XI64SetLong(&one64, 0, 1);

	metaStatus = MetaIndexGetTime(playConHandle, pktNum, &endTime);

	if (   (metaStatus == META_SUCCESS)
		|| (metaStatus == META_WARN_BEFORE_BEGIN)
		|| (metaStatus == META_WARN_AFTER_END)
	   )
	{
		metaStatus = META_SUCCESS;
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaGetGroupHandle	(playConHandle,
										 strlen(recStartGroupName),
										 recStartGroupName,
										 META_NULL_HANDLE,
										 &groupHandle);
	}

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_3(
			"MetaSrvGetTimeByUtc(con=0x%lx) failed to get the group handle"
			" (group = %s), status = %d",
			playConHandle,
			recStartGroupName,
			metaStatus);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaGetVariableHandle	(playConHandle,
											 strlen(recTimeVariableName),
											 recTimeVariableName,
											 groupHandle,
											 &variableHandle);
		if (metaStatus != META_SUCCESS)
		{
			if (metaStatus != META_FAIL_INVALID_VARIABLE)
			{
				META_PRINT_FATAL_3(
					"MetaSrvGetTimeByUtc(con=0x%lx) failed to get the vaiable handle"
					" (var = %s), status = %d",
					playConHandle,
					recTimeVariableName,
					metaStatus);
			}
			else
			{
				/*
					This means that they requested UTC before recording
					began and thus we don't have the first UTC entry.
				*/
				metaStatus = META_INFO_NOT_AVAILABLE;
				META_PRINT_WARN_3(
					"MetaSrvGetTimeByUtc(con=0x%lx) Info not available"
					" (var = %s), status = %d",
					playConHandle,
					recTimeVariableName,
					metaStatus);
			}
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaVariableFirstAssign(playConHandle,
											 variableHandle,
											 &currentAssignHandle);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_3(
				"MetaSrvGetTimeByUtc(con=0x%lx) failed to get the first assign for"
				" var = %s, status = %d",
				playConHandle,
				recTimeVariableName,
				metaStatus);
		}
	}

	while (		(found == XFALSE)
			&&	(metaStatus == META_SUCCESS)
		  )
	{

		metaStatus = MetaVariableNextAssign	(playConHandle,
											 currentAssignHandle,
									         &nextAssignHandle);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_DEBUG_3(
				"MetaSrvGetTimeByUtc(con=0x%lx) failed to get the next assign for"
				" var = %s cur assign = %lu",
				playConHandle,
				recTimeVariableName,
				currentAssignHandle);

			nextAssignHandle = META_NULL_HANDLE;
		}
		else if (nextAssignHandle == META_NULL_HANDLE)
		{
			META_PRINT_DEBUG_3(
				"MetaSrvGetTimeByUtc(con=0x%lx) returned invalid next assign handle"
				" var = %s cur assign = %lu",
				playConHandle,
				recTimeVariableName,
				currentAssignHandle);
		}
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = getValueOfUtcAssign(playConHandle,
										 currentAssignHandle,
										 currentAssignUtcData,
										 &currentAssignUtcDataLen,
										 &currentAssignTime);

			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_DEBUG_2(
					"MetaSrvGetTimeByUtc(con=0x%lx) failed to get the value of the"
					" utc data(cur assign= %lu)",
					playConHandle,
					currentAssignHandle);

			}
		}
		if (metaStatus == META_SUCCESS)
		{
			if (nextAssignHandle != META_NULL_HANDLE)
			{
				metaStatus = getValueOfUtcAssign(playConHandle,
												 nextAssignHandle,
												 nextAssignUtcData,
												 &nextAssignUtcDataLen,
												 &nextAssignTime);
				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_DEBUG_2(
						"MetaSrvGetTimeByUtc(con=0x%lx) failed to get the value"
						" of the utc data(next assign= %lu)",
						playConHandle,
						nextAssignHandle);
				}
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = (*functionCompareUtcData) (currentAssignUtcData,
												    currentAssignUtcDataLen,
													pUtcTimeData ,
													dataLen,
													&curCompResult);
			if(metaStatus != META_SUCCESS)
			{
				META_PRINT_FATAL_2(
					"MetaSrvGetTimeByUtc(con=0x%lx): failed to compare the utc"
					" values (status = %d)!",
					playConHandle,
					metaStatus);
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			if(nextAssignHandle != META_NULL_HANDLE)
			{
				metaStatus = (*functionCompareUtcData) (nextAssignUtcData,
														nextAssignUtcDataLen,
														pUtcTimeData ,
														dataLen,
														&nextCompResult);
				if(metaStatus != META_SUCCESS)
				{
					META_PRINT_FATAL_2(
						"MetaSrvGetTimeByUtc(con=0x%lx): failed to compare the"
						" utc values (status = %d)!",
						playConHandle,
						metaStatus);
				}
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			/* currentassign <= pUtcTimeData */
			if(curCompResult <= 0)
			{
				curCompAbsResult = -curCompResult;

				/* no next assign or nextassign > pUtcTimeData*/
				if(   (nextAssignHandle == META_NULL_HANDLE )
				   || (nextCompResult > 0)
				  )
				{
					found = XTRUE;
				}
				else /* there is a next assignment and  nextassign <= pUtcTimeData */
				{
					currentAssignHandle = nextAssignHandle;
				}
			}
			/* the current assignment utc time can't be greater than the given utc time.
				 if it happens this is an error */
			else
			{
				/* Will only get here if the UTC time given is before the start of the shrec */
				META_PRINT_WARN_1(
					"MetaSrvGetTimeByUtc(con=0x%lx): utc time is before start"
					" of shrec!",
					playConHandle);

				metaStatus = META_WARN_BEFORE_BEGIN;
			}
		}
	}

	if (	(metaStatus == META_SUCCESS)
		 || (metaStatus == META_WARN_BEFORE_BEGIN)
	   )
	{
		memcpy(pAssignUtcData,
			   currentAssignUtcData,
			   (unsigned int)currentAssignUtcDataLen);
		*pAssignTime = currentAssignTime;

		if (metaStatus == META_SUCCESS)
		{
		    /* curCompAbsResult is in seconds so we convert it to ms */
		    XI64SetLong(&diffInMsTime64, 0, (curCompAbsResult*1000));
		    XI64Add(&calculatedUtcMSTime, &currentAssignTime, &diffInMsTime64);

		    /* check if the time is in append gap (current time + delta > next time) */
		    if(nextAssignHandle != META_NULL_HANDLE)
		    {
			    if (XI64GR(&calculatedUtcMSTime, &nextAssignTime))
			    {
				    metaStatus = META_WARN_IN_APPEND_GAP;
			    }
		    }

		    /*
			    Check if time is after the end of the shrec.

			    Note that the check below of
			    XI64GR(&calculatedUtcMSTime, &endTime) may
			    be true even if the requested utc is in the append gap,
			    but in such a case the proper return code is
			    META_WARN_IN_APPEND_GAP and not
			    META_WARN_AFTER_END.

			    In the following case it can happen:
					      append gap
			      |--|XXXXXXXXXX|---|
						      R (requested place of conversion)
		    */

		    if (	(metaStatus == META_SUCCESS)
			     &&	(XI64GR(&calculatedUtcMSTime, &endTime))
		        )
		    {
			    metaStatus = META_WARN_AFTER_END;
		    }
		}

		META_PRINT_DEBUG_3(
			"MetaSrvGetTimeByUtc(con=0x%lx): utc time assignment(%lu) which"
			" match to the request is returned, status =%d",
			playConHandle,
			currentAssignHandle,
			metaStatus);
	}

	if (metaStatus == META_SUCCESS)
	{

		*pAssignTime = calculatedUtcMSTime;

		META_PRINT_DEBUG_2(
			"MetaSrvGetTimeByUtc(con=0x%lx): utc time converted to"
			" shrec time=%s",
			playConHandle,
			MetaUtlXi64ToHex(*pAssignTime, hex64Buffer));
	}
	else if (metaStatus == META_WARN_BEFORE_BEGIN)
	{
		/* NOTE: THE FOLLOWING LINE DOES NOT SUPPORT GARBAGE COLLECTION */
		XI64SetLong(pAssignTime, 0, 0);

		META_PRINT_DEBUG_1(
			"MetaSrvGetTimeByUtc(con=0x%lx): requested utc time is before"
			" start of shrec",
			playConHandle);
	}
	else if ( metaStatus == META_WARN_AFTER_END)
	{

		*pAssignTime = endTime;

		META_PRINT_DEBUG_1(
				"MetaSrvGetTimeByUtc(con=0x%lx): requested utc time is after"
				" end of shrec",
				playConHandle);
	}
	else if(metaStatus == META_WARN_IN_APPEND_GAP)
	{
		XI64Sub(pAssignTime, &nextAssignTime, &one64);

		META_PRINT_DEBUG_1(
			"MetaSrvGetTimeByUtc(con=0x%lx): "
			"requested utc time is in append gap",
			playConHandle);
	}

	return(metaStatus);
}

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaSrvValidateFiles(META_FILE_DIR   directoryHandle)
{
	return(META_SUCCESS);
}
#endif

/******************** LOCAL FUNCTIONS *****************************************/

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * openRecordNotify -- start processing for a recording
 *
 * This function is called at the start of Recording.
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context
 *		connectionHandle		Xconnection for the Record
 *		src_url					source of data
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static META_STATUS openRecordNotify	(META_CONTEXT			masterConHandle,
									 XCONNECTION			connectionHandle,
									 META_FILE_DIR			src_url)
{
	META_DEBUG_DEFINE_FUNC("openRecordNotify");

	META_STATUS					metaStatus;
	SRV_RECORD_CONTEXT		   *pRecordContext;

	META_PRINT_DEBUG_2( "meta_srv openRecordNotify (con=0x%lx, xcon=%lu) ...",
				  masterConHandle,
				  connectionHandle);

	/*
	  Initializing the Record Context Descriptor.
	 */
	metaStatus = getRecordContext(masterConHandle, &pRecordContext);
	if (metaStatus != META_SUCCESS)
	{

		META_PRINT_FATAL_1(
						"meta_srv openRecordNotify could not get"
						" record context for masterConHandle 0x%lx",
						masterConHandle);
	}

	if(metaStatus == META_SUCCESS)
	{
		pRecordContext->masterConHandle			= masterConHandle;
		pRecordContext->connectionHandle		= connectionHandle;
		pRecordContext->encType					= META_ENCODING_STREAM_UNDEF;
		pRecordContext->tsType					= META_TRANSPORT_STREAM_UNDEF;
	}

	return(metaStatus);
}

#endif
#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * prepareRecordNotify -- start processing for a recording
 *
 * This function is called at the start of Recording and NOT in PDL
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static META_STATUS prepareRecordNotify	(META_CONTEXT			masterConHandle,
										 META_PREPARE_ACTIVITY	prepareActivity)
{
	META_DEBUG_DEFINE_FUNC("prepareRecordNotify");

	META_STATUS					metaStatus;
	META_STATUS					firstFailedMetaStatus;
	SRV_RECORD_CONTEXT		   *pRecordContext;
	RECSTART_DESC			   *pRecStart;
	char						dataBuffer[RECSTART_DATA_MAX];
	unsigned int				dataLength;
	META_GROUP					groupHandle;
	XI64						zero64;
	MASTER_CONTEXT_INFO			masterConInfo;

	metaStatus = META_SUCCESS;


	if (prepareActivity == META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP)
	{
		META_PRINT_DEBUG_1( "meta_srv prepareRecordNotify (con=0x%lx) ...",
					  masterConHandle);

		firstFailedMetaStatus = META_SUCCESS;

		/*	get MetaUtl master context info -
		to extract the action type for this context */
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
							"meta_srv prepareRecordNotify could not get"
							" master context info for masterConHandle 0x%lx",
							masterConHandle);
		}

		if(metaStatus == META_SUCCESS)
		{
			metaStatus = getRecordContext(masterConHandle, &pRecordContext);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_FATAL_1(
								"meta_srv prepareRecordNotify could not get"
								" record context for masterConHandle 0x%lx",
								masterConHandle);
			}
		}

		if	(	(metaStatus == META_SUCCESS)
			&&	(META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
			)
		{
			/*
			  First define our group.
			 */
			metaStatus = MetaDefineGroup(masterConHandle,
											  strlen(recStartGroupName),
											  recStartGroupName,
											  META_NULL_HANDLE,
										  &groupHandle);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_FATAL_2( "meta_srv prepareRecordNotify: Failed to define group %s for Context %lu!",
							  recStartGroupName,
							  masterConHandle);
			}
		}

		/*
		  the following code is relevant ONLY for normal record and irrelevant
		  for progressive download (there is no XCONNECTION for PDL)
		*/
		if (	(metaStatus == META_SUCCESS)
			 &&	(META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
			 )
		{
			/*
			  Now call every Get Record Start Data function.  For each one that
			  returns data, define Assign the Value to its Variable.
			 */
			for (pRecStart = &RecStartDescriptors[0];
				 pRecStart < &RecStartDescriptors[numRecStartRegistered];
				 pRecStart++)
			{
				if (pRecStart->stateToGetRecStartData == SRV_PREPARE)
				{
					if (pRecStart->fnGetRecStartData != NULL)
					{
						dataLength = 0;
						/*
							NOTE: If moving any of these calls from Prepare to any other state
							(besides running), the code must be written in stateRecordNotify
							to call it.
							The code currently only exists in PREPARE and in RUNNING.
						*/
						(*pRecStart->fnGetRecStartData) (masterConHandle,
														 pRecordContext->connectionHandle,
														 dataBuffer,
														 RECSTART_DATA_MAX,
														 &dataLength);
						if (dataLength > 0)
						{
							XI64SetLong(&zero64, 0, 0);
							if ((metaStatus = fnAssignRecStartData(masterConHandle, pRecStart->idString, groupHandle, dataLength, dataBuffer, zero64)) != META_SUCCESS)
							{
								META_PRINT_WARN_2( "meta_srv prepareRecordNotify: Failed to Assign Record Start Data for Component %s for Context %lu!",
												pRecStart->idString,
												masterConHandle);
								/*
									Note that failure here will fail the entire recording.
									We don't want to fail the recording if tried to make an assignment for
									a packet number that an assignment already exists.
								*/
								if (	(firstFailedMetaStatus == META_SUCCESS)
									&&	(metaStatus != META_FAIL_INVALID_PACKET_NUM)
								   )
								{
									firstFailedMetaStatus = metaStatus;
								}
							}
						}
					}

					if (pRecStart->fnCleanupStartData != NULL)
					{
						(*pRecStart->fnCleanupStartData) (masterConHandle);
					}
				}
			}/* for */
		}

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = firstFailedMetaStatus;
		}
	}/*	if (prepareActivity == META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP) */

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * closeRecordNotify -- stop processing for a recording
 *
 * This function is called at the stop of Playback.
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static META_STATUS closeRecordNotify	(META_CONTEXT				masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("closeRecordNotify");

	META_STATUS					metaStatus;
	SRV_RECORD_CONTEXT		   *pRecordContext;
	META_PACKET_NUM				endPacketNum;
	META_TIME					endShrecTime;
	MASTER_CONTEXT_INFO 		masterConInfo;

	META_PRINT_DEBUG_1( "meta_srv closeRecordNotify (con=0x%lx) ...",
				  masterConHandle);

	 metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,XTRUE,&masterConInfo);
	 if (metaStatus != META_SUCCESS)
	 {
		 META_PRINT_ERROR_3	("MetaUtlGetMasterContextInfo failed (status= %d %s), context 0x%lx",
							 metaStatus,
							 MetaUtlStatusToString(metaStatus),
							 masterConHandle);
	 }

	 /* if broadcast download - no configuration is needed here */
	 if (metaStatus == META_SUCCESS)
	 {
		 if (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
		 {
			 if(functionSavingUtcData != NULL)
			 {
				 if ((metaStatus = MetaIndexGetLastRecordedPacketAndTimeByMaster(masterConHandle ,&endPacketNum, &endShrecTime)) == META_SUCCESS)
				 {
					 (*functionSavingUtcData)(masterConHandle,
											  endShrecTime,
											  endPacketNum,
											  NULL,
											  0);
				 }
			 }
		 }
	}

	 /*
	  Resetting the master Context Descriptor.
	 */
	if (metaStatus == META_SUCCESS)
	{
		if ((metaStatus = getRecordContext(masterConHandle, &pRecordContext)) != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
							"meta_srv closeRecordNotify could not get"
							" record context for masterConHandle 0x%lx",
							masterConHandle);
		}
	}
	if (metaStatus == META_SUCCESS)
	{
		pRecordContext->masterConHandle = META_NULL_HANDLE;
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * recordRunningNotify -- Recording is running
 *
 * This function is called when the recording is running (at first received packet)
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static META_STATUS recordRunningNotify	(META_CONTEXT				masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("recordRunningNotify");

	META_STATUS					metaStatus;
	META_STATUS					firstFailedMetaStatus;
	SRV_RECORD_CONTEXT		   *pRecordContext;
	RECSTART_DESC			   *pRecStart;
	char						dataBuffer[RECSTART_DATA_MAX];
	unsigned int				dataLength;
	META_GROUP					groupHandle;
	XI64						zero64;
	MASTER_CONTEXT_INFO			masterConInfo;

	META_PRINT_DEBUG_1( "meta_srv recordRunningNotify (con=0x%lx) ...",
				  masterConHandle);

	/*	get MetaUtl master context info -
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1(
						"meta_srv prepareRecordNotify could not get"
						" master context info for masterConHandle 0x%lx",
						masterConHandle);
	}

	/*
		the following code is relevant ONLY for normal record and irrelevant
		for progressive download (there is no XCONNECTION for PDL)
	 */

	if(		(masterConInfo.actionType & META_ACTION_TYPE_RECORD)
		&&	(metaStatus == META_SUCCESS)
	  )
	{
		if ((metaStatus = getRecordContext(masterConHandle, &pRecordContext)) != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
							"meta_srv recordRunningNotify could not get"
							" record context for masterConHandle 0x%lx",
							masterConHandle);
		}

		firstFailedMetaStatus = META_SUCCESS;


		/*
			NOTE: The variable groups have already been defined in prepareRecordNotify
			Call MetaDefineGroup to get the groupHandle
		*/
		if (metaStatus == META_SUCCESS)
		{
			/*
			  First define our group.
			 */
			if ((metaStatus = MetaDefineGroup(masterConHandle,
											  strlen(recStartGroupName),
											  recStartGroupName,
											  META_NULL_HANDLE,
											  &groupHandle)) != META_SUCCESS)
			{
				META_PRINT_FATAL_2( "meta_srv runningRecordNotify: Failed to define group %s for Context %lu!",
							  recStartGroupName,
							  masterConHandle);
			}
		}

		/*
		  Now call every Get Record Start Data function that must be called during
		  running state.
		  For each one that returns data, define Assign the Value to its Variable.
		 */
		if (metaStatus == META_SUCCESS)
		{

			/*
			  Now call every Get Record Start Data function.  For each one that
			  returns data, define Assign the Value to its Variable.
			 */
			for (pRecStart = &RecStartDescriptors[0];
				 pRecStart < &RecStartDescriptors[numRecStartRegistered];
				 pRecStart++)
			{
			 	if (pRecStart->stateToGetRecStartData == SRV_RUNNING)
			 	{
					if (pRecStart->fnGetRecStartData != NULL)
					{
						dataLength = 0;
						/*
							NOTE: If moving any of these calls from Prepare to any other state
							(besides running), the code must be written in stateRecordNotify
							to call it.
							The code currently only exists in PREPARE and in RUNNING.
						*/
						(*pRecStart->fnGetRecStartData) (masterConHandle,
														 pRecordContext->connectionHandle,
														 dataBuffer,
														 RECSTART_DATA_MAX,
														 &dataLength);
						if (dataLength > 0)
						{
							XI64SetLong(&zero64, 0, 0);
							if ((metaStatus = fnAssignRecStartData(masterConHandle, pRecStart->idString, groupHandle, dataLength, dataBuffer, zero64)) != META_SUCCESS)
							{
							META_PRINT_WARN_2( "meta_srv runningRecordNotify: Failed to Assign Record Start Data for Component %s for Context %lu!",
												pRecStart->idString,
												masterConHandle);
							/*
								Note that unlike in prepareRecordNotify, failure here will
								not fail the entire recording as return codes are not checked.
								Anyway, we don't want to pass up the failure if tried to make an assignment for
								a packet number that an assignment already exists.
							*/
							if (	(firstFailedMetaStatus == META_SUCCESS)
								&&	(metaStatus != META_FAIL_INVALID_PACKET_NUM)
							   )
								{
									firstFailedMetaStatus = metaStatus;
								}
							}
						}
					}

					if (pRecStart->fnCleanupStartData != NULL)
					{
						(*pRecStart->fnCleanupStartData) (masterConHandle);
					}
			}
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = firstFailedMetaStatus;
		}
	} /* if (masterConInfo.actionType & META_ACTION_TYPE_RECORD) */

	return(metaStatus);
}
#endif

/******************************************************************************
 *
 * openPlayNotify -- start processing for a playback
 *
 * This function is called at the start of playback.
 *
 * INPUTS
 *		playConHandle			Metadata Play Context
 *		connectionHandle		Xconnection for the Play
 *		src_url					source of data
 *		dest_url				destination (use) for the data
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static META_STATUS	 openPlayNotify	(META_CONTEXT				playConHandle,
									 XCONNECTION				connectionHandle,
									 META_FILE_DIR				src_url,
									 const char				   *dest_url)
{
	META_DEBUG_DEFINE_FUNC("openPlayNotify");

	META_STATUS					metaStatus;
	SRV_PLAY_CONTEXT		   *pPlayContext;
	META_GROUP					groupHandle;
	META_PLAYBACK_TYPE			playType;

	META_PRINT_DEBUG_2( "meta_srv openPlayNotify (con=0x%lx, xcon=%lu) ...",
				  playConHandle,
				  connectionHandle);

	if ((metaStatus = MetaUtlGetPlaybackType(playConHandle, &playType)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "meta_srv startNotify: can't find playback type for Context %lu!",
					playConHandle);
	}

	if (metaStatus == META_SUCCESS)
	{
		/* provide no service at client so no need to initialize */
		if (playType == META_PLAYBACK_CLIENT)
		{
			metaStatus = META_FAILURE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		/*
		  Initializing the Play Context Descriptor.
		 */
		if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
							"meta_srv openPlayNotify could not get"
							" record context for playConHandle 0x%lx",
							playConHandle);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		pPlayContext->playConHandle						= playConHandle;
		pPlayContext->connectionHandle					= connectionHandle;
		pPlayContext->recordTimeDesc.dataType			= META_ANSI_TYPE_DATA_UNDEF;
		pPlayContext->recordTimeDesc.recordTimeAnsiSec	= 0;

		/*
		  Get the handle for our group.  If it isn't defined in this recording,
		  just return; there's nothing for us to do with it.
		 */
		if ((metaStatus = MetaGetGroupHandle(playConHandle,
											 strlen(recStartGroupName),
											 recStartGroupName,
											 META_NULL_HANDLE,
											 &groupHandle)) != META_SUCCESS)
		{
			META_PRINT_DEBUG_2( "meta_srv openPlayNotify: Group %s not defined for Context %lu!",
						  recStartGroupName,
						  playConHandle);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if ((metaStatus = MetaRegGroupAssignNotify(playConHandle, groupHandle, fnRecStartAssignNotify)) != META_SUCCESS)
		{
			META_PRINT_FATAL_2( "meta_srv openPlayNotify: Failed to request notification for group %s in Context %lu!",
						  recStartGroupName,
						  playConHandle);
		}
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * closePlayNotify -- stop processing for a playback
 *
 * This function is called at the stop of Playback.
 *
 * INPUTS
 *		playConHandle			Metadata Play Context
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static META_STATUS closePlayNotify	(META_CONTEXT				playConHandle)
{
	META_DEBUG_DEFINE_FUNC("closePlayNotify");

	META_STATUS					metaStatus;
	SRV_PLAY_CONTEXT		   *pPlayContext;

	META_PRINT_DEBUG_1( "meta_srv closePlayNotify (con=0x%lx) ...",
				  playConHandle);
	/*
	  Resetting the Play Context Descriptor.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1(
						"meta_srv closePlayNotify could not get"
						" record context for playConHandle 0x%lx",
						playConHandle);
	}

	if (metaStatus == META_SUCCESS)
	{
		pPlayContext->playConHandle						= META_NULL_HANDLE;
		pPlayContext->recordTimeDesc.dataType 			= META_ANSI_TYPE_DATA_UNDEF;
		pPlayContext->recordTimeDesc.recordTimeAnsiSec	= 0;
		/* no resetting the connectionHandle since there is no invalid value for it */
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * fnRecStartAssignNotify -- Record Start Data notification function
 *
 * This function is called at Playback time, by the Meta Manager, whenever a new
 * Assignment to a Record Start Data Variable goes into effect.  The function
 * responds by passing the data to the Component's Notification Function, if any.
 *
 * For the time being, an Assignment Notification Function cannot retrieve
 * information about the Assignment in the same task context.  To work around
 * this restriction, we call a function that schedules a call to
 * fnAssignNotifyCallback (below) in a separate task context.  When that
 * restriction is removed, this function will pass the data to the Component
 * directly.
 *
 * INPUTS
 *		playConHandle		Context number
 *		variableHandle		the Record Start Data Variable
 *		assignHandle		the Variable's new Assignment
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void fnRecStartAssignNotify	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_ASSIGNMENT		assignHandle)
{
	MetaSchedAssignNotify(playConHandle, variableHandle, assignHandle, fnAssignNotifyCallback);
	return;
}

/******************************************************************************
 *
 * fnAssignNotifyCallback -- Record Start Data notification function
 *
 * This function is called at Playback time, by the Meta Manager, whenever a new
 * Assignment to a Record Start Data Variable goes into effect.  The function
 * responds by passing the data to the Component's Notification Function, if any.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		variableHandle		the Record Start Data Variable
 *		assignHandle		the Variable's new Assignment
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void fnAssignNotifyCallback	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_ASSIGNMENT		assignHandle)
{
	META_DEBUG_DEFINE_FUNC("fnAssignNotifyCallback");

	META_STATUS					metaStatus;
	SRV_PLAY_CONTEXT		   *pPlayContext;
	RECSTART_DESC			   *pRecStart;
	char						nameBuffer[RECSTART_ID_STRING_MAX];
	META_NAME_LENGTH			nameLength;
	META_VALUE_LENGTH			dataLength;
	META_TIME					dataTime;
	META_PACKET_NUM				dataPacketNumber;

	META_PRINT_DEBUG_3( "fnAssignNotifyCallback(con=0x%lx, var=%u, assign=%lu) ...",
				  playConHandle,
				  variableHandle,
				  assignHandle);

	/*
	  First get the Variable Name.
	 */
	if ((metaStatus = MetaGetVariableName(playConHandle,
										  variableHandle,
										  sizeof(nameBuffer)-1,
										  nameBuffer,
										  &nameLength)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2( "fnAssignNotifyCallback: Can't get name of Variable %u for Context %lu!",
					  variableHandle,
					  playConHandle);
		return;
	}
	nameBuffer[nameLength] = '\0';

	/*
	  Now find the Record Start Data Descriptor for this Variable.
	 */
	for (pRecStart = &RecStartDescriptors[0];
		 strcmp(pRecStart->idString, nameBuffer) != 0;
		 pRecStart++)
	{
		if (pRecStart >= &RecStartDescriptors[numRecStartRegistered-1])
		{
			META_PRINT_WARN_2( "fnAssignNotifyCallback: Can't find Record Start Data Descriptor for Variable %u <%s>!",
						  variableHandle,
						  nameBuffer);
			return;
		}
	}

	/*
	  If the Component has a notification function, get the required parameters
	  and call it.
	 */
	if (pRecStart->fnNotifyRecStartData != NULL)
	{
		if ((metaStatus = MetaGetAssignPacket(playConHandle, assignHandle, &dataPacketNumber)) != META_SUCCESS)
		{
			META_PRINT_FATAL_2( "fnAssignNotifyCallback: Can't get packet number for Assignment %lu for %s!",
						  assignHandle,
						  nameBuffer);
			return;
		}
		metaStatus = MetaIndexGetTime(playConHandle, dataPacketNumber, &dataTime);

		if ( (metaStatus != META_SUCCESS)
			&& (metaStatus != META_WARN_AFTER_END)
			&& (metaStatus != META_WARN_BEFORE_BEGIN))
		{
			META_PRINT_FATAL_2( "fnAssignNotifyCallback: Can't get time for Assignment %lu for %s!",
						  assignHandle,
						  nameBuffer);
			return;
		}
		if ((metaStatus = MetaGetAssignValue(playConHandle,
											 assignHandle,
											 sizeof(AssignNotifyDataBuffer),
											 AssignNotifyDataBuffer,
											 &dataLength)) != META_SUCCESS)
		{
			META_PRINT_FATAL_2( "fnAssignNotifyCallback: Can't get Value for Assignment %lu for %s!",
						  assignHandle,
						  nameBuffer);
			return;
		}
		if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
		{
			return;
		}
		(*pRecStart->fnNotifyRecStartData) (playConHandle,
											pPlayContext->connectionHandle,
											AssignNotifyDataBuffer,
											(unsigned int) dataLength,
											dataTime,
											dataPacketNumber);
	}
}

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * fnAssignRecStartData -- Assign Recording Start Data
 *
 * This function is called at the start of Recording from startNotify, or later
 * on from MetaSrvStoreRecStartData.
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context
 *		variableName			the Variable's name
 *		groupHandle				the Group for this Context
 *		dataLength				the length of the Recording Start Data
 *		pData					the Recording Start Data
 *		assignPacket			the packet at which the Data is set
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/
static META_STATUS fnAssignRecStartData	(META_CONTEXT				masterConHandle,
										 const char				   *variableName,
										 META_GROUP					groupHandle,
										 META_VALUE_LENGTH			dataLength,
										 const void				   *pData,
										 META_PACKET_NUM			assignPacket)
{
	META_DEBUG_DEFINE_FUNC("fnAssignRecStartData");

	META_STATUS					metaStatus;
	META_VARIABLE				variableHandle;
	META_STORE_POLICY			storePolicy;
	META_PACKET_NUM				invalidPscPacket;
#ifdef META_BUILD_LEGACY
	const char					*pmtVarName;
#endif

	storePolicy = META_STORE_POLICY_DEFAULT;
	XI64SetLong(&invalidPscPacket, 0xffffffff, 0xffffffff);

	if (dataLength > RECSTART_DATA_MAX)
	{
		META_PRINT_FATAL_1( "fnAssignRecStartData: Length of %lu too long!",
					  dataLength);
		return(META_FAIL_DATA_TOO_LONG);
	}

	/*
	  Define the Component's Record Start Data Variable, or retrieve it if it's
	  already defined.
	 */
	if ((metaStatus = MetaDefineVariable(masterConHandle,
										 strlen(variableName),
										 variableName,
										 groupHandle,
										 &variableHandle)) != META_SUCCESS)
	{
		return(metaStatus);
	}

#ifdef META_BUILD_LEGACY
	/*
	assignPacket is equal to 0xffffffffffffffff and the variable name is not the
	PMT variable - it's a psc variable.
	Since the PSC doesn't give us a packet number and we call meta_ind to get it (in meta_var.c).
	It may happen that if two calls are very quick meta_ind will return the same number.
	In such a case we want the new assignment to be at packet + 1 as compared to the
	last assignment of the same variable.
	*/
	if (XI64Equal(&assignPacket,&invalidPscPacket))
	{
		MetaGetPmtVarName(&pmtVarName);
		if(strcmp(pmtVarName,variableName) != 0)
			storePolicy = META_STORE_POLICY_ALLOW_SAME_PACKET;
	}
#endif


	/*
	  Assign the new Value for the Record Start data.
	 */
	if ((metaStatus = MetaAssignValueByPacket(masterConHandle,
											  variableHandle,
											  dataLength,
											  pData,
											  assignPacket,
											  storePolicy)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_MHA
/******************************************************************************
 *
 * fnRecTimeGetData -- Record Time get data function
 *
 * This Record Start Data notification function is called at the start (or
 * append) of a Record.  It stores the current time, together with the time
 * offset from the start of the recording, in the Record Time Variable.
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context
 *		connectionHandle		XConnection
 *		pDataBuffer				buffer to contain the Record Time data
 *		bufferLength			length of the buffer
 *
 * OUTPUTS
 *		returns				none
 *		dataLength				length of the Record Time Data,
 *								or 0 if none
 *
 ******************************************************************************/
static void fnRecTimeGetData	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 char				   *pDataBuffer,
								 unsigned int			bufferLength,
								 unsigned int		   *pDataLength)
{
	META_DEBUG_DEFINE_FUNC("fnRecTimeGetData");

	META_STATUS					metaStatus;
	RECORD_TIME_DESC			recordTimeDesc;
	XUCHAR                      ansiTimeData[8];
	XULONG                      dataLen;
	META_ANSI_TYPE_DATA			dataType;
	META_PACKET_NUM				recordInitialPkt;
	META_TIME					recordInitialTime;
	META_PACKET_NUM				pktBeforePadding;
	META_TIME					timeBeforePadding;
	META_PACKET_NUM				pktToSave;
	META_TIME					timeToSave;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	/* Initialize the returned length, in case of error */
	*pDataLength = 0;

	/*
	  Get the current ANSI time and the time offset from the start of the
	  recording.  On error, just return without storing anything.
	 */

	if ((metaStatus = MetaMwGetAnsiTime	((void*)ansiTimeData, &dataLen, &dataType)) != META_SUCCESS)
	{
		return;
	}

	if(dataType == META_ANSI_TYPE_DATA_LEGACY)
	{
		memcpy(&recordTimeDesc.recordTimeAnsiSec, ansiTimeData, (unsigned int)dataLen);
	}
	else
	{
		recordTimeDesc.recordTimeAnsiSec = 0;
		recordTimeDesc.timeData[0] = (XUCHAR)dataLen;
		memcpy(&recordTimeDesc.timeData[1], ansiTimeData, (unsigned int)dataLen);
	}
	recordTimeDesc.dataType = dataType;


	if ((metaStatus = MetaIndexGetRecordAppendPointBeforePaddingByMaster(
							masterConHandle,
							&pktBeforePadding,
							&timeBeforePadding)) != META_SUCCESS)
	{
		return;
	}

	if ((metaStatus = MetaIndexGetRecordInitialPosByMaster(
							masterConHandle,
							&recordInitialPkt,
							&recordInitialTime)) != META_SUCCESS)
	{
		return;
	}

	/*
		NOTE: This code assumes that UTC is saved only at append point (pkt 0 of append)
	*/
	if ((metaStatus = MetaVarGetAbsolutePktAndTime(&Zero64,
								&Zero64,
								&pktBeforePadding,
								&timeBeforePadding,
								&recordInitialPkt,
								&recordInitialTime,
								&pktToSave,
								&timeToSave)) != META_SUCCESS)
	{
		META_PRINT_ERROR_0("Failed to get absolute packet and time to save UTC");
		return;
	}

	recordTimeDesc.timeOffsetMsec = timeToSave;

	if(functionSavingUtcData != NULL)
	{
		(*functionSavingUtcData)(masterConHandle,
							 timeToSave,
							 pktToSave,
								 (void*)&recordTimeDesc.timeData[1],
								 (XLONG)recordTimeDesc.timeData[0]);
	}

	/*
	  Copy the MSB Header into the buffer.
	 */
	pDataBuffer[0] = (XUCHAR) RecTimeMsbHeadLen;
	memcpy(&pDataBuffer[1], RecTimeMsbHead, RecTimeMsbHeadLen);

	/*
	  Follow that with the Record Time Descriptor, converted to MSB format.
	 */
	if ((metaStatus = MetaUtlStructToMsb(&recordTimeDesc,
										 RecTimeFieldDescs,
										 (XUCHAR *) &pDataBuffer[RecTimeMsbHeadLen + 1],
										 (bufferLength - RecTimeMsbHeadLen - 1))) != META_SUCCESS)
	{
		return;
	}

	/*
	  Return the length of the Assignment.
	 */

	META_PRINT_DEBUG_2( "fnRecTimeGetData(con=0x%lx): t=%s",
				  masterConHandle,
				  MetaUtlXi64ToHex(recordTimeDesc.timeOffsetMsec, hex64Buffer));

	*pDataLength = RecTimeAssignLen;
	return;
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * fnRecTransGetDataToCache -- Transport type get data function
 *
 * This Record Start Data notification function is called at the start (or
 * append) of a Record.  It stores the transport type in the master context.
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context
 *		connectionHandle		XConnection
 *		pDataBuffer				buffer to contain the Record Time data
 *		bufferLength			length of the buffer
 *
 * OUTPUTS
 *		returns				none
 *		dataLength				length of the Record Time Data,
 *								or 0 if none
 *
 ******************************************************************************/
static void fnRecTransGetDataToCache	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 char				   *pDataBuffer,
								 unsigned int			bufferLength,
								 unsigned int		   *pDataLength)
{
	META_DEBUG_DEFINE_FUNC("fnRecTransGetDataToCache");

	META_STATUS					metaStatus;
	SRV_RECORD_CONTEXT		   *pRecordContext;

	/*
	  Initialize the returned length, in case of error.
	 */
	*pDataLength = 0;


	if ((metaStatus = getRecordContext(masterConHandle, &pRecordContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1 ("fnRecTransGetDataToCache: can't get RecordContext for mCon 0x%lx",
					  masterConHandle);
		return;
	}


	metaStatus = MetaMwGetTransportStreamType(masterConHandle, &pRecordContext->tsType);
	if (   (metaStatus != META_SUCCESS)
		|| (pRecordContext->tsType == META_TRANSPORT_STREAM_UNDEF))
	{
		META_PRINT_ERROR_1 ("fnRecTransGetDataToCache: can't get stream type for context 0x%lx",
					  masterConHandle);
		return;
	}

	META_PRINT_DEBUG_2 ("fnRecTransGetDataToCache(con=0x%lx): type=0x%x",
				  masterConHandle,
				  pRecordContext->tsType);

	return;
}
#endif


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * fnRecEncGetDataToCache -- Encoding type get data function
 *
 * This Record Start Data notification function is called at the start (or
 * append) of a Record.  It stores the encoding type in the master context.
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context
 *		connectionHandle		XConnection
 *		pDataBuffer				buffer to contain the Record Time data
 *		bufferLength			length of the buffer
 *
 * OUTPUTS
 *		returns				none
 *		dataLength				length of the Record Time Data,
 *								or 0 if none
 *
 ******************************************************************************/
static void fnRecEncGetDataToCache	(META_CONTEXT			masterConHandle,
							 XCONNECTION			connectionHandle,
							 char				   *pDataBuffer,
							 unsigned int			bufferLength,
							 unsigned int		   *pDataLength)
{
	META_DEBUG_DEFINE_FUNC("fnRecEncGetDataToCache");

	META_STATUS					metaStatus;
	SRV_RECORD_CONTEXT		   *pRecordContext;

	/*
	  Initialize the returned length, in case of error.
	 */
	*pDataLength = 0;


	if ((metaStatus = getRecordContext(masterConHandle, &pRecordContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1 ("fnRecEncGetDataToCache: can't get RecordContext for mCon 0x%lx",
					  masterConHandle);
		return;
	}

	metaStatus = MetaMwGetEncodingStreamType(masterConHandle, &pRecordContext->encType);
	if (   (metaStatus != META_SUCCESS)
		|| (pRecordContext->encType == META_ENCODING_STREAM_UNDEF))
	{
		META_PRINT_ERROR_1 ("fnRecEncGetDataToCache: can't get encoding type for context 0x%lx",
					  masterConHandle);
		return;
	}

	META_PRINT_DEBUG_2 ("fnRecEncGetDataToCache(con=0x%lx): type=0x%x",
				  masterConHandle,
				  pRecordContext->encType);

	return;
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * fnRecTransSaveData -- Transport type save data function
 *
 * This Record Start Data notification function is called at the start (or
 * append) of a Record.  It stores the transport type in the transport type
 * variable.
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context
 *		connectionHandle		XConnection
 *		pDataBuffer				buffer to contain the Record Time data
 *		bufferLength			length of the buffer
 *
 * OUTPUTS
 *		returns				none
 *		dataLength				length of the Record Time Data,
 *								or 0 if none
 *
 ******************************************************************************/
static void fnRecTransSaveData	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 char				   *pDataBuffer,
								 unsigned int			bufferLength,
								 unsigned int		   *pDataLength)
{
	META_DEBUG_DEFINE_FUNC("fnRecTransSaveData");

	META_STATUS					metaStatus;
	SRV_RECORD_CONTEXT		   *pRecordContext;
	META_TRANSPORT_STREAM_TYPE  transportStreamType;

	/*
	  Initialize the returned length, in case of error.
	 */
	*pDataLength = 0;

	if ((metaStatus = getRecordContext(masterConHandle, &pRecordContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1 ("fnRecTransSaveData: can't get RecordContext for mCon 0x%lx",
					  masterConHandle);
		return;
	}

	if(pRecordContext->tsType == META_TRANSPORT_STREAM_UNDEF)
	{
		META_PRINT_ERROR_1 ("fnRecTransSaveData: stream type didn't cached for context 0x%lx",
					  masterConHandle);
		return;
	}

	transportStreamType = pRecordContext->tsType;

	/*
	  Convert the transport type to MSB format.
	 */
	if ((metaStatus = MetaUtlIntToMsb(&transportStreamType,
									  (XUCHAR *)pDataBuffer,
									  sizeof(transportStreamType))) != META_SUCCESS)
	{
		return;
	}

	/*
	  Return the length of the Assignment.
	 */
	META_PRINT_DEBUG_2( "fnRecTransSaveData(con=0x%lx): type=%u",
				  masterConHandle,
				  transportStreamType);

	*pDataLength = sizeof(transportStreamType);
	return;
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * fnRecEncSaveData -- Video encoding type save data function
 *
 * This Record Start Data notification function is called at the start (or
 * append) of a Record.  It stores the encoding type in the transport type
 * variable.
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context
 *		connectionHandle		XConnection
 *		pDataBuffer				buffer to contain the Record Time data
 *		bufferLength			length of the buffer
 *
 * OUTPUTS
 *		returns				none
 *		dataLength				length of the Record Time Data,
 *								or 0 if none
 *
 ******************************************************************************/
static void fnRecEncSaveData	(META_CONTEXT			masterConHandle,
							 XCONNECTION			connectionHandle,
							 char				   *pDataBuffer,
							 unsigned int			bufferLength,
							 unsigned int		   *pDataLength)
{
	META_DEBUG_DEFINE_FUNC("fnRecEncSaveData");

	META_STATUS					metaStatus;
	SRV_RECORD_CONTEXT		   *pRecordContext;
	META_ENCODING_STREAM_TYPE   videoEncodingType;

	/*
	  Initialize the returned length, in case of error.
	 */
	*pDataLength = 0;


	if ((metaStatus = getRecordContext(masterConHandle, &pRecordContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1 ("fnRecEncSaveData: can't get RecordContext for mCon 0x%lx",
					  masterConHandle);
		return;
	}

	if(pRecordContext->encType == META_ENCODING_STREAM_UNDEF)
	{
		META_PRINT_ERROR_1 ("fnRecEncSaveData: encoding type didn't cached for context 0x%lx",
					  masterConHandle);
		return;
	}

	videoEncodingType = pRecordContext->encType;


	/*
	  Convert the transport type to MSB format.
	 */
	if ((metaStatus = MetaUtlIntToMsb(&videoEncodingType,
									  (XUCHAR *)pDataBuffer,
									  sizeof(videoEncodingType))) != META_SUCCESS)
	{
		return;
	}

	/*
	  Return the length of the Assignment.
	 */
	META_PRINT_DEBUG_2( "fnRecEncSaveData(con=0x%lx): type=%u",
				  masterConHandle,
				  videoEncodingType);

	*pDataLength = sizeof(videoEncodingType);
	return;
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * fnRecTransCleanup -- Video transport type cleanup
 *
 * This Record Start Data notification function is called after the start (or
 * append) of a Record.  It cleanup the transport type value in the master context.
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context
 *
 * OUTPUTS
 *		returns				none
 *
 ******************************************************************************/
static void fnRecTransCleanup	(META_CONTEXT			masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("fnRecTransCleanup");

	META_STATUS					metaStatus;
	SRV_RECORD_CONTEXT		   *pRecordContext;

	if ((metaStatus = getRecordContext(masterConHandle, &pRecordContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1 ("fnRecTransCleanup: can't get RecordContext for mCon 0x%lx",
					  masterConHandle);
		return;
	}

	pRecordContext->tsType = META_TRANSPORT_STREAM_UNDEF;

	return;
}
#endif


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * fnRecTransCleanup -- Video encoding type cleanup
 *
 * This Record Start Data notification function is called after the start (or
 * append) of a Record.  It cleanup the transport type value in the master context.
 *
 * INPUTS
 *		masterConHandle 		Metadata Master Context
 *
 * OUTPUTS
 *		returns 			none
 *
 ******************************************************************************/
static void fnRecEncCleanup	(META_CONTEXT			masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("fnRecEncCleanup");

	META_STATUS					metaStatus;
	SRV_RECORD_CONTEXT		   *pRecordContext;

	if ((metaStatus = getRecordContext(masterConHandle, &pRecordContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1 ("fnRecEncCleanup: can't get RecordContext for mCon 0x%lx",
					  masterConHandle);
		return;
	}

	pRecordContext->encType = META_TRANSPORT_STREAM_UNDEF;

	return;
}
#endif


#ifndef META_BUILD_MHA
/******************************************************************************
 *
 * fnRecTimeNotify -- Record Time notification function
 *
 * This Record Start Data notification function is called at Playback time,
 * whenever a new Assignment to the Record Time Variable is detected.  It
 * responds by updating this information in the Context Descriptor.
 *
 * INPUTS
 *		playConHandle			Metadata Play Context
 *		connectionHandle		XConnection
 *		dataBuffer				buffer containing the Record Time data
 *		dataLength				length of the Record Time Data
 *		dataTime				time, within the recording, of Record Time Data
 *		dataPacketNumber		packet number of Record Time Data
 *
 * OUTPUTS
 *		returns				none
 *
 ******************************************************************************/
static void fnRecTimeNotify	(META_CONTEXT			playConHandle,
							 XCONNECTION			connectionHandle,
							 const char			   *dataBuffer,
							 unsigned int			dataLength,
							 META_TIME				dataTime,
							 META_PACKET_NUM		dataPacketNumber)
{
	META_DEBUG_DEFINE_FUNC("fnRecTimeNotify");

	SRV_PLAY_CONTEXT		   *pPlayContext;
	RECORD_TIME_DESC			recordTimeDesc;
	unsigned int				headLength;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif
	/*
	  First get the Context Descriptor.
	 */
	if (getPlayContext(playConHandle, &pPlayContext) != META_SUCCESS)
	{
		return;
	}

	/*
	  Now check that the Assignment contains an MSB header.
	 */
	if (dataLength < 1)
	{
		META_PRINT_FATAL_3( "fnRecTimeNotify(con=0x%lx,tim=%s): dataLength = %u!",
					  playConHandle,
					  MetaUtlXi64ToHex(dataTime, hex64Buffer),
					  dataLength);
		return;
	}
	headLength = dataBuffer[0];
	if (dataLength < (headLength + 1))
	{
		META_PRINT_FATAL_4( "fnRecTimeNotify(con=0x%lx,tim=%s): dataLength = %u, headLength = %u!",
					  playConHandle,
					  MetaUtlXi64ToHex(dataTime, hex64Buffer),
					  dataLength,
					  headLength);
		return;
	}

	/*
	  Now convert the Assignment from MSB to a Record Time Descriptor.
	  dataType will set in default to META_ANSI_TYPE_DATA_LEGACY. In case of fusion MetaUtlMsbToStruct
	  will change it to META_ANSI_TYPE_DATA_FUSION

	*/


	recordTimeDesc.dataType = META_ANSI_TYPE_DATA_LEGACY;

	if (MetaUtlMsbToStruct((XUCHAR *) &dataBuffer[headLength + 1],
										 (XUCHAR *) &dataBuffer[1],
										 headLength,
										 &recordTimeDesc,
							 RecTimeFieldDescs) != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "fnRecTimeNotify: Record Time Descriptor MSB error!");
		return;
	}
	NDS_OS_Enter_Critical();
	pPlayContext->recordTimeDesc = recordTimeDesc;
	NDS_OS_Exit_Critical();

	META_PRINT_DEBUG_2( "fnRecTimeNotify(con=0x%lx): t=%s",
				  playConHandle,
				  MetaUtlXi64ToHex(recordTimeDesc.timeOffsetMsec, hex64Buffer));

	return;
}
#endif

/******************************************************************************
 *
 * getFirstAssignValue -- get the first assignment's value of the given variable
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		varName				the variable's name
 *		pDataBuffer			buffer to contain the first assignment's value
 *		bufferLength		length of the buffer
 *
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *		pDataLength		length of the first assignment's value,
 *						or 0 if none
 *
 ******************************************************************************/
static META_STATUS getFirstAssignValue	(META_CONTEXT		playConHandle,
										 const char		   *varName,
										 char			   *pDataBuffer,
										 unsigned int		bufferLength,
										 unsigned int	   *pDataLength)
{
	META_DEBUG_DEFINE_FUNC("getFirstAssignValue");

	META_STATUS			metaStatus;
	META_GROUP			groupHandle;
	META_VARIABLE		varHandle;
	META_ASSIGNMENT		firstAssignHandle;

	*pDataLength = 0;

	/* Get Variable Group Handle 											 */
	if ((metaStatus = MetaGetGroupHandle(playConHandle,
										 strlen(recStartGroupName),
										 recStartGroupName,
										 META_NULL_HANDLE,
										 &groupHandle)) != META_SUCCESS)
	{
		META_PRINT_ERROR_2( "meta_srv getFirstAssignment can't get GroupHandle  for Context 0x%lx, GroupName %s !",
					  playConHandle,
					  recStartGroupName);
		return(metaStatus);
	}

	/* Get Variable Handle													 */
	if ((metaStatus = MetaGetVariableHandle(playConHandle,
										    strlen(varName),
										    varName,
										    groupHandle,
										    &varHandle)) != META_SUCCESS)
	{
		META_PRINT_ERROR_2( "meta_srv getFirstAssignment can't get VarHandle  for Context 0x%lx, VarName %s !",
					  playConHandle,
					  varName);
		return(metaStatus);
	}

	/* Get first assignment													 */
	if ((metaStatus = MetaVariableFirstAssign(playConHandle,
											  varHandle,
											  &firstAssignHandle)) != META_SUCCESS)
	{
		META_PRINT_ERROR_2( "meta_srv getFirstAssignment can't get first assignment for Context 0x%lx, VarName %s !",
					  playConHandle,
					  varName);
		return(metaStatus);
	}

	/* Find Assignment's value.												 */
	if ((metaStatus = MetaGetAssignValue(playConHandle,
										 firstAssignHandle,
										 bufferLength,
										 pDataBuffer,
										 (META_VALUE_LENGTH*)pDataLength)) != META_SUCCESS)
	{
		META_PRINT_ERROR_2( "meta_srv getFirstAssignment: Could not get first Assignment's Value for Context 0x%lx, VarName %s.",
					  playConHandle,
					  varName);
		return(metaStatus);
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * getRecordContext -- get pointer to a Record Context
 *
 * This function returns a pointer to a Context Descriptor, after checking that
 * the Context Handle is valid.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppPlayContext				-> Context Descriptor if successful
 *
 ******************************************************************************/
static META_STATUS getRecordContext	(META_CONTEXT				masterConHandle,
									 SRV_RECORD_CONTEXT		  **ppRecordContext)
{
	META_STATUS					metaStatus;
	META_CONTEXT_OFF			contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		*ppRecordContext = NULL;
		return(metaStatus);
	}

	*ppRecordContext = &ContextRecordDesc[contextOff];
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getPlayContext -- get pointer to a Play Context
 *
 * This function returns a pointer to a Context Descriptor, after checking that
 * the Context Handle is valid.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppPlayContext				-> Context Descriptor if successful
 *
 ******************************************************************************/
static META_STATUS getPlayContext	(META_CONTEXT				playConHandle,
									 SRV_PLAY_CONTEXT		  **ppPlayContext)
{
	META_STATUS					metaStatus;
	META_CONTEXT_OFF			contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetPlayContextOffset(playConHandle, &contextOff)) != META_SUCCESS)
	{
		*ppPlayContext = NULL;
		return(metaStatus);
	}

	*ppPlayContext = &ContextPlayDesc[contextOff];
	return(META_SUCCESS);
}

#ifdef META_PDL
/******************************************************************************
 *
 * getSessionDescBySession -- get pointer to a session descriptor
 *
 * This function returns a pointer to a Session Descriptor, according to
 * a given session handle.
 *
 * INPUTS
 *		sessionHandle		session Handle
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if not found
 *		ppSessionDesc		-> Session Descriptor if successful
 *
 ******************************************************************************/
static META_STATUS getSessionDescBySession	(
									META_SESSION	sessionHandle,
									SRV_SESSION_DESC  **ppSessionDesc)
{
	META_DEBUG_DEFINE_FUNC("getSessionDescBySession");

	META_STATUS				metaStatus;
	int						i;

	metaStatus = META_FAIL_INVALID_SESSION;
	*ppSessionDesc = NULL;

	for (i = 0; i < *PMaxContexts; i++)
	{
		if (SessionDesc[i].sessionHandle == sessionHandle)
		{
			*ppSessionDesc = &SessionDesc[i];
			metaStatus = META_SUCCESS;
			break;
		}
	}

	if (metaStatus == META_FAIL_INVALID_SESSION)
	{
		META_PRINT_ERROR_1(
					   "getSessionDescBySession: Can't find session handle = %lu.",
						sessionHandle);
	}

	return(metaStatus);

}
#endif

#ifdef META_PDL
/******************************************************************************
 *
 * allocSessionHandle -- Allocate new session, if possiable
 *
 * This function checks the number of existing open sessions in
 * comparison to *PMaxContexts. Also checks to see
 * that number of conversion client is valid. If ok - finds the next free
 * slot in the array and allocates new session
 *
 * !!! It assumes the caller already acquired the session semaphore !!!
 *
 * OUTPUTS
 *		ppSessionDesc		-> Session Descriptor if successful
 *
 *		returns				META_SUCCESS if successful,
 *							failure status if not found
 *
 ******************************************************************************/
static META_STATUS allocSessionHandle	(SRV_SESSION_DESC  **ppSessionDesc)
{
	META_DEBUG_DEFINE_FUNC("allocSessionHandle");

	META_STATUS		metaStatus;
	int				i;
	int				numOfOpenSessions;
	int				numOfConversions;

	metaStatus = META_SUCCESS;
	*ppSessionDesc		= NULL;
	numOfOpenSessions = 0;
	numOfConversions	= 0;

	for (i = 0; i < (*PMaxContexts); i++)
	{
		if (SessionDesc[i].sessionHandle != META_SESSION_INVALID)
		{
			numOfOpenSessions++;
		}

		if (SessionDesc[i].sessionType & META_SESSION_TYPE_CONVERSION)
		{
			numOfConversions++;
		}
	}

	if	(	(numOfOpenSessions	>= (*PMaxContexts))
		||	(numOfConversions	>= META_MAX_CONVERSION_CLIENTS)
		)
	{
		META_PRINT_ERROR_2(
					 "allocSessionHandle: Can't allocate a new session, "
					 "num of already open seesions: %d, "
					 "num of conversion clients: %d",
					 numOfOpenSessions,
					 numOfConversions);
		metaStatus = META_FAIL_NO_AVAIL_CONTEXT;
	}

	if (metaStatus == META_SUCCESS)
	{
		/*if we are here - there must be a free slot in the array */
		for (i = 0; i < (*PMaxContexts); i++)
	{
			if (SessionDesc[i].sessionHandle == META_SESSION_INVALID)
			{
				SessionDesc[i].sessionHandle = nextSessionHandle;
				*ppSessionDesc = &SessionDesc[i];
				nextSessionHandle++;
				break;
			}
		}
	}

	return(metaStatus);

}
#endif

#ifdef META_PDL
/******************************************************************************
 *
 * acquireSessionSem -- acquire Session Semaphore
 *
 * This function acquires the session semaphore.
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status otherwise
 *
 ******************************************************************************/
static META_STATUS acquireSessionSem(void)
{
	META_DEBUG_DEFINE_FUNC("acquireSessionSem");

	META_STATUS			metaStatus;
	int					osStatus;

	metaStatus = META_SUCCESS;

	if ((osStatus = NDS_OS_RequestSemaphore(sessionSem)) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1(
					  "acquireSessionSem: NDS_OS_RequestSemaphore returned status %d!",
					   osStatus);
		metaStatus = META_FAIL_RTOS;
	}

	return(metaStatus);
}
#endif

#ifdef META_PDL
/******************************************************************************
 *
 * releaseSessionSem -- release Session Semaphore
 *
 * This function releases the session semaphore.
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status otherwise
 *
 ******************************************************************************/
static META_STATUS releaseSessionSem(void)
{
	META_DEBUG_DEFINE_FUNC("releaseSessionSem");

	META_STATUS			metaStatus;
	int					osStatus;

	metaStatus = META_SUCCESS;

	if ((osStatus = NDS_OS_ReleaseSemaphore(sessionSem)) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1(
					  "releaseSessionSem: NDS_OS_ReleaseSemaphore returned status %d!",
					   osStatus);
		metaStatus = META_FAIL_RTOS;
	}

	return(metaStatus);
}
#endif

#ifdef META_PDL
/******************************************************************************
 *
 * notification function for  processing of the request is completed
 *
 * INPUTS
 *		sessionHandle				sessionHandle a handle identifying
 *									the session
 *		status						The status of the request
 *		requestType					The request type
 *		requestParamsLen			The length of pRequestParams
 *		pRequestParams				The request parameters
 *		additionalDescriptorsLen	The length of pAdditionalDescriptors
 *		pAdditionalDescriptors		Additional data
 *
 *
 ******************************************************************************/
static void fnControlFunctionNotify(
								META_SESSION		sessionHandle,
								META_STATUS		    status,
								META_USER_COOKIE	cookie, /* this is dummy cookie */
								META_REQUEST_TYPE	requestType,
								XULONG				requestParamsLen,
								void			   *pRequestParams,
								XULONG				additionalDescriptorsLen,
								XUCHAR			   *pAdditionalDescriptors)
{
	META_DEBUG_DEFINE_FUNC("fnControlFunctionNotify");

	META_STATUS						metaStatus;
	SRV_SESSION_DESC			   *pSessionDesc;

	META_PRINT_DEBUG_2(
				 "fnControlFunctionNotify sessionHandle=%lu, status=%d)",
				 sessionHandle,
				 status);

	metaStatus = getSessionDescBySession(sessionHandle, &pSessionDesc);

	if ((metaStatus == META_SUCCESS) && (pSessionDesc->fnControlNotify == NULL))
	{
    	META_PRINT_ERROR_1(
				"fnControlFunctionNotify: No notification function"
				" registered for session handle %lu!",
				sessionHandle);
		metaStatus = META_FAIL_NO_CALLBACK_REG;
	}

	if (metaStatus == META_SUCCESS)
	{
		(*(pSessionDesc->fnControlNotify))  (sessionHandle,
											status,
											pSessionDesc->cookie, /* real cookie */
											requestType,
											requestParamsLen,
											pRequestParams,
											additionalDescriptorsLen,
											pAdditionalDescriptors);
	}
}
#endif

/******************************************************************************
 *
 * getValueOfUtcAssign -- get the utc time data for a specified assignment handle
 *
 *
 * INPUTS
 *		playConHandle			Metadata Play Context for which to print status
 *		assignHandle			assignment handle
 *
 * OUTPUT
 *      pAssign_data             the data
 *      pAssign_data_len         the length of the data
 *      pAssignTime             the time of the assignment
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/
static META_STATUS getValueOfUtcAssign(META_CONTEXT				playConHandle,
									   META_ASSIGNMENT          assignHandle,
									   const char                    *pAssign_data,
									   XULONG                  *pAssign_data_len,
									   META_TIME               *pAssignTime)
{
	META_DEBUG_DEFINE_FUNC("getValueOfUtcAssign");

	META_STATUS					metaStatus;
	unsigned int				headLength;
	RECORD_TIME_DESC			recordTimeDesc;
	char						dataBuffer[RECSTART_DATA_MAX];
	XULONG					    dataLength;
	XUCHAR                      utcMsbBuffer[10];



	if( (metaStatus = MetaGetAssignValue	(playConHandle,
											 assignHandle,
											 sizeof(dataBuffer),
											 dataBuffer,
											 &dataLength)) != META_SUCCESS)
	{

		META_PRINT_FATAL_3( "getValueOfUtcAssign(con=0x%lx) failed to get the value for assignment = %lu, status = %d",
					  playConHandle,
					  assignHandle,
					  metaStatus);

		return(metaStatus);
	}

	/*
	  Now check that the Assignment contains an MSB header.
	 */
	if (dataLength < 1)
	{
		META_PRINT_FATAL_2(
			"getValueOfUtcAssign(con=0x%lx): data length = %lu!",
			playConHandle,
			dataLength);

		return(META_FAILURE);
	}
	headLength = dataBuffer[0];

	if (dataLength < ((XULONG)headLength + 1))
	{
		META_PRINT_FATAL_3(
			"getValueOfUtcAssign(con=0x%lx): dataLength = %lu, headLength = %u!",
			playConHandle,
			dataLength,
			headLength);
		return(META_FAILURE);
	}

	/*
	  Now convert the Assignment from MSB to a Record Time Descriptor.
	  resetting the dataType to be legacy, since this filed doesn't exit at legacy recording.
	  if it a fusion recording this filed will be overloaded during the conversion to struct
	 */
	recordTimeDesc.dataType = META_ANSI_TYPE_DATA_LEGACY;

	if ((metaStatus = MetaUtlMsbToStruct((XUCHAR *) &dataBuffer[headLength + 1],
										 (XUCHAR *) &dataBuffer[1],
										 headLength,
										 &recordTimeDesc,
										 RecTimeFieldDescs)) != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "getValueOfUtcAssign: Record Time Descriptor MSB error!");
		return(metaStatus);
	}

	if (recordTimeDesc.dataType == META_ANSI_TYPE_DATA_FUSION)
	{
		/*
		  set the fusion type UTC time data
		*/
		*pAssign_data_len = recordTimeDesc.timeData[0];
		memcpy((char*)pAssign_data, &recordTimeDesc.timeData[1], *pAssign_data_len);
	}
	else if (recordTimeDesc.dataType == META_ANSI_TYPE_DATA_LEGACY)
	{
		*pAssign_data_len = sizeof(recordTimeDesc.recordTimeAnsiSec);
		/* converting legacy data to MSB in order to receive the data in the same format (MSB) always (legacy and fusion) */
		metaStatus = MetaUtlIntToMsb(&recordTimeDesc.recordTimeAnsiSec,utcMsbBuffer,*pAssign_data_len);
		if(metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "MetaSrvGetUtcTimeByTime: MetaUtlIntToMsb failed!");
			return(metaStatus);
		}
		memcpy((char*)pAssign_data, utcMsbBuffer, (unsigned int)(*pAssign_data_len));

	}
	else
	{
		META_PRINT_FATAL_1(
					   "getValueOfUtcAssign: data type isn't nor FUSION"
					   " neither LEGACY !!! (data type = %d)!",
					   recordTimeDesc.dataType);
	}

	if(pAssignTime)
	{
		*pAssignTime = recordTimeDesc.timeOffsetMsec;
	}

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * regRecStartData -- registers a new Component for storage and notification of
 *	 Record Start Data.
 *
 *
 * INPUTS
 *		fnGetRecStartData		function to get Record Start Data for storage
 *		fnNotifyRecStartData	function to notify of Record Start Data
 *		idString				component ID string {SIZECONST(20)}
 *		stateToGetRecStartData	state(PREPARE/RUNNING) in which to call
 *								fnGetRecStartData
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/
META_STATUS regRecStartData			(META_FN_GET_RS_DATA		fnGetRecStartData,
									 META_FN_NOTIFY_RS_DATA		fnNotifyRecStartData,
									 META_FN_CLEANUP_RS_DATA	fnCleanupStartData,
									 const char				   *idString,
									 SRV_STATE					stateToGetRecStartData)
{
	META_DEBUG_DEFINE_FUNC("regRecStartData");

	RECSTART_DESC			   *pRecStart;

	if ((idString == NULL) ||
		(strlen(idString) >= RECSTART_ID_STRING_MAX))
	{
		META_PRINT_FATAL_1( "regRecStartData: Invalid idString %s!",
					  idString);
		return(META_FAIL_INVALID_NOTIFY_REG);
	}

	/*
	  Find an available Record Start Data Descriptor, returning error if none.
	 */
	if (numRecStartRegistered >= MAX_RECSTART_COMPS)
	{
		META_PRINT_FATAL_1( "regRecStartData: No available Record Start Data Descriptor for %s!",
					  idString);
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}
	pRecStart = &RecStartDescriptors[numRecStartRegistered++];

	/*
	  Save the Component's parameters in the Descriptor.
	 */
	pRecStart->fnGetRecStartData		= fnGetRecStartData;
	pRecStart->fnNotifyRecStartData		= fnNotifyRecStartData;
	pRecStart->fnCleanupStartData		= fnCleanupStartData;
	strcpy(pRecStart->idString, idString);
	pRecStart->stateToGetRecStartData	= stateToGetRecStartData;

	return(META_SUCCESS);
}


/******************** TEST FUNCTIONS ******************************************/

#ifndef META_NON_DEBUG
#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSrvPrintRecordStatus	(META_CONTEXT		masterConHandle,
								 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvPrintRecordStatus");

	META_STATUS					metaStatus;
	MASTER_CONTEXT_INFO			masterConInfo;

	META_PRINT_DEBUG_1( "%s", helloString);

	META_PRINT_DEBUG_2( "MetaSrvPrintRecordStatus: %u/%u registered for Record Start Data.",
				  numRecStartRegistered,
				  MAX_RECSTART_COMPS);

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	META_PRINT_DEBUG_2( "MetaSrvPrintRecordStatus M.con=0x%lx, P.con=0x%lx.",
				  masterConHandle,
				  masterConInfo.playConHandle);

	metaStatus = printPlayStatus(masterConInfo.playConHandle,	fullStat);

	return(metaStatus);
}
#endif
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaSrvPrintPlayStatus	(META_CONTEXT		playConHandle,
									 int			fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvPrintPlayStatus");

	META_STATUS					metaStatus;

	META_PRINT_DEBUG_1( "%s", helloString);

	META_PRINT_DEBUG_2( "MetaSrvPrintPlayStatus: %u/%u registered for Record Start Data.",
				  numRecStartRegistered,
				  MAX_RECSTART_COMPS);

	metaStatus = printPlayStatus(playConHandle,	fullStat);

	return(metaStatus);
}
#endif

#ifndef META_NON_DEBUG
/******************************************************************************
 *
 * printPlayStatus -- show status for a Metadata Playback Context
 *
 * This function is called, for test purposes, to show the status of the module.
 *
 * INPUTS
 *		playConHandle			Metadata Play Context
 *		fullStat				indicates how much status info to print
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/
static META_STATUS printPlayStatus	(META_CONTEXT	playConHandle,
							 int			fullStat)
{
	META_DEBUG_DEFINE_FUNC("printPlayStatus");

	META_STATUS					metaStatus;
	SRV_PLAY_CONTEXT		   *pPlayContext;
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);

	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	META_PRINT_DEBUG_2(
				   "P.con=0x%lx: Playback XConnection %lu.",
				   playConHandle,
				   pPlayContext->connectionHandle);

	if(pPlayContext->recordTimeDesc.dataType != META_ANSI_TYPE_DATA_UNDEF)
	{
		META_PRINT_DEBUG_1(
			"current recTimeDesc t=%s ",
			MetaUtlXi64ToHex(pPlayContext->recordTimeDesc.timeOffsetMsec,
							 hex64Buffer));

	}

	return(META_SUCCESS);
}
#endif

