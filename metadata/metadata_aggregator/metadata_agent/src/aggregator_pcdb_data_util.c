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

/*
@brief :- implementation of data util module to fetch data from pcdb
@Author :- Srinivasa Raghavan
*/

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "systemlang.h"
#include "aggregator_pcdb_data_util.h"
#include "aggregator_debug.h"
#include "aggregator_util.h"
#include "aggregator_device_mgr.h"

#include "magtype.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

/* TBD - Check what should these values be for local catalog device */
#define LOCAL_UDN             "LOCAL_CATALOG"
#define LOCAL_FRIENDLY_NAME   "THIS SERVER"

/** Maximum length of a printf string formatted with %lu */
#define MAX_STR_FORMATTED_UINT_LEN      (10 + 1)

extern MAG_STATUS PostAggregateEvent(void);
extern DATA_UTIL_STATUS Convert_Util_Prop_To_PCDB_Prop(DATA_PROPERTY_ID data_util_prop_id,
                                                       PCDB_PROP *pcdb_prop_id);

void init_pcdb_sort_params(PCDB_SORT_CRITERIA_LIST *self_sort_param);
void init_pcdb_data_util(PCDB_DATA_RESPONSE *self);
void load_data_util_response_with_pcdb_handlers(struct data_util_response * self);
DATA_UTIL_BOOL IsValidSearchResultIndex(DATA_UTIL_ULONG index, PCDB_DATA_RESPONSE *self);
DATA_UTIL_ULONG getActualIndextoRetrieve(PCDB_DATA_RESPONSE *self,
                                         DATA_UTIL_ULONG index_to_retrieve);
DATA_UTIL_ULONG GetRemainingObjCount(PCDB_DATA_RESPONSE *self);

void init_pcdb_sort_params(PCDB_SORT_CRITERIA_LIST *self_sort_param)
{
    memset(self_sort_param,0,sizeof(PCDB_SORT_CRITERIA_LIST));
    self_sort_param->num_sort_criterion = 0;
}

void init_pcdb_search_params(PCDB_SEARCH_PARAM *self_search_params)
{
    self_search_params->is_Autorefresh = XFALSE;
    self_search_params->is_RelSoreCalcEn = XFALSE;
    self_search_params->is_unique_title = XFALSE;
    self_search_params->max_results_req = 0xFFFFFFFF; /* Set to max of ULONG */
    self_search_params->num_of_params = 0;
    self_search_params->partial_threshold = 0;
    self_search_params->pParam_bag = NULL;
    self_search_params->resultEncoding = SYSTEMSTRING_ENCODING_UTF8;
    self_search_params->resultLang = SYSTEMLANG_ANY;
    init_pcdb_sort_params(&self_search_params->sort_criteria);
    self_search_params->time_out_limit = 0;
}

void init_pcdb_data_util(PCDB_DATA_RESPONSE *self)
{
    memset(self,0,sizeof(PCDB_DATA_RESPONSE));
    self->session_handle = PCDB_INVALID_SESSION_HANDLE;
    init_pcdb_search_params(&self->p_searchParam);
    self->data_response_initialized = MAG_FALSE;
    self->search_status = PCDB_SEARCH_STATUS_UNDEF;
    self->num_of_search_results = 0;
    self->num_of_objects_written = 0;
}


void load_pcdb_data_util_with_handlers(PCDB_DATA_RESPONSE *self)
{
    load_data_util_response_with_pcdb_handlers(&self->response_handlers);
    self->data_response_initialized = MAG_TRUE;
}

void load_data_util_response_with_pcdb_handlers(struct data_util_response * self)
{
    self->data_retrieval_complete = PCDB_DU_data_retrieval_complete;
    self->finish_data_retrieval = PCDB_DU_finish_object_retrieval;
    self->get_number_of_instance_of_property = PCDB_DU_get_property_num_instance;
    self->get_obj_type = PCDB_DU_get_object_type;
    self->get_property_byte = PCDB_DU_get_property_byte;
    self->get_property_long = PCDB_DU_get_property_long;
    self->get_property_short = PCDB_DU_get_property_short;
    self->get_property_string = PCDB_DU_get_property_string;
    self->get_property_bool = PCDB_DU_get_property_bool;
    self->start_retrieval_at_index = PCDB_DU_start_object_retrieval;
}


DATA_UTIL_BOOL IsValidSearchResultIndex(DATA_UTIL_ULONG indx, PCDB_DATA_RESPONSE *self)
{
    if(indx < self->num_of_search_results)
    {
        return DATA_UTIL_TRUE;
    }

    return DATA_UTIL_FALSE;
}

DATA_UTIL_ULONG getActualIndextoRetrieve(PCDB_DATA_RESPONSE *self,
                                         DATA_UTIL_ULONG index_to_retrieve)
{
    DATA_UTIL_ULONG ret_val = 0;
    ret_val = (self->retrieval_offset*self->retrieval_factor) + index_to_retrieve;
    return ret_val;
}

DATA_UTIL_ULONG GetRemainingObjCount(PCDB_DATA_RESPONSE *self)
{
    DATA_UTIL_ULONG count = 0;

    MAG_DECLARE_FN();
    MAG_LOG_INFO(("num_of_objects_written = %lu, num_of_search_results = %lu",
                  self->num_of_objects_written, self->num_of_search_results));

    if(self->num_of_objects_written < self->num_of_search_results)
    {
        count = self->num_of_search_results - self->num_of_objects_written;
    }

    return count;
}

/** @brief PCDB DATA UTIL Callback to notify the retreival of the object at the index starts
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

DATA_UTIL_STATUS PCDB_DU_start_object_retrieval(struct data_util_response * data_util_response,
                                                DATA_UTIL_ULONG index_to_retrieve)
{
    PCDB_DATA_RESPONSE *self = (PCDB_DATA_RESPONSE *)data_util_response;
    XSTATUS pcdb_ret_status = XSTATUS_ERROR;
    PCDB_CALLBACK_TYPE callback_type = PCDB_CALLBACK_TYPE_CLIENT_CONTEX;
    DATA_UTIL_ULONG actual_index_to_retrieve;
    XULONG no_of_prog_ids = 1;

    MAG_DECLARE_FN();

    if(IsValidSearchResultIndex(index_to_retrieve, self) == DATA_UTIL_TRUE)
    {
        actual_index_to_retrieve = getActualIndextoRetrieve(self,index_to_retrieve);

        MAG_LOG_INFO(("index_to_retrieve = %lu, actual_index_to_retrieve = %lu ",
                      index_to_retrieve,actual_index_to_retrieve));

        pcdb_ret_status = PCDB_GetResultProgramIds(self->session_handle,
            actual_index_to_retrieve, &no_of_prog_ids ,&self->program_id,callback_type);

        if(pcdb_ret_status == XSTATUS_OK)
        {
            pcdb_ret_status = PCDB_StartRetriveResultForProgId(self->session_handle,
                                                self->program_id,callback_type);

            if(pcdb_ret_status == XSTATUS_OK)
                return DATA_UTIL_STATUS_OK;
        }
    }
    return DATA_UTIL_STATUS_ERROR;
}

/** @brief PCDB Data Util Callback to notify the retreival of the object at the index has ended
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] indx - Object index starting from zero.
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

DATA_UTIL_STATUS PCDB_DU_finish_object_retrieval(struct data_util_response * data_util_response,
                                                  DATA_UTIL_ULONG indx)
{
    PCDB_DATA_RESPONSE *self = (PCDB_DATA_RESPONSE *)data_util_response;
    XPROGRAM_ID program_id = self->program_id;
    PCDB_CALLBACK_TYPE callback_type = PCDB_CALLBACK_TYPE_CLIENT_CONTEX;

    if(XSTATUS_OK == PCDB_StopRetriveResultForProgId(self->session_handle,program_id,callback_type))
        return DATA_UTIL_STATUS_OK;

    return DATA_UTIL_STATUS_ERROR;
}

/** @brief PCDB Data Callback to get object type at the particular index
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] indx - Object index starting from zero.
 *  @param [out] object_type - Object type of the object
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */
DATA_UTIL_STATUS PCDB_DU_get_object_type(struct data_util_response * self,
                                            DATA_UTIL_ULONG indx,
                                            DATA_UTIL_OBJECT_TYPE *object_type)
{
    if(IsValidSearchResultIndex(indx, (PCDB_DATA_RESPONSE*)self) == DATA_UTIL_TRUE)
    {
        *object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
        return DATA_UTIL_STATUS_OK;
    }
    return DATA_UTIL_STATUS_ERROR;
}



/** @brief PCDB Data Util Callback to retreive the number of instances of the property available
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @param [in] property_id - Property id of the property
 *  @param [out] number_of_instance - No. of instances of the property
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

DATA_UTIL_STATUS PCDB_DU_get_property_num_instance(struct data_util_response * self,
                                                  DATA_UTIL_ULONG index_to_retrieve,
                                                  DATA_PROPERTY_ID property_id,
                                                  DATA_UTIL_ULONG * number_of_instance)
{
    *number_of_instance = 1; /*All the properties from pcdb has only one instance*/
    return DATA_UTIL_STATUS_OK;
}

/** @brief PCDB data Util Callback to retreive a property which is of type Byte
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

DATA_UTIL_STATUS PCDB_DU_get_property_byte(struct data_util_response * data_util_response,
                                            DATA_UTIL_ULONG index_to_retrieve,
                                            DATA_UTIL_ULONG instance_to_retrieve,
                                            DATA_PROPERTY_ID property_id,
                                            DATA_UTIL_UBYTE *byte_data)
{
    PCDB_DATA_RESPONSE *self = (PCDB_DATA_RESPONSE *)data_util_response;
    XPROGRAM_ID program_id = self->program_id;
    XUCHAR *data_to_retreive = (XUCHAR *)byte_data;
    PCDB_PROP property_to_retrieve = E_PCDB_PROP_UNDEF;

    MAG_DECLARE_FN();
    MAG_LOG_PARAMS(("index_to_retrieve = %lu, instance = %lu property_id = %lu, byte_data = %p",
                    index_to_retrieve, instance_to_retrieve, property_id, byte_data));

    if(IsValidSearchResultIndex(index_to_retrieve, self) == DATA_UTIL_TRUE)
    {
        Convert_Util_Prop_To_PCDB_Prop(property_id, &property_to_retrieve);

        MAG_LOG_INFO(("Property_to_retreive = %lu", property_to_retrieve));

        if((program_id != XPROGRAM_ID_ILLEGAL)&&(XSTATUS_OK == PCDB_GetPropChar(self->session_handle,
                    program_id,property_to_retrieve,data_to_retreive)))
        return DATA_UTIL_STATUS_OK;
    }

    return DATA_UTIL_STATUS_ERROR;
}

/** @brief PCDB Data Util Callback to retreive a property which is of type SHORT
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

DATA_UTIL_STATUS PCDB_DU_get_property_short(struct data_util_response * data_util_response,
                                         DATA_UTIL_ULONG index_to_retrieve,
                                         DATA_UTIL_ULONG instance_to_retrieve,
                                         DATA_PROPERTY_ID property_id,
                                         DATA_UTIL_USHORT * short_data)
{
    PCDB_DATA_RESPONSE *self = (PCDB_DATA_RESPONSE *)data_util_response;
    XPROGRAM_ID program_id = self->program_id;
    XUSHORT *data_to_retreive = (XUSHORT *)short_data;
    PCDB_PROP property_to_retrieve = E_PCDB_PROP_UNDEF;

    MAG_DECLARE_FN();
    MAG_LOG_PARAMS(("index_to_retrieve = %lu, instance = %lu property_id = %lu, short_data = %p",
                    index_to_retrieve, instance_to_retrieve, property_id, short_data));

    if(IsValidSearchResultIndex(index_to_retrieve, self) == DATA_UTIL_TRUE)
    {
        Convert_Util_Prop_To_PCDB_Prop(property_id, &property_to_retrieve);

        MAG_LOG_INFO(("Property_to_retreive = %lu", property_to_retrieve));

        if((program_id != XPROGRAM_ID_ILLEGAL)&&
                    (XSTATUS_OK == PCDB_GetPropShort(self->session_handle,
                    program_id,property_to_retrieve,data_to_retreive)))
        return DATA_UTIL_STATUS_OK;
    }
    return DATA_UTIL_STATUS_ERROR;
}

/** @brief PCDB Data Util Callback to retreive a property which is of type LONG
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

DATA_UTIL_STATUS PCDB_DU_get_property_long(struct data_util_response * data_util_response,
                                      DATA_UTIL_ULONG index_to_retrieve,
                                      DATA_UTIL_ULONG instance_to_retrieve,
                                      DATA_PROPERTY_ID property_id,
                                      DATA_UTIL_ULONG * long_data)
{
    PCDB_DATA_RESPONSE *self = (PCDB_DATA_RESPONSE *)data_util_response;
    XPROGRAM_ID program_id = self->program_id;
    XULONG *data_to_retreive = (XULONG *)long_data;
    PCDB_PROP property_to_retrieve = E_PCDB_PROP_UNDEF;

    MAG_DECLARE_FN();
    MAG_LOG_PARAMS(("index_to_retrieve = %lu, instance = %lu property_id = %lu, bool_data = %p",
                    index_to_retrieve, instance_to_retrieve, property_id, long_data));

    if(IsValidSearchResultIndex(index_to_retrieve, self) == DATA_UTIL_TRUE)
    {
        Convert_Util_Prop_To_PCDB_Prop(property_id, &property_to_retrieve);

        MAG_LOG_INFO(("property_to_retrieve = %lu \n",property_to_retrieve));

        if((program_id != XPROGRAM_ID_ILLEGAL)&&(XSTATUS_OK == PCDB_GetPropLong(self->session_handle,
                    program_id,property_to_retrieve,data_to_retreive)))
                return DATA_UTIL_STATUS_OK;

    }
    return DATA_UTIL_STATUS_ERROR;
}

/** @brief PCDB Data Util Callback to retreive a property which is of type BOOL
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

DATA_UTIL_STATUS PCDB_DU_get_property_bool(struct data_util_response * data_util_response,
                                           DATA_UTIL_ULONG index_to_retrieve,
                                           DATA_UTIL_ULONG instance_to_retrieve,
                                           DATA_PROPERTY_ID property_id,
                                           DATA_UTIL_BOOL *bool_data)
{
    PCDB_DATA_RESPONSE *self = (PCDB_DATA_RESPONSE *)data_util_response;
    XPROGRAM_ID program_id = self->program_id;
    XBOOL *data_to_retreive = (XBOOL *)bool_data;
    PCDB_PROP property_to_retrieve = E_PCDB_PROP_UNDEF;

    MAG_DECLARE_FN();

    MAG_LOG_PARAMS(("index_to_retrieve = %lu, instance = %lu property_id = %lu, bool_data = %p",
                    index_to_retrieve, instance_to_retrieve, property_id, bool_data));

    if(IsValidSearchResultIndex(index_to_retrieve, self) == DATA_UTIL_TRUE)
    {
        Convert_Util_Prop_To_PCDB_Prop(property_id, &property_to_retrieve);

        MAG_LOG_INFO(("Property_to_retreive = %lu", property_to_retrieve));

        if((program_id != XPROGRAM_ID_ILLEGAL)&&(XSTATUS_OK == PCDB_GetPropBool(self->session_handle,
                    program_id,property_to_retrieve,data_to_retreive)))

        return DATA_UTIL_STATUS_OK;
    }

    return DATA_UTIL_STATUS_ERROR;
}

/** @brief PCDB Data Util Callback to retreive a property which is of type BOOL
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

DATA_UTIL_STATUS PCDB_DU_get_property_string(struct data_util_response * data_util_response,
                                           DATA_UTIL_ULONG index_to_retrieve,
                                           DATA_UTIL_ULONG instance_to_retrieve,
                                           DATA_PROPERTY_ID property_id,
                                           DATA_STRING_HANDLE *string_data)
{
    PCDB_DATA_RESPONSE *self = (PCDB_DATA_RESPONSE *)data_util_response;
    XPROGRAM_ID program_id = self->program_id;
    PCDB_STRING_DATA data_to_retreive;
    PCDB_PROP property_to_retrieve = E_PCDB_PROP_UNDEF;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_INVALID_PARAMS;
    MAG_STATUS status;
    uint8_t temp_buffer[MAX_STR_FORMATTED_UINT_LEN] = {0};

    MAG_DECLARE_FN();
    MAG_LOG_PARAMS(("index_to_retrieve = %lu, instance = %lu property_id = %lu, string_data = %p",
                    index_to_retrieve, instance_to_retrieve, property_id, string_data));

    if(IsValidSearchResultIndex(index_to_retrieve, self) == DATA_UTIL_TRUE)
    {
        switch(property_id)
        {
            case DATA_UTIL_PROPERTY_UDN:
            {
                status = Util_CreateDefaultSystemString((uint8_t *)LOCAL_UDN,
                                                   strlen(LOCAL_UDN),
                                                   string_data);
                ret_status = (status == MAG_STATUS_OK) ? DATA_UTIL_STATUS_OK : DATA_UTIL_STATUS_ERROR;
            }
            break;

            case DATA_UTIL_PROPERTY_FRIENDLY_NAME:
            {
                status = Util_CreateDefaultSystemString((uint8_t *)LOCAL_FRIENDLY_NAME,
                                                   strlen(LOCAL_FRIENDLY_NAME),
                                                   string_data);

                ret_status = (status == MAG_STATUS_OK) ? DATA_UTIL_STATUS_OK : DATA_UTIL_STATUS_ERROR;
            }
            break;

            case DATA_UTIL_PROPERTY_OBJECT_ID:
            {
                snprintf((char *)temp_buffer, sizeof(temp_buffer), "%lu", program_id);

                status = Util_CreateDefaultSystemString(temp_buffer,
                                                   strlen((char *)temp_buffer),
                                                   string_data);
                ret_status = (status == MAG_STATUS_OK) ? DATA_UTIL_STATUS_OK : DATA_UTIL_STATUS_ERROR;

            }
            break;

            default:
            {
                Convert_Util_Prop_To_PCDB_Prop(property_id, &property_to_retrieve);

                MAG_LOG_INFO(("index to retrieve = %d property_to_retrieve  = %u \n",
                              index_to_retrieve,property_to_retrieve));

                data_to_retreive.string_type     = PCDB_STRING_TYPE_SYSTEM_STRING;

                if((program_id != XPROGRAM_ID_ILLEGAL)&&(XSTATUS_OK == PCDB_GetPropString(self->session_handle,
                            program_id,property_to_retrieve,&data_to_retreive)))
                {
                    *string_data = data_to_retreive.string.system_string;
                     ret_status = DATA_UTIL_STATUS_OK;
                }
            }
            break;
        }
    }
    return ret_status;
}

/** @brief PCDB Data Util Callback that is called to notify that retreival of all the objects is complete
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

DATA_UTIL_STATUS PCDB_DU_data_retrieval_complete(struct data_util_response * self)
{

    /* Reset the aggregation flag */
    SetAggregationStatus(MAG_FALSE);

    PostAggregateEvent();

    return DATA_UTIL_STATUS_OK;
}


