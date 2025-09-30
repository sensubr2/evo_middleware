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

    @brief :- this file extends data_util_api.h.
    defines structures related to pcdb_data_utility.

*/
#ifndef AGGREGATOR_PCDB_DATA_UTIL_H__
#define AGGREGATOR_PCDB_DATA_UTIL_H__
#include "data_util_api.h"
#include "pcdbif.h"
#include "magtype.h"
#include "semaphore.h"

#ifdef __cplusplus
extern "C" {
#endif

#if _WIN32
#define snprintf _snprintf
#endif

#define MAX_NO_OF_OBJS_TO_WRITE_AT_ONCE           (10u)

typedef struct pcdb_data_util_response
{
    struct data_util_response  response_handlers;/* This should always be the first member */
    MAG_BOOL data_response_initialized;
    PCDB_SESSION_HANDLE session_handle;
    PCDB_SEARCH_PARAM  p_searchParam;
    XPROGRAM_ID program_id;
    MAG_ULONG retrieval_offset;
    MAG_ULONG retrieval_factor;
    PCDB_SEARCH_STATUS search_status;
    MAG_ULONG num_of_search_results;
    MAG_ULONG num_of_objects_written;
}PCDB_DATA_RESPONSE;

void init_pcdb_data_util(PCDB_DATA_RESPONSE *self);
void init_pcdb_search_params(PCDB_SEARCH_PARAM *self_search_params);
void load_pcdb_data_util_with_handlers(PCDB_DATA_RESPONSE *self);
void load_data_util_response_with_pcdb_handlers(struct data_util_response * self);
DATA_UTIL_ULONG GetRemainingObjCount(PCDB_DATA_RESPONSE *self);

DATA_UTIL_STATUS PCDB_DU_get_property_bool(struct data_util_response * self,
                                                  DATA_UTIL_ULONG index_to_retrieve,
                                                  DATA_UTIL_ULONG instance_to_retrieve,
                                                  DATA_PROPERTY_ID property_id,
                                                  DATA_UTIL_BOOL *bool_data);

DATA_UTIL_STATUS PCDB_DU_get_property_byte(struct data_util_response * self,
                                            DATA_UTIL_ULONG index_to_retrieve,
                                            DATA_UTIL_ULONG instance_to_retrieve,
                                            DATA_PROPERTY_ID property_id,
                                            DATA_UTIL_UBYTE * byte_data);


DATA_UTIL_STATUS PCDB_DU_get_object_type(struct data_util_response * self,
                                        DATA_UTIL_ULONG index,
                                        DATA_UTIL_OBJECT_TYPE *object_type);

DATA_UTIL_STATUS PCDB_DU_start_object_retrieval(struct data_util_response * self, DATA_UTIL_ULONG index_to_retrieve);

DATA_UTIL_STATUS PCDB_DU_finish_object_retrieval(struct data_util_response * self,DATA_UTIL_ULONG index_to_retrieve);

DATA_UTIL_STATUS PCDB_DU_get_property_num_instance(struct data_util_response * self,
                                              DATA_UTIL_ULONG index_to_retrieve,
                                              DATA_PROPERTY_ID property_id,
                                              DATA_UTIL_ULONG * number_of_instance);

DATA_UTIL_STATUS PCDB_DU_get_property_byte(struct data_util_response * self,
                                              DATA_UTIL_ULONG index_to_retrieve,
                                              DATA_UTIL_ULONG instance_to_retrieve,
                                              DATA_PROPERTY_ID property_id,
                                              DATA_UTIL_UBYTE * byte_data);

DATA_UTIL_STATUS PCDB_DU_get_property_short(struct data_util_response * self,
                                              DATA_UTIL_ULONG index_to_retrieve,
                                              DATA_UTIL_ULONG instance_to_retrieve,
                                              DATA_PROPERTY_ID property_id,
                                              DATA_UTIL_USHORT * short_data);

DATA_UTIL_STATUS PCDB_DU_get_property_long(struct data_util_response * self,
                                              DATA_UTIL_ULONG index_to_retrieve,
                                              DATA_UTIL_ULONG instance_to_retrieve,
                                              DATA_PROPERTY_ID property_id,
                                              DATA_UTIL_ULONG * long_data);

DATA_UTIL_STATUS PCDB_DU_data_retrieval_complete(struct data_util_response * self);

DATA_UTIL_STATUS PCDB_DU_get_property_string(struct data_util_response * self,
                                              DATA_UTIL_ULONG index_to_retrieve,
                                              DATA_UTIL_ULONG instance_to_retrieve,
                                              DATA_PROPERTY_ID property_id,
                                              DATA_STRING_HANDLE * string_data);

void init_pcdb_search_params(PCDB_SEARCH_PARAM *self_search_params);
void load_pcdb_data_util_with_handlers(PCDB_DATA_RESPONSE *self);

#ifdef __cplusplus
}
#endif
#endif /*AGGREGATOR_PCDB_DATA_UTIL_H__*/

