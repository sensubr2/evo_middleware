#ifndef __DB_MOCK_PPS_H__
#define __DB_MOCK_PPS_H__

#include "pcdbif.h"
#include "xtvtypes.h"
#include "dpa_json_pps_internal.h"
#include "dpa_json_pps.h"
#include "dpp_pvr_api.h"

#define NUM_CATALOG_ITEMS               (3U)
#define REC_CATALOG_PROG_ID             (0U) /*recorded prog*/
#define PDL_CATALOG_PROG_ID             (1U) /*PDL prog*/
#define REMINDER_CATALOG_PROG_ID        (2U) /*reminder prog*/

typedef struct
{
    XULONG      booking_type;
    UBYTE       title[DP_PVR_CATALOG_OBJ_MAX_LENGTH];
    XULONG      start_time;
    XULONG      duration;
    XBOOL       keep;
    UBYTE       locator[DP_PVR_CATALOG_OBJ_MAX_LENGTH];
    XBOOL       playable;
}PPS_PCDB_CATALOG_PROP;


#endif /* __DB_MOCK_PPS_H__ */

