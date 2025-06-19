/*************************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA .Without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***************************************************************************************
*  Project Name        :  AppEngine                                                   *
*  Task/Module Name    :  HTTPCLIENT                                                  *
*  File Name           :  device_activation.c                                         *
*  Author              :  Vinita Kumari                                               *
*  Description         :  This file is responsible to send the HTTP request out of Box*
*                         to AMDOCS sever                                             *
*  Date:               :  Feb 15 2021 :                                               *
**************************************************************************************/
#include <openssl/sha.h>
#include <stdint.h>
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apievent.h"
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#include "system_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "systemtime.h"
/* Middleware specific headers */
#include "api_cmm.h"
#include "apidlddg.h"
#include "apicagen.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"
#include "appbase.h"
#include "device_activation.h"
#include "appe_sysutil.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "transportstream.h"
#include "parental.h"
#include "videoguard.h"
#include "diagnostics.h"
#include "vws_json.h"
#include "vwss_conv.h"
#include "vwss_sp_util.h"
/*For Logger*/
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_DEVICEACTIVATION_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef IVP_UNICAST_DEVICE_ACTIVATE_LOGS
#define EPGE_ERROR_DBG(param)  printf("DeviceActivate [ERR]: [%s:%d] :",__FUNCTION__,__LINE__); printf param; printf("\n");fflush(stdout);
#define EPGE_DBG(param)        printf("DeviceActivate [DBG]: [%s:%d] :",__FUNCTION__,__LINE__); printf param; printf("\n");fflush(stdout);
#endif

/*Every request to the AMDOCS server will caryy the data required for activating the device .*/
typedef struct _APP_AMDOCS_DEVICE_ACTIVATION_USERDATA
{
    HTTP_API_Slist_t *  header_list;
    size_t              response_payload_len;
    size_t              request_payload_offset;
    char *              response_payload;       /*payload received from AMDOCS Server*/
    char *              request_payload;        /*POST payload used to make the request. */
}APP_AMDOCS_DEVICE_ACTIVATION_USERDATA;

static APP_AMDOCS_CONFIG_DATA f_amdocs_config_data;
static SYSTEM_STATUS GenerateSHA256Signature(ULONG current_time_in_secs, UBYTE *sig_sha256_string,UBYTE *smart_card_id);
static SYSTEM_STATUS CreateSiginfoAndFrameJSON(SYSTEMUTIL_JSON_Item siginfo_object,uint8_t *time_str,UBYTE *sig_sha256_hash);
static SYSTEM_STATUS CreateBodyAndFrameJSON(SYSTEMUTIL_JSON_Item body_obj,UBYTE *smart_card_id);
static SYSTEM_STATUS GetDeviceActivationPayload(SYSTEMUTIL_JSON_Item activation_object);
static size_t DeviceActivationHttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream);
static void DeviceActivationHttpAsyncCB(HTTP_API_Handle_t *session_handle,
        HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status,void *user_data);
static HTTP_API_Slist_t* CreateSlist(const char* headers[], USHORT headers_len);
static SYSTEM_STATUS GenerateBase64_Encoding(SYSTEMUTIL_JSON_Item siginfo_obj, UBYTE *sig_sha256_hash);
static SYSTEM_STATUS ReadPartnerAndPasswordFromCfg(void);
static size_t HttpHeaderCB(void *ptr, size_t size, size_t nitems, void *prv_data);
static BOOLEAN IsSystemStatusOK(uint32_t status);


void DeviceActivation_Init(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    if (OK != HTTPCLIENT_API_Initialise())
    {
        EPGE_ERROR_DBG(("HTTPCLIENT_API_Initialise failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = APPENGINE_CreateSysUtilContext()))
    {
        EPGE_ERROR_DBG(("AppEngine System context creation failed 0x%x",status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = ReadPartnerAndPasswordFromCfg()))
    {
        EPGE_ERROR_DBG(("Reading  VWS cfg file failed failed 0x%x",status));
    }

    EPGE_DBG(("DeviceActivation_Init 0x%x",status));
}

/***************************************************************************************
* Function:      DeviceActivation_HandleSendActivationHttpRequest()
* Description:   This function will be executed when service provider post event
*                EV_VWSS_DEVICE_ACTIVATION_HTTP_REQUEST on call of REF API
*                /middelware/activateDevice. This function will  POST the HTTP Async API
*                outside the Box with JSON body as per AMDOCS server API
***************************************************************************************/
void DeviceActivation_HandleSendActivationHttpRequest(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    HTTP_API_Slist_t          *header_list = NULL;
    HTTP_API_Handle_t         *session_handle = NULL;
    APP_AMDOCS_DEVICE_ACTIVATION_USERDATA        *user_data = NULL;
    char                      *payload_str = NULL;
    size_t                    payload_str_size = 0U;
    SYSTEMUTIL_CTX_Context sysutil_ctx = APPENGINE_GetSysUtilContext();
    SYSTEMUTIL_JSON_Item activation_object = NULL;
    errno_t safec_status = EOK;
    HTTP_OPTION_VALUES headers[7U] = {{0}};
    uint8_t nb_headers = 0U;
    const char                *header_list_arr[] = {"Content-Type:application/json",
                                                    "Connection:keep-alive",
                                                    "Cache-Control:max-age=0"
                                                   };

    activation_object = SYSTEMUTIL_JSON_Item_CreateObject(sysutil_ctx);
    user_data = (APP_AMDOCS_DEVICE_ACTIVATION_USERDATA *) APIMalloc(sizeof(APP_AMDOCS_DEVICE_ACTIVATION_USERDATA));

    if(user_data)
    {
       safec_status = memset_s(user_data, sizeof(APP_AMDOCS_DEVICE_ACTIVATION_USERDATA), 0x0, sizeof(APP_AMDOCS_DEVICE_ACTIVATION_USERDATA));
    }
    if(user_data == NULL || safec_status)
    {
        EPGE_ERROR_DBG(("user_data is NULL or memset_s failed status 0x%x",safec_status));
    }
    else if(!activation_object)
    {
        EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Item_CreateObject failed..."));
    }
    else if(!IsSystemStatusOK(GetDeviceActivationPayload(activation_object)))
    {
       EPGE_ERROR_DBG(("GetDeviceActivationPayload failed.."));
    }
    else if(!(payload_str = SYSTEMUTIL_JSON_PrintUnformatted(activation_object, sysutil_ctx)))
    {
        EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_PrintUnformatted returned NULL"));
    }
    else if(!(header_list = CreateSlist(header_list_arr,(USHORT)3)))
    {
        EPGE_ERROR_DBG(("CreateSlist returned NULL"));
    }
    else
    {
        payload_str_size = strnlen_s((const char *)payload_str,(size_t)DEVICE_ACTIVATION_REQ_BUFFER_MAX_LEN);
        headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_HTTPHEADER, (void*)header_list};
        headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_POSTFIELDS,(void*)payload_str};
        headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_POSTFIELDSIZE,(void*)payload_str_size};
        headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_SSLVERSION,(void*)f_amdocs_config_data.min_ssl_tls_version};
        headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_CAINFO,(void*)"/NDS/config/SGRoot_Cert.pem"};
        headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_SSL_VERIFYHOST,(void*)0};
        headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_SSL_VERIFYPEER,(void*)0};

        user_data->request_payload = payload_str;
        user_data->header_list = header_list;
        user_data->response_payload = NULL;
        user_data->response_payload_len = 0;

        EPGE_DBG(("payload size : %u, payload : %s \n",payload_str_size,payload_str));
        if(OK != (status = HTTPCLIENT_API_SendAsyncRequest(
                                        f_amdocs_config_data.device_activation_url,
                                        DeviceActivationHttpAsyncCB,
                                        DeviceActivationHttpWriteCB,
                                        HttpHeaderCB,
                                        HTTP_REQUEST_METHOD_POST,
                                        (ULONG) user_data,
                                        headers,
                                        (const USHORT)nb_headers,
                                        &session_handle)))
        {
            EPGE_ERROR_DBG(("Sending http request failed. %d",status));
        }
    }

    if((OK != status)&&(user_data != NULL ))
    {
        /* Free up User Data */
        APIFree(user_data);
        user_data = NULL;
    }

    /*This is the SYSTEMUTIL json item which has to be freed up here, not the http payload*/
    SYSTEMUTIL_JSON_Item_Delete(activation_object);
    activation_object = NULL;

   EPGE_DBG(("DeviceActivation_HandleSendActivationHttpRequest status 0x%x",status));
}


/*SYSTEM_STATUS_IS_OK(status) fails for 'SYSTEM_STATUS_NOT_OK' hence this utility.*/
static BOOLEAN IsSystemStatusOK(uint32_t status)
{/*SYSTEM_STATUS_IS_OK(status) fails for 'SYSTEM_STATUS_NOT_OK' hence this utility.*/
    BOOLEAN ret = FALSE;

    if(SYSTEM_STATUS_NOT_OK != status && SYSTEM_STATUS_IS_OK(status))
    {
        ret = TRUE;
    }

    EPGE_DBG(("IsSystemStatusOK %d", ret));
    return ret;
}

/***************************************************************************************
* Function:      ReadPartnerAndPasswordFromCfg()
* Description:   open VWS.cfg file and read partner key and password.
***************************************************************************************/
static SYSTEM_STATUS ReadPartnerAndPasswordFromCfg(void)
{
     SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    const char    vwsc_device_activation_section[] = "vwsc_device_activation_parameters";
    uint32_t      device_activation_url_len = (uint32_t) DEVICE_ACTIVATION_URL_MAX_LENGTH;
    uint32_t      device_activation_password_len = (uint32_t) MAX_PASSWORD_PARTNERKEY_LENGTH;
    uint32_t      device_activation_partnerkey_len = (uint32_t) MAX_PASSWORD_PARTNERKEY_LENGTH;
    BOOLEAN is_file_opened = TRUE;

       /* Open the file */
      if (!SYSTEM_STATUS_IS_OK(system_status =SYSTEMCONFIG_OpenFile(DEVICE_ACTIVATION_DEFAULT_PATHNAME, &config_handle)))
      {
          EPGE_ERROR_DBG(("ERROR in opening the vws.cfg file"));
          is_file_opened = FALSE;
      }
     else if (!SYSTEM_STATUS_IS_OK(system_status =SYSTEMCONFIG_GetStringValue(config_handle,
                                                               vwsc_device_activation_section,
                                                               "vwsc_device_activation_url",
                                                               &device_activation_url_len,
                                                               (char*)f_amdocs_config_data.device_activation_url)))
     {
         f_amdocs_config_data.device_activation_url[0] = '\0';
         EPGE_ERROR_DBG(("ERROR in reading device activation url from vws.cfg, default to %s",
                            f_amdocs_config_data.device_activation_url));
     }
    else if (!SYSTEM_STATUS_IS_OK(system_status =SYSTEMCONFIG_GetStringValue(config_handle,
                                                        vwsc_device_activation_section,
                                                        "vwsc_device_activation_partnerkey",
                                                        &device_activation_partnerkey_len,
                                                        (char*)f_amdocs_config_data.partner_key)))
     {
           f_amdocs_config_data.partner_key[0]='\0';
           EPGE_ERROR_DBG(("ERROR in reading device activation partnerkey from vws.cfg, default to %s",
                            f_amdocs_config_data.partner_key));
     }
     else if (!SYSTEM_STATUS_IS_OK(system_status =SYSTEMCONFIG_GetStringValue(config_handle,
                                                   vwsc_device_activation_section,
                                                   "vwsc_device_activation_password",
                                                   &device_activation_password_len,
                                                   (char*)f_amdocs_config_data.password)))
     {
         f_amdocs_config_data.password[0]='\0';
         EPGE_ERROR_DBG(("ERROR in reading device activation password from vws.cfg, default to %s",
                            f_amdocs_config_data.password));
     }
     else if (!SYSTEM_STATUS_IS_OK(system_status =SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                   vwsc_device_activation_section,
                                                   "vwsc_amdocs_ssl_tls_version",
                                                   (uint32_t *)&f_amdocs_config_data.min_ssl_tls_version)))
     {
         f_amdocs_config_data.min_ssl_tls_version = 6;
         EPGE_ERROR_DBG(("ERROR in reading amdocs ssl/tls versionfrom vws.cfg, default to %d",
                            f_amdocs_config_data.min_ssl_tls_version));
     }

    if(SYSTEM_STATUS_IS_OK(system_status))
    {
        EPGE_DBG((">> device activation URL = %s , partnerkey %s ,password %s",
                  f_amdocs_config_data.device_activation_url,
                  f_amdocs_config_data.partner_key,
                  f_amdocs_config_data.password));
    }
    if(is_file_opened == TRUE)
    {
       (void)SYSTEMCONFIG_CloseFile(config_handle);
       is_file_opened = FALSE;
    }

  return system_status;
}

/***************************************************************************************
* Function:      GenerateSHA256Signature()
* Inputs:        time_stamp
* Ouputs:        SHA256 string
* Returns:       ERROR if generation of SHA256 string fails
* Description:   AMDOCS server JSON Body need signtaure.Which nothing but the
*                Timestamp+decoder_id+Partnerkey+SMC+Password,which is SHA256 and then BASEENCODE64
*                This function is doing SHA256 by using openssl API's
*
***************************************************************************************/
    static SYSTEM_STATUS GenerateSHA256Signature(ULONG current_time_in_secs, UBYTE *sig_sha256_string,UBYTE *smart_card_id)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    STATUS temp_status = ERROR;
    char       sig_str[DEVICE_ACTIVATION_MAX_SIGNATURE_LENGTH] = {'\0'};
    SHA256_CTX  sha256_context ={0};
    UBYTE  sig_sha256_hash[SHA256_DIGEST_LENGTH] = {'\0'};
    int index= 0;
    UBYTE decoder_id[DEVICE_ACTIVATION_STB_SERIAL_NUMBER_MAX_NO_DIGITS]= {'\0'};
    ULONG stb_serial_length = 0;
    SYSTEMTIME_CLOCK_CALENDAR cal={0};
    uint8_t time_str[STR_FORMATTED_DATE_TIME_STORAGE] = {'\0'};

     temp_status = ENGAPIDiagnosticsGetSTBProperty(PROPERTY_STB_ID,decoder_id, &stb_serial_length);
     if (SYSTEM_STATUS_IS_OK(status = SYSTEMTIME_ConvertTimeDateToClockCalendar((SYSTEMTIME_TIMEDATE)current_time_in_secs, &cal)))
     {
         (void)snprintf((char *)time_str,
                        (size_t)STR_FORMATTED_DATE_TIME_STORAGE,
                        "%04u%02u%02u%02u%02u%02u",
                        cal.year, cal.month, cal.day,
                        cal.hour, cal.minute, cal.second);

         EPGE_DBG(("Time string  %s",time_str));
     }
     if((OK != temp_status )|| (stb_serial_length == 0)||!SYSTEM_STATUS_IS_OK(status))
     {
         EPGE_ERROR_DBG((" STB serial number is ZERO or conversion of time string has failed!!!"));
     }
     else if(OK != strcat_s(sig_str,(size_t)DEVICE_ACTIVATION_MAX_SIGNATURE_LENGTH,(const char *)time_str))
     {
         EPGE_ERROR_DBG(("string time str cat fail !!!"));
     }
     else if(OK != strcat_s(sig_str,(size_t)DEVICE_ACTIVATION_MAX_SIGNATURE_LENGTH,(const char *)decoder_id))
     {
         EPGE_ERROR_DBG(("string cat decoder id fail !!!"));
     }
     else if(OK != strcat_s(sig_str,(size_t)DEVICE_ACTIVATION_MAX_SIGNATURE_LENGTH,(const char *)f_amdocs_config_data.partner_key))
     {
         EPGE_ERROR_DBG(("string cat fail for patner_key!!!"));
     }
     else if(OK != strcat_s(sig_str,(size_t)DEVICE_ACTIVATION_MAX_SIGNATURE_LENGTH,(const char *)smart_card_id))
     {
         EPGE_ERROR_DBG(("string cat SMC  faild !!!"));
     }
     else if(OK != strcat_s(sig_str,(size_t)DEVICE_ACTIVATION_MAX_SIGNATURE_LENGTH,(const char *)f_amdocs_config_data.password))
     {
         EPGE_ERROR_DBG(("string cat fail for password!!!"));
     }
     else
     {
         /*  generating hash with sha256 */
         EPGE_DBG(("sig str before SHA256 %s",sig_str));
         if (!SHA256_Init(&sha256_context))
         {
             EPGE_ERROR_DBG(("Failed to SHA256_Init"));
         }
         else if (!SHA256_Update(&sha256_context,sig_str,strnlen_s(sig_str,(size_t)3*SHA256_DIGEST_LENGTH)))
         {
             EPGE_ERROR_DBG(("Failed to SHA256_Update"));
         }
         else if (!SHA256_Final(sig_sha256_hash,&sha256_context))
         {
             EPGE_ERROR_DBG(("Failed to SHA256_Final"));
         }
         else
         {
             for(index = 0; index < SHA256_DIGEST_LENGTH; index++)
             {
                 sprintf((char *)sig_sha256_string+(index * 2), "%02x", sig_sha256_hash[index]);
             }
             EPGE_DBG(("SHA256 string  %s",sig_sha256_string));
             status = OK;
         }
     }
     return status;
}

/***************************************************************************************
* Function:      GenerateBase64_Encoding()
* Inputs:        String
* Ouputs:        BaseEncode64 string
* Returns:       ERRO BaseEncoding64 fails
* Description:   AMDOCS server JSON Body need signtaure . Which nothing but the
*                Timestamp+Partnerkey+Password,which is SHA256 and then BASEENCODE64
*                This function is doing BaseEncode64
*
***************************************************************************************/
static SYSTEM_STATUS GenerateBase64_Encoding(SYSTEMUTIL_JSON_Item siginfo_obj, UBYTE *sig_sha256_hash)
{
    USHORT sig_base64_encode_len = 0;
    UBYTE sig_base64_encode[4*SHA256_DIGEST_LENGTH] = {'\0'};
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item     item = NULL;
    SYSTEMUTIL_CTX_Context sysutil_ctx = APPENGINE_GetSysUtilContext();

    APPBASE_HexaToBase64Encode((const UBYTE *)sig_sha256_hash,sig_base64_encode, &sig_base64_encode_len);
    if(sig_base64_encode_len)
    {
        EPGE_DBG(("Base64_Encoding SRC -> sig_sha256_hash[%s]\n",sig_sha256_hash));
        EPGE_DBG(("Base64_Encoding DEST -> sig_base64_encode[%s] sig_base64_encode_len[%hu] \n",
             sig_base64_encode, sig_base64_encode_len));
        if(!(item = SYSTEMUTIL_JSON_Item_CreateString((const char *)sig_base64_encode, sysutil_ctx)))
        {
            EPGE_ERROR_DBG(("Forming  signtaure string failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_JSON_Object_AddItem(siginfo_obj,DEVICE_ACTIVATION_SIG,item)))
        {
            EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Object_AddItem for DEVICE_ACTIVATION_SIG failed "));
            SYSTEMUTIL_JSON_Item_Delete(item);
        }
        else
        {
            EPGE_DBG(("GenerateBase64_Encoding success and attached to JSON \n"));
            status = OK;
        }
    }

    return status;
}

/***************************************************************************************
* Function:      CreateSiginfoAndFrameJSON()
* Inputs:        JSON context, time_stamp,SHA256 string
* Returns:       error if JSON creation fails for "siginfo" item
* Description:    *
* Sample of JSON Body getting generated for AMDOCS server
*    "siginfo": { "sig": "0278dc160a6a71d74acf3fa74f283cf0366ec0fe11888c546c71b9a2bd2f8297",
*                 "timestamp": "2021-02-01T06:57:26Z"
*                },
*    "body":   { "partnerkey": "XXXXX",
*                "smc_id": "<Smart card id>",
*                 "decoder_id": "stb serail number"
*               }
***************************************************************************************/
static SYSTEM_STATUS CreateSiginfoAndFrameJSON(SYSTEMUTIL_JSON_Item siginfo_object,uint8_t *time_str,UBYTE *sig_sha256_hash)
{
     SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
     SYSTEMUTIL_JSON_Item     item = NULL;
     SYSTEMUTIL_CTX_Context sysutil_ctx = APPENGINE_GetSysUtilContext();

    if (!IsSystemStatusOK(GenerateBase64_Encoding(siginfo_object, sig_sha256_hash)))
     {
         EPGE_ERROR_DBG(("GenerateBase64_Encoding failed "));
     }
    else if(!(item = SYSTEMUTIL_JSON_Item_CreateString((const char *)time_str, sysutil_ctx)))
    {
        EPGE_ERROR_DBG(("Forming  time_str string failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_JSON_Object_AddItem(siginfo_object,DEVICE_ACTIVATION_TIMESTAMP,item)))
    {
        EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Object_AddItem for DEVICE_ACTIVATION_TIMESTAMP failed "));
        SYSTEMUTIL_JSON_Item_Delete(item);
    }
    else
    {
        EPGE_DBG(("CreateSiginfoAndFrameJSON success "));
        status = OK;
    }

    return status;
}

/***************************************************************************************
* Function:      CreateBodyAndFrameJSON()
* Inputs:        JSON context
* Returns:       error if JSON creation fails for "body" item
* Description:    *
* Sample of JSON Body getting generated for AMDOCS server
*    "siginfo": { "sig": "0278dc160a6a71d74acf3fa74f283cf0366ec0fe11888c546c71b9a2bd2f8297",
*                 "timestamp": "2021-02-01T06:57:26Z"
*                },
*    "body":   { "partnerkey": "XXXXX",
*                "smc_id": "<Smart card id>",
*                 "decoder_id": "stb serail number"
*               }
***************************************************************************************/
    static SYSTEM_STATUS CreateBodyAndFrameJSON(SYSTEMUTIL_JSON_Item body_obj,UBYTE *smart_card_id)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    UBYTE decoder_id[DEVICE_ACTIVATION_STB_SERIAL_NUMBER_MAX_NO_DIGITS]= {'\0'};
    SYSTEMUTIL_JSON_Item     item = NULL;
    SYSTEMUTIL_CTX_Context sysutil_ctx = APPENGINE_GetSysUtilContext();
    ULONG stb_serial_length = 0;
    STATUS temp_status = ERROR;

    temp_status = ENGAPIDiagnosticsGetSTBProperty(PROPERTY_STB_ID,decoder_id, &stb_serial_length);

    if((!temp_status)||stb_serial_length)
    {
        EPGE_DBG(("SMC [%s] ,decoder_id [%s],stb_serial_length %d",smart_card_id,decoder_id,stb_serial_length));
        if(!(item = SYSTEMUTIL_JSON_Item_CreateString((const char *)f_amdocs_config_data.partner_key, sysutil_ctx)))
        {
            EPGE_ERROR_DBG(("Forming  partnerkey string failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_JSON_Object_AddItem(body_obj,DEVICE_ACTIVATION_PARTNER_KEY,item)))
        {
            EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Object_AddItem for DEVICE_ACTIVATION_PARTNER_KEY failed "));
            SYSTEMUTIL_JSON_Item_Delete(item);
        }
        else if(!(item = SYSTEMUTIL_JSON_Item_CreateString((const char *)smart_card_id, sysutil_ctx)))
        {
            EPGE_ERROR_DBG(("Forming  smart_card_id string failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_JSON_Object_AddItem(body_obj,DEVICE_ACTIVATION_SMART_CARD_ID,item)))
        {
            EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Object_AddItem for DEVICE_ACTIVATION_SMART_CARD_ID failed "));
            SYSTEMUTIL_JSON_Item_Delete(item);
        }
        else if(!(item = SYSTEMUTIL_JSON_Item_CreateString((const char *)decoder_id, sysutil_ctx)))
        {
            EPGE_ERROR_DBG(("Forming  decoder_id string failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_JSON_Object_AddItem(body_obj,DEVICE_ACTIVATION_STB_ID,item)))
        {
            EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Object_AddItem for DEVICE_ACTIVATION_STB_ID failed "));
            SYSTEMUTIL_JSON_Item_Delete(item);
        }
        else
        {
           status = OK;
           EPGE_DBG(("creation of body success"));
        }
    }
    else
    {
       EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetSTBProperty retur Failed 0x%x",status));
    }

    return status;
}

/***************************************************************************************
* Function:      GetDeviceActivationPayload()
* Inputs:        JSON context
* Returns:       error if configuration file not define with partner key or password else SUCCESS
* Description:    *
* Sample of JSON Body getting generated for AMDOCS server
*    "siginfo": { "sig": "0278dc160a6a71d74acf3fa74f283cf0366ec0fe11888c546c71b9a2bd2f8297",
*                 "timestamp": "2021-02-01T06:57:26Z"
*                },
*    "body":   { "partnerkey": "XXXXX",
*                "smc_id": "<Smart card id>",
*                 "decoder_id": "stb serail number"
*               }
***************************************************************************************/
static SYSTEM_STATUS GetDeviceActivationPayload(SYSTEMUTIL_JSON_Item activation_object)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    ULONG   current_time_in_secs= 0;
    uint8_t time_str[STR_FORMATTED_DATE_TIME_STORAGE] = {'\0'};
    UBYTE   sig_sha256_hash[(SHA256_DIGEST_LENGTH *2)+1] = {'\0'};
    SYSTEMUTIL_JSON_Item   body_object= NULL;
    SYSTEMUTIL_JSON_Item   siginfo_object = NULL;
    int32_t str_cmp_result = 0;
    SYSTEMUTIL_CTX_Context sysutil_ctx = APPENGINE_GetSysUtilContext();
    ULONG card_id = 0;
    UBYTE temp_smart_card_id[DEVICE_ACTIVATION_SMART_CARD_ID_MAX_NO_DIGITS + 1]= {'\0'};
    UBYTE smart_card_id[DEVICE_ACTIVATION_SMART_CARD_ID_MAX_NO_DIGITS + 1]= {'\0'};
    UBYTE card_checkDigit = 0;

    VIDEOGUARD_GetSmartCardID(&card_id);
    VIDEOGUARD_GetSmartCardIDCheckDigit (&card_checkDigit);

    /* Total Card digits should be 12 and starts with 0 */
    snprintf((char*)temp_smart_card_id,(size_t)DEVICE_ACTIVATION_SMART_CARD_ID_MAX_NO_DIGITS,"%10ld%1d",card_id,card_checkDigit);
    snprintf((char*)smart_card_id,(size_t)DEVICE_ACTIVATION_SMART_CARD_ID_MAX_NO_DIGITS+1,"%0*d%s",
        DEVICE_ACTIVATION_SMART_CARD_ID_MAX_NO_DIGITS - strnlen_s(temp_smart_card_id,
        DEVICE_ACTIVATION_SMART_CARD_ID_MAX_NO_DIGITS+1), 0,temp_smart_card_id);
    EPGE_DBG(("GetDeviceActivationPayload activation url[%s] partner_key[%s] password [%s],SMC[%s] \n",
                   f_amdocs_config_data.device_activation_url,
                   f_amdocs_config_data.partner_key,
                   f_amdocs_config_data.password,
                   smart_card_id));

    strcmp_s((const char *)f_amdocs_config_data.partner_key,(size_t)MAX_PASSWORD_PARTNERKEY_LENGTH,"",&str_cmp_result);
    if (str_cmp_result == 0)
    {
        EPGE_ERROR_DBG(("Failed to read partneykey info from vws config file"));
    }
    else
    {
        str_cmp_result=0;
        strcmp_s((const char *)f_amdocs_config_data.password,(size_t)MAX_PASSWORD_PARTNERKEY_LENGTH,"",&str_cmp_result);
        if(str_cmp_result == 0 )
        {
            EPGE_ERROR_DBG(("Failed to read password info from vws config file"));
        }
        else
        {
            str_cmp_result=0;
            strcmp_s((const char *)f_amdocs_config_data.device_activation_url,(size_t)DEVICE_ACTIVATION_URL_MAX_LENGTH,"",&str_cmp_result);
            if(str_cmp_result == 0 )
            {
                EPGE_ERROR_DBG(("Failed to read activation URL info from vws config file"));
            }
            else if(!IsSystemStatusOK(ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_time_in_secs)))
            {
               EPGE_ERROR_DBG(("ENGAPIAppBaseGetCurrentUTCTimeAsLong Failed "));
            }
            else if (VWSS_formatUtcTime((SYSTEMTIME_TIMEDATE)current_time_in_secs, time_str) == VWS_STATUS_FAILED)
            {
               EPGE_ERROR_DBG(("VWSS_formatUtcTime Failed "));
            }
                else if(!IsSystemStatusOK(GenerateSHA256Signature(current_time_in_secs,sig_sha256_hash,smart_card_id)))
            {
                EPGE_ERROR_DBG(("GenerateSHA256Signature Failed "));
            }
            else if (!(siginfo_object = SYSTEMUTIL_JSON_Item_CreateObject(sysutil_ctx)))
            {
                EPGE_ERROR_DBG(("creating  siginfo object failed "));
            }
            else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_JSON_Object_AddItem(activation_object,
                                                   (char*)DEVICE_ACTIVATION_SIGINFO,siginfo_object)))
            {
                SYSTEMUTIL_JSON_Item_Delete(siginfo_object);
                EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Object_AddIte for siginfo failed.."));
            }
            else if (!IsSystemStatusOK(CreateSiginfoAndFrameJSON(siginfo_object,time_str,sig_sha256_hash)))
            {
                SYSTEMUTIL_JSON_Item_Delete(siginfo_object);
                EPGE_ERROR_DBG(("CreateSigAndFrameJSON failed.."));
            }
            else if (!(body_object = SYSTEMUTIL_JSON_Item_CreateObject(sysutil_ctx)))
            {
                EPGE_ERROR_DBG(("creating  body object failed "));
            }
            else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_JSON_Object_AddItem(activation_object,
                                                   (char*)DEVICE_ACTIVATION_BODY,body_object)))
            {
                SYSTEMUTIL_JSON_Item_Delete(body_object);
                EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Object_AddItem for body failed.."));
            }
                else if (!IsSystemStatusOK(CreateBodyAndFrameJSON(body_object,smart_card_id)))
            {
                SYSTEMUTIL_JSON_Item_Delete(body_object);
                EPGE_ERROR_DBG(("CreateBodyAndFrameJSON failed.."));
            }
            else
            {
                 /* created succesfully */
                 status = OK;
                 EPGE_DBG(("ActivateDevice creating JSON is Success "));
            }
        }
    }

    return status;
}

static size_t HttpHeaderCB(void *ptr, size_t size, size_t nitems, void *prv_data)
{
    EPGE_DBG(("HttpHeaderCB"));
    return (size * nitems);
}

/* AMDOCS self activation write CB function  to copy the server response */
static size_t DeviceActivationHttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    size_t length = 0U;
    size_t realloc_size = 0U;
    APP_AMDOCS_DEVICE_ACTIVATION_USERDATA* activation_user_data = NULL;
    char *realloced_mem = NULL;
    BOOLEAN incomplete = FALSE;

    EPGE_DBG(("DeviceActivationHttpWriteCB buffer %p, size %d, nitems %d, outstream %p",buffer,size,nitems,outstream));
    if(outstream)
    {
        activation_user_data = (APP_AMDOCS_DEVICE_ACTIVATION_USERDATA*)outstream;
        length = (size * nitems);
        EPGE_DBG(("DeviceActivationHttpWriteCB length[%d] buffer[%s] \n",length, buffer));

        if ((length > 0U) && (buffer != NULL))
        {
            if (activation_user_data->response_payload)
            {
                realloc_size = activation_user_data->response_payload_len + length;
                /* Reallocating the buffer if response data comes chunk by chunk */
                realloced_mem = (char*)APIRealloc(activation_user_data->response_payload, realloc_size + 1);
                if(realloced_mem)
                {
                    activation_user_data->response_payload = realloced_mem;
                    /* We can't go with memset here as existing data is already copied to realloced_mem */
                    activation_user_data->response_payload[realloc_size] = '\0';

                    /* Copy the chunk received newly from the 'buffer' */
                    if(EOK == memcpy_s((activation_user_data->response_payload + activation_user_data->response_payload_len),
                        length, buffer, length))
                    {
                        activation_user_data->response_payload_len += length;
                        EPGE_DBG(("2nd Chunk DeviceActivationHttpWriteCB response_payload_len[%d] response_payload[%s] \n",
                            activation_user_data->response_payload_len, activation_user_data->response_payload));
                        status = SYSTEM_STATUS_OK;
                    }
                }
            }
            else
            {
                /* Considers the first chunk of http response */
                if (NULL == (activation_user_data->response_payload = (char*)APIMalloc(length +1)))
                {
                    EPGE_ERROR_DBG(("HTTP Response buffer APIMalloc failed -> Alloc size:%u", length));
                }
                else if (EOK != memset_s(activation_user_data->response_payload, length + 1, 0, length + 1))
                {
                    EPGE_ERROR_DBG(("HTTP Response buffer memset_s failed -> Alloc size:%u", length));
                }
                /* Copy the chunk received newly from the 'buffer' */
                else if (EOK != memcpy_s((activation_user_data->response_payload + activation_user_data->response_payload_len),
                    length, buffer, length))
                {
                    EPGE_ERROR_DBG(("HTTP Response buffer memcpy_s failed -> Alloc size:%u", length));
                }
                else
                {
                    activation_user_data->response_payload_len += length;
                    EPGE_DBG(("1st Chunk DeviceActivationHttpWriteCB response_payload_len[%d] response_payload[%s] \n",
                        activation_user_data->response_payload_len, activation_user_data->response_payload));
                    status = SYSTEM_STATUS_OK;
                }
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Userdata NULL or invalid session handle"));
    }

    if(status == SYSTEM_STATUS_NOT_OK)
    {
        length = 0U;
        incomplete = TRUE;
        EPGE_ERROR_DBG(("HTTP Response buffer memory opearation failed "));
    }

/* Free memory in case error happen and HTTP post did not happen */
    if(incomplete && activation_user_data && activation_user_data->response_payload)
    {
        APIFree(activation_user_data->response_payload);
        activation_user_data->response_payload = NULL;
        activation_user_data->response_payload_len = 0;
    }

    return length;
}

/* AMDOCS self activation HttpAsync_CBNotification function */
static void DeviceActivationHttpAsyncCB(HTTP_API_Handle_t *session_handle,
    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status,void *user_data)
{
    APP_AMDOCS_DEVICE_ACTIVATION_USERDATA* activation_user_data = (APP_AMDOCS_DEVICE_ACTIVATION_USERDATA*)user_data;
    ULONG http_code = 0U;
    SYSTEM_STATUS ret_status = SYSTEM_STATUS_NOT_OK;

    EPGE_DBG(("DeviceActivationHttpAsyncCB session_handle %p, status 0x%x, event %d, user_data %p",
        session_handle, status, event, user_data));

    if(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED != event)
    {
        EPGE_ERROR_DBG(("request failed, event [%d]",event));
    }
    else if(!IsSystemStatusOK(ret_status = HTTP_API_GetInfo(session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code)))
    {
        EPGE_ERROR_DBG(("HTTP_API_GetInfo failed [0x%x], treating this as request failure.",ret_status));
    }

    EPGE_DBG(("DeviceActivationHttpAsyncCB http code %d", http_code));
    if(activation_user_data) {
        EPGE_DBG(("DeviceActivationHttpAsyncCB: response_payload_len[%d] response_payload[%s] \n",
            activation_user_data->response_payload_len, activation_user_data->response_payload));
    }

    /*No more info is required from the session, destroying it.*/
    HTTP_API_SessionDestroy(session_handle);
    if(!activation_user_data)
    {
        EPGE_ERROR_DBG(("user data is NULL, cannot identify the request source."));
    }
    else
    {
        if(200 != http_code)
        {
            EPGE_ERROR_DBG(("DeviceActivationHttpAsyncCB is not 200 : http code %d", http_code));
        }
        else if(activation_user_data->response_payload_len)
        {
            /* Avoid parsing of Amdoc response as its keep on changing */
            EPGE_DBG(("DeviceActivationHttpAsyncCB : Device Activation Job Done"));
        }
        APIFree(activation_user_data->response_payload);
        activation_user_data->response_payload = NULL;
        APIFree(activation_user_data);
        activation_user_data = NULL;
    }

    return ;
}

static HTTP_API_Slist_t* CreateSlist(const char* headers[], USHORT headers_len)
{
    USHORT count = 0U;
    HTTP_API_Slist_t *header_list = NULL;
    HTTP_API_Slist_t *header_list_tmp = NULL;

    EPGE_DBG(("CreateSlist"));
    for(;count < headers_len;count++)
    {
        header_list_tmp = header_list;
        if(!(header_list = HTTP_API_SlistAppend(header_list,headers[count])))
        {
            /*its OK to pass NULL, its handled gracefully.*/
            HTTP_API_SlistFreeAll(header_list_tmp);
            header_list_tmp = NULL;
            EPGE_ERROR_DBG(("HTTP_API_SlistAppend failed for header : %s",headers[count]));
            break;
        }
    }
    EPGE_DBG(("CreateSlist ptr [0x%p]",header_list));
    return header_list;
}


