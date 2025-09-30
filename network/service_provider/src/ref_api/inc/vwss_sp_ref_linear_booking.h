/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider REF LIB
*  Task/Module Name    : SP
*  File Name           :vwss_sp_ref_linear_booking.h
*  Author              : Anusha K
*  Originated          : 12-Nov-2018
*
*  Description         : This file provides the interfaces to interact
*                        with the REF LIB  LINEAR BOOKING module
*
******************************************************************************/
#ifndef __VWSS_SP_REF_LINEAR_BOOKING_H__
#define __VWSS_SP_REF_LINEAR_BOOKING_H__


typedef struct _REF_LIB_LINEAR_BOOKING_REQ_
{
    SP_PPM_REF_REQUEST_TYPE    req_type;
    PPM_HELPER_PARAMS        ppm_param_list;
    uint8_t booking_type[VWS_TEMP_STRING_LENGTH_16B];
}REF_LIB_LINEAR_BOOKING_REQ;


/******************************************************************************
 *  Function Name : VWSS_SP_REF_Linear_ExecuteRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to create/update linear event bookings.
 *                  When Hybrid Planner is enabled all linear event bookings have to be shadowed
 *                  to cloud once local booking is succesful.
 *
 *  \param[IN]      request - REF_LIB_LINEAR_BOOKING_REQ
 *  \param[IN]      user_data - user data
 *  \param[IN]      response_callback - response_callback function
 *
 *  \param[OUT]     status
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            Box should be in pvr mode.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_REF_Linear_ExecuteRequest(REF_LIB_LINEAR_BOOKING_REQ *request, void *user_data, VWSS_API_restfulResponseCallback response_callback);

/******************************************************************************
 *  Function Name : VWSS_SP_REF_LINEAR_BookingInit
 *****************************************************************************/
 /*!
 *  \brief          Init function
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *
 *****************************************************************************/

SYSTEM_STATUS VWSS_SP_REF_LINEAR_BookingInit(void);
/******************************************************************************
 *  Function Name : VWSS_SP_REF_LINEAR_BookingTerm
 *****************************************************************************/
 /*!
 *  \brief          Terminate function
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *
 *****************************************************************************/

SYSTEM_STATUS VWSS_SP_REF_LINEAR_BookingTerm(void);


#endif /* __VWSS_SP_REF_LINEAR_BOOKING_H__ */
