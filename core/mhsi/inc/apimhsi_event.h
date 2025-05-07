/*******************************************************************************
*  Copyright (c) NDS Limited 2009-2011
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MHSI
*  Task/Module Name     : Application Programming Interface (API)
*  File Name            : apimhsi.h
*  Author               : Pooja S
*  Originated           : 19/04/10
*
*  Description          : API header file for MHSI component. It exposes
*                         the data structures and API functions related to
*                         structure based event information of MHSI
*
*******************************************************************************/
#ifndef __INC_API_MHSI_EVENT__
#define __INC_API_MHSI_EVENT__

#include <stdbool.h>

#include "apimhsi.h"
#include "apimhsi_service.h"
#include "memcfg.h"

/*! @file apimhsi_event.h
 *  @brief  API header file for MHSI component.
 *
 *  It exposes the data structures and API functions related to
 *  structure based event information of MHSI
 */

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================*/
/*  General Definitions and Macros                                            */
/*============================================================================*/
/*!
 *  @addtogroup mhsi_general_definitions
 *  @{
 */

/*! @brief Maximum length of event name. */
/* EPGE_NV_MAX_EVENT_NAME_SIZE is used for DVB. Reusing the same in MHSI. */
#define MHSI_MAX_EVT_NAME_LEN                                           (EPGE_NV_MAX_EVENT_NAME_SIZE)

/*! @brief Maximum length of event descriptor. */
#define MHSI_MAX_EVT_DESCR_LEN                                          (255)

/*! @brief Maximum length of extended event descriptor. */
/* MAX_DVB_EXTENDED_EVENT_INFO_LENGTH is used in eitsc.h. Reusing the same in MHSI. */
#ifdef MAX_DVB_EXTENDED_EVENT_INFO_LENGTH
#define MHSI_MAX_EXTENDED_EVENT_INFO_LENGTH  (MAX_DVB_EXTENDED_EVENT_INFO_LENGTH)
#else
#define MHSI_MAX_EXTENDED_EVENT_INFO_LENGTH                             (1024)
#endif /* MAX_DVB_EXTENDED_EVENT_INFO_LENGTH */

#define MHSI_MAX_SIGNUP_MEDIA_URL_LENGTH                                (1024)

/*! @brief Maximum groups for an event */
#define MHSI_MAX_GROUP_MEMBERSHIP                                       (10)

/*! @brief Maximum event_ref & content_ref length */
#define MHSI_API_MAX_CONT_BLOB_LENGTH                                    (71U)

/*! @brief Maximum IPPVProductId Length */
#define MHSI_API_MAX_IPPV_PRODUCT_ID_LENGTH                             (100U)

/*! @brief Maximum CA_INFO length */
#define MHSI_API_MAX_CA_INFO_LENGTH                                     (350U)

/*! @brief Maximum number of search results sought by client. */
#define MHSI_API_MAX_SEARCH_RESULTS                                     (100U)

/*! @brief length of ISO Language code */
/* note: 2-byte codes not supported! */
#define MHSI_API_ISO_LANG_CODE_LENGTH                                   (3U)

/*! @brief length of ISO Country code */
#define MHSI_API_ISO_COUNTRY_CODE_LENGTH                                (3U)

/*! @brief length of ISO currency code */
#define MHSI_API_ISO_CURRENCY_CODE_LENGTH                               (3U)

/*! @brief Maximum number of episodes */
#define MHSI_API_MAX_NUM_EPISODES                                       (100U)

/*! @brief Invalid price value */
#define MHSI_INVALID_PRICE                                              (0xFFFFFFU)

/*!
 *  @brief  Subtitle type of an event
 */
typedef uint8_t MHSI_API_SUBTITLE_TYPE;

/*! @brief normal subtitle */
#define MHSI_API_SUBTITLE_TYPE_SUBTITLE                                 (0x01U)
/*! @brief hard of hearing */
#define MHSI_API_SUBTITLE_TYPE_HARD_OF_HEARING                          (0x02U)

/*!
 *  @brief  Audio type of an event
 *
 *  @ingroup mhsi_audio_type
 *  @{
 */
typedef uint8_t MHSI_API_AUDIO_TYPE;

#define MHSI_API_AUDIO_TYPE_STEREO                                      (0x01U)
#define MHSI_API_AUDIO_TYPE_DOLBY_PROLOGIC                              (0x02U)
#define MHSI_API_AUDIO_TYPE_DOLBY_DIGITAL                               (0x04U)
#define MHSI_API_AUDIO_TYPE_MONO                                        (0x08U)
#define MHSI_API_AUDIO_TYPE_DTS                                         (0x10U)
/*!
 *  @} @skip mhsi_audio_type
 */

/*!
 *  @brief  bits representing copy control type
 *
 *  @ingroup mhsi_copy_control_type
 *  @{
 */
typedef uint16_t MHSI_API_COPY_CONTROL_TYPE;

/*! Retrieve lower 8 bits of 16 bit copy control bytes. */
#define MHSI_API_RETRIEVE_COPY_CONTROL_INFO(x)  ((x) & 0xFFu)

/*! Retrieve upper 8 bits of 16 bit copy control bytes. */
#define MHSI_API_RETRIEVE_COPY_CONTROL_DESC(x)  (((uint16_t)((x) >> 8)) & 0xFFu)

/*! @brief EMI bits 1-0 */
#define MHSI_API_COPY_CONTROL_TYPE_NOT_RECORDABLE_NOT_TIMESHIFTABLE    (0x0000U)
#define MHSI_API_COPY_CONTROL_TYPE_TIMESHIFTABLE_ONLY                  (0x0001U)
#define MHSI_API_COPY_CONTROL_TYPE_RECORD_ON_DISK_LIMITED_VIEWING      (0x0002U)
#define MHSI_API_COPY_CONTROL_TYPE_NO_RESTRICTION                      (0x0003U)

/*! @brief APS bits 3-2 */
#define MHSI_API_COPY_CONTROL_TYPE_MACROVISION_DISABLED                (0x0000U)
#define MHSI_API_COPY_CONTROL_TYPE_MACROVISION_ENABLED_0               (0x0004U)
#define MHSI_API_COPY_CONTROL_TYPE_MACROVISION_ENABLED_1               (0x0008U)
#define MHSI_API_COPY_CONTROL_TYPE_MACROVISION_ENABLED_2               (0x000CU)

/*! @brief CIT bit 4 */
#define MHSI_API_COPY_CONTROL_TYPE_NO_IMAGE_CONSTRAINT                 (0x0000U)
#define MHSI_API_COPY_CONTROL_TYPE_IMAGE_CONSTRAINT_REQUIRED           (0x0010U)

/*! @brief CGMS-A bits 6-5 */
#define MHSI_API_COPY_CONTROL_TYPE_COPY_ALWAYS                         (0x0000U)
#define MHSI_API_COPY_CONTROL_TYPE_NO_FURTHER_COPY                     (0x0020U)
#define MHSI_API_COPY_CONTROL_TYPE_COPY_ONCE                           (0x0030U)
#define MHSI_API_COPY_CONTROL_TYPE_COPY_NEVER                          (0x0060U)

/*! @brief HDCP bit 7 */
#define MHSI_API_COPY_CONTROL_TYPE_HDCP_REQUIRED                       (0x0000U)
#define MHSI_API_COPY_CONTROL_TYPE_HDCP_NOT_REQUIRED                   (0x0080U)

/*!
 *  @} @skip mhsi_copy_control_type
 */

/*! @brief Definition of event flags. */

/*!
 *  @ingroup mhsi_api_event_flags
 *  @{
 */
typedef uint32_t MHSI_API_EVENT_FLAGS;

    /*! @brief  bits 0-3 are Content Interpretation bits representing
        Horror,Family,Action,etc,  equivalent to legacy USER_NIBBLE_2
     */
#define MHSI_API_EVENT_FLAGS_CI_BIT_0                              (0x00000001U)
#define MHSI_API_EVENT_FLAGS_CI_BIT_1                              (0x00000002U)
#define MHSI_API_EVENT_FLAGS_CI_BIT_2                              (0x00000004U)
#define MHSI_API_EVENT_FLAGS_CI_BIT_3                              (0x00000008U)
    /*! @brief  bits 4-7, equivalent to legacy USER_NIBBLE_1, earlier 5th bit was
        reserved, now it is made use for identifying whether an event belongs to
        a series or not
     */
    /*! @brief  To find whether an event is OPPV, the condition to be used is:
            if (MHSI_API_EVENT_FLAGS_FECM_AVAILABLE & MHSI_API_EVENT_FLAGS_IS_PPV)
                event=IPPV;
            else if (!MHSI_API_EVENT_FLAGS_FECM_AVAILABLE & MHSI_API_EVENT_FLAGS_IS_PPV)
                event=OPPV;
        From schema V9 and onwards bit 8 is added which represents flag the "Is OPPV"
    */

#define MHSI_API_EVENT_FLAGS_MULTIPLE_AUDIO_LANGUAGE_AVAILABLE     (0X00000010U)
#define MHSI_API_EVENT_FLAGS_IS_SERIES                             (0X00000020U)
#define MHSI_API_EVENT_FLAGS_FECM_AVAILABLE                        (0X00000040U)
#define MHSI_API_EVENT_FLAGS_IS_PPV                                (0X00000080U)
#define MHSI_API_EVENT_FLAGS_IS_OPPV                               (0X00000100U)


    /*! @brief  if bit9 is set, then event has multiple parental rating, to be
        extracted from binxml fragment, else parental_rating to be extracted
        from genre_rating column of Event table.
     */

#define MHSI_API_EVENT_FLAGS_MULTI_COUNTRY_PARENTAL_RATING         (0X00000200U)
#define MHSI_API_EVENT_FLAGS_3DTV                                  (0X00000400U)    /*!< bit10 - 3D event */
#define MHSI_API_EVENT_FLAGS_HD                                    (0X00000800U)    /*!< bit11 - HD event */
#define MHSI_API_EVENT_FLAGS_WIDESCREEN                            (0X00001000U)    /*!< bit12 - Widescreen event */
#define MHSI_API_EVENT_FLAGS_NEW_SHOW                              (0X00002000U)    /*!< bit13 - New Show event*/
#define MHSI_API_EVENT_FLAGS_RESTART_TV                            (0X00004000U)    /*!< bit14 - RestartTV event */
#define MHSI_API_EVENT_FLAGS_IS_RENTABLE                           (0X00008000U)    /*!< bit15 - Rentable event */
#define MHSI_API_EVENT_FLAGS_AUDIO_DESCRIPTION_AVAILABLE           (0X00010000U)    /*!< bit16 - Audio description available */
#define MHSI_API_EVENT_FLAGS_MULTIPLE_AUDIO_FORMATS_AVAILABLE      (0X00020000U)    /*!< bit17 - Multiple audio formats available */
#define MHSI_API_EVENT_FLAGS_COPY_PROTECTED                        (0X00040000U)    /*!< bit18 - Copy Protected */
#define MHSI_API_EVENT_FLAGS_FIRST_RUN                             (0X00200000U)    /*!< bit21 - First Run */
#define MHSI_API_EVENT_FLAGS_FREE_PREVIEW                          (0X00400000U)    /*!< bit22 - Free Preview */
#define MHSI_API_EVENT_FLAGS_OPERATOR_PROMOTED                     (0X00800000U)    /*!< bit23 - Operator Promoted */
#define MHSI_API_EVENT_FLAGS_CLICK_THROUGHS_AVAILABLE              (0x01000000U)    /*!< bit24 - Click Through(s) available */
#define MHSI_API_EVENT_FLAGS_CDVR_RECORDABLE                       (0x02000000U)    /*!< bit25 - cDVR Recordable */

/*!
 *  @} @skip mhsi_api_event_flags
 */

/*!
 *  @} @skip mhsi_general_definitions
 */

/*============================================================================*/
/*  General Typedefs and Enums                                                */
/*============================================================================*/

/*!
 *  @addtogroup mhsi_general_definitions
 *  @{
 */

/*!
 *  @ingroup mhsi_purchase_model_type
 *  @{
 */
/*! @brief  Definition of the Purchase Model Type. */
typedef uint32_t MHSI_API_PURCHASE_MODEL_TYPE;

/*! @brief  Definition of the Purchase Model Type OPPV. */
#define MHSI_API_PURCHASE_MODEL_TYPE_OPPV                               (0U)

/*! @brief  Definition of the Purchase Model Type IPPV. */
#define MHSI_API_PURCHASE_MODEL_TYPE_IPPV                               (1U)
/*!
 *  @} @skip mhsi_purchase_model_type
 */

/*!
 *  @brief  Flags representing some properties of an event.
 *          As of now not defined yet.
 */
typedef uint32_t MHSI_API_CONTENT_FLAGS;

/*! @brief  Content flag to signify if the content is a Series Master */
#define MHSI_API_CONTENT_FLAGS_SERIES_MASTER        (0x00000001U)

/*!
 *  @brief  This enumerates the Numeric Identifiers for the Group Type.
 *          Values of group types assigned are as per schema.
 */
#ifdef ENABLE_IBSI_SUPPORT
typedef enum MHSI_API_GROUP_TYPE_TAG
{
    MHSI_API_GROUP_TYPE_UNDEF = 0,
                        /*!< is used as lower limit to check request validity.*/
    MHSI_API_GROUP_TYPE_SERIES = 1,
                        /*!< Group Type Series.*/
    MHSI_API_GROUP_TYPE_PUSH = 2,
                        /*!< Group Type Push.*/
    /* Values beyond 2 are not defined as part of IBSI architecture. Following definitions are only to resolve compilation issues.*/
    MHSI_API_GROUP_TYPE_SPLITEVENT = 3,
                /*!< Group Type Split Event. */
    MHSI_API_GROUP_TYPE_SHOW = 8,
                /*!< Group Type Show. */
    MHSI_API_GROUP_TYPE_LASTVALUE = 255
                        /*! is used as upper limit to check request validity. */
}MHSI_API_GROUP_TYPE;
#else
typedef enum MHSI_API_GROUP_TYPE_TAG
{
    MHSI_API_GROUP_TYPE_UNDEF = -1,
                        /*!< is used as lower limit to check request validity.*/
    MHSI_API_GROUP_TYPE_SERIES = 0,
                        /*!< Group Type Series.*/
    MHSI_API_GROUP_TYPE_PUSH = 1,
                        /*!< Group Type Push.*/
    MHSI_API_GROUP_TYPE_PULL = 2,
                        /*!< Group Type Pull. */
    MHSI_API_GROUP_TYPE_SPLITEVENT = 3,
                        /*!< Group Type Split Event. */
    MHSI_API_GROUP_TYPE_SHOW = 8,
                        /*!< Group Type Show. */
    MHSI_API_GROUP_TYPE_LASTVALUE = 255
                        /*! is used as upper limit to check request validity. */
}MHSI_API_GROUP_TYPE;
#endif
/*!
 *  @brief Specifies whether Sub-genre field is containing valid value or not.
 */
typedef enum MHSI_API_SUBGENRE_STATUS_TAG
{
    MHSI_API_SUBGENRE_STATUS_UNDEF,
    MHSI_API_SUBGENRE_STATUS_INVALID,       /*!< Sub Genre contains invalid value */
    MHSI_API_SUBGENRE_STATUS_VALID,         /*!< Sub Genre contains valid value */
    MHSI_API_SUBGENRE_STATUS_LASTVALUE
} MHSI_API_SUBGENRE_STATUS;

/*!
 *  @brief Genre and Sub-genre filter.
 */
typedef struct MHSI_API_IN_PARAM_GENRE_TAG
{
    uint8_t genre;
        /*!< Genre */
    uint8_t sub_genre;
        /*!< Sub-Genre */
    MHSI_API_SUBGENRE_STATUS sub_genre_status;
        /*!< Determines whether @a sub_genre contains a valid value */
}MHSI_API_IN_PARAM_GENRE;

/*!
 *  @brief  Structure representing Start time filter.
 */
typedef struct MHSI_API_IN_PARAM_START_TIME_TAG
{
    uint32_t start_time;
                        /*!< Window start time */
    bool inclusive_start_time;
                        /*!< true to include events that start before the
                                        start time of window and end after the @a start_time
                                        and before the end time, false otherwise. */
}MHSI_API_IN_PARAM_START_TIME;


typedef struct MHSI_API_IN_PARAM_END_TIME_TAG
{
    uint32_t end_time;
                        /*!< Window end time */
    bool inclusive_end_time;
                        /*!< true to include events that start after the
                                        start time and before the @a end_time and end after
                                        the @a end_time, false otherwise. */
}MHSI_API_IN_PARAM_END_TIME;

typedef uint32_t MHSI_API_ALTERNATIVE_EVENT_TYPES;

#define MHSI_API_ALTERNATIVE_EVENT_TYPES_UNDEF        (0x00000000u) /*!< invalid type */
#define MHSI_API_ALTERNATIVE_EVENT_TYPES_SHARED       (0x00000001u) /*!< represents shared event */
#define MHSI_API_ALTERNATIVE_EVENT_TYPES_EQUIVALENT   (0x00000002u) /*!< represents equivalent event */
#define MHSI_API_ALTERNATIVE_EVENT_TYPES_ALTERNATE_SD (0x00000004u) /*!< represents alternative event having SD formatting */
#define MHSI_API_ALTERNATIVE_EVENT_TYPES_ALTERNATE_HD (0x00000008u) /*!< represents alternative event having HD formatting */
#define MHSI_API_ALTERNATIVE_EVENT_TYPES_ALTERNATE_3D (0x00000010u) /*!< represents alternative event having 3D formatting */
#define MHSI_API_ALTERNATIVE_EVENT_TYPES_ALL          (MHSI_API_ALTERNATIVE_EVENT_TYPES_SHARED |       \
                                                       MHSI_API_ALTERNATIVE_EVENT_TYPES_EQUIVALENT |   \
                                                       MHSI_API_ALTERNATIVE_EVENT_TYPES_ALTERNATE_SD | \
                                                       MHSI_API_ALTERNATIVE_EVENT_TYPES_ALTERNATE_HD | \
                                                       MHSI_API_ALTERNATIVE_EVENT_TYPES_ALTERNATE_3D )   /*!< represents all alternative types */

/*!
 *  @brief  Structure representing filter criteria for alternative events.
 */
typedef struct MHSI_API_IN_PARAM_ALTERNATIVE_TAG
{
    MHSI_API_ALTERNATIVE_EVENT_TYPES alternative_types_mask;
                        /*!< filter for type of related event */
} MHSI_API_IN_PARAM_ALTERNATIVE;

/*!
 *  @} @skip mhsi_general_definitions
 */


/* -------------------------------------------------------------------------- */
/* Input Criteria Definitions and Types                                       */
/* -------------------------------------------------------------------------- */

/*!
 *  @addtogroup mhsi_api_input_criteria_legacy
 *
 *  @{
 */

/*!
 *  @brief  This enumerates the various requests available to the caller.
 */
typedef enum MHSI_API_EVENT_REQUEST_TYPE_TAG
{
    /*! is used as lower limit to check request validity. */
    MHSI_API_EVENT_REQUEST_TYPE_UNDEF,
    /*! affords event extracation using given date,time.
        use input structure #MHSI_API_EVENT_INPUT_DATE_TIME,
        use output structure #MHSI_API_EVENT_INFO */
    MHSI_API_EVENT_REQUEST_BY_DATE_TIME,
    /*! affords event extracation using given event id.
        use input structure #MHSI_API_EVENT_INPUT_BY_EVENT_ID
        use output structure #MHSI_API_EVENT_INFO */
    MHSI_API_EVENT_REQUEST_BY_EVENT_ID,
    /*! affords event extraction using event id within time window
        use input structure #MHSI_API_EVENT_INPUT_BY_EVENT_ID_AND_TIME,
        use output structure #MHSI_API_EVENT_INFO */
    MHSI_API_EVENT_REQUEST_BY_EVENT_ID_AND_TIME,
    /*! affords content identifier extraction.
        use input structure #MHSI_API_EVENT_INPUT_CONTENT_ID,
        use output structure #MHSI_API_CONTENT_IDENTIFIER */
    MHSI_API_EVENT_REQUEST_GET_CONTENT_IDENTIFIER,
    /*! affords epg_info_bits extraction.
        use input structure #MHSI_API_EVENT_INPUT_EPG_INFO_BITS,
        use output structure #MHSI_API_EPG_INFO_BITS */
    MHSI_API_EVENT_REQUEST_GET_EPG_INFO_BITS,
    /*! affords purchase info extraction.
        use input structure #MHSI_API_EVENT_INPUT_PURCHASE_INFO,
        use output structure #MHSI_API_PURCHASE_INFO */
    MHSI_API_EVENT_REQUEST_GET_PURCHASE_INFO,
    /*! affords extraction of record and replay info.
        use input structure #MHSI_API_EVENT_INPUT_REC_REPLAY,
        use output structure #MHSI_API_REC_REPLAY */
    MHSI_API_EVENT_REQUEST_GET_REC_REPLAY_INFO,
    /*! affords Grid Window based event info extraction .
        use input structure #MHSI_API_EVENT_INPUT_GRID_WINDOW,
        use output structure #MHSI_API_GRID_EVENT_INFO */
    MHSI_API_EVENT_REQUEST_GET_GRID_WINDOW_EVENTS,
    /*! affords extended event info extraction.
        use input structure #MHSI_API_EVENT_INPUT_EXT_EVENT_INFO,
        use output structure #MHSI_API_EXT_EVENT_INFO */
    MHSI_API_EVENT_REQUEST_GET_EXT_EVENT_INFO,
     /*! affords event extracation using given event id.
        use input structure #MHSI_API_EVENT_INPUT_BY_EVENT_ID
        use output structure #MHSI_API_IBSI_EVENT_INFO */
    MHSI_API_IBSI_EVENT_REQUEST_BY_EVENT_ID,
    /*! is used as upper limit to check request validity. */
    MHSI_API_EVENT_REQUEST_TYPE_LASTVALUE
} MHSI_API_EVENT_REQUEST_TYPE;

/*!
 *  @brief  structure for MHSI_API_EVENT_REQUEST_BY_DATE_TIME
 */
typedef struct MHSI_API_EVENT_INPUT_DATE_TIME_TAG
{
    MHSI_API_SERVICE_REF service_ref;
            /*!< identifies the service by its service reference. */
#ifdef ENABLE_LP64_SUPPORT
	uintptr_t start_date_time;
#else
    uint32_t start_date_time;
#endif /* ENABLE_LP64_SUPPORT */
            /*!< Start date time in Epoch, to search from */
    uint8_t num_of_events;
            /*!< number of events required from given date time. */
}MHSI_API_EVENT_INPUT_DATE_TIME;

/*!
 *  @brief  structure for requesting MHSI_API_EVENT_REQUEST_BY_EVENT_ID
 */
typedef struct MHSI_API_EVENT_INPUT_BY_EVENT_ID_TAG
{
    MHSI_API_SERVICE_REF service_ref;
            /*!< identifies the service by its service reference. */
    uint16_t event_id;
            /*!< based on the request, may specify the event id for
                 event info extraction. */
}MHSI_API_EVENT_INPUT_BY_EVENT_ID;

/*!
 *  @brief  structure for request type
 *          #MHSI_API_EVENT_REQUEST_BY_EVENT_ID_AND_TIME
 */
typedef struct MHSI_API_EVENT_INPUT_BY_EVENT_ID_AND_TIME_TAG
{
    MHSI_API_SERVICE_REF service_ref;   /*!< service triplet */
    uint16_t event_id;                  /*!< event id of an event*/
    uint32_t window_start_time;         /*!< start time in epoch format */
    uint32_t window_end_time;           /*!< end time in epoch format */
}MHSI_API_EVENT_INPUT_BY_EVENT_ID_AND_TIME;

/*!
 * @brief  structure for
 * MHSI_API_EVENT_REQUEST_GET_CONTENT_IDENTIFIER
 */
typedef struct MHSI_API_EVENT_INPUT_CONTENT_ID_TAG
{
    MHSI_API_SERVICE_REF service_ref;
            /*!< identifies the service by its service reference. */

    uint16_t event_id;
            /*!< based on the request, may specify the event id for
                 event info extraction. */
}MHSI_API_EVENT_INPUT_CONTENT_ID;

/*!
 * @brief  structure for requesting
 * MHSI_API_EVENT_REQUEST_GET_EPG_INFO_BITS
 */
typedef struct MHSI_API_EVENT_INPUT_EPG_INFO_BITS_TAG
{
    MHSI_API_SERVICE_REF service_ref;
            /*!< identifies the service by its service reference. */

    uint16_t event_id;
            /*!< based on the request, may specify the event id for
                 event info extraction. */
}MHSI_API_EVENT_INPUT_EPG_INFO_BITS;

/*!
 * @brief  structure for
 * MHSI_API_EVENT_REQUEST_GET_PURCHASE_INFO
 */
typedef struct MHSI_API_EVENT_INPUT_PURCHASE_INFO_TAG
{
    MHSI_API_SERVICE_REF service_ref;
            /*!< identifies the service by its service reference. */

    uint16_t event_id;
            /*!< based on the request, may specify the event id for
                 event info extraction. */

    uint16_t currency_id; /*!< Currency id. */

}MHSI_API_EVENT_INPUT_PURCHASE_INFO;

/*!
 * @brief  structure for
 * MHSI_API_EVENT_REQUEST_GET_REC_REPLAY_INFO
 */
typedef struct MHSI_API_EVENT_INPUT_REC_REPLAY_TAG
{
    MHSI_API_SERVICE_REF service_ref;
            /*!< identifies the service by its service reference. */
    uint16_t event_id;
            /*!< based on the request, may specify the event id for
                 event info extraction. */
}MHSI_API_EVENT_INPUT_REC_REPLAY;

/*!
 * @brief  structure for
 * MHSI_API_EVENT_REQUEST_GET_GRID_WINDOW_EVENTS
 */
typedef struct MHSI_API_EVENT_INPUT_GRID_WINDOW_TAG
{
    MHSI_API_SERVICE_REF* service_ref;
                        /*!<  an array of service references */
    uint32_t win_start_time;
                        /*!< start time of the window specified in Epoch time.*/
    uint32_t win_end_time;
                        /*!< end time of the window specified in Epoch time.*/
    uint16_t max_no_of_events_per_service;
                        /*!< maximum number of events can fit in output buffer */
    uint8_t num_of_services;
                        /*!< given number of services */
}MHSI_API_EVENT_INPUT_GRID_WINDOW;

/*!
*  @brief  structure for request type
*          #MHSI_API_EVENT_REQUEST_GET_EXT_EVENT_INFO
*/
typedef struct MHSI_API_EVENT_INPUT_EXT_EVENT_INFO_TAG
{
    MHSI_API_SERVICE_REF service_ref;   /*!< service triplet */
    uint32_t start_date_time;           /*!< Start date time in Epoch, to search from */
    uint16_t event_id;                  /*!< event id of an event*/
}MHSI_API_EVENT_INPUT_EXT_EVENT_INFO;

/*!
 *  @brief  Structure to be used by Middleware to pass criteria to MHSI.
 */
typedef struct MHSI_API_EVENT_INPUT_CRITERIA_TAG
{
    MHSI_API_EVENT_REQUEST_TYPE request_type;
        /*!< type of request to fetch the events */
    uint32_t reserved;
        /*!< reserved for future use */
    union
    {
        MHSI_API_EVENT_INPUT_DATE_TIME *event_date_time;
            /*!< request based on date time */
        MHSI_API_EVENT_INPUT_BY_EVENT_ID *by_event_id;
            /*!< request based on event id */
        MHSI_API_EVENT_INPUT_BY_EVENT_ID_AND_TIME *evt_id_time;
            /*!< request based on event_id within definite time frame */
        MHSI_API_EVENT_INPUT_CONTENT_ID *content_id;
            /*!< request for content id */
        MHSI_API_EVENT_INPUT_EPG_INFO_BITS *epg_info_bits;
            /*!< request for epg_info_bits*/
        MHSI_API_EVENT_INPUT_PURCHASE_INFO *purchase_info;
            /*!< request for purchase info*/
        MHSI_API_EVENT_INPUT_REC_REPLAY* record_replay;
            /*!< request for record, replay info*/
        MHSI_API_EVENT_INPUT_GRID_WINDOW *grid_window;
            /*!< request for grid window events*/
        MHSI_API_EVENT_INPUT_EXT_EVENT_INFO *ext_event_info;
            /*!< request for extended event info*/
    }criteria;
        /*!< union holding different criteria structures, to be used in
             conjunction with request_type */
} MHSI_API_EVENT_INPUT_CRITERIA;

/*!
 *  @} @skip mhsi_api_input_criteria_legacy
 */

/* -------------------------------------------------------------------------- */
/* Event Output Definitions and Types                                         */
/* -------------------------------------------------------------------------- */

/*!
 *  @addtogroup mhsi_api_output_criteria_legacy
 *
 *  @{
 */

/*!
 *  @brief  structure representing title of an event.
            This structure is deprecated
 */
typedef struct ATTR_ALIGN MHSI_API_EVENT_TITLE_TAG
{
    char iso_lang_code[MHSI_API_ISO_LANG_CODE_LENGTH];
                                        /*!< ISO Language code, non-null terminated */
    char event_name[MHSI_MAX_EVT_NAME_LEN];
                                        /*!< event name */
    uint8_t event_name_length;          /*!< event name length */
}MHSI_API_EVENT_TITLE;

/*!
 *  @brief  structure representing event description of an event.
 */
typedef struct ATTR_ALIGN MHSI_API_EVENT_SYNOPSIS_TAG
{
    char iso_lang_code[MHSI_API_ISO_LANG_CODE_LENGTH];
                                        /*!< ISO Language code, non-null terminated */
    char event_description[MHSI_MAX_EVT_DESCR_LEN];
                                        /*!< event description */
    uint16_t event_description_length;  /*!< synopsis length */
}MHSI_API_EVENT_SYNOPSIS;

/*!
 *  @brief  Structure representing Parental Rating.
 */
typedef struct ATTR_ALIGN MHSI_API_PARENTAL_RATING_TAG
{
    uint8_t parental_rating;    /*!< parental rating of an event */
    char country_code[MHSI_API_ISO_COUNTRY_CODE_LENGTH];
                                /*!< country code that is associated with parental rating */
    bool is_adult;
                                /*!< true if its adult event else false */
}MHSI_API_PARENTAL_RATING;

/*!
 *  @brief  Result structure representing Purchase Information of an event.
 */
typedef struct MHSI_API_PRICE_INFO_TAG
{
    uint32_t currency_id;                                      /*!< Currency identifier representing region */
    uint8_t  currency_code[MHSI_API_ISO_CURRENCY_CODE_LENGTH]; /*!< ISO4217 currency code */
                                                               /*!< display price = mantissa * (10 ^ (exponent_delta - 4)) */
    uint32_t price_mantissa;                                   /*!< The mantissa of the price. */
    uint32_t price_exponent_delta;                             /*!< The exponent delta of the price. */
}MHSI_API_PRICE_INFO;

/*!
 *  @brief  Structure representing audio type and language of an event
 */
typedef struct ATTR_ALIGN MHSI_API_AUDIO_INFO_TAG
{
    MHSI_API_AUDIO_TYPE audio_value;    /*!< different values of audio formats */
    char language[MHSI_API_ISO_LANG_CODE_LENGTH];
                                        /*!< 3 byte ISO language code,
                                             not NULL terminated */
}MHSI_API_AUDIO_INFO;

/*!
 *  @brief  Structure representing subtitle type and language of an event
 */
typedef struct ATTR_ALIGN MHSI_API_SUBTITLE_INFO_TAG
{
    MHSI_API_SUBTITLE_TYPE subtitle_value;    /*!< different values of subtitle formats */
    char language[MHSI_API_ISO_LANG_CODE_LENGTH];
                                              /*!< 3 byte ISO language code,
                                                   not NULL terminated */
}MHSI_API_SUBTITLE_INFO;

/*!
 *  @brief  structure representing group information of an event.
 */
typedef struct MHSI_API_GROUP_INFO_TAG
{
    uint32_t group_id;                  /*!< Group id. */
    uint32_t group_expiration_time;     /*!< Expiration time for the group. */
    MHSI_API_GROUP_TYPE group_type;         /*!< Group type. */
}MHSI_API_GROUP_INFO;

/*!
 *  @brief  Event Info structure for Basic Event Info extraction
 *          & Grid Window based Event extraction.
 */
typedef struct MHSI_API_EVENT_INFO_TAG
{
    MHSI_API_SERVICE_REF sref;
                    /*!< Service triplets.*/
    ULONG start_date_time;
                    /*!< Epoch Start date time of sought event.*/
    uint32_t duration;
                    /*!< duration of the event.*/
    uint16_t event_id;
                    /*!< event identifier.*/
    uint8_t content_nibbles;
                    /*!< Byte to hold content nibbles. viz. event genre*/
    uint8_t user_nibbles;
                    /*!< Byte to hold user nibbles. viz. event content */
    uint8_t event_rating;
                    /*!< Byte to hold parental rating.*/
    char event_description[MHSI_MAX_EVT_DESCR_LEN];
                    /*!< Byte pointer to copy the event description. */
    uint16_t event_description_length;
                    /*!< Length of the event description. */
    char event_name[MHSI_MAX_EVT_NAME_LEN];
                    /*!< Byte pointer to copy the event name. */
    uint16_t event_name_length;
                    /*!< Length of the event name. */
    char default_event_name[MHSI_MAX_EVT_NAME_LEN];
                    /*!< Byte pointer to copy the default event name. */
    uint16_t default_event_name_length;
                    /*!< Length of the default event name. */
} MHSI_API_EVENT_INFO;

/*!
 *  @brief  Event Info structure for Basic Event Info extraction
 *          & Grid Window based Event extraction.
 */
typedef struct MHSI_API_IBSI_EVENT_INFO_TAG
{
    MHSI_API_SERVICE_REF sref;
                    /*!< Service triplets.*/
    ULONG start_date_time;
                    /*!< Epoch Start date time of sought event.*/
    uint32_t duration;
                    /*!< duration of the event.*/
    uint32_t event_id;
                    /*!< event identifier.*/
    uint32_t event_rating;
                    /*!< Byte to hold parental rating.*/
    uint32_t genre;
                    /*!< uint32 to hold event genre from IBSI */
    uint32_t sub_genre;
                    /*!< uint32 to hold event sub genre from IBSI */
    uint32_t flags;
                    /*!< uint32 to hold event flags from IBSI */
    uint32_t epg_info_bits;
                    /*!< uint32 to hold event epg info bits from IBSI */
    uint32_t content_id;
                    /*!< uint32 to hold rmd contentid of event from IBSI */
    uint32_t content_id_expiry_date;
                    /*!< uint32 to hold rmd content id expiry of event from IBSI */
    uint32_t group_type;
                    /*!< uint32 to hold rmd group type of event from IBSI */
    uint32_t group_id;
                    /*!< uint32 to hold rmd group id of event from IBSI */
    uint32_t group_id_expiry_date;
                    /*!< uint32 to hold rmd group id expiry of event from IBSI */
    char event_description[MHSI_MAX_EVT_DESCR_LEN];
                    /*!< Byte pointer to copy the event description. */
    uint16_t event_description_length;
                    /*!< Length of the event description. */
    char event_name[MHSI_MAX_EVT_NAME_LEN];
                    /*!< Byte pointer to copy the event name. */
    uint16_t event_name_length;
                    /*!< Length of the event name. */

    char *event_oppv;
                    /*!< byte to hold oppv json from IBSI */
    uint32_t event_oppv_length;
                    /*!< uint32_t to hold oppv string length from IBSI */
    char *event_project_specific_info;
                    /*!< byte to hold project specific info json from IBSI */
    uint32_t event_project_specific_info_length;
                    /*!< uint32_t to hold project specific info string length from IBSI */
} MHSI_API_IBSI_EVENT_INFO;
/*!
 *  @brief  Event Info structure for Grid Window based Event with CRID extraction.
 */
typedef struct MHSI_API_GRID_EVENT_INFO_TAG
{
    MHSI_API_SERVICE_REF sref;
                    /*!< Service triplets.*/
    ULONG start_date_time;
                    /*!< Epoch Start date time of sought event.*/
    uint32_t duration;
                    /*!< duration of the event.*/
    uint16_t event_id;
                    /*!< event identifier.*/
    uint8_t content_nibbles;
                    /*!< Byte to hold content nibbles. viz. event genre*/
    uint8_t user_nibbles;
                    /*!< Byte to hold user nibbles. viz. event content */
    uint8_t event_rating;
                    /*!< Byte to hold parental rating.*/
    char event_description[MHSI_MAX_EVT_DESCR_LEN];
                    /*!< Byte pointer to copy the event description. */
    uint16_t event_description_length;
                    /*!< Length of the event description. */
    char event_name[MHSI_MAX_EVT_NAME_LEN];
                    /*!< Byte pointer to copy the event name. */
    uint16_t event_name_length;
                    /*!< Length of the event name. */
    uint32_t program_id;
                    /*!< Unique program id. UPID */
    uint32_t program_expiration_time;
                    /*!< Expiration time for the program. */
    uint32_t group_id;
                    /*!< Group id. */
    uint32_t group_expiration_time;
                    /*!< Expiration time for the group. */
    uint8_t epg_info_bits;
                    /*!< box office classification
                         epg_info_bits is part of basic event info in IBSI schema. */

} MHSI_API_GRID_EVENT_INFO;

/*!
*  @brief  Structure for Extended Info extraction.
*/
typedef struct MHSI_API_EXT_EVENT_INFO_TAG
{
     uint32_t price;
                    /*!< oppv price. */
     uint32_t currency_id;
                    /*!< oppv currency_id. */
     int8_t unique_phone_identifier[MHSI_MAX_EVT_DESCR_LEN];
                    /* Phone number for oppv purchase */
     int8_t style_id[MHSI_MAX_EVT_DESCR_LEN];
                    /* Style ID :For example to use for event highlight */
     int8_t marketing_msg[MHSI_MAX_EVT_DESCR_LEN];
                    /*!< Marketing message */
     int8_t long_synopsis[MHSI_MAX_EXTENDED_EVENT_INFO_LENGTH];
                    /* Long synopsis */
     uint16_t marketing_msg_length;
                    /*!< Length of the Marketing message. */
     uint16_t long_synopsis_length;
                    /*!< Length of the Long synopsis. */
} MHSI_API_EXT_EVENT_INFO;

/*!
 *  @brief  Event Info structure for Content Identifier extraction.
 */
typedef struct MHSI_API_CONTENT_IDENTIFIER_TAG
{
    char* oppv_identifier;    /*!< Byte pointer to copy the content id. */
} MHSI_API_CONTENT_IDENTIFIER;

/*!
 *  @brief  Event Info structure for EPG_INFO_BITS extraction.
 */
typedef struct MHSI_API_EPG_INFO_BITS_TAG
{
    uint8_t epg_info_bits[4];  /*!< box office classification ,selective sync and go */
} MHSI_API_EPG_INFO_BITS;

/*!
 *  @brief  Event Info structure for Purchase Info extraction.
 */
typedef struct ATTR_ALIGN MHSI_API_PURCHASE_INFO_TAG
{
    MHSI_API_PURCHASE_MODEL_TYPE purchase_model;
                        /*!< Purchase model. */
    char currency_code[3];
                        /*!< 3 byte ISO 4217 Currency Code. Shall not be NULL terminated. */
    uint16_t price;
                        /*!< Price. */
} MHSI_API_PURCHASE_INFO;

/*!
 *  @brief  Event Info structure for Record Replay Info extraction.
 */
typedef struct MHSI_API_REC_REPLAY_TAG
{
    uint32_t record;    /*!< Record control. */
    uint32_t replay;    /*!< Replay control. */
} MHSI_API_REC_REPLAY;

/*!
 *  @brief  Structure to hold the event output based on requested type
 */
typedef struct MHSI_API_EVENT_OUTPUT_TAG
{
    uint8_t num_of_results;
            /*!< successful obtained events will be updated.*/
    uint32_t reserved;
            /*!< reserved for future use */
    union
    {
        MHSI_API_EVENT_INFO* event_info;
            /*!< Structure encapsulating the basic event information. */
        MHSI_API_GRID_EVENT_INFO* grid_event_info;
            /*!< Structure encapsulating the basic event information with crid. */
        MHSI_API_CONTENT_IDENTIFIER* content_identifier;
            /*!< Structure encapsulating the oppv content identifier and
                 collateral info. */
        MHSI_API_EPG_INFO_BITS* epg_info_bits;
            /*!< Structure encapsulating the epg_info_bits and collateral info.*/
        MHSI_API_PURCHASE_INFO* purchase_info;
            /*!< Structure encapsulating the price and collateral info.*/
        MHSI_API_REC_REPLAY* record_replay;
            /*!< Structure encapsulating the record, replay info.*/
        MHSI_API_EXT_EVENT_INFO* ext_event_info;
            /*!< Structure encapsulating the extended event info.*/
        MHSI_API_IBSI_EVENT_INFO* ibsi_event_info;
            /*!< Structure encapsulating the basic event information. */
    }elem;
        /*!< union holding different output structures, based on the
             request_type dictated in input_criteria */
} MHSI_API_EVENT_OUTPUT;

/*!
 *  @} @skip mhsi_api_output_criteria_legacy
 */

/*!
 *  @addtogroup mhsi_retrieve_group_info_legacy
 *
 *  @{
 */

/*!
 *  @brief  This enumerates the various requests for Group
 *          inforamtion extraction by the caller.
 */
typedef enum MHSI_API_GROUP_REQUEST_TYPE_TAG
{
    /*! is used as lower limit to check request validity. */
    MHSI_API_GROUP_REQUEST_TYPE_START,
    /*! extract group_type for an event, use #MHSI_API_GROUP_INPUT_CRID_INFO
        structure to pass input as filter*/
    MHSI_API_GROUP_REQUEST_GET_GROUP_TYPE,
    /*! extract CRID info for the given event. use #MHSI_API_GROUP_INPUT_CRID_INFO
        structure to pass input as filter*/
    MHSI_API_GROUP_REQUEST_GET_CRID_INFO,
    /*! extract event info based on CRID. */
    MHSI_API_GROUP_REQUEST_GET_EVENT_INFO_BY_CRID,
    /*! extract list of available groups for a given group type. */
    MHSI_API_GROUP_REQUEST_GET_LIST_OF_GRPS_FOR_GRP_TYPE,
    /* Extract group info from group.db */
    MHSI_API_GROUP_REQUEST_GET_IBSI_GROUP_INFO,
    /*! is used as upper limit to check request validity. */
    MHSI_API_GROUP_REQUEST_TYPE_END
}MHSI_API_GROUP_REQUEST_TYPE;

/*!
 *  @brief  This enumerates the alternatives available to the caller
 *          when event information is to be got on the basis of CRID.
 */
typedef enum MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_TAG
{
    /*! is used as lower limit to check request validity. */
    MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_UNDEF,
    /*! allows event info extraction based on group id and type. */
    MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_BY_GRP_ID,
    /*! allows event info extraction based on group id and type, program id. */
    MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_BY_GRP_AND_PROG_IDS,
    /*! is used as upper limit to check request validity. */
    MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_LASTVALUE
}MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE;

/*!
 *  @brief  This enumerates the filter type to set on time window
 *          when event information is to be got on the basis of CRID.
 */
typedef enum MHSI_API_FILTER_WINDOW_EVENTS_TAG
{
    MHSI_API_FILTER_WINDOW_EVENTS_UNDEF,
        /*!< to validate user input */

    MHSI_API_FILTER_WINDOW_EVENTS_SKIP_PRESENT_EVENT,
        /*!< skip the event if it spans window start time, if an event is
             starting exactly at the window start time it will still be
             included. */

    MHSI_API_FILTER_WINDOW_EVENTS_NO_FILTER,
        /*!< don't skip any event, include span events too :) */

    MHSI_API_FILTER_WINDOW_EVENTS_LASTVALUE
        /*!< to validate user input */
}MHSI_API_FILTER_WINDOW_EVENTS;

/*!
 * @brief   structure for request type
 *          #MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_BY_GRP_ID
 */
typedef struct MHSI_API_CRID_REQ_BY_GRP_ID_TAG
{
    uint32_t group_id;      /*!< group id */
}MHSI_API_CRID_REQ_BY_GRP_ID;

/*!
 * @brief   structure for request type
 *          #MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_BY_GRP_AND_PROG_IDS
 */
typedef struct MHSI_API_CRID_REQ_BY_GRP_AND_PROG_IDS_TAG
{
    uint32_t group_id;      /*!< group id */
    uint32_t program_id;    /*!< Unique Program ID */
}MHSI_API_CRID_REQ_BY_GRP_AND_PROG_IDS;


/*!
 * @brief   structure for request type
 *          #MHSI_API_GROUP_REQUEST_GET_CRID_INFO &
 *          #MHSI_API_GROUP_REQUEST_GET_GROUP_TYPE
 */
typedef struct MHSI_API_GROUP_INPUT_CRID_INFO_TAG
{
    MHSI_API_SERVICE_REF service_ref;
            /*!< identifies the service by its service reference. */

    uint16_t event_id;
            /*!< based on the request, may specify the event id for
                 event info extraction. */
}MHSI_API_GROUP_INPUT_CRID_INFO;

typedef struct MHSI_API_IBSI_GROUP_INPUT_GROUP_INFO_TAG
{
    uint16_t group_id;
    uint16_t  parent_group_id;
    char  group_name[MHSI_MAX_EVT_NAME_LEN];
    char  media_url[MHSI_MAX_SIGNUP_MEDIA_URL_LENGTH];
}MHSI_API_GROUP_INPUT_IBSI_GROUP_INFO;

/*!
 * @brief   structure for request type
 *          #MHSI_API_GROUP_REQUEST_GET_EVENT_INFO_BY_CRID
 */
typedef struct MHSI_API_INPUT_GROUP_INFO_BY_CRID_TAG
{
    MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE selection;
        /*!< selection based on GID or combination with GID & UPID */
    MHSI_API_FILTER_WINDOW_EVENTS event_filter;
        /*!< filter type to set on time window for obtaining events */
    uint32_t start_time;
            /*!< list of events starting from this time, if not required to be
                 set to '0' */
    uint32_t end_time;
            /*!< list of events upto this time, if not required to be set to 0 */
    uint16_t start_index;
            /*!< index from which events shall be retreived, index shall be
                 tracked by client */
    uint8_t num_of_events;
            /*!< no. of events to retrieve from the given start_index */
    union
    {
        MHSI_API_CRID_REQ_BY_GRP_ID* req_by_grp_id;
            /*!< if selection is based on GID,
                    @see #MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE */
        MHSI_API_CRID_REQ_BY_GRP_AND_PROG_IDS* req_by_grp_and_prog_ids;
            /*!< if selection is based on combination with GID & UPID,
                    @see #MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE */
    }element; /*!< based on the request, to choose which structure to fill. */
}MHSI_API_INPUT_GROUP_INFO_BY_CRID;

/*!
 * @brief  structure for
 * MHSI_API_GROUP_REQUEST_GET_LIST_OF_GRPS_FOR_GRP_TYPE
 */
 typedef struct MHSI_API_INPUT_GRP_LIST_FOR_GRP_TYPE_TAG
{
    uint16_t start_index;
                    /*!< request num_of_groups GIDs from this index,
                         index to be tracked by the client, i.e., further
                         requests should follow previous value */

    MHSI_API_GROUP_TYPE group_type;
                    /*!< type of the group. Series, PUSH, etc */

    uint8_t num_of_groups;
                    /*!< number of groups requested to be retrieved */
}MHSI_API_INPUT_GRP_LIST_FOR_GRP_TYPE;

/*!
 *  @brief  Structure to be used by Middleware to pass group criteria to MHSI.
 */
typedef struct MHSI_API_GROUP_INPUT_CRITERIA_TAG
{
    MHSI_API_GROUP_REQUEST_TYPE request_type;
        /*!< type of request to fetch the group information */
    uint32_t reserved;
        /*!< reserved for future use */
    union
    {
        MHSI_API_GROUP_INPUT_CRID_INFO *crid_info;
            /*!< request for CRID info for the given event*/
        MHSI_API_GROUP_INPUT_IBSI_GROUP_INFO *group_info;
            /*!< request for group info for given group id, from group db*/
        MHSI_API_INPUT_GROUP_INFO_BY_CRID *info_by_crid;
            /*!< request for event info by CRID */
        MHSI_API_INPUT_GRP_LIST_FOR_GRP_TYPE* group_type;
            /*!< request for list of groups of a particular group type. */
    }criteria;
        /*!< union holding different criteria structures, to be used in
             conjunction with request_type */
}MHSI_API_GROUP_INPUT_CRITERIA;

/*!
 *  @} @skip mhsi_retrieve_group_info_legacy
 */

/* -------------------------------------------------------------------------- */
/* Group Output Definitions and Types                                         */
/* -------------------------------------------------------------------------- */

/*!
 *  @addtogroup mhsi_retrieve_group_info_legacy
 *
 *  @{
 */

/*!
 *  @brief  Structure to hold GROUP TYPE information of an event.
 */
typedef struct MHSI_API_GROUP_TYPE_INFO_TAG
{
    MHSI_API_GROUP_TYPE group_type[MHSI_MAX_GROUP_MEMBERSHIP];
                                    /*!< type of the group. Series, PUSH, etc */
    uint32_t group_id[MHSI_MAX_GROUP_MEMBERSHIP];
                                    /*!< Group id. */
}MHSI_API_GROUP_TYPE_INFO;

/*!
 *  @brief  Structure holding CRID information of a program.
 */
typedef struct MHSI_API_CRID_INFO_TAG
{
    uint32_t program_id;               /*!< Unique program id. */
    uint32_t program_expiration_time;  /*!< Expiration time for the program. */
    uint8_t num_of_groups;             /*!< number of groups the event belongs.*/
    MHSI_API_GROUP_INFO group_info[MHSI_MAX_GROUP_MEMBERSHIP];
                            /*!< Info pertaining to the program's groups */
} MHSI_API_CRID_INFO;

/*!
 *  @brief  Event Info structure for CRID extraction.
 */
typedef struct MHSI_API_CRID_AND_EVENT_INFO_TAG
{
    MHSI_API_SERVICE_REF serv_ref;      /*!< Service Triplet */
    uint32_t program_id;                /*!< Unique program id. UPID */
    uint32_t program_expiration_time;   /*!< Expiration time for the program. */
    uint32_t group_id;                  /*!< Group id. */
    uint32_t group_expiration_time;     /*!< Expiration time for the group. */
    ULONG start_date_time;           /*!< Epoch Start date time of sought event.*/
    uint32_t duration;                  /*!< duration of the event.*/
    uint16_t event_id;                  /*!< event identifier.*/
    MHSI_API_GROUP_TYPE group_type;     /*!< Group type (Series, PUSH, PULL). */
    uint8_t content_nibbles;            /*!< Byte to hold content nibbles. viz. event_genre */
    uint8_t user_nibbles;               /*!< Byte to hold user nibbles. viz. event_content */
    uint8_t event_rating;               /*!< Byte to hold parental rating.*/
    char event_name[MHSI_MAX_EVT_NAME_LEN];
                                        /*!< Byte pointer to copy the event name. */
    uint16_t event_name_length;         /*!< Length of the event name. */
} MHSI_API_CRID_AND_EVENT_INFO;

/*!
 *  @brief  Structure to hold the group information based on requested type
 */
typedef struct MHSI_API_GROUP_OUTPUT_TAG
{
    uint8_t num_of_results;
            /*!< successful obtained results will be updated.*/
    uint32_t reserved;
            /*!< reserved for future use */
    union
    {
        MHSI_API_GROUP_TYPE_INFO *group_type_info;
            /*!< Structure encapsulating group_type information. Helpful to know
                 the group_type of an event quickly */
        MHSI_API_CRID_INFO* crid_info;
            /*!< Structure encapsulating the CRID info.*/
        MHSI_API_GROUP_INPUT_IBSI_GROUP_INFO *group_info;
            /*!< Structure encapsulating the group/series level info.*/
        MHSI_API_CRID_AND_EVENT_INFO* by_crid_info;
            /*!< Structure encapsulating the CRID and event info.*/
        MHSI_API_GROUP_INFO* list_of_grps;
            /*!< Structure encapsulating group_type, group_id and expiry. */
    }elem;
        /*!< union holding different output structures, based on the
             request_type dictated in input_criteria */
}MHSI_API_GROUP_OUTPUT;

/*!
 *  @} @skip mhsi_retrieve_group_info_legacy
 */

/*============================================================================*/
/*  MHSI_API_GetEventInformation() Definitions and Types                      */
/*============================================================================*/
/*!
 *  @addtogroup mhsi_legacy_api_functionality
 *
 *  @{
 */

/******************************************************************************
 *  Function Name : MHSI_API_GetEventInformation
 *****************************************************************************/
 /*!
 *  @brief              This interface will fetch the events from the database
 *                      based on the given type of request.
 *
 *  @param[in]          input_criteria - various input conditions to
 *                           request events
 *  @param[out]         output_event - output holding the event information
 *                          for the respective request type.
 *
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - Information not found.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetEventInformation(
                        const MHSI_API_EVENT_INPUT_CRITERIA* input_criteria,
                        MHSI_API_EVENT_OUTPUT* output_event);

/*!
 *  @} @skip mhsi_legacy_api_functionality
 */

/*============================================================================*/
/*  MHSI_API_GetGroupInformation() Definitions and Types                      */
/*============================================================================*/
/*!
 *  @addtogroup mhsi_retrieve_group_info_legacy
 *
 *  @{
 */

/******************************************************************************
 *  Function Name : MHSI_API_GetGroupInformation
 *****************************************************************************/
 /*!
 *  @brief              This interface will fetch the group information from
 *                      the database based on the given type of request.
 *
 *  @param[in]          input_criteria - various input conditions to
 *                                       request group information.
 *  @param[out]         output - Group information for the respective
 *                               request type.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - Information not found.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetGroupInformation(
                        const MHSI_API_GROUP_INPUT_CRITERIA* input_criteria,
                        MHSI_API_GROUP_OUTPUT* output);

/*!
 *  @} @skip mhsi_retrieve_group_info_legacy
 */


#ifdef __cplusplus
}
#endif

#endif /* __INC_API_MHSI_EVENT__ */


