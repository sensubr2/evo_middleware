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
 *  Project Name        : PPM
 *  Task/Module Name    : PPM Local Agent
 *  File Name           : ppm_local_agent_booking.h
 *  Author              : ShrinivasK
 *  Originated          :
 *
 *  Description         : PPM Local Agent booking implementation.
 *
 ******************************************************************************/

#ifndef _PPM_LOCAL_AGENT_BOOKING_
#define _PPM_LOCAL_AGENT_BOOKING_

/* @brief : PPM Check booking type and call corresponding booking api */
PPM_INT_STATUS PPM_LocalAgent_AddBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                uint32_t                        request_count,
                                PPM_INT_PARAMS_ARR             *int_params_arr,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info);


/* @brief : PPM add event booking (RECORD / REMIND) */
PPM_INT_STATUS PPM_LocalAgent_AddEventBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                XTV_BOOKING_TYPE                xtv_booking_type,
                                UBYTE                          *content_identifier);

/* @brief : PPM add Series booking */
PPM_INT_STATUS PPM_LocalAgent_AddSeriesBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                XTV_BOOKING_TYPE                xtv_booking_type,
                                UBYTE                          *content_identifier);


#endif /* _PPM_LOCAL_AGENT_BOOKING_ */
