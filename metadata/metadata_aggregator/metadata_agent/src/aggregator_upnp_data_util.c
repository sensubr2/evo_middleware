/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/

#include "aggregator_upnp_data_util.h"
#include "aggregator_debug.h"
#include "aggregator_util.h"
#include "aggregator_upnp_browsesession_helper.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

extern MAG_STATUS PostAggregateEvent(void);
extern void SetAggregationStatus(MAG_BOOL status);

extern DATA_UTIL_STATUS Convert_Util_Prop_To_Nav_Prop(DATA_PROPERTY_ID data_util_prop_id,
                                                      NAVT_REQ_PROPERTY_TYPE *nav_prop_id);

void load_upnp_data_handlers(struct data_util_response* self);
DATA_UTIL_BOOL checkValidIndexForResponse(UPNP_DATA_RESPONSE* pSelf,
                                          DATA_UTIL_ULONG pIndex_to_retrieve);
DATA_UTIL_ULONG getActualRetreivalIndex(UPNP_DATA_RESPONSE* pSelf,
                                        DATA_UTIL_ULONG index);

void init_upnp_data_util(UPNP_DATA_RESPONSE *self)
{
    memset(self,0,sizeof(UPNP_DATA_RESPONSE));
    self->nav_tool_resp_handle = 0;
    self->num_of_items = 0;
    self->retrieval_offset = 0;
}

void load_upnp_data_handlers(struct data_util_response* self)
{
    self->data_retrieval_complete = UPNP_DU_data_retrieval_complete;
    self->finish_data_retrieval = UPNP_DU_finish_object_retrieval;
    self->get_number_of_instance_of_property = UPNP_DU_get_property_num_instance;
    self->get_obj_type = UPNP_DU_get_object_type;
    self->get_property_byte = UPNP_DU_get_property_byte;
    self->get_property_long = UPNP_DU_get_property_long;
    self->get_property_short = UPNP_DU_get_property_short;
    self->get_property_string = UPNP_DU_get_property_string;
    self->get_property_bool = UPNP_DU_get_property_bool;
    self->start_retrieval_at_index = UPNP_DU_start_object_retrieval;
}

void load_upnp_data_util_with_handlers(UPNP_DATA_RESPONSE *self)
{
    load_upnp_data_handlers(&self->response_handlers);
}


DATA_UTIL_BOOL checkValidIndexForResponse(UPNP_DATA_RESPONSE* pSelf,
                                          DATA_UTIL_ULONG pIndex_to_retrieve)
{
    if(pSelf->num_of_items >= pIndex_to_retrieve)
        return DATA_UTIL_TRUE;

    return DATA_UTIL_FALSE;
}

DATA_UTIL_ULONG getActualRetreivalIndex(UPNP_DATA_RESPONSE* pSelf,
                                        DATA_UTIL_ULONG indx)
{
    DATA_UTIL_ULONG actual_indx = 0;
    actual_indx = pSelf->retrieval_offset + indx;

    return actual_indx;
}

/** @brief UPNP DATA UTIL Callback to notify the retreival of the object at the index starts
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

DATA_UTIL_STATUS UPNP_DU_start_object_retrieval(struct data_util_response * data_util_response,
                                            DATA_UTIL_ULONG index_to_retrieve)
{
    return DATA_UTIL_STATUS_OK;
}

/** @brief UPNP Data Util Callback to notify the retreival of the object at the index has ended
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index - Object index starting from zero.
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

DATA_UTIL_STATUS UPNP_DU_finish_object_retrieval(struct data_util_response * data_util_response,
                                            DATA_UTIL_ULONG index_to_retrieve)
{
    return DATA_UTIL_STATUS_OK;
}

/** @brief UPNP Data Callback to get object type at the particular index
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] indx - Object index starting from zero.
 *  @param [out] object_type - Object type of the object
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

DATA_UTIL_STATUS UPNP_DU_get_object_type(struct data_util_response * data_util_response,
                                      DATA_UTIL_ULONG indx,
                                      DATA_UTIL_OBJECT_TYPE *object_type)
{
    UPNP_DATA_RESPONSE *self = (UPNP_DATA_RESPONSE *)data_util_response;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_ERROR;
    NAVT_REQ_PROPERTY_TYPE prop_num = PARAM_TYPE_CLASS;
    NAVT_STATUS navt_status = NAVT_STATUS_OK;
    NAVT_REQUESTED_DATA_TYPES data;
    NAVT_REQ_PROPERTY_DATA_TYPE required_data = DATATYPE_SYSTEM_STRING;
    NAVT_ULONG actual_indx = 0;
    char *upnp_class = NULL;

    MAG_DECLARE_FN();
    MAG_LOG_INFO(("index to retrieve = %d \n",indx));

    memset(&data,0,sizeof(data));

    if(checkValidIndexForResponse(self,indx) == DATA_UTIL_TRUE)
    {
        ret_status = DATA_UTIL_STATUS_ERROR;
        actual_indx = getActualRetreivalIndex(self, indx);

        navt_status = NAVTOOLS_API_GetParameter_AtIndex(self->nav_tool_resp_handle,
                                                        actual_indx,
                                                        1,
                                                        prop_num,
                                                        required_data,
                                                        &data);
        if(navt_status == NAVT_STATUS_OK)
        {
            upnp_class = (char *)Util_Get_String_From_SysString(data.sys_string);

            if(upnp_class)
            {
                MAG_LOG_INFO(("UPNP CLASS of the object is %s", upnp_class));

                ret_status = DATA_UTIL_STATUS_OK;
                if(strcmp(upnp_class, "object.item.audioItem") == 0)
                {
                    *object_type = DATA_UTIL_OBJECT_TYPE_AUDIO;
                }
                else if(strcmp(upnp_class, "object.item.audioItem.musicTrack") == 0)
                {
                    *object_type = DATA_UTIL_OBJECT_TYPE_AUDIO;
                }
                else if(strcmp(upnp_class, "object.item.videoItem") == 0)
                {
                    *object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
                }
                else if(strcmp(upnp_class, "object.item.videoItem.movie") == 0)
                {
                    *object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
                }
                else if(strcmp(upnp_class, "object.item.videoItem.videoBroadcast") == 0)
                {
                    *object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
                }
#if 0  /* Currently Remote Reminder is not Supported */
                else if(strcmp(upnp_class, "object.item.ndsReminder") == 0)
                {
                    *object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
                }
#endif
                else
                {
                    *object_type = DATA_UTIL_OBJECT_TYPE_UNDEF;
                }

                AggregatorMgrFreeMemory(upnp_class);
            }

            if (data.sys_string != SYSTEMSTRING_NULL_HANDLE)
            {
                SYSTEMSTRING_Destroy(data.sys_string);
            }
        }
        else
        {
            MAG_LOG_ERROR(("NAVTOOLS_API_GetParameter_AtIndex failed status = %u",
                           navt_status));
        }
    }
    else
    {
        MAG_LOG_ERROR(("Invalid index passed !!!"));
    }

    MAG_FN_EXIT(ret_status);

    return ret_status;
}


/** @brief UPNP Data Util Callback to retreive the number of instances of the property available
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @param [in] property_id - Property id of the property
 *  @param [out] number_of_instance - No. of instances of the property
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

DATA_UTIL_STATUS UPNP_DU_get_property_num_instance(struct data_util_response * data_util_response,
                                  DATA_UTIL_ULONG index_to_retrieve,
                                  DATA_PROPERTY_ID property_id,
                                  DATA_UTIL_ULONG * number_of_instance)
{
    UPNP_DATA_RESPONSE *self = (UPNP_DATA_RESPONSE *)data_util_response;
    NAVT_REQ_PROPERTY_TYPE prop_num;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_ERROR;
    NAVT_ULONG actual_indx = 0;
    NAVT_STATUS navt_status = NAVT_STATUS_OK;

    if(checkValidIndexForResponse(self,index_to_retrieve) == DATA_UTIL_TRUE)
    {
        ret_status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
        if(ret_status == DATA_UTIL_STATUS_OK)
        {
            actual_indx = getActualRetreivalIndex(self, index_to_retrieve);

            navt_status = NAVTOOLS_API_GetProperty_count(self->nav_tool_resp_handle,
                                            actual_indx,
                                            prop_num,
                                            (NAVT_ULONG *)number_of_instance);

            ret_status = (navt_status == NAVT_STATUS_OK)? DATA_UTIL_STATUS_OK : DATA_UTIL_STATUS_ERROR;
        }
    }

    return ret_status;
}

/** @brief UPNP Data Util Callback to retreive a property which is of type BOOL
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @param [in] instance_to_retrieve - Property instance to be retreived
 *  @param [in] property_id - Property id of the property
 *  @param [out] bool_data - Property value to be returned
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

DATA_UTIL_STATUS UPNP_DU_get_property_bool(struct data_util_response * data_util_response,
                                       DATA_UTIL_ULONG index_to_retrieve,
                                       DATA_UTIL_ULONG instance_to_retrieve,
                                       DATA_PROPERTY_ID property_id,
                                       DATA_UTIL_BOOL *bool_data)
{
    UPNP_DATA_RESPONSE *self = (UPNP_DATA_RESPONSE *)data_util_response;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_ERROR;
    NAVT_REQ_PROPERTY_TYPE prop_num;
    NAVT_STATUS navt_status = NAVT_STATUS_OK;
    NAVT_REQUESTED_DATA_TYPES data;
    NAVT_ULONG actual_indx = 0;

    MAG_DECLARE_FN();
    MAG_LOG_INFO(("index to retrieve = %d property id = %d\n",index_to_retrieve,property_id));

    memset(&data,0,sizeof(data));
    *bool_data = DATA_UTIL_FALSE;

    if(checkValidIndexForResponse(self,index_to_retrieve) == DATA_UTIL_TRUE)
    {
        ret_status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
        if(ret_status == DATA_UTIL_STATUS_OK)
        {
            ret_status = DATA_UTIL_STATUS_ERROR;
            actual_indx = getActualRetreivalIndex(self, index_to_retrieve);

            navt_status = NAVTOOLS_API_GetParameter_AtIndex(self->nav_tool_resp_handle,
                                                            actual_indx,
                                                            1,
                                                            prop_num,DATATYPE_BOOL,&data);
            if(navt_status == NAVT_STATUS_OK)
            {
                *bool_data = (data.bool_value == NAVT_TRUE)?DATA_UTIL_TRUE: DATA_UTIL_FALSE;
                ret_status = DATA_UTIL_STATUS_OK;
                MAG_LOG_INFO(("Property value returned = %u",*bool_data));
            }
        }
    }

    return ret_status;
}

/** @brief UPNP data Util Callback to retreive a property which is of type Byte
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @param [in] instance_to_retrieve - Property instance to be retreived
 *  @param [in] property_id - Property id of the property
 *  @param [out] byte_data - Property value to be returned
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */


DATA_UTIL_STATUS UPNP_DU_get_property_byte(struct data_util_response * data_util_response,
                                       DATA_UTIL_ULONG index_to_retrieve,
                                       DATA_UTIL_ULONG instance_to_retrieve,
                                       DATA_PROPERTY_ID property_id,
                                       DATA_UTIL_UBYTE * byte_data)
{
    UPNP_DATA_RESPONSE *self = (UPNP_DATA_RESPONSE *)data_util_response;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_ERROR;
    NAVT_REQ_PROPERTY_TYPE prop_num;
    NAVT_STATUS navt_status = NAVT_STATUS_OK;
    NAVT_REQUESTED_DATA_TYPES data;
    NAVT_ULONG actual_indx = 0;

    MAG_DECLARE_FN();
    MAG_LOG_INFO(("index to retrieve = %d property id = %d\n",index_to_retrieve,property_id));

    memset(&data,0,sizeof(data));
    *byte_data = 0;

    if(checkValidIndexForResponse(self,index_to_retrieve) == DATA_UTIL_TRUE)
    {
        ret_status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
        if(ret_status == DATA_UTIL_STATUS_OK)
        {
            ret_status = DATA_UTIL_STATUS_ERROR;
            actual_indx = getActualRetreivalIndex(self, index_to_retrieve);
            navt_status = NAVTOOLS_API_GetParameter_AtIndex(self->nav_tool_resp_handle,
                                                            actual_indx,
                                                            1,
                                                            prop_num,DATATYE_CHAR,&data);
            if(navt_status == NAVT_STATUS_OK)
            {
                *byte_data = data.char_value;
                ret_status = DATA_UTIL_STATUS_OK;

                MAG_LOG_INFO(("Property value returned = %u",*byte_data));
            }
        }
    }

    return ret_status;
}

/** @brief UPNP Data Util Callback to retreive a property which is of type SHORT
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @param [in] instance_to_retrieve - Property instance to be retreived
 *  @param [in] property_id - Property id of the property
 *  @param [out] short_data - Property value to be returned
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

DATA_UTIL_STATUS UPNP_DU_get_property_short(struct data_util_response * data_util_response,
                                         DATA_UTIL_ULONG index_to_retrieve,
                                         DATA_UTIL_ULONG instance_to_retrieve,
                                         DATA_PROPERTY_ID property_id,
                                         DATA_UTIL_USHORT * short_data)
{
    UPNP_DATA_RESPONSE *self = (UPNP_DATA_RESPONSE *)data_util_response;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_ERROR;
    NAVT_REQ_PROPERTY_TYPE prop_num;
    NAVT_STATUS navt_status = NAVT_STATUS_OK;
    NAVT_REQUESTED_DATA_TYPES data;
    NAVT_REQ_PROPERTY_DATA_TYPE required_data = DATATYPE_ULONG;
    NAVT_ULONG actual_indx = 0;

    MAG_DECLARE_FN();
    MAG_LOG_INFO(("index to retrieve = %d property id = %d\n",index_to_retrieve,property_id));

    memset(&data,0,sizeof(data));
    *short_data = 0;

    if(checkValidIndexForResponse(self,index_to_retrieve) == DATA_UTIL_TRUE)
    {
        ret_status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
        if(ret_status == DATA_UTIL_STATUS_OK)
        {
            ret_status = DATA_UTIL_STATUS_ERROR;
            actual_indx = getActualRetreivalIndex(self, index_to_retrieve);

            navt_status = NAVTOOLS_API_GetParameter_AtIndex(self->nav_tool_resp_handle,
                                                            actual_indx,
                                                            1,
                                                            prop_num,required_data,&data);
            if(navt_status == NAVT_STATUS_OK)
            {
                *short_data = (DATA_UTIL_USHORT)data.ulong_value;
                ret_status = DATA_UTIL_STATUS_OK;

                MAG_LOG_INFO(("Property value returned = %u",*short_data));
            }
        }
    }
    return ret_status;
}

/** @brief UPNP Data Util Callback to retreive a property which is of type LONG
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @param [in] instance_to_retrieve - Property instance to be retreived
 *  @param [in] property_id - Property id of the property
 *  @param [out] long_data - Property value to be returned
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

DATA_UTIL_STATUS UPNP_DU_get_property_long(struct data_util_response * data_util_response,
                                       DATA_UTIL_ULONG index_to_retrieve,
                                       DATA_UTIL_ULONG instance_to_retrieve,
                                       DATA_PROPERTY_ID property_id,
                                       DATA_UTIL_ULONG * long_data)
{
    UPNP_DATA_RESPONSE *self = (UPNP_DATA_RESPONSE *)data_util_response;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_ERROR;
    NAVT_REQ_PROPERTY_TYPE prop_num;
    NAVT_STATUS navt_status = NAVT_STATUS_OK;
    NAVT_REQUESTED_DATA_TYPES data;
    NAVT_REQ_PROPERTY_DATA_TYPE required_data = DATATYPE_ULONG;
    NAVT_ULONG actual_indx = 0;

    MAG_DECLARE_FN();
    MAG_LOG_INFO(("index to retrieve = %d property id = %d\n",index_to_retrieve,property_id));

    memset(&data,0,sizeof(data));
    *long_data = 0;

    if(checkValidIndexForResponse(self,index_to_retrieve) == DATA_UTIL_TRUE)
    {
        ret_status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
        if(ret_status == DATA_UTIL_STATUS_OK)
        {
            ret_status = DATA_UTIL_STATUS_ERROR;
            actual_indx = getActualRetreivalIndex(self, index_to_retrieve);
            navt_status = NAVTOOLS_API_GetParameter_AtIndex(self->nav_tool_resp_handle,
                                                            actual_indx,
                                                            1,
                                                            prop_num,
                                                            required_data,&data);
            if(navt_status == NAVT_STATUS_OK)
            {
                *long_data = data.ulong_value;
                ret_status = DATA_UTIL_STATUS_OK;

                MAG_LOG_INFO(("Property value returned = %u",*long_data));
            }
        }
    }

    return ret_status;
}

/** @brief UPNP Data Util Callback to retreive a property which is of type BOOL
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @param [in] instance_to_retrieve - Property instance to be retreived
 *  @param [in] property_id - Property id of the property
 *  @param [out] string_data - System String handle for the property returned
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

DATA_UTIL_STATUS UPNP_DU_get_property_string(struct data_util_response * data_util_response,
                                         DATA_UTIL_ULONG index_to_retrieve,
                                         DATA_UTIL_ULONG instance_to_retrieve,
                                         DATA_PROPERTY_ID property_id,
                                         DATA_STRING_HANDLE * string_data)
{
    UPNP_DATA_RESPONSE *self = (UPNP_DATA_RESPONSE *)data_util_response;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_ERROR;
    NAVT_REQ_PROPERTY_TYPE prop_num;
    NAVT_STATUS navt_status = NAVT_STATUS_OK;
    NAVT_REQUESTED_DATA_TYPES data;
    NAVT_REQ_PROPERTY_DATA_TYPE required_data = DATATYPE_SYSTEM_STRING;
    NAVT_ULONG actual_indx = 0;
    char *temp_data = NULL;

    MAG_DECLARE_FN();
    MAG_LOG_INFO((" index to retrieve = %d property id = %d\n",index_to_retrieve,property_id));

    memset(&data,0,sizeof(data));

    *string_data = 0;

    if(checkValidIndexForResponse(self,index_to_retrieve) == DATA_UTIL_TRUE)
    {
        switch(property_id)
        {
            case DATA_UTIL_PROPERTY_UDN:
            {
                temp_data = GetDeviceUDNFromBrowseEntity(self->browse_entity);
                if(temp_data)
                {
                    if(Util_CreateDefaultSystemString((uint8_t *)temp_data,
                                strlen(temp_data),
                                string_data) == MAG_STATUS_OK)
                    {
                        ret_status = DATA_UTIL_STATUS_OK;
                    }
                }
            }
            break;

            case DATA_UTIL_PROPERTY_FRIENDLY_NAME:
            {
                temp_data = GetFriendlyNameFromBrowseEntity(self->browse_entity);
                if(temp_data)
                {
                    if(Util_CreateDefaultSystemString((uint8_t *)temp_data,
                                strlen(temp_data),
                                string_data) == MAG_STATUS_OK)
                    {
                        ret_status = DATA_UTIL_STATUS_OK;
                    }
                }
            }
            break;


            default:
            {
                ret_status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
                if(ret_status == DATA_UTIL_STATUS_OK)
                {
                    ret_status = DATA_UTIL_STATUS_ERROR;
                    actual_indx = getActualRetreivalIndex(self, index_to_retrieve);
                    navt_status = NAVTOOLS_API_GetParameter_AtIndex(self->nav_tool_resp_handle,
                                                                    actual_indx,
                                                                    1,
                                                                    prop_num,
                                                                    required_data,
                                                                    &data);
                    if(navt_status == NAVT_STATUS_OK)
                    {
                        *string_data = data.sys_string;
                        ret_status = DATA_UTIL_STATUS_OK;
                    }
                }
            }
            break;
        }
    }

    return ret_status;
}


/** @brief UPNP Data Util Callback that is called to notify that retreival of all the objects is complete
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

DATA_UTIL_STATUS UPNP_DU_data_retrieval_complete(struct data_util_response * data_util_response)
{
    UPNP_DATA_RESPONSE *self = (UPNP_DATA_RESPONSE *)data_util_response;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_ERROR;
    UPNP_DEVICE_BROWSE_ENTITY *item_browsed = self->browse_entity;

    if(NAVT_STATUS_OK == NAVTOOLS_API_DestroyRespHandle(self->nav_tool_resp_handle))
    {
        ret_status =  DATA_UTIL_STATUS_OK;
    }

    /* Reset the aggregation flag */
    SetAggregationStatus(MAG_FALSE);

    /* Notify aggregation completed callback if registered */
    if (NULL != item_browsed->aggregate_info)
    {
        MAG_LOG_INFO(("Posting Aggregation completed callback: SUCCESS"));

        PostAggregateItemCb(MAG_AGGREGATE_STATUS_SUCCESS);
    }

    PostAggregateEvent();

    return ret_status;
}



