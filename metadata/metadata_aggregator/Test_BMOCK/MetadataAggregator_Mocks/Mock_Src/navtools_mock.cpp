#include "stdafx.h"
#include "aggregator_upnp_data_util.h"


 NAVT_STATUS NAVTOOLS_API_GetProperty_count ( NAVT_ULONG  resp_handle,
                                              NAVT_ULONG  index,
                                              NAVT_REQ_PROPERTY_TYPE property_type,
                                              NAVT_ULONG  *count)
 {
	 MOCK(4,(IN(resp_handle),IN(index),IN(property_type),OUT(count)));
	 return NAVT_STATUS_OK;
 }

 NAVT_STATUS NAVTOOLS_API_DestroyRespHandle(NAVT_ULONG  resp_handle)
 {
	 MOCK(1,(IN(resp_handle)));
	 return NAVT_STATUS_OK;
 }
 NAVT_STATUS NAVTOOLS_API_GetResponse_count
                        (NAVT_IN         NAVT_ULONG  resp_handle,
                         NAVT_IN         NAVT_RESP_COUNT_TYPE  req_type_count,
                         NAVT_OUT        NAVT_ULONG  *count)
 {
	 MOCK(3,(IN(resp_handle),IN(req_type_count),OUT(count)));
	 return NAVT_STATUS_OK;
 }


 NAVT_STATUS NAVTOOLS_API_GetParameter_AtIndex( NAVT_ULONG  resp_handle,
												NAVT_ULONG  index,
												NAVT_UINT32 num_of_data,
												NAVT_REQ_PROPERTY_TYPE property_type,
												NAVT_REQ_PROPERTY_DATA_TYPE  resp_data_type,
												NAVT_REQUESTED_DATA_TYPES *data)
 {
	 MOCK(6,(IN(resp_handle),IN(index),IN(num_of_data),IN(property_type),IN(resp_data_type),IGN(data)));

	 return NAVT_STATUS_OK;
 }




