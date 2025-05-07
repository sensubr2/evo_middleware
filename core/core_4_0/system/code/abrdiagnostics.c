/*****************************************************************************
*  Copyright (c) 2019  : Synamedia
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :Abr Diagnostics
*  File Name           :
*  Author              :Vimaladhithan G K
*  Originated          :
*
*  Description         :ABR implementation involves multiple components and
*                       each component has different diagnostics parameters.
*                       This file is a one point source for VWS to collect the
*                       diagnostic info and expose via REF API
*                      :
*
******************************************************************************/

#include <string.h>

#include "type.h"
#include "apitype.h"
/* General includes */
#include <time.h>
#include "ucos.h"
#include "device.h"
#include "xtvtypes.h"

#include "apisvm.h"
#include "apiplay.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */
#include "abrdiagnostics.h"

#ifdef ENABLE_THUMBNAIL_SCRUBBING
#include "tnl_api.h"
#endif //ENABLE_THUMBNAIL_SCRUBBING

static ABR_DIAG_CALLBACK f_diag_callbacks[ABR_DIAG_SOURCE_LAST];

STATUS AbrDiag_RegisterCallback(ABR_DIAG_SOURCE_COMP comp_id,ABR_DIAG_CALLBACK abr_diag_callback)
{
    STATUS status = NOT_OK;
    if(comp_id >= ABR_DIAG_SOURCE_COMP_ABR && comp_id < ABR_DIAG_SOURCE_LAST)
    {
        f_diag_callbacks[comp_id] = abr_diag_callback;
        status = OK;
    }

    return status;
}

STATUS AbrDiag_ReadAVCUDiagnostics(AVCU_ABR_DIAGNOSTICS *avcu_diags)
{
    STATUS status = NOT_OK;
    ABR_DIAGNOSTICS_REPORT diag_report;
    XCONNECTION xconn = XCONNECTION_INVALID;

    status = APIGetXConnectionByType(&xconn, XCONNTYPE_NETWORK_FILE_PLAYBACK);
    if ((OK == status) && (XCONNECTION_INVALID != xconn) && (avcu_diags != NULL))
    {
        memset(&diag_report, 0, sizeof(ABR_DIAGNOSTICS_REPORT));
        if(f_diag_callbacks[ABR_DIAG_SOURCE_COMP_AVCU] != NULL)
        {
            f_diag_callbacks[ABR_DIAG_SOURCE_COMP_AVCU](&diag_report, (XCONNECTION*)&xconn);
            memcpy(avcu_diags, &diag_report.avcu_diags, sizeof(AVCU_ABR_DIAGNOSTICS));
            status = OK;
        }
    }
    return status;
}

STATUS AbrDiag_ReadMSDiagnostics(MEDIASTREAMER_ABR_DIAGNOSTICS *ms_diags)
{
    STATUS status = NOT_OK;
    ABR_DIAGNOSTICS_REPORT diag_report;
    XCONNECTION xconn = XCONNECTION_INVALID;

    status = APIGetXConnectionByType(&xconn, XCONNTYPE_NETWORK_FILE_PLAYBACK);
    if ((OK == status) && (XCONNECTION_INVALID != xconn) && (ms_diags != NULL))
    {
        memset(&diag_report, 0, sizeof(ABR_DIAGNOSTICS_REPORT));
        if(f_diag_callbacks[ABR_DIAG_SOURCE_COMP_MEDIASTREAMER] != NULL)
        {
            f_diag_callbacks[ABR_DIAG_SOURCE_COMP_MEDIASTREAMER](&diag_report, (XCONNECTION*)&xconn);
            memcpy(ms_diags, &diag_report.ms_diags, sizeof(MEDIASTREAMER_ABR_DIAGNOSTICS));
            status = OK;
        }
    }
    return status;
}

STATUS AbrDiag_ReadXPVRADReportCount(XPVR_AD_REPORTING_DIAGNOSTICS_LIST *xpvr_diags)
{
    STATUS status = NOT_OK;

#ifdef ENABLE_MPEG_DASH
    XPVR_AD_REPORTING_DIAGNOSTICS_LIST diag_report ={0};
    XCONNECTION xconn = XCONNECTION_INVALID;

    status = APIGetXConnectionByType(&xconn, XCONNTYPE_NETWORK_FILE_PLAYBACK);
    if ((OK == status) && (XCONNECTION_INVALID != xconn) && (xpvr_diags != NULL))
    {
        XPVR_API_ReadReportingDiagnostics(&diag_report);
        xpvr_diags->ad_report_event_count = diag_report.ad_report_event_count;
        status = OK;
    }
#endif

    return status;
}


STATUS AbrDiag_ReadXPVRDiagnostics(XPVR_AD_REPORTING_DIAGNOSTICS_LIST *xpvr_diags)
{
    STATUS status = NOT_OK;

#ifdef ENABLE_MPEG_DASH
    XPVR_AD_REPORTING_DIAGNOSTICS_LIST diag_report;
    XCONNECTION xconn = XCONNECTION_INVALID;
    int ad_report_index = 0;
    XPVR_AD_REPORTING_DATA *reporting_data_iterator_src = NULL;
    XPVR_AD_REPORTING_DATA *reporting_data_iterator_dest = xpvr_diags->ad_reporting_diag;

    status = APIGetXConnectionByType(&xconn, XCONNTYPE_NETWORK_FILE_PLAYBACK);
    if ((OK == status) && (XCONNECTION_INVALID != xconn) && (xpvr_diags != NULL))
    {
        memset_s(&diag_report,sizeof(XPVR_AD_REPORTING_DIAGNOSTICS_LIST), 0, sizeof(XPVR_AD_REPORTING_DIAGNOSTICS_LIST));

        /*Allocation*/
        diag_report.ad_report_event_count = xpvr_diags->ad_report_event_count;
        diag_report.ad_reporting_diag = APIMalloc(xpvr_diags->ad_report_event_count * sizeof(XPVR_AD_REPORTING_DATA));

        if(NULL == diag_report.ad_reporting_diag)
        {
            return status;
        }

        XPVR_API_ReadReportingDiagnostics(&diag_report);
        reporting_data_iterator_src = diag_report.ad_reporting_diag;

        for(ad_report_index = 0;ad_report_index < xpvr_diags->ad_report_event_count;ad_report_index++)
        {
            reporting_data_iterator_dest->ad_start_position = reporting_data_iterator_src->ad_start_position;
            strcpy_s(reporting_data_iterator_dest->event_type,AD_REPORTING_EVENT_STRING_LENGTH,reporting_data_iterator_src->event_type);
            strcpy_s(reporting_data_iterator_dest->http_request_status,AD_REPORTING_HTTP_REQUEST_STATUS_STRING_LENGTH,reporting_data_iterator_src->http_request_status);
            reporting_data_iterator_dest->http_response_status = reporting_data_iterator_src->http_response_status;
            reporting_data_iterator_dest->ad_event_report_position = reporting_data_iterator_src->ad_event_report_position;
            reporting_data_iterator_dest = reporting_data_iterator_dest + 1;
            reporting_data_iterator_src = reporting_data_iterator_src + 1;
        }
        status = OK;
        APIFree(diag_report.ad_reporting_diag);
        diag_report.ad_reporting_diag = NULL;
    }
#endif

    return status;
}

#ifdef ENABLE_THUMBNAIL_SCRUBBING
STATUS AbrDiag_ReadTNLIframeInitCount(uint32_t *tnl_iframe_init_count)
{
    STATUS status = NOT_OK;
    XCONNECTION xconn = XCONNECTION_INVALID;
    uint32_t iframe_init_count = 0U;

    if (NULL != tnl_iframe_init_count)
    {
        status = APIGetXConnectionByType(&xconn, XCONNTYPE_NETWORK_FILE_PLAYBACK);

        if ((OK == status) && (XCONNECTION_INVALID != xconn))
        {
            iframe_init_count = TNL_API_GetIframeInitCount();
            *tnl_iframe_init_count = iframe_init_count;
        }
    }
    return status;
}

STATUS AbrDiag_ReadTNLDiagnostics(uint32_t tnl_iframe_init_count, TNL_DIAGNOSTICS *tnl_diags)
{
    STATUS status = NOT_OK;
    XCONNECTION xconn = XCONNECTION_INVALID;

    if (NULL != tnl_diags)
    {
        status = APIGetXConnectionByType(&xconn, XCONNTYPE_NETWORK_FILE_PLAYBACK);
        if ((OK == status) && (XCONNECTION_INVALID != xconn))
        {
            if(!SYSTEM_STATUS_IS_OK(TNL_API_GetDiagnosticsInfo(tnl_diags)))
            {
                status = NOT_OK;
            }
        }
    }
    return status;
}
#endif //ENABLE_THUMBNAIL_SCRUBBING

