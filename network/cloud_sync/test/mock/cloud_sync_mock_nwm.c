#include <stdbool.h>
#include <math.h>
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#include "type.h"
#include "apitype.h"
#include "apirtc.h"
#include "system_common.h"
#include "systemconfig.h"
#include "systemitc_api.h"

#include "systemalarm.h"
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "nwm.h"

static VWSNWMConnectionStatusCallback f_conn_status_callback = NULL;

SYSTEM_STATUS VWS_NWM_RegisterConnectionStatusHandler(VWSNWMConnectionStatusCallback handler)
{
   f_conn_status_callback = handler;
   return (SYSTEM_STATUS_OK);
}

void VWS_NWM_NotifyConnectionStatus(VWS_NWM_CONN_STATUS conn_status)
{
   f_conn_status_callback(conn_status, NULL);
}
