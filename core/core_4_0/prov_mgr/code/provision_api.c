/*
 * Copyright (c) Synamedia Limited 2021
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * provision_api.c
 * ============================
 *
 * @Author - Anto Pradiph
 * @Created date - 18-02-2021
 *
 * @brief - This file contains the APIs to be exposed from provision module to other modules
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "system_common.h"
#include "systemalarm.h"
#include "systemitc_api.h"
#include "type.h"
#include "apitype.h"
#include "netutils.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#include "xprov_helper.h"
#include "provision_api.h"
#include "provision_init.h"
#include "provision_platform.h"
#include "provision_http.h"

#include "provision_task.h"
#include "xapp_helper_properties.h"

#define ERR_LEN         10
#define THRESHOLD_TIME_IN_TICKS_TO_PROV_START       3000//30secs
static UBYTE f_provision_req_app_name[XPROV_NAME_SIZE] = XAPP_NAME_NETFLIX;
static NOTIFICATION_CLIENT_INFO f_client_info[MAX_NO_OF_NOTIFICATION_CLIENT] = {0};
static STATUS MapAppNametoProvisionName(uint8_t* app_name, uint8_t* provision_name);
static STATUS MapProvisionNameToAppName(uint8_t* provision_name, uint8_t* app_name);


/******************************************************************************
 * @brief   Registers the OTT APP callback for provision status notification
 *
 * @param   client_name - Name of the client
 *          call_back - registered callback
 *
 *
 * @return  None
 ******************************************************************************/
void Provision_RegisterClient(uint8_t* client_name, PROVSTAT_NOTIFICATION_CB call_back)
{
    uint8_t idx=0;
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    for (; idx < MAX_NO_OF_NOTIFICATION_CLIENT; idx++)
    {
        if ( f_client_info[idx].callback == NULL)
        {
            if (EOK == memset_s(f_client_info[idx].client_name,
                       sizeof(f_client_info[idx].client_name), '\0',
                       sizeof(f_client_info[idx].client_name)))
            {

                if (EOK == strncpy_s(f_client_info[idx].client_name,
                                         sizeof(f_client_info[idx].client_name),
                                         client_name,
                                         strnlen_s(client_name, sizeof(f_client_info[idx].client_name))))
                {
                    f_client_info[idx].callback = call_back;
                    break;
                }
                else
                {
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed to reset memory"));
                }
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed to copy client name "));
            }
        }
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
}


/******************************************************************************
 * @brief   Retrieves the provision status
 *
 * @param   app_name - app name [in]
 *          ott_info - provision info [out]
 *
 * @return  PROVISION_STATUS_FAILED - on failure
 *          PROVISION_STATUS_SUCCESS - on  success
 ******************************************************************************/
PROVISION_STATUS APIProvisionGetStatus(const uint8_t* app_name, ottapp_prov_info* ott_info)
{
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;
    uint8_t* provisoning_name[XPROV_NAME_SIZE] = {""};
    uint32_t prov_errcode = 0;
    uint32_t prov_status = 0;
    STATUS status = NOT_OK ;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    if ((app_name != NULL) && (ott_info != NULL))
    {
        status = MapAppNametoProvisionName(app_name, provisoning_name);

        if (status == OK)
        {
             status = Provision_GetStatus(provisoning_name,&prov_status,&prov_errcode);

             if( status == OK)
             {
                 ott_info->status = prov_status;

                 switch(prov_status)
                 {
                     case PROVISIONING_STATUS_OK:
                     {
                        if(TRUE == Provision_CheckUpdateCompletion())
                        {
                            snprintf(ott_info->error_code,ERR_LEN,"PP:%d",PROVISON_PLATFORM_ERROR_UPDATE_OK);
                        }
                        else
                        {
                            snprintf(ott_info->error_code,ERR_LEN,"PP:%d",PROVISON_PLATFORM_ERROR_OK);
                        }
                     }
                     break;

                     case PROVISIONING_STATUS_IN_PROGRESS:
                     {
                         snprintf(ott_info->error_code,ERR_LEN,"PP:%d",PROVISON_PLATFORM_ERROR_UNDEFINED);
                     }
                     break;

                     default:
                     {
                         if (((prov_errcode >= PROVISON_PLATFORM_ERROR_CODE_START) &&
                              (prov_errcode <= PROVISON_PLATFORM_ERROR_CODE_END))||
                              (prov_errcode == PROVISON_PLATFORM_ERROR_CODE_UNKNOWN))
                         {
                              snprintf(ott_info->error_code,ERR_LEN,"PP:%d",prov_errcode);
                         }
                         else if ((prov_errcode >=PROVISON_NW_ERROR_CODE_SPECIFIC_START) &&
                                 (prov_errcode <=PROVISON_NW_ERROR_CODE_SPECIFIC_END))
                         {
                              snprintf(ott_info->error_code,ERR_LEN,"PN:%d",prov_errcode);
                         }
                         else if ((prov_errcode >=PROVISON_NW_ERROR_CODE_GENERIC_GET_START) &&
                                  (prov_errcode <=PROVISON_NW_ERROR_CODE_GENERIC_GET_END))
                         {
                              snprintf(ott_info->error_code,ERR_LEN,"PDH:%d",
                                                 (prov_errcode % PROVISION_GET_DRM_NW_ERROR_OFFSET));
                         }
                         else if ((prov_errcode >=PROVISON_NW_ERROR_CODE_GENERIC_SET_START) &&
                                 (prov_errcode <=PROVISON_NW_ERROR_CODE_GENERIC_SET_END))
                         {
                              snprintf(ott_info->error_code,ERR_LEN,"PSH:%d",
                                                 (prov_errcode % PROVISION_SET_PROV_STAT_NW_ERROR_OFFSET));
                         }
                         else if ((prov_errcode >=PROVISON_NW_ERROR_CODE_SPECIFIC_SERVER_START) &&
                                 (prov_errcode <=PROVISON_NW_ERROR_CODE_SPECIFIC_SERVER_END))
                         {
                              snprintf(ott_info->error_code,ERR_LEN,"PS:%d",prov_errcode);
                         }
                         else
                         {
                             snprintf(ott_info->error_code,ERR_LEN,"PP:%d",PROVISON_PLATFORM_ERROR_CODE_UNKNOWN);
                             PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "unknown  error code  ..:%d!!",prov_errcode));
                         }
                     }
                      break;
                }
                 ret_status = PROVISION_STATUS_SUCCESS;
             }
             else
             {
                  PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed APIProvision_GetStatus for  provisioning name ..:%s!!",provisoning_name));
             }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed to find the prov name for the given appname!!"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed APIProvision_GetStatus for NULL provisioning name ..:%s!!"));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}

/******************************************************************************
 * @brief   Initiates the provisioning process
 *
 * @param   app_name - provisioning name input
 *
 * @return  PROVISION_STATUS_FAILED - on failure
 *          PROVISION_STATUS_SUCCESS - success
 ******************************************************************************/
PROVISION_STATUS PROVISION_ManualTrigger(uint8_t* app_name)
{
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;
    PL_PROVISION_TASK_MSG msg = {EV_INVALID};
    SYSTEM_STATUS status = NOT_OK;
    uint8_t* prov_name = NULL;
    STATUS  stat = NOT_OK;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    /*****************************************************************
        ToDo : if required check if prov modue init is successfull
    *****************************************************************/
    if (app_name != NULL)
    {
        msg.event = EV_NU_MANUAL_PROV_TRIGGER;
        prov_name = msg.event_pld.manual_prov_req_pld.provisioning_name ;

        stat = MapAppNametoProvisionName(app_name, prov_name);
        if (stat == OK)
        {
             PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "PROVISION_ManualTrigger app name requested is  : %s..!!",app_name));
             if (EOK == strncpy_s(f_provision_req_app_name, XPROV_NAME_SIZE, app_name, strnlen_s(app_name, XPROV_NAME_SIZE)))
             {
                   stat = OK;
                   PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "stored f_provision_req_app_name : %s..!!",f_provision_req_app_name));
             }
            status = Provision_PostEvent(&msg);
            if (SYSTEM_STATUS_IS_OK(status))
            {
                ret_status = PROVISION_STATUS_SUCCESS;
            }
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Invalid Param ..!!"));
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}

/******************************************************************************
 * @brief   Notifies the provisiong status
 *
 * @param   app_name - provisioning name input
 *          status - status of provisioning
 *          error_code - errror applicable on failure
 *
 * @return  PROVISION_STATUS_FAILED - on failure
 *          PROVISION_STATUS_SUCCESS - success
 ******************************************************************************/
void Provision_NotifyStatus(uint8_t* provision_name, uint32_t status, uint32_t error_code)
{
    static UBYTE error_code_str[PROVISION_ERROR_CODE_STRING_LEN_MAX] = {0};
    static UBYTE status_str[PROVISION_STATUS_STRING_LEN_MAX] = {0};
    static UBYTE app_name[XPROV_NAME_SIZE] = {0};
    uint8_t idx=0;
    STATUS stat = NOT_OK;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "provision name : %s ...!!",provision_name));
    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Input prov status :   ..:%d!!",status));
    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Input error code:  ..:%d!!",error_code));

    switch(status)
    {
        case PROVISIONING_STATUS_OK:
        {
            snprintf(error_code_str, ERR_LEN, "PP:%d",PROVISON_PLATFORM_ERROR_OK);
            snprintf(status_str, strnlen_s("ok",PROVISION_STATUS_STRING_LEN_MAX)+1, "ok");
        }
        break;

        case PROVISIONING_STATUS_IN_PROGRESS:
        {
            snprintf(error_code_str, ERR_LEN, "PP:%d",PROVISON_PLATFORM_ERROR_UNDEFINED);
            snprintf(status_str, strlen("inProgress")+1, "inProgress");
        }
        break;

        case PROVISION_STATUS_STARTING:
        {
            snprintf(error_code_str, ERR_LEN, "PP:%d",PROVISON_PLATFORM_ERROR_UNDEFINED);
            snprintf(status_str, strnlen_s("starting",PROVISION_STATUS_STRING_LEN_MAX)+1, "starting");
        }
        break;

        default:
        {
            snprintf(status_str, strlen("notOk")+1, "notOk");

            if (((error_code >= PROVISON_PLATFORM_ERROR_CODE_START) &&
                  (error_code <= PROVISON_PLATFORM_ERROR_CODE_END)) ||
                  (error_code == PROVISON_PLATFORM_ERROR_CODE_UNKNOWN))
            {
                snprintf(error_code_str, ERR_LEN, "PP:%d",error_code);
            }
            else if ((error_code >=PROVISON_NW_ERROR_CODE_SPECIFIC_START)  &&
                    (error_code <=PROVISON_NW_ERROR_CODE_SPECIFIC_END))
            {
                snprintf(error_code_str, ERR_LEN, "PN:%d", error_code);
            }
            else if ((error_code >=PROVISON_NW_ERROR_CODE_GENERIC_GET_START) &&
                    (error_code <=PROVISON_NW_ERROR_CODE_GENERIC_GET_END))
            {
                snprintf(error_code_str, ERR_LEN, "PDH:%d",
                        (error_code % PROVISION_GET_DRM_NW_ERROR_OFFSET));
            }
            else if ((error_code >=PROVISON_NW_ERROR_CODE_GENERIC_SET_START) &&
                    (error_code <=PROVISON_NW_ERROR_CODE_GENERIC_SET_END))
            {
                snprintf(error_code_str, ERR_LEN, "PSH:%d",
                        (error_code % PROVISION_SET_PROV_STAT_NW_ERROR_OFFSET));
            }
            else if ((error_code >=PROVISON_NW_ERROR_CODE_SPECIFIC_SERVER_START) &&
                    (error_code <=PROVISON_NW_ERROR_CODE_SPECIFIC_SERVER_END))
            {
                snprintf(error_code_str,ERR_LEN,"PS:%d",error_code);
            }
            else
            {
                snprintf(error_code_str, ERR_LEN, "PP:%d", PROVISON_PLATFORM_ERROR_CODE_UNKNOWN);
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "unknown  error   ..:%d!!",error_code));
            }
        }
        break;
    }


    stat = MapProvisionNameToAppName(provision_name, app_name);
    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Notified appname : %s ...!!",app_name));
    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Notified provision_name : %s ...!!",provision_name));
    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Notified Prov status string:   ..:%s!!",status_str));
    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Notified error code string:  ..:%s!!",error_code_str));

    if (stat == OK)
    {
        for (; idx < MAX_NO_OF_NOTIFICATION_CLIENT; idx++)
        {
            if (f_client_info[idx].callback != NULL)
            {
                f_client_info[idx].callback(app_name, status_str, error_code_str);
            }
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Failed to find the appname for the given provision name ..!!"));
    }


    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
}

/******************************************************************************
 * @brief   Checks if provision is going to start within the x secs(x -read from config)
 *
 * @param   app_name - app name [in]
 *          prov_starting_immediate [out] - TRUE if provision is going to start within x secs
 *
 * @return  PROVISION_STATUS_FAILED - on failure
 *          PROVISION_STATUS_SUCCESS - on  success
 ******************************************************************************/
PROVISION_STATUS APIProvisionCheckIfProvisionStarting(const uint8_t* app_name, BOOLEAN* prov_starting_immediate)
{
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;
    uint8_t provisoning_name[XPROV_NAME_SIZE] = "";
    uint32_t timer_expiry = 0;
    STATUS status = NOT_OK;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    if ((app_name != NULL) && (prov_starting_immediate != NULL))
    {
        status = MapAppNametoProvisionName(app_name, provisoning_name);

        if (status == OK)
        {
             status = Provision_GetTimeToProvisionStart(provisoning_name,&timer_expiry);
             if( status == OK)
             {
                /*
                ** If the time left for timer expiry is less than THRESHOLD_TIME_IN_TICKS_TO_PROV_START,
                ** it implies that provision is going to start  immediately
                */
                if((timer_expiry  <= OSTimeGet()) || ((timer_expiry  - OSTimeGet()) <= THRESHOLD_TIME_IN_TICKS_TO_PROV_START))
                {
                    *prov_starting_immediate = true;
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Provision starting immediately...!!"));
                }
                else
                {
                    *prov_starting_immediate = false;
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Provision is not starting immediately...!!"));
                }
                ret_status = PROVISION_STATUS_SUCCESS;
             }
        }
    }
    return ret_status;
}

/******************************************************************************
 * @brief   Sets application state witht the provisioning module
 *
 * @param   app_id(in) - OTT app id
 *          app_state (in)- state of OTT app
 *
 * @return  NOT_OK - on failure
 *          OK - success
 ******************************************************************************/
void APIProvisionSetOTTAppState(PROVISION_INFO_APP_ID app_id,PROVISION_APP_STATE app_state,uint8_t* app_name)
{
    STATUS status = NOT_OK;
    uint8_t* prov_name = NULL;
    PL_PROVISION_TASK_MSG msg = {0};

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    if(app_name != NULL)
    {
        msg.event = EV_NU_SET_APP_STATE;
        prov_name = msg.event_pld.app_state_pld.provisioning_name;
        status = MapAppNametoProvisionName(app_name, prov_name);
        if (status == OK)
        {
            if ((app_id != PROVISION_INFO_APP_INVALID) && (app_id != PROVISION_INFO_APP_MAX))
            {
                msg.event_pld.app_state_pld.app_id = app_id;
                msg.event_pld.app_state_pld.app_state = app_state;
                status = Provision_PostEvent(&msg);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,
                                    "Failed to post provision event %x",msg.event));
                }
            }
        }
    }
}

/******************************************************************************
 * @brief   Gets the provision name corresponding to the input appname
 *
 * @param   app_name - app name [in]
 *          provision_name - provision name [out]
 *
 * @return  NOT_OK - on failure
 *          OK - success
 ******************************************************************************/
static STATUS MapAppNametoProvisionName(uint8_t* app_name, uint8_t* provision_name)
{
    int diff = TRUE;
    STATUS ret_status = NOT_OK;
    PROVISION_STATUS stat = PROVISION_STATUS_FAILED;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "input app_name : %s..!!",app_name));

    stat = Provision_GetProvNameByAppName(app_name,provision_name);

    if(stat==PROVISION_STATUS_SUCCESS)
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "provision_name : %s..!!",provision_name));
        ret_status = OK;
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return ret_status;
}


/******************************************************************************
 * @brief   Gets the appname corresponding to the input provision name
 *
 * @param   provision_name - provision name [in]
 *          app_name - app name [out]
 *
 * @return  NOT_OK - on failure
 *          OK - success
 ******************************************************************************/
static STATUS MapProvisionNameToAppName(uint8_t* provision_name, uint8_t* app_name)
{
    int diff = TRUE;
    STATUS stat = NOT_OK;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "input provision name : %s..!!",provision_name));

    if (EOK == strncmp_s(provision_name, XPROV_NAME_SIZE, "Netflix-Widevine", strnlen_s("Netflix-Widevine",XPROV_NAME_SIZE), &diff))
    {
        if (diff == FALSE)
        {
            if (EOK == strncpy_s(app_name, XPROV_NAME_SIZE, f_provision_req_app_name, strnlen_s(f_provision_req_app_name, XPROV_NAME_SIZE)))
            {
                stat = OK;
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "out app_name : %s..!!",app_name));
            }
        }
        else
        {
            /************************************************************
                 ToDo : To be enhanced to handle other apps in furture
             ************************************************************/
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "appname matching to provision name not found ..!!"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "string compare fails [safec] ..!!"));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit ..!!"));
    return stat;
}

