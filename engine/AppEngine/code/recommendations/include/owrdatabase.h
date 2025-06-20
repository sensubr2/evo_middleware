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
*  Project Name            :  AppEngine                                       *
*  Task/Module Name        : one way Recommendation                           *
*  File Name               :  owrdatabase.h                                   *
*  Author                  :  Smitha B S                                      *
*  Originated              :                                                  *
*                                                                             *
*  Description             :      Database Interfaces for swimlane            *
*                          :                                                  *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)               *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:        $$Date:                                *
*                                                                             *
******************************************************************************/
#ifndef _OWR_DATABASE_H_
#define _OWR_DATABASE_H_


#define OWR_INVALID_ASSET_ID         (0x0)
#define MAX_OWR_DATABASE                2


#ifndef OWR_MAX_SWIMLANE
#define OWR_MAX_SWIMLANE 6
#endif

typedef enum _OWR_DATABASE_TYPE
{
    OWR_DATABASE_TYPE_INVALID        = -1,
    OWR_DATABASE_TYPE_RESIDENT       = 0,
    OWR_DATABASE_TYPE_NETWORK        = 1,
    OWR_DATABASE_MAX
}OWR_DB_TYPE;

/*----------------------- Swimlane item DB--------------------------*/

typedef struct _OWR_SWIMLANE_ITEM_LIST_NODE
{
    OWR_SWIMLANE_ITEM  asset; /* Asset Data */
    struct _OWR_SWIMLANE_ITEM_LIST_NODE* next; /* Next item */
}OWR_SWIMLANE_ITEM_LIST_NODE;

/*----------------------- Swimlane DB --------------------------*/

typedef struct _OWR_SWIMLANE_LIST_NODE
{
    OWR_SWIMLANE swimlane; /* swimlane*/   
    struct _OWR_SWIMLANE_LIST_NODE* next; /* Next swimlane */
}OWR_SWIMLANE_LIST_NODE;


typedef struct _OWR_DATABASE
{
    OWR_SWIMLANE_LIST_NODE   *swimlane_database_head;
    OWR_SWIMLANE_ITEM_LIST_NODE      *swimlane_item_database_head;
}OWR_DATABASE;

/*!
 *  \brief  This structure holds the information about
            total posters to be downloaded and actual downloaded.
            This is required for calculting download precent
 */
typedef struct _OWR_POSTERS_DOWNLOAD_PROGRESS_INFO
{
    USHORT        total_posters_requested;
    USHORT        posters_downloaded;
} OWR_POSTERS_DOWNLOAD_PROGRESS_INFO;


/**************************** SWIMLANE DATABASE *******************************/

/*********************************************************************/
/* Function: OWRDATABASE_CreateTempSWIMLANENode                       */
/*                                                                   */
/* Description:Create a Temprary Swimlane Node                       */
/*                                                                   */
/* Returns:    OWR_SWIMLANE_LIST_NODE*                                */
/*                                                                   */
/* Parameters: none                                                  */
/*********************************************************************/
OWR_SWIMLANE_LIST_NODE *OWRDATABASE_CreateTempSwimlaneNode(void);


/*********************************************************************/
/* Function: OWRDATABASE_DeleteSwimlaneNode                           */
/*                                                                   */
/* Description:Delete a Swimlane node                                */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: OWR_SWIMLANE_LIST_NODE** swimlane_node                 */
/*********************************************************************/
void OWRDATABASE_DeleteSwimlaneNode(OWR_SWIMLANE_LIST_NODE** swimlane_node);


/*********************************************************************/
/* Function: OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase            */
/*                                                                   */
/* Description:Adds Swimlane to Swimlane Database                    */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: OWR_SWIMLANE_LIST_NODE* swimlane_node                  */
/*********************************************************************/
void OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase(OWR_SWIMLANE_LIST_NODE* swimlane_node);


/*********************************************************************/
/* Function: OWRDATABASE_CreateTempSwimlaneItemNode                   */
/*                                                                   */
/* Description:Create a Temprorary item Node                        */
/*                                                                   */
/* Returns:    OWR_SWIMLANE_ITEM_LIST_NODE*                          */
/*                                                                   */
/* Parameters: none                                                  */
/*********************************************************************/
OWR_SWIMLANE_ITEM_LIST_NODE *OWRDATABASE_CreateTempSwimlaneItemNode(void);


/*********************************************************************/
/* Function: OWRDATABASE_DeleteSwimlaneItemNode                      */
/*                                                                   */
/* Description:Delete item Node                                     */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: OWR_SWIMLANE_ITEM_LIST_NODE** item_node BOOLEAN item_in_db              */
/*********************************************************************/
void OWRDATABASE_DeleteSwimlaneItemNode(OWR_SWIMLANE_ITEM_LIST_NODE** item_node,BOOLEAN item_in_db);


/*********************************************************************/
/* Function: OWRDATABASE_AddSwimlaneItemNodeToSwimlaneItemDatabase    */
/*                                                                   */
/* Description:Adds items to swimlane item Database                    */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: OWR_SWIMLANE_ITEM_LIST_NODE* swimlane node             */
/*********************************************************************/
void OWRDATABASE_AddSwimlaneItemNodeToSwimlaneItemDatabase(OWR_SWIMLANE_ITEM_LIST_NODE* item_node);


/*********************************************************************/
/* Function: OWRDATABASE_GetNumberOfSwimlanes                        */
/*                                                                   */
/* Description:Number of swimlane in swimlane Database               */
/*                                                                   */
/* Returns:    count                                                  */
/*                                                                   */
/* Parameters: none                                                  */
/*********************************************************************/
ULONG OWRDATABASE_GetNumberOfSwimlanes(void)  ;

/*********************************************************************/
/* Function: OWRDATABASE_CheckIfSwimlaneitemExists                        */
/*                                                                   */
/* Description:Check if given swimlane item present in swimlane item Database               */
/*                                                                   */
/* Returns:    TRUE or FALSE                                                  */
/*                                                                   */
/* Parameters: SERVICE_REF                                                  */
/*********************************************************************/
BOOLEAN  OWRDATABASE_CheckIfSwimlaneitemExists(SERVICE_REF *ser_ref) ;

/*********************************************************************/
/* Function: OWRDATABASE_MakeSwimlaneDatabaseInvalid                  */
/*                                                                   */
/* Description:Marks all nodes in swimlane datbase as invalid        */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: none                */
/*********************************************************************/
void OWRDATABASE_MakeSwimlaneDatabaseInvalid(void);

/*********************************************************************/
/* Function: OWRDATABASE_MakeSwimlaneItemDatabaseInvalid                  */
/*                                                                   */
/* Description:Marks all nodes in swimlane item datbase as invalid        */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: none                */
/*********************************************************************/
void OWRDATABASE_MakeSwimlaneItemDatabaseInvalid(void);

/*********************************************************************/
/* Function: OWRDATABASE_RemoveInvalidNodesFromSwimlaneDatabase       */
/*                                                                   */
/* Description:Removes all invalid swimlane from database           */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters:                                                                        */
/*********************************************************************/
void OWRDATABASE_RemoveInvalidNodesFromSwimlaneDatabase(void);


/*********************************************************************/
/* Function: OWRDATABASE_RemoveInvalidNodesFromSwimlaneItemDatabase       */
/*                                                                   */
/* Description:Removes all invalid swimlane item from database           */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters:                                                                           */
/*********************************************************************/
void OWRDATABASE_RemoveInvalidNodesFromSwimlaneItemDatabase(void);

/*********************************************************************/
/* Function: OWRDATABASE_RestrcitSwimlanesToMaxSwimlaneCount       */
/*                                                                   */
/* Description:Removes excess nodes from the database                 */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters:                                                                           */
/*********************************************************************/

void OWRDATABASE_RestrcitSwimlanesToMaxSwimlaneCount(void);

/*********************************************************************/
/* Function: OWRDATABASE_RemoveSwimlaneItemNodeFromSwimlaneItemDatabase       */
/*                                                                   */
/* Description:Remove swimlane item from database                         */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: OWR_SWIMLANE_ITEM_LIST_NODE** swimlane_item_node                 */
/*********************************************************************/
void OWRDATABASE_RemoveSwimlaneItemNodeFromSwimlaneItemDatabase(OWR_SWIMLANE_ITEM_LIST_NODE** swimlane_item_node);

/*********************************************************************/
/* Function: OWRDATABASE_SetActiveAdDataBaseType                     */
/*                                                                   */
/* Description:Set database type                                     */
/*                                                                   */
/* Returns:    none                                                 */
/*                                                                   */
/* Parameters: owr_db_type                                           */
/*********************************************************************/
void OWRDATABASE_SetActiveAdDataBaseType(OWR_DB_TYPE owr_db_type);

/*********************************************************************/
/* Function: OWRDATABASE_GetActiveAdDataBaseType                     */
/*                                                                   */
/* Description:Get Active database type                              */
/*                                                                   */
/* Returns:    none                                                  */
/*                                                                   */
/* Parameters: owr_db_type                                           */
/*********************************************************************/
OWR_DB_TYPE OWRDATABASE_GetActiveAdDataBaseType(void);

/*********************************************************************/
/* Function: OWRDATABASE_GetSwimlaneList                             */
/*                                                                   */
/* Description:Get swimlane list                                     */
/*                                                                   */
/* Returns:    OWR_SWIMLANE_LIST_NODE                                */
/*                                                                   */
/* Parameters: none                                                  */
/*********************************************************************/
OWR_SWIMLANE_LIST_NODE *OWRDATABASE_GetSwimlaneList(void);

/*********************************************************************/
/* Function: OWRDATABASE_GetSwimlane                                 */
/*                                                                   */
/* Description:Get  swimlane from swimlane database                  */
/*                                                                   */
/* Returns:    OWR_SWIMLANE                                          */
/*                                                                   */
/* Parameters: swimlane_id                                           */
/*********************************************************************/
OWR_SWIMLANE * OWRDATABASE_GetSwimlane(ULONG swimlane_id)  ;

/*********************************************************************/
/* Function: OWRDATABASE_MakeSwimlaneItemsInvalid                                 */
/*                                                                   */
/* Description:Make swimlane items invalidswimlane database           */
/*                                                                   */
/* Returns:    OWR_SWIMLANE                                          */
/*                                                                   */
/* Parameters: swimlane_id                                           */
/*********************************************************************/
void OWRDATABASE_MakeSwimlaneItemsInvalid(OWR_SWIMLANE_LIST_NODE* swimlane_node);

/*********************************************************************/
/* Function: OWRDATABASE_CreateOWRRCItemsCache                       */
/*                                                                   */
/* Description:Creates a cached list of OWR RC items                 */
/*                                                                   */
/* Returns:    void                                                  */
/*                                                                   */
/* Parameters: OWR_UPDATE_TYPE                                       */
/*********************************************************************/
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
void OWRDATABASE_CreateOWRRCItemsCache(OWR_UPDATE_TYPE update_type);
#endif

#ifdef FEATURE_ENC
void OWRDATABASE_GetPostersDownloadProgressInfo(OWR_POSTERS_DOWNLOAD_PROGRESS_INFO *dwnld_progress_info);
#endif /*FEATURE_ENC*/

#endif /* _OWR_DATABASE_H_ */
