/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * lpsapi_CommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 24-06-2025
 *
 * @brief This file contains the Mock Class header file GTest L2 Test cases
    for LPS Interfaces it uses Unique class object to handle C to CPP call transition.
 */

#ifndef LPS_API_COMMON_MOCK_HEADER
#define LPS_API_COMMON_MOCK_HEADER


#include <gtest/gtest.h>
#include <gmock/gmock.h>

/* ANSI includes */
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>


#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include <time.h>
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
#include "coredbg.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_FOLDER_SUPPORT
#include "xwrap_tag.h"
#include "dvr_tag.h"
#endif

#ifdef FEATURE_GROUP_PROP_IN_HDD
#include <nds/xstd.h>
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "apimdm.h"
#endif

#include "lpsapi_corestubs.h"
#include "lpsapi_common.h"
#include "lpsapi_signup.h"
#include "lpsapi_list.h"
#include "lpsapi_book.h"
#include "lpsapi_remotebook.h"
#include "lpsapi_xclient.h"
#include "lpsapi_series.h"
#include "lpsapi_rcm.h"
#include "lpsapi_event.h"
#include "lpsapi_init.h"
#include "lpsapi_util.h"

#include "lps_init.h"
#include "lps_util.h"
#include "lps_xctlgser.h"
#include "lps_debug.h"
#include "lps_book.h"
#include "lps_signup.h"
#include "lps_series.h"
#include "lps_manrec.h"
#include "lps_event.h"
#include "lps_dvbeim.h"
#include "lps_config.h"
#include "lps_xsetup.h"
#include "lps_list.h"
#include "lps_service.h"
#include "lps_book.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#ifdef __cplusplus
}
#endif
#include "EvoMockBase.h"

using namespace ::testing;

class LPS_API_CommonMock :public EvoModuleMock
{
public:
    virtual ~LPS_API_CommonMock(){}
    /* Mocks for lpsapi_series.h file*/
    MOCK_METHOD(XSTATUS, LPS_API_XSeriesBookSeries, (LOCATOR *xtv_event_locator, XSIGNUP_ID *signup_id), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSeriesDeleteSeries, (XSIGNUP_ID signup_id, XTV_EVENT_CANCEL_OPTION cancel_option), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSeriesMergeEventToSignup, (LOCATOR *xtv_evt_locator, XSIGNUP_ID *signup_id), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSeriesDeleteSeriesEx, (LOCATOR *group_locator, XTV_CANCEL_OPTION_INFO *cancel_option_info), ());

    /* Mocks for lpsapi_rcm.h file*/
    MOCK_METHOD(XSTATUS, LPS_API_XRCMGetConflictXtvEventList, (XRCM_CONFLICT_HANDLE conflict_handle, XRCM_SESSION_HANDLE session_handle, XULONG app_query_type, XTV_EVENT_LIST *conflict_list), ());
    MOCK_METHOD(XSTATUS, LPS_API_XRCMGetConflictHandle, (LOCATOR *locator, XRCM_CONFLICT_TYPE conflict_type, XQUOTA_ID partition_type, XRCM_CONFLICT_HANDLE *conflict_handle, XBOOL *is_conflict_exists), ());
    MOCK_METHOD(XSTATUS, LPS_API_XRCMCheckConflict, (LOCATOR *locator, LONG app_conf_type_mask, ULONG *conflict_type_mask), ());
    MOCK_METHOD(XSTATUS, LPS_API_XRCMIsResolved, (XRCM_CONFLICT_HANDLE conflict_handle, XBOOL *is_resolved), ());
    MOCK_METHOD(XSTATUS, LPS_API_XRCMCheckTunerImmediateConflict, (XLOCATOR *src_locator, XLOCATOR *destination_locator, XRCM_CONFLICT_HANDLE *conflict_handle, XBOOL *conflict_exists), ());
    MOCK_METHOD(void, LPS_API_XRCMClearConflictInfo, (XULONG conflict_handle, LONG app_conf_type), ());
    MOCK_METHOD(void, LPS_API_XRCMSetConflictLiveInfo, (LOCATOR *service_locator, XRCM_CONFLICT_HANDLE conflict_handle, CONTEXT_ID context_id), ());
    MOCK_METHOD(XSTATUS, LPS_API_XRCMGetConflictLiveLocator, (LOCATOR *service_locator), ());
    MOCK_METHOD(XSTATUS, LPS_API_XRCMGetConflictLiveLocatorEx, (LOCATOR *service_locator, USHORT *number_of_conflict_live_locators), ());
    MOCK_METHOD(XSTATUS, LPS_API_XRCMReleaseConflict, (XRCM_CONFLICT_HANDLE conflict_handle), ());
    MOCK_METHOD(XSTATUS, LPS_API_XRCMOpenConflictSession, (XRCM_CONFLICT_HANDLE conflict_handle, XRCM_SESSION_HANDLE *session_handle), ());
    MOCK_METHOD(XSTATUS, LPS_API_XRCMCloseConflictSession, (XRCM_CONFLICT_HANDLE conflict_handle, XRCM_SESSION_HANDLE session_handle), ());
    MOCK_METHOD(XSTATUS, LPS_API_XRCMTestResolution, (XRCM_CONFLICT_HANDLE conflict_handle, XRCM_SESSION_HANDLE session_handle, XBOOL *is_resolved), ());
    MOCK_METHOD(XSTATUS, LPS_API_XRCMResetResolution, (XRCM_CONFLICT_HANDLE conflict_handle, XRCM_SESSION_HANDLE session_handle), ());
    MOCK_METHOD(XSTATUS, LPS_API_XRCMResetJobInResolution, (XRCM_CONFLICT_HANDLE conflict_handle, XRCM_SESSION_HANDLE session_handle, LOCATOR *xtv_event_locator), ());
    MOCK_METHOD(XSTATUS, LPS_API_XRCMCommitResolution, (XRCM_CONFLICT_HANDLE conflict_handle, XRCM_SESSION_HANDLE session_handle, XBOOL conflict_resolved, XBOOL *is_resolved), ());
    MOCK_METHOD(XSTATUS, LPS_API_XRCMAddItemToResolution, (XRCM_CONFLICT_HANDLE conflict_handle, XRCM_SESSION_HANDLE session_handle, LOCATOR *xtv_event_locator), ());

    /* Mocks for lpsapi_common.h file*/
    MOCK_METHOD(STATUS, LPS_API_SetConfigParams, (LPS_CONFIG_PARAMS lps_config_param, void *value), ());

    /* Mocks for lpsapi_util.h file*/
#ifdef ENABLE_LP64_SUPPORT
    MOCK_METHOD(XSTATUS, LPS_API_UTIL_GetXtvProgIdFromCU, (UBYTE * content_identifier, ULONG *prog_id, ULONG buffer_length), ());
#endif
    MOCK_METHOD(STATUS, LPS_API_SecondHandler, (), ());
    MOCK_METHOD(STATUS, LPS_API_UTIL_GetContentIdentifierFromLocator, (LOCATOR* loc, UBYTE* content_identifier), ());
    MOCK_METHOD(STATUS, LPS_API_UTIL_GetContentIdentifierFromProgramId, (ULONG xtv_program_id, UBYTE *content_identifier), ());
    MOCK_METHOD(STATUS, LPS_API_UTIL_GetLocatorFromCU, (UBYTE* content_identifier, LOCATOR* loc), ());
    MOCK_METHOD(STATUS, LPS_API_UTIL_GetLocatorTypeFromCU, (UBYTE* content_identifier, LOCATOR_TYPE *loc_type), ());
    MOCK_METHOD(STATUS, LPS_API_UTIL_GetOriginTypeFromCU, (UBYTE* content_identifier, CONTENT_ORIGIN_TYPE *origin_type), ());
    MOCK_METHOD(STATUS, LPS_API_UTIL_GetContentReference, (LOCATOR* locator, UBYTE* content_ref, ULONG buffer_length), ());
    MOCK_METHOD(void, LPS_API_UTIL_ChangeEndianLong, (ULONG * data, UBYTE num_bytes), ());
    MOCK_METHOD(void, LPS_API_UTIL_ChangeEndianShort, (USHORT * data), ());
    MOCK_METHOD(void, LPS_API_UTIL_YMDToModJulienDate, (USHORT * local_mjd, USHORT year, UBYTE month, UBYTE day), ());
    MOCK_METHOD(ULONG, LPS_API_UTIL_ConvertBCDtoDecimal, (ULONG bcd_value), ());
    MOCK_METHOD(XSTATUS, LPS_API_UTIL_GetSeriesIdFromCU, (UBYTE* content_identifier, ULONG *series_id, ULONG buffer_length), ());
    MOCK_METHOD(XSTATUS, LPS_API_UTIL_GetSignupIdFromCU, (UBYTE * content_identifier, ULONG *signup_id, ULONG buffer_length), ());
    MOCK_METHOD(XSTATUS, LPS_API_UTIL_GetGroupFromCU, (UBYTE* content_identifier, UBYTE* grp_id, ULONG buffer_length), ());
    MOCK_METHOD(XULONG, LPS_API_UTIL_GetXTVEventBookingTypeFromParams, (XULONG xbooking_type, XBOOL is_remind, XBOOL is_record, XBOOL is_manual, XBOOL is_download, XBOOL is_auto_tune), ());
    MOCK_METHOD(STATUS, LPS_API_UTIL_GetContentInstanceReference, (LOCATOR* locator, CU_GET_CONTENT_REF_TYPE content_ref_type, ULONG buffer_length, UBYTE* content_ref), ());

    /* Mocks for lpsapi_remotebook.h file*/
    MOCK_METHOD(STATUS, LPS_API_REMOTEBOOK_ProcessRemoteBooking, (UBYTE *payload), ());
    MOCK_METHOD(STATUS, LPS_API_REMOTEBOOK_InitCmdId, (), ());
    MOCK_METHOD(void, LPS_API_REMOTEBOOK_ResetCmdIdToDefault, (), ());
    MOCK_METHOD(STATUS, LPS_API_REMOTEBOOK_UpdateRemoteBookConfigCache, (REMOTE_BOOKING_MESSAGE *remote_book_msg), ());
    MOCK_METHOD(STATUS, LPS_API_REMOTEBOOK_BookEvent, (REMOTE_BOOKING_MESSAGE *rem_book_msg), ());
    MOCK_METHOD(STATUS, LPS_API_REMOTEBOOK_ParsePayload, (UBYTE *payload, REMOTE_BOOKING_MESSAGE *remote_book_msg, BOOLEAN *duplicate), ());

    /* Mocks for lpsapi_xclient.h file*/
    MOCK_METHOD(XSTATUS, LPS_API_RegisterWithXCLIENT, (LPS_XCLIENT_PARAMS *register_params, XCLIENT_ID *xtv_client_id), ());
    MOCK_METHOD(XSTATUS, LPS_API_UnregisterWithXCLIENT, (XCLIENT_ID xtv_client_id), ());

    /* Mocks for lpsapi_manrec.h file*/
    MOCK_METHOD(XSTATUS, LPS_API_ManrecBookOnceManualRecord, (XTV_BOOKABLE_EVENT *bookable_info, XTV_EVENT_BOOKING_OPTION *xtv_booking_option, LOCATOR *xtv_event_loc, XTV_BOOKING_STATUS *booking_state), ());
    MOCK_METHOD(XSTATUS, LPS_API_ManrecBookRecurranceManualRecord, (LOCATOR *service_locator, XTV_EVENT_BOOKING_OPTION *xtv_booking_option, XTV_BOOKING_STATUS *booking_state, XTV_COLLECTION_INFO *xtv_collection_info), ());
    MOCK_METHOD(XSTATUS, LPS_API_ManrecGetManualRecordFrequency, (UBYTE *crid, XULONG *manual_record_frequency), ());

    /* Mocks for lpsapi_signup.h file*/
    MOCK_METHOD(XSTATUS, LPS_API_XSignupCreateSignupProperties, (LOCATOR *locator, XTV_SIGNUP_PROP *signup_prop), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupCreateSignupIdListCache, (XTV_COLLECTION_FILTER *collection_filter, XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter, XTV_SIGNUP_LIST_CACHE *signup_list_cache, ULONG *num_of_signup), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupSetPropNumber, (XSIGNUP_ID signup_id, XTV_COLLECTION_TYPE collection_type, XTV_COLLECTION_PROP_MASK prop_mask, ULONG val), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetGroupLockStatus, (LOCATOR *group_locator, XULONG pref_type, BOOLEAN *is_locked), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupGetPropNumber, (XSIGNUP_ID signup_id, XTV_COLLECTION_TYPE collection_type, XTV_COLLECTION_PROP_MASK prop_mask, ULONG *val), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupGetBooleanProperty, (XSIGNUP_ID signup_id, XTV_COLLECTION_TYPE collection_type, XTV_COLLECTION_PROP_MASK prop_mask, XBOOL *val), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupSetDiskStoreType, (LOCATOR *locator, XULONG pref_type, DISK_STORE_OPTION *disk_store_option), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupGetSignupIdFromXtvLocator, (LOCATOR *xtv_event_locator, XSIGNUP_ID *signup_id), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupProcessSignupAction, (XTV_SIGNUP_PROP *signup_prop, XSIGNUP_HANDLE signup_handle), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupGetNumOfSignups, (XTV_COLLECTION_TYPE coll_type, XULONG *total_booked_active_signups), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupValidate, (XTV_SIGNUP_PROP *signup_prop, XSIGNUP_HANDLE *signup_handle), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupDelete, (XTV_COLLECTION_TYPE collection_type, ULONG group_id, XTV_EVENT_CANCEL_OPTION cancel_option, XSIGNUP_ID *removed_signup_id), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupDeleteAll, (XTV_COLLECTION_TYPE collection_type, XTV_EVENT_CANCEL_OPTION cancel_option, XSIGNUP_ID *signup_id_list, XULONG *num_of_signups), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupCheckGroupNameSignalingUsed, (XSIGNUP_ID signup_id, XTV_COLLECTION_TYPE collection_tpe, XBOOL *is_used), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupGetGroupName, (XSIGNUP_ID signup_id, XTV_COLLECTION_TYPE collection_tpe, XSTRING series_name), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupGetGroupNamefromEventName, (XSTRING event_name, XBOOL copy_default_group_name, XSTRING series_name), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupSetGroupName, (XSIGNUP_ID signup_id, XTV_COLLECTION_TYPE collection_tpe, XSTRING series_name), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupGetManualRecordFrequency, (XSIGNUP_ID signup_id, XULONG* manual_record_frequency), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupGetManualRecordServiceLocator, (XSIGNUP_ID signup_id, LOCATOR* srv_loc), ());
    MOCK_METHOD(BOOLEAN, LPS_API_XSignupIsEventPartOfCollection, (LOCATOR *event_loc, XTV_COLLECTION_INFO *xtv_collection_info), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupGetCollectionInfo, (XTV_COLLECTION_INFO *collection_info), ());
    MOCK_METHOD(STATUS, LPS_API_XSignupGetGroupIdFromSignupId, (XSIGNUP_ID signup_id, XTV_COLLECTION_TYPE collection_type, ULONG* group_id), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupGetCollectionInfoSecondaryProperties, (XTV_COLLECTION_INFO *collection_info), ());
    MOCK_METHOD(XBOOL, LPS_API_XSignupIsSignupFound, (XSIGNUP_ID signup_id, XTV_COLLECTION_TYPE *collection_type), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupExtractGroupNameFromUTF8EncodedString, (XUCHAR* event_name_string, XUCHAR* group_name, BOOLEAN* is_group_name_signaled), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupExtractChapterNumberFromUTF8EncodedString, (XUCHAR* event_name_string, XUCHAR* chapter_number), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupExtractEpisodeNameFromUTF8EncodedString, (XUCHAR* event_name_string, XUCHAR* episode_name), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupGetSignupHandleFromXtvLocator, (LOCATOR *xtv_event_locator, XTV_COLLECTION_TYPE *collection_type, XSIGNUP_HANDLE *signup_handle), ());
    
#ifdef FEATURE_SYNC_AND_GO
    MOCK_METHOD(XSTATUS, LPS_API_XSignupAddTranscode, (XSIGNUP_ID signup_id, XULONG* transcode_profileIDs, XUSHORT no_of_profiles, XTV_COLLECTION_TYPE collection_type, E_XSIGNUP_ADD_ACTION action), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupDeleteTranscode, (XSIGNUP_ID signup_id, XULONG* transcode_profileIDs, XUSHORT no_of_profiles, XTV_COLLECTION_TYPE collection_type, XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option), ());
    MOCK_METHOD(XSTATUS, LPS_API_XSignupGetTranscodeProfiles, (XSIGNUP_ID signup_id, XTV_COLLECTION_TYPE collection_type, XULONG* transcode_profileIDs, XUSHORT* no_of_profiles), ());
    
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    MOCK_METHOD(XSTATUS, LPS_API_GetSeriesTranscodeSignupId, (XULONG transcode_id, XSIGNUP_ID *trans_signup_id), ());
#endif
#endif

    /* Mocks for lpsapi_init.h file*/
    MOCK_METHOD(STATUS, LPS_API_Init, (), ());
    MOCK_METHOD(XSTATUS, LPS_API_InitializeBooking, (LPS_SYSTEM_MODE sysmode_to_init), ());
#ifdef FEATURE_XTV_TWO_STEP_INIT
    MOCK_METHOD(XSTATUS, LPS_API_UninitializeBooking, (LPS_SYSTEM_MODE sysmode_to_uninit), ());
#endif
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVClientID, (XCLIENT_ID *lps_xtv_client_id), ());

    /* Mocks for lpsapi_xsetup.h file*/
    MOCK_METHOD(XSTATUS, LPS_API_XSETUPSetReminderNotificationTime, (XUSHORT duration), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetNumberOfAllowedBookings, (USHORT num_of_bookings), ());
    MOCK_METHOD(XSTATUS, LPS_API_XTVShutDown, (), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetFatalErrorStatus, (XDATA* pFatal_error_status), ());

    /* Mocks for lpsapi_list.h file*/
    MOCK_METHOD(XSTATUS, LPS_API_GetEventList, (XTV_EVENT_FILTER *xtv_evt_filter, XTV_EVENT_LIST *xtv_evt_list), ());
    MOCK_METHOD(STATUS, LPS_API_GetCurrentXTVEventInfo, (LOCATOR *xtv_event_loc, BOOLEAN *event_scheduled, ULONG *duration_to_start, ULONG *event_duration), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetContentOffsetInfo, (LOCATOR *event_locator, CONTENT_OFFSET_INFO_LIST *offset_info_list), ());
    MOCK_METHOD(STATUS, LPS_API_GetNextXTVEventInfo, (XTV_EVENT_FILTER *xtv_filter, BOOLEAN *event_scheduled, ULONG *duration_to_start), ());
    MOCK_METHOD(XSTATUS, LPS_API_TotalBookedXTVEventInfo, (XULONG *total_booked_event), ());
    MOCK_METHOD(XSTATUS, LPS_API_createHistoryInfoList, (HISTORY_INFO_FILTER *history_info_list_filter, PPV_HISTORY_INFO_LIST *ppv_history_info_list), ());
    MOCK_METHOD(XSTATUS, LPS_API_IsValidXTVProgramID, (ULONG xtv_program_id), ());
    MOCK_METHOD(STATUS, LPS_API_SetExPurchaseData, (USHORT slot_number, USHORT ex_ppv_data_len, UBYTE *ex_ppv_data), ());
#ifdef FEATURE_BOOKMARKS
    MOCK_METHOD(XSTATUS, LPS_API_CreateBookmarkList, (LOCATOR *xtv_event_loc, ULONG *bookmark_list, USHORT *bookmark_list_size), ());
#endif
    MOCK_METHOD(XSTATUS, LPS_API_GetActualEventListSize, (XTV_EVENT_FILTER *xtv_evt_filter, XULONG *event_list_size), ());

/* Mocks for lpsapi_event.h file*/
    MOCK_METHOD(void, LPS_API_RegisterXTVEventNotificationClBk, (LPS_XTVNotificationFun clbkFunc), ());
    MOCK_METHOD(void, LPS_API_RegisterLPSEventNotificationClBk, (LPS_CLIENT_ID lps_client_id, ULONG event_mask, LPS_NotifyLPSEventFun clbkFunc), ());
    MOCK_METHOD(STATUS, LPS_API_AddClient, (UBYTE *client_name, LPS_CLIENT_ID *lps_client_id), ());
    MOCK_METHOD(STATUS, LPS_API_RemoveClient, (LPS_CLIENT_ID lps_client_id), ());
    MOCK_METHOD(STATUS, LPS_API_MonitorReminderNotification, (BOOLEAN start_monitor), ());
    
#ifdef FEATURE_PPVR_SUPPORT
    MOCK_METHOD(void, PVRDBPNotificationClBk, (DBC_CLIENT_HANDLE client_handle, uint32_t event, void* payload), ());
#endif /* FEATURE_PPVR_SUPPORT */

/* Mocks for lpsapi_book.h file */
    MOCK_METHOD(XSTATUS, LPS_API_BookEvent, (XTV_BOOKABLE_EVENT *xtv_bookable_event, XTV_EVENT_BOOKING_OPTION *xtv_booking_option, LOCATOR *xtv_booked_event_loc, XTV_BOOKING_STATUS *booking_state, XTV_BOOKING_TYPE *old_booking_type), ());
    MOCK_METHOD(XSTATUS, LPS_API_BookIPEvent, (IP_EVENT *bookable_event, XTV_EVENT_BOOKING_OPTION *booking_option, LOCATOR *booked_xtv_event_loc, XTV_BOOKING_STATUS* booking_state), ());
#ifdef FEATURE_SYNC_AND_GO
    MOCK_METHOD(XSTATUS, LPS_API_BookTranscodeEvent, (LOCATOR *xtv_event_src_loc, XULONG transcode_profile_id, LOCATOR *xtv_transcode_event_loc), ());
    MOCK_METHOD(XSTATUS, LPS_API_BookTranscodeEx, (LPS_TRANSCODE_BOOKING_OPTIONS *booking_options, ULONG *xtv_transcode_event), ());
    MOCK_METHOD(XSTATUS, LPS_API_DeleteTranscodeEvent, (LOCATOR *event_locator, XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option, ULONG transcode_id), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetSideloadState, (LOCATOR *event_locator, UBYTE type, USHORT *sideload_state), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetTranscodedLocators, (LOCATOR *source_event_locator, USHORT *no_of_locators, LOCATOR *transcoded_event_locator), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetTranscodeEventProperty, (LOCATOR *event_locator, LPS_TRANSCODE_EVENT_PROPERTY *transcode_property), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventTranscodeBookingStatus, (LOCATOR* xtv_event_loc, XTRANSCODE_BOOKING_STATUS* transcode_booking_status), ());
#endif
    MOCK_METHOD(XSTATUS, LPS_API_BookReviewBufferEvent, (LOCATOR *rb_event_loc, DVB_SERVICE_INFO *service_info, LOCATOR *xtv_booked_event_loc, XTV_BOOKING_STATUS *booking_state), ());
    MOCK_METHOD(XSTATUS, LPS_API_CommitBookedEvent, (XTV_BOOKING_TYPE xtv_booking_type, XTV_BOOKING_STATUS xtv_booking_strategy, LOCATOR *booked_xtv_event_loc, XTV_EVENT_BOOKING_COMMIT_OPTION booking_commit_option, XBOOL *is_commit_done, XTV_BOOKING_TYPE original_booking_type), ());
    MOCK_METHOD(XSTATUS, LPS_API_CancelXTVEvent, (LOCATOR *xtv_event_loc, XTV_EVENT_CANCEL_OPTION xtv_event_cancel_option), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventName, (LOCATOR *xtv_evt_loc, XBOOL is_parsing_required, UBYTE *evt_name, USHORT *size), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetParsedXTVEventName, (UBYTE *evt_name, UBYTE *parsed_event_name), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventChapterNumber, (LOCATOR *xtv_evt_loc, UBYTE *chapter_number, USHORT *size), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventDescription, (LOCATOR *xtv_evt_loc, UBYTE *evt_desc, USHORT *size), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventSchedulerEventInfo, (LOCATOR *event_locator, LPS_BOOKABLE_EVENT_INFO *evt_info), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventSchedulerEventLocator, (LOCATOR *event_locator, LOCATOR *scheduler_locator), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventServiceName, (LOCATOR *event_locator, UBYTE *evt_service_name, USHORT *size), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventRecordTimeInfo, (LOCATOR *event_locator, XTV_EVENT_RECORD_TIME_INFO *record_time_info), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventBookingInfo, (LOCATOR *event_locator, XTV_EVENT_BOOKING_OPTION *booking_option_info), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVDownloadedEventDiskSize, (XULONG *total_downloaded_disk_size), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventDiskInfo, (LOCATOR *event_locator, XTV_EVENT_DISK_INFO *disk_size_info), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetXTVEventDiskInfo, (LOCATOR *event_locator, XTV_EVENT_DISK_INFO *disk_info, XTV_DISK_RECORD_INFO disk_record_info_code), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetXTVEventCopyInfo, (LOCATOR *event_locator, XBOOL copy_property), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetPlaybackStatus, (LOCATOR *event_locator, BOOLEAN *playback_status), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetXTVLastPlaybackPosition, (LOCATOR *event_locator, XULONG last_playback_position), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventStatusInfo, (LOCATOR *xtv_evt_loc, XTV_EVENT_STATUS_INFO *event_status_info), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetManualRecordFrequency, (LOCATOR *xtv_evt_locator, XULONG *frequency), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventPpvInfo, (LPS_BOOKING_PURCHASE_INFO *ppv_info), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetXTVEventPpvInfo, (LPS_BOOKING_PURCHASE_INFO *ppv_info), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventBookingType, (LOCATOR *event_locator, XTV_BOOKING_TYPE *booking_type), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetXTVEventBookingType, (LOCATOR *event_locator, XTV_BOOKING_TYPE booking_type), ());
    MOCK_METHOD(XSTATUS, LPS_API_IsSeriesEvent, (LOCATOR *event_locator, BOOLEAN *is_series_event), ());
    MOCK_METHOD(XSTATUS, LPS_API_IsEventBooked, (LOCATOR *dvb_event_locator, ULONG eventStartTime, XTV_BOOKING_TYPE *booking_type), ());
    MOCK_METHOD(XSTATUS, LPS_API_BookedEventAccepted, (LOCATOR *booked_xtv_event_loc), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetPDLEventInfo, (LOCATOR *event_locator, PDL_EVENT_INFO *pdl_event_info), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventContentStatus, (LOCATOR* xtv_event_loc, XCONTENT_STATUS* content_status), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetPDLEventDownloadStatus, (LOCATOR* xtv_event_loc, XDOWNLOAD_BOOKING_STATUS* download_status), ());
    MOCK_METHOD(XSTATUS, LPS_API_IsDownloadEvent, (LOCATOR* xtv_event_loc, BOOLEAN* is_download), ());
    MOCK_METHOD(XSTATUS, LPS_API_IsBookedEventAccepted, (LOCATOR *booked_xtv_event_loc, ULONG *isaccepted), ());
    MOCK_METHOD(XSTATUS, LPS_API_QueryFecm, (LOCATOR *xtv_event_locator, UBYTE* fecm, USHORT *length), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetPurchaseHistoryInfo, (LPS_BOOKING_PURCHASE_INFO *purchase_info, UBYTE* event_name, UBYTE content_type, LOCATOR *loc, USHORT catalog_id), ());
#ifdef FEATURE_BOOKMARKS
    MOCK_METHOD(XSTATUS, LPS_API_AddBookmark, (LOCATOR *xtv_event_loc, XDURATION bookmark_position, XTV_BOOKING_STATUS *booking_state), ());
    MOCK_METHOD(XSTATUS, LPS_API_DeleteBookmark, (LOCATOR *xtv_event_loc, XDURATION bookmark_position), ());
    MOCK_METHOD(XSTATUS, LPS_API_MoveToPreviousBookmark, (LOCATOR *xtv_event_loc, XDURATION *bookmark_position), ());
    MOCK_METHOD(XSTATUS, LPS_API_MoveToNextBookmark, (LOCATOR *xtv_event_loc, XDURATION *bookmark_position), ());
#endif
#ifdef FEATURE_EXT_EVENT_INFO
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVExtendedEventDescription, (LOCATOR *evt_loc, UBYTE *extended_descr, XUSHORT *length), ());
#endif
    MOCK_METHOD(XSTATUS, LPS_API_UpdateNvramPPVCardSlotData, (PL_CA_EVENT_ACCOUNT_SLOT_UPDATE *payload), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetEventName, (LOCATOR *xtv_event_loc, XSTRING event_name), ());
    MOCK_METHOD(XSTATUS, LPS_API_IsXTVEvtIdEqual, (XPROGRAM_ID xtv_evt_id_1, XPROGRAM_ID xtv_evt_id_2, BOOLEAN *is_equal), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventPrivateData, (LOCATOR *event_locator, UBYTE item_id, UBYTE *catalog_data, USHORT *length), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetOPPVEventIdentifier, (LOCATOR *locator, USHORT length, UBYTE *oppv_id), ());
#ifdef FEATURE_IP_PDL
    MOCK_METHOD(XSTATUS, LPS_API_GetIPEventLocator, (LOCATOR *event_locator, LOCATOR *ip_event_locator), ());
#endif
    MOCK_METHOD(XSTATUS, LPS_API_GetEventServiceType, (LOCATOR *event_locator, XUSHORT *evt_service_type), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetEventDVBServiceType, (LOCATOR *event_locator, SERVICE_TYPE *dvb_service_type), ());
#ifdef FEATURE_XTV_TWO_STEP_INIT
    MOCK_METHOD(XSTATUS, LPS_API_IsCACompatible, (LOCATOR *event_locator, BOOLEAN *is_ca_compatible), ());
#endif
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventServicePseudoChNumber, (LOCATOR *event_locator, SERVICE_CHANNEL_NUM *pseudo_ch), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetXTVEventPrivateData, (LOCATOR *xtv_event_locator, UBYTE item_id, UBYTE *catalog_data, USHORT length), ());
    MOCK_METHOD(XSTATUS, LPS_API_ConvertEvent, (LOCATOR *from_loc, LOCATOR *to_loc, XULONG booking_type, LOCATOR *xtv_locator), ());
    MOCK_METHOD(BOOLEAN, LPS_API_IsCatchUpAvailable, (LOCATOR *evt_loc), ());
    MOCK_METHOD(BOOLEAN, LPS_API_IsPlayingRemotely, (LOCATOR *xtv_loc), ());
    MOCK_METHOD(BOOLEAN, LPS_API_IsRestartable, (LOCATOR *evt_loc), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetHistoryInfo, (USHORT slot_number, UBYTE *title, UBYTE *price), ());
    MOCK_METHOD(void, LPS_API_ResetAllBookedProgram, (), ());
    MOCK_METHOD(void, LPS_API_ResetAllBookedProgramHistory, (), ());
    MOCK_METHOD(UBYTE, LPS_API_GetCurrentXTVEventContentType, (LOCATOR *xtv_locator), ());
#ifdef FEATURE_MR_DVR_SERVER
    MOCK_METHOD(XSTATUS, LPS_API_UpdateRemoteSessionCount, (XUCHAR *file_name, XLONG update_count), ());
#endif
    MOCK_METHOD(XSTATUS, LPS_API_GetXtvLocatorFromDvbLocator, (LOCATOR *dvb_evt_locator, ULONG xtv_filter_type, LOCATOR *xtv_event_locator), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetEventIdFromProgId, (XPROGRAM_ID xtv_prog_id, USHORT *event_id), ());
    MOCK_METHOD(XBOOL, LPS_API_IsEventLocked, (LOCATOR *xtv_event_locator), ());
    MOCK_METHOD(STATUS, LPS_API_RecoverNvramCardSlotPPVData, (), ());
    MOCK_METHOD(STATUS, LPS_API_RecoverNvramBookedProgramHistory, (), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventReviewBufferBookingInfo, (LOCATOR *event_locator, XULONG *rb_bevent_booking_info), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgCreateReminderListToNotify, (), ());
    MOCK_METHOD(BOOLEAN, LPS_API_XCtlgGetServiceLocatorFromXtvLocator, (LOCATOR *xtv_locator, LOCATOR *serv_locator), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgUpdateXtvEventFullyViewedStatus, (XPROGRAM_ID prog_id, BOOLEAN fully_viewed_status), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgGetXTVEventStartTime, (LOCATOR *xtv_locator, XULONG *evt_start_time), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgSetFECMPushExpiryDate, (LOCATOR *prog_handle_loc, ULONG expiration_date), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgSetXTVEventExpiryDate, (LOCATOR *prog_handle_loc, ULONG expiration_date), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgSetXTVEventExpiryDateForRB, (LOCATOR *prog_handle_loc, ULONG expiration_date), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgSetXTVEventFinalExpirationDateForRB, (LOCATOR *xtv_locator, ULONG final_expiration_date), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgIsPPVOPPVContent, (XPROGRAM_ID prog_id, XBOOL *is_ppv), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgGetXTVPropPurchasePackets, (XPROGRAM_ID prog_id, XDATA *property_data), ());
    MOCK_METHOD(BOOLEAN, LPS_API_XCtlgIsCurrentlyRecording, (LOCATOR *xtv_loc), ());
    MOCK_METHOD(BOOLEAN, LPS_API_XCtlgIsCurrentlyPTRecordingStopped, (LOCATOR *xtv_loc), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgGetXTVEventRecordStatus, (LOCATOR *xtv_locator, XTV_EVENT_RECORD_STATUS *record_status), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgGetXTVLocatorFromIPLocator, (LOCATOR *ip_locator, LOCATOR *xtv_locator), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgGetXTVLocatorFromFileName, (UBYTE *file_name, USHORT folder_name_length, LOCATOR *xtv_loc), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgGetXTVEventFileName, (LOCATOR *xtv_loc, XUCHAR *file_name, XUSHORT *length), ());
    MOCK_METHOD(XSTATUS, LPS_API_IsPPVContent, (LOCATOR *xtv_loc, XBOOL *is_ppv), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgSetXTVEventPPVType, (LOCATOR *xtv_loactor, PPV_TYPE ppv_type), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgSetXTVEventFinalExpirationDate, (LOCATOR *xtv_locator, ULONG final_expiration_date), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgDeleteAllItemsByFilterData, (XULONG filter_data, XFILTER_FUNC_TYPE catalog_filter, XSORT_FUNC_TYPE catalog_sort), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgGetApproxFreeDiskSize, (XLONG xfilter_type, XBOOL add_deleted, XBOOL remove_booked, XULONG *disk_size), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgGetApproxEstimatedDiskDuration, (XLONG *disk_duration), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgSetXTVEventPlaybackRecommendedStatus, (XPROGRAM_ID prog_id, XBOOL is_playback_recommended), ());
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgGetXTVEventTempProperty, (LOCATOR *xtv_event_loc, XBOOL *is_temp), ());
#ifdef FEATURE_XPUSH
    MOCK_METHOD(XSTATUS, LPS_API_XCtlgGetXTVLocatorByUCrid, (ULONG ucrid_id, LOCATOR *xtv_locator), ());
    MOCK_METHOD(XSTATUS, LPS_API_XpushDeleteXtvEvent, (LOCATOR *xtv_locator), ());
#endif
    MOCK_METHOD(XSTATUS, LPS_API_UnlinkBookingFromSeries, (LOCATOR *xtv_locator), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventRecordStartTimeOffset, (LOCATOR *event_locator, XLONG *record_offset), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventRecordEndTimeOffset, (LOCATOR *event_locator, XLONG *record_offset), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventReviewBufferRecordInfo, (LOCATOR *event_locator, XBOOL *rb_event), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventServiceChannelNumber, (LOCATOR *event_locator, SERVICE_CHANNEL_NUM *channel_number), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventServiceGenreInfo, (LOCATOR *event_locator, DVB_SERVICE_GENRE_INFO *service_genre), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventContentType, (LOCATOR *event_locator, UBYTE *content_type), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventDuration, (LOCATOR *event_locator, XULONG *duration), ());
#ifdef FEATURE_HEP_BILL_ON_VIEW
    MOCK_METHOD(XSTATUS, LPS_API_SetXTVEventPpvAuxilaryInfo, (XCATHANDLE catalog_handle, XPROGHANDLE program_handle, LPS_BOOKING_PURCHASE_INFO *ppv_info), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetXTVEventPpvAuxInfo, (LPS_BOOKING_PURCHASE_INFO *ppv_info), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventPpvAuxInfo, (LPS_BOOKING_PURCHASE_INFO *ppv_info), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventRating, (LOCATOR *event_locator, XUCHAR *rating), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventIsHep, (LOCATOR *event_locator, BOOLEAN *is_hep), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetXTVEventRentalExpiryDate, (LOCATOR *event_locator, XULONG offer_id, XULONG rental_expiry_date), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventReportedViewedProperty, (LOCATOR *event_locator, XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetXTVEventReportedViewedProperty, (LOCATOR *event_locator, XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed), ());
#endif
    MOCK_METHOD(XSTATUS, LPS_API_SetXTVEventFullyViewedStatus, (LOCATOR *xtv_event_loc, XBOOL is_fully_viewed), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetXTVEventViewedStatus, (LOCATOR *xtv_event_loc, XBOOL is_viewed), ());
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    MOCK_METHOD(STATUS, LPS_API_RecoverNvramBookedProgram, (), ());
#endif
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventRMDPropsUpdatedValue, (LOCATOR *event_locator, XULONG *are_rmd_props_updated), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetXTVEventRMDPropsUpdatedValue, (LOCATOR *event_locator, XULONG are_rmd_props_updated), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetEventImageData, (LOCATOR *event_locator, PCDB_RMD_MEDIA_DATA* image_data), ());
#ifdef ENABLE_EMD_SUPPORT
    MOCK_METHOD(XSTATUS, LPS_API_SetEventImageData, (LOCATOR *event_locator, DP_RMD_MEDIA *dp_media), ());
#else
    MOCK_METHOD(XSTATUS, LPS_API_SetEventImageData, (LOCATOR *event_locator, XUCHAR *data_desc, ULONG length), ());
#endif
    MOCK_METHOD(STATUS, LPS_API_SetTertiaryMetadata, (LOCATOR* xtv_event_locator, LPS_DR_TERTIARY_METADATA* tertiary_data), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetSeasonAndEpisodeNumber, (LOCATOR *event_locator, ULONG *season_number, ULONG *episode_number), ());
#endif
#ifdef FEATURE_GROUP_PROP_IN_HDD
    MOCK_METHOD(STATUS, LPS_API_SetGroupInfodata, (LOCATOR* xtv_event_locator, LPS_DR_GROUP_INFO* group_info), ());
    MOCK_METHOD(STATUS, LPS_API_SetParentGroupInfodata, (LOCATOR* xtv_event_locator, LPS_DR_GROUP_INFO* group_info), ());
#endif
#ifdef FEATURE_MULTI_OFFER
    MOCK_METHOD(XSTATUS, LPS_API_GetMultiOfferMetaData, (LOCATOR *event_locator, XDATA *property_data), ());
#endif
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventResolutionType, (LOCATOR* xtv_event_loc, ULONG* event_content_type), ());
#ifdef FEATURE_HDD_EXTENDER_SUPPORT
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventStorageLocation, (LOCATOR event_locator, XTV_EVENT_STORAGE_LOCATION *location), ());
    MOCK_METHOD(BOOLEAN, LPS_API_IsContentAvailable, (LOCATOR *xtv_loc), ());
#endif
   MOCK_METHOD(XSTATUS, LPS_API_GetClientBits, (LOCATOR *xtv_event_loc, CLIENT_BIT_MASK *client_bit_mask), ());
    MOCK_METHOD(XSTATUS, LPS_API_UpdateClientBits, (LOCATOR *event_locator, CLIENT_BIT_MASK client_bit_mask, BOOLEAN set), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVLocatorFromDVBLocatorByRef, (LOCATOR *dvb_event_locator, LOCATOR *xtv_locator), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVLocatorFromDVBLocatorByRefForSFRB, (LOCATOR *dvb_event_locator, LOCATOR *xtv_locator), ());
    MOCK_METHOD(XSTATUS, LPS_API_CancelGroupEvent, (LOCATOR *group_event_loc, XTV_CANCEL_OPTION_INFO *cancel_info), ());
    MOCK_METHOD(BOOLEAN, LPS_API_IsHEVCBookingSupported, (LOCATOR * service_locator), ());
#ifdef FEATURE_PPVR_SUPPORT
    MOCK_METHOD(XSTATUS, LPS_API_DPGetCacheProperty, (ULONG prog_id, ULONG *pvr_prop_list, ULONG *int_result_list, USHORT no_of_properties), ());
    MOCK_METHOD(XSTATUS, LPS_API_DPGetStringProperty, (ULONG prog_id, ULONG pvr_prop_list, UBYTE *str, USHORT *size), ());
    MOCK_METHOD(XSTATUS, LPS_API_DPSetXTVEventEPGProps, (ULONG prog_id), ());
    MOCK_METHOD(XSTATUS, LPS_API_DPSetNumberProperties, (ULONG prog_id, ULONG *pvr_prop_list, ULONG *int_result_list, USHORT no_of_properties), ());
#endif
    MOCK_METHOD(XSTATUS, LPS_API_UpdateEventContentType, (LOCATOR *event_locator, UBYTE content_type), ());
    MOCK_METHOD(XSTATUS, LPS_API_UpdateEventOfferType, (LOCATOR *event_locator, UBYTE offer_type), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventEncryptionInfo, (LOCATOR *xtv_event_loc, ULONG *encrytion_type), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventPrice, (LOCATOR *xtv_event_loc, UBYTE *price, USHORT *length), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetXTVEventPrice, (LOCATOR *xtv_event_loc, XSTRING price), ());
#ifdef FEATURE_ENABLE_HEP_SUPPORT
    MOCK_METHOD(XSTATUS, LPS_API_GetESTEventFlag, (LOCATOR *xtv_event_loc, XBOOL *is_ESTEvent), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetESTEventFlag, (LOCATOR* xtv_event_locator, XBOOL estEvent), ());
    MOCK_METHOD(XSTATUS, LPS_API_GetOfferID, (LOCATOR *xtv_event_loc, ULONG *offer_id), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetOfferID, (LOCATOR *xtv_event_loc, ULONG offer_id), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetFecm, (LOCATOR* xtv_event_locator, UBYTE * fecm, USHORT fecm_len), ());
#endif
    MOCK_METHOD(XSTATUS, LPS_API_GetXTVEventStartTimeInfo, (LOCATOR *event_locator, ULONG *event_start_time), ());
    MOCK_METHOD(XSTATUS, LPS_API_SeriesBookingForBookedEpisode, (XTV_BOOKABLE_EVENT *bookable_event), ());
    MOCK_METHOD(XSTATUS, LPS_API_ResumeRecording, (LOCATOR *xtv_event_locator), ());

    /* Mocks for src/include/lps_book.h file*/
    MOCK_METHOD(XSTATUS, LPS_API_GetNumOfContentOffsets, (LOCATOR *event_locator, USHORT *num_of_offsets), ());
    MOCK_METHOD(XSTATUS, LPS_API_SetContentOffsetInfo, (LOCATOR *event_locator, CONTENT_OFFSET_INFO_LIST *offset_info_list), ());

    /* Mocks for Reminder Event Management */
    MOCK_METHOD(void, UpdateNextReminderEvent, (), ());

};
#endif /* LPS_API_COMMON_MOCK_HEADER */

