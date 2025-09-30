/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/


#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include <parser_api.h>
#include <http_api.h>
#include <http_api_async.h>
#include <diag_log.h>

#include "cmdc_api_pb.h"
#include "cmdc_response_pb_buffer.h"
#include "cmdc_internal.h"
#include "cmdc_parambag.h"
#include "cmdc_rcm.h"
#include "cmdc_stringtoval.h"
#include "cmdc_idman_pcm.h"
#include "cmdc_response_pb_helpers.h"
#include "cmdc_response_pb_storage.h"
#include "cmdc_response_pb.h"

/* Proptotypes */
CMDC_Response_Buffer_Manager_Head_t *CMDC_Get_Buff_Head(void);

static SYSTEM_STATUS Cmdc_ResponseMgr_AddResponse(CMDC_API_Object_Handle              responseHandle,
                                                  CMDC_API_Client_Handle              clientHdl,
                                                  CMDC_Response_Buffer_Manager_Head_t *pResponseBufferHead);
static SYSTEM_STATUS CMDC_Response_Check_Array_Elem(CMDC_Response_Data_t *pDataNode,void *pArrData, uint8_t *isBaseType);
static void CMDC_Response_Check_Dynamic_Object(CMDC_Response_Data_t *pDataNode, parserValueType_t *type);
static SYSTEM_STATUS CMDC_Response_Convert_To_Key_Value(CMDC_Response_Data_t *pDataNode, const void *pData);
static SYSTEM_STATUS CMDC_Response_PropertyBag_Update_Int(int32_t *pIvalue,uint32_t pPropId, CMDC_Response_Data_t *pDataNode);
static SYSTEM_STATUS CMDC_Response_Parse_Json_Single_Object_Heirarchy( const void *data,
                                                                       int32_t iBaseArray,
                                                                       CMDC_Response_Data_t *pDataNode,
                                                                       CMDC_Response_Json_Obj_Arr_Data_t **pObjArrData);
static SYSTEM_STATUS CMDC_Response_Json_Obj_Arr_Data_Update(CMDC_Response_Json_Obj_Arr_Data_t *pJsonObjArr, void *data);
static SYSTEM_STATUS CMDC_Response_Json_Obj_Arr_Data_Init(CMDC_Response_Json_Obj_Arr_Data_t **pJsonObjArr);
static SYSTEM_STATUS CMDC_Response_Update_Key(CMDC_Response_Data_t *pDataNode, uint8_t *key);
static SYSTEM_STATUS Cmdc_Response_Pb_Clone_PropertyList(CMDC_Response_Buffer_Manager_Head_t *pCloneBuffHead, CMDC_Response_Data_t *pSrcObj, CMDC_Response_Data_t *pDestObj);
static SYSTEM_STATUS Cmdc_ResponseMgr_Clone_Object_Int(CMDC_Response_Buffer_Manager_Head_t *pCloneBuffHead, CMDC_API_Object_Handle object_handle, CMDC_API_Object_Handle *cloned_object_handle, bool isNextArrElemValid);

static SYSTEM_STATUS Cmdc_HandleHTTPSuccessResponse(void *object,
                                                     CMDC_Request_Data_Instance *pReqDataInfo,
                                                     CMDC_API_Notify_Response_t *pNotifyResponse);

void initErrorResponse(CMDC_API_Error_Response_t *errorResponse);
SYSTEM_STATUS decode_Error_object(void *object, CMDC_API_Error_Response_t *errorResponse, SYSTEMLANG_ISO639 lang);
void decode_header(void *object, uint32_t *total);
#if 0 /*for CLONE_TEST*/
bool Cmdc_Response_pb_Compare_Objects(CMDC_API_Object_Handle object_handle, CMDC_API_Object_Handle cloned_object_handle);
bool Cmdc_Response_pb_Compare_Objects(CMDC_API_Object_Handle object_handle, CMDC_API_Object_Handle cloned_object_handle);
#endif

static SYSTEM_STATUS CMDC_Response_Check_Dynamic_Key_Value(uint32_t uiIndex, const uint8_t *key, const uint8_t *value, uint8_t **sKeyOrValue);


/* Macros */
#define CMDC_RM_MAX_RESPONSES                       255U
#define CMDC_RESPONSE_BASE_ARRAY                    1U  /*@brief the macro is used to tell it is base array  or not */
#define CMDC_RESPONSE_OBJLIST                       1U  /*@brief the macro is used to update Objlist  or not */
#define CMDC_RESPONSE_ARRLIST                       2U  /*@brief the macro is used to update Arrlist  or not */
#define CMDC_RESPONSE_ARR_OF_BASIC_TYPES            1U
#define CMDC_RESPONSE_ARR_OF_HETEROGENOUS_TYPE      0U
#define CMDC_RESPONSE_DEFAULT_PROPERTIES                   15U
#define CMDC_RESPONSE_MD_INTERNAL_STATUS_ERROR             1U
#define CMDC_RESPONSE_MD_INTERNAL_STATUS_OK                0U


/* externs */
extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;
extern SYSTEMUTIL_CTX_Context cmdcSysUtilCtx;

/* static variables */
CMDC_Response_Buffer_Manager_Head_t *pBuffHead = NULL;


static SYSTEMUTIL_DLIST_List_t f_responsemgr_responseList = NULL;
static uint32_t                f_numOfResponses = 0U;




/*!
 * @brief Returns the static Buffer head required in many calls.
 * The reason it is put in fuction is -
 * later if we need to support multiple threads handling response then this function will be updated.
 *
 * @param[in]
 * void
 *
 * @retval CMDC_Response_Buffer_Manager_Head_t is retunred,
 *
 */
CMDC_Response_Buffer_Manager_Head_t *CMDC_Get_Buff_Head(void)
{
    return pBuffHead;
}


/*!
 * @brief
 *  This is responsible for paring the JSON object and populating CMDC C datastructure.
 *
 * @param[in]
 * pReqDataInfo - request node information is passed
 * buffer       - JSON buffer received from HTTP callback.
 * pNotifyResponse[o/p] - To be filled by the response module , with response handle , status ... Which
 *                         will be send back to clients.
 *
 * @retval CMDC_API_STATUS_OK                   if decoding of JSON object is success.
 * @retval CMDC_API_STATUS_FAILED               if decoding of JSON object failed.
 * @retval CMDC_API_STATUS_PARSER_ERROR         if JSON parsing is failed.
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in CMDC memory pool
 */

static SYSTEM_STATUS Cmdc_HandleHTTPSuccessResponse(void *object,
                                                     CMDC_Request_Data_Instance *pReqDataInfo,
                                                     CMDC_API_Notify_Response_t *pNotifyResponse)
{

    char *pTempStr = "root";
    SYSTEM_STATUS  lStatus = CMDC_API_STATUS_FAILED;
    void *resp_object = NULL;
    CMDC_Response_Data_t *pTopLevelDataNode = NULL;
    CMDC_IDMAN_SchemaElement_t tSchemaElement = {0U, NULL};
    CMDC_IDMAN_SchemaObj_t *pObj = NULL;

   /* Todo : Better handling of the memory: by having a module or config file or PCM (Can go to granularity of what is set)
    which will inform the Response module know the approximzate size of memory to allocate depending on the use case .*/
    CMDC_Response_Buffer_Manager_Response_Size_t pRespBufferSize[3] =
    {
        {CMDC_STORAGE_TYPE_SYSTEM_STRING, 500U},
        {CMDC_STORAGE_TYPE_SYSTEM_LOCATOR, 500U},
        {CMDC_STORAGE_TYPE_OTHERS, 500U}
    };

    CMDC_FN_ENTRY("Cmdc_HandleHTTPSuccessResponse");

    pReqDataInfo = pReqDataInfo; /* MISRA */

    do
    {

        if(NULL == object)
        {
            lStatus = CMDC_API_STATUS_PARSER_ERROR;
            break;
        }

        decode_header(object, &pNotifyResponse->total);

        /* Creating the buffer */
        lStatus = CMDC_Response_Buffer_Manager_Create_Response_Buffers((uint16_t)3U, pRespBufferSize, &pBuffHead);
        if( CMDC_API_STATUS_OK != lStatus )
        {
            CMDC_LOG_ERROR(("CMDC_Response_Buffer_Manager_Create_Response_Buffers Failde lStatus - 0x%x",lStatus));
            break;
        }

        /* Allocate the init/root node */
        pTopLevelDataNode = CMDC_Response_Data_Allocate_Init_Node();
        if( NULL == pTopLevelDataNode)
        {
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            CMDC_LOG_ERROR(("CMDC_Response_Data_Allocate_Init_Node Failed lStatus - 0x%x",lStatus));
            break;
        }


        lStatus = CMDC_IDM_GetRespObjSchemaByRetType(pReqDataInfo,&(tSchemaElement) );
        /* if this fails, pTempStr has already been inited to "root" */
        if( (CMDC_API_STATUS_OK == lStatus) && (CMDC_IDM_ELEMENT_TYPE_OBJECT == tSchemaElement.uiType) )
        {
            pObj = (CMDC_IDMAN_SchemaObj_t *)tSchemaElement.pElement;
            pTopLevelDataNode->actualObjId = pObj->uiObjId;
            pTempStr = pObj->pObjName;
        }

        lStatus = CMDC_Response_Update_Key(pTopLevelDataNode, (uint8_t *)pTempStr);
        if(CMDC_API_STATUS_OK != lStatus)
        {
            /* Free the init node */
            CMDC_FREE(pTopLevelDataNode);
            pTopLevelDataNode = NULL;
            CMDC_LOG_ERROR(("CMDC_Response_Update_Key Failed lStatus - 0x%x",lStatus));
            break;
        }

        /* Update the response pb helper with the request data info for this request */
        Cmdc_RespPbHelper_SetReqInfo(pReqDataInfo);

        /* Aliasing : From the CJson decoded object, extract and populate storage */
        lStatus = CMDC_Response_Data_Update(object, 0, pTopLevelDataNode, &resp_object);

        if((CMDC_API_STATUS_OK == lStatus) && (NULL != resp_object))
        {

            lStatus = Cmdc_ResponseMgr_AddResponse((CMDC_API_Object_Handle)resp_object,
                                                     pReqDataInfo->clientHdl,
                                                     CMDC_Get_Buff_Head());

        }

/* Error Handling, if there was an error in parsing, clean up */

        if( (CMDC_API_STATUS_OK != lStatus) || (NULL == resp_object) )
        {
            CMDC_LOG_ERROR(("IMPORTANT :: Need to Auto Clean : DECODE ERROR - 0x%x",lStatus));

            CMDC_Response_Free_Objects((CMDC_Response_Data_t *)resp_object, 0U);
            (void)CMDC_Response_Buffer_Manager_Destroy_Response_Buffers(CMDC_Get_Buff_Head());

        }
        else
        {
            pNotifyResponse->response_handle = (CMDC_API_Object_Handle)((uint32_t *)resp_object);
        }


    }while(0);

    /* Whatever is the status, need to notify */
    pNotifyResponse->status = lStatus;

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}


/*!
 * @brief Cmdc_HandleResponseV2 is the entry point to the response module from Communcation module.
 *  This is responsible for Parsing the JSON DSata structure to CMDC-C Data structure and returning
 * back to the communcation module with valid data or error information to be called via callback to the clients.
 *
 * @param[in]
 * pReqDataInfo - request node information is passed
 * buffer       - JSON buffer received from HTTP callback.
 * pNotifyResponse[o/p] - To be filled by the response module , with response handle , status ... Which
 *                          will be send back to clients.
 * http_code- Status code of http
 *
 * @retval CMDC_API_STATUS_OK - if response is decoded successfully.
 * @retval CMDC_API_STATUS_FAILED - if response is not decoded successfully
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE - if memory is unavailble in CMDC memory pool
 * @retval CMDC_API_STATUS_PARSER_ERROR - if JSON parsing failed.
 */

SYSTEM_STATUS Cmdc_HandleResponseV2(CMDC_Request_Data_Instance *pReqDataInfo,
                                    uint8_t                    *buffer,
                                    CMDC_API_Notify_Response_t *pNotifyResponse,
                                    uint32_t                   http_code)
{
    void *object = NULL;
    SYSTEM_STATUS  lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_HandleResponseV2");
    buffer = buffer; /* MISRA */
    pReqDataInfo = pReqDataInfo; /* MISRA */

    if(NULL != buffer)
    {
        object = ParseString((char *)buffer);
        if(object)
        {
            if(http_code != 200U)
            {
                pNotifyResponse->error_response = (CMDC_API_Error_Response_t*)CMDC_MALLOC(sizeof(CMDC_API_Error_Response_t));
                if(NULL == pNotifyResponse->error_response)
                {
                    CMDC_LOG_ERROR(("CMDC_MALLOC failed for error_response"));
                    pNotifyResponse->status = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                    pNotifyResponse->response_handle = 0U;
                    lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                }
                else
                {
                    initErrorResponse(pNotifyResponse->error_response);
                    if(decode_Error_object(object, pNotifyResponse->error_response, SYSTEMLANG_ANY) != CMDC_API_STATUS_OK)
                    {
                        lStatus = CMDC_API_STATUS_PARSER_ERROR;
                        CMDC_LOG_ERROR(("decode_Error_object failed"));
                    }
                }
            }
            else
            {
                lStatus = Cmdc_HandleHTTPSuccessResponse(object, pReqDataInfo, pNotifyResponse);
            }

            FreeObject(object);
        }
        else
        {
            pNotifyResponse->status = CMDC_API_STATUS_PARSER_ERROR;
            pNotifyResponse->response_handle = 0U;
            lStatus = CMDC_API_STATUS_PARSER_ERROR;
        }
    }
    else
    {
        /** There wont be any HTTP response payload in the case of 204 HTTP code.
         * Normally for POST queries and some GET queries server responds with this code.
         * We need to notify the client with SUCCESS status as server acknowleged the request.
         */
        if(204U == http_code)
        {
            pNotifyResponse->status = CMDC_API_STATUS_OK;
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*!
 * @brief
 *  Initialize CMDC Response Manager Module
 *  This should be called when CMDC client is initialized.
 *
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_ResponseMgr_Init() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_ResponseMgr_Init() failed
 */


SYSTEM_STATUS CMDC_ResponseMgr_Init(void)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("CMDC_ResponseMgr_Init");

    if (Cmdc_ListCreate(&f_responsemgr_responseList, CMDC_RM_MAX_RESPONSES) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListCreate failed"));
    }
    else
    {
        CMDC_LOG_INFO(("response list successfully created"));
        lStatus = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}

/*!
 * @brief
 *  Terminate CMDC Response module
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_ResponseMgr_Terminate() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_ResponseMgr_Terminate() failed
 */

SYSTEM_STATUS CMDC_ResponseMgr_Terminate(void)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t lNode     = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_Response_Node_t        *pResponseNode;

    CMDC_FN_ENTRY("CMDC_RCM_Terminate");

    lNode = SYSTEMUTIL_DLIST_First(f_responsemgr_responseList);
    while(lNode != NULL)
    {
        if((pResponseNode = (CMDC_Response_Node_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }

        if(pResponseNode != NULL)
        {
            CMDC_Response_Free_Objects((CMDC_Response_Data_t *)pResponseNode->responseHandle, 0U);

            if(CMDC_Response_Buffer_Manager_Destroy_Response_Buffers(pResponseNode->pResponseBufferHead) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_WARN(("CMDC_BUFFER_MGR_Destroy_Response_Buffers failed"));
            }
            CMDC_FREE(pResponseNode);
            pResponseNode = NULL;
        }

        if (SYSTEMUTIL_DLIST_Remove(f_responsemgr_responseList, lNode) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
        }
        else
        {
            f_numOfResponses--;
        }

        if (SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
        }

        lNode = SYSTEMUTIL_DLIST_Next(f_responsemgr_responseList, lNode);
    }


    if(Cmdc_ListDestroy(f_responsemgr_responseList) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListDestroy failed"));
    }


    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief Destroys response handle
 *
 * @param[in]
 * response_handle - response handle to be destroyed
 *
 * @retval CMDC_API_STATUS_OK - if response is destroyed successfully.
 * @retval CMDC_API_STATUS_FAILED - if destroy is failed, because if the response is already destroyed
 *                                or if a response handle is invalid.
 */

SYSTEM_STATUS CMDC_ResponseMgr_Response_Destroy(CMDC_API_Object_Handle response_handle)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lNode     = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_Response_Node_t        *pResponseNode;

    CMDC_FN_ENTRY("CMDC_ResponseMgr_Response_Destroy");

    lNode = SYSTEMUTIL_DLIST_First(f_responsemgr_responseList);

    while(lNode != NULL)
    {
        if((pResponseNode = (CMDC_Response_Node_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else if(response_handle == pResponseNode->responseHandle) /*MISRA*/
        {

            if (SYSTEMUTIL_DLIST_Remove(f_responsemgr_responseList, lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
            }
            else
            {
                f_numOfResponses--;
            }

            if (SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
            }

            CMDC_Response_Free_Objects((CMDC_Response_Data_t *)pResponseNode->responseHandle, 0U);

            if(CMDC_Response_Buffer_Manager_Destroy_Response_Buffers(pResponseNode->pResponseBufferHead) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_WARN(("CMDC_BUFFER_MGR_Destroy_Response_Buffers failed"));
            }

            CMDC_FREE(pResponseNode);
            pResponseNode = NULL;

            lStatus = CMDC_API_STATUS_OK;
            break;
        }
        else
        {
            /*MISRA*/
        }
        lNode = SYSTEMUTIL_DLIST_Next(f_responsemgr_responseList, lNode);
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*!
 * @brief Destroys response handle related to client handle
 *
 * @param[in]
 * clientHdl - client handle whose response list need to be destroyed
 *
 * @retval CMDC_API_STATUS_OK - if response is destroyed successfully.
 * @retval CMDC_API_STATUS_FAILED - if destroy is failed, because if the response is already destroyed
 *                                or if a response handle is invalid.
 */

SYSTEM_STATUS CMDC_ResponseMgr_ClientResponseList_Destroy(CMDC_API_Client_Handle clientHdl)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t lNode     = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_Response_Node_t        *pResponseNode;

    CMDC_FN_ENTRY("CMDC_ResponseMgr_ClientResponseList_Destroy");

    lNode = SYSTEMUTIL_DLIST_First(f_responsemgr_responseList);

    while(lNode != NULL)
    {
        if((pResponseNode = (CMDC_Response_Node_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }

        else if(clientHdl == pResponseNode->clientHdl)/*MISRA*/
        {

            if (SYSTEMUTIL_DLIST_Remove(f_responsemgr_responseList, lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                f_numOfResponses--;
            }

            if (SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }

            CMDC_Response_Free_Objects((CMDC_Response_Data_t *)pResponseNode->responseHandle, 0U);

            if(CMDC_Response_Buffer_Manager_Destroy_Response_Buffers(pResponseNode->pResponseBufferHead) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_WARN(("CMDC_BUFFER_MGR_Destroy_Response_Buffers failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }

            CMDC_FREE(pResponseNode);
            pResponseNode = NULL;
        }
        else
        {
            /*MISRA*/
        }
        lNode = SYSTEMUTIL_DLIST_Next(f_responsemgr_responseList, lNode);

    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief
 *  This is responsible for adding response to the response manager response list
 *
 * @param[in]
 * responseHandle - response handle
 * CMDC_API_Client_Handle - Client handle.
 * pResponseBufferHead - Buffer head
 *
 * @retval CMDC_API_STATUS_OK                   if response is added succesfully to the response manager list
 * @retval CMDC_API_STATUS_FAILED               if adding response to response manager response list failed.
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in CMDC memory pool
 */

static SYSTEM_STATUS Cmdc_ResponseMgr_AddResponse(CMDC_API_Object_Handle              responseHandle,
                                                  CMDC_API_Client_Handle              clientHdl,
                                                  CMDC_Response_Buffer_Manager_Head_t *pResponseBufferHead)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lNode   = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_Response_Node_t        *pResponseNode = NULL;

    CMDC_FN_ENTRY("Cmdc_ResponseMgr_AddResponse");

    do
    {
        pResponseNode = (CMDC_Response_Node_t*)CMDC_MALLOC(sizeof(CMDC_Response_Node_t));

        if(NULL == pResponseNode)
        {
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            break;
        }

        pResponseNode->responseHandle = responseHandle;
        pResponseNode->clientHdl = clientHdl;
        pResponseNode->pResponseBufferHead = pResponseBufferHead;

        if(SYSTEMUTIL_DLIST_NodeCreate(&lNode, cmdcSysUtilCtx, pResponseNode) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed"));
            CMDC_FREE(pResponseNode);
            pResponseNode = NULL;
            break;
        }

        if(SYSTEMUTIL_DLIST_Append(f_responsemgr_responseList, lNode) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed"));
            CMDC_FREE(pResponseNode);
            pResponseNode = NULL;
            (void)SYSTEMUTIL_DLIST_NodeDestroy(lNode);
            break;
        }

        f_numOfResponses++;
        lStatus = CMDC_API_STATUS_OK;

    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;

}

 /*!
 * @brief
 *  generates the response data strucuture recursively communicating with JSON wrappers.
   *          It will allocate the memory for the complete  response data structure.
 *  Response data structure will be destroyed when CMDC_Response_Data_Destroy called.
   *
 * @param[in]
 * data - this is the handle got from JSON - from which we can retrive all the properties and object associted with it
 * iBaseArray - valid for base array.
 * CMDC_Response_Data_t - pointer to response data Node
 * @param[out]
 * respDataNode - Address on successful execution
   *
 * @retval CMDC_API_STATUS_OK                   if response parsing is successfull.
 * @retval CMDC_API_STATUS_FAILED               if response parsing failed.
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in CMDC memory pool.
 * @retval CMDC_API_STATUS_INVALID_PARAMETER    if handle from JSON is NULL.
 */

/* void *CMDC_Response_Data_Update(void *data, int32_t iBaseArray,CMDC_Response_Data_t *pNodeData) */
SYSTEM_STATUS CMDC_Response_Data_Update(void *data,
                                        int32_t iBaseArray,
                                        CMDC_Response_Data_t *pNodeData,
                                        void **respDataNode)
{
    CMDC_Response_Data_t *pDataNode                 = NULL;
    int32_t              iObjArrCount               = 0;
    void                 **object                   = NULL;
    CMDC_Response_Json_Obj_Arr_Data_t *pObjData     = NULL;
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("CMDC_Response_Data_Update");
    data = data;

    if(data == NULL)
    {
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
        CMDC_LOG_ERROR(("JSON Data Node  is NULL "));
    }
    else
    {

        pDataNode = pNodeData;

        /*TODO: Need to Optimize calling of this*/
        Cmdc_ResetAllLocators();


        lStatus = CMDC_Response_Parse_Json_Single_Object_Heirarchy(data,
                                                                   iBaseArray,
                                                                   pDataNode,
                                                                   &pObjData);


        if(lStatus == CMDC_API_STATUS_OK)
        {

            if(pObjData)
            {
                object          = pObjData->object;
                iObjArrCount    = pObjData->iObjCount;
            }


            if((pDataNode->pNextObj) && (iBaseArray != (int32_t)CMDC_RESPONSE_BASE_ARRAY))
            {
                int32_t iLoopVar = 0;
                CMDC_Response_Data_t   *pNode;

                pNode = pDataNode->pNextObj;

                for(iLoopVar = 0; ((iLoopVar < iObjArrCount)  && (pNode)); iLoopVar++)
                {
                    if(pNode != NULL)
                    {
                        if((pNode->isArr == CMDC_RESPONSE_IS_ARR_VALID) && (object != NULL ))
                        {
                            lStatus = CMDC_Response_Data_Update( object[iLoopVar],
                                                                (int32_t)CMDC_RESPONSE_BASE_ARRAY,
                                                                 pNode,
                                                                 NULL);
                        }
                        else
                        {
                            if(CMDC_Response_ChildObject_Update(pNode) && (object != NULL))
                            {
                                lStatus = CMDC_Response_Data_Update( object[iLoopVar],
                                                                     0,
                                                                     pNode->pChildObjList,
                                                                     NULL);
                            }
                        }
                        /* Do not continue with parsing, abort now and return (recursive) to caller */
                        if( CMDC_API_STATUS_OK != lStatus)
                        {
                            CMDC_LOG_ERROR(("CMDC_Response_Data_Update Failed"));
                            break;
                        }
                        else if(NULL != pNode)
                        {
                            pNode = pNode->pNextObj ;
                        }
                        else
                        {
                            CMDC_LOG_ERROR(("CMDC_Response_Data_Update Failed"));
                        }
                    }
                }

            }
            else if(pDataNode ->pNextArrElmt)
            {
                int iLoopVar = 0;
                CMDC_Response_Data_t *pNode;

                pNode = pDataNode->pNextArrElmt;
                for(iLoopVar = 0; ((iLoopVar < iObjArrCount) && (pNode)) ; iLoopVar++)
                {
                    if((object != NULL)&&(pNode != NULL))
                    {
                        lStatus = CMDC_Response_Data_Update( object[iLoopVar],
                                                             0,
                                                             pNode,
                                                             NULL);



                    }

                    /* Do not continue with parsing, abort now and return (recursive) to caller */
                    if( CMDC_API_STATUS_OK != lStatus)
                    {
                        CMDC_LOG_ERROR(("CMDC_Response_Data_Update Failed"));
                        break;
                    }
                    else if(NULL != pNode)
                    {
                        pNode = pNode->pNextArrElmt ;
                    }
                    else
                    {
                        CMDC_LOG_ERROR(("CMDC_Response_Data_Update Failed"));
                    }
                }
            }
            else
            {
                /* MISRA */
            }

        }

        if(object)
        {
            CMDC_FREE(object);
            object      = NULL;
        }

        if(pObjData)
        {
            CMDC_FREE(pObjData);
            pObjData    = NULL;

        }

    /* Fill input param only if its needed i.2 not provided as NULL by the caller. */
        if(NULL != respDataNode)
        {
            *respDataNode = pDataNode;
        }
    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}

 /*!
 * @brief
 *  Updates the key of Object or Array in Response Data Structure Node.
   *
 * @param[in]
 * pDataNode - this is the handle got from JSON - from which we can retrive all the properties and object associted with it
 * iBaseArray - valid for base array.
 * CMDC_Response_Data_t - pointer to response data Node
   *
 * @retval CMDC_API_STATUS_OK                   if update of object key is success.
 * @retval CMDC_API_STATUS_FAILED               if update of object key failed.
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in CMDC memory pool
 */

static SYSTEM_STATUS CMDC_Response_Update_Key(CMDC_Response_Data_t *pDataNode, uint8_t *key)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    int32_t iKeyLen = 0;

    CMDC_FN_ENTRY("CMDC_Response_Update_Key");

    key = key; /* MISRA */
    if(key)
    {
        iKeyLen = (int32_t)strlen((const char *)key) + 1;
        pDataNode->key = (uint8_t *)CMDC_MALLOC(((uint32_t)iKeyLen * sizeof(char)));
        if((pDataNode->key))
        {
            strncpy((char *)pDataNode->key,(const char *)key,(size_t)iKeyLen);
        }
        else
        {
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
        }
    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}

 /*!
 * @brief
 *  Allocates and initialize the CMDC_Response_Json_Obj_Arr_Data_t.
   *
 * @param[in]
 * pJsonObjArr- The pointer to structure to which memory will be allocated memory and intialized.
   *
 * @retval CMDC_API_STATUS_OK                   if memory allocation and init successfull.
 * @retval CMDC_API_STATUS_INVALID_PARAMETER    if pJsonObjArr is invalid.
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in CMDC memory pool
 */

static SYSTEM_STATUS CMDC_Response_Json_Obj_Arr_Data_Init(CMDC_Response_Json_Obj_Arr_Data_t **pJsonObjArr)
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;

    CMDC_FN_ENTRY("CMDC_Response_Json_Obj_Arr_Data_Init");


    if(pJsonObjArr == NULL)
    {
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
        CMDC_LOG_ERROR(("Failed Invalid Param pJsonObjArr = NULL passed"));
    }
    else
    {
        /* Allocate memory */
        (*pJsonObjArr) = (CMDC_Response_Json_Obj_Arr_Data_t*)CMDC_MALLOC(sizeof(CMDC_Response_Json_Obj_Arr_Data_t));

        /* Maloc failed, reset things */
        if(NULL == *pJsonObjArr)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else
        {
            (*pJsonObjArr)->iObjCount = 0;
            (*pJsonObjArr)->object    = NULL;

            lStatus = CMDC_API_STATUS_OK;
        }

    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

 /*!
 * @brief
 *  Updates the JSOn Object in pJsonObjArr.
 *   For Eg: Contents - will have 3 Objects (Media, Credit, DRM). All the three objects will be updated.
   *
 * @param[in]
 * pJsonObjArr - The index to where the JSON node must sit in the JSON objects array, which will be used in subsequent stack frames.
 *               The structure members will dynamically grow, as CMDC-C dont have prior any information of the objects.
 * data       -  The JSON node which will be stored in the Array
   *
 * @retval CMDC_API_STATUS_OK                   if JSON array update is success.
 * @retval CMDC_API_STATUS_INVALID_PARAMETER    pJsonObjArr is NULL
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in CMDC memory pool
 */

static SYSTEM_STATUS CMDC_Response_Json_Obj_Arr_Data_Update(CMDC_Response_Json_Obj_Arr_Data_t *pJsonObjArr, void *data)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("CMDC_Response_Json_Obj_Arr_Data_Update");

    do
    {
        if( NULL == pJsonObjArr )
        {
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            CMDC_LOG_ERROR(("pJsonObjArr is NULL"));
            break;
        }

        if(NULL == pJsonObjArr->object)
        {
            pJsonObjArr->object = (void** )CMDC_MALLOC((sizeof(void *)));
            if( NULL == pJsonObjArr->object )
            {
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_LOG_ERROR(("Malloc Failed"));
                break;

            }
            else
            {
                pJsonObjArr ->object[0] = data;
                pJsonObjArr->iObjCount++;
            }
        }
        else
        {
            pJsonObjArr->object =
            (void **)CMDC_REALLOC( pJsonObjArr->object,(sizeof(void *) * ((uint32_t)pJsonObjArr->iObjCount + 1U)) );

            if( NULL == pJsonObjArr->object )
            {
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_LOG_ERROR(("Realloc Failed"));
                break;
            }
            else
            {
                pJsonObjArr ->object[pJsonObjArr->iObjCount] = data;
                pJsonObjArr->iObjCount++;
            }
        }

    }while(0);

    CMDC_FN_EXIT(lStatus );
    return lStatus ;
}

 /*!
 * @brief
 *  Parse the single JSON Object's properties and its child Objects.
   *
 * @param[in]
 * data       -  The JSON node which will be stored in the Array
 * iBaseArray - valid for base array.
 * pDataNode - pointer to response data Node
 * pObjArrData - The index to where the JSON node must sit in the JSON objects array, which will be used in subsequent stack frames.
   *
 * @retval CMDC_API_STATUS_OK                   if JSON object parsing is success.
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in CMDC memory pool
 */

static SYSTEM_STATUS CMDC_Response_Parse_Json_Single_Object_Heirarchy( const void *data,
                                                                       int32_t iBaseArray,
                                                                       CMDC_Response_Data_t *pDataNode,
                                                                       CMDC_Response_Json_Obj_Arr_Data_t **pObjArrData)
{
    void *next = NULL;
    void *first = NULL;
    int32_t iLoopVar = 0;
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    CMDC_Response_Json_Obj_Arr_Data_t  *pJsonObjArr = NULL;
    uint8_t isBaseType = CMDC_RESPONSE_ARR_OF_BASIC_TYPES;

    CMDC_FN_ENTRY("CMDC_Response_Parse_Json_Single_Object_Heirarchy");

    do
    {
        lStatus = CMDC_Response_Json_Obj_Arr_Data_Init(&pJsonObjArr);
        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_LOG_ERROR(("CMDC_Response_Json_Obj_Arr_Data_Init failed "));
            break;
        }

        /* No Need to check for NULL after this. */
        first = GetFirstElem(data);

        for(next = first; next != NULL; next = GetNextElem(next))
        {
            parserValueType_t type, dynamic_type;

            type = getType(next, (const char *)NULL);

            switch(type)
            {
                case PV_OBJECT:
                    if(iBaseArray == (int32_t)CMDC_RESPONSE_BASE_ARRAY )
                    {
                        lStatus = CMDC_Response_Array_Update(pDataNode, next, pDataNode->key);
                    }
                    else
                    {
                        lStatus = CMDC_Response_Object_Update(pDataNode, next, 0, pDataNode->key);
                    }

                    if( CMDC_API_STATUS_OK == lStatus )
                    {
                        /* Update only if the above call succeeded */
                        lStatus = CMDC_Response_Json_Obj_Arr_Data_Update(pJsonObjArr,next);
                    }

                    break;

                case PV_ARRAY:
                    if(iBaseArray == (int32_t)CMDC_RESPONSE_BASE_ARRAY )
                    {
                        lStatus = CMDC_Response_Array_Update(pDataNode,next,pDataNode->key);

                        if( CMDC_API_STATUS_OK == lStatus )
                        {
                            lStatus = CMDC_Response_Json_Obj_Arr_Data_Update(pJsonObjArr,next);
                        }

                    }
                    else
                    {
                        lStatus = CMDC_Response_Check_Array_Elem(pDataNode, next, &isBaseType);

                        if( (CMDC_API_STATUS_OK == lStatus) && (CMDC_RESPONSE_ARR_OF_BASIC_TYPES != isBaseType) )
                        {
                            lStatus = CMDC_Response_Object_Update(pDataNode,
                                                                  next,
                                                                 (int)CMDC_RESPONSE_BASE_ARRAY,
                                                                  pDataNode->key );
                        }
                        else
                        {
                            if(CMDC_API_STATUS_NOT_SUPPORTED == lStatus)
                            {
                                /* If Not supported, then prop not in IDM, so ignore */
                                /* set isBaseType to basic type so that we dont call Data update below */
                                lStatus = CMDC_API_STATUS_OK;
                                isBaseType = CMDC_RESPONSE_ARR_OF_BASIC_TYPES;
                            }
                        }
                    }

                    /* If all above went well and if its not a basic data type */
                    if( (CMDC_API_STATUS_OK == lStatus) &&  (CMDC_RESPONSE_ARR_OF_BASIC_TYPES != isBaseType) )
                    {
                        /* Update only if the above call succeeded */
                        lStatus = CMDC_Response_Json_Obj_Arr_Data_Update(pJsonObjArr,next);
                    }

                    break;


                case PV_STRING:
                case PV_INTEGER:
                    dynamic_type = type;
                    CMDC_Response_Check_Dynamic_Object(pDataNode, &dynamic_type);

                    lStatus = CMDC_Response_Property_Update( data,
                                                             pDataNode,
                                                             next,
                                                             (int32_t)dynamic_type,
                                                             (uint8_t *)NULL );

                    if( CMDC_API_STATUS_OK == lStatus)
                    {
                        pDataNode->iTotalProps++;
                    }
                    break;

                case PV_BOOLEAN:
                    lStatus = CMDC_Response_Property_Update( data,
                                                             pDataNode,
                                                             next,
                                                             (int32_t)type,
                                                             (uint8_t *)NULL );

                    if( CMDC_API_STATUS_OK == lStatus)
                    {
                        pDataNode->iTotalProps++;
                    }
                    break;

                default :
                    CMDC_LOG_INFO(("unknown datatype"));
                    break;
            }

            /* if an error occured above for some prop, dont proceed with others, abort now */
            if( (CMDC_API_STATUS_OK != lStatus) && (CMDC_API_STATUS_NOT_SUPPORTED != lStatus))
            {
                break;  /* Break out of the for loop now */
            }
            else    /*if lStatus is NOT SUPPORTED, override to OK */
            {
                lStatus = CMDC_API_STATUS_OK;
            }

            iLoopVar++;
        }

    }while(0);


    if(CMDC_API_STATUS_OK != lStatus)
    {
        if(pJsonObjArr != NULL)
        {
            CMDC_FREE(pJsonObjArr);
            pJsonObjArr = (CMDC_Response_Json_Obj_Arr_Data_t *)NULL;
        }
        *pObjArrData = (CMDC_Response_Json_Obj_Arr_Data_t *)NULL;
    }
    else
    {
        *pObjArrData = pJsonObjArr;
    }

    iLoopVar = iLoopVar; /* MISRA */

   CMDC_FN_EXIT(lStatus);
   return lStatus;

}

static void CMDC_Response_Check_Dynamic_Object(CMDC_Response_Data_t *pDataNode, parserValueType_t *type)
{
    parserValueType_t ret_status = *type;
    CMDC_IDMAN_SchemaElement_t pSchemaElement = {0U};
    CMDC_IDMAN_ObjProperty_t *pProp = NULL;

    CMDC_FN_ENTRY("CMDC_Response_Check_Dynamic_Object");

    pDataNode = pDataNode; /* MISRA */
    do
    {
        if( CMDC_IDM_GetInfoById(&pSchemaElement, pDataNode->propId) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("The CMDC_IDM_GetInfoById failed %s",pDataNode->key));
            break;
        }

        if( CMDC_IDM_ELEMENT_TYPE_PROPERTY == pSchemaElement.uiType )
        {
                pProp = (CMDC_IDMAN_ObjProperty_t *)pSchemaElement.pElement;

                if( pProp->uiPropType == CMDC_IDM_PROP_TYPE_DYNAMIC_OBJECT )
                {
                    ret_status = PV_KEY_VALUE;
                }
        }

    }while(0);

    *type = ret_status;

    CMDC_FN_EXIT(ret_status);

}

/* PLEASE NOTE : This will return status CMDC_API_STATUS_NOT_SUPPORTED
   if IDM doesnot have the entry for the key */
static SYSTEM_STATUS CMDC_Response_Check_Array_Elem(CMDC_Response_Data_t *pDataNode,
                                                    void *pArrData,
                                                    uint8_t *isBaseType)
{
    void                *pArrFirstElem  = NULL;
    void                *pArrNextElem   = NULL;
    void                *pArrLoc        = NULL;
    parserValueType_t   type            = PV_TYPE_UNDEF;
    int32_t             iLooopVar       = 0;
    uint8_t             *pArrKey        = NULL;
    uint32_t            uiPropId        = 0U;
    uint32_t            pPropId         = 0U;
    uint32_t            uiPropStorageType = 0U;
    SYSTEM_STATUS       lStatus = CMDC_API_STATUS_OK;


    CMDC_FN_ENTRY("CMDC_Response_Check_Array_Elem");

    iLooopVar = iLooopVar; /* MISRA */

    *isBaseType = CMDC_RESPONSE_ARR_OF_BASIC_TYPES;

    do
    {
        pArrKey =  GetObjectKey(pArrData);

        if( !(pArrData) )
        {
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            CMDC_LOG_INFO(("JSON data NULL"));
            break;
        }

        if(!pArrKey)
        {
            lStatus = CMDC_API_STATUS_PARSER_ERROR;
            CMDC_LOG_INFO(("NULL key "));
            break;
        }

/* First Check if this prop is needed, i.e entry in IDM present or not ? */
        pPropId  = CMDC_Response_Get_PropInfo_From_ActualObj( pDataNode->actualObjId,
                                                              pArrKey,
                                                              &uiPropStorageType );
        uiPropId = CMDC_API_GET_PROPERTY_ID(pPropId);

        /* If this particular property is not present in IDM, we need
           to ret CMDC_API_STATUS_NOT_SUPPORTED */
        if(    (uiPropId >  CMDC_RESPONSE_PROPERTY_STORAGE_MAX_ELEM )
            && (uiPropId != CMDC_IDM_INVALID_PROP_ID ) )
        {
            lStatus = CMDC_API_STATUS_NOT_SUPPORTED;
            break;
        }

        pArrLoc = pArrData ;

        pArrFirstElem = GetFirstElem(pArrLoc);

        iLooopVar = 0;

        for( (pArrNextElem = pArrFirstElem);
             (NULL != pArrNextElem);
             (pArrNextElem = GetNextElem(pArrNextElem)) )
        {

                type =  getType(pArrFirstElem , (const char *)NULL);

                /* we only handle basic data types here, others are skipped */
                if( (type == PV_INTEGER) || (type == PV_STRING) || (type == PV_BOOLEAN) )
                {

                    lStatus = CMDC_Response_Property_Update(NULL,
                                                            pDataNode,
                                                            pArrNextElem,
                                                            (int32_t)type,
                                                            pArrKey);

                    if( CMDC_API_STATUS_OK == lStatus )
                    {
                        pDataNode->iTotalProps++;
                    }
                    else
                    {
                        CMDC_LOG_ERROR(("CMDC_API_STATUS_OK != lStatus"));
                        break;
                    }

                }
                else    /* Breaking the for loop since element is not a basic type */
                {
                    *isBaseType = CMDC_RESPONSE_ARR_OF_HETEROGENOUS_TYPE;
                    break;
                }

                iLooopVar++;

        }

    }while(0);

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}


/******************************************************************************
 *
 *  Function Name : CMDC_Response_GetID
 *
 ******************************************************************************/
 /*!
   *  \brief Given the parent object actual Id and a prop name within that object,
   *         this gets that property. If this property is intern an object, it
   *         will also have an actual Obj ID which points to the actual object
   *         reference(resource). This actual ID is also stored in pObjDataNode
   *         so that when we start parsing that object and need to get to its
   *         properties, we use this actual ID instead of using the propName.
   *
   *  \param[in]   uint32_t uiParentObjActualId : actual object Id of the parent
   *               char *pPropName : property name
   *  \param[out]  CMDC_Response_Data_t *pObjDataNode
   *
   *  \return  uint32_t On SUCCESS => CMDC_RESPONSE_MD_INTERNAL_STATUS_ERROR
   *                    On Failure => CMDC_RESPONSE_MD_INTERNAL_STATUS_OK
   *
******************************************************************************/

SYSTEM_STATUS CMDC_Response_GetID(uint32_t uiParentObjActualId, const uint8_t *pPropName, CMDC_Response_Data_t *pObjDataNode)
{
    SYSTEM_STATUS lStatus   = CMDC_API_STATUS_FAILED;
    CMDC_IDMAN_SchemaElement_t pSchemaEl1 = {0U, NULL};
    CMDC_IDMAN_SchemaElement_t pSchemaEl2 = {0U, NULL};
    char *pObjName = NULL;

    CMDC_FN_ENTRY("CMDC_Response_GetID");

    pObjDataNode->iTotalProps = 0;

    do
    {
        if(CMDC_IDM_INVALID_PROP_ID != uiParentObjActualId)
        {
            /* Based on the actual ID first get the actual object and from it get the actual name */
            if(CMDC_API_STATUS_OK != CMDC_IDM_GetInfoById(&pSchemaEl1, uiParentObjActualId))
            {
                CMDC_LOG_ERROR(("CMDC_IDM_GetInfoById(0x%x) failed", uiParentObjActualId));
                break;
            }

            if(pSchemaEl1.uiType != CMDC_IDM_ELEMENT_TYPE_OBJECT)
            {
                break;
            }
            /* Get the actual Name */
            pObjName = ((CMDC_IDMAN_SchemaObj_t *)(pSchemaEl1.pElement))->pObjName;

            /* From the actual object name and prop name get the object(resource) */
            if (CMDC_IDM_GetInfoByName((char *)pObjName,(char *)pPropName,&pSchemaEl2) != CMDC_API_STATUS_OK)
            {
                /*This can be reached in case of dynamic objects like recommendation key-value pair*/
                break;
            }

            if(pSchemaEl2.uiType == CMDC_IDM_ELEMENT_TYPE_PROPERTY)
            {
                pObjDataNode->propId      = ((CMDC_IDMAN_ObjProperty_t *)(pSchemaEl2.pElement))->uiPropId;
                pObjDataNode->actualObjId = ((CMDC_IDMAN_ObjProperty_t  *)(pSchemaEl2.pElement))->uiActualId;
            }
        }
        else
        {
            if (CMDC_IDM_GetInfoByName((char *)pPropName, NULL, &pSchemaEl2) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("The CMDC_IDM_GetInfoByName failed need invest %s",pPropName));
                break;
            }

            if(pSchemaEl2.uiType == CMDC_IDM_ELEMENT_TYPE_OBJECT)
            {
                pObjDataNode->propId = ((CMDC_IDMAN_SchemaObj_t*)(pSchemaEl2.pElement))->uiObjId;
                pObjDataNode->actualObjId = pObjDataNode->propId;
            }
        }

        lStatus = CMDC_API_STATUS_OK;

    }while(0);

    CMDC_FN_EXIT(0);

    return lStatus;

}

/******************************************************************************
 *
 *  Function Name : CMDC_Response_Get_Total_Obj_Props
 *
 ******************************************************************************/
 /*!
   *  \brief Based on the actual ID of the parent, first get the actual object
   *         and from it get the totalnumber of properties in it.
   *
   *  \param[in]   uint32_t uiParentObjActualId : actual object Id of the parent
   *
   *  \param[out]  uint32_t *uiTotalPropsInSchema
   *
   *  \return  uint32_t uiId = CMDC_IDM_INVALID_PROP_ID in case of FAILURE
   *                    uiId = uiActualObjId in case of success.
   *
******************************************************************************/
uint32_t CMDC_Response_Get_Total_Obj_Props(uint32_t uiActualObjId, uint32_t *uiTotalPropsInSchema)
{
    uint32_t                   uiId = CMDC_IDM_INVALID_PROP_ID;
    CMDC_IDMAN_SchemaElement_t pSchemaEl1 = {0U, NULL};


    CMDC_FN_ENTRY("CMDC_Response_Get_Total_Obj_Props");

    *uiTotalPropsInSchema = 0U;

    do
    {
        /* Based on the actual ID first get the actual object and from it get the actual name */
        if(CMDC_API_STATUS_OK != CMDC_IDM_GetInfoById(&pSchemaEl1, uiActualObjId))
        {
            CMDC_LOG_ERROR(("CMDC_IDM_GetInfoById(0x%x) failed \n",uiActualObjId));
            break;
        }

        if(pSchemaEl1.uiType != CMDC_IDM_ELEMENT_TYPE_OBJECT)
        {
            break;
        }

        uiId = ((CMDC_IDMAN_SchemaObj_t *)(pSchemaEl1.pElement))->uiObjId;
        *uiTotalPropsInSchema = ((CMDC_IDMAN_SchemaObj_t *)(pSchemaEl1.pElement))->uiNumProps;

    }while(0);

    CMDC_FN_EXIT(0);

    return  uiId;
}

/******************************************************************************
 *
 *  Function Name : CMDC_Response_Get_PropInfo_From_ActualObj
 *
 ******************************************************************************/
 /*!
   *  \brief This should return the pPropId given the actualId of the parent and
   *         and a property name.
   *
   *  \param[in]   uint32_t uiActualObjId : actual object Id of the parent
   *               uint8_t *pPropName : property name for which we need to get the
   *                                    propretyId
   *
   *  \param[out]  uint32_t *uiPropStorageType
   *
   *  \return  uint32_t uiId = CMDC_IDM_INVALID_PROP_ID in case of FAILURE
   *                    uiId = propertyId of the property in case of success.
   *
******************************************************************************/
uint32_t CMDC_Response_Get_PropInfo_From_ActualObj(uint32_t uiActualObjId, const uint8_t *pPropName, uint32_t *uiPropStorageType)
{
    uint32_t                   uiId = CMDC_IDM_INVALID_PROP_ID;
    char *pObjName   =   NULL;
    CMDC_IDMAN_SchemaElement_t pSchemaEl1 = {0U, NULL};
    CMDC_IDMAN_SchemaElement_t pSchemaEl2 = {0U, NULL};

    CMDC_FN_ENTRY("CMDC_Response_Get_PropInfo_From_ActualObj");

    *uiPropStorageType = CMDC_PARAM_DATATYPE_UNDEFINED;
    do
    {

        /* Based on the actual ID first get the actual object and from it get the actual name */
        if(CMDC_API_STATUS_OK != CMDC_IDM_GetInfoById(&pSchemaEl1, uiActualObjId))
        {
              CMDC_LOG_INFO(("CMDC_IDM_GetInfoById(0x%x) failed",uiActualObjId));
              break;
        }

        if(pSchemaEl1.uiType != CMDC_IDM_ELEMENT_TYPE_OBJECT)
        {
            break;
        }

        pObjName = ((CMDC_IDMAN_SchemaObj_t *)(pSchemaEl1.pElement))->pObjName;

        /* now from the actual object Name and prop Name combination get the propId */
        if(CMDC_IDM_GetInfoByName((char *)pObjName,
                                  (char *)pPropName,
                                  &pSchemaEl2) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_INFO(("CMDC_IDM_GetInfoByName(%s,%s) failed", pObjName, pPropName));
            break;
        }

        if (pSchemaEl2.uiType == CMDC_IDM_ELEMENT_TYPE_PROPERTY)
        {
            uiId = ((CMDC_IDMAN_ObjProperty_t *)(pSchemaEl2.pElement))->uiPropId;
            *uiPropStorageType = ((CMDC_IDMAN_ObjProperty_t *)(pSchemaEl2.pElement))->uiPropStorageType;
        }


    }while(0);


    CMDC_FN_EXIT(0);
    return uiId;
}

SYSTEM_STATUS CMDC_Response_Property_Update(const void *parentNode,
                                            CMDC_Response_Data_t *pDataNode,
                                            const void *pData,
                                            int32_t iType,
                                            const uint8_t *pArrElemKey)
{
    SYSTEM_STATUS  lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("CMDC_Response_Property_Update");

    /* pDataNode is that of the parent. It will have the actualObjId in it */
    if((!pDataNode) || (!pData))
    {
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
        CMDC_LOG_ERROR(("PDataNode or The Json Data Node in NULL"));
    }
    else
    {
        if(NULL == pDataNode->pPropList)         /* If proplist is null, allocate some memory */
        {
            /* Allocate memory by asking how much the object contains, else default will be allocated. */
            lStatus = CMDC_Reponse_Allocate_Property_Data(pDataNode);
        }
    }
    /* CMDC_Response_Decode_Property_And_Store() will be called only if proplist is not NULL */
    /* or CMDC_Reponse_Allocate_Property_Data() was successful */
    if(CMDC_API_STATUS_OK == lStatus)
    {
        /* If the below call fails, no need to undo the above proplist allocation */
        /* It can be cleaned up later */
        lStatus  = CMDC_Response_Decode_Property_And_Store(parentNode,
                                                           pDataNode,
                                                           pData,
                                                           iType,
                                                           pArrElemKey);
    }
    else
    {
        CMDC_LOG_ERROR(("CMDC_Reponse_Allocate_Property_Data : Failed"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief
 * This function extracts the actual values from pData and stores them
 * If storing array elements, then pArrKey would have been passed, else
 * In case of basic types this would be NULL and this function is expected
 * to extract the key from pData, then get the propId (to know the storage position)
 * and then store it
 * pData is the pointer where this value is stored. A pointer to this is then stored in the pPropList of the object
 * Once we have the propId, we do get CMDC_Prop_Data_t * where the pointer is to be stored based
 * on the propID and store the parsed data's pointer in it
 * This could return CMDC_API_STATUS_NOT_SUPPORTED if the property is not in our Schema
 *
 * @param[in]
 * parentNode - parent object
 * pDataNode - pointer to response data Node
 * pData - is the pointer where this value is stored
 * iType - type of data
 * pArrKey - Array key
 *
 * @retval CMDC_API_STATUS_OK                   if decode and store property is success.
 * @retval CMDC_API_STATUS_NOT_SUPPORTED        if property is not present in the IDM.
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in CMDC memory pool
 */

SYSTEM_STATUS CMDC_Response_Decode_Property_And_Store(const void *parentNode,
                                                      CMDC_Response_Data_t *pDataNode,
                                                      const void *pData,
                                                      int32_t iType,
                                                      const uint8_t *pArrKey)
{
    uint8_t            *pPropertyStr     = NULL ;
    parserBool_t       bPropetyBool      = PB_BOOL_UNDEF;
    const uint8_t      *pPropKey         = NULL;
    cmdc_property_id_t pPropId           = CMDC_IDM_INVALID_PROP_ID;
    uint32_t           uiPropStorageType = CMDC_PARAM_DATATYPE_UNDEFINED;
    xint64_t           lDoubleInt        = 0;
    void               *pBufData         = NULL;
    SYSTEM_STATUS       lStatus          = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("CMDC_Response_Decode_Property_And_Store");

    pPropKey = pPropKey; /* MISRA */

    do
    {
/* This is to support our great Keyword and facet types - where Key and
 * value both are required and Key should not reach IDM for ID */

        if(iType != (int32_t)PV_KEY_VALUE)
        {
            if(pArrKey)
            {
                pPropKey = pArrKey;
            }
            else
            {
                pPropKey = GetObjectKey(pData);
            }

            pPropId = CMDC_Response_Get_PropInfo_From_ActualObj(pDataNode->actualObjId,
                                                                pPropKey,
                                                                &uiPropStorageType);

            /* If property is not present in IDM Schema, we return error to the caller */
            if( CMDC_IDM_INVALID_PROP_ID == pPropId )
            {
                lStatus = CMDC_API_STATUS_NOT_SUPPORTED;
                break;
            }
        }

        lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;

        switch(iType)
        {
            case PV_INTEGER:
                /* Todo Better way of identifying between double and Int,Now considering the larger data type */
                if((uiPropStorageType == CMDC_PARAM_DATATYPE_INT) || (uiPropStorageType == CMDC_PARAM_DATATYPE_INT64) ||
                   (uiPropStorageType == CMDC_PARAM_DATATYPE_SYSTEMTIME))
                {
                    lDoubleInt  =  (xint64_t)extractDouble(pData, (char *)NULL);
                    pBufData =  CMDC_Response_Buffer_Manager_Set_Property_In_Buffer(CMDC_Get_Buff_Head(),
                                                                                    CMDC_STORAGE_TYPE_OTHERS,
                                                                                    &lDoubleInt,
                                                                                    (uint16_t)sizeof(lDoubleInt));
                    /* if pBufData is NULL, Mem Unavailable is returned */
                    if(NULL != pBufData)
                    {
                        lStatus = CMDC_Response_Populate_Property(pPropId,
                                                                  CMDC_PARAM_DATATYPE_INT64,
                                                                  pBufData,
                                                                  pDataNode->pPropList);
                    }
                }
                else
                {
                    CMDC_LOG_INFO(("Invalid proptype for propId 0x%x, expected storage type %d, actual = %d", pPropId, uiPropStorageType, PV_INTEGER));
                    lStatus = CMDC_API_STATUS_OK;
                }

                break;

            case PV_STRING:
                pPropertyStr = (uint8_t *)extractString(pData, (char *)NULL);
                lStatus = CMDC_Response_Convert_Prop_Schema_Type_String_Storage_Type(parentNode,
                                                                                     pPropId,
                                                                                     uiPropStorageType,
                                                                                     pPropertyStr,
                                                                                     pDataNode);

                break;

            case PV_BOOLEAN:
                if(uiPropStorageType == CMDC_PARAM_DATATYPE_BOOL)
                {
                    bPropetyBool = extractBoolean(pData, (char *)NULL);

                    pBufData = CMDC_Response_Buffer_Manager_Set_Property_In_Buffer( CMDC_Get_Buff_Head(),
                                                                                    CMDC_STORAGE_TYPE_OTHERS,
                                                                                    &bPropetyBool,
                                                                                    (uint16_t)sizeof(bPropetyBool) );

                    /* if pBufData is NULL, Mem Unavailable is returned */
                    if(NULL != pBufData)
                    {


                        lStatus = CMDC_Response_Populate_Property( pPropId,
                                                                   CMDC_PARAM_DATATYPE_BOOL,
                                                                   pBufData,
                                                                   pDataNode->pPropList );
                    }
                }
                else
                {
                    CMDC_LOG_INFO(("Invalid proptype for propId 0x%x, expected storage type %d, actual = %d", pPropId, uiPropStorageType, PV_BOOLEAN));
                    lStatus = CMDC_API_STATUS_OK;
                }
                break;

            case PV_KEY_VALUE:
                lStatus = CMDC_Response_Convert_To_Key_Value(pDataNode, pData);
                break;

              default:
                break;
        }
    }while(0);


    if(CMDC_API_STATUS_OK != lStatus)
    {
        /*This Error is common for all properties which are not present in schema, so it's better to be at INFO level*/
        CMDC_LOG_INFO(("Failed for iType = %u  pPropId = %u  lStatus = %u",iType, pPropId,lStatus));
    }


    CMDC_FN_EXIT(lStatus);

    return lStatus;
}

/*!
 * @brief
 * This function decodes and stores dynamic key value pairs
 *
 * @param[in]
 * pDataNode - pointer to response data Node
 * pData - is the pointer where this value is stored
 *
 * @retval CMDC_API_STATUS_OK                   if decode and store key value pair is success.
 * @retval CMDC_API_STATUS_FAILED               if decode and store key value pair failed
 */
static SYSTEM_STATUS CMDC_Response_Convert_To_Key_Value(CMDC_Response_Data_t *pDataNode, const void *pData)
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    CMDC_IDMAN_SchemaElement_t pSchemaElement = {0U};
    CMDC_IDMAN_SchemaObj_t *pObj = NULL;
    CMDC_IDMAN_ObjProperty_t *pDynamicProps = NULL;
    uint32_t numProps = 0U;
    uint32_t loopVar  = 0U;
    uint8_t  *pKey  = NULL;
    int32_t   iValue = 0;
    uint8_t   *sValue = NULL, *sKeyValue = NULL;

    CMDC_FN_ENTRY("CMDC_Response_Convert_To_Key_Value");

    do
    {
        lStatus = CMDC_IDM_GetInfoByName((char *)pDataNode->key,(char *)NULL,&pSchemaElement);
        if(lStatus != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_IDM_GetInfoByName in CMDC_Response_Convert_To_Key_Value failed"));
            break;
        }
        pKey = GetObjectKey(pData);

        if(!pKey)
        {
            lStatus = CMDC_API_STATUS_FAILED;
            CMDC_LOG_ERROR(("CMDC_Response_Convert_To_Key_Value Key is nULL in Key value pair : Key value pair not possible"));
            break;
        }

        pObj = ( CMDC_IDMAN_SchemaObj_t *)pSchemaElement.pElement;

        lStatus = CMDC_IDM_GetDynamicPropertyListById(pObj->uiObjId, &pDynamicProps , &numProps);
        if(lStatus != CMDC_API_STATUS_OK )
        {
            CMDC_LOG_ERROR(("CMDC_IDM_GetDynamicPropertyListById in CMDC_Response_Convert_To_Key_Value failed"));
            break;
        }

        if(CMDC_IDM_PROP_TYPE_DYNAMIC_INT == pDynamicProps[1].uiPropType)
        {
            iValue = (int32_t)extractInteger(pData,(char *)NULL);
        }
        else if(CMDC_IDM_PROP_TYPE_DYNAMIC_STRING == pDynamicProps[1].uiPropType)
        {
            sValue = (uint8_t *)extractString(pData, (char *)NULL);
        }
        else
        {
            CMDC_LOG_INFO(("Property type not handled"));
        }


        for(loopVar = 0U; (loopVar < numProps) && (loopVar < 2U);loopVar++)
        {
            lStatus = CMDC_API_STATUS_OK;

            switch(pDynamicProps[loopVar].uiPropType)
            {
                case CMDC_IDM_PROP_TYPE_DYNAMIC_STRING:
                {
                    lStatus = CMDC_Response_Check_Dynamic_Key_Value(loopVar, pKey, sValue, &sKeyValue);

                    if(CMDC_API_STATUS_OK != lStatus)
                    {
                        CMDC_LOG_ERROR(("CMDC_Response_Check_Dynamic_Key_Value Failed"));
                        break;
                    }

                    lStatus = CMDC_Response_Convert_Prop_Schema_Type_String_Storage_Type(pData,
                                                                                         pDynamicProps[loopVar].uiPropId,
                                                                                         pDynamicProps[loopVar].uiPropStorageType,
                                                                                         sKeyValue,
                                                                                         pDataNode);

                    CMDC_FREE(sKeyValue);
                    sKeyValue = NULL;

                    break;

                }
                case CMDC_IDM_PROP_TYPE_DYNAMIC_INT:
                {
                    lStatus = CMDC_Response_PropertyBag_Update_Int(&iValue,
                                                                   pDynamicProps[loopVar].uiPropId,
                                                                   pDataNode);
                    break;

                }
                default:
                {
                    lStatus = CMDC_API_STATUS_FAILED;
                    CMDC_LOG_ERROR(("Dynamic properties Not Handled"));
                    break;
                }
            }

            /* To break out of the for() */
            if(CMDC_API_STATUS_OK != lStatus)
            {
                break;
            }
        }


    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief
 * This function stores/converts the string value of the property according to the schema.
 * Stores/converts the string into interger if the propery is ENUM
 * Stores the string as system string if it is a string.
 * Stores the string as syslocif it is a systemlocator
 *
 * @param[in]
 * parentNode - parent object
 * propId - CMDC C property ID
 * uiPropStorageType - property storage type
 * pPropertStr - property string value
 * pDataNode - pointer to response data Node
 *
 * @retval CMDC_API_STATUS_OK                   if store/convert string property is success.
 * @retval CMDC_API_STATUS_FAILED               if decode and store key value pair failed
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in CMDC memory pool
 */
SYSTEM_STATUS CMDC_Response_Convert_Prop_Schema_Type_String_Storage_Type(const void *parentNode, cmdc_property_id_t pPropId,
                                                                         uint32_t uiPropStorageType, uint8_t *pPropertyStr,
                                                                         const CMDC_Response_Data_t *pDataNode)
{

    SYSTEM_STATUS       lStatus     = CMDC_API_STATUS_OK;
    SYSTEMSTRING_Handle lSystemStingHandle;
    void                *pData      = NULL;
    uint32_t            uiEnumValue = 0u;
    SYSTEMLANG_ISO639   *lSyslangIso639Handle = NULL;

    CMDC_FN_ENTRY("CMDC_Response_Convert_Prop_Schema_Type_String_Storage_Type");

    do
    {
/* SYSTEMLOCATOR section */
        if(uiPropStorageType == CMDC_PARAM_DATATYPE_SYSTEMLOCATOR)
        {

            pData = CMDC_Response_Convert_String_To_Locator(parentNode, pPropId, pPropertyStr);
            if(NULL == pData)
            {
                CMDC_LOG_ERROR(("String to SysLoc Failed for propId = 0x%x",pPropId));
            }
            else
            {
                lStatus = CMDC_Response_Populate_Property(pPropId,
                                                          CMDC_PARAM_DATATYPE_SYSTEMLOCATOR,
                                                          pData,
                                                          pDataNode->pPropList);
                if( CMDC_API_STATUS_OK != lStatus)
                {
    /* Delete the locator that was created above. */
    /* Ideally it should not be done by using pData directly */
                    (void)SYSTEMLOCATOR_Delete( *((SYSTEMLOCATOR_Handle *)pData) );
                    CMDC_LOG_ERROR(("CMDC_Response_Populate_Property failed for propid -> %u", pPropId));
                }

                break;

            }

        }

/* Integer section */
        if(uiPropStorageType == CMDC_PARAM_DATATYPE_INT)
        {
            uiEnumValue = CMDC_EnumValMappingValue(pPropId, pPropertyStr);
            pData = CMDC_Response_Buffer_Manager_Set_Property_In_Buffer(CMDC_Get_Buff_Head(),
                                                                         CMDC_STORAGE_TYPE_OTHERS,
                                                                         &uiEnumValue,
                                                                         (uint16_t)sizeof(uiEnumValue));
            if(NULL == pData)
            {
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                break;
            }

            lStatus = CMDC_Response_Populate_Property(pPropId, CMDC_PARAM_DATATYPE_INT, pData, pDataNode->pPropList);

            if(CMDC_API_STATUS_OK != lStatus )
            {
                CMDC_LOG_ERROR(("CMDC_Response_Populate_Property failed for propid -> %u", pPropId));
            }
            break;
        }

/*System_lang section*/
        if(uiPropStorageType == CMDC_PARAM_DATATYPE_SYSTEMLANG)
        {
            lSyslangIso639Handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
            if(NULL != lSyslangIso639Handle)
            {
                if(SYSTEMLANG_MapIso639(pPropertyStr, lSyslangIso639Handle) != SYSTEMLANG_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLANG_MapIso639 failed"));
                    CMDC_FREE(lSyslangIso639Handle);
                    lSyslangIso639Handle = NULL;
                    break;
                }
            }
            else
            {
                    lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                    CMDC_LOG_ERROR(("CMDC_MALLOC for Syslang_Handle failed"));
                    break;
            }

            pData =  CMDC_Response_Buffer_Manager_Set_Property_In_Buffer(CMDC_Get_Buff_Head(),
                                                                         CMDC_STORAGE_TYPE_OTHERS,
                                                                         lSyslangIso639Handle,
                                                                         (uint16_t)sizeof(SYSTEMLANG_ISO639)) ;

            if(NULL == pData)
            {
                /* Set lStatus as Mem Error and free lSyslangIso639Handle*/
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_FREE(lSyslangIso639Handle);
                lSyslangIso639Handle = NULL;
            }
            else
            {
                lStatus = CMDC_Response_Populate_Property(pPropId,
                                                          CMDC_PARAM_DATATYPE_SYSTEMLANG,
                                                          pData,
                                                          pDataNode->pPropList);
            }

            CMDC_FREE(lSyslangIso639Handle);
            lSyslangIso639Handle = NULL;

        }

/* SYSTEMSTRING section */
        if(CMDC_PARAM_DATATYPE_SYSTEMSTRING == uiPropStorageType)
        {
            if( SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong(pPropertyStr,
                                                                 (uint16_t)strlen((char *)pPropertyStr),
                                                                  SYSTEMSTRING_ENCODING_UTF8,
                                                                  SYSTEMLANG_ANY,
                                                                  true,
                                                                  &lSystemStingHandle))
            {
                lStatus = CMDC_API_STATUS_FAILED;
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed for propid -> %u", pPropId));
                break;
            }


            pData =  CMDC_Response_Buffer_Manager_Set_Property_In_Buffer(CMDC_Get_Buff_Head(),
                                                                         CMDC_STORAGE_TYPE_SYSTEM_STRING,
                                                                         &lSystemStingHandle,
                                                                         (uint16_t)sizeof(SYSTEMSTRING_Handle)) ;

            if(NULL == pData)
            {
                /* Set lStatus as Mem Error and destroy the systring created above */
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            }
            else
            {

                lStatus = CMDC_Response_Populate_Property(pPropId,
                                                          CMDC_PARAM_DATATYPE_SYSTEMSTRING,
                                                          pData,
                                                          pDataNode->pPropList);
            }
            /* If status is not ok, delete the system string */
            if(CMDC_API_STATUS_OK != lStatus)
            {
                (void)SYSTEMSTRING_Destroy(lSystemStingHandle);
                CMDC_LOG_ERROR(("Failed for propid -> %u",pPropId ));
            }

        }


   /* Multiple Data type  section */
        if(CMDC_PARAM_DATATYPE_MULTIPLE == uiPropStorageType)
        {
           lStatus = CMDC_Response_Handle_Multiple_Data_type(  pPropId, pPropertyStr, pDataNode);

        }

    }while(0);

    /* To Do to call The handle storage  */
    CMDC_FN_EXIT(lStatus);

    return lStatus;
}


static SYSTEM_STATUS cmdc_storeIntegerProperty(cmdc_property_id_t pPropId, uint32_t uiEnumValue, const CMDC_Response_Data_t *pDataNode)
{
    SYSTEM_STATUS       lStatus     = CMDC_API_STATUS_OK;
    void                *pData      = NULL;

    pData = CMDC_Response_Buffer_Manager_Set_Property_In_Buffer(CMDC_Get_Buff_Head(),
                                                            CMDC_STORAGE_TYPE_OTHERS,
                                                            &uiEnumValue,
                                                            (uint16_t)sizeof(uiEnumValue));
    if(NULL == pData)
    {
        lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    }
    else
    {
        lStatus = CMDC_Response_Populate_Property(pPropId, CMDC_PARAM_DATATYPE_INT, pData, pDataNode->pPropList);
    }

    return lStatus;

}

 /*!
  * @brief
  * this function stores the property for multiple data type
  *
  * @param[in]
  * uiPropId - CMDC C property ID
  * pPropertyStr - property string
  * pDataNode - Data node
  *
  * @retval CMDC_API_STATUS_OK                   if populate property is success.
  * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in CMDC memory pool
  */

SYSTEM_STATUS CMDC_Response_Handle_Multiple_Data_type(cmdc_property_id_t pPropId, const uint8_t *pPropertyStr, const CMDC_Response_Data_t *pDataNode)
{
    SYSTEM_STATUS       lStatus     = CMDC_API_STATUS_OK;
    SYSTEMSTRING_Handle lSystemStingHandle;
    uint32_t            uiEnumValue = 0U;
    void                *pData      = NULL;

    CMDC_FN_ENTRY("CMDC_Response_Handle_Multiple_Data_type");

    switch(pPropId)
    {
        case CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE:
            {
                uiEnumValue = CMDC_EnumValMappingValue(pPropId, pPropertyStr);

                pData = CMDC_Response_Buffer_Manager_Set_Property_In_Buffer(CMDC_Get_Buff_Head(),
                                                                            CMDC_STORAGE_TYPE_OTHERS,
                                                                            &uiEnumValue,
                                                                            (uint16_t)sizeof(uiEnumValue));
                if(NULL == pData)
                {
                    lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                }
                else
                {
                    lStatus = CMDC_Response_Populate_Property(pPropId, CMDC_PARAM_DATATYPE_INT, pData, pDataNode->pPropList);
                }

                if(CMDC_API_STATUS_OK != lStatus )
                {
                    CMDC_LOG_ERROR(("CMDC_Response_Populate_Property failed for propid -> %u", pPropId));
                }


                if(CMDC_API_STATUS_OK == lStatus)
                {

                        if( SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong(pPropertyStr,
                                                     (uint16_t)strlen((char *)pPropertyStr),
                                                      SYSTEMSTRING_ENCODING_UTF8,
                                                      SYSTEMLANG_ANY,
                                                      true,
                                                      &lSystemStingHandle))
                        {
                            lStatus = CMDC_API_STATUS_FAILED;
                            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed for propid -> %u", pPropId));
                            break;
                        }


                        pData =  CMDC_Response_Buffer_Manager_Set_Property_In_Buffer(CMDC_Get_Buff_Head(),
                                                                                     CMDC_STORAGE_TYPE_SYSTEM_STRING,
                                                                                     &lSystemStingHandle,
                                                                                     (uint16_t)sizeof(SYSTEMSTRING_Handle)) ;

                        if(NULL == pData)
                        {
                            /* Set lStatus as Mem Error and destroy the systring created above */
                            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                        }
                        else
                        {

                            lStatus = CMDC_Response_Populate_Property(CMDC_API_PROPERTY_MATERIAL_S_CLASSSIFICATION_TYPE,
                                                                      CMDC_PARAM_DATATYPE_SYSTEMSTRING,
                                                                      pData,
                                                                      pDataNode->pPropList);
                        }
                        /* If status is not ok, delete the system string */
                        if(CMDC_API_STATUS_OK != lStatus)
                        {
                            (void)SYSTEMSTRING_Destroy(lSystemStingHandle);
                            CMDC_LOG_ERROR(("Failed for propid -> %u",pPropId ));
                        }
                }

                break;
            }

        case CMDC_API_PROPERTY_CLASSIFICATION_I_SORT:
            {
                uiEnumValue = CMDC_FindSortEnumValMappingValueinString(pPropId, pPropertyStr);
                lStatus = cmdc_storeIntegerProperty(pPropId, uiEnumValue, pDataNode);

                if(CMDC_API_STATUS_OK != lStatus )
                {
                    CMDC_LOG_ERROR(("CMDC_Response_Populate_Property failed for propid -> %u", pPropId));
                }

                pPropId = CMDC_API_PROPERTY_CLASSIFICATION_I_SORT_DIRECTION;
                uiEnumValue = CMDC_FindEnumValForSortDirection(pPropId, pPropertyStr);
                lStatus = cmdc_storeIntegerProperty(pPropId, uiEnumValue, pDataNode);

                if(CMDC_API_STATUS_OK != lStatus )
                {
                    CMDC_LOG_ERROR(("CMDC_Response_Populate_Property failed for propid -> %u", pPropId));
                }

                break;
            }
        default:
            CMDC_LOG_INFO(("unhandled case"));
            break;
    }


    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*!
 * @brief
 * this function stores the property
 *
 * @param[in]
 * uiPropId - CMDC C property ID
 * uiPropStorageType - property storage type
 * data - property value
 * pPropList - pointer to the property array list
 *
 * @retval CMDC_API_STATUS_OK                   if populate property is success.
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in CMDC memory pool
 */
SYSTEM_STATUS CMDC_Response_Populate_Property(cmdc_property_id_t uiPropId,
                                              uint32_t uiPropStorageType,
                                              void *data,
                                              const CMDC_Prop_Arr_t *pPropList)
{

    CMDC_Prop_Data_t *pBagData   = NULL;
    uint32_t         *pArr       = NULL;
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("CMDC_Response_Populate_Property");

    do
    {

        /* Lets get the pBag */
        pBagData = CMDC_PROPERTY_STORAGE_Get_Property_In_List(1U, pPropList, uiPropId);

        /* Assumption, the above call will only fail when no mem */
        if( NULL == pBagData)
        {
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            break;
        }

        /* No Elements in pBag */
        if( 0U == pBagData->usNumOfElem )
        {
            if(data)
            {
                pBagData->data =  data;
            }
            pBagData ->uiPropId = uiPropId;
            pBagData->usType  = (uint16_t)uiPropStorageType;
            pBagData->usNumOfElem++;

            /* Success */
            break;
        }


        if(pBagData->usNumOfElem == 1U)
        {
            pArr = (uint32_t *)CMDC_MALLOC((sizeof(uint32_t) * 2U));

            if(NULL == pArr)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                break;
            }

            pArr[0]            = (uint32_t)pBagData->data;
            pArr[1]            = (uint32_t)data;
            pBagData-> data    =  pArr;
            pBagData->usNumOfElem++;

            /* Success */
            break;
        }


        /* Array case */
        pBagData->data = (void *)CMDC_REALLOC( pBagData->data,
                                               (sizeof(uint32_t))*((uint32_t)pBagData->usNumOfElem + 1U) );

        if(NULL == pBagData->data)
        {
            /* DOUBT : should we  pBagData->usNumOfElem = 0 ?? */
            CMDC_LOG_ERROR(("CMDC_REALLOC failed"));
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            break;
        }

        *(((uint32_t *)pBagData->data) + pBagData->usNumOfElem) = (uint32_t)data;
        pBagData->usNumOfElem++;

        /* Success */

    }while(0);


    CMDC_FN_EXIT(lStatus);
    return lStatus ;
}

/*!
 * @brief
 * this function converts string value to system locator and stores if storage type of property is locator
 *
 * @param[in]
 * parentNode - parent Object
 * pPropId - property id
 * pPropertyStr - property value
 *
 * @retval CMDC_RESPONSE_MD_INTERNAL_STATUS_OK                       if sysloc stored success
 * @retval CMDC_RESPONSE_MD_INTERNAL_STATUS_ERROR                    if sysloc stored failed
 */
void *CMDC_Response_Convert_String_To_Locator(const void *parentNode, cmdc_property_id_t pPropId, uint8_t *pPropertyStr)
{
    uint32_t             uiRetStatus = CMDC_RESPONSE_MD_INTERNAL_STATUS_ERROR;
    SYSTEMLOCATOR_Handle lSysLocHandle = SYSTEMLOCATOR_NULL_HANDLE;
    void                 *pData = NULL;

    CMDC_FN_ENTRY("CMDC_Response_Convert_String_To_Locator");

    uiRetStatus = uiRetStatus; /* MISRA */
    if(Cmdc_CreateSystemLocHandle(parentNode, pPropId, pPropertyStr, &lSysLocHandle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_WARN(("Cmdc_CreateSystemLocHandle failed"));
    }
    else
    {
        /* ToDo need to check what happes for multiple properties locator */

        if(!CMDC_Get_Buff_Head())
        {
            CMDC_LOG_ERROR(("CMDC buffer manager Head is not persent "));
        }
        else if((pData =  CMDC_Response_Buffer_Manager_Set_Property_In_Buffer(CMDC_Get_Buff_Head(),
                                                                             CMDC_STORAGE_TYPE_SYSTEM_LOCATOR,
                                                                             &lSysLocHandle,
                                                                             (uint16_t)sizeof(SYSTEMLOCATOR_Handle))) == NULL)
        {
            CMDC_LOG_ERROR(("CMDC buffer manager storing  the sytemlocator Failed"));
        }
        else
        {
            uiRetStatus = CMDC_RESPONSE_MD_INTERNAL_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(uiRetStatus);
    return pData;
}
/*!
 * @brief
 * this function  allocates the memory in the property bag needed to store the actual value
 *
 * @param[in]
 * pDataNode - pointer to the response data node
 *
 * @retval CMDC_API_STATUS_OK                       if sysloc stored success
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE       if memory is unavailble in CMDC memory pool
 */
SYSTEM_STATUS CMDC_Reponse_Allocate_Property_Data(CMDC_Response_Data_t *pDataNode)
{
    uint32_t  uiTotalProps = 0U;
    uint32_t  uiId         = 0U;
    SYSTEM_STATUS  lStatus  = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("CMDC_Reponse_Allocate_Property_Data");

    uiId = CMDC_Response_Get_Total_Obj_Props(pDataNode->actualObjId,(uint32_t *)&uiTotalProps);

    if( (uiId == (uint32_t)CMDC_IDM_INVALID_PROP_ID) || (0U == uiTotalProps) )
    {
        uiTotalProps = CMDC_RESPONSE_DEFAULT_PROPERTIES;
    }

    pDataNode->pPropList = CMDC_PROPERTY_STORAGE_Create_List(uiTotalProps, &pDataNode->iNumOfPropList);

    if( NULL == pDataNode->pPropList )
    {
        CMDC_LOG_ERROR(("CMDC_PROPERTY_STORAGE_Create_List Failed"));
        lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/* Todo Need to CLean up this fuction */

SYSTEM_STATUS CMDC_Response_Object_Update(CMDC_Response_Data_t *pDataNode, void *data, int iType, uint8_t * pParentKey)
{
    CMDC_Response_Data_t *pObjDataNode  = NULL;
    CMDC_Response_Data_t *pObjRelativeDataNode = NULL;
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint8_t              *pKey = NULL;
    uint32_t             propId = 0U;
    CMDC_IDMAN_SchemaElement_t pSchemaEl = {0U, NULL};


    CMDC_FN_ENTRY("CMDC_Response_Object_Update");

    data = data;                /* MISRA */
    pParentKey = pParentKey;    /* MISRA */
    /*Todo need to check error correctly*/

    pObjDataNode = CMDC_Response_Data_Allocate_Init_Node();
    do
    {
        if(pObjDataNode == NULL)
        {
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            CMDC_LOG_ERROR(("CMDC_Response_Data_Allocate_Init_Node failed"));
            break;
        }

        if((pKey = GetObjectKey(data)) == NULL) /* misra - to be verified */
        {
            lStatus = CMDC_API_STATUS_PARSER_ERROR;
            CMDC_LOG_ERROR(("NULL Key- this should not happen at all"));
            break;
        }

        lStatus = CMDC_Response_Update_Key(pObjDataNode,pKey);
        if(lStatus != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_Response_Update_Key failed"));
            break;
        }

/* Aliasing : Changes */
/* Earlier the requirement here is to get the propId (content->media not media) */
/* populated in the pObjDataNode. Now, we use the parent Objects actual Id and  */
/* not only get the propId for the property but also fill the actual Id for     */
/* it if this property is an object intern */
            /* If property is present do nothing, we already have got the details in pObjDataNode */
        if(CMDC_API_STATUS_OK != CMDC_Response_GetID(pDataNode->actualObjId, pKey, pObjDataNode) )
        {
/* This can happen when the pkey doesnot exist in IDM */
/* pDataNode->actualObjId definitely exists at this point. */
/* So there are two possibilities, either we need to add this new pkey to IDM or treat its as Dynamic */

            propId = pDataNode->propId;

            if(CMDC_API_STATUS_OK != CMDC_IDM_GetInfoById(&pSchemaEl, propId))
            {
                CMDC_LOG_ERROR(("CMDC_IDM_GetInfoById(0x%x) failed", propId));
                break;
            }

/* check if pDataNode is dynamic by checking the propId, if yes, dont add to IDM */
/* If not, then skip this element */
            if(CMDC_IDM_PROP_TYPE_DYNAMIC_OBJECT == ((CMDC_IDMAN_ObjProperty_t *)(pSchemaEl.pElement))->uiPropType)
            {
                propId = ((CMDC_IDMAN_ObjProperty_t *)(pSchemaEl.pElement))->uiActualId;

/* The below call can fail because of many reasons.             */
/* If that happens, we need to return the error to the caller   */
                lStatus = CMDC_AddDynObjToParent( data, pKey, propId, pDataNode,pObjDataNode);

                if( CMDC_API_STATUS_OK != lStatus )
                {
                    CMDC_LOG_ERROR(("CMDC_AddDynObjToParent() Failed\n"));
                    break;
                }
            }
            else
            {
/* PORPERTY NOT PRESRENT IN IDM : return NOT SUPPORTED to caller */
/* We are not adding the new object to the schema. We need to return not ok here so that */
/* 1. the caller of this function will not try to parse this object.                     */
/* 2. Based on this status, below pObjDataNode is being freed                            */
                lStatus = CMDC_API_STATUS_NOT_SUPPORTED;
                break;
            }
        }



/* Below will happen only if everything above went as planned */
        if(iType == (int)CMDC_RESPONSE_BASE_ARRAY)
        {
              pObjDataNode->isArr = CMDC_RESPONSE_IS_ARR_VALID;
        }

/* CONCERNED ::  Why is the pNextObj being updated here ????!!!! pDataNode is that of the parent */
/* (ex:- root) and pObjDataNode is that of the child within this root. QUITE CONFUSING TO SAY THE LEAST */

        /*Create the list */
        if(pDataNode->pNextObj == NULL)
        {
            pDataNode->pNextObj = pObjDataNode;
        }
        else
        {
            pObjRelativeDataNode = CMDC_Response_Get_List_Insert_Position( pDataNode->pNextObj,
                                                                           (int)CMDC_RESPONSE_OBJLIST);
            pObjRelativeDataNode->pNextObj = pObjDataNode;
        }

    }while(0);


/* ERROR Handling */
    if(lStatus != CMDC_API_STATUS_OK)
    {
        if(pObjDataNode != NULL)
        {
            /* See if the key was populated above, if yes, free that */
            if(pObjDataNode->key != NULL)
            {
                CMDC_FREE(pObjDataNode->key);
                pObjDataNode->key = NULL;
            }
            CMDC_FREE(pObjDataNode);
            pObjDataNode = NULL;
        }
    }


    CMDC_FN_EXIT(lStatus);
    return lStatus;

}

/*!
 * @brief
 *  this function decodes and stores dynamic object
 *
 * @param[in]
 *  pKey - key string
 *  propId - property ID
 *  pDataNode - pointer to the response data node
 *  pObjDataNode - dynamic object
 *
 * @retval CMDC_API_STATUS_OK                       if storing dynamic object is success
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE       if memory is unavailble in CMDC memory pool
 */
SYSTEM_STATUS CMDC_AddDynObjToParent(const void *data ,
                                     uint8_t *pKey,
                                     uint32_t propId,
                                     CMDC_Response_Data_t *pDataNode,
                                     CMDC_Response_Data_t *pObjDataNode)
{


    uint32_t numProps = 0U;
    CMDC_IDMAN_ObjProperty_t *pDynamicProps = NULL;
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("CMDC_AddDynObjToParent");

    if( CMDC_API_STATUS_OK == CMDC_IDM_GetDynamicPropertyListById(propId,
                                                                 &pDynamicProps,
                                                                 &numProps) )
    {

        if(2U == numProps)
        {
            /* Update the dynamic object node with the correct prop ID */
            pObjDataNode->propId = pDynamicProps[1].uiPropId;
            pObjDataNode->actualObjId = pDynamicProps[1].uiActualId;

            /*Now Storing the key*/
            if(!pDataNode->pPropList)
            {
                /* Allocate memory by asking how much the object contains, else default will be allocated. */
                lStatus = CMDC_Reponse_Allocate_Property_Data(pDataNode);
                if(CMDC_API_STATUS_OK != lStatus)
                {
                    CMDC_LOG_ERROR(("CMDC_Reponse_Allocate_Property_Data "));
                }
            }

            Cmdc_ResetAllLocators();

            /* if not error happened above */
            if( CMDC_API_STATUS_OK == lStatus)
            {
                lStatus = CMDC_Response_Convert_Prop_Schema_Type_String_Storage_Type(data,
                                                                                     pDynamicProps[0].uiPropId,
                                                                                     pDynamicProps[0].uiPropStorageType,
                                                                                     pKey,
                                                                                     pDataNode);
                if( CMDC_API_STATUS_OK != lStatus)
                {
                    CMDC_LOG_ERROR(("  CMDC_Response_Convert_Prop_Schema_Type_String_Storage_Type failed "));
                }
                else
                {
                    pDataNode->iTotalProps++;
                }
            }

        }
        else    /* More than two dynamic properties, not handled at present */
        {
            lStatus = CMDC_API_STATUS_FAILED;
        }

    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;

}

/*!
 * @brief
 *  This function allocates a new Response_Data_t for the array element
 *  and populate it with the same info as that of the parent

 * @param[in]
 *  pDataNode - parent node
 *  pKey - is the property
 *
 * @retval CMDC_API_STATUS_OK                       if array update is success
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE       if memory is unavailble in CMDC memory pool
 */
SYSTEM_STATUS CMDC_Response_Array_Update(CMDC_Response_Data_t *pDataNode, void *data,uint8_t *pKey)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;

    CMDC_Response_Data_t *pArrDataNode = NULL;
    CMDC_Response_Data_t *pArrRelativeDataNode = NULL;

    CMDC_FN_ENTRY("CMDC_Response_Array_Update");

    do
    {
        data = data;

        if(pKey == NULL)
        {
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            CMDC_LOG_ERROR(("pKey == NULL"));
            break;
        }

        pArrDataNode = CMDC_Response_Data_Allocate_Init_Node();
        if(pArrDataNode == NULL)
        {
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            break;
        }


        lStatus = CMDC_Response_Update_Key(pArrDataNode, pKey);
        if(lStatus != CMDC_API_STATUS_OK)
        {
            /* Free the above allocation if update key failed */
            CMDC_FREE(pArrDataNode);
            pArrDataNode = NULL;
            break;
        }

        /* PropId and actualId same as that of parent (Array) */
        pArrDataNode->propId        = pDataNode->propId;
        pArrDataNode->actualObjId   = pDataNode->actualObjId;

        /* Now insert in the parent Node given by pDataNode */
        if(pDataNode->pNextArrElmt == NULL)
        {
            pDataNode->pNextArrElmt = pArrDataNode;
        }
        else
        {
            pArrRelativeDataNode = CMDC_Response_Get_List_Insert_Position( pDataNode->pNextArrElmt,
                                                                           (int)CMDC_RESPONSE_ARRLIST);
            pArrRelativeDataNode->pNextArrElmt = pArrDataNode;
        }


    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief
 *  This function populates integer property
 *
 * @param[in]
 *  pIvalue - pointer to inger value
 *  propId - propertyId
 *  pDataNode - parent object
 *
 * @retval CMDC_API_STATUS_OK                       if property storage is success
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE       if memory is unavailble in CMDC memory pool
 */
static SYSTEM_STATUS CMDC_Response_PropertyBag_Update_Int(int32_t *pIvalue,uint32_t pPropId, CMDC_Response_Data_t *pDataNode)
{
    void *pData = NULL;
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;

    CMDC_FN_ENTRY("CMDC_Response_PropertyBag_Update_Int");

    pDataNode = pDataNode; /* MISRA */
    pData =  CMDC_Response_Buffer_Manager_Set_Property_In_Buffer(CMDC_Get_Buff_Head(),
                                                                 CMDC_STORAGE_TYPE_OTHERS,
                                                                 pIvalue,
                                                                 (uint16_t)sizeof(int));
    if(pData)
    {
        lStatus = CMDC_Response_Populate_Property(pPropId,
                                                  CMDC_PARAM_DATATYPE_INT,
                                                  pData, pDataNode->pPropList);

        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_LOG_ERROR(("CMDC_Response_Populate_Property failed for propid -> %u", pPropId));
        }

    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}



int32_t CMDC_Response_ChildObject_Update(CMDC_Response_Data_t *pDataNode )
{
    CMDC_Response_Data_t *pChildObjectDataNode ;
    int32_t                  ret_status = 1;


    CMDC_FN_ENTRY("CMDC_Response_ChildObject_Update");

    pChildObjectDataNode = CMDC_Response_Data_Allocate_Init_Node();

    do
    {
        if(pChildObjectDataNode == NULL)
        {
            return 0;
        }

        CMDC_Response_Update_Key(pChildObjectDataNode,pDataNode->key);
        pChildObjectDataNode->propId = pDataNode->propId;
        pDataNode->pChildObjList = pChildObjectDataNode; /* Need to coment of belw neds to be updated */
/* Aliasing Change */
        pChildObjectDataNode->actualObjId = pDataNode->actualObjId;

        #if 0
        if((pChildObjectDataNode->propId = CMDC_Response_Get_Total_Obj_Props(pChildObjectDataNode ->key , NULL,&uiTotalPropsInSchema ) ) != CMDC_IDM_INVALID_PROP_ID )
        {
            if(uiTotalPropsInSchema)
            {
            /*Allocate memory and create property Array */
            CMDC_LOG_INFO(("The total value got from IDM for this object [%s] = [%d]", pChildObjectDataNode->key, uiTotalPropsInSchema));
            }
            else
            {
            CMDC_LOG_INFO(("The total value got from IDM for this object [%s] = [%d]",pChildObjectDataNode->key, uiTotalPropsInSchema));
            }

            pDataNode->pChildObjList = pChildObjectDataNode;
        }
        #endif

    }while(0);


#if 0
    pArrDataNode ->propId = 10000;
    if((pKey = GetObjectKey(data)) )
    {
        strncpy(pArrDataNode -> key,pKey, 50 );
    }
    else
    {
        strncpy(pArrDataNode -> key, "NULL", 50);
    }

    if(pDataNode -> pNextArrElmt == NULL)
    {
        pDataNode -> pNextArrElmt = pArrDataNode;

    }
    else
    {
        pArrRelativeDataNode            =   CMDC_Response_Get_List_Insert_Position( pDataNode -> pNextArrElmt, CMDC_RESPONSE_ARRLIST);
        pArrRelativeDataNode -> pNextArrElmt        =   pArrDataNode;


    }
#endif

    CMDC_FN_EXIT(ret_status);
    return ret_status;
}

CMDC_Response_Data_t * CMDC_Response_Get_List_Insert_Position(CMDC_Response_Data_t *pNode, int iListType)
{
    CMDC_Response_Data_t *pMove, *pRelative = NULL;

    CMDC_FN_ENTRY("CMDC_Response_Get_List_Insert_Position");

    pMove = pNode;

    if(iListType == (int)CMDC_RESPONSE_ARRLIST)
    {
        if(pMove->pNextArrElmt)
        {
            while(NULL != (pRelative = pMove ->pNextArrElmt))
            {
                pMove = pRelative;
            }
            pRelative = pMove;
        }
        else
        {
            pRelative = pMove;
        }
    }
    else if(iListType == (int)CMDC_RESPONSE_OBJLIST)
    {
        if(pMove->pNextObj)
        {
            while(NULL != (pRelative = pMove ->pNextObj))
            {
                pMove = pRelative;
            }
            pRelative = pMove;

        }
        else
        {
            pRelative = pMove;
        }
    }
    else
    {
        /* MISRA */
    }
    return pRelative;
}


CMDC_Response_Data_t * CMDC_Response_Data_Allocate_Init_Node(void)
{
    CMDC_Response_Data_t *pDataNode = NULL;

    CMDC_FN_ENTRY("CMDC_Response_Data_Allocate_Init_Node");

    pDataNode = (CMDC_Response_Data_t *)CMDC_MALLOC(sizeof(*pDataNode));

    if(pDataNode)
    {
        pDataNode ->pNextArrElmt = NULL;
        pDataNode ->propId = 0xFFFFFFFF;
        pDataNode->actualObjId = CMDC_IDM_INVALID_PROP_ID;
        pDataNode ->isArr  = CMDC_RESPONSE_IS_ARR_NOT_VALID;
        pDataNode ->iNumOfPropList = 0U;
        pDataNode ->pPropList = NULL;
        pDataNode ->pNextObj = NULL;
        pDataNode->key      = NULL;
        pDataNode ->iTotalProps = 0;
        pDataNode ->pChildObjList = NULL;
    }
    else
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC failed"));

    }
    return pDataNode;
}

void  CMDC_Response_Free_Element(CMDC_Response_Data_t **pFreeNode)
{

    uint8_t j = 0U;
    uint8_t i = 0U;
    CMDC_Prop_Data_t *pTempPropData = NULL;

    CMDC_FN_ENTRY("CMDC_Response_Free_Element");

    if(*pFreeNode)
    {
        if((*pFreeNode)->pPropList)
        {
            /* For each propBag in each of the propList, free mem allocated */
            for(j=0U;j<(*pFreeNode)->iNumOfPropList;j++)
            {
                if((*pFreeNode)->pPropList[j].pPropBag)
                {
                    for(i = 0U; i < (*pFreeNode)->pPropList[j].iTotalElem; i++)
                    {
                        pTempPropData = &((*pFreeNode)->pPropList[j].pPropBag[i + 1]);
                        if((NULL != pTempPropData) && (pTempPropData->usNumOfElem > 1))
                        {
                            CMDC_FREE(pTempPropData->data);
                            pTempPropData->data = NULL;
                        }
                    }
                    CMDC_FREE((*pFreeNode)->pPropList[j].pPropBag);
                    (*pFreeNode)->pPropList[j].pPropBag = NULL;
                }
            }

            /* Now free the propList itself */
            CMDC_FREE((*pFreeNode)->pPropList);
            (*pFreeNode)->pPropList = NULL;
        }
        if( (*pFreeNode)->key )
        {
            CMDC_FREE((*pFreeNode)->key);
            (*pFreeNode)->key = NULL;
        }
        CMDC_FREE(*pFreeNode);
        *pFreeNode = NULL;
    }

}
/* This will Free the Object */
void CMDC_Response_Free_Objects(CMDC_Response_Data_t *pObject, unsigned int uiIsArrElem)
{
    if(pObject == NULL)
    {
        return;
    }
    if((pObject ->pNextObj != NULL) && (uiIsArrElem != CMDC_RESPONSE_IS_ARR_ELEM_TRUE)   )
    {
        CMDC_Response_Free_Objects(pObject->pNextObj, CMDC_RESPONSE_IS_ARR_ELEM_FALSE);
    }

    if( (pObject ->isArr) || (uiIsArrElem == CMDC_RESPONSE_IS_ARR_ELEM_TRUE))
    {
        if((uiIsArrElem == CMDC_RESPONSE_IS_ARR_ELEM_TRUE) && (pObject->pNextObj) )
        {
            CMDC_Response_Free_Objects(pObject->pNextObj, CMDC_RESPONSE_IS_ARR_ELEM_FALSE);
        }

        if(pObject->pNextArrElmt != NULL)
        {
            CMDC_Response_Free_Objects(pObject->pNextArrElmt, CMDC_RESPONSE_IS_ARR_ELEM_TRUE);
        }

    }
    else if (pObject->pChildObjList != NULL)
    {
        CMDC_Response_Free_Objects(pObject->pChildObjList, CMDC_RESPONSE_IS_ARR_ELEM_FALSE);
    }
    else
    {
        /* MISRA */
    }

    CMDC_Response_Free_Element(&pObject);
    return;

}

static SYSTEM_STATUS Cmdc_ResponseMgr_Clone_Property(CMDC_Response_Buffer_Manager_Head_t *pCloneBuffHead, CMDC_Prop_Data_t *pSrcPropBag, uint32_t uiIndex,
                                                     const CMDC_Prop_Arr_t *pDestPropList, bool isStoringInBufferNeeded)
{
    SYSTEM_STATUS        lStatus = CMDC_API_STATUS_OK;
    void                 *data = NULL;
    uint32_t             uiStorageSize = 0U;
    SYSTEMSTRING_Handle  clonedString;
    SYSTEMLOCATOR_Handle clonedLocator;
    SYSTEMSTRING_Handle  *srcSystemString;
    SYSTEMSTRING_Handle  *pArr = NULL;
    CMDC_Response_Storage_Type_t storageType = CMDC_STORAGE_TYPE_OTHERS;

    CMDC_FN_ENTRY(("Cmdc_ResponseMgr_Clone_Property"));

    pSrcPropBag = pSrcPropBag; /* MISRA */
    data = pSrcPropBag->data;
    switch(pSrcPropBag->usType)
    {
        case CMDC_PARAM_DATATYPE_BOOL:
            uiStorageSize = sizeof(CMDC_API_Boolean_Type_t);
            break;

        case CMDC_PARAM_DATATYPE_INT:
            uiStorageSize = sizeof(uint32_t);
            break;

        case CMDC_PARAM_DATATYPE_SYSTEMSTRING:
            if(pSrcPropBag->usNumOfElem > 1)
            {
                pArr = (SYSTEMSTRING_Handle *)pSrcPropBag->data;
                srcSystemString = (*(pArr + uiIndex));
            }
            else
            {
                srcSystemString = (SYSTEMSTRING_Handle *)pSrcPropBag->data;
            }
            if(SYSTEMSTRING_Clone(*srcSystemString, &clonedString) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_Clone failed"));
            }
            else
            {
                data = (void *)&clonedString;
                uiStorageSize = sizeof(SYSTEMSTRING_Handle);
                storageType = CMDC_STORAGE_TYPE_SYSTEM_STRING;
            }
            break;

        case CMDC_PARAM_DATATYPE_SYSTEMLOCATOR:
            if(SYSTEMLOCATOR_Clone(*((SYSTEMLOCATOR_Handle *)pSrcPropBag->data + uiIndex), &clonedLocator) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_Clone failed"));
            }
            else
            {
                data = (void *)&clonedLocator;
                uiStorageSize = sizeof(SYSTEMLOCATOR_Handle);
                storageType = CMDC_STORAGE_TYPE_SYSTEM_LOCATOR;
            }
            break;

        case CMDC_PARAM_DATATYPE_SYSTEMLANG:
            uiStorageSize = sizeof(SYSTEMLANG_ISO639);
            break;

        case CMDC_PARAM_DATATYPE_SYSTEMTIME:
            uiStorageSize = sizeof(SYSTEMTIME_TIMEDATE);
            break;

        case CMDC_PARAM_DATATYPE_INT64:
            uiStorageSize = sizeof(xuint64_t);
            break;

        default:
            break;
    }

    if(uiStorageSize != 0U)
    {
        if(isStoringInBufferNeeded == true)
        {
            data = CMDC_Response_Buffer_Manager_Set_Property_In_Buffer(pCloneBuffHead,
                                                                       storageType,
                                                                       data,
                                                                       (uint16_t)uiStorageSize);
        }

        if(NULL != data)
        {
            lStatus = CMDC_Response_Populate_Property(pSrcPropBag->uiPropId,
                                                  (uint32_t)pSrcPropBag->usType,
                                                  data,
                                                  pDestPropList);
        }
        else
        {
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }

    return lStatus;
}
static SYSTEM_STATUS Cmdc_Response_Pb_Clone_PropertyList(CMDC_Response_Buffer_Manager_Head_t *pCloneBuffHead, CMDC_Response_Data_t *pSrcObj, CMDC_Response_Data_t *pDestObj)
{
    SYSTEM_STATUS lStatus   = CMDC_API_STATUS_OK;
    uint32_t      uiIndex2, uiIndex3;
    void          *data = NULL;
    CMDC_Prop_Arr_t *pSrcPropList;
    CMDC_Prop_Arr_t *pDestPropList;

    CMDC_FN_ENTRY("Cmdc_Response_Pb_Clone_PropertyList");

    data = data;
    pSrcObj = pSrcObj;

    pDestObj->iNumOfPropList = pSrcObj->iNumOfPropList;

    do
    {
        if(pDestObj->iNumOfPropList == 0U)
        {
            break;
        }

        pDestObj->pPropList = CMDC_PROPERTY_STORAGE_Create_List(pSrcObj->pPropList[0].iTotalElem, &(pDestObj->iNumOfPropList));
        if(pDestObj->pPropList == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_PROPERTY_STORAGE_Create_List failed"));
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            break;
        }

        pSrcPropList = &pSrcObj->pPropList[0];
        pDestPropList = &pDestObj->pPropList[0];

        pDestPropList->iTotalElem = pSrcObj->pPropList[0].iTotalElem;

        for(uiIndex2 = 0U; uiIndex2 <= (uint32_t)pDestPropList->iTotalElem; uiIndex2++)
        {
            data = pSrcPropList->pPropBag[uiIndex2].data;

            if(pSrcPropList->pPropBag[uiIndex2].usNumOfElem != 0U)
            {
                if(pSrcPropList->pPropBag[uiIndex2].usNumOfElem > 1U)
                {
                    for(uiIndex3 = 0U; uiIndex3 < pSrcPropList->pPropBag[uiIndex2].usNumOfElem; uiIndex3++)
                    {
                        if(CMDC_API_STATUS_OK != Cmdc_ResponseMgr_Clone_Property(pCloneBuffHead,
                                                                                 &(pSrcPropList->pPropBag[uiIndex2]),
                                                                                 uiIndex3,
                                                                                 pDestPropList,
                                                                                 true))
                        {
                            return CMDC_API_STATUS_FAILED; /* break wont help since there are two nested loops */
                        }
                    }
                }
                else
                {
                    lStatus = Cmdc_ResponseMgr_Clone_Property(pCloneBuffHead,
                                                              &(pSrcPropList->pPropBag[uiIndex2]),
                                                              0U,
                                                              pDestPropList,
                                                              true);
                    if(lStatus != CMDC_API_STATUS_OK)
                    {
                        break; /* This will break out of for loop and since it is last statement in while loop it also comes out of while loop */
                    }
                }
            }
        }
    } while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_ResponseMgr_Clone_Object_Int(CMDC_Response_Buffer_Manager_Head_t *pCloneBuffHead,
                                                       CMDC_API_Object_Handle object_handle,
                                                       CMDC_API_Object_Handle *cloned_object_handle,
                                                       bool isNextArrElemValid)
{
    SYSTEM_STATUS        lStatus   = CMDC_API_STATUS_FAILED;
    CMDC_Response_Data_t *pObj = NULL;
    CMDC_Response_Data_t *pClonedObj = NULL;

    CMDC_FN_ENTRY("Cmdc_ResponseMgr_Clone_Object_Int");

    do
    {
        pObj = (CMDC_Response_Data_t *)object_handle;

        pClonedObj = CMDC_Response_Data_Allocate_Init_Node();
        if(pClonedObj == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_Response_Data_Allocate_Init_Node failed"));
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            break;
        }

        /*copying static properties*/
        pClonedObj->propId = pObj->propId;
        pClonedObj->actualObjId = pObj->actualObjId;
        pClonedObj->isArr = pObj->isArr;
        pClonedObj->iTotalProps = pObj->iTotalProps;
        if(pObj->key != NULL)
        {
            pClonedObj->key = CMDC_MALLOC((strlen((const char *)pObj->key) + 1U));
            if(pClonedObj->key != NULL)
            {
                strcpy((char *)pClonedObj->key,(const char *)pObj->key);
            }
            else
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                break;
            }
        }

        /*cloning the property list*/
        lStatus = Cmdc_Response_Pb_Clone_PropertyList(pCloneBuffHead, pObj, pClonedObj);

        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_LOG_ERROR(("Cmdc_Response_Pb_Clone_PropertyList failed"));
            break;
        }

        /*Cloning Next Array Element*/
        if((pObj->pNextArrElmt != NULL) && (isNextArrElemValid == true))
        {
            if(Cmdc_ResponseMgr_Clone_Object_Int(pCloneBuffHead, (CMDC_API_Object_Handle)(pObj->pNextArrElmt), (CMDC_API_Object_Handle *)&(pClonedObj->pNextArrElmt), true) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_ResponseMgr_Clone_Object_Int failed for next array element", pObj->pNextArrElmt));
                break;
            }
        }

        /*Cloning Next object*/
        if(pObj->pNextObj != NULL)
        {
            if(Cmdc_ResponseMgr_Clone_Object_Int(pCloneBuffHead, (CMDC_API_Object_Handle)pObj->pNextObj,(CMDC_API_Object_Handle*)&(pClonedObj->pNextObj), true)  != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_ResponseMgr_Clone_Object_Int failed for next object", pObj->pNextArrElmt));
                break;
            }
        }

        /*Cloning Child List Element*/
        if(pObj->pChildObjList != NULL)
        {
            if(Cmdc_ResponseMgr_Clone_Object_Int(pCloneBuffHead, (CMDC_API_Object_Handle)pObj->pChildObjList,(CMDC_API_Object_Handle*)&(pClonedObj->pChildObjList), true) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_ResponseMgr_Clone_Object_Int failed for child object", pObj->pNextArrElmt));
                break;
            }
        }

        lStatus = CMDC_API_STATUS_OK;

    }while(0);

    *cloned_object_handle = (CMDC_API_Object_Handle)pClonedObj;

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_ResponseMgr_Clone_Object(CMDC_API_Object_Handle object_handle, CMDC_API_Object_Handle *cloned_object_handle)
{
    SYSTEM_STATUS        lStatus   = CMDC_API_STATUS_OK;
    CMDC_Response_Buffer_Manager_Head_t *pCloneBuffHead = NULL;
    CMDC_Response_Buffer_Manager_Response_Size_t pRespBufferSize[3] = {
                                                                       {CMDC_STORAGE_TYPE_SYSTEM_STRING, 250U},
                                                                       {CMDC_STORAGE_TYPE_SYSTEM_LOCATOR, 250U},
                                                                       {CMDC_STORAGE_TYPE_OTHERS, 250U}
                                                                      };
    CMDC_FN_ENTRY("CMDC_ResponseMgr_Clone_Object");

    /*TODO: Need to caluculate how much memory is needed*/
    lStatus = CMDC_Response_Buffer_Manager_Create_Response_Buffers((uint16_t)3U, pRespBufferSize, &pCloneBuffHead);
    if(lStatus != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_Response_Buffer_Manager_Create_Response_Buffers failed"));
    }
    else
    {
        lStatus = Cmdc_ResponseMgr_Clone_Object_Int(pCloneBuffHead, object_handle, cloned_object_handle, false);
        if(lStatus != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_ResponseMgr_Clone_Object_Int failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            if(Cmdc_ResponseMgr_AddResponse(*cloned_object_handle, 0U, pCloneBuffHead) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_ResponseMgr_AddResponse failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }

        if(lStatus != CMDC_API_STATUS_OK)
        {
            CMDC_Response_Free_Objects((CMDC_Response_Data_t *)(*cloned_object_handle), 0U);
            (void)CMDC_Response_Buffer_Manager_Destroy_Response_Buffers(pCloneBuffHead);
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_ResponseMgr_Destroy_Object(CMDC_API_Client_Handle clientHdl,
                                              CMDC_API_Object_Handle object_handle)
{
    SYSTEM_STATUS        lStatus   = CMDC_API_STATUS_OK;
    CMDC_Response_Data_t *pObj = NULL;
    CMDC_Response_Node_t *pResponseNode;
    SYSTEMUTIL_DLIST_ListNode_t lNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    CMDC_FN_ENTRY("CMDC_ResponseMgr_Destroy_Object");

    pObj = (CMDC_Response_Data_t *)object_handle;

    CMDC_Response_Free_Objects((CMDC_Response_Data_t *)object_handle, (unsigned int)pObj->isArr); /* Only change b/w the Response destroy. Should be put in one function */

    lNode = SYSTEMUTIL_DLIST_First(f_responsemgr_responseList);

    while(lNode != NULL)
    {
        if((pResponseNode = (CMDC_Response_Node_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }

        else if(object_handle == pResponseNode->responseHandle)/*MISRA*/
        {

            if (SYSTEMUTIL_DLIST_Remove(f_responsemgr_responseList, lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
            }
            else
            {
                f_numOfResponses--;
            }

            if (SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
            }

            if(CMDC_Response_Buffer_Manager_Destroy_Response_Buffers(pResponseNode->pResponseBufferHead) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_WARN(("CMDC_BUFFER_MGR_Destroy_Response_Buffers failed"));
            }

            CMDC_FREE(pResponseNode);
            pResponseNode = NULL;
            break; /* Deleted the response buffer - will come out of the loop */


        }
        else
        {
        /*MISRA*/
        }
        lNode = SYSTEMUTIL_DLIST_Next(f_responsemgr_responseList, lNode);
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/*!
 * @brief
 * This function returns either key or value that is being stored at the present context in dynamic key value pair
 *
 * @param[in]
 * uiIndex - index 0 : Key 1 : Value
 * key - key string
 * value - Value String
 *
 * @param[out]
 * sKeyOrValue - key or value string depending on index.
 *
 * @retval CMDC_API_STATUS_OK                   if succes.
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in CMDC memory pool
 */
static SYSTEM_STATUS CMDC_Response_Check_Dynamic_Key_Value(uint32_t uiIndex, const uint8_t *key, const uint8_t *value, uint8_t **sKeyOrValue)
{

    uint32_t lLen = 0U;
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;

    CMDC_FN_ENTRY("CMDC_Response_Check_Dynamic_Key_Value");

    do
    {
        if(uiIndex == 0U)
        {
            if(NULL != key)
            {
                lLen = (uint32_t)(strlen((char *)key) + 1U);
                *sKeyOrValue = CMDC_MALLOC(lLen);
                if(NULL == *sKeyOrValue)
                {
                    CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                    break;
                }
                memset(*sKeyOrValue, 0, (size_t)lLen);
                strcpy((char *)*sKeyOrValue, (char *)key);
                lStatus = CMDC_API_STATUS_OK;
                break;
            }
            else
            {
                CMDC_LOG_ERROR(("key is NULL"));
                break;
            }
        }

        if(uiIndex == 1U)
        {
            if(NULL != value)
            {
                lLen = (uint32_t)(strlen((char *)value) + 1U);
                *sKeyOrValue = CMDC_MALLOC(lLen);
                if(NULL == *sKeyOrValue)
                {
                    CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                    break;
                }
                memset(*sKeyOrValue, 0, (size_t)lLen);
                strcpy((char *)*sKeyOrValue, (char *)value);
                lStatus = CMDC_API_STATUS_OK;
                break;
            }
            else
            {
                CMDC_LOG_ERROR(("value is NULL"));
                break;
            }
        }

    }while(0);

    CMDC_FN_EXIT(lStatus);
    return(lStatus);

}

#if 0
void CMDC_Response_Print_Element(CMDC_Response_Data_t *pObject)
{
    CMDC_FN_ENTRY("CMDC_Response_Print_Element");
    CMDC_LOG_INFO(("The Object  key  is  -> %s", pObject->key));
    CMDC_LOG_INFO(("The  number of properties   is  -> %d", pObject->iTotalProps));
    #if 0
    if(pObject->pPropList)
    {
        int32_t     iLoopVar = 0;
        CMDC_LOG_INFO(("The  total number of bags   -> %d", pObject->pPropList->iTotalElem));
        for(iLoopVar = 0; iLoopVar < pObject->pPropList->iTotalElem; iLoopVar++)
            if(pObject->pPropList->pPropBag[iLoopVar].usNumOfElem > 0)
            {
                CMDC_LOG_INFO(("The Illop var is -> %d",iLoopVar));
                CMDC_LOG_INFO(("The  total number of element for that bag  -> %d and propid -> %x and only propid -> %d",
                pObject->pPropList->pPropBag[iLoopVar].usNumOfElem ,pObject->pPropList->pPropBag[iLoopVar].uiPropId, CMDC_API_GET_PROPERTY_ID(pObject->pPropList->pPropBag[iLoopVar].uiPropId )));
            }

    }
    else
    {
        CMDC_LOG_ERROR(("The pPropList is nULL while printing for the object -> %s", pObject->key));
    }
    #endif
    /* CMDC_LOG_INFO(("The  number of item  is  -> %d", pObject->iTotalProps)); */
}
#endif

#if 0
static SYSTEM_STATUS CMDC_Response_Cmdc_GetStringFromHandle(SYSTEMSTRING_Handle hdl, uint8_t **string);
static void CMDC_Response_Print_SystemString(SYSTEMSTRING_Handle hdl);


static void CMDC_Response_Print_SystemString(SYSTEMSTRING_Handle hdl)
{
    uint8_t *lTempStr;

      CMDC_FN_ENTRY("CMDC_Response_Print_SystemString");

    if(CMDC_Response_Cmdc_GetStringFromHandle(hdl, &lTempStr) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
    }
    else
    {
        CMDC_LOG_ERROR(("systemstring -> %s", lTempStr));
        free(lTempStr);
    }


}

static SYSTEM_STATUS CMDC_Response_Cmdc_GetStringFromHandle(SYSTEMSTRING_Handle hdl, uint8_t **string)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint32_t        lBytelength = 0U, lActualLength = 0U;
    uint8_t         *lStr = NULL;


    CMDC_FN_ENTRY("CMDC_Response_Cmdc_GetStringFromHandle");


    if (SYSTEMSTRING_GetByteLength(hdl, SYSTEMSTRING_ENCODING_UTF8, &lBytelength) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMSTRING_GetByteLength failed"));
    }
    else if (lBytelength == 0)
    {
        CMDC_LOG_ERROR(("String is NULL"));
    }
    else
    {
        if ((lStr = (uint8_t*)malloc((lBytelength + 1))) == NULL)
        {
            CMDC_LOG_ERROR(("malloc failed; size = %d", (lBytelength + 1)));
        }
        else
        {
            if (SYSTEMSTRING_GetBytes(hdl, SYSTEMSTRING_ENCODING_UTF8, lBytelength, &lActualLength, lStr) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_GetBytes failed"));
            }
            else
            {
                if(*(lStr + lActualLength) != '\0')
                {
                    *(lStr + lActualLength) = '\0';
                }
                *string = lStr;
                lStatus = CMDC_API_STATUS_OK;
            }
        }
    }

    return lStatus;
}
#endif

#if 0 /* Yathish Don't remove thsi function even if it is commented */
void CMDC_Response_Print_Element(CMDC_Response_Data_t *pObject)
{

    SYSTEMSTRING_Handle     *pStringHandle     = NULL;
    SYSTEMLOCATOR_Handle    *pSysLocHandle     = NULL;
    CMDC_API_Boolean_Type_t *pBool    = NULL;
    uint32_t                *pUint32        = NULL;
/*  xuint64_t            *pUint64  = NULL; */
    double              *pUint64  = NULL;
  #define   CMDC_TEST_MAX_SYSLOC_STRING_SIZE 128
   uint8_t  lContentId[CMDC_TEST_MAX_SYSLOC_STRING_SIZE] = {0};
   uint8_t  lContentInstanceId[CMDC_TEST_MAX_SYSLOC_STRING_SIZE] = {0}  ;

    CMDC_FN_ENTRY("CMDC_Response_Print_Element");
    CMDC_LOG_INFO(("The Object  key  is  -> %s", pObject->key));
    CMDC_LOG_INFO(("The  number of properties   is  -> %d", pObject->iTotalProps));
    #if 1
    if(pObject->pPropList)
    {
        int32_t     iLoopVar = 0;
        CMDC_LOG_INFO(("The  total number of bags   -> %d", pObject->pPropList->iTotalElem));
        for(iLoopVar = 0; iLoopVar <= pObject->pPropList->iTotalElem; iLoopVar++)
            if(pObject->pPropList->pPropBag[iLoopVar].usNumOfElem > 0)
            {
                CMDC_LOG_INFO(("The Illop var is -> %d",iLoopVar));
                CMDC_LOG_INFO(("The  total number of element for that bag  -> %d and propid -> %x and only propid -> %d",
                pObject->pPropList->pPropBag[iLoopVar].usNumOfElem ,pObject->pPropList->pPropBag[iLoopVar].uiPropId, CMDC_API_GET_PROPERTY_ID(pObject->pPropList->pPropBag[iLoopVar].uiPropId )));

                CMDC_LOG_INFO(("The  type  -> %d  only propid -> %d",
                pObject->pPropList->pPropBag[iLoopVar].usType,CMDC_API_GET_PROPERTY_ID(pObject->pPropList->pPropBag[iLoopVar].uiPropId )));
                if(pObject->pPropList->pPropBag[iLoopVar].usType != CMDC_PARAM_DATATYPE_UNDEFINED )
                    {
#if 1
                        switch((pObject->pPropList->pPropBag[iLoopVar].usType))
                        {
                            case CMDC_PARAM_DATATYPE_BOOL :
                                CMDC_LOG_INFO(("Type Bool CMDC_PARAM_DATATYPE_BOOL -> %d", CMDC_API_GET_PROPERTY_ID(pObject->pPropList->pPropBag[iLoopVar].uiPropId )));
                                pBool = (CMDC_API_Boolean_Type_t *)pObject->pPropList->pPropBag[iLoopVar].data;
                                CMDC_LOG_INFO(("CMDC_PARAM_DATATYPE_BOOL = %d",*pBool));
                                break;
                            case CMDC_PARAM_DATATYPE_INT:
                                CMDC_LOG_INFO(("Type  CMDC_PARAM_DATATYPE_INT -> %d", CMDC_API_GET_PROPERTY_ID(pObject->pPropList->pPropBag[iLoopVar].uiPropId )));
                                pUint32 = (uint32_t *)pObject->pPropList->pPropBag[iLoopVar].data;
                                CMDC_LOG_INFO(("CMDC_PARAM_DATATYPE_INT = %u",*pUint32));
                                break;

                            case CMDC_PARAM_DATATYPE_OBJECT:
                                CMDC_LOG_INFO(("Type CMDC_PARAM_DATATYPE_OBJECT -> %d",CMDC_API_GET_PROPERTY_ID(pObject->pPropList->pPropBag[iLoopVar].uiPropId )));
                                break;

                            case CMDC_PARAM_DATATYPE_SYSTEMSTRING:
                                CMDC_LOG_INFO(("Type CMDC_PARAM_DATATYPE_SYSTEMSTRING  -> %d",CMDC_API_GET_PROPERTY_ID(pObject->pPropList->pPropBag[iLoopVar].uiPropId )));
                                if(pObject->pPropList->pPropBag[iLoopVar].usNumOfElem > 1  &&  iLoopVar)
                                {
                                    uint32_t *uiIndexArr;
                                    uint32_t    uiLoopVar;
                                    void *pArrData;
                                    uiIndexArr = (uint32_t *)pObject->pPropList->pPropBag[iLoopVar].data;

                                     CMDC_LOG_INFO(("pObject->pPropList->pPropBag[iLoopVar].data = %p", pObject->pPropList->pPropBag[iLoopVar].data));

                                    for(uiLoopVar = 0; uiLoopVar < pObject->pPropList->pPropBag[iLoopVar].usNumOfElem; uiLoopVar++)
                                    {
                                        CMDC_LOG_INFO(("Type CMDC_PARAM_DATATYPE_SYSTEMSTRING IN ARAAY INDEX -> %d",uiLoopVar));
                                        pArrData = (uint32_t)(*(uiIndexArr + uiLoopVar));
                                        pStringHandle = (SYSTEMSTRING_Handle *)pArrData;
                                        CMDC_Response_Print_SystemString(*pStringHandle);
                                    }
                                }
                                else
                                {
                                    CMDC_LOG_INFO(("Type CMDC_PARAM_DATATYPE_SYSTEMSTRING  single string "));
                                    pStringHandle = (SYSTEMSTRING_Handle *)pObject->pPropList->pPropBag[iLoopVar].data;
                                    CMDC_Response_Print_SystemString(*pStringHandle);
                                }
                                break;

                            case CMDC_PARAM_DATATYPE_SYSTEMLOCATOR:
                                CMDC_LOG_INFO(("Type CMDC_PARAM_DATATYPE_SYSTEMLOCATOR-> %d",CMDC_API_GET_PROPERTY_ID(pObject->pPropList->pPropBag[iLoopVar].uiPropId )));
                                pSysLocHandle = (SYSTEMLOCATOR_Handle *)pObject->pPropList->pPropBag[iLoopVar].data;

                                switch(CMDC_API_GET_PROPERTY_ID(pObject->pPropList->pPropBag[iLoopVar].uiPropId ))
                                {
                                    case 1:
                                        SYSTEMLOCATOR_GetStringProperty(*pSysLocHandle,SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                        CMDC_TEST_MAX_SYSLOC_STRING_SIZE,
                                            lContentId);
                                        CMDC_LOG_INFO(("The sysloc value  CRID is -> %s",lContentId ));
                                        break;
                                    case 6:
                                        SYSTEMLOCATOR_GetStringProperty(*pSysLocHandle,SYSTEMLOCATOR_PROPID_S_IMI_URI,
                                        CMDC_TEST_MAX_SYSLOC_STRING_SIZE,
                                            lContentInstanceId);
                                        CMDC_LOG_INFO(("The sysloc value IMI is -> %s",lContentInstanceId ));
                                        break;
                                    default:
                                        CMDC_LOG_INFO(("The sysloc value is coming to default"));
                                }
                                break;

                            case CMDC_PARAM_DATATYPE_SYSTEMLANG:
                                CMDC_LOG_INFO(("Type CMDC_PARAM_DATATYPE_SYSTEMLANG-> %d",CMDC_API_GET_PROPERTY_ID(pObject->pPropList->pPropBag[iLoopVar].uiPropId )));
                                CMDC_Response_Print_SystemString(*pStringHandle);
                                break;

                            case CMDC_PARAM_DATATYPE_SYSTEMTIME:
                                CMDC_LOG_INFO(("Type CMDC_PARAM_DATATYPE_SYSTEMTIME-> %d",CMDC_API_GET_PROPERTY_ID(pObject->pPropList->pPropBag[iLoopVar].uiPropId )));
                                pUint32 = (uint32_t *)pObject->pPropList->pPropBag[iLoopVar].data;
                                CMDC_LOG_INFO(("CMDC_PARAM_DATATYPE_SYSTEMTIME = %u",*pUint32));
                                break;
                            case CMDC_PARAM_DATATYPE_INT64:
                                CMDC_LOG_INFO(("Type CMDC_PARAM_DATATYPE_INT64-> %d",CMDC_API_GET_PROPERTY_ID(pObject->pPropList->pPropBag[iLoopVar].uiPropId )));
                                pUint64 = (double *)pObject->pPropList->pPropBag[iLoopVar].data;
                                pUint32 = (uint32_t*)pObject->pPropList->pPropBag[iLoopVar].data;
                                CMDC_LOG_INFO(("CMDC_PARAM_DATATYPE_INT64 = %lld and integer %d",*pUint64,*pUint32));
                                break;
                            }
                        #endif
                    }
                }
    }
    else
    {
        CMDC_LOG_ERROR(("The pPropList is nULL while printing for the object -> %s", pObject->key));
    }
    #endif
    /* CMDC_LOG_INFO(("The  number of item  is  -> %d", pObject->iTotalProps)); */
}
#endif

#if 0 /* Yathish Don't remove this function even if it is commented*/
/* This API will print the complete Object and propetrty Heirarchy for Debugging .*/
void CMDC_Response_Print_Objects(CMDC_Response_Data_t *pObject, unsigned int uiIsArrElem)
{
    int32_t already_printed = 0;
    if(pObject == NULL)
    {
        return;
    }

    CMDC_Response_Print_Element(pObject);
    if((pObject ->isArr) || (uiIsArrElem == CMDC_RESPONSE_IS_ARR_ELEM_TRUE))
    {
        if(uiIsArrElem == CMDC_RESPONSE_IS_ARR_ELEM_TRUE  && (pObject->pNextObj))
        {
            /* already_printed = 1; */
            CMDC_Response_Print_Objects(pObject->pNextObj,CMDC_RESPONSE_IS_ARR_ELEM_FALSE);
            already_printed = 1;
        }

        if(pObject->pNextArrElmt != NULL)
        {
            CMDC_Response_Print_Objects(pObject->pNextArrElmt, CMDC_RESPONSE_IS_ARR_ELEM_TRUE);
        }
    }
    else if (pObject->pChildObjList != NULL)
    {
        CMDC_Response_Print_Objects(pObject->pChildObjList, CMDC_RESPONSE_IS_ARR_ELEM_FALSE);
    }

    if((pObject->pNextObj != NULL) && (!already_printed))
    {
        CMDC_Response_Print_Objects(pObject->pNextObj, CMDC_RESPONSE_IS_ARR_ELEM_FALSE);
    }

    return;
}
#endif
#if 0  /* Working print one more method :) */
void CMDC_Response_Print_Objects(CMDC_Response_Data_t  *pObject, unsigned int  uiIsArrElem)
{
    int already_printed = 0;

    CMDC_FN_ENTRY("CMDC_Response_Print_Objects");

    if(pObject == NULL)
    {
        return;
    }

    CMDC_Response_Print_Element(pObject);
    if( (pObject ->isArr)  )
    {
        CMDC_Response_Data_t *pArr = NULL;
        #if 0
        if(uiIsArrElem == CMDC_RESPONSE_IS_ARR_ELEM_TRUE  && (pObject -> pNextObj) )
        {
            /* already_printed = 1; */
            CMDC_Response_Print_Objects(pObject->pNextObj,CMDC_RESPONSE_IS_ARR_ELEM_FALSE);
            already_printed = 1;

        }
        #endif


            for(pArr = pObject ->pNextArrElmt; pArr; pArr = pArr -> pNextArrElmt)
            {
                CMDC_LOG_INFO(("2"));
                CMDC_Response_Print_Objects(pArr,CMDC_RESPONSE_IS_ARR_ELEM_TRUE);
            }
    }
    else if (pObject->pChildObjList != NULL)
    {
        CMDC_LOG_INFO(("3"));
            CMDC_Response_Print_Objects(pObject->pChildObjList,CMDC_RESPONSE_IS_ARR_ELEM_FALSE);


    }

    if((pObject ->pNextObj  !=  NULL)   && (!already_printed))
    {
        CMDC_LOG_INFO(("4"));
        CMDC_Response_Print_Objects(pObject->pNextObj,CMDC_RESPONSE_IS_ARR_ELEM_FALSE);
    }
        return;

}
#endif

#if 0 /*for CLONE_TEST*/
bool Cmdc_Response_pb_Compare_PropertyList(CMDC_Response_Data_t *pSrcObj, CMDC_Response_Data_t *pDestObj)
{
    bool lStatus = true;
    bool tempStatus = false;
    uint32_t uiIndex1, uiIndex2;

    CMDC_FN_ENTRY("Cmdc_Response_pb_Compare_PropertyList");

    do
    {
        CMDC_LOG_INFO(("pSrcObj->iNumOfPropList = %d", pSrcObj->iNumOfPropList));
        CMDC_LOG_INFO(("pSrcObj->key = %s", pSrcObj->key));
        if(pDestObj->iNumOfPropList != pSrcObj->iNumOfPropList)
        {
             CMDC_LOG_ERROR(("iNumOfPropList is not matching "));
             lStatus = false;
             break;
        }

        if(pSrcObj->pPropList == NULL || pDestObj->pPropList == NULL)
        {
            CMDC_LOG_ERROR(("property list is null"));
            lStatus = false;
            break;
        }

        for(uiIndex1 = 0U; uiIndex1 < pDestObj->iNumOfPropList; uiIndex1++)
        {
            if(pDestObj->pPropList[uiIndex1].iTotalElem !=  pSrcObj->pPropList[uiIndex1].iTotalElem)
            {
                CMDC_LOG_ERROR(("iTotalElemt propery is not matching"));
                lStatus = false;
                break;
            }

            if(pSrcObj->pPropList[uiIndex1].iTotalElem == 0U)
            {
                CMDC_LOG_INFO(("iTotalElem is zero no need comapre the properties"));
                break;
            }

            if(pSrcObj->pPropList[uiIndex1].pPropBag == NULL || pDestObj->pPropList[uiIndex1].pPropBag == NULL)
            {
                CMDC_LOG_ERROR(("pPropBag NULL"));
                lStatus = false;
                break;
            }

            for(uiIndex2 = 0U; uiIndex2 <= pDestObj->pPropList[uiIndex1].iTotalElem; uiIndex2++)
            {
                if(pSrcObj->pPropList[uiIndex1].pPropBag[uiIndex2].usNumOfElem != pDestObj->pPropList[uiIndex1].pPropBag[uiIndex2].usNumOfElem)
                {
                    CMDC_LOG_ERROR(("usNumOfElem property is not matching"));
                    CMDC_LOG_ERROR(("%d", pSrcObj->pPropList[uiIndex1].pPropBag[uiIndex2].usNumOfElem));
                    CMDC_LOG_ERROR(("%d", pDestObj->pPropList[uiIndex1].pPropBag[uiIndex2].usNumOfElem));
                    lStatus = false;
                    break;
                }

                if(pSrcObj->pPropList[uiIndex1].pPropBag[uiIndex2].usNumOfElem == 0U)
                {
                    continue;
                }

                CMDC_LOG_INFO(("pSrcObj->pPropList[%d].pPropBag[%d].usType = %d", uiIndex1, uiIndex2, pSrcObj->pPropList[uiIndex1].pPropBag[uiIndex2].usType));
                switch(pSrcObj->pPropList[uiIndex1].pPropBag[uiIndex2].usType)
                {
                    case CMDC_PARAM_DATATYPE_BOOL:
                        if(*((CMDC_API_Boolean_Type_t *)pSrcObj->pPropList[uiIndex1].pPropBag[uiIndex2].data) !=
                           *((CMDC_API_Boolean_Type_t *)pDestObj->pPropList[uiIndex1].pPropBag[uiIndex2].data))
                        {
                            CMDC_LOG_ERROR(("bool property is not matching"));
                            lStatus = false;
                        }
                        break;

                    case CMDC_PARAM_DATATYPE_INT:
                        if(*((uint32_t *)pSrcObj->pPropList[uiIndex1].pPropBag[uiIndex2].data) !=
                           *((uint32_t *)pDestObj->pPropList[uiIndex1].pPropBag[uiIndex2].data))
                        {
                            CMDC_LOG_ERROR(("int property is not matching"));
                            lStatus = false;
                        }
                        break;

                    case CMDC_PARAM_DATATYPE_SYSTEMSTRING:
                        if(SYSTEMSTRING_Equals(*((SYSTEMSTRING_Handle *)pSrcObj->pPropList[uiIndex1].pPropBag[uiIndex2].data),
                                               *((SYSTEMSTRING_Handle *)pDestObj->pPropList[uiIndex1].pPropBag[uiIndex2].data),
                                               &tempStatus) != SYSTEMSTRING_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("SYSTEMSTRING_Equals failed"));
                            lStatus = false;
                        }

                        if(tempStatus != true)
                        {
                            CMDC_LOG_ERROR(("systemstring property is not matching"));
                            lStatus = false;
                            break;
                        }
                        break;

                    case CMDC_PARAM_DATATYPE_SYSTEMLOCATOR:
                        CMDC_LOG_INFO(("*((SYSTEMLOCATOR_Handle *)pSrcObj->pPropList[uiIndex1].pPropBag[uiIndex2].data) %p", *((SYSTEMLOCATOR_Handle *)pSrcObj->pPropList[uiIndex1].pPropBag[uiIndex2].data)));
                        CMDC_LOG_INFO(("*((SYSTEMLOCATOR_Handle *)pDestObj->pPropList[uiIndex1].pPropBag[uiIndex2].data) %p", *((SYSTEMLOCATOR_Handle *)pDestObj->pPropList[uiIndex1].pPropBag[uiIndex2].data)));
                        if(SYSTEMLOCATOR_Compare(*((SYSTEMLOCATOR_Handle *)pSrcObj->pPropList[uiIndex1].pPropBag[uiIndex2].data),
                                                 *((SYSTEMLOCATOR_Handle *)pSrcObj->pPropList[uiIndex1].pPropBag[uiIndex2].data),
                                               &tempStatus) != SYSTEMSTRING_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("SYSTEMLOCATOR_Compare failed"));
                            lStatus = false;
                            break;
                        }
                        if(tempStatus != true)
                        {
                            CMDC_LOG_ERROR(("systemlocator property is not matching"));
                            lStatus = false;
                        }
                        break;

                    case CMDC_PARAM_DATATYPE_SYSTEMLANG:
                        if(SYSTEMLANG_Compare(*((SYSTEMLANG_ISO639 *)pSrcObj->pPropList[uiIndex1].pPropBag[uiIndex2].data),
                                           *((SYSTEMLANG_ISO639 *)pDestObj->pPropList[uiIndex1].pPropBag[uiIndex2].data),
                                           &tempStatus) != SYSTEMLANG_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("SYSTEMLANG_Compare failed"));
                            lStatus = false;
                            break;
                        }
                        if(tempStatus != true)
                        {
                            CMDC_LOG_ERROR(("SYSTEMLANG property is not matching"));
                            lStatus = false;
                        }
                        break;

                    case CMDC_PARAM_DATATYPE_SYSTEMTIME:
                        if(*((SYSTEMTIME_TIMEDATE *)pSrcObj->pPropList[uiIndex1].pPropBag[uiIndex2].data) !=
                           *((SYSTEMTIME_TIMEDATE *)pDestObj->pPropList[uiIndex1].pPropBag[uiIndex2].data))
                        {
                            CMDC_LOG_ERROR(("SYSTEMTIME_TIMEDATE property is not matching"));
                            lStatus = false;
                        }
                        break;

                    case CMDC_PARAM_DATATYPE_INT64:
                        if(*((xuint64_t *)pSrcObj->pPropList[uiIndex1].pPropBag[uiIndex2].data) !=
                           *((xuint64_t *)pDestObj->pPropList[uiIndex1].pPropBag[uiIndex2].data))
                        {
                            CMDC_LOG_ERROR(("int64 property is not matching"));
                            lStatus = false;
                        }
                        break;
                }
                if(lStatus == false)
                    break;
            }
            if(lStatus == false)
                break;
        }
        if(lStatus == false)
            break;
    } while(0);

    return lStatus;
}

bool Cmdc_Response_pb_Compare_Objects(CMDC_API_Object_Handle object_handle, CMDC_API_Object_Handle cloned_object_handle)
{
    CMDC_Response_Data_t *pObj = NULL;
    CMDC_Response_Data_t *pClonedObj = NULL;
    bool status = true;

    CMDC_FN_ENTRY("Cmdc_Response_pb_Compare_Objects");

    pObj = (CMDC_Response_Data_t *)object_handle;
    pClonedObj = (CMDC_Response_Data_t *)cloned_object_handle;

    do
    {
        CMDC_LOG_ERROR(("pObj->key  = %s", pObj->key));
        CMDC_LOG_ERROR(("pClonedObj->key  = %s", pClonedObj->key));

        if(pObj->propId != pClonedObj->propId)
        {
            CMDC_LOG_ERROR(("property id is not matching pObj->propId = %d,  pClonedObj->propId = %d", pObj->propId, pClonedObj->propId));
            status = false;
            break;
        }

        if(pObj->isArr != pClonedObj->isArr)
        {
            CMDC_LOG_ERROR(("isARR property is not matching"));
            status = false;
            break;
        }

        if(strcmp(pObj->key, pClonedObj->key))
        {
            CMDC_LOG_ERROR(("key property is not matching"));
            status = false;
            break;
        }
/*
        if(pObj->iTotalProps != pClonedObj->iTotalProps)
        {
            CMDC_LOG_ERROR(("iTotalProps property is not matching"));
            status = false;
            break;
        }
*/
        if(pObj->iNumOfPropList != pClonedObj->iNumOfPropList)
        {
            CMDC_LOG_ERROR(("iNumOfPropList property is not matching"));
            status = false;
            break;
        }

        if(pObj->iNumOfPropList != 0U)
        {
            if(pObj->pPropList == NULL || pClonedObj->pPropList == NULL)
            {
                CMDC_LOG_ERROR(("pPropList is NULL"));
                status = false;
                break;
            }

            if(Cmdc_Response_pb_Compare_PropertyList(pObj, pClonedObj) != true)
            {
                CMDC_LOG_ERROR(("PropertyList is not matching"));
                status = false;
                break;
            }
        }

        CMDC_LOG_INFO(("pObj->pNextArrElmt %p", pObj->pNextArrElmt));
        /*Comparing Next Array Element*/
        if(pObj->pNextArrElmt != NULL)
        {
            if(Cmdc_Response_pb_Compare_Objects((CMDC_API_Object_Handle)pObj->pNextArrElmt, pClonedObj->pNextArrElmt) != true)
            {
                status = false;
                CMDC_LOG_ERROR(("next Array element comparison failed"));
                break;
            }
        }

        CMDC_LOG_INFO(("pObj->pNextObj %p", pObj->pNextObj));
        /*Comparing Next object*/
        if(pObj->pNextObj != NULL)
        {
            if(Cmdc_Response_pb_Compare_Objects((CMDC_API_Object_Handle)pObj->pNextObj, pClonedObj->pNextObj) != true)
            {
                status = false;
                CMDC_LOG_ERROR(("next object element comparison failed"));
                break;
            }
        }

        CMDC_LOG_INFO(("pObj->pChildObjList %p", pObj->pChildObjList));
        /*Comapring Child List Element*/
        if(pObj->pChildObjList != NULL)
        {
            if(Cmdc_Response_pb_Compare_Objects((CMDC_API_Object_Handle)pObj->pChildObjList, pClonedObj->pChildObjList) != true)
            {
                status = false;
                CMDC_LOG_ERROR(("child object element comparison failed"));
                break;
            }
        }

    }while(0);

    CMDC_LOG_ERROR(("status = %s", status==true?"true":"false"));

    return status;
}
#endif  /*for CLONE_TEST*/

