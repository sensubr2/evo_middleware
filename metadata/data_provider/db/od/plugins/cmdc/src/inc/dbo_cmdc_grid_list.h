/*******************************************************************************
 *           Copyright (c) 2014       : CISCO Systems                          *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in CISCO Systems.                  *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_cmdc_search.c
 *  \brief CMDC Plugin which handles GRID request's response.
 *
 *  Responsible for parsing GRID request's response received from CMDC-C,
 *  and inserting the data to grid table.
 *
 *  \author Nagarjuna Emani
 *  \see dbo_cmdc_grid_list.h, dbo_cmdc_db.h
 *
 */
#ifndef _DBO_CMDC_GRID_LIST_H
#define _DBO_CMDC_GRID_LIST_H

extern SYSTEM_STATUS DBO_CMDC_ProcessGridListResponse(
                                    DBO_CMDC_REQ_RESPONSE_INFO  *cmdc_resp_info,
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info
                                );
#endif  /* _DBO_CMDC_GRID_LIST_H */

