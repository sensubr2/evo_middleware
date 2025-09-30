/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : DUPM(Device User Profile Manager)
*  File Name         : upm_api.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <stdint.h>
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apiprov.h"
#include "netutils.h"
#include "memman.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "http_api_async.h"
#include "dupm_api.h"
#include "dupm_task.h"
#include "dupm_int.h"
#include "dupm_init.h"
#include "dupmc_int.h"
#include "dupm_prop_listener.h"
#include "dupmc_cache.h"
/*For debugs*/
#include "coredbg.h"
#include "apixdbg.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

#define IS_INVALID_OPERATION(oper)       ((oper <= DUPM_API_OPERATION_TYPE_UNDEF) && (oper >= DUPM_API_OPERATION_TYPE_LAST_VALUE))
#define IS_INVALID_PROPERTY(prop)        ((prop <= DUPM_API_PROPERTY_UNDEF) && (prop >= DUPM_API_PROPERTY_LAST_VALUE))
#define IS_NULL(x)                       (x == NULL)

extern SYSTEMUTIL_DLIST_List_t f_dupm_request_list;
extern SYSTEMUTIL_CTX_Context f_dupm_sysutil_context;

#ifdef ENABLE_DUPM_CMDC_AGENT
static DUPM_API_STATUS SendSmartCardInfo( DUPM_API_PARAM_SMART_CARD_INFO *sc_info );
#endif /* ENABLE_DUPM_CMDC_AGENT */

#ifdef ENABLE_DUPMC
static STATUS HandleSyncPropertyRequest(DUPM_API_PROPERTY_REQUEST *request);
static STATUS ValidatePropertyToRegister(uint32_t num_of_props,DUPM_API_PROPERTY *property_list);
#endif


/*******************************************************************************
 *  Function Name : ValidOpTypeOnProperty
 *  Description   : Validates whether the operation type can be performed with the property
 *
 *  Parameters    : [in] prop => DUPM property
 *                  [in] op_type => Operation type
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
static STATUS ValidOpTypeOnProperty(DUPM_API_PROPERTY prop,DUPM_API_OPERATION_TYPE op_type)
{
    STATUS status = NOT_OK;

    switch(prop)
    {
        case DUPM_API_PROPERTY_PROVISIONING_INFO:
            if(op_type == DUPM_API_OPERATION_TYPE_GET)
            {
                status = OK;
            }
            break;
         case DUPM_API_PROPERTY_USER_RATING:
         case DUPM_API_PROPERTY_USER_RATING_POST:
            if(op_type == DUPM_API_OPERATION_TYPE_SET)
            {
                status = OK;
            }
            break;
        /*Properties supporting both GET and SET operations should be added here*/
        case DUPM_API_PROPERTY_SYNCHRONIZE_FAVOURITE:
            status = OK;
            break;
        default:
            break;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : ValidatePropertyRequests
 *  Description   : Validates whether the property requests are valid to perform
 *
 *  Parameters    : [in] request => property request
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
static STATUS ValidatePropertyRequests(DUPM_API_PROPERTY_REQUEST *request)
{
    STATUS status = OK;
    uint32_t prop_idx = 0;
    uint32_t prov_info_idx = 0;
    DUPM_API_PROPERTY_INFO *prop_info = NULL;
    DUPM_API_PROVISION_INFO_TYPE req_prov_info_type = DUPM_API_PROVISION_INFO_TYPE_UNDEF;

    if((request->num_of_property == 0)||(request->property_info == NULL)
       ||IS_INVALID_OPERATION(request->operation_type))
    {
        status = NOT_OK;
        return status;
    }
    else
    {
        prop_info = request->property_info;
    }

    for(;(prop_idx < request->num_of_property)&&(status == OK);prop_idx++,prop_info++)
    {
        switch(prop_info->type)
        {
            /*As prop_info->property_data is an union, check here against any member*/
#ifdef ENABLE_DUPMC
            case DUPM_API_PROPERTY_PROVISIONING_INFO:
            {
                /* For provision info request if the prov info type is not the one defined in config file return error */
                if ((IS_NULL(prop_info->property_data.provisioning_info_list)))
                {
                    status = NOT_OK;
                }
                else
                {
                   if (DUPM_GetProvInfoVersion() == DUPM_PROV_INFO_VER_V2)
                   {
                        for(; (prov_info_idx < prop_info->property_data.provisioning_info_list->num_of_prov_info) && (status == OK); prov_info_idx++)
                        {
                            if (prop_info->property_data.provisioning_info_list->prov_info[prov_info_idx].provision_info_type != DUPM_GetProvInfoType())
                            {
                               status = NOT_OK;
                            }
                        }
                   }
                }
            }
            break;
#endif
#ifdef ENABLE_DUPM_CMDC_AGENT
            case DUPM_API_PROPERTY_USER_RATING:
#endif
                if(IS_NULL(prop_info->property_data.user_rating_info))
                {
                    status = NOT_OK;
                }
                break;
#ifdef ENABLE_DUPM_CMDC_AGENT
            case DUPM_API_PROPERTY_USER_RATING_POST:
                if(IS_NULL(prop_info->property_data.user_rating_post_info))
                {
                    status = NOT_OK;
                }
                break;
#endif
             default:
                status = NOT_OK;
                break;
        }

        if(status != OK)
        {
             DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ValidatePropertyRequests","Invalid property passed:%d",prop_info->type));
        }
        else
        {
            status = ValidOpTypeOnProperty(prop_info->type,request->operation_type);
            if(status != OK)
            {
                 DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ValidatePropertyRequests","Invalid operation %d on property: %d",
                                                            request->operation_type,prop_info->type));
            }
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : DUPM_API_SendPropertyRequest
 *  Description   : Sends the property requests to the UPM server. Request for multiple
 *                  properties can be done together, however there some conditions mentioned
 *                  in the below note. This interface works in two modes, sync and async.
 *                  The requests for the property which can be done, can be mix of both for
 *                  which responses are expected in async as well as sync mode. If the response
 *                  is identified to be in Async mode, a request handle will be allocated and
 *                  the response would be given out by the callback registered.
 *
 *                  NOTE:
 *                      All the proeprties requested should be those whose responses
 *                          would be only in one direction, either SET or GET.
 *                      If there are mix of properties whose responses would be in async and sync
 *                          mode, then the response for all the properties would be in async mode
 *
 *
 *  Parameters    : [in-out] request => property requests
 *                  [in] Clbk => Callback for giving out response in async mode
 *                  [in] request_handle => Request handle in case the response is given out in
 *                                         async mode.
 *  Changes       :
 *  Returns       : DUPM_API_STATUS_INVALID_PARAMETER => in case of invalid parameters
 *                  DUPM_API_STATUS_UNINTIALIZED => DUPM is not initialized.
 *                  DUPM_API_STATUS_NETWORK_NOT_CONNECTED => No network connection
 *                  DUPM_API_STATUS_AWAITING_RESPONSE => This would be returned in case when the
 *                      responses for all the properties requested would be in sync mode, but the
 *                      DUPM cache doesn't yet have the data to repond with.
 *                  DUPM_API_STATUS_ASYNCH => The reponses for the property requests would be
 *                      responded via the callback passed.
 *                  DUPM_API_STATUS_OK => Property requests are successfull and responded back.
 *                  DUPM_API_STATUS_NOT_OK => In case of any failure.
 ******************************************************************************/
DUPM_API_STATUS DUPM_API_SendPropertyRequest(DUPM_API_PROPERTY_REQUEST *request,
                                             DUPM_API_ResponseListenerCb Clbk,
                                             DUPM_API_HANDLE *request_handle)
{
    DUPM_API_STATUS dupm_status = DUPM_API_STATUS_NOT_OK;
    STATUS status;
    uint32_t prop_idx = 0;
    UBYTE prop_req_mode = DUPM_SYNC_MODE_REQUEST;
    DUPM_API_PROPERTY_INFO *prop_info;
    BOOLEAN bool_status;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_API_SendPropertyRequest","Entry"));

    if(request == NULL)
    {
        dupm_status = DUPM_API_STATUS_INVALID_PARAMETER;
        return dupm_status;
    }

    status = ValidatePropertyRequests(request);
    if(status != OK)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_API_SendPropertyRequest","Invalid Request"));
        dupm_status = DUPM_API_STATUS_INVALID_PARAMETER;
        return dupm_status;
    }

    bool_status = DUPM_GetInitStatus();
    if(bool_status == FALSE)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_API_SendPropertyRequest","DUPM uninitialized"));
        dupm_status = DUPM_API_STATUS_UNINTIALIZED;
        return dupm_status;
    }

    /*Check the network status. If the network status is 'Not connected' then the request should not
      be handled*/
    status = IsNetworkConnected();
    if(status != OK)
    {
        /*Network connection problem. Returning here*/
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_API_SendPropertyRequest","Network not connected"));
        dupm_status = DUPM_API_STATUS_NETWORK_NOT_CONNECTED;
        return dupm_status;
    }

#ifdef ENABLE_DUPMC
    if ((HTTP_API_SECURITY_MODE_CLEAR_SCHEME != DUPM_GetSecurityMode()) && (FALSE == IsSACEstablished()))
    {
        /*SAC not established. Returning here*/
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_API_SendPropertyRequest","SAC not established"));
        dupm_status = DUPM_API_STATUS_SAC_FAILURE;
        return dupm_status;
    }
#endif

    /*Check if all the properties are to be responded in Sync. If any property is to be responded in
      async mode all the properties will be responded in asynchrounous mode*/
    prop_info = request->property_info;
    for(;prop_idx < request->num_of_property;prop_idx++,prop_info++)
    {
        prop_req_mode |= GetPropertyRequestMode(prop_info->type, request->operation_flag);
    }

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_API_SendPropertyRequest","prop_req_mode = %d",prop_req_mode));

#ifdef ENABLE_DUPMC
    /*Only the sync property responses and requested through DUPMC are cached*/
    if((prop_req_mode == DUPM_SYNC_MODE_REQUEST)&&(request->operation_type == DUPM_API_OPERATION_TYPE_GET))
    {
        dupm_status = FetchPropertyInfoFromDUPMCache(request->num_of_property,request->property_info);
        if(dupm_status != DUPM_API_STATUS_OK)
        {
            /* Sync Property information is not available in the cache, Post an event to DUPM task to check the status of cache and take action
               accordingly */
            status = HandleSyncPropertyRequest(request);
            if( status != OK )
            {
                 dupm_status = DUPM_API_STATUS_NOT_OK;
            }
        }
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_API_SendPropertyRequest","Return status = %d",dupm_status));
        return dupm_status;
    }
#endif
    if((prop_req_mode & DUPM_ASYNC_MODE_REQUEST) || (prop_req_mode & DUPM_ASYNC_MODE_FORCED_SERVER_REQUEST))
    {
        /*Property information needs to be responded in async mode. Check if the parameters required
          for async are present*/
        if(IS_NULL(request_handle))
        {
            dupm_status = DUPM_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_API_SendPropertyRequest","Adding property request"));
            dupm_status = DUPM_AddPropertyRequest(request,Clbk,request_handle,prop_req_mode);
            if(SYSTEM_STATUS_IS_OK(dupm_status))
            {
                dupm_status = DUPM_API_STATUS_ASYNCH;
            }
        }
    }
    return dupm_status;
}

#ifdef ENABLE_DUPMC
/*******************************************************************************
 *  Function Name : HandleSyncPropertyRequest
 *  Description      : Handles Sync Property Request
 *
 *  Parameters      : [in] property request information
 *  Changes          :
 *  Returns            : void
 ******************************************************************************/
static STATUS HandleSyncPropertyRequest(DUPM_API_PROPERTY_REQUEST *request)
{
    uint32_t loop_idx = 0;
    STATUS dupm_status         = NOT_OK;
    SYSTEM_STATUS   sys_status = SYSTEM_STATUS_NOT_OK;
    PL_DUPM_TASK_MSG msg;
    PL_DUPM_SYNC_PROPERTY_INFO *dupm_sync_property_info;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleSyncPropertyRequest","Entry"));

    dupm_sync_property_info = (PL_DUPM_SYNC_PROPERTY_INFO *)DUPMC_MALLOC(sizeof(PL_DUPM_SYNC_PROPERTY_INFO));
    if(dupm_sync_property_info != NULL)
    {
        dupm_sync_property_info->prop_type_list = (DUPM_API_PROPERTY *)DUPMC_MALLOC((sizeof(DUPM_API_PROPERTY) * request->num_of_property));
        if(dupm_sync_property_info->prop_type_list != NULL)
        {
            dupm_sync_property_info->number_of_prop = request->num_of_property;

            for(loop_idx = 0; loop_idx < request->num_of_property; loop_idx++)
            {
                dupm_sync_property_info->prop_type_list[loop_idx] = request->property_info[loop_idx].type;
            }

            msg.event   = DUPM_EV_ON_DEMAND_SYNC_PROP_REQ;
            msg.payload = dupm_sync_property_info;
            sys_status  = DUPM_PostEvent(&msg);

            if(SYSTEM_STATUS_IS_OK(sys_status))
            {
                dupm_status = OK;
            }
            else
            {
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleSyncPropertyRequest","Post Event Failed"));
                DUPMC_FREE(dupm_sync_property_info->prop_type_list);
                DUPMC_FREE(dupm_sync_property_info);
            }
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleSyncPropertyRequest","Memory allocation failed"));
            DUPMC_FREE(dupm_sync_property_info);
        }
    }

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleSyncPropertyRequest","Exit"));
    return dupm_status;
}

/*******************************************************************************
 *  Function Name : ValidatePropertyToRegister
 *  Description   : Validates properies for register listener callback.
 *
 *  Parameters    : [in] num_of_props => number of properties
 *                  [property_list] => Property list
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
static STATUS ValidatePropertyToRegister(uint32_t num_of_props,DUPM_API_PROPERTY *property_list)
{
    STATUS status = OK;
    while(num_of_props--)
    {
        if(IS_INVALID_PROPERTY(*property_list))
        {
            status = NOT_OK;
            break;
        }
        property_list++;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : DUPM_API_RegisterPropertyUpdateListener
 *  Description   : This interfaces lets to register listener callback for a set of properties passed.
 *                  The callback would be called whenver there is a change detected in any of the properties
 *                  value
 *
 *  Parameters    : [in] num_of_props => number of properties
 *                  [property_list] => Property list
 *                  [in] Clbk => Property listener callback.
 *  Changes       :
 *  Returns       : DUPM_API_STATUS_INVALID_PARAMETER => in case of invalid parameters
 *                  DUPM_API_STATUS_UNINTIALIZED => DUPM is not initialized.
 *                  DUPM_API_STATUS_NETWORK_NOT_CONNECTED => No network connection
 *                  DUPM_API_STATUS_OK => Listener callback registration is successfull
 *                  DUPM_API_STATUS_NOT_OK => In case of any failure.
 ******************************************************************************/
DUPM_API_STATUS DUPM_API_RegisterPropertyUpdateListener(uint32_t num_of_props,DUPM_API_PROPERTY *property_list,
                                                        DUPM_API_PropertyListenerCb Clbk)
{
    DUPM_API_STATUS dupm_status = DUPM_API_STATUS_NOT_OK;
    BOOLEAN bool_status = FALSE;
    DUPM_PROP_LISTENER_REQUEST request;

    if((num_of_props == 0)||(property_list == NULL)||(Clbk == NULL)||
       (ValidatePropertyToRegister(num_of_props,property_list) == NOT_OK))
    {
        dupm_status = DUPM_API_STATUS_INVALID_PARAMETER;
        return dupm_status;
    }

    bool_status = DUPM_GetInitStatus();
    if(bool_status == FALSE)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_API_RegisterPropertyUpdateListener","DUPM uninitialized"));
        dupm_status = DUPM_API_STATUS_UNINTIALIZED;
        return dupm_status;
    }

    request.num_of_props = num_of_props;
    request.prop_list = property_list;
    request.Clbk = Clbk;

    bool_status = IsListenerSlotsFree(&request);
    if(bool_status == TRUE)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_API_RegisterPropertyUpdateListener","Listener slots free"));
        dupm_status = DUPM_API_STATUS_OK;
        RegisterPropertyListener(&request);
    }
    return dupm_status;
}

/*******************************************************************************
 *  Function Name : DUPM_API_SetUPMServerAddress
 *  Description   : This interfaces sets the UPM server configuration. The server
 *                  configuration should be set before any requests are made.
 *
 *  Parameters    : [in] upm_serv_info => UPM server information
 *
 *  Changes       :
 *  Returns       : DUPM_API_STATUS_INVALID_PARAMETER => in case of invalid parameters
 *                  DUPM_API_STATUS_UNINTIALIZED => DUPM is not initialized.
 *                  DUPM_API_STATUS_NETWORK_NOT_CONNECTED => No network connection
 *                  DUPM_API_STATUS_OK => UPM server address is set
 *                  DUPM_API_STATUS_NOT_OK => In case of any failure.
 ******************************************************************************/
DUPM_API_STATUS DUPM_API_SetUPMServerAddress(DUPM_API_UPM_SERVER_INFO *upm_serv_info)
{
    DUPM_API_STATUS dupm_status = DUPM_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    USHORT server_address_len = 0;
    PL_DUPM_UPM_SERVER_INFO *pl_upm_server_info = NULL;
    PL_DUPM_TASK_MSG msg;
    BOOLEAN dupm_init_status;

    if(upm_serv_info == NULL)
    {
        dupm_status = DUPM_API_STATUS_INVALID_PARAMETER;
        return dupm_status;
    }

    if(upm_serv_info->server_address != NULL)
    {
        server_address_len = strlen((char *)upm_serv_info->server_address);
        if(server_address_len >= DUPM_SERVER_NAME_MAX_LEN)
        {
            dupm_status = DUPM_API_STATUS_INVALID_PARAMETER;
            return dupm_status;
        }

        dupm_init_status = DUPM_GetInitStatus();
        if(dupm_init_status == FALSE)
        {
            dupm_status = DUPM_API_STATUS_UNINTIALIZED;
            return dupm_status;
        }

        pl_upm_server_info = (PL_DUPM_UPM_SERVER_INFO *)DUPMC_MALLOC(sizeof(PL_DUPM_UPM_SERVER_INFO));
        if(pl_upm_server_info != NULL)
        {
            /*+ 1 for NULL character*/
            /*The memory allocated here will be freed in handler*/
            pl_upm_server_info->server_info.server_address = (UBYTE *)DUPMC_MALLOC(server_address_len + 1);
            if(pl_upm_server_info->server_info.server_address != NULL)
            {
                strcpy((char *)pl_upm_server_info->server_info.server_address,(char *)upm_serv_info->server_address);
                pl_upm_server_info->server_info.retries = upm_serv_info->retries;
                pl_upm_server_info->server_info.timeout = upm_serv_info->timeout;

                msg.event = DUPM_EV_SET_UPM_SERVER_INFO;
                msg.payload = pl_upm_server_info;

                sys_status = DUPM_PostEvent(&msg);
                if(SYSTEM_STATUS_IS_OK(sys_status))
                {
                    dupm_status = DUPM_API_STATUS_OK;
                }
                else
                {
                    DUPMC_FREE(pl_upm_server_info->server_info.server_address);
                }
            }

            if(dupm_status == DUPM_API_STATUS_NOT_OK)
            {
                DUPMC_FREE(pl_upm_server_info);
            }
        }
    }
    else
    {
        dupm_status = DUPM_API_STATUS_INVALID_PARAMETER;
    }
    return dupm_status;
}

/*******************************************************************************
 *  Function Name : DUPM_API_GetProvisionInfo
 *  Description   : This interfaces gets any UPM server configuration. Normally the server
 *                  configurations are sent out through the listener callback. But this interface
 *                  can also be called to get server configuration by passing the server type
 *
 *  Parameters    : [in] prov_info_type => Server type
 *                  [out] priv_prov_info => Provision info is filled here.
 *  Changes       :
 *  Returns       : DUPM_API_STATUS_INVALID_PARAMETER => in case of invalid parameters
 *                  DUPM_API_STATUS_UNINTIALIZED => DUPM is not initialized.
 *                  DUPM_API_STATUS_OK => UPM server address is set
 *                  DUPM_API_STATUS_NOT_OK => In case of the provision info for the server passed
 *                                            is not yet cached.
 ******************************************************************************/
DUPM_API_STATUS DUPM_API_GetProvisionInfo(DUPM_API_SERVER_TYPE server_type,PROVISION_INFORMATION *priv_prov_info)
{
    DUPM_API_STATUS status = DUPM_API_STATUS_NOT_OK;
    BOOLEAN dupm_init_status;

    if(((server_type <= DUPM_API_SERVER_TYPE_UNDEF)||(server_type >= DUPM_API_SERVER_TYPE_LAST_VALUE))||
       (priv_prov_info == NULL)||(priv_prov_info->server_name_list_ex.oct_server_info_ex == NULL))
    {
        status = DUPM_API_STATUS_INVALID_PARAMETER;
        return status;
    }

    dupm_init_status = DUPM_GetInitStatus();
    if(dupm_init_status == FALSE)
    {
        status = DUPM_API_STATUS_UNINTIALIZED;
        return status;
    }

    status = DUPMCCacheGetProvisionInfo(server_type,priv_prov_info);
    if(status == OK)
    {
        status = DUPM_API_STATUS_OK;
    }

    return status;
}
#endif

#ifdef ENABLE_DUPM_CMDC_AGENT

/*******************************************************************************
 *  Function Name : DUPM_API_SetCLientParameters
 *  Description   : This API will call from the App Engine to set the client paramters.
 *
 *  Parameters    : [in] pstClientParam => Param info
 *  Changes       :
 *  Returns       : DUPM_API_STATUS_INVALID_PARAMETER => in case of invalid parameters
 *                  DUPM_API_STATUS_UNINTIALIZED => DUPM is not initialized.
 *                  DUPM_API_STATUS_OK => Client parameter is set successfully.
 *                  DUPM_API_STATUS_NOT_OK => In case of any failure on seeting the
 *                  client param, it will return NOT_OK.
 ******************************************************************************/

DUPM_API_STATUS DUPM_API_SetCLientParameters(DUPM_API_CLIENT_PARAM *pstClientParam)
{
    DUPM_API_STATUS ret_status = DUPM_API_STATUS_NOT_OK;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_API_SetCLientParameters","Entry"));

    if((NULL == pstClientParam)|| \
        (NULL == pstClientParam->punParamDetails) || \
        (pstClientParam->enParamType <= DUPM_API_PARAM_TYPE_UNDEF) || \
        (pstClientParam->enParamType >= DUPM_API_PARAM_TYPE_LAST_VALUE))
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_API_SetCLientParameters","Invalid Client Param"));
       ret_status = DUPM_API_STATUS_INVALID_PARAMETER;
       return ret_status;
    }

    if(FALSE == DUPM_GetInitStatus())
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_API_SetCLientParameters","DUPM uninitialized"));
        ret_status = DUPM_API_STATUS_UNINTIALIZED;
        return ret_status;
    }

    switch( pstClientParam->enParamType )
    {
        case DUPM_API_PARAM_TYPE_SMARD_CARD_INFO:
        {
            DUPM_API_PARAM_SMART_CARD_INFO *pstSmartCardInfo = \
                            pstClientParam ->punParamDetails->pstCardInfo;

            if((NULL != pstSmartCardInfo)&&\
                ((DUPM_API_CA_CARD_STAT_UNDEF<pstSmartCardInfo->smart_card_status)&&\
                (DUPM_API_CA_CARD_STAT_LAST_VALUE>pstSmartCardInfo->smart_card_status)))
            {
                /* ULive02210535:
                 * Need to send smart card number instead of STB serial number in rating API.
                 * For giving solution to above requirement, need to handle card config/removed
                 * status.
                 * Card config status will give smart card information(i.e card id,check digit..).
                 */
                if((pstSmartCardInfo->smart_card_status ==
                                DUPM_API_CA_CARD_STAT_CONFIGURED) || \
                    (pstSmartCardInfo->smart_card_status ==
                                DUPM_API_CA_CARD_STAT_REMOVED))
                {
                    ret_status = SendSmartCardInfo( pstSmartCardInfo );
                }
            }
            else
            {
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_API_SetCLientParameters","Invalid SmartCard Status"));
                ret_status = DUPM_API_STATUS_INVALID_PARAMETER;
            }
        }
            break; /* DUPM_API_PARAM_TYPE_SMARD_CARD_INFO */
        default:
        {
            /* NOP */
        }
            break;
    }

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_API_SetCLientParameters","Exit"));

    return ret_status;
}

/*******************************************************************************
 *  Function Name : SendSmartCardInfo
 *  Description   : This API will post the smart card information to dupm task.
 *
 *  Parameters    : [in] param_sc_info => Smart Card Info
 *  Changes       :
 *  Returns       : DUPM_API_STATUS_OK => Event posting is success.
 *                  DUPM_API_STATUS_NOT_OK => In case of any failure in
                        posting event to dupm task, it will return NOT_OK.
 ******************************************************************************/

static DUPM_API_STATUS SendSmartCardInfo(DUPM_API_PARAM_SMART_CARD_INFO *param_sc_info)
{
    DUPM_API_STATUS dupm_stats    = DUPM_API_STATUS_NOT_OK;
    SYSTEM_STATUS   sys_status    = SYSTEM_STATUS_NOT_OK;
    PL_DUPM_SC_INFO *dupm_sc_info = NULL;
    PL_DUPM_TASK_MSG msg;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SendSmartCardInfo","Entry"));

    dupm_sc_info = (PL_DUPM_SC_INFO *)DUPMC_MALLOC(sizeof(PL_DUPM_SC_INFO));

    if(NULL!=dupm_sc_info)
    {
        memcpy( &(dupm_sc_info->dupm_card_info),
                param_sc_info,
                sizeof(DUPM_API_PARAM_SMART_CARD_INFO));

        msg.event   = DUPM_EV_SET_SMART_CARD_INFO;
        msg.payload = dupm_sc_info;

        sys_status = DUPM_PostEvent(&msg);

        if(SYSTEM_STATUS_IS_OK(sys_status))
        {
            dupm_stats = DUPM_API_STATUS_OK;
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SendSmartCardInfo","Post Event Failed"));
            DUPMC_FREE(dupm_sc_info);
            dupm_sc_info = NULL;
        }
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SendSmartCardInfo","DUPMC_MALLOC Failed"));
    }

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SendSmartCardInfo","Exit"));

    return dupm_stats;
}
#endif /* ENABLE_DUPM_CMDC_AGENT */

