/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_corestubs.h
 *  \brief CORE STUBS.
 *
 *  Interfaces to access the XMW util apis related to XLOCATOR
 *
 *  \see lpsapi_corestubs.h
 *
 *  $$Author: $
 *
 */

/*******************************************************************************
 *                            File Header includes                             *
 *******************************************************************************/
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xt_t048.h"

/* Middle ware specific headers */
#include "apitype.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"

/* LPS headers */
#include "lpsapi_corestubs.h"
#include "lps_debug.h"

/******************************************************************************
 *                               Defines                                      *
 ******************************************************************************/

/*******************************************************************************
 *                            Strutures Definiions                             *
 *******************************************************************************/

/*******************************************************************************
 *                            Static Variables                                 *
 *******************************************************************************/

/*******************************************************************************
 *                        Local Function Prototypes                            *
 *******************************************************************************/
static STATUS ConvertXMWAPIStatus(XSTATUS xstatus);

static void MwEventRefToDvbEventRef(const MW_EVENT_REF *p_mw_event_ref,
                                              DVB_EVENT_REF     *p_dvb_event_ref);

static void DvbEventRefToMwEventRef(const DVB_EVENT_REF *p_dvb_event_ref,
                                               MW_EVENT_REF     *p_mw_event_ref);

/*******************************************************************************
 *                  Public Function Definitions                                *
 *******************************************************************************/
STATUS APIXLocatorIPEventMake(IP_EVENT_LOC ip_event_loc,
    XLOCATOR_IP_PROGRAM*    ip_prog_loc)
    {
        XSTATUS             xstatus             = XSTATUS_PARAM_ERROR;
#ifdef FEATURE_IP_PDL
        MW_IP_PROGRAM_REF   mw_ip_prog_ref  = {0};
        MW_IP_PROGRAM_ID    mw_ip_prog_id   = {0};

        if(ip_prog_loc != NULL)
        {
            mw_ip_prog_id.catalogue_id          = ip_event_loc.catalogue_id;
            mw_ip_prog_id.programme_id      = ip_event_loc.programme_id;
            mw_ip_prog_id.group_programme_id    = ip_event_loc.group_programme_id;

            mw_ip_prog_ref.tag              = XLOCATOR_TYPE_IP_PROGRAM_ID;
            mw_ip_prog_ref.data.ip_program_id   = mw_ip_prog_id;

            xstatus = XMW_LOCATOR_IP_PROGRAM_Make(mw_ip_prog_ref, ip_prog_loc);
        }
#endif /* FEATURE_IP_PDL */

        return (ConvertXMWAPIStatus(xstatus));
    }

STATUS APIXLocatorEventMake(XBOOL valid_event_id, const DVB_EVENT_REF *p_dvb_event_ref,
    XLOCATOR_EVENT *p_xloc_event)
{
    XSTATUS xstatus = XSTATUS_PARAM_ERROR;
    MW_EVENT_REF mw_event_ref;

    if (p_dvb_event_ref != NULL)
    {
        DvbEventRefToMwEventRef(p_dvb_event_ref, &mw_event_ref);
        xstatus = XMW_LOCATOR_EVENT_Make(valid_event_id, mw_event_ref, p_xloc_event);
    }

    return (ConvertXMWAPIStatus(xstatus));
}

STATUS APIXLocatorEventRead(const XLOCATOR_EVENT   *p_xloc_event,
    XBOOL *p_valid_event_id, DVB_EVENT_REF *p_dvb_event_ref)
{
    XSTATUS xstatus = XSTATUS_PARAM_ERROR;
    MW_EVENT_REF mw_event_ref;

    if (p_dvb_event_ref != NULL)
    {
        xstatus = XMW_LOCATOR_EVENT_Read(p_xloc_event, p_valid_event_id,
                     &mw_event_ref);

        if (xstatus == XSTATUS_OK)
        {
            MwEventRefToDvbEventRef(&mw_event_ref, p_dvb_event_ref);
        }
    }

    return (ConvertXMWAPIStatus(xstatus));
}

#ifdef FEATURE_IP_PDL
STATUS APIXLocatorIPProgramRead(_in_ XLOCATOR_IP_PROGRAM   *ip_prog_loc, _out_ IP_EVENT_LOC* ip_event_loc)
{
    XSTATUS xstatus = XSTATUS_PARAM_ERROR;
    MW_IP_PROGRAM_REF mw_ip_program_ref = {0};

    if(ip_event_loc != NULL)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            " APIXLocatorIPProgramRead : ", "Calling XMW_LOCATOR_IP_PROGRAM_Read "));
        xstatus = XMW_LOCATOR_IP_PROGRAM_Read(ip_prog_loc, &mw_ip_program_ref);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            " APIXLocatorIPProgramRead : ",
            "XMW_LOCATOR_IP_PROGRAM_Read returned status[%d] Out Params : "
            "catalogue_id[%d] programme_id[%u] group_programme_id[%u]",\
            xstatus,mw_ip_program_ref.data.ip_program_id.catalogue_id,\
            mw_ip_program_ref.data.ip_program_id.programme_id,\
            mw_ip_program_ref.data.ip_program_id.group_programme_id));

        ip_event_loc->catalogue_id = mw_ip_program_ref.data.ip_program_id.catalogue_id;
        ip_event_loc->programme_id = mw_ip_program_ref.data.ip_program_id.programme_id;
        ip_event_loc->group_programme_id= mw_ip_program_ref.data.ip_program_id.group_programme_id;
    }
    return (ConvertXMWAPIStatus(xstatus));
}
#endif /*FEATURE_IP_PDL */

/*******************************************************************************
 *                  Static Function Definitions                                *
 *******************************************************************************/
static STATUS ConvertXMWAPIStatus(XSTATUS xstatus)
{
    STATUS api_status = ERROR;

    switch (xstatus)
    {
        case XSTATUS_OK:
            api_status = OK;
        break;

        case XSTATUS_PARAM_ERROR:
            api_status = ILLEGAL_PARAMETER;
        break;

        case XSTATUS_ERROR:
        default:
        break;
    }

    return (api_status);
}

static void DvbEventRefToMwEventRef(const DVB_EVENT_REF *p_dvb_event_ref,
                                               MW_EVENT_REF     *p_mw_event_ref)
    {
        p_mw_event_ref->event_id            = p_dvb_event_ref->event_id;
        p_mw_event_ref->original_network_id = p_dvb_event_ref->original_network_id;
        p_mw_event_ref->transport_stream_id = p_dvb_event_ref->transport_stream_id;
        p_mw_event_ref->service_id          = p_dvb_event_ref->service_id;
    }

static void MwEventRefToDvbEventRef(const MW_EVENT_REF *p_mw_event_ref,
                                              DVB_EVENT_REF     *p_dvb_event_ref)
    {
        p_dvb_event_ref->service_id             = p_mw_event_ref->service_id;
        p_dvb_event_ref->transport_stream_id    = p_mw_event_ref->transport_stream_id;
        p_dvb_event_ref->original_network_id    = p_mw_event_ref->original_network_id;
        p_dvb_event_ref->event_id               = p_mw_event_ref->event_id;
    }

