/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA
*  Task/Module Name    :
*  File Name           : gsa.h
*  Author              : Felix J/Chethan R
*  Originated          :
*
*  Description         : Interface of the GSA Engine
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/**
 * @mainpage GLOBAL SEARCH AGGREGATOR (GSA)
    @section Introduction
    Global Search Aggregator,a Common Middleware Component(CMC) is used to perform searches
    on several sources (e.g. Broadcast Catalog, VOD, Local Recordings,Remote recordings,Networked UPnP devices)
    at once and aggregate the search results.
    GSA provides a set of interfaces to application to enable different type of searches
    - Content Search - Criteria based search.Please refer @ref GSA_Search
    - Keyword Search - Autocomplete/Auto suggestion based search.Please refer @ref GSA_Autocomplete
    - Advanced Search - Query based search.Please refer @ref GSA_Query

    GSA also offers a unified interface to Plugins so that search can be effectively
    intiated to requested sources
 */

#ifndef _INCLUDE_GSA_H_DEFINED_
#define _INCLUDE_GSA_H_DEFINED_
#include "systemutil_dlist.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"

#include "gsa_types.h"


/** @defgroup GSA_GENERAL_DEFINITIONS GSA General Definitions */

/** @{ */
#define GSA_IF_ID                   (1U)            /*! @brief Interfac ID for GSA component*/

/** @brief Successful API execution */
#define GSA_API_STATUS_OK                    (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, SEVERITY_NONE,    GSA_STATUS_OK))

/** @brief API to be executed asynchronously */
#define GSA_API_STATUS_ASYNC                 (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, SEVERITY_SEVERE,  GSA_STATUS_ASYNC))

/** @brief Unsuccessful API execution */
#define GSA_API_STATUS_NOT_OK                (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, SEVERITY_SEVERE,  GSA_STATUS_NOT_OK))

/** @brief Invalid/Bad API parameters. */
#define GSA_API_STATUS_INVALID_PARAM         (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, SEVERITY_SEVERE,  GSA_STATUS_INVALID_PARAM))

/** @brief GSA out of memory */
#define GSA_API_STATUS_OUT_OF_MEMORY         (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, SEVERITY_SEVERE,  GSA_STATUS_OUT_OF_MEMORY))

/** @brief GSA out of resource */
#define GSA_API_STATUS_OUT_OF_RESOURCE       (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, SEVERITY_SEVERE,  GSA_STATUS_OUT_OF_RESOURCE))

/** @brief Illegal Operation */
#define GSA_API_STATUS_ILLEGAL_OPERATION     (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, SEVERITY_SEVERE,  GSA_STATUS_ILLEGAL_OPERATION))

/** @brief Failed Operation */
#define GSA_API_STATUS_FAILED                (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID,GSA_IF_ID,  SEVERITY_SEVERE, GSA_STATUS_FAILED))

/** @brief Not supported */
#define GSA_API_STATUS_NOT_SUPPORTED         (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID,GSA_IF_ID,  SEVERITY_SEVERE, GSA_STATUS_NOT_SUPPORTED))

/** @brief Used for setting the search target type. This Target type should be used by clients to select the appropriate source.
    Ex: If DVR content is needed only from LOCAL & not from REMOTE then Target can be set as only LOCAL only with this parameter */
typedef uint32_t GSA_SEARCH_TARGET_MASK;

/** @brief Used for getting the group ID of the assets which is grouped together */
typedef SYSTEMSTRING_Handle GSA_GROUP_ID;

/** @brief Used for setting the various search source bit masks. */
typedef uint32_t GSA_SEARCH_SOURCE_MASK;

/** @brief Used for setting the search source type. */
typedef uint32_t GSA_SEARCH_SOURCE;

/** @brief Used for setting the search Filed type. */
typedef uint32_t GSA_SEARCH_FILED_TYPE;

/** @brief GSA API return status */
typedef uint32_t GSA_API_STATUS;

/** @brief Used by the API caller to establish the context of the GSA call-back fucntions */
typedef uint32_t GSA_USER_COOKIE;

/** @brief Handle to a Parameter Bag */
#ifdef ENABLE_LP64_SUPPORT
typedef uintptr_t  GSA_PARAMETER_BAG;
#else
typedef uint32_t GSA_PARAMETER_BAG;
#endif /* ENABLE_LP64_SUPPORT */

/** @brief Handle to a Result extended field parambag */
typedef GSA_PARAMETER_BAG GSA_RESULT_EXT_FIELD_PARAMETER_BAG;

/** @brief Handle to a string defined using the SYSTEM STRING library. */
typedef SYSTEMSTRING_Handle GSA_SYSTEM_STRING;

/** @brief Handle to a string defined using the SYSTEM STRING library. */
typedef SYSTEMLOCATOR_Handle GSA_SYSTEM_LOCATOR;

/** @brief Handle to a List defined using the DLIST library. */
typedef SYSTEMUTIL_DLIST_List_t GSA_RESULT_SYSTEM_DLIST;

/** @brief Handle to System Alarm. */
typedef SYSTEMALARM_ALARM_HANDLE GSA_ALARM_HANDLE;

/** @brief Handle to System Language. */
typedef SYSTEMLANG_ISO639 GSA_SYSTEMLANG_ISO639_HANDLE;

#ifdef MW_SERVICES_GSA_MAX_SEARCH_SESSIONS
#define GSA_MAX_SEARCH_SESSIONS                          (MW_SERVICES_GSA_MAX_SEARCH_SESSIONS)
#else
#define GSA_MAX_SEARCH_SESSIONS                          (32U) /*!< @brief Maximum Search Sessions supported. */
#endif /* MW_SERVICES_GSA_MAX_SEARCH_SESSIONS */

#ifdef MW_SERVICES_GSA_MAX_AC_SESSIONS
#define GSA_MAX_AUTOCOMPLETE_SESSIONS                    (MW_SERVICES_GSA_MAX_AC_SESSIONS)
#else
#define GSA_MAX_AUTOCOMPLETE_SESSIONS                    (32U) /*!< @brief Maximum Auto-complete Sessions supported. */
#endif /* MW_SERVICES_GSA_MAX_AC_SESSIONS */

#ifdef MW_SERVICES_GSA_MAX_QUERY_SESSIONS
#define GSA_MAX_QUERY_SESSIONS                           (MW_SERVICES_GSA_MAX_QUERY_SESSIONS)
#else
#define GSA_MAX_QUERY_SESSIONS                           (32U) /*!< @brief Maximum Query Sessions supported. */
#endif /* MW_SERVICES_GSA_MAX_QUERY_SESSIONS */

#ifdef MW_SERVICES_GSA_MAX_NUM_OF_PLUGINS
#define GSA_MAX_NUM_OF_PLUGINS                          (MW_SERVICES_GSA_MAX_NUM_OF_PLUGINS)
#else
#define GSA_MAX_NUM_OF_PLUGINS                          (32U)
#endif /* MW_SERVICES_GSA_MAX_NUM_OF_PLUGINS */

#ifdef MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN
#define GSA_MAX_CONTENT_IDENTIFIER_LEN                  (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN) /*!< @brief Maximum length of Content identifier */
/* Default maximum content identifier length defined in GSA makefile. */
#elif defined(GSA_DEFAULT_MAX_CONTENT_IDENTIFIER_LEN)
#define GSA_MAX_CONTENT_IDENTIFIER_LEN                  (GSA_DEFAULT_MAX_CONTENT_IDENTIFIER_LEN) /*!< @brief Maximum Default length of Content identifier */
#else
#define GSA_MAX_CONTENT_IDENTIFIER_LEN                  (1U)     /*!< @brief Maximum Default length of Content identifier */
#endif /* MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN */

#define GSA_MAX_NUM_OF_SERVERS                          GSA_MAX_NUM_OF_PLUGINS

#define GSA_DEFAULT_PARTIAL_THRESHOLD_VALUE              (0U)    /*!< @brief Default value of partial threshold */

#define GSA_DEFAULT_MAX_SEARCH_RESULTS_PER_SESSION       (50U)   /*!< @brief Default value of maximum results in a search session. */

#define GSA_DEFAULT_MAX_AUTOCOMPLETE_RESULTS_PER_SESSION (50U)   /*!< @brief Default value of maximum results in an auto-complete session. */

#define GSA_MAX_SORT_CRITERIA                            (10U)   /*!< @brief Maximum Sort criteria supported. */
#define GSA_MAX_SEARCH_SOURCES                           (32U)   /*!< @brief Maximum Search Sources supported. */
#define GSA_MAX_EPG_INFO_BITS                            (15U)   /*!< @brief Maximum EPG Info bits for an asset or event. */
#define GSA_MAX_RESULT_NAME_LENGTH                       (64U)   /*!< @brief Maximum Length of Result name string. */

#define GSA_MAX_THUMBNAIL_SIZE                           (64U)   /*!< @brief Maximum Length of Thumbnail url. */

#define GSA_MAX_SEARCH_STRING_LENGTH                     (64U)   /*!< @brief Maximum length of search string in bytes. */

#define GSA_MAX_AUTOCOMPLETE_STRING_LENGTH               (64U)   /*!< @brief Maximum length of autocomplete string in bytes. */

#define GSA_MAX_BROADCASTER_STRING_LENGTH                (64U)   /*!< @brief Maximum length of broadcaster string in bytes. */


/** @brief Enumeration listing the various status returned by GSA APIs.  */
typedef enum GSA_BASIC_STATUS_
{
    GSA_STATUS_OK                   =0U,             /*!< @brief Successful API execution */
    GSA_STATUS_ASYNC                =1U,             /*!< @brief API to be executed asynchronously */
    GSA_STATUS_NOT_OK               =2U,             /*!< @brief Unsuccessful API execution */
    GSA_STATUS_INVALID_PARAM        =3U,             /*!< @brief Invalid/Bad API parameters. */
    GSA_STATUS_OUT_OF_MEMORY        =4U,             /*!< @brief GSA out of memory */
    GSA_STATUS_OUT_OF_RESOURCE      =5U,             /*!< @brief GSA out of resource */
    GSA_STATUS_ILLEGAL_OPERATION    =6U,             /*!< @brief Illegal Operation */
    GSA_STATUS_FAILED               =7U,             /*!< @brief Failed Operation */
    GSA_STATUS_NOT_SUPPORTED        =8U              /*!< @brief Not supported */
}GSA_BASIC_STATUS;

/** @brief Enumeration listing the String types used in #GSA_STRING_DATA and #GSA_RESULT_STRING. */
typedef enum GSA_STRING_TYPE_
{
    GSA_STRING_TYPE_UNDEF,              /*!< @brief Undefined String type. */
    GSA_STRING_TYPE_PLAIN_STRING,       /*!< @brief Character Pointer used to set strings. */
    GSA_STRING_TYPE_SYSTEM_STRING,      /*!< @brief System String Library used to set strings. */
    GSA_STRING_TYPE_LAST_VALUE          /*!< @brief Last Value of String Type. */
}GSA_STRING_TYPE;


/** @brief Enumeration listing the languages in which a string can be set.
* @deprecated GSA_SEARCH_LANGUAGE is deprecated.
*/
typedef enum GSA_SEARCH_LANGUAGE_
{
    GSA_SEARCH_LANGUAGE_UNDEF,          /*!< @brief Undefined String Language type. */
    GSA_SEARCH_ISO639_DUTCH,            /*!< @brief Set the language to Dutch */
    GSA_SEARCH_ISO639_ENGLISH,          /*!< @brief Set the language to English */
    GSA_SEARCH_ISO639_FRENCH,           /*!< @brief Set the language to French */
    GSA_SEARCH_ISO639_GERMAN,           /*!< @brief Set the language to German */
    GSA_SEARCH_ISO639_HEBREW,           /*!< @brief Set the language to Hebrew */
    GSA_SEARCH_ISO639_HUNGARIAN,        /*!< @brief Set the language to Hungarian */
    GSA_SEARCH_ISO639_ITALIAN,          /*!< @brief Set the language to Italian */
    GSA_SEARCH_ISO639_KOREAN,           /*!< @brief Set the language to Korean */
    GSA_SEARCH_ISO639_NORWEGAIN,        /*!< @brief Set the language to Norwegian */
    GSA_SEARCH_ISO639_POLISH,           /*!< @brief Set the language to Polish */
    GSA_SEARCH_ISO639_PORTUGUESE,       /*!< @brief Set the language to Portuguese */
    GSA_SEARCH_ISO639_ROMANIAN,         /*!< @brief Set the language to Romanian */
    GSA_SEARCH_ISO639_RUSSIAN,          /*!< @brief Set the language to Russian */
    GSA_SEARCH_ISO639_SPANISH,          /*!< @brief Set the language to Spanish */
    GSA_SEARCH_ISO639_SWEDISH,          /*!< @brief Set the language to Swedish */
    GSA_SEARCH_ISO639_TURKISH,          /*!< @brief Set the language to Turkish */
    GSA_SEARCH_LANGUAGE_LAST_VALUE      /*!< @brief Last value of String Language type. */
}GSA_SEARCH_LANGUAGE;


/** @brief Enumeration listing the character encoding formats supported by GSA. */
typedef enum GSA_SEARCH_CHAR_ENCODING_
{
    GSA_SEARCH_CHAR_ENCODING_UNDEF,       /*!< @brief Undefined Character Encoding format. */
    GSA_ENCODING_DVB,                     /*!< @brief DVB string encoding.*/
    GSA_ENCODING_UTF8,                    /*!< @brief UTF-8 string encoding. */
    GSA_ENCODING_UTF16,                   /*!< @brief UTF-16 string encoding. */
    GSA_ENCODING_ISO_6937_DVB,            /*!< @brief DVB superset of Latin alphabet.*/
    GSA_ENCODING_ISO_8859_1,              /*!< @brief Latin Western European string encoding. */
    GSA_ENCODING_ISO_8859_2,              /*!< @brief Latin East European string encoding.*/
    GSA_ENCODING_ISO_8859_3,              /*!< @brief Latin South European string encoding.*/
    GSA_ENCODING_ISO_8859_4,              /*!< @brief Latin North and North-East European string encoding.*/
    GSA_ENCODING_ISO_8859_5,              /*!< @brief Latin/Cyrillic string encoding.*/
    GSA_ENCODING_ISO_8859_6,              /*!< @brief Latin/Arabic string encoding. */
    GSA_ENCODING_ISO_8859_7,              /*!< @brief Latin/Greek European string encoding.*/
    GSA_ENCODING_ISO_8859_8,              /*!< @brief Latin/Hebrew European string encoding.*/
    GSA_ENCODING_ISO_8859_9,              /*!< @brief Western European & Turkish string encoding. */
    GSA_ENCODING_ISO_8859_10,             /*!< @brief North European string encoding.*/
    GSA_ENCODING_ISO_8859_11,             /*!< @brief Thai string encoding.*/
    GSA_ENCODING_ISO_8859_12,             /*!< @brief Indian string encoding.*/
    GSA_ENCODING_ISO_8859_13,             /*!< @brief Baltic string encoding.*/
    GSA_ENCODING_ISO_8859_14,             /*!< @brief Cetlic string encoding. */
    GSA_ENCODING_ISO_8859_15,             /*!< @brief West European string encoding.*/
    GSA_ENCODING_ISO_10646_1,             /*!< @brief Basic multilingual plane string encoding. */
    GSA_ENCODING_BIG5_10646_1,            /*!< @brief Traditional chinese encoding. */
    GSA_ENCODING_UTF8_10646_1,            /*!< @brief Basic multilingual plane encoding. */
    GSA_ENCODING_KSC5601_1987,            /*!< @brief Korean string encoding.*/
    GSA_ENCODING_GB_2312_1980,            /*!< @brief Simplified chinese character string encoding.*/
    GSA_ENCODING_UNCHANGED,               /*!< @brief Keep original string encoding. ONLY to be used with GSA_GetBytes method*/
    GSA_SEARCH_CHAR_ENCODING_LAST_VALUE   /*!< @brief Last value of Character Encoding format. */
}GSA_SEARCH_CHAR_ENCODING;


/** @brief Enumeration listing the possible Search Result types supported by GSA. */
typedef enum GSA_RESULT_ELEMENT_TYPE_
{
    GSA_RESULT_ELEM_TYPE_UNDEF,                /*!< @brief Undefinded Result Element. */
    GSA_RESULT_ELEM_TYPE_SI_EVENT,             /*!< @brief Broadcast event. */
    GSA_RESULT_ELEM_TYPE_DVR_EVENT,            /*!< @brief Recorded event. */
    GSA_RESULT_ELEM_TYPE_VOD_ASSET,            /*!< @brief Video-On-Demand Asset. */
    GSA_RESULT_ELEM_TYPE_VOD_LIBRARY_ASSET,    /*!< @brief VOD Library Asset */
    GSA_RESULT_ELEM_TYPE_PDL_ASSET,            /*!< @brief Progressive-Download asset. */
    GSA_RESULT_ELEM_TYPE_CATCHUP_TV_ASSET,     /*!< @brief Catch-TV asset. */
    GSA_RESULT_ELEM_TYPE_RESTART_TV_ASSET,     /*!< @brief Restart-TV asset. */
    GSA_RESULT_ELEM_TYPE_DLNA_ASSET,           /*!< @brief DLNA Asset. */
    GSA_RESULT_ELEM_TYPE_GROUP_CONTENT,        /*!< @brief Group content. */
    GSA_RESULT_ELEM_TYPE_PURCHASE_HISTORY,     /*!< @brief purchase history record */
    GSA_RESULT_ELEM_TYPE_LAST_VALUE            /*!< @brief Last Value of Result Element Type. */
}GSA_RESULT_ELEMENT_TYPE;


/** @brief Enumeration listing the type of locator used in #GSA_LOCATOR. */
typedef enum GSA_LOCATOR_TYPE_
{
    GSA_LOCATOR_TYPE_UNDEF,                     /*!< @brief Undefined Locator type. */
    GSA_LOCATOR_TYPE_DVB_REF,                   /*!< @brief Locator is the DVB standard defined Event Reference. */
    GSA_LOCATOR_TYPE_PROGRAM_ID,                /*!< @brief Locator is the XTV defined Program ID. */
    GSA_LOCATOR_TYPE_ASSET_ID,                  /*!< @brief Locator is the Asset Program ID defined for VOD Assets. */
    GSA_LOCATOR_TYPE_SYSTEM_LOCATOR,            /*!< @brief Locator is the SYSTEM LOCATOR library. */
    GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR, /*!< @brief Locator is a serialized SYSTEM LOCATOR */
    GSA_LOCATOR_TYPE_SERVICE_REF,               /*!< @brief Locator is the DVB standard defiend Serivce Reference (#GSA_DVB_SERVICE_REF) */
    GSA_LOCATOR_TYPE_DLNA_OBJECT,               /*!< @brief Locator to identify the object. Consists of object ID
                                                      and the server URL the object belongs to*/
    GSA_LOCATOR_TYPE_LAST_VALUE                 /*!< @brief Last value of Locator type. */
}GSA_LOCATOR_TYPE;


/** @brief Enumeration listing the requirement of Next Character Support feature. */
typedef enum GSA_NEXT_CHAR_SUPPORT_
{
    GSA_NEXT_CHAR_SUPPORT_UNDEF,        /*!< @brief Undefined Next character support value. */
    GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED, /*!< @brief Next character support not required. */
    GSA_NEXT_CHAR_SUPPORT_REQUIRED,     /*!< @brief Next character support required. */
    GSA_NEXT_CHAR_SUPPORT_LAST_VALUE    /*!< @brief Last value of next character support. */
}GSA_NEXT_CHAR_SUPPORT;

/** @brief Enumeration listing the requirement of total available keyworos has be displayed or not. */
typedef enum GSA_DISPLAY_AVAILABLE_KEYWORDS_
{
    GSA_DISPLAY_AVAILABLE_KEYWORDS_UNDEF,      /*!< @brief Undefined Available keyword disply support value. */
    GSA_DISPLAY_AVAILABLE_KEYWORDS_ENBALE,     /*!< @brief Available keyword disply support not required. */
    GSA_DISPLAY_AVAILABLE_KEYWORDS_DISABLE,    /*!< @brief Available keyword disply support required. */
    GSA_DISPLAY_AVAILABLE_KEYWORDS_LAST_VALUE  /*!< @brief Last value of Available keyword disply support. */
}GSA_DISPLAY_AVAILABLE_KEYWORDS;


/** @brief Enumeration listing the types of GSA result elements. */
typedef enum GSA_RESULT_TYPE_
{
    GSA_RESULT_TYPE_UNDEF,
    GSA_RESULT_TYPE_SEARCH_RESULT_ELEM,
    GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM,
    GSA_RESULT_TYPE_QUERY_PARAM_RESULT_ELEM,
    GSA_RESULT_TYPE_LAST_VALUE
}GSA_RESULT_TYPE;

/** @brief Enumeration listing the various record status of DVR content. */
typedef enum GSA_DVR_RECORD_STATUS_
{
    GSA_DVR_RECORD_STATUS_UNDEF,               /*!< @brief Undefined DVR record status */
    GSA_DVR_RECORD_STATUS_BOOKED,              /*!< @brief DVR record status for booked recording */
    GSA_DVR_RECORD_STATUS_STARTING,            /*!< @brief DVR record status for starting record process */
    GSA_DVR_RECORD_STATUS_IN_PROGRESS,         /*!< @brief DVR record status for recording in progress */
    GSA_DVR_RECORD_STATUS_STOPPING,            /*!< @brief DVR record status for stopping recording process */
    GSA_DVR_RECORD_STATUS_COMPLETED,           /*!< @brief DVR record status for finished recording */
    GSA_DVR_RECORD_STATUS_PENDING,             /*!< @brief DVR record status for pending recording process.
                                                     This is temporary state during STB reboot and waiting for System Time sync. */
    GSA_DVR_RECORD_STATUS_SUSPENDED,           /*!< @brief DVR record status for temporarily suspended recording */
    GSA_DVR_RECORD_STATUS_FAILED,              /*!< @brief DVR record status for failed recording */
    GSA_DVR_RECORD_STATUS_LAST_VALUE           /*!< @brief Last value of DVR record status */
}GSA_DVR_RECORD_STATUS;

/** @brief Enumeration listing the various download status of PDL content. */
typedef enum GSA_PDL_DOWNLOAD_STATUS_
{
    GSA_PDL_DOWNLOAD_STATUS_UNDEF,             /*!< @brief Undefined PDL download status */
    GSA_PDL_DOWNLOAD_STATUS_BOOKED,            /*!< @brief PDL download status for booked download */
    GSA_PDL_DOWNLOAD_STATUS_STARTING,          /*!< @brief PDL download status for starting download process */
    GSA_PDL_DOWNLOAD_STATUS_IN_PROGRESS,       /*!< @brief PDL download status for download in progress */
    GSA_PDL_DOWNLOAD_STATUS_STOPPING,          /*!< @brief PDL download status for stopping download process */
    GSA_PDL_DOWNLOAD_STATUS_COMPLETED,         /*!< @brief PDL download status for finished download */
    GSA_PDL_DOWNLOAD_STATUS_SUSPENDED,         /*!< @brief PDL download status for temporarily suspended download */
    GSA_PDL_DOWNLOAD_STATUS_FAILED,            /*!< @brief PDL download status for failed download */
    GSA_PDL_DOWNLOAD_STATUS_LAST_VALUE         /*!< @brief Last value of PDL download status */
}GSA_PDL_DOWNLOAD_STATUS;

/** @brief Enumeration listing the various reminder status of DVR content. */
typedef enum GSA_DVR_REMINDER_STATUS_
{
    GSA_DVR_REMINDER_STATUS_UNDEF,             /*!< @brief Undefined DVR reminder status */
    GSA_DVR_REMINDER_STATUS_BOOKED,            /*!< @brief DVR reminder status for booked reminder */
    GSA_DVR_REMINDER_STATUS_COMPLETED,         /*!< @brief DVR reminder status for finished reminding */
    GSA_DVR_REMINDER_STATUS_FAILED,            /*!< @brief DVR reminder status for failed reminder */
    GSA_DVR_REMINDER_STATUS_LAST_VALUE         /*!< @brief Last value of DVR reminder status */
}GSA_DVR_REMINDER_STATUS;

/** @brief Enumeration listing the various content status of DVR content. */
typedef enum GSA_DVR_CONTENT_STATUS_
{
    GSA_DVR_CONTENT_STATUS_UNDEF,                    /*!< @brief Undefined DVR content status*/
    GSA_DVR_CONTENT_STATUS_NO_CONTENT,               /*!< @brief DVR content status for unavailable content */
    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,          /*!< @brief DVR content status for partial content */
    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,              /*!< @brief DVR content status for all content so far is available */
    GSA_DVR_CONTENT_STATUS_CORRUPTED_CONTENT,        /*!< @brief DVR content status for corrupted content */
    GSA_DVR_CONTENT_STATUS_PENDING_CONTENT,          /*!< @brief DVR content status for pending content */
    GSA_DVR_CONTENT_STATUS_SUSPENDED_CONTENT,        /*!< @brief DVR content status for suspended content */
    GSA_DVR_CONTENT_STATUS_LAST_VALUE                /*!< @brief Last value of DVR content status */
}GSA_DVR_CONTENT_STATUS;

/** @brief Enumeration listing the various playback status of the DVR content. */
typedef enum GSA_DVR_CONTENT_PLAYBACK_STATUS_
{
    GSA_DVR_CONTENT_PLAYBACK_STATUS_UNDEF,                      /*!< @brief Undefined DVR content playback status*/
    GSA_DVR_CONTENT_PLAYBACK_STATUS_PLAYBACK_AVAILABLE,         /*!< @brief DVR content playback status RECOMMENDED*/
    GSA_DVR_CONTENT_PLAYBACK_STATUS_PLAYBACK_NOT_AVAILABLE,     /*!< @brief DVR content playback status NOT RECOMMENDED*/
    GSA_DVR_CONTENT_PLAYBACK_STATUS_LAST_VALUE                  /*!< @brief Last value of DVR content playback status */
}GSA_DVR_CONTENT_PLAYBACK_STATUS;

/** @brief Enumeration listing the various booking types of DVR content.
The enum GSA_DVR_BOOKING_TYPE is exactly matched with PCDB_BOOKING_TYPE for parambag PCDB_PARAM_TYPE_BOOKING_TYPE. */
typedef enum GSA_DVR_BOOKING_TYPE_
{
    GSA_DVR_BOOKING_TYPE_UNDEF,                           /*!< @brief Undefined DVR booking type. */
    GSA_DVR_BOOKING_TYPE_REMINDER,                        /*!< @brief DVR booking type indicating Content is reminder. */
    GSA_DVR_BOOKING_TYPE_RECORDING,                       /*!< @brief DVR booking type indicating Content is recording. */
    GSA_DVR_BOOKING_TYPE_SOFTWARE_DOWNLOAD,               /*!< @brief DVR booking type indicating Content is software download. */
    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,                /*!< @brief DVR booking type indicating Content is content download(PDL). */
    GSA_DVR_BOOKING_TYPE_PRIME = 8,                       /*!< @brief DVR booking type indicating Content is prime time recording.
                                                               The value 8 is used for to match with PCDB Prime Time Booking Type. */
    GSA_DVR_BOOKING_TYPE_LAST_VALUE                       /*!< @brief Last value of DVR booking type */
} GSA_DVR_BOOKING_TYPE;

/** @brief Enumeration listing the various booking modes of DVR content. */
typedef enum GSA_DVR_BOOKING_MODE_
{
    GSA_DVR_BOOKING_MODE_UNDEF,                           /*!< @brief Undefined DVR booking mode. */
    GSA_DVR_BOOKING_MODE_TIME_BASE,                       /*!< @brief DVR booking mode indicating booking is time base. */
    GSA_DVR_BOOKING_MODE_EVENT_BASE,                      /*!< @brief DVR booking mode indicating booking is event base. */
    GSA_DVR_BOOKING_MODE_CONTENT_DOWNLOAD,                /*!< @brief DVR booking mode indicating booking is content download(PDL) base. */
    GSA_DVR_BOOKING_MODE_AUTOTUNE,                        /*!< @brief DVR booking mode indicating booking is auto tune. */
    GSA_DVR_BOOKING_MODE_LAST_VALUE                       /*!< @brief Last value of DVR booking mode */
} GSA_DVR_BOOKING_MODE;

/** @brief Enumeration listing the various booking sources of DVR content. */
typedef enum GSA_DVR_BOOKING_SOURCE_
{
    GSA_DVR_BOOKING_SOURCE_UNDEF,                         /*!< @brief Undefined DVR booking source. */
    GSA_DVR_BOOKING_SOURCE_USER,                          /*!< @brief DVR booking source for user. */
    GSA_DVR_BOOKING_SOURCE_REMOTE,                        /*!< @brief DVR booking source for remote. */
    GSA_DVR_BOOKING_SOURCE_BOOKABLE_PROMO,                /*!< @brief DVR booking source for bookable promo. */
    GSA_DVR_BOOKING_SOURCE_PUSH_SIGNUP,                   /*!< @brief DVR booking source for push signup. */
    GSA_DVR_BOOKING_SOURCE_SERIES_SIGNUP,                 /*!< @brief DVR booking source for series signup. */
    GSA_DVR_BOOKING_SOURCE_TIME_BASE_SIGNUP,              /*!< @brief DVR booking source for time base signup. */
    GSA_DVR_BOOKING_SOURCE_DYNAMIC,                       /*!< @brief DVR booking source for dynamic. */
    GSA_DVR_BOOKING_SOURCE_HOME_NETWORK,                  /*!< @brief DVR booking source for home network. */
    GSA_DVR_BOOKING_SOURCE_LAST_VALUE                     /*!< @brief Last value of DVR booking source */
} GSA_DVR_BOOKING_SOURCE;

/** @brief Enumeration listing the various services types. */
typedef enum GSA_SERVICE_TYPE_
{
    GSA_SERVICE_TYPE_UNDEF                      = 0x00U,          /*!< @brief Undefined GSA Service type. */
    GSA_SERVICE_TYPE_DIGITAL_TV                 = 0x01U,          /*!< @brief Service type for Digital TV service. */
    GSA_SERVICE_TYPE_DIGITAL_RADIO              = 0x02U,          /*!< @brief Service type for Digital Radio service. */
    GSA_SERVICE_TYPE_TELETEXT                   = 0x03U,          /*!< @brief Service type for TeleText service. */
    GSA_SERVICE_TYPE_NVOD_REFERENCE             = 0x04U,          /*!< @brief Service type for NVOD Reference service. */
    GSA_SERVICE_TYPE_NVOD_TIME_SHIFT            = 0x05U,          /*!< @brief Service type for NVOD Time Shifted service. */
    GSA_SERVICE_TYPE_MOSAIC                     = 0x06U,          /*!< @brief Service type for Mosaic service. */
    GSA_SERVICE_TYPE_PAL_CODED                  = 0x07U,          /*!< @brief Service type for PAL Encoded service. */
    GSA_SERVICE_TYPE_SECAM_CODED                = 0x08U,          /*!< @brief Service type for SECAM Encoded service. */
    GSA_SERVICE_TYPE_D_D2_MAC_CODED             = 0x09U,          /*!< @brief Service type for D and D2 Mac Encoded service. */
    GSA_SERVICE_TYPE_FM_RADIO                   = 0x0AU,          /*!< @brief Service type for FM Digital Radio service. */
    GSA_SERVICE_TYPE_NTSC_CODED                 = 0x0BU,          /*!< @brief Service type for NTSC Encoded service. */
    GSA_SERVICE_TYPE_DATA_BROADCAST             = 0x0CU,          /*!< @brief Service type for Broadcaster data Service. */
    GSA_SERVICE_TYPE_RCS_MAP                    = 0x0EU,          /*!< @brief Service type for RCS MAP service. */
    GSA_SERVICE_TYPE_RCS_FLS                    = 0x0FU,          /*!< @brief Service type for RCS FLP service. */
    GSA_SERVICE_TYPE_DVB_MHP                    = 0x10U,          /*!< @brief Service type for DVB MHP service. */
    GSA_SERVICE_TYPE_MPEG2_HD_DIGITAL_TV        = 0x11U,          /*!< @brief Service type for MPEG 2 HD Digital Service. */
    GSA_SERVICE_TYPE_SD_DIGITAL_TV              = 0x16U,          /*!< @brief Service type for AVC SD Digital TV Service. */
    GSA_SERVICE_TYPE_SD_NVOD_TIME_SHIFT         = 0x17U,          /*!< @brief Service type for AVC SD NVOD Time Shift Service. */
    GSA_SERVICE_TYPE_SD_NVOD_REFERENCE          = 0x18U,          /*!< @brief Service type for AVC SD NVOD Reference Service. */
    GSA_SERVICE_TYPE_AVC_HD_DIGITAL_TV          = 0x19U,          /*!< @brief Service type for AVC HD Digital TV Service. */
    GSA_SERVICE_TYPE_AVC_HD_NVOD_TIME_SHIFT     = 0x1AU,          /*!< @brief Service type for AVC HD NVOD Time Shift service. */
    GSA_SERVICE_TYPE_AVC_HD_NVOD_REFERENCE      = 0x1BU,          /*!< @brief Service type for AVC HD NVOD Reference Service. */
    GSA_SERVICE_TYPE_3D_HD_DIGITAL_TV           = 0x1CU,          /*!< @brief Service type for 3D HD Digital TV service. */
    GSA_SERVICE_TYPE_3D_HD_NVOD_TIME_SHIFT      = 0x1DU,          /*!< @brief Service type for 3D HD NVOD Time Shift service. */
    GSA_SERVICE_TYPE_3D_HD_NVOD_REFERENCE       = 0x1EU,          /*!< @brief Service type for 3D HD NVOD Reference Service. */
    GSA_SERVICE_TYPE_PURE_INTERACTIVE           = 0x82U,          /*!< @brief Service type for DSMCC Interactive Service. */
    GSA_SERVICE_TYPE_RECORDABLE_INTERACTIVE     = 0x92U,          /*!< @brief Service type for Recordable interactive Service. */
    GSA_SERVICE_TYPE_BROADCASTER_DOWNLOAD       = 0xC6U,          /*!< @brief Service type for Broadcast download service. */
    GSA_SERVICE_TYPE_MULTIFEED_TYPE_1           = 0xD3U,          /*!< @brief Service type for Multi feed service
                                                                       (multiple angle of same services) Type-1. */
    GSA_SERVICE_TYPE_MULTIFEED_TYPE_2           = 0xD4U,          /*!< @brief Service type for Multi feed service
                                                                       (multiple angle of same services) Type-2. */
    GSA_SERVICE_TYPE_LAST_VALUE                 = 0xFFFFFFFFU     /*!< @brief Last value of GSA Service type */
} GSA_SERVICE_TYPE;

/** @brief Enumeration listing various Content classification types. */
typedef enum GSA_CONTENT_CLASSIFICATION_TYPE_
{
    GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,             /*!< @brief Undefined content classification type. */
    GSA_CONTENT_CLASSIFICATION_TYPE_REGULAR,           /*!< @brief Content classification type for regular content. */
    GSA_CONTENT_CLASSIFICATION_TYPE_HELP_VIDEO,        /*!< @brief Content classification for help video content. */
    GSA_CONTENT_CLASSIFICATION_TYPE_MARKETING_VIDEO,   /*!< @brief Content classification for marketing video content. */
    GSA_CONTENT_CLASSIFICATION_TYPE_TRAILER,           /*!< @brief Content classification type for trailer content. */
    GSA_CONTENT_CLASSIFICATION_TYPE_LAST_VALUE         /*!< @brief Last Value of Content classification type. */
}GSA_CONTENT_CLASSIFICATION_TYPE;

/*! @brief Enumeration listing various types of Media asset URL. */
typedef enum GSA_ASSET_MEDIA_URL_TYPE_
{
    GSA_ASSET_MEDIA_URL_TYPE_UNDEF,             /*!< @brief Undefined asset url type. */
    GSA_ASSET_MEDIA_URL_TYPE_PROVIDER_LOGO,     /*!< @brief URL for provider logo. */
    GSA_ASSET_MEDIA_URL_TYPE_CHANNEL_LOGO,      /*!< @brief URL for channel logo. */
    GSA_ASSET_MEDIA_URL_TYPE_LAST_VALUE         /*!< @brief Last Value of url type. */
}GSA_ASSET_MEDIA_URL_TYPE;

/** @brief Enuemration listing the Search Results Sort Orders exposed by GSA. */
typedef enum GSA_SORT_ORDER_
{
    GSA_SORT_ORDER_UNDEF,        /*!< @brief Undefined Result Sort Order. */
    GSA_SORT_ORDER_ASCENDING,    /*!< @brief Results sorted in Ascending Order. */
    GSA_SORT_ORDER_DESCENDING,   /*!< @brief Results sorted in Descending Order. */
    GSA_SORT_ORDER_LAST_VALUE    /*!< @brief Last Value of Result Sort Order. */
}GSA_SORT_ORDER;


/** @brief Enumeration listing the result fields on which sorting is supported. */
typedef enum GSA_SORT_FIELD_
{
    GSA_RESULT_SORT_FIELD_UNDEF,                  /*!< @brief Undefined Field. */
    GSA_RESULT_SORT_FIELD_RESULT_NAME,            /*!< @brief Sort on Result Name. */
    GSA_RESULT_SORT_FIELD_START_TIME,             /*!< @brief Sort on Scheduled Start Time of result. */
    GSA_RESULT_SORT_FIELD_RESULT_SOURCE,          /*!< @brief Sort based on Result Source. */
    GSA_RESULT_SORT_FIELD_ARTIST_NAME,            /*!< @brief Sort based on Artist name. */
    GSA_RESULT_SORT_FIELD_ALBUM_NAME,             /*!< @brief Sort based on Album name. */
    GSA_RESULT_SORT_FIELD_RELEVANCY,              /*!< @brief Sort based on Relevancy. */
    GSA_RESULT_SORT_FIELD_ADDED_TIME,             /*!< @brief Sort based on Added Time. */
    GSA_RESULT_SORT_FIELD_VIEWED_TIME,            /*!< @brief Sort based on viewed Time. */
    GSA_RESULT_SORT_FIELD_EXPIRATION_TIME,        /*!< @brief Sort based on time to expire. */
    GSA_RESULT_SORT_FIELD_DATE,                   /*!< @brief Sort based on date. */
    GSA_RESULT_SORT_SONG_TITLE,                   /*!< @brief Sort based on song title. */
    GSA_RESULT_SORT_FIELD_SORT_NAME,              /*!< @brief Sort on Sort Name(Not the actaual name). */
    GSA_RESULT_SORT_FIELD_STAR_RATING,            /*!< @brief Sort based on Star Rating. */
    GSA_RESULT_SORT_FIELD_YEAR_OF_RELEASE,        /*!< @brief Sort based on Year of Release. */
    GSA_RESULT_SORT_FIELD_GENRE,                  /*!< @brief Sort based on Genre. */
    GSA_RESULT_SORT_FIELD_VIDEO_TYPE,             /*!< @brief Sort based on Video Type - 3D, HD, SD. (The sort order for this field is #GSA_SORT_ORDER_UNDEF.) */
    GSA_RESULT_SORT_FIELD_SPECIAL_CHRONOLOGICAL,  /*!< @brief Results to be ordered as: Current Broadcast events, Video-on-Demand Assets, DVR Events,
                                                       Broadcast future events. (The corresponding sort order for the field is #GSA_SORT_ORDER_UNDEF.) */
    GSA_RESULT_SORT_FIELD_SEQUENCE,               /*!< @brief Sort based on Sequence. Applicable only for Remote SI, VOD and Group contents. */
    GSA_RESULT_SORT_FIELD_VIEWED_STATUS,          /*!< @brief Sort based on viewed status of content, applicable for DVR source only. The Ascending sort
                                                       order implies unviewed contents listed first & then viewed contents and viceversa for descending sort order. */
    GSA_RESULT_SORT_FIELD_SERIES_NAME,            /*!< @brief Sort based on series name of content, currently applicable for DVR source only. */
    GSA_RESULT_SORT_FIELD_DEFAULT,                /*!< @brief Sort field if chosen by the client,plugin is at freedom to choose its default sort order.
                                                       GSA by no way shall gurantee any sorted set of results in multiple plugins are chosen for given search criteria */
    GSA_RESULT_SORT_FIELD_SEASON_NUMBER,          /*!< @brief Sort on season number: This sort filed is going to use sources SI,DVR and VOD */
    GSA_RESULT_SORT_FIELD_EPISODE_NUMBER,         /*!< @brief Sort on episode number:This sort filed is going to use sources SI,DVR and VOD */
    GSA_RESULT_SORT_FIELD_LOGICAL_CHANNEL_NUMBER, /*!< @brief Sort on Logical Channel Number */
    GSA_RESULT_SORT_FIELD_POPULARITY_RATING,      /*!< @brief Sort on popularity number: This sort filed is going to use sources SI,DVR and VOD */
    GSA_RESULT_SORT_FIELD_EXHIBITION_TIME,        /*!< @brief sort on Exhibition time: This sort field is going to use sources SI,DVR and VOD */
    GSA_RESULT_SORT_FIELD_DOWNLOAD_END_TIME,      /*!< @brief sort on download end time of downloaded PDL contents(DVR & Group contents) */
    GSA_RESULT_SORT_FIELD_RECORDED_DURATION,      /*!< @brief sort on recorded duration */
    GSA_RESULT_SORT_FIELD_SERIES_FIRST,           /*!< @brief Sort Series items first */
    GSA_RESULT_SORT_FIELD_GROUP_ORDER,            /*!< @brief Sort the results by episode/series title : currently
                                                       supported only in CMDC Source */
    GSA_RESULT_SORT_FIELD_DOWNLOAD_LIST_ORDER,    /*!< @brief Sort the results by list order of the assests : currently supported only in DVR Source
                                                                                List order - Fetching the results based on Automatic updates of the download status in the sort order of
                                                                                DOWNLOADING, QUEUED, SUSPENDED.*/
    GSA_RESULT_SORT_FIELD_CONTENT_ORDER_NUMBER,   /*!< @brief sort based on order number, Content without an order number shall be considered to have a value larger than content with an
                                                        order number: This sort field is going to use sources VOD */
    GSA_RESULT_SORT_FIELD_LAST_VALUE              /*!< @brief Last Value of Sort Field type. */
}GSA_SORT_FIELD;

/** @brief Enumeration listing the possible error sources. */
typedef enum GSA_ERROR_SOURCE_
{
    GSA_ERROR_SOURCE_UNDEF        = -1,    /*!< @brief Undefined value */
    GSA_ERROR_SOURCE_CMDC,            /*!< @brief Indicates the source of the failure is either internal to CMDC. */
    GSA_ERROR_SOURCE_TWC,             /*!< @brief Indicates the source of the failure is the Two Way Catalogue. */
    GSA_ERROR_SOURCE_PENG,          /*!< @brief Indicates the source of the failure is the promotions engine. */
    GSA_ERROR_SOURCE_RENG,         /*!< @brief Indicates the source of the failure is the recommendations engine. */
    GSA_ERROR_SOURCE_TRAXIS_WEB, /*!< @brief Indicates the source of the failure is Traxis.Web. */
    GSA_ERROR_SOURCE_HEP,       /*!< @brief Indicates the source of the failure is HEP. */
    GSA_ERROR_SOURCE_UPM,      /*!< @brief Indicates the source of the failure is UPM. */
    GSA_ERROR_SOURCE_LAST     /*!< @brief Last value */
}GSA_ERROR_SOURCE;

/** @brief Enumeration listing the possible error id's. */
typedef enum GSA_ERROR_ID_
{
    GSA_ERROR_ID_UNDEF     = -1,               /*!< @brief Undefined value */
    GSA_ERROR_ID_GENERAL,                      /*!< @brief Indicates an unknown and unrecoverable error occurred */
    GSA_ERROR_ID_BAD_REQUEST,                  /*!< @brief Indicates the request contained incorrect or missing mandatory parameters. */
    GSA_ERROR_ID_DATA_COMMS_ERROR,             /*!< @brief Indicates an error occurred when CMDC tried to communicate with external systems. */
    GSA_ERROR_ID_DATA_UNAVAILABLE,             /*!< @brief Indicates the request was for an unknown resource. */
    GSA_ERROR_ID_REDEEM_COUPON_GENERAL_ERROR,  /*!< @brief Indicates The request failed to be executed on the PENG. */
    GSA_ERROR_ID_OFFER_EXPIRED,                /*!< @brief Indicates offer price expired. */
    GSA_ERROR_ID_OFFER_ALREADY_RESERVED,       /*!< @brief Indicates offer already reserved . */
    GSA_ERROR_ID_OFFER_ALREADY_ENTITLED,       /*!< @brief Indicates offer already entitled */
    GSA_ERROR_ID_SERVER_TOO_BUSY,              /*!< @brief Indicates Server too busy */
    GSA_ERROR_ID_DOMAIN_NOT_AUTHORIZED,        /*!< @brief Indicates account is not in service */
    GSA_ERROR_ID_REGISTER_ERROR,               /*!< @brief Indicates inconsistent identification */
    GSA_ERROR_ID_LAST                          /*!< @brief Last value */
}GSA_ERROR_ID;

/** @brief Digital-Video-Broadcasting Standard defined Service Refrence to uniquely identify a broadcast service. */
typedef struct GSA_DVB_SERVICE_REF_
{
    uint16_t service_id;             /*!< @brief Service ID */
    uint16_t transport_stream_id;    /*!< @brief Transport Stream ID */
    uint16_t original_network_id;    /*!< @brief Original Network ID */
}GSA_DVB_SERVICE_REF;


/** @brief Digital-Video-Broadcasting Standard defined Event Reference to uniquely identify a broadcast event. */
typedef struct GSA_DVB_EVENT_REF_
{
    uint16_t event_id;                 /*!< @brief Event ID */
    uint16_t service_id;               /*!< @brief Service ID */
    uint16_t transport_stream_id;      /*!< @brief Transport Stream ID */
    uint16_t original_network_id;      /*!< @brief Original Network ID */
}GSA_DVB_EVENT_REF;


/** @brief Structure used to set variable length string. */
typedef struct GSA_PLAIN_STRING_
{
    uint8_t   *pString;        /*!< @brief Pointer to the pString. */
    uint32_t  string_len;      /*!< @brief Length of the pString in bytes. */
}GSA_PLAIN_STRING;


/** @brief Strucutre used to set a fixed length string. */
typedef struct GSA_FIXED_PLAIN_STRING_
{
    uint8_t   string[GSA_MAX_RESULT_NAME_LENGTH];   /*!< @brief Array to store the result string. */
    uint32_t  string_len;                           /*!< @brief Length of the string in bytes. */
}GSA_FIXED_PLAIN_STRING;


/** @brief Structure used for setting string-type Search Parameters or Result fields. */
typedef struct GSA_STRING_DATA_
{
    GSA_STRING_TYPE string_type;                   /*!< @brief String Type set in the union. */

    /*! @brief String Data. */
    union
    {
        GSA_PLAIN_STRING plain_string;             /*!< @brief Variable Length String. */
        GSA_SYSTEM_STRING system_string;           /*!< @brief String defined using SYSTEM STRING Library. */
    }string;
}GSA_STRING_DATA;


/** @brief Structure used for setting result string in GSA Result elements. */
typedef struct GSA_RESULT_STRING_
{
    GSA_STRING_TYPE string_type;                   /*!< @brief String Type set in the union. */

    /*! @brief String Data. */
    union
    {
        GSA_PLAIN_STRING plain_string;             /*!< @brief Variable Length String. */
        GSA_SYSTEM_STRING system_string;           /*!< @brief String defined using SYSTEM STRING Library. */
    }string;
}GSA_RESULT_STRING;


/** @brief Generic data structure used for setting aggregate data-type Search Parmeters or Result Fields. */
typedef struct GSA_AGGREGATE_DATA_
{
    void    *pData;          /*!< @brief Pointer to the corresponding Aggregate data structure. */
    uint32_t data_len;       /*!< @brief Size of the Aggregate Data Structure in bytes. */
}GSA_AGGREGATE_DATA;

/** @brief Structure used to set the Sort Criterion for a Search or Autocomplete Session. */
typedef struct GSA_SORT_CRITERION_
{
    GSA_SORT_FIELD field_type;   /*!< @brief Field on which to sort the search results. */
    GSA_SORT_ORDER order_type;   /*!< @brief Order of the search results. */
}GSA_SORT_CRITERION;

/** @brief Structure used to set Multi-level Sort options for a Search or Autocomplete Session. */
typedef struct GSA_SORT_CRITERIA_LIST_
{
    GSA_SORT_CRITERION criteria[GSA_MAX_SORT_CRITERIA];     /*!< @brief Sort Criteria to be applied */
    uint32_t           num_sort_criterion;                  /*!< @brief Number of Sort criteria Set */
}GSA_SORT_CRITERIA_LIST;

/** @brief Structure used to set the GSA Result Locator information. */
typedef struct GSA_LOCATOR_
{
    GSA_LOCATOR_TYPE type;                  /*!< @brief Type of Locator set in the union. */

    /*! @brief  Locator Data. */
    union
    {
        uint32_t            int_id;          /*!< @brief For integer location id like asset_id, program_id */
        GSA_SYSTEM_LOCATOR  locator_handle;  /*!< @brief The SYSTEMLOCATOR handle. */
        GSA_AGGREGATE_DATA  aggr_id;         /*!< @brief For other locators like serialized system_locator */
    }locator;
}GSA_LOCATOR;

/*! @}*/

/** @defgroup GSA_Parameters Parameters */
/*! @{ */

/** @brief Enumeration listing the various search parameter types supported by GSA These can be used to set parameters for setting the search configuration,
     query and autocomplete configuration*/
typedef enum GSA_PARAM_TYPE_
{
    GSA_PARAM_TYPE_UNDEF,                      /*!< @brief Undefined Parameter Type */

    GSA_PARAM_TYPE_STRING_INVLAID_LOW,         /*!< @brief This enumeration denotes the least value of string type search param enums.
                                                    Any new string type enum must be added such that its value is higher than this. */
    GSA_PARAM_TYPE_RESULT_NAME,                /*!< @brief Parameter for setting the Result Name search string. */
    GSA_PARAM_TYPE_USER_PROFILE_ID,            /*!< @brief Parameter for setting the user profile string */
    GSA_PARAM_TYPE_RESULT_SYNOPSIS,            /*!< @brief Parameter for setting the Synopsis search string */
    GSA_PARAM_TYPE_PERSON_FAMILY_NAME,         /*!< @brief Parameter for setting the Family name search string */
    GSA_PARAM_TYPE_PERSON_GIVEN_NAME,          /*!< @brief Parameter for setting the Given name search string */
    GSA_PARAM_TYPE_PERSON_TITLE,               /*!< @brief Parameter for setting the Title search string */
    GSA_PARAM_TYPE_CHARACTER_CREDIT,           /*!< @brief Parameter for setting the Charater credit search string */
    GSA_PARAM_TYPE_ORGANIZATION_CREDIT,        /*!< @brief Parameter for setting the Organisation Credit search string */
    GSA_PARAM_TYPE_KEYWORD,                    /*!< @brief Parameter for setting the Keyword search string */
    GSA_PARAM_TYPE_ALL_STRING_FIELDS,          /*!< @brief Parameter for setting the search string to be searched on string fields. */
    GSA_PARAM_TYPE_ARTIST_NAME,                /*!< @brief Parameter for setting the Artist name search string. */
    GSA_PARAM_TYPE_ALBUM_NAME,                 /*!< @brief Parameter for setting the Albun name search string. */
    GSA_PARAM_TYPE_UPNP_UUID,                  /*!< @brief Parameter for setting UPNP_UID string*/
    GSA_PARAM_TYPE_QUERY_CRITERIA,             /*!< @brief Parameter for setting the query criteria string */
    GSA_PARAM_TYPE_GENRE_STRING,               /*!< @brief Parameter to set the genre string */
    GSA_PARAM_TYPE_SUB_GENRE_STRING,           /*!< @brief Parameter to set the sub genre string */
    GSA_PARAM_TYPE_COLLAPSED_ID,               /*!< @brief Parameter to set the collapsed_id. */
    GSA_PARAM_TYPE_BROADCASTER,                /*!< @brief Parameter for setting the Broadcaster name. */
    GSA_PARAM_TYPE_CLIENT_ID,                  /*!< @brief Parameter for setting the Client ID. */
    GSA_PARAM_TYPE_ENTITLEMENT_INFO,           /*!< @brief Parameter for setting entitlement information. */
    GSA_PARAM_TYPE_PRODUCTION_LOCATION,        /*!< @brief Parameter for setting location of production. */
    GSA_PARAM_TYPE_REGION_ID,                  /*!< @brief Parameter for setting Region ID */
    GSA_RESULT_PARAM_TYPE_DLNA_PARENT_ID,      /*!< @brief Parameter for setting the Parent ID of the searched result. */
    GSA_RESULT_PARAM_TYPE_DLNA_TIME,           /*!< @brief Parameter for setting the Time of the searched result . */
    GSA_PARAM_TYPE_CURRENCY_CODE,              /*!< @brief Parameter to set the currency code of the asset. Data type
                                                    of this param isSYSTEMSTRING. This value is based on ISO 4217 standard */
    GSA_PARAM_TYPE_CHANNEL_NAME,               /*!< @brief Parameter to set channel name of service and can be used as property only. */
    GSA_PARAM_TYPE_JUMP_STRING,                /*!< @brief Parameter for setting Jump string. Currently this parameter is applicable
                                                     only for single plug-in */
    GSA_PARAM_TYPE_NCID_BITS,                  /*!< @brief Parameter for setting entitlement information. */
    GSA_PARAM_TYPE_CONTENT_GROUP_ID,           /*!< @brief Parameter to set the content group id string. */
    GSA_PARAM_TYPE_EPISODE_TITLE,              /*!< @brief Parameter to set the Episode title string
                                                    of series episode and used as property only. */
    GSA_PARAM_TYPE_CHANNEL_LOGO_URL,           /*!< @brief Parameter to set the channel logo string url and used as property only. */
    GSA_PARAM_TYPE_BROADCASTER_LOGO_URL,       /*!< @brief Parameter to set the Broadcaster logo string url and used as property only. */
    GSA_PARAM_TYPE_PARENT_GROUP_ID,            /*!< @brief Parameter to set parent group Id for VOD,
                                                    SI, DVR and Group contents and used as string property only (not filter) */
    GSA_PARAM_TYPE_USER_WISHLIST_ID,           /*!< @brief Parameter for setting Wishlist ID to retrieve VOD assets from the Wishlist */
    GSA_PARAM_TYPE_SERIES_DISPLAY_STRING,            /*!< @brief Parameter for setting the information about the series  for
                                                     VOD assets which gives the season number and used as string property only (not filter)*/
    GSA_PARAM_TYPE_EPISODE_DISPLAY_STRING,            /*!< @brief Parameter for setting information about the episodes for
                                                     VOD assets which gets string in format EPISODE_NUMBER/TOTAL_EPISODES from CMDC and used as string property only (not filter)*/
    GSA_PARAM_TYPE_REC_SCHED_ID,                /*!< @brief Parameter for fetching upnp:srsRecordScheduleID from plugins,
                                                     DVR and Group contents and used as string property only (not filter) */
    GSA_PARAM_TYPE_S_LOCATOR,                   /*!< @brief parameter to set the CMDC content locator */
    GSA_PARAM_TYPE_RESULT_LONG_SYNOPSIS,       /*!< @brief Parameter for setting the Long Synopsis search string */
    GSA_PARAM_TYPE_STRING_INVLAID_HIGH,        /*!< @brief This enumeration denotes the maximum value of a string type search param enums.
                                                    Any new string type enum must be added such that its value is lower than this. */
    GSA_PARAM_TYPE_INTEGER_INVALID_LOW,        /*!< @brief This enumeration denotes the least value of integer type search param enums.
                                                    Any new integer type enum must be added such that its value is higher than this. */
    GSA_PARAM_TYPE_RESULT_FIELD_MASK,          /*!< @brief Parameter to set the Result Fields required in each search result. */
    GSA_PARAM_TYPE_GENRE,                      /*!< @brief Parameter to set the Genre of the event or asset as defined by the Broadcaster. */
    GSA_PARAM_TYPE_SUB_GENRE,                  /*!< @brief Parameter to set the Sub-genre of the event or asset as defined by the Broadcaster. */
    GSA_PARAM_TYPE_ADDED_TIME,                 /*!< @brief Parameter to get the added time of the event or asset. */
    GSA_PARAM_TYPE_START_TIME,                 /*!< @brief Parameter to set the Time (UTC Format) before which a Broadcast event must not begin. */
    GSA_PARAM_TYPE_END_TIME,                   /*!< @brief Parameter to set the Time (UTC Format) after which a Broadcast event must not end. */
    GSA_PARAM_TYPE_TIME_RANGE_START_TIME,      /*!< @brief Parameter to set the start time of an event for a given day.
                                                    This should be number seconds after 12 AM. */
    GSA_PARAM_TYPE_TIME_RANGE_END_TIME,        /*!< @brief Parameter to set the end time of an event for a given day.
                                                    This should be number seconds after 12 AM. */
    GSA_PARAM_TYPE_CONTENT,                    /*!< @brief Parameter to set the content bits of the event or asset. */
    GSA_PARAM_TYPE_SERIES_ID,                  /*!< @brief Parameter to set the Series-ID the event or asset. */
    GSA_PARAM_TYPE_PARENTAL_RATING_MAX,        /*!< @brief Parameter to set the maximum Parental Rating of the asset or event. */
    GSA_PARAM_TYPE_PARENTAL_RATING_MIN,        /*!< @brief Parameter to set the minimum Parental Rating of the asset or event. */
    GSA_PARAM_TYPE_NUM_EVENTS_PER_SERIES,      /*!< @brief Parameter to set the maximum number of events or assets per series. */
    GSA_PARAM_TYPE_CATALOGUE_ID,               /*!< @brief Parameter to set the Catalogue ID to which the asset must belong. */
    GSA_PARAM_TYPE_CLASSIFICATION_ID,          /*!< @brief Parameter to set the Classification ID to which the asset must belong. */
    GSA_PARAM_TYPE_CRITERIA_FLAG,              /*!< @brief Parameter to set Search Criteria flags as defined in #GSA_SEARCH_CRITERIA_FLAGS. */
    GSA_PARAM_TYPE_PROVIDER_ID,                /*!< @brief Parameter to set the Provider ID asset. */
    GSA_PARAM_TYPE_STAR_RATING_MAX,            /*!< @brief Parameter to set the maximum star rating of the event or asset. */
    GSA_PARAM_TYPE_STAR_RATING_MIN,            /*!< @brief Parameter to set the minimum star rating of the event or asset. */
    GSA_PARAM_TYPE_MAX_RESULTS_SOURCE,         /*!< @brief Parameter to set the maximum results required from a particular source */
    GSA_PARAM_TYPE_FEED_TYPE,                  /*!< @brief To be defined later. */
    GSA_PARAM_TYPE_VIDEO_CATEGORY_TYPE,        /*!< @brief Parameter to set the Video category type. */
    GSA_PARAM_TYPE_STANDARD_CATEGORY_TYPE,     /*!< @brief Parameter to set the Standard category type. */
    GSA_PARAM_TYPE_POSTER_MEDIA_CLASSIFICATION_ID,    /*!< @brief Parameter to set the media classification ID to which  poster
                                                           of the asset must belong. */
    GSA_PARAM_TYPE_THUMBNAIL_MEDIA_CLASSIFICATION_ID, /*!< @brief Parameter to set the media classification ID to which thumbnail
                                                           of the asset must belong. */
    GSA_PARAM_TYPE_SEARCH_ORIGIN,              /*!< @brief Parameter to hold the value which will tell form where the search is
                                                    originated the values are listed in GSA_SEARCH_ORIGINS*/
    GSA_PARAM_TYPE_UI_CONTEXT,                 /*!< @brief Parameter to hold the value of user_ctx which can be used to calculate the relevency by plug-in */
    GSA_PARAM_TYPE_DAY,                        /*!< @brief Parameter to query for the day. */
    GSA_PARAM_TYPE_PRICE,                      /*!< @brief Parameter to query for the price values. */
    GSA_PARAM_TYPE_PRICE_MIN,                  /*!< @brief Parameter to set the min price of the Event*/
    GSA_PARAM_TYPE_PRICE_MAX,                  /*!< @brief Parameter to set the max price of the Event*/
    GSA_PARAM_TYPE_VIDEO_FORMAT,               /*!< @brief Parameter to query for video formats. This will have the values of GSA_PARAM_QUERY_RESULT_SOURCE */
    GSA_PARAM_TYPE_PARAM_QUERY_SOURCE,         /*!< @brief Parameter to query for the sources. This will have the values of GSA_SOURCE */
    GSA_PARAM_TYPE_TEST_DATA_ID,               /*!< Used for Unit Testing purposes. */
    GSA_PARAM_TYPE_RECENTLY_ADDED_VOD_ASSETS,  /*!< @brief Parameter to set the recently added VOD asset*/
    GSA_PARAM_TYPE_LAST_PLAYED_TIME_VOD_ASSETS,/*!< */
    GSA_PARAM_TYPE_WATCHED_VOD_ASSETS,         /*!< */
    GSA_PARAM_TYPE_EXPIRY_TIME_VOD_ASSETS,     /*!< */
    GSA_PARAM_TYPE_ASSET_TYPE,                 /*!< @brief the asset type to retreave.This is used with DLNA source*/
    GSA_PARAM_TYPE_RECORD_STATUS,              /*!< @brief Parameter to hold the value which will tell how to create various
                                                    recordings lists the values are listed in GSA_RECORD_STATUS*/
    GSA_PARAM_TYPE_CONTENT_TYPE,               /*!< @brief The content type to retrieve as defined in the enumeration #GSA_CONTENT_TYPE. */
    GSA_PARAM_TYPE_YEAR_OF_RELEASE_MIN,        /*!< @brief Parameter to specify the minimum year-of-release of the content. */
    GSA_PARAM_TYPE_YEAR_OF_RELEASE_MAX,        /*!< @brief Parameter to specify the maximum year-of-release of the content. */
    GSA_PARAM_TYPE_OFFER_ID,                   /*!< @brief Parameter to specify the offer id of the content. */
    GSA_PARAM_TYPE_BOUQUET_ID,                 /*!< @brief Parameter to specify bouquet id */
    GSA_PARAM_TYPE_SEARCH_CRITERIA_VIDEO_FORMAT,     /*!< @brief Parameter to specify search criteria video format */
    GSA_PARAM_TYPE_SEARCH_CRITERIA_CONTENT_DRM,      /*!< @brief Parameter to specify search criteria content DRM */
    GSA_PARAM_TYPE_SEARCH_CRITERIA_GROUP_VIDEO_TYPE, /*!< @brief Parameter to specify search criteria group type */
    GSA_PARAM_TYPE_SEARCH_CRITERIA_PDL,              /*!< @brief Parameter to specify search criteria PDL,no value required */
    GSA_PARAM_TYPE_SEARCH_CRITERIA_RECORDED_STATUS,  /*!< @brief Parameter to search criteria recorded status */
    GSA_PARAM_TYPE_SEARCH_CRITERIA_SUBTITLES,        /*!< @brief Parameter to specify search criteria subtitles*/
    GSA_PARAM_TYPE_SEARCH_CRITERIA_ADULT,            /*!< @brief Parameter to specify search criteria adult flag, takes any value
                                                           from GSA_CRITERIA_ADULT_TYPE_VALUE */
    GSA_PARAM_TYPE_SEARCH_CRITERIA_CATCHUP,      /*!< @brief Parameter to specify search criteria for catchup option, takes any value from GSA_CRITERIA_CATCHUP_TYPE_VALUE */
    GSA_PARAM_TYPE_SEARCH_CRITERIA_METADATA_ASSETS_ONLY,  /*!< @brief Parameter to specify serach criteria metadata assets only ,no value required */
    GSA_PARAM_TYPE_UNWATCHED_VOD_ASSETS,                  /*!< @brief Parameter to set the unwatched VOD assets */
    GSA_PARAM_TYPE_DLNA_ASSET_FLAG,             /*!< @brief Parameter to set the DLNA asset types to be searched for.*/
    GSA_PARAM_TYPE_CAROUSEL_MODE,               /*!< @brief Parameter to specify Carosel mode (circular navigation) as defined
                                                     in the enumeration #GSA_CAROUSEL_MODE. If this parameter is not specified, carousel mode
                                                     off behaviour is expected. Currently this parameter is applicable only for single plug-in */
    GSA_PARAM_TYPE_MY_ENTITLEMENTS,             /*!< @brief Parameter to set the entitlement flag. This will be treated as boolean
                                                    (TRUE/FASLE).It will be ignored if it is false */
    GSA_PARAM_TYPE_DVR_BOOKING_TYPE,            /*!< @brief Parameter to specify DVR booking type listed in #GSA_DVR_BOOKING_TYPE and can be
                                                     used as property only. */
    GSA_PARAM_TYPE_DVR_BOOKING_MODE,            /*!< @brief Parameter to specify DVR booking mode listed in #GSA_DVR_BOOKING_MODE and can be
                                                     used as property only. */
    GSA_PARAM_TYPE_DVR_BOOKING_SOURCE,          /*!< @brief Parameter to specify DVR booking sourcelisted in #GSA_DVR_BOOKING_SOURCE and can be
                                                     used as property only. */
    GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,      /*!< @brief Parameter to specify logical number and can be used as both filter and property. */
    GSA_PARAM_TYPE_EXPIRY_DATE,                 /*!< @brief Parameter to specify expiry date of content in (UTC Format) */
    GSA_PARAM_TYPE_DVR_KEEP_FLAG,               /*!< @brief Parameter to filter keep/unkeep(event is unremovable or not incase of disk conflict)
                                                     DVR events, takes bool value and can be used as both filter and property. */
    GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG,         /*!< @brief Parameter to filter viewed/unviewed contents, takes bool value and can be used as both
                                                     filter and property. */
    GSA_PARAM_TYPE_DISK_ESTIMATED_SIZE,         /*!< @brief Parameter to set disk estimated size of DVR content and can be used as property only. */
    GSA_PARAM_TYPE_AUDIO_TYPE,                  /*!< @brief Parameter to set combination of audio types of the result listed in #GSA_AUDIO_TYPE_FLAG and
                                                     can be used as both filter and property. */
    GSA_PARAM_TYPE_SERVICE_TYPE,                /*!< @brief Parameter to set service type listed in #GSA_SERVICE_TYPE and can be used as property only. */
    GSA_PARAM_TYPE_PDL_DOWNLOAD_STATUS,         /*!< @brief Parameter to set pdl download status listed in #GSA_PDL_DOWNLOAD_STATUS
                                                     and can be used as property only. */
    GSA_PARAM_TYPE_DVR_REMINDER_STATUS,         /*!< @brief Parameter to set DVR reminder status listed in #GSA_DVR_REMINDER_STATUS
                                                     and can be used as property only. */
    GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE, /*!< @brief Parameter to specify content classification type defined in
                                                     #GSA_CONTENT_CLASSIFICATION_TYPE_LIST and can be used as property. */
    GSA_PARAM_TYPE_SCHEDULED_START_TIME,        /*!< @brief Parameter to specify scheduled start time in UTC format and used as property. */
    GSA_PARAM_TYPE_SCHEDULED_DURATION,          /*!< @brief Parameter to specify scheduled duration in Seconds and used as property. */
    GSA_PARAM_TYPE_RECOMMENDATION_PANEL,        /*!< @brief Parameter to set the panel value for Recommendation search. This is
                                                     applicable only for recommendation search in CMDC server */
    GSA_PARAM_TYPE_RECOMMENDATION_TYPE,         /*!< @brief Parameter to set the type of Recommendation search as defined in the
                                                     enumeration #GSA_RECOMMENDATION_TYPE. This is applicable only for recommendation search in CMDC server */
    GSA_PARAM_TYPE_JUMP_STRING_DIRECTION,       /*!< @brief Parameter to set the char jump direction as defined in #GSA_JUMP_STRING_DIRECTION.
                                                     This is applicable only for char jump feature (CMDC server) */
    GSA_PARAM_TYPE_POPULARITY_RATING,           /*!< @brief Parameter to retrieve the popularity value */
    GSA_PARAM_TYPE_EXHIBITION_TIME,             /*!< @brief parameter to retrieve the Exhibition time */
    GSA_PARAM_TYPE_DVR_SIGNUP_RETENTION_FLAG,   /*!< @brief Parameter to specify retention flag for DVR signup contents(Group content)
                                                     and takes bool value, true representing retaining till user deletes and false
                                                     for retaining till disk full and can be used as property. */
    GSA_PARAM_TYPE_PDL_DOWNLOAD_END_TIME,       /*!< @brief parameter to specify download end time of downloaded PDL contents(DVR content)
                                                     in UTC seconds format and can be used as filter and property. */
    GSA_PARAM_TYPE_ISPURCHASABLE_FLAG,          /*!< @brief Parameter to filter valid purchasable contents, takes bool value and can be used as filter only. */
    GSA_PARAM_TYPE_RECORDED_DURATION,           /*!< @brief parameter to retrieve the recorded duration in millisecs. This is an integer
                                                     property in extended info for GROUP elem*/
    GSA_PARAM_TYPE_EXPIRATION_TIME,             /*!< @brief parameter to retrieve the expiration time in UTC format. This is an integer
                                                     property in extended info for GROUP elem*/
    GSA_PARAM_TYPE_DOWNLOAD_PERCENTAGE,         /*!< @brief Parameter to retrieve Download content value and is used as property only */
    GSA_PARAM_TYPE_CONTENT_INSTANCE_FLAG,       /*!< @brief Parameter to specify the type of contents required i.e. indicating either
                                                     NonGroup/Group results and used as filter parameter */
    GSA_PARAM_TYPE_GROUP_TYPE_FLAG,             /*!< @brief Parameter to specify type of results grouping #GSA_GROUP_TYPE_FLAG and
                                                     used as filter parameter */
    GSA_PARAM_TYPE_SPLITEVENT_ID,               /*!< @brief Parameter to specify Split Event ID*/
    GSA_PARAM_TYPE_COLLAPSED_NUM_TOTAL_ITEMS,   /*!< @brief Property to specify total number of items under collapsed item*/
    GSA_PARAM_TYPE_COLLAPSED_NUM_VIEWED_ITEMS,  /*!< @brief Property to specify total number of viewed items under collapsed item */
    GSA_PARAM_TYPE_LAST_NUMBER_OF_DAYS,         /*!< @brief Parameter to specify the last N number of days from the current time. If specified
                                                     only viewable recordings falling under this range will be discovered. This can be used only as a filter */
    GSA_PARAM_TYPE_PLAYBACK_STATE,              /*!< @brief Parameter to identify the playback status of the content and is used as property only.
                                                     Refer enum GSA_DVR_CONTENT_PLAYBACK_STATUS for more info */
    GSA_PARAM_TYPE_INCLUDE_ARR_BOOKINGS,        /*!< @brief Parameter to specify whether to include the ARR bookings or not in search results. If it's set to true
                                                     the user created & ARR bookings shall be returned in the search results .If it's set to false ,only user created bookings
                                                     shall be returned in search results.Ths is an integer filter,used as a boolean flag */
    GSA_PARAM_TYPE_ENTITLEMENT_STATUS,          /*!< @brief  Parameter to specify the content entitlement status. This will be used only as property.
                                                     Refer GSA_CONTENT_ENTITLEMENT_STATUS for various entitlement status values*/
    GSA_PARAM_TYPE_PURCHASE_HISTORY_START_DATE, /*!< @brief Parameter to specify the date at which a particular content was purchased,
                                                     and used as integer property as well filter param, takes the value in EPOCH format) */
    GSA_PARAM_TYPE_PURCHASED_OFFER_TYPE,        /*!< @brief parameter to set filter and retrieve protperty, based on offer type for PDL assets
                                                     on the disk. used by DVR plugin Ulive02379825*/
    GSA_PARAM_TYPE_THUMBNAIL_URL_TYPE,          /*!< @brief Parameter to set the thumbnail url type. */
    GSA_PARAM_TYPE_HAS_PARENT_GROUP_FLAG,       /*!< @brief parameter to set filter has parent group*/

    GSA_PARAM_TYPE_EPISODE_NUMBER,              /*!< @brief parameter to set episode number filter*/

    GSA_PARAM_TYPE_SEASON_NUMBER,               /*!< @brief parameter to set season number filter*/

    GSA_PARAM_TYPE_ARCHIVED_CONTENT_FLAG,    /*!< @brief parameter to set filter has Archive content flag*/

    GSA_PARAM_TYPE_INTEGER_INVALID_HIGH,        /*!< @brief This enumeration denotes the maximum value of a integer type search param enums.
                                                     Any new integer type enum must be added such that its value is lower than this. */

    GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_LOW,  /*!< @brief This enumeration denotes the minimum value of a signed integer type search param enums.
                                                     Any new signed integer type enum must be added such that its value is higher than this. */
    GSA_PARAM_TYPE_SKIP_INDEX,                  /*!< @brief Parameter for setting skip_index. Currently this parameter is applicable only for single plug-in */
    GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_HIGH, /*!< @brief This enumeration denotes the maximum value of a signed integer type search param enums.
                                                     Any new signed integer type enum must be added such that its value is lower than this. */

    GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW,      /*!< @brief This enumeration denotes the minimum value of a Aggregate type search param enums.
                                                    Any new aggregate type enum must be added such that its value is higher than this. */
    GSA_PARAM_TYPE_SEARCH_CONFIGURATION,       /*!< @brief Parameter to set the search operation configurations uisng the #GSA_SEARCH_CONFIGURATIONS structure. */
    GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION, /*!< @brief Parameter to set the autocomplete operation configurations. */
    GSA_PARAM_TYPE_SI_SERVICE,                 /*!< @brief Parameter to set the channel using #GSA_LOCATOR structure. */
    GSA_PARAM_TYPE_AUDIO_LANG,                 /*!< @brief Parameter to set the audio language using  #GSA_SYSTEMLANG_ISO639_HANDLE. */
    GSA_PARAM_TYPE_SUBTITLE_LANG,              /*!< @brief Parameter to set the subtitle language
                                                    using #GSA_SYSTEMLANG_ISO639_HANDLE. */
    GSA_PARAM_TYPE_CLASSIFICATION_ID_LOCATOR,  /*!< @brief Parameter to set the classification id using #GSA_LOCATOR structure. */
    GSA_RESULT_PARAM_TYPE_ICON_URL,            /*!< @brief Parameter for setting the ICON URL of the searched object using GSA LOCATOR struct. */
    GSA_RESULT_PARAM_TYPE_ALBUMART_URL,        /*!< @brief Parameter for setting the ALBUMART URL of the searched object using GSA LOCATOR struct. */
    GSA_PARAM_TYPE_SERVER_URI_LIST,            /*!< @brief Parameter to set the server URL list where to perfrom the search.*/
    GSA_PARAM_TYPE_VOD_ASSET,                  /*!< @brief Parameter to Search for a VOD entry in PPS (VOD_LIBRARY Source) using #GSA_LOCATOR structure.*/
    GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST,    /*!< @brief Parameter to set list of content identifiers using #GSA_CONTENT_IDENTIFIER_LIST */
    GSA_PARAM_TYPE_AUDIO_OR_SUBTITLE_LANG,     /*!< @brief Parameter to set the audio OR Subtitile language using  #GSA_SYSTEMLANG_ISO639_HANDLE. */
    GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST,      /*!< @brief Parameter to specify list of DVR booking infos in #GSA_DVR_BOOKING_INFO_LIST.*/
    GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST,    /*!< @brief Parameter to specify list of content classification types in
                                                             #GSA_CONTENT_CLASSIFICATION_TYPE_LIST and can be used as filter. */
    GSA_PARAM_TYPE_CLASSIFICATION_KEY_LIST,             /*!< @brief Parameter to set the list of classification keys string. This can be used as filter only. */
    GSA_PARAM_TYPE_PDL_VOD_ASSET,              /*!< @brief Parameter to determine whether a particular PDL VOD asset is searchable or not.
                                                    using #GSA_LOCATOR structure*/
    GSA_PARAM_TYPE_SERVICE_ID_LIST,            /*!< @brief Parameter to specify list of service ID's of type in # GSA_SERVICE_ID_LOCATOR_LIST and
                                                    is used only as a filter. It's of aggregated data type. */
    GSA_PARAM_TYPE_SEARCH_SOURCE_TARGET_LIST,  /*!< @brief Parameter to give list of source and target using #GSA_SEARCH_SOURCE_TARGET_LIST structure.
                                                    This will be used for plugin selection.
                                                    Source  : individual value
                                                    Target  : bit mask value of target.
                                                    Note: The PARAM source Mask should be set same as the operation configuration type (search/autocomplete)
                                                    This is an Aggregate data Type */
    GSA_PARAM_TYPE_ASSET_MEDIA_URL_INFO_LIST,  /*!< @brief Parameter to specify list of URL's associated with a media object  in #GSA_ASSET_MEDIA_URL_INFO_LIST
                                                    and this will be used as a aggregated property */
    GSA_PARAM_TYPE_SEARCH_STRING_INFO,         /*!< @brief Parameter to set the search string using the
                                                    #GSA_SEARCH_STRING_INFO. This can be used only as an aggregated filter */
    GSA_PARAM_TYPE_ARR_BOOKING_LIST,           /*!< @brief Parameter to set the Automatic Recommended Recording filter using the
                                                    #GSA_ARR_PARAMETER_LIST. This can be used only as an aggregated filter and will
                                                    be applicable only to DVR source ->PCAT/SCM */
    GSA_PARAM_TYPE_ACTOR_LIST,                 /*!< @brief Parameter to specify list of actors associated with a content  in #GSA_STRING_LIST and this will  be used as
                                                    aggregated property*/
    GSA_PARAM_TYPE_DIRECTOR_LIST,              /*!< @brief Parameter to specify list of directors associated with a content  in #GSA_STRING_LIST and this will  be used
                                                    as  aggregated property*/
    GSA_PARAM_TYPE_PURCHASE_HISTORY_DEVICE_ADDRESS,/*!< @brief Parameter to specify either household ID or device ID of a device for which purchase history operation is needed,
                                                    using #GSA_DEVICE_ADDR structure. Used as aggregated property only (not filter) */
    GSA_PARAM_TYPE_EPG_INFO_MASK,              /*!< @brief Parameter to specify epg info mask information using
                                                        using #GSA_CONTENT_EPG_INFO structure. Used as aggregated filter only */

    GSA_PARAM_TYPE_SERVICE_TYPE_MASK,              /*!< @brief Parameter to specify service type mask information
                                                            using #GSA_SERVICE_FILTER_INFO structure. Used as aggregated filter only */
    GSA_PARAM_TYPE_EXTENDED_DESCRIPTION,        /*!< @brief Parameter to specify Extended Description information
                                                            using #GSA_EXTENDED_DESCRIPTION_LIST structure. Used as aggregated */
	GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH,     /*!< @brief This enumeration denotes the maximun value of a Aggregate type search param enums.
													Any new aggregate type enum must be added such that its value is lower than this. */

    GSA_PARAM_TYPE_LAST_VALUE
}GSA_PARAM_TYPE;

/** @brief These ARR filters represent particular characteristics of a recording such as a highlight or a personalised recommendation;
    However the actual meaning of the filter and the values it may contain is determined by the classification hierarchy and as
    such it is not possible to derive there meaning in middleware. */
typedef enum GSA_ARR_FILTER_TYPE_
{
    GSA_ARR_FILTER_TYPE_UNDEF     = 0U,
    GSA_ARR_FILTER_TYPE_ONE       = 1U,
    GSA_ARR_FILTER_TYPE_TWO       = 2U,
    GSA_ARR_FILTER_TYPE_THREE     = 3U,
    GSA_ARR_FILTER_TYPE_FOUR      = 4U,
    GSA_ARR_FILTER_TYPE_FIVE      = 5U,
    GSA_ARR_FILTER_TYPE_LAST_VALUE = 6U
}GSA_ARR_FILTER_TYPE;

/*!< @brief Enumeration listing entitlement status and will be retrieved by GSA_PARAM_TYPE_ENTITLEMENT_STATUS */

typedef enum GSA_CONTENT_ENTITLEMENT_STATUS_
{
    GSA_CONTENT_ENTITLEMENT_STATUS_UNDEF,                       /*!< @brief Undefined GSA content entitlement status. */
    GSA_CONTENT_ENTITLEMENT_STATUS_ENTITLED,                    /*!< @brief GSA content entitlement status subscribed. */
    GSA_CONTENT_ENTITLEMENT_STATUS_NOT_ENTITLED,                /*!< @brief GSA content entitlement status not subscribed. */
    GSA_CONTENT_ENTITLEMENT_STATUS_ENTITLED_OFFERS_NOT_SET,     /*!< @brief GSA content entitlement status entitlement offer not set.
                                                                     This is an error case, if there is no offer list set by client */
    GSA_CONTENT_ENTITLEMENT_STATUS_CONTENT_OFFERS_NOT_PRESENT,  /*!< @brief GSA content entitlement status content offer not present.
                                                                     This is an error case, if there is no content offers present in CMDC */
    GSA_CONTENT_ENTITLEMENT_STATUS_UNKNOWN,                     /*!< @brief GSA content entitlement status for error any unknown errors. from CMDC */
    GSA_CONTENT_ENTITLEMENT_STATUS_LAST_VALUE                   /*!< @brief Last value of GSA content entitlement status.*/
} GSA_CONTENT_ENTITLEMENT_STATUS;

typedef enum GSA_ASSET_TYPE_
{
    GSA_ASSET_TYPE_UNDEF,                              /*!< @brief Undefined  */
    GSA_ASSET_TYPE_VIDEO,                              /*!< @brief Request for video */
    GSA_ASSET_TYPE_AUDIO,                              /*!< @brief Request for audio */
    GSA_ASSET_TYPE_IMAGE,                              /*!< @brief Request for image */
    GSA_ASSET_TYPE_ALBUM,                              /*!< @brief Request for album */
    GSA_ASSET_TYPE_ARTIST,                             /*!< @brief Request for artist */
    GSA_ASSET_TYPE_GENRE,                              /*!< @brief Request for genre */
    GSA_ASSET_TYPE_LAST_VALUE                          /*!< @brief Last value */
}GSA_ASSET_TYPE;

/** @brief Enumeration will list from where the search originated. This can be used to calculate relavency */
typedef enum GSA_SEARCH_ORIGIN_
{
    GSA_SEARCH_ORIGIN_UNDEF,                           /*!< @brief Invalid value */
    GSA_SEARCH_ORIGIN_MAIN_MENU,                       /*!< @brief search is originated from main menu */
    GSA_SEARCH_ORIGIN_LIBRARY,                         /*!< @brief search is originated from library */
    GSA_SEARCH_ORIGIN_GUIDE,                           /*!< @brief search is originated from guide */
    GSA_SEARCH_ORIGIN_STORE,                           /*!< @brief search is originated from store */
    GSA_SEARCH_ORIGIN_LAST_VALUE                       /*!< @brief Invalid value */
}GSA_SEARCH_ORIGIN;

/** @brief Enumeration listing the different video formats as parameter query result.*/
typedef enum GSA_VIDEO_FORMAT_
{
    GSA_VIDEO_FORMAT_UNDEF,                            /*!< @brief Undefined Video Format */
    GSA_VIDEO_FORMAT_SD,                               /*!< @brief Video Format is SD. */
    GSA_VIDEO_FORMAT_HD,                               /*!< @brief Video Format is HD. */
    GSA_VIDEO_FORMAT_3D,                               /*!< @brief Video Format is 3D. */
    GSA_VIDEO_FORMAT_UHD_4K,                           /*!< @brief Video Format is UHD 4K. */
    GSA_VIDEO_FORMAT_UHD_HDR10,                        /*!< @brief Video Format is UHD HDR10. */
    GSA_VIDEO_FORMAT_UHD_HDR10_PLUS,                   /*!< @brief Video Format is UHD HDR10+. */
    GSA_VIDEO_FORMAT_UHD_HLG,                          /*!< @brief Video Format is UHD HLG. */
    GSA_VIDEO_FORMAT_LAST_VALUE                        /*!< @brief Last value of Video Format type. */
}GSA_VIDEO_FORMAT;

/** @brief Enumeration listing the various types of content available. */
typedef enum GSA_CONTENT_TYPE_
{
    GSA_CONTENT_TYPE_UNDEF,                       /*!< @brief Undefined Content Type. */
    GSA_CONTENT_TYPE_AUDIO,                       /*!< @brief Content Type Audio. */
    GSA_CONTENT_TYPE_VIDEO,                       /*!< @brief Content Type Video. */
    GSA_CONTENT_TYPE_ALL,                         /*!< @brief All content Types. */
    GSA_CONTENT_TYPE_LAST_VALUE                   /*!< @brief Last value of Content Type. */
}GSA_CONTENT_TYPE;

/** @brief Enumeration listing the sources which will come as parameter query result.*/
typedef enum GSA_PARAM_QUERY_RESULT_SOURCE_
{
    GSA_PARAM_QUERY_RESULT_SOURCE_UNDEF,               /*!< @brief The source is invalid */
    GSA_PARAM_QUERY_RESULT_SOURCE_SI,                  /*!< @brief The source is SI */
    GSA_PARAM_QUERY_RESULT_SOURCE_DVR,                 /*!< @brief The source is DVR */
    GSA_PARAM_QUERY_RESULT_SOURCE_VOD,                 /*!< @brief The source is VOD */
    GSA_PARAM_QUERY_RESULT_SOURCE_PDL,                 /*!< @brief The source is PDL */
    GSA_PARAM_QUERY_RESULT_SOURCE_RESTART_TV,          /*!< @brief The source is RESTART_TV */
    GSA_PARAM_QUERY_RESULT_SOURCE_CATCHUP_TV,          /*!< @brief The source is CATCHUP_TV */
    GSA_PARAM_QUERY_RESULT_SOURCE_LAST_VALUE           /*!< @brief The source is invalid */
}GSA_PARAM_QUERY_RESULT_SOURCE;

/** @brief Enumeration listing the various PCAT view required for EPG. This will be using as a filter to PCAT*/
typedef enum GSA_RECORD_STATUS_
{
    GSA_RECORD_STATUS_UNDEF,                                    /*!< @brief Invalid value */
    GSA_RECORD_STATUS_SCHEDULED_AND_FAILED_RECORDINGS,          /*!< @brief Flag to filter bookings and failed recordings */
    GSA_RECORD_STATUS_VIEWABLE_RECORDINGS,                      /*!< @brief Flag to filter viewable recordings */
    GSA_RECORD_STATUS_VIEWABLE_AND_FAILED_RECORDINGS,           /*!< @brief Flag to filter viewable and failed recordings */
    GSA_RECORD_STATUS_UNWATCHED_RECORDINGS,                     /*!< @brief Flag to filter unwatched recordings */
    GSA_RECORD_STATUS_WATCHED_RECORDINGS,                       /*!< @brief Flag to filter watched recordings */
    GSA_RECORD_STATUS_RECENTLY_ADDED_RECORDINGS,                /*!< @brief Flag to filter recently added recordings */
    GSA_RECORD_STATUS_SERIES_ONLY_RECORDINGS,                   /*!< @brief Flag to filter series-only recordings */
    GSA_RECORD_STATUS_ONE_OFF_VIEWABLE_RECORDINGS,              /*!< @brief Flag to filter one-off recordings */
    GSA_RECORD_STATUS_FAILED_RECORDINGS,                        /*!< @brief Flag to filter failed recordings */
    GSA_RECORD_STATUS_SCHEDULED_RECORDINGS,                     /*!< @brief Flag to filter scheduled recordings */
    GSA_RECORD_STATUS_CANCELLED_RECORDINGS,                     /*!< @brief Flag to filter Cancelled recording (Failed + Partial)*/
    GSA_RECORD_STATUS_ALL,                                      /*!< @brief Flag to filter recording contents of all states */
    GSA_RECORD_STATUS_LAST_VALUE                                /*!< @brief Invalid last value */
}GSA_RECORD_STATUS;

/** @brief Enumeration listing the various recording states. This will be a part of DVR result*/
typedef enum GSA_BOOKING_STATE_
{
    GSA_BOOKING_STATE_UNDEF,                                    /*!< @brief Invalid value*/
    GSA_BOOKING_STATE_BOOKED,                                   /*!< @brief Booked pending action*/
    GSA_BOOKING_STATE_RECORDED,                                 /*!< @brief Booked programme has been recorded */
    GSA_BOOKING_STATE_RECORDING,                                /*!< @brief Currently recording */
    GSA_BOOKING_STATE_NOT_RECORDED,                             /*!< @brief Booked programme failed to record */
    GSA_BOOKING_STATE_PARTIAL_RECORDED,                         /*!< @brief Booked programme has finished recording but part of the programme is missing */
    GSA_BOOKING_STATE_PARTIAL_RECORDING,                        /*!< @brief Currently recording but part of the programme is missing */
    GSA_BOOKING_STATE_LAST_VALUE                                /*!< @brief Invalid value*/
}GSA_BOOKING_STATE;

/** @brief Enumeration listing the various types of search. */
typedef enum GSA_SEARCH_TYPE_
{
    GSA_SEARCH_TYPE_UNDEF,                       /*!< @brief Undefined Search Type. */
    GSA_SEARCH_TYPE_NORMAL_SEARCH,               /*!< @brief Normal search. */
    GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH,      /*!< @brief Recommendation search. */
    GSA_SEARCH_TYPE_GRID_REQUEST,                /*!< @brief Grid Request search. */
    GSA_SEARCH_TYPE_LAST_VALUE                   /*!< @brief Last value of Search Type. */
}GSA_SEARCH_TYPE;

/** @brief Enumeration listing Carousel mode. */
typedef enum GSA_CAROUSEL_MODE_
{
    GSA_CAROUSEL_MODE_UNDEF,        /*!< @brief Undefined carousel mode. */
    GSA_CAROUSEL_MODE_ON,           /*!< @brief carousel mode (circular navigation) on. */
    GSA_CAROUSEL_MODE_OFF,          /*!< @brief carousel mode (circular navigation) off. */
    GSA_CAROUSEL_MODE_LAST_VALUE    /*!< @brief Last value of carousel. */
}GSA_CAROUSEL_MODE;

/** @brief Enumeration listing Empty Groups. */
typedef enum GSA_EMPTY_GROUPS_
{
    GSA_EMPTY_GROUPS_UNDEF,        /*!< @brief Undefined empty groups. */
    GSA_EMPTY_GROUPS_ON,           /*!< @brief empty groups (empty groups) on. */
    GSA_EMPTY_GROUPS_OFF,          /*!< @brief empty groups (empty groups) off. */
    GSA_EMPTY_GROUPS_LAST_VALUE    /*!< @brief Last value of empty groups. */
}GSA_EMPTY_GROUPS;



/** @brief Enumeration listing recommendation search type. */
typedef enum GSA_RECOMMENDATION_TYPE_
{
    GSA_RECOMMENDATION_TYPE_UNDEF,                            /*!< @brief Undefined recommendation search type. */
    GSA_RECOMMENDATION_TYPE_CONTENT_BY_PREFERENCE,            /*!< @brief Content Preference Based Recommendation Request.
                                                                   This recommendations based on users previous viewing habits.*/
    GSA_RECOMMENDATION_TYPE_CONTENT_BY_CONTEXT,               /*!< @brief Content Context Recommendation Request.
                                                                   This recommendations based on the users location within the guide (context).*/
    GSA_RECOMMENDATION_TYPE_KV_CONTENT_BY_PREFERENCE,         /*!< @brief Content Preference Based Recommendation Request with keyed response.
                                                                   This recommendations based on users previous viewing habits.*/
    GSA_RECOMMENDATION_TYPE_KV_CONTENT_BY_CONTEXT,            /*!< @brief Content Context Recommendation Request with keyed response.
                                                                   This recommendations based on the users location within the guide (context).*/
    GSA_RECOMMENDATION_TYPE_KV_CONTENT_BY_RELATED_CONTENT,    /*!< @brief Related content Recommendation Request with keyed response.
                                                                   This recommendations based on a particular content (related to the content).*/
    GSA_RECOMMENDATION_TYPE_LAST_VALUE                        /*!< @brief Last value of recommendation search type. */
}GSA_RECOMMENDATION_TYPE;

/* Recommendation origin type. */
typedef enum GSA_RECOMMENDATION_ORIGIN_TYPE_
{
    GSA_RECOMMENDATION_ORIGIN_TYPE_UNDEF                   = 0, /*!< @brief Undefined recommendation origin type. */
    GSA_RECOMMENDATION_ORIGIN_TYPE_CACHED_RECOMMENDATIONS  = 1, /*!< @brief recommendation origin from the cached database. */
    GSA_RECOMMENDATION_ORIGIN_TYPE_SERVER_RECOMMENDATIONS  = 2, /*!< @brief recommendation origin from the Server. */
    GSA_RECOMMENDATION_ORIGIN_TYPE_LAST                    = 3  /*!< @brief Last value of recommendation origin type. */
} GSA_RECOMMENDATION_ORIGIN_TYPE;

/** @brief Enumeration listing the jump string Directions */
typedef enum GSA_JUMP_STRING_DIRECTION_
{
    GSA_JUMP_STRING_DIRECTION_UNDEF,            /*!< @brief Undefined Jump direction. */
    GSA_JUMP_STRING_DIRECTION_FORWARD_FIRST,    /*!< @brief Jump Forward direction and give list from first asset started with the string  */
    GSA_JUMP_STRING_DIRECTION_FORWARD_LAST,     /*!< @brief Jump Forward direction and give list from last asset started with the string   */
    GSA_JUMP_STRING_DIRECTION_BACKWARD_FIRST,   /*!< @brief Jump Backward direction and give list from first asset started with the string */
    GSA_JUMP_STRING_DIRECTION_BACKWARD_LAST,    /*!< @brief Jump Backward direction and give list from last asset started with the string  */
    GSA_JUMP_STRING_DIRECTION_LAST_VALUE        /*!< @brief Direction last value. */
}GSA_JUMP_STRING_DIRECTION;

/*! @brief Enumeration listing the addressing type used for purchase history */
typedef enum GSA_DEVICE_ADDRESS_TYPE_
{
    GSA_DEVICE_ADDRESS_TYPE_UNDEF,              /*!< @brief Undefined Addressing type. */
    GSA_DEVICE_ADDRESS_TYPE_HOUSEHOLD_INFO,     /*!< @brief Addressing is by using house hold info */
    GSA_DEVICE_ADDRESS_TYPE_DEVICE_INFO,        /*!< @brief Addressing is by using device related info */
    GSA_DEVICE_ADDRESS_TYPE_LAST_VALUE          /*!< @brief Last Value of purchase history addressing type. */
}GSA_DEVICE_ADDRESS_TYPE;

/** @brief DLNA object locator to uniquely identify the object on server */
typedef struct GSA_DLNA_OBJECT_LOCATOR_
{
    GSA_RESULT_STRING  object_id;
    GSA_RESULT_STRING  server_udn;
} GSA_DLNA_OBJECT_LOCATOR;


/** @brief Structure used to set Search server URL and UDN settings. */
typedef struct GSA_SERVER_INFO_
{
    GSA_SEARCH_SOURCE   search_source;
    GSA_STRING_DATA     server_udnurl;
    GSA_STRING_DATA     object_id;
}GSA_SERVER_INFO;


/** @brief Structure used to set multiple search server settings. */
typedef struct GSA_SERVER_INFO_LIST_
{
    uint32_t            num_of_servers;
    GSA_SERVER_INFO     server_info_list[GSA_MAX_NUM_OF_SERVERS];
}GSA_SERVER_INFO_LIST;

/** @brief Structure used to set Key value pairs identifying the type of description and value */
typedef struct GSA_EXTENDED_DESCRIPTION_
{
    GSA_STRING_DATA desc_key;           /*!< @brief key is the tag identifying the type of description */
    GSA_STRING_DATA desc_handle;        /*!< @brief handle is the description */
}GSA_EXTENDED_DESCRIPTION;

/** @brief Structure used to set multiple extended description settings. */
typedef struct GSA_EXTENDED_DESCRIPTION_LIST_
{
    uint32_t                    num_of_desc;
    GSA_EXTENDED_DESCRIPTION    *ext_desc;
}GSA_EXTENDED_DESCRIPTION_LIST;

/** @brief Structure used to specify booking info of DVR content. */
typedef struct GSA_DVR_BOOKING_INFO_
{
    GSA_DVR_BOOKING_TYPE      booking_type;               /*!< @brief Booking type of DVR content. */
    GSA_DVR_BOOKING_MODE      booking_mode;               /*!< @brief Booking mode of DVR content. */
    GSA_DVR_BOOKING_SOURCE    booking_source;             /*!< @brief Booking source of DVR content. */
    GSA_DVR_CONTENT_STATUS    content_status;             /*!< @brief Content status of DVR content. */
    GSA_DVR_CONTENT_PLAYBACK_STATUS playback_status;      /*!< @brief Playback status of DVR content. */
    GSA_SEARCH_TARGET_MASK    search_target;              /*!< @brief target for which this DVR booking info applicable for */

    /*! @brief status of the DVR content. Members have to be set depending on booking type. */
    union
    {
        GSA_DVR_RECORD_STATUS record_status;              /*!< @brief Record status of DVR content. */
        GSA_PDL_DOWNLOAD_STATUS download_status;          /*!< @brief PDL Download status of DVR content. */
        GSA_DVR_REMINDER_STATUS reminder_status;          /*!< @brief Reminder status of DVR content. */
    } status;
}GSA_DVR_BOOKING_INFO;

/** @brief Structure used to specify source and target type pair. */
typedef struct GSA_SEARCH_SOURCE_TARGET_
{
    GSA_SEARCH_SOURCE       source;      /*!< @brief search source. */
    GSA_SEARCH_TARGET_MASK  targets;     /*!< @brief search target mask value (more than one value with bit mask). */
}GSA_SEARCH_SOURCE_TARGET;

/** @brief Structure used to set list of source targets for plugin selection. */
typedef struct GSA_SEARCH_SOURCE_TARGET_LIST_
{
    uint32_t                    nb_values;                  /*!< @brief Number of source & target values. */
    GSA_SEARCH_SOURCE_TARGET   *search_source_target_list;  /*!< @brief Reference to source & target values. */
}GSA_SEARCH_SOURCE_TARGET_LIST;

/** @brief Structure used to specify the url info of a media object */
typedef struct GSA_ASSET_MEDIA_URL_INFO_
{
    GSA_ASSET_MEDIA_URL_TYPE  url_type;           /*!< @brief Type of the URL */
    GSA_STRING_DATA           url;                /*!< @brief URL string.associated with the media object */
} GSA_ASSET_MEDIA_URL_INFO;

/** @brief Structure used to set list of DVR booking infos. */
typedef struct GSA_DVR_BOOKING_INFO_LIST_
{
    uint32_t                nb_values;               /*!< @brief Number of booking info values. */
    GSA_DVR_BOOKING_INFO   *booking_info_list;       /*!< @brief Reference to booking info values. */
}GSA_DVR_BOOKING_INFO_LIST;

/** @brief Structure used to set list of content classification infos. */
typedef struct GSA_CONTENT_CLASSIFICATION_TYPE_LIST_
{
    uint32_t                          nb_values;                     /*!< @brief Number of content classification type values. */
    GSA_CONTENT_CLASSIFICATION_TYPE  *content_classfication_list;    /*!< @brief Reference to content classification type values. */
}GSA_CONTENT_CLASSIFICATION_TYPE_LIST;

/** @brief Structure used to set multiple content identifiers. */
typedef struct GSA_CONTENT_IDENTIFIER_LIST_
{
    uint32_t            nb_identifiers;           /*!< @brief Number of  content identifiers present */
    GSA_PLAIN_STRING   *content_identifier;       /*!< @brief reference will hold array of content identifiers
                                                       encapsulated string with content id, content instance id,
                                                       content source(CMDC, MRDVR, PPS etc), content type(SI, VOD etc)and
                                                       other identifier(Event Reference,PVR program id etc) info.*/
}GSA_CONTENT_IDENTIFIER_LIST;

/** @brief Structure used to set list of classification keys. */
typedef struct GSA_CLASSIFICATION_KEY_LIST_
{
    uint32_t            num_of_classification_keys;    /*!< @brief Number of classification keys  */
    GSA_STRING_DATA    *classification_key_list;       /*!< @brief reference will hold list of classification keys */
}GSA_CLASSIFICATION_KEY_LIST;


/** @brief Structure used to set the list of service ID's of the Catch Up Content */
typedef struct GSA_SERVICE_ID_LOCATOR_LIST_
{
    uint32_t        num_service_ids;                          /*!< @brief Number of service ID's. */
    GSA_LOCATOR    *service_id_list;                          /*!< @brief Service_id locator array. Service id array must be  allocated & filled by the client.
                                                                   GSA makes a deep copy of the service ID list*/
}GSA_SERVICE_ID_LOCATOR_LIST;

/** @brief Structure used to set list of media asset url's. */
typedef struct GSA_ASSET_MEDIA_URL_INFO_LIST_
{
    uint32_t                    num_urls;             /*!< @brief Number of url's associated with that media object */
    GSA_ASSET_MEDIA_URL_INFO   *asset_media_info;     /*!< @brief Reference to media asset info structure */
}GSA_ASSET_MEDIA_URL_INFO_LIST;

/** @brief Structure used to set multiple ARR filters. */
typedef struct GSA_ARR_PARAMETER_
{
    GSA_ARR_FILTER_TYPE  filter_type;                 /*!< @brief Here filter_type indicates any of the GSA_ARR_FILTER_TYPE */
    uint32_t             filter_value;                /*!< @brief This indicates the value of that specific filter_type */

}GSA_ARR_PARAMETER;

/** @brief This is an array of ARR filter parameters */
typedef struct GSA_ARR_PARAMETER_LIST_
{
    GSA_ARR_PARAMETER   *arr_filter_parameter;        /*!< @brief An array of GSA_ARR_FILTER_TYPE */
    uint32_t             num_filter_parameters;       /*!< @brief This value indicates the number of GSA_ARR_FILTER_TYPE set by the application. */
} GSA_ARR_PARAMETER_LIST;

/*! @brief String list structure. */
typedef struct GSA_STRING_LIST_
{
    uint32_t           num_string;       /*!< @brief Number of strings */
    GSA_STRING_DATA   *string;           /*!< @brief List of strings */
} GSA_STRING_LIST;

/** @brief Structure used to set epg bit information. */
typedef struct GSA_CONTENT_EPG_INFO_
{
    uint32_t            epg_info_mask;    /*!< @brief EPG info mask values */
    bool                negate;           /*!< @brief Negate of EPG info mask required or not*/
}GSA_CONTENT_EPG_INFO;

/** @brief Structure used to set service type filter mask information. */
typedef struct GSA_SERVICE_FILTER_INFO_
{
    uint32_t            service_type_mask;    /*!< @brief Service type mask values and it is applicable only for Evolution */
    bool                negate;               /*!< @brief Negate of service type mask required or not */
}GSA_SERVICE_FILTER_INFO;

/** @brief Content Instance Mask, used by Application to indicate the required content type (grouped / nongroup).
    Application sets this configuration using #GSA_PARAM_TYPE_CONTENT_INSTANCE_FLAG param type. */

#define GSA_CONTENT_INSTANCE_TYPE_MASK_NON_GROUP (0x00000001)    /*!< @brief Contents that are individually recorded,
                                                                      explicitly recorded only comes under non-group */

#define GSA_CONTENT_INSTANCE_TYPE_MASK_GROUP     (0x00000002)    /*!< @brief Contents that are recorded under series, signups etc
                                                                      comes under Group category */

/*! @} */


/** @defgroup GSA_SEARCH_CRITERIA_FLAGS Search Criteria Flags */
/*! @{ */

/** @brief The search criteria flags for the various sources handled by GSA. */
typedef uint32_t GSA_SEARCH_CRITERIA_FLAGS;

/** @brief Enumeration listing the search criteria content format - GSA_PARAM_TYPE_SEARCH_CRITERIA_VIDEO_FORMAT. */

typedef enum GSA_VIDEO_FORMAT_FLAG_
{
    GSA_VIDEO_FORMAT_FLAG_UNDEF         = 0x0U,         /*!< @brief Undefined video format flag. */
    GSA_VIDEO_FORMAT_FLAG_SD            = 0x1U,         /*!< @brief Flag to filter Standard Definition video format. */
    GSA_VIDEO_FORMAT_FLAG_HD            = 0x2U,         /*!< @brief Flag to filter High Definition video format. */
    GSA_VIDEO_FORMAT_FLAG_3D            = 0x4U,         /*!< @brief Flag to filter 3D video format. */
    GSA_VIDEO_FORMAT_FLAG_UHD_4K        = 0x8U,         /*!< @brief Flag to filter UHD_4K format. */
    GSA_VIDEO_FORMAT_FLAG_UHD_HDR10     = 0x10U,        /*!< @brief Flag to filter UHD_HDR10 format. */
    GSA_VIDEO_FORMAT_FLAG_UHD_HDR10PLUS = 0x20U,        /*!< @brief Flag to filter UHD_HDR10+ format. */
    GSA_VIDEO_FORMAT_FLAG_UHD_HLG       = 0x40U,        /*!< @brief Flag to filter UHD_HLG format. */
    GSA_VIDEO_FORMAT_FLAG_LAST_VALUE    = 0xFFFFFFFFU   /*!< @brief Last Value of GSA_VIDEO_FORMAT_FLAG. */
}GSA_VIDEO_FORMAT_FLAG;


/** @brief Enumeration listing the search criteria DRM Flag - GSA_PARAM_TYPE_SEARCH_CRITERIA_CONTENT_DRM.. */
typedef enum GSA_CONTENT_DRM_FLAG_
{
    GSA_CONTENT_DRM_FLAG_UNDEF              = 0x0U,        /*!< @brief Undefined Content DRM . */
    GSA_CONTENT_DRM_FLAG_IPPV               = 0x1U,        /*!< @brief Flag to filter Impulse Pay-Per-View events or assets. */
    GSA_CONTENT_DRM_FLAG_OPPV               = 0x2U,        /*!< @brief Flag to filter Order ahead Pay-Per-View events or assets. */
    GSA_CONTENT_DRM_FLAG_ISU                = 0x4U,        /*!< @brief Flag to filter Impluse subscription based events*/
    GSA_CONTENT_DRM_FLAG_SUBSCRIPTION       = 0x8U,        /*!< @brief Flag to filter subscription based assets */
    GSA_CONTENT_DRM_FLAG_FREE               = 0x10U,       /*!< @brief Flag to filter free events or assets. */
    GSA_CONTENT_DRM_FLAG_SCRAMBLED          = 0x20U,       /*!< @brief Flag to filter scrambled events or assets. */
    GSA_CONTENT_DRM_FLAG_HEP_PURCHASE       = 0x40U,       /*!< @brief Flag to filter HEP purchase contents. */
    GSA_CONTENT_DRM_FLAG_LAST_VALUE         = 0xFFFFFFFFU  /*!< @brief Last Value of GSA_CONTENT_DRM_FLAG. */
}GSA_CONTENT_DRM_FLAG;


/** @brief Enuemration listing the search criteria Group Video type - GSA_PARAM_TYPE_SEARCH_CRITERIA_GROUP_VIDEO_TYPE.. */
typedef enum GSA_GROUP_VIDEO_TYPE_FLAG_
{
    GSA_GROUP_VIDEO_TYPE_FLAG_UNDEF              = 0x0U,        /*!< @brief Undefined Group Video flag. */
    GSA_GROUP_VIDEO_TYPE_FLAG_PUSH               = 0x1U,        /*!< @brief Flag to filter PUSH events. */
    GSA_GROUP_VIDEO_TYPE_FLAG_SERIES             = 0x2U,        /*!< @brief Flag to filter series events or assets */
    GSA_GROUP_VIDEO_TYPE_FLAG_PRESENTATION       = 0x4U,        /*!< @brief Flag to filter presentation events. */
    GSA_GROUP_VIDEO_TYPE_FLAG_SHOW               = 0x8U,        /*!< @brief Flag to filter show events. */
    GSA_GROUP_VIDEO_TYPE_FLAG_ONE_OFF            = 0x10U,       /*!< @brief Flag to filter one-off events. */
    GSA_GROUP_VIDEO_TYPE_FLAG_SIGNUP             = 0x20U,       /*!< @brief Group items by Sign-Up ID information */
    GSA_GROUP_VIDEO_TYPE_FLAG_CATCHUP            = 0x40U,       /*!< @brief Group items by catch up  event*/
    GSA_GROUP_VIDEO_TYPE_FLAG_SERIES_NAME        = 0x80U,       /*!< @brief Flag to filter events based on Group name signaled using delimiters <0x8C> */
    GSA_GROUP_VIDEO_TYPE_FLAG_PRIME_TIME         = 0x100U,      /*!< @brief Group items by PT */
    GSA_GROUP_VIDEO_TYPE_FLAG_SEASON_NUMBER      = 0x200U,      /*!< @brief Group items by season number */
    GSA_GROUP_VIDEO_TYPE_FLAG_LAST_VALUE         = 0xFFFFFFFFU  /*!< @brief Last Value of Group Video type. */
}GSA_GROUP_VIDEO_TYPE_FLAG;

/** @brief Enuemration listing the search criteria Group type which is used to flag assets which belong to a particular group */
typedef enum GSA_GROUP_TYPE_FLAG_
{
    GSA_GROUP_TYPE_UNDEF            = GSA_GROUP_VIDEO_TYPE_FLAG_UNDEF,        /*!< @brief Undefined Group Type flag */

    GSA_GROUP_TYPE_PUSH             = GSA_GROUP_VIDEO_TYPE_FLAG_PUSH,         /*!< @brief Flag to filter PUSH events */

    GSA_GROUP_TYPE_SERIES           = GSA_GROUP_VIDEO_TYPE_FLAG_SERIES,       /*!< @brief Flag to filter Series events */

    GSA_GROUP_TYPE_PRESENTATION     = GSA_GROUP_VIDEO_TYPE_FLAG_PRESENTATION, /*!< @brief Flag to filter Presentation events */

    GSA_GROUP_TYPE_SHOW             = GSA_GROUP_VIDEO_TYPE_FLAG_SHOW,         /*!< @brief Flag to filter Show events */

    GSA_GROUP_TYPE_SIGNUP           = GSA_GROUP_VIDEO_TYPE_FLAG_SIGNUP,       /*!< @brief Flag to filter events based on SignupID */

    GSA_GROUP_TYPE_SERIES_NAME      = GSA_GROUP_VIDEO_TYPE_FLAG_SERIES_NAME,  /*!< @brief Flag to filter events based on Group name signaled using delimiters <0x8C> */

    GSA_GROUP_TYPE_CATCHUP          = GSA_GROUP_VIDEO_TYPE_FLAG_CATCHUP,      /*!< @brief Flag to filter catch up events (deprecated , need to use GSA_PARAM_TYPE_SEARCH_CRITERIA_CATCHUP) */

    GSA_GROUP_TYPE_PRIME_TIME       = GSA_GROUP_VIDEO_TYPE_FLAG_PRIME_TIME,   /*!< @brief Flag to filter PT Events */

    GSA_GROUP_TYPE_SEASON           = GSA_GROUP_VIDEO_TYPE_FLAG_SEASON_NUMBER,/*!< @brief Flag to filter season */

    GSA_GROUP_TYPE_LAST_VALUE       = GSA_GROUP_VIDEO_TYPE_FLAG_LAST_VALUE    /*!< @brief Last Value of Group type flag */
}GSA_GROUP_TYPE_FLAG;
/** @brief Enuemration listing the search criteria RECORDED_STATUS - GSA_PARAM_TYPE_SEARCH_CRITERIA_RECORDED_STATUS.. */
typedef enum GSA_RECORDED_STATUS_FLAG_
{
    GSA_RECORDED_STATUS_FLAG_UNDEF                  = 0x0U,        /*!< @brief Undefined Record status flag. */
    GSA_RECORDED_STATUS_FLAG_RECORDED               = 0x1U,        /*!< @brief Flag to filter recorded event events. */
    GSA_RECORDED_STATUS_FLAG_RECORDED_VIEWED        = 0x2U,        /*!< @brief Flag to filter recorded viewed events. */
    GSA_RECORDED_STATUS_FLAG_RECORDED_NOT_VIEWED    = 0x4U,        /*!< @brief Flag to filter recorded not viewed events. */
    GSA_RECORDED_STATUS_FLAG_FAILED                 = 0x8U,        /*!< @brief Flag to filter recording failed events. */
    GSA_RECORDED_STATUS_FLAG_DOWNLOADED             = 0x10U,       /*!< @brief Flag to filter downloaded events. */
    GSA_RECORDED_STATUS_FLAG_PARTIAL                = 0x20U,       /*!< @brief Flag to filter partial recorded events. */
    GSA_RECORDED_STATUS_FLAG_LAST_VALUE             = 0xFFFFFFFFU  /*!< @brief Last Value of Record status flag. */
}GSA_RECORDED_STATUS_FLAG;


/** @brief Enuemration listing the search criteria SUBTITLES-GSA_PARAM_TYPE_SEARCH_CRITERIA_SUBTITLES. */
typedef enum GSA_SUBTITLES_FLAG_
{
    GSA_SUBTITLES_FLAG_UNDEF                    = 0x0U,         /*!< @brief Undefined Subtitle Flag. */
    GSA_SUBTITLES_FLAG_CLOSE_CAPTION            = 0x1U,         /*!< @brief Flag to filter on Close caption. */
    GSA_SUBTITLES_FLAG_SUBTITLE                 = 0x2U,         /*!< @brief Flag to filter on subtitle events. */
    GSA_SUBTITLES_FLAG_TELETEXT                 = 0x4U,         /*!< @brief Flag to filter on teletext events. */
    GSA_SUBTITLES_FLAG_LAST_VALUE               = 0xFFFFFFFFU   /*!< @brief Last Value of Subtitle Flag. */
}GSA_SUBTITLES_FLAG;

/** @brief Enuemration listing the various audio types. */
typedef enum GSA_AUDIO_TYPE_FLAG_
{
    GSA_AUDIO_TYPE_FLAG_UNDEF               = 0x00U,        /*!< @brief Undefined Audio type flag. */
    GSA_AUDIO_TYPE_FLAG_NO_SOUND            = 0x01U,        /*!< @brief Flag to indicate no sound Audio type. */
    GSA_AUDIO_TYPE_FLAG_MONO                = 0x02U,        /*!< @brief Flag to indicate mono Audio type. */
    GSA_AUDIO_TYPE_FLAG_STEREO              = 0x04U,        /*!< @brief Flag to indicate stereo Audio type. */
    GSA_AUDIO_TYPE_FLAG_SURROUND            = 0x08U,        /*!< @brief Flag to indicate multi channel Audio type. */
    GSA_AUDIO_TYPE_FLAG_DOLBY_DIGITAL       = 0x10U,        /*!< @brief Flag to indicate dolby digital Audio type. */
    GSA_AUDIO_TYPE_FLAG_DOLBY_PROLOGIC      = 0x20U,        /*!< @brief Flag to indicate dolby prologic Audio type. */
    GSA_AUDIO_TYPE_FLAG_MOVIE_THEATRE       = 0x40U,        /*!< @brief Flag to indicate movie theatre Audio type. */
    GSA_AUDIO_TYPE_FLAG_DOLBY_DIGITAL_PLUS  = 0x80U,        /*!< @brief Flag to indicate dolby digital plus Audio type. */
    GSA_AUDIO_TYPE_FLAG_LAST_VALUE          = 0xFFFFFFFFU   /*!< @brief Last Value of Audio type flag. */
}GSA_AUDIO_TYPE_FLAG;

/** @brief Enuemration listing the Adult Search criteria type value exposed by GSA. */
typedef enum GSA_CRITERIA_ADULT_TYPE_VALUE_
{
    GSA_CRITERIA_ADULT_TYPE_UNDEF,              /*!< @brief Adult Criteria Undefined. */
    GSA_CRITERIA_ADULT_TYPE_NON_ADULT,          /*!< @brief Adult Criteria non adult. */
    GSA_CRITERIA_ADULT_TYPE_ONLY_ADULT,         /*!< @brief Adult Criteria only adult. */
    GSA_CRITERIA_ADULT_TYPE_ALL,                /*!< @brief Adult Criteria all content. */
    GSA_CRITERIA_ADULT_TYPE_LAST_VALUE          /*!< @brief Adult Criteria Last Value. */
} GSA_CRITERIA_ADULT_TYPE_VALUE;

/*! @brief Enuemration listing the Catchup Search criteria type value exposed by GSA. */
typedef enum GSA_CRITERIA_CATCHUP_TYPE_VALUE_
{
    GSA_CRITERIA_CATCHUP_TYPE_UNDEF,                      /*!< @brief Catchup Criteria Undefined. */
    GSA_CRITERIA_CATCHUP_TYPE_NON_CATCHUP,                /*!< @brief Catchup Criteria non Catchup. */
    GSA_CRITERIA_CATCHUP_TYPE_ONLY_CATCHUP,               /*!< @brief Catchup Criteria only Catchup. */
    GSA_CRITERIA_CATCHUP_TYPE_ALL,                        /*!< @brief Catchup Criteria all content. */
    GSA_CRITERIA_CATCHUP_TYPE_LAST_VALUE                  /*!< @brief Catchup Criteria Last Value. */
} GSA_CRITERIA_CATCHUP_TYPE_VALUE;

/*! @} */


/** @defgroup GSA_RESULT_ATTRIB Result Attributes */
/*! @{ */

/** @brief The result element property flags for the various sources handled by GSA. */
typedef uint32_t GSA_RESULT_ATTRIB;

#define GSA_RESULT_ATTRIB_OPPV                 (0x1U)      /*!< @brief Flag to indicate result is an Order-ahead Pay-Per-View event or asset. */
#define GSA_RESULT_ATTRIB_IPPV                 (0x2U)      /*!< @brief Flag to indicate result is an Impluse Pay-Per-View event or asset. */
#define GSA_RESULT_ATTRIB_SERIES               (0x4U)      /*!< @brief Flag to indicate result is a series event or asset. */
#define GSA_RESULT_ATTRIB_SD                   (0x8U)      /*!< @brief Flag to indicate result is Standard Definition event or asset. */
#define GSA_RESULT_ATTRIB_HD                   (0x10U)     /*!< @brief Flag to indicate result is High Definition event or asset. */
#define GSA_RESULT_ATTRIB_3D                   (0x20U)     /*!< @brief Flag to indicate result is 3D event or asset. */
#define GSA_RESULT_ATTRIB_PUSH                 (0x40U)     /*!< @brief Flag to indicate result is a XPUSH event. */
#define GSA_RESULT_ATTRIB_USER_RECORED         (0x80U)     /*!< @brief Flag to indicate result is an user recorded event. */
#define GSA_RESULT_ATTRIB_PDL                  (0x100U)    /*!< @brief Flag to indicate result is a Progressive-Download asset. */
#define GSA_RESULT_ATTRIB_CLEAR                (0x200U)    /*!< @brief Flag to indicate result is a Clear asset. */
#define GSA_RESULT_ATTRIB_SUBSCRIPTION         (0x400U)    /*!< @brief Flag to indicate result is a Subscriptrion asset. */
#define GSA_RESULT_ATTRIB_SINGLE_ASSET         (0x800U)    /*!< @brief Flag to indicate result is a Single asset. */
#define GSA_RESULT_ATTRIB_COLLAPSED_ASSET      (0x1000U)   /*!< @brief Flag to indicate result is a Collapsed asset. */
#define GSA_RESULT_ATTRIB_COLLECTION_ASSET     (0x2000U)   /*!< @brief Flag to indicate result is a Collection asset. */
#define GSA_RESULT_ATTRIB_GROUP_ASSET          (0x4000U)   /*!< @brief Flag to indicate result is a Group asset. */
#define GSA_RESULT_ATTRIB_SINGLE_OFFER         (0x8000U)   /*!< @brief Flag to indicate result is an asset with a single offer. */
#define GSA_RESULT_ATTRIB_PREMIUM_CONTENT      (0x10000U)  /*!< @brief Flag to indicate result is a Premium Content asset. */
#define GSA_RESULT_ATTRIB_LONG_TAIL            (0x20000U)  /*!< @brief Flag to indicate result is a Long tail asset */
#define GSA_RESULT_ATTRIB_IS_ADULT             (0x40000U)  /*!< @brief Flag to indicate result is a adult asset. */
#define GSA_RESULT_ATTRIB_IS_DOLBY             (0x80000U)  /*!< @brief Flag to indicate result is a DOlby asset. */
#define GSA_RESULT_ATTRIB_IS_CATCHUP           (0x100000U) /*!< @brief Flag to indicate that the result is a CATCHUP asset. */
#define GSA_RESULT_ATTRIB_IS_CATCHUP_AVAILABLE (0x200000U) /*!< @brief Flag to indicate that Catchup is available */
#define GSA_RESULT_ATTRIB_IS_RESTART           (0x400000U) /*!< @brief Flag to indicate that event is restartable */
#define GSA_RESULT_ATTRIB_UHD_4K               (0x800000U) /*!< @brief Flag to indicate result is UHD 4K event or asset. */
#define GSA_RESULT_ATTRIB_UHD_HDR10            (0x1000000U) /*!< @brief Flag to indicate result is UHD HDR10 event or asset. */
#define GSA_RESULT_ATTRIB_UHD_HDR10_PLUS       (0x2000000U) /*!< @brief Flag to indicate result is UHD HDR10+ event or asset. */
#define GSA_RESULT_ATTRIB_UHD_HLG              (0x4000000U) /*!< @brief Flag to indicate result is UHD HLG event or asset. */

/*! @} */


/** @defgroup GSA_SEARCH_STRING_FIELDS Search String Fields */
/*! @{ */

typedef uint32_t GSA_SEARCH_STRING_FIELDS;

#define GSA_SEARCH_STRING_FIELD_RESULT_NAME    (0x1)        /*!< @brief Flag to search for the entered search/autocomplete string
                                                                 in Result name field. */
#define GSA_SEARCH_STRING_FIELD_SYNOPSIS       (0x2)        /*!< @brief Flag to search for theentered search string in
                                                                 Result Synopsis field. */
#define GSA_SEARCH_STRING_FIELD_KEYWORD        (0x4)        /*!< @brief Flag to search for the entered search/autocomplete string
                                                                 in Keyword field. */
#define GSA_SEARCH_STRING_FIELD_CREDIT         (0x8)        /*!< @brief Flag to search for the entered search/autocomplete string
                                                                 in Credit field. */
#define GSA_SEARCH_STRING_FIELD_ALL            (0xFFFFFFFF) /*!< @brief Flag to search for the entered search/autocomplete string
                                                                 in All fields. */

/*! @} */


/** @defgroup GSA_SEARCH_DLNA_ITEM Search Item Types */

/*! @{ */
#define GSA_SEARCH_DLNA_ITEM_INVALID                    (0x00U)        /*!< @brief Invalid search item. */
#define GSA_SEARCH_DLNA_ITEM_IMAGE_ITEM                 (0x01U)        /*!< @brief Search Image item. */
#define GSA_SEARCH_DLNA_ITEM_AUDIO_ITEM                 (0x02U)        /*!< @brief Search Audio item*/
#define GSA_SEARCH_DLNA_ITEM_VIDEO_ITEM                 (0x04U)        /*!< @brief Search video item*/
#define GSA_SEARCH_DLNA_ITEM_IMAGE_PHOTO_ITEM           (0x08U)        /*!< @brief Search Image Photo item*/
#define GSA_SEARCH_DLNA_ITEM_AUDIO_MUSIC_TRACK_ITEM     (0x10U)        /*!< @brief Search Audio Music Track item. */
#define GSA_SEARCH_DLNA_ITEM_AUDIO_MUSIC_BROADCAST_ITEM (0x20U)        /*!< @brief Search Audio Music Broadcast  item.*/
#define GSA_SEARCH_DLNA_ITEM_AUDIO_BOOK_ITEM            (0x40U)        /*!< @brief Search AudioBook item.*/
#define GSA_SEARCH_DLNA_ITEM_VIDEO_BROADCAST_ITEM       (0x80U)        /*!< @brief Search Video Broadcast item.*/
#define GSA_SEARCH_DLNA_ITEM_VIDEO_MUSICCLIP_ITEM       (0x100U)       /*!< @brief Search Video Music Clip item.*/
#define GSA_SEARCH_DLNA_ITEM_ALL                        (0xFFFFFFFFU)  /*!< @brief All dlna items*/
/*! @} */

/** @defgroup GSA_ParameterBag ParameterBag */
/*! @{ */

/*! @defgroup GSA_ParameterBag_Operations ParameterBag Operations */
/*! @{ */

/** @brief Enumeration listing the parambag types. */
typedef enum GSA_PARAMBAG_TYPE_
{
    GSA_PARAMBAG_TYPE_UNDEF,                 /*!< @brief Undefined parambag type. */
    GSA_PARAMBAG_TYPE_REQUEST,               /*!< @brief Request parambag type. */
    GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD,      /*!< @brief Response parambag type. */
    GSA_PARAMBAG_TYPE_LAST_VALUE             /*!< @brief Last value of parambag type. */
}GSA_PARAMBAG_TYPE;

/** @brief Enumeration listing the validity states of Parameter Bag Parameter. */
typedef enum GSA_PARAMETER_VALIDITY_
{
    GSA_PARAMETER_VALIDITY_UNDEF,      /*!< @brief Parameter Validity undefined. */
    GSA_PARAMETER_INVALID,             /*!< @brief Parameter Invalid. */
    GSA_PARAMETER_VALID,               /*!< @brief Parameter Valid. */
    GSA_PARAMETER_VALIDITY_LAST_VALUE  /*!< @brief Parameter Validity last value. */
}GSA_PARAMETER_VALIDITY;

/** @brief Enumeration listing the possible operations on parameters.This is not implemented */
typedef enum GSA_PARAMETER_OPERATOR_
{
    GSA_PARAMETER_OPERATOR_UNDEF,                      /*!< @brief Undefined Parameter Operator. */
    GSA_PARAMETER_OPERATOR_NONE,                       /*!< @brief No operator. */
    GSA_PARAMETER_OPERATOR_EQUALS_TO,                  /*!< @brief Equals To Operator. */
    GSA_PARAMETER_OPERATOR_GREATER_THAN,               /*!< @brief Greater Than operator. */
    GSA_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUALS_TO,  /*!< @brief Greater Than OR Equals To operator. */
    GSA_PARAMETER_OPERATOR_LESS_THAN,                  /*!< @brief Lesser Than operator. */
    GSA_PARAMETER_OPERATOR_LESS_THAN_OR_EQUALS_TO,     /*!< @brief Lesser Than OR Equals To operator. */
    GSA_PARAMETER_OPERATOR_LAST_VALUE                  /*!< @brief Last value of Parameter Operator type. */
}GSA_PARAMETER_OPERATOR;

/** @brief Structure used to fetch the type and applicable source from a parameter bag. */
typedef struct GSA_PARAM_TYPE_AND_SOURCE_
{
    GSA_PARAM_TYPE           type;            /*!< @brief Parameter Type. */
    GSA_SEARCH_SOURCE_MASK   source_mask;     /*!< @brief Mask representing various sources that have
                                                 the parameter set. */
    GSA_PARAMETER_OPERATOR   operator;        /*!< @brief Mask representing various operations which we can
                                                 perform. */
}GSA_PARAM_TYPE_AND_SOURCE;

/** @brief Parameter bag for setting and getting parameters to and from GSA */
typedef struct GSA_PARAMETER_BAG_PARAMETER_
{
    GSA_PARAM_TYPE           type;                 /*!< @brief The Parameter Type to set. */
    GSA_SEARCH_SOURCE_MASK   sources;              /*!< @brief The Search Sources that are set for this Parameter. */
    uint32_t                 reserved_sourcemask;  /*!< @brief Reserved field. Could be used to set more source bits. */
    GSA_PARAMETER_OPERATOR   operator;             /*!< @brief Operation that has to be used. */
    GSA_PARAMETER_VALIDITY   validity;             /*!< @brief Parameter validity. This is used to signal the client whether the Parameter
                                                        is valid or not after #GSA_PARAMMGR_API_ParameterBagGetParameter API call. */

    /** @brief Parameter data that is used to set or retrieve Integer, String or Aggregate data to or from GSA. */
    union
    {
        uint32_t             int_value;      /*!< @brief Interger Data. */
        int32_t              sign_int_value; /*!< @brief Signed Interger Data. */
        GSA_STRING_DATA      string_data;    /*!< @brief String Data. */
        GSA_AGGREGATE_DATA   aggr_data;      /*!< @brief Aggregate Data. */
    }data;                                   /*!< @brief Data to set. */
}GSA_PARAMETER_BAG_PARAMETER;

/*! @} */
/*! @} */

/** @defgroup GSA_Operations GSA Operations*/
/*! @{ */

/*! @defgroup GSA_SEARCH_SOURCE GSA Search Sources */

/*! @{ */
#define GSA_SEARCH_SOURCE_INVALID                   (0x00U)       /*!< @brief Invalid search source. */
#define GSA_SEARCH_SOURCE_SI                        (0x01U)       /*!< @brief Broadcast event. */
#define GSA_SEARCH_SOURCE_DVR                       (0x02U)       /*!< @brief Recorded event. */
#define GSA_SEARCH_SOURCE_VOD                       (0x04U)       /*!< @brief Video-on-demand Asset. */
#define GSA_SEARCH_SOURCE_PDL                       (0x08U)       /*!< @brief Progressive-download Asset. */
#define GSA_SEARCH_SOURCE_RESTART_TV                (0x10U)       /*!< @brief Restart TV Asset. */
#define GSA_SEARCH_SOURCE_CATCHUP_TV                (0x20U)       /*!< @brief Catch TV Asset. */
#define GSA_SEARCH_SOURCE_DLNA                      (0x40U)       /*!< @brief DLNA Asset. */
#define GSA_SEARCH_SOURCE_VOD_LIBRARY               (0x80U)       /*!< @brief VOD library*/
#define GSA_SEARCH_SOURCE_GROUP                     (0x100U)      /*!< @brief Group content */
#define GSA_SEARCH_SOURCE_PURCHASE_HISTORY          (0x200U)      /*!< @brief purchase history content */
#define GSA_SEARCH_SOURCE_ALL                       (0xFFFFFFFFU) /*!< @brief All search sources supported by GSA. */
/*! @} */

/*! @defgroup GSA_SEARCH_TARGET GSA Search Target */

/*! @{ */
#define GSA_SEARCH_TARGET_INVALID           (0x00U)       /*!< @brief Invalid search target. */
#define GSA_SEARCH_TARGET_LOCAL             (0x01U)       /*!< @brief local (Ex : local DVR db, local SI db) */
#define GSA_SEARCH_TARGET_HOME_NETWORK      (0x02U)       /*!< @brief home network (Ex: HN DLNA server) */
#define GSA_SEARCH_TARGET_REMOTE_SERVER     (0x04U)       /*!< @brief server (Ex: CMDC server, HEP server & etc) */
#define GSA_SEARCH_TARGET_ALL               (0xFFFFFFFFU) /*!< @brief All search target supported */

/*! @} */

/*! @} */

/** @cond SHOW_DEPRECATED */
/**
 * @deprecated These constants are deprecated
 */

/*! @addtogroup search_criteria_flags */
/*! @{ */
#define GSA_SEARCH_CRITERIA_FLAG_SD_EVENT                     (0x1U)      /*!< @brief Flag to filter Standard Definition events or assets. */
#define GSA_SEARCH_CRITERIA_FLAG_HD_EVENT                     (0x2U)      /*!< @brief Flag to filter High Definition events or assets. */
#define GSA_SEARCH_CRITERIA_FLAG_3D_EVENT                     (0x4U)      /*!< @brief Flag to filter 3D events or assets. */
#define GSA_SEARCH_CRITERIA_FLAG_IPPV                         (0x8U)      /*!< @brief Flag to filter Impulse Pay-Per-View events or assets. */
#define GSA_SEARCH_CRITERIA_FLAG_OPPV                         (0x10U)     /*!< @brief Flag to filter Order ahead Pay-Per-View events or assets. */
#define GSA_SEARCH_CRITERIA_FLAG_CLEAR                        (0x20U)     /*!< @brief Flag to filter clear events or assets. */
#define GSA_SEARCH_CRITERIA_FLAG_SCRAMBLED                    (0x40U)     /*!< @brief Flag to filter crambled events or assets. */
#define GSA_SEARCH_CRITERIA_FLAG_SUBSCRIPTION                 (0x80U)     /*!< @brief Flag to filter subscription based assets */
#define GSA_SEARCH_CRITERIA_FLAG_PUSH                         (0x100U)    /*!< @brief Flag to filter XPUSH events. */
#define GSA_SEARCH_CRITERIA_FLAG_PDL                          (0x200U)    /*!< @brief Flag to filter Progressive-Download assets */
#define GSA_SEARCH_CRITERIA_FLAG_RECORDED                     (0x400U)    /*!< @brief Flag to filter user recordef events */
#define GSA_SEARCH_CRITERIA_FLAG_SERIES_EVENT                 (0x800U)    /*!< @brief Flag to filter series events or assets */
#define GSA_SEARCH_CRITERIA_FLAG_SUBTITLED_EVENT              (0x1000U)   /*!< @brief Flag to filter subtitled events or assets */
#define GSA_SEARCH_CRITERIA_FLAG_CLOSE_CAPTIONED_EVENT        (0x2000U)   /*!< @brief Flag to filter Close captioned events. */
#define GSA_SEARCH_CRITERIA_FLAG_METADATA_ASSETS_ONLY         (0x4000U)   /*!< @brief Flag to search for Assets with */
#define GSA_SEARCH_CRITERIA_FLAG_WATCHED                      (0x8000U)   /*!< @brief Flag to filter  the watched  events */
#define GSA_SEARCH_CRITERIA_FLAG_ADULT                        (0x10000U)  /*!< @brief Flag to indicate Parental rating */
#define GSA_SEARCH_CRITERIA_FLAG_ONE_OFF_CONTENT              (0x20000U)  /*!< @brief Flag to indicate one off content*/
#define GSA_SEARCH_CRITERIA_FLAG_AUDIO_FORMAT_STEREO          (0x40000U)  /*!< @brief Flag to filter content with stereo audio format. */
#define GSA_SEARCH_CRITERIA_FLAG_AUDIO_FORMAT_MULTI_CHANNEL   (0x80000U)  /*!< @brief Flag to filter content with multi-channel audio format. */
#define GSA_SEARCH_CRITERIA_FLAG_PAID_CONTENT                 (0x100000U) /*!< @brief Flag to filter content that are paid. */
#define GSA_SEARCH_CRITERIA_FLAG_CATCHUP_TV_CONTENT           (0x200000U) /*!< @brief Flag to filter catch-up TVcontent. */
#define GSA_SEARCH_CRITERIA_FLAG_HEP_PURCHASE                 (0x400000U) /*!< @brief Flag to filter HEP purchase content. */
#define GSA_SEARCH_CRITERIA_FLAG_RESTART_TV_CONTENT           (0x800000U)  /*!< @brief Flag to filter restart-up TV content. */
#define GSA_SEARCH_CRITERIA_FLAG_CATCHUP_AVAILABLE_TV_CONTENT (0x1000000U) /*!< @brief Flag to filter catch-up available TV content. */
#define GSA_SEARCH_CRITERIA_FLAG_UHD_4K_EVENT                 (0x2000000U) /*!< @brief Flag to filter 4k UHD events or assets. */
#define GSA_SEARCH_CRITERIA_FLAG_NON_CATCHUP_TV_CONTENT       (0x4000000U) /*!< @brief Flag to filter non catch-up TVcontent. */
#define GSA_SEARCH_CRITERIA_FLAG_NON_RESTART_TV_CONTENT       (0x8000000U) /*!< @brief Flag to filter non restart-up TV content. */
#define GSA_SEARCH_CRITERIA_FLAG_UHD_HDR10_EVENT              (0x10000000U) /*!< @brief Flag to filter UHD HDR10 events or assets. */
#define GSA_SEARCH_CRITERIA_FLAG_UHD_HDR10_PLUS_EVENT         (0x20000000U) /*!< @brief Flag to filter UHD HDR10+ events or assets. */
#define GSA_SEARCH_CRITERIA_FLAG_UHD_HLG_EVENT                (0x40000000U) /*!< @brief Flag to filter UHD HLG events or assets. */

/*! @} */
/** @endcond */

/** @defgroup GSA_Autocomplete Autocomplete */

/*! @{ */
/** @defgroup GSA_Autocomplete_configuration Autocomplete Configurations */

/*! @{ */

/** @brief Enumeration listing the autocomplete search types. */
typedef enum GSA_AUTOCOMPLTE_SEARCH_TYPE_
{
    GSA_AUTOCOMPLTE_SEARCH_TYPE_UNDEF,         /*!< @brief Undefined Autocomplete type. */
    GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK,         /*!< @brief Autocomplete type quick. */
    GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE,      /*!< @brief Autocomplete type complete. */
    GSA_AUTOCOMPLTE_SEARCH_TYPE_LAST_VALUE     /*!< @brief Last value of Autocomplete type. */
}GSA_AUTOCOMPLTE_SEARCH_TYPE;

/** @brief Enumeration listing the autocomplete types. */
typedef enum GSA_AUTOCOMPLETE_TYPE_
{
    GSA_AUTOCOMPLETE_TYPE_UNDEF,				/*!< @brief Undefined Autocomplete type. */
    GSA_AUTOCOMPLETE_TYPE_NORMAL,				/*!< @brief Autocomplete Normal */
    GSA_AUTOCOMPLETE_TYPE_INCREMENTAL,			/*!< @brief Autocomplete incremental */
    GSA_AUTOCOMPLETE_TYPE_MULTIWORD,			/*!< @brief Autocomplete multiword. This has been added for multiword keyword suggestion as part of WP2439.*/
    GSA_AUTOCOMPLETE_TYPE_LABELED_SUGGESTION,	/*!< @brief Autocomplete labeled suggestion.*/
    GSA_AUTOCOMPLETE_TYPE_LAST_VALUE			/*!< @brief Last value of Autocomplete type. */
}GSA_AUTOCOMPLETE_TYPE;

/** @brief Structure used to set Autocomplete operation settings. */
typedef struct GSA_AUTOCOMPLETE_CONFIGURATIONS_
{
    GSA_SORT_CRITERIA_LIST sort_criteria;      /*!< @brief Structure used to set one or more sort criteria. As sorting involves result
                                                    collation, the time_out_limit field can be used to limit the time delay in returning results.
                                                    (Autocomplete results sorting is currently not a requirement for Evolution.) */
    GSA_NEXT_CHAR_SUPPORT next_char_support;   /*!< @brief Field to specify whether 'Next Character' feature is required. This feature
                                                    enables the client to get a list of characters as part of the Autocomplete results
                                                    that in subsequent progressive Autocomplete operation will return atleast one valid result.
                                                    (This feature is currently not a requirement for Evolution.) */
    GSA_DISPLAY_AVAILABLE_KEYWORDS available_keywords_display ; /*!< @brief Field to specify whether or not to display available keywords.
                                                                     This feature is currently not a requirement for Evolution. */
    uint32_t time_out_limit;                   /*!< @brief Field to set the maximum time to be taken for performing autocomplete operation.
                                                    If the field is set to zero, it indicates that there is no time limit to peform the
                                                    Autocomplete operation*/
    uint32_t max_results;                      /*!< @brief Maximum results expected from the operation. */
    GSA_SEARCH_LANGUAGE      search_lang;      /*!< @brief Search Language set for the session.
                                                    But currently instead of search_lang client use lang_handle*/
    GSA_SEARCH_CHAR_ENCODING char_encoding;    /*!< @brief Character Encoding to be used while encoding strings. */
    GSA_STRING_TYPE string_type;               /*!< @brief String type used to set string parameters - Normal string or System string */
    GSA_AUTOCOMPLTE_SEARCH_TYPE search_type;   /*!< @brief Field to set whether the operation needs to involve sorting of results or not.	*/
    GSA_SEARCH_STRING_FIELDS string_fields;    /*!< @brief String fields where the entered autocomplete string needs to be searched. */
    GSA_SYSTEMLANG_ISO639_HANDLE lang_handle;  /*!< @brief Language Set for the autocomplete session.*/
    GSA_AUTOCOMPLETE_TYPE autocomplete_type;   /*!< @brief Other than INCREMENTAL cases, autocomplete type will be consider as NORMAL(by default)*/
}GSA_AUTOCOMPLETE_CONFIGURATIONS;

/*! @brief Structure used for setting and getting device related information to and from GSA */
typedef struct GSA_DEVICE_INFO_
{
    GSA_STRING_DATA device_id;
}GSA_DEVICE_INFO;

/*! @brief Structure used for addressing a device in GSA */
typedef struct GSA_DEVICE_ADDR_
{
    GSA_DEVICE_ADDRESS_TYPE type;    /*!< @brief The Addressing Type to set. */

    /*! @brief Addressing data that is used identify a device uniquely */
    union
    {
        GSA_DEVICE_INFO device_info;      /*!< @brief identifies the device using device related info */
        GSA_STRING_DATA household_info;   /*!< @brief identifies the device using domain info (house hold) */
    }data;                                /*!< @brief Data to set. */
}GSA_DEVICE_ADDR;
/*! @} */


/** @defgroup GSA_AUTOCOMPLETE_RESULT_ELEMENT_ Autocomplete Result Element */

/*! @{ */

/** @brief The auto complete result element structure. */
typedef struct GSA_AUTOCOMPLETE_RESULT_ELEMENT_
{
    /* Language */
    GSA_RESULT_STRING		result_name;           /*!< @brief Autocomplete String */
    GSA_RESULT_ATTRIB		result_attributes;     /*!< @brief Special Attributes defined as GSA_RESULT_ATTRIB_ */
    GSA_SEARCH_SOURCE		result_source;         /*!< @brief Result source */
    uint32_t				nb_results;            /*!< @brief Number of search results available for the Autocomplete String */
    uint8_t					*reserved_elem;        /*!< @brief Reserved for future use */
    uint32_t				reserved_elem_len;     /*!< @brief Reserved for future use */
    GSA_SEARCH_FILED_TYPE 	search_field_type;	   /*!< @brief Result field (applicable for Labelled suggestion)*/
    uint32_t				reserved2;             /*!< @brief Reserved for future use */
}GSA_AUTOCOMPLETE_RESULT_ELEMENT;

/*! @} */


/*! @} */


/** @defgroup GSA_Query Query*/
/*! @{ */

/** @defgroup GSA_Query_Result_Element Query Result Element*/
/*! @{ */

/** @brief GSA_RESULT_PARAM_VALUE structure. */
typedef struct GSA_RESULT_PARAM_VALUE_
{
    GSA_PARAM_TYPE    param;                /*!< @brief The parameter type. */
    GSA_SEARCH_SOURCE source_mask;          /*!< @brief The source mask of the plug-in. */
    uint32_t	      sort_key; 			/*!< @brief The sort key for sorting the aggregate data like channel locator*/
    uint32_t          nb_results;           /*!< @brief The number of search results available for this parameter value */

    union
    {
        uint32_t            int_value;      /*!< @brief Interger Data. */
        int32_t             sign_int_value; /*!< @brief Signed Interger Data. */
        GSA_RESULT_STRING   string_data;    /*!< @brief String Data. */
        GSA_AGGREGATE_DATA  aggr_data;      /*!< @this is can be used for agregate data like channel locator. */
    }data;
}GSA_RESULT_PARAM_VALUE;
/* @} */

/*! @} */

/** @defgroup GSA_Search Search*/

/*! @{ */
/** @defgroup GSA_Search_Configuration Search Configuration */

/*! @{ */

/** @brief Structure used to specify search string information. */
typedef struct GSA_SEARCH_STRING_INFO_
{
    GSA_STRING_DATA           search_string;    /*!< @brief User entered Search string. */
    GSA_SEARCH_STRING_FIELDS  string_fields;    /*!< @brief String fields where the entered search string needs to be searched. */
}GSA_SEARCH_STRING_INFO;

/** @brief Structure used to specify source order. */
typedef struct GSA_SOURCE_ORDERING_PRIORITY_
{
    GSA_SEARCH_SOURCE  source[GSA_MAX_SEARCH_SOURCES];   /*!< @brief Array of sources. */
    uint32_t           num_sources;                      /*!< @brief Number of valid sources in the array. */
}GSA_SOURCE_ORDERING_PRIORITY;

/** @brief Structure used to set Search operation settings. */
typedef struct GSA_SEARCH_CONFIGURATIONS_
{
    GSA_SORT_CRITERIA_LIST        sort_criteria;         /*!< @brief Structure used to set one or more sort criteria for a search operation. */
    GSA_SOURCE_ORDERING_PRIORITY  source_list;           /*!< @brief Source ordering that is required in result list. This field is valid only if
                                                              one of the sort field is #GSA_RESULT_SORT_FIELD_RESULT_SOURCE.  */
    uint32_t                      max_results_req;       /*!< @brief Maximum results required from the search operation. */
    uint32_t                      partial_threshold;     /*!< @brief Parameter to set a result count threshold that will determine the periodicity
                                                              of search notifications. For a non-zero value set, GSA would send notifications
                                                              to client, whenever the current result count becomes a multiple of it. */
    uint32_t                      time_out_limit;        /*!< @brief Maximum time to search. Zero means no limit. */
    GSA_SEARCH_LANGUAGE           search_lang;           /*!< @brief Search Language Set for the session. The search string and search results
                                                              are expected to be in this language. */
    GSA_SEARCH_CHAR_ENCODING      char_encoding;         /*!< @brief Character Encoding to be used while encoding strings. */
    GSA_STRING_TYPE               string_type;           /*!< @brief String type that is used to set string based parameters of GSA. */
    GSA_SEARCH_STRING_INFO        search_string_info;    /*!< @brief Search string info consists of search string and string fields
                                                              on which, the search string has to be searched.*/
	bool                          is_collapse_disabled;  /*!< @brief Boolean specifying whether or not to disable collapsing lists feature */
    GSA_SYSTEMLANG_ISO639_HANDLE  lang_handle;           /*!< @brief Search Language Set for the session.*/
    GSA_SEARCH_TYPE               search_type;           /*!< @brief Search type setting (Recommendation or Normal). If the parameter is not
                                                              equal to recommendation, it will be considered as Normal search */
    uint32_t  results_window_size;                       /*!< @brief Used to indicate to the plugins an appropriate window size will be set by the Client*/
}GSA_SEARCH_CONFIGURATIONS;

/*! @} */

/** @defgroup GSA_Search_Result_Element Search Result Element */

/*! @{ */

/** @brief Enumeration listing for defferent types of results from DLNA*/
typedef enum GSA_RESULT_DLNA_ASSET_TYPE_
{
    GSA_RESULT_DLNA_ASSET_TYPE_UNDEF,              /*!< @brief Undefined DLNA Asset Type. */
    GSA_RESULT_DLNA_ASSET_TYPE_AUDIO,              /*!< @brief Audio Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_IMAGE,              /*!< @brief Image Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_VIDEO,              /*!< @brief Video Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ALBUM,        /*!< @brief Audio Album Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ARTIST,       /*!< @brief Audio Artist DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_GENRE,        /*!< @brief Audio Genre DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_EXT,          /*!< @brief Audio Type DLNA Asset Extended. */
    GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_TRACK,        /*!< @brief Music Track Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BROADCAST,    /*!< @brief Audio Broadcast Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BOOK,         /*!< @brief Audio Book Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_IMAGE_EXT,          /*!< @brief Image Type DLNA Asset Extended. */
    GSA_RESULT_DLNA_ASSET_TYPE_PHOTO,              /*!< @brief Image Type Photo. */
    GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_EXT,          /*!< @brief Video Type DLNA Asset Extended. */
    GSA_RESULT_DLNA_ASSET_TYPE_MOVIE,              /*!< @brief Movie Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_BROADCAST,    /*!< @brief Video Broadcast Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_VIDEO_CLIP,   /*!< @brief Music Video Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_PLAYLIST_ITEM,      /*!< @brief Playlist Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_TEXT_ITEM,          /*!< @brief Text Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_CONTAINER,          /*!< @brief Container Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_PERSON,             /*!< @brief Person Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ARTIST,       /*!< @brief Music Artist Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_PLAYLIST_CONTAINER, /*!< @brief Playlist Container Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_ALBUM,              /*!< @brief Album Container Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_PHOTO_ALBUM,        /*!< @brief Photo Album Container Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ALBUM,        /*!< @brief Music Album Container Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_GENRE,              /*!< @brief Genre Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_GENRE,        /*!< @brief Music Genre Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_MOVIE_GENRE,        /*!< @brief Movie Genre Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_SYSTEM,     /*!< @brief Storage System Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_VOLUME,     /*!< @brief Storage Volume Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_FOLDER,     /*!< @brief Storage Folder Container Type DLNA Asset. */
    GSA_RESULT_DLNA_ASSET_TYPE_LAST_VALUE          /*!< @brief Last Value of DLNA Asset Type. */
}GSA_RESULT_DLNA_ASSET_TYPE;

/** @brief The result element structure for broadcast events. */
typedef struct GSA_RESULT_ELEMENT_SI_EVENT_
{
    GSA_RESULT_STRING result_name;                      /*!< @brief Event Name */
    GSA_RESULT_STRING sort_name;                        /*!< @brief sort Name */
    GSA_LOCATOR locator;                                /*!< @brief Locator to this event */
    uint32_t start_time;                                /*!< @brief Start Time of Broadcast in UTC format */
    GSA_RESULT_ATTRIB event_flag;                       /*!< @brief Special Flags defined as GSA_RESULT_ATTRIB_ */
    uint32_t duration;                                  /*!< @brief Duration in UTC format */
    uint32_t price;                                     /*!< @brief price of the event */
    uint32_t series_id;                                 /*!< @brief Series ID if the result is part of a series */
    uint8_t  epg_info_bits;                             /*!< @brief EPG info bits */
    uint8_t genre;                                      /*!< @brief DVB defined genre */
    uint8_t sub_genre;                                  /*!< @brief DVB defined sub genre */
    uint8_t content;                                    /*!< @brief Content bits */
    uint8_t parental_rating;                            /*!< @brief DVB defined parental rating */
    uint16_t star_rating;                               /*!< @brief Ranking of the event*/
    uint32_t year_of_release;                           /*!< @brief Year of release of event*/
    uint32_t season_num;                                /*!< @brief Season number of the content*/
    uint32_t episode_num;                               /*!< @brief Episode number of the content */
    uint32_t date;                                      /*!< @@brief Date */
    GSA_SYSTEM_STRING thumbnail_url;                    /*!< @brief thumbnail URL information*/
    GSA_RESULT_EXT_FIELD_PARAMETER_BAG extended_info;   /*!< @brief Any extented information not supported above could be passed using param bag */
}GSA_RESULT_ELEMENT_SI_EVENT;

/** @brief The result element structure for recorded content. */
typedef struct GSA_RESULT_ELEMENT_DVR_EVENT_
{
    GSA_RESULT_STRING result_name;                      /*!< @brief Event Name */
    GSA_RESULT_STRING sort_name;                        /*!< @brief sort Name */
    GSA_LOCATOR locator ;                               /*!< @brief locator for this asset */
    uint32_t recorded_time;                             /*!< @brief Date and Time of event recorded */
    GSA_RESULT_ATTRIB dvr_flag;                         /*!< @brief Special Flags defined as GSA_RESULT_ATTRIB_ */
    uint32_t series_id;                                 /*!< @brief Series ID if the result is part of a series */
    uint32_t duration;                                  /*!< @brief Duration in UTC format */
    uint32_t price;                                     /*!< @brief Price of the asset */
    uint8_t  epg_info_bits;                             /*!< @brief EPG info bits */
    uint8_t genre;                                      /*!< @brief Broadcaster defined genre */
    uint8_t sub_genre;                                  /*!< @brief Broadcaster defined sub genre */
    uint8_t content;                                    /*!< @brief Content bits */
    uint8_t parental_rating;                            /*!< @brief Broadcaster defined parental rating */
    uint16_t star_rating;                               /*!< @brief Ranking of the event */
    uint32_t year_of_release;                           /*!< @brief Year of release of event */
    uint32_t season_num;                                /*!< @brief Season number of the content*/
    uint32_t episode_num;                               /*!< @brief Episode number of the content */
    uint32_t date;                                      /*!< @brief Date */
    GSA_SYSTEM_STRING thumbnail_url;                    /*!< @brief thumbnail URL information*/
    GSA_BOOKING_STATE recording_state;                  /*!< @brief state of currnet booked  recording */
    uint32_t num_audio_streams;                         /*!< @brief Number of audio streams */
    uint32_t actual_duration;                           /*!< @brief Actual duration in UTC format*/
    GSA_DVR_RECORD_STATUS record_status;                /*!< @brief record status of event */
    GSA_DVR_CONTENT_STATUS content_status;              /*!< @brief content status of the event*/
    bool is_failed;                                     /*!< @This will tell whether the recording failed or not */
    GSA_LOCATOR channel_locator ;                       /*!< @brief Channel locator for this asset */
    GSA_RESULT_EXT_FIELD_PARAMETER_BAG extended_info;   /*!< @brief Any extented information not supported above could be passed using param bag */
}GSA_RESULT_ELEMENT_DVR_EVENT;


/** @brief The result element structure for On demand asset. */
typedef struct GSA_RESULT_ELEMENT_ON_DEMAND_ASSET_
{
    GSA_RESULT_STRING result_name;                      /*!< @brief Result Name */
    GSA_RESULT_STRING sort_name;                        /*!< @brief sort Name */
    GSA_RESULT_ATTRIB asset_flags;                      /*!< @brief Special Flags defined as GSA_RESULT_ATTRIB_ */
    GSA_LOCATOR locator;                                /*!< @brief locator for this asset */
    uint32_t catalogue_id;                              /*!< @brief Catalogue to which Asset belongs */
    uint32_t group_id;                                  /*!< @brief Group to which Asset belongs */
    uint32_t start_time;                                /*!< @brief Start time in UTC format */
    uint32_t end_time;                                  /*!< @brief End time in UTC format */
    uint32_t duration;                                  /*!< @brief Duration in UTC format */
    uint16_t price;                                     /*!< @brief Cost of purchasing/viewing the asset */
    uint16_t star_rating;                               /*!< @brief Star rating of the asset */
    uint16_t rank;                                      /*!< @brief Rank of the asset defined by Broadcaster */
    uint8_t epg_info_bits[GSA_MAX_EPG_INFO_BITS];       /*!< @brief EPG info bits */
    uint8_t genre;                                      /*!< @brief Broadcaster defined genre */
    uint8_t sub_genre;                                  /*!< @brief Broadcaster defined sub genre */
    uint8_t content;                                    /*!< @brief Content bits */
    uint8_t parental_rating;                            /*!< @brief Broadcaster defined parental rating */
    uint32_t year_of_release;                           /*!< @brief Year of release of event*/
    uint8_t group_type;                                 /*!< @brief Group type of the asset */
    uint8_t epg_info_bits_length;                       /*!< @brief Number of valid bytes in epg_info_bits */
	uint32_t added_time;                                /*!< @brief Date and Time of event added */
    uint32_t season_num;                                /*!< @brief Season number of the content*/
    uint32_t episode_num;                               /*!< @brief Episode number of the content */
    uint32_t date;                                      /*!< @brief Date */
    GSA_SYSTEM_STRING thumbnail_url;                    /*!< @brief thumbnail URL information*/
    GSA_SYSTEM_STRING cmdc_content_locator;             /*!< @brief result locator */
    GSA_RESULT_EXT_FIELD_PARAMETER_BAG extended_info;   /*!< @brief Any extented information not supported above
                                                             could be passed using param bag */
}GSA_RESULT_ELEMENT_ON_DEMAND_ASSET;

/** @brief The result element structure for VOD LIBRARY asset. */
typedef struct GSA_RESULT_ELEMENT_VOD_LIBRARY_ASSET_
{
    GSA_RESULT_STRING result_name;                 /*!< @brief Event Name */
    GSA_RESULT_STRING sort_name;                   /*!< @brief sort Name */
    GSA_RESULT_STRING uri_name;                    /*!< @brief URI Name */
    GSA_RESULT_ATTRIB asset_flags;                 /*!< @brief Special Flags defined as GSA_RESULT_ATTRIB_ */
    GSA_LOCATOR locator;                           /*!< @brief locator for this asset */
    uint32_t duration;                             /*!< @brief Duration in UTC format */
    uint8_t genre;                                 /*!< @brief Broadcaster defined genre */
    uint8_t sub_genre;                             /*!< @brief Broadcaster defined sub genre */
    uint32_t last_played_time;                     /*!< @brief The last played time */
    uint32_t added_time;                           /*!< @brief Time when the results are added */
    uint32_t expire_time;                          /*!< @brief Time when the results are going to expire */
    uint8_t  parental_rating;                      /*!< @brief Broadcaster defined parental rating */
    uint32_t date;                                 /*!< @brief Date */
    uint32_t cgmsa_info;                           /*!< @brief VOD asset CGMS-A information*/
    uint32_t last_played_position;                 /*!< @brief VOD asset last played position*/
    uint32_t hdpc_flag;                            /*!< @brief VOD asset HDPC flag */
    uint8_t macrovision_flag;                      /*!< @brief VOD asset MACROVISION flag */
    GSA_SYSTEM_STRING thumbnail_url;               /*!< @brief thumbnail URL information*/
    GSA_RESULT_EXT_FIELD_PARAMETER_BAG extended_info;   /*!< @brief Any extented information not supported above*/
}GSA_RESULT_ELEMENT_VOD_LIBRARY_ASSET;


/** @brief The result element structure for DLNA AUDIO asset. */
typedef struct GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET_
{
    GSA_RESULT_STRING  title;                     /*!< @brief Song title */
    GSA_RESULT_STRING  sort_name;                 /*!< @brief sort Name */
    GSA_RESULT_STRING  composer;                  /*!< @brief Composer */
    GSA_RESULT_STRING  *pAlbums;                  /*!< @brief List of Albums */
    GSA_RESULT_STRING  *pGenres;                  /*!< @brief List of genres */
    GSA_RESULT_STRING  *pArtists;                 /*!< @brief List of artists */
    GSA_RESULT_STRING  *pSongs;                   /*!< @brief List of songs */
    uint32_t           track_number;              /*!< @brief Track number */
    uint32_t           nb_albums;                 /*!< @brief Number of albums in the list*/
    uint32_t           nb_genres;                 /*!< @brief Number of genres in the list*/
    uint32_t           nb_artists;                /*!< @brief Event Number of artists in the list*/
    uint32_t           nb_songs;                  /*!< @brief Event Number of songs in the list */
    GSA_LOCATOR        album_art;                 /*!< @brief album art */
    GSA_LOCATOR        lyrics;                    /*!< @brief Lyrics */
    uint32_t           duration;                  /*!< @brief duration */
    uint32_t           date;                      /*!< @brief Date */
    GSA_LOCATOR        locator;                   /*!< @brief Locator */
}GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET;


/** @brief The result element structure for DLNA Audio asset extended*/
typedef struct GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET_EXT_
{
    GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET audio_asset_prop;
    GSA_RESULT_EXT_FIELD_PARAMETER_BAG  extended_info; /*!< @brief For future extension */
} GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET_EXT;



/** @brief The result element structure for DLNA Music Track */
typedef struct GSA_RESULT_ELEMENT_DLNA_MUSIC_TRACK_
{
    GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET_EXT audio_asset_prop;
}GSA_RESULT_ELEMENT_DLNA_MUSIC_TRACK;


/** @brief The result element structure for DLNA Audio Broadcast */
typedef struct GSA_RESULT_ELEMENT_DLNA_AUDIO_BROADCAST_
{
    GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET_EXT   audio_asset_prop;
    GSA_RESULT_STRING                         radio_band;         /*!< @brief radio station frequency band.*/
    GSA_RESULT_STRING                         radio_station_id;   /*!< @brief radio station identification.*/
    uint32_t                                  channel_Nr; /*the number of the associated broadcast channel.*/
}GSA_RESULT_ELEMENT_DLNA_AUDIO_BROADCAST;


/** @brief The result element structure for DLNA Audio Book */
typedef struct  GSA_RESULT_ELEMENT_DLNA_AUDIO_BOOK_
{
    GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET_EXT audio_asset_prop;
}GSA_RESULT_ELEMENT_DLNA_AUDIO_BOOK;


/** @brief The result element structure for DLNA IMAGE asset. */
typedef struct GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET_
{
    GSA_RESULT_STRING  result_name;               /*!< @brief Iamge title */
    GSA_RESULT_STRING  sort_name;                 /*!< @brief sort Name */
    uint32_t           date;                      /*!< @brief Date */
    GSA_LOCATOR        locator;                   /*!< @brief Locator */
}GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET;


/** @brief The result element structure for DLNA Audio asset extended*/
typedef struct GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET_EXT_
{
    GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET image_asset_prop;
    GSA_RESULT_EXT_FIELD_PARAMETER_BAG  extended_info; /*!< @brief For future extension */
} GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET_EXT;

/** @brief The result element structure for DLNA Audio asset extended*/
typedef struct GSA_RESULT_ELEMENT_DLNA_PHOTO_
{
    GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET_EXT image_asset_prop;
}GSA_RESULT_ELEMENT_DLNA_PHOTO;


/** @brief The result element structure for DLNA VIDEO asset. */
typedef struct GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET_
{
    GSA_RESULT_STRING  result_name;               /*!< @brief Event Name */
    GSA_RESULT_STRING  sort_name;                 /*!< @brief sort Name */
    GSA_RESULT_STRING  series_name;               /*!< @brief Series Name */
    GSA_RESULT_STRING  *pDirectors;               /*!< @brief List of directors */
    GSA_RESULT_STRING  *pActors;                  /*!< @brief List of actors */
    GSA_RESULT_STRING  *pGenres;                  /*!< @brief List of genres */
    uint32_t           episode;                   /*!< @brief The episode */
    GSA_LOCATOR        thumbnail;                 /*!< @brief The thumpnail info */
    GSA_RESULT_STRING  synopsis;                  /*!< @brief The synopsis */
    uint32_t           nb_directors;              /*!< @brief Number of directors in the list */
    uint32_t           nb_actors;                 /*!< @brief Number of actors in the list */
    uint32_t           duration;                  /*!< @brief Duration*/
    uint32_t           date;                      /*!< @brief Date in UTC */
    uint32_t           nb_genres;                 /*!< @brief Number of genres in the genre array */
    GSA_LOCATOR        locator;                   /*!< @brief Locator*/
    uint32_t           release_year;              /*!< @brief Year of release*/
    GSA_RESULT_STRING  user_rating;               /*!< @brief User rating*/
    GSA_RESULT_STRING  parental_rating_string;    /*!< @brief The parental rating string */
    uint32_t           session_number;            /*!< @brief session number*/
    uint8_t            genre;                     /*!< @brief Broadcaster defined genre */
    uint8_t            sub_genre;                 /*!< @brief Broadcaster defined sub genre */
}GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET;

/** @brief The result element structure for DLNA video asset ext */
typedef struct GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET_EXT_
{
    GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET video_asset_prop;
    GSA_RESULT_EXT_FIELD_PARAMETER_BAG  extended_info;
} GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET_EXT;


/** @brief The result element structure for DLNA Movie */
typedef struct GSA_RESULT_ELEMENT_DLNA_MOVIE_
{
    GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET_EXT video_asset_prop;
    GSA_RESULT_STRING                       channel_name; /*user-friendly name of the associated broadcast channel*/
}GSA_RESULT_ELEMENT_DLNA_MOVIE;

/** @brief The result element structure for DLNA video broadcast */
typedef struct GSA_RESULT_ELEMENT_DLNA_VIDEO_BROADCAST_
{
    GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET_EXT video_asset_prop;
    uint32_t                                channel_Nr;  /*the number of the associated broadcast channel.*/
}GSA_RESULT_ELEMENT_DLNA_VIDEO_BROADCAST;


/** @brief The result element structure for DLNA Music video clip */
typedef struct GSA_RESULT_ELEMENT_DLNA_MUSIC_VIDEO_CLIP_
{
    GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET_EXT video_asset_prop;
}GSA_RESULT_ELEMENT_DLNA_MUSIC_VIDEO_CLIP;


/** @brief The result element structure for DLNA Playlist Item */
typedef struct GSA_RESULT_ELEMENT_DLNA_PLAYLIST_ITEM_
{
    GSA_RESULT_STRING  result_name;             /*!< @brief Playlist name*/
    GSA_RESULT_STRING  sort_name;               /*!< @brief sort Name */
    GSA_RESULT_STRING  synopsis;                /*!< @brief The synopsis */
    GSA_RESULT_STRING  *pGenres;                /*!< @brief List of genres */
    uint32_t           nb_genres;               /*!< @brief Number of genres in the list*/
    GSA_LOCATOR        locator;                 /*!< @brief Locator */
    uint32_t           date;                    /*!< @brief creation date of the playlist file*/
    GSA_RESULT_STRING  *pArtists;               /*!< @brief List of artists */
    uint32_t           nb_artists;              /*!< @brief Number of artists in the list*/
    GSA_RESULT_EXT_FIELD_PARAMETER_BAG extended_info;

}GSA_RESULT_ELEMENT_DLNA_PLAYLIST_ITEM;

/** @brief The result element structure for DLNA Text Item */
typedef struct GSA_RESULT_ELEMENT_DLNA_TEXT_ITEM_
{
    GSA_RESULT_STRING  result_name;                 /*!< @brief Text Item name*/
    GSA_RESULT_STRING  sort_name;                   /*!< @brief sort Name */
    GSA_RESULT_STRING  synopsis;                    /*!< @brief The synopsis */
    GSA_RESULT_STRING  *pAuthor;                    /*!< @brief List of authors */
    uint32_t           nb_authors;                  /*!< @brief Number of authors in the list*/
    GSA_LOCATOR        locator;                     /*!< @brief Locator */
    uint32_t           date;                        /*!< @brief creation date of the text*/
    GSA_RESULT_STRING  parental_rating_string;      /*!< @brief Rating of text item*/
    GSA_RESULT_EXT_FIELD_PARAMETER_BAG extended_info;
}GSA_RESULT_ELEMENT_DLNA_TEXT_ITEM;


/** @brief The result element structure for DLNA Container */
typedef struct GSA_RESULT_ELEMENT_DLNA_CONTAINER_
{
    GSA_RESULT_STRING  result_name;         /*!< @brief Text Item name*/
    GSA_RESULT_STRING  sort_name;           /*!< @brief sort Name */
    GSA_LOCATOR        locator;             /*!< @brief Locator */
    uint32_t           child_count;         /*!< @brief number of direct children contained in the
                                                  container object.*/
    uint32_t           searchable;          /*!< @briefSearch() action under a container is enabled or not */
    GSA_RESULT_EXT_FIELD_PARAMETER_BAG extended_info;
}GSA_RESULT_ELEMENT_DLNA_CONTAINER;

/** @brief The result element structure for DLNA Music artist */
typedef struct GSA_RESULT_ELEMENT_DLNA_PERSON_
{
    GSA_RESULT_ELEMENT_DLNA_CONTAINER container_prop;
}GSA_RESULT_ELEMENT_DLNA_PERSON;

/** @brief The result element structure for DLNA Audio artist list asset. */
typedef struct GSA_RESULT_ELEMENT_DLNA_AUDIO_ARTIST_ASSET_
{
    GSA_RESULT_STRING  artist_name;               /*!< @brief artist name */
}GSA_RESULT_ELEMENT_DLNA_AUDIO_ARTIST_ASSET;

/** @brief The result element structure for DLNA Music artist */
typedef struct GSA_RESULT_ELEMENT_DLNA_MUSIC_ARTIST_
{
    GSA_RESULT_ELEMENT_DLNA_CONTAINER container_prop;
    GSA_LOCATOR                       artist_discography_URI;   /*!< @brief reference to the artist's discography.*/
}GSA_RESULT_ELEMENT_DLNA_MUSIC_ARTIST;


/** @brief The result element structure for DLNA Playlist container */
typedef struct GSA_RESULT_ELEMENT_DLNA_PLAYLIST_CONTAINER_
{
    GSA_RESULT_ELEMENT_DLNA_CONTAINER container_prop;
    GSA_RESULT_STRING                 synopsis;         /*!< @brief The synopsis */
    uint32_t                          date;             /*!< @brief creation date of the text*/
    GSA_RESULT_STRING                 *pArtists;        /*!< @brief List of artists */
    uint32_t                          nb_artists;       /*!< @brief Number of artists in the list*/
}GSA_RESULT_ELEMENT_DLNA_PLAYLIST_CONTAINER;

/** @brief The result element structure for DLNA Album */
typedef struct GSA_RESULT_ELEMENT_DLNA_ALBUM_
{
    GSA_RESULT_ELEMENT_DLNA_CONTAINER container_prop;
    uint32_t                          date;             /*!< @brief creation date */
    GSA_RESULT_STRING                 synopsis;         /*!< @brief The synopsis */
}GSA_RESULT_ELEMENT_DLNA_ALBUM;


/** @brief The result element structure for DLNA Photo Album */
typedef struct GSA_RESULT_ELEMENT_DLNA_PHOTO_ALBUM_
{
    GSA_RESULT_ELEMENT_DLNA_ALBUM album_prop;
}GSA_RESULT_ELEMENT_DLNA_PHOTO_ALBUM;

/** @brief The result element structure for DLNA Audio Album list asset. */
typedef struct GSA_RESULT_ELEMENT_DLNA_AUDIO_ALBUM_ASSET_
{
    GSA_RESULT_STRING  album_name;                /*!< @brief album name */
    GSA_LOCATOR        album_art;                 /*!< @brief album art */
    GSA_RESULT_STRING  *pArtists;                 /*!< @brief List of artists */
    uint32_t           nb_artists;                /*!< @brief Event Number of artists in the list*/
}GSA_RESULT_ELEMENT_DLNA_AUDIO_ALBUM_ASSET;

/** @brief The result element structure for DLNA Music Album */
typedef struct GSA_RESULT_ELEMENT_DLNA_MUSIC_ALBUM_
{
    GSA_RESULT_ELEMENT_DLNA_ALBUM   album_prop;
    GSA_RESULT_STRING               *pArtists;          /*!< @brief List of artists */
    uint32_t                        nb_artists;         /*!< @brief Number of artists in the list*/
}GSA_RESULT_ELEMENT_DLNA_MUSIC_ALBUM;

/** @brief The result element structure for DLNA Genre */
typedef struct GSA_RESULT_ELEMENT_DLNA_GENRE_
{
    GSA_RESULT_ELEMENT_DLNA_CONTAINER container_prop;
    GSA_RESULT_STRING                description;
}GSA_RESULT_ELEMENT_DLNA_GENRE;

/** @brief The result element structure for DLNA Music Genre */
typedef struct GSA_RESULT_ELEMENT_DLNA_MUSIC_GENRE_
{
    GSA_RESULT_ELEMENT_DLNA_GENRE genre_prop;
}GSA_RESULT_ELEMENT_DLNA_MUSIC_GENRE;

/** @brief The result element structure for DLNA Movie Genre */
typedef struct GSA_RESULT_ELEMENT_DLNA_MOVIE_GENRE_
{
    GSA_RESULT_ELEMENT_DLNA_GENRE genre_prop;
}GSA_RESULT_ELEMENT_DLNA_MOVIE_GENRE;


/** @brief The result element structure for DLNA Audio genre list asset. */
typedef struct GSA_RESULT_ELEMENT_DLNA_AUDIO_GENRE_ASSET_
{
    GSA_RESULT_STRING  genre;               /*!< @brief genre name */
}GSA_RESULT_ELEMENT_DLNA_AUDIO_GENRE_ASSET;


/** @brief The result element structure for DLNA storage system  asset. */
typedef struct GSA_RESULT_ELEMENT_DLNA_STORAGE_SYSTEM_
{
    GSA_RESULT_ELEMENT_DLNA_CONTAINER container_prop;
    uint32_t                storageTotal;
    uint32_t                storageFree;
    uint32_t                storageUsed;
    GSA_RESULT_STRING       stroageMedium;
}GSA_RESULT_ELEMENT_DLNA_STORAGE_SYSTEM;

/** @brief The result element structure for DLNA storage volume asset. */
typedef struct GSA_RESULT_ELEMENT_DLNA_STORAGE_VOLUME_
{
    GSA_RESULT_ELEMENT_DLNA_CONTAINER container_prop;
    uint32_t                storageTotal;
    uint32_t                storageFree;
    uint32_t                storageUsed;
    GSA_RESULT_STRING       stroageMedium;
}GSA_RESULT_ELEMENT_DLNA_STORAGE_VOLUME;

/** @brief The result element structure for DLNA Storage folder */
typedef struct GSA_RESULT_ELEMENT_DLNA_STORAGE_FOLDER_
{
    GSA_RESULT_ELEMENT_DLNA_CONTAINER    container_prop;
    uint32_t                             storage_used;    /*!< @brief combined space, in bytes, used by all the objects held in the storage*/
}GSA_RESULT_ELEMENT_DLNA_STORAGE_FOLDER;


/** @brief The result element structure for DLNA asset.Either audio,video or image */
typedef struct GSA_RESULT_ELEMENT_DLNA_ASSET_
{
    GSA_RESULT_DLNA_ASSET_TYPE asset_type;                                 /*!< @brief DLNA asset type.Whether the asset is audio, video or iamge */

    /** @brief The result element union for audio, video or image asset. */
    union
    {
        GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET       audio_asset;             /*! @brief The result element structure contains audio asset */
        GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET_EXT   audio_asset_ext;         /*!< @brief Audio Type DLNA Asset Extended. */
        GSA_RESULT_ELEMENT_DLNA_MUSIC_TRACK       aud_music_track;         /*! @brief The result element structure contains audio music track */
        GSA_RESULT_ELEMENT_DLNA_AUDIO_BROADCAST   aud_broadcast;           /*! @brief The result element structure contains audio broadcast */
        GSA_RESULT_ELEMENT_DLNA_AUDIO_BOOK        aud_book;                /*! @brief The result element structure contains audio book */
        GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET       image_asset;             /*! @brief The result element structure contains image asset */
        GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET_EXT   image_asset_ext;         /*!< @brief Image Type DLNA Asset Extended. */
        GSA_RESULT_ELEMENT_DLNA_PHOTO             photo;                   /*!< @brief Image Type DLNA Asset Photo. */
        GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET       video_asset;             /*! @brief The result element structure contains video asset */
        GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET_EXT   video_asset_ext;         /*!< @brief Video Type DLNA Asset Extended. */
        GSA_RESULT_ELEMENT_DLNA_MOVIE             vid_movie;               /*! @brief The result element structure contains video movie */
        GSA_RESULT_ELEMENT_DLNA_VIDEO_BROADCAST   vid_video_broadcast;     /*! @brief The result element structure contains video broadcast*/
        GSA_RESULT_ELEMENT_DLNA_MUSIC_VIDEO_CLIP  vid_music_video_clip;    /*! @brief The result element structure contains video clip */
        GSA_RESULT_ELEMENT_DLNA_PLAYLIST_ITEM     itm_playlist_item;       /*! @brief The result element structure contains playlist item */
        GSA_RESULT_ELEMENT_DLNA_TEXT_ITEM         itm_text_item;           /*! @brief The result element structure contains text item*/
        GSA_RESULT_ELEMENT_DLNA_CONTAINER         container;               /*! @brief The result element structure contains container asset */
        GSA_RESULT_ELEMENT_DLNA_PERSON            person;                  /*! @brief The result element structure contains Person asset */
        GSA_RESULT_ELEMENT_DLNA_AUDIO_ARTIST_ASSET audio_artist_asset;     /*! @brief The result element structure contains audio artist  asset */
        GSA_RESULT_ELEMENT_DLNA_MUSIC_ARTIST       person_music_artist;    /*! @brief The result element structure contains music artist*/
        GSA_RESULT_ELEMENT_DLNA_PLAYLIST_CONTAINER cont_playlist_container;/*! @brief The result element structure contains playlist container*/
        GSA_RESULT_ELEMENT_DLNA_ALBUM              cont_album;             /*! @brief The result element structure contains container album */
        GSA_RESULT_ELEMENT_DLNA_PHOTO_ALBUM        alb_photo_album;        /*! @brief The result element structure contains photo album*/
        GSA_RESULT_ELEMENT_DLNA_AUDIO_ALBUM_ASSET  audio_album_asset;      /*! @brief The result element structure contains audio album  asset */
        GSA_RESULT_ELEMENT_DLNA_MUSIC_ALBUM        alb_music_album;        /*! @brief The result element structure contains music album*/
        GSA_RESULT_ELEMENT_DLNA_GENRE              cont_genre;             /*! @brief The result element structure contains genre*/
        GSA_RESULT_ELEMENT_DLNA_MUSIC_GENRE        cont_music_genre;       /*! @brief The result element structure contains music genre*/
        GSA_RESULT_ELEMENT_DLNA_MOVIE_GENRE        cont_movie_genre;       /*! @brief The result element structure contains movie genre*/
        GSA_RESULT_ELEMENT_DLNA_AUDIO_GENRE_ASSET  audio_genre_asset;      /*! @brief The result element structure contains audio genre  asset */
        GSA_RESULT_ELEMENT_DLNA_STORAGE_SYSTEM     cont_storage_system;    /*! @brief The result element structure contains storage system asset */
        GSA_RESULT_ELEMENT_DLNA_STORAGE_VOLUME     cont_storage_vol;       /*! @brief The result element structure contains storage volume asset */
        GSA_RESULT_ELEMENT_DLNA_STORAGE_FOLDER     cont_storage_folder;    /*! @brief The result element structure contains storage folder */
    }dlna;
}GSA_RESULT_ELEMENT_DLNA_ASSET;
/* VOD ,PDL, Catchup_TV, Restart_TV are types of on_demand_asset, so share the same structure, and mask
   but for clarity we use different names */

/** @brief The result element structure for VOD asset. */
typedef GSA_RESULT_ELEMENT_ON_DEMAND_ASSET GSA_RESULT_ELEMENT_VOD_ASSET;

/** @brief The result element structure for PDL asset. */
typedef GSA_RESULT_ELEMENT_ON_DEMAND_ASSET GSA_RESULT_ELEMENT_PDL_ASSET;

/** @brief The result element structure for CATCHUP_TV asset. */
typedef GSA_RESULT_ELEMENT_ON_DEMAND_ASSET GSA_RESULT_ELEMENT_CATCHUP_TV_ASSET;

/** @brief The result element structure for RESTART_TV asset. */
typedef GSA_RESULT_ELEMENT_ON_DEMAND_ASSET GSA_RESULT_ELEMENT_RESTART_TV_ASSET;

/** @brief The result element structure for Group Content. */
typedef struct GSA_RESULT_ELEMENT_GROUP_CONTENT_
{
    GSA_LOCATOR locator;                                /*!< @brief locator for this content */
    GSA_RESULT_STRING result_name;                      /*!< @brief Result Name */
    GSA_RESULT_STRING sort_name;                        /*!< @brief sort Name */
    GSA_RESULT_ATTRIB attrib_flags;                     /*!< @brief Special Flags defined as GSA_RESULT_ATTRIB_ */
    uint16_t price;                                     /*!< @brief Cost of purchasing/viewing the content */
    uint16_t star_rating;                               /*!< @brief Star rating of the content */
    uint16_t rank;                                      /*!< @brief Rank of the content defined by Broadcaster */
    uint8_t epg_info_bits[GSA_MAX_EPG_INFO_BITS];       /*!< @brief EPG info bits */
    uint8_t genre;                                      /*!< @brief Broadcaster defined genre */
    uint8_t sub_genre;                                  /*!< @brief Broadcaster defined sub genre */
    uint8_t content;                                    /*!< @brief Content bits */
    uint8_t parental_rating;                            /*!< @brief Broadcaster defined parental rating */
    uint32_t year_of_release;                           /*!< @brief Year of release of event*/
    uint8_t epg_info_bits_length;                       /*!< @brief Number of valid bytes in epg_info_bits */
    GSA_GROUP_VIDEO_TYPE_FLAG group_type;               /*!< @brief Group type of the content */
    uint32_t season_num;                                /*!< @brief Season number of the content*/
    uint32_t nb_members;                                /*!< @brief Number of members of the group content*/
    uint32_t series_id;                                 /*!< @brief Series id of series group type content */
    GSA_LOCATOR parent_locator;                         /*!< @brief Nested Group content's parent locator */
    GSA_SYSTEM_STRING thumbnail_url;                    /*!< @brief thumbnail URL information*/
    uint32_t added_time;                           /*!< @brief Date and Time representing when Group content is added. */
    GSA_LOCATOR channel_locator;                       /*!< @brief Channel locator for this group */
    GSA_SYSTEM_STRING cmdc_content_locator;             /*!< @brief result locator */
    GSA_RESULT_EXT_FIELD_PARAMETER_BAG extended_info;   /*!< @brief Any extented information not supported above
                                                              could be passed using param bag */
}GSA_RESULT_ELEMENT_GROUP_CONTENT;

typedef struct GSA_COLLAPSED_RESULT_INFO_
{
    GSA_GROUP_ID       collapse_id;       /*!< @brief Collapse ID if this result is belong to any group */
    GSA_SYSTEM_STRING  collapse_title;    /*!< @Name of the collapse */
}GSA_COLLAPSED_RESULT_INFO;

/*! @brief The result element structure for purchase history record. */
typedef struct GSA_RESULT_ELEMENT_PURCHASE_HISTORY_
{
    uint32_t purchase_date;                 /*!< @brief Purchase Date of the event in EPOCH format */
    uint32_t expiry_date;                   /*!< @brief Expiry Date of the event in EPOCH format */
    GSA_RESULT_STRING price;                /*!< @brief Price at which the event was purchased */
    GSA_RESULT_STRING content_name;         /*!< @brief Name of the content purchased */
    GSA_RESULT_EXT_FIELD_PARAMETER_BAG extended_info;/*!< @brief to contain any additional info in the future */
}GSA_RESULT_ELEMENT_PURCHASE_HISTORY;

/** @brief GSA Result Element structure. */
typedef struct GSA_RESULT_ELEM_
{
    GSA_RESULT_ELEMENT_TYPE type;                                /*!< @brief Result Element Type */
    uint32_t relevancy_score;                                    /*!< @brief Result relevancy score for this result element */
    bool     is_collapsed;                                       /*!< @This will tell whetehr the result is collapsed type or not */
    GSA_COLLAPSED_RESULT_INFO collapsed_info;                    /*!< @The collapsed info for the collapsed types */

    /*! @brief GSA common result element. */
    union
    {
        GSA_RESULT_ELEMENT_SI_EVENT             si_info;             /*!< @brief Broadcast event info */
        GSA_RESULT_ELEMENT_DVR_EVENT            dvr_info;            /*!< @brief Recorded event info */
        GSA_RESULT_ELEMENT_VOD_ASSET            vod_info;            /*!< @brief VOD asset info */
        GSA_RESULT_ELEMENT_VOD_LIBRARY_ASSET    vod_library_info;    /*!< @brief VOD library info*/
        GSA_RESULT_ELEMENT_PDL_ASSET            pdl_info;            /*!< @brief PDL asset info */
        GSA_RESULT_ELEMENT_CATCHUP_TV_ASSET     catchup_info;        /*!< @brief Catchup asset info */
        GSA_RESULT_ELEMENT_RESTART_TV_ASSET     restart_info;        /*!< @brief Restart asset info */
        GSA_RESULT_ELEMENT_DLNA_ASSET           dlna_info;           /*!< @brief DLNA Asset. */
        GSA_RESULT_ELEMENT_GROUP_CONTENT        group_info;          /*!< @brief Group content. */
        GSA_RESULT_ELEMENT_PURCHASE_HISTORY     purchase_record;     /*!< @brief Purchase history content. */
    }elem;
    uint8_t content_identifier[GSA_MAX_CONTENT_IDENTIFIER_LEN];      /*!< @brief Content identifier plain encapsulated string with content id,
                                                                          content instance id, content source(CMDC, MRDVR, PPS etc), content type
                                                                          (SI, VOD etc)and other identifier(Event Reference, PVR program id etc) info. */
}GSA_RESULT_ELEM;
/*! @} */
/*! @} */

/** @defgroup GSA_ParameterBag ParameterBag */
/*! @{ */

/** @defgroup GSA_ParameterBag_Apis ParameterBag API's */
/*! @{ */

/*****************************************************************************
 *
 *  Function Name : GSA_PARAMMGR_API_ParameterBagCreate
 *
 *****************************************************************************/
/*!
 * @brief           This API is used to create a Parambag.
 *
 * @param[in]       param_bag         Pointer to the handle of the created param_bag.
 *
 * @retval          #GSA_API_STATUS_OK              On success
 * @retval          #GSA_API_STATUS_INVALID_PARAM              If the input Parameter Bag is invalid.
 * @retval          #GSA_API_STATUS_OUT_OF_MEMORY              If insufficient memory to create parambag.
 * @retval          #GSA_API_STATUS_NOT_OK              On error.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_PARAMMGR_API_ParameterBagCreate (GSA_PARAMETER_BAG *param_bag);


/*****************************************************************************
 *
 *  Function Name : GSA_PARAMMGR_API_ParameterBagCreateEx
 *
 *****************************************************************************/
/*!
 * @brief           This API is used to create a Parambag with specified param bag type.
 *
 * @param[out]       parambag_handle         Pointer to the handle of the created param_bag.
 * @param[in]       parambag_type         Type of GSA parambag.
 *
 * @retval          #GSA_API_STATUS_OK              On success
 * @retval          #GSA_API_STATUS_INVALID_PARAM              If the input Parameter Bag is invalid.
 * @retval          #GSA_API_STATUS_OUT_OF_MEMORY              if insufficient memory to create parambag.
 * @retval          #GSA_API_STATUS_FAILED              On failure.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_PARAMMGR_API_ParameterBagCreateEx(GSA_PARAMETER_BAG *parambag_handle,
                                                     GSA_PARAMBAG_TYPE parambag_type);


/*****************************************************************************
 *
 *  Function Name : GSA_PARAMMGR_API_ParameterBagSetParameter
 *
 *****************************************************************************/
/*!
 * vbrief           This API sets the parameter into the parambag. For any type of filter (integer, system string/plain string or Aggregated data type) client
 *                  should allocate memory for the source parameter bag. GSA always makes a deep copy of the incoming parameters hence once this API
                    returns client is free to deallocate its memory assocciated with the parameter type.
 * @param[in]       param_bag         Handle to the ParamBag
 * @param[in]       param         Base pointer to the parameters array that is to be set into the parambag.
 * @param[in]       num_params         Number of parameters in the passed parameter array.
 *
 * @retval          #GSA_API_STATUS_OK              On success
 * @retval          #GSA_API_STATUS_INVALID_PARAM              If the input Parameter Bag is invalid.
 * @retval          #GSA_API_STATUS_OUT_OF_MEMORY              If insufficient memory to create parambag.
 * @retval          #GSA_API_STATUS_NOT_OK              On error.
 * @retval          #GSA_API_STATUS_FAILED              On failure.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_PARAMMGR_API_ParameterBagSetParameter (GSA_PARAMETER_BAG param_bag,
                                                          GSA_PARAMETER_BAG_PARAMETER *param,
                                                          uint32_t num_params);


/*****************************************************************************
 *
 *  Function Name : GSA_PARAMMGR_API_GetCriteriaCount
 *
 *****************************************************************************/
/*!
 * @brief           API is used to get the number of criteria set into a particular parameter bag that are
 *                  applicable to given sources.
 *
 * @param[in]       param_handle         Parameter bag handle.
 * @param[in]       sources         Sources mask
 * @param[out]       num_of_criteria         Number of criteria set that are applicable to the given source mask.
 *
 * @retval          #GSA_API_STATUS_OK              On success
 * @retval          #GSA_API_STATUS_INVALID_PARAM              If the input Parameter Bag is invalid.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_PARAMMGR_API_GetCriteriaCount (GSA_PARAMETER_BAG param_handle,
                                                  GSA_SEARCH_SOURCE_MASK sources,
                                                  uint32_t *num_of_criteria);


/*****************************************************************************
 *
 *  Function Name : GSA_PARAMMGR_API_GetCriteriaTypesSourcesSet
 *
 *****************************************************************************/
/*!
 * @brief           This API returns for a given source_mask, all the parameter_types and sources associated
 *                  with those types.
 *
 * @param[in]       param_handle         Handle to the parameter_bag.
 * @param[in]       source_mask         Source_mask for which types and applicable sources has to be fetched.
 * @param[out]       pType_sources         Array used to fetch "types and Sources applicable" to those types set
 *                                        in given parameter bag.
 * @param[out]       pNum_types         Number of elements in array passed and will return number of types that
 *                                     are actually set into array.
 *
 * @retval          #GSA_API_STATUS_OK              On success
 * @retval          #GSA_API_STATUS_INVALID_PARAM              If the input Parameter Bag is invalid.
 * @retval          #GSA_API_STATUS_NOT_OK              On error.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_PARAMMGR_API_GetCriteriaTypesSourcesSet (GSA_PARAMETER_BAG param_handle,
                                                            GSA_SEARCH_SOURCE_MASK source_mask,
                                                            GSA_PARAM_TYPE_AND_SOURCE *pType_sources,
                                                            uint32_t *pNum_types);


/*****************************************************************************
 *
 *  Function Name : GSA_PARAMMGR_API_ParameterBagGetParameter
 *
 *****************************************************************************/
/*!
 * @brief           API used to get the parameter set in the parameter bag. The client needs to allocate only top level memory for any aggregated or
 *                  string filter. GSA passes its own reference for the internal members of the composite type when this API returns.
 *                  GSA frees this copy once GSA_PARAMMGR_API_ParameterBagDestroy API is called for a given handle.
 *
 * @param[in]       param_bag         Parameter bag handle.
 * @param[out]       pParam         Parameter array into which parameters have to be fetched into.
 * @param[in]       num_of_params         Number of elements allocated to param array passed.
 *
 * @retval          #GSA_API_STATUS_OK              On success
 * @retval          #GSA_API_STATUS_INVALID_PARAM              If the input Parameter Bag is invalid.
 * @retval          #GSA_API_STATUS_FAILED              On failure.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_PARAMMGR_API_ParameterBagGetParameter (GSA_PARAMETER_BAG param_bag,
                                                          GSA_PARAMETER_BAG_PARAMETER *param,
                                                          uint32_t num_of_params);

/*****************************************************************************
 *
 *  Function Name : GSA_PARAMMGR_API_ParameterBagDestroy
 *
 *****************************************************************************/
/*!
 * @brief           API used to destroy parameter bag.
 *
 * @param[in]       param_bag         Handle to the ParameterBag that has to be released.
 *
 * @retval          #GSA_API_STATUS_OK              On success
 * @retval          #GSA_API_STATUS_INVALID_PARAM              If the input Parameter Bag is invalid.
 * @retval          #GSA_API_STATUS_FAILED              On failure.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_PARAMMGR_API_ParameterBagDestroy (GSA_PARAMETER_BAG param_bag);

/*! @} */

/*! @} */


/** @defgroup GSA_GENERAL_DEFINITIONS GSA General Definitions */
/** @{ */

/*****************************************************************************
 *
 *  Function Name : GSA_API_GetResultElement
 *
 *****************************************************************************/
/*!
 * @brief           Returns the memory for result element.
 *                  This API is used to allocate the result element. This has to called by plugin.
 *
 * @param[in]       result_type         Result type, whether it is normal search or auto complete search.
 *
 * @retval          #Pointer to memory location.
 *
 *****************************************************************************/

void* GSA_API_GetResultElement(GSA_RESULT_TYPE result_type);


/*****************************************************************************
 *
 *  Function Name : GSA_API_DestroyResultElement
 *
 *****************************************************************************/
/*!
 * @brief           Free the memmory which is allocated for result element.
 *                  This API is used to allocate the result element. This has to be called by application.
 *
 * @param[in]       result_elem         The result element to free.
 * @param[in]       result_type         Result type, whether it is normal search or auto complete search.
 *
 * @retval          #void
 *
 *****************************************************************************/

void GSA_API_DestroyResultElement (void *result_elem ,
                                   GSA_RESULT_TYPE result_type );

/*! @} */

#endif

