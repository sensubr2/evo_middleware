/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: suppressions list
  ===========================================================================
  VSS file:    $Workfile: SUPPRESS.c $    $Revision: 24 $
  VSS last change:    $Author: Mfriedma $    $Date: 7/16/04 11:39a $    $Modtime: 7/16/04 11:36a $
  
\*****************************************************************************/

/*****************************************************************************\
SUPPRESSION LIST :
The suppression stores ucrids which were used in the system 
and we want to avoid re-booking them
NOTES:
---Expiration:The suppression list needs to delete expires ucrids once in a while.
I think there is no need to add a special timer for this, 
and we can simply use on of the timers which already exist in system.
Currentlly using cridmg timer
---Init: suppression list needs to be initilized- to delete expired, 
and if we do want a seperate timer for it.
Currentlly initlized by seq run task
---

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "xtvser_common.h"
#include "xtvtypes.h"
#include "xporting.h"
#include "tdate.h"
#include "xt_t048.h"
#include "xtv1_037.h"
#include "xdb.h"

#ifdef	TYPE_TO_STRING_ON
#include "type2str.h"
#endif /*#ifdef	TYPE_TO_STRING_ON*/

#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
#include "mil_xtv_xpush_milestones.h"
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
/* project include files */
#include "suppress.h"
#include "suppress_p.h"


#ifdef XTVSER_CONFIG_SUPPRESS_ON

/*as long as it part of xpush*/
/*#include "xpush_common.h"*/

/*needed for DB clients,can be removed when db doesn't need to find view by task*/
/*#include "xpushseq.h"*/


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XPSH)

/*---------------------------------------------------------------------------*/
/* TODO: The following definition shall be removed once these utility function move
* from PSC, where they are today, to XUTILS (as in SKY projects) */
#ifndef TYPE_TO_STRING_ON
#define TYPE2STR_Xtime      PSCTYPE_XtimeToString
#endif /*TYPE_TO_STRING_ON*/
/*---------------------------------------------------------------------------*/
#define TRACEMSG(x)		XDEBUG_HIGH_REPORT_0(0u, x)

#define TIME_STR_SIZE  26	/*size of time debug strings -if time is good we can set for less*/

/*!!!!! define suppd version-should use:$Revision ?*/
#define SUPPDB_VERSION 2

/*names of psc clients*/
#define SUPPRESS_PSC_CLIENT_NAME "SUPPRESS"



#define SUPPDB_MAX_CLIENTS		1			/*maximum clients of crid db*/
#define SUPPDB_MAX_CURSORS		3			/*maximum clients of crid db*/

#define SUPPDB_MAX_LOCK			500			/*maximum time for lock in mili seconds*/
#define SUPPDB_FLUSH			10000		/*time between flush to disk in mili seconds*/

#ifdef XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE
#define SUPPDB_MAX_RECORDS (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE)
#else /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */
#define SUPPDB_MAX_RECORDS		1000		/*max records of SUPPDB*/
#endif /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */

#define SUPPRESS_EXP_DEF_DURATION	(MILI_PER_DAY*7) /*how much time should a crid be stored in db*/
#define SUPPRESS_REPEAT_EXP_DEF_DURATION (4)		/*how many times to repeat duration.
														this is done ad duration is limited to about 2 weeks*/

typedef enum _E_SUPP_PROP{
	E_SUPP_PROP_AUTO_ID,
	E_SUPP_PROP_BIT_MASK,
	E_SUPP_PROP_UCRID,
	E_SUPP_PROP_EXP_TIME
} E_SUPP_PROP;



enum _tables {
	TBL_SUPPDB = 0
};

enum _indexes {
	SUPPDB_NDX_EXP_TIME=0,
	SUPPDB_NDX_AUTONUM
};

/*static is_first=XTRUE;*/

static 	XDB_PROP props[] = {
		{ E_SUPP_PROP_AUTO_ID,		XDB_PROP_ULONG  | XDB_PROP_SEQ | XDB_PROP_PRIMARY		,	1 },
		{ E_SUPP_PROP_BIT_MASK,		XDB_PROP_ULONG  | XDB_PROP_NULLMAP | XDB_PROP_PRIMARY	,	1 },
		{ E_SUPP_PROP_UCRID,		XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1},
		{ E_SUPP_PROP_EXP_TIME,		XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 }
	};

static XDB_TABLE_INIT tbl_init[] = {
		{
			TBL_SUPPDB,			/* XUSHORT		index;        */
			SUPPDB_VERSION,		/* XULONG		schema;       */
			"supp.dbf",			/* XSTRING		filename;     */
			XELEMENTS(props),	/* XUCHAR		num_props;    */
			props,				/* TBL_PROP		*props;		  */
			SUPPDB_MAX_RECORDS,	/* XSHORT		max_records;  */
			3,					/* XSHORT		max_cached;   */
			0,
			SUPPDB_MAX_CLIENTS,	/* XUCHAR		max_listeners;*/
			XTRUE,
			XDB_TYPE_FLAT
		}
	};


static	char sort1[] = {'P' ,E_SUPP_PROP_EXP_TIME,	0};

static	XDB_INDEX_INIT index_init[] = {
		{
			SUPPDB_NDX_EXP_TIME,	/* index id		 */
			TBL_SUPPDB ,			/* table id		 */
			(XCHAR*)sort1,		    /* sort string   */
			XNULL,				    /* filter string */
			INDEX_MANUAL,			/* flags	     */
			SUPPDB_MAX_CLIENTS, 	/* max_clients	 */
			XNULL,
			XDB_NO_LINK

		}		
};

static	XDB_INIT db_init	= {
		XDB_SUPPRESS,			/* XUSHORT		id;				*/
		0,						/* XULONG		version;		*/
		tbl_init,				/* TBL_INIT		*db_inits;		*/
		XELEMENTS(tbl_init),	/* XUSHORT		num_tables;		*/
		index_init,				/* INDEX_INIT	*index_inits;	*/
		XELEMENTS(index_init),	/* XUSHORT		num_indexes;	*/
		SUPPDB_MAX_CURSORS,		/* XUSHORT		num_clients;	*/
		SUPPDB_MAX_CLIENTS,		/* XUSHORT		num_cursors;	*/
		XNULL,					/* TRANS_INIT	trans_init;		*/
		SUPPDB_MAX_LOCK,		/* XLONG		max_lock_milli; */
		SUPPDB_FLUSH			/* XLONG		flush_milli;	*/
	};


/*this or void*/
typedef XDB_CURSOR* SUPP_DB_HANDLE;


typedef struct _SUPP_DB_VIEW{
	SUPP_DB_HANDLE view;
	XULONG task_id;
	XBOOL used;
}SUPP_DB_VIEW;


typedef struct _SUPPRESS{
	XDB_CLIENT	 *client;					 /*db client*/
	XCLIENT_ID	 xclient_id;				 /*xcatalog client*/ /* [SY@NDS, 30/06/05] Added for SkyLA */
	SUPP_DB_VIEW views [SUPPDB_MAX_CURSORS]; /*db cursors*/
	/*ALARM_REL timer*/
	XSTATUS		 fatal_error;
} SUPPRESS;
static SUPPRESS sup_this;

/* [SY@NDS, 30/06/05] Added for SkyLA */
/*****************************************************************************\
  \Extern Functions
\*****************************************************************************/
/* TODO: This declaration shall be removed once these functions are exported to 
 * the XTVSer/inc library */
/*---------------------------------------------------------------------------*/
extern XSTATUS XDB_IndexSetFirst( XDB_CURSOR *cursor );
/*---------------------------------------------------------------------------*/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC SUPPRESS* SUPPRESS_getThis (void);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_getFatalError (void);
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG SUPPRESS_UcridCmp  (_in_ XPUSH_UCRID ucrid1 ,_in_ XPUSH_UCRID ucrid2 );
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_GetView (SUPP_DB_HANDLE *supp_db_cursor);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_AddInternal (SUPP_DB_HANDLE supp_db_cursor,XPUSH_UCRID ucrid,XTIME time);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_DeleteInternal (SUPP_DB_HANDLE supp_db_cursor);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_FindInternal (SUPP_DB_HANDLE supp_db_cursor,XPUSH_UCRID ucrid);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_DeleteOldest (SUPP_DB_HANDLE supp_db_cursor);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_ReadLock (void);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_ReadUnlock (void);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_WriteLock (void);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_WriteUnlock (void);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_Create (void);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_Open (SUPP_DB_HANDLE *supp_db_cursor);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_Commit(SUPP_DB_HANDLE supp_db_cursor);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_First (SUPP_DB_HANDLE supp_db_cursor);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_Next (SUPP_DB_HANDLE supp_db_cursor);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_SetNum (SUPP_DB_HANDLE supp_db_cursor,
								E_SUPP_PROP prop,
								 XULONG num);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_GetNum (SUPP_DB_HANDLE supp_db_cursor,
								E_SUPP_PROP prop,
								 XULONG *num);
/*---------------------------------------------------------------------------*/
#if 0 /*take it out for now in order to avoid warnings*/
PRVFUNC XSTATUS SUPPRESS_SetString (SUPP_DB_HANDLE supp_db_cursor,
									E_SUPP_PROP prop,
									XUCHAR *data);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_GetString (SUPP_DB_HANDLE supp_db_cursor,
								E_SUPP_PROP prop,
								 XUCHAR *data);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_Close (SUPP_DB_HANDLE supp_db_cursor);
#endif /*0*/
/*---------------------------------------------------------------------------*/
/* [YS@NDS, 17/08/05] Add for SkyLA */
PRVFUNC XSTATUS SUPPRESS_SchemaChange(_in_ XULONG old_version);
/*---------------------------------------------------------------------------*/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS SUPPRESS_Add (
_in_ XPUSH_UCRID				ucrid,
_in_ XTIME						*pExp_time
)
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_Add)  
	XSTATUS stat=X_OK;				/*function status*/
	XSTATUS lock_stat=X_ERROR;		/*lock status*/
	XTIME	exp_time     = {0,0};	/*expiry date*/
	XTIME	current_time = {0,0};	/*expiry date*/
	SUPPRESS *this;					/*this object*/
	SUPP_DB_HANDLE supp_db_cursor;	/*db handle*/
	int i=0;						/*counter*/

	XCHAR exp_str [TIME_STR_SIZE];

	XDEBUG_APIENTER_3(0u, "(XPUSH_UCRID:%d, XTIME:[time:%d, milli:%d])", ucrid, pExp_time->time, pExp_time->milli);
	TRACEMSG("");

    /*NA@NDS add ESPN series support 8/8/2005*/
    if(ucrid==XPUSH_NO_UCRID)
    {
        XDEBUG_LOW_REPORT_1(0u, "Invalid ucrid! ucrid=%d\n",ucrid);
        return X_OK;
    }
    /*End of changes*/

	stat=SUPPRESS_getFatalError ();
	this=SUPPRESS_getThis ();

	if (stat==X_OK){
		stat=SUPPRESS_GetView (&supp_db_cursor);
	}
	/*write lock*/
	if (stat==X_OK){
		lock_stat=SUPPRESS_WriteLock ();
	}
	if ((lock_stat !=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	/*get current time*/
	if (stat==X_OK){
		stat=TDATE_GetCurrent (&current_time);
	}
	/*if no time give-set date upon expiry duration*/
	if (stat==X_OK){
		if (pExp_time==XNULL){
			/*as duration is limited to a week, we need to repeat to add def duration*/
			if (stat==X_OK){
				exp_time=current_time;
				for (i=0;i<SUPPRESS_REPEAT_EXP_DEF_DURATION;i++){
					exp_time=TDATE_Add (exp_time,SUPPRESS_EXP_DEF_DURATION);
				}
				stat=TYPE2STR_Xtime (exp_time,(XUCHAR*)exp_str);
				if (stat==X_OK){
					XDEBUG_LOW_REPORT_1(0u, "Created Expiration time:<%15s>\n",exp_str);
				}
			}
		}
		/*if there is an expiry date-check if it hasn't passed*/
		else {
			if (TDATE_Diff (current_time,*pExp_time)>=0){
				stat=E_SUPPRESS_TIME_PASSED;
			}
			else {
				exp_time=*pExp_time;

				stat=TYPE2STR_Xtime (exp_time,(XUCHAR*)exp_str);
				if (stat==X_OK){
					XDEBUG_LOW_REPORT_1(0u, "Given Expiration time:<%15s>\n",exp_str);
				}

			}/*set time*/
		}/*time is given*/
	}/*stat before time check*/
	/*if check if ucrid exist*/
	if (stat==X_OK){
		stat=SUPPRESS_FindInternal (supp_db_cursor,ucrid);
	}
	/*if ucrid exist-set new expiry date*/ 
	if (stat==X_OK){
		stat=SUPPRESS_SetNum (supp_db_cursor,E_SUPP_PROP_EXP_TIME,exp_time.time);
	}
	/*add to db*/
	else if (stat==W_SUPP_NO_ITEM){
		stat=SUPPRESS_AddInternal (supp_db_cursor,ucrid,exp_time);
		/*if db full-delete oldest, and then add*/
		if (stat==W_SUPP_DB_FULL){
			stat=SUPPRESS_DeleteOldest (supp_db_cursor);
			if (stat==X_OK){
				stat=SUPPRESS_AddInternal (supp_db_cursor,ucrid,exp_time);
			}/*stat*/
		}/*db full*/
	}/*added new ucrid*/
	if (stat==X_OK){
		XDEBUG_LOW_REPORT_2(0u, "%d exp:[%30s]",ucrid,exp_str);
	}
	else {
		XDEBUG_LOW_REPORT_2(0u, "%d stat:0x%x",ucrid,stat);
	}
	/*commit change*/
	if (stat==X_OK){
		stat=SUPPRESS_Commit (supp_db_cursor);
	}
	/*write unlock*/
	if (lock_stat==X_OK){
		lock_stat=SUPPRESS_WriteUnlock ();
	}
	if ((lock_stat !=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	SUPPRESS_Debug ();
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
	MIL_LOG_2(stat,XPUSH_SUPPRESSION_UCRID_ADDED__UCRID_d_EXPIRATION_s,ucrid,exp_str);
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS SUPPRESS_Check (
_in_ XPUSH_UCRID			ucrid,
_out_ XBOOL				*is_sup
)
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_Check)
	XSTATUS stat=X_OK;				/*function status*/
	XSTATUS lock_stat=X_ERROR;		/*lock status*/
	XTIME time     = {0,0};	    	/*current time*/
	XTIME exp_time = {0,0};			/*expiry date*/
	SUPP_DB_HANDLE supp_db_cursor;	/*db client*/
	
	
	*is_sup=XFALSE;
	XDEBUG_APIENTER_1(0u, "(XPUSH_UCRID:%d)", ucrid);
	TRACEMSG("");

    /*NA@NDS add ESPN series support 8/8/2005*/
    if(ucrid==XPUSH_NO_UCRID)
    {
        XDEBUG_LOW_REPORT_1(0u, "Invalid ucrid! ucrid=%d\n",ucrid);
        return X_OK;
    }
    /*End of changes*/

	stat=SUPPRESS_GetView (&supp_db_cursor);
	/*read lock*/
	if (stat==X_OK){
		lock_stat=SUPPRESS_ReadLock ();
	}
	if ((lock_stat !=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	/*find*/
	if (stat==X_OK){
		stat=SUPPRESS_FindInternal (supp_db_cursor,ucrid);
	}
	/*if not found- ucrid isn't suppreseed*/
	if (stat==W_SUPP_NO_ITEM){
		*is_sup=XFALSE;
		stat=X_OK;
	}
	/*if found-check if expired*/
	else if (stat==X_OK){
		stat=TDATE_GetCurrent (&time);
		if (stat==X_OK){
			exp_time.milli=0;
			stat=SUPPRESS_GetNum (supp_db_cursor,E_SUPP_PROP_EXP_TIME,(XULONG *)&exp_time.time);
		}
		if (stat==X_OK){
			/*if old-not suppressed*/
			if (TDATE_Diff (time,exp_time)>=0){
				*is_sup=XFALSE;
			}
			else {
				*is_sup=XTRUE;
			}
		}/*time*/
	}
	/*read unlock*/
	if (lock_stat==X_OK){
		lock_stat=SUPPRESS_ReadUnlock ();
	}
	if ((lock_stat !=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}

	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(XBOOL*:%d)", stat, *is_sup);
	return stat;
}
/*===========================================================================*/
PKGFUNC XSTATUS SUPPRESS_FindFirst  (void){

	XDEBUG_DEFINE_FUNC(SUPPRESS_FindFirst)  
	XSTATUS stat=X_OK;				/*function status*/
	XSTATUS lock_stat=X_ERROR;		/*lock status*/
	SUPP_DB_HANDLE supp_db_cursor;	/*db handle*/

	TRACEMSG("");

	stat=SUPPRESS_getFatalError ();

	if (stat==X_OK){
		stat=SUPPRESS_GetView (&supp_db_cursor);
	}
	/*write lock*/
	if (stat==X_OK){
		lock_stat=SUPPRESS_ReadLock ();
	}
	if ((lock_stat !=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=SUPPRESS_First (supp_db_cursor);
	}
	/*write unlock*/
	if (lock_stat==X_OK){
		lock_stat=SUPPRESS_ReadUnlock ();
	}
	if ((lock_stat !=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	return stat;
}
/*===========================================================================*/
PKGFUNC XSTATUS SUPPRESS_FindNext  (void){

	XDEBUG_DEFINE_FUNC(SUPPRESS_FindNext)  
	XSTATUS stat=X_OK;				/*function status*/
	XSTATUS lock_stat=X_ERROR;		/*lock status*/
	SUPP_DB_HANDLE supp_db_cursor;	/*db handle*/

	TRACEMSG("");

	stat=SUPPRESS_getFatalError ();

	if (stat==X_OK){
		stat=SUPPRESS_GetView (&supp_db_cursor);
	}
	/*write lock*/
	if (stat==X_OK){
		lock_stat=SUPPRESS_ReadLock ();
	}
	if ((lock_stat !=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=SUPPRESS_Next(supp_db_cursor);
	}
	/*write unlock*/
	if (lock_stat==X_OK){
		lock_stat=SUPPRESS_ReadUnlock ();
	}
	if ((lock_stat !=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	return stat;
}
/*===========================================================================*/
PKGFUNC XSTATUS SUPPRESS_GetInfo  (XPUSH_UCRID *pUcrid,XTIME *pExpTime){

	XDEBUG_DEFINE_FUNC(SUPPRESS_FindNext)  
	XSTATUS stat=X_OK;				/*function status*/
	XSTATUS lock_stat=X_ERROR;		/*lock status*/
	SUPP_DB_HANDLE supp_db_cursor;	/*db handle*/

	TRACEMSG("");

	stat=SUPPRESS_getFatalError ();

	if (stat==X_OK){
		stat=SUPPRESS_GetView (&supp_db_cursor);
	}
	/*write lock*/
	if (stat==X_OK){
		lock_stat=SUPPRESS_ReadLock ();
	}
	if ((lock_stat !=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=SUPPRESS_GetNum (supp_db_cursor,E_SUPP_PROP_UCRID,pUcrid);
	}
	if (stat==X_OK){
		pExpTime->milli=0;
		stat=SUPPRESS_GetNum (supp_db_cursor,E_SUPP_PROP_EXP_TIME,&(pExpTime->time));
	}
	/*write unlock*/
	if (lock_stat==X_OK){
		lock_stat=SUPPRESS_ReadUnlock ();
	}
	if ((lock_stat !=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	return stat;
}


/*===========================================================================*/
PKGFUNC XSTATUS SUPPRESS_DeleteExpired  (void)
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_DeleteExpired)
	XSTATUS stat=X_OK;					/*function status*/
	XSTATUS lock_stat=X_ERROR;			/*lock status*/
	SUPP_DB_HANDLE supp_db_cursor;		/*db client*/
	XTIME time     = {0,0};				/*current time*/
	XTIME exp_time = {0,0};				/*expiry date*/
	SUPPRESS *this;						/*this object*/
	/*for debug*/
	int i=0;
	XPUSH_UCRID temp_ucrid;
	
	stat=SUPPRESS_getFatalError ();
	this=SUPPRESS_getThis ();

	TRACEMSG("");

	XDEBUG_LOW_REPORT_0(0u, "before:\n");

	if (stat==X_OK){
		stat=SUPPRESS_Debug ();
	}
	/*write lock*/
	if (stat==X_OK){
		lock_stat=SUPPRESS_WriteLock ();
	}
	if ((lock_stat !=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=SUPPRESS_GetView (&supp_db_cursor);
	}
	
	if (stat==X_OK){
		stat=TDATE_GetCurrent (&time);
	}
	/*as db sorted by time, we run over db till we end it , or get an expiry date older then now*/
	if (stat==X_OK){
		i=0;
		stat=SUPPRESS_First (supp_db_cursor);
		while (stat==X_OK){
			exp_time.milli=0;
			i++;
			stat=SUPPRESS_GetNum (supp_db_cursor,E_SUPP_PROP_EXP_TIME,(XULONG *)&exp_time.time);
			if (stat==X_OK){
			    stat=SUPPRESS_GetNum (supp_db_cursor,E_SUPP_PROP_UCRID,&temp_ucrid);
			}
			/*if ucrid is old-delete it-if not, stop passing*/
			if (stat==X_OK){
				if (TDATE_Diff (time,exp_time)>=0){
					stat=SUPPRESS_DeleteInternal (supp_db_cursor);
				}
				else {
					break;
				}
			}
			if (stat==X_OK){
				stat=SUPPRESS_First (supp_db_cursor);
			}
		}/*while*/
	}
	/*if all db was searched-change status to ok*/
	if (stat==W_SUPP_NO_ITEM){
		stat=X_OK;
	}
	/*write unlock*/
	if (lock_stat==X_OK){
		lock_stat=SUPPRESS_WriteUnlock ();
	}
	if ((lock_stat !=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS SUPPRESS_Init (void)
/*!<
  \Description: initlize suppression client
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_Init)
	XSTATUS stat=X_OK;
	SUPPRESS *this;
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	int index=0;
#endif
	this=SUPPRESS_getThis ();

	this->fatal_error=X_OK;
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	this->client = XNULL;
	this->xclient_id = XCLIENT_ILLEGAL_ID;

	for(index=0;index<SUPPDB_MAX_CURSORS; index++)
	{
		this->views[index].used = XFALSE;
	}
#endif

	stat=SUPPRESS_Create ();

	if (stat !=X_OK){
		this->fatal_error=stat;
	}
	return stat;
}

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
PKGFUNC XSTATUS SUPPRESS_Term (void)

{
	XDEBUG_DEFINE_FUNC(SUPPRESS_Term)
	XSTATUS stat=X_OK;
	SUPPRESS *this;
	int i=0;

	this=SUPPRESS_getThis ();
	this->fatal_error=X_OK;

	this->client = XNULL;
	this->xclient_id= XCLIENT_ILLEGAL_ID;
	
	for (i=0;i<SUPPDB_MAX_CURSORS;i++){
	
			this->views[i].used==XFALSE;
	}

       return stat;
}

#endif
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS SUPPRESS_TimeArrived (void)
/*!<
  \Description: initlize suppression client
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_TimeArrived)
	XSTATUS stat=X_OK;
	SUPPRESS *this;

	this=SUPPRESS_getThis ();
	
	stat=SUPPRESS_getFatalError ();
	
	/*delete old suppress content*/
	if (stat==X_OK){
		stat=SUPPRESS_DeleteExpired ();
	}


	/*initilize suppress timer*/
/*
	if (stat==X_OK){
		this->timer.repeat=XTRUE;
		this->timer.timer_proc=SUPPRESS_Timer;
		this->timer.userdata=XNULL;
		this->timer.milli=SUPPRESS_EXPIRY_CHECK_DURATION;
		stat=ALARM_SetREL (&(this->timer));
	}
*/	

	if (stat !=X_OK){
		this->fatal_error=stat;
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_GetView (SUPP_DB_HANDLE *supp_db_cursor)
/*!<
  \Description: return this fatal error
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(SUPPRESS_GetView)
	XSTATUS stat=X_OK;
	int i;										/*loop counter*/
	int index=-1;								/*index in client list*/
	XULONG task_id;								/*current task id*/
	SUPPRESS* this;								/*this object*/
	XSTATUS sem_lock_stat=X_ERROR;				/*semaphore lock status*/


	stat=SUPPRESS_getFatalError ();
	this=SUPPRESS_getThis();

	/*check current task*/
	task_id=X_NDS_OS_Get_Task_Handle ();

	i=0;
	for (i=0;i<SUPPDB_MAX_CURSORS;i++){
		if ((stat==X_OK)&&
			(this->views [i].task_id==task_id)&&
			(this->views [i].used==XTRUE)){
			*supp_db_cursor=this->views [i].view;
			index =i;
			XDEBUG_HIGH_REPORT_2(0u, "task:0x%x,index:%d\n",task_id,i);
			break;
		}
	}/*for */
	/*if none exist create new one*/
	if ((stat==X_OK)&&(index<0)){
		/*lock so no 2 clients will take same client*/
		if (stat==X_OK){
			sem_lock_stat=SUPPRESS_WriteLock ();
		}
		if ((sem_lock_stat !=X_OK)&&(stat==X_OK)){
			stat=sem_lock_stat;
		}
		/*search for un use handle*/
		XDEBUG_HIGH_REPORT_2(0u, "second loop:create client for task:0x%x,stat:0x%x\n",task_id,stat);
		i=0;
		for (i=0;i<SUPPDB_MAX_CURSORS;i++){
			if ((stat==X_OK)&& (this->views [i].used==XFALSE)){
				stat=SUPPRESS_Open (&(this->views [i].view));
			    if (stat==X_OK){
					this->views [i].task_id=task_id;
					this->views [i].used=XTRUE;
					*supp_db_cursor=this->views [i].view;
					index=i;
					XDEBUG_HIGH_REPORT_2(0u, "created db:task:0x%x,index:%d\n",task_id,i);
					break;
			    }/*if open suceeded*/
			}/*if entry wasn't used*/
		}/*for*/
		/*unlock - lock was so no 2 clients will take same client*/
		if (sem_lock_stat==X_OK){
			sem_lock_stat=SUPPRESS_WriteUnlock ();
		}
		if ((sem_lock_stat !=X_OK)&&(stat==X_OK)){
			stat=sem_lock_stat;
		}
	}/*if no handle existed*/

	if ((stat==X_OK)&&(index<0)){
		stat=W_SUPP_NO_MORE_VIEWS;
		XDEBUG_HIGH_REPORT_1(0u, "no more sl handles available:0x%x\n",stat);	
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_getFatalError (void)
/*!<
  \Description: return this fatal error
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_getFatalError)
	XSTATUS stat=X_OK;
	SUPPRESS *this;

	this=SUPPRESS_getThis ();
	return (this->fatal_error);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC SUPPRESS *SUPPRESS_getThis (void)
/*!<
  \Description: return this object
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_getThis)
	return (&sup_this);
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_AddInternal (SUPP_DB_HANDLE supp_db_cursor,XPUSH_UCRID ucrid,XTIME exp_time)
/*!<
  \Description: add new ucrid to suppression
  \Parameters: 
	\supp_db_cursor-db client
	\ucrid-the ucrid to add
	\expiry_time-expiration time
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_AddInternal)
	XSTATUS stat=X_OK;

	if (stat==X_OK){
		stat=XDB_AllocRec (supp_db_cursor);
	}
	if (stat==X_ERROR){
		stat=W_SUPP_DB_FULL;
	}
	if (stat==X_OK){
		stat=SUPPRESS_SetNum (supp_db_cursor,E_SUPP_PROP_UCRID,ucrid);
	}
	if (stat==X_OK){
		stat=SUPPRESS_SetNum (supp_db_cursor,E_SUPP_PROP_EXP_TIME,exp_time.time);
	}	
	return stat;
}
/*---------------------------------------------------------------------------*/
static XSTATUS SUPPRESS_DeleteInternal (SUPP_DB_HANDLE supp_db_cursor)
/*!<
  \Description: delete entry
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_DeleteInternal)
	XSTATUS stat=X_OK;
	
	
	if (stat==X_OK){
		stat=XDB_FreeRec(supp_db_cursor);
	}
	if (stat==X_OK){
		stat=SUPPRESS_Commit (supp_db_cursor);
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_DeleteOldest (SUPP_DB_HANDLE supp_db_cursor)
/*!<
  \Description: delete oldest entry
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_DeleteOldest)
	XSTATUS stat=X_OK;
	
	/*as db is sorted by time, the first entry is the oldest
	so we set db to first entry and delete*/

	stat=SUPPRESS_First (supp_db_cursor);
	if (stat==X_OK){
		stat=SUPPRESS_DeleteInternal (supp_db_cursor);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_FindInternal (SUPP_DB_HANDLE supp_db_cursor,XPUSH_UCRID ucrid)
/*!<
  \Description: find a ucrid
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_FindInternal)
	XSTATUS stat=X_OK;
	XPUSH_UCRID temp_ucrid;
	
	/*search on all db, if such crid exist*/
	if (stat==X_OK){
		stat=SUPPRESS_First (supp_db_cursor);
		while (stat==X_OK){
			/*get crid*/
			stat=SUPPRESS_GetNum (supp_db_cursor,E_SUPP_PROP_UCRID,&temp_ucrid);
			/*if crids are equal , get expiry date*/
			if (stat==X_OK){
				if (SUPPRESS_UcridCmp (temp_ucrid,ucrid)==0){
					break;
				}/*cmp*/
			}/*if ok*/
			if (stat==X_OK){
				stat=SUPPRESS_Next (supp_db_cursor);
			}/*next*/
		}/*while*/
	}/*if ok*/
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_ReadLock (void)
/*!<
  \Description: read unlock
  \Parameters: 
	\supp_db_cursor-supp db client
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_ReadLock)
	XSTATUS stat=X_OK;
	SUPPRESS *this=SUPPRESS_getThis ();

	stat=XDB_ReadLock (this->client);
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_ReadUnlock (void)
/*!<
  \Description: read unlock
  \Parameters: 
	\supp_db_cursor-supp db client
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_ReadUnlock)
	XSTATUS stat=X_OK;
	SUPPRESS *this=SUPPRESS_getThis ();

	stat=XDB_ReadUnlock (this->client);
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_WriteLock (void)
/*!<
  \Description: write lock
  \Parameters: 
	\supp_db_cursor-supp db client
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_WriteLock)	XSTATUS stat=X_OK;
	SUPPRESS *this=SUPPRESS_getThis ();

	stat=XDB_WriteLock (this->client);
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_WriteUnlock (void)
/*!<
  \Description: write unlock
  \Parameters: 
	\supp_db_cursor-supp db client
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_WriteUnlock)
	XSTATUS stat=X_OK;
	SUPPRESS *this=SUPPRESS_getThis ();

	stat=XDB_WriteUnlock (this->client);
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_Create (void)
/*!<
  \Description: create suppress db
  \Parameters: 
	\supp_db_cursor-supp db client
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_Create)
	XSTATUS stat=X_OK;
	SUPPRESS* this;
	XULONG old_version; /* [YS@NDS, 17/08/05] Add for rollback support */


	stat=SUPPRESS_getFatalError ();
	this=SUPPRESS_getThis ();


	/*from here cridddb starts*/
	if (stat==X_OK) {
		stat = XDB_DBInit(&db_init);
	}
	XDEBUG_LOW_REPORT_1(0u, "db was created with status:0x%x",stat);

	/* Initialize the client*/
	if (stat==X_OK) {
		stat = XDB_ClientAdd (XDB_SUPPRESS, &(this->client), XTRUE);
	}

	XDEBUG_LOW_REPORT_2(0u, "client %d was added status:0x%x",this->client,stat);
	if (stat !=X_OK){
		this->fatal_error=stat;
	}

	/* [YS@NDS, 17/08/05] Add for rollback support */

	/* Register as a client to XCLIENT in order to store the SCHEMA number
	 * (for rollback support) */
	if (stat == X_OK)
	{
		stat=XCLIENT_Add((XUCHAR *)SUPPRESS_PSC_CLIENT_NAME, &(this->xclient_id));
		XDEBUG_LOW_REPORT_2(0u, "client %d was added to xclient db status:0x%x",this->xclient_id,stat);
	}

	/* Get the client's version */
	if (stat == X_OK)
	{
		stat = XCLIENT_GetPropNumber(this->xclient_id, E_XCLIENT_PROP_VERSION, &old_version);
	}
	/* If the hard coded version is greater than the current version, initialize the new schema */
	if ((stat == X_OK) && (old_version < SUPPDB_VERSION))
	{
		stat = SUPPRESS_SchemaChange(old_version);
	}
	/* There could be that the schema number was never set */
	if (stat == XSTATUS_NOT_INITIALIZED)
	{
		stat=X_OK;
	}
	/* Set the DB the new schema*/
	if (stat == X_OK)
	{
		stat = XCLIENT_SetPropNumber(this->xclient_id, E_XCLIENT_PROP_VERSION, SUPPDB_VERSION);
	}
	/* -- End of change -- */

	
	if (stat != X_OK)
	{
		this->fatal_error = stat;
	}
	
	return stat;
}
/*---------------------------------------------------------------------------*/
/* [YS@NDS, 17/08/05] Add for SkyLA */
PRVFUNC XSTATUS SUPPRESS_SchemaChange(_in_ XULONG old_version)
/*!<
  \Description: init relevant properties
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_SchemaChange)	XSTATUS xstatus = X_OK;

	return xstatus;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_Open (_out_ SUPP_DB_HANDLE *supp_db_cursor)
/*!<
  \Description: open new client
  \Parameters: 
	\supp_db_cursor-supp db client
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_Open)
	SUPPRESS        *this;
	XUSHORT			i=0, num=0;
	XULONG			seq=0;
	XPUSH_UCRID		ucrid=0;
	XSTATUS			stat=X_OK;
	/*XSTATUS			lock_stat=X_ERROR;*/


	this=SUPPRESS_getThis ();

	/*add cursor*/
	if (stat == X_OK) {
		stat = XDB_CursorAdd (this->client, supp_db_cursor);
	}
	/*set the right table to client*/
	if (stat==X_OK) {
	    stat = XDB_CursorSetTable ( *supp_db_cursor, TBL_SUPPDB );
	}
	if (stat==X_OK) {
		stat = XDB_CursorSetIndex ( *supp_db_cursor, 	SUPPDB_NDX_EXP_TIME);
	}
	/* TESTING:Dump what's already in DB*/
	if (stat==X_OK) {
		stat = XDB_IndexGetNumItems( *supp_db_cursor, &num );
	}
	XDEBUG_HIGH_REPORT_1(0u, "SUPPRESS_Open Found %d Records:\n", num);

	
	/*debug*/
	for (i=0; i<num; i++) {
		if (stat==X_OK)
			stat = XDB_IndexSetItem(*supp_db_cursor, i);
		if (stat==X_OK){
			stat = SUPPRESS_GetNum (*supp_db_cursor, E_SUPP_PROP_UCRID,&ucrid);
		}
		if (stat==X_OK){
			stat = XDB_GetSetProp (*supp_db_cursor, E_SUPP_PROP_AUTO_ID, 0, &seq, 1, XFALSE);
		}
		XDEBUG_HIGH_REPORT_3(0u, "Found:%d:%d [seq=%ld]\n",i,ucrid,  seq);
	}
	

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_Commit(_in_ SUPP_DB_HANDLE supp_db_cursor)
/*!<
  \Description: commit db
  \Parameters: 
	\supp_db_cursor-supp db client
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_Commit)
	XSTATUS	stat=X_OK;
		
	stat=_XDB_IndexRepositionAll(supp_db_cursor);
	
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_First (_in_ SUPP_DB_HANDLE supp_db_cursor)
/*!<
  \Description: set cursor to first entry
  \Parameters: 
	\supp_db_cursor-supp db client
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_First)
	XSTATUS stat=X_OK;						/*function status*/

	if (stat==X_OK)
		stat=XDB_IndexSetFirst (supp_db_cursor);
	/*return error, if no item exist*/
	if (stat==X_ERROR)
		stat=W_SUPP_NO_ITEM;
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_Next(_in_ SUPP_DB_HANDLE supp_db_cursor)
/*!<
  \Description: set cursor next
  \Parameters: 
	\supp_db_cursor-supp db client
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_Next)
	XSTATUS stat=X_OK;						/*function status*/
	if (stat==X_OK)
		stat=XDB_IndexSetNext (supp_db_cursor);
	/*return error, if no item exist*/
	if (stat==X_ERROR)
		stat=W_SUPP_NO_ITEM;
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_SetNum (_in_ SUPP_DB_HANDLE supp_db_cursor,
							  _in_ E_SUPP_PROP prop,
							  _in_ XULONG num )
/*!<
  \Description: get num property
  \Parameters: 
	\supp_db_cursor-supp db client
	\prop-prop name
	\num-data of prop
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_SetNum)
	XSTATUS stat=X_OK;

	if (stat==X_OK){
		stat=XDB_GetSetNumProp (supp_db_cursor,(XUCHAR) prop,0,&num,XTRUE);
	}
	 return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_GetNum (_in_ SUPP_DB_HANDLE supp_db_cursor,
							  _in_ E_SUPP_PROP prop,
							  _out_ XULONG *num )
/*!<
  \Description: get num property
  \Parameters: 
	\supp_db_cursor-supp db client
	\prop-prop name
	\num-data of prop
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_GetNum)
	XSTATUS stat=X_OK;

	if (stat==X_OK){
		stat=XDB_GetSetNumProp (supp_db_cursor,(XUCHAR) prop,0,num,XFALSE);
	}
	return stat;
}
#if 0 /*take it out for now in order to avoid warnings*/
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_SetString (_in_ SUPP_DB_HANDLE supp_db_cursor,
							  _in_ E_SUPP_PROP prop,
							  _in_ XSTRING data )
/*!<
  \Description: set string property
  \Parameters: 
	\supp_db_cursor-supp db client
	\prop-prop name
	\data-data of prop
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_SetString)
	XSTATUS stat=X_OK;

	if (stat==X_OK){
		stat=XDB_GetSetStringProp (supp_db_cursor,(XUCHAR) prop, (XCHAR *)data, XTRUE);
	}
	if (stat==X_OK){
		stat=SUPPRESS_Commit (supp_db_cursor);
	}
	 return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_GetString (_in_ SUPP_DB_HANDLE supp_db_cursor,
							  _in_ E_SUPP_PROP prop,
							  _out_ XSTRING data )
/*!<
  \Description: get string property
  \Parameters: 
	\supp_db_cursor-supp db client
	\prop-prop name
	\data-data of prop
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_GetString)
	XSTATUS stat=X_OK;

	if (stat==X_OK){
		stat=XDB_GetSetStringProp (supp_db_cursor,(XUCHAR) prop, (XCHAR*)data, XFALSE);
	}
	 return stat;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SUPPRESS_Close(_in_ SUPP_DB_HANDLE supp_db_cursor)
/*!<
  \Description: close db
  \Parameters: 
	\supp_db_cursor-supp db client
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_Close)
	XSTATUS	stat=X_OK;

	return stat;
}
#endif /*0*/
/*-----------------------------------------------------------------------*/
XSTATUS SUPPRESS_Debug (void)
/*!<
  \Description: debug over suppression list
  \Returns: 
\*------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SUPPRESS_Debug)
	XSTATUS stat=X_OK;
#ifdef XPUSH_CONFIG_DEBUG_ON
	int i=0;
	XUCHAR time_rel;					/*P-if expiration time passed, F-if expiration time is in future*/
	XTIME current_time = {0,0};			/*current time*/
	XTIME exp_time     = {0,0};			/*expiration time of ucrid*/
	XPUSH_UCRID ucrid;					/*ucrid*/
	XUCHAR exp_str [TIME_STR_SIZE];		/*string to display expiration time*/


	XDEBUG_LOW_REPORT_0(0u, "=====SUPPRESS_DB======\n");

	stat=TDATE_GetCurrent (&current_time);
	if (stat==X_OK){
		stat=TYPE2STR_Xtime (current_time,(XUCHAR*)exp_str);
	}
	if (stat==X_OK){
		XDEBUG_LOW_REPORT_1(0u, "TIME:<%15s>\n",exp_str);
	}

	
	/*for dbug*/
	if (stat==X_OK){
		i=0;
		stat=SUPPRESS_FindFirst ();
		while (stat==X_OK){
			i++;
			stat=SUPPRESS_GetInfo (&ucrid,&exp_time);
			if (stat==X_OK){
				stat=TYPE2STR_Xtime (exp_time,(XUCHAR*)exp_str);
			}
			if (stat==X_OK){
				time_rel=(TDATE_Diff (current_time,exp_time)>=0)? 'P' : 'F';
			}
			if (stat==X_OK){
				XDEBUG_LOW_REPORT_4(0u, "%d:<%d>,%c,<%15s>\n",i,ucrid,time_rel,exp_str);
			}
			if (stat==X_OK){
				stat=SUPPRESS_FindNext ();
			}
		}/*while*/

		XDEBUG_LOW_REPORT_1(0u, "=====SUPPRESS_DB:%d======\n",i);
		/*if all db was searched-change status to ok*/
		if (stat==W_SUPP_NO_ITEM){
			stat=X_OK;
		}
	}
#endif /*XPUSH_CONFIG_DEBUG_ON*/
	return stat;
}


/*---------------------------------------------------------------------------*/
static XLONG SUPPRESS_UcridCmp  (_in_ XPUSH_UCRID ucrid1 ,_in_ XPUSH_UCRID ucrid2 ){
/*!<
  \Description: should actually be part of crid library
  \Parameters: 
      \- ucrid1 : first ucrid
      \- ucrid2 : second ucrid
  \Returns: 
\*---------------------------------------------------------------------------*/
	XLONG dif;
	/*dif = (XLONG) strcmp ((char*)ucrid1.buf,(char*)ucrid2.buf);*/
	dif=ucrid1-ucrid2;
	return dif;
}
#endif /* XTVSER_CONFIG_SUPPRESS_ON */


