#include "xtvtypes.h"
#include "xtvhd.h"
#include "powerstate.h"
#include "xtvfsconf.h"
#include "xtvdisk.h"
#include "xtvfs_xdebug.h"

static XTV_POWER_STATE s_PowerState[MAX_NUM_DISKS];
static XHDD_LOW_POWER_STATE_CHANGED s_Callback = 0;
/* power state functions */
				/* change power state */
XSTATUS XHddLowSetPowerState(int driveno, XTV_POWER_STATE powerState)
{
	int diskno = 0;
	XSTATUS res = XSTATUS_OK;
	XTV_POWER_STATE power_state;
	
	res = Driveno2Diskno(driveno, &diskno);
	if (res != X_OK){
		return res;
	}

	power_state = s_PowerState[diskno];
	s_PowerState[diskno] = powerState;
	
	if(s_Callback && (power_state != powerState))
		s_Callback(driveno, s_PowerState[diskno]);

	return res;
}
				/* power state query */
XSTATUS XHddLowGetPowerState(int driveno, XTV_POWER_STATE *powerState)
{
	int 	diskno = 0;
	XSTATUS res = XSTATUS_OK;	

	res = Driveno2Diskno(driveno, &diskno);
	if (res != X_OK){
		return res;
	}

	*powerState = s_PowerState[diskno];

	return res;
}
				/* ask HDD driver to call callback on every power state change */ 
XSTATUS XHddLowAttachPowerObserver(XHDD_LOW_POWER_STATE_CHANGED callback)
{

	s_Callback = callback;
	return 0;
}
				/* ask HDD driver which power state it supports */ 
XSTATUS XHddLowGetAvailablePowerStates(
			int	diskno, 
			int 	*powerState		/* out, ORed supported power states */
			)
{
	*powerState = E_XTV_POWER_STATE_ON | E_XTV_POWER_STATE_OFF;
	return 0;
}

int XHddLowPowerReady(int driveno, XTV_POWER_STATE powerState)
{
	return (powerState == E_XTV_POWER_STATE_ON); 
}

int XtvHDPowerReady(int driveno)
{
	int diskno = 0;
	XSTATUS res;

	res = Driveno2Diskno(driveno, &diskno);
	if (res != X_OK){
		return 0;
	}
	
	return XHddLowPowerReady(driveno, s_PowerState[diskno]); 
}
