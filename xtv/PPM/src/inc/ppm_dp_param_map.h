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
*  Task/Module Name    : Util interfaces prototypes
*  File Name           : ppm_dp_param_map.h
*  Author              : Rajendra
*  Originated          :
*
*  Description         : PPM DataProvider mapping interface
*
******************************************************************************/

#ifndef _PPM_DP_PARAM_MAP_H_
#define _PPM_DP_PARAM_MAP_H_


/**
 * define variables
 */
#define CA_SERV_DATA_LENGTH     (8)


/* @brief : Get booking info from PPM request params. */
PPM_INT_STATUS PARAMMAP_2DPBookingParams(
                                PPM_INT_PARAMS                  *int_params,
                                DBP_CONTENT_ELEMENT             *booking_info,
                                LOCATOR *loc);

/* @brief : Get DVB Service/Event/IP locator from content identifier */
PPM_INT_STATUS PARAMMAP_GetSourceLocatorFromCI(
                                unsigned char *content_identifier,
                                LOCATOR *locator);

PPM_INT_STATUS PARAMMAP_2DPGetProgIdFromContentIdentifier(
                unsigned char *content_identifier, ULONG *prog_id);

PPM_INT_STATUS PARAMMAP_GetUpdateBookingStrategyChangeParams(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_BOOKING_UPDATE_TYPE    *update_type);

PPM_INT_STATUS MapPurchaseInformation(
                                    PPM_API_PURCHASE_INFO   *purchase_info,
                                    UBYTE                   *ca_service_data,
                                    PPM_API_BOOKING_TYPE    booking_type,
                                    DBP_CONTENT_ELEMENT     *booking_info
                                   );

#endif /* _PPM_DP_PARAM_MAP_H_ */

