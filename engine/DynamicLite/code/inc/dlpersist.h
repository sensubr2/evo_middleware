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
*  Description         :                                               *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.40  $$Author:   venkatag   $$Date:   apr 25 2011 15:57:44  $ *
*                                                                             *
******************************************************************************/

#ifndef _DL_PERSIST_H_
#define _DL_PERSIST_H_

/*----------------------- Defines --------------------------*/
/* Max Number of Dynamic lite files persisted in FFS.... */
#define DL_MAX_NUM_PERSISTED_FILES (128)

#if defined (FEATURE_NGBH_SUPPORT) || defined (FEATURE_ADS_DIRECTORY_SUPPORT)
#define DL_ADS_FILE_PREFIX  "../ads/"
#define DL_FFS_ADV_SCHEMA   "ffs://adv/"
#define DL_FFS_SCHEMA       "ffs://ads/"
#define DL_CATALOG_NAME     "ffs://ads/adcatalog.bin"
#else
 /* Catalog file which contain info about the persisted modules*/
#define DL_CATALOG_NAME     "ffs://adcatalog.bin"

/* All the files stored in FFS are prefixed with DL_FFS_SCHEMA.. to identify they belong to Dynamiclite*/
#define DL_FFS_SCHEMA       "ffs://"
#endif


#ifdef FEATURE_TMPFS_SUPPORT
/* All the files stored in TMPFS are prefixed with TMPFS path*/
#define DL_TMPFS_SCHEMA     "linuxfs:"
#define DL_MAX_SIZE_LENGTH  (32)

typedef struct _DL_STORAGE_INFO_CONFIG
{
    UBYTE mem_size[DL_MAX_SIZE_LENGTH];                 /* To store the size */
    UBYTE path_name[DL_MAX_FILENAME_LENGTH];            /* To store the path */
} DL_STORAGE_INFO_CONFIG;
#else
/* All the files stored in BFS are prefixed with DL_BFS_SCHEMA&DL_BFS_PARTITION.. to identify they belong to Dynamiclite*/
#define DL_BFS_SCHEMA "bfs://"
#define DL_BFS_PARTITION "b://"
#endif /* FEATURE_TMPFS_SUPPORT */


#define DL_FILE_SCHEMA "file:/"

#define DL_LEGACY_CATALOG_NAME "ffs://dlcatalog.bin"
#define DL_LEGACY_FFS_IFRAME_URL "dliframe.bin"

typedef enum _DL_CATALOG_ENTRY_STATUS
{
    EMPTY = 0,
    VALID,    /* Currently loaded */
    INVALID,         /* Marked for deletion */
}DL_CATALOG_ENTRY_STATUS;
/*----------------------- Structures --------------------------*/
/* An entry will be added in the persited catalog for each file persisted by Dynamiclite.
entry_status --> EMPTY/VALID/INVLAID
module_type --> Any of the DL_MODULE_TYPE
module_sub_type --> Any of DL_CONTROL_MODULE_TYPE / DL_RESOURCE_MODULE_TYPE
module_id --> Id of the file persited in case of DL_RESOURCE_MODULE_TYPE,
                        module version incase of DL_CONTROL_MODULE_TYPE.
module_name --> Name of the persisted file
*/
typedef struct _DL_PERSISTENCE_CATALOG_DATA
{
    DL_CATALOG_ENTRY_STATUS entry_status;
    DL_MODULE_TYPE module_type;
    ULONG module_sub_type;
    ULONG module_id;
    UBYTE module_name[DL_MAX_FILENAME_LENGTH];
}DL_PERSISTENCE_CATALOG_DATA;

/* Format of the Catalog file used by Dynamiclite.
syntax_ver --> syntax version of the catalog
*/
typedef struct _DL_PERSISTENCE_CATALOG
{
    ULONG   syntax_ver;
    DL_PERSISTENCE_CATALOG_DATA catalog_data[DL_MAX_NUM_PERSISTED_FILES];
}DL_PERSISTENCE_CATALOG;

/*----------------------- Function Declarations ----------------------*/
/*********************************************************************/
/* Function: DLPERSIST_Init                                          */
/*                                                                   */
/* Description:  This method init persisted data                     */
/*                                                                   */
/* Parameters: void                                                  */
/*                                                                   */
/*********************************************************************/
void DLPERSIST_Init(void);
#ifdef FEATURE_ADS_DIRECTORY_SUPPORT
/*********************************************************************/
/* Function:  DLPERSIST_DeletePersistedAdData                        */
/*                                                                   */
/* Description: This method is used to delete persist Ad data        */
/*                                                                   */
/* Parameters:  NONE									             */
/*                                                                   */
/*********************************************************************/
void DLPERSIST_DeletePersistedAdData(void);
#endif
/*********************************************************************/
/* Function:  DLPERSIST_PersistAdData                                */
/*                                                                   */
/* Description: This method persist Ad data                          */
/*                                                                   */
/* Parameters:  DL_CONTROL_MODULE *control_module_base               */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLPERSIST_PersistAdData(DL_CONTROL_MODULE *control_module_base);

/*********************************************************************/
/* Function: DLPERSIST_GetAdMetaData                                 */
/*                                                                   */
/* Description: This method get Ad meta data                         */
/*                                                                   */
/* Parameters: DL_CONTROL_MODULE *control_module_base                */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLPERSIST_GetAdMetaData(DL_CONTROL_MODULE *control_module_base);

/*********************************************************************/
/* Function:  DLPERSIST_SetPersistedIframeZoneID                     */
/*                                                                   */
/* Description: This method set persisted Iframe zone ID             */
/*                                                                   */
/* Parameters: USHORT zone_id                                        */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLPERSIST_SetPersistedIframeZoneID(USHORT zone_id);

/*********************************************************************/
/* Function: DLPERSIST_SetPersistedVideoZoneID                       */
/*                                                                   */
/* Description: This method set persisted video zone ID              */
/*                                                                   */
/* Parameters: USHORT zone_id                                        */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLPERSIST_SetPersistedVideoZoneID(USHORT zone_id);

/*********************************************************************/
/* Function: DLPERSIST_GetPersistedIframeZoneID                      */
/*                                                                   */
/* Description: This method get persisted Iframe zone ID             */
/*                                                                   */
/* Parameters: void                                                  */
/*                                                                   */
/*********************************************************************/
USHORT DLPERSIST_GetPersistedIframeZoneID(void);

/*********************************************************************/
/* Function:  DLPERSIST_GetPersistedVideoZoneID                      */
/*                                                                   */
/* Description: This method get persisted video zone ID              */
/*                                                                   */
/* Parameters: void                                                  */
/*                                                                   */
/*********************************************************************/
USHORT DLPERSIST_GetPersistedVideoZoneID(void);

/*********************************************************************/
/* Function: DLPERSIST_UpdateAdDatabaseWithPersistedAssetInfo        */
/*                                                                   */
/* Description: This method update Ad database with persisted asset  */
/*              info.                                                */
/*                                                                   */
/* Parameters: void                                                  */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLPERSIST_UpdateAdDatabaseWithPersistedAssetInfo(void);

/*********************************************************************/
/* Function:  DLPERSIST_DeleteFile                                   */
/*                                                                   */
/* Description: This mehtod delete file                              */
/*                                                                   */
/* Parameters: UBYTE* file_path                                      */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLPERSIST_DeleteFile(UBYTE* file_path);

/*********************************************************************/
/* Function: DLPERSIST_IsAdDataUpdated                               */
/*                                                                   */
/* Description: This method to check Ad data updated or not.         */
/*                                                                   */
/* Parameters: DL_CONTROL_MODULE *control_module_base                */
/*                                                                   */
/*********************************************************************/
BOOLEAN DLPERSIST_IsAdDataUpdated(DL_CONTROL_MODULE *control_module_base);

/*********************************************************************/
/* Function:  DLPERSIST_GetPersistedIFrameAssetID                    */
/*                                                                   */
/* Description: This method to get persisted IFrame asset ID         */
/*                                                                   */
/* Parameters: void                                                  */
/*                                                                   */
/*********************************************************************/
USHORT DLPERSIST_GetPersistedIFrameAssetID(void);

/*********************************************************************/
/* Function: DLPERSIST_GetResidentAdMetaData                         */
/*                                                                   */
/* Description: This method gets the metadata for the resident Assets.*/
/*                                                                   */
/* Parameters: DL_CONTROL_MODULE *control_module                     */
/*                  This parametes gives the name of the control     */
/*                  to be fetched                                    */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLPERSIST_GetResidentAdMetaData(DL_CONTROL_MODULE *control_module);

/*********************************************************************/
/* Function: DLPERSIST_GetPersistedAssetInfo                         */
/*                                                                   */
/* Description: This method gets the Asset Info.                     */
/*                                                                   */
/* Parameters: _in_ USHORT zone_id                                   */
/*             -out_ DL_AD_ASSET_INFO* asset_info                    */
/*********************************************************************/
DL_STATUS DLPERSIST_GetPersistedAssetInfo(_in_ USHORT zone_id, _out_ DL_AD_ASSET_INFO* asset_info);

/*********************************************************************/
/* Function:  DLPERSIST_DeleteInvalidAdAssets                        */
/*                                                                   */
/* Description:  This method delete invalid ad assets                */
/*                                                                   */
/* Parameters:  void                                                 */
/*                                                                   */
/*********************************************************************/
void DLPERSIST_DeleteInvalidAdAssets(void);

/*********************************************************************/
/* Function:  DLPERSIST_GetLockCount                                 */
/*                                                                   */
/* Description: This method get video asset locking reference count  */
/*                                                                   */
/* Parameters:  void                                                 */
/*                                                                   */
/*********************************************************************/
ULONG DLPERSIST_GetLockCount(void);

/*********************************************************************/
/* Function:  DLPERSIST_SetLockCount                                 */
/*                                                                   */
/* Description:  This method set video asset locking reference count */
/*                                                                   */
/* Parameters:  BOOLEAN is_locked                                    */
/*                                                                   */
/*********************************************************************/
void DLPERSIST_SetLockCount(BOOLEAN is_locked);
#endif

