/*
  Copyright (c) NDS Limited 2005

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/*
 * MSM RASP.
 */

#ifndef META_NON_DEBUG
#define FILE_NAME			"msm_rasp.c"
		static const char *HelloString		= FILE_NAME;
#endif

#include <string.h>

#include "mcm_common.h"
#include "mcm_mediaconn.h"
#include "msm_common.h"
#include "xdebug.h"
#include "porting.h"
#include "meta_def.h"
#include "rasp_hil.h"
#include "meta_utl.h"
#include "meta_sup.h"
#include "meta_stb.h"
#include "meta_rsp.h"
#include "msm_rasp.h"
#include "msm_rasp_int.h"
#include "msm_control.h"
#include "meta_params.h"
#include "meta_mem.h"


#ifdef WP410_TEST
#include "msm_indexer.h"
#endif

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_MSM_RASP_FILE_ID, "MSM_RASP");

/******************************************************************************\
  \Definitions
\******************************************************************************/


/* The following masks are used for parsing bits in the packet payload.
 * Please read the specs: "mpeg - info tech - ISOIEC 13818-1" and
 * "DYN-REQ-042 SCTE-104 & Stream Conditioning Requirements" before using them, and understand the mnemonics principles */

#define MSM_RASP_PARSE_ADAPTATION_FIELD_CONTROL		0x20U	/*!< @brief Mask for parsing adaptation field control.
																		Check that packet has adaptation field */
#define MSM_RASP_PARSE_PCR							0x10U	/*!< @brief Mask for parsing PCR. Check that
																			packet has the PCR bit set */
#define MSM_RASP_PARSE_OPCR							0x08U	/*!< @brief Mask for parsing OPCR. Check that
																		packet has the OPCR bit set */
#define MSM_RASP_PARSE_SPLICING_POINT				0x04U	/*!< @brief Mask for parsing splicing point. Check that
																		packet has the splicing point bit set */

#define INVALID_RASP_TYPE						0xFFFFU


typedef enum _MSM_DISPATCHER_MSG_TYPE
{
	E_MSM_DISPATCHER_MSG_TYPE_INVALID,
	E_MSM_DISPATCHER_MSG_TYPE_NFY_STATE,
	E_MSM_DISPATCHER_MSG_TYPE_NFY_MSO,
	E_MSM_DISPATCHER_MSG_TYPE_LAST
} MSM_DISPATCHER_MSG_TYPE;

typedef struct _MSM_RASP_EVENT_REQUEST_INFO
{
	MSM_RASP_PID		pid;
	MSM_RASP_EVENT		rasp_event_mask;
	MSM_RASP_EVENT		payload_mask;
}MSM_RASP_EVENT_REQUEST_INFO;


typedef struct _MSM_RASP_REQUESTED_EVENT
{
	MSM_RASP_EVENT_TYPE 		rasp_event_type;
	MSM_RASP_EVENT_REQUEST_INFO rasp_event[MSM_RASP_MAX_PIDS];
}MSM_RASP_REQUESTED_EVENT;

typedef struct _MSM_RASP_ClientContext
{
	MSM_RASP_HANDLE 			client_handle;
	MSM_RASP_EVENT_LISTENER 	rasp_event_listener;
	MSM_RASP_FREE_LISTENER		rasp_free_listener;
	MSM_RASP_USER_COOKIE		cookie;
	MSM_RASP_FILTER 			filter;
	MSM_RASP_REQUESTED_EVENT	requested_RASP_event[(int)MSM_RASP_EVENT_TYPE_LAST-1];
} MSM_RASP_ClientContext;

typedef struct _MSM_RASP_REQUESTED_PIDS
{
	MSM_RASP_EVENT_TYPE 	rasp_event_type;
	MSM_RASP_PID			pid[MSM_RASP_MAX_PIDS];
}MSM_RASP_REQUESTED_PIDS;

typedef struct _MSM_RASP_MediaConnContext
{
	MCM_MEDIACONN_HANDLE		media_connection_handle;
	RASP_HIGH_CONTEXT			raspHighConHandle;
	MSM_RASP_REQUESTED_PIDS 	requested_pids[(int)MSM_RASP_EVENT_TYPE_LAST-1];
	META_CONTEXT				master_conn_handle;
	MSM_RASP_ClientContext		MCM_client_context[MSM_RASP_MAX_RASP_HANDLES];
} MSM_RASP_MediaConnContext;

/******************************************************************************\
  \Constants
\******************************************************************************/


/******************************************************************************\
  \Functions prototypes
\******************************************************************************/


static SYSTEM_STATUS registerRaspListeners(MCM_MEDIACONN_HANDLE 	MCM_handle,
										   MSM_RASP_EVENT_LISTENER	rasp_event_listener,
										   MSM_RASP_FREE_LISTENER	rasp_free_listener,
										   MSM_RASP_USER_COOKIE 	cookie,
										   MSM_RASP_FILTER			filter,
										   MSM_RASP_HANDLE		   *pRasp_handle);

static SYSTEM_STATUS registerRaspFilterListeners(MCM_MEDIACONN_HANDLE	MCM_handle,
											     MSM_RASP_EVENT_LISTENER	rasp_event_listener,
											     MSM_RASP_FREE_LISTENER 	rasp_free_listener,
											     MSM_RASP_USER_COOKIE		cookie,
											     MSM_RASP_FILTER			filter,
											     MSM_RASP_HANDLE		   *pRasp_handle);

static SYSTEM_STATUS unRegisterRaspListeners(MSM_RASP_HANDLE		rasp_handle);

static SYSTEM_STATUS addRaspEvent(MSM_RASP_HANDLE		rasp_handle,
								  MSM_RASP_PID			pid,
								  MSM_RASP_EVENT_TYPE	rasp_event_type,
								  MSM_RASP_EVENT		rasp_event_mask,
								  MSM_RASP_EVENT		payload_mask);

static SYSTEM_STATUS addMasksToRaspHigh(MCM_MEDIACONN_HANDLE	media_connection_handle,
										RASP_HIGH_CONTEXT		raspHighConHandle,
										MSM_RASP_PID			pid,
										MSM_RASP_EVENT			rasp_event_mask,
										MSM_RASP_EVENT			payload_Mask);


static SYSTEM_STATUS remRaspEvent(MSM_RASP_HANDLE		rasp_handle,
								  MSM_RASP_PID			pid,
								  MSM_RASP_EVENT_TYPE	rasp_event_type,
								  MSM_RASP_EVENT		rasp_event_mask,
								  MSM_RASP_EVENT		payload_mask);


static void addNewClient(MSM_RASP_EVENT_LISTENER	raspEventListener,
						 MSM_RASP_FREE_LISTENER 	raspFreeListener,
						 MSM_RASP_USER_COOKIE		cookie,
						 MSM_RASP_FILTER			filter,
						 uint16_t					mediaConnContextIndex,
						 MSM_RASP_HANDLE		   *pRaspHandle);

static void getContextByClientHandle(MSM_RASP_HANDLE				raspHandle,
									 MSM_RASP_ClientContext 	  **pMCMClientContext,
									 MSM_RASP_MediaConnContext	  **pMediaConnContext);

static META_STATUS openRecordNotify (META_CONTEXT			masterConHandle,
									 XCONNECTION			connectionHandle,
									 META_FILE_DIR			srcUrl);

static META_STATUS closeRecordNotify	(META_CONTEXT				masterConHandle);

static META_STATUS freeRecordNotify (META_CONTEXT				masterConHandle);

static int raspNotify (META_CONTEXT 		 contextHandle,
							const META_RASP_EVENT	*pMetaRaspEvent);

static META_STATUS filterCheck (MSM_RASP_EVENT_INFO rasp_event_info,
								MSM_RASP_ClientContext *pClientContext);

static META_STATUS filterSpliceCountdownZero(	MSM_RASP_EVENT_INFO 	rasp_event_info,
												MSM_RASP_ClientContext	*pClientContext);


static int32_t requestSem(void);

static int32_t releaseSem(void);

static void getRaspTypeFromIndex(uint16_t eventIndex, MSM_RASP_EVENT_TYPE *pRaspType);

static void getIndexFromRaspType(MSM_RASP_EVENT_TYPE raspType, uint16_t *pIndex);

#ifdef WP410_TEST
static void initRaspTest(MCM_MEDIACONN_HANDLE	MCM_handle);

static void initIndexerTest(MCM_MEDIACONN_HANDLE	MCM_handle);

static void testRecordSetTickListener(	MSM_RASP_HANDLE			rasp_handle,
								        MSM_RASP_EVENT_TYPE 	rasp_event_type,
								        MSM_RASP_EVENT_INFO 	rasp_event_info,
								        MSM_RASP_USER_COOKIE	cookie);

static void testSpliceEventListener(MSM_RASP_HANDLE 		rasp_handle,
								    MSM_RASP_EVENT_TYPE 	rasp_event_type,
								    MSM_RASP_EVENT_INFO 	rasp_event_info,
								    MSM_RASP_USER_COOKIE	cookie);

static void dummyFreeListener(	MSM_RASP_HANDLE			rasp_handle,
								MSM_RASP_USER_COOKIE	cookie);

static void testCloseIndexerFreeListener(	MSM_RASP_HANDLE			rasp_handle,
											MSM_RASP_USER_COOKIE	cookie);

#endif

/******************************************************************************\
  \Variables
\******************************************************************************/

static MSM_RASP_MediaConnContext	*MediaConnContext;
static XULONG						*PMaxContexts;

static META_REC_STATE_NOTIFY_FUNCS	RecNotifyFuncs	= {		openRecordNotify,
															NULL,
															NULL,
															NULL,
															freeRecordNotify,
															closeRecordNotify,
															XFALSE /* Do not wait for callback */};

/* Semaphore for global variables */
static void 		*Msm_rasp_semaphore;

#ifdef WP410_TEST
static XBOOL		bRunTest = XTRUE;
#endif
/******************** GLOBAL FUNCTIONS ****************************************/



SYSTEM_STATUS MSM_RASP_Init (void)
{
	return MSM_RASP_STATUS_OK;
}

/* Rivki add init to meta_stb  */

/*===========================================================================*/

SYSTEM_STATUS MSM_RASP_Terminate (void)
{
	return MSM_RASP_STATUS_OK;
}

/*===========================================================================*/

SYSTEM_STATUS MSM_RASP_RegisterRaspListeners(MCM_MEDIACONN_HANDLE		MCM_handle,
											 MSM_RASP_EVENT_LISTENER	rasp_event_listener,
											 MSM_RASP_FREE_LISTENER 	rasp_free_listener,
											 MSM_RASP_USER_COOKIE		cookie,
											 MSM_RASP_HANDLE		   *pRasp_handle)
{
	return ( registerRaspFilterListeners(MCM_handle, rasp_event_listener, rasp_free_listener, cookie, MSM_RASP_FILTER_NONE, pRasp_handle) );
}



/*===========================================================================*/

SYSTEM_STATUS MSM_RASP_RegisterRaspFilterListeners(	MCM_MEDIACONN_HANDLE 	MCM_handle,
													MSM_RASP_EVENT_LISTENER	rasp_event_listener,
													MSM_RASP_FREE_LISTENER 	rasp_free_listener,
													MSM_RASP_USER_COOKIE	cookie,
													MSM_RASP_FILTER			filter,
													MSM_RASP_HANDLE			*pRasp_handle)
{
	META_DEBUG_DEFINE_FUNC("MSM_RASP_RegisterRaspFilterListeners");

	SYSTEM_STATUS status;

	status = MSM_RASP_STATUS_OK;

	META_PRINT_DEBUG_2( "Starting for MCM_handle = %u filter = %i", MCM_handle, filter);

	if ( (filter <= MSM_RASP_FILTER_INVALID) || (filter >= MSM_RASP_FILTER_LAST) )
	{
		status = MSM_RASP_STATUS_INVALID_FILTER;

		META_PRINT_ERROR_2( "Filter invalid. MCM_handle %u filter %i", MCM_handle, filter);
	}

	if (status == MSM_RASP_STATUS_OK)
	{
		status = registerRaspFilterListeners(MCM_handle, rasp_event_listener, rasp_free_listener, cookie, filter, pRasp_handle);
	}

	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_RASP_UnRegisterRaspListeners(MSM_RASP_HANDLE		rasp_handle)
{
	META_DEBUG_DEFINE_FUNC("MSM_RASP_UnRegisterRaspListeners");
	SYSTEM_STATUS status;

	META_PRINT_DEBUG_1("Starting for client handle=0x%x", rasp_handle);

	status = MSM_RASP_STATUS_OK;

	if (MSM_IsReady() == XFALSE)
	{
		status = MSM_RASP_STATUS_MSM_NOT_READY;
	}

	if (status == MSM_RASP_STATUS_OK)
	{

		if (requestSem() == NDS_OS_STATUS_OK)
		{

			status = unRegisterRaspListeners(rasp_handle);

			if (releaseSem() != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_1("Failed to release semaphore for client handle=0x%x", rasp_handle);
				status = MSM_RASP_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_1("Failed to acquire semaphore for client handle=0x%x", rasp_handle);
			status = MSM_RASP_STATUS_ERROR;
		}
	}

	return status;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_RASP_AddRaspEvent(MSM_RASP_HANDLE 	rasp_handle,
									MSM_RASP_PID		pid,
									MSM_RASP_EVENT_TYPE rasp_event_type,
									MSM_RASP_EVENT		rasp_event_mask,
									MSM_RASP_EVENT		payload_mask)
{
	META_DEBUG_DEFINE_FUNC("MSM_RASP_AddRaspEvent");
	SYSTEM_STATUS status;

	META_PRINT_DEBUG_5("Starting for client handle=0x%x, pid=0x%x, rasp_event_type=0x%x, rasp event mask=0x%x, payload mask = 0x%x",
					rasp_handle, pid, rasp_event_type, rasp_event_mask, payload_mask);

	status = MSM_RASP_STATUS_OK;

	if (MSM_IsReady() == XFALSE)
	{
		status = MSM_RASP_STATUS_MSM_NOT_READY;
	}

	if (status == MSM_RASP_STATUS_OK)
	{
		if (requestSem() == NDS_OS_STATUS_OK)
		{
			status = addRaspEvent(rasp_handle, pid, rasp_event_type, rasp_event_mask, payload_mask);

			if (releaseSem() != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_1("Failed to release semaphore for client handle=0x%x", rasp_handle);
				status = MSM_RASP_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_1("Failed to acquire semaphore for client handle=0x%x", rasp_handle);
			status = MSM_RASP_STATUS_ERROR;
		}
	}

	return status;
}


/*===========================================================================*/

SYSTEM_STATUS MSM_RASP_RemRaspEvent(MSM_RASP_HANDLE 	rasp_handle,
									MSM_RASP_PID		pid,
									MSM_RASP_EVENT_TYPE rasp_event_type,
									MSM_RASP_EVENT		rasp_event_mask,
									MSM_RASP_EVENT		payload_mask)
{
	META_DEBUG_DEFINE_FUNC("MSM_RASP_RemRaspEvent");
	SYSTEM_STATUS status;

	META_PRINT_DEBUG_5( "Starting for client handle=0x%x, pid=0x%x, rasp event type=0x%x, rasp event mask=0x%x, payload mask = 0x%x",
					rasp_handle, pid, rasp_event_type, rasp_event_mask, payload_mask);

	status = MSM_RASP_STATUS_OK;

	if (MSM_IsReady() == XFALSE)
	{
		status = MSM_RASP_STATUS_MSM_NOT_READY;
	}

	if (status == MSM_RASP_STATUS_OK)
	{
		if (requestSem() == NDS_OS_STATUS_OK)
		{

			status = remRaspEvent(rasp_handle, pid, rasp_event_type, rasp_event_mask, payload_mask);

			if (releaseSem() != NDS_OS_STATUS_OK)
			{
				META_PRINT_FATAL_1("Failed to release semaphore for client handle=0x%x", rasp_handle);
				status = MSM_RASP_STATUS_ERROR;
			}
		}
		else
		{
			META_PRINT_FATAL_1("Failed to acquire semaphore for client handle=0x%x", rasp_handle);
			status = MSM_RASP_STATUS_ERROR;
		}
	}

	return status;
}

/*===========================================================================*/
META_STATUS MSMRaspInit(void)
{
	META_DEBUG_DEFINE_FUNC("MSMRaspInit");

	META_STATUS 	status = META_SUCCESS;


	META_PRINT_DEBUG_1("%s", HelloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(HelloString);
#endif

	status = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaParGetParameter returned status %d", status);

	/*	  Request memory block for RaspContext.	 */
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(MSM_RASP_MediaConnContext)));
	META_PRINT_DEBUG_2(	"sizeof(MSM_RASP_MediaConnContext) = %lu, total requested: %lu", (unsigned long)sizeof(MSM_RASP_MediaConnContext), (*PMaxContexts * sizeof(MSM_RASP_MediaConnContext)));
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	/* Register to RASP to get event notification */
	status = MetaRaspRegEventNotify(raspNotify);


	if (status == META_SUCCESS)
	{
		/*
		  Now register for notification of Context opening and closing, to act on
		  start and stop of Recording.
		 */

		status = MetaRegAppRecordNotify(&RecNotifyFuncs);
	}
	else
	{
		status = META_FAILURE;

		META_PRINT_FATAL_0( "MSMRASPinit can not register for RASP event notification");

	}

	if (NDS_OS_CreateSemaphore (&Msm_rasp_semaphore, 1) != NDS_OS_STATUS_OK)
	{
		status = META_FAILURE;

		META_PRINT_FATAL_0( "MSMRASPinit can not allocate semaphore");

	}

META_EXIT_POINT:
	return status;

}

/*===========================================================================*/
META_STATUS MSMRaspSecondInit(void)
{

	META_DEBUG_DEFINE_FUNC("MSMRaspSecondInit");

	META_STATUS					metaStatus;
	uint32_t		i;
	int 			j;
	int 			k;
	int 			l;

	/*	  Allocate and initialize RaspContext.	 */
	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(MSM_RASP_MediaConnContext)), META_NULL_HANDLE, (void **) &MediaConnContext);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	/* Init the MCM connection contexts */
	for (i = 0U; i < (*PMaxContexts); i++)
	{
		MediaConnContext[i].media_connection_handle = MCM_MEDIACONN_HANDLE_INVALID;
		MediaConnContext[i].raspHighConHandle = (RASP_HIGH_CONTEXT)RASP_NULL_HANDLE;
		MediaConnContext[i].master_conn_handle		= META_NULL_HANDLE;

		for (j = 0; j < ((int)MSM_RASP_EVENT_TYPE_LAST - 1); j++)
		{
			getRaspTypeFromIndex((uint16_t)j, &(MediaConnContext[i].requested_pids[j].rasp_event_type));

			for (k = 0; k < MSM_RASP_MAX_PIDS; k++)
			{
				MediaConnContext[i].requested_pids[j].pid[k] = (MSM_RASP_PID)MSM_RASP_INVALID_PID;
			}
		}

		for (j = 0; j < MSM_RASP_MAX_RASP_HANDLES; j++)
		{
			MediaConnContext[i].MCM_client_context[j].client_handle 		= MSM_RASP_INVALID_RASP_HANDLE;
			MediaConnContext[i].MCM_client_context[j].rasp_event_listener	= NULL;
			MediaConnContext[i].MCM_client_context[j].rasp_free_listener	= NULL;
			MediaConnContext[i].MCM_client_context[j].cookie				= 0U;
			MediaConnContext[i].MCM_client_context[j].filter				= MSM_RASP_FILTER_INVALID;

			for (k = 0; k < ((int)MSM_RASP_EVENT_TYPE_LAST-1); k++)
			{
				getRaspTypeFromIndex((uint16_t)k, &(MediaConnContext[i].MCM_client_context[j].requested_RASP_event[k].rasp_event_type));

				for (l = 0; l < MSM_RASP_MAX_PIDS; l++)
				{
					MediaConnContext[i].MCM_client_context[j].requested_RASP_event[k].rasp_event[l].pid 			= (MSM_RASP_PID)MSM_RASP_INVALID_PID;
					MediaConnContext[i].MCM_client_context[j].requested_RASP_event[k].rasp_event[l].rasp_event_mask = 0U;
					MediaConnContext[i].MCM_client_context[j].requested_RASP_event[k].rasp_event[l].payload_mask	= 0U;
				}
			}
		}
	}


META_EXIT_POINT:
	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MSMRaspShutdown(void)
{
	if (Msm_rasp_semaphore)
	{
		NDS_OS_DestroySemaphore(Msm_rasp_semaphore);
	}
	return META_SUCCESS;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_RASP_GetCurrentRecordPosition(
				MCM_MEDIACONN_HANDLE		MCM_handle,
                xint64_t					*pTime,
                xint64_t					*pPacket_number)
{
	META_DEBUG_DEFINE_FUNC("MSM_RASP_GetCurrentRecordPosition");

	SYSTEM_STATUS		status;
	XBOOL				bSemAcquired;
	int 				osStatus;
	META_TIME			lastTime;
	META_PACKET_NUM 	lastPacket;
	META_STATUS			metaStatus;
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer1;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
#endif

	bSemAcquired = XFALSE;
	status = MSM_RASP_STATUS_OK;

	META_PRINT_DEBUG_1("Starting for hMC=0x%x", MCM_handle);

	META_GO_SET(MSM_IsReady()==XTRUE, status, MSM_RASP_STATUS_MSM_NOT_READY);

	osStatus = requestSem();
	META_GO_SET_ERROR_1(osStatus == NDS_OS_STATUS_OK,
						status, MSM_RASP_STATUS_ERROR,
						"Failed to acquire semaphore for hMC=0x%x", MCM_handle);

	bSemAcquired = XTRUE;

	metaStatus = MetaSupGetLastTimeAndPacket(	0u, /*directory handle*/
												MCM_handle,
												XFALSE,	/*need accuracy*/
												&lastTime,
												&lastPacket);
	META_GO_SET_ERROR_3(metaStatus==META_SUCCESS, status, MSM_RASP_STATUS_ERROR,
						"[hMC=0x%x] MetaSupGetLastTimeAndPacketreturn status %s [%d]",
						MCM_handle,
						MetaUtlStatusToString(metaStatus),
						metaStatus);

	META_PRINT_DEBUG_3	("[hMC=0x%x] retrning time=%s, packet=%s",
						MCM_handle,
						MetaUtlXi64ToHex(lastTime, hex64Buffer),
						MetaUtlXi64ToHex(lastPacket, hex64Buffer1));

	if (pTime != NULL)
	{
		XI64_to_xint64_t(&lastTime, pTime);
	}
	if (pPacket_number!= NULL)
	{
		XI64_to_xint64_t(&lastPacket, pPacket_number);
	}


META_EXIT_POINT:
	if (bSemAcquired == XTRUE)
	{
		if (releaseSem() != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1("failed to release semaphore for hMC=0x%x", MCM_handle);
			status	= MSM_RASP_STATUS_ERROR;
		}
	}
	return status;
}
/******************** LOCAL FUNCTIONS *****************************************/


/*===========================================================================*/
#ifdef WP410_TEST
static void initRaspTest(MCM_MEDIACONN_HANDLE	MCM_handle)
{
	MSM_RASP_USER_COOKIE	cookie;
	MSM_RASP_FILTER 		filter;
	MSM_RASP_HANDLE 		rasp_handle;
	MSM_RASP_PID			pid;
	MSM_RASP_EVENT_TYPE 	rasp_event_type;
	MSM_RASP_EVENT			rasp_event_mask;
	MSM_RASP_EVENT			payload_mask;


	cookie				= 0U;
	filter				= MSM_RASP_FILTER_SPLICE_COUNTDOWN_ZERO;
	pid 				= 0x0200;
	rasp_event_type 	= MSM_RASP_EVENT_TYPE_RASP;
	rasp_event_mask 	= MSM_RASP_SPLICING_POINT_FLAG;
	payload_mask		= MSM_RASP_SPLICING_POINT_FLAG;



	MSM_RASP_RegisterRaspFilterListeners(MCM_handle,
											testSpliceEventListener,
											dummyFreeListener,
											cookie,
											filter,
											&rasp_handle);

	MSM_RASP_AddRaspEvent(rasp_handle,
							pid,
							rasp_event_type,
							rasp_event_mask,
							payload_mask);

}
#endif

/*===========================================================================*/
#ifdef WP410_TEST
static void initIndexerTest(MCM_MEDIACONN_HANDLE	MCM_handle)
{
	MSM_RASP_USER_COOKIE	cookie;
	MSM_RASP_HANDLE 		rasp_handle;
	MSM_RASP_PID			pid;
	MSM_RASP_EVENT_TYPE 	rasp_event_type;
	MSM_RASP_EVENT			rasp_event_mask;
	MSM_RASP_EVENT			payload_mask;
	uint8_t *				pIndex_name;
	MSM_INDEXER_INDEX_TYPE	indexType;
	MSM_INDEXER_HANDLE		pIndex_handle;

#define TEST_PID	0x1234

	pid 				= TEST_PID;
	rasp_event_type 	= MSM_RASP_EVENT_TYPE_RASP;
	rasp_event_mask 	= COMMON_INTERNAL_RASP_TICK;
	payload_mask		= COMMON_INTERNAL_RASP_TICK;
	pIndex_name 		= "TEST tick";
	indexType			= MSM_INDEXER_INDEX_TYPE_PACKET_TIME_NOT_AWARE;


	MSM_INDEXER_CreateIndexByMCMHandle(MCM_handle, pIndex_name, indexType, &pIndex_handle);

	cookie = pIndex_handle;

	MSM_RASP_RegisterRaspListeners(MCM_handle,
											testRecordSetTickListener,
											testCloseIndexerFreeListener,
											cookie,
											&rasp_handle);

	MSM_RASP_AddRaspEvent(rasp_handle,
							pid,
							rasp_event_type,
							rasp_event_mask,
							payload_mask);

}
#endif

/*===========================================================================*/
#ifdef WP410_TEST
static void testRecordSetTickListener(MSM_RASP_HANDLE			rasp_handle,
								MSM_RASP_EVENT_TYPE 	rasp_event_type,
								MSM_RASP_EVENT_INFO 	rasp_event_info,
								MSM_RASP_USER_COOKIE	cookie)
{
	META_DEBUG_DEFINE_FUNC("testRecordSetTickListener");

	uint32_t	data_length;

	data_length = (uint32_t) rasp_event_info.payload_length;

	META_PRINT_DEBUG_0("Got notification of event");

	MSM_INDEXER_SetCurrentAssignment(cookie, data_length, rasp_event_info.pPacket_payload);
}
#endif

/*===========================================================================*/
#ifdef WP410_TEST
static void testSpliceEventListener(MSM_RASP_HANDLE 		rasp_handle,
								MSM_RASP_EVENT_TYPE 	rasp_event_type,
								MSM_RASP_EVENT_INFO 	rasp_event_info,
								MSM_RASP_USER_COOKIE	cookie)
{
	META_DEBUG_DEFINE_FUNC("testSpliceEventListener");

	int32_t 	*high;
	uint32_t	*low;

	high = (int32_t*)&(rasp_event_info.packet_number);
	++high;
	low = (uint32_t*)&(rasp_event_info.packet_number);

	META_PRINT_DEBUG_2("Got notification of event in packet 0x%lx 0x%lx",
							*high,*low);
	META_PRINT_DEBUG_8("Droping packet: 0x%lx 0x%lx 0x%lx 0x%lx 0x%lx 0x%lx 0x%lx 0x%lx",
						(*(rasp_event_info.pPacket_payload)), (*(rasp_event_info.pPacket_payload+1)),
						(*(rasp_event_info.pPacket_payload+2)), (*(rasp_event_info.pPacket_payload+3)),
						(*(rasp_event_info.pPacket_payload+4)), (*(rasp_event_info.pPacket_payload+5)),
						(*(rasp_event_info.pPacket_payload+6)), (*(rasp_event_info.pPacket_payload+7)) );
}
#endif

/*===========================================================================*/
#ifdef WP410_TEST
static void dummyFreeListener(MSM_RASP_HANDLE			rasp_handle,
								MSM_RASP_USER_COOKIE	cookie)
{}
#endif

/*===========================================================================*/
#ifdef WP410_TEST
static void testCloseIndexerFreeListener(MSM_RASP_HANDLE			rasp_handle,
									MSM_RASP_USER_COOKIE	cookie)
{
	META_DEBUG_DEFINE_FUNC("testCloseIndexerFreeListener");

	META_PRINT_DEBUG_0("abput to close MSM indexer");

	MSM_INDEXER_CloseIndex(cookie);
}
#endif

/*===========================================================================*/
static SYSTEM_STATUS registerRaspFilterListeners(MCM_MEDIACONN_HANDLE	MCM_handle,
											 MSM_RASP_EVENT_LISTENER	rasp_event_listener,
											 MSM_RASP_FREE_LISTENER 	rasp_free_listener,
											 MSM_RASP_USER_COOKIE		cookie,
											 MSM_RASP_FILTER			filter,
											 MSM_RASP_HANDLE		   *pRasp_handle)
{
	META_DEBUG_DEFINE_FUNC("registerRaspFilterListeners");
	SYSTEM_STATUS 		status;
	XBOOL 				bSemAcquired;
	int					osStatus;

	bSemAcquired = XFALSE;
	status = MSM_RASP_STATUS_OK;

	META_PRINT_DEBUG_1("Starting for hMC=0x%x", MCM_handle);

	META_GO_SET(MSM_IsReady()==XTRUE, status, MSM_RASP_STATUS_MSM_NOT_READY);

	osStatus = requestSem();
	META_GO_SET_ERROR_1(osStatus == NDS_OS_STATUS_OK,
						status, MSM_RASP_STATUS_ERROR,
						"Failed to acquire semaphore for hMC=0x%x", MCM_handle);

	bSemAcquired = XTRUE;

	status = registerRaspListeners(MCM_handle,
								   rasp_event_listener,
								   rasp_free_listener,
								   cookie,
								   filter,
								   pRasp_handle);

META_EXIT_POINT:
	if (bSemAcquired == XTRUE)
	{
		if (releaseSem() != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1("failed to release semaphore for hMC=0x%x", MCM_handle);
			status	= MSM_RASP_STATUS_ERROR;
		}
	}
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS registerRaspListeners(MCM_MEDIACONN_HANDLE 	MCM_handle,
										   MSM_RASP_EVENT_LISTENER	rasp_event_listener,
										   MSM_RASP_FREE_LISTENER	rasp_free_listener,
										   MSM_RASP_USER_COOKIE 	cookie,
										   MSM_RASP_FILTER			filter,
										   MSM_RASP_HANDLE		   *pRasp_handle)
{
	META_DEBUG_DEFINE_FUNC("registerRaspListeners");

	uint16_t					i;
	MSM_RASP_MediaConnContext  *pMediaConnContext = NULL;
	MSM_STATUS					status = MSM_RASP_STATUS_OK;

	META_PRINT_DEBUG_1("Starting for MCM handle=%u", MCM_handle);

	if ((rasp_event_listener == NULL) || (rasp_free_listener == NULL))
	{
		/* At least one of the notify function is null -
		   return error and don't register */
		status = MSM_RASP_STATUS_INVALID_LISTENER;

		META_PRINT_ERROR_0("registerRaspListeners registeration functions are null");

	}

	if (status == MSM_RASP_STATUS_OK)
	{
		for (i = 0U; i < (uint16_t)(*PMaxContexts); i++)
		{
			if (MediaConnContext[i].media_connection_handle == MCM_handle)
			{
				pMediaConnContext = &(MediaConnContext[i]);

				/* Add new client to the client info array */
				addNewClient(rasp_event_listener,
							 rasp_free_listener,
							 cookie,
							 filter,
							 i,
							 pRasp_handle);
				if (*pRasp_handle == MSM_RASP_INVALID_RASP_HANDLE)
				{
					/* No room for another client for this connection */
					status = MSM_RASP_STATUS_MAX_RASP_HANDLES_EXCEEDED;

					META_PRINT_FATAL_0("registerRaspListeners max client for MCM connection exedded");

				}
				break;
			}
		}

		if (pMediaConnContext == NULL)
		{
			status = MSM_RASP_STATUS_MCM_CONN_NOT_OPEN;

			META_PRINT_ERROR_0("registerRaspListeners invalid MCM handle");
		}

	}


	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS unRegisterRaspListeners(MSM_RASP_HANDLE		rasp_handle)
{
	META_DEBUG_DEFINE_FUNC("unRegisterRaspListeners");
	MSM_RASP_ClientContext	   *pMCMClientContext = NULL;
	MSM_RASP_MediaConnContext  *pMediaConnContext = NULL;
	MSM_STATUS					status = MSM_RASP_STATUS_OK;
	int 						i;
	int 						j;
	XBOOL						bClientExist;

	bClientExist = XFALSE;

	META_PRINT_DEBUG_1("Starting for client handle=0x%x", rasp_handle);

	/* Get MCM connection context and client context */
	getContextByClientHandle(rasp_handle, &pMCMClientContext, &pMediaConnContext);

	if ((pMCMClientContext == NULL) || (pMediaConnContext == NULL))
	{
		META_PRINT_ERROR_1( "unRegisterRaspListeners invalid client handle %u.", rasp_handle);
		status = MSM_RASP_STATUS_INVALID_RASP_HANDLE;
	}


	if (status == MSM_RASP_STATUS_OK)
	{
		/* Remove all events of this clients from the correct RASP */

		for (i = 0; i < ((int)MSM_RASP_EVENT_TYPE_LAST-1); i++)
		{
			for (j = 0; j < MSM_RASP_MAX_PIDS; j++)
			{
				if (pMCMClientContext->requested_RASP_event[i].rasp_event[j].pid != (MSM_RASP_PID)MSM_RASP_INVALID_PID)
				{
					META_PRINT_DEBUG_2("call remRaspEvent with pid %u, rasp_handle %u",
									pMCMClientContext->requested_RASP_event[i].rasp_event[j].pid, rasp_handle);

					if (	remRaspEvent(rasp_handle,
								 pMCMClientContext->requested_RASP_event[i].rasp_event[j].pid,
								 pMCMClientContext->requested_RASP_event[i].rasp_event_type,
								 pMCMClientContext->requested_RASP_event[i].rasp_event[j].rasp_event_mask,
								 pMCMClientContext->requested_RASP_event[i].rasp_event[j].payload_mask)
							!= MSM_RASP_STATUS_OK)
					{
						status = MSM_RASP_STATUS_ERROR;
					}

				}
			}
		}

		/* Remove all client info */
		pMCMClientContext->client_handle		= MSM_RASP_INVALID_RASP_HANDLE;
		pMCMClientContext->rasp_event_listener	= NULL;
		pMCMClientContext->rasp_free_listener	= NULL;
		pMCMClientContext->cookie				= 0U;
		pMCMClientContext->filter				= MSM_RASP_FILTER_INVALID;

		/* If there are no more clients, invalidate the rasp handle */
		for (i = 0; i < (int)MSM_RASP_MAX_RASP_HANDLES; i++)
		{
			if (pMediaConnContext->MCM_client_context[i].client_handle != MSM_RASP_INVALID_RASP_HANDLE)
			{
				bClientExist = XTRUE;
			}
		}
		if (bClientExist == XFALSE)
		{
			META_PRINT_DEBUG_3(
				"unRegisterRaspListeners (con=0x%lx MCM handle=%u) invalidating raspHighConHandle %lu.",
				pMediaConnContext->master_conn_handle,
				pMediaConnContext->media_connection_handle,
				pMediaConnContext->raspHighConHandle);

			pMediaConnContext->raspHighConHandle = (RASP_HIGH_CONTEXT)RASP_NULL_HANDLE;
		}
	}

	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS addRaspEvent(MSM_RASP_HANDLE		rasp_handle,
								  MSM_RASP_PID			pid,
								  MSM_RASP_EVENT_TYPE	rasp_event_type,
								  MSM_RASP_EVENT		rasp_event_mask,
								  MSM_RASP_EVENT		payload_mask)
{
	META_DEBUG_DEFINE_FUNC("addRaspEvent");

	MSM_STATUS					status;
	META_STATUS 				meta_status;
	MSM_RASP_ClientContext	   *pMCMClientContext;
	MSM_RASP_MediaConnContext  *pMediaConnContext;
	int 						i;
	uint16_t					raspIndex;
	XBOOL						PIDAlreadyRequestedByClient;
	XBOOL						PIDAlreadyRequestedForMCM;
	int 						NumOfRequestedPID;

	status = MSM_RASP_STATUS_OK;
	pMCMClientContext = NULL;
	pMediaConnContext = NULL;
	PIDAlreadyRequestedByClient = XFALSE;
	PIDAlreadyRequestedForMCM = XFALSE;
	NumOfRequestedPID = 0;

	META_PRINT_DEBUG_3("Starting for client rasp handle %u event mask %u payload mask %u",rasp_handle,rasp_event_mask,payload_mask);

	/* Get MCM connection context and client context */
	getContextByClientHandle(rasp_handle, &pMCMClientContext, &pMediaConnContext);

	META_GO_SET_ERROR_1((pMCMClientContext != NULL) && (pMediaConnContext != NULL),
						status, MSM_RASP_STATUS_INVALID_RASP_HANDLE,
						"addRaspEvent invalid client handle %u.", rasp_handle);

	/* call meta_rsp the to get the rasp high context handle */
	meta_status = MetaRaspGetRaspHighConHandle (pMediaConnContext->media_connection_handle,
												pMediaConnContext->master_conn_handle,
												&(pMediaConnContext->raspHighConHandle));

	META_GO_SET_ERROR_1(meta_status == META_SUCCESS,
						status, MSM_RASP_STATUS_ERROR,
						"addRaspEvent: failed to get the rasp high context handle (meta_status=%u).", meta_status);

	/* Check if events for this PID and RASP type was already asked by the client */
	getIndexFromRaspType(rasp_event_type, &raspIndex);

	META_GO_SET(raspIndex != INVALID_RASP_TYPE, status, MSM_RASP_STATUS_INVALID_RASP_TYPE);

	for (i = 0; i < MSM_RASP_MAX_PIDS; i++)
	{
		if (pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].pid == pid)
		{
			/* Add this event's masks */
			status =  addMasksToRaspHigh(	(XCONNECTION)pMediaConnContext->media_connection_handle,
											pMediaConnContext->raspHighConHandle,
											pid,
											rasp_event_mask,
											payload_mask);

			if (status == MSM_RASP_STATUS_OK)
			{
				pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].rasp_event_mask =
					(pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].rasp_event_mask | rasp_event_mask);
				pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].payload_mask =
					(pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].payload_mask | payload_mask);
			}

			PIDAlreadyRequestedByClient = XTRUE;
			break;
		}
	}

	META_GO((PIDAlreadyRequestedByClient == XFALSE) && (status == MSM_RASP_STATUS_OK));

	/* This is a new PID for this RASP type and client - check that for this
	   MCM connection we did not exceed the maximum requested PID */
	for (i = 0; i < MSM_RASP_MAX_PIDS; i++)
	{
		/* the variable raspIndex was initialized */
		/*lint -save -e644 */
		if (pMediaConnContext->requested_pids[raspIndex].pid[i] == pid)
		/*lint -save +e644 */
		{
			/* PID already used for other client */
			PIDAlreadyRequestedForMCM = XTRUE;
			break;
		}

		else
		{
			if (pMediaConnContext->requested_pids[raspIndex].pid[i] != (MSM_RASP_PID)MSM_RASP_INVALID_PID)
			{
				NumOfRequestedPID++;
			}
		}
	}

	/* PID was never requested for this MCM connection and RASP type by any
	   client - and we reached the maximum number of PID for this connection */
	META_GO_SET_ERROR_0((PIDAlreadyRequestedForMCM == XTRUE) || (NumOfRequestedPID != MSM_RASP_MAX_PIDS),
						status, MSM_RASP_STATUS_MAX_PIDS_EXCEEDED,
						"addRaspEvent maximum PIDs exceeded");

	if (PIDAlreadyRequestedForMCM == XFALSE)
	{
		/* Add PID to MCM connection context for relevant RASP type */
		for (i = 0; i < MSM_RASP_MAX_PIDS; i++)
		{
			if (pMediaConnContext->requested_pids[raspIndex].pid[i] == (MSM_RASP_PID)MSM_RASP_INVALID_PID)
			{
				pMediaConnContext->requested_pids[raspIndex].pid[i] = pid;
				break;
			}
		}
	}

	/* Add PID information to client */
	for (i = 0; i < MSM_RASP_MAX_PIDS; i++)
	{
		if (pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].pid == (MSM_RASP_PID)MSM_RASP_INVALID_PID)
		{
			/* Found free space - add this event's masks */

			status =  addMasksToRaspHigh(	(XCONNECTION)pMediaConnContext->media_connection_handle,
											pMediaConnContext->raspHighConHandle,
											pid,
											rasp_event_mask,
											payload_mask);

			if (status == MSM_RASP_STATUS_OK)
			{
				pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].pid = pid;
				pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].rasp_event_mask = rasp_event_mask;
				pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].payload_mask = payload_mask;
			}

			break;
		}
	}
META_EXIT_POINT:
	return status;
}


/******************************************************************************
 *
 * addMasksToRaspHigh -- Adds both the event mask and the payload mask to rasp high.
 *
 * This function is called when adding an event for a client. The function handles registering
 * the masks on the rasp high level (NOT msm rasp level) by formating them according to
 * rasp high masks and registering them separately.
 * If the masks differ, and the payload mask isn't empty, two calls will be made to rasp high
 * Once for the event mask and once for the payload mask.
 * Note that if both masks are empty, NO calls to rasp high will be made.
 *
 * INPUTS
 *		raspHighConHandle		Rasp high handle
 *		pid 					Pid for which the masks apply
 *		rasp_event_mask 		The event mask
 *		payload_mask				The payload mask
 *
 * OUTPUTS
 *		returns 			MSM_RASP_STATUS_OK if masks where added without errors
 ******************************************************************************/

static SYSTEM_STATUS addMasksToRaspHigh(	MCM_MEDIACONN_HANDLE	media_connection_handle,
											RASP_HIGH_CONTEXT		raspHighConHandle,
											MSM_RASP_PID			pid,
											MSM_RASP_EVENT			rasp_event_mask,
											MSM_RASP_EVENT			payload_mask)
{
	META_DEBUG_DEFINE_FUNC("addRaspEventMasks");

	MSM_STATUS					status;
	XSTATUS 					RASPStatus;
	MSM_RASP_EVENT				payload_add_mask;
	MSM_RASP_EVENT				event_add_mask;
	XBOOL						bPayloadEmpty;
	XBOOL						bEventMaskEmpty;
	XBOOL						bMasksIdentical;

	status = MSM_RASP_STATUS_OK;

	/* In rasp high, the payload is flagged by the payload mask macro. So we make sure the
		payload mask has it, and the event mask doesn't */
	payload_add_mask = payload_mask | EVENT_MASK_PAYLOAD;
	event_add_mask = rasp_event_mask & (~EVENT_MASK_PAYLOAD);

	bPayloadEmpty = XFALSE;
	bEventMaskEmpty = XFALSE;
	bMasksIdentical = XFALSE;

	META_PRINT_DEBUG_4("Starting for pid = %u, rasp high handle = 0x%lx, event mask = %u, payload mask = %u",
											pid, raspHighConHandle, rasp_event_mask, payload_mask);

	if (!(payload_mask))
	{
		bPayloadEmpty = XTRUE;
	}

	if (!(rasp_event_mask))
	{
		bEventMaskEmpty = XTRUE;
	}

	if (rasp_event_mask == payload_mask)
	{
		bMasksIdentical = XTRUE;
	}

	/* If the masks are identical, adding only the payload mask will suffice
		because the payload will be required anyway for each event in the event mask.
		If the event mask is empty, no need to add it */
	if ( (bMasksIdentical == XFALSE) && (bEventMaskEmpty == XFALSE) )
	{
		/* Call Rasp high to add the event mask without the payload */
		RASPStatus =  RaspAddPidFilter(	(XCONNECTION)media_connection_handle,
										raspHighConHandle,
										(XULONG)pid,
										event_add_mask,
										RASP_EVENT_TYPE);
		META_GO_SET_ERROR_2(RASPStatus == XSTATUS_OK, status,  MSM_RASP_STATUS_ERROR,
							"addRaspEventMasks Can not add pid = %u payload filter to RASP for rasp high handle = 0x%lx",
							pid, raspHighConHandle);
	}

	/* If the payload mask is empty, no need to add it */
	if (bPayloadEmpty == XFALSE)
	{
		/* Call Rasp high to add the payload mask */
		RASPStatus =  RaspAddPidFilter(	(XCONNECTION)media_connection_handle,
										raspHighConHandle,
										(XULONG)pid,
										payload_add_mask,
										RASP_EVENT_TYPE);

		META_GO_SET_ERROR_4(RASPStatus == XSTATUS_OK, status,  MSM_RASP_STATUS_ERROR,
							"addRaspEventMasks Can not add pid = %u payload filter to RASP for rasp high handle = 0x%lx, event mask = %u, payload mask = %u",
							pid, raspHighConHandle, rasp_event_mask, payload_mask);
	}
META_EXIT_POINT:
	return status;
}



/*===========================================================================*/
static SYSTEM_STATUS remRaspEvent(MSM_RASP_HANDLE		rasp_handle,
								  MSM_RASP_PID			pid,
								  MSM_RASP_EVENT_TYPE	rasp_event_type,
								  MSM_RASP_EVENT		rasp_event_mask,
								  MSM_RASP_EVENT		payload_mask)
{
	META_DEBUG_DEFINE_FUNC("remRaspEvent");

	MSM_STATUS					status = MSM_RASP_STATUS_OK;
	META_STATUS 				metaStatus;
	XSTATUS 					RASPStatus;
	MSM_RASP_ClientContext	   *pMCMClientContext = NULL;
	MSM_RASP_MediaConnContext  *pMediaConnContext = NULL;
	int 						i;
	int 						j;
	int 						k;
	uint16_t					raspIndex;
	XBOOL						FoundPID = XFALSE;
	XBOOL						RemovePIDFromConnectionList = XTRUE;
	MSM_RASP_EVENT				RaspEventRequestedByOtherClients = 0U;
	XULONG						finalEventMask;




	/* Get MCM connection context and client context */
	getContextByClientHandle(rasp_handle, &pMCMClientContext, &pMediaConnContext);

	if ((pMCMClientContext == NULL) || (pMediaConnContext == NULL))
	{
		META_PRINT_ERROR_1( "remRaspEvent invalid client handle %u", rasp_handle);
		status = MSM_RASP_STATUS_INVALID_RASP_HANDLE;
	}
	else
	{

		getIndexFromRaspType(rasp_event_type, &raspIndex);

		if (raspIndex != INVALID_RASP_TYPE)
		{
			for (i = 0; i < MSM_RASP_MAX_PIDS; i++)
			{
				if (pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].pid == pid)
				{
					/* Found the required PID to be removed */
					FoundPID = XTRUE;

					/* Check if the requested event to be removed was asked by the client */

					if(pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].rasp_event_mask & rasp_event_mask)
					{

						/* Check if other client for this MCM and RASP requested those events */

						for (j = 0; j < MSM_RASP_MAX_RASP_HANDLES; j++)
						{
							/* Check other clients */
							if (pMediaConnContext->MCM_client_context[j].client_handle != pMCMClientContext->client_handle)
							{
								for (k = 0; k < MSM_RASP_MAX_PIDS; k++)
								{
									if (pMediaConnContext->MCM_client_context[j].requested_RASP_event[raspIndex].rasp_event[k].pid == pid)

									{
										RaspEventRequestedByOtherClients = RaspEventRequestedByOtherClients |
											pMediaConnContext->MCM_client_context[j].requested_RASP_event[raspIndex].rasp_event[k].rasp_event_mask;

									}
								}
							}
						}

						finalEventMask = ((XULONG)rasp_event_mask & ~((XULONG)RaspEventRequestedByOtherClients));

						META_PRINT_DEBUG_4 (
							"calling RaspRemovePidFilter [rasp con 0x%lx], pid = %lu,"
							" event mask = %lu, event type = %d",
							pMediaConnContext->raspHighConHandle, (XULONG)pid, finalEventMask, rasp_event_type);

						RASPStatus = RaspRemovePidFilter(	(XCONNECTION)pMediaConnContext->media_connection_handle,
															pMediaConnContext->raspHighConHandle,
															(XULONG)pid,
															finalEventMask,
															(RASP_INDEXER_EVENT_TYPE)rasp_event_type);
						if (RASPStatus != XSTATUS_OK)
						{
							status = MSM_RASP_STATUS_ERROR;

							META_PRINT_FATAL_0( "MSM_RASP_RemRaspEvent can not remove PID filter from RASP");

						}
						else
						{
							if(pMediaConnContext->raspHighConHandle != (RASP_HIGH_CONTEXT)RASP_NULL_HANDLE)
							{
								metaStatus = MetaRaspRelRaspHighConHandle (	pMediaConnContext->raspHighConHandle,
																			pMediaConnContext->master_conn_handle);
								if (metaStatus != META_SUCCESS)
								{
									META_PRINT_FATAL_1(
										"MetaRaspRelRaspHighConHandle failed, returened status: %s",
										MetaUtlStatusToString(metaStatus));
									status = MSM_RASP_STATUS_ERROR;
								}
							}

							pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].rasp_event_mask =
								pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].rasp_event_mask & ~rasp_event_mask;
							pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].payload_mask =
								pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].payload_mask & ~payload_mask;

							/* check if no more events for this PID */
							if (pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].rasp_event_mask == 0U)
							{
								pMCMClientContext->requested_RASP_event[raspIndex].rasp_event[i].pid = (MSM_RASP_PID)MSM_RASP_INVALID_PID;

								/* If no more clients requested this PID for this connection and RASP -
								   remove it from the MCM connection list */
								for (j = 0; j < MSM_RASP_MAX_RASP_HANDLES; j++)
								{
									for (k = 0; k < MSM_RASP_MAX_PIDS; k++)
									{
										if (pMediaConnContext->MCM_client_context[j].requested_RASP_event[raspIndex].rasp_event[k].pid == pid)
										{
											RemovePIDFromConnectionList = XFALSE;
											break;
										}
									}
								}

							}




							if (RemovePIDFromConnectionList == XTRUE)
							{
								for (j = 0; j < MSM_RASP_MAX_PIDS; j++)
								{
									if (pMediaConnContext->requested_pids[raspIndex].pid[j] == pid)
									{
										pMediaConnContext->requested_pids[raspIndex].pid[j] = (MSM_RASP_PID)MSM_RASP_INVALID_PID;
										break;
									}
								}
							}
						}


						break;
					}

				}
			}

			if (FoundPID == XFALSE)
			{
				status = MSM_RASP_STATUS_INVALID_PID;

				META_PRINT_FATAL_1( "remRaspEvent RASP PID is not set for client %u.",
												rasp_handle);


			}
		}
		else
		{

			status = MSM_RASP_STATUS_INVALID_RASP_EVENT;

			META_PRINT_FATAL_1( "remRaspEvent RASP event for PID is not set for client %u.",
									rasp_handle);
		}
	}

	return status;
}

/******************************************************************************
 *
 * openRecordNotify -- initiates connection information in the Media
 *					   connection context
 *
 * This function is called at the start of Recording. The function
 * initiates all relevant information in the media connection context.
 *
 *
 * INPUTS
 *		masterConHandle 	master context handle
 *		connectionHandle	xconnection/mcm handle
 *		srcUrl
 *
 * OUTPUTS
 *		returns 		META_SUCCESS if found free space for connection,
 *						failure status if not
 *
 ******************************************************************************/

static META_STATUS openRecordNotify (META_CONTEXT			masterConHandle,
									 XCONNECTION			connectionHandle,
									 META_FILE_DIR			srcUrl)
{
	META_DEBUG_DEFINE_FUNC("openRecordNotify");
	META_STATUS 	metaStatus = META_SUCCESS;
	XBOOL			FoundFreeMediaConnContext = XFALSE;
	uint32_t		i;
	int 			j;
	int 			k;


	META_PRINT_DEBUG_2( "msm_rasp openRecordNotify (MCM handle=0x%lx, master handle=0x%lx)...",
				  connectionHandle,
				  masterConHandle);
	/*
	  Get an available MCM Context Descriptor, returning error if none.
	 */

	if (requestSem() == NDS_OS_STATUS_OK)
	{

		for (i = 0U; i < (*PMaxContexts); i++)
		{
			if (MediaConnContext[i].media_connection_handle == MCM_MEDIACONN_HANDLE_INVALID)
			{
				MediaConnContext[i].media_connection_handle = (MCM_MEDIACONN_HANDLE)connectionHandle;
				MediaConnContext[i].master_conn_handle		= masterConHandle;

				for (j = 0; j < ((int)MSM_RASP_EVENT_TYPE_LAST-1); j++)
				{
					for (k = 0; k < MSM_RASP_MAX_PIDS; k++)
					{
						MediaConnContext[i].requested_pids[j].pid[k] = (MSM_RASP_PID)MSM_RASP_INVALID_PID;
					}
				}

				for (j = 0; j < MSM_RASP_MAX_RASP_HANDLES; j++)
				{
					MediaConnContext[i].MCM_client_context[j].client_handle = MSM_RASP_INVALID_RASP_HANDLE;
				}
				FoundFreeMediaConnContext = XTRUE;
				break;
			}
		}

		if (FoundFreeMediaConnContext == XFALSE)
		{
			metaStatus = META_FAILURE;

			META_PRINT_FATAL_1( "OpenRecordNotify can not find free space for new MCM connection %lu.",
												masterConHandle);

		}

		if (releaseSem() != NDS_OS_STATUS_OK)
		{
			META_PRINT_ERROR_1(
					"releaseSem failed for Con 0x%lx",
					masterConHandle);
			metaStatus = META_FAILURE;
			if (FoundFreeMediaConnContext == XTRUE)
			{
				/* We don't need the function's return value, so we ignore it */
				/*lint -save -e534 */
				closeRecordNotify(masterConHandle);
				/*lint +e534 */
			}
		}
	}
	else
	{
		META_PRINT_ERROR_1(
					"requestSem failed for Con 0x%lx",
					masterConHandle);

		metaStatus = META_FAILURE;
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * freeRecordNotify -- free the recording
 *
 * This function is called at the free stage of Recording. It un-register all clients,
 * sends free notification to all clients and cleans all related connection
 * information
 *
 * INPUTS
 *		masterConHandle 		Metadata Context
 *
 * OUTPUTS
 *		returns 			META_SUCCESS if found the master connection,
 *							failure status if not
 ******************************************************************************/
static META_STATUS freeRecordNotify (META_CONTEXT		masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("freeRecordNotify");
	META_STATUS 				metaStatus = META_SUCCESS;
	MSM_RASP_HANDLE 			client_handle;
	MSM_RASP_FREE_LISTENER		rasp_free_listener;
	MSM_RASP_USER_COOKIE		cookie;
	uint32_t					i;
	int 						j;
	int 						k;
	XBOOL						FoundMediaConnContext = XFALSE;


	META_PRINT_DEBUG_1("msm_rasp freeRecordNotify (master handle=0x%lx)...",
				  masterConHandle);

	if (requestSem() == NDS_OS_STATUS_OK)
	{

		/* Should the free and un-registration should be here? */

		for (i = 0U; i < (*PMaxContexts); i++)
		{
			if (MediaConnContext[i].master_conn_handle == masterConHandle)
			{
				/* Un-register all clients */

				for (j = 0; j < MSM_RASP_MAX_RASP_HANDLES; j++)
				{


					rasp_free_listener	= (MediaConnContext[i].MCM_client_context[j]).rasp_free_listener;
					cookie				= (MediaConnContext[i].MCM_client_context[j]).cookie;
					client_handle		= (MediaConnContext[i].MCM_client_context[j]).client_handle;

					if (client_handle != MSM_RASP_INVALID_RASP_HANDLE)
					{

						/* Notify the client about free */
						rasp_free_listener(client_handle, cookie);

						if (unRegisterRaspListeners(client_handle) != MSM_RASP_STATUS_OK)
						{
							META_PRINT_ERROR_1(
								"unRegisterRaspListeners failed for client_handle 0x%x, returning META_FAILURE",
								client_handle);

							metaStatus = META_FAILURE;
						}

					}
				}

				for (j = 0; j < ((int)MSM_RASP_EVENT_TYPE_LAST-1); j++)
				{
					for (k = 0; k < MSM_RASP_MAX_PIDS; k++)
					{
						MediaConnContext[i].requested_pids[j].pid[k] = (MSM_RASP_PID)MSM_RASP_INVALID_PID;
					}
				}

				FoundMediaConnContext = XTRUE;
				break;
			}
		}


		if (FoundMediaConnContext == XFALSE)
		{
			metaStatus = META_FAILURE;

			META_PRINT_FATAL_1( "freeRecordNotify can not find context handle %lu.",
												masterConHandle);

		}

		if (releaseSem() != NDS_OS_STATUS_OK)
		{
			META_PRINT_ERROR_1(
					"releaseSem failed for Con 0x%lx",
					masterConHandle);

			metaStatus = META_FAILURE;
		}

	}
	else
	{
		META_PRINT_ERROR_1(
					"requestSem failed for Con 0x%lx",
					masterConHandle);

		metaStatus = META_FAILURE;
	}

	return metaStatus;

}


/******************************************************************************
 *
 * closeRecordNotify -- stop processing for a recording
 *
 * This function is called at the end of Recording. The function close the
 * descriptor.
 *
 * INPUTS
 *		masterConHandle 		Metadata Context
 *
 * OUTPUTS
 *		returns 			META_SUCCESS if found the master connection,
 *							failure status if not
 ******************************************************************************/

static META_STATUS closeRecordNotify	(META_CONTEXT		masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("closeRecordNotify");
	META_STATUS 				metaStatus = META_SUCCESS;
	uint32_t					i;
	XBOOL						FoundMediaConnContext = XFALSE;


	META_PRINT_DEBUG_1("msm_rasp closeRecordNotify (master handle=0x%lx)...",
				  masterConHandle);

	if (requestSem() == NDS_OS_STATUS_OK)
	{

		/* Should the free and un-registration should be here? */

		for (i = 0U; i < (*PMaxContexts); i++)
		{
			if (MediaConnContext[i].master_conn_handle == masterConHandle)
			{
				MediaConnContext[i].master_conn_handle = META_NULL_HANDLE;
				MediaConnContext[i].media_connection_handle = MCM_MEDIACONN_HANDLE_INVALID;


				FoundMediaConnContext = XTRUE;
				break;
			}
		}


		if (FoundMediaConnContext == XFALSE)
		{
			metaStatus = META_FAILURE;

			META_PRINT_FATAL_1( "closeRecordNotify can not find context handle %lu.",
												masterConHandle);

		}

		if (releaseSem() != NDS_OS_STATUS_OK)
		{
			META_PRINT_ERROR_1(
					"releaseSem failed for Con 0x%lx",
					masterConHandle);

			metaStatus = META_FAILURE;
		}

	}
	else
	{
		META_PRINT_ERROR_1(
					"requestSem failed for Con 0x%lx",
					masterConHandle);

		metaStatus = META_FAILURE;
	}

	return metaStatus;
}



/******************************************************************************
 *
 * AddNewClient -- add new client for specific connection
 *
 * This function add new client to open connection. it initiates the relevant
 * for that client and allocates new handle for that client

 *
 * INPUTS
 *		raspEventListener		pointer to callback function that will be
 *								called when requested RASP event occurs
 *		raspFreeListener		pointer to callback function that will be
 *								called when connection is closed
 *		cookie					The cookie that will be used when
 *								rasp_event_listener and rasp_free_listener
 *								are called
 *		mediaConnContextIndex	The index to the required connection in the
 *								connection array
 *
 * OUTPUTS
 *		pRaspHandle 			new allocated rasp handle
 ******************************************************************************/

static void addNewClient(MSM_RASP_EVENT_LISTENER	raspEventListener,
						 MSM_RASP_FREE_LISTENER 	raspFreeListener,
						 MSM_RASP_USER_COOKIE		cookie,
						 MSM_RASP_FILTER			filter,
						 uint16_t					mediaConnContextIndex,
						 MSM_RASP_HANDLE		   *pRaspHandle)
{
	META_DEBUG_DEFINE_FUNC("addNewClient");

	int 		j;
	int 		k;
	XULONG		i;


	*pRaspHandle = MSM_RASP_INVALID_RASP_HANDLE;

	META_PRINT_DEBUG_0("Starting");

	for (i = 0U; i < (XULONG)MSM_RASP_MAX_RASP_HANDLES; i++)
	{
		if (MediaConnContext[mediaConnContextIndex].MCM_client_context[i].client_handle == MSM_RASP_INVALID_RASP_HANDLE)
		{
			/* Found free space for client */

			MediaConnContext[mediaConnContextIndex].MCM_client_context[i].rasp_event_listener = raspEventListener;
			MediaConnContext[mediaConnContextIndex].MCM_client_context[i].rasp_free_listener = raspFreeListener;
			MediaConnContext[mediaConnContextIndex].MCM_client_context[i].cookie = cookie;
			MediaConnContext[mediaConnContextIndex].MCM_client_context[i].filter = filter;

			for (j = 0; j < ((int)MSM_RASP_EVENT_TYPE_LAST-1); j++)
			{
				for (k = 0; k < MSM_RASP_MAX_PIDS; k++)
				{
					MediaConnContext[mediaConnContextIndex].MCM_client_context[i].requested_RASP_event[j].rasp_event[k].pid = (MSM_RASP_PID)MSM_RASP_INVALID_PID;
				}
			}

			/* Set the 2 high bytes to MCM index and low 2 bytes to client index*/

			*pRaspHandle = (MSM_RASP_HANDLE)
				(((MediaConnContext[mediaConnContextIndex].master_conn_handle & (META_CONTEXT)0xFFFF) << 16)
				| i);


			MediaConnContext[mediaConnContextIndex].MCM_client_context[i].client_handle = *pRaspHandle;

			break;
		}
	}

	META_PRINT_DEBUG_1("Finished for client_handle 0x%x", (*pRaspHandle));

	return;
}



/******************************************************************************
 *
 * GetContextByClientHandle -- Get MCM connection context and client context
 *
 * This function is called to get the MCM connection context and its client
 * context if valid else the contexts are set to NULL.
 * The upper 2 bytes contains the 2 low bytes of master context and the lower
 * 2 bytes contains the client index for that connection
 *
 *
 * INPUTS
 *		raspHandle			client handle
 *
 * OUTPUTS
 *		pMCMClientContext	pointer to client context if client handle valid
 *		pMCMClientContext	pointer to connection context if client handle valid
 *
 ******************************************************************************/
 static void	getContextByClientHandle(MSM_RASP_HANDLE				raspHandle,
										 MSM_RASP_ClientContext 	  **pMCMClientContext,
										 MSM_RASP_MediaConnContext	  **pMediaConnContext)
{
	uint32_t		i;
	uint32_t		mediaConnContextIndex = (*PMaxContexts);
	uint32_t		clientContextIndex;


	*pMCMClientContext = NULL;
	*pMediaConnContext = NULL;

	/* Get the MCM connection context index */
	for (i = 0U; i < (*PMaxContexts); i++)
	{
		if ( ((MediaConnContext[i].master_conn_handle) & (META_CONTEXT)0xFFFF)
			== ((raspHandle >> 16) & (MSM_RASP_HANDLE)(0xFFFF))
			)
		{
			mediaConnContextIndex = i;
			break;
		}
	}

	if (mediaConnContextIndex < (*PMaxContexts))
	{
		/* Media conn context index is valid - now check that the client context is valid */
		clientContextIndex = raspHandle & (MSM_RASP_HANDLE)0xFFFF;

		if ((clientContextIndex < (uint32_t)MSM_RASP_MAX_RASP_HANDLES) &&
			(MediaConnContext[mediaConnContextIndex].MCM_client_context[clientContextIndex].client_handle != MSM_RASP_INVALID_RASP_HANDLE))
		{
			*pMCMClientContext = &(MediaConnContext[mediaConnContextIndex].MCM_client_context[clientContextIndex]);
			*pMediaConnContext = &(MediaConnContext[mediaConnContextIndex]);
		}
	}

	return;
}


/******************************************************************************
 *
 * raspNotify -- callback function to notify about new RASP event
 *
 * This function is called when new RASP event is detected.
 *
 * INPUTS
 *		contextHandle		Metadata Context
 *		pMetaRaspEvent		RASP events
 *
 * OUTPUTS
 ******************************************************************************/
static int raspNotify (META_CONTEXT 		 contextHandle,
							const META_RASP_EVENT	*pMetaRaspEvent)
{
	META_DEBUG_DEFINE_FUNC("raspNotify");

	META_STATUS 				status;
	MSM_RASP_MediaConnContext  *pMedia_conn_context;
	MSM_RASP_EVENT_INFO 		rasp_event_info;
	uint16_t					raspIndex;
	uint32_t					k;
	int 						i;
	int 						j;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	status = META_SUCCESS;
	pMedia_conn_context = NULL;
	raspIndex = INVALID_RASP_TYPE;

	META_PRINT_TRACE_3	("Got notification of event in packet %s, pid=0x%lx, event=0x%lx",
						MetaUtlXi64ToHex(pMetaRaspEvent->packetNumber, hex64Buffer),
						pMetaRaspEvent->pid,
						pMetaRaspEvent->eventDescriptor);

	if (requestSem() != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1("requestSem failed for Con 0x%lx", contextHandle);
		status = META_FAILURE;
	}


	if (status == META_SUCCESS)
	{

		/* Check which one of the clients register to the event */
		for (k = 0U; k < (*PMaxContexts); k++)
		{
			if (MediaConnContext[k].master_conn_handle == contextHandle)
			{
				pMedia_conn_context = &MediaConnContext[k];
				break;
			}
		}

		if (pMedia_conn_context == NULL)
		{
			META_PRINT_ERROR_1("raspNotify invalid contextHandle 0x%lx", contextHandle);
			status = META_FAIL_INVALID_CONTEXT;
		}
	}

	if (META_SUCCESS == status)
	{
		for (i = 0; i < MSM_RASP_MAX_RASP_HANDLES; i++)
		{
			getIndexFromRaspType( (MSM_RASP_EVENT_TYPE)(pMetaRaspEvent->event_type), &raspIndex);

			if (raspIndex != INVALID_RASP_TYPE)
			{
				for (j = 0; j < MSM_RASP_MAX_PIDS; j++)
				{
#ifdef WP410_TEST
					if (pMetaRaspEvent->pid == META_INVALID_PID)
					{
						if ( ( ( (pMedia_conn_context->MCM_client_context[i]).requested_RASP_event[raspIndex].rasp_event[j].rasp_event_mask) & (pMetaRaspEvent->eventDescriptor) ) != 0 )
						{
							/* We don't need the function's return value, so we ignore it */
							/*lint -save -e534 */
							XI64_to_xint64_t(&(pMetaRaspEvent->packetNumber), &(rasp_event_info.packet_number));
							XI64_to_xint64_t(&(pMetaRaspEvent->eventTime), &(rasp_event_info.time));
							/*lint +e534 */

							rasp_event_info.rasp_event_descriptor	= (MSM_RASP_EVENT)(pMetaRaspEvent->eventDescriptor &
											(pMedia_conn_context->MCM_client_context[i]).requested_RASP_event[raspIndex].rasp_event[j].rasp_event_mask);
							rasp_event_info.pid 					= TEST_PID;
							rasp_event_info.pcr32					= (uint32_t)(pMetaRaspEvent->pcr32);

							/* If client requested the payload */

							if (
								(((pMedia_conn_context->MCM_client_context[i]).requested_RASP_event[raspIndex].rasp_event[j].payload_mask)
									& (pMetaRaspEvent->eventDescriptor))
								!= 0U
								)
							{
								rasp_event_info.pPacket_payload = pMetaRaspEvent->pPacketPayload;
								rasp_event_info.payload_length = (uint16_t)pMetaRaspEvent->payloadLength;
							}
							else
							{
								rasp_event_info.pPacket_payload 		= NULL;
								rasp_event_info.payload_length			= 0U;
							}

							/* Check filter settings */
							status = filterCheck(rasp_event_info, &pMedia_conn_context->MCM_client_context[i]);

							if (status == META_SUCCESS)
							{
								(pMedia_conn_context->MCM_client_context[i]).rasp_event_listener(
									(pMedia_conn_context->MCM_client_context[i]).client_handle,
									(pMedia_conn_context->MCM_client_context[i]).requested_RASP_event[raspIndex].rasp_event_type,
									rasp_event_info,
									(pMedia_conn_context->MCM_client_context[i]).cookie);
							}
						}
					}
					else

#endif
					if ((((pMedia_conn_context->MCM_client_context[i]).requested_RASP_event[raspIndex].rasp_event[j].pid == pMetaRaspEvent->pid) &&
						(((pMedia_conn_context->MCM_client_context[i]).requested_RASP_event[raspIndex].rasp_event[j].rasp_event_mask) & (pMetaRaspEvent->eventDescriptor))) != 0)
						{

						/* We don't need the function's return value, so we ignore it */
						/*lint -save -e534 */
						XI64_to_xint64_t(&(pMetaRaspEvent->packetNumber), &(rasp_event_info.packet_number));
						XI64_to_xint64_t(&(pMetaRaspEvent->eventTime), &(rasp_event_info.time));
						/*lint +e534 */

						rasp_event_info.rasp_event_descriptor	= (MSM_RASP_EVENT)(pMetaRaspEvent->eventDescriptor &
										(pMedia_conn_context->MCM_client_context[i]).requested_RASP_event[raspIndex].rasp_event[j].rasp_event_mask);
						rasp_event_info.pid 					= (MSM_RASP_PID)(pMetaRaspEvent->pid);
						rasp_event_info.pcr32					= (uint32_t)(pMetaRaspEvent->pcr32);

						/* If client requested the payload */

						if (
							(((pMedia_conn_context->MCM_client_context[i]).requested_RASP_event[raspIndex].rasp_event[j].payload_mask)
								& (pMetaRaspEvent->eventDescriptor))
							!= 0U
							)
						{
							rasp_event_info.pPacket_payload = pMetaRaspEvent->pPacketPayload;
							rasp_event_info.payload_length = (uint16_t)pMetaRaspEvent->payloadLength;
						}
						else
						{
							rasp_event_info.pPacket_payload 		= NULL;
							rasp_event_info.payload_length			= 0U;
						}

						/* Check filter settings */
						status = filterCheck(rasp_event_info, &pMedia_conn_context->MCM_client_context[i]);

						if (status == META_SUCCESS)
						{
							(pMedia_conn_context->MCM_client_context[i]).rasp_event_listener(
								(pMedia_conn_context->MCM_client_context[i]).client_handle,
								(pMedia_conn_context->MCM_client_context[i]).requested_RASP_event[raspIndex].rasp_event_type,
								rasp_event_info,
								(pMedia_conn_context->MCM_client_context[i]).cookie);
						}
					}
				}
			}
			else
			{
				/* Rivki - What should I return ??? */
			}

		}
	}

	/* We don't need the function's return value, so we ignore it */
	/*lint -save -e534 */
	releaseSem();
	/*lint +e534 */

#ifdef WP410_TEST
	if (bRunTest)
	{
		/* Test only, delete after !!! */
		initRaspTest(pMedia_conn_context->media_connection_handle);
		initIndexerTest(pMedia_conn_context->media_connection_handle);
		bRunTest = XFALSE;
	}
#endif
	return 0;
}

/******************************************************************************
 *
 * filterCheck -- switch case function to handle different filters of the client, and check by them
 *
 * This function is called before initiating callback for a raised event, for the input client.
 * It will call the proper functions according to the clients filter, to determine if callback
 * should be initiated for this event.
 *
 * INPUTS
 *		rasp_event_info 	Raised event
 *		pClientContext		Client registered for this event
 *
 * OUTPUTS
 ******************************************************************************/

static META_STATUS filterCheck (MSM_RASP_EVENT_INFO rasp_event_info, MSM_RASP_ClientContext *pClientContext)
{
	META_DEBUG_DEFINE_FUNC("filterCheck");

	META_STATUS status;
	MSM_RASP_FILTER filter;

	status = META_FAILURE;
	filter = pClientContext->filter;

	META_PRINT_TRACE_1("Checking filter settings for filter=%i", filter);

	switch (filter)
	{
	case MSM_RASP_FILTER_INVALID:
		META_PRINT_ERROR_0("filterCheck invalid filter = invalid");
		status = META_FAILURE;
		break;
	case MSM_RASP_FILTER_NONE:
		status = META_SUCCESS;
		break;
	case MSM_RASP_FILTER_SPLICE_COUNTDOWN_ZERO:
		status = filterSpliceCountdownZero(rasp_event_info, pClientContext);
		break;
	case MSM_RASP_FILTER_LAST:
		META_PRINT_ERROR_0("filterCheck invalid filter = last");
		status = META_FAILURE;
		break;
	default:
		META_PRINT_ERROR_0("filterCheck invalid filter. Unknown type");
		status = META_FAILURE;
		break;
	}

	return (status);
}

/******************************************************************************
 *
 * filterSpliceCountdownZero -- Check event by the filter MSM_RASP_FILTER_SPLICE_COUNTDOWN_ZERO
 *
 * This function is called before initiating callback for a raised event, for the input client,
 * when his registered filter is MSM_RASP_FILTER_SPLICE_COUNTDOWN_ZERO. It checks that the
 * countdown to splice point reached zero, by reading bit masks in the adaptation field of
 * the event's packet payload and returns status META_SUCCESS only if true.
 * Note that splice coutndown can be negative (source:
 * http://en.wikipedia.org/wiki/MPEG_transport_stream#Packet
 * so if other filters on splice countdown are written, note that this one works only because the
 * zero mask is identical for signed and unsigned.
 *
 * INPUTS
 *		rasp_event_info 	Raised event
 *		pClientContext		Client registered for this event
 *
 * OUTPUTS
 *		META_SUCCESS if this is relevant event
 *		META_FAILURE if it is irrelevant event or an error was occurred
 ******************************************************************************/
static META_STATUS filterSpliceCountdownZero (MSM_RASP_EVENT_INFO rasp_event_info, MSM_RASP_ClientContext *pClientContext)
{
	META_DEBUG_DEFINE_FUNC("filterSpliceCountdownZero");

	META_STATUS status;
	uint16_t payload_length;
	const uint8_t *pPacketPayload;
	const uint8_t *pAdaptationFlags;		/* Checks the flags of the adaptation field */
	const uint8_t *pHeader;				/* Checks the packet header */
	const uint8_t *pAdaptationLength;		/* Checks the first byte of the adaptation field which
												represents the length of the adaptation field */
	int countdownOffset;					/* The size of the offset of the count down, which depends
												on the size of the variable size data in the adaptation field */


	status = META_SUCCESS;
	payload_length = rasp_event_info.payload_length;
	pPacketPayload = rasp_event_info.pPacket_payload;

	/* Point the header pointer to the start of the packet */
	pHeader = (const uint8_t *) pPacketPayload;

	/* adding 1 to skip the adaptation field length */
	pAdaptationFlags = (const uint8_t *) (pPacketPayload + MSM_RASP_HEADER_SIZE + 1);

	/* Point the adaptation field length pointer to the start of the adaptation field,
		which is right after the header */
	pAdaptationLength = pPacketPayload + MSM_RASP_HEADER_SIZE;

	/* Point the countdown pointer to the end of the constant size part of the adaptation
		field. Which is located (the size of the header + the first part of the adaptation field)
		from the start of the packet.
		Later it will be advanced by offset to jump over variable length parts of the adaptation field */
	countdownOffset = MSM_RASP_HEADER_SIZE + MSM_RASP_ADAPTATION_FIELD_SIZE;

	META_PRINT_DEBUG_1("Filtering event for client_handle 0x%x", pClientContext->client_handle);

	/* This probably means that the client registered for event mask different from payload mask.
		The client shouldn't do this - incorrect usage for this filter */
	META_GO_SET_ERROR_1((payload_length != 0U) && (pPacketPayload != NULL),
						status, META_FAILURE,
						"filterSpliceCountdownZero got empty payload while filter requires payload. client_handle 0x%x won't get callback",
						pClientContext->client_handle);

	/* If there is no adaptation field, we don't have countdown and no need for further checks	*/
	META_GO_SET_WARN_2( (*(pHeader + MSM_RASP_HEADER_SIZE - 1)) & MSM_RASP_PARSE_ADAPTATION_FIELD_CONTROL ,
						status, META_FAILURE,
						"No adaptation field. Mask=0x%x, Pointer value=0x%x",
						MSM_RASP_PARSE_ADAPTATION_FIELD_CONTROL,
						*(pHeader + MSM_RASP_HEADER_SIZE - 1));

	/* If the adaptation field length is zero, we don't have countdown and no need for further checks  */
	META_GO_SET_WARN_0( (*pAdaptationLength) != 0U,
						status, META_FAILURE,
						"Adaptation field lenght is zero");

	/* If the splicing point flag is not set, we don't have countdown and no need for further checks  */
	META_GO_SET_WARN_2( (*pAdaptationFlags) & MSM_RASP_PARSE_SPLICING_POINT,
						status, META_FAILURE,
						"Splicing point flag not set. Mask=0x%x, Pointer value=0x%x",
						MSM_RASP_PARSE_SPLICING_POINT, (*pAdaptationFlags));

	/* Jumping over irrelevant data bytes in the adaptation field, which appear before the countdown,
		to get to the countdown location */
	/* Jump over the static size first part of the adaptation field (always) */
	/* countdownOffset += MSM_RASP_ADAPTATION_FIELD_SIZE; !!! */

	/* Check to jump over PCR data */
	if ( (*pAdaptationFlags) & MSM_RASP_PARSE_PCR )
	{
		META_PRINT_TRACE_2("Jumping over PCR data. Mask=0x%lx, Pointer value=0x%lx",
			MSM_RASP_PARSE_PCR, (*pAdaptationFlags));

		countdownOffset += MSM_RASP_PCR_DATA_SIZE;
	}

	/* Check to jump over OPCR_FLAG data */
	if ( (*pAdaptationFlags) & MSM_RASP_PARSE_OPCR )
	{
		META_PRINT_TRACE_2("Jumping over OPCR data. Mask=0x%lx, Pointer value=0x%lx",
			MSM_RASP_PARSE_OPCR, (*pAdaptationFlags));

		countdownOffset += MSM_RASP_OPCR_DATA_SIZE;
	}

	/* Check that we are in limits of the payload and adaptation field (sanity) */
	META_GO_SET_ERROR_3( payload_length >= countdownOffset,
						status, META_FAILURE,
						"filterSpliceCountdownZero countdownOffset %i out of payload length %u client_handle 0x%x",
						countdownOffset, payload_length, pClientContext->client_handle);

	META_GO_SET_ERROR_3( (*pAdaptationLength) >= (countdownOffset - MSM_RASP_HEADER_SIZE -1), /*removing 1, since Adaptation Field Length should not be counted */
						status, META_FAILURE,
						"filterSpliceCountdownZero countdownOffset %i out of adaptation field length %u client_handle 0x%x",
						countdownOffset, (*pAdaptationLength), pClientContext->client_handle);

	/* Jump the pointer of countdown by offset, and check if the countdown is zero or not */
	META_PRINT_TRACE_1("Checking countdown, offset=%d", countdownOffset);

	/* Check if countdown non zero */
	if ( (*(pPacketPayload + countdownOffset)) != MSM_RASP_SPLICE_COUNTDOWN_ZERO )
	{
		META_PRINT_DEBUG_1("Countdown non zero, countdown=0x%x", *(pPacketPayload + countdownOffset));
		status = META_FAILURE;
	}
META_EXIT_POINT:
	return (status);
}

/******************************************************************************/

static int32_t requestSem(void)
{

	return (int32_t)(NDS_OS_RequestSemaphore (Msm_rasp_semaphore));
}

/******************************************************************************/

static int32_t releaseSem(void)
{

	return (int32_t)(NDS_OS_ReleaseSemaphore (Msm_rasp_semaphore));

}

/******************************************************************************
 *
 * GetRaspTypeFromIndex -- Get RASP type
 *
 *
 * INPUTS
 *		eventIndex		Index of the RASP type
 *
 * OUTPUTS
 *		pRaspType	RASP type
 ******************************************************************************/
static void getRaspTypeFromIndex(uint16_t eventIndex, MSM_RASP_EVENT_TYPE *pRaspType)
{
	switch (eventIndex)
	{
	case 0:
		*pRaspType = MSM_RASP_EVENT_TYPE_RASP;
		break;
	default:
		*pRaspType = MSM_RASP_EVENT_TYPE_INVALID;
		break;
	}
	return;
}


/******************************************************************************
 *
 * GetIndexFromRaspType -- Get index to the relevant RASP array for the client.
 *						   RASP arrays are ordered according to their type. This
 *						   is correct for each client in each connection
 *
 * INPUTS
 *		raspType	RASP type
 *
 * OUTPUTS
 *		pIndex		Index of the RASP type
 ******************************************************************************/
static void getIndexFromRaspType(MSM_RASP_EVENT_TYPE raspType, uint16_t *pIndex)
{

	switch (raspType)
	{
		case MSM_RASP_EVENT_TYPE_RASP:
			*pIndex = 0U;
			break;
		default:
			*pIndex = INVALID_RASP_TYPE;
			break;
	}
	return;
}

