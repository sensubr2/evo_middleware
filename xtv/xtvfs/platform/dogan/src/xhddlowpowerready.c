#include "xtvtypes.h"
#include "xtvhd.h"
#include "powerstate.h"

int XtvPowerReady( XTV_POWER_STATE powerState);

int XHddLowPowerReady(int driveno, XTV_POWER_STATE powerState)
{
	return XtvPowerReady(powerState);
}

