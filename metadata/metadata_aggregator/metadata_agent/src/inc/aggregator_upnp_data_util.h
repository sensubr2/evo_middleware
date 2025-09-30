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
    defines structures related to upnp_data_utility.
    @Author :- Srinivasa Raghavan

*/
#ifndef AGGREGATOR_UPNP_DATA_UTIL_H__
#define AGGREGATOR_UPNP_DATA_UTIL_H__
#include <string.h>
#include "data_util_api.h"
#include "systemutil_xml.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "navt_port.h"
#include "navtools.h"
#include "magtype.h"


#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "naviapi.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct upnp_data_util_response
{
    struct data_util_response  response_handlers;
    NAVT_ULONG nav_tool_resp_handle;
    NAVT_ULONG num_of_items;
    NAVT_ULONG retrieval_offset;
    void *browse_entity;
}UPNP_DATA_RESPONSE;


void init_upnp_data_util(UPNP_DATA_RESPONSE *self);

void load_upnp_data_util_with_handlers(UPNP_DATA_RESPONSE *self);
void load_data_util_response_with_upnp_handlers(struct data_util_response * self);

DATA_UTIL_STATUS UPNP_DU_get_property_bool(struct data_util_response * self,
                                              DATA_UTIL_ULONG index_to_retrieve,
                                              DATA_UTIL_ULONG instance_to_retrieve,
                                              DATA_PROPERTY_ID property_id,
                                              DATA_UTIL_BOOL *bool_data);

DATA_UTIL_STATUS UPNP_DU_get_property_byte(struct data_util_response * self,
                                        DATA_UTIL_ULONG index_to_retrieve,
                                        DATA_UTIL_ULONG instance_to_retrieve,
                                        DATA_PROPERTY_ID property_id,
                                        DATA_UTIL_UBYTE * byte_data);


DATA_UTIL_STATUS UPNP_DU_get_object_type(struct data_util_response * self,
                                        DATA_UTIL_ULONG index,
                                        DATA_UTIL_OBJECT_TYPE *object_type);

DATA_UTIL_STATUS UPNP_DU_start_object_retrieval(struct data_util_response * self, DATA_UTIL_ULONG index_to_retrieve);

DATA_UTIL_STATUS UPNP_DU_finish_object_retrieval(struct data_util_response * self,DATA_UTIL_ULONG index_to_retrieve);

DATA_UTIL_STATUS UPNP_DU_get_property_num_instance(struct data_util_response * self,
                                              DATA_UTIL_ULONG index_to_retrieve,
                                              DATA_PROPERTY_ID property_id,
                                              DATA_UTIL_ULONG * number_of_instance);

DATA_UTIL_STATUS UPNP_DU_get_property_byte(struct data_util_response * self,
                                              DATA_UTIL_ULONG index_to_retrieve,
                                              DATA_UTIL_ULONG instance_to_retrieve,
                                              DATA_PROPERTY_ID property_id,
                                              DATA_UTIL_UBYTE * byte_data);

DATA_UTIL_STATUS UPNP_DU_get_property_short(struct data_util_response * self,
                                              DATA_UTIL_ULONG index_to_retrieve,
                                              DATA_UTIL_ULONG instance_to_retrieve,
                                              DATA_PROPERTY_ID property_id,
                                              DATA_UTIL_USHORT * short_data);

DATA_UTIL_STATUS UPNP_DU_get_property_long(struct data_util_response * self,
                                              DATA_UTIL_ULONG index_to_retrieve,
                                              DATA_UTIL_ULONG instance_to_retrieve,
                                              DATA_PROPERTY_ID property_id,
                                              DATA_UTIL_ULONG * long_data);

DATA_UTIL_STATUS UPNP_DU_data_retrieval_complete(struct data_util_response * self);

DATA_UTIL_STATUS UPNP_DU_get_property_string(struct data_util_response * self,
                                          DATA_UTIL_ULONG index_to_retrieve,
                                          DATA_UTIL_ULONG instance_to_retrieve,
                                          DATA_PROPERTY_ID property_id,
                                          DATA_STRING_HANDLE * string_data);

NAVT_REQ_PROPERTY_TYPE ConvertDataUtilPropertyToUPNPProperty(DATA_PROPERTY_ID data_util_property);


NAV_API_STATUS UPNPAggregatorObserverCallBackFn(NAV_OPERATION_HANDLE discovery_session_handle,
                                            NAV_DEVICE_MONITORED device_type_monitored,
                                            NAV_DISC_SESSION_STATUS disc_session_status);
#ifdef __cplusplus
}
#endif
#endif /*AGGREGATOR_UPNP_DATA_UTIL_H__*/

