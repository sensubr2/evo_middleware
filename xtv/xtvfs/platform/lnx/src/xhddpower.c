#include "xtvdisk.h"
#include "xtvtypes.h"
#include "xtvhd.h"
#include "powerstate.h"
#include "xtvfs.h"
#include "xtvhd_linux.h" 
#include "xtvfs_xdebug.h"

XDEBUG_DEFINE_FILE("xhddpower.c",XFS)

static XTV_POWER_STATE s_PowerState[MAX_NUM_DISKS]; /* init is done by InitDiskPowerState on XTVFS_Bind after opening the device */
static XHDD_LOW_POWER_STATE_CHANGED s_Callback = 0;
static int s_IsInitialized[MAX_NUM_DISKS] = {0}; 


/* power state functions */
static void XHddLowInitPowerState(int diskno)
{
	if(!s_IsInitialized[diskno]){
		s_PowerState[diskno] = E_XTV_POWER_STATE_ON;
		s_IsInitialized[diskno] = 1;
	}
}


/* change power state */
XSTATUS XHddLowSetPowerState(int driveno, XTV_POWER_STATE powerState)
{
	XSTATUS res;
	int		diskno = 0;
	XTV_POWER_STATE old_power_state;
	XDEBUG_DEFINE_FUNC(XHddLowSetPowerState); 

	XDBG_Printf("XHddLowSetPowerState: (driveno = %d, powerState = 0x%x), \n",
				driveno, powerState);
	res = Driveno2Diskno(driveno, &diskno);
	XERR_GO(res == X_OK);

	XHddLowInitPowerState(diskno);
	if (s_PowerState[diskno] == powerState) {
		return  X_OK;
	}
	old_power_state = s_PowerState[diskno]; 
	/* we update s_PowerState before the operation so if we change power state to ON,
	    the read operation won't fail on XtvHDPowerReady check in XtvhdLinux_LowIO */
	s_PowerState[diskno] = powerState; 
	
	res = XHddLnxChangePowerState(driveno, powerState);
	if(!res) {
		if(s_Callback) {
            s_Callback(driveno, s_PowerState[diskno]);
		}
	}else{
		s_PowerState[diskno] = old_power_state;
	}
XDEBUG_EXIT_POINT
	return  res;
}
/* power state query */
XSTATUS XHddLowGetPowerState(int driveno, XTV_POWER_STATE *powerState)
{
	int 	diskno = 0;
	XSTATUS res;
	XDEBUG_DEFINE_FUNC(XHddLowGetPowerState); 

	res = Driveno2Diskno(driveno, &diskno);
	XERR_GO(res == X_OK);
	XHddLowInitPowerState(diskno);
	*powerState = s_PowerState[diskno];
	XDBG_Printf("XHddLowGetPowerState: (driveno = %d, *powerState = 0x%x), \n", 
		driveno, *powerState);
XDEBUG_EXIT_POINT
		return	res;
}
/* ask HDD driver to call callback on every power state change */
XSTATUS XHddLowAttachPowerObserver(XHDD_LOW_POWER_STATE_CHANGED callback)
{
	XDBG_Printf("XHddLowAttachPowerObserver \n");
	s_Callback = callback;
	return 0;
}
				/* ask HDD driver which power state it supports */
XSTATUS XHddLowGetAvailablePowerStates(
			int			driveno,
			int*		powerState		/* out, ORed supported power states */
			)
{
	
	*powerState = E_XTV_POWER_STATE_ON | E_XTV_POWER_STATE_OFF| E_XTV_POWER_STATE_SLEEP;
	XDBG_Printf("XHddLowGetAvailablePowerStates: (driveno = %d, powerState = 0x%x), \n",
			driveno, *powerState);
	return 0;
}

int XHddLowPowerReady(int driveno, XTV_POWER_STATE powerState)
{
	return (powerState == E_XTV_POWER_STATE_ON);
}

int XtvHDPowerReady(int driveno)
{
	int 	diskno = 0;
	XSTATUS res;
	XDEBUG_DEFINE_FUNC(XtvHDPowerReady); 

	res = Driveno2Diskno(driveno, &diskno);
	XERR_GO(res == X_OK);
	XHddLowInitPowerState(diskno);
	res = XHddLowPowerReady(driveno, s_PowerState[diskno]);
XDEBUG_EXIT_POINT
	return	res;
}

