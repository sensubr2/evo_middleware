/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  SHIM
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_temp_sens.c
*  Author              :
*  Originated          :
*
*  Description         :  Shim initialisation
*
* CQs Fixed:
* 603604 - Thermal shutdown feature implementation
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:           $$Date:   Sep  2 2008 14:00:00  $
*
******************************************************************************/
/* CQ ULive00603604  - Thermal shutdown feature implementation  */
/*CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 */
/*CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.73*/
/*CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87*/

#include <stdio.h>
#include <fcntl.h>
#include <stdbool.h>
#include <unistd.h>
#include <errno.h>
#include <poll.h>
/* CDI Headers */
#include <common.h>
#include <temperaturesensors.h>

/* HDI Headers */
#include "type.h"
#include "hditype.h"
#include "hdisys.h"
#include "ucos.h"
#include "hdievent.h"
//#include "swconfig.h"
#include "swconfig.h"
#include "drvinit.h"
#include "shim_debug.h"
#include "shim_init.h"
#include "shim_temp_sens.h"
#include <sys/types.h>
#include <sys/stat.h>

#if defined( SHIM_TEMPERATURE_SENSOR_DEVICE_SUPPORTED ) && defined( SHIM_TEMPERATURE_SENSOR_CAPABILITY_VERSION_SUPPORT )

#define TEMPERATURE_SENSORS_POLLING_TIMEOUT         (500)
#define POLLING_TIMEOUT_INFINITE                    (-1)
/*
 * Invalid sensor type made as 0xFF, considering the type doesn't reach upto 255.
 */
#define SENSOR_TYPE_INVALID                         (0xFF)

static uint32_t f_capability_version = 0;
static TEMP_SENSORS_EX_t  f_temperature_sensor = {0};
static int f_temperature_sensor_read_fd = -1, f_temperature_sensor_write_fd = -1;
static unsigned int f_sensors_subscribed_events = 0;
static ULONG f_task_temperature_sensor_stack[TEMP_SENSOR_STACK_SIZE];
void SHIMMonitortemperatureTask(void *d);
/*
 * Interface APIs.
 */

HDI_STATUS SHIMCloseTemperatureSensorDevice(void);

/*
 * Private function prototypes.
 */

static uint32_t hdi2cdi_device_type_conversion(uint32_t);
static int get_device_index_by_sensor_type(uint32_t);
static int open_fifo( char*,int*, int*);
static int fire_temperature_alarm(HDI_DEVICE_TYPE device_type, BOOLEAN polling_timeout);
static void reset_sensor_events(HDI_DEVICE_TYPE device_type);
static int get_device_temperature_diff(TemperatureSensor *sensor, int *temperature_diff);

/*
 * Private Functions
 */

static int get_device_index_by_sensor_type(uint32_t sensor_type)
{
    int device_index  = -1;

    SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"  ");
    switch(sensor_type)
    {
        case TEMPERATURE_SENSOR_CPU:
            device_index = 0;
            break;
        case TEMPERATURE_SENSOR_CASE:
            device_index = 1;
            break;
        case TEMPERATURE_SENSOR_HDD:
            device_index = 2;
            break;
        case TEMPERATURE_SENSOR_TUNER:
            device_index = 3;
            break;
        default:
            SYS_DBG(ALL_FEATURES, SYS_ERR,"get_device_index_by_sensor_type:No index found for the  sensor_type: %d\n",sensor_type);
            break;
    }
    SYS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"  return value device_index: %d\n",device_index);

    return device_index;
}

static uint32_t hdi2cdi_device_type_conversion(uint32_t hdi_device_type)
{
    uint32_t cdi_device_type = SENSOR_TYPE_INVALID;
    SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY," ");

    switch(hdi_device_type)
    {
        case HDI_HDD:
            cdi_device_type = TEMPERATURE_SENSOR_HDD;
            break;
        case HDI_CPU:
            cdi_device_type = TEMPERATURE_SENSOR_CPU;
            break;
        case HDI_RF_FRONT:
            cdi_device_type = TEMPERATURE_SENSOR_TUNER;
            break;
        case HDI_TEST_POINT:
            cdi_device_type = TEMPERATURE_SENSOR_CASE;
            break;
        default:
            SYS_DBG(ALL_FEATURES, SYS_ERR,"hdi2cdi_device_type_conversion:No cdi device found for the  device_type: %d\n",hdi_device_type);
            break;
    }

    SYS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"  return value cdi_device_type : %d\n",cdi_device_type);
    return cdi_device_type;
}

int get_device_temperature_diff(TemperatureSensor *sensor, int *temperature_diff)
{
    int retval = NOT_OK, sensor_index = -1,status = -1;
    SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"  ");

    if( sensor != NULL && temperature_diff != NULL && f_capability_version == TEMPERATURE_SENSORS_CAP_V0)
    {
        status = SYSTEM_IOCTL(f_temperature_sensor.fd, TEMPERATURE_SENSORS_GET_TEMPERATURE, sensor);
        if(status == -1)
        {
            SYS_DBG(ALL_FEATURES, SYS_ERR,"get_device_temperature_diff:Get sensor temperature failed for sensor : %d , errno = %d\n", sensor->sensor, errno);
        }
        else
        {
            sensor_index = get_device_index_by_sensor_type(sensor->sensor);

            if(sensor_index >= 0 && sensor_index < NUM_TEMP_SENSORS)
            {
                *temperature_diff = (int)(sensor->temperature - f_temperature_sensor.alarm_temperature[sensor_index]);
                retval = OK;
            }
        }
    }

    SYS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"get_device_temperature_diff: temperature_diff : %d, retval=%d\n",*temperature_diff,retval);
    return retval;
}

void shim_print_current_temperature_values(void)
{
   int device_type = 0;
   int cdi_device_type = 0;
   int  temperature_diff = 0;
   int retval;
   TemperatureSensor sensor;

   for (device_type = HDI_HDD; device_type <= HDI_DECODER; device_type++)
   {
        cdi_device_type = hdi2cdi_device_type_conversion(device_type);

        if (cdi_device_type != SENSOR_TYPE_INVALID)
       {
            sensor.sensor = cdi_device_type;
            retval = get_device_temperature_diff(&sensor,&temperature_diff);
            if(retval == OK)
            {
                SYS_DBG(ALL_FEATURES,SYS_MSG,
                            "shim_print_current_temperature_values : sensor type[HDI %d/CDI %d] status %d Current temperature difference [%d]\n",
                            device_type,
                            cdi_device_type,
                            retval,
                            temperature_diff);
            }
            else
            {
                SYS_DBG(ALL_FEATURES,SYS_MSG,
                            "shim_print_current_temperature_values : sensor type[HDI %d/CDI %d] failed to get diff value retval: %d",
                            device_type,
                            cdi_device_type,
                            retval);

            }
        }
   }
}

static int fire_temperature_alarm(HDI_DEVICE_TYPE device_type, BOOLEAN polling_timeout)
{
    int retval = OK;
    int status = -1;
    int temp_diff = 0;
    TemperatureSensor temperature_sensor;
    HDI_PL_DIAGNOSTIC_ALARM temperature_alarm;

    SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"  ");

    switch(device_type)
    {
        case HDI_CPU:
            temperature_sensor.sensor = TEMPERATURE_SENSOR_CPU;
            break;
        case HDI_HDD:
            temperature_sensor.sensor = TEMPERATURE_SENSOR_HDD;
            break;
        case HDI_TEST_POINT:
            temperature_sensor.sensor = TEMPERATURE_SENSOR_CASE;
            break;
        case HDI_RF_FRONT:
            temperature_sensor.sensor = TEMPERATURE_SENSOR_TUNER;
            break;

        default:
            SYS_DBG(ALL_FEATURES, SYS_ERR,"fire_temperature_alarm: device type not supported : %d\n",device_type);
            retval = NOT_OK;
            break;
    }

    if(retval == OK)
    {
        retval = get_device_temperature_diff(&temperature_sensor,&temp_diff);

        if(retval == OK)
        {
            if(temp_diff >= 0)
            {
                SYS_DBG(ALL_FEATURES, SYS_ERR,"fire_temperature_alarm:Notified temperature alarm to core, temperature value: %d\n",temp_diff);
                temperature_alarm.device_type = device_type;
                temperature_alarm.alarm_type.temperature_exceeded.temperature = temp_diff;
                status = OSQPostToCore(HDI_EV_DIAGNOSTIC_ALARM, &temperature_alarm, (USHORT)sizeof(HDI_PL_DIAGNOSTIC_ALARM));

                if(status != OS_NO_ERR)
                {
                    SYS_DBG(ALL_FEATURES, SYS_ERR,"fire_temperature_alarm:failed to post event to core\n");
                    retval = NOT_OK;
                }
            }

            if(polling_timeout)
            {
                if(f_sensors_subscribed_events)
                {
                    reset_sensor_events(device_type);
                }
            }
        }
    }

    SYS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT," retval=%d\n",retval);
    return retval;
}


static void reset_sensor_events(HDI_DEVICE_TYPE device_type)
{
    SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY," ");

    switch(device_type)
    {
        case HDI_CPU :
            f_sensors_subscribed_events &= ~(TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM);
            break;
        case HDI_HDD :
            f_sensors_subscribed_events &= ~(TEMPERATURE_SENSORS_EVENT_HDD_TEMPERATURE_ALARM);
            break;
        case HDI_TEST_POINT :
            f_sensors_subscribed_events &= ~(TEMPERATURE_SENSORS_EVENT_CASE_TEMPERATURE_ALARM);
            break;
        case HDI_RF_FRONT :
            f_sensors_subscribed_events &= ~(TEMPERATURE_SENSORS_EVENT_TUNER_TEMPERATURE_ALARM);
            break;
        default :
            SYS_DBG(ALL_FEATURES, SYS_ERR,"reset_sensor_events: no events to reset for the device : %d\n",device_type);
            break;
    }

    SYS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT," ");
}


static int open_fifo(char *filename,int *read_fd, int *write_fd)
{
    int  retval= NOT_OK;
    int status;

    SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"  ");

    status  = mkfifo((char *)filename, S_IRWXU);

    if(status ==-1)
    {
        SYS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"open_fifo:Failed to make fifo");
    }
    else
    {
        *read_fd = open((char*)filename, O_NONBLOCK|O_RDONLY);
        *write_fd = open((char*)filename, O_WRONLY);
        unlink((char*)filename);
        retval = OK;
    }

    SYS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT," retval=%d\n ",retval);

    return (retval);
}

void SHIMMonitortemperatureTask(void *d)
{
    int retval,poll_time = POLLING_TIMEOUT_INFINITE;
    UBYTE  os_err = OS_NO_ERR;
    int read_length = -1;
    char buf[2];
    int nfds = 0;
    struct pollfd pfd[2];
    int sensor_events = 0;

    SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY," ");
    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
    OSSemPost(driver_sync_sem);

    retval = open_fifo("/fifo/tempsensor", &f_temperature_sensor_read_fd,&f_temperature_sensor_write_fd);

    if(retval ==-1)
    {
        SYS_DBG(ALL_FEATURES,SYS_ERR,"SHIMMonitortemperatureTask:Failed to create fifo");
        return;
    }

    pfd[1].fd = f_temperature_sensor.fd;
    pfd[1].events = POLLPRI;
    pfd[1].revents = 0;

    pfd[0].fd = f_temperature_sensor_read_fd;
    pfd[0].events = POLLIN;
    pfd[0].revents = 0;

    nfds = 2;

    while(1)
    {
        sensor_events = 0;

        retval = poll(pfd,nfds,poll_time);
        if (retval < 0)
        {
            SYS_DBG(ALL_FEATURES,SYS_ERR,"SHIMMonitortemperatureTask:Polling returned an error, errno = %d",errno);
            continue;
        }
        else if ((retval > 0) && (((pfd[1].revents & POLLPRI) != 0) || ((pfd[0].revents & POLLIN) != 0)))
        {
            /*
             * Polling returned success and has got some events
             */
             SYS_DBG(ALL_FEATURES, SYS_MSG,"SHIMMonitortemperatureTask:Polling returned success and has got some events pfd.revents: [%d,%d]\n",
                                                     pfd[1].revents,pfd[0].revents );
            if (pfd[1].revents & POLLPRI)
            {
                retval = SYSTEM_IOCTL(f_temperature_sensor.fd, TEMPERATURE_SENSORS_GET_EVENTS, &sensor_events);
                if(retval == -1)
                {
                    SYS_DBG(ALL_FEATURES, SYS_ERR,"SHIMMonitortemperatureTask:[IOCTL]Get temperature events failed, errno = %d\n",errno);
                    continue;
                }
                SYS_DBG(ALL_FEATURES, SYS_MSG,"SHIMMonitortemperatureTask:Polling returned success sensor revents: %d\n",sensor_events);
            }

            if ((pfd[0].revents & POLLIN) != 0)
            {
                read_length = read(f_temperature_sensor_read_fd,buf,1);
                if(read_length < 0)
                {
                    SYS_DBG(ALL_FEATURES, SYS_ERR,"SHIMMonitortemperatureTask:Temperature sensor read failed, read_length:%d,  errno:%d \n",read_length,errno);
                }
                else if (read_length > 0)
                {
                    if((buf[0] == 'x'))
                    {
                        nfds = 1;
                        poll_time = POLLING_TIMEOUT_INFINITE;
                        continue;
                    }

                    if ((buf[0] == 's'))
                    {
                        pfd[1].fd = f_temperature_sensor.fd;
                        pfd[1].events = POLLPRI;
                        pfd[1].revents = 0;
                        nfds = 2;
                        poll_time = POLLING_TIMEOUT_INFINITE;
                        continue;
                    }
                }
            }

            if( (sensor_events & TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM) || (f_sensors_subscribed_events & TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM))
            {
                retval = fire_temperature_alarm(HDI_CPU,false);
                if(retval == OK)
                {
                    poll_time = TEMPERATURE_SENSORS_POLLING_TIMEOUT;
                }
                else
                {
                    continue;
                }
            }

            if( (sensor_events & TEMPERATURE_SENSORS_EVENT_HDD_TEMPERATURE_ALARM) || (f_sensors_subscribed_events & TEMPERATURE_SENSORS_EVENT_HDD_TEMPERATURE_ALARM))
            {
                retval = fire_temperature_alarm(HDI_HDD,false);
                if(retval == OK)
                {
                    poll_time = TEMPERATURE_SENSORS_POLLING_TIMEOUT;
                }
                else
                {
                    continue;
                }
            }

            if( (sensor_events & TEMPERATURE_SENSORS_EVENT_CASE_TEMPERATURE_ALARM) || (f_sensors_subscribed_events & TEMPERATURE_SENSORS_EVENT_CASE_TEMPERATURE_ALARM))
            {
                retval = fire_temperature_alarm(HDI_TEST_POINT,false);
                if(retval == OK)
                {
                    poll_time = TEMPERATURE_SENSORS_POLLING_TIMEOUT;
                }
                else
                {
                    continue;
                }
            }

            if((sensor_events & TEMPERATURE_SENSORS_EVENT_TUNER_TEMPERATURE_ALARM) || (f_sensors_subscribed_events & TEMPERATURE_SENSORS_EVENT_TUNER_TEMPERATURE_ALARM))
            {
                retval = fire_temperature_alarm(HDI_RF_FRONT,false);
                if(retval == OK)
                {
                    poll_time = TEMPERATURE_SENSORS_POLLING_TIMEOUT;
                }
                else
                {
                    continue;
                }
            }
        }
        else if (retval == 0)
        {
            /*
             * Poll returned due to timeout
             */

            if((f_sensors_subscribed_events & TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM) == TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM)
            {
                retval = fire_temperature_alarm(HDI_CPU,true);
                if(retval != OK)
                {
                    continue;
                }
            }

            if((f_sensors_subscribed_events & TEMPERATURE_SENSORS_EVENT_HDD_TEMPERATURE_ALARM) == TEMPERATURE_SENSORS_EVENT_HDD_TEMPERATURE_ALARM)
            {
                retval = fire_temperature_alarm(HDI_HDD,true);
                if(retval != OK)
                {
                    continue;
                }
            }

            if( (f_sensors_subscribed_events & TEMPERATURE_SENSORS_EVENT_CASE_TEMPERATURE_ALARM) == TEMPERATURE_SENSORS_EVENT_CASE_TEMPERATURE_ALARM)
            {
                retval = fire_temperature_alarm(HDI_TEST_POINT,true);
                if(retval != OK)
                {
                    continue;
                }
            }

            if((f_sensors_subscribed_events & TEMPERATURE_SENSORS_EVENT_TUNER_TEMPERATURE_ALARM) == TEMPERATURE_SENSORS_EVENT_TUNER_TEMPERATURE_ALARM)
            {
                retval = fire_temperature_alarm(HDI_RF_FRONT,true);
                if(retval != OK)
                {
                    continue;
                }
            }

            if (f_sensors_subscribed_events == 0)
            {
                SYS_DBG(ALL_FEATURES, SYS_MSG,"SHIMMonitortemperatureTask:Resetting poll_time to infinite\n");
                poll_time = POLLING_TIMEOUT_INFINITE;
            }
        }
    }
    SYS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT," SHIMMonitortemperatureTask exits");
}

HDI_STATUS SHIMCloseTemperatureSensorDevice(void)
{
    HDI_STATUS retval = NOT_OK;
    int status;

    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"  ");

    status = write(f_temperature_sensor_write_fd, "x", 1);
    if(status ==-1)
    {
        SYS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMCloseTemperatureSensorDevice:Failed to write on fd");
    }

    status = close(f_temperature_sensor.fd);
    if(status == 0)
    {
        f_temperature_sensor.fd = -1;
        retval = OK;
    }
    else
    {
        SYS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMCloseTemperatureSensorDevice:Failed to close temperature sensor device");
    }

    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," retval=%d\n ",retval);

    return retval;
}

HDI_STATUS H2C_OpenSetupTempSens(void)
{
    HDI_STATUS  retval = NOT_OK;
    int status;
    int device_type=0;
    int sensor = -1;
    int device_index =-1;
    int os_err = -1;
    TemperatureSensorsCapsEx capability={0};
    uint32_t  supported_sensor_types = 0;
    uint32_t  subscribed_events_mask = 0;
#ifndef SHIM_TEMPERATURE_SENSOR_DEVICE_SUPPORTED
        SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "");
        SYS_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT,"..Returning: feature not supported");
        return FEATURE_NOT_SUPPORTED;
#else

    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "");
    do
    {
        f_temperature_sensor.fd = SYS_OPEN(TEMP_SENSOR_DEVICE, O_RDWR);
        if(f_temperature_sensor.fd == -1)
        {
            SYS_DBG(ALL_FEATURES,SYS_ERR, "H2C_OpenSetupTempSens:Can't open temperature sensor[ %s ] device, errno = %u\n",TEMP_SENSOR_DEVICE, errno);
            break;
        }

        status = SYSTEM_IOCTL(f_temperature_sensor.fd, TEMPERATURE_SENSORS_GET_CAPS_EX_VERSIONS, &f_capability_version);
        if(status == -1)
        {
            SYS_DBG(ALL_FEATURES,SYS_ERR, "H2C_OpenSetupTempSens:[IOCTL]Get capability version failed, errno = %d\n", errno);
            break;
        }

        if(f_capability_version != TEMPERATURE_SENSORS_CAP_V0)
        {
            SYS_DBG(ALL_FEATURES,SYS_ERR, "H2C_OpenSetupTempSens:Capability version not supported, version = %d\n",f_capability_version);
            break;
        }

        /*
         * Supports a maximum of only one sensor of each type,CPU/CASE/HDD/TUNER.
         */
        capability.version = f_capability_version;
        capability.capability = &(f_temperature_sensor.capability.v0_capability);
        capability.capabilitySize = sizeof(f_temperature_sensor.capability.v0_capability);


        status = SYSTEM_IOCTL(f_temperature_sensor.fd, TEMPERATURE_SENSORS_GET_CAPS_EX, &capability);
        if(status == -1)
        {
            SYS_DBG(ALL_FEATURES,SYS_ERR, "H2C_OpenSetupTempSens:[IOCTL]Get capability failed, errno = %d\n", errno);
            break;
        }

        supported_sensor_types = f_temperature_sensor.capability.v0_capability.temperatureSensorTypes;

        for (device_type = HDI_HDD; device_type <= HDI_DECODER; device_type++)
        {
            sensor = hdi2cdi_device_type_conversion(device_type);

            if (sensor != SENSOR_TYPE_INVALID)
            {
                if (sensor & supported_sensor_types)
                {
                    if(sensor == TEMPERATURE_SENSOR_CPU)
                    {
                        subscribed_events_mask |= TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM;
                    }
                    else if(sensor == TEMPERATURE_SENSOR_HDD)
                    {
                        subscribed_events_mask |= TEMPERATURE_SENSORS_EVENT_HDD_TEMPERATURE_ALARM;
                    }
                    else if(sensor == TEMPERATURE_SENSOR_CASE)
                    {
                        subscribed_events_mask |= TEMPERATURE_SENSORS_EVENT_CASE_TEMPERATURE_ALARM;
                    }
                    else if(sensor == TEMPERATURE_SENSOR_TUNER)
                    {
                        subscribed_events_mask |= TEMPERATURE_SENSORS_EVENT_TUNER_TEMPERATURE_ALARM;
                    }
                    device_index = get_device_index_by_sensor_type(sensor);

                    if(device_index >= 0 && device_index < NUM_TEMP_SENSORS)
                    {
                        f_temperature_sensor.range.v0_temperature_range[device_index].sensor = sensor;
                        status = SYSTEM_IOCTL(f_temperature_sensor.fd, TEMPERATURE_SENSORS_GET_TEMPERATURE_RANGE,
                                                        &f_temperature_sensor.range.v0_temperature_range[device_index]);
                        if(status == -1)
                        {
                            SYS_DBG(ALL_FEATURES,SYS_ERR, "[IOCTL]H2C_OpenSetupTempSens:Get temperature range failed, errno = %d\n", errno);
                            break;
                        }
                        else
                        {
                            SYS_DBG(ALL_FEATURES,SYS_MSG, "H2C_OpenSetupTempSens: Sensor type = %x, temperature threshold range[%x,%x]\n",
                            f_temperature_sensor.range.v0_temperature_range[device_index].sensor,
                            f_temperature_sensor.range.v0_temperature_range[device_index].temperatureMin,
                            f_temperature_sensor.range.v0_temperature_range[device_index].temperatureMax);
                        }
                    }
                }
            }
        }

        if(subscribed_events_mask == 0)
        {
            SYS_DBG(ALL_FEATURES,SYS_ERR, "H2C_OpenSetupTempSens:Not a valid event mask to subscribe, subscribed_events_mask = %d\n", subscribed_events_mask);
            break;
        }

        status = SYSTEM_IOCTL(f_temperature_sensor.fd, TEMPERATURE_SENSORS_SUBSCRIBE_EVENTS,subscribed_events_mask);
        if(status == -1)
        {
            SYS_DBG(ALL_FEATURES,SYS_ERR, "[IOCTL]H2C_OpenSetupTempSens:Subscribing events failed, subscribed_events_mask = %d, error : %d\n",
                                                                                                                    subscribed_events_mask, errno);
            break;
        }
        /*
         * Create task to monitor temperature sensor events,task shall be created only once and not for every suspend
         */
        if (f_temperature_sensor_write_fd < 0)
        {
            os_err = (UBYTE)OSAddTask(SHIMMonitortemperatureTask, TEMP_SENSOR_PRIORITY,
                                            f_task_temperature_sensor_stack, TEMP_SENSOR_STACK_SIZE);
            if(os_err != OS_NO_ERR)
            {
                SYS_DBG(ALL_FEATURES,SYS_ERR,"Can't create SHIMMonitortemperature() task, os_err = %d\n", os_err);
                break;
            }
        }
        else
        {
            write(f_temperature_sensor_write_fd, "s", 1);  /* resume the task */
        }
        retval = OK;
    }while(0);

    SYS_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT,"..Exit retval : %d",retval);
    return retval;

#endif
}

HDI_STATUS HDIDiagnosticsControl(HDI_ACTION action,
                HDI_DEVICE_TYPE device_type,
                DEVICE_NO device_no,
                DIAGNOSTIC_INFO *diag_info_p)
{
#ifndef SHIM_TEMPERATURE_SENSOR_DEVICE_SUPPORTED
    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," .Action = %d, device_type=%d \n",action, device_type );
    SYS_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT," Returning feature not supported");
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS retval = OK;
    int curr_temp;
    TemperatureSensor temperature_sensor;
    int device_index;
    int status = 0;

    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," Action = %d, device_type=%d \n",action, device_type );

    do
    {
        if(diag_info_p == NULL)
        {
            SYS_DBG(ALL_FEATURES, SYS_ERR,"HDIDiagnosticsControl:Invalid parameter: device_type=%d, action=%d\n", device_type, action);
            retval = PARAMETER_ERROR;
            break;
        }

        if(f_capability_version != TEMPERATURE_SENSORS_CAP_V0)
        {
            SYS_DBG(ALL_FEATURES, SYS_ERR,"HDIDiagnosticsControl:Hardware restriction device_type=%d, action=%d\n", device_type, action);
            retval = HARDWARE_RESTRICTION;
            break;
        }
        temperature_sensor.sensor = hdi2cdi_device_type_conversion(device_type);

        if (temperature_sensor.sensor == 0)
        {
            SYS_DBG(ALL_FEATURES, SYS_ERR,"HDIDiagnosticsControl:Hardware Restriction device_type=%d, action=%d\n", device_type, action);
            retval = HARDWARE_RESTRICTION;
            break;
        }
        device_index = get_device_index_by_sensor_type(temperature_sensor.sensor);
        if(device_index < 0 || device_index >= NUM_TEMP_SENSORS)
        {
            SYS_DBG(ALL_FEATURES, SYS_ERR,"HDIDiagnosticsControl:Hardware Restriction invalid device_type=%d, action=%d\n", device_type, action);
            retval = HARDWARE_RESTRICTION;
            break;
        }
        switch(action)
        {
            case HDI_GET_TEMPERATURE_THRESHOLD:
                diag_info_p->diagnostic_type.temperature_information_p->temperature = f_temperature_sensor.range.v0_temperature_range[device_index].temperatureMax;
                SYS_DBG(ALL_FEATURES, SYS_MSG,"HDIDiagnosticsControl: Get temperature threshold = %d\n"
                                        , f_temperature_sensor.range.v0_temperature_range[device_index].temperatureMax);
                break;
            case HDI_GET_TEMPERATURE:
                status = SYSTEM_IOCTL(f_temperature_sensor.fd, TEMPERATURE_SENSORS_GET_TEMPERATURE, &temperature_sensor);
                if(status == -1)
                {
                    SYS_DBG(ALL_FEATURES, SYS_ERR,"[IOCTL]HDIDiagnosticsControl Get sensor temperature failed, errno = %d\n", errno);
                }
                else
                {
                    diag_info_p->diagnostic_type.temperature_information_p->temperature = temperature_sensor.temperature;
                    SYS_DBG(ALL_FEATURES, SYS_MSG,"HDIDiagnosticsControl: sensor.temperature = %u\n", temperature_sensor.temperature);
                }
                break;
            case HDI_SET_TEMPERATURE:
                status = SYSTEM_IOCTL(f_temperature_sensor.fd, TEMPERATURE_SENSORS_GET_TEMPERATURE, &temperature_sensor);
                if(status == -1)
                {
                    SYS_DBG(ALL_FEATURES, SYS_ERR,"[IOCTL]HDIDiagnosticsControl Read temperature before set, Get temperature failed, errno = %d\n", errno);
                }
                else
                {
                    SYS_DBG(ALL_FEATURES, SYS_MSG,"HDIDiagnosticsControl: Alaram temperature = %d\n",
                                                                        diag_info_p->diagnostic_type.temperature_information_p->temperature);
                    curr_temp = temperature_sensor.temperature;
                    f_temperature_sensor.alarm_temperature[device_index] = diag_info_p->diagnostic_type.temperature_information_p->temperature;
                    temperature_sensor.temperature = diag_info_p->diagnostic_type.temperature_information_p->temperature;
                    status = SYSTEM_IOCTL(f_temperature_sensor.fd, TEMPERATURE_SENSORS_SET_TEMPERATURE_ALARM, &temperature_sensor);

                    if(status == -1)
                    {
                        SYS_DBG(ALL_FEATURES, SYS_ERR,"[IOCTL]HDIDiagnosticsControl set temperature failed, errno = %d\n", errno);
                        break;
                    }

                    if (curr_temp >= diag_info_p->diagnostic_type.temperature_information_p->temperature)
                    {
                        switch(temperature_sensor.sensor)
                        {
                            case TEMPERATURE_SENSOR_CPU:
                                f_sensors_subscribed_events = ( f_sensors_subscribed_events | TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM);
                                break;
                            case TEMPERATURE_SENSOR_CASE:
                                f_sensors_subscribed_events = ( f_sensors_subscribed_events | TEMPERATURE_SENSORS_EVENT_CASE_TEMPERATURE_ALARM);
                                break;
                            case TEMPERATURE_SENSOR_HDD:
                                f_sensors_subscribed_events = ( f_sensors_subscribed_events | TEMPERATURE_SENSORS_EVENT_HDD_TEMPERATURE_ALARM);
                                break;
                            case TEMPERATURE_SENSOR_TUNER:
                                f_sensors_subscribed_events = ( f_sensors_subscribed_events | TEMPERATURE_SENSORS_EVENT_TUNER_TEMPERATURE_ALARM);
                                break;
                            default:
                                SYS_DBG(ALL_FEATURES, SYS_ERR,"HDIDiagnosticsControl: Hardware Restriction device_type=%d, action=%d\n", device_type, action);
                                return HARDWARE_RESTRICTION;
                        }
                        SYS_DBG(ALL_FEATURES, SYS_ERR," HDIDiagnosticsControl: WARNING: Alarm temperature reaches high threshold!!!\n");
                        write(f_temperature_sensor_write_fd, "a", 1);
                    }
                }
            break;
            case HDI_GET_CONFIGURATION:/* Need some clarification */
                SYS_DBG(ALL_FEATURES, SYS_MSG,"HDIDiagnosticsControl: HDI_GET_CONFIGURATION\n");
                    /* TODO: Retrieve test point info from CDI drivers */
                diag_info_p->diagnostic_type.test_point_info_p->test_point_request = FALSE;
                retval = HARDWARE_RESTRICTION;
            break;
            default:
                SYS_DBG(ALL_FEATURES, SYS_ERR,"HDIDiagnosticsControl: default, action was %d\n", action);
                break;
        }
        if(retval == OK && status == -1)
        {
            retval = NOT_OK;
        }
    }while(0);

    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," retval=%d\n",retval);
    return retval;
#endif
}

#else

#ifdef SHIM_TEMPERATURE_SENSOR_DEVICE_SUPPORTED
static TEMP_SENSORS_t  f_tempSensors;
static int TempSensorReadFifoFd = -1, TempSensorWriteFifoFd = -1;
int g_events = 0;
static ULONG TasktempsensorStack[TEMP_SENSOR_STACK_SIZE];


static uint32_t hdi2cdi_deviceType_conversion(uint32_t);
static int getIndex(uint32_t);
static int OpenFifo( char*,int*, int*);
HDI_STATUS SHIMCloseTemperatureSensorDevice(void);
#endif

#ifdef SHIM_TEMPERATURE_SENSOR_DEVICE_SUPPORTED
HDI_STATUS H2C_OpenSetupTempSens(void){
#if SHIM_NO_CODE
	SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY," ");
	SYS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"FEATURE NOT SUPPORTED");
	return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS  retval          = OK;
	int rv;
	int device_type=0;
	int sensor;
	int device_index;
    int os_err;

    SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY, "");

    if((f_tempSensors.fd = SYS_OPEN(TEMP_SENSOR_DEVICE, O_RDWR)) == -1)
    {
        SYS_DBG(ALL_FEATURES,SYS_ERR, "Can't open %s Device, errno = %u\n",
            TEMP_SENSOR_DEVICE, errno);
        retval = NOT_OK;
    }
    else
    {
        rv = SYSTEM_IOCTL(f_tempSensors.fd, TEMPERATURE_SENSORS_GET_CAPS, &f_tempSensors.caps);
        if(rv == -1)
        {
            SYS_DBG(ALL_FEATURES,SYS_ERR, "TEMPERATURE_SENSORS_GET_CAPS ioctl failed, errno = %d\n", errno);
            retval = NOT_OK;
        }
        else
        {
		    SYS_DBG(ALL_FEATURES,SYS_MSG, "temperature sensors caps:\n");
            SYS_DBG(ALL_FEATURES,SYS_MSG, "caps = %#x\n", f_tempSensors.caps);

			/* Getting the temperature range of the devices and storing it in the data structure */

			for (device_type=HDI_HDD;device_type<=HDI_DECODER;device_type++){
				if ((sensor = hdi2cdi_deviceType_conversion(device_type)) != -1){

					if (sensor & f_tempSensors.caps){
						device_index = getIndex(sensor);
			            f_tempSensors.range[device_index].sensor = sensor;
			            rv = SYSTEM_IOCTL(f_tempSensors.fd, TEMPERATURE_SENSORS_GET_TEMPERATURE_RANGE, &f_tempSensors.range[device_index]);
			            if(rv == -1)
			            {
			                SYS_DBG(ALL_FEATURES,SYS_ERR, "TEMPERATURE_SENSORS_GET_TEMPERATURE_RANGE ioctl failed, errno = %d\n",
			                        errno);
			                retval = NOT_OK;
			            }
			            else
			            {
			                SYS_DBG(ALL_FEATURES,SYS_MSG, "SystemInit: temperature sensors range:\n");
			                SYS_DBG(ALL_FEATURES,SYS_MSG, "sensor = %x, temperatureMin = %u, temperatureMax = %u\n",
			                    f_tempSensors.range[device_index].sensor,
			                    f_tempSensors.range[device_index].temperatureMin,
			                    f_tempSensors.range[device_index].temperatureMax);
			            }
					}
				}
			}

			/* Subscribing the events for the temperature sensors */
            rv = SYSTEM_IOCTL(f_tempSensors.fd, TEMPERATURE_SENSORS_SUBSCRIBE_EVENTS,
                  TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM |
                  TEMPERATURE_SENSORS_EVENT_HDD_TEMPERATURE_ALARM |
                  TEMPERATURE_SENSORS_EVENT_CASE_TEMPERATURE_ALARM |
                  TEMPERATURE_SENSORS_EVENT_TUNER_TEMPERATURE_ALARM );

            if(rv == -1){
				SYS_DBG(ALL_FEATURES,SYS_ERR,"TEMPERATURE_SENSORS_SUBSCRIBE_EVENTS ioctl failed, errno = %d\n",errno);
				retval = NOT_OK;
            }
            else{
				SYS_DBG(ALL_FEATURES,SYS_MSG, "\n Succefully subscribed for events\n");
            }


		    /* Create task to monitor temperature sensor events */
            /* task shall be created only once and not for every suspend*/

            if (TempSensorWriteFifoFd < 0)
            {
		    if((os_err = (UBYTE)OSAddTask(SHIMMonitortemperatureTask, TEMP_SENSOR_PRIORITY, TasktempsensorStack, TEMP_SENSOR_STACK_SIZE)) != OS_NO_ERR)
		    {
		        SYS_DBG(ALL_FEATURES,SYS_ERR,"Can't create SHIMMonitortemperature() task, os_err = %d\n", os_err);
		        retval = NOT_OK;
		    }
		    else{
		        SYS_DBG(ALL_FEATURES,SYS_MSG," Successfully created SHIMMonitortemperature task\n");
		    }

        }
            else
            {
                write(TempSensorWriteFifoFd, "s", 1);  /* resume the task */
            }
        }
    }
	SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY," retval = %d \n",retval);
	return retval;
#endif
}

void SHIMMonitortemperatureTask(void *d){
#if SHIM_NO_CODE
	SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY," ");
	SYS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"FEATURE NOT SUPPORTED");
	return;
#else
    int retval,  poll_time = -1;
    UBYTE  os_err=OS_NO_ERR;
    int readLength;
    char buf[2];
    int nfds = 0;
    TemperatureSensor tempSensor;
    struct pollfd pfd[2];
    int events =0;
    int temp_exceeded;
    HDI_PL_DIAGNOSTIC_ALARM tempalarm;
	SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY," ");
    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
	OSSemPost(driver_sync_sem);

    if((retval=OpenFifo("/fifo/tempsensor", &TempSensorReadFifoFd,&TempSensorWriteFifoFd))==-1){
		SYS_DBG(ALL_FEATURES,SYS_ERR,"Failed to create Fifo");
    }
    else {
		SYS_DBG(ALL_FEATURES,SYS_MSG,"tempsensor fifo created successfully \n");
   	}

    pfd[1].fd = f_tempSensors.fd;
    pfd[1].events = POLLPRI;
    pfd[1].revents = 0;

    pfd[0].fd = TempSensorReadFifoFd;
    pfd[0].events = POLLIN;
    pfd[0].revents = 0;

    nfds = 2;



	while(1){
		retval = poll(pfd,nfds,poll_time);

        if (retval <0) {
            SYS_DBG(ALL_FEATURES,SYS_MSG,"POLL returned error. errno = %d",errno);
            continue;
        }
		else if (((retval > 0) && ((pfd[1].revents & POLLPRI) != 0) )||((retval > 0)&& ((pfd[0].revents & POLLIN) != 0))) {
		/* Poll Returned success. Has got some events */
			if (pfd[1].revents & POLLPRI) {
		    	events = 0;
	            retval = SYSTEM_IOCTL(f_tempSensors.fd, TEMPERATURE_SENSORS_GET_EVENTS, &events);
    	        if(retval == -1) {
        	    	SYS_DBG(ALL_FEATURES, SYS_ERR,"TEMPERATURE_SENSORS_GET_EVENTS ioctl failed, errno = %d\n",errno);
	                continue;
             	}
          	}
            if ((pfd[0].revents & POLLIN) != 0) {
				readLength=read(TempSensorReadFifoFd,buf,1);
        		if(readLength<0){
        			SYS_DBG(ALL_FEATURES, SYS_ERR,"TempSensor read failed %d err %d \n",readLength,errno);
        		}
                else if ((readLength > 0) && (buf[0] == 'a'))
				{

				}
				else if ((readLength > 0) && (buf[0] == 'x'))
				{
                    nfds = 1;
                    poll_time = -1;
                    continue;
				}
				else if ((readLength > 0) && (buf[0] == 's'))
				{
                    pfd[1].fd = f_tempSensors.fd;
                    pfd[1].events = POLLPRI;
                    pfd[1].revents = 0;
                    nfds = 2;
                    poll_time = -1;
                    continue;
				}

          	}

			if( (events & TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM) || (g_events & TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM)) {
				tempalarm.device_type = HDI_CPU;
				tempSensor.sensor = TEMPERATURE_SENSOR_CPU;

				if(Shim_get_temp_exceeded(&tempSensor, &temp_exceeded) == OK) {

					tempalarm.alarm_type.temperature_exceeded.temperature = temp_exceeded;

					if (postTemperatureStatus(&tempalarm, false) == OS_NO_ERR){
						poll_time = 500;
					}
				}
				else {
					continue;
				}
			}

			if( (events & TEMPERATURE_SENSORS_EVENT_HDD_TEMPERATURE_ALARM) || (g_events & TEMPERATURE_SENSORS_EVENT_HDD_TEMPERATURE_ALARM)) {
				tempalarm.device_type = HDI_HDD;
				tempSensor.sensor = TEMPERATURE_SENSOR_HDD;

				if(Shim_get_temp_exceeded(&tempSensor, &temp_exceeded) == OK) {

					tempalarm.alarm_type.temperature_exceeded.temperature = temp_exceeded;

					if (postTemperatureStatus(&tempalarm, false) == OS_NO_ERR){
						poll_time = 500;
					}
				}
				else {
					continue;
				}
			}

			if( (events & TEMPERATURE_SENSORS_EVENT_CASE_TEMPERATURE_ALARM) || (g_events & TEMPERATURE_SENSORS_EVENT_CASE_TEMPERATURE_ALARM)) {
				tempalarm.device_type = HDI_TEST_POINT;
				tempSensor.sensor = TEMPERATURE_SENSOR_CASE;

				if(Shim_get_temp_exceeded(&tempSensor, &temp_exceeded) == OK) {

					tempalarm.alarm_type.temperature_exceeded.temperature = temp_exceeded;
					if (postTemperatureStatus(&tempalarm, false) == OS_NO_ERR){
						poll_time = 500;
					}
				}
				else {
					continue;
				}
			}

			if((events & TEMPERATURE_SENSORS_EVENT_TUNER_TEMPERATURE_ALARM) || (g_events & TEMPERATURE_SENSORS_EVENT_TUNER_TEMPERATURE_ALARM)) {
				tempalarm.device_type = HDI_RF_FRONT;
				tempSensor.sensor = TEMPERATURE_SENSOR_TUNER;

				if(Shim_get_temp_exceeded(&tempSensor, &temp_exceeded) == OK) {
					tempalarm.alarm_type.temperature_exceeded.temperature = temp_exceeded;

					if (postTemperatureStatus(&tempalarm, false) == OS_NO_ERR){
						poll_time = 500;
					}
				}
				else {
					continue;
				}
			}
		}
		else if (retval == 0){
			/* Poll returned due to timeout */

			if( (events & TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM) || (g_events & TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM)) {
            	tempalarm.device_type = HDI_CPU;
                tempSensor.sensor = TEMPERATURE_SENSOR_CPU;

                if(Shim_get_temp_exceeded(&tempSensor, &temp_exceeded) == OK) {
					if (temp_exceeded >= 0) {
						tempalarm.alarm_type.temperature_exceeded.temperature = temp_exceeded;
                        postTemperatureStatus( &tempalarm, true);
                    }
                    else {
						SYS_DBG(ALL_FEATURES, SYS_MSG,"Temperature of CPU returned to normal.\n");
						events &= ~(TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM) ;
      			            if(g_events) {
      				        g_events &= ~(TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM);
      				      }
					}
				}
                else {
                	continue;
                }
			}

			if( (events & TEMPERATURE_SENSORS_EVENT_HDD_TEMPERATURE_ALARM) || (g_events & TEMPERATURE_SENSORS_EVENT_HDD_TEMPERATURE_ALARM)) {
				tempalarm.device_type = HDI_HDD;
				tempSensor.sensor = TEMPERATURE_SENSOR_HDD;

				if(Shim_get_temp_exceeded(&tempSensor, &temp_exceeded) == OK) {

					if (temp_exceeded >= 0) {
						tempalarm.alarm_type.temperature_exceeded.temperature = temp_exceeded;
						postTemperatureStatus( &tempalarm, true);
					}
					else {
						SYS_DBG(ALL_FEATURES, SYS_MSG,"Temperature of HDD returned to normal.\n");
						events &= ~( TEMPERATURE_SENSOR_HDD) ;
						if(g_events) {
							g_events = 0;
						}
					}
				}
				else {
					continue;
				}
			}

			if( (events & TEMPERATURE_SENSORS_EVENT_CASE_TEMPERATURE_ALARM) || (g_events & TEMPERATURE_SENSORS_EVENT_CASE_TEMPERATURE_ALARM)) {
				tempalarm.device_type = HDI_TEST_POINT;
				tempSensor.sensor = TEMPERATURE_SENSOR_CASE;

				if(Shim_get_temp_exceeded(&tempSensor, &temp_exceeded) == OK) {

					if (temp_exceeded >= 0) {

						tempalarm.alarm_type.temperature_exceeded.temperature = temp_exceeded;
						postTemperatureStatus( &tempalarm, true);
					}
					else {
						SYS_DBG(ALL_FEATURES, SYS_MSG,"Temperature of Sensor case returning to normal temperature.\n");
						events &= ~( TEMPERATURE_SENSOR_CASE) ;
						if(g_events) {
							g_events = 0;
						}
					}
				}
				else {
					continue;
				}
			}

			if((events & TEMPERATURE_SENSOR_TUNER) || (g_events & TEMPERATURE_SENSOR_TUNER)) {
				tempalarm.device_type = HDI_RF_FRONT;
				tempSensor.sensor = TEMPERATURE_SENSOR_TUNER;

				if(Shim_get_temp_exceeded(&tempSensor, &temp_exceeded) == OK) {
					if (temp_exceeded >= 0) {
						tempalarm.alarm_type.temperature_exceeded.temperature = temp_exceeded;
						postTemperatureStatus( &tempalarm, true);
					}
					else {
						SYS_DBG(ALL_FEATURES, SYS_MSG,"Temperature returning to normal temperature.\n");
						events &= ~(TEMPERATURE_SENSOR_TUNER) ;
						if(g_events) {
							g_events = 0;
						}
					}
				}
				else {
					continue;
				}
			}

			if ((events == 0 )  && ( g_events == 0)) {
				SYS_DBG(ALL_FEATURES, SYS_MSG,"Resetting poll_time to -1\n");
				poll_time = -1;
			}
		}
	}
	SYS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT," ");
#endif
}
#endif
HDI_STATUS HDIDiagnosticsControl(HDI_ACTION action,
                HDI_DEVICE_TYPE device_type,
                DEVICE_NO device_no,
                DIAGNOSTIC_INFO *diag_info_p)
{


#ifndef SHIM_TEMPERATURE_SENSOR_DEVICE_SUPPORTED
    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," Action = %d, device_type=%d \n",action, device_type );
    SYS_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT,"Returning: Feature Not Supported");
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS retval = OK;
	int curr_temp;
    TemperatureSensor tempSensor;
	int device_index;
	int rv;
	SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," Action = %d, device_type=%d \n",action, device_type );

/* do parameter checking here */
    if(diag_info_p == NULL){
        SYS_DBG(ALL_FEATURES, SYS_ERR,"Exiting: Paramater Error: device_type=%d, action=%d\n", device_type, action);
        return PARAMETER_ERROR;
    }

	tempSensor.sensor = hdi2cdi_deviceType_conversion(device_type);

	if (tempSensor.sensor == -1){
        SYS_DBG(ALL_FEATURES, SYS_ERR,"Hardware Restriction: device_type=%d, action=%d\n", device_type, action);
        return HARDWARE_RESTRICTION;
	}

    if(!(f_tempSensors.caps & tempSensor.sensor)) {
        SYS_DBG(ALL_FEATURES, SYS_ERR,"Hardware Restriction: device_type=%d, action=%d\n", device_type, action);
        return HARDWARE_RESTRICTION;
	}

	device_index = getIndex(tempSensor.sensor);

    switch(action)
    {
        case HDI_GET_TEMPERATURE_THRESHOLD:
			diag_info_p->diagnostic_type.temperature_information_p->temperature = f_tempSensors.range[device_index].temperatureMax;
			SYS_DBG(ALL_FEATURES, SYS_MSG,"HDIDiagnosticsControl: HDI_GET_TEMPERATURE_THRESHOLD Sensor's Maximum Temperature threshold = %d\n", f_tempSensors.range[device_index].temperatureMax);
			break;
        case HDI_GET_TEMPERATURE:
            SYS_DBG(ALL_FEATURES, SYS_MSG,"HDIDiagnosticsControl: HDI_GET_TEMPERATURE\n");
            rv = SYSTEM_IOCTL(f_tempSensors.fd, TEMPERATURE_SENSORS_GET_TEMPERATURE, &tempSensor);
            if(rv == -1){
                SYS_DBG(ALL_FEATURES, SYS_ERR,"TEMPERATURE_SENSORS_GET_TEMPERATURE ioctl failed, errno = %d\n", errno);
                retval = NOT_OK;
            }
            else{
                diag_info_p->diagnostic_type.temperature_information_p->temperature = tempSensor.temperature;
                SYS_DBG(ALL_FEATURES, SYS_MSG,"HDIDiagnosticsControl: sensor.temperature = %u\n", tempSensor.temperature);
            }
            break;
        case HDI_SET_TEMPERATURE:

            rv = SYSTEM_IOCTL(f_tempSensors.fd, TEMPERATURE_SENSORS_GET_TEMPERATURE, &tempSensor);
            if(rv == -1){
                SYS_DBG(ALL_FEATURES, SYS_ERR,"TEMPERATURE_SENSORS_GET_TEMPERATURE ioctl failed, errno = %d\n", errno);
                retval = NOT_OK;
            }
            else
            {
                curr_temp = tempSensor.temperature;
                f_tempSensors.alarm_temperature[device_index] = diag_info_p->diagnostic_type.temperature_information_p->temperature;
                SYS_DBG(ALL_FEATURES, SYS_MSG,"HDIDiagnosticsControl: HDI_SET_TEMPERATURE Alaram temperature = %d\n", diag_info_p->diagnostic_type.temperature_information_p->temperature);
                tempSensor.temperature = diag_info_p->diagnostic_type.temperature_information_p->temperature;
                rv = SYSTEM_IOCTL(f_tempSensors.fd, TEMPERATURE_SENSORS_SET_TEMPERATURE_ALARM, &tempSensor);
                if(rv == -1){
                    SYS_DBG(ALL_FEATURES, SYS_ERR,"TEMPERATURE_SENSORS_SET_TEMPERATURE_ALARM ioctl failed, errno = %d\n", errno);
                    retval = NOT_OK;
                }

                if (curr_temp >= diag_info_p->diagnostic_type.temperature_information_p->temperature) {
                    g_events = 0;
                    switch(tempSensor.sensor)
                    {
                        case TEMPERATURE_SENSOR_CPU:
                            g_events = ( g_events | TEMPERATURE_SENSORS_EVENT_CPU_TEMPERATURE_ALARM);
                            break;
                        case TEMPERATURE_SENSOR_CASE:
                            g_events = ( g_events | TEMPERATURE_SENSORS_EVENT_CASE_TEMPERATURE_ALARM);
                            break;
                        case TEMPERATURE_SENSOR_HDD:
                            g_events = ( g_events | TEMPERATURE_SENSORS_EVENT_HDD_TEMPERATURE_ALARM);
                            break;
                        case TEMPERATURE_SENSOR_TUNER:
                            g_events = ( g_events | TEMPERATURE_SENSORS_EVENT_TUNER_TEMPERATURE_ALARM);
                            break;
                        default:
                            SYS_DBG(ALL_FEATURES, SYS_ERR,"Hardware Restriction: device_type=%d, action=%d\n", device_type, action);
                            return HARDWARE_RESTRICTION;
                    }
                    SYS_DBG(ALL_FEATURES, SYS_MSG," WARNING: ALARM TEMPARATUE ALREADY REACHED\n");
                    write(TempSensorWriteFifoFd, "a", 1);
                    retval = OK;
                }
            }
            break;
        case HDI_GET_CONFIGURATION:		/* Need some clarification */

            SYS_DBG(ALL_FEATURES, SYS_MSG,"HDIDiagnosticsControl: HDI_GET_CONFIGURATION\n");
            /* TODO: Retrieve test point info from CDI drivers */
            /*if((gSATFE.lnbDevice[device_no].lnb_caps.voltages | LNB_VOLTAGE_18V) &&
                (gSATFE.lnbDevice[device_no].lnb_caps.voltages | LNB_VOLTAGE_13V))
                diag_info_p->diagnostic_type.diagnostic_rf_front_end_p->polarisation = TRUE;
              if((gSATFE.lnbDevice[device_no].lnb_caps.tones | LNB_TONE_CONTINUOUS ) &&
                (gSATFE.lnbDevice[device_no].lnb_caps.tones | LNB_TONE_NONE))
                diag_info_p->diagnostic_type.diagnostic_rf_front_end_p->Lnb22KHz = TRUE;               */
#if 1
            diag_info_p->diagnostic_type.test_point_info_p->test_point_request = FALSE;
#else
            /* Debug - to force HDD format and clear NVRAM */
            diag_info_p->diagnostic_type.test_point_info_p->test_point_request = TRUE;
#endif
            break;
        default:
            SYS_DBG(ALL_FEATURES, SYS_ERR,"HDIDiagnosticsControl: default, action was %d\n", action);
            break;
    }
	SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT," retval=%d\n",retval);
	return retval;
#endif
}

#ifdef SHIM_TEMPERATURE_SENSOR_DEVICE_SUPPORTED

static int getIndex(uint32_t sensor){
       if( sensor == TEMPERATURE_SENSOR_CPU ) {
	    SYS_DBG(ALL_FEATURES,SYS_MSG,"TEMPERATURE_SENSOR_CPU\n");
       	return 0;
       }

       else if (sensor == TEMPERATURE_SENSOR_CASE) {
	   SYS_DBG(ALL_FEATURES,SYS_MSG,"TEMPERATURE_SENSOR_CASE\n");
       	return 1;
       }

       else if (sensor == TEMPERATURE_SENSOR_HDD) {
	   SYS_DBG(ALL_FEATURES,SYS_MSG,"TEMPERATURE_SENSOR_HDD\n");
       	return 2;
       }

       else if (sensor == TEMPERATURE_SENSOR_TUNER) {
	   SYS_DBG(ALL_FEATURES,SYS_MSG,"TEMPERATURE_SENSOR_TUNER\n");
       	return 3;
       }
       SYS_DBG(ALL_FEATURES, SYS_ERR,"getIndex received wrong sensor value\n");
       return NOT_OK;
}

static uint32_t hdi2cdi_deviceType_conversion(uint32_t deviceType){
	uint32_t cdiDeviceType;
	SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"  ");

	switch(deviceType){
		case HDI_HDD:
			cdiDeviceType = TEMPERATURE_SENSOR_HDD;
			break;
	    case HDI_CPU:
			cdiDeviceType = TEMPERATURE_SENSOR_CPU;
			break;
	    case HDI_RF_FRONT:
			cdiDeviceType = TEMPERATURE_SENSOR_TUNER;
			break;
	    case HDI_TEST_POINT:
			cdiDeviceType = TEMPERATURE_SENSOR_CASE;
			break;
    	default:
			cdiDeviceType = -1;
	}
	SYS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"  ");
	return cdiDeviceType;
}


ULONG Shim_get_temp_exceeded(TemperatureSensor *sensor, int *temp_exceeded){
   int retval=OK, temp_index;
	SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"  ");

   retval = SYSTEM_IOCTL(f_tempSensors.fd, TEMPERATURE_SENSORS_GET_TEMPERATURE, sensor);
   if(retval == -1){
     SYS_DBG(ALL_FEATURES, SYS_ERR,"TEMPERATURE_SENSORS_GET_TEMPERATURE ioctl failed, errno = %d\n", errno);
     return NOT_OK;
   }
   temp_index = getIndex(sensor->sensor);

    *temp_exceeded = (int)(sensor->temperature - f_tempSensors.alarm_temperature[temp_index]);

	SYS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT," retval=%d\n ",retval);
    return retval;
}


int postTemperatureStatus(  HDI_PL_DIAGNOSTIC_ALARM *p_Tempalarm, BOOLEAN repeatPost ){

    int retval;
	SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"  ");
    retval = OSQPostToCore(HDI_EV_DIAGNOSTIC_ALARM, p_Tempalarm, (USHORT)sizeof(HDI_PL_DIAGNOSTIC_ALARM));
    if( retval != OS_NO_ERR)    {
        SYS_DBG(ALL_FEATURES, SYS_ERR,"TemperatureSensorStatus:FAILED to post Temperature Exceeded Event to core\n");
    }
    else{
		if (repeatPost){
	        SYS_DBG(ALL_FEATURES, SYS_MSG,"Time out 500msec:TemperatureSensorStatus:SUCCESSFULLY posted Temperature Exceeded Event to core. Temp Exceeded : %lu\n",p_Tempalarm->alarm_type.temperature_exceeded.temperature);
        }
		else{
	        SYS_DBG(ALL_FEATURES, SYS_MSG,"TemperatureSensorStatus:SUCCESSFULLY posted Temperature Exceeded Event to core. Temp Exceeded : %lu\n",p_Tempalarm->alarm_type.temperature_exceeded.temperature);
    	}
    }
	SYS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT," retval=%d\n ",retval);
   return retval;

}

static int OpenFifo( char *filename,int *read_fd, int *write_fd){
	int  rv=-1;

	SYS_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"  ");

	rv = mkfifo((char *)filename, S_IRWXU);
	*read_fd = open((char*)filename, O_NONBLOCK|O_RDONLY);
	*write_fd = open((char*)filename, O_WRONLY);
	unlink((char*)filename);

	SYS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"  ");
	return (rv);
}

HDI_STATUS SHIMCloseTemperatureSensorDevice(void)
{

    HDI_STATUS usRetVal=OK;

    write(TempSensorWriteFifoFd, "x", 1);

    usRetVal = close(f_tempSensors.fd);
    if(usRetVal != 0)
    {
        SYS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close Temperature Sensor Device");
		usRetVal = NOT_OK;

    }
    else
    {
        f_tempSensors.fd = -1;
		SYS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED Reset Temperature Sensor Device Successfully");
    }

    return usRetVal;
}
#endif
#endif //SHIM_TEMPERATURE_SENSOR_CAPABILITY_VERSION_SUPPORT
