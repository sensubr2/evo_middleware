/*****************************************************************************
*  Copyright (c) 2003  : NDS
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
*  Author              : Jithendra 
*  Creation Date       :
*
*  Description         : Internal Interface exposed by PCDB
*
******************************************************************************/
#ifndef _PCDB_DB_H_
#define _PCDB_DB_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifndef NULL
#define NULL ((void *)0)
#endif

#define PCDB_DB_TEMP_STMT_LEN     (128)
#define PCDB_DB_GET_PROP_STMT_LEN (128)

/* PCDB Database Management */
typedef struct _pcdb_database_mgmt
{
	XULONG*		  dbHandle;
		/* Prepared Statements */
	XULONG*	 		insertStmt;
#ifdef   XTVSER_FEATURE_SIDELOADING_SUPPORT
    /*statement used for inserting/deleting entries into/from transcode table*/    
    XULONG*         insertTransStmt;
    XULONG*         deleteUsingTransProgIdStmt;
#endif
#ifdef  XTVSER_FEATURE_XTAG
    /*statement used for inserting / deleting entries from tag table*/
    XULONG*         insertTagStmt;
    XULONG*         deleteTagStmt;
#endif
	XULONG*	 		deleteUsingProgIdStmt;
}PCDB_DATABASE_MGMT;

typedef enum _PCDB_SCHEMA_FILED_TYPE {
    PCDB_SCHEMA_FILED_TYPE_INVALID,
    PCDB_SCHEMA_FILED_TYPE_NUMBER,
    PCDB_SCHEMA_FILED_TYPE_STRING,
    PCDB_SCHEMA_FILED_TYPE_DATA,
    PCDB_SCHEMA_FILED_TYPE_LAST
}PCDB_SCHEMA_FILED_TYPE;

typedef struct _PCDB_FETCH_PROP_DATA    {
    PCDB_SCHEMA_FILED_TYPE field_type;
    union {
        XULONG int_val;
        XUCHAR* p_string;
        XDATA  p_data;
    }data;
}PCDB_FETCH_PROP_DATA;


typedef enum _PCDB_DB_TYPE	{
	PCDB_DB_TYPE_UNDEF			= 0,
	PCDB_DB_TYPE_CATALOG		= 1,
	PCDB_DB_TYPE_UPDATE			= 2
}PCDB_DB_TYPE;

typedef struct _PCDB_DB_HANDLE_STRUCT	{
	PCDB_DB_TYPE db_Type;
	XULONG		 unique_t_id;	
	XULONG       *db_Hndl;
}PCDB_DB_HANDLE_STRUCT;

#ifdef XTV_FEATURE_UNICODE_SEARCH_SUPPORT
typedef struct tagCompareInfo
{
    XUCHAR matchAll;
    XUCHAR matchOne;
    XUCHAR matchSet;
    XUCHAR noCase;
}PCDB_COMPARE_INFO;
typedef struct tagCompareStringInfo
{
    const XUCHAR *Pattern;
    const XUCHAR *String;
}PCDB_COMPARE_STRING_INFO;
#endif /* XTV_FEATURE_UNICODE_SEARCH_SUPPORT */

/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern PCDB_DATABASE_MGMT	PCDBDb;
extern PCDB_DATABASE_MGMT   PCDBUpdateDb;
extern PCDB_SEM_HNDL		dbSemaphoreHandle;
extern XUCHAR               bIs_PCDB_DB_Ready;
extern XLONG               g_num_pcdb_entries;
/*===========================================================================*/

typedef int (*PCDB_CallBackFunction) (void*, int, char**, char**);

/*===========================================================================*/
/* SQLITE Wrapper Functions */
/*===========================================================================*/

PUBFUNC XSTATUS PCDB_InitDBHandle_List(void);
/*===========================================================================*/
/*===========================================================================*/

PUBFUNC XSTATUS PCDB_GetDBHandle(_in_ PCDB_DB_TYPE db_Type,
                                 _out_ XULONG**     dbHandle);
/*===========================================================================*/
PUBFUNC XSTATUS PCDB_ClearDBHandle(void);

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_OpenDB(_in_ const XCHAR*    dbName,
                                _out_ XULONG**     dbHandle);

/*===========================================================================*/

/*===========================================================================*/


PUBFUNC XSTATUS PCDB_OpenUpdateDB(_in_ const XCHAR*    dbName,
                                _out_ XULONG**     dbHandle);

/*===========================================================================*/


PUBFUNC XSTATUS PCDB_CloseDB(_in_ XULONG*   dbHandle);

/*===========================================================================*/
/*===========================================================================*/


PUBFUNC XSTATUS PCDB_CloseUpdateDB(_in_ XULONG*   dbHandle);

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_QueryDB(_in_ XULONG*               dbHandle,
                             _in_ const XCHAR*           queryString,
                             _in_ PCDB_CallBackFunction  callback,
                             _in_ void*                  pArg,
                             _out_ XCHAR**                pErrMsg);


/*===========================================================================*/
/*===========================================================================*/

PUBFUNC XSTATUS PCDB_QueryUpdateDB(_in_ XULONG*               dbHandle,
                             _in_ const XCHAR*           queryString,
                             _in_ PCDB_CallBackFunction  callback,
                             _in_ void*                  pArg,
                             _out_ XCHAR**                pErrMsg);


/*===========================================================================*/

PUBFUNC XSTATUS PCDB_PrepareDBStmt(_in_ XULONG*      dbHandle,
                                   _in_ XCHAR*          queryString,
                                   _in_ XUSHORT		    stringLength,
                                   _out_ XULONG **      dbStmt,
                                   _in_ const XCHAR**   endOfString);


/*===========================================================================*/
/*===========================================================================*/

PUBFUNC XSTATUS PCDB_PrepareUpdateDBStmt(_in_ XULONG*      dbHandle,
                                   _in_ XCHAR*          queryString,
                                   _in_ XUSHORT		    stringLength,
                                   _out_ XULONG **      dbStmt,
                                   _in_ const XCHAR**   endOfString);


/*===========================================================================*/

PUBFUNC XSTATUS PCDB_DB_Finalize(XULONG* stmnt);

/*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_UpdateDB_Finalize(XULONG* stmnt);

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_BindIntToDBStmt(_in_ XULONG*   	 dbStmt,
                                         _in_ XUSHORT    feildIndex,
                                         _in_ XULONG     value);


/*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_BindIntToUpdateDBStmt(_in_ XULONG*   	 dbStmt,
                                         _in_ XUSHORT    feildIndex,
                                         _in_ XULONG     value);


/*===========================================================================*/
PUBFUNC XSTATUS PCDB_BindBlobToDBStmt(_in_ XULONG*   	 dbStmt,
                                         _in_ XUSHORT    fieldIndex,
                                         _in_ XCHAR      *blobData,     
                                         _in_ XULONG     length);

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_BindStrToDBStmt(_in_ XULONG*   	 dbStmt,
                                         _in_ XUSHORT    fieldIndex,
                                         _in_ XCHAR*     string,
                                         _in_ XULONG     stringLength);

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_StepDBStmt(_in_ XULONG*   dbStmt);



/*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_StepUpdateDBStmt(_in_ XULONG*   dbStmt);



/*===========================================================================*/

PUBFUNC XSTATUS PCDB_ResetDBStmt(_in_ XULONG*   dbStmt);

/*===========================================================================*/
/*===========================================================================*/

PUBFUNC XSTATUS PCDB_ResetUpdateDBStmt(_in_ XULONG*   dbStmt);

/*===========================================================================*/

#ifdef PCDB_DEBUG_ENABLE
PUBFUNC XUCHAR* PCDB_DbErrMsg(XULONG* dbHandle);
#endif

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_ReadColumnInt(XULONG* prprdStmnt,
								   PCDB_CTLG_TABLE_FIELDS catField ,
								   XULONG* ptrInt);

/*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_ReadColumnUpdateInt(XULONG* prprdStmnt,
								   PCDB_CTLG_UPDATE_TABLE_FIELDS catField ,
								   XULONG* ptrInt);

/*===========================================================================*/


PUBFUNC XSTATUS PCDB_ReadColumnBlob(XULONG* prprdStmnt,
                                   PCDB_CTLG_TABLE_FIELDS catField,
                                   XUCHAR** ptrBlob);


/*===========================================================================*/

PUBFUNC XSTATUS PCDB_ReadColumnString(XULONG* prprdStmnt,
												PCDB_CTLG_TABLE_FIELDS catField,XUCHAR **ptrString);

/*===========================================================================*/

PUBFUNC XUCHAR* PCDB_Get_Schema_field(PCDB_CTLG_TABLE_FIELDS pcdb_schema_index);

/*===========================================================================*/
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
PUBFUNC XCHAR* PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_FIELDS pcdb_schema_index);
#endif

/*===========================================================================*/

PUBFUNC XUCHAR* PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_FIELDS pcdb_schema_index);

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_GetDB_Field(_in_ XPROGRAM_ID  programId,
                                 _in_ PCDB_PROP prop_id,
                                 _in_out_ PCDB_FETCH_PROP_DATA *fetch_data);
/*===========================================================================*/

PUBFUNC XSTATUS PCDB_RemoveAllEntries(_in_ XULONG* dbHandle);
/*===========================================================================*/
PUBFUNC XSTATUS PCDB_GetNumPcdbEntries(_in_ XULONG* dbHandle,
                                       _out_ XULONG *pVal);
/*===========================================================================*/

#endif /*_PCDB_DB_H_*/

