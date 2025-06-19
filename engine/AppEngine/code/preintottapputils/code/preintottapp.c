/************************ *****************************************************
 *                                                                            *
 * Copyright (c) Synamedia Limited 2020                                       *
 *                                                                            *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                            *
 *                                                                            *
 * The copyright of this code and related documentation together with         *
 * any other associated intellectual property rights are vested in            *
 * Synamedia Limited and may not be used except in accordance with the terms  *
 * of the licence that you have entered into with Synamedia Limited.          *
 * Use of this material without an express license from Synamedia Limited     *
 * shall be an infringement of copyright and any other intellectual           *
 * property rights that may be incorporated with this material.               *
 *                                                                            *
 ******************************************************************************
 *
 *  Project Name          : AppEngine
 *  Task/Module Name      : Pre-integrated OTT Application
 *  File Name             : preintottapp.c
 *  Author                : kandasamy muthusamy
 *  Originated            :
 *
 *  Description           : App Engine interface for Pre-Integrated OTT App
 *                          Functionalities
 *
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $ Revision:   1.0 $Author:  kandasamy muthusamy  $Date: 26-May-2020 $
 *
 *****************************************************************************/
#include <stdbool.h>
#include "type.h"
#include "device.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apidld.h"
#include "apicontext.h"
#include "apidlddg.h"
#include "apicagen.h"
#include "ucos.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "provision_api.h"
#include "diagnostics.h"
#include "http_api_async.h"
#include "http_client.h"
#include "vws_common.h"
#include "vwsc_common.h"
#include "mgwclient.h"
#include "hdisys.h"
#include "sysutils.h"
#include "systemutil_json.h"
#include "vws_ref_error.h"
#include "apirtc.h"

#include "preintottapp.h"
#if defined (ENABLE_NOTIFICATION_SERVICES_SUPPORT) && defined (ENABLE_REF_API_SUPPORT)
#include "system_common.h"
#include "settings_tms.h"
#endif
#include <nds/xapp_helper_properties.h>

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "parental.h"
#include "apicagen.h"
#include "videoguard.h"
#include "provision_api.h"
#include "safe_lib.h"
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)            EPGE_PREINTOTTAPP_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifndef PREINTOTTAPP_RESET_RESPONSE_TIMEOUT
#define PREINTOTTAPP_RESET_RESPONSE_TIMEOUT              (5 * 100)
#endif

#ifndef MAX_STB_PROPERTY_DATA_LENGTH
#define MAX_STB_PROPERTY_DATA_LENGTH    (16)
#endif

typedef struct _PREINTOTTAPPS_SOFTWARE_VERSION_CACHE_DATA
{
    PREINTOTTAPPS_SOFTWARE_VERSION_CACHE_STATUS cache_status;
    ULONG timer_id;
    USHORT cache_interval;
    USHORT retry_max_count;
    USHORT retry_index;
    USHORT retry_interval;
    SYSTEMUTIL_JSON_Item json_obj;
    SYSTEMUTIL_CTX_Context json_ctx;
} PREINTOTTAPPS_SOFTWARE_VERSION_CACHE_DATA;

/*********************Global Variables *******************************************/
static UBYTE f_is_ott_app_active = FALSE; /* cached value of app active status */

/*********************Static Variables *******************************************/
/*  Static semophoe variable to make sem pend until completeing OTT APPS RESET */
static OS_EVENT *f_reset_sync_sem = NULL;

/* holding the Pre-Integrated OTT Application Reset Call Back */
static APPRESET_CALLBACK_FUNC f_notify_appreset_handler = NULL;
static PROVSTAT_TMS_CALLBACK_FUNC f_notify_tms_prov_status_handler = NULL;

/* OTT app version info cache and status */
static PREINTOTTAPPS_SOFTWARE_VERSION_CACHE_DATA f_ott_apps_software_version_cache;

/*********************Static API Declarations *******************************************/
static void NotifyAppProvisionStatus(uint8_t* app_name, uint8_t* status, uint8_t* error_code);
static BOOLEAN IsOTTAppSupported(_in_ const char* app_name);
static BOOLEAN IsWebHostedAppPrefixAllowed(_in_ const char* app_name);
static STATUS IsSoftwareUpdateRequired(_in_ const char* app_name, _out_ BOOLEAN *sw_update_req);
static BOOLEAN CompareVersion(_in_ UBYTE * app_version, _in_ UBYTE * stb_version);
static size_t HttpWriteCBForTpaVersion(char *buffer, size_t size, size_t nmemb, void *user_data);
static size_t HttpHeaderCBForTpaVersion(void *ptr, size_t size, size_t nmemb, void *prv_data);
static void HttpAsyncNotificationCBForTpaVersion(HTTP_API_Handle_t *session_handle,
    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status,void *user_data);
static void TPAVersionFetchTimerCb(ULONG timer_id, TAG param);
static SYSTEM_STATUS GetURLForTpaVersion(UBYTE *url);
static void RetryTimerForTPAVersion(void);
static BOOLEAN IsSystemStatusOK(uint32_t status);
static STATUS CheckProvStatus(_in_ const char* prov_name,_out_ BOOLEAN *is_allowed, _out_ OTTAPP_DENIAL_REASON *reason);
static STATUS MapPreintottAppIdToProvisionAppId(PREINTOTTAPPS_AUX_INFO_REQ_APP preintott_app_id,PROVISION_INFO_APP_ID *prov_app_id);
/*********************External/Internal Functions **********************************/

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPRegisterResetHandler
 *
 *  Description : Register Callback function for Pre-Integrated OTT App Reset
 *
 *  Parameters  : [IN] clbkFunc to initiate Pre-Integrated OTT App Reset
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 ******************************************************************************/
STATUS ENGAPIPREINTOTTAPPRegisterResetHandler(_in_ APPRESET_CALLBACK_FUNC clbkFunc)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPIPREINTOTTAPPRegisterResetHandler : ENTRY"));
    if ( (NULL == f_reset_sync_sem) && (NULL == f_notify_appreset_handler) )
    {
        f_reset_sync_sem = OSSemCreate(0);
        if (NULL != f_reset_sync_sem)
        {
            EPGE_DBG(("ENGAPIPREINTOTTAPPRegisterResetHandler() OSSemCreate() Sucess"));
            f_notify_appreset_handler = clbkFunc;
            status = OK;
        }
        else
        {
            EPGE_DBG(("ENGAPIPREINTOTTAPPRegisterResetHandler() OSSemCreate() Failed"));
        }
    }
    EPGE_DBG(("ENGAPIPREINTOTTAPPRegisterResetHandler : EXIT"));

    return status;
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPDeRegisterResetHandler
 *
 *  Description : De-Register Callback function for Pre-Integrated OTT App Reset.
 *
 *  Parameters  : None.
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPDeRegisterResetHandler(void)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPIPREINTOTTAPPDeRegisterResetHandler : ENTER"));
    if ( NULL != f_notify_appreset_handler )
    {
        f_notify_appreset_handler = NULL;
        if (NULL != f_reset_sync_sem)
        {
            if (OS_NO_ERR == OSSemDestroy(f_reset_sync_sem))
            {
                EPGE_DBG(("ENGAPIPREINTOTTAPPDeRegisterResetHandler() OSSemDestroy() Sucess"));
                f_reset_sync_sem = NULL;
                status = OK;
            }
            else
            {
                EPGE_DBG(("ENGAPIPREINTOTTAPPDeRegisterResetHandler() OSSemDestroy() Failed"));
            }
        }
    }
    else
    {
        EPGE_DBG((" ENGAPIPREINTOTTAPPDeRegisterResetHandler() Reset Function pointer handler is NULL "));
    }

    EPGE_DBG(("ENGAPIPREINTOTTAPPDeRegisterResetHandler : EXIT"));

    return status;
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPNotifyReset
 *
 *  Description : Notify Pre-Integrated OTT App Reset to Client.
 *
 *  Parameters  : None.
 *
 *  Returns     : BOOLEAN - TRUE if successful, FALSE otherwise
 *****************************************************************************/
BOOLEAN ENGAPIPREINTOTTAPPNotifyReset(void)
{
    UBYTE sem_err = OS_NO_ERR;
    bool notifystatus = false;

    EPGE_DBG(("ENGAPIPREINTOTTAPPNotifyReset : ENTER"));
    if (NULL != f_notify_appreset_handler)
    {
        f_notify_appreset_handler();
        if (NULL != f_reset_sync_sem)
        {
            OSSemPend(f_reset_sync_sem, PREINTOTTAPP_RESET_RESPONSE_TIMEOUT, &sem_err);
            if (OS_NO_ERR == sem_err)
            {
                EPGE_DBG(("ENGAPIPREINTOTTAPPNotifyReset() OSSemPend() Sucess "));
                notifystatus = true;
            }
            else
            {
                EPGE_DBG(("ENGAPIPREINTOTTAPPNotifyReset(): OSSemPend() Failed"));
            }
        }
    }

    EPGE_DBG(("ENGAPIPREINTOTTAPPNotifyReset : EXIT"));

    return notifystatus;
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPAcknowledgeResetStatus
 *
 *  Description : Client acknowledge the Pre-Integrated OTT App Reset status to AppEngine.
 *
 *  Parameters  : None.
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
  *****************************************************************************/
 STATUS ENGAPIPREINTOTTAPPAcknowledgeResetStatus(void)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPIPREINTOTTAPPAcknowledgeResetStatus : ENTER"));
    if (NULL != f_reset_sync_sem)
    {
        if(OS_NO_ERR == OSSemPost(f_reset_sync_sem))
        {
            EPGE_DBG(("ENGAPIPREINTOTTAPPAcknowledgeResetStatus() OSSemPost() Sucess "));
            status = OK;
        }
        else
        {
            EPGE_DBG(("ENGAPIPREINTOTTAPPAcknowledgeResetStatus() OSSemPost() Failed "));
        }
    }
    EPGE_DBG(("ENGAPIPREINTOTTAPPAcknowledgeResetStatus: EXIT "));
    return status;
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPEnableSettingsNotification
 *
 *  Description : Initiate boottime settings notification
 *
 *  Parameters  : None.
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
  *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPEnableSettingsNotification (void)
{
    EPGE_DBG(("ENGAPIPREINTOTTAPPEnableSettingsNotification : ENTER"));

#if defined (ENABLE_NOTIFICATION_SERVICES_SUPPORT) && defined (ENABLE_REF_API_SUPPORT)
    /* On bootup system settings to be fetched
       and provided to Application Framework Manager */

    SETTINGS_TMS_NotifySettingsOnBootup();
#endif

    EPGE_DBG(("ENGAPIPREINTOTTAPPEnableSettingsNotification :EXIT"));
    return OK;
}

STATUS ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed(_out_ BOOLEAN *is_allowed, _out_ OTTAPP_DENIAL_REASON *reason, _in_ const char* prov_name)
{
    STATUS  status = ERROR;
    UBYTE   criteria_index = 0;
    UBYTE   num_criteria = APP_BOOTON_SUSPEND_CRITERIA_TYPE_MAX;
    APP_BOOTON_SUSPEND_CRITERIA_TYPE launch_criteria[APP_BOOTON_SUSPEND_CRITERIA_TYPE_MAX] = {0};
    PROVISION_STATUS prov_stat = PROVISION_STATUS_FAILED;
    ULONG   msg_number = APP_CA_MSG_UNKNOWN;
    BOOLEAN is_time_valid = FALSE;
    BOOLEAN prov_starting_immediate = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed:"));

    if ((NULL != is_allowed) && (NULL != reason))
    {
        if (OK == CLIENT_GetAppBootonSuspendValidationList(&num_criteria, launch_criteria))
        {
            *is_allowed = TRUE;
            for (criteria_index = 0;
                 ((criteria_index < num_criteria) && (TRUE == *is_allowed));
                 criteria_index ++)
            {
                EPGE_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed: launch_criteria[%d] = [%d], num_criteria %d",
                            criteria_index, launch_criteria[criteria_index],num_criteria));

                switch (launch_criteria[criteria_index])
                {
#if defined(FEATURE_PROVISION_SUPPORT)
                  /*****************************************************
                  Adding this change within FD to avoid linker error in
                  projects which use OTT APPS but dont use PROVISIONING
                  *****************************************************/

                    case APP_BOOTON_SUSPEND_CRITERIA_TYPE_PROVISION_STATUS:
                    {
                        status = CheckProvStatus(prov_name,is_allowed,reason);
                    }
                    break;
#endif
                    /* This section checks if valid System Time is set */
                    case APP_BOOTON_SUSPEND_CRITERIA_TYPE_SYSTEM_TIME_STATUS:
                    {
                        *is_allowed = FALSE;
                        *reason = OTTAPP_DENIAL_REASON_SYSTEM_TIME_NOT_VALID;

                        is_time_valid = APPBASE_IsSystemTimeAvailable();

                        if (TRUE == is_time_valid)
                        {
                            *is_allowed = TRUE;
                            EPGE_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed: System Time is Valid"));
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed: System Time is Not Valid"));
                        }
                    }
                    break;

                    default:
                    {
                        EPGE_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed: Unknown criteria[%d]",
                            launch_criteria[criteria_index]));
                    }
                        break;
                }
            }

            if (TRUE == *is_allowed)
            {
                status = OK;
                *reason = OTTAPP_DENIAL_REASON_NONE;
            }
        }
    }
    EPGE_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed"));
    return status;
}

static BOOLEAN IsWebHostedAppPrefixAllowed(_in_ const char* app_name)
{
    STATUS  status                 = OK;
    BOOLEAN is_allowed             = FALSE;
    UBYTE   *web_hosted_app_prefix = NULL;
    int     ind                    = 0;
    int app_name_len               = 0;

    EPGE_ENTRY_DBG(("IsWebHostedAppPrefixAllowed:"));
    status = (STATUS)CLIENT_GetWebHostedAppPrefix(&web_hosted_app_prefix);

    if(status == OK && web_hosted_app_prefix != NULL)
    {
        app_name_len = (int)strnlen_s((char*)web_hosted_app_prefix, OTTAPPS_NAME_LENGTH_MAX);

        if(EOK == (strcmp_s((char*)web_hosted_app_prefix,
                            (rsize_t)app_name_len,
                            app_name,
                            &ind)) && (!ind))
            {
                is_allowed = TRUE;
                EPGE_DBG(("IsWebHostedAppPrefixAllowed: app_name %s validation not required", app_name));
            }
    }
    else
    {
        EPGE_DBG(("IsWebHostedAppPrefixAllowed: Failed to get the prefix"));
    }

    EPGE_EXIT_DBG(("IsWebHostedAppPrefixAllowed"));
    return is_allowed;
}

static BOOLEAN IsOTTAppSupported(_in_ const char* app_name)
{
    BOOLEAN is_app_supported = FALSE;
    PREINTOTTAPPS_SUPPORTED_APP_INFO supported_app_Name_list[OTTAPPS_MAX_SUPPORTED_APP_NAMES] = {0};
    UBYTE num_apps = 0;
    UBYTE app_name_index = 0;
    int ind = 0;
    UBYTE *sub_str = NULL;
    STATUS status = OK;

    EPGE_ENTRY_DBG(("IsOTTAppSupported:"));
    status = CLIENT_GetSupportedAppList(&num_apps, supported_app_Name_list);
    if(status == OK)
    {
        if(num_apps > 0)
        {
            for( app_name_index = 0; app_name_index < num_apps; app_name_index++)
            {
                if(SUB_APP_NAME_COMPARISION == supported_app_Name_list[app_name_index].app_name_comparision_type)
                {
                    if(EOK == strstr_s(app_name, strnlen_s(app_name,OTTAPPS_NAME_LENGTH_MAX),
                                        supported_app_Name_list[app_name_index].supported_app_Name,
                                        strnlen_s(supported_app_Name_list[app_name_index].supported_app_Name,OTTAPPS_NAME_LENGTH_MAX),
                                        &sub_str))
                    {
                        is_app_supported = TRUE;
                        EPGE_DBG(("IsOTTAppSupported: app_name %s found", app_name));
                        break;
                    }
                }
                else if(FULL_APP_NAME_COMPARISION == supported_app_Name_list[app_name_index].app_name_comparision_type)
                {
                    if(EOK == (strcmp_s(supported_app_Name_list[app_name_index].supported_app_Name,
                                        strnlen_s(supported_app_Name_list[app_name_index].supported_app_Name,OTTAPPS_NAME_LENGTH_MAX),
                                        app_name, &ind)) && (!ind))
                    {
                        is_app_supported = TRUE;
                        EPGE_DBG(("IsOTTAppSupported: app_name %s found", app_name));
                        break;
                    }
                }
                else
                {
                    EPGE_DBG(("IsOTTAppSupported: invalid app comparision type %d for app name: %s", supported_app_Name_list[app_name_index].app_name_comparision_type,
                                                                                            supported_app_Name_list[app_name_index].supported_app_Name));
                }
            }
        }
        else
        {
            EPGE_DBG(("IsOTTAppSupported: num_apps[%d] is invalid", num_apps));
        }
    }
    else
    {
        if(status == PARAMETER_ERROR)
        {
            EPGE_DBG(("IsOTTAppSupported: something is wrong in client config parameters"));
        }
        else
        {
        /*  Indicates client config is not available,
            There is a requirement to ignore this error if client config is
            not available and allow apps to launch/proceed further
        */
            is_app_supported = TRUE;
            EPGE_DBG(("IsOTTAppSupported: client config is not available, ignore and allow app to launch/proceed further"));
        }
    }
    EPGE_EXIT_DBG(("IsOTTAppSupported"));
    return is_app_supported;
}

STATUS ENGAPIPREINTOTTAPPIsLaunchAllowed(_out_ BOOLEAN *is_allowed,
                                            _out_ OTTAPP_DENIAL_REASON *reason,
                                            _in_ const char* prov_name)
{
    STATUS  status = ERROR;
    BOOLEAN is_compatible = FALSE;
    UBYTE   card_authorised = FALSE;
    UBYTE   criteria_index = 0;
    UBYTE   num_criteria = APP_LAUNCH_CRITERIA_TYPE_MAX;
    APP_LAUNCH_CRITERIA_TYPE launch_criteria[APP_LAUNCH_CRITERIA_TYPE_MAX] = {0};
    PROVISION_STATUS prov_stat = PROVISION_STATUS_FAILED;
    BOOLEAN is_paired = 0;
    ULONG   msg_number = APP_CA_MSG_UNKNOWN;
    UBYTE commercial_property_value = false;
    BOOLEAN sw_update_req = FALSE;
    BOOLEAN is_time_valid = FALSE;
    CONTEXT_ID app_context_id = 0;
    ULONG      app_ca_message = 0;
    ULONG      app_problem_type = 0;
    USHORT     app_encryption_type = 0;


#if defined(FEATURE_PROVISION_SUPPORT)
    ottapp_prov_info prov_info = {0};
#endif
    UBYTE partial_disconnect_value = false;

    EPGE_ENTRY_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed:"));

    if ((NULL != is_allowed) && (NULL != reason))
    {
        if(IsWebHostedAppPrefixAllowed(prov_name) == TRUE)
        {
            *is_allowed = TRUE;
            *reason     = OTTAPP_DENIAL_REASON_NONE;
            EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: %s allowed w/o validation", prov_name));
        }
        else if(IsOTTAppSupported(prov_name) == FALSE)
        {
            *is_allowed = FALSE;
            *reason = OTTAPP_DENIAL_REASON_APP_NOT_AVAILABLE;
            EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: OTTAPP_DENIAL_REASON_APP_NOT_AVAILABLE"));
            /* If software update is available notify to download */
            if (OK == IsSoftwareUpdateRequired(prov_name, &sw_update_req))
            {
                if (TRUE == sw_update_req)
                {
                    *reason = OTTAPP_DENIAL_REASON_APP_NOT_AVAILABLE_SOFTWARE_UPDATE_REQUIRED;
                    EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: OTTAPP_DENIAL_REASON_APP_NOT_AVAILABLE_SOFTWARE_UPDATE_REQUIRED"));
                }
            }
        }
        else if (OK == CLIENT_GetAppLaunchValidationList(&num_criteria, launch_criteria))
        {
            *is_allowed = TRUE;
            for (criteria_index = 0;
                 ((criteria_index < num_criteria) && (TRUE == *is_allowed));
                 criteria_index ++)
            {
                EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: launch_criteria[%d] = [%d], num_criteria %d",
                            criteria_index, launch_criteria[criteria_index],num_criteria));

                switch (launch_criteria[criteria_index])
                {
                    case APP_LAUNCH_CRITERIA_TYPE_CARD_AUTHORIZATION:
                    {
                        /* If EMM is not valid and Card is not authorized */
                        if ((!SYSTEM_isCardAuthCheckByPassEMMValid()) &&
                            ((OK != (status = ENGAPIVideoguardGetCardAuthorisationStatus(&card_authorised))) ||
                            (FALSE == card_authorised)))
                        {
                            *is_allowed = FALSE;
                            *reason = OTTAPP_DENIAL_REASON_UNAUTHORIZED;
                            EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: ENGAPIVideoguardGetCardAuthorisationStatus: "
                                "failed, status[%d] card_authorised[%d]", status, card_authorised));
                        }
                    }
                        break;

#if defined(FEATURE_PROVISION_SUPPORT)
                  /*****************************************************
                  Adding this change within FD to avoid linker error in
                  projects which use OTT APPS but dont use PROVISIONING
                  *****************************************************/

                    case APP_LAUNCH_CRITERIA_TYPE_PROVISION_STATUS:
                    {
                        status = CheckProvStatus(prov_name,is_allowed,reason);
                    }
                    break;
#endif
                    case APP_LAUNCH_CRITERIA_TYPE_CA_MSG:
                    {
                         status = ENGAPIGetCardProblemCAMsgNumber(&msg_number);

                         if (status == OK)
                         {
                            EPGE_DBG(("ENGAPIGetCardProblemCAMsgNumber msg_number:0x%lx ",msg_number));

                            /*
                              Below are the msgnumbers used from videoguard.h below
                              #define APP_CA_MSG_INSERT_CARD                      (1)
                              #define APP_CA_MSG_CARD_INVALID                     (2)
                              #define APP_CA_MSG_CARD_NOT_AUTHORISED              (6)
                              #define APP_CA_MSG_SECURITY_PROBLEM                 (11)
                              #define APP_CA_MSG_WRONG_VIEWING_CARD               (14)
                              #define APP_CA_MSG_USE_NEW_CARD                     (16)
                              #define APP_CA_MSG_SPECIAL                          (22)
                              #define APP_CA_MSG_WRONG_CARD_TYPE                  (25)
                              */

                            switch(msg_number)
                            {
                                case APP_CA_MSG_INSERT_CARD:
                                {
                                    *is_allowed = FALSE;
                                    *reason = OTTAPP_DENIAL_REASON_CA_MSG_INSERT_CARD;
                                }
                                break;
                                case APP_CA_MSG_CARD_INVALID:
                                {
                                    *is_allowed = FALSE;
                                    *reason = OTTAPP_DENIAL_REASON_CA_MSG_CARD_INVALID;
                                }
                                break;
                                case APP_CA_MSG_CARD_NOT_AUTHORISED:
                                {
                                    *is_allowed = FALSE;
                                    *reason = OTTAPP_DENIAL_REASON_CA_MSG_CARD_NOT_AUTHORISED;
                                }
                                break;
                                case APP_CA_MSG_SECURITY_PROBLEM:
                                {
                                    *is_allowed = FALSE;
                                    *reason = OTTAPP_DENIAL_REASON_CA_MSG_SECURITY_PROBLEM;
                                }
                                break;
                                case APP_CA_MSG_WRONG_VIEWING_CARD:
                                {
                                    *is_allowed = FALSE;
                                    *reason = OTTAPP_DENIAL_REASON_CA_MSG_WRONG_VIEWING_CARD;
                                }
                                break;
                                case APP_CA_MSG_USE_NEW_CARD:
                                {
                                    *is_allowed = FALSE;
                                    *reason = OTTAPP_DENIAL_REASON_CA_MSG_USE_NEW_CARD;
                                }
                                break;
                                case APP_CA_MSG_WRONG_CARD_TYPE:
                                {
                                    *is_allowed = FALSE;
                                    *reason = OTTAPP_DENIAL_REASON_CA_MSG_WRONG_CARD_TYPE;
                                }
                                break;
                                /*For othrer CA errors, need to check*/
                                default:
                                {
                                    /* If EMM is not valid and Card is not authorized */
                                    app_problem_type = PT_VIEWING_PROBLEM;
                                    if ((!SYSTEM_isCardAuthCheckByPassEMMValid()) &&
                                        ((OK != (status = ENGAPIVideoguardGetCardAuthorisationStatus(&card_authorised))) ||
                                        (FALSE == card_authorised)))
                                    {
                                        *is_allowed = FALSE;
                                        *reason = OTTAPP_DENIAL_REASON_CA_MSG_CARD_NOT_AUTHORISED;
                                        EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: ENGAPIVideoguardGetCardAuthorisationStatus: "
                                            "failed, status[%d] card_authorised[%d]", status, card_authorised));
                                    }
                                    else if ( (OK != (status= ENGAPIVideoguardGetSmartCardPairedStatus(&is_paired))) || (is_paired == FALSE))
                                    {
                                        *is_allowed = FALSE;
                                        *reason = OTTAPP_DENIAL_REASON_CA_MSG_WRONG_VIEWING_CARD;
                                        EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: ENGAPIVideoguardGetSmartCardPairedStatus: "
                                            "failed, status[%d] card_authorised[%d]", status, is_paired));
                                    }
                                    else if (OK == (status = ENGAPIVideoguardGetCAMsgNumber(APP_CA_MESSAGE_TYPE_VIEWING_PROBLEM, app_context_id, &app_ca_message,app_problem_type,&app_encryption_type)))
                                    {
                                        EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed (GetCAMsgNumber) Actual msg_number:0x%lx app_ca_message = 0x%lx",msg_number,app_ca_message));
                                        if(app_ca_message == APP_CA_MSG_SERVICE_BLACKED_OUT)

                                        {
                                             *is_allowed = FALSE;
                                             *reason = OTTAPP_DENIAL_REASON_CA_MSG_CARD_BLACKEDOUT;
                                        }
                                    }
                                  }
                                    break;
                                }
                         }
                    }
                        break;

                    case APP_LAUNCH_CRITERIA_TYPE_BUNDLE_COMPATIBILITY:
                    {
                        if ((OK != (status = ENGAPIDiagnosticsCheckOTTBundleCompatibility(&is_compatible))) ||
                             (FALSE == is_compatible))
                        {
                            *is_allowed = FALSE;
                            *reason = OTTAPP_DENIAL_REASON_NON_COMPATIBLE;
                            EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: ENGAPIDiagnosticsCheckOTTBundleCompatibility: "
                                "failed, status[%d] is_compatible[%d]", status, is_compatible));
                        }
                    }
                        break;

                    case APP_LAUNCH_CRITERIA_TYPE_COMMERCIAL_STATUS:
                    {
                        status = ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL,
                                                                &commercial_property_value);
                        *is_allowed = TRUE;/*Resetting to TRUE, Failure in getting personal bit is not considered as failure*/
                        *reason = OTTAPP_DENIAL_REASON_NONE;

                        if(status == OK)
                        {
                            if(commercial_property_value == true)
                            {
                                *is_allowed = FALSE;
                                *reason = OTTAPP_DENIAL_REASON_COMMERCIAL_STB;
                            }
                            EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: commercialPropertyValue %d, is_allowed %d", commercial_property_value,
                                                                                                                        *is_allowed ));
                        }
                        else
                        {
                            EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: ENGAPIVideoguardReadCaPersocnalProperty failed"));
                        }
                    }
                        break;

                    case APP_LAUNCH_CRITERIA_TYPE_PARTIAL_DISCONNECT:
                    {
                        status = ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_PARTIAL_DISCONNECT,
                                                                &partial_disconnect_value);
                        *is_allowed = TRUE;/*Resetting to TRUE, Failure in getting personal bit is not considered as failure*/
                        *reason = OTTAPP_DENIAL_REASON_NONE;
                        if(status == OK)
                        {
                            if(partial_disconnect_value == true)
                            {
                                *is_allowed = FALSE;
                                *reason = OTTAPP_DENIAL_REASON_PARTIAL_DISCONNECT;
                            }
                            EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: partial_disconnect_value %d, is_allowed %d", partial_disconnect_value,
                                                                                                                        *is_allowed ));
                        }
                        else
                        {
                            EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: ENGAPIVideoguardReadCaPersocnalProperty failed"));
                        }
                    }
                        break;

                    case APP_LAUNCH_CRITERIA_TYPE_SOFTWARE_UPDATE:
                    {
                        if (OK == IsSoftwareUpdateRequired(prov_name, &sw_update_req))
                        {
                            if (TRUE == sw_update_req)
                            {
                                *is_allowed = FALSE;
                                *reason = OTTAPP_DENIAL_REASON_SOFTWARE_UPDATE_REQUIRED;
                            }
                            else
                            {
                                EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: Software update is not required"));
                            }
                        }
                        else
                        {
                            EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: Software update check failed"));
                        }
                    }
                        break;

                    /* This section checks if valid System Time is set */
                    case APP_LAUNCH_CRITERIA_TYPE_SYSTEM_TIME_STATUS:
                    {
                        *is_allowed = FALSE;
                        *reason = OTTAPP_DENIAL_REASON_SYSTEM_TIME_NOT_VALID;

                        is_time_valid = APPBASE_IsSystemTimeAvailable();

                        if (TRUE == is_time_valid)
                        {
                            *is_allowed = TRUE;
                            EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: System Time is Valid"));
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: System Time Not Valid"));
                        }
                    }
                    break;

                    default:
                    {
                        EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: Unknown criteria[%d]",
                            launch_criteria[criteria_index]));
                    }
                        break;
                }
            }

            if (TRUE == *is_allowed)
            {
                status = OK;
                *reason = OTTAPP_DENIAL_REASON_NONE;
            }
        }
    }
    EPGE_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIPREINTOTTAPPIsLaunchAllowed"));
    return status;
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPSendApplaunchFailureEvent
 *
 *  Description : Method to report OTT App launch failure event to cloud.
 *
 *  Parameters  : *msg event details
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPSendApplaunchFailureEvent(const char* msg)

{
    STATUS  status = OK;
#ifdef FEATURE_ANALYTICS_LOGGER
    SendApplaunchFailureEvent(msg);
#endif /* FEATURE_ANALYTICS_LOGGER */
    return status;

}

/******************************************************************************
 *  Function    : ENGAPIGetIdForAppFromAppName
 *
 *  Description : Converts app name to corresponding identifier.
 *
 *  Parameters  : app_name, app_name_max_size
 *
 *  Returns     : PREINTOTTAPPS_AUX_INFO_REQ_APP - Valid app id if successful,
                    PREINTOTTAPPS_AUX_INFO_REQ_APP_INVALID otherwise.
  *****************************************************************************/
PREINTOTTAPPS_AUX_INFO_REQ_APP ENGAPIGetIdForAppFromAppName(UBYTE *app_name, UBYTE app_name_max_size)
{
    PREINTOTTAPPS_AUX_INFO_REQ_APP app_req = PREINTOTTAPPS_AUX_INFO_REQ_APP_INVALID;
    int str_operation_status = EOK;

    EPGE_DBG(("ENGAPIGetIdForAppFromAppName Entry app_name = %s size = %d", app_name, app_name_max_size));


    /* if app list grows further and if else ladder impact performance, pls do hash table */
    if(ERR_IS_OK(strcmp_s((char*)app_name, app_name_max_size,
                        (const char *) XAPP_NAME_YOUTUBE, &str_operation_status)) && (!str_operation_status))
    {
        app_req = PREINTOTTAPPS_AUX_INFO_REQ_APP_YOUTUBE;
    }
    else if(ERR_IS_OK(strcmp_s((char*)app_name, app_name_max_size,
                        (const char *) XAPP_NAME_AMAZON_PRIME, &str_operation_status)) && (!str_operation_status))
    {
        app_req = PREINTOTTAPPS_AUX_INFO_REQ_APP_AMAZON;
    }
    else if(ERR_IS_OK(strcmp_s((char*)app_name, app_name_max_size,
                        (const char *) XAPP_NAME_NETFLIX, &str_operation_status)) && (!str_operation_status))
    {
        app_req = PREINTOTTAPPS_AUX_INFO_REQ_APP_NETFLIX;
    }
    else if(ERR_IS_OK(strcmp_s((char*)app_name, app_name_max_size,
                        (const char *) XAPP_NAME_METRO, &str_operation_status)) && (!str_operation_status))
    {
        app_req = PREINTOTTAPPS_AUX_INFO_REQ_APP_WPEBROWSER;
    }
    else
    {
        /* Do nothing */
    }

    EPGE_DBG(("ENGAPIGetIdForAppFromAppName Exit app_req = %d", app_req));

    return (app_req);
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPStartProvision
 *
 *  Description : Triggers CORE provision module to start provisioning process immediately.
 *
 *  Parameters  : prov_app_name = name of the ott app for which provisiong to be started.
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
  *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPStartProvision(_in_ UBYTE *prov_app_name)
{
    STATUS  status = ERROR;
    PROVISION_STATUS prov_api_stat = PROVISION_STATUS_FAILED;

    EPGE_ENTRY_DBG(("ENGAPIPREINTOTTAPPStartProvision:Entry"));

#if defined(FEATURE_PROVISION_SUPPORT)
    if (prov_app_name != NULL)
    {
        EPGE_DBG(("ENGAPIPREINTOTTAPPStartProvision Request Received for app_name[%s]", prov_app_name));

        prov_api_stat = PROVISION_ManualTrigger(prov_app_name);

        EPGE_DBG(("ENGAPIPREINTOTTAPPStartProvision : prov_api_stat %d",prov_api_stat));

        if (prov_api_stat != PROVISION_STATUS_FAILED)
        {
            status = OK;
        }
    }
#endif

    EPGE_DBG(("ENGAPIPREINTOTTAPPStartProvision: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIPREINTOTTAPPStartProvision"));
    return status;
}

/************************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPSetOTTAppActiveStatus
 *
 *  Description : Caches the status in middleware about the OTT app is active or not
 *
 *  Parameters  : is_ott_app_active = flag mentioning the OTT App is active or not
 *                TRUE if App is active
 *                FALSE if App is Killed or suspended
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
  ***********************************************************************************/
STATUS ENGAPIPREINTOTTAPPSetOTTAppActiveStatus(_in_ UBYTE is_ott_app_active)
{
    STATUS  status = OK;
    EPGE_ENTRY_DBG(("ENGAPIPREINTOTTAPPSetOTTAppActiveStatus:Entry"));

    if (is_ott_app_active == FALSE)
    {
        f_is_ott_app_active = FALSE;
    }
    else
    {
        f_is_ott_app_active = TRUE;
    }

    EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppActiveStatus: f_is_ott_app_active[%d]", f_is_ott_app_active));
    EPGE_EXIT_DBG(("ENGAPIPREINTOTTAPPSetOTTAppActiveStatus"));
    return status;
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPGetOTTAppActiveStatus
 *
 *  Description : Fetches the status whether the OTT App is active or not
 *
 *  Parameters  : p_is_ott_app_active :pointer to the flag mentioning the
 *                OTT App is active or not.TRUE if App is active
 *                FALSE if App is Killed or suspended
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
  *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPGetOTTAppActiveStatus(_out_ UBYTE* p_is_ott_app_active)
{
    STATUS  status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIPREINTOTTAPPGetOTTAppActiveStatus:Entry"));

    if (p_is_ott_app_active != NULL)
    {
        *p_is_ott_app_active = f_is_ott_app_active;
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPREINTOTTAPPGetOTTAppActiveStatus:Invalid param"));
    }

    EPGE_DBG(("ENGAPIPREINTOTTAPPGetOTTAppActiveStatus: f_is_ott_app_active[%d],status[%d]",f_is_ott_app_active, status));
    EPGE_EXIT_DBG(("ENGAPIPREINTOTTAPPGetOTTAppActiveStatus"));
    return status;
}

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPRegisterTMSProvStatusHandler
 *
 *  Description : Regsiters the Handler for notification
 *
 *  Parameters  : handler(in) - Callback function(Appeng_tms.c)
 *
 *  Returns     : None
  *****************************************************************************/
void ENGAPIPREINTOTTAPPRegisterTMSProvStatusHandler(PROVSTAT_TMS_CALLBACK_FUNC handler)
{
    EPGE_ENTRY_DBG(("ENGAPIStreamRegisterStreamMonitorHandler"));
    EPGE_DBG(("ENGAPIStreamRegisterStreamMonitorHandler handler = %u",handler));
    f_notify_tms_prov_status_handler = handler;
    EPGE_EXIT_DBG(("ENGAPIStreamRegisterStreamMonitorHandler"));
}

/**********************************************************************************************
 *  Function    : PREINTOTTAPPFetchTPAVersionInfo
 *
 *  Description : Fetches TPA versions from CSDS MVS service and cache for 18 hrs
 *
 *  Parameters  : None
 *
 *  Returns     : None
  ********************************************************************************************/
void PREINTOTTAPPFetchTPAVersionInfo(void)
{
    STATUS      status = ERROR;
    UBYTE       url[CSDS_MVS_URL_MAX_LENGTH] = {0};

    EPGE_ENTRY_DBG(("PREINTOTTAPPFetchTPAVersionInfo"));

    EPGE_DBG(("PREINTOTTAPPFetchTPAVersionInfo TPA versions cache status = %x", f_ott_apps_software_version_cache.cache_status));

    f_ott_apps_software_version_cache.cache_status = PREINTOTTAPPS_SW_CACHE_STATUS_INPROGRESS;

    if (OK != (status = GetURLForTpaVersion(url)))
    {
        EPGE_ERROR_DBG(("PREINTOTTAPPFetchTPAVersionInfo failed to get TPA URL"));
        f_ott_apps_software_version_cache.cache_status = PREINTOTTAPPS_SW_CACHE_STATUS_FAILURE;
        RetryTimerForTPAVersion();
        return;
    }

    EPGE_DBG(("PREINTOTTAPPFetchTPAVersionInfo request URL = %s", url));

    if(OK != HTTPCLIENT_SendAsyncRequest((UBYTE *)url,
                                     HttpAsyncNotificationCBForTpaVersion,
                                     HttpWriteCBForTpaVersion,
                                     HttpHeaderCBForTpaVersion,
                                     APPENG_HTTP_REQUEST_METHOD_GET,
                                     NULL,
                                     NULL, 0U, NULL))
    {
        EPGE_ERROR_DBG(("PREINTOTTAPPFetchTPAVersionInfo Sending http request failed"));
        f_ott_apps_software_version_cache.cache_status = PREINTOTTAPPS_SW_CACHE_STATUS_FAILURE;
        RetryTimerForTPAVersion();
    }

    EPGE_DBG(("PREINTOTTAPPFetchTPAVersionInfo made request to MVS service, status = %d", status));

    EPGE_EXIT_DBG(("PREINTOTTAPPFetchTPAVersionInfo"));
}

/******************************************************************************
 *  Function    : PREINTOTTAPP_Init
 *
 *  Description : Initialization of PreIntOTTAPP
 *
 *  Parameters  : None
 *
 *  Returns     : None
  *****************************************************************************/
void PREINTOTTAPP_Init(void)
{
    EPGE_ENTRY_DBG(("ProvisionAppInterfaceInit"));
#if defined(FEATURE_PROVISION_SUPPORT)
    Provision_RegisterClient(OTT_APP_CLIENT_NAME, NotifyAppProvisionStatus);
#endif
    /* Download now related initialization */
    CLIENT_GetAppVersionCacheInterval(&f_ott_apps_software_version_cache.cache_interval);
    CLIENT_GetAppVersionRetryCount(&f_ott_apps_software_version_cache.retry_max_count);
    CLIENT_GetAppVersionRetryInterval(&f_ott_apps_software_version_cache.retry_interval);
    f_ott_apps_software_version_cache.timer_id = API_TIMER_ID_INVALID;
    EPGE_EXIT_DBG(("ProvisionAppInterfaceInit"));
}

/************************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPSetOTTAppState
 *
 *  Description : Updates the current state of the given OTT App. It is then notified
 *                to the Provisioning Module.
 *
 *  Parameters  : ott_app_name - Name of the OTT App.
 *                ott_app_state - Current State of the OTT App. State can be Killed,
 *                                Kill in Progress, Active, Active in Progress,
 *                                Suspended, Suspend in Progress, etc..,
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
  ***********************************************************************************/
STATUS ENGAPIPREINTOTTAPPSetOTTAppState(_in_ const char* ott_app_name, _in_ uint32_t ott_app_state)
{
    PROVISION_APP_STATE prov_app_state = 0;
    PREINTOTTAPPS_AUX_INFO_REQ_APP app_req = 0;
    PROVISION_INFO_APP_ID prov_app_id;
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPIPREINTOTTAPPSetOTTAppState"));
    if(ott_app_name != NULL)
    {
        switch(ott_app_state)
        {
            case PREINTOTTAPPS_APP_STATE_KILLED:
            {
                prov_app_state = PROVISION_APP_STATE_KILLED;
            }
            break;
            case PREINTOTTAPPS_APP_STATE_ACTIVE_IN_PROGRESS:
            {
                prov_app_state = PROVISION_APP_STATE_ACTIVE_IN_PROGRESS;
            }
            break;
            case PREINTOTTAPPS_APP_STATE_ACTIVE:
            {
                prov_app_state = PROVISION_APP_STATE_ACTIVE;
            }
            break;
            case PREINTOTTAPPS_APP_STATE_SUSPEND_IN_PROGESS:
            {
                prov_app_state = PROVISION_APP_STATE_SUSPEND_IN_PROGESS;
            }
            break;
            case PREINTOTTAPPS_APP_STATE_SUSPENDED:
            {
                prov_app_state = PROVISION_APP_STATE_SUSPENDED;
            }
            break;
            case PREINTOTTAPPS_APP_STATE_KILL_IN_PROGRESS:
            {
                prov_app_state = PROVISION_APP_STATE_KILL_IN_PROGRESS;
            }
            break;
            default:
            {
                status = NOT_OK;
                EPGE_ERROR_DBG(("ENGAPIPREINTOTTAPPSetOTTAppState error Invalid state "));
            }
            break;
        }

        if(status == OK)
        {
            app_req = ENGAPIGetIdForAppFromAppName(ott_app_name, ENG_MAX_PREINTOTTAPP_NAME_LENGTH);
            status = MapPreintottAppIdToProvisionAppId(app_req,&prov_app_id);

            EPGE_DBG(("ENGAPIPREINTOTTAPPSetOTTAppState status = %d app_ip[%d] [state = %d]", status,app_req,prov_app_state));
#ifdef FEATURE_PROVISION_SUPPORT
            if(status == OK)
            {
                APIProvisionSetOTTAppState(prov_app_id,prov_app_state,ott_app_name);
            }
#endif
        }
    }
    else
    {
            status = NOT_OK;
            EPGE_ERROR_DBG(("ENGAPIPREINTOTTAPPSetOTTAppState error Invalid app "));
    }
    return status;
}

/************************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPGetProvStatus
 *
 *  Description :.This API fetches the provision status from provision module
 *
 *  Parameters  : ott_app_name - Name of the OTT App.
 *                prov_status - provision status
 *                prov_err_code - prov error code
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
  ***********************************************************************************/
STATUS ENGAPIPREINTOTTAPPGetProvStatus(_in_ const char* ott_app_name, _out_ UBYTE* prov_status, _out_ UBYTE* prov_err_code)
{
    ottapp_prov_info prov_info;
    PROVISION_STATUS prov_stat = PROVISION_STATUS_FAILED;
    STATUS ret_status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIPREINTOTTAPPGetProvStatus"));
    if((ott_app_name != NULL) && (prov_status != NULL) && (prov_err_code != NULL) )
    {
#ifdef FEATURE_PROVISION_SUPPORT
        prov_stat = APIProvisionGetStatus(ott_app_name, &prov_info);
        if (prov_stat == PROVISION_STATUS_SUCCESS)
        {
            /*Copy the provision status*/
            if(prov_info.status == PROVISIONING_STATUS_OK)
            {
                if (EOK == memcpy_s((void*)(prov_status),
                      (rsize_t)ENG_MAX_SIZE_PROV_STATUS_INFO,
                      PREINTOTTAPPS_PROVISION_STATUS_OK,
                      (rsize_t)sizeof(prov_info.error_code)))
                {
                    ret_status = OK;
                }
                else
                {
                    EPGE_ERROR_DBG(("ERROR ENGAPIPREINTOTTAPPGetProvStatus : Failed to copy prov status[safec]"));
                }
            }
            else
            {
                if (EOK == memcpy_s((void*)(prov_status),
                      (rsize_t)ENG_MAX_SIZE_PROV_STATUS_INFO,
                      PREINTOTTAPPS_PROVISION_STATUS_NOT_OK,
                      (rsize_t)sizeof(prov_info.error_code)))
                {
                    ret_status = OK;
                }
                else
                {
                    EPGE_ERROR_DBG(("ERROR ENGAPIPREINTOTTAPPGetProvStatus : Failed to copy prov status[safec]"));
                }
            }
            /*Copy the provision error code*/
            if (EOK == memcpy_s((void*)(prov_err_code),
                                  (rsize_t)ENG_MAX_SIZE_PROV_STATUS_INFO,
                                  prov_info.error_code,
                                  (rsize_t)sizeof(prov_info.error_code)))
            {
                ret_status = OK;
            }
            else
            {
                EPGE_ERROR_DBG(("ERROR ENGAPIPREINTOTTAPPGetProvStatus : Failed to copy errorcode[safec]"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ERROR ENGAPIPREINTOTTAPPGetProvStatus : Failed to get the error code from prov module"));
        }
#endif
    }
    else
    {
        EPGE_ERROR_DBG(("ERROR ENGAPIPREINTOTTAPPGetProvStatus : Input Param error"));
    }

    EPGE_DBG(("ENGAPIPREINTOTTAPPGetProvStatus status = %d prov stat[%s] [err code = %s]", ret_status,prov_status,prov_err_code));
    return ret_status;
}

/**********************************************************************************************
 *  Function    : NotifyApp_ProvisionStatus
 *
 *  Description : Notifies the provisioning status and error to Application
 *
 *  Parameters  : prov_app_name - name of the ott app for which provisiong status is notified
 *
 *  Returns     : None
  ********************************************************************************************/
static void NotifyAppProvisionStatus(uint8_t* app_name, uint8_t* status, uint8_t* error_code)
{
    EPGE_ENTRY_DBG(("NotifyApp_ProvisionStatus"));
    if (f_notify_tms_prov_status_handler != NULL)
    {
        f_notify_tms_prov_status_handler(app_name, status, error_code);
    }
    EPGE_EXIT_DBG(("NotifyApp_ProvisionStatus"));
}

static void HttpAsyncNotificationCBForTpaVersion(HTTP_API_Handle_t *session_handle,
    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status,void *user_data)
{
    ULONG http_code = 0U;

    EPGE_ENTRY_DBG(("HttpAsyncNotificationCBForTpaVersion"));
    EPGE_DBG(("HttpAsyncNotificationCBForTpaVersion session_handle %p, status 0x%x, event %d, user_data %p",session_handle, status, event, user_data));

    if (HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED != event)
    {
        EPGE_ERROR_DBG(("HttpAsyncNotificationCBForTpaVersion request failed, event [%d]",event));
        f_ott_apps_software_version_cache.cache_status = PREINTOTTAPPS_SW_CACHE_STATUS_FAILURE;
    }
    else if (!IsSystemStatusOK(HTTP_API_GetInfo(session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code)))
    {
        EPGE_ERROR_DBG(("HttpAsyncNotificationCBForTpaVersion HTTP_API_GetInfo failed [0x%x], treating this as request failure."));
        f_ott_apps_software_version_cache.cache_status = PREINTOTTAPPS_SW_CACHE_STATUS_FAILURE;
    }

    if (HTTP_STATUS_CODE_200 != http_code)
    {
        EPGE_ERROR_DBG(("HttpAsyncNotificationCBForTpaVersion request failed, http code %d",http_code));
        f_ott_apps_software_version_cache.cache_status = PREINTOTTAPPS_SW_CACHE_STATUS_FAILURE;
    }

    if (NULL != user_data)
    {
        APIFree(user_data); /* Free the memory incase it's not freed */
        user_data = NULL;
    }

    /* Destroy session created in HTTPCLIENT_SendAsyncRequest(). */
    if (NULL != session_handle)
    {
        HTTP_API_SessionDestroy(session_handle);
        session_handle = NULL;
    }

    /* upon request failure, perform retry */
    if (f_ott_apps_software_version_cache.cache_status == PREINTOTTAPPS_SW_CACHE_STATUS_FAILURE)
    {
        RetryTimerForTPAVersion();
    }

    EPGE_EXIT_DBG(("HttpAsyncNotificationCBForTpaVersion"));
}

static size_t HttpWriteCBForTpaVersion(char *buffer, size_t size, size_t nmemb, void *user_data)
{
    uint32_t length = size * nmemb;
    uint32_t  alloc_size = 0;
    uint32_t buffer_len = 0;
    char  *buffer_local = NULL;
    SYSTEMUTIL_JSON_Item root_obj = NULL;
    SYSTEMUTIL_CTX_Context ctx = NULL;
    SYSTEMUTIL_JSON_Item error_item = NULL;

    EPGE_ENTRY_DBG(("HttpWriteCBForTpaVersion"));

    EPGE_DBG(("HttpWriteCBForTpaVersion response buffer length = %d", length));

    alloc_size = length + 1u;
    buffer_local = (char*)APIMalloc((uint32_t)alloc_size);
    if (buffer_local)
    {
        memcpy_s(buffer_local, length, buffer, length);
        buffer_len += ((int)length);
        buffer_local[ buffer_len ] = 0;
        EPGE_DBG(("HttpWriteCBForTpaVersion response chunk = %s", buffer_local));

        if (!(root_obj = VWSS_UTIL_InitSystemUtilJson(&ctx, (char *)buffer_local)))
        {
            EPGE_ERROR_DBG(("HttpWriteCBForTpaVersion SYSTEMUTIL_JSON_Parse error, body=%s, %p", buffer_local, ctx));
            /* clear json context created */
            VWSS_UTIL_TermSystemUtilJson(&ctx);
            f_ott_apps_software_version_cache.cache_status = PREINTOTTAPPS_SW_CACHE_STATUS_FAILURE;
        }
        else if (SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(root_obj, CSDS_MVS_SERVICE_RESPONSE_ERROR_KEY, (void *)&error_item)))
        {
            EPGE_ERROR_DBG(("HttpWriteCBForTpaVersion error response received"));
            /* clear json context and root item created */
            SYSTEMUTIL_JSON_Item_Delete(root_obj);
            VWSS_UTIL_TermSystemUtilJson(&ctx);
            f_ott_apps_software_version_cache.cache_status = PREINTOTTAPPS_SW_CACHE_STATUS_FAILURE;
        }
        else
        {
            /* clear old cache data */
            if (f_ott_apps_software_version_cache.json_ctx != NULL)
            {
                SYSTEMUTIL_JSON_Item_Delete(f_ott_apps_software_version_cache.json_obj);
                VWSS_UTIL_TermSystemUtilJson(&f_ott_apps_software_version_cache.json_ctx);
                f_ott_apps_software_version_cache.json_obj = NULL;
                f_ott_apps_software_version_cache.json_ctx = NULL;
            }

            /* cache latest data */
            f_ott_apps_software_version_cache.json_obj = root_obj;
            f_ott_apps_software_version_cache.json_ctx = ctx;
            /* set the status to success */
            f_ott_apps_software_version_cache.cache_status = PREINTOTTAPPS_SW_CACHE_STATUS_SUCCESS;
            /* reset the retry index */
            f_ott_apps_software_version_cache.retry_index = 0;

            /* clear old timer data */
            if (f_ott_apps_software_version_cache.timer_id != API_TIMER_ID_INVALID)
            {
                APIClearTimerCallback(f_ott_apps_software_version_cache.timer_id);
                f_ott_apps_software_version_cache.timer_id = API_TIMER_ID_INVALID;
            }

            /* register for cache refresh timer callback */
            if (OK != APISetTimerCallback(f_ott_apps_software_version_cache.cache_interval * 60 * 1000,
                                        NULL,
                                        TPAVersionFetchTimerCb,
                                        &f_ott_apps_software_version_cache.timer_id))
            {
                EPGE_ERROR_DBG(("HttpWriteCBForTpaVersion Timer callback registration failed"));
                f_ott_apps_software_version_cache.timer_id = API_TIMER_ID_INVALID;
            }

        }
    }
    else
    {
        EPGE_ERROR_DBG(("HttpWriteCBForTpaVersion memory allocation failed"));
        buffer_len = 0;
        length = 0u;
        f_ott_apps_software_version_cache.cache_status = PREINTOTTAPPS_SW_CACHE_STATUS_FAILURE;
        /* Retry in case of memory issue, other failures retry are handled in async notification */
        RetryTimerForTPAVersion();
    }

    if (user_data)
    {
        APIFree(user_data);
        user_data = NULL;
    }

    if (buffer_local)
    {
        APIFree(buffer_local);
        buffer_local = NULL;
    }

    EPGE_EXIT_DBG(("HttpWriteCBForTpaVersion"));
    return length;
}

static size_t HttpHeaderCBForTpaVersion(void *ptr, size_t size, size_t nmemb, void *prv_data)
{
    return (size * nmemb);
}

static void TPAVersionFetchTimerCb(ULONG timer_id, TAG param)
{
    EPGE_ENTRY_DBG(("TPAVersionFetchTimerCb"));

    PREINTOTTAPPFetchTPAVersionInfo();

    EPGE_EXIT_DBG(("TPAVersionFetchTimerCb"));
}

static STATUS IsSoftwareUpdateRequired(_in_ const char* app_name, _out_ BOOLEAN *sw_update_req)
{
    STATUS status = ERROR;
    UBYTE *version = NULL;
    UBYTE  stb_ver[OTT_APP_SOFTWARE_VERSION_MAX_LENGTH] = {0};
    char app_ver[OTT_APP_SOFTWARE_VERSION_MAX_LENGTH] = {0};
    *sw_update_req = FALSE;

    EPGE_ENTRY_DBG(("IsSoftwareUpdateRequired"));

    EPGE_DBG(("IsSoftwareUpdateRequired cache_status %x", f_ott_apps_software_version_cache.cache_status));
    if (NULL != f_ott_apps_software_version_cache.json_obj)
    {
        /* Get STB Sprint release version */
        version = GetReceiverSwVersion();
        if (OK != DIAGNOSTICS_GetSprintReleaseFromString(version, stb_ver))
        {
            EPGE_ERROR_DBG(("IsSoftwareUpdateRequired Failed to get sprint release version"));
            return ERROR;
        }
        else
        {
            EPGE_DBG(("IsSoftwareUpdateRequired retrieved Sprint release version %s", stb_ver));
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(f_ott_apps_software_version_cache.json_obj, app_name, (void *)&app_ver, OTT_APP_SOFTWARE_VERSION_MAX_LENGTH)))
        {
            EPGE_ERROR_DBG(("IsSoftwareUpdateRequired failed to fetch version for %s", app_name));
            return ERROR;
        }

        EPGE_DBG(("IsSoftwareUpdateRequired compare %s App version (%s) and STB version (%s)", app_name, app_ver, stb_ver));
        if (TRUE == CompareVersion(app_ver, stb_ver))
        {
            *sw_update_req = TRUE;
        } else
        {
            *sw_update_req = FALSE;
        }
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("IsSoftwareUpdateRequired App version cache is not available"));
        status = ERROR;
    }

    EPGE_DBG(("IsSoftwareUpdateRequired sw_update_req = %d ", *sw_update_req));
    EPGE_EXIT_DBG(("IsSoftwareUpdateRequired"));
    return status;
}

static BOOLEAN CompareVersion(_in_ UBYTE * app_version, _in_ UBYTE * stb_version)
{
    int len_app_ver = 0;
    int len_stb_ver = 0;
    char substr_app_ver[OTT_APP_SOFTWARE_SUB_VERSION_MAX_LENGTH] = {0};
    char substr_stb_ver[OTT_APP_SOFTWARE_SUB_VERSION_MAX_LENGTH] = {0};
    int app_ver_index = 0;
    int stb_ver_index = 0;
    int app_sub_ver = 0;
    int stb_sub_ver = 0;
    int sub_len1 = 0;
    int sub_len2 = 0;

    len_app_ver = strnlen_s((const char *)app_version, OTT_APP_SOFTWARE_VERSION_MAX_LENGTH);
    len_stb_ver = strnlen_s((const char *)stb_version, OTT_APP_SOFTWARE_VERSION_MAX_LENGTH);

    /* Iterate until length of both verison strings are checked */
    while (app_ver_index < len_app_ver || stb_ver_index < len_stb_ver)
    {
        sub_len1 = 0;
        sub_len2 = 0;
        memset_s(substr_app_ver, OTT_APP_SOFTWARE_SUB_VERSION_MAX_LENGTH, 0, OTT_APP_SOFTWARE_SUB_VERSION_MAX_LENGTH);
        memset_s(substr_stb_ver, OTT_APP_SOFTWARE_SUB_VERSION_MAX_LENGTH, 0, OTT_APP_SOFTWARE_SUB_VERSION_MAX_LENGTH);

        /* Remove any leading zero in app version */
        while (app_version[app_ver_index] == '0')
        {
            app_ver_index++;
        }

        /* Remove any leading zero in stb version */
        while (stb_version[stb_ver_index] == '0')
        {
            stb_ver_index++;
        }

        /* extract part version from app version */
        while (app_version[app_ver_index] != '.' && app_ver_index < len_app_ver)
        {
            substr_app_ver[sub_len1++] = app_version[app_ver_index++];
        }

        /* extract part version from stb version */
        while (stb_version[stb_ver_index] != '.' && stb_ver_index < len_stb_ver)
        {
            substr_stb_ver[sub_len2++] = stb_version[stb_ver_index++];
        }

        /* convert part version string to integer */
        app_sub_ver = atoi(substr_app_ver);
        stb_sub_ver = atoi(substr_stb_ver);

        /* check if app version is greater than stb version */
        if (app_sub_ver > stb_sub_ver)
        {
            EPGE_DBG(("CompareVersion App version is higher than stb version "));
            return TRUE;
        } /* check if app version is lesser than stb version */
        else if (app_sub_ver < stb_sub_ver)
        {
            EPGE_DBG(("CompareVersion App version is lesser than stb version "));
            return FALSE;
        }
        ++app_ver_index;
        ++stb_ver_index;
    }

    EPGE_DBG(("CompareVersion both App version and stb version are same"));
    return FALSE;
}

static SYSTEM_STATUS GetURLForTpaVersion(UBYTE *url)
{
    HDI_STATUS  status = NOT_OK;
    UBYTE       data[MAX_STB_PROPERTY_DATA_LENGTH] = {0};
    ULONG       actual_length = 0;
    UBYTE       *platform = NULL;

    EPGE_ENTRY_DBG(("GetURLForTpaVersion"));

    if (OK != (status = APIGetSTBProperty(STB_PROPERTY_MODEL_TYPE,
                                        MAX_STB_PROPERTY_DATA_LENGTH,
                                        data,
                                        &actual_length)))
    {
        EPGE_ERROR_DBG(("GetURLForTpaVersion get STB Model type failed"));
        return ERROR;
    }

    if ((USHORT)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE) == STB_PROPERTY_MODEL_TYPE_ULTRAV1)
    {
        platform = CSDS_MVS_SERVICE_DEVICE_TYPE_ULTRAV1;
    }
    else if ((USHORT)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE) == STB_PROPERTY_MODEL_TYPE_ULTRAV2)
    {
        platform = CSDS_MVS_SERVICE_DEVICE_TYPE_ULTRAV2;
    }
    else if ((USHORT)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE) == STB_PROPERTY_MODEL_TYPE_ULTI)
    {
        platform = CSDS_MVS_SERVICE_DEVICE_TYPE_ULTI;
    }
    else
    {
        EPGE_ERROR_DBG(("GetURLForTpaVersion STB Model type doesn't match : 0x%s", data));
        return ERROR;
    }

    snprintf((char*)url, CSDS_MVS_URL_MAX_LENGTH, "%s://%s:%u/%s?%s=%s"
                    , CSDS_HOST_SCHEMA
                    , CSDS_HOST_NAME
                    , CSDS_HOST_PORT
                    , CSDS_MVS_SERVICE_NAME
                    , CSDS_MVS_SERVICE_PARAM
                    , platform);

    EPGE_EXIT_DBG(("GetURLForTpaVersion"));
    return OK;
}

static void RetryTimerForTPAVersion(void)
{
    /* clear old timer, if present */
    if (f_ott_apps_software_version_cache.timer_id != API_TIMER_ID_INVALID)
    {
        APIClearTimerCallback(f_ott_apps_software_version_cache.timer_id);
        f_ott_apps_software_version_cache.timer_id = API_TIMER_ID_INVALID;
    }

    /* launch new timer based on retry index and retry interval (retry_interval * 1, retry_interval * 2, retry_interval * 3...) */
    if (f_ott_apps_software_version_cache.retry_index < f_ott_apps_software_version_cache.retry_max_count)
    {
        if (OK != APISetTimerCallback(f_ott_apps_software_version_cache.retry_interval * (f_ott_apps_software_version_cache.retry_index + 1) * 60 * 1000,
                                    NULL,
                                    TPAVersionFetchTimerCb,
                                    &f_ott_apps_software_version_cache.timer_id))
        {
            EPGE_ERROR_DBG(("RetryTimerForTPAVersion retry timer registration failed"));
            f_ott_apps_software_version_cache.timer_id = API_TIMER_ID_INVALID;
        }
        else
        {
            EPGE_DBG(("RetryTimerForTPAVersion retry timer registration success with delay = %d min", f_ott_apps_software_version_cache.retry_interval * (f_ott_apps_software_version_cache.retry_index + 1)));
            /* Increment the retry index for next retry */
            f_ott_apps_software_version_cache.retry_index++;
        }
    }
    else /* if retry reached max count, retry with default cache interval repeatedly until success */
    {
        if (OK != APISetTimerCallback(f_ott_apps_software_version_cache.cache_interval * 60 * 1000,
                                    NULL,
                                    TPAVersionFetchTimerCb,
                                    &f_ott_apps_software_version_cache.timer_id))
        {
            EPGE_ERROR_DBG(("RetryTimerForTPAVersion retry timer registration failed"));
            f_ott_apps_software_version_cache.timer_id = API_TIMER_ID_INVALID;
        }
        else
        {
            EPGE_DBG(("RetryTimerForTPAVersion retry timer registration success with delay = %d min", f_ott_apps_software_version_cache.cache_interval));
        }
    }
}

/*SYSTEM_STATUS_IS_OK(status) fails for 'SYSTEM_STATUS_NOT_OK' hence this utility.*/
static BOOLEAN IsSystemStatusOK(uint32_t status)
{/*SYSTEM_STATUS_IS_OK(status) fails for 'SYSTEM_STATUS_NOT_OK' hence this utility.*/
    BOOLEAN ret = FALSE;

    if (SYSTEM_STATUS_NOT_OK != status && SYSTEM_STATUS_IS_OK(status))
    {
        ret = TRUE;
    }

    EPGE_DBG(("IsSystemStatusOK %d", ret));
    return ret;
}

/************************************************************************************
 *  Function    : CheckProvStatus
 *
 *  Description : IT checks the provision status with the old and the new DRM keys and
 *                 also see if provision is going to start immediately
 *
 *  Parameters  : prov_name = name of the provision type
 *                is_allowed [out] -TRUE if boot on suspend is allowed
 *                reason - denial reason
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
 ***********************************************************************************/
static STATUS CheckProvStatus(_in_ const char* prov_name,_out_ BOOLEAN *is_allowed, _out_ OTTAPP_DENIAL_REASON *reason)
{
    ottapp_prov_info prov_info = {0};
    PROVISION_STATUS prov_stat = PROVISION_STATUS_FAILED;
    STATUS  status = ERROR;
    int diff = -1;
    BOOLEAN prov_starting_immediate = FALSE;

    if((prov_name != NULL) && (is_allowed !=NULL) && (reason != NULL))
    {
#ifdef FEATURE_PROVISION_SUPPORT
        *is_allowed = FALSE;
        *reason = OTTAPP_DENIAL_REASON_PROV_NOT_READY;
        prov_stat = APIProvisionGetStatus(prov_name, &prov_info);
        if (prov_stat == PROVISION_STATUS_SUCCESS)
        {
            /*
            ** First check if provision is success with old keys,
            ** else check if its success with new DRM keys
            */
            if (strncmp_s(prov_info.error_code,
                          sizeof(prov_info.error_code),
                          PROVISION_SUCCESS_ERROR_CODE,
                          strnlen_s(PROVISION_SUCCESS_ERROR_CODE, PROVISION_SUCCESS_ERROR_CODE_STRING_MAX),
                          &diff) == EOK)
            {
                if (diff == 0)
                {
                    prov_stat = APIProvisionCheckIfProvisionStarting(prov_name,&prov_starting_immediate);
                    if ((prov_stat == PROVISION_STATUS_FAILED) || (prov_starting_immediate == FALSE))
                    {
                        *is_allowed = TRUE;
                        *reason = OTTAPP_DENIAL_REASON_NONE;
                        EPGE_DBG(("CheckProvStatus: Provisioning successfull..allow app launch "));
                    }
                    status = OK;
                }
                else
                {
                    if (strncmp_s(prov_info.error_code,
                          sizeof(prov_info.error_code),
                          PROVISION_UPDATE_SUCCESS_ERROR_CODE,
                          strnlen_s(PROVISION_UPDATE_SUCCESS_ERROR_CODE, PROVISION_UPDATE_SUCCESS_ERROR_CODE_STRING_MAX),
                          &diff) == EOK)
                    {
                        if (diff == 0)
                        {
                            *is_allowed = TRUE;
                            *reason = OTTAPP_DENIAL_REASON_NONE;
                            EPGE_DBG(("CheckProvStatus: Provisioning Update successfull..allow app launch "));
                        }
                        else
                        {
                            EPGE_DBG(("CheckProvStatus: Provisioning not yet ready.. Do not allow app launch reason :%d ",reason));
                        }
                    }
                }
                status = OK;
            }
            else
            {
                EPGE_DBG(("CheckProvStatus: Failed [in safec] to compare prov error code"));
            }
        }
        else
        {
            EPGE_DBG(("CheckProvStatus: Failed to fetch the provision status for the given provision name"));
        }
#endif
    }
}

/************************************************************************************
 *  Function    : MapPreintottAppIdToProvisionAppId
 *
 *  Description : Maps the ott app id with the Provision module app id
 *
 *  Parameters  : preintott_app_id [IN] -App id preintott app id
 *                prov_app_id -provision module app id
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
 ***********************************************************************************/
static STATUS MapPreintottAppIdToProvisionAppId(PREINTOTTAPPS_AUX_INFO_REQ_APP preintott_app_id,PROVISION_INFO_APP_ID *prov_app_id)
{
    STATUS  status = OK;

    EPGE_ENTRY_DBG(("MapPreintottAppIdToProvisionAppId:Entry"));

    if(prov_app_id != NULL)
    {
        switch (preintott_app_id)
        {
            case PREINTOTTAPPS_AUX_INFO_REQ_APP_YOUTUBE:
            {
                *prov_app_id = PROVISION_INFO_APP_YOUTUBE;
            }
            break;
            case PREINTOTTAPPS_AUX_INFO_REQ_APP_AMAZON:
            {
                *prov_app_id = PROVISION_INFO_APP_AMAZON;
            }
            break;
            case PREINTOTTAPPS_AUX_INFO_REQ_APP_NETFLIX:
            {
                *prov_app_id = PROVISION_INFO_APP_NETFLIX;
            }
            break;
            case PREINTOTTAPPS_AUX_INFO_REQ_APP_WPEBROWSER:
            {
                *prov_app_id = PROVISION_INFO_APP_WPEBROWSER;
            }
            break;
            default:
            {
                *prov_app_id = PROVISION_INFO_APP_INVALID;
                status = NOT_OK;
                EPGE_ERROR_DBG(("MapPreintottAppIdToProvisionAppId error Invalid app "));
                break;
            }
        }
    }
    else
    {
        status = NOT_OK;
        EPGE_ERROR_DBG(("MapPreintottAppIdToProvisionAppId input app id is not valid"));
    }
    return status;
}
