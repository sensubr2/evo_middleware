/* Std includes */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>

/* cmcf includes */
#include "diag_log.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"

#include "locator.h"
#include "pvr_log.h"

/* Service includes */
#include "dbengine_api.h"
#include "db_client_api.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "dp_db_planner.h"

SYSTEM_STATUS PVR_PostEventToPVRTask( uint32_t event, const void *payload,
    uint32_t payload_length)
{
    if (EMD_PLANNER_EVENT_VOD_POSTER_DLD_WRITE == event)
        PVR_VOD_HandlePosterData(payload, payload_length);
    else if (EMD_PLANNER_EVENT_VOD_POSTER_DLD_COMPLETE == event)
        PVR_VOD_HandlePosterDldComplete(payload, payload_length);
    else if (EMD_PLANNER_EVENT_CONNECTIVITY_STATUS == event)
        PVR_VOD_HandleConnectivityStatusNotification(payload, payload_length);

    return (DP_API_STATUS_OK);
}

SYSTEM_STATUS PVR_StorePosterToHDD(uint32_t prog_id, char* poster_url, char *poster_file_buffer, uint32_t poster_size)
{
    return (SYSTEM_STATUS_OK);
}
