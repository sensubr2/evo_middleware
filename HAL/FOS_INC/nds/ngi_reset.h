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
FOS header file for the ngi reset helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_NGI_RESET_H__
#define __NDS_NGI_RESET_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <nds/ngi_common.h>

/* Definitions and types. */
/*  definitions. */
#define NGI_RESET_EVENT_EXTERNAL_RESET    (0x00000001U)

typedef NGI_STATUS (*ngi_reset_open_event_queue)(int * const fd);

typedef NGI_STATUS (*ngi_reset_close_event_queue)(const int fd);

typedef NGI_STATUS (*ngi_reset_subscribe_events)(const int fd,
                                                 const uint32_t events);

/* NGIResetEvent structure */
typedef struct NGIResetEvent_cdi
{
    uint32_t   event;
    NGIDevice  device;
} NGIResetEvent;

typedef NGI_STATUS (*ngi_reset_get_event)(const int fd,
                                          NGIResetEvent * const event);

typedef NGI_STATUS (*ngi_reset_reset_gateway)(const NGIDevice * dev);

/* NGIResetVTable_v1 structure */
typedef struct NGIResetVTable_v1_cdi
{
    ngi_reset_open_event_queue   open_event_queue;
    ngi_reset_close_event_queue  close_event_queue;
    ngi_reset_subscribe_events   subscribe_events;
    ngi_reset_get_event          get_event;
    ngi_reset_reset_gateway      reset_gateway;
} NGIResetVTable_v1;

#ifdef __cplusplus
};
#endif

#endif /* __NDS_NGI_RESET_H__ */
/* End of File. */
