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
 * @brief This file contains the Mock Class and Test class for GTest L2 Test cases
    for LPS APIs. it uses Unique class object to handle C to CPP call transition.
 */

#include "lpsapi_CommonMock.h"


extern "C"
{
/* Mocks for lpsapi_series.h file*/
XSTATUS LPS_API_XSeriesBookSeries(_in_ LOCATOR *xtv_event_locator, _out_ XSIGNUP_ID *signup_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSeriesBookSeries(xtv_event_locator, signup_id));
}

XSTATUS LPS_API_XSeriesDeleteSeries(_in_ XSIGNUP_ID signup_id, _in_ XTV_EVENT_CANCEL_OPTION cancel_option)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSeriesDeleteSeries(signup_id, cancel_option));
}

XSTATUS LPS_API_XSeriesMergeEventToSignup(_in_ LOCATOR *xtv_evt_locator, _in_out_ XSIGNUP_ID *signup_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSeriesMergeEventToSignup(xtv_evt_locator, signup_id));
}

XSTATUS LPS_API_XSeriesDeleteSeriesEx(_in_ LOCATOR *group_locator, _in_ XTV_CANCEL_OPTION_INFO *cancel_option_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSeriesDeleteSeriesEx(group_locator, cancel_option_info));
}


/* Mocks for lpsapi_rcm.h file*/
XSTATUS LPS_API_XRCMGetConflictXtvEventList(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle, _in_ XULONG app_query_type, _out_ XTV_EVENT_LIST *conflict_list)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XRCMGetConflictXtvEventList(conflict_handle, session_handle, app_query_type, conflict_list));
}

XSTATUS LPS_API_XRCMGetConflictHandle(_in_ LOCATOR *locator, _in_ XRCM_CONFLICT_TYPE conflict_type, _in_ XQUOTA_ID partition_type, _out_ XRCM_CONFLICT_HANDLE *conflict_handle, _out_ XBOOL *is_conflict_exists)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XRCMGetConflictHandle(locator, conflict_type, partition_type, conflict_handle, is_conflict_exists));
}

XSTATUS LPS_API_XRCMCheckConflict(_in_ LOCATOR *locator, _in_ LONG app_conf_type_mask, _out_ ULONG *conflict_type_mask)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XRCMCheckConflict(locator, app_conf_type_mask, conflict_type_mask));
}

XSTATUS LPS_API_XRCMIsResolved(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _out_ XBOOL *is_resolved)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XRCMIsResolved(conflict_handle, is_resolved));
}

XSTATUS LPS_API_XRCMCheckTunerImmediateConflict(_in_ XLOCATOR *src_locator, _in_ XLOCATOR *destination_locator, _out_ XRCM_CONFLICT_HANDLE *conflict_handle, _out_ XBOOL *conflict_exists)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XRCMCheckTunerImmediateConflict(src_locator, destination_locator, conflict_handle, conflict_exists));
}

void LPS_API_XRCMClearConflictInfo(_in_ XULONG conflict_handle, _in_ LONG app_conf_type)
{
    GetInstance<LPS_API_CommonMock>().LPS_API_XRCMClearConflictInfo(conflict_handle, app_conf_type);
}

void LPS_API_XRCMSetConflictLiveInfo(_in_ LOCATOR *service_locator, _in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ CONTEXT_ID context_id)
{
    GetInstance<LPS_API_CommonMock>().LPS_API_XRCMSetConflictLiveInfo(service_locator, conflict_handle, context_id);
}

XSTATUS LPS_API_XRCMGetConflictLiveLocator(_out_ LOCATOR *service_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XRCMGetConflictLiveLocator(service_locator));
}

XSTATUS LPS_API_XRCMGetConflictLiveLocatorEx(_out_ LOCATOR *service_locator, _out_ USHORT *number_of_conflict_live_locators)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XRCMGetConflictLiveLocatorEx(service_locator, number_of_conflict_live_locators));
}

XSTATUS LPS_API_XRCMReleaseConflict(_in_ XRCM_CONFLICT_HANDLE conflict_handle)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XRCMReleaseConflict(conflict_handle));
}

XSTATUS LPS_API_XRCMOpenConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _out_ XRCM_SESSION_HANDLE *session_handle)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XRCMOpenConflictSession(conflict_handle, session_handle));
}

XSTATUS LPS_API_XRCMCloseConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XRCMCloseConflictSession(conflict_handle, session_handle));
}

XSTATUS LPS_API_XRCMTestResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle, _out_ XBOOL *is_resolved)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XRCMTestResolution(conflict_handle, session_handle, is_resolved));
}

XSTATUS LPS_API_XRCMResetResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XRCMResetResolution(conflict_handle, session_handle));
}

XSTATUS LPS_API_XRCMResetJobInResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle, _in_ LOCATOR *xtv_event_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XRCMResetJobInResolution(conflict_handle, session_handle, xtv_event_locator));
}

XSTATUS LPS_API_XRCMCommitResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle, _in_ XBOOL conflict_resolved, _out_ XBOOL *is_resolved)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XRCMCommitResolution(conflict_handle, session_handle, conflict_resolved, is_resolved));
}

XSTATUS LPS_API_XRCMAddItemToResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle, _in_ LOCATOR *xtv_event_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XRCMAddItemToResolution(conflict_handle, session_handle, xtv_event_locator));
}

/* Mocks for lpsapi_common.h file*/
STATUS LPS_API_SetConfigParams(LPS_CONFIG_PARAMS lps_config_param, void *value)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetConfigParams(lps_config_param, value));
}

/* Mocks for lpsapi_util.h file*/
#ifdef ENABLE_LP64_SUPPORT
XSTATUS LPS_API_UTIL_GetXtvProgIdFromCU(_in_ UBYTE * content_identifier, _out_ ULONG *prog_id, _in_ ULONG buffer_length)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_GetXtvProgIdFromCU(content_identifier, prog_id, buffer_length));
}
#endif

STATUS LPS_API_SecondHandler(void)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SecondHandler());
}

STATUS LPS_API_UTIL_GetContentIdentifierFromLocator(_in_ LOCATOR* loc, _out_ UBYTE* content_identifier)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_GetContentIdentifierFromLocator(loc, content_identifier));
}

STATUS LPS_API_UTIL_GetContentIdentifierFromProgramId(_in_ ULONG xtv_program_id, _out_ UBYTE *content_identifier)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_GetContentIdentifierFromProgramId(xtv_program_id, content_identifier));
}

STATUS LPS_API_UTIL_GetLocatorFromCU(_in_ UBYTE* content_identifier, _out_ LOCATOR* loc)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_GetLocatorFromCU(content_identifier, loc));
}

STATUS LPS_API_UTIL_GetLocatorTypeFromCU(_in_ UBYTE* content_identifier, _out_ LOCATOR_TYPE *loc_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_GetLocatorTypeFromCU(content_identifier, loc_type));
}

STATUS LPS_API_UTIL_GetOriginTypeFromCU(_in_ UBYTE* content_identifier, _out_ CONTENT_ORIGIN_TYPE *origin_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_GetOriginTypeFromCU(content_identifier, origin_type));
}

STATUS LPS_API_UTIL_GetContentReference(_in_ LOCATOR* locator, _out_ UBYTE* content_ref, _in_ ULONG buffer_length)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_GetContentReference(locator, content_ref, buffer_length));
}

void LPS_API_UTIL_ChangeEndianLong(_in_out_ ULONG * data, _in_ UBYTE num_bytes)
{
    GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_ChangeEndianLong(data, num_bytes);
}

void LPS_API_UTIL_ChangeEndianShort(_in_out_ USHORT * data)
{
    GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_ChangeEndianShort(data);
}

void LPS_API_UTIL_YMDToModJulienDate(_out_ USHORT * local_mjd, _in_ USHORT year, _in_ UBYTE month, _in_ UBYTE day)
{
    GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_YMDToModJulienDate(local_mjd, year, month, day);
}

ULONG LPS_API_UTIL_ConvertBCDtoDecimal(ULONG bcd_value)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_ConvertBCDtoDecimal(bcd_value));
}

XSTATUS LPS_API_UTIL_GetSeriesIdFromCU(_in_ UBYTE* content_identifier, _out_ ULONG *series_id, _in_ ULONG buffer_length)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_GetSeriesIdFromCU(content_identifier, series_id, buffer_length));
}

XSTATUS LPS_API_UTIL_GetSignupIdFromCU(_in_ UBYTE * content_identifier, _out_ ULONG *signup_id, _in_ ULONG buffer_length)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_GetSignupIdFromCU(content_identifier, signup_id, buffer_length));
}

XSTATUS LPS_API_UTIL_GetGroupFromCU(_in_ UBYTE* content_identifier, _out_ UBYTE* grp_id, _in_ ULONG buffer_length)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_GetGroupFromCU(content_identifier, grp_id, buffer_length));
}

XULONG LPS_API_UTIL_GetXTVEventBookingTypeFromParams(_in_ XULONG xbooking_type, _in_ XBOOL is_remind, _in_ XBOOL is_record, _in_ XBOOL is_manual, _in_ XBOOL is_download, _in_ XBOOL is_auto_tune)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_GetXTVEventBookingTypeFromParams(xbooking_type, is_remind, is_record, is_manual, is_download, is_auto_tune));
}

STATUS LPS_API_UTIL_GetContentInstanceReference(_in_ LOCATOR* locator, _in_ CU_GET_CONTENT_REF_TYPE content_ref_type, _in_ ULONG buffer_length, _out_ UBYTE* content_ref)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UTIL_GetContentInstanceReference(locator, content_ref_type, buffer_length, content_ref));
}

/* Mocks for lpsapi_remotebook.h file*/
STATUS LPS_API_REMOTEBOOK_ProcessRemoteBooking(_in_ UBYTE *payload)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_REMOTEBOOK_ProcessRemoteBooking(payload));
}

STATUS LPS_API_REMOTEBOOK_InitCmdId(void)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_REMOTEBOOK_InitCmdId());
}

void LPS_API_REMOTEBOOK_ResetCmdIdToDefault(void)
{
    GetInstance<LPS_API_CommonMock>().LPS_API_REMOTEBOOK_ResetCmdIdToDefault();
}

STATUS LPS_API_REMOTEBOOK_UpdateRemoteBookConfigCache(_in_ REMOTE_BOOKING_MESSAGE *remote_book_msg)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_REMOTEBOOK_UpdateRemoteBookConfigCache(remote_book_msg));
}

STATUS LPS_API_REMOTEBOOK_BookEvent(_in_ REMOTE_BOOKING_MESSAGE *rem_book_msg)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_REMOTEBOOK_BookEvent(rem_book_msg));
}

STATUS LPS_API_REMOTEBOOK_ParsePayload(_in_ UBYTE *payload, _out_ REMOTE_BOOKING_MESSAGE *remote_book_msg, _out_ BOOLEAN *duplicate)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_REMOTEBOOK_ParsePayload(payload, remote_book_msg, duplicate));
}

/* Mocks for lpsapi_xclient.h file*/
XSTATUS LPS_API_RegisterWithXCLIENT(_in_ LPS_XCLIENT_PARAMS *register_params, _out_ XCLIENT_ID *xtv_client_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_RegisterWithXCLIENT(register_params, xtv_client_id));
}

XSTATUS LPS_API_UnregisterWithXCLIENT(_in_ XCLIENT_ID xtv_client_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UnregisterWithXCLIENT(xtv_client_id));
}

/* Mocks for lpsapi_manrec.h file*/
XSTATUS LPS_API_ManrecBookOnceManualRecord(_in_ XTV_BOOKABLE_EVENT *bookable_info, _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option, _out_ LOCATOR *xtv_event_loc, _out_ XTV_BOOKING_STATUS *booking_state)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_ManrecBookOnceManualRecord(bookable_info, xtv_booking_option, xtv_event_loc, booking_state));
}

XSTATUS LPS_API_ManrecBookRecurranceManualRecord(_in_ LOCATOR *service_locator, _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option, _out_ XTV_BOOKING_STATUS *booking_state, _out_ XTV_COLLECTION_INFO *xtv_collection_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_ManrecBookRecurranceManualRecord(service_locator, xtv_booking_option, booking_state, xtv_collection_info));
}

XSTATUS LPS_API_ManrecGetManualRecordFrequency(_in_ UBYTE *crid, _out_ XULONG *manual_record_frequency)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_ManrecGetManualRecordFrequency(crid, manual_record_frequency));
}

/* Mocks for lpsapi_signup.h file*/
XSTATUS LPS_API_XSignupCreateSignupProperties(_in_ LOCATOR *locator, _out_ XTV_SIGNUP_PROP *signup_prop)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupCreateSignupProperties(locator, signup_prop));
}

XSTATUS LPS_API_XSignupCreateSignupIdListCache(_in_ XTV_COLLECTION_FILTER *collection_filter, _in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter, _in_out_ XTV_SIGNUP_LIST_CACHE *signup_list_cache, _out_ ULONG *num_of_signup)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupCreateSignupIdListCache(collection_filter, xtv_collection_event_filter, signup_list_cache, num_of_signup));
}

XSTATUS LPS_API_XSignupSetPropNumber(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_type, _in_ XTV_COLLECTION_PROP_MASK prop_mask, _in_ ULONG val)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupSetPropNumber(signup_id, collection_type, prop_mask, val));
}

XSTATUS LPS_API_GetGroupLockStatus(_in_ LOCATOR *group_locator, _in_ XULONG pref_type, _out_ BOOLEAN *is_locked)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetGroupLockStatus(group_locator, pref_type, is_locked));
}

XSTATUS LPS_API_XSignupGetPropNumber(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_type, _in_ XTV_COLLECTION_PROP_MASK prop_mask, _out_ ULONG *val)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupGetPropNumber(signup_id, collection_type, prop_mask, val));
}

XSTATUS LPS_API_XSignupGetBooleanProperty(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_type, _in_ XTV_COLLECTION_PROP_MASK prop_mask, _out_ XBOOL *val)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupGetBooleanProperty(signup_id, collection_type, prop_mask, val));
}

XSTATUS LPS_API_XSignupSetDiskStoreType(_in_ LOCATOR *locator, _in_ XULONG pref_type, _in_ DISK_STORE_OPTION *disk_store_option)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupSetDiskStoreType(locator, pref_type, disk_store_option));
}

XSTATUS LPS_API_XSignupGetSignupIdFromXtvLocator(_in_ LOCATOR *xtv_event_locator, _out_ XSIGNUP_ID *signup_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupGetSignupIdFromXtvLocator(xtv_event_locator, signup_id));
}

XSTATUS LPS_API_XSignupProcessSignupAction(_in_ XTV_SIGNUP_PROP *signup_prop, _in_ XSIGNUP_HANDLE signup_handle)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupProcessSignupAction(signup_prop, signup_handle));
}

XSTATUS LPS_API_XSignupGetNumOfSignups(_in_ XTV_COLLECTION_TYPE coll_type, _out_ XULONG *total_booked_active_signups)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupGetNumOfSignups(coll_type, total_booked_active_signups));
}

XSTATUS LPS_API_XSignupValidate(_in_ XTV_SIGNUP_PROP *signup_prop, _out_ XSIGNUP_HANDLE *signup_handle)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupValidate(signup_prop, signup_handle));
}

XSTATUS LPS_API_XSignupDelete(_in_ XTV_COLLECTION_TYPE collection_type, _in_ ULONG group_id, _in_ XTV_EVENT_CANCEL_OPTION cancel_option, _out_ XSIGNUP_ID *removed_signup_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupDelete(collection_type, group_id, cancel_option, removed_signup_id));
}

XSTATUS LPS_API_XSignupDeleteAll(_in_ XTV_COLLECTION_TYPE collection_type, _in_ XTV_EVENT_CANCEL_OPTION cancel_option, _out_ XSIGNUP_ID *signup_id_list, _in_out_ XULONG *num_of_signups)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupDeleteAll(collection_type, cancel_option, signup_id_list, num_of_signups));
}

XSTATUS LPS_API_XSignupCheckGroupNameSignalingUsed(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_tpe, _out_ XBOOL *is_used)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupCheckGroupNameSignalingUsed(signup_id, collection_tpe, is_used));
}

XSTATUS LPS_API_XSignupGetGroupName(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_tpe, _out_ XSTRING series_name)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupGetGroupName(signup_id, collection_tpe, series_name));
}

XSTATUS LPS_API_XSignupGetGroupNamefromEventName(_in_ XSTRING event_name, _in_ XBOOL copy_default_group_name, _out_ XSTRING series_name)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupGetGroupNamefromEventName(event_name, copy_default_group_name, series_name));
}

XSTATUS LPS_API_XSignupSetGroupName(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_tpe, _in_ XSTRING series_name)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupSetGroupName(signup_id, collection_tpe, series_name));
}

XSTATUS LPS_API_XSignupGetManualRecordFrequency(_in_ XSIGNUP_ID signup_id, _out_ XULONG* manual_record_frequency)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupGetManualRecordFrequency(signup_id, manual_record_frequency));
}

XSTATUS LPS_API_XSignupGetManualRecordServiceLocator(_in_ XSIGNUP_ID signup_id, _out_ LOCATOR* srv_loc)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupGetManualRecordServiceLocator(signup_id, srv_loc));
}

BOOLEAN LPS_API_XSignupIsEventPartOfCollection(_in_ LOCATOR *event_loc, _in_out_ XTV_COLLECTION_INFO *xtv_collection_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupIsEventPartOfCollection(event_loc, xtv_collection_info));
}

XSTATUS LPS_API_XSignupGetCollectionInfo(_in_out_ XTV_COLLECTION_INFO *collection_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupGetCollectionInfo(collection_info));
}

STATUS LPS_API_XSignupGetGroupIdFromSignupId(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_type, _out_ ULONG* group_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupGetGroupIdFromSignupId(signup_id, collection_type, group_id));
}

XSTATUS LPS_API_XSignupGetCollectionInfoSecondaryProperties(_in_out_ XTV_COLLECTION_INFO *collection_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupGetCollectionInfoSecondaryProperties(collection_info));
}

XBOOL LPS_API_XSignupIsSignupFound(_in_ XSIGNUP_ID signup_id, _out_ XTV_COLLECTION_TYPE *collection_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupIsSignupFound(signup_id, collection_type));
}

XSTATUS LPS_API_XSignupExtractGroupNameFromUTF8EncodedString(_in_ XUCHAR* event_name_string, _out_ XUCHAR* group_name, _out_ BOOLEAN* is_group_name_signaled)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupExtractGroupNameFromUTF8EncodedString(event_name_string, group_name, is_group_name_signaled));
}

XSTATUS LPS_API_XSignupExtractChapterNumberFromUTF8EncodedString(_in_ XUCHAR* event_name_string, _out_ XUCHAR* chapter_number)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupExtractChapterNumberFromUTF8EncodedString(event_name_string, chapter_number));
}

XSTATUS LPS_API_XSignupExtractEpisodeNameFromUTF8EncodedString(_in_ XUCHAR* event_name_string, _out_ XUCHAR* episode_name)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupExtractEpisodeNameFromUTF8EncodedString(event_name_string, episode_name));
}

XSTATUS LPS_API_XSignupGetSignupHandleFromXtvLocator(_in_ LOCATOR *xtv_event_locator, _in_out_ XTV_COLLECTION_TYPE *collection_type, _out_ XSIGNUP_HANDLE *signup_handle)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupGetSignupHandleFromXtvLocator(xtv_event_locator, collection_type, signup_handle));
}

#ifdef FEATURE_SYNC_AND_GO
XSTATUS LPS_API_XSignupAddTranscode(_in_ XSIGNUP_ID signup_id, _in_ XULONG* transcode_profileIDs, _in_ XUSHORT no_of_profiles, _in_ XTV_COLLECTION_TYPE collection_type, _in_ E_XSIGNUP_ADD_ACTION action)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupAddTranscode(signup_id, transcode_profileIDs, no_of_profiles, collection_type, action));
}

XSTATUS LPS_API_XSignupDeleteTranscode(_in_ XSIGNUP_ID signup_id, _in_ XULONG* transcode_profileIDs, _in_ XUSHORT no_of_profiles, _in_ XTV_COLLECTION_TYPE collection_type, _in_ XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupDeleteTranscode(signup_id, transcode_profileIDs, no_of_profiles, collection_type, cancel_option));
}

XSTATUS LPS_API_XSignupGetTranscodeProfiles(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_type, _out_ XULONG* transcode_profileIDs, _out_ XUSHORT* no_of_profiles)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSignupGetTranscodeProfiles(signup_id, collection_type, transcode_profileIDs, no_of_profiles));
}
#endif

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
XSTATUS LPS_API_GetSeriesTranscodeSignupId(_in_ XULONG transcode_id, _out_ XSIGNUP_ID *trans_signup_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetSeriesTranscodeSignupId(transcode_id, trans_signup_id));
}
#endif

/* Mocks for lpsapi_init.h file*/
STATUS LPS_API_Init(void)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_Init());
}

XSTATUS LPS_API_InitializeBooking(LPS_SYSTEM_MODE sysmode_to_init)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_InitializeBooking(sysmode_to_init));
}

#ifdef FEATURE_XTV_TWO_STEP_INIT
XSTATUS LPS_API_UninitializeBooking(LPS_SYSTEM_MODE sysmode_to_uninit)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UninitializeBooking(sysmode_to_uninit));
}
#endif /*FEATURE_XTV_TWO_STEP_INIT*/

XSTATUS LPS_API_GetXTVClientID(_out_ XCLIENT_ID *lps_xtv_client_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVClientID(lps_xtv_client_id));
}

/* Mocks for lpsapi_xsetup.h file*/
XSTATUS LPS_API_XSETUPSetReminderNotificationTime(_in_ XUSHORT duration)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XSETUPSetReminderNotificationTime(duration));
}

XSTATUS LPS_API_SetNumberOfAllowedBookings(_in_ USHORT num_of_bookings)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetNumberOfAllowedBookings(num_of_bookings));
}

XSTATUS LPS_API_XTVShutDown(void)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XTVShutDown());
}

XSTATUS LPS_API_GetFatalErrorStatus(_in_out_ XDATA* pFatal_error_status)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetFatalErrorStatus(pFatal_error_status));
}

/* Mocks for lpsapi_list.h file*/
XSTATUS LPS_API_GetEventList(_in_ XTV_EVENT_FILTER *xtv_evt_filter, _in_out_ XTV_EVENT_LIST *xtv_evt_list)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetEventList(xtv_evt_filter, xtv_evt_list));
}

STATUS LPS_API_GetCurrentXTVEventInfo(_in_ LOCATOR *xtv_event_loc, _out_ BOOLEAN *event_scheduled, 
    _out_ ULONG *duration_to_start, _out_ ULONG *event_duration)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetCurrentXTVEventInfo(xtv_event_loc, event_scheduled, 
                                                                           duration_to_start, event_duration));
}

XSTATUS LPS_API_GetContentOffsetInfo(_in_ LOCATOR *event_locator, _out_ CONTENT_OFFSET_INFO_LIST *offset_info_list)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetContentOffsetInfo(event_locator, offset_info_list));
}

STATUS LPS_API_GetNextXTVEventInfo(_in_ XTV_EVENT_FILTER *xtv_filter, _out_ BOOLEAN *event_scheduled, 
    _out_ ULONG *duration_to_start)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetNextXTVEventInfo(xtv_filter, event_scheduled, duration_to_start));
}

XSTATUS LPS_API_TotalBookedXTVEventInfo(_out_ XULONG *total_booked_event)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_TotalBookedXTVEventInfo(total_booked_event));
}

XSTATUS LPS_API_createHistoryInfoList(_in_ HISTORY_INFO_FILTER *history_info_list_filter, 
    _in_out_ PPV_HISTORY_INFO_LIST *ppv_history_info_list)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_createHistoryInfoList(history_info_list_filter, ppv_history_info_list));
}

XSTATUS LPS_API_IsValidXTVProgramID(_in_ ULONG xtv_program_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_IsValidXTVProgramID(xtv_program_id));
}

STATUS LPS_API_SetExPurchaseData(_in_ USHORT slot_number, _in_ USHORT ex_ppv_data_len, _in_ UBYTE *ex_ppv_data)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetExPurchaseData(slot_number, ex_ppv_data_len, ex_ppv_data));
}

#ifdef FEATURE_BOOKMARKS
XSTATUS LPS_API_CreateBookmarkList(_in_ LOCATOR *xtv_event_loc, _in_out_ ULONG *bookmark_list, 
    _in_out_ USHORT *bookmark_list_size)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_CreateBookmarkList(xtv_event_loc, bookmark_list, bookmark_list_size));
}
#endif

XSTATUS LPS_API_GetActualEventListSize(_in_ XTV_EVENT_FILTER *xtv_evt_filter, _out_ XULONG *event_list_size)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetActualEventListSize(xtv_evt_filter, event_list_size));
}

/* Mocks for lpsapi_event.h file*/
void LPS_API_RegisterXTVEventNotificationClBk(_in_ LPS_XTVNotificationFun clbkFunc)
{
    GetInstance<LPS_API_CommonMock>().LPS_API_RegisterXTVEventNotificationClBk(clbkFunc);
}

void LPS_API_RegisterLPSEventNotificationClBk(_in_ LPS_CLIENT_ID lps_client_id, _in_ ULONG event_mask, _in_ LPS_NotifyLPSEventFun clbkFunc)
{
    GetInstance<LPS_API_CommonMock>().LPS_API_RegisterLPSEventNotificationClBk(lps_client_id, event_mask, clbkFunc);
}

STATUS LPS_API_AddClient(_in_ UBYTE *client_name, _out_ LPS_CLIENT_ID *lps_client_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_AddClient(client_name, lps_client_id));
}

STATUS LPS_API_RemoveClient(_in_ LPS_CLIENT_ID lps_client_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_RemoveClient(lps_client_id));
}

STATUS LPS_API_MonitorReminderNotification(_in_ BOOLEAN start_monitor)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_MonitorReminderNotification(start_monitor));
}

#ifdef FEATURE_PPVR_SUPPORT
void PVRDBPNotificationClBk(DBC_CLIENT_HANDLE client_handle, uint32_t event, void* payload)
{
    GetInstance<LPS_API_CommonMock>().PVRDBPNotificationClBk(client_handle, event, payload);
}
#endif /* FEATURE_PPVR_SUPPORT */

/* Mocks for lpsapi_book.h file*/
XSTATUS LPS_API_BookEvent(XTV_BOOKABLE_EVENT *xtv_bookable_event, XTV_EVENT_BOOKING_OPTION *xtv_booking_option, LOCATOR *xtv_booked_event_loc, XTV_BOOKING_STATUS *booking_state, XTV_BOOKING_TYPE *old_booking_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_BookEvent(xtv_bookable_event, xtv_booking_option, xtv_booked_event_loc, booking_state, old_booking_type));
}

XSTATUS LPS_API_BookIPEvent(IP_EVENT *bookable_event, XTV_EVENT_BOOKING_OPTION *booking_option, LOCATOR *booked_xtv_event_loc, XTV_BOOKING_STATUS* booking_state)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_BookIPEvent(bookable_event, booking_option, booked_xtv_event_loc, booking_state));
}

#ifdef FEATURE_SYNC_AND_GO
XSTATUS LPS_API_BookTranscodeEvent(LOCATOR *xtv_event_src_loc, XULONG transcode_profile_id, LOCATOR *xtv_transcode_event_loc)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_BookTranscodeEvent(xtv_event_src_loc, transcode_profile_id, xtv_transcode_event_loc));
}

XSTATUS LPS_API_BookTranscodeEx(LPS_TRANSCODE_BOOKING_OPTIONS *booking_options, ULONG *xtv_transcode_event)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_BookTranscodeEx(booking_options, xtv_transcode_event));
}

XSTATUS LPS_API_DeleteTranscodeEvent(LOCATOR *event_locator, XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option, ULONG transcode_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_DeleteTranscodeEvent(event_locator, cancel_option, transcode_id));
}

XSTATUS LPS_API_GetSideloadState(LOCATOR *event_locator, UBYTE type, USHORT *sideload_state)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetSideloadState(event_locator, type, sideload_state));
}

XSTATUS LPS_API_GetTranscodedLocators(LOCATOR *source_event_locator, USHORT *no_of_locators, LOCATOR *transcoded_event_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetTranscodedLocators(source_event_locator, no_of_locators, transcoded_event_locator));
}

XSTATUS LPS_API_GetTranscodeEventProperty(LOCATOR *event_locator, LPS_TRANSCODE_EVENT_PROPERTY *transcode_property)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetTranscodeEventProperty(event_locator, transcode_property));
}

XSTATUS LPS_API_GetXTVEventTranscodeBookingStatus(LOCATOR* xtv_event_loc, XTRANSCODE_BOOKING_STATUS* transcode_booking_status)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventTranscodeBookingStatus(xtv_event_loc, transcode_booking_status));
}
#endif

XSTATUS LPS_API_BookReviewBufferEvent(LOCATOR *rb_event_loc, DVB_SERVICE_INFO *service_info, LOCATOR *xtv_booked_event_loc, XTV_BOOKING_STATUS *booking_state)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_BookReviewBufferEvent(rb_event_loc, service_info, xtv_booked_event_loc, booking_state));
}

XSTATUS LPS_API_CommitBookedEvent(XTV_BOOKING_TYPE xtv_booking_type, XTV_BOOKING_STATUS xtv_booking_strategy, LOCATOR *booked_xtv_event_loc, XTV_EVENT_BOOKING_COMMIT_OPTION booking_commit_option, XBOOL *is_commit_done, XTV_BOOKING_TYPE original_booking_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_CommitBookedEvent(xtv_booking_type, xtv_booking_strategy, booked_xtv_event_loc, booking_commit_option, is_commit_done, original_booking_type));
}

XSTATUS LPS_API_CancelXTVEvent(LOCATOR *xtv_event_loc, XTV_EVENT_CANCEL_OPTION xtv_event_cancel_option)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_CancelXTVEvent(xtv_event_loc, xtv_event_cancel_option));
}

XSTATUS LPS_API_GetXTVEventName(LOCATOR *xtv_evt_loc, XBOOL is_parsing_required, UBYTE *evt_name, USHORT *size)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventName(xtv_evt_loc, is_parsing_required, evt_name, size));
}

XSTATUS LPS_API_GetParsedXTVEventName(UBYTE *evt_name, UBYTE *parsed_event_name)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetParsedXTVEventName(evt_name, parsed_event_name));
}

XSTATUS LPS_API_GetXTVEventChapterNumber(LOCATOR *xtv_evt_loc, UBYTE *chapter_number, USHORT *size)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventChapterNumber(xtv_evt_loc, chapter_number, size));
}

XSTATUS LPS_API_GetXTVEventDescription(LOCATOR *xtv_evt_loc, UBYTE *evt_desc, USHORT *size)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventDescription(xtv_evt_loc, evt_desc, size));
}

XSTATUS LPS_API_GetXTVEventSchedulerEventInfo(LOCATOR *event_locator, LPS_BOOKABLE_EVENT_INFO *evt_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventSchedulerEventInfo(event_locator, evt_info));
}

XSTATUS LPS_API_GetXTVEventSchedulerEventLocator(LOCATOR *event_locator, LOCATOR *scheduler_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventSchedulerEventLocator(event_locator, scheduler_locator));
}

XSTATUS LPS_API_GetXTVEventServiceName(LOCATOR *event_locator, UBYTE *evt_service_name, USHORT *size)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventServiceName(event_locator, evt_service_name, size));
}

XSTATUS LPS_API_GetXTVEventRecordTimeInfo(LOCATOR *event_locator, XTV_EVENT_RECORD_TIME_INFO *record_time_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventRecordTimeInfo(event_locator, record_time_info));
}

XSTATUS LPS_API_GetXTVEventBookingInfo(LOCATOR *event_locator, XTV_EVENT_BOOKING_OPTION *booking_option_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventBookingInfo(event_locator, booking_option_info));
}

XSTATUS LPS_API_GetXTVDownloadedEventDiskSize(XULONG *total_downloaded_disk_size)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVDownloadedEventDiskSize(total_downloaded_disk_size));
}

XSTATUS LPS_API_GetXTVEventDiskInfo(LOCATOR *event_locator, XTV_EVENT_DISK_INFO *disk_size_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventDiskInfo(event_locator, disk_size_info));
}

XSTATUS LPS_API_SetXTVEventDiskInfo(LOCATOR *event_locator, XTV_EVENT_DISK_INFO *disk_info, XTV_DISK_RECORD_INFO disk_record_info_code)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetXTVEventDiskInfo(event_locator, disk_info, disk_record_info_code));
}

XSTATUS LPS_API_SetXTVEventCopyInfo(LOCATOR *event_locator, XBOOL copy_property)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetXTVEventCopyInfo(event_locator, copy_property));
}

XSTATUS LPS_API_GetPlaybackStatus(LOCATOR *event_locator, BOOLEAN *playback_status)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetPlaybackStatus(event_locator, playback_status));
}

XSTATUS LPS_API_SetXTVLastPlaybackPosition(LOCATOR *event_locator, XULONG last_playback_position)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetXTVLastPlaybackPosition(event_locator, last_playback_position));
}

XSTATUS LPS_API_GetXTVEventStatusInfo(LOCATOR *xtv_evt_loc, XTV_EVENT_STATUS_INFO *event_status_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventStatusInfo(xtv_evt_loc, event_status_info));
}

XSTATUS LPS_API_GetManualRecordFrequency(LOCATOR *xtv_evt_locator, XULONG *frequency)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetManualRecordFrequency(xtv_evt_locator, frequency));
}

XSTATUS LPS_API_GetXTVEventPpvInfo(LPS_BOOKING_PURCHASE_INFO *ppv_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventPpvInfo(ppv_info));
}

XSTATUS LPS_API_SetXTVEventPpvInfo(LPS_BOOKING_PURCHASE_INFO *ppv_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetXTVEventPpvInfo(ppv_info));
}

XSTATUS LPS_API_GetXTVEventBookingType(LOCATOR *event_locator, XTV_BOOKING_TYPE *booking_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventBookingType(event_locator, booking_type));
}

XSTATUS LPS_API_SetXTVEventBookingType(LOCATOR *event_locator, XTV_BOOKING_TYPE booking_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetXTVEventBookingType(event_locator, booking_type));
}

XSTATUS LPS_API_IsSeriesEvent(LOCATOR *event_locator, BOOLEAN *is_series_event)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_IsSeriesEvent(event_locator, is_series_event));
}

XSTATUS LPS_API_IsEventBooked(LOCATOR *dvb_event_locator, ULONG eventStartTime, XTV_BOOKING_TYPE *booking_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_IsEventBooked(dvb_event_locator, eventStartTime, booking_type));
}

XSTATUS LPS_API_BookedEventAccepted(LOCATOR *booked_xtv_event_loc)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_BookedEventAccepted(booked_xtv_event_loc));
}

XSTATUS LPS_API_GetPDLEventInfo(LOCATOR *event_locator, PDL_EVENT_INFO *pdl_event_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetPDLEventInfo(event_locator, pdl_event_info));
}

XSTATUS LPS_API_GetXTVEventContentStatus(LOCATOR* xtv_event_loc, XCONTENT_STATUS* content_status)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventContentStatus(xtv_event_loc, content_status));
}

XSTATUS LPS_API_GetPDLEventDownloadStatus(LOCATOR* xtv_event_loc, XDOWNLOAD_BOOKING_STATUS* download_status)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetPDLEventDownloadStatus(xtv_event_loc, download_status));
}

XSTATUS LPS_API_IsDownloadEvent(LOCATOR* xtv_event_loc, BOOLEAN* is_download)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_IsDownloadEvent(xtv_event_loc, is_download));
}

XSTATUS LPS_API_IsBookedEventAccepted(LOCATOR *booked_xtv_event_loc, ULONG *isaccepted)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_IsBookedEventAccepted(booked_xtv_event_loc, isaccepted));
}

XSTATUS LPS_API_QueryFecm(LOCATOR *xtv_event_locator, UBYTE* fecm, USHORT *length)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_QueryFecm(xtv_event_locator, fecm, length));
}

XSTATUS LPS_API_SetPurchaseHistoryInfo(LPS_BOOKING_PURCHASE_INFO *purchase_info, UBYTE* event_name, UBYTE content_type, LOCATOR *loc, USHORT catalog_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetPurchaseHistoryInfo(purchase_info, event_name, content_type, loc, catalog_id));
}

#ifdef FEATURE_BOOKMARKS
XSTATUS LPS_API_AddBookmark(LOCATOR *xtv_event_loc, XDURATION bookmark_position, XTV_BOOKING_STATUS *booking_state)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_AddBookmark(xtv_event_loc, bookmark_position, booking_state));
}

XSTATUS LPS_API_DeleteBookmark(LOCATOR *xtv_event_loc, XDURATION bookmark_position)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_DeleteBookmark(xtv_event_loc, bookmark_position));
}

XSTATUS LPS_API_MoveToPreviousBookmark(LOCATOR *xtv_event_loc, XDURATION *bookmark_position)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_MoveToPreviousBookmark(xtv_event_loc, bookmark_position));
}

XSTATUS LPS_API_MoveToNextBookmark(LOCATOR *xtv_event_loc, XDURATION *bookmark_position)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_MoveToNextBookmark(xtv_event_loc, bookmark_position));
}
#endif

#ifdef FEATURE_EXT_EVENT_INFO
XSTATUS LPS_API_GetXTVExtendedEventDescription(LOCATOR *evt_loc, UBYTE *extended_descr, XUSHORT *length)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVExtendedEventDescription(evt_loc, extended_descr, length));
}
#endif

XSTATUS LPS_API_UpdateNvramPPVCardSlotData(PL_CA_EVENT_ACCOUNT_SLOT_UPDATE *payload)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UpdateNvramPPVCardSlotData(payload));
}

XSTATUS LPS_API_SetEventName(LOCATOR *xtv_event_loc, XSTRING event_name)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetEventName(xtv_event_loc, event_name));
}

XSTATUS LPS_API_IsXTVEvtIdEqual(XPROGRAM_ID xtv_evt_id_1, XPROGRAM_ID xtv_evt_id_2, BOOLEAN *is_equal)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_IsXTVEvtIdEqual(xtv_evt_id_1, xtv_evt_id_2, is_equal));
}

XSTATUS LPS_API_GetXTVEventPrivateData(LOCATOR *event_locator, UBYTE item_id, UBYTE *catalog_data, USHORT *length)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventPrivateData(event_locator, item_id, catalog_data, length));
}

XSTATUS LPS_API_GetOPPVEventIdentifier(LOCATOR *locator, USHORT length, UBYTE *oppv_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetOPPVEventIdentifier(locator, length, oppv_id));
}

#ifdef FEATURE_IP_PDL
XSTATUS LPS_API_GetIPEventLocator(LOCATOR *event_locator, LOCATOR *ip_event_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetIPEventLocator(event_locator, ip_event_locator));
}
#endif

XSTATUS LPS_API_GetEventServiceType(LOCATOR *event_locator, XUSHORT *evt_service_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetEventServiceType(event_locator, evt_service_type));
}

XSTATUS LPS_API_GetEventDVBServiceType(LOCATOR *event_locator, SERVICE_TYPE *dvb_service_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetEventDVBServiceType(event_locator, dvb_service_type));
}

#ifdef FEATURE_XTV_TWO_STEP_INIT
XSTATUS LPS_API_IsCACompatible(LOCATOR *event_locator, BOOLEAN *is_ca_compatible)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_IsCACompatible(event_locator, is_ca_compatible));
}
#endif

XSTATUS LPS_API_GetXTVEventServicePseudoChNumber(LOCATOR *event_locator, SERVICE_CHANNEL_NUM *pseudo_ch)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventServicePseudoChNumber(event_locator, pseudo_ch));
}

XSTATUS LPS_API_SetXTVEventPrivateData(LOCATOR *xtv_event_locator, UBYTE item_id, UBYTE *catalog_data, USHORT length)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetXTVEventPrivateData(xtv_event_locator, item_id, catalog_data, length));
}

XSTATUS LPS_API_ConvertEvent(LOCATOR *from_loc, LOCATOR *to_loc, XULONG booking_type, LOCATOR *xtv_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_ConvertEvent(from_loc, to_loc, booking_type, xtv_locator));
}

BOOLEAN LPS_API_IsCatchUpAvailable(LOCATOR *evt_loc)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_IsCatchUpAvailable(evt_loc));
}

BOOLEAN LPS_API_IsPlayingRemotely(LOCATOR *xtv_loc)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_IsPlayingRemotely(xtv_loc));
}

BOOLEAN LPS_API_IsRestartable(LOCATOR *evt_loc)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_IsRestartable(evt_loc));
}

XSTATUS LPS_API_SetHistoryInfo(USHORT slot_number, UBYTE *title, UBYTE *price)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetHistoryInfo(slot_number, title, price));
}

void LPS_API_ResetAllBookedProgram(void)
{
    GetInstance<LPS_API_CommonMock>().LPS_API_ResetAllBookedProgram();
}

void LPS_API_ResetAllBookedProgramHistory(void)
{
    GetInstance<LPS_API_CommonMock>().LPS_API_ResetAllBookedProgramHistory();
}

UBYTE LPS_API_GetCurrentXTVEventContentType(LOCATOR *xtv_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetCurrentXTVEventContentType(xtv_locator));
}

#ifdef FEATURE_MR_DVR_SERVER
XSTATUS LPS_API_UpdateRemoteSessionCount(XUCHAR *file_name, XLONG update_count)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UpdateRemoteSessionCount(file_name, update_count));
}
#endif

XSTATUS LPS_API_GetXtvLocatorFromDvbLocator(LOCATOR *dvb_evt_locator, ULONG xtv_filter_type, LOCATOR *xtv_event_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXtvLocatorFromDvbLocator(dvb_evt_locator, xtv_filter_type, xtv_event_locator));
}

XSTATUS LPS_API_GetEventIdFromProgId(XPROGRAM_ID xtv_prog_id, USHORT *event_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetEventIdFromProgId(xtv_prog_id, event_id));
}

XBOOL LPS_API_IsEventLocked(LOCATOR *xtv_event_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_IsEventLocked(xtv_event_locator));
}

STATUS LPS_API_RecoverNvramCardSlotPPVData(void)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_RecoverNvramCardSlotPPVData());
}

STATUS LPS_API_RecoverNvramBookedProgramHistory(void)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_RecoverNvramBookedProgramHistory());
}

XSTATUS LPS_API_GetXTVEventReviewBufferBookingInfo(LOCATOR *event_locator, XULONG *rb_bevent_booking_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventReviewBufferBookingInfo(event_locator, rb_bevent_booking_info));
}

XSTATUS LPS_API_XCtlgCreateReminderListToNotify(void)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgCreateReminderListToNotify());
}

BOOLEAN LPS_API_XCtlgGetServiceLocatorFromXtvLocator(LOCATOR *xtv_locator, LOCATOR *serv_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgGetServiceLocatorFromXtvLocator(xtv_locator, serv_locator));
}

XSTATUS LPS_API_XCtlgUpdateXtvEventFullyViewedStatus(XPROGRAM_ID prog_id, BOOLEAN fully_viewed_status)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgUpdateXtvEventFullyViewedStatus(prog_id, fully_viewed_status));
}

XSTATUS LPS_API_XCtlgGetXTVEventStartTime(LOCATOR *xtv_locator, XULONG *evt_start_time)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgGetXTVEventStartTime(xtv_locator, evt_start_time));
}

XSTATUS LPS_API_XCtlgSetFECMPushExpiryDate(LOCATOR *prog_handle_loc, ULONG expiration_date)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgSetFECMPushExpiryDate(prog_handle_loc, expiration_date));
}

XSTATUS LPS_API_XCtlgSetXTVEventExpiryDate(LOCATOR *prog_handle_loc, ULONG expiration_date)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgSetXTVEventExpiryDate(prog_handle_loc, expiration_date));
}

XSTATUS LPS_API_XCtlgSetXTVEventExpiryDateForRB(LOCATOR *prog_handle_loc, ULONG expiration_date)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgSetXTVEventExpiryDateForRB(prog_handle_loc, expiration_date));
}

XSTATUS LPS_API_XCtlgSetXTVEventFinalExpirationDateForRB(LOCATOR *xtv_locator, ULONG final_expiration_date)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgSetXTVEventFinalExpirationDateForRB(xtv_locator, final_expiration_date));
}

XSTATUS LPS_API_XCtlgIsPPVOPPVContent(XPROGRAM_ID prog_id, XBOOL *is_ppv)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgIsPPVOPPVContent(prog_id, is_ppv));
}

XSTATUS LPS_API_XCtlgGetXTVPropPurchasePackets(XPROGRAM_ID prog_id, XDATA *property_data)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgGetXTVPropPurchasePackets(prog_id, property_data));
}

BOOLEAN LPS_API_XCtlgIsCurrentlyRecording(LOCATOR *xtv_loc)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgIsCurrentlyRecording(xtv_loc));
}

BOOLEAN LPS_API_XCtlgIsCurrentlyPTRecordingStopped(LOCATOR *xtv_loc)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgIsCurrentlyPTRecordingStopped(xtv_loc));
}

XSTATUS LPS_API_XCtlgGetXTVEventRecordStatus(LOCATOR *xtv_locator, XTV_EVENT_RECORD_STATUS *record_status)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgGetXTVEventRecordStatus(xtv_locator, record_status));
}

XSTATUS LPS_API_XCtlgGetXTVLocatorFromIPLocator(LOCATOR *ip_locator, LOCATOR *xtv_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgGetXTVLocatorFromIPLocator(ip_locator, xtv_locator));
}

XSTATUS LPS_API_XCtlgGetXTVLocatorFromFileName(UBYTE *file_name, USHORT folder_name_length, LOCATOR *xtv_loc)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgGetXTVLocatorFromFileName(file_name, folder_name_length, xtv_loc));
}

XSTATUS LPS_API_XCtlgGetXTVEventFileName(LOCATOR *xtv_loc, XUCHAR *file_name, XUSHORT *length)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgGetXTVEventFileName(xtv_loc, file_name, length));
}

XSTATUS LPS_API_IsPPVContent(LOCATOR *xtv_loc, XBOOL *is_ppv)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_IsPPVContent(xtv_loc, is_ppv));
}

XSTATUS LPS_API_XCtlgSetXTVEventPPVType(LOCATOR *xtv_loactor, PPV_TYPE ppv_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgSetXTVEventPPVType(xtv_loactor, ppv_type));
}

XSTATUS LPS_API_XCtlgSetXTVEventFinalExpirationDate(LOCATOR *xtv_locator, ULONG final_expiration_date)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgSetXTVEventFinalExpirationDate(xtv_locator, final_expiration_date));
}

XSTATUS LPS_API_XCtlgDeleteAllItemsByFilterData(XULONG filter_data, XFILTER_FUNC_TYPE catalog_filter, XSORT_FUNC_TYPE catalog_sort)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgDeleteAllItemsByFilterData(filter_data, catalog_filter, catalog_sort));
}

XSTATUS LPS_API_XCtlgGetApproxFreeDiskSize(XLONG xfilter_type, XBOOL add_deleted, XBOOL remove_booked, XULONG *disk_size)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgGetApproxFreeDiskSize(xfilter_type, add_deleted, remove_booked, disk_size));
}

XSTATUS LPS_API_XCtlgGetApproxEstimatedDiskDuration(XLONG *disk_duration)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgGetApproxEstimatedDiskDuration(disk_duration));
}

XSTATUS LPS_API_XCtlgSetXTVEventPlaybackRecommendedStatus(XPROGRAM_ID prog_id, XBOOL is_playback_recommended)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgSetXTVEventPlaybackRecommendedStatus(prog_id, is_playback_recommended));
}

XSTATUS LPS_API_XCtlgGetXTVEventTempProperty(LOCATOR *xtv_event_loc, XBOOL *is_temp)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgGetXTVEventTempProperty(xtv_event_loc, is_temp));
}

#ifdef FEATURE_XPUSH
XSTATUS LPS_API_XCtlgGetXTVLocatorByUCrid(ULONG ucrid_id, LOCATOR *xtv_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XCtlgGetXTVLocatorByUCrid(ucrid_id, xtv_locator));
}

XSTATUS LPS_API_XpushDeleteXtvEvent(LOCATOR *xtv_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_XpushDeleteXtvEvent(xtv_locator));
}
#endif

XSTATUS LPS_API_UnlinkBookingFromSeries(LOCATOR *xtv_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UnlinkBookingFromSeries(xtv_locator));
}

XSTATUS LPS_API_GetXTVEventRecordStartTimeOffset(LOCATOR *event_locator, XLONG *record_offset)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventRecordStartTimeOffset(event_locator, record_offset));
}

XSTATUS LPS_API_GetXTVEventRecordEndTimeOffset(LOCATOR *event_locator, XLONG *record_offset)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventRecordEndTimeOffset(event_locator, record_offset));
}

XSTATUS LPS_API_GetXTVEventReviewBufferRecordInfo(LOCATOR *event_locator, XBOOL *rb_event)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventReviewBufferRecordInfo(event_locator, rb_event));
}

XSTATUS LPS_API_GetXTVEventServiceChannelNumber(LOCATOR *event_locator, SERVICE_CHANNEL_NUM *channel_number)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventServiceChannelNumber(event_locator, channel_number));
}

XSTATUS LPS_API_GetXTVEventServiceGenreInfo(LOCATOR *event_locator, DVB_SERVICE_GENRE_INFO *service_genre)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventServiceGenreInfo(event_locator, service_genre));
}

XSTATUS LPS_API_GetXTVEventContentType(LOCATOR *event_locator, UBYTE *content_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventContentType(event_locator, content_type));
}

XSTATUS LPS_API_GetXTVEventDuration(LOCATOR *event_locator, XULONG *duration)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventDuration(event_locator, duration));
}

#ifdef FEATURE_HEP_BILL_ON_VIEW
XSTATUS LPS_API_SetXTVEventPpvAuxilaryInfo(XCATHANDLE catalog_handle, XPROGHANDLE program_handle, LPS_BOOKING_PURCHASE_INFO *ppv_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetXTVEventPpvAuxilaryInfo(catalog_handle, program_handle, ppv_info));
}

XSTATUS LPS_API_SetXTVEventPpvAuxInfo(LPS_BOOKING_PURCHASE_INFO *ppv_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetXTVEventPpvAuxInfo(ppv_info));
}

XSTATUS LPS_API_GetXTVEventPpvAuxInfo(LPS_BOOKING_PURCHASE_INFO *ppv_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventPpvAuxInfo(ppv_info));
}

XSTATUS LPS_API_GetXTVEventRating(LOCATOR *event_locator, XUCHAR *rating)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventRating(event_locator, rating));
}

XSTATUS LPS_API_GetXTVEventIsHep(LOCATOR *event_locator, BOOLEAN *is_hep)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventIsHep(event_locator, is_hep));
}

XSTATUS LPS_API_SetXTVEventRentalExpiryDate(LOCATOR *event_locator, XULONG offer_id, XULONG rental_expiry_date)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetXTVEventRentalExpiryDate(event_locator, offer_id, rental_expiry_date));
}

XSTATUS LPS_API_GetXTVEventReportedViewedProperty(LOCATOR *event_locator, XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventReportedViewedProperty(event_locator, reported_viewed));
}

XSTATUS LPS_API_SetXTVEventReportedViewedProperty(LOCATOR *event_locator, XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetXTVEventReportedViewedProperty(event_locator, reported_viewed));
}
#endif

XSTATUS LPS_API_SetXTVEventFullyViewedStatus(LOCATOR *xtv_event_loc, XBOOL is_fully_viewed)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetXTVEventFullyViewedStatus(xtv_event_loc, is_fully_viewed));
}

XSTATUS LPS_API_SetXTVEventViewedStatus(LOCATOR *xtv_event_loc, XBOOL is_viewed)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetXTVEventViewedStatus(xtv_event_loc, is_viewed));
}

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
STATUS LPS_API_RecoverNvramBookedProgram(void)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_RecoverNvramBookedProgram());
}
#endif

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
XSTATUS LPS_API_GetXTVEventRMDPropsUpdatedValue(LOCATOR *event_locator, XULONG *are_rmd_props_updated)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventRMDPropsUpdatedValue(event_locator, are_rmd_props_updated));
}

XSTATUS LPS_API_SetXTVEventRMDPropsUpdatedValue(LOCATOR *event_locator, XULONG are_rmd_props_updated)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetXTVEventRMDPropsUpdatedValue(event_locator, are_rmd_props_updated));
}

XSTATUS LPS_API_GetEventImageData(LOCATOR *event_locator, PCDB_RMD_MEDIA_DATA* image_data)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetEventImageData(event_locator, image_data));
}

#ifdef ENABLE_EMD_SUPPORT
XSTATUS LPS_API_SetEventImageData(LOCATOR *event_locator, DP_RMD_MEDIA *dp_media)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetEventImageData(event_locator, dp_media));
}
#else
XSTATUS LPS_API_SetEventImageData(LOCATOR *event_locator, XUCHAR *data_desc, ULONG length)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetEventImageData(event_locator, data_desc, length));
}
#endif

STATUS LPS_API_SetTertiaryMetadata(LOCATOR* xtv_event_locator, LPS_DR_TERTIARY_METADATA* tertiary_data)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetTertiaryMetadata(xtv_event_locator, tertiary_data));
}

XSTATUS LPS_API_GetSeasonAndEpisodeNumber(LOCATOR *event_locator, ULONG *season_number, ULONG *episode_number)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetSeasonAndEpisodeNumber(event_locator, season_number, episode_number));
}
#endif

#ifdef FEATURE_GROUP_PROP_IN_HDD
STATUS LPS_API_SetGroupInfodata(LOCATOR* xtv_event_locator, LPS_DR_GROUP_INFO* group_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetGroupInfodata(xtv_event_locator, group_info));
}

STATUS LPS_API_SetParentGroupInfodata(LOCATOR* xtv_event_locator, LPS_DR_GROUP_INFO* group_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetParentGroupInfodata(xtv_event_locator, group_info));
}
#endif

#ifdef FEATURE_MULTI_OFFER
XSTATUS LPS_API_GetMultiOfferMetaData(LOCATOR *event_locator, XDATA *property_data)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetMultiOfferMetaData(event_locator, property_data));
}
#endif

XSTATUS LPS_API_GetXTVEventResolutionType(LOCATOR* xtv_event_loc, ULONG* event_content_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventResolutionType(xtv_event_loc, event_content_type));
}

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
XSTATUS LPS_API_GetXTVEventStorageLocation(LOCATOR event_locator, XTV_EVENT_STORAGE_LOCATION *location)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventStorageLocation(event_locator, location));
}

BOOLEAN LPS_API_IsContentAvailable(LOCATOR *xtv_loc)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_IsContentAvailable(xtv_loc));
}
#endif

XSTATUS LPS_API_GetClientBits(LOCATOR *xtv_event_loc, CLIENT_BIT_MASK *client_bit_mask)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetClientBits(xtv_event_loc, client_bit_mask));
}

XSTATUS LPS_API_UpdateClientBits(LOCATOR *event_locator, CLIENT_BIT_MASK client_bit_mask, BOOLEAN set)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UpdateClientBits(event_locator, client_bit_mask, set));
}

XSTATUS LPS_API_GetXTVLocatorFromDVBLocatorByRef(LOCATOR *dvb_event_locator, LOCATOR *xtv_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVLocatorFromDVBLocatorByRef(dvb_event_locator, xtv_locator));
}

XSTATUS LPS_API_GetXTVLocatorFromDVBLocatorByRefForSFRB(LOCATOR *dvb_event_locator, LOCATOR *xtv_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVLocatorFromDVBLocatorByRefForSFRB(dvb_event_locator, xtv_locator));
}

XSTATUS LPS_API_CancelGroupEvent(LOCATOR *group_event_loc, XTV_CANCEL_OPTION_INFO *cancel_info)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_CancelGroupEvent(group_event_loc, cancel_info));
}

BOOLEAN LPS_API_IsHEVCBookingSupported(LOCATOR * service_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_IsHEVCBookingSupported(service_locator));
}

#ifdef FEATURE_PPVR_SUPPORT
XSTATUS LPS_API_DPGetCacheProperty(ULONG prog_id, ULONG *pvr_prop_list, ULONG *int_result_list, USHORT no_of_properties)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_DPGetCacheProperty(prog_id, pvr_prop_list, int_result_list, no_of_properties));
}

XSTATUS LPS_API_DPGetStringProperty(ULONG prog_id, ULONG pvr_prop_list, UBYTE *str, USHORT *size)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_DPGetStringProperty(prog_id, pvr_prop_list, str, size));
}

XSTATUS LPS_API_DPSetXTVEventEPGProps(ULONG prog_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_DPSetXTVEventEPGProps(prog_id));
}

XSTATUS LPS_API_DPSetNumberProperties(ULONG prog_id, ULONG *pvr_prop_list, ULONG *int_result_list, USHORT no_of_properties)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_DPSetNumberProperties(prog_id, pvr_prop_list, int_result_list, no_of_properties));
}
#endif

XSTATUS LPS_API_UpdateEventContentType(LOCATOR *event_locator, UBYTE content_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UpdateEventContentType(event_locator, content_type));
}

XSTATUS LPS_API_UpdateEventOfferType(LOCATOR *event_locator, UBYTE offer_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_UpdateEventOfferType(event_locator, offer_type));
}

XSTATUS LPS_API_GetXTVEventEncryptionInfo(LOCATOR *xtv_event_loc, ULONG *encrytion_type)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventEncryptionInfo(xtv_event_loc, encrytion_type));
}

XSTATUS LPS_API_GetXTVEventPrice(LOCATOR *xtv_event_loc, UBYTE *price, USHORT *length)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventPrice(xtv_event_loc, price, length));
}

XSTATUS LPS_API_SetXTVEventPrice(LOCATOR *xtv_event_loc, XSTRING price)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetXTVEventPrice(xtv_event_loc, price));
}

#ifdef FEATURE_ENABLE_HEP_SUPPORT
XSTATUS LPS_API_GetESTEventFlag(LOCATOR *xtv_event_loc, XBOOL *is_ESTEvent)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetESTEventFlag(xtv_event_loc, is_ESTEvent));
}

XSTATUS LPS_API_SetESTEventFlag(LOCATOR* xtv_event_locator, XBOOL estEvent)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetESTEventFlag(xtv_event_locator, estEvent));
}

XSTATUS LPS_API_GetOfferID(LOCATOR *xtv_event_loc, ULONG *offer_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetOfferID(xtv_event_loc, offer_id));
}

XSTATUS LPS_API_SetOfferID(LOCATOR *xtv_event_loc, ULONG offer_id)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetOfferID(xtv_event_loc, offer_id));
}

XSTATUS LPS_API_SetFecm(LOCATOR* xtv_event_locator, UBYTE * fecm, USHORT fecm_len)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetFecm(xtv_event_locator, fecm, fecm_len));
}
#endif

XSTATUS LPS_API_GetXTVEventStartTimeInfo(LOCATOR *event_locator, ULONG *event_start_time)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetXTVEventStartTimeInfo(event_locator, event_start_time));
}

XSTATUS LPS_API_SeriesBookingForBookedEpisode(XTV_BOOKABLE_EVENT *bookable_event)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SeriesBookingForBookedEpisode(bookable_event));
}

XSTATUS LPS_API_ResumeRecording(LOCATOR *xtv_event_locator)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_ResumeRecording(xtv_event_locator));
}

/* Mocks for src/include/lps_book.h file*/
XSTATUS LPS_API_GetNumOfContentOffsets(LOCATOR *event_locator, USHORT *num_of_offsets)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_GetNumOfContentOffsets(event_locator, num_of_offsets));
}

XSTATUS LPS_API_SetContentOffsetInfo(LOCATOR *event_locator, CONTENT_OFFSET_INFO_LIST *offset_info_list)
{
    return (GetInstance<LPS_API_CommonMock>().LPS_API_SetContentOffsetInfo(event_locator, offset_info_list));
}

/* Mocks for Reminder Event Management */
void UpdateNextReminderEvent()
{
    GetInstance<LPS_API_CommonMock>().UpdateNextReminderEvent();
}
}
