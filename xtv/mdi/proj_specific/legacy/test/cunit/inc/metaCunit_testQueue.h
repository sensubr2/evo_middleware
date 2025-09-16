/*===========================================================================*/
/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/*===========================================================================*/

#ifndef _INC_META_CUNIT_TEST_QUEUE
#define _INC_META_CUNIT_TEST_QUEUE

#ifdef _MSC_VER
#include <windows.h>
#endif

#include "xtvtypes.h"
#include "ndstypes.h"
#include "meta_def.h"
#include "raspldi.h"
#include "xtt048_stub.h"
#include "meta_ext_rasp.h"

#define	MAX_EVENTS_PER_QUEUE	20

/******************** TYPE DEFINITIONS ****************************************/

typedef enum TEST_VAR_TYPE_ 
{
	INVALID_TEST_VAR,
    PMT_VAR,
    FIXED_DATA_VAR,
	NUM_OF_TEST_VARS
} TEST_VAR_TYPE;

typedef struct _TEST_VAR
{
	TEST_VAR_TYPE	varType;
	void			*pVarData;
	int				varDataLength;
} TEST_VAR;

enum
{
	EVENT_NOT_INIT,
/* Notifications */
	EVENT_REC_START_NOTIFY,
	EVENT_REC_ERROR_NOTIFY,
	EVENT_REC_STOP_NOTIFY,
	EVENT_PLAY_PMT_NOTIFY,
	EVENT_PLAY_ERROR_NOTIFY,
	EVENT_PLAY_RANGE_NOTIFY,
	EVENT_PLAY_CUT_NOTIFY,
/*CA stubs - ca_meta.h - will read from xmdVerTaskTestQueue*/
	EVENT_METACA_CONTROL_FUNC,
	EVENT_METACA_CONTROL_PKT_READY,
	EVENT_METACA_EXT_CONTROL_FUNC,
	EVENT_METACA_PREPARE_CW,
	EVENT_METACA_APPLY_CW,
	EVENT_METACA_REC_GET_FIXED_DATA,
	EVENT_METACA_PLAY_GIVE_FIXED_DATA,
/* RASP stubs – raspldi.h - will read from raspHighTaskTestQueue */
	EVENT_RASPLDI_RESET,
	EVENT_RASPLDI_CONFIGURE,
	EVENT_RASPLDI_SET_EVENT_MASK,
	EVENT_RASPLDI_GET_EVENT_MASK,
	EVENT_RASPLDI_SET_EVENT_NOTIFY_FUNC,
	EVENT_RASPLDI_SET_OVERFLOW_FUNC,
	EVENT_RASPLDI_GET_CAPS,
	EVENT_RASPLDI_START,
	EVENT_RASPLDI_GET_TIMER_AND_PKT,
	EVENT_RASPLDI_GET_TS_PAYLOAD,
/* MW stubs - will read from TestQueue */
	EVENT_XMW_CONN_GET_FROM_TAG,
	EVENT_XMW_CONN_GET_STREAM_COMP_INFO,
	EVENT_XMW_TIME_GET_CURRENT,
	EVENT_GET_RASP_EVENT
};

/*	events to write to queue, the parameters are as followed (will be set by the test):
	- expected params	(i.e. - checking that the "in-param/s" of 
						the passive call is what we ecpected to be)
	- values to give	(i.e. - setting the "out-params" of the passive call)
	- Return value
*/

/*	It is disabled since at the point where we set this event - we don't know 
	the conHandle yet (metaStartRecord was not called yet)
typedef struct _REC_START_NOTIFY_EVENT
{
	META_CONTEXT		contextHandle;
} REC_START_NOTIFY_EVENT;
*/

typedef struct _REC_ERROR_NOTIFY_EVENT
{
	META_CONTEXT		contextHandle;
} REC_ERROR_NOTIFY_EVENT;

typedef struct _REC_STOP_NOTIFY_EVENT
{
	META_CONTEXT		contextHandle;
} REC_STOP_NOTIFY_EVENT;

typedef struct _PLAY_PMT_NOTIFY_EVENT
{
	META_CONTEXT		contextHandle;
	char				*pPmtData;
	int					pmtDataLength;
} PLAY_PMT_NOTIFY_EVENT;

typedef struct _PLAY_ERROR_NOTIFY_EVENT
{
	META_CONTEXT		contextHandle;
} PLAY_ERROR_NOTIFY_EVENT;

typedef struct _PLAY_RANGE_NOTIFY_EVENT
{
	META_CONTEXT		contextHandle;
	META_PACKET_NUM		rangeStartPktNum;
	META_PACKET_NUM		rangeEndPktNum;
} PLAY_RANGE_NOTIFY_EVENT;

typedef struct _PLAY_CUT_NOTIFY_EVENT
{
	META_CONTEXT		contextHandle;
	META_PACKET_NUM		cutPacketNumber;
	META_TIME			cutTime;
} PLAY_CUT_NOTIFY_EVENT;
/*
typedef struct _METACA_CONTROL_FUNC_EVENT
{
} METACA_CONTROL_FUNC_EVENT;

typedef struct _METACA_CONTROL_PKT_READY_EVENT
{
} _METACA_CONTROL_PKT_READY_EVENT;

typedef struct _METACA_EXT_CONTROL_FUNC_EVENT
{
} METACA_EXT_CONTROL_FUNC_EVENT;
*/

typedef struct _METACA_PREPARE_CW_EVENT
{
	XULONG				playVerContextHandle;
	XUSHORT				ecmPid;
	int					pecmPolarity;
	META_PACKET_NUM		pecmPacketNum;
	NDS_BYTE			indexInfo;
	int					retValue;
} METACA_PREPARE_CW_EVENT;

typedef struct _METACA_APPLY_CW_EVENT
{
	XULONG				playVerContextHandle;
	XUSHORT				ecmPid;
	int					pecmPolarity;
	META_PACKET_NUM		pecmPacketNum;
	NDS_BYTE			indexInfo;
} METACA_APPLY_CW_EVENT;

typedef struct _METACA_PLAY_GIVE_FIXED_DATA_EVENT
{
	NDS_ULONG		x_connection;
    NDS_ULONG		context_handle;	/* currently not initialised or checked */
	NDS_BYTE		*data;
	int				data_length;
    NDS_BYTE		*tag;			/* currently not initialised or checked */
	int				tag_length;		/* currently not initialised or checked */
	int				retValue;
} METACA_PLAY_GIVE_FIXED_DATA_EVENT;

typedef struct _METACA_REC_GET_FIXED_DATA_EVENT
{
	NDS_ULONG		x_connection;
	NDS_ULONG		context_handle;	/* currently not initialised or checked */
	NDS_BYTE		*data;
	int				data_length;
	int				retValue;
} METACA_REC_GET_FIXED_DATA_EVENT;

typedef struct _RASPLDI_RESET_EVENT
{
	XCONNECTION		    connectionHandle;
	XSTATUS				retValue;
} RASPLDI_RESET_EVENT;

typedef struct _RASPLDI_CONFIGURE_EVENT
{
	XCONNECTION		    connectionHandle;
	TRIGGER_EXECUTOR	triggerExecuter;
	XUSHORT				eventHighWatermark;
	XUSHORT				timeHighWatermark;
	F_RASP_EV_MASK		pidIndependentEvents;
	XSTATUS				retValue;
} RASPLDI_CONFIGURE_EVENT;

typedef struct _RASPLDI_SET_EVENT_MASK_EVENT
{
	XCONNECTION			connectionHandle;
    XUSHORT				pid;
    F_RASP_EV_MASK		EventMask;
    F_RASP_EV_MASK		PayloadMask;
	XSTATUS				retValue;
} RASPLDI_SET_EVENT_MASK_EVENT;

/*
typedef struct _RASPLDI_GET_EVENT_MASK_EVENT
{
} RASPLDI_GET_EVENT_MASK_EVENT;
*/

typedef struct _RASPLDI_SET_EVENT_NOTIFY_FUNC_EVENT
{
	XCONNECTION		    connectionHandle;
	XSTATUS				retValue;
} RASPLDI_SET_EVENT_NOTIFY_FUNC_EVENT;

typedef struct _RASPLDI_SET_OVERFLOW_FUNC_EVENT
{
	XCONNECTION		    connectionHandle;
	XSTATUS				retValue;
} RASPLDI_SET_OVERFLOW_FUNC_EVENT;

/*
typedef struct _RASPLDI_GET_CAPS_EVENT
{
} RASPLDI_GET_CAPS_EVENT;
*/

typedef struct _RASPLDI_START_EVENT
{
	XCONNECTION		    connectionHandle;
	XSTATUS				retValue;
} RASPLDI_START_EVENT;

typedef struct _RASPLDI_GET_TIMER_AND_PKT_EVENT
{
	XCONNECTION		    connectionHandle;
	XSTATUS				retValue;
} RASPLDI_GET_TIMER_AND_PKT_EVENT;

/*
typedef struct _RASPLDI_GET_TS_PAYLOAD
{
} RASPLDI_GET_TS_PAYLOAD;
*/

typedef struct _XMW_CONN_GET_FROM_TAG_EVENT
{
	XCONNECTION		    connectionHandle;
	XSTATUS				retValue;
} XMW_CONN_GET_FROM_TAG_EVENT;

typedef struct _XMW_CONN_GET_STREAM_COMP_INFO_EVENT
{
	XCONNECTION					connectionHandle;
    MW_STREAM_COMPONENT_REF 	componentRef;
    XBOOL        				bIsRunning;
    XSTREAM_COMPONENT_INFO		componentInfo;
	XSTATUS						retValue;
} XMW_CONN_GET_STREAM_COMP_INFO_EVENT;

typedef struct _XMW_TIME_GET_CURRENT_EVENT
{
	XTIME			currentTime;
	XSTATUS			retValue;
} XMW_TIME_GET_CURRENT_EVENT;

typedef struct _GET_RASP_EVENT_EVENT
{
	META_EXT_RASP_HANDLE		raspHandle;
	META_EXT_RASP_USER_COOKIE	cookie;
} GET_RASP_EVENT_EVENT;


typedef struct _QUEUE_EVENT
{
	int	eventId;
	union
	{
		REC_ERROR_NOTIFY_EVENT				recErrorNotifyEvent;
		REC_STOP_NOTIFY_EVENT				recStopNotifyEvent;
		PLAY_PMT_NOTIFY_EVENT				playPmtNotifyEvent;
		PLAY_ERROR_NOTIFY_EVENT				playErrorNotifyEvent;
		PLAY_RANGE_NOTIFY_EVENT				playRangeNotifyEvent;
		PLAY_CUT_NOTIFY_EVENT				playCutNotifyEvent;
/*
		METACA_CONTROL_FUNC_EVENT			metacaControlFuncEvent;
		METACA_CONTROL_PKT_READY_EVENT		metacaControlPktReadyEvent;
*/		METACA_APPLY_CW_EVENT				metacaApplyCwEvent;
		METACA_PREPARE_CW_EVENT				metacaPrepareCwEvent;
		METACA_PLAY_GIVE_FIXED_DATA_EVENT	metacaPlayGiveFixedDataEvent;
		METACA_REC_GET_FIXED_DATA_EVENT		metacaRecGetFixedDataEvent;

		RASPLDI_RESET_EVENT						raspldiResetEvent;
		RASPLDI_CONFIGURE_EVENT					raspldiConfigureEvent;
		RASPLDI_SET_EVENT_MASK_EVENT			raspldiSetEventMask;
/*		RASPLDI_GET_EVENT_MASK_EVENT			raspldiGetEventMask;	*/
		RASPLDI_SET_EVENT_NOTIFY_FUNC_EVENT		raspldiSetEventNotifyFunc;
		RASPLDI_SET_OVERFLOW_FUNC_EVENT			raspldiSetOverflowFuncEvent;
/*		RASPLDI_GET_CAPS_EVENT					raspldiGetCapsEvent;	*/
		RASPLDI_START_EVENT						raspldiStartEvent;
		RASPLDI_GET_TIMER_AND_PKT_EVENT			raspldiGetTimerAndPktEvent;
/*		RASPLDI_GET_TS_PAYLOAD_EVENT			raspldiGetTsPayloadEvent;	*/
		
		XMW_CONN_GET_FROM_TAG_EVENT				xmwConnGetFromTagEvent;
		XMW_CONN_GET_STREAM_COMP_INFO_EVENT		xmwConnGetStreamCompInfoEvent;
		XMW_TIME_GET_CURRENT_EVENT				xmwTimeGetCurrentEvent;
		GET_RASP_EVENT_EVENT					getRaspEventEvent;
	}				perEventData;
} QUEUE_EVENT;

typedef	XULONG	META_QUEUE_HANDLE;
typedef	XULONG	META_PASSIVE_HANDLE;

/* to be used as indexes in the queue's global array */
enum
{
	TEST_QUEUE,
	XMD_VER_TASK_TEST_QUEUE,
	PLAY_POSITION_TASK_TEST_QUEUE,
	RASP_HIGH_TASK_TEST_QUEUE,
	INVALID_QUEUE
};

enum
{
	FN_REC_STOP_NOTIFY_QUEUE_TO_READ_FROM,
	FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
	GET_FROM_TAG_QUEUE_TO_READ_FROM,
	GET_STREAM_COMP_INFO_QUEUE_TO_READ_FROM,
	NUM_OF_SHARED_QUEUES					/*	Numebr of passive calls the can 
												write/read to/from more than 
												one queue	
											*/
};


static const char		*queueNametoStrings[]	= {"TEST_QUEUE",
												   "XMD_VER_TASK_TEST_QUEUE",
												   "PLAY_POSITION_TASK_TEST_QUEUE",
												   "RASP_HIGH_TASK_TEST_QUEUE"};
static const char		*eventNameToString[]	= {"EVENT_NOT_INIT",
												   /* Notifications */
												   "EVENT_REC_START_NOTIFY",
												   "EVENT_REC_ERROR_NOTIFY",
												   "EVENT_REC_STOP_NOTIFY",
												   "EVENT_PLAY_PMT_NOTIFY",
												   "EVENT_PLAY_ERROR_NOTIFY",
												   "EVENT_PLAY_RANGE_NOTIFY",
												   "EVENT_PLAY_CUT_NOTIFY",
												   /*CA stubs - ca_meta.h - will read from xmdVerTaskTestQueue*/
												   "EVENT_METACA_CONTROL_FUNC",
												   "EVENT_METACA_CONTROL_PKT_READY",
												   "EVENT_METACA_EXT_CONTROL_FUNC",
												   "EVENT_METACA_PREPARE_CW",
												   "EVENT_METACA_APPLY_CW",
												   "EVENT_METACA_REC_GET_FIXED_DATA",
												   "EVENT_METACA_PLAY_GIVE_FIXED_DATA",
												   /* RASP stubs – raspldi.h - will read from raspHighTaskTestQueue */
												   "EVENT_RASPLDI_RESET",
												   "EVENT_RASPLDI_CONFIGURE",
												   "EVENT_RASPLDI_SET_EVENT_MASK",
												   "EVENT_RASPLDI_GET_EVENT_MASK",
												   "EVENT_RASPLDI_SET_EVENT_NOTIFY",
												   "EVENT_RASPLDI_SET_OVERFLOW_FUNC",
												   "EVENT_RASPLDI_GET_CAPS",
												   "EVENT_RASPLDI_START",
												   "EVENT_RASPLDI_GET_TIMER_AND_PKT",
												   "EVENT_RASPLDI_GET_TS_PAYLOAD",
												   /* MW stubs - will read from TestQueue */
												   "EVENT_XMW_GET_FROM_TAG",
												   "EVENT_XMW_GET_STREAM_COMP_INFO",
												   "EVENT_XMW_GET_CURRENT",
												   "EVENT_GET_RASP_EVENT"};

/******************* GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Initialize the testQueue module.
 *
 *	@return META_SUCCESS if initialization successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS McQInit();

/*===========================================================================*/
/** @brief Acquire synchTestSem Semaphore
 *
 *   This function acquires the synchTestSem semaphore.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS McQAcquireSynchTestSem(void);

/*===========================================================================*/
/** @brief Release synchTestSem Semaphore
 *
 *   This function releases the synchTestSem semaphore.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS McQReleaseSynchTestSem(void);

/*===========================================================================*/
/** @brief Write an event to a specific queue
 *
 *	 @param[in]   queueHandle   queue handle - an index to the queue's 
 *								global array
 *	 @param[in]   pEventQueue	an event to write to queue
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS McQWriteEventToQueue(META_QUEUE_HANDLE		queueHandle, 
								  QUEUE_EVENT			*pEventQueue);

/*===========================================================================*/
/** @brief Retrieve an event from a specific queue
 *
 *	 @param[in]   queueHandle   queue handle - an index to the queue's 
 *								global array
 *	 @param[out]  pEventQueue   first event in the queue
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS McQReadEventFromQueue(META_QUEUE_HANDLE	queueHandle, 
								   QUEUE_EVENT			*pEventQueue);

/*===========================================================================*/
/** @brief Check if all queues are empty (i.e no events in queue)
 *			Assuming semaphore is already acquired
 *
 *	 @param[out]  *pQueueEmpty	Will only be initialized in case META_SUCCESS
 *								was returned
 *								XTRUE  - if all queues are empty
 *								XFALSE - if all queues are not empty
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS	McQAreAllQueuesEmpty(XBOOL		*pQueueEmpty);

/*****************************************************************************/
/** @brief Sets aPassiveCallQueueToReadFrom for a specific Passive call, with
 *	the relevant queue
 *
 *	@param[in]   passiveCallHandle	passive call handle - an index to 
 *									the aPassiveCallQueueToReadFrom
 *
 *	@param[in]   queueHandle	queue handle - an index to the queue's 
 *								global array
 *
/*****************************************************************************/
META_STATUS McQSetPassiveCallQueueToReadFrom(
									META_PASSIVE_HANDLE	passiveCallHandle,
									META_QUEUE_HANDLE	queueHandle);

/*****************************************************************************/
/** @brief Gets the relevant queue to read from, for a specific Passive call
 *
 *	@param[in]   passiveCallHandle	passive call handle - an index to 
 *									the aPassiveCallQueueToReadFrom
 *
 *	@param[out]  *pQueueHandle		queue handle - an index to the queue's 
 *									global array
 *
/*****************************************************************************/
META_STATUS McQGetPassiveCallQueueToReadFrom(
									META_PASSIVE_HANDLE	passiveCallHandle,
									META_QUEUE_HANDLE	*pQueueHandle);


/*****************************************************************************/
/** @brief Print all queues
 *
 *
/*****************************************************************************/
META_STATUS McQPrintAllTestQueues();

/*****************************************************************************/
/** @brief Print the events from a specific queue
 *
 *	 @param[in]   queueHandle   queue handle - an index to the queue's 
 *								global array
 *
/*****************************************************************************/
META_STATUS McQPrintTestQueue(META_QUEUE_HANDLE	queueHandle);

/** @} 
    * End of group belonging
    */


#endif  /* _INC_META_CUNIT_TEST_QUEUE */

