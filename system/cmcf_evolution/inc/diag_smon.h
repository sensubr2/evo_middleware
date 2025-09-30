/** 
 *
 * @file 	 diag_smon.h
 *
 * Copyright (c) NDS Limited 2005-2008
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the license that you have entered into with NDS Limited.
 * Use of this material without an express license from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @brief	Milestones definitions for testing of NDS Dynamic and for
 * 			Smart monitoring of adsmart tests
 */

#ifndef _DIAG_SMON_H_
#define _DIAG_SMON_H_

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/

#include "system_common.h"
#include "diag_pmon.h"

#ifdef __cplusplus
extern "C" {
#endif


/* version 4.0 */

/**
 * @defgroup DIAG_SMON		DIAG_SMON : Diagnostics library API (Smart Monitor)
 */

/******************************************************************************/
/*** M A C R O S **************************************************************/
/******************************************************************************/

/**
 * @addtogroup DIAG_SMON
 *
 * This library provides methods to log @@PMON@@,traces into standard output or to route them via the Controller (a log server) whether it is running.
 *
 * A client which uses this library shall be able:
 *	- to format @@SMON@@,traces with helpful information,
 *	- to output @@SMON@@,traces into standard output or route them via the Controller.
 *
RULES :
  1) Entries may only be added by the responsible architect - these are NOT meant to be debug traces

  2) The implementation of every macro has the general forms of
		DIAG_SMON_LOG_MIL(diag_segment_id, ("@@SMON@@,type,class,operation,instance,arg1=,%u,arg2=,%u",arg1_val, arg2_val))
		type, class, operation - are fixed values defined by an architect, 
		the instance is a parameter to the macro, and the optional "arg" values are additonal parameters to the amcro if required. 

  3) Every macro should have an explict "instance" parameter and %u after the command name
     If this is unused for the moment then it shoudl be set to zer when the macro is called
	 Where the instance value is defined (i.e. media connection, session id ) then it should given the apporpriate name

  4) All command names must be unique

  5) All parameter names must be unique, and folllowed by a '='

  6) keep names as smalls as reasonable

  7) don't put any spaces into the format string

  8) use %u and not %d unless the value can have a negative value
 * @{
 */

#define ENABLE_SMARTMON 1

/**
* @def DIAG_SMON_DYNAMIC_PROFILE_PAM_RECEIVED
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* A new PAM has been recieved (via TMS)
*/
#define DIAG_SMON_DYNAMIC_PROFILE_PAM_RECEIVED(diag_segment_id,pam_version)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-pam-received,%u,d-pam-rcv-vrsn=,%u", pam_version,pam_version))


/**
* @def DIAG_SMON_DYNAMIC_PROFILE_PAM_NVRAM_WRITE_FAIL
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* A PAM can not be written to NVRAM (via TMS)
*/
#define DIAG_SMON_DYNAMIC_PROFILE_PAM_NVRAM_WRITE_FAILED(diag_segment_id,pam_version)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-pam-nvram-wrt,%u,d-pam-rcv-vrsn=,%u", pam_version,pam_version))

/**
* @def DIAG_SMON_DYNAMIC_PROFILE_PAM_NVRAM_READ_FAIL
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* A read from NVRAM failed(via TMS)
*/
#define DIAG_SMON_DYNAMIC_PROFILE_PAM_NVRAM_READ_FAILED(diag_segment_id,pam_version)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-pam-nvram_read,%u,d-pam-rcv-vrsn=,%u", pam_version,pam_version))

/**
* @def DIAG_SMON_DYNAMIC_PROFILE_PAM_PROCESSING_START
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] pam_length
* A PAM has been passed via TMS to ATM
*/
#define DIAG_SMON_DYNAMIC_PROFILE_PAM_PROCESSING_START(diag_segment_id,pam_length)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-pam-processing-start,0,d-pam-len=,%u", pam_length))

/**
* @def DIAG_SMON_DYNAMIC_PROFILE_PAM_VERSION_COMPARISON
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] pam_version
* @param[in] cachedPAMVersion
* Comparison of PAM from TMS compared to cached version
*/
#define DIAG_SMON_DYNAMIC_PROFILE_PAM_VERSION_COMPARISON(diag_segment_id,pam_version,cachedPAMVersion)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-pam-compare,0,d-pam-rcv-vrsn=,%u,d-pam-cache-vrsn=,%u", pam_version,cachedPAMVersion))

/**
* @def DIAG_SMON_DYNAMIC_PROFILE_TMS_PMT_ES_FOUND
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] tms_scan_count
* @param[in] tpid
* SIM TMS has tuned & found ES in PMT
*/
#define DIAG_SMON_DYNAMIC_PROFILE_TMS_PMT_ES_FOUND(diag_segment_id,tms_scan_count,tpid)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-tms-scan-pmt-es,%u,d-tpid=,0x%X", tms_scan_count, tpid))

/**
* @def DIAG_SMON_DYNAMIC_PROFILE_TMS_UNIQUE_ID_REQUEST
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] tms_scan_count
* @param[in] uniqueID
* SIM TMS is requesting scanning for uniqueID
*/
#define DIAG_SMON_DYNAMIC_PROFILE_TMS_UNIQUE_ID_REQUEST(diag_segment_id,tms_scan_count,uniqueID)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-tms-scan-req-uniqid,%u,d-tms-unqid-req=,0x%X", tms_scan_count, uniqueID))

/**
* @def DIAG_SMON_DYNAMIC_PROFILE_TMS_TABLE_ENTRY_REQUEST
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] tms_scan_count
* @param[in] tpid
* @param[in] sfm_req_handle
* SIM TMS table requests on tpid with listeners listed
*/
#define DIAG_SMON_DYNAMIC_PROFILE_TMS_TABLE_ENTRY_REQUEST(diag_segment_id,tms_scan_count,tpid,sfm_req_handle)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-tms-scan-entry-req,%u,d-tms-entry-req-tpid=,0x%X,d-tms-entry-req-req-hndl=,0x%X", tms_scan_count, tpid, sfm_req_handle))

/**
* @def DIAG_SMON_DYNAMIC_PROFILE_TMS_REPEATED_SECTION_DATA
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] tms_scan_count
* @param[in] crc
* @param[in] tms_req_handle
* SIM TMS detected same section data (CRC) on request handle as cached version
*/
#define DIAG_SMON_DYNAMIC_PROFILE_TMS_REPEATED_SECTION_DATA(diag_segment_id,tms_scan_count,crc,tms_req_handle)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-tms-scan-section-repeat,%u,d-sec-crc=,0x%X,d-tms-req-hndl=,0x%X", tms_scan_count, crc, tms_req_handle))

/**
* @def DIAG_SMON_DYNAMIC_PROFILE_TMS_NEW_SECTION_DATA
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] tms_scan_count
* @param[in] section_crc
* @param[in] section_len
* SIM TMS detected new section data
*/
#define DIAG_SMON_DYNAMIC_PROFILE_TMS_NEW_SECTION_DATA(diag_segment_id, tms_scan_count,section_crc, section_len)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-tms-scan-new-section,%u,d-sec-crc=,0x%X,d-sec_len=,%u", tms_scan_count, section_crc, section_len))

/**
* @def DIAG_SMON_DYNAMIC_PROFILE_SCMS_ID_FOUND
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] scms_id
* RNC detected scms_id from smartcard
*/
#define DIAG_SMON_DYNAMIC_PROFILE_SCMS_ID_FOUND(diag_segment_id,scms_id)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-rnc-get-scms-id,0,d-scms-id=,0x%X", scms_id))

/**
* @def DIAG_SMON_DYNAMIC_PROFILE_SCMS_ID_UNIQUE_ID_REGISTRATION
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] scms_id
* RNC registering for listener in SIM TMS with uniqueID (scms_id)
*/
#define DIAG_SMON_DYNAMIC_PROFILE_SCMS_ID_UNIQUE_ID_REGISTRATION(diag_segment_id,scms_id)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-rnc-tms-unqid-req,0,d-scms-id=,0x%X", scms_id))

/**
 * @def DIAG_SMON_DYNAMIC_RECORD_ASSET_REQUESTED
 *
 * @param[in] diag_segment_id Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] upid_arg
 *
 * Record asset requested
 */
#define DIAG_SMON_DYNAMIC_RECORD_ASSET_REQUESTED(diag_segment_id,counter, upid_arg) \
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-ASSET,d-book-asset-req,%u,d-book-asset-req-upid=,0x%X", counter, upid_arg))


/**
 * @def DIAG_SMON_DYNAMIC_PROFILE_MODULE_RECEIVED
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 *
 * Profile module (ADT and TPT) received
 */
#define DIAG_SMON_DYNAMIC_PROFILE_MODULE_RECEIVED(diag_segment_id, adt_version, tpt_version) \
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-prf-mod-recieved,%u,d-adt-vsn-strt=,%d,d-tpt-vsn-strt=,%d", \
            0, adt_version, tpt_version))

#define DIAG_PMON_DYNAMIC_PROFILE_MODULE_PROCESSED(diag_segment_id,adt_num_attribs, tpt_num, adt_version, tpt_version)/*obsolete*/

/**
* @def DIAG_SMON_DYNAMIC_PROFILE_ADT_PROCESSED
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] adt_num_entries
* @param[in] adt_version
* The ADT has been processed 
* Always follows DIAG_SMON_DYNAMIC_PROFILE_MODULE_RECEIVED
*/
#define DIAG_SMON_DYNAMIC_PROFILE_ADT_PROCESSED(diag_segment_id,adt_num_entries, adt_version) \
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-adt-processed,%u,d-adt-num-entries=,%u,d-adt-vrsn=,%u", \
            adt_version,adt_num_entries,adt_version))

/**
* @def DIAG_SMON_DYNAMIC_PROFILE_TPT_MODULE_PROCESSED
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] tpt_num_entries
* @param[in] tpt_version
* The TPT has been processed 
 * Always follows DIAG_SMON_DYNAMIC_PROFILE_MODULE_RECEIVED
*/
#define DIAG_SMON_DYNAMIC_PROFILE_TPT_PROCESSED(diag_segment_id,tpt_num_entries,tpt_version) \
           DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-tpt-processed,%u,d-tpt-num-entries=,%u,d-tpt-vrsn=,%u", \
            tpt_version,tpt_num_entries,tpt_version))

/**
* @def DIAG_SMON_DYNAMIC_PROFILE_PAM_STORE_ATRIB
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] pam_version
* @param[in] pam_atrib_id
* @param[in] pam_atrib_value
* @param[in] tpt_version
* The PAM contains the following value for a given atrribute
* A number of these may appear once per attribute in the PAM 
* Always between DIAG_SMON_DYNAMIC_PROFILE_PAM_RECEIVED and DIAG_SMON_DYNAMIC_PROFILE_PAM_PROCESSED
*/

#define DIAG_SMON_DYNAMIC_PROFILE_PAM_STORE_ATRIB(diag_segment_id,pam_version, pam_atrib_id, pam_atrib_value) \
DIAG_PMON_LOG_MIL(diag_segment_id,("@@SMON@@,trace,d-targeting,d-pam-store-atrib,0,d-pam-atrib-id=,%u,d-pam-atrib-val=,%u",\
                                          pam_atrib_id, pam_atrib_value))

/**
* @def DIAG_SMON_DYNAMIC_PROFILE_PAM_PROCESSED
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* The new PAM has been processed
*/
#define DIAG_SMON_DYNAMIC_PROFILE_PAM_PROCESSED(diag_segment_id,pam_version,num_attributes)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-targeting,d-pam-processed,%u,d-pam-proced-vrsn=,%u,d-pam-num-entries=,%u",pam_version,pam_version,num_attributes))										  

/**
* @def DIAG_SMON_DYNAMIC_SPLICING_SPLICEPOINT_TOOLATE
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] avail_id
* @param[in] ad_instance_id
* @param[in] campaign_id
* Logging if Out point was given too late
*/
#define DIAG_SMON_DYNAMIC_SPLICING_SPLICEPOINT_TOOLATE(diag_segment_id,avail_id,ad_instance_id,campaign_id)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,trace,d-splicing,d-splicepoint-toolate,%u,d-ad_instance_id=,%u,d-campaign_id=,%u",avail_id,ad_instance_id,campaign_id))
 /**
* @def DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGN_BLACKLISTED
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] avail_id
* @param[in] campaign_id
* Campaign Rejected with reason - Blacklisted
*/
#define DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGN_BLACKLISTED(diag_segment_id,avail_id,campaign_id)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-splicing,d-rejection-reason-blacklistedcampaign,%u,d-campaign_id=,%u",avail_id,campaign_id))
 /**
* @def DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGN_CLASHGROUP
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] avail_id
* @param[in] campaign_id
* Campaign Rejected with reason - Clash Group
*/
#define DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGN_CLASHGROUP(diag_segment_id,avail_id,campaign_id)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-splicing,d-rejection-reason-clashgroup,%u,d-campaign_id=,%u",avail_id,campaign_id))
/**
* @def DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGN_HOUSEHOLD_CAP
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] avail_id
* @param[in] campaign_id
* Campaign Rejected with reason - Capping/Household
*/
#define DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGN_HOUSEHOLD_CAP(diag_segment_id,avail_id,campaign_id)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-splicing,d-rejection-reason-household-capping,%u,d-campaign_id=,%u",avail_id,campaign_id))
/**
* @def DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGN_DAILY_CAP
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] avail_id
* @param[in] campaign_id
* Campaign Rejected with reason - Capping/Daily
*/
#define DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGN_DAILY_CAP(diag_segment_id,avail_id,campaign_id)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-splicing,d-rejection-reason-daily-capping,%u,d-campaign_id=,%u",avail_id,campaign_id))
/**
* @def DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGN_SPACING_CAP
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] avail_id
* @param[in] campaign_id
* Campaign Rejected with reason - Capping/SPACING
*/
#define DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGN_SPACING_CAP(diag_segment_id,avail_id,campaign_id)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-splicing,d-rejection-reason-spacing-capping,%u,d-campaign_id=,%u",avail_id,campaign_id))
/**
* @def DIAG_SMON_DYNAMIC_SPLICING_DURATION_MISMATCH
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] avail_id
* @param[in] instance_id
* Instance Rejected with reason - Duration Mismatch
*/
#define DIAG_SMON_DYNAMIC_SPLICING_DURATION_MISMATCH(diag_segment_id,avail_id,instance_id)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-splicing,d-rejection-reason-durationmismatch,%u,d-instance_id=,%u",avail_id,instance_id))
/* MANIFEST PROCESS LOGGING DEBUD/TRAIL BUILDS */ 

/**
 * @def DIAG_SMON_DYNAMIC_MANIFEST_START
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call. 
 * @param[in] counter    manifest precess instance number.
 * This macro is called when each manifest process is start.
 */
#define DIAG_SMON_DYNAMIC_MANIFEST_START(diag_segment_id, counter) \
        DIAG_PMON_LOG_MIL(diag_segment_id, \
        ("@@SMON@@,scenario,d-MANIFEST,d-manifest-start,%u", counter))

/**
 * @def DIAG_SMON_DYNAMIC_MANIFEST_CAMPAIGN_MODULE_START
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call. 
 * @param[in] module_version      Recevied Campain module version .
 * This macro is called when a each manifest module each module process start.
 */
#define DIAG_SMON_DYNAMIC_MANIFEST_CAMPAIGN_MODULE_START(diag_segment_id, module_version) \
        DIAG_PMON_LOG_MIL(diag_segment_id, \
        ("@@SMON@@,mark,d-MANIFEST,d-module-start,%u", module_version))

/**
 * @def DIAG_SMON_DYNAMIC_MANIFEST_CAMPAIGN_MODULE_END
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call. 
 * @param[in] module_version      Recevied Campain module version.
 * @param[in] num_cmpgns    Number of campaign in the Campaign Module
 * @param[in] num_sub_nor_cmpgns    Number of live and subtitute campaign to targeted for Subscriber Id .
  * @param[in] num_sub_child_cmpgns    Number of child campaign to targeted for Subscriber Id .
 * @param[in] num_parent_with_multi_sub_child_cmpgns    Number of parent campaign with multiple child campaign to targeted for Subscriber Id .
 * This macro is called when a each manifest module each module process start.
 */
#define DIAG_SMON_DYNAMIC_MANIFEST_CAMPAIGN_MODULE_END(diag_segment_id, module_version, num_cmpgns, num_sub_nor_cmpgns ,num_sub_child_cmpgns ,num_parent_with_multi_sub_child_cmpgns) \
        DIAG_PMON_LOG_MIL(diag_segment_id, \
        ("@@SMON@@,mark,d-MANIFEST,d-module-end,%u,d-total-num-cmpgn=%u,d-sub-total-normal-cmpgn=%u,d-sub-total-child-cmpgn=%u,d-total-parent-cmpgn-with-multi-sub-child=%u", module_version, num_cmpgns, num_sub_nor_cmpgns ,num_sub_child_cmpgns ,num_parent_with_multi_sub_child_cmpgns))

/**
 * @def DIAG_SMON_DYNAMIC_MANIFEST_MODULE_SUMMARY_START
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call. 
 * @param[in] counter      manifest precess instance number.
 * This macro is called when all cmp module process pass 1 complete.
 */
#define DIAG_SMON_DYNAMIC_MANIFEST_MODULE_SUMMARY_START(diag_segment_id,counter) \
        DIAG_PMON_LOG_MIL(diag_segment_id, \
        ("@@SMON@@,scenario,d-MANIFEST,d-manifest-summary-start,%u", counter))

/**
* @def DIAG_SMON_DYNAMIC_SPLICING_FORMAT_MISMATCH
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] avail_id
* @param[in] instance_id
* Instance Rejected with reason - Format Mismatch
*/
#define DIAG_SMON_DYNAMIC_SPLICING_FORMAT_MISMATCH(diag_segment_id,avail_id,instance_id)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-splicing,d-rejection-reason-formatmismatch,%u,d-instance_id=,%u",avail_id,instance_id))
/**
* @def DIAG_SMON_DYNAMIC_SPLICING_ASSET_IMPRESSION_FLAG
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] avail_id
* @param[in] instance_id
* Impression flag - asset is substituted or not
*/
#define DIAG_SMON_DYNAMIC_SPLICING_ASSET_IMPRESSION_FLAG(diag_segment_id,avail_id,instance_id,value)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-splicing,d-impressionflag,%u,d-instance_id=,%u,d-value=,%u",avail_id,instance_id,value))
/**
* @def DIAG_SMON_DYNAMIC_SPLICING_SELECTED_INSTANCE_INFO
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] avail_id
* @param[in] instance_id
* @param[in] campaign_id
* Selected Instance details
*/
#define DIAG_SMON_DYNAMIC_SPLICING_SELECTED_INSTANCE_INFO(diag_segment_id,avail_id,instance_id,campaign_id)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-splicing,d-selected-instance-info,%u,d-instance_id=,%u,d-campaign_id=,%u",avail_id,instance_id,campaign_id))
/**
* @def DIAG_SMON_DYNAMIC_SPLICING_UNEXPECTED_REJECTION_COUNT_FOR_SLOT
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] unexpected_rejection_count_for_slot
* Unexpected rejection reason count for slot - format mismatch,duration mismatch etc
*/
#define DIAG_SMON_DYNAMIC_SPLICING_UNEXPECTED_REJECTION_COUNT_FOR_SLOT(diag_segment_id,unexpected_rejection_count_for_slot)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-splicing,0,d-unexpected_rejection_count_for_slot=,%u",unexpected_rejection_count_for_slot))
/**
* @def DIAG_SMON_DYNAMIC_SPLICING_INACTIVITY_CAP_VALUE
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] box_type
* @param[in] inactivity_period
* Logging of inactivity cap value every time it changes (primary and secondary)
*/
#define DIAG_SMON_DYNAMIC_SPLICING_INACTIVITY_CAP_VALUE(diag_segment_id,box_type,inactivity_period)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-splicing,d-inactivitycap_value,0,d-box_type=,%u,d-inactivity_period=,%u",box_type,inactivity_period))
/**
* @def DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGNS_HITTING_INACTIVITY
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] avail_id
* @param[in] num_campaigns_hitting_inactivity
* @param[in] inactivity time
* Number of campaigns which hits the inactivity capping limit and end up not splicing
*/
#define DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGNS_HITTING_INACTIVITY(diag_segment_id,avail_id,num_campaigns_hitting_inactivity,inactivity_time)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-splicing,d-num_campaigns_hitting_inactivity,%u,d-count=,%u,d-inactivity_time=,%u",avail_id,num_campaigns_hitting_inactivity,inactivity_time))
/**
* @def DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGNS_OVER_HOUSEHOLD_CAP_PLAYBACK
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] num_campaigns_over_cap_playback
* Number of campaigns which goes over household cap during playback
*/
#define DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGNS_OVER_HOUSEHOLD_CAP_PLAYBACK(diag_segment_id,num_campaigns_over_cap_playback)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-splicing,d-num_campaigns_going_over_household_cap_due_to_playback,0,d-count=,%u",num_campaigns_over_cap_playback))
/**
* @def DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGNS_OVER_DAILY_CAP_PLAYBACK
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] num_campaigns_over_cap_playback
* Number of campaigns which goes over daily cap during playback
*/
#define DIAG_SMON_DYNAMIC_SPLICING_CAMPAIGNS_OVER_DAILY_CAP_PLAYBACK(diag_segment_id,num_campaigns_over_cap_playback)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-splicing,d-num_campaigns_going_over_daily_cap_due_to_playback,0,d-count=,%u",num_campaigns_over_cap_playback))
/**
* @def DIAG_SMON_DYNAMIC_VRM_JOB_START
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] job type
* @param[in] job handle
* Logging of VRM job start
*/
#define DIAG_SMON_DYNAMIC_VRM_JOB_START(diag_segment_id,job_type,job_handle)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-vrm_job,d-vrm_job_start,0x%x,d-job_type=,%s,d-job_handle=,0x%x",job_handle,job_type,job_handle))
/**
 * After SKEVT-B arrived when new booked has been created 
 * @def DIAG_SMON_DYNAMIC_MANIFEST_QUOTA_PROCESS
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call. 
 * @param[in] counter      manifest precess instance number.
 * @param[in] quota_id    campaign quota id.
 * @param[in] num_campaigns      Number of campaign in the Quota Id.
 * @param[in] num_assets    Number of assets in the Quota Id.
 * This macro is called when all cmp module process pass 1 complete.
 */
#define DIAG_SMON_DYNAMIC_MANIFEST_QUOTA_PROCESS(diag_segment_id, counter, quota_id, num_campaigns, num_assets) \
        DIAG_PMON_LOG_MIL(diag_segment_id, \
        ("@@SMON@@,mark,d-MANIFEST,d-manifest-quota,%u,d-quota-id[i]=%u,d-num-cmpgn[i]=%u,d-num-assets[i]=%u", counter, quota_id, num_campaigns, num_assets))

/**
 * @def DIAG_SMON_DYNAMIC_MANIFEST_MODULE_SUMMARY_END
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call. 
 * @param[in] counter      manifest precess instance number.
 * @param[in] num_ext_quota_flag    Number of extented quota set quota ids .
 * This macro is called when all cmp module process pass 1 complete.
 */
#define DIAG_SMON_DYNAMIC_MANIFEST_MODULE_SUMMARY_END(diag_segment_id, counter, num_ext_quota_flag) \
        DIAG_PMON_LOG_MIL(diag_segment_id, \
        ("@@SMON@@,report,d-MANIFEST,d-manifest-summary-end,%u,d-num-sub-cmpgn-ext-quota-flag=%u", counter, num_ext_quota_flag))

/**
 * @def DIAG_SMON_DYNAMIC_MANIFEST_PASS_2_PROCESS_START
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call. 
 * @param[in] counter      manifest precess instance number.
 * This macro is called when all cmp module process pass 2 start.
 */
#define DIAG_SMON_DYNAMIC_MANIFEST_PASS_2_PROCESS_START(diag_segment_id, counter) \
        DIAG_PMON_LOG_MIL(diag_segment_id, \
        ("@@SMON@@,mark,d-MANIFEST,d-manifest-p2-start,%u", counter))

/**
 * @def DIAG_SMON_DYNAMIC_MANIFEST_PASS_2_PROCESS_END
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call. 
 * @param[in] counter      manifest precess instance number.
 * @param[in] num_campaigns_accepted    Number of campaigns accepted in 2pass.
 * @param[in] num_assets_requested    Number of assets accepted in 2pass.
 * This macro is called when all cmp module process pass 2 complete.
 */
#define DIAG_SMON_DYNAMIC_MANIFEST_PASS_2_PROCESS_END(diag_segment_id, counter, num_campaigns_accepted, num_assets_requested) \
        DIAG_PMON_LOG_MIL(diag_segment_id, \
        ("@@SMON@@,mark,d-MANIFEST,d-manifest-p2-end,%u,d-num-cmpgn-accptd=%u,d-num-assets-req=%u", counter, num_campaigns_accepted, num_assets_requested))

/**
 * @def DIAG_SMON_DYNAMIC_MANIFEST_END
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call. 
 * @param[in] counter      manifest precess instance number.
 * @param[in] num_copy_rotation_campaigns    Number of  copy rotation campaigns in manifest.
 * @param[in] max_cr_instances      maximum assets present in copy roation campaing.
 * @param[in] num_child_campaigns    Number of child campaigns recevied per manifest.
 * This macro is called when a promo module downlaod is complete.
 */
#define DIAG_SMON_DYNAMIC_MANIFEST_END(diag_segment_id, counter, num_copy_rotation_campaigns, max_cr_instances, num_child_campaigns) \
        DIAG_PMON_LOG_MIL(diag_segment_id, \
        ("@@SMON@@,report,d-MANIFEST,d-manifest-end,%u,d-num-cr-cmpgn=%u,d-max-cr-instances=%u,d-num-child-cmpgn=%u", counter, num_copy_rotation_campaigns, max_cr_instances, num_child_campaigns))

/**
 * @def DIAG_SMON_DYNAMIC_MANIFEST_CR_METHOD_EXCEPTION
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call. 
 * @param[in] counter      manifest precess instance number.
 * @param[in] copy_rotation_method    error cr method invalid or blank or not supported.
 * This macro is called when a promo module downlaod is complete.
 */
#define DIAG_SMON_DYNAMIC_MANIFEST_CR_METHOD_EXCEPTION(diag_segment_id, counter, copy_rotation_method) \
        DIAG_PMON_LOG_MIL(diag_segment_id, \
        ("@@SMON@@,mark,d-MANIFEST,d-module-cr-exception,%u,d-cr-method=%u", counter,  copy_rotation_method))

/**
 * @def DIAG_SMON_DYNAMIC_MANIFEST_CR_DATE_TIME_EXCEPTION
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call. 
 * @param[in] counter      manifest precess instance number.
 * @param[in] cr_start_date_time    start time of date time cr.
 * @param[in] cr_end_date_time    end time of date time cr.
 * This macro is called when a promo module downlaod is complete.
 */
#define DIAG_SMON_DYNAMIC_MANIFEST_CR_DATE_TIME_EXCEPTION(diag_segment_id, counter, cr_start_date_time, cr_end_date_time ) \
        DIAG_PMON_LOG_MIL(diag_segment_id, \
        ("@@SMON@@,mark,d-MANIFEST,d-module-cr-exception,%u,d-cr-start-time=%u,d-cr-end-time=%u", counter, cr_start_date_time, cr_end_date_time))

/**
 * @def DIAG_SMON_DYNAMIC_MANIFEST_CR_NO_INSTANCE_EXCEPTION
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call. 
 * @param[in] counter      manifest precess instance number.
 * @param[in] num_cr_instances    no of assets present in cr.
 * This macro is called when a promo module downlaod is complete.
 */
#define DIAG_SMON_DYNAMIC_MANIFEST_CR_NO_INSTANCE_EXCEPTION(diag_segment_id, counter) \
        DIAG_PMON_LOG_MIL(diag_segment_id, \
        ("@@SMON@@,mark,d-MANIFEST,d-module-cr-exception-num-instance-zero,%u", counter))

/**
 * @def DIAG_SMON_DYNAMIC_MANIFEST_CR_NO_UNIQUE_ORDER
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call. 
 * @param[in] counter      manifest precess instance number.
 * @param[in] copy_rotation_method    copy rotation medhod .
 * @param[in] cr_order_value    unique order value.
 * This macro is called when each manifest process is complete.
 */
#define DIAG_SMON_DYNAMIC_MANIFEST_CR_NO_UNIQUE_ORDER(diag_segment_id, counter,copy_rotation_method, cr_order_value) \
  DIAG_PMON_LOG_MIL(diag_segment_id, \
        ("@@SMON@@,mark,d-MANIFEST,d-module-cr-exception,%u,d-cr-method=%u,d-cr-order-value=%u", counter,copy_rotation_method,cr_order_value))


/* ASSET REQUESTING PMON LOGS  */
/**
* @def DIAG_SMON_DYNAMIC_ASSET_TOT_REQUETSED
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] counter               ( instance )manifest version counter value
* @param[in] num_assets_required 
* when Manifest version updated all campaign has been processed 
* Always follows DIAG_SMON_DYNAMIC_ASSET_TOT_REQUETSED
*/
#define DIAG_SMON_DYNAMIC_ASSET_TOT_REQUETSED(diag_segment_id,counter,num_assets_required) \
           DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-ASSET,d-asset-required,%u,d-total-num-assets-required=%u",counter, num_assets_required) )

/**
* @def DIAG_SMON_DYNAMIC_ASSET_NEW_UPID_BOOKED
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] counter                ( instance ) SKEVT-B arrival counter value
* @param[in] new_asset_upid

 * Always follows DIAG_SMON_DYNAMIC_ASSET_NEW_UPID_BOOKED
*/
#define DIAG_SMON_DYNAMIC_ASSET_NEW_UPID_BOOKED(diag_segment_id,counter,new_asset_upid) \
           DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-ASSET,d-asset-booked,%u,d-new-asset-booked=0x%X",counter, new_asset_upid ))

/**
* @def DIAG_SMON_DYNAMIC_SKEVT_NEW_METADATA_VERSION
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] counter                ( instance ) SKEVT-B arrival counter value
* @param[in] module_version     SKEVT Module metadata new version number

 * Always follows DIAG_SMON_DYNAMIC_SKEVT_NEW_METADATA_VERSION
*/
#define DIAG_SMON_DYNAMIC_SKEVT_NEW_METADATA_VERSION(diag_segment_id,counter,module_version) \
           DIAG_PMON_LOG_MIL(diag_segment_id, ("@@SMON@@,mark,d-ASSET,d-skevt-change,%u,d-module-version=%u",counter, module_version ))

/**
* @def DIAG_SMON_DYNAMIC_ASSET_TOT_BOOKED
*
* @param[in] diag_segment_id        Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] counter                ( instance ) SKEVT-B arrival counter value
* @param[in] num_new_assets_booked  new booking job created
* @param[in] num_assets_rebooked    which assets already having booking id but state is not recorded 
* End of SBM local instance memory upids booking has been processed 
* Always follows DIAG_SMON_DYNAMIC_ASSET_TOT_BOOKED
*/
#define DIAG_SMON_DYNAMIC_ASSET_TOT_BOOKED(diag_segment_id,counter,num_new_assets_booked,num_assets_rebooked) \
           DIAG_PMON_LOG_MIL(diag_segment_id,("@@SMON@@,mark,d-ASSET,d-asset-booked,%u,d-total-num-new-assets-booked=%u,d-total-num-assets-rebooked=%u",counter, num_new_assets_booked,num_assets_rebooked ) )
/**
* @def SMARTMON_DYNAMIC_ASSET_ACQUIRED_UPID
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] counter               ( instance )manifest version counter value
* @param[in] acquired_asset_upid
* When SMB notification received for asset downloaded   
 * Always follows SMARTMON_DYNAMIC_ASSET_ACQUIRED_UPID
*/
#define DIAG_SMON_DYNAMIC_ASSET_ACQUIRED_UPID(diag_segment_id,counter,acquired_asset_upid) \
           DIAG_PMON_LOG_MIL(diag_segment_id,("@@SMON@@,mark,d-ASSET,d-asset-acquired,%u,d-asset-acquired=0x%X",counter, acquired_asset_upid) )
 

/**
* @def SMARTMON_DYNAMIC_ASSET_TOT_ACQUIRED
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] counter                 ( instance ) SKEVT-B arrival counter value
* @param[in] num_assets_acquired
* End of SBM local instance memory upids asset record status has been processed 
 * Always follows SMARTMON_DYNAMIC_ASSET_TOT_ACQUIRED
*/
#define DIAG_SMON_DYNAMIC_ASSET_TOT_ACQUIRED(diag_segment_id,counter,num_assets_acquired) \
           DIAG_PMON_LOG_MIL(diag_segment_id,("@@SMON@@,mark,d-ASSET,d-asset-acquired,%u,d-total-num-assets-acquired=%u",counter, num_assets_acquired) )
 

#ifdef __cplusplus
    }
#endif


#endif /* _DIAG_SMON_H_ */

