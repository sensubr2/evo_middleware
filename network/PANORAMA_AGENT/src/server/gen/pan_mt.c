/*
	Copyright (c) NDS Limited 2009

	P R O P R I E T A R Y  & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

/*===========================================================================*\
	PANOARAMA main thread functions
\*===========================================================================*/


/*****************************************************************************\
  Include files
\*****************************************************************************/
#include <time.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "pan_main.h"
#include "pan_common.h"
#include "pan_mt.h"

#include "pan_utils.h"
#include "pan_conf.h"
#include "dcf.h"

#include "systemitc_api.h"
#include "panos.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/
#define PAN_MT_THREAD_NAME			"PAN_MT"

/* definition of message ID in internal message queue */
typedef uint32_t INTERNAL_MSG_ID;

#define INTERNAL_MSG_ID_Undef			(0U)
#define INTERNAL_MSG_ID_CallMeDataRef	(1U)
#define INTERNAL_MSG_ID_CallMeDataVal	(2U)
#define INTERNAL_MSG_ID_Last			(3U)


/* maximum concurrent delay requests */
#define NUM_DELAYS						(10u)

/* entry for delay request info */
typedef struct DELAY_INFO_TAG {
	PAN_MT_DELAYED_CALL_H delay_handle;	/* delay handle */
	struct timespec timeout;	/* clock timeout */
	PAN_MT_CB cb;				/* callback to be called, when timeout */
	void *data;					/* data to pass, when cb is called */
	bool by_val;				/* was data passed vy val */
	const char * func_name;
	bool cancel;
} DELAY_INFO;

/* ms to be added to current time, when checking ellapsed timeout */
#define GRACE_TIMEOUT_MS (5U)

/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS PAN_MT_ThreadCreate(PANOS_SEM_t *sem);


static void* PanMtMain(void* args);
static void HandleThreadEvent (void);

static void FreeDelayEntry(DELAY_INFO *p_delay_info);
static void InitDelayList (void);
static void CallDelayedCb (void);
static int GetNextTimeout (void);

static SYSTEM_STATUS DelayedCallRequest(
						PAN_MT_CB cb,
						const void *data,
						size_t dataLen,
						uint32_t delayMs,
						bool by_val,
						/* out */ PAN_MT_DELAYED_CALL_H *pDelayH,
						const char * func_name);
static void dummyCallMe(void* data);


bool IN_MT(void);
/******************************************************************************\
  \Variables
\******************************************************************************/

/* PAN MT segment */
static PANOS_LOG_segHandle_t seg_panMt = 0U;

/* PAN thread handle */
static SYSTEMUTIL_THR_Thread_t g_pan_main_thread;

/* PAN ITC queue */
static SYSTEMITC_API_QUEUE g_pan_itc_queue_main;

/* array saving delay requests info  */
static DELAY_INFO delay_list[NUM_DELAYS];

/* delay handle counter */
static PAN_MT_DELAYED_CALL_H g_delay_handle = 0U;

/* loop timestamp */
static struct MainLoopData{
	PANOS_SEM_t termSem;
} mainLoopData;

static bool initFlag = false;
bool IN_MT(void)
{
    bool ret = false;
	SYSTEMUTIL_THR_Thread_t tmp;
	tmp = SYSTEMUTIL_THR_Self();
    if (SYSTEMUTIL_STATUS_OK ==  SYSTEMUTIL_THR_Equal(&tmp, &g_pan_main_thread))
    {
        ret = true;
    }
    return ret;
}


/******************************************************************************\
  \Functions bodies
\******************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS PAN_MT_Init(void)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	int ret;
	PANOS_SEM_t sem = {.pSem = NULL};
		
	PANOS_DECLARE_FUNCTION("PAN_MT_Init");

	E_SET(false == initFlag, stat, PAN_STATUS_FAILURE);

	initFlag = true;
	ret = PANOS_SEM_Create(&sem,"pan_init_sem", 0); E_SET(ret==0, stat, PAN_STATUS_FAILURE);
	/* create main thread */
	stat = PAN_MT_ThreadCreate(&sem); E_AB(stat);
	PANOS_LOG_INFO("waiting for signal from PAN-MT");
	ret = PANOS_SEM_Wait(&sem); E_SET(ret==0, stat, PAN_STATUS_FAILURE);

	stat = PAN_STATUS_OK;
E_EXIT:

	(void)PANOS_SEM_Destroy(&sem);

	return stat;
}

/*===========================================================================*/
static SYSTEM_STATUS PAN_MT_InitOnCurrentThread_mt(void * nothing)
{
	SYSTEM_STATUS status = PAN_STATUS_FAILURE;
	PANOS_DECLARE_FUNCTION("PAN_MT_InitOnCurrentThread");
	E_CND(false == initFlag);
	initFlag = true;
	PanMtMain(NULL);
	status = PAN_STATUS_OK;
E_EXIT:
	return status;
}

SYSTEM_STATUS PAN_MT_InitOnCurrentThread(void)
{
	return PAN_MT_Deasnychronize(PAN_MT_InitOnCurrentThread_mt, NULL);
}

/*===========================================================================*/
void PAN_MT_Term(void)
{
	void* thr_return;
	
	PANOS_DECLARE_FUNCTION("PAN_MT_Term");

	(void)PANOS_SEM_Post(&(mainLoopData.termSem));
	(void)PAN_MT_CallByRef(dummyCallMe, NULL);

	/* wait until main thread has exited */
	(void)SYSTEMUTIL_THR_Join(&g_pan_main_thread,&thr_return);
	SYSTEMUTIL_THR_Term();

	memset(&mainLoopData, 0, sizeof(mainLoopData));

	initFlag = false;
}


/*===========================================================================*/
SYSTEM_STATUS PAN_MT_CallByRef_debug(PAN_MT_CB cb, const void *data, const char * func_name)
{
	SYSTEM_STATUS stat = PAN_STATUS_FAILURE;
	
	uint8_t buf[sizeof(cb)+ sizeof(void*) + sizeof(char*)];
	uint8_t *pWrite = buf;
	
	PANOS_DECLARE_FUNCTION("PAN_MT_CallByRef");

	PANOS_SEG_INFO(seg_panMt, "start. func=%s, data=%p", func_name, data);
	
	E_CND (cb != NULL);
	
	(void)memcpy(pWrite, &func_name, sizeof(func_name));
	pWrite += sizeof(func_name);
	/* copy cb */
	(void)memcpy(pWrite, &cb, sizeof(cb));
	pWrite += sizeof(cb);
	
	/* copy data pointer */
	if (data != NULL) {
	(void)memcpy(pWrite, &data, sizeof(data));
	}
	else
	{
	(void)memset(pWrite, 0, sizeof(data));
	}
	pWrite += sizeof(data);

	stat = SYSTEMITC_API_PostEvent (&g_pan_itc_queue_main, INTERNAL_MSG_ID_CallMeDataRef, buf, sizeof(buf));
	E_AB(stat);

	stat = PAN_STATUS_OK;
	
E_EXIT:

	PANOS_SEG_INFO(seg_panMt, "ended. stat = 0x%x", stat);
	return stat;
}

/*===========================================================================*/
SYSTEM_STATUS PAN_MT_CallByVal_debug(PAN_MT_CB cb, const void *data, size_t dataLen, const char * func_name)
{
	SYSTEM_STATUS stat = PAN_STATUS_FAILURE;
	uint8_t buf[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
	uint8_t *pWrite = buf;

	memset(buf, 0, sizeof(buf));

	PANOS_DECLARE_FUNCTION("PAN_MT_CallByVal");

	PANOS_SEG_INFO(seg_panMt, "start. func=%s", func_name);

	E_CND ((dataLen + sizeof(cb) + sizeof(func_name)) <= SYSTEMITC_API_MAX_PAYLOAD_SIZE);
	E_CND (cb != NULL);

	(void)memcpy(pWrite, &func_name, sizeof(func_name));
	pWrite += sizeof(func_name);
	/* copy cb */
	(void)memcpy(pWrite, &cb, sizeof(cb));
	pWrite += sizeof(cb);

	/* copy data */
	if(dataLen!=0U)
	{
		(void)memcpy(pWrite, data, dataLen);
	}
	pWrite += sizeof(data);
	
	stat = SYSTEMITC_API_PostEvent (&g_pan_itc_queue_main, INTERNAL_MSG_ID_CallMeDataVal, buf, (uint32_t) sizeof(cb) + dataLen + sizeof(func_name));
	E_AB(stat);

	stat = PAN_STATUS_OK;

E_EXIT:

	PANOS_LOG_INFO("ended. stat = 0x%x", stat);
	return stat;
}




/*===========================================================================*/
SYSTEM_STATUS PAN_MT_DelayedCallByRef_debug(PAN_MT_CB cb, const void *data, uint32_t delayMs, PAN_MT_DELAYED_CALL_H *pDelayH, const char * func_name)
{
	SYSTEM_STATUS stat;

	PANOS_DECLARE_FUNCTION("PAN_MT_DelayedCallByRef");

	PANOS_SEG_INFO(seg_panMt, "start. func=%s, data=%p", func_name, data);

	if(!IN_MT())
	{
		E_SET(delayMs == 0U, stat, PANMW_STAT_ERR);
		stat = PAN_MT_CallByRef_debug(cb, data, func_name);
	}
	else
	{
		stat = DelayedCallRequest (cb, data, sizeof(data), delayMs,  false /* by_val */, pDelayH, func_name);
	}

E_EXIT:

	return stat;
}

/*===========================================================================*/
SYSTEM_STATUS PAN_MT_DelayedCallByVal_debug(PAN_MT_CB cb, const void *data, size_t dataLen, uint32_t delayMs, /* out */ PAN_MT_DELAYED_CALL_H *pDelayH, const char * func_name)
{
	SYSTEM_STATUS stat;

	PANOS_DECLARE_FUNCTION("PAN_MT_DelayedCallByVal");

	PANOS_SEG_INFO(seg_panMt, "start. func=%s, data=%p", func_name, data);

	if(!IN_MT())
	{
		E_SET(delayMs == 0U, stat, PANMW_STAT_ERR);
		stat = PAN_MT_CallByVal_debug(cb, data, dataLen, func_name);
	}
	else
	{
		stat = DelayedCallRequest (cb, data, sizeof(data), delayMs,  true /* by_val */, pDelayH, func_name);
	}

E_EXIT:

	return stat;
}

/*===========================================================================*/
void PAN_MT_DelayedCallCancel(PAN_MT_DELAYED_CALL_H delayH)
{
	uint32_t i;
	
	PANOS_DECLARE_FUNCTION("PAN_MT_DelayedCallCancel");

	for(i=0U; (i<NUM_DELAYS) && (PAN_MT_DELAYED_CALL_NULL != delayH); i++)
	{
	if(delay_list[i].delay_handle == delayH)
	{
		PANOS_SEG_INFO(seg_panMt, "delay_handle=%u at idx=%u cb %s(%p) data%s@%p",
			  delayH, i, delay_list[i].func_name, delay_list[i].cb, (delay_list[i].by_val) ? "[by val]" : "",
			  delay_list[i].data);
		FreeDelayEntry(&delay_list[i]);
		break;
	}
	}
	if (i == NUM_DELAYS)
	{
	PANOS_LOG_WARN("delay_handle: %u, not found", delayH);
	}

	return;

}

PAN_MT_DELAYED_CALL_H PAN_MT_FindDelayedCallH(PAN_MT_CB cb, const void *data)
{
	uint32_t i;
	PAN_MT_DELAYED_CALL_H rv = PAN_MT_DELAYED_CALL_NULL;

	for(i = 0U ; i < NUM_DELAYS ; i++)
	{
		if((delay_list[i].data == data) && (delay_list[i].cb == cb))
		{
		rv = delay_list[i].delay_handle;
		break;
		}
	}
	return rv;
}
void PAN_MT_Deactivate(void)
{
    PANOS_DECLARE_FUNCTION("PAN_MT_Deactivate");
    if(IN_MT()){
	PANOS_LOG_FATAL("Panorama deactivating");
	g_init_flag = 0;
	SYSTEMUTIL_THR_Exit(NULL);
    }
}
/*===========================================================================*/
static SYSTEM_STATUS PAN_MT_ThreadCreate(PANOS_SEM_t *sem)
{
	SYSTEM_STATUS stat = PAN_STATUS_FAILURE;
	uint32_t thr_priority = 0u;
	uint32_t thr_stack_size = 0u;
	PANOS_DECLARE_FUNCTION("PAN_MT_ThreadCreate");

	/* If default values do not exist the following values will be zero hence will result
	an error from SYSTEMUTIL */
	thr_priority = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_MAIN_THREAD__PRIORITY)->ds.uint32;
	thr_stack_size = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_MAIN_THREAD__STACKSIZE)->ds.uint32;
		
	stat = SYSTEMUTIL_THR_Init();
	E_AB(stat);
	/* Init & configure the thread */
	stat =  SYSTEMUTIL_THR_InitThreadParam (&g_pan_main_thread);
	E_AB(stat);
	stat =  SYSTEMUTIL_THR_SetDetachState (&g_pan_main_thread,SYSTEMUTIL_THR_STATE_JOINABLE);
	E_AB(stat);
	stat =  SYSTEMUTIL_THR_SetPriority (&g_pan_main_thread, thr_priority);
	E_AB(stat);
	/* Note: SYSTEMUTIL_THR_SetDetachState must be called before setting stack size (as some detach state don't allow setting stack size)
	   Note2: There might be minimum stack size, make sure the value of PAN_MT_STR_MT_STACK is at least the minimum allowed */
	stat =  SYSTEMUTIL_THR_SetStackSize (&g_pan_main_thread, thr_stack_size);
	E_AB(stat);
	/* Create the thread */
	stat = SYSTEMUTIL_THR_Create (&g_pan_main_thread, PAN_MT_THREAD_NAME, PanMtMain, sem, NULL);
	E_AB(stat);

	stat = PAN_STATUS_OK;
	
E_EXIT:

	return stat;
}



/*===========================================================================*/
/**  @brief PAN's main ITC handling thread
  *
  *  @param[in] args - Not used
  *
  *  @return Should run forever, but will return NULL if terminated.
  *
  */
/*===========================================================================*/
static void* PanMtMain(void* args)
{
	SYSTEM_STATUS status = PAN_STATUS_OK;
	SYSTEM_STATUS pollRv;
	bool event_queue_active = false;
	PANOS_SEM_t *sem= (PANOS_SEM_t*)args;

	PANOS_DECLARE_FUNCTION("PanMtMain");
	UNUSED_ON_RELEASE(seg_panMt); /* static var */

	status = PANOS_SEG_Register("PAN_MT", &seg_panMt); E_AB(status);

	status = (0 != PANOS_SEM_Create(&(mainLoopData.termSem),"pan_mt_term_sem", 0)) ? PAN_STATUS_FAILURE : PAN_STATUS_OK;
	E_AB(status);

	InitDelayList();

	/* init itc */
	status = SYSTEMITC_API_Init(); E_AB(status);

	/* create event queue */
	status = SYSTEMITC_API_CreateEventQueue(&g_pan_itc_queue_main); E_AB(status);
	event_queue_active = true;


	/* init thread msg queue fd info */
	E_AB(status);

	if(sem){
		PANOS_SEM_Post(sem);
		/* invalidating sem to avoid second signal in the exit caluse*/
		sem = NULL;
	}

	while (1)
	{
	    if(0 == PANOS_SEM_TryWait(&(mainLoopData.termSem)))
	    {
		break;
	    }
		pollRv = SYSTEMITC_API_PendEvent(&g_pan_itc_queue_main, GetNextTimeout ());

		if (pollRv == SYSTEMITC_TIMEOUT)
		{
			/* timeout */
			PANOS_SEG_INFO(seg_panMt, "time out");
		}
		else
		{
			HandleThreadEvent();
		}
		CallDelayedCb();
	} /* while (keep_on)*/

	PANOS_SEG_Unregister(seg_panMt);

	status = PAN_STATUS_OK;

E_EXIT:

	if(sem)
	{
		PANOS_SEM_Post(sem);
	}

	if(true == event_queue_active){
		(void)SYSTEMITC_API_DeleteEventQueue(&g_pan_itc_queue_main);
	}

	(void)SYSTEMITC_API_Term();

	(void)PANOS_SEM_Destroy(&(mainLoopData.termSem));

	return NULL;
}

/*===========================================================================*/
static void HandleThreadEvent (void)
{
	SYSTEM_STATUS stat;
	uint8_t payload [SYSTEMITC_API_MAX_PAYLOAD_SIZE];
	uint32_t payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
	uint32_t event;
	PAN_MT_CB cb;
	const char * func_name;
	
	void *pData = NULL;
	
	PANOS_DECLARE_FUNCTION("HandleThreadEvent");

	/* read event */
	stat = SYSTEMITC_API_ReadEvent(&g_pan_itc_queue_main, &event, (void*)payload, &payload_size);
	if (stat != SYSTEMITC_OK)
	{
		PANOS_LOG_ERROR("error in reading event stat=0x%x", stat);
	}
	else
	{
		E_AB_CND(event==INTERNAL_MSG_ID_CallMeDataRef || event==INTERNAL_MSG_ID_CallMeDataVal);

		memcpy(&func_name, payload, sizeof(func_name));

		(void)memcpy(&cb, payload + sizeof(func_name), sizeof(cb));
		
		if(event == INTERNAL_MSG_ID_CallMeDataRef)
		{
			(void)memcpy(&pData, payload + sizeof(func_name)+sizeof(cb), sizeof(pData));
		}
		else
		{
			pData = payload + sizeof(func_name)+sizeof(cb);
		}
		/* call event handler */
		PANOS_SEG_INFO(seg_panMt, "calling cb %s(%p) data=0x%x", func_name, cb, pData);
		cb(pData);
	} /* Reading event was successful */

E_EXIT:
	return;
}

/*===========================================================================*/
static void FreeDelayEntry(DELAY_INFO *p_delay_info)
{
	if(IN_MT())
	{
	
	p_delay_info->delay_handle= PAN_MT_DELAYED_CALL_NULL;
	if(p_delay_info->by_val)
	{
		PANOS_VFree(p_delay_info->data);
	}
}
	else
	{
		p_delay_info->cancel=true;
	}
}

/*===========================================================================*/
static void InitDelayList (void)
{
	uint32_t i;
	
		for(i=0U; i<NUM_DELAYS ; i++)
	{
		delay_list[i].delay_handle = PAN_MT_DELAYED_CALL_NULL;
	}

}

/*===========================================================================*/
/* return the number of ms until next timeout */
static int GetNextTimeout (void)
{
	uint32_t i, i_minDiff = 0u;
	struct timespec curr_time;
	int32_t minDiff=-1, tmpDiff;
	bool delay_requested = false;

	PANOS_DECLARE_FUNCTION("GetNextTimeout");

	/* - get current time */
	PANOS_TIME_GetMonotonic(&curr_time);

	/* - find nearest timeout, minDiff=min("every timeout" - "current time") */
	for(i=0U; i<NUM_DELAYS; i++)
	{
		if(delay_list[i].delay_handle != PAN_MT_DELAYED_CALL_NULL)
		{
			tmpDiff = PAN_UTILS_GetTimeDiff (curr_time, delay_list[i].timeout);
			if ((delay_requested == false) || (tmpDiff < minDiff))
			{
				minDiff = tmpDiff;
				delay_requested = true;
				i_minDiff = i;
			}
		}
	}

	PANOS_SEG_INFO(seg_panMt, "return: %d", minDiff);
	if(minDiff < -1)
	{
		PANOS_SEG_INFO(seg_panMt, "found negative diff=%d at idx=%u returning 0 instead", minDiff, i_minDiff);
		minDiff = 0;
	}
	return (int) minDiff;
}


/*===========================================================================*/

static void CallDelayedCb (void)
{
	uint32_t i;
	struct timespec  curr_time;
	int32_t res;
	bool cbFound;
	DELAY_INFO cbInfo;

	PANOS_DECLARE_FUNCTION("CallDelayedCb");

	/* loop as long delayed calls are found, because new calls may be added while processing other call */
	do{
		cbFound = false;

		PANOS_TIME_GetMonotonic(&curr_time);
		PANOS_SEG_INFO(seg_panMt, "processing at %u.%ld", curr_time.tv_sec, curr_time.tv_nsec);
		PAN_UTILS_AddMsecs (&curr_time, GRACE_TIMEOUT_MS);

		/* find elapsed timeout */
		for(i=0U; i<NUM_DELAYS; i++)
		{
			if(delay_list[i].cancel==true)
			{
				PAN_MT_DelayedCallCancel(delay_list[i].delay_handle);
			}
			else if(delay_list[i].delay_handle != PAN_MT_DELAYED_CALL_NULL)
			{
				res = PAN_UTILS_GetTimeDiff(curr_time, delay_list[i].timeout);

				PANOS_SEG_INFO(seg_panMt, "%u(H:%u)] at %ld.%ld diff=%d", i, delay_list[i].delay_handle,
						  delay_list[i].timeout.tv_sec, delay_list[i].timeout.tv_nsec, res);

				if (res <= 0)
				{
					PANOS_SEG_INFO(seg_panMt, "calling cb %s(%p) delay_handle=%u", delay_list[i].func_name, delay_list[i].cb, delay_list[i].delay_handle);

				   /* removing the CB from the list, to avoid it being deleted while procesing the CB itself */
					cbInfo = delay_list[i];
					delay_list[i].delay_handle = PAN_MT_DELAYED_CALL_NULL;

					/* call delayed callback */
					cbInfo.cb (cbInfo.data);

					FreeDelayEntry(&cbInfo);
					cbFound = true;
                                } /*END res <=0 */
			  } /* delay_handle != NULL */
			  else
			  {
				/* empty delay handle, do nothing */
			  }
		}/* END for */
	} while(cbFound);

	return;
}

/*===========================================================================*/
/* delayed call functionality */
static SYSTEM_STATUS DelayedCallRequest(
						PAN_MT_CB cb,
						const void *data,
						size_t dataLen,
						uint32_t delayMs,
						bool by_val,
						/* out */ PAN_MT_DELAYED_CALL_H *pDelayH,
						const char * func_name)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	uint32_t i=0U;
	bool memAlloc = false;

	PANOS_DECLARE_FUNCTION("DelayedCallRequest");

	E_CND (cb != NULL);

	if(pDelayH)
	{
		*pDelayH = PAN_MT_DELAYED_CALL_NULL;
	}
	for(i=0U; i<NUM_DELAYS; i++)
	{
		if(delay_list[i].delay_handle == PAN_MT_DELAYED_CALL_NULL)
		{
			break;
		}
	}
	E_CND(i != NUM_DELAYS);

	delay_list[i].cb = cb;

	delay_list[i].by_val = by_val;

	delay_list[i].func_name = func_name;
	if (by_val)
	{
		delay_list[i].data = PANOS_Alloc((uint32_t) dataLen);
		E_CND (delay_list[i].data != NULL);
		memAlloc = true;
		memcpy (delay_list[i].data, data, dataLen);
	}
	else
	{
		delay_list[i].data = (void*)data;
	}

	/*	set timeout value */
	PANOS_TIME_GetMonotonic(&(delay_list[i].timeout));
	PAN_UTILS_AddMsecs (&(delay_list[i].timeout), delayMs);

	g_delay_handle++;

	delay_list[i].delay_handle = g_delay_handle;
	delay_list[i].cancel = false;
	if(pDelayH)
	{
		*pDelayH = g_delay_handle;
	}

	PANOS_SEG_INFO(seg_panMt, "new timer idx=%u H=%u, cb@%p data%s@%p delay=%uMs expected=%ld.%ld",
			  i, delay_list[i].delay_handle, cb, (by_val) ? "[by val]" : "",
			  delay_list[i].data, delayMs, delay_list[i].timeout.tv_sec,
			  delay_list[i].timeout.tv_nsec);

	stat = PAN_STATUS_OK;

E_EXIT:

	/* cleanup in case of error */
	if (stat != PAN_STATUS_OK)
	{
		if (memAlloc)
		{
			PANOS_VFree(delay_list[i].data);
		}
	}

	return stat;
}

/** Object to be used in PAN_MT_AsyncFunc helper below */
typedef struct PAN_MT_AsyncFuncData_Tag{
	PANOS_SEM_t sem;
	SYSTEM_STATUS stat;
	void * data;
	PAN_MT_ASYNC_CB cb;
} PAN_MT_AsyncFuncData;

static void PAN_MT_Deasnychronize_mt(void * data)
{
	PANOS_DECLARE_FUNCTION("PAN_MT_Deasnychronize_mt");
	PAN_MT_AsyncFuncData * fData = data;
	PANOS_LOG_ASSERT(IN_MT());
	fData->stat = fData->cb(fData->data);
	(void)PANOS_SEM_Post(&(fData->sem));
}

SYSTEM_STATUS PAN_MT_Deasnychronize_debug(PAN_MT_ASYNC_CB cb, void *data, const char * funcName)
{
	PANOS_DECLARE_FUNCTION("PAN_MT_Deasnychronize");
	if (IN_MT())
	{
		return cb(data);
	}
	else
	{
		int ret;

		PAN_MT_AsyncFuncData fData = {.stat = PAN_STATUS_OK, .cb = cb, .data = data};

		ret = PANOS_SEM_Create(&(fData.sem), PAN_UTIL_GetSemName(), 0U); E_SET(ret==0, fData.stat, PAN_STATUS_FAILURE);

		PAN_MT_CallByRef_debug(PAN_MT_Deasnychronize_mt, &fData, funcName);

		(void)PANOS_SEM_Wait(&(fData.sem));
E_EXIT:
		PANOS_SEM_Destroy(&(fData.sem));
		return fData.stat;
	}
}

static void dummyCallMe(void* data){}

