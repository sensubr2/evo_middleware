/*
  Copyright (c) NDS Limited 2011

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/



#ifndef MSM_NETWORK_H_
#define MSM_NETWORK_H_

#include "msm_common.h"
#include "httpserver_api.h"

/** @cond PUBLIC_API */

/******************************************************************************/
/**
 *   @addtogroup MSM_NETWORK
 *   @{
 *      This Interface allows clients of Media Streaming Management (MSM) to register amd get notifications on new home network clients
 *
******************************************************************************/


/** @brief MSM_NETWORK_STATUS different values */
enum MSM_NETWORK_STAT_VAL
{
	MSM_NETWORK_STAT_VAL_OK = 0,
	MSM_NETWORK_STAT_VAL_ERROR,
	MSM_NETWORK_STAT_VAL_NOT_SUPPORTED,
	MSM_NETWORK_STAT_VAL_PROXIMITY_FAILED,
	MSM_NETWORK_STAT_VAL_AUTHENTICATION_FAILED,
	MSM_NETWORK_STAT_VAL_CONTENT_NOT_FOUND,
	MSM_NETWORK_STAT_VAL_RESOURCE_CONFLICT,
	MSM_NETWORK_STAT_VAL_CONTENT_EXPORT_RESTRICTED,
	MSM_NETWORK_STAT_VAL_NOT_READY,
    MSM_NETWORK_STAT_VAL_SERVER_ENTITLEMENT_FAILED,
	MSM_NETWORK_STAT_VAL_SERVICE_UNAVAILABLE
};

/* ICD RULE - Return status per component interface */

#define MSM_NETWORK_STATUS_OK                        (SYSTEM_MAKE_COMPONENT_STATUS( MSM_COMP_ID, MSM_NETWORK_IF_ID, SEVERITY_NONE,   MSM_NETWORK_STAT_VAL_OK)) /*!< @brief Success  */
#define MSM_NETWORK_STATUS_ERROR                     (SYSTEM_MAKE_COMPONENT_STATUS( MSM_COMP_ID, MSM_NETWORK_IF_ID, SEVERITY_SEVERE, MSM_NETWORK_STAT_VAL_ERROR)) /*!< @brief General failure  */
#define MSM_NETWORK_STATUS_NOT_SUPPORTED             (SYSTEM_MAKE_COMPONENT_STATUS( MSM_COMP_ID, MSM_NETWORK_IF_ID, SEVERITY_SEVERE, MSM_NETWORK_STAT_VAL_NOT_SUPPORTED)) /*!< @brief Functionality not supported */
#define MSM_NETWORK_STATUS_PROXIMITY_FAILED          (SYSTEM_MAKE_COMPONENT_STATUS( MSM_COMP_ID, MSM_NETWORK_IF_ID, SEVERITY_SEVERE, MSM_NETWORK_STAT_VAL_PROXIMITY_FAILED)) /*!< @brief Proximity check failed */
#define MSM_NETWORK_STATUS_AUTHENTICATION_FAILED     (SYSTEM_MAKE_COMPONENT_STATUS( MSM_COMP_ID, MSM_NETWORK_IF_ID, SEVERITY_SEVERE, MSM_NETWORK_STAT_VAL_AUTHENTICATION_FAILED)) /*!< @brief Authentication failed */
#define MSM_NETWORK_STATUS_CONTENT_NOT_FOUND         (SYSTEM_MAKE_COMPONENT_STATUS( MSM_COMP_ID, MSM_NETWORK_IF_ID, SEVERITY_SEVERE, MSM_NETWORK_STAT_VAL_CONTENT_NOT_FOUND)) /*!< @brief Content not found */
#define MSM_NETWORK_STATUS_RESOURCE_CONFLICT         (SYSTEM_MAKE_COMPONENT_STATUS( MSM_COMP_ID, MSM_NETWORK_IF_ID, SEVERITY_SEVERE, MSM_NETWORK_STAT_VAL_RESOURCE_CONFLICT)) /*!< @brief Resource conflict, e.g. Server has reached to the maximum number of clients it can serve */
#define MSM_NETWORK_STATUS_CONTENT_EXPORT_RESTRICTED (SYSTEM_MAKE_COMPONENT_STATUS( MSM_COMP_ID, MSM_NETWORK_IF_ID, SEVERITY_SEVERE, MSM_NETWORK_STAT_VAL_CONTENT_EXPORT_RESTRICTED)) /*!< @brief Export restricted, e.g. still recording */
#define MSM_NETWORK_STATUS_NOT_READY                 (SYSTEM_MAKE_COMPONENT_STATUS( MSM_COMP_ID, MSM_NETWORK_IF_ID, SEVERITY_SEVERE, MSM_NETWORK_STAT_VAL_NOT_READY)) /*!< @brief MSM_NETWORK not ready for usage */  
#define MSM_NETWORK_STATUS_SERVER_ENTITLEMENT_FAILED (SYSTEM_MAKE_COMPONENT_STATUS( MSM_COMP_ID, MSM_NETWORK_IF_ID, SEVERITY_SEVERE, MSM_NETWORK_STAT_VAL_SERVER_ENTITLEMENT_FAILED)) /*!< @brief MSM_NETWORK server not entitled */  
#define MSM_NETWORK_STATUS_SERVICE_UNAVAILABLE 		 (SYSTEM_MAKE_COMPONENT_STATUS( MSM_COMP_ID, MSM_NETWORK_IF_ID, SEVERITY_SEVERE, MSM_NETWORK_STAT_VAL_SERVICE_UNAVAILABLE)) /*!< @brief MSM_NETWORK service not available */  

/*===========================================================================*/
/**  @brief A client-supplied callback function that notifies the client about
 *  new network box trying to connect for streaming.
 *
 *  @param[in] conn   HTTP server connection handle
 *  @param[in] cookie cookie that the MSM client should return when calling to #MSM_NETWORK_NotifiyStatus
 *
 *  @retval void
 */
/*===========================================================================*/
typedef void (*MSM_NETWORK_NEW_CLIENT_LISTENER)(HTTPSERVER_API_Connection_t conn, void * cookie);


/*===========================================================================*/
/**  @brief Initialises the MSM_NETWORK Interface. All clients should call
 *         this before any further calls.
 *
 *  @retval #MSM_NETWORK_STATUS_OK upon successful completion.
 *  @retval #MSM_NETWORK_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_NETWORK_Init(void);

/*===========================================================================*/
/**  @brief Terminates the MSM_NETWORK Interface. All clients should call
 *         this after they have finished with the interface.
 *
 *  @retval #MSM_NETWORK_STATUS_OK upon successful completion.
 *  @retval #MSM_NETWORK_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_NETWORK_Term(void);

/*===========================================================================*/
/**  @brief Register NewClient Listener
 *
 *  @param[in] listener  The listener function

 *  @retval #MSM_NETWORK_STATUS_OK upon successful completion.
 *  @retval #MSM_NETWORK_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_NETWORK_RegisterNewClientListener(MSM_NETWORK_NEW_CLIENT_LISTENER listener);

/*===========================================================================*/
/**  @brief UnRegister the NewClient Listener
 *
 *  @retval #MSM_NETWORK_STATUS_OK upon successful completion.
 *  @retval #MSM_NETWORK_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_NETWORK_UnRegisterNewClientListener(void);

/*===========================================================================*/
/**  @brief Register New Sideloading Transfer Client Listener
 *
 *  @param[in] listener  The listener function

 *  @retval #MSM_NETWORK_STATUS_OK upon successful completion.
 *  @retval #MSM_NETWORK_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_NETWORK_RegisterNewTransferListener(MSM_NETWORK_NEW_CLIENT_LISTENER listener);

/*===========================================================================*/
/**  @brief UnRegister the New Sideloading Transfer Client Listener
 *
 *  @retval #MSM_NETWORK_STATUS_OK upon successful completion.
 *  @retval #MSM_NETWORK_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_NETWORK_UnRegisterNewTransferListener(void);

/*===========================================================================*/
/**  @brief This API allows the MSM client to notify MSM on the status
 *    According to the status MSM knows how to proceed, i.e. 
 *     notify error to the new network client or proceed with the playback.
 *  @param[in] conn   The HTTP connection handle 
 *  @param[in] cookie Cookie sent to the MSM client via the listener #MSM_NETWORK_NEW_CLIENT_LISTENER
 *  @param[in] status The status (has to be one of the statuses listed above
 *
 *  @retval #MSM_NETWORK_STATUS_OK upon successful completion.
 *  @retval #MSM_NETWORK_STATUS_ERROR on any other error.
 *	@retval	#MSM_NETWORK_STATUS_NOT_READY when called not in PVR stage.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_NETWORK_NotifiyStatus(HTTPSERVER_API_Connection_t conn, void * cookie, SYSTEM_STATUS status);


/* @} */

#endif  /* MSM_NETWORK_H_ */



