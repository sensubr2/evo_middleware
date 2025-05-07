/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : DVBSI: API Section.
*  File Name           : apisectn.c
*  Author              : Jason Cui
*  Originated          : 24-Jun-2013
*
*  Description         :
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "xtvtypes.h"
#include "tv_core.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apiinit.h"
#include "apisectn.h"

/* Intermodule includes */
#include "database.h"
#include "sienq.h"
#include "enqutils.h"
#include "si_nq.h"
#include "dvb.h"
#include "coredbg.h"
#include "core_cfg.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "apit_int.h"

#define GENERATE_UNIQUE_HANDLE(a,b)     \
{                                       \
    a++;                                \
    if ( a == 0 )                       \
    {                                   \
        a++;                            \
    }                                   \
    b = (TAG)a;                         \
}

/*********************************************************************
 * Function: APIStartSectionFiltering

 ************************************************************************/
 /*!
 *
 * \brief      This API is called by the application to start a section
 *             filtering.
 *
 * \param[in]  FILTER_PARAMS        Filter parameters to acquire the required
 *                                  section(s). Refer to #FILTER_PARAMS
 *             FILTER_TYPE          type of filtering. refer to #FILTER_TYPE
 *             REQUEST_NOTIFICATION callback function for notifications.
 *
 * \param[out] TAG Handle for all future references
 *
 * \return     ILLEGAL_PARAMETER = one or more params are invalid
 *             OK                = when the request is successful.
 *             ERROR             = some error occured, request failed
 *
 *********************************************************************/
STATUS APIStartSectionFiltering(TAG *tag, FILTER_PARAMS *filter_params, FILTER_TYPE type, REQUEST_NOTIFICATION cb_fn)
{
    static ULONG filter_counter = 0;  /* static variable to generate unique handle for the entire box session. */
    STATUS status = ERROR;
    STATUS api_status = ILLEGAL_PARAMETER;
    DBM_PL_START_SECTION_ACQUISITION payload = {0};
    ULONG ret_ev;
    DBM_PL_SYNC_RETURN ret_pl;

    if ( ( tag != NULL ) && (filter_params != NULL ) && ( type <= FILTER_TYPE_RING ) && ( cb_fn != NULL ) )
    {
        GENERATE_UNIQUE_HANDLE(filter_counter,payload.tag);

        memcpy(payload.filter_params.value, filter_params->value, 12);
        memcpy(payload.filter_params.mask, filter_params->mask, 12);
        memcpy(payload.filter_params.mode, filter_params->mode, 12);
        payload.filter_params.timeout = filter_params->timeout;
        payload.filter_params.pid = filter_params->pid;
        payload.cb_fn = cb_fn;

        if( type == FILTER_TYPE_SIMPLE)
        {
            payload.filter_params.num_of_sections = 1;
        }
        else if( type == FILTER_TYPE_RING)
        {
            payload.filter_params.num_of_sections = filter_params->num_of_sections;

            if( filter_params->num_of_sections >= MAX_NUM_SECTIONS_PER_REQUEST)
            {
                payload.filter_params.num_of_sections = MAX_NUM_SECTIONS_PER_REQUEST;
            }
        }

        if(RegisterAPITSlot(payload.tag, type, payload.filter_params.num_of_sections) == OK )
        {

            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIStartSectionFiltering","TAG: %d PID: 0x%X TID: 0x%X.",
                        payload.tag, payload.filter_params.pid, payload.filter_params.value[0]));

            status = OSQEasyPostSync(&payload,
                            sizeof(payload),
                            DBM_EV_QUEUE,
                            0xFF,
                            DBM_TASK,
                            DBM_EV_START_SECTION_ACQUISITION,
                            &ret_ev,
                            &ret_pl,
                            sizeof(ret_pl));
            if(status == OK)
            {
                api_status = ret_pl.status;
                *tag = payload.tag;
            }
        }
        else
        {
            api_status = ERROR;
        }
    }

    return api_status;
}

/*********************************************************************
 * Function: APIStopSectionFiltering

 ************************************************************************/
 /*!
 *
 * \brief      This API is called by the application to start a section
 *             filtering.
 *
 * \param[in]  TAG To uniquely identify the request

 * \param[out] None
 *
 * \return     OK     = request success
 *             ERROR  = something is wrong
 *
 *********************************************************************/
STATUS APIStopSectionFiltering(TAG tag)
{
    STATUS status = ERROR;
    DBM_PL_STOP_SECTION_ACQUISITION payload = {0};
    FILTER_TYPE type;

    if ( GetFilteringType(tag, &type) == OK )
    {
        payload.tag = tag;

        if ( OSQEasyPost(&payload,
                    sizeof(payload),
                    DBM_EV_QUEUE,
                    0xFF,
                    DBM_TASK,
                    DBM_EV_STOP_SECTION_ACQUISITION) == OK )
        {
            status = ( ( DeRegisterAPITSlot(tag) == OK ) ? OK : ERROR );
        }
    }

    return status;
}

/*********************************************************************
 * Function: APIGetSectionLength

 ************************************************************************/
 /*!
 *
 * \brief      To Get the section length for a given section.
 *
 * \param[in]  TAG      To identify the unique request
 *             USHORT   To identify the section of interest
 *
 * \param[out] USHORT   Returns the size of the corresponding section
 *
 * \return     OK      = success
 *             NOT_OK  = some parameter is invalid or something went wrong
 *
 *********************************************************************/
STATUS APIGetSectionLength(TAG tag, USHORT section_number, USHORT* size)
{
    DB_ACCESS_CONTROL access;
    XCONNECTION xconn = XCONNECTION_INVALID;
    STATUS status = NOT_OK;

    status = OpenTable(&access, APIT, APIT_TIMEOUT, xconn);

    if(status == OK)
    {
        status = LocateAPITSubtable(&access, tag);
        if(status == OK)
        {
            status = APIT_GetSectionLength(tag, section_number, size);
            /*size already managed in APIT_GetSectionData()*/
        }
        CloseTable(&access);
    }

    return status;
}

/*********************************************************************
 * Function: APIGetSectionData

 ************************************************************************/
 /*!
 *
 * \brief      To Get the section length for a given section.
 *
 * \param[in]  TAG      To identify the unique request
 *             USHORT   To identify the section of interest
 *
 * \param[out] UBYTE*   Fill the section data to the pointer; memory shall be
 *                      allocated by the caler, not Core
 * \param[in/out] USHORT* Application passes the size of the allocated buffer
 *                        Core shall return the actual size of data copied
 *
 * \return     OK      = success
 *             NOT_OK  = some parameter is invalid or something went wrong
 *
 *********************************************************************/
STATUS APIGetSectionData(TAG tag, USHORT section_number, UBYTE* section, USHORT* size)
{
    DB_ACCESS_CONTROL access;
    XCONNECTION xconn = XCONNECTION_INVALID;
    STATUS status = NOT_OK;

    status = OpenTable(&access, APIT, APIT_TIMEOUT, xconn);

    if(status == OK)
    {
        status = LocateAPITSubtable(&access, tag);
        if(status == OK)
        {
            status = APIT_GetSectionData(tag, section_number, section, size);
            /*size already managed in APIT_GetSectionData()*/
        }
        CloseTable(&access);
    }
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetSectionData","section: 0x%X size %d",section[0], *size));
    return status;
}

/*********************************************************************
 * Function: APIFreeSections

 ************************************************************************/
 /*!
 *
 * \brief      Application calls this API to free all the sections
 *             corresponding to the given tag.
 *
 * \param[in]  TAG   To uniquely identify the request.
 *
 * \param[out] None
 *
 * \return     OK    = success
 *             ERROR = something went wrong
 *
 *********************************************************************/
STATUS APIFreeSections(TAG tag)
{
    STATUS status = ERROR;
    DBM_PL_DELETE_SECTION payload = { 0 };

    payload.tag = tag;
    payload.slot_number = 0xFF; /* To indicate all the sections must be deleted */

    status = OSQEasyPost(&payload,
                sizeof(payload),
                DBM_EV_QUEUE,
                0xFF,
                DBM_TASK,
                DBM_EV_DELETE_SECTION);
    return status;
}

/*********************************************************************
 * Function: APIGetTableIDFromSection

 ************************************************************************/
 /*!
 *
 * \brief      To Get the table id for a given section.
 *
 * \param[in]  TAG      To identify the unique request
 *             USHORT   To identify the section of interest
 *
 * \param[out] UBYTE table id for the requested section
 *
 * \return     OK      = success
 *             NOT_OK  = some parameter is invalid or something went wrong
 *
 *********************************************************************/
STATUS APIGetTableIDFromSection(TAG tag, USHORT section_number, UBYTE* table_id)
{
    DB_ACCESS_CONTROL access;
    XCONNECTION xconn = XCONNECTION_INVALID;
    STATUS status = NOT_OK;
    USHORT size = 1;

    status = OpenTable(&access, APIT, APIT_TIMEOUT, xconn);

    if(status == OK)
    {
        status = LocateAPITSubtable(&access, tag);
        if(status == OK)
        {
            status = APIT_GetSectionData( tag, section_number, table_id, &size);
        }

        CloseTable(&access);
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetTableIDFromSection","table_id: %d",*table_id));
    return status;
}

/*********************************************************************
 * Function: APIFreeSectionInSlot

 ************************************************************************/
 /*!
 *
 * \brief      To free a particular section within a single request handle
 *
 * \param[in]  TAG      To identify the unique request
 *             USHORT   To identify the section of interest
 *
 * \param[out] None
 *
 *
 * \return     OK      = success
 *             NOT_OK  = some parameter is invalid or something went wrong
 *
 *********************************************************************/
STATUS APIFreeSectionInSlot(TAG tag, USHORT slot_number )
{
    STATUS status = ERROR;
    DBM_PL_DELETE_SECTION payload = { 0, 0 };

    payload.tag = tag;
    payload.slot_number = slot_number;

    status = OSQEasyPost(&payload,
                sizeof(payload),
                DBM_EV_QUEUE,
                0xFF,
                DBM_TASK,
                DBM_EV_DELETE_SECTION);
    return status;
}

/*********************************************************************
 * Function: APIValidSectionInSlot

 ************************************************************************/
/*!
*
* \brief      To free a particular section within a single request handle
*
* \param[in]  TAG      To identify the unique request
*             USHORT   To identify the section of interest
*
* \param[out] BOOLEAN TRUE - if a valid section is present, else FALSE
*
*
* \return     OK      = success
*             NOT_OK  = some parameter is invalid or something went wrong
*
*********************************************************************/
STATUS APIValidSectionInSlot(TAG tag, USHORT slot_number, BOOLEAN *is_valid_section_present )
{
    STATUS status;

    status = IsValidSectionInSlot( tag, slot_number, is_valid_section_present );

    return ( status );
}

#ifdef ENABLE_APIT_TEST

TAG apit_tag = 0x00;
TEST_Start_Filtering()
{
    SERVICE_REF serv_ref;
    SERVICE_STATUS serv_status;
    STATUS status;
    FILTER_PARAMS filt_params;

    if ( XCGetLiveServiceAndStatus(&serv_ref, &status) == OK )
    {
        filt_params.ts_ref.transport_stream_id = serv_ref.transport_stream_id;
        filt_params.ts_ref.original_network_id = serv_ref.original_network_id;
        filt_params.ts_ref.valid               = TRUE;

        filt_params.num_of_sections            = 5;
        filt_params.pid                        = 0x00;
        filt_params.table_id                   = 0x00;
        filt_params.time_out                   = 100;

        status = APIStartSectionFiltering(&apit_tag, &filt_params, FILTER_TYPE_RING, NULL);

        printf("APIStartSectionFiltering() returns status:%d\n", status );
    }
}

TEST_Stop_Filtering()
{
    STATUS status = NOT_OK;

    status = APIStopSectionFiltering(apit_tag);

    printf("status:%d\n", status );
}

TEST_Delete_AllSections()
{
    APIFreeSections(apit_tag);
}

TEST_Delete_Given_Section( USHORT slot_number )
{
    APIFreeSectionInSlot(apit_tag, slot_number);
}

UBYTE test_section[1024];
UBYTE test_section_size = 1024;

TEST_Get_Section_Data( USHORT section_number )
{
    APIGetSectionData(apit_tag, section_number, &test_section[0], &test_section_size);
}

#endif
