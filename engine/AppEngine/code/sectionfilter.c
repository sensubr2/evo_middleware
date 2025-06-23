/******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Section Filtering                                   *
*  File Name           :  sectionfilter.c                                     *
*  Author              :  Jason Cui                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Section Filtering request    *
*                      :                                                      *
*                                                                             *
******************************************************************************/

#include <time.h>
#include <string.h>

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"
#include "apisectn.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine includes */
#include "appbase.h"
#include "appevent.h"
#include "memcfg.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "stream.h"
#include "streamstate.h"
#include "context.h"
#include "appenglog.h"
#include "sectionfilter.h"


#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_SECTION_FILTER_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* structure declaration for handle session  */
typedef struct _SECTION_FILTER_SESSION_INFO
{
    FILTER_HANDLE handle;
} SECTION_FILTER_SESSION_INFO;

/*#### STATIC STRUCTURE MEMBERS ####*/

/* Local structure for maintaining multiple session for section filter*/
static SECTION_FILTER_SESSION_INFO f_sf_session_info[MAX_NUM_SECTION_REQUESTS] = {{0}};

/* Local function pointer for application to get the callback*/
static NotifySectionFilterHandler f_notify_section_update;

/*############ STATIC Function###########################*/

static STATUS SFNotifyStatusClbk(_in_ TAG tag,  _in_ USHORT slot_number, 
    _in_ FILTER_STATUS filter_status, _in_ USHORT size);

static BOOLEAN AddToSFSessionList(_in_ FILTER_HANDLE handle);

static BOOLEAN RemoveFromSFSessionList(_in_ FILTER_HANDLE handle);

static BOOLEAN IsHandleValid(_in_ FILTER_HANDLE handle);

/*##################External Functions exposed ########################*/

SF_STATUS ENGAPISectionFilterStart(_out_ FILTER_HANDLE *handle,_in_ FILTER_TYPE type,
    _in_ FILTER_PARAMS *filter_params)
{
    STATUS status = ERROR;
    SF_STATUS sf_status = SF_STATUS_ERROR;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterStart"));

      /*Note : Handle will be passed as Illegal filter handle*/
    if ((filter_params == NULL) || (handle == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPISectionFilterStart: ILLEGAL Params"));
        EPGE_EXIT_DBG(("ENGAPISectionFilterStart"));
        return SF_STATUS_INVALID_PARAM;
    }

     status = APIStartSectionFiltering(handle, filter_params, type, 
        (REQUEST_NOTIFICATION)SFNotifyStatusClbk);
     EPGE_DBG(("ENGAPISectionFilterStart: APIStartSectionFiltering() status:[%d] "
        "section_handle: [%x]", status, *handle));

    if (status == OK)
    {
        /*Note :- Max number of session is maintained in Engine and core is same. So it
        is not possible that above method , core gives staus as oK and engine will have no slot left 
        to store .session list */
        sf_status = (TRUE == AddToSFSessionList(*handle))? SF_STATUS_OK: 
            SF_STATUS_MAX_NUMBER_OF_SESSIONS_REACHED;
    }

    EPGE_DBG(("ENGAPISectionFilterStart: return status: [%d]", sf_status));
    EPGE_EXIT_DBG(("ENGAPISectionFilterStart"));
    return ((status == OK) ? sf_status : SF_STATUS_ERROR);
 }

SF_STATUS ENGAPISectionFilterStop(_in_ FILTER_HANDLE handle)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterStop"));

    if (((ULONG)handle == ILLEGAL_FILTER_HANDLE) || (!IsHandleValid(handle)))
    {
        EPGE_ERROR_DBG(("ENGAPISectionFilterStop:ILLEGAL Params"));
        EPGE_EXIT_DBG(("ENGAPISectionFilterStop"));
        return SF_STATUS_INVALID_PARAM;
    }

    status = APIStopSectionFiltering(handle);
    if (status == OK)
    {
        RemoveFromSFSessionList(handle);
    }

    EPGE_DBG(("ENGAPISectionFilterStop:  status = %d ", status));
    EPGE_EXIT_DBG(("ENGAPISectionFilterStop"));
    return ((status == OK) ? SF_STATUS_OK: SF_STATUS_ERROR);
}

SF_STATUS ENGAPISectionFilterGetLength(_in_ FILTER_HANDLE handle,
    _in_ USHORT slot_number, _out_ USHORT *length)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterGetLength"));

    EPGE_DBG(("ENGAPISectionFilterGetLength:  handle %d slot_number = %d ", handle , slot_number));

    if (((ULONG)handle == ILLEGAL_FILTER_HANDLE) || (length == NULL) || (!IsHandleValid(handle)))
    {
        EPGE_ERROR_DBG(("ENGAPISectionFilterGetLength: ILLEGAL Params."));
        EPGE_EXIT_DBG(("ENGAPISectionFilterGetLength"));
        return SF_STATUS_INVALID_PARAM;
    }

    status = APIGetSectionLength(handle, slot_number, length);

    EPGE_DBG(("ENGAPISectionFilterGetLength:  status = %d length %d ", status, *length));
    EPGE_EXIT_DBG(("ENGAPISectionFilterGetLength"));
    return ((status == OK) ? SF_STATUS_OK: SF_STATUS_ERROR);

}

SF_STATUS ENGAPISectionFilterGetData(_in_ FILTER_HANDLE handle, _in_ USHORT slot_number,
    _out_ UBYTE *section, _out_ USHORT *size)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterGetData"));

    if (((ULONG)handle == ILLEGAL_FILTER_HANDLE) || (section == NULL) || (size == NULL)
        || (!IsHandleValid(handle)))
    {
        EPGE_ERROR_DBG(("ENGAPISectionFilterGetData: ILLEGAL Params ."));
        EPGE_EXIT_DBG(("ENGAPISectionFilterGetData"));
        return SF_STATUS_INVALID_PARAM;
    }

    EPGE_DBG(("ENGAPISectionFilterGetData:  handle %d section_number = %x ", handle,
        slot_number));

    status = APIGetSectionData(handle, slot_number, section, size);

    EPGE_DBG(("ENGAPISectionFilterGetData:  status = %d  size =%d", status, *size));
    
    EPGE_EXIT_DBG(("ENGAPISectionFilterGetData"));
    return ((status == OK) ? SF_STATUS_OK: SF_STATUS_ERROR);
}

SF_STATUS ENGAPISectionFilterFreeSection(_in_ FILTER_HANDLE handle,_in_ USHORT slot_number)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterFreeSection"));

    if (((ULONG)handle == ILLEGAL_FILTER_HANDLE) || (!IsHandleValid(handle)))
    {
        EPGE_ERROR_DBG(("ENGAPISectionFilterFreeSection: ILLEGAL Params."));
        EPGE_EXIT_DBG(("ENGAPISectionFilterFreeSection"));
        return SF_STATUS_INVALID_PARAM;
    }

    EPGE_DBG(("ENGAPISectionFilterFreeSection: handle = %d slot_number = %d ", handle,
        slot_number));

    if (slot_number == ALL_SLOTS)
    {
       status =  APIFreeSections(handle);
       EPGE_DBG(("ENGAPISectionFilterFreeSection: APIFreeSections status = %d ", status));
    }
    else
    {
        status = APIFreeSectionInSlot(handle, slot_number);
       EPGE_DBG(("ENGAPISectionFilterFreeSection: APIFreeSectionInSlot status = %d ", status));
    }

    EPGE_EXIT_DBG(("ENGAPISectionFilterFreeSection"));
    return ((status == OK) ? SF_STATUS_OK: SF_STATUS_ERROR);
}

void ENGAPISectionFilterDisposeAll(void)
{
    STATUS status = ERROR;
    USHORT count = 0;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterDisposeAll"));

    for (count = 0; count < MAX_NUM_SECTION_REQUESTS; count++)
    {
        if ((ULONG)f_sf_session_info[count].handle != ILLEGAL_FILTER_HANDLE)
        {
            /*Stop the section filtering and mark section handle as illegal */
            status = ENGAPISectionFilterStop(f_sf_session_info[count].handle);
            f_sf_session_info[count].handle = (FILTER_HANDLE)ILLEGAL_FILTER_HANDLE;

            EPGE_DBG(("ENGAPISectionFilterDisposeAll:  status = %d handle %d",
                status, f_sf_session_info[count].handle));
        }
    }

    EPGE_EXIT_DBG(("ENGAPISectionFilterDisposeAll"));
}


void ENGAPISectionFilterRegisterHandler(_in_ NotifySectionFilterHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPISectionFilterRegisterHandler: registered handler [%x]", handler));
    f_notify_section_update = handler;
    EPGE_EXIT_DBG(("ENGAPISectionFilterRegisterHandler"));

}

SF_STATUS ENGAPISectionFilterGetTableSize(_in_ TABLE_TYPE table_type,_in_ TID_EXTENSIONS tid_extensions,
    _in_ XCONNECTION xconn ,_out_ ULONG *table_size)
{
    STATUS status = ERROR;

    if (table_size == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPISectionFilterGetTableSize: ILLEGAL Params."));
        EPGE_EXIT_DBG(("ENGAPISectionFilterGetTableSize"));
        return SF_STATUS_INVALID_PARAM;
    }

    EPGE_DBG(("ENGAPISectionFilterGetTableSize:  table_type = %d xconn %d", status, xconn));

    status = APIGetTableSize(table_type, tid_extensions , table_size, xconn);
    EPGE_DBG(("ENGAPISectionFilterGetTableSize:  status = %d table_size %d",
        table_type, *table_size));

    EPGE_EXIT_DBG(("ENGAPISectionFilterGetTableSize"));
    return ((status == OK) ? SF_STATUS_OK: SF_STATUS_ERROR);
}

SF_STATUS ENGAPISectionFilterGetTableData(_in_ TABLE_TYPE table, 
    _in_ TID_EXTENSIONS tid_extensions, _in_ UBYTE* data,_in_  XCONNECTION xconn, _out_ ULONG* length)
{
    STATUS status = ERROR;

    if ((data == NULL) || (length == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPISectionFilterGetTableData: ILLEGAL Params."));
        EPGE_EXIT_DBG(("ENGAPISectionFilterGetTableData"));
        return SF_STATUS_INVALID_PARAM;
    }

    EPGE_DBG(("ENGAPISectionFilterGetTableData:  table_type = %d xconn %d", status, xconn));

    status = APIGetTableData(table, tid_extensions, length, data, xconn);
    EPGE_DBG(("ENGAPISectionFilterGetTableData:  APIGetTableData = status %d length %d", status, *length));

    EPGE_EXIT_DBG(("ENGAPISectionFilterGetTableData"));
    return ((status == OK) ? SF_STATUS_OK: SF_STATUS_ERROR);
}
/*###############Global Functions exposed Inside AppEngine##############*/

void SECTIONFILTER_InitGlobals(void)
{
    USHORT count = 0;

    EPGE_ENTRY_DBG(("SECTIONFILTER_InitGlobals"));

    memset(f_sf_session_info,0XFF, sizeof(SECTION_FILTER_SESSION_INFO));
    for (count = 0; count < MAX_NUM_SECTION_REQUESTS; count++)
    {
         f_sf_session_info[count].handle = (FILTER_HANDLE)ILLEGAL_FILTER_HANDLE;
    }

    EPGE_EXIT_DBG(("SECTIONFILTER_InitGlobals"));
}

void SECTIONFILTER_Handler(_in_ ULONG event, _in_ void* payload)
{
    AP_PL_SECTIONFILTER_EVENT *sf_payload = (AP_PL_SECTIONFILTER_EVENT*)payload;

    EPGE_ENTRY_DBG(("SECTIONFILTER_Handler"));

    if (sf_payload == NULL)
    {
        EPGE_ERROR_DBG(("SECTIONFILTER_Handler: NULL  payload"));
        EPGE_EXIT_DBG(("SECTIONFILTER_Handler"));
        return ;
    }

    if (IsHandleValid(sf_payload->handle) && (f_notify_section_update != NULL))
    {
        f_notify_section_update(sf_payload->handle, sf_payload->filter_status, sf_payload->slot_number, sf_payload->size);
           EPGE_DBG(("SECTIONFILTER_Handler Notify to App \n : sf_payload->handle = %d  sf_payload->filter_status = %d "
            "sf_payload->slot_number = %d sf_payload->size = %d", sf_payload->handle, sf_payload->filter_status,
            sf_payload->slot_number, sf_payload->size));
    }

    EPGE_EXIT_DBG(("SECTIONFILTER_Handler"));
}

/*############################Static Function#########################*/

/* Callback function registerd in Core and notified with section filter status*/
static STATUS SFNotifyStatusClbk(_in_ TAG tag,  _in_ USHORT slot_number,
    _in_ FILTER_STATUS filter_status, _in_ USHORT size)
{
    AP_PL_SECTIONFILTER_EVENT payload = {0};
    STATUS status = ERROR;

    payload.handle= tag;
    payload.filter_status = filter_status;
    payload.slot_number = slot_number;
    payload.size = size;

    status = APISendSelfEvent(AP_EV_MISC_SECTION_FILTER_EVENT, &payload,
        sizeof(AP_PL_SECTIONFILTER_EVENT));

    EPGE_DBG(("SFNotifyStatusClbk: tag = %d  slot_number = %d filter_status = %d status = %d size = %d",
        tag, slot_number, filter_status, status, size));
    return status;
}

static BOOLEAN AddToSFSessionList(_in_ FILTER_HANDLE handle)
{
    USHORT count = 0;
    BOOLEAN added = FALSE;

    for (count = 0; count < MAX_NUM_SECTION_REQUESTS; count++)
    {
        if (f_sf_session_info[count].handle  == (FILTER_HANDLE)ILLEGAL_FILTER_HANDLE)
        {
            f_sf_session_info[count].handle = handle;
            added = TRUE;
            break;
        }
    }
    EPGE_DBG(("AddToSFSessionList: handle = %x  added = %s", handle, 
        (added == TRUE)?"TRUE":"FALSE"));
    return added;
}

static BOOLEAN RemoveFromSFSessionList(_in_ FILTER_HANDLE handle)
{
    USHORT count = 0;
    BOOLEAN removed = FALSE;

    for (count = 0; count < MAX_NUM_SECTION_REQUESTS; count++)
    {
        if (f_sf_session_info[count].handle  == handle)
        {
            f_sf_session_info[count].handle = (FILTER_HANDLE)ILLEGAL_FILTER_HANDLE;
            removed = TRUE;
            break;
        }
    }
    EPGE_DBG(("RemoveFromSFSessionList: handle = %x  removed = %d", handle,
        (removed == TRUE)?"TRUE":"FALSE"));
    return removed;
}

static BOOLEAN IsHandleValid(_in_ FILTER_HANDLE handle)
{
    USHORT count = 0;
    BOOLEAN is_valid = FALSE;

    for (count = 0; count < MAX_NUM_SECTION_REQUESTS; count++)
    {
        if (f_sf_session_info[count].handle == handle)
        {
            is_valid = TRUE;
            break;
        }
    }
    EPGE_DBG(("IsHandleValid: handle = %d  valid = %s", handle, 
        (is_valid == TRUE)?"TRUE":"FALSE"));
    return is_valid;
}

