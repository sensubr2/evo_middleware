#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"

/* project include files */
#include "xtv_stubs.h"
#include "xtvser_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
#include "x37_xdevman.h"

XSTATUS XDEVMAN_GetConnectedDevices(XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
									XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices , 
									XUSHORT* pReturnedDevicesNum )
{
	return X_OK;
}