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
 *       File Name    : ppm_la_cancel.h
 *       Author       : SilambarasanM,
 *       Created      : 11/10/2014 02:50:07 PM
 *       Originated   :
 *       Description  : PPM Local Agent cancellation with EMD support
 *
 **************************************************************************************/

#ifndef _PPM_LA_CANCEL_H_
#define _PPM_LA_CANCEL_H_

PPM_INT_STATUS PPM_LA_CancelBooking(
                                PPM_API_REQUEST_HANDLE        request_handle,
                                uint32_t                      request_count,
                                PPM_INT_PARAMS_ARR           *int_params_arr);

#endif

