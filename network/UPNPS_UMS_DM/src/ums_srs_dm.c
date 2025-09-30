/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Companion Device
*  Task/Module Name  : Scheduled Recording Service(SRS)
*  File Name         : ums_srs_dm.c
*  Author            : Sushma B/Abhijit Pal
*  Originated        :
*
*  Description       : This contains the definitions of the functions required to
*                      initialize SRS and sub-interfaces for Booking Manager(BM) and
*                      accessing Booking Catalogue(CAT). This is respnsible for
*                      registering callbacks to SRS, which will be called by UMS
*                      to perform actions.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607 -e602*/
#include "ucos.h"
#include "upnp_mgr.h"
#include "api_upnp.h"
#include "ums_common.h"
#include "ums_bm.h"
#include "ums_cat.h"
#include "pcdbif_ext.h"
#include "pcdbif.h"
#include "type.h"
#include "apitype.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums_srs_dm_cbs.h"
#include "ums_srs.h"
#include "ums_srs_dm.h"
#include "ums_srs_dm_if.h"
#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "ums_cds.h"

/*For debug*/
#include "coredbg.h"
#include "apixdbg.h"


/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607 +e602*/

/*This is added to remove pclint warning. TRUE and FALSE is getting redefined in systemutil_xml_private.h.
  This needs to be removed once system_util_xml header file placements are resolved*/
#undef TRUE
#undef FALSE

/************Defines***************/
/*These init levels will be used for indicating the init level of UMS_SRS_DM_Init*/
#define INIT_LEVEL_1    (1)
#define INIT_LEVEL_2    (2)
#define INIT_LEVEL_3    (3)
#define INIT_LEVEL_4    (4)
#define INIT_LEVEL_5    (5)

#define UMS_SRS_PCDB_CLIENT_NAME                 "UMS_SRS"
#define MAX_NUM_OF_LIST_HANDLES                  (5)
/* Maximum number of search sessions used by Client, using 1 now */
#define UMS_SRS_MAX_PCDB_SEARCH_SESSIONS         (1)
#define UMS_SRS_MAX_PCDB_UPDATE_SESSIONS         (1)
#define UMS_SRS_MAX_PCDB_RETRIEVE_SESSIONS       (1)
#define UMS_SRS_DM_DEFAULT_SEARCH_NUM_PARAM_BAGS (1)
/***********Static defines*********/
/*PCDB session handles for SRS*/
PCDB_SESSION_HANDLE f_pcdb_monitor_session_hndl = PCDB_INVALID_SESSION_HANDLE;

typedef struct ums_dm_srs_error_info
{
    uint32_t error_code;
    const char *upnp_error_text;
}UMS_DM_SRS_ERROR_INFO;


/*PCDB client details for SRS */
static UMS_SRS_DM_PCDB_CLIENT  f_pcdb_client =
{
    {
        UMS_SRS_PCDB_CLIENT_NAME,
        UMS_SRS_MAX_PCDB_SEARCH_SESSIONS,
        UMS_SRS_MAX_PCDB_UPDATE_SESSIONS,
        UMS_SRS_MAX_PCDB_RETRIEVE_SESSIONS,
        UMS_SRS_PCDBNotifyUpdateCB,
        UMS_SRS_PCDBSearchStatusCB,
        UMS_SRS_PCDBStopSearchCB,
        NULL,
        UMS_SRS_PCDBDbStatusCB,
        UMS_SRS_PCDBBatchUpdateCB
    }
};

/* Error code list used by SRS DM */
static UMS_DM_SRS_ERROR_INFO f_srs_error_list [] =
{
    {UPNP_ERROR_CODE_INVALID_SYNTAX                         , "Invalid Syntax"},
    {UPNP_ERROR_CODE_INVALID_INPUT_VALUE                    , "Invalid Value"},
    {UPNP_ERROR_CODE_NO_SUCH_RECORDING                      , "No such recordSchedule ID"},
    {UPNP_ERROR_CODE_CANNOT_PROCESS_THE_REQUEST             , "Cannot process the request"},
    {UPNP_ERROR_CODE_CONFLICT                               , "Conflict"},
    {UPNP_ERROR_CODE_PROTECTED_CONTENT                      , "Protected Contents"},
    {UPNP_ERROR_CODE_NO_MEDIA                               , "No Media"},
    {UPNP_ERROR_CODE_PURCHASE_REQUIRED                      , "Purchase Required"},
    {UPNP_ERROR_CODE_MEDIA_NO_SPACE                         , "Media No Space"},
    {UPNP_ERROR_CODE_MEDIA_ERROR                            , "Media Error"},
    {UPNP_ERROR_CODE_TOO_MANY_RECORDS                       , "Too many record schedules"},
    {UPNP_ERROR_CODE_RESOURCE_ERROR                         , "Resource Error"},
    {UPNP_ERROR_CODE_SERVICE_NOT_AUTHORIZED                 , "Service not authorized"},
    {UPNP_ERROR_CODE_PURCHASE_FAILED                        , "Purchase failed"},
    {UPNP_ERROR_CODE_ASSET_INFO_INCORRECT                   , "Asset Information is wrong"},
    {UPNP_ERROR_CODE_NO_PDL_SUBSCRIPTION                    , "No PDL subscription"},
    {UPNP_ERROR_CODE_CARD_NOT_PRESENT                       , "Card Not Present"},
    {UPNP_ERROR_CODE_PURCHASE_FAILED_INSUFFICIENT_CREDIT    , "Purchase failed due to insufficient credit"},
    {UPNP_ERROR_CODE_PURCHASE_FAILED_CARD_ERROR             , "Purchase failed due to card error"},
    {UPNP_ERROR_CODE_PURCHASE_FAILED_PPV_SLOTS_FULL         , "Purchase failed due to PPV slots being full"},
    {UPNP_ERROR_CODE_ITEM_CURRENTLY_PLAYING                 , "Item currently playing"},
    {UPNP_ERROR_CODE_CANNOT_PROCESS_OFFER_CARD_ERROR        , "Cannot process offer information due to Card error"},
    {UPNP_ERROR_CODE_ACTIVE_RECORD_TASK                     , "Active recordTask"},
    {UPNP_ERROR_CODE_READ_ONLY_PROPERTY                     , "Read Only Property"},
    {UPNP_ERROR_CODE_INVALID_NEW_VALUE                      , "Invalid New Tag Value"},
    {UPNP_ERROR_CODE_INVALID_CUR_VALUE                      , "Invalid Current Tag Value"},
    {UPNP_ERROR_CODE_BAD_METADATA                           , "Bad Meta Data"},
    {UPNP_ERROR_CODE_TIME_NOT_AVAILABLE                     , "Time Not Available"},
    {UPNP_ERROR_CODE_IPPV_PURCHASE_NOT_AVAILABLE            , "PPV Purchase/Booking is not allowed from CDApp"},
    {UPNP_ERROR_CODE_CARD_NOT_CONFIGURED                    , "Card Not Configured"},
    {UPNP_ERROR_CODE_PURCHASE_IN_PROGRESS                   , "Purchase is in progress"},
    {UPNP_ERROR_CODE_SYSTEM_BUSY                            , "System is busy"},
    {UPNP_ERROR_CODE_ACTION_NOT_ALLOWED                     , "Action not allowed"},
    {UPNP_ERROR_CODE_REQUIRED_PROPERTY                      , "Required Property"}
};

/*Global defines*/
/* semaphore used by UMR_SRS_DM to pend on PCDB search notification(BookingList/BookingInfo) */
OS_EVENT *f_ums_srs_dm_pcdb_sync_sem = NULL;
/* semaphore used by UMR_SRS_DM to pend on Engine's reply for Signup info related requests */
OS_EVENT *f_ums_srs_dm_engine_sync_sem = NULL;

/*PCDB client handle for SRS*/
PCDB_CLIENT_HANDLE f_srs_dm_pcdb_client_hndl = PCDB_INVALID_CLIENT_HANDLE;

/*List handles*/
UMS_SRS_DM_SEARCH_LIST_HANDLE f_list_handle[MAX_NUM_OF_LIST_HANDLES];

static void InitListHandles(void);

/*Callbacks to be used by UMS for Booking Schedules*/
const struct UMS_BM_Callbacks ums_dm_bm_cbs =
{
    NULL,
    NULL,
    UMS_DM_BM_BookBySched,
    UMS_DM_BM_BookByTime,
    UMS_DM_BM_BookReviewBuffer,
    UMS_DM_BM_BookByProgramCode,
    UMS_DM_BM_BookSeries,
    UMS_DM_BM_RemoveBooking,
    UMS_DM_BM_UnsubscribeSeries,
    UMS_DM_BM_StopAndSave,
    UMS_DM_BM_ResumeRecording,
    UMS_DM_BM_UnlinkBooking
};

/*Callbacks to be used by UMS for Fetching catalogue details*/
const struct UMS_CAT_Callbacks ums_dm_cat_cbs =
{
    UMS_DM_CAT_StartSession,
    UMS_DM_CAT_StopSession,
    UMS_DM_CAT_GetBookingInfo,
    UMS_DM_CAT_FreeBookingInfo,
    UMS_DM_CAT_GetSignupInfo,
    UMS_DM_CAT_FreeSignupInfo,
    UMS_DM_CAT_GetSignupsList,
    UMS_DM_CAT_GetSignupId,
    UMS_DM_CAT_GetBookingsInSignup,
    UMS_DM_CAT_FreeBookingsInSignup,
    UMS_DM_CAT_GetBookingsList,
    UMS_DM_CAT_GetBookingId,
    UMS_DM_CAT_GetBookingType,
    UMS_DM_CAT_FreeList,
    UMS_DM_CAT_GetUpdatableSchProps,
    NULL,
    UMS_DM_CAT_UpdateSchedule
};

static void InitListHandles(void)
{
    UBYTE list_handle_index = 0;
    UMS_SRS_DM_FUNC_ENTRY();
    for(;list_handle_index < MAX_NUM_OF_LIST_HANDLES;list_handle_index++)
    {
        f_list_handle[list_handle_index].list_from_pcdb_notification = FALSE;
        f_list_handle[list_handle_index].pcdb_session_handle = PCDB_INVALID_SESSION_HANDLE;
        f_list_handle[list_handle_index].object_ids = NULL;
        f_list_handle[list_handle_index].total_num_of_results = 0;
        f_list_handle[list_handle_index].list_type = PCDB_INVALID_EVENT_LIST;
        f_list_handle[list_handle_index].signup_search_status = 0;
    }
    UMS_SRS_DM_FUNC_EXIT(OK);
}

/*******************************************************************************
 *
 *  Function Name : UMS_SRS_DM_Err_Text_Init
 *  Description   : Registers the UPNP error text used by UMS SRS DM with UMS
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : None
 ******************************************************************************/

static void UMS_SRS_DM_Err_Text_Init()
{
    UBYTE indx = 0;
    UBYTE error_list_length = ARRAY_SIZE(f_srs_error_list);

    /* register the error code and text used by UMS SRS DM with UMS */
    for(indx = 0; indx < error_list_length ; indx++)
    {
        /* Ignore the status here because UMS might already have the same
           standard error code in its list */
        (void)UMS_SRS_SetUpnpErrorText(f_srs_error_list[indx].error_code,
                                       (const UMS_String)f_srs_error_list[indx].upnp_error_text);
    }
}

/*******************************************************************************
 *  Function Name : UMS_SRS_DM_Init
 *  Description   : Initializes SRS,BM and CAT interfaces in UMS. Also registers
 *                  monitor session with PCDB for getting booking notification
 *                  from database.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : OK => Succes
 *                  NOT_OK => Failure
 ******************************************************************************/
STATUS UMS_SRS_DM_Init(void)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    XSTATUS pcdb_status = XSTATUS_ERROR;
    UBYTE init_level = 0;
    uint32_t *container_ids = NULL;
    XBOOL is_db_ready = XFALSE;

    UMS_SRS_DM_FUNC_ENTRY();

    /*Initialize SRS*/
    sys_status = UMS_SRS_Init();
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        init_level = INIT_LEVEL_1;
        /*Fetch EPG container ID*/
        container_ids = (uint32_t *)UMS_DM_CDS_GetContainerIds();
        sys_status = UMS_SRS_ConfigureCDS(container_ids[EPG_CONT_ID_INDEX],UMS_CDS_INVALID_CONTAINER_ID,
                                          container_ids[PVR_CONT_ID_INDEX],UMS_CDS_INVALID_CONTAINER_ID);
    }

    /*Initialize BM interface*/
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        sys_status = UMS_BM_Init();
        if(SYSTEM_STATUS_IS_OK(sys_status))
        {
            init_level = INIT_LEVEL_2;
            sys_status = UMS_BM_RegisterCallbacks(&ums_dm_bm_cbs);
        }
    }

    /*Initialize CAT interface*/
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        sys_status = UMS_CAT_Init();
        if(SYSTEM_STATUS_IS_OK(sys_status))
        {
            init_level = INIT_LEVEL_3;
            sys_status = UMS_CAT_RegisterCallbacks(&ums_dm_cat_cbs);
        }
    }

    /* CQ 1288593 PCDB Init is seperated from Run so we don't have to
       check for DB Ready for registering client and creating a session.*/
      /*Registering with PCDB*/
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        pcdb_status = PCDB_RegisterClient(&f_pcdb_client.info,
                                          &f_srs_dm_pcdb_client_hndl);
        if(pcdb_status == XSTATUS_OK)
        {
            init_level = INIT_LEVEL_4;
            sys_status = SYSTEM_STATUS_OK;
        }
        else
        {
            sys_status = SYSTEM_STATUS_NOT_OK;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        /* CQ 1288593 - For monitor session we need to do a search for which
                        DB should be ready so the below check */
        /* Database ready check */
        PCDB_IsDBReady(&is_db_ready);
        if(XTRUE == is_db_ready)
        {
            /*Create the PCDB monitor session*/
            if (StartPCDBMonitorSessionForSRS() != OK)
            {
                sys_status = SYSTEM_STATUS_NOT_OK;
                UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,
                                "UMS_SRS_DM_Init",
                                "StartPCDBMonitorSessionForSRS failed !!!"));
            }
        }
    }

    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        /*Initialize the list handle with default values*/
        InitListHandles();
        f_ums_srs_dm_pcdb_sync_sem = OSSemCreate(0);
        f_ums_srs_dm_engine_sync_sem = OSSemCreate(0);
        if((f_ums_srs_dm_pcdb_sync_sem != NULL)&&(f_ums_srs_dm_engine_sync_sem != NULL))
        {
            sys_status = SYSTEM_STATUS_OK;
            status = OK;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        /*Set SRS Error codes to UMS*/
        UMS_SRS_DM_Err_Text_Init();
    }


    /*In case something fails, initialized components should be terminated*/
    if(!SYSTEM_STATUS_IS_OK(sys_status))
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"UMS_SRS_DM_Init","Initialization failed after Level: %d",init_level));
        switch(init_level)
        {
            case INIT_LEVEL_4:
           /*lint -e616*/
                PCDB_UnRegisterClient(f_srs_dm_pcdb_client_hndl);
            case INIT_LEVEL_3:
            /*lint -e616*/
                UMS_CAT_Term();
            case INIT_LEVEL_2:
            /*lint -e616*/
                UMS_BM_Term();
            case INIT_LEVEL_1:
            /*lint -e616*/

                UMS_SRS_Term();
                break;
            default:
                break;
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StopPCDBMonitorSessionForSRS
 *  Description   : Stops update session with PCDB which will
 *                  further result in not receiving update notifications from PCDB
 *  Parameters    : None
 *
 *
 *
 *  Changes       : None
 *  Returns       : None
 ******************************************************************************/
void StopPCDBMonitorSessionForSRS()
{
    PCDB_ReleaseSession(f_pcdb_monitor_session_hndl);
    f_pcdb_monitor_session_hndl = PCDB_INVALID_SESSION_HANDLE; /* ULive01730682 */
}

/*******************************************************************************
 *
 *  Function Name : StartPCDBMonitorSessionForSRS
 *  Description   : Creates and starts a search session with PCDB which will
 *                  be active to receive update notifications from PCDB
 *  Parameters    : None
 *
 *
 *
 *  Changes       : None
 *  Returns       : OK - If successful
 *                  NOT_OK - On Failure
 ******************************************************************************/
STATUS StartPCDBMonitorSessionForSRS()
{
    STATUS status = NOT_OK;
    XSTATUS pcdb_stat;
    PCDB_SESSION_DATA session_data;
    UMS_SRS_DM_FUNC_ENTRY();

    if(f_pcdb_monitor_session_hndl == PCDB_INVALID_SESSION_HANDLE)
    {
        session_data.session_type = PCDB_SESSION_TYPE_UPDATE;
        pcdb_stat = PCDB_CreateSessionEx(f_srs_dm_pcdb_client_hndl,
                                         session_data,&f_pcdb_monitor_session_hndl);
        if(pcdb_stat == XSTATUS_OK)
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "StartPCDBMonitorSessionForSRS","PCDB_CreateSessionEx Success"));
            status = OK;
        }
        else
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "StartPCDBMonitorSessionForSRS",
                            "PCDB_CreateSessionEx failed with status = %u ",pcdb_stat));
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : UMS_SRS_DM_IsValidListHandle
 *  Description   : Checks the validity of list handle passed by UMS. This will
 *                  be called before accessing the list passed by UMS.
 *  Parameters    : *list_handle => List handle passed by UMS
 *
 *
 *
 *  Changes       : None
 *  Returns       : OK - If successful
 *                  NOT_OK - On Failure
 ******************************************************************************/
STATUS UMS_SRS_DM_IsValidListHandle(UMS_SRS_DM_SEARCH_LIST_HANDLE *list_handle)
{
    STATUS status = NOT_OK;
    UBYTE indx = 0;

    UMS_SRS_DM_FUNC_ENTRY();

    for(indx= 0; indx < MAX_NUM_OF_LIST_HANDLES; indx++)
    {
        if(list_handle == (&f_list_handle[indx]))
        {
            status = OK;
            break;
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : UMS_SRS_DM_GetFreeListHandle
 *  Description   : Returns the handle to a free list to pass objectids to UMS
 *  Parameters    : **list_handle => Pointer to hold the list handle
 *
 *
 *
 *  Changes       : None
 *  Returns       : OK - If successful
 *                  NOT_OK - If no free lists available
 ******************************************************************************/
STATUS UMS_SRS_DM_GetFreeListHandle(UMS_SRS_DM_SEARCH_LIST_HANDLE **list_handle)
{
    UBYTE indx;
    STATUS status = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    for (indx = 0; indx < MAX_NUM_OF_LIST_HANDLES; indx++)
    {
        if((f_list_handle[indx].pcdb_session_handle == PCDB_INVALID_SESSION_HANDLE)&&
        (f_list_handle[indx].object_ids == NULL))
        {
            *list_handle = (f_list_handle + indx);
            status = OK;
            break;
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

