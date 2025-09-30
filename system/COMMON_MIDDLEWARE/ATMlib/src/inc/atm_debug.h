/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

#ifndef ATM_DEBUG_H
#define ATM_DEBUG_H

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "nds/xstd.h"
#include "diag_log.h"
#include "diag_pmon.h"
#include "diag_smon.h"
#include "diag_smartmon.h"
#include "system_common.h"

#ifdef __cplusplus
extern          "C" {
#endif

/*****************************************************************************\
\Definitions
\*****************************************************************************/

/*!< \brief Name of the ATM component */
#define ATM_NAME				    "ATM "
#define	ATM_DEFINE_LOGGING_ID		extern uint32_t ATM_LoggingId;

#define ATM_LOG_HIGH_REPORT_0(fmt)									DIAG_LOG_INFO(ATM_LoggingId, (fmt))
#define ATM_LOG_HIGH_REPORT_1(fmt,p1)								DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1)))
#define ATM_LOG_HIGH_REPORT_2(fmt,p1,p2)							DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2)))
#define ATM_LOG_HIGH_REPORT_3(fmt,p1,p2,p3)							DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3)))
#define ATM_LOG_HIGH_REPORT_4(fmt,p1,p2,p3,p4)						DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4)))
#define ATM_LOG_HIGH_REPORT_5(fmt,p1,p2,p3,p4,p5)					DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5)))
#define ATM_LOG_HIGH_REPORT_6(fmt,p1,p2,p3,p4,p5,p6)				DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6)))
#define ATM_LOG_HIGH_REPORT_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7)))
#define ATM_LOG_HIGH_REPORT_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7),(p8)))
#define ATM_LOG_HIGH_REPORT_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)		DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7),(p8),(p9)))
#define ATM_LOG_HIGH_REPORT_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7),(p8),(p9),(p10)))

#define ATM_LOG_LOW_REPORT_0(fmt)									DIAG_LOG_INFO(ATM_LoggingId, (fmt))
#define ATM_LOG_LOW_REPORT_1(fmt,p1)								DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1)))
#define ATM_LOG_LOW_REPORT_2(fmt,p1,p2)								DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2)))
#define ATM_LOG_LOW_REPORT_3(fmt,p1,p2,p3)							DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3)))
#define ATM_LOG_LOW_REPORT_4(fmt,p1,p2,p3,p4)						DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4)))
#define ATM_LOG_LOW_REPORT_5(fmt,p1,p2,p3,p4,p5)					DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5)))
#define ATM_LOG_LOW_REPORT_6(fmt,p1,p2,p3,p4,p5,p6)					DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6)))
#define ATM_LOG_LOW_REPORT_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7)))
#define ATM_LOG_LOW_REPORT_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7),(p8)))
#define ATM_LOG_LOW_REPORT_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)		DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7),(p8),(p9)))
#define ATM_LOG_LOW_REPORT_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_INFO(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7),(p8),(p9),(p10)))

#define ATM_LOG_WARNING_0(fmt)									DIAG_LOG_WARN(ATM_LoggingId, (fmt))
#define ATM_LOG_WARNING_1(fmt,p1)								DIAG_LOG_WARN(ATM_LoggingId, ((fmt),(p1)))
#define ATM_LOG_WARNING_2(fmt,p1,p2)							DIAG_LOG_WARN(ATM_LoggingId, ((fmt),(p1),(p2)))
#define ATM_LOG_WARNING_3(fmt,p1,p2,p3)							DIAG_LOG_WARN(ATM_LoggingId, ((fmt),(p1),(p2),(p3)))
#define ATM_LOG_WARNING_4(fmt,p1,p2,p3,p4)						DIAG_LOG_WARN(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4)))
#define ATM_LOG_WARNING_5(fmt,p1,p2,p3,p4,p5)					DIAG_LOG_WARN(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5)))
#define ATM_LOG_WARNING_6(fmt,p1,p2,p3,p4,p5,p6)				DIAG_LOG_WARN(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6)))
#define ATM_LOG_WARNING_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_WARN(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7)))
#define ATM_LOG_WARNING_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_WARN(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7),(p8)))
#define ATM_LOG_WARNING_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)		DIAG_LOG_WARN(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7),(p8),(p9)))
#define ATM_LOG_WARNING_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_WARN(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7),(p8),(p9),(p10)))

#define ATM_LOG_ERROR_0(fmt)									DIAG_LOG_ERROR(ATM_LoggingId, (fmt))
#define ATM_LOG_ERROR_1(fmt,p1)									DIAG_LOG_ERROR(ATM_LoggingId, ((fmt),(p1)))
#define ATM_LOG_ERROR_2(fmt,p1,p2)								DIAG_LOG_ERROR(ATM_LoggingId, ((fmt),(p1),(p2)))
#define ATM_LOG_ERROR_3(fmt,p1,p2,p3)							DIAG_LOG_ERROR(ATM_LoggingId, ((fmt),(p1),(p2),(p3)))
#define ATM_LOG_ERROR_4(fmt,p1,p2,p3,p4)						DIAG_LOG_ERROR(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4)))
#define ATM_LOG_ERROR_5(fmt,p1,p2,p3,p4,p5)						DIAG_LOG_ERROR(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5)))
#define ATM_LOG_ERROR_6(fmt,p1,p2,p3,p4,p5,p6)					DIAG_LOG_ERROR(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6)))
#define ATM_LOG_ERROR_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_ERROR(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7)))
#define ATM_LOG_ERROR_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_ERROR(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7),(p8)))
#define ATM_LOG_ERROR_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)			DIAG_LOG_ERROR(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7),(p8),(p9)))
#define ATM_LOG_ERROR_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_ERROR(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7),(p8),(p9),(p10)))

#define ATM_LOG_MIL_0(fmt)										DIAG_LOG_MIL(ATM_LoggingId, (fmt))
#define ATM_LOG_MIL_1(fmt,p1)									DIAG_LOG_MIL(ATM_LoggingId, ((fmt),(p1)))
#define ATM_LOG_MIL_2(fmt,p1,p2)								DIAG_LOG_MIL(ATM_LoggingId, ((fmt),(p1),(p2)))
#define ATM_LOG_MIL_3(fmt,p1,p2,p3)								DIAG_LOG_MIL(ATM_LoggingId, ((fmt),(p1),(p2),(p3)))
#define ATM_LOG_MIL_4(fmt,p1,p2,p3,p4)							DIAG_LOG_MIL(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4)))
#define ATM_LOG_MIL_5(fmt,p1,p2,p3,p4,p5)						DIAG_LOG_MIL(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5)))
#define ATM_LOG_MIL_6(fmt,p1,p2,p3,p4,p5,p6)					DIAG_LOG_MIL(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6)))
#define ATM_LOG_MIL_7(fmt,p1,p2,p3,p4,p5,p6,p7)					DIAG_LOG_MIL(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7)))
#define ATM_LOG_MIL_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)				DIAG_LOG_MIL(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7),(p8)))
#define ATM_LOG_MIL_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)			DIAG_LOG_MIL(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7),(p8),(p9)))
#define ATM_LOG_MIL_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)		DIAG_LOG_MIL(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4),(p5),(p6),(p7),(p8),(p9),(p10)))

#define ATM_LOG_MIL_DYNAMIC_START_RULE_EVAL(session_id) DIAG_PMON_DYNAMIC_START_RULE_EVAL(ATM_LoggingId,(session_id))
#define ATM_LOG_MIL_DYNAMIC_RESULT_RULE_EVAL(session_id, upid_arg, camapign_arg, sa_duration_msec, sa_index_in_spot) DIAG_PMON_DYNAMIC_RULE_EVAL_CHOSEN(ATM_LoggingId, (session_id), (upid_arg), (camapign_arg), (sa_duration_msec), (sa_index_in_spot))
#define ATM_LOG_MIL_DYNAMIC_END_RULE_EVAL(session_id,upid) DIAG_PMON_DYNAMIC_END_RULE_EVAL(ATM_LoggingId,(session_id),(upid))
#define ATM_LOG_MIL_DYNAMIC_END_RULE_EVAL_1(session_id, upid_arg, camapign_arg) DIAG_PMON_DYNAMIC_END_RULE_EVAL_1(ATM_LoggingId, (session_id), (upid_arg), (camapign_arg))
#define ATM_LOG_MIL_DYNAMIC_MANIFEST_ARRIVED() DIAG_PMON_DYNAMIC_MANIFEST_ARRIVED(ATM_LoggingId)
#define ATM_LOG_MIL_DYNAMIC_MANIFEST_PROCESSED(selected, total, assets_booked, assets_deleted) DIAG_PMON_DYNAMIC_MANIFEST_PROCESSED(ATM_LoggingId, (selected), (total), (assets_booked), (assets_deleted))

#define ATM_LOG_MIL_DYNAMIC_PROFILE_MODULE_RECEIVED(adt_version,tpt_version) {DIAG_PMON_DYNAMIC_PROFILE_MODULE_RECEIVED(ATM_LoggingId, (adt_version), (tpt_version)); \
                                                                              DIAG_SMON_DYNAMIC_PROFILE_MODULE_RECEIVED(ATM_LoggingId, (adt_version), (tpt_version));}
#define ATM_LOG_MIL_DYNAMIC_PROFILE_ADT_PROCESSED(adt_num_entries, adt_version) {DIAG_PMON_DYNAMIC_PROFILE_ADT_PROCESSED(ATM_LoggingId,(adt_num_entries), (adt_version)); \
                                                                                 DIAG_SMON_DYNAMIC_PROFILE_ADT_PROCESSED(ATM_LoggingId,(adt_num_entries), (adt_version));}
#define ATM_LOG_MIL_DYNAMIC_PROFILE_TPT_PROCESSED(tpt_num_entries, tpt_version) {DIAG_PMON_DYNAMIC_PROFILE_TPT_PROCESSED(ATM_LoggingId,(tpt_num_entries),(tpt_version)); \
                                                                                 DIAG_SMON_DYNAMIC_PROFILE_TPT_PROCESSED(ATM_LoggingId,(tpt_num_entries),(tpt_version));}
#define ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_PROCESSING_START(pam_length) DIAG_SMON_DYNAMIC_PROFILE_PAM_PROCESSING_START(ATM_LoggingId, (pam_length))
#define ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_VERSION_COMPARISON(pam_version,cachedPamVersion) DIAG_SMON_DYNAMIC_PROFILE_PAM_VERSION_COMPARISON(ATM_LoggingId, (pam_version), (cachedPamVersion))
#define ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_NVRAM_WRITE_FAIL(pam_version) DIAG_SMON_DYNAMIC_PROFILE_PAM_NVRAM_WRITE_FAILED(ATM_LoggingId, (pam_version))
#define ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_NVRAM_READ_FAIL(pam_version) DIAG_SMON_DYNAMIC_PROFILE_PAM_NVRAM_READ_FAILED(ATM_LoggingId, (pam_version))

#define ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_RECEIVED(pam_version) {DIAG_PMON_DYNAMIC_PROFILE_PAM_RECEIVED(ATM_LoggingId,(pam_version));\
                                                               DIAG_SMON_DYNAMIC_PROFILE_PAM_RECEIVED(ATM_LoggingId,(pam_version));}
#define ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_STORE_ATRIB(pam_version, attribute_id, val) {DIAG_PMON_DYNAMIC_PROFILE_PAM_STORE_ATRIB(ATM_LoggingId, (pam_version), (attribute_id), (val));\
                                                                                     DIAG_SMON_DYNAMIC_PROFILE_PAM_STORE_ATRIB(ATM_LoggingId, (pam_version), (attribute_id), (val));}
#define ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_PROCESSED(pam_version,num_attributes) {DIAG_PMON_DYNAMIC_PROFILE_PAM_PROCESSED(ATM_LoggingId,(pam_version),(num_attributes));\
                                                                               DIAG_SMON_DYNAMIC_PROFILE_PAM_PROCESSED(ATM_LoggingId,(pam_version),(num_attributes));}
#define ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_REQUESTED(counter,upid) {DIAG_PMON_DYNAMIC_RECORD_ASSET_REQUESTED(ATM_LoggingId, (upid));\
                                                                  DIAG_SMON_DYNAMIC_RECORD_ASSET_REQUESTED(ATM_LoggingId,(counter), (upid));}
#define ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_TOT_REQUESTED(counter,num_assets_required) DIAG_SMON_DYNAMIC_ASSET_TOT_REQUETSED(ATM_LoggingId,(counter),(num_assets_required))
#define ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_BOOKED(upid) DIAG_PMON_DYNAMIC_RECORD_ASSET_BOOKED(ATM_LoggingId, (upid))
#define ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_BOOKED_1(prog_id,upid) DIAG_PMON_DYNAMIC_RECORD_ASSET_BOOKED_1(ATM_LoggingId, (prog_id),(upid))
#define ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_COMPLETED(upid) DIAG_PMON_DYNAMIC_RECORD_ASSET_COMPLETED(ATM_LoggingId, (upid))
#define ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_COMPLETED1(upid, cat_handle) DIAG_PMON_DYNAMIC_RECORD_ASSET_COMPLETED_1(ATM_LoggingId, (upid), (cat_handle))
#define ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_BOOKING_REMOVED(prog_id,upid) DIAG_PMON_DYNAMIC_RECORD_ASSET_BOOKING_REMOVED(ATM_LoggingId, (prog_id),(upid))
#define ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_DOWNLOAD_FAILED(prog_id,upid,status) DIAG_PMON_DYNAMIC_RECORD_ASSET_DOWNLOAD_FAILED(ATM_LoggingId, (prog_id),(upid),(status))
#define ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_CANCELLED(upid) DIAG_PMON_DYNAMIC_RECORD_ASSET_CANCELLED(ATM_LoggingId,(upid))

#define ATM_LOG_MIL_DYNAMIC_CAMPAIGN_INFO_1(collectionId, startDateTime_sec, endDateTime_sec, upid) DIAG_PMON_DYNAMIC_CAMPAIGN_INFO_1(ATM_LoggingId, (collectionId), (startDateTime_sec), (endDateTime_sec), (upid))
#define ATM_LOG_MIL_DYNAMIC_CAMPAIGN_REJECTED(collectionId, tptId) DIAG_PMON_DYNAMIC_CAMPAIGN_REJECTED(ATM_LoggingId, (collectionId), (tptId))
#define ATM_LOG_MIL_DYNAMIC_DAILY_CAP_UPDATE(instance, new_value) DIAG_PMON_DYNAMIC_DAILY_CAP_UPDATE(ATM_LoggingId, (instance), (new_value))
#define ATM_LOG_MIL_DYNAMIC_HOUSEHOLD_CAP_UPDATE(instance, new_value) DIAG_PMON_DYNAMIC_HOUSEHOLD_CAP_UPDATE(ATM_LoggingId,(instance),(new_value))
#define ATM_LOG_MIL_DYNAMIC_REPORT_EVENT(instance, item_id, type, offset_ms, speed) DIAG_PMON_DYNAMIC_REPORT_EVENT(ATM_LoggingId, (instance), (item_id), (type), (offset_ms), (speed))
#define ATM_LOG_MIL_DYNAMIC_CAMPAIGN_INFO_2(collectionId, maxImpressionsInTimePeriod, timePeriodInDays, maxImpressions, separation_minutes) DIAG_PMON_DYNAMIC_CAMPAIGN_INFO_2(ATM_LoggingId, (collectionId), (maxImpressionsInTimePeriod), (timePeriodInDays), (maxImpressions), (separation_minutes))
#define ATM_LOG_MIL_DYNAMIC_HOUSEHOLD_SPACING_UPDATE(campaign_id, new_spacing) DIAG_PMON_DYNAMIC_HOUSEHOLD_SPACING_UPDATE(ATM_LoggingId, (campaign_id), (new_spacing))
#define ATM_LOG_MIL_DYNAMIC_PROFILE_CA_ATRIB_REGION_BIT_UPDATE() DIAG_PMON_DYNAMIC_PROFILE_CA_ATRIB_REGION_BIT_UPDATE(ATM_LoggingId)
#define ATM_LOG_MIL_DYNAMIC_PROFILE_CA_ATRIB_SERVICE_UPDATE() DIAG_PMON_DYNAMIC_PROFILE_CA_ATRIB_SERVICE_UPDATE(ATM_LoggingId)
#define ATM_LOG_MIL_DYNAMIC_INACTIVE_CAPPING_STARTED(session_id,duration_seconds)                   DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_STARTED(ATM_LoggingId,(session_id),(duration_seconds))
#define ATM_LOG_MIL_DYNAMIC_INACTIVE_CAPPING_STOPPED(session_id,duration_seconds)                   DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_STOPPED(ATM_LoggingId,(session_id),(duration_seconds))
#define ATM_LOG_MIL_DYNAMIC_INACTIVE_CAPPING_DISABLED(session_id)                                   DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_DISABLED(ATM_LoggingId,(session_id))
#define ATM_LOG_MIL_DYNAMIC_INACTIVE_CAPPING_CONFIG( session_id, enable_disable_str, box_type_str)  DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_CONFIG(ATM_LoggingId, (session_id), (enable_disable_str), (box_type_str))

#define ATM_LOG_MIL_DYNAMIC_RULE_EVAL_NOSUBST(session_id,result_type_str) DIAG_PMON_DYNAMIC_RULE_EVAL_NOSUBST(ATM_LoggingId,(session_id),(result_type_str))

#define ATM_LOG_DYNAMIC_SESSION_INACTIVE_CAPPING_FEATURE_ENABLED    DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_FEATURE_ENABLED
#define ATM_LOG_DYNAMIC_SESSION_INACTIVE_CAPPING_FEATURE_DISABLED   DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_FEATURE_DISABLED
#define ATM_LOG_DYNAMIC_SESSION_INACTIVE_CAPPING_PRIMARY            DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_PRIMARY
#define ATM_LOG_DYNAMIC_SESSION_INACTIVE_CAPPING_SECONDARY          DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_SECONDARY

#define ATM_LOG_MIL_DYNAMIC_RULE_EVAL_DUR_CAPPED                    DIAG_PMON_DYNAMIC_RULE_EVAL_DUR_CAPPED
#define ATM_LOG_MIL_DYNAMIC_RULE_EVAL_NOT_FOUND                     DIAG_PMON_DYNAMIC_RULE_EVAL_NOT_FOUND
#define ATM_LOG_MIL_DYNAMIC_RULE_EVAL_LIVE_CAMPAIGN                 DIAG_PMON_DYNAMIC_RULE_EVAL_LIVE_CAMPAIGN

#define ATM_LOG_MIL_DYNAMIC_SUBSTPROMO_DOWNLOAD_START()                                    DIAG_PMON_DYNAMIC_SUBSTPROMO_DOWNLOAD_START(ATM_LoggingId)
#define ATM_LOG_MIL_DYNAMIC_SUBSTPROMO_DOWNLOAD_END(number_of_promos,promo_module_bytes)   DIAG_PMON_DYNAMIC_SUBSTPROMO_DOWNLOAD_END(ATM_LoggingId,number_of_promos,promo_module_bytes)

#define ATM_LOG_MIL_DYNAMIC_MANIFEST_START(counter) DIAG_SMON_DYNAMIC_MANIFEST_START(ATM_LoggingId, counter)
#define ATM_LOG_MIL_DYNAMIC_MANIFEST_CAMPAIGN_MODULE_START(module_version) DIAG_SMON_DYNAMIC_MANIFEST_CAMPAIGN_MODULE_START(ATM_LoggingId, module_version)
#define ATM_LOG_MIL_DYNAMIC_MANIFEST_CAMPAIGN_MODULE_END(module_version, num_cmpgns, num_sub_nor_cmpgns ,num_sub_child_cmpgns ,num_parent_with_multi_sub_child_cmpgns) DIAG_SMON_DYNAMIC_MANIFEST_CAMPAIGN_MODULE_END(ATM_LoggingId, module_version, num_cmpgns, num_sub_nor_cmpgns ,num_sub_child_cmpgns ,num_parent_with_multi_sub_child_cmpgns)
#define ATM_LOG_MIL_DYNAMIC_MANIFEST_MODULE_SUMMARY_START(counter) DIAG_SMON_DYNAMIC_MANIFEST_MODULE_SUMMARY_START(ATM_LoggingId,counter)
#define ATM_LOG_MIL_DYNAMIC_MANIFEST_QUOTA_PROCESS(counter, quota_id, num_campaigns, num_assets) DIAG_SMON_DYNAMIC_MANIFEST_QUOTA_PROCESS(ATM_LoggingId, counter, quota_id, num_campaigns, num_assets)
#define ATM_LOG_MIL_DYNAMIC_MANIFEST_MODULE_SUMMARY_END(counter, num_ext_quota_flag) DIAG_SMON_DYNAMIC_MANIFEST_MODULE_SUMMARY_END(ATM_LoggingId, counter, num_ext_quota_flag)
#define ATM_LOG_MIL_DYNAMIC_MANIFEST_PASS_2_PROCESS_START(counter) DIAG_SMON_DYNAMIC_MANIFEST_PASS_2_PROCESS_START(ATM_LoggingId, counter)
#define ATM_LOG_MIL_DYNAMIC_MANIFEST_PASS_2_PROCESS_END(counter, num_campaigns_accepted, num_assets_requested)  DIAG_SMON_DYNAMIC_MANIFEST_PASS_2_PROCESS_END(ATM_LoggingId, counter, num_campaigns_accepted, num_assets_requested)
#define ATM_LOG_MIL_DYNAMIC_MANIFEST_END(counter, num_copy_rotation_campaigns, max_cr_instances, num_child_campaigns)  DIAG_SMON_DYNAMIC_MANIFEST_END(ATM_LoggingId, counter, num_copy_rotation_campaigns, max_cr_instances, num_child_campaigns)
#define ATM_LOG_MIL_DYNAMIC_MANIFEST_CR_METHOD_EXCEPTION(counter, copy_rotation_method ) DIAG_SMON_DYNAMIC_MANIFEST_CR_METHOD_EXCEPTION(ATM_LoggingId, counter, copy_rotation_method)
#define ATM_LOG_MIL_DYNAMIC_MANIFEST_CR_DATE_TIME_EXCEPTION(counter, cr_start_date_time, cr_end_date_time )  DIAG_SMON_DYNAMIC_MANIFEST_CR_DATE_TIME_EXCEPTION(ATM_LoggingId, counter, cr_start_date_time, cr_end_date_time)
#define ATM_LOG_MIL_DYNAMIC_MANIFEST_CR_NO_INSTANCE_EXCEPTION(counter)  DIAG_SMON_DYNAMIC_MANIFEST_CR_NO_INSTANCE_EXCEPTION(ATM_LoggingId, counter)
#define ATM_LOG_MIL_DYNAMIC_MANIFEST_CR_NO_UNIQUE_ORDER(counter,copy_rotation_method, cr_order_value )  DIAG_SMON_DYNAMIC_MANIFEST_CR_NO_UNIQUE_ORDER(ATM_LoggingId, counter,copy_rotation_method, cr_order_value)


#define ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGN_BLACKLISTED(avail_id,campaign_id)  DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGN_BLACKLISTED(ATM_LoggingId, avail_id,campaign_id)
#define ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGN_CLASHGROUP(avail_id,campaign_id)  DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGN_CLASHGROUP(ATM_LoggingId, avail_id,campaign_id)
#define ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGNS_OVER_HOUSEHOLD_CAP_PLAYBACK(num_campaigns_over_cap_playback)  DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGNS_OVER_HOUSEHOLD_CAP_PLAYBACK(ATM_LoggingId, num_campaigns_over_cap_playback)
#define ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGNS_OVER_DAILY_CAP_PLAYBACK(num_campaigns_over_cap_playback)  DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGNS_OVER_DAILY_CAP_PLAYBACK(ATM_LoggingId, num_campaigns_over_cap_playback)
#define ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGN_HOUSEHOLD_CAP(avail_id,campaign_id)  DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGN_HOUSEHOLD_CAP(ATM_LoggingId, avail_id,campaign_id)
#define ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGN_DAILY_CAP(avail_id,campaign_id)  DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGN_DAILY_CAP(ATM_LoggingId, avail_id,campaign_id)
#define ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGN_SPACING_CAP(avail_id,campaign_id)  DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGN_SPACING_CAP(ATM_LoggingId, avail_id,campaign_id)
#define ATM_LOG_MIL_DYNAMIC_SPLICING_DURATION_MISMATCH(avail_id,instance_id)  DIAG_SMON_DYNAMIC_SPLICING_DURATION_MISMATCH(ATM_LoggingId, avail_id,instance_id)
#define ATM_LOG_MIL_DYNAMIC_SPLICING_FORMAT_MISMATCH(avail_id,instance_id)  DIAG_SMON_DYNAMIC_SPLICING_FORMAT_MISMATCH(ATM_LoggingId, avail_id,instance_id)

#define ATM_LOG_MIL_DYNAMIC_SPLICING_SELECTED_INSTANCE_INFO(avail_id,instance_id,campaign_id)  DIAG_SMON_DYNAMIC_SPLICING_SELECTED_INSTANCE_INFO(ATM_LoggingId,avail_id,instance_id,campaign_id)
#define ATM_LOG_MIL_DYNAMIC_SPLICING_ASSET_IMPRESSION_FLAG(avail_id,instance_id,value)  DIAG_SMON_DYNAMIC_SPLICING_ASSET_IMPRESSION_FLAG(ATM_LoggingId,avail_id,instance_id,value)
#define ATM_LOG_MIL_DYNAMIC_SPLICING_INACTIVITY_CAP_VALUE(box_type,inactivity_period)  DIAG_SMON_DYNAMIC_SPLICING_INACTIVITY_CAP_VALUE(ATM_LoggingId, box_type,inactivity_period)
#define ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGNS_HITTING_INACTIVITY(avail_id,num_campaigns_hitting_inactivity,inactivity_time)  DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGNS_HITTING_INACTIVITY(ATM_LoggingId, avail_id,num_campaigns_hitting_inactivity,inactivity_time)
#define ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGNS_OVER_HOUSEHOLD_CAP_PLAYBACK(num_campaigns_over_cap_playback)  DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGNS_OVER_HOUSEHOLD_CAP_PLAYBACK(ATM_LoggingId, num_campaigns_over_cap_playback)
#define ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGNS_OVER_DAILY_CAP_PLAYBACK(num_campaigns_over_cap_playback)  DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGNS_OVER_DAILY_CAP_PLAYBACK(ATM_LoggingId, num_campaigns_over_cap_playback)


#define	ATM_LOG_FATAL_0(fmt)									DIAG_LOG_FATAL(ATM_LoggingId, (fmt))
#define	ATM_LOG_FATAL_4(fmt,p1,p2,p3,p4)						DIAG_LOG_FATAL(ATM_LoggingId, ((fmt),(p1),(p2),(p3),(p4)))

#define ATM_LOG_FN_ENTRY()				DIAG_LOG_INFO(ATM_LoggingId, ("Enter"))
#define ATM_LOG_FN_EXIT(num_val) 		ATM_LOG_LOW_REPORT_2("Exit [return: %d/0x%X]", (num_val), (num_val))

#define GOTO_ATM_EXIT_LABEL				goto __ATM_EXIT_LABEL		/* for atm_debug.h use only */
#define ATM_EXIT_POINT					__ATM_EXIT_LABEL:


/* EOK may or may not be defined in errno.h */
#ifndef EOK
#define EOK             ( 0 )
#endif

#define ATM_CONFIG_DEBUG_ON

/*****************************************************************************/
#ifdef ATM_CONFIG_DEBUG_ON

#define ATM_DEBUG_DEFINE_FUNC(func)		DIAG_DECLARE_FUNCTION(#func);
#define ATM_DEBUG_DEFINE_TICK_TIME()	 struct timespec tDiagTickTime[2] = {{0,0},{0,0}};

#ifdef	ATMLIB_DEBUG_ASSERT_ABORT_ON
	#define ATM_ABORT_FUNC(text, file_name, line_num, expression)	ATM_Abort_With_Arg((text), (file_name), (line_num), (expression))
#else
	#define ATM_ABORT_FUNC(text, file_name, line_num, expression)	ATM_LOG_FATAL_4("%s %s %d %s\n", (text), (file_name), (line_num), (expression))
#endif /* ATMLIB_DEBUG_ASSERT_ABORT_ON */

#define ATM_ASSERT(expression)	\
    do { \
	if (!(expression)) { \
	    ATM_ABORT_FUNC("**** ATM_ASSERT failed on:", __FILE__,  __LINE__, #expression); \
	} \
    } while(0)

#define ATM_ASSERT_ZERO(message)	\
    do { \
	    ATM_ABORT_FUNC("**** ATM_ASSERT_ZERO failed on:", __FILE__,  __LINE__, (message)); \
    } while(0)

/*lint -e960 order of evaluation is not important */
#define ATM_XDEBUG_CHECK_P(p1,p2) \
    do { \
	if (!((p1) == (p2))) { \
	    ATM_LOG_ERROR_6("***** XDEBUG_CHECK_P %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int)(p1), (int)(p1), (int)(p2), (int)(p2)); \
	} \
    } while(0)
/*lint +e960 order of evaluation is not important */

#define ATM_XERR_GO(expression) \
    do { \
	if (!(expression)) { \
	    ATM_LOG_ERROR_1("**** XERR_GO: %s failed", #expression); \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)

#define ATM_XERR_GO_ZERO(msg) \
	do { \
	ATM_LOG_ERROR_1("**** XERR_GO: %s failed", (msg)); \
	ATM_XERR_GO(0); \
	} while(0)

#define ATM_XERR_GO_STR(expression, str, number) \
    do { \
	if (!(expression)) { \
    ATM_LOG_ERROR_3("**** XERR_GO: %s failed, %s [0x%x]", #expression, (str), (number)); \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)

#define ATM_XJMP_GO(expression) \
    do { \
	if (!(expression)) { \
	    ATM_LOG_LOW_REPORT_1("**** XJMP_GO: %s failed", #expression); \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)
/*lint -e960 order of evaluation is not important */
#define ATM_XERR_GO_P(p1,p2) \
    do { \
	if (!((p1) == (p2))) { \
	    ATM_LOG_ERROR_6("***** XERR_GO_P: %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)
/*lint +e960 order of evaluation is not important */

/*lint -e960 order of evaluation is not important */
#define ATM_XJMP_GO_P(p1,p2) \
    do { \
	if (!((p1) == (p2))) { \
	    ATM_LOG_LOW_REPORT_6("***** XJMP_GO_P: %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)
/*lint +e960 order of evaluation is not important */

#define ATM_XERR_GO_S(expression) \
    do { \
	if (!(expression)) { \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)
#define ATM_XJMP_GO_S(expression) ATM_XERR_GO_S(expression)
/*lint -e960 order of evaluation is not important */
#define ATM_XERR_CHECK_RAISE(expression,stat,err) \
    do { \
	if (!(expression)) { \
	    ATM_LOG_ERROR_1("**** XERR_CHECK_RAISE: %s failed", #expression); \
	    stat = (err); \
	    ATM_LOG_ERROR_2("**** XERR_CHECK_RAISE: Setting %s to %s", #stat, #err); \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)
/*lint +e960 order of evaluation is not important */

#define ATM_XERR_CHECK_RAISE_S(expression,stat,err) \
    do { \
	if (!(expression)) { \
	    (stat) = (err); \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)
/*lint -e960 order of evaluation is not important */
#define ATM_XERR_CHECK_RAISE_P(p1,p2,stat,err) \
    do { \
	if (!((p1) == (p2))) { \
	    ATM_LOG_LOW_REPORT_6("***** XERR_CHECK_RAISE_P: %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
	    stat = (err); \
	    ATM_LOG_ERROR_2("**** XERR_CHECK_RAISE: Setting %s to %s", #stat, #err); \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)
/*lint +e960 order of evaluation is not important */

#define ATM_XERR_AB(expression) \
    do { \
	if (!(expression)) { \
	    ATM_LOG_ERROR_1("**** XERR_AB: %s failed", #expression); \
	    ATM_ABORT_FUNC("**** XERR_AB failed!", __FILE__,  __LINE__, ""); \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)
/*lint -e960 order of evaluation is not important */
#define ATM_XERR_AB_P(p1,p2) \
    do { \
	if (!((p1) == (p2))) { \
	    ATM_LOG_ERROR_6("***** XERR_AB_P: %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
	    ATM_ABORT_FUNC("**** XERR_AB_P failed!", __FILE__,  __LINE__, ""); \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)
/*lint +e960 order of evaluation is not important */


 #ifdef	ATMLIB_DEBUG_ASSERT_ABORT_ON
/*===========================================================================*/
/** @brief print message text and abort execution
    @param[in] text			message text
    @param[in] file_name	__FILE__ macro at calling line
    @param[in] line_num		__LINE__ macro at calling line
    @param[in] expression	The expression that cause the abort
    @return does not return
*/
 void ATM_Abort_With_Arg(const char *text, char *file_name, int line_num, const char *expression);
/*===========================================================================*/
#endif	/* ATMLIB_DEBUG_ASSERT_ABORT_ON */

#else	/* ATM_CONFIG_DEBUG_ON */

#define ATM_DEBUG_DEFINE_FUNC(func)
#define ATM_DEBUG_DEFINE_TICK_TIME

#define ATM_ASSERT(expression)		((void) 0)
#define ATM_ASSERT_ZERO(message)	((void) 0)
#define ATM_XDEBUG_CHECK_P(p1,p2)	((void) 0)

#define ATM_XERR_GO(expression) \
    do { \
	if (!(expression)) { \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)

#define ATM_XERR_GO_STR(expression, str, number) \
    do { \
	if (!(expression)) { \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)

#define ATM_XERR_GO_P(p1,p2) \
    do { \
	if (!((p1) == (p2))) { \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)


#define ATM_XERR_GO_ZERO(msg) \
	do { \
	ATM_XERR_GO(0); \
	} while(0)

#define ATM_XERR_CHECK_RAISE(expression,stat,err) \
    do { \
	if (!(expression)) { \
	    (stat) = (err); \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)

#define ATM_XERR_CHECK_RAISE_P(p1,p2,stat,err) \
    do { \
	if (!((p1) == (p2))) { \
	    (stat) = (err); \
	    GOTO_ATM_EXIT_LABEL; \
	} \
    } while(0)

#define ATM_XJMP_GO(expression)						ATM_XERR_GO(expression)
#define ATM_XJMP_GO_P(p1,p2)						ATM_XERR_GO_P((p1),(p2))
#define ATM_XERR_GO_S(expression)					ATM_XERR_GO(expression)
#define ATM_XJMP_GO_S(expression)					ATM_XERR_GO_S(expression)
#define ATM_XERR_CHECK_RAISE_S(expression,stat,err)	ATM_XERR_CHECK_RAISE((expression),(stat),(err))
#define ATM_XERR_AB(expression)						ATM_XERR_GO(expression)
#define ATM_XERR_AB_P(p1,p2)						ATM_XERR_GO_P((p1),(p2))

#endif /* ATM_CONFIG_DEBUG_ON */

/*===========================================================================*/
/** @brief Init the ATM debug - call DIAG_LOG_RegisterTraceSegment
    @return does not return
*/
 void ATM_DEBUG_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Init the ATM debug - call DIAG_LOG_RegisterTraceSegment
    @return does not return
*/
 void ATM_DEBUG_Term(void);
/*===========================================================================*/


#ifdef __cplusplus
}
#endif

#endif /* ATM_DEBUG_H */


