/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iris-sdk
*  Task/Module Name    :  iris-test-framework
*  File Name           :  iris-test-framework.c
*  Originated          :
*  Description         :
*
******************************************************************************/


/* EMS headers files*/
#include "ems_common.h"
#include "ems_atm_api.h"
#include "ems_asset_state_api.h"
#include "ems_ldai_cmp_process.h"
#include "ems_ldai_manifest_changes_api.h"
#include "ems_sanity_check_api.h"
#include "ems_srv_substitution.h"
#include "ems_dai_sdk_sanity.h"

/* IRIS TEST FRAMEWORK Interfaces being implemented by this file */
#include "iris-test-framework.h"
#ifdef ENABLE_IRIS_TEST_FRAMEWORK
#include "ems_itf.h"
#endif /* ENABLE_IRIS_TEST_FRAMEWORK */

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/*@brief macro to control test framework debugs, uncomment this to enable debugs*/
//#define ENABLE_TEST_FW_DEBUGS

#ifdef ENABLE_TEST_FW_DEBUGS
#define PRINT_TEST_FRAMEWORK(msg...)    printf(msg)
#else
#define PRINT_TEST_FRAMEWORK(msg...)
#endif /* ENABLE_TEST_FW_DEBUGS */

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

#ifdef ENABLE_TEST_FW_DEBUGS
static char *dai_sdk_run_level_state[] = {
                                            "NONE",
                                            "INIT",
                                            "PREPARE",
                                            "ACTIVE",
                                            "PVR",
                                            "SHUTDOWN"};

static char *ad_target_run_state[] = {
                                            "NONE",
                                            "INIT",
                                            "PREPARE",
                                            "ACTIVE",
                                            "PVR",
                                            "STANDBY",
                                            "SHUTDOWN",
                                            "LOWPOWER",
                                            "TEST_TRIGGER"};

static char *asset_state_string[] = {
                                            "UNKNOWN",
                                            "REQUESTED",
                                            "BOOKED",
                                            "DOWNLOADED",
                                            "FAILED",
                                            "SUSPENDED",
                                            "CANCELLED",
                                            "DELETED"};

static char *session_type_string[] = {
                                            "NONE",
                                            "LIVE",
                                            "PLAYBACK"};

static char *viewing_event_type_string[] = {
                                                "NONE",
                                                "START",
                                                "STOP",
                                                "SPEED_CHANGE",
                                                "FAILED",
                                                "EXCEPTION",
                                                "LIVE_CAMPAIGN",
                                                "INACTIVE_NOW_CAPPED"};

static char *asset_type_string[] = {
                                        "NONE",
                                        "SA",
                                        "MAIN"};

static char *manifest_data_type_string[] = {
                                                "NONE",
                                                "ADT",
                                                "CMP",
                                                "PAM"};

static char *cmp_process_string[] = {
                                                "UNKNOWN",
                                                "STARTED",
                                                "COMPLETED"};
#endif /* ENABLE_TEST_FW_DEBUGS */

#ifdef ENABLE_IRIS_TEST_FRAMEWORK
static IRIS_TEST_FRAMEWORK_ProbeMsgListener f_dai_itf_mpl_probe_cb = NULL;
#endif /* ENABLE_IRIS_TEST_FRAMEWORK */

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

#ifdef ENABLE_IRIS_TEST_FRAMEWORK
/*****************************************************************************
 *  Function Name : iris_test_framework_ProbeMsgCb
 ****************************************************************************/
/**
 *  @brief      Callback Function to Notify MW Probe Message Data to it's client
 *
 *  @param[out] char pointer probe message
 *
 *  @retval     void
 ****************************************************************************/
static void iris_test_framework_ProbeMsgCb(char *probe_msg, E_IRIS_TEST_FW_MW_EVENT mw_event)
{
    if(f_dai_itf_mpl_probe_cb != NULL)
    {
        f_dai_itf_mpl_probe_cb(probe_msg, (E_IRIS_TEST_FW_MW_EVENT)mw_event);
    }
}
#endif /* ENABLE_IRIS_TEST_FRAMEWORK */

/*****************************************************************************
 *  Function Name : IRIS_TEST_FRAMEWORK_SendMessage
 ****************************************************************************/
/**
 * @brief Send events to IRIS_TEST_FRAMEWORK component.
 *
 * All clients should call this interface for passing the required functional events.
 *
 *  \param[in] event_msg - This param is common payload structure for all client to post the event.
 *                         client must set the msg_class element value properly
 *                         to idendify the events in IRIS TEST FRAME WORK LAYER
 *
 *  @retval # void.
 */

void IRIS_TEST_FRAMEWORK_SendMessage(IRIS_TEST_FW_MSG event_msg)
{
    EMS_SRV_MSG     msg={0};

    PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> IRIS TEST FRAME WORK RECEIVED MESSAGE CLASS =%u\n",__FILE__,__func__,__LINE__,event_msg.msg_class);

    switch (event_msg.msg_class)
    {

        case E_IRIS_TEST_FW_CLASS_AD_TARGET_RUN_LEVEL_STATE:
        {
             if (event_msg.info.run_level_info.run_state < E_IRIS_TEST_FW_CLIENT_RUN_LEVEL_STATE_LAST)
             {
                 PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> AD TARGET RUN_LEVEL_STATE[%s]\n",__FILE__,__func__,__LINE__,ad_target_run_state[event_msg.info.run_level_info.run_state]);
                 EMS_SRV_SET_ATMCompStatus(event_msg.info.run_level_info.run_state);
             }
             else
             {
                 PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> INVLAID TARGET RUN_LEVEL_STATE[%u]\n",__FILE__,__func__,__LINE__,event_msg.info.run_level_info.run_state);
             }
        }
        break;

        case E_IRIS_TEST_FW_CLASS_ASSET_STATE:
        {
            /*Set asset status info in EMS handling*/
            EMS_SRV_Set_AssetInfo(event_msg.info.asset_state_info.upid,
                                         event_msg.info.asset_state_info.asset_state,
                                          event_msg.info.asset_state_info.asset_status );

            if(EMS_SRV_Get_IsAssetVerificationRequested())
            {
                if (event_msg.info.asset_state_info.asset_state < E_IRIS_TEST_FW_ASSET_STATE_LAST_VALUE)
                {
                    PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> ASSET_STATE Info UPID[%u] asset_state[%s]\n",__FILE__,__func__,__LINE__, event_msg.info.asset_state_info.upid, asset_state_string[event_msg.info.asset_state_info.asset_state]);
                    msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_ASSET_STATE;
                    msg.info.ems_asset_state_info.asset_state = event_msg.info.asset_state_info.asset_state;
                    msg.info.ems_asset_state_info.upid = event_msg.info.asset_state_info.upid;
                    EMS_SRV_SendMessage(&msg);
                }
                else
                {
                    PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> INVLAID ASSET STATE[%u]\n",__FILE__,__func__,__LINE__,event_msg.info.asset_state_info.asset_state);
                }
            }
        }
        break;

        case E_IRIS_TEST_FW_CLASS_SUBSTITUTION:
        {
            if(EMS_SRV_LDAI_Get_IsSubVerificationRequested())
            {
                if ((event_msg.info.ad_info.reportSessionType < (uint32_t)E_IRIS_TEST_FW_ASSET_STATE_LAST_VALUE) &&\
                    (event_msg.info.ad_info.viewingEventType < (uint32_t)E_IRIS_TEST_FW_VIEWING_EVENT_TYPE_LAST) &&\
                     (event_msg.info.ad_info.asset_type < (uint32_t)E_IRIS_TEST_FW_ASSET_TYPE_LAST ))
                {
                    PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> SUBSTITUTION INFO Received:sessiontype=[%s],nViewingEventType=[%s],nAssettype=[%s]\n",__FILE__,__func__,__LINE__,
                                                                   session_type_string[event_msg.info.ad_info.reportSessionType],
                                                                   viewing_event_type_string[event_msg.info.ad_info.viewingEventType],
                                                                   asset_type_string[event_msg.info.ad_info.asset_type]);
                    if ( event_msg.info.ad_info.asset_type == E_IRIS_TEST_FW_ASSET_TYPE_SA )
                    {
                        PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> SA UPID=%u AvailID=%u CmpID=%u Offset=%d Loc=%u speed[%d]OperSig[%d]ErrReason[%u]\n",__FILE__,__func__,__LINE__,
                                                                        event_msg.info.ad_info.nAdInstanceID,
                                                                        event_msg.info.ad_info.nAvailID,
                                                                        event_msg.info.ad_info.nCampaignID,
                                                                        event_msg.info.ad_info.nAssetStartOffset,
                                                                        event_msg.info.ad_info.nSourceLocator,
                                                                        event_msg.info.ad_info.nSpeed,
                                                                        event_msg.info.ad_info.nOperatorSignaling,
                                                                        event_msg.info.ad_info.nReason);
                    }

                    /*Fill Common values for both MAIN and SA Assets*/
                    msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_SUBSTITUTION;
                    msg.info.ems_ad_info.asset_type = event_msg.info.ad_info.asset_type;
                    msg.info.ems_ad_info.viewingEventType = event_msg.info.ad_info.viewingEventType;
                    msg.info.ems_ad_info.reportSessionType = event_msg.info.ad_info.reportSessionType;
                    msg.info.ems_ad_info.nServiceInfo.m_onid = event_msg.info.ad_info.nServiceInfo.m_onid;
                    msg.info.ems_ad_info.nServiceInfo.m_tsid = event_msg.info.ad_info.nServiceInfo.m_tsid;
                    msg.info.ems_ad_info.nServiceInfo.m_sid = event_msg.info.ad_info.nServiceInfo.m_sid;

                    /*Fill the EMS structure with the values from asset_info*/
                    if(event_msg.info.ad_info.asset_type == E_IRIS_TEST_FW_ASSET_TYPE_SA)
                    {
                        msg.info.ems_ad_info.asset_type = event_msg.info.ad_info.asset_type;
                        msg.info.ems_ad_info.viewingEventType = event_msg.info.ad_info.viewingEventType;
                        msg.info.ems_ad_info.nAvailID = event_msg.info.ad_info.nAvailID;
                        msg.info.ems_ad_info.nAdInstanceID = event_msg.info.ad_info.nAdInstanceID;
                        msg.info.ems_ad_info.nCampaignID = event_msg.info.ad_info.nCampaignID;
                        msg.info.ems_ad_info.nSourceLocator = event_msg.info.ad_info.nSourceLocator;
                        msg.info.ems_ad_info.nAssetStartOffset = event_msg.info.ad_info.nAssetStartOffset;
                        msg.info.ems_ad_info.nSpeed = event_msg.info.ad_info.nSpeed;
                        msg.info.ems_ad_info.nOperatorSignaling = event_msg.info.ad_info.nOperatorSignaling;
                        msg.info.ems_ad_info.nReason = event_msg.info.ad_info.nReason;

                    }
                    EMS_SRV_SendMessage(&msg);
                }
                else
                {
                    PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> INVLAID AD INFO Session[%u]viewing[%u]asset_type[%u]\n",__FILE__,__func__,__LINE__,event_msg.info.ad_info.reportSessionType,
                                                                              event_msg.info.ad_info.viewingEventType,
                                                                              event_msg.info.ad_info.asset_type);
                }
            }
        }
        break;

        case E_IRIS_TEST_FW_CLASS_MANIFEST_VERSION_CHANGES:
        {
            if ( true == EMS_SRV_LDAI_IS_ManifestVersionChangeRequested())
            {
                if (event_msg.info.manifest_version_info.manifest_data < E_IRIS_TEST_FW_MANIFEST_DATA_LAST)
                {
                    PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> manifest_data_type[%s] Old_Version[%d] New_Version[%d]\n",__FILE__,__func__,__LINE__,

                                                              manifest_data_type_string[event_msg.info.manifest_version_info.manifest_data],
                                                              event_msg.info.manifest_version_info.Old_Version,
                                                              event_msg.info.manifest_version_info.New_Version);

                    msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_MANIFEST_VERSION_CHANGES;
                    msg.info.ems_manifest_version_info.manifest_data = event_msg.info.manifest_version_info.manifest_data;
                    msg.info.ems_manifest_version_info.New_Version =   event_msg.info.manifest_version_info.Old_Version;
                    msg.info.ems_manifest_version_info.Old_Version = event_msg.info.manifest_version_info.New_Version;
                    EMS_SRV_SendMessage(&msg);
                }
                else
                {
                    PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> INVLAID MANIFEST DATA [%u]\n",__FILE__,__func__,__LINE__,event_msg.info.manifest_version_info.manifest_data);
                }
            }
        }
        break;

        case E_IRIS_TEST_FW_CLASS_CMP_PROCESS:
        {

             EMS_SRV_CMP_PROCESS_INFO cmp_process_info = {0};

             if (event_msg.info.cmp_process_info.state < E_IRIS_TEST_FW_CMP_PROCESS_LAST_VALUE)
             {
                  /*Set CMP Process Info*/
                  cmp_process_info.state = event_msg.info.cmp_process_info.state;
                  cmp_process_info.module_ver = event_msg.info.cmp_process_info.module_ver;
                  cmp_process_info.cmp_total = event_msg.info.cmp_process_info.cmp_total;
                  cmp_process_info.cmp_slctd = event_msg.info.cmp_process_info.cmp_slctd;
                  cmp_process_info.assets_booked = event_msg.info.cmp_process_info.assets_booked;
                  cmp_process_info.assets_deleted = event_msg.info.cmp_process_info.assets_deleted;
                  EMS_SRV_Set_CmpProcessInfo(&cmp_process_info);

                  /*Send Msg to EMS only if EMS test is requested CMP Process states*/
                  if(EMS_SRV_Get_IsCmpProcessVerifyRequested())
                  {
                      msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_CMP_PROCESS;
                      msg.info.ems_cmp_process_info.state          = cmp_process_info.state;
                      msg.info.ems_cmp_process_info.module_ver     = cmp_process_info.module_ver;
                      msg.info.ems_cmp_process_info.cmp_total      = cmp_process_info.cmp_total;
                      msg.info.ems_cmp_process_info.cmp_slctd      = cmp_process_info.cmp_slctd;
                      msg.info.ems_cmp_process_info.assets_booked  = cmp_process_info.assets_booked;
                      msg.info.ems_cmp_process_info.assets_deleted = cmp_process_info.assets_deleted;
                      EMS_SRV_SendMessage(&msg);
                  }

                  PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> CMP PROCESS INFO state[%s]\n",__FILE__,__func__,__LINE__, cmp_process_string[event_msg.info.cmp_process_info.state]);
                  if ( event_msg.info.cmp_process_info.state == E_IRIS_TEST_FW_CMP_PROCESS_COMPLETED )
                  {
                       PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> CMP PROCESS INFO d-module-cplt=%d,d-mnfst-cmpgns-slctd=%d"
                                                 "d-mnfst-cmpgns-ttl=%d,d-mnfst-assets-booked=%d"
                                                 "d-mnfst-assets-deleted=%d\n",__FILE__,__func__,__LINE__,
                                                  event_msg.info.cmp_process_info.module_ver,
                                                  event_msg.info.cmp_process_info.cmp_slctd,
                                                  event_msg.info.cmp_process_info.cmp_total,
                                                  event_msg.info.cmp_process_info.assets_booked,
                                                  event_msg.info.cmp_process_info.assets_deleted);
                  }
             }
             else
             {
               PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> INVLAID CMP PROCESS DATA [%u]\n",__FILE__,__func__,__LINE__,event_msg.info.cmp_process_info.state);
             }

        }
        break;

        case E_IRIS_TEST_FW_CLASS_SDK_RUN_LEVEL_REQUEST_STATE:
        {
             if ( event_msg.info.dai_sdk_run_level_info.dai_sdk_run_state < E_IRIS_TEST_FW_SDK_RUN_LEVEL_REQUEST_STATE_LAST )
             {
                 PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> DAI-SDK RUN_LEVEL_REQUEST STATE[%s]\n",__FILE__,__func__,__LINE__, dai_sdk_run_level_state[event_msg.info.dai_sdk_run_level_info.dai_sdk_run_state]);
                 EMS_SRV_SET_DAISDKRunlevelStatus( event_msg.info.dai_sdk_run_level_info.dai_sdk_run_state);
             }
             else
             {
                 PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> INVLAID DAI-SDK RUN LEVEL REQUEST STATE[%u]\n",__FILE__,__func__,__LINE__,event_msg.info.dai_sdk_run_level_info.dai_sdk_run_state);
             }
        }
        break;

        case E_IRIS_TEST_FW_CLASS_MODULE_STATISTICS:
        {
            if((event_msg.info.module_statistics_info.type > E_IRIS_TEST_FW_MODULE_TYPE_UNKNOWN) &&
               (event_msg.info.module_statistics_info.type < E_IRIS_TEST_FW_MODULE_TYPE_LAST_VALUE))
            {
                EMS_SRV_LDAI_MODULE_STATISTICS_INFO statistics_info= {0};
                PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> MODULE STATISTICS Type[%d] Ver[%d] Len[%d]\n",__FILE__,__func__,__LINE__,event_msg.info.module_statistics_info.type,
                                                                                       event_msg.info.module_statistics_info.version,
                                                                                       event_msg.info.module_statistics_info.length);
                statistics_info.type = event_msg.info.module_statistics_info.type;
                statistics_info.version = event_msg.info.module_statistics_info.version;
                statistics_info.length = event_msg.info.module_statistics_info.length;
                EMS_SRV_Update_SubModulesStatisticsInfo(statistics_info);
            }
            else
            {
                PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> UNKNOWN MODULE TYPE[%d]\n",__FILE__,__func__,__LINE__,event_msg.info.module_statistics_info.type);
            }
        }
        break;

        default:
        {
            PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> NOT VLAID EMS MODULE EVENT [%u]\n",__FILE__,__func__,__LINE__,event_msg.msg_class);
        }
    }
}

#ifdef ENABLE_IRIS_TEST_FRAMEWORK
/*****************************************************************************
 *  Function Name : IRIS_TEST_FRAMEWORK_IsServiceRunning
 ****************************************************************************/
 /*!
 *  @brief      Check Service component is running from the Middleware and returns true if it is running
 *
 *  @param[in]  none
 *
 *  @retval     #true if service component is running
 *  @retval     #false if service component is not running
 *
 ****************************************************************************/
bool IRIS_TEST_FRAMEWORK_IsServiceRunning(void)
{
    return EMS_ITF_IsServiceRunning();
}

/*****************************************************************************
 *  Function Name : IRIS_TEST_FRAMEWORK_GetDeviceEventMsg
 ****************************************************************************/
/**
 *  @brief Get the Message of given event
 *
 *  @param[in]  event      - device event from E_IRIS_TEST_FW_DEVICE_EVENT enum
 *  @param[in]  msg_length - max length of the message
 *  @param[out] msg        - char pointer message
 *
 *  @retval void
 *
 ****************************************************************************/
void IRIS_TEST_FRAMEWORK_GetDeviceEventMsg(E_IRIS_TEST_FW_DEVICE_EVENT event, uint32_t msg_length, char* msg)
{

    if((msg_length > 0) && (msg != NULL) &&
       (event > E_IRIS_TEST_FW_DEVICE_EVENT_UNDEF) &&
       (event < E_IRIS_TEST_FW_DEVICE_EVENT_LAST))
    {
        EMS_ITF_GetDeviceEventMsg((E_EMS_ITF_DEVICE_EVENT)event, msg_length, msg);
    }
    else
    {
        PRINT_TEST_FRAMEWORK("M:%s F:%s: L:%u> Invalid Params..!! \n",__FILE__,__func__,__LINE__);
    }
}

/*****************************************************************************
 *  Function Name : IRIS_TEST_FRAMEWORK_ResetTestData
 ****************************************************************************/
/**
 *  @brief      Reset Test Data such as Removing Blocked Channel List and Removing Fav channels
 *
 *  @param[in]  none
 *
 *  @retval     void
 ****************************************************************************/
void IRIS_TEST_FRAMEWORK_ResetTestData(void)
{
    EMS_ITF_ResetTestData();
}

/*****************************************************************************
 *  Function Name : IRIS_TEST_FRAMEWORK_RegisterMWProbeMsgCb
 ****************************************************************************/
/**
 *  @brief      Register a callback function to start notify middleware probe messages
 *
 *  @param[out] char pointer probe message
 *
 *  @retval     void
 ****************************************************************************/
void IRIS_TEST_FRAMEWORK_RegisterMWProbeMsgCb(IRIS_TEST_FRAMEWORK_ProbeMsgListener mw_probe_cb)
{
    if(mw_probe_cb != NULL)
    {
        f_dai_itf_mpl_probe_cb = mw_probe_cb;
        EMS_ITF_RegisterMWProbeMsgCb(iris_test_framework_ProbeMsgCb);
    }
}

/*****************************************************************************
 *  Function Name : IRIS_TEST_FRAMEWORK_UnRegisterMWProbeMsgCb
 ****************************************************************************/
/**
 *  @brief      UnRegister a callback function to stop notify middleware probe messages
 *
 *  @param[out] char pointer probe message
 *
 *  @retval     void
 ****************************************************************************/
void IRIS_TEST_FRAMEWORK_UnRegisterMWProbeMsgCb(void)
{
    f_dai_itf_mpl_probe_cb = NULL;
    EMS_ITF_UnRegisterMWProbeMsgCb();
}
#endif /* ENABLE_IRIS_TEST_FRAMEWORK */
