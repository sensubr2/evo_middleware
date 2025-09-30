/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Event
*  File Name            : gridquery.h
*  Author               : Devendhiran S
*  Originated           : 23-Mar-2015
*
*  Description          : Interfaces to the EMD Module
*                         to provide GRID db interfaces.
*
******************************************************************************/
#ifndef _GRID_QUERY_H_
#define _GRID_QUERY_H_

void GRIDQUERY_InitGridPrepareStatements(void);

ULONG GRIDQUERY_GetMaxGRIDService(void);

void GRIDQUERY_GetCachedDBInfo(sqlite3      **db_handle,
                               sqlite3_stmt **insert_stmt,
                               sqlite3_stmt **retrieval_stmt);

void GRIDQUERY_BindServiceValues(
                        GLOBAL_SEARCH_FILTER    *gs_filter,
                        sqlite3_stmt            *stmt,
                        BOOLEAN                 bind_only_od_services,
                        USHORT                  *bind_index,
                        USHORT                  *num_services_binded);

STATUS GRIDQUERY_GetMaxDurationCheckStatement(
                ULONG           no_of_service,
                ULONG           start_time,
                ULONG           end_time,
                sqlite3_stmt    **sql_stmt,
                ULONG           *no_of_db_queried);

STATUS GRIDQUERY_GetInsertFromEventDbStatement(
                ULONG           no_of_service,
                ULONG           start_time,
                ULONG           end_time,
                sqlite3_stmt    **sql_stmt,
                ULONG           *no_of_db_queried);
#endif /* _GRID_QUERY_H_ */

