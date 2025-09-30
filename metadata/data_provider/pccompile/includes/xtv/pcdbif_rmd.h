/*****************************************************************************
*  Copyright (c) 2013  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : PCDB
*  File Name           :
*  Author              : Dheeraj Shetty 
*  Creation Date       :
*
*  Description         :  Interface exposed by PCDB
*
******************************************************************************/
#ifndef _PCDB_RMD_PLUGIN_H_
#define _PCDB_RMD_PLUGIN_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include "pcdbif.h"


typedef enum PCDB_PROP_RMD_ {
    E_PCDB_PROP_RMD_MEDIA_URI                = (E_PCDB_PROP_LAST+1),/* Cat Prop E_XCATALOG_PROP_MEDIA_POSTER
													PCDB_RMD_MEDIA_DATA.media uri
                                                 Type:string;size = PCDB_RMD_MEDIA_POSTER_URI_MAX_LEN */ 
    E_PCDB_PROP_RMD_MEDIA_TYPE               ,/*Cat Prop:E_XCATALOG_PROP_MEDIA_POSTER
                                                PCDB_RMD_MEDIA_DATA.mediatype
                                                Type:XULONG; */
    E_PCDB_PROP_RMD_STAR_RATING              ,/*cat prop:E_XCATALOG_PROP_STAR_RATING
                                                Type:XULONG */
    E_PCDB_PROP_RMD_EPISODE_NUMBER           ,/*cat prop:E_XCATALOG_PROP_EPISODE_NUMBER
                                                TypeXULONG*/
    E_PCDB_PROP_RMD_SEASON_NUMBER            ,/*cat prop:E_XCATALOG_PROP_SEASON_NUMBER
                                                Type:XULONG*/
                                                   
    E_PCDB_PROP_RMD_AUDIO_LANGUAGE           ,/*cat Prop :E_XCATALOG_PROP_AUDIO_LANGUAGE
												PCDB_RMD_AUDIO_LANGUAGE_LIST.audio_lang
                                                Type:String; Length = PCDB_MAX_LENGTH_OF_AUDIO_LANG*/
            
    E_PCDB_PROP_RMD_SUBTITLE_LANGUAGE        ,/*cat Prop:E_XCATALOG_PROP_SUBTITLE_LANGUAGE
												PCDB_RMD_SUBTITLE_LANGUAGE_LIST.audio_subtitle_lang
                                                Type:String;Length = PCDB_MAX_LENGTH_OF_SUBTITLE_LANG*/
                                                    
    E_PCDB_PROP_RMD_AUDIO_FORMAT             ,/*cat prop:E_XCATALOG_PROP_AUDIO_FORMAT
                                                Type:XULONG */
    E_PCDB_PROP_RMD_ASPECT_RATIO             ,/*cat prop:E_XCATALOG_PROP_ASPECT_RATIO
                                                 Type:XULONG*/
    E_PCDB_PROP_RMD_YEAR_OF_RELEASE          ,/*cat prop:E_XCATALOG_PROP_YEAR_OF_RELEASE
                                                Type:XULONG*/
    E_PCDB_PROP_RMD_COUNTRY_OF_RELEASE       ,/*cat prop:E_XCATALOG_PROP_COUNTRY_OF_RELEASE
                                                Type:String;Length = PCDB_COUNTRY_RELEASE_LEN*/
    E_PCDB_PROP_RMD_CRITIC_REVIEW           ,/*Cat Prop :E_XCATALOG_PROP_CRITIC_REVIEW
												PCDB_RMD_EVENT_CRITIC_LIST.event_critics
                                                Type:String;Length = PCDB_MAX_CRITIC_REVIEW_LEN*/
    E_PCDB_PROP_RMD_AWARD_INFO               ,/*Cat prop:E_XCATALOG_PROP_AWARD_INFO
												PCDB_RMD_AWARD_LIST.awards_list
                                                Type:String;Length = PCDB_MAX_AWARDS_LEN*/
                                                
    
    E_PCDB_PROP_RMD_MARKET_MESSAGE          ,/*cat prop:E_XCATALOG_PROP_MARKET_MESSAGE
                                                Type:String Length = PCDB_MARKET_MSG_MAX_LEN = 1024 bytes*/
    E_PCDB_PROP_RMD_KEYWORD_TAG              ,/*Cat Prop E_XCATALOG_PROP_KEYWORD_TAG
												PCDB_RMD_KEYWORD_TAG.keyword list
                                                Type :String;Length = PCDB_MAX_KEY_TAG_LEN*/
    E_PCDB_PROP_RMD_CREDIT_TYPE                ,/* Cat Prop  E_XCATALOG_PROP_CREDIT_INFO  
												PCDB_RMD_CREDIT.credit_info[i].credit_type
                                                Type :XULONG */    
                                                    
    E_PCDB_PROP_RMD_PERSON_TITLE           ,/*Cat Prop  E_XCATALOG_PROP_CREDIT_INFO
												PCDB_RMD_CREDIT.credit_info[i].person_title
                                                Type:String;Length = PCDB_PERSON_TITLE_MAX_LEN*/
    E_PCDB_PROP_RMD_PERSON_GIVEN_NAME      ,/*Cat Prop  E_XCATALOG_PROP_CREDIT_INFO
												PCDB_RMD_CREDIT.credit_info[i].person_given_name
                                                Type:String Length = PCDB_PERSON_GIVEN_NAME_MAX_LEN*/
    E_PCDB_PROP_RMD_PERSON_FAMILY_NAME          ,/*Cat Prop  E_XCATALOG_PROP_CREDIT_INFO
                                                PCDB_RMD_CREDIT.credit_info[i].person_family_name
                                                Type:String;Length = PCDB_PERSON_FAMILY_NAME_MAX_LEN */
    E_PCDB_PROP_RMD_PERSON_ORGANIZATION         ,/*Cat Prop  E_XCATALOG_PROP_CREDIT_INFO
                                                PCDB_RMD_CREDIT.credit_info[i].organisation
                                                Type:String; Length = PCDB_PERSON_ORGANISATION_NAME_MAX_LEN*/
    /*Non cached properties end*/ 
}PCDB_PROP_RMD;

#define PCDB_RMD_MEDIA_POSTER_URI_MAX_LEN           (256)
#define PCDB_RMD_MAX_MEDIA_POSTER                   (1)
#define PCDB_RMD_MEDIA_DATA_MAX_SIZE                (PCDB_RMD_MAX_MEDIA_POSTER * sizeof(PCDB_RMD_MEDIA_DATA))

#define PCDB_RMD_MAX_AUDIO_LANGUAGE                 (10)        
#define PCDB_RMD_MAX_LENGTH_OF_AUDIO_LANG           (4)
#define PCDB_RMD_AUDIO_LANGUAGE_MAX_SIZE            (sizeof(PCDB_RMD_AUDIO_LANGUAGE_LIST))

#define PCDB_RMD_MAX_SUBTITLE_LANGUAGE              (10)
#define PCDB_RMD_MAX_LENGTH_OF_SUBTITLE_LANG        (4)
#define PCDB_RMD_SUBTITLE_LANGUAGE_LIST_MAX_SIZE    sizeof(PCDB_RMD_SUBTITLE_LANGUAGE_LIST)


#define PCDB_RMD_COUNTRY_RELEASE_LEN                (64) 


#define PCDB_RMD_MAX_KEY_TAGS                       (4)
#define PCDB_RMD_MAX_KEY_TAG_LEN                    (256)
#define PCDB_RMD_KEYWORD_TAG_LIST_MAX_SIZE          sizeof(PCDB_RMD_KEYWORD_TAG)

#define PCDB_RMD_MARKET_MSG_MAX_LEN                 (1024)
/** @brief Maximum of PCDB_RMD_MARKET_MSG_MAX_LEN and PCDB_RMD_COUNTRY_RELEASE_LEN.
In Future the value should be the maximum among all the String length present in this file */
                                                                                
#define PCDB_RMD_MAX_STRING_LEN                     PCDB_RMD_MARKET_MSG_MAX_LEN 

#define PCDB_RMD_MAX_AWARDS                         (4)
#define PCDB_RMD_MAX_AWARDS_LEN                     (256)
#define PCDB_RMD_AWARD_LIST_MAX_SIZE                sizeof(PCDB_RMD_AWARD_LIST)

#define PCDB_RMD_MAX_CRITIC_REVIEWS                 (4)
#define PCDB_RMD_MAX_CRITIC_REVIEW_LEN              (256)
#define PCDB_RMD_EVENT_CRITIC_LIST_MAX_SIZE         sizeof(PCDB_RMD_EVENT_CRITIC_LIST)

#define PCDB_RMD_PERSON_TITLE_MAX_LEN               (64)
#define PCDB_RMD_PERSON_GIVEN_NAME_MAX_LEN          (64)
#define    PCDB_RMD_PERSON_FAMILY_NAME_MAX_LEN         (64)
#define PCDB_RMD_PERSON_ORGANISATION_NAME_MAX_LEN   (64)

#define PCDB_RMD_MAX_CREDITS                        (10 )
#define PCDB_RMD_CREDIT_MAX_SIZE                    sizeof(PCDB_RMD_CREDIT)
#define PCDB_RMD_EACH_CREDIT_INFO_MAX_LEN           sizeof(PCDB_RMD_CREDIT_INFO)



/* These defines are to avoid compilation errors . To be removed in the next release */
#define    E_PCDB_RMD_QUERY_DATA_UNDEF    E_PCDB_QUERY_DATA_TYPE_UNDEF
#define    E_PCDB_RMD_QUERY_DATA_INDEX	  E_PCDB_QUERY_DATA_TYPE_INDEX						
#define    E_PCDB_RMD_QUERY_DATA_COUNT    E_PCDB_QUERY_DATA_TYPE_COUNT
#define    E_PCDB_RMD_QUERY_DATA_LAST     E_PCDB_QUERY_DATA_TYPE_LAST
#define    E_PCDB_RMD_PROGRAM_ID          E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID
#define    E_PCDB_RMD_SERIES_ID		      E_PCDB_CONTENT_REF_TYPE_SERIES_ID
#define    E_PCDB_RMD_CONTENT_ID          E_PCDB_CONTENT_REF_TYPE_CONTENT_ID







/*! @brief Enumeration listing the values for MEDIA TYPE*/
typedef enum _PCDB_RMD_CONTENT_MEDIA_TYPE    {
    E_PCDB_RMD_CONTENT_MEDIA_TYPE_UNDEF           = 0U, /*!<  Undefined value      */
    E_PCDB_RMD_CONTENT_MEDIA_TYPE_POSTER          = 1U, /*!<  Poster image type    */
    E_PCDB_RMD_CONTENT_MEDIA_TYPE_BOX_COVER       = 3U, /*!<  Box Cover type       */
    E_PCDB_RMD_CONTENT_MEDIA_TYPE_THUMBNAIL       = 4U, /*!<  Thumbnail type       */
}PCDB_RMD_CONTENT_MEDIA_TYPE;

/*! @brief Enumeration listing the values for E_PCDB_PROP_RMD_AUDIO_FORMAT*/
typedef enum _PCDB_RMD_AUDIO_TYPE    {
    E_PCDB_RMD_AUDIO_TYPE_UNDEF           = 0,     /*!<  Undefined value */
    E_PCDB_RMD_AUDIO_TYPE_NO_SOUND        = 0x1,   /*!<  No Sound        */
    E_PCDB_RMD_AUDIO_TYPE_MONO            = 0x2,   /*!<  Mono Sound      */
    E_PCDB_RMD_AUDIO_TYPE_STEREO          = 0x4,   /*!<  Stereo Sound    */
    E_PCDB_RMD_AUDIO_TYPE_SURROUND        = 0x8,   /*!<  Surround sound  */
    E_PCDB_RMD_AUDIO_TYPE_DOLBY_DIGITAL   = 0x10,  /*!<  Digital Sound   */
    E_PCDB_RMD_AUDIO_TYPE_DOLBY_PROLOGIC  = 0x20,  /*!<   Prologic sound */
    E_PCDB_RMD_AUDIO_TYPE_MOVIE_THEATRE   = 0x40,  /*!<   Theatre Sound  */
    E_PCDB_RMD_AUDIO_TYPE_ALL             = 0xFF,  /*!<  All of the above */
}PCDB_RMD_AUDIO_TYPE;

/*! @brief Enumeration listing the values of E_PCDB_PROP_RMD_ASPECT_RATIO*/
typedef enum _PCDB_RMD_ASPECT_RATIO_TYPE    {
    E_PCDB_RMD_ASPECT_RATIO_TYPE_UNDEF   = 0, /*!<  Undefined value */
    E_PCDB_RMD_ASPECT_RATIO_4_3          = 1, /*!<  4:3             */
    E_PCDB_RMD_ASPECT_RATIO_16_9         = 2, /*!<  16:9            */
    E_PCDB_RMD_ASPECT_RATIO_LAST        
}PCDB_RMD_ASPECT_RATIO_TYPE;

/*! @brief Structure which has the mdeia type and the corresponding URI.Poster must to be fetched from SAM using the URI.Stored in E_XCATALOG_PROP_MEDIA_POSTER*/
typedef struct _PCDB_RMD_MEDIA_DATA_
{
    PCDB_RMD_CONTENT_MEDIA_TYPE media_type;					/*!< @brief type of the media*/
    XUCHAR  media_uri[PCDB_RMD_MEDIA_POSTER_URI_MAX_LEN]; 	/*!< @brief the URI of the Poster*/   
}PCDB_RMD_MEDIA_DATA;

/*! @brief Structure which has the list of audio languages.Stored in E_XCATALOG_PROP_AUDIO_LANGUAGE*/
typedef struct _PCDB_RMD_AUDIO_LANGUAGE_LIST_
{
    XUSHORT num_of_lang; 				/*!< @brief Number of language stored in the array below*/
    XUCHAR audio_lang[PCDB_RMD_MAX_AUDIO_LANGUAGE][PCDB_RMD_MAX_LENGTH_OF_AUDIO_LANG]; 
										/*!< @brief 2 D array stores "num of lang" languages of length 
                                          PCDB_RMD_MAX_LENGTH_OF_AUDIO_LANG each*/
}PCDB_RMD_AUDIO_LANGUAGE_LIST;


/*! @brief Structure which has the list of subtitle language.Stored in E_XCATALOG_PROP_SUBTITLE_LANGUAGE*/
typedef struct _PCDB_RMD_SUBTITLE_LANGUAGE_LIST_
{
    XUSHORT num_of_subtitle_lang;	/*!< @brief specifies the number of subtitle languages stored in 2 D array audio_subtitle_lang*/
    XUCHAR audio_subtitle_lang[PCDB_RMD_MAX_SUBTITLE_LANGUAGE][PCDB_RMD_MAX_LENGTH_OF_SUBTITLE_LANG];
									/*!< @brief 2 D array stores "num_of_subtitle_lang" subtitle languages of length PCDB_RMD_MAX_LENGTH_OF_SUBTITLE_LANG each*/
}PCDB_RMD_SUBTITLE_LANGUAGE_LIST;

/*! @brief Structure which has the list of critics for the event.Stored in E_XCATALOG_PROP_CRITIC_REVIEW*/
typedef struct _PCDB_RMD_EVENT_CRITIC_LIST_
{
    XUSHORT num_of_event_critics;	/*!< @brief specifies number of critics for the event in array event_critics*/
    XUCHAR event_critics[PCDB_RMD_MAX_CRITIC_REVIEWS][PCDB_RMD_MAX_CRITIC_REVIEW_LEN];
									/*!< @brief 2 D array stores "num_of_event_critics" critics of 
										PCDB_RMD_MAX_CRITIC_REVIEW_LEN each*/
}PCDB_RMD_EVENT_CRITIC_LIST;

/*! @brief Structure which has list of awards for an event.Stored in E_XCATALOG_PROP_AWARD_INFO*/
typedef struct _PCDB_RMD_AWARD_LIST_
{
    XUSHORT num_of_awards;              /*!< @brief num of awards for the event*/
    XUCHAR awards_list[PCDB_RMD_MAX_AWARDS][PCDB_RMD_MAX_AWARDS_LEN];   
										/*!< @brief 2D array with "num_of_awards" awards stored of size 
										PCDB_RMD_MAX_AWARDS_LEN each*/
}PCDB_RMD_AWARD_LIST;

/*! @brief structure for the Key word Tags .Stored in E_XCATALOG_PROP_KEYWORD_TAG*/
typedef struct _PCDB_RMD_KEYWORD_TAG_
{
    XUSHORT num_of_keyword;				/*!< @brief Number of key word stored*/
    XUCHAR keyword_list[PCDB_RMD_MAX_KEY_TAGS][PCDB_RMD_MAX_KEY_TAG_LEN]; 
										/*!< @brief  2D araay stores "num_of_keyword"  keywords 
										of size PCDB_RMD_MAX_KEY_TAG_LEN each*/
}PCDB_RMD_KEYWORD_TAG;


/*! @brief Structure specifies information of individual credit of type PCDB_CREDIT_TYPE*/
typedef struct _PCDB_RMD_CREDIT_INFO_
{
    PCDB_RMD_CREDIT_TYPE credit_type;								/*!< @brief type of the credit*/
    XUCHAR person_title[PCDB_RMD_PERSON_TITLE_MAX_LEN]; 			/*!< @brief Title of the person*/ 
    XUCHAR person_given_name[PCDB_RMD_PERSON_GIVEN_NAME_MAX_LEN];	/*!< @brief Name of the person*/
    XUCHAR person_family_name[PCDB_RMD_PERSON_FAMILY_NAME_MAX_LEN];	/*!< @brief family name of the person*/
    XUCHAR organisation[PCDB_RMD_PERSON_ORGANISATION_NAME_MAX_LEN];	/*!< @brief persons Organisation name*/
}PCDB_RMD_CREDIT_INFO;

/*! @brief Structure stores the number of credits of type PCDB_RMD_CREDIT_INFO each.Stored in E_XCATALOG_PROP_CREDIT_INFO*/
typedef struct _PCDB_RMD_CREDIT_
{
    XUSHORT num_of_credits;					/*!< @brief Number of credits */
    PCDB_RMD_CREDIT_INFO credit_info[PCDB_RMD_MAX_CREDITS];
											/*!< @brief  Stores "num_of_credits" credit 
											information of typePCDB_RMD_CREDIT_INFO */
}PCDB_RMD_CREDIT;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*! @} */

/** @addtogroup Retrieve Results */
/*! @{ */

#endif /* _PCDB_RMD_PLUGIN_H_*/









