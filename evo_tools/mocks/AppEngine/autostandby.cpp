/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * autostandby.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 01-07-2025
 *
 * @brief C-to-C++ wrapper file for GTest L1 Test cases for autostandby.c.
 *        Each wrapper forwards a C function call to the singleton
 *        AppEngine_autostandbyMock instance through GetInstance<>.
 *        Only functions NOT already wrapped in periodicreboot.cpp,
 *        commercialicon.cpp, or csprofile.cpp are included here.
 */

#include "autostandbyMock.h"

/* All definitions wrapped in extern "C" to guarantee C linkage, preventing
 * C++ name mangling from breaking resolution by the C translation units. */
extern "C" {

/* -------------------------------------------------------------------------
 * PMM wrappers
 * ------------------------------------------------------------------------- */

STATUS Client_AutoStandRebootConfig(AUTO_STANDBY_REBOOT_CONFIG *standby_config_info)
{
    return (GetInstance<AppEngine_autostandbyMock>().Client_AutoStandRebootConfig(standby_config_info));
}

/* -------------------------------------------------------------------------
 * Storage wrappers
 * ------------------------------------------------------------------------- */

STATUS ENGAPIStorageGetAutoStandbyControl(PERSISTENT_AUTO_STANDBY_CONTROL *auto_standby_control)
{
    return (GetInstance<AppEngine_autostandbyMock>().ENGAPIStorageGetAutoStandbyControl(auto_standby_control));
}

STATUS ENGAPIStorageSetAutoStandbyControl(PERSISTENT_AUTO_STANDBY_CONTROL *auto_standby_control)
{
    return (GetInstance<AppEngine_autostandbyMock>().ENGAPIStorageSetAutoStandbyControl(auto_standby_control));
}

BOOLEAN APPBASE_IsValidTime(USHORT hours)
{
    return (GetInstance<AppEngine_autostandbyMock>().APPBASE_IsValidTime(hours));
}

/* -------------------------------------------------------------------------
 * Client config wrappers
 * ------------------------------------------------------------------------- */

STATUS CLIENT_getActionDelayDuration(CLIENT_ID_FOR_RANDOM_DELAY client_id, uint32_t *delay_duration)
{
    return (GetInstance<AppEngine_autostandbyMock>().CLIENT_getActionDelayDuration(client_id, delay_duration));
}

ULONG CLIENT_GetSoftwareDownloadStandbyWaitTime(void)
{
    return (GetInstance<AppEngine_autostandbyMock>().CLIENT_GetSoftwareDownloadStandbyWaitTime());
}

/* -------------------------------------------------------------------------
 * System wrappers
 * ------------------------------------------------------------------------- */

STATUS ENGAPISystemGetClientRandomizedDelayDuration(CLIENT_ID_FOR_RANDOM_DELAY client_id, uint32_t *delay)
{
    return (GetInstance<AppEngine_autostandbyMock>().ENGAPISystemGetClientRandomizedDelayDuration(client_id, delay));
}

/* -------------------------------------------------------------------------
 * Core config wrapper (MOCK_METHOD declared in AppEngine_periodicRebootMock)
 * ------------------------------------------------------------------------- */

STATUS APISetCoreConfigParam(CORE_CONFIG_PARAM param, TAG config_data)
{
    return (GetInstance<AppEngine_periodicRebootMock>().APISetCoreConfigParam(param, config_data));
}

/* -------------------------------------------------------------------------
 * RTC wrapper
 * ------------------------------------------------------------------------- */

STATUS APIGetLocalNdsCurrentTime(NDS_TIME *current_time)
{
    return (GetInstance<AppEngine_autostandbyMock>().APIGetLocalNdsCurrentTime(current_time));
}

} /* extern "C" */
