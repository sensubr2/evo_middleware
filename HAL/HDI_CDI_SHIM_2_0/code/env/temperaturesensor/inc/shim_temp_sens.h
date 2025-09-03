/*****************************************************************************
 *  Copyright (c) 2008  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_temp_sens.h
 *  Author               :  
 *  Originated          :  22/04/2010
 *
 *  Description         :  Implementation of Thermal Shutdown Feature
 *
 *  CQs Fixed:
 *  603604 - Thermal shutdown feature implementation
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                       $$Date:           $
  *******************************************************************************/
/* CQ ULive00603604  - Thermal shutdown feature implementation  */
#ifdef SHIM_TEMPERATURE_SENSOR_DEVICE_SUPPORTED

#define NUM_TEMP_SENSORS 4

typedef struct TEMP_SENSORS
{
    int                     fd;
    uint32_t                caps;
    TemperatureSensorRange range[NUM_TEMP_SENSORS];
	int alarm_temperature[NUM_TEMP_SENSORS];
} TEMP_SENSORS_t;

#ifdef SHIM_TEMPERATURE_SENSOR_CAPABILITY_VERSION_SUPPORT
typedef struct TEMP_SENSORS_EX_
{
    int                            fd;
    union
    {
         TemperatureSensorsCapsV0   v0_capability;
         TemperatureSensorsCapsV1   v1_capability;
     }capability;
    union
    {
         TemperatureSensorRange      v0_temperature_range[NUM_TEMP_SENSORS];
         TemperatureSensorRangeEx    v1_temperature_range[NUM_TEMP_SENSORS];
     }range;

    int                        alarm_temperature[NUM_TEMP_SENSORS];
} TEMP_SENSORS_EX_t;
#endif

/**********************/
/*  GLOBAL VARIABLES  */
/**********************/


extern OS_EVENT* driver_sync_sem;

/*************************/
/*  FUNCTION PROTOTYPES  */
/*************************/


HDI_STATUS H2C_OpenSetupTempSens(void);

ULONG Shim_get_temp_exceeded(TemperatureSensor*, int*);
void SHIMMonitortemperatureTask(void *);

int postTemperatureStatus(HDI_PL_DIAGNOSTIC_ALARM*,BOOLEAN);

#ifdef SHIM_TEMPERATURE_SENSOR_CAPABILITY_VERSION_SUPPORT
void shim_print_current_temperature_values(void);
#endif

#endif
