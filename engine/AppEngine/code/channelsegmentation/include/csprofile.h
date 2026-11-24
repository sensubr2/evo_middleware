/******************************************************************************
*           Copyright (c) 2024       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name            :  AppEngine                                       *
*  Task/Module Name        :  Channel segmentation                            *
*  File Name               :  csparser.h                                      *
*  Author                  :  Basavantakumar                                  *
*  Originated              :                                                  *
*                                                                             *
*  Description             :  Channel segmentation Parser Interfaces          *
*                          :                                                  *
*                                                                             *
******************************************************************************/

#ifndef _CSPROFILE_H_
#define _CSPROFILE_H_

#define POSITIVE_SIGN (0)
#define NEGATIVE_SIGN (1)
#define MAX_ZIPCODE_LENGTH (6)
#define MAX_PLATFORM_TYPE_LENGTH (4)
#define CS_MAX_NUM_PBIT_ROWS_PER_PROFILE (16)
#define CS_MAX_NUM_PBIT_VALUES_PER_PROFILE (255)
#define CS_MAX_NUM_PROFILE_SUPPORTED (255)
#define MAX_ZIPCODE_STRING_LENGTH (8)

typedef enum _CS_ATTRIBUTE_OTHER_TYPE
{
    CS_ATTRIBUTE_OTHER_TYPE_BOX_TYPE = 0x10,
    CS_ATTRIBUTE_OTHER_TYPE_DUNNING,
    CS_ATTRIBUTE_OTHER_TYPE_DEACTIVATE,
    CS_ATTRIBUTE_OTHER_TYPE_PVR,
}CS_ATTRIBUTE_OTHER_TYPE;

typedef enum _BOX_RESOLUTION
{
    BOX_RESOLUTION_UNDEF = 0x01,
    BOX_RESOLUTION_SD =0x02,
    BOX_RESOLUTION_HD = 0x03
}BOX_RESOLUTION;

typedef enum _DUNNING_STATE
{
    DUNNING_STATE_UNDEF = 0x04,
    DUNNING_STATE_INACTIVE = 0x8,
    DUNNING_STATE_ACTIVE = 0x0C
}DUNNING_STATE;

typedef enum _SUBSCRIPTION_STATE
{
    SUBSCRIPTION_STATE_UNDEF = 0x10,
    SUBSCRIPTION_STATE_ACTIVE = 0x20,
    SUBSCRIPTION_STATE_DEACTIVE = 0x30
}SUBSCRIPTION_STATE;

typedef enum _BOX_TYPE
{
    BOX_TYPE_UNDEF = 0x40,
    BOX_TYPE_ZAPPER = 0x80,
    BOX_TYPE_PVR = 0xC0
}BOX_TYPE;


typedef enum _CS_PROFILE_ATTRIBUTE
{
    CS_PROFILE_ATTRIBUTE_NONE = 0x00,
    CS_PROFILE_ATTRIBUTE_PROFILE_ID = 0x01,
    CS_PROFILE_ATTRIBUTE_BOUQUET_ID = 0x02,
    CS_PROFILE_ATTRIBUTE_ZIP_CODE = 0x03,
    CS_PROFILE_ATTRIBUTE_BITNUMBEROR = 0x04,
    CS_PROFILE_ATTRIBUTE_BITNUMBERAND = 0x08,
    CS_PROFILE_ATTRIBUTE_CASERVICE_ID = 0x0C,
    CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE = 0x0D,
    CS_PROFILE_ATTRIBUTE_OTHER = 0x0E, /* boxType | dunning | deactivated | PVR */
    CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND = 0x0F,
    CS_PROFILE_ATTRIBUTE_MAX = 0x10
}CS_PROFILE_ATTRIBUTE;

/* Presence flags are independent of the on-wire attribute codes. */
typedef enum _CS_PROFILE_PRESENT_ATTRIBUTE
{
    CS_PROFILE_PRESENT_ID = 1 << 0,
    CS_PROFILE_PRESENT_BOUQUET = 1 << 1,
    CS_PROFILE_PRESENT_ZIP = 1 << 2,
    CS_PROFILE_PRESENT_PBIT_OR = 1 << 3,
    CS_PROFILE_PRESENT_PBIT_AND = 1 << 4,
    CS_PROFILE_PRESENT_CA = 1 << 5,
    CS_PROFILE_PRESENT_PLATFORM = 1 << 6,
    CS_PROFILE_PRESENT_OTHER = 1 << 7,
    CS_PROFILE_PRESENT_CA_AND = 1 << 8
}CS_PROFILE_PRESENT_ATTRIBUTE;

typedef struct _PERSONAL_BIT_INFO
{
    UBYTE num_items;
    USHORT *bit_posi_values;
    struct _PERSONAL_BIT_INFO *next;
}PBIT_POSITION_INFO;

typedef struct _PERSONAL_BIT_DATA
{
    UBYTE bit_number_type;
    UBYTE num_rows;
    PBIT_POSITION_INFO *pbit_info_list;
}PERSONAL_BIT_DATA;

typedef struct _CA_SERVICE_DATA
{
    UBYTE sign; /* 0 -> +ve and 1 -> -ve*/
    USHORT ca_service_id;
}CA_SERVICE_DATA;

typedef struct _CS_PROFILE_ATTRIBUTE_DATA
{
    UBYTE profile_id;
    UBYTE num_bouquet_ids;
    USHORT *bouquet_id_list;
    UBYTE num_zip_codes;
    UBYTE (*zip_code_list)[MAX_ZIPCODE_LENGTH]; /*Format: 5*****, 56****, 560***, 5604**, 56045*, 560043 */
    UBYTE num_pbit_data;
    PERSONAL_BIT_DATA *pbit_data;
    UBYTE num_ca_service_Ids;
    CA_SERVICE_DATA *ca_service_ids;
    UBYTE num_ca_service_Ids_and;
    CA_SERVICE_DATA *ca_service_ids_and;
    UBYTE num_platform_type;
    UBYTE (*platform_type_list)[MAX_PLATFORM_TYPE_LENGTH];
    UBYTE box_resolution; /*uses values from BOX_RESOLUTION*/
    UBYTE dunning_state;/*uses values from DUNNING_STATE*/
    UBYTE subscription_state; /* uses values from SUBSCRIPTION_STATE */
    UBYTE box_profile; /* uses values from BOX_TYPE*/
    USHORT attr_present;
}CS_PROFILE_ATTRIBUTE_DATA;

typedef struct _CS_PROFILE_ENTRY_DATA
{
    UBYTE total_num_attrs;
    UBYTE total_num_pbits_values;
}CS_PROFILE_ENTRY_DATA;

typedef struct _CS_PROFILE_DATA
{
    CS_PROFILE_ENTRY_DATA entry_info;
    CS_PROFILE_ATTRIBUTE_DATA *prf_attr;
    struct _CS_PROFILE_DATA *next;
}CS_PROFILE_DATA;

//stb info
typedef struct _CS_STB_ATTRIBUTE_INFO
{
    UBYTE box_resolution;
    UBYTE box_type; /* SD or HD */
    UBYTE dunning_state;
    UBYTE subscription_state;
    USHORT bouquet_id;
    USHORT stb_identity;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH];
}CS_STB_ATTRIBUTE_INFO;

/**********************************************************************/
/* Function: CSPROFILE_GenerateProfileIdList                          */
/*                                                                    */
/* Description: load/close the complete RAM file, then start sliced    */
/* parsing/evaluation. Return does not mean IDs are finalized;         */
/* acquisition is notified after terminal processing and cleanup.     */
/*                                                                    */
/* Parameters: void                                         */
/* Return    : void                                                   */
/**********************************************************************/
void CSPROFILE_GenerateProfileIdList(void);

/* Parsing ownership or a pending whole-Profile evaluation is still active. */
BOOLEAN CSPROFILE_IsProcessing(void);
/* Resume coalesced cached reevaluation after carousel ownership is clear.
 * OK may mean deferred; this never opens a Profile file. */
STATUS CSPROFILE_ProcessPendingUpdates(void);


/**********************************************************************/
/* Function: CSPROFILE_HandleStbAttributeUpdate                       */
/*                                                                    */
/* Description:collect raw changes without altering an active snapshot */
/*                                                                    */
/* Parameters: CS_PROFILE_ATTRIBUTE update_type                       */
/*       Return    :void                                              */
/**********************************************************************/
void CSPROFILE_HandleStbAttributeUpdate(_in_ CS_PROFILE_ATTRIBUTE update_type);

/**********************************************************************/
/* Function: CSPROFILE_HandleAttributeUpdate                          */
/*                                                                    */
/* Description:queue a matured cached reevaluation request             */
/*                                                                    */
/* Parameters: payload                                                */
/* Return    :void                                                    */
/**********************************************************************/
void CSPROFILE_HandleAttributeUpdate(void *payload);

/**********************************************************************/
/* Function: CSPROFILE_GetApplicableProfiles                          */
/*                                                                    */
/* Description:function to get user profles                           */
/*                                                                    */
/* Parameters: list pointer to  CS_PROFILE_ID_LIST                    */
/* Return    :status                                                  */
/**********************************************************************/
STATUS CSPROFILE_GetApplicableProfiles(_out_ CS_PROFILE_ID_LIST *list);

/**********************************************************************/
/* Function: CSPROFILE_GetProfileFileInfo                             */
/*                                                                    */
/* Description:function to profles binary file info                   */
/*                                                                    */
/* Parameters: OUT version                                            */
/*             OUT file_name                                          */
/* Return    :STATUS OK/NOT_OK                                        */
/**********************************************************************/
STATUS CSPROFILE_GetProfileFileInfo(_out_ USHORT *version,
    _out_ UBYTE *file_name);

/**********************************************************************/
/* Function: CSPROFILE_LoadApplicableProfileList                      */
/*                                                                    */
/* Description:function to load applicable profile list into to mem   */
/*                                                                    */
/* Parameters: void                                                   */
/* Return    : void                                                   */
/**********************************************************************/
void CSPROFILE_LoadApplicableProfileList(void);

/**********************************************************************/
/* Function: CSPROFILE_HandleCardStatus                               */
/*                                                                    */
/* Description:function to handle smart card status                   */
/*                                                                    */
/* Parameters: card_status                                            */
/* Return :void                                                       */
/**********************************************************************/
void CSPROFILE_HandleCardStatus(UBYTE card_status);

#endif /*_CSPARSER_H_*/

