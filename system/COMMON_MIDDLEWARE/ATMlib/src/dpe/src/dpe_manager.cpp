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

/* project include files */
#include "atmlib_os_wl.h"
#include "atm_debug.h"
#include "carman.h"
#include "carman_mgr.h"
#include "campman.h"

#include "atmlib_common.h"
#include "dpe_api.h"
#include "atmlib_api.h"
#include "dpe_common.h"
#include "dpe_benchmark.h"
#include "evaluator.h"
#include "profile_holder.h"
#include "pam_manager.h"
#include "tpm_parser.h"
#include "atmlib_mpl_profile_message.h"
#include "atmlib_mpl_ca_data.h"
#include "atmlib_mpl_carousel.h"
#ifdef ENABLE_ATM_TEST_TRIGGER
#include "atm_test.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef __cplusplus
extern          "C" {
#endif
/* Declare DPE Component id for debug logs */
ATM_DEFINE_LOGGING_ID

#include "systemalarm.h"

#ifdef __cplusplus
}
#endif

#define	E_DPE_MSG_TYPE_CA_REGION_BITS_CHANGED	10
#define	E_DPE_MSG_TYPE_CA_SERVICE_ID_CHANGED	11
#define	E_DPE_MSG_TYPE_MHC_LOADER	            12
#define	E_DPE_MSG_TYPE_TPM_PROCESS_CONTINUE     13

/*States*/
#define DPE_STATE_NONE							0
#define DPE_STATE_NO_ADT_NO_PAM					1
#define DPE_STATE_ADT_NO_PAM					2
#define DPE_STATE_NO_ADT_PAM					3
#define DPE_STATE_ADT_PAM						4

typedef struct DPE_BIT_OFFSET_CB_INFO_
{
	ATM_PROFILE_EXPRESSION_UPDATE_MODE	expression_update_mode;
	bool								update_invalid_bit_offset;
	ATM_PROFILE_UPDATE_CALLBACK			callback;
	ATM_PROFILE_UPDATE_HANDLE			handle;
	void								*pCookie;
}DPE_BIT_OFFSET_CB_INFO;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static DPE_NOTIFER_FUNC NotifyFunc = NULL;

static bool IsPAMListenerActive = false;
static bool IsCAListenerActive  = false;
static bool IsDPEManagerInited  = false;

static uint32_t AdtPamState = DPE_STATE_NONE;

static CARMAN_CLIENT_HANDLE	CarmanClient = CARMAN_HANDLE_INVALID;

static DPE_BIT_OFFSET_CB_INFO	g_BitOffsetCbInfo;

static ATM_PROFILE_UPDATE_HANDLE g_BitOffsetCbHandle = ATM_COMMON_HANDLE_INVALID;

static SYSTEMALARM_ALARM_HANDLE f_sysAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;
static CARMAN_RESOURCE_HANDLE f_carmanResHdl = CARMAN_HANDLE_INVALID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void ProcessTpmModule(CARMAN_RESOURCE_HANDLE resourceHandle, uint32_t length, uint8_t *data);
static void HandleNoADTNoPAMState(DPE_INTERNAL_EVENT_TYPE event_type);
static void	HandleADTNoPAMState(DPE_INTERNAL_EVENT_TYPE event_type);
static void	HandleNoADTPAMState(DPE_INTERNAL_EVENT_TYPE event_type);
static void HandleADTPAMState(DPE_INTERNAL_EVENT_TYPE event_type);
static void ProcessQuotaManagementTable(bool *is_qmt_new);



static void InitStateMachine(void);
static void RequestTPM(void);
static ATM_PROFILE_UPDATE_HANDLE GenerateBitOffsetCbHandle(void);

static void SendNotification(DPE_NOTIFY_EVENT_TYPE event_type);
static void SendProfileBitOffsetNotification(void);
static void CallbackProcessNewTpm(CARMAN_DESCRIPTOR_HANDLE hCollectionsSet);
static void CallbackGetCaDataChangedNotify(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE notify_type);
static void CallbackHandleIncomingPamMessage(ATMLIB_MPL_PM_HANDLE pm_handle, uint32_t msg_handle);
static void CallbackDpeAlarm(SYSTEMALARM_ALARM_HANDLE handle, SYSTEMALARM_API_TAG user_data);

static void HandleProcessAdtModule(CARMAN_RESOURCE_HANDLE resourceHandle, uint32_t length, uint8_t *data);
static SYSTEM_STATUS StartTPTParsing(void);
static void ContinueProcessTPM(const ATMLIB_MSG *msg);
static SYSTEM_STATUS ParseTPTDescriptors(bool *is_complete);
static void AbortTPMParsing(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS DPE_MGR_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(DPE_MGR_Init)
	SYSTEM_STATUS	status = DPE_STATUS_OK;

	ATM_LOG_LOW_REPORT_0("start");

	/*init state of box is having no PAM and no ADT*/
	AdtPamState = DPE_STATE_NO_ADT_NO_PAM;

	if(DPE_GetPamProcessEnabledState() == true)
	{
		status = ATMLIB_MPL_PM_RegisterCallback(CallbackHandleIncomingPamMessage);
		ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		IsPAMListenerActive = true;
	}

	if(DPE_GetCaProcessEnabledState() == true)
	{
		status = ATMLIB_MPL_CA_DATA_RegisterCallback(CallbackGetCaDataChangedNotify);
		ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		IsCAListenerActive = true;
	}

	ATM_LOG_LOW_REPORT_0("CARMAN_Register is called");

	status = CARMAN_Register(CARMAN_MODULE_TYPE_ADT, CallbackProcessNewTpm, &CarmanClient);
	ATM_XERR_CHECK_RAISE_P(status, CARMAN_STATUS_OK, status, DPE_STATUS_ERROR);

    f_sysAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;
    f_carmanResHdl = CARMAN_HANDLE_INVALID;

	IsDPEManagerInited = true;

	/*get PAM or request TPM (trigger event for the state machine)*/
	InitStateMachine();

	ATM_EXIT_POINT
	status = (SYSTEM_STATUS_IS_OK(status))? DPE_STATUS_OK: DPE_STATUS_ERROR;

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS DPE_MGR_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(DPE_MGR_Term)
	SYSTEM_STATUS  status = DPE_STATUS_OK;

	ATM_LOG_LOW_REPORT_0("start");

    /* Abort parsing process and free the carman resource handle as needed */
    AbortTPMParsing();

	if (IsPAMListenerActive == true)
	{
		status = ATMLIB_MPL_PM_UnRegisterCallback(CallbackHandleIncomingPamMessage);
		ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		IsPAMListenerActive = false;
	}

	if (IsCAListenerActive == true)
	{
		status = ATMLIB_MPL_CA_DATA_UnRegisterCallback(CallbackGetCaDataChangedNotify);
		ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		IsCAListenerActive = false;
	}

	if (CarmanClient != CARMAN_HANDLE_INVALID)
	{
		ATM_LOG_LOW_REPORT_0( "CARMAN_Unregister is called");
		status = CARMAN_Unregister(CarmanClient);
		ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);
		ATM_ASSERT(status == CARMAN_STATUS_OK);
		CarmanClient = CARMAN_HANDLE_INVALID;
	}

	AdtPamState = DPE_STATE_NONE;

	status = ATMLIB_MPL_PM_SignalProfileUpdateServicesDown();

	g_BitOffsetCbInfo.expression_update_mode = ATM_PROFILE_EXPRESSION_UPDATE_MODE_NONE;
	g_BitOffsetCbInfo.update_invalid_bit_offset = false;
	g_BitOffsetCbInfo.callback = NULL;
	g_BitOffsetCbInfo.handle = ATM_COMMON_HANDLE_INVALID;
	g_BitOffsetCbInfo.pCookie = NULL;

	IsDPEManagerInited = false;

	status = (SYSTEM_STATUS_IS_OK(status))? DPE_STATUS_OK: DPE_STATUS_ERROR;
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS DPE_MGR_HandleDynamicDisable(void)
{
	ATM_DEBUG_DEFINE_FUNC(DPE_MGR_HandleDynamicDisable)
	SYSTEM_STATUS  status;
	ProfileHolder	*profile_holder;
	PamManager		*pam_manager;

	profile_holder = ProfileHolder::GetInstance();

	/*unregister*/
	status = DPE_MGR_Term();
	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	/*clear master & test tables in profile holder*/
	profile_holder->ClearProfile();

	/*delete cached PAM & PAM in PREFS*/
	if (DPE_GetPamProcessEnabledState() == true)
	{
		pam_manager = PamManager::GetInstance();
		pam_manager->DeletePAM();		
	}

	status = DPE_STATUS_OK;
	return status;
}

/*===========================================================================*/
void DPE_MGR_HandleMessage(const ATMLIB_MSG *msg)
{
	ATM_DEBUG_DEFINE_FUNC(DPE_MGR_HandleMessage)
	ATM_XERR_GO_P(msg->msg_class, E_DPE_MSG_CLASS_MANAGER);

	switch(msg->type)
	{
		case E_DPE_MSG_TYPE_CA_SERVICE_ID_CHANGED:
			DPE_NotifyEvent(E_DPE_INTERNAL_EVENT_TYPE_CA_SERVICE_ID_CHANGED);
			break;

		case E_DPE_MSG_TYPE_CA_REGION_BITS_CHANGED:
			DPE_NotifyEvent(E_DPE_INTERNAL_EVENT_TYPE_CA_REGION_BITS_CHANGED);
			break;

        case E_DPE_MSG_TYPE_MHC_LOADER:
            HandleProcessAdtModule(msg->info.l[0], msg->info.l[1], (uint8_t*)msg->info.vfp[2]);
            break;

        case E_DPE_MSG_TYPE_TPM_PROCESS_CONTINUE:
            ContinueProcessTPM(msg);
            break;

		default:
			break;

	}
	ATM_EXIT_POINT
	return;
}

/*===========================================================================*/
SYSTEM_STATUS DPE_EvaluateTargetProfileExpression(uint16_t	target_profile_id, bool *is_fulfilled)
{
	ATM_DEBUG_DEFINE_FUNC(DPE_EvaluateTargetProfileExpression)
	ProfileHolder	*profile_holder;
	SYSTEM_STATUS	status = DPE_STATUS_OK;

	*is_fulfilled = false;

	ATM_LOG_LOW_REPORT_1("Start, target_profile_id[%d]", target_profile_id);

	/*check that this module has been initialized*/
	ATM_XERR_CHECK_RAISE_P(IsDPEManagerInited, true ,status, DPE_STATUS_PROFILE_NOT_AVAILABLE);

	/*Profile is available if state is ADT_PAM or ADT_NO_PAM*/
	ATM_XERR_CHECK_RAISE((AdtPamState == DPE_STATE_ADT_NO_PAM || AdtPamState == DPE_STATE_ADT_PAM), status, DPE_STATUS_PROFILE_NOT_AVAILABLE);

	profile_holder = ProfileHolder::GetInstance();
	status = profile_holder->EvaluateTargetProfile(target_profile_id, is_fulfilled);

	ATM_EXIT_POINT
	ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS DPE_RegisterNotifyFunc(DPE_NOTIFER_FUNC notify_func)
{
	ATM_DEBUG_DEFINE_FUNC(DPE_RegisterNotifyFunc)

	NotifyFunc = notify_func;
	ATM_XJMP_GO_S(NotifyFunc != NULL);

	ATM_LOG_LOW_REPORT_0("Notify func registered");

	/*If we got to these states before registering*/
	if ((AdtPamState == DPE_STATE_ADT_NO_PAM) || (AdtPamState == DPE_STATE_ADT_PAM))
	{
		SendNotification(E_DPE_NOTIFY_EVENT_TYPE_PROFILE_AVAILABLE);
	}

	ATM_EXIT_POINT
	return(DPE_STATUS_OK);
}

/*===========================================================================*/
void DPE_NotifyEvent(DPE_INTERNAL_EVENT_TYPE event_type)
{
	ATM_DEBUG_DEFINE_FUNC(DPE_NotifyEvent)

	ATM_LOG_LOW_REPORT_2("Start, state:[%d], event:[%d]", AdtPamState, event_type);

	switch (AdtPamState)
	{
		case DPE_STATE_NONE:
			break;

		case DPE_STATE_NO_ADT_NO_PAM:
			HandleNoADTNoPAMState(event_type);
			break;

		case DPE_STATE_ADT_NO_PAM:
			HandleADTNoPAMState(event_type);
			break;

		case DPE_STATE_NO_ADT_PAM:
			HandleNoADTPAMState(event_type);
			break;

		case DPE_STATE_ADT_PAM:
			HandleADTPAMState(event_type);
			break;

		default:
			ATM_LOG_WARNING_1("AdtPamState undefined:[%d]", AdtPamState);
			break;
	} /* Switch AdtPamState */

}


void DPE_InitProfileUpdateCallbackService()
{
	ATM_DEBUG_DEFINE_FUNC(DPE_InitProfileUpdateCallbackService)

	g_BitOffsetCbInfo.expression_update_mode = ATM_PROFILE_EXPRESSION_UPDATE_MODE_NONE;
	g_BitOffsetCbInfo.update_invalid_bit_offset = false;
	g_BitOffsetCbInfo.callback = NULL;
	g_BitOffsetCbInfo.handle = ATM_COMMON_HANDLE_INVALID;
	g_BitOffsetCbInfo.pCookie = NULL;
    g_BitOffsetCbHandle = ATM_COMMON_HANDLE_INVALID;

	(void)ATMLIB_MPL_PM_SignalProfileUpdateServicesUp();
}

/*===========================================================================*/
SYSTEM_STATUS DPE_RegisterProfileUpdateCallback( ATM_PROFILE_EXPRESSION_UPDATE_MODE	expression_update_mode,
												 bool								update_invalid_bit_offset,
												 ATM_PROFILE_UPDATE_CALLBACK		callback,
												 ATM_PROFILE_UPDATE_HANDLE			*pHandle,
												 void								*pCookie )
{
	ATM_DEBUG_DEFINE_FUNC(DPE_RegisterProfileUpdateCallback)
    SYSTEM_STATUS status = DPE_STATUS_OK;

	ATM_LOG_LOW_REPORT_2("DPE_RegisterProfileUpdateCallback mode=%d, exp=%d", (int32_t)expression_update_mode, (int32_t)update_invalid_bit_offset);


	if (g_BitOffsetCbInfo.handle == ATM_COMMON_HANDLE_INVALID)
	{
		*pHandle = GenerateBitOffsetCbHandle();
		g_BitOffsetCbInfo.expression_update_mode = expression_update_mode;
		g_BitOffsetCbInfo.update_invalid_bit_offset = update_invalid_bit_offset;
		g_BitOffsetCbInfo.callback = callback;
		g_BitOffsetCbInfo.handle = *pHandle;
		g_BitOffsetCbInfo.pCookie = pCookie;
		ATM_LOG_LOW_REPORT_1("Generated Client Handle %u", (*pHandle));
	}
	else
	{
		ATM_LOG_WARNING_1("DPE_RegisterProfileUpdateCallback Failed - client already registered %d", g_BitOffsetCbInfo.handle);
		status = DPE_STATUS_PARAM_ERROR;
	}


	ATM_XERR_GO_P(status, DPE_STATUS_OK);

	ATM_EXIT_POINT

	return status;

}

/*===========================================================================*/
SYSTEM_STATUS DPE_UnregisterProfileUpdateCallback(ATM_PROFILE_UPDATE_HANDLE		handle)
{
	ATM_DEBUG_DEFINE_FUNC(DPE_UnregisterProfileUpdateCallback)
	SYSTEM_STATUS	status = DPE_STATUS_OK;

	ATM_LOG_LOW_REPORT_1("DPE_UnregisterProfileUpdateCallback - Handle %u", handle);

	if (g_BitOffsetCbInfo.handle == handle)
	{
		g_BitOffsetCbInfo.expression_update_mode = ATM_PROFILE_EXPRESSION_UPDATE_MODE_NONE;
		g_BitOffsetCbInfo.update_invalid_bit_offset = false;
		g_BitOffsetCbInfo.callback = NULL;
		g_BitOffsetCbInfo.handle = ATM_COMMON_HANDLE_INVALID;
		g_BitOffsetCbInfo.pCookie = NULL;
	}
	else
	{
		ATM_LOG_WARNING_0("DPE_UnregisterProfileUpdateCallback Failed - wrong handle");
		status = DPE_STATUS_ERROR;
	}

	ATM_XERR_GO_P(status, DPE_STATUS_OK);

	ATM_EXIT_POINT

	return status;

}

/*===========================================================================*/
void DPE_GetQuotaManagementTable(QUOTA_MANAGEMENT_TABLE **ptr, uint8_t *numQuotaTableEntries)
{
    ATM_DEBUG_DEFINE_FUNC(DPE_GetQuotaManagementTable)
	TpmParser *tpm_parser = NULL;

	tpm_parser            = TpmParser::GetInstance();
	*ptr                  = tpm_parser->GetQmtPointer();
	*numQuotaTableEntries = tpm_parser->GetNumQuotasEntries();
}

/*****************************************************************************/
/***********************	Callbacks functions	  	   ***********************/
/*****************************************************************************/
/*---------------------------------------------------------------------------*/
static void ProcessTpmModule(CARMAN_RESOURCE_HANDLE resourceHandle, uint32_t length, uint8_t *data)
{
    ATM_DEBUG_DEFINE_FUNC(ProcessTpmModule)

    SYSTEM_STATUS   status;
    ATMLIB_MSG      msg = {0};

    msg.msg_class = E_DPE_MSG_CLASS_MANAGER;
    msg.type = E_DPE_MSG_TYPE_MHC_LOADER;

    msg.info.l[0] = resourceHandle;
    msg.info.l[1] = length;
    msg.info.vfp[2] = data;

    status = DPE_SendMsg(&msg);
    ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);

    return;
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static ATM_PROFILE_UPDATE_HANDLE GenerateBitOffsetCbHandle(void)
{
	g_BitOffsetCbHandle++;

	if (g_BitOffsetCbHandle == ATM_COMMON_HANDLE_INVALID)
	{
		g_BitOffsetCbHandle = 0;
	}

	return g_BitOffsetCbHandle;
}


/*---------------------------------------------------------------------------*/
static void SendProfileBitOffsetNotification(void)
{
	ATM_DEBUG_DEFINE_FUNC(SendProfileBitOffsetNotification)

	uint32_t i_ind;
	ProfileHolder	*profile_holder = NULL;
	TargetProfileTable *p_TargetProfileTable = (profile_holder->GetInstance())->GetTptTable();
	uint8_t bit_offset;
	uint16_t target_profile_id = 0;
	bool is_expression_fulfilled;
	uint32_t profile_table_size = p_TargetProfileTable->GetSize();
	bool expression_update_flag = true;

	ATM_LOG_LOW_REPORT_0("Start");

	if (g_BitOffsetCbInfo.expression_update_mode == ATM_PROFILE_EXPRESSION_UPDATE_MODE_FALSE)
	{
		expression_update_flag = false;
	}

	if (g_BitOffsetCbInfo.callback != NULL)
	{
		ATM_LOG_LOW_REPORT_1("Profile Table Size: %u", profile_table_size);
		for (i_ind=0; i_ind < profile_table_size; i_ind++)
		{
			if (p_TargetProfileTable->GetNextSetRecord(&target_profile_id, &bit_offset, &is_expression_fulfilled) == DPE_STATUS_DATA_NOT_AVAILABLE)
			{
				ATM_LOG_WARNING_2("Profile Table Size (%u) Does not match actual size (%u)", profile_table_size, i_ind);
				break;
			}
			ATM_LOG_LOW_REPORT_4("Profile Record %u - ID: %u, Offset: %u, Exp: %d", i_ind, target_profile_id, bit_offset, is_expression_fulfilled);

			if ((bit_offset != 0xFF) || (g_BitOffsetCbInfo.update_invalid_bit_offset == true))
			{
				if ( (g_BitOffsetCbInfo.expression_update_mode == ATM_PROFILE_EXPRESSION_UPDATE_MODE_ALL) ||
					 (is_expression_fulfilled == expression_update_flag) )
				{
					/* Call Profile bit offset Update Callback */
					ATM_LOG_LOW_REPORT_1("Profile Record %u matches filter. Sending...",i_ind);
					g_BitOffsetCbInfo.callback(target_profile_id, is_expression_fulfilled, bit_offset, false, g_BitOffsetCbInfo.pCookie);
				}

			}
			target_profile_id++;
		}
		g_BitOffsetCbInfo.callback(ATM_COMMON_INVALID_PROFILE_ID, false, 0xFF, true, g_BitOffsetCbInfo.pCookie);
		ATM_LOG_LOW_REPORT_0("Sent Profile Bit-Offset Notification");

	}
	else
	{
		ATM_LOG_LOW_REPORT_0("Profile Bit-Offset Notification CB Not Registered");
	}

}


/*---------------------------------------------------------------------------*/
static void HandleNoADTNoPAMState(DPE_INTERNAL_EVENT_TYPE event_type)
{
	ATM_DEBUG_DEFINE_FUNC(HandleNoADTNoPAMState)
	ProfileHolder	*profile_holder;
	TpmParser		*tpm_parser;
	bool is_changed = false;
	bool is_new_profile = false;
	bool is_new_adt;
	bool is_qmt_new = false;
    bool is_complete = false;
	SYSTEM_STATUS status;

	profile_holder = ProfileHolder::GetInstance();
	tpm_parser     = TpmParser::GetInstance();

	ATM_LOG_LOW_REPORT_1("event:[%d]", event_type);

	switch (event_type)
	{
		case E_DPE_INTERNAL_EVENT_TYPE_NEW_TPM:

			/*clear tables etc*/
			profile_holder->StartProcess();

			/*parse the ADT and ignore HE attributes*/
			status = tpm_parser->NewTPMParseADT(false, &is_new_adt);
			if(!SYSTEM_STATUS_IS_OK(status))
		    {
		       ATM_LOG_ERROR_0("NewTPMParseADT failed");
		    }

			if(DPE_GetCaProcessEnabledState() == true)
			{
				/*calc CA attributes*/
				profile_holder->RecalcAllCaAttributes(&is_changed);
			}

            /*swap ca & he attributes tables: test->master*/
            profile_holder->SetAttributeTables();

            status = StartTPTParsing();
            ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);
            break;

        case E_DPE_INTERNAL_EVENT_TYPE_TPM_PARSE_TPT_DESCRIPTORS:

            status = ParseTPTDescriptors(&is_complete);
            ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);

            if (SYSTEM_STATUS_IS_OK(status) && (true == is_complete)) /* if completed */
            {
                profile_holder->SetProfileTable(&is_new_profile);

                if (true == is_new_profile)
                {
                    ATM_LOG_LOW_REPORT_0("New profile, moving to state:ADT_NO_PAM");

                    AdtPamState = DPE_STATE_ADT_NO_PAM;
                }

                /* Quota management is not ADT/PAM state dependent, but if the table version has changed we still need to send notification to Camp Mngr. */
                ProcessQuotaManagementTable(&is_qmt_new);

                if ((true == is_new_profile) || (true == is_qmt_new))
                {
                    /*reprocess manifest*/
                    SendNotification(E_DPE_NOTIFY_EVENT_TYPE_NEW_PROFILE);
                    SendProfileBitOffsetNotification();
                }
            }

            if (!SYSTEM_STATUS_IS_OK(status) || (true == is_complete)) /* on error or if completed, free resources */
            {
                /* Abort parsing process and free the carman resource handle as needed */
                AbortTPMParsing();
            }

            break;

		case E_DPE_INTERNAL_EVENT_TYPE_NEW_PAM:
			AdtPamState = DPE_STATE_NO_ADT_PAM;
			ATM_LOG_LOW_REPORT_0("Moving to state: DPE_STATE_NO_ADT_PAM");
			RequestTPM();
			break;

		case E_DPE_INTERNAL_EVENT_TYPE_CA_REGION_BITS_CHANGED:
		case E_DPE_INTERNAL_EVENT_TYPE_CA_SERVICE_ID_CHANGED:
			ATM_LOG_LOW_REPORT_0("Got CA changes. Ignore");
			break;

		default:
			ATM_LOG_WARNING_1("event type unknown :[%d]", event_type);
			break;
	}
}

/*---------------------------------------------------------------------------*/
static void	HandleADTNoPAMState(DPE_INTERNAL_EVENT_TYPE event_type)
{
	ATM_DEBUG_DEFINE_FUNC(HandleADTNoPAMState)
	ProfileHolder	*profile_holder;
	TpmParser		*tpm_parser;
	bool is_changed = false;
	bool is_new_profile = false;
	bool is_new_adt;
	static bool is_new_PAM_avail = false;
	bool is_qmt_new = false;
    bool is_complete = false;
	SYSTEM_STATUS status;

	profile_holder = ProfileHolder::GetInstance();
	tpm_parser     = TpmParser::GetInstance();

	ATM_LOG_LOW_REPORT_1("event:[%d]", event_type);

	switch (event_type)
	{
		case E_DPE_INTERNAL_EVENT_TYPE_NEW_TPM:

			/*clear tables etc*/
			profile_holder->StartProcess();

			if (is_new_PAM_avail == true)
			{
				/*parse the ADT and use HE attributes*/
				status = tpm_parser->NewTPMParseADT(true, &is_new_adt);
				if(!SYSTEM_STATUS_IS_OK(status))
		        {
		           ATM_LOG_ERROR_0("NewTPMParseADT failed");
		        }

				status = profile_holder->RecalcAllHeAttributes();

				if(!SYSTEM_STATUS_IS_OK(status))
				{
				   ATM_LOG_ERROR_0("RecalcAllHeAttributes failed");
				}
			}
			else
			{
				/*parse the ADT and do not use HE attributes*/
				status = tpm_parser->NewTPMParseADT(false, &is_new_adt);
				if(!SYSTEM_STATUS_IS_OK(status))
		        {
		           ATM_LOG_ERROR_0("NewTPMParseADT failed");
		        }
			}

			if(DPE_GetCaProcessEnabledState() == true)
			{
				/*calc CA attributes*/
				profile_holder->RecalcAllCaAttributes(&is_changed);
			}

            /*swap ca & he attributes tables: test->master*/
            profile_holder->SetAttributeTables();

            status = StartTPTParsing();
            ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);
            break;

        case E_DPE_INTERNAL_EVENT_TYPE_TPM_PARSE_TPT_DESCRIPTORS:

            status = ParseTPTDescriptors(&is_complete);
            ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);

            if (SYSTEM_STATUS_IS_OK(status) && (true == is_complete)) /* if completed */
            {
                profile_holder->SetProfileTable(&is_new_profile);

                if (is_new_PAM_avail == true)
                {
                    AdtPamState = DPE_STATE_ADT_PAM;
                    ATM_LOG_LOW_REPORT_0("New profile, moving to state:ADT_PAM");

                    /*reset static variable*/
                    is_new_PAM_avail = false;
                }

                /* Quota management is not ADT/PAM state dependent, but if the table version has changed we still need to send notification to Camp Mngr. */
                ProcessQuotaManagementTable(&is_qmt_new);

                if ((true == is_new_profile) || (true == is_qmt_new))
                {
                    /*reprocess manifest*/
                    SendNotification(E_DPE_NOTIFY_EVENT_TYPE_NEW_PROFILE);
                    SendProfileBitOffsetNotification();
                }
            }

            if (!SYSTEM_STATUS_IS_OK(status) || (true == is_complete)) /* on error or if completed, free resources */
            {
                /* Abort parsing process and free the carman resource handle as needed */
                AbortTPMParsing();
            }

            break;

		case E_DPE_INTERNAL_EVENT_TYPE_NEW_PAM:
			RequestTPM();
			/*save that we have PAM*/
			is_new_PAM_avail = true;
			break;

		case E_DPE_INTERNAL_EVENT_TYPE_CA_REGION_BITS_CHANGED:

			/*calc CA attributes & swap tables*/
			profile_holder->RecalcCaAttributesSetCaTable(&is_changed);

			if (is_changed == true)
			{
				RequestTPM();
			}
			break;

		case E_DPE_INTERNAL_EVENT_TYPE_CA_SERVICE_ID_CHANGED:
			RequestTPM();
			break;

		default:
			ATM_LOG_WARNING_1("event type unknown :[%d]", event_type);
			break;
	}

}

/*---------------------------------------------------------------------------*/
static void	HandleNoADTPAMState(DPE_INTERNAL_EVENT_TYPE event_type)
{
	ATM_DEBUG_DEFINE_FUNC(HandleNoADTPAMState)
	ProfileHolder	*profile_holder;
	TpmParser		*tpm_parser;
	bool is_changed = false;
	bool is_new_profile = false;
	bool is_new_adt;
	bool is_qmt_new = false;
    bool is_complete = false;
	SYSTEM_STATUS status;

	profile_holder = ProfileHolder::GetInstance();
	tpm_parser     = TpmParser::GetInstance();

	ATM_LOG_LOW_REPORT_1("event:[%d]", event_type);

	switch (event_type)
	{
		case E_DPE_INTERNAL_EVENT_TYPE_NEW_TPM:

			/*clear tables etc*/
			profile_holder->StartProcess();

			/*parse the ADT and use HE attributes*/
			status = tpm_parser->NewTPMParseADT(true, &is_new_adt);
            if(!SYSTEM_STATUS_IS_OK(status))
		    {
		       ATM_LOG_ERROR_0("NewTPMParseADT failed");
		    }

			/*process PAM & HE attributes*/
			status = profile_holder->RecalcAllHeAttributes();
			if(!SYSTEM_STATUS_IS_OK(status))
		    {
		       ATM_LOG_ERROR_0("RecalcAllHeAttributes failed");
		    }

			if(DPE_GetCaProcessEnabledState() == true)
			{
				/*calc CA attributes*/
				profile_holder->RecalcAllCaAttributes(&is_changed);
			}

            /*swap ca & he attributes tables: test->master*/
            profile_holder->SetAttributeTables();

            status = StartTPTParsing();
            ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);
            break;

        case E_DPE_INTERNAL_EVENT_TYPE_TPM_PARSE_TPT_DESCRIPTORS:

            status = ParseTPTDescriptors(&is_complete);
            ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);

            if (SYSTEM_STATUS_IS_OK(status) && (true == is_complete)) /* if completed */
            {
                profile_holder->SetProfileTable(&is_new_profile);

                if (true == is_new_profile)
                {
                    ATM_LOG_LOW_REPORT_0("New profile, moving to state:ADT_PAM");

                    AdtPamState = DPE_STATE_ADT_PAM;
                }

                /* Quota management is not ADT/PAM state dependent, but if the table version has changed we still need to send notification to Camp Mngr. */
                ProcessQuotaManagementTable(&is_qmt_new);

                if ((true == is_new_profile) || (true == is_qmt_new))
                {
                    /*reprocess manifest*/
                    SendNotification(E_DPE_NOTIFY_EVENT_TYPE_NEW_PROFILE);
                    SendProfileBitOffsetNotification();
                }
            }

            if (!SYSTEM_STATUS_IS_OK(status) || (true == is_complete)) /* on error or if completed, free resources */
            {
                /* Abort parsing process and free the carman resource handle as needed */
                AbortTPMParsing();
            }

            break;

		case E_DPE_INTERNAL_EVENT_TYPE_NEW_PAM:
			RequestTPM();
			break;

		case E_DPE_INTERNAL_EVENT_TYPE_CA_REGION_BITS_CHANGED:
		case E_DPE_INTERNAL_EVENT_TYPE_CA_SERVICE_ID_CHANGED:
			ATM_LOG_LOW_REPORT_0("Got CA changes. Ignore");
			break;

		default:
			ATM_LOG_WARNING_1("event type unknown :[%d]", event_type);
			break;
	}
}

/*---------------------------------------------------------------------------*/
static void HandleADTPAMState(DPE_INTERNAL_EVENT_TYPE event_type)
{
	ATM_DEBUG_DEFINE_FUNC(HandleADTPAMState)
	ProfileHolder	*profile_holder;
	TpmParser		*tpm_parser;
	bool is_changed = false;
	bool is_new_profile = false;
	bool is_new_adt;
	bool is_qmt_new = false;
    bool is_complete = false;
	SYSTEM_STATUS status;

	profile_holder = ProfileHolder::GetInstance();
	tpm_parser     = TpmParser::GetInstance();

	ATM_LOG_LOW_REPORT_1("event:[%d]", event_type);

	switch (event_type)
	{
		case E_DPE_INTERNAL_EVENT_TYPE_NEW_TPM:

			/*clear tables etc*/
			profile_holder->StartProcess();

			/*parse the ADT and use HE attributes*/
			status = tpm_parser->NewTPMParseADT(true, &is_new_adt);
			if(!SYSTEM_STATUS_IS_OK(status))
		    {
		       ATM_LOG_ERROR_0("NewTPMParseADT failed");
		    }

			if (is_new_adt == true)
			{
				/*process PAM & HE attributes*/
				status = profile_holder->RecalcAllHeAttributes();
				if(!SYSTEM_STATUS_IS_OK(status))
				{
				   ATM_LOG_ERROR_0("RecalcAllHeAttributes failed");
				}

				if(DPE_GetCaProcessEnabledState() == true)
				{
					/*calc CA attributes*/
					profile_holder->RecalcAllCaAttributes(&is_changed);
				}
			}

            /*swap ca & he attributes tables: test->master*/
            profile_holder->SetAttributeTables();

            status = StartTPTParsing();
            ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);
            break;

        case E_DPE_INTERNAL_EVENT_TYPE_TPM_PARSE_TPT_DESCRIPTORS:

            status = ParseTPTDescriptors(&is_complete);
            ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);

            if (SYSTEM_STATUS_IS_OK(status) && (true == is_complete)) /* if completed */
            {
                profile_holder->SetProfileTable(&is_new_profile);

                /* Quota management is not ADT/PAM state dependent, but if the table version has changed we still need to send notification to Camp Mngr. */
                ProcessQuotaManagementTable(&is_qmt_new);

                if ((true == is_new_profile) || (true == is_qmt_new))
                {
                    ATM_LOG_LOW_REPORT_0("New profile, staying in state:ADT_PAM");

                    /*reprocess manifest*/
                    SendNotification(E_DPE_NOTIFY_EVENT_TYPE_NEW_PROFILE);
                    SendProfileBitOffsetNotification();
                }
            }

            if (!SYSTEM_STATUS_IS_OK(status) || (true == is_complete)) /* on error or if completed, free resources */
            {
                /* Abort parsing process and free the carman resource handle as needed */
                AbortTPMParsing();
            }

            break;

		case E_DPE_INTERNAL_EVENT_TYPE_NEW_PAM:

			status = profile_holder->RecalcHeAttributesSetHeTable();
			if(!SYSTEM_STATUS_IS_OK(status))
		    {
		       ATM_LOG_ERROR_0("RecalcHeAttributesSetHeTable failed");
		    }

			RequestTPM();
			break;

		case E_DPE_INTERNAL_EVENT_TYPE_CA_REGION_BITS_CHANGED:

			profile_holder->RecalcCaAttributesSetCaTable(&is_changed);

			if (is_changed == true)
			{
				RequestTPM();
			}
			break;

		case E_DPE_INTERNAL_EVENT_TYPE_CA_SERVICE_ID_CHANGED:
			RequestTPM();
			break;

		default:
			ATM_LOG_WARNING_1("event type unknown :[%d]", event_type);
			break;
	}
}

/*---------------------------------------------------------------------------*/
static void ProcessQuotaManagementTable(bool *is_qmt_new)
{
    ATM_DEBUG_DEFINE_FUNC(ProcessQuotaManagementTable)
    TpmParser *tpm_parser;

    tpm_parser = TpmParser::GetInstance();

    tpm_parser->NewTPMParseQmt(is_qmt_new);
}


/*---------------------------------------------------------------------------*/
static void InitStateMachine(void)
{
	ATM_DEBUG_DEFINE_FUNC(InitStateMachine)
	PamManager * pam_manager;
	bool is_pam_stored = false;

	ATM_LOG_LOW_REPORT_0("Start");
	if (DPE_GetPamProcessEnabledState() == true)
	{

		pam_manager = PamManager::GetInstance();

		is_pam_stored = pam_manager->GetStoredPAM();

		ATM_LOG_LOW_REPORT_1("PAM store:[%d]", is_pam_stored);
	}

	/*no need to request tpm if pam is stored, since this will be done in the state machine*/
	if (is_pam_stored == true)
	{
		DPE_NotifyEvent(E_DPE_INTERNAL_EVENT_TYPE_NEW_PAM);
	}
	else
	{
		RequestTPM();
	}

	return;

}

/*---------------------------------------------------------------------------*/
static void RequestTPM(void)
{
    /* if requesting a new TPM cancel any timer */
    AbortTPMParsing();

    CARMAN_RequestCurrentModule(CarmanClient);
}


/*---------------------------------------------------------------------------*/
/** @brief Send notification to registered client
    @param[in] event_type	the notification
    @return none
*/
static void SendNotification(DPE_NOTIFY_EVENT_TYPE event_type)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(SendNotification)

	if (NotifyFunc != NULL)
	{
		NotifyFunc(event_type);
	}
	else
	{
		ATM_LOG_WARNING_0("cannot send NEW_PROFILE notification. CB not registered yet");
	}
}


/*---------------------------------------------------------------------------*/
/** @brief Process ADT module
    @return none
*/
static void HandleProcessAdtModule(CARMAN_RESOURCE_HANDLE resourceHandle, uint32_t length, uint8_t *data)
{
    ATM_DEBUG_DEFINE_FUNC(HandleProcessAdtModule)
    TpmParser       *tpm_parser;
    SYSTEM_STATUS   status;

    /* abort any previous activity and free the old carman resource handle */
    AbortTPMParsing();

    /* store new carman resource handle */
    f_carmanResHdl = resourceHandle;

    tpm_parser = TpmParser::GetInstance();
    status = tpm_parser->StoreTpm(length, data);
    ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Process TPM */
        DPE_NotifyEvent(E_DPE_INTERNAL_EVENT_TYPE_NEW_TPM);
    }
    else /* on error, free handle */
    {
        /* Abort parsing process and free the carman resource handle as needed */
        AbortTPMParsing();
    }
}

/*---------------------------------------------------------------------------*/
/** @brief Send message to start the TPT parsing
    @return none
*/
static SYSTEM_STATUS StartTPTParsing(void)
{
    ATM_DEBUG_DEFINE_FUNC(StartTPTParsing)
    ATMLIB_MSG       msg = {0};
    SYSTEM_STATUS    status;

    /* TPM processing to continue with TPT parsing */
    msg.msg_class = E_DPE_MSG_CLASS_MANAGER;
    msg.type = E_DPE_MSG_TYPE_TPM_PROCESS_CONTINUE;
    msg.info.l[0] = f_carmanResHdl;

    status = DPE_SendMsg(&msg);
    ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);

    return status;
}

/*---------------------------------------------------------------------------*/
/** @brief Continue processing TPM
    @return none
*/
static void ContinueProcessTPM(const ATMLIB_MSG *msg)
{
    ATM_DEBUG_DEFINE_FUNC(ContinueProcessTPM)

    if (msg->info.l[1] == f_sysAlarmHdl) /* check it is the same alarm expected */
    {
        /* reset handle as the timer fired */
        f_sysAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;
    }

    ATM_XDEBUG_CHECK_P(f_carmanResHdl, msg->info.l[0]);

    /* if the event is for the current carman resource handle */
    if ((CARMAN_HANDLE_INVALID != f_carmanResHdl) && (f_carmanResHdl == msg->info.l[0]))
    {
        /* Process TPM */
        DPE_NotifyEvent(E_DPE_INTERNAL_EVENT_TYPE_TPM_PARSE_TPT_DESCRIPTORS);
    }
}

/*---------------------------------------------------------------------------*/
/** @brief Parse TPT descriptors and schedule interval delay to continue later as needed.
    @param[out] is_complete	    parsing is complete.
    @return status
*/
static SYSTEM_STATUS ParseTPTDescriptors(bool *is_complete)
{
    ATM_DEBUG_DEFINE_FUNC(ParseTPTDescriptors)
    SYSTEM_STATUS   status = DPE_STATUS_OK;
    TpmParser       *tpm_parser;

    tpm_parser = TpmParser::GetInstance();
    status = tpm_parser->NewTPMParseTPT(is_complete);

    if (SYSTEM_STATUS_IS_OK(status) && (false == *is_complete))
    {
        /* as not completed set alarm for a short delay and continue processing later */
        SYSTEMALARM_ALARM_INFO alarm_info = {{{0}}, 0};

        alarm_info.alarm_data.rel_info.user_data = f_carmanResHdl;
        alarm_info.alarm_data.rel_info.timeout = DPE_GetTpmParserIntervalDelay();
        alarm_info.alarm_data.rel_info.is_repeating = false;
        alarm_info.alarm_data.rel_info.callback = CallbackDpeAlarm;
        alarm_info.is_absolute = false;

        if (SYSTEMALARM_HANDLE_ILLEGAL != f_sysAlarmHdl) /* cancel any active alarm */
        {
            status = SYSTEMALARM_Cancel(f_sysAlarmHdl);
            ATM_XDEBUG_CHECK_P(status, SYSTEMALARM_STATUS_OK);
            f_sysAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;
        }

        ATM_LOG_LOW_REPORT_1("TPT descriptor parsing not completed, waiting %ums", alarm_info.alarm_data.rel_info.timeout);
        status = SYSTEMALARM_Set(&alarm_info, &f_sysAlarmHdl); /* set new alarm */
        ATM_XDEBUG_CHECK_P(status, SYSTEMALARM_STATUS_OK);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = DPE_STATUS_OK;
        }
    }

    return status;
}

/*---------------------------------------------------------------------------*/
/** @brief Abort any TPM parser interval alarm and free carman resources
    @return none
*/
static void AbortTPMParsing(void)
{
    ATM_DEBUG_DEFINE_FUNC(AbortTPMParsing)
    SYSTEM_STATUS status;

    /* cancel any timer */
    if (SYSTEMALARM_HANDLE_ILLEGAL != f_sysAlarmHdl)
    {
        status = SYSTEMALARM_Cancel(f_sysAlarmHdl);
        ATM_XDEBUG_CHECK_P(status, SYSTEMALARM_STATUS_OK);
        f_sysAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;
    }

    /* free current carman resource descriptor handle */
    if (CARMAN_HANDLE_INVALID != f_carmanResHdl)
    {
        status = CARMAN_UpdateResourceUsers(f_carmanResHdl, false);
        ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);
        f_carmanResHdl = CARMAN_HANDLE_INVALID;
    }
}


/*****************************************************************************/
/***********************	Callbacks functions	  	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief
    @param[in] hCollectionsSet
    @return None
*/
static void CallbackProcessNewTpm(CARMAN_DESCRIPTOR_HANDLE hCollectionsSet)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(CallbackProcessNewTpm)

	uint8_t *pData = NULL;
	uint32_t length = 0;

	CARMAN_RESOURCE_HANDLE resourceHandle = (CARMAN_RESOURCE_HANDLE)hCollectionsSet;

	ATM_LOG_FN_ENTRY();

	CARMAN_GetResourceParams(resourceHandle, &pData, &length);


	ATM_LOG_HIGH_REPORT_0("E_DPE_MSG_TYPE_MHC_MODULE_OPENED");
	ProcessTpmModule(resourceHandle, length, pData);
}


/*---------------------------------------------------------------------------*/
/** @brief This function is use to get notification that the ca data changed
    @return none
*/
static void CallbackGetCaDataChangedNotify(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE notify_type)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(CallbackGetCaDataChangedNotify)
	SYSTEM_STATUS	status;
	ATMLIB_MSG	  	msg;

	msg.msg_class = E_DPE_MSG_CLASS_MANAGER;

	switch(notify_type)
	{
	case E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_REGION_BITS_CHANGED:
		msg.type = E_DPE_MSG_TYPE_CA_REGION_BITS_CHANGED;
		status = DPE_SendMsg(&msg);
		ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);
		break;

	case E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_CA_SERVICE_ID_CHANGED:
		msg.type = E_DPE_MSG_TYPE_CA_SERVICE_ID_CHANGED;
		status = DPE_SendMsg(&msg);
		ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);
		break;

	case E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_CARD_CHANGED:
		break;

	default:
		ATM_LOG_WARNING_1("event type unknown (%d)", notify_type);
		break;
	}
}

/*---------------------------------------------------------------------------*/
/** @brief This function is use to get PAM data from the middleware. The data buffer is allocated in the MPL
       @return none
*/
static void CallbackHandleIncomingPamMessage(ATMLIB_MPL_PM_HANDLE pm_handle, uint32_t msg_handle)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(CallbackHandleIncomingPamMessage)
	PamManager		*pam_manager;

	ATM_LOG_LOW_REPORT_0("Start");

	pam_manager = PamManager::GetInstance();
	pam_manager->HandleIncomingPamMessage(pm_handle, msg_handle);

	return;
}

/*---------------------------------------------------------------------------*/
/** @brief Alarm callback for TPM processing with TPT parser interval delay
    @return none
*/
static void CallbackDpeAlarm(SYSTEMALARM_ALARM_HANDLE handle, SYSTEMALARM_API_TAG user_data)
{
    ATM_DEBUG_DEFINE_FUNC(CallbackDpeAlarm)
    SYSTEM_STATUS   status;
    ATMLIB_MSG      msg = {0};

    ATM_LOG_LOW_REPORT_0("Start");

    msg.msg_class = E_DPE_MSG_CLASS_MANAGER;
    msg.type = E_DPE_MSG_TYPE_TPM_PROCESS_CONTINUE;
    msg.info.l[0] = user_data;
    msg.info.l[1] = handle;

    status = DPE_SendMsg(&msg);
    ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);
}

#ifdef ENABLE_ATM_TEST_TRIGGER
/*---------------------------------------------------------------------------*/
void ATM_TEST_DPE_Manager_CallbackGetCaDataChangedNotify(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE notify_type)
{
    CallbackGetCaDataChangedNotify((ATMLIB_MPL_CA_DATA_NOTIFY_TYPE) notify_type);
}
#endif

