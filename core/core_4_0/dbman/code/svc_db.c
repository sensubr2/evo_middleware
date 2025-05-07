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
#include "svc_db.h"
#include "apixdbg.h"
#include "coredbg.h"


static SVC_DATA* SvcDbLocateService(SVC_DB *self, const SERVICE_REF *service_ref, USHORT db_idx);

static SVC_DATA* SvcDbLocateService(SVC_DB *self, const SERVICE_REF *service_ref, USHORT db_idx)
{
    SVC_DATA    *svc_data = NULL;

    svc_data = self->p_list[db_idx];
    while (NULL != svc_data)
    {
        if (svc_data->service_id == service_ref->service_id)
        {
            break;
        }

        svc_data = svc_data->next;
    }

    return svc_data;
}

void SvcDbInit(SVC_DB *self)
{
    memset(&(self->p_list[0]), 0x00, (self->p_list_cnt * sizeof(self->p_list[0])));
}

STATUS SvcDbAddItem(SVC_DB *self, const SERVICE_REF *service_ref, SVC_DATA *svc_data)
{
    STATUS          status = NOT_OK;
    TS_REF          ts_ref;
    USHORT          db_idx = 0;

    ts_ref.nw_id = service_ref->original_network_id;
    ts_ref.ts_id = service_ref->transport_stream_id;
    status = (*self->ts_db->AddItem)(self->ts_db, (const TS_REF *)&ts_ref, &db_idx);

    if ((TS_DB_STATUS_OK == status) || (TS_DB_STATUS_ALRDY_AVAIL == status))
    {
        status = SVC_DB_STATUS_OK;
        if (NULL != self->p_list[db_idx])
        {
            svc_data->next = self->p_list[db_idx];
            self->p_list[db_idx] = svc_data;
        }
        else
        {
            svc_data->next = NULL;
            self->p_list[db_idx] = svc_data;
        }

        SVC_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SvcDbAddItem",
            "Service added svc <%d %d %d>, db_idx %d, TS entry status is %u",
            service_ref->service_id, service_ref->transport_stream_id,
            service_ref->original_network_id, db_idx,
            ((TS_DB_STATUS_OK == status) ? "Added now" : "Already added")));
    }
    else
    {
        SVC_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SvcDbAddItem",
            "Failed to add TS, svc <%d %d %d>",
            service_ref->service_id, service_ref->transport_stream_id,
            service_ref->original_network_id));
    }

    return status;
}

STATUS SvcDbCheckAndAddItem(SVC_DB *self, const SERVICE_REF *service_ref,
                                SVC_DATA *svc_data, SVC_DATA **svc_data_avail)
{
    STATUS          status = NOT_OK;
    TS_REF          ts_ref;
    USHORT          db_idx = 0;

    ts_ref.nw_id = service_ref->original_network_id;
    ts_ref.ts_id = service_ref->transport_stream_id;
    status = (*self->ts_db->AddItem)(self->ts_db, (const TS_REF *)&ts_ref, &db_idx);

    if ((TS_DB_STATUS_OK == status) || (TS_DB_STATUS_ALRDY_AVAIL == status))
    {
        status = SVC_DB_STATUS_OK;
        if (NULL != self->p_list[db_idx])
        {
            *svc_data_avail = SvcDbLocateService(self, service_ref, db_idx);
            if (NULL == *svc_data_avail)
            {
                svc_data->next = self->p_list[db_idx];
                self->p_list[db_idx] = svc_data;
                SVC_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SvcDbCheckAndAddItem",
                    "Service added svc <%d %d %d>, db_idx %d",
                    service_ref->service_id, service_ref->transport_stream_id,
                    service_ref->original_network_id, db_idx));
            }
            else
            {
                status = SVC_DB_STATUS_ALRDY_AVAIL;
                SVC_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SvcDbCheckAndAddItem",
                    "Service already available svc <%d %d %d>, db_idx %d",
                    service_ref->service_id, service_ref->transport_stream_id,
                    service_ref->original_network_id, db_idx));
            }
        }
        else
        {
            svc_data->next = NULL;
            self->p_list[db_idx] = svc_data;
        }
    }
    else
    {
        SVC_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SvcDbCheckAndAddItem",
            "Failed to add TS, svc <%d %d %d>",
            service_ref->service_id, service_ref->transport_stream_id,
            service_ref->original_network_id));
    }

    return status;
}

STATUS SvcDbRemoveItem(SVC_DB *self, const SERVICE_REF *service_ref, SVC_DATA **svc_data)
{
    STATUS          status = NOT_OK;
    TS_REF          ts_ref;
    SVC_DATA        *prev_svc_data = NULL;
    USHORT          db_idx = 0;

    ts_ref.nw_id = service_ref->original_network_id;
    ts_ref.ts_id = service_ref->transport_stream_id;
    status = TsDbLocateItem(self->ts_db, (const TS_REF *)&ts_ref, &db_idx);

    if (TS_DB_STATUS_OK == status)
    {
        status = NOT_OK;
        *svc_data = self->p_list[db_idx];

        while ((NULL != *svc_data) && ((*svc_data)->service_id != service_ref->service_id))
        {
            prev_svc_data = *svc_data;
            *svc_data = (*svc_data)->next;
        }

        if (NULL != *svc_data)
        {
            if (NULL != prev_svc_data)
            {
                prev_svc_data->next = (*svc_data)->next;
            }
            else if((*svc_data)->next == NULL) /* There are no more services in this TS List */
            {
                status = TsDbRemoveItem(self->ts_db, &ts_ref, &db_idx);
                if(status != TS_DB_STATUS_NOT_AVAIL)
                {
                    self->p_list[db_idx] = (*svc_data)->next;
                }
            }

            SVC_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SvcDbRemoveItem",
                "Service located, svc <%d %d %d>, db_idx %d",
                service_ref->service_id, service_ref->transport_stream_id,
                service_ref->original_network_id, db_idx));
            status = OK;
        }
        else
        {
            SVC_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SvcDbRemoveItem",
                "SUSPICIOUS !!! failed to locate service, svc <%d %d %d>, db_idx %d",
                service_ref->service_id, service_ref->transport_stream_id,
                service_ref->original_network_id, db_idx));
        }
    }
    else
    {
        SVC_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SvcDbRemoveItem",
            "SUSPICIOUS !!! failed to locate TS, svc <%d %d %d>",
            service_ref->service_id, service_ref->transport_stream_id,
            service_ref->original_network_id));
    }

    return status;
}

STATUS SvcDbLocateItem(SVC_DB *self, const SERVICE_REF *service_ref, SVC_DATA **svc_data)
{
    STATUS          status = NOT_OK;
    TS_REF          ts_ref;
    USHORT          db_idx = 0;

    ts_ref.nw_id = service_ref->original_network_id;
    ts_ref.ts_id = service_ref->transport_stream_id;
    status = self->ts_db->LocateItem(self->ts_db, (const TS_REF *)&ts_ref, &db_idx);

    if (OK == status)
    {
        *svc_data = self->p_list[db_idx];
        while ((NULL != *svc_data) && ((*svc_data)->service_id != service_ref->service_id))
        {
            *svc_data = (*svc_data)->next;
        }

        SVC_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SvcDbLocateItem",
            "Service %slocated, svc <%d %d %d>, db_idx %d",
            ((NULL == *svc_data) ? "Not " : ""),
            service_ref->service_id, service_ref->transport_stream_id,
            service_ref->original_network_id, db_idx));
        if (NULL == *svc_data)
        {
            status = NOT_OK;
        }
    }
    else
    {
        status = NOT_OK;
        SVC_DB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SvcDbLocateItem",
            "Failed to locate service, svc <%d %d %d>, db_idx %d",
            service_ref->service_id, service_ref->transport_stream_id,
            service_ref->original_network_id, db_idx));
    }

    return status;
}

