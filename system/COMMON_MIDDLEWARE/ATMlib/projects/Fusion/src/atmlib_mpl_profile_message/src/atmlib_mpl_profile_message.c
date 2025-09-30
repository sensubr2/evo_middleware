/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "string.h"
#include "systemconfig.h"
#include "systemutil_thread.h"

/* project include files */
#include "atm_debug.h"
#include "atmlib_mpl_profile_message.h"
#include "rnc_msg.h"
#include "rnc_cfg.h"

#ifndef FUSION_TARGETED_MESSAGING_SERVICE_SUPPORTED
#error "This file should not be compiled when FUSION_TARGETED_MESSAGING_SERVICE_SUPPORTED is not defined"
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

typedef struct PROFILE_MSG_HANDLES_
{
	RNC_MSG_H rnc_msg_h;
	ATMLIB_MPL_PM_HANDLE pm_handle;	/*handle used for client*/
}PROFILE_MSG_HANDLES;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define MAX_NUM_PROFILE_MESSAGES 3 /*maximum number of profile message handles from RNC to be stored, can be increased if needed*/

/*For creating handles. All handles consist of
    4 LSB:  position in the array
    28 MSB: sequential number*/
#define INDEX_SIZE		  4
#define INDEX_MASK		 (0x0000000fU)
#define MAX_SEQ_NUM     ~(INDEX_MASK)
/*****************************************************************************\
  \Variables
\*****************************************************************************/

static bool IsInit = false;
static MEMMAN_API_MemoryPoolHandle  *MemPoolHandle = NULL;
static RNC_MSG_EVENT_LISTENER_H NotifyHandle = RNC_MSG_EVENT_LISTENER_H_ILLEGAL;
static PROFILE_MSG_HANDLES ProfileMsgHandleArray[MAX_NUM_PROFILE_MESSAGES];
static ATMLIB_MPL_PM_CALLBACK ProfileMessageNotifier = NULL;
/*buffer will be allocated in init*/
static uint8_t *PMBuffer;
static uint32_t MaxPamSize = 0;
static ATMLIB_MPL_PM_HANDLE ActivePMHandle = ATMLIB_MPL_PM_H_ILLEGAL; /*indicates which handle is using the PAM buffer*/

/*mutex for locking array*/
static SYSTEMUTIL_THR_Mutex_t PMLock = SYSTEMUTIL_THR_MUTEX_INITIALIZER;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void NotifyProfileMessageCallback (TMS_MSG_TARGET_ID function_id,
								   RNC_MSG_H rnc_msg_h,
								   RNC_MSG_EVENT_TYPE event_type,
								   RNC_MSG_EVENT_PAYLOAD *event_payload,
								   uint32_t prv_data);

static SYSTEM_STATUS CreateAndAllocatePMHandle(RNC_MSG_H rnc_msg_h, ATMLIB_MPL_PM_HANDLE *pm_handle);

static void ReleasePMHandle(ATMLIB_MPL_PM_HANDLE pm_handle);

static SYSTEM_STATUS GetMessageHandle(ATMLIB_MPL_PM_HANDLE pm_handle, RNC_MSG_H *rnc_msg_h);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_Init(MEMMAN_API_MemoryPoolHandle *pMemPool)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_Init)
	SYSTEM_STATUS status = ATMLIB_MPL_PM_STATUS_OK;
	SYSTEM_STATUS file_status = ATMLIB_MPL_PM_STATUS_OK;
	SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
	int i;

	ATM_LOG_LOW_REPORT_0("start");
	ATM_XERR_CHECK_RAISE_P(IsInit, false ,status, ATMLIB_MPL_PM_STATUS_NOT_INIT);

	MemPoolHandle = pMemPool;

	/* Open config file */
	file_status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);

	if (!SYSTEM_STATUS_IS_OK(file_status))
	{
		ATM_LOG_WARNING_1("Cannot open file:[%s]", ATMLIB_CONFIG_FILE_NAME);
	}
	else
	{
		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          PM_CONFIG_FILE_SECTION_NAME,
										  "MAX_PAM_SIZE",
										  &MaxPamSize);
	}

	if ((!SYSTEM_STATUS_IS_OK(file_status) || !SYSTEM_STATUS_IS_OK(status)))
	{
		ATM_LOG_WARNING_1("Cannot get max PAM size, using default size:[%d]", DEFAULT_MAX_PAM_SIZE);
		MaxPamSize = DEFAULT_MAX_PAM_SIZE;
	}

	/*allocate buffer dynamically for PAM*/
	PMBuffer = NULL;
	PMBuffer = MEMMAN_API_CallocStaticP(MemPoolHandle,
										MaxPamSize,
										sizeof(uint8_t));
	ATM_XERR_CHECK_RAISE(PMBuffer != NULL, status, ATMLIB_MPL_PM_STATUS_OUT_OF_RESOURCES);

	memset(PMBuffer, 0, MaxPamSize*sizeof(uint8_t));

	/*init rnc*/
	status = RNC_MSG_Init();
	if (!SYSTEM_STATUS_IS_OK(status))
	{
        ATM_LOG_WARNING_0("RNC_MSG_Init failed");
        GOTO_ATM_EXIT_LABEL;
	}

    /*initialize array of message handles*/
    for(i=0; i<MAX_NUM_PROFILE_MESSAGES; i++)
    {
    	ProfileMsgHandleArray[i].rnc_msg_h = RNC_MSG_H_ILLEGAL;
    	ProfileMsgHandleArray[i].pm_handle = ATMLIB_MPL_PM_H_ILLEGAL;
    }

    NotifyHandle = RNC_MSG_EVENT_LISTENER_H_ILLEGAL;
    ProfileMessageNotifier = NULL;
    ActivePMHandle = ATMLIB_MPL_PM_H_ILLEGAL;

    /*Init process has completed*/
    IsInit = true;

	ATM_EXIT_POINT

	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		file_status = SYSTEMCONFIG_CloseFile(file_handle);
		status = (SYSTEM_STATUS_IS_OK(file_status)) ? ATMLIB_MPL_PM_STATUS_OK : status;
	}

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_Term)
	SYSTEM_STATUS status = ATMLIB_MPL_PM_STATUS_OK;

	ATM_LOG_LOW_REPORT_0("start");
    if (IsInit == false)
    {
        ATM_LOG_WARNING_0("RNC_was not initialised");
        status = ATMLIB_MPL_PM_STATUS_NOT_INIT;
        GOTO_ATM_EXIT_LABEL;
    }

    status = RNC_MSG_Term();
    ATM_XERR_CHECK_RAISE_P(status, RNC_MSG_STATUS_OK ,status, ATMLIB_MPL_PM_STATUS_ERROR);

    status = MEMMAN_API_FreeStaticP(MemPoolHandle, PMBuffer);
    ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status) ,status, ATMLIB_MPL_PM_STATUS_ERROR);
    IsInit = false;

	ATM_EXIT_POINT
	status = (SYSTEM_STATUS_IS_OK(status)) ? ATMLIB_MPL_PM_STATUS_OK : status;
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_RegisterCallback(ATMLIB_MPL_PM_CALLBACK pm_callback)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_RegisterCallback)
	SYSTEM_STATUS status = ATMLIB_MPL_PM_STATUS_OK;
	RNC_MSG_STAT rnc_status = RNC_MSG_STATUS_OK;
	uint32_t dummy = 0;

	ATM_LOG_LOW_REPORT_0("start");
	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_PM_STATUS_NOT_INIT);
	ATM_XERR_CHECK_RAISE(pm_callback != NULL, status, ATM_STATUS_INVALID_PARAMS);
	/*avoid registering twice to RNC*/
	ATM_XJMP_GO(NotifyHandle == RNC_MSG_EVENT_LISTENER_H_ILLEGAL);

	ProfileMessageNotifier = pm_callback;

	/*Register to get notifications from RNC - for PAMs only*/
	rnc_status = RNC_MSG_RegisterEventListener (TMS_MSG_TARGET_ID_PAM,
												NotifyProfileMessageCallback,
												dummy,
												&NotifyHandle);
	ATM_XERR_CHECK_RAISE_P(rnc_status, RNC_MSG_STATUS_OK ,status, ATMLIB_MPL_PM_STATUS_ERROR);

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_UnRegisterCallback(ATMLIB_MPL_PM_CALLBACK pm_callback)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_UnRegisterCallback)
	SYSTEM_STATUS  status = ATMLIB_MPL_PM_STATUS_OK;
	RNC_MSG_STAT rnc_msg_status = RNC_MSG_STATUS_OK;

	ATM_LOG_LOW_REPORT_0("start");
	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_PM_STATUS_NOT_INIT);
	ATM_XERR_CHECK_RAISE((pm_callback == ProfileMessageNotifier), status, ATM_STATUS_INVALID_PARAMS);

	ProfileMessageNotifier = NULL;

	rnc_msg_status = RNC_MSG_UnregisterEventListener(NotifyHandle);
	ATM_XDEBUG_CHECK_P(rnc_msg_status, RNC_MSG_STATUS_OK);
	NotifyHandle = RNC_MSG_EVENT_LISTENER_H_ILLEGAL;

	ATM_EXIT_POINT
	return(status);
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_GetProfileMessage(ATMLIB_MPL_PM_HANDLE pm_handle, uint8_t ** data, uint32_t * length)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_GetProfileMessage)
	SYSTEM_STATUS  status = ATMLIB_MPL_PM_STATUS_OK;
	RNC_MSG_STAT rnc_status = RNC_MSG_STATUS_OK;
	RNC_MSG_H rnc_msg_h = RNC_MSG_H_ILLEGAL;
	int msg_size;

	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_PM_STATUS_NOT_INIT);

	/*avoid calling this function twice for the same handle or calling with another pm_handle when the PAM buffer is already in use*/
	ATM_XERR_CHECK_RAISE_P(ActivePMHandle, ATMLIB_MPL_PM_H_ILLEGAL ,status, ATMLIB_MPL_PM_STATUS_ERROR);

	/*Get rnc message handle*/
	status = GetMessageHandle(pm_handle, &rnc_msg_h);
	ATM_XERR_GO_P(status, ATMLIB_MPL_PM_STATUS_OK);

	rnc_status = RNC_MSG_GetBodySize(rnc_msg_h, (uint32_t*)&msg_size);
    /*invalid handle is not an error jump to the end silently */
    ATM_XERR_CHECK_RAISE_S(!(rnc_status == RNC_MSG_STATUS_INVALID_HANDLE),status, ATMLIB_MPL_PM_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE_P(rnc_status, RNC_MSG_STATUS_OK ,status, ATMLIB_MPL_PM_STATUS_ERROR);

	ATM_LOG_LOW_REPORT_1("PAM size (value returned from RNC_MSG_GetBodySize):[%d]", msg_size);

	/*check that msg_size is not greater than the size of the allocated buffer*/
	ATM_XERR_CHECK_RAISE((uint32_t)msg_size <= MaxPamSize, status, ATMLIB_MPL_PM_STATUS_OUT_OF_RESOURCES);

	rnc_status = RNC_MSG_CopyBodyToBuf(rnc_msg_h, &msg_size, PMBuffer);
    /*invalid handle is not an error jump to the end silently */
    ATM_XERR_CHECK_RAISE_S(!(rnc_status == RNC_MSG_STATUS_INVALID_HANDLE),status, ATMLIB_MPL_PM_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE_P(rnc_status, RNC_MSG_STATUS_OK ,status, ATMLIB_MPL_PM_STATUS_ERROR);

	ATM_LOG_LOW_REPORT_1("Num of bytes copied to PAM buffer:[%d]", msg_size);

	/*set active handle*/
	ActivePMHandle = pm_handle;

	*length = (uint32_t)msg_size;
	*data = PMBuffer;

	ATM_EXIT_POINT

	if((rnc_msg_h != RNC_MSG_H_ILLEGAL) && (rnc_status != RNC_MSG_STATUS_INVALID_HANDLE))
	{
		rnc_status = RNC_MSG_FreeHandle(rnc_msg_h);
        status = (SYSTEM_STATUS_IS_OK(rnc_status)) ? status : ATMLIB_MPL_PM_STATUS_ERROR;
	}

	return status;

}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_ReleaseProfileHandle(ATMLIB_MPL_PM_HANDLE pm_handle)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_ReleaseProfileHandle)
	SYSTEM_STATUS  status = ATMLIB_MPL_PM_STATUS_OK;

	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_PM_STATUS_NOT_INIT);

	/*check that we're releasing the pm_handle that is using the PAM buffer*/
	ATM_XERR_CHECK_RAISE_P(ActivePMHandle, pm_handle ,status, ATMLIB_MPL_PM_STATUS_ERROR);

	ReleasePMHandle(pm_handle);

	/*clear buffer*/
	memset(PMBuffer, 0, MaxPamSize*sizeof(uint8_t));

	ActivePMHandle = ATMLIB_MPL_PM_H_ILLEGAL;

	ATM_LOG_LOW_REPORT_1("Profile Message handle released:[0x%x]", pm_handle);

	ATM_EXIT_POINT
	return status;
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_ReleaseMessageHandle(uint32_t msg_handle)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_ReleaseMessageHandle)
	SYSTEM_STATUS  status = ATMLIB_MPL_PM_STATUS_OK;
	RNC_MSG_STAT rnc_status = RNC_MSG_STATUS_OK;
	RNC_MSG_H rnc_msg_h = (RNC_MSG_H)msg_handle;

	ATM_XERR_CHECK_RAISE_P(IsInit, true ,status, ATMLIB_MPL_PM_STATUS_NOT_INIT);

	if(rnc_msg_h != RNC_MSG_H_ILLEGAL)
	{
		rnc_status = RNC_MSG_FreeHandle(rnc_msg_h);
		ATM_XERR_CHECK_RAISE_P(rnc_status, RNC_MSG_STATUS_OK ,status, ATMLIB_MPL_PM_STATUS_ERROR);
	}

	ATM_LOG_LOW_REPORT_0("Message handle released");

	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_SignalProfileUpdateServicesUp(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_SignalProfileUpdateServicesUp)

	RNC_CFG_STAT rnc_stat = RNC_CFG_STATUS_OK;

	rnc_stat = RNC_CFG_Init();
	ATM_LOG_LOW_REPORT_1("RNC_CFG_Init Status: %d", rnc_stat);
	rnc_stat = RNC_CFG_Signal(RNC_CFG_SIGNAL_ATM_SERVICES_UP);
	ATM_LOG_LOW_REPORT_1("RNC_CFG_Signal ATM Service Up Status: %d", rnc_stat);

	return ATMLIB_MPL_PM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_SignalProfileUpdateServicesDown(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_SignalProfileUpdateServicesDown)

	RNC_CFG_STAT rnc_stat = RNC_CFG_STATUS_OK;

	rnc_stat = RNC_CFG_Signal(RNC_CFG_SIGNAL_ATM_SERVICES_DOWN);
	ATM_LOG_LOW_REPORT_1("RNC_CFG_Signal ATM Service Down Status: %d", rnc_stat);
	rnc_stat = RNC_CFG_Term();
	ATM_LOG_LOW_REPORT_1("RNC_CFG_Term Status: %d", rnc_stat);

	return ATMLIB_MPL_PM_STATUS_OK;
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief Callback function called when Profile Message arrives
    @param[in] obj_handle
    @param[in] notification
    @param[in] notification_length
    @return none
*/
/*---------------------------------------------------------------------------*/
static void NotifyProfileMessageCallback (TMS_MSG_TARGET_ID function_id,
										  RNC_MSG_H rnc_msg_h,
									      RNC_MSG_EVENT_TYPE event_type,
								          RNC_MSG_EVENT_PAYLOAD *event_payload,
										  uint32_t prv_data)
{
	ATM_DEBUG_DEFINE_FUNC(NotifyProfileMessageCallback)
	SYSTEM_STATUS  status = ATMLIB_MPL_PM_STATUS_OK;
	ATMLIB_MPL_PM_HANDLE pm_handle = ATMLIB_MPL_PM_H_ILLEGAL;

	/*ignore messages other than PAM*/
	ATM_XJMP_GO_S(function_id == TMS_MSG_TARGET_ID_PAM);
	/*ignore event types other than New Message*/
	ATM_XJMP_GO_S(event_type == E_RNC_MSG_EVENT_TYPE_NEW_MSG);

	/*if we got an illegal handle from RNC - just print*/
	if (rnc_msg_h == RNC_MSG_H_ILLEGAL)
	{
		status = ATMLIB_MPL_PM_STATUS_ERROR;
		ATM_XERR_GO_ZERO("Bad. Got an illegal handle from RNC");
	}

	/*allocate internal handle & create client handle*/
	status = CreateAndAllocatePMHandle(rnc_msg_h, &pm_handle);
	ATM_XERR_GO((status != ATMLIB_MPL_PM_STATUS_ERROR));

	/*call client cb*/
	ATM_LOG_LOW_REPORT_1("New PAM. Calling client's cb, handle[%d]", pm_handle);
	if (ProfileMessageNotifier != NULL)
	{
		ProfileMessageNotifier(pm_handle, rnc_msg_h);
	}
	else
	{
		ATM_LOG_ERROR_0("Client did not register for PAM messages - Note message handle will not be released!");
	}


	ATM_EXIT_POINT
	ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_PM_STATUS_OK);

}
/*---------------------------------------------------------------------------*/
/** @brief Store RNC handle and create PAM handle
    @param[in] rnc_msg_h 		RNC message handle
    @param[out] pm_handle 	PM handle to be create
     @return none
*/
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CreateAndAllocatePMHandle(RNC_MSG_H rnc_msg_h, ATMLIB_MPL_PM_HANDLE *pm_handle)
{
	ATM_DEBUG_DEFINE_FUNC(CreateAndAllocatePMHandle)
	static uint32_t handle_seq_num = 1U;
	SYSTEM_STATUS lock_status = SYSTEMUTIL_STATUS_OK;
	SYSTEM_STATUS status = ATMLIB_MPL_PM_STATUS_OK;
	uint32_t i = 0;

	lock_status = SYSTEMUTIL_THR_MutexLock(&PMLock);
	ATM_XERR_CHECK_RAISE((SYSTEM_STATUS_IS_OK(lock_status)) ,status, ATMLIB_MPL_PM_STATUS_ERROR);

	/*find first empty position in array*/
    while(( i < MAX_NUM_PROFILE_MESSAGES) && (ProfileMsgHandleArray[i].pm_handle != ATMLIB_MPL_PM_H_ILLEGAL))
    {
        i++;
    }

	/*create handle based on location*/
    if (i < MAX_NUM_PROFILE_MESSAGES)
	{
		*pm_handle = (handle_seq_num << INDEX_SIZE) + i;
		ProfileMsgHandleArray[i].pm_handle = *pm_handle;
		ProfileMsgHandleArray[i].rnc_msg_h = rnc_msg_h;
		handle_seq_num++;
    }
    else
	{
		status = ATMLIB_MPL_PM_STATUS_OUT_OF_RESOURCES;
		ATM_LOG_ERROR_1("No space left in handle array. Release RNC handle:[0x%x]",rnc_msg_h);
	}

	ATM_EXIT_POINT

	if (SYSTEM_STATUS_IS_OK(lock_status)){
        lock_status = SYSTEMUTIL_THR_MutexUnlock(&PMLock);
		status = (SYSTEM_STATUS_IS_OK(lock_status)) ? status : ATMLIB_MPL_PM_STATUS_ERROR;
    }

	return status;
}

/*---------------------------------------------------------------------------*/
/** @brief Release PM handle
     @param[out] pm_handle 	PM handle to be create
     @return none
*/
/*---------------------------------------------------------------------------*/
static void ReleasePMHandle(ATMLIB_MPL_PM_HANDLE pm_handle)
{
	ATM_DEBUG_DEFINE_FUNC(ReleasePMHandle)
	SYSTEM_STATUS  status = ATMLIB_MPL_PM_STATUS_OK;
	SYSTEM_STATUS lock_status = SYSTEMUTIL_STATUS_OK;
	uint32_t i  = 0;

	i = (pm_handle & INDEX_MASK);

	ATM_XERR_CHECK_RAISE ((i < MAX_NUM_PROFILE_MESSAGES), status, ATMLIB_MPL_PM_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE ((ProfileMsgHandleArray[i].pm_handle == pm_handle), status, ATMLIB_MPL_PM_STATUS_ERROR);

	lock_status = SYSTEMUTIL_THR_MutexLock(&PMLock);
	ATM_XERR_CHECK_RAISE((SYSTEM_STATUS_IS_OK(lock_status)) ,status, ATMLIB_MPL_PM_STATUS_ERROR);

	ProfileMsgHandleArray[i].rnc_msg_h = RNC_MSG_H_ILLEGAL;
	ProfileMsgHandleArray[i].pm_handle = ATMLIB_MPL_PM_H_ILLEGAL;

	ATM_EXIT_POINT

	if (SYSTEM_STATUS_IS_OK(lock_status)){
        lock_status = SYSTEMUTIL_THR_MutexUnlock(&PMLock);
		status = (SYSTEM_STATUS_IS_OK(lock_status)) ? status : ATMLIB_MPL_PM_STATUS_ERROR;
    }

	ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_PM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
/** @brief Release RNC handle (from pm_handle)
     @param[in] pm_handle 	PM handle
     @param[in] msh_h
     @return none
*/
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS GetMessageHandle(ATMLIB_MPL_PM_HANDLE pm_handle, RNC_MSG_H *rnc_msg_h)
{
	ATM_DEBUG_DEFINE_FUNC(GetMessageHandle)
	SYSTEM_STATUS  status = ATMLIB_MPL_PM_STATUS_OK;
	uint32_t i  = 0;

	i = (pm_handle & INDEX_MASK);

	ATM_XERR_CHECK_RAISE ((i < MAX_NUM_PROFILE_MESSAGES), status, ATMLIB_MPL_PM_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE ((ProfileMsgHandleArray[i].pm_handle == pm_handle), status, ATMLIB_MPL_PM_STATUS_ERROR);

	*rnc_msg_h = ProfileMsgHandleArray[i].rnc_msg_h;

	ATM_EXIT_POINT
	return status;

}
