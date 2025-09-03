/*
Copyright ((c)) NDS Limited 2005-2017

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 2
*/

/*
FOS header file for the network configuration helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XDVBCI_H__
#define __NDS_OSI_XDVBCI_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <common.h>

/* Definitions and types. */
typedef uint8_t XDVBCIResourceId[4];

/*  definitions. */
#define XDVBCI_BYPASS_ON     (0x00000000U)
#define XDVBCI_BYPASS_OFF    (0x00000001U)

/* API Event definitions. */
#define XDVBCI_EVENT_MODULE_INSERTED      (0x00000001U)
#define XDVBCI_EVENT_MODULE_REMOVED       (0x00000002U)
#define XDVBCI_EVENT_SESSION_REQUESTED    (0x00000004U)
#define XDVBCI_EVENT_SESSION_CLOSED       (0x00000008U)
#define XDVBCI_EVENT_APDU_RECEIVED        (0x00000010U)

int32_t xdvbci_initialise(const int priority);

void xdvbci_terminate(void);

void xdvbci_open(DeviceName device,
                 const uint32_t slot,
                 int32_t *slot_handle);

void xdvbci_close(const int32_t slot_handle);

void xdvbci_bypass_slot(const int32_t slot_handle,
                        const int32_t control);

void xdvbci_bypass_controller(DeviceName device,
                              const int32_t control);

void xdvbci_reset_command_interface(const int32_t slot_handle);

void xdvbci_subscribe_events(const int32_t slot_handle,
                             const uint32_t events);

/* XDVBCIEvent structure */
typedef struct XDVBCIEvent_cdi
{
    uint32_t          event;
    int32_t           slot_handle;
    int32_t           session_handle;
    int32_t           APDU_data_length;
    XDVBCIResourceId  resource_id;
} XDVBCIEvent;

int32_t xdvbci_poll(XDVBCIEvent *event,
                    const int timeout);

int32_t xdvbci_session_open(const int32_t slot_handle,
                            const XDVBCIResourceId resource_id);

void xdvbci_session_close(const int32_t slot_handle,
                          const int32_t session_handle);

/*  definitions. */
#define XDVBCI_SESSION_ACCEPT              (0x00U)
#define XDVBCI_SESSION_DENY_NO_EXIST       (0xF0U)
#define XDVBCI_SESSION_DENY_UNAVAILABLE    (0xF1U)
#define XDVBCI_SESSION_DENY_VERSION        (0xF2U)
#define XDVBCI_SESSION_DENY_BUSY           (0xF3U)

int32_t xdvbci_session_accept(const int32_t slot_handle,
                              const int32_t session_handle,
                              const uint8_t decision);

int32_t xdvbci_apdu_send(const int32_t slot_handle,
                         const int32_t session_handle,
                         const int32_t length,
                         const uint8_t *data);

int32_t xdvbci_apdu_receive(const int32_t slot_handle,
                            int32_t *session_handle,
                            const int32_t length,
                            uint8_t *data);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XDVBCI_H__ */
/* End of File. */
