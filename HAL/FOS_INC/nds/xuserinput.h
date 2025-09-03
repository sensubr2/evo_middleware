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
FOS header file for the general helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XUSERINPUT_H__
#define __NDS_OSI_XUSERINPUT_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <sys/types.h>
#include <common.h>

/* Definitions and types. */
/* Event Type definitions. */
#define USER_INPUT_EVENT_SYN    (0x00U)
#define USER_INPUT_EVENT_KEY    (0x01U)
#define USER_INPUT_EVENT_REL    (0x02U)
#define USER_INPUT_EVENT_ABS    (0x03U)

/* Relative Axis definitions. */
#define USER_INPUT_REL_X        (0x00U)
#define USER_INPUT_REL_Y        (0x01U)
#define USER_INPUT_REL_Z        (0x02U)
#define USER_INPUT_REL_WHEEL    (0x03U)

/* Absolute Axis definitions. */
#define USER_INPUT_ABS_X     (0x00U)
#define USER_INPUT_ABS_Y     (0x01U)
#define USER_INPUT_ABS_Z     (0x02U)
#define USER_INPUT_ABS_RX    (0x03U)
#define USER_INPUT_ABS_RY    (0x04U)
#define USER_INPUT_ABS_RZ    (0x05U)

/* Interface Version definitions. */
#define USER_INPUT_INTERFACE_V0    (0x00000001U)

int32_t xuser_input_initialise(const int priority);

void xuser_input_terminate(void);

void xuser_input_get_interface_versions(uint32_t * const versions);

typedef int32_t (*xuser_input_load_mapping_fp)(const char *name,
                                               uint32_t length);

/* XUserInputDeviceInfo structure */
typedef struct XUserInputDeviceInfo_cdi
{
    DeviceName  device;
    uint16_t    vendorId;
    uint16_t    productId;
} XUserInputDeviceInfo;

typedef int32_t (*xuser_input_get_num_devices_fp)(uint32_t * const numDevices);

typedef int32_t (*xuser_input_get_device_info_by_num_fp)(const uint32_t deviceNumber,
                                                         XUserInputDeviceInfo * const deviceInfo);

typedef int32_t (*xuser_input_get_device_info_by_name_fp)(const DeviceName device,
                                                          XUserInputDeviceInfo * const deviceInfo);

/* Supported Event definitions. */
#define USER_INPUT_EVENT_TYPE_SYN    (0x01U)
#define USER_INPUT_EVENT_TYPE_KEY    (0x02U)
#define USER_INPUT_EVENT_TYPE_REL    (0x04U)
#define USER_INPUT_EVENT_TYPE_ABS    (0x08U)

/* Supported Feature definitions. */
#define USER_INPUT_DEVICE_FEATURE_KEY_REPEAT    (0x01U)

/* Device Property definitions. */
#define USER_INPUT_PROP_POINTER      (0x01U)
#define USER_INPUT_PROP_DIRECT       (0x02U)
#define USER_INPUT_PROP_BUTTONPAD    (0x04U)

/* XUserInputAbsInfo structure */
typedef struct XUserInputAbsInfo_cdi
{
    int32_t  value;
    int32_t  minimum;
    int32_t  maximum;
    int32_t  fuzz;
    int32_t  flat;
    int32_t  resolution;
} XUserInputAbsInfo;

/* Keywords that can be searched for within a loaded mapping file definitions. */
#define USER_INPUT_KEYWORD_DEVICE_TYPE     "DEVICE_TYPE"
#define USER_INPUT_KEYWORD_PHYSICAL_BUS    "PHYSICAL_BUS"
#define USER_INPUT_KEYWORD_MT_NO_SLOTS     "MT_NO_SLOTS"
typedef int32_t (*xuser_input_get_unique_id_fp)(const int fd,
                                                const size_t length,
                                                uint8_t * const buffer);

/* XUserInputDeviceCaps structure */
typedef struct XUserInputDeviceCaps_cdi
{
    uint32_t  features;
    uint32_t  events;
    uint16_t  properties;
} XUserInputDeviceCaps;

typedef void (*xuser_input_get_capabilities_fp)(const int fd,
                                                XUserInputDeviceCaps * const capabilities);

typedef int32_t (*xuser_input_get_multitouch_state_fp)(const int fd,
                                                       const uint32_t code,
                                                       size_t * length,
                                                       int32_t * const buffer);

typedef int32_t (*xuser_input_get_abs_fp)(const int fd,
                                          const int32_t axis,
                                          XUserInputAbsInfo * const info);

typedef int32_t (*xuser_input_get_keyword_fp)(const int fd,
                                              const char *keyword,
                                              size_t length,
                                              char * const buffer);

/* Mouse button press definitions. */
#define USER_INPUT_BTN_LEFT      (0x110U)
#define USER_INPUT_BTN_RIGHT     (0x111U)
#define USER_INPUT_BTN_MIDDLE    (0x112U)
#define USER_INPUT_BTN_SIDE      (0x113U)

/* Multi-Touch definitions. */
#define USER_INPUT_ABS_MT_SLOT           (0x2FU)
#define USER_INPUT_ABS_MT_TOUCH_MAJOR    (0x30U)
#define USER_INPUT_ABS_MT_TOUCH_MINOR    (0x31U)
#define USER_INPUT_ABS_MT_WIDTH_MAJOR    (0x32U)
#define USER_INPUT_ABS_MT_WIDTH_MINOR    (0x33U)
#define USER_INPUT_ABS_MT_ORIENTATION    (0x34U)
#define USER_INPUT_ABS_MT_POSITION_X     (0x35U)
#define USER_INPUT_ABS_MT_POSITION_Y     (0x36U)
#define USER_INPUT_ABS_MT_TOOL_TYPE      (0x37U)
#define USER_INPUT_ABS_MT_BLOB_ID        (0x38U)
#define USER_INPUT_ABS_TRACKING_ID       (0x39U)
#define USER_INPUT_ABS_MT_PRESSURE       (0x3AU)
#define USER_INPUT_ABS_MT_DISTANCE       (0x3BU)

/* Multi-Touch - Touch Type definitions. */
#define USER_INPUT_MT_TOOL_FINGER    (0x00U)
#define USER_INPUT_MT_TOOL_PEN       (0x01U)

/* Key State definitions. */
#define USER_INPUT_KEY_VALUE_UP        (0x00U)
#define USER_INPUT_KEY_VALUE_DOWN      (0x01U)
#define USER_INPUT_KEY_VALUE_REPEAT    (0x02U)

/* Synchronisation definitions. */
#define USER_INPUT_SYN_REPORT       (0x00U)
#define USER_INPUT_SYN_MT_REPORT    (0x01U)
#define USER_INPUT_SYN_DROPPED      (0x02U)

/* XUserInputEvent structure */
typedef struct XUserInputEvent_cdi
{
    struct timeval  time;
    uint16_t        type;
    uint16_t        code;
    int32_t         value;
} XUserInputEvent;

typedef int (*xuser_input_open_fp)(const DeviceName * device);

typedef void (*xuser_input_close_fp)(const int fd);

typedef int32_t (*xuser_input_read_fp)(const int fd,
                                       XUserInputEvent * const buffer,
                                       const size_t count);

typedef void (*xuser_input_set_auto_repeat_fp)(const int fd,
                                               uint32_t delay,
                                               uint32_t period);

/* XUserInputInterfaceV0 structure */
typedef struct XUserInputInterfaceV0_cdi
{
    uint32_t                                features;
    xuser_input_load_mapping_fp             loadMappingFunc;
    xuser_input_get_num_devices_fp          numDevicesFunc;
    xuser_input_get_device_info_by_num_fp   byNumFunc;
    xuser_input_get_device_info_by_name_fp  byNameFunc;
    xuser_input_open_fp                     openFunc;
    xuser_input_close_fp                    closeFunc;
    xuser_input_read_fp                     readFunc;
    xuser_input_set_auto_repeat_fp          setAutoRepeatFunc;
    xuser_input_get_unique_id_fp            getUniqueIdFunc;
    xuser_input_get_multitouch_state_fp     getMultitouchStateFunc;
    xuser_input_get_capabilities_fp         getCapabilitiesFunc;
    xuser_input_get_abs_fp                  getAbsFunc;
    xuser_input_get_keyword_fp              getKeywordFunc;
} XUserInputInterfaceV0;

void xuser_input_get_interface(const uint32_t interfaceVersion,
                               void * const ptrInterface);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XUSERINPUT_H__ */
/* End of File. */
