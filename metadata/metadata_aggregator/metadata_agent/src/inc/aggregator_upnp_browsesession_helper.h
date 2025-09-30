/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */
#ifndef AGGREGATOR_UPNP_BROWSESSION_H__
#define AGGREGATOR_UPNP_BROWSESSION_H__

#include "aggregator_upnp_device_browselist.h"
#include "navt_port.h"
#include "navtools.h"
#include "parambagtypes.h"
#include "parambagapi.h"

#ifdef __cplusplus
extern "C" {
#endif /*__cplusplus*/

#define MAX_NUM_OF_ITEMS_REQUESTED_AT_ONCE   (10u)

typedef struct _MAG_PAYLOAD_UPNP_BROWSE_RES
{
    void                       *response;
    NAV_BROWSE_NOTIFY_TYPE     ntfy_type;
    NAV_USER_COOKIE            user_ctx;
}MAG_PAYLOAD_UPNP_BROWSE_RESP;


MAG_STATUS Mag_BrowseUPNPDevice(UPNP_DEVICE_BROWSE_ENTITY *browsable_item,
                                MAG_COOKIE cookie);

#ifdef MAG_BROWSE
MAG_STATUS Mag_InitBrowseHelper(void);
#endif

NAV_OPERATION_HANDLE GetBrowseSessionHandle(void);
NAV_API_STATUS BrowseCallBackFun(
                         NAV_OPERATION_HANDLE       browse_session_hdl,
                         void *                     browse_response,
                         NAV_BROWSE_NOTIFY_TYPE     ntfy_type,
                         NAV_API_TYPE               api_type,
                         NAV_INT32                  upnp_error_code,
                         NAV_USER_COOKIE            user_ctx);

char *GetDeviceUDNFromBrowseEntity(void *browse_entity);
char *GetFriendlyNameFromBrowseEntity(void *browse_entity);


#ifdef __cplusplus
};
#endif /*__cplusplus*/
#endif /*AGGREGATOR_UPNP_BROWSESSION_H__*/

