/*CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream*/
/*CQ=>ULive01265647 - SHIM Power management via power helper support v2.73*/
/*CQ=>ULive01283782 - SHIM 2.0 changes to support Power Management Feature - v2.94, v2.96_CI_224 */
/*CQ=>ULive02380547 - CLONE of 1747241: [SHIM]Power management Passive standby suspend support*/

#ifndef _SHIM_POWER_H
#define _SHIM_POWER_H

/* Std Lib Headers */
#include <stdio.h> 
#include <stdarg.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stropts.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <poll.h>
#include <time.h>


/*cdi*/
#include "power.h"
#include "swconfig.h"
#include "shim_debug.h"

/*hdi*/
#include "ucos.h"
#include "type.h"

#include "hditype.h"
#include "hdisys.h"
#include "hdidrive.h"

#include "hdidebug.h"
#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
#include "nds/xpower.h"
#endif /* SHIM_CONFIG_POWER_HELPER_SUPPORT */

#ifdef SHIM_CONFIG_POWER_MANAGEMENT_SUPPORT
#include "power_mgr_interface.h"
#endif


#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
/* priority of the threads to be used by the power helper */
#define POWER_HELPER_DEVICE_PRIORITY 14

#define SHIM_POWER_MAX_NO_OF_POWER_STATES	4

#define SHIM_POWER_WAKE_UP_CAUSES	(XPOWER_WAKE_UP_CAUSE_POWER_ON | XPOWER_WAKE_UP_CAUSE_REMOTE | XPOWER_WAKE_UP_CAUSE_FRONTPANEL | XPOWER_WAKE_UP_CAUSE_TIMER |XPOWER_WAKE_UP_CAUSE_WATCHDOG | XPOWER_WAKE_UP_CAUSE_AUTH_FAILURE |XPOWER_WAKE_UP_CAUSE_CLIENT_RESET | XPOWER_WAKE_UP_CAUSE_WAKE_ON_LAN | XPOWER_WAKE_UP_CAUSE_WAKE_ON_MOCA | XPOWER_WAKE_UP_CAUSE_DRIVER_INTERNAL )

#endif /* SHIM_CONFIG_POWER_HELPER_SUPPORT */


#define POWER_DEVICE_CAPS_V1 1

#if defined (SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT)
#ifndef SHIM_CONFIG_POWER_HELPER_SUPPORT
#define POWER_DEV_PATH "/dev/nds/power"
#define MAX_POWER_DEVICES 1

#define POWER_DEV_NO 0

#define POWER_INDEFINTE_TIMEOUT 0
#define  POWER_INVALID_FD -1

#define POWER_ALARM_DISABLE 0
#define POWER_ALARM_ENABLE 1

#define POWER_MAX_DEV_LENGTH 20


#define POWER_DEVICE_CONFIG_ALARM 0x00000001

typedef struct shim_power_device
{
     OS_EVENT            *power_sem;	
    int                         fd;         /* power file descriptor */
    char                      name[POWER_MAX_DEV_LENGTH];
    PowerCapsEx     	    caps;       /* power device capabilities */
    uint32_t                    alarmDuration;   


}SHIM_POWER_DEVICE;

/*typedef struct power_device_config
{
	ULONG  parameter_mask;
ULONG  alarm_duration;
ULONG  reserved[15];   
}POWER_DEVICE_CONFIG;*/




extern HDI_STATUS SHIMGetNumOfPowerDevices(DEVICE_NO *num_devices_p);
extern HDI_STATUS SHIMGetPowerDeviceCapability(DEVICE_NO deviceNo,
                                   HDI_DEVICE_CAPABILITY *capability_p);
extern HDI_STATUS SHIMSetStandbyMode(DEVICE_NO deviceNo,int standby_mode);

#endif/*!SHIM_CONFIG_POWER_HELPER_SUPPORT*/
#endif /*SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT*/



#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
typedef enum tagSHIMPowerManagerStates
{
	SHIM_POWER_MANAGER_INITIALIZED = 0x0, /*Power helper is initialized*/
	SHIM_POWER_MANAGER_TERMINATED /*power helper is terminated*/
		
}SHIM_POWER_MANAGER_STATE;

typedef struct tagSHIMControllableDevicesInfo
{
	uint32_t power_state;/*power state of the external devices*/
	uint32_t devices; /*external devices which is applicable for controlling via power helper*/
	
}SHIM_POWER_CONTROLLABLE_DEVICES;

typedef struct tagSHIMPowerManager
{
	SHIM_POWER_MANAGER_STATE power_manager_state; /*State of the power helper*/
	XPowerCapabilities 		      power_capabilities; /*Capabilities of the power helper*/
	SHIM_POWER_CONTROLLABLE_DEVICES power_contr_devices[SHIM_POWER_MAX_NO_OF_POWER_STATES]; /*External devices which are controllable via helper*/
	OS_EVENT *psemp_powercontrol; /*sempahore to sync the power helper access*/
	
}SHIM_POWER_MANAGER;



#endif /* SHIM_CONFIG_POWER_HELPER_SUPPORT */


#ifdef SHIM_CONFIG_POWER_MANAGEMENT_SUPPORT

POWER_MGR_RET_STATUS SHIMHandleCDIDevices(POWER_STATES power_states, POWER_MGR_CLIENT_ID client_id);

POWER_MGR_RET_STATUS SHIMCLOSECDIDevices(POWER_STATES power_states, POWER_MGR_CLIENT_ID client_id);

#endif

#endif

