/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : DP
*  File Name           : dpa_json_ref_grid.h
*  Author              :
*  Originated          :
*
*  Description         : This file provides the interfaces required
*                        to the grid request
*
******************************************************************************/

#ifndef _DPA_JSON_REF_GRID_H
#define _DPA_JSON_REF_GRID_H

/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

SYSTEM_STATUS DPA_JSON_REF_GetGRIDContent(DPA_JSON_REQUEST_PARAMS *request_params);

SYSTEM_STATUS DPA_JSON_REF_GetChannelScheduleInfo(REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                                               REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                                               sqlite3_stmt *prepared_stmt,VWS_JSON_Context_t *json_resp);

#endif /* _DPA_JSON_REF_GRID_H */