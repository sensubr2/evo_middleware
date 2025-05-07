/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MH Core
*  Task/Module Name    :  Service data base
*  File Name           :  svc_db.c
*  Author              :  Baskar.A
*  Originated          :  10/03/12
*
*  Description         :  This is multi instance data base, hence each client should
*                         create their own database using this common data base model
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>

/*General  Include */
#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "ts_db.h"
#include "ts_clnt_db.h"
#include "apixdbg.h"
#include "coredbg.h"

#undef SDT_DB_DBG
#define SDT_DB_DBG(X)  /*CORE_DBG(X)*/

void TsClntDbInit(TS_CLNT_DB *self)
{
    memset(&(self->ts_clnt_data_list[0]), 0x00, (self->ts_clnt_data_list_cnt * sizeof(self->ts_clnt_data_list[0])));
}

STATUS TsClntDbAddItem(TS_CLNT_DB *self, const TS_REF *ts_ref, void *ts_client_data)
{
    STATUS          status = NOT_OK;
    USHORT          db_idx = 0;

    status = (*self->ts_db->AddItem)(self->ts_db, ts_ref, &db_idx);

    if ((TS_DB_STATUS_OK == status) || (TS_DB_STATUS_ALRDY_AVAIL == status))
    {
        status = TS_DB_STATUS_OK;
        if (NULL != self->ts_clnt_data_list[db_idx].data)
        {
            status = TS_DB_CLNT_STATUS_ALRDY_AVAIL;
        }
        else
        {
            self->ts_clnt_data_list[db_idx].data = ts_client_data;
        }

        SDT_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsClntDbAddItem",
            "TS added TS <%d %d>, db_idx %d,sub_table: %u TS entry status is %s",
            ts_ref->ts_id,
            ts_ref->nw_id, db_idx,self->ts_clnt_data_list[db_idx].data,
            ((TS_DB_STATUS_OK == status) ? "Added now" : "Already added")));
    }
    else
    {
        SDT_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsClntDbAddItem",
            "Failed to add TS, TS <%d %d>",
            ts_ref->ts_id,
            ts_ref->nw_id));
    }

    return status;
}

STATUS TsClntDbRemoveItem(TS_CLNT_DB *self, const TS_REF *ts_ref, void **ts_clnt_data)
{
    STATUS          status = NOT_OK;
    USHORT          db_idx = 0;

    status = TsDbLocateItem(self->ts_db, ts_ref, &db_idx);

    if (TS_DB_STATUS_OK == status)
    {
        if (NULL != self->ts_clnt_data_list[db_idx].data)
        {
            status = TsDbRemoveItem(self->ts_db, ts_ref, &db_idx);
            if(status != TS_DB_STATUS_NOT_AVAIL)
            {
                self->ts_clnt_data_list[db_idx].data = NULL;
            }

            SDT_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsClntDbRemoveItem",
                "TS located, TS <%d %d>, db_idx %d",
                ts_ref->ts_id, ts_ref->nw_id, db_idx));
            status = OK;
        }
    }
    else
    {
        SDT_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsClntDbRemoveItem",
            "SUSPICIOUS !!! failed to locate TS, TS <%d %d>",
            ts_ref->ts_id, ts_ref->nw_id));
    }

    return status;
}

STATUS TsClntDbLocateItem(TS_CLNT_DB *self, const TS_REF *ts_ref, void **ts_clnt_data)
{
    STATUS          status = NOT_OK;
    USHORT          db_idx = 0;

    status = self->ts_db->LocateItem(self->ts_db, (const TS_REF *)ts_ref, &db_idx);
    if (TS_DB_STATUS_OK == status)
    {
        if (NULL != self->ts_clnt_data_list[db_idx].data)
        {
            *ts_clnt_data = self->ts_clnt_data_list[db_idx].data;
        }
        else
        {
            *ts_clnt_data = NULL;
            status = NOT_OK;
        }

        SDT_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsClntDbLocateItem",
            "TS %slocated, TS <%d %d>, db_idx %d",
            ((NULL == *ts_clnt_data) ? "Not " : ""),
            ts_ref->ts_id, ts_ref->nw_id, db_idx));
    }
    else
    {
        status = NOT_OK;
        SDT_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TsClntDbLocateItem",
            "Failed to locate TS, TS <%d %d>, db_idx %d",
            ts_ref->ts_id, ts_ref->nw_id, db_idx));
    }

    return status;
}


