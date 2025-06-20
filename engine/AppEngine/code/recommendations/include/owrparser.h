/******************************************************************************
*           Copyright (c) 2019       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :Parser interface for Recommendation engine Module     *
*  File Name           : owrparser.h                                          *
*  Author              : Smitha B S                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :Interface to deal with Parsing of Recommendation data *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
* 
*                                                                             *
******************************************************************************/

#ifndef _OWR_PARSER_H_
#define _OWR_PARSER_H_

#define _in_
#define _out_
#define _in_out_

/* Common Includes */
#include <stdio.h>
#include "type.h"
#include "apitype.h"
#include "locator.h"
#include "recommendations.h"

#define OWR_MAX_MVC_SERVICES  (15)
#define OWR_MAX_MVG_SERVICES  (1000)
#define OWR_MAX_MVG_GENRE                (3)
/* This is the maximum genre combination a project is using based on 'CLIENT_SE_GENRE_COMBINATIONS' */
#define OWR_MAX_MVG_GENRE_COMBINATION (23)
#define OWR_MAX_RC_GENRE                (10)
#define OWR_MAX_TARGET_LENGTH (255)
#define OWR_MAX_EXPRESSION_STACK_SIZE  (32)
#define OWR_EXP_NUM_OF_BYTES    (2) 
#define OWR_EXP_NUM_OF_BYTES_SERV    (4) 

#ifndef MVG_REFRESH_WINDOW
#define MVG_REFRESH_WINDOW 0
#endif


typedef enum _OWR_EXPRESSION_DATA_TYPE
{
    OWR_EXPRESSION_RESULT_DATA_TYPE,
    OWR_EXPRESSION_OPERATOR_DATA_TYPE, 
    OWR_EXPRESSION_ATTRIBUTE_DATA_TYPE,
    OWR_EXPRESSION_STRING_DATA_TYPE,
    OWR_EXPRESSION_SERVICE_DATA_TYPE,
    OWR_EXPRESSION_INTEGER_DATA_TYPE
    
}OWR_EXPRESSION_DATA_TYPE;

typedef enum _OWR_OPERAND_DATA_TYPE
{    
    OWR_OPERAND_INVALID,
    OWR_OPERAND_BYTE_ARRAY_DATA_TYPE,
    OWR_OPERAND_32_BIT_UNSIGNED_INT_DATA_TYPE
}OWR_OPERAND_DATA_TYPE;

typedef enum _OWR_SWIMLANE_SUBSCRIPTION_STATUS
{
    OWR_SWIMLANE_ITEM_UNSUBSCRIBED=0,
    OWR_SWIMLANE_ITEM_SUBSCRIBED,
    OWR_SWIMLANE_ITEM_ALL    
}OWR_SWIMLANE_SUBSCRIPTION_STATUS;

typedef enum _OWR_ATTRIBUTE_TYPE
{
    OWR_ATTRIBUTE_TYPE_ZIP_CODE    = 1,
    OWR_ATTRIBUTE_TYPE_MVC    = 2,
    OWR_ATTRIBUTE_TYPE_MVG    = 3 
}OWR_ATTRIBUTE_TYPE;

typedef enum _OWR_EXPRESSION_OPERATORS
{
    OWR_EXPRESSION_EQUAL_OPERATOR = 0x01,
    OWR_EXPRESSION_NOT_EQUAL_OPERATOR,
    OWR_EXPRESSION_AND_OPERATOR,
    OWR_EXPRESSION_OR_OPERATOR       
}OWR_EXPRESSION_OPERATORS;

typedef struct _OWR_EXPRESSION_OPERAND
{
    OWR_EXPRESSION_DATA_TYPE data_type;
    OWR_ATTRIBUTE_TYPE attribute_type;
    OWR_OPERAND_DATA_TYPE operand_type;
    BOOLEAN wild_char_support; 
    union {
        ULONG ulong_value;
        UBYTE byte_array[256];
    }data;
}OWR_EXPRESSION_OPERAND;

typedef struct _OWR_EXPRESSION_STACK
{
    OWR_EXPRESSION_OPERAND value[OWR_MAX_EXPRESSION_STACK_SIZE];
    BYTE top;
}OWR_EXPRESSION_STACK;

typedef struct _OWR_SWIMLANE_ITEM
{
    ULONG id;
    OWR_SWIMLANE_ITEM_TYPE  type;
    USHORT   order;
    LOCATOR locator;
    BOOLEAN is_swimlane_item_valid; /* TRUE if the swimlane item is a part of existing manifest */
    OWR_SWIMLANE_SUBSCRIPTION_STATUS subscription_status;
    UBYTE   link[OWR_MAX_FILENAME_LENGTH];
    UBYTE image_path[OWR_MAX_FILENAME_LENGTH];
    USHORT poster_module_id;
    USHORT additional_poster_module_id;	
}OWR_SWIMLANE_ITEM;

typedef struct _OWR_SWIMLANE_TITLE_LIST
{
    UBYTE title[OWR_MAX_TITLENAME_LENGTH];
    ISO639 langauge;
}OWR_SWIMLANE_TITLE_LIST;

typedef struct _OWR_SWIMLANE
{
    ULONG swimlane_id;
    OWR_SWIMLANE_TYPE type;
    UBYTE title_count;
    OWR_SWIMLANE_TITLE_LIST *title_list; 
    BOOLEAN is_swimlane_valid; /* TRUE if the swimlane is a part of existing manifest */
    BOOLEAN is_swimlane_targetted; /* TRUE if the swimlane is a targeted */
    UBYTE version;
    UBYTE order;
    UBYTE total_swimlane_items; /*Total swimlane items signalled in Metadata*/
    UBYTE num_valid_swimlane_items; /* Number of valid swimlane items */
    OWR_SWIMLANE_ITEM **item_list;
}OWR_SWIMLANE;

typedef struct _OWR_DVB_SERVICE_GENRE_INFO
{
    /* filter based on multiple service genre */
    ULONG                  genre_list[15];
    /* number of service genre in genre list */
    UBYTE                  genre_list_size     ;
    
} OWR_DVB_SERVICE_GENRE_INFO;

typedef struct _OWR_MVG_CHANNEL_LIST
{
    SERVICE_REF service_ref[OWR_MAX_MVG_SERVICES];
    OWR_DVB_SERVICE_GENRE_INFO genre;
    UBYTE count;
}OWR_MVG_CHANNEL_LIST;

typedef struct _OWR_MVC_CHANNEL_LIST
{
    SERVICE_REF service_ref[OWR_MAX_MVC_SERVICES];
    UBYTE count;
}OWR_MVC_CHANNEL_LIST;

typedef struct _OWR_RC_GENRE_LIST
{
     UBYTE  rc_genre[OWR_MAX_RC_GENRE];
     UBYTE  genre_count;
}OWR_RC_GENRE_LIST;

typedef struct _OWR_PARSER_INFO
{
    UBYTE zip_code[OWR_MAX_ZIP_CODE_SIZE]; /* Requested Zip code */
    OWR_MVC_CHANNEL_LIST  mvc_chan_list;    
    OWR_MVG_CHANNEL_LIST  mvg_chan_list[OWR_MAX_MVG_GENRE];  
    OWR_RC_GENRE_LIST rc_genre_list;   
 }OWR_PARSER_INFO;


/*********************************************************************/
/* Function: OWRPARSER_ProcessSwimlanManifest                        */
/*                                                                   */
/* Description:Parse the swimlane  file and update the               */
/*               swimlane database if swimlane is targeted           */
/*               for present STB profile                             */
/*                                                                   */
/* Returns:    STATUS                                                */
/*                                                                   */
/* Parameters: File data and size of file                            */
/*********************************************************************/
STATUS OWRPARSER_ProcessSwimlaneManifest(UBYTE* file_data, ULONG file_size);

/*********************************************************************/
/* Function: OWRPARSER_GetMostViewedGenre                            */
/*                                                                   */
/* Description:Retrieves list of subgenres/Genre based on            */
/*               MVG for the input Genre value                       */
/*                                                                   */
/* Returns:    STATUS                                                */
/*                                                                   */
/* Parameters:Genre value,genre value filter                         */
/*             number of genre count,list of subgenres/genres        */
/*********************************************************************/
STATUS OWRPARSER_GetMostViewedGenre(UBYTE  genre_value,UBYTE include_filter_genre_value,
                                          UBYTE *genre_count, UBYTE *mvg_genre_list);
#endif /* _OWR_PARSER_H_ */
