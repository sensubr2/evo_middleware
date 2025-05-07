/*******************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file memcfg.h
 *  \brief Common Util header.
 *
 *  Interface to deal with Memory configuration across AppEngine,
 *  SDBM & other M/w services components.
 *  \author Satish Ambati
 *
 */

#ifndef _MEMCFG_H_
#define _MEMCFG_H_

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
#include "nvcfg.h"
#endif

#if (!defined(FEATURE_ALL))
#include "memcfg_project.h"
#endif

/* The define FEATURE_ALL is used to remove project dependency for CI compilation on different platform.developer need to all memcfg defines which
     is required for compilation.*/
 /* NOTE :This define should not be used for any project.This is only for CI Compilation */
#ifdef FEATURE_ALL
		#define EPGE_NV_MAX_CRITICAL_ERROR_MSG_SIZE					(256)
		#define EPGE_NV_MAX_CRITICAL_ERRORS									(1)
        #define EPGE_MAX_OTHER_NETWORK_SERVICES_STORED          (2300)
        #define EPGE_DVBSIM_MAX_NUM_SERVICES                    (400)
        #define EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS        (200)
        #define EPGE_ONSIM_MAX_SERVICE_LIST_ENTRIES             (200)
        #define EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED         (5000)
        #define EPGE_NV_MAX_FAV_SERVICES                        (250)
        #define EPGE_MAX_CATALOG_SIZE                           (XCATALOG_MAX_SIZE)
        #define EPGE_EXTEVTSEARCH_MAX_SEARCH_EVENT               (500)
        #define EPGE_NV_MAX_BLOCKED_SERVICES					(250)
        #define EPGE_NV_MAX_AUTOSTANDBY_CONFIG					(1)
        #define EPGE_PPV_MAX_NUMBER_OF_OFFERS                   (4)
        #define EPGE_MAX_ONS_SERVICE_LISTS_SUPPORTED			(4)
        /*In old memcfg.h, there were two seperate macros for number of PPV bookings in PVR and Zapper Boxes.
        Now only one macro exists for defining number of allowed PPV bookings*/
        #define EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS				(50)
        #define EPGE_NV_NUM_CARD_PPV_SLOT						(50)

        #define EPGE_NV_NUM_CURRENCY_FORMAT						(4)
        #define EPGE_NV_MAX_EVENT_NAME_SIZE						(52)
        #define EPGE_IP_NUMBER_OF_SERVER_INFO_URL				(4)    /* Number of URL from OCT*/
        #define EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE			(6)    /* Used to store Ex purchase info in ppv history*/
        #define EPGE_MAX_OIG_RESPONSE_BUFFER_SIZE				(6144) /* OIG Buffer size for per response*/
        #define EPGE_MAX_CONCURRENT_OIG_QUERY					(12)   /* Number of concurrent request supported */
        #define EPGE_NV_NUM_DU_CFG								(0)
        #define EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME			(31)

        #define EPGE_NV_MAX_ENTRY_POINTS						(42)
        #define EPGE_NV_MAX_NUM_USERS							(4)
        #define EPGE_NV_MAX_EPG_BUFFER_SIZE                     (20)
        #define EPGE_NV_MAX_LNB_CONFIG                          (4)
        #define EPGE_NV_MAX_NETWORK_CONFIG						(4)
        #define EPGE_NV_MAX_NETWORK_INFO						(4)
        #define EPGE_NV_MAX_OTHER_NETWORK_SERVICES				(200)
        #define EPGE_NV_SPARE_BYTES_COUNT						(1024)
        #define EPGE_DEFAULT_NUM_ALLOWED_NONPPV_BOOKINGS		(50)
#ifndef EPGE_NV_NUM_ALLOWED_BOOKINGS
        #define EPGE_NV_NUM_ALLOWED_BOOKINGS					(EPGE_DEFAULT_NUM_ALLOWED_NONPPV_BOOKINGS+EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)
#endif
        #define EPGE_DEFAULT_ACTIVE_NUM_OF_LNB                  (4)
        #define EPGE_MAX_XTV_BUFFER_SIZE						(256)
#ifndef EPGE_NVRAM_VERSION
        #define EPGE_NVRAM_VERSION                              (14)
#endif
        #define EPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO			(3)  /*Number of server information to be stored in NVRAM*/
        #define EPGE_NV_MAX_STORAGE_DEVICE						(5)
        #define EPGE_NV_MAX_THEME_INFO							(1)
        #define EPGE_NV_NUM_SCREENSAVER_SETTINGS				(1)
        #define EPGE_MAX_IP_DEFAULT_MULTICAST_ADDR_LIST_SIZE    (1) /*Default Mcast address list size*/
        #define EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES		(15)
        #define EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES			(15)

        #define MAX_DLNA_DEVICE_DISCOVERY_SESSIONS_SUPPORTED	(2)
        #define MAX_DLNA_BROWSE_REQUESTS_SUPPORTED				(3)
        #define MAX_RESULTS_PER_DLNA_BROWSE_REQUEST				(16)
        #define EPGE_NV_NUM_MEDIA_CONTROL						(0)
        #define EPGE_NV_MAX_EPG_SERVICE_LIST_INFO_COUNT			(1)
        #define EPGE_NV_NUM_STARTUP_SERVICE						(1)

        #define EPGE_MAX_SEARCH_HISTORY_INFO					5
        #define EPGE_MAX_SEARCH_STRING_LEN						(64)
        #define EPGE_NV_NUM_GIRGIT_EMM_CFG						(1)

        #define EPGE_NV_MAX_NUM_PROFILE_SERVICES				(1)
        #define EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST		(1)
        #define EPGE_NV_NUM_AUTO_FAV_CONFIG						(0)
        #define EPGE_NV_MAX_AUTO_FAV_WEEKS						(4)
        #define EPGE_NV_MAX_CUG_INFO_LENGTH						(4)
        #define EPGE_MAX_SERVER_URL_LEN							(255)
        #define EPGE_MAX_QRCODE_URL_LEN                         (64)
        #define EPGE_NV_MAX_QRCODE_URL_INFO_COUNT               (1)
        #define EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES			(5)
#ifndef EPGE_MAX_GROUP_ID_LENGTH
        #define EPGE_MAX_GROUP_ID_LENGTH						(128)
#endif
        #define EPGE_NV_MAX_CUSTOM_SERVICES                     (1)
        #define EPGE_NV_MAX_NETWORK_CONNECTION_PATH             (1)
        #define EPGE_NV_MAX_PORT                                (2)
        #define MAX_COUNTRY_NAME_LENGTH                         (64)

/*Maximum size of PAM message that can be stored in NVRAM.*/
#ifndef EPGE_NV_MAX_DAI_PAM_LENGTH
#define EPGE_NV_MAX_DAI_PAM_LENGTH (256)
#endif

#ifndef EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
#define EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX          (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT0_SIZE
#define EPGE_NV_AB_BYTE0BIT0_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT1_SIZE
#define EPGE_NV_AB_BYTE0BIT1_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT2_SIZE
#define EPGE_NV_AB_BYTE0BIT2_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT3_SIZE
#define EPGE_NV_AB_BYTE0BIT3_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT4_SIZE
#define EPGE_NV_AB_BYTE0BIT4_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT5_SIZE
#define EPGE_NV_AB_BYTE0BIT5_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT6_SIZE
#define EPGE_NV_AB_BYTE0BIT6_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT7_SIZE
#define EPGE_NV_AB_BYTE0BIT7_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT0_SIZE
#define EPGE_NV_AB_BYTE1BIT0_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT1_SIZE
#define EPGE_NV_AB_BYTE1BIT1_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT2_SIZE
#define EPGE_NV_AB_BYTE1BIT2_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT3_SIZE
#define EPGE_NV_AB_BYTE1BIT3_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT4_SIZE
#define EPGE_NV_AB_BYTE1BIT4_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT5_SIZE
#define EPGE_NV_AB_BYTE1BIT5_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT6_SIZE
#define EPGE_NV_AB_BYTE1BIT6_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT7_SIZE
#define EPGE_NV_AB_BYTE1BIT7_SIZE (0)
#endif


#ifndef EPGE_NV_TOTAL_ACCOUNT_BALANCE_SIZE_IN_BYTES
#define EPGE_NV_TOTAL_ACCOUNT_BALANCE_SIZE_IN_BYTES (EPGE_NV_AB_BYTE0BIT0_SIZE+EPGE_NV_AB_BYTE0BIT1_SIZE + EPGE_NV_AB_BYTE0BIT2_SIZE+EPGE_NV_AB_BYTE0BIT3_SIZE+EPGE_NV_AB_BYTE0BIT4_SIZE+EPGE_NV_AB_BYTE0BIT5_SIZE+EPGE_NV_AB_BYTE0BIT6_SIZE+EPGE_NV_AB_BYTE0BIT7_SIZE+EPGE_NV_AB_BYTE1BIT0_SIZE+EPGE_NV_AB_BYTE1BIT1_SIZE+EPGE_NV_AB_BYTE1BIT2_SIZE+EPGE_NV_AB_BYTE1BIT3_SIZE+EPGE_NV_AB_BYTE1BIT4_SIZE+EPGE_NV_AB_BYTE1BIT5_SIZE+EPGE_NV_AB_BYTE1BIT6_SIZE+EPGE_NV_AB_BYTE1BIT7_SIZE)
#endif

#endif

/******************************************************************************/
/*                      DEFAULT VALUES                                        */
/******************************************************************************/

/********************************************************************/
/*                      NETWORKSEARCH                                        */
/********************************************************************/
#ifndef EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS
    #define EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS            (1)
#endif

/********************************************************************/
/*                      ONSIM                                       */
/********************************************************************/
#ifndef EPGE_ONSIM_MAX_SERVICE_LIST_ENTRIES
    #define EPGE_ONSIM_MAX_SERVICE_LIST_ENTRIES			(1)
#endif

#ifndef EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED
    #define EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED		(1)
#endif

#ifndef EPGE_MAX_ONS_SERVICE_LISTS_SUPPORTED
    #define EPGE_MAX_ONS_SERVICE_LISTS_SUPPORTED        (1)
#endif

#ifndef EPGE_MAX_ONS_SEARCH_SERVICE_LISTS_SUPPORTED
    #define EPGE_MAX_ONS_SEARCH_SERVICE_LISTS_SUPPORTED (1)
#endif

#ifndef EPGE_PREV_ONS_MAX_STORED_SERVICES
    #define EPGE_PREV_ONS_MAX_STORED_SERVICES			(0)
#endif

#ifndef EPGE_MAX_OTHER_NETWORK_SERVICES_STORED
    #define EPGE_MAX_OTHER_NETWORK_SERVICES_STORED		(1)
#endif


/********************************************************************/
/*                      IP                                          */
/********************************************************************/
#ifndef EPGE_MAX_OIG_RESPONSE_BUFFER_SIZE
    #define EPGE_MAX_OIG_RESPONSE_BUFFER_SIZE               (1)
#endif

#ifndef EPGE_MAX_CONCURRENT_OIG_QUERY
    #define EPGE_MAX_CONCURRENT_OIG_QUERY                   (1)
#endif

#ifndef EPGE_IP_NUMBER_OF_SERVER_INFO_URL
    #define EPGE_IP_NUMBER_OF_SERVER_INFO_URL               (1)
#endif


/********************************************************************/
/*                      XTV                                         */
/********************************************************************/
#ifndef EPGE_MAX_CATALOG_SIZE
    #define EPGE_MAX_CATALOG_SIZE							(100)
#endif


#ifndef EPGE_MAX_ASSET_ID_LENGTH
    #define EPGE_MAX_ASSET_ID_LENGTH						(0)
#endif


#ifndef EPGE_MAX_FECM_LENGTH
    #define EPGE_MAX_FECM_LENGTH                            (0)
#endif


#ifndef EPGE_MAX_CONTENT_URL_LEN
    #define EPGE_MAX_CONTENT_URL_LEN                        (0)
#endif


#ifndef EPGE_MAX_XTV_BUFFER_SIZE
    #define EPGE_MAX_XTV_BUFFER_SIZE						(256)
#endif

/********************************************************************/
/*                      Remote Booking                              */
/********************************************************************/
#ifndef EPGE_MAX_REMOTE_BOOKING
    #define EPGE_MAX_REMOTE_BOOKING                 (1)
#endif

/********************************************************************/
/*                      EXTEVTSEARCH                                */
/********************************************************************/
#ifndef EPGE_EXTEVTSEARCH_MAX_SEARCH_EVENT
    #define EPGE_EXTEVTSEARCH_MAX_SEARCH_EVENT      (1)
#endif

/********************************************************************/
/*                      PPV                                         */
/********************************************************************/
#ifndef EPGE_PPV_MAX_NUMBER_OF_OFFERS
    #define EPGE_PPV_MAX_NUMBER_OF_OFFERS            (4)
#endif

/********************************************************************/
/*                          BISS                                    */
/********************************************************************/
#ifdef FEATURE_BISS
 #ifndef EPGE_MAX_BISS_WORD_IN_CATALOG
  #define EPGE_MAX_BISS_WORD_IN_CATALOG             (5)
 #endif
#else
 #define EPGE_MAX_BISS_WORD_IN_CATALOG				(0)
#endif

/********************************************************************/
/*                      EPG bits into                               */
/********************************************************************/
#ifndef EPGE_MAX_EPG_BIT_INFO_LENGTH
    #define EPGE_MAX_EPG_BIT_INFO_LENGTH                    (0)
#endif

/* This is the size of bytes allocated in EPG private catalog property for
EPG to store purchase fail info */
#ifndef EPGE_MAX_EPG_PURCHASE_FAIL_INFO_LEN
    #define EPGE_MAX_EPG_PURCHASE_FAIL_INFO_LEN				(0)
#endif /* EPGE_MAX_EPG_PURCHASE_FAIL_INFO_LEN */

/********************************************************************/
/*                  Tuner configuration                             */
/********************************************************************/
#ifndef EPGE_DEFAULT_ACTIVE_NUM_OF_LNB
    #define EPGE_DEFAULT_ACTIVE_NUM_OF_LNB                  (4)
#endif

/* This value can be overridden from project defines.mk file */
#ifndef EPGE_MAX_NUM_TUNERS
    #define EPGE_MAX_NUM_TUNERS                      (2)
#endif

#ifndef EPGE_MAX_NUM_USER_TUNERS
    #define EPGE_MAX_NUM_USER_TUNERS                 (2)
#endif

/********************************************************************/
/*                      APP_STACK_SIZE                              */
/********************************************************************/
#ifndef EPGE_APPSTACK_SIZE
    #define EPGE_APPSTACK_SIZE (8000)
#endif

/********************************************************************/
/*                          OTHERS                                  */
/********************************************************************/
#ifndef EPGE_DVBSIM_MAX_NUM_SERVICES
    #define EPGE_DVBSIM_MAX_NUM_SERVICES                    (250)
#endif

#ifndef EPGE_MAX_PRICE_STRING_LENGTH
    #define EPGE_MAX_PRICE_STRING_LENGTH                    (48)
#endif

#ifndef EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN
    #define EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN            (1)
#endif

/********************************************************************/
/*                      Service List                                */
/********************************************************************/
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
#ifndef EPGE_MAX_EPG_SERVICE_LIST
    #define EPGE_MAX_EPG_SERVICE_LIST						(6)
#endif

#ifndef EPGE_MAX_FILTERED_BAT_LIST
    #define EPGE_MAX_FILTERED_BROADCASTER_LIST              (3)
#else

    #define EPGE_MAX_FILTERED_BROADCASTER_LIST				(EPGE_MAX_FILTERED_BAT_LIST)
#endif

#ifndef EPGE_MAX_FILTER_COUNT
    #define EPGE_MAX_FILTER_COUNT							(4)
#endif

#ifndef EPGE_MAX_FILTERED_FAVOURITE_LIST
    #define EPGE_MAX_FILTERED_FAVOURITE_LIST				(EPGE_NV_MAX_NUM_USERS + 1)
#endif

#ifndef EPGE_MAX_FILTERED_SKIPPED_LIST
    #define EPGE_MAX_FILTERED_SKIPPED_LIST                  (EPGE_NV_MAX_NUM_USERS + 1)
#endif

#endif

/********************************************************************/
/*                  STBS configration                               */
/********************************************************************/
#ifndef EPGE_STBS_BOUQUET_ID
    #define EPGE_STBS_BOUQUET_ID              (24770)
#endif


/********************************************************************/
/*                      OTHERS                                      */
/********************************************************************/
#ifndef MAX_IP_ADDR_LIST_SIZE
    #define MAX_IP_ADDR_LIST_SIZE							(1)
#endif

#ifndef EPGE_MAX_NUMBER_OF_EVENTS_IN_OFFER_EVENT_LIST
    #define EPGE_MAX_NUMBER_OF_EVENTS_IN_OFFER_EVENT_LIST    (20)
#endif

#ifndef EPGE_PROGRAM_OFFER_PAGE_SIZE
    #define EPGE_PROGRAM_OFFER_PAGE_SIZE                     (10)
#endif

#ifndef EPGE_MAX_EMM_PUSH_SUPPORTED
    #define EPGE_MAX_EMM_PUSH_SUPPORTED                      (10)
#endif

#ifndef EPGE_MAX_NUM_PUSH_SIGNUP
    #define EPGE_MAX_NUM_PUSH_SIGNUP						(50)
#endif

/*The maximum num of signup supported for series    */
#ifndef EPGE_MAX_NUM_COLLECTION_SIGNUP
    #define EPGE_MAX_NUM_COLLECTION_SIGNUP					(25)
#endif

/*The maximum num of series transcode signup    */
#ifndef EPGE_MAX_NUM_COLLECTION_TRANSCODE_SIGNUPS
    #define EPGE_MAX_NUM_COLLECTION_TRANSCODE_SIGNUPS		(75)
#endif

/*The maximum num of transcode signup supported per series    */
#ifndef EPGE_MAX_NUM_COLLECTION_SERIES_TRANSCODE_PER_SIGNUP
    #define EPGE_MAX_NUM_COLLECTION_SERIES_TRANSCODE_PER_SIGNUP    (3)
#endif

/*The maximum num of signup supported for Prime Time Recording*/
#ifndef EPGE_MAX_NUM_PRIMETIME_COLLECTION_SIGNUP
    #define EPGE_MAX_NUM_PRIMETIME_COLLECTION_SIGNUP        (2)
#endif

#ifndef EPGE_MAX_GRID_SERVICES
    #define EPGE_MAX_GRID_SERVICES							(1)
#endif

#ifndef EPGE_MAX_TITLE_LENGTH
    #define EPGE_MAX_TITLE_LENGTH							(1)
#endif

#ifndef EPGE_MAX_SYNOPSIS_LENGTH
    #define EPGE_MAX_SYNOPSIS_LENGTH						(1)
#endif

#ifndef EPGE_MAX_SW_VERSION_SIZE
    #define EPGE_MAX_SW_VERSION_SIZE						(12)
#endif /* EPGE_MAX_SW_VERSION_SIZE */

#ifndef EPGE_MAX_NUM_SYM_RATE
    #define EPGE_MAX_NUM_SYM_RATE                           (1)
#endif

#ifndef EPGE_MAX_NUM_MODULATION
    #define EPGE_MAX_NUM_MODULATION                         (1)
#endif

#ifndef EPGE_MAX_NUM_TRANS_MODE
    #define EPGE_MAX_NUM_TRANS_MODE							(1)
#endif

#ifndef EPGE_MAX_NUM_CONSTELLATION
    #define EPGE_MAX_NUM_CONSTELLATION						(1)
#endif

#ifndef EPGE_MAX_NUM_CODE_RATE
    #define EPGE_MAX_NUM_CODE_RATE							(1)
#endif

#ifndef EPGE_MAX_NUM_GUARD_INTERVAL
    #define EPGE_MAX_NUM_GUARD_INTERVAL						(1)
#endif

#ifndef EPGE_MAX_NUM_TERRESTRIAL_PARAM
    #define EPGE_MAX_NUM_TERRESTRIAL_PARAM					(1)
#endif

#ifndef EPGE_MAX_TERRESTRIAL_MFN_DELIVERIES
    #define EPGE_MAX_TERRESTRIAL_MFN_DELIVERIES				(1)
#endif

/*******************************************************
 EPGE_NV_MAX_DU_URI_SIZE -
    Used for those projects that are using DU over IP.

    Projects that are redefining this size shall write
        the NVRAM MAPPER to keep the NVRAM data integrity.

*******************************************************/
#ifndef EPGE_MAX_HOUSE_KEEPING_ACTIVITY_SET
    #define EPGE_MAX_HOUSE_KEEPING_ACTIVITY_SET				(10)
#endif

#ifndef EPGE_NUM_MAX_ACTIVITIES_PER_SET
    #define EPGE_NUM_MAX_ACTIVITIES_PER_SET					(10)
#endif

#ifndef EPGE_MAX_WAKEUP_ALARM_DURATION
    #define EPGE_MAX_WAKEUP_ALARM_DURATION					(30)
#endif

/*********************************************************************************
 If configuration document or OCT support is not there in any of IPTV project then
  engine needs to configure the default EMM and SI multicast address with core.
  Thic count define maximum number of default multicast address.
**********************************************************************************/
#ifndef EPGE_MAX_IP_DEFAULT_MULTICAST_ADDR_LIST_SIZE
    #define EPGE_MAX_IP_DEFAULT_MULTICAST_ADDR_LIST_SIZE                (1)
#endif

/*Max number of linkage services*/
#ifndef EPGE_DVBSIM_MAX_NUM_LINKAGE_SERVICES
    #define EPGE_DVBSIM_MAX_NUM_LINKAGE_SERVICES (0)
#endif
/* Length of private data of the linkage services*/
#ifndef EPGE_MAX_LINKAGE_SERVICE_PRIVATE_DATA_LENGTH
    #define EPGE_MAX_LINKAGE_SERVICE_PRIVATE_DATA_LENGTH (0)
#endif

/*
Maximum number of services that can have a promo URL associated with it.
With this definition, same memory will be allocated for storing service specific
promo URLs so that, at max, every service can have a URL associated with it.
To be used incase FEATURE_PROMO_EX_SUPPORT is defined.
*/
#ifndef EPGE_MAX_NUM_SERVICES_WITH_PROMO_URL
    #define EPGE_MAX_NUM_SERVICES_WITH_PROMO_URL (1)
#endif

/*
Maximum length of the Promo URL. Same value is considered as max for service
specific URL, poster URL, interactive portal URL. To be used incase
FEATURE_PROMO_EX_SUPPORT is defined.
*/
#ifndef EPGE_MAX_PROMO_URL_LEN_STORED
    #define EPGE_MAX_PROMO_URL_LEN_STORED (1)
#endif

/*
Maximum number of promo events being showcased in dedicated screen.
To be used incase FEATURE_PROMO_EX_SUPPORT is defined.
*/
#ifndef EPGE_MAX_NUM_PROMO_EVENT
    #define EPGE_MAX_NUM_PROMO_EVENT (4)
#endif


#ifndef EPGE_MAX_NUM_PROMO_SERVICE
    #define EPGE_MAX_NUM_PROMO_SERVICE (50)
#endif

#ifndef EPGE_MAX_NUM_PROMO_SERV_URLS
    #define EPGE_MAX_NUM_PROMO_SERV_URLS (50)
#endif

/*
Maximum DLNA device discovery sessions required for project, to be opened
simultaneously. Each session is opened for discovering devices of a specific
DLNA Device Type.
*/
#ifndef MAX_DLNA_DEVICE_DISCOVERY_SESSIONS_SUPPORTED
    #define MAX_DLNA_DEVICE_DISCOVERY_SESSIONS_SUPPORTED (1)
#endif

/*
Maximum simultaneous browse requests to be processed for the project requirements.
*/
#ifndef MAX_DLNA_BROWSE_REQUESTS_SUPPORTED
    #define MAX_DLNA_BROWSE_REQUESTS_SUPPORTED (3)
#endif

/*
Maximum results that can be fetched in each response for a browse request.
Application gets one resposne per browse request.
*/
#ifndef MAX_RESULTS_PER_DLNA_BROWSE_REQUEST
    #define MAX_RESULTS_PER_DLNA_BROWSE_REQUEST (8)
#endif

#ifndef EPGE_NV_NUM_GIRGIT_EMM_CFG
    #define EPGE_NV_NUM_GIRGIT_EMM_CFG  (0)
#endif


#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT

/********************************************************************/
/*                      CRITICAL ERROR                                       */
/********************************************************************/

#ifndef EPGE_NV_MAX_CRITICAL_ERROR_MSG_SIZE
    #define EPGE_NV_MAX_CRITICAL_ERROR_MSG_SIZE (256)
#endif

#ifndef EPGE_NV_MAX_CRITICAL_ERRORS
    #define EPGE_NV_MAX_CRITICAL_ERRORS                 (0)
#endif

/********************************************************************/
/*                      ONSIM                                       */
/********************************************************************/
/* The actual value is defined in memcfg.h*/
#ifndef EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME
    #define EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME   (11)
#endif

/********************************************************************/
/*                      Remote Booking                              */
/********************************************************************/
#ifndef EPGE_NV_MAX_REMOTE_BOOKING
    #define EPGE_NV_MAX_REMOTE_BOOKING              (1)
#endif

/********************************************************************/
/*                      PPV                                         */
/********************************************************************/
#ifndef EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE
    #define EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE               (1)
#endif

/********************************************************************/
/*                          BISS                                    */
/********************************************************************/
#ifndef EPGE_NV_MAX_BISS_WORDS
    #define EPGE_NV_MAX_BISS_WORDS                  (1)
#endif

#ifndef EPGE_NV_MAX_BISS_WORD_LENGTH
    #define EPGE_NV_MAX_BISS_WORD_LENGTH                (6)
#endif

#ifndef EPGE_NV_BISS_START_USER_INDEX
    #define EPGE_NV_BISS_START_USER_INDEX                  (0)
#endif

#ifndef EPGE_NV_MAX_BISS_KEYS_PER_SERVICE
    #define EPGE_NV_MAX_BISS_KEYS_PER_SERVICE    (EPGE_NV_MAX_BISS_WORDS)
#endif

/********************************************************************/
/*                          OTHERS                                  */
/********************************************************************/
#ifndef EPGE_NV_MAX_EVENT_NAME_SIZE
    #define EPGE_NV_MAX_EVENT_NAME_SIZE			(32)
#endif

/*
Default value is 1 as we store all the Fav. services in one go.
*/
#ifndef EPGE_NV_FAV_SERVICES
    #define EPGE_NV_FAV_SERVICES				(1)
#endif

#ifndef EPGE_NV_MAX_USER_VIDEO_MODES
    #define EPGE_NV_MAX_USER_VIDEO_MODES		(8)
#endif

/* Max size of the favourite user name */
#ifndef EPGE_NV_MAX_USER_NAME
    #define     EPGE_NV_MAX_USER_NAME           (10)
#endif

#ifndef EPGE_NV_MAX_PROFILE_CONFIG_BYTES
    #define EPGE_NV_MAX_PROFILE_CONFIG_BYTES    (16)
#endif

#ifndef EPGE_NV_MAX_SATELLITE_NAME
    #define EPGE_NV_MAX_SATELLITE_NAME          (16)
#endif

#ifndef EPGE_NV_CALLER_ID_BUFFER_SIZE
    #define EPGE_NV_CALLER_ID_BUFFER_SIZE       (14)
#endif

/*Below length indicate the maximum length for extra data filed of NVRAM_BOOKED_PROGRAM structure*/
/* Since extra data filed goes added instead of nvod_evt_ref so by default length will be 8 byte same as nvod_evt_ref field*/
#ifndef EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM
    #define EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM     (8)
#endif

/*In old memcfg.h, there were two seperate macros for number of PPV bookings in PVR and Zapper Boxes.
Now only one macro exists for defining number of allowed PPV bookings*/
#ifndef EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS
    #define EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS            (0)
#endif

#ifndef EPGE_NV_NUM_CURRENCY_FORMAT
    #define EPGE_NV_NUM_CURRENCY_FORMAT					(0)
#endif

#ifndef EPGE_NV_NUM_CARD_PPV_SLOT
    #define EPGE_NV_NUM_CARD_PPV_SLOT					(0)
#endif

/*******************************************************
 EPGE_NV_MAX_DU_URI_SIZE -

    Used for those projects that are using DU over IP.

    Projects that are redefining this size shall write
        the NVRAM MAPPER to keep the NVRAM data integrity.

*******************************************************/
#ifndef EPGE_NV_MAX_DU_URI_SIZE
    #define EPGE_NV_MAX_DU_URI_SIZE             (1)
#endif /* EPGE_NV_MAX_DU_URI_SIZE */

#ifndef EPGE_NV_MAX_SECONDARY_PIN_CONTROL
#define EPGE_NV_MAX_SECONDARY_PIN_CONTROL       (0)
#endif /*EPGE_NV_MAX_ENTRY_POINTS*/

/*****************************************************
The maximum server address length, port lenght and servers
******************************************************/
#ifndef EPGE_NV_MAX_SERVER_ADDRESS_LENGTH
    #define EPGE_NV_MAX_SERVER_ADDRESS_LENGTH		(255)  /* Length of the server address */
#endif /* EPGE_NV_MAX_SERVER_ADDRESS_LENGTH */

#ifndef EPGE_NV_MAX_PORT_NUM_LENGTH
    #define EPGE_NV_MAX_PORT_NUM_LENGTH				(6)
#endif /* EPGE_NV_MAX_PORT_NUM_LENGTH */

#ifndef EPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO
    #define EPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO	(0)  /*Number of server information to be stored in NVRAM*/
#endif /* EPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO */

#ifndef EPGE_NV_NUM_EULA_SETTINGS
    #define EPGE_NV_NUM_EULA_SETTINGS	(0)  /*Number of EULA settings  to be stored in NVRAM*/
#endif /* EPGE_NV_NUM_EULA_SETTINGS */


/*****************************************************
                Maximum Pluggable Device info stored in NVRAM
******************************************************/
#ifndef EPGE_NV_MAX_STORAGE_DEVICE
    #define EPGE_NV_MAX_STORAGE_DEVICE  (5)
#endif

#ifndef EPGE_NV_MAX_THEME_INFO
    #define EPGE_NV_MAX_THEME_INFO      (0)
#endif

/*********************************************************************************
Number of Screen Saver Settings fields stored in EPG NVRAM area.
This can be just either 0 or 1. Bye defualt set to 0.
***********************************************************************************/
#ifndef EPGE_NV_NUM_SCREENSAVER_SETTINGS
    #define EPGE_NV_NUM_SCREENSAVER_SETTINGS  (0)
#endif

/*********************************************************************************
 If configuration document or OCT support is not there in any of IPTV project then
  engine needs to configure the default EMM and SI multicast address with core.
  Thic count define maximum number of default multicast address.
**********************************************************************************/
/* If Storage Device Control is not defined by project then engine needs to define it to 0. */
#ifndef EPGE_NV_ENABLE_STORAGE_DEVICE_CONTROL
    #define EPGE_NV_ENABLE_STORAGE_DEVICE_CONTROL  (0)
#endif

/* If Front end config type is not defined by project then engine needs to define it to 0. */
#ifndef EPGE_NV_FRONTEND_CONFIG_TYPE
    #define EPGE_NV_FRONTEND_CONFIG_TYPE  (0)
#endif

/*If network connection path is not defined by project then engine needs to define it to 0. */
#ifndef EPGE_NV_MAX_NETWORK_CONNECTION_PATH
    #define EPGE_NV_MAX_NETWORK_CONNECTION_PATH  (0)
#endif
/*This is related to EPGE_NV_MAX_NETWORK_CONNECTION_PATH.
If EPGE_NV_MAX_NETWORK_CONNECTION_PATH is defined, projects to define EPGE_NV_MAX_PORT also */
#ifndef EPGE_NV_MAX_PORT
    #define EPGE_NV_MAX_PORT  (1)
#endif


/* If Front end type is not defined by project then engine needs to define it to 0. */
#ifndef EPGE_NV_ENABLE_FRONT_END_TYPE
    #define EPGE_NV_ENABLE_FRONT_END_TYPE  (0)
#endif

    /* Number of passphrases for each table type */
#ifndef EPGE_NV_MAX_PASS_PHRASE_COUNT
    #define EPGE_NV_MAX_PASS_PHRASE_COUNT                   (2)
#endif

    /* Number of bytes of the passphrases that are changeable */
#ifndef EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES
    #define EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES        (2)
#endif

#ifndef EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES
        #define EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES (0)
#endif

#ifndef EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES
        #define EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES (0)
#endif

/* This will be used to add NVRAM structure for broadcaster defined service feature.
   If project wants to use this feature, this should be defined to (1) in
   memcfg_project.h */
#ifndef EPGE_NV_NUM_STARTUP_SERVICE
    #define EPGE_NV_NUM_STARTUP_SERVICE (0)
#endif

#ifndef EPGE_NV_NUM_MEDIA_CONTROL
    #define EPGE_NV_NUM_MEDIA_CONTROL (0)
#endif

/* Below macro is to configure the count of EPG service list information.in NVRAM
   This macro is used to allocate the NVRAM space for _NVRAM_EPG_SERVICE_LIST_INFO.
*/
#ifndef EPGE_NV_MAX_EPG_SERVICE_LIST_INFO_COUNT
    #define EPGE_NV_MAX_EPG_SERVICE_LIST_INFO_COUNT (0)
#endif

/* Default defines for Profile related memcfg defines */

/* This macro defines the maximum number of allowed services per each Profile Service List */
#ifndef EPGE_NV_MAX_NUM_PROFILE_SERVICES
    #define EPGE_NV_MAX_NUM_PROFILE_SERVICES        (0)
#endif

/* This macro defines the maximum number of users / profiles that need Profile Service List */
#ifndef EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST
    #define EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST   (0)
#endif
/* This macro defines the maximum number of wifi informations per access point.
   This macro is used to allocate the NVRAM space for NVRAM_WIFI_INFO.*/
#ifndef EPGE_NV_WIFI_INFO_COUNT
    #define EPGE_NV_WIFI_INFO_COUNT (0)
#endif

/* This macro defines the maximum number of friendy name size in SDP-in house setup */
#ifndef EPGE_NV_MAX_FRIENDLY_NAME_SIZE
    #define EPGE_NV_MAX_FRIENDLY_NAME_SIZE (32)
#endif

/* This macro defines the num of records for Upnp Device settings in SDP-in house setup */
#ifndef EPGE_NV_NUM_UPNP_DEVICE_CFG
    #define EPGE_NV_NUM_UPNP_DEVICE_CFG (0)
#endif

#ifndef EPGE_NV_MAX_DYNAMIC_BLOCK_MENU_ITEM_COUNT
    #define EPGE_NV_MAX_DYNAMIC_BLOCK_MENU_ITEM_COUNT   (0)
#endif

#ifndef EPGE_NV_ENABLE_ACTIVE_AV_OUTPUT_PORT
    #define EPGE_NV_ENABLE_ACTIVE_AV_OUTPUT_PORT   (0)
#endif

#ifndef EPGE_NV_MAX_CUSTOM_SERVICES
    #define EPGE_NV_MAX_CUSTOM_SERVICES             (0)
#endif

#ifndef EPGE_NV_MAX_SKIPPED_SERVICES
    #define EPGE_NV_MAX_SKIPPED_SERVICES                 (0)
#endif

#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */
/*
Maximum search history that can be stored in NVRAM or SDRAM based on the
client configuration i.e. BufferToGlobalSearchHistory()
Again this macro will be used only if FEATURE_GLOBAL_SEARCH is used.
As the same macro is being used for storing the search history in RAM if the
client macro is false, hence at least 1 history storage shall be permitted.
*/
#ifndef EPGE_MAX_SEARCH_HISTORY_INFO
    #define EPGE_MAX_SEARCH_HISTORY_INFO       (1)
#endif

/*
Maximum search history string that can be stored in NVRAM or SDRAM based on the
client configuration i.e. BufferToGlobalSearchHistory()
Again this macro will be used only if FEATURE_GLOBAL_SEARCH is used.
This is not client configurable at present. Default value is 64 bytes maximum.
*/
#ifndef EPGE_MAX_SEARCH_STRING_LEN
    #define EPGE_MAX_SEARCH_STRING_LEN           (64)
#endif

/* If Long/Repeat Enhance key feature is enabled, below macro is used to configure
   the number of EPG Enhanced keys. This macro is used to allocate the array space
   for APPMGR_ENHANCE_KEY_CONFIG stucture. Default value should be provided in the
   mem config of the respective project. It will tell to engine the total no of enhance key
   supported. With this count app manager maintains the table to maintain local cache
   for key event handling
*/
#ifndef EPGE_MAX_ENHANCED_KEY_MAP_COUNT
    #define EPGE_MAX_ENHANCED_KEY_MAP_COUNT         (16)
#endif

/*This is required for Non TLV code , Even non TLv code will use below macro
for All the Nvram operation*/
#ifndef EPGE_NV_MAX_SEARCH_STRING_LEN
    #define EPGE_NV_MAX_SEARCH_STRING_LEN        (EPGE_MAX_SEARCH_STRING_LEN)
#endif

/* This macro defines the maximum number of Filtered Profile Service Lists needed for the project */
#ifndef EPGE_MAX_FILTERED_PROFILE_SERVICE_LIST
    #define EPGE_MAX_FILTERED_PROFILE_SERVICE_LIST       (EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST)
#endif

#ifndef EPGE_NV_NUM_AUTO_FAV_CONFIG
    #define EPGE_NV_NUM_AUTO_FAV_CONFIG  (0)
#endif

/* NOTE: This configuration is used by Statistics Engine and it is defined by
   defines.mk file - This cannot be overidden by memcfg_project.h file */

#ifdef SE_MAX_NUMBER_OF_WEEKS
    #define EPGE_NV_MAX_AUTO_FAV_WEEKS    (SE_MAX_NUMBER_OF_WEEKS)
#else
    #define EPGE_NV_MAX_AUTO_FAV_WEEKS    (4)
#endif


#ifndef EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES
    #define EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES (5)
#endif

#ifndef EPGE_NV_MAX_CUG_INFO_LENGTH
    #define EPGE_NV_MAX_CUG_INFO_LENGTH             (0)
#endif

#ifndef EPGE_NV_MAX_CUG_INFO_COUNT
    #define EPGE_NV_MAX_CUG_INFO_COUNT              (0)
#endif

#ifndef EPGE_NV_MAX_SERVER_URL_INFO_COUNT
    #define EPGE_NV_MAX_SERVER_URL_INFO_COUNT      (0)
#endif

#ifndef EPGE_NV_MAX_QRCODE_URL_INFO_COUNT
    #define EPGE_NV_MAX_QRCODE_URL_INFO_COUNT               (0)
#endif

#ifndef EPGE_MAX_QRCODE_URL_LEN
    #define EPGE_MAX_QRCODE_URL_LEN                 (1)
#endif

#ifndef EPGE_MAX_SERVER_URL_LEN
    #define EPGE_MAX_SERVER_URL_LEN					(0)
#endif

#ifndef EPGE_MAX_GROUP_ID_LENGTH
    #define EPGE_MAX_GROUP_ID_LENGTH				(64)
#endif
/*
Maximum content Id string of Wish List that can be stored in NVRAM or
SDRAM based on the client configuration.
*/
#ifndef EPGE_NV_MAX_LOCATOR_URI_LENGTH
    #define EPGE_NV_MAX_LOCATOR_URI_LENGTH				(0)
#endif

#ifndef EPGE_NV_MAX_WISH_LIST_SIZE
    #define EPGE_NV_MAX_WISH_LIST_SIZE					(0)
#endif

#ifndef EPGE_MAX_STATIC_BLOCK_MENU_ITEM_COUNT
    #define EPGE_MAX_STATIC_BLOCK_MENU_ITEM_COUNT		(0)
#endif

#ifndef EPGE_MAX_BLOCKED_MENU_ITEM_COUNT
    #define EPGE_MAX_BLOCKED_MENU_ITEM_COUNT (EPGE_NV_MAX_DYNAMIC_BLOCK_MENU_ITEM_COUNT + \
        EPGE_MAX_STATIC_BLOCK_MENU_ITEM_COUNT)
#endif

#ifndef EPGE_MAX_NUMBER_OF_FOLDERS
    #define EPGE_MAX_NUMBER_OF_FOLDERS            (6)
#endif

#ifndef EPGE_MAX_NUMBER_OF_CONTEXTS
    #define EPGE_MAX_NUMBER_OF_CONTEXTS            (1)
#endif

/* Below configuration is used to configure the total number of subscription
 * history entries allowed to store in NVRAM for Group Assets */
#ifndef EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS
    #define EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS    (0)
#endif

/* Maximaum size of the buffer to allocated and to be given to Core for
    retrieval of auxillary private data defaut value is given as 1024 Bytes */
#ifndef EPGE_MAX_AUX_DATA_LENGTH
#define EPGE_MAX_AUX_DATA_LENGTH         (0x400)
#endif /* EPGE_MAX_AUX_DATA_LENGTH */

/* Default size of Temporary buffer to cache the diagnostic info requested
   for individual component.*/
#ifndef EPGE_DEBUG_DIAGNOSTICS_BUFFER_SIZE
#define EPGE_DEBUG_DIAGNOSTICS_BUFFER_SIZE          (0)
#endif

#ifndef EPGE_MAX_NETWORK_INFO_POINTS
#define EPGE_MAX_NETWORK_INFO_POINTS                    (1)
#endif

#ifndef EPGE_NV_MAX_UDN_SIZE
	#define EPGE_NV_MAX_UDN_SIZE                           (42)
#endif

#ifndef EPGE_NV_MAX_UUID_SIZE
    #define EPGE_NV_MAX_UUID_SIZE                       (42)
#endif

#ifndef EPGE_NV_NUM_MEDIASERVER_SETTINGS
	#define EPGE_NV_NUM_MEDIASERVER_SETTINGS            (0)
#endif

#ifndef EPGE_NV_MAX_WISH_LIST_EX_DATA_LENGTH
    #define EPGE_NV_MAX_WISH_LIST_EX_DATA_LENGTH            (0)
#endif

#ifndef EPGE_NV_MAX_WISH_LIST_EX_ITEMS
    #define EPGE_NV_MAX_WISH_LIST_EX_ITEMS             (0)
#endif

#ifndef EPGE_NV_MAX_EPG_PREF_LANG
    #define EPGE_NV_MAX_EPG_PREF_LANG             (0)
#endif

#ifndef MAX_COUNTRY_NAME_LENGTH
    #define MAX_COUNTRY_NAME_LENGTH                     (64)
#endif

/* Maximaum audio languages per PMT defined in core as 20 only
  In sienq.h file and the define is MAXIMUM_AUDIO_IN_SINGLE_PMT */

#ifndef EPGE_MAX_NUM_AUDIO_LANGUGES_PER_SERVICE
    #define EPGE_MAX_NUM_AUDIO_LANGUGES_PER_SERVICE                     (20)  //MAXIMUM_AUDIO_IN_SINGLE_PMT
#endif

#ifndef EPGE_MAX_REMOTE_ACTION_PURCHASE_STATUS_SLOT
#define EPGE_MAX_REMOTE_ACTION_PURCHASE_STATUS_SLOT    (1)
#endif

/********************************************************************/
/*                  Pre-Integrated OTT Application                  */
/********************************************************************/
#ifndef EPGE_MAX_PRE_INT_OTT_APPLICATION
#define EPGE_MAX_PRE_INT_OTT_APPLICATION                (3)
#endif

#endif /* _MEMCFG_H_ */
