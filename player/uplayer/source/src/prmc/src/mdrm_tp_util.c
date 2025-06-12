/*
    Copyright (c) Synamedia Limited 2020
    P R O P R I E T A R Y & C O N F I D E N T I A L
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

*/
#include <stdint.h>
#include <string.h>
#include "diag_log.h"
#include "apiplay.h"

#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemitc_api.h"
#include "systemutil_json.h"
#include "memman_api.h"
#include "http_api_async.h"
#include "mdrm_api.h"
#include "prv_task.h"
#include "prv_init.h"
#include "prv_http.h"
#include "mdrm_tp_util.h"
extern SYSTEMUTIL_CTX_Context  g_prv_sysutil_context;

static MDRM_API_STATUS ParseHeaderObjectOfDrmObject(SYSTEMUTIL_JSON_Item json_headers_object,PRV_REQUEST_NODE *req_resp_node);
static MDRM_API_STATUS RetrivePayloadObjectOfDrmObject(SYSTEMUTIL_JSON_Item json_payload_object,PRV_REQUEST_NODE *req_resp_node,char *drm_info_val);
static PRV_STATUS DecodeThirdPartyLicenseResponseProperty(MDRM_API_REQ_RESP_PARAM_TYPE property_type, SYSTEMUTIL_JSON_Item json_object,
                                                      uint32_t http_code, MDRM_API_REQ_RESP_PARAM *params);

/*Parse the Licence response for 3rd party provider */
PRV_STATUS DecodeThirdPartyLicenseRequestResponse( PRV_REQUEST_NODE *req_resp_node_data, char *body_buffer,
                                                         uint32_t http_code,MDRM_API_RESPONSE  *client_response)
{
    PRV_STATUS prv_status = PRV_STATUS_OK;
    PRV_STATUS property_decode_status = PRV_STATUS_OK;
    MDRM_API_REQ_RESP_PARAM *param_ptr = NULL;
    SYSTEMUTIL_JSON_Item json_object = NULL;
    uint32_t number_of_properties = 0;
    uint32_t count = 0;

    PRV_FN_ENTRY(__FUNCTION__);
    //only license data is expected in response
    MDRM_API_REQ_RESP_PARAM_TYPE valid_resp_param_list[] =
    {
            MDRM_API_PARAM_TYPE_S_LICENSE_DATA,
    };
    MDRM_API_REQ_RESP_PARAM_TYPE error_resp_prop_list[] =
    {
        MDRM_API_PARAM_TYPE_S_ERROR_TEXT
    };

    client_response->request_handle = req_resp_node_data->request_handle;
    client_response->request_type = req_resp_node_data->request_type;
    client_response->user_tag = req_resp_node_data->user_tag;
    client_response->status = MapHttpResponseCodeToApiStatus(http_code);

    if (body_buffer == NULL)
    {
        return (prv_status);
    }
    else
    {
        /* Get JSON object from response buffer */
        json_object = SYSTEMUTIL_JSON_Parse((const char*)body_buffer, g_prv_sysutil_context);
        if (json_object == NULL)
        {
           PRV_DBG_INFO(("json_object is NULL. Returning."));
           return (prv_status);
        }
    }

    client_response->response.license_response= PRV_MALLOC((uint32_t)sizeof(MDRM_API_LICENSE_PARAMS));
    if (client_response->response.license_response!= NULL)
    {
        memset(client_response->response.license_response,0,(sizeof(MDRM_API_LICENSE_PARAMS)));
        PRV_DBG_INFO(("license_response [0x%x]", client_response->response.license_response));

        if (http_code == 200U)
        {
            number_of_properties = sizeof(valid_resp_param_list)/sizeof(MDRM_API_REQ_RESP_PARAM_TYPE);
            client_response->response.license_response->params = PRV_MALLOC((uint32_t)sizeof(MDRM_API_REQ_RESP_PARAM)*number_of_properties);
        }
        else
        {
            number_of_properties = sizeof(error_resp_prop_list)/sizeof(MDRM_API_REQ_RESP_PARAM_TYPE);
            client_response->response.license_response->params = PRV_MALLOC((uint32_t)sizeof(MDRM_API_REQ_RESP_PARAM)*number_of_properties);
        }

        if (client_response->response.license_response->params != NULL)
        {
            client_response->response.license_response->number_of_params = number_of_properties;
            memset(client_response->response.license_response->params,0,(sizeof(MDRM_API_REQ_RESP_PARAM)*number_of_properties));
            PRV_DBG_INFO(("license_response->params [0x%x]", client_response->response.license_response->params));
            param_ptr = client_response->response.license_response->params;
            PRV_DBG_INFO(("response_buffer %s", body_buffer));
            PRV_DBG_INFO(("json_object[0x%x] number_of_properties[%d]", json_object, number_of_properties));
            for (; count < number_of_properties; count++)
            {
                if (http_code == 200U)
                {
                    property_decode_status = DecodeThirdPartyLicenseResponseProperty(valid_resp_param_list[count], json_object, http_code, param_ptr);
                }
                else
                {
                    //use generic function for license error
                    property_decode_status = DecodeLicenseResponseProperty(error_resp_prop_list[count], json_object, http_code, param_ptr);
                    /* In case, if the licence response does not have the "errorReason" property , there will be no error text
                     * in such cases, free the response memory and send only the http_code to client
                     */
                    if(property_decode_status != PRV_STATUS_OK)
                    {
                        prv_status = FreeClientResponseMemory(client_response);
                        break;
                    }
                }

                if (property_decode_status == PRV_STATUS_OK)
                {
                    param_ptr++;
                }
            }

            if (json_object != NULL)
            {
                SYSTEMUTIL_JSON_Item_Delete(json_object);
                json_object = NULL;
            }
        }
        else
        {
            client_response->status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
        }
    }
    else
    {
        client_response->status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
    }

    return (prv_status);
}

/* Parse License data from json response buffer : The License Response parsing is based on the CP

"cp":"LIONSGATEPLAY",
   "drm":{
      "url":"https://widevine-proxy.drm.technology/proxy",
      "persistable":false,
      "method":"POST",
      "licensePayloadKey":"default",
      "licenseValidity":1592500536057,
      "headers":{
         "Content-Type":"application/json"
},
"payload":{
         "drm_info":"EXO_PAYLOAD",
         "kid":"13AA0EA2-9EC4-CC08-B318-863FDD832F38",
         "token":"starzplay-cp|2020-06-01T08:03:50Z|ZOwYmZ4Mj7SrBql3faNPv9S/lbj4fvCgBHLHtSIi7FDd6ttQgO5+kK3kGQMfNiDQJDH+NkDqDgoMf3RUR/EhfeJmnvV1ai28YKbj/cGKkZvmk3mkVckXrMGBeEaCaoBd5tcjUV1iZ0JIAM/+pGB5tiHC/BGxh+xVModtcu8k1IM=|39889a672246356e1d1e2eb4a2d571f94201dcc9"
},

"cp":"ULTRA"
    "drm":{
        "headers":{"Accept":"application/json",
        "Content-Type":"application/json","nv-authorizations":"eyJraWQiOiIzNjk0MDciLCJ0eXAiOiJKV1QiLCJhbGciOiJIUzI1NiJ9.eyJ2ZXIiOiIxLjAiLCJ0eXAiOiJDb250ZW50QXV0aFoiLCJleHAiOjE2Mzg5ODY3NDUsImNvbnRlbnRSaWdodHMiOlt7ImNvbnRlbnRJZCI6IjYxMDkwMmI3M2I5NzE0NTczMzZkOGM2ZSIsInN0YXJ0IjoiMjAyMS0xMi0wOFQyMTozNTo0NS41NTRaIiwiZW5kIjoiMjAyMS0xMi0wOFQyMzozNTo0NS41NTRaIiwiZHVyYXRpb24iOjcyMDAsInN0b3JhYmxlIjpmYWxzZSwiZGVmYXVsdFVzYWdlUnVsZXMiOnsiZGlnaXRhbE9ubHkiOmZhbHNlLCJoZGNwIjpmYWxzZSwidW5wcm90ZWN0ZWREaWdpdGFsT3V0cHV0Ijp0cnVlfX1dfQ.yI9oZYF932DdDCAjOJpyduqd8fATQQ_LQTT3oYLH8S4"},
        "licensePayloadKey":"license",
        "licenseValidity":1638986745554,
        "method":"POST",
        "payload":{"challenge":"EXO_PAYLOAD"},
        "persistable":false,
        "url":https://air9q2dn.anycast.nagra.com/AIR9Q2DN/wvls/contentlicenseservice/v1/licenses},
*/
static PRV_STATUS DecodeThirdPartyLicenseResponseProperty(MDRM_API_REQ_RESP_PARAM_TYPE property_type, SYSTEMUTIL_JSON_Item json_object,
                                                      uint32_t http_code, MDRM_API_REQ_RESP_PARAM *params)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item json_key=NULL;
    SYSTEMUTIL_JSON_Item_Type json_object_type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
    SYSTEMUTIL_JSON_Item array_obj = NULL;
    size_t string_length = 0;
    int32_t data = 10;
    uint32_t arr_size = 0;
    uint16_t arr_idx = 0;
    char *string = NULL;
    char *op_string = NULL;

    PRV_FN_ENTRY(__FUNCTION__);
    PRV_DBG_INFO(("property_type[0x%d]", property_type));

    params->param_type = property_type;

    switch(property_type)
    {
        case MDRM_API_PARAM_TYPE_S_LICENSE_DATA:
            PRV_DBG_INFO(("DecodeThirdPartyLicenseResponseProperty Licence Data \n"));
            json_key=SYSTEMUTIL_JSON_Object_GetItem(json_object,"custom");
            if(json_key != NULL)
            {
                PRV_DBG_INFO(("DecodeThirdPartyLicenseResponseProperty custom object \n"));
                json_object_type = SYSTEMUTIL_JSON_Item_GetType(json_key);
                PRV_DBG_INFO(("DecodeThirdPartyLicenseResponseProperty custom json_key json_object_type %d\n",json_object_type));
                if(json_object_type == SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
                {
                    string = (char *)SYSTEMUTIL_JSON_Item_GetString(json_key);
                    if (string != NULL)
                    {
                        string_length = strlen(string);
                        PRV_DBG_INFO(("DecodeThirdPartyLicenseResponseProperty license string %s string_length %d\n",string,string_length));
                        op_string = params->param.licenseData= PRV_MALLOC((uint32_t)(string_length+1));
                    }
                }
            }
            else
            {
                json_key=SYSTEMUTIL_JSON_Object_GetItem(json_object,"license");
                if(json_key != NULL)
                {
                    PRV_DBG_INFO(("DecodeThirdPartyLicenseResponseProperty license object\n"));
                    arr_size = SYSTEMUTIL_JSON_Array_GetSize(json_key);
                    PRV_DBG_INFO(("DecodeThirdPartyLicenseResponseProperty license arr_size %d\n",arr_size));
                    for(arr_idx = 0; arr_idx < arr_size; arr_idx++)
                    {
                        if (NULL == (array_obj = SYSTEMUTIL_JSON_Array_GetItem(json_key, arr_idx)))
                        {
                            PRV_DBG_INFO(("!!!!!!SYSTEMUTIL_JSON_Array_GetItem() returns NULL object!!!!!!!"));
                            continue;
                        }
                        json_object_type = SYSTEMUTIL_JSON_Item_GetType(array_obj);
                        PRV_DBG_INFO(("DecodeThirdPartyLicenseResponseProperty license json_object_type %d\n",json_object_type));
                        if(json_object_type == SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
                        {
                            string = (char *)SYSTEMUTIL_JSON_Item_GetString(array_obj);
                            if (string != NULL)
                            {
                                string_length = strlen(string);
                                PRV_DBG_INFO(("DecodeThirdPartyLicenseResponseProperty license string %s string_length %d\n",string,string_length));
                                op_string = params->param.licenseData= PRV_MALLOC(string_length+1);
                                break;
                            }
                        }
                    }
                }
            }
        break;

        default:
        PRV_DBG_INFO(("Property not supported"));
        break;
    }
    if ((string != NULL) && (op_string != NULL) &&
        (string_length > 0))
    {
        op_string[string_length] = '\0';
        memcpy(op_string, string,string_length);
        PRV_DBG_INFO(("Decoded Property %s", op_string));
        prv_status = PRV_STATUS_OK;
    }

    PRV_FN_EXIT(prv_status);
    return(prv_status);
}

/*Parse play response for 3rd party provider through MDRM interface */
MDRM_API_STATUS ParseThirdPartyPlayResponse(char* tp_cp_blob, uint32_t tp_cp_blob_len,PLAYER_PARAMETER_TP_PLAY_RESPONSE *play_response)
{
    MDRM_API_STATUS status = MDRM_API_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item json_object = NULL, json_playback_object = NULL,json_headers_object = NULL,json_headers_array_elements = NULL;
    uint32_t header_indx = 0, total_header_len = 0;
    char *pair_value = NULL, *key_value = NULL;

    if((play_response) && (tp_cp_blob) && (g_prv_sysutil_context))
    {
        json_object = SYSTEMUTIL_JSON_Parse((const char*)tp_cp_blob, g_prv_sysutil_context);
        if (json_object == NULL)
        {
           PRV_DBG_INFO(("Parsing tp cp blob failed"));
        }
        else
        {
            PRV_DBG_INFO(("response_buffer %s",tp_cp_blob));

            /*  Typical TP CP Blob
             * {"abr":
             * {"default":"auto"},
             * "contentId":"ULTRA_MOVIE_3_Idiots",
             * "playback":{"headers":{"Cookie":"CloudFront-Policy=eyJTdGF0ZW1lbnQiOiBbeyJSZXNvdXJjZSI6Imh0dHBzOi8vdm9kLmFpcnRlbHhzdHJlYW0uaW4vb3V0cHV0L3VsdHJhL01PVklFLzNfSURJT1RTX3Rlc3RfMS8qIiwiQ29uZGl0aW9uIjp7IkRhdGVMZXNzVGhhbiI6eyJBV1M6RXBvY2hUaW1lIjoxNjAyNTUyOTMyfX19XX0_;
                          CloudFront-Key-Pair-Id=APKAIWHAQM7JDJRYIKDA;CloudFront-Signature=mrGkPaSeOg8GT2tQ3LfC6J22nFICDaDDthKDvXcSi1QdWsEh9~PajoqPin-TVRwcWp9ewyzGE~wprl6Ry7E9eTVACi-0I6gBkdElxdefAm0iiFruzyYMfwFxj37EODENob51GvTEAheT3kbH-NxLMg2Kbduti6cx0V5qUwKTf-tezQmS3cxiq0NdC0BaYnn2EEZTPyiqXs-VL6wP791FzGojxxlnnys-
                          Rdu9CTM-l1awneQWMUsCpNpI10Dz-5xBk41gjLPZksKI~UBE2fPva6ormZajVewfSbRpqTavyJhJByAfzC2P~qe7Rt-4LJNEF0XMopGlI2mDJFFirfu-Rg__","circle":"dl"},
             *          "imaEnabled":false,
             *          "method":"GET",
             *          "playUrl":"https://vod.airtelxstream.in/output/ultra/MOVIE/3_IDIOTS_test_1/playlist.m3u8","supportsDVR":false},
             *           "playbackType":"VOD","plg":"hi","success":true}
             */
            json_playback_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, "playback");
            if (json_playback_object != NULL)
            {
                json_headers_object = SYSTEMUTIL_JSON_Object_GetItem(json_playback_object, "headers");
                if (json_headers_object != NULL)
                {
                    play_response->num_of_header_info = SYSTEMUTIL_JSON_Array_GetSize(json_headers_object);
                    play_response->http_header_info = (PLAYER_PARAMETER_TP_HTTP_HEADER_INFO*) APIMalloc((play_response->num_of_header_info) * sizeof(PLAYER_PARAMETER_TP_HTTP_HEADER_INFO));
                    if(play_response->http_header_info != NULL)
                    {
                        memset(play_response->http_header_info,0,((play_response->num_of_header_info) * sizeof(PLAYER_PARAMETER_TP_HTTP_HEADER_INFO)));
                        for(header_indx = 0; header_indx < play_response->num_of_header_info; header_indx++)
                        {
                            PRV_DBG_INFO(("Extracting header index = [%d]",header_indx));
                            json_headers_array_elements = SYSTEMUTIL_JSON_Array_GetItem(json_headers_object, header_indx);
                            if(json_headers_array_elements != NULL)
                            {
                                key_value = SYSTEMUTIL_JSON_Item_GetKey(json_headers_array_elements);
                                if(key_value != NULL)
                                {
                                    pair_value = (char*)SYSTEMUTIL_JSON_Item_GetString(json_headers_array_elements);
                                    if(pair_value != NULL)
                                    {
                                        total_header_len = (uint32_t)strlen(key_value) + (uint32_t)strlen(pair_value) + 1;
                                        play_response->http_header_info[header_indx].http_header = (char*) APIMalloc((total_header_len + 1) * sizeof(char));
                                        if(play_response->http_header_info[header_indx].http_header != NULL)
                                        {
                                            /* The memory will be freed by caller after the usage */
                                            memset(play_response->http_header_info[header_indx].http_header,0,((total_header_len + 1) * sizeof(char)));
                                            sprintf(play_response->http_header_info[header_indx].http_header,"%s:%s",key_value,pair_value);
                                            play_response->http_header_info[header_indx].http_header[(total_header_len + 1)] = '\0';
                                            play_response->http_header_info[header_indx].http_header_len = total_header_len;
                                            PRV_DBG_INFO(("Extracting header data = [%s]",play_response->http_header_info[header_indx].http_header));
                                            status = MDRM_API_STATUS_OK;
                                        }
                                        else
                                        {
                                            PRV_DBG_ERROR(("http_header mem alloc failed"));
                                            status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
                                            break;
                                        }
                                    }
                                    else
                                    {
                                        PRV_DBG_WARN(("Fetching of Pair value failed"));
                                    }
                                }
                                else
                                {
                                    PRV_DBG_WARN(("Fetching of Key value failed"));
                                }
                                SYSTEMUTIL_JSON_Item_Delete(json_headers_array_elements);
                                json_headers_array_elements = NULL;
                            }
                            else
                            {
                                PRV_DBG_WARN(("Fetching of Array failed"));
                            }
                        }
                        /* Free the memory for any failures */
                        if(status == MDRM_API_STATUS_MEMORY_NOT_AVAILABLE)
                        {
                            for(header_indx = 0; header_indx < play_response->num_of_header_info; header_indx++)
                            {
                                if(play_response->http_header_info[header_indx].http_header != NULL)
                                {
                                    APIFree(play_response->http_header_info[header_indx].http_header);
                                    play_response->http_header_info[header_indx].http_header = NULL;
                                }
                            }
                            if(play_response->http_header_info != NULL)
                            {
                                APIFree(play_response->http_header_info);
                                play_response->http_header_info = NULL;
                                play_response->num_of_header_info = 0;
                            }
                        }
                    }
                    else
                    {
                        play_response->num_of_header_info = 0;
                        PRV_DBG_ERROR(("http_header_info mem alloc failed"));
                    }
                    SYSTEMUTIL_JSON_Item_Delete(json_headers_object);
                    json_headers_object = NULL;
                }
                else
                {
                    PRV_DBG_ERROR(("Getting headers object failed"));
                }
                SYSTEMUTIL_JSON_Item_Delete(json_playback_object);
                json_playback_object = NULL;
            }
            else
            {
                PRV_DBG_ERROR(("Getting playback object failed"));
            }
            SYSTEMUTIL_JSON_Item_Delete(json_object);
            json_object = NULL;
        }
    }
    else
    {
        PRV_DBG_ERROR(("Invalid inpt parameters"));
    }
    return status;
}

/*
* MDRM helper Util for thrid party  to retrive params method/headers/payload to issue http request for given request
* Input  request_params-contains tp_cp_blob of client
* Output req_resp_node - Rerived uri/method/headers/payload
*
*/
MDRM_API_STATUS PrepareThirdPartyLicenseRequest(MDRM_API_REQUEST_PARAMETERS *request_params,PRV_REQUEST_NODE *req_resp_node)
{
    MDRM_API_STATUS api_status = MDRM_API_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item json_object = NULL, json_drm_object = NULL,json_key=NULL,json_headers_object=NULL,json_drm_payload=NULL;
    char *drm_info_key_val=NULL;
    const char *http_method=NULL;

    PRV_FN_ENTRY(__FUNCTION__);

    do
    {
        if(request_params == NULL || req_resp_node == NULL)
        {
            PRV_DBG_ERROR(("PrepareThirdPartyLicenseRequest Null input Param"));
            return api_status;
        }
        if(request_params->request.third_party_licence_param->tp_cp_blob_len == 0 || request_params->request.third_party_licence_param->tp_cp_blob == NULL)
        {
            PRV_DBG_ERROR(("PrepareThirdPartyLicenseRequest invalid tp cp blob len =%d",request_params->request.third_party_licence_param->tp_cp_blob_len));
            return api_status;
        }
        PRV_DBG_INFO(("tp cp blob string %s",request_params->request.third_party_licence_param->tp_cp_blob));

        json_object = SYSTEMUTIL_JSON_Parse((const char*)request_params->request.third_party_licence_param->tp_cp_blob,g_prv_sysutil_context);
        if(json_object == NULL)
        {
            PRV_DBG_ERROR(("PrepareThirdPartyLicenseRequest Null Json object"));
            break;
        }
        json_drm_object = SYSTEMUTIL_JSON_Object_GetItem(json_object,"drm");
        if(json_drm_object == NULL)
        {
            PRV_DBG_ERROR(("PrepareThirdPartyLicenseRequest Null Json drm object"));
            break;
        }
        json_key=SYSTEMUTIL_JSON_Object_GetItem(json_drm_object,"url");
        if(json_key ==NULL)
        {
            PRV_DBG_ERROR(("PrepareThirdPartyLicenseRequest Null Json key object for uri"));
            break;
        }
        APIStrnCpy(req_resp_node->request_uri,SYSTEMUTIL_JSON_Item_GetString(json_key),MAX_REQUEST_URI_LENGTH-1);
        req_resp_node->request_uri[MAX_REQUEST_URI_LENGTH-1]='\0';

        PRV_DBG_INFO(("PrepareThirdPartyLicenseRequest url is %s",req_resp_node->request_uri));
        json_key=NULL;
        json_key=SYSTEMUTIL_JSON_Object_GetItem(json_drm_object,"method");
        if(json_key==NULL)
        {
            PRV_DBG_ERROR(("PrepareThirdPartyLicenseRequest Null Json key object for method"));
            break;
        }
        http_method = SYSTEMUTIL_JSON_Item_GetString(json_key);
        if(http_method && (strcmp(http_method,"POST") == 0))
        {
            req_resp_node->request_method = PRV_HTTP_REQUEST_METHOD_POST;
        }
        else if(http_method && (strcmp(http_method,"GET")) == 0)
        {
            req_resp_node->request_method = PRV_HTTP_REQUEST_METHOD_GET;
        }
        else
        {
            PRV_DBG_ERROR(("PrepareThirdPartyLicenseRequest Invalid method"));
            break;
        }
        PRV_DBG_INFO(("ThirdPartyPerformRequest method is %d",req_resp_node->request_method));
        json_headers_object=SYSTEMUTIL_JSON_Object_GetItem(json_drm_object,"headers");
        if(json_headers_object == NULL)
        {
            PRV_DBG_ERROR(("PrepareThirdPartyLicenseRequest Null  object for headers"));  //Treating absence of http headers as error
            break;
        }
        api_status=ParseHeaderObjectOfDrmObject(json_headers_object,req_resp_node);
        if(api_status !=MDRM_API_STATUS_OK)
        {
            PRV_DBG_ERROR(("ParseHeaderObjectOfDrmObject Failed status=%d ",api_status));
            break;
        }
        //Now payload extraction
        //Retrive paylad only when method is post
        req_resp_node->json_request_body = NULL;
        if(req_resp_node->request_method == PRV_HTTP_REQUEST_METHOD_POST)
        {
            json_drm_payload=SYSTEMUTIL_JSON_Object_GetItem(json_drm_object,"payload");
            if(json_drm_payload == NULL)
            {
                PRV_DBG_WARN(("ParsePayloadObjectOfDrmObject Failed status=%d ",api_status));
                api_status = MDRM_API_STATUS_OK;  //NULL payload may be valid
                break;
            }
            if(request_params->request.third_party_licence_param->license_challenge_len != 0)
            {
                drm_info_key_val = (char*) PRV_MALLOC((uint32_t)(request_params->request.third_party_licence_param->license_challenge_len + 1));
                if(drm_info_key_val != NULL)
                {
                    memcpy((void*)drm_info_key_val,(const void*)request_params->request.third_party_licence_param->license_challenge,(size_t)request_params->request.third_party_licence_param->license_challenge_len); 
                    drm_info_key_val[request_params->request.third_party_licence_param->license_challenge_len]='\0';
                }
                else
                {
                    PRV_DBG_INFO(("PrepareThirdPartyLicenseRequest PRV Malloc failed for drm info key val"));
                    api_status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
                    break;
                }

            }
            api_status = RetrivePayloadObjectOfDrmObject(json_drm_payload,req_resp_node,drm_info_key_val);
            if(api_status !=MDRM_API_STATUS_OK)
            {
                PRV_DBG_ERROR(("RetrivePayloadObjectOfDrmObject Failed status=%d ",api_status));
                break;
            }
        }
        api_status=MDRM_API_STATUS_OK;
    }while(0);
    if(json_object != NULL)
        SYSTEMUTIL_JSON_Item_Delete(json_object);
    if(drm_info_key_val !=NULL)
          PRV_FREE(drm_info_key_val);
    PRV_FN_EXIT(api_status);
    return api_status;
}

/*
*Parse the header object of drm object to retrive http headers from header object
*In  -json_headers_object -json object containing header object
*out -req_resp_node param to populate http headers
*/
static MDRM_API_STATUS ParseHeaderObjectOfDrmObject(SYSTEMUTIL_JSON_Item json_headers_object,PRV_REQUEST_NODE *req_resp_node)
{
    PRV_FN_ENTRY(__FUNCTION__);

    const char *key_name = NULL;
    const char *key_val = NULL;
    MDRM_API_STATUS status = MDRM_API_STATUS_OK;
    uint32_t header_len = 0;
    SYSTEMUTIL_JSON_Item json_headers_array_elements = NULL;
    uint32_t header_count = 0;

    req_resp_node->no_of_headers=0;
    req_resp_node->header_list=NULL;
    req_resp_node->no_of_headers = SYSTEMUTIL_JSON_Array_GetSize(json_headers_object);

    PRV_DBG_INFO(("ParseHeaderObjectOfDrmObject no of headers =%d",req_resp_node->no_of_headers));

    if(req_resp_node->no_of_headers == 0)
    {
        PRV_FN_EXIT(status);
        return status;
    }
    req_resp_node->header_list = (PRV_HTTP_HEADER_INFO*)PRV_MALLOC((req_resp_node->no_of_headers) * sizeof(PRV_HTTP_HEADER_INFO));
    if(req_resp_node->header_list == NULL)
    {
        PRV_DBG_ERROR(("ParseHeaderObjectOfDrmObject PRV Malloc failed"));
        return MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
    }
    for(header_count = 0 ;header_count<req_resp_node->no_of_headers; ++header_count)
    {
        json_headers_array_elements = NULL;
        json_headers_array_elements = SYSTEMUTIL_JSON_Array_GetItem(json_headers_object, header_count);
        if(json_headers_array_elements != NULL)
        {
            key_name = SYSTEMUTIL_JSON_Item_GetKey(json_headers_array_elements);
            if(key_name != NULL)
            {
                key_val = (char*)SYSTEMUTIL_JSON_Item_GetString(json_headers_array_elements);
                if(key_val != NULL)
                {
                    header_len = (uint32_t)strlen(key_name) + (uint32_t)strlen(key_val) + 3;  /*extra one each for '\0',: and ws*/
                    req_resp_node->header_list[header_count].http_header = (char*) PRV_MALLOC(header_len *sizeof(char));
                    if(req_resp_node->header_list[header_count].http_header != NULL)
                    {
                        memset(req_resp_node->header_list[header_count].http_header,0,(size_t)header_len);
                        sprintf(req_resp_node->header_list[header_count].http_header,"%s: %s",key_name,key_val);
                        PRV_DBG_INFO(("Http header %s",req_resp_node->header_list[header_count].http_header));
                        req_resp_node->http_headers_list =  HTTP_API_SlistAppend(req_resp_node->http_headers_list,req_resp_node->header_list[header_count].http_header);
                    }
                    else
                    {
                        PRV_DBG_ERROR(("ParseHeaderObjectOfDrmObject PRV Malloc failed"));
                        status = MDRM_API_STATUS_MEMORY_NOT_AVAILABLE;
                        break;
                    }
                }
                else
                {
                    PRV_DBG_INFO(("ParseHeaderObjectOfDrmObject Fetching of Pair value failed"));
                    status = MDRM_API_STATUS_NOT_OK;
                    break;
                }
            }
            else
            {
                PRV_DBG_INFO(("ParseHeaderObjectOfDrmObject Fetching of Key value failed"));
                status = MDRM_API_STATUS_NOT_OK;
                break;
            }
        }
        else
        {
            PRV_DBG_INFO(("ParseHeaderObjectOfDrmObject Fetching of Array failed"));
            status = MDRM_API_STATUS_NOT_OK;
            break;
        }
    }
    //free the header memory if status is not ok
    if(status != MDRM_API_STATUS_OK)
    {
        for(header_count  =0; header_count<req_resp_node->no_of_headers; ++header_count)
        {
            if(req_resp_node->header_list[header_count].http_header != NULL)
            {
                PRV_FREE(req_resp_node->header_list[header_count].http_header);
                req_resp_node->header_list[header_count].http_header = NULL;
            }
        }
        if(req_resp_node->header_list != NULL)
        {
            PRV_FREE(req_resp_node->header_list);
            req_resp_node->header_list = NULL;
        }
    }
    PRV_FN_EXIT(status);
    return( status );
}

/*
*Retrieve payload  object of drm object and replace "drm_info"  key to custom val
*In  -json_payload_object - payload object tag from drm object
*    -drm_info_val - custom replacement string that is license challenge
*out -req_resp_node - populate request payload in json format

The License Fetch/ Response parsing is based on the CP:
"cp":"LIONSGATEPLAY",
   "drm":{
      "url":"https://widevine-proxy.drm.technology/proxy",
      "persistable":false,
      "method":"POST",
      "licensePayloadKey":"default",
      "licenseValidity":1592500536057,
      "headers":{
         "Content-Type":"application/json"
},
"payload":{
         "drm_info":"EXO_PAYLOAD",
         "kid":"13AA0EA2-9EC4-CC08-B318-863FDD832F38",
         "token":"starzplay-cp|2020-06-01T08:03:50Z|ZOwYmZ4Mj7SrBql3faNPv9S/lbj4fvCgBHLHtSIi7FDd6ttQgO5+kK3kGQMfNiDQJDH+NkDqDgoMf3RUR/EhfeJmnvV1ai28YKbj/cGKkZvmk3mkVckXrMGBeEaCaoBd5tcjUV1iZ0JIAM/+pGB5tiHC/BGxh+xVModtcu8k1IM=|39889a672246356e1d1e2eb4a2d571f94201dcc9"
},
--------------------------------------------------------------------------
"cp":"ULTRA"
"drm":{
"headers":{"Accept":"application/json",
"Content-Type":"application/json","nv-authorizations":"eyJraWQiOiIzNjk0MDciLCJ0eXAiOiJKV1QiLCJhbGciOiJIUzI1NiJ9.eyJ2ZXIiOiIxLjAiLCJ0eXAiOiJDb250ZW50QXV0aFoiLCJleHAiOjE2Mzg5ODY3NDUsImNvbnRlbnRSaWdodHMiOlt7ImNvbnRlbnRJZCI6IjYxMDkwMmI3M2I5NzE0NTczMzZkOGM2ZSIsInN0YXJ0IjoiMjAyMS0xMi0wOFQyMTozNTo0NS41NTRaIiwiZW5kIjoiMjAyMS0xMi0wOFQyMzozNTo0NS41NTRaIiwiZHVyYXRpb24iOjcyMDAsInN0b3JhYmxlIjpmYWxzZSwiZGVmYXVsdFVzYWdlUnVsZXMiOnsiZGlnaXRhbE9ubHkiOmZhbHNlLCJoZGNwIjpmYWxzZSwidW5wcm90ZWN0ZWREaWdpdGFsT3V0cHV0Ijp0cnVlfX1dfQ.yI9oZYF932DdDCAjOJpyduqd8fATQQ_LQTT3oYLH8S4"},
"licensePayloadKey":"license",
"licenseValidity":1638986745554,
"method":"POST","
 payload":{"challenge":"EXO_PAYLOAD"},
"persistable":false,
"url":https://air9q2dn.anycast.nagra.com/AIR9Q2DN/wvls/contentlicenseservice/v1/licenses},
*/
static MDRM_API_STATUS RetrivePayloadObjectOfDrmObject(SYSTEMUTIL_JSON_Item json_payload_object,PRV_REQUEST_NODE *req_resp_node,char *drm_info_val)
{
    PRV_FN_ENTRY(__FUNCTION__);
    MDRM_API_STATUS status = MDRM_API_STATUS_OK;
    SYSTEM_STATUS sys_status = NOT_OK;

    if(drm_info_val != NULL )
    {
        if (SYSTEMUTIL_JSON_Object_GetItem(json_payload_object, "drm_info") !=NULL)
        {
            /* For Lionsgate CP */
            PRV_DBG_INFO(("RetrivePayloadObjectOfDrmObject drm_info retrieved\n"));
            sys_status = SYSTEMUTIL_JSON_Object_ReplaceItem(json_payload_object,"drm_info",SYSTEMUTIL_JSON_Item_CreateString(drm_info_val,g_prv_sysutil_context));
            if(sys_status != SYSTEMUTIL_STATUS_OK)
            {
                PRV_DBG_ERROR(("Could not replace drm_info key to custom value "));
                status = MDRM_API_STATUS_NOT_OK;
            }
        }
        else if (SYSTEMUTIL_JSON_Object_GetItem(json_payload_object, "challenge") !=NULL)
        {
            /* For Ultra/EROS CP */
            PRV_DBG_INFO(("RetrivePayloadObjectOfDrmObject challenge retrieved\n"));
            sys_status = SYSTEMUTIL_JSON_Object_ReplaceItem(json_payload_object,"challenge",SYSTEMUTIL_JSON_Item_CreateString(drm_info_val,g_prv_sysutil_context));
            if(sys_status != SYSTEMUTIL_STATUS_OK)
            {
                PRV_DBG_ERROR(("Could not replace challenge key to custom value "));
                status = MDRM_API_STATUS_NOT_OK;
            }
        }
    }
    else
    {
         PRV_DBG_INFO(("Payload object doesnot have challenge object "));
    }

    if(status == MDRM_API_STATUS_OK)
    {
        //Now copy the final payload that will be sent in request this memory will be freed after request finishes
        req_resp_node->json_request_body = NULL;
        req_resp_node->json_request_body = SYSTEMUTIL_JSON_PrintUnformatted(json_payload_object,g_prv_sysutil_context);
        if(req_resp_node->json_request_body == NULL)
        {
            PRV_DBG_ERROR(("Could not get custom replaced payload from drm object "));
            status = MDRM_API_STATUS_NOT_OK;
        }
        else
        {
            PRV_DBG_INFO(("Final custom payload is %s", req_resp_node->json_request_body));
        }
    }
    PRV_FN_EXIT(status);
    return( status );
}
