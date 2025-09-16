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
 *       File Name    : ppm_npvr_agent_db.h
 *       Author       : Shrinivas Kamath,
 *       Created      : 10/28/2014 03:39:48 PM
 *       Originated   :
 *       Description  : nPVR DB interactions.
 *
 *******************************************************************************/
#ifndef _PPM_NPVR_AGENT_EMD_H_
#define _PPM_NPVR_AGENT_EMD_H_

/******************************************************************************
*  Function Name : PPM_nPVRAgent_AddDBEntry
******************************************************************************/
/*!
*  \brief         Add entry / row to PVR DB
*
*  \param[in]     int_params    - PPM internal structure containing all params.
*  \param[out]    prog_id       - Inserted row id in PVR DB.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_AddDBEntry(
                                PPM_INT_PARAMS                 *int_params,
                                uint32_t                       *prog_id);

/******************************************************************************
*  Function Name : PPM_nPVRAgent_ProcessPPSResponse
******************************************************************************/
/*!
*  \brief         Process PPS response and update DB dependng on request type.
*
*  \param[in]     request_handle        - PPM request handle
*  \param[in]     pps_resp_status       - PPM status (mapped from PPS response status)
*  \param[in]     ppm_resp_extra_info   - Extra info related to PPS booking
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_ProcessPPSResponse(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_STATUS                  pps_resp_status,
                                PPM_API_RESPONSE_EXTRA_INFO    *ppm_resp_extra_info);

/******************************************************************************
*  Function Name : PPM_nPVRAgent_DelEMDEntry
******************************************************************************/
/*!
*  \brief         Delete entry from PVR DB, given the PPM request params
*
*  \param[in]     int_params    - PPM internal structure containing all params.
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_DelDBEntry(
                                PPM_INT_PARAMS                 *int_params);

/******************************************************************************
*  Function Name : PPM_DP_GetProgIDFromPPSCatalogItem
******************************************************************************/
/*!
*  \brief         Fetch program id from PPS catalog item.
*
*  \param[in]     json - json data received from PPS
*  \param[in]     catalog_item - Parsed json data markers, this has to be
*                                correlated with json data.
*  \param[out]    prog_id - prog id from cache DB, fetched by matching PPS uri.

*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_DP_GetProgIDFromPPSCatalogItem(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalog_item,
                                uint32_t                       *prog_id);

/******************************************************************************
*  Function Name : PPM_DP_UTIL_GetPVRCIFromPPSCatalogItem
******************************************************************************/
/*!
*  \brief         Fetch PVR content identifier from PPS catalog item.
*
*  \param[in]     json - json data received from PPS
*  \param[in]     catalog_item - Parsed json data markers, this has to be
*                                correlated with json data.
*  \param[out]    content_identifier - content identifier from cache DB,
*                                      fetched by matching PPS uri.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_DP_UTIL_GetPVRCIFromPPSCatalogItem(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalog_item,
                                uint8_t                        *content_identifier);

/******************************************************************************
*  Function Name : PPM_DP_UTIL_GetPPSContentIdentifier
******************************************************************************/
/*!
*  \brief         Create PVR content identifier from PPS catalog item.
*
*  \param[in]     uri - uri received from PPS catalog item.
*  \param[in]     catalog_item - Parsed json data markers, this has to be
*                                correlated with json data.
*  \param[in]     prog_id - program id.
*  \param[out]    content_identifier - content identifier that is created by
*                                      assigning INVALID program id and uri from
*                                      PPS catalog item.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_DP_UTIL_GetPPSContentIdentifier(
                                uint8_t                        *json_body,
                                JSON_CATALOG_ITEM_DETAILS      *catalog_item,
                                uint32_t                        prog_id,
                                uint8_t                        *content_identifier);

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
/******************************************************************************
*  Function Name : PPM_DP_UTIL_GetProgramIDFromNH
******************************************************************************/
/*!
*  \brief         Get program id given the PPS notification handle.
*
*  \param[in]     notification_handle - notifcation handle from PPS catalog item.
*  \param[out]    prog_id - program id from notification handle DB, got after
*                           matching notification handle hash key.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_DP_UTIL_GetProgramIDFromNH(
                                uint8_t                        *notification_handle,
                                uint32_t                       *prog_id);
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */

#endif /* _PPM_NPVR_AGENT_EMD_H_ */

