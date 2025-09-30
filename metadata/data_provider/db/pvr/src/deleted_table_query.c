/******************************************************************************
 *  Copyright (c) 2019  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name	: EVO DB
 *       File Name		: deleted_query.c
 *       Author			: Jaison,
 *       Created		: 07/03/2019 05:05:00 PM
 *       Originated   	:
 *       Description  	: Deleted table query execution
 *
 ******************************************************************************/
/* General Includes */
#include "type.h"
/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "locator.h"

/* cmcf includes */
#include "system_common.h"

/* Internal Includes */
#include "dp_api.h"
#include "dp_internal.h"
#include "db_client_internal.h"
#include "pvr_db.h"
#include "pvr_log.h"
#include "pvr_access.h"
#include "pvrquery.h"
#include "pvr_prepared_query.h"

/***************Global Functions Definitions*****************************************/
SYSTEM_STATUS DBP_InsertDeletedContent(_in_ DBP_CONTENT_ELEMENT *content_element)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    uint8_t   *dwnld_id = NULL;
    ULONG   *p_prog_id = NULL;
    BOOLEAN          db_access       = FALSE;
    int              sql_step_status = SQLITE_OK;

    do
    {
        if(NULL == content_element)
        {
            PVR_LOG_FATAL(("No properties"));
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            break;
        }

        status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_DELETED,content_element,
                        EMD_DELETED_PROP_PROGRAMID, (void **)&p_prog_id);
        status |= PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_DELETED,content_element,
                    EMD_DELETED_PROP_DOWNLOAD_ID, (void **)&dwnld_id);

        if(status != DP_API_STATUS_OK)
        {
            PVR_LOG_FATAL(("PVRQUERY_GetContentPropValue failed with [0x%x]", status));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (DP_API_STATUS_OK != (status = DP_DB_AcquireDBAccess(PVRDB_DB_TYPE_DELETED,
                                    DBC_DB_ACCESS_TYPE_WRITE)))
        {
            PVR_LOG_FATAL(("sem access failed"));
            break;
        }
        db_access = TRUE;


        if(DP_API_STATUS_OK != (status = PVRPREPAREDQUERY_InsertProps(PVRDB_DB_TYPE_DELETED,
            *p_prog_id,content_element, &sql_step_status)))
        {
            PVR_LOG_FATAL(("PVRPREPAREDQUERY_InsertProps failed with 0x%x", status));
            break;
        }
    } while (FALSE);

    if (TRUE == db_access)
    {
        DP_DB_ReleaseDBAccess(PVRDB_DB_TYPE_DELETED,
                                DBC_DB_ACCESS_TYPE_WRITE);
    }

    return status;
}

