/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_list.c
 *  \brief LPS event listing.
 *
 *  This module is responsible for event listing in LPS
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

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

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
#include "lps_xctlgser.h"
#include "lps_signup.h"
#include "lps_dvbeim.h"
#include "lps_service.h"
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

static void SetXTVEventListFilterCallBacks(_in_ XCATHANDLE *xtv_catalog_handle,
    _in_ XTV_EVENT_FILTER *xtv_evt_filter);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS CurrentFutureRecordListCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS OnceManualRecordListCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS ReviewBufferEventListCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS RegularBookingListCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XSTATUS createXTVEventList(_in_ XCATHANDLE xtv_cat_handle,
   _in_ XTV_EVENT_FILTER *xtv_evt_filter, _out_ XTV_EVENT_LIST *xtv_evt_list);

static STATUS getXFilterTypeFromAppXFilter(XTV_EVENT_XFILTER_TYPE xtv_xfilter_type,
    XFILTER_FUNC_TYPE *xfilter_type);

static void GetFilterAndSortTypeFromXTVEventFilter(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
    _out_ XFILTER_FUNC_TYPE   *xtv_filter_type, _out_ XSORT_FUNC_TYPE *xtv_sort_type);

static XSTATUS GetEventBookedList(_in_ XCATHANDLE catalog_handle,
    _in_ XTV_EVENT_FILTER *xtv_evt_list_filter, _in_out_ XTV_EVENT_LIST *xtv_evt_list);

static XSTATUS GetXTVEventList(_in_ XCATHANDLE xtv_cat_handle,
    _in_ XPROGHANDLE xtv_prog_handle, _in_out_ XTV_EVENT_LIST *xtv_evt_list,
    _in_ XTV_EVENT_FILTER *xtv_evt_filter);

static void GetCollectionTypeMask(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
                               _out_ XTV_EVENT_COLLECTION_TYPE_MASK* coll_type_mask);

static BOOLEAN GetCollectionEvents(_in_ XCATHANDLE catalog_handle,
                                _in_ XPROGHANDLE program_handle,
                                _in_ XTV_EVENT_FILTER *xtv_evt_filter);

static BOOLEAN IsEventViewed(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
                                _in_ XTV_EVENT_FILTER *xtv_evt_filter);

static BOOLEAN MatchesGenre(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XTV_EVENT_FILTER *xtv_evt_filter);

static BOOLEAN MatchesEpgInfo(_in_ XCATHANDLE catalog_handle, _in_ LOCATOR *xtv_locator,
    _in_ XTV_EVENT_FILTER *xtv_evt_filter);

static BOOLEAN IsCategoryNegated(_in_ XTV_EVENT_FILTER *xtv_event_filter);

static XTV_EVENT_RECORD_STATUS_MASK getRecordStatusMaskFromRecordStatus(
    XTV_EVENT_RECORD_STATUS evt_record_status);

static void GetValuesBasedOnEntitlementTypeFilter(
                    _in_ ULONG filter_entitlement_type,
                    _out_ USHORT *nvram_base_slot,
                    _out_ USHORT *nvram_slot_to_use,
                    _out_ USHORT *max_history_bookings);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS RecordingListCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS FailedBookingListCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS KeepListCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS NotViewedListCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS BookedForRecordListCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS Recorded_Full_Partial_Callback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS SeriesBookingListCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS DownloadedAndFailedRegularEventCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS CollectionInfoCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS EventRecordStatusCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS UCRIDEventCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS EventPrivateEPGDataMatchCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS FolderMatchCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS ServiceFilterCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS DurationWindowFilterCallback(
    _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS NonSeriesDelimiterEventFilterCallback(
     _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
     _in_ XPROGRAM_ID xtv_event_id, void * data);

static XTV_APP_EVENT_FILTER_CALLBACK_STATUS SeriesAssociatedEventFilterCallback(
         _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
     _in_ XPROGRAM_ID xtv_event_id, void * data);

/* static function Used to SET the PPV History Info in NVRAM*/
static BOOLEAN
    CompareCurrencyFormats(NVRAM_CURRENCY_FORMAT *nvram_currency_format,
                           CA_PRICE_DISPLAY off_air_currency_format);

static STATUS
    UpdateSavedCurrencyFormat(UBYTE *currency_format_slot,
                              CA_PRICE_DISPLAY off_air_currency_format);

#ifdef FEATURE_IP_PDL
/* This function is to find whether the given Content type is Regular or not */
static BOOLEAN IsContentTypeRegular(_in_ UBYTE content_type);
#endif /* FEATURE_IP_PDL*/

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/* PRS - Depedency has to be removed & then this API needs to be moved to LPS.
         Till then static scope is removed */
extern BOOLEAN IsProfileServicePresent(_in_ LOCATOR *xtv_loc);
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

#ifdef ENABLE_EMD_SUPPORT
extern XSTATUS LPSDP_FindAllRefEventsByIpProgramLocExt(_in_ IP_EVENT_LOC *ip_locator,
        _in_out_ ULONG *num_items_found, _out_ ULONG *program_id_list);
#endif

/*******************************************************************************
 *                        Public Function Definition                           *
 ******************************************************************************/

XSTATUS LPS_API_GetEventList(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
    _out_ XTV_EVENT_LIST *xtv_evt_list)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATHANDLE  catalog_handle  = XCATHANDLE_ILLEGAL;

    if ((NULL == xtv_evt_filter) || (NULL == xtv_evt_list) || (NULL == xtv_evt_list->xtv_event_id_list))
    {
        return xstatus;
    }
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetEventList", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVFilterCatalogHandle();
    xstatus = createXTVEventList(catalog_handle, xtv_evt_filter, xtv_evt_list);

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetEventList", "Exit"));
    return xstatus;
}

/* */
XSTATUS LPS_API_TotalBookedXTVEventInfo(XULONG *total_booked_event)
{
    XSTATUS         xstatus             = XSTATUS_ERROR         ;
    XCATHANDLE      catalog_handle      = XCATHANDLE_ILLEGAL    ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_TotalBookedXTVEventInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if(total_booked_event != NULL)
    {
        catalog_handle = LPSXCTLGSER_GetXTVBookedprogramCatalogHandle();
        xstatus = LPSXCTLGSER_GetXTVEventListSize(catalog_handle, total_booked_event);
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_TotalBookedXTVEventInfo", "Exit"));
    return xstatus;
}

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


            if (xstatus == XSTATUS_OK)
            {
/* ULive02397365 - Changes to avoid storing content identifier for group asset purchase*/
#if defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY) || defined (FEATURE_ENABLE_GROUP_HISTORY)
                if ((nvram_history_info.content_type == PPV_HISTORY_CONTENT_TYPE_GROUP) ||
                    ( nvram_history_info.content_type == PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN) ||
                    ( nvram_history_info.content_type == PPV_HISTORY_CONTENT_TYPE_GROUP_ISU))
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
#else
                	status = OK;
#endif
            }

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

/*Check for the validity of program id from NVRAM PPV History structure to xtv*/
XSTATUS LPS_API_IsValidXTVProgramID(_in_ ULONG xtv_program_id)
{
    XSTATUS     xstatus         = XSTATUS_ERROR       ;
    XSTATUS     ret             = XSTATUS_ERROR       ;
    LOCATOR     event_locator   = {0}                 ;
    XCATHANDLE  catlog_handle   = XCATHANDLE_ILLEGAL  ;
    XPROGHANDLE program_handle  = XPROGHANDLE_ILLEGAL ;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_IsValidXTVProgramID", "Entry"));
    LPS_MUTEX_LOCK;

    catlog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

    event_locator.loc_type        = LOCATOR_TYPE_XTV_EVENT;
    event_locator.loc.xtv_prog_id = xtv_program_id;

    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catlog_handle,
                                            &event_locator,&program_handle);

    if((xstatus == XSTATUS_OK) &&(program_handle != XPROGHANDLE_ILLEGAL))
    {
        /*This will ensure that prodID present in NVRAM is still valid*/
        ret = XSTATUS_OK;
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_IsValidXTVProgramID", "Exit"));
    return ret;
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

XSTATUS LPS_API_GetActualEventListSize(_in_ XTV_EVENT_FILTER *xtv_evt_filter, _out_ XULONG *event_list_size)
 {
     XTV_EVENT_LIST xtv_event_list = {0};
     XSTATUS                     xstatus                 = XSTATUS_ERROR;
     XSORT_FUNC_TYPE      xtv_sort_type          = E_XSORT_NONE          ;
     XFILTER_FUNC_TYPE       xtv_filter_type         = E_XFILTER_NONE        ;
     XCATHANDLE           xtv_cat_handle         = XCATHANDLE_ILLEGAL             ;
     BOOLEAN             is_nearest_filter   = FALSE;
     XPROGHANDLE             xtv_prog_handle      = XPROGHANDLE_ILLEGAL   ;
     XFILTER_FUNC_TYPE client_filter_type = E_XFILTER_RECORDED;
     XSORT_FUNC_TYPE client_sort_type = E_XSORT_TIME;

     LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetActualEventListSize", "Entry"));
     LPS_MUTEX_LOCK;

     if((xtv_evt_filter != NULL) && (event_list_size != NULL))
     {
         xtv_evt_filter->xtv_evt_filter_list_order = XTV_EVENT_LIST_ORDER_NEXT;
         xtv_evt_filter->xtv_evt_filter_mask &= ~XTV_EVENT_FILTER_NUM_EVENT_MASK;

         GetFilterAndSortTypeFromXTVEventFilter(xtv_evt_filter, &xtv_filter_type, &xtv_sort_type);
         CLIENT_GetStaticRecordedProgramCatalogInfo(&client_filter_type, &client_sort_type);

         /* Use the already opened filter catalogs if possible */
         if(xtv_filter_type == E_XFILTER_BOOKED_CURR_RECORDING)
         {
             xtv_cat_handle = LPSXCTLGSER_GetXTVBookedprogramCatalogHandle();
         }
         else if(xtv_filter_type == client_filter_type)
         {
             xtv_cat_handle = LPSXCTLGSER_GetXTVRecordedprogramCatalogHandle();
         }

         if(xtv_cat_handle == XCATHANDLE_ILLEGAL)
         {
             SetXTVEventListFilterCallBacks(&xtv_cat_handle,xtv_evt_filter);

             /* if zeroth index of xtv_evt_app_filter_clbk is not NULL, then nearest filter is present */
             if(xtv_evt_filter->xtv_evt_app_filter_clbk[0] != NULL)
             {
                 is_nearest_filter = TRUE;
             }

             if(xtv_cat_handle == XCATHANDLE_ILLEGAL)
             {
                 xtv_cat_handle = LPSXCTLGSER_GetXTVFilterCatalogHandle();
                 xstatus = LPSXCTLGSER_SetXTVCatalogFilterAndSort(xtv_cat_handle, xtv_filter_type, xtv_sort_type);
             }
         }

         if(is_nearest_filter == FALSE)
         {
             xstatus = LPSXCTLGSER_GetXTVEventListSize(xtv_cat_handle,event_list_size);
         }
         else
         {
             /* E_XSORT_NONE need to be passed  for improving the performance Recomanded by PSC */
             xstatus = LPSXCTLGSER_OpenXTVEventList(xtv_cat_handle, E_XSORT_NONE, &xtv_prog_handle);
             GetXTVEventList(xtv_cat_handle, xtv_prog_handle, &xtv_event_list, xtv_evt_filter);
             *event_list_size = xtv_event_list.xtv_event_id_list_size;
         }
         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetActualEventListSize: ",
            "return status = %u, event_list_size = %lu",xstatus,*event_list_size));
     }

     LPS_MUTEX_UNLOCK;
     LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetActualEventListSize", "Exit"));
     return xstatus;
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

STATUS LPS_API_GetCurrentXTVEventInfo(_in_  LOCATOR *xtv_event_loc,
                                      _out_ BOOLEAN *event_scheduled,
                                      _out_ ULONG   *duration_to_start,
                                      _out_ ULONG   *event_duration)
{
    LONG                 time_diff           = 0;
    STATUS           status              = ERROR;
    XSTATUS          xstatus             = XSTATUS_ERROR;
    XULONG           time_to_start       = 0;
    XULONG           duration            = 0;
    ULONG                current_time        = {0};
    XPROGHANDLE      program_handle      = XPROGHANDLE_ILLEGAL;
    XCATHANDLE       catalog_handle      = XCATHANDLE_ILLEGAL;

    if ((NULL == event_scheduled) || (NULL == event_scheduled) || (NULL == duration_to_start)
        || (NULL == xtv_event_loc))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetCurrentXTVEventInfo: ",
            "returning with NULL param"));

       return status;
    }

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetCurrentXTVEventInfo", "Entry"));
    LPS_MUTEX_LOCK;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
    xtv_event_loc, &program_handle);

    if (xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventStartTime(catalog_handle,
        program_handle, &time_to_start);

        xstatus |= LPSXCTLGSER_GetXTVEventDuration(catalog_handle,
        program_handle, &duration);

        duration = (duration/NUMBER_OF_MILLISECONDS_PER_SEC);

        if(xstatus == XSTATUS_OK)
        {
            LPS_UTIL_GetCurrentUTCTimeAsLong(&current_time);
            time_diff = time_to_start - current_time;
            if (time_diff < 0)
            {
            if (current_time > (time_to_start + duration))
            {
            duration = 0;
            }
            else
            {
            duration+= time_diff;
            }
            time_diff = 0;
            }

            *duration_to_start = (ULONG) time_diff;
            *event_duration = duration;
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetCurrentXTVEventInfo: ",
            "Failed to get Prog handle"));
    }

    if (xstatus == XSTATUS_OK)
    {
        status = OK;
    }

    LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetCurrentXTVEventInfo: ",
        "duration_to_start[%u] duration[%u] return[%d]",
        *duration_to_start, *event_duration, status));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetCurrentXTVEventInfo", "Exit"));

    return status;
}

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

 /******************************************************************************
  *
  *  Function Name : GetPriceValueFromString
  *  Description   : Get the price value from price string to store in NVRAM
  *  Changes       :
  *  Returns       : XBOOL
  *
  *****************************************************************************/
STATUS LPSLIST_GetPriceValueFromString(  UBYTE* pubBuffer, ULONG* pulPriceVal,
                                        UBYTE* currencyFormatNumber)
{
    ULONG   ulIndex  = 0;
    USHORT  ulLength = 0;

    CA_PRICE_DISPLAY displayFormat;

    STATUS  status = ERROR;

    status = APICaUserGetPriceDisplayFormat(&displayFormat);
    *pulPriceVal = 0;
    status |= APIStrLen(pubBuffer, &ulLength);

    if( status==OK && ulLength > 0 )
    {
        for( ulIndex = 0; ulIndex < ulLength; ++ulIndex )
        {
            if( displayFormat.decimal_char != *(pubBuffer + ulIndex ) &&
                                        *(pubBuffer +ulIndex) >= '0'   &&
                                        *(pubBuffer +ulIndex) <= '9')
            {
                if( *pulPriceVal != 0 )
                {
                    *pulPriceVal =  *pulPriceVal * 10 +(*(pubBuffer + ulIndex ) - (ULONG) '0');
                }
                else
                {
                    *pulPriceVal +=  ( *(pubBuffer + ulIndex ) - (ULONG) '0' );
                }
            }
        }
    }

    return(UpdateSavedCurrencyFormat(currencyFormatNumber, displayFormat));
}

/****************************** PUBLIC FUNCTION *******************************/
/* Forms the price string from given price value and currency_format_num */
void LPSLIST_FormStringFromPriceValue(_in_  ULONG  price_value,
                                      _in_  UBYTE  currency_format_number,
                                      _out_ UBYTE* pub_buffer)
{
    NVRAM_CURRENCY_FORMAT currency_format = {0};
    CA_PRICE_DISPLAY    ca_currency_format   = {{0},{0},0,0,0};
    GCA_STATUS          gca_status           = GCA_NOT_SUPPORTED;
    CA_DATA             ca_data              = {0};
    STATUS              status               = ERROR;
    UBYTE   price_str[MAX_SPEND_LIMIT_STR]   = {0};

    if(pub_buffer != NULL)
    {
     status = STORAGE_API_GetCurrencyFormat(&currency_format, currency_format_number);
     if(status == OK)
     {
         memcpy(ca_currency_format.pre_symbol, currency_format.pre_symbol,PRE_SYMBOL_LENGTH);
         memcpy(ca_currency_format.post_symbol, currency_format.post_symbol,POST_SYMBOL_LENGTH);

         ca_currency_format.decimal_char     = currency_format.decimal_char;
         ca_currency_format.decimal_places   = currency_format.decimal_places;
         ca_currency_format.thousands_char   = currency_format.thousands_char;
         ca_data.buffer_length               = MAX_SPEND_LIMIT_STR;
         ca_data.buffer                      = price_str;

         gca_status = APICaFormPriceString(price_value, &ca_currency_format,&ca_data);

         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSLIST_FormStringFromPriceValue: ",
            "APICaFormPriceString gca_status= %x price_str = %s", gca_status,price_str));
     }

     if(gca_status == GCA_OK)
     {
         memcpy(pub_buffer, price_str, ca_data.data_length);
     }
     else
     {
         *pub_buffer = 0;
     }
    }
}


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
        else
        {

            /* 3b. It is Group History. Read content identifier and validate it. */
			/* ULive02397365 - Changes to avoid storing content identifier for group asset purchase*/
#if defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY) || defined (FEATURE_ENABLE_GROUP_HISTORY)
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
#else
            	status = OK;
#endif
        }

    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSLIST_ReadAndValidateBookedProgramHistory: ",
        "return status [%d]", status));

    return status;
}

/* Get the number of bookings in DB based on the given PPV Flag..if the ppv flag is FALSE,
   the below function  will get the number of Non-PPV bookings..if ppv flag is TRUE,the below
   function will get the number of PPV bookings */
USHORT LPSLIST_GetNumOfBookingsBasedonPPVFlag(_in_ BOOLEAN param_ppv_flag)
{
    XCATHANDLE      cat_handle = LPSXCTLGSER_GetXTVBookedprogramCatalogHandle();
    XSTATUS         xstatus = XSTATUS_ERROR;
    USHORT          cat_index = 0;
    XPROGHANDLE     x_prog_handle = XPROGHANDLE_ILLEGAL;
    XULONG          x_num_entries = 0;
    XBOOL           is_ippv = FALSE;
    USHORT          count = 0;

    xstatus = LPSXCTLGSER_GetXTVEventListSize(cat_handle, &x_num_entries);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSLIST_GetNumOfBookingsBasedonPPVFlag: ",
        "LPSXCTLGSER_GetXTVEventListSize xstatus[%d] x_num_entries[%u]", xstatus, x_num_entries));

    if (xstatus == XSTATUS_OK)
    {
        for (cat_index = 0;cat_index < x_num_entries;cat_index++)
        {
            if (cat_index == 0)
            {
                xstatus = LPSXCTLGSER_OpenXTVEventList(cat_handle, E_XSORT_NONE, &x_prog_handle);
            }
            else
            {
                xstatus = LPSXCTLGSER_GetXTVEventListNextProgramHandler(cat_handle, x_prog_handle, &x_prog_handle);
            }

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSLIST_GetNumOfBookingsBasedonPPVFlag: ",
                "XCATALOG Prog.Handle: Index[%d] xstatus[%d] x_prog_handle[%d]", cat_index, xstatus, x_prog_handle));

            if((xstatus == XSTATUS_OK) && (x_prog_handle != XPROGHANDLE_ILLEGAL))
            {
                xstatus = LPSXCTLGSER_IsIPPVBooking(cat_handle, x_prog_handle,&is_ippv);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSLIST_GetNumOfBookingsBasedonPPVFlag: ",
                    "LPSXCTLGSER_IsIPPVBooking xstatus[%d] is_ippv[%u]",xstatus,is_ippv));

                if ((xstatus == XSTATUS_OK) && (is_ippv == param_ppv_flag))
                {
                    count++;
                }
            }
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPSLIST_GetNumOfBookingsBasedonPPVFlag: ",
            "LPSXCTLGSER_GetXTVEventListSize failed to get the list size"));
    }

    return count;
}






/******************************* STATIC FUNCTION *******************************/

 static void SetXTVEventListFilterCallBacks(_in_ XCATHANDLE *xtv_catalog_handle,
                                            _in_ XTV_EVENT_FILTER *xtv_evt_filter)
 {
     USHORT filter_clbk_count = 0;

     for(filter_clbk_count = 0; filter_clbk_count < MAX_ENG_XTV_FILTER_CALLBACKS; filter_clbk_count++)
     {
         xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count] = NULL;
     }
     filter_clbk_count = 0;

     if(xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_RECORDING)
     {
         xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = RecordingListCallback;
     }
     else if(xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_FAILED_BOOKING)
     {
         xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = FailedBookingListCallback;
     }
     else if(xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_KEEP)
     {
         xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = KeepListCallback;
     }
     else if(xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_NOT_VIEWED)
     {
         xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = NotViewedListCallback;
     }
     else if(xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_BOOKED_FOR_RECORD)
     {
         xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = BookedForRecordListCallback;
     }
     else if(xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_RECORDED_FULL_PARTIAL)
     {
         xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = Recorded_Full_Partial_Callback;
     }
     else if(xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_FILTER_TYPE_CURRENT_FUTURE_RECORD)
     {
         xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = CurrentFutureRecordListCallback;
     }
     else if(xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_RECORD_MANUAL_RECORD_ONCE)
     {
         xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = OnceManualRecordListCallback;
     }
     else if(xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER)
     {
         xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = ReviewBufferEventListCallback;
     }
     else if(xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_NONE)
     {
         *xtv_catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
     }
     else if(xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_SERIES_LINK_BOOKED)
     {
         xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = SeriesBookingListCallback;
     }
     else if(xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_REGULAR)
     {
         xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = RegularBookingListCallback;
     }
     else if((xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_CONTENT_FULLY_DOWNLOADED_AND_FAILED_REGULAR)
        || (xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_CONTENT_RECORDED_DOWNLOADED_REGULAR))
     {
         xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = DownloadedAndFailedRegularEventCallback;
     }

     if(filter_clbk_count < MAX_ENG_XTV_FILTER_CALLBACKS)
     {
          XSTATUS             xstatus                 = XSTATUS_OK;
         if(xtv_evt_filter->xtv_evt_filter_signup_id != ILLEGAL_XSIGNUP_ID)
         {
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	       /* Store the service details of the Signup if it is of type CSER
		     This is done to identify the events recorded for  signup ID
		     Since signup Handle of Prime events will not be stored in CATLOG
		     Events are filtered based on service*/
	       if ( xtv_evt_filter->xtv_evt_filter_xfilter_type  == XTV_EVENT_XFILTER_TYPE_CSER_RECORDED)
	       {

	            XSIGNUP_LIST_HANDLE signUpListHandle = 0;
                   XSIGNUP_HANDLE signUpHandle = XSIGNUP_ILLEGAL_HANDLE;
    		     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventListFilterCallBacks: "," Enter n"));
    		     signUpListHandle =  LPSSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_CSER);
    		     xstatus = LPSSIGNUP_FindById (signUpListHandle, xtv_evt_filter->xtv_evt_filter_signup_id, &signUpHandle);

		     if (xstatus == XSTATUS_OK)
		     {
		         xstatus = LPSSIGNUP_GetXEventLoc(signUpListHandle,signUpHandle,&(xtv_evt_filter->SignUpXEventLoc));
		     }
		}
#endif
		if (xstatus == XSTATUS_OK)
		{
                 xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = CollectionInfoCallback;
		}
              LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventListFilterCallBacks: ",
                "CollectionInfoCallback() is applied. Events are filtered by Collection."));
         }
     }

     if(filter_clbk_count < MAX_ENG_XTV_FILTER_CALLBACKS)
     {
         if((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_RECORD_STATUS_MASK) ==
                 XTV_EVENT_FILTER_RECORD_STATUS_MASK)
         {
             xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = EventRecordStatusCallback;
             LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventListFilterCallBacks: ",
                "EventRecordStatusCallback() is applied. Events are filtered by their Record Status."));
         }
     }

     if(filter_clbk_count < MAX_ENG_XTV_FILTER_CALLBACKS)
     {
         if ((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_UCRID_MASK) ==
                 XTV_EVENT_FILTER_UCRID_MASK)
         {
             xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = UCRIDEventCallback;
             LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventListFilterCallBacks: ",
                "UCRIDEventCallback() is applied. Events are filtered by UCRID"));
         }
     }

     if(filter_clbk_count < MAX_ENG_XTV_FILTER_CALLBACKS)
     {
         if((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_XTV_EPG_PRIVATE_DATA) ==
                 XTV_EVENT_FILTER_XTV_EPG_PRIVATE_DATA)
         {
             xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = EventPrivateEPGDataMatchCallback;
             LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventListFilterCallBacks: ",
                "EventPrivateEPGDataMatchCallback() is applied. Events are filtered by their data."));
         }
     }

     if(filter_clbk_count < MAX_ENG_XTV_FILTER_CALLBACKS)
     {
         if((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_XTV_FOLDER_MASK) ==
                 XTV_EVENT_FILTER_XTV_FOLDER_MASK)
         {
             xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = FolderMatchCallback;
             LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventListFilterCallBacks: ",
                "FolderMatchCallback() is applied. Events are filtered by their data."));
         }
     }

     if (filter_clbk_count < MAX_ENG_XTV_FILTER_CALLBACKS)
     {
         if ((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_SERVICE_FILTER_MASK) ==
                 XTV_EVENT_FILTER_SERVICE_FILTER_MASK)
         {
             xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = ServiceFilterCallback;
             LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventListFilterCallBacks: ",
                "ServiceFilterCallback() is applied. Events are filtered by service filter."));
         }
     }


     if (filter_clbk_count < MAX_ENG_XTV_FILTER_CALLBACKS)
     {
         if ((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_DURATION_WINDOW_MASK) ==
                 XTV_EVENT_FILTER_DURATION_WINDOW_MASK)
         {
             xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = DurationWindowFilterCallback;
             LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventListFilterCallBacks: ",
                "DurationWindowFilterCallback() is applied. Events are filtered by startTime and duration window filter."));
         }
     }

    if (filter_clbk_count < MAX_ENG_XTV_FILTER_CALLBACKS)
    {
        if ((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_EXCLUDE_SERIES_DELIMITER_EVENT_MASK) ==
            XTV_EVENT_FILTER_EXCLUDE_SERIES_DELIMITER_EVENT_MASK)
        {
            if ((xtv_evt_filter->xtv_evt_filter_event_query_type_mask & XTV_EVENT_QUERY_TYPE_NON_SERIES_EVENT_MASK) ==
                XTV_EVENT_QUERY_TYPE_NON_SERIES_EVENT_MASK)
            {
                xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = NonSeriesDelimiterEventFilterCallback;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventListFilterCallBacks: ",
                    "NonSeriesEventFilterCallback() is applied. Events are filtered based on Series Delimiter in the event name."));
            }
        }
    }

    if (filter_clbk_count < MAX_ENG_XTV_FILTER_CALLBACKS)
    {
        if ((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_SERIES_EVENT_MASK) ==
            XTV_EVENT_FILTER_SERIES_EVENT_MASK)
        {
            xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count++] = SeriesAssociatedEventFilterCallback;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventListFilterCallBacks: ",
                "SeriesAssociatedEventFilterCallback() is applied. Events are filtered based on specific series name match as part of event name."));
        }

    }

     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetXTVEventListFilterCallBacks: ",
            "Total number of filter Callback functions that would be invoked:  [%d] ", filter_clbk_count));
 }

 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS RecordingListCallback(_in_ XCATHANDLE catalog_handle,
                                                                   _in_ XPROGHANDLE program_handle,
                                                                   _in_ XPROGRAM_ID xtv_event_id, void * data)
 {
     STATUS                                  status                  = XSTATUS_OK;
     XTV_EVENT_RECORD_STATUS                 record_status           = XTV_EVENT_RECORD_STATUS_UNKNOWN;
     XTV_APP_EVENT_FILTER_CALLBACK_STATUS    cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;

     status = LPSXCTLGSER_GetXTVEventRecordStatus(catalog_handle,program_handle, &record_status);
     if (status == XSTATUS_OK)
     {
         if( (record_status == XTV_EVENT_RECORD_STATUS_RECORDING) ||
             (record_status == XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDING))
         {
             cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
         }
         else
         {
             cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
         }
     }

     return (cb_status);
 }

 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS KeepListCallback(_in_ XCATHANDLE catalog_handle,
                                                              _in_ XPROGHANDLE program_handle,
                                                              _in_ XPROGRAM_ID xtv_event_id, void * data)
 {
      STATUS                                     status                  = XSTATUS_OK;
      XTV_APP_EVENT_FILTER_CALLBACK_STATUS       cb_status               = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
      XBOOL                                      keep_filter_type        = XFALSE;

      status = LPSXCTLGSER_GetXTVEventDiskStorageType(catalog_handle, program_handle, &keep_filter_type);
      if (status == XSTATUS_OK)
     {
         if(keep_filter_type)
         {
             cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
         }
         else
         {
             cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
         }
     }
      return (cb_status);
 }

 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS
     NotViewedListCallback(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XPROGRAM_ID xtv_event_id, void * data)
     {
          STATUS                                     status                  = XSTATUS_OK;
          XTV_APP_EVENT_FILTER_CALLBACK_STATUS       cb_status               = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
          XBOOL                                      viewed_status           = XFALSE;

         status = LPSXCTLGSER_GetXTVEventViewedStatus(catalog_handle, program_handle, &viewed_status);
          if (status == XSTATUS_OK)
          {
             if(!viewed_status)
             {
                 cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
             }
             else
             {
                 cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
             }
         }
          return (cb_status);
     }

 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS
     BookedForRecordListCallback(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XPROGRAM_ID xtv_event_id, void * data)
     {
          STATUS                                     status                  = XSTATUS_OK;
          XTV_APP_EVENT_FILTER_CALLBACK_STATUS       cb_status               = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
          XTV_EVENT_RECORD_STATUS                    record_status           = XTV_EVENT_RECORD_STATUS_UNKNOWN;


          status = LPSXCTLGSER_GetXTVEventRecordStatus(catalog_handle,program_handle, &record_status);
          if (status == XSTATUS_OK)
          {
             if((record_status == XTV_EVENT_RECORD_STATUS_RECORD))
             {
                 cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
             }
             else
             {
                 cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
             }
         }
          return (cb_status);
     }

 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS
     FailedBookingListCallback(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XPROGRAM_ID xtv_event_id, void * data)
     {
         STATUS                                  status                  = XSTATUS_OK;
         XTV_EVENT_RECORD_STATUS                 record_status           = XTV_EVENT_RECORD_STATUS_UNKNOWN;
         XTV_APP_EVENT_FILTER_CALLBACK_STATUS    cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;

         status = LPSXCTLGSER_GetXTVEventRecordStatus(catalog_handle,program_handle, &record_status);
         if (status == XSTATUS_OK)
         {
             if(record_status == XTV_EVENT_RECORD_STATUS_FAILED)
             {
                 cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
             }
             else
             {
                 cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
             }
         }

         return (cb_status);
     }

 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS
     RegularBookingListCallback(_in_ XCATHANDLE catalog_handle,
             _in_ XPROGHANDLE program_handle, _in_ XPROGRAM_ID xtv_event_id, void * data)
     {
         XSTATUS                 xstatus                 = XSTATUS_OK;
         XTV_EVENT_FILTER        *xtv_evt_filter         = (XTV_EVENT_FILTER*)data;
         XULONG                  planner_flags           = 0;

         XTV_APP_EVENT_FILTER_CALLBACK_STATUS    cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;

         if(xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_REGULAR)
         {
             xstatus = LPSXCTLGSER_GetXTVEventPlannerFlagsProperty(catalog_handle, program_handle,&planner_flags);

             /* XPush events are filtered */
             if ((xstatus == XSTATUS_OK) && ((planner_flags & F_XPLANNER_FLAGS_PLANNER) == 0))
             {
                 /* Don't show in planner */
                 cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
             }
         }

         return (cb_status);
     }

 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS
     SeriesBookingListCallback(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XPROGRAM_ID xtv_event_id, void * data)
     {
         XSTATUS                                 xstatus                 = XSTATUS_OK;
         XTV_EVENT_FILTER                        *xtv_evt_filter         = (XTV_EVENT_FILTER*)data;
         XTV_EVENT_RECORD_STATUS                 record_status           =  XTV_EVENT_RECORD_STATUS_UNKNOWN;

         XTV_APP_EVENT_FILTER_CALLBACK_STATUS    cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;

         if(xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_SERIES_LINK_BOOKED)
         {
             xstatus = LPSXCTLGSER_GetXTVEventRecordStatus(catalog_handle,program_handle, &record_status);
             if (xstatus == XSTATUS_OK)
             {
                 if((record_status == XTV_EVENT_RECORD_STATUS_RECORD) ||
                    (record_status == XTV_EVENT_RECORD_STATUS_RECORDING) ||
                    (record_status == XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDING))
                 {
                     cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
                 }
                 else
                 {
                     cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
                 }
             }
         }

         return (cb_status);
     }

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
/* When PRIME is booked , service/channel details is provided to XTV
     Query the service/channel details for signup ( this will be retained by XTV as part of booking)
     Get the service details for the program_handle from XCATLOG
     Compare if both are same , then list the event
     Service details stored at XSIGNUP and XCATLOG are reverse to each other
     Ex:.original_network_id = 171 it's stored as 2 byte
     In XSIGNUP  0 Index = 171 1 index = 0
     In XCATLOG 0 Index = 0     1 index = 171
     Hence compare 0 index of XSIGNUP with 1 index of XCATLOG
*/
static XSTATUS SignUpIDMatching( _in_ XCATHANDLE catalog_handle ,  _in_ XPROGHANDLE program_handle, XTV_EVENT_FILTER    *xtv_evt_filter)
{
    XLOCATOR_EVENT   CatlogXEventLoc = {0,0,0};
    XSTATUS             xstatus                 = XSTATUS_OK;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SignUpIDMatching: ",
            "Enter"));
    xstatus = LPSXCTLGSER_GetXEventLoc (catalog_handle, program_handle, &CatlogXEventLoc);
    if (xstatus != XSTATUS_OK)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SignUpIDMatching: ",
            "LPSXCTLGSER_GetEventLoc failed xstatus = %dn",xstatus));
        return xstatus;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SignUpIDMatching: "," 0 index CATLOG:: Service ID =  %d,ON_ID = %d , TS_ID = %d\n",  CatlogXEventLoc.service_id[0] , 	CatlogXEventLoc.original_network_id[0] , CatlogXEventLoc.transport_stream_id[0]));
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SignUpIDMatching: ", " 1 index CATLOG:: Service ID =  %d,ON_ID = %d , TS_ID = %d\n",  CatlogXEventLoc.service_id[1] , CatlogXEventLoc.original_network_id [1], CatlogXEventLoc.transport_stream_id[1]));
    if (
        ( xtv_evt_filter->SignUpXEventLoc.service_id[0] != CatlogXEventLoc.service_id[1]) ||
        ( xtv_evt_filter->SignUpXEventLoc.service_id[1] != CatlogXEventLoc.service_id[0]) ||
        ( xtv_evt_filter->SignUpXEventLoc.original_network_id[0] != CatlogXEventLoc.original_network_id[1]) ||
        ( xtv_evt_filter->SignUpXEventLoc.original_network_id[1] != CatlogXEventLoc.original_network_id[0]) ||
        ( xtv_evt_filter->SignUpXEventLoc.transport_stream_id[0] != CatlogXEventLoc.transport_stream_id[1])||
        ( xtv_evt_filter->SignUpXEventLoc.transport_stream_id[1] != CatlogXEventLoc.transport_stream_id[0])
        )
    {
        xstatus                 = XSTATUS_ERROR;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SignUpIDMatching: ",
            "Event do not match xstatus = %dn",xstatus));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SignUpIDMatching: "," Exit xstatus = %d \n",xstatus));
    return xstatus;
}
#endif

 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS
     CollectionInfoCallback(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XPROGRAM_ID xtv_event_id, void * data)
     {
         XSTATUS                                 xstatus                 = XSTATUS_OK;
         XSIGNUP_HANDLE                xsignup_handle        = XSIGNUP_ILLEGAL_HANDLE;
         XTV_EVENT_FILTER                        *xtv_evt_filter         = (XTV_EVENT_FILTER*)data;
         XTV_APP_EVENT_FILTER_CALLBACK_STATUS    cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;

         if(xtv_evt_filter->xtv_evt_filter_signup_id != ILLEGAL_XSIGNUP_ID)
         {
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
/* When PRIME/CSER feature is enabled , an event which is booked for PRIME can be booked for SERIES as well
     But at XTV level , for an event only one entry is allowed in CATLOG.
     when single event is booked for SERIES and PRIME
     booking type and planner property will be updated to support both.
     signup handle property cannot be shared , signup handle of only one type ( SERIES/PRIME can be retained)
     Since there can be two SERIES booking on the same service/channel , series booking cannot be differentiated
     based on services for listing , they can be differentiated only based on SIGNUP ID , hence in CATLOG SIGNUP ID's
     for SERIES are retained.
     For a service/channel there can be only one PRIME type booking hence PRIME listing can be achieved based on
     Service information
 */

            if ( xtv_evt_filter->xtv_evt_filter_xfilter_type  == XTV_EVENT_XFILTER_TYPE_CSER_RECORDED)
            {
                xstatus = SignUpIDMatching( catalog_handle , program_handle, xtv_evt_filter);
	         if ( xstatus != XSTATUS_OK)
	         {
	             cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
	         }
            }
	     else
#endif
	     {
                 /* Get the sign up id from catalog */
                 xstatus = LPSXCTLGSER_GetXTVEventSignupHandle(catalog_handle, program_handle,&xsignup_handle);
                 if (xstatus == XSTATUS_OK)
                 {

                     /* Check for sign up id matching */
                     if(xtv_evt_filter->xtv_evt_filter_signup_id != xsignup_handle.id)
                     {
                         cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
                     }
                 }
	     }
         }
         return (cb_status);
     }

 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS
     EventRecordStatusCallback(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XPROGRAM_ID xtv_event_id, void * data)
     {
         XSTATUS                                 xstatus                 = XSTATUS_OK;
         XTV_EVENT_FILTER                        *xtv_evt_filter         = (XTV_EVENT_FILTER*)data;
         XTV_EVENT_RECORD_STATUS                 record_status           =  XTV_EVENT_RECORD_STATUS_UNKNOWN;
         XTV_EVENT_RECORD_STATUS_MASK            record_status_mask = XTV_EVENT_RECORD_STATUS_MASK_UNKNOWN;
         XTV_APP_EVENT_FILTER_CALLBACK_STATUS    cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;

         if(xtv_evt_filter->xtv_evt_filter_record_status_mask != XTV_EVENT_RECORD_STATUS_UNKNOWN)
         {
             /* Get the Event Record Status from catalog */
             xstatus = LPSXCTLGSER_GetXTVEventRecordStatus(catalog_handle, program_handle, &record_status);

             if (xstatus == XSTATUS_OK)
             {
                 record_status_mask = getRecordStatusMaskFromRecordStatus(record_status);

                 if((record_status_mask & xtv_evt_filter->xtv_evt_filter_record_status_mask) == record_status_mask)
                 {
                     cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
                 }
                 else
                 {
                     cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
                 }
             }
         }

         return (cb_status);
     }

 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS EventPrivateEPGDataMatchCallback(_in_ XCATHANDLE catalog_handle,
                                                                              _in_ XPROGHANDLE program_handle,
                                                                              _in_ XPROGRAM_ID xtv_event_id,
                                                                              void * data)
     {
         XSTATUS                                 xstatus = XSTATUS_OK;
         XTV_EVENT_FILTER                        *xtv_evt_filter = (XTV_EVENT_FILTER*)data;
         XTV_APP_EVENT_FILTER_CALLBACK_STATUS    cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
         LOCATOR                                 xtv_locator = {0};
         UBYTE                                   xtv_catalog_private_data[XCATALOG_EPG_PRIVATE_DATA_MAX_LEN] = {0};
         USHORT                                  length = 0;
         BOOLEAN                                 match_data = FALSE;
         USHORT                                  count = 0;

         if(xtv_evt_filter->xtv_evt_filter_epg_prop_data_id == XTV_EPG_PURCHASE_FAIL_INFO)
         {
             xtv_locator.loc.xtv_prog_id = xtv_event_id;

             /* Get the Event Record Status from catalog */
             xstatus = LPSXCTLGSER_GetXTVEventPrivateData(&xtv_locator, xtv_evt_filter->xtv_evt_filter_epg_prop_data_id,
                            xtv_catalog_private_data, &length);

             if (xstatus == XSTATUS_OK)
             {
                 match_data = TRUE;
                 /* Do the byte array comparision */
                 for(count = 0; count < length; count++)
                 {
                     if(xtv_evt_filter->xtv_evt_filter_epg_prop_data[count] != xtv_catalog_private_data[count])
                     {
                         match_data = FALSE;
                         break;
                     }
                 }

                 if(match_data == TRUE)
                 {
                     cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
                 }
                 else
                 {
                     cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
                 }
             }
         }

         return (cb_status);
     }

 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS
     Recorded_Full_Partial_Callback(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XPROGRAM_ID xtv_event_id, void * data)
     {
         STATUS                                  status                               =  XSTATUS_OK;
         XTV_EVENT_RECORD_STATUS                 record_status    =  XTV_EVENT_RECORD_STATUS_UNKNOWN;
         XTV_APP_EVENT_FILTER_CALLBACK_STATUS    cb_status  =  XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;

         status = LPSXCTLGSER_GetXTVEventRecordStatus(catalog_handle,program_handle, &record_status);
         if (status == XSTATUS_OK)
         {
              if( (record_status == XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED) ||
                 (record_status == XTV_EVENT_RECORD_STATUS_RECORDED))
             {
                 cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;

          }
             else
             {
                 cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
             }
         }

         return (cb_status);
 }

 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS
     CurrentFutureRecordListCallback(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XPROGRAM_ID xtv_event_id, void * data)
     {

         XSTATUS xstatus = XSTATUS_ERROR;
         XBOOL is_remind = XFALSE;
         XTV_APP_EVENT_FILTER_CALLBACK_STATUS cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;

         xstatus = LPSXCTLGSER_GetXTVEventRemindProperty(catalog_handle,
                         program_handle, &is_remind);

         if (XSTATUS_OK == xstatus)
         {
             if (XFALSE == is_remind)
             {
                 cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
             }
             else
             {
                 cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
             }
         }
         return (cb_status);
     }

 /*callback function to  filter only once manual recrod entry from Catalog */
 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS
     OnceManualRecordListCallback(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XPROGRAM_ID xtv_event_id, void * data)
     {
         XSTATUS                                 xstatus = XSTATUS_ERROR;
         XSIGNUP_HANDLE                          signup_handle   = XSIGNUP_ILLEGAL_HANDLE;
         XTV_APP_EVENT_FILTER_CALLBACK_STATUS    cb_status       = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;

         xstatus = LPSXCTLGSER_GetXTVEventSignupHandle(catalog_handle, program_handle, &signup_handle);

         if(xstatus == XSTATUS_OK)
         {
             if(signup_handle.id == XSIGNUP_ILLEGAL_ID)
             {
                 cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
             }
             else
             {
                     cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
             }
         }

         return (cb_status);
     }

 /*ULive00290652:Incorrect time is displayed in PF banner without event name */
 /*Callback function to filter the RB events which doesn't have schedule information */
 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS
     ReviewBufferEventListCallback(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XPROGRAM_ID xtv_event_id, void * data)
     {
         XSTATUS                                 xstatus                 = XSTATUS_ERROR;
         XBOOL                                   schedule_info_available = XTRUE;
         XTV_APP_EVENT_FILTER_CALLBACK_STATUS    cb_status               = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;

         xstatus = LPSXCTLGSER_GetXTVEventScheduleInfoAvailable(catalog_handle, program_handle, &schedule_info_available);

         if((xstatus == XSTATUS_OK) && (schedule_info_available == XFALSE))
         {
             cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
         }

         return (cb_status);
     }

 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS UCRIDEventCallback(
     _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
     _in_ XPROGRAM_ID xtv_event_id, void * data)
 {
     XSTATUS xstatus = XSTATUS_ERROR;
     XTV_APP_EVENT_FILTER_CALLBACK_STATUS cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
     XTV_EVENT_FILTER *xtv_evt_filter = (XTV_EVENT_FILTER*)data;
     CRID_INFO crid_info = {0};
     NDS_TIME current_time = {0};

     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UCRIDEventCallback: ", "<Input Param> UCRID = %d UCRID_Expiry = %d",
         xtv_evt_filter->xtv_evt_filter_UCRID,
         xtv_evt_filter->xtv_evt_filter_check_UCRID_Expiry));


     if (INVALID_UPID != xtv_evt_filter->xtv_evt_filter_UCRID)
     {
#ifdef FEATURE_PPVR_SUPPORT
         xstatus = LPSDP_GetXTVEventCridInfo(xtv_event_id, &crid_info);

         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UCRIDEventCallback: ",
            "LPSDP_GetXTVEventCridInfo upid =%d xstatus[%d]", crid_info.upid, xstatus));
#else
         xstatus = LPSXCTLGSER_GetXTVEventCridInfo(catalog_handle, program_handle, &crid_info);
         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UCRIDEventCallback: ",
            "LPSXCTLGSER_GetXTVEventCridInfo upid =%d xstatus[%d]", crid_info.upid, xstatus));
#endif

         if ( (XSTATUS_OK == xstatus) && (xtv_evt_filter->xtv_evt_filter_UCRID == crid_info.upid) )
         {
             LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UCRIDEventCallback: ", "<UCRID is Matched>"));

             cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;

             /* check for UCRID expiry. upid_exp_date is 0 means infinite expiry time */
             if ( (TRUE == xtv_evt_filter->xtv_evt_filter_check_UCRID_Expiry) &&
                     (0 != crid_info.upid_exp_date) )
             {
                 LPS_UTIL_GetUtcNdsCurrentTime(&current_time);
                 if (current_time.mjd > crid_info.upid_exp_date)
                 {
                     /* UCRID is expired. Mark as not found */
                     cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
                     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UCRIDEventCallback: ",
                        "<UCRID is expired. Mark as not found>"));

                 }
                 else
                 {
                     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UCRIDEventCallback: ",
                        "<UCRID is Not expired include this event in search list>"));
                 }
             }
         }
     }
     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UCRIDEventCallback: ", "<exit> cb_status = %d",cb_status));

     return cb_status;
 }

 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS
                 DownloadedAndFailedRegularEventCallback(_in_ XCATHANDLE catalog_handle,
                                                    _in_ XPROGHANDLE program_handle,
                                                    _in_ XPROGRAM_ID xtv_event_id,
                                                    void * data)
 {
     XTV_APP_EVENT_FILTER_CALLBACK_STATUS cb_status  = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
#ifdef FEATURE_IP_PDL
     XSTATUS xstatus                                 = XSTATUS_ERROR;
     UBYTE content_type                              = CONTENT_TYPE_NONE;


     xstatus = LPSXCTLGSER_GetXTVEventContentType(catalog_handle, program_handle,&content_type);
     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DownloadedAndFailedRegularEventCallback: ",
        "LPSXCTLGSER_GetXTVEventContentType xstatus[%d], content_type[%d]", xstatus, content_type));

     if ((xstatus == XSTATUS_OK) && (IsContentTypeRegular(content_type) == TRUE))
     {
         cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
     }
#endif /*FEATURE_IP_PDL*/

     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DownloadedAndFailedRegularEventCallback: ",
        "returns cb_status as [%d]",cb_status));

     return cb_status;
 }

 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS ServiceFilterCallback(
         _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
         _in_ XPROGRAM_ID xtv_event_id, void * data)
 {
     XSTATUS xstatus = XSTATUS_OK;
     XTV_EVENT_FILTER *xtv_evt_filter = (XTV_EVENT_FILTER*)data;
     XTV_APP_EVENT_FILTER_CALLBACK_STATUS cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
     ULONG svc_type_mask = SERV_TYPE_MASK_UNKNOWN;
     SERVICE_TYPE dvb_service_type = SRVC_TYPE_NDS_ALL_TYPES;

     if ((xtv_evt_filter->dvb_service_filter.filter_mask &
         DVB_SERVICE_FILTER_MASK_SERVICE_TYPE) == DVB_SERVICE_FILTER_MASK_SERVICE_TYPE)
     {
         xstatus = LPSXCTLGSER_GetXTVEventDVBServiceType(catalog_handle,
                     program_handle, &dvb_service_type);

         if (xstatus == XSTATUS_OK)
         {
             svc_type_mask = LPSSERVICE_GetServTypeMaskFromServType(dvb_service_type);

             if ((svc_type_mask & xtv_evt_filter->dvb_service_filter.serv_type_mask) == svc_type_mask)
             {
                 cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
             }
         }
     }

     return (cb_status);
 }


 /*Call back for events in folders*/
 static XTV_APP_EVENT_FILTER_CALLBACK_STATUS FolderMatchCallback(_in_ XCATHANDLE catalog_handle,
                                                    _in_ XPROGHANDLE program_handle,
                                                    _in_ XPROGRAM_ID xtv_event_id,
                                                    void * data)
 {
    XTV_APP_EVENT_FILTER_CALLBACK_STATUS status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
#ifdef FEATURE_FOLDER_SUPPORT
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL is_associated= FALSE;

    XTV_EVENT_FILTER *xtv_evt_filter = (XTV_EVENT_FILTER*)data;

    xstatus = LPSTAG_IsEventTaggedToFolder(catalog_handle, program_handle, (USHORT)xtv_evt_filter->folder_id,
                &is_associated);

    if (!((xstatus == XSTATUS_OK) && (is_associated == TRUE)))
    {
         status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
    }
#endif
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FolderMatchCallback: ",
        "returns status as [%d]", status));

    return status;
 }


/* This filter callback is to filter all the events which starts between a given start time and duration window
     Start time is in TimeStamp format ( Time since Jan1 1970 ) and duration window is in seconds
     This filter can be used by Application to get the events for a whole day or for a given window duration
     If events are required for a complete day , then starttime is 00hrs of the day and duration is 24hrs ( 24*60*60)
*/
static XTV_APP_EVENT_FILTER_CALLBACK_STATUS DurationWindowFilterCallback(
     _in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
     _in_ XPROGRAM_ID xtv_event_id, void * data)
 {
     XSTATUS xstatus = XSTATUS_ERROR;
     XTV_APP_EVENT_FILTER_CALLBACK_STATUS cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
     XTV_EVENT_FILTER *xtv_evt_filter = (XTV_EVENT_FILTER*)data;
     XULONG eventStartTime =0;

     /* cehck if start_time is zero or duration_window  is invalid */
     if ((xtv_evt_filter->xtv_evt_filter_start_time == 0 ) ||  (xtv_evt_filter->xtv_evt_filter_duration_window == 0))
     {
         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DurationWindowFilterCallback: ", " Wrong input Params: xtv_evt_filter->xtv_evt_filter_start_time = %d xtv_evt_filter->xtv_evt_filter_duration_window = %d cb_status =%d\n",
		 	     xtv_evt_filter->xtv_evt_filter_start_time,xtv_evt_filter->xtv_evt_filter_duration_window,cb_status));
         return cb_status;
     }

     xstatus = LPSXCTLGSER_GetXTVEventStartTime(catalog_handle , program_handle, &eventStartTime);

     if (xstatus  != XSTATUS_OK)
     {
         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "DurationWindowFilterCallback: ", " LPSXCTLGSER_GetXTVEventStartTime failed xstatus= %d  cb_status =%d \n", xstatus,cb_status));
         return cb_status;
     }

     /* Check if the event starts within the startTime and duration window
	   Application passes the duration window in milli-sec hence convert to seconds
     */
     if ( (eventStartTime	 >= xtv_evt_filter->xtv_evt_filter_start_time) && (eventStartTime < (xtv_evt_filter->xtv_evt_filter_start_time + (xtv_evt_filter->xtv_evt_filter_duration_window/1000)) ))
     {
         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DurationWindowFilterCallback: ", " Event starts within window xtv_evt_filter->xtv_evt_filter_start_time = %d xtv_evt_filter->xtv_evt_filter_duration_window = %d eventStartTime = %d \n",
		 	      xtv_evt_filter->xtv_evt_filter_start_time,(xtv_evt_filter->xtv_evt_filter_duration_window/1000),eventStartTime));
         cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
     }
     else
     {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DurationWindowFilterCallback: ", " Event starts outside window xtv_evt_filter->xtv_evt_filter_start_time = %d xtv_evt_filter->xtv_evt_filter_duration_window = %d eventStartTime = %d \n",
		 	      xtv_evt_filter->xtv_evt_filter_start_time,(xtv_evt_filter->xtv_evt_filter_duration_window/1000),eventStartTime));
     }
     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DurationWindowFilterCallback: ", "<exit> cb_status = %d",cb_status));
     return cb_status;
 }

/* This filter callback is to filter all the events that does not have series delimiter in the event name.
   That means the events are not associated with any group. */
static XTV_APP_EVENT_FILTER_CALLBACK_STATUS NonSeriesDelimiterEventFilterCallback(_in_ XCATHANDLE catalog_handle,
																				  _in_ XPROGHANDLE program_handle,
																				  _in_ XPROGRAM_ID xtv_event_id,
																				  void * data)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XTV_APP_EVENT_FILTER_CALLBACK_STATUS cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
    XTV_EVENT_FILTER *xtv_evt_filter = (XTV_EVENT_FILTER*)data;
    LOCATOR     locator             = {0};
    UBYTE        full_event_name[MAX_SERIES_EVENT_NAME] = {0};
    USHORT       event_name_size = MAX_SERIES_EVENT_NAME;
    UBYTE        group_name[MAX_SERIES_EVENT_NAME] = {0};

    if (xtv_evt_filter != NULL)
    {
        locator.loc.xtv_prog_id = xtv_event_id;
        xstatus = LPS_API_GetXTVEventName(&locator, FALSE, full_event_name, &event_name_size);
        xstatus |= LPSSIGNUP_ExtractGroupName(full_event_name, XFALSE, group_name);
        if ((xstatus == XSTATUS_OK) &&
            (XTV_EVENT_QUERY_TYPE_NON_SERIES_EVENT_MASK == (xtv_evt_filter->xtv_evt_filter_event_query_type_mask & XTV_EVENT_QUERY_TYPE_NON_SERIES_EVENT_MASK)))
        {
            if ((group_name[0] == 0x00) || ((group_name[0] == DVB_UNICODE_PRE) && (group_name[1] == 0x00) && (group_name[2] == 0x00)))
            {
                cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
            }
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NonSeriesDelimiterEventFilterCallback: ", "<exit> cb_status = %d",cb_status));

    return cb_status;
}

/* This filter callback is to filter all the events that are associated to a particular series name.
   The input series name is part of xtv_evt_filter which will be matched with the series name present in the event name
   between '%8C'.and '%8E' delimiter. Only if the event name matches, the callback status will be OK.
   */
static XTV_APP_EVENT_FILTER_CALLBACK_STATUS SeriesAssociatedEventFilterCallback(_in_ XCATHANDLE catalog_handle,
																				_in_ XPROGHANDLE program_handle,
																				_in_ XPROGRAM_ID xtv_event_id,
																				void * data)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XTV_APP_EVENT_FILTER_CALLBACK_STATUS cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR;
    XTV_EVENT_FILTER *xtv_evt_filter = (XTV_EVENT_FILTER*)data;
    LOCATOR     locator             = {0};
    UBYTE        full_event_name[MAX_SERIES_EVENT_NAME] = {0};
    USHORT       event_name_size = MAX_SERIES_EVENT_NAME;
    UBYTE        group_name[MAX_SERIES_EVENT_NAME] = {0};
    BOOLEAN      is_equal = FALSE;

    if (xtv_evt_filter != NULL)
    {
        locator.loc.xtv_prog_id = xtv_event_id;
        xstatus = LPS_API_GetXTVEventName(&locator, FALSE, full_event_name, &event_name_size);
        xstatus |= LPSSIGNUP_ExtractGroupName(full_event_name, XFALSE, group_name);

        if ((xstatus == XSTATUS_OK) &&
            (XTV_EVENT_FILTER_SERIES_EVENT_MASK == (xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_SERIES_EVENT_MASK)) &&
            (xtv_evt_filter->xtv_evt_filter_collection_name != NULL))
        {
            xstatus = APIStrCmp(xtv_evt_filter->xtv_evt_filter_collection_name, group_name, &is_equal);

            if ((XSTATUS_OK == xstatus) && (is_equal == TRUE))
            {
                cb_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;
            }
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SeriesAssociatedEventFilterCallback: ", "<exit> cb_status = %d",cb_status));

    return cb_status;
}


 /* Create XTV Event List */
 static XSTATUS createXTVEventList(_in_ XCATHANDLE xtv_cat_handle,
    _in_ XTV_EVENT_FILTER *xtv_evt_filter, _out_ XTV_EVENT_LIST *xtv_evt_list)
 {
     XSTATUS             xstatus             = XSTATUS_OK;
     XPROGHANDLE         xtv_prog_handle     = XPROGHANDLE_ILLEGAL;
     XPROGHANDLE         xtv_next_prog_handle= XPROGHANDLE_ILLEGAL;
     XSORT_FUNC_TYPE     xtv_sort_type       = E_XSORT_NONE;
     XFILTER_FUNC_TYPE   xtv_filter_type     = E_XFILTER_NONE;
     XFILTER_FUNC_TYPE client_filter_type = E_XFILTER_RECORDED;
     XSORT_FUNC_TYPE client_sort_type = E_XSORT_TIME;

     SetXTVEventListFilterCallBacks(&xtv_cat_handle,xtv_evt_filter);

     GetFilterAndSortTypeFromXTVEventFilter(xtv_evt_filter, &xtv_filter_type, &xtv_sort_type);
     CLIENT_GetStaticRecordedProgramCatalogInfo(&client_filter_type, &client_sort_type);

     /* Use the already opened filter catalogs if possible */
     if(xtv_filter_type == E_XFILTER_BOOKED_CURR_RECORDING && xtv_sort_type == E_XSORT_TIME)
     {
         xtv_cat_handle = LPSXCTLGSER_GetXTVBookedprogramCatalogHandle();
     }
     else if(xtv_filter_type == client_filter_type && xtv_sort_type == client_sort_type)
     {
         xtv_cat_handle = LPSXCTLGSER_GetXTVRecordedprogramCatalogHandle();
     }
     else if(xtv_filter_type == E_XFILTER_REVIEW_BUFFER_BODY_ONLY && xtv_sort_type == E_XSORT_TIME)
     {
         xtv_cat_handle = LPSXCTLGSER_GetXTVReviewBufferCatalogHandle();
     }
     else
     {
         if ((xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_XPUSH_BY_EVENT_STATUS)
             || (xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_BY_EVENT_STATUS)
             || (xtv_evt_filter->xtv_evt_filter_xfilter_type == XTV_EVENT_XFILTER_TYPE_OFFER_ID))
         {
             if ((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_DATA_MASK)
                 == XTV_EVENT_FILTER_DATA_MASK)
             {
                 xstatus = LPSXCTLGSER_SetFilterData(xtv_cat_handle, xtv_evt_filter->xtv_evt_filter_data);
             }
         }
         xstatus = LPSXCTLGSER_SetXTVCatalogFilterAndSort(xtv_cat_handle, xtv_filter_type, xtv_sort_type);
     }

     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "createXTVEventList: ",
        "xtvFilterType[%d] sortType[%d] catalog_handle[0x%x]", xtv_filter_type,
        xtv_sort_type, xtv_cat_handle));

     if(xstatus == XSTATUS_OK)
     {
        if((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_XFILTER_EVENT_MASK) ==
         XTV_EVENT_FILTER_XFILTER_EVENT_MASK)
         {
         GetEventBookedList(xtv_cat_handle, xtv_evt_filter, xtv_evt_list);
         }
         else
         {
         if((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_XTV_LOCATOR_MASK) ==
             XTV_EVENT_FILTER_XTV_LOCATOR_MASK)
         {
             xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(xtv_cat_handle,
                         &(xtv_evt_filter->xtv_evt_filter_xtv_locator), &xtv_prog_handle);

             if (xtv_evt_filter->xtv_evt_filter_include_curr_loc)
             {
                 xtv_next_prog_handle = xtv_prog_handle ;
                 LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "createXTVEventList: ",
                    "current event locator included."));
             }
             else
             {
                 LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "createXTVEventList: ",
                    "current event locator not included."));

                 if(xtv_evt_filter->xtv_evt_filter_list_order == XTV_EVENT_LIST_ORDER_PREVIOUS)
                 {
                     xstatus = LPSXCTLGSER_GetXTVEventListPreviousProgramHandler(xtv_cat_handle,
                                           xtv_prog_handle, &xtv_next_prog_handle);
                 }
                 else if(xtv_evt_filter->xtv_evt_filter_list_order == XTV_EVENT_LIST_ORDER_NEXT)
                 {
                     xstatus = LPSXCTLGSER_GetXTVEventListNextProgramHandler(xtv_cat_handle,
                                           xtv_prog_handle, &xtv_next_prog_handle);
                 }
             }
         }
         else
         {
             /* E_XSORT_NONE need to be passed  for improving the performance Recomanded by PSC */
             xstatus = LPSXCTLGSER_OpenXTVEventList(xtv_cat_handle, E_XSORT_NONE, &xtv_prog_handle);
             xtv_next_prog_handle = xtv_prog_handle ;
         }
         xstatus = GetXTVEventList(xtv_cat_handle, xtv_next_prog_handle,
                    xtv_evt_list ,xtv_evt_filter);
         }
     }
     else
     {
        xtv_evt_list->xtv_event_id_list_size = 0;
     }

     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "createXTVEventList: ", "return status = %u", xstatus));

     return xstatus;
 }


/* */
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

static STATUS getXFilterTypeFromAppXFilter(XTV_EVENT_XFILTER_TYPE xtv_xfilter_type, XFILTER_FUNC_TYPE *xfilter_type)
{
 STATUS status = ERROR;

 switch(xtv_xfilter_type)
 {
     case XTV_EVENT_XFILTER_TYPE_NONE        :
         *xfilter_type = E_XFILTER_NONE;
         break;

     case XTV_EVENT_XFILTER_TYPE_SHOWN       :
         *xfilter_type = E_XFILTER_HIDDEN;
         break;

     case XTV_EVENT_XFILTER_TYPE_HIDDEN      :
         *xfilter_type = E_XFILTER_HIDDEN_ONLY;
         break;

     case XTV_EVENT_XFILTER_TYPE_RECORDED    :
         *xfilter_type = E_XFILTER_RECORDED;
         break;

     case XTV_EVENT_XFILTER_TYPE_RECORDING    :
         *xfilter_type = E_XFILTER_BOOKED_CURR_RECORDING;
         break;

     case XTV_EVENT_XFILTER_TYPE_FAILED_BOOKING :
         *xfilter_type = E_XFILTER_RECORDED;
         break;

     case XTV_EVENT_XFILTER_TYPE_RECORD      :
         *xfilter_type = E_XFILTER_PLANNER_RECORD;

         break;

     case XTV_EVENT_XFILTER_TYPE_BOOKED      :
         *xfilter_type = E_XFILTER_BOOKED_CURR_RECORDING;
         break;

     case XTV_EVENT_XFILTER_TYPE_REMIND      :
         *xfilter_type = E_XFILTER_REMIND;
         break;

     case XTV_EVENT_XFILTER_TYPE_REGULAR     :
         *xfilter_type = E_XFILTER_SCHEDULE_EVENTS;
         break;

     case XTV_EVENT_XFILTER_TYPE_VIEWED      :
         *xfilter_type = E_XFILTER_VIEWED;
         break;

     case XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER               :
         *xfilter_type = E_XFILTER_REVIEW_BUFFER_BODY_ONLY;
         break;

     case XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER_FILE1:
         *xfilter_type = E_XFILTER_REVIEW_BUFFER_LIVE_PAUSE_ONLY;
         break;

     case XTV_EVENT_XFILTER_TYPE_BOOKED_FROM_REVIEW_BUFFER   :
         *xfilter_type = E_XFILTER_SAVE_FROM_REVIEW_BUFFER;
         break;

     case XTV_EVENT_XFILTER_TYPE_MANUAL_RECORD_ALL:
     case XTV_EVENT_XFILTER_TYPE_RECORD_MANUAL_RECORD_ONCE:
         *xfilter_type = E_XFILTER_MANUAL_RECORD;
         break;

     case XTV_EVENT_XFILTER_TYPE_IPPV        :
         *xfilter_type = E_XFILTER_IPPV;
         break;

     case XTV_EVENT_XFILTER_TYPE_COPY     :
         *xfilter_type = E_XFILTER_COPY;
         break;

     case XTV_EVENT_XFILTER_TYPE_SERIES_RECORDED_VIEWED:
         *xfilter_type = E_XFILTER_VIEWED_SERIES;
         break;

     case XTV_EVENT_XFILTER_TYPE_SERIES_RECORDED_NON_VIEWED:
         *xfilter_type = E_XFILTER_RECORDED_NON_VIEWED_SERIES;
         break;

     case XTV_EVENT_XFILTER_TYPE_SERIES_RECORDED_ALL:
         *xfilter_type = E_XFILTER_RECORDED_ALL_SERIES;
         break;

     case XTV_EVENT_XFILTER_TYPE_SERIES_LINK_ALL:
     case XTV_EVENT_XFILTER_TYPE_SERIES_LINK_BOOKED:
         *xfilter_type = E_XFILTER_SERIES_LINK;
         break;

     case XTV_EVENT_XFILTER_TYPE_KEEP:
         *xfilter_type = E_XFILTER_PLANNER_RECORD;

         break;

     case XTV_EVENT_XFILTER_TYPE_NOT_VIEWED:
         *xfilter_type = E_XFILTER_RECORDED;
         break;

     case XTV_EVENT_XFILTER_TYPE_BOOKED_FOR_RECORD:
         *xfilter_type = E_XFILTER_BOOKED_CURR_RECORDING;
         break;

     case XTV_EVENT_XFILTER_TYPE_RECORDED_FULL_PARTIAL:
         *xfilter_type = E_XFILTER_RECORDED;
         break;

     case XTV_EVENT_FILTER_TYPE_CURRENT_FUTURE_RECORD:
         *xfilter_type = E_XFILTER_BOOKED_CURR_RECORDING;
         break;

#ifdef  FEATURE_XPUSH
     case XTV_EVENT_XFILTER_TYPE_XPUSH:
         *xfilter_type = E_XFILTER_PUSH_SCREEN;
         break;

     case XTV_EVENT_XFILTER_TYPE_XPUSH_ALL:
         *xfilter_type = E_XFILTER_ALL_PUSH_EVENT;
         break;

     case XTV_EVENT_XFILTER_TYPE_XPUSH_VIEWED:
         *xfilter_type = E_XFILTER_VIEWED_PUSH;
         break;

     case XTV_EVENT_XFILTER_TYPE_XPUSH_NOT_VIEWED:
         *xfilter_type = E_XFILTER_NON_VIEWED_PUSH;
         break;
#endif

     case XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD:
         *xfilter_type = E_XFILTER_DOWNLOADED;
         break;

     case XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_ALL:
         *xfilter_type = E_XFILTER_EPG_PDL;
         break;

     case XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_NOT_VIEWED:
         *xfilter_type = E_XFILTER_FULLY_DOWNLOADED_NOT_VIEWED;
         break;

     case XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_BOOKED:
         *xfilter_type = E_XFILTER_DOWNLOAD_BOOKED;
         break;

     case XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_REGULAR_EVENTS:
         *xfilter_type = E_XFILTER_DOWNLOADED_REGULAR_EVENTS;
         break;

     case XTV_EVENT_XFILTER_TYPE_CONTENT_RECORDED_DOWNLOADED:
     case XTV_EVENT_XFILTER_TYPE_CONTENT_RECORDED_DOWNLOADED_REGULAR:
         *xfilter_type = E_XFILTER_RECORDED_DOWNLOADED;
         break;

     case XTV_EVENT_XFILTER_TYPE_CONTENT_FULLY_DOWNLOADED_AND_FAILED:
     case XTV_EVENT_XFILTER_TYPE_CONTENT_FULLY_DOWNLOADED_AND_FAILED_REGULAR:
         *xfilter_type = E_XFILTER_FULLY_DOWNLOADED_AND_FAILED;
         break;

     case XTV_EVENT_XFILTER_TYPE_BY_EVENT_STATUS:
         *xfilter_type = E_XFILTER_BY_EVENT_STATUS;
         break;

     case XTV_EVENT_XFILTER_TYPE_XPUSH_BY_EVENT_STATUS:
         *xfilter_type = E_XFILTER_XPUSH_BY_EVENT_STATUS;
         break;

     case XTV_EVENT_XFILTER_TYPE_RECORDED_AND_DOWNLOADED_VIEWED:
         *xfilter_type = E_XFILTER_RECORDED_AND_DOWNLOADED_VIEWED;
         break;

     case XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER_BODY_AND_GUARD_TIME:
         *xfilter_type = E_XFILTER_REVIEW_BUFFER;
         break;

     case XTV_EVENT_XFILTER_TYPE_RECORDED_DOWNLOADED_DOWNLOADING_AND_NONFAILED:
         *xfilter_type = E_XFILTER_RECORDED_DOWNLOADED_DOWNLOADING_AND_NONFAILED;
         break;

     case XTV_EVENT_XFILTER_TYPE_RECORDED_DOWNLOADED_DOWNLOADING_NONFAILED_AND_VIEWED:
         *xfilter_type = E_XFILTER_RECORDED_DOWNLOADED_DOWNLOADING_NONFAILED_AND_VIEWED;
         break;

     case XTV_EVENT_XFILTER_TYPE_RECORDING_AND_RECORD_STARTING:
         *xfilter_type = E_XFILTER_RECORDING_AND_RECORD_STARTING;
         break;

     case XTV_EVENT_XFILTER_TYPE_RECORDING_AND_RECORD_STARTING_AND_TOBE_STARTED:
         *xfilter_type = E_XFILTER_RECORDING_OR_RECORD_STARTING_OR_TOBE_STARTED;
         break;
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
     case XTV_EVENT_XFILTER_TYPE_CSER_RECORDED:
         *xfilter_type = E_XFILTER_CSER_RECORD;
         break;
#endif
     case XTV_EVENT_XFILTER_TYPE_OFFER_ID:
         *xfilter_type = E_XFILTER_BY_OFFER_ID;
         break;

#ifdef DAI_BDL_DELIVERY
     case XTV_EVENT_XFILTER_BDL_AD_ASSETS_ALL:
         *xfilter_type = E_XFILTER_AD_ASSET;
         break;

     case XTV_EVENT_XFILTER_BDL_AD_ASSETS_RECORDED:
         *xfilter_type = E_XFILTER_AD_ASSET_RECORDED;
         break;
#endif

     default:
         LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "getXFilterTypeFromAppXFilter: ",
            "Unknown xtv_xfilter_type = %ul\n",xtv_xfilter_type));
         break;
 }

 return status;
}

static void GetFilterAndSortTypeFromXTVEventFilter(_in_  XTV_EVENT_FILTER    *xtv_evt_filter,
                                                   _out_ XFILTER_FUNC_TYPE   *xtv_filter_type,
                                                   _out_ XSORT_FUNC_TYPE     *xtv_sort_type)
{

    if( (xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_XFILTER_MASK) == XTV_EVENT_FILTER_XFILTER_MASK)
    {
     getXFilterTypeFromAppXFilter((XTV_EVENT_XFILTER_TYPE)xtv_evt_filter->xtv_evt_filter_xfilter_type, xtv_filter_type);
    }

    if( (xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_XSORT_MASK) == XTV_EVENT_FILTER_XSORT_MASK)
    {
     getXSortTypeFromAppXSort((XTV_EVENT_XSORT_TYPE)xtv_evt_filter->xtv_evt_filter_xsort_type, xtv_sort_type);
    }
    return;
}

static XSTATUS GetEventBookedList(_in_     XCATHANDLE        catalog_handle,
                                  _in_     XTV_EVENT_FILTER *xtv_evt_list_filter,
                                  _in_out_ XTV_EVENT_LIST   *xtv_evt_list)
{
    XSTATUS             xstatus         = XSTATUS_ERROR         ;
    XUSHORT             event_index     = 0                     ;
    int                 num_items_found = 0                     ;
    XTIME               event_time      = {0}                   ;
    LOCATOR             target_locator  = {0}                   ;
    XLOCATOR_EVENT      event_locator   = {0}                   ;
    NDS_TIME            evt_time = {0};
    IP_EVENT_LOC            ip_locator          = {0};
    XLOCATOR_IP_PROGRAM     xlocator_ip_prog    = {0};
    XPROGHANDLE         program_handle_list[XCATALOG_MAX_SAME_REF_ITEMS]    = {XPROGHANDLE_ILLEGAL};
    XUSHORT user_list_size = 0;

    user_list_size = xtv_evt_list->xtv_event_id_list_size;
    xtv_evt_list->xtv_event_id_list_size = 0;

    if(xtv_evt_list_filter->xtv_evt_filter_locator.loc_type == LOCATOR_TYPE_IP_EVENT)
    {
#ifdef ENABLE_EMD_SUPPORT
        user_list_size = xtv_evt_list->xtv_event_id_list_size;
        xtv_evt_list->xtv_event_id_list_size = 0;

        num_items_found = (ULONG)user_list_size;
        if ((num_items_found > XCATALOG_MAX_SAME_REF_ITEMS) || (num_items_found == 0))
        {
            num_items_found = XCATALOG_MAX_SAME_REF_ITEMS;
        }

        xstatus = LPSDP_FindAllRefEventsByIpProgramLocExt(&(xtv_evt_list_filter->xtv_evt_filter_locator.loc.ip_evt_loc),
                        &num_items_found, (ULONG *)(&(xtv_evt_list->xtv_event_id_list[0])));
        xtv_evt_list->xtv_event_id_list_size = (XUSHORT)num_items_found;

        LPS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetEventBookedList: ",
           "xstatus[0x%x] num_items_found[%d]",
           xstatus, num_items_found));

        return xstatus;
#else
        ip_locator = xtv_evt_list_filter->xtv_evt_filter_locator.loc.ip_evt_loc;

        xstatus = APIXLocatorIPEventMake(ip_locator, &xlocator_ip_prog);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_FindAllRefEventsByIpProgramLoc(catalog_handle,
                        &xlocator_ip_prog, &num_items_found, &(program_handle_list[0]));
        }
#endif
    }
    else
    {
        /* Instead of passing the event start time to XTV, the current time is being passed
           because, the event start time is fetched from server which takes few seconds extra
           to fetch the event start time leading to sluggishness */
        APIGetUtcNdsCurrentTime(&evt_time);
        APINdsTimeToAnsiTimeType(&evt_time, &(event_time.time));

        xstatus = APIXLocatorEventMake(XTRUE, &(xtv_evt_list_filter->xtv_evt_filter_locator.loc.evt_ref),
                        &event_locator);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPSXCTLGSER_FindAllRefEventsInCatalog(catalog_handle, &event_locator, &event_time, &num_items_found,
                                            &(program_handle_list[0]));
        }
    }

    if((xstatus == XSTATUS_OK) && (num_items_found > 0))
    {
        if(num_items_found > XCATALOG_MAX_SAME_REF_ITEMS)
        {
            num_items_found = XCATALOG_MAX_SAME_REF_ITEMS;
        }

        for(event_index = 0; event_index < num_items_found; event_index++)
        {
            xstatus = LPSXCTLGSER_GetXTVEventLocator(catalog_handle, program_handle_list[event_index], &target_locator);
            if((xstatus==XSTATUS_OK) && (NULL != xtv_evt_list->xtv_event_id_list)
                &&(event_index < user_list_size))
            {
                xtv_evt_list->xtv_event_id_list[event_index] = target_locator.loc.xtv_prog_id;
            }
            else
            {
                break;
            }
        }
        if(event_index > 0)
        {
            xstatus = XSTATUS_OK;
        }
        xtv_evt_list->xtv_event_id_list_size = event_index;
    }

    return xstatus;
}

static XSTATUS GetXTVEventList(_in_ XCATHANDLE xtv_cat_handle,
                               _in_ XPROGHANDLE xtv_prog_handle,
                               _in_out_ XTV_EVENT_LIST *xtv_evt_list,
                               _in_ XTV_EVENT_FILTER *xtv_evt_filter)
{
    XSTATUS     xstatus             = XSTATUS_OK ;
    LOCATOR     locator             = {0};
    USHORT      filter_clbk_count   = 0;
    XPROGHANDLE         xtv_next_prog_handle= XPROGHANDLE_ILLEGAL   ;
    XTVEIM_AppXTVEventFilterCallBack        clbk        = NULL    ;
    XTV_APP_EVENT_FILTER_CALLBACK_STATUS    clbk_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK   ;
    XUSHORT user_list_size = 0;
    BOOLEAN      event_to_be_added = FALSE;

    user_list_size = xtv_evt_list->xtv_event_id_list_size;
    xtv_evt_list->xtv_event_id_list_size = 0;

    while((xstatus == XSTATUS_OK)
        && (xtv_prog_handle != XPROGHANDLE_ILLEGAL))
    {
        xstatus = LPSXCTLGSER_GetXTVEventLocator(xtv_cat_handle, xtv_prog_handle, &locator);

        if(xstatus == XSTATUS_OK)
        {
            clbk_status = XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK;

            for(filter_clbk_count = 0; (clbk_status == XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK) &&
                        (filter_clbk_count < MAX_ENG_XTV_FILTER_CALLBACKS) ; filter_clbk_count++)
            {
                clbk = xtv_evt_filter->xtv_evt_app_filter_clbk[filter_clbk_count];
               if  (clbk == NULL)
                {
                    break;
                }

                clbk_status = clbk(xtv_cat_handle, xtv_prog_handle, locator.loc.xtv_prog_id, (void *)xtv_evt_filter);
            }

            if(clbk_status == XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK)
            {
                event_to_be_added = MatchesGenre(xtv_cat_handle, xtv_prog_handle, xtv_evt_filter);
                if (IsCategoryNegated(xtv_evt_filter) == TRUE)
                {
                    event_to_be_added = !(event_to_be_added);
                }

                if (event_to_be_added == TRUE)
                {
                    event_to_be_added = GetCollectionEvents(xtv_cat_handle, xtv_prog_handle, xtv_evt_filter);
                }

                if (event_to_be_added == TRUE)
                {
                    event_to_be_added = IsEventViewed(xtv_cat_handle, xtv_prog_handle, xtv_evt_filter);
                }

                if ((event_to_be_added == TRUE) && (MatchesEpgInfo(xtv_cat_handle, &locator, xtv_evt_filter) == TRUE))
                {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/* TODO: Avoid Profile dependency as Profile list till maintained in AppEngine */
                   if(IsProfileServicePresent(&locator) == TRUE)
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
                    {
                        if ((NULL != xtv_evt_list->xtv_event_id_list) &&
                            (xtv_evt_list->xtv_event_id_list_size < user_list_size))
                        {
                            xtv_evt_list->xtv_event_id_list[xtv_evt_list->xtv_event_id_list_size] = locator.loc.xtv_prog_id;
                            (xtv_evt_list->xtv_event_id_list_size)++;
                        }
                        else if (NULL == xtv_evt_list->xtv_event_id_list)
                        {
                        /* It is done only for 'LPS_API_GetActualEventListSize' */
                        (xtv_evt_list->xtv_event_id_list_size)++;
                        }
                    }
                }
            }
            else if(clbk_status == XTV_APP_EVENT_FILTER_CALLBACK_STATUS_STOP)
            {
                break;
            }

            if( ((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_NUM_EVENT_MASK) == XTV_EVENT_FILTER_NUM_EVENT_MASK) &&
                (xtv_evt_list->xtv_event_id_list_size >= xtv_evt_filter->xtv_evt_filter_max_events) )
            {
                    xtv_next_prog_handle = XPROGHANDLE_ILLEGAL;
            }
            else if(xtv_evt_filter->xtv_evt_filter_list_order == XTV_EVENT_LIST_ORDER_NEXT)
            {
                xstatus = LPSXCTLGSER_GetXTVEventListNextProgramHandler(xtv_cat_handle, xtv_prog_handle,
                    &xtv_next_prog_handle);
            }
            else if(xtv_evt_filter->xtv_evt_filter_list_order == XTV_EVENT_LIST_ORDER_PREVIOUS)
            {
                xstatus = LPSXCTLGSER_GetXTVEventListPreviousProgramHandler(xtv_cat_handle, xtv_prog_handle,
                    &xtv_next_prog_handle);
            }

            if((xstatus != XSTATUS_OK) || (xtv_next_prog_handle == XPROGHANDLE_ILLEGAL))
            {
                xstatus = XSTATUS_OK;
                break;
            }

            xtv_prog_handle = xtv_next_prog_handle;
            xtv_next_prog_handle = XPROGHANDLE_ILLEGAL;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetNextXTVEvents: ",
        "return status = %u, xtv_evt_list->xtv_event_id_list_size = %lu \n",
        xstatus, xtv_evt_list->xtv_event_id_list_size));

    return xstatus;
}


static BOOLEAN MatchesGenre(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
    _in_ XTV_EVENT_FILTER *xtv_evt_filter)
{
    BOOLEAN match_genre     = TRUE;
    XSTATUS xstatus         = XSTATUS_ERROR;
    XUCHAR  genere          = 0;

    if((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_XEVENT_CATAGORY_MASK)
                                            == XTV_EVENT_FILTER_XEVENT_CATAGORY_MASK)
    {
        match_genre     = FALSE;
        xstatus = LPSXCTLGSER_GetXTVEventGenere(catalog_handle, program_handle, &genere);

        if(xstatus == XSTATUS_OK)
        {
            match_genre = MATCH_GENRE(xtv_evt_filter->xtv_evt_filter_genre_type, genere,
                            xtv_evt_filter->xtv_evt_filter_genre_mask);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "MatchesGenre: ",
                "Invalid XTV Scheduler event properties retrieved"));
        }
    }

    return match_genre;
}

static BOOLEAN MatchesEpgInfo(_in_ XCATHANDLE catalog_handle, _in_ LOCATOR *xtv_locator,
    _in_ XTV_EVENT_FILTER *xtv_evt_filter)
{
    BOOLEAN match_epginfo   = TRUE;
    XSTATUS xstatus         = XSTATUS_ERROR;
    UBYTE   xtv_catalog_private_data[XCATALOG_EPG_PRIVATE_DATA_MAX_LEN] = {0};
    USHORT  length          = 0;
    USHORT  counter         = 0;

    if((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_EPG_INFO_MASK) == XTV_EVENT_FILTER_EPG_INFO_MASK )
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MatchesEpgInfo: ",
            "[ mask XTV_EVENT_FILTER_EPG_INFO_MASK set]"));

        xstatus = LPSXCTLGSER_GetXTVEventPrivateData(xtv_locator, XTV_EPG_INFO_BIT,xtv_catalog_private_data,&length);

        if(xstatus == XSTATUS_OK)
        {
            for(counter=0;counter<length;counter++)
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MatchesEpgInfo: ",
                    "counter xtv_catalog_private_data[counter]= 0x%x, xtv_evt_filter->epg_info_mask[counter] = 0x%x",
                    counter, xtv_catalog_private_data[counter], xtv_evt_filter->epg_info_mask[counter]));

                if(!((((ULONG)(xtv_catalog_private_data[counter]))&(xtv_evt_filter->epg_info_mask[counter]))
                                    == xtv_evt_filter->epg_info_mask[counter]))
                {
                    match_epginfo = FALSE;
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MatchesEpgInfo: ", "[match_epginfo = FALSE]"));
                    break;
                }
             }
             match_epginfo = ((xtv_evt_filter->is_epginfo_mask_negated == TRUE) ? !match_epginfo : match_epginfo);
             LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MatchesEpgInfo: ", "match_epginfo[%d]",match_epginfo));
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "MatchesEpgInfo: ",
                "MatchesEpgInfo[LPSXCTLGSER_GetXTVEventPrivateData xstatus =%d]", xstatus));
        }
    }
    return match_epginfo;
}

static BOOLEAN GetCollectionEvents(_in_ XCATHANDLE catalog_handle,
                                   _in_ XPROGHANDLE program_handle,
                                   _in_ XTV_EVENT_FILTER *xtv_evt_filter)
{
    BOOLEAN                         is_coll_event   = TRUE;
    XTV_EVENT_COLLECTION_TYPE_MASK  evt_coll_mask  = XTV_EVENT_COLLECTION_TYPE_MASK_UNKNOWN;
    XULONG                          filter_coll_mask  = xtv_evt_filter->xtv_evt_filter_collection_type_mask;

    if ((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_COLLECTION_TYPE_MASK) ==
         XTV_EVENT_FILTER_COLLECTION_TYPE_MASK)
    {
        if ((filter_coll_mask & XTV_EVENT_COLLECTION_TYPE_MASK_SERIES_PLUS_MANUAL_RECURRENCE) ==
                XTV_EVENT_COLLECTION_TYPE_MASK_SERIES_PLUS_MANUAL_RECURRENCE)
        {
            filter_coll_mask |= XTV_EVENT_COLLECTION_TYPE_MASK_SERIES |
                                    XTV_EVENT_COLLECTION_TYPE_MASK_MANUAL_RECORD_RECURRENCE;
        }

        GetCollectionTypeMask(catalog_handle, program_handle, &evt_coll_mask);
        if ((filter_coll_mask & evt_coll_mask) != evt_coll_mask)
        {
            is_coll_event = FALSE;
        }

        if ((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_COLLECTION_NEGATE_MASK) ==
            XTV_EVENT_FILTER_COLLECTION_NEGATE_MASK)
        {
            is_coll_event = !(is_coll_event);
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetCollectionEvents: ",
                                "filter_coll_mask[0x%x] evt_coll_mask[0x%x] evt_to_be_added[0x%x]",
                                                    filter_coll_mask, evt_coll_mask, is_coll_event));

    return is_coll_event;
}

static void GetCollectionTypeMask(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
                               XTV_EVENT_COLLECTION_TYPE_MASK* coll_type_mask)
{
    XTV_BOOKING_TYPE    booking_type    = XTV_BOOKING_TYPE_UNKNOWN;

    if (LPSXCTLGSER_GetXTVEventBookingType(catalog_handle, program_handle, (XULONG*)&booking_type) == XSTATUS_OK)
    {
        if (booking_type == XTV_BOOKING_TYPE_SERIES)
        {
            *coll_type_mask = XTV_EVENT_COLLECTION_TYPE_MASK_SERIES;
        }
        else if (booking_type == XTV_BOOKING_TYPE_XPUSH)
        {
            *coll_type_mask = XTV_EVENT_COLLECTION_TYPE_MASK_XPUSH;
        }
        else if (booking_type == XTV_BOOKING_TYPE_MANUAL_RECORD)
        {
            *coll_type_mask = XTV_EVENT_COLLECTION_TYPE_MASK_MANUAL_RECORD_RECURRENCE;
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetCollectionTypeMask: ",
                                                 "booking_type[%d]", booking_type));
    return;
}

static BOOLEAN IsEventViewed(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
                                _in_ XTV_EVENT_FILTER *xtv_evt_filter)
{
    XSTATUS xstatus                 = XSTATUS_ERROR;
    BOOLEAN is_viewed               = FALSE;
    BOOLEAN is_event_to_be_added    = TRUE;
    XBOOL   viewed_status           = XFALSE;

    if ((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_EVENT_VIEWED_MASK) ==
                XTV_EVENT_FILTER_EVENT_VIEWED_MASK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventViewedStatus(catalog_handle, program_handle, &viewed_status);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsEventViewed: ",
                              "LPSXCTLGSER_GetXTVEventViewedStatus: xstatus[%d] viewed_status[%d]\n",
                                                                              xstatus, viewed_status));
        if ((xstatus == XSTATUS_OK) && (viewed_status == XTRUE))
        {
            is_viewed = TRUE;
        }

        if (xtv_evt_filter->viewed_flag != is_viewed)
        {
            is_event_to_be_added = FALSE;
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsEventViewed: ",
                          "event_to_be_added[%d]\n", is_event_to_be_added));
    return is_event_to_be_added;
}

static BOOLEAN IsCategoryNegated(XTV_EVENT_FILTER *xtv_event_filter)
{
    BOOLEAN negate_category = FALSE;

    if (((xtv_event_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_XEVENT_CATAGORY_MASK) ==
        XTV_EVENT_FILTER_XEVENT_CATAGORY_MASK) && ((xtv_event_filter->xtv_evt_filter_mask &
        XTV_EVENT_FILTER_CATEGORY_NEGATE_MASK) == XTV_EVENT_FILTER_CATEGORY_NEGATE_MASK) &&
        (xtv_event_filter->is_category_negated == TRUE))
    {
        negate_category = TRUE;
    }

    return negate_category;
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
        if(OK == xstatus)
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

static XTV_EVENT_RECORD_STATUS_MASK getRecordStatusMaskFromRecordStatus(XTV_EVENT_RECORD_STATUS evt_record_status)
{
    XTV_EVENT_RECORD_STATUS_MASK evt_record_status_mask = XTV_EVENT_RECORD_STATUS_MASK_UNKNOWN;

    switch(evt_record_status)
    {
        case XTV_EVENT_RECORD_STATUS_RECORD:
                evt_record_status_mask = XTV_EVENT_RECORD_STATUS_MASK_RECORD;
                break;
        case XTV_EVENT_RECORD_STATUS_RECORDING:
                evt_record_status_mask = XTV_EVENT_RECORD_STATUS_MASK_RECORDING;
                break;
        case XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED:
                evt_record_status_mask = XTV_EVENT_RECORD_STATUS_MASK_PARTIAL_RECORDED;
                break;
        case XTV_EVENT_RECORD_STATUS_FAILED:
                evt_record_status_mask = XTV_EVENT_RECORD_STATUS_MASK_FAILED;
                break;
        case XTV_EVENT_RECORD_STATUS_RECORDED:
                evt_record_status_mask = XTV_EVENT_RECORD_STATUS_MASK_RECORDED;
                break;
        case XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDING:
                evt_record_status_mask = XTV_EVENT_RECORD_STATUS_MASK_PARTIAL_RECORDING;
                break;
        case XTV_EVENT_RB_RECORDING:
                evt_record_status_mask = XTV_EVENT_RECORD_STATUS_MASK_RB_RECORDING;
                break;
        case XTV_EVENT_RB_PARTIAL_RECORDING:
                evt_record_status_mask = XTV_EVENT_RECORD_STATUS_MASK_RB_PARTIAL_RECORDING;
                break;
        default: break;
    }

    return evt_record_status_mask;
}


#ifdef FEATURE_IP_PDL
/* As of now if the content type is not of all supporting videos content type,
 * then it is considered as Regular.
 * In future if a new content is intruduced, the corresponding content type
 * has to be added here in the check */
static BOOLEAN IsContentTypeRegular(_in_ UBYTE content_type)
{
    BOOLEAN ret = FALSE;

    if ((content_type != CONTENT_TYPE_TRAILERS) &&
                (content_type != CONTENT_TYPE_MARKETING_VIDEO) &&
                (content_type != CONTENT_TYPE_HELP_VIDEO))
    {
        ret = TRUE;
    }
    return ret;
}
#endif /* FEATURE_IP_PDL */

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

/******************************************************************************
 *
 *  Function Name : CompareCurrencyFormats
 *  Description   : Cpmpare the currency format Number to store in NVRAM in PPV History
 *  Changes       :
 *  Returns       : XBOOL
 *
 *****************************************************************************/
static BOOLEAN CompareCurrencyFormats(NVRAM_CURRENCY_FORMAT *nvram_currency_format,
    CA_PRICE_DISPLAY off_air_currency_format)
{
    BOOLEAN match = TRUE;
    UBYTE   symbol_index;

    if(   (nvram_currency_format->decimal_places !=  off_air_currency_format.decimal_places) ||
          (nvram_currency_format->thousands_char !=  off_air_currency_format.thousands_char) ||
          (nvram_currency_format->decimal_char   !=  off_air_currency_format.decimal_char) )
    {
        match = FALSE;
    }
    else
    {
        for (symbol_index=0; symbol_index<EPGE_NV_NUM_CURRENCY_FORMAT; symbol_index++)
        {
            if ((nvram_currency_format->pre_symbol[symbol_index] == 0) &&
                (off_air_currency_format.pre_symbol[symbol_index] == 0))
            {
                break;
            }
            else if (nvram_currency_format->pre_symbol[symbol_index] !=
                        off_air_currency_format.pre_symbol[symbol_index])
            {
                match = FALSE;
                break;
            }
        }

        for (symbol_index=0; symbol_index<EPGE_NV_NUM_CURRENCY_FORMAT; symbol_index++)
        {
            if ((nvram_currency_format->post_symbol[symbol_index] == 0) &&
                (off_air_currency_format.post_symbol[symbol_index] == 0))
            {
                break;
            }
            else if (nvram_currency_format->post_symbol[symbol_index] !=
                        off_air_currency_format.post_symbol[symbol_index])
            {
                match = FALSE;
                break;
            }
        }

    }
    return (match);
}

/******************************************************************************
 *
 *  Function Name : UpdateSavedCurrencyFormat
 *  Description   : Update the currency format in the NVRAM from PPV History Info
 *  Changes       :
 *  Returns       : XBOOL
 *
 *****************************************************************************/
static STATUS UpdateSavedCurrencyFormat(UBYTE *currency_format_slot,
    CA_PRICE_DISPLAY off_air_currency_format)
{
    NVRAM_GENERAL_SETTINGS  general_settings        = {0};
    NVRAM_CURRENCY_FORMAT   nvram_currency_format   = {0};
    UBYTE                   slot                    = 0;
    UBYTE                   symbol_index            = 0;
    STATUS                  status                  = OK;
    BOOLEAN                 UpdateCurrency          = FALSE;

    status = STORAGE_API_GetGeneralSettings(&general_settings);

    if( EPGE_NV_NUM_CURRENCY_FORMAT != 0)
    {
        slot = (UBYTE)(general_settings.current_currency_format_num % EPGE_NV_NUM_CURRENCY_FORMAT);
    }

    status |= STORAGE_API_GetCurrencyFormat(&nvram_currency_format, slot);

    if (status == OK || status == NSTATUS_ERROR_EMPTY || status == NSTATUS_ERROR_CSUM)
    {
        if (status == OK && CompareCurrencyFormats(&nvram_currency_format, off_air_currency_format) == FALSE)
        {
            slot++;
            UpdateCurrency = TRUE;
        }
        if (status == NSTATUS_ERROR_EMPTY || status == NSTATUS_ERROR_CSUM)
        {
            UpdateCurrency = TRUE;
        }

        if (UpdateCurrency)
        {
            if( EPGE_NV_NUM_CURRENCY_FORMAT != 0)
            {
                slot = (UBYTE)(slot % EPGE_NV_NUM_CURRENCY_FORMAT);
            }

            nvram_currency_format.decimal_places = off_air_currency_format.decimal_places;
            nvram_currency_format.thousands_char = off_air_currency_format.thousands_char;
            nvram_currency_format.decimal_char = off_air_currency_format.decimal_char;

            for (symbol_index=0; symbol_index<NVRAM_MAX_SYMBOL_CHARS; symbol_index++)
            {
                nvram_currency_format.pre_symbol[symbol_index]  = off_air_currency_format.pre_symbol[symbol_index];
                nvram_currency_format.post_symbol[symbol_index] = off_air_currency_format.post_symbol[symbol_index];
            }

            general_settings.current_currency_format_num = slot;
            STORAGE_API_PutGeneralSettings (&general_settings);

            STORAGE_API_PutCurrencyFormat(&nvram_currency_format, slot);
        }
    }

    *currency_format_slot = slot;

    return (status);
}

