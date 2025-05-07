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
*  File Name        : xcon_iris_dmx_res.c
*
*  Description      : This file implements extensions to CORE for supporting
*                     Demux related functionality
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

#define INVALID_DEMUX_DEVICE            (-1)

/* BEGIN_IRIS_LIVE_SWTSP */
/* PURPOSE: To allocate suitable DEMUX for SWTSP PLAY CHAIN and DATA VIA REMUX*/
#if defined(IRIS_LIVE_SWTSP) || (defined(IRIS_DATA_VIA_REMUX) && !defined(IRIS_DATA_FILTER_ON_SCD_XCONN))
typedef struct _SWTSP_DEMUX {
    XC_DEMUX*   p_demux;
    XCONNECTION owning_xconn;
} SWTSP_DEMUX;
#endif
/* END_IRIS_LIVE_SWTSP || IRIS_DATA_VIA_REMUX */

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
/* BEGIN_IRIS_LIVE_SWTSP */
/* PURPOSE: To allocate suitable DEMUX for SWTSP PLAY CHAIN */
#if defined(IRIS_LIVE_SWTSP)
static SWTSP_DEMUX f_swtsp_demux = { NULL, XCONNECTION_INVALID };
#endif
/* END_IRIS_LIVE_SWTSP */

/* BEGIN_IRIS_DATA_VIA_REMUX */
/* PURPOSE: To allocate suitable DEMUX scd job for collecting scd data via remux */
#if defined(IRIS_DATA_VIA_REMUX) && !defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
static SWTSP_DEMUX f_scdremux_demux = { NULL, XCONNECTION_INVALID };
#endif
/* END_IRIS_DATA_VIA_REMUX */

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/* BEGIN_IRIS_LIVE_SWTSP */
/* PURPOSE: To allocate suitable DEMUX for SWTSP PLAY CHAIN or DEMUX for SCD via remux */
#if defined(IRIS_LIVE_SWTSP) || (defined(IRIS_DATA_VIA_REMUX) && !defined(IRIS_DATA_FILTER_ON_SCD_XCONN))
/*---------------------------------------------------------------------------*/
static void ResLockDemux(XC_DEMUX* p_demux)
{
    XCGetLock();
    p_demux->demux_device.dev_state = DEVICE_ALLOCATED;
    XCFreeLock();
}

/*---------------------------------------------------------------------------*/
static void ResUnlockDemux(XC_DEMUX* p_demux)
{
    XCGetLock();
    p_demux->demux_device.dev_state = DEVICE_UNALLOCATED;
    XCFreeLock();
}
#endif /* IRIS_LIVE_SWTSP || IRIS_DATA_VIA_REMUX */
/* END_IRIS_LIVE_SWTSP */

/* BEGIN_IRIS_LIVE_SWTSP */
/* PURPOSE: To allocate suitable DEMUX for SWTSP PLAY CHAIN */
#if defined(IRIS_LIVE_SWTSP)
/*---------------------------------------------------------------------------*/
XC_DEMUX* ResSelectPlayDemuxForSWTSP(void)
{
    USHORT demux_idx = 0u;
    XC_DEMUX* p_selected_demux = NULL;

/* we consider this function as extension to res_mang.c accessing below variables */
extern XC_DEMUX xc_demuxes[XC_MAX_NUM_DEMUXES];
extern DEVICE_NO xc_num_demuxes;

    for(; demux_idx < xc_num_demuxes; demux_idx++)
    {
        if(xc_demuxes[demux_idx].demux_device.dev_state == DEVICE_UNALLOCATED)
        {
            if (xc_demuxes[demux_idx].demux_device.dev_capability & DMC_HDPLAYBACK)
            {
                /* In case more than one PLAY DEMUX available, prefer first one
                 * since platforms like CALDEROv3 support DECODER only on DEMUX0
                 * even though DEMUX1 does not declare any restriction. */
                if (!p_selected_demux)
                {
                    p_selected_demux = &xc_demuxes[demux_idx];
                }

                /* We give preference to DEMUX with PLAY but without RECORD capability */
                if (!(p_selected_demux->demux_device.dev_capability & DMC_HDRECORD))
                {
                    break;
                }
            }
        }
    }

    return p_selected_demux;
}



/*---------------------------------------------------------------------------*/
void AllocateDemuxSWTSP(CORE_CONNECTION *pcc)
{
    if (f_swtsp_demux.p_demux)
    {
        if (pcc->xconnection != f_swtsp_demux.owning_xconn)
        {
            /* NOTE: Since we only support single display, we do not check that
             * the new XCON is same destination as current owning XCON. If we
             * need to support dual display or PIP in the future, this logic
             * will need to be enhanced accordingly. */

            XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                    "AllocateDemuxSWTSP",
                    "SWTSP_DEMUX => Switching SWTSP DEMUX %d from XCON %u to %u",
                    f_swtsp_demux.p_demux->demux_device.dev_no,
                    f_swtsp_demux.owning_xconn, pcc->xconnection));

            f_swtsp_demux.owning_xconn = pcc->xconnection;
        }
    }
    else
    {
        f_swtsp_demux.p_demux = ResSelectPlayDemuxForSWTSP();
        if (f_swtsp_demux.p_demux)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                    "AllocateDemuxSWTSP",
                    "SWTSP_DEMUX => Allocated SWTSP DEMUX %d to LIVE XCON %u",
                    f_swtsp_demux.p_demux->demux_device.dev_no,
                    pcc->xconnection));

            f_swtsp_demux.owning_xconn = pcc->xconnection;

            ResLockDemux(f_swtsp_demux.p_demux);

            SHIM_SetReservedDemuxForLiveSWTSP(
                                f_swtsp_demux.p_demux->demux_device.dev_no);
        }
        else
        {
            /* Note that XCEstablishConnection will retry if resource is
                * being freed by previous LIVE xconnection */
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "AllocateDemuxSWTSP",
                    "SWTSP_DEMUX => SWTSP DEMUX UNAVAILABLE for LIVE XCON %u",
                    pcc->xconnection));
        }
    }
}

/*---------------------------------------------------------------------------*/
void ReleaseDemuxSWTSP(CORE_CONNECTION *pcc)
{
    if (pcc->xconnection == f_swtsp_demux.owning_xconn)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                    "ReleaseDemuxSWTSP",
                    "SWTSP_DEMUX => Deallocating SWTSP DEMUX %d from XCON %u",
                    f_swtsp_demux.p_demux->demux_device.dev_no,
                    pcc->xconnection));

        f_swtsp_demux.owning_xconn = XCONNECTION_INVALID;

        ResUnlockDemux(f_swtsp_demux.p_demux);

        f_swtsp_demux.p_demux = NULL;

        /* Since we do this after ON_XCONN_FREE returns, IRIS-SDK and SHIM must
        * have already closed the SWTSP DEMUX */
        SHIM_SetReservedDemuxForLiveSWTSP(-1);
    }
}
#endif /* IRIS_LIVE_SWTSP */
/* END_IRIS_LIVE_SWTSP */

/* BEGIN_IRIS_DATA_VIA_REMUX */
/* PURPOSE: To allocate suitable DEMUX scd job for collecting scd data via remux */
#if defined(IRIS_DATA_VIA_REMUX) && !defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
 XC_DEMUX* ResSelectDemuxForSCDRemux(void)
{
    USHORT demux_idx = 0u;
    XC_DEMUX* p_selected_demux = NULL;

/* we consider this function as extension to res_mang.c accessing below variables */
extern XC_DEMUX xc_demuxes[XC_MAX_NUM_DEMUXES];
extern DEVICE_NO xc_num_demuxes;

    for(; demux_idx < xc_num_demuxes; demux_idx++)
    {
        if(xc_demuxes[demux_idx].demux_device.dev_state == DEVICE_UNALLOCATED)
        {
            if ((xc_demuxes[demux_idx].demux_device.dev_capability & DMC_HDRECORD)
/* BEGIN_IRIS_DATA_VIA_LIVE_SHARING_REMUX */
/* PURPOSE: palyback supported (decoding connection caps) ts channel should not select for SCD from dedicated remux */
#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
               && (!(xc_demuxes[demux_idx].demux_device.dev_capability & DMC_HDPLAYBACK))
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */
/* END_IRIS_DATA_VIA_LIVE_SHARING_REMUX */
               )
            {
                if (!p_selected_demux)
                {
                    p_selected_demux = &xc_demuxes[demux_idx];
                    break;
                }
            }
        }
    }

    return p_selected_demux;
}

/*---------------------------------------------------------------------------*/
 void AllocateDemuxSCDRemux(CORE_CONNECTION *pcc)
{
    if (f_scdremux_demux.p_demux)
    {
        if (pcc->xconnection != f_scdremux_demux.owning_xconn)
        {
            /* NOTE: Since we only support single display, we do not check that
             * the new XCON is same destination as current owning XCON. If we
             * need to support dual display or PIP in the future, this logic
             * will need to be enhanced accordingly. */

            XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                    "AllocateDemuxSCDRemux",
                    "SCD REMUX_DEMUX => Switching SCD DEMUX %d from XCON %u to %u",
                    f_scdremux_demux.p_demux->demux_device.dev_no,
                    f_scdremux_demux.owning_xconn, pcc->xconnection));

            f_scdremux_demux.owning_xconn = pcc->xconnection;
        }
    }
    else
    {
        f_scdremux_demux.p_demux = ResSelectDemuxForSCDRemux();
        if (f_scdremux_demux.p_demux)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                    "AllocateDemuxSCDRemux",
                    "SCD REMUX_DEMUX => Allocated SCD REMUX DEMUX %d to LIVE XCON %u",
                    f_scdremux_demux.p_demux->demux_device.dev_no,
                    pcc->xconnection));

            f_scdremux_demux.owning_xconn = pcc->xconnection;

            ResLockDemux(f_scdremux_demux.p_demux);

            SHIM_SetReservedDemuxForSCDRemux(
                                f_scdremux_demux.p_demux->demux_device.dev_no);
        }
        else
        {
            /* Note that XCEstablishConnection will retry if resource is
            * being freed by previous LIVE xconnection */
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "AllocateDemuxSCDRemux",
                    "SCD REMUX_DEMUX => SCD DEMUX UNAVAILABLE for LIVE XCON %u",
                    pcc->xconnection));
        }
    }
}

/*---------------------------------------------------------------------------*/
void ReleaseDemuxSCDRemux(CORE_CONNECTION *pcc)
{
    if (pcc->xconnection == f_scdremux_demux.owning_xconn)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                    "ReleaseDemuxSCDRemux",
                    "SCD REMUX_DEMUX => Deallocating SCD DEMUX %d from XCON %u",
                    f_scdremux_demux.p_demux->demux_device.dev_no,
                    pcc->xconnection));

        f_scdremux_demux.owning_xconn = XCONNECTION_INVALID;

        ResUnlockDemux(f_scdremux_demux.p_demux);

        f_scdremux_demux.p_demux = NULL;

        /* Since we do this after ON_XCONN_FREE returns, IRIS-SDK and SHIM must
         * have already closed the SCD DEMUX */
        SHIM_SetReservedDemuxForSCDRemux(INVALID_DEMUX_DEVICE);
    }
}
#endif /* IRIS_DATA_VIA_REMUX */
/* IRIS_DATA_VIA_REMUX */

