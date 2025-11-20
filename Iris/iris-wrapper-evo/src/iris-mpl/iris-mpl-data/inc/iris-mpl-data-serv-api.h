/*****************************************************************************
 *  Copyright (c) 2020  : SYNAMEDIA
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in SYNAMEDIA Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  iris-mpl
 *  Task/Module Name    :  inc
 *  File Name           :  iris-mpl-data-serv-api.h
 *  Author              :
 *  Originated          :
 *  Description         :
 *
 */

#ifndef IRIS_MPL_DATA_SER_API_H_
#define IRIS_MPL_DATA_SER_API_H_

/******************************************************************************
 *  *  INCLUDES                                                                  *
 *   ******************************************************************************/
//#include "fusionsafec.h"        /* For errno_t, EOK, memset_s */
#include <string.h>         /* For strcmp() */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "iris-impl-types.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_SCDDiscovery_Init
 ****************************************************************************/
 /*!
 *  \brief          Prepare SCD discovery related config
 *
 *
 *  \return         IRIS_IMPL_STATUS_OK - Runlevel request is successful
 *                  IRIS_IMPL_STATUS_FAILED - in case of any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_SCDDiscovery_Init(void);

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_DISC_NITEventHandlings
 ****************************************************************************/
 /*!
 *  \brief          Handle the NIT update notification
 *
 *
 *  \return         IRIS_IMPL_STATUS_OK - Runlevel request is successful
 *                  IRIS_IMPL_STATUS_FAILED - in case of any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS  IRIS_MPL_DATA_DISC_NITEventHandlings(void);

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_SCDDiscovery_Term
 ****************************************************************************/
 /*!
 *  \brief          Term the SCD discovery from NIT update
 *
 *
 *  \return         IRIS_IMPL_STATUS_OK - Runlevel request is successful
 *                  IRIS_IMPL_STATUS_FAILED - in case of any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_SCDDiscovery_Term(void);

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_API_GetSCDServiceIdsListCount
 ****************************************************************************/
 /*!
 *  \brief          This function will get SCD service ids list count.
 *
 *  \param[in]      IN uint16_t original_network_id,
 *  \param[in]      IN uint16_t transport_stream_id,
 *  \param[in]      OUT uint16_t *scd_service_ids_list_count
 *
 *  \return         IRIS_IMPL_STATUS
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_API_GetSCDServiceIdsListCount(uint16_t original_network_id,
                                                         uint16_t transport_stream_id,
                                                         uint16_t *scd_service_ids_list_count);

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_API_GetSCDServiceIdsList
 ****************************************************************************/
 /*!
 *  \brief          This function will get SCD service ids list.
 *
 *  \param[in]      IN uint16_t original_network_id,
 *  \param[in]      IN uint16_t transport_stream_id,
 *  \param[in]      OUT uint16_t *scd_service_ids_list
 *
 *  \return         IRIS_IMPL_STATUS
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_API_GetSCDServiceIdsList(uint16_t original_network_id,
                                        uint16_t transport_stream_id,
                                        uint16_t *scd_service_ids_list);

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_API_IsSCDServiceAvailable
 ****************************************************************************/
 /*!
 *  \brief          This function will return whether SCD service is there or not
 *                  for given tsid and onid
 *  \param[in]      IN uint16_t original_network_id,
 *  \param[in]      IN uint16_t transport_stream_id,
 *
 *  \return         bool - TRUE - if scd service is available
                           FALSE - if scd service is not available
 *
 *****************************************************************************/
bool IRIS_MPL_DATA_API_IsSCDServiceAvailable (uint16_t original_network_id,
                                              uint16_t transport_stream_id);

#ifdef __cplusplus
}
#endif
#endif
