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
*  Task/Module Name    :one way Recommendation    main                        *
*  File Name           :  recommendations.h                                   *
*  Author              : Smitha B S                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :   One way recommendation Interfaces                  *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
* 
*                                                                             *
******************************************************************************/
#ifndef _RECOMMENDATIONS_H_
#define _RECOMMENDATIONS_H_

#define OWR_MAX_FILENAME_LENGTH  (255)
#define OWR_MAX_TITLENAME_LENGTH  (255)
#define OWR_MAX_ZIP_CODE_SIZE    (8) 


/* Different possible States of One way recommendation component.
OWR_STATE_INIT --> System will be in this state during bootup. During this stage recommendation database is created
                        with the latest availabe recommendation modules (modules are fetched from network if new version
                        avilable else persisted modules are used to create DB).  After the persistence is complete, App is
                        notified about completion of OWR init. Only After this notification applicaiton should
                        proceed further. From this state System should move to OWR_STATE_READY.

OWR_STATE_BUSY --> System will be in this state during recommendation database creation. If the DB creation is success,
                             swimlane(if any) is fetched form network. In this state no querries from application for
                            recommendation data are processed as the recommendation Db is in inconsistent state. From this state System
                            should move to OWR_STATE_READY.

OWR_STATE_READY--> System will be in this state after recommendation database creation and peristence of recommendation modules.
                            During this state application can querry for swimlane data. In the current state one way recommendation
                            system will initiate swimlane fetch. If there is new version of swimlane data available on
                            the network, the swimlane module fetch is initiated and on successful fecth system should
                            move to OWR_STATE_BUSY during recommendation DB creation.
*/
typedef enum _OWR_STATE
{
    OWR_STATE_INIT,
    OWR_STATE_BUSY,
    OWR_STATE_READY
}OWR_STATE;

typedef enum _OWR_UPDATE_TYPE
{
    OWR_UPDATE_TYPE_INVALID = 0,
    OWR_UPDATE_TYPE_STANDBY,
    OWR_UPDATE_TYPE_RECOMMENDATION_METADATA,
    OWR_UPDATE_TYPE_VIEWING_PATTERN,
    OWR_UPDATE_TYPE_SUBSCRIPTION_INFO,
    OWR_UPDATE_TYPE_ZIPCODE,
    OWR_UPDATE_TYPE_NIT,
    OWR_UPDATE_TYPE_MAX
}OWR_UPDATE_TYPE;

typedef enum _OWR_SWIMLANE_TYPE
{
    OWR_SWIMLANE_TYPE_INVALID = 0,
    OWR_SWIMLANE_TYPE_RECOMMENDATION,
    OWR_SWIMLANE_TYPE_PROMOTION,
    OWR_SWIMLANE_TYPE_MAX
}OWR_SWIMLANE_TYPE;

typedef enum _OWR_SWIMLANE_ITEM_TYPE
{
    OWR_SWIMLANE_ITEM_TYPE_INVALID = 0,
    OWR_SWIMLANE_ITEM_TYPE_MVC,
    OWR_SWIMLANE_ITEM_TYPE_MVG,
    OWR_SWIMLANE_ITEM_TYPE_RECOMMENDATION_CHANNEL,
    OWR_SWIMLANE_ITEM_TYPE_RECOMMEDNDATION_EVENT,
    OWR_SWIMLANE_ITEM_TYPE_PROMOTION
}OWR_SWIMLANE_ITEM_TYPE;

typedef struct _SWIMLANE_INFO
{
    ULONG id;
    OWR_SWIMLANE_TYPE type;
    UBYTE title[OWR_MAX_TITLENAME_LENGTH];
    ISO639 lang_code;
}SWIMLANE_INFO;

typedef struct _OWR_SWIMLANE_LIST
{
    UBYTE swimlane_list_size;
    SWIMLANE_INFO *swimlane_info;
}OWR_SWIMLANE_LIST;


typedef struct _SWIMLANE_ITEM_INFO
{
    ULONG id;
    OWR_SWIMLANE_ITEM_TYPE  type;
    LOCATOR locator;
    UBYTE   link[OWR_MAX_FILENAME_LENGTH];
    UBYTE image_path[OWR_MAX_FILENAME_LENGTH];
    ULONG zone_id;
    ULONG campaign_id;
    ULONG asset_id;
}SWIMLANE_ITEM_INFO;

typedef struct _OWR_SWIMLANE_ITEM_LIST
{
    ULONG swimlane_id;
    UBYTE swimlane_item_list_size;
    SWIMLANE_ITEM_INFO *swimlane_item_info;
}OWR_SWIMLANE_ITEM_LIST;


/* Structure for swimlane_module.
module_version --> Version of the module acquired
module_name --> Name of the the module
module_size --> Module data size
module_data --> Pointer to the module data
*/
typedef struct _OWR_SWIMLANE_MODULE
{
    ULONG module_handle;
    UBYTE module_name[OWR_MAX_FILENAME_LENGTH];
    ULONG module_size;
    UBYTE *module_data; 
}OWR_SWIMLANE_MODULE;

typedef struct _OWR_INFO
{
    OWR_STATE owr_state;
    ISO639 current_language;
    UBYTE zip_code[OWR_MAX_ZIP_CODE_SIZE];
    OWR_SWIMLANE_MODULE current_module;
}OWR_INFO;

extern STATUS  ENGAPIVideoguardGetZipCode(UBYTE* zipcode_string);

/*********************************************************************/
/* Function: OWR_Init                               */
/*                                                                   */
/* Description:Initialize recommendations engine                     */
/*                                                                   */
/* Parameters: STATUS                                                  */
/*       Return    :STATUS                                            */
/*********************************************************************/
STATUS OWR_Init(void);

/*********************************************************************/
/* Function: OWR_StartAcquisition                                     */
/*                                                                    */
/* Description:Start acquisiton of jason file                         */
/*                                                                    */
/* Parameters: STATUS                                                 */
/*       Return    :STATUS                                            */
/*********************************************************************/

STATUS OWR_StartAcquisition(void);

/*********************************************************************/
/* Function: OWR_HandleUpdate                                          */
/*                                                                    */
/* Description:Update recommendations engine                          */
/*                                                                    */
/* Parameters: OWR_UPDATE_TYPE update_type                            */
/*       Return    :STATUS                                            */
/*********************************************************************/

STATUS OWR_HandleUpdate(OWR_UPDATE_TYPE update_type);


/*********************************************************************/
/* Function: ENGAPIOWRGetNumberofSwimlanes                           */
/*                                                                   */
/* Description:Get number of swimlanes                              */
/*                                                                   */
/* Parameters: none                                                  */
/*   Return    :ULONG                                                */
/*********************************************************************/
ULONG ENGAPIOWRGetNumberofSwimlanes(void);

/*********************************************************************/
/* Function: ENGAPIOWRGetSwimlaneList                                */
/*                                                                   */
/* Description:Get swimlane item list                                 */
/*                                                                   */
/* Parameters: swimlane_list                                         */
/*    Return    :STATUS                                              */
/*********************************************************************/
STATUS ENGAPIOWRGetSwimlaneList(OWR_SWIMLANE_LIST *swimlane_list);

/*********************************************************************/
/* Function: ENGAPIOWRCreateSwimlaneItemList                         */
/*                                                                   */
/* Description:create swimlane item list                             */
/*                                                                   */
/* Parameters: swimlane_item_list                                   */
/*   Return    :STATUS                                            */
/*********************************************************************/
STATUS ENGAPIOWRCreateSwimlaneItemList(OWR_SWIMLANE_ITEM_LIST *swimlane_item_list);

/*********************************************************************/
/* Function: ENGAPIOWRDestroySwimlaneItemList                        */
/*                                                                   */
/* Description:Destroy swimlane item list                            */
/*                                                                   */
/* Parameters: swimlaneid                                            */
/*     Return    :void                                              */
/*********************************************************************/
void ENGAPIOWRDestroySwimlaneItemList(ULONG swimlane_id);

/*********************************************************************/
/* Function: OWRSetEPGLangauge                              */
/*                                                                   */
/* Description:                */
/*                                                                   */
/* Parameters:                                   */
/*                                   */
/*                                                                   */
/* Returns:                                                                    */
/*                                                 */
/*********************************************************************/
void OWRSetEPGLangauge(ISO639* language);

/*********************************************************************/
/* Function: ENGAPIIsMinPosterPercentageDownloadedForOWR             */
/*                                                                   */
/* Description: Checks if min % of posters are downloaded. The       */
/*              percentage is configured via client.h. It can        */
/*              be used to control display of OWR menu only if the   */
/*              percentage criteria is met as in Bharti              */
/*                                                                   */
/* Parameters:                                                       */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/*********************************************************************/
BOOLEAN ENGAPIIsMinPosterPercentageDownloadedForOWR(void);

/*********************************************************************/
/* Function: ENGAPIGetFilteredMostViewedGenres                       */
/*                                                                   */
/* Description: Retrieves filtered subgenres list of                 */
/*                     input genre based on MVG                      */
/*                                                                   */
/* Parameters: filter_genre_value, include_filter_genre_value        */
/*                      num_items,genre_list                         */
/*                                                                   */
/* Returns: STATUS                                                   */
/*                                                                   */
/*********************************************************************/
STATUS  ENGAPIGetFilteredMostViewedGenres(_in_ UBYTE  filter_genre_value,_in_ UBYTE include_filter_genre_value,
                                        _in_out_ UBYTE *num_items, _out_ UBYTE *genre_list);

/*********************************************************************/
/* Function: OWR_HandleRecommendationUpdate                              */
/*                                                                   */
/* Description:                */
/*                                                                   */
/* Parameters:                                   */
/*                                   */
/*                                                                   */
/* Returns:                                                                    */
/*                                                 */
/*********************************************************************/
STATUS OWR_HandleRecommendationUpdate(void *payload);

void OWRPARSER_GetDiagnosticsData(UBYTE *diaginfo_buffer, USHORT buffer_size);

/*********************************************************************/
/* Function: OWR_IsThisServiceOWRRC                       */
/*                                                                   */
/* Description:Determines if given service is part of OWR RC items   */
/*                                                                   */
/* Returns:    BOOLEAN                                                  */
/*                                                                   */
/* Parameters: SERVICE_REF                                                  */
/*********************************************************************/
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
BOOLEAN OWR_IsRecommendationChannel(SERVICE_REF *service_ref);
#endif /* FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS*/
/*********************************************************************/
/* Function: OWR_GetDiagnosticInfo                                   */
/*                                                                   */
/* Description: Adding more diagnostic info to the CEMS diagnostic   */
/*              screen like no of swimlanes, posters downloaded, db type*/
/*                                                                   */
/* Parameters:                                                       */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/*********************************************************************/
void OWR_GetDiagnosticInfo(UBYTE *diaginfo_buffer, USHORT buffer_size);

#endif /*  _RECOMMENDATIONS_H_*/
