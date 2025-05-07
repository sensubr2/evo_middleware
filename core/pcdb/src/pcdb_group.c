/*****************************************************************************
*  Copyright (c) 2014  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       			 : PVR Compact Database
*  Task/Module Name    		 	 : PCDB
*  File Name           			 : pcdb_group.c
*  Author              			 : Josie K
*  Creation Date       			 : 21\05\2014
*
*  Description         			 :
*
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>


/* project include files */
#include "pcdb.h"
#include "pcdbif.h"
#include "pcdb_client.h"
#include "pcdb_utils.h"
#include "pcdb_db.h"
#include "pcdb_group.h"

/*****************************************************************************\
  \Variables and definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("pcdb_group.c", PCDB);
#ifdef    XTVSER_FEATURE_GROUP_PROP_IN_HDD

XCHAR* dropGrpTbl = (XCHAR*)"DROP TABLE G_Table;";

/*this one will act as the index of the newly inserted entry in the mapping table*/
XULONG PCDB_GroupTableIdx =0L; 
XCHAR* Group_Table = (XCHAR*)"G_Table";
/*****************************************************************************\
  \function prototypes
\*****************************************************************************/

PRVFUNC XULONG PCDB_Group_Prv_GetNextId(void);

/*****************************************************************************\
  \function definitions
\*****************************************************************************/

/*this should be called within a lock only */
PRVFUNC XULONG PCDB_Group_Prv_GetNextId(void)
{
    return ++PCDB_GroupTableIdx;
}

/*schema*/
/*call this where the pcdb main table is created*/
PUBFUNC XSTATUS PCDB_Group_table_create(_in_ XULONG* dbHandle)
{
	XDEBUG_DEFINE_FUNC(PCDB_Group_table_create)
	XCHAR  qry_Str[PCDB_DB_STMT_LEN] = {'\0'};
    XSTATUS pcdbStat = XSTATUS_OK;
    XSTATUS dbStat = XSTATUS_OK;
    XUSHORT byteCount = 0;
    
    byteCount = sprintf(qry_Str,"CREATE TABLE G_Table(%s INTEGER, %s TEXT, %s INTEGER);",
                        PCDB_GROUP_FIELD_ID, PCDB_GROUP_FIELD_STR,PCDB_GROUP_FIELD_TYPE);
    XERR_CHECK_RAISE((0 != byteCount), pcdbStat, XSTATUS_ERROR);
    
    dbStat = PCDB_QueryDB(dbHandle, (const XCHAR*)qry_Str, NULL, NULL, NULL);
    if(dbStat != XSTATUS_OK){
        pcdbStat = XSTATUS_ERROR;
    }

    XDEBUG_EXIT_POINT;
    if(XSTATUS_OK != pcdbStat)  {
        XDEBUG_LOW_REPORT_1(0u,"Returned %lu",pcdbStat);
    }
    return pcdbStat;
}

/*this API would be called when there is an ADDED notification
  or if there is an update to the "GROUP_NAME"/"GROUP_ID" property
  this is expected to be called from RetrieveProgInfo,
  based on the input from HandleXCatEvent()
  this would be called if "PCDB_Group_GetGroupId" returns 0 */
PUBFUNC XSTATUS PCDB_Group_InsertGroupId(_in_ XULONG* dbHandle,
                                         _in_ XCHAR* group_string,
                                         _in_ PCDB_GROUP_TYPE group_Type,
                                         _out_ XULONG* group_Id)
{
	XDEBUG_DEFINE_FUNC(PCDB_Group_InsertGroupId)
    XCHAR  qry_Str[PCDB_DB_STMT_LEN] = {'\0'};
    XULONG* lPrepStmt = NULL;    
    XSTATUS pcdbStat = XSTATUS_OK;
    XSTATUS dbStat = XSTATUS_OK;
    XSTATUS lockStatus = XSTATUS_ERROR;
    XUSHORT byteCount = 0;
    
    *group_Id = PCDB_Group_Prv_GetNextId();
    
    byteCount = sprintf(qry_Str,
        "INSERT OR REPLACE INTO G_Table(%s,%s,%s) VALUES(%d, :A ,%d);",
        PCDB_GROUP_FIELD_ID, PCDB_GROUP_FIELD_STR,PCDB_GROUP_FIELD_TYPE,
        *group_Id, group_Type);
    XERR_CHECK_RAISE((0 != byteCount), pcdbStat, XSTATUS_ERROR);

    lockStatus = PCDB_Lock(dbSemaphoreHandle);

    pcdbStat = PCDB_PrepareDBStmt(dbHandle, (XCHAR*)qry_Str, 
                                (1+ strlen((const char*)qry_Str)),
                                &lPrepStmt, (void*) 0);
    XERR_CHECK_RAISE((pcdbStat != X_ERROR), pcdbStat, XSTATUS_PARAM_ERROR);
    PCDB_BindStrToDBStmt(lPrepStmt, 1, group_string, strlen(group_string));
    dbStat = PCDB_StepDBStmt(lPrepStmt);
    dbStat = PCDB_ResetDBStmt(lPrepStmt);

    if(dbStat != XSTATUS_OK){
        pcdbStat = XSTATUS_ERROR;
    }
    XDEBUG_EXIT_POINT;
    if(NULL != lPrepStmt){
         PCDB_DB_Finalize(lPrepStmt);
    }
     if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }
    if(XSTATUS_OK != pcdbStat)  {
        XDEBUG_LOW_REPORT_1(0u,"Returned %lu",pcdbStat);
    }
    return pcdbStat;

}

/*this API would be called when there is an ADDED notification
  or if there is an update to the "GROUP_NAME"/"GROUP_ID" property
  this is expected to be called from RetrieveProgInfo,
  based on the input from HandleXCatEvent()*/
PUBFUNC XSTATUS PCDB_Group_GetGroupId(_in_ XULONG* dbHandle,
                                      _in_ XCHAR* group_string, 
                                      _out_ XULONG* group_Id)
{
	XDEBUG_DEFINE_FUNC(PCDB_Group_GetGroupId)
    XCHAR qry_Str[PCDB_DB_STMT_LEN] = {'\0'};
    XULONG* lPrepStmt = NULL;
    XSTATUS pcdbStat = XSTATUS_OK;
	XSTATUS dbStat = XSTATUS_OK;  
	XSTATUS lockStatus = XSTATUS_ERROR;
    
    XUSHORT byteCount = 0;

    /*no special characters are expected in this loop*/
    byteCount = sprintf(qry_Str,
        "select G_Id from G_Table WHERE (%s GLOB :A )", PCDB_GROUP_FIELD_STR ); 

    XERR_CHECK_RAISE((0 != byteCount), pcdbStat, XSTATUS_ERROR);

    lockStatus = PCDB_Lock(dbSemaphoreHandle);
    
    pcdbStat = PCDB_PrepareDBStmt(dbHandle, (XCHAR*)qry_Str, 
                                (1+ strlen((const char*)qry_Str)),
                        		&lPrepStmt, (void*) 0);
	XERR_CHECK_RAISE((pcdbStat != X_ERROR), pcdbStat, XSTATUS_PARAM_ERROR);
    PCDB_BindStrToDBStmt(lPrepStmt, 1, group_string, strlen(group_string));
    dbStat = PCDB_StepDBStmt(lPrepStmt);
    if(dbStat == XSTATUS_PCDB_DB_ROW_FETCHED)		
    {
        /*read index is hardcoded as 0, because there is only 1 field fetched*/
        dbStat = PCDB_ReadColumnInt(lPrepStmt, 0, group_Id);
    }
    else {
        pcdbStat = XSTATUS_ERROR;
    }
    XDEBUG_EXIT_POINT;
    if(NULL != lPrepStmt){
         PCDB_DB_Finalize(lPrepStmt);
    }
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }
    return pcdbStat;
}

PUBFUNC XSTATUS PCDB_Group_GetGroupType(_in_ XULONG* dbHandle,
                                      _in_ XCHAR* group_string, 
                                      _out_ PCDB_GROUP_TYPE* group_Type)
{
	XDEBUG_DEFINE_FUNC(PCDB_Group_GetGroupId)
    XCHAR  qry_Str[PCDB_DB_STMT_LEN] = {'\0'};
    XULONG* lPrepStmt = NULL;
    XSTATUS pcdbStat = XSTATUS_OK;
    XSTATUS dbStat = XSTATUS_OK;  
    XSTATUS lockStatus = XSTATUS_ERROR;

    XUSHORT byteCount = 0;

    /*no special characters are expected in this loop*/
    byteCount = sprintf(qry_Str,
        "select G_Id from G_Table WHERE (G_Str GLOB :A)");

    XERR_CHECK_RAISE((0 != byteCount), pcdbStat, XSTATUS_ERROR);
    lockStatus = PCDB_Lock(dbSemaphoreHandle);

    pcdbStat = PCDB_PrepareDBStmt(dbHandle, (XCHAR*)qry_Str, 
                                (1+ strlen((const char*)qry_Str)),
                        		&lPrepStmt, (void*) 0);
	XERR_CHECK_RAISE((pcdbStat != X_ERROR), pcdbStat, XSTATUS_PARAM_ERROR);
    PCDB_BindStrToDBStmt(lPrepStmt, 1, group_string, strlen(group_string));
    dbStat = PCDB_StepDBStmt(lPrepStmt);
    if(dbStat == XSTATUS_PCDB_DB_ROW_FETCHED)		
    {
        /*read index is hardcoded as 0, because there is only 1 field fetched*/
        dbStat = PCDB_ReadColumnInt(lPrepStmt, 0, group_Type);
    }
    else {
        pcdbStat = XSTATUS_ERROR;
    }
    XDEBUG_EXIT_POINT;
    if(NULL != lPrepStmt){
         PCDB_DB_Finalize(lPrepStmt);
    }
     if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }
    return pcdbStat;
}

/*allocate memory for the group_String, and pass*/
PUBFUNC XCHAR* PCDB_Group_GetGroupIDStr(_in_ XULONG* dbHandle,
                                       _in_ XULONG group_Id, 
                                      _out_ XCHAR* group_string)
{
	XDEBUG_DEFINE_FUNC(PCDB_Group_GetGroupIDStr)
    XCHAR  qry_Str[PCDB_DB_STMT_LEN] = {'\0'};
    XULONG* lPrepStmt = NULL;
    XSTATUS pcdbStat = XSTATUS_OK;
	XSTATUS dbStat = XSTATUS_OK;  
    XCHAR* retString = NULL;
    
    XUSHORT byteCount = 0;

    byteCount = sprintf(qry_Str,
        "select G_Str from G_Table WHERE (G_Id = %ld)",
        group_Id);

    XERR_CHECK_RAISE((0 != byteCount), pcdbStat, XSTATUS_ERROR);
    
    pcdbStat = PCDB_PrepareDBStmt(dbHandle, (XCHAR*)qry_Str, 
                                (1+ strlen((const char*)qry_Str)),
                        		&lPrepStmt, (void*) 0);
	XERR_CHECK_RAISE((pcdbStat != X_ERROR), pcdbStat, XSTATUS_PARAM_ERROR);

    dbStat = PCDB_StepDBStmt(lPrepStmt);
    if(dbStat == XSTATUS_PCDB_DB_ROW_FETCHED)		
    {
        /*read index is hardcoded as 0, because there is only 1 field fetched*/
        dbStat = PCDB_ReadColumnString(lPrepStmt, 0, &retString);
        strcpy((char*)group_string,(const char*)retString);
    }
    else {
        pcdbStat = XSTATUS_ERROR;
    }

    XDEBUG_EXIT_POINT;
    if(NULL != lPrepStmt){
         PCDB_DB_Finalize(lPrepStmt);
    }
    if(XSTATUS_OK != pcdbStat)  {
        XDEBUG_LOW_REPORT_1(0u,"Returned %lu",pcdbStat);
    }
    return pcdbStat;
}


/*this one is*/
#endif /*XTVSER_FEATURE_GROUP_PROP_IN_HDD*/
