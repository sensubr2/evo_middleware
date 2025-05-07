/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : [IRIS-SDK][IRIS-2.0]
*  File Name        : xcon_iris_null.c
*
*  Description      : This file implements extensions to CORE for supporting
*                     IRIS NULL CONSUMER functionality.
*
*****************************************************************************/


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* Ansi includes */
#include <string.h>     /* for memset */

/* General includes */
#include "ucos.h"       /* for OS_EVENT in svmxconn.h */

/* XTV includes */
#include "xtvtypes.h"   /* for XCONNECTION */
#include "xt_t048.h"    /* for XCONN_CONNECT_RESULT, XCONN_RUN_RESULT etc. */

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "device.h"     /* needed by apisvm.h */
#include "hdidemux.h"   /* for PRODUCER_DEV_TYPE */
#include "hdievent.h"   /* for HDI_PL_VIDEO_PARAMS_UPDATES_XT, HDI_PL_CLOCK_PRIMED_XT */

/* HDISHIM includes */
#include "shim_iris_live_tsp.h" /* for SHIM_SetReservedDemuxForLiveSWTSP */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apicontext.h" /* for res_mang.h */
#include "apisienq.h"   /* for sienq.h */
#include "apisvm.h"     /* for XCONNTYPE */
#include "apievent.h"   /* for PL_DAI_ADS_SUBST_STATUS */
#include "apicagen.h"   /* for GCA_STATUS, GCA_ACTION_FAILED */
#include "apicaprv.h"   /* for CA_EVENT_INFO_CARD_VIEWING_CONFIG */

/* module interface include */
#include "api_dai_sdk.h"

/* CORE includes */
#include "database.h"   /* for xconn.h */
#include "xconn.h"
#include "coredbg.h"
#include "ca_core.h"    /* for svmxconn.h */
#include "mhcmwif.h"    /* for dbmevent.h */
#include "dbmevent.h"   /* for svmxconn.h */
#include "intevent.h"   /* for svmxconn.h */
#include "coretask.h"   /* for APP_TASK, APP_EV_QUEUE etc. */
#include "dvb.h"        /* for DESCRIPTOR_TAGS */
#include "sienq.h"      /* for ExtractDescriptorHeader, si_nq.h, svmcmpnt.h */
#include "si_nq.h"      /* for PMT_HEADER, ExtractPmtHeader */
#include "enqutils.h"   /* for BITS_IN_BYTE, RetrieveByteFromSection */

/* SERVMON includes */
#include "svmcmpnt.h"   /* for res_mang.h, svmxconn.h */
#include "svmxconn.h"   /* for CORE_CONNECTION, RES_UNALLOCATED, RES_ALLOCATED, res_mang.h */
#include "context.h"    /* for res_mang.h */
#include "res_mang.h"   /* for xc_demuxes, xc_num_demuxes */
#include "xcon_iris_dmx_res.h"

/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
/* callback function pointer registered by DAI SDK Session component to monitor
   Live xconnection status */
static XCONN_DAI_SESSION_CLBK f_dai_session_callback = NULL;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*****************************************************************************
 *  Function Name : XCONN_RegisterDAISessionCallback
 ****************************************************************************/
 /*!
 *  \brief      Called by DAI SDK to add a xconnection monitoring session.
 *
 *  \param[in]  callback - Callback function pointer
 *
 *  \return     OK      - xconnection monitor added successfully.
 *              NOT_OK  - failure.
 *
 *  NOTE:      If callback = NULL will de-register the previous callback.
 *
 *****************************************************************************/
STATUS XCONN_RegisterNullConnectionCallback(XCONN_DAI_SESSION_CLBK callback)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                "XCONN_RegisterNullConnectionCallback",
                                "callback 0x%X",callback));

    f_dai_session_callback = callback;

    return OK;
}

/*============================================================================*/
void XCON_IRIS_HandleNullConnnected(CORE_CONNECTION *pcc)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    XC_FRONTEND_PRODUCER* pprod = NULL;
    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_NULL_CONSUMER))
    {
        data.xconn = pcc->xconnection;
        data.xconn_type = XCONNTYPE_NULL_CONSUMER;
        if (pcc->pprod)
        {
            pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
            data.service_ref.original_network_id = pprod->current_service.original_network_id;
            data.service_ref.transport_stream_id = pprod->current_service.transport_stream_id;

#if defined(IRIS_DATA_VIA_REMUX) && !defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    /* Allocate SCD via REMUX DEMUX in configure state */
            AllocateDemuxSCDRemux(pcc);
#endif
            f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_RUN, data);
        }
    }
}

/*============================================================================*/
void XCON_IRIS_HandleNullStop(CORE_CONNECTION *pcc)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_NULL_CONSUMER) &&
        (pcc->state >= XC_ESTABLISHED))
    {
        data.xconn = pcc->xconnection;
        data.xconn_type = XCONNTYPE_NULL_CONSUMER;

        f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_STOP, data);

#if defined(IRIS_DATA_VIA_REMUX) && !defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
        ReleaseDemuxSCDRemux(pcc);
#endif
    }
}


