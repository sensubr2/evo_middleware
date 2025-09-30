/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/**
  * @if STANDALONE_ICD
  * @mainpage CMDC ICD Main Page
  * @par CMDC APIs
  * -@ref CMDC
  * @endif
*/

#ifndef _CMDC_API_PB_H
#define _CMDC_API_PB_H

#include <stdint.h>
#include <stdbool.h>
#include <nds/xstd.h>

#include "system_common.h"
#include "systemstring.h"
#include "systemlang.h"
#include "systemtime.h"
#include "systemlocator.h"

#include "cmdc_api_common.h"
#include "cmdc_property.h"
#include "cmdc_filter_sort.h"
#include "cmdc_api_util.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup CMDC   CMDC: CMDC APIs
 *@addtogroup CMDC
 *@{
 *
 *  @defgroup CMDC_API_PB           CMDC_API_PB Class
 *  @defgroup CMDC_Filter_Sort      CMDC_Filter_Sort Class
 *  @defgroup CMDC_Property         CMDC_Property class
 *  @defgroup CMDC_Util_APIs        CMDC_Utility Class
 *
 *  @ingroup  CMDC
 *@}
*/


/**
    @addtogroup  CMDC_API_PB

    @par Overview
    A library to handle Content Metadata request and response.


    @par Usage
    Ensure that you call CMDC_API_PB_Init() before any of the other methods in this interface.
    CMDC_API_Register_Client() needs to be called by each client to register themselves with
    CMDC client before making any CMDC request
 * @{
*/


/** @brief Localization information structure used by the clients who are using parambag interfaces of CMDC
*/
typedef struct
{
    uint8_t     country;        /*!< @brief Country is an Integer [0..254]*/
    uint8_t     province;       /*!< @brief Province is an Integer [0..254]*/
    uint16_t    city;           /*!< @brief City is an Integer [0..65534]*/
    uint16_t    network_id;     /*!< @brief Network id is an Integer [0..65534]*/
    uint32_t    catalogue_id;   /*!< @brief CatalogueID id is an Integer [1..65534]. #CMDC_API_CATALOG_ID_UNDEFINED  is used  if catalogue_Id is not present*/
    uint8_t     *regionID;      /*!< @brief Region ID. Null terminated String. */
}CMDC_API_PB_Localization_Info_t;


/*!
 * @brief
 * Device Property Params
 */
typedef enum
{
    CMDC_API_DEVICE_PROPERTY_UNDEF,                     /*!< @brief Undefined value */
    CMDC_API_DEVICE_PROPERTY_S_LOCATION_ID,             /*!< @brief Location Id - String*/
    CMDC_API_DEVICE_PROPERTY_S_DEVICE_TYPE,             /*!< @brief Device Id - String*/
    CMDC_API_DEVICE_PROPERTY_I_RANDOMIZE_MIN_VALUE,     /*!< @brief Randomize parameters. Min timeout - Int*/
    CMDC_API_DEVICE_PROPERTY_I_RANDOMIZE_MAX_VALUE,     /*!< @brief Randomize parameters. Max timeout - Int*/
    CMDC_API_DEVICE_PROPERTY_S_COUNTRY_CODE,            /*!< @brief 3-character country code, this need to be used with CMDC calls requiring &locale argument */
    CMDC_API_DEVICE_PROPERTY_S_VERSION_CODE,            /*!< @brief Version code of the device - String*/
    CMDC_API_DEVICE_PROPERTY_S_HOST_HTTP_HEADER,        /*!< @brief Change Default HTTP Host Header*/
    CMDC_API_DEVICE_PROPERTY_S_STB_SMART_CARD_ID,       /*!< @brief Smart Card ID --  String */
    CMDC_API_DEVICE_PROPERTY_S_STB_ID,                  /*!< @brief STB ID --- String */
    CMDC_API_DEVICE_PROPERTY_S_STB_VERSION,             /*!< @brief STB Version -- String */
    CMDC_API_DEVICE_PROPERTY_S_STB_MODEL,               /*!< @brief STB Model -- String */
    CMDC_API_DEVICE_PROPERTY_LAST                       /*!< @brief Last Property type */
}CMDC_API_DeviceProperty_t;

/*!
 * @brief
 * this should be used to set the values for device properties
 */
typedef union
{
    CMDC_API_Boolean_Type_t *bool_values;        /*!< @brief Array of Boolean values */
    uint32_t                *int_values;         /*!< @brief Array of Integer[<=32] values */
    SYSTEMSTRING_Handle     *str_handles;        /*!< @brief Array of string values. Note: CMDC-C will clone the string for its use */
    SYSTEMLOCATOR_Handle    *sysloc_handles;     /*!< @brief Array of System locator values */
    SYSTEMLANG_ISO639       *syslang_values;     /*!< @brief Array of System lang values */
    SYSTEMTIME_TIMEDATE     *time_values;        /*!< @brief Array of System Time values */
    xint64_t                *int64_values;       /*!< @brief Array of Integer[64] values */
}CMDC_API_DevicePropertyValue_t;


/*!
 * @brief
 * this should be used to configure the device info to CMDC
 */
typedef struct
{
   CMDC_API_DeviceProperty_t         cmdc_device_property_id;           /*!< @brief Device property id to represent the type of property. Also it represents the data type of its own. */
   uint32_t                          num_of_device_property_values;     /*!< @brief Number of device property values  */
   CMDC_API_DevicePropertyValue_t    cmdc_device_property_value;        /*!< @brief List of device property values */
}CMDC_API_DeviceInfo_t;


/*!
 * @brief
 * this should be used to configure the resolution for different media types
 */
typedef struct cmdc_default_media_resolution
{
    uint32_t mediaHeight;
    uint32_t mediaWidth;
}Cmdc_Default_Media_Resolution_t;

typedef enum
{
    CMDC_SERVER_STATUS_UNDEF = 0,
    CMDC_SERVER_STATUS_RUNNING,  /*!< @brief value used to show the cmdc server is running */
    CMDC_SERVER_STATUS_ERROR     /*!< @brief value used to show the cmdc server is not running*/
}CMDC_API_Server_Status_t;

/**  @brief INVALID values for the CMDC interfaces
 */

#define CMDC_API_INVALID_HANDLE                             0xFFFFFFFFU /*!< @brief invalid handle */
#define CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE         0x0U

/***********************************************
************* CMDC Client API Resources**********
************************************************/

/** @brief Undefined enum value
*/
#define CMDC_API_PB_UNDEFINED_VALUE                     (0U)   /*!< @brief Undefined value */

/** @brief Media type enum
*/

#define CMDC_API_PB_MEDIA_TYPE_UNDEF                    (CMDC_API_PB_UNDEFINED_VALUE)   /*!< @brief Undefined value */
#define CMDC_API_PB_MEDIA_TYPE_POSTER                   (1U)   /*!< @brief Poster image type */
#define CMDC_API_PB_MEDIA_TYPE_TRAILER                  (2U)   /*!< @brief Trailer type , Marketing Video*/
#define CMDC_API_PB_MEDIA_TYPE_BOX_COVER                (3U)   /*!< @brief Box Cover type */
#define CMDC_API_PB_MEDIA_TYPE_THUMBNAIL                (4U)   /*!< @brief Thumbnail type */
#define CMDC_API_PB_MEDIA_TYPE_BARKER_CHANNEL           (5U)   /*!< @brief Barker channel */
#define CMDC_API_PB_MEDIA_TYPE_HELP_VIDEO               (6U)   /*!< @brief Help Video */
#define CMDC_API_PB_MEDIA_TYPE_THEATRE                  (7U)   /*!< @brief Theatre Poster */
#define CMDC_API_PB_MEDIA_TYPE_PROVIDER_LOGO            (8U)   /*!< @brief Provider logo*/
#define CMDC_API_PB_MEDIA_TYPE_LOGO                     (9U)   /*!< @brief Service or classification term logo */
#define CMDC_API_PB_MEDIA_TYPE_LOGO_HIGHLIGHTED         (10U)  /*!< @brief Service or classification term logo highlighted */
#define CMDC_API_PB_MEDIA_TYPE_ARR                      (11U)  /*!< @brief classification term Automatic Recommended Recording */
#define CMDC_API_PB_MEDIA_TYPE_SVOD                     (12U)  /*!< @brief SVOD Classification Media */
#define CMDC_API_PB_MEDIA_TYPE_TSTV                     (13U)  /*!< @brief TSTV Channel Logo */
#define CMDC_API_PB_MEDIA_TYPE_BILL_BOARD               (14U)  /*!< @brief VOD clickable EPG banner */
#define CMDC_API_PB_MEDIA_TYPE_TITLE_POSTER             (15U)  /*!< @brief Title Poster */
#define CMDC_API_PB_MEDIA_TYPE_LAST                     (16U)  /*!< @brief Last value */


/**  @brief Different Classification types
*/

#define CMDC_API_PB_CLASSIFICATION_TYPE_UNDEF                           (CMDC_API_PB_UNDEFINED_VALUE)      /*!< @brief Undefined value */
#define CMDC_API_PB_CLASSIFICATION_TYPE_GENRE                           (1U)      /*!< @brief Classification type genre */
#define CMDC_API_PB_CLASSIFICATION_TYPE_CONTENT_TYPE                    (2U)      /*!< @brief Classification type Content type */
#define CMDC_API_PB_CLASSIFICATION_TYPE_CREDITS                         (3U)      /*!< @brief Classification type Credits */
#define CMDC_API_PB_CLASSIFICATION_TYPE_RANKING                         (4U)      /*!< @brief Classification type Ranking */
#define CMDC_API_PB_CLASSIFICATION_TYPE_PARENTAL_RATING                 (5U)      /*!< @brief Classification type Parental rating */
#define CMDC_API_PB_CLASSIFICATION_TYPE_LABEL                           (6U)      /*!< @brief Classification type label */
#define CMDC_API_PB_CLASSIFICATION_TYPE_A_TO_Z                          (7U)      /*!< @brief Classification type A to Z - Alpha */
#define CMDC_API_PB_CLASSIFICATION_TYPE_MEDIA                           (8U)      /*!< @brief Classification type Media */
#define CMDC_API_PB_CLASSIFICATION_TYPE_RANK                            (9U)      /*!< @brief Classification type Rank */
#define CMDC_API_PB_CLASSIFICATION_TYPE_EDITORIALLY_CONTROLLED          (10U)     /*!< @brief Classification type editorially controlled */
#define CMDC_API_PB_CLASSIFICATION_TYPE_BUTTON                          (11U)     /*!< @brief Classification type Button */
#define CMDC_API_PB_CLASSIFICATION_TYPE_LISTING                         (12U)     /*!< @brief Classification type Listing */
#define CMDC_API_PB_CLASSIFICATION_TYPE_PROVIDER_GROUP                  (13U)     /*!< @brief Classification type Provider Group */
#define CMDC_API_PB_CLASSIFICATION_TYPE_ASK_PARENT                      (14U)     /*!< @brief Classification type ask parent */
#define CMDC_API_PB_CLASSIFICATION_TYPE_CATCHUP_TV_SOURCE               (16U)     /*!< @brief Classification type Catch Up Tv Source */
#define CMDC_API_PB_CLASSIFICATION_TYPE_RECOMMENDATIONS                 (20U)     /*!< @brief Classification type recommendations */
#define CMDC_API_PB_CLASSIFICATION_TYPE_BARKER                          (21U)     /*!< @brief Classification type barker */
#define CMDC_API_PB_CLASSIFICATION_TYPE_PROMOTIONS                      (22U)     /*!< @brief Classification type promotions */
#define CMDC_API_PB_CLASSIFICATION_TYPE_PERSONALISED_RECOMMENDATION     (23U)     /*!< @brief Classification type personalised recommendation */
#define CMDC_API_PB_CLASSIFICATION_TYPE_FILTER                          (24U)     /*!< @brief Classification type filter*/
#define CMDC_API_PB_CLASSIFICATION_TYPE_ENTITLED_CLICK_THROUGH          (30U)     /*!< @brief Classification type Entitled Click Through */
#define CMDC_API_PB_CLASSIFICATION_TYPE_UNENTITLED_CLICK_THROUGH        (31U)     /*!< @brief Classification type Unentitled Click Through */
#define CMDC_API_PB_CLASSIFICATION_TYPE_RESTART_CONTENT                 (32U)     /*!< @brief Classification type Restart Content */
#define CMDC_API_PB_CLASSIFICATION_TYPE_CATCHUP_CONTENT                 (33U)     /*!< @brief Classification type Catchup Content */
#define CMDC_API_PB_CLASSIFICATION_TYPE_OPERATOR_50                     (50U)     /*!< @brief Classification type Operator 50 */
#define CMDC_API_PB_CLASSIFICATION_TYPE_OPERATOR_51                     (51U)     /*!< @brief Classification type Operator 51 */
#define CMDC_API_PB_CLASSIFICATION_TYPE_OPERATOR_56                     (56U)     /*!< @brief Classification type Operator 56 */
#define CMDC_API_PB_CLASSIFICATION_TYPE_OPERATOR_57                     (57U)     /*!< @brief Classification type Operator 57 */
#define CMDC_API_PB_CLASSIFICATION_TYPE_OPERATOR_80                     (80U)     /*!< @brief Classification type Operator 80 */
#define CMDC_API_PB_CLASSIFICATION_TYPE_OPERATOR_90                     (90U)     /*!< @brief Classification type Operator 90 */
#define CMDC_API_PB_CLASSIFICATION_TYPE_OPERATOR_91                     (91U)     /*!< @brief Classification type Operator 91 */
#define CMDC_API_PB_CLASSIFICATION_TYPE_OPERATOR_92                     (92U)     /*!< @brief Classification type Operator 92 */
#define CMDC_API_PB_CLASSIFICATION_TYPE_OPERATOR_93                     (93U)     /*!< @brief Classification type Operator 93 */
#define CMDC_API_PB_CLASSIFICATION_TYPE_OPERATOR_94                     (94U)     /*!< @brief Classification type Operator 94 */
#define CMDC_API_PB_CLASSIFICATION_TYPE_OPERATOR_95                     (95U)     /*!< @brief Classification type Operator 95 */
#define CMDC_API_PB_CLASSIFICATION_TYPE_OPERATOR_96                     (96U)     /*!< @brief Classification type Operator 96 */
#define CMDC_API_PB_CLASSIFICATION_TYPE_LAST                            (1000U)   /*!< @brief Last value */

/**  @brief Classification Root type
*/

#define CMDC_API_PB_CLASSIFICATION_ROOT_TYPE_UNDEF          (CMDC_API_PB_UNDEFINED_VALUE)         /*!< @brief Undefined value */
#define CMDC_API_PB_CLASSIFICATION_ROOT_TYPE_STORE          (1U)         /*!< @brief Classification root type store */
#define CMDC_API_PB_CLASSIFICATION_ROOT_TYPE_POPULAR        (2U)         /*!< @brief Classification root type popular */
#define CMDC_API_PB_CLASSIFICATION_ROOT_TYPE_LAST           (3U)         /*!< @brief Last value */

/** @brief Different content types */

#define CMDC_API_PB_CONTENT_TYPE_UNDEF                        (CMDC_API_PB_UNDEFINED_VALUE)    /*!< @brief Undefined value */
#define CMDC_API_PB_CONTENT_TYPE_INSTANCE                     (1U)    /*!< @brief Content type is Instance */
#define CMDC_API_PB_CONTENT_TYPE_GROUP                        (2U)    /*!< @brief Content type is Group */
#define CMDC_API_PB_CONTENT_TYPE_COLLAPSED_INSTANCE           (3U)    /*!< @brief Content type is Collapsed instance */
#define CMDC_API_PB_CONTENT_TYPE_LAST                         (4U)    /*!< @brief Last value */

/**  @brief Different Content source types
*/

#define CMDC_API_PB_CONTENT_SOURCE_UNDEF          (CMDC_API_PB_UNDEFINED_VALUE)       /*!< @brief Undefined value */
#define CMDC_API_PB_CONTENT_SOURCE_VOD            (0x1U)     /*!< @brief Content source is VOD */
#define CMDC_API_PB_CONTENT_SOURCE_LTV            (0x2U)     /*!< @brief Content source is Local TV */
#define CMDC_API_PB_CONTENT_SOURCE_WIDGET         (0x4U)     /*!< @brief Content source is Widget */
#define CMDC_API_PB_CONTENT_SOURCE_PDL            (0x8U)     /*!< @brief Content source is PDL */
#define CMDC_API_PB_CONTENT_SOURCE_XPUSH          (0x10U)    /*!< @brief Content source is XPUSH */
#define CMDC_API_PB_CONTENT_SOURCE_PVR            (0x20U)    /*!< @brief Content source is User recorded */
#define CMDC_API_PB_CONTENT_SOURCE_HN             (0x40U)    /*!< @brief Content source is Home Network Deprecated */
#define CMDC_API_PB_CONTENT_SOURCE_GROUP          (0x80U)    /*!< @brief Content source is Group content */
#define CMDC_API_PB_CONTENT_SOURCE_LAST           (0x100U)   /*!< @brief Last value */

/** @brief Different content group types */

#define CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF           (CMDC_API_PB_UNDEFINED_VALUE)      /*!< @brief Undefined valu */
#define CMDC_API_PB_CONTENT_GROUP_TYPE_SHOW            (1U)      /*!< @brief Indicates this content belongs to group Show */
#define CMDC_API_PB_CONTENT_GROUP_TYPE_SERIES          (2U)      /*!< @brief Indicates this content belongs to a Series */
#define CMDC_API_PB_CONTENT_GROUP_TYPE_PRESENTATION    (3U)      /*!< @brief Indicates this content belongs to a group Presentaion */
#define CMDC_API_PB_CONTENT_GROUP_TYPE_PUSH            (4U)      /*!< @brief Indicates this content belongs to a Push */
#define CMDC_API_PB_CONTENT_GROUP_TYPE_LAST            (5U)      /*!< @brief Last valu */

/** @brief Different content group categories */

#define CMDC_API_PB_CONTENT_GROUP_CATEGORY_UNDEF            (CMDC_API_PB_UNDEFINED_VALUE)        /*!< @brief Undefined value */
#define CMDC_API_PB_CONTENT_GROUP_CATEGORY_PUSH             (1U)        /*!< @brief Indicates this content belongs to Push category */
#define CMDC_API_PB_CONTENT_GROUP_CATEGORY_PULL             (2U)        /*!< @brief Indicates this content belongs to a Pull category */
#define CMDC_API_PB_CONTENT_GROUP_CATEGORY_COLLECTION       (3U)        /*!< @brief Indicates this content belongs to a Collection category */
#define CMDC_API_PB_CONTENT_GROUP_CATEGORY_SERIES           (4U)        /*!< @brief Indicates this content belongs to a Series category */
#define CMDC_API_PB_CONTENT_GROUP_CATEGORY_LAST             (5U)        /*!< @brief Last value */

/** @brief Aspect ratios
*/

#define CMDC_API_PB_ASPECT_RATIO_UNDEF          (CMDC_API_PB_UNDEFINED_VALUE)   /*!< @brief Undefined value */
#define CMDC_API_PB_ASPECT_RATIO_4_3            (0x1U)   /*!< @brief Indicates aspect ratio is 4:3 */
#define CMDC_API_PB_ASPECT_RATIO_16_9           (0x2U)   /*!< @brief Indicates aspect ratio is 16:9 */
#define CMDC_API_PB_ASPECT_RATIO_LAST           (0x3U)   /*!< @brief Last value */

/** @brief Audio types
*/

#define CMDC_API_PB_AUDIO_TYPE_UNDEF                   (CMDC_API_PB_UNDEFINED_VALUE)           /*!< @brief Undefined value */
#define CMDC_API_PB_AUDIO_TYPE_NO_SOUND                (0x1U)         /*!< @brief Indicates audio has No sound */
#define CMDC_API_PB_AUDIO_TYPE_MONO                    (0x2U)         /*!< @brief Indicates audio type is Mono */
#define CMDC_API_PB_AUDIO_TYPE_STEREO                  (0x4U)         /*!< @brief Indicates audio type is Stereo */
#define CMDC_API_PB_AUDIO_TYPE_SURROUND                (0x8U)         /*!< @brief Indicates audio type is Surround */
#define CMDC_API_PB_AUDIO_TYPE_DOLBY_DIGITAL           (0x10U)        /*!< @brief Indicates audio type is Dolby digital */
#define CMDC_API_PB_AUDIO_TYPE_DOLBY_PROLOGIC          (0x20U)        /*!< @brief Indicates audio type is Prologic */
#define CMDC_API_PB_AUDIO_TYPE_MOVIE_THEATRE           (0x40U)        /*!< @brief Indicates audio type is Movie theatre */
#define CMDC_API_PB_AUDIO_TYPE_DOLBY_DIGITAL_PLUS      (0x80U)        /*!< @brief Indicates audio type is Dolby digital Plus */
#define CMDC_API_PB_AUDIO_TYPE_LAST                    (0U)           /*!< @brief Last value */

/**  @brief Different Content filter video format types
*/

#define CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF                 (CMDC_API_PB_UNDEFINED_VALUE)       /*!< @brief Undefined value*/
#define CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD                    (0x1U)       /*!< @brief Indicates Video is in SD format */
#define CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD                    (0x2U)       /*!< @brief Indicates Video is in HD format */
#define CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D                    (0x4U)       /*!< @brief Indicates Video is in 3D format */
#define CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_4K                (0x8U)       /*!< @brief Indicates Video is in UHD 4K format */
#define CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10             (0x10U)      /*!< @brief Indicates Video is in UHD HDR10 format */
#define CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10_PLUS        (0x20U)      /*!< @brief Indicates Video is in UHD HDR10+ format */
#define CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HLG               (0x40U)      /*!< @brief Indicates Video is in UHD HLG format */
#define CMDC_API_PB_CONTENT_VIDEO_FORMAT_LAST                  (0x0U)       /*!< @brief Last value */

/** @brief Copy protection types
*/
#define CMDC_API_PB_COPY_PROTECTION_TYPE_UNDEF                (CMDC_API_PB_UNDEFINED_VALUE)  /*!< @brief Indicates Content can be copied freely */
#define CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_FREELY          (1U)  /*!< @brief Indicates Content can be copied freely */
#define CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_NOMORE          (2U)  /*!< @brief Indicates Content can't be copied anymore */
#define CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_ONCE            (3U)  /*!< @brief Indicates Content can be copied once */
#define CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_NEVER           (4U)  /*!< @brief Indicates Content never be copied */
#define CMDC_API_PB_COPY_PROTECTION_TYPE_LAST                 (5U)  /*!< @brief Indicates Content can be copied freely */

/******  Content Instance Delivery Resource   ******/

/*Deprecated*/
/*Use CMDC_API_PB_CONTENT_DELIVERY_TYPE_ */
#define CMDC_API_PB_CONTENT_INSTANCE_DELIVERY_TYPE_DVB           CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB      /*!< @brief Indicates Content Instance Delivery is of type DVB */
#define CMDC_API_PB_CONTENT_INSTANCE_DELIVERY_TYPE_ABR           CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR  /*!< @brief Indicates Content Instance Delivery is of type ABR */
#define CMDC_API_PB_CONTENT_INSTANCE_DELIVERY_TYPE_PDL           CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL      /*!< @brief Indicates Content Instance Delivery is of type PDL */
#define CMDC_API_PB_CONTENT_INSTANCE_DELIVERY_TYPE_VOD           CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP /*!< @brief Indicates Content Instance Delivery is of type VOD */
/*END : Deprecated */

/** @brief Content Usage type
*/
#define CMDC_API_PB_CONTENT_USAGE_TYPE_UNDEF                    (CMDC_API_PB_UNDEFINED_VALUE) /*!< @brief Undefined type */
#define CMDC_API_PB_CONTENT_USAGE_TYPE_TRAILER                  (1U)   /*!< @brief Trailer type */
#define CMDC_API_PB_CONTENT_USAGE_TYPE_MAIN_FEATURE             (2U)   /*!< @brief Main Feature type */

/******  Credit Resource   ******/

/** @brief Credit
*/
#define CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_UNDEF               (CMDC_API_PB_UNDEFINED_VALUE)   /*!< @brief Undefined Credit */
#define CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_ACTOR               (1U)   /*!< @brief Credit for Actor */
#define CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_DIRECTOR            (2U)   /*!< @brief Credit for Director */
#define CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_PRODUCER            (3U)   /*!< @brief Credit for Producer */
#define CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_WRITER              (4U)   /*!< @brief Credit for writer */
#define CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_MUSIC_GROUP         (5U)   /*!< @brief Credit for music goup */
#define CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_EDITOR_IN_CHIEF     (6U)   /*!< @brief Credit for editor in chief */
#define CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_CINEMATOGRAPHY      (7U)   /*!< @brief Credit for cinematography */
#define CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_SCREENPLAY          (8U)   /*!< @brief Credit for sreenplay */
#define CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_PRODUCTION_COMPANY  (9U)   /*!< @brief Credit for production company */
#define CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_ASSISTANT_DIECTOR   (10U)  /*!< @brief Credit for Assistant director */
#define CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_GUEST               (11U)  /*!< @brief Credit for guest */

/** @brief Different product types */
#define CMDC_API_PB_PRODUCT_TYPE_UNDEF              (CMDC_API_PB_UNDEFINED_VALUE)     /*!< @brief Undefined value */
#define CMDC_API_PB_PRODUCT_TYPE_FREE               (1U)     /*!< @brief Indicates Product type is Free */
#define CMDC_API_PB_PRODUCT_TYPE_SUBSCRIPTION       (2U)     /*!< @brief Indicates Product type is Subscription */
#define CMDC_API_PB_PRODUCT_TYPE_TRASACTIONAL       (3U)     /*!< @brief Indicates Product type is Transactional */
#define CMDC_API_PB_PRODUCT_TYPE_LAST_VALUE         (4U)     /*!< @brief Last value */

/*****  Extended Parental Rating   ******/

/** @brief Parental rating schemes
*/
#define CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_UNDEF          (CMDC_API_PB_UNDEFINED_VALUE)    /*!< @brief parental rating scheme Undefined */
#define CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_DVB            (1U)    /*!< @brief parental rating scheme dvb */
#define CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_MPAA           (2U)    /*!< @brief parental rating scheme mpaa */
#define CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_USTV           (3U)    /*!< @brief parental rating scheme ustv */
#define CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_OFRB           (4U)    /*!< @brief parental rating scheme ofrb */
#define CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CSTV           (5U)    /*!< @brief parental rating scheme cstv */
#define CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_FCTV           (6U)    /*!< @brief parental rating scheme fctv */
#define CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_RQC            (7U)    /*!< @brief parental rating scheme rqc */
#define CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CUSTOM         (8U)    /*!< @brief parental rating scheme custom */
#define CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_XSI            (9U)    /*!< @brief parental rating scheme xsi */
#define CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CCNR           (10U)   /*!< @brief parental rating scheme ccnr */

/** @brief Service record-control types
*/
#define CMDC_API_PB_SERVICE_RECORD_CONTROL_UNDEF       (CMDC_API_PB_UNDEFINED_VALUE)    /*!< @brief service record control undefined */
#define CMDC_API_PB_SERVICE_RECORD_CONTROL_AVONLY      (1U)    /*!< @brief service record control av only */
#define CMDC_API_PB_SERVICE_RECORD_CONTROL_BOOKINGONLY (2U)    /*!< @brief service record control booking only */
#define CMDC_API_PB_SERVICE_RECORD_CONTROL_NORECORDING (4U)    /*!< @brief service record control no recording */
#define CMDC_API_PB_SERVICE_RECORD_CONTROL_ALL         (8U)    /*!< @brief service record control all */
#define CMDC_API_PB_SERVICE_RECORD_CONTROL_DEFAULT     CMDC_API_PB_SERVICE_RECORD_CONTROL_ALL    /*!< @brief service record control default */

/** @brief Service replay-control types
*/
#define CMDC_API_PB_SERVICE_REPLAY_CONTROL_UNDEF     (CMDC_API_PB_UNDEFINED_VALUE)    /*!< @brief service replay control start undefined */
#define CMDC_API_PB_SERVICE_REPLAY_CONTROL_STARTBOTH (1U)    /*!< @brief service replay control start both */
#define CMDC_API_PB_SERVICE_REPLAY_CONTROL_AVFIRST   (2U)    /*!< @brief service replay control av first */
#define CMDC_API_PB_SERVICE_REPLAY_CONTROL_ITVFIRST  (4U)    /*!< @brief service replay control itv first */
#define CMDC_API_PB_SERVICE_REPLAY_CONTROL_DEFAULT   CMDC_API_PB_SERVICE_REPLAY_CONTROL_STARTBOTH    /*!< @brief service replay control default */

/** @brief restart-types for service Deliveries
*/
#define CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_UNDEF   (CMDC_API_PB_UNDEFINED_VALUE)    /*!< @brief service delivery restart type undef */
#define CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_EVENT   (1U)    /*!< @brief service delivery restart type event */
#define CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_WINDOW  (2U)    /*!< @brief service delivery restart type window */

/*@Deprecated Use CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_*/
/** @brief restart-types for ABR services
*/
#define CMDC_API_PB_SERVICE_ABR_NDS_DELIVERY_RESTART_TYPE_UNDEF   (CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_UNDEF)    /*!< @brief ABR service delivery restart type undef */
#define CMDC_API_PB_SERVICE_ABR_NDS_DELIVERY_RESTART_TYPE_EVENT   (CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_EVENT)    /*!< @brief ABR service delivery restart type event */
#define CMDC_API_PB_SERVICE_ABR_NDS_DELIVERY_RESTART_TYPE_WINDOW  (CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_WINDOW)    /*!< @brief ABR service delivery restart type window */
/*@END Deprecated*/

/** @brief Credit type
*/
#define CMDC_API_PB_CREDIT_TYPE_UNDEF           (CMDC_API_PB_UNDEFINED_VALUE)        /*!< @brief Undefined value */
#define CMDC_API_PB_CREDIT_TYPE_ACTOR           (1U)        /*!< @brief Indicates Credits type is Actor */
#define CMDC_API_PB_CREDIT_TYPE_DIRECTOR        (2U)        /*!< @brief Indicates Credits type is Director */
#define CMDC_API_PB_CREDIT_TYPE_LAST            (3U)        /*!< @brief Last value */

/** @brief Facet values */
#define CMDC_API_PB_CONTENT_FACET_UNDEF                  (CMDC_API_PB_UNDEFINED_VALUE)       /*!< @brief Undefined value */
#define CMDC_API_PB_CONTENT_FACET_SOURCE                 (1U)       /*!< @brief Indicates Facet type is Source */
#define CMDC_API_PB_CONTENT_FACET_CHANNEL                (2U)       /*!< @brief Indicates Facet type is Channel */
#define CMDC_API_PB_CONTENT_FACET_BROADCASTER            (4U)       /*!< @brief Indicates Facet type is Broadcaster */
#define CMDC_API_PB_CONTENT_FACET_GENRE                  (8U)       /*!< @brief Indicates Facet type is Genre */
#define CMDC_API_PB_CONTENT_FACET_TARIFF                 (16U)      /*!< @brief Indicates Facet type is Tariff */
#define CMDC_API_PB_CONTENT_FACET_VIDEO_FORMAT           (32U)      /*!< @brief Indicates Facet type is Video format */
#define CMDC_API_PB_CONTENT_FACET_BROADCAST_DATETIME     (64U)      /*!< @brief Indicates Facet type is Broadcast date time format */
#define CMDC_API_PB_CONTENT_FACET_AUDIO_LANGUAGE         (128U)     /*!< @brief Indicates Facet type is Audio Language */
#define CMDC_API_PB_CONTENT_FACET_PROVIDER_GROUP         (256U)     /*!< @brief Indicates Facet type is Provider group */
#define CMDC_API_PB_CONTENT_FACET_TEXT                   (512U)     /*!< @brief Indicates Facet type is text */
#define CMDC_API_PB_CONTENT_FACET_SERVICE_ID             (1024)     /*!< @brief Indicates Facet type is serviceId */
#define CMDC_API_PB_CONTENT_FACET_ALL                    (2047)     /*!< @brief Indicates combination of all facets*/
/*Deprecated*/
#define CMDC_API_PB_CONTENT_FACET_PRICE                  CMDC_API_PB_CONTENT_FACET_TARIFF    /*!< @brief Indicates content facet price*/

/** @brief Material Classification values */
#define CMDC_API_PB_MATERIAL_CLASSIFICATION_UNDEF                       (CMDC_API_PB_UNDEFINED_VALUE)       /*!< @brief Undefined value */
#define CMDC_API_PB_MATERIAL_CLASSIFICATION_TRAILER                     (1U)       /*!< @brief Material classification type trialer */
#define CMDC_API_PB_MATERIAL_CLASSIFICATION_LINKED_PVOD                 (2U)       /*!< @brief Material classification type Linked Pvod  */
#define CMDC_API_PB_MATERIAL_CLASSIFICATION_ALTERNATE_PVOD              (3U)       /*!< @brief Material classification type Alternate Pvod  */
#define CMDC_API_PB_MATERIAL_CLASSIFICATION_HELP_VIDEO                  (4U)       /*!< @brief Material classification type Help Video */
#define CMDC_API_PB_MATERIAL_CLASSIFICATION_MARKETING_VIDEO_VIAPLAY     (5U)       /*!< @brief Material classification type marketing video viaplay */
#define CMDC_API_PB_MATERIAL_CLASSIFICATION_MARKETING_VIDEO_VIASTORE    (6U)       /*!< @brief Material classification type marketing video videostore */
#define CMDC_API_PB_MATERIAL_CLASSIFICATION_RESTART_TV                  (7U)       /*!< @brief Material classification type Restart TV */
#define CMDC_API_PB_MATERIAL_CLASSIFICATION_CATCHUP_TV                  (8U)       /*!< @brief Material classification type Catchup TV */
#define CMDC_API_PB_MATERIAL_CLASSIFICATION_LAST                        (9U)       /*!< @brief Last value */

/** @brief Material Classification values */
#define CMDC_API_PB_MATERIAL_TYPE_UNDEF                  (CMDC_API_PB_UNDEFINED_VALUE)       /*!< @brief Undefined value */
#define CMDC_API_PB_MATERIAL_TYPE_SELECTABLE             (1U)       /*!< @brief Material type selectable */
#define CMDC_API_PB_MATERIAL_TYPE_SUPPORTING             (2U)       /*!< @brief Material type supporting */
#define CMDC_API_PB_MATERIAL_TYPE_SERVICE                (3U)       /*!< @brief Material type service */
#define CMDC_API_PB_MATERIAL_TYPE_LAST                   (4U)       /*!< @brief Last value */
/** @brief Price filter enum values */
#define CMDC_API_PB_PRICE_FILTER_UNDEF                 (CMDC_API_PB_UNDEFINED_VALUE)     /*!< @brief Undefined value*/
#define CMDC_API_PB_PRICE_FILTER_FREE                  (1U)     /*!< @brief Indicates Price is Free */
#define CMDC_API_PB_PRICE_FILTER_PAY                   (2U)     /*!< @brief Indicates Price is Pay */
#define CMDC_API_PB_PRICE_FILTER_LAST                  (3U)     /*!< @brief Last value */

/** @brief DeliveryType enum values */
#define CMDC_API_PB_CONTENT_DELIVERY_TYPE_UNDEF                 (CMDC_API_PB_UNDEFINED_VALUE)     /*!< @brief Undefined value*/
#define CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB                   (1U)     /*!< @brief Indicates DeliveryType is dvb */
#define CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR               (2U)     /*!< @brief Indicates DeliveryType is ndsabr */
#define CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL                   (3U)     /*!< @brief Indicates DeliveryType is pdl */
#define CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP              (4U)     /*!< @brief Indicates DeliveryType is vodrtsp */
#define CMDC_API_PB_CONTENT_DELIVERY_TYPE_HLS_ABR               (5U)     /*!< @brief Indicates DeliveryType is hlsabr */
#define CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR            (6U)     /*!< @brief Indicates DeliveryType is smoothabr */
#define CMDC_API_PB_CONTENT_DELIVERY_TYPE_MPEG_DASH_ABR         (7U)     /*!< @brief Indicates DeliveryType is mpegdashabr */
#define CMDC_API_PB_CONTENT_DELIVERY_TYPE_UDP_SPTS              (8U)     /*!< @brief Indicates DeliveryType is udpspts */
#define CMDC_API_PB_CONTENT_DELIVERY_TYPE_RTP_SPTS              (9U)     /*!< @brief Indicates DeliveryType is rtpspts */
#define CMDC_API_PB_CONTENT_DELIVERY_TYPE_PVR                   (10U)    /*!< @brief Indicates DeliveryType is pvr */
#define CMDC_API_PB_CONTENT_DELIVERY_TYPE_FILE                  (11U)    /*!< @brief Indicates DeliveryType is file */
#define CMDC_API_PB_CONTENT_DELIVERY_TYPE_BROWSER               (12U)    /*!< @brief Indicates DeliveryType is browser */
#define CMDC_API_PB_CONTENT_DELIVERY_TYPE_LAST                  (13U)    /*!< @brief Last value */


#define CMDC_API_PB_OOB_TUNNEL_I_USAGE_UNDEF              (CMDC_API_PB_UNDEFINED_VALUE)     /*!< @brief Undefined value*/
#define CMDC_API_PB_OOB_TUNNEL_I_USAGE_MHSI               (1U)     /*!< @brief Indicates Usage is MHSI */
#define CMDC_API_PB_OOB_TUNNEL_I_USAGE_SI                 (2U)     /*!< @brief Indicates Usage is SI */
#define CMDC_API_PB_OOB_TUNNEL_I_USAGE_SWDL               (3U)     /*!< @brief Indicates Usage is SWDL */
#define CMDC_API_PB_OOB_TUNNEL_I_USAGE_EMM                (4U)     /*!< @brief Indicates Usage is EMM */


#define CMDC_API_PB_OOB_TUNNEL_I_MODE_UNDEF               (CMDC_API_PB_UNDEFINED_VALUE)     /*!< @brief Undefined value*/
#define CMDC_API_PB_OOB_TUNNEL_I_MODE_IP                  (1U)     /*!< @brief Indicates MODE is IP */
#define CMDC_API_PB_OOB_TUNNEL_I_MODE_DSG                 (2U)     /*!< @brief Indicates MODE is DSG */

#define CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_UNDEF         (CMDC_API_PB_UNDEFINED_VALUE)     /*!< @brief Undefined value*/
#define CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_IPV4          (1U)     /*!< @brief Indicates Address type is IPV4 */
#define CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_IPV6          (2U)     /*!< @brief Indicates Address type is IPV6 */
#define CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_FQDN          (3U)     /*!< @brief Indicates Address type is FQDN */

/** @brief staus resource enum values */
#define CMDC_API_PB_STATUS_UNDEF               (CMDC_API_PB_UNDEFINED_VALUE)     /*!< @brief Undefined value*/
#define CMDC_API_PB_STATUS_RUNNING             (1U)     /*!< @brief Indicates Status is running */
#define CMDC_API_PB_STATUS_ERROR               (2U)     /*!< @brief Indicates Status is error */

/** @brief service delivery-types
*/
#define CMDC_API_PB_SERVICE_DELIVERY_TYPE_UNDEF        (CMDC_API_PB_UNDEFINED_VALUE)    /*!< @brief service delivery type undef */
#define CMDC_API_PB_SERVICE_DELIVERY_TYPE_ABR          (1U)    /*!< @brief service delivery type ABR */
#define CMDC_API_PB_SERVICE_DELIVERY_TYPE_CABLE        (2U)    /*!< @brief service delivery type cable */
#define CMDC_API_PB_SERVICE_DELIVERY_TYPE_SATELLITE    (3U)    /*!< @brief service delivery type satellite */
#define CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST    (4U)    /*!< @brief service delivery type multicast */

/** @brief addrType-types for Multicast Delivery
*/
#define CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_UNDEF        (CMDC_API_PB_UNDEFINED_VALUE)    /*!< @brief service delivery ADDR type undef */
#define CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV4ASM      (1U)    /*!< @brief service delivery ADDR type IPV4ASM */
#define CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV4SSM      (2U)    /*!< @brief service delivery ADDR type IPV4SSM */
#define CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV6ASM      (3U)    /*!< @brief service delivery ADDR type IPV6ASM */
#define CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV6SSM      (4U)    /*!< @brief service delivery ADDR type IPV6SSM */

/**  @brief Data types for New/ Unknown Filter / Sort values for the CMDC_API_CreateFilterSortParams()
 */

#define CMDC_API_FILTER_SORT_CONFIG_DATA_TYPE_UNDEF             (CMDC_API_PB_UNDEFINED_VALUE)     /*!< @brief Data type undefined */
#define CMDC_API_FILTER_SORT_CONFIG_DATA_TYPE_INT               (0x1U)     /*!< @brief Data type as Integer 32 bit */
#define CMDC_API_FILTER_SORT_CONFIG_DATA_TYPE_INT64             (0x2U)     /*!< @brief Data type as Integer 64 bit */
#define CMDC_API_FILTER_SORT_CONFIG_DATA_TYPE_STRING            (0x3U)     /*!< @brief Data type as SYSTEMSTRING_Handle */

/**  @brief emi types for content
 */
#define CMDC_API_PB_EMI_TYPE_UNDEF                              (CMDC_API_PB_UNDEFINED_VALUE)   /*!< @brief emi type undefined */
#define CMDC_API_PB_EMI_TYPE_COPY_FREELY                        (1U)    /*!< @brief emi type copy freely */
#define CMDC_API_PB_EMI_TYPE_COPY_NO_MORE                       (2U)    /*!< @brief emi type copy no more */
#define CMDC_API_PB_EMI_TYPE_COPY_ONCE                          (3U)    /*!< @brief emi type copy once */
#define CMDC_API_PB_EMI_TYPE_COPY_NEVER                         (4U)    /*!< @brief emi type copy never */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Initialize CMDC Client library
 *  This should be called before any call the CMDC client is made.
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_PB_Init() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_PB_Init() failed
 */

SYSTEM_STATUS CMDC_API_PB_Init(void);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Terminate CMDC Client library
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_PB_Terminate() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_PB_Terminate() failed
 */

SYSTEM_STATUS CMDC_API_PB_Terminate(void);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by client of CMDC to set server location
 *
 * @param[in]
 *  location Unique identifier to track the request
 * @retval  CMDC_API_STATUS_OK         CMDC_API_SetServerLocation() is successful
 * @retval  CMDC_API_STATUS_FAILED     CMDC_API_SetServerLocation() failed
 * @pre     CMDC_API_PB_Init() must have been called before.
 */

SYSTEM_STATUS CMDC_API_PB_SetServerLocation(SYSTEMSTRING_Handle location);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by client of CMDC to set localization information
 *
 * @param[in]
 * localization_info the strucutre contains the params to form regionId
 *
 * @retval  CMDC_API_STATUS_OK         CMDC_API_PB_SetLocalizationInformation() is successful
 * @retval  CMDC_API_STATUS_FAILED     CMDC_API_PB_SetLocalizationInformation() failed
 * @pre     CMDC_API_PB_Init() must have been called before.
 */

SYSTEM_STATUS CMDC_API_PB_SetLocalizationInformation(const CMDC_API_PB_Localization_Info_t *localization_info);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by SPM to set device information like  locationid and Device Type . And any new devie properties will be expanded using this property bag.
 *
 * @param[in]
 * num_config_params No of device config params.
 *
 * @param[in]
 * cmdc_device_config_params It holds list of device config params.
 *
 * @retval  CMDC_API_STATUS_OK         CMDC_API_SetDeviceInfo() is successful
 * @retval  CMDC_API_STATUS_FAILED     CMDC_API_SetDeviceInfo() failed
 * @pre     CMDC_API_PB_Init() must have been called before.
 */

SYSTEM_STATUS CMDC_API_PB_SetDeviceInfo(uint32_t num_config_params,
                                        const CMDC_API_DeviceInfo_t *cmdc_device_config_params);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by SPM to set STB/CPE id and household id
 *
 * @param[in]
 * stb_id is non empty string
 *
 * @param[in]
 * household_id is non empty string
 *
 * @retval  CMDC_API_STATUS_OK         CMDC_API_PB_SetClientInfo() is successful
 * @retval  CMDC_API_STATUS_FAILED     CMDC_API_PB_SetClientInfo() failed
 * @pre     CMDC_API_PB_Init() must have been called before.
 */

SYSTEM_STATUS CMDC_API_PB_SetClientInfo(SYSTEMSTRING_Handle stb_id, SYSTEMSTRING_Handle household_id);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is Registration of Client with  CMDC client library. Before making any CMDC request client must register.
 *  And the registered handle should be passed to all the CMDC request.
 *
 * @param[in]
 * component_name Name of the component: only used for debugging purposes
 *
 * @param[out]
 * client_handle The registered Client handle will be returned from CMDC as output parameter
 *
 *
 * @retval CMDC_API_STATUS_OK     if CMDC_API_Register_Client() is successful.
 * @retval CMDC_API_STATUS_FAILED if CMDC_API_Register_Client() is Failed  */


SYSTEM_STATUS CMDC_API_Register_Client(char *component_name,
                                       CMDC_API_Client_Handle *client_handle);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is DeRegisteration of Client with  CMDC client library.
 *  This will eventually release all the resources associated to the
 *    request_handle, response_handle, propCollectionHandle
 *    - for the client.
 *
 * @param[in]
 *  clientHandle The registered Client handle will be passed as Input Parameter.
 *
 *  @retval CMDC_API_STATUS_OK     if CMDC_API_UnRegisterClient is successful.
 *  @retval CMDC_API_STATUS_FAILED if CMDC_API_UnRegisterClient is Failed

 */

SYSTEM_STATUS CMDC_API_UnRegister_Client(CMDC_API_Client_Handle clientHandle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is callback which CMDC client calls to indicate that the CMDC-C availability state - whether is it in Enable or Disable state.
 *
 * @param[in]
 *  availableStatus - if availableStatus is #CMDC_API_AVAILABLE , the CMDC-C is  Enabled. If the availableStatus is #CMDC_API_UNAVAILABLE, then the CMDC-C is Disbaled.
 *                 No further CMDC-C requesta s are suppoe to be made. However, on receivinfg this notification it's clients responsibility to Clenaup the existing resources.
 *                 Depending on clients use cases.
 *  CMDC Client library will pass by value availableStatus.
 *
 *  @param[in] useTag value which was passed during CMDC_API_RegisterAvailabilityListener() will be passed back without any modification.
 */
typedef void(*CMDC_API_AvailabilityChangeCb)(CMDC_API_AvailabilityStatus_t  availableStatus, uint32_t userTag);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is callback which CMDC-C calls to indicate whether the CMDC Server is online or offline.
 *
 * @param[in]
 *  CMDCServerStatus - if CMDCServerStatus is #CMDC_SERVER_STATUS_RUNNING , the CMDC is online. If the CMDCServerStatus is #CMDC_SERVER_STATUS_ERROR, then the CMDC is offline.
 *  CMDC Client library will pass by value CMDCServerStatus.
 *
 *  @param[in] useTag value which was passed during CMDC_API_CMDCServerHealth() call, will be passed back without any modification.
 */
typedef void(*CMDC_API_CMDCHealthStatusCb)(CMDC_API_Server_Status_t  CMDCServerStatus, uint32_t userTag);

/** @endcond */



/** @cond PUBLIC_API */
/*!
 * @brief
 * This is registering the  state notifier Listener(Enable/Disable), Whenevr CMDC-C changes the state(Enable/Disable) will be notified the state by this listener.
 * Before making this request , the client should have alreay called CMDC_API_PB_Init() and CMDC_API_Register_Client().
 *
 * @param[in]
 * clientHandle  Registered client handle.
 *
 * @param[in]
 * availabilityStatusNotifyCb The listener to be called by CMDC-C , whenever the state(Enable/Disable) of CMDC-C changes.
 *
 *@param[out]
 * currentStatus The current status of the CMDC-C will be filled in o/p param  #CMDC_API_AVAILABLE or #CMDC_API_UNAVAILABLE
 *
 *@param[in]
 * userTag The value will be stored and passed back in the availabilityStatusNotifyCb without any modification.
 *
 * @retval CMDC_API_STATUS_OK     if CMDC_API_RegisterAvailabilityListener() is successful.
 * @retval CMDC_API_STATUS_FAILED if CMDC_API_RegisterAvailabilityListener() is Failed  */

SYSTEM_STATUS CMDC_API_RegisterAvailabilityListener(CMDC_API_Client_Handle clientHandle,
                                                           CMDC_API_AvailabilityChangeCb availabilityStatusNotifyCb,
                                                           CMDC_API_AvailabilityStatus_t  *currentStatus,
                                                           uint32_t userTag );
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * This API shall be used when caller needs a property for which there is no ID in cmdc_property.h
 *
 * Given the name of the property and the name of the object that contains it, this function does the following:
 * a.   Where the property already exists, the function shall return the existing ID value.
 * b.   Where the property does not already exist, CMDC client shall create a new ID value and return it.
 *
 * Property ID for unknown property can be created
 * i) while creating the request - if client wants to give list set of (known + unknown) properties in the request
 * ii) while retrieving the response - if client chose to give the request using prop_set / group_id
 *
 *
 * Thus the "new" properties can also be retrieved by ID, like the existing ones.
 * Note that the property ID is not client-specific: any client requesting a given property shall receive
 * the same ID. This also means that the property ID’s are no longer “per client”,
 * so the client ID need not be a parameter to this.
 *
 * @param[in]
 * object_name - Name of the object at any level in the schema
 *               Required level or heirarchy should be given - if the same object is present across several objects.
 * @param[in]
 * property_name - Name of the property within the object.
 *               This can be NULL, if entire object is required in the response.
 *               Required level or heirarchy should be given - if the same property/object is present across several objects.
 *
 * @param[out]
 * prop_id   - Unique property ID generated for the given object_name and property_name across the schema. Not client specific.
 *        - If requested multiple times for the same object_name and property_name, same (pre-generated) / unique ID will be returned.
 *
 *
 * @retval CMDC_API_STATUS_OK -    if creation of Property Handle is successful.
 * @retval CMDC_API_STATUS_FAILED - if creation of Property Handle is failed - eg., object_name or prop_id is NULL.
 *
 */

SYSTEM_STATUS CMDC_API_Create_PropertyId(const uint8_t *object_name,
                                         const uint8_t *property_name,
                                         uint32_t *prop_id);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Create a collection of properties. Each property in this collection can be
 * specified by providing the ID (uint32_t)
 * This could be used to configure and re-configure  per client.
 *
 * @param[in]
 * client_handle - Client's Handle registered with CMDC
 * @param[in]
 * numpropIDs - Number of Properties in the propIDList
 * @param[in]
 * propIDList - List of property IDs required in the response.
 *         - This list will contain the list of known and unknown (to CMDC-C) property IDs of the object(s).
 *
 * @param[out]
 * propCollectionHandle - Handle which has the collection of  propIDList
 * CMDC Client will return a valid handle even if properties are found in the pre-defined property_set (group).
 * CMDC Client will return CMDC_API_STATUS_FAILED - if propID does not exist.
 *
 * @retval CMDC_API_STATUS_OK -    if mapping of (atleast one of the properties in) propCollectionHandle  to CMDC Property Set is successful.
 * @retval CMDC_API_STATUS_FAILED - if none of the properties in propCollectionHandle is mapped to CMDC Property Set. */

SYSTEM_STATUS CMDC_API_Create_PropertyCollection(CMDC_API_Client_Handle client_handle,
                                                 uint32_t numpropIDs,
                                                 uint32_t *propIDList,
                                                 CMDC_API_PropertyCollection_Handle *propCollectionHandle);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Destroy CMDC Client Propery Collection
 *
 * @param[in]
 * client_handle - Client's Handle registered with CMDC
 * @param[in]
 * propCollectionHandle - Property Collection Handle created using property names and property IDs
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_DestroyPropertyCollection() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_DestroyPropertyCollection() failed
 */
SYSTEM_STATUS CMDC_API_Destroy_PropertyCollection(CMDC_API_Client_Handle client_handle, CMDC_API_PropertyCollection_Handle propCollectionHandle);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * The  request handle could be used for subsequent configuration or requests. For each request
 * we have to create the request_handle
 *
 * @param[in]
 * client_handle - Client's Handle registered with CMDC
 *
 * @param[out]
 * request_handle - Request handle to be used for performing the CMDC request further
 *
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Creating the request handle is successful.
 * @retval CMDC_API_STATUS_UNAVAILABLE -    if CMDC is unavailable/disabled.
 * @retval CMDC_API_STATUS_FAILED - if Creating the request handle is failed. */

SYSTEM_STATUS CMDC_API_Create_RequestHandle( CMDC_API_Client_Handle client_handle, CMDC_API_Request_Handle *request_handle);
/** @endcond */

/* @brief Response part */


/*!
 * @brief
 CMDC Client's response structure
 */
typedef struct
{
    CMDC_API_Request_Handle     request_handle;       /*!< @brief Request handle - Unique identifier to track the request */
    CMDC_API_Object_Handle      response_handle;      /*!< @brief * Response handle - Unique identifier to track the response.
                                                                            * Response handle is the list handle for the top level objects of the request type (eg., Content, Classification, Offer, etc.,) */
    CMDC_API_Retrieval_Type_t   responseType;         /*!< @brief type of CMDC Client Response Type */
    CMDC_API_UserTag            user_tag;             /*!< @brief Client user tag */
    SYSTEM_STATUS               status;               /*!< @brief
                                                              status of the response
                                                              *  CMDC_API_STATUS_OK                     If response reteieval is successful
                                                              *  CMDC_API_STATUS_PARTIAL                If retrieval is partial, CMDC server returns a top level error with partial response
                                                              *  CMDC_API_STATUS_TIMEOUT                If HTTP response times out
                                                              *  CMDC_API_STATUS_FAILED                 If response retrieval fails
                                                              *  CMDC_API_STATUS_INVALID_PARAMETER      If response retrieval fails due to bad requests
                                                              *  CMDC_API_STATUS_MEMORY_UNAVAILABLE     If response retrieval fails due to memory unavailability
                                                              */

    uint32_t                    total;                 /*!< @brief Total number fulfilling the requests in the server side - apart from the 'count' requested for */
    CMDC_API_Error_Response_t   *error_response;       /*!< @brief This is valid only when SYSTEM_STATUS returned in the response callback is CMDC_API_STATUS_FAILED or CMDC_API_STATUS_PARTIAL */
}CMDC_API_Notify_Response_t;


/*!
 * @brief
  Grouping of errors that can occur in CMDC-C module
 */
typedef enum
{
    CMDC_API_EXTND_ERROR_GROUP_UNDEF = 0,
    CMDC_API_EXTND_ERROR_GROUP_INTERNAL,        /*!< @brief For errors occured internal to CMDC-C */
    CMDC_API_EXTND_ERROR_GROUP_COMMUNICATION,   /*!< @brief For errors occured relatd to HTTP Communication */
    CMDC_API_EXTND_ERROR_GROUP_SERVER           /*!< @brief For errors thrown by CMDC-Server */
}CMDC_API_Extnd_Error_Group;


/*!
 * @brief
  Struct containing detailed information about errors falling under ERROR_GROUP_INTERNAL
 */
typedef struct
{
    SYSTEM_STATUS status;   /*!< @brief holds CMDC-C error status if error occured internal to CMDC-C */
}CMDC_API_Extnd_Error_Internal_t;


/*!
 * @brief
  Struct containing detailed information about errors falling under ERROR_GROUP_COMMUNICATION
 */
typedef struct
{
    SYSTEM_STATUS status;   /*!< @brief holds HTTP-C error status if error occured during HTTP communication */
}CMDC_API_Extnd_Error_Communication_t;


/*!
 * @brief
  Struct containing detailed information about errors falling under ERROR_GROUP_SERVER
 */
typedef struct
{
    SYSTEM_STATUS status;   /*!< @brief holds HTTP-C error status if CMDC server throws an error */
    uint32_t httpErrorCode; /*!< @brief HTTP response code returned in HTTP response-line header */
    CMDC_API_Error_Response_t errorPayload; /*!< @brief has meaning only if HTTP error payload is returned in JSON form */
}CMDC_API_Extnd_Error_Server_t;


/*!
 * @brief
  Extended error response structure, and this is maintained per CMDC request
 */
typedef struct
{
    CMDC_API_Extnd_Error_Group errorGroup;  /*!< @brief Error group that a particular error falls-into */

    /*!
     * @brief
      extndError error response union, any one type of error is there at one time
     */
    union
    {
        CMDC_API_Extnd_Error_Internal_t *intErr; /*!< @brief Struct detailing info on internal group errors */
        CMDC_API_Extnd_Error_Communication_t *comErr;    /*!< @brief Struct detailing info on HTTP com errors */
        CMDC_API_Extnd_Error_Server_t *serverErr;    /*!< @brief Struct detailing info on server returned errors */
    }extndError;
}CMDC_API_Extended_Error_Response_t;


/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is callback which CMDC client calls to indicate that the CMDC response is now available for retrieval by client
 *
 * @param[out]
 *  response - A pointer to the response structure
 *  CMDC Client library shall allocate & construct the structure as per the response.
 *  CMDC's client should copy the structure in its own memory based upon the response type.
 *  After the callback returns CMDC client library may deallocate the resources
 */
typedef void(*CMDC_API_ResponseListenerCb)(CMDC_API_Notify_Response_t *response);
/** @endcond */

/*!
 * @brief
 * Parameters to configure the request.
 * Caller can configure the request by choosing either propCollectionHandle or property set ID
 *
 * On property set ID and property collection handle:
 * When making a request to CMDC server, the STB must specify a property set ID.
 * Each property set ID corresponds to a list of properties to be provided by
 * the head-end.
 *
 * From the CMDC client API, the CMDC client can know the property set ID in
 * two ways:
 *
 * 1. when making a request to CMDC client component, the caller can
 * specify a property set ID. In that case, CMDC client will request the head-end
 * for this set of properties.
 * The prop_collection_handle can still be used to tell CMDC client the list of properties
 * the client is actually interested in. Internally, the CMDC client will ensure these
 * properties are decoded and retained until the response is destroyed; other properties
 * might not be retained after the JSON decoding is done.
 * Also, if the prop_collection_handle is NULL, it will assume that the caller is
 * interested in all the properties of this set.
 *
 * 2. Where the caller does not know the prop_set_id: when making a request to CMDC client
 * component, the caller can specify a list of properties. The CMDC client would then
 * compute the suitable property set ID.  For this, the caller would request CMDC client
 * to create a "collection" of property ID's and specify the ID of the collection.
 * It would also set the prop_set_id in the request structure to NULL
 *
 * 3. Alternatively, this can be used as the combination of both prop_collection_handle and prop_set_id
 *  based on the Client's need.
 *
 * 4. It is mandatory to set either prop_collection_handle or prop_set_id as Valid value for the request.
 */

typedef struct
{
    CMDC_API_Retrieval_Type_t             reqId;                       /*!< @brief As per spec: what sort of request: maps to the field set in the outgoing request from STB */
    CMDC_API_PropertyCollection_Handle    prop_collection_handle;      /*!< @brief Handle created using CMDC_API_CreatePropertyCollection(). CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE if prop_collection isn't required. */
    uint8_t                               *prop_set_id;                /*!< @brief Null-terminated string: In case Client already knows the property set ID - NULL for invalid */
    CMDC_API_UserTag                      user_tag;                    /*!< @brief Client user tag */
    CMDC_API_ResponseListenerCb           callback;                    /*!< @brief Callback to invoke when the request is complete OR response is received */
}CMDC_API_Request_Config_Params_t;


/*!
 * @brief
 * Randomization config params.
 * These parameters should be set by the clinet if request has to randomized
 */

typedef struct
{
    bool                                  useRandom;                   /*!< @brief Send request with random delay */
    uint32_t                              randomValue;                 /*!< @brief max random delay acceptable for this request */
}CMDC_API_Request_Config_Randomize_Params_t;

/*!
 * @brief
 * Type of Parameters to configure the request.
 * This can be extended with new type & corresponding structure - if any new request configuration parameters are added in the future.
 */

typedef enum
{
    CMDC_API_REQUEST_CONFIG_PARAMS, /*!< @brief Config parameter type of the structure #CMDC_API_Request_Config_Params_t */
    CMDC_API_REQUEST_RANDOMIZE_CONFIG_PARAMS, /*!< @brief Random Config parameter type of the structure #CMDC_API_Request_Config_Randomize_Params_t */
    CMDC_API_CONFIG_PARAM_END
}CMDC_API_Config_Parameter_Name_t;


/** @cond PUBLIC_API */
/*!
 * @brief
 * Configure the request by providing PropCollectionHandle and/or Property Set ID.
 * and Other Params eg., RetrievalType, Callback.
 *
 * 1) This API can be called multiple times for a single request - if caller wants to reuse the same request_handle.
 * 2) To update the config params, caller can query the params set for this request_handle using CMDC_API_Retrieve_Request_Params()
 *   and update only the params whatever caller wanted using this same API.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * @param[in]
 * configPropName - currently possible value is CMDC_API_REQUEST_CONFIG_PARAMS.
 * @param[in]
 * configPropValue - Reference to the structure of CMDC_API_Request_Config_Params_t
 *
 *
 * @retval CMDC_API_STATUS_OK -    if configuring the request for the request_handle is successful.
 * @retval CMDC_API_STATUS_FAILED - if configuring is failed due to invalid/NULL values for request_handle or configPropName or configPropValue. */

SYSTEM_STATUS CMDC_API_Configure_Request(CMDC_API_Request_Handle request_handle,
                                         CMDC_API_Config_Parameter_Name_t configPropName,
                                         void *configPropValue);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Retrieve the request config params set by CMDC_API_Request_Configure()
 *
 * 1) If config params are not set, CMDC client will fill up all invalid values for each params
 *
 *
 * @param[in]
 * request_handle   - Client's request Handle registered with CMDC
 * @param[in]
 * configPropName   - currently possible value is CMDC_API_REQUEST_CONFIG_PARAMS.
 *
 * @param[in,out]
 * configPropValue  - Reference to the structure of CMDC_API_Request_Config_Params_t
 *
 *
 *
 * @retval CMDC_API_STATUS_OK -    if configuring the request for the request_handle is successful.
 * @retval CMDC_API_STATUS_FAILED - if configuring is failed due to invalid/NULL values for request_handle or configPropName or configPropValue. */

SYSTEM_STATUS CMDC_API_Retrieve_Request_Params(CMDC_API_Request_Handle request_handle,
                                               CMDC_API_Config_Parameter_Name_t configPropName,
                                               void *configPropValue);

/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * Configure the filter parameters for the request handle.
 *
 * @param[in]
 * request_handle   - Client's request Handle registered with CMDC
 * @param[in]
 * num_filters      - Number of filters passed in 'filter_info'
 * @param[in]
 * filter_info      - List of filter params of the type 'CMDC_API_Filter_Params_t' & corresponding filter values
 *                  - if the request_handle already holds the Filter_type & value and the same filter type is given again in the next API call:
 *                    it'll be overwritten with the given latest value.
 *                  - if one of the filter_param is invalid, CMDC Client will ignore and continue with other valid params
 *
 * @retval CMDC_API_STATUS_OK -    if Setting the filter parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Setting the filter params is failed due to invalid / NULL values for request_handle, filter_params, filter_value, num_filters. */

SYSTEM_STATUS CMDC_API_Set_FilterParams(CMDC_API_Request_Handle request_handle,
                                        uint32_t num_filters,
                                        CMDC_API_Filter_Info_t *filter_info);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Configure the sort parameters for the request handle.
 *
 * @param[in]
 * request_handle       - Client's request Handle registered with CMDC
 * @param[in]
 * num_sort_criteria    - Number of sort parms passed in 'sort_params'
 * @param[in]
 * sort_info            - List of sort params of the type 'CMDC_API_Sort_Parameters_t' & corresponding sort values.
 *                      - if the request_handle already holds the Sort_Type & value and the same sort type is given again in the next API call:
 *                        it'll be overwritten with the given latest value.
 *                      - if one of the sort_param is invalid, CMDC Client will ignore and continue with other valid params
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Setting the sort parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Setting the sort params is failed due to invalid / NULL values for request_handle, sort_params, sort_value, num_sort_criteria. */

SYSTEM_STATUS CMDC_API_Set_SortParams(CMDC_API_Request_Handle request_handle,
                                      uint32_t num_sort_criteria,
                                      CMDC_API_Sort_Info_t *sort_info);

/** @endcond */

/* TODO: Agree on default values for all filter & sort and get it formally
                        documented end-to-end
*/

/** @cond PUBLIC_API */
/*!
 * @brief
 * Clear the filter parameters (few or All) for the request handle.
 * 1) Passing invalid request handle or request handle that is not present - CMDC_API_STATUS_FAILED.
 * 2) If Number of filter parameters passed to API is not 0 & Filter parameter list passed to API is NULL - CMDC_API_STATUS_INVALID_PARAMETER.
 * 3) Clearing a filter parameter that is not present/set in request's filter param-bag - CMDC_API_STATUS_OK.
 * 4) Failed to clear a filter parameter a.k.a deletion of resources like system-string/system-locator/param-bag that is present/set in request's filter parambag - CMDC_API_STATUS_FAILED.
 * 5) Even if one filter parameter clearing failed, CMDC-C tries for clearing other filter parameters that are requested by client.
 *
 *
 * @param[in]
 * request_handle   - Client's request Handle registered with CMDC
 * @param[in]
 * num_filters      - Number of filters passed in 'filter_params'
 *                  - Deletes all filters set until now for this request if num_filters = 0
 * @param[in]
 * filter_params    - List of filter params of the type 'CMDC_API_Filter_Params_t'
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Clearing all filter parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Clearing atleast one filter params failed
 *
*/
SYSTEM_STATUS CMDC_API_Clear_Filter(CMDC_API_Request_Handle request_handle,
                                    uint32_t num_filters,
                                    CMDC_API_Filter_Params_t *filter_params);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * Clear the sort parameters (few or All) for the request handle.
 *
 * @param[in]
 * request_handle       - Client's request Handle registered with CMDC
 * @param[in]
 * num_sort_criteria    - Number of sort parms passed in 'sort_params'
 *                      - Deletes all Sort set until now for this request if num_sort = 0
 * @param[in]
 * sort_params          - List of sort params of the type 'CMDC_API_Sort_Parameters_t'
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Clearing all sort parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Clearing atleast one sort params failed
 */

SYSTEM_STATUS CMDC_API_Clear_Sort(CMDC_API_Request_Handle request_handle,
                                  uint32_t num_sort_criteria,
                                  CMDC_API_PB_Sort_Type_t *sort_params);
/** @endcond */


/*!
 * @brief
 * Filter / Sort Info to configure the filter parameters for the request.
 */

typedef struct
{
   uint32_t                 num_of_config_values;      /*!< @brief Number of filter values associated to the union of 'value' */
   uint32_t                 config_data_type;          /*!< @brief Data type to be associated to the member in the union of 'value' . Refer CMDC_API_FILTER_SORT_CONFIG_DATA_TYPE_ */

   /*!
    * @brief
    * values of Filter / Sort Info to configure the filter parameters for the request.
    */
   union
   {
     uint32_t               *int_value;         /*!< @brief Array of Integer[<=32] values */
     SYSTEMSTRING_Handle    *str_handle;        /*!< @brief Array of string values */
     xint64_t               *int64_value;       /*!< @brief Array of Integer[64] values */
   }value;
}CMDC_API_Filter_Sort_Config_Values_t;


/** @cond PUBLIC_API */
/*!
 * @brief
 *
 * Creates & Associates the filter /sort parameters for the request handle.
 *
 * 1) If the same filter / sort paramters are given with 'filter_sort_name' and new set of 'filter_sort_config_info' values, new values will only be taken. i.e 'overwrite'.
 * 2) If 'filter_sort_name' is NULL, values in 'filter_sort_config_info' will be simply copied onto CMDC Client's request URI.
 *
 * @param[in]
 * request_handle           - Client's request Handle registered with CMDC
 * @param[in]
 * filter_sort_name         - Name of the filter / sort field. This is the keyword of the filter word.
 *                          - This is to simplify the job for caller - where caller can overwrite the values for same keyword later.
 *                          - Can be NULL.
 * @param[in]
 * filter_sort_config_info  - List of filter / sort params of the type 'CMDC_API_FILTER_SORT_CONFIG_DATA_TYPE_' & corresponding values. Mandatory Non NULL parameter.
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Setting the filter parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Setting the filter params is failed due to invalid / NULL values for request_handle, filter_sort_config_info.
 */

SYSTEM_STATUS CMDC_API_Create_FilterSortParams(CMDC_API_Request_Handle request_handle,
                                              uint8_t *filter_sort_name,
                                              CMDC_API_Filter_Sort_Config_Values_t *filter_sort_config_info);

/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * Causes tha actual request to be performed.
 * 1) CMDC-C takes all the properties associated in the CMDC_API_Request_Configure()
 * 2) CMDC-C gets filter and sort params associated to the request handle.
 * 3) Validate all the above parameters at each API level and here as well - if required
 * 4) Build the request string for CMDC Server using the above (1) to (3)
 * 5) Perform the request - which is: Send the request to CMDC Server.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 *
 *
 * @retval CMDC_API_STATUS_OK - if request is performed successfully.
 * @retval CMDC_API_STATUS_FAILED - if request is failed, because if parameters are not good or if CMDC is sleeping
 *                                or if a request is already going on for the same request_handle.
 * @retval CMDC_API_STATUS_UNAVAILABLE - if CMDC is unavailable/disabled.
 * @retval CMDC_API_STATUS_REQUEST_IN_PROGRESS - if the same request_handle is already requested to 'Perform' and in progress for send / receive.
 */
SYSTEM_STATUS CMDC_API_Perform_Request(CMDC_API_Request_Handle request_handle);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * Cancels a created/performed request.
 *
 * 1) Canceling the request can be done - only if 'Perform' is failed.
 * 2) After CMDC Client notified of the response, Cancelling the request does not make any sense, so Cancel will be failed.
 * 3) Cancelling the performed 'In Progress' request_handle will eventually free up the response being received / processed in the CMDC Client.
 *  So, CMDC Client will not notify (CMDC_API_ResponseListenerCb) any response, if Cancel is done.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 *
 *
 * @retval CMDC_API_STATUS_OK - if request is cancelled successfully.
 * @retval CMDC_API_STATUS_FAILED - if cancellation is failed, because if the request is not yet performed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS CMDC_API_Cancel_Request(CMDC_API_Request_Handle request_handle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * 1) Destroys a created/performed/cancelled request.
 * 2) Releases all resources associted with the request_handle internally in CMDC.
 * 3) If the request is performed, but not cancelled yet:
 *   This API implicitly cancels the request and destroys the request
 * 4) request_handle and response_handle are dependant entities.
 *   i) So, to receive the response, Client should retain the request - until he gets callback from CMDC.
 *   ii) If Caller destroys the request - before he receives callback, then CMDC will cancel & destroy - both the request and response.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 *
 *
 * @retval CMDC_API_STATUS_OK - if request is destroyed successfully.
 * @retval CMDC_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS CMDC_API_Destroy_Request(CMDC_API_Request_Handle request_handle);
/** @endcond */



/*!
 * @brief
 * Retrieval of response:
 *
 * STEP-01:
 * Once response is received, caller can retrieve properties of the top-level object
 * The functions for retrieval of a property are the same whether the object is the
 * top-level one or not.
 * For example, if the top-level object is a list of contents, it can be retrieved as
 * an array of properties having ID CONTENT_ID.
 *        If caller knows that a property is a "singleton" not an array, then there is no need
 *        to call CMDC_API_Get_PropertyCount().
 *        User can go to STEP-02.
 */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns number of elements for the given property in the object
 *
 *
 * @param[in]
 * object_handle    - Handle to the object at any level in the heirarchy
 *                    (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * @param[in]
 * propID           - One of the property in cmdc_property.h
 *
 * @param[out]
 * numElmts         - Number of elements for the specified property in the object_handle
 *

 * @retval CMDC_API_STATUS_OK - if the count is retrieved successfully for the list_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for list_handle, numElmts.
 *
 */

SYSTEM_STATUS CMDC_API_Get_PropertyCount(CMDC_API_Object_Handle object_handle, uint32_t propID, uint32_t *numElmts);
/** @endcond */

/*!
 * @brief
 * Retrieval of response:
 *
 * STEP-02: Retrieve the values of the property using any one of the GetPropertyByType() APIs listed below.
 *
 */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of bool values of the property listed in 'cmdc_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 * @param[in]
 * property_id   - One of the property ID in
 * @param[in]
 * uiIndex  - Index to begin within the list of values
 *
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *          -[out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values - single or array of bool values for the specified property in the object_handle.
 *      - Must be allocated by caller.
 *
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Get_PropertyBool(CMDC_API_Object_Handle object_handle,
                                        uint32_t property_id,
                                        uint32_t uiIndex,
                                        uint32_t *numElmts,
                                        CMDC_API_Boolean_Type_t *values);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of object handles of the Object Property listed in 'cmdc_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * @param[in]
 * property_id - One of the Object property ID in 'cmdc_property.h'
 *
 * @param[in]
 * uiIndex - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts  -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *           -[out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values - single or array of object handles for the specified object property in the object_handle.
 *      - Must be allocated by caller.
 *
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Get_PropertyObject(CMDC_API_Object_Handle object_handle,
                                          uint32_t property_id,
                                          uint32_t uiIndex,
                                          uint32_t *numElmts,
                                          CMDC_API_Object_Handle *values);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMSTRING_Handle of the property listed in #'cmdc_property.h'
 * CMDC-C will make a clone of SYSTEMSTRING_Handle (from the source SYSTEMSTRING_Handle of CMDC-C) and pass it to the caller.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * @param[in]
 * property_id   - One of the String property ID in 'cmdc_property.h'
 *
 * @param[in]
 * uiIndex  - Index to begin within the list of values
 *
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *          -[out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values - single or array of SYSTEMSTRING_Handle for the specified property in the object_handle.
 *        - Must be allocated by caller.
 *
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Create_PropertyString(CMDC_API_Object_Handle object_handle,
                                             uint32_t property_id,
                                             uint32_t uiIndex,
                                             uint32_t *numElmts,
                                             SYSTEMSTRING_Handle *values);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMLOCATOR_Handle of the property listed in 'cmdc_property.h'
 * CMDC-C will make a clone of SYSTEMLOCATOR_Handle (from the source SYSTEMLOCATOR_Handle of CMDC-C) and pass it to the caller.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * @param[in]
 * property_id        - One of the String property ID in 'cmdc_property.h'
 *
 * @param[in]
 * uiIndex       - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *          -[out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values  - single or array of SYSTEMLOCATOR_Handle for the specified property in the object_handle.
 *         - Must be allocated by caller.
 *
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Create_PropertyLocator(CMDC_API_Object_Handle object_handle,
                                              uint32_t property_id,
                                              uint32_t uiIndex,
                                              uint32_t *numElmts,
                                              SYSTEMLOCATOR_Handle *values);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMLANG_ISO639 of the property listed in 'cmdc_property.h'
 * CMDC-C will make a clone of SYSTEMLANG_ISO639 (from the source SYSTEMLANG_ISO639 of CMDC-C) and pass it to the caller.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * @param[in]
 * property_id - One of the String property ID in 'cmdc_property.h'
 *
 * @param[in]
 * uiIndex - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts  -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *           -[out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values - single or array of SYSTEMLANG_ISO639 for the specified property in the object_handle.
 *        - Must be allocated by caller.
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Create_PropertyLang(CMDC_API_Object_Handle object_handle,
                                           uint32_t property_id,
                                           uint32_t uiIndex,
                                           uint32_t *numElmts,
                                           SYSTEMLANG_ISO639 *values);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMTIME_TIMEDATE of the property listed in 'cmdc_property.h'
 * CMDC-C will make a clone of SYSTEMTIME_TIMEDATE (from the source SYSTEMTIME_TIMEDATE of CMDC-C) and pass it to the caller.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * @param[in]
 * property_id - One of the String property ID in 'cmdc_property.h'
 *
 * @param[in]
 * uiIndex - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *          -[out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values - single or array of SYSTEMTIME_TIMEDATE for the specified property in the object_handle.
 *        - Must be allocated by caller.
 *
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Create_PropertyTime(CMDC_API_Object_Handle object_handle,
                                           uint32_t property_id,
                                           uint32_t uiIndex,
                                           uint32_t *numElmts,
                                           SYSTEMTIME_TIMEDATE *values);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of integer values of the property listed in 'cmdc_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * @param[in]
 * property_id - One of the property ID in 'cmdc_property.h'
 *
 * @param[in]
 * uiIndex - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *          -[out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values - single or array of 32 bit unsigned integer values for the specified property in the object_handle.
 *        - Must be allocated by caller.
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Get_PropertyInt(CMDC_API_Object_Handle object_handle,
                                       uint32_t property_id,
                                       uint32_t uiIndex,
                                       uint32_t *numElmts,
                                       uint32_t *values);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of integer values of the property listed in 'cmdc_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * @param[in]
 * property_id - One of the property ID in 'cmdc_property.h'
 *
 * @param[in]
 * uiIndex - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *          -[out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values - single or array of 64 bit integer values for the specified property in the object_handle.
 *        - Must be allocated by caller.
 *
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Get_PropertyInt64(CMDC_API_Object_Handle object_handle,
                                         uint32_t property_id,
                                         uint32_t uiIndex,
                                         uint32_t *numElmts,
                                         xuint64_t *values);
/** @endcond */

/*!
 * @brief
 * Retrieve key-value Pairs from a dynamic object. Keys and Values are returned in separate
 * arrays provided by the client. Key and an index "i" corresponds to a value at the same index.
 * Keys are returned as sysloc's
 *
 * @param[in]
 * parentObjHandle :object handle of the parent.
 *
 * @param[in]
 * dynamicKeyPropId : property id of the key
 *
 * @param[in]
 * dynamicValuePropId : property id of the Value
 *
 * @param[in,out]
 * numOfDynamicKVPair : IN:   number of KV Pairs to retrieve
 *                     OUT:   number of KV Pairs retrieved
 *
 * @param[in]
 * indx : starting index to retrieve from
 *
 * @param[out]
 * keyList - SYSTEMLOCATOR Handles for the dynamic keys
 *
 * @param[out]
 * valList - Input Array provided by client to populate the
 *           object Handles for the dynamic values
 *
 * @retval CMDC_API_STATUS_OK - Success
 * @retval CMDC_API_STATUS_FAILED - Error
 *
 */

SYSTEM_STATUS CMDC_API_Get_DynamicSyslocKvPairs(CMDC_API_Object_Handle parentObjHandle,
                                                uint32_t dynamicKeyPropId,
                                                uint32_t dynamicValuePropId,
                                                uint32_t *numOfDynamicKVPair,
                                                uint32_t indx,
                                                SYSTEMLOCATOR_Handle *keyList,
                                                CMDC_API_Object_Handle *valList );



/** @cond PUBLIC_API */
/*!
 * @brief
 *  Destroy Response associated to the CMDC Client's response handle given to the caller
 *
 * 1) Destroying the response will clean up the response alone. It does not impact anything related to the request.
 * 2) request_handle and response_handle are dependant entities.
 *   i) So, to receive the response, Client should retain the request - until he gets callback from CMDC.
 *   ii) If caller destroys the request - before he receives callback, then CMDC will cancel & destroy - both the request and response.
 *
 * @param[in]
 * client_handle - Client's Handle registered with CMDC
 *
 * @param[in]
 * response_handle - Handle to the response given to the caller in the CMDC_API_ResponseListenerCb()
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Destroy_Response() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Destroy_Response() failed
 */
SYSTEM_STATUS CMDC_API_Destroy_Response(CMDC_API_Client_Handle client_handle, CMDC_API_Object_Handle response_handle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Clones the request handle
 *
 * 1) Creates new request handle
 * 2) Copies all the filter, sort and configuration info from from the source request to destination request handle
 *
 * @param[in]
 * request_handle - Request which is already created and configured
 *
 * @param[out]
 * cloned_request_handle - pointer to cloned request handle
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Clone_Request() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Clone_Request() failed
 */
SYSTEM_STATUS CMDC_API_Clone_Request(CMDC_API_Request_Handle request_handle,
                                     CMDC_API_Request_Handle *cloned_request_handle);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets number of values for a filter param for a particular the request handle
 *
 * @param[in]
 * request_handle - Request handle associated filter parameter
 *
 * @param[in]
 * filter_param_id - filter parameter, whose value count to be retireved
 *
 * @param[out]
 * num_of_values - ponter to cloned request handle
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Get_NumberOfFilterParamValues() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Get_NumberOfFilterParamValues() failed
 */
SYSTEM_STATUS CMDC_API_Get_NumberOfFilterParamValues(CMDC_API_Request_Handle request_handle,
                                                     CMDC_API_Filter_Params_t filter_param_id,
                                                     uint32_t *num_of_values);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets all the values set for the filter param
 *
 * @param[in]
 * request_handle - Request handle associated filter parameter
 * @param[in]
 * filter_param_id - filter parameter, whose values to be retireved
 * @param[in]
 * uiIndex - indicates from which index the retrieval should start
 * @param[in]
 * num_of_values - number of values to be retrieved
 *
 * @param[out]
 * values - pointer to array of values
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Get_FilterParam() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Get_FilterParam() failed
 */
SYSTEM_STATUS CMDC_API_Get_FilterParam(CMDC_API_Request_Handle request_handle,
                                       CMDC_API_Filter_Params_t filter_param_id,
                                       uint32_t uiIndex,
                                       uint32_t num_of_values,
                                       CMDC_API_Filter_Sort_Value_t *values);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets number of values for a filter param for a particular the request handle
 *
 * @param[in]
 * request_handle - Request handle associated sort parameter
 * @param[in]
 * sort_criteria - sort criteria, whose value count to be retireved
 *
 * @param[out]
 * num_of_values - ponter to cloned request handle
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Get_NumberOfSortParamValues() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Get_NumberOfSortParamValues() failed
 */
SYSTEM_STATUS CMDC_API_Get_NumberOfSortParamValues(CMDC_API_Request_Handle request_handle,
                                                   CMDC_API_PB_Sort_Type_t sort_criteria,
                                                   uint32_t *num_of_values);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets all the values set for the sort parameter
 *
 * @param[in]
 * request_handle - Request handle associated filter parameter
 * @param[in]
 * sort_criteria - sort parameter, whose values to be retireved
 * @param[in]
 * uiIndex - indicates from which index the retrieval should start
 * @param[in]
 * num_of_values - number of values to be retrieved
 *
 * @param[out]
 * sort_direction - sort direction is filled
 * @param[out]
 * values - pointer to array of values
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Get_SortParam() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Get_SortParam() failed
 */
SYSTEM_STATUS CMDC_API_Get_SortParam(CMDC_API_Request_Handle request_handle,
                                     CMDC_API_PB_Sort_Type_t sort_criteria,
                                     uint32_t uiIndex,
                                     CMDC_API_PB_Direction_t *sort_direction,
                                     uint32_t num_of_values,
                                     CMDC_API_Filter_Sort_Value_t *values);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Clones the object handle
 *
 * 1) Creates new object handle
 * 2) Copies all the data
 *
 * @param[in]
 * object_handle - object which is already returned
 *
 * @param[out]
 * cloned_object_handle - pointer to cloned object handle
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Clone_Object() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Clone_Object() failed
 */
SYSTEM_STATUS CMDC_API_Clone_Object(CMDC_API_Object_Handle object_handle,
                                    CMDC_API_Object_Handle *cloned_object_handle);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  destroys the object handle
 *
 * 1) deletes all SYSTEM Handles
 * 2) frees allocated memory
 *
 * @param[in]
 * client_handle - The client handle to which the object handle belongs
 * @param[in]
 * object_handle - object which is already returned
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Destroy_Object() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Destroy_Object() failed
 */
SYSTEM_STATUS CMDC_API_Destroy_Object(CMDC_API_Client_Handle client_handle, CMDC_API_Object_Handle object_handle);

/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  Given the request-handle, this function provides extended error information
 *
 * @param[in]
 * requestHndl - request handle of a particular request
 * @param[out]
 * extndErrInfo - extended error information
 *
 * It is expected that client calls CMDC_API_Free_ExtendedErrorInfo() to free-up
 * memory allocated during this call.
 *
 * @retval  CMDC_API_STATUS_OK    if able to provide the error information
 * @retval  !CMDC_API_STATUS_OK   Otherwise
 */
SYSTEM_STATUS CMDC_API_Get_ExtendedErrorInfo(CMDC_API_Request_Handle requestHndl,
                                             CMDC_API_Extended_Error_Response_t **extndErrInfo);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * This function frees-up the memory allocated during CMDC_API_Get_ExtendedErrorInfo().
 * @param[in]
 * extndErrInfo - pointer returned during CMDC_API_Get_ExtendedErrorInfo() call
 *
 * @retval  CMDC_API_STATUS_OK    success
 * @retval  !CMDC_API_STATUS_OK   Otherwise
 */
SYSTEM_STATUS CMDC_API_Free_ExtendedErrorInfo(CMDC_API_Extended_Error_Response_t *extndErrInfo);
/** @endcond */


/*!
* @brief
* List of HTTP communication options
*/
typedef enum
{
    CMDC_API_COMM_S_HTTP_REQ_HOST_HEADER      /*!< @brief value of HOST entity header in HTTP GET/POST requests */
}CMDC_API_COMM_OPTIONS;


/*!
* @brief
* Union containing each datatype, for supplying value for each option.
*/
typedef union
{
    uint32_t int_value;     /*!< @brief Supply this if option expects integer input */
    SYSTEMSTRING_Handle string_value;   /*!< @brief Supply this if option expects string input */
}CMDC_API_Comm_Option_value_t;

/*!
* @brief
* Info about options related to CMDC-HTTP communication
*/
typedef struct
{
   CMDC_API_COMM_OPTIONS option;    /*!< @brief Option to configure/override */
   uint32_t num_values;             /*!< @brief number of option values */
   CMDC_API_Comm_Option_value_t *option_value;/*!< @brief value for the option */

}CMDC_API_Comm_Options_t;


/** @cond PUBLIC_API */
/*!
* @brief
* Configure CMDC-HTTP configuration related parameters for the request.
* IMPORTANT : This logic of completely using client supplied headers or to
* completely use the default headers(g_cmdcHttpHostHeader) stops us from
* allowing the clients to overried only selected fields and still retain
* other default header fields. This functionality is not required as of now
* as there no mutliple header fileds being used.
*
* @param[in]
* request_handle - Client's request handle registered with CMDC-C
*
* @param[in]
* num_options - Number of options passed in 'options'
*
* @param[in]
* options - List of options and corresponding values of the type 'CMDC_API_Comm_Options_t'
*
*
* @retval CMDC_API_STATUS_OK - if setting is successful
* @retval CMDC_API_STATUS_INVALID_PARAMETER - if invalid parameter passed
* @retval CMDC_API_STATUS_FAILED - Otherwise
*/
/* ULive01505027 */
SYSTEM_STATUS CMDC_API_Set_CommunicationParams(CMDC_API_Request_Handle request_handle,
                                               uint32_t num_options,
                                               CMDC_API_Comm_Options_t *options);
/** @endcond */

/** @cond PUBLIC_API */
/*!
* @brief
* This function is used to set entitled offer list array in CMDC client.
* The entitled offer list set here is used to determine the enittlement status of a content by
* CMDC_API_Util_GetContentEntitlementStatus
* @param[in]
* num_offer_ids -  number of Entitled offer ids.
*
* @param[in]
* entitled_offer_id_list - List of Entitled offer ids.
*
*
* @retval CMDC_API_STATUS_INVALID_PARAMS - if any of the params are NULL or zero.
* @retval CMDC_API_STATUS_OK - if the list of entitled offer id's is set successfully.
* @retval CMDC_API_STATUS_FAILED - Otherwise.
*/
SYSTEM_STATUS CMDC_API_SetEntitledOfferIDList(uint32_t num_offer_ids,
                                              const uint32_t*entitled_offer_id_list);
/** @endcond */
/** @cond PUBLIC_API */
/*!
 * @brief
 *   CMDC_API_OfferCookieListener is the callback function, which will be called with new/updated offer cookie.
 *
 * @param[in]
 * offerCookie - offerCookie is a character buffer storing the offer cookie.
 * @param[in]
 * cookieSize - size of the offer cookie stored.
 *
 */
typedef void(*CMDC_API_OfferCookieListener)(const uint8_t *offerCookie,uint32_t cookieSize);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Sets the offer cookie listener.
 *
 * @param[in]
 * offerCookieListener - The listener, which will be called by CMDC-C when there is an offer cookie sent by CMDC-S.
 *
 * @retval CMDC_API_STATUS_OK     if CMDC_API_SetOfferCookieListener() is successful.
 * @retval CMDC_API_STATUS_FAILED if CMDC_API_SetOfferCookieListener() is Failed
 * @retval CMDC_API_STATUS_INVALID_PARAMS - if any of the params are NULL or zero.*/
SYSTEM_STATUS CMDC_API_SetOfferCookieListener(CMDC_API_OfferCookieListener offerCookieListener);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * It stores offerCookie value in CMDC-C set by the client.
 *
 * @param[in]
 * offerCookie - character buffer to store offerCookie.
 *
 * @retval CMDC_API_STATUS_OK  if  CMDC_API_SetOfferCookie is successfull.
 * @retval CMDC_API_STATUS_FAILED  if CMDC_API_SetOfferCookie id Failed
 * @retval CMDC_API_STATUS_INVALID_PARAMS - if any of the params are NULL or zero.*/
SYSTEM_STATUS CMDC_API_SetOfferCookie(const uint8_t *offerCookie);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * ClearOfferCookie function removes the stored offerCookie in CMDC-C.
 *
 *
 * @retval CMDC_API_STATUS_OK    if offerCookie is succesfully deleted
 * @retval CMDC_API_STATUS_FAILED if offerCookie is failed to deleted */
SYSTEM_STATUS CMDC_API_ClearOfferCookie(void);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  This API is used to check the availability of CMDC at run-time.
 * @param[in]
 *  clientHandle : The Client which wants the status of the CMDC
 * @param[in]
 *  CMDCHealthStatusCallback : The callback registered by the SPM to get the CMDC availability status
 * @param[in]
 *  userTag : The userTag
 * @retval CMDC_API_STATUS_OK     if CMDC_API_CMDCServerHealth is successful.
 * @retval CMDC_API_STATUS_FAILED if CMDC_API_CMDCServerHealth is Failed

 * @note : This API will work only for SPM client, this API will not work with 2clients
    We are just checking whether CMDC server is contactable or not hence not considering TWC/CMDC status.
    Any response is treated as CMDC is contactable

 */
SYSTEM_STATUS CMDC_API_CMDCServerHealth(CMDC_API_Client_Handle clientHandle,
                                            CMDC_API_CMDCHealthStatusCb CMDCHealthStatusCallback,
                                            uint32_t userTag);
/** @endcond */

/*!
 * @brief
 * Pseudo Code for ----------------CONTENT LIST REQUEST -----------------:
 *
 *
 * CMDC_API_ResponseListenerCb TestResponseCallback;
 *
 *
 * uint32_t CriticsID;
 *
 * SYSTEM_STATUS Test_RequestContentList()
 * {
     CMDC_API_Client_Handle client_handle;
     CMDC_API_Object_Handle object_handle;
     CMDC_API_Request_Handle request_handle;
     CMDC_API_PropertyCollection_Handle propCollnHandle;
     CMDC_API_Request_Config_Params_t configParams;

     uint32_t propId[4];
     int8 newPropSize[3][20];
     CMDC_API_Filter_Info_t   filter_info;
     CMDC_API_Sort_Info_t     sort_info;
     SYSTEMLANG_ISO639 lang;

 // -- STEP-1

      // Register the client - if not registered yet.
      CMDC_API_Register_Client("Test", &client_handle);

 // -- STEP-2


      // Create the request handle in the first place.
      CMDC_API_Create_RequestHandle(client_handle, &request_handle);

 // -- STEP-3

      //Init & Prepare - known Prop ID enums - which user wants to have in the response.
      propId[0]=CMDC_API_PROPERTY_CONTENT_I_SCORE;
      propId[1]=CMDC_API_PROPERTY_CONTENT_S_TITLE;
      propId[2]=CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA;


 // -- STEP-4

     //Unknown property which user is interested in, but does not exist in 'cmdc_property.h'.
     // Assume there is new propery Content:Critics is added.
     // Content - is known/existing object. Only Critics is the new String property which is added newly in the "Content" object.

     CMDC_API_Create_PropertyId("Content", "Critics", &propId[3]);
     CriticsID = propId[3];

 // -- STEP-5

     //Now, link all what user wants to have in the response.
     CMDC_API_Create_PropertyCollection(client_handle, 4, propId, &propCollnHandle);

 // -- STEP-6

     //Init Filter params.
     filter_info.filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
     filter_info.num_of_values = 1;

     //Init filter_info.value.syslang_handle - with desired value of SYSTEMLANG_ISO639 lang .

     // Set Filter params.
     CMDC_API_Set_FilterParams(request_handle, 1, &filter_info);

 // -- STEP-7

     //Init Sort params. Sort by time.

     sort_info.sort_criteria = CMDC_API_PB_SORT_TYPE_BROADCAST_DATETIME;
     sort_info. sort_direction = CMDC_API_SORT_DIRECTION_FORWARD;

     sort_info.num_of_values = 0;

    // Set Sort params.
    CMDC_API_Set_SortParams(request_handle, 1, &sort_info);

 // -- STEP-8

    // Init Request Config Params
    configParams.reqID = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    configParams.prop_collection_handle = propCollnHandle;
    configParams.prop_set_id = NULL;  // so that CMDC client will compute it; alternatively,
                                      // If client knows PSET name, this should be filled with the proper PSET name.
    configParams.callback = TestResponseCallback;

    //Init configParams.user_tag - if required.

    //Configure the request.
    CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, &configParams);

 // -- STEP-9

    //Perform the request.
    CMDC_API_Perform_Request(request_handle);

 * }
 */


/*!
 * @brief
 * Pseudo Code for ----------------CONTENT LIST RESPONSE -----------------:

   uint32_t response_handle;
   unit32_t content_count;

   void TestResponseCallback(CMDC_API_Notify_Response_t  *response)
   {

 // -- STEP-1

     // CMDC_API_ResponseListenerCb() is happening in CMDC-C Context. Copy the required and come out of CMDC-C context
     // Copy response_handle
     // Copy other fields in CMDC_API_Notify_Response_t - if required.

     response_handle = response->response_handle;
   }


// Caller's Context.

    Test_ParseResponse()
    {

      // For example, response has 3 contents;
      //            Each content has 2 Media objects, 1 Title, 1 Score and 1 Critics string
      //            Each Media Object has 1 URI, 1 Type (known values to CMDC-C)


     CMDC_API_Object_Handle content_handles[3], media_handles[2], credit_handle;
     SYSTEMSTRING_Handle titleHandle, criticsHandle;

     uint32_t iterator, content_count;
     uint32_t score_indx, score_count, score_value; // score_value may need array - if content holds array of scores
     uint32_t title_indx, title_count;
     uint32_t media_indx, media_count;
     uint32_t critics_indx, critics_count;
     uint32_t creditSize;

 // -- STEP-2 [[Top Level Object]]


     // Get the count for Top level object 'Content'

     CMDC_API_Get_PropertyCount(response_handle, CMDC_API_PROPERTY_CONTENT_OBJECT, &content_count);

     // content_count is returned as 3.

     // response_handle points to the list_handle. So, get the list of object_handles of Content.

     CMDC_API_Get_PropertyObject(response_handle, CMDC_API_PROPERTY_CONTENT_OBJECT, content_count, content_handles);

     // Iterate through the Contents to read property & values available in the Content object

      for(iterator = 0; iterator < content_count; iterator++)
      {

 // -- STEP-3 [[Known Properties]]

         // Get the count for list of known propery IDs in 'cmdc_property.h'.

         CMDC_API_Get_PropertyCount(content_handles[iterator], CMDC_API_PROPERTY_CONTENT_I_SCORE, &score_count);

         // Get the values for list of known propery IDs in 'cmdc_property.h'.

         for(score_indx = 0; score_indx < score_count; score_indx++)
         {
           CMDC_API_Get_PropertyInt(content_handles[iterator], CMDC_API_PROPERTY_CONTENT_I_SCORE, score_indx, 1, &score_value);
         }

         // Get the count for Title

         CMDC_API_Get_PropertyCount(content_handles[iterator], CMDC_API_PROPERTY_CONTENT_S_TITLE, &title_count);

         // Get the value for Title

         for(title_indx = 0; title_indx < title_count; title_indx++)
         {
           CMDC_API_Get_PropertyInt(content_handles[iterator], CMDC_API_PROPERTY_CONTENT_I_SCORE, title_indx, 1, &titleHandle);
         }

 // -- STEP-4 [[Known Objects]]

        // Get the count of sub level objects (Media List or Credit List) within the Content

         CMDC_API_Get_PropertyCount(content_handles[iterator], CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA, &media_count);

        // Get the list of object handles if the Content has list of sub level objects (Media List or Credit List) in it.

         CMDC_API_Get_PropertyObject(content_handles[iterator], CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA, 0, media_count, media_handles);

         for(media_indx = 0; media_indx < media_count; media_indx++)
         {

 // -- STEP-5 [[Known Properties in Known Objects]]

            // Iterate within the Media List to read the properties of Media Object.

            // Read CMDC_API_PROPERTY_MEDIA_S_URI and CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE for each Media object here.
         }

 // -- STEP-6 [[Unknown Properties]]


         //For unknown properties - which are not listed in 'cmdc_property.h', follow the similar approach, using the propID - which is already created.

         // Get the count for this prop ID 'CriticsID'.

         CMDC_API_Get_PropertyCount(content_handles[iterator], CriticsID, &critics_count);

         // Get the values for Critics residing in the 'Content'.

         for(critics_indx = 0; critics_indx < critics_count; score_indx++)
         {
           CMDC_API_Create_PropertyString(content_handles[iterator], CriticsID, critics_indx, 1, &criticsHandle);
         }
      }

    }


 */

/**
 *@}
 * End of group
*/

#ifdef __cplusplus
}
#endif



#endif/* _CMDC_API_PB_H */

