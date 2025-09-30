
/*
   Copyright (c) NDS Limited 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#include "cmdc_encoder.h"
#include "cmdc_internal.h"
#include "cmdc_filter_sort.h"
#include "cmdc_parambag.h"
#include "cmdc_rcm.h"
#include "parser_api.h"


extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;
extern MEMMAN_API_MemoryPoolHandle  *cmdcMemPoolHandle;


static CMDC_Encode_Object_t    g_ContentRating[] =    {
                                                  {(uint8_t*)"purchaseTransaction", CMDC_API_ENCODE_PROPERTY_CONTENT_RATING_OBJECT, CMDC_ITEM_TYPE_OBJECT, 0U},
                                                  {(uint8_t*)"like",                CMDC_API_ENCODE_PROPERTY_CONTENT_RATING_OBJECT_LIKE, CMDC_ITEM_TYPE_OBJECT, 0U},
                                                  {(uint8_t*)"starRating",          CMDC_API_ENCODE_PROPERTY_CONTENT_RATING_OBJECT_STAR_RATING, CMDC_ITEM_TYPE_OBJECT, 0U}
                                                };
static CMDC_Encode_Object_t    g_ContentRatingLike[] =    {
                                                  {(uint8_t*)"like", CMDC_API_ENCODE_PROPERTY_LIKE_OBJECT, CMDC_ITEM_TYPE_OBJECT, 0U},
                                                  {(uint8_t*)"value", CMDC_API_ENCODE_PROPERTY_LIKE_B_VALUE, CMDC_ITEM_TYPE_BOOLEAN, 0U},
                                                };

static CMDC_Encode_Object_t    g_StarRating[] =    {
                                                  {(uint8_t*)"starRating", CMDC_API_ENCODE_PROPERTY_STAR_RATING_OBJECT, CMDC_ITEM_TYPE_OBJECT, 0U},
                                                  {(uint8_t*)"value",      CMDC_API_ENCODE_PROPERTY_STAR_RATING_I_VALUE, CMDC_ITEM_TYPE_NUMBER, 0U},
                                                };

static CMDC_SchemaObj_t g_idMapping[] = {
                                            {CMDC_API_ENCODE_OBJECT_ID_CONTENT_RATING, 3U, g_ContentRating},
                                            {CMDC_API_ENCODE_PROPERTY_LIKE_OBJECT, 2U, g_ContentRatingLike},
                                            {CMDC_API_ENCODE_PROPERTY_STAR_RATING_OBJECT, 2U, g_StarRating}
                                        };

static SYSTEM_STATUS CMDC_DeleteItem(void *Object_handle, uint8_t *prop_id_string);

/* Added for encoding part */
static CMDC_Encode_Object_t* getPropObjById(uint32_t uiPropId)
{
    uint32_t    objIndex; /* Start from 0 instead of 1 */
    uint32_t    propIndex;
    uint32_t    maxSize;
    CMDC_Encode_Object_t *obj = NULL;

    CMDC_FN_ENTRY("getPropObjById");

    objIndex = (CMDC_API_GET_OBJECT_ID(uiPropId));
    objIndex -= CMDC_API_ENCODE_OBJECT_ID_ROOT_OBJECT;
    objIndex--;

    propIndex = CMDC_API_GET_PROPERTY_ID(uiPropId);
    maxSize = sizeof(g_idMapping)/sizeof(CMDC_SchemaObj_t);

    if((objIndex < maxSize) && (NULL != g_idMapping[objIndex].pPropertyList) && (propIndex < g_idMapping[objIndex].uiNumProps))
    {
        obj = &g_idMapping[objIndex].pPropertyList[propIndex];
    }
    else
    {
        CMDC_LOG_WARN(("getPropObjById Failed for propId[%d]",uiPropId));
    }

    CMDC_FN_EXIT(0);
    return obj;
}


/* Create root object */
SYSTEM_STATUS CMDC_CreateRootObj(CMDC_API_Request_Handle request_handle, CMDC_API_Encode_Object_Handle *out_handle)
{
    SYSTEM_STATUS              status = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance *request_data_info = NULL;

    CMDC_FN_ENTRY("CMDC_CreateRootObj");


    if(CMDC_RCM_GetRequestInfo(request_handle, &request_data_info) == CMDC_API_STATUS_OK)
    {
        if(request_data_info->rootNode == NULL)
        {
            /* Root Node Creation */
            request_data_info->rootNode = createItem((int)CMDC_ITEM_TYPE_OBJECT, NULL);
            (void)CMDC_RCM_UpdateRequestInfo(request_handle, request_data_info);
            *out_handle = request_data_info->rootNode;
            status = CMDC_API_STATUS_OK;
            CMDC_LOG_INFO(("Root object %x successfully created", *out_handle));
        }
        else
        {
            /*if the root handle is already been created for the request handle
             should return the same. */
            *out_handle = request_data_info->rootNode;
            CMDC_LOG_INFO(("Root object %x successfully updated", *out_handle));
            status = CMDC_API_STATUS_ALREADY_EXIST;
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Invalid request handle"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/* Create the item */
SYSTEM_STATUS CMDC_CreateObject(CMDC_API_Encode_Object_Handle parent_handle,
                                uint32_t                      prop_id,
                                uint32_t                      num_elmts,
                                CMDC_API_Encode_Object_Handle *out_handle)
{
    SYSTEM_STATUS        status = CMDC_API_STATUS_FAILED;
    CMDC_Encode_Object_t *propObj;
    void                 *arr_obj_hndl = NULL;
    uint32_t             loop_count;

    CMDC_FN_ENTRY("CMDC_CreateObject");

    if ((parent_handle != (CMDC_API_Encode_Object_Handle)CMDC_API_INVALID_OBJECT_HANDLE) && (0U != num_elmts)
         && (NULL != out_handle))
    {

        propObj  = getPropObjById(prop_id);

        if (NULL != propObj)
        {
            status = CMDC_API_STATUS_OK;
            if (1U == propObj->isArray)
            {
                /*GetArray is used below for retreiving the object handle, if already been created.
                this object handle may also point to an array of objet need to be retrieved using GetArrayItem.
                This will give the first object if its an array of object*/
                arr_obj_hndl = GetArray(parent_handle,(char *)propObj->string);
                if(arr_obj_hndl)
                {
                    for(loop_count = 0U; loop_count < num_elmts; ++loop_count)
                    {
                        out_handle[loop_count] = GetArrayItem(arr_obj_hndl, loop_count);
                    }
                }
            }
            else
            {
                arr_obj_hndl = extractObject(parent_handle,(char *)propObj->string);
                *out_handle = arr_obj_hndl;
            }

            if(arr_obj_hndl == NULL)
            {
                if ((1U == propObj->isArray) || (num_elmts > 1U))
                {
                    arr_obj_hndl = createArray(parent_handle, (char *)propObj->string);
                }
                else
                {
                    arr_obj_hndl = parent_handle;
                }

                for(loop_count = 0U; loop_count < num_elmts; ++loop_count)
                {
                    out_handle[loop_count] = createObject(arr_obj_hndl, (char *)propObj->string);
                    CMDC_LOG_INFO((" %s object %x successfully created", (char *)propObj->string, out_handle[loop_count]));
                }
            }
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }

    CMDC_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS CMDC_CreateNumber(CMDC_API_Encode_Object_Handle parent_handle,
                                uint32_t                      prop_id,
                                uint32_t                      num_elmts,
                                const double                  *num_val)
{
    SYSTEM_STATUS        status = CMDC_API_STATUS_FAILED;
    CMDC_Encode_Object_t *propObj;
    void                 *arr_obj_hndl;
    uint32_t             loop_count;

    CMDC_FN_ENTRY("CMDC_CreateNumber");

    if ((parent_handle != CMDC_API_INVALID_OBJECT_HANDLE) && (0U != num_elmts) && (NULL != num_val))
    {
        propObj  = getPropObjById(prop_id);
        if (NULL != propObj)
        {
            status = CMDC_API_STATUS_OK;

/*Check if element is already present in object if so delete property and update with new value*/
            arr_obj_hndl = GetArray(parent_handle,(char *)propObj->string);

            if(arr_obj_hndl)
            {
                CMDC_DeleteItem((void*)parent_handle,(uint8_t *)propObj->string);
            }

            if (num_elmts > 1U)
            {
                arr_obj_hndl = createArray(parent_handle, (char *)propObj->string);
            }
            else
            {
                arr_obj_hndl = parent_handle;
            }

            for(loop_count = 0U; loop_count < num_elmts; ++loop_count)
            {
                createNumber(arr_obj_hndl, (char *)propObj->string, num_val[loop_count]);
            }
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/* This function deletes item with key-prop_id_string present in object handle */
static SYSTEM_STATUS CMDC_DeleteItem(void *Object_handle, uint8_t *prop_id_string)
{
    /*Misra*/
    prop_id_string = prop_id_string;
    Object_handle = Object_handle;

    deleteItem(Object_handle,(const char *)prop_id_string);
    return CMDC_API_STATUS_OK;
}

SYSTEM_STATUS CMDC_CreateString(CMDC_API_Encode_Object_Handle parent_handle,
                                uint32_t                      prop_id,
                                uint32_t                      num_elmts,
                                const SYSTEMSTRING_Handle     *str_handle)
{
    SYSTEM_STATUS        status = CMDC_API_STATUS_FAILED;
    CMDC_Encode_Object_t *propObj;
    void                 *arr_obj_hndl;
    uint32_t             loop_count;

    CMDC_FN_ENTRY("CMDC_CreateString");

    if((parent_handle != (CMDC_API_Encode_Object_Handle)CMDC_API_INVALID_OBJECT_HANDLE) && (0U != num_elmts) && (NULL != str_handle))
    {
        propObj  = getPropObjById(prop_id);

        if (NULL != propObj)
        {
            uint8_t *string_name = NULL;
            uint8_t *string_val = NULL;

            status = CMDC_API_STATUS_OK;
            arr_obj_hndl = GetArray(parent_handle,(char *)propObj->string);

            if(arr_obj_hndl)
            {
                CMDC_DeleteItem((void *)parent_handle,(uint8_t *)propObj->string);
            }

            if (num_elmts > 1U)
            {
                arr_obj_hndl = createArray(parent_handle, (char *)propObj->string);
            }
            else
            {
                arr_obj_hndl = parent_handle;
                string_name = propObj->string;
            }
            for(loop_count = 0U; loop_count < num_elmts; ++loop_count)
            {
                if (Cmdc_GetStringFromHandle(str_handle[loop_count], &string_val) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("CMDC_GetStringFromHandle failed for handle[%x]",str_handle[loop_count]));
                    status = CMDC_API_STATUS_FAILED;
                    break;
                }
                createString(arr_obj_hndl, (char *)string_name, (char *)string_val);
                CMDC_FREE(string_val);
            }

        }
    }
    else
    {
        CMDC_LOG_ERROR(("Invalid parameters passed %u %d %x",parent_handle,num_elmts,str_handle));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_CreateBoolean(CMDC_API_Encode_Object_Handle parent_handle,
                                 uint32_t                      prop_id,
                                 uint32_t                      num_elmts,
                                 const uint8_t                 *value)
{
    SYSTEM_STATUS        status = CMDC_API_STATUS_FAILED;
    CMDC_Encode_Object_t *propObj;
    void                 *arr_obj_hndl;
    uint32_t             loop_count;

    CMDC_FN_ENTRY("CMDC_CreateBoolean");

    if((parent_handle != (CMDC_API_Encode_Object_Handle)CMDC_API_INVALID_OBJECT_HANDLE) && ( 0U != num_elmts) && (NULL != value))
    {
        propObj  = getPropObjById(prop_id);

        if (NULL != propObj)
        {
            const uint8_t *string = NULL;

            status = CMDC_API_STATUS_OK;

            arr_obj_hndl = GetArray(parent_handle,(char *)propObj->string);
            if(arr_obj_hndl)
            {
                CMDC_DeleteItem((void *)parent_handle,(uint8_t *)propObj->string);
            }
            if (num_elmts > 1U)
            {
                arr_obj_hndl = createArray(parent_handle, (char *)propObj->string);
            }
            else
            {
                arr_obj_hndl = parent_handle;
                string = propObj->string;
            }

            for(loop_count = 0U; loop_count < num_elmts; ++loop_count)
            {
                createBoolean(arr_obj_hndl, (char *)string, (char)value[loop_count]);
            }
            CMDC_LOG_INFO(("Create Boolean succeeded"));
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/*Helper creating root object or array of root objects*/
SYSTEM_STATUS CMDC_CreateRootObject(CMDC_API_Request_Handle request_handle,
                                    uint32_t                 prop_id,
                                    uint32_t                 num_elmts,
                                    CMDC_API_Encode_Object_Handle  *object_handle)
{
    SYSTEM_STATUS                 status      = CMDC_API_STATUS_FAILED;
    CMDC_API_Encode_Object_Handle root_handle = CMDC_API_INVALID_OBJECT_HANDLE;

    CMDC_FN_ENTRY("CMDC_CreateRootObject");

    if(CMDC_API_STATUS_OK != (status = CMDC_CreateRootObj(request_handle, &root_handle)))
    {
        if(CMDC_API_STATUS_ALREADY_EXIST != status)
        {
            CMDC_LOG_ERROR(("Failed to create root object"));
        }
    }
    else
    {
        CMDC_LOG_INFO(("Root Object is created Successfully"));
    }

    if((root_handle != CMDC_API_INVALID_OBJECT_HANDLE) && (CMDC_API_STATUS_FAILED != status))
    {
        *object_handle = root_handle;
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}


