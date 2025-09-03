/**
 ******************************************************************
 *
 * @file xstore.h
 *
 *  Project Name        : FusionOS
 *  Task/Module Name    : DVB Common Interface Management API
 *
 *  Copyright (c) NDS Limited 2007
 *  
 *  P R O P R I E T A R Y  & C O N F I D E N T I A L
 *  
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  NDS Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with NDS Limited.
 *  Use of this material without an express licence from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 *
 ******************************************************************
 */
#define CDI_DVBCI_ID (1)
#ifndef __nds_xdvbci_h__
#define __nds_xdvbci_h__

#ifdef __cplusplus
extern "C"
{
#endif

/**************************/
/*        Include         */
/**************************/

/* Posix headers */
#include <stdint.h>

/* CDI headers */
#include <common.h>

/**************************/
/* Definitions and types. */
/**************************/

/* Bypass Control constants */
#define XDVBCI_BYPASS_ON                   (0x00000000)
#define XDVBCI_BYPASS_OFF                  (0x00000001)

/* API events */
#define XDVBCI_EVENT_MODULE_INSERTED       (0x00000001)
#define XDVBCI_EVENT_MODULE_REMOVED        (0x00000002)
#define XDVBCI_EVENT_SESSION_REQUESTED     (0x00000004)
#define XDVBCI_EVENT_SESSION_CLOSED        (0x00000008)
#define XDVBCI_EVENT_APDU_RECEIVED         (0x00000010)

/* Session Acceptance constants */
#define XDVBCI_SESSION_ACCEPT              (0x00)
#define XDVBCI_SESSION_DENY_NO_EXIST       (0xF0)
#define XDVBCI_SESSION_DENY_UNAVAILABLE    (0xF1)
#define XDVBCI_SESSION_DENY_VERSION        (0xF2)
#define XDVBCI_SESSION_DENY_BUSY           (0xF3)

/* XDVBCIResourceId type */
typedef uint8_t XDVBCIResourceId[4];

/* XDVBCIEvent structure */
typedef struct
{
    uint32_t            event;
    int32_t             slot_handle;
    int32_t             session_handle;
    int32_t             APDU_data_length;
    XDVBCIResourceId    resource_id;
} XDVBCIEvent;


/**************************/
/*       Functions        */
/**************************/

/* General functions */
extern int32_t xdvbci_initialise(const int priority);
extern void xdvbci_terminate(void);

/* Device Attachment and Control functions */
extern void xdvbci_open(DeviceName device, const uint32_t slot, int32_t *slot_handle);
extern void xdvbci_close(const int32_t slot_handle);
extern void xdvbci_bypass_slot(const int32_t slot_handle, const int32_t control);
extern void xdvbci_bypass_controller(DeviceName device, const int32_t control);
extern void xdvbci_reset_command_interface(const int32_t slot_handle);

/* Event Handling functions */
extern void xdvbci_subscribe_events(const int32_t slot_handle, const uint32_t events);
extern int32_t xdvbci_poll(XDVBCIEvent *event, const int timeout);

/* Session Handling functions */
extern int32_t xdvbci_session_open(const int32_t slot_handle, const XDVBCIResourceId resource_id);
extern void xdvbci_session_close(const int32_t slot_handle, const int32_t session_handle);
extern int32_t xdvbci_session_accept(const int32_t slot_handle, const int32_t session_handle, const uint8_t decision);

/* APDU Handling functions */
extern int32_t xdvbci_apdu_send(const int32_t slot_handle,
                                const int32_t session_handle,
                                const int32_t length,
                                const uint8_t *data);
extern int32_t xdvbci_apdu_receive(const int32_t slot_handle,
                                   int32_t *session_handle,
                                   int32_t *length,
                                   uint8_t *data);


#ifdef __cplusplus
};
#endif

#endif /* __nds_xdvbci_h__ */

