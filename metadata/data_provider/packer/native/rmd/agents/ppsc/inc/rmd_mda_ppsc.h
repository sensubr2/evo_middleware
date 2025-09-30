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
 *       Project Name : MDM
 *       File Name    : rmd_mda_pps.h
 *       Author       : ChinnuS,
 *       Created      : 02/10/2015 11:00:44 AM
 *       Originated   :
 *       Description  : This file will have all the internal RMD interfaces,
 *                      for PPS MetaData Agent.
 *
 ******************************************************************************/
#ifndef __INC_RMD_MDA_PPSC__
#define __INC_RMD_MDA_PPSC__

/*! \file rmd_mda_ppsc.h
 *  \brief  Internal header file for RMD - MDA PPS-C component. It provides all the
 *          exposed data structures and interfaces for CM - MDA PPSC inetraction.
 */

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
##############################################################
#                                 Defines of MDA - PPSC.                             #
##############################################################
******************************************************************************/

/*!======================================================*/
/*  ==================Enums =========================*/
/*  ======================================================*/

/*!======================================================*/
/*  ==================Structures =========================*/
/*  ======================================================*/

/******************************************************************************
 *  Function Name : RMD_MDA_PPSCAgentInit
 *****************************************************************************/
 /*!
 *  Function Name : RMD_MDA_PPSCAgentInit
 *  Description   : This function initializes RMD PPSC Agent, which is required
 *                  for fetching rich metadata on-demand from PPSC.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - if PPSC Agent init succesful.
 *                  DP_RMD_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
DP_RMD_STATUS RMD_MDA_PPSCAgentInit(void);

/*******************************************************************************
 *
 *  Function Name : RMD_MDA_PPSCRequestMetaData
 *  Description   : This function initiates the request to PPS-C for fetching
 *                  rich metadata from PPS. A callback function will be registered
 *                  with PPS-C, which gets invoked once PPS-C fetches the data
 *                  from PPS server asynchronously.
 *  Parameters    : [in]request_node - request node containing various request
 *                  filter info.
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - when able to initiate request with PPSC.
 *                  DP_RMD_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
DP_RMD_STATUS RMD_MDA_PPSCRequestMetaData(
                                DP_RMD_REQUEST_INFO_NODE       *request_node);

/******************************************************************************
 *  Function Name : RMD_MDA_PPS_CancelRequest
 *****************************************************************************/
 /*!
 *  \brief            This function cancels PPS-C PERSONAL_CATALOG_ITEM request initiated already.
 *                    Also, this has to be called before response callback is initiated from MDM.
 *                    After cancelling the request, the request handle will be retained with the MDM,
 *                    so that the caller can initiate the request later.
 *                    If the cancel request is made after the response, the function will fail.
 *
 *  \param[in]       pps_session_handle  -  PPS-C Session Handle.
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_PPS_CancelRequest(
                                DP_RMD_Request_Handle           pps_session_handle);

/******************************************************************************
 *  Function Name : RMD_MDA_PPS_DestroyResponse
 *****************************************************************************/
 /*!
 *  \brief            frees the allocated memory associated with rmd ppsc agent response
 *
 *  \param[in]        request_handle  - response handle of PPSC RMD agent

 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_INVALID_PARAM - failed to destroy bz of invalid param.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_PPS_DestroyResponse(
                                DP_RMD_Response_Handle          response_handle);

/******************************************************************************
 *  Function Name : RMD_MDA_PPS_DestroyRequest
 *****************************************************************************/
 /*!
 *  \brief            This function used to destroy the PPS-C request
 *
 *  \param[in]        request_handle  - request handle of PPSC

 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - failed to destroy with PPSC/invalid param.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_PPS_DestroyRequest(
                                DP_RMD_REQUEST_INFO_NODE       *request_node);

#ifdef __cplusplus
}
#endif

#endif /*! __INC_MDA_PPSC_INTERNAL__ */



