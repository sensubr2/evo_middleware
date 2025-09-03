/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdidrive.h
*  Author              : 
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   BERRYW  $$Date:   Apr 30 2001 10:57:40  $
*
******************************************************************************/

#ifndef _HDIDRIVE_H
#define _HDIDRIVE_H

/*wakeup sources*/
#define WAKE_UP_SOURCE_POWER_ON     0x00000001
#define WAKE_UP_SOURCE_IR           0x00000002
#define WAKE_UP_SOURCE_FP           0x00000004
#define WAKE_UP_SOURCE_ALARM        0x00000008

#define POWER_DEV_NO_WAKEUP_ALARM   0
#define POWER_DEVICE_CONFIG_ALARM   0x00000001

/* defined in type.h  as these parameters are used by Application 
typedef enum operating_modes
{
    NORMAL_MODE    = 0,
    STANDBY_MODE   = 1,
    SHUTDOWN_MODE  = 2
} OPERATING_MODES;
*/

typedef struct power_device_config
{
    ULONG parameter_mask;
    ULONG alarm_duration;
    ULONG reserved[15];   
}POWER_DEVICE_CONFIG;


extern HDI_STATUS CORESetDriverInfo (const USHORT num_args, const UBYTE *version_str, ...);
extern HDI_STATUS COREActivateProductionTest (void);

extern HDI_STATUS HDIInit (ULONG *self_test_result_p);
extern HDI_STATUS HDISetOperatingMode (OPERATING_MODES mode);
extern HDI_STATUS HDIGetWakeupSource(ULONG  *wake_up_source_p);
extern HDI_STATUS HDIConfigurePowerDevice (POWER_DEVICE_CONFIG *configuration_p);

#endif /* #ifndef _HDIDRIVE_H */

