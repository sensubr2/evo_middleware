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
#ifndef AGGREGATOR_UPNP_SEARCHSSION_H__
#define AGGREGATOR_UPNP_SEARCHSSION_H__

#include "aggregator_upnp_device_browselist.h"
#include "navt_port.h"
#include "navtools.h"
#include "parambagtypes.h"
#include "parambagapi.h"

#ifdef __cplusplus
extern "C" {
#endif /*__cplusplus*/

#define MAX_NUM_OF_ITEMS_REQUESTED_AT_ONCE   (10u)

typedef struct _MAG_PAYLOAD_UPNP_SEARCH_RES
{
    void                       *response;
    NAV_SEARCH_NOTIFY_TYPE     ntfy_type;
    NAV_USER_COOKIE            user_ctx;
}MAG_PAYLOAD_UPNP_SEARCH_RESP;



MAG_STATUS Mag_SearchUPNPDevice(UPNP_DEVICE_BROWSE_ENTITY *browsable_item,
                                MAG_COOKIE cookie);


MAG_STATUS Mag_InitSearchHelper(void);

NAV_API_STATUS SearchCallBackFun(
                         NAV_OPERATION_HANDLE       search_session_hdl,
                         void *                     search_response,
                         NAV_SEARCH_NOTIFY_TYPE     ntfy_type,
                         NAV_API_TYPE               api_type,
                         NAV_INT32                  upnp_error_code,
                         NAV_USER_COOKIE            user_ctx);

#ifdef __cplusplus
};
#endif /*__cplusplus*/
#endif /*AGGREGATOR_UPNP_SEARCHSSION_H__*/


