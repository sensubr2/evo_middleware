/** 
 *
 * @file 	 diag_pmon.h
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
 * 			Performance tests
 */

#ifndef _DIAG_PMON_H_
#define _DIAG_PMON_H_

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/

#include "system_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/* version 4.0 */

/**
 * @defgroup DIAG_PMON		DIAG_PMON : Diagnostics library API (Performance Monitor)
 */

/******************************************************************************/
/*** M A C R O S **************************************************************/
/******************************************************************************/

/**
 * @addtogroup DIAG_PMON
 *
 * This library provides methods to log @@PMON@@,traces into standard output or to route them via the Controller (a log server) whether it is running.
 *
 * A client which uses this library shall be able:
 *	- to format @@PMON@@,traces with helpful information,
 *	- to output @@PMON@@,traces into standard output or route them via the Controller.
 *
RULES :
  1) Entries may only be added by the responsible architect - these are NOT meant to be debug traces

  2) The implementation of every macro has the general forms of
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,type,class,operation,instance,arg1=,%u,arg2=,%u",arg1_val, arg2_val))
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

#define DIAG_PMON_MAJOR_VERSION     (6) /* to be incremented when a major change has been made to this file such as addition of an entire new set of milestone, or a non backward compatible change */
#define DIAG_PMON_MINOR_VERSION    (10) /* to be incremented by one for every change in the .h, or to zero when the major version is changed, apart from comments etc. */

#define DIAG_PMON_ID         (5)

/** @brief Status returned when an action is successfully performed */
#define DIAG_PMON_STATUS_SUCCESS SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_PMON_ID, SEVERITY_NONE, DIAG_CMN_E_SUCCESS)

/** @brief Status returned when an internal failure occurs */
#define DIAG_PMON_STATUS_FAILURE SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_PMON_ID, SEVERITY_SEVERE, DIAG_CMN_E_INTERNAL)

#ifdef PMON_DIAG_VIA_SERIAL
/* the following definitions (DIAG_PMON_LogToSerial,DIAG_PMON_LOG_TO_SERIAL,DIAG_PMON_LOG_MIL) are for internal use. Client is assumed not to call them directly */
void DIAG_PMON_LogToSerial(const char* fmt, ...);
#define DIAG_PMON_LOG_TO_SERIAL(buf) DIAG_PMON_LogToSerial buf
#else
#define DIAG_PMON_LOG_TO_SERIAL(buf) ((void)(0))
#endif

/* when changing this, make sure to also change DIAG_PMON_LOG_MIL_OPT !! */
#define DIAG_PMON_LOG_MIL(diag_segment_id,buf) do { DIAG_PMON_LOG_TO_SERIAL(buf); DIAG_LOG_MIL(diag_segment_id, buf);} while (0)

/*
 * OPTional PMON logging, for more verbose output.
 *
 * Supported configuartions:
 *
 *   The basic principles are:
 *    - can't have OPT but not non-OPT
 *    - if OPT goes to serial, it also goes to DIAG (unless DIAG is completely off)
 *
 *
 *       non-OPT    |      OPT            How to achieve ("debug/non-debug" : whether or not DIAG_MIL is output;
 *                  |                                     "---"             : option not supported)
 *                  |
 *    DIAG   SERIAL |  DIAG   SERIAL
 *                  |
 *     N       N    |   N      N          non-debug
 *     Y       N    |   N      N          debug
 *     N       Y    |   N      N          non-debug, PMON_DIAG_VIA_SERIAL
 *     Y       Y    |   N      N          debug, PMON_DIAG_VIA_SERIAL
 *    
 *     N       N    |   Y      N          ---
 *     Y       N    |   Y      N          debug, DIAG_PMON_OPT_TO_DIAG
 *     N       Y    |   Y      N          ---
 *     Y       Y    |   Y      N          debug, PMON_DIAG_VIA_SERIAL, DIAG_PMON_OPT_TO_DIAG
 *    
 *     N       N    |   N      Y          ---
 *     Y       N    |   N      Y          ---
 *     N       Y    |   N      Y          non-debug, PMON_DIAG_VIA_SERIAL, DIAG_PMON_OPT_TO_SERIAL
 *     Y       Y    |   N      Y          ---
 *    
 *     N       N    |   Y      Y          ---
 *     Y       N    |   Y      Y          ---
 *     N       Y    |   Y      Y          ---
 *     Y       Y    |   Y      Y          debug, PMON_DIAG_VIA_SERIAL, DIAG_PMON_OPT_TO_DIAG, DIAG_PMON_OPT_TO_SERIAL
 *                                                                     \____________________________________________/
 *                                                                                           |
 *                                                                                 DIAG_PMON_OPT_FULL
 */

#ifdef DIAG_PMON_OPT_OVERIDE
#warning "DIAG_PMON_OPT_OVERIDE is obsolete! Defining DIAG_PMON_OPT_FULL (the new functional equivalent of the old OVERIDE). Please change your makefiles!"
#define DIAG_PMON_OPT_FULL
#endif

#ifdef DIAG_PMON_OPT_FULL
#define DIAG_PMON_OPT_TO_DIAG
#define DIAG_PMON_OPT_TO_SERIAL
#endif /* DIAG_PMON_OPT_FULL */

#if defined(DIAG_PMON_OPT_TO_SERIAL) && (!defined(DIAG_PMON_OPT_TO_DIAG)) && (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
#error "Can't define DIAG_PMON_OPT_TO_SERIAL but not DIAG_PMON_OPT_TO_DIAG except in DIAG_RELEASE mode"
#endif

#if defined(DIAG_PMON_OPT_TO_SERIAL)
#define DIAG_PMON_LOG_MIL_OPT DIAG_PMON_LOG_MIL
#elif defined(DIAG_PMON_OPT_TO_DIAG)
#define DIAG_PMON_LOG_MIL_OPT DIAG_LOG_MIL
#else
#define DIAG_PMON_LOG_MIL_OPT(id, msg) ((void) (0))
#endif

#define DIAG_PMON_DYNAMIC_SESSION_STATE_NO_SESSION       "d-session-none"        /* the job is being run without AMS session*/
#define DIAG_PMON_DYNAMIC_SESSION_STATE_SESSION_STANDBY  "d-session-standby"     /* the job will be run with a Dynamic - but not yet */
#define DIAG_PMON_DYNAMIC_SESSION_STATE_SESSION_ENABLED  "d-session-enabled"     /*the job is being run with AMS session*/

/**
* @def DIAG_PMON_LOG_OVERFLOW
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
*
* SPC : called by the component that outputs the PMON output if it can't output the data because of buffer overflow
*/
#define DIAG_PMON_LOG_OVERFLOW(diag_segment_id) \
      DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,exception,pmon,OVERFLOW,overflow"))

/******************************************************************************/
/*** P U B L I C  A P I *******************************************************/
/******************************************************************************/

/**
 * @brief Initialize PMON - This API must be called by a client before any other PMON API's are used
 *
 * @retval  #DIAG_PMON_STATUS_SUCCESS		This function always returns SUCCESS (even if it fails).
 */

SYSTEM_STATUS DIAG_PMON_Init(void);


/**
 * @brief Terminate PMON
 *
 * @retval  #DIAG_PMON_STATUS_SUCCESS		PMON successfully terminated.
 * @retval  #DIAG_PMON_STATUS_FAILURE   	Failure to terminate PMON
 */

SYSTEM_STATUS DIAG_PMON_Term(void);

/*
 * to be called once on boot.
*/
#define DIAG_PMON_START(diag_segment_id, proc_id) \
    DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,pmon,pmon-start,%u,pmon-mjr-vsn=,%u,pmon-mnr-vsn=,%u,process_id=,%u", 0, DIAG_PMON_MAJOR_VERSION, DIAG_PMON_MINOR_VERSION,proc_id))

/**
 * @def DIAG_PMON_DYNAMIC_SCTE35_RULE
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session_id		Session id between vrm and asm
 * @param[in] avail_id			SCTE-35 avail id.
 * @param[in] size				SCTE-35 size.
 *
 */
#define DIAG_PMON_DYNAMIC_SCTE35_RULE(diag_segment_id, session_id, avail_id, size_bytes) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-splicing,scte35-rule,%u,scte35-avail-id=,%u,scte35-bytes=,%u",session_id,avail_id,size_bytes))

/**
 * @def DIAG_PMON_DYNAMIC_SCTE_SPLICE_MSG
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session_id		Session id.
 * @param[in] avail_id			SCTE-35 avail id.
 *
 * ASM, 1, SCTE-35 Splice_def captured.
 */
#define DIAG_PMON_DYNAMIC_SCTE_SPLICE_MSG(diag_segment_id, session_id, avail_id) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-splicing,scte35-splcmsg,%u,scte35-splcmsg-avail-id=,%u",session_id,avail_id))

/**
 * @def DIAG_PMON_DYNAMIC_SPLICE_INDEX
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session_id		Session id.
 * @param[in] packet_x64		Splice index packet. 64 bit.
 * @param[in] time_ms_x64		Splice index time. in ms. 64 bit.
 *
 * ASM, 3, splice count down captured by ASM (record only).
 */
#define DIAG_PMON_DYNAMIC_SPLICE_INDEX(diag_segment_id, session_id, packet_x64, time_ms_x64) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-splicing,splice-index,%u,splcindx-pkt=,%u,splcindx-ms=,%u",\
		session_id, (xint64_t_low)(&packet_x64), (xint64_t_low)(&time_ms_x64)))

/**
 * @def DIAG_PMON_DYNAMIC_START_RULE_EVAL
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session_id		Session id between asm and atm
 * 
 *
 * ASM sent ATM a rule for processing.
 */
#define DIAG_PMON_DYNAMIC_START_RULE_EVAL(diag_segment_id, session_id) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-splicing,rule-eval-start,%u",session_id))



/**
* @def DIAG_PMON_DYNAMIC_RULE_EVAL_CHOSEN 
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] session_id            Session id between asm and atm. 
 * @param[in] upid_arg              Chosen asset upid
* @param[in] camapign_arg          Chosen campaign 
 * @param[in] duration_Msec         The duration of the asset (and campaign) in milli seconds
* @param[in] result_number         A number that represents the number of SAs chosen so far (i.e. counts the number of calls to this macro since the most recent DIAG_PMON_DYNAMIC_START_RULE_EVAL) e.g. 1,2,3 etc.
*
* This macro is called for each SA that is chosen for this rule evaluation. 
* This is useful where multiple SAs are chosen for a single slot
*/
#define DIAG_PMON_DYNAMIC_RULE_EVAL_CHOSEN(diag_segment_id, session_id, upid_arg, camapign_arg, duration_Msec, result_number)    \
      DIAG_PMON_LOG_MIL(diag_segment_id, (												 \
	"@@PMON@@,trace,d-splicing,rule-eval-chosen,%u,d-chosen-upid=,%u,d-chosen-cmpgn,%u,d-chosen-Msec=,%u,d-chosen-count=,%u",\
	session_id, upid_arg, camapign_arg, duration_Msec, result_number))


/**
* @def DIAG_ DIAG_PMON_DYNAMIC_END_RULE_EVAL_1
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] session_id            Session id between asm and atm. 
 * @param[in] upid_arg              Chosen asset upid -- or -1 if nothing was chosen
* @param[in] camapign_arg          Chosen campaign -- or -1 if nothing was chosen
*
* Rule avaluation completed.
* upid_arg has a value of zero in the case of a mirror segment
*/

#define DIAG_PMON_DYNAMIC_END_RULE_EVAL_1(diag_segment_id, session_id, upid_arg, camapign_arg) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-splicing,rule-eval-end,%u,d-chosen-upid=,%u,d-chosen-cmpgn=,%u",\
	session_id, upid_arg, camapign_arg))


/**
OBSOLETE
 */
#define DIAG_PMON_DYNAMIC_END_RULE_EVAL(diag_segment_id, session_id, upid_arg) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-splicing,rule-eval-end,OBSOLETE,d-chosen-upid=,%u",upid_arg))

/**
 * @def DIAG_PMON_DYNAMIC_LIVE_PLAYLIST_UPDATE
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session 			ASM session iD .
 * 
 */

#define DIAG_PMON_DYNAMIC_LIVE_PLAYLIST_UPDATE(diag_segment_id, session, from_item, to_item) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-splicing,d-pl-live-update,%u,d-live-from=,%u,d-live-to=,%u",\
			session,from_item, to_item))

#define DIAG_PMON_DYNAMIC_FETCH_AVAILABLE(diag_segment_id, session, item_id, status_z) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-splicing,d-pl-fetched,%u,pl-fetch-id=,%u,pl-fetch-status=,%u",session, item_id, status_z))

#define DIAG_PMON_DYNAMIC_NEW_ITEM_AVAILABLE(diag_segment_id, session, item_id, _status) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-splicing,d-pl-new-item,%u,pl-new-item-id=,%u,pl-new-item-status=,%u",session, item_id, _status))

/* obsolete */
/*#define DIAG_PMON_DYNAMIC_PLAYLIST_UPDATED(diag_segment_id, session, from_item, to_item)*/
#define DIAG_PMON_DYNAMIC_PLAYLIST_UPDATED(diag_segment_id, session)

	
/**
 * @def DIAG_PMON_DYNAMIC_START_LOOKAHEAD_MODE
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 *
 * start lookahead mode
 */
#define DIAG_PMON_DYNAMIC_START_LOOKAHEAD_MODE(diag_segment_id, session) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-splicing,d-lookahead-on,%u",session))

/**
 * @def DIAG_PMON_DYNAMIC_STOP_LOOKAHEAD_MODE
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 *
 * stop lookahead mode
 */
#define DIAG_PMON_DYNAMIC_STOP_LOOKAHEAD_MODE(diag_segment_id,session) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-splicing,d-lookahead-off,%u",session))

/**
 * @def DIAG_PMON_DYNAMIC_SPLICE_DEF
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] main_asset_mc		media connection of the main asset
 * @param[in] from_media_conn	From media connection handle.
 * @param[in] to_media_conn		To media connection handle.
 * @param[in] from_region		From region
 * @param[in] to_region			To region.
 *
 */


#define DIAG_PMON_DYNAMIC_SPLICE_DEF(diag_segment_id, main_asset_mc, from_media_conn, to_media_conn, from_region, to_region) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-splicing,d-splc-def,%u,dsdef-from-mc=,%u,dsdef-to-mc=,%u,dsdef-from-rgn=,%u,dsdef-to-rgn=,%u", \
		main_asset_mc,from_media_conn, to_media_conn, from_region, to_region))



/**
 * @def DIAG_PMON_DYNAMIC_MANIFEST_ARRIVED
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 *
 */
#define DIAG_PMON_DYNAMIC_MANIFEST_ARRIVED(diag_segment_id) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-targeting,d-manifest-start,%u",0))

/**
 * @def DIAG_PMON_DYNAMIC_MANIFEST_PROCESSED
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] selected			Number of selected campaigns
 * @param[in] total				Number of total campaigns
 * @param[in] assets_booked		Number of booked assets
 * @param[in] assets_deleted	Number of deleted assets
 *
 * Manifest Process done
 */
#define DIAG_PMON_DYNAMIC_MANIFEST_PROCESSED(diag_segment_id, selected, total, assets_booked, assets_deleted) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-targeting,d-manifest-end,%u,d-mnfst-cmpgns-slctd=,%u,d-mnfst-cmpgns-ttl=,%u,d-mnfst-assets-booked=,%u,d-mnfst-assets-deleted=,%u", \
			0, selected, total, assets_booked, assets_deleted))

#define DIAG_PMON_DYNAMIC_PROFILE_CA_ATRIB_REGION_BIT_UPDATE(diag_segment_id)\
        DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-targeting,d-prfl-ca-atrib-rgn,%u", 0))

#define DIAG_PMON_DYNAMIC_PROFILE_CA_ATRIB_SERVICE_UPDATE(diag_segment_id)\
        DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-targeting,d-prfl-ca-atrib-svc,%u", 0))

/**
 * @def DIAG_PMON_DYNAMIC_PROFILE_MODULE_RECEIVED
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 *
 * Profile module (ADT and TPT) received
 */
#define DIAG_PMON_DYNAMIC_PROFILE_MODULE_RECEIVED(diag_segment_id, adt_version, tpt_version) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-targeting,d-prf-mod-recieved,%u,d-adt-vsn-strt=,%d,d-tpt-vsn-strt=,%d", \
		0, adt_version, tpt_version))


#define DIAG_PMON_DYNAMIC_PROFILE_MODULE_PROCESSED(diag_segment_id,adt_num_attribs, tpt_num, adt_version, tpt_version)/*obsolete*/

/**
* @def DIAG_PMON_DYNAMIC_PROFILE_ADT_PROCESSED
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] adt_num_entries
* @param[in] adt_version
* The ADT has been processed 
* Always follows DIAG_PMON_DYNAMIC_PROFILE_MODULE_RECEIVED
*/
#define DIAG_PMON_DYNAMIC_PROFILE_ADT_PROCESSED(diag_segment_id,adt_num_entries, adt_version) \
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-targeting,d-adt-processed,%u,d-adt-num-entries=,%u,d-adt-vrsn=,%u", \
            adt_version,adt_num_entries,adt_version))

/**
* @def DIAG_PMON_DYNAMIC_PROFILE_TPT_MODULE_PROCESSED
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] tpt_num_entries
* @param[in] tpt_version
* The TPT has been processed 
 * Always follows DIAG_PMON_DYNAMIC_PROFILE_MODULE_RECEIVED
*/
#define DIAG_PMON_DYNAMIC_PROFILE_TPT_PROCESSED(diag_segment_id,tpt_num_entries,tpt_version) \
           DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-targeting,d-tpt-processed,%u,d-tpt-num-entries=,%u,d-tpt-vrsn=,%u", \
            tpt_version,tpt_num_entries,tpt_version))


/**
 * @def DIAG_PMON_DYNAMIC_PROFILE_PAM_UPDATE
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * The PAM has been updated (via TMS)
 */
#define DIAG_PMON_DYNAMIC_PROFILE_PAM_UPDATE(diag_segment_id)/*obsolete*/

/**
* @def DIAG_PMON_DYNAMIC_PROFILE_PAM_RECEIVED
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* A new PAM has been recieved (via TMS)
*/
#define DIAG_PMON_DYNAMIC_PROFILE_PAM_RECEIVED(diag_segment_id,pam_version)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-targeting,d-pam-received,%u,d-pam-rcv-vrsn=,%u", pam_version,pam_version))

/**
* @def DIAG_PMON_DYNAMIC_PROFILE_PAM_STORE_ATRIB
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] pam_version
* @param[in] pam_atrib_id
* @param[in] pam_atrib_value
* @param[in] tpt_version
* The PAM contains the following value for a given atrribute
* A number of these may appear once per attribute in the PAM 
* Always between DIAG_PMON_DYNAMIC_PROFILE_PAM_RECEIVED and DIAG_PMON_DYNAMIC_PROFILE_PAM_PROCESSED
* @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
*/

#define DIAG_PMON_DYNAMIC_PROFILE_PAM_STORE_ATRIB(diag_segment_id,pam_version, pam_atrib_id, pam_atrib_value) \
DIAG_PMON_LOG_MIL_OPT(diag_segment_id,("@@PMON@@,trace,d-targeting,d-pam-store-atrib,0,d-pam-atrib-id=,%u,d-pam-atrib-val=,%u",\
                                          pam_atrib_id, pam_atrib_value))


/**
* @def DIAG_PMON_DYNAMIC_PROFILE_PAM_PROCESSED
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* The new PAM has been processed
*/
#define DIAG_PMON_DYNAMIC_PROFILE_PAM_PROCESSED(diag_segment_id,pam_version,num_attributes)\
            DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-targeting,d-pam-processed,%u,d-pam-proced-vrsn=,%u,d-pam-num-entries=,%u",pam_version,pam_version,num_attributes))


#define DIAG_PMON_DYNAMIC_CA_ATRIB_PROCESSED(diag_segment_id) /* OBSOLETE */
#define DIAG_PMON_DYNAMIC_CA_ATRIB_RECIEVED(diag_segment_id) /*OBSOLETE*/


/**
 * @def DIAG_PMON_DYNAMIC_RECORD_ASSET_REQUESTED
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] upid_arg				upid_arg.
 *
 * Record asset requested
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_DYNAMIC_RECORD_ASSET_REQUESTED(diag_segment_id, upid_arg) \
		DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace,d-targeting,d-book-asset-req,%u,d-book-asset-req-upid=,%u", upid_arg, upid_arg))

/**
 * @def DIAG_PMON_DYNAMIC_RECORD_ASSET_BOOKED
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] upid_arg				UPID.
 *
 * Record asset booked,@@PMON@@,mark,targeting,upid-book-start,UPID
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_DYNAMIC_RECORD_ASSET_BOOKED(diag_segment_id, upid_arg) \
		DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace,d-targeting,d-book-asset,%u,d-book-asset-upid=,%u", upid_arg,upid_arg))

/**
 * @def DIAG_PMON_DYNAMIC_RECORD_ASSET_BOOKED_1
 *
 * @param[in] diag_segment_id Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] prog_id         prog_id.
 * @param[in] upid_arg        UPID.
 *
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_DYNAMIC_RECORD_ASSET_BOOKED_1(diag_segment_id,prog_id, upid_arg) \
                DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace,d-asset-booked-upid,%u,prog_id=,%u",upid_arg,prog_id))

/* OBSOLETE */
#define DIAG_PMON_DYNAMIC_RECORD_ASSET_COMPLETED(diag_segment_id, upid_arg) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,d-targeting,d-rec-asset-end,OBSOLETE"))


/**
 * @def DIAG_PMON_DYNAMIC_RECORD_ASSET_COMPLETED_1
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] upid_arg			UPID.
 * @param[in] cat_handle        a handle to the catalog item
 * Record asset Complete,@@PMON@@,mark,targeting,upid-book-end,UPID
 */
#define DIAG_PMON_DYNAMIC_RECORD_ASSET_COMPLETED_1(diag_segment_id, upid_arg, cat_handle) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,d-targeting,d-rec-asset-end,%u,d-rec-asset-upid=,%u,d-rec-asset-handle=,%u", upid_arg, upid_arg, cat_handle))

/**
 * @def DIAG_PMON_DYNAMIC_RECORD_ASSET_BOOKING_REMOVED
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] prog_id            prog_id.
 * @param[in] upid_arg           UPID.
 *
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_DYNAMIC_RECORD_ASSET_BOOKING_REMOVED(diag_segment_id,prog_id, upid_arg) \
                DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace,d-asset-booking-deleted-upid,%u,deleted prog_id=,%u",upid_arg,prog_id))

/**
 * @def DIAG_PMON_DYNAMIC_RECORD_ASSET_DOWNLOAD_FAILED
 *
 * @param[in] diag_segment_id        Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] prog_id                prog_id.
 * @param[in] upid_arg               UPID.
 * @param[in] status                 Event record status.
 *
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_DYNAMIC_RECORD_ASSET_DOWNLOAD_FAILED(diag_segment_id,prog_id, upid_arg, status) \
                DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace,d-asset-download-failed-upid,%u, prog_id=,%u, event_status=,%u",upid_arg,prog_id,status))

/**
 * @def DIAG_PMON_DYNAMIC_RECORD_ASSET_CANCELLED
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] upid_arg           UPID.
 *
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_DYNAMIC_RECORD_ASSET_CANCELLED(diag_segment_id, upid_arg) \
                DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace,d-asset-cancelled-upid,%u",upid_arg))


/**
 * @def DIAG_PMON_PROCESS_EVENT
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] event              event.
 *
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_PROCESS_EVENT(diag_segment_id, event) \
                DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace, process event #%s",event))

/**
 * @def DIAG_PMON_SCHEDULE_NOT_AVAILABLE
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] upid               UPID.
 *
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_SCHEDULE_NOT_AVAILABLE(diag_segment_id, upid_or_grp_id) \
                DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace, Schedule Not available for Upid/GroupId #%u",upid_or_grp_id))

/**
 * @def DIAG_PMON_POST_MESSAGE_BOOKING
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] msg                msg.
 *
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_POST_MESSAGE_BOOKING(diag_segment_id, msg) \
                DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace, %s",msg))

/**
 * @def DIAG_PMON_BOOKING_REQUEST
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] msg.
 * @param[in] event_id.
 * @param[in] service_id.
 * @param[in] ts_id.
 * @param[in] network_id.
 * @param[in] upid.
 * @param[in] start_time.
 * @param[in] duration.
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_BOOKING_REQUEST(diag_segment_id,event_id,service_id,ts_id,network_id,upid,start_time,duration) \
                DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace,Request-to-Book EvtId[0x%X]ServiceId[0x%X]TSId[0x%X]ONId[0x%X]Upid[%u]ST[%u]duration[%u]",event_id,service_id,ts_id,network_id,upid,start_time,duration))


/**
 * @def DIAG_PMON_DYNAMIC_ASSET_RECORD_STARTED
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] prog_id            program id
 * @param[in] xcon               xconnection id
 * @param[in] type_str           failure/success string
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_RECORD_START(diag_segment_id, prog_id,xcon,type_str) \
      DIAG_PMON_LOG_MIL_OPT(diag_segment_id,("@@PMON@@,bdl,bdl-record-start,progid,%u,xcon,%d,record-start-result=,%s",\
      prog_id, xcon,type_str))

/**
 * @def DIAG_PMON_RECORD_STATE
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] prog_id            program id
 * @param[in] type_str           record states
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_RECORD_STATE(diag_segment_id, prog_id,type_str) \
      DIAG_PMON_LOG_MIL_OPT(diag_segment_id,("@@PMON@@,bdl,bdl-record-stage,progid,%u,state=,%s",\
      prog_id, type_str))

/**
 * @def DIAG_PMON_EVENT_STATE
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] prog_id            program id
 * @param[in] type_str           event states
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_EVENT_STATE(diag_segment_id, prog_id,type_str) \
      DIAG_PMON_LOG_MIL_OPT(diag_segment_id,("@@PMON@@,bdl,bdl-event-status,progid,%u,state=,%s",\
      prog_id, type_str))

/**
 * @def DIAG_PMON_CHUNK_STATE
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] handle             cnpmon handle
 * @param[in] chunkid            chunk id
 * @param[in] type_str           download state of the chunk
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_CHUNK_STATE(diag_segment_id,handle,chunkid,type_str) \
      DIAG_PMON_LOG_MIL_OPT(diag_segment_id,("@@PMON@@,bdl,bdl-chunk-state,handle,%d,chunkid,%u,bdl-chunk-state,%s,",\
      handle,chunkid, type_str))

/**
 * @def DIAG_PMON_CHUNKSTAT_SESSION_OPEN
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] handle             cnpmon handle
 * @param[in] path               path of the chunk file
 * @param[in] name               file name
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_CHUNKSTAT_SESSION_OPEN(diag_segment_id,handle,path,name) \
      DIAG_PMON_LOG_MIL_OPT(diag_segment_id,("@@PMON@@,bdl,bdl-chunk-file-open,handle,%d,file=,%s\\%s,",\
      handle,path,name))

/**
 * @def DIAG_PMON_CE_LOADER_STATE
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] prog_id            program id
 * @param[in] type_str           loader state
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_CE_LOADER_STATE(diag_segment_id,progid,type_str) \
      DIAG_PMON_LOG_MIL_OPT(diag_segment_id,("@@PMON@@,bdl,bdl-ce-state,progid,%u,bdl-ce-state,%s,",\
      progid, type_str))

/**
 * @def DIAG_PMON_BOOKING_DELETE_REQUEST
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] upid               upid.
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_BOOKING_DELETE_REQUEST(diag_segment_id,upid) \
                DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace,Download failed requesting to delete booking for Upid[%u]",upid))

/**
 * @def DIAG_PMON_PROCESS_SA_EVENT
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] event              event.
 *
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_PROCESS_SA_EVENT(diag_segment_id, event) \
                DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace, process event #%s",event))

/**
 * @def DIAG_PMON_POST_MESSAGE_SA
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] msg                msg.
 *
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_POST_MESSAGE_SA(diag_segment_id, msg) \
                DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace, %s",msg))

/**
 * @def DIAG_PMON_CLIENT_NAME
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] client_name        client_name.
 *
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_CLIENT_NAME(diag_segment_id, client_name) \
                DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace, Client name = %s",client_name))

/**
 * @def DIAG_PMON_NOTIFY_SUCCESS_SA
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] service_key        service_key.
 * @param[in] avail_id           avail_id.
 * @param[in] campaign_id        campaign_id.
 * @param[in] content_instance_id AdInstanceID.
 * @param[in] time_offset        time_offset.
 *
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_NOTIFY_SUCCESS_SA(diag_segment_id,service_key,avail_id,campaign_id,content_instance_id,time_offset) \
      DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace, NOTIFY SUCCESS SA service_key=%d, avail_id=%d, campaign_id=%d, content_instance_id=%d, time_offset=%d",\
      service_key,avail_id,campaign_id,content_instance_id,time_offset))

/**
 * @def DIAG_PMON_NOTIFY_FAILURE_SA
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] service_key        service_key.
 * @param[in] avail_id           avail_id.
 * @param[in] failure_reason     failure_reason.
 * @param[in] time_offset        time_offset.
 *
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_NOTIFY_FAILURE_SA(diag_segment_id,service_key,avail_id,failure_reason,time_offset) \
      DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace, NOTIFY FAILURE SA service_key=%d, avail_id=%d, failure_reason=%d, time_offset=%d",service_key,avail_id,failure_reason,time_offset))

#define DIAG_PMON_DYNAMIC_BLACKLIST_UPDATE(diag_segment_id,version) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-targeting,d-blacklist-update,%u,d-blklist-vsn=,0",version))


/**
 * @def DIAG_PMON_DYNAMIC_LIVE_SUBST_SESSION_START
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session			Substitution session to be started
 *
 */
#define DIAG_PMON_DYNAMIC_LIVE_SUBST_SESSION_START(diag_segment_id, session) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,scenario,d-splicing,d-live-start,%u", session))


/**
 * @def DIAG_PMON_DYNAMIC_LIVE_SUBST_SESSION_STOP
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session			Substitution session to be started
 *
 */
#define DIAG_PMON_DYNAMIC_LIVE_SUBST_SESSION_STOP(diag_segment_id, session) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,scenario,d-splicing,d-live-end,%u", session))

/**
 * @def DIAG_PMON_DYNAMIC_PLAY_SUBST_SESSION_START
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session			Substitution session to be started
 *
 */
#define DIAG_PMON_DYNAMIC_PLAY_SUBST_SESSION_START(diag_segment_id, session) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,scenario,d-splicing,d-play-start,%u", session))

/**
 * @def DIAG_PMON_DYNAMIC_PLAY_SUBST_SESSION_STOP
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session			Substitution session to be started
 *
 * End play substitution session,scenario,d-splicing,d-play-end,session
 */
#define DIAG_PMON_DYNAMIC_PLAY_SUBST_SESSION_STOP(diag_segment_id, session) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,scenario,d-splicing,d-play-end,%u", session))

/**
 * @def DIAG_PMON_DYNAMIC_RB_SUBST_SESSION_START
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session			Substitution session to be started
 *
 * Start review buffer substitution session,scenario,d-splicing,d-rb-start,session
 */
#define DIAG_PMON_DYNAMIC_RB_RECORD_SUBST_SESSION_START(diag_segment_id, session) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,scenario,d-splicing,d-rb-rec-start,%u", session))

/**
 * @def DIAG_PMON_DYNAMIC_RB_SUBST_SESSION_STOP
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session			Substitution session to be started
 *
 */
#define DIAG_PMON_DYNAMIC_RB_RECORD_SUBST_SESSION_STOP(diag_segment_id, session) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,scenario,d-splicing,d-rb-rec-end,%u", session))

/**
 * @def DIAG_PMON_DYNAMIC_RB_SUBST_SESSION_START
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session			Substitution session to be started
 *
 * Start review buffer substitution session,scenario,d-splicing,d-rb-start,session
 */
#define DIAG_PMON_DYNAMIC_RB_PLAY_SUBST_SESSION_START(diag_segment_id, session) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,scenario,d-splicing,d-rb-play-start,%u", session))

/**
 * @def DIAG_PMON_DYNAMIC_RB_SUBST_SESSION_STOP
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session			Substitution session to be started
 *
 */
#define DIAG_PMON_DYNAMIC_RB_PLAY_SUBST_SESSION_STOP(diag_segment_id, session) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,scenario,d-splicing,d-rb-play-end,%u", session))

/**
 * @def DIAG_PMON_DYNAMIC_RECORD_SUBST_SESSION_START
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session			Substitution session to be started
 *
 */
#define DIAG_PMON_DYNAMIC_RECORD_SUBST_SESSION_START(diag_segment_id, session) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,scenario,d-splicing,d-rec-start,%u", session))

/**
 * @def DIAG_PMON_DYNAMIC_RECORD_SUBST_SESSION_STOP
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session			Substitution session to be started
 *
 */
#define DIAG_PMON_DYNAMIC_RECORD_SUBST_SESSION_STOP(diag_segment_id, session) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,scenario,splicing,d-rec-end,%u", session))



/**
 * @def DIAG_PMON_DYNAMIC_RECORD_STORE_SPLICE_INFO
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session			Substitution session.
 * @param[in] time_msec_x64		Time in msec. 64 bit.
 * @param[in] packet_x64		Packet. 64 bit
 *
 */
#define DIAG_PMON_DYNAMIC_RECORD_STORE_SPLICE_INFO(diag_segment_id, session, time_msec_x64, packet_x64)\
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,d-splicing,d-store-splc-info,%u,d-store-msec=,%u,d-store-pkt=,%u",\
		session, (xint64_t_low)(&time_msec_x64), (xint64_t_low)(&packet_x64)))


/**
 * @def DIAG_PMON_DYNAMIC_READ_SPLICE_INFO_UPDATE
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session			Substitution session.
 *
 */
#define DIAG_PMON_DYNAMIC_READ_SPLICE_INFO_UPDATE(diag_segment_id, session)\
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,d-splicing,d-read-splc-update,%u",session))


/*
* Slice events are passed in the following chain
* MSM -> VRM -> ASM -> ATM -> UAM
* These are represented by the following milestoned 
* DIAG_PMON_DYNAMIC_SPLICER_EVENT is for the call from MSM to VRM
* DIAG_PMON_DYNAMIC_REPORT_PLAYLIST_ITEM_EVENT is for the call from VRM to ASM
* DIAG_PMON_DYNAMIC_SUBST_ITEM_EVENT( ) is the call from ASM to ATM
*
*/

#define DIAG_PMON_DYNAMIC_SPLICER_EVENT_START_DISPLAY	"start-display"
#define DIAG_PMON_DYNAMIC_SPLICER_EVENT_STOP_DISPLAY	"stop-display"
#define DIAG_PMON_DYNAMIC_SPLICER_EVENT_SET_POSITION	"set-position"
#define DIAG_PMON_DYNAMIC_SPLICER_EVENT_SPLICED			"spliced"
#define DIAG_PMON_DYNAMIC_SPLICER_EVENT_SET_SPEED		"set-speed"
#define DIAG_PMON_DYNAMIC_SPLICER_EVENT_MISSED			"missed"
#define DIAG_PMON_DYNAMIC_SPLICER_EVENT_TOO_LATE		"too-late"

/**
 * @def DIAG_PMON_DYNAMIC_SPLICER_EVENT
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] type_str			switch point type. as a string from one of the above constants
 * @param[in] from_mcon			From media connection.
 * @param[in] to_mcom			To media connection.
 * @param[in] from_reg			From region.
 * @param[in] to_reg			To region.
	previously called DIAG_PMON_DYNAMIC_SPLICE_EVENT with type given as integer
 */
#define DIAG_PMON_DYNAMIC_SPLICER_EVENT(diag_segment_id, main_mc, type_str, from_mcon, to_mcon, from_region, to_region) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,d-splicing,d-splicer-ev,%u,d-switch-typ=,%s,d-splcr-from-mcon=,%u,d-splcr-to-mcon=,%u,d-splcr-from-rgn=,%u,d-splcr-to-rgn=,%u",\
		main_mc,type_str, from_mcon, to_mcon, from_region, to_region))

/* OBSOLETE */
#define DIAG_PMON_DYNAMIC_SPLICE_EVENT(diag_segment_id, mediacon, type)
/* OBSOLETE */
#define DIAG_PMON_DYNAMIC_SWITCHED(diag_segment_id, session, type, from_mcon, to_mcon, from_region, to_region) \

 /* values for call to DIAG_PMON_DYNAMIC_REPORT_PLAYLIST_ITEM_EVENT */
#define DIAG_PMON_DYNAMIC_REPORT_PLAYLIST_ITEM_EVENT_START_DISPLAY 	"d-rprt-itm-start-dsply"
#define DIAG_PMON_DYNAMIC_REPORT_PLAYLIST_ITEM_EVENT_STOP_DISPLAY 	"d-rprt-itm-stop-dsply"
#define DIAG_PMON_DYNAMIC_REPORT_PLAYLIST_ITEM_EVENT_SET_SPEED 		"d-rprt-itm-chng-speed"
#define DIAG_PMON_DYNAMIC_REPORT_PLAYLIST_ITEM_EVENT_SKIPPED		"d-rprt-itm-skipped"
/**
 * @def DIAG_PMON_DYNAMIC_REPORT_ITEM_EVENT
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] asm_session		Substitution session
 * @param[in] item_id			playlist item id
 * @param[in] ev_type_str		one of the 	DIAG_PMON_DYNAMIC_REPORT_ITEM_EVENT.. above
 * @param[in] offset_ms_x64		offset position in vfile (ms) units. 64 bit.
 * @param[in] speed				speed 1000 = 1x, 2000 = 2x, -1000 = reverse 1x
 * VRM report to ASM that an item event has happened 
*/
#define DIAG_PMON_DYNAMIC_REPORT_PLAYLIST_ITEM_EVENT(diag_segment_id, asm_session, type_str, item_id,  offset_ms_x64, speed)\
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,d-splicing,d-rprt-pl-item-event,%u,d-rprt-item-typ=,%s,d-rprt-item-id=,%u,d-rprt-item-pos-ms=,%u,d-rprt-item-spd=,%i", \
		asm_session,type_str,item_id, (xint64_t_low)(&offset_ms_x64),speed))
		
		
/* values for call to DIAG_PMON_DYNAMIC_SUBST_ITEM_EVENT */
#define DIAG_PMON_DYNAMIC_SUBST_ITEM_START_DISPLAY 	"d-rprt-start-display"
#define DIAG_PMON_DYNAMIC_SUBST_ITEM_STOP_DISPLAY 	"d-rprt-stop-display"
#define DIAG_PMON_DYNAMIC_SUBST_ITEM_SET_SPEED 		"d-rprt-chng-speed"
#define DIAG_PMON_DYNAMIC_SUBST_ITEM_SKIPPED        "d-rprt-skipped"

/**
 * @def DIAG_PMON_DYNAMIC_SUBST_ITEM_EVENT
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] asm_session		Substitution session to be started
 * @param[in] avail_id		The avail_id for this slot	
 * @param[in] campaign_id		The campaign_id	
 * @param[in] item_upid			The upid of the item
 * @param[in] ev_type_str		one of the 	DIAG_PMON_DYNAMIC_SUBST_ITEM_EVENT.. above
 * @param[in] offset_ms_x64		offset position in vfile (ms) units. 60 bit
 * @param[in] speed				speed 1000 = 1x, 2000 = 2x, -1000 = reverse 1x
 *
 * ASM has reported a Splicing event to ATM
 */
#define DIAG_PMON_DYNAMIC_SUBST_ITEM_EVENT(diag_segment_id, asm_session,avail_id,_campaign_id,item_upid, ev_type_str, offset_ms_x64, speed)\
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,d-splicing,d-subst-ev,%u,d-avail_id=,%u,d-campaign_id=,%u,d-subst-ev-upid=,%u,d-subst-ev-typ,%s,d-subst-ev-pos-ms=,%u,d-subst-ev=,%u", \
		asm_session,avail_id,_campaign_id,item_upid,ev_type_str,(xint64_t_low)(&offset_ms_x64),speed))






#define DIAG_PMON_DYNAMIC_STRATEGY_START(diag_segment_id,session_id,decision_bits) \
		DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,trace,d-splicing,d-subst-strategy,%u,d-strategy=,%x",session_id,decision_bits))

#define DIAG_PMON_DYNAMIC_START_RESYNC(diag_segment_id,session_id) \
		DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,trace,d-splicing,d-subst-resync,%u",session_id))

/**
  * @def DIAG_PMON_DYNAMIC_START_ENABLED_VAL
  *
  * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
  *
  */
 #define DIAG_PMON_DYNAMIC_START_ENABLED_VAL(diag_segment_id, instance, is_enabled) \
                                 DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,d-splicing,d-is-enabled-val,%u,d-enabled-val",instance, is_enabled))


/**
  * @def DIAG_PMON_DYNAMIC_ENABLED
  *
  * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
  *
  */
 #define DIAG_PMON_DYNAMIC_ENABLED(diag_segment_id, instance) \
                                 DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-splicing,d-enabled,%u",instance))



/**
  * @def DIAG_PMON_DYNAMIC_DISABLED
  *
  * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
  *
  */
 #define DIAG_PMON_DYNAMIC_DISABLED(diag_segment_id, instance) \
                                 DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-splicing,d-disabled,%u",instance))

 /**
	* @def DIAG_PMON_DYNAMIC_SESSION_STATE
	*
	* @param[in] diag_segment_id  Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
	* @param[in] context		  VRM job handle for LIVE jobs and RECORD handle for record jobs 
	* @param[in] state_str		  current state
	* @param[in] in_bouquet 	  Indicates if a service is in or out of bouquet
	* @param[in] has_replacement  Indicates whether the service has or replacement service
	* @param[in] is_dtt 		  Indicates if the service is a DTT service
	*
	*/
#define DIAG_PMON_DYNAMIC_SESSION_STATE(diag_segment_id, context, state_str, in_bouquet, has_replacement, is_dtt) \
				  DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,d-splicing,d-session-state,%u,d-session-state=,%s,in-bouquet=,%u,has-replacement=,%u,is-dtt=,%u", context,state_str,in_bouquet,has_replacement,is_dtt))

/**
 * @def DIAG_PMON_DYNAMIC_CAMPAIGN_INFO_1
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] collectionId
 * @param[in] startDateTime_sec
 * @param[in] endDateTime_sec
 * @param[in] upid_arg
 * Called when a campaign has been selected - DONT 
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */

#define DIAG_PMON_DYNAMIC_CAMPAIGN_INFO_1(diag_segment_id, collectionId, startDateTime_sec, endDateTime_sec, upid_arg) \
		DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace,d-targeting,d-campaign-info1,%u,d-start-sec=,%u,d-end-sec=,%u,d-cmp-upid=,%u",\
								collectionId, startDateTime_sec, endDateTime_sec, upid_arg))


/**
 * @def DIAG_PMON_DYNAMIC_CAMPAIGN_INFO_2
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] maxImpressionsInTimePeriod
 * @param[in] timePeriodInDays
 * @param[in] maxImpressions
 * @param[in] separation_minutes
 * Called when a campaign has been selected
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_DYNAMIC_CAMPAIGN_INFO_2(diag_segment_id, collectionId, maxImpressionsInTimePeriod, timePeriodInDays, maxImpressions, separation_minutes) \
		DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace,d-targeting,d-campaign-info2,%u,d-max-impr-periods=,%u,d-period-in-days=,%u,d-max-impressions=,%u,d-separation_min=,%u",\
								collectionId, maxImpressionsInTimePeriod, timePeriodInDays, maxImpressions, separation_minutes))

/**
 * @def DIAG_PMON_DYNAMIC_CAMPAIGN_REJECTED
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] collectionId
 * @param[in] tptId
 * Called when a campaign has been rejected
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_DYNAMIC_CAMPAIGN_REJECTED(diag_segment_id, collectionId, tptId) \
		DIAG_PMON_LOG_MIL_OPT(diag_segment_id, ("@@PMON@@,trace,d-targeting,d-campaign-reject,%u,d-cmpgn-rjct-colid=,%u,d-cmpgn-rjct-tptid=,%u",0,\
								collectionId, tptId))


/*In TBD where it decides to actually delete a dynamic asset */
/**
 * @def DIAG_PMON_DYNAMIC_SA_DELETED
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] upid_arg
 * Called when a campaign has been selected
 */
 /*obsolete*/
#define DIAG_PMON_DYNAMIC_SA_DELETED(diag_segment_id,upid_arg)

/**
 * @def DIAG_PMON_DYNAMIC_DAILY_CAP_UPDATE
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] campaign_id
 * @param[in] new_value    the new caping value - not supported currently
 * announces that the daily cap has been updated and provides the current value 
 */
#define DIAG_PMON_DYNAMIC_DAILY_CAP_UPDATE(diag_segment_id, campaign_id, new_value)\
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,d-splicing,d-daily-cap,%u,d-daily-cap-val=,%i",campaign_id, new_value))

/**
 * @def DIAG_PMON_DYNAMIC_HOUSEHOLD_CAP_UPDATE
*
* @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] new_value    the new caping value - not supported currently
* announces that the household cap has been updated and provides the new value 
* Called when the household cap is incremented due to a substitutution state report 
*/
#define DIAG_PMON_DYNAMIC_HOUSEHOLD_CAP_UPDATE(diag_segment_id, campaign_id, new_value)\
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,d-splicing,d-house-cap,%u,d-house-cap-val=,%d",campaign_id, new_value))



	
#define DIAG_PMON_MEDIACONN_TYPE_TUNER						"mc-tuner"
#define DIAG_PMON_MEDIACONN_TYPE_SCI						"mc-capture"
#define DIAG_PMON_MEDIACONN_TYPE_CASI						"mc-casi"
#define DIAG_PMON_MEDIACONN_TYPE_PSI						"mc-psi"
#define DIAG_PMON_MEDIACONN_TYPE_SCAN						"mc-scan"
#define DIAG_PMON_MEDIACONN_TYPE_LIVEVIEWING				"mc-live"
#define DIAG_PMON_MEDIACONN_TYPE_RECORDING					"mc-record"
#define DIAG_PMON_MEDIACONN_TYPE_PLAYBACK					"mc-playback"
#define DIAG_PMON_MEDIACONN_TYPE_IP_VODPLAYBACK				"mc-ipvod-play"
#define DIAG_PMON_MEDIACONN_TYPE_CAPTURE					"mc-capture"
#define DIAG_PMON_MEDIACONN_TYPE_LIVE_TO_HTTP				"mc-live-to-http"
#define DIAG_PMON_MEDIACONN_TYPE_STREAM_FROM_HTTP			"mc-stream-from-http"
#define DIAG_PMON_MEDIACONN_TYPE_PLAY_TO_HTTP				"mc-play-to-http"
#define DIAG_PMON_MEDIACONN_TYPE_BDL_RECORDING				"mc-bdl-record"
#define DIAG_PMON_MEDIACONN_TYPE_SUBSTITUTION				"mc-substitution"
#define DIAG_PMON_MEDIACONN_TYPE_PLAY_FROM_HORIZONTAL_FILE	"mc-play-horiz-file"
#define DIAG_PMON_MEDIACONN_TYPE_OTT_ABR_LIVE				"mc-ott-abr-live"
#define DIAG_PMON_MEDIACONN_TYPE_MP2TS_IP_CAPTURE			"mc-ip-capture"
#define DIAG_PMON_MEDIACONN_TYPE_PLAY_NFF_TO_HTTP			"mc-nff-to-http"
#define DIAG_PMON_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP			"mc-nff-from-http"      
#define DIAG_PMON_MEDIACONN_TYPE_OTT_ABR_VOD				"mc-ott-abr-vod"
#define DIAG_PMON_MEDIACONN_TYPE_IPTV_LIVE					"mc-iptv-live"
#define DIAG_PMON_MEDIACONN_TYPE_IPTV_LIVE_TO_HTTP			"mc-iptv-live-to-http"
#define DIAG_PMON_MEDIACONN_TYPE_IPTV_RECORD				"mc-iptv-record"		/*!< @brief MediaConnection IPTV to record */
#define DIAG_PMON_MEDIACONN_TYPE_PLAY_CA_TERM_TO_HTTP		"mc-play-term-to-http"
#define DIAG_PMON_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_VOD	"mc-ms-smooth-streaming-vod"
#define DIAG_PMON_MEDIACONN_TYPE_SEGMENTED_DOWNLOAD			"mc-segmented-download"
#define DIAG_PMON_MEDIACONN_TYPE_MS_SMOOTH_STREAM_TO_HTTP	"mc-smooth-stream-to-http"
#define DIAG_PMON_MEDIACONN_TYPE_TRANSCODE_TO_HTTP			"mc-transcode-to-http"
#define DIAG_PMON_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_LIVE   "mc-smooth-streaming-live"
#define DIAG_PMON_MEDIACONN_TYPE_ABR_RECORD 				"mc-abr-record"
#define DIAG_PMON_MEDIACONN_TYPE_LIVE_FROM_ABR 				"mc-live-from-abr"
#define DIAG_PMON_MEDIACONN_TYPE_LIVE_FROM_ABR_TO_HTTP  	"mc-live-from-abr-to-http"
#define DIAG_PMON_MEDIACONN_TYPE_PLAY_SEGMENTED_TO_HTTP  	"mc-play-segmented-to-http"
#define DIAG_PMON_MEDIACONN_TYPE_LIVE_SEGMENTED_TO_HTTP  	"mc-live-segmented-to-http"
#define DIAG_PMON_MEDIACONN_TYPE_RECORD_SEGMENTED           "mc-record-segmented"
#define DIAG_PMON_MEDIACONN_TYPE_SEGMENTED_TO_HTTP          "mc-segmented-to-http"
#define DIAG_PMON_MEDIACONN_TYPE_UNDEFINED					"mc-undefined"

/**
 * @def DIAG_PMON_MEDIA_CONN_CREATE_STR
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] media_conn		Media connection handle.
 * @param[in] type				Media connection type.
 * @param[in] type_str			Media connection as a string - pass one of the constants aboveFjob
 * media connections events - called after con number available.
 */
#define DIAG_PMON_MEDIA_CONN_CREATE_STR(diag_segment_id, media_conn, type_str) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,mediacon,mc-create,%u,mc-create-mcid=,%u,mc_create-str=,%s,fsnfmt=,hMC=0x%x", media_conn, media_conn, type_str, media_conn))


/*OBSOLETE*/
#define DIAG_PMON_MEDIA_CONN_CREATE(diag_segment_id, media_conn, type) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,mediacon,mc-create,%u,mc-create-mcid=,%u,mc-create-typ=,%x,fsnfmt=,hMC=0x%x", media_conn, media_conn, type, media_conn))


/**
 * @def DIAG_PMON_MEDIA_CONN_CREATED
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] media_conn		Media connection handle.
 *
 *  media connections events - called after con was created.
 */
#define DIAG_PMON_MEDIA_CONN_CREATED(diag_segment_id, media_conn) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,mediacon,mc-created,%u,fsnfmt=,hMC=0x%x", media_conn, media_conn))

/**
 * @def DIAG_PMON_ME	DIA_CONN_PREPARE
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] media_conn		Media connection handle.
 *
 * media connections events - prepare.
 */
#define DIAG_PMON_MEDIA_CONN_PREPARE(diag_segment_id, media_conn) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,mediacon,mc-prepare,%u,fsnfmt=,hMC=0x%x",media_conn, media_conn))

/**
 * @def DIAG_PMON_MEDIA_CONN_PREPARED
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] media_conn		Media connection handle.
 *
 */
#define DIAG_PMON_MEDIA_CONN_PREPARED(diag_segment_id, media_conn) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,mediacon,mc-prepared,%u,fsnfmt=,hMC=0x%x", media_conn, media_conn))

/**
 * @def DIAG_PMON_MEDIA_CONN_RUN
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] media_conn		Media connection handle.
 *
 */
#define DIAG_PMON_MEDIA_CONN_RUN(diag_segment_id, media_conn) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,mediacon,mc-run,%u,fsnfmt=,hMC=0x%x", media_conn, media_conn))

/**
 * @def DIAG_PMON_MEDIA_CONN_RUNNING
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] media_conn		Media connection handle.
 *
 */
#define DIAG_PMON_MEDIA_CONN_RUNNING(diag_segment_id, media_conn) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,mediacon,mc-running,%u,fsnfmt=,hMC=0x%x", media_conn, media_conn))

/**
 * @def DIAG_PMON_MEDIA_CONN_STOP
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] media_conn		Media connection handle.
 *
 */
#define DIAG_PMON_MEDIA_CONN_STOP(diag_segment_id, media_conn) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,mediacon,mc-stop,%u,fsnfmt=,hMC=0x%x", media_conn, media_conn))

/**
 * @def DIAG_PMON_MEDIA_CONN_STOPPED
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] media_conn		Media connection handle.
 */
#define DIAG_PMON_MEDIA_CONN_STOPPED(diag_segment_id, media_conn) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,mediacon,mc-stopped,%u,fsnfmt=,hMC=0x%x", media_conn, media_conn))

/**
 * @def DIAG_PMON_MEDIA_CONN_FREE
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] media_conn		Media connection handle.
 *
 */
#define DIAG_PMON_MEDIA_CONN_FREE(diag_segment_id, media_conn) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,mediacon,mc-free,%u,fsnfmt=,hMC=0x%x", media_conn, media_conn))

/**
 * @def DIAG_PMON_MEDIA_CONN_FREED
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] media_conn		Media connection handle.
 *
 */
#define DIAG_PMON_MEDIA_CONN_FREED(diag_segment_id, media_conn) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,mediacon,mc-freed,%u,fsnfmt=,hMC=0x%x", media_conn, media_conn))

/**
 * @def DIAG_PMON_MEDIA_CONN_DESTROY
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] media_conn		Media connection handle.
 *
 */
#define DIAG_PMON_MEDIA_CONN_DESTROY(diag_segment_id, media_conn) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,mediacon,mc-destroy,%u,fsnfmt=,hMC=0x%x", media_conn, media_conn))

/**
 * @def DIAG_PMON_MEDIA_CONN_DESTROYED
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] media_conn		Media connection handle.
 *
 */
#define DIAG_PMON_MEDIA_CONN_DESTROYED(diag_segment_id, media_conn) \
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,mediacon,mc-destroyed,%u,fsnfmt=,hMC=0x%x", media_conn, media_conn))

/**
 * @def DIAG_PMON_DYNAMIC_SET_POSITION
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] media_con			Media connection to set position on
 * @param[in] position			Position in milliseconds relatively to current position
 *
 */

#define DIAG_PMON_SYSTEMJOB_TYPE_SCAN               "jb-scan"   			/*!< @brief manual or frequential scan to acquire SI */
#define DIAG_PMON_SYSTEMJOB_TYPE_CAPTURE            "jb-capture"			/*!< @brief generic job for SI, carousel, software downloads */
#define DIAG_PMON_SYSTEMJOB_TYPE_LIVE_VIEWING       "jb-live"   			/*!< @brief live viewing job */
#define DIAG_PMON_SYSTEMJOB_TYPE_IP_VOD_PLAYBACK    "jb-ipvod-play"  		/*!< @brief IP VOD playback job */
#define DIAG_PMON_SYSTEMJOB_TYPE_RB_RECORD          "jb-rbrec" 				/*!< brief review buffer record job */
#define DIAG_PMON_SYSTEMJOB_TYPE_RB_PLAY            "jb-rbplay" 			/*!< brief review buffer play job */
#define DIAG_PMON_SYSTEMJOB_TYPE_RECORD             "jb-record" 			/*!< @brief record job */
#define DIAG_PMON_SYSTEMJOB_TYPE_REMINDER           "jb-reminder" 			/*!< @brief reminder job */
#define DIAG_PMON_SYSTEMJOB_TYPE_PLAYBACK           "jb-playback" 			/*!< @brief playback job */
#define DIAG_PMON_SYSTEMJOB_TYPE_LIVE_RESERVATION   "jb-live-reserve" 		/*!< @brief live reservation job type */
#define DIAG_PMON_SYSTEMJOB_TYPE_DOWNLOAD           "jb-download" 			/*!< @brief download job */
#define DIAG_PMON_SYSTEMJOB_TYPE_DOWNLOAD_RESET_JOB "jb-download-reset" 	/*!< @brief sw download reset job */
#define DIAG_PMON_SYSTEMJOB_TYPE_PASSIVE_STANDBY    "jb-passive-standby"	/*!< @brief Passive Standby job */
#define DIAG_PMON_SYSTEMJOB_TYPE_AUTOMATIC_SYSTEM_MAINTAINANCE_TASK "jb-auto-sys-maintain"	/*!<@brief scheduled system maintenance job */
#define DIAG_PMON_SYSTEMJOB_TYPE_MANUAL_SYSTEM_MAINTAINANCE_TASK 	"jb-man-sys-maintain" 	/*!<@brief scheduled system maintenance job */
#define DIAG_PMON_SYSTEMJOB_TYPE_SW_UPDATE_SCAN     		"jb-sw-update-scan"		/*!< @brief sw download scan job  */
#define DIAG_PMON_SYSTEMJOB_TYPE_BDL_RECORD         		"jb-jb-bdl-record"		/*!< @brief BDL (Broadcast Download) record job */
#define DIAG_PMON_SYSTEMJOB_TYPE_LIVE_TO_HTTP       		"jb-live-to-http" 		/*!< @brief destination of this job will be a Network Destination Locator */
#define DIAG_PMON_SYSTEMJOB_TYPE_LIVE_SEGMENTED_TO_HTTP       "jb-live-segmented-to-http" 	/*!< @brief destination of this job is live segmented to http job */
#define DIAG_PMON_SYSTEMJOB_TYPE_RB_RECORD_SEGMENTED          "jb-rbrec-segmented" 		/*!< brief review buffer record segmented job */
#define DIAG_PMON_SYSTEMJOB_TYPE_PLAY_TO_HTTP       		"jb-play-to-http"		/*!< @brief destination of this job will be a Network Destination Locator */
#define DIAG_PMON_SYSTEMJOB_TYPE_PLAY_SEGMENTED_TO_HTTP     "jb-play-segmented-to-http" /*!< @brief play a Segmented linear recording to an Q Video Puck device using the PLAY_SEGMENTED_TO_HTTP Media Connection */
#define DIAG_PMON_SYSTEMJOB_TYPE_PLAY_CA_TERM_TO_HTTP		"jb-play-ca-to-http"	/*!< @brief 'streamer' play from catalog to Network Destination Locator */
#define DIAG_PMON_SYSTEMJOB_TYPE_STREAM_FROM_HTTP   		"jb-stream-from-http" 	/*!< @brief destination of this job will be an Output Device Locator. This job type has been DEPRECATED */
#define DIAG_PMON_SYSTEMJOB_TYPE_PLAY_FROM_HORIZONTAL_FILE 	"jb-play-horiz-file"	/*!< @brief play from horizontal file */
#define DIAG_PMON_SYSTEMJOB_TYPE_OTT_ABR_LIVE       		"jb-ott-abr-live" 		/*!< @brief OTT(Over the Top) adaptive bitrate live job */
#define DIAG_PMON_SYSTEMJOB_TYPE_PLAY_NFF_TO_HTTP   		"jb-nff-to-http"		/*!< @brief play NFF to HTTP */
#define DIAG_PMON_SYSTEMJOB_TYPE_HEALTH_CHECK       		"jb-health-check" 		/*!< @brief job type health check */
#define DIAG_PMON_SYSTEMJOB_TYPE_VOD                		"jb-vod"				/*!< @brief job type VOD */
#define DIAG_PMON_SYSTEMJOB_TYPE_VOD_TO_HTTP        		"jb-vod-to-http"		/*!< @brief job type VOD to HTTP */
#define DIAG_PMON_SYSTEMJOB_TYPE_VOD_FROM_HTTP      		"jb-vod-from-http"		/*!< @brief job type VOD from HTTP */
#define DIAG_PMON_SYSTEMJOB_TYPE_PLAY_NFF_FROM_HTTP 		"jb-nff-from-http"      /*!< @brief play NFF from HTTP */
#define DIAG_PMON_SYSTEMJOB_TYPE_MP2TS_IP_CAPTURE			"jb-mp2ts-ip-capture"	/*!< @brief IPTV live to HTTP*/
#define DIAG_PMON_SYSTEMJOB_TYPE_RB_PLAY_TO_HTTP    		"jb-rbplay-to-http"     /*!< @brief play a Review Buffer recording to an IP Client using the PLAY_TO_HTTP Media Connection */
#define DIAG_PMON_SYSTEMJOB_TYPE_SEGMENTED_RB_PLAY_TO_HTTP  "jb-segmented-rbplay-to-http"  /*!< @brief play a Segmented Review Buffer recording to an Q Video Puck device using the SEGMENTED_TO_HTTP Media Connection */
#define DIAG_PMON_SYSTEMJOB_TYPE_LIVE_FROM_HTTP     		"jb-live-from-http"     /*!< @brief for managing live viewing on IP client */
#define DIAG_PMON_SYSTEMJOB_TYPE_PLAY_FROM_HTTP     		"jb-play-from-http"     /*!< @brief for managing playback on IP client */
#define DIAG_PMON_SYSTEMJOB_TYPE_RB_PLAY_FROM_HTTP  		"jb-rbplay-from-http"   /*!< @brief for managing Review Buffer playback on IP Client */
#define DIAG_PMON_SYSTEMJOB_TYPE_OTT_ABR_VOD        		"jb-ott-abr-vod"        /*!< @brief OTT(Over the Top) adaptive bitrate VOD job*/
#define DIAG_PMON_SYSTEMJOB_TYPE_IPTV_LIVE          		"jb-iptv-live"			/*!< @brief IPTV live */
#define DIAG_PMON_SYSTEMJOB_TYPE_IPTV_LIVE_TO_HTTP			"jb-iptv-live-to-http"	/*!< @brief IPTV live to HTTP */
#define DIAG_PMON_SYSTEMJOB_TYPE_IPTV_RECORD				"jb-iptv-record"  		/*!< @brief IPTV live to record */
#define DIAG_PMON_SYSTEMJOB_TYPE_IPTV_RB_RECORD     		"jb-iptv-rb-record"		/*!< @brief IPTV RB record */
#define DIAG_PMON_SYSTEMJOB_TYPE_IPTV_VOD           		"jb-iptv-vod"			/*!< @brief IPTV VOD */
#define DIAG_PMON_SYSTEMJOB_TYPE_GATEWAY_STANDBY			"jb-gateway-standby"	/*!< @brief job type for gateway-standby */
#define DIAG_PMON_SYSTEMJOB_SEGMENTED_DOWNLOAD              "jb-segmented-download" /*!< @brief job type for a segmented download */
#define DIAG_PMON_SYSTEMJOB_TYPE_MS_SMOOTH_STREAMING_VOD	"jb-ms-smooth-streaming-vod" /*!< @brief job type for ms-smooth-streaming-vod */
#define DIAG_PMON_SYSTEMJOB_TYPE_TRANSCODE_RECORDING_TO_HTTP "jb-transcode-recording-to-http" /*!< @brief job type transcode-recording-to-http */
#define DIAG_PMON_SYSTEMJOB_TYPE_MS_SMOOTH_STREAMING_LIVE	"ms-smooth-streaming-live" /*!< @brief job type ms-smooth-streaming-live */
#define DIAG_PMON_SYSTEMJOB_TYPE_TRANSCODE_RB_PLAY_TO_HTTP  "jb-transcode-rb-play-to-http" /*!< @brief job type transcode-rb-play-to-http */
#define DIAG_PMON_SYSTEMJOB_TYPE_TRANSCODE_RECORDING        "jb-transcode-recording" /*!< @brief job type transcode-recording */
#define DIAG_PMON_SYSTEMJOB_TYPE_NPVR                       "jb-npvr"               /*!< @brief job type nPVR */
#define DIAG_PMON_SYSTEMJOB_TYPE_TRANSCODED_CONTENT_TRANSFER "jb-transcoded-content-transfer" /*!< @brief job type transcoded-content-transfer */
#define DIAG_PMON_SYSTEMJOB_TYPE_SEGMENTED_LIVE_FROM_HTTP   "jb-seg-live-from-http"     /*!< @brief for managing segmented live viewing on IP client */
#define DIAG_PMON_SYSTEMJOB_TYPE_SEGMENTED_PLAY_FROM_HTTP   "jb-seg-play-from-http"     /*!< @brief for managing segmented playback on IP client */
#define DIAG_PMON_SYSTEMJOB_TYPE_SEGMENTED_RB_PLAY_FROM_HTTP "jb-seg-rbplay-from-http"   /*!< @brief for managing segmented Review Buffer playback on IP Client */
#define DIAG_PMON_SYSTEMJOB_TYPE_UNDEFINED					"jb-undefined"

/**
* @def DIAG_PMON_JOB_CREATE
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] job_id                An integer identifer from the job
* @param[in] type_str              The type as a string - taken from one of the constants above
* @param[in] srv_loc_str           The source locator given as a string
* @param[in] dest_loc_str          The destination locator given as a string
* Called when a PVR job is created
*/

#define DIAG_PMON_JOB_CREATE(diag_segment_id, job_id,type_str, src_loc_str, dest_loc_str) \
      DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,job,job-create,%u,job-create-type=,%s,job-srcloc=,%s,job-destloc=,%s",\
      job_id, type_str, src_loc_str, dest_loc_str))

/**
* @def DIAG_PMON_JOB_DESTROY
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] type_str              the type of the job
*
* Called when a PVR job has been destroyed
*/
#define DIAG_PMON_JOB_DESTROY(diag_segment_id, job_id, type_str) \
      DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,job,job-destroy,%u,job-destroy-type=,%s",\
      job_id, type_str))

/**
* @def DIAG_PMON_PVR_JOB_START
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] job_id                An integer identifer from the job
* @param[in] type_str              The type as a string - taken from one of the constants above
* Called when a PVR job is about to start
*/

#define DIAG_PMON_JOB_START(diag_segment_id, job_id,type_str) \
      DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,job,job-start,%u,job-start-type=,%s",\
      job_id, type_str))
/**
* @def DIAG_PMON_JOB_STOP
*
* @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
* @param[in] job_id                An integer identifer from the job
* @param[in] type_str              The type as a string - taken from one of the constants above
*
* Called when a PVR job has been stopped
*/

#define DIAG_PMON_JOB_END(diag_segment_id, job_id, type_str) \
      DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,job,job-end,%u,job-end-type=,%s",\
      job_id, type_str))

/**
 * @def DIAG_PMON_PLAY_EOF
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * Indicates that the EOF has been reached
 */
#define DIAG_PMON_PLAY_EOF(diag_segment_id, xconn)\
        DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,trace,playback,play-EOF,%lu", xconn))

/**
 * @def DIAG_PMON_PLAY_BOF
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xconn
 * Indicates that the BOF has been reached
 */
#define DIAG_PMON_PLAY_BOF(diag_segment_id, xconn)\
        DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,trace,playback,play-BOF,%lu", xconn))


#define DIAG_PMON_SET_POSITION(diag_segment_id, media_con, position_ms_x64) \
                                DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,pvr,set-position,%u,new-position-ms=,%u", media_con, (xint64_t_low)(&position_ms_x64)))
 
/**
 * @def DIAG_PMON_DYNAMIC_SET_SPEED
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] media_con			Media connection to set position on
 * @param[in] speed				Speed
 *
 */
 #define DIAG_PMON_SET_SPEED(diag_segment_id, media_con, _speed) \
                                DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,pvr,set-speed,%u,new-speed=,%d", media_con, _speed))

#define DIAG_PMON_RECORDING_START_RECORDING_DELETE(diag_segment_id,job_id, cat_id) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,pvr,rec-delete-start,%u,s-delete-job=,%u,start-delete-cat-id=,%u,start-delete-cat-id=,%u",0,job_id, cat_id))

#define DIAG_PMON_RECORDING_STOP_RECORDING_DELETE(diag_segment_id,job_id, cat_id) \
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,mark,pvr,rec-delete-stop,%u,e-delete-job=,%u,end-delete-cat-id=,%u,delete-cat-id=,%u",0,job_id, cat_id))



/**
 * @def xxxxx
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * called when the system is booted to announce the size of each of the quotas 
 */
#define DIAG_PMON_DISK_QUOTA_INITIAL(diag_segment_id, instance, quota_str, max_MB, current_MB)\
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,scenario,d-asset,d-quota-disk-init,%u,quota-dsk-name=,%s,d-quota-max-MB=,%u,d-quota-cur-MB=,%u",\
		instance,quota_str,max_MB, current_MB))

/**
 * @def DIAG_PMON_CATALOG_QUOTA_INITIAL
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * called when the system is booted to announce the maximum number of assets allowed in each quota
 * and the current number of entries in that quota
 */
#define DIAG_PMON_CATALOG_QUOTA_INITIAL(diag_segment_id, instance, quota_str, max_entries, current_entries)\
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,scenario,d-asset,d-quota-ctlg-init,%u,quota-ctlg-name=,%s,d-quota-ctlg-max=,%u,d-quota-ctlg-cur=,%u",\
		instance,quota_str,max_entries, current_entries))

/**
 * @def DIAG_PMON_DISK_QUOTA_CONFLICT
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] 
 * called when there is a disk quota conflict, providing 
 * The name of the quota, the maximum size of the quota and how much of the quota is currently in use 
 */
#define DIAG_PMON_DISK_QUOTA_CONFLICT(diag_segment_id, instance, quota_str, max_MB, current_MB)\
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,scenario,d-asset,d-quota-disk-cnflt,%u,quota-dsk-name=,%s,d-quota-max-MB=,%u,d-quota-cur-MB=,%u",\
		instance,quota_str,max_MB, current_MB))

/**
 * @def DIAG_PMON_CATALOG_QUOTA_CONFLICT
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * called when there is a catalog quota conflict, providing 
 * The name of the quota, the maximum catalog entries in the quota
 * and how much entries are currently in use 
 */
#define DIAG_PMON_CATALOG_QUOTA_CONFLICT(diag_segment_id, instance, quota_str, max_entries)\
		DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,scenario,d-asset,d-quota-ctlg-cnflct,%u,quota-entries-name=,%s,d-quota-entries-cur=,%u",\
		instance,quota_str,max_entries))



#define DIAG_PMON_KEY_PRESS_UP "key-up"
#define DIAG_PMON_KEY_PRESS_DOWN "key-down"

/*on platforms that don't distinguish between up and down*/
#define DIAG_PMON_KEY_PRESS_UPDOWN "key-updown"

/* When a key press is detectes, up_down is either "key-up" or "key-down"*/
/**
 * @def DIAG_PMON_KEY_PRESS
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] instance the display id
 * @param[in] key_code the key code (playform dependent)
 * @param[in] whethere the was pressed down, release or both
 - use the constanrs defined 
 * xtriggered when a remote control key is pressed, 
 */
#define DIAG_PMON_KEY_PRESS(diag_segment_id,instance,key_code,up_down_str) \
        DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,hw,key-press,%u,key-press-code=,%u,key-press-dir=,%s",instance,key_code,up_down_str))



/*pass one of the below macros as the second parameter - these are always used in pairs*/
/*at the start and end of an activity being traced*/
/*if keycode is not available then key_code = -1*/

/**
 * @def DIAG_PMON_UI_ACTION_START
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * xxxx 
 */
#define DIAG_PMON_UI_ACTION_START(diag_segment_id, instance, key_code, _action_str) \
		DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,ui,ui-action-start,%u,action_str=,%s,action_code=,%u", instance, _action_str, key_code)	)
		

/**
 * @def DIAG_PMON_UI_ACTION_END
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * xxxx 
 */
#define DIAG_PMON_UI_ACTION_END(diag_segment_id, instance, key_code, _action_str) \
		DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,ui,ui-action-end,%u,action_str=,%s,action_code=,%u", instance, _action_str, key_code))

/* Use where there is no clear start/end          */
/**
 * @def DIAG_PMON_UI_ACTION
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * xxxx 
 */
#define DIAG_PMON_UI_ACTION(diag_segment_id, instance, key_code, _action_str) \
		DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,ui,ui-action,%u,action_str=,%s,action_code=,%u", instance,_action_str,key_code))

/*-------------------- Macros used for DIAG_PMON_UI_ACTION_START and DIAG_PMON_UI_ACTION_START*/
/*EPG - when button pressed is detected CHNL_UP, CHNL_DOWN, CHNL_DCA*/

#define DIAG_PMON_UI_ACTION_CHNL_UP 			"ui-chnl-up"
#define DIAG_PMON_UI_ACTION_CHNL_DOWN 			"ui-chnl-down"
#define DIAG_PMON_UI_ACTION_CHNL_DCA 			"ui-chnl-dca"

#define DIAG_PMON_UI_ACTION_GUIDE 				"ui-guide"
#define DIAG_PMON_UI_ACTION_GUIDE_NEXT_ENTRY 	"ui-guide-next"
#define DIAG_PMON_UI_ACTION_GUIDE_PREV_ENTRY 	"ui-guide-prev"
#define DIAG_PMON_UI_ACTION_GUIDE_NEXT_PAGE 	"ui-guide-next-pg"
#define DIAG_PMON_UI_ACTION_GUIDE_PREV_PAGE 	"ui-guide-prev-pg"

#define DIAG_PMON_UI_ACTION_BOOKING 			"ui-booking"
#define DIAG_PMON_UI_ACTION_PLANNER 			"ui-planner"
#define DIAG_PMON_UI_ACTION_PLANNER_NEXT_ENTRY 	"ui-planner-next"
#define DIAG_PMON_UI_ACTION_PLANNER_PREV_ENTRY 	"ui-planner-prev"
#define DIAG_PMON_UI_ACTION_PLANNER_NEXT_PAGE 	"ui-planner-next-pg"
#define DIAG_PMON_UI_ACTION_PLANNER_PREV_PAGE 	"ui-planner-prev-pg"
#define DIAG_PMON_UI_ACTION_DISK_USAGE_UPDATE 	"ui-disk_usage"
#define DIAG_PMON_UI_ACTION_BANNER 				"ui-banner"
#define DIAG_PMON_UI_ACTION_PVOD 				"ui-pvod"
#define DIAG_PMON_UI_ACTION_BOOK_SERIES 		"ui-book-series"
#define DIAG_PMON_UI_ACTION_REMOVE_SERIES 		"ui-remove-series"
#define DIAG_PMON_UI_ACTION_DELETE_PROGRAM 		"ui-delete-prog"
#define DIAG_PMON_UI_ACTION_PVOD_NEXT_ENTRY 	"ui-pvod-next"
#define DIAG_PMON_UI_ACTION_PVOD_PREV_ENTRY 	"ui-pvod-prev"
#define DIAG_PMON_UI_ACTION_PVOD_NEXT_PAGE 		"ui=pvod-next-pg"
#define DIAG_PMON_UI_ACTION_PVOD_PREV_PAGE 		"ui=pvod-prev-pg"
#define DIAG_PMON_UI_ACTION_PAUSE 				"ui-pause"
#define DIAG_PMON_UI_ACTION_TRICK_MODE 			"ui-trickmodes"
#define DIAG_PMON_UI_ACTION_PLAY_START 			"ui-play"
#define DIAG_PMON_UI_ACTION_UNDEFINED 			"ui-defined"

/*-----------------------------------------------------------------------*/


/**
 * @def DIAG_PMON_DECODER_1ST_FRAME
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] 
 */
#define DIAG_PMON_DECODER_1ST_FRAME(diag_segment_id,con) \
        DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,hw,first-frame,%u", (con)))


#define DIAG_PMON_DECODER_NO_FRAME_TO_PRESENT(diag_segment_id,con) \
        DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,hw,no-frame,%u", (con)))

/**
 * @def DIAG_PMON_DECODER_V_PARAM_CHANGEE
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] con				media connection
 */
#define DIAG_PMON_DECODER_V_PARAM_CHANGE(diag_segment_id, con) \
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,hw,video-param-change,%u",con))



/**
 * @def DIAG_PMON_MW_TUNE_START
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in]  
 */
#define DIAG_PMON_MW_TUNE_START(diag_segment_id,con, tuner_id)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,scenario,tune,tune-start,%u,tuner-id-start=,%u", (con),(tuner_id)))

/**
 * @def DIAG_PMON_MW_TUNE_END
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in]  
 */
#define DIAG_PMON_MW_TUNE_END(con)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,tune,tune-end,%u",con))

/*when creating the connection*/
/**
 * @def DIAG_PMON_TUNER_REQUEST
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * xxxx 
 */
#define DIAG_PMON_TUNER_REQUEST(diag_segment_id,con, tuner_id)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,tune,tuner-request,%u,tuner-id-req=,%u", (con),(tuner_id)))

	
/**
 * @def DIAG_PMON_TUNER_SIGNAL_LOCKED
 *
	 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * xxxx 
 */
#define DIAG_PMON_TUNER_SIGNAL_LOCKED(diag_segment_id,con)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,tune,tuner-locked,%u",con))


/**
 * @def DIAG_PMON_TUNER_SIGNAL_LOST
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * xxxx 
 */
#define DIAG_PMON_TUNER_SIGNAL_LOST(diag_segment_id,con, reason_str)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,exception,tuner-lost,%u,tune-loss-reason=,%s", con,reason_str))

/* scrambled = 0/1,    encoding_str= , transport_type_str = "DVBS", "DVBS2"*/
/**
 * @def DIAG_PMON_VIDEO_STREAM_INFO
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * xxxx 
 */
/*obsolete*/
#define DIAG_PMON_VIDEO_STREAM_INFO(diag_segment_id,con, _pid,scrambled, encoding_str,_ts_id, transport_type_str)\
	DIAG_PMON_LOG_MIL(diag_segment_id,\
		("@@PMON@@,scenario,tune,strm-info-video,%u,v-pid=,%u,v-strm-scrampled=,%d,v-strm-encoding=,%s,v-strm-ts_id=,%u,v-xport_type=,%s",\
		con,_pid,scrambled, encoding_str, _ts_id,transport_type_str))

#define DIAG_PMON_VIDEO_STREAM_INFO2(diag_segment_id,con, _pid,encoding_str,transponder)\
	DIAG_PMON_LOG_MIL(diag_segment_id,\
		("@@PMON@@,scenario,tune,strm-info-video,%u,v-pid=,%u,v-encoding=,%s,v-strm-xponder=,%u",\
		con,_pid,encoding_str, transponder))


/* scrambled = 0/1,    encoding_str= as in MPEG2 , transport_type_str = "DVBS", "DVBS2"*/
/**
 * @def DIAG_PMON_AUDIO_STREAM_INFO
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * xxxx 
 */
/*OBSOLETE*/
#define DIAG_PMON_AUDIO_STREAM_INFO(diag_segment_id,con, _pid,scrambled, encoding_str, transponder,transport_type_str)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,scenario,tune,strm-info-audio,%u,a-pid=,%u,a-strm-scrampled=,%u,strm-encoding=,%s,a-strm-xponder=,%u,a-xport_type=,%s",\
		con,_pid, scrambled, encoding_str, transponder,transport_type_str))

#define DIAG_PMON_AUDIO_STREAM_INFO2(diag_segment_id,con, _pid,encoding_str,transponder)\
	DIAG_PMON_LOG_MIL(diag_segment_id,\
		("@@PMON@@,scenario,tune,strm-info-audio,%u,a-pid=,%u,a-encoding=,%s,a-strm-xponder=,%u",\
		con,_pid,encoding_str, transponder))

/**
 * @def DIAG_PMON_CA_PERMISSION_START
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * xxxx 
 */
#define DIAG_PMON_CA_PERMISSION_START(diag_segment_id,con, _pid)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,tune,ca-perm-start,%u,req-ca-pid=,%u",con,_pid))

/**
 * @def DIAG_PMON_CA_PERMISSION_END
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * xxxx 
 */
#define DIAG_PMON_CA_PERMISSION_END(diag_segment_id,con, _pid, result) \
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,tune,ca-perm-end,%u,rply-ca-pid=,%u,rply-ca-sts=,%d",con,_pid,result))

/**
 * @def DIAG_PMON_START_VIDEO_DECODER
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * xxxx 
 */
#define DIAG_PMON_START_VIDEO_DECODER(diag_segment_id,con, _decoder_id)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,hw,start-video-decoder,%u,\
	v-decoder_id=,%d",con,_decoder_id))

#define DIAG_PMON_STOP_VIDEO_DECODER(diag_segment_id,con, _decoder_id)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,hw,stop-video-decoder,%u,\
	v-decoder_id=,%d",con,_decoder_id))

/**
 * @def DIAG_PMON_START_AUDIO_DECODER
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] xxxx
 * xxxx 
 */
#define DIAG_PMON_START_AUDIO_DECODER(diag_segment_id,con, decoder_id)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,hw,start-audio-decoder,%u,a-decoder-id=,%d",con,decoder_id))

#define DIAG_PMON_STOP_AUDIO_DECODER(diag_segment_id,con, decoder_id)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,hw,stop-audio-decoder,%u,a-decoder-id=,%d",con,decoder_id))

	/**
 * @def DIAG_PMON_PMT_ACQUIRED
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] con				media connection
 * @param[in] status_string
 */

/* TBD add possible values for status_string here */
#define DIAG_PMON_PMT_ACQUIRED(diag_segment_id,con,status_string)\
      DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,hw,pmt-acquired,%u,pmt-status=,%s",(con),status_string))



#define DIAG_PMON_CAPTURE_PAT_END(diag_segment_id,con,ts_id)
#define DIAG_PMON_CAPTURE_PMT_START(diag_segment_id,con, service_id)
#define DIAG_PMON_CAPTURE_PMT_END(diag_segment_id,con, service_id)
#define DIAG_PMON_CAPTURE_EITPF_START(diag_segment_id,con)
#define DIAG_PMON_CAPTURE_EITPF_END(diag_segment_id,con)
#define DIAG_PMON_CAPTURE_EIT_SCHED_START(diag_segment_id,con)
#define DIAG_PMON_CAPTURE_EIT_SCHED_END(diag_segment_id,con)
#define DIAG_PMON_CAPTURE_CAT_START(diag_segment_id,con)
#define DIAG_PMON_CAPTURE_CAT_END(diag_segment_id,con)

/**
 * @def DIAG_PMON_BDL_CNP_ARRIVAL
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] chunk_id           chunk id
 * @param[in] total_chunk        total_chunk
 * @param[in] content_id         instance id
 * @param[in] chunk_size         size of the chunk
 * @param[in] chunk_offset_lo    low bytes of chunk offset
 * @param[in] chunk_offset_high  high bytes of chunk offset
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_BDL_CNP_ARRIVAL(diag_segment_id,con, chunk_id, total_chunk, content_id, chunk_size, chunk_offset_lo,chunk_offset_hi)\
    DIAG_PMON_LOG_MIL_OPT(diag_segment_id,("@@PMON@@,bdl,bdl-cnp-arrived,xcon=,%u,chunk-id=,%u,chunk-total=,%d,chunk-contid=,%u,chunk-bytes=,%d,chunk-offset-lo=,%u,chunk-offset-hi=,%u",\
    con, chunk_id, total_chunk, content_id, chunk_size, chunk_offset_lo,chunk_offset_hi))


/**
 * @def DIAG_PMON_BDL_CNP_PROCESSED
 *
 * @param[in] diag_segment_id    Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] chunk_id           chunk id
 * @param[in] total_chunk        total_chunk
 * @param[in] content_id         instance id
 * @param[in] chunk_size         size of the chunk
 * @param[in] chunk_offset_lo    low bytes of chunk offset
 * @param[in] chunk_offset_high  high bytes of chunk offset
 * @note This trace will only be output when one of the DIAG_PMON_OPT_* defines is defined.
 */
#define DIAG_PMON_BDL_CNP_PROCESSED(diag_segment_id, chunk_id, total_chunk,content_id,chunk_size, chunk_offset_lo,chunk_offset_hi)\
    DIAG_PMON_LOG_MIL_OPT(diag_segment_id,("@@PMON@@,bdl,bdl-cnp-parsed,chunk-id=,%u,chunk-total=,%d,chunk-contid=,%u,chunk-bytes=,%d,chunk-offset-lo=,%u,chunk-offset-hi=,%u",\
    chunk_id, total_chunk, content_id, chunk_size, chunk_offset_lo,chunk_offset_hi))

#define DIAG_PMON_INITSHUT_START(diag_segment_id, box_type_str, sw_version_str) \
        DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,mark,initshut,initshut-start,%d,box_type=,%s,sw_version=,%s",\
		0,box_type_str, sw_version_str))





#define DIAG_PMON_CAPTURE_PAT_END(diag_segment_id,con,ts_id)
#define DIAG_PMON_CAPTURE_PMT_START(diag_segment_id,con, service_id)
#define DIAG_PMON_CAPTURE_PMT_END(diag_segment_id,con, service_id)
#define DIAG_PMON_CAPTURE_EITPF_START(diag_segment_id,con)
#define DIAG_PMON_CAPTURE_EITPF_END(diag_segment_id,con)
#define DIAG_PMON_CAPTURE_EIT_SCHED_START(diag_segment_id,con)
#define DIAG_PMON_CAPTURE_EIT_SCHED_END(diag_segment_id,con)
#define DIAG_PMON_CAPTURE_CAT_START(diag_segment_id,con)
#define DIAG_PMON_CAPTURE_CAT_END(diag_segment_id,con)

/**
 * @def DIAG_PMON_CAPTURE_PAT_TABLE
 *
 * @param[in] diag_segment_id 	Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] instance			TBD how this is used (media connection ?)
 * @param[in] transport_id		The transport id
 * @param[in] service_id		The service id
 * 
 */
#define DIAG_PMON_CAPTURE_PAT_TABLE(diag_segment_id,instance,transport_id, service_id)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,trace,SI,capt-PAT,%u,tbl-xport_id=,%u,tbl-svc_id=,%u",\
	instance, transport_id, service_id))

#define DIAG_PMON_CAPTURE_PAT_TABLE_UPDATE(diag_segment_id,instance,transport_id, service_id)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,trace,SI,capt-PAT-update,%u,updt-xport_id=,%u,updt-svc_id=,%u",\
	instance, transport_id, service_id))

#define DIAG_PMON_CAPTURE_NIT_TABLE(diag_segment_id,instance)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,trace,SI,capt-NIT,%u",instance))

#define DIAG_PMON_CAPTURE_NIT_TABLE_UPDATE(diag_segment_id,instance)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,trace,SI,capt-NIT-update,%u",instance))

#define DIAG_PMON_CAPTURE_BAT_TABLE(diag_segment_id,instance)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,trace,SI,capt-BAT,%u",instance))

#define DIAG_PMON_CAPTURE_BAT_TABLE_UPDATE(diag_segment_id,instance)\
	DIAG_PMON_LOG_MIL(diag_segment_id,("@@PMON@@,trace,SI,capt-BAT-update,%u",instance))

#define DIAG_PMON_DYNAMIC_HOUSEHOLD_SPACING_UPDATE(diag_segment_id, campaign_id, new_spacing_str)\
	DIAG_PMON_LOG_MIL(diag_segment_id, ("@@PMON@@,trace,d-splicing,d-spacing,%u,spacing-campaign=,%u,spacing-value=,%s",\
	campaign_id,campaign_id,new_spacing_str))

/**
 * @def DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_STARTED
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session_id            Session id between asm and atm.
 * @param[in] duration_seconds      Duration value passed in the rule
 * This macro is called in a live session, the first time a rule is processed since
 *   - channel change or
 *   - when the inactive_duration changes for the current inactive_period_id.
 */ 
#define DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_STARTED(diag_segment_id, session_id, duration_seconds)\
	DIAG_PMON_LOG_MIL(diag_segment_id, \
	("@@PMON@@,mark,d-splicing,d-inactive-cap-start,%u,d-start-startcap-secs=,%u",\
	session_id, duration_seconds))
/**
 * @def DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_STOPPED
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session_id            Session id between asm and atm.
 * @param[in] duration_seconds      Duration value passed in the rule
 * This macro is called in a live session, when a rule is processed
 * and this is the first time after the last time capping started
 * that there won't be substitution because the inactivity period has been exceeded.
 */
#define DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_STOPPED(diag_segment_id, session_id, duration_seconds)\
	DIAG_PMON_LOG_MIL(diag_segment_id, \
	("@@PMON@@,mark,d-splicing,d-inactive-cap-stop,%u,d-end-stopcap-secs=,%u",\
	session_id, duration_seconds))
/**
 * @def DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_ DISABLED
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session_id            Session id between asm and atm.
 * This macro is called in a live session, when a rule is processed and
 *   - the inactivty duration has an "disable" value AND
 *   - (this is the first time after a channel change
 *   - OR after capping started hat this value is sent (i.e. it is not sent on the rules that follow)
 * )
 */ 
#define DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_DISABLED(diag_segment_id, session_id) \
	DIAG_PMON_LOG_MIL(diag_segment_id, \
	("@@PMON@@,mark,d-splicing,d-inactive-cap-disable, %u",\
	session_id ))

/**
 * @def DIAG_PMON_DYNAMIC_RULE_EVAL_NOSUBST
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session_id            Session id between asm and atm.
 * @param[in] result_type_str       one of the types in the strings DIAG_PMON_DYNAMIC_RULE_EVAL_XXX below
 * This macro is called each time that rule evaluation lead to substitutions to be skipped, for one of the reasons described below
 */
#define DIAG_PMON_DYNAMIC_RULE_EVAL_NOSUBST(diag_segment_id, session_id, result_type_str) \
	DIAG_PMON_LOG_MIL(diag_segment_id, \
	("@@PMON@@,trace,d-splicing,rule-eval-nosubst,%u,ruleeval-type=,%s",session_id, result_type_str))


/**
 * @def DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_CONFIG
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session_id            Session id between asm and atm.
 * @param[in] enable_disable_str    one of the types in the strings DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_FEATURE_XXX below
 * @param[in] box_type_str          one of the types in the strings DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_XXX below
 * This macro is called each time that rule evaluation lead to substitutions to be skipped, for one of the reasons described below
 *    logged when the SC bits that define if inactive_capping are enabled * or not and the type of box (primary or secondary) are read from
 *    the SC - values passed are string taken from the #defines below
 */
#define DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_CONFIG(diag_segment_id, session_id, enable_disable_str, box_type_str) \
    DIAG_LOG_MIL(diag_segment_id, \
    ("@@PMON@@,mark,d-splicing,d-inactive-cap-config,%u,d-inactive-enabled=%s,d-inact-box-type=%s",session_id, enable_disable_str, box_type_str))

#define DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_FEATURE_ENABLED  "d-inactive-cap-enabled"
#define DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_FEATURE_DISABLED  "d-inactive-cap-disabled"
#define DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_PRIMARY  "d-inactivecap-primary"
#define DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_SECONDARY  "d-inactivecap-secondary"



#define DIAG_PMON_DYNAMIC_RULE_EVAL_DUR_CAPPED    "ruleeval-inactivity-cap"
#define DIAG_PMON_DYNAMIC_RULE_EVAL_NOT_FOUND     "ruleeval-no-campaign"
#define DIAG_PMON_DYNAMIC_RULE_EVAL_LIVE_CAMPAIGN "ruleeval-live-campaign"

/**
 * @def DIAG_PMON_DYNAMIC_DISPLAY_SUBSTPROMO_START
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session_id            Session id between asm and atm.
 * @param[in] cammpaign_id          Campaign id of the campaign associated to this promo
 * This macro is called before displaying a promo
 */
#define DIAG_PMON_DYNAMIC_DISPLAY_SUBSTPROMO_START(diag_segment_id,  campaign_id) \
    DIAG_LOG_MIL(diag_segment_id, \
    ("@@PMON@@,mark,d-splicing,substpromo-display-start,%u,substprom-campaign=,%u", campaign_id, campaign_id))

#define DIAG_PMON_DYNAMIC_SUBSTPROMO_STOP_NORMAL "promo_end"
#define DIAG_PMON_DYNAMIC_SUBSTPROMO_STOP_ABORT  "promo_abort"

/**
 * @def DIAG_PMON_DYNAMIC_SUBSTPROMO_STOP
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * @param[in] session_id            Session id between asm and atm.
 * @param[in] cammpaign_id          Campaign id of the campaign associated to this promo
 * @param[in] reason                reason why the promo was stopped - string value from the #define below
 * This macro is called when a promo is stopped
 */
#define DIAG_PMON_DYNAMIC_SUBSTPROMO_STOP(diag_segment_id,  campaign_id,reason) \
    DIAG_LOG_MIL(diag_segment_id, \
    ("@@PMON@@,mark,d-splicing,substpromo-display-end,%u,substprom-campaign=,%u,stop_reason=,%s", campaign_id, campaign_id,reason))
 
/**
 * @def DIAG_PMON_DYNAMIC_SUBSTPROMO_DOWNLOAD_START
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call.
 * This macro is called before start of a promo module dowload
 */
#define DIAG_PMON_DYNAMIC_SUBSTPROMO_DOWNLOAD_START(diag_segment_id) \
    DIAG_LOG_MIL(diag_segment_id, \
    ("@@PMON@@,mark,d-splicing,substpromo-dwnld-start,%u",0))

/**
 * @def DIAG_PMON_DYNAMIC_SUBSTPROMO_DOWNLOAD_END
 * @param[in] diag_segment_id       Segment identifier obtained with DIAG_LOG_RegisterTraceSegment() call. 
 * @param[in] number_of_promos      Number of promos in the Campaign Promo Module.
 * @param[in] promo_module_bytes    Length of the promos data.
 * This macro is called when a promo module downlaod is complete.
 */
#define DIAG_PMON_DYNAMIC_SUBSTPROMO_DOWNLOAD_END(diag_segment_id,number_of_promos,promo_module_bytes) \
    DIAG_LOG_MIL(diag_segment_id, \
    ("@@PMON@@,mark,d-splicing,substpromo-dwnld-end,%u,number-of-promos=,%u,promo-module-bytes=,%u",0,number_of_promos, promo_module_bytes))


 /*obsolete - defined to be null for backwards compatibility */
 
#define DIAG_PMON_DYNAMIC_REPORT_EVENT(diag_segment_id, instance, item_id, type, offset_ms, speed)

#ifdef __cplusplus
    }
#endif


#endif /* _DIAG_PMON_H_ */

