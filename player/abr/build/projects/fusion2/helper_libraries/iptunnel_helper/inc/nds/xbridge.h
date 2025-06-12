/**
 * @file       xbridge.h 
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 * 
 * @brief       Bridging Support. 
 */

#ifndef _NDS_XBRIDGE_H_ 
#define _NDS_XBRIDGE_H_ 

/* Posix headers */
#include <stdint.h>
#include <sys/select.h>

#include <nds/xnet.h>

#ifdef __cplusplus
extern "C"
{
#endif

/* Interface Versions */
#define XNET_BRIDGE_INTERFACE_V0               (0x00000001U)

/* Spanning Tree Protocol, parameter */
#define XNET_BRIDGE_STP_PARAM_STP_STATUS       (0x00000001U)

/* These parameters are applicable only when STP is enabled */
/* Bridge priority, parameter */
#define XNET_BRIDGE_STP_PARAM_BRIDGE_PRIORITY  (0x00000002U)
/* Forward delay, parameter */
#define XNET_BRIDGE_STP_PARAM_FORWARDING_DELAY (0x00000004U)
/* Hello time, parameter */
#define XNET_BRIDGE_STP_PARAM_HELLO_TIME       (0x00000008U)
/* Max message age, parameter */
#define XNET_BRIDGE_STP_PARAM_MAX_MESSAGE_AGE  (0x00000010U)
/* Path cost, parameter */
#define XNET_BRIDGE_STP_PARAM_PATH_COST        (0x00000020U)
/* Port priority, parameter */
#define XNET_BRIDGE_STP_PARAM_PORT_PRIORITY    (0x00000040U)

typedef struct
{
    XNetIfName ifName;
    uint32_t cost;
}XNetBridgePathCost;

typedef struct
{
    XNetIfName ifName;
    uint8_t priority;
}XNetBridgePortPriority;

typedef struct
{
    uint32_t parameter;
    union {
       uint8_t stpStatus;
       uint16_t bridgePriority;
       struct timeval forwardDelay;
       struct timeval helloTime;
       struct timeval maxAge;
       XNetBridgePathCost *pathCost;
       XNetBridgePortPriority *portPriority;
       uint8_t reserved[16];
    }u;
} XNetBridgeSTPParameter;

/*!
 * @brief
 *  Create a bridge with the brName and stpControl set 
 * @param[in]
 *  brName Name of the bridge 
 * @param[in]
 *  stpControl - 0 to disable STP and 1 to enable STP  
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 */
typedef int32_t (*xnet_bridge_create_fp)(const XNetIfName brName,
                                         const uint8_t stpControl);

/*!
 * @brief
 *  Sets the bridge ageing.  
 * @param[in]
 *  brName - Name of the bridge. 
 * @param[in]
 *  ageing - The number of seconds a MAC address will be kept in the forwarding 
 *  database after having received a packet from this MAC address.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs.
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 */
typedef int32_t (*xnet_bridge_set_ageing_fp)(const XNetIfName brName,
                                             const struct timeval ageing);

/*!
 * @brief
 *  Set the params related to a bridge 
 * @param[in]
 *  brName Name of the bridge 
 * @param[in]
 *  config of type XNetSTPParameter where config.parameter can be one of XNET_BRIDGE_PARAM_* 
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 */
typedef int32_t (*xnet_bridge_stp_set_parameter_fp)(const XNetIfName brName,
                                          const XNetBridgeSTPParameter * const config);

/*!
 * @brief
 *  Get the params related to a bridge. 
 * @param[in]
 *  brName Name of the bridge .
 * @param[in]
 *  config of type XNetSTPParameter where config.parameter can be one of XNET_BRIDGE_PARAM_* 
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 */
typedef int32_t (*xnet_bridge_stp_get_parameter_fp)(const XNetIfName brName,
                                                    XNetBridgeSTPParameter * const config);

/*!
 * @brief
 *  Add the interface to the bridge interface 
 * @param[in]
 *  brName Name of the bridge 
 * @param[in]
 *  ifName Name of the interface to be added to the bridge 
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 *  - @e EINVAL Invalid argument. 
 */
typedef int32_t (*xnet_bridge_add_interface_fp)(const XNetIfName brName,
                                                const XNetIfName ifName);

/*!
 * @brief
 *  Delete the interface from the bridge 
 * @param[in]
 *  brName Name of the bridge
 * @param[in]
 *  ifName Name of the interface to be deleted from the bridge
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 */
typedef int32_t (*xnet_bridge_del_interface_fp)(const XNetIfName brName,
                                                const XNetIfName ifName);

/*!
 * @brief
 *  Delete the bridge.
 *  To delete the bridge the bridge should not be active. 
 * @param[in]
 *  brName Name of the bridge 
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 */
typedef int32_t (*xnet_bridge_delete_fp)(const XNetIfName brName);

/*!
 * @brief
 *  Get the STP status and the list of interfaces associated with the bridge 
 * @param[in]
 *  brName Name of the bridge
 * @param[out]
 *  stpStatus - Status of the STP on the bridge interface (0 implies off and 1 implies on).
 * @param[out]
 *  ifNames List of the interfaces present on the bridge 
 * @param[in]
 *  numIfNameEntries - Max no of entries which can be returned. 
 * @param[out]
 *  numIfNameEntriesReturned Number of Interfaces actually present on the bridge 
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available. 
 *  - @e EOVERFLOW array to fit too small to contain all the information.
 * @par Description
 *  The implementation shall complete the @p ifName array as far as space
 *  allows, and set the @p numIfNameEntriesReturned field to the number of entries
 *  completed.\n
 *  If the interface addresses list is too large to fit the allocated array,
 *  the function shall return -1 and set @e errno to @e EOVERFLOW. In this case,
 *  the implementation completes all the entries in the @p ifName array
 *  and shall set the @p numEntriesReturned to the number of entries
 *  available from the implementation (this number being greater than
 *  @p numAddresses). The client may call this function again having allocated
 *  a larger array for @p ifNames.
 */
typedef int32_t (*xnet_bridge_get_info_fp)(const XNetIfName brName,
                                 uint8_t * const stpStatus,
                                 XNetIfName * const ifNames,
                                 const uint32_t numIfNameEntries,
                                 uint32_t * const numIfNameEntriesReturned);
/*!
 * @brief
 *  Get the number of bridge interfaces currently operating.
 * @param[out]
 *  numDevices - the count of bridge interfaces.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs.
 *  - @e ENOMEM Insufficient memory to complete the operation.
 * @par Description
 *  The api returns the number of bridge interfaces on the system.
 */
typedef int32_t (*xnet_bridge_get_num_bridges_fp)(uint32_t * const numBridges);

/*!
 * @brief
 *  Returns the bridge name specified by the device Index.  
 * @param[in]
 *  deviceNumber - the index of the bridge. 
 * @param[out]
 *  brName - returned bridge name  
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs.
 *  - @e ENOMEM Insufficient memory to complete the operation.
 */
typedef int32_t (*xnet_bridge_get_bridge_info_by_num_fp)(const uint32_t bridgeNumber,
                                                         XNetIfName * const brName);

typedef struct
{
    uint32_t features;  /* Currently set to zero */
    uint32_t stpParamReadable; /* One or more of XNET_BRIDGE_STP_PARAM_* */
	uint32_t stpParamWritable; /* One or more of XNET_BRIDGE_STP_PARAM_* */
    xnet_bridge_create_fp                   creation;
    xnet_bridge_set_ageing_fp               setAgeing;
    xnet_bridge_stp_get_parameter_fp        getParameter;
    xnet_bridge_stp_set_parameter_fp        setParameter;
    xnet_bridge_add_interface_fp            addInterface;
    xnet_bridge_del_interface_fp            delInterface;
    xnet_bridge_delete_fp                   deletion;
    xnet_bridge_get_info_fp                 getInfo;
    xnet_bridge_get_num_bridges_fp          getNumBridges;
    xnet_bridge_get_bridge_info_by_num_fp   getBridgeInfoByNum;
}XNetBridgeInterfaceV0;

/*!
 * @brief
 *  Query the interface versions supported by the network bridge helper.
 * @param[out]
 *  versions - One or more of the versions supported by the network bridge helper.
 * @return
 *  void
 * @par Description
 *  Query the interface versions supported by the network bridge helper.\n
 */
void xnet_bridge_get_interface_versions(uint32_t *versions);

/*!
 * @brief
 *  Get interface of the network bridge supplement.
 * @param[in]/out
 *  interfaceVersion - One of the XNET_BRIDGE_INTERFACE_V* bits.
 *  ptrInterface - pointer to vtable (XNetBridgeInterfaceV0 for XNET_BRIDGE_INTERFACE_V0)
 * @return
 *  void
 * @par Description
 *  Get an interface supported by the network bridge helper.\n
 */
void xnet_bridge_get_interface(uint32_t interfaceVersion, void *ptrInterface);

/*!
 * @brief
 *  Initialize the network bridge helper
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set to:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 * @par Description
 *  Initialize the  Network Bridge Helper.\n
 */
int32_t xnet_bridge_initialise(const int priority);

/*!
 * @brief
 *  Terminate the network bridge helper
 * @return
 *  void
 * @par Description
 *  Terminate the Network  Bridge Helper.\n
 */
void xnet_bridge_terminate(void);

#ifdef __cplusplus
};
#endif

#endif /*_NDS_XBRIDGE_H_ */

