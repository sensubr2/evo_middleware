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
*  Task/Module Name  : UPM(User Profile Manager)
*  File Name         : upmc_http.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
/*Includes*/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apiprov.h"
#include "xtvtypes.h"
#include "device.h"
#include "apisvm.h"
#include "apicagen.h"
#include "netutils.h"
#include "memman.h"
#include "systemutil_ctx.h"
#include "systemutil_dlist.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "cmdc_api_common.h"
#include "http_api.h"
#include "http_api_async.h"
#include "dupm_api.h"
#include "dupm_task.h"
#include "dupm_int.h"
#include "dupmc_int.h"
#include "dupmc_http.h"
/*For Debug*/
#include "coredbg.h"
#include "apixdbg.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

/*Defines*/
#define DUPMC_HTTP_REQUEST_URL_MAX_LEN       (1024)
#define DUPMC_XML_RESPONSE_FORMAT_STR        "xml"
#define DUPMC_JSON_RESPONSE_FORMAT_STR       "json"
#define DUPMC_DESIRED_RESPONSE_FORMAT        DUPMC_JSON_RESPONSE_FORMAT_STR
#define DUPMC_MAX_PROTOCOL_LENGTH            (6)
#define DUPMC_MAX_SCHEMA_SEPERATOR_LENGTH    (3)

typedef enum
{
    DUPMC_GET_PROVISION_INFO,
    DUPMC_GET_SUBSCRIPTION_INFO,
    DUPMC_GET_HOUSEHOLD_ID
}DUPMC_HTTP_REQUEST;

typedef struct
{
    uint8_t *upm_server_address;
    uint32_t device_id;
}DUPM_PROV_INFO_URL_DATA;

typedef struct
{
    uint8_t *upm_server_address;
    uint8_t householdId[DUPM_MAX_HOUSEHOLD_ID_LEN];
}DUPM_SUBS_INFO_URL_DATA;

typedef enum
{
    DUPM_HTTP_HEADER_SOURCE_TYPE,
    DUPM_HTTP_HEADER_SOURCE_ID,
    DUPM_HTTP_HEADER_ACCEPT,
    DUPM_HTTP_HEADER_NDS_USER_ID,
    DUPM_HTTP_HEADER_INVALID,
    DUPM_HTTP_HEADER_MAX = DUPM_HTTP_HEADER_INVALID
}DUPM_HTTP_HEADER_TYPE;

/*Enums*/
typedef enum
{
    HTTP_INIT_LEVEL_NONE,
    HTTP_INIT_LEVEL_API,
    HTTP_INIT_LEVEL_ASYNC_API
}HTTP_INIT_LEVEL;

typedef struct
{
    HTTP_API_Option_t http_option;
    void *option_value;
}HTTP_OPTION_VALUES;

/*Externs*/
extern SYSTEMUTIL_CTX_Context f_dupm_sysutil_context;
extern DUPM_API_UPM_SERVER_INFO f_upm_server_address_info;

SYSTEMUTIL_DLIST_List_t f_http_response_list;

/*Static defines*/
static HTTP_API_ASYNC_Handle_t *http_async_queue_hdl;
static uint32_t http_max_parralel_requests;

/*This array values are defined in order with the enum 'DUPM_HTTP_HEADER_TYPE' for faster access*/
static char *f_dupm_http_headers[DUPM_HTTP_HEADER_MAX] =
{
    "Source-Type:CPE",
    "Source-ID:CPE",
    "Accept:application/"DUPMC_DESIRED_RESPONSE_FORMAT,
    "NDS-User-Id:"
};
static UBYTE request_url[DUPMC_HTTP_REQUEST_URL_MAX_LEN];

SYSTEM_STATUS DUPM_InitialiseHTTP()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS http_status;
    HTTP_INIT_LEVEL http_init_level = HTTP_INIT_LEVEL_NONE;

    /*Initialize HTTP for sync transfers*/
    http_status = HTTP_API_Init();
    if(http_status == HTTP_API_E_OK)
    {
        http_init_level = HTTP_INIT_LEVEL_API;
        /*Initialize HTTP for async transfer*/
        http_status = HTTP_API_ASYNC_Init();
        if(http_status == HTTP_API_E_OK)
        {
            http_init_level = HTTP_INIT_LEVEL_ASYNC_API;
            http_async_queue_hdl = HTTP_API_ASYNC_CreateQueue(HTTP_API_ASYNC_THR_PRIORITY_DEFAULT,&http_max_parralel_requests);
            status = (http_async_queue_hdl != NULL)?SYSTEM_STATUS_OK:SYSTEM_STATUS_NOT_OK;
        }
    }

    if(status == SYSTEM_STATUS_NOT_OK)
    {
        switch(http_init_level)
        {
            case HTTP_INIT_LEVEL_ASYNC_API:
                HTTP_API_ASYNC_Term();
                /*lint -fallthrough */
            case HTTP_INIT_LEVEL_API:
                HTTP_API_Term();
                /*lint -fallthrough */
            default:
                break;
        }
    }

    DUPM_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"DUPM_InitialiseHTTP","Init status: %X, init level: %d",status,http_init_level));
    return status;
}


static int32_t ResponseListCompareHttpSessionHdl(const void *node, const void * value)
{
    int32_t returnVal = 1;
    DUPMC_HTTP_RESPONSE_NODE *lHttpResponseNode      = NULL;
    HTTP_API_Handle_t       *lHttpSessionHdl    = NULL;

    lHttpResponseNode = (DUPMC_HTTP_RESPONSE_NODE *)node;
    lHttpSessionHdl = (HTTP_API_Handle_t *)value;

    if(lHttpResponseNode->httpSessionHdl == lHttpSessionHdl)
    {
        returnVal = 0;
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ResponseListCompareHttpSessionHdl",
                  "HttpSessionHdls not matching: nodeHttpHdl = 0x%x, lHttpSessionHdl = 0x%x",
                  lHttpResponseNode->httpSessionHdl, lHttpSessionHdl));
    }
    return returnVal;
}

/* Find all chunk nodes, free their buffers and remove the nodes. Destroy the chunk data Link List */
static STATUS ResetHttpResponseNode(DUPMC_HTTP_RESPONSE_NODE *lResponseNode)
{
    STATUS status = NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeCurrent = NULL;
    DUPMC_HTTP_RESPONSE_CHUNK *lResponseChunk = NULL;
    uint32_t lnodeCount = 0U;

    SYSTEMUTIL_DLIST_Count(lResponseNode->chunkList, &lnodeCount);

    /* Start removing the nodes from the first */
    while((lnodeCount > 0U) && (SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_RemoveFirst(lResponseNode->chunkList, &lRespChunkNodeCurrent)))
    {
        /* Get the chunk node pointer from the removed node */
        if((NULL == lRespChunkNodeCurrent)
           ||(NULL == (lResponseChunk=(DUPMC_HTTP_RESPONSE_CHUNK *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent))))
        {
            status = OK;
            break;
        }

        /** We would have already freed this buffer in AggregateResponseBuffer().
         * But as safe check, if not freed earlier trying to free the buffer here.
         */
        if(NULL != lResponseChunk->responseBuffer)
        {
            DUPMC_FREE(lResponseChunk->responseBuffer);
        }

        DUPMC_FREE(lResponseChunk);

        (void)SYSTEMUTIL_DLIST_NodeDestroy(lRespChunkNodeCurrent);
        lRespChunkNodeCurrent = NULL;
        lnodeCount--;
    }
    return status;
}

static void DestroyAndRemoveResponseNode(SYSTEMUTIL_DLIST_ListNode_t response_node)
{
    DUPMC_HTTP_RESPONSE_NODE *lHttpResponseNode = NULL;

    lHttpResponseNode = SYSTEMUTIL_DLIST_NodeGet(response_node);
    if(lHttpResponseNode != NULL)
    {
        /*Destroy the Chunklist*/
        SYSTEMUTIL_DLIST_Destroy(lHttpResponseNode->chunkList);

        /*Destroy the request node*/
        DUPMC_FREE(lHttpResponseNode);
    }

    SYSTEMUTIL_DLIST_Remove(f_http_response_list,response_node);
    /*Destroy the created request node*/
    SYSTEMUTIL_DLIST_NodeDestroy(response_node);
}

STATUS DUPMC_HTTPDataReceived(PL_DUPM_TASK_MSG *msg)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t lRespNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t lChunkNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    bool listFull = true;
    DUPMC_HTTP_RESPONSE *httpResponse = (DUPMC_HTTP_RESPONSE *)msg->payload;
    DUPMC_HTTP_RESPONSE_NODE *lHttpResponseNode = NULL;
    DUPMC_HTTP_RESPONSE_CHUNK *lHttpResponseChunk = NULL;

    /* If the node with "httpResponse->httpSessionHdl" already exists, append the response buffer */
    lRespNode = SYSTEMUTIL_DLIST_Find(f_http_response_list,httpResponse->http_session_hdl, ResponseListCompareHttpSessionHdl);
    if(lRespNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HTTPDataReceived","HTTP Response node matched. Session Handle: %#X",
                                                                            httpResponse->http_session_hdl));
        /* first get the response node */
        lHttpResponseNode = (DUPMC_HTTP_RESPONSE_NODE *)SYSTEMUTIL_DLIST_NodeGet(lRespNode);
        if(lHttpResponseNode != NULL)
        {
            /* check if the chunked link list is full */
            sys_status = SYSTEMUTIL_DLIST_IsFull(lHttpResponseNode->chunkList, &listFull);
            if(SYSTEM_STATUS_IS_OK(sys_status)&&(listFull == false))
            {
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HTTPDataReceived","HTTP Response node chunk list is not full"));
                lHttpResponseChunk = (DUPMC_HTTP_RESPONSE_CHUNK *)DUPMC_MALLOC(sizeof(DUPMC_HTTP_RESPONSE_CHUNK));
                if(lHttpResponseChunk == NULL)
                {
                    ResetHttpResponseNode(lHttpResponseNode);
                }
            }
        }

        if((lHttpResponseChunk != NULL)&&(lHttpResponseNode != NULL))
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HTTPDataReceived","HTTP Response buffer size:%u, pointer: %#X",
                                                                                httpResponse->buffer_size,httpResponse->response_buffer));
            lHttpResponseChunk->bufferSize = httpResponse->buffer_size;
            lHttpResponseChunk->responseBuffer = httpResponse->response_buffer;

            sys_status = SYSTEMUTIL_DLIST_NodeCreate(&lChunkNode,f_dupm_sysutil_context,lHttpResponseChunk);
            if(SYSTEM_STATUS_IS_OK(sys_status))
            {
                sys_status = SYSTEMUTIL_DLIST_Append(lHttpResponseNode->chunkList,lChunkNode);
                if(!SYSTEM_STATUS_IS_OK(sys_status))
                {
                    SYSTEMUTIL_DLIST_NodeDestroy(lChunkNode);
                }
                else
                {
                    status = OK;
                    lHttpResponseNode->totalResponseSize += lHttpResponseChunk->bufferSize;
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HTTPDataReceived","HTTP Response added to chunk list. Total Response size %u",
                                                                                        lHttpResponseNode->totalResponseSize));
                }
            }

            if(!SYSTEM_STATUS_IS_OK(sys_status))
            {
                DUPMC_FREE(lHttpResponseChunk);
            }
        }
        else
        {
            DUPMC_FREE(httpResponse->response_buffer);
            DestroyAndRemoveResponseNode(lRespNode);
        }
    }
    else
    {
        /*Response node not found in the response list, so delete the message payload buffer*/
        DUPMC_FREE(httpResponse->response_buffer);
    }

    /*Free the payload memory*/
    DUPMC_FREE(msg->payload);

    return status;
}

/*This function is common for URL creation of all the properties*/
static STATUS DUPMC_FormRequestURL(DUPMC_HTTP_REQUEST request_type,void *url_form_data)
{
    STATUS status = NOT_OK;
    uint32_t url_len = DUPMC_HTTP_REQUEST_URL_MAX_LEN;
    UBYTE *url = request_url;
    UBYTE *server_ip = NULL;
    UBYTE protocol[DUPMC_MAX_PROTOCOL_LENGTH] = "http";

    switch(request_type)
    {
        case DUPMC_GET_PROVISION_INFO:
        {
            url_len = snprintf((char *)url,DUPMC_HTTP_REQUEST_URL_MAX_LEN,"%shouseholds/provisioningData?deviceId=%u",
                                     ((DUPM_PROV_INFO_URL_DATA *)url_form_data)->upm_server_address,
                                     ((DUPM_PROV_INFO_URL_DATA *)url_form_data)->device_id);
        }
        break;

        case DUPMC_GET_HOUSEHOLD_ID:
        {
            /* skip protocol */
            server_ip = strstr(((DUPM_PROV_INFO_URL_DATA *)url_form_data)->upm_server_address,"://");
            if (NULL != server_ip)
            {
                server_ip += DUPMC_MAX_SCHEMA_SEPERATOR_LENGTH;
            }

            /* replace clear shema with encrypted schema */
            if((DUPM_GetSSLVersion() != DUPM_SSL_VERSION_INVALID))
            {
                strcpy_s(protocol, DUPMC_MAX_PROTOCOL_LENGTH, "https", DUPMC_MAX_PROTOCOL_LENGTH);
            }

            url_len = snprintf((char *)url, DUPMC_HTTP_REQUEST_URL_MAX_LEN,
                                "%s://%sdevices/%u/householdId",
                                protocol,
                                (server_ip != NULL)?(server_ip):((DUPM_PROV_INFO_URL_DATA *)url_form_data)->upm_server_address,
                                ((DUPM_PROV_INFO_URL_DATA *)url_form_data)->device_id);
        }
        break;

        case DUPMC_GET_SUBSCRIPTION_INFO:
        {
            url_len = snprintf((char *)url,DUPMC_HTTP_REQUEST_URL_MAX_LEN,"%shouseholds/%s/enabledServices",
                                     ((DUPM_SUBS_INFO_URL_DATA *)url_form_data)->upm_server_address,
                                     ((DUPM_SUBS_INFO_URL_DATA *)url_form_data)->householdId);
        }
        break;

        default:
            break;
    }

    if(url_len < DUPMC_HTTP_REQUEST_URL_MAX_LEN)
    {
        status = OK;
    }

    return status;
}

BOOLEAN DUPMC_IsValidSecurityMode(ULONG mode)
{
    return ( (mode > HTTP_API_SECURITY_MODE_NONE && mode < HTTP_API_SECURITY_MODE_LAST) ? TRUE : FALSE);
}

STATUS DUPMC_CreateProvRequestURL()
{
    GCA_STATUS gca_status;
    CA_STB_IDENTITY_INFO identity;
    DUPM_PROV_INFO_URL_DATA prov_url_data;
    STATUS status = NOT_OK;

    /*Enquire for the STB device ID, which is the serial no of the STB*/
    gca_status = APICAGetSTBIdentity(&identity);

    if(gca_status == GCA_OK)
    {
        prov_url_data.upm_server_address = f_upm_server_address_info.server_address;
        prov_url_data.device_id          = identity.chip_id;

        if (DUPM_GetProvInfoVersion() == DUPM_PROV_INFO_VER_V2)
        {
            /*Form the URL for requesting HouseHold ID as provisioning info from server*/
            status = DUPMC_FormRequestURL(DUPMC_GET_HOUSEHOLD_ID,&prov_url_data);
        }
        else
        {
            /*Form the URL for requesting provisioning info from server*/
            status = DUPMC_FormRequestURL(DUPMC_GET_PROVISION_INFO,&prov_url_data);
        }
    }

    return status;
}

STATUS DUPMC_CreateGetEnabledServicesURL()
{
    DUPM_SUBS_INFO_URL_DATA subsc_url_data;
    STATUS status = NOT_OK;

    subsc_url_data.upm_server_address = f_upm_server_address_info.server_address;
    status = DUPM_GetProvisioningIDs(DUPM_HOUSEHOLD_ID,subsc_url_data.householdId,sizeof(subsc_url_data.householdId));

    if(status == OK)
    {
        /*Form the URL for requesting provisioning info to server*/
        status = DUPMC_FormRequestURL(DUPMC_GET_SUBSCRIPTION_INFO,&subsc_url_data);
    }

    return status;
}

static void CreateDefultHeaderList(HTTP_API_Slist_t **header_list,DUPM_API_PROPERTY prop)
{
    UBYTE header_idx = 0;
    DUPM_HTTP_HEADER_TYPE header_ind_list[] =  {
                                                   DUPM_HTTP_HEADER_SOURCE_TYPE,DUPM_HTTP_HEADER_SOURCE_ID,DUPM_HTTP_HEADER_ACCEPT,
                                                   DUPM_HTTP_HEADER_NDS_USER_ID,DUPM_HTTP_HEADER_INVALID
                                               };
    switch(prop)
    {
        case DUPM_API_PROPERTY_PROVISIONING_INFO:
        {
            while(header_ind_list[header_idx] != DUPM_HTTP_HEADER_INVALID)
            {
                *header_list = HTTP_API_SlistAppend(*header_list,f_dupm_http_headers[header_ind_list[header_idx]]);
                header_idx++;
            }
        }
        break;
        default:
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CreateDefultHeaderList","Headers can't be added for this prop type"));
        break;
    }
}

static void CreateHeaderListForProvInfo(HTTP_API_Slist_t **header_list,DUPM_API_PROPERTY prop)
{
    UBYTE header_idx = 0;
    static char *prov_info_http_headers[DUPM_HTTP_HEADER_MAX] = {   "Source-Type:CPE",
                                                                    "Source-ID:CPE",
                                                                    "Accept:text/plain"
                                                                };
    DUPM_HTTP_HEADER_TYPE header_ind_list[] =  {
                                                    DUPM_HTTP_HEADER_SOURCE_TYPE,DUPM_HTTP_HEADER_SOURCE_ID,DUPM_HTTP_HEADER_ACCEPT,
                                                    DUPM_HTTP_HEADER_INVALID
                                               };
    switch(prop)
    {
        case DUPM_API_PROPERTY_PROVISIONING_INFO:
        {
            while(header_ind_list[header_idx] != DUPM_HTTP_HEADER_INVALID)
            {
                *header_list = HTTP_API_SlistAppend(*header_list,prov_info_http_headers[header_ind_list[header_idx]]);
                header_idx++;
            }
        }
        break;
        default:
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CreateHeaderListForProvInfo","Headers can't be added for this prop type"));
        break;
    }
}

static void CreateHostHeaders(HTTP_API_Slist_t **header_list,DUPM_API_PROPERTY prop)
{
    static UBYTE host_header[HOST_HEADER_PREFIX_LEN + DUPM_MAX_HOST_HEADER_LENGTH] = {0};
    UBYTE *host_header_val = NULL;

    /* Get host header from cfg file */
    host_header_val = DUPM_GetHostHeader();

    if (host_header_val[0] != '\0')
    {
        snprintf(host_header, (HOST_HEADER_PREFIX_LEN+DUPM_MAX_HOST_HEADER_LENGTH-1), HOST_HEADER_PREFIX"%s", host_header_val);
        switch(prop)
        {
            case DUPM_API_PROPERTY_PROVISIONING_INFO:
            {
                *header_list = HTTP_API_SlistAppend(*header_list,host_header);
            }
            break;
            default:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CreateHostHeaders","Headers can't be added for this prop type"));
            break;
        }
    }
}
static SYSTEM_STATUS AddSslSpecificHeaders(HTTP_API_Handle_t *session_handle)
{
    SYSTEM_STATUS sys_status = HTTP_API_E_OK;
    HTTP_OPTION_VALUES ssl_options[] =
    {
        {HTTP_API_OPT_SSLVERSION,(void *)DUPM_GetSSLVersion()},
        {HTTP_API_OPT_CAINFO, DUPM_GetSSLCertPath()},
        {HTTP_API_OPT_SSL_CIPHER_LIST, DUPM_GetSSLCipherList()},
        {HTTP_API_OPT_SSL_VERIFYHOST, (void *)2},
        {HTTP_API_OPT_SSL_VERIFYPEER, (void *)1}
    };
    UBYTE option_idx = 0;
    UBYTE number_of_options = 0;

    number_of_options = sizeof(ssl_options)/sizeof(HTTP_OPTION_VALUES);
    for(option_idx = 0;option_idx < number_of_options;option_idx++)
    {
        if((ssl_options[option_idx].http_option == HTTP_API_OPT_SSL_CIPHER_LIST) &&
           (((UBYTE *)(ssl_options[option_idx].option_value))[0] == '\0'))
        {
            continue;
        }
        sys_status |= HTTP_API_Setopt(session_handle,
                                      ssl_options[option_idx].http_option,
                                      ssl_options[option_idx].option_value);
    }

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AddSslSpecificHeaders","SSLSpecificHeaders headers set: sys_status[0x%X]",sys_status));

    return sys_status;
}

static size_t DUPM_HttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    size_t bytes  = 0U;
    DUPMC_HTTP_RESPONSE *http_response = NULL;
    uint8_t *http_response_buffer = NULL;
    DUPM_API_STATUS status = DUPM_API_STATUS_NOT_OK;
    PL_DUPM_TASK_MSG msg;

    bytes = size * nitems;
    if((bytes > 0)&&(buffer != NULL))
    {
        http_response_buffer = DUPMC_MALLOC(bytes);
        http_response = DUPMC_MALLOC(sizeof(DUPMC_HTTP_RESPONSE));
        if((http_response_buffer != NULL)&&(http_response != NULL))
        {
            /*Copy the data received from the passed buffer*/
            memcpy(http_response_buffer,buffer,bytes);

            http_response->http_session_hdl = (HTTP_API_Handle_t *)outstream;
            http_response->response_buffer = http_response_buffer;
            http_response->buffer_size = (uint32_t)bytes;

            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_HttpWriteCB","HTTP Response buffer size:%u, pointer: %#X",
                                                                                http_response->buffer_size,http_response_buffer));
            status = DUPM_API_STATUS_OK;
        }
        else
        {
            if(http_response_buffer != NULL)
            {
                DUPMC_FREE(http_response_buffer);
            }
            if(http_response != NULL)
            {
                DUPMC_FREE(http_response);
            }
            bytes = 0;
        }
    }

    if(status == DUPM_API_STATUS_OK)
    {
        msg.event = DUPM_EV_HTTP_WRITE_CB;
        msg.payload = http_response;
        DUPM_PostEvent(&msg);
    }
    return bytes;
}


static void DUPMC_HttpAsyncNotificationCB(HTTP_API_Handle_t *sessionHandle,
                                          HTTP_API_ASYNC_Event_t event,
                                          SYSTEM_STATUS status,
                                          void *userData)
{
    PL_DUPM_TASK_MSG msg;
    DUPMC_HTTP_ASYNC_RESPONSE *async_response = NULL;

    msg.payload = DUPMC_MALLOC(sizeof(DUPMC_HTTP_ASYNC_RESPONSE));

    if(msg.payload != NULL)
    {
        async_response = (DUPMC_HTTP_ASYNC_RESPONSE *)msg.payload;

        async_response->httpSessionHdl = sessionHandle;
        async_response->event = event;
        async_response->status = status;
        async_response->request_handle = (DUPM_API_HANDLE)userData;
        msg.event = DUPM_EV_HTTP_ASYNC_RESP_CB;
        DUPM_PostEvent(&msg);
    }
}

static STATUS AggregateResponseBuffer(DUPMC_HTTP_RESPONSE_NODE *response_node_data, uint8_t **responseBuffer)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status;
    SYSTEMUTIL_DLIST_Count_t node_idx = 0U;
    SYSTEMUTIL_DLIST_Count_t lNumNodes = 0U;
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeCurrent = NULL;
    DUPMC_HTTP_RESPONSE_CHUNK *lResponseChunk = NULL;
    uint32_t lOffset = 0U;

    sys_status = SYSTEMUTIL_DLIST_Count(response_node_data->chunkList, &lNumNodes);
    if(!SYSTEM_STATUS_IS_OK(sys_status) && (lNumNodes == 0))
    {
        /*No data in response nodes*/
        return status;
    }

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AggregateResponseBuffer","Total chunk count: %d",lNumNodes));

    /*Allocate memory for response buffer*/
    *responseBuffer = (uint8_t *)DUPMC_MALLOC(response_node_data->totalResponseSize + 1U);
    if(*responseBuffer == NULL)
    {
        return status;
    }

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AggregateResponseBuffer","Response buffer allocated, Pointer: %#X",*responseBuffer));

    lRespChunkNodeCurrent = SYSTEMUTIL_DLIST_First(response_node_data->chunkList);

    for(;(node_idx < lNumNodes)&&(lRespChunkNodeCurrent != NULL); node_idx++)
    {
        lResponseChunk = (DUPMC_HTTP_RESPONSE_CHUNK *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent);
        if(lResponseChunk != NULL)
        {
            memcpy(&((*responseBuffer)[lOffset]),lResponseChunk->responseBuffer,lResponseChunk->bufferSize);
            DUPMC_FREE(lResponseChunk->responseBuffer);
            lResponseChunk->responseBuffer = NULL;
            lOffset += lResponseChunk->bufferSize;
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AggregateResponseBuffer","Copied chunk %d to buffer. Write offset: %u",node_idx,lOffset));
        }
        lRespChunkNodeCurrent = SYSTEMUTIL_DLIST_Next(response_node_data->chunkList,lRespChunkNodeCurrent);
    }

    if(lOffset != response_node_data->totalResponseSize)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AggregateResponseBuffer","Entire response is not copied to response buffer"));
        DUPMC_FREE(*responseBuffer);
        *responseBuffer = NULL;
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"AggregateResponseBuffer","Entire response is copied to response buffer"));
        /* We've copied the exact number of bytes, add a null at the end */
        (*responseBuffer)[lOffset] = 0;
        status = OK;
    }
    return status;
}

STATUS DUPMC_HTTPAsyncCallback(PL_DUPM_TASK_MSG *msg)
{
    STATUS status = OK;
    DUPMC_HTTP_ASYNC_RESPONSE *http_async_response = NULL;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    DUPMC_HTTP_RESPONSE_NODE *response_node_data = NULL;
    uint8_t *buffer = NULL;
    uint32_t http_code = 0U;

    http_async_response = (DUPMC_HTTP_ASYNC_RESPONSE *)msg->payload;

    node = SYSTEMUTIL_DLIST_Find(f_http_response_list,http_async_response->httpSessionHdl,ResponseListCompareHttpSessionHdl);
    if(node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HTTPAsyncCallback","Found the response node in the response list. Session handle: %#X",
                                                                             http_async_response->httpSessionHdl));
        response_node_data = (DUPMC_HTTP_RESPONSE_NODE *)SYSTEMUTIL_DLIST_NodeGet(node);
        if(response_node_data != NULL)
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HTTPAsyncCallback","Async Response event: %d",http_async_response->event));

            switch(http_async_response->event)
            {
                case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
                    HTTP_API_GetInfo(response_node_data->httpSessionHdl, HTTP_API_INFO_RESPONSE_CODE, &http_code);
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HTTPAsyncCallback","HTTP Response Code: %d",http_code));

                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HTTPAsyncCallback","Total Response Size: %d",response_node_data->totalResponseSize));

                    if(response_node_data->totalResponseSize != 0)
                    {
                        status = AggregateResponseBuffer(response_node_data,&buffer);
                        if(status == OK)
                        {
                            HandleDUPMResponse( response_node_data->property,http_async_response->request_handle,
                                                buffer, http_code, http_async_response->status );
                            DUPMC_FREE(buffer);
                        }
                    }
                    else
                    {
                        /* Http response w/o message payload - that is , only http header */
                        HandleDUPMResponse( response_node_data->property, http_async_response->request_handle,
                                            buffer, http_code, http_async_response->status );
                    }

                    break;
                case HTTP_API_ASYNC_EVENT_ERROR:
                    status = HandleDUPMResponse(response_node_data->property,http_async_response->request_handle,
                                                 buffer, http_code, http_async_response->status );
                    break;
                default:
                    break;
            }

            /*Destroy the HTTP session*/
            HTTP_API_SessionDestroy(response_node_data->httpSessionHdl);
            ResetHttpResponseNode(response_node_data);
        }
        DestroyAndRemoveResponseNode(node);
    }

    DUPMC_FREE(msg->payload);

    return status;
}

static STATUS DUPM_SendRequestToHttp(HTTP_API_Handle_t *httpSessionHdl,HTTP_API_Slist_t *header_list,
                                     DUPM_HTTP_REQUEST_METHOD requestMethod,DUPM_API_HANDLE request_handle)
{
    STATUS status = NOT_OK;
    UBYTE option_idx = 0;
    UBYTE number_of_options = 0;
    SYSTEM_STATUS sys_status = HTTP_API_E_OK;
    HTTP_OPTION_VALUES post_options[] = {{HTTP_API_OPT_POST,(void *)1},{HTTP_API_OPT_POSTFIELDS,NULL},{HTTP_API_OPT_POSTFIELDSIZE,(void *)0}};
    HTTP_OPTION_VALUES generic_options[] =
    {
        {HTTP_API_OPT_URL,request_url},{HTTP_API_OPT_HTTP_VERSION,(void *)HTTP_API_VERSION_1_1},
        {HTTP_API_OPT_TIMEOUT,(void *)(ULONG)f_upm_server_address_info.timeout},{HTTP_API_OPT_WRITEFUNCTION,DUPM_HttpWriteCB},
        {HTTP_API_OPT_WRITEDATA,httpSessionHdl}
#ifdef ENABLE_DUPMC
        ,
        {HTTP_API_OPT_SECURITY_MODE, (void *)DUPM_GetSecurityMode()}
#endif
    };

    if(requestMethod == DUPM_HTTP_REQUEST_METHOD_POST)
    {
        number_of_options = sizeof(post_options)/sizeof(HTTP_OPTION_VALUES);
        for(;option_idx < number_of_options;option_idx++)
        {
            sys_status |= HTTP_API_Setopt(httpSessionHdl,post_options[option_idx].http_option,post_options[option_idx].option_value);
        }
    }
    if(header_list != NULL)
    {
        sys_status |= HTTP_API_Setopt(httpSessionHdl,HTTP_API_OPT_HTTPHEADER,header_list);
    }

    if(sys_status == HTTP_API_E_OK)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SendRequestToHttp","POST headers set"));
        number_of_options = sizeof(generic_options)/sizeof(HTTP_OPTION_VALUES);
        for(option_idx = 0;option_idx < number_of_options;option_idx++)
        {
            sys_status |= HTTP_API_Setopt(httpSessionHdl,generic_options[option_idx].http_option,generic_options[option_idx].option_value);
        }
    }

    if(sys_status == HTTP_API_E_OK)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SendRequestToHttp","Generic headers set"));
        sys_status = HTTP_API_ASYNC_Perform(http_async_queue_hdl,httpSessionHdl,DUPMC_HttpAsyncNotificationCB,(void *)request_handle);
    }
    if(sys_status == HTTP_API_E_OK)
    {
         DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SendRequestToHttp","Request sent successfully"));
         status = OK;
    }
    else
    {
         DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SendRequestToHttp","Sending request failed"));
    }

    return status;
}

static SYSTEMUTIL_DLIST_ListNode_t PrepareResponseNode(HTTP_API_Handle_t *session_handle,DUPM_API_PROPERTY prop)
{
    DUPMC_HTTP_RESPONSE_NODE *lHttpResponseNode = NULL;
    SYSTEMUTIL_DLIST_ListNode_t lnode = NULL;
    bool listFull = false;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    sys_status = SYSTEMUTIL_DLIST_IsFull(f_http_response_list, &listFull);
    if((SYSTEM_STATUS_IS_OK(sys_status)) && (listFull == false))
    {
        lHttpResponseNode = (DUPMC_HTTP_RESPONSE_NODE *)DUPMC_MALLOC(sizeof(DUPMC_HTTP_RESPONSE_NODE));
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PrepareResponseNode","HTTP response list is full"));
    }

    if(lHttpResponseNode != NULL)
    {
        sys_status = SYSTEMUTIL_DLIST_Create(&(lHttpResponseNode->chunkList),f_dupm_sysutil_context,SYSTEMUTIL_DLIST_COUNT_T_MAX);
        if(SYSTEM_STATUS_IS_OK(sys_status))
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PrepareResponseNode","Creating HTTP response node"));
            lHttpResponseNode->httpSessionHdl = session_handle;
            lHttpResponseNode->property = prop;
            lHttpResponseNode->totalResponseSize = 0U;

            sys_status = SYSTEMUTIL_DLIST_NodeCreate(&lnode,f_dupm_sysutil_context,lHttpResponseNode);
            if(SYSTEM_STATUS_IS_OK(sys_status))
            {
                sys_status = SYSTEMUTIL_DLIST_Append(f_http_response_list,lnode);
                if(!SYSTEM_STATUS_IS_OK(sys_status))
                {
                    SYSTEMUTIL_DLIST_NodeDestroy(lnode);
                    SYSTEMUTIL_DLIST_Destroy(lHttpResponseNode->chunkList);
                }
            }
            else
            {
                SYSTEMUTIL_DLIST_Destroy(lHttpResponseNode->chunkList);
            }
        }

        if(!SYSTEM_STATUS_IS_OK(sys_status))
        {
            DUPMC_FREE(lHttpResponseNode);
        }
    }

    if(!SYSTEM_STATUS_IS_OK(sys_status))
    {
        lnode = NULL;
    }

    return lnode;
}

static DUPM_HTTP_REQUEST_METHOD DUPM_GetHttpRequestMethod(DUPM_API_PROPERTY prop)
{
    DUPM_HTTP_REQUEST_METHOD req_method = DUPM_HTTP_REQUEST_METHOD_UNDEF;

    switch(prop)
    {
        case DUPM_API_PROPERTY_PROVISIONING_INFO:
        {
            if(DUPM_GetProvInfoVersion() == DUPM_PROV_INFO_VER_V2)
            {
                req_method = DUPM_HTTP_REQUEST_METHOD_GET;
            }
            else
            {
                req_method = DUPM_HTTP_REQUEST_METHOD_POST;
            }
        }
            break;
        default:
            break;
    }
    return req_method;
}

static STATUS FormRequestURL(DUPM_API_PROPERTY prop)
{
    STATUS status = NOT_OK;

    switch(prop)
    {
        case DUPM_API_PROPERTY_PROVISIONING_INFO:
            status = DUPMC_CreateProvRequestURL();
            break;
        default:
            break;
    }

    return status;
}

STATUS DUPMC_SendHTTPRequest(DUPM_API_PROPERTY prop,DUPM_API_HANDLE request_handle)
{
    STATUS status = NOT_OK;
    BOOLEAN bool_status = FALSE;
    HTTP_API_Handle_t *session_handle = NULL;
    DUPM_HTTP_REQUEST_METHOD req_method;
    HTTP_API_Slist_t *header_list = NULL;
    SYSTEMUTIL_DLIST_ListNode_t response_node = NULL;

    /*Check if the UPM server address is set*/
    bool_status = DUPMC_IsUPMServerAddressSet();
    if(bool_status == FALSE)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_SendHTTPRequest","DUPM server address is not set"));
        return status;
    }

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_SendHTTPRequest","DUPM server address is set"));

    /*Create a session handle for making this request. If this is not assigned then no request can
      be made break from making further requests*/
    session_handle = HTTP_API_SessionCreate();
    if(session_handle == NULL)
    {
        /*This request cannot be processed. We have to remove the request from the request node as well*/
        return status;
    }

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_SendHTTPRequest","HTTP session created, session handle: %#X",session_handle));

    status = FormRequestURL(prop);
    if (status == OK)
    {
      response_node = PrepareResponseNode(session_handle,prop);
    }
    if((status != OK)||(response_node == NULL))
    {
        HTTP_API_SessionDestroy(session_handle);
        status = NOT_OK;
        return status;
    }

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_SendHTTPRequest","Sending request to UPM, URL: %s",request_url));

    /*Get the HTTP method for requesting this property*/
    req_method = DUPM_GetHttpRequestMethod(prop);

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_SendHTTPRequest","req_method: %d",req_method));

    if (DUPM_GetProvInfoVersion() == DUPM_PROV_INFO_VER_V2)
    {
        /*Add prov info specific header required for requesting this property info*/
        CreateHeaderListForProvInfo(&header_list,prop);
    }
    else
    {
        /*Add default header required for requesting this property info*/
        CreateDefultHeaderList(&header_list,prop);
    }

    CreateHostHeaders(&header_list, prop);

    AddSslSpecificHeaders(session_handle);

    if(header_list != NULL)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_SendHTTPRequest","Header List for the URL is created"));
    }

    /*Send the HTTP request*/
    status = DUPM_SendRequestToHttp(session_handle,header_list,req_method,request_handle);
    if(status != OK)
    {
        HTTP_API_SessionDestroy(session_handle);
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_SendHTTPRequest","Send request failed. Remove the HTTP response node from list"));
        DestroyAndRemoveResponseNode(response_node);
    }
    return status;
}

