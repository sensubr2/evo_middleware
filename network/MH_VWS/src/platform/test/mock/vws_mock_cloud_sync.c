#include "vws_mock_internal.h"

#include "apihdtv.h"
#include "apidlddg.h"

#include "ucos.h"
#include "vws_test_util.h"

#ifdef ENABLE_CLOUD_SYNC_SEK_UPDATE
#include "dp_db_service.h"
#include "sek_update.h"
#endif

/******************************************************************************
*  Function Name : SEK_UPDATE_TriggerServiceListUpdate
******************************************************************************/
SYSTEM_STATUS SEK_UPDATE_TriggerServiceListUpdate(CLSYNC_SERVICE_LIST_UPDATE_PARAMS svc_list_update_params)
{
    return SYSTEM_STATUS_OK;
}

