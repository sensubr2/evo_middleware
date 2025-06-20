/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_util.c
 *  \brief LPS Util
 *
 *  This module is responsible for utilities of LPS & interface to timer
 *
 *  \see lpsapi_util.h
 *  \see lps_util.h
 *
 *  $$Author: Chinnusamy R $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include <time.h>
#include <stdio.h>
#include "string.h"
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xsignup.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apirtc.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apigui.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "content_util.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef ENABLE_EMD_SUPPORT
#include "system_common.h"
#include "dp_internal.h"
#endif

/* LPS */
#include "lpsapi_util.h"
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_list.h"
#include "lps_pscadapter.h"
#include "lps_util.h"
#include "lps_debug.h"
#include "lps_xctlgser.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
#define NUMTIMERS (3)
#define END_OF_DAY (86400)
#define INVALID_TIME 0

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/
static TIMEUTIL_TIMER *f_lps_timers[NUMTIMERS];

static USHORT f_seconds_count = 0;
static USHORT f_days_count= MJD_01JAN1970;

/* This is the index of array till the timer are allocated */
static UBYTE f_previous_timer_index = 0;

/*This is the count of secs passed from the Engine boots up. it will incremented only
in Second Handler for Every TICKS sec */
static ULONG f_lps_time_from_bootup = 0;
/*This holds the previous system time from the momement box has valid system time*/
static ULONG f_lps_previous_time = INVALID_TIME;

static const USHORT f_lpsutil_iso6937_table[96]=
{
    /*0xa0*/
    0x00a0U,    0x00a1U,    0x00a2U,    0x00a3U,    0x20acU,    0x00a5U,    0xfffdU,    0x00a7U,
    0x00a4U,    0x2018U,    0x201cU,    0x00abU,    0x2190U,    0x2191U,    0x2192U,    0x2193U,
    /*0xb0*/
    0x00b0U,    0x00b1U,    0x00b2U,    0x00b3U,    0x00d7U,    0x00b5U,    0x00b6U,    0x00b7U,
    0x00f7U,    0x2019U,    0x201dU,    0x00bbU,    0x00bcU,    0x00bdU,    0x00beU,    0x00bfU,
    /*0xc0*/
    0xfffdU,    0x0300U,    0x0301U,    0x0302U,    0x0303U,    0x0304U,    0x0306U,    0x0307U,
    0x0308U,    0xfffdU,    0x030aU,    0x0327U,    0xfffdU,    0x030bU,    0x0328U,    0x030cU,
    /*0xd0*/
    0x2015U,    0x00b9U,    0x00aeU,    0x00a9U,    0x2122U,    0x266aU,    0x00acU,    0x00a6U,
    0xfffdU,    0xfffdU,    0xfffdU,    0xfffdU,    0x215bU,    0x215cU,    0x215dU,    0x215eU,
    /*0xe0*/
    0x2126U,    0x00c6U,    0x0110U,    0x00aaU,    0x0126U,    0xfffdU,    0x0132U,    0x013fU,
    0x0141U,    0x00d8U,    0x0152U,    0x00baU,    0x00deU,    0x0166U,    0x014aU,    0x0149U,
    /*0xf0*/
    0x0138U,    0x00e6U,    0x0111U,    0x00f0U,    0x0127U,    0x0131U,    0x0133U,    0x0140U,
    0x0142U,    0x00f8U,    0x0153U,    0x00dfU,    0x00feU,    0x0167U,    0x014bU,    0x00adU,
};

/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/
static LONG UpdateTimeFromBootup(void);

static STATUS ConvertToUTF8(_in_ USHORT max_length, _in_ USHORT byte_len,
                                                    _in_ const UBYTE *src,
                                                    _out_ UBYTE *dest,
                                                    _out_ ULONG *actual_length);

static ULONG ConvertISO6937ToUnicode(_in_ const UBYTE *str, _out_ ULONG *punc);

static ULONG ConvertUCSToUTF8(_in_ ULONG wc, _in_ USHORT n, _out_ UBYTE *str);

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
static void MapOriginType(_in_ ULONG gsa_origin_type,
            _out_ CONTENT_ORIGIN_TYPE* engine_origin_type);

static void MapLocatorType(_in_ CU_CONTENT_TYPE content_type,
            _out_ LOCATOR_TYPE *loc_type);

#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
/*******************************************************************************
 *                        Public Function Definition                           *
 ******************************************************************************/
/****************************************************************************************/
/*                                                                                      */
/*  Function Name : LPS_API_SecondHandler                                               */
/*  Description   : Called on every EV_TICK_SECOND .Timer should be expired after nth   */
/*                  secs ,not on  nth secs                                              */
/*                                                                                      */
/*  Parameters    : NONE                                                                */
/*  Returns       : STATUS from timer callback, or OK if no callback called.            */
/*                                                                                      */
/****************************************************************************************/
STATUS LPS_API_SecondHandler( void )
{
    UBYTE timer_index = 0;
    LONG diff_time      = 0;
    TIMEUTIL_TIMER *nexttimer = NULL;

    diff_time = UpdateTimeFromBootup();
    if (diff_time)
    {
        for ( ; timer_index < NUMTIMERS; timer_index++)
        {
            nexttimer = f_lps_timers[timer_index];
            if (nexttimer != NULL)
            {
                if (nexttimer->delay <= f_lps_time_from_bootup)
                {
                    /* The timer_proc may reset the timer,so first clear it */
                    f_lps_timers[timer_index] = NULL;
                    nexttimer->timer_proc(nexttimer);
                 }
             }
         }
        f_seconds_count += diff_time;
        if (f_seconds_count/END_OF_DAY == 1)
        {
            f_seconds_count = 0;
            f_days_count++;
        }
        LPSXCTLGSER_NotifyReminders();
    }

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
#ifdef FEATURE_PPVR_SUPPORT
    LPSDP_SecondHandler();
#endif
    PSCAdapter_SecondHandler();
#endif

    return OK;
}

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
STATUS LPS_API_UTIL_GetContentIdentifierFromProgramId(_in_ ULONG xtv_program_id, _out_ UBYTE *content_identifier)
{
    STATUS status = ERROR;
    LOCATOR locator = {0};
    if ((NULL != content_identifier) && (XPROGRAM_ID_ILLEGAL != xtv_program_id))
    {
        locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        locator.loc.xtv_prog_id = xtv_program_id;

        status =
            LPS_API_UTIL_GetContentIdentifierFromLocator(&locator, content_identifier);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 " LPS_API_UTIL_GetContentIdentifierFromProgramId", " : <Invalid Input>"));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             " LPS_API_UTIL_GetContentIdentifierFromProgramId :",
             " status = [%d]", status));

    return status;
}

STATUS LPS_API_UTIL_GetContentIdentifierFromLocator(_in_ LOCATOR* loc, _out_ UBYTE* content_identifier)
{
    UBYTE content_id[EPGE_MAX_LOCATOR_URI_LENGTH] = {0};
    STATUS status = OK;
    void *content_data = NULL;
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;
    CU_CONTENT_SOURCE content_source = CU_CONTENT_SOURCE_INVALID;
    CU_DEVICE_CONTENT_REF dev_content_ref = {0};
    CU_CONTENT_REFERENCE content_ref = {0};

    if ((NULL == loc) || NULL == content_identifier)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UTIL_GetContentIdentifierFromLocator() ",
            "<NULL input param>"));
        return ERROR;
    }

    /* Handled only for the IP and DVB event. Need to add for others */
    switch (loc->loc_type)
    {
        case LOCATOR_TYPE_DVB_EVENT:
        case LOCATOR_TYPE_DVB_REF_EVENT:
        case LOCATOR_TYPE_DVB_TS_EVENT:
        {
            content_data = &loc->loc.evt_ref;

            content_source = CU_CONTENT_SOURCE_LOCAL;
            content_type = CU_CONTENT_TYPE_LINEAR;
        }
        break;

        case LOCATOR_TYPE_IP_EVENT:
        {
            /* create the content id using program id */
#ifdef CONTENT_IDENTIFIER_IN_DECIMAL
            sprintf((char *)content_id, "programid://%u", (int)loc->loc.ip_evt_loc.programme_id);
#else
            sprintf((char *)content_id, "programid://%x", (int)loc->loc.ip_evt_loc.programme_id);
#endif /*CONTENT_IDENTIFIER_IN_DECIMAL*/

            content_ref.content_id = content_id;
            content_ref.content_instance_id = content_id;
            content_data = &content_ref;

            content_source = CU_CONTENT_SOURCE_CMDC;
            content_type = CU_CONTENT_TYPE_VOD;
        }
        break;

        case LOCATOR_TYPE_DVB_SERVICE:
        case LOCATOR_TYPE_DVB_REF_SERVICE:
        case LOCATOR_TYPE_DVB_TS_SERVICE:
        {
            content_data = &loc->loc.srv_ref;

            content_source = CU_CONTENT_SOURCE_LOCAL;
            content_type = CU_CONTENT_TYPE_SERVICE;
        }
        break;

        case LOCATOR_TYPE_XTV_EVENT:
        {
#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
            dev_content_ref.program_id = &loc->loc.xtv_prog_id;
            dev_content_ref.device_id = "me";
            content_data = &dev_content_ref;
            content_source = CU_CONTENT_SOURCE_DEVICE;
#else
            content_data = &loc->loc.xtv_prog_id;
            content_source = CU_CONTENT_SOURCE_LOCAL;
#endif
            content_type = CU_CONTENT_TYPE_PVR;
        }
        break;

        /* Not supported for thiese locators */
        case LOCATOR_TYPE_GROUP_CONTENT:
        case LOCATOR_TYPE_LINK_EVENT:
        default:
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UTIL_GetContentIdentifierFromLocator() ",
                "<not supported>"));
            status = ERROR;
        break;
    }

    if (OK == status)
    {
        status = CU_CreateContentIdentifier(content_source,
                        content_type, content_data, content_identifier,
                        EPGE_MAX_LOCATOR_URI_LENGTH);
    }

    if (OK != status)
    {
         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UTIL_GetContentIdentifierFromLocator()",
                            "<CU_CreateContentIdentifier status = %d content_identifier = %s>", status, content_identifier));
    }

    return status;
}

STATUS LPS_API_UTIL_GetLocatorFromCU(_in_ UBYTE* content_identifier, _out_ LOCATOR* loc)
{
    STATUS status = ERROR;
    UBYTE buffer[EPGE_MAX_LOCATOR_URI_LENGTH] = {0};
    void *content_data = NULL;
    ULONG buffer_length = 0;
    CU_GET_CONTENT_REF_TYPE content_ref_type = CU_GET_REF_TYPE_INVALID;
    CU_CONTENT_SOURCE content_source = CU_CONTENT_SOURCE_INVALID;

    if ((NULL == content_identifier) || (NULL == loc))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UTIL_GetLocatorFromCU() ",
            " <NULL input param>"));
        return ERROR;
    }

    strncpy((char*)loc->content_identifier, (char*)content_identifier, EPGE_MAX_LOCATOR_URI_LENGTH);
    status = LPS_API_UTIL_GetOriginTypeFromCU(content_identifier,(CONTENT_ORIGIN_TYPE*) &(loc->origin_type));
    status |= LPS_API_UTIL_GetLocatorTypeFromCU(content_identifier, (LOCATOR_TYPE*) &(loc->loc_type));
    status |= CU_GetContentSource(content_identifier, &content_source);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UTIL_GetLocatorFromCU() ",
        "<CU_GetContentSource() status = %d>", status));

    /* Do Nothing for MRDVR content and group content */
    if ((OK == status) && (loc->loc_type != LOCATOR_TYPE_GROUP_CONTENT) &&
        (loc->loc_type != LOCATOR_TYPE_LINK_EVENT) &&
        (!((loc->loc_type == LOCATOR_TYPE_XTV_EVENT) &&
        (content_source == CU_CONTENT_SOURCE_MRDVR))))
    {
        switch (loc->loc_type)
        {
            case LOCATOR_TYPE_DVB_SERVICE:
                content_ref_type = CU_GET_REF_TYPE_SERVICE_REF;
                content_data = &(loc->loc.srv_ref);
                buffer_length = sizeof(SERVICE_REF);
                break;

            case LOCATOR_TYPE_DVB_EVENT:
                content_ref_type = CU_GET_REF_TYPE_EVENT_REF;
                content_data = &(loc->loc.evt_ref);
                buffer_length = sizeof(DVB_EVENT_REF);
                break;

            case LOCATOR_TYPE_IP_EVENT:
                content_ref_type = CU_GET_REF_TYPE_CONTENT_INST_ID;
                content_data = buffer;
                buffer_length = EPGE_MAX_LOCATOR_URI_LENGTH;
                break;

            case LOCATOR_TYPE_XTV_EVENT:
                if ((content_source == CU_CONTENT_SOURCE_PPS) ||
                    (content_source == CU_CONTENT_SOURCE_LOCAL)||
                    (content_source == CU_CONTENT_SOURCE_DEVICE))
                {
                    content_ref_type = CU_GET_REF_TYPE_PROGRAM_ID;
                    content_data = &(loc->loc.xtv_prog_id);
                    buffer_length = sizeof(ULONG);
                }
                else if (content_source == CU_CONTENT_SOURCE_CMDC)
                {
                    content_ref_type = CU_GET_REF_TYPE_PVR_ITEM_ID;
                    content_data = &(loc->loc.xtv_prog_id);
                    buffer_length = sizeof(ULONG);
                }
                break;

            default:
                status = ERROR;
                break;
        }

        status = CU_GetContentReference(content_identifier,
                      content_ref_type, content_data, buffer_length);

        /* Temporarily interpreting the content id for VOD content. Waiting a solution from server for this */
        if ((OK == status) && (loc->loc_type == LOCATOR_TYPE_IP_EVENT))
        {
            /* Extract the asset id from the string. */
#ifdef CONTENT_IDENTIFIER_IN_DECIMAL
            if (strstr((char *)buffer, "programid") != NULL)
            {
                sscanf((char *)buffer, "programid://%u", (unsigned int *)(&(loc->loc.ip_evt_loc.programme_id)));
            }
            else if (strstr((char *)buffer, "P") != NULL)
            {
                sscanf((char *)buffer, "P%u", (unsigned int *)(&(loc->loc.ip_evt_loc.programme_id)));
            }
            else
            {
                sscanf((char *)buffer, "%u", (unsigned int *)(&(loc->loc.ip_evt_loc.programme_id)));
            }
#else
            if (strstr((char *)buffer, "programid") != NULL)
            {
                sscanf((char *)buffer, "programid://%x", (unsigned int *)(&(loc->loc.ip_evt_loc.programme_id)));
            }
            else if (strstr((char *)buffer, "P") != NULL)
            {
                sscanf((char *)buffer, "P%x", (unsigned int *)(&(loc->loc.ip_evt_loc.programme_id)));
            }
            else
            {
                sscanf((char *)buffer, "%x", (unsigned int *)(&(loc->loc.ip_evt_loc.programme_id)));
            }
#endif /*CONTENT_IDENTIFIER_IN_DECIMAL*/
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UTIL_GetLocatorFromCU() ",
        "<return status = %d>", status));

    return status;
}


STATUS LPS_API_UTIL_GetOriginTypeFromCU(_in_ UBYTE* content_identifier, _out_ CONTENT_ORIGIN_TYPE *origin_type)
{
    STATUS status = ERROR;
    CU_CONTENT_SOURCE gsa_origin_type = CU_CONTENT_SOURCE_LOCAL;

    if ((NULL != content_identifier) && (NULL != origin_type))
    {
        status = CU_GetContentSource(content_identifier, &gsa_origin_type);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UTIL_GetOriginTypeFromCU() ",
            "<CU_GetContentSource status = %d>", status));

        if (OK == status)
        {
            MapOriginType(gsa_origin_type, origin_type);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UTIL_GetOriginTypeFromCU() ",
                "<MapOriginType origin_type = %d>", *origin_type));
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UTIL_GetOriginTypeFromCU() ",
            "<status = %d>",status));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UTIL_GetOriginTypeFromCU() ",
        "<return status = %d>", status));
    return status;
}

STATUS LPS_API_UTIL_GetLocatorTypeFromCU(_in_ UBYTE* content_identifier, _out_ LOCATOR_TYPE *loc_type)
{
    STATUS status = ERROR;
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;

    if ((NULL == content_identifier) || (NULL == loc_type))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UTIL_GetLocatorTypeFromCU() ",
            " <NULL input param>"));
        return ERROR;
    }

    status = CU_GetContentType(content_identifier, &content_type);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UTIL_GetLocatorTypeFromCU() ",
        "<CU_GetContentType status = %d>", status));

    if (OK == status)
    {
        MapLocatorType(content_type, loc_type);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UTIL_GetLocatorTypeFromCU() ",
            " <MapLocatorType loc_type = %d>", *loc_type));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UTIL_GetLocatorTypeFromCU() ",
        "<status = %d>", status));
    return status;
}

STATUS LPS_API_UTIL_GetContentReference(_in_ LOCATOR* locator, _out_ UBYTE* content_ref, _in_ ULONG buffer_length)
{
    STATUS status = ERROR;
    CU_GET_CONTENT_REF_TYPE content_ref_type = CU_GET_REF_TYPE_INVALID;

    if ((NULL == locator) || (NULL == content_ref))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_UTIL_GetContentReference() ", "<NULL input param>"));
        return status;
    }

    switch (locator->loc_type)
    {
        /* For IP event and group content content id is refernce for both.
        hence content_ref_type is CU_GET_REF_TYPE_CONTENT_ID.
        content_ref for ip event and group content is "programid://xxxx" and
        "groupId://xxxx" respectivly*/
        case LOCATOR_TYPE_IP_EVENT:
        case LOCATOR_TYPE_GROUP_CONTENT:
            content_ref_type = CU_GET_REF_TYPE_CONTENT_ID;
            status = OK;
            break;

        /*Other locator type can be added upon requirement*/
        default:
            break;
    }
    if (status == OK)
    {
        status = CU_GetContentReference(locator->content_identifier,
                      content_ref_type, content_ref, buffer_length);
    }
    return status;
}

STATUS LPS_API_UTIL_GetContentInstanceReference(_in_ LOCATOR* locator, 
                                                _in_ CU_GET_CONTENT_REF_TYPE content_ref_type, 
                                                _in_ ULONG buffer_length, _out_ UBYTE* content_ref)
{
    STATUS status = ERROR;

    if ((NULL == locator) || (NULL == content_ref))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_UTIL_GetContentInstanceReference() ", "<NULL input param>"));
        return status;
    }

    if((locator->loc_type == LOCATOR_TYPE_IP_EVENT) ||
            (LOCATOR_TYPE_GROUP_CONTENT == locator->loc_type))
    {
        status = CU_GetContentReference(locator->content_identifier,
                      content_ref_type, content_ref, buffer_length);
    }
                  
    return status;
}
#endif

XSTATUS LPS_API_UTIL_GetGroupFromCU(_in_ UBYTE* content_identifier, _out_  UBYTE* grp_id,
                                 _in_ ULONG buffer_length)
{
   STATUS status = ERROR;
   XSTATUS xstatus = XSTATUS_ERROR;

   if ((NULL != content_identifier) && (NULL != grp_id) && buffer_length)
   {
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
      status = CU_GetContentReference(content_identifier,
                                     CU_GET_REF_TYPE_GROUP_ID,
                                     grp_id,
                                     buffer_length);
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
   }
   if (OK == status)
   {
   xstatus = XSTATUS_OK;
   }
   return xstatus;
}

XSTATUS LPS_API_UTIL_GetSeriesIdFromCU(_in_ UBYTE* content_identifier, _out_ ULONG *series_id,
                                 _in_ ULONG buffer_length)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;

    if ((NULL != content_identifier) && (NULL != series_id))
    {
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
        status = CU_GetContentReference(content_identifier,
                                        CU_GET_REF_TYPE_SERIES_ID,
                                        (void *)series_id,
                                        buffer_length);
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
    }

    if (OK == status)
    {
        xstatus = XSTATUS_OK;
    }
    return xstatus;
}

XSTATUS LPS_API_UTIL_GetSignupIdFromCU(_in_ UBYTE * content_identifier, _out_ ULONG *signup_id,
                                 _in_ ULONG buffer_length)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;

    if ((NULL != content_identifier) && (NULL != signup_id))
    {
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
        status = CU_GetContentReference(content_identifier,
                                        CU_GET_REF_TYPE_SIGNUP_ID,
                                        (void *)signup_id,
                                        buffer_length);
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
    }

    if (OK == status)
    {
        xstatus = XSTATUS_OK;
    }

    return xstatus;
}

XSTATUS LPS_API_UTIL_GetXtvProgIdFromCU(_in_ UBYTE * content_identifier, _out_ ULONG *prog_id,
                                 _in_ ULONG buffer_length)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;

    if ((NULL != content_identifier) && (NULL != prog_id))
    {
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
        status = CU_GetContentReference(content_identifier,
                                        CU_GET_REF_TYPE_PROGRAM_ID,
                                        (void *)prog_id,
                                        buffer_length);
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
    }

    if (OK == status)
    {
        xstatus = XSTATUS_OK;
    }

    return xstatus;
}


/*Utility function to change the endianess for a long*/
void LPS_API_UTIL_ChangeEndianLong(_in_out_ ULONG * data , _in_ UBYTE num_bytes)
{
#ifndef CPU_BIG_ENDIAN
    ULONG tmp32_long;

    if (data != NULL)
    {
         tmp32_long = *data;
         switch (num_bytes)
         {
         case 4:
             ((BYTE *)data)[3] = ((BYTE *)&tmp32_long)[0];
             ((BYTE *)data)[2] = ((BYTE *)&tmp32_long)[1];
             ((BYTE *)data)[1] = ((BYTE *)&tmp32_long)[2];
             ((BYTE *)data)[0] = ((BYTE *)&tmp32_long)[3];
              break;

         case 3:
            ((BYTE *)data)[3] = 0;
            ((BYTE *)data)[2] = ((BYTE *)&tmp32_long)[0];
            ((BYTE *)data)[1] = ((BYTE *)&tmp32_long)[1];
            ((BYTE *)data)[0] = ((BYTE *)&tmp32_long)[2];
            break;

         default:
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_UTIL_ChangeEndianLong ",
                        "[wrong num_byte = %d ] ",num_bytes));
            break;
         }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "LPS_API_UTIL_ChangeEndianLong ",
                    "Data pointer is NULL!!"));
    }
#endif
}

/*Utility function to change the endianess for a short*/
void LPS_API_UTIL_ChangeEndianShort(_in_out_ USHORT * data)
{
#ifndef CPU_BIG_ENDIAN
     USHORT tmp32_long;

    if (data != NULL)
    {
        tmp32_long = *data;
        ((char *)data)[1] = ((char *)&tmp32_long)[0];
        ((char *)data)[0] = ((char *)&tmp32_long)[1];
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "LPS_API_UTIL_ChangeEndianShort ",
                    "Data pointer is NULL!!"));
    }
#endif
}

/*YEAR MONTH DATE TO JULIEN DATE FORMAT*/
void
    LPS_API_UTIL_YMDToModJulienDate ( _out_ USHORT *local_mjd, _in_ USHORT year, _in_ UBYTE month, _in_ UBYTE day )
{
    UBYTE L;

    if( month == 0 || month == 1 )
    {
        L = 1;
    }
    else
    {
        L = 0;
    }
    *local_mjd =  14956 + day;
    *local_mjd +=(USHORT) ( ((year - L) * 36525 ) / 100 );
    *local_mjd +=(USHORT) ( ((month + 2 + (L * 12)) * 306001 ) / 10000 ) ;
}

/* @brief : Convert BCD to decimal */
ULONG LPS_API_UTIL_ConvertBCDtoDecimal(ULONG bcd_value)
{
    ULONG accumulator = 0;
    ULONG pow_10 = 1;    /* first power of ten */

    while (bcd_value > 0)
    {
        accumulator += (bcd_value & 0xF) * pow_10;
        bcd_value >>= 4; /* next nibble */
        pow_10 *= 10;    /* next power of ten */
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_ConvertBCDtoDecimal ",
             "[ _in_ bcd_value = %d accumulator = %d ] ", bcd_value, accumulator));

    /* return calculated result */
    return(accumulator);
}

/*******************************************************************************
 *                        Internal Function Definition                         *
 ******************************************************************************/
STATUS LPS_UTIL_EqualLocator(_in_ LOCATOR *loc_1, _in_ LOCATOR *loc_2,
    BOOLEAN *is_equal)
{
    STATUS status = OK;

    if((loc_1 == NULL) || (loc_2 == NULL) || (is_equal == NULL))
    {
        return ERROR;
    }

    *is_equal = FALSE;

    if( (loc_1->loc_type == loc_2->loc_type) &&
    (loc_1->origin_type == loc_2->origin_type))
    {
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
    /* Compare only the content Identifier's of the locators, if both the locators under
    comparision has content identifier's otherwise dont compare content identifier's */
        if ((loc_1->content_identifier[0] != '\0') && (loc_2->content_identifier[0] != '\0'))
        {
            /* Compare the content Identifier's of the locators. */
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_EqualLocator: ",
                "loc_1->content_identifier = [%s], loc_2->content_identifier = [%s]",
            loc_1->content_identifier, loc_2->content_identifier));

            if (strncmp((const char*)loc_1->content_identifier, (const char*)loc_2->content_identifier,
            EPGE_MAX_LOCATOR_URI_LENGTH) == 0)
            {
                *is_equal = TRUE;
            }
        }
        else
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
        {
            switch(loc_1->loc_type)
            {
                case LOCATOR_TYPE_DVB_SERVICE:
                case LOCATOR_TYPE_DVB_REF_SERVICE:
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_EqualLocator ",
                    "[LOCATOR_TYPE_DVB_SERVICE]"));
                *is_equal = LPS_UTIL_CompareDVBServiceRef(&(loc_1->loc.srv_ref),&(loc_2->loc.srv_ref));
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_EqualLocator ",
                    "loc1[%d %d %d] loc2[%d %d %d]",loc_1->loc.srv_ref.original_network_id,
                    loc_1->loc.srv_ref.transport_stream_id,loc_1->loc.srv_ref.service_id,
                    loc_2->loc.srv_ref.original_network_id,loc_2->loc.srv_ref.transport_stream_id,
                    loc_2->loc.srv_ref.service_id));
                break;

                case LOCATOR_TYPE_DVB_EVENT:
                case LOCATOR_TYPE_DVB_REF_EVENT:
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_EqualLocator ",
                    "[LOCATOR_TYPE_DVB_EVENT]"));
                *is_equal = LPS_UTIL_CompareDVBEventRef(&(loc_1->loc.evt_ref),&(loc_2->loc.evt_ref));
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_EqualLocator ",
                    "loc1[%d %d %d %d] loc2[%d %d %d %d]",loc_1->loc.evt_ref.event_id,
                    loc_1->loc.evt_ref.original_network_id,loc_1->loc.evt_ref.service_id,
                    loc_1->loc.evt_ref.transport_stream_id,loc_2->loc.evt_ref.event_id,
                    loc_2->loc.evt_ref.original_network_id,loc_2->loc.evt_ref.service_id,
                    loc_2->loc.evt_ref.transport_stream_id));
                break;

                case LOCATOR_TYPE_XTV_EVENT:
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_EqualLocator ",
                    "[LOCATOR_TYPE_XTV_EVENT]"));
                *is_equal =
                (BOOLEAN)((loc_1->loc.xtv_prog_id == loc_2->loc.xtv_prog_id));
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_EqualLocator ",
                    "loc1[%d] loc2[%d]",loc_1->loc.xtv_prog_id,loc_2->loc.xtv_prog_id));
                break;
                case LOCATOR_TYPE_IP_EVENT:
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_EqualLocator ",
                    "[LOCATOR_TYPE_IP_EVENT]"));
                *is_equal =
                (BOOLEAN)((loc_1->loc.ip_evt_loc.catalogue_id == loc_2->loc.ip_evt_loc.catalogue_id) &&
                (loc_1->loc.ip_evt_loc.programme_id == loc_2->loc.ip_evt_loc.programme_id) &&
                (loc_1->loc.ip_evt_loc.group_programme_id == loc_2->loc.ip_evt_loc.group_programme_id));
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_EqualLocator ",
                    "loc1[%d %d %d ] loc2[%d %d %d ]",loc_1->loc.ip_evt_loc.catalogue_id,loc_1->loc.ip_evt_loc.programme_id,loc_1->loc.ip_evt_loc.group_programme_id,loc_2->loc.ip_evt_loc.catalogue_id,loc_2->loc.ip_evt_loc.programme_id,loc_2->loc.ip_evt_loc.group_programme_id));
                break;
                /* Add the Other Locator type implementation */

                default:
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_UTIL_EqualLocator ",
                    "Unknown Loc Type = %ul",loc_1->loc_type));
                break;
            }
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_EqualLocator ",
        "*is_equal = %d ",*is_equal));

    return status;
}

/* Service compare between two SERVICE_REF */
BOOLEAN LPS_UTIL_CompareDVBServiceRef(_in_ SERVICE_REF *first_srv_ref,
    _in_ SERVICE_REF *second_srv_ref)
{
    BOOLEAN                 ret                     = FALSE         ;

    if((first_srv_ref->original_network_id == second_srv_ref->original_network_id)  &&
        (first_srv_ref->transport_stream_id == second_srv_ref->transport_stream_id) &&
        (first_srv_ref->service_id == second_srv_ref->service_id))
    {
        ret = TRUE;
    }

    return ret;
}

/* Event Compare between two DVB_EVENT_REF */
BOOLEAN LPS_UTIL_CompareDVBEventRef(_in_ DVB_EVENT_REF *first_evt_ref,
    _in_ DVB_EVENT_REF *second_ev_ref)
{
    BOOLEAN                 ret                     = FALSE         ;

    if( (first_evt_ref->original_network_id == second_ev_ref->original_network_id)  &&
    (first_evt_ref->transport_stream_id == second_ev_ref->transport_stream_id)  &&
    (first_evt_ref->service_id == second_ev_ref->service_id)                    &&
    (first_evt_ref->event_id == second_ev_ref->event_id))
    {
        ret = TRUE;
    }

    return ret;
}

void LPS_UTIL_GetServiceLocatorFromEventLocator(_in_ LOCATOR *loc, _out_ LOCATOR *srv_loc)
{
    ((srv_loc->loc).srv_ref).service_id          = ((loc->loc).evt_ref).service_id           ;
    ((srv_loc->loc).srv_ref).transport_stream_id = ((loc->loc).evt_ref).transport_stream_id  ;
    ((srv_loc->loc).srv_ref).original_network_id = ((loc->loc).evt_ref).original_network_id  ;
    /* Service locator cannot be LOCATOR_CACHE_TYPE_DVB_EVENT_SEARCHED_OOB.
      * ULive00751453 - Oslo-STB does not tune to booked event when reminder is set from Event genre grid. */
    if (loc->extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_EVENT_SEARCHED_OOB)
    {
        srv_loc->extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_SI;
    }
    else
    {
        srv_loc->extra_info.cache_info.cache_type = loc->extra_info.cache_info.cache_type;
    }
    srv_loc->extra_info.cache_info.cache_index = loc->extra_info.cache_info.cache_index;

    if(loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
    {
        srv_loc->loc_type = LOCATOR_TYPE_DVB_SERVICE;
    }
    else if(loc->loc_type == LOCATOR_TYPE_DVB_TS_EVENT)
    {
        srv_loc->loc_type = LOCATOR_TYPE_DVB_REF_SERVICE ;
    }
}

/* Function to check whether the event with given Start Time & duration is expired. */
BOOLEAN
 LPS_UTIL_IsEventExpired(_in_ NDS_TIME *event_start_time, _in_ ULONG event_duration)
 {
     BOOLEAN is_event_expired = FALSE;
     NDS_TIME current_time = {0};
     NDS_TIME event_end_time = {0};
     LONG diff_in_sec = 0;

     LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_UTIL_IsEventExpired()", "Entry"));

     event_end_time = *event_start_time;
     APIAddSecondsToNdsTime(&event_end_time, event_duration);

     APIGetUtcNdsCurrentTime(&current_time);

     diff_in_sec = LPS_TIMEUTIL_Diff(current_time, event_end_time);

     if(diff_in_sec > 0 )
     {
         is_event_expired = TRUE;
     }

     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_IsEventExpired(): ",
        "Event End Time is [%d, %ld] (mjd, mutc) and Current Time is [%d, %ld] (mjd, mutc).  is_event_expired [%d]",
        event_end_time.mjd, event_end_time.mutc, current_time.mjd, current_time.mutc, is_event_expired));

     return is_event_expired;
 }

STATUS
    LPS_UTIL_GetServiceReferenceFromLocator(_in_ LOCATOR *locator, _out_ SERVICE_REF *serv_ref)
    {
        STATUS status = ERROR;

        if( (locator->loc_type == LOCATOR_TYPE_DVB_SERVICE)     ||
            (locator->loc_type == LOCATOR_TYPE_DVB_TS_SERVICE) )
        {
            *serv_ref = locator->loc.srv_ref;
            status = OK;
        }
        else if(locator->loc_type== LOCATOR_TYPE_DVB_EVENT)
        {
            serv_ref->original_network_id = locator->loc.evt_ref.original_network_id;
            serv_ref->transport_stream_id = locator->loc.evt_ref.transport_stream_id;
            serv_ref->service_id = locator->loc.evt_ref.service_id;
            status = OK;
        }
        else if(locator->loc_type == LOCATOR_TYPE_DVB_TS_EVENT)
        {
            serv_ref->original_network_id = locator->extra_info.ts_evt_ref.original_network_id;
            serv_ref->transport_stream_id = locator->extra_info.ts_evt_ref.transport_stream_id;
            serv_ref->service_id = locator->extra_info.ts_evt_ref.service_id;
            status = OK;
        }
        else if(locator->loc_type == LOCATOR_TYPE_IP_EVENT)
        {
            serv_ref->original_network_id = 0xF0;
            serv_ref->transport_stream_id = locator->extra_info.ts_evt_ref.transport_stream_id;
            serv_ref->service_id = locator->extra_info.ts_evt_ref.service_id;
            status = OK;
        }

        return status;
}

STATUS
    LPS_UTIL_GetCurrentUTCTimeAsLong(_out_ ULONG *ansi_time)
    {
        STATUS          status          = ERROR         ;
        NDS_TIME        nds_time        = {0}           ;
/*        LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPS_UTIL_GetCurrentUTCTimeAsLong", "Entry"));*/

        if(ansi_time != NULL)
        {
            LPS_UTIL_GetUtcNdsCurrentTime(&nds_time);

            status = APINdsTimeToAnsiTimeType(&nds_time, ansi_time);
/*            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_GetCurrentUTCTimeAsLong ",*/
/*                "[APINdsTimeToAnsiTimeType status = %d ansi_time = %d] ",status, *ansi_time));*/
        }
/*        LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPS_UTIL_GetCurrentUTCTimeAsLong ",*/
/*            "Exit status = %d", status));*/
        return status;
    }

/* Determine whether time from core is available */
BOOLEAN
    LPS_UTIL_IsSystemTimeAvailable(void)
    {
        STATUS      status      = ERROR;
        NDS_TIME    nds_time    = {0};
        static BOOLEAN      available   = FALSE;

        /* ULive00885851 : Core api need not be called for every time. Once the system time is available
           further request for system time is going to be true always*/
        if (available == FALSE)
        {
        status = APIGetUtcNdsCurrentTime(&nds_time);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_IsSystemTimeAvailable ",
            "[APIGetUtcNdsCurrentTime status = %d] ",status));
        if(status == OK)
        {
            available = TRUE;
        }
        }

        return available;
    }


STATUS LPS_UTIL_ConvertAnsiTimeToAnsiTM(_in_ ULONG ansi_time, _out_ ANSI_TIME *ansi_tm)
{
    STATUS          status          = ERROR         ;
    NDS_TIME        nds_time        = {0}           ;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_ConvertAnsiTimeToAnsiTM ",
        "[ansi_time = %d ]", ansi_time));

    status = APIAnsiTimeTypeToNdsTime(&ansi_time, &nds_time);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_ConvertAnsiTimeToAnsiTM ",
        "[APIAnsiTimeTypeToNdsTime status = %d] ", status));

    status = APIConvertNdsTimeToAnsiTime(&nds_time, (struct tm *)ansi_tm);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_ConvertAnsiTimeToAnsiTM ",
        "[APIAnsiTimeTypeToNdsTime status = %d] ", status));

    return status;
}

BOOLEAN LPS_UTIL_ConvertUlongToByteArray(_in_ ULONG in_data,
                                         _in_ ULONG max_len,
                                         _out_ UBYTE *buff,
                                         _out_ UBYTE *copied_len)
{
    BYTE indx = 0;
    BOOLEAN converted = FALSE;

    if ((buff == NULL) || (copied_len == NULL) || (in_data == 0) || (max_len == 0))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_UTIL_ConvertUlongToByteArray ", "Invalid parameters"));
        return converted;
    }

    for (indx = 3; indx >= 0; indx--)
    {
        if (((in_data) >> (indx * 8)) || (converted == TRUE))
        {
            buff[*copied_len] = (in_data) >> (indx * 8);
            converted = TRUE;
            (*copied_len)++;
         }
    }
    buff[*copied_len] = '\0';

    return converted;
}

void LPS_UTIL_GetUlongFromByteArray(_in_ UBYTE *in_buffer,
                                    _in_ USHORT num_bytes,
                                    _in_out_ ULONG *data)
{
    int indx = 0;
    ULONG temp32_long = 0;

    if (in_buffer != NULL)
    {
        /* Create the little endian data. */
        for (indx = 0; indx < num_bytes; indx++)
        {
            temp32_long = ((temp32_long << 8) | in_buffer[indx]);
        }
    }
    *data = temp32_long;
}

STATUS LPS_UTIL_ConvertDelimiterToUTF8(_in_ USHORT buffer_size,
                                       _in_ UBYTE byte_len,
                                       _out_ ULONG *string_length,
                                       _in_out_ UBYTE *buffer)
{
    STATUS status = ERROR;
    UBYTE *source = NULL;
    UBYTE *destination = buffer;
    UBYTE *temp = NULL;
    USHORT byte_index = 0U;

    if ((buffer == NULL) || (string_length == NULL))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_UTIL_ConvertDelimiterToUTF8 ",
            "Invalid parameter"));
        return status;
    }

    temp = (UBYTE *)APIMalloc(byte_len);

    if (temp != NULL)
    {
        while (byte_index < byte_len)
        {
            if ((buffer[byte_index] > 0xc0U) && (buffer[byte_index] <= 0xcfU))
            {
                temp[byte_index] = buffer[byte_index + 1U];
                temp[byte_index + 1U] = buffer[byte_index];
                byte_index += 2U;
            }
            else
            {
                temp[byte_index] = buffer[byte_index];
                byte_index++;
            }
        }
        source = temp;

        status = ConvertToUTF8(buffer_size, byte_len, source, destination, string_length);
        APIFree(temp);
    }

    return status;
}

void LPS_UTIL_GetUtcNdsCurrentTime(NDS_TIME *nds_time)
{

    STATUS status = ERROR;
    status = APIGetUtcNdsCurrentTime(nds_time);
/*    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_UTIL_GetUtcNdsCurrentTime ",*/
/*        "[APIGetUtcNdsCurrentTime status= %d] ",status));*/
    if (status != OK)
    {
        nds_time->mjd  = f_days_count;
        nds_time->mutc = f_seconds_count;
    }
}

LONG LPS_TIMEUTIL_Diff(_in_ NDS_TIME time1, _in_ NDS_TIME time2)
{
    LONG            difference          = 0             ;
    ULONG           time_ansi_1         = 0             ;
    ULONG           time_ansi_2         = 0             ;
    STATUS          status              = ERROR  ;

    status = APINdsTimeToAnsiTimeType(&time1, &time_ansi_1);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_TIMEUTIL_Diff ",
    "[APINdsTimeToAnsiTimeType status = %d] ",status));

    status = APINdsTimeToAnsiTimeType(&time2, &time_ansi_2);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_TIMEUTIL_Diff ",
    "[APINdsTimeToAnsiTimeType status = %d]",status));

    /*  calculation of difference done in two steps to force conversion from */
    /*  unsigned to signed */

    difference = (LONG)time_ansi_1 - (LONG)time_ansi_2;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_TIMEUTIL_Diff ",
    "[difference= %d] ",difference));

    return difference;
}

/*******************************************************************************
 *
 *  Function Name : LPS_TIMEUTIL_SetTimer
 *  Description   : Engine Api to set the Timer . If the same timer is used ,
 *                   old timer will be replaced by the new one .
 *
 *  Parameters    : timer : The timer to set
 *  Returns       : OK, ERROR
 *
 ******************************************************************************/
STATUS LPS_TIMEUTIL_SetTimer(TIMEUTIL_TIMER *timer)
{
    STATUS status = ERROR;
    UBYTE timer_index = 0;

    if (!timer || !timer->timer_proc)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_TIMEUTIL_SetTimer ",
            "timer pointer is NULL"));
        return status;
    }
    /*  if this timer is currently set,use it */
    for ( ; timer_index < NUMTIMERS; timer_index++)
    {
        if (f_lps_timers[timer_index] == timer)
        {
            break;
        }
    }

    /*  if not,just find an empty timer slot */
    if (timer_index >= NUMTIMERS)
    {
        timer_index = f_previous_timer_index;
        do
        {
            timer_index = ( timer_index + 1 ) % NUMTIMERS;
            if (f_lps_timers[timer_index] == NULL)
            {
                /* ULive00885851 : The 'f_lps_time_from_bootup' has to be updated with the system time
                   before setting any timer*/
                UpdateTimeFromBootup();
                timer->delay += f_lps_time_from_bootup;
                f_lps_timers[timer_index] = timer;
                f_previous_timer_index = timer_index;
                status = OK;
            }
        } while(timer_index != f_previous_timer_index);
    }
    else
    {
        timer->delay += f_lps_time_from_bootup;
        f_lps_timers[timer_index] = timer;
        status = OK;
    }

    if (status == ERROR)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_TIMEUTIL_SetTimer ",
            " Set timer Failed!!!"));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_TIMEUTIL_SetTimer ",
        "[status = %d ] ",status));
    return status;
}


/*******************************************************************************
 *
 *  Function Name : LPS_TIMEUTIL_ClearTimer
 *  Description   : The timer to clear
 *
 *  Parameters    : timer :
 *  Changes       : f_lps_timers
 *  Returns       : OK, ERROR
 *
 ******************************************************************************/
STATUS LPS_TIMEUTIL_ClearTimer(TIMEUTIL_TIMER *timer)
{
    UBYTE timer_index = 0;
    STATUS status = ERROR;

    for ( ; timer_index < NUMTIMERS; timer_index++)
    {
        if (f_lps_timers[timer_index] == timer)
        {
            f_lps_timers[timer_index] = NULL;
            status = OK;
            break;
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_TIMEUTIL_ClearTimer ",
        "[status = %d ]",status));
    return status;
}

/* Checks whether given UTC time is lesser that current UTC time */
BOOLEAN LPS_TIMEUTIL_IsTimeExpired(_in_ ULONG ansi_time)
{
    NDS_TIME      current_time          = {0};
    NDS_TIME      exp_nds_time   = {0};
    XBOOL         is_time_expired     = FALSE;

    APIGetUtcNdsCurrentTime(&current_time);
    APIAnsiTimeTypeToNdsTime(&ansi_time, &exp_nds_time);

    if(LPS_TIMEUTIL_Diff(current_time, exp_nds_time) > 0)
    {
        is_time_expired = TRUE;
    }

    return is_time_expired;
}

XTV_EVENT_RECORD_STATUS
LPS_UTIL_GetXTVEventRecordStatusFromParams(
                            _in_ XCONTENT_STATUS content_status,
                            _in_ XRECORD_BOOKING_STATUS  xrecord_booking_status,
                            _in_ XBOOL                   is_failed)
{
    XTV_EVENT_RECORD_STATUS record_status = XTV_EVENT_RECORD_STATUS_UNKNOWN;
    if (is_failed == XFALSE)
    {
        switch(xrecord_booking_status)
        {
            case E_XRECORD_BOOKING_STATUS_TO_RECORD:
            case E_XRECORD_BOOKING_STATUS_STARTING_RECORD:

                if (content_status == E_XCONTENT_STATUS_NO_CONTENT)
                {
                    record_status = XTV_EVENT_RECORD_STATUS_RECORD;
                }
                else if (content_status == E_XCONTENT_STATUS_ALL)
                {
                    record_status = XTV_EVENT_RECORD_STATUS_RECORDED;
                }
                else if (content_status == E_XCONTENT_STATUS_PARTIAL)
                {
                    record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
                }
                break;

            case E_XRECORD_BOOKING_STATUS_RECORDING:
            case E_XRECORD_BOOKING_STATUS_ENDING_RECORD:

                if (content_status == E_XCONTENT_STATUS_ALL)
                {
                    record_status = XTV_EVENT_RECORD_STATUS_RECORDING;
                }
                else  if (content_status == E_XCONTENT_STATUS_PARTIAL)
                {
                    record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDING;
                }
                break;

            case E_XRECORD_BOOKING_STATUS_ENDED:

                if (content_status == E_XCONTENT_STATUS_ALL)
                {
                    record_status = XTV_EVENT_RECORD_STATUS_RECORDED;
                }
                else  if (content_status == E_XCONTENT_STATUS_PARTIAL)
                {
                    record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
                }
                break;

            default:
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "GetXTVEventRecordStatus",
                    "Unknown Type xrecord_booking_status = %d", xrecord_booking_status));
                break;
        }
    }
    else
    {
        if ((xrecord_booking_status == E_XRECORD_BOOKING_STATUS_TO_RECORD)        ||
            (xrecord_booking_status == E_XRECORD_BOOKING_STATUS_STARTING_RECORD)  ||
            (xrecord_booking_status == E_XRECORD_BOOKING_STATUS_ENDED))
        {
            if (content_status == E_XCONTENT_STATUS_NO_CONTENT)
            {
                record_status = XTV_EVENT_RECORD_STATUS_FAILED;
            }
        }
    }
    return record_status;
}

XULONG LPS_API_UTIL_GetXTVEventBookingTypeFromParams( _in_ XULONG xbooking_type,
                                                      _in_ XBOOL is_remind,
                                                      _in_ XBOOL is_record,
                                                      _in_ XBOOL is_manual,
                                                      _in_ XBOOL is_download,
                                                      _in_ XBOOL is_auto_tune)
{
    XULONG booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    /* Record Booking */
    if( is_record == XTRUE)
    {
        if(is_manual == XTRUE)
        {
            booking_type = XTV_BOOKING_TYPE_MANUAL_RECORD;
        }
        else
        {
            if((xbooking_type & F_XBOOKING_TYPE_SERIES) == F_XBOOKING_TYPE_SERIES &&
                (xbooking_type & F_XBOOKING_TYPE_RECURRING) == F_XBOOKING_TYPE_RECURRING)
            {
                booking_type = XTV_BOOKING_TYPE_SERIES;
            }
#ifdef FEATURE_REMOTE_BOOKING
            /* F_XBOOKING_TYPE_REMBOOK is supported on XTV 1.4.9.5 stream onwards. */
            else if((xbooking_type & F_XBOOKING_TYPE_REMBOOK) == F_XBOOKING_TYPE_REMBOOK)
            {
                booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD;
            }
#endif /* FEATURE_REMOTE_BOOKING */
            else if((xbooking_type & F_XBOOKING_TYPE_EXPLICIT) == F_XBOOKING_TYPE_EXPLICIT)
            {
                booking_type = XTV_BOOKING_TYPE_SCHEDULE_RECORD;
            }
            else if((xbooking_type & F_XBOOKING_TYPE_PUSH) == F_XBOOKING_TYPE_PUSH)
            {
                booking_type = XTV_BOOKING_TYPE_XPUSH;
            }
        }
    }

    /* Remind Booking */
    if(is_remind == XTRUE)
    {
        booking_type = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
        if(is_auto_tune == XTRUE)
        {
            booking_type = XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND;
        }
#ifdef FEATURE_REMOTE_BOOKING
        if((xbooking_type & F_XBOOKING_TYPE_REMBOOK) == F_XBOOKING_TYPE_REMBOOK)
        {
            booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND;
        }
#endif /* FEATURE_REMOTE_BOOKING */
    }

    if(is_download == XTRUE)
    {
        if ((xbooking_type & F_XBOOKING_TYPE_REMBOOK) == F_XBOOKING_TYPE_REMBOOK)
        {
            booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD;
        }
        else
        {
            booking_type = XTV_BOOKING_TYPE_CONTENT_DOWNLOAD;
        }
    }
    return booking_type;
}

XSTATUS LPS_API_UTIL_GetSeriesId(_in_ LOCATOR *xtv_locator, _out_ XULONG *series_id)
{
    XSTATUS     xstatus = XSTATUS_ERROR;
#ifndef FEATURE_PPVR_SUPPORT
    XCATHANDLE  catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_locator, &program_handle);
    xstatus |= LPSXCTLGSER_GetSeriesID(catalog_handle, program_handle, series_id);
#else
    xstatus = LPSDP_GetSeriesID((xtv_locator->loc).xtv_prog_id, series_id);
#endif /* FEATURE_PPVR_SUPPORT */

    return xstatus;
}

/*******************************************************************************
 *                        static Function Definition                           *
 *******************************************************************************/
static LONG UpdateTimeFromBootup(void)
{
    ULONG   curr_time       = 0;
    LONG    diff_time       = 1;    /* default 1 Sec */

    if (LPS_UTIL_IsSystemTimeAvailable())
    {
        if (f_lps_previous_time == INVALID_TIME)
        {
            LPS_UTIL_GetCurrentUTCTimeAsLong(&f_lps_previous_time);
            f_lps_time_from_bootup++;
        }
        else
        {
           LPS_UTIL_GetCurrentUTCTimeAsLong(&curr_time);
           diff_time = (LONG)curr_time - (LONG)f_lps_previous_time;
           if (diff_time)
           {
                f_lps_time_from_bootup += diff_time;
                f_lps_previous_time = curr_time;
           }
        }
    }
    else
    {
        f_lps_time_from_bootup++;
    }
    return diff_time;
}

/* Convert to UTF8 format */
static STATUS ConvertToUTF8(_in_ USHORT max_length, _in_ USHORT byte_len,
                                                    _in_ const UBYTE *src,
                                                    _out_ UBYTE *dest,
                                                    _out_ ULONG *actual_length)
{
    USHORT s_index = 0U, d_index = 0U;
    USHORT srcbytes = 0U, destbytes = 0U;
    ULONG rv1 = 0U, rv2 = 0U;
    ULONG wc;

    srcbytes = byte_len;
    destbytes = max_length;

    /*In while loop we will just get corresponding Unicode character
     and convert it to UTF8 format.*/
    while(( s_index < byte_len) && (d_index < max_length))
    {
        rv1 = ConvertISO6937ToUnicode(&src[s_index], &wc);

        if ( rv1 != ERROR )
        {
            s_index += rv1;
            rv2 = ConvertUCSToUTF8(wc, destbytes, &dest[d_index]);

            if (rv2 != ERROR )
            {
                d_index += rv2;
            }
            else
            {
                break;
            }
        }
        else
        {
            break;
        }

        srcbytes = (byte_len - s_index);
        destbytes = (max_length - d_index);
    }

    *actual_length = d_index;
    return OK;
}

/* Convert iso6937 to unicode */
static ULONG ConvertISO6937ToUnicode(_in_ const UBYTE *str, _out_ ULONG *punc)
{
    UBYTE c = *str;
    USHORT wc;

    if( c < 0xa0U )
    {
        *punc = (USHORT)c;
        return 1U;
    }
    else
    {
        wc = (USHORT)f_lpsutil_iso6937_table[c-0xa0U];
        if( wc != 0xfffdU)
        {
            *punc = (ULONG)wc;
            return 1U;
        }
    }
    return ERROR;
}

/* Convert Unicode character set to UTF8 */
static ULONG ConvertUCSToUTF8(_in_ ULONG wc, _in_ USHORT n, _out_ UBYTE *str)
{
    USHORT count;

    if( wc < 0x80U)
    {
        count = 1U;
    }
    else if( wc < 0x800U)
    {
        count = 2U;
    }
    else if( wc < 0x10000U)
    {
        count = 3U;
    }
    else
    {
        return ERROR;
    }

    if( n < count )
    {
        return ERROR;
    }

    switch( count )
    {
        case 3:
                str[2] = (UBYTE)(0x80U | ( wc & 0x3fU));
                wc = wc >> 6U;
                wc |= 0x800U;
                str[1] = (UBYTE)(0x80U | ( wc & 0x3fU));
                wc = wc >> 6U;
                wc |= 0xc0U;
                str[0] = (UBYTE)wc;
                break;
        case 2:
                str[1] = (UBYTE)(0x80U | ( wc & 0x3fU));
                wc = wc >> 6U;
                wc |= 0xc0U;
                str[0] = (UBYTE)wc;
                break;
        case 1:
                str[0] = (UBYTE)wc;
                break;
        default:
                break;

    }
    return count;
}

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
static void MapLocatorType(_in_ CU_CONTENT_TYPE cu_locator_type, _out_ LOCATOR_TYPE *loc_type)
{
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MapLocatorType: ",
        "cu_locator_type = %ld", cu_locator_type));
    switch (cu_locator_type)
    {
        case CU_CONTENT_TYPE_SERVICE:
        {
            *loc_type = LOCATOR_TYPE_DVB_SERVICE;
        }
        break;

        case CU_CONTENT_TYPE_LINEAR:
        {
            *loc_type = LOCATOR_TYPE_DVB_EVENT;
        }
        break;

        case CU_CONTENT_TYPE_PVR:
        {
            *loc_type = LOCATOR_TYPE_XTV_EVENT;
        }
        break;

        case CU_CONTENT_TYPE_VOD:
        {
            *loc_type = LOCATOR_TYPE_IP_EVENT;
        }
        break;

        case CU_CONTENT_TYPE_DLNA:
        {
            *loc_type = LOCATOR_TYPE_HND_OBJECT;
        }
        break;

        case CU_CONTENT_TYPE_GROUP:
        {
            *loc_type = LOCATOR_TYPE_GROUP_CONTENT;
        }
        break;

        case CU_CONTENT_TYPE_LINK:
        {
            *loc_type = LOCATOR_TYPE_LINK_EVENT;
        }
        break;

        default:
            *loc_type = LOCATOR_TYPE_UNKNOWN;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "MapLocatorType() ",
                "<Unhandled Locator type>"));
        break;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MapLocatorType() ",
        "<locator type = %d>", *loc_type));
}

static void MapOriginType(_in_ ULONG origin_type,
    _out_ CONTENT_ORIGIN_TYPE* engine_origin_type)
{
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MapOriginType: ",
        "origin_type = %ld", origin_type));

    switch(origin_type)
    {
        case CU_CONTENT_SOURCE_INVALID:
        case CU_CONTENT_SOURCE_MAX:
        case CU_CONTENT_SOURCE_LOCAL:
        case CU_CONTENT_SOURCE_DEVICE:
            *engine_origin_type = ORIGIN_TYPE_LOCAL;
            break;

        case CU_CONTENT_SOURCE_HN:
        case CU_CONTENT_SOURCE_MRDVR:
            *engine_origin_type = ORIGIN_TYPE_HOME_NETWORK;
            break;

        case CU_CONTENT_SOURCE_CMDC:
        case CU_CONTENT_SOURCE_PPS:
            *engine_origin_type = ORIGIN_TYPE_REMOTE_NETWORK;
            break;
        default:
            *engine_origin_type = ORIGIN_TYPE_LOCAL;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "MapOriginType: ",
                "Unhandled origin type!"));
            break;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MapOriginType() ",
        "<origin type = %d>", *engine_origin_type));
}

#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */

