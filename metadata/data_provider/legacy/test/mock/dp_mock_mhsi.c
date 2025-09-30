/* ANSI Includes */
#include <stdio.h>
#include <time.h>

/* System Includes */
#include "type.h"
#include "apitype.h"
#include "apirtc.h"

/* CMCF Includes */
#include "system_common.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "systemutil_json.h"

/* VWS Includes */
#include "vws_json.h"
#include "vwss_sp_util.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* SDBM Includes */
#include "device.h"
#include "xtvtypes.h"
#include "locator.h"
#include "apisienq.h"
#include "apisvm.h"
#include "sdbm.h"
#include "sdbm_util.h"
#include "sdbm_batdb.h"

/* DP Includes */
#include "dp_api.h"
#include "dp_log.h"
#include "dp_cfg.h"
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"

/* MH.SI Includes */
#include "apimhsi_event.h"

UBYTE* VWS_UTIL_UnescapeString(UBYTE *url, USHORT *length)
{
    USHORT src_idx = 0;
    USHORT dest_idx = 0;
    ULONG hex = 0;
    UBYTE in = 0;

    while (src_idx < *length)
    {
        in = (uint8_t)url[src_idx];

        /* this is for two hexadecimal digits following a '%' */
        if (('%' == in) &&
            ((src_idx+2) < *length) &&
                IS_HEX(url[src_idx+1]) && IS_HEX(url[src_idx+2]))
        {
            UBYTE hexstr[3];

            hexstr[0] = (uint8_t)url[src_idx+1];
            hexstr[1] = (uint8_t)url[src_idx+2];
            hexstr[2] = 0;

            hex = (uint32_t)strtol((UBYTE *)hexstr, NULL, 16);

            in = (uint8_t)hex; /* this long is never bigger than 255 anyway */
            src_idx += 2;
        }

        url[dest_idx++] = in;
        src_idx++;
    }
    *length = dest_idx;
    url[dest_idx] = 0; /* terminate it */

    return url;
}

MHSI_API_STATUS MHSI_API_GetEventInformation(
                        const MHSI_API_EVENT_INPUT_CRITERIA* input_criteria,
                        MHSI_API_EVENT_OUTPUT* output_event)
{
    DP_DECLARE_FUNCTION("MHSI_API_GetEventInformation");
    DP_LOG_FN_ENTRY();

    output_event->num_of_results = 0U;

    DP_LOG_FN_EXIT(MHSI_API_STATUS_NO_SCHEDULE_INFORMATION);
    return MHSI_API_STATUS_NO_SCHEDULE_INFORMATION;
}

MHSI_API_STATUS MHSI_API_GetGroupInformation(
                        const MHSI_API_GROUP_INPUT_CRITERIA* input_criteria,
                        MHSI_API_GROUP_OUTPUT* output)
{
    DP_DECLARE_FUNCTION("MHSI_API_GetEventInformation");
    DP_LOG_FN_ENTRY();

    output->num_of_results = 0U;

    DP_LOG_FN_EXIT(MHSI_API_STATUS_NO_SCHEDULE_INFORMATION);
    return MHSI_API_STATUS_NO_SCHEDULE_INFORMATION;
}

