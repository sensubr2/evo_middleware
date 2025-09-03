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
FOS header file for the ngi mesh helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_NGI_MESH_H__
#define __NDS_NGI_MESH_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <nds/ngi_common.h>

/* Definitions and types. */
/* NGIMeshCapabilities structure */
typedef struct NGIMeshCapabilities_cdi
{
    uint32_t  capabilities;
} NGIMeshCapabilities;

typedef NGI_STATUS (*ngi_mesh_get_capabilities)(const NGIDevice * dev,
                                                NGIMeshCapabilities * const capabilities);

typedef NGI_STATUS (*ngi_mesh_get_num_phy)(NGIDevice dev,
                                           uint32_t * const numPhy);

typedef NGI_STATUS (*ngi_mesh_get_phy_device)(NGIDevice ngiDev,
                                              NGIDevice * const phyDev,
                                              uint32_t idx);

/* API Events definitions. */
#define NGI_MESH_EVENT_REGISTRATION_COMPLETE             (0x00000001U)
#define NGI_MESH_EVENT_REGISTRATION_MULTIPLE_SESSIONS    (0x00000002U)
#define NGI_MESH_EVENT_REGISTRATION_FAILED               (0x00000004U)
#define NGI_MESH_EVENT_REGISTRATION_SUCCEEDED            (0x00000008U)

typedef NGI_STATUS (*ngi_mesh_open_event_queue)(int * const fd);

typedef NGI_STATUS (*ngi_mesh_close_event_queue)(const int fd);

typedef NGI_STATUS (*ngi_mesh_subscribe_events)(const int fd,
                                                const uint32_t events);

/* NGIMeshEvent structure */
typedef struct NGIMeshEvent_cdi
{
    uint32_t   event;
    NGIDevice  device;
} NGIMeshEvent;

typedef NGI_STATUS (*ngi_mesh_get_event)(const int fd,
                                         NGIMeshEvent * const event);

typedef NGI_STATUS (*ngi_mesh_connect)(const NGIDevice * dev,
                                       const int connect);

typedef NGI_STATUS (*ngi_mesh_initiate_registration)(const NGIDevice * dev);

typedef NGI_STATUS (*ngi_mesh_cancel_registration)(const NGIDevice * dev);

/* Mesh Device Maximum Password Length definitions. */
#define NGI_MESH_WPS_MAX_DEVICE_PWD_LENGTH    (8U)

typedef uint8_t NGIMeshDevicePwd[NGI_MESH_WPS_MAX_DEVICE_PWD_LENGTH];

typedef NGI_STATUS (*ngi_mesh_get_dev_pwd)(const NGIDevice * dev,
                                           NGIMeshDevicePwd * const devicePwd);

/* NGIMeshConfigurationVTable_v1 structure */
typedef struct NGIMeshConfigurationVTable_v1_cdi
{
    ngi_mesh_get_capabilities       get_capabilities;
    ngi_mesh_get_num_phy            get_num_phy;
    ngi_mesh_get_phy_device         get_phy_device;
    ngi_mesh_open_event_queue       open_event_queue;
    ngi_mesh_close_event_queue      close_event_queue;
    ngi_mesh_subscribe_events       subscribe_events;
    ngi_mesh_get_event              get_event;
    ngi_mesh_connect                connect;
    ngi_mesh_initiate_registration  initiate_registration;
    ngi_mesh_cancel_registration    cancel_registration;
    ngi_mesh_get_dev_pwd            get_device_password;
} NGIMeshConfigurationVTable_v1;

#ifdef __cplusplus
};
#endif

#endif /* __NDS_NGI_MESH_H__ */
/* End of File. */
