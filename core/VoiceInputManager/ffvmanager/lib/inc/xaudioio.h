/*
Copyright ((c)) NDS Limited 2005-2022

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
FOS header file for the audio input output helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XAUDIOIO_H__
#define __NDS_OSI_XAUDIOIO_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <poll.h>
#include <stdint.h>
#include <sys/types.h>
#include <common.h>
#include <pcm_format.h>

/* Definitions and types. */
/* Error Definitions definitions. */
#define XAUDIOIO_ERROR_OK                (0)
#define XAUDIOIO_ERROR_NO_MEMORY         (-1)
#define XAUDIOIO_ERROR_NO_DEVICE         (-2)
#define XAUDIOIO_ERROR_EVENT_OVERFLOW    (-3)
#define XAUDIOIO_ERROR_UNSPECIFIED       (-10)

/* Interface Versions definitions. */
#define XAUDIOIO_INTERFACE_V0    (0x00000001U)

int32_t xaudio_io_initialise(const int priority);

void xaudio_io_terminate(void);

void xaudio_io_get_interface_versions(uint32_t * const versions);

/* Device Mode Definitions definitions. */
#define XAUDIOIO_DEVICE_MODE_PLAYBACK     (0U)
#define XAUDIOIO_DEVICE_MODE_RECORDING    (1U)

/* XAudioIODeviceInfo structure */
typedef struct XAudioIODeviceInfo_cdi
{
    DeviceName  device;
    uint16_t    deviceMode;
    uint32_t    sampleFormats;
    uint32_t    sampleRates;
    uint32_t    sampleSizes;
    size_t      bufferSize;
} XAudioIODeviceInfo;

typedef int32_t (*xaudio_io_get_num_devices_fp)(uint32_t * const numDevices);

typedef int32_t (*xaudio_io_get_device_info_by_num_fp)(const uint32_t deviceNumber,
                                                       XAudioIODeviceInfo * const deviceInfo);

typedef int32_t (*xaudio_io_get_device_info_by_name_fp)(const DeviceName device,
                                                        XAudioIODeviceInfo * const deviceInfo);

typedef int (*xaudio_io_open_fp)(const DeviceName *device);

typedef void (*xaudio_io_close_fp)(const int fd);

/* XAudioIODeviceConfig structure */
typedef struct XAudioIODeviceConfig_cdi
{
    uint32_t  sampleFormat;
    uint32_t  sampleRate;
    uint32_t  sampleSize;
} XAudioIODeviceConfig;

typedef int32_t (*xaudio_io_configure_fp)(const int fd,
                                          XAudioIODeviceConfig * config);

typedef int32_t (*xaudio_io_start_fp)(const int fd);

typedef int32_t (*xaudio_io_stop_fp)(const int fd);

typedef int32_t (*xaudio_io_flush_fp)(const int fd);

/* Event Definitions definitions. */
#define XAUDIOIO_EVENT_DEVICE_DATA_OVERFLOW    (0x00000001U)

typedef int32_t (*xaudio_io_subscribe_events_fp)(const int fd,
                                                 const uint32_t eventMask);

typedef int32_t (*xaudio_io_get_events_fp)(const int fd,
                                           uint32_t * events);

typedef int32_t (*xaudio_io_read_fp)(const int fd,
                                     uint8_t * data,
                                     size_t count);

typedef int32_t (*xaudio_io_write_fp)(const int fd,
                                      uint8_t * data,
                                      size_t count);

int32_t xaudio_io_set_target(const int fd);

/* XAudioIOInterfaceV0 structure */
typedef struct XAudioIOInterfaceV0_cdi
{
    uint32_t                              features;
    xaudio_io_get_num_devices_fp          numDevicesFunc;
    xaudio_io_get_device_info_by_num_fp   byNumFunc;
    xaudio_io_get_device_info_by_name_fp  byNameFunc;
    xaudio_io_open_fp                     openFunc;
    xaudio_io_close_fp                    closeFunc;
    xaudio_io_configure_fp                configureFunc;
    xaudio_io_start_fp                    startFunc;
    xaudio_io_stop_fp                     stopFunc;
    xaudio_io_flush_fp                    flushFunc;
    xaudio_io_subscribe_events_fp         subscribeEventsFunc;
    xaudio_io_get_events_fp               getEventsFunc;
    xaudio_io_read_fp                     readFunc;
    xaudio_io_write_fp                    writeFunc;
} XAudioIOInterfaceV0;

void xaudio_io_get_interface(const uint32_t interfaceVersion,
                             void * const ptrInterface);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XAUDIOIO_H__ */
/* End of File. */
