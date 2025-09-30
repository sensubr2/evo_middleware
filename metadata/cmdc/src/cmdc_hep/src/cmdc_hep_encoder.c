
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

#include "cmdc_hep_api.h"
#include "cmdc_hep_encoder.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"
#include "parser_api.h"

CMDC_HEP_Api_Object_t    g_purchaseTransaction[] =    {
                                                  {(uint8_t*)"purchaseTransaction"  , CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT              , CMDC_HEP_ITEM_TYPE_OBJECT,   0U},
                                                  {(uint8_t*)"householdId"          , CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_S_HOUSEHOLD_ID      , CMDC_HEP_ITEM_TYPE_STRING,   0U},
                                                  {(uint8_t*)"device"               , CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_DEVICE       , CMDC_HEP_ITEM_TYPE_OBJECT,   0U},
                                                  {(uint8_t*)"purchase"             , CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE     , CMDC_HEP_ITEM_TYPE_OBJECT,   1U},
                                                  {(uint8_t*)"price"                , CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_D_PRICE             , CMDC_HEP_ITEM_TYPE_NUMBER,   1U},
                                                };

CMDC_HEP_Api_Object_t    g_setViewedEvent[] =   {
                                                  {(uint8_t*)"setViewedEvent"       , CMDC_HEP_API_ENCODE_PROPERTY_SET_VIEWED_EVENT_OBJECT            , CMDC_HEP_ITEM_TYPE_OBJECT,   0U},
                                                  {(uint8_t*)"householdId"          , CMDC_HEP_API_ENCODE_PROPERTY_SET_VIEWED_EVENT_S_HOUSEHOLD_ID    , CMDC_HEP_ITEM_TYPE_STRING,   0U},
                                                  {(uint8_t*)"device"               , CMDC_HEP_API_ENCODE_PROPERTY_SET_VIEWED_EVENT_OBJECT_DEVICE     , CMDC_HEP_ITEM_TYPE_OBJECT,   0U},
                                                  {(uint8_t*)"purchaseId"           , CMDC_HEP_API_ENCODE_PROPERTY_SET_VIEWED_EVENT_S_PURCHASE_ID     , CMDC_HEP_ITEM_TYPE_STRING,   0U},
                                                };

CMDC_HEP_Api_Object_t    g_purchase[] =   {
                                            {(uint8_t*)"purchase"      , CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT          ,           CMDC_HEP_ITEM_TYPE_OBJECT,   0U},
                                            {(uint8_t*)"offer"         , CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT_OFFER    ,           CMDC_HEP_ITEM_TYPE_OBJECT,   0U},
                                            {(uint8_t*)"metadata"      , CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT_METADATA ,           CMDC_HEP_ITEM_TYPE_OBJECT,   0U},
                                            {(uint8_t*)"purchaseOption", CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_S_PURCHASE_OPTION_ID,       CMDC_HEP_ITEM_TYPE_STRING,   0U},
                                            {(uint8_t*)"offerCookie",    CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT_OFFER_COOKIE,        CMDC_HEP_ITEM_TYPE_OBJECT,   0U},
                                            {(uint8_t*)"paymentInfo",    CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT_PAYMENT_INFO,        CMDC_HEP_ITEM_TYPE_OBJECT,   0U}
                                          };


CMDC_HEP_Api_Object_t    g_offer[] =   {
                                      {(uint8_t*)"offer"         , CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT     , CMDC_HEP_ITEM_TYPE_OBJECT,   0U},
                                      {(uint8_t*)"offerId"       , CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID , CMDC_HEP_ITEM_TYPE_STRING,   0U},
                                  };

CMDC_HEP_Api_Object_t    g_metadata[] =   {
                                      {(uint8_t*)"metadata"           , CMDC_HEP_API_ENCODE_PROPERTY_METADATA_OBJECT               , CMDC_HEP_ITEM_TYPE_OBJECT,   0U},
                                      {(uint8_t*)"authorizationType"  , CMDC_HEP_API_ENCODE_PROPERTY_METADATA_S_AUTHORIZATION_TYPE , CMDC_HEP_ITEM_TYPE_STRING,   0U},
                                      {(uint8_t*)"productName"        , CMDC_HEP_API_ENCODE_PROPERTY_METADATA_S_PRODUCT_NAME       , CMDC_HEP_ITEM_TYPE_STRING,   0U},
                                      {(uint8_t*)"assetTitle"         , CMDC_HEP_API_ENCODE_PROPERTY_METADATA_S_ASSET_TITLE        , CMDC_HEP_ITEM_TYPE_STRING,   0U},
                                  };

CMDC_HEP_Api_Object_t    g_device[] =   {
                                      {(uint8_t*)"device"         , CMDC_HEP_API_ENCODE_PROPERTY_DEVICE_OBJECT           , CMDC_HEP_ITEM_TYPE_OBJECT,   0U},
                                      {(uint8_t*)"deviceId"       , CMDC_HEP_API_ENCODE_PROPERTY_DEVICE_S_DEVICE_ID      , CMDC_HEP_ITEM_TYPE_STRING,   0U},
                                  };
/*2222*/
CMDC_HEP_Api_Object_t    g_purchaseOption[] =   {
                                                    {(uint8_t*)"purchaseOption",    CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT,                 CMDC_HEP_ITEM_TYPE_OBJECT, 0U},
                                                    {(uint8_t*)"uid"        ,       CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_S_UID,                  CMDC_HEP_ITEM_TYPE_STRING, 0U},
                                                    {(uint8_t*)"description" ,      CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_S_DESCRIPTION,          CMDC_HEP_ITEM_TYPE_STRING, 0U},
                                                    {(uint8_t*)"messageRef" ,       CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_MESSAGE_REFERENCE,    CMDC_HEP_ITEM_TYPE_NUMBER, 0U},
                                                    {(uint8_t*)"offerId" ,          CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_S_OFFERID,              CMDC_HEP_ITEM_TYPE_STRING, 0U},
                                                    {(uint8_t*)"listedPrice" ,      CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,         CMDC_HEP_ITEM_TYPE_NUMBER, 0U},
                                                    {(uint8_t*)"currency" ,         CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_S_CURRENCY,             CMDC_HEP_ITEM_TYPE_STRING, 0U},
                                                    {(uint8_t*)"bundleReselect" ,   CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT_BUNDLE_RESELECT, CMDC_HEP_ITEM_TYPE_OBJECT, 1U},
                                                    {(uint8_t*)"swapOffer" ,        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT_SWAP_OFFER,      CMDC_HEP_ITEM_TYPE_OBJECT, 1U},
                                                    {(uint8_t*)"newBundle" ,        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT_NEW_BUNDLE,      CMDC_HEP_ITEM_TYPE_OBJECT, 1U},
                                                    {(uint8_t*)"monetary" ,         CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT_MONETARY,        CMDC_HEP_ITEM_TYPE_OBJECT, 1U},

                                                };
CMDC_HEP_Api_Object_t    g_monetary[] =   {
                                                    {(uint8_t*)"monetary" ,         CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_OBJECT,                       CMDC_HEP_ITEM_TYPE_OBJECT, 1U},
                                                    {(uint8_t*)"type" ,             CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_S_TYPE,                       CMDC_HEP_ITEM_TYPE_STRING, 0U},
                                                    {(uint8_t*)"expiration" ,       CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_SYSTEMTIME_EXPIRATION,        CMDC_HEP_ITEM_TYPE_NUMBER, 0U},
                                                    {(uint8_t*)"promotion" ,        CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_I_PROMOTION,                  CMDC_HEP_ITEM_TYPE_NUMBER, 0U},
                                            };

CMDC_HEP_Api_Object_t    g_paymentInfo[] =   {
                                                    {(uint8_t*)"paymentInfo",       CMDC_HEP_API_ENCODE_PROPERTY_PAYMENT_INFO_OBJECT,          CMDC_HEP_ITEM_TYPE_OBJECT,   0U},
                                                    {(uint8_t*)"paymentType",       CMDC_HEP_API_ENCODE_PROPERTY_PAYMENT_INFO_S_PAYMENT_TYPE,  CMDC_HEP_ITEM_TYPE_STRING,   0U},
                                             };


CMDC_HEP_SchemaObj_t g_idMapping[] = {
                                    {   CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_TRANSACTION,       5U    , g_purchaseTransaction   }, /*5u indicates number of elements in this object */
                                    {   CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE,                   5U    , g_purchase              },
                                    {   CMDC_HEP_API_ENCODE_OBJECT_ID_OFFER,                      2U    , g_offer                 },
                                    {   CMDC_HEP_API_ENCODE_OBJECT_ID_DEVICE,                     2U    , g_device                },
                                    {   CMDC_HEP_API_ENCODE_OBJECT_ID_METADATA,                   4U    , g_metadata              },
                                    {   CMDC_HEP_API_ENCODE_OBJECT_ID_SET_VIEWED_EVENT,           4U    , g_setViewedEvent        },
                                    {   CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTION,            11U   , g_purchaseOption        },
                                    {   CMDC_HEP_API_ENCODE_OBJECT_ID_MONETARY,                   4U    , g_monetary              },
                                    {   CMDC_HEP_API_ENCODE_OBJECT_ID_PAYMENT_INFO,               2U    , g_paymentInfo           }
                                };
static SYSTEM_STATUS CMDC_HEP_DeleteItem(void* Object_handle, uint8_t* prop_id_string);

/* Added for encoding part */
static CMDC_HEP_Api_Object_t* getPropObjById(uint32_t  uiPropId)
{
    uint32_t    objIndex; /* Start from 0 instead of 1 */
    uint32_t    propIndex;
    uint32_t    maxSize;
    CMDC_HEP_Api_Object_t *obj = NULL;

    CMDC_HEP_FN_ENTRY("getPropObjById");
    objIndex  = (CMDC_HEP_API_GET_OBJECT_ID(uiPropId));
    --objIndex;
    propIndex = CMDC_HEP_API_GET_PROPERTY_ID(uiPropId);
    maxSize   = sizeof(g_idMapping)/sizeof(CMDC_HEP_SchemaObj_t);

    if ((objIndex < maxSize) && (NULL != g_idMapping[objIndex].pPropertyList) && (propIndex < g_idMapping[objIndex].uiNumProps))
    {
        obj =  &g_idMapping[objIndex].pPropertyList[propIndex];
        CMDC_HEP_LOG_INFO(("Prop Id[%d] String[%s] Type[%d]",obj->prop_id,obj->string,obj->type));
    }
    else
    {
        CMDC_HEP_LOG_WARN(("getPropObjById Failed for propId[%d]",uiPropId));
    }

    CMDC_HEP_FN_EXIT(0);
    return obj;
}


/* Create root object */
SYSTEM_STATUS CMDC_HEP_CreateRootObj(CMDC_HEP_API_RequestHandle_t  request_handle,
                                         CMDC_HEP_API_ObjectHandle_t   *out_handle)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_FN_ENTRY("CMDC_HEP_CreateRootObj");

    if ((request_handle != (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE) && (NULL != out_handle))
    {
        CMDC_HEP_Request_Data_Instance   *request_data_info = NULL;

        if(CMDC_HEP_RCM_GetRequestInfo(request_handle, &request_data_info) == CMDC_HEP_API_STATUS_OK)
        {
            if (request_data_info->rootNode == NULL)
            {
                /* Root Node Creation */
                request_data_info->rootNode = createItem((int)CMDC_HEP_ITEM_TYPE_OBJECT, NULL);
                (void)CMDC_HEP_RCM_UpdateRequestInfo(request_handle, request_data_info);
                *out_handle = request_data_info->rootNode;
                status = CMDC_HEP_API_STATUS_OK;
                CMDC_HEP_LOG_INFO(("Root object %x successfully created", *out_handle));
            }
            else
            {
                /*if the root handle is already been created for the request handle
                 should return the same. */
                *out_handle = request_data_info->rootNode;
                CMDC_HEP_LOG_INFO(("Root object %x successfully updated", *out_handle));
                status = CMDC_HEP_API_STATUS_ALREADY_EXIST;
            }
        }
        else
        {
            CMDC_HEP_LOG_ERROR(("Invalid request handle"));
            status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
        }
     }
    else
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    CMDC_HEP_FN_EXIT(status);
    return status;
}

/* Create the item */
SYSTEM_STATUS CMDC_HEP_CreateObject( CMDC_HEP_API_ObjectHandle_t     parent_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         CMDC_HEP_API_ObjectHandle_t     *out_handle)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_CreateObject");

    if ((parent_handle != (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE) && ( 0U != num_elmts) && (NULL != out_handle))
    {
        CMDC_HEP_Api_Object_t   *propObj;
        void                    *arr_obj_hndl = NULL;
        uint32_t                loop_count;

        propObj  = getPropObjById(prop_id);

        if (NULL != propObj)
        {
            status = CMDC_HEP_API_STATUS_OK;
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
                    CMDC_HEP_LOG_INFO((" %s object %x successfully created", (char *)propObj->string, out_handle[loop_count]));
                }
            }
        }
    }
    else
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS CMDC_HEP_CreateNumber( CMDC_HEP_API_ObjectHandle_t     parent_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         const double                   *num_val)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_CreateNumber");

    if ((parent_handle != (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE) && (0U != num_elmts) && (NULL != num_val))
    {
        CMDC_HEP_Api_Object_t   *propObj;
        void                    *arr_obj_hndl;
        uint32_t                loop_count;

        propObj  = getPropObjById(prop_id);

        if (NULL != propObj)
        {
            status = CMDC_HEP_API_STATUS_OK;

/*Check if element is already present in object if so delete property and update with new value*/
            arr_obj_hndl = GetArray(parent_handle,(char *)propObj->string);

            if(arr_obj_hndl)
            {
                CMDC_HEP_DeleteItem((void*)parent_handle,(uint8_t *)propObj->string);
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
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

/* This function deletes item with key-prop_id_string present in object handle */
static SYSTEM_STATUS CMDC_HEP_DeleteItem(void*                         Object_handle,
                                           uint8_t*                       prop_id_string)
{
    /*Misra*/
    prop_id_string = prop_id_string;
    Object_handle = Object_handle;

    deleteItem(Object_handle,(const char *)prop_id_string);
    return CMDC_HEP_API_STATUS_OK;
}

SYSTEM_STATUS CMDC_HEP_CreateString( CMDC_HEP_API_ObjectHandle_t     parent_handle,
                                         uint32_t                        prop_id,
                                         uint32_t                        num_elmts,
                                         const SYSTEMSTRING_Handle       *str_handle)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_CreateString");

    if ((parent_handle != (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE) && ( 0U != num_elmts) && (NULL != str_handle))
    {
        CMDC_HEP_Api_Object_t   *propObj;
        void                    *arr_obj_hndl;
        uint32_t                loop_count;

        propObj  = getPropObjById(prop_id);
        if (NULL != propObj)
        {
            uint8_t *string_name = NULL;
            uint8_t *string_val = NULL;

            status = CMDC_HEP_API_STATUS_OK;
            arr_obj_hndl = GetArray(parent_handle,(char *)propObj->string);

            if(arr_obj_hndl)
            {
                CMDC_HEP_DeleteItem((void *)parent_handle,(uint8_t *)propObj->string);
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
                if (CMDC_HEP_GetStringFromHandle(str_handle[loop_count], &string_val) != CMDC_HEP_API_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("CMDC_HEP_GetStringFromHandle failed for handle[%x]",str_handle[loop_count]));
                    status = CMDC_HEP_API_STATUS_FAILED;
                    break;
                }
                createString(arr_obj_hndl, (char *)string_name, (char *)string_val);
                CMDC_HEP_FREE(string_val);
            }

        }
    }
    else
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed %u %d %x",parent_handle,num_elmts,str_handle));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_CreateBoolean( CMDC_HEP_API_ObjectHandle_t    parent_handle,
                                          uint32_t                      prop_id,
                                          uint32_t                      num_elmts,
                                          const uint8_t                 *value)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_CreateBoolean");

    if ((parent_handle != (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE) && ( 0U != num_elmts) && (NULL != value))
    {
        CMDC_HEP_Api_Object_t   *propObj;
        void                    *arr_obj_hndl;
        uint32_t                loop_count;

        propObj  = getPropObjById(prop_id);

        if (NULL != propObj)
        {
            const uint8_t *string = NULL;

            status = CMDC_HEP_API_STATUS_OK;

            arr_obj_hndl = GetArray(parent_handle,(char *)propObj->string);
            if(arr_obj_hndl)
            {
                CMDC_HEP_DeleteItem((void *)parent_handle,(uint8_t *)propObj->string);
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
            CMDC_HEP_LOG_INFO(("Create Boolean succeeded"));
        }
    }
    else
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS CMDC_HEP_AppendDeviceInfo( CMDC_HEP_API_ObjectHandle_t root_handle)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;
    
    CMDC_HEP_FN_ENTRY("CMDC_HEP_AppendDeviceInfo");

    if(NULL != CMDC_HEP_API_GET_DEVICE_ID())
    {
        void * device_handle = NULL;
        device_handle = createObject(root_handle, "device");
        createString(device_handle, (char *)"deviceId", (char *)CMDC_HEP_API_GET_DEVICE_ID());
    #ifdef ENABLE_HEP_PB
        createString(device_handle, (char *)"deviceType", (char *)"GATEWAY");
    #endif
        status = CMDC_HEP_API_STATUS_OK;
    }
    else
    {
        if (NULL != CMDC_HEP_API_GET_HOUSEHOLD_ID())
        {
            createString(root_handle, (char *)"householdId", (char *)CMDC_HEP_API_GET_HOUSEHOLD_ID());
            status = CMDC_HEP_API_STATUS_OK;
        }
    }
    CMDC_HEP_FN_EXIT(status);
    return status;
}


/*Helper creating root object or array of root objects*/
SYSTEM_STATUS CMDC_HEP_CreateRootObject(CMDC_HEP_API_RequestHandle_t request_handle,
                                        uint32_t                       prop_id,
                                        uint32_t                       num_elmts,
                                        CMDC_HEP_API_ObjectHandle_t    *object_handle )
{
    SYSTEM_STATUS                status             = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ObjectHandle_t  root_handle        = CMDC_HEP_API_INVALID_HANDLE;

    CMDC_HEP_FN_ENTRY("cmdc_hep_create_root_object");

    if(CMDC_HEP_API_STATUS_OK != (status = CMDC_HEP_CreateRootObj(request_handle, &root_handle)))
    {
        if(CMDC_HEP_API_STATUS_ALREADY_EXIST != status)
        {
            CMDC_HEP_LOG_ERROR(("Failed to create root object"));
        }
    }
    else if(CMDC_HEP_API_STATUS_OK == CMDC_HEP_RCM_isDeviceInfoNeeded(request_handle))
    {
/*if the device info is required with request, this will append as child object to root object.*/
        status = CMDC_HEP_AppendDeviceInfo(root_handle);
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Root Object is created Successfully"));
    }
    
    if((root_handle != CMDC_HEP_API_INVALID_HANDLE) && (CMDC_HEP_API_STATUS_FAILED != status))
    {
        *object_handle = root_handle;
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}


