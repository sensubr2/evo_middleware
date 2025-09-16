#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_prp.c"
#endif

/******************************************************************************\
  \Include files
\******************************************************************************/
#include <string.h>

#include "porting.h"
#include "mcm_common.h"
#include "systemobject.h"
#include "systemobject_mssi.h"
#include "system_exception.h"

#include "meta_mfs_int.h"
#include "meta_def_nds.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_dar.h"
#include "meta_ind.h"
#include "meta_rpl.h"
#include "meta_rpi.h"
#include "meta_prp.h"
#include "meta_prp_int.h"
#include "meta_sup.h"
#include "msm_indexer_int.h"
#include "meta_params.h"
#include "meta_mem.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_PRP_FILE_ID, "META_PRP");

#ifndef MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP
	#define MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP 0xffff
#endif

/******************** MODULE-LEVEL DATA ***************************************/


/*
  ASSUMPTION:
  XCONNECTION (which is XULONG, defined in xtvtypes.h)
  and MCM_MEDIACONN_HANDLE (uint32_t, defined in mcm_common.h) are the same type
*/

#define SET_STATE_CS(variable, newState) \
do \
{ \
	NDS_OS_Enter_Critical();\
	(variable) = (newState);\
	NDS_OS_Exit_Critical();\
} while(0)

typedef struct
{
	META_CONTEXT			contextHandle;
	MCM_MEDIACONN_HANDLE	connectionHandle;
	MCM_MEDIACONN_TYPE		mc_type;
	XBOOL                   inUse;
	META_CONTEXT_STATE		state;
	META_STATUS				status;
	XBOOL					bCallDevicemanKipul;
	XBOOL					bOpenCalled; /*at client playback of shared planner the open (MetaSupOpenPlay) done only at the prepare,
												so we need to know that this our situation*/
	SYSTEMLOCATOR_Handle	sourceLocator;
} FUSION_DESC;

/******************************************************************************\
  \Variables
\******************************************************************************
META_FN_RECORD_START_NOTIFY	g_fnRecordStartNotify;
META_FN_RECORD_STOP_NOTIFY  g_fnRecordStopNotify;
*/

/* MDI MEDIACONN client callback functions - inited to null */
static MSM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER ActivityResponseListener = NULL;
static MSM_DEVICEMAN_MSO_LISTENER  MsoListener = NULL;

static MDI_STREAMING_RESUMED_LISTENER  StreamingResumedListener = NULL;


static META_OS_SEMAPHORE	meta_prp_semaphore = NULL;
static FUSION_DESC			*FusionDesc;
static XULONG				*PMaxContexts;

static SYSINIT_RunLevelRequest currentRunLevelRequestState=SYSINIT_RunLevelRequestUndef;

/* active state return success even if MetaEnableRasp, but the status need to be saved in order to fail the PVR state  */
//static META_STATUS RaspStatus = META_FAILURE;

/******************************************************************************\
 local functions prototypes
\******************************************************************************/

static META_STATUS openPlay(
						FUSION_DESC				*pFusionDesc,
						XBOOL					*pbDeallocateDescriptor);

static META_STATUS waitAndHandleOpenStatNotify(
	FUSION_DESC 			*pFusionDesc,
	XBOOL					bDescriptorAllocated,
	XBOOL					bDeallocateDescriptor);

static void fnRecordErrorNotify	(META_CONTEXT			contextHandle,
								 META_ERROR_TYPE		errorType,
								 META_STATUS			errorStatus,
								 META_PACKET_NUM		packetNumber,
								 META_TIME				errorTime);

static void fnPlayErrorNotify	(META_CONTEXT			contextHandle,
								 META_ERROR_TYPE		errorType,
								 META_STATUS			errorStatus,
								 META_PACKET_NUM		packetNumber,
								 META_TIME				errorTime);

static void handleUnrecoverableError	(META_CONTEXT			contextHandle,
										META_STATUS			errorStatus);

static void raiseMssiObject	(MCM_MEDIACONN_HANDLE	mcmHandle,
							 SYSTEM_EXCEPTION_Type	sysException);


static void fnStateNotify	(META_CONTEXT			contextHandle,
							 XCONNECTION			connectionHandle,
							 META_CONTEXT_STATE		state,
							 META_PREPARE_ACTIVITY	activity,
							 META_STATUS			metaStatus,
							 META_ERROR_TYPE		errorType,
							 META_PACKET_NUM		packetNumber,
							 META_TIME				packetTime);

static META_STATUS handleOpenCloseNotify	(META_CONTEXT			contextHandle,
											 XCONNECTION			connectionHandle,
											 META_CONTEXT_STATE		state,
											 META_STATUS			metaStatus,
											 META_ERROR_TYPE		errorType,
											 META_PACKET_NUM		packetNumber,
											 META_TIME				packetTime);

static META_STATUS handleOtherStatesNotify	(META_CONTEXT			contextHandle,
											 XCONNECTION			connectionHandle,
											 META_CONTEXT_STATE		state,
											 META_PREPARE_ACTIVITY	activity,
											 META_STATUS			metaStatus,
											 META_ERROR_TYPE		errorType,
											 META_PACKET_NUM		packetNumber,
											 META_TIME				packetTime);

static META_STATUS setActivityTypeAndDevicemanActivity (
							META_CONTEXT_STATE				state,
							META_PREPARE_ACTIVITY			activity,
							MCM_MEDIACONN_ACTIVITY_TYPE	   *pActivity_type,
							MSM_DEVICEMAN_Activity		   *pDevicemanActivity);

static META_STATUS recordRunningNotify	(META_CONTEXT				masterConHandle);

static void recordCompletelyCloseNotify	(META_CONTEXT				masterConHandle);

static void playCompletelyCloseNotify	(META_CONTEXT				playConHandle);

static META_STATUS getDescriptorByConnection(MCM_MEDIACONN_HANDLE	h_media_connection,
											 FUSION_DESC		  **ppFusionDesc);

static META_STATUS getMcmHandleByMetaContext(META_CONTEXT			metaContext,
											 MCM_MEDIACONN_HANDLE	*pHMediaConnection);

static META_STATUS allocDescriptorByConnection(MCM_MEDIACONN_HANDLE	h_media_connection,
											   FUSION_DESC		  **ppFusionDesc);

static void deallocDescriptor(FUSION_DESC		  *pFusionDesc);

#ifndef META_NON_DEBUG
static const char *mcmMconTypeToString(MCM_MEDIACONN_TYPE   mcm_mcon_type);
#endif

static META_REC_RUNNING_NOTIFY_FUNCS	recRunningNotifyFuncs = {
																	recordRunningNotify
																};

/******************************************************************************\
  \Functions bodies
\******************************************************************************/

/******************************************************************************\
  \MDI internal functions
\******************************************************************************/

/******************************************************************************
 *
 * MetaRecordPlayInit -- Record/Play initialization
 *
 * This function is called at initialization time, to perform all necessary
 * initialization of this module.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRecordPlayInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaRecordPlayInit");

	META_STATUS		metaStatus;
	int				ndsOsStatus;

	metaStatus = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaParGetParameter returned status %d", metaStatus);

	/*	  Request memory block for FilesMasterContext and FilesPlayContext.	 */
	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(FUSION_DESC)));
	META_PRINT_DEBUG_2(	"sizeof(FUSION_DESC) = %lu, total requested: %lu", (unsigned long)sizeof(FUSION_DESC), (*PMaxContexts * sizeof(FUSION_DESC)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	/* Create semaphore for MDI_DEVICEMAN_Open and MDI_DEVICEMAN_Close */
	ndsOsStatus = NDS_OS_CreateSemaphore (&meta_prp_semaphore, 1);
	META_GO_SET_ERROR_1(ndsOsStatus == NDS_OS_STATUS_OK,metaStatus, META_FAIL_RTOS, "NDS_OS_CreateSemaphore returned status %d", ndsOsStatus);

META_EXIT_POINT:
	return(metaStatus);
}

/*===========================================================================*/
/** @brief	release resources at shut down
 *
 *
 *	 @return META_SUCCESS
 */
/*===========================================================================*/
META_STATUS MetaPrpShutdown(void)
{
	if (meta_prp_semaphore)
	{
		NDS_OS_DestroySemaphore(meta_prp_semaphore);
	}
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaRecordPlaySecondInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaRecordPlaySecondInit");

	META_STATUS 				metaStatus;
	int							i;
	FUSION_DESC	   				*pFusionDesc;

	/*	  Allocate and initialize the metaPdlProjDescs.	 */
	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(FUSION_DESC)), META_NULL_HANDLE, (void **) &FusionDesc);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	for(i = 0; i < (*PMaxContexts); i++)
	{
		pFusionDesc = &FusionDesc[i];

		pFusionDesc->contextHandle		= META_NULL_HANDLE;
		pFusionDesc->connectionHandle	= MCM_MEDIACONN_HANDLE_INVALID;
		pFusionDesc->inUse				= XFALSE;
		pFusionDesc->state				= META_STATE_INVALID;
		pFusionDesc->status 			= META_SUCCESS;
		pFusionDesc->bOpenCalled		= XFALSE;
	}

META_EXIT_POINT:
	return (metaStatus);
}

/******************************************************************************\
  \SYTEM INIT functions
\******************************************************************************/

/******************************************************************************
 *
 * MDI_RunLevelRequest -- The MDI's implementattion to system init
 *
 * This function is synchronous
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			MSM_STATUS_OK if successful, failure status otherwise
 *
 ******************************************************************************/

SYSTEM_STATUS MDI_RunLevelRequest(SYSINIT_RunLevelRequest newstate,
								  SYSINIT_ComponentHandle handle)
{
	META_DEBUG_DEFINE_FUNC("MDI_RunLevelRequest");

	SYSTEM_STATUS	systemStatus;

	systemStatus = MSM_STATUS_OK;

	META_PRINT_DEBUG_1( "state %u", newstate);

	/*
		If we are going to PVR state, then set control state to active
		If we have just left PVR state, then set control state to terminated.
	*/

	switch(newstate)
	{
	case SYSINIT_RunLevelRequestInitialise:
		currentRunLevelRequestState = SYSINIT_RunLevelRequestInitialise;
		break;
	case SYSINIT_RunLevelRequestPrepare:
		currentRunLevelRequestState = SYSINIT_RunLevelRequestPrepare;
		/*
			NOTE: This currently does not do anything since
			we use XDEBUG!!!!
		*/
		if (MetaInit(META_MESSAGE_DEBUG) != META_SUCCESS)
		{
			systemStatus = MSM_STATUS_NOT_OK;
		}
		/*
		  Register for notification of Record Running
		 */
		if ((MetaRegAppRecordRunningNotify(&recRunningNotifyFuncs)) != META_SUCCESS)
		{
			systemStatus = MSM_STATUS_NOT_OK;
		}

		break;
	case SYSINIT_RunLevelRequestActive:
#if 0
		RaspStatus = MetaEnableRasp();
		if (RaspStatus != META_SUCCESS)
		{
			/* not changing the systemStatus even if failing, will fail PVR if needed */
			META_PRINT_WARN_2("MetaEnableRasp failed, status %s [%u], ligitimate only for digibox", MetaUtlStatusToString(RaspStatus), RaspStatus);
		}
#endif
		if (MetaUtlSetControlState(META_CONTROL_ACTIVE) != META_SUCCESS)
		{
			systemStatus = MSM_STATUS_NOT_OK;
		}
		currentRunLevelRequestState = SYSINIT_RunLevelRequestActive;
		break;
	case SYSINIT_RunLevelRequestPVR:
		/*if (RaspStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_2("RaspStatus is status %s [%u], can't move to PVR state", MetaUtlStatusToString(RaspStatus), RaspStatus);
			systemStatus = MSM_STATUS_NOT_OK;
		}
		else*/
		{
			currentRunLevelRequestState = SYSINIT_RunLevelRequestPVR;
		}
		break;
	case SYSINIT_RunLevelRequestStandby:
		currentRunLevelRequestState = SYSINIT_RunLevelRequestStandby;
		break;
	case SYSINIT_RunLevelRequestShutdown:
		if (currentRunLevelRequestState == SYSINIT_RunLevelRequestPVR)
		{
			if (MetaUtlSetControlState(META_CONTROL_TERMINATED) != META_SUCCESS)
			{
				systemStatus = MSM_STATUS_NOT_OK;
			}
		}
		currentRunLevelRequestState = SYSINIT_RunLevelRequestShutdown;
		if (MetaShutdown() != META_SUCCESS)
		{
			systemStatus = MSM_STATUS_NOT_OK;
		}
		break;
	default:
		META_PRINT_FATAL_1( "wrong state state=%u",
					  newstate);
		break;
	}

	return(systemStatus);
}

/******************************************************************************\
  \MEDIACONN functions
\******************************************************************************/

/******************************************************************************
 *
 * MDI_DEVICEMAN_Open -- The MDI's implementattion to open
 *
 * This function is synchronous
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			MSM_STATUS_OK if successful, failure status otherwise
 *
 ******************************************************************************/

/*
  The variable NAME isn’t declare as constant because this function has
  a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MDI_DEVICEMAN_Open(
    MCM_MEDIACONN_HANDLE			h_media_connection,
    MCM_MEDIACONN_TYPE				mc_type,
    SYSTEMLOCATOR_Handle			source_locator,
	SYSTEMLOCATOR_Handle			destination_locator/*,
	MSM_PARAMS_BAG_CONN_PARAMS_BAG  *param_bag*/)
{
	META_DEBUG_DEFINE_FUNC("MDI_DEVICEMAN_Open");

	META_STATUS				metaStatus;
	META_STATUS				tempMetaStatus;
	SYSTEM_STATUS			systemStatus;
	META_CONTEXT			contextHandle;
	FUSION_DESC			   *pFusionDesc;
	META_PACKET_NUM			initialPkt;
	META_MFS_FILE_PATH		dirPath;
	META_MFS_FILE_NAME		name;
	META_URL				dest_url;
	XBOOL					bDescriptorAllocated;
	XBOOL					bDeallocateDescriptor;
	META_ACTION_TYPE		actionType;

	metaStatus				= META_SUCCESS;
	systemStatus			= MSM_STATUS_OK;
	bDescriptorAllocated	= XFALSE;
	bDeallocateDescriptor	= XFALSE;
	pFusionDesc				= NULL;
	memset(name, 0, sizeof(name));

	META_PRINT_DEBUG_3( "hMC=0x%x type %s (0x%x) ",
				  	h_media_connection,
			    	mcmMconTypeToString(mc_type),
			    	mc_type);

    if(mc_type == MCM_MEDIACONN_TYPE_PLAY_TO_HTTP)
    {
        mc_type = MCM_MEDIACONN_TYPE_PLAYBACK;
        META_PRINT_DEBUG_0( "PLAY_TO_HTTP is considered as local playback");
    }

    if(mc_type == MCM_MEDIACONN_TYPE_IPTV_RECORDING)
    {
        mc_type = MCM_MEDIACONN_TYPE_RECORDING;
        META_PRINT_DEBUG_0( "IPTV_RECORDING is considered as regular recording");
    }
    if(mc_type == MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP)
    {
   		mc_type = MCM_MEDIACONN_TYPE_PLAYBACK;
  		META_PRINT_DEBUG_0( "TRANSCODE_TO_HTTP is considered as local playback");
    }
	switch (mc_type)
    {
	case MCM_MEDIACONN_TYPE_RECORDING:
		metaStatus = MetaMfsGetDirPathByLocator(destination_locator,
												dirPath,
												name);
		break;
	case MCM_MEDIACONN_TYPE_PLAYBACK:
	case MCM_MEDIACONN_TYPE_SUBSTITUTION:
		metaStatus = MetaMfsGetDirPathByLocator(source_locator,
												dirPath,
												name);
		strcpy(dest_url, "localhost");
		break;
	case MCM_MEDIACONN_TYPE_BDL_RECORDING:
	case MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP:
	case MCM_MEDIACONN_TYPE_LIVE_TO_HTTP:
	case MCM_MEDIACONN_TYPE_IPTV_LIVE:
		break;
	default:
		META_PRINT_DEBUG_1( "type %u is not record or playback",
					  mc_type);
		break;
	}

	if (metaStatus == META_SUCCESS)
	{
		if (NDS_OS_RequestSemaphore(meta_prp_semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_0( "failed to acquire semaphore");
			metaStatus = META_FAIL_RTOS;
		}
		else
		{
			/*
			  Allocates a descriptor for the new context.
			*/
			metaStatus = allocDescriptorByConnection(h_media_connection, &pFusionDesc);

			if (metaStatus == META_SUCCESS)
			{
				bDescriptorAllocated				= XTRUE;
				pFusionDesc->mc_type				= mc_type;
				pFusionDesc->bCallDevicemanKipul	= XFALSE;
				pFusionDesc->sourceLocator			= source_locator;
				/*
				  We are assuming that the callback function is always called even
				  if MetaSupOpenRecord/MetaSupOpenPlay returned an error.
				 */
#if 0
				if	(	(mc_type == MCM_MEDIACONN_TYPE_RECORDING)
					||	(mc_type == MCM_MEDIACONN_TYPE_BDL_RECORDING)
					||	(mc_type == MCM_MEDIACONN_TYPE_LIVE_TO_HTTP)
					||	(mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE))
				{
					/*
						In append, there is padding of null packets, but we don't know
						how many until the prepare state when mediastreamer calls
						MetaMstSetNumberOfAddedPackets.  So for now, pass max_packet_num
						because we don't want the Truncate in MetaSupOpenRecord to
						remove the last time-based index in the original recording
						since we need this for extrapolation.
					*/
					if (	(	(param_bag->params_bit_mask & MSM_PARAMS_BAG_CONN_PARAM_TYPE_RECORD_OPEN_TYPE)
							  == MSM_PARAMS_BAG_CONN_PARAM_TYPE_RECORD_OPEN_TYPE
							)
						 &&	(param_bag->record_open_type == MSM_PARAMS_BAG_RECORD_OPEN_TYPE_APPEND)
					   )
					{
						MetaUtlSetInvalidUI64(&initialPkt);
					}
					else
					{
						XI64SetLong(&initialPkt,0,0U);
					}

					if	(mc_type == MCM_MEDIACONN_TYPE_RECORDING)
					{
						actionType = META_ACTION_TYPE_RECORD;
					}
 					else if (mc_type == MCM_MEDIACONN_TYPE_BDL_RECORDING)
 					{
						actionType = META_ACTION_TYPE_BDL;
					}
					else if	(	(mc_type == MCM_MEDIACONN_TYPE_LIVE_TO_HTTP)
							||	(mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE))
					{
						actionType = META_ACTION_TYPE_LIVE_TO_HTTP;
					}
					else
					{
						actionType = META_ACTION_TYPE_UNDEF;
						metaStatus = META_FAILURE;
						META_PRINT_ERROR_2( "hMC=0x%x unexpected type 0x%x",
										  h_media_connection,
										  mc_type);
					}

					/*
						NOTE: If there is a synchronous failure from MetaSupOpenRecord,
						it is assumed that it has done its own kipul before returning
						and that the asynchronous notification will be of success!
					*/
					/*
					  The casting from pointer to unsigned long is legitimate,
					  because we assume that our OS is 32 bit.
					*/
					/*lint -save -e923 */
					metaStatus = MetaSupOpenRecord	((XCONNECTION*)&h_media_connection,
													 (META_FILE_DIR)dirPath,
													 initialPkt,
													 NULL,
													 recordCompletelyCloseNotify,
													 fnRecordErrorNotify,
													 fnStateNotify,
													 actionType,
													 &contextHandle);
					/*lint +e923 */

					if (metaStatus == META_SUCCESS)
					{
						META_PRINT_WARN_2(
							"Milestone : MDI con=0x%lx for hMC=0x%x",
							contextHandle,
							h_media_connection);
						pFusionDesc->contextHandle = contextHandle;

						if (META_ARE_FILES_USED_IN_REC(actionType))
						{
							metaStatus = MSMIndexerOpenRecord(contextHandle,
														   h_media_connection);
						}

						if (metaStatus != META_SUCCESS)
						{
							META_PRINT_ERROR_2(
										"call to MSMIndexerOpenRecord failed hMC=0x%x status=%d",
										h_media_connection,
										metaStatus);
							pFusionDesc->bCallDevicemanKipul = XTRUE;
						}

					}
					else
					{
						META_PRINT_ERROR_3("MetaSupOpenRecord failed hMC=0x%x, dir=%s status = %d",
											 h_media_connection,
											 dirPath,
											 metaStatus);
						bDeallocateDescriptor = XTRUE;
						/*
							Note: Do not release semaphore here because once MetaSupOpenRecord is
							called, it will generate the callback (even on failure), which in turn
							will release the semaphore
						*/
					}

					if	(	(metaStatus == META_SUCCESS)
						&&	(META_ARE_FILES_USED_IN_REC(actionType))
						)
					{
						metaStatus = MetaMfsOpenRecord (contextHandle,
														h_media_connection,
														name);

						if (metaStatus != META_SUCCESS)
						{
							META_PRINT_ERROR_3(
								"call to MetaMfsOpenRecord "
								"failed status=%d (context Handle [0x%lx], name [%s]",
								metaStatus,
								contextHandle,
								name);
							pFusionDesc->bCallDevicemanKipul = XTRUE;
						}
					}
				}
				else
#endif
                    if  (   (mc_type == MCM_MEDIACONN_TYPE_PLAYBACK)
						||	(mc_type == MCM_MEDIACONN_TYPE_SUBSTITUTION))
				{
					metaStatus = openPlay(pFusionDesc, &bDeallocateDescriptor);
				}
				/* Nothing to do with this type, fnStateNotify is not called */
				/* this is the case for playback on client at shared planner (MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP) */
				else
				{
					pFusionDesc->status = META_SUCCESS;
					if (NDS_OS_ReleaseSemaphore(meta_prp_semaphore) != NDS_OS_STATUS_OK)
					{
						META_PRINT_FATAL_0( "failed to release semaphore");
						metaStatus = META_FAIL_RTOS;
					}
				}

				tempMetaStatus = waitAndHandleOpenStatNotify(pFusionDesc, bDescriptorAllocated, bDeallocateDescriptor);

				if (tempMetaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_2("waitAndHandleOpenStatNotify failed MDI con=0x%lx for hMC=0x%x",
								contextHandle,
								h_media_connection);

					if (metaStatus == META_SUCCESS)
					{
						metaStatus = tempMetaStatus;
					}
				}
			}
			else
			{
				META_PRINT_ERROR_5("allocDescriptorByConnection failed hMC=0x%x, type=%s, srcLocator=0x%x, "
									"destLocator=0x%x, status = %d",
									 h_media_connection,
									 mcmMconTypeToString(mc_type),
									 source_locator,
									 destination_locator,
									 metaStatus);

				/*
					Note that if we got here, MetaSupOpenRecord was not called,
					so it will not call the callback, and thus the semaphore will
					not be released.
					Release the semaphore here.
				*/
				if (NDS_OS_ReleaseSemaphore(meta_prp_semaphore) != NDS_OS_STATUS_OK)
				{
					META_PRINT_FATAL_0( "failed to release semaphore");
					metaStatus = META_FAIL_RTOS;
				}
			}
		}
	}
	else
	{
		META_PRINT_ERROR_5("MetaMfsGetDirPathByLocator failed hMC=0x%x, type=%s, srcLocator=0x%x, "
							"destLocator=0x%x, status = %d",
							 h_media_connection,
                             mcmMconTypeToString(mc_type),
							 source_locator,
							 destination_locator,
							 metaStatus);
	}


	if (metaStatus != META_SUCCESS)
	{
		systemStatus = MSM_STATUS_NOT_OK;
	}

	return(systemStatus);
}
/*lint +e818 */

/******************************************************************************
 *
 * MDI_DEVICEMAN_Prepare -- The MDI's implementattion to prepare
 *
 * This function is asynchronous
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			MSM_STATUS_OK if successful, failure status otherwise
 *
 ******************************************************************************/

/*
  The variable  NAME isn’t declare as constant because this function has
  a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MDI_DEVICEMAN_Prepare(
    MCM_MEDIACONN_HANDLE			h_media_connection,
    MSM_DEVICEMAN_Activity			activity/*,
	MSM_PARAMS_BAG_CONN_PARAMS_BAG *param_bag*/)
{
	META_DEBUG_DEFINE_FUNC("MDI_DEVICEMAN_Prepare");

	META_STATUS			metaStatus;
	SYSTEM_STATUS		systemStatus;
	FUSION_DESC		   *pFusionDesc;
	META_CONTEXT_STATE	stateBeforePrepare;
	XBOOL				bDeallocateDescriptor;

	metaStatus			= META_SUCCESS;
	systemStatus		= MSM_STATUS_OK;
	stateBeforePrepare	= META_STATE_INVALID;
	bDeallocateDescriptor = XFALSE;

	META_PRINT_DEBUG_3( "hMC=0x%x activity %s(%u)",
				  h_media_connection,
				  (activity == MSM_MC_ACT_OPEN_INDEX_FILES)?"MSM_MC_ACT_OPEN_INDEX_FILES":
				  ((activity == MSM_MC_ACT_OPEN_CONFIGURE_RASP)?"MSM_MC_ACT_OPEN_CONFIGURE_RASP":""),
				  activity);

	switch(activity)
	{
	case MSM_MC_ACT_OPEN_INDEX_FILES:
		metaStatus = getDescriptorByConnection(h_media_connection, &pFusionDesc);

		if (metaStatus == META_SUCCESS)
		{
#if 0
			if	(	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_RECORDING)
				||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_BDL_RECORDING)
				||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_LIVE_TO_HTTP)
				||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE))
			{
                /*
					Calls for this activity only for append.
                   			This is relevant for meta_ind and meta_var only
			    */
				if (	(	(param_bag->params_bit_mask & MSM_PARAMS_BAG_CONN_PARAM_TYPE_RECORD_OPEN_TYPE)
						      == MSM_PARAMS_BAG_CONN_PARAM_TYPE_RECORD_OPEN_TYPE)
					 &&	(   (param_bag->record_open_type == MSM_PARAMS_BAG_RECORD_OPEN_TYPE_APPEND)
                         || (param_bag->record_open_type == MSM_PARAMS_BAG_RECORD_OPEN_TYPE_AFTER_EXCEPTION))
                   )
				{
					META_PRINT_DEBUG_3( "(hMC=0x%x): calls meta_sup with META_PREPARE_ACTIVITY_OPEN_INDEX_FILES (paramBitMask=%d, recordOpenType=%d)",
					  h_media_connection,
                      param_bag->params_bit_mask,
                      param_bag->record_open_type);

					SET_STATE_CS(pFusionDesc->state, META_STATE_PREPARE);

					META_PRINT_DEBUG_2(
						"pFusionDesc->state was changed to %s(%u)",
						MetaUtlStateToString(pFusionDesc->state),
						pFusionDesc->state);

					metaStatus = MetaSupAsyncPrepareRecord(pFusionDesc->contextHandle, META_PREPARE_ACTIVITY_OPEN_INDEX_FILES);

					/*
						If the call to MetaSupAsyncPrepareRecord was not
						successful, it means the task didn't get the
						message and will not generate callbacks.
						Thus we must generate the callback here.
					*/


					if (metaStatus != META_SUCCESS)
					{
						META_PRINT_ERROR_3("MetaSupAsyncPrepareRecord for hMC=0x%x con = 0x%lx FAILED, status = %d",
											h_media_connection,
											pFusionDesc->contextHandle,
											metaStatus);
						SET_STATE_CS(pFusionDesc->state, META_STATE_OPEN);
						META_PRINT_DEBUG_2(
							"pFusionDesc->state was changed to %s(%u)",
							MetaUtlStateToString(pFusionDesc->state),
							pFusionDesc->state);
						systemStatus = MSM_STATUS_NOT_OK;
						ActivityResponseListener(h_media_connection,
												 MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
												 activity,
												 systemStatus);
					}
				}
				/* Nothing to do so return immediately */
				else
				{
					/*
						no need for CS because MetaSupAsyncPrepareRecord
						was NOT called
					*/
					SET_STATE_CS(pFusionDesc->state, META_STATE_PREPARE_FINISHED);
					META_PRINT_DEBUG_2(
						"pFusionDesc->state was changed to %s(%u)",
						MetaUtlStateToString(pFusionDesc->state),
						pFusionDesc->state);

					ActivityResponseListener(
						h_media_connection,
						MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
						activity,
						systemStatus);
				}
			}
			else
#endif
                if (    (pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_PLAYBACK)
					||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_SUBSTITUTION)
					||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP)
					)
			{
				if (	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP)
					&&	(pFusionDesc->bOpenCalled == XFALSE))
				{
					bDeallocateDescriptor = XFALSE;
					metaStatus = openPlay(pFusionDesc, &bDeallocateDescriptor);

					metaStatus = waitAndHandleOpenStatNotify(pFusionDesc, XTRUE, bDeallocateDescriptor);
				}

				if (metaStatus == META_SUCCESS)
				{

					SET_STATE_CS(pFusionDesc->state, META_STATE_PREPARE);
					META_PRINT_DEBUG_2(
						"pFusionDesc->state was changed to %s(%u)",
						MetaUtlStateToString(pFusionDesc->state),
						pFusionDesc->state);
					/*
					  Currently this activity is done in the open stage but this is
					  the only activity in playback so we call MetaSupPreparePlayback.
					*/
					metaStatus = MetaSupAsyncPreparePlayback(pFusionDesc->contextHandle, META_PREPARE_ACTIVITY_OPEN_INDEX_FILES);
	 				/*
						If the call to MetaSupAsyncPreparePlayback was not successful, it means
						the task didn't get the message and will not generate callbacks.  Thus we must
						generate the callback here.
					*/
				}

				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_3("MetaSupAsyncPreparePlayback for hMC=0x%x con = 0x%lx FAILED, status = %d",
										h_media_connection,
										pFusionDesc->contextHandle,
										metaStatus);
					SET_STATE_CS(pFusionDesc->state, META_STATE_OPEN);
					META_PRINT_DEBUG_2(
						"pFusionDesc->state was changed to %s(%u)",
						MetaUtlStateToString(pFusionDesc->state),
						pFusionDesc->state);

					systemStatus = MSM_STATUS_NOT_OK;
					ActivityResponseListener(h_media_connection,
											 MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
											 activity,
											 systemStatus);

				}
			}
			else
			{
				META_PRINT_FATAL_2( "unsupported activity %u for this type %u",
							  activity,
							  pFusionDesc->mc_type);

			}
		}
		else
		{
			META_PRINT_ERROR_2("getDescriptorByConnection for hMC=0x%x FAILED, status = %d",
								h_media_connection,
								metaStatus);
			/* couldn't get descriptor, notify of error */
			ActivityResponseListener(h_media_connection,
									 MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
									 activity,
									 MSM_STATUS_NOT_OK);
		}

		if (metaStatus != META_SUCCESS)
		{
			systemStatus = MSM_STATUS_NOT_OK;
		}

		break;
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
		metaStatus = getDescriptorByConnection(h_media_connection, &pFusionDesc);

		if (metaStatus == META_SUCCESS)
		{
			/* This activity is only done in record */
			if	(	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_RECORDING)
				||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_BDL_RECORDING)
				||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_LIVE_TO_HTTP)
				||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE))
			{
				NDS_OS_Enter_Critical();
				stateBeforePrepare = pFusionDesc->state;
				pFusionDesc->state = META_STATE_PREPARE;
				NDS_OS_Exit_Critical();
				META_PRINT_DEBUG_2(
					"pFusionDesc->state was changed to %s(%u)",
					MetaUtlStateToString(pFusionDesc->state),
					pFusionDesc->state);

				metaStatus = MetaSupAsyncPrepareRecord(pFusionDesc->contextHandle, META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP);
 				/*
					If the call to MetaSupAsyncPrepareRecord was not successful, it means
					the task didn't get the message and will not generate callbacks.  Thus we must
					generate the callback here.
				*/

				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_3("MetaSupAsyncPrepareRecord for hMC=0x%x con = 0x%lx FAILED, status = %d",
										h_media_connection,
										pFusionDesc->contextHandle,
										metaStatus);
					SET_STATE_CS(pFusionDesc->state, stateBeforePrepare);
					META_PRINT_DEBUG_2(
						"pFusionDesc->state was changed to %s(%u)",
						MetaUtlStateToString(pFusionDesc->state),
						pFusionDesc->state);

					systemStatus = MSM_STATUS_NOT_OK;
					ActivityResponseListener(h_media_connection,
											 MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
											 activity,
											 systemStatus);

				}
			}
			else
			{
				META_PRINT_FATAL_2( "unsupported activity %u for this type %u",
							  activity,
							  pFusionDesc->mc_type);
			}
		}
		else
		{
			META_PRINT_ERROR_2("getDescriptorByConnection for hMC=0x%x FAILED, status = %d",
								h_media_connection,
								metaStatus);
			/* couldn't get descriptor, notify of error */
			ActivityResponseListener(h_media_connection,
									 MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
									 activity,
									 MSM_STATUS_NOT_OK);
		}
		if (metaStatus != META_SUCCESS)
		{
			systemStatus = MSM_STATUS_NOT_OK;
		}
		break;
	default:
		META_PRINT_FATAL_1( "unsupported activity %u",
					  activity);
		ActivityResponseListener(h_media_connection,
								 MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
								 activity,
								 MSM_STATUS_NOT_OK);
		systemStatus = MSM_STATUS_NOT_OK;
		break;
	}

	return(systemStatus);
}
/*lint +e818 */

/******************************************************************************
 *
 * MDI_DEVICEMAN_Run -- The MDI's implementattion to run
 *
 * This function is asynchronous
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			MSM_STATUS_OK if successful, failure status otherwise
 *
 ******************************************************************************/

/*
  The variable NAME isn’t declare as constant because this function has
  a prototype that may not be changed
*/
/*lint -save -e818 */
SYSTEM_STATUS MDI_DEVICEMAN_Run(MCM_MEDIACONN_HANDLE			h_media_connection,
								MSM_PARAMS_BAG_CONN_PARAMS_BAG *param_bag)
{
	META_DEBUG_DEFINE_FUNC("MDI_DEVICEMAN_Run");

	META_STATUS		metaStatus;
	SYSTEM_STATUS	systemStatus;
	FUSION_DESC	   *pFusionDesc;

	metaStatus		= META_SUCCESS;
	systemStatus	= MSM_STATUS_OK;

	META_PRINT_DEBUG_1( "hMC=0x%x", h_media_connection);

	metaStatus = getDescriptorByConnection(h_media_connection, &pFusionDesc);

	if (metaStatus == META_SUCCESS)
	{
		if	(	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_RECORDING)
			||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_BDL_RECORDING)
			||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_LIVE_TO_HTTP)
			||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE))
		{
			SET_STATE_CS(pFusionDesc->state, META_STATE_RUN);
			META_PRINT_DEBUG_2(
				"pFusionDesc->state was changed to %s(%u)",
				MetaUtlStateToString(pFusionDesc->state),
				pFusionDesc->state);

			metaStatus = MetaSupAsyncRunRecord(pFusionDesc->contextHandle);
 			/*
				If the call to MetaSupAsyncRunRecord was not successful, it means
				the task didn't get the message and will not generate callbacks.  Thus we must
				generate the callback here.
			*/


			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_3("MetaSupAsyncRunRecord for hMC=0x%x con = 0x%lx FAILED, status = %d",
									h_media_connection,
									pFusionDesc->contextHandle,
									metaStatus);
				SET_STATE_CS(pFusionDesc->state, META_STATE_PREPARE_FINISHED);
				META_PRINT_DEBUG_2(
					"pFusionDesc->state was changed to %s(%u)",
					MetaUtlStateToString(pFusionDesc->state),
					pFusionDesc->state);

				systemStatus = MSM_STATUS_NOT_OK;
				ActivityResponseListener(h_media_connection,
										 MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
										 MSM_MC_ACT_UNDEF,
										 systemStatus);

			}
		}
		else if (	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_PLAYBACK)
				||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_SUBSTITUTION)
				||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP))
		{
			SET_STATE_CS(pFusionDesc->state, META_STATE_RUN);
			META_PRINT_DEBUG_2(
				"pFusionDesc->state was changed to %s(%u)",
				MetaUtlStateToString(pFusionDesc->state),
				pFusionDesc->state);

			metaStatus = MetaSupAsyncRunPlayback(pFusionDesc->contextHandle);
 			/*
				If the call to MetaSupAsyncRunPlayback was not successful, it means
				the task didn't get the message and will not generate callbacks.  Thus we must
				generate the callback here.
			*/
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_3("MetaSupAsyncRunPlayback for hMC=0x%x con = 0x%lx FAILED, status = %d",
									h_media_connection,
									pFusionDesc->contextHandle,
									metaStatus);
				SET_STATE_CS(pFusionDesc->state, META_STATE_PREPARE_FINISHED);
				META_PRINT_DEBUG_2(
					"pFusionDesc->state was changed to %s(%u)",
					MetaUtlStateToString(pFusionDesc->state),
					pFusionDesc->state);

				systemStatus = MSM_STATUS_NOT_OK;
				ActivityResponseListener(h_media_connection,
										 MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
										 MSM_MC_ACT_UNDEF,
										 systemStatus);

			}
		}
		else
		{
			/* if the type is not record or play, there is nothing to do */
			ActivityResponseListener(h_media_connection,
									 MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
									 MSM_MC_ACT_UNDEF,
									 MSM_STATUS_OK);
		}
	}
	else
	{
		META_PRINT_ERROR_2("getDescriptorByConnection for hMC=0x%x FAILED, status = %d",
							h_media_connection,
							metaStatus);
		/* couldn't get descriptor, notify of error */
		ActivityResponseListener(h_media_connection,
								 MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
								 MSM_MC_ACT_UNDEF,
								 MSM_STATUS_NOT_OK);
	}
	if (metaStatus != META_SUCCESS)
	{
		systemStatus = MSM_STATUS_NOT_OK;
	}
	return(systemStatus);
}
/*lint +e818 */


/******************************************************************************
 *
 * MDI_DEVICEMAN_Stop -- The MDI's implementattion to stop
 *
 * This function is asynchronous
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			MSM_STATUS_OK if successful, failure status otherwise
 *
 ******************************************************************************/

SYSTEM_STATUS MDI_DEVICEMAN_Stop(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
	META_DEBUG_DEFINE_FUNC("MDI_DEVICEMAN_Stop");

	META_STATUS		metaStatus;
	SYSTEM_STATUS	systemStatus;
	FUSION_DESC	   *pFusionDesc;
	XBOOL			bNeedToWait;

	metaStatus		= META_SUCCESS;
	systemStatus	= MSM_STATUS_OK;
	bNeedToWait		= XFALSE;

	META_PRINT_DEBUG_1( "hMC=0x%x", h_media_connection);

	metaStatus = getDescriptorByConnection(h_media_connection, &pFusionDesc);
	if (metaStatus == META_SUCCESS)
	{
		/*
			We must use CS because handleOtherStatesNotify
			(fnStateNotify, callback from meta_sup) can also change
			pFusionDesc->state
		*/
		NDS_OS_Enter_Critical();
		if (pFusionDesc->state == META_STATE_RUN)
		{
			pFusionDesc->state = META_STATE_RUN_STOP_WAITING;
			bNeedToWait = XTRUE;
		}
		NDS_OS_Exit_Critical();

		if (bNeedToWait == XTRUE)
		{
			META_PRINT_DEBUG_2(
			"stop was called BEFORE "
			"run is finished. Stop is waiting.. "
			"pFusionDesc->state was changed to %s(%u)",
			MetaUtlStateToString(pFusionDesc->state),
			pFusionDesc->state);
		}

		if (bNeedToWait == XFALSE)
		{
			if	(	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_RECORDING)
				||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_BDL_RECORDING)
				||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_LIVE_TO_HTTP)
				||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE))
			{
				pFusionDesc->state = META_STATE_STOP;
				META_PRINT_DEBUG_2(
					"pFusionDesc->state was changed to %s(%u)",
					MetaUtlStateToString(pFusionDesc->state),
					pFusionDesc->state);

				metaStatus = MetaSupAsyncStopRecord(pFusionDesc->contextHandle);
 				/*
					If the call to MetaSupAsyncStopRecord was not successful, it means
					the task didn't get the message and will not generate callbacks.  Thus we must
					generate the callback here.
				*/

				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_3("MetaSupAsyncStopRecord for hMC=0x%x con = 0x%lx FAILED, status = %d",
										h_media_connection,
										pFusionDesc->contextHandle,
										metaStatus);
					pFusionDesc->state = META_STATE_RUN_FINISHED;
					META_PRINT_DEBUG_2(
						"pFusionDesc->state was changed to %s(%u)",
						MetaUtlStateToString(pFusionDesc->state),
						pFusionDesc->state);

					systemStatus = MSM_STATUS_NOT_OK;
					ActivityResponseListener(h_media_connection,
											 MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
											 MSM_MC_ACT_UNDEF,
											 systemStatus);

				}
			}
			else if	(	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_PLAYBACK)
					||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_SUBSTITUTION)
					||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP))

			{
				pFusionDesc->state = META_STATE_STOP;
				META_PRINT_DEBUG_2(
					"pFusionDesc->state was changed to %s(%u)",
					MetaUtlStateToString(pFusionDesc->state),
					pFusionDesc->state);

				metaStatus = MetaSupAsyncStopPlayback(pFusionDesc->contextHandle);
 				/*
					If the call to MetaSupAsyncStopPlayback was not successful, it means
					the task didn't get the message and will not generate callbacks.  Thus we must
					generate the callback here.
				*/

				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_3("MetaSupAsyncStopPlayback for hMC=0x%x con = 0x%lx FAILED, status = %d",
										h_media_connection,
										pFusionDesc->contextHandle,
										metaStatus);
					pFusionDesc->state = META_STATE_RUN_FINISHED;
					META_PRINT_DEBUG_2(
						"pFusionDesc->state was changed to %s(%u)",
						MetaUtlStateToString(pFusionDesc->state),
						pFusionDesc->state);

					systemStatus = MSM_STATUS_NOT_OK;
					ActivityResponseListener(h_media_connection,
											 MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
											 MSM_MC_ACT_UNDEF,
											 systemStatus);

				}
			}
			else
			{
				/* if the type is not record or play, there is nothing to do */

				/*
					No need to use CS because meta_sup was not called and no any
					other action will be called.
				*/
				pFusionDesc->state = META_STATE_STOP;
				META_PRINT_DEBUG_2(
					"pFusionDesc->state was changed to %s(%u)",
					MetaUtlStateToString(pFusionDesc->state),
					pFusionDesc->state);

				ActivityResponseListener(h_media_connection,
										 MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
										 MSM_MC_ACT_UNDEF,
										 MSM_STATUS_OK);
			}
		}
	}
	else
	{
		META_PRINT_ERROR_2("getDescriptorByConnection for hMC=0x%x FAILED, status = %d",
							h_media_connection,
							metaStatus);
		/* couldn't get descriptor, notify of error */
		ActivityResponseListener(h_media_connection,
								 MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
								 MSM_MC_ACT_UNDEF,
								 MSM_STATUS_NOT_OK);
	}
	if (metaStatus != META_SUCCESS)
	{
		systemStatus = MSM_STATUS_NOT_OK;
	}
	return(systemStatus);
}

/******************************************************************************
 *
 * MDI_DEVICEMAN_Free -- The MDI's implementattion to free
 *
 * This function is asynchronous
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			MSM_STATUS_OK if successful, failure status otherwise
 *
 ******************************************************************************/

SYSTEM_STATUS MDI_DEVICEMAN_Free(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity)
{
	META_DEBUG_DEFINE_FUNC("MDI_DEVICEMAN_Free");

	META_STATUS			metaStatus;
	SYSTEM_STATUS		systemStatus;
	FUSION_DESC		   *pFusionDesc;
	XBOOL				bNeedToWait;
	META_CONTEXT_STATE	stateBeforeFree;

	metaStatus		= META_SUCCESS;
	systemStatus	= MSM_STATUS_OK;
	bNeedToWait		= XFALSE;
	stateBeforeFree = META_STATE_INVALID;

	META_PRINT_DEBUG_3( "hMC=0x%x activity %s(%u) ",
				  h_media_connection,
				  (activity == MSM_MC_ACT_OPEN_INDEX_FILES)?"MSM_MC_ACT_OPEN_INDEX_FILES":
				  ((activity == MSM_MC_ACT_OPEN_CONFIGURE_RASP)?"MSM_MC_ACT_OPEN_CONFIGURE_RASP":""),
				  activity);

	metaStatus = getDescriptorByConnection(h_media_connection, &pFusionDesc);
	if (metaStatus == META_SUCCESS)
	{
		/*
			We must use CS because handleOtherStatesNotify
			(fnStateNotify, callback from meta_sup) can also change
			pFusionDesc->state
		*/
		NDS_OS_Enter_Critical();
		if (pFusionDesc->state == META_STATE_PREPARE)
		{
			pFusionDesc->state = META_STATE_PREPARE_FREE_WAITING;
			bNeedToWait = XTRUE;
		}
		NDS_OS_Exit_Critical();

		if (bNeedToWait == XTRUE)
		{
			META_PRINT_DEBUG_2(
					"free was called BEFORE "
					"prepare is finished. Free is waiting.. "
					"pFusionDesc->state was changed to %s(%u)",
					MetaUtlStateToString(pFusionDesc->state),
					pFusionDesc->state);
		}

		if (bNeedToWait == XFALSE)
		{
			switch(activity)
			{
			case MSM_MC_ACT_OPEN_INDEX_FILES:
				if (metaStatus == META_SUCCESS)
				{
					if	(	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_RECORDING)
						||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_BDL_RECORDING)
						||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_LIVE_TO_HTTP)
						||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE))
					{
						stateBeforeFree = pFusionDesc->state;
						pFusionDesc->state = META_STATE_FREE;
						META_PRINT_DEBUG_2(
							"pFusionDesc->state was changed to %s(%u)",
							MetaUtlStateToString(pFusionDesc->state),
							pFusionDesc->state);

						metaStatus = MetaSupAsyncFreeRecord	(pFusionDesc->contextHandle,
															META_PREPARE_ACTIVITY_OPEN_INDEX_FILES);

						/*
							If the call to MetaSupAsyncFreeRecord was not
							successful, it means the task didn't get the
							message and will not generate callbacks.
							Thus we must generate the callback here.
						*/

						if (metaStatus != META_SUCCESS)
						{
							META_PRINT_ERROR_3("MetaSupAsyncFreeRecord for hMC=0x%x con = 0x%lx FAILED, status = %d",
												h_media_connection,
												pFusionDesc->contextHandle,
												metaStatus);
							pFusionDesc->state = stateBeforeFree;
							META_PRINT_DEBUG_2(
								"pFusionDesc->state was changed to %s(%u)",
								MetaUtlStateToString(pFusionDesc->state),
								pFusionDesc->state);

							systemStatus = MSM_STATUS_NOT_OK;
							ActivityResponseListener(h_media_connection,
													 MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
													 activity,
													 systemStatus);
						}

					}
					else if	(	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_PLAYBACK)
							||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_SUBSTITUTION)
							||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP))
					{
						stateBeforeFree = pFusionDesc->state;
						pFusionDesc->state = META_STATE_FREE;
						META_PRINT_DEBUG_2(
							"pFusionDesc->state was changed to %s(%u)",
							MetaUtlStateToString(pFusionDesc->state),
							pFusionDesc->state);

						/*
						  Currently this activity is done in the open stage but this is
						  the only activity in playback so we call MetaSupPreparePlay.
						*/
						metaStatus = MetaSupAsyncFreePlayback(pFusionDesc->contextHandle);
 						/*
							If the call to MetaSupAsyncFreePlayback was not successful, it means
							the task didn't get the message and will not generate callbacks.  Thus we must
							generate the callback here.
						*/
						if (metaStatus != META_SUCCESS)
						{
							META_PRINT_ERROR_3("MetaSupAsyncFreePlayback for hMC=0x%x con = 0x%lx FAILED, status = %d",
												h_media_connection,
												pFusionDesc->contextHandle,
												metaStatus);
							pFusionDesc->state = stateBeforeFree;
							META_PRINT_DEBUG_2(
								"pFusionDesc->state was changed to %s(%u)",
								MetaUtlStateToString(pFusionDesc->state),
								pFusionDesc->state);

							systemStatus = MSM_STATUS_NOT_OK;
							ActivityResponseListener(h_media_connection,
													 MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
													 activity,
													 systemStatus);

						}
					}
					else
					{
						META_PRINT_FATAL_2( "unsupported activity %u for this type %u",
									  activity,
									  pFusionDesc->mc_type);

					}
				}
				break;
			/* This activity is only done in record */
			case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
				if (metaStatus == META_SUCCESS)
				{
					/* This activity is only done in record */
					if	(	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_RECORDING)
						||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_BDL_RECORDING)
						||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_LIVE_TO_HTTP)
						||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE))
					{
						stateBeforeFree = pFusionDesc->state;
						pFusionDesc->state = META_STATE_FREE;
						META_PRINT_DEBUG_2(
							"pFusionDesc->state was changed to %s(%u)",
							MetaUtlStateToString(pFusionDesc->state),
							pFusionDesc->state);

						metaStatus = MetaSupAsyncFreeRecord(pFusionDesc->contextHandle,
															META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP);
 						/*
							If the call to MetaSupAsyncFreeRecord was not successful, it means
							the task didn't get the message and will not generate callbacks.  Thus we must
							generate the callback here.
						*/
						if (metaStatus != META_SUCCESS)
						{
							META_PRINT_ERROR_3("MetaSupAsyncFreeRecord for hMC=0x%x con = 0x%lx FAILED, status = %d",
												h_media_connection,
												pFusionDesc->contextHandle,
												metaStatus);
							pFusionDesc->state = stateBeforeFree;
							META_PRINT_DEBUG_2(
								"pFusionDesc->state was changed to %s(%u)",
								MetaUtlStateToString(pFusionDesc->state),
								pFusionDesc->state);

							systemStatus = MSM_STATUS_NOT_OK;
							ActivityResponseListener(h_media_connection,
													 MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
													 activity,
													 systemStatus);

						}
					}
					else
					{
						META_PRINT_FATAL_2( "unsupported activity %u for this type %u",
									  activity,
									  pFusionDesc->mc_type);
					}
				}
				break;
			default:
				META_PRINT_DEBUG_1( "unsupported activity %u",
							  activity);
				systemStatus = MSM_STATUS_NOT_OK;
				ActivityResponseListener(h_media_connection,
										 MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
										 activity,
										 MSM_STATUS_NOT_OK);
				break;
			}
		}
	}
	else
	{
		META_PRINT_ERROR_2("getDescriptorByConnection for hMC=0x%x FAILED, status = %d",
							h_media_connection,
							metaStatus);
		/* couldn't get descriptor, notify of error */
		ActivityResponseListener(h_media_connection,
								 MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
								 activity,
								 MSM_STATUS_NOT_OK);
	}
	if (metaStatus != META_SUCCESS)
	{
		systemStatus = MSM_STATUS_NOT_OK;
	}
	return(systemStatus);
}

/******************************************************************************
 *
 * MDI_DEVICEMAN_Close -- The MDI's implementattion to close
 *
 * This function is synchronous
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			MSM_STATUS_OK if successful, failure status otherwise
 *
 ******************************************************************************/

SYSTEM_STATUS MDI_DEVICEMAN_Close(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
	META_DEBUG_DEFINE_FUNC("MDI_DEVICEMAN_Close");

	META_STATUS				metaStatus;
	META_STATUS				tempMetaStatus;
	SYSTEM_STATUS			systemStatus;
	FUSION_DESC			   *pFusionDesc;
	META_ACTION_TYPE		actionType;

	metaStatus		= META_SUCCESS;
	systemStatus	= MSM_STATUS_OK;

	META_PRINT_DEBUG_1( "hMC=0x%x", h_media_connection);

	if (NDS_OS_RequestSemaphore(meta_prp_semaphore) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_0( "failed to acquire semaphore");
		metaStatus = META_FAIL_RTOS;
	}
	else
	{
		metaStatus = getDescriptorByConnection(h_media_connection, &pFusionDesc);

		if (metaStatus == META_SUCCESS)
		{
			/*
			  We are assuming that the callback function is always called even
			  if MetaSupOpenRecord/MetaSupOpenPlay returned an error.
			 */
			if	(	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_RECORDING)
				 ||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_BDL_RECORDING)
				 ||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_LIVE_TO_HTTP)
				 ||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE))
			{
				/*
				  For debug purposes, print all of the Record Context information.
				 */

#ifndef META_NON_DEBUG
				if (	(pFusionDesc->mc_type != MCM_MEDIACONN_TYPE_BDL_RECORDING)
					&&	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_LIVE_TO_HTTP)
					&&	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE))
				{
					MetaRecordStat(pFusionDesc->contextHandle, 1);
				}
#endif
				if	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_RECORDING)
				{
					actionType = META_ACTION_TYPE_RECORD;
				}
				else if (pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_BDL_RECORDING)
				{
					actionType = META_ACTION_TYPE_BDL;
				}
				else if	(	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_LIVE_TO_HTTP)
						||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE))

				{
					actionType = META_ACTION_TYPE_LIVE_TO_HTTP;
				}
				else
				{
					actionType = META_ACTION_TYPE_UNDEF;
					metaStatus = META_FAILURE;
					META_PRINT_ERROR_2( "hMC=0x%x unexpected type 0x%x",
									  h_media_connection,
									  pFusionDesc->mc_type);
				}

				if (META_ARE_FILES_USED_IN_REC(actionType))
				{
					metaStatus = MSMIndexerCloseRecord(pFusionDesc->contextHandle);
				}

				/*
					NOTE: If there is a synchronous failure from MetaSupCloseRecord,
					it is assumed that it has done its own kipul before returning,
					and that it will generate the asynchronous notification which
					will release the semaphore
				*/
				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_3("MSMIndexerCloseRecord for hMC=0x%x con=0x%lx FAILED, status = %d",
										h_media_connection,
										pFusionDesc->contextHandle,
										metaStatus);
				}

				if ((tempMetaStatus = MetaSupCloseRecord (pFusionDesc->contextHandle, actionType)) != META_SUCCESS)
				{
					META_PRINT_ERROR_3("MetaSupCloseRecord for hMC=0x%x con=0x%lx FAILED, status = %d",
										h_media_connection,
										pFusionDesc->contextHandle,
										tempMetaStatus);
					metaStatus = tempMetaStatus;
					/*
						Do not release the semaphore as MetaSupCloseRecord
						will still generate the notification function which will
						release the semaphore here.
					*/
				}
			}
			else if	(	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_PLAYBACK)
					||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_SUBSTITUTION)
					||	(	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP)
						&&	(pFusionDesc->bOpenCalled == XTRUE)))
			{
				metaStatus = MSMIndexerClosePlayback(pFusionDesc->contextHandle);

				/*
					NOTE: If there is a synchronous failure from MetaSupClosePlayback,
					it is assumed that it has done its own kipul before returning,
					and that it will generate the asynchronous notification which
					will release the semaphore
				*/
				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_3("MSMIndexerClosePlayback for hMC=0x%x con=0x%lx FAILED, status = %d",
										h_media_connection,
										pFusionDesc->contextHandle,
										metaStatus);
				}

				if ((tempMetaStatus = MetaSupClosePlayback (pFusionDesc->contextHandle)) != META_SUCCESS)
				{
					metaStatus = tempMetaStatus;
					META_PRINT_ERROR_3("MetaSupClosePlayback for hMC=0x%x con=0x%lx FAILED, status = %d",
										h_media_connection,
										pFusionDesc->contextHandle,
										tempMetaStatus);
					/*
						Do not release the semaphore as MetaSupCloseRecord
						will still generate the notification function which will
						release the semaphore here.
					*/
				}
			}
			/* Nothing to do with this type, fnStateNotify is not called */
			else
			{
				pFusionDesc->status = META_SUCCESS;
				if (NDS_OS_ReleaseSemaphore(meta_prp_semaphore) != NDS_OS_STATUS_OK)
				{
					META_PRINT_FATAL_0( "failed to release semaphore");
					metaStatus = META_FAIL_RTOS;
				}
			}

			/*
			  Wait for callback fnStateNotify if it is record or playback.
			  This callback releases the semaphore.
			  status (field of the descriptor) = the return status value of the
			  callback.
			  If we reached this code, pFusionDesc is initialized.
			*/
			if (NDS_OS_RequestSemaphore(meta_prp_semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0( "failed to acquire semaphore");
				metaStatus = META_FAIL_RTOS;
			}
			else
			{
				if (metaStatus == META_SUCCESS)
				{
					metaStatus = pFusionDesc->status;
				}

				META_PRINT_DEBUG_2(
					"deallocating con=0x%lx Xcon=%d",
					pFusionDesc->contextHandle,
					pFusionDesc->connectionHandle);
				/*
					No need to change pFusionDesc->status to STOP
					since it is goning to change to INVALID in
					deallocDescriptor
				*/
				deallocDescriptor(pFusionDesc);

				if (NDS_OS_ReleaseSemaphore(meta_prp_semaphore) != NDS_OS_STATUS_OK)
				{
					META_PRINT_FATAL_0( "failed to release semaphore");
					metaStatus = META_FAIL_RTOS;
				}
			}
		}
		else
		{
			META_PRINT_ERROR_2("getDescriptorByConnection for hMC=0x%x FAILED, status = %d [it is legitimate only for shared planned - client]",
								h_media_connection,
								metaStatus);

			if (NDS_OS_ReleaseSemaphore(meta_prp_semaphore) != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_0( "failed to release semaphore");
				metaStatus = META_FAIL_RTOS;
			}
		}
	}

	if (metaStatus != META_SUCCESS)
	{
		systemStatus = MSM_STATUS_NOT_OK;
	}

	return(systemStatus);
}

/******************************************************************************
 *
 * MDI_DEVICEMAN_RegisterActivityResponseListener --
 *
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			MSM_STATUS_OK if successful, failure status otherwise
 *
 ******************************************************************************/

SYSTEM_STATUS MDI_DEVICEMAN_RegisterActivityResponseListener(
	MSM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener)
{
	META_DEBUG_DEFINE_FUNC("MDI_DEVICEMAN_RegisterActivityResponseListener");

	META_PRINT_DEBUG_0("Was called");

    if (ActivityResponseListener == NULL)
    {
		ActivityResponseListener = listener;
    }
    else
    {
		return MSM_STATUS_NOT_OK;
    }
    return(MSM_STATUS_OK);
}

/******************************************************************************
 *
 * MDI_DEVICEMAN_UnRegisterActivityResponseListener --
 *
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			MSM_STATUS_OK if successful, failure status otherwise
 *
 ******************************************************************************/

SYSTEM_STATUS MDI_DEVICEMAN_UnRegisterActivityResponseListener(
    MSM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener)
{
	META_DEBUG_DEFINE_FUNC("MDI_DEVICEMAN_UnRegisterActivityResponseListener");

	META_PRINT_DEBUG_0("Was called");

    if (ActivityResponseListener != NULL)
    {
		ActivityResponseListener = NULL;
    }
    else
    {
		return MSM_STATUS_NOT_OK;
    }
    return(MSM_STATUS_OK);
}

/******************************************************************************
 *
 * MDI_DEVICEMAN_RegisterListenerMso --
 *
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			MSM_STATUS_OK if successful, failure status otherwise
 *
 ******************************************************************************/

SYSTEM_STATUS MDI_DEVICEMAN_RegisterListenerMso(
    MSM_DEVICEMAN_MSO_LISTENER listener)
{
	META_DEBUG_DEFINE_FUNC("MDI_DEVICEMAN_RegisterListenerMso");

	META_PRINT_DEBUG_0("Was called");

	if (MsoListener == NULL)
    {
		MsoListener = listener;
    }
    else
    {
		return MSM_STATUS_NOT_OK;
    }

    return(MSM_STATUS_OK);
}

/******************************************************************************
 *
 * MDI_DEVICEMAN_UnRegisterListenerMso --
 *
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			MSM_STATUS_OK if successful, failure status otherwise
 *
 ******************************************************************************/

SYSTEM_STATUS MDI_DEVICEMAN_UnRegisterListenerMso(
    MSM_DEVICEMAN_MSO_LISTENER listener)
{
	META_DEBUG_DEFINE_FUNC("MDI_DEVICEMAN_UnRegisterListenerMso");

	META_PRINT_DEBUG_0("Was called");

    if (MsoListener != NULL)
    {
		MsoListener = NULL;
    }
    else
    {
		return MSM_STATUS_NOT_OK;
    }

    return(MSM_STATUS_OK);
}

/******************************************************************************
 *
 * MDI_RegisterListenerStreamingResumed --
 *
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			MSM_STATUS_OK if successful, failure status otherwise
 *
 ******************************************************************************/

SYSTEM_STATUS MDI_RegisterListenerStreamingResumed(
    MDI_STREAMING_RESUMED_LISTENER listener)
{
	META_DEBUG_DEFINE_FUNC("MDI_RegisterListenerStreamingResumed");

	META_PRINT_DEBUG_0("Was called");

    if (StreamingResumedListener == NULL)
    {
		StreamingResumedListener = listener;
    }
    else
    {
		META_PRINT_ERROR_0( "listener already registered!");
		return MSM_STATUS_NOT_OK;
    }
    return(MSM_STATUS_OK);
}

/******************************************************************************
 *
 * MDI_UnRegisterListenerStreamingResumed --
 *
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			MSM_STATUS_OK if successful, failure status otherwise
 *
 ******************************************************************************/

SYSTEM_STATUS MDI_UnRegisterListenerStreamingResumed(
    MDI_STREAMING_RESUMED_LISTENER listener)
{
	META_DEBUG_DEFINE_FUNC("MDI_UnRegisterListenerStreamingResumed");

	META_PRINT_DEBUG_0("Was called");

    if (StreamingResumedListener != NULL)
    {
		StreamingResumedListener = NULL;
    }
    else
    {
		META_PRINT_ERROR_0( "no listener registered!");
		return MSM_STATUS_NOT_OK;
    }
    return(MSM_STATUS_OK);
}


/******************************************************************************
 *
 * MDI_DEVICEMAN_UpdateMediaSelectionObject --
 *
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			MSM_DEVICEMAN_STATUS_OK if successful
 *						MSM_DEVICEMAN_STATUS_ERROR otherwise
 *
 ******************************************************************************/

SYSTEM_STATUS MDI_DEVICEMAN_UpdateMediaSelectionObject(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_HANDLE mso_handle)
{
	META_DEBUG_DEFINE_FUNC("MDI_DEVICEMAN_UpdateMediaSelectionObject");

	SYSTEM_STATUS	sysStatus;
	META_STATUS		metaStatus;
	FUSION_DESC		*pFusionDesc;

	META_PRINT_DEBUG_2( "hMC=0x%x, msoHandle = 0x%x",
						h_media_connection,
						mso_handle);

	sysStatus = MSM_DEVICEMAN_STATUS_OK;


	metaStatus = getDescriptorByConnection(h_media_connection, &pFusionDesc);

	/* In BDL, Iframe detection is not done, and thus PMT change is ignored. */
	if (	(metaStatus == META_SUCCESS)
		&&	(META_IS_MASTER_HANDLE(pFusionDesc->contextHandle))
		&& 	(pFusionDesc->mc_type != MCM_MEDIACONN_TYPE_BDL_RECORDING)
	   )
	{
		/* Get the relevant info from the handle */
		metaStatus = MetaDarGetVideoInfoFromServiceComponentInfo(pFusionDesc->contextHandle, mso_handle);
		/* Ronni - what kind of error checking to do here? */
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_DEBUG_1(
							"failed call to MetaDarGetVideoInfoFromServiceComponentInfo! status=%d",
							metaStatus);
		}
	}


	/*
      It is the responsibility of the recipient of the system object to
      delete it - we therefore now delete the object
    */
	if (!SYSTEM_STATUS_IS_OK(SYSTEMOBJECT_Delete(mso_handle)))
	{
		sysStatus = MSM_DEVICEMAN_STATUS_ERROR;
	}

	return(sysStatus);
}

/******************************************************************************
 *
 * MetaPrpUpdateVfileLocator --
 *
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/
META_STATUS MetaPrpUpdateVfileLocator(
					    MCM_MEDIACONN_HANDLE h_media_connection,
					    SYSTEMLOCATOR_Handle vfileLocator)
{
	META_DEBUG_DEFINE_FUNC("MetaPrpUpdateVfileLocator");

	META_STATUS		metaStatus;
	FUSION_DESC	   *pFusionDesc;

	META_PRINT_DEBUG_2( "updating vfileLocator of mcm.con=0x%x to be 0x%x",
				  h_media_connection,
				  vfileLocator);

	metaStatus = getDescriptorByConnection(h_media_connection, &pFusionDesc);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_WARN_1( "failed to get context handle for hMC=0x%x", h_media_connection);
	}
	else
	{
		pFusionDesc->sourceLocator = vfileLocator;
	}

	return metaStatus;
}

/******************************************************************************
 *
 * MetaPrpRebootRecovery --
 *
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/
META_STATUS MetaPrpRebootRecovery(void)
{
	META_STATUS		metaStatus;

	metaStatus = META_SUCCESS;

#ifdef META_SHARED_PLANNER
	metaStatus = MetaExportRebootRecovery ();
#endif

	return metaStatus;
}


/******************************************************************************
 *
 * MetaGetContext --
 *
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaGetContext(MCM_MEDIACONN_HANDLE  h_media_connection,
						   META_CONTEXT			*pContextHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaGetContext");

	META_STATUS		metaStatus;
	FUSION_DESC	   *pFusionDesc;

	META_PRINT_DEBUG_1( "hMC=0x%x", h_media_connection);

	if ((metaStatus = getDescriptorByConnection(h_media_connection, &pFusionDesc)) == META_SUCCESS)
	{
		*pContextHandle = pFusionDesc->contextHandle;
		META_PRINT_DEBUG_2( "hMC=0x%x context handle 0x%lx",
					  h_media_connection,
					  pFusionDesc->contextHandle);
	}
	else
	{
		*pContextHandle = META_NULL_HANDLE;
		META_PRINT_WARN_1( "failed to get context handle for hMC=0x%x",
					  h_media_connection);
	}

	return(metaStatus);
}

/******************************************************************************
*
* MetaGetLastStartPosition --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if successful, failure status otherwise
*
******************************************************************************/
META_STATUS MetaGetLastStartPosition(MCM_MEDIACONN_HANDLE mcm_record_handle,
								   META_PACKET_NUM*			pLlast_start_packet,
								   META_TIME*				pLlast_start_time)
{
	META_DEBUG_DEFINE_FUNC("MetaGetLastStartPosition");

	META_STATUS		metaStatus;
	META_CONTEXT	contextHandle;

	META_PRINT_DEBUG_1( "hMC=0x%x", mcm_record_handle);

	metaStatus = MetaGetContext(mcm_record_handle, &contextHandle);

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MetaIndexGetRecordAppendPointBeforePaddingByMaster(contextHandle, pLlast_start_packet, pLlast_start_time);
	}
	else
	{
		META_PRINT_WARN_1( "MetaGetContext: failed to get context handle for MCM handle %u",
			mcm_record_handle);

	}

	return(metaStatus);
}

/******************************************************************************
*
* MetaOpenGcSession --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if successful, failure status otherwise
*
******************************************************************************/
SYSTEM_STATUS MetaOpenGcSession(META_FILE_DIR		dirPath,
								XBOOL				bPfrGc,
							  	META_CONTEXT		*pGcHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaOpenGcSession");

	META_STATUS		metaStatus;
	SYSTEM_STATUS  	sysStatus;

	META_PRINT_DEBUG_2( "dirPath=%s, bPfrGc=%d",(char *)dirPath, bPfrGc);

	metaStatus = MetaSupOpenGcSession(dirPath, bPfrGc, pGcHandle);

	if (metaStatus != META_SUCCESS)
	{
		sysStatus = MSM_STATUS_NOT_OK;
	}
	else
	{
		sysStatus = MSM_STATUS_OK;
	}

	return (sysStatus);
}


/******************************************************************************
*
* MetaCloseGcSession --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if successful, failure status otherwise
*
******************************************************************************/
SYSTEM_STATUS MetaCloseGcSession(META_CONTEXT				gcHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaCloseGcSession");

	META_STATUS		metaStatus;
	SYSTEM_STATUS 	sysStatus;

	META_PRINT_DEBUG_1("gcHandle=0x%lx", gcHandle);

	metaStatus = MetaSupCloseGcSession(gcHandle);

	if (metaStatus != META_SUCCESS)
	{
		sysStatus = MSM_STATUS_NOT_OK;
	}
	else
	{
		sysStatus = MSM_STATUS_OK;
	}

	return (sysStatus);
}

/******************************************************************************
*
* MetaGc --
*
*
* INPUTS
*
* OUTPUTS
*		returns			META_SUCCESS if successful, failure status otherwise
*
******************************************************************************/
SYSTEM_STATUS MetaGc(META_CONTEXT				gcHandle,
					XI64						gcStartByte,
					XI64						gcLength)
{
	META_DEBUG_DEFINE_FUNC("MetaGc");

	META_STATUS 	metaStatus;
	META_STATUS 	tempStatus;
	SYSTEM_STATUS 	sysStatus;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_DEBUG_3(
		"con=0x%lx, startByte=%s, length=%s",
		gcHandle,
		MetaUtlXi64ToHex(gcStartByte, hex64Buffer1),
		MetaUtlXi64ToHex(gcLength, hex64Buffer2));

	metaStatus = MetaUtlAddActiveOperation(gcHandle, XTRUE, META_ACTIVE_OPERATION_TYPE_GC);

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSupGc(gcHandle, gcStartByte, gcLength);
	}

	tempStatus = MetaUtlRemoveActiveOperation(gcHandle, XTRUE, META_ACTIVE_OPERATION_TYPE_GC);
	if ((tempStatus != META_SUCCESS) && (metaStatus == META_SUCCESS))
	{
		metaStatus = tempStatus;
	}

	if (metaStatus != META_SUCCESS)
	{
		sysStatus = MSM_STATUS_NOT_OK;
	}
	else
	{
		sysStatus = MSM_STATUS_OK;
	}

	return (sysStatus);
}




/******************************************************************************\
  \LOCAL FUNCTIONS
\******************************************************************************/

static META_STATUS openPlay(
						FUSION_DESC				*pFusionDesc,
						XBOOL					*pbDeallocateDescriptor)
{
	META_DEBUG_DEFINE_FUNC("openPlay");

	META_STATUS 		metaStatus;
	META_ACTION_TYPE 	actionType;
	META_CONTEXT		contextHandle;
	META_MFS_FILE_PATH	dirPath;
	META_MFS_FILE_NAME	name;

	metaStatus = MetaMfsGetDirPathByLocator(pFusionDesc->sourceLocator,
											dirPath,
											name);
	metaStatus = META_SUCCESS;

	if	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_PLAYBACK)
	{
		actionType = META_ACTION_TYPE_PLAYBACK;
	}
	else if (pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_SUBSTITUTION)
	{
		actionType = META_ACTION_TYPE_CLEAR_PLAYBACK;
	}
	else if (pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP)
	{
		actionType = META_ACTION_TYPE_PLAYBACK;
	}
	else
	{
		actionType = META_ACTION_TYPE_UNDEF;
		metaStatus = META_FAILURE;
		META_PRINT_ERROR_2( "MCM handle %u unexpected type 0x%x",
						  pFusionDesc->connectionHandle,
						  pFusionDesc->mc_type);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*
			NOTE: If there is a synchronous failure from MetaSupOpenPlayback,
			it is assumed that it has done its own kipul before returning
			and that the asynchronous notification will be of success!
		*/

		/* the variable dest_url was initialized */
		/*
		  The casting from pointer to unsigned long is legitimate,
		  because we assume that our OS is 32 bit.
		*/
		/*lint -save -e645 -e923 */
		metaStatus = MetaSupOpenPlayback(
						(XCONNECTION*)&(pFusionDesc->connectionHandle),
						(META_FILE_DIR)dirPath,
						"localhost" /*dest_url*/ ,
						fnPlayErrorNotify,
						NULL,
						actionType,
						fnStateNotify,
						playCompletelyCloseNotify,
						&contextHandle);
		/*lint +e645 +e923 */
		pFusionDesc->bOpenCalled = XTRUE;

		if (metaStatus == META_SUCCESS)
		{
			META_PRINT_WARN_2(
				"Milestone : MDI con=0x%lx for hMC=0x%x",
				contextHandle,
				pFusionDesc->connectionHandle);
			pFusionDesc->contextHandle = contextHandle;
			metaStatus = MSMIndexerOpenPlayback(contextHandle,
												pFusionDesc->connectionHandle);

			if (metaStatus == META_SUCCESS)
			{
				metaStatus = MetaMfsOpenPlayback(
								contextHandle,
								(XCONNECTION)pFusionDesc->connectionHandle,
								pFusionDesc->sourceLocator,
								name);

				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_3(
						"call to MetaMfsOpenPlayback "
						"failed status=%d (context Handle [0x%lx], name [%s]",
						metaStatus,
						contextHandle,
						name);
					pFusionDesc->bCallDevicemanKipul = XTRUE;
				}
			}
			else
			{
				META_PRINT_ERROR_3("MSMIndexerOpenPlayback failed hMC=0x%x, con=0x%lx status = %d",
									 pFusionDesc->connectionHandle,
									 contextHandle,
									 metaStatus);
				/* We don't need the functions' return value, so we ignore it */
				/*lint -save -e534 */
				MetaSupClosePlayback(contextHandle);
				/*lint +e534 */
				*pbDeallocateDescriptor = XTRUE;
			}
		}
		else
		{
			META_PRINT_ERROR_3("MetaSupOpenPlayback failed hMC=0x%x, dir=%s status = %d",
								 pFusionDesc->connectionHandle,
								 dirPath,
								 metaStatus);
		/*
			Note: Do not release semaphore here because once MetaSupOpenPlayback is
			called, it will generate the callback (even on failure), which in turn
			will release the semaphore
		*/
			*pbDeallocateDescriptor = XTRUE;
		}
	}
	else
	{
		/*
			Note that if we got here, MetaSupOpenPlayback was not called,
			so it will not call the callback, and thus the semaphore will
			not be released.
			Release the semaphore here.
		*/
		*pbDeallocateDescriptor = XTRUE;
		if (NDS_OS_ReleaseSemaphore(meta_prp_semaphore) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_0( "failed to release semaphore");
			metaStatus = META_FAIL_RTOS;
		}
	}
	return metaStatus;
}

static META_STATUS waitAndHandleOpenStatNotify(
	FUSION_DESC 			*pFusionDesc,
	XBOOL					bDescriptorAllocated,
	XBOOL					bDeallocateDescriptor)
{
	META_DEBUG_DEFINE_FUNC("waitAndHandleOpenStatNotify");

	META_STATUS	metaStatus;

	metaStatus = META_SUCCESS;
	/*
	  Wait for callback fnStateNotify if it is record or playback.
	  This callback releases the semaphore.
	  status (field of the descriptor) = the return status value of the
	  callback.
	  If we reached this code, pFusionDesc is initialized.
	*/
	if (NDS_OS_RequestSemaphore(meta_prp_semaphore) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_0( "failed to acquire semaphore");
		metaStatus = META_FAIL_RTOS;
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = pFusionDesc->status;

		/* No need for CS since fnStateNotify will not be called */
		if (metaStatus == META_SUCCESS)
		{
			pFusionDesc->state = META_STATE_OPEN;
			META_PRINT_DEBUG_2(
				"pFusionDesc->state was changed to %s(%u)",
				MetaUtlStateToString(pFusionDesc->state),
				pFusionDesc->state);
		}

		/*
		  For debug purposes, print all of the Play Context information.
		 */
		if	(	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_PLAYBACK)
			||	(pFusionDesc->mc_type == MCM_MEDIACONN_TYPE_SUBSTITUTION))
		{
			/*
			  We don't need the function's return value we use the
			  function just for debug printing, so we ignore it.
			*/
			/*lint -save -e534 -e644 */
#ifndef META_NON_DEBUG
			MetaPlayStat(pFusionDesc->contextHandle, 1);
#endif
			/*lint +e534 +e644 */
		}
	}
	else
	{
		pFusionDesc->status = metaStatus;
	}

	if (NDS_OS_ReleaseSemaphore(meta_prp_semaphore) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_0( "failed to release semaphore");
		metaStatus = META_FAIL_RTOS;
	}

	/* If the descriptor must be deallocated, do it here: */
	if (bDeallocateDescriptor == XTRUE)
	{
		deallocDescriptor(pFusionDesc);
		bDescriptorAllocated = XFALSE;
	}

	/* If there was async error, call here to do kipul */
	if (	(bDescriptorAllocated == XTRUE)
		 && (pFusionDesc->bCallDevicemanKipul == XTRUE)
	   )
	{
		/*
			We don't need the function's return value because
			we already have an error in metaStatus, so we ignore it
		*/
		/*lint -save -e534 */
		MDI_DEVICEMAN_Close(pFusionDesc->connectionHandle);
		/*lint +e534 */
	}
	return metaStatus;
}
/*
implementation of function of type META_FN_ERROR_NOTIFY as defined in meta_rpl.h\
*/

/******************************************************************************
 *
 * fnRecordErrorNotify --
 *
 * Called when an unrecoverable record error occurs
 *
 * INPUTS
 *		contextHandle	The metadata context handle
 *		errorType
 *		errorStatus		The error status which indicates the type of error
 *		packetNumber	The packet number on which the error occurred
 *		errorTime		The time at which the error occurred
 * OUTPUTS
 *
 ******************************************************************************/
static void fnRecordErrorNotify	(META_CONTEXT			contextHandle,
								 META_ERROR_TYPE		errorType,
								 META_STATUS			errorStatus,
								 META_PACKET_NUM		packetNumber,
								 META_TIME				errorTime)
{
	META_DEBUG_DEFINE_FUNC("fnRecordErrorNotify");

#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif

	META_PRINT_FATAL_5( "(con=0x%lx,typ=%u,stat=%u,pkt=%s,tim=%s)",
			  contextHandle,
			  errorType,
			  errorStatus,
			  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
			  MetaUtlXi64ToHex(errorTime, hex64Buffer2));

	handleUnrecoverableError(contextHandle, errorStatus);
}

/******************************************************************************
 *
 * fnPlayErrorNotify --
 *
 * Called when an unrecoverable play error occurs
 *
 * INPUTS
 *		contextHandle	The metadata context handle
 *		errorType
 *		errorStatus		The error status which indicates the type of error
 *		packetNumber	The packet number on which the error occurred
 *		errorTime		The time at which the error occurred
 * OUTPUTS
 *
 ******************************************************************************/
static void fnPlayErrorNotify	(META_CONTEXT			contextHandle,
								 META_ERROR_TYPE		errorType,
								 META_STATUS			errorStatus,
								 META_PACKET_NUM		packetNumber,
								 META_TIME				errorTime)
{
	META_DEBUG_DEFINE_FUNC("fnPlayErrorNotify");

#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif

	META_PRINT_FATAL_5( "(con=0x%lx,typ=%u,stat=%u,pkt=%s,tim=%s)",
			  contextHandle,
			  errorType,
			  errorStatus,
			  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
			  MetaUtlXi64ToHex(errorTime, hex64Buffer2));

	handleUnrecoverableError(contextHandle, errorStatus);
}


/******************************************************************************
 *
 * handleUnrecoverableError --
 *
 * Handles an unrecoverable error.  Based on the errorStatus, it either
 * raises MSSI object (for disk read, write, or out of space errors) or fails
 * the RUN activity (all other errors)
 *
 * INPUTS
 *		contextHandle	The metadata context handle
 *		errorStatus		The error status which indicates the type of error
 * OUTPUTS
 *
 ******************************************************************************/
static void handleUnrecoverableError	(META_CONTEXT		contextHandle,
										 META_STATUS		errorStatus)
{
	META_DEBUG_DEFINE_FUNC("handleUnrecoverableError");

	MCM_MEDIACONN_HANDLE	mcmHandle;
	SYSTEM_EXCEPTION_Type	sysException;
	XBOOL					raiseMssi;
	META_STATUS				metaStatus;
	FUSION_DESC		  		*pFusionDesc;

	raiseMssi = XTRUE;
	sysException = SYSTEM_EXCEPTION_TYPE_UNDEF;

	metaStatus = getMcmHandleByMetaContext(contextHandle, &mcmHandle);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_DEBUG_0(
					"could not get MCM Handle ");
	}
	else
	{
		/* convert META_STATUS to the relevant system exception */
		switch(errorStatus)
		{
		case META_FAIL_DISK_READ:
			sysException = SYSTEM_EXCEPTION_TYPE_FAILED_TO_READ_FROM_FILE;
			break;
		case META_FAIL_DISK_WRITE:
			sysException = SYSTEM_EXCEPTION_TYPE_DISK_WRITE_FAILURE;
			break;
		case META_FAIL_DISK_OUT_OF_SPACE:
			sysException = SYSTEM_EXCEPTION_TYPE_FS_LOW_DISK_SPACE;
			break;
		case META_RASP_OVERFLOW:
			sysException = SYSTEM_EXCEPTION_TYPE_RASP_OVERFLOW;
			break;
		default:
			META_PRINT_DEBUG_1(
						"meta errorStatus 0x%x",
						errorStatus);
			/* all other errors should not raise MSSI object */
			raiseMssi = XFALSE;
			break;
		}

		if (raiseMssi == XTRUE)
		{
			/* the variable sysException was initialized */
			/*lint -save -e645 -e644*/
			raiseMssiObject(mcmHandle, sysException);
			/*lint +e645 +e644 */
		}
		else
		{
			metaStatus =  getDescriptorByConnection(mcmHandle, &pFusionDesc);
			if (metaStatus == META_SUCCESS)
			{
				if (pFusionDesc->state == META_STATE_RUN)
				{
					/* call acctivity response listener*/
					ActivityResponseListener(mcmHandle,
											 MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
											 MSM_MC_ACT_UNDEF,
											 MSM_STATUS_NOT_OK);
				}
				else
				{
					META_PRINT_ERROR_4 (
						"[hMC=0x%x, con=0x%lx] not sending ActivityResponseListener "
						"since the state is %d[%s], but not META_STATE_RUN",
						mcmHandle,
						contextHandle,
						pFusionDesc->state,
						MetaUtlStateToString(pFusionDesc->state));
				}
			}
			else
			{
				META_PRINT_ERROR_2 ("failed to find context for hMC=0x%x, con=0x%lx", mcmHandle, contextHandle);
			}
		}
	}
}


/******************************************************************************
 *
 * raiseMssiObject --
 *
 * Raises MSSI object with the given exception for the given handle
 *
 * INPUTS
 *		mcmHandle		The MCM handle for which to raise the object
 *		sysException	The type of exception for which to raise MSSI object
 * OUTPUTS
 *
 ******************************************************************************/
static void raiseMssiObject	(MCM_MEDIACONN_HANDLE	mcmHandle,
							 SYSTEM_EXCEPTION_Type	sysException)
{
	META_DEBUG_DEFINE_FUNC("raiseMssiObject");

	SYSTEM_STATUS			sysStatus;
    SYSTEMOBJECT_HANDLE		msoHandle;


	/* create system object */
	sysStatus = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_MSSI, &msoHandle);
	if (!SYSTEM_STATUS_IS_OK(sysStatus))
	{
		META_PRINT_FATAL_1(
					"failed to create system object, "
					"sysStatus = 0x%x",
					sysStatus);
	}

 	if (SYSTEM_STATUS_IS_OK(sysStatus))
	{
		/* set the streaming status - SYSTEMOBJECT_MSSI_TYPE_STREAMING_STOPPED) */
		sysStatus = SYSTEMOBJECT_SetInteger(msoHandle,
										   SYSTEMOBJECT_MSSI_PROPID_I_TYPE,
										   SYSTEMOBJECT_MSSI_TYPE_STREAMING_STOPPED);
		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			META_PRINT_FATAL_1(
						"unable to SetInteger for "
						"PROPID_I_TYPE of TYPE_STREAMING_STOPPED, "
						"sysStatus = 0x%x",
						sysStatus);
		}
	}

 	if (SYSTEM_STATUS_IS_OK(sysStatus))
	{
		/* set the exception (e.g. - SYSTEM_EXCEPTION_TYPE_DISK_WRITE_FAILURE) */
		sysStatus = SYSTEMOBJECT_SetInteger(msoHandle,
										   SYSTEMOBJECT_MSSI_PROPID_I_REASON,
										   (uint32_t)sysException);
		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			META_PRINT_FATAL_2(
						"unable to SetInteger for "
						"PROPID_I_REASON of sysException 0x%x, "
						"sysStatus = 0x%x",
						sysStatus,
						sysException);
		}

	}


 	if (SYSTEM_STATUS_IS_OK(sysStatus))
	{
		META_PRINT_DEBUG_4(
						"hMC=0x%x "
						"sysStatus = 0x%x "
						"msoHandle = 0x%x "
						"sysException = 0x%x ",
						mcmHandle,
						sysStatus,
						msoHandle,
						sysException);

		/* Raise MSSI Object here */
		MsoListener(mcmHandle,
					SYSTEMOBJECT_TYPE_MSSI,
					sysStatus,
					msoHandle);

	}

	return;
}



/******************************************************************************
 *
 * fnStateNotify --
 *
 * Assumption: XCONNECTION (which is XULONG, defined in xtvtypes.h)
 * and MCM_MEDIACONN_HANDLE (uint32_t, defined in mcm_common.h) are the same type
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/
static void fnStateNotify	(META_CONTEXT			contextHandle,
							 XCONNECTION			connectionHandle,
							 META_CONTEXT_STATE		state,
							 META_PREPARE_ACTIVITY	activity,
							 META_STATUS			metaStatus,
							 META_ERROR_TYPE		errorType,
							 META_PACKET_NUM		packetNumber,
							 META_TIME				packetTime)
{
	META_DEBUG_DEFINE_FUNC("fnStateNotify");

	if (metaStatus == META_SUCCESS)
	{
		/* Status is ok, print in debug level */
		META_PRINT_DEBUG_8(
			"con=0x%lx xcon=%lu state=%s(%u) activity=%s(%d) status=%s(%u)",
			contextHandle,
			connectionHandle,
			MetaUtlStateToString(state),
			state,
			MetaUtlPrepareActivityToString(activity),
			activity,
			MetaUtlStatusToString(metaStatus),
			metaStatus);
	}
	else
	{
		/* Status is not ok, print in error  level */
		META_PRINT_ERROR_8(
			"con=0x%lx xcon=%lu state=%s(%u) activity=%s(%d) status=%s(%u)",
			contextHandle,
			connectionHandle,
			MetaUtlStateToString(state),
			state,
			MetaUtlPrepareActivityToString(activity),
			activity,
			MetaUtlStatusToString(metaStatus),
			metaStatus);
	}

	switch(state)
	{
	/*
	   We don't need the functions' return value, because this function doesn't
	   return any value, so we ignore the return value of the below function
	*/
	/*lint -save -e534 */
	case META_STATE_OPEN:
		handleOpenCloseNotify(contextHandle,
							   connectionHandle,
							   state,
							   metaStatus,
							   errorType,
							   packetNumber,
							   packetTime);
		break;
	case META_STATE_PREPARE:
	case META_STATE_RUN:
	case META_STATE_STOP:
	case META_STATE_FREE:
		handleOtherStatesNotify(contextHandle,
								 connectionHandle,
								 state,
								 activity,
								 metaStatus,
								 errorType,
								 packetNumber,
								 packetTime);
		break;
	case META_STATE_CLOSE:
		handleOpenCloseNotify(contextHandle,
							   connectionHandle,
							   state,
							   metaStatus,
							   errorType,
							   packetNumber,
							   packetTime);
		break;
	/*lint +e534 */
	default:
		META_PRINT_FATAL_1( "wrong state state=%u",
					  state);
		break;
	}

	return;
}

/******************************************************************************
 *
 * handleOpenCloseNotify --
 *
 * Assumption: XCONNECTION (which is XULONG, defined in xtvtypes.h)
 * and MCM_MEDIACONN_HANDLE (uint32_t, defined in mcm_common.h) are the same type
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handleOpenCloseNotify	(META_CONTEXT			contextHandle,
											 XCONNECTION			connectionHandle,
											 META_CONTEXT_STATE		state,
											 META_STATUS			metaStatus,
											 META_ERROR_TYPE		errorType,
											 META_PACKET_NUM		packetNumber,
											 META_TIME				packetTime)
{
	META_DEBUG_DEFINE_FUNC("handleOpenCloseNotify");

	META_STATUS			tempMetaStatus;
	FUSION_DESC		   *pFusionDesc;

	if ((tempMetaStatus = getDescriptorByConnection((MCM_MEDIACONN_HANDLE)connectionHandle, &pFusionDesc)) == META_SUCCESS)
	{
		pFusionDesc->status	= metaStatus;
		if (	(state == META_STATE_OPEN)
			 && (metaStatus != META_SUCCESS)
		   )
		{
			pFusionDesc->bCallDevicemanKipul = XTRUE;
		}
	}

	if (NDS_OS_ReleaseSemaphore(meta_prp_semaphore) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_2( "(con=0x%lx, state=%u) failed to release semaphore",
					  contextHandle,
					  state);
		/*
		  No point in changed the state of the descriptor, i.e.
		  pFusionDesc->status = META_FAIL_RTOS;
		  since becuase of task prioritied this status may not be used
		 */
		tempMetaStatus = META_FAIL_RTOS;
	}

	return(tempMetaStatus);
}

/******************************************************************************
 *
 * handleOtherStatesNotify --
 *
 * Assumption: XCONNECTION (which is XULONG, defined in xtvtypes.h)
 * and MCM_MEDIACONN_HANDLE (uint32_t, defined in mcm_common.h) are the same type
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handleOtherStatesNotify	(META_CONTEXT			contextHandle,
											 XCONNECTION			connectionHandle,
											 META_CONTEXT_STATE		state,
											 META_PREPARE_ACTIVITY	activity,
											 META_STATUS			metaStatus,
											 META_ERROR_TYPE		errorType,
											 META_PACKET_NUM		packetNumber,
											 META_TIME				packetTime)
{
	META_DEBUG_DEFINE_FUNC("handleOtherStatesNotify");

	META_STATUS						tempMetaStatus;
	SYSTEM_STATUS					systemStatus;
	FUSION_DESC					   *pFusionDesc;
	MCM_MEDIACONN_ACTIVITY_TYPE		activity_type;
    MSM_DEVICEMAN_Activity			devicemanActivity;
	XBOOL							bWaitingState;

	systemStatus = MSM_STATUS_OK;
	bWaitingState = XFALSE;

	if ((tempMetaStatus = getDescriptorByConnection((MCM_MEDIACONN_HANDLE)connectionHandle, &pFusionDesc)) == META_SUCCESS)
	{
		pFusionDesc->status	= metaStatus;

		switch(state)
		{
			case META_STATE_PREPARE:
				tempMetaStatus = setActivityTypeAndDevicemanActivity(
													state,
													activity,
													&activity_type,
													&devicemanActivity);

				if (tempMetaStatus == META_SUCCESS)
				{
					/* Check if Free is waiting to be called */

					/* 	We must use CS because calls of MDI_DEVICEMAN_xxx
						can also change pFusionDesc->state	*/
					NDS_OS_Enter_Critical();
					if (pFusionDesc->state == META_STATE_PREPARE_FREE_WAITING)
					{
						bWaitingState = XTRUE;
					}
					pFusionDesc->state = META_STATE_PREPARE_FINISHED;
					NDS_OS_Exit_Critical();
					META_PRINT_DEBUG_2(
						"pFusionDesc->state was changed to %s(%u)",
						MetaUtlStateToString(pFusionDesc->state),
						pFusionDesc->state);
				}
				break;
			case META_STATE_RUN:
				activity_type		= MCM_MEDIACONN_ACTIVITY_TYPE_RUN;
				devicemanActivity	= MSM_MC_ACT_UNDEF;
				/* Check if Stop is waiting to be called */

				/* 	We must use CS because calls of MDI_DEVICEMAN_xxx
					can also change pFusionDesc->state	*/
				NDS_OS_Enter_Critical();
				if (pFusionDesc->state == META_STATE_RUN_STOP_WAITING)
				{
					bWaitingState = XTRUE;
				}
				pFusionDesc->state = META_STATE_RUN_FINISHED;
				NDS_OS_Exit_Critical();
				META_PRINT_DEBUG_2(
					"pFusionDesc->state was changed to %s(%u)",
					MetaUtlStateToString(pFusionDesc->state),
					pFusionDesc->state);
				break;
			case META_STATE_STOP:
				activity_type		= MCM_MEDIACONN_ACTIVITY_TYPE_STOP;
				devicemanActivity	= MSM_MC_ACT_UNDEF;
				break;
			case META_STATE_FREE:
				tempMetaStatus = setActivityTypeAndDevicemanActivity(
														state,
														activity,
														&activity_type,
														&devicemanActivity);
				break;
			default:
				metaStatus			= META_FAILURE;
				devicemanActivity	= MSM_MC_ACT_UNDEF;
				activity_type		= MCM_MEDIACONN_ACTIVITY_TYPE_BASE;

				META_PRINT_DEBUG_1( "unknown state = %u",
					state);

				break;
		}

		if (tempMetaStatus == META_SUCCESS)
		{
			if (metaStatus != META_SUCCESS)
			{
				systemStatus = MSM_STATUS_NOT_OK;
			}
			ActivityResponseListener((MCM_MEDIACONN_HANDLE)connectionHandle,
								 activity_type,
								 devicemanActivity,
								 systemStatus);

			if (bWaitingState == XTRUE)
			{
				/*
					If we are here, free or stop were called while
					prepare or run (respectively) did not finish.
					Now that we are done, we need to call Free or Stop,
					only in case the prepare or free were successful.
					In case prepare or run failed we woun't called free
					or stop since the kipul have done the free or stop.
				*/
				if (state == META_STATE_PREPARE)
				{
					if (metaStatus == META_SUCCESS)
					{
						META_PRINT_DEBUG_2(
							"resume Free since prepare"
							" was finished. (hMC=0x%x, activity=%u)",
							pFusionDesc->connectionHandle,
							devicemanActivity);

						/* We don't need the function's return value, so we ignore it */
						/*lint -save -e534 */
						MDI_DEVICEMAN_Free(
								pFusionDesc->connectionHandle,
								devicemanActivity);
						/*lint +e534 */
					}
					else
					{
						pFusionDesc->state = META_STATE_FREE;

						META_PRINT_DEBUG_3(
							"NOT resuming Free since Prepare"
							" was failed. notify Free (hMC=0x%x)"
							"handleOtherStatesNotify: pFusionDesc->state was changed to %s(%u)",
							pFusionDesc->connectionHandle,
							MetaUtlStateToString(pFusionDesc->state),
							pFusionDesc->state);

						tempMetaStatus = setActivityTypeAndDevicemanActivity(
															META_STATE_FREE,
															activity,
															&activity_type,
															&devicemanActivity);

						ActivityResponseListener((MCM_MEDIACONN_HANDLE)connectionHandle,
												 activity_type,
												 devicemanActivity,
												 MSM_STATUS_OK);
					}
				}
				else if (state == META_STATE_RUN)
				{
					if (metaStatus == META_SUCCESS)
					{
						META_PRINT_DEBUG_1(
							"resume Stop since Run"
							" was finished. (hMC=0x%x)",
							pFusionDesc->connectionHandle);
						/* We don't need the function's return value, so we ignore it */
						/*lint -save -e534 */
						MDI_DEVICEMAN_Stop(pFusionDesc->connectionHandle);
						/*lint +e534 */
					}
					else
					{
						pFusionDesc->state = META_STATE_STOP;

						META_PRINT_DEBUG_3(
							"NOT resuming Stop since Run"
							" was failed. notify STOP (hMC=0x%x), "
							"handleOtherStatesNotify: pFusionDesc->state was changed to %s(%u)",
							pFusionDesc->connectionHandle,
							MetaUtlStateToString(pFusionDesc->state),
							pFusionDesc->state);

						activity_type		= MCM_MEDIACONN_ACTIVITY_TYPE_STOP;
						devicemanActivity	= MSM_MC_ACT_UNDEF;

						ActivityResponseListener((MCM_MEDIACONN_HANDLE)connectionHandle,
												 activity_type,
												 devicemanActivity,
												 MSM_STATUS_OK);
					}
				}
				else
				{
					META_PRINT_ERROR_4(
						"bWaitingState supposed to be "
						"XTRUE only when the state is run or prepare. (state = %s[%d])"
						" was finished. (hMC=0x%x, activity=%u)",
						MetaUtlStateToString(pFusionDesc->state),
						pFusionDesc->state,
						pFusionDesc->connectionHandle,
						activity);
				}
			}
		}
	}

	return(tempMetaStatus);
}

/******************************************************************************
*
* setActivityTypeAndDevicemanActivity -- convert MDI state and activity to
*											MCM state and activity.
*
* Note: This function support only prepare and free states since they are the
*		only states that have activity
*
* INPUTS
*		state				MDI state
*		activity			MDI activity
*
* OUTPUTS
*		pActivity_type		MCM state
*		pDevicemanActivity	MCM activity
*
******************************************************************************/
static META_STATUS setActivityTypeAndDevicemanActivity (
	META_CONTEXT_STATE				state,
	META_PREPARE_ACTIVITY			activity,
	MCM_MEDIACONN_ACTIVITY_TYPE	   *pActivity_type,
	MSM_DEVICEMAN_Activity		   *pDevicemanActivity)
{
	META_DEBUG_DEFINE_FUNC("setActivityTypeAndDevicemanActivity");

	META_STATUS			metaStatus;

	metaStatus = META_SUCCESS;

	if (META_STATE_PREPARE == state)
	{
		*pActivity_type	= MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE;
	}
	else if (META_STATE_FREE == state)
	{
		*pActivity_type	= MCM_MEDIACONN_ACTIVITY_TYPE_FREE;
	}
	else
	{
		metaStatus			= META_FAILURE;
		META_PRINT_FATAL_4(
			"wrong state=%s(%d) activity=%s(%u) "
			"Only prepare and free are supported",
			MetaUtlStateToString(state),
			state,
			MetaUtlPrepareActivityToString(activity),
			activity);
	}

	if (activity == META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP)
	{
		*pDevicemanActivity = MSM_MC_ACT_OPEN_CONFIGURE_RASP;
	}
	else if (activity == META_PREPARE_ACTIVITY_OPEN_INDEX_FILES)
	{
		*pDevicemanActivity = MSM_MC_ACT_OPEN_INDEX_FILES;
	}
	else
	{
		*pDevicemanActivity	= MSM_MC_ACT_UNDEF;
		metaStatus			= META_FAILURE;
		META_PRINT_FATAL_2(
			"state=%d activity=%u. this "
			"activity doesn't supported",
			state,
			activity);
	}

	return(metaStatus);
}

/******************************************************************************
*
* recordRunningNotify -- Recording is running
*
* This function is called when the recording is running (at first received packet)
* It calls the StreamingResumedListener callback.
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
	META_STATUS					metaStatus;
	MCM_MEDIACONN_HANDLE		mcmHandle;

	META_DEBUG_DEFINE_FUNC("recordRunningNotify");

	META_PRINT_DEBUG_1( "(con=0x%lx) ...",
		masterConHandle);

	/* get the MCM Handle fo this context */
	if ((metaStatus = getMcmHandleByMetaContext(masterConHandle, &mcmHandle)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1(
			"could not get"
			" mcmHandle for masterConHandle 0x%lx",
			masterConHandle);
	}
	else
	{
		/* call the StreamingResumedListener callback */
		if (StreamingResumedListener != NULL)
		{
			StreamingResumedListener(mcmHandle);
		}
	}

	return(metaStatus);
}

/******************************************************************************
*
* recordCompletelyCloseNotify -- Record stopped
*
* This function is called when the record is completely closed.
* Attach count (in meta_sup) = 0 and the files are closed.
* It call MetaMfsCloseRecord to inform the MFS that all our files are really closed.
*
* INPUTS
*		masterConHandle			Metadata Master Context
*
* OUTPUTS
*		none
*
******************************************************************************/
static void recordCompletelyCloseNotify	(META_CONTEXT				masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("recordCompletelyCloseNotify");

	META_STATUS					metaStatus;

	META_PRINT_DEBUG_1( "(con=0x%lx) ...",
		masterConHandle);

	metaStatus = MetaMfsCloseRecord(masterConHandle);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_3( "call to "
			"MetaMfsCloseRecord failed. (con=0x%lx) returend status=%d[%s]",
			masterConHandle,
			metaStatus,
			MetaUtlStatusToString(metaStatus));
	}
}

/******************************************************************************
*
* playCompletelyCloseNotify -- play stopped
*
* This function is called when the play is completely closed.
* Attach count (in meta_sup) = 0 and the files are closed.
* It call MetaMfsCloseRecord to inform the MFS that all our files are really closed.
*
* INPUTS
*		masterConHandle			Metadata Master Context
*
* OUTPUTS
*		none
*
******************************************************************************/
static void playCompletelyCloseNotify	(META_CONTEXT			playConHandle)
{
	META_DEBUG_DEFINE_FUNC("playCompletelyCloseNotify");

	META_STATUS					metaStatus;

	META_PRINT_DEBUG_1( " (con=0x%lx) ...",
		playConHandle);

	metaStatus = MetaMfsClosePlayback(playConHandle);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_3( "call to "
			"MetaMfsClosePlayback failed. (con=0x%lx) returend status=%d[%s]",
			playConHandle,
			metaStatus,
			MetaUtlStatusToString(metaStatus));
	}
}

/******************************************************************************
 *
 * getDescriptorByConnection --
 *
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS getDescriptorByConnection(MCM_MEDIACONN_HANDLE	h_media_connection,
											 FUSION_DESC		  **ppFusionDesc)
{
	META_DEBUG_DEFINE_FUNC("getDescriptorByConnection");

	FUSION_DESC		   *pFusionDesc;
	XBOOL				found;
	META_STATUS			metaStatus;
	unsigned int		i;

	found		= XFALSE;
	metaStatus	= META_FAIL_INVALID_CONTEXT;

	for (i = 0U; (i<(*PMaxContexts)) && (found == XFALSE); i++)
	{
		pFusionDesc = &FusionDesc[i];

		if (   (pFusionDesc->connectionHandle == h_media_connection)
			&& (pFusionDesc->inUse == XTRUE))
		{
			*ppFusionDesc	= pFusionDesc;
			found			= XTRUE;
			metaStatus		= META_SUCCESS;
		}
	}

	if (found == XFALSE)
	{
		META_PRINT_WARN_1( "failed to find a context for hMC=0x%x",
					  h_media_connection);
			*ppFusionDesc = NULL;
	}

	return(metaStatus);
}


/******************************************************************************
 *
 * getMcmHandleByMetaContext --
 *
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS getMcmHandleByMetaContext(META_CONTEXT			metaContext,
											 MCM_MEDIACONN_HANDLE	*pHMediaConnection)
{
	META_DEBUG_DEFINE_FUNC("getMcmHandleByMetaContext");

	FUSION_DESC		   *pFusionDesc;
	XBOOL				found;
	META_STATUS			metaStatus;
	unsigned int		i;


	found		= XFALSE;
	metaStatus	= META_FAIL_INVALID_CONTEXT;

	for (i = 0U; (i<(*PMaxContexts)) && (found == XFALSE); i++)
	{
		pFusionDesc = &FusionDesc[i];

		if (   (pFusionDesc->contextHandle == metaContext)
			&& (pFusionDesc->inUse == XTRUE))
		{
			*pHMediaConnection	= pFusionDesc->connectionHandle;
			found			= XTRUE;
			metaStatus		= META_SUCCESS;
		}
	}

	if (found == XFALSE)
	{
		META_PRINT_FATAL_1( "failed to find MCM handle for metaContext %lu",
					  metaContext);
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * allocDescriptorByConnection --
 *
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS allocDescriptorByConnection(MCM_MEDIACONN_HANDLE	h_media_connection,
											   FUSION_DESC		  **ppFusionDesc)
{
	META_DEBUG_DEFINE_FUNC("allocDescriptorByConnection");

	FUSION_DESC		   *pFusionDesc;
	XBOOL				found;
	META_STATUS			metaStatus;
	unsigned int		i;

	found		= XFALSE;
	metaStatus	= META_FAIL_INVALID_CONTEXT;

	/*look for the first unused descriptor*/
	for (i = 0U; (i<(*PMaxContexts)) && (found == XFALSE); i++)
	{
		pFusionDesc = &FusionDesc[i];

		if (pFusionDesc->inUse == XFALSE)
		{
			pFusionDesc->connectionHandle		= h_media_connection;
			pFusionDesc->inUse					= XTRUE;
			pFusionDesc->state					= META_STATE_INVALID;
			pFusionDesc->bCallDevicemanKipul	= XFALSE;
			found								= XTRUE;
			metaStatus							= META_SUCCESS;
			*ppFusionDesc						= pFusionDesc;
			META_PRINT_DEBUG_1( "allocated context for hMC=0x%x",
				  h_media_connection);
		}
	}

	if (found == XFALSE)
	{
		META_PRINT_FATAL_1( "failed to allocate a context for hMC=0x%x",
					  h_media_connection);
		*ppFusionDesc = NULL;
	}

	return(metaStatus);
}


/******************************************************************************
 *
 * deallocDescriptor --
 *
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static void deallocDescriptor(FUSION_DESC		  *pFusionDesc)
{
	META_DEBUG_DEFINE_FUNC("deallocDescriptor");

	META_PRINT_DEBUG_4(
		"deallocating con=0x%lx hMC=0x%x "
		"pFusionDesc->state was changed to %s(%u)",
		pFusionDesc->contextHandle,
		pFusionDesc->connectionHandle,
		MetaUtlStateToString(pFusionDesc->state),
		pFusionDesc->state);

	pFusionDesc->contextHandle			= META_NULL_HANDLE;
	pFusionDesc->connectionHandle		= MCM_MEDIACONN_HANDLE_INVALID;
	pFusionDesc->inUse					= XFALSE;
	pFusionDesc->state					= META_STATE_INVALID;
	pFusionDesc->status					= META_SUCCESS;
	pFusionDesc->bCallDevicemanKipul	= XFALSE;
	pFusionDesc->bOpenCalled			= XFALSE;
}


#ifndef META_NON_DEBUG
/******************************************************************************
 *
 * mcmMconTypeToString
 * returns a string representation of the given MCM_MEDIACONN_TYPE
 *
 * INPUTS - mcm_mcon_type
 *
 * OUTPUTS
 *	returns	      string with the matching of the mcon type
 *
 ******************************************************************************/
static const char *mcmMconTypeToString(MCM_MEDIACONN_TYPE   mcm_mcon_type)
{
    switch (mcm_mcon_type)
    {
	case MCM_MEDIACONN_TYPE_RECORDING:
	    return "MCM_MEDIACONN_TYPE_RECORDING";
	case MCM_MEDIACONN_TYPE_IPTV_RECORDING:
	    return "MCM_MEDIACONN_TYPE_IPTV_RECORDING";
	case MCM_MEDIACONN_TYPE_PLAYBACK:
	    return "MCM_MEDIACONN_TYPE_PLAYBACK";
	case MCM_MEDIACONN_TYPE_STREAM_FROM_HTTP:
	    return "MCM_MEDIACONN_TYPE_STREAM_FROM_HTTP";
	case MCM_MEDIACONN_TYPE_LIVE_TO_HTTP:
	    return "MCM_MEDIACONN_TYPE_LIVE_TO_HTTP";
	case MCM_MEDIACONN_TYPE_IPTV_LIVE:
	    return "MCM_MEDIACONN_TYPE_IPTV_LIVE";
	case MCM_MEDIACONN_TYPE_PLAY_TO_HTTP:
	    return "MCM_MEDIACONN_TYPE_PLAY_TO_HTTP";
	case MCM_MEDIACONN_TYPE_BDL_RECORDING:
		return "MCM_MEDIACONN_TYPE_BDL_RECORDING";
	case MCM_MEDIACONN_TYPE_SUBSTITUTION:
		return "MCM_MEDIACONN_TYPE_SUBSTITUTION";
	case MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP:
		return "MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP";
	case MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP:
		return "MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP";
	default:
	    return "unknown MCM_MEDIACONN_TYPE";
    }

    return "unknown MCM_MEDIACONN_TYPE";
}
#endif


/* EOF */
