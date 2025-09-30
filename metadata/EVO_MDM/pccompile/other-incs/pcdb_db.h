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

#define PCDB_DB_TEMP_STMT_LEN     (64)
#define PCDB_DB_GET_PROP_STMT_LEN (128)

/* PCDB Database Management */
typedef struct _pcdb_database_mgmt
{
	XULONG*		  dbHandle;
	XLONG		  dbState;
	
		/* Prepared Statements */
	XULONG*	 		insertStmt;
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

/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern PCDB_DATABASE_MGMT	PCDBDb;
extern PCDB_SEM_HNDL		dbSemaphoreHandle;
extern XUCHAR               bIsDbReady;
extern XUCHAR*              schema_table_name;
extern XLONG               g_num_pcdb_entries;
/*===========================================================================*/

typedef int (*PCDB_CallBackFunction) (void*, int, char**, char**);

/*===========================================================================*/
/* SQLITE Wrapper Functions */
/*===========================================================================*/


PUBFUNC XSTATUS PCDB_OpenDB(_in_ const XCHAR*    dbName,
                                _out_ XULONG**     dbHandle);

/*===========================================================================*/


PUBFUNC XSTATUS PCDB_CloseDB(_in_ XULONG*   dbHandle);

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_QueryDB(_in_ XULONG*               dbHandle,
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

PUBFUNC XSTATUS PCDB_DB_Finalize(XULONG* stmnt);

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_BindIntToDBStmt(_in_ XULONG*   	 dbStmt,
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
                                         _in_ XUSHORT    stringLength);

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_StepDBStmt(_in_ XULONG*   dbStmt);



/*===========================================================================*/

PUBFUNC XSTATUS PCDB_ResetDBStmt(_in_ XULONG*   dbStmt);

/*===========================================================================*/

#ifdef PCDB_DEBUG_ENABLE
PUBFUNC XUCHAR* PCDB_DbEngineErrMsg(void);
#endif

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_ReadColumnInt(XULONG* prprdStmnt,
								   PCDB_CTLG_TABLE_FIELDS catField ,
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

