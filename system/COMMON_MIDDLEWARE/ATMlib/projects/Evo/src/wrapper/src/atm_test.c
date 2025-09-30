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
#include "atm_test.h"
#include "atmlib_api.h"
#include "atm_debug.h"
#include "atmlib_mpl_ca_data.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @brief ATM Message types */
#define E_ATM_MSG_CLASS_INVALID                     0U
#define E_ATM_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST    1U
#define E_ATM_MSG_CLASS_COMPLETE_RUN_LEVEL_REQUEST  2U
#define E_ATM_MSG_CLASS_REQUEST_SHUTDOWN            3U
/*Added this define to Enable PMON and SMON Debug verification code.
  By default this define is disabled because everytime no need to verify the PMON and SMON prints
  Uncomment this define whenever the verification is required*/
#if 0
#define ENABLE_ATM_TEST_PMON_SMON_DEBUG_VERIFICATION
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
#ifdef ENABLE_ATM_TEST_PMON_SMON_DEBUG_VERIFICATION
static void ATM_Test_Verify_PMON_Debugs(void);
static void ATM_Test_Verify_SMON_Debugs(void);
#endif /*ENABLE_ATM_TEST_PMON_SMON_DEBUG_VERIFICATION*/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
/*===========================================================================*/

#ifdef ENABLE_ATM_TEST_PMON_SMON_DEBUG_VERIFICATION
/*
** Test function to verify the PMON debug prints
** return void
*/
static void ATM_Test_Verify_PMON_Debugs(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATM_Test_Verify_PMON_Debugs);

    ATM_LOG_LOW_REPORT_0("Verify ATM PMON Debug Prints..");

    /*Total Number of PMON Debugs in ATM = 25 (see atm_debug.h)
      Call all PMONs and make sure all prints are coming in the Logs*/
    ATM_LOG_MIL_DYNAMIC_START_RULE_EVAL(1);
    ATM_LOG_MIL_DYNAMIC_RESULT_RULE_EVAL(1,1,1,1,1);
    ATM_LOG_MIL_DYNAMIC_END_RULE_EVAL(1,1);
    ATM_LOG_MIL_DYNAMIC_END_RULE_EVAL_1(1,1,1);
    ATM_LOG_MIL_DYNAMIC_MANIFEST_ARRIVED();
    ATM_LOG_MIL_DYNAMIC_MANIFEST_PROCESSED(1,1,1,1);
    ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_BOOKED(1);
    ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_COMPLETED(1);
    ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_COMPLETED1(1,1);
    ATM_LOG_MIL_DYNAMIC_CAMPAIGN_INFO_1(1,1,1,1);
    ATM_LOG_MIL_DYNAMIC_CAMPAIGN_REJECTED(1,1);
    ATM_LOG_MIL_DYNAMIC_DAILY_CAP_UPDATE(1,1);
    ATM_LOG_MIL_DYNAMIC_HOUSEHOLD_CAP_UPDATE(1,1);
    /*This PMON print will be NULL as there is no macro defined for this in diag_pmon.h (Fusion also same behaviour)*/
    ATM_LOG_MIL_DYNAMIC_REPORT_EVENT(1,1,1,1,1);
    ATM_LOG_MIL_DYNAMIC_CAMPAIGN_INFO_2(1,1,1,1,1);
    ATM_LOG_MIL_DYNAMIC_HOUSEHOLD_SPACING_UPDATE(1,"Date");
    ATM_LOG_MIL_DYNAMIC_PROFILE_CA_ATRIB_REGION_BIT_UPDATE();
    ATM_LOG_MIL_DYNAMIC_PROFILE_CA_ATRIB_SERVICE_UPDATE();
    ATM_LOG_MIL_DYNAMIC_INACTIVE_CAPPING_STARTED(1,1);
    ATM_LOG_MIL_DYNAMIC_INACTIVE_CAPPING_STOPPED(1,1);
    ATM_LOG_MIL_DYNAMIC_INACTIVE_CAPPING_DISABLED(1);
    ATM_LOG_MIL_DYNAMIC_INACTIVE_CAPPING_CONFIG(1,DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_FEATURE_ENABLED,DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_PRIMARY);
    ATM_LOG_MIL_DYNAMIC_RULE_EVAL_NOSUBST(1,ATM_LOG_MIL_DYNAMIC_RULE_EVAL_LIVE_CAMPAIGN);
    ATM_LOG_MIL_DYNAMIC_SUBSTPROMO_DOWNLOAD_START();
    ATM_LOG_MIL_DYNAMIC_SUBSTPROMO_DOWNLOAD_END(1,1);
}

/*
** Test function to verify the SMON debug prints
** return void
*/
static void ATM_Test_Verify_SMON_Debugs(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATM_Test_Verify_SMON_Debugs);

    ATM_LOG_LOW_REPORT_0("Verify ATM SMON Debug Prints..");

    /*Total Number of SMON Debugs in ATM = 40 (2 duplicates)
      see ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGNS_OVER_HOUSEHOLD_CAP_PLAYBACK
          ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGNS_OVER_DAILY_CAP_PLAYBACK in asm_debug.h)
      Call all SMONs and make sure all the prints are coming in the Logs*/
    ATM_LOG_MIL_DYNAMIC_PROFILE_MODULE_RECEIVED(1,1);
    ATM_LOG_MIL_DYNAMIC_PROFILE_ADT_PROCESSED(1,1);
    ATM_LOG_MIL_DYNAMIC_PROFILE_TPT_PROCESSED(1,1);
    ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_PROCESSING_START(1);
    ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_VERSION_COMPARISON(1,1);
    ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_NVRAM_WRITE_FAIL(1);
    ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_NVRAM_READ_FAIL(1);
    ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_RECEIVED(1);
    ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_STORE_ATRIB(1,1,1);
    ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_PROCESSED(1,1);
    ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_REQUESTED(1,1);
    ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_TOT_REQUESTED(1,1);
    ATM_LOG_MIL_DYNAMIC_MANIFEST_START(1);
    ATM_LOG_MIL_DYNAMIC_MANIFEST_CAMPAIGN_MODULE_START(1);
    ATM_LOG_MIL_DYNAMIC_MANIFEST_CAMPAIGN_MODULE_END(1,1,1,1,1);
    ATM_LOG_MIL_DYNAMIC_MANIFEST_MODULE_SUMMARY_START(1);
    ATM_LOG_MIL_DYNAMIC_MANIFEST_QUOTA_PROCESS(1,1,1,1);
    ATM_LOG_MIL_DYNAMIC_MANIFEST_MODULE_SUMMARY_END(1,1);
    ATM_LOG_MIL_DYNAMIC_MANIFEST_PASS_2_PROCESS_START(1);
    ATM_LOG_MIL_DYNAMIC_MANIFEST_PASS_2_PROCESS_END(1,1,1);
    ATM_LOG_MIL_DYNAMIC_MANIFEST_END(1,1,1,1);
    ATM_LOG_MIL_DYNAMIC_MANIFEST_CR_METHOD_EXCEPTION(1,1);
    ATM_LOG_MIL_DYNAMIC_MANIFEST_CR_DATE_TIME_EXCEPTION(1,1,1);
    ATM_LOG_MIL_DYNAMIC_MANIFEST_CR_NO_INSTANCE_EXCEPTION(1);
    ATM_LOG_MIL_DYNAMIC_MANIFEST_CR_NO_UNIQUE_ORDER(1,1,1);
    ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGN_BLACKLISTED(1,1);
    ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGN_CLASHGROUP(1,1);
    ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGNS_OVER_HOUSEHOLD_CAP_PLAYBACK(1);
    ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGNS_OVER_DAILY_CAP_PLAYBACK(1);
    ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGN_HOUSEHOLD_CAP(1,1);
    ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGN_DAILY_CAP(1,1);
    ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGN_SPACING_CAP(1,1);
    ATM_LOG_MIL_DYNAMIC_SPLICING_DURATION_MISMATCH(1,1);
    ATM_LOG_MIL_DYNAMIC_SPLICING_FORMAT_MISMATCH(1,1);
    ATM_LOG_MIL_DYNAMIC_SPLICING_SELECTED_INSTANCE_INFO(1,1,1);
    ATM_LOG_MIL_DYNAMIC_SPLICING_ASSET_IMPRESSION_FLAG(1,1,1);
    ATM_LOG_MIL_DYNAMIC_SPLICING_INACTIVITY_CAP_VALUE(1,1);
    ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGNS_HITTING_INACTIVITY(1,1,1);
}
#endif /*ENABLE_ATM_TEST_PMON_SMON_DEBUG_VERIFICATION*/

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS ATM_TEST_RunLevelRequestTrigger(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATM_TEST_RunLevelRequestTrigger)
    SYSTEM_STATUS status = ATM_STATUS_OK;
    ATM_RUN_LEVEL_REQUEST_STATE ATM_LastRunLevelState;

    ATM_LastRunLevelState = E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE;
    ATM_TEST_SetCurrentRunLevelState(E_ATM_RUN_LEVEL_REQUEST_STATE_TEST_TRIGGER,ATM_LastRunLevelState);

    status = ATM_TEST_SendMessage(E_ATM_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST, E_ATM_RUN_LEVEL_REQUEST_STATE_TEST_TRIGGER);
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "Failed to send message", status);

    ATM_EXIT_POINT
    return status;
}

/*  API to trigger ATM required APIs, which are calling from other components in Fusion during Init */
SYSTEM_STATUS ATM_TEST_CallbackHandling(ATM_RUN_LEVEL_REQUEST_STATE run_level_request)
{
    ATM_DEBUG_DEFINE_FUNC(ATM_TEST_CallbackHandling)
    SYSTEM_STATUS status = ATM_STATUS_OK;

    ATM_LOG_FN_ENTRY();

    ATM_LOG_LOW_REPORT_0("ATM_API_Init Start...");

    ATM_API_Init( );

    ATM_LOG_LOW_REPORT_0("ATM_TEST_SendClientsNotifications Start...")

    ATM_TEST_SendClientsNotifications(E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_CARD_CHANGED);

    /* Send Message to ATMlib after 30 seconds */
    sleep(30);

#ifdef ENABLE_ATM_TEST_PMON_SMON_DEBUG_VERIFICATION
    /*Verify PMON and SMON Debug Prints*/
    ATM_Test_Verify_PMON_Debugs();
    ATM_Test_Verify_SMON_Debugs();
#endif /*ENABLE_ATM_TEST_PMON_SMON_DEBUG_VERIFICATION*/

    status = ATM_TEST_SendMessage(E_ATM_MSG_CLASS_COMPLETE_RUN_LEVEL_REQUEST, E_ATM_RUN_LEVEL_REQUEST_STATE_TEST_TRIGGER );
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    ATM_EXIT_POINT

    return status;
}


/*---------------------------------------------------------------------------*/
void ATM_TEST_SendClientsNotifications(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE notify_type)
{
    ATM_DEBUG_DEFINE_FUNC(ATM_TEST_SendClientsNotifications)
    SYSTEM_STATUS status = ATM_STATUS_OK;

    ATM_LOG_FN_ENTRY();

    ATM_TEST_ATMLib_CallbackGetCaDataChangedNotify(notify_type);

    ATM_TEST_ATMLib_CallbackDiskState(E_ATMLIB_MPL_DISK_MAN_STATE_IDLE);

    ATM_TEST_ATMLib_CallbackDiskState(E_ATMLIB_MPL_DISK_MAN_STATE_ACTIVE);

/* Not required for now */
/*    ATM_TEST_DPE_Manager_CallbackGetCaDataChangedNotify(notify_type); */

    ATM_EXIT_POINT

    return status;
}

/*---------------------------------------------------------------------------*/


