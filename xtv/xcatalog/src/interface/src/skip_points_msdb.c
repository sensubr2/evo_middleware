/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Catalog Skip Points module
							Implementation of catalog skip points functions.

  ===========================================================================
  VSS file:    $Workfile: skip_points.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 16/09/07 12:14 $    $Modtime: 16/09/07 12:14 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "catalog_common.h"
#include "xutils.h"

#include "stdint.h"
#include "system_common.h"
#include "dbengine_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)
#define MAX_SKIP_POINTS (48)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS XCATALOG_SqliteSkipPointGetArray(XPROGHANDLE prog_handle,
												 XULONG *skip);
PRVFUNC XSTATUS XCATALOG_SqliteSkipPointSetArray(XPROGHANDLE prog_handle,
												 XULONG *skip);
PRVFUNC XSTATUS XCATALOG_SqliteSkipPointGetNum(XPROGHANDLE prog_handle,
											   XULONG *num);
PRVFUNC XSTATUS XCATALOG_SqliteSkipPointGet(XPROGHANDLE prog_handle,
										    XULONG item_index,
                              			    XDURATION *duration);

PRVFUNC XSTATUS XCATALOG_SqliteSkipPointGetPrevious(XPROGHANDLE prog_handle _in_ ,
                                  					XDURATION current _in_ ,
                                  					XDURATION *offset _out_ ,
                                  					XLONG *point_index _out_ );

PRVFUNC XSTATUS XCATALOG_SqliteSkipPointGetNext(XPROGHANDLE prog_handle _in_ ,
                                  				XDURATION current _in_ ,
                                  				XDURATION *offset _out_ ,
                                  				XLONG *point_index _out_ );

PRVFUNC XSTATUS XCATALOG_SqliteAddSkipPoint(XPROGHANDLE prog_handle,
											XDURATION current);

PRVFUNC XSTATUS XCATALOG_SqliteRemoveSkipPoint(XPROGHANDLE prog_handle,
											   XULONG item_index);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointGetNum(XCATHANDLE cat_handle,
                                 XPROGHANDLE prog_handle,
                                 XULONG *num)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointGetNum)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XULONG sqliteNum = 0;

	XDEBUG_EAPIENTER_2(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d)", cat_handle, prog_handle);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = XINFO_Skip_Point_Num(cat_handle, prog_handle, (XLONG *)num);

        XCATALOG_SqliteSkipPointGetNum(prog_handle,&sqliteNum);

        XDEBUG_HIGH_REPORT_3(0u,"%x,%d num%d\n", cat_handle, prog_handle, *num);

    }

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XULONG*:%d)", stat, *num);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointGet(XCATHANDLE cat_handle,
                              XPROGHANDLE prog_handle,
                              XULONG item_index,
                              XDURATION *duration)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointGet)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XDURATION sqliteDuration = 0;

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, XULONG:%d)", cat_handle, prog_handle, item_index);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = XINFO_Skip_Point_Get(cat_handle, prog_handle, item_index, duration);
        XDEBUG_HIGH_REPORT_4(0u,"%x,%d index:%d,duration:%d\n", cat_handle,
			prog_handle, item_index, *duration);

		XCATALOG_SqliteSkipPointGet(prog_handle,item_index,&sqliteDuration);

    }

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XDURATION*:%d)", stat, *duration);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointRemove(XCATHANDLE cat_handle,
                                 XPROGHANDLE prog_handle,
                                 XULONG item_index)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointRemove)

#ifdef PSC_DEBUG_ON
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL; /*FOR QC*/
#endif
    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, XULONG:%d)", cat_handle, prog_handle, item_index);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = XINFO_Skip_Point_Remove(cat_handle, prog_handle, item_index);
        XDEBUG_HIGH_REPORT_3(0u,":%x,%d index:%d\n", cat_handle, prog_handle, item_index);

        XCATALOG_SqliteRemoveSkipPoint(prog_handle,item_index);
    }

/*CQ464031*/
#ifdef PSC_DEBUG_ON
    if (stat == X_OK)     /*FOR QC*/
        XCATALOG_GetProgramId (cat_handle,
			prog_handle, &prog_id);
#endif

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    XDEBUG_HIGH_REPORT_2(0u,"QC:Skip Point removed from event:chandle:%x,pid:%xstatus:0x%x\n",
		cat_handle, stat);

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointAdd (XCATHANDLE cat_handle _in_ ,
                               XPROGHANDLE prog_handle _in_ ,
                               XDURATION current)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointAdd)

#ifdef PSC_DEBUG_ON
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL; /*FOR QC*/
#endif
    XSTATUS stat = X_OK; /*function status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, XDURATION:%d)", cat_handle, prog_handle, current);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = XINFO_Skip_Point_Add (cat_handle, prog_handle, current);
        XDEBUG_HIGH_REPORT_3(0u,"%x,%d duration:%d\n", cat_handle, prog_handle, current);
        XCATALOG_SqliteAddSkipPoint(prog_handle,current);
    }

/*CQ464031*/
#ifdef PSC_DEBUG_ON
    /*FOR QC*/
    if (stat == X_OK)
        stat = XCATALOG_GetProgramId (cat_handle,
			prog_handle, &prog_id);
#endif

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    XDEBUG_HIGH_REPORT_2(0u,"QC:Skip Point added to event:chandle:%x,pid:%xstatus:0x%x",
		cat_handle, stat);

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointGetNext(XCATHANDLE cat_handle _in_ ,
                                  XPROGHANDLE prog_handle _in_ ,
                                  XDURATION current _in_ ,
                                  XDURATION *offset _out_ ,
                                  XLONG *point_index _out_ )
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointGetNext)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XDURATION sqliteOffset = 0;
	XLONG sqlite_point_index = 0;

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, XDURATION:%d)", cat_handle, prog_handle, current);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = XINFO_Skip_Point_Get_Next (cat_handle, prog_handle, current,
			(XULONG *)offset, point_index);
        XDEBUG_HIGH_REPORT_4(0u,"%x,%d current:%d,next:%d\n",
			cat_handle, prog_handle, current, *offset);

		XCATALOG_SqliteSkipPointGetNext(prog_handle,current,&sqliteOffset,&sqlite_point_index);

    }

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_EAPIEXIT_3(0u, "(XSTATUS:%d, XDURATION*:%d, XLONG*:%d)", stat, *offset, *point_index);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointGetPrevious(XCATHANDLE cat_handle _in_ ,
                                     XPROGHANDLE prog_handle _in_ ,
                                     XDURATION current,
                                     XDURATION *offset _out_,
                                     XLONG *point_index _out_ )
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointGetPrevious)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XDURATION sqliteOffset = 0;
	XLONG sqlite_point_index = 0;

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, XDURATION:%d)", cat_handle, prog_handle, current);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = XINFO_Skip_Point_Get_Previous (cat_handle, prog_handle,
			current, (XULONG *)offset, point_index);
        XDEBUG_HIGH_REPORT_4(0u,"%x,%d current:%d,prev:%d\n", cat_handle,
			prog_handle, current, *offset);

		XCATALOG_SqliteSkipPointGetPrevious(prog_handle,current,&sqliteOffset,&sqlite_point_index);

    }

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_EAPIEXIT_3(0u, "(XSTATUS:%d, XDURATION*:%d, XLONG*:%d)", stat, *offset, *point_index);

    return CATALOG_DEBUG_RETURN (stat);
}

//TODO remove the #if 1

#if 1
/*===========================================================================*/
PRVFUNC XSTATUS XCATALOG_SqliteSkipPointGetArray(XPROGHANDLE prog_handle,XULONG *skip)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointGetPrevious)
	SYSTEM_STATUS status = 0;
	XCHAR tblName[MAX_SQLITE_TBL_NAME_LEN] = "INFO_PB";
	XCHAR propName[MAX_SQLITE_PROP_NAME_LEN] = "SKIP_PNTS";
	XCHAR prgString[8] = "\0";
	int *sqlite_handle;
	XCHAR selectString[MAX_SQLITE_QUERY_LEN] = "SELECT ";
	DBENGINE_API_Stmt *pStmt = NULL;


	if( NULL == skip )
	{
		return X_ERROR;
	}

	if( X_OK != CATALOG_GetSqliteHandle(&sqlite_handle))
	{
		XDEBUG_ERROR_0(0u, "Failed in CATALOG_GetSqliteHandle");
		return X_ERROR;
	}

	sprintf((char *)prgString,"%d",(int)prog_handle);
	strcat((char *)selectString,(char *)propName);
	strcat((char *)selectString," FROM ");
	strcat((char *)selectString,(char *)tblName);
	strcat((char *)selectString," WHERE PRG_ID = ");
	strcat((char *)selectString,(char *)prgString);

#ifdef PRINT_QUERIES
	XDEBUG_LOW_REPORT_1(0u, "Final constructed select string is %s", selectString);
#endif

	status = DBENGINE_API_Prepare((DBENGINE_API_DbContext*)sqlite_handle,(char *)selectString,(strlen((char *)selectString)+1),&pStmt,(void*) 0);

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "****Failed in DBENGINE_API_Prepare,status=0x%x\n",status);
		return X_ERROR;
	}

	status = DBENGINE_API_Step(pStmt);

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "****DBENGINE_API_Step,status=0x%x\n",status);
	}

	status = DBENGINE_API_ColumnBlob(pStmt,0,(DBENGINE_API_Blob *)&skip);

	if(( DBENGINE_API_STATUS_OK != status )&&( 0x36c00064 == status))
	{
		XDEBUG_HIGH_REPORT_1(0u, "****DBENGINE_API_Step,status=0x%x\n",status);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "****DBENGINE_API_Step failed in XCATALOG_SqliteSkipPointGetNum,status=0x%x",status);
	}

	status = DBENGINE_API_Finalize(pStmt);

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "****Failed in DBENGINE_API_Reset,status=0x%x",status);
		return X_ERROR;
	}
	return X_OK;
}
/*===========================================================================*/
PRVFUNC XSTATUS XCATALOG_SqliteSkipPointSetArray(XPROGHANDLE prog_handle,
												 XULONG *skip)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SqliteSkipPointSetArray)
	XCHAR tblName[MAX_SQLITE_TBL_NAME_LEN] = "INFO_PB";
	XCHAR propName[MAX_SQLITE_PROP_NAME_LEN] = "SKIP_PNTS";
	XCHAR updateString[MAX_SQLITE_QUERY_LEN] = "UPDATE ";
	XCHAR prgString[8] = "\0";
	int *sqlite_handle;
	DBENGINE_API_Stmt *pStmt = NULL;
	SYSTEM_STATUS status = 0;

	if( NULL == skip )
	{
		XDEBUG_ERROR_0(0u, "****Failed in XCATALOG_SqliteSkipPointSetArray input param check");
		return X_ERROR;
	}

	if( X_OK != CATALOG_GetSqliteHandle(&sqlite_handle))
	{
		XDEBUG_ERROR_0(0u, "****Failed in XCATALOG_SqliteSkipPointSetArray");
		return X_ERROR;
	}

	sprintf((char *)prgString,"%d",(int)prog_handle);
	strcat((char *)updateString,(char *)tblName);
	strcat((char *)updateString," SET ");
	strcat((char *)updateString,(char *)propName);
	strcat((char *)updateString," = ");
	strcat((char *)updateString,":A");
	strcat((char *)updateString," WHERE PRG_ID = ");
	strcat((char *)updateString,(char *)prgString);

#ifdef PRINT_QUERIES
	XDEBUG_LOW_REPORT_1(0u, "Final constructed update string is %s", updateString);
#endif
	status = DBENGINE_API_Prepare((DBENGINE_API_DbContext*)sqlite_handle,(char *)updateString,(-1),&pStmt,(void*) 0);

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "****Failed in DBENGINE_API_Prepare,status=0x%x",status);
		return X_ERROR;
	}

	status = DBENGINE_API_BindBlob(pStmt,1,(char *)skip,(MAX_SKIP_POINTS *sizeof(XULONG)));

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "****Failed in DBENGINE_API_BindBlob,status=0x%x",status);
		return X_ERROR;
	}

	status = DBENGINE_API_Step(pStmt);

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_WARNING_1(0u, "****DBENGINE_API_Step,status=0x%x\n",status);
	}

	status = DBENGINE_API_Finalize(pStmt);

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "****Failed in DBENGINE_API_Reset,status=0x%x\n",status);
		return X_ERROR;
	}

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS XCATALOG_SqliteSkipPointGetNum(XPROGHANDLE prog_handle,
											   XULONG *num)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SqliteSkipPointGetNum)
	int counter = 0;
	XULONG  skip[MAX_SKIP_POINTS];

    if( NULL == num )
    {
		return X_ERROR;
	}

	memset(skip,0x0,MAX_SKIP_POINTS *sizeof(XLONG));

	if( X_OK != XCATALOG_SqliteSkipPointGetArray(prog_handle,skip))
	{
		XDEBUG_ERROR_0(0u, "***failed in XCATALOG_SqliteSkipPointGetArray");
		return X_ERROR;
	}

	for( counter = 0; counter < MAX_SKIP_POINTS; counter++)
	{
		if(skip[counter] == 0 )
		{
			break;
		}
	}

	*num = counter;
//	printf("\nFrom XCATALOG_SqliteSkipPointGetNum, the value passed is %d\n",counter);
	return X_OK;
}
/*===========================================================================*/
PRVFUNC XSTATUS XCATALOG_SqliteSkipPointGet(XPROGHANDLE prog_handle,
										    XULONG item_index,
                              			    XDURATION *duration)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SqliteSkipPointGet)
	XULONG  skip[MAX_SKIP_POINTS];

	if( NULL == duration )
	{
		return X_ERROR;
	}

	memset(skip,0x0,MAX_SKIP_POINTS *sizeof(XLONG));

	if( X_OK != XCATALOG_SqliteSkipPointGetArray(prog_handle,skip))
	{
		XDEBUG_ERROR_0(0u, "***failed in XCATALOG_SqliteSkipPointGetArray");
		return X_ERROR;
	}

	*duration = skip[item_index];
	return X_OK;
}
/*===========================================================================*/
PRVFUNC XSTATUS XCATALOG_SqliteSkipPointGetNext(XPROGHANDLE prog_handle _in_ ,
                                  				XDURATION current _in_ ,
                                  				XDURATION *offset _out_ ,
                                  				XLONG *point_index _out_ )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SqliteSkipPointGetNext)
	XULONG  skip[MAX_SKIP_POINTS];
	int counter = 0, bFound = 0;;

	if(( NULL == offset )||( NULL == point_index ))
	{
		return X_ERROR;
	}

	memset(skip,0x0,MAX_SKIP_POINTS *sizeof(XLONG));

	if( X_OK != XCATALOG_SqliteSkipPointGetArray(prog_handle,skip))
	{
		XDEBUG_ERROR_0(0u, "***failed in XCATALOG_SqliteSkipPointGetArray");
		return X_ERROR;
	}

	for( counter = 0; counter < MAX_SKIP_POINTS; counter++)
	{
		if( skip[counter] > current )
		{
			bFound = 1;
			break;
		}
	}

	if( 1 == bFound )
	{
		*offset = skip[counter];
		*point_index = counter;
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Couldn't find requested skip points in array");
		return X_ERROR;
	}
	return X_OK;
}
/*===========================================================================*/
PRVFUNC XSTATUS XCATALOG_SqliteSkipPointGetPrevious(XPROGHANDLE prog_handle _in_ ,
                                  					XDURATION current _in_ ,
                                  					XDURATION *offset _out_ ,
                                  					XLONG *point_index _out_ )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SqliteSkipPointGetPrevious)
	XULONG  skip[MAX_SKIP_POINTS];
	int counter = 0, bFound = 0;

	if(( NULL == offset )||( NULL == point_index ))
	{
		return X_ERROR;
	}

	memset(skip,0x0,MAX_SKIP_POINTS *sizeof(XLONG));

	if( X_OK != XCATALOG_SqliteSkipPointGetArray(prog_handle,skip))
	{
		XDEBUG_ERROR_0(0u, "***failed in XCATALOG_SqliteSkipPointGetArray");
		return X_ERROR;
	}

	for( counter = (MAX_SKIP_POINTS - 1); counter >= 0; counter++)
	{
		if(skip[counter] < current )
		{
			bFound = 1;
			break;
		}
	}

	if( 1 == bFound )
	{
		*offset = skip[counter];
		*point_index = counter;
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Couldn't find requested skip points in array");
		return X_ERROR;
	}
	return X_OK;
}
/*===========================================================================*/
PRVFUNC XSTATUS XCATALOG_SqliteAddSkipPoint(XPROGHANDLE prog_handle,
											XDURATION current)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SqliteAddSkipPoint)
	XULONG  skip[MAX_SKIP_POINTS];
	int counter = 0,bFound = 0;
	int insertPos = 0;

	memset(skip,0x0,MAX_SKIP_POINTS *sizeof(XLONG));

	if( X_OK != XCATALOG_SqliteSkipPointGetArray(prog_handle,skip))
	{
		XDEBUG_ERROR_0(0u, "**In XCATALOG_SqliteSkipPointGetArray,failed");
		return X_ERROR;
	}

	for( counter = 0; counter < MAX_SKIP_POINTS; counter++)
	{
		if( skip[counter] > current )
		{
			bFound = 1;
			break;
		}
	}

	if( 1 == bFound )
	{
		insertPos = counter;
		for( counter = ( MAX_SKIP_POINTS - 1); counter > MAX_SKIP_POINTS; counter++)
		{
			skip[counter] = skip[counter - 1];
		}
		skip[insertPos] = current;
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Failed");
	}

	if( X_OK != XCATALOG_SqliteSkipPointSetArray(prog_handle,skip))
	{
		XDEBUG_ERROR_0(0u, "Couldn't set skip points in array");
		return X_ERROR;
	}
	return X_OK;
}
/*===========================================================================*/
PRVFUNC XSTATUS XCATALOG_SqliteRemoveSkipPoint(XPROGHANDLE prog_handle,
											   XULONG item_index)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SqliteSkipPointGetPrevious)
	XULONG  skip[MAX_SKIP_POINTS];
	int counter = 0;

	if( item_index >= MAX_SKIP_POINTS )
	{
		return X_ERROR;
	}

	memset(skip,0x0,MAX_SKIP_POINTS *sizeof(XLONG));

	if( X_OK != XCATALOG_SqliteSkipPointGetArray(prog_handle,skip))
	{
		XDEBUG_ERROR_0(0u, "***XCATALOG_SqliteSkipPointGetArray failed");
		return X_ERROR;
	}
	for( counter = (item_index + 1); counter < MAX_SKIP_POINTS;counter++)
	{
		skip[counter - 1] = skip[counter];
	}

	if( X_OK != XCATALOG_SqliteSkipPointSetArray(prog_handle,skip))
	{
		XDEBUG_ERROR_0(0u, "Couldn't set skip points in array");
		return X_ERROR;
	}
	return X_OK;
}
#endif
/* EOF */

