/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _HNSM_CLNT_BMS_H_
#define _HNSM_CLNT_BMS_H_

typedef enum _BMS_EVENT_TYPE
{
    BMS_EVENT_TYPE_REGISTER_FOR_SERVICE_LIST_UPDATE
}BMS_EVENT_TYPE;

typedef struct _BMS_EVENT_REGISTER_FOR_SERVICE_LIST_UPDATE_PAYLOAD
{
    UBYTE *device_udn;
    void *callback;
} BMS_EVENT_REGISTER_FOR_SERVICE_LIST_UPDATE_PAYLOAD;

typedef union _BMS_EVENT_PAYLOAD
{
    BMS_EVENT_REGISTER_FOR_SERVICE_LIST_UPDATE_PAYLOAD reg_serv_list_update;
}BMS_EVENT_PAYLOAD;

/*  The Session session event notification data. */
typedef struct _BMS_EVENT
{
    BMS_EVENT_TYPE         type;                                /*!<  The event type */
    BMS_EVENT_PAYLOAD      payload;                      /*!<  The event payload data */
} BMS_EVENT;

HNSM_INT_STATUS  BMS_RegisterForServiceListUpdateAction(
                                            _HNSM_IN_ BMS_EVENT *event);

HNSM_INT_STATUS HNSMC_ProcessServiceListUpdateData(
                                                        _HNSM_IN_ HNSM_SERVICE_LIST_UPDATE_INFO serviceListUpdate);

void HNSMC_ProcessServiceListUpdateResults(
                                        _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload );

STATUS BMS_RegisterForServiceListUpdate(_HNSM_IN_ BMS_EVENT *event);

#endif

