/*VWS include*/
#include "vws_json.h"


#include "pcdbif.h"
#include "pcdbif_ext.h"
#include "xtvtypes.h"

/* ANSI Includes */
#include <stdio.h>
#include <time.h>

/* System Includes */
#include "type.h"
#include "apitype.h"
#include "apirtc.h"

/* CMCF Includes */
#include "system_common.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* PCDB Includes*/
#include "pcdbif.h"
#include "pcdbif_ext.h"
#include "xtvtypes.h"
#include "type.h"
#include "apitype.h"
/*#include "videoguard.h" */

#include"apisienq.h"
#include "locator.h"
#include "system_common.h"


#include "apiinit.h"

#include "apigui.h"
#include"apiprov.h"
/* Nvram */
#include "device.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "service_common.h"
#include"api_ffs.h"


#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

#include"apiofs.h"

#include "client_cfg.h"

#include "lpsapi_common.h"
#include "lpsapi_init.h"
#include "lpsapi_book.h"
#include "lpsapi_list.h"
#include "lpsapi_series.h"
#include "lpsapi_signup.h"
#include "lpsapi_manrec.h"
#include "lpsapi_util.h"

#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "remotebookhelper.h"


#include "dp_log.h"
#include "dpa_json.h"
#include "dpa_json_pps.h"
#include "dpa_json_pps_internal.h"
#include "dp_mock_pps.h"

PPS_PCDB_CATALOG_PROP catalog[NUM_CATALOG_ITEMS] = {
                                                        {PCDB_BOOK_TYPE_RECORDING,"REC_EVENT_1",1454905800,900000,XTRUE,"172,1,1"},
                                                        {PCDB_BOOK_TYPE_DOWNLOAD,"PDL_EVENT_1",XFALSE,XTRUE},
                                                        {PCDB_BOOK_TYPE_REMINDER,"REMIND_EVENT_1",1454905800,900000,XFALSE,"172,1,1"}
                                                    };


XSTATUS PCDB_RegisterClient(PCDB_CLIENT *pClient,PCDB_CLIENT_HANDLE *pClient_handle )
{
    *pClient_handle = PCDB_INVALID_CLIENT_HANDLE;

    return XSTATUS_OK;
}

XSTATUS PCDB_UnRegisterClient (const PCDB_CLIENT_HANDLE client_handle )
{
    return XSTATUS_OK;
}

XSTATUS PCDB_ReleaseSession (PCDB_SESSION_HANDLE session_handle)
{
    return XSTATUS_OK;
}

XSTATUS PCDB_CreateSessionEx ( _in_ const PCDB_CLIENT_HANDLE client_handle,
                                        _in_  PCDB_SESSION_DATA  session_data,
                                        _out_ PCDB_SESSION_HANDLE *pSession_handle )
{
    *pSession_handle = PCDB_INVALID_SESSION_HANDLE;
    return XSTATUS_OK;
}

XSTATUS PCDB_IsDBReady (XBOOL *pIs_db_ready)
{
    *pIs_db_ready = XTRUE;
    return XSTATUS_OK;
}

XSTATUS PCDB_StartRetriveResultForProgId (
                                 const PCDB_SESSION_HANDLE session_handle,
                                 const XPROGRAM_ID         program_id,
                                 PCDB_CALLBACK_TYPE        eCallBk_type)
{
    if(program_id>NUM_CATALOG_ITEMS)
    {
        return XSTATUS_PCDB_EVENT_NOT_FOUND;
    }
    return XSTATUS_OK;
}

XSTATUS PCDB_StopRetriveResultForProgId (
                                 const PCDB_SESSION_HANDLE session_handle,
                                 const XPROGRAM_ID         program_id,
                                 PCDB_CALLBACK_TYPE        eCallBk_type)
{
    return XSTATUS_OK;
}


XSTATUS PCDB_GetPropBool ( const PCDB_SESSION_HANDLE session_handle,
                           XPROGRAM_ID program_id,
                           PCDB_PROP prop_num,
                           XBOOL *pVal )
{
    if(prop_num == E_PCDB_PROP_KEEP)
    {
        *pVal = catalog[program_id].keep;
    }
    if(prop_num == E_PCDB_PROP_PDL_IS_PLAYBACK_RECOMMENDED)
    {
        *pVal = catalog[program_id].playable;
    }
    return XSTATUS_OK;
}

PUBFUNC XSTATUS PCDB_GetPropLong (
                             const PCDB_SESSION_HANDLE session_handle,
                             XPROGRAM_ID program_id,
                             PCDB_PROP prop_num,
                             XULONG *pVal )
{
    *pVal = 0U;

    if(prop_num == E_PCDB_PROP_BOOKING_TYPE)
    {
        *pVal = catalog[program_id].booking_type;
    }
    else if(prop_num == E_PCDB_PROP_START_TIME)
    {
        *pVal = catalog[program_id].start_time;
    }
    else if(prop_num == E_PCDB_PROP_DURATION)
    {
        *pVal = catalog[program_id].duration;
    }
    return XSTATUS_OK;
}

XSTATUS PCDB_GetPropString (
                             const PCDB_SESSION_HANDLE session_handle,
                             XPROGRAM_ID program_id,
                             PCDB_PROP prop_num,
                             PCDB_STRING_DATA *pStr)
{
    UBYTE count = 0;
    if(prop_num == E_PCDB_PROP_EVENT_NAME)
    {
        sprintf((char*)pStr->string.plain_string.pString,"%s",catalog[program_id].title);
    }
    if(prop_num == E_PCDB_PROP_LOCATOR_EVENT)
    {
        sprintf((char*)pStr->string.plain_string.pString,"%s",catalog[program_id].locator);
    }
    return XSTATUS_OK;
}

XSTATUS PCDB_GetPropShort (
                            const PCDB_SESSION_HANDLE session_handle,
                            XPROGRAM_ID program_id,
                            PCDB_PROP prop_num,
                            XUSHORT *pVal)
{
    return XSTATUS_OK;
}

XSTATUS PCDB_GetPropChar (
                            const PCDB_SESSION_HANDLE session_handle,
                            XPROGRAM_ID program_id,
                            PCDB_PROP prop_num,
                            XUCHAR *pVal )
{
    return XSTATUS_OK;
}

XSTATUS PCDB_StartSearch ( _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ PCDB_SEARCH_PARAM* pSearch_param,
                                _in_ PCDB_CLIENT_USER_DATA user_data )
{

    return XSTATUS_OK;
}

XSTATUS PCDB_CloseSearch (const PCDB_SESSION_HANDLE session_handle )
{
    return XSTATUS_OK;
}

XSTATUS PCDB_GetResultProgramIds ( _in_ const PCDB_SESSION_HANDLE session_handle,
                                   _in_ XULONG             retrivel_index,
                                   _in_out_ XULONG*        pNum_elems,
                                   _in_out_ XPROGRAM_ID*   pProgram_ids,
                                   _in_ PCDB_CALLBACK_TYPE eCallBk_type)
{
    return XSTATUS_OK;
}

XSTATUS PCDB_ValidateParam(PCDB_SEARCH_PARAM*  p_searchParam)
{
    return XSTATUS_OK;
}


ULONG CLIENT_GetSupportedPVRCapabalities(void)
{
return 0;
}
STATUS LPSSERVICE_GetDVBServiceInfo(_in_ LOCATOR *serv_loc,
    _in_out_ DVB_SERVICE_INFO *serv_info)
{
    return OK;
}

XSTATUS LPS_API_IsValidXTVProgramID(_in_ ULONG xtv_program_id)
{
    return XSTATUS_OK;

}

XSTATUS LPS_API_GetXTVEventSchedulerEventLocator(_in_ LOCATOR *event_locator, _out_ LOCATOR *scheduler_locator)
{
    return XSTATUS_OK;

}
STATUS LPSDVBEIM_GetSeriesInfo(_in_ LOCATOR *evt_loc,_out_ BOOLEAN *is_series,
                            _out_ USHORT *series_id)
{
    return OK;

}

XSTATUS LPSXCTLGSER_LockXTVCatalog(_in_ XCATHANDLE catlog_handle)
{
    return X_OK;
}

XCATHANDLE LPSXCTLGSER_GetXTVGeneralCatalogHandle(void)
{
    return 0;
}
XSTATUS LPSXCTLGSER_GetXTVEventProgramHandler(_in_ XCATHANDLE catlog_handle,
_in_ LOCATOR *event_locator, _out_ XPROGHANDLE *program_handle)
{
    return XSTATUS_OK;
}
XSTATUS LPSXCTLGSER_UnLockXTVCatalog(_in_ XCATHANDLE catlog_handle)
{
    return XSTATUS_OK;
}
XSTATUS LPSXCTLGSER_StartPropertiesChangeProcess(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle)
{
    return XSTATUS_OK;
}
XSTATUS LPS_API_XSignupGetSignupIdFromXtvLocator(_in_ LOCATOR *xtv_event_locator, _out_ XSIGNUP_ID *signup_id)
{
    return XSTATUS_OK;
}
XSTATUS LPSXCTLGSER_FinishPropertiesChangeProcess(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
_in_ XBOOL commit_changes)
{
    return XSTATUS_OK;
}
XSTATUS  LPSXCTLGSER_GetXTVEventBookingType(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle, _out_ XULONG *booking_type)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_XSignupGetSignupHandleFromXtvLocator(_in_ LOCATOR *xtv_event_locator, _in_out_ XTV_COLLECTION_TYPE *collection_type, _out_ XSIGNUP_HANDLE *signup_handle)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_XSeriesDeleteSeries(_in_ XSIGNUP_ID signup_id, _in_ XTV_EVENT_CANCEL_OPTION cancel_option)
{
    return XSTATUS_OK;
}
XSTATUS LPS_API_XSeriesBookSeries(_in_ LOCATOR *xtv_event_locator,
    _out_ XSIGNUP_ID *signup_id)
{
    return XSTATUS_OK;

}
XSTATUS LPS_API_XSignupSetPropNumber(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_type,
            _in_ XTV_COLLECTION_PROP_MASK prop_mask, _in_ ULONG val)
{
    return XSTATUS_OK;

}

STATUS LPSSERVICE_GetDVBServiceExtendedInfo(_in_ LOCATOR *serv_loc,
        _in_out_ EXTENDED_DVB_SERVICE_INFO *serv_info)
{
    return OK;
}
XSTATUS LPS_API_ManrecBookOnceManualRecord(_in_ XTV_BOOKABLE_EVENT *bookable_info,
    _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option, _out_ LOCATOR *xtv_event_loc,
                                           _out_ XTV_BOOKING_STATUS *booking_state)
{
    return XSTATUS_OK;

}



XSTATUS LPS_API_ManrecBookRecurranceManualRecord(_in_ LOCATOR *service_locator,
    _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option, _out_ XTV_BOOKING_STATUS *booking_state,
                                                 _out_ XTV_COLLECTION_INFO  *xtv_collection_info)
{
    return XSTATUS_OK;

}
XSTATUS LPS_API_CommitBookedEvent( _in_ XTV_BOOKING_TYPE xtv_booking_type,
                                   _in_ XTV_BOOKING_STATUS xtv_booking_strategy,
                                   _in_ LOCATOR *booked_xtv_event_loc,
                                   _in_ XTV_EVENT_BOOKING_COMMIT_OPTION booking_commit_option,
                                   _out_ XBOOL *is_commit_done,
                                   _in_ XTV_BOOKING_TYPE original_booking_type)
{
    return XSTATUS_OK;

}
ULONG CLIENT_GetUserExplicitEventBookingPriority(void)
{
    return 0;
}
XSTATUS REMOTEBOOKHELPER_EventBooking(
    _in_ REMOTE_BOOKING_INFO *rem_book_info, _out_ REMOTE_BOOKING_STATUS *remote_booking_status,
    _out_ LOCATOR *booked_xtv_event_loc)
{
return XSTATUS_OK;
}

XSTATUS REMOTEBOOKHELPER_CancelBooking(_in_ LOCATOR *xtv_event_locator,
    _in_ XTV_EVENT_CANCEL_OPTION cancel_option)
{
return XSTATUS_OK;
}

XSTATUS LPS_API_GetXtvLocatorFromDvbLocator(_in_ LOCATOR *dvb_evt_locator,
    _in_ ULONG xtv_filter_type, _out_ LOCATOR *xtv_event_locator)
{
    return XSTATUS_OK;
}

XSTATUS ENGAPIXtvEimGetXTVEventBookingInfo(LOCATOR *event_locator,XTV_EVENT_BOOKING_OPTION *booking_option_info)
{
    return XSTATUS_OK;
}



