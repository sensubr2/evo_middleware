/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.


\*****************************************************************************/

#ifndef DIAG_SMARTMON_H
#define DIAG_SMARTMON_H

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "nds/xstd.h"
#include "diag_log.h"
#include "diag_pmon.h"
#include "systemtime.h"

#ifdef __cplusplus
extern          "C" {
#endif

#ifdef __cplusplus
}
#endif

/*****************************************************************************\
\Logging Function Declarations
\*****************************************************************************/
void SMARTMON_DYNAMIC_PROFILE_PAM_RECEIVED(uint32_t LoggingId,uint32_t pam_version);
void SMARTMON_DYNAMIC_PROFILE_PAM_PROCESSING_START(uint32_t LoggingId, uint32_t pam_length);
void SMARTMON_DYNAMIC_PROFILE_PAM_VERSION_COMPARISON(uint32_t LoggingId, uint32_t pam_version, uint32_t cachedPamVersion);
void SMARTMON_DYNAMIC_PROFILE_PAM_NVRAM_WRITE_FAILED(uint32_t LoggingId,uint32_t pam_version);
void SMARTMON_DYNAMIC_PROFILE_PAM_NVRAM_READ_FAILED(uint32_t LoggingId,uint32_t pam_version);
void SMARTMON_DYNAMIC_PROFILE_TMS_PMT_ES_FOUND(uint32_t LoggingId,uint32_t tms_scan_count,uint32_t tpid);
void SMARTMON_DYNAMIC_PROFILE_TMS_UNIQUE_ID_REQUEST(uint32_t LoggingId,uint32_t tms_scan_count,uint32_t uniqueID);
void SMARTMON_DYNAMIC_PROFILE_TMS_TABLE_ENTRY_REQUEST(uint32_t LoggingId,uint32_t tms_scan_count,uint32_t tpid,uint32_t sfm_req_handle);
void SMARTMON_DYNAMIC_PROFILE_TMS_REPEATED_SECTION_DATA(uint32_t LoggingId,uint32_t tms_scan_count,uint32_t crc,uint32_t tms_req_handle);
void SMARTMON_DYNAMIC_PROFILE_TMS_NEW_SECTION_DATA(uint32_t LoggingId,uint32_t tms_scan_count,uint32_t section_crc,uint32_t section_len);
void SMARTMON_DYNAMIC_PROFILE_SCMS_ID_FOUND(uint32_t LoggingId, uint32_t scms_id);
void SMARTMON_DYNAMIC_PROFILE_SCMS_ID_UNIQUE_ID_REGISTRATION(uint32_t LoggingId, uint32_t scms_id);
void SMARTMON_DYNAMIC_RECORD_ASSET_REQUESTED(uint32_t LoggingId, uint32_t counter,uint32_t upid);
void SMARTMON_DYNAMIC_PROFILE_MODULE_RECEIVED(uint32_t LoggingId,uint32_t adt_version,uint32_t tpt_version);
void SMARTMON_DYNAMIC_PROFILE_ADT_PROCESSED(uint32_t LoggingId,uint32_t adt_num_entries,uint32_t adt_version);
void SMARTMON_DYNAMIC_PROFILE_TPT_PROCESSED(uint32_t LoggingId,uint32_t tpt_num_entries,uint32_t tpt_version);
void SMARTMON_DYNAMIC_PROFILE_PAM_STORE_ATRIB(uint32_t LoggingId,uint32_t pam_version ,uint32_t attribute_id,uint32_t val);
void SMARTMON_DYNAMIC_PROFILE_PAM_PROCESSED(uint32_t LoggingId,uint32_t pam_version,uint32_t num_attributes);

void SMARTMON_DYNAMIC_SPLICING_SPLICEPOINT_TOOLATE(uint32_t LoggingId,uint32_t ad_avail_id,uint32_t ad_instance_id,uint32_t campaign_id);
void SMARTMON_DYNAMIC_SPLICING_CAMPAIGN_BLACKLISTED(uint32_t LoggingId,uint32_t avail_id,uint32_t campaign_id);
void SMARTMON_DYNAMIC_SPLICING_CAMPAIGN_CLASHGROUP(uint32_t LoggingId,uint32_t avail_id,uint32_t campaign_id);
void SMARTMON_DYNAMIC_SPLICING_CAMPAIGN_HOUSEHOLD_CAP(uint32_t LoggingId,uint32_t avail_id,uint32_t campaign_id);
void SMARTMON_DYNAMIC_SPLICING_CAMPAIGN_DAILY_CAP(uint32_t LoggingId,uint32_t avail_id,uint32_t campaign_id);
void SMARTMON_DYNAMIC_SPLICING_CAMPAIGN_SPACING_CAP(uint32_t LoggingId,uint32_t avail_id, uint32_t campaign_id);
void SMARTMON_DYNAMIC_SPLICING_DURATION_MISMATCH(uint32_t LoggingId,uint32_t avail_id,uint32_t instance_id);
void SMARTMON_DYNAMIC_SPLICING_FORMAT_MISMATCH(uint32_t LoggingId,uint32_t avail_id,uint32_t instance_id);
void SMARTMON_DYNAMIC_SPLICING_ASSET_IMPRESSION_FLAG(uint32_t LoggingId,uint32_t ad_avail_id,uint32_t instance_id,uint32_t value);
void SMARTMON_DYNAMIC_SPLICING_SELECTED_INSTANCE_INFO(uint32_t LoggingId,uint32_t avail_id,uint32_t instance_id,uint32_t campaign_id);
void SMARTMON_DYNAMIC_MANIFEST_START(uint32_t LoggingId, uint32_t counter) ;
void SMARTMON_DYNAMIC_MANIFEST_CAMPAIGN_MODULE_START(uint32_t LoggingId, uint32_t module_version) ;
void SMARTMON_DYNAMIC_MANIFEST_CAMPAIGN_MODULE_END(uint32_t LoggingId, uint32_t module_version, int num_cmpgns, int num_sub_nor_cmpgns ,int num_sub_child_cmpgns ,int num_parent_with_multi_sub_child_cmpgns);
void SMARTMON_DYNAMIC_MANIFEST_MODULE_SUMMARY_START(uint32_t LoggingId,uint32_t counter) ;
void SMARTMON_DYNAMIC_MANIFEST_QUOTA_PROCESS(uint32_t LoggingId, uint32_t counter, uint8_t quota_id, uint16_t num_campaigns, uint16_t num_assets) ;
void SMARTMON_DYNAMIC_MANIFEST_MODULE_SUMMARY_END(uint32_t LoggingId, uint32_t counter, uint8_t num_ext_quota_flag) ;
void SMARTMON_DYNAMIC_MANIFEST_PASS_2_PROCESS_START(uint32_t LoggingId, uint32_t counter) ;
void SMARTMON_DYNAMIC_MANIFEST_PASS_2_PROCESS_END(uint32_t LoggingId, uint32_t counter, int num_campaigns_accepted, int num_assets_requested) ;
void SMARTMON_DYNAMIC_MANIFEST_END(uint32_t LoggingId, uint32_t counter, uint8_t num_copy_rotation_campaigns, uint8_t max_cr_instances, uint8_t num_child_campaigns) ;
void SMARTMON_DYNAMIC_MANIFEST_CR_METHOD_EXCEPTION(uint32_t LoggingId, uint32_t counter, uint8_t copy_rotation_method);
void SMARTMON_DYNAMIC_MANIFEST_CR_DATE_TIME_EXCEPTION(uint32_t LoggingId, uint32_t counter, SYSTEMTIME_TIMEDATE cr_start_date_time, SYSTEMTIME_TIMEDATE cr_end_date_time ) ;
void SMARTMON_DYNAMIC_MANIFEST_CR_NO_INSTANCE_EXCEPTION(uint32_t LoggingId, uint32_t counter);
void SMARTMON_DYNAMIC_MANIFEST_CR_NO_UNIQUE_ORDER(uint32_t LoggingId, uint32_t counter, uint8_t copy_rotation_method, uint8_t cr_order_value);

void SMARTMON_DYNAMIC_SPLICING_UNEXPECTED_REJECTION_COUNT_FOR_SLOT(uint32_t LoggingId,uint32_t unexpected_rejection_count_for_slot);
void SMARTMON_DYNAMIC_SPLICING_INACTIVITY_CAP_VALUE(uint32_t LoggingId,uint32_t box_type,uint16_t inactivity_period);
void SMARTMON_DYNAMIC_SPLICING_CAMPAIGNS_HITTING_INACTIVITY(uint32_t LoggingId,uint32_t avail_id,uint32_t num_campaigns_hitting_inactivity,uint32_t inactivity_time);
void SMARTMON_DYNAMIC_SPLICING_CAMPAIGNS_OVER_HOUSEHOLD_CAP_PLAYBACK(uint32_t LoggingId,uint32_t num_campaigns_over_cap_playback);
void SMARTMON_DYNAMIC_SPLICING_CAMPAIGNS_OVER_DAILY_CAP_PLAYBACK(uint32_t LoggingId,uint32_t num_campaigns_over_cap_playback);
void SMARTMON_DYNAMIC_VRM_JOB_START(uint32_t LoggingId,char* job_type,uint32_t job_handle);
/* Asset Request Logging Function Declarations */
void SMARTMON_DYNAMIC_ASSET_TOT_REQUETSED(uint32_t LoggingId,uint32_t counter,uint32_t num_assets_required);
void SMARTMON_DYNAMIC_ASSET_NEW_UPID_BOOKED(uint32_t LoggingId,uint32_t counter,uint32_t new_asset_upid);
void SMARTMON_DYNAMIC_SKEVT_NEW_METADATA_VERSION(uint32_t LoggingId,uint32_t counter,uint32_t module_version);
void SMARTMON_DYNAMIC_ASSET_TOT_BOOKED(uint32_t LoggingId,uint32_t counter,uint32_t num_new_assets_booked,uint32_t num_assets_rebooked);
void SMARTMON_DYNAMIC_ASSET_ACQUIRED_UPID(uint32_t LoggingId,uint32_t counter,uint32_t acquired_asset_upid);
void SMARTMON_DYNAMIC_ASSET_TOT_ACQUIRED(uint32_t LoggingId,uint32_t counter,uint32_t num_assets_acquired);
#endif
