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
 *       File Name    : ppm_npvr_agent_tms.h
 *       Author       : Shrinivas Kamath,
 *       Created      : 4/18/2015 03:39:48 PM
 *       Originated   :
 *       Description  : nPVR TMS interactions.
 *
 *******************************************************************************/
#ifndef _PPM_NPVR_AGENT_TMS_H_
#define _PPM_NPVR_AGENT_TMS_H_

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_MsgHandler
******************************************************************************/
/*!
*  \brief         TMS message handler, in PPM context.
*
*  \param[in]     payload - TMS message payload of type PPM_TMS_EVENT_PAYLOAD.
*  \param[in]     payload_length  - TMS message payload size.
*
*  \return        None.
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_TMS_MsgHandler(
                                const void                     *payload,
                                uint32_t                        payload_length);

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_ProcessAddMsg
******************************************************************************/
/*!
*  \brief         Process TMS add message, manage DB interactions if any and
*                 PPM added event to clients.
*
*  \param[in]     tms_msg_info - Parsed TMS message.
*  \param[in]     json - json data received from PPS
*  \param[in]     catalog_item - Parsed json data markers, this has to be
*                                correlated with json data.
*  \param[in]     prog_id - Event program id from cache DB.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_TMS_ProcessAddMsg(
                                PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS      *tms_msg_info,
                                void                           *json_body,
                                JSON_CATALOG_ITEM_DETAILS      *catalog_item,
                                uint32_t                        prog_id);


/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_ProcessDelMsg
******************************************************************************/
/*!
*  \brief         Delete entry from cache DB upon TMS delete message.
*
*  \param[in]     tms_msg_info - Parsed TMS message.
*  \param[in]     json - json data received from PPS
*  \param[in]     catalog_item - Parsed json data markers, this has to be
*                                correlated with json data.
*  \param[in]     prog_id - Event program id from cache DB.

*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_TMS_ProcessDelMsg(
                                PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS      *tms_msg_info,
                                void                           *json_body,
                                JSON_CATALOG_ITEM_DETAILS      *catalog_item,
                                uint32_t                        prog_id);

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_ProcessUpdateMsg
******************************************************************************/
/*!
*  \brief         Update cache DB with TMS update and notify to APP / PPM clients.
*
*  \param[in]     tms_msg_info - Parsed TMS message.
*  \param[in]     json - json data received from PPS
*  \param[in]     catalog_item - Parsed json data markers, this has to be
*                                correlated with json data.
*  \param[in]     prog_id - Event program id from cache DB.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_TMS_ProcessUpdateMsg(
                                PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS      *tms_msg_info,
                                void                           *json_body,
                                JSON_CATALOG_ITEM_DETAILS      *catalog_item,
                                uint32_t                        prog_id);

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

#endif /* _PPM_NPVR_AGENT_TMS_H_ */

