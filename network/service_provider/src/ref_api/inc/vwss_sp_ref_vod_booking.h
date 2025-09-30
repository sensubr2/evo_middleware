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
*  File Name           :vwss_sp_ref_vod_booking.h
*  Author              : Jaison Francis
*  Originated          : 01-Aug-2018
*
*  Description         : This file provides the interfaces to interact
*                        with the REF LIB  VOD BOOKING module
*
******************************************************************************/
#ifndef __VWSS_SP_REF_VOD_BOOKING_H__
#define __VWSS_SP_REF_VOD_BOOKING_H__

typedef enum VWSS_SP_VOD_REQ_TYPE_
{
    VWSS_SP_VOD_REQ_TYPE_NONE,
    VWSS_SP_VOD_REQ_TYPE_ADD_BOOKING,
    VWSS_SP_VOD_REQ_TYPE_DELETE_BOOKING,
    VWSS_SP_VOD_REQ_TYPE_PAUSE,
    VWSS_SP_VOD_REQ_TYPE_RESUME,
    VWSS_SP_VOD_REQ_TYPE_UPDATE_DOWNLOAD_STATUS,
    VWSS_SP_VOD_REQ_TYPE_LAST
}VWSS_SP_VOD_REQ_TYPE;

typedef struct _REF_LIB_VOD_REQ_
{
    VWSS_SP_VOD_REQ_TYPE    req_type;
    uint8_t download_id[VWS_TEMP_STRING_LENGTH_64B];
    PPM_HELPER_PARAMS        ppm_helper_params;
}REF_LIB_VOD_REQ;

typedef struct DB_PROP_
{
    uint32_t key_property;
    union
    {
        uint32_t int_value;
        uint8_t char_value[VWS_TEMP_STRING_LENGTH_128B];
    }val;
}DB_PROP;

typedef void (*VWSS_SP_REF_ProcessVODBookingCb)(REF_LIB_VOD_REQ request);

/******************************************************************************
 *  Function Name : VWSS_SP_REF_ProcessVODBooking
 *****************************************************************************/
 /*!
 *  \brief          An interface to create/update a PPM events
 *
 *  \param[IN]      vod_booking - ppm_param_list with all fields except CMDC data filled
 *  \param[IN]      user_data - user data
 *  \param[IN]      response_callback - response_callback function
 *
 *  \param[OUT]     status
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            PPM should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/

SYSTEM_STATUS VWSS_SP_REF_VOD_ExecuteRequest(REF_LIB_VOD_REQ *request, void *user_data, VWSS_API_restfulResponseCallback response_callback);

/******************************************************************************
 *  Function Name : VWSS_SP_REF_VOD_Init
 *****************************************************************************/
 /*!
 *  \brief          Init function
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *
 *****************************************************************************/

SYSTEM_STATUS VWSS_SP_REF_VOD_Init(void);

/******************************************************************************
 *  Function Name : VWSS_SP_REF_VOD_BookingTerm
 *****************************************************************************/
 /*!
 *  \brief          Terminate function
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *
 *****************************************************************************/

SYSTEM_STATUS VWSS_SP_REF_VOD_Term(void);

/******************************************************************************
 *  Function Name : VWSS_SP_REF_VOD_UpdateDownloadStatus
 *****************************************************************************/
 /*!
 *  \brief          Update the download status to CTAP
 *
 *  \param[IN]      payload - PPM_API_NOTIFICATION_PAYLOAD
 *  \return        none
 *
 *
 *****************************************************************************/

void VWSS_SP_REF_VOD_UpdateDownloadStatus(PPM_API_NOTIFICATION_PAYLOAD  *payload);

/******************************************************************************
 *  Function Name : VWSS_SP_REF_VOD_IsDowloadEvent
 *****************************************************************************/
/*!
 *  \brief          Check whether the content is of VOD type
 *
 *  \param[IN]      content_id - content  ID
 *  \param[OUT]      is_pvr_format - is the content ID contains  :\\PEL_PVR
 *
 *  \return         TRUE - If VOD type.
 *                  FALSE - Otherwise.
 *
 *
 *****************************************************************************/
uint8_t VWSS_SP_REF_VOD_IsDowloadEvent(uint8_t *content_id, uint8_t* is_pvr_format );

/******************************************************************************
 *  Function Name : VWSS_SP_REF_VOD_GetDBProp
 *****************************************************************************/
/*!
 *  \brief          Get a planner property corresponding to given data
 *
 *  \param[IN]      query_param - Property and Value
 *  \param[OUT]      output_param - Value of the property read from DB
 *
 *  \return         TRUE - If retrieving is success.
 *                  FALSE - Otherwise.
 *
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_REF_VOD_GetDBProp(DB_PROP *query_param, DB_PROP *output_param);

/******************************************************************************
 *  Function Name : VWSS_SP_REF_VOD_ProcessDownloadProgress
 *****************************************************************************/
 /*!
 *  \brief          Process and Get the Download progress information
 *
 *  \param[IN]      ctx - ctx with download id and user tag
 *  \return        none
 *
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_REF_VOD_ProcessDownloadProgress(SP_MIDDLEWARE_API_CONTEXT *ctx);

#endif /* __VWSS_SP_REF_VOD_BOOKING_H__ */
