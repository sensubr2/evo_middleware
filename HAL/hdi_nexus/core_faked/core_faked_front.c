
//#include <common.h>
#include <ucos.h>

/* header files at settop */
#include "bstd.h"
#include "bkni.h"

#include "hditype.h"
#include "hdifront.h"

DEVICE_NO g_satellite_front_end ;
DEVICE_NO g_cable_front_end ;
DEVICE_NO g_terrestrial_front_end ;

HDI_STATUS CORESetRfFrontEndsXt (
		DEVICE_NO satellite_front_end,
		DEVICE_NO cable_front_end,
		DEVICE_NO terrestrial_front_end,
		DEVICE_NO reserved_1,
		DEVICE_NO reserved_2)
{
    g_satellite_front_end = satellite_front_end ;
    g_cable_front_end = cable_front_end ;
    g_terrestrial_front_end = terrestrial_front_end ;

    return OK;
}

HDI_STATUS CORESetLnbSupportedModes (
		BOOLEAN voltage,
		BOOLEAN current,
		BOOLEAN pulse)
{
	return FEATURE_NOT_IMPLEMENTED;
}

HDI_STATUS CORESetSatRfRange (
		ULONG min_frequency,
		ULONG max_frequency)
{
	return FEATURE_NOT_IMPLEMENTED;
}

