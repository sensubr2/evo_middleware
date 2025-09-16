/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : ppm_local_agent.h
 *       Author       : ShrinivasK,
 *       Created      : 10/14/2014 02:50:07 PM
 *       Originated   :
 *       Description  : PPM Local Agent booking with EMD support
 *
 **************************************************************************************/

#ifndef _PPM_LA_BOOKING_H_
#define _PPM_LA_BOOKING_H_

PPM_INT_STATUS PPM_LA_AddBooking(
                                PPM_API_REQUEST_HANDLE        request_handle,
                                uint32_t                      request_count,
                                PPM_INT_PARAMS_ARR           *int_params_arr,
                                PPM_API_RESPONSE_EXTRA_INFO  *extra_info);

PPM_INT_STATUS PPM_LA_AddEventBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                UBYTE                          *content_identifier);
#endif

