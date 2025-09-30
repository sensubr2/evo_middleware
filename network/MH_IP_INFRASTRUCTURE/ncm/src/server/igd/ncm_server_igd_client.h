/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

#ifndef _NCM_SERVER_IGD_CLIENT_H_
#define _NCM_SERVER_IGD_CLIENT_H_


#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @addtogroup  NCM_SERVER_IGD_CLIENT
 * @{
 */


/**************************/
/*        Include         */
/**************************/

#include <ssm_upnp_client.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/

#define NCM_IGD_STR "UPnP - IGD Client "



/*! @brief  URN of the IGD device with WANIPConnection service. */
#define NCM_IGD_WANIPCONNECTION_DEVICE_TYPE "WANConnectionDevice"

#define NCM_IGD_WANIPCONNECTION_DEVICE_URN "urn:schemas-upnp-org:device:WANConnectionDevice"

#ifdef NCM_WANIPCONNECTION_VERSION_1
#define NCM_IGD_WANIPCONNECTION_DEVICE_VERSION  (1U)
#define NCM_IGD_WANIPCONNECTION_SERVICE_URN    "urn:schemas-upnp-org:service:WANIPConnection:1"
#else
#define NCM_IGD_WANIPCONNECTION_DEVICE_VERSION  (2U)
#define NCM_IGD_WANIPCONNECTION_SERVICE_URN    "urn:schemas-upnp-org:service:WANIPConnection:2"
#endif

#define NCM_IGD_WANIPCONNECTION_SERVICE_TYPE    "WANIPConnection"

/*#define NCM_IGD_LOG_ERROR( str )    NCM_LOG_ERROR((NCM_IGD_STR " " (str) ));*/



/***************************************************************************
 *          Enums
 ***************************************************************************/


/***************************************************************************
 *          Functions
 ***************************************************************************/


/***************************************************************************
 *          Structures
 ***************************************************************************/

typedef struct
{
    bool                is_initialised;
    SSM_UPNP_ClientHdl  client_handle;
    SYSTEMUTIL_CTX_Context ctx;
} ncm_igd_ctx_t;


/***************************************************************************
 *          Functions
 ***************************************************************************/

/*! @brief  Initialized the UPnP-IGD Client. */
SYSTEM_STATUS ncm_server_igd_client_init(SYSTEMUTIL_CTX_Context ctx);

/*! @brief  Terminate the UPnP-IGD Client. */
SYSTEM_STATUS ncm_server_igd_client_term(void);


/*! @} */ /* NCM_SERVER_IGD_CLIENT */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_IGD_CLIENT_H_ */
