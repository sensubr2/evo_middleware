/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Lite                                        *
*  Task/Module Name    :  Dynamic Lite Main                                   *
*  File Name           :  dynamiclite.h                                       *
*  Author              :  Venkata G                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                  *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.40  $$Author:   ashishg   $$Date:   apr 25 2011 15:57:44  $ *
*                                                                             *
******************************************************************************/

#ifndef _DYNAMIC_LITE_H_
#define _DYNAMIC_LITE_H_

/*----------------------- Defines --------------------------*/

#define DL_INVALID_MODULE_VERSION (0xFF)
#define DL_MAX_MODULE_ACQUIRE (5)
#define DL_MAX_APP_NAME_LENGTH        (32)

/* Function pointer for module paraing*/
typedef DL_STATUS (*fpParseModule)(_in_ UBYTE* file_data, _in_ ULONG file_size);
/*----------------------- Enumerations --------------------------*/

/* Dynamiclite Module Types */
typedef enum _DL_MODULE_TYPE
{
    DL_MODULE_TYPE_INVALID = -1,
    DL_MODULE_TYPE_CONTROL,
    DL_MODULE_TYPE_RESOURCE,
    DL_MODULE_TYPE_MAX
}DL_MODULE_TYPE;

/* Control Module Type */
typedef enum _DL_CONTROL_MODULE_TYPE
{
    DL_CONTROL_MODULE_TYPE_ADT,
    DL_CONTROL_MODULE_TYPE_CAMPAIGN,
    DL_CONTROL_MODULE_TYPE_TEMPLATE,
    DL_CONTROL_MODULE_TYPE_IMAGE_LIST,
    DL_CONTROL_MODULE_TYPE_MAX
}DL_CONTROL_MODULE_TYPE;

/* Resource Module Type */
typedef enum _DL_RESOURCE_MODULE_TYPE
{
    DL_MODULE_TYPE_AD_IMAGE,
    DL_RESOURCE_MODULE_TYPE_MAX
}DL_RESOURCE_MODULE_TYPE;

/* Different possible States of Dynamic Lite component.
DL_STATE_INIT --> System will be in this state during bootup. During this stage ad database is created
                        with the latest availabe ad modules (modules are fetched from network if new version
                        avilable else persisted modules are used to create DB). The new modules along with
                        iframe(if any) are persisted in this state. After the persistence is complete, App is
                        notified about completion of DL init. Only After this notification applicaiton should
                        proceed further. From this state System should move to DL_STATE_READY.

DL_STATE_BUSY --> System will be in this state during Ad database creation. If the DB creation is success,
                             iframe(if any) is fetched form network. In this state no querries from application for
                            ad data are processed as the Ad Db is in inconsistent state. From this state System
                            should move to DL_STATE_READY.

DL_STATE_READY--> System will be in this state after Ad database creation and peristence of Ad modules.
                            During this state application can querry for Ad data. In the current state Dynamic lite
                            system will initiate Ad resource fetch. If there is new version of Ad data available on
                            the network, the ad module fetch is initiated and on successful fecth system should
                            move to DL_STATE_BUSY during Ad DB creation.
*/
typedef enum _DL_STATE
{
    DL_STATE_INIT,
    DL_STATE_BUSY,
    DL_STATE_READY
}DL_STATE;

/* Config Params */
typedef enum _DL_CONFIG_PARAM
{
    /* The bootup iframe zone is set by Appengine on init is used to return the persisted iframe(if any)
        url to application whenever Ad database is not avilable*/
    DL_CONFIG_BOOTUP_IFRAME_ZONE_ID,
    DL_CONFIG_BOOTUP_VIDEO_ZONE_ID,
    DL_CONFIG_CURRENT_EPG_LANGUAGE
}DL_CONFIG_PARAM;

typedef enum _DL_ACQUISITION_STATUS
{
    DL_ACQUISITION_STATUS_COMPLETED = 1,
    DL_ACQUISITION_STATUS_FAILED = 2,
    DL_ACQUISITION_STATUS_UPDATED = 3,
    DL_ACQUISITION_STATUS_PERSISTED = 4    
}DL_ACQUISITION_STATUS;

typedef enum _DL_ASSET_DISPLAY_STATUS
{
    DL_ASSET_DISPLAY_STATUS_STARTED = 1,
    DL_ASSET_DISPLAY_STATUS_FINISHED = 2    
}DL_ASSET_DISPLAY_STATUS;

/*----------------------- Structures --------------------------*/
/* Structure for Control Module.
module_type --> Any of DL_CONTROL_MODULE_TYPE
module_handle --> Unique identifation from Data Source for the acquire request of this module.
module_version --> Version of the module acquired
module_name --> Name of the the module
module_size --> Module data size
module_data --> Pointer to the module data
parseModule --> function to parse the module data
*/
typedef struct _DL_CONTROL_MODULE
{
    DL_CONTROL_MODULE_TYPE module_type;
    ULONG module_handle;
    UBYTE module_version;
    UBYTE module_name[DL_MAX_FILENAME_LENGTH];
    ULONG module_size;
    UBYTE *module_data;
    fpParseModule parseModule;
}DL_CONTROL_MODULE;

/* Structure for Resource Module.
module_handle --> Unique identifation from Data Source for the acquire request of this module.
asset_id  --> Unique identifation from Ad DB for the resource
storage_path --> Location where the resource data is stored.(Currently stored in BFS)
*/
typedef struct _DL_RESOURCE_MODULE
{
    ULONG module_handle;
    ULONG asset_id;
    UBYTE storage_path[DL_MAX_FILENAME_LENGTH];
}DL_RESOURCE_MODULE;

/* Structure for current active module.
module_type --> Any of the DL_MODULE_TYPE
num_of_modules_requested --> Number modules requested for acquire.
num_of_modules_acquired --> Number modules acquired successfully
num_of_modules_failed --> Number modules failed to acquire
*/
typedef struct _DL_MODULE_INFO
{
    DL_MODULE_TYPE module_type;
    UBYTE num_of_modules_requested;
    UBYTE num_of_modules_acquired;
    UBYTE num_of_modules_failed;
    union {
        DL_CONTROL_MODULE control_module[DL_CONTROL_MODULE_TYPE_MAX];
        DL_RESOURCE_MODULE resource_module[DL_MAX_MODULE_ACQUIRE];
    }module;
}DL_MODULE_INFO;

typedef struct _DL_POPUP_AD_NODE
{
    NDS_TIME notify_time;
    USHORT zone_id;
    struct _DL_POPUP_AD_NODE* next;
}DL_POPUP_AD_NODE;

typedef struct _DL_POPUP_AD_TIMER_INFO
{
    DL_POPUP_AD_NODE *time_node;
    NDS_TIME exist_alarm_time;
    ULONG timer_id;
}DL_POPUP_AD_TIMER_INFO;

/* Dynamic Lite Info
dl_state  --> current state of dynamiclite
ad_timer_id --> Timer for popup Ad
current_language --> current dynamiclite language
control_module_base --> Control module info with which the Ad DB is created
current_module --> Moudle info which is being acquired now.
resolution_type --> Resolution info. 0 - SD, 1 - HD
*/
typedef struct _DL_INFO
{
    DL_STATE dl_state;
    DL_POPUP_AD_TIMER_INFO ad_timer;
    ISO639 current_language;
    DL_CONTROL_MODULE control_module_base[DL_CONTROL_MODULE_TYPE_MAX];
    DL_MODULE_INFO current_module;
    ULONG resolution_type;
    BOOLEAN ad_acquisition_initiated;
    void (*DataSource_Init)(void);
    void (*DataSource_SetDataInfo)(_in_ void *info);
    UBYTE (*DataSource_GetMaxOpenFile)(DL_MODULE_TYPE module_type);
    DL_STATUS (*DataSource_AcquisitionInit)(_in_ DL_MODULE_TYPE module_type);
    DL_STATUS (*DataSource_AcquireControlModule)(_in_ DL_CONTROL_MODULE *current_module);
    DL_STATUS (*DataSource_AcquireResourceModule)(_in_ DL_RESOURCE_MODULE *current_module,
                                                _in_ UBYTE *module_name);
    DL_STATUS (*DataSource_CloseModule)(ULONG module_handle, DL_MODULE_TYPE module_type);
    DL_STATUS (*DataSource_AcquisitionUnInit)(_in_ UBYTE module_type);
}DL_INFO;

typedef struct _DL_AD_ASSET_INFO
{
    ULONG zone_id;
    ULONG campaign_id;
    ULONG asset_id;
    ULONG duration;
    UBYTE link[DL_MAX_LINKAGE_LENGTH];
    ULONG asset_type;
    union {
        UBYTE video_asset_path[DL_MAX_FILENAME_LENGTH];
        UBYTE image_asset_path[DL_MAX_FILENAME_LENGTH];
        UBYTE text_asset_data[DL_MAX_TEXT_LENGTH];
    }asset_data;
}DL_AD_ASSET_INFO;

typedef struct _DL_AD_ASSET_LIST
{
    DL_AD_ASSET_INFO  *ad_asset_info;
    ULONG  ad_asset_list_size ;
}DL_AD_ASSET_LIST;

/*----------------------- Function Declarations ----------------------*/

/*********************************************************************/
/* Function: DL_Init                                        */
/*                                                                   */
/* Description:Initialize dynamic Lite                               */
/*                                                                   */
/* Parameters: Void                                                  */
/*                                                                   */
/*********************************************************************/
void DL_Init(void);

/*********************************************************************/
/* Function: DLAPIGetAdAsset                                      */
/*                                                                   */
/* Description:Get the Ad Asset                                      */
/*                                                                   */
/* Parameters: IN - Zone ID                                          */
/*             OUT - Pointer to DL_AD_ASSET_INFO                     */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLAPIGetAdAsset(_in_ USHORT zone_id,_out_ DL_AD_ASSET_INFO* asset);

/*********************************************************************/
/* Function: DLAPISetConfigParam                              */
/*                                                                   */
/* Description:Set the config param with Dynamic Lite                */
/*                                                                   */
/* Parameters: IN - DL_CONFIG_PARAM                                  */
/*             IN - void Pointer to Config Data                      */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLAPISetConfigParam(_in_ DL_CONFIG_PARAM config_param,
                    _in_ void* config_data);

/************************************************************************/
/* Function: DLAPIStartAdAcquisition                              */
/*                                                                   */
/* Description: Starts Ad acquisition                                   */
/*                                                                   */
/* Parameters:  IN - void* - Application Information          */
/*                                   */
/* Returns:     DL_OK - Sucess                                          */
/*              DL_ERROR - Failure                                      */
/************************************************************************/
DL_STATUS DLAPIStartAdAcquisition(_in_ void *app_info);

/*********************************************************************/
/* Function: DLAPIHandleStandBy                              */
/*                                                                   */
/* Description:                */
/*                                                                   */
/* Parameters:                                   */
/*                                   */
/*                                                                   */
/* Returns:                                                                    */
/*                                                 */
/*********************************************************************/
void DLAPIHandleStandBy(void);

/*********************************************************************/
/* Function: DLAPISetEPGLangauge                              */
/*                                                                   */
/* Description:                */
/*                                                                   */
/* Parameters:                                   */
/*                                   */
/*                                                                   */
/* Returns:                                                                    */
/*                                                 */
/*********************************************************************/
void DLAPISetEPGLangauge(ISO639* language);

/*********************************************************************/
/* Function: DLAPIResolutionChanged                                  */
/*                                                                   */
/* Description: Set the resolution                                   */
/*                                                                   */
/* Parameters: void                                                  */
/*                                                                   */
/*                                                                   */
/* Returns: void                                                     */
/*                                                                   */
/*********************************************************************/
void DLAPIResolutionChanged(void);

/*********************************************************************/
/* Function: DL_GetCurrentLanguage                              */
/*                                                                   */
/* Description:                */
/*                                                                   */
/* Parameters:                                   */
/*                                   */
/*                                                                   */
/* Returns:                                                                    */
/*                                                 */
/*********************************************************************/
ISO639 DL_GetCurrentLanguage(void);

/*********************************************************************/
/* Function: DL_GetState                                             */
/*                                                                   */
/* Description:                */
/*                                                                   */
/* Parameters:                                   */
/*                                   */
/*                                                                   */
/* Returns:                                                                    */
/*                                                 */
/*********************************************************************/
DL_STATE DL_GetState(void);

/*********************************************************************/
/* Function: DL_GetResolutionType                                    */
/*                                                                   */
/* Description: Get HD/SD resolution info                            */
/*                                                                   */
/* Parameters: void                                                  */
/*                                                                   */
/*                                                                   */
/* Returns: ULONG                                                    */
/*                                                                   */
/*********************************************************************/
ULONG DL_GetResolutionType(void);

/*********************************************************************/
/* Function: DLAPIGetAdAssetList                                      */
/*                                                                   */
/* Description:Get the Ad Asset List                                    */
/*                                                                   */
/* Parameters: IN - Zone ID                                          */
/*             OUT - Pointer to DL_AD_ASSET_LIST                     */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLAPIGetAdAssetList(_in_ USHORT zone_id,_in_out_ DL_AD_ASSET_LIST* asset_list);

/*********************************************************************/
/* Function: DLAPIGetNumOfAdAssets                                      */
/*                                                                   */
/* Description:Get the Num of Ad Assets                                     */
/*                                                                   */
/* Parameters: IN - Zone ID                                          */
/*                                                                   */
/* Returns: ULONG - Num of Ad Assets                                           */
/*********************************************************************/
ULONG DLAPIGetNumOfAdAssets(_in_ USHORT zone_id);

/************************************************************************/
/* Function: DLAPIStartAdPersistence                              */
/*                                                                   */
/* Description: Starts Ad persistence                                   */
/*                                                                   */
/* Parameters:            */
/*                                   */
/* Returns:     DL_OK - Sucess if able to starts persistence                */
/*              DL_ERROR - if there are no assets to persist                                      */
/************************************************************************/
DL_STATUS DLAPIStartAdPersistence(void);

/************************************************************************/
/* Function: DLAPIInitializeAdManager                                   */
/*                                                                      */
/* Description: Create the database with the persisted assets           */
/*                                                                      */
/* Parameters:                                                          */
/*                                                                      */
/* Returns:                                                             */
/************************************************************************/
void DLAPIInitializeAdManager(void);

/*********************************************************************/
/* Function: DLAPIGetAdAssetByAssetID                                      */
/*                                                                   */
/* Description:Get the Ad Asset by asset ID                                     */
/*                                                                   */
/* Parameters: IN - asset_id                                          */
/*             OUT - Pointer to DL_AD_ASSET_INFO                     */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLAPIGetAdAssetByAssetID(_in_ ULONG asset_id,_out_ DL_AD_ASSET_INFO* asset);

/*********************************************************************/
/* Function: DLAPICardDataChanged                                  */
/*                                                                   */
/* Description: Notify to Dynamic lite to recreate the database if there is any bit modified in card                                   */
/*                                                                   */
/* Parameters: void                                                  */
/*                                                                   */
/* Returns: void                                                     */
/*                                                                   */
/*********************************************************************/
void DLAPICardDataChanged(void);

/************************************************************************/
/* Function: DLAPIIsAmsEnabled                                   */
/*                                                                      */
/* Description:To check whether AMS reporting is enabled or not for a campaign       */
/*                                                                      */
/* Parameters: _in_ ULONG campain_id                                  */
/*                                                                      */
/* Returns: BOOLEAN: TRUE-ams_bit enabled         */
/*                              FALSE - ams_bit disbled         */
/************************************************************************/
BOOLEAN DLAPIIsAmsEnabled(_in_ ULONG campain_id);

/************************************************************************/
/* Function: DL_UpdateEPGAdsNvramData                                   */
/*                                                                      */
/* Description:check for persistable asset in database and update the NVRAM flag Accordingly    */
/*                                                                      */
/* Parameters: void                                 */
/*                                                                      */
/* Returns: BOOLEAN: void        */
/*                                                                       */
/************************************************************************/
void DL_UpdateEPGAdsNvramData(void);

/************************************************************************/
/* Function: DYNAMICLITE_GetModule                                   */
/*                                                                      */
/* Description:gets the module information    */
/*                                                                      */
/* Parameters: in ULONG module_handle                                 */
/*                                                                      */
/* Returns: void        */
/*                                                                       */
/************************************************************************/
void* DYNAMICLITE_GetModule(ULONG module_handle);

/************************************************************************/
/* Function: DL_GetCurrentModuleType                                   */
/*                                                                      */
/* Description:gets the module TYPE    */
/*                                                                      */
/* Parameters: in void                                 */
/*                                                                      */
/* Returns: DL_MODULE_TYPE        */
/*                                                                       */
/************************************************************************/
DL_MODULE_TYPE DL_GetCurrentModuleType(void);

/************************************************************************/
/* Function: DLAPISetAdDisplayStatus                                   */
/*                                                                      */
/* Description:To set Ad display status.                                */
/*                                                                      */
/* Parameters: _in_ DL_AD_ASSET_INFO* asset_info                        */
/*             _in_ DL_ASSET_DISPLAY_STATUS status                      */
/*                                                                      */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLAPISetAdDisplayStatus(_in_ DL_AD_ASSET_INFO* asset_info, _in_ DL_ASSET_DISPLAY_STATUS display_status);
/************************************************************************/
/* Function: DLAPIDeletePersistedAdData                                 */
/*                                                                      */
/* Description:Deletes persistent AD Data. Depends upon                 */
/*        Depends upon the FEATURE_ADS_DIRECTORY_SUPPORT  		        */
/* Parameters: NONE                     								*/
/*                                                                      */
/* Returns: DL_OK - Sucess                                           	*/
/*         DL_STATUS_NOT_HANDLED - if  FEATURE_ADS_DIRECTORY_SUPPORT */
/************************************************************************/

DL_STATUS DLAPIDeletePersistedAdData(void);

BOOLEAN DLAPIIsCampaignAvailalbe(_in_ USHORT zone_id);
#endif

