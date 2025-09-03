/*
Copyright ((c)) NDS Limited 2005-2020

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
CDI Issue 25
*/

/*
CDI header file for the temperature sensors device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_TEMPERATURESENSORS_H__
#define __NDS_CDI_TEMPERATURESENSORS_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* TemperatureSensors Type definitions. */
#define TEMPERATURE_SENSOR_CPU      (0x00000001U)
#define TEMPERATURE_SENSOR_CASE     (0x00000002U)
#define TEMPERATURE_SENSOR_HDD      (0x00000004U)
#define TEMPERATURE_SENSOR_TUNER    (0x00000008U)

/* TemperatureSensors Event definitions. */
#define TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM      (0x00000001U)
#define TEMPERATURE_SENSORS_EVENT_CASE_TEMPERATURE_ALARM     (0x00000002U)
#define TEMPERATURE_SENSORS_EVENT_HDD_TEMPERATURE_ALARM      (0x00000004U)
#define TEMPERATURE_SENSORS_EVENT_TUNER_TEMPERATURE_ALARM    (0x00000008U)
#define TEMPERATURE_SENSORS_EVENT_TEMPERATURE_ALARM          (0x00000010U)

/* TemperatureSensor structure */

/* Obsolete:
   The following definition for TemperatureSensor is obsolete
   as of CDI [version 2] Issue 24
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct TemperatureSensor_cdi
{
    uint32_t  sensor;
    uint32_t  temperature;
} TemperatureSensor;

/* Capabilities Versions definitions. */
#define TEMPERATURE_SENSORS_CAP_V0    (0x00000001U)
#define TEMPERATURE_SENSORS_CAP_V1    (0x00000002U)

/* Alarm Trigger Direction definitions. */
#define TEMPERATURE_SENSORS_ENHANCED_ALARM_TRIGGER_RISING     (0x01U)
#define TEMPERATURE_SENSORS_ENHANCED_ALARM_TRIGGER_FALLING    (0x02U)

/* TemperatureSensorRange structure */

/* Obsolete:
   The following definition for TemperatureSensorRange is obsolete
   as of CDI [version 2] Issue 24
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct TemperatureSensorRange_cdi
{
    uint32_t  sensor;
    uint32_t  temperatureMin;
    uint32_t  temperatureMax;
} TemperatureSensorRange;

/* TemperatureSensorsCapsEx structure */
typedef struct TemperatureSensorsCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} TemperatureSensorsCapsEx;

/* TemperatureSensorsCapsV0 structure */
typedef struct TemperatureSensorsCapsV0_cdi
{
    uint32_t  temperatureSensorTypes;
} TemperatureSensorsCapsV0;

/* TemperatureSensorsCapsV1 structure */
typedef struct TemperatureSensorsCapsV1_cdi
{
    uint32_t  features;
    uint32_t  temperatureSensorTypes;
} TemperatureSensorsCapsV1;

/* TemperatureSensorNumDevices structure */
typedef struct TemperatureSensorNumDevices_cdi
{
    uint32_t  temperatureSensorType;
    uint8_t   numDevices;
} TemperatureSensorNumDevices;

/* TemperatureSensorDeviceName structure */
typedef struct TemperatureSensorDeviceName_cdi
{
    uint32_t    temperatureSensorType;
    uint8_t     deviceIndex;
    DeviceName  device;
} TemperatureSensorDeviceName;

/* TemperatureSensorRangeEx structure */
typedef struct TemperatureSensorRangeEx_cdi
{
    uint32_t  temperatureSensorType;
    uint8_t   deviceIndex;
    uint32_t  temperatureMin;
    uint32_t  temperatureMax;
    uint32_t  temperatureThresholdLow;
    uint32_t  temperatureThresholdHigh;
} TemperatureSensorRangeEx;

/* TemperatureSensorTemperature structure */
typedef struct TemperatureSensorTemperature_cdi
{
    uint32_t  temperatureSensorType;
    uint8_t   deviceIndex;
    uint32_t  temperature;
} TemperatureSensorTemperature;

/* TemperatureSensorSetAlarm structure */
typedef struct TemperatureSensorSetAlarm_cdi
{
    uint32_t  temperatureSensorType;
    uint8_t   deviceIndex;
    uint32_t  temperature;
    uint8_t   alarmTriggerDirection;
} TemperatureSensorSetAlarm;

/* TemperatureSensorAlarmEvent structure */
typedef struct TemperatureSensorAlarmEvent_cdi
{
    uint32_t  event;
    uint32_t  temperatureSensorType;
    uint8_t   deviceIndex;
    union
    {
        uint8_t  alarmTriggerDirection;
        uint8_t  reserved[16];
    } u;
} TemperatureSensorAlarmEvent;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == TEMPERATURE_SENSORS_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define TEMPERATURE_SENSORS_SUBSCRIBE_EVENTS                 (int)CDI_IOW_I(CDI_ENVCNTRL_ID, (CDI_DEV_TEMPSEN_BASE+0U))

/* int ioctl(int fd,
             int request == TEMPERATURE_SENSORS_GET_EVENTS,
             int *events);
*/

/* Obsolete:
   The following definition for ioctl TEMPERATURE_SENSORS_GET_EVENTS
   is obsolete as of CDI [version 2] Issue 24
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define TEMPERATURE_SENSORS_GET_EVENTS                       (int)CDI_IOR_I(CDI_ENVCNTRL_ID, (CDI_DEV_TEMPSEN_BASE+1U))

/* int ioctl(int fd,
             int request == TEMPERATURE_SENSORS_GET_CAPS,
             uint32_t *arg);
*/

/* Obsolete:
   The following definition for ioctl TEMPERATURE_SENSORS_GET_CAPS
   is obsolete as of CDI [version 2] Issue 24
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define TEMPERATURE_SENSORS_GET_CAPS                         (int)CDI_IOR_T(CDI_ENVCNTRL_ID, (CDI_DEV_TEMPSEN_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == TEMPERATURE_SENSORS_GET_TEMPERATURE_RANGE,
             TemperatureSensorRange *arg);
*/

/* Obsolete:
   The following definition for ioctl TEMPERATURE_SENSORS_GET_TEMPERATURE_RANGE
   is obsolete as of CDI [version 2] Issue 24
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define TEMPERATURE_SENSORS_GET_TEMPERATURE_RANGE            (int)CDI_IORW_T(CDI_ENVCNTRL_ID, (CDI_DEV_TEMPSEN_BASE+3U), TemperatureSensorRange)

/* int ioctl(int fd,
             int request == TEMPERATURE_SENSORS_GET_TEMPERATURE,
             TemperatureSensor *arg);
*/

/* Obsolete:
   The following definition for ioctl TEMPERATURE_SENSORS_GET_TEMPERATURE
   is obsolete as of CDI [version 2] Issue 24
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define TEMPERATURE_SENSORS_GET_TEMPERATURE                  (int)CDI_IORW_T(CDI_ENVCNTRL_ID, (CDI_DEV_TEMPSEN_BASE+4U), TemperatureSensor)

/* int ioctl(int fd,
             int request == TEMPERATURE_SENSORS_SET_TEMPERATURE_ALARM,
             TemperatureSensor *arg);
*/

/* Obsolete:
   The following definition for ioctl TEMPERATURE_SENSORS_SET_TEMPERATURE_ALARM
   is obsolete as of CDI [version 2] Issue 24
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define TEMPERATURE_SENSORS_SET_TEMPERATURE_ALARM            (int)CDI_IOW_T(CDI_ENVCNTRL_ID, (CDI_DEV_TEMPSEN_BASE+5U), TemperatureSensor)

/* int ioctl(int fd,
             int request == TEMPERATURE_SENSORS_GET_ALARM_DEVICE,
             DeviceName *device);
*/

/* Obsolete:
   The following definition for ioctl TEMPERATURE_SENSORS_GET_ALARM_DEVICE
   is obsolete as of CDI [version 2] Issue 24
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define TEMPERATURE_SENSORS_GET_ALARM_DEVICE                 (int)CDI_IORW_T(CDI_ENVCNTRL_ID, (CDI_DEV_TEMPSEN_BASE+6U), DeviceName)

/* int ioctl(int fd,
             int request == TEMPERATURE_SENSORS_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define TEMPERATURE_SENSORS_GET_CAPS_EX_VERSIONS             (int)CDI_IOR_T(CDI_ENVCNTRL_ID, (CDI_DEV_TEMPSEN_BASE+7U), uint32_t)

/* int ioctl(int fd,
             int request == TEMPERATURE_SENSORS_GET_CAPS_EX,
             TemperatureSensorsCapsEx *caps);
*/
#define TEMPERATURE_SENSORS_GET_CAPS_EX                      (int)CDI_IORW_T(CDI_ENVCNTRL_ID, (CDI_DEV_TEMPSEN_BASE+8U), TemperatureSensorsCapsEx)

/* int ioctl(int fd,
             int request == TEMPERATURE_SENSORS_GET_NUM_DEVICES,
             TemperatureSensorNumDevices *arg);
*/
#define TEMPERATURE_SENSORS_GET_NUM_DEVICES                  (int)CDI_IORW_T(CDI_ENVCNTRL_ID, (CDI_DEV_TEMPSEN_BASE+9U), TemperatureSensorNumDevices)

/* int ioctl(int fd,
             int request == TEMPERATURE_SENSORS_GET_DEVICE_NAME,
             TemperatureSensorDeviceName *arg);
*/
#define TEMPERATURE_SENSORS_GET_DEVICE_NAME                  (int)CDI_IORW_T(CDI_ENVCNTRL_ID, (CDI_DEV_TEMPSEN_BASE+10U), TemperatureSensorDeviceName)

/* int ioctl(int fd,
             int request == TEMPERATURE_SENSORS_GET_TEMPERATURE_RANGE_EX,
             TemperatureSensorRangeEx *arg);
*/
#define TEMPERATURE_SENSORS_GET_TEMPERATURE_RANGE_EX         (int)CDI_IORW_T(CDI_ENVCNTRL_ID, (CDI_DEV_TEMPSEN_BASE+11U), TemperatureSensorRangeEx)

/* int ioctl(int fd,
             int request == TEMPERATURE_SENSORS_GET_TEMPERATURE_EX,
             TemperatureSensorTemperature *arg);
*/
#define TEMPERATURE_SENSORS_GET_TEMPERATURE_EX               (int)CDI_IORW_T(CDI_ENVCNTRL_ID, (CDI_DEV_TEMPSEN_BASE+12U), TemperatureSensorTemperature)

/* int ioctl(int fd,
             int request == TEMPERATURE_SENSORS_SET_TEMPERATURE_ALARM_EX,
             TemperatureSensorSetAlarm *arg);
*/
#define TEMPERATURE_SENSORS_SET_TEMPERATURE_ALARM_EX         (int)CDI_IOW_T(CDI_ENVCNTRL_ID, (CDI_DEV_TEMPSEN_BASE+13U), TemperatureSensorSetAlarm)

/* int ioctl(int fd,
             int request == TEMPERATURE_SENSORS_GET_NEXT_EVENT,
             TemperatureSensorAlarmEvent *arg);
*/
#define TEMPERATURE_SENSORS_GET_NEXT_EVENT                   (int)CDI_IOR_T(CDI_ENVCNTRL_ID, (CDI_DEV_TEMPSEN_BASE+14U), TemperatureSensorAlarmEvent)

#endif
/* End of File. */
