/****************************************************
 *  vws_mock_qlite.c
 *  Created on: 12-Aug-2014 3:22:54 PM
 *  Implementation of the sqlite apis mock
 *  Original author: selvakumarv
 ****************************************************/

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>

#include "type.h"
#include "xtvtypes.h"
#include "device.h"
#include "apitype.h"
#include "apigui.h"
#include "apievent.h"
#include "apisvm.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "vwss_sp_common.h"
#include "vwss_sp.h"
#include "vwss_sp_middleware_api.h"
#include "vwss_sp_ref_devices.h"
#include "vwss_sp_ref_user_profiles.h"

SYSTEM_STATUS SP_RegisterTMSPingStatusHandler(SPPingTMSStatusCallback handler)
{
    return (SYSTEM_STATUS_OK);
}
void VWSS_Ref_Devices_RegisterTMSSettingsChangedCB (DeviceSettingsChangeTMSCallback callback)
{
    return;
}
void VWSS_SP_Ref_User_Profile_RegisterTMSSettingsChangedCB(UserProfileSettingsChangeTMSCallback callback)
{
    return;
}