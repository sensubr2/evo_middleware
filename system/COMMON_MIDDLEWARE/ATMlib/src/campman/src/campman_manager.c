/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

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
#include "atm_debug.h" 

/* project include files */
#include "campman_common.h"
#include "campman_manager.h"
#include "ingestion.h"
#include "campman_daily_cap_monitor.h"
#include "campman_db_updater.h"
#include "carman_mgr.h"
#include "carman_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum MANAGER_STATE_
{
	E_MANAGER_STATE_IDLE = 0,
	E_MANAGER_STATE_PREPARE,
	E_MANAGER_STATE_PROCESSING,
	E_MANAGER_STATE_FINALIZE,
	E_MANAGER_STATE_RESTART,
	E_MANAGER_STATE_CANCEL,
	E_MANAGER_STATE_WAITING,

	E_MANAGER_STATE_LAST
}MANAGER_STATE;

typedef struct MANAGER_FLAGS_
{
	MANAGER_STATE		loading_state;
	bool				is_enabled;
	/* TBD - add eanabeling / desaibeling */
}MANAGER_FLAGS;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static MANAGER_FLAGS Flags;
bool is_next_cmpn_process_to_be_cancelled = false;
extern uint32_t   ManifestProcessDynamicDebugCounter;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS HandleMsgNewProfile(MANAGER_FLAGS *flags, const ATMLIB_MSG *msg);
static SYSTEM_STATUS HandleMsgNewManifest(MANAGER_FLAGS *flags, const ATMLIB_MSG *msg);
static SYSTEM_STATUS HandleMsgNextCampaign(MANAGER_FLAGS *flags);
static SYSTEM_STATUS HandleMsgRestarted(MANAGER_FLAGS *flags);
static SYSTEM_STATUS HandleMsgManifestError(MANAGER_FLAGS *flags);
static SYSTEM_STATUS HandleMsgEndOfManifest(MANAGER_FLAGS *flags);
static SYSTEM_STATUS HandleMsgCompleted(MANAGER_FLAGS *flags);
static SYSTEM_STATUS HandleMsgResetDailyCap(const MANAGER_FLAGS *flags);
static SYSTEM_STATUS HandleMsgDailyCapTimeout(const MANAGER_FLAGS *flags);
static SYSTEM_STATUS HandleMsgNewPromoModule(MANAGER_FLAGS *flags, const ATMLIB_MSG *msg);
static SYSTEM_STATUS HandleMsgCmpModule(MANAGER_FLAGS *flags);
static SYSTEM_STATUS HandleMsgCurrentManifestProcessingAbort(MANAGER_FLAGS *flags);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void CAMPMAN_MANAGER_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_MANAGER_Init)
	ATM_LOG_LOW_REPORT_0("Start");

	Flags.loading_state = E_MANAGER_STATE_IDLE;
	Flags.is_enabled	= false;
}

/*===========================================================================*/
void CAMPMAN_MANAGER_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_MANAGER_Term)
	SYSTEM_STATUS status;
	ATM_LOG_LOW_REPORT_0("Start");

	status = CAMPMAN_MANAGER_ChangeEnableState(false);
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_MANAGER_ChangeEnableState(bool is_enabled)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_MANAGER_ChangeEnableState)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;

	ATM_LOG_LOW_REPORT_1("Start, is_enabled = %d", is_enabled);
	if ( (Flags.is_enabled == true) && (is_enabled == false) )
	{	/* move to Disable */
		if ( (Flags.loading_state == E_MANAGER_STATE_PREPARE) ||
			 (Flags.loading_state == E_MANAGER_STATE_PROCESSING) ||
			 (Flags.loading_state == E_MANAGER_STATE_RESTART) )
		{
			status = CAMPMAN_ING_ProcessAbort();
		}
		Flags.loading_state = E_MANAGER_STATE_IDLE;
	}
	Flags.is_enabled = is_enabled;
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_MANAGER_SendMessage(uint16_t msg_type)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_MANAGER_SendMessage)
	ATMLIB_MSG	  msg;
	SYSTEM_STATUS status;

	msg.msg_class = E_CAMPMAN_MSG_CLASS_MANAGER;
	msg.type = msg_type; 
	status = CAMPMAN_SendMessage(&msg);
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
	return (status);
}

/*===========================================================================*/
void CAMPMAN_MANAGER_ReceiveMessage(const ATMLIB_MSG *msg)
{	/* TBD - error handling */
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_MANAGER_ReceiveMessage)
	SYSTEM_STATUS status = CAMPMAN_STATUS_ERROR;

	/* TBD - add mil - ATM_LOG_MIL_2 ??? */
	ATM_LOG_LOW_REPORT_2("Start,  msg->type = %d, state = %d", msg->type, Flags.loading_state);
	ATM_XERR_GO_P(msg->msg_class, E_CAMPMAN_MSG_CLASS_MANAGER);
	ATM_XERR_CHECK_RAISE_P(Flags.is_enabled, true, status, CAMPMAN_STATUS_DISABLED);

	switch(msg->type)
	{
		case E_CAMPMAN_MSG_TYPE_MANAGER_NEW_PROFILE:
			status = HandleMsgNewProfile(&Flags, msg);
			break;

		case E_CAMPMAN_MSG_TYPE_MANAGER_NEW_MANIFEST:
			is_next_cmpn_process_to_be_cancelled = false;
			status = HandleMsgNewManifest(&Flags, msg);
			break;

		case E_CAMPMAN_MSG_TYPE_MANAGER_NEXT_CAMPAIGN:
			ATM_LOG_LOW_REPORT_1("'is_next_cmpn_process_to_be_cancelled %d",is_next_cmpn_process_to_be_cancelled);

			if(is_next_cmpn_process_to_be_cancelled == false )
			{
			status = HandleMsgNextCampaign(&Flags);
			}
			break;

		case E_CAMPMAN_MSG_TYPE_MANAGER_RESTARTED:
			status = HandleMsgRestarted(&Flags);
			break;

		case E_CAMPMAN_MSG_TYPE_MANAGER_END_OF_MANIFEST:
			status = HandleMsgEndOfManifest(&Flags);
			break;

		case E_CAMPMAN_MSG_TYPE_MANAGER_COMPLETE:
			status = HandleMsgCompleted(&Flags);
			break;

		case E_CAMPMAN_MSG_TYPE_MANAGER_MANIFEST_ERROR:
			status = HandleMsgManifestError(&Flags);
			break;
		
		case E_CAMPMAN_MSG_TYPE_MANAGER_RESET_DAILY_CAP:
			status = HandleMsgResetDailyCap(&Flags);
			break;

        case E_CAMPMAN_MSG_TYPE_MANAGER_DAILY_CAP_TIMEOUT:
			status = HandleMsgDailyCapTimeout(&Flags);
			break;
            
        case E_CAMPMAN_MSG_TYPE_MANAGER_NEW_PROMO_MODULE:
            status = HandleMsgNewPromoModule(&Flags, msg);        
            break;

        case E_CAMPMAN_MSG_TYPE_MANAGER_END_OF_CMP_MODULE:
            status = HandleMsgCmpModule(&Flags);
            break;

        case E_CAMPMAN_MSG_TYPE_MANAGER_ABORT_CURRENT_MANIFEST_PROCESSING:
            is_next_cmpn_process_to_be_cancelled = true;
            status = HandleMsgCurrentManifestProcessingAbort(&Flags);
            break;

		default:
			ATM_LOG_WARNING_1("Message type unknown (%d)", msg->type);
			break;			
	}

	ATM_EXIT_POINT
	ATM_LOG_FN_EXIT(status);
}

/*===========================================================================*/
bool CAMPMAN_MANAGER_IsProcessingCampaign(void)
{	
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_MANAGER_IsProcessingCampaign)
	bool is_in;

	ATM_LOG_LOW_REPORT_1("Start,  loading_state = %d", Flags.loading_state);
	if ( (Flags.loading_state == E_MANAGER_STATE_PREPARE) ||
		 (Flags.loading_state == E_MANAGER_STATE_PROCESSING) ||
		 (Flags.loading_state == E_MANAGER_STATE_RESTART) )
	{
		is_in = true;
	}
	else
	{
		is_in = false;
	}
	return (is_in);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief 
    @return none
*/
static SYSTEM_STATUS HandleMsgNewProfile(MANAGER_FLAGS *flags, const ATMLIB_MSG *msg)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleMsgNewProfile)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	
	ATM_LOG_LOW_REPORT_0("'New Profile' message received");
	switch(flags->loading_state)
	{
	case E_MANAGER_STATE_IDLE:
	case E_MANAGER_STATE_FINALIZE:
		/* Request reprocess current manifest */		
		status = CAMPMAN_RequestCurrentManifest();
		ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
		break;
	
	case E_MANAGER_STATE_PREPARE:
	case E_MANAGER_STATE_RESTART:
		ATM_LOG_LOW_REPORT_0("Ignor - just started processing, no need for reprocess");
		break;

	case E_MANAGER_STATE_PROCESSING:
		/* interrupt current process and restart */
		status = CAMPMAN_ING_ProcessRestart();
		ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
		flags->loading_state = E_MANAGER_STATE_RESTART; 
		break;
		
	case E_MANAGER_STATE_CANCEL:
	case E_MANAGER_STATE_WAITING:
		/* do nothing - waiting for manifest */
		ATM_LOG_LOW_REPORT_0("Due to Error in last manifest reprocess rejected");
		break;
		
	default:
		ATM_LOG_WARNING_1("Undefined process for 'new profile message' in state (%d)", flags->loading_state);
		break;
	}

	ATM_EXIT_POINT
	return(status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return none
*/
static SYSTEM_STATUS HandleMsgNewManifest(MANAGER_FLAGS *flags, const ATMLIB_MSG *msg)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleMsgNewManifest)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	
	ATM_LOG_MIL_DYNAMIC_MANIFEST_ARRIVED();
	ManifestProcessDynamicDebugCounter++;
	ATM_LOG_MIL_DYNAMIC_MANIFEST_START(ManifestProcessDynamicDebugCounter);
	
	ATM_LOG_LOW_REPORT_0("'New Manifest' message received");
	switch(flags->loading_state)
	{
	case E_MANAGER_STATE_IDLE:
	case E_MANAGER_STATE_WAITING:
		/* start process - move to prepare state */
		status = CAMPMAN_ING_ProcessStart(msg->info.l[0]);
		ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
		flags->loading_state = E_MANAGER_STATE_PREPARE;
		break;
		
	default:
		ATM_LOG_WARNING_1("Undefined process for 'new manifest message' in state (%d)", flags->loading_state);
		break;
	}

	ATM_EXIT_POINT
	return(status);
}
/*---------------------------------------------------------------------------*/
/** @brief 
    @return none
*/
static SYSTEM_STATUS HandleMsgResetDailyCap(const MANAGER_FLAGS *flags)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleMsgResetDailyCap)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	
	ATM_LOG_LOW_REPORT_0("'Reset Daily Cap' message received");
	switch(flags->loading_state)
	{
	case E_MANAGER_STATE_IDLE:
	case E_MANAGER_STATE_PREPARE:
	case E_MANAGER_STATE_PROCESSING:
	case E_MANAGER_STATE_FINALIZE:
	case E_MANAGER_STATE_RESTART:
	case E_MANAGER_STATE_CANCEL:
	case E_MANAGER_STATE_WAITING:
		/* reset daily caps */
		status=CAMPMAN_DB_UPDATER_ResetCampaignsDailyCaps();
		ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
		status=CAMPMAN_DAILY_CAP_ResetAlarm();
		ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
		break;
		
	default:
		ATM_LOG_WARNING_1("Undefined process for 'Reset Daily Cap' in state (%d)", flags->loading_state);
		break;
	}

	ATM_EXIT_POINT
	return(status);
}
/*---------------------------------------------------------------------------*/
/** @brief 
    @return none
*/
static SYSTEM_STATUS HandleMsgDailyCapTimeout(const MANAGER_FLAGS *flags)
/*---------------------------------------------------------------------------*/
{
    ATM_DEBUG_DEFINE_FUNC(HandleMsgDailyCapTimeout)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;

    ATM_LOG_LOW_REPORT_0("'Daily Cap Timeout' message received");

    status = CAMPMAN_DAILY_CAP_HandleDailyCapTimeout();
    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

    ATM_EXIT_POINT
	return(status);
}
/*---------------------------------------------------------------------------*/
/** @brief 
    @return none
*/
static SYSTEM_STATUS HandleMsgNewPromoModule(MANAGER_FLAGS *flags, const ATMLIB_MSG *msg)
{
    ATM_DEBUG_DEFINE_FUNC(HandleMsgNewPromoModule)
    CARMAN_RESOURCE_HANDLE resource_handle;
    SYSTEM_STATUS status = CAMPMAN_STATUS_OK;

    ATM_LOG_LOW_REPORT_0("'New Promo Module' message received");

    resource_handle = (CARMAN_RESOURCE_HANDLE)(msg->info.l[0]);

    /* Rename the file, remove the .tmp */
    status = CAMPMAN_RenameTempPromoFile();
    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
    ATM_LOG_LOW_REPORT_1("Rename file returned %d", status);

    /* Read the promo index table from the file */
    status = CAMPMAN_MANAGER_GetPromoIndexTable();
    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

    ATM_EXIT_POINT

    status = CARMAN_UpdateResourceUsers(resource_handle, false);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    return(status);
}
/*---------------------------------------------------------------------------*/
/** @brief 
    @return none
*/
static SYSTEM_STATUS HandleMsgNextCampaign(MANAGER_FLAGS *flags)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleMsgNextCampaign)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	
	ATM_LOG_LOW_REPORT_0("'Next Campaign' message received");
	switch(flags->loading_state)
	{
	case E_MANAGER_STATE_PREPARE:
	case E_MANAGER_STATE_PROCESSING:
		/* retrieve and process next campaign */
		status = CAMPMAN_ING_ProcessNextCollection();
		ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
		flags->loading_state = E_MANAGER_STATE_PROCESSING;
		break;

	case E_MANAGER_STATE_RESTART:
		/* do nothing */
		break;
		
	default:
		ATM_LOG_WARNING_1("Undefined process for 'next campaign message' in state (%d)", flags->loading_state);
		break;
	}

	ATM_EXIT_POINT
	return(status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return none
*/
static SYSTEM_STATUS HandleMsgRestarted(MANAGER_FLAGS *flags)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleMsgRestarted)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	
	ATM_LOG_LOW_REPORT_0("'Restarted' message received");
	switch(flags->loading_state)
	{
	case E_MANAGER_STATE_RESTART:
		/* retrieve and process next campaign */
		status = CAMPMAN_ING_ProcessNextCollection();
		ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
		flags->loading_state = E_MANAGER_STATE_PROCESSING;
		break;

	case E_MANAGER_STATE_PROCESSING:
		/* ignore - do nothing */
		break;
		
	default:
		ATM_LOG_WARNING_1("Undefined process for 'next campaign message' in state (%d)", flags->loading_state);
		break;
	}

	ATM_EXIT_POINT
	return(status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return none
*/
static SYSTEM_STATUS HandleMsgManifestError(MANAGER_FLAGS *flags)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleMsgManifestError)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	
	ATM_LOG_LOW_REPORT_0("'Manifest Error' message received");
	switch(flags->loading_state)
	{
	case E_MANAGER_STATE_PROCESSING:
		/* interrupt current process move to cancel state */
		status = CAMPMAN_ING_ProcessCanceled();
		flags->loading_state = E_MANAGER_STATE_CANCEL;
		break;
		
	default:
		ATM_LOG_WARNING_1("Undefined process for 'manifest error message' in state (%d)", flags->loading_state);
		break;
	}

	return(status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return none
*/static SYSTEM_STATUS HandleMsgEndOfManifest(MANAGER_FLAGS *flags)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleMsgEndOfManifest)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	
	ATM_LOG_LOW_REPORT_0("'End Of Manifest' message received");
	switch(flags->loading_state)
	{
	case E_MANAGER_STATE_PROCESSING:
		/* move to finalize state */
		status = CAMPMAN_ING_ProcessComplete();
        if (status == CAMPMAN_STATUS_DELETION_NOT_COMPLETED)
        {
    		flags->loading_state = E_MANAGER_STATE_PROCESSING;
        }
        else
        {
    		flags->loading_state = E_MANAGER_STATE_FINALIZE;
        }
        
		break;
		
	default:
		ATM_LOG_WARNING_1("Undefined process for 'end of manifest message' in state (%d)", flags->loading_state);
		break;
	}

	return(status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return none
*/static SYSTEM_STATUS HandleMsgCompleted(MANAGER_FLAGS *flags)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleMsgCompleted)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	
	ATM_LOG_LOW_REPORT_0("'Completed' message received");
	switch(flags->loading_state)
	{
	case E_MANAGER_STATE_FINALIZE:
		flags->loading_state = E_MANAGER_STATE_IDLE;
		break;
	
	case E_MANAGER_STATE_CANCEL:
		flags->loading_state = E_MANAGER_STATE_WAITING;
		break;
		
	default:
		ATM_LOG_WARNING_1("Undefined process for 'completed message' in state (%d)", flags->loading_state);
		break;
	}
	return(status);
}

/*-----------------------------------------------------------------------------------------*/
/** @brief function is used to change the state of the loading state to process the next campaign module if any
    @return CAMPMAN_STATUS_OK if sucessful*/
/*-----------------------------------------------------------------------------------------*/
static SYSTEM_STATUS HandleMsgCmpModule(MANAGER_FLAGS *flags)
{
    ATM_DEBUG_DEFINE_FUNC(HandleMsgCmpModule)
    SYSTEM_STATUS status = CAMPMAN_STATUS_OK;

    ATM_LOG_LOW_REPORT_1("'End Of Campaign module' message received, flag state = %d",flags->loading_state);

    switch(flags->loading_state)
    {
    case E_MANAGER_STATE_PROCESSING:
        /* move to idle state to process next module */
        flags->loading_state = E_MANAGER_STATE_IDLE;
        break;
        
    default:
        ATM_LOG_WARNING_1("Undefined process for 'end of campaign module' in state (%d)", flags->loading_state);
        break;
    }

    return(status);

}

/*-----------------------------------------------------------------------------------------*/
/** @brief function is used to abort the current manifest processing when new manifest arrived with AC changes
    @return CAMPMAN_STATUS_OK if sucessful*/
/*-----------------------------------------------------------------------------------------*/
static SYSTEM_STATUS HandleMsgCurrentManifestProcessingAbort(MANAGER_FLAGS *flags)
{
    ATM_DEBUG_DEFINE_FUNC(HandleMsgCurrentManifestProcessingAbort)
    SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
    SYSTEM_STATUS carman_msg_status;
    ATMLIB_MSG msg;

    status = CAMPMAN_ING_ProcessAbort();
    Flags.loading_state = E_MANAGER_STATE_IDLE;

    ATM_LOG_LOW_REPORT_0("Send message to carman thread for start processing the new campaigns");

   /* Send message to Carman thread for initiating the next manifest processing */
    msg.msg_class = E_CARMAN_MSG_CLASS_MGR;
    msg.type = E_CARMAN_MGR_MSG_TYPE_ABORT_MANIFEST_PROCESSING;

   carman_msg_status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
   ATM_XDEBUG_CHECK_P(carman_msg_status, ATM_STATUS_OK);

    return(status);
}


/*EOF*/




