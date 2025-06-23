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
*  Task/Module Name    :  Database                                            *
*  File Name           :  dldatabase.h                                        *
*  Author              :  Pranay J                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)               *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author: pranayj         $$Date:                       *
*                                                                             *
******************************************************************************/
#ifndef _DL_DATABASE_H_
#define _DL_DATABASE_H_

/*----------------------- Structures --------------------------*/
#define DL_INVALID_PROFILE_ID       (0xFFFF)
#define DL_INVALID_ASSET_ID         (0x0)
#define DL_INVALID_CAMPAIGN_ID      (0xFFFFFFFF)
#define DL_MAX_APPLICABLE_PROFILES  (255)
#define DL_MAX_APPLICABLE_CAMPAIGNS_PER_ZONE (100)

typedef enum _DL_DATABASE_TYPE
{
    DL_DATABASE_TYPE_INVALID        = -1,
    DL_DATABASE_TYPE_RESIDENT       = 0,
    DL_DATABASE_TYPE_NETWORK        = 1,
    DL_DATABASE_MAX
}DL_DB_TYPE;

/*----------------------- Asset DB--------------------------*/

typedef struct _DL_ASSET_LIST_NODE
{
    DL_ASSET asset; /* Asset Data */
    struct _DL_ASSET_LIST_NODE* next; /* Next Image */
}DL_ASSET_LIST_NODE;

/*----------------------- Template DB --------------------------*/

typedef struct _DL_TEMPLATE_LIST_NODE
{
    DL_TEMPLATE dl_template; /* Template */
    struct _DL_TEMPLATE_LIST_NODE* next; /* Next Template */
}DL_TEMPLATE_LIST_NODE;

/*----------------------- Campaign DB --------------------------*/

typedef struct _DL_CAMPAIGN_LIST_NODE
{
    DL_CAMPAIGN campaign; /* Campaign */
    struct _DL_CAMPAIGN_LIST_NODE* next; /* Next Campaign */
}DL_CAMPAIGN_LIST_NODE;

/*----------------------- Profile DB--------------------------*/

typedef struct _DL_APPLICABLE_PROFILES
{
    USHORT profile_id[DL_MAX_APPLICABLE_PROFILES]; /* Profile IDs applicable for the given STB */
}DL_APPLICABLE_PROFILES;

typedef struct _DL_CAMPAIGN_ZONE_PAIR_INFO
{
    USHORT zone_id; /* Unique identifier for the zone */
    ULONG campaign_id; /* Unique identifier for the Campaign */
}DL_CAMPAIGN_ZONE_PAIR_INFO;

/**************************** CAMPAIGN DATABASE *******************************/

/*********************************************************************/
/* Function: DLDATABASE_CreateTempCampaignNode                       */
/*                                                                   */
/* Description:Create a Temprary campaign Node                       */
/*                                                                   */
/* Returns:    DL_CAMPAIGN_LIST_NODE*                                */
/*                                                                   */
/* Parameters: none                                                  */
/*********************************************************************/
DL_CAMPAIGN_LIST_NODE *DLDATABASE_CreateTempCampaignNode(void);

/*********************************************************************/
/* Function: DLDATABASE_DeleteCampaignNode                           */
/*                                                                   */
/* Description:Delete a Campaign node                                */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: DL_CAMPAIGN_LIST_NODE** campaign_node                 */
/*********************************************************************/
void DLDATABASE_DeleteCampaignNode(DL_CAMPAIGN_LIST_NODE** campaign_node);

/*********************************************************************/
/* Function: DLDATABASE_AddCampaignNodeToCampaignDatabase            */
/*                                                                   */
/* Description:Adds Campaign to Campaign Database                    */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: DL_CAMPAIGN_LIST_NODE* campaign_node                  */
/*********************************************************************/
void DLDATABASE_AddCampaignNodeToCampaignDatabase(DL_CAMPAIGN_LIST_NODE* campaign_node);

/*********************************************************************/
/* Function: DLDATABASE_GetCampaignFromCampaignDatabase              */
/*                                                                   */
/* Description:Get campaign from database                            */
/*                                                                   */
/* Returns:    DL_CAMPAIGN*, NULL if not found                       */
/*                                                                   */
/* Parameters: ULONG campaign_id                                     */
/*********************************************************************/
DL_CAMPAIGN *DLDATABASE_GetCampaignFromCampaignDatabase(ULONG campaign_id);

/*********************************************************************/
/* Function: DLDATABASE_RemoveCampaignNodeFromCampaignDatabase       */
/*                                                                   */
/* Description:Remove campaign from database                         */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: DL_CAMPAIGN_LIST_NODE** campaign_node                 */
/*********************************************************************/
void DLDATABASE_RemoveCampaignNodeFromCampaignDatabase(DL_CAMPAIGN_LIST_NODE** campaign_node);

/*********************************************************************/
/* Function: DLDATABASE_MakeCampaignDatabaseInvalid                  */
/*                                                                   */
/* Description:Marks all nodes in campaign datbase as invalid        */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: none                */
/*********************************************************************/
void DLDATABASE_MakeCampaignDatabaseInvalid(void);

/*********************************************************************/
/* Function: DLDATABASE_RemoveInvalidNodesFromCampaignDatabase       */
/*                                                                   */
/* Description:Removes all invalid campaigns from database           */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: DL_CAMPAIGN_LIST_NODE** campaign_node                 */
/*********************************************************************/
void DLDATABASE_RemoveInvalidNodesFromCampaignDatabase(void);

/********************************* Template DATABASE *****************************/

/*********************************************************************/
/* Function: DLDATABASE_CreateTempTemplateNode                       */
/*                                                                   */
/* Description:Create a Temporary template Node                       */
/*                                                                   */
/* Returns:    DL_TEMPLATE_LIST_NODE*                                */
/*                                                                   */
/* Parameters: none                                                  */
/*********************************************************************/
DL_TEMPLATE_LIST_NODE *DLDATABASE_CreateTempTemplateNode(void);

/*********************************************************************/
/* Function: DLDATABASE_DeleteTemplateNode                           */
/*                                                                   */
/* Description:Delete a template node                                */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: DL_TEMPLATE_LIST_NODE** template_node                 */
/*********************************************************************/
void DLDATABASE_DeleteTemplateNode(DL_TEMPLATE_LIST_NODE** template_node);

/*********************************************************************/
/* Function: DLDATABASE_AddTemplateNodeToTemplateDatabase            */
/*                                                                   */
/* Description:Adds template to template Database                    */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: DL_TEMPLATE_LIST_NODE* template_node                  */
/*********************************************************************/
void DLDATABASE_AddTemplateNodeToTemplateDatabase(DL_TEMPLATE_LIST_NODE* template_node);

/*********************************************************************/
/* Function: DLDATABASE_GetTemplateFromTemplateDatabase              */
/*                                                                   */
/* Description:Get template from database                            */
/*                                                                   */
/* Returns:    DL_TEMPLATE*, NULL if not found                       */
/*                                                                   */
/* Parameters: ULONG template_instance_id                                     */
/*********************************************************************/
DL_TEMPLATE *DLDATABASE_GetTemplateFromTemplateDatabase(ULONG template_instance_id);

/*********************************************************************/
/* Function: DLDATABASE_RemoveTemplateNodeFromTemplateDatabase       */
/*                                                                   */
/* Description:Remove template from database                         */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: DL_TEMPLATE_LIST_NODE** template_node                 */
/*********************************************************************/
void DLDATABASE_RemoveTemplateNodeFromTemplateDatabase(DL_TEMPLATE_LIST_NODE** node);

/*********************************************************************/
/* Function: DLDATABASE_MakeTemplateDatabaseInvalid                  */
/*                                                                   */
/* Description:Marks all nodes in template datbase as invalid        */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: none                */
/*********************************************************************/
void DLDATABASE_MakeTemplateDatabaseInvalid(void);

/*********************************************************************/
/* Function: DLDATABASE_RemoveInvalidNodesFromCampaignDatabase       */
/*                                                                   */
/* Description:Removes all invalid template from database           */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: none                 */
/*********************************************************************/
void DLDATABASE_RemoveInvalidNodesFromTemplateDatabase(void);

/********************************* ASSET DATABASE *****************************/

/*********************************************************************/
/* Function: DLDATABASE_CreateTempAssetNode                          */
/*                                                                   */
/* Description:Create a Temprorary Asset Node                        */
/*                                                                   */
/* Returns:    DL_ASSET_LIST_NODE*                                   */
/*                                                                   */
/* Parameters: none                                                  */
/*********************************************************************/
DL_ASSET_LIST_NODE *DLDATABASE_CreateTempAssetNode(ULONG asset_type);

/*********************************************************************/
/* Function: DLDATABASE_DeleteAssetNode                              */
/*                                                                   */
/* Description:Delete Asset Node                                     */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: DL_ASSET_LIST_NODE** asset_node                       */
/*********************************************************************/
void DLDATABASE_DeleteAssetNode(DL_ASSET_LIST_NODE** asset_node);

/*********************************************************************/
/* Function: DLDATABASE_AddAssetNodeToAssetDatabase                  */
/*                                                                   */
/* Description:Add asset to database                                 */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: DL_ASSET_LIST_NODE* asset_node                        */
/*********************************************************************/
void DLDATABASE_AddAssetNodeToAssetDatabase(DL_ASSET_LIST_NODE* asset_node);

/*********************************************************************/
/* Function: DLDATABASE_GetAssetFromAssetDatabase                    */
/*                                                                   */
/* Description:Get asset from database                               */
/*                                                                   */
/* Returns:    DL_ASSET*, NULL if not found                          */
/*                                                                   */
/* Parameters: ULONG asset_id                                        */
/*********************************************************************/
DL_ASSET *DLDATABASE_GetAssetFromAssetDatabase(ULONG asset_id);

/*********************************************************************/
/* Function: DLDATABASE_RemoveAssetNodeFromAssetDatabase             */
/*                                                                   */
/* Description:Remove Asset from database                            */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: DL_ASSET* asset                                       */
/*********************************************************************/
void DLDATABASE_RemoveAssetNodeFromAssetDatabase(DL_ASSET* asset);


/******************************* PROFILE DATABASE *****************************/

/*********************************************************************/
/* Function: DLDATABASE_AddProfileToDatabase                         */
/*                                                                   */
/* Description:Add profile to database                               */
/*                                                                   */
/* Returns: DL_OK - Sucess , DL_ERROR - FAILURE                      */
/*                                                                   */
/* Parameters: _in_ USHORT profile_id                                */
/*********************************************************************/
DL_STATUS DLDATABASE_AddProfileToDatabase(_in_ USHORT profile_id);

/*********************************************************************/
/* Function: DLDATABASE_IsProfileApplicable                          */
/*                                                                   */
/* Description:Checks if the profile is applicable                   */
/*                                                                   */
/* Returns:    BOOLEAN, TRUE if applicable                           */
/*                                                                   */
/* Parameters: ULONG profile_id                                      */
/*********************************************************************/
BOOLEAN DLDATABASE_IsProfileApplicable(ULONG profile_id);

/*********************************************************************/
/* Function: DLDATABASE_ResetProfileDatabase                         */
/*                                                                   */
/* Description:Resets the profile database                           */
/*                                                                   */
/* Returns:    BOOLEAN, TRUE if valid none                           */
/*                                                                   */
/* Parameters: none                                                  */
/*********************************************************************/
void DLDATABASE_ResetProfileDatabase(void);

/****************************** DATABASE SEARCH *******************************/

/*********************************************************************/
/* Function: DLDATABASE_GetAdAsset                           */
/*                                                                   */
/* Description:Searches the database for getting asset by zone ID    */
/*                                                                   */
/* Returns:    DL_OK if asset found                                  */
/*                                                                   */
/* Parameters: _in_ USHORT zone_id                                   */
/*             _out_ DL_AD_ASSET_INFO* asset                         */
/*             _out_ LONG *ad_repeat_time                            */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLDATABASE_GetAdAsset(_in_ USHORT zone_id,_out_ DL_AD_ASSET_INFO* asset_info,
                                        _out_ LONG *ad_repeat_time);

/*********************************************************************/
/* Function: DLDATABASE_GetAdAssetByFetchStatus                      */
/*                                                                   */
/* Description:Get Image asset from database                         */
/*                                                                   */
/* Returns:    DL_ASSET*, NULL if not found                          */
/*                                                                   */
/* Parameters: _in_ DL_ASSET_TYPE asset_type                         */
/*             _in_ DL_IMAGE_FETCH_STATUS fetch_status               */
/*********************************************************************/
DL_ASSET *DLDATABASE_GetAdAssetByFetchStatus(DL_ASSET_TYPE asset_type, DL_ASSET_FETCH_STATUS fetch_status);

/*********************************************************************/
/* Function:                                         */
/*                                                                   */
/* Description:                               */
/*                                                                   */
/* Parameters:                                                   */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLDATABASE_UpdateAssetInfo(ULONG asset_id, DL_ASSET_FETCH_STATUS fetch_status,
                                                        UBYTE *storage_path);

/*********************************************************************/
/* Function: DLDATABASE_GetPersistableAsset                          */
/*                                                                   */
/* Description:Get Persistable asset from database                   */
/*                                                                   */
/* Returns:    DL_ASSET*, NULL if not found                          */
/*                                                                   */
/* Parameters: _in_ DL_ASSET_TYPE asset_type
/*             _in_ DL_ASSET_FETCH_STATUS fetch_status               */
/*********************************************************************/
DL_ASSET *DLDATABASE_GetPersistableAsset(_in_ DL_ASSET_TYPE asset_type, _in_ DL_ASSET_FETCH_STATUS fetch_status);

/*********************************************************************/
/* Function: DLDATABASE_GetNextPopupAdAsset                       */
/*                                                                   */
/* Description: Get the first Auto Ad campaign ID and start timer    */
/*                                                                   */
/* Parameters: IN - zone id                                          */
/*             OUT - ad_repeat_time                                  */
/*                                                                   */
/*********************************************************************/
void DLDATABASE_GetNextPopupAdAsset(_in_ USHORT zone_id, _out_ LONG *ad_repeat_time);

/*********************************************************************/
/* Function: DLDATABASE_GetAdAssetList                           */
/*                                                                   */
/* Description:Searches the database for getting asset list   */
/*                                                                   */
/* Returns:    DL_OK if asset found                                  */
/*                                                                   */
/* Parameters: _in_ USHORT zone_id                                   */
/*             _out_ DL_AD_ASSET_LIST* asset_list                         */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLDATABASE_GetAdAssetList(_in_ USHORT zone_id,_in_out_ DL_AD_ASSET_LIST* asset_list);

/*********************************************************************/
/* Function: DLDATABASE_SetAdAssetShowed                           */
/*                                                                   */
/* Description:   */
/*                                                                   */
/* Returns:    DL_OK if asset found                                  */
/*                                                                   */
/* Parameters: _in_ ULONG campaign_id                                   */
/*             _out_ ULONG asset_id                         */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLDATABASE_SetAdAssetShowed(_in_ ULONG campaign_id,_in_ ULONG asset_id);

/*********************************************************************/
/* Function: DLDATABASE_GetNumOfAdAssets                           */
/*                                                                   */
/* Description:   */
/*                                                                   */
/* Returns:    ULONG number of ad assets                                  */
/*                                                                   */
/* Parameters: _in_ USHORT zone_id                                   */
/*********************************************************************/
ULONG DLDATABASE_GetNumOfAdAssets(_in_ USHORT zone_id);

/*********************************************************************/
/* Function: DLDATABASE_MakeAssetsPersistableByZoneID                           */
/*                                                                   */
/* Description:   */
/*                                                                   */
/* Returns:                  */
/*                                                                   */
/* Parameters: _in_ USHORT zone_id                                   */
/*********************************************************************/
void DLDATABASE_MakeAssetsPersistableByZoneID(_in_ USHORT zone_id);

/*********************************************************************/
/* Function: DLDATABASE_GetPersistableImageAsset                     */
/*                                                                   */
/* Description:Get Image asset from database                         */
/*                                                                   */
/* Returns:    DL_ASSET*, NULL if not found                          */
/*                                                                   */
/* Parameters: _in_ DL_IMAGE_TYPE image_type                         */
/*             _in_ DL_IMAGE_FETCH_STATUS fetch_status               */
/*********************************************************************/
DL_ASSET *DLDATABASE_GetPersistableImageAsset(_in_ DL_IMAGE_TYPE image_type,_in_ DL_ASSET_FETCH_STATUS fetch_status);

/*********************************************************************/
/* Function: DLDATABASE_SetActiveAdDataBaseType                      */
/*                                                                   */
/* Description: Set the active database. Based on this type          */
/*                DL_DATABASE_TYPE_NETWORK or DL_DATABASE_TYPE_RESIDENT */
/*                database will be accessed                          */
/*                                                                   */
/* Returns:    void                                                  */
/*                                                                   */
/* Parameters: _in_ DL_DB_TYPE dl_db_type                            */
/*                        type of the database to be accessed        */   
/*********************************************************************/
void DLDATABASE_SetActiveAdDataBaseType(DL_DB_TYPE dl_db_type);

/*********************************************************************/
/* Function: DLDATABASE_GetActiveAdDataBaseType                      */
/*                                                                   */
/* Description: Get the active database.                             */
/*                                                                   */
/* Returns:    DL_DB_TYPE dl_db_type                                 */
/*                        type of the currently set database         */
/* Parameters: void                                                  */
/*                                                                   */   
/*********************************************************************/
DL_DB_TYPE DLDATABASE_GetActiveAdDataBaseType(void);

/*********************************************************************/
/* Function: DLDATABASE_UpdateResidentImageAssetInfo                 */
/*                                                                   */
/* Description: Sets the fetch status to all the assets in the current */
/*              image database                                       */
/*                                                                   */
/* Returns:    DL_STATUS                                             */    
/*                                                                   */
/* Parameters: DL_ASSET_FETCH_STATUS : status to set                 */
/*********************************************************************/
DL_STATUS DLDATABASE_UpdateResidentImageAssetInfo(DL_ASSET_FETCH_STATUS fetch_status);

/*********************************************************************/
/* Function: DLDATABASE_UpdateTemplateInfoInCampaignDatabase                 */
/*                                                                   */
/* Description:  Updates the campaign database with linkede template info       */
/*                                                                   */
/* Returns:                                                 */    
/*                                                                   */
/* Parameters:                */
/*********************************************************************/
void DLDATABASE_UpdateTemplateInfoInCampaignDatabase(void);

/*********************************************************************/
/* Function: DLDATABASE_GetAdAssetByAssetID                           */
/*                                                                   */
/* Description:Searches the database for getting asset by asset ID    */
/*                                                                   */
/* Returns:    DL_OK if asset found                                  */
/*                                                                   */
/* Parameters: _in_ ULONG asset_id                                   */
/*             _out_ DL_AD_ASSET_INFO* asset                         */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLDATABASE_GetAdAssetByAssetID(_in_ ULONG asset_id,_out_ DL_AD_ASSET_INFO* asset_info);

BOOLEAN DLDATABASE_IsCampaignAvailalbe(_in_ USHORT zone_id);
#ifdef FEATURE_NGBH_SUPPORT
/*********************************************************************/
/* Function: DLDATABASE_GetActiveCampaignList                        */
/*                                                                   */
/* Description: Get Active Campaign List                             */
/*                                                                   */
/* Returns:    DL_CAMPAIGN_LIST_NODE*                                */
/*                                                                   */
/* Parameters: none                                                  */
/*********************************************************************/
DL_CAMPAIGN_LIST_NODE *DLDATABASE_GetActiveCampaignList(void);
#endif /* FEATURE_NGBH_SUPPORT */

/*********************************************************************/
/* Function: DLDATABASE_PopulatePersistableCampaign                   */
/*                                                                   */
/* Description: Populates Persistable campaign infor                  */
/*                                                                   */
/* Returns:    DL_STATUS            *                                */
/*                                                                   */
/* Parameters: none                                                  */
/*********************************************************************/
DL_STATUS DLDATABASE_PopulatePersistableCampaign(const UBYTE *campaign_data, ULONG campaign_size,
        UBYTE **applicable_campaign_data, ULONG *applicable_campaign_size);

#endif /* _DL_DATABASE_H_ */

