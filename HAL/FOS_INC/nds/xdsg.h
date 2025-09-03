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
FOS header file for the dsg helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XDSG_H__
#define __NDS_OSI_XDSG_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <poll.h>
#include <stdint.h>
#include <sys/types.h>
#include <common.h>

/* Definitions and types. */
/* Interface Version definitions. */
#define XDSG_INTERFACE_V0    (0x00000001U)

int32_t xdsg_initialise(void);

void xdsg_terminate(void);

void xdsg_get_interface_versions(uint32_t * const versions);

typedef int32_t (*xdsg_get_num_devices_fp)(uint32_t * const numDevices);

/* XDSGDeviceInfo structure */
typedef struct XDSGDeviceInfo_cdi
{
    DeviceName  device;
} XDSGDeviceInfo;

typedef int32_t (*xdsg_get_device_info_by_num_fp)(const uint32_t deviceNumber,
                                                  XDSGDeviceInfo * const deviceInfo);

/* DSG Timeout definitions. */
#define XDSG_TIMEOUT_TDSG1    (0x00000000U)
#define XDSG_TIMEOUT_TDSG2    (0x00000001U)
#define XDSG_TIMEOUT_TDSG3    (0x00000002U)
#define XDSG_TIMEOUT_TDSG4    (0x00000003U)

/* DSG Operating Mode definitions. */
#define XDSG_OPERATING_MODE_DISABLED    (0x00000000U)
#define XDSG_OPERATING_MODE_BASIC       (0x00000001U)
#define XDSG_OPERATING_MODE_ADVANCED    (0x00000002U)

typedef int (*xdsg_open_fp)(const DeviceName *device);

typedef void (*xdsg_close_fp)(const int fd);

typedef void (*xdsg_set_mode_fp)(const int fd,
                                 const uint32_t dsgMode);

typedef void (*xdsg_set_timeout_fp)(const int fd,
                                    const uint32_t timer,
                                    const uint32_t timeout);

typedef void (*xdsg_get_timeout_fp)(const int fd,
                                    const uint32_t timer,
                                    uint32_t * const timeout);

typedef void (*xdsg_set_channel_list_fp)(const int fd,
                                         const uint32_t numChannels,
                                         uint32_t * const channelList);

/* XDSGBasicTunnelSettings structure */
typedef struct XDSGBasicTunnelSettings_cdi
{
    uint8_t  num;
    uint8_t  mac[48];
} XDSGBasicTunnelSettings;

typedef void (*xdsg_set_basic_tunnel_fp)(const int fd,
                                         XDSGBasicTunnelSettings * const settings);

/* XDSGClassification structure */
typedef struct XDSGClassification_cdi
{
    uint16_t  classifierId;
    uint8_t   priority;
    uint32_t  sourceIPAddr;
    uint32_t  sourceIPMask;
    uint32_t  destinationIPAddr;
    uint16_t  portUsed;
    uint16_t  portStart;
    uint16_t  portEnd;
} XDSGClassification;

typedef void (*xdsg_set_advanced_tunnel_fp)(const int fd,
                                            const uint8_t mac[6],
                                            const uint32_t clientIdType,
                                            const uint32_t clientIdValue,
                                            const uint32_t numClassifiers,
                                            XDSGClassification * const settings);

typedef void (*xdsg_close_tunnel_fp)(const int fd,
                                     const uint8_t mac[6]);

/* Event definitions. */
#define XDSG_EVENT_SCAN_COMPLETED    (0x00000001U)
#define XDSG_EVENT_ONE_WAY           (0x00000002U)
#define XDSG_EVENT_TWO_WAY           (0x00000004U)
#define XDSG_EVENT_DCC               (0x00000008U)
#define XDSG_EVENT_DCD_RECEIVED      (0x00000010U)
#define XDSG_EVENT_TIMEOUT_TDSG1     (0x00000020U)
#define XDSG_EVENT_TIMEOUT_TDSG2     (0x00000040U)
#define XDSG_EVENT_TIMEOUT_TDSG3     (0x00000080U)
#define XDSG_EVENT_TIMEOUT_TDSG4     (0x00000100U)

typedef int32_t (*xdsg_subscribe_events_fp)(const int fd,
                                            const uint32_t eventMask);

typedef int32_t (*xdsg_get_events_fp)(const int fd,
                                      uint32_t * const events);

typedef void (*xdsg_scan_start_fp)(const int fd);

typedef void (*xdsg_scan_continue_fp)(const int fd);

/* XDSGDCDFragment structure */
typedef struct XDSGDCDFragment_cdi
{
    uint16_t  size;
    uint8_t   *data;
} XDSGDCDFragment;

typedef void (*xdsg_get_dcd_fp)(const int fd,
                                XDSGDCDFragment * const frag);

typedef void (*xdsg_get_ucid_fp)(const int fd,
                                 uint8_t * const ucid);

typedef void (*xdsg_get_dcc_fp)(const int fd,
                                uint8_t * const value);

typedef ssize_t (*xdsg_read_fp)(int fd,
                                void *buf,
                                size_t count);

typedef int (*xdsg_poll_fp)(struct pollfd *fds,
                            nfds_t nfds,
                            int timeout);

/* XDSGInterfaceV0 structure */
typedef struct XDSGInterfaceV0_cdi
{
    uint32_t                        features;
    xdsg_get_num_devices_fp         numDevicesFunc;
    xdsg_get_device_info_by_num_fp  byNumFunc;
    xdsg_open_fp                    openFunc;
    xdsg_close_fp                   closeFunc;
    xdsg_set_mode_fp                setDsgModeFunc;
    xdsg_set_timeout_fp             setTimeoutFunc;
    xdsg_get_timeout_fp             getTimeoutFunc;
    xdsg_set_channel_list_fp        setChannelListFunc;
    xdsg_set_basic_tunnel_fp        setBasicTunnelFunc;
    xdsg_set_advanced_tunnel_fp     setAdvancedTunnelFunc;
    xdsg_close_tunnel_fp            closeTunnelFunc;
    xdsg_subscribe_events_fp        subscribeEventsFunc;
    xdsg_get_events_fp              getEventsFunc;
    xdsg_scan_start_fp              scanStartFunc;
    xdsg_scan_continue_fp           scanContinueFunc;
    xdsg_get_dcd_fp                 getDcdFunc;
    xdsg_get_ucid_fp                getUcidFunc;
    xdsg_get_dcc_fp                 getDccFunc;
    xdsg_read_fp                    readFunc;
    xdsg_poll_fp                    pollFunc;
} XDSGInterfaceV0;

void xdsg_get_interface(const uint32_t interfaceVersion,
                        void *const ptrInterface);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XDSG_H__ */
/* End of File. */
