#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"

#include "locator.h"
#include "memcfg.h"
#include "psclite_nvram.h"

#include "storage_api.h"
#include "client_cfg.h"

STATUS STORAGE_API_GetXtvGeneralSettings(NVRAM_XTV_GENERAL_SETTINGS *nvramData)
{
    nvramData->disk_event_deletion_mode = E_XDEL_MODE_MANUAL;
    return (OK);
}

STATUS STORAGE_API_GetGeneralSettings(NVRAM_GENERAL_SETTINGS * nvram_data)
{
    return (OK);
}
