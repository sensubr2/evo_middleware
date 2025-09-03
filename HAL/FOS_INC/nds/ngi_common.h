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
FOS Helper Issue 6
*/

/*
FOS header file for the ngi main helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_NGI_COMMON_H__
#define __NDS_NGI_COMMON_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <sys/socket.h>

/* Definitions and types. */
/*  definitions. */
#define NGINAME_SIZE    (256U)

typedef uint32_t NGIPort;

typedef uint32_t NGITime;

typedef struct sockaddr_storage NGIIpAddress;

typedef uint32_t NGISubnetMask;

typedef uint8_t NGIMacAddress[6];

typedef uint8_t NGIMacAddress64[8];

typedef uint32_t NGI_STATUS;

/* Status Code Definitions definitions. */
#define NGI_COMMON_STATUS                  (0xFF000000U)
#define NGI_STATUS_OK                      (NGI_COMMON_STATUS | 0x00U)
#define NGI_STATUS_FAILURE                 (NGI_COMMON_STATUS | 0x01U)
#define NGI_STATUS_NO_MEMORY               (NGI_COMMON_STATUS | 0x02U)
#define NGI_STATUS_CONNECTION_ERROR        (NGI_COMMON_STATUS | 0x03U)
#define NGI_STATUS_INVALID_PARAMS          (NGI_COMMON_STATUS | 0x04U)
#define NGI_STATUS_NOT_SUPPORTED           (NGI_COMMON_STATUS | 0x05U)
#define NGI_STATUS_UNKNOWN_DEVICE          (NGI_COMMON_STATUS | 0x06U)
#define NGI_STATUS_ARRAY_OUT_OF_BOUNDS     (NGI_COMMON_STATUS | 0x07U)
#define NGI_STATUS_EVENT_QUEUE_OVERFLOW    (NGI_COMMON_STATUS | 0x08U)
#define NGI_STATUS_NOT_FOUND               (NGI_COMMON_STATUS | 0x09U)
#define NGI_STATUS_NO_KEY                  (NGI_COMMON_STATUS | 0x0AU)

/* NGIDevice structure */
typedef struct NGIDevice_cdi
{
    uint32_t  handle;
} NGIDevice;

/* Invalid Device Handle definitions. */
#define NGI_INVALID_HANDLE    (0xFFFFFFFFU)

typedef uint32_t NGIProtocol;

/* Protocol definitions. */
#define NGI_PROTOCOL_UDP    (0x00000001U)
#define NGI_PROTOCOL_TCP    (0x00000002U)

typedef uint32_t NGIAddressingType;

/* Addressing Type Definitions definitions. */
#define NGI_ADDRESSING_TYPE_UNCONFIGURED    (0x00000000U)
#define NGI_ADDRESSING_TYPE_DHCP            (0x00000001U)
#define NGI_ADDRESSING_TYPE_STATIC          (0x00000002U)
#define NGI_ADDRESSING_TYPE_AUTOIP          (0x00000004U)
#define NGI_ADDRESSING_TYPE_AUTOCONF        (0x00000008U)
#define NGI_ADDRESSING_TYPE_DHCP6           (0x00000010U)

typedef enum NGIService_cdi
{
    NGI_SERVICE_UNDEF = (0U),
    NGI_SERVICE_DEVICE_INFO = (1U),
    NGI_SERVICE_WAN_IP_CONNECTION = (2U),
    NGI_SERVICE_CABLE_LINK_CONFIG = (3U),
    NGI_SERVICE_LAN_HOST_CONFIG = (4U),
    NGI_SERVICE_WIFI_CONFIGURATION = (5U),
    NGI_SERVICE_POWER_MANAGEMENT = (6U),
    NGI_SERVICE_QOS_MANAGEMENT = (7U),
    NGI_SERVICE_LAYER_3_FORWARDING = (8U),
    NGI_SERVICE_LAN_ETH_CONFIG = (9U),
    NGI_SERVICE_BRIDGE_CONFIG = (10U),
    NGI_SERVICE_WAN_IPV6_FIREWALL = (11U),
    NGI_SERVICE_NETINTERFACE_CONFIGURATION = (12U),
    NGI_SERVICE_RESET_DEVICE = (13U),
    NGI_SERVICE_MESH_CONFIGURATION = (14U),
    NGI_SERVICE_LASTVALUE = (15U)
} NGIService;

typedef uint32_t NGIServiceVersion;

NGI_STATUS ngi_initialise(const int priority);

NGI_STATUS ngi_terminate(void);

NGI_STATUS ngi_connect(const struct sockaddr_storage * addr);

NGI_STATUS ngi_disconnect(void);

NGI_STATUS ngi_get_num_devices(uint32_t * const nbDev);

NGI_STATUS ngi_get_device(NGIDevice * const dev,
                          uint32_t idx);

NGI_STATUS ngi_get_device_num_services(const NGIDevice * dev,
                                       uint32_t * const nbServ);

NGI_STATUS ngi_get_device_services(const NGIDevice * dev,
                                   NGIService * const services);

NGI_STATUS ngi_get_service_version(NGIService service,
                                   NGIServiceVersion * const version);

NGI_STATUS ngi_get_service_vt(NGIService service,
                              void * const vt,
                              uint32_t vt_size);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_NGI_COMMON_H__ */
/* End of File. */
