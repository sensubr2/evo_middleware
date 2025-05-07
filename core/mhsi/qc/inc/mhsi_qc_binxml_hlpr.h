/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : CORE
*  Task/Module Name         : MH.SI
*  File Name                : mhsi_qc_binxml_hlpr.h
*  Author                   : Srinivasa Gopala P K
*  Originated               : 27/04/10
*
*  Description              : Header file for MH.SI QC interactions with BinXML.
*                             It exposes all the data structures and functions
*                             used for the above purpose.
*
******************************************************************************/
#ifndef __INC_BINXML_HELPER__
#define __INC_BINXML_HELPER__

/*! \file mhsi_qc_binxmlhlpr.h
 *  \brief  Header file for MH.SI QC interactions with BinXML.It exposes all
 *          the data structures and functions used for the above stated purpose.
 */

/******************************************************************************
##############################################################
#                                 Defines of MHSI.                             #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_qc_binxml_defines
  * @{
  */

/*!
 *  \brief –  Maximum number of schemas.
 */
#define MHSI_QC_MAX_NUM_OF_SCHEMAS (5U)

/*!
 *  \brief –  The number of groups the content can concurrently belong to.
 */
#define MHSI_QC_MAX_GROUP_ASSOCIATIONS_PERMISSIBLE (16) /* Value as in MHSI v12 schema */

/*!
 *  \brief –  The number of supported languages on the platform.
 */
#define MHSI_QC_MAX_NUM_OF_LANGUAGES (3)

/*!
 *  \brief –  The number of countries imprinted with the footprint.
 */
#define MHSI_QC_MAX_IMPRINTED_COUNTRIES (3)

/*!
 *  \brief –  is dependent on the number of defined purchase models and
 *            currencies defined for the platform.
 */
#define MHSI_QC_MAX_PRICE_OCCURRENCES (4)

/*!
 *  \brief –  BinXML decoder handler initialised.
 */
#define MHSI_QC_DECODER_HANDLER_INITIALISED (1U)

/*!
 *  \brief –  BinXML decode in progress.
 */
#define MHSI_QC_DECODE_IN_PROGRESS (2U)

/*!
 *  \brief –  Destroy decoder in case of update.
 */
#define MHSI_QC_DESTROY_THE_DECODER (4U)


#define MHSI_QC_ISO_CURRENCY_CODE_LENGTH        (3)

#define MHSI_QC_ISO_LANGUAGE_CODE_LENGTH        (3)

#define MHSI_QC_ISO_COUNTRY_CODE_LENGTH         (4)

#define MHSI_QC_MAX_IPPV_CODE_SIZE              (100)

#define MHSI_QC_MAX_NASP_SIZE                   (350)

#define MHSI_QC_MAX_OPPV_CODE_SIZE              (5)

#define MHSI_QC_MAX_AUDIO_OCCURRENCES           (8)

#define MHSI_QC_MAX_SUBTITLE_OCCURRENCES        (8)

typedef uint32_t MHSI_QC_CONT_SCHEMA_FIELD;

#define MHSI_QC_CONT_SCHEMA_FIELD_DESCR             (0x00000001U)
#define MHSI_QC_CONT_SCHEMA_FIELD_GROUP             (0x00000002U)
#define MHSI_QC_CONT_SCHEMA_FIELD_FLAGS             (0x00000004U)
#define MHSI_QC_CONT_SCHEMA_FIELD_GENRE_RATING      (0x00000008U)
#define MHSI_QC_CONT_SCHEMA_FIELD_MATERIAL_LIST     (0x00000010U)
#define MHSI_QC_CONT_SCHEMA_FIELD_MEDIA_LIST        (0x00000020U)
#define MHSI_QC_CONT_SCHEMA_FIELD_EVT_HDL           (0x00000040U)

typedef uint32_t MHSI_QC_GRP_SCHEMA_FIELD;

#define MHSI_QC_GRP_SCHEMA_FIELD_DESCR              (0x00000001U)
#define MHSI_QC_GRP_SCHEMA_FIELD_MEMBER             (0x00000002U)
#define MHSI_QC_GRP_SCHEMA_FIELD_CHILD_GROUPS       (0x00000004U)
#define MHSI_QC_GRP_SCHEMA_FIELD_GROUP_IDENTIFIER   (0x00000008U)

typedef uint32_t MHSI_QC_EVT_SCHEMA_FIELD;

#define MHSI_QC_EVT_SCHEMA_FIELD_OPPV           (0x00000001U)
#define MHSI_QC_EVT_SCHEMA_FIELD_PURCHASE       (0x00000002U)
#define MHSI_QC_EVT_SCHEMA_FIELD_IPPV           (0x00000004U)
#define MHSI_QC_EVT_SCHEMA_FIELD_CA_INFO        (0x00000008U)
#define MHSI_QC_EVT_SCHEMA_FIELD_COPY_CTRL      (0x00000010U)
#define MHSI_QC_EVT_SCHEMA_FIELD_AUDIO          (0x00000020U)
#define MHSI_QC_EVT_SCHEMA_FIELD_SUBTITLE       (0x00000040U)
#define MHSI_QC_EVT_SCHEMA_FIELD_REC_REPLAY     (0x00000080U)

typedef uint32_t MHSI_QC_SVC_SCHEMA_FIELD;

#define MHSI_QC_SVC_SCHEMA_FIELD_SERVICE_FLAGS       (0x00000001u)     /*!< service flags for a particular service */
#define MHSI_QC_SVC_SCHEMA_FIELD_URI		         (0x00000002u)     /*!< URI for a particular service */
#define MHSI_QC_SVC_SCHEMA_FIELD_OFFER_ID            (0x00000004u)     /*!< Offer ID for a particular service */
#define MHSI_QC_SVC_SCHEMA_FIELD_STREAMING_POLICY    (0x00000008u)     /*!< streaming policy for a particular service */


typedef uint32_t MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_MASK;

#define MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_GROUP_TYPE    (0x00000001U)     /*!< service group type */
#define MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_COUNTRY       (0x00000002U)     /*!< serivice group country */
#define MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_DESCRIPTION   (0x00000004U)     /*!< service group description */
#define MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_CHILD_GROUPS  (0x00000008U)     /*!< service group child groups */

/*!
 *  \brief  Macro to get the current state of decoder.
 */
#define MHSI_QC_GET_DECODER_STATE(state, element)  ((state) & (uint8_t)(element))

/*!
 *  \brief  Macro to set the state of decoder.
 */
#define MHSI_QC_SET_DECODER_STATE(state, element)  ((state) |= (uint8_t)(element))

/*!
 *  \brief  Macro to reset the state of decoder.
 */
#define MHSI_QC_RESET_DECODER_STATE(state, element)((state) ^= (uint8_t)(element))


/*! @} */
/******************************************************************************
##############################################################
#                               Enumerations Section.                         #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_qc_binxml_enums
 * @{
 */

/*!
 *  \brief –  An enumeration of the different schema types available.
 */

typedef enum
{
    MHSI_QC_XML_SCHEMA_TYPE_CONTENT                 = 0,
    MHSI_QC_XML_SCHEMA_TYPE_GROUP                   = 1,
    MHSI_QC_XML_SCHEMA_TYPE_EVENT                   = 2,
    MHSI_QC_XML_SCHEMA_TYPE_SERVICE                 = 3,
    MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP           = 4,
    MHSI_QC_XML_SCHEMA_TYPE_INVALID                 = 5
}MHSI_QC_XML_SCHEMA_TYPE;

/*! @} */


/******************************************************************************
##############################################################
#                   Data Structures and Typedefs.            #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_qc_binxml_structs
  * @{
  */

/*!
 *  \brief –  Structure encapsulating the elements of the GroupDescriptionType.
 */

typedef struct MHSI_QC_GROUP_DESCRIPTION_TYPE_TAG
{
    uint32_t name;
    uint32_t short_descr;
    uint32_t medium_descr;
    uint32_t marketing_msg;
    uint32_t series_info;
    uint32_t lang;
}MHSI_QC_GROUP_DESCRIPTION_TYPE;

/*!
 *  \brief –  Structure encapsulating the elements of the ContentDescriptionType.
 */

typedef struct MHSI_QC_CONTENT_DESCRIPTION_TYPE_TAG
{
    uint32_t name;
    uint32_t short_descr;
    char lang[MHSI_API_ISO_LANG_CODE_LENGTH];
    uint32_t marketing_message;
}MHSI_QC_CONTENT_DESCRIPTION_TYPE;

/*!
 *  \brief –  Structure encapsulating the elements of Group-Schema's member type.
 */

typedef struct MHSI_QC_GROUP_MEMBER_TYPE_TAG
{
    uint32_t content_handle;
    uint32_t program_id;
    uint32_t expiry;
    uint16_t episode_num;   /* this maps to orderNum in member section of group binXML.
                               Every Season ID can be associated with upto 100 episode
                               numbers */
}MHSI_QC_GROUP_MEMBER_TYPE;

/*!
 *  \brief – Callback function to extract group members.
 */
typedef MHSI_INT_STATUS (*MHSI_QC_BINXML_GRP_CB)(
                                        MHSI_QC_GROUP_MEMBER_TYPE* member,
                                        void* user_param);

/*!
 *  \brief – Mutex Lock function to act on BinXML Schemas.
 */
typedef MHSI_INT_STATUS (*MHSI_QC_LOCK_SCHEMA)(void);

/*!
 *  \brief – Mutex Unlock function to act on BinXML Schemas.
 */
typedef MHSI_INT_STATUS (*MHSI_QC_UNLOCK_SCHEMA)(void);

/*!
 *  \brief –  Structure encapsulating the elements of the GroupRefType.
 */

typedef struct MHSI_QC_GROUP_REF_TYPE_TAG
{
    uint32_t group_type;
    uint32_t handle_ref;
}MHSI_QC_GROUP_REF_TYPE;

/*!
 *  \brief –  Structure encapsulating the elements of the ProgramIdType.
 */

typedef struct MHSI_QC_PROGRAM_ID_TYPE_TAG
{
    uint32_t program_id;
    uint32_t expiry;
}MHSI_QC_PROGRAM_ID_TYPE;

/*!
 *  \brief –  Structure encapsulating the elements of the ParRatingType.
 */

typedef struct MHSI_QC_PAR_RATING_TYPE_TAG
{
    uint8_t rating;
    uint8_t adult;   /* this property signifies if the event an adult event */
    char country[3]; /* ISO 3166-1 three letter country code */
}MHSI_QC_PAR_RATING_TYPE;

/*!
 *  \brief –  Structure encapsulating the elements of the RecordReplayType.
 */

typedef struct MHSI_QC_RECORD_REPLAY_TYPE_TAG
{
    uint32_t record;
    uint32_t replay;
}MHSI_QC_RECORD_REPLAY_TYPE;

/*!
 *  \brief –  Structure encapsulating the attributes of the PriceType.
 */

typedef struct MHSI_QC_PRICE_TYPE_TAG
{
    uint32_t price;
    uint32_t currency_id;
    char currency_code[MHSI_QC_ISO_CURRENCY_CODE_LENGTH];
    uint32_t exponent_delta;
}MHSI_QC_PRICE_TYPE;


/*!
 *  \brief –  Copy control type info.
 */
typedef uint32_t MHSI_QC_COPY_CONTROL_TYPE;


/*!
 *  \brief –  Audio Type
 */
typedef struct MHSI_QC_AUDIO_TYPE_TAG
{
    uint8_t audio_value;
    char lang[MHSI_QC_ISO_COUNTRY_CODE_LENGTH];

}MHSI_QC_AUDIO_TYPE;


/*!
 *  \brief –  Subtitle Type
 */
typedef struct MHSI_QC_SUBTITLE_TYPE_TAG
{
    uint8_t subtitle_value;
    char lang[MHSI_QC_ISO_COUNTRY_CODE_LENGTH];

}MHSI_QC_SUBTITLE_TYPE;

/*!
 *  \brief –  Structure encapsulating the elements of the materialList.
 */

typedef struct MHSI_QC_RELATED_MATERIAL_TYPE_TAG
{
    uint32_t handle_ref;
    uint8_t how_related;
}MHSI_QC_RELATED_MATERIAL_TYPE;

/*!
 *  \brief –  Structure encapsulating the elements of the mediaList.
 */
typedef struct MHSI_QC_MEDIA_LIST_FIELDS_TAG
{
    uint8_t       uri[MHSI_QC_SERVICE_MEDIA_LIST]; /* TBD Get the max value */
    uint8_t       type[MHSI_QC_SERVICE_MEDIA_LIST];
    uint8_t       lang[MHSI_QC_ISO_COUNTRY_CODE_LENGTH];
    uint16_t      mime_type;
    uint32_t      width;
    uint32_t      height;
}MHSI_QC_MEDIA_LIST_FIELDS;

 /*!
  *  \brief –  Structure encapsulating the XML fields of the Event Schema.
  */
typedef struct MHSI_QC_EVENT_SCHEMA_FIELDS_TAG
{
    MHSI_QC_EVT_SCHEMA_FIELD required_fields;

    char oppv_identifier[MHSI_QC_MAX_OPPV_CODE_SIZE];

    MHSI_QC_PRICE_TYPE price[MHSI_QC_MAX_PRICE_OCCURRENCES];

    char nasp[MHSI_QC_MAX_NASP_SIZE];

    MHSI_QC_COPY_CONTROL_TYPE copy_ctrl_info;

    MHSI_QC_AUDIO_TYPE audio_info[MHSI_QC_MAX_AUDIO_OCCURRENCES];

    MHSI_QC_SUBTITLE_TYPE subtitle_info[MHSI_QC_MAX_SUBTITLE_OCCURRENCES];

    MHSI_QC_RECORD_REPLAY_TYPE xtv_record_replay;

    char ippv_code[MHSI_QC_MAX_IPPV_CODE_SIZE];

    int32_t pre_buy_window;

    int32_t post_buy_window;

    int32_t price_index;

    int32_t audio_index;

    int32_t subtitle_index;

}MHSI_QC_EVENT_SCHEMA_FIELDS;

 /*!
  *  \brief –  Structure encapsulating the XML fields of the Group Schema.
  */

typedef struct MHSI_QC_GROUP_SCHEMA_FIELDS_TAG
{
    MHSI_QC_GRP_SCHEMA_FIELD required_fields;
    MHSI_QC_GROUP_DESCRIPTION_TYPE description[MHSI_QC_MAX_NUM_OF_LANGUAGES];
    MHSI_QC_GROUP_MEMBER_TYPE member;/*!< Group member information to be passed
                                          to the group_cb as a parameter.*/
    MHSI_QC_GROUP_REF_TYPE child_group[MHSI_QC_MAX_GROUP_ASSOCIATIONS_PERMISSIBLE];
                                     /*!<  Child group information to be passed
                                          to the group_cb as a parameter.*/
    MHSI_QC_BINXML_GRP_CB group_cb;  /*!< The callback function to be invoked
                                          once the info pertaining to a member
                                          of the group is found.*/
    void* user_param;                /*!< User parameter to be passed on to
                                          the group_cb. */
    int32_t description_index;       /*!< Keeps track of the number of elements
                                          of the description array filled upon
                                          decoding the BinXML fragment.*/
    int32_t child_group_index;       /*!< Keeps track of the number of elements
                                          of the group array filled upon
                                          decoding the BinXML fragment.*/
    uint16_t season_num;              /*!< Season number of event associated with
                                          the group. Each group will have a season
                                          number */
    char group_identifier[MHSI_API_MAX_GROUP_IDENTIFIER_LENGTH]; /*!< Group identifier */
}MHSI_QC_GROUP_SCHEMA_FIELDS;

 /*!
  *  \brief –  Structure encapsulating the XML fields of the Content Schema.
  */

typedef struct MHSI_QC_CONTENT_SCHEMA_FIELDS_TAG
{
    MHSI_QC_CONT_SCHEMA_FIELD required_fields;
    MHSI_QC_CONTENT_DESCRIPTION_TYPE description[MHSI_QC_CONTENT_MAX_NUM_DESCRIPTIONS];
    MHSI_QC_GROUP_REF_TYPE group[MHSI_QC_MAX_GROUP_ASSOCIATIONS_PERMISSIBLE];
    MHSI_QC_PAR_RATING_TYPE par_rating[MHSI_QC_MAX_IMPRINTED_COUNTRIES];
    MHSI_QC_PROGRAM_ID_TYPE program_id;
    MHSI_QC_RELATED_MATERIAL_TYPE related_material[MHSI_QC_MAX_RELATED_MATERIAL];
    MHSI_QC_MEDIA_LIST_FIELDS *media_list;
    uint32_t event_handle[MHSI_QC_CONTENT_MAX_NUM_EVT_HDL];
    uint32_t content_flags;
    int32_t description_index;       /*!< Keeps track of the number of elements
                                          of the description array filled upon
                                          decoding the BinXML fragment.*/
    int32_t group_index;             /*!< Keeps track of the number of elements
                                          of the group array filled upon
                                          decoding the BinXML fragment.*/
    int32_t rating_index;            /*!< Keeps track of the number of elements
                                          of the par_rating array filled upon
                                          decoding the BinXML fragment.*/
    int32_t related_material_index;  /*!< Keeps track of the number of elements
                                          of the related_material array filled upon
                                          decoding the BinXML fragment.*/
    int32_t media_list_index;        /*!< Keeps track of the number of elements
                                          of the media list array filled upon
                                          decoding the BinXML fragment.*/
    int32_t event_handle_index;
    uint8_t box_office_genre;
    uint8_t content_nibble1;
    uint8_t content_nibble2;
    uint8_t user_nibble1;
    uint8_t user_nibble2;
}MHSI_QC_CONTENT_SCHEMA_FIELDS;


/*!
 *  \brief –  Structure encapsulating the XML fields of the Service Schema.
 */

typedef struct MHSI_QC_SERVICE_SCHEMA_FIELDS_TAG
{
    MHSI_QC_SVC_SCHEMA_FIELD  required_fields;
    uint32_t                  offer_id[MHSI_QC_MAX_OFFER_IDS];
    uint32_t                  service_flags;
    uint32_t                  streaming_policy;
    int32_t                   offer_id_index;
    MHSI_QC_MEDIA_LIST_FIELDS *media_list;
    int8_t                    media_list_index;

}MHSI_QC_SERVICE_SCHEMA_FIELDS;

typedef enum MHSI_QC_SERVICE_GROUP_TYPE_TAG
{
    MHSI_QC_SERVICE_GROUP_TYPE_BOUQUET = 0,
    MHSI_QC_SERVICE_GROUP_TYPE_SUB_BOUQUET = 1,
    MHSI_QC_SERVICE_GROUP_TYPE_INVALID = 3,
}MHSI_QC_SERVICE_GROUP_TYPE;


/*!
 *  \brief –  Structure encapsulating the Service Group description info.
 */
typedef struct MHSI_QC_SERVICE_GROUP_DESCRIPTION_TAG
{
    uint8_t name[MHSI_QC_SERVICE_GROUP_NAME_MAX_LENGTH];
    uint8_t short_desc[MHSI_QC_SERVICE_GROUP_SHORT_DESC_MAX_LENGTH];
    char    lang[MHSI_API_ISO_LANG_CODE_LENGTH];
}MHSI_QC_SERVICE_GROUP_DESCRIPTION;

/*!
 *  \brief –  Structure encapsulating the Service Group child groups info.
 */
typedef struct MHSI_QC_SERVICE_GROUP_CHILD_GROUPS_TAG
{
    uint32_t handle_ref;
    uint16_t order_num;
}MHSI_QC_SERVICE_GROUP_CHILD_GROUPS;

/*!
 *  \brief –  Structure encapsulating the Service Group schema elements info.
 */
typedef struct MHSI_QC_SERVICE_GROUP_SCHEMA_FIELDS_TAG
{
    MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_MASK  required_fields;   /*!< Fields required to decode. */
    uint8_t                             country[MHSI_API_ISO_COUNTRY_CODE_LENGTH];  /*!< Service Group Country Code. */
    MHSI_QC_SERVICE_GROUP_TYPE          type;                   /*!< Service Group Type. */
    MHSI_QC_SERVICE_GROUP_DESCRIPTION   description[MHSI_QC_SERVICE_GROUP_MAX_NUM_DESCRIPTION];
    int32_t                             description_indx;        /*!< Keeps track of the number of elements
                                                                  of the description array filled upon
                                                                  decoding the BinXML fragment.*/
    MHSI_QC_SERVICE_GROUP_CHILD_GROUPS  child_groups[MHSI_QC_SERVICE_GROUP_MAX_CHILD_GROUPS];
    int32_t                             child_group_indx;       /*!< Keeps track of the number of elements
                                                                  of the child groups array filled upon
                                                                  decoding the BinXML fragment.*/
}MHSI_QC_SERVICE_GROUP_SCHEMA_FIELDS;
 /*!
  *  \brief –  The offsets of each field of the Content XML.
  */

typedef struct MHSI_QC_CONTENT_SCHEMA_FIELD_OFFSETS_TAG
{
    uint32_t name;
    uint32_t short_descr;
    uint32_t lang;
    uint32_t marketing_message;
    uint32_t group_type;
    uint32_t handle_ref;
    uint32_t program_id;
    uint32_t expiry;
    uint32_t box_office_genre;
    uint32_t content_nibble1;
    uint32_t content_nibble2;
    uint32_t par_rating;
    uint32_t country_code;
    uint32_t content_flags;
    uint32_t adult_flag;
    uint32_t how_related;
    uint32_t related_handle_ref;
    /* media list field offsets */
    uint32_t media;
    uint32_t uri;
    uint32_t uri_lang;
    uint32_t height;
    uint32_t width;
    uint32_t event_handle;
}MHSI_QC_CONTENT_SCHEMA_FIELD_OFFSETS;

 /*!
  *  \brief –  The offsets of each field of the Group XML.
  */

typedef struct MHSI_QC_GROUP_SCHEMA_FIELD_OFFSETS_TAG
{
    uint32_t name;
    uint32_t short_descr;
    uint32_t medium_descr;
    uint32_t marketing_msg;
    uint32_t series_info;
    uint32_t lang;
    uint32_t content_handle;
    uint32_t program_id;
    uint32_t expiry;
    uint32_t season_num;
    uint32_t episode_num;
    uint32_t group_type;
    uint32_t handle_ref;
    uint32_t group_identifier;
}MHSI_QC_GROUP_SCHEMA_FIELD_OFFSETS;

 /*!
  *  \brief –  The offsets of each field of the Event XML.
  */

typedef struct MHSI_QC_EVENT_SCHEMA_FIELD_OFFSETS_TAG
{
    uint32_t oppv_identifier;

    uint32_t price;
    uint32_t currency_id;
    uint32_t currency_code;
    uint32_t exp_delta;

    uint32_t ippv_code;
    uint32_t pre_buy_window;
    uint32_t post_buy_window;

    uint32_t nasp;

    uint32_t copy_ctrl;

    uint32_t audio_type;
    uint32_t audio_lang;


    uint32_t subtitle_type;
    uint32_t subtitle_lang;

    uint32_t record;
    uint32_t replay;

}MHSI_QC_EVENT_SCHEMA_FIELD_OFFSETS;

 /*!
  *  \brief –  The offsets of each field of the Service XML.
  */

typedef struct MHSI_QC_SERVICE_SCHEMA_FIELD_OFFSETS_TAG
{
    /* media list field offsets */
    uint32_t media;
    uint32_t uri;
    uint32_t type;
    uint32_t mimetype;
    uint32_t lang;

    /* offer id offsets */
    uint32_t id;

    /* flags offsets */
    uint32_t value;
	/* streaming policy*/
	uint32_t policy;
}MHSI_QC_SERVICE_SCHEMA_FIELD_OFFSETS;


typedef struct MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_OFFSETS_TAG
{
    uint32_t type;
    uint32_t country;
    uint32_t name;
    uint32_t short_desc;
    uint32_t lang;
    uint32_t handle_ref;
}MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_OFFSETS;

typedef union MHSI_QC_BINXML_TAG_VALUE_TAG
{
    int32_t* int_value;
    char* string_value;
}MHSI_QC_BINXML_TAG_VALUE;

typedef union MHSI_QC_BINXML_OUTPUT_TAG
{
    MHSI_QC_CONTENT_SCHEMA_FIELDS* content_schema_output;
    MHSI_QC_GROUP_SCHEMA_FIELDS* grp_schema_output;
    MHSI_QC_EVENT_SCHEMA_FIELDS* evt_schema_output;
    MHSI_QC_SERVICE_SCHEMA_FIELDS* svc_schema_output;
    MHSI_QC_SERVICE_GROUP_SCHEMA_FIELDS* svc_group_schema_output;
}MHSI_QC_BINXML_OUTPUT;

/*!
*  \brief –  BinXML configuration details.
*/

typedef struct MHSI_QC_BINXML_DECODER_CONFIG_TAG
{
    BINXML_API_DECODER_HANDLE *decoder_handler;
    uint32_t file_type;
    MHSI_QC_LOCK_SCHEMA lock_schema;
    MHSI_QC_UNLOCK_SCHEMA unlock_schema;
    BINXML_API_DECODE_CALLBACK decode_callback;
    char* default_decoder_init;
    char* default_precompiled_schema;
    char* decoder_init;
    char* precompiled_schema;
    bool file_acquired;
    bool file_got;
    uint8_t state;
    uint8_t *dynamic_schema_ptr;
    char archive_filename[MHSI_MAX_FILE_NAME_LENGTH];

}MHSI_QC_BINXML_DECODER_CONFIG;

/*!
*  \brief –  Parameter to the decode and get value of specific tag.
*/

typedef struct MHSI_QC_BINXML_TAG_TAG
{
    MHSI_QC_BINXML_TAG_VALUE tag_value;
    char* tag_sought;
    bool tag_found;
}MHSI_QC_BINXML_TAG;

 /*!
  *  \brief –  Parameter to the decode function.
  */

typedef struct MHSI_QC_BINXML_PARAM_TAG
{
    MHSI_QC_XML_SCHEMA_TYPE schema_type;
    MHSI_QC_BINXML_OUTPUT binxml_output;
    MHSI_QC_BINXML_TAG* tag;
}MHSI_QC_BINXML_PARAM;

/*!
  *  \brief –  Represents content binxml's how related types.
  */
typedef enum MHSI_QC_CONTENT_HOW_RELATED_TYPE_TAG
{
    MHSI_QC_CONTENT_HOW_RELATED_TYPE_EQUIVALENT   = 0,
    MHSI_QC_CONTENT_HOW_RELATED_TYPE_ALTERNATE_SD = 1,
    MHSI_QC_CONTENT_HOW_RELATED_TYPE_ALTERNATE_HD = 2,
    MHSI_QC_CONTENT_HOW_RELATED_TYPE_ALTERNATE_3D = 3
}MHSI_QC_CONTENT_HOW_RELATED_TYPE;

/*! @} */

/**
 * QC Internal Function Prototypes
 */

MHSI_QC_XML_SCHEMA_TYPE MHSI_QC_SchemaTypeFromBinXMLFileType(MHSI_INT_FILE_TYPE file_type);

MHSI_INT_FILE_TYPE MHSI_QC_FileTypeFromBinXMLSchemaType(MHSI_QC_XML_SCHEMA_TYPE  schema_type);

MHSI_INT_STATUS MHSI_QC_DecodeBinXML(
                                    char* binxml_fragment,
                                    const MHSI_QC_BINXML_PARAM* binxml_param);

MHSI_INT_STATUS MHSI_QC_InitBinXMLDecoder(MHSI_QC_XML_SCHEMA_TYPE schema_type ,
                                                uint8_t* file_data ,
                                                bool is_decoder_schema_file);

void MHSI_QC_StoreBinxmlSchemaArchiveInfo(const char * archive_filename,uint8_t *file_ptr, MHSI_QC_XML_SCHEMA_TYPE schema_type);

bool MHSI_QC_IsBinXMLSchemaInit(MHSI_QC_XML_SCHEMA_TYPE  schema_type);

MHSI_INT_STATUS MHSI_QC_BinXMLDecodeResourceManagement(
                                    MHSI_QC_XML_SCHEMA_TYPE schema_type,
                                    const void *schema_output,
                                    bool allocate);
MHSI_INT_STATUS MHSI_QC_GetGrpInfoByGrpId(uint32_t program_id,
                                          uint32_t group_id,
                                          MHSI_QC_GRP_SCHEMA_FIELD grp_sch_field,
                                          MHSI_QC_GROUP_OUTPUT_INFO *grp_info);
#endif /* __INC_BINXML_HELPER__ */

