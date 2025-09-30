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
#include "stdint.h"
#include "stdbool.h"
#include <string.h>
#include "atm_debug.h" 

/* project include files */
#include "atmlib_os_wl.h"
#include "atm_internal.h"
#include "atm_debug.h"
#include "carman_common.h"
#include "carman_mgr.h"
#include "carman_mhc_listener.h"
#include "atmlib_mpl_carousel.h"
#include "apimhc.h"
#include "systemconfig.h"
#include "campman.h"
#include "campman_common.h"
#include "campman_manager.h"
#include "fusionsafec.h"

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_ldai_manifest_changes_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

/* EOK may or may not be defined in errno.h */
#ifndef EOK
#define EOK             ( 0 )
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define E_CARMAN_ML_MSG_TYPE_MHC_APP_FOUND				0x01U	/* application was found in the carousel */
#define E_CARMAN_ML_MSG_TYPE_MHC_SESSION_SUSPEND		0x11U	
#define E_CARMAN_ML_MSG_TYPE_MHC_SESSION_RESUMED		0x12U	
#define E_CARMAN_ML_MSG_TYPE_MHC_SESSION_AC_ACQUIRED	0x13U	
#define E_CARMAN_ML_MSG_TYPE_MHC_SESSION_AC_VERSION_CHANGED	0x15U	
#define E_CARMAN_ML_MSG_TYPE_MHC_SESSION_RESUME_FAILED	0x16U	
#define E_CARMAN_ML_MSG_TYPE_MHC_MODULE_TRY_OPEN		0x21U
#define E_CARMAN_ML_MSG_TYPE_MHC_MODULE_OPENED			0x22U
#define E_CARMAN_ML_MSG_TYPE_MHC_MODULE_MONITOR			0x23U
#define E_CARMAN_ML_MSG_TYPE_MHC_MODULE_NEW_VER			0x24U
#define E_CARMAN_ML_MSG_TYPE_MHC_MODULE_DELETE			0x25U

#define E_CARMAN_ML_MSG_TYPE_TRY_TO_REOPEN_MODULE		0x31U

#define E_CARMAN_ML_MSG_TYPE_COMMON_XCONN               0x41U
#define E_CARMAN_ML_MSG_TYPE_SIGNAL_STATUS              0x42U

#define DEFAULT_ML_APP_NAME					            "dynamic"
#define DEFAULT_ML_CAMPAIGN_MODULE_NAME		            "CMP"
#define DEFAULT_ML_ADT_MODULE_NAME			            "ADT"
#define DEFAULT_ML_PROMO_MODULE_NAME		            "PRM"
#define DEFAULT_ML_CAMPAIGN_MULTIPLE_MODULE_NAME		"CMP_EXT_N"
#define MAX_MODULE_NAME						            15U
#define MAX_APP_NAME						            8U
#define CARMAN_MAX_MODULE_MEMORY_SIZE		            256*1024U

#define DEFAULT_MAX_SESSIONS				3U	/* The same as max number of xconnction in the system */
#define ILLEGAL_MEDIA_CONN					0U

#define DEFAULT_MAX_PROMO_IDS               1024 /* Number max of promos handled by ATM */
#define DEFAULT_MULTIPLE_CAMPAIGN_MODULE_PROCESSING_ENABLED	false /* Multiple Module Campaign processing is disabled by default */
#define NUMBER_OF_CAMPAIGN_MODULES          1U

#define DEFAULT_DYNAMIC_APP_ID_VALUE         1U
#define DEFAULT_DYNAMIC_APP_ROOT_PID_VALUE   4896

typedef enum SESSION_STATE_ {
  E_SESSION_STATE_NOT_INIT = 0,
  E_SESSION_STATE_SUSPEND,
  E_SESSION_STATE_RESUMING,
  E_SESSION_STATE_RUNNING
} SESSION_STATE;

typedef struct CARMAN_MHC_LOADER_ 
{
	ATMLIB_MPL_CAR_HANDLE		client_handle;
	ATMLIB_MPL_CAR_HANDLE		session_handle;
	SESSION_STATE				session_state;
	MHC_API_APPLICATION_INFO	*app_info;
	MHC_API_CLIENT_MEMORY		client_module_memory_info;

	bool						need_to_open_module_on_resumed;
	bool						ready_to_open_modules;
	bool						acquiring_module;
	int							num_of_listen_modules;
}CARMAN_MHC_LOADER;

typedef struct CARMAN_MHC_MODULE_LISTENER_ 
{
	uint32_t				ver_num;
	bool					is_active;
	bool					is_opened;
	bool					is_monitored;
	bool					acquire_request_pending;
	bool					reopen_on_resume;
	bool					is_present_in_application;    
	CARMAN_MODULE_TYPE		module_type;
	ATMLIB_MPL_CAR_HANDLE	module_handle;
	char					module_name[MAX_MODULE_NAME];
}CARMAN_MHC_MODULE_LISTENER;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define XCONNECTION_INVALID     (0L)

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static CARMAN_MHC_LOADER			CarmanMhcLoader;
static CARMAN_MHC_MODULE_LISTENER	CarmanMhcModulesListener[CARMAN_MAX_NUM_RESOURCES];

static bool IsMhcInitialise = false; /*avoid Initialise the mhc more than once*/
static bool IsMhcRegistered = false; /*avoid registration more than once*/

static char CampainAppName[MAX_APP_NAME];
static uint32_t	MaxNumSessions = 0U;
static uint32_t MaxPromoIds = DEFAULT_MAX_PROMO_IDS;
uint8_t NumberOfCampaignModules = 0U;
static uint32_t Module_ver_num[CARMAN_MAX_NUM_RESOURCES];/*Campaign modules version number*/
static uint32_t Updated_module_ver_num[CARMAN_MAX_NUM_RESOURCES];/*Campaign modules updated version number*/
static bool MultipleCampaignModuleProcessingEnabled = DEFAULT_MULTIPLE_CAMPAIGN_MODULE_PROCESSING_ENABLED;
extern bool FirstModuleProcessComplete;
static bool IsCmpModuleWaitingForAcquisition = false;
static bool WaitForModuleToBeOpenedToAbort=false;
static bool ModuleOpenedMsgReceived=false;
static uint32_t	MaxNumOfCmpModulesSupported = DEFAULT_MAX_CMP_MODULES_SUPPORTED;
static uint8_t MaxModuleListener = 0U;
static char CampainMultipleModuleName[MAX_MODULE_NAME] = "CMP_EXT_X";
uint32_t Campaign_module_ver_num[CARMAN_MAX_NUM_RESOURCES];/*module name is either CMP or CMP_EXT_1 version number*/
static uint32_t DynamicAppIdValue = DEFAULT_DYNAMIC_APP_ID_VALUE;
static uint32_t DynamicAppRootPIDValue = DEFAULT_DYNAMIC_APP_ROOT_PID_VALUE;
static uint32_t curr_common_xconn = XCONNECTION_INVALID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void RunLevelRequestInitialise(void);
static void RunLevelRequestShutdown(void);

static MHC_API_APPLICATION_INFO *WriteAppInfo(void);

static void StartSession(MHC_API_APPLICATION_INFO *app_info);
static void StartAllModules(void);
static void StartNewModule(void);
static void StartSingleModule(CARMAN_MODULE_TYPE module_type);
static void ResumeModules(void);
static void TryToResumeSession(void);
static void ProcessModule(CARMAN_MODULE_TYPE module_type, uint32_t length, uint8_t *data);
static void GetNewModuleVer(CARMAN_MODULE_TYPE module_type, uint32_t ver);
static void TryReopenModule(CARMAN_MODULE_TYPE module_type);
static void FindModuleType(ATMLIB_MPL_CAR_HANDLE handle, CARMAN_MODULE_TYPE *module_type);
static bool FindModuleTypeByName(const char *module_name, CARMAN_MODULE_TYPE *module_type);
static bool CheckModulesForNewVersionUpdates(CARMAN_MODULE_TYPE *updated_module_type);
static void CheckModulePresentInAppli(void);
static void StartAllCampaignModules(void);
static bool FindCmpModuleVersionChange(void);
static void HandleCommonXConnEvent(uint32_t xconn);
static void HandleSignalStatusEvent(uint32_t xconn,ATMLIB_MPL_SIGNAL_STATUS signal_status);
static MHC_API_STATUS GetApplicationInformation (
                        MHC_API_HANDLE                client_handle,
                        uint16_t                      index_offset,
                        uint8_t                       app_info_count,
                        MHC_API_APPLICATION_INFO *    app_info,
                        uint8_t *                     total_app_info );


/*** Listener functions ***/
static void CarmanListener(uint32_t			user_context,
						ATMLIB_MPL_CAR_HANDLE_TYPE	handle_type,
						ATMLIB_MPL_CAR_HANDLE		handle,
						ATMLIB_MPL_CAR_EVENT		event,
						ATMLIB_MPL_CAR_TAG			payload);

static void AppListener		(ATMLIB_MPL_CAR_EVENT event, ATMLIB_MPL_CAR_TAG payload);
static void SessionListener	(ATMLIB_MPL_CAR_EVENT event, ATMLIB_MPL_CAR_TAG payload);
static void ModuleListener	(ATMLIB_MPL_CAR_EVENT event, ATMLIB_MPL_CAR_TAG payload, CARMAN_MODULE_TYPE module_type);

static void Carman_SignalStatusListener(uint32_t xconn, ATMLIB_MPL_SIGNAL_STATUS signal_status);
static void Carman_XConnListener(uint32_t xconn);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS CARMAN_ML_RunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request)
{
	ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_RunLevelRequest)
	ATMLIB_MPL_CAR_STATUS mhc_status = ATMLIB_MPL_CAR_STATUS_OK;
	
	switch(run_level_request)
	{
	case E_ATM_RUN_LEVEL_REQUEST_STATE_INIT:
		RunLevelRequestInitialise();
		break;

	case E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE: 
		IsMhcInitialise = true;
		break;

	case E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN:
		RunLevelRequestShutdown();
		break;
		
	default:
		break;
	}
	
	return mhc_status;				
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_ML_ActivateListener(CARMAN_MODULE_TYPE	module_type)
{
	ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_ActivateListener)
	SYSTEM_STATUS			status = CARMAN_STATUS_OK;
	ATMLIB_MPL_CAR_STATUS	mhc_status;
	MHC_API_CLIENT_INFO		client_info = {0};
    errno_t rc;

	ATM_LOG_LOW_REPORT_1("Start, module type:%d",module_type);
	ATM_XERR_CHECK_RAISE(module_type < CARMAN_MODULE_TYPE_LAST, status, CARMAN_STATUS_ERROR);
	ATM_XJMP_GO_S(CarmanMhcModulesListener[module_type].is_active == false);

	CarmanMhcModulesListener[module_type].is_active	= true;
	if (CarmanMhcLoader.num_of_listen_modules == 0)
	{	/* first listener - CreateClient */
		ATM_LOG_LOW_REPORT_0("Create Client"); 
        rc = strcpy_s((char*)client_info.app_name, MHC_API_MAX_APPLICATION_NAME_LENGTH, CampainAppName);
        ATM_XERR_GO(rc == EOK);

		client_info.listener = CarmanListener;
		mhc_status = ATMLIB_MPL_CAR_CLIENT_CreateClient (&client_info, &CarmanMhcLoader.client_handle);
		ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(mhc_status), status, CARMAN_STATUS_ERROR);
		IsMhcRegistered = true;
	}

	if (CarmanMhcLoader.num_of_listen_modules > 0)
	{
		TryReopenModule(module_type);
	}


	CarmanMhcLoader.num_of_listen_modules++;

	ATM_EXIT_POINT
    return (status);
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_ML_DeactivateListener(CARMAN_MODULE_TYPE	module_type)
{
	ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_DeactivateListener)
	ATMLIB_MPL_CAR_STATUS	mhc_status; 
	SYSTEM_STATUS			status = CARMAN_STATUS_OK;
	uint32_t 				i;

	ATM_LOG_LOW_REPORT_0("Start"); 
	ATM_XERR_CHECK_RAISE(module_type < CARMAN_MODULE_TYPE_LAST, status, CARMAN_STATUS_ERROR);
	ATM_XJMP_GO_S(CarmanMhcModulesListener[module_type].is_active == true);

	CarmanMhcModulesListener[module_type].is_active	= false;
	CarmanMhcModulesListener[module_type].is_opened	= false;
	CarmanMhcModulesListener[module_type].is_monitored	= false;
	CarmanMhcModulesListener[module_type].acquire_request_pending	= false;
	CarmanMhcModulesListener[module_type].reopen_on_resume	= false;
	CarmanMhcModulesListener[module_type].ver_num	= 0;
	CarmanMhcModulesListener[module_type].is_present_in_application= false;    
	
	CarmanMhcLoader.num_of_listen_modules--;

	if (CarmanMhcLoader.num_of_listen_modules == 0)
	{	/* Last listener - CreateClient */
		ATM_LOG_LOW_REPORT_0("Destroy Client"); 
		mhc_status = ATMLIB_MPL_CAR_CLIENT_DestroyClient(CarmanMhcLoader.client_handle);
		ATM_ASSERT(SYSTEM_STATUS_IS_OK(mhc_status));
		IsMhcRegistered = false;

		CarmanMhcLoader.session_state = E_SESSION_STATE_NOT_INIT;
		CarmanMhcLoader.ready_to_open_modules = false;
		CarmanMhcLoader.acquiring_module = false;
		CarmanMhcLoader.need_to_open_module_on_resumed = false;
		for (i = 0U; i < MaxNumSessions; i++)
		{
			CarmanMhcLoader.app_info[i].media_connection = ILLEGAL_MEDIA_CONN;
		}
	}

	ATM_EXIT_POINT
    return (status);
}

/*===========================================================================*/
void CARMAN_ML_HandleMessage(const ATMLIB_MSG *msg)
{
	ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_HandleMessage)
	MHC_API_APPLICATION_INFO	*new_app;
	ATMLIB_MPL_CAR_STATUS		mhc_status;
	CARMAN_MODULE_TYPE module_type;
	CARMAN_MODULE_TYPE updated_module_type;
	ATMLIB_MSG newMsg;
    errno_t rc;
    int indicator;
    uint32_t xconn;
    ATMLIB_MPL_SIGNAL_STATUS signal_status;

	ATM_XERR_GO_P(msg->msg_class, E_CARMAN_MSG_CLASS_MHC_LISTENER);
	switch (msg->type)
	{
		case E_CARMAN_ML_MSG_TYPE_MHC_APP_FOUND:
			ATM_LOG_MIL_1("E_CARMAN_ML_MSG_TYPE_MHC_APP_FOUND: session_state = %d", CarmanMhcLoader.session_state);
			new_app = (MHC_API_APPLICATION_INFO*)msg->info.vfp[0];
			if (CarmanMhcLoader.session_state == E_SESSION_STATE_NOT_INIT)
			{	/* Add new app */
				StartSession(new_app);
			}
			else if (CarmanMhcLoader.session_state == E_SESSION_STATE_SUSPEND)
			{
				TryToResumeSession();
			}
			else
			{
				/*Do not remove this else. Nothing to do in this case*/
			}
			break;

		case E_CARMAN_ML_MSG_TYPE_MHC_SESSION_AC_ACQUIRED:
			ATM_LOG_MIL_0("E_CARMAN_ML_MSG_TYPE_MHC_SESSION_AC_ACQUIRED");
			/* Application container is acquired */
			CarmanMhcLoader.ready_to_open_modules = true;
			StartAllModules();
			break;
		case E_CARMAN_ML_MSG_TYPE_MHC_SESSION_AC_VERSION_CHANGED:
			ATM_LOG_MIL_0("E_CARMAN_ML_MSG_TYPE_MHC_SESSION_AC_VERSION_CHANGED");
			CarmanMhcLoader.ready_to_open_modules = true;            
			/* If any one of campaign module version changes need to process all the campaign modules if any only for BSKYB_HD_PVR platform*/
			if(MultipleCampaignModuleProcessingEnabled)
			{
				StartAllCampaignModules();
			}
			StartNewModule();
			break;    
		case E_CARMAN_ML_MSG_TYPE_MHC_SESSION_SUSPEND:
			ATM_LOG_MIL_0("E_CARMAN_ML_MSG_TYPE_MHC_SESSION_SUSPEND");
			CarmanMhcLoader.ready_to_open_modules = false;
			CarmanMhcLoader.session_state = E_SESSION_STATE_SUSPEND;
			TryToResumeSession();
			break;

		case E_CARMAN_ML_MSG_TYPE_MHC_SESSION_RESUME_FAILED:
			ATM_LOG_MIL_0("E_CARMAN_ML_MSG_TYPE_MHC_SESSION_RESUME_FAILED");
			CarmanMhcLoader.ready_to_open_modules = false;
			CarmanMhcLoader.session_state = E_SESSION_STATE_SUSPEND;
			break;

		case E_CARMAN_ML_MSG_TYPE_MHC_SESSION_RESUMED:
			ATM_LOG_MIL_0("E_CARMAN_ML_MSG_TYPE_MHC_SESSION_RESUMED");
			CarmanMhcLoader.ready_to_open_modules = true;
			CarmanMhcLoader.session_state = E_SESSION_STATE_RUNNING;
			if (CarmanMhcLoader.need_to_open_module_on_resumed == true)
			{
				ResumeModules();
				CarmanMhcLoader.need_to_open_module_on_resumed = false;
			}
			break;

		case E_CARMAN_ML_MSG_TYPE_MHC_MODULE_TRY_OPEN:
			module_type = (CARMAN_MODULE_TYPE)msg->info.s[0];
			ATM_LOG_MIL_1("[module =%s] E_CARMAN_ML_MSG_TYPE_MHC_MODULE_TRY_OPEN",CarmanMhcModulesListener[module_type].module_name);
			StartSingleModule(module_type);
			break;

		case E_CARMAN_ML_MSG_TYPE_MHC_MODULE_OPENED:
#if defined(__LP64__)
			module_type = (CARMAN_MODULE_TYPE)msg->info.s[8];
#else
			module_type = (CARMAN_MODULE_TYPE)msg->info.s[4];
#endif
			ATM_LOG_MIL_1("[module =%s] E_CARMAN_ML_MSG_TYPE_MHC_MODULE_OPENED",CarmanMhcModulesListener[module_type].module_name);
			ProcessModule(module_type, msg->info.l[0], (uint8_t*)msg->info.vfp[1]); /*lint !e923  we want to send the msg data as a pointer, we need to cast */
			ModuleOpenedMsgReceived=true;
			ATM_LOG_HIGH_REPORT_1("WaitForModuleToBeOpenedToAbort=%d", WaitForModuleToBeOpenedToAbort);

			if(WaitForModuleToBeOpenedToAbort)
			{
				WaitForModuleToBeOpenedToAbort=false;
				ATM_LOG_LOW_REPORT_0("Sending message to campman thread for aboting the current manifest processing");

				/* Post the message to CAMPMAN thread for aborting the current manifest processing */
				newMsg.msg_class = E_CAMPMAN_MSG_CLASS_MANAGER;
				newMsg.type = E_CAMPMAN_MSG_TYPE_MANAGER_ABORT_CURRENT_MANIFEST_PROCESSING;

				(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CAMPMAN, &newMsg);
			}

			break;

		case E_CARMAN_ML_MSG_TYPE_MHC_MODULE_NEW_VER:
#if defined(__LP64__)
			module_type = (CARMAN_MODULE_TYPE)msg->info.s[4];
#else
			module_type = (CARMAN_MODULE_TYPE)msg->info.s[2];
#endif
			ATM_LOG_MIL_2("[module =%s] E_CARMAN_ML_MSG_TYPE_MHC_MODULE_NEW_VER [new ver=%d]",CarmanMhcModulesListener[module_type].module_name,msg->info.l[0]);
			GetNewModuleVer(module_type, msg->info.l[0]);
			break;

		case E_CARMAN_ML_MSG_TYPE_TRY_TO_REOPEN_MODULE:
			module_type = (CARMAN_MODULE_TYPE)msg->info.s[0];
			ATM_LOG_MIL_1("[module =%s] E_CARMAN_ML_MSG_TYPE_TRY_TO_REOPEN_MODULE",CarmanMhcModulesListener[module_type].module_name);
			TryReopenModule(module_type);
			break;

		case E_CARMAN_ML_MSG_TYPE_MHC_MODULE_DELETE:
			module_type = (CARMAN_MODULE_TYPE)msg->info.s[0];
			ATM_LOG_MIL_1("[module =%s] E_CARMAN_ML_MSG_TYPE_MHC_MODULE_DELETE ",CarmanMhcModulesListener[module_type].module_name);
			mhc_status = ATMLIB_MPL_CAR_FDM_MODULE_DeleteModule(CarmanMhcModulesListener[module_type].module_handle);
			ATM_XERR_GO_STR((mhc_status == MHC_API_STATUS_OK), "mhc_status ", mhc_status);
			break;

		case E_CARMAN_ML_MSG_TYPE_MHC_MODULE_MONITOR:
			/* Monitor is called after the first time the module was opened and module_handle was obtained */
			/* Module Handle is not expected to change */
			module_type = (CARMAN_MODULE_TYPE)msg->info.s[0];
			ATM_LOG_MIL_1("[module =%s] E_CARMAN_ML_MSG_TYPE_MHC_MODULE_MONITOR",CarmanMhcModulesListener[module_type].module_name);
			ATM_LOG_LOW_REPORT_2("[0x%x] Monitor module version: module name=%s", 
									CarmanMhcModulesListener[module_type].module_handle,
									CarmanMhcModulesListener[module_type].module_name);

            /* Apart from BSKYB_HD_PVR platform modules are monitored based on Module version change*/
            if(!MultipleCampaignModuleProcessingEnabled)
            {
                /* Notify Mode */
                mhc_status = ATMLIB_MPL_CAR_MODULE_MonitorModuleVersion(CarmanMhcLoader.session_handle,
                                                                        MHC_API_INVALID_HANDLE,
                                                                        (uint8_t *)CarmanMhcModulesListener[module_type].module_name,
                                                                         MHC_API_MODULE_MONITOR_MODE_NOTIFY,
                                                                         true, 
                                                                         NULL ); 
                if (mhc_status == ATMLIB_MPL_CAR_STATUS_MODULE_ALREADY_MONITORED)
                {
                    ATM_LOG_LOW_REPORT_0("Received ATMLIB_MPL_CAR_STATUS_MODULE_ALREADY_MONITORED");
                }
            }
            /* For BSKYB_HD_PVR platform ADT and PRM modules are monitored based on Module version change and CMP modules are processed based on AC version change*/
            else
            {
                rc = strcmp_s(CarmanMhcModulesListener[module_type].module_name, MAX_MODULE_NAME, DEFAULT_ML_CAMPAIGN_MODULE_NAME, &indicator);
                ATM_XERR_GO(rc == EOK);

                if(indicator != 0)
                {
                    indicator = strncmp(CarmanMhcModulesListener[module_type].module_name, DEFAULT_ML_CAMPAIGN_MULTIPLE_MODULE_NAME,7);

                    if(indicator != 0)
                    {
                        /* Notify Mode */
                        mhc_status = ATMLIB_MPL_CAR_MODULE_MonitorModuleVersion(CarmanMhcLoader.session_handle,
                                                                                MHC_API_INVALID_HANDLE,
                                                                                (uint8_t *)CarmanMhcModulesListener[module_type].module_name,
                                                                                 MHC_API_MODULE_MONITOR_MODE_NOTIFY,
                                                                                 true, 
                                                                                 NULL ); 
                        if (mhc_status == ATMLIB_MPL_CAR_STATUS_MODULE_ALREADY_MONITORED)
                        {
                            ATM_LOG_LOW_REPORT_0("Received ATMLIB_MPL_CAR_STATUS_MODULE_ALREADY_MONITORED");
                        }
                    }
                }
            }
			/* Carrousel Manager Finished Acquiring Current Module. 
			   A New Module Can Be Acuired Now */
			CarmanMhcLoader.acquiring_module = false;
			if (CheckModulesForNewVersionUpdates(&updated_module_type) == true)
			{
				ATM_XERR_GO((updated_module_type>CARMAN_MODULE_TYPE_INVALID)&&(updated_module_type<CARMAN_MODULE_TYPE_LAST));
				newMsg.msg_class = E_CARMAN_MSG_CLASS_MHC_LISTENER;
				newMsg.type = E_CARMAN_ML_MSG_TYPE_MHC_MODULE_NEW_VER;
				newMsg.info.l[0] = CarmanMhcModulesListener[updated_module_type].ver_num;
#if defined(__LP64__)
				newMsg.info.s[4] = (uint16_t)updated_module_type;
#else
				newMsg.info.s[2] = (uint16_t)updated_module_type;
#endif
				ATM_LOG_HIGH_REPORT_2("Now Aquiring Module type: %d, new ver = %d", updated_module_type, CarmanMhcModulesListener[updated_module_type].ver_num);
			    (void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &newMsg);
			}

 			break;
 			
        case E_CARMAN_ML_MSG_TYPE_COMMON_XCONN:
            ATM_LOG_HIGH_REPORT_0("E_CARMAN_ML_MSG_TYPE_COMMON_XCONN");
            xconn = (CARMAN_MODULE_TYPE)msg->info.l[0];
            HandleCommonXConnEvent(xconn);
            break;

        case E_CARMAN_ML_MSG_TYPE_SIGNAL_STATUS:
            ATM_LOG_HIGH_REPORT_0("E_CARMAN_ML_MSG_TYPE_SIGNAL_STATUS");
            xconn = (CARMAN_MODULE_TYPE)msg->info.l[0];
            signal_status = (CARMAN_MODULE_TYPE)msg->info.l[1];
            HandleSignalStatusEvent(xconn,signal_status);
            break;

		default :
			ATM_LOG_WARNING_1("Message type unknown (%d)", msg->type);
			break;
	}

	ATM_EXIT_POINT
	return;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_ML_CloseModule(CARMAN_MODULE_TYPE	module_type)
{
	ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_CloseModule)
	ATMLIB_MPL_CAR_STATUS	mhc_status;
	SYSTEM_STATUS			status = CARMAN_STATUS_OK;

	ATM_LOG_LOW_REPORT_1("Complete Processing Module type - %d", module_type);
	ATM_XERR_CHECK_RAISE(module_type > CARMAN_MODULE_TYPE_INVALID, status, CARMAN_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE(module_type < CARMAN_MODULE_TYPE_LAST, status, CARMAN_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE_P(CarmanMhcModulesListener[module_type].is_active, true, status, CARMAN_STATUS_ERROR);
	ATM_XJMP_GO_S(CarmanMhcModulesListener[module_type].is_opened == true);

	CarmanMhcModulesListener[module_type].is_opened = false;
	if((module_type == CARMAN_MODULE_TYPE_CAMPAIGN) && (MultipleCampaignModuleProcessingEnabled))
	{
		IsCmpModuleWaitingForAcquisition = false;
	}
       ModuleOpenedMsgReceived=false;

	mhc_status = ATMLIB_MPL_CAR_MODULE_CloseModule(CarmanMhcModulesListener[module_type].module_handle);
	ATM_XERR_CHECK_RAISE_P(mhc_status, ATMLIB_MPL_CAR_STATUS_OK, status, CARMAN_STATUS_ERROR);
	
	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_ML_ReOpenModule(CARMAN_MODULE_TYPE	module_type)
{
	ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_ReOpenModule)
	ATMLIB_MSG		msg;
	SYSTEM_STATUS	status = CARMAN_STATUS_OK;

	ATM_LOG_LOW_REPORT_1("Try to reopen Module type - %d", module_type);
	ATM_XERR_CHECK_RAISE(module_type < CARMAN_MODULE_TYPE_LAST, status, CARMAN_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE_P(CarmanMhcModulesListener[module_type].is_active, true, status, CARMAN_STATUS_ERROR);
	ATM_XJMP_GO_S(CarmanMhcModulesListener[module_type].is_opened == false);

	msg.msg_class = E_CARMAN_MSG_CLASS_MHC_LISTENER;
	msg.type = E_CARMAN_ML_MSG_TYPE_TRY_TO_REOPEN_MODULE;
	msg.info.s[0] = module_type;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

	status = CARMAN_STATUS_OK;
	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
void CARMAN_ML_PrintDebug(void)
{
	ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_PrintDebug)
	uint32_t i;

	ATM_LOG_LOW_REPORT_3("Handels:[0x%x, 0x%x], session state:%d",
							CarmanMhcLoader.client_handle,
							CarmanMhcLoader.session_handle,
							CarmanMhcLoader.session_state);

	for (i = 0U; i < MaxNumSessions; i++)
	{
		ATM_LOG_LOW_REPORT_3("[%p] app_info[%d]: media_connection = %d", 
								&CarmanMhcLoader.app_info[i], 
								i, 
								CarmanMhcLoader.app_info[i].media_connection);
	}
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static void RunLevelRequestInitialise(void)
{
	ATM_DEBUG_DEFINE_FUNC(RunLevelRequestInitialise)
	SYSTEM_STATUS		 status;
	SYSTEM_STATUS		 tmpStatus;
	SYSTEMCONFIG_HANDLE  file_handle = SYSTEMCONFIG_HANDLE_INVALID;
	uint32_t			 strSize;
	uint32_t			 maxModuleSize;
	uint32_t 			 i;
	MEMMAN_API_MemoryPoolHandle* CARMAN_MemPool = NULL;
	errno_t rc;


	ATM_LOG_LOW_REPORT_0("Start");

	IsMhcInitialise = false; 
	IsMhcRegistered = false;

	for (i = 0U; i < CARMAN_MAX_NUM_RESOURCES; i++)
	{
		CarmanMhcModulesListener[i].is_active = false;
		CarmanMhcModulesListener[i].is_opened = false;
		CarmanMhcModulesListener[i].is_monitored = false;
		CarmanMhcModulesListener[i].acquire_request_pending = false;
		CarmanMhcModulesListener[i].reopen_on_resume	= false;
		CarmanMhcModulesListener[i].module_type = i;
		CarmanMhcModulesListener[i].module_handle = (uint32_t)ATMLIB_MPL_CAR_INVALID_HANDLE;
		CarmanMhcModulesListener[i].ver_num = i;
		CarmanMhcModulesListener[i].is_present_in_application= false;			 
	}

	/* read from config file */
	status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);	

	strSize = MAX_APP_NAME;
	status = SYSTEMCONFIG_GetStringValue(file_handle,
										 CARMAN_CONFIG_SECTION_NAME, 
										 CARMAN_CONFIG_APP_NAME_KEYWORD,
										 &strSize,
										 CampainAppName);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_1("failed to read %s from config, use default",CARMAN_CONFIG_APP_NAME_KEYWORD);
		rc = strcpy_s(CampainAppName, MAX_APP_NAME, DEFAULT_ML_APP_NAME);
        ATM_XERR_GO(rc == EOK);
	}

    /* Read APP ID PID value from Config File*/
    status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          CARMAN_CONFIG_SECTION_NAME,
                                          CARMAN_CONFIG_APP_ID_KEYWORD,
                                          &DynamicAppIdValue);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ATM_LOG_ERROR_1("failed to read %s from config, use default",CARMAN_CONFIG_APP_ID_KEYWORD);
        DynamicAppIdValue = DEFAULT_DYNAMIC_APP_ID_VALUE;
    }

    /* Read APP ROOT PID value from Config File*/
    status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          CARMAN_CONFIG_SECTION_NAME,
                                          CARMAN_CONFIG_APP_ROOT_PID_KEYWORD,
                                          &DynamicAppRootPIDValue);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ATM_LOG_ERROR_1("failed to read %s from config, use default",CARMAN_CONFIG_APP_ROOT_PID_KEYWORD);
        DynamicAppRootPIDValue = DEFAULT_DYNAMIC_APP_ROOT_PID_VALUE;
    }

    ATM_LOG_LOW_REPORT_2("Dynamic APP ID Value=[0X%X], APP ROOT PID Value=[0X%X]",DynamicAppIdValue,DynamicAppRootPIDValue);

	/* Set the MHC modules names for each module type: CMP, ADT */
	strSize = MAX_MODULE_NAME;

	status = SYSTEMCONFIG_GetStringValue(file_handle,
										  CARMAN_CONFIG_SECTION_NAME, 
										  "CMP_MODULE_NAME",
										  &strSize,
										  CarmanMhcModulesListener[CARMAN_MODULE_TYPE_CAMPAIGN].module_name);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read campaign module name from config, use default");
		rc = strcpy_s(CarmanMhcModulesListener[CARMAN_MODULE_TYPE_CAMPAIGN].module_name, MAX_MODULE_NAME,
				DEFAULT_ML_CAMPAIGN_MODULE_NAME);
        ATM_XERR_GO(rc == EOK);
	}

	status = SYSTEMCONFIG_GetStringValue(file_handle,
										  CARMAN_CONFIG_SECTION_NAME, 
										  "ADT_MODULE_NAME",
										  &strSize,
										  CarmanMhcModulesListener[CARMAN_MODULE_TYPE_ADT].module_name);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read campaign module name from config, use default");
		rc = strcpy_s(CarmanMhcModulesListener[CARMAN_MODULE_TYPE_ADT].module_name,  MAX_MODULE_NAME,
				DEFAULT_ML_ADT_MODULE_NAME);
        ATM_XERR_GO(rc == EOK);
	}

	status = SYSTEMCONFIG_GetStringValue(file_handle,
										  CARMAN_CONFIG_SECTION_NAME, 
										  "PROMO_MODULE_NAME",
										  &strSize,
										  CarmanMhcModulesListener[CARMAN_MODULE_TYPE_PROMO].module_name);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read promo module name from config, use default");
		rc = strcpy_s(CarmanMhcModulesListener[CARMAN_MODULE_TYPE_PROMO].module_name, MAX_MODULE_NAME,
				DEFAULT_ML_PROMO_MODULE_NAME);
        ATM_XERR_GO(rc == EOK);
	}
	strSize = MAX_MODULE_NAME;

	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
										 CARMAN_CONFIG_SECTION_NAME, 
										 CARMAN_CONFIG_NUM_SESSIONS_KEYWORD,
										 &MaxNumSessions);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_NUM_SESSIONS from config, use default");
		MaxNumSessions = DEFAULT_MAX_SESSIONS;
	}

	status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CARMAN, &CARMAN_MemPool);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);


	/* allocate max module memory size */
	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
										 "CARMAN_MEMORY_SECTION", 
										 CARMAN_CONFIG_MAX_MODULE_SIZE_KEYWORD,
										 &maxModuleSize);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_MODULE_SIZE from config, using default");
		maxModuleSize = CARMAN_MAX_MODULE_MEMORY_SIZE;
	}

	/* PROMOS */
	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
										  CAMPMAN_CONFIG_FILE_SECTION_NAME, 
										  "MAX_PROMO_IDS",
										  &MaxPromoIds);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_PROMO_IDS from config, using default ");
		MaxPromoIds = DEFAULT_MAX_PROMO_IDS;
	}

	ATM_LOG_LOW_REPORT_1("Max promo IDs:%d",MaxPromoIds);

	/* read Multiple Module campaign processing enabling value from Config file*/
	status = SYSTEMCONFIG_GetBooleanValue(file_handle,
										  CAMPMAN_CONFIG_FILE_SECTION_NAME, 
										  "ENABLE_MULTIPLE_MODULE_CAMPAIGN_PROCESSING",
										  &MultipleCampaignModuleProcessingEnabled);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read ENABLE_MULTIPLE_MODULE_CAMPAIGN_PROCESSING from config, using default ");
		MultipleCampaignModuleProcessingEnabled = DEFAULT_MULTIPLE_CAMPAIGN_MODULE_PROCESSING_ENABLED;
	}

	/* Read Maximum number of CMP modules supported from Config file*/
	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
										  CARMAN_CONFIG_SECTION_NAME, 
										  CARMAN_CONFIG_NUM_OF_CAMPAIGN_MODULES_KEYWORD,
										  &MaxNumOfCmpModulesSupported);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_NUM_OF_CAMPAIGN_MODULES_SUPPORTED from config, use default");
		MaxNumOfCmpModulesSupported = DEFAULT_MAX_CMP_MODULES_SUPPORTED;
	}

	/* Assign the total  number of modules to the listener variable*/
	MaxModuleListener = MaxNumOfCmpModulesSupported + DEFAULT_NUMBER_OF_MODULES;

	ATM_LOG_LOW_REPORT_1("Max Module listener:%d",MaxModuleListener);

	/*Generate the CMP modules name based on the number of modules configured in config file*/
	for (i = 0U; i < (MaxNumOfCmpModulesSupported - 1U); i++)
	{
		CampainMultipleModuleName[8] = (i + 1) + '0';

		ATM_LOG_LOW_REPORT_1("Module names:%s",CampainMultipleModuleName);

		rc = strncpy_s(CarmanMhcModulesListener[CARMAN_MODULE_TYPE_CAMPAIGN_EXT_N + i].module_name, MAX_MODULE_NAME,
		               CampainMultipleModuleName,strnlen_s(CampainMultipleModuleName, MAX_MODULE_NAME));
		ATM_XERR_GO(rc == EOK);

		ATM_LOG_LOW_REPORT_1("Multiple CMP module names=%s",CarmanMhcModulesListener[CARMAN_MODULE_TYPE_CAMPAIGN_EXT_N + i].module_name);

	}
	CarmanMhcLoader.client_module_memory_info.memory = NULL;
	CarmanMhcLoader.client_module_memory_info.memory_size = maxModuleSize;
	CarmanMhcLoader.client_module_memory_info.memory = (uint8_t *)MEMMAN_API_CallocStaticP(CARMAN_MemPool, 1U, maxModuleSize);
	ATM_XERR_CHECK_RAISE( CarmanMhcLoader.client_module_memory_info.memory != NULL, status, CARMAN_STATUS_ERROR);

	/* allocate app info array */
	CarmanMhcLoader.app_info = MEMMAN_API_CallocStaticP(CARMAN_MemPool, 
												MaxNumSessions,
												sizeof(MHC_API_APPLICATION_INFO));
	ATM_XERR_CHECK_RAISE( CarmanMhcLoader.app_info != NULL, status, CARMAN_STATUS_ERROR);

	for (i = 0U; i < MaxNumSessions; i++)
	{
		CarmanMhcLoader.app_info[i].media_connection = ILLEGAL_MEDIA_CONN;
	}

	CarmanMhcLoader.num_of_listen_modules = 0;
	CarmanMhcLoader.ready_to_open_modules = false;
	CarmanMhcLoader.acquiring_module = false;
	CarmanMhcLoader.need_to_open_module_on_resumed = false;
	CarmanMhcLoader.session_state = E_SESSION_STATE_NOT_INIT;
	IsCmpModuleWaitingForAcquisition = false;
	/*tbd - what is this??? does not compile*/ 
	/*CarmanMhcLoader.module_handle = ATMLIB_MPL_CAR_INVALID_HANDLE;*/

    status = ATMLIB_MPL_CAR_RegisterXConnCallback(Carman_XConnListener);
    ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CARMAN_STATUS_ERROR);

    status = ATMLIB_MPL_CAR_RegisterSignalStatusCallback(Carman_SignalStatusListener);
    ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CARMAN_STATUS_ERROR);

	ATM_EXIT_POINT

	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		tmpStatus = SYSTEMCONFIG_CloseFile(file_handle);
		ATM_XDEBUG_CHECK_P(tmpStatus, SYSTEMCONFIG_STATUS_OK);
	}
}

/*---------------------------------------------------------------------------*/
/** @brief Term this Module. This function will release all resource allocated by 
			this Module (handles to the MHC carousel)
    @return None
*/
static void RunLevelRequestShutdown(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(RunLevelRequestShutdown)
	ATMLIB_MPL_CAR_STATUS mhc_status; 
    SYSTEM_STATUS		  status;
    MEMMAN_API_MemoryPoolHandle* CARMAN_MemPool = NULL;


	ATM_LOG_LOW_REPORT_0("Start");
	if (IsMhcRegistered == true)
	{
		mhc_status = ATMLIB_MPL_CAR_CLIENT_DestroyClient(CarmanMhcLoader.client_handle);
		if (!(SYSTEM_STATUS_IS_OK(mhc_status)))
		{
			ATM_LOG_WARNING_1("Destroy Carousel Client Failed. stat: %u", (uint32_t)mhc_status); 
		}
		/*ATM_LOG_HIGH_REPORT_1*/
		IsMhcRegistered = false;
	}

	IsMhcInitialise = false;

	status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CARMAN, &CARMAN_MemPool);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
	
	/* release module memory */
	if (CarmanMhcLoader.client_module_memory_info.memory != NULL)
	{
		status = MEMMAN_API_FreeStaticP(CARMAN_MemPool, CarmanMhcLoader.client_module_memory_info.memory);
		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);	
	}

	/* release app info array */
	if (CarmanMhcLoader.app_info != NULL)
	{
		status = MEMMAN_API_FreeStaticP(CARMAN_MemPool, CarmanMhcLoader.app_info);
		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);	
	}

	ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
static MHC_API_APPLICATION_INFO *WriteAppInfo(void)
{
	ATM_DEBUG_DEFINE_FUNC(WriteAppInfo)

	MHC_API_APPLICATION_INFO *app_info;
	static uint8_t s_CurAppInfoArrPosition = 0U;
		
	app_info = &CarmanMhcLoader.app_info[s_CurAppInfoArrPosition];

	ATM_LOG_LOW_REPORT_2("WriteAppInfo, index = %d, prev_media_conn = %d", s_CurAppInfoArrPosition, CarmanMhcLoader.app_info[s_CurAppInfoArrPosition].media_connection);

	s_CurAppInfoArrPosition = (s_CurAppInfoArrPosition+1)%MaxNumSessions;
	
	return (app_info);
}

/*---------------------------------------------------------------------------*/
static bool CheckModulesForNewVersionUpdates(CARMAN_MODULE_TYPE *updated_module_type)
{
	ATM_DEBUG_DEFINE_FUNC(CheckModulesForNewVersionUpdates)
        
	uint8_t i_ind = 0U;
	uint32_t loop_counter = 0U;
	bool returnStatus = false;

	for (i_ind=0U; i_ind<MaxModuleListener;i_ind++)
	{
		if(!FirstModuleProcessComplete)
		{
			if (CarmanMhcModulesListener[i_ind].acquire_request_pending == true)
			{
				CarmanMhcModulesListener[i_ind].acquire_request_pending = false;
				*updated_module_type = CarmanMhcModulesListener[i_ind].module_type;
				returnStatus = true;
				ATM_LOG_LOW_REPORT_2("module type = %d,IsModulePendingForProcessing = %d", CarmanMhcModulesListener[i_ind].module_type, FirstModuleProcessComplete);
				break;
			}
		}
		else
		{
			/* Process all the CMP modules which is present in queue*/
			for(loop_counter = 0U; loop_counter < (MaxNumOfCmpModulesSupported - 1U); loop_counter++)
			{
				if(CarmanMhcModulesListener[i_ind].module_type == (CARMAN_MODULE_TYPE_CAMPAIGN_EXT_N + loop_counter))
				{
					if (CarmanMhcModulesListener[i_ind].acquire_request_pending == true)
					{
						CarmanMhcModulesListener[i_ind].acquire_request_pending = false;
						*updated_module_type = CarmanMhcModulesListener[i_ind].module_type;
						returnStatus = true;
						ATM_LOG_LOW_REPORT_2("module type = %d,IsModulePendingForProcessing = %d", CarmanMhcModulesListener[i_ind].module_type, FirstModuleProcessComplete);
						break;
					}
				}
			}

			if(returnStatus)
			{
				ATM_LOG_LOW_REPORT_0("Breaking the entire loop");
				break;
			}

		}
	}

	ATM_LOG_LOW_REPORT_1("Found new module for new version upde:%d", returnStatus);

    
	return returnStatus;
}

/*---------------------------------------------------------------------------*/
static void StartSession(MHC_API_APPLICATION_INFO *app_info)
{
	ATM_DEBUG_DEFINE_FUNC(StartSession)
    ATMLIB_MPL_CAR_STATUS			mhc_status = ATMLIB_MPL_CAR_STATUS_OK;
    MHC_API_SESSION_INFO    session_info;
	MHC_API_SESSION_EXTRA_DATA extra_data;

	ATM_XERR_AB(app_info != NULL);

	/* Create session for the ADT */
    session_info.app_id				= app_info->app_id;
	session_info.app_pid			= app_info->root_pid;
	session_info.media_connection	= app_info->media_connection;
	session_info.max_open_files		= 0U;	/* Not using HDD */
	session_info.flags				= (uint32_t)MHC_API_SESSION_FLAG_ACQUIRE_AC;
	extra_data.data_type			= MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
	extra_data.data					= 0U;
	session_info.extra_data			= &extra_data; 
    session_info.extra_data_count   = 1;

	ATM_LOG_MIL_3("Open session, app_id:%d, pid:0x%X, XCONNECTION:0x%X",
							session_info.app_id,
							session_info.app_pid,
							session_info.media_connection);

	mhc_status = ATMLIB_MPL_CAR_SESSION_CreateSession(CarmanMhcLoader.client_handle, 
											   &CarmanMhcLoader.session_handle, 
											   &session_info);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(mhc_status));
	CarmanMhcLoader.session_state = E_SESSION_STATE_RUNNING;

	ATM_EXIT_POINT
	if (mhc_status != ATMLIB_MPL_CAR_STATUS_OK)
	{	/* release this app_info */
		app_info->media_connection = ILLEGAL_MEDIA_CONN;
	}
}
/*---------------------------------------------------------------------------*/
static void ResumeModules(void)
{
	uint8_t				i_ind;

	for (i_ind=0U; i_ind<MaxModuleListener; i_ind++)
	{
		if (CarmanMhcModulesListener[i_ind].reopen_on_resume == true)
		{
			CarmanMhcModulesListener[i_ind].reopen_on_resume = false;
			StartSingleModule(i_ind);
		}
	}
}

/*---------------------------------------------------------------------------*/
static void CheckModulePresentInAppli(void)
{
	ATM_DEBUG_DEFINE_FUNC(CheckModulePresentInAppli)
    MHC_API_NM_MODULE_INFO module_info = {0};
    MHC_API_STATUS mhc_status;
    uint16_t total_module_info;
    uint16_t count=0;
    uint16_t i=0;
    uint8_t j=0;
    int result = 0;
    int result_1 = 0;
    errno_t rc;

    NumberOfCampaignModules = 0u;

    mhc_status = ATMLIB_MPL_CAR_ACNM_GetModuleCount(CarmanMhcLoader.session_handle,&count);

    ATM_XERR_GO_STR((mhc_status == MHC_API_STATUS_OK), "mhc_status ", mhc_status);
    ATM_LOG_MIL_1("Found %u modules in application",count);
    for (i=0;i<count;i++)
    {
        mhc_status = ATMLIB_MPL_CAR_ACNM_GetModuleInfoByIndex(CarmanMhcLoader.session_handle,i,1U,&module_info,&total_module_info);
        ATM_XERR_GO_STR((mhc_status == MHC_API_STATUS_OK), "mhc_status ", mhc_status);

        ATM_LOG_LOW_REPORT_2("Check whether module:%s present in the application,module_info.name_length:%u",module_info.name,module_info.name_length);                
        for (j=0;j<MaxModuleListener;j++)
        {    
            result = strncmp(CarmanMhcModulesListener[j].module_name, (char*)module_info.name, module_info.name_length);
           
            ATM_LOG_LOW_REPORT_4("CarmanMhcModulesListener[%u].module_name:%s,module_info.name:%s result:%u",j,CarmanMhcModulesListener[j].module_name,module_info.name,result);
            if (result == 0 )
            {
                CarmanMhcModulesListener[j].is_present_in_application = true;

                if(MultipleCampaignModuleProcessingEnabled)
                {
                    rc = strcmp_s(CarmanMhcModulesListener[j].module_name, MAX_MODULE_NAME, DEFAULT_ML_CAMPAIGN_MODULE_NAME, &result);
                    ATM_XERR_GO(rc == EOK);

                    result_1 = strncmp(CarmanMhcModulesListener[j].module_name, DEFAULT_ML_CAMPAIGN_MULTIPLE_MODULE_NAME,7);

                    if((result == 0 ) || (result_1 == 0 ))
                    {
                        /* If module name is either CMP or CMP_EXT_N increase the NumberOfCampaignModules*/
                        Campaign_module_ver_num[NumberOfCampaignModules] = module_info.version;
                        NumberOfCampaignModules++;
                        Module_ver_num[j] = module_info.version;
                        ATM_LOG_LOW_REPORT_3("Module present in application = %s, module count = %d, version number = %d",CarmanMhcModulesListener[j].module_name,NumberOfCampaignModules,Module_ver_num[j]);
                    }
                }
                ATM_LOG_MIL_1("Module:%s present in the application",CarmanMhcModulesListener[j].module_name);
                break;
            }
        }
    }

    ATM_EXIT_POINT
    return;
}

/*---------------------------------------------------------------------------*/
static void StartNewModule(void)
{
	ATM_DEBUG_DEFINE_FUNC(StartNewModule)
    MHC_API_NM_MODULE_INFO module_info = {0};        
    ATMLIB_MPL_CAR_STATUS	mhc_status;
	uint8_t				i;
    uint8_t j=0;    
    uint16_t count=0;
    uint16_t total_module_info;    
    int result = 0;    
    char  promo_file_name_temp[ATMLIB_PROMO_FULL_FILE_NAME_LENGTH];
    errno_t rc;

    mhc_status = ATMLIB_MPL_CAR_ACNM_GetModuleCount(CarmanMhcLoader.session_handle,&count);
    ATM_XERR_GO_STR((mhc_status == MHC_API_STATUS_OK), "mhc_status ", mhc_status);

    ATM_LOG_LOW_REPORT_1("Found %u modules in application",count);
    for (i=0;i<count;i++)
    {        
        mhc_status = ATMLIB_MPL_CAR_ACNM_GetModuleInfoByIndex(CarmanMhcLoader.session_handle,i,1U,&module_info,&total_module_info);
        ATM_XERR_GO_STR((mhc_status == MHC_API_STATUS_OK), "mhc_status ", mhc_status);

        ATM_LOG_LOW_REPORT_2("Check whether module:%s present in the application,module_info.name_length:%u",module_info.name,module_info.name_length);                        
        for (j=0;j<MaxModuleListener;j++)
        {
            result = strncmp(CarmanMhcModulesListener[j].module_name, (char*)module_info.name, module_info.name_length);
           
            ATM_LOG_LOW_REPORT_4("CarmanMhcModulesListener[%u].module_name:%s,module_info.name:%s result:%u",j,CarmanMhcModulesListener[j].module_name,module_info.name,result);
            if (result == 0 )
            {
                if(MultipleCampaignModuleProcessingEnabled)
                {
                    rc = strcmp_s(CarmanMhcModulesListener[j].module_name,MAX_MODULE_NAME,DEFAULT_ML_CAMPAIGN_MODULE_NAME, &result);
                    ATM_XERR_GO(rc == EOK);

                    if(result != 0)
                    {
                        result = strncmp(CarmanMhcModulesListener[j].module_name, DEFAULT_ML_CAMPAIGN_MULTIPLE_MODULE_NAME,7);

                        if(result != 0)
                        {
                            if ((CarmanMhcModulesListener[i].is_active == true) && (CarmanMhcModulesListener[i].is_present_in_application == false))
                            {
                                CarmanMhcModulesListener[j].is_present_in_application = true;
                                ATM_LOG_LOW_REPORT_1("New module:%s in the application",CarmanMhcModulesListener[j].module_name);
    
                                if (CarmanMhcLoader.acquiring_module == false)
                                {                    
                                    if ((CarmanMhcModulesListener[i].module_type == CARMAN_MODULE_TYPE_PROMO) && (MaxPromoIds != 0))
                                    {
                                        ATM_LOG_LOW_REPORT_3("[0x%x] Open module: module name=%s, data=%d", 
                                                                CarmanMhcModulesListener[i].module_handle,
                                                                CarmanMhcModulesListener[i].module_name,
                                                                CarmanMhcLoader.client_module_memory_info.memory);
                            
                                        mhc_status = CAMPMAN_GetPromoTempFileName(promo_file_name_temp);
                                        ATM_XERR_GO_STR((mhc_status == CAMPMAN_STATUS_OK), 
                                                        "mhc_status ", mhc_status);
                            
                                        ATM_LOG_MIL_DYNAMIC_SUBSTPROMO_DOWNLOAD_START();
                            
                                        ATM_LOG_LOW_REPORT_1("temp promo file name:%s",promo_file_name_temp);
                                        mhc_status = ATMLIB_MPL_CAR_ACNM_OpenModuleByName(CarmanMhcLoader.session_handle, 
                                                                       &CarmanMhcModulesListener[i].module_handle,
                                                                       (uint8_t *)CarmanMhcModulesListener[i].module_name, 
                                                                       MHC_API_MODULE_STORAGE_TYPE_POSIX,
                                                                       promo_file_name_temp);
                                        ATM_XERR_GO_STR((mhc_status == ATMLIB_MPL_CAR_STATUS_OK), 
                                                        "mhc_status ", mhc_status);
                                    }
                                    else
                                    {
                                    
                                        ATM_LOG_LOW_REPORT_3("[0x%x] Open module: module name=%s, data=%d", 
                                                                CarmanMhcModulesListener[i].module_handle,
                                                                CarmanMhcModulesListener[i].module_name,
                                                                CarmanMhcLoader.client_module_memory_info.memory);
                                    
                                        mhc_status = ATMLIB_MPL_CAR_ACNM_OpenModuleByName(CarmanMhcLoader.session_handle, 
                                                                       &CarmanMhcModulesListener[i].module_handle,
                                                                       (uint8_t *)CarmanMhcModulesListener[i].module_name, 
                                                                       MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY,
                                                                       &CarmanMhcLoader.client_module_memory_info);
                                        ATM_XERR_GO_STR((mhc_status == ATMLIB_MPL_CAR_STATUS_OK), 
                                                        "mhc_status ", mhc_status);
                                    
                                    }                
                                    CarmanMhcModulesListener[i].is_opened = true;
                                    CarmanMhcLoader.acquiring_module = true;
                                }
                                else
                                {
                                    CarmanMhcModulesListener[i].acquire_request_pending = true;
                                    ATM_LOG_HIGH_REPORT_1("Module %s is waiting for acquisition",
                                                             CarmanMhcModulesListener[i].module_name);
                                }
                            }
                        }
                        break;
                    }
                    break;
                }
                else
                {
                    if ((CarmanMhcModulesListener[i].is_active == true) && (CarmanMhcModulesListener[i].is_present_in_application == false))
                    {
                        CarmanMhcModulesListener[j].is_present_in_application = true;
                        ATM_LOG_LOW_REPORT_1("New module:%s in the application",CarmanMhcModulesListener[j].module_name);
                    
                        if (CarmanMhcLoader.acquiring_module == false)
                        {                    
                            if ((CarmanMhcModulesListener[i].module_type == CARMAN_MODULE_TYPE_PROMO) && (MaxPromoIds != 0))
                            {
                            ATM_LOG_LOW_REPORT_3("[0x%x] Open module: module name=%s, data=%d", 
                                                    CarmanMhcModulesListener[i].module_handle,
                                                    CarmanMhcModulesListener[i].module_name,
                                                    CarmanMhcLoader.client_module_memory_info.memory);
                        
                                mhc_status = CAMPMAN_GetPromoTempFileName(promo_file_name_temp);
                                ATM_XERR_GO_STR((mhc_status == CAMPMAN_STATUS_OK), 
                                                "mhc_status ", mhc_status);
                        
                                ATM_LOG_MIL_DYNAMIC_SUBSTPROMO_DOWNLOAD_START();
                        
                                ATM_LOG_LOW_REPORT_1("temp promo file name:%s",promo_file_name_temp);
                                mhc_status = ATMLIB_MPL_CAR_ACNM_OpenModuleByName(CarmanMhcLoader.session_handle, 
                                                               &CarmanMhcModulesListener[i].module_handle,
                                                               (uint8_t *)CarmanMhcModulesListener[i].module_name, 
                                                               MHC_API_MODULE_STORAGE_TYPE_POSIX,
                                                               promo_file_name_temp);
                                ATM_XERR_GO_STR((mhc_status == ATMLIB_MPL_CAR_STATUS_OK), 
                                                "mhc_status ", mhc_status);
                            }
                            else
                            {
                                
                                ATM_LOG_LOW_REPORT_3("[0x%x] Open module: module name=%s, data=%d", 
                                                        CarmanMhcModulesListener[i].module_handle,
                                                        CarmanMhcModulesListener[i].module_name,
                                                        CarmanMhcLoader.client_module_memory_info.memory);
                                
                                mhc_status = ATMLIB_MPL_CAR_ACNM_OpenModuleByName(CarmanMhcLoader.session_handle, 
                                                               &CarmanMhcModulesListener[i].module_handle,
                                                               (uint8_t *)CarmanMhcModulesListener[i].module_name, 
                                                               MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY,
                                                               &CarmanMhcLoader.client_module_memory_info);
                                ATM_XERR_GO_STR((mhc_status == ATMLIB_MPL_CAR_STATUS_OK), 
                                                "mhc_status ", mhc_status);
                                
                            }                
                            CarmanMhcModulesListener[i].is_opened = true;
                            CarmanMhcLoader.acquiring_module = true;
                        }
                        else
                        {
                            CarmanMhcModulesListener[i].acquire_request_pending = true;
                            ATM_LOG_HIGH_REPORT_1("Module %s is waiting for acquisition",
                                                     CarmanMhcModulesListener[i].module_name);
                        }     
                    }
                    break;
                }
            }
		}
	}

	ATM_EXIT_POINT
	return;
}



/*---------------------------------------------------------------------------*/
static void StartAllModules(void)
{
	ATM_DEBUG_DEFINE_FUNC(StartAllModules)
    ATMLIB_MPL_CAR_STATUS	mhc_status;
	uint8_t				i;
    char  promo_file_name_temp[ATMLIB_PROMO_FULL_FILE_NAME_LENGTH];

    CheckModulePresentInAppli();
	for (i=0U; i<MaxModuleListener; i++)
	{

		if ( (CarmanMhcModulesListener[i].is_active == true) && (CarmanMhcModulesListener[i].is_opened == false) && (CarmanMhcModulesListener[i].is_present_in_application == true) )
		{
			if (CarmanMhcLoader.acquiring_module == false)
			{

                if ((CarmanMhcModulesListener[i].module_type == CARMAN_MODULE_TYPE_PROMO) && (MaxPromoIds != 0))
                {
				ATM_LOG_LOW_REPORT_3("[0x%x] Open module: module name=%s, data=%d", 
										CarmanMhcModulesListener[i].module_handle,
										CarmanMhcModulesListener[i].module_name,
										CarmanMhcLoader.client_module_memory_info.memory);

                    mhc_status = CAMPMAN_GetPromoTempFileName(promo_file_name_temp);
                    ATM_XERR_GO_STR((mhc_status == CAMPMAN_STATUS_OK), 
	    							"mhc_status ", mhc_status);

                    ATM_LOG_MIL_DYNAMIC_SUBSTPROMO_DOWNLOAD_START();

                    ATM_LOG_LOW_REPORT_1("temp promo file name:%s",promo_file_name_temp);
                    mhc_status = ATMLIB_MPL_CAR_ACNM_OpenModuleByName(CarmanMhcLoader.session_handle, 
												   &CarmanMhcModulesListener[i].module_handle,
												   (uint8_t *)CarmanMhcModulesListener[i].module_name, 
												   MHC_API_MODULE_STORAGE_TYPE_POSIX,
												   promo_file_name_temp);
                    ATM_XERR_GO_STR((mhc_status == ATMLIB_MPL_CAR_STATUS_OK), 
	    							"mhc_status ", mhc_status);
                }
                else
                {
                    
                    ATM_LOG_LOW_REPORT_3("[0x%x] Open module: module name=%s, data=%d", 
                                            CarmanMhcModulesListener[i].module_handle,
                                            CarmanMhcModulesListener[i].module_name,
                                            CarmanMhcLoader.client_module_memory_info.memory);
                    
                    mhc_status = ATMLIB_MPL_CAR_ACNM_OpenModuleByName(CarmanMhcLoader.session_handle, 
												   &CarmanMhcModulesListener[i].module_handle,
												   (uint8_t *)CarmanMhcModulesListener[i].module_name, 
												   MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY,
												   &CarmanMhcLoader.client_module_memory_info);
                    ATM_XERR_GO_STR((mhc_status == ATMLIB_MPL_CAR_STATUS_OK), 
	    							"mhc_status ", mhc_status);
                    
                }              


				CarmanMhcModulesListener[i].is_opened = true;
				CarmanMhcLoader.acquiring_module = true;
			}
			else
			{
				CarmanMhcModulesListener[i].acquire_request_pending = true;
				ATM_LOG_HIGH_REPORT_1("Module %s is waiting for acquisition",
										 CarmanMhcModulesListener[i].module_name);
			}

		}
	}

	ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
static void StartSingleModule(CARMAN_MODULE_TYPE module_type)
{
    ATM_DEBUG_DEFINE_FUNC(StartSingleModule)
    ATMLIB_MPL_CAR_STATUS   mhc_status;
    char promo_file_name_temp[ATMLIB_PROMO_FULL_FILE_NAME_LENGTH];    
    bool Module_is_in_acquisition = false;

    ATM_LOG_LOW_REPORT_1("moduletype:%d",module_type);

    if ((CarmanMhcModulesListener[module_type].is_active == true) && (CarmanMhcModulesListener[module_type].is_opened == false) )
    {

        if (CarmanMhcLoader.acquiring_module == false) /* Currently not acquiring a module */
        {
            if ((module_type == CARMAN_MODULE_TYPE_PROMO) && (MaxPromoIds != 0))
            {                
                ATM_LOG_LOW_REPORT_3("[0x%x] Open Single module: module name=%s, data=%d", 
                                     CarmanMhcModulesListener[module_type].module_handle,
                                     CarmanMhcModulesListener[module_type].module_name,
                                     CarmanMhcLoader.client_module_memory_info.memory);
                mhc_status = CAMPMAN_GetPromoTempFileName(promo_file_name_temp);
                ATM_XERR_GO_STR((mhc_status == CAMPMAN_STATUS_OK),"mhc_status ", mhc_status);

                ATM_LOG_LOW_REPORT_1("temp promo file name:%s",promo_file_name_temp);

                ATM_LOG_MIL_DYNAMIC_SUBSTPROMO_DOWNLOAD_START();

                mhc_status = ATMLIB_MPL_CAR_ACNM_OpenModuleByName(CarmanMhcLoader.session_handle, 
                                                                  &CarmanMhcModulesListener[module_type].module_handle,
                                                                  (uint8_t *)CarmanMhcModulesListener[module_type].module_name, 
                                                                  MHC_API_MODULE_STORAGE_TYPE_POSIX,
                                                                  promo_file_name_temp);
                ATM_XERR_GO_STR((mhc_status == ATMLIB_MPL_CAR_STATUS_OK),"mhc_status ", mhc_status);
            }
            /* This is a condition to avoid if ADT module get deleted before CMP_EXT_1 is put into acquisition when trying to reopen modules when PAM/CA attribute profile change which is very edge case */
            else if((module_type == CARMAN_MODULE_TYPE_CAMPAIGN_EXT_N) && (IsCmpModuleWaitingForAcquisition) && (MultipleCampaignModuleProcessingEnabled))
            {
                CarmanMhcModulesListener[module_type].acquire_request_pending = true;
                Module_is_in_acquisition = true;
                ATM_LOG_HIGH_REPORT_1("Module %s is waiting for acquisition",
                CarmanMhcModulesListener[module_type].module_name);            
            }
            else
            {
                ATM_LOG_LOW_REPORT_3("[0x%x] Open Single module: module name=%s, data=%d", 
                                     CarmanMhcModulesListener[module_type].module_handle,
                                     CarmanMhcModulesListener[module_type].module_name,
                                     CarmanMhcLoader.client_module_memory_info.memory);

                mhc_status = ATMLIB_MPL_CAR_ACNM_OpenModuleByName(CarmanMhcLoader.session_handle, 
                                                                  &CarmanMhcModulesListener[module_type].module_handle,
                                                                  (uint8_t *)CarmanMhcModulesListener[module_type].module_name, 
                                                                  MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY,
                                                                  &CarmanMhcLoader.client_module_memory_info);
                if(mhc_status != ATMLIB_MPL_CAR_STATUS_OK)
                {
                    ATM_LOG_WARNING_1("Module %s is not present", CarmanMhcModulesListener[module_type].module_name);
                    GOTO_ATM_EXIT_LABEL;
                }

            }
            if(!Module_is_in_acquisition)
            {
                CarmanMhcModulesListener[module_type].is_opened = true;
                CarmanMhcLoader.acquiring_module = true;
            }
        }
        else
        {
            if((module_type == CARMAN_MODULE_TYPE_CAMPAIGN) && (MultipleCampaignModuleProcessingEnabled))
            {
                IsCmpModuleWaitingForAcquisition = true;
            }
            CarmanMhcModulesListener[module_type].acquire_request_pending = true;
            ATM_LOG_HIGH_REPORT_1("Module %s is waiting for acquisition",
            CarmanMhcModulesListener[module_type].module_name);
        }
    }
    else
    {
        ATM_LOG_LOW_REPORT_3("module %s: is_active:%d,is_opened:%d",CarmanMhcModulesListener[module_type].module_name,
        CarmanMhcModulesListener[module_type].is_active,CarmanMhcModulesListener[module_type].is_opened);
    }

    ATM_EXIT_POINT
    return;
}


/*---------------------------------------------------------------------------*/
static void TryToResumeSession(void)
{
	ATM_DEBUG_DEFINE_FUNC(TryToResumeSession)
    ATMLIB_MPL_CAR_STATUS	l_MhcStatus = ATMLIB_MPL_CAR_STATUS_OK;
	uint8_t		i_ind = 0U;
	uint8_t		l_ActualNumOfAppMcons = 0;

	ATM_LOG_HIGH_REPORT_1("Try To Resume, session_handle = 0x%x", CarmanMhcLoader.session_handle); 
	
	ATM_XERR_GO_P(CarmanMhcLoader.session_state, E_SESSION_STATE_SUSPEND);
    l_MhcStatus = GetApplicationInformation(CarmanMhcLoader.client_handle,
                                                0U /* Starting Index */,
                                                MaxNumSessions,
                                                CarmanMhcLoader.app_info,
                                                &l_ActualNumOfAppMcons);
	if(l_MhcStatus == MHC_API_STATUS_OK)
    {
		ATM_LOG_HIGH_REPORT_2("Try To Resume, session_handle = 0x%x, Num of mcons = %d", CarmanMhcLoader.session_handle, l_ActualNumOfAppMcons);

		if (l_ActualNumOfAppMcons > MaxNumSessions)
		{
			l_ActualNumOfAppMcons = MaxNumSessions;
		}

		while ( (i_ind < l_ActualNumOfAppMcons) && 
			(CarmanMhcLoader.session_state == E_SESSION_STATE_SUSPEND) )
		{
			if (CarmanMhcLoader.app_info[i_ind].media_connection != ILLEGAL_MEDIA_CONN)
			{	
				ATM_LOG_HIGH_REPORT_2("[0x%x] Try to assign new media connection:0x%x",
									 CarmanMhcLoader.session_handle,
									 CarmanMhcLoader.app_info[i_ind].media_connection);

				l_MhcStatus = ATMLIB_MPL_CAR_SESSION_AssignConnection(CarmanMhcLoader.session_handle, 
															  CarmanMhcLoader.app_info[i_ind].media_connection);
				ATM_XDEBUG_CHECK_P(l_MhcStatus, ATMLIB_MPL_CAR_STATUS_OK);
				if (l_MhcStatus == ATMLIB_MPL_CAR_STATUS_OK)
				{
					l_MhcStatus = ATMLIB_MPL_CAR_SESSION_ResumeSession(CarmanMhcLoader.session_handle);
					ATM_XDEBUG_CHECK_P(l_MhcStatus, ATMLIB_MPL_CAR_STATUS_OK);
				}
				
				if (l_MhcStatus == ATMLIB_MPL_CAR_STATUS_OK)
				{
					ATM_LOG_HIGH_REPORT_1("Session [0x%x] Resumed", CarmanMhcLoader.session_handle); 
					CarmanMhcLoader.session_state = E_SESSION_STATE_RESUMING;
				}

			}
			i_ind++;
		}
	}
	else
	{
		ATM_LOG_ERROR_1("Failed to Get MHC Application Info, status = %d", l_MhcStatus);
	}


	ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
static void ProcessModule(CARMAN_MODULE_TYPE module_type, uint32_t length, uint8_t *data)
{
	ATM_DEBUG_DEFINE_FUNC(ProcessModule)
	SYSTEM_STATUS	status;

	ATM_LOG_LOW_REPORT_3("ProcessModule: Type=%d, len=%d, data=%d", module_type, length, data);
	status = CARMAN_NewModule(module_type, length, data);
	ATM_XERR_AB_P(status, CARMAN_STATUS_OK);

	ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
static void GetNewModuleVer(CARMAN_MODULE_TYPE module_type, uint32_t ver)
{
	ATM_DEBUG_DEFINE_FUNC(GetNewModuleVer)
	ATMLIB_MSG	msg;

	ATM_LOG_LOW_REPORT_2("New ver %d, module type:%d", ver,module_type);
	msg.msg_class = E_CARMAN_MSG_CLASS_MHC_LISTENER;
	msg.type = E_CARMAN_ML_MSG_TYPE_MHC_MODULE_TRY_OPEN;
	msg.info.s[0] = module_type;
	(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
}

/*---------------------------------------------------------------------------*/
static void TryReopenModule(CARMAN_MODULE_TYPE module_type)
{
	if (CarmanMhcLoader.ready_to_open_modules == true)
	{
		StartSingleModule(module_type);
	}
	else
	{
		if (CarmanMhcLoader.session_state != E_SESSION_STATE_NOT_INIT)
		{
			CarmanMhcLoader.need_to_open_module_on_resumed = true;
			CarmanMhcModulesListener[module_type].reopen_on_resume = true;
		}
	}
}
/*---------------------------------------------------------------------------*/

static void FindModuleType(ATMLIB_MPL_CAR_HANDLE handle, CARMAN_MODULE_TYPE *module_type)
{
    
	ATM_DEBUG_DEFINE_FUNC(FindModuleType)
	uint8_t i_ind;

	for (i_ind=0U; i_ind < MaxModuleListener; i_ind++)
	{        
        ATM_LOG_HIGH_REPORT_2("CarmanMhcModulesListener[i_ind].is_active:%d,CarmanMhcModulesListener[i_ind].module_handle:%d ", CarmanMhcModulesListener[i_ind].is_active,CarmanMhcModulesListener[i_ind].module_handle);
		if ((CarmanMhcModulesListener[i_ind].is_active == true) && (CarmanMhcModulesListener[i_ind].module_handle == handle) )
		{
			*module_type = CarmanMhcModulesListener[i_ind].module_type;
		}
	}

	return;

}
/*---------------------------------------------------------------------------*/

static bool FindModuleTypeByName(const char *module_name, CARMAN_MODULE_TYPE *module_type)
{
    ATM_DEBUG_DEFINE_FUNC(FindModuleTypeByName)

    uint8_t i_ind;
    bool returnStatus = false;
    int result = 0;

    for (i_ind=0U; i_ind < MaxModuleListener; i_ind++)
    {
        result = strncmp(module_name, CarmanMhcModulesListener[i_ind].module_name, MAX_MODULE_NAME);

        if ((result == 0 ) && (CarmanMhcModulesListener[i_ind].is_active == true))
        {
            *module_type = CarmanMhcModulesListener[i_ind].module_type;
            returnStatus = true;
            break;
        }
    }

    return returnStatus;
}


/*****************************************************************************/
/***********************		Listener functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static void CarmanListener(uint32_t            user_context,
						ATMLIB_MPL_CAR_HANDLE_TYPE	handle_type,
						ATMLIB_MPL_CAR_HANDLE		handle,
						ATMLIB_MPL_CAR_EVENT		event,
						ATMLIB_MPL_CAR_TAG			payload)
{
	ATM_DEBUG_DEFINE_FUNC(CarmanListener)

	CARMAN_MODULE_TYPE module_type = CARMAN_MODULE_TYPE_INVALID;

	ATM_LOG_MIL_3("handle_type = 0x%x, handle = 0x%x, event = 0x%x", handle_type, handle, event);
	switch(handle_type)
	{
		case MHC_API_HANDLE_TYPE_CLIENT:
			ATM_XERR_GO_P(CarmanMhcLoader.client_handle, handle);
			AppListener(event, payload);
			break;

		case MHC_API_HANDLE_TYPE_SESSION:
			ATM_XERR_GO_P(CarmanMhcLoader.session_handle, handle);
			SessionListener(event, payload);
			break;

		case MHC_API_HANDLE_TYPE_MODULE:
			/* Module Handle Can be Invalid, e.g. for Monitor Status if monitoring by Module Name */
			FindModuleType(handle, &module_type); 
			ATM_XERR_GO((module_type>CARMAN_MODULE_TYPE_INVALID)&&(module_type<CARMAN_MODULE_TYPE_LAST));
			ModuleListener(event, payload, module_type);
			break;

		default:
			break;        
	}

	ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
static void AppListener(ATMLIB_MPL_CAR_EVENT	event, ATMLIB_MPL_CAR_TAG	payload)
{
	ATM_DEBUG_DEFINE_FUNC(AppListener)
	MHC_API_APPLICATION_INFO	*new_app;
	MHC_API_APPLICATION_INFO	*target;
	ATMLIB_MSG msg;
    errno_t rc;

	msg.msg_class = E_CARMAN_MSG_CLASS_MHC_LISTENER;
	switch(event)
	{
		case ATMLIB_MPL_CAR_EVENT_CLIENT_APPLICATION_FOUND:
			ATM_LOG_HIGH_REPORT_0("Application was found in carousel");
			/*copy the application payload*/
			new_app = (MHC_API_APPLICATION_INFO*)payload;
			ATM_LOG_LOW_REPORT_1("APP Found, mcon = %d", new_app->media_connection);
			target = WriteAppInfo();	/* Write App Info To Queue */
            rc = memcpy_s(target,sizeof(MHC_API_APPLICATION_INFO), new_app, sizeof(MHC_API_APPLICATION_INFO));
            ATM_XERR_GO(rc == EOK);

			msg.type = E_CARMAN_ML_MSG_TYPE_MHC_APP_FOUND;
			msg.info.vfp[0] = (void*) target;
			(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
			break;

		case ATMLIB_MPL_CAR_EVENT_CLIENT_APPLICATION_NOT_FOUND:
			ATM_LOG_LOW_REPORT_1("ATMLIB_MPL_CAR_EVENT_CLIENT_APPLICATION_NOT_FOUND: session_state = %d", CarmanMhcLoader.session_state); 
			new_app = (MHC_API_APPLICATION_INFO*)payload;
			ATM_LOG_LOW_REPORT_1("APP Not Found, mcon = %d", new_app->media_connection); 
			break;

		default:
			ATM_LOG_HIGH_REPORT_1("Ignore event - 0x%x", event);
			break;        
	}

    ATM_EXIT_POINT
    return;
}

/*---------------------------------------------------------------------------*/
static void SessionListener(ATMLIB_MPL_CAR_EVENT event, ATMLIB_MPL_CAR_TAG	payload)
{
	ATM_DEBUG_DEFINE_FUNC(SessionListener)
	ATMLIB_MSG msg;
	MHC_API_MODULE_MONITOR_NOTIFY_INFO	*new_module_info;
	CARMAN_MODULE_TYPE module_type;

	msg.msg_class = E_CARMAN_MSG_CLASS_MHC_LISTENER;
	switch(event)
	{
		case ATMLIB_MPL_CAR_EVENT_SESSION_AC_ACQUIRED:
			ATM_LOG_HIGH_REPORT_0("Application container is acquired");
			msg.type = E_CARMAN_ML_MSG_TYPE_MHC_SESSION_AC_ACQUIRED;
			(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
			break;
		case ATMLIB_MPL_CAR_EVENT_SESSION_AC_TIMED_OUT:
			ATM_LOG_MIL_0("ATMLIB_MPL_CAR_EVENT_SESSION_AC_TIMED_OUT");
			break;
		case ATMLIB_MPL_CAR_EVENT_SESSION_AC_VERSION_CHANGED:
			ATM_LOG_HIGH_REPORT_0("New application container version");
			msg.type = E_CARMAN_ML_MSG_TYPE_MHC_SESSION_AC_VERSION_CHANGED;
			(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
			break;
		case ATMLIB_MPL_CAR_EVENT_SESSION_SUSPENDED:
		case ATMLIB_MPL_CAR_EVENT_SESSION_SUSPEND_REQUEST_STATUS:
			ATM_LOG_HIGH_REPORT_0("Suspend session");
			msg.type = E_CARMAN_ML_MSG_TYPE_MHC_SESSION_SUSPEND;
			(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
			break;

		case ATMLIB_MPL_CAR_EVENT_SESSION_RESUME_REQUEST_STATUS:
			ATM_LOG_HIGH_REPORT_0("Resume session");
			if ((ATMLIB_MPL_CAR_STATUS)(usWord_t)payload == ATMLIB_MPL_CAR_STATUS_OK) /*lint !e923  payload is recieved as void pointer, we need to cast */
			{
				msg.type = E_CARMAN_ML_MSG_TYPE_MHC_SESSION_RESUMED;
			}
			else
			{
				/* resume request has failed. so let's be in suspend state */
				msg.type = E_CARMAN_ML_MSG_TYPE_MHC_SESSION_RESUME_FAILED;
			}
			(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
			break;

		case ATMLIB_MPL_CAR_EVENT_SESSION_MODULE_VERSION_CHANGED_IN_AC:
			new_module_info = (MHC_API_MODULE_MONITOR_NOTIFY_INFO*)payload;
			ATM_XERR_GO(FindModuleTypeByName((char *)new_module_info->module_name, &module_type));
			msg.type = E_CARMAN_ML_MSG_TYPE_MHC_MODULE_NEW_VER;
			msg.info.l[0] = (uint32_t)new_module_info->module_version;
#if defined(__LP64__)
			msg.info.s[4] = (uint16_t)module_type;
#else
			msg.info.s[2] = (uint16_t)module_type;
#endif
			ATM_LOG_HIGH_REPORT_2("Module Type %d Version Change in AC, new ver = %d", module_type, msg.info.l[0]);
			(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
			break;

		/* Monitor Module Version Status Respond on Session */
		case ATMLIB_MPL_CAR_EVENT_SESSION_MONITOR_MODULE_NOTIFY_STATUS:
			ATM_LOG_HIGH_REPORT_2("Monitor Module [%s] Version Notify Status Respond, Status = %d", 
				(char *)( ((MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO *)payload)->module_name),((MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO *)payload)->status ) ;
			ATM_XERR_GO(((MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO *)payload)->status == MHC_API_STATUS_OK);
			ATM_XERR_GO(FindModuleTypeByName((char *)(((MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO *)payload)->module_name), &module_type));
			/* Module is now being monitored "forever" */
			ATM_XERR_GO((module_type>CARMAN_MODULE_TYPE_INVALID)&&(module_type<CARMAN_MODULE_TYPE_LAST));
			CarmanMhcModulesListener[module_type].is_monitored = true;
			break;

		default:
			ATM_LOG_HIGH_REPORT_1("Ignore event - 0x%x", event);
			break;        
	}
	ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
static void ModuleListener(ATMLIB_MPL_CAR_EVENT event, ATMLIB_MPL_CAR_TAG	payload, CARMAN_MODULE_TYPE module_type)
{
	ATM_DEBUG_DEFINE_FUNC(ModuleListener)
	MHC_API_MODULE_DATA	*new_module;
	ATMLIB_MSG msg;
	CARMAN_MODULE_TYPE updated_module_type;
    SYSTEM_STATUS status = CARMAN_STATUS_OK;    

	ATM_LOG_HIGH_REPORT_1("Module Listener Received Msg For Module Type: %d", module_type);
	msg.msg_class = E_CARMAN_MSG_CLASS_MHC_LISTENER;
	switch(event)
	{
		case ATMLIB_MPL_CAR_EVENT_MODULE_OPENED:
			ATM_LOG_HIGH_REPORT_0("Module opened");
			new_module = (MHC_API_MODULE_DATA*)payload;
			ATM_XDEBUG_CHECK_P(new_module->data_length.msb, 0U);
			
			if (CarmanMhcModulesListener[module_type].is_opened == true)
			{
    			msg.type = E_CARMAN_ML_MSG_TYPE_MHC_MODULE_OPENED;	
    			msg.info.l[0] = new_module->data_length.lsb;
    			msg.info.vfp[1] = new_module->data; /*lint !e923  we want to save the pointer in the msg data, we need to cast */
#if defined(__LP64__)
    			msg.info.s[8] = (uint16_t)module_type;
#else
    			msg.info.s[4] = (uint16_t)module_type;
#endif
    			(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
			}
            else
            {
                /* This is a special case: We opened a module than get and AC_VERSION update, then open modules again */
                /* We might get this message coming from BEFORE the AC_VERSION update so we don't want it */                
                ATM_LOG_WARNING_1("We received module opened for module type%u, this is unexpected let's close it", module_type);
                status = CARMAN_ML_CloseModule(module_type);
                ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);
            }
			break;

		case ATMLIB_MPL_CAR_EVENT_MODULE_ACQUISITION_FAILED:
			ATM_LOG_HIGH_REPORT_1("Module acquisition failed, MHC status = %p", payload);
			/* module will be deleted */
			CarmanMhcModulesListener[module_type].module_handle = (uint32_t)ATMLIB_MPL_CAR_INVALID_HANDLE;
			CarmanMhcLoader.acquiring_module = false;
			WaitForModuleToBeOpenedToAbort=false;
			msg.type = E_CARMAN_ML_MSG_TYPE_MHC_MODULE_TRY_OPEN;
			msg.info.s[0] = module_type;
			(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
			break;
			

		case ATMLIB_MPL_CAR_EVENT_MODULE_DELETE_REQUEST_STATUS:
			ATM_LOG_HIGH_REPORT_1("Module Deleted, MHCstatus = %p", payload);
			CarmanMhcModulesListener[module_type].module_handle = (uint32_t)ATMLIB_MPL_CAR_INVALID_HANDLE;
			if (CarmanMhcModulesListener[module_type].is_monitored == false)
			{
				/* The first time Module is Closed we send start Monitoring Version  */
				/* In the rest of the time monitoring resumes automatically */
				msg.type = E_CARMAN_ML_MSG_TYPE_MHC_MODULE_MONITOR;
				msg.info.s[0] = (uint16_t)module_type;
				(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
			}
			else
			{
				/* Carrousel Manager Finished Acquiring Current Module. 
				   A New Module Can Be Acuired Now */
				CarmanMhcLoader.acquiring_module = false;
				if (CheckModulesForNewVersionUpdates(&updated_module_type) == true)
				{
					ATM_XERR_GO((updated_module_type>CARMAN_MODULE_TYPE_INVALID)&&(updated_module_type<CARMAN_MODULE_TYPE_LAST));
					msg.type = E_CARMAN_ML_MSG_TYPE_MHC_MODULE_NEW_VER;
					msg.info.l[0] = CarmanMhcModulesListener[updated_module_type].ver_num;
#if defined(__LP64__)
					msg.info.s[4] = (uint16_t)updated_module_type;
#else
					msg.info.s[2] = (uint16_t)updated_module_type;
#endif
					ATM_LOG_HIGH_REPORT_2("Now Aquiring Module type: %d, new ver = %d", updated_module_type, CarmanMhcModulesListener[updated_module_type].ver_num);
					(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
				}
			}
			break;

		case ATMLIB_MPL_CAR_EVENT_MODULE_CLOSE_REQUEST_STATUS:
			WaitForModuleToBeOpenedToAbort=false;
			ATM_LOG_HIGH_REPORT_1("Module Closed, MHCstatus = %p", payload);
			msg.type = E_CARMAN_ML_MSG_TYPE_MHC_MODULE_DELETE;
			msg.info.s[0] = (uint16_t)module_type;
			(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
			break;
			
		case ATMLIB_MPL_CAR_EVENT_MODULE_VERSION_CHANGED:
			new_module = (MHC_API_MODULE_DATA*)payload;
			msg.type = E_CARMAN_ML_MSG_TYPE_MHC_MODULE_NEW_VER;
			msg.info.l[0] = (uint32_t)new_module->version;
#if defined(__LP64__)
			msg.info.s[4] = (uint16_t)module_type;
#else
			msg.info.s[2] = (uint16_t)module_type;
#endif
			ATM_LOG_HIGH_REPORT_1("Module Version Change, new ver = %d available", msg.info.l[0]);
			CarmanMhcModulesListener[module_type].ver_num = (uint32_t)new_module->version; 
			(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
			break;

		case ATMLIB_MPL_CAR_EVENT_MODULE_UPDATE_IN_PROGRESS:
			/* Called Open Module, while Module is being updated. Module will be opened when New Version event arrives */
			ATM_LOG_HIGH_REPORT_1("Open Module type %d Failed - MHC is updating Version. waiting for new version event", module_type);
			CarmanMhcLoader.acquiring_module = false;
			if (CheckModulesForNewVersionUpdates(&updated_module_type) == true)
			{
				ATM_XERR_GO((updated_module_type>CARMAN_MODULE_TYPE_INVALID)&&(updated_module_type<CARMAN_MODULE_TYPE_LAST));
				msg.type = E_CARMAN_ML_MSG_TYPE_MHC_MODULE_NEW_VER;
				msg.info.l[0] = CarmanMhcModulesListener[updated_module_type].ver_num;
#if defined(__LP64__)
				msg.info.s[4] = (uint16_t)updated_module_type;
#else
				msg.info.s[2] = (uint16_t)updated_module_type;
#endif
				ATM_LOG_HIGH_REPORT_2("Now Aquiring Module type: %d, new ver = %d", updated_module_type, CarmanMhcModulesListener[updated_module_type].ver_num);
				(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
			}
			break;

        case ATMLIB_MPL_CAR_EVENT_SESSION_CLIENT_MEMORY_INADEQUATE_STATUS:
			ATM_LOG_HIGH_REPORT_1("Failed to get Module type %u - module size too large", module_type);            
			CarmanMhcLoader.acquiring_module = false;
            CarmanMhcModulesListener[module_type].is_opened= false;
            WaitForModuleToBeOpenedToAbort=false;
            break;
		default:
			ATM_LOG_HIGH_REPORT_1("Ignore event - 0x%x", event);
			break;        
	}
	ATM_EXIT_POINT
	return;
}
/*------------------------------------------------------------------------------------*/
/** @brief Function process all the campaign modules if version changes in application container change*/
/*------------------------------------------------------------------------------------*/
static void StartAllCampaignModules(void)
{
    ATM_DEBUG_DEFINE_FUNC(StartAllCampaignModules)
    ATMLIB_MPL_CAR_STATUS	mhc_status;
    uint8_t				i;
    MHC_API_NM_MODULE_INFO module_info = {0};        
    uint32_t j=0;    
    uint16_t count=0;
    uint16_t total_module_info;    
    int result = 0;
    int result_1 = 0;
    uint8_t module_count = 0u;
    bool cmp_module_version_change = true;
    bool abort_current_manifest_process = false;
    ATMLIB_MSG msg;
    SYSTEM_STATUS status;
    errno_t rc;

    NumberOfCampaignModules = 0u;

    mhc_status = ATMLIB_MPL_CAR_ACNM_GetModuleCount(CarmanMhcLoader.session_handle,&count);
    ATM_XERR_GO_STR((mhc_status == MHC_API_STATUS_OK), "mhc_status ", mhc_status);

    ATM_LOG_LOW_REPORT_1("Found %u modules in application",count);
    for (i=0;i<count;i++)
    {        
        mhc_status = ATMLIB_MPL_CAR_ACNM_GetModuleInfoByIndex(CarmanMhcLoader.session_handle,i,1U,&module_info,&total_module_info);
        ATM_XERR_GO_STR((mhc_status == MHC_API_STATUS_OK), "mhc_status ", mhc_status);

        ATM_LOG_LOW_REPORT_2("Check whether module:%s present in the application,module_info.name_length:%u",module_info.name,module_info.name_length);                        
        for (j=0;j<MaxModuleListener;j++)
        {            
            result = strncmp(CarmanMhcModulesListener[j].module_name, (char*)module_info.name, module_info.name_length);

            ATM_LOG_LOW_REPORT_4("CarmanMhcModulesListener[%u].module_name:%s,module_info.name:%s result:%u",j,CarmanMhcModulesListener[j].module_name,module_info.name,result);
            if (result == 0 )
            {
                rc = strcmp_s(CarmanMhcModulesListener[j].module_name, MAX_MODULE_NAME, DEFAULT_ML_CAMPAIGN_MODULE_NAME, &result);
                ATM_XERR_GO(rc == EOK);

                result_1 = strncmp(CarmanMhcModulesListener[j].module_name, DEFAULT_ML_CAMPAIGN_MULTIPLE_MODULE_NAME, 7);

                if((result == 0)||(result_1 == 0 ))
                {
                    /* If module type is either CMP or CMP_EXT_N increase the NumberOfCampaignModules*/
                    Campaign_module_ver_num[NumberOfCampaignModules] = module_info.version;
                    NumberOfCampaignModules++;
                    Updated_module_ver_num[j] = module_info.version;
                    if(CarmanMhcModulesListener[j].is_present_in_application == false)
                    {
                        CarmanMhcModulesListener[j].is_present_in_application = true;
                        ATM_LOG_LOW_REPORT_1("New Campaign module:%s in the application",CarmanMhcModulesListener[j].module_name);
                    }
                    ATM_LOG_LOW_REPORT_3("Module present in application = %s, module count = %d,version number = %d",CarmanMhcModulesListener[j].module_name,NumberOfCampaignModules,Updated_module_ver_num[j]);
                    break;
                }
                break;
            }
        }
    }
    /*Check whether campaign module version changed or not*/
    cmp_module_version_change = FindCmpModuleVersionChange();

    if(cmp_module_version_change)
    {
        for (module_count=0U; module_count<MaxModuleListener; module_count++)
        {
            if ((CarmanMhcModulesListener[module_count].is_active == true) && (CarmanMhcModulesListener[module_count].is_present_in_application == true))
            {
                /*Abort current manifest process when module version change is received for CMP and CMP_EXT_N modules and CMP or CMP_EXT_N is opened for processing*/
                if(((CarmanMhcModulesListener[module_count].module_type == CARMAN_MODULE_TYPE_CAMPAIGN)  && (CarmanMhcModulesListener[module_count].is_opened == true)))
                {
                    abort_current_manifest_process = true;
                }
                else if((NumberOfCampaignModules > NUMBER_OF_CAMPAIGN_MODULES))
                {
                    for(j = 0U; j < (MaxNumOfCmpModulesSupported - 1U); j++)
                    {
                        if(((CarmanMhcModulesListener[module_count].module_type == (CARMAN_MODULE_TYPE_CAMPAIGN_EXT_N + j))  && (CarmanMhcModulesListener[module_count].is_opened == true)))
                        {
                            abort_current_manifest_process = true;
                            break;
                        }
                    }

                }
                else
                {
                    /*Do Nothing*/
                }
                if(!abort_current_manifest_process)
                {
                    if (CarmanMhcLoader.acquiring_module == false)
                    {
                        if ((CarmanMhcModulesListener[module_count].module_type == CARMAN_MODULE_TYPE_CAMPAIGN))
                        {
                            ATM_LOG_LOW_REPORT_3("[0x%x] Open module: module name=%s, data=%d", 
                            CarmanMhcModulesListener[module_count].module_handle,
                            CarmanMhcModulesListener[module_count].module_name,
                            CarmanMhcLoader.client_module_memory_info.memory);

                            mhc_status = ATMLIB_MPL_CAR_ACNM_OpenModuleByName(CarmanMhcLoader.session_handle, 
                                                                              &CarmanMhcModulesListener[module_count].module_handle,
                                                                              (uint8_t *)CarmanMhcModulesListener[module_count].module_name, 
                                                                              MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY,
                                                                              &CarmanMhcLoader.client_module_memory_info);
                            ATM_XERR_GO_STR((mhc_status == ATMLIB_MPL_CAR_STATUS_OK), 
                                             "mhc_status ", mhc_status);
                        }
                        CarmanMhcModulesListener[module_count].is_opened = true;
                        CarmanMhcLoader.acquiring_module = true;
                    }
                    else
                    {
                        if((NumberOfCampaignModules > NUMBER_OF_CAMPAIGN_MODULES))
                        {
                           for(j = 0U; j < (MaxNumOfCmpModulesSupported - 1U); j++)
                            {
                                if(CarmanMhcModulesListener[module_count].module_type == (CARMAN_MODULE_TYPE_CAMPAIGN_EXT_N + j))
                                {
                                    CarmanMhcModulesListener[module_count].acquire_request_pending = true;
                                    ATM_LOG_HIGH_REPORT_1("Module %s is waiting for acquisition",
                                    CarmanMhcModulesListener[module_count].module_name);
                                    break;
                                }
                            }

                        }
                        else
                        {                 
                            /*Do Nothing*/
                        }
                    }
                }
            }
        }
    }
    else
    {
        ATM_LOG_LOW_REPORT_0("Module version not changed so ignore processing the campaign modules");
        WaitForModuleToBeOpenedToAbort=false;
    }

    if(abort_current_manifest_process == true)
    {
       ATM_LOG_LOW_REPORT_1("abort_current_manifest_process %d", abort_current_manifest_process);

       for (module_count=0U; module_count<MaxModuleListener; module_count++)
       {
          if((CarmanMhcModulesListener[module_count].module_type == CARMAN_MODULE_TYPE_CAMPAIGN))
          {
             CarmanMhcModulesListener[module_count].acquire_request_pending = false;
          }
          else if((NumberOfCampaignModules > NUMBER_OF_CAMPAIGN_MODULES))
          {
              for(j = 0U; j < (MaxNumOfCmpModulesSupported - 1U); j++)
               {
                   if(CarmanMhcModulesListener[module_count].module_type == (CARMAN_MODULE_TYPE_CAMPAIGN_EXT_N + j))
                   {
                       CarmanMhcModulesListener[module_count].acquire_request_pending = false;
                       break;
                   }
               }

          }
          else
          {                 
              /*Do Nothing*/
          }
       }

        /*abort to manifest process only if module opened message was received from MHC. This is to handle the situation when AC version update is received just after request to open a module is sent but module is not yet opened completely */
       if(ModuleOpenedMsgReceived)
       {
           ATM_LOG_LOW_REPORT_0("Sending message to campman thread for aboting the current manifest processing");

           /* Post the message to CAMPMAN thread for aborting the current manifest processing */
           msg.msg_class = E_CAMPMAN_MSG_CLASS_MANAGER;
           msg.type = E_CAMPMAN_MSG_TYPE_MANAGER_ABORT_CURRENT_MANIFEST_PROCESSING;

           status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CAMPMAN, &msg);
           ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
       }
       else
       {
            WaitForModuleToBeOpenedToAbort=true;
            ATM_LOG_LOW_REPORT_0("Module Opened message is not received yet.Abort once module is opened");
       }
    }

    ATM_EXIT_POINT
    return;
}

/*------------------------------------------------------------------------------------*/
/** @brief Function process all the campaign modules if version changes in application container change*/
/*------------------------------------------------------------------------------------*/
void StartAllCampaignModulesAfterAborting(void)
{
    ATM_DEBUG_DEFINE_FUNC(StartAllCampaignModulesAfterAborting)
    ATMLIB_MPL_CAR_STATUS	mhc_status;
    uint8_t module_count = 0u;
    uint32_t i = 0u;

    ATM_LOG_LOW_REPORT_0("Start processing the new campaign modules");

    for (module_count=0U; module_count<MaxModuleListener; module_count++)
    {
       if ((CarmanMhcModulesListener[module_count].is_active == true) && (CarmanMhcModulesListener[module_count].is_present_in_application == true))
       {
          if (CarmanMhcLoader.acquiring_module == false)
          {
             if ((CarmanMhcModulesListener[module_count].module_type == CARMAN_MODULE_TYPE_CAMPAIGN))
             {
                ATM_LOG_LOW_REPORT_3("[0x%x] Open module: module name=%s, data=%d", 
                                                            CarmanMhcModulesListener[module_count].module_handle,
                                                            CarmanMhcModulesListener[module_count].module_name,
                                                            CarmanMhcLoader.client_module_memory_info.memory);

                mhc_status = ATMLIB_MPL_CAR_ACNM_OpenModuleByName(CarmanMhcLoader.session_handle, 
                                                            &CarmanMhcModulesListener[module_count].module_handle,
                                                            (uint8_t *)CarmanMhcModulesListener[module_count].module_name, 
                                                            MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY,
                                                            &CarmanMhcLoader.client_module_memory_info);
                                                            ATM_XERR_GO_STR((mhc_status == ATMLIB_MPL_CAR_STATUS_OK), 
                                                            "mhc_status ", mhc_status);

                CarmanMhcModulesListener[module_count].is_opened = true;
                CarmanMhcLoader.acquiring_module = true;
             }
          }
          else
          {
              if((CarmanMhcModulesListener[module_count].module_type == CARMAN_MODULE_TYPE_CAMPAIGN))
              {
                  CarmanMhcModulesListener[module_count].acquire_request_pending = true;
                  ATM_LOG_HIGH_REPORT_1("Module %s is waiting for acquisition",
                  CarmanMhcModulesListener[module_count].module_name);
              }
              else if((NumberOfCampaignModules > NUMBER_OF_CAMPAIGN_MODULES))
              {
                 for(i = 0U; i < (MaxNumOfCmpModulesSupported - 1U); i++)
                  {
                      if(CarmanMhcModulesListener[module_count].module_type == (CARMAN_MODULE_TYPE_CAMPAIGN_EXT_N + i))
                      {
                          CarmanMhcModulesListener[module_count].acquire_request_pending = true;
                          ATM_LOG_HIGH_REPORT_1("Module %s is waiting for acquisition",
                          CarmanMhcModulesListener[module_count].module_name);
                          break;
                      }
                  }

              }
              else
              {                 
                  /*Do Nothing*/
              }
          }
       }
    }

    ATM_EXIT_POINT
    return;
}

/*---------------------------------------------------------------------------*/
/** @brief Checks whether Campaign modules version changed or not
    @return true if Version change found else false
    @return 
*/
/*---------------------------------------------------------------------------*/
static bool FindCmpModuleVersionChange(void)
{
    ATM_DEBUG_DEFINE_FUNC(FindCmpModuleVersionChange)

    bool	if_found = false;
    uint32_t	i = 0U;

    while (i < MaxNumOfCmpModulesSupported)
    {
        if (Module_ver_num[i] != Updated_module_ver_num[i])
        {
#ifdef FEATURE_EMS_TEST_FRAME_WORK
            if ( true == EMS_SRV_LDAI_IS_ManifestVersionChangeRequested())
            {
               EMS_SRV_MSG     msg ;
               msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_MANIFEST_VERSION_CHANGES;
               msg.info.ems_manifest_version_info.manifest_data = EMS_SRV_LDAI_MANIFEST_DATA_CMP;
               msg.info.ems_manifest_version_info.New_Version =  Updated_module_ver_num[i];
               msg.info.ems_manifest_version_info.Old_Version = Module_ver_num[i];
               EMS_SRV_SendMessage(&msg);
            }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

            if_found = true;
            ATM_LOG_LOW_REPORT_2("Module version changed process the module in correct order = %d,%d",Module_ver_num[i],Updated_module_ver_num[i]);
            Module_ver_num[i] = Updated_module_ver_num[i];
        }
        i++;
    }
    return(if_found);
}

/*---------------------------------------------------------------------------*/
/** @brief  listens to signal status events and sends a message to carman handler for thread separations
    @return void
*/
/*---------------------------------------------------------------------------*/
void Carman_SignalStatusListener(uint32_t xconn, ATMLIB_MPL_SIGNAL_STATUS signal_status)
{
    ATM_DEBUG_DEFINE_FUNC(Carman_SignalStatusListener);
    ATMLIB_MSG msg;

    ATM_LOG_HIGH_REPORT_2("xconn=%d signal_status=%d",xconn,signal_status);
    msg.msg_class = E_CARMAN_MSG_CLASS_MHC_LISTENER;
    msg.type = E_CARMAN_ML_MSG_TYPE_SIGNAL_STATUS;
    msg.info.l[0] = xconn;
    msg.info.l[1] = (uint32_t)signal_status;
    (void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
}

/*---------------------------------------------------------------------------*/
/** @brief  listens to common xconnection events and sends a message to carman handler for thread separations
    @return void
*/
/*---------------------------------------------------------------------------*/
void Carman_XConnListener(uint32_t xconn)
{
    ATM_DEBUG_DEFINE_FUNC(Carman_XConnListener);
    ATMLIB_MSG msg;

    ATM_LOG_HIGH_REPORT_1("xconn=%d",xconn);
    msg.msg_class = E_CARMAN_MSG_CLASS_MHC_LISTENER;
    msg.type = E_CARMAN_ML_MSG_TYPE_COMMON_XCONN;
    msg.info.l[0] = xconn;
    (void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
}

/*---------------------------------------------------------------------------*/
/** @brief  commmon xconn event handler
    @return void
*/
/*---------------------------------------------------------------------------*/
void HandleCommonXConnEvent(uint32_t common_xconn)
{
    ATM_DEBUG_DEFINE_FUNC(HandleCommonXConnEvent);

    ATMLIB_MPL_CAR_STATUS   l_MhcStatus = ATMLIB_MPL_CAR_STATUS_OK;
    MHC_API_APPLICATION_INFO app_info = {0};
    MHC_API_APPLICATION_INFO    *target;
    errno_t rc;
    

    ATM_LOG_MIL_2("curr_common_xconn=%d common_xconn=%d",curr_common_xconn, common_xconn);

    /*  if common_xconn is invalid, it means the current common xconnection is getting closed.
        so if there are any active sessions, they should be closed
     */
    if(common_xconn == XCONNECTION_INVALID)
    {
        curr_common_xconn = XCONNECTION_INVALID;
        if (CarmanMhcLoader.session_state == E_SESSION_STATE_NOT_INIT)
        {
            /* client is not yet created. */
            ATM_LOG_HIGH_REPORT_0("Ignore common xconn event as MHC client is not yet created");
        }
        else if ((CarmanMhcLoader.session_state == E_SESSION_STATE_RESUMING) || 
                 (CarmanMhcLoader.session_state == E_SESSION_STATE_RUNNING)
                )
        {
            /* common xconn is destroyed, so suspend MHC session */
            ATM_LOG_HIGH_REPORT_1("Suspend session_handle = 0x%x", CarmanMhcLoader.session_handle); 

            l_MhcStatus = ATMLIB_MPL_CAR_SESSION_SuspendSession(CarmanMhcLoader.session_handle);
            ATM_XDEBUG_CHECK_P(l_MhcStatus, ATMLIB_MPL_CAR_STATUS_OK);

            if (l_MhcStatus == ATMLIB_MPL_CAR_STATUS_OK)
            {
                ATM_LOG_HIGH_REPORT_1("Session [0x%x] Suspended", CarmanMhcLoader.session_handle); 
                CarmanMhcLoader.session_state = E_SESSION_STATE_SUSPEND;
            }
        }
        else
        {
            /*Do not remove this else. Nothing to do in this case*/
        }
    }
    /*  check if new common_xconn is valid and current common_xconn is invalid.
        It means that a new common xconnection is getting created.
        Since root_pid is defined in config, we know that root pid for app is present in home ts.
        Here we proceed to create session by using the root_pid and app_id defined in the config files.
     */
    else if( (curr_common_xconn != common_xconn) && (curr_common_xconn == XCONNECTION_INVALID))
    {
        curr_common_xconn = common_xconn;

        ATM_LOG_LOW_REPORT_1("session_state = %d", CarmanMhcLoader.session_state);
        if (CarmanMhcLoader.session_state == E_SESSION_STATE_NOT_INIT)
        {   /* Add new app */
            ATM_LOG_LOW_REPORT_1("client_handle = 0x%x",CarmanMhcLoader.client_handle);
            if(CarmanMhcLoader.client_handle != 0)
            {
                app_info.media_connection = curr_common_xconn;
                app_info.app_id = DynamicAppIdValue;
                app_info.app_pid = DynamicAppRootPIDValue;
                app_info.root_pid = DynamicAppRootPIDValue;

                /*copy the application payload*/
                target = WriteAppInfo();    /* Write App Info To Queue */
                rc = memcpy_s(target,sizeof(MHC_API_APPLICATION_INFO), &app_info, sizeof(MHC_API_APPLICATION_INFO));
                ATM_XERR_GO(rc == EOK);

                StartSession(&app_info);
            }
            else
            {
                /*  MHC client is not created */
                /*  ToDo
                    In this scenario, common XConn is available but MHC client is not created.
                    Client gets created when we reach ACTIVE run level
                    Should we generate app notification, if we are already on common xconn ?
                 */
            }
        }
    }
    /*  check if we have got a new common_xconn and current common_xconn is valid.
        It means that a common xconnection is changing without being destroyed (may happen during channel change during background recording usecase.
        Here we try to resume session if it is suspend state.
     */
    else if(curr_common_xconn != common_xconn)
    {
        curr_common_xconn = common_xconn;
        if (CarmanMhcLoader.session_state == E_SESSION_STATE_SUSPEND)
        {
            ATM_LOG_HIGH_REPORT_1("Try To Resume, session_handle = 0x%x", CarmanMhcLoader.session_handle);

            l_MhcStatus = ATMLIB_MPL_CAR_SESSION_AssignConnection(CarmanMhcLoader.session_handle, common_xconn);
            ATM_XDEBUG_CHECK_P(l_MhcStatus, ATMLIB_MPL_CAR_STATUS_OK);
            if (l_MhcStatus == ATMLIB_MPL_CAR_STATUS_OK)
            {
                l_MhcStatus = ATMLIB_MPL_CAR_SESSION_ResumeSession(CarmanMhcLoader.session_handle);
                ATM_XDEBUG_CHECK_P(l_MhcStatus, ATMLIB_MPL_CAR_STATUS_OK);
            }

            if (l_MhcStatus == ATMLIB_MPL_CAR_STATUS_OK)
            {
                ATM_LOG_HIGH_REPORT_1("Session [0x%x] Resumed", CarmanMhcLoader.session_handle);
                CarmanMhcLoader.session_state = E_SESSION_STATE_RESUMING;
            }
        }
        else if ( (CarmanMhcLoader.session_state == E_SESSION_STATE_RESUMING) ||
                  (CarmanMhcLoader.session_state == E_SESSION_STATE_RUNNING) )
        {
            /* No need to assign xconn to session as it can be done only if the session is in suspend state */
        }
        else
        {
            /*Do not remove this else. Nothing to do in this case*/
        }
    }
ATM_EXIT_POINT
    return;
}

/*---------------------------------------------------------------------------*/
/** @brief  Signal state event handler
    @return void
*/
/*---------------------------------------------------------------------------*/
void HandleSignalStatusEvent(uint32_t xconn,ATMLIB_MPL_SIGNAL_STATUS signal_status)
{
    ATM_DEBUG_DEFINE_FUNC(HandleSignalStatusEvent);

    ATMLIB_MPL_CAR_STATUS   l_MhcStatus = ATMLIB_MPL_CAR_STATUS_OK;

    ATM_LOG_MIL_3("xconn=%d curr_common_xconn=%d signal_status=%d ",xconn, curr_common_xconn, signal_status);

    /* act only if the signal status event is for common xconn */
    if(curr_common_xconn == xconn)
    {
        /*  if we get signal lock on common xconn and the session is supend state,
            resume the session
         */
        if( (signal_status == ATMLIB_MPL_SIGNAL_STATUS_LOCKED) &&
            (CarmanMhcLoader.session_state == E_SESSION_STATE_SUSPEND)
          )
        {
            ATM_LOG_HIGH_REPORT_1("Try To Resume, session_handle = 0x%x", CarmanMhcLoader.session_handle);
        
            l_MhcStatus = ATMLIB_MPL_CAR_SESSION_AssignConnection(CarmanMhcLoader.session_handle, curr_common_xconn);
            ATM_XDEBUG_CHECK_P(l_MhcStatus, ATMLIB_MPL_CAR_STATUS_OK);
            if (l_MhcStatus == ATMLIB_MPL_CAR_STATUS_OK)
            {
                l_MhcStatus = ATMLIB_MPL_CAR_SESSION_ResumeSession(CarmanMhcLoader.session_handle);
                ATM_XDEBUG_CHECK_P(l_MhcStatus, ATMLIB_MPL_CAR_STATUS_OK);
            }

            if (l_MhcStatus == ATMLIB_MPL_CAR_STATUS_OK)
            {
                ATM_LOG_HIGH_REPORT_1("Session [0x%x] Resuming", CarmanMhcLoader.session_handle);
                CarmanMhcLoader.session_state = E_SESSION_STATE_RESUMING;
            }
        }

        /*  if signal is lost on common xconn and the session is running state,
            suspend the session
         */
        else if ( (signal_status == ATMLIB_MPL_SIGNAL_STATUS_NOT_LOCKED) &&
                  ((CarmanMhcLoader.session_state == E_SESSION_STATE_RESUMING) ||
                    (CarmanMhcLoader.session_state == E_SESSION_STATE_RUNNING))
                )
        {
            ATM_LOG_HIGH_REPORT_1("Suspend session_handle = 0x%x", CarmanMhcLoader.session_handle);

            l_MhcStatus = ATMLIB_MPL_CAR_SESSION_SuspendSession(CarmanMhcLoader.session_handle);
            ATM_XDEBUG_CHECK_P(l_MhcStatus, ATMLIB_MPL_CAR_STATUS_OK);

            if (l_MhcStatus == ATMLIB_MPL_CAR_STATUS_OK)
            {
                ATM_LOG_HIGH_REPORT_1("Session [0x%x] Suspended", CarmanMhcLoader.session_handle);
                CarmanMhcLoader.session_state = E_SESSION_STATE_SUSPEND;
            }
        }
    }
}

/*---------------------------------------------------------------------------*/
/** @brief  This function redirects to MHC MHC_API_CLIENT_GetApplicationInformation if we get the root app info from PMT
            if root pid is defined in config, then we assume that app is present if we are tuned to home ts.
    @return void
*/
/*---------------------------------------------------------------------------*/
MHC_API_STATUS GetApplicationInformation (
                        MHC_API_HANDLE                client_handle,
                        uint16_t                      index_offset,
                        uint8_t                       app_info_count,
                        MHC_API_APPLICATION_INFO *    app_info,
                        uint8_t *                     total_app_info )
{
    ATM_DEBUG_DEFINE_FUNC(GetApplicationInformation);

    ATMLIB_MPL_CAR_STATUS   mhc_status;
    MHC_API_APPLICATION_INFO l_app_info;

    /* if DynamicAppRootPIDValue has valid value, then it means that root pid is available in home ts */
    if(DynamicAppRootPIDValue != 0)
    {
        /* root pid value is configured */
        /* so we assume that root app is available if we are tuned to the home ts */
        if(curr_common_xconn != XCONNECTION_INVALID)
        {
            l_app_info.media_connection = curr_common_xconn;
            l_app_info.app_id = DynamicAppIdValue;
            l_app_info.app_pid = DynamicAppRootPIDValue;
            l_app_info.root_pid = DynamicAppRootPIDValue;
            strcpy_s((char*)l_app_info.app_name, MHC_API_MAX_APPLICATION_NAME_LENGTH, CampainAppName);

            memcpy_s(app_info,sizeof(MHC_API_APPLICATION_INFO), &l_app_info, sizeof(MHC_API_APPLICATION_INFO));

            *total_app_info = 1;
        }
        else
        {
            *total_app_info = 0;
        }
        mhc_status = ATMLIB_MPL_CAR_STATUS_OK;
    }
    /* get app info from MHC which will read it from PMT descriptors */
    else
    {
        mhc_status = ATMLIB_MPL_CAR_CLIENT_GetApplicationInformation(client_handle,
                                                    index_offset,
                                                    app_info_count,
                                                    app_info,
                                                    total_app_info);
    }
    return mhc_status;
}


