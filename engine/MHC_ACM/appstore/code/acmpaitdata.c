/*****************************************************************************
*  Copyright (c) 2026  : Synamedia
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MHC_ACM
*  Task/Module Name    :  ACM PAIT Data
*  File Name           :  acmpaitdata.c
*  Author              :
*  Originated          :
*
*  Description         :  Stub implementations of PAIT.xml transponder list
*                      :  data APIs. Returns ERROR until full implementation
*                      :  is available.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/

#include <string.h>

/* System common headers  */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

#ifdef SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif

/* Middleware specific includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidev.h"
#include "apicagen.h"
#include "apidld.h"
#include "apigui.h"
#include "apisienq.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicontext.h"
#include "appinfo.h"

/*NVRAM included*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "acmpaitdata.h"
#include "appcatalog.h"
#include "applog.h"

#ifdef FEATURE_APPSTORE

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPSTORE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

PAIT_TRNSPONDER_PARSE_STATUS MhcAcmApiPaitGetDefaultTuningData(
    _in_     BOOLEAN            is_super_lnb_active,
    _in_     USHORT             entrypoint_count,
    _out_    SATELLITE_DELIVERY *default_entry_point)
{
    PAIT_TRNSPONDER_PARSE_STATUS parse_status = PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER;

    EPGE_ENTRY_DBG(("MhcAcmApiPaitGetDefaultTuningData"));

    do
    {
        if ((default_entry_point == NULL) || (entrypoint_count == 0))
        {
            EPGE_ERROR_DBG(("MhcAcmApiPaitGetDefaultTuningData:"
                " invalid parameters."));
            break;
        }

        memset(default_entry_point, 0,
            (ULONG)entrypoint_count * (ULONG)sizeof(SATELLITE_DELIVERY));

        parse_status = AppCatalog_GetPaitDefaultTuningData(
            is_super_lnb_active, default_entry_point, entrypoint_count);
    } while (FALSE);

    EPGE_EXIT_DBG(("MhcAcmApiPaitGetDefaultTuningData: parse_status [%d].",
        parse_status));
    return parse_status;
}

PAIT_TRNSPONDER_PARSE_STATUS MhcAcmApiPaitGetDefaultEntryPointName(
    _in_     BOOLEAN   is_super_lnb_active,
    _in_     USHORT    entrypoint_count,
    _out_    UBYTE    *entry_point_names)
{
    UBYTE             *ep_buffer    = NULL;
    USHORT             count        = 0;
    USHORT             i            = 0;
    STATUS             status       = ERROR;
    PAIT_TRNSPONDER_PARSE_STATUS parse_status =
        PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER;

    EPGE_ENTRY_DBG(("MhcAcmApiPaitGetDefaultEntryPointName"));

    do
    {
        if ((entry_point_names == NULL) || (entrypoint_count == 0))
        {
            EPGE_ERROR_DBG(("MhcAcmApiPaitGetDefaultEntryPointName:"
                " invalid parameters."));
            break;
        }

        count = entrypoint_count;

        ep_buffer = (UBYTE *)APIMalloc(
            (ULONG)count * (ULONG)EPGE_NV_MAX_SATELLITE_NAME);
        if (ep_buffer == NULL)
        {
            EPGE_ERROR_DBG(("MhcAcmApiPaitGetDefaultEntryPointName:"
                " APIMalloc failed."));
            break;
        }

        memset(ep_buffer, 0, (ULONG)count * (ULONG)EPGE_NV_MAX_SATELLITE_NAME);

        status = AppCatalog_GetPaitTransponderNames(
            is_super_lnb_active, ep_buffer, EPGE_NV_MAX_SATELLITE_NAME, &count);

        if (status == OK)
        {
            if (count != entrypoint_count)
            {
                EPGE_ERROR_DBG(("MhcAcmApiPaitGetDefaultEntryPointName:"
                    " missing entry-point name data."));
                parse_status = PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_NAME;
            }
            else
            {
                for (i = 0; i < count; i++)
                {
                    EPGE_DBG(("MhcAcmApiPaitGetDefaultEntryPointName"
                        " Entry point [%u]: name [%s]",
                        i, ep_buffer + ((ULONG)i * EPGE_NV_MAX_SATELLITE_NAME)));
#ifdef SAFEC_LIB_SUPPORT
                    memcpy_s(
                        entry_point_names +
                            ((ULONG)i * EPGE_NV_MAX_SATELLITE_NAME),
                        EPGE_NV_MAX_SATELLITE_NAME,
                        ep_buffer +
                            ((ULONG)i * EPGE_NV_MAX_SATELLITE_NAME),
                        EPGE_NV_MAX_SATELLITE_NAME);
#else
                    memcpy(
                        entry_point_names +
                            ((ULONG)i * EPGE_NV_MAX_SATELLITE_NAME),
                        ep_buffer +
                            ((ULONG)i * EPGE_NV_MAX_SATELLITE_NAME),
                        EPGE_NV_MAX_SATELLITE_NAME);
#endif
                }
                parse_status = PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("MhcAcmApiPaitGetDefaultEntryPointName:"
                " AppCatalog_GetPaitTransponderNames failed."));
            parse_status = PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_NAME;
        }
    } while (FALSE);

    if (ep_buffer != NULL)
    {
        APIFree(ep_buffer);
        ep_buffer = NULL;
    }

    EPGE_EXIT_DBG(("MhcAcmApiPaitGetDefaultEntryPointName:"
        " parse_status [%d].", parse_status));
    return parse_status;
}

STATUS MhcAcmApiPaitGetDefaultEntryPointIndex(
    _out_ USHORT *startup_entry_point_index)
{
    USHORT index  = 0;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("MhcAcmApiPaitGetDefaultEntryPointIndex"));

    do
    {
        if (startup_entry_point_index == NULL)
        {
            EPGE_ERROR_DBG(("MhcAcmApiPaitGetDefaultEntryPointIndex:"
                " invalid parameters."));
            break;
        }

        status = AppCatalog_GetPaitDefaultEntryPointIndex(&index);
        if (status == OK)
        {
            *startup_entry_point_index = index;
            EPGE_DBG(("MhcAcmApiPaitGetDefaultEntryPointIndex:"
                " index [%u].", index));
        }
        else
        {
            EPGE_ERROR_DBG(("MhcAcmApiPaitGetDefaultEntryPointIndex:"
                " AppCatalog_GetPaitDefaultEntryPointIndex failed."));
        }
    } while (FALSE);

    EPGE_EXIT_DBG(("MhcAcmApiPaitGetDefaultEntryPointIndex:"
        " status [%d].", status));
    return status;
}

#endif /* FEATURE_APPSTORE */
