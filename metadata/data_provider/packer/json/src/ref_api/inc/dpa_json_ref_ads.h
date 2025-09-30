/*****************************************************************************
*  Copyright (c) 2017       : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : DP Ads
*  File Name           : dpa_json_ads.h
*  Author              : Karthick R
*  Originated          : 05-May-2017
*
*  Description         : This file provides the common data structures and
*                        interfaces required to the internal module
*
******************************************************************************/

#ifndef _DPA_JSON_REF_ADS_H_
#define _DPA_JSON_REF_ADS_H_

#ifdef __cplusplus
extern  "C"
{
#endif

/******************************************************************************
 *  Function Name : DPA_JSON_REF_ADS_GetInfo
 *****************************************************************************/
 /*!
 *  \brief            Gets AD info from Dynamic Ads
 *
 *
 *  \param[in]        request_params - url path & query params for ad
 *
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ADS_GetInfo(DPA_JSON_REQUEST_PARAMS *request_params);

/******************************************************************************
 *  Function Name : DPA_JSON_REF_ADS_GetAdAssetByID
 *****************************************************************************/
 /*!
 *  \brief            Gets Ad asset info for the given Asset ID
 *
 *
 *  \param[in]        ad_zone_id - zone id
 *  \param[in]        ad_asset_id - asset id
 *  \param[out]       resp - json response context reference
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ADS_GetAdAssetByID(USHORT ad_zone_id, USHORT ad_asset_id, VWS_JSON_Context_t *resp);

/******************************************************************************
 *  Function Name : DPA_JSON_REF_ADS_GetAdAssetsByZoneID
 *****************************************************************************/
 /*!
 *  \brief            Gets ad asset info for the given zone ID
 *
 *
 *  \param[in]        ad_zone_id - zone id
 *                    count - query param for single ad asset
 *  \param[out]       resp - json response context reference
 *
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ADS_GetAdAssetsByZoneID(USHORT ad_zone_id, USHORT count, VWS_JSON_Context_t *resp);

/******************************************************************************
 *  Function Name : DPA_JSON_REF_ADS_GetAdZoneInfo
 *****************************************************************************/
 /*!
 *  \brief            Gets ad zone information for the given zone ID
 *
 *
 *  \param[in]        ad_zone_id - zone id
 *  \param[out]       resp - json response context reference
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ADS_GetAdZoneInfo(USHORT ad_zone_id, VWS_JSON_Context_t *resp);

/******************************************************************************
 *  Function Name : DPA_JSON_REF_ADS_GetAllAdZones
 *****************************************************************************/
 /*!
 *  \brief            Gets the list of ad zones
 *
 *
 *  \param[out]       resp - json response context reference
 *
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ADS_GetAllAdZones(VWS_JSON_Context_t *resp);

#ifdef __cplusplus
}
#endif

#endif /*!_DPA_JSON_REF_ADS_H_ */

