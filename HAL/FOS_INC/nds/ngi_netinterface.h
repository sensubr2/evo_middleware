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
FOS Helper Issue 3
*/

/*
FOS header file for the generic config helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_NGI_NETINTERFACE_H__
#define __NDS_NGI_NETINTERFACE_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <nds/ngi_common.h>

/* Definitions and types. */
/* Generic Network Interface Feature definitions. */
#define NGI_NETINTERFACE_FEATURE_EVENTS             (0x00000001U)
#define NGI_NETINTERFACE_FEATURE_CONTROL_ENABLED    (0x00000002U)

/* NGINetInterfaceCapabilities structure */
typedef struct NGINetInterfaceCapabilities_cdi
{
    uint32_t  features;
} NGINetInterfaceCapabilities;

typedef NGI_STATUS (*ngi_netinterface_get_capabilities)(const NGIDevice *dev,
                                                        NGINetInterfaceCapabilities * const capabilities);

typedef NGI_STATUS (*ngi_netinterface_get_enabled)(const NGIDevice *dev,
                                                   bool * const isEnabled);

typedef NGI_STATUS (*ngi_netinterface_set_enabled)(const NGIDevice *dev,
                                                   const bool isEnabled);

typedef NGI_STATUS (*ngi_netinterface_get_connected)(const NGIDevice *dev,
                                                     bool * const isConnected,
                                                     NGITime * const uptime);

/* Hardware Address Type definitions. */
#define NGI_NETINTERFACE_HWADDRESS_TYPE_MAC_EUI48    (0x00000001U)
#define NGI_NETINTERFACE_HWADDRESS_TYPE_MAC_EUI64    (0x00000002U)

/* NGINetInterfaceHWAddress structure */
typedef struct NGINetInterfaceHWAddress_cdi
{
    uint32_t  addressType;
    union
    {
        NGIMacAddress    mac;
        NGIMacAddress64  mac64;
    } u;
} NGINetInterfaceHWAddress;

typedef NGI_STATUS (*ngi_netinterface_get_hw_address)(const NGIDevice *dev,
                                                      NGINetInterfaceHWAddress * const hwAddress);

typedef enum NGIPHYType_cdi
{
    NGI_NETINTERFACE_PHY_TYPE_UNDEF = 0,
    NGI_NETINTERFACE_PHY_TYPE_NOT_PRESENT = 1,
    NGI_NETINTERFACE_PHY_TYPE_COMPOSITE = 2,
    NGI_NETINTERFACE_PHY_TYPE_ETHERNET = 3,
    NGI_NETINTERFACE_PHY_TYPE_WIFI = 4,
    NGI_NETINTERFACE_PHY_TYPE_POWERLINE = 5,
    NGI_NETINTERFACE_PHY_TYPE_LASTVALUE = 6
} NGIPHYType;

typedef NGI_STATUS (*ngi_netinterface_get_phy_type)(const NGIDevice *dev,
                                                    NGIPHYType * const phyType);

/* API Event definitions. */
#define NGI_NETINTERFACE_EVENT_CONNECTED                        (0x00000001U)
#define NGI_NETINTERFACE_EVENT_DISCONNECTED                     (0x00000002U)
#define NGI_NETINTERFACE_EVENT_CONFIG_MODIFIED_BY_MANAGEMENT    (0x00000004U)

typedef NGI_STATUS (*ngi_netinterface_open_event_queue)(int * const fd);

typedef NGI_STATUS (*ngi_netinterface_close_event_queue)(const int fd);

typedef NGI_STATUS (*ngi_netinterface_subscribe_events)(const int fd,
                                                        const uint32_t events);

/* NGINetInterfaceEvent structure */
typedef struct NGINetInterfaceEvent_cdi
{
    uint32_t   event;
    NGIDevice  device;
} NGINetInterfaceEvent;

typedef NGI_STATUS (*ngi_netinterface_get_event)(const int fd,
                                                 NGINetInterfaceEvent * const event);

/* Diagnostic Type definitions. */
#define NGI_NETINTERFACE_DIAGNOSTIC_TYPE_STATISTICS    (0x00000001U)

typedef NGI_STATUS (*ngi_netinterface_get_diagnostics_caps)(const NGIDevice *dev,
                                                            uint32_t * const diagnosticTypes);

/* NGINetInterfaceStatistics structure */
typedef struct NGINetInterfaceStatistics_cdi
{
    uint64_t  bytesSent;
    uint64_t  bytesReceived;
    uint64_t  packetsSent;
    uint64_t  packetsReceived;
    uint32_t  errorsSent;
    uint32_t  errorsReceived;
    uint64_t  unicastPacketsSent;
    uint64_t  unicastPacketsReceived;
    uint32_t  discardedPacketsSent;
    uint32_t  discardedPacketsReceived;
    uint64_t  multicastPacketsSent;
    uint64_t  multicastPacketsReceived;
    uint64_t  broadcastPacketsSent;
    uint64_t  broadcastPacketsReceived;
    uint32_t  unknownProtoPacketsReceived;
} NGINetInterfaceStatistics;

/* NGINetInterfaceDiagnosticData structure */
typedef struct NGINetInterfaceDiagnosticData_cdi
{
    union
    {
        NGINetInterfaceStatistics  statistics;
        uint8_t                    reserved[128];
    } u;
} NGINetInterfaceDiagnosticData;

typedef NGI_STATUS (*ngi_netinterface_get_diagnostic)(const NGIDevice *dev,
                                                      uint32_t diagnosticType,
                                                      NGINetInterfaceDiagnosticData * const diagnosticData);

/* NGINetInterfaceVTable_v1 structure */

/* Obsolete:
   The following definition for NGINetInterfaceVTable_v1 is obsolete
   as of Issue 2.
   The definition may be removed in a future version of the
   specification and from this header file.
*/
typedef struct NGINetInterfaceVTable_v1_cdi
{
    ngi_netinterface_get_capabilities      get_capabilities;
    ngi_netinterface_get_enabled           get_enabled;
    ngi_netinterface_set_enabled           set_enabled;
    ngi_netinterface_get_connected         get_connected;
    ngi_netinterface_get_hw_address        get_hw_address;
    ngi_netinterface_open_event_queue      open_event_queue;
    ngi_netinterface_close_event_queue     close_event_queue;
    ngi_netinterface_subscribe_events      subscribe_events;
    ngi_netinterface_get_event             get_event;
    ngi_netinterface_get_diagnostics_caps  get_diagnostics_caps;
    ngi_netinterface_get_diagnostic        get_diagnostic;
} NGINetInterfaceVTable_v1;

/* NGINetInterfaceVTable_v2 structure */
typedef struct NGINetInterfaceVTable_v2_cdi
{
    ngi_netinterface_get_capabilities      get_capabilities;
    ngi_netinterface_get_enabled           get_enabled;
    ngi_netinterface_set_enabled           set_enabled;
    ngi_netinterface_get_connected         get_connected;
    ngi_netinterface_get_hw_address        get_hw_address;
    ngi_netinterface_get_phy_type          get_phy_type;
    ngi_netinterface_open_event_queue      open_event_queue;
    ngi_netinterface_close_event_queue     close_event_queue;
    ngi_netinterface_subscribe_events      subscribe_events;
    ngi_netinterface_get_event             get_event;
    ngi_netinterface_get_diagnostics_caps  get_diagnostics_caps;
    ngi_netinterface_get_diagnostic        get_diagnostic;
} NGINetInterfaceVTable_v2;

#ifdef __cplusplus
};
#endif

#endif /* __NDS_NGI_NETINTERFACE_H__ */
/* End of File. */
