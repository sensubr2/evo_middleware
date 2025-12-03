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

typedef void (*IRIS_TENANT_LISTENER)(char *p_tenant_id);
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

/*******************************************************************************
 *
 *  Function Name : IRIS_IMPL_GetTenantID
 *  Description   : This function retrieves tenant id based on default tenant config
 *                  if config means returns default value otherwise value from NIT
 *
 *  Parameters    : [out]p_tenant_id valid tenant id if success
 *
 *  Returns       : IRIS_IMPL_STATUS_OK if success, IRIS_IMPL_STATUS_FAILED is failure.
 *
 ******************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_GetTenantID(char *p_tenant_id);

/*******************************************************************************
 *
 *  Function Name  : IRIS_IMPL_GetEndPointURL
 *  Description       : This function retrieves appropriate EndPoint URL based on the IRIS_SDK_TENANT
 *                             set as part of the build
 *
 *  Parameters       : [out] valid p_endpoint_url on success.
 *
 *  Returns            : IRIS_IMPL_STATUS_OK if success, IRIS_IMPL_STATUS_FAILED is failure.
 *
 ******************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_GetEndPointURL(char *p_endpoint_url);

/*******************************************************************************
 *
 *  Function Name  : IRIS_IMPL_GetUserAgentID
 *  Description    : This function retrieves respective useragent id for the project
 *
 *  Parameters     : [out] valid p_useragent_id on success.
 *
 *  Returns        : IRIS_IMPL_STATUS_OK if success, IRIS_IMPL_STATUS_FAILED is failure.
 *
 ******************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_GetUserAgentID(char *p_useragent_id);

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_IsTenatIDRetFrmNIT
 *  Description   : This function retrieves tenant id retrieved from default tenant config
 *                      or value retrieved from NIT
 *
 *  Parameters    : no
 *
 *  Returns       : If true retrieved from NIT, False means from default config
 *
 ******************************************************************************/
bool IRIS_MPL_DATA_IsTenatIDRetFrmNIT(void);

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

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_API_IsSCDD1Available
 ****************************************************************************/
 /*!
 *  \brief          This function will return if valid D1 service list is available or not
 *
 *  \return         bool - TRUE -  if valid D1 service list is available
                           FALSE - if valid D1 service list not available
 *
 *****************************************************************************/
bool IRIS_MPL_DATA_API_IsSCDD1Available(void);

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_RegisterTenantIdChangeListener
 *  Description   : This function registers Listener for Tenant Id change
 *
 *  Parameters    : [in] Listener to register
 *
 *  Returns       : None
 *
 ******************************************************************************/
void IRIS_MPL_DATA_RegisterTenantIdChangeListener(IRIS_TENANT_LISTENER Tenantid_listener);

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_UnRegisterTenantIdChangeListener
 *  Description   : This function unregisters Listener for Tenant Id change
 *
 *  Parameters    : [in] Listener to unregister
 *
 *  Returns       : None
 *
 ******************************************************************************/
void IRIS_MPL_DATA_UnRegisterTenantIdChangeListener(IRIS_TENANT_LISTENER Tenantid_listener);

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_ValidateTenantAndNotify
 ****************************************************************************/
 /*!
 *  \brief          Notify the listener about tenantid availability
 *
 *
 *  \return         None
 *
 *****************************************************************************/
void  IRIS_MPL_DATA_ValidateTenantAndNotify(void);

#ifdef __cplusplus
}
#endif
#endif
