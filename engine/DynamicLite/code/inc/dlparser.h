/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Lite                                        *
*  Task/Module Name    :  Dynamic Lite Parser                                 *
*  File Name           :  dlparser.h                                          *
*  Author              :  Pranay J                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Parsing of Ads               *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)               *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author: pranayj         $$Date:                       *
*                                                                             *
******************************************************************************/
#ifndef _DL_PARSER_H_
#define _DL_PARSER_H_

/*----------------------- Defines --------------------------*/
#define DL_MAX_SUPPLIMENTRY_DATA (255)
#define DL_MAX_EXPRESSION_LENGTH (255)
#define DL_MAX_EXPRESSION_STACK_SIZE (32)
#define DL_MAX_NUM_ADT_DESCRIPTORS (2)
#define DL_MAX_PROPERTY_DEFAULT_DATA (256)

#define DL_CAMPAIGN_SYNTAX_VERSION      (0x01)
#define DL_TEMPLATE_SYNTAX_VERSION      (0x01)
#define DL_CAMPAIGN_APPLICATION_ID      (0x01)
#define DL_CAMPAIGN_EXTENSION_CLASS_ID  (0x01)
#define DL_CAMPAIGN_EPG_BANNER_TYPE     (0x03)
#define DL_CAMPAIGN_POPUP_TYPE          (0x05)
#define DL_BYTES_SERVICE_GENRE_LEN      (15)
#define DL_INVALID_ATTRIBUTE_ID         (0xFFFF)

#define DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES (4)
#define DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES (2)

/*----------------------- Enumerations --------------------------*/
typedef enum _DL_ASSET_TYPE
{
    DL_ASSET_TYPE_INVALID = 0,
    DL_ASSET_TYPE_VIDEO,
    DL_ASSET_TYPE_IMAGE,
    DL_ASSET_TYPE_TEXT
}DL_ASSET_TYPE;

typedef enum _DL_IMAGE_TYPE
{
    DL_IMAGE_TYPE_ALL = -1,
    DL_IMAGE_TYPE_MPEG_I_FRAME = 0,
    DL_IMAGE_TYPE_PNG = 1,
    DL_IMAGE_TYPE_JPG = 2,
    DL_IMAGE_TYPE_GIF = 3
}DL_IMAGE_TYPE;

typedef enum _DL_ASSET_FETCH_STATUS
{
    DL_ASSET_FETCH_STATUS_NOT_ACQUIRED  = 0x01,
    DL_ASSET_FETCH_STATUS_ACQUIRING     = 0x02,
    DL_ASSET_FETCH_STATUS_ACQUIRE_FAIL  = 0x04,
    DL_ASSET_FETCH_STATUS_ACQUIRED      = 0x08,
    DL_ASSET_FETCH_STATUS_PERSISTED     = 0x10,
    DL_ASSET_FETCH_STATUS_ALL     = 0xFF
}DL_ASSET_FETCH_STATUS;

typedef enum _DL_CAMPAIGN_DESC_TYPE
{
    DL_CAMPAIGN_DESC_TYPE_PROFILE = 0x05,
    DL_CAMPAIGN_DESC_TYPE_CONTEXT = 0x06,
    DL_CAMPAIGN_DESC_TYPE_PLAYOUT = 0x0A,
    DL_CAMPAIGN_DESC_TYPE_LINKAGE = 0x0D,
    DL_CAMPAIGN_DESC_TYPE_POPUP = 0x0E,
    DL_CAMPAIGN_DESC_TYPE_AMS = 0x0F,
    DL_CAMPAIGN_DESC_TYPE_SUBSCRIBER = 0x10
}DL_CAMPAIGN_DESC_TYPE;

typedef enum _DL_CONTEXT_ATTRIBUTE_TYPE
{
    DL_CONTEXT_ATTRIBUTE_TYPE_TIME          = 1,
    DL_CONTEXT_ATTRIBUTE_TYPE_SERVICE_LOC   = 2,
    DL_CONTEXT_ATTRIBUTE_TYPE_EVENT_LOC     = 3,
    DL_CONTEXT_ATTRIBUTE_TYPE_ZONE_ID       = 4,
    DL_CONTEXT_ATTRIBUTE_TYPE_GENRE         = 6,
    DL_CONTEXT_ATTRIBUTE_TYPE_ALL           = 0xFF
}DL_CONTEXT_ATTRIBUTE_TYPE;

/* ADT & Profile */
typedef enum _DL_TARGET_PROFILE_DESC_TYPE
{
    DL_TARGET_PROFILE_DESC_TYPE_ADT = 1,    /* Attribute Descriptor Table */
    DL_TARGET_PROFILE_DESC_TYPE_TPT         /* Target Profile Table */
}DL_TARGET_PROFILE_DESC_TYPE;

typedef enum _DL_ATTRIBUTE_LOCATOR_TYPE
{
    DL_ATTRIBUTE_LOCATOR_TYPE_HEAD_END,  /* Not supported */
    DL_ATTRIBUTE_LOCATOR_TYPE_CA,
    DL_ATTRIBUTE_LOCATOR_TYPE_STB
}DL_ATTRIBUTE_LOCATOR_TYPE;

typedef enum _DL_STB_ATTRIBUTE_TYPE
{
    DL_STB_ATTRIBUTE_TYPE_HD_EPG = 1,
    DL_STB_ATTRIBUTE_TYPE_HAS_DISK,
    DL_STB_ATTRIBUTE_TYPE_HYBRID_BOX,
    DL_STB_ATTRIBUTE_TYPE_HARD_DISK_SIZE,
    DL_STB_ATTRIBUTE_TYPE_EPG_LANGUAGE,
    DL_STB_ATTRIBUTE_TYPE_UI_LOOK
}DL_STB_ATTRIBUTE_TYPE;

typedef enum _DL_CA_ATTRIBUTE_TYPE
{
    DL_CA_ATTRIBUTE_SERVICE_ID = 1,
    DL_CA_ATTRIBUTE_BOUQUET_ID,
    DL_CA_ATTRIBUTE_ZIP_CODE,
    DL_CA_ATTRIBUTE_REGION_BITS,
    DL_CA_ATTRIBUTE_REMAINING_ENTITLEMENT_EXPIRATION_DAYS
}DL_CA_ATTRIBUTE_TYPE;

typedef enum _DL_EXPRESSION_DATA_TYPE
{
    DL_EXPRESSION_OPERATOR_DATA_TYPE,
    DL_EXPRESSION_ATTRIBUTE_DATA_TYPE,
    DL_EXPRESSION_16_BIT_UNSIGNED_INT_DATA_TYPE,
    DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE,
    DL_EXPRESSION_8_BIT_UNSIGNED_INT_DATA_TYPE,
    DL_EXPRESSION_BOOLEAN_DATA_TYPE,
    DL_EXPRESSION_BYTE_ARRAY_DATA_TYPE
}DL_EXPRESSION_DATA_TYPE;

typedef enum _DL_EXPRESSION_OPERATORS
{
    DL_EXPRESSION_EQUAL_OPERATOR = 0x01,
    DL_EXPRESSION_LESSAR_THAN_OPERATOR,
    DL_EXPRESSION_GREATER_THAN_OPERATOR,
    DL_EXPRESSION_LESSAR_THAN_EQUAL_OPERATOR,
    DL_EXPRESSION_GREATER_THAN_EQUAL_OPERATOR,
    DL_EXPRESSION_NOT_OPERATOR,
    DL_EXPRESSION_NOT_EQUAL_OPERATOR,
    DL_EXPRESSION_AND_OPERATOR,
    DL_EXPRESSION_OR_OPERATOR
}DL_EXPRESSION_OPERATORS;

/*----------------------- Structures --------------------------*/
/*----------------------- Text --------------------------*/

typedef struct _DL_TEXT_ASSET
{
    UBYTE *text;
    UBYTE text_length;
}DL_TEXT_ASSET;

/*----------------------- Images --------------------------*/

typedef struct _DL_IMAGE_ASSET
{
    BOOLEAN is_hd; /* Unique identifier for the Content */
    BOOLEAN is_pallette_file_used; /* TRUE if pallette file need to be used */
    BOOLEAN is_persistable; /* TRUE if I-Frame need to be persisted */
    DL_IMAGE_TYPE image_type;
    USHORT width; /* Width of the Image */
    USHORT height; /* Height of the Image */
    USHORT duration; /* Duration for which the Image should be displayed */
    UBYTE *file_name;
    UBYTE file_name_length;
}DL_IMAGE_ASSET;

/*----------------------- Videos --------------------------*/

typedef enum _DL_VIDEO_RESOLUTION
{
    DL_VIDEO_RESOLUTION_480_I = 0,
    DL_VIDEO_RESOLUTION_576_I = 1,
    DL_VIDEO_RESOLUTION_720_P = 2,
    DL_VIDEO_RESOLUTION_1080_I = 3,
    DL_VIDEO_RESOLUTION_1080_P = 4,
    DL_VIDEO_RESOLUTION_4_3_R = 5
}DL_VIDEO_RESOLUTION;

typedef struct _DL_VIDEO_ASSET
{
    BOOLEAN is_hd;
    BOOLEAN is_persistable;
    ULONG encoding_profile; 
    ULONG duration_seconds;
    UBYTE *file_name;
    UBYTE file_name_length;
}DL_VIDEO_ASSET;


/*----------------------- Asset --------------------------*/

typedef struct _DL_ASSET
{
    DL_ASSET_TYPE asset_type; /* Type of Content */
    ULONG asset_id; /* Asset ID */
    ISO639 lang_code; /* Language Code */
    DL_ASSET_FETCH_STATUS fetch_status; /* asset fetch_status */
    UBYTE num_references; /* Number of references for the asset */
    union
    {
        DL_VIDEO_ASSET* video_asset; /* Video Asset Data */
        DL_IMAGE_ASSET* image_asset; /* Image Asset Data */
        DL_TEXT_ASSET* text_asset; /* Text Asset Data */
    }asset;
}DL_ASSET;

/*----------------------- Template --------------------------*/
typedef struct _DL_TEMPLATE
{
    UBYTE template_version; /* Template Version */
    ULONG template_instance_id; /* Unique identifier for the Template */
    ULONG template_id; /* Unique identifier for the Template for EPG*/
    BOOLEAN is_template_valid; /* TRUE if the template is a part of existing manifest */
    UBYTE num_assets; /* Number of Assets */
    DL_ASSET** asset_list; /* Asset List */
}DL_TEMPLATE;
/*----------------------- Campaign --------------------------*/

/* Asset info specific to campaign */
typedef struct _DL_CAMPAIGN_ASSET_INFO
{
    UBYTE *link;
    UBYTE link_length;
    BOOLEAN is_showed;
    DL_ASSET *dl_asset;                 /* Asset */
    DL_TEMPLATE *dl_template;	/* Template */
}DL_CAMPAIGN_ASSET_INFO;

/* For storing popup Campaign */
typedef struct _DL_CAMPAIGN_POPUP_DESC
{
    ULONG display_duration; /* Seconds */
    USHORT ad_repeat_time;  /* Repeat time interval to show next ad in minutes */
}DL_CAMPAIGN_POPUP_DESC;

/* For storing Campaign Context */
typedef struct _DL_CAMPAIGN_CONTEXT_NODE
{
    UBYTE *expression;
    UBYTE exp_length;
    struct _DL_CAMPAIGN_CONTEXT_NODE* next;
}DL_CAMPAIGN_CONTEXT_NODE;

typedef struct _DL_CAMPAIGN
{
    UBYTE camp_version; /* Campaign Version */
    ULONG campaign_id; /* Unique identifier for the Campaign */
    NDS_TIME start_time; /* Time from which campaign is applicable UTC */
    NDS_TIME end_time; /* Time till which campaign is applicable UTC */
    UBYTE num_assets; /* Number of Assets */
    BOOLEAN is_campaign_valid; /* TRUE if the campaign is a part of existing manifest */
    UBYTE campaign_type; /* Campaign Type */
    BOOLEAN is_ams_enabled;
    UBYTE *start_address; /* start addres of the campaign is applicable UTC */
    DL_CAMPAIGN_ASSET_INFO** asset_list;            /* Asset List */
    DL_CAMPAIGN_POPUP_DESC popup_desc; /* Auto Ad Information */
    DL_CAMPAIGN_CONTEXT_NODE* campaign_context_node; /* Campaign context node */
}DL_CAMPAIGN;

/*----------------------- ADT --------------------------*/
typedef union _DL_ATTRIBUTE_VALUE
{
    BOOLEAN boolean_data;
    UBYTE ui8_data;
    USHORT ui16_data;
    ULONG ui32_data;
    UBYTE byte_array[DL_MAX_PROPERTY_DEFAULT_DATA];
}DL_ATTRIBUTE_VALUE;

/* Attribute Byte Data */
typedef struct _DL_ATTRIBUTE_LOCATOR
{
    DL_ATTRIBUTE_VALUE attribute_value; /* CA/STB Values */
    DL_ATTRIBUTE_LOCATOR_TYPE locator_type; /* Type of CA/STB profile attribute */
    union {
        DL_CA_ATTRIBUTE_TYPE verifier_id; /* Verifier ID */
        DL_STB_ATTRIBUTE_TYPE property_id; /* Property ID */
    }locator;
}DL_ATTRIBUTE_LOCATOR;

/* List of Attributes in ADT */
typedef struct _DL_ATTRIBUTE
{
    USHORT attribute_id; /* Attribute ID */
    UBYTE attribute_data_type; /* Data type of profile attribute */
    DL_ATTRIBUTE_LOCATOR attribute_locator;
}DL_ATTRIBUTE;

typedef struct _DL_ADT_DESCRIPTOR
{
    UBYTE version; /* Version of ADT */
    USHORT num_of_attributes; /* Number of attributes in ADT*/
    DL_ATTRIBUTE *attribute_list;
}DL_ADT_DESCRIPTOR;


/*----------------------- Profile --------------------------*/

typedef struct _DL_PROFILE_LIST
{
    USHORT target_profile_id; /* Profile IDs applicable for the given STB */
    UBYTE profile_expression_length; /* Profile expression length in bytes */
    UBYTE *profile_expression;
}DL_PROFILE_LIST;

typedef struct _DL_TARGET_PROFILE_DESCRIPTOR
{
    UBYTE version; /* Version of Target Profile */
    USHORT num_of_target_profiles; /* Number of Target Profiles */
    DL_PROFILE_LIST *profile_list;
}DL_TARGET_PROFILE_DESCRIPTOR;

typedef struct _DL_EXPRESSION_OPERAND
{
    DL_EXPRESSION_DATA_TYPE data_type;
    BOOLEAN wild_char_support;
    union {
        ULONG ulong_value;
        UBYTE byte_array[256];
    }data;
}DL_EXPRESSION_OPERAND;

typedef struct _DL_EXPRESSION_STACK
{
    DL_EXPRESSION_OPERAND value[DL_MAX_EXPRESSION_STACK_SIZE];
    BYTE top;
}DL_EXPRESSION_STACK;

/*----------------------- Context Attribute --------------------------*/

typedef struct _DL_CONTEXT_ATTRIBUTE
{
    DL_LOCATOR srv_loc;/* Get current decoder locator */
    DL_LOCATOR evt_loc;/* Get current event locator */
    NDS_TIME nds_time; /* Get current time */
    USHORT zone_id; /* Requested Zone ID */
    UBYTE event_genre; /* Get event genre */
    UBYTE num_of_srv_genre; /* Get total num. of genre per service */
    UBYTE srv_genre_list[DL_BYTES_SERVICE_GENRE_LEN]; /* Get genre list for service */
}DL_CONTEXT_ATTRIBUTE;

/*----------------------- Function Declarations ----------------------*/

/*********************************************************************/
/* Function: DLPARSER_ProcessTargetProfileModule                     */
/*                                                                   */
/* Description:Parse the Target Profile Module and store applicable  */
/*               profile                                             */
/*                                                                   */
/* Returns:    DL_STATUS                                             */
/*                                                                   */
/* Parameters: File data and size of file                            */
/*********************************************************************/
DL_STATUS DLPARSER_ProcessTargetProfileModule(_in_ UBYTE* file_data,
                                                _in_ ULONG file_size);

/*********************************************************************/
/* Function: DLPARSER_ProcessCampaignManifest                        */
/*                                                                   */
/* Description:Parse the Campaign Manifest file and update the       */
/*               campaign database if campaign is targeted           */
/*               for present STB profile                             */
/*                                                                   */
/* Returns:    DL_STATUS                                             */
/*                                                                   */
/* Parameters: File data and size of file                            */
/*********************************************************************/
DL_STATUS DLPARSER_ProcessCampaignManifest(_in_ UBYTE* file_data,
                                            _in_  ULONG file_size);

/*********************************************************************/
/* Function: DLPARSER_ProcessTemplateManifest                        */
/*                                                                   */
/* Description:Parse the Template Manifest file and update the       */
/*               template database 							*/
/*                                                                   */
/* Returns:    DL_STATUS                                             */
/*                                                                   */
/* Parameters: File data and size of file                            */
/*********************************************************************/
DL_STATUS DLPARSER_ProcessTemplateManifest(_in_ UBYTE* file_data,
                                            _in_  ULONG file_size);

/*********************************************************************/
/* Function: DLPARSER_ProcessICIFile                               */
/*                                                                   */
/* Description:Parse the Image/Video Information File and update     */
/*               image/video assets in  the database                 */
/*                                                                   */
/* Returns:    DL_STATUS                                             */
/*                                                                   */
/* Parameters: File data and size of file                            */
/*********************************************************************/
DL_STATUS DLPARSER_ProcessICIFile(_in_ UBYTE* file_data,
                                    _in_ ULONG file_size);

/*********************************************************************/
/* Function: DLPARSER_EvaluateContextExpression                           */
/*                                                                   */
/* Description:Checks if the campaign is applicable                  */
/*                                                                   */
/* Returns:    TRUE if applicable                                    */
/*                                                                   */
/* Parameters: _in_ DL_CAMPAIGN_CONTEXT_NODE* campaign                            */
/*             _in_ DL_CONTEXT_ATTRIBUTE *context_attribute          */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLPARSER_EvaluateContextExpression(_in_ DL_CAMPAIGN_CONTEXT_NODE* context_node,
                                           _in_ DL_CONTEXT_ATTRIBUTE *context_attribute,
                                           _out_ BOOLEAN *is_valid);

/*********************************************************************/
/* Function: DLPARSER_GetContextAttributeValue                       */
/*                                                                   */
/* Description:Get Context attribute value                           */
/*                                                                   */
/* Returns:    DL_OK - Success if available                          */
/*                                                                   */
/* Parameters: _in_ DL_CAMPAIGN_CONTEXT_NODE* context_node           */
/*             _in_ DL_CONTEXT_ATTRIBUTE *context_attribute          */
/*             _in_ DL_CONTEXT_ATTRIBUTE_TYPE context_attribute_type */
/*             _out_ BOOLEAN *found                                  */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLPARSER_GetContextAttributeValue(_in_ DL_CAMPAIGN_CONTEXT_NODE* context_node,
                                            _in_ DL_CONTEXT_ATTRIBUTE *context_attribute,
                                            _in_ DL_CONTEXT_ATTRIBUTE_TYPE context_attribute_type,
                                            _out_ BOOLEAN *found);

#endif


