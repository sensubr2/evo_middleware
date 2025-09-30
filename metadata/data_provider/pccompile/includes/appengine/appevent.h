/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Application defined events                          *
*  File Name           :  AppEngEvent.c                                       *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with App System Events            *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.7  $$Author:   latishg  $$Date:   Feb 22 2007 20:29:58  $ *
*                                                                             *
******************************************************************************/

#ifndef _APPEVENT_H_
#define _APPEVENT_H_


#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#include <apievent.h>

/******************************************************************************
 * All of the AP_EV_xxxx events should range from 0x00090000 to 0x0009FFFF    *
 * First two bytes of the above range (0x0008) belongs to EV_APPLICATION      *
 * The third byte groups all the sub-events and the fourth byte represents    *
 * individual events within the sub-group.                                    *
 * In order to facilitate filtering out all XTV, ITV related events, the      *
 * following convention is followed.                                          *
 * All events belonging to this main group -  AP_EV_XTV_EVENT,                *
 * AP_EV_ITV_EVENT should 'or' (logical or)                                   *
 * with the above macro to set the first nibble of the third byte and the 2nd *
 * nibble of the third byte will be continuous starting from one.             *
 * For example, refer the subgroup AP_EV_XPVR_NOTIFY which belongs to         *
 * AP_EV_XTV_EVENT main group.
 *                                                                            *
 * The following are the sub-groups identified so far                         *
 * 0x000911xx    - AP_EV_XPVR                                                 *
 * 0x000912xx    - AP_EV_XCONFLICT                                            *
 * 0x000913xx    - AP_EV_XCATALOG                                             *
 * 0x000914xx    - AP_EV_XDEVICE                                              *
 * 0x000915xx    - AP_EV_XSIGNUP                                              *
 * 0x000916xx    - AP_EV_XDEVMAN                                              *
 * 0x000921xx    - AP_EV_ITV                                                  *
 * 0x000931xx    - AP_EV_EPG_RESTRICTION                                      *
 * 0x000932xx    - AP_EV_DB                                                   *
 * 0x000933xx    - AP_EV_MISC                                                 *
 *                                                                            *
 * Please note that all the event macros which belong to the sub-group should *
 * include the above sub-group-macro names.                                   *
 *****************************************************************************/

/* Application Event declration */

/* XTV Event Group */
/* Application Mask */
#define AP_EV_XTV_EVENT_MASK                    (0xFFFFF000UL)
#define AP_EV_XTV_EVENT                         (EV_APPLICATION     | 0x00001000UL)

/* XTV PVR (Streaming) Group */
#define AP_EV_XPVR_NOTIFY                       (AP_EV_XTV_EVENT       | 0x00000100UL)
#define AP_EV_XPVR_NOTIFY_LIVE                  (AP_EV_XPVR_NOTIFY     + 0x00000001UL)
#define AP_EV_XPVR_NOTIFY_RECORD                (AP_EV_XPVR_NOTIFY     + 0x00000002UL)
#define AP_EV_XPVR_NOTIFY_PLAYBACK              (AP_EV_XPVR_NOTIFY     + 0x00000003UL)
#define AP_EV_XPVR_NOTIFY_TRICKPLAY             (AP_EV_XPVR_NOTIFY     + 0x00000004UL)
#define AP_EV_XPVR_NOTIFY_TUNER_RB              (AP_EV_XPVR_NOTIFY     + 0x00000005UL)
#define AP_EV_XPVR_NOTIFY_XTV_ENABLE            (AP_EV_XPVR_NOTIFY     + 0x00000006UL)
#define AP_EV_XPVR_NOTIFY_PROGRESSIVE_PLAYBACK  (AP_EV_XPVR_NOTIFY     + 0x00000007UL)
#define AP_EV_XPVR_NOTIFY_MASK                  (0xFFFFFF00UL)

/* XTV RCM (Conflict) Group */
#define AP_EV_XCONFLICT_NOTIFY                  (AP_EV_XTV_EVENT        | 0x00000200UL)
#define AP_EV_XCONFLICT_MASK                    (0xFFFFFF00UL)

/* XTV CATALOG (Event) Group */
#define AP_EV_XCATALOG_NOTIFY                   (AP_EV_XTV_EVENT        | 0x00000300UL)
#define AP_EV_XCATALOG_NOTIFY_PROGRAM           (AP_EV_XCATALOG_NOTIFY  + 0x00000001UL)
#define AP_EV_XCATALOG_NOTIFY_RECORD            (AP_EV_XCATALOG_NOTIFY  + 0x00000002UL)
#define AP_EV_XCATALOG_NOTIFY_REMIND            (AP_EV_XCATALOG_NOTIFY  + 0x00000003UL)
#define AP_EV_XCATALOG_NOTIFY_AUTO_TUNE         (AP_EV_XCATALOG_NOTIFY  + 0x00000004UL)
#define AP_EV_XCATALOG_NOTIFY_PPC               (AP_EV_XCATALOG_NOTIFY  + 0x00000005UL)
#define AP_EV_XCATALOG_NOTIFY_MASK              (0xFFFFFF00UL)

/* XTV DM (Device) Group */
#define AP_EV_XDEVICE_MANAGER                   (AP_EV_XTV_EVENT       | 0x00000400UL)
#define AP_EV_XDEVICE_MANAGER_MASK              (0xFFFFFF00UL)

/* XSIGNUP group */
#define AP_EV_XSIGNUP_NOTIFY                    (AP_EV_XTV_EVENT       | 0x00000500UL)
#define AP_EV_XSIGNUP_NOTIFY_DB_READY           (AP_EV_XSIGNUP_NOTIFY  + 0x00000001UL)
#define AP_EV_XSIGNUP_NOTIFY_MASK               (0xFFFFFF00UL)

/*xdevice man notify events*/
#define AP_EV_XDEVMAN_NOTIFY                    (AP_EV_XTV_EVENT       | 0x00000600UL)
#define AP_EV_XDEVMAN_NOTIFY_DEVICE_STATE       (AP_EV_XDEVMAN_NOTIFY  + 0x00000001UL)
#define AP_EV_XDEVMAN_NOTIFY_DEVICE_ACTIVITY    (AP_EV_XDEVMAN_NOTIFY  + 0x00000002UL)
#define APP_EV_E_HDDMGR_NOTIFY_E_HDD_ACTIVITY   (AP_EV_XDEVMAN_NOTIFY  + 0x00000003UL)
#define APP_EV_XDEVMAN_NOTIFY_NO_PVR_DISK_DETECTED (AP_EV_XDEVMAN_NOTIFY  + 0x00000004UL)
#define AP_EV_XDEVMAN_NOTIFY_MASK               (0xFFFFFF00UL)

/* ITV Events */
#define AP_EV_ITV_EVENT_MASK                    (0xFFFFF000UL)
#define AP_EV_ITV_EVENT                         (EV_APPLICATION        | 0x00002000UL)

#define AP_EV_ITV_NOTIFY                        (AP_EV_ITV_EVENT       | 0x00000100UL)
#define AP_EV_ITV_PENDING                       (AP_EV_ITV_NOTIFY      + 0x00000001UL)
#define AP_EV_ITV_FAILED_TO_TUNE                (AP_EV_ITV_NOTIFY      + 0x00000002UL)
#define AP_EV_ITV_BRODCASTER_NETWORK_TUNE       (AP_EV_ITV_NOTIFY      + 0x00000003UL)
#define AP_EV_ITV_AUTO_STANDBY_WARNING          (AP_EV_ITV_NOTIFY      + 0x00000004UL)
#define AP_EV_ITV_BOOK_FROM_ITV                 (AP_EV_ITV_NOTIFY      + 0x00000005UL)
#define AP_EV_ITV_RECORDED_EOF                  (AP_EV_ITV_NOTIFY      + 0x00000006UL)
#define AP_EV_ITV_APP_NOTIFY_MESSAGE            (AP_EV_ITV_NOTIFY      + 0x00000007UL)
#define AP_EV_ITV_USER_MONITORING_TIMER_EXPIRED (AP_EV_ITV_NOTIFY      + 0x00000008UL)
#define AP_EV_ITV_USER_MONITORING_EMM_RECEIVED  (AP_EV_ITV_NOTIFY      + 0x00000009UL)
#define AP_EV_ITV_SI_MONITORING_TIMER_EXPIRED   (AP_EV_ITV_NOTIFY      + 0x0000000AUL)
#define AP_EV_ITV_STATE_CHANGE                  (AP_EV_ITV_NOTIFY      + 0x0000000BUL)
#define AP_EV_ITV_CHANNEL_CHANGE                (AP_EV_ITV_NOTIFY      + 0x0000000CUL)
#define AP_EV_ITV_FULL_SCREEN_CHANGE            (AP_EV_ITV_NOTIFY      + 0x0000000DUL)
#define AP_EV_ITV_STOP_PLAYBACK                 (AP_EV_ITV_NOTIFY      + 0x0000000EUL)
#define AP_EV_ITV_PING_STATUS                   (AP_EV_ITV_NOTIFY      + 0x0000000FUL)
/*Added new exit event to synchronize
Application Swithing (b/w Home application & Game Portal ) In Android, with,
Swithcing engines (b/w mchai & Android Engine) In Evolution.
 */
#define AP_EV_ITV_EXIT_ANDROID                  (AP_EV_ITV_NOTIFY      + 0x00000010UL)
#define AP_EV_ITV_NOTIFY_MASK                   (0xFFFFFF00UL)

/* EPG CA simualtion */
#define AP_EV_EPG_RESTRICTION                   (EV_APPLICATION           | 0x00003100UL)
#define AP_EV_EPG_RESTRICTION_PARENTAL_RATING   (AP_EV_EPG_RESTRICTION    + 0x00000001UL)
#define AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL   (AP_EV_EPG_RESTRICTION    + 0x00000002UL)
#define AP_EV_EPG_RESTRICTION_TIME_BASED_BLOCKED  (AP_EV_EPG_RESTRICTION    + 0x00000003UL)
#define AP_EV_EPG_RESTRICTION_MASK              (0xFFFFFF00UL)


/* SI table status monitoring notification */
#define AP_EV_DB_MANAGER                        (EV_APPLICATION           | 0x00003200UL)
#define AP_EV_DB_NIT_SUB_TABLE_SIGN_FAILED      (AP_EV_DB_MANAGER         + 0x00000001UL)
#define AP_EV_DB_MANAGER_MASK                   (0xFFFFFF00UL)

#define AP_EV_MISC_NOTIFY                       (EV_APPLICATION    | 0x00003300UL)
#define AP_EV_MISC_EXT_SEARCH_RESULT_READY      (AP_EV_MISC_NOTIFY + 0x00000001UL)
/* Session event, increment by 1 */
#define AP_EV_MISC_SESSION_EVENT                (AP_EV_MISC_NOTIFY + 0x00000002UL)
/* Netfront Browser - Socket Callback event */
#define AP_EV_MISC_SOCKET_EVENT                 (AP_EV_MISC_NOTIFY + 0x00000003UL)
/* House Keeping Event Activity Notification Event*/
#define AP_EV_MISC_HOUSE_KEEPING_ACTIVITY       (AP_EV_MISC_NOTIFY + 0x00000004UL)
#define AP_EV_MISC_PMM_EVENT                    (AP_EV_MISC_NOTIFY + 0x00000005UL)
/*System state notify events*/
#define AP_EV_MISC_NOTIFY_SYSTEM_STATES         (AP_EV_MISC_NOTIFY + 0x00000006UL)
#define AP_EV_MISC_NOTIFY_ENGINE_VALIDATION_REPORT  (AP_EV_MISC_NOTIFY + 0x00000007UL)
#define AP_EV_MISC_NOTIFY_PVR_STATUS            (AP_EV_MISC_NOTIFY + 0x00000008UL)
#define AP_EV_MISC_NOTIFY_SYSTEM_ENTERING_STATE (AP_EV_MISC_NOTIFY + 0x00000009UL)
/* To let Engine know about APIManualTune() has been called,
 * So that Engine can perform Post Manual Tune operation,
 * For Example: NIT-O registration
 */
#define AP_EV_MISC_NOTIFY_MANUAL_TUNE_INITIATED (AP_EV_MISC_NOTIFY + 0x0000000AUL)
/*System status notification*/
#define AP_EV_MISC_SYSTEM_STATUS_NOTIFICATION   (AP_EV_MISC_NOTIFY + 0x0000000BUL)
/*Self notification event for Promo Updates(starting from 0x00008F10ul)*/
#define AP_EV_MISC_PROMO_UPDATE_EVENT           (AP_EV_MISC_NOTIFY + 0x0000000CUL)
/* Self notification events for Media Extender Feature.  */
#define AP_EV_MISC_DLNA_NOTIFICATION            (AP_EV_MISC_NOTIFY + 0x0000000DUL)
/* Notification that Dynamicllite to indicate ad acqisition status */
#define AP_EV_MISC_DL_AD_ACQUISITION_EVENT      (AP_EV_MISC_NOTIFY + 0x0000000EUL)
#define AP_EV_MISC_DL_AD_EVENT                  (AP_EV_MISC_NOTIFY + 0x0000000FUL)
/*Self notification event for Global Search feature. */
#define AP_EV_MISC_GLOBAL_SEARCH_EVENT          (AP_EV_MISC_NOTIFY + 0x00000010UL)
/* Subscription expiration monitoring initiation event*/
#define AP_EV_MISC_START_SE_MONITORING          (AP_EV_MISC_NOTIFY + 0x00000011UL)
#define AP_EV_MISC_GiM_EXECUTE_UPDATE           (AP_EV_MISC_NOTIFY + 0x00000012UL)
/*Self notification event for Rich Metadata feature. */
#define AP_EV_MISC_RICH_METADATA_EVENT          (AP_EV_MISC_NOTIFY + 0x00000013UL)
/*Notification event for Profile viewing status change*/
#define AP_EV_MISC_PROFILE_VIEWING_STATUS_CHANGE (AP_EV_MISC_NOTIFY + 0x00000014UL)

#define AP_EV_MISC_AUTO_FAV_DELETE              (AP_EV_MISC_NOTIFY + 0x00000015UL)

/* Self notification for Panorma (Remote Diagnostics) feature */
#define AP_EV_MISC_PANORAMA_NOTIFICATION        (AP_EV_MISC_NOTIFY + 0x00000016UL)

/* This Id is for IRD notification for the Remote booking */
#define AP_EV_MISC_REMOTE_BOOK_NOTIFICATION     (AP_EV_MISC_NOTIFY + 0x00000017UL)


/*Self notification event for Ping request feature. */
#define AP_EV_MISC_PING_REQUEST_STATUS_EVENT    (AP_EV_MISC_NOTIFY + 0x00000018UL)

/*Self notification event for Name Resolution request feature. */
#define AP_EV_MISC_NAME_RESOUTION_REQUEST_STATUS_EVENT (AP_EV_MISC_NOTIFY + 0x00000019UL)

/*Self notification event for Swapping the contexts. */
#define AP_EV_MISC_CONTEXT_SWAP_EVENT (AP_EV_MISC_NOTIFY + 0x0000001AUL)

/*Self notification event for Metadata Image caching feature */
#define AP_EV_MISC_METADATA_IMAGE_CACHING (AP_EV_MISC_NOTIFY + 0x00000020UL)

/*Self notification event for Event notification for extended synopsis asynchronously. */
#define AP_EV_MISC_SI_METADATA_EVENT (AP_EV_MISC_NOTIFY + 0x00000021UL)

/* Self notification event for Ara call back notification from
   XTV (related to MRDVR playback). */
#define AP_EV_MISC_ARA_NOTIFICATION (AP_EV_MISC_NOTIFY + 0x00000022UL)

/* Self notification event for genre search complete event. */
#define AP_EV_MISC_GENRE_SEARCH_COMPLETE_EVENT (AP_EV_MISC_NOTIFY + 0x00000023UL)

/* Self notification event for User profile response event */
#define AP_EV_MISC_UPM_RESPONSE_EVENT           (AP_EV_MISC_NOTIFY + 0x00000024UL)

/* Self notification event for Expiry of Timer*/
#define AP_EV_MISC_TIMER_EXPIRED (AP_EV_MISC_NOTIFY + 0x00000025UL)

/*Self notification event for section filtering */
#define AP_EV_MISC_SECTION_FILTER_EVENT (AP_EV_MISC_NOTIFY + 0x00000026UL)

/* Self notification event for User profile property change event */
#define AP_EV_MISC_UPM_PROPERTY_CHANGE_EVENT    (AP_EV_MISC_NOTIFY + 0x00000027UL)

/* Self notification event for unified planner feature */
#define AP_EV_MISC_PPM_EVENT                    (AP_EV_MISC_NOTIFY + 0x00000028UL)

#define AP_EV_MISC_NOTIFY_MASK                  (0xFFFFFF00UL)

/* SI table Event notification from SDBM task*/
#define AP_EV_SDBM_NOTIFY_MASK                  (0xFFFFF000UL)
#define AP_EV_SDBM_NOTIFY                       (EV_APPLICATION    | 0x00004000UL)
#define AP_EV_SDBM_EITREF_UPDATED               (AP_EV_SDBM_NOTIFY + 0x00000001UL)
#define AP_EV_SDBM_EITSCH_UPDATED               (AP_EV_SDBM_NOTIFY + 0x00000002UL)
#define AP_EV_SDBM_BAT_UPDATE_AVAILABLE         (AP_EV_SDBM_NOTIFY + 0x00000003UL)
#define AP_EV_SDBM_BAT_UPDATED                  (AP_EV_SDBM_NOTIFY + 0x00000004UL)
#define AP_EV_SDBM_SDT_UPDATE_AVAILABLE         (AP_EV_SDBM_NOTIFY + 0x00000005UL)
#define AP_EV_SDBM_SDT_UPDATED                  (AP_EV_SDBM_NOTIFY + 0x00000006UL)
#define AP_EV_SDBM_NIT_SUB_TABLE_SIGN_FAILED    (AP_EV_SDBM_NOTIFY + 0x00000007UL)
#define AP_EV_SDBM_NIT_UPDATED                  (AP_EV_SDBM_NOTIFY + 0x00000008UL)
#define AP_EV_SDBM_FAV_UPDATED                  (AP_EV_SDBM_NOTIFY + 0x00000009UL)
#define AP_EV_SDBM_ONS_UPDATED                  (AP_EV_SDBM_NOTIFY + 0x0000000AUL)
#define AP_EV_SDBM_SVC_LIST_STATUS              (AP_EV_SDBM_NOTIFY + 0x0000000BUL)

/*Unified Player events group*/
#define AP_EV_UPLAYER_STREAM_NOTIFY_MASK        (0xFFFFF000UL)
#define AP_EV_UPLAYER_STREAM_NOTIFY             (EV_APPLICATION              | 0x00005000UL)
#define AP_EV_UPLAYER_STREAM_ERROR              (AP_EV_UPLAYER_STREAM_NOTIFY + 0x00000001UL)
#define AP_EV_UPLAYER_SESSION                   (AP_EV_UPLAYER_STREAM_NOTIFY + 0x00000002UL)

/*Content streaming related events group*/
#define AP_EV_TRANSCODE_NOTIFY_MASK             (0xFFFFF000UL)
#define AP_EV_TRANSCODE_NOTIFY                  (EV_APPLICATION      | 0x00006000UL)
#define AP_EV_TRANSCODE_REQUEST_STREAM_START    (AP_EV_TRANSCODE_NOTIFY + 0x00000001UL)
#define AP_EV_TRANSCODE_REQUEST_TRANSFER_START  (AP_EV_TRANSCODE_NOTIFY + 0x00000002UL)

/* LPS Event Notification */
#define AP_EV_LPS_NOTIFY_MASK (0xFFFFF000UL)
#define AP_EV_LPS_NOTIFY (EV_APPLICATION | 0x00007000UL)

/* Purchase related Notifications, applicable only when unified CASM being used 
* where the CB function will be invoked by CASM instead event posting mechanism
* Once the CB function is invoked APPENGINE will post self event.
*/
#define AP_EV_PURCHASE_NOTIFY_MASK      (0xFFFFF000UL)
#define AP_EV_PURCHASE_NOTIFY           (EV_APPLICATION | 0x00008000UL)
#define AP_EV_PURCHASE_AUTHOR_RESPONSE  (AP_EV_PURCHASE_NOTIFY | 0x00000001UL)
#define AP_EV_PURCHASE_COMPLETED        (AP_EV_PURCHASE_NOTIFY | 0x00000002UL)


/* Main Handler for the DVB DataBase related events */
extern STATUS
DVBSIM_Handler(ULONG event, void *payload);

/* Main Handler for all the CA related events */
extern STATUS
VIDEOGUARD_Handler (ULONG event, void* payload);

/* Main Handler for frontend related events */
extern STATUS
FRONTEND_Handler (ULONG event, void* payload);

/* Main Handler for timer related events    */
extern STATUS
TIMEUTIL_SecondHandler(ULONG event, void *payload);

extern STATUS
TIMERUTIL_Handler(ULONG event, void * payload);

/* Main Handler for Stream related events */
extern STATUS
    STREAM_Handler(ULONG event, void* payload);

/* Main Handler for Resource Pool related events */
#ifdef FEATURE_GIRGIT_1_0
extern STATUS
RESPOOL_Handler(_in_ ULONG event, _in_ void *payload);
#endif

BOOLEAN APPSTATE_IsURLPendingForCurrentService(void);

#endif /* _APPEVENT_H_ */

