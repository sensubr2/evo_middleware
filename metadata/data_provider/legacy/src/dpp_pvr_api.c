/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS/CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Data Provider PPS Query
*  Task/Module Name     : DP PPS query
*  File Name                  : dpp_pvr_api.c
*  Author                      : Sourav Dutta
*  Originated                 : 1-Feb-2016
*
*  Description               : This file provides the interfaces required by the
*                                    clients to interact with the data provider for content info
*
******************************************************************************/
/* CMCF Includes */
#include "system_common.h"

/*VWS include*/
#include "vws_json.h"

#include "threadpool_api.h"

/* Inter module includes */
#include "dp_log.h"
#include "dp_cfg.h"
#include "dpa_json.h"
#include "dp_api.h"
#include "dpa_json_pps_internal.h"
#include "dpa_json_pps.h"
#include "dpp_pvr_api.h"

/*PCDB include*/
#include "pcdbif.h"
#include "pcdbif_ext.h"
#include "xtvtypes.h"

SYSTEM_STATUS DPPPVR_API_GetLocatedProgramInfo(DP_PVR_CATALOG_ITEM_DETAILS *catalog_item, ULONG prog_id)
{
    SYSTEM_STATUS       status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("DPPPVR_API_GetLocatedProgramInfo");
    DP_LOG_FN_ENTRY();

    status = DP_PPS_GetLocatedProgramInfo((XPROGRAM_ID) prog_id, catalog_item);

    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DPPPVR_API_GetPlannerInfoFromProgramID(ULONG program_id, DP_PVR_PLANNER_PROPS_VALUES *planner_info)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPPVR_API_UpdateShowID(DP_PVR_DB_TYPE dpp_table_type, ULONG program_id, uint8_t* show_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPPVR_API_InsertIntoDeletedTable(DP_PVR_DB_TYPE delete_table_type, void *delete_table_prop)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPPVR_API_GetProgramIDFromShowID( UBYTE *show_id, USHORT rec_status_min_value, USHORT rec_status_max_value, ULONG *program_id)
{
    return DP_API_STATUS_OK;
}

