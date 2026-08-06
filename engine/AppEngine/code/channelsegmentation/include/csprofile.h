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
#define MAX_NUM_BIT_ATTRIBUTES (16) /*Max number of bitNumberOR and bitNumberAND attributes together in a single profile*/
#define MAX_NUM_PROFILE_ATTRIBUTES 255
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

typedef struct _PERSONAL_BIT_LIST_DATA
{
    UBYTE attribute_type;
    UBYTE number_of_items;
}PERSONAL_BIT_LIST_DATA;

typedef struct _PERSONAL_BIT_DATA
{
    /* number of personal bits in bitNumberOR and bitNumberAND together*/
    UBYTE num_personal_bit;
    /*It holds info about bitNumberOR, bitNumberAND list size*/
    PERSONAL_BIT_LIST_DATA pb_list_data[MAX_NUM_BIT_ATTRIBUTES];
    /*personal bits mentioned in bitNumberOR and bitNumberAND*/
    USHORT *bit_numbers;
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
    USHORT *bouquet_id;
    UBYTE num_zip_codes;
    UBYTE (*zip_code)[MAX_ZIPCODE_LENGTH]; /*Format: 5*****, 56****, 560***, 5604**, 56045*, 560043 */
    PERSONAL_BIT_DATA personal_bit_data;
    UBYTE num_ca_service_Ids;
    CA_SERVICE_DATA *ca_service_ids;
    UBYTE num_ca_service_Id_and;
    CA_SERVICE_DATA *ca_service_id_and;
    UBYTE num_platform_type;
    UBYTE (*platform_type)[MAX_PLATFORM_TYPE_LENGTH];
    UBYTE box_resolution; /*uses values from BOX_RESOLUTION*/
    UBYTE dunning_state;/*uses values from DUNNING_STATE*/
    UBYTE subscription_state; /* uses values from SUBSCRIPTION_STATE */
    UBYTE box_profile; /* uses values from BOX_TYPE*/
    UBYTE num_attributes;
    CS_PROFILE_ATTRIBUTE attributes[MAX_NUM_PROFILE_ATTRIBUTES];/*attribute set for the profile id*/
}CS_PROFILE_ATTRIBUTE_DATA;

//stb info
typedef struct _CS_ATTRIBUTE_INFO
{
    UBYTE box_resolution;
    UBYTE box_type; /* SD or HD */
    UBYTE dunning_state;
    UBYTE subscription_state;
    USHORT bouquet_id;
    USHORT stb_identity;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH];
}CS_ATTRIBUTE_INFO;

/**********************************************************************/
/* Function: CSPROFILE_GenerateProfileIdList                          */
/*                                                                    */
/* Description:function to generate applicable profile IDs list       */
/*                                                                    */
/* Parameters: void                                         */
/* Return    : void                                                   */
/**********************************************************************/
void CSPROFILE_GenerateProfileIdList(void);


/**********************************************************************/
/* Function: CSPROFILE_HandleStbAttributeUpdate                       */
/*                                                                    */
/* Description:function to handle change in profile attributes        */
/*                                                                    */
/* Parameters: CS_PROFILE_ATTRIBUTE update_type                       */
/*       Return    :void                                              */
/**********************************************************************/
void CSPROFILE_HandleStbAttributeUpdate(_in_ CS_PROFILE_ATTRIBUTE update_type);

/**********************************************************************/
/* Function: CSPROFILE_HandleAttributeUpdate                          */
/*                                                                    */
/* Description:function to handle change in profile attributes        */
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

