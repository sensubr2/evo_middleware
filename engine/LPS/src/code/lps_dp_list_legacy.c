/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_dp_list.c
 *  \brief LPS event listing.
 *
 *  This module is responsible for legacy zapper event listing in LPS
 *
 *  \see lpsapi_list.h
 *  \see lps_list.h
 *
 *  $$Author: $
 */
/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include "string.h"
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xsignup.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apidld.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"
#include "service_common.h"
#include "system_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "dp_api.h"
#include "dp_db_planner.h"

#include "lpsapi_common.h"
#include "lpsapi_signup.h"
#include "lpsapi_list.h"
#include "lpsapi_book.h"
#include "lpsapi_init.h"
#include "lpsapi_corestubs.h"
#include "lpsapi_util.h"

#include "lps_list.h"
#include "lps_init.h"
#include "lps_debug.h"
#include "lps_util.h"
#include "lps_dp_xctlgser.h"
#include "lps_signup.h"
#include "lps_dvbeim.h"
#include "lps_service.h"
#include "lps_dp_book.h"
#ifdef FEATURE_FOLDER_SUPPORT
#include "lps_tag.h"
#endif /* FEATURE_FOLDER_SUPPORT */

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/

/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/
/*Static function used to Get/Create the Purchase History Info List*/
static void HistoryInfoListSortByPurchaseDate(
    _in_ HISTORY_INFO_FILTER *history_info_list_filter,
    _out_ PPV_HISTORY_INFO_LIST *ppv_history_info_list);

static XSTATUS GetHistoryInfoFromNvramHistoryInfoData(
    _in_ NVRAM_BOOKED_PROGRAM_HISTORY *nvram_history_info,
    _out_  HISTORY_INFO *history_info);

static XSTATUS GetHistoryInfoFromNvramPPVCardSlot(
    _in_ NVRAM_CARD_SLOT_PPVDATA * nvram_ppv_slot_data,
    _out_ HISTORY_INFO * history_info);

static XSTATUS CheckForHistoryInfoFilterType(HISTORY_INFO_FILTER *filter,
    NVRAM_BOOKED_PROGRAM_HISTORY *nvram_history_info,
    NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data);

static XSTATUS CheckForContentTypeFilter(ULONG filter_mask,
    NVRAM_BOOKED_PROGRAM_HISTORY *nvram_history_info);

static XSTATUS CheckForViewTypeFilter(ULONG filter_type_view,
    UBYTE nvram_viewed_flag);

static XSTATUS CheckForExpiryStatusFilter(ULONG expiry_status,
    ULONG nvram_expired_date);

static STATUS ReadSmartCardPPVDataAndUpdateNvramCardPPVData(
    _out_ NVRAM_CARD_SLOT_PPVDATA *nvram_card_slot_ppvdata, _in_ USHORT slot_index);

static void GetValuesBasedOnEntitlementTypeFilter(
                    _in_ ULONG filter_entitlement_type,
                    _out_ USHORT *nvram_base_slot,
                    _out_ USHORT *nvram_slot_to_use,
                    _out_ USHORT *max_history_bookings);

/*******************************************************************************
 *                        Public Function Definition                           *
 ******************************************************************************/

XSTATUS LPS_API_createHistoryInfoList(_in_  HISTORY_INFO_FILTER   *history_info_list_filter,
                                      _out_ PPV_HISTORY_INFO_LIST *ppv_historyinfo_list)
{
    XSTATUS xstatus             = XSTATUS_ERROR;
    STATUS status               = ERROR;
    USHORT  list_index          = 0;
    USHORT  nvram_slot_to_use   = 0;
    USHORT nvram_base_slot      = 0;
    USHORT max_history_bookings = 0;
    NVRAM_CARD_SLOT_PPVDATA          nvram_card_ppv_data    = {0};
    NVRAM_BOOKED_PROGRAM_HISTORY     nvram_history_info     = {0};
    USHORT user_list_size = 0;
#if defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY) || defined (FEATURE_ENABLE_GROUP_HISTORY)
    NVRAM_UNIFIED_CONTENT_IDENTIFIER nv_content_id = {0,};
#endif

   if ((NULL == history_info_list_filter) || (ppv_historyinfo_list == NULL))
   {
       LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_createHistoryInfoList: ",
           " Either of input parameters are NULL"));
       return xstatus;
   }
   LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_createHistoryInfoList", "Entry"));
   LPS_MUTEX_LOCK;

   GetValuesBasedOnEntitlementTypeFilter(history_info_list_filter->filter_entitlement_type,
                &nvram_base_slot, &nvram_slot_to_use, &max_history_bookings);

    user_list_size = ppv_historyinfo_list->ppv_history_info_list_size;
    ppv_historyinfo_list->ppv_history_info_list_size = 0;

   for (; ((nvram_slot_to_use - nvram_base_slot) < max_history_bookings)
            && (list_index < user_list_size); nvram_slot_to_use++)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_createHistoryInfoList: ",
            " nvram_slot_to_use =%d\n",nvram_slot_to_use));

        /* 1. Read the booked program history. */
        status = LPSLIST_ReadAndValidateBookedProgramHistory(&nvram_history_info, nvram_slot_to_use);

        /* 4. If valid entry, read Card Slot PPV Data. */
        if (status == OK)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_createHistoryInfoList: ",
                " LPSLIST_ReadAndValidateBookedProgramHistory : nvram_history_info.program_id =%d\n", nvram_history_info.program_id));

            if (((STORAGE_API_GetCardPPVData(&nvram_card_ppv_data, (nvram_slot_to_use - FIRST_NVRAM_PPV_SLOT)) != OK)
                && (nvram_slot_to_use < FIRST_NVRAM_SUBSCRIPTION_SLOT)) ||
                ((nvram_card_ppv_data.card_slot_ref == INVALID_NVRAM_SLOT_NUMBER)
                && (nvram_slot_to_use < FIRST_NVRAM_SUBSCRIPTION_SLOT)))
            {
                /*This means we dont have valid card info at nvram even though event is valid */
                /* read the smart card at the same slot and update the nvram card slot data also*/
                /* This candition will happen only when we did the OTA of new hostory info design change on the top of OLD*/
                status = ReadSmartCardPPVDataAndUpdateNvramCardPPVData(&nvram_card_ppv_data,
                            (nvram_slot_to_use - FIRST_NVRAM_PPV_SLOT));

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_createHistoryInfoList: ",
                    " ReadSmartCardPPVDataAndUpdateNvramCardPPVData status =%x\n", status));
            }
            else
            {
                status =OK; /*That mean data is availabe with nvram card area no need to go for card read*/
            }
        }
        if(status == OK)
        {
            /*Check for the Vaild Nvarm slot and for passed filters*/
            xstatus = CheckForHistoryInfoFilterType(history_info_list_filter,
                                           &nvram_history_info,&nvram_card_ppv_data);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_createHistoryInfoList: ",
                " CheckForHistoryInfoFilterType xstatus =%x\n", xstatus));

#if defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY) || defined (FEATURE_ENABLE_GROUP_HISTORY)
            if (xstatus == XSTATUS_OK)
            {
                if ((nvram_history_info.content_type == PPV_HISTORY_CONTENT_TYPE_GROUP) ||( nvram_history_info.content_type == PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN))
                {
                    if ((STORAGE_API_GetUnifiedContentIdentifier(&nv_content_id,
                        (nvram_slot_to_use - FIRST_NVRAM_PPV_SLOT)) == OK) &&
                        (nv_content_id.content_identifier[0] != '\0'))
                    {
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_createHistoryInfoList: ",
                            " content_identifier: [%s]", nv_content_id.content_identifier));

                        memcpy((ppv_historyinfo_list->history_info_list[list_index]).unified_content_identifier,
                                            nv_content_id.content_identifier,
                                            EPGE_NV_MAX_LOCATOR_URI_LENGTH);
                        xstatus = XSTATUS_OK;
                    }
                    else
                    {
                        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_createHistoryInfoList: ",
                            " content_identifier: [%s]", nv_content_id.content_identifier));
                        xstatus = XSTATUS_ERROR;
                    }
                }
                else
                {
                    memset((ppv_historyinfo_list->history_info_list[list_index]).unified_content_identifier, 0,
                        EPGE_NV_MAX_LOCATOR_URI_LENGTH);
                }
            }
#endif
            if(xstatus == XSTATUS_OK)
            {
                xstatus = GetHistoryInfoFromNvramHistoryInfoData(&nvram_history_info,
                                     &(ppv_historyinfo_list->history_info_list[list_index]));
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_createHistoryInfoList: ",
                    " GetHistoryInfoFromNvramHistoryInfoData xstatus =%x\n",xstatus));

                xstatus = GetHistoryInfoFromNvramPPVCardSlot(&nvram_card_ppv_data,
                                         &(ppv_historyinfo_list->history_info_list[list_index]));
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_createHistoryInfoList: ",
                    " GetHistoryInfoFromNvramPPVCardSlot xstatus =%x\n",xstatus));

                /*copy the NVRAM slot number */
                (ppv_historyinfo_list->history_info_list[list_index]).slot_number = nvram_slot_to_use;
                /*Make the increment in List size  at each valid Nvram Slot*/
                list_index++;
            }
        }
    } /*end of for loop*/

    ppv_historyinfo_list->ppv_history_info_list_size = list_index;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_createHistoryInfoList: ",
        " List size is ==%x\n", (ppv_historyinfo_list->ppv_history_info_list_size)));

    HistoryInfoListSortByPurchaseDate(history_info_list_filter, ppv_historyinfo_list);
    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_createHistoryInfoList", "Exit"));

    return XSTATUS_OK;
}

 /* Set the extende purchase data in NVRAM_BOOKED_PROGRAM_HISTORY  */
 STATUS LPS_API_SetExPurchaseData (_in_ USHORT slot_number,
                                   _in_ USHORT ex_ppv_data_len,
                                   _in_ UBYTE *ex_ppv_data)
 {
     XSTATUS status                                  =  XSTATUS_ERROR ;
     LOCATOR dvb_event_locator                       = {0};
     USHORT  first_nvram_ppv_slot                    = FIRST_NVRAM_PPV_SLOT;
     USHORT max_allowed_booking                      = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS;
     NVRAM_BOOKED_PROGRAM_HISTORY nvram_history_info = {0};

     LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_SetExPurchaseData", "Entry"));
     LPS_MUTEX_LOCK;

     if((ex_ppv_data != NULL) && (EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE >= ex_ppv_data_len)
         && (slot_number >= first_nvram_ppv_slot)
         && ((slot_number - first_nvram_ppv_slot) < max_allowed_booking))
     {
         if(STORAGE_API_GetBookedProgramHistory(&nvram_history_info, (USHORT)slot_number)== OK)
         {
             memcpy(nvram_history_info.ex_purchase_data ,ex_ppv_data, ex_ppv_data_len);
                /*Put the History Info in NVRAM */
             status = STORAGE_API_PutBookedProgramHistory(&nvram_history_info,slot_number,
                        &dvb_event_locator.loc.evt_ref);

             LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_SetExPurchaseData: ",
                "STORAGE_API_PutBookedProgramHistory () Status = %d ", status));
         }
     }

     LPS_MUTEX_UNLOCK;
     LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_SetExPurchaseData", "Exit"));
     return status;
 }

#ifdef FEATURE_BOOKMARKS
 XSTATUS LPS_API_CreateBookmarkList( _in_  LOCATOR *xtv_event_loc,
                                     _out_ ULONG   *bookmark_list,
                                     _out_ USHORT  *bookmark_list_size )
 {
    XSTATUS              xstatus                = XSTATUS_ERROR;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL;
    XULONG              bookmark_index          = 0;
    XULONG              bookmark_cnt            = 0;
    USHORT              user_list_size = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_CreateBookmarkList", "Entry"));
    LPS_MUTEX_LOCK;

    if(xtv_event_loc != NULL && bookmark_list_size != NULL )
    {
        user_list_size = *bookmark_list_size;
        *bookmark_list_size = 0;

        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        xstatus  = LPSXCTLGSER_GetXTVEventProgramHandler( catalog_handle, xtv_event_loc, &program_handle);
        if(xstatus == XSTATUS_OK && program_handle != XPROGHANDLE_ILLEGAL)
        {
            if(bookmark_list != NULL)
            {
                xstatus = LPSXCTLGSER_GetXTVEventTotalBookMarks(catalog_handle, program_handle,&bookmark_cnt);
                while((xstatus == XSTATUS_OK) && (bookmark_index < bookmark_cnt) &&
                        (bookmark_index < user_list_size))
                {
                    xstatus = LPSXCTLGSER_GetXTVEventBookMark(  catalog_handle,   program_handle,
                                bookmark_index,   (XDURATION*)(bookmark_list + bookmark_index));
                    bookmark_index++;
                }
            }
        }
        *bookmark_list_size = (USHORT)bookmark_index;
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_CreateBookmarkList", "Exit"));
    return xstatus;
}
#endif /* FEATURE_BOOKMARKS */

STATUS LPS_API_GetNextXTVEventInfo(_in_ XTV_EVENT_FILTER *xtv_filter,
                                    _out_ BOOLEAN *event_scheduled,
                                    _out_ ULONG *duration_to_start)
 {
     LONG time_diff = 0;
     STATUS status = ERROR;
     ULONG current_time = 0;
     XTIME evt_start_time = {0};
     XPROGRAM_ID  next_prog_id = 0;
     XSTATUS xstatus = XSTATUS_ERROR;
     XCATHANDLE  catalog_handle = XCATHANDLE_ILLEGAL;

     if ((NULL == event_scheduled) || (NULL == event_scheduled) || (NULL == duration_to_start))
     {
         LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetNextXTVEventInfo: ",
             "returning with NULL param"));

        return status;
     }

     LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetNextXTVEventInfo", "Entry"));
     LPS_MUTEX_LOCK;

     *event_scheduled = FALSE;
     catalog_handle = LPSXCTLGSER_GetXTVFilterCatalogHandle();

     xstatus = LPSXCTLGSER_SetFilterData(catalog_handle,
                             xtv_filter->xtv_evt_filter_data);

     if (xstatus == XSTATUS_OK)
     {
         xstatus = LPSXCTLGSER_SetXTVCatalogFilterAndSort(catalog_handle,
                             xtv_filter->xtv_evt_filter_xfilter_type,
                             xtv_filter->xtv_evt_filter_xsort_type);
         if (xstatus == XSTATUS_OK)
         {
             xstatus = LPSXCTLGSER_GetNextRecordingInfo(catalog_handle,
                             &next_prog_id, &evt_start_time);

             if ((xstatus == XSTATUS_OK) && (evt_start_time.time != 0))
             {
                 *event_scheduled = TRUE;
                 LPS_UTIL_GetCurrentUTCTimeAsLong(&current_time);
                 time_diff = evt_start_time.time - current_time;

                 if (time_diff < 0)
                 {
                     time_diff = 0;
                 }
                 *duration_to_start = (ULONG) time_diff;
             }
         }
         else
         {
             LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetNextXTVEventInfo: ",
                "LPSXCTLGSER_SetXTVCatalogFilterAndSort failed"));
         }
     }
     else
     {
         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetNextXTVEventInfo: ",
            "LPSXCTLGSER_SetFilterData failed"));
     }

     if (xstatus == XSTATUS_OK)
     {
         status = OK;
     }
     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetNextXTVEventInfo: ",
        " duration_to_start[%u] return[%d]", *duration_to_start, status));

     LPS_MUTEX_UNLOCK;
     LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetNextXTVEventInfo", "Exit"));
     return status;
 }


 /*******************************************************************************
 *                        Local Function Definition                           *
 ******************************************************************************/

/****************************** PUBLIC FUNCTION *******************************/

/*************************************************************************************
Below function will validate the booked program history based on content type.

1. For Group Content No need to check program Id ,as this will be NULL.
2. For Other Content Type need to verify Program Id, it shouldn't be NULL nor INVALID.
***************************************************************************************/

STATUS LPSLIST_ReadAndValidateBookedProgramHistory(
                    _in_out_ NVRAM_BOOKED_PROGRAM_HISTORY *booked_prog,
                    _in_ USHORT  nvram_slot_number)
{
    STATUS  status              = ERROR;
#if defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY) || defined (FEATURE_ENABLE_GROUP_HISTORY)
    NVRAM_UNIFIED_CONTENT_IDENTIFIER nv_content_id = {0,};
    LOCATOR cu_locator = {0};
#endif

    if (STORAGE_API_GetBookedProgramHistory(booked_prog, nvram_slot_number)== OK)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSLIST_ReadAndValidateBookedProgramHistory: ",
            "event name [%s]content_type = %x", booked_prog->event_name, booked_prog->content_type));

        /* 2. Check the content type for this NVRAM item. */
        if (booked_prog->content_type != PPV_HISTORY_CONTENT_TYPE_GROUP)
        {
            /* 3a. It is legacy history format. Validate catalog_id and program_id. */
            if ((booked_prog->program_id != NVRAM_ILLEGAL_PROGRAM_ID)&&
               (booked_prog->program_id != INVALID_PROGRAM_ID))
            {
                /* Entry valid. */
                status = OK;
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSLIST_ReadAndValidateBookedProgramHistory: ",
                    "Invalid prog id"));
            }
        }
#if defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY) || defined (FEATURE_ENABLE_GROUP_HISTORY)
        else
        {
            /* 3b. It is Group History. Read content identifier and validate it. */
            if (STORAGE_API_GetUnifiedContentIdentifier(&nv_content_id,
                    (nvram_slot_number - FIRST_NVRAM_PPV_SLOT)) == OK)
            {
                /* Entry valid. */
                status = LPS_API_UTIL_GetLocatorFromCU(nv_content_id.content_identifier, &cu_locator);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSLIST_ReadAndValidateBookedProgramHistory: ",
                    "LPS_API_UTIL_GetLocatorFromCU() [%d]", status));
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSLIST_ReadAndValidateBookedProgramHistory: ",
                    "STORAGE_API_GetUnifiedContentIdentifier() failed"));
            }
        }
#endif
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSLIST_ReadAndValidateBookedProgramHistory: ",
        "return status [%d]", status));

    return status;
}

/******************************* STATIC FUNCTION *******************************/

static STATUS getXSortTypeFromAppXSort(XTV_EVENT_XSORT_TYPE xtv_xsort_type, XSORT_FUNC_TYPE *xsort_type)
 {
     STATUS status = ERROR;

     switch(xtv_xsort_type)
     {
         case XTV_EVENT_XSORT_TYPE_NONE          :
             *xsort_type = E_XSORT_NONE;
             break;

         case XTV_EVENT_XSORT_TYPE_START_TIME    :
             *xsort_type = E_XSORT_TIME;
             break;

         case XTV_EVENT_XSORT_TYPE_NAME          :
             *xsort_type = E_XSORT_ALPHABETICALLY;
             break;

         case XTV_EVENT_XSORT_TYPE_COPY_INDEX      :
             *xsort_type = E_XSORT_COPY_INDEX;
             break;
         case XTV_EVENT_XSORT_TYPE_TIME_REVERSE:
            *xsort_type = E_XSORT_TIME_REVERSE;
             break;

         case XTV_EVENT_XSORT_TYPE_START_TIME_DOWNLOADED_BY_END_TIME:
             *xsort_type = E_XSORT_TIME_DOWNLOADED_BY_END_TIME;
             break;

         case XTV_EVENT_XSORT_TYPE_DOWNLOADED_FIRST:
             *xsort_type = E_XSORT_DOWNLOADED_FIRST;
             break;

         case XTV_EVENT_XSORT_TYPE_EXPIRATION_TIME:
             *xsort_type = E_XSORT_EXPIRATION_TIME;
             break;

         case XTV_EVENT_XSORT_TYPE_DOWNLOADED_BY_END_TIME_DESCENDGING:
             *xsort_type = E_XSORT_DOWNLOADED_BY_END_TIME_DESCENDING;
             break;

         case XTV_EVENT_XSORT_TYPE_DURATION_ASCENDING:
             *xsort_type = E_XSORT_DURATION_ASCENDING;
             break;

         case XTV_EVENT_XSORT_TYPE_DURATION_DESCENDING:
             *xsort_type = E_XSORT_DURATION_DESCENDING ;
             break;

         case XTV_EVENT_XSORT_TYPE_CHANNEL_NAME_0_Z:
             *xsort_type = E_XSORT_ALPHABETICALLY_CHANNELNAME;
             break;

         default:
             LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "getXSortTypeFromAppXSort: ",
                "Unknown Type xtv_xsort_type = %ul\n",xtv_xsort_type));
             break;
     }

     return status;
 }

static STATUS ReadSmartCardPPVDataAndUpdateNvramCardPPVData(_out_ NVRAM_CARD_SLOT_PPVDATA *nvram_card_slot_ppvdata,
    _in_ USHORT slot_index)
{
    STATUS  status = ERROR;
    GCA_STATUS  gca_status  = GCA_NOT_SUPPORTED;
    CA_IPPV_ACCOUNT_SLOT_DATA data  = {0};
    CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID extra_data    = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "ReadSmartCardPPVDataAndUpdateNvramCardPPVData on smart card updat", "Entry"));

    if((nvram_card_slot_ppvdata != NULL) && (INVALID_NVRAM_SLOT_NUMBER != slot_index))
    {
        gca_status = APICaReadCardSlot(CA_ACCOUNT_SLOT_PPV,
                                      (TAG)(ULONG)slot_index,
                                      (void *)(&data),
                                      TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID,
                                      (void *)(&extra_data));

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ReadSmartCardPPVDataAndUpdateNvramCardPPVData: ",
            " APICaReadCardSlot gca_status = %d ", gca_status));

        if(gca_status == GCA_OK)
        {
            nvram_card_slot_ppvdata->expiration_date    = data.expiration_date;
            nvram_card_slot_ppvdata->purchase_date  = extra_data.purchase_date;
            nvram_card_slot_ppvdata->viewed_flag    = data.viewed;
            nvram_card_slot_ppvdata->reported_flag  = data.reported;
            nvram_card_slot_ppvdata->card_slot_ref  = slot_index;

            status = STORAGE_API_PutCardPPVData(nvram_card_slot_ppvdata,slot_index);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ReadSmartCardPPVDataAndUpdateNvramCardPPVData: ",
                "STORAGE_API_PutCardPPVData Status = %d at slot number = %d ",status,slot_index));
         }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ReadSmartCardPPVDataAndUpdateNvramCardPPVData: ",
                "Error at APICaReadCardSlot"));
        }
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"ReadSmartCardPPVDataAndUpdateNvramCardPPVData",
        "Exit:: status = %d", status));

    return status;
}



/******************************************************************************
 *
 *  Function Name : CheckForHistoryInfoFilterType
 *  Description   : Check for filters to create the History Info List
 *  Changes       :
 *  Returns       : XSTATUS
 *
 *****************************************************************************/
static XSTATUS CheckForHistoryInfoFilterType( HISTORY_INFO_FILTER *filter,
                                              NVRAM_BOOKED_PROGRAM_HISTORY *nvram_history_info,
                                              NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if ( nvram_history_info != NULL && nvram_card_ppv_data !=NULL)
    {
        xstatus = CheckForContentTypeFilter(filter->filter_content_type_mask, nvram_history_info);
        if(xstatus == OK)
        {
            xstatus = CheckForViewTypeFilter(filter->filter_view_type,nvram_card_ppv_data->viewed_flag);
        }
        /* EST/BuyToOwn Group PDL Assets Should be listed in History even though Expired*/
        if((OK == xstatus) && (((UBYTE)filter->filter_content_type_mask & (nvram_history_info->content_type)) != PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN))
        {
            xstatus = CheckForExpiryStatusFilter(filter->expiration_status, nvram_card_ppv_data->expiration_date);
        }
    }
    return xstatus;
}


/******************************************************************************
 *
 *  Function Name : CheckForContentTypeFilter
 *  Description   : Check for the content typew filter pass by application
 *                  for PPV History Info from NVRAM
 *  Changes       :
 *  Returns       : XSTATUS
 *
 *****************************************************************************/
static XSTATUS CheckForContentTypeFilter(ULONG filter_mask, NVRAM_BOOKED_PROGRAM_HISTORY *nvram_history_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckForContentTypeFilter: ",
        " filter_mask = %ld nvram_history_info->content_type = %d ", filter_mask,nvram_history_info->content_type));

    if(((UBYTE)filter_mask & (nvram_history_info->content_type)) != 0)
    {
        xstatus = XSTATUS_OK;
    }

    return xstatus;
}


/******************************************************************************
 *
 *  Function Name : CheckForViewTypeFilter
 *  Description   : Check for the view type filter [viewed / Notviiewed / All]
 *                  pass by application for PPV History Info from NVRAM
 *  Changes       :
 *  Returns       : XSTATUS
 *
 *****************************************************************************/
static XSTATUS CheckForViewTypeFilter(ULONG filter_type_view,UBYTE nvram_viewed_flag)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    switch(filter_type_view)
    {
        case VIEW_TYPE_VIEWED:
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckForViewTypeFilter: ",
                " VIEW_TYPE_VIEWED : nvram_viewed_flag = %d ",nvram_viewed_flag));

            if(nvram_viewed_flag)
            {/*Check at Nvram PPV card slot value wether data is viewed or not*/
                xstatus = XSTATUS_OK;
            }
            break;
        case VIEW_TYPE_NOT_VIEWED:
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckForViewTypeFilter: ",
                " VIEW_TYPE_NOT_VIEWED : nvram_viewed_flag = %d ", nvram_viewed_flag));

            if(!(nvram_viewed_flag))
            {
                xstatus = XSTATUS_OK;
            }
            break;
        case VIEW_TYPE_ALL:
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckForViewTypeFilter: ",
                " VIEW_TYPE_ALL "));

            xstatus = XSTATUS_OK;
            break;
        default:
            xstatus = XSTATUS_ERROR;
            break;
    }
    return xstatus;
}

/******************************************************************************
 *
 *  Function Name : CheckForExpiryStatusFilter
 *  Description   : Check for the expiry status filter [Expired / Not-Expired / All]
 *                  pass by application for PPV History Info from NVRAM
 *  Changes       :
 *  Returns       : XSTATUS
 *
 *****************************************************************************/
static XSTATUS CheckForExpiryStatusFilter(ULONG expiry_status,ULONG nvram_expired_date)
{
    XSTATUS         xstatus             = XSTATUS_ERROR;
    NDS_TIME        nds_time         = {0};
    ULONG            current_time    = 0;
    STATUS          status               = ERROR;

    /* Get the system current time and convert it to ANSI time */
    status = APIGetUtcNdsCurrentTime(&nds_time);
    status |= APINdsTimeToAnsiTimeType(&nds_time, &current_time);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CheckForExpiryStatusFilter: ",
                " expiry_status = %d ", expiry_status));

    switch(expiry_status)
    {
        case EXPIRATION_STATUS_NOT_EXPIRED:
            if ((OK == status) && (nvram_expired_date > current_time))
            {
                xstatus = XSTATUS_OK;
            }
            break;

        case EXPIRATION_STATUS_EXPIRED:
            if ((OK == status) && (nvram_expired_date <= current_time))
            {
                xstatus = XSTATUS_OK;
            }
            break;

        case EXPIRATION_STATUS_ALL:
            xstatus = XSTATUS_OK;                       /* Dont do any filtering, since application wants all the assets */
            break;

        default:
            xstatus = XSTATUS_ERROR;
            break;
    }
    return xstatus;
}


/******************************************************************************
 *
 *  Function Name : GetHistoryInfoFromNvramHistoryInfoData
 *  Description   : Get the Data from Nvram structure to History Info Structure
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : XSTATUS
 *
 *****************************************************************************/
static XSTATUS GetHistoryInfoFromNvramHistoryInfoData(
                                _in_ NVRAM_BOOKED_PROGRAM_HISTORY *nvram_history_info,
                                _out_  HISTORY_INFO *history_info)
{
    XSTATUS     xstatus  = XSTATUS_ERROR;

    if(nvram_history_info != NULL && history_info != NULL )
    {
        /*Copy the Evnet Name from NVRAM slot*/
        memcpy(history_info->event_name,nvram_history_info->event_name,
                                                  EPGE_NV_MAX_EVENT_NAME_SIZE);

        /*Extract only the event name from the full event name*/
        LPSSIGNUP_ExtractEventName(nvram_history_info->event_name,
            history_info->parsed_event_name);

        /*Copy the epg buffer [Ex purchase Info] from NVRAM slot*/
        memcpy(history_info->ex_purchase_data,nvram_history_info->ex_purchase_data,
                                                  EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE);

        /* Form the price string from price value and currency_format_num */
        LPSLIST_FormStringFromPriceValue(nvram_history_info->price_value,
            nvram_history_info->currency_format_num,history_info->price_array);

        /*Copy the content Type [VOD/PDL/DSAT], programID and catalog ID*/
        history_info->content_type  = nvram_history_info->content_type;
        history_info->programme_id  = nvram_history_info->program_id;
        history_info->catalog_id    = nvram_history_info->catalog_id;
        xstatus = XSTATUS_OK;
    }
    return xstatus;
}


/******************************************************************************
 *
 *  Function Name : GetHistoryInfoFromNvramPPVCardSlot
 *  Description   : Get the nvram ppv card slot Data to History Info Structure
 *  Parameters    :
 *  Changes       :
 *  Returns       : XSTATUS
 *
 *****************************************************************************/
 static XSTATUS GetHistoryInfoFromNvramPPVCardSlot( _in_ NVRAM_CARD_SLOT_PPVDATA *nvram_ppv_slot_data,
                                                    _out_ HISTORY_INFO *history_info)
{
        XSTATUS     xstatus  = XSTATUS_ERROR;

        if( nvram_ppv_slot_data != NULL && history_info != NULL )
        {
            history_info->purchase_date     = nvram_ppv_slot_data->purchase_date;
            history_info->expiration_date   = nvram_ppv_slot_data->expiration_date;
            history_info->viewed            = nvram_ppv_slot_data->viewed_flag;
            xstatus = XSTATUS_OK;
        }
        return xstatus;
}



/******************************************************************************
 *
 *  Function Name : HistoryInfoListSortByPurchaseDate
 *  Description   : Sort the History Info List Based on the Purchase Date
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 *****************************************************************************/
static void HistoryInfoListSortByPurchaseDate(_in_ HISTORY_INFO_FILTER *history_info_list_filter,
    _out_ PPV_HISTORY_INFO_LIST *ppv_history_info_list)
{
    USHORT          start_index             = 0;
    USHORT          history_info_index      = 0;
    ULONG           date_time_1             = 0;
    ULONG           date_time_2             = 0;
    HISTORY_INFO    temp_history_info       = {{0}};

    for(start_index = 0;
            start_index<((ppv_history_info_list->ppv_history_info_list_size));
                                                                start_index++)
    {
        for(history_info_index=0;
              history_info_index<((ppv_history_info_list->ppv_history_info_list_size) -1);
                                                                 history_info_index++)
        {
              date_time_1 = ppv_history_info_list->history_info_list[history_info_index].purchase_date;
              date_time_2 = ppv_history_info_list->history_info_list[history_info_index +1].purchase_date;
    if(history_info_list_filter->filter_sort_type == XTV_EVENT_XSORT_TYPE_PURCHASE_DATE)
    {
        if(date_time_1 >date_time_2)
              {
                  temp_history_info = ppv_history_info_list->history_info_list[history_info_index];
                  ppv_history_info_list->history_info_list[history_info_index] =
                        ppv_history_info_list->history_info_list[history_info_index+1];

                  ppv_history_info_list->history_info_list[history_info_index+1]= temp_history_info;
               }
    }
    else if(history_info_list_filter->filter_sort_type == XTV_EVENT_XSORT_TYPE_PURCHASE_DATE_REVERSE)
    {
        if(date_time_1 <date_time_2)
              {
                 temp_history_info = ppv_history_info_list->history_info_list[history_info_index];
                 ppv_history_info_list->history_info_list[history_info_index] =
                    ppv_history_info_list->history_info_list[history_info_index+1];

                 ppv_history_info_list->history_info_list[history_info_index+1]= temp_history_info;
              }
    }
        }
    }
}

/******************************************************************************
 *
 *  Function Name : GetValuesBasedOnEntitlementTypeFilter
 *  Description   : Update the slot values(base slot, slot to use,
 *                  maximum history booking).
 *  Changes       : Update nvram_base_slot, max_history_booking, nvram_slot_to_use
 *  Returns       : void
 *
 *****************************************************************************/
static void
    GetValuesBasedOnEntitlementTypeFilter(_in_ ULONG filter_entitlement_type, _out_ USHORT *nvram_base_slot,
            _out_ USHORT *nvram_slot_to_use, _out_ USHORT *max_history_bookings)
{
#ifdef FEATURE_ENABLE_SUBSCRIPTION_HISTORY
    /* If both Subscription and PPV history requested. */
    if (IS_IPPV_ENTITLEMENT(filter_entitlement_type)
        && (IS_SUBCRIPTION_ENTITLEMENT(filter_entitlement_type)))
    {
        *nvram_slot_to_use = FIRST_NVRAM_PPV_SLOT;
        *max_history_bookings = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS;
    }
    /* If only Subscription history requested. */
    else if (IS_SUBCRIPTION_ENTITLEMENT(filter_entitlement_type))
    {
        *nvram_slot_to_use = FIRST_NVRAM_SUBSCRIPTION_SLOT ;
        *max_history_bookings = EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS;
    }
    /* If nothing is mentioned by application or only PPV. */
    else
#endif
    {
        *nvram_slot_to_use = FIRST_NVRAM_PPV_SLOT;
        *max_history_bookings = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS;
    }

    *nvram_base_slot = *nvram_slot_to_use;
}

