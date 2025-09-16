/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : PPM Param internal interfaces prototypes
*  File Name           : ppm_param.h
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : PPM Param interfaces.prototypes.
*
******************************************************************************/

#ifndef _PPM_PARAM_H_
#define _PPM_PARAM_H_

#ifdef UNIT_TEST_BUILD
uint32_t PPM_PARAM_GetTotalItems(
                                PPM_INT_PARAM_LIST             *int_param_list);
#endif

/* @brief : Destroy PPM param list */
PPM_INT_STATUS PPM_PARAM_LIST_Destroy(
                                PPM_INT_PARAM_LIST             *head);

/* @brief : Get Booking properties from PPM param node */
PPM_INT_STATUS PPM_PARAM_GetBookingProperties(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_BOOKING_TYPE           *booking_type,
                                PPM_API_BOOKING_STRATEGY       *booking_strategy,
                                PPM_API_BOOKING_RECURRENCE     *booking_recurrence,
                                bool                           *is_auto_tune);

PPM_INT_STATUS PPM_PARAM_LIST_CopyParams(
                                PPM_API_REQUEST_OPERATION_TYPE  request_type,
                                PPM_API_PARAMETER              *params,
                                uint32_t                        no_of_params,
                                PPM_INT_PARAM_LIST            **param_list);

PPM_INT_STATUS PPM_PARAM_CopyParam(
                                PPM_API_PARAMETER              *api_param,
                                PPM_INT_PARAMS                 *int_param);

#endif /* _PPM_PARAM_H_ */
