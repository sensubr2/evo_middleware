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
FOS Helper Issue 4
*/

/*
FOS header file for the general helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XBRIDGE_H__
#define __NDS_OSI_XBRIDGE_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <sys/select.h>
#include <nds/xnet.h>

/* Definitions and types. */
/* Stepping Tree Protocol Parameter definitions. */
#define XNET_BRIDGE_STP_PARAM_STP_STATUS          (0x00000001U)
#define XNET_BRIDGE_STP_PARAM_BRIDGE_PRIORITY     (0x00000002U)
#define XNET_BRIDGE_STP_PARAM_FORWARDING_DELAY    (0x00000004U)
#define XNET_BRIDGE_STP_PARAM_HELLO_TIME          (0x00000008U)
#define XNET_BRIDGE_STP_PARAM_MAX_MESSAGE_AGE     (0x00000010U)
#define XNET_BRIDGE_STP_PARAM_PATH_COST           (0x00000020U)
#define XNET_BRIDGE_STP_PARAM_PORT_PRIORITY       (0x00000040U)

/* Interface Version definitions. */
#define XNET_BRIDGE_INTERFACE_V0    (0x00000001U)

int32_t xnet_bridge_initialise(const int priority);

void xnet_bridge_terminate(void);

void xnet_bridge_get_interface_versions(uint32_t * versions);

typedef int32_t (*xnet_bridge_get_num_bridges_fp)(uint32_t * const numBridges);

typedef int32_t (*xnet_bridge_get_bridge_info_by_num_fp)(const uint32_t bridgeNumber,
                                                         XNetIfName * const brName);

typedef int32_t (*xnet_bridge_get_info_fp)(const XNetIfName brName,
                                           uint8_t * const stpStatus,
                                           XNetIfName * const ifNames,
                                           const uint32_t numIfNameEntries,
                                           uint32_t * const numIfNameEntriesReturned);

typedef int32_t (*xnet_bridge_create_fp)(const XNetIfName brName,
                                         const uint8_t stpControl);

typedef int32_t (*xnet_bridge_delete_fp)(const XNetIfName brName);

typedef int32_t (*xnet_bridge_add_interface_fp)(const XNetIfName brName,
                                                const XNetIfName ifName);

typedef int32_t (*xnet_bridge_del_interface_fp)(const XNetIfName brName,
                                                const XNetIfName ifName);

/* XNetBridgePathCost structure */
typedef struct XNetBridgePathCost_cdi
{
    XNetIfName  ifName;
    uint32_t    cost;
} XNetBridgePathCost;

/* XNetBridgePortPriority structure */
typedef struct XNetBridgePortPriority_cdi
{
    XNetIfName  ifName;
    uint8_t     priority;
} XNetBridgePortPriority;

/* XNetBridgeSTPParameter structure */
typedef struct XNetBridgeSTPParameter_cdi
{
    uint32_t  parameter;
    union
    {
        uint8_t                 stpStatus;
        uint16_t                bridgePriority;
        struct timeval  forwardDelay;
        struct timeval  helloTime;
        struct timeval  maxAge;
        XNetBridgePathCost      *pathCost;
        XNetBridgePortPriority  *portPriority;
        uint8_t                 reserved[16];
    } u;
} XNetBridgeSTPParameter;

typedef int32_t (*xnet_bridge_set_ageing_fp)(const XNetIfName brName,
                                             const struct timeval ageing);

typedef int32_t (*xnet_bridge_stp_set_parameter_fp)(const XNetIfName brName,
                                                    const XNetBridgeSTPParameter * const config);

typedef int32_t (*xnet_bridge_stp_get_parameter_fp)(const XNetIfName brName,
                                                    XNetBridgeSTPParameter * const config);

/* XNetBridgeInterfaceV0 structure */
typedef struct XNetBridgeInterfaceV0_cdi
{
    uint32_t                               features;
    uint32_t                               stpParamReadable;
    uint32_t                               stpParamWritable;
    xnet_bridge_create_fp                  creation;
    xnet_bridge_set_ageing_fp              setAgeing;
    xnet_bridge_stp_get_parameter_fp       getParameter;
    xnet_bridge_stp_set_parameter_fp       setParameter;
    xnet_bridge_add_interface_fp           addInterface;
    xnet_bridge_del_interface_fp           delInterface;
    xnet_bridge_delete_fp                  deletion;
    xnet_bridge_get_info_fp                getInfo;
    xnet_bridge_get_num_bridges_fp         getNumBridges;
    xnet_bridge_get_bridge_info_by_num_fp  getBridgeInfoByNum;
} XNetBridgeInterfaceV0;

void xnet_bridge_get_interface(uint32_t interfaceVersion,
                               void *ptrInterface);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XBRIDGE_H__ */
/* End of File. */
