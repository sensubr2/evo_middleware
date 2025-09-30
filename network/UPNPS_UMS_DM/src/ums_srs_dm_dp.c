/*  Copyright (c) 2012  : NDS Limited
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
*  File Name         : dp_ums_srs_dm.c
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
#include "type.h"
#include "apitype.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums_srs_dm_cbs_dp.h"
#include "ums_srs.h"
#include "ums_srs_dm_if.h"
#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "ums_cds.h"
#include "db_client_api.h"
#include "ums_srs_dm_dp.h"

#include "xtv1_037.h"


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

#define MAX_NUM_OF_LIST_HANDLES                  (5)
#define UNUSED_VARIABLE(x)  (x)
#define DB_PVR_INVALID_CLIENT_HANDLE    ((ULONG)-1)

/*Global defines*/
/* semaphore used by UMR_SRS_DM to pend on PCDB search notification(BookingList/BookingInfo) */
OS_EVENT *f_ums_srs_dm_pcdb_sync_sem = NULL;
/* semaphore used by UMR_SRS_DM to pend on Engine's reply for Signup info related requests */
OS_EVENT *f_ums_srs_dm_engine_sync_sem = NULL;

/*List handles*/
UMS_SRS_DM_SEARCH_LIST_HANDLE f_list_handle[MAX_NUM_OF_LIST_HANDLES];
static void InitListHandles(void);
static void UMS_SRS_DM_Err_Text_Init(void);
bool f_pvr_db_ready = false;

typedef struct ums_dm_srs_error_info
{
    uint32_t error_code;
    const char *upnp_error_text;
}UMS_DM_SRS_ERROR_INFO;

typedef struct _tag_ums_dm_srs_pvr_dv_client
{
    DBC_CLIENT_HANDLE handle;
    DBC_CLIENT_INFO info;
}UMS_DM_SRS_PVR_DB_CLIENT;

/*---------------------- Structures initilization----------------------*/

/*Planner DB client details for SRS */
static UMS_DM_SRS_PVR_DB_CLIENT  f_pvr_db_client =
{
    DB_PVR_INVALID_CLIENT_HANDLE,
    {
        "DP_UMS_SRS_DM",
        UMS_SRS_DM_DP_DBNotifyUpdateCB
    }
};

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
    {UPNP_ERROR_CODE_IPPV_PURCHASE_NOT_AVAILABLE             , "PPV Purchase/Booking is not allowed from CDApp"},
    {UPNP_ERROR_CODE_CARD_NOT_CONFIGURED                    , "Card Not Configured"},
    {UPNP_ERROR_CODE_PURCHASE_IN_PROGRESS                   , "Purchase is in progress"},
    {UPNP_ERROR_CODE_SYSTEM_BUSY                            , "System is busy"},
    {UPNP_ERROR_CODE_ACTION_NOT_ALLOWED                     , "Action not allowed"},
    {UPNP_ERROR_CODE_REQUIRED_PROPERTY                      , "Required Property"}
};

/* -----------------STATIC FUNCTIONS-----------------*/
static void UMS_SRS_DM_PVR_Update(void *payload);
static void UMS_SRS_DM_Err_Text_Init();
static STATUS CheckforBookingStatusandUpdateUMS(DBP_NOTIFY_PL *pl);

/* -----------------END STATIC FUNCTIONS-----------------*/

static void InitListHandles(void)
{
    UBYTE list_handle_index = 0;
    UMS_SRS_DM_FUNC_ENTRY();
    for(;list_handle_index < MAX_NUM_OF_LIST_HANDLES;list_handle_index++)
    {
        f_list_handle[list_handle_index].pcdb_session_handle = DB_INVALID_SESSION_HANDLE;
        f_list_handle[list_handle_index].object_ids = NULL;
        f_list_handle[list_handle_index].total_num_of_results = 0;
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
    for (indx = 0; indx < error_list_length ; indx++)
    {
        /* Ignore the status here because UMS might already have the same
           standard error code in its list */
        (void)UMS_SRS_SetUpnpErrorText(f_srs_error_list[indx].error_code,
                                       (const UMS_String)f_srs_error_list[indx].upnp_error_text);
    }
}

/*******************************************************************************
 *  Function Name : CheckforBookingStatusandUpdateUMS
 *  Description   : Checks for booking status/operation from Engine and also
 *                  updates UMS about the bookings
 *  Parameters    : [in] DBP_NOTIFY_PL => PVR DB UPDTATE PAYLOAD
 *                                     notification is received.
 *  Changes       : None
 *  Returns       : STATUS : NOT_OK/OK
 ******************************************************************************/

static STATUS CheckforBookingStatusandUpdateUMS(DBP_NOTIFY_PL *pl)
{
    UMS_SRS_DM_SEARCH_LIST_HANDLE *list_handle = NULL;
    STATUS status = NOT_OK;
    ULONG *prog_id_list = NULL;
    SYSTEM_STATUS ret_status = UMS_CAT_STATUS_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Entry. pl->reason: %d",pl->reason));

    status = UMS_SRS_DM_GetFreeListHandle(&list_handle);

    if ((status == OK)&&(list_handle != NULL))
    {
         prog_id_list = (ULONG *)UPNP_MGR_MemoryAllocate(sizeof(ULONG) * 1);/*As of now only one id per list supproted*/
         if (prog_id_list != NULL)
        {
            prog_id_list[0]= pl->identifier;
            /* populate the update info will be used by UMS */
            list_handle->object_ids = prog_id_list;
            list_handle->total_num_of_results = 1;

            switch (pl->reason)
            {
            /* An EVENT is booked for record/reminder */
            case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
            {
                list_handle->list_type = PVRDB_ADDED_EVENT_LIST;

                UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Event added in PVRDB"));
                ret_status = UMS_CAT_BookingsInserted((UMS_CAT_LIST_HANDLE)list_handle,list_handle->total_num_of_results);
                break;
            }
            /* A booking deleted */
            case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
            {
                UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Event DELETED in PVRDB"));
                list_handle->list_type = PVRDB_DELETED_EVENT_LIST;
                ret_status = UMS_CAT_BookingsDeleted((UMS_CAT_LIST_HANDLE)list_handle,list_handle->total_num_of_results);
                break;
            }
            /* A property of the booking is modified */
            case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
                {
                UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Event UPDATED in PVRDB"));
                list_handle->list_type = PVRDB_UPDATED_EVENT_LIST;
                ret_status = UMS_CAT_BookingsModified((UMS_CAT_LIST_HANDLE)list_handle,list_handle->total_num_of_results);
                break;
            }
            default:
                break;
            }
        }
    }
    else
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Free List handle not found"));
    }

    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckforBookingStatusandUpdateUMS",
        "UMS_CAT_XXX ret_status: %ld", ret_status));

    if (ret_status != UMS_CAT_STATUS_OK)
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckforBookingStatusandUpdateUMS",
          "UMS_CAT_STATUS_NOT OK ret_status: %ld", ret_status));

        UPNP_MGR_MemoryFree(prog_id_list);
        status = NOT_OK;
    }
    else
    {
      UMS_SRS_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckforBookingStatusandUpdateUMS",
        "status: %ld", status));
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Initilization of UMS SRS data module
 *
 *  param[in] void - None
 *
 *  Returns #STATUS : NOT_OK/OK
 *
 ******************************************************************************/
STATUS UMS_SRS_DM_Init(void)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    UBYTE init_level = 0;
    uint32_t *container_ids = NULL;
    SYSTEM_STATUS system_status = DP_API_STATUS_NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    /*Initialize SRS*/
    sys_status = UMS_SRS_Init();
    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        init_level = INIT_LEVEL_1;
        /*Fetch EPG container ID*/
        container_ids = (uint32_t *)UMS_DM_CDS_GetContainerIds();
        sys_status = UMS_SRS_ConfigureCDS(container_ids[EPG_CONT_ID_INDEX],UMS_CDS_INVALID_CONTAINER_ID,
                                          container_ids[PVR_CONT_ID_INDEX],UMS_CDS_INVALID_CONTAINER_ID);
    }

    /*Initialize BM interface*/
    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        sys_status = UMS_BM_Init();
        if (SYSTEM_STATUS_IS_OK(sys_status))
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

    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        system_status = DBC_RegisterClient(&(f_pvr_db_client.info),&(f_pvr_db_client.handle));
        if (system_status == DP_API_STATUS_OK)
        {
            init_level = INIT_LEVEL_4;
            system_status = DBP_RegisterClientHandle(f_pvr_db_client.handle);
            if (system_status == DP_API_STATUS_OK)
            {
                sys_status = SYSTEM_STATUS_OK;
            }
            else
            {
                sys_status = SYSTEM_STATUS_NOT_OK;
            }
        }
        else
        {
            sys_status = SYSTEM_STATUS_NOT_OK;
        }

        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"UMS_SRS_DM_Init","DBC_RegisterClient: sys_status[0x%x] handle[0x%x]",sys_status, f_pvr_db_client.handle));
    }

    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        /*Initialize the list handle with default values*/
        InitListHandles();
        f_ums_srs_dm_pcdb_sync_sem = OSSemCreate(0); /* SHIV : relook TODO: do we need this?????*/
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
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"UMS_SRS_DM_Init","Initialization failed after Level: %d",init_level));
        switch(init_level)
        {
            case INIT_LEVEL_4:
           /*lint -e616*/
                DBP_DeregisterClientHandle(f_pvr_db_client.handle);
                DBC_DeRegisterClient(f_pvr_db_client.handle);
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
    else
    {
        status = OK;
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/* DB callbacks */
/*******************************************************************************
 *  DB Callback registered for for receiving the update notification
 *
 *  param[in] client_handle - PVR DB client handle
 *  param[in] event - event defining the type of update
 *  param[in] payload - payload carries update
 *
 *  Returns #void
 *
 ******************************************************************************/
 void UMS_SRS_DM_DP_DBNotifyUpdateCB(
                    DBC_CLIENT_HANDLE   client_handle,
                    uint32_t            event,
                    void *              payload)
{
    UMS_SRS_DM_FUNC_ENTRY();

    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"UMS_SRS_DM_DP_DBNotifyUpdateCB",
                    "client_handle = %lu event: %x",client_handle, event));

    switch (event)
    {
        case EVENT_DBP_DB_CREATED:
            f_pvr_db_ready = true;
            break;

        case EVENT_DBP_DB_CLOSED:
            f_pvr_db_ready = false;
            break;
        case EVENT_DBP_DB_UPDATED:
        case EVENT_DBP_REMAINDER_UPDATED:
        case EVENT_DBP_REC_UPDATED:
                if (f_pvr_db_ready == true)
                {
                    UMS_SRS_DM_PVR_Update(payload);
                }
            break;
        default:
            /* Ignore events from other DBs */
            break;
    }
}

/*******************************************************************************
 *  Check for planner DB ready
 *  Returns bool#true - If Planner DB is ready
 *  Returns bool#false - If Planner DB not ready
 *
 ******************************************************************************/
bool UMS_SRS_DM_isPlannerDBReady(void)
{
    return f_pvr_db_ready;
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
 *  Description   : Get the free list handle.
 *  Parameters    : OUT *list_handle => List handle passed by UMS
 *  Changes       : None
 *  Returns       : OK - If successful
 *                  NOT_OK - On Failure
 ******************************************************************************/
STATUS UMS_SRS_DM_GetFreeListHandle(UMS_SRS_DM_SEARCH_LIST_HANDLE **list_handle)
{
    UBYTE indx;
    STATUS status = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    for (indx = 0; indx < MAX_NUM_OF_LIST_HANDLES; indx++)
    {
        if((f_list_handle[indx].pcdb_session_handle == DB_INVALID_SESSION_HANDLE)&&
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

/*******************************************************************************
 *  Function Name : UMS_SRS_DM_PVR_Update
 *  Description   : Handle SRS events from PVR DB
 *                  updates UMS about the bookings
 *  Parameters    : [in] void* => PVR DB UPDTATE PAYLOAD in notification is received.
 *  Changes       : None
 *  Returns       : None
 ******************************************************************************/
static void UMS_SRS_DM_PVR_Update(void *payload)
{
    DBP_NOTIFY_PL    *pl = (DBP_NOTIFY_PL *)payload;

    UMS_SRS_DM_FUNC_ENTRY();

    if (pl != NULL)
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMS_SRS_DM_PVR_UPDATE",
                "for progid = %ld reason = %ld & extra_data = %d",pl->identifier, pl->reason,
                pl->result.unsigned_val));

        switch (pl->reason)
        {
        /* CATALOG: Event added/deleted/changed notifications */
        case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
        case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
        case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
                CheckforBookingStatusandUpdateUMS(pl);
            break;

        /* CATALOG: Event PVR state notifications */
        case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
        case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
        case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
            break;

        /* CATALOG: Event Reminding state notifications */
        case E_XCATALOG_NOTIFY_PROGRAM_REMINDER:
            break;

        default:
            UMS_SRS_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMS_SRS_DM_PVR_UPDATE",
            "Unknown Type Notify message reason: %ld", pl->reason));
            break;
        }

    }
    return;
}

