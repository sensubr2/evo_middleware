/*
    Copyright (c) NDS Limited 2009

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:
    This module has the UMR (Renderer) device implementation prototypes.

*************************************************************************/

#ifndef UMR_DEVICE_H
#define UMR_DEVICE_H

#include "system_common.h"
#include "stdint.h"

#define UMR_CONFIG_FILE             "umr.cfg"

#define UMR_SECTION_THREAD          "SYSTEMUTIL_THREAD"
#define UMR_THREAD_NAME             "UMR_THREAD_NAME"


#define UMR_SECTION_MEMPOOL         "UMR_SECTION_MEMPOOL"
#define UMR_POOL_SIZE               "UMR_MEM_POOL_SIZE"
#define UMR_POOL_NAME               "UMR_MEM_POOL_NAME"

/** @brief Default value used for #UMR_DeviceHdl */
#define UMR_DEVICE_HDL_INVALID     (0xFFFFFFFFU)

/** @brief Default value used for #UMR_ServiceHdl */
#define UMR_AVT_SERVICE_HDL_INVALID     (0xFFFFFFFFU)
#define UMR_RCS_SERVICE_HDL_INVALID     (0xFFFFFFFFU)
#define UMR_CM_SERVICE_HDL_INVALID     (0xFFFFFFFFU)

 /*!< @brief The maximum size of message payload that can be passed across ITC */
#define UMR_SYSTEMITC_API_MAX_PAYLOAD_SIZE            (256U)


typedef enum _UMR_EVENT_
{
    UMR_EV_INVALID                       = 0,
    UMR_EV_AVT_ACTION_SET_TRANSPORT_URI  = 1,
    UMR_EV_AVT_ACTION_STOP               = 2,
    UMR_EV_AVT_ACTION_PLAY_SPEED         = 3,
    UMR_EV_AVT_ACTION_SEEK               = 4,
    UMR_EV_AVT_ACTION_PAUSE              = 5,
    UMR_EV_AVT_ACTION_GET_INFO           = 6,
    UMR_EV_AVT_ACTION_STATUS_UPDATE      = 7,
    UMR_EV_CM_ACTION_GET_PROTOCOL_INFO   = 8,
    UMR_EV_CM_ACTION_GET_CURR_CONN_IDs   = 9,
    UMR_EV_CM_ACTION_GET_CURR_CONN_INFO  = 10,
    UMR_EV_AVT_COMM_ACCP_TIMER           = 11,
    UMR_EV_AVT_ACTION_RESP_TIMER         = 12,
    UMR_EV_RCS_ACTION_LIST_PRESET        = 13,
    UMR_EV_RCS_ACTION_SELECT_PRESET      = 14,
    UMR_EV_RCS_ACTION_GETMUTE            = 15,
    UMR_EV_RCS_ACTION_SETMUTE            = 16,
    UMR_EV_RCS_ACTION_GETVOLUMEDB        = 17,
    UMR_EV_RCS_ACTION_SETVOLUMEDB        = 18,
    UMR_EV_RCS_ACTION_GETVOLUMEDB_RANGE  = 19,
    UMR_EV_RCS_COMM_ACCP_TIMER_EV        = 20,
    UMR_EV_RCS_UPDATE_STATUS             = 21,
    UMR_EV_RCS_LAST_CHANGE_TIMER_EV      = 22,
    UMR_EV_RCS_PEND_ACTION_TRIGGER       = 23,
    UMR_EV_AVT_PEND_ACTION_TRIGGER       = 24,
    UMR_EV_AVT_ACTION_X_DLNA_PS          = 25,
    UMR_EV_AVT_ACTION_GET_POSITION_INFO  = 26,
    UMR_EV_AVT_ACTION_GET_MEDIA_INFO     = 27,
    UMR_EV_AVT_ACTION_GET_MEDIA_INFO_EXT = 28,
    UMR_EV_AVT_ACTION_X_NDS_GET_CA_CONDITION   = 29,/* CQ:01475908 */
    UMR_EV_AVT_ACTION_X_NDS_GET_PIN_STATUS     = 30,
    UMR_AVT_MAX_VAL                            = 31
} UMR_EVENT;

typedef void (*UMR_MESSAGE_HANDLER_CB)(UMR_EVENT event, void *payload);

typedef struct _UMR_MESSAGE_
{
    UMR_EVENT               event;
    void                    *payload;
    UMR_MESSAGE_HANDLER_CB  handler;
    USHORT                  umr_msg_size;
} UMR_MESSAGE;

 typedef struct _UMR_PL_ACTION_REQUEST_
 {
     SSM_UPNP_ServiceHdl service_handle;
     SYSTEMUTIL_XML_Node_t action_request;
     SYSTEMUTIL_XML_Node_t action_result;
     UBYTE action_name[64];
     void *cookie;
 } UMR_PL_ACTION_REQUEST;

typedef struct _UMR_EVENT_QUEUE_PL_
{
    UMR_EVENT event;
    void *payload;
}UMR_EVENT_QUEUE_PL;

typedef struct _UMR_EVENT_QUEUE_
{
    UMR_EVENT_QUEUE_PL * ev_payload;
    struct _UMR_EVENT_QUEUE_ *next;
}UMR_EVENT_QUEUE;



SYSTEM_STATUS UMR_Initialize(void); /* This will be called by other module so
                                        declared prototype here */

SYSTEM_STATUS UMR_Terminate(void); /* Terminate UMR Module */

/* Control all UMR services(RCS, AVT, CM) */
SYSTEM_STATUS UMR_ControlServices(UPNP_SERVICES UPnPService, BOOLEAN enable_disable_flag);

SYSTEM_STATUS UMR_MEM_POOL_AllocateMemory(
                               uint32_t  size_to_allocate,
                               void **   umr_alloc_ptr);

SYSTEM_STATUS UMR_MEM_POOL_FreeMemory (void * umr_alloc_ptr);

SYSTEM_STATUS UMR_PostEvent(UMR_MESSAGE *msg);

SYSTEM_STATUS UMR_AddElemToQ(UMR_EVENT_QUEUE ** qHead, UMR_EVENT_QUEUE **qTail,void ** pload,int *qCount,int maxQSize);

SYSTEM_STATUS UMR_RemoveElemFromQ(UMR_EVENT_QUEUE ** qHead, UMR_EVENT_QUEUE **qTail,void** pload,int *qCount);

char *UMR_STRDUP(const char *str);
#endif /* UMR_DEVICE_H */

