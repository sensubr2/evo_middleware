/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Referemce API implementation
*  Task/Module Name    : SP REF DEVICES
*  File Name           : vwss_sp_ref_config_req.c
*  Author              : Devendar Rao
*  Originated          : 27-June-2016
*
*  Description         : This file provides the interfaces to interact
*                        with the REF CONFIG module
*
******************************************************************************/

#include "time.h"
#include "sqlite3.h"

/* General Includes */
#include "type.h"
#include "xtv1_037.h"
#include "device.h"
#include "apitype.h"
#include "apisvm.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"
#include "systemconfig.h"

/* General Includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

/* API Includes */
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "apihdtv.h"
#include "locator.h"
#include "memcfg.h"
#include "apidld.h"
#include "apicontext.h"
#include "apicaprv.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apidev.h"

/* Nvram Includes */
#include "psclite_nvram.h"
#include "storage_api.h"
#include "nvcfg.h"

#include "client_cfg.h"

/*Intermodule includes */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "networksearch.h"
#include "xtvcontrol.h"
#include "istorage.h"
#include "dvbsim.h"
#include "system.h"
#include "favourites.h"
#include "parental.h"
#include "videoguard.h"
#include "housekeeping.h"
#include "simonitoring.h"
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "dlna.h"
#include "epgads.h"
#include "gimtypes.h"
#include "remotebook.h"
#include "onsim.h"
#include "clientdef.h"
#include "streamstate.h"
#include "sqlite3.h"
#include "diagnostics.h"
#include "x37_setup.h"
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "wifi.h"
#endif

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig.h"

/* EMD Database Includes */
#include "dp_api.h"
#include "db_client_api.h"
#include "service_api.h"

#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif

/* VWSS includes */
#include "vws_mem.h"
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_sp.h"
#include"vwss_sp_upm.h"
#include"vwss_api_types.h"
#include "vws_context.h"
#include "vwss_sp_util.h"
#include "vwss_sp_ref_config.h"
#include "vwss_req_types.h"
#include "vwss_common.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ref_devices.h"

#include "vws_platform.h"

/* DataProvider Includes*/
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dbsadapter.h"
#include "dpp_service_api.h"

#define REF_CONFIGURATION           "configuration"
#define VWS_DEFAULT_PATHNAME ("vws.cfg")

#define STB_ID_STRING_LEN       2*CA_STB_MAX_DATA_LENGTH
#define HEX_BYTE_STRING_LEN    (2)

#define PLANNER_SECTION_NAME   "planner"
#define DEVICE_SECTION_NAME    "devices"
#define PLAYOUT_SECTION_NAME   "playout"
#define PLAYSESSION_SECTION_NAME "playsession"
#define HOUSEHOLD_SECTION_NAME   "Household"
#define XMPP_CREDENTIALS_SECTION_NAME "XMPP_credentials"


#define PLANNER_FUNCTION_NAME   "planner"
#define DEVICE_FUNCTION_NAME    "devices"
#define PLAYOUT_FUNCTION_NAME   "playout"
#define PLAYSESSION_FUNCTION_NAME "playsession"
#define HOUSEHOLD_FUNCTION_NAME   "Household"
#define XMPP_CREDENTIALS_FUNCTION_NAME "XMPP credentials"


static SYSTEM_STATUS  PrepareJSONServerArray(JSON_RESPONSE_CB *json_resp, SYSTEMCONFIG_HANDLE  config_handle,char *ip_address,VWSS_SERVER_TYPE server);
static SYSTEM_STATUS  PrepareJSONServerArrayItem (JSON_RESPONSE_CB *json_resp,SYSTEMCONFIG_HANDLE  config_handle,char *ip_address,char *server_name);
static SYSTEM_STATUS  PrepareJSONFunctionArrayItem(JSON_RESPONSE_CB *json_resp,SYSTEMCONFIG_HANDLE  config_handle,char *ip_address,char* section_name, char *function_name, char *endpoint_name);
static SYSTEM_STATUS  PrepareJSONFunctionArray (JSON_RESPONSE_CB *json_resp,SYSTEMCONFIG_HANDLE  config_handle,char *ip_address,VWSS_REF_FUNCTION_TYPE endpoint);
static SYSTEM_STATUS  ExecuteConfigurationAll(JSON_RESPONSE_CB *json_resp);
static void ErrorMessage(VWS_JSON_Context_t *json, SYSTEM_STATUS status);

/******************************************************************************
 *  Function Name : GetStbId
 *****************************************************************************/
 /*!
 *  \brief          To read STB ID.
 *
 *  \param[IN]      data - pointer to be fileld with ID
 *
 *  \param[OUT]      data - filled with STB ID
 *
 *  \return         void.
 *
 *****************************************************************************/
static SYSTEM_STATUS GetStbId(UBYTE* data)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE ca_stb_id[CA_STB_MAX_DATA_LENGTH];
    UBYTE hex_str[HEX_BYTE_STRING_LEN + 1]={0};
    ULONG length;
    UBYTE idx = 0;

    VWSS_LOG_FN_ENTRY();

    memset (ca_stb_id, 0x00, CA_STB_MAX_DATA_LENGTH);
    if(OK != ENGAPIDiagnosticsGetCaChipId(ca_stb_id, &length))
    {
        VWSS_LOG_ERROR(("GetStbId failed !!"));
    }
    else
    {
        /* Each byte would be considered as 2 hexadecimal digits */
        length = (length < (CA_STB_MAX_DATA_LENGTH/VWSS_HEX_BYTE_STRING_LEN))?
            length:CA_STB_MAX_DATA_LENGTH/VWSS_HEX_BYTE_STRING_LEN;

        for (idx = 0; idx < length; idx++)
        {
            sprintf((char *)hex_str, "%02x",ca_stb_id[idx]);
            APIStrCat(data, hex_str);
        }

        VWSS_LOG_INFO(("GetStbId STB ID string is[%s] !!", data));
        status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : InitJson
 *****************************************************************************/
 /*!
 *  \brief          An interface to initialise JSON.
 *
 *  \param[IN]      json_resp - json context
 *
 *  \param[IN]      request_params - structure contains request params
 *
 *  \return         void.
 *
 *****************************************************************************/
static SYSTEM_STATUS InitJson(VWS_JSON_Context_t *json_resp,
                     VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    /* create context for JSON response creation */
    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(json_resp)))
    {
        VWSS_LOG_ERROR(("InitJson failed"));
    }
    else
    {
        /* Initialise the response */
        json_resp->respCb = request_params->response_callback;
        json_resp->userData = request_params->user_data;
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : TermJson
 *****************************************************************************/
 /*!
 *  \brief          An interface to terminate JSON
 *
 *  \param[IN]      json_resp - json context
 *
 *  \param[IN]      sql_stmt - pointer to free
 *
 *  \return         void.
 *
 *****************************************************************************/

static SYSTEM_STATUS TermJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    VWS_JSON_Context_Term(json_resp);

    VWSS_LOG_FN_EXIT( status);

    return status;
}


/******************************************************************************
 *  Function Name : VWSS_SP_REF_Config_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_REF_Config_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWS_JSON_Context_t json_resp = {0};
    JSON_RESPONSE_CB json_cb;
    json_cb.json_response = &json_resp;
    json_cb.count = 0;

    VWSS_LOG_FN_ENTRY();

    if(VALIDATE_IN_PARAMS(request_params))
    {
        VWSS_LOG_ERROR(("SP request_params is NULL"));
        return VWSS_API_STATUS_ERROR;
    }
    else if(VWSS_API_STATUS_OK != (status=InitJson(&json_resp, request_params)))
    {
        VWSS_LOG_FATAL(("InitJson failed !!"));
    }
    else
    {
        VWSS_LOG_INFO(("REF Config Query path:%s", request_params->path));

        /*request to retrieve the configurations*/
        VWS_JSON_StartArray(json_cb.json_response);

        if(VWSS_API_STATUS_OK != (status = ExecuteConfigurationAll(&json_cb)))
        {
            VWSS_LOG_ERROR(("Error in SP_JSON_REF_Execute_Configuration"));
        }

        VWS_JSON_EndArray(json_cb.json_response);

        if (VWSS_API_STATUS_OK != status)
        {
            ErrorMessage(&json_resp, status);
        }

        TermJson(&json_resp);
    }
    VWSS_LOG_FN_EXIT(status);

    return status;
}


/******************************************************************************
 *  Function Name : AddErrorInfo
 *****************************************************************************/
 /*!
 *  \brief          Adds error message to jason response
 *
 *  \param[IN]      json -
 *                  status
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
static void AddErrorInfo(VWS_JSON_Context_t *json, SYSTEM_STATUS error)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    switch (error)
    {
        case VWSS_API_STATUS_ERROR:
        case VWSS_API_STATUS_INTERNAL_SERVER_ERROR:
        case VWSS_API_STATUS_UNKNOWN_ERROR:
        default:
            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json,
                                                JSON_STRING_CODE, VWSS_SP_HTTP_CODE_500)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON -- failed.."));
            }
            VWS_JSON_Set_Http_Status(json, VWSS_SP_HTTP_CODE_500);
        break;
    }
    VWSS_LOG_FN_EXIT(status);
}


/******************************************************************************
 *  Function Name : ErrorMessage
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
static void ErrorMessage(VWS_JSON_Context_t *json, SYSTEM_STATUS status)
{
    VWSS_LOG_FN_ENTRY();

    VWS_JSON_Clear_Buffer(json);

    VWS_JSON_StartObject(json);

    VWS_JSON_AddItem(json, JSON_ERROR_FIELD_ERROR);

    VWS_JSON_StartObject(json);

    AddErrorInfo(json, status);

    VWS_JSON_EndObject(json);

    VWS_JSON_EndObject(json);

    VWSS_LOG_FN_EXIT(0);
}

/******************************************************************************
 *  Function Name : PrepareJSONFunctionArray
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
static SYSTEM_STATUS  PrepareJSONFunctionArray (JSON_RESPONSE_CB *json_resp,SYSTEMCONFIG_HANDLE  config_handle,char *ip_address,VWSS_REF_FUNCTION_TYPE endpoint)
{
    UBYTE data[STB_ID_STRING_LEN] = {0};
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE   endpoint_name[80]={0};
    memset(data, 0x00, STB_ID_STRING_LEN);

    switch(endpoint)
    {
        case VWSS_REF_FUNCTION_PLANNER:
        {
            status = PrepareJSONFunctionArrayItem(json_resp,config_handle,ip_address,PLANNER_SECTION_NAME, PLANNER_FUNCTION_NAME, "agg/library");
        }
        break;

        case VWSS_REF_FUNCTION_DEVICES:
        {
            status = PrepareJSONFunctionArrayItem(json_resp,config_handle,ip_address,DEVICE_SECTION_NAME, DEVICE_FUNCTION_NAME, "devices");
        }
        break;

        case VWSS_REF_FUNCTION_PLAYOUT:
        {
            status =  GetStbId(data);

            if(status == VWSS_API_STATUS_OK)
            {
                snprintf ((char *)endpoint_name, sizeof (endpoint_name), "devices/%s/playout", data);

                status = PrepareJSONFunctionArrayItem(json_resp,config_handle,ip_address,PLAYOUT_SECTION_NAME, PLAYOUT_FUNCTION_NAME, (char *)endpoint_name);
            }
        }
        break;

        case VWSS_REF_FUNCTION_PLAYSESSION:
        {
            status =  GetStbId(data);
            if(status == VWSS_API_STATUS_OK)
            {
                snprintf ((char *)endpoint_name, sizeof (endpoint_name), "devices/%s/playsessions", data);
                status = PrepareJSONFunctionArrayItem(json_resp,config_handle, ip_address, PLAYSESSION_SECTION_NAME, PLAYSESSION_FUNCTION_NAME, (char *)endpoint_name);
            }
        }
        break;

        case VWSS_REF_FUNCTION_HOUSEHOLD:
        {
            status =  GetStbId(data);
            if(status == VWSS_API_STATUS_OK)
            {
                snprintf ((char *)endpoint_name, sizeof (endpoint_name), "household/%s/", data);
                status = PrepareJSONFunctionArrayItem(json_resp,config_handle, ip_address, HOUSEHOLD_SECTION_NAME, HOUSEHOLD_FUNCTION_NAME, (char *)endpoint_name);
            }
        }
        break;

        case VWSS_REF_FUNCTION_XMPP:
        {
            status =  GetStbId(data);
            if(status == VWSS_API_STATUS_OK)
            {
                snprintf ((char *)endpoint_name, sizeof (endpoint_name), "household/%s/notifications/credentials", data);
                status = PrepareJSONFunctionArrayItem(json_resp,config_handle, ip_address, XMPP_CREDENTIALS_SECTION_NAME, XMPP_CREDENTIALS_FUNCTION_NAME, (char *)endpoint_name);
            }
        }
        break;
        default:
            status = VWSS_API_STATUS_ERROR;
            break;
    }
    return status;
}



/******************************************************************************
 *  Function Name : PrepareJSONServerArray
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
static SYSTEM_STATUS  PrepareJSONServerArray (JSON_RESPONSE_CB *json_resp,SYSTEMCONFIG_HANDLE  config_handle,char *ip_address,VWSS_SERVER_TYPE server)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO((" ServerType %d  ip_address %s", server, ip_address));

    if(server == VWSS_SERVER_CMDC)
    {
        status = PrepareJSONServerArrayItem(json_resp,config_handle,ip_address,"cmdc");
    }

    if(server == VWSS_SERVER_PPS)
    {
        status = PrepareJSONServerArrayItem(json_resp,config_handle,ip_address,"pps");
    }

    /*if(server == VWSS_SERVER_TMS)
    {
        status = PrepareJSONServerArrayItem(json_resp,config_handle,ip_address,"tms");
    }*/

    if(server == VWSS_SERVER_CCS)
    {
        status = PrepareJSONServerArrayItem(json_resp,config_handle,ip_address,"ccs");
    }

    if(server == VWSS_SERVER_ACS)
    {
        status = PrepareJSONServerArrayItem(json_resp,config_handle,ip_address,"acs");
    }

    if(server == VWSS_SERVER_HEP)
    {
        status = PrepareJSONServerArrayItem(json_resp,config_handle,ip_address,"hep");
    }
    if(server == VWSS_SERVER_DCTAP)
    {
        status = PrepareJSONServerArrayItem(json_resp,config_handle,ip_address,"ctap");
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}


/******************************************************************************
 *  Function Name : PrepareJSONServerArrayItem
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
static SYSTEM_STATUS  PrepareJSONServerArrayItem(JSON_RESPONSE_CB *json_resp,SYSTEMCONFIG_HANDLE  config_handle,char *ip_address,char *server_name)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char  section_name[80]={0};
    char  keyword[80]={0};
    uint32_t server_scheme_len=10;
    char   scheme[10]={0};
    char   uri_name[80]={0};
    uint32_t   port_num=0;
    uint32_t   connect_timeout;
    uint32_t  num_of_retries;

    VWSS_LOG_FN_ENTRY();

    snprintf (section_name, sizeof (section_name), "vwsc_%s_server_configuration", server_name);
    section_name [sizeof (section_name) -1] = '\0';

    snprintf (keyword, sizeof (keyword), "%s_server_portnum", server_name);
    keyword [sizeof (keyword) -1] = '\0';

    if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                        section_name,
                                                        keyword,
                                                        &port_num) )
    {
        VWSS_LOG_WARN(("ERROR in reading %s from vws.cfg, default to %u",keyword,port_num));
    }
    else
    {
        VWS_JSON_StartObject(json_resp->json_response);

        /*Add server name*/
        VWS_Format_String_Property_To_JSON(json_resp->json_response,"server" ,(const char *)server_name );

        /*Add URI*/
        snprintf (keyword, sizeof (keyword), "%s_server_scheme", server_name);
        keyword [sizeof (keyword) -1] = '\0';

        if((SYSTEMCONFIG_GetStringValue(config_handle,section_name,keyword,&server_scheme_len,scheme))==SYSTEMCONFIG_STATUS_OK)
        {
            sprintf((char *)uri_name,"%s://%s:%d/%s",scheme,ip_address,port_num,server_name);
            VWS_Format_String_Property_To_JSON(json_resp->json_response,"uri" ,(const char *)uri_name );
        }
        else
        {
            VWSS_LOG_WARN(("ERROR in reading  scheme from vws.cfg, default to \n"));
        }

        /*Add Timeout*/
        snprintf (keyword, sizeof (keyword), "%s_server_connect_timeout", server_name);
        keyword [sizeof (keyword) -1] = '\0';

        if((SYSTEMCONFIG_GetIntegerValue(config_handle,section_name,keyword,&connect_timeout))== SYSTEMCONFIG_STATUS_OK)
        {
            VWS_Format_Uint32_Property_To_JSON(json_resp->json_response, "timeout", connect_timeout);
        }
        else
        {
            VWSS_LOG_WARN(("ERROR in reading  timeout from vws.cfg, default to \n"));
        }

        /*Add numRetries*/
        snprintf (keyword, sizeof (keyword), "%s_server_num_retries", server_name);
        keyword [sizeof (keyword) -1] = '\0';

        if((SYSTEMCONFIG_GetIntegerValue(config_handle,section_name,keyword,&num_of_retries))== SYSTEMCONFIG_STATUS_OK )
        {
            VWS_Format_Uint32_Property_To_JSON(json_resp->json_response, "numRetries",num_of_retries);
        }
        else
        {
            VWSS_LOG_WARN(("ERROR in reading  no of retry from vws.cfg, default to \n"));
        }

        VWS_JSON_EndObject(json_resp->json_response);
        VWS_JSON_AddItem(json_resp->json_response,NULL);

        status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : PrepareJSONFunctionArrayItem
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
static SYSTEM_STATUS  PrepareJSONFunctionArrayItem(JSON_RESPONSE_CB *json_resp,SYSTEMCONFIG_HANDLE  config_handle,char *ip_address,char* section_name, char *function_name, char *endpoint_name)
{
     SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
     char  section_string[80]={0};
     char  keyword[80]={0};
     uint32_t server_scheme_len=10;
     char   scheme[10]={0};
     char   uri_name[80]={0};
     uint32_t   port_num=0;
     uint32_t   connect_timeout;
     uint32_t  num_of_retries;

     VWSS_LOG_FN_ENTRY();

     snprintf (section_string, sizeof (section_string), "vwsc_%s_function_configuration", section_name);
     section_string [sizeof (section_string) -1] = '\0';

     snprintf (keyword, sizeof (keyword), "%s_function_portnum", section_name);
     keyword [sizeof (keyword) -1] = '\0';

    if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                            section_string,
                                                            keyword,
                                                            &port_num) )
    {
        VWSS_LOG_WARN(("ERROR in reading %s from vws.cfg, default to %u",keyword,port_num));
    }
    else
    {
        VWS_JSON_StartObject(json_resp->json_response);

        /*Add function name*/
        VWS_Format_String_Property_To_JSON(json_resp->json_response,"function" ,(const char *)function_name );

        /*Add URI*/
        snprintf (keyword, sizeof (keyword), "%s_function_scheme", section_name);
        keyword [sizeof (keyword) -1] = '\0';

        if((SYSTEMCONFIG_GetStringValue(config_handle,section_string,keyword,&server_scheme_len,scheme))==SYSTEMCONFIG_STATUS_OK)
        {
            sprintf((char *)uri_name,"%s://%s:%d/%s",scheme,ip_address,port_num,endpoint_name);
            VWS_Format_String_Property_To_JSON(json_resp->json_response,"uri" ,(const char *)uri_name );
        }
        else
        {
            VWSS_LOG_WARN(("ERROR in reading  scheme from vws.cfg, default to \n"));
        }

        /*Add Timeout*/
        snprintf (keyword, sizeof (keyword), "%s_function_connect_timeout", section_name);
        keyword [sizeof (keyword) -1] = '\0';

        if((SYSTEMCONFIG_GetIntegerValue(config_handle,section_string,keyword,&connect_timeout))== SYSTEMCONFIG_STATUS_OK)
        {
            VWS_Format_Uint32_Property_To_JSON(json_resp->json_response, "timeout", connect_timeout);
        }
        else
        {
            VWSS_LOG_WARN(("ERROR in reading  timeout from vws.cfg, default to \n"));
        }

        /*Add numRetries*/
        snprintf (keyword, sizeof (keyword), "%s_function_num_retries", section_name);
        keyword [sizeof (keyword) -1] = '\0';

        if((SYSTEMCONFIG_GetIntegerValue(config_handle,section_string,keyword,&num_of_retries))== SYSTEMCONFIG_STATUS_OK )
        {
            VWS_Format_Uint32_Property_To_JSON(json_resp->json_response, "numRetries",num_of_retries);
        }
        else
        {
            VWSS_LOG_WARN(("ERROR in reading  no of retry from vws.cfg, default to \n"));
        }
            VWS_JSON_EndObject(json_resp->json_response);
            VWS_JSON_AddItem(json_resp->json_response,NULL);

            status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}



/******************************************************************************
 *  Function Name : ExecuteConfigurationAll
 *****************************************************************************/
 /*!
 *  \brief          An interface to get ref configuration_JSON_Schema
 *
 *  \param[IN]      json_resp - Contains json context
 **
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
static SYSTEM_STATUS ExecuteConfigurationAll(JSON_RESPONSE_CB *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    SYSTEMCONFIG_HANDLE  config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char ip_address[MAX_IP_ADDR_LEN]={'\0'};
    IP_VERSION version=0;
    UBYTE temp[MAX_IP_ADDR_LEN]  = {0};

    /*Currently VWS servers are given in configuration to comply to existing; later
    when the ref */
    VWSS_SERVER_TYPE server_type=VWSS_SERVER_UNDEF;
    VWSS_REF_FUNCTION_TYPE ref_function_type = VWSS_REF_FUNCTION_UNDEF;

    VWSS_LOG_FN_ENTRY();

    status = SYSTEMCONFIG_OpenFile(VWS_DEFAULT_PATHNAME, &config_handle);

    if( SYSTEM_STATUS_IS_OK(status))
    {
        if(ENGAPIStorageGetIPParameter(IP_PARAMETER_ADDRESS, temp, &version)== OK)
        {
            sprintf((char *)ip_address, "%d.%d.%d.%d", temp[0],temp[1],temp[2],temp[3]);

            /*Add VSO servers for now*/
            for(server_type = VWSS_SERVER_UNDEF+1; server_type < VWSS_SERVER_LASTVALUE; ++server_type)
            {
                PrepareJSONServerArray(json_resp,config_handle,ip_address,server_type);
            }

            for(ref_function_type = VWSS_REF_FUNCTION_UNDEF+1; ref_function_type < VWSS_REF_FUNCTION_LASTVALUE; ++ref_function_type)
            {
                PrepareJSONFunctionArray(json_resp,config_handle,ip_address,ref_function_type);
            }

            json_resp->json_response->offset--;
        }

        status =  SYSTEMCONFIG_CloseFile(config_handle);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSS_LOG_ERROR(("ERROR in closing vws.cfg"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            status =VWSS_API_STATUS_OK;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("ERROR in opening vws.cfg"));
        status = VWSS_API_STATUS_PATH_UNAVAILABLE;
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}


