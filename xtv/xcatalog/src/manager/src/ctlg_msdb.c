/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y         C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	programs catalog module
							handle catalog managmnet (add item,remove item,
							properties), sort and filters, and it is the
							PSC manager.

		Catalog is the main module in PSC. All the acess to the catalog,
	i.e. add event, remove event, get events etc is done through it.
	As part of it job, the catalog stores lots of information on each program,
	and calls other PSC modules such as PVR, CONFLICT etc
	(and they need to call it too).


		NOTES:

	- Many functions has comments that needs to be checked to see
		if implementation is complete+
	- Some h file functions are missing , and they need to be implemented
	- All functions that get program handle needs to free it later.
	- Lockings : in XTV_PHASE1 only catalog lock is implemented,
		one must unlock catalog	at the end of use.

  ===========================================================================
  VSS file:    $Workfile: ctlg.c $    $Revision: 241 $
  VSS last change:    $Author: Snovogro $    $Date: 9/22/04 7:14p $    $Modtime: 9/22/04 5:01p $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <ctype.h>

/* project include files */
#include "xdebug_ng.h"
#include "catalog_common.h"
#include "xcatalog_version.h"
#include "xsetup.h"
#include "event.h"
#include "xsched.h"
#include "xsems.h"
#include "xquota.h"
#include "caconvert.h"
#include "xca.h"
#include "pscca.h"
#include "pvr.h"
#include "xinit_int.h"
#include "xclient.h"
#include "expiry.h"
#include "ppvman.h"
#include "rcm.h"
#include "tv_core.h"
#include "record.h"
#include "live.h"
#include "rb.h"
#include "psc_rcm.h"
#include "type2str.h"
#include "xutil_disk.h"
#include "xutils.h"
#include "mil_xtv_xcatalog_milestones.h"
#include "mil_debug_api.h"
#include "ctlg_plugins.h"
#include "plugin_collapse.h"
#include "ctlg_wl.h"
#include "ctlg_search.h"
#include "xcatalog_version.h"

#include "stdint.h"
#include "system_common.h"
#include "dbengine_api.h"
#include "rb_common.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_VAR(CTLG)
XDEBUG_DEFINE_FILE(__FILE__, CTLG)

#define MIN_FILE_DURATION (7 * MILI_PER_SEC)
#define XCTLG_ILLEGAL_TASK_HANDLE 			0xFFFF



/*copied from search.c
if events have the same event locator, but time diff is bigger then this value, then they are considered not equal */
#define EVENT_TIME_RANGE_IN_SEC 	((60*SEC_PER_DAY) - SEC_PER_MIN) /* 60 days - 1 min */

#define MAX_EIT_LATE_DURATION (1 * MILI_PER_HOUR)
#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY

#define NUM_CUSTOM_FUNCS 14
#else
#define NUM_CUSTOM_FUNCS 13
#endif

typedef enum _CUSTOM_FUN_TYPE
{
	CUSTOM_FUNC = 0,
	COLLATION =1
} CustomFunType;


typedef struct _XTV_SQLite_Funcs
{
     void *funcPtr;
     void *step;/* Not used by DBEngine but Sqlite has them it */
     void *final;
     char name[32]; /* If its long we are hurting ourselves - query processing expensive */
     CustomFunType  type;
     void *pApp;
     int num_params;
}XTV_SQLite_Funcs;





/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* version string for WHAT.COM */
const char *Catalog_VersionString = XTVSER_VERSION_STRING("XCATALOG", XCATALOG_VERSION);


/* the internal xinfo client used for accessing xinfo DB */
#ifndef SEM_DEBUG
static XINFOCLIENT Xcatalog_Xinfo_Client = XNULL;
#else
XINFOCLIENT Xcatalog_Xinfo_Client = XNULL;
#endif

/*the catalog inner handle*/
static XCATHANDLE Catalog_internal_handle = 0;

/*the psc catalog handle*/
static XCATHANDLE Psc_catalog_handle = 0;

/*flag- are we in a loop of changes.This flag should be used to decide
wether we want to write to the disk immidietlly or to wait to loop ends*/
static XBOOL PscChangingLoop = XFALSE;

/* For the Cleanup Process to Disable Booking */
static XBOOL IsBookingDisabled = XFALSE;

/* array with all the dest locators that can be associated with a FG recording
   for optimization, for FG recordings we only save in the ctlg DB the dest_id,
   the dest_id is only an index to the following array which holds the real dest locators (256 bytes each)*/

#ifdef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
static XLOCATOR	ctlgFgRecordingDestLocators[XPVR_MAX_CONTEXTS];
#else
static XLOCATOR	ctlgFgRecordingDestLocators[XPVR_MAX_DESTINATIONS];
#endif


static XBOOL XCatalogIsActive = XFALSE;

/* semaphore used in xcatalog_lock access in Live */
static void 	*XcatalogLiveSem = XNULL;
XLONG		Ncounter = 0,
			thread_id = XCTLG_ILLEGAL_TASK_HANDLE;
XBOOL		DB_Locked = XFALSE;

int *sqlitehandle = NULL;


XTIME	Sqlitecurrent_time = XTIME_NULL;

/*For testing*/
XCATHANDLE temphdl=NULL;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#ifndef XTVSER_FEATURE_POWER_FAILURE_RECOVERY
PRVFUNC XSTATUS CATALOG_setRecordFailItems (XCATHANDLE cat_handle);
#endif

PRVFUNC  XSTATUS CATALOG_IsLegalItem(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XBOOL* is_legal);

PRVFUNC XSTATUS CATALOG_IsLegalCIMPItem(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XBOOL* is_legal);


PRVFUNC XSTATUS CATALOG_CleanupInitializedProps(_in_ XCATHANDLE  cat_handle,
												_in_ XPROGHANDLE prog_handle);

PRVFUNC XSTATUS CATALOG_IsFileInDB(_in_ XCHAR * disk_label,
								    _in_ XUCHAR * file_name,
									_out_ XBOOL * is_file_in_db);

PRVFUNC XSTATUS CATALOG_InitTablesandTriggers(void);
PRVFUNC XSTATUS CATALOG_SqliteTerm(void);

PRVFUNC XBOOL APPFUNC_filterRecordedTest (void);
PRVFUNC XBOOL 	APPFUNC_FilterTest (void);

PRVFUNC int Sqlite_sortEventName(void *foo, int len, void * data1, int len2, void *data2);
PRVFUNC void Sqlite_ValidateFilterData (DBENGINE_API_DbContext  *ctx, int nargs,char **values);

PRVFUNC void Sqlite_ValidateDestId(DBENGINE_API_DbContext  *ctx, int nargs,char **values);
PRVFUNC void Sqlite_DestClientChk(DBENGINE_API_DbContext  *ctx, int nargs,char **values);
PRVFUNC void Sqlite_ValidateRBId(DBENGINE_API_DbContext  *ctx, int nargs,char **values);
PRVFUNC void Sqlite_ValidateGenreFilter(DBENGINE_API_DbContext  *ctx, int nargs,char **values);
#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
PRVFUNC void Sqlite_ValidatePlayabilityCode(DBENGINE_API_DbContext  *ctx, int nargs,char **values);
#endif
PRVFUNC void Sqlite_IsEventPast(DBENGINE_API_DbContext	*ctx, int nargs,char **values);
PRVFUNC void Sqlite_ValidateRBCutPos(DBENGINE_API_DbContext	*ctx, int nargs,char **values);

PRVFUNC void Sqlite_ValidateRBLocator (DBENGINE_API_DbContext	*ctx, int nargs,char **values);
PRVFUNC void Sqlite_ValidateDestLocator (DBENGINE_API_DbContext	*ctx, int nargs,char **values);
PRVFUNC void Sqlite_ValidateRB_FG (DBENGINE_API_DbContext	*ctx, int nargs,char **values);
PUBFUNC int Sqlite_sortLocator(void *foo, int len, void * data1, int len2, void *data2);
PRVFUNC XSTATUS CATALOG_CreateSqliteCustomFunc(void);
PRVFUNC void Sqlite_IsFileAvailable_Accessible (DBENGINE_API_DbContext	*ctx, int nargs,char **values);
PRVFUNC void Sqlite_GetTriggerTime (DBENGINE_API_DbContext	*ctx, int nargs,char **values);

PRVFUNC void Sqlite_GetCurrentTimeAddr (DBENGINE_API_DbContext	*ctx, int nargs,char **values);
PRVFUNC void Sqlite_GetTime (DBENGINE_API_DbContext	*ctx, int nargs,char **values);
PRVFUNC void Sqlite_GetMilli (DBENGINE_API_DbContext	*ctx, int nargs,char **values);
PRVFUNC XSTATUS CATALOG_CreateSqliteCustomFunc(void);
PRVFUNC void Sqlite_isEventRefMatchLocator (uint32_t *ctx, int nargs,char **values);
PRVFUNC void Sqlite_RB_BodyOnlyChk (uint32_t *ctx, int nargs,char **values);

PRVFUNC int Sqlite_sortTriggerTime(void *foo, int len, void * data1, int len2, void *data2);


void ReadHDDTable(void);

//#define myprintf //printf

void TestPrintSqliteContents(XCATHANDLE temp_handle,XFILTER_FUNC_TYPE testFilterType,XSORT_FUNC_TYPE sort_type);

 XTV_SQLite_Funcs funcs[NUM_CUSTOM_FUNCS] =
 {
 { Sqlite_sortTimeInternal, 			0,0,"TimeCmp",                  COLLATION, NULL, 0 },
 { Sqlite_sortEventNameAZ, 				0,0,"EvNameAZ",                 COLLATION, NULL, 0 },
 { Sqlite_sortEventNameAlpbhabetical,	0,0,"AlpbhabetCmp",             COLLATION, NULL, 0 },
 { Sqlite_sortTriggerTime,				0,0,"TriggerTimeComp",          COLLATION, NULL, 0 },
 { Sqlite_IsEventPast, 				    0,0,"Sqlite_IsEventPast",       CUSTOM_FUNC, NULL, 2 },
 { Sqlite_ValidateRBCutPos, 				0,0,"ValidatRBCutPos",          CUSTOM_FUNC, NULL, 2 },
 { Sqlite_ValidateRBLocator, 			0,0,"ValidateRBLoc",            CUSTOM_FUNC, NULL, 2 },
 { Sqlite_ValidateDestLocator, 			0,0,"ValidateDestLoc",          CUSTOM_FUNC, NULL, 2 },
 { Sqlite_ValidateRB_FG, 				0,0,"ValidateRB_FG",            CUSTOM_FUNC, NULL, 4},
#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
 { Sqlite_ValidatePlayabilityCode, 		0,0,"ValidateCompatibilityKey", CUSTOM_FUNC, NULL, 1},
#endif
 { Sqlite_IsFileAvailable_Accessible,   0,0,"FileAccessible",           CUSTOM_FUNC, NULL, 1},
 { Sqlite_GetTriggerTime,               0,0,"GetTriggertime",           CUSTOM_FUNC, NULL, 9},
 { Sqlite_isEventRefMatchLocator,       0,0,"RefMatchLocator",          CUSTOM_FUNC, NULL, 4},
 { Sqlite_RB_BodyOnlyChk,	   0,0,"RBCheck",		   CUSTOM_FUNC, NULL, 3}

};


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_Init(void)
{
    XDEBUG_DEFINE_FUNC(CATALOG_Init)

    XSTATUS stat = X_OK;						/*function status*/

	XDEBUG_APIENTER_0(0u, "(void)");

	/* Register the xcatalog to xdebug_ng */
    /* This flag enables run time log Enabling*/
#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
    stat = XDEBUG_REGISTER(CTLG, XFALSE, NORMAL_DEBUG, Catalog_VersionString, XDEBUG_UNIT_TEST_NONE);
#else
	stat = XDEBUG_REGISTER(CTLG, XTRUE, NORMAL_DEBUG, Catalog_VersionString, XDEBUG_UNIT_TEST_NONE);
#endif
	if (stat != XSTATUS_OK)
	{
		XDEBUG_HIGH_REPORT_1(0u, "XDEBUG_REGISTER failed (status = %d)", stat);
		stat = XSTATUS_OK;
	}

	/* Initilize the live semaphore */
	stat = X_NDS_OS_CreateSemaphore ( &XcatalogLiveSem , 1 );

	XCatalogIsActive  = XFALSE;

	XDEBUG_LOW_REPORT_1(0u, "CATALOG_Init finished stat=%d\n",(XLONG)stat);

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
	XDEBUG_LOW_REPORT_1(0u, "the value of NUM_PROP is %d\n", NUM_PROPS);
#endif
	return CATALOG_DEBUG_RETURN (stat);

}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_Prepare (void)
{
	XDEBUG_DEFINE_FUNC(CATALOG_Prepare)

	int i = 0;
	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_0(0u, "(void)");

	/* Initialize database */
	if (stat == X_OK)
		stat = XINFO_Init();

	/* initialize catalog list */
	if (stat == X_OK){
		stat = CATALOG_VIEW_Init();
	}

	/* Initialize properties bit mask fields */
	if (stat == X_OK) {
		stat = CATALOG_initPropBitmask();
	}

	/*Creating the sqlite tables at this point of time*/
	if( X_OK == stat )
	{
		stat = CATALOG_InitTablesandTriggers();
		stat |= CATALOG_ResetCatalogueInformation();
		stat |= CATALOG_PopulateFilterInformation();
		stat |= CATALOG_PopulateSortFilterInformation();
		stat |= CATALOG_RegistertoXDBForSqliteFlush();
		//stat |= CATALOG_PrepareSqliteStatements();
	}

	/* initiate ctlgFgRecordingDestLocators array with default values */
#ifdef XTVSER_CONFIG_USE_CONTEXT_LOCATOR  
        
        if (stat == X_OK)
            {
            for (i = 0 ; i < XPVR_MAX_CONTEXTS; i++)
                {      
                XMW_LOCATOR_MakeNull(&(ctlgFgRecordingDestLocators[i])); /* TODO: should change to illegal value */
                }
            for (i = 0 ; i < (XPVR_MAX_CONTEXTS-1) && !stat; i++){/*Keep at least one ctlgFgRecordingDestLocators[i] of type NULL*/
                    stat = XMW_LOCATOR_MakeContext((XULONG)i, &(ctlgFgRecordingDestLocators[i]));
                }
            }
#else
        if (stat == X_OK)
            for (i = 0 ; i < XPVR_MAX_DESTINATIONS ; i++)
                XMW_LOCATOR_MakeNull(&(ctlgFgRecordingDestLocators[i])); /* TODO: should change to illegal value */
    
        if (stat == X_OK){
            stat = XMW_LOCATOR_MakeDecoder(
            (XULONG)XPVR_DEST_FIRST_DECODER_ID, &(ctlgFgRecordingDestLocators[0])); /* TODO: should change from XULONG to XRECORD_DECODER_TYPR */
            stat = XMW_LOCATOR_MakeDecoder(
            (XULONG)XPVR_DEST_SECOND_DECODER_ID, &(ctlgFgRecordingDestLocators[1])); /* TODO: should change from XULONG to XPVR_DEST_SECOND_DECODER_ID */
        }
#endif


	/* initiate delete confirmation */
	if (stat == X_OK){
		stat = XCATALOG_InitConfirmDeletion();
	}

	/*register for cleanup process (now done by xutils) - no "pre" & "post" functions
		(TBD - if binary search is implemented, we can use an existing view and sort by file name in "pre" function
		then switch back to the original sort in "post") */
    if (stat == X_OK)
	{
		stat = XUTIL_DISK_RegisterCleanupProcess(XNULL, CATALOG_IsFileInDB, XNULL);
	}

    /* initiate debug */
    if (stat == X_OK)
	{
		CATALOG_DEBUG_Init();
	}
	
	 /* initiate Ctlg Pbag */
    if(stat == X_OK)
	{
      stat=Catalog_PbagInit();
    }


#ifdef XTVSER_FEATURE_FIT_SUPPORT
	XCATALOG_FakeEventInit();
#endif /*XTVSER_FEATURE_FIT_SUPPORT*/

	/*init error is considered to be a fatal error */
	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XSTRING)"CATALOG_Prepare");
	}

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode,
								   _in_ XSYSTEM_MODE_ACTION action,
								   _in_ XINIT_CHANGE_MODE_CALLBACK cb,
								   _in_ XULONG tag)
{
	XDEBUG_DEFINE_FUNC(CATALOG_EnterMode)
	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_0(0u, "(void)");

	switch (mode)
	{
		case SYSTEM_MODE_LIVE_ONLY:
			if (action == E_XMODE_ACTION_RUN)
			{
				if (XCatalogIsActive ) {
					stat = CATALOG_Term();
				}
			}
			break;

		case SYSTEM_MODE_FULL_PVR:
			if(action == E_XMODE_ACTION_PREPARE)
			{
				stat = CATALOG_Prepare();

			}
			else if (action == E_XMODE_ACTION_RUN)
			{
				stat = CATALOG_Run();
			}
			break;
		default:
			XDEBUG_LOW_REPORT_1( 0u, "Unsupported mode=%d\n",mode);
			break;
	}

	XDEBUG_LOW_REPORT_1(0u, "CATALOG_EnterMode finished stat=%d\n",(XLONG)stat);

    return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_StopDeviceActivity( _in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
												_in_	XSTOP_DEVICE_REASON				reason,
												_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
												_in_	XULONG							compTag)
{
    XDEBUG_DEFINE_FUNC(CATALOG_StopDeviceActivity)
	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_0(0u, "(void)");

	/* currently, do nothing. The closure is done in EnterMode function,
	when moving from PVR mode to LIVE mode. */

	XDEBUG_LOW_REPORT_1(0u, "CATALOG_StopDeviceActivity finished stat=%d\n",(XLONG)stat);
	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_Term(void)
{
    XDEBUG_DEFINE_FUNC(CATALOG_Term)

    XSTATUS stat = X_OK;

	XDEBUG_APIENTER_0(0u, "(void)");

    /* Terminate debug */
    CATALOG_DEBUG_Term();

#ifdef PULLVOD_1A_DELETE_PULLVOD_ITEMS_AFTER_BOOT
	/* IPVOD entries should be deleted always after boot- temp for PullVOD 1a version!  */
	if (stat == X_OK) {
		stat = CATALOG_DeleteAllPullVODItems();
	}
#endif /* PULLVOD_1A_DELETE_PULLVOD_ITEMS_AFTER_BOOT */

	if (stat == X_OK) {
		stat = CTLG_PLUGIN_CLPS_Term();
		stat = X_OK; /* ignore status in case handle already closed */
	}
	/* Terminate catalog plugins */
	if (stat == X_OK) {
		stat = CTLG_PLUGINS_Term();
	}

	/*if catalog inner handle isn't close-close it */
	if (stat == X_OK) {
		stat = XCATALOG_Close (Catalog_internal_handle);
		stat = X_OK; /* ignore status in case handle already closed */
	}

    /*if psc catalog handle isn't close-close it */
    if (stat == X_OK) {
        stat = XCATALOG_Close (Psc_catalog_handle);
		stat = X_OK; /* ignore status in case handle already closed */
    }

	if (stat == X_OK)
        stat = XINFO_Term();

	stat = CATALOG_SqliteTerm();

	XCatalogIsActive  = XFALSE;

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_OpenInternal ( XCATHANDLE *cat_handle _out_,
									  	filterFUNC filter _in_,
									  	sortFUNC sort _in_,
										const XUCHAR *cat_name _in_)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_OpenInternal)

	XSTATUS stat = X_OK, open_stat = X_ERROR, cat_lock_stat = X_ERROR; /*function status*/
    XULONG num = 0; /*debug*/
    XUSHORT indx = ILLEGAL_INDEX;

	XDEBUG_APIENTER_1(0u, "trying to open %s", cat_name);

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (XCATHANDLE_ILLEGAL);
        stat = cat_lock_stat;
    }

    /* Open a new XINFO cursor using the catalog xinfo client */
    if (stat == X_OK) {
        open_stat = XINFO_CursorAdd(Xcatalog_Xinfo_Client, (XINFOCURSOR*) cat_handle);
    }

    if ((stat == X_OK) && (open_stat != X_OK)) {
        stat = open_stat;
    }

    if ((stat == X_OK) && (sort == XNULL)) {
        stat = APPFUNC_GetSortByType(E_XSORT_TIME, &sort);
    }

    if (stat == X_OK) {
        stat = CATALOG_storeNewCatalog(*cat_handle, cat_name);
    }

    if (stat == X_OK) {
		stat = CATALOG_VIEW_GetMaxIndex(&indx);
	}

    if (stat == X_OK) {
        stat = XINFO_SetIndex (*cat_handle, indx);
    }
    if (stat == X_OK) {
        stat = CATALOG_VIEW_SetIndex(indx,XTRUE);
    }

	/* call xinfo function directly to enable calling with XNULL parameter */
    if (stat == X_OK) {
    	stat = XINFO_Filter_Sort ( *cat_handle, XNULL, XNULL);
	}
    if ((stat == X_OK) && ((filter != XNULL) || (sort != XNULL)))
        stat = XINFO_Filter_Sort (*cat_handle, filter, sort);

     /*Now populate sqlite structure here*/
	CATALOG_PopulateCatalogueInformation(*cat_handle,cat_name,filter,sort);
    /*debug*/
    if (stat == X_OK) {
        XCATALOG_GetNumItems (*cat_handle, &num);
    }

    XDEBUG_HIGH_REPORT_3(0u,"QC:Catalog Opened:chandle: 0x%x, status: 0x%x, size:%d\n", *cat_handle, stat, num);

	/* If there was an error after opening the catalog. */
    if ((stat != X_OK) && (open_stat == X_OK)) {
        XCATALOG_Close(*cat_handle);
        *cat_handle = XCATHANDLE_ILLEGAL;
    }

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (XCATHANDLE_ILLEGAL);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
#ifndef SEM_DEBUG
PUBFUNC XSTATUS XCATALOG_Lock (XCATHANDLE cat_handle _in_)
{
#else
PUBFUNC XSTATUS DEBUG_XCATALOG_Lock (char * File,
                                     XLONG Line,
                                     XCATHANDLE cat_handle) {
#endif

	XDEBUG_DEFINE_FUNC(DEBUG_XCATALOG_Lock)

	XSTATUS stat = X_OK;

	stat = PSC_GetFatalError();

	if ( (stat == X_OK ) && ( Ncounter < 0 ))
	{
		stat = X_ERROR;
		XDEBUG_ASSERT(Ncounter > 0 );
	}

	if (stat == X_OK) {
		if (( thread_id != X_NDS_OS_Get_Task_Handle()) || (Ncounter == 0 )){
			X_NDS_OS_RequestSemaphore(XcatalogLiveSem );
			thread_id = X_NDS_OS_Get_Task_Handle();

			if (XCatalogIsActive == XFALSE) {
			   DB_Locked = XFALSE;
			} else {
				if (Xcatalog_Xinfo_Client != XCATHANDLE_ILLEGAL)
				{
#ifndef SEM_DEBUG
					stat = XINFO_Lock (Xcatalog_Xinfo_Client);
#else
					XDEBUG_HIGH_REPORT_3(0u," ***LOCKED at %s,%d handle %x*** \n",	File, Line, X_NDS_OS_Get_Task_Handle());
					stat = DEBUG_XINFO_Lock (File, Line, Xcatalog_Xinfo_Client);
#endif
					DB_Locked = XTRUE;
				}
				else{
					DB_Locked = XFALSE;
				}
			}
		}
		Ncounter ++;
	}

	XDEBUG_ASSERT(stat == X_OK);

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
#ifndef SEM_DEBUG
PUBFUNC XSTATUS XCATALOG_Unlock (XCATHANDLE cat_handle _in_) {
#else
PUBFUNC XSTATUS DEBUG_XCATALOG_Unlock (char * File,
                                       XLONG Line,
                                       XCATHANDLE cat_handle) {
#endif

	XDEBUG_DEFINE_FUNC(CATALOG_Unlock)

	XSTATUS stat = X_OK;
	XLONG t_id = XCTLG_ILLEGAL_TASK_HANDLE;

	stat = PSC_GetFatalError();

	t_id = X_NDS_OS_Get_Task_Handle();
	if ( (stat == X_OK ) && (( thread_id != t_id) ||( Ncounter < 0 ) ))
	{
		stat = X_ERROR;
		XDEBUG_ASSERT(thread_id == X_NDS_OS_Get_Task_Handle() );
		XDEBUG_ASSERT(Ncounter > 0 );
	}

	if ( stat == X_OK)
	{
		if ( thread_id == t_id){
			Ncounter --;
			if (Ncounter == 0)
			{
			if (DB_Locked == XTRUE) {
				if ( Xcatalog_Xinfo_Client != XCATHANDLE_ILLEGAL)
				{
#ifndef SEM_DEBUG
					stat = XINFO_Unlock (Xcatalog_Xinfo_Client);
#else
					XDEBUG_HIGH_REPORT_3(0u," ***UNLOCKED at %s,%d handle %x*** \n",	File, Line, X_NDS_OS_Get_Task_Handle());
					stat = DEBUG_XINFO_Unlock (File, Line, Xcatalog_Xinfo_Client);
#endif
				} else {
					stat = E_CATALOG_NULL_POINTER;
				}
			}

				DB_Locked = XFALSE;
				thread_id = XCTLG_ILLEGAL_TASK_HANDLE;
				X_NDS_OS_ReleaseSemaphore(XcatalogLiveSem);
			}
		}
	}

	XDEBUG_ASSERT(stat == X_OK);

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_ApproxedFreeDisk (XCATHANDLE cat_handle _in_,
                                   XBOOL addDeleted _in_ ,
                                   XBOOL removeBooked _in_,
                                   XULONG *size _out_)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_ApproxedFreeDisk)

    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL; /*program handle*/
    XULONG i = 0, num = 0; /*searching on catalog*/
    XLONG free_size = 0; /*free size caluclation*/
    XSTATUS stat = X_OK; /*function status*/
    XSTATUS handle_stat = X_ERROR; /*program handle status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XBOOL:%d, XBOOL*:%d)", cat_handle, addDeleted, removeBooked);
	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
    }

    /*get free disk space*/
    if (stat == X_OK) {
        stat = XUTIL_DiskFreeSizeInKB (size);
        if (stat == X_OK)
            free_size = (XLONG) * size;
    }

    if ((addDeleted == XTRUE) || (removeBooked == XTRUE)) {
        /*calculate by catalog*/

        if (stat == X_OK) {
            cat_lock_stat = XCATALOG_Lock (cat_handle);
            stat = cat_lock_stat;
        }

        if (stat == X_OK)
            stat = XCATALOG_GetNumItems(cat_handle, &num);
        /*search for all programs*/
        if (stat == X_OK) {
            for (i = 0;i < num;i++) {
                /*get program handle*/
                if (stat == X_OK)
                    handle_stat = XCATALOG_GetItem (
						cat_handle, &prog_handle, i);
                if ((handle_stat != X_OK) && (stat == X_OK))
                    stat = handle_stat;
                /* if program is deleted add it size to size*/
                if (addDeleted == XTRUE) {
                    CATALOG_addDeletedToDiskSpace (cat_handle,
						prog_handle, &free_size);
                }
                /*calculate approxmation for current or future programs */
                if (removeBooked == XTRUE) {
                    CATALOG_removeBookedFromDiskSpace (
						cat_handle, prog_handle, &free_size);
                }
                /*free program handle*/
                if (handle_stat == X_OK)
                    handle_stat = XCATALOG_FreeProgramHandle (
						cat_handle, prog_handle);
                if ((handle_stat != X_OK) && (stat == X_OK))

                    stat = handle_stat;
            } /*for loop*/
        } /*if lock*/

        if (cat_lock_stat == X_OK)
            cat_lock_stat = XCATALOG_Unlock (cat_handle);
        if ((cat_lock_stat != X_OK) && (stat == X_OK))
            stat = cat_lock_stat;

    } /*if addDeleted or removeBooked*/

    /* Don't return negative free size value */
    if (stat == X_OK) {
        if (free_size < 0)
            *size = 0;
        else
            *size = free_size;
    }
	else
		*size = 0;

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_CreateTestRecordings(XCATHANDLE cat_handle,
                                              XUCHAR *event_prefix,
                                              XUCHAR *file_prefix,
                                              XULONG *num_records,
                                              XULONG *recording_size,
                                              XULONG quota_type,
                                              XULONG file_type,
                                              XEVENT_STATUS event_status)
{
#define  MAX_NAME_LENGTH 30
#define  PROG_OBJ_ID 1581193
#define  EV_TAG  17
#define  EV_CHAN_ID  5492
#define  EV_FREQ_INDEX  29
#define  EV_NETWORK  0
#define  EV_START_TIME  63623182
#define  REC_SPEED_IN_MBYTES  2
#define  DAY_DURATION  86400000

    XDEBUG_DEFINE_FUNC(XCATALOG_CreateTestRecordings)

   XSTATUS stat = XSTATUS_OK;

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
   XCATHANDLE temp_cat_handle = XCATHANDLE_ILLEGAL;
   char file_name[MAX_NAME_LENGTH];
   char event_name[MAX_NAME_LENGTH];
   char *service_name = "Dummy Service";
   XLOCATOR_EVENT event_ref;
   XTIME current_time = XTIME_NULL;
   XDURATION duration = XDURATION_NULL;
   XBOOKING_STRATEGY strategy = F_XBOOKING_STRATEGY_RECORD;
   XUSHORT record_index = 0;
   XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
   MW_EVENT_REF mwEvent;

   /*for any other value than zero , set quota to user quota */
   XQUOTA_ID quota_id = (XQUOTA_ID_DEFAULT == quota_type)? XQUOTA_ID_DEFAULT: XQUOTA_ID_USER;
   XDURATION day_duration = DAY_DURATION;
   X_EXT_FLAGS   ext_flags = 0;
   sprintf(file_name,"%2s",file_prefix);
   stat =  XTVMA_CreateTestRecordings(num_records,recording_size, file_name ,file_type);
   dir ("\\", "*");

   if (XSTATUS_OK == stat)
   {
      stat = PSC_GetFatalError();

      if ((XSTATUS_OK == stat) && (XCATHANDLE_ILLEGAL == cat_handle))
      {
         stat = E_CATALOG_NULL_POINTER;
      }
   }

   duration =  ((*recording_size) / REC_SPEED_IN_MBYTES) * MILI_PER_SEC;  /*record rate is 4 mbits == 0.5 mbyte */
   temp_cat_handle = cat_handle;
   if(XSTATUS_OK == stat)   /*Get current Time*/
   {
      stat=TDATE_GetCurrent(&current_time);
      current_time = TDATE_Add(current_time,(-1) * (duration ) * (*num_records));
   }

   /* fixed values for locator */
   event_ref.tag = EV_TAG ;
   event_ref.channel_object_id = EV_CHAN_ID;
   event_ref.frequency_index = EV_FREQ_INDEX;
   event_ref.network = EV_NETWORK ;
   event_ref.start_time = EV_START_TIME;

   /*Set the value of last(size) to all because i check that there's space to all */
   for(record_index = 0;(record_index < *num_records)&&(!stat);record_index++)
   {
	   event_ref.prog_object_id = PROG_OBJ_ID + record_index ;
		stat = CATALOG_AddItemInternal(temp_cat_handle, &prog_handle, &event_ref,
											   &current_time, duration, strategy, XPVR_RB_HANDLE_ILLEGAL);

		if (XSTATUS_OK == stat)/*set manual record to true for avoiding XSems_Add problems*/
		{
	      stat = XCATALOG_GetPropNumber (cat_handle,
		  										prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY,
												(XULONG *) & ext_flags);
	      if (XSTATUS_OK == stat)
	      {
		       EXT_FLAGS_SET_MANUAL_REC(ext_flags);
		      stat = CATALOG_SetPropNumberInternal(cat_handle,
															    prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY,
															    (XULONG)ext_flags, XTRUE);
	      }
      }


		if (XSTATUS_OK == stat) /*Set File Name*/
		{
				sprintf(file_name,"%2s%d",file_prefix,record_index);
				stat = XCATALOG_SetPropString(cat_handle,
														prog_handle,
														E_XCATALOG_PROP_FILE_NAME,
														(XUCHAR*)file_name);
		}



		if (XSTATUS_OK == stat) 	  /*Set Service Name*/
		{
			stat = XCATALOG_SetPropString(cat_handle,
		  										   prog_handle,
													E_XCATALOG_PROP_CHANNEL_NAME,
													(XUCHAR*)service_name);
      }
		if (XSTATUS_OK == stat) 			  /*Set event descriptor*/
		{

			stat = XCATALOG_SetPropString(cat_handle,
													prog_handle,
													E_XCATALOG_PROP_EXT_EVENT_DESCR,
													(XUCHAR*)"Dummy Event for Full Disk Testing");

		}
		if (XSTATUS_OK == stat) 		/*Set Size in KB. size of last to all of them */
		{
			stat = XCATALOG_SetPropNumber(cat_handle,
													prog_handle,
													E_XCATALOG_PROP_PROGRAM_SIZE_KB,
													(XULONG)((*recording_size) * 1024));
		}

		if (XSTATUS_OK == stat) /*Set Event Name */
		{
		   /*Set Event Name*/
		   sprintf(event_name,"%2s%d",event_prefix,record_index);
		   stat = XCATALOG_SetPropString(cat_handle,
		  									      prog_handle,
												   E_XCATALOG_PROP_EVENT_NAME,
												   (XUCHAR*)event_name);

      }
		/*Set Quoata */
      if (XSTATUS_OK == stat)
      {
	      stat = XCATALOG_SetPropNumber(cat_handle,
			 								      prog_handle,
											      E_XCATALOG_PROP_DISK_QUOTA_ID,
											      (XULONG)quota_id);
      }


		if (XSTATUS_OK == stat) 	  /*Set available Info*/
		{
		   stat = XCATALOG_SetPropBool(cat_handle,
			 								    prog_handle,
											    E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE,
											    XTRUE);
      }

		if (XSTATUS_OK == stat) /*Set Event Status*/
		{
		   /*Avoid situation of start record */
			event_status = ((E_XEVENT_STAT_RECORD == event_status)||(E_XEVENT_STAT_RECORDING == event_status)) ? E_XEVENT_STAT_RECORDED : event_status;
			stat = XCATALOG_SetPropNumber(cat_handle,
													prog_handle,
													E_XCATALOG_PROP_EVENT_STATUS,
													event_status);
      }

		if (XSTATUS_OK == stat)
			stat = XCATALOG_SetPropNumber ( cat_handle, prog_handle, E_XCATALOG_PROP_PLANNER_VISIBILITY, E_XPLANNER_VISIBILITY_RECORD_START);

		if (XSTATUS_OK == stat)
			stat = XCATALOG_SetPropNumber ( cat_handle, prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, F_XPLANNER_FLAGS_SHOWINGS | F_XPLANNER_FLAGS_SCHEDULE_HISTORY);


		if (XSTATUS_OK == stat) /* Finish process */
		{
		   stat = XCATALOG_FinishProcess (cat_handle,prog_handle,XTRUE);
		}

		if (XSTATUS_OK == stat)/*set manual record to false after finish process */
		{
	      stat = XCATALOG_GetPropNumber (cat_handle,
			  										 prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY,
													 (XULONG *) & ext_flags);
	      if (XSTATUS_OK == stat)
	      {
		      EXT_FLAGS_CLR_MANUAL_REC(ext_flags);
		      stat = CATALOG_SetPropNumberInternal (cat_handle,
				   											  prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY,
					   										  (XULONG)ext_flags, XTRUE);
	      }
      }

			XDEBUG_HIGH_REPORT_5(0u,"Added To Catalog:Event %s , File Name %s , File Size %u , Duration = %u ,Quota = %u  \n",
						    event_name, file_name , *recording_size , duration , quota_id );
			/*get next recording time*/
		current_time = TDATE_Add(current_time, (duration));/* duration is in ms x10 time between two events */

   }

#endif
	return CATALOG_DEBUG_RETURN (stat);

}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_Run(void)
{
    XDEBUG_DEFINE_FUNC(CATALOG_Run)

    XSTATUS stat = X_OK; /*function status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
	XUCHAR currentVersion, prevVersion;
	XBOOL	is_changed;
    sortFUNC timeSort;
	filterFUNC pscFilter;
	XCATHANDLE catalog_handle;
	XCATHANDLE psc_catalog_handle;


	XDEBUG_APIENTER_0(0u, "(void)");

    if (stat == X_OK) {
        stat = APPFUNC_GetSortByType(E_XSORT_TIME_EXTENDED, &timeSort);
    }

	if (stat == X_OK) {
/*    In order to fix the XQuota issue in PDL CQ32411, we restored the older filter NONE instead
      of BROADCAST. We will check that it does not cause any problem in XTV.
		stat = APPFUNC_GetFilterByType(E_XFILTER_BROADCAST, &pscFilter);
*/
		stat = APPFUNC_GetFilterByType(E_XFILTER_NONE, &pscFilter);
	}

	if (stat == X_OK) {
	    	stat = XINFO_ClientAdd(&Xcatalog_Xinfo_Client);
		/* XCATALOG_Lock () using this variable. so it should be enabled here*/
		XCatalogIsActive  = XTRUE;
    }

    /* Open internal catalog handle */
	if (stat == X_OK){
		stat = CATALOG_OpenInternalCatalog (&catalog_handle,
		XNULL, timeSort, (XUCHAR *) CATALOG_INTERNAL_HANDLE_NAME);
	}

	if (stat == X_OK){
		Catalog_internal_handle = catalog_handle;
	}


	/* Open PSC catalog handle */
	if (stat == X_OK){
        stat = CATALOG_OpenPSCCatalog (&psc_catalog_handle,
			pscFilter, timeSort, (XUCHAR *) "PSC");
	}

	if (stat == X_OK){
		Psc_catalog_handle = psc_catalog_handle;
	}

	if (stat == X_OK)
	{
		stat = XCATALOG_SEARCH_Run();
	}

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (catalog_handle);
        stat = cat_lock_stat;
    }

	/* Initialize catalog plugins */
    if (stat == X_OK) {
		stat = CTLG_PLUGINS_Init();
	}

    XDEBUG_ERROR_1(0u,"=========CATALOG_RUN==============stat:0x%x\n", stat);

	if (stat == X_OK)
	{
		stat = XSETUP_IsXTVVersionChanged( &currentVersion, &prevVersion, &is_changed );
	}
	if( ( stat == X_OK ) && ( XTRUE == is_changed ) )
	{
		stat = CATALOG_UpdateVersion(currentVersion, prevVersion, XFALSE);
		if (stat == X_OK)
		{
			stat = APPFUNC_UpdateProjectVersion(currentVersion, prevVersion);
		}
	}
#ifdef RECORD_EXTENSIONS
	if (stat == X_OK)
        stat = CATALOG_SynchronizeTimesInternal(catalog_handle);
#endif

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)

        cat_lock_stat = XCATALOG_Unlock (
			catalog_handle);

    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /*init error is a fatal error */
    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XSTRING)"CATALOG_Run");
    }

    /* Display debug*/
    CATALOG_DEBUG_Run();

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_TimeArrived(void)
{
    XDEBUG_DEFINE_FUNC(CATALOG_TimeArrived)

    XSTATUS stat = X_OK; /*function status*/

#ifndef XTVSER_FEATURE_POWER_FAILURE_RECOVERY

    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/

	XDEBUG_APIENTER_0(0u, "(void)");

    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle (&cat_handle);
    }
    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /*delete or finalize non-closed items*/
    if (stat == X_OK)
        stat = CATALOG_setRecordFailItems (cat_handle);

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;
#endif /* XTVSER_FEATURE_POWER_FAILURE_RECOVERY */

    CATALOG_DEBUG_Run();

#ifdef CATALOG_TEST
	Catalog_test(1);
#endif /* CATALOG_TEST */

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_DeleteCleanup (void)
{
	XDEBUG_DEFINE_FUNC(CATALOG_DeleteCleanup)

	XHISTORY_STATE history_state;
	XCATHANDLE	cat_handle;
	XBOOL		is_lock = XFALSE;
    int			size;							/* num of items in catalog */
    int			i;								/* index in catalog */
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;	/*program handel*/
    XPROGRAM_ID	prog_id; /*prog_id of program*/
	XBOOL		is_legal;						/* is program legal */
	XSTATUS		stat;							/* function status */
	XSTATUS		temp_stat = XSTATUS_OK;

	XDEBUG_APIENTER_0(0u, "(void)");

	stat = CATALOG_GetInternalHandle(&cat_handle);				XERR_GO(stat == XSTATUS_OK);
	LOCK_XCATALOG(stat, cat_handle, is_lock);					XERR_GO(stat == XSTATUS_OK);

    /* Clear left over review buffer files and catalog items. */
	stat = XCATALOG_GetNumItems(cat_handle, (XULONG*)&size);	XERR_GO(stat == XSTATUS_OK);

	for (i = 0; i < size; i++)
	{	/*pass on all programs and do cleanup for each program. */
		stat = XCATALOG_GetItem(cat_handle, &prog_handle, i);				XERR_GO(stat == X_OK);
		stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);	XERR_GO(stat == X_OK);
		stat = CATALOG_IsLegalItem(cat_handle, prog_handle, &is_legal);		XERR_GO(stat == X_OK);

		/*	If entry is not legal, call CATALOG_actualDelete directly without further properties check
			because entry should be completely ignored.
			Also deals with CIMP events, delete CIMP events if they are TEMP or to be deleted.
			CIMP items are dealt with separately because we don't want them to get DSAT-deletion logic.
			TBD:  Fragment DSAT logic into smaller, more understandable functions */
		if (is_legal == XFALSE)
		{
			XDEBUG_WARNING_2( 0u, "Delete illegal item [id:%d, handle:%d]", prog_id, prog_handle);
			stat = CATALOG_actualDelete(cat_handle, prog_handle, 0);		XERR_GO(stat == X_OK);
			stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);		XERR_GO(stat == X_OK);
			prog_handle = XPROGHANDLE_ILLEGAL;
			continue; /* continue to next item */
		}

		stat = CATALOG_CleanupInitializedProps(cat_handle, prog_handle);								XERR_GO(stat == X_OK);

		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_HISTORY_STATE, (XULONG*)&history_state);
		XERR_GO(stat == X_OK);

		if (history_state == E_XHISTORY_STATE_SAVING)
		{	/* should finish the content deletion process */
			XDEBUG_HIGH_REPORT_1(0u, "[%d] Delete prog because it's E_XHISTORY_STATE_SAVING", prog_id);
			stat = CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle,
													E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_DELETE_CONTENT);
			XERR_GO(stat == X_OK);
		}

		if (prog_handle != XPROGHANDLE_ILLEGAL)
		{	/* free program handle if needed */
			stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);	XERR_GO(stat == XSTATUS_OK);
			prog_handle = XPROGHANDLE_ILLEGAL;
		}
	} /*for*/

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
	/*Added by Rahul to optimize refresh call*/
	stat = CATALOG_CommitItem(cat_handle, prog_handle, E_COMMIT_ADD);
    XDEBUG_HIGH_REPORT_0(0u,"Calling it from CATALOG_CleanupInitializedProps");
#endif

 	XDEBUG_EXIT_POINT;
	if (prog_handle != XPROGHANDLE_ILLEGAL)
	{	/* free program handle if needed */
		temp_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
		stat = (stat == XSTATUS_OK) ? temp_stat : stat;
	}

	UNLOCK_XCATALOG(temp_stat, cat_handle, is_lock);		/* unlock catalog */
	stat = (stat == XSTATUS_OK) ? temp_stat : stat;

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_DeleteFailedAndHideEventsFile (void)
{
    XDEBUG_DEFINE_FUNC(CATALOG_DeleteFailedAndHideEventsFile)

    int size = 0;					/*num of items in catalog*/
    int i = 0;						/*index in catalog*/
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle;	/*program handel*/
    XPROGRAM_ID	prog_id; /*prog_id of program*/
    XBOOL is_reviewBuffer = XFALSE;		/*is program marked as Review Buffer*/
    XBOOL	pbSaveRequested = XFALSE;
    XUCHAR updates = UPDATE_DEFAULT;		/*updates*/
 	XBOOL is_update_initialized = XFALSE;	/*is program should have been deleted*/
    XBOOL is_to_del = XFALSE;				/*is program should have been deleted*/
    XBOOL is_temp = XFALSE;				/*is program temporary*/
    XSTATUS stat = X_OK;			/*function status*/
    XSTATUS handle_stat = X_ERROR; /*program handle status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XSTATUS change_stat = X_ERROR; /*changing in a loop stat*/
    XUCHAR file_name[XFILE_NAME_MAX_LEN];
	XBOOL	b_isExFileInUse=XFALSE;
	XBOOL	isFileExist=XTRUE;
    XBOOL   is_hide=XFALSE;
	XBOOL	is_disappeared=XFALSE;

	XDEBUG_APIENTER_0(0u, "(void)");

	stat = CATALOG_GetInternalHandle(&cat_handle);

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /* Clear left over review buffer files and catalog items. */
    if (stat == X_OK) {
        stat = RB_CleanReviewBufferFilesAndItems(cat_handle);   /* NEW_RB */
    }

    /*get num items*/
    if (stat == X_OK)

        stat = XCATALOG_GetNumItems (cat_handle,
			(XULONG *) & size);

    /*pass on all programs and do cleanup for each program. */
    if (stat == X_OK) {
        for (i = 0;i < size;i++) {
            /*get program handle*/
            if (stat == X_OK) {

                handle_stat = XCATALOG_GetItem (
					cat_handle, &prog_handle, i);

                stat = handle_stat;
            }
            /*mika added:25/07/01 for all program set play status to none*/
            if (stat == X_OK)
                stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING, XFALSE, XTRUE);

            if (stat == X_OK)

                stat = XCATALOG_GetProgramId (
					cat_handle, prog_handle, &prog_id);

            if (stat == X_OK)

                stat = CATALOG_IsReviewBufferItem (
					cat_handle, prog_handle, &is_reviewBuffer);  /* RB_SAVE */

            if (stat == X_OK)

                stat = CATALOG_IsSavedOrSaveingItemFromRB (cat_handle,
					prog_handle, &pbSaveRequested);

            if (stat == X_OK)

                stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hide);

            if (stat == X_OK)

                stat = CATALOG_IsDisappearedItem (cat_handle, prog_handle, &is_disappeared);

            if (stat == X_OK)
				stat = XCATALOG_IsPropInitialized (cat_handle, prog_handle,
					(XUCHAR)E_XCATALOG_PROP_UPDATES_TEMPORARY, &is_update_initialized);

            if (stat == X_OK)
                stat = XCATALOG_GetPropNumber (cat_handle,
					prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, (XULONG *) & updates);

            if (stat == X_OK) {
                is_to_del = (XBOOL)UPDATE_IS_DEL(updates);
            }
            if (stat == X_OK) {
                is_temp = (XBOOL)UPDATE_IS_TEMP (updates);
            }
            /* if program was set as cancel - remove cancel flag. */
            if (stat == X_OK) {
                if (UPDATE_IS_CANCEL(updates)) {
                    UPDATE_CLR_CANCEL(updates);

                    stat = CATALOG_SetPropNumberInternal (
						cat_handle, prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, updates, XTRUE);

                }
            }

            if ((stat == X_OK) && (is_to_del == XFALSE) && (is_temp == XFALSE) && (is_reviewBuffer == XFALSE)) {

                if ((stat == X_OK) && (EVENT_IsFailed (
                    cat_handle, prog_handle) == XTRUE)) {

                    stat = XCATALOG_GetPropString (cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name);

                    if (strncmp((char *)file_name,"",PSC_MAX_FILE_NAME) && (stat == X_OK)){
                        stat = PVR_IsFileExist(cat_handle, prog_handle, XDURATION_MAX, &isFileExist);
                        if (isFileExist == XTRUE){
                            stat = CATALOG_IsFileNameInCatalog(cat_handle, prog_id, file_name, &b_isExFileInUse);
                            if ((stat == X_OK) && (b_isExFileInUse == XFALSE)){
                                stat = CTLG_WL_DeleteFile(file_name);
                                stat = X_OK;  /* Ignore Deletion error */
                            }
                        }
                    }
                }
            }

            if ((stat == X_OK) && (is_hide == XTRUE || is_disappeared == XTRUE)) {

                stat = XCATALOG_GetPropString (cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name);

                if (strncmp((char *)file_name,"",PSC_MAX_FILE_NAME) && (stat == X_OK)){
                    stat = PVR_IsFileExist(cat_handle, prog_handle, XDURATION_MAX, &isFileExist);
                    if (isFileExist == XTRUE){
                        stat = CATALOG_IsFileNameInViewedCatalog(cat_handle, prog_id, file_name, &b_isExFileInUse);
                        if ((stat == X_OK) && (b_isExFileInUse==XFALSE)){
                            stat = CTLG_WL_DeleteFile(file_name);
                            XDEBUG_HIGH_REPORT_3(0u,"CATALOG_DeleteFailedAndHideEventsFile Delete hide or disappeared entry file %s, ProgId=%d, stat=%d\n", file_name, prog_id, stat);
                            stat = X_OK;  /* Ignore Deletion error */
                           }
                    }
                }
            }

            /*free program handle*/
            if (handle_stat == X_OK)

                handle_stat = XCATALOG_FreeProgramHandle (
					cat_handle, prog_handle);

            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;
        } /*for*/
    } /*if lock*/
    /*set change loop flag to off */
    if (stat == X_OK)
        stat = CATALOG_ChangeLoopCommit (cat_handle);
    if (stat == E_PSC_TIME_NOT_AVAILABLE) {
        /*since this function is only called in init time, it isn't an error*/
        stat = X_OK;
    }
    if (change_stat == X_OK) {
        change_stat = CATALOG_SetChangesLoop (XFALSE);
        if ((change_stat != X_OK) && (stat == X_OK))
            stat = change_stat;
    }
    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetChangesLoop (XBOOL is_loop)
{
    XDEBUG_DEFINE_FUNC(CATALOG_SetChangesLoop)

    XSTATUS stat = X_OK;

    PscChangingLoop = is_loop;

    return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsChangesLoop (XBOOL *is_loop)
{
    XDEBUG_DEFINE_FUNC(CATALOG_IsChangesLoop)

    XSTATUS stat = X_OK;

    *is_loop = PscChangingLoop;

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_ChangeLoopCommit (XCATHANDLE cat_handle)
{
    XDEBUG_DEFINE_FUNC(CATALOG_ChangeLoopCommit)

    XSTATUS stat = X_OK;
    XBOOL is_loop = XFALSE;

    if (stat == X_OK) {
        stat = CATALOG_IsChangesLoop(&is_loop);
    }
    if ((stat == X_OK) && (is_loop)) {
        stat = CATALOG_WriteToDisk (cat_handle);
    }
    if ((stat == X_OK) && (is_loop)) {
        stat = SCHEDULER_Update ();
    }
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_CommitItem (XCATHANDLE cat_handle,
                                    XPROGHANDLE prog_handle,
                                    E_COMMIT_TYPE change)
{
    XDEBUG_DEFINE_FUNC(CATALOG_CommitItem)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_APIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, E_COMMIT_TYPE:%d )", cat_handle, prog_handle, change);

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = XINFO_Clever_Refresh (cat_handle, prog_handle, (XCHAR) change);
    }

    XDEBUG_HIGH_REPORT_3(0u,"###################  (clever refresh):cat_handle:[0x%x],action[%d] stat[0x%x]\n",
		cat_handle, change, stat);

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetInternalHandle (XCATHANDLE *cat_handle _out_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetInternalHandle)

	XSTATUS stat;

	stat = X_OK;

	if (Catalog_internal_handle != XCATHANDLE_ILLEGAL) {

		*cat_handle = Catalog_internal_handle;

	}
	else {
		stat = E_CATALOG_NULL_POINTER;
	}

	return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsInternalHandle (XCATHANDLE cat_handle _in_, XBOOL* is_interanl _out_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsInternalHandle)

	if (cat_handle  == Catalog_internal_handle) {

		*is_interanl = XTRUE;
	}
	else {
		*is_interanl = XFALSE;
	}

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetHandle (XCATHANDLE *cat_handle _out_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetHandle)

	XSTATUS stat;

	stat = X_OK;

	if (Psc_catalog_handle != XCATHANDLE_ILLEGAL) {
		*cat_handle = Psc_catalog_handle;
	}
	else {
		stat = E_CATALOG_NULL_POINTER;
	}

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_deleteRecordFile (XCATHANDLE cat_handle _in_ ,
										  XPROGHANDLE prog_handle _in_,
										  XBOOL			ignoreRB)
{
    XDEBUG_DEFINE_FUNC(CATALOG_deleteRecordFile)

    XUCHAR			file_name [XFILE_NAME_MAX_LEN];
    XSTATUS			stat = X_OK; /*function status*/
    XBOOL			is_RB = XFALSE;
    XBOOL			b_isFileInUse = XFALSE;
	XPROGRAM_ID		prog_id = XPROGRAM_ID_ILLEGAL;
	XCONNECTION     usedXconn=XCONNECTION_INVALID;
	RB_HANDLE		rbHandle=RB_HANDLE_ILLEGAL;
	PSC_RCM_JOB_HANDLE job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;

	XDEBUG_APIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, XBOOL:%d)",
		cat_handle, prog_handle, ignoreRB);

    stat = CATALOG_GetProgramFileName (cat_handle,  prog_handle, file_name);
    if (stat == X_OK) {
        stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id) ;
    }

    /*we might need to check here if file exist at all, and only then delete*/

    if (stat == X_OK) {
        stat = CATALOG_IsReviewBufferItem(cat_handle, prog_handle, &is_RB) ;
    }

    if ((stat == X_OK) && (is_RB==XFALSE || ignoreRB==XTRUE)) {

    	if (stat == X_OK) {
			stat = PVR_isFileUsedByXcon(XCONNECTION_INVALID, file_name,&b_isFileInUse,&usedXconn);
			if (stat == X_OK && b_isFileInUse==XTRUE){
				stat=RB_FindByXconn(usedXconn,&rbHandle);
			if (stat==RB_ERR_NOT_FOUND) {
                XDEBUG_HIGH_REPORT_0 (0u, "!! RbHandle not found \n");
                stat=X_OK;
            }
				if (rbHandle==RB_HANDLE_ILLEGAL)
					b_isFileInUse=XFALSE;
			}
		}
    	if (stat == X_OK && (b_isFileInUse == XFALSE || ignoreRB==XTRUE)) {
        	stat = CTLG_WL_DeleteFile(file_name);
			/* since the file is deleted the offset should be initilized*/
			if (stat == X_OK) {
				stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_START_OFFSET,
					(XULONG) XDURATION_MAX, XTRUE);
			}
			if (stat == X_OK) {
				stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_END_OFFSET,
					(XULONG) XDURATION_MAX, XTRUE);
			}
			if (stat == X_OK) {
				stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_START_OFFSET,
					(XULONG) XDURATION_MAX, XTRUE);
			}
			if (stat == X_OK) {
				stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_END_OFFSET,
					(XULONG) XDURATION_MAX, XTRUE);
			}
        	if (stat == X_OK) {
            	stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RB_RECORD_START_POSITION, (XULONG) XDURATION_MAX,
														XTRUE);
        	}

			if (stat == X_OK) {
				stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,
					(XULONG) 0, XTRUE);
			}
			XDEBUG_HIGH_REPORT_2(0u,"initialized offsets for prog_handle  = %d,stat = %d",prog_handle,stat);
		}
		if (stat == X_OK) {
            stat = CATALOG_SetPropStringInternal (cat_handle, prog_handle,
				E_XCATALOG_PROP_FILE_NAME,	(XUCHAR *)"", XTRUE);
		}
		/* release the disk space occupied by this job */
		if (stat == X_OK) {
        	stat = PSC_RCM_FindRecordJobByProgId(prog_id, &job_handle);
			if (stat == X_OK) {
				stat = PSC_RCM_ReleaseDisk(job_handle);
            } else if (stat == PSC_RCM_ERR_NOT_FOUND) {
                stat = X_OK;
            }
		}
    }
	/* ignore the case that there is no file to delete */
	if (stat == XCATALOG_ERR_FILE_DOESNT_EXIST) {
		stat = X_OK;
	}

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
/* SARA_: perhaps we could add this to xinfo */
PUBFUNC XSTATUS CATALOG_GetSize (XCATHANDLE cat_handle _in_,
								 XULONG *num _out_)
{
    XDEBUG_DEFINE_FUNC(CATALOG_GetSize)

    XSTATUS stat = X_OK;
    /*!!!!DEBUG: needs in real , to call size*/
    XCATHANDLE cat_handle2 = XCATHANDLE_ILLEGAL;

	XDEBUG_APIENTER_1(0u, "(XCATHANDLE:0x%x)", cat_handle);

    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle (&cat_handle2);
    }
    if (stat == X_OK)
        stat = XCATALOG_GetNumItems (cat_handle2, num);

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle%x,num:%d\n", cat_handle, *num);

	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d, XULONG*:%d)", stat, *num);

    return CATALOG_DEBUG_RETURN (stat);

}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_WriteToDisk (XCATHANDLE cat_handle _in_ )
{
    XDEBUG_DEFINE_FUNC(CATALOG_WriteToDisk)

    XSTATUS stat = X_OK; /*function status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK)
        stat = XINFO_Disk_Write (cat_handle);

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /*FOR QC*/
    XDEBUG_HIGH_REPORT_2(0u,"Catalog written to disk:chandle:%x,status:0x%x\n",
		cat_handle, stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_AdjustManualRecordItemsTimeZone(XDURATION dst)
{
    XDEBUG_DEFINE_FUNC(CATALOG_AdjustManualRecordItemsTimeZone)

    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;/*program handel*/
    XTIME	strt_time = XTIME_NULL;		/*program start time*/
    XSTATUS	stat = X_OK;				/*function status*/
    XSTATUS	handle_stat = X_ERROR;		/*program handle status*/
    XSTATUS	cat_lock_stat = X_ERROR;	/*catalog lock*/
    XBOOL	is_change = XFALSE;			/*is scheduler update is needed*/

	/*was linked program booked because it is linked*/
    XUCHAR	is_added_as_linked = XFALSE;

    int size = 0;						/*num of items in catalog*/
    int i = 0;							/*index in catalog*/

    /*open catalog and look for program*/
    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle(&cat_handle);
    }


    /*catalog lock*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }
    /*get num items*/
    if (stat == X_OK)

        stat = XCATALOG_GetNumItems (cat_handle,
			(XULONG *) & size);

    if (stat == X_OK) {
        for (i = 0;i < size;i++) {

            /*get program handle*/
            handle_stat = XCATALOG_GetItem (cat_handle,
				&prog_handle, i);

            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;

            if (CATALOG_IsManualRecordItem(
				cat_handle, prog_handle) &&
                EVENT_IsRecord(cat_handle, prog_handle)) {

                if (stat == X_OK) {

                    stat = XCATALOG_GetPropNumber (
						cat_handle, prog_handle, E_XCATALOG_PROP_ADDED_AS_LINKED,
						(XULONG *) & is_added_as_linked);

                }

                if (is_added_as_linked) {
                    /*get time properties*/
                    if (stat == X_OK) {
                        strt_time.milli = 0;

						/* not E_XCATALOG_PROP_START_TIME_EXTENDED */
                        stat = XCATALOG_GetPropNumber (
							cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME,
							(XULONG *) & (strt_time.time));

                    } /*time*/

                    strt_time = TDATE_Add(strt_time, dst);

                    if (stat == X_OK)
					{
						/* after setting E_XCATALOG_PROP_START_TIME,
						E_XCATALOG_PROP_START_TIME_EXTENDED will be updated automatically */
                        stat = CATALOG_SetPropNumberInternal (cat_handle,
							prog_handle, E_XCATALOG_PROP_START_TIME, (XULONG) strt_time.time, XTRUE);

                        is_change = XTRUE;
                    }
                }
            }
            /*increase counter*/
            /*free program handle*/
            if (handle_stat == X_OK)

                handle_stat = XCATALOG_FreeProgramHandle (
					cat_handle, prog_handle);

            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;
        } /*for*/

        if ((is_change == XTRUE) && (stat == X_OK)) {
            stat = SCHEDULER_Update();
        }

    } /*if lock*/

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsPscCatalog(XCATHANDLE cat_handle,
									 XBOOL *is_psc)
{
    XDEBUG_DEFINE_FUNC(CATALOG_IsPscCatalog)

    XSTATUS stat = X_OK;
    XCLIENT_ID clientID = XCLIENT_ILLEGAL_ID;
    XCLIENT_ID pscClientID = XCLIENT_ILLEGAL_ID;

    stat = XCATALOG_GetClient(cat_handle, &clientID);
    if (stat == X_OK)
	{
        stat = XCLIENT_FindByName ((XUCHAR *)PSC_XCLIENT_NAME, &pscClientID);
    }
    if (pscClientID != clientID)
	{
        *is_psc = XFALSE;
    }
    else
	{
        *is_psc = XTRUE;
    }

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_GetIsBookingDisabled(void)
{
    XDEBUG_DEFINE_FUNC(CATALOG_GetIsBookingDisabled)

    return IsBookingDisabled;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetIsBookingDisabled(XBOOL new_value)
{
    XDEBUG_DEFINE_FUNC(CATALOG_SetIsBookingDisabled)

    XSTATUS stat = X_OK;

    IsBookingDisabled = new_value;
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS Catalog_DeleteGroupMembers(_in_ XCATHANDLE cat_handle,
										   _in_ XPROGHANDLE prog_handle)

{
	XDEBUG_DEFINE_FUNC(Catalog_DeleteGroupMembers)

	XSTATUS stat = X_OK;
	XSTATUS cat_stat = X_OK; /* store status of XCATALOG_Open, in order to close if opened at the end of function */
	XCATHANDLE group_cat_handle = XCATHANDLE_ILLEGAL;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
	filterFUNC groupFilterFunc;

	/* search on Catalog internal view to find group memebers.
		This action can also be done by opening a view with E_XFILTER_GROUP_MEMBERS filter and XCATALOG_DeleteAll.
		Due to the overhead of opening a new view, it's implemented this way. */

	if (stat == X_OK) {
		stat = APPFUNC_GetFilterByType(E_XFILTER_GROUP_MEMBERS,&groupFilterFunc);
	}
	/* open a internal Catalog view */
	if ((stat == X_OK) && (cat_stat == X_OK)) {
		cat_stat = CATALOG_OpenInternalCatalog (&group_cat_handle,groupFilterFunc, XNULL,
			(unsigned char*)"CTLG_DELETE_GROUP");
	}
	if ((stat == X_OK) && (cat_stat != X_OK)){
		stat = cat_stat;
	}

	/* get program_id of input program */
	if (stat == X_OK){
		stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) &prog_id);
	}
	/* set filter data to the program_id of input program */
	stat = XCATALOG_SetFilterData(group_cat_handle,(XULONG)prog_id);
	/* delete all events on view */
	if (stat == X_OK) {
		stat = XCATALOG_DeleteAll(group_cat_handle);
	}
	//TBD- maybe we need to accept more status here.
	/* close the Catalog view, if it's opened */
	if (cat_stat == X_OK) {
		cat_stat = XCATALOG_Close(group_cat_handle);
	}
	if ((stat == X_OK) && (cat_stat != X_OK)){
		stat = cat_stat;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_ConvertDestLocatorToDestId(_in_ XLOCATOR *pFgDestLocator,
													_out_ XULONG  *pFgDestId)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_ConvertDestLocatorToDestId)

    XSTATUS stat = X_OK;
    XSTATUS	cat_lock_stat = X_ERROR;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XBOOL	found = XFALSE;
	int		i = 0;

    *pFgDestId = XPVR_DEST_ID_ILLEGAL;

//TBD- why we lock the Catalog here??
    /* lock catalog: */
    stat = CATALOG_GetInternalHandle(&cat_handle);
    if (stat == X_OK)
        stat = cat_lock_stat = XCATALOG_Lock(cat_handle);

    if (stat == X_OK){
#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
        for (i = 0 ; i < XPVR_MAX_DESTINATIONS ; i++)
#else
        for(i = 0 ; i < XPVR_MAX_CONTEXTS ; i++)
#endif
       {
            stat = XMW_LOCATOR_IsSame (pFgDestLocator, &(ctlgFgRecordingDestLocators[i]), &found);
            if (stat==X_OK && found==XTRUE){
                *pFgDestId = i;
                break;
            }
        }
    }

    if (stat == X_OK && *pFgDestId == XPVR_DEST_ID_ILLEGAL) {
        stat = XCATALOG_ERR_INVALID_PARAMS;
        XDEBUG_ASSERT_ZERO("NOT A FG dest locator !!!!");
    }

    /* unlock the catalog: */
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_ConvertDestIdToDestLocator(_in_  XULONG fgDestId,
													_out_ XLOCATOR *pFgDestLocator)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_ConvertDestIdToDestLocator)

    XSTATUS stat = X_OK;
    XSTATUS	cat_lock_stat = X_ERROR;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

//TBD- why we lock the Catalog here ??
    /* lock catalog: */
    stat = CATALOG_GetInternalHandle(&cat_handle);
    if (stat == X_OK)
        stat = cat_lock_stat = XCATALOG_Lock(cat_handle);

#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR 
    if (stat == X_OK) {

        if (fgDestId == XPVR_DEST_ID_ANY) {
            stat = XMW_LOCATOR_MakeNull(pFgDestLocator);
		}
        else if (fgDestId >= XPVR_MAX_DESTINATIONS) {
            stat = XCATALOG_ERR_INVALID_PARAMS;
            XDEBUG_ASSERT_ZERO("illegal FG dest id !!!!");
            XMW_LOCATOR_MakeNull(pFgDestLocator);
        } else {
             stat = XMW_LOCATOR_Copy(pFgDestLocator, &(ctlgFgRecordingDestLocators[fgDestId]));
        }
        }
#else
        if(stat == X_OK){
		if (fgDestId == XPVR_DEST_ID_ANY) {
            stat = XMW_LOCATOR_MakeNull(pFgDestLocator);
			}
       else if(fgDestId >= XPVR_MAX_CONTEXTS)
            {
             stat = XCATALOG_ERR_INVALID_PARAMS;
            XDEBUG_ASSERT_ZERO("illegal FG dest id !!!!");
            XMW_LOCATOR_MakeNull(pFgDestLocator);
            }
        else
            stat = XMW_LOCATOR_CONTEXT_Copy(pFgDestLocator, &(ctlgFgRecordingDestLocators[fgDestId]));
		}
#endif
    

    /* unlock the catalog: */
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SendMessage (XMSG *msg)
{
    XDEBUG_DEFINE_FUNC(CATALOG_SendMessage)

    XSTATUS stat;

    stat = X_OK;

    stat = XTV_SendMessage (msg);

    return CATALOG_DEBUG_RETURN (stat);
}

#ifndef XTVSER_FEATURE_POWER_FAILURE_RECOVERY
/*===========================================================================================
                  PRIVATE FUNCTIONS
===========================================================================================*/
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_setRecordFailItems (XCATHANDLE cat_handle)
/*!<
  \Description: deal with programs, which their recording was stopped
				in the middle
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_setRecordFailItems)

    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;	/*program handle*/
    XULONG i = 0, num = 0;	/*to pass on all catalog programs*/
	XBOOL is_strategy_record = XFALSE; /* is booking strategy is record*/
    E_INTERNAL_REC rec_stat = E_INTERNAL_REC_NONE;	/*recording status*/
    XSTATUS stat = X_OK;							/*function status*/
    XSTATUS handle_stat = X_ERROR;					/*program handle status*/
    XBOOL	is_reviewBuffer = XFALSE;
    XBOOL	pbSaveRequested = XFALSE;
    XBOOL isLive = XFALSE;
	XDURATION last_save_point = 0;
	XUCHAR rbId = RB_ID_ILLEGAL;
	XPVR_RB_HANDLE pvrRbHandle = XPVR_RB_HANDLE_ILLEGAL;

    stat = XCATALOG_GetNumItems(cat_handle, &num);

    XDEBUG_HIGH_REPORT_1(0u,"num:%d\n", num);

    if (stat == X_OK) {
        for (i = 0;i < num;i++) {

            /*get item*/
            handle_stat = XCATALOG_GetItem(cat_handle,
				&prog_handle, i);

            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;
            /*get item strategy*/
            if (stat == X_OK)

                stat = XCATALOG_GetPropNumber(
					cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
					(XULONG *) & rec_stat);

			if(stat == X_OK){
				stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &is_strategy_record);
			}

            if (stat == X_OK)

                stat = CATALOG_IsReviewBufferItem(
					cat_handle, prog_handle, &is_reviewBuffer);	/* RB_SAVE */

			if ((stat == X_OK) && (is_reviewBuffer == XTRUE)) {

				stat = RB_GetPropHandleID(
					cat_handle, prog_handle, &rbId);

				if (stat == X_OK)
					stat = RB_GetPvrRbHandleByRbId(rbId, &pvrRbHandle);
			}

            if (stat == X_OK)

                stat = CATALOG_IsSavedOrSaveingItemFromRB (cat_handle,
					prog_handle, &pbSaveRequested);

            if (stat == X_OK)

                stat = CATALOG_IsLiveItem(cat_handle,
					prog_handle, &isLive);

			if (stat == X_OK)
			{
                stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
					E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, (XULONG *) &last_save_point);
			}

			/*
			 * Dummy live events are no longer used! (see description of E_XEVENT_STAT_LIVE).
			 * Eventually, this code should be removed, as well as the call above to
			 * CATALOG_IsLiveItem, and the if statement below.
			 */
			XDEBUG_ASSERT(isLive==XFALSE);
            if (isLive) {

                XDEBUG_HIGH_REPORT_1(0u,"CDeleteInt prog_handle=%d \n",
					prog_handle);

				/*
				 * Not sure if this should really be CANCEL_SRB, we're not supposed
				 * to get here anyhow, because of the assert. In non-debug mode, however,
				 * we will end up here, so for that case we'll only CANCEL_SRB.
				 */
                CATALOG_CommitDeleteItemInternal(cat_handle,
					prog_handle, E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_CANCEL_SRB);
            }

            if (stat == X_OK) {

                if (EVENT_InRecordingState (cat_handle, prog_handle) == XTRUE ||
					(is_reviewBuffer == XTRUE && pbSaveRequested == XTRUE)) {	/* Msky3680 */

					/* reset the last viewing position to 0: */
					if (stat == X_OK)
						stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_LAST_POSITION, 0, XFALSE);

					/*if time passed , set as failed and delete file.  NOTE: this is for XTV_PHASE1- if we can play a file
					which was stopped in the middle , we can set status to partial recording, and we DON'T need to delete the file.*/
                    if ((EVENT_IsPast (cat_handle, prog_handle) == XTRUE) &&
						((EVENT_InActualRecordingState (cat_handle, prog_handle) == XTRUE) ||
							(EVENT_InRecordedState (cat_handle, prog_handle) == XTRUE)) &&
						(is_strategy_record == XTRUE)){
                        if (stat == X_OK)
							stat = CATALOG_SetIsReviewBuffer (cat_handle, prog_handle, XPVR_RB_HANDLE_ILLEGAL, XFALSE);
                        if (stat == X_OK)
                            stat = CATALOG_SetFailedEvent(cat_handle, prog_handle,
											E_REC_ERR_REASON_RECORD_NEVER_ENDED, E_XREC_REASON_POLICY_DEFAULT);

                        if (stat == X_OK && is_reviewBuffer == XTRUE &&	pbSaveRequested == XTRUE) /* Msky3680 */
                            stat = CATALOG_SetIsReviewBuffer (cat_handle, prog_handle, pvrRbHandle, XTRUE);
					}
                    /*if current continue-we still need to delete the file since it is corrupted*/
                    else {
						if (stat == X_OK && ((last_save_point > 0) ||
							(is_reviewBuffer == XTRUE && pbSaveRequested == XTRUE)))
						{
							/* this needs to be done before calling delete record file */
                            stat = CATALOG_SetIsReviewBuffer (cat_handle, prog_handle, XPVR_RB_HANDLE_ILLEGAL, XFALSE);

                            if (stat == X_OK)
                                stat = CATALOG_SetSaveRequestFromRB (cat_handle, prog_handle, XFALSE);

                        }
						if ((stat == X_OK) && (last_save_point > 0))
						{
							stat = CATALOG_SetFailedEvent(cat_handle, prog_handle,
								E_REC_ERR_REASON_RECORD_NEVER_ENDED, E_XREC_REASON_POLICY_DEFAULT);
						} else {

                    	if (stat == X_OK)
                            stat = CATALOG_deleteRecordFile (cat_handle, prog_handle, XFALSE);

						/* set power-down reason only if event was actually recording at the time of the crash */
						if ((stat == X_OK) && (EVENT_InActualRecordingState (cat_handle, prog_handle) == XTRUE)) {
							stat = CATALOG_UpdateRecReason(cat_handle, prog_handle,
								E_REC_ERR_REASON_RECORD_NEVER_ENDED, E_XREC_REASON_POLICY_DEFAULT, XFALSE);
						}

                    	if (stat == X_OK)
                            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
							    E_XCATALOG_PROP_RECORD_TIME, 0,	XFALSE);

                    	if (stat == X_OK)
                            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
							    E_XCATALOG_PROP_DURATION_REAL, 0, XFALSE);

                        if ((stat == X_OK) && (is_strategy_record == XTRUE))
                            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
							    E_XCATALOG_PROP_EVENT_STATUS,
								(XULONG) E_XEVENT_STAT_RECORD, XFALSE);

                        if ((stat == X_OK) && (is_strategy_record == XTRUE))
                            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
							    E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
								(XULONG) E_INTERNAL_REC_TO_RECORD, XTRUE);
                    }
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
						if (stat == X_OK && last_save_point>0) {
							//the event is a current event and is a SFRB that was toggle off delete the event, ignore errors
							CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle,
								E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);
						}
#endif
					}
                } /*if event is recording*/
            } /*if stat*/
            /*free program handle*/
            if (handle_stat == X_OK)

                handle_stat = XCATALOG_FreeProgramHandle (
					cat_handle, prog_handle);

            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;
        } /*for loop*/
    } /*if stat*/

    return stat;
}
#endif /*#ifndef XTVSER_FEATURE_POWER_FAILURE_RECOVERY */

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_IsFileInDB(_in_ XCHAR * disk_label,
								   _in_ XUCHAR * file_name,
								   _out_ XBOOL * is_file_in_db)
/*!<

  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsFileInDB)

    XSTATUS         stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XSTATUS         cat_lock_stat = X_ERROR;/*catalog lock status*/
	int 			Num_items_found = 0;
	XPROGHANDLE prog_handle [ XCATALOG_MAX_SAME_FILE_NAME_ITEMS ] = {XPROGHANDLE_ILLEGAL};

	*is_file_in_db = XFALSE;

	if (stat == X_OK) {
		stat = CATALOG_GetInternalHandle (&cat_handle);
	}

        if (stat == X_OK)
            cat_lock_stat = XCATALOG_Lock (cat_handle);
        if ((cat_lock_stat != X_OK) && (stat == X_OK))
			stat=cat_lock_stat;

	if (stat == X_OK)
	{
		stat = XCATALOG_FindByFileNameAll(cat_handle, file_name, &Num_items_found, prog_handle );
		if ( Num_items_found > 0) {
			*is_file_in_db = XTRUE;
		}
	}

        if (cat_lock_stat == X_OK)
            cat_lock_stat = XCATALOG_Unlock (cat_handle);
        if ((cat_lock_stat != X_OK) && (stat == X_OK))
			stat=cat_lock_stat;

	return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS CATALOG_getDefaultFG(_in_out_  XBOOKING_STRATEGY    *bookingStrategy)

/*!<
  \Description: Sets the defaults for background or foreground strategy.
  \Parameters:
	   bookingStrategy - booking strategy of event.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_getDefaultFG)

    XSTATUS stat = X_OK;

#ifdef XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE
	/* set the strategy to be BG by default in DD */
	STRATEGY_SET_BACKGROUND_RECORDING(*bookingStrategy);
#else
	/* set the strategy to be FG by default in 2SR */
	STRATEGY_SET_FOREGROUND_RECORDING(*bookingStrategy);
#endif

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC  XSTATUS CATALOG_IsLegalItem(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XBOOL* is_legal)
/*!<
	\Description: check if the item considered as legal entry in catalog
	\Parameters:
	\Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsLegalItem)

	XSTATUS		stat = X_OK;
    XPROGRAM_ID	prog_id; /*prog_id of program*/
	XULONG		valid_from_version = 0;
	XBOOL		is_legal_group = XFALSE;
	XPROGRAM_ID	group_program_id = XPROGRAM_ID_ILLEGAL;
	XBOOL       is_cimp_item_legal = XFALSE;
#ifdef E_XCATALOG_PROP_DELETE_ON_BOOTUP
	XBOOL delete_on_bootup = XFALSE;
#endif /*E_XCATALOG_PROP_DELETE_ON_BOOTUP*/
	*is_legal = XTRUE;

#ifdef XTVSER_FEATURE_NETWORK_QUOTA_REMOVAL
	XQUOTA_ID	quota_id = XQUOTA_ID_ILLEGAL;
	XULONG		quota_size = 0;
#endif /* XTVSER_FEATURE_NETWORK_QUOTA_REMOVAL */

	/* delete events with illegal program id (XPROGRAM_ID_ILLEGAL (0)).
	Don't check other status because assumes entry is corrupted  */

	if (stat == X_OK)
         stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);

    if((stat == X_OK) && (prog_id == XPROGRAM_ID_ILLEGAL) && (*is_legal == XTRUE)){
		*is_legal = XFALSE;
		XDEBUG_WARNING_1(0u,"prog_handle %d with prog_id 0 will be deleted \n",prog_handle);
    }


	/* If entry is not recognized on this XTV version it should be deleted
		i.e. entries which the value of the property
		E_XCATALOG_PROP_VALID_FROM_VERSION_NUMBER > current _version */
	if ((stat == X_OK) && (*is_legal == XTRUE)){
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
				E_XCATALOG_PROP_VALID_FROM_VERSION_NUMBER, &valid_from_version);
    }

	if ((stat == X_OK) && (valid_from_version > XTV_VERSION_NUMBER) && (*is_legal == XTRUE)){
		*is_legal = XFALSE;
		XDEBUG_WARNING_2(0u,"XTV version %d of prog_id = %d, is not legal on this version. Program will be deleted\n",
						valid_from_version,prog_id);
    }

	/* if an entry is associated by group_program_id to an entry that doesn't exists, it should be deleted */
	if ((stat == X_OK) && (*is_legal == XTRUE)){
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
				E_XCATALOG_PROP_GROUP_PROGRAM_ID, &group_program_id);
    }

	if ((stat == X_OK) && (*is_legal == XTRUE)){
		stat = CATALOG_IsLegalGroupProgramId(cat_handle, prog_handle, group_program_id, &is_legal_group);
    }

	if ((stat == X_OK) && (*is_legal == XTRUE) && (is_legal_group == XFALSE)){
		*is_legal = XFALSE;
		XDEBUG_WARNING_2(0u,"Group program_id %d of prog_id = %d, is not legal. Program will be deleted\n",
		group_program_id,prog_id);
	}
	
#ifdef XTVSER_FEATURE_NETWORK_QUOTA_REMOVAL
			if((stat == X_OK) && (*is_legal == XTRUE)) {
				stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID, (XULONG*) &quota_id);
			}
			if((stat == X_OK) && (quota_id == XQUOTA_ID_NETWORK)) {
				stat =	XQUOTA_GetMaxSizeInKB(quota_id ,&quota_size);
				XDEBUG_ASSERT(quota_size==0);
				*is_legal = XFALSE;
				XDEBUG_LOW_REPORT_1(0u,"prog_handle %d is part of network quota. Program will be deleted.",prog_handle);
			}
#endif /* XTVSER_FEATURE_NETWORK_QUOTA_REMOVAL */

	/* CIMP items are illegal if they are to be deleted or temp */
	if ((stat == X_OK) && (*is_legal == XTRUE)){
		stat = CATALOG_IsLegalCIMPItem(cat_handle, prog_handle,&is_cimp_item_legal);
	}

	if ((stat == X_OK) && (*is_legal == XTRUE) && (is_cimp_item_legal == XFALSE)){
		*is_legal = XFALSE;
	}

#ifdef E_XCATALOG_PROP_DELETE_ON_BOOTUP
	/* added for ON DEMAND UI, so that any events like PDL trailers
	  that are on the disk are deleted during the box bootup */
	if ((stat == X_OK) && (*is_legal == XTRUE))
	{
		/* if item is legal then check if delete_on_bootup property is set to true */
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_DELETE_ON_BOOTUP, &delete_on_bootup);
		if ((stat == X_OK) && (delete_on_bootup == XTRUE))
		{
			*is_legal = XFALSE;
		}
	}
#endif /*E_XCATALOG_PROP_DELETE_ON_BOOTUP*/
	/* this check is added for ON DEMAND UI, so that any events like PDL trailer
	  * that are on the disk are deleted during the box bootup (the PDL trailers are deleted by the
	  *  EPG itself, but a PDL trailer can remain on the disk if there was a power failure/box reboot
	  * before the EPG could delete the trailer) -see CQ272441
	  */
	if ((stat == X_OK) && (*is_legal == XTRUE))
	{
		/* if item is legal then check if delete_on_bootup property is set to true */
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_DELETE_ON_BOOTUP, &delete_on_bootup);
		if ((stat == X_OK) && (delete_on_bootup == XTRUE))
		{
			*is_legal = XFALSE;
		}
	}
	return stat;
}

PRVFUNC XSTATUS CATALOG_IsLegalCIMPItem(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XBOOL* is_legal)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsLegalCIMPItem)
	XSTATUS stat = X_OK;
	XBOOL isCIMP = XFALSE;
	XBOOL is_to_del = XFALSE;
	XBOOL is_temp = XFALSE;

	*is_legal = XTRUE;


	if (stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_DOWNLOAD_EVENT, &isCIMP);
	}

	/* CIMP items are illegal if they are set to be deleted*/
	if((stat == X_OK) && (isCIMP == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_DELETED, &is_to_del);
	}

	if ((stat == X_OK) && (isCIMP == XTRUE) && (is_to_del == XTRUE)){
		*is_legal = XFALSE;
		XDEBUG_WARNING_1(0u,"CIMP item: %d will be deleted because it was set to be deleted",prog_handle);
	}

	/* CIMP items are illegal if they are set to be temporary*/
	if((stat == X_OK) && (isCIMP == XTRUE) && ((*is_legal) == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
		E_XCATALOG_PROP_TEMP, &is_temp);
	}
	if ((stat == X_OK) && (isCIMP == XTRUE) && ((*is_legal) == XTRUE) && (is_temp == XTRUE)){
		*is_legal = XFALSE;
		XDEBUG_WARNING_1(0u,"CIMP item: %d will be deleted because it temporary",prog_handle);
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_CleanupInitializedProps(_in_ XCATHANDLE  cat_handle,
												_in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CleanupInitializedProps)

	XSTATUS	stat;
	XBOOL	is_update_init;

	stat = XCATALOG_IsPropInitialized(cat_handle, prog_handle, (XUCHAR)E_XCATALOG_PROP_UPDATES_TEMPORARY, &is_update_init);
	XERR_GO(stat == XSTATUS_OK);

	if (is_update_init == XFALSE)
	{
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, XFALSE,XFALSE);
		XERR_GO(stat == XSTATUS_OK);
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP, XFALSE,  XFALSE);
		XERR_GO(stat == XSTATUS_OK);
	}

	stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP_CLIENT_ID, (XULONG)XCLIENT_ILLEGAL_ID,XFALSE);
	XERR_GO(stat == XSTATUS_OK);

	stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_TEMP_BACKGROUND, XFALSE,  XFALSE);
	XERR_GO(stat == XSTATUS_OK);

	stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING, XFALSE,  XFALSE);
	XERR_GO(stat == XSTATUS_OK);

    /* In case RCM set this property to true, but did not actually delete the file */
    stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,  E_XCATALOG_PROP_CONFLICT_MARKED_DELETED, XFALSE,XFALSE);
	XERR_GO(stat == XSTATUS_OK);

	stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CANCEL, XFALSE,  XFALSE);
	XERR_GO(stat == XSTATUS_OK);

	stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED, XFALSE,XFALSE);
	XERR_GO(stat == XSTATUS_OK);

	stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RB_SIZE_COUNTED, XFALSE,  XFALSE);
	XERR_GO(stat == XSTATUS_OK);

	stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_RESUME, XFALSE,  XFALSE);
	XERR_GO(stat == XSTATUS_OK);
#ifdef XTVSER_CONFIG_PROJECT_MOR

	stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT,0,XFALSE);
	XERR_GO(stat == XSTATUS_OK);
	stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_LOCAL_PLAYBACK, XFALSE,  XFALSE);
	XERR_GO(stat == XSTATUS_OK);
#endif
    //stat = CATALOG_CommitItem(cat_handle, prog_handle, E_COMMIT_CHANGE_SORT);
    //stat = CATALOG_CommitItem(cat_handle, prog_handle, E_COMMIT_ADD);
    //XDEBUG_LOW_REPORT_0("Calling it from CATALOG_CleanupInitializedProps");
    //XERR_GO(stat == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return (stat);
}

#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
#define TEMP_SQLITE_CTLG_DB_PATH   "xtvfs://XCAT.db"
#else
	#define TEMP_SQLITE_CTLG_DB_PATH   "ext:///mnt/lnxpart/XCAT.db"
#endif

#define TEMP_TABLE_SQLITE_CTLG_DB_PATH  ":memory:"

PRVFUNC XSTATUS CATALOG_CreatePrimaryTable(int *sqlite_handle)
{

	SYSTEM_STATUS status = 0;
	char createTable[] = "CREATE TABLE IF NOT EXISTS INFO_PRIMARY( \
							PRG_ID          INTEGER ASC NOT NULL, \
							ROW_ID          INTEGER DEFAULT 0, \
							ST_TM          	INTEGER DEFAULT 0, \
							DURATION        INTEGER DEFAULT 2147483647, \
							ST_TM_EXN      	INTEGER DEFAULT 0, \
							EN_TM_EXN      	INTEGER DEFAULT 0, \
							DUR_REAL        INTEGER DEFAULT 0,\
							LCL_ST_TM       INTEGER DEFAULT 0,\
							LCL_REC_TM      INTEGER DEFAULT 0,\
							EV_STS          INTEGER DEFAULT 0,\
							PRG_SZ_KB       INTEGER DEFAULT 0,\
							PRIORITY        INTEGER DEFAULT 5,\
							DSK_QTA_ID      INTEGER DEFAULT 1,\
							SRGY_REC        INTEGER DEFAULT 0,\
							SRGY_RMD        INTEGER DEFAULT 0,\
							EV_NAME         VARCHAR(255) DEFAULT '',\
							SHOW_ITEM       INTEGER DEFAULT 1,\
							IS_TEMP         INTEGER DEFAULT 0,\
							IS_RB           INTEGER DEFAULT 0,\
							RATING          INTEGER DEFAULT 0,\
							GENRE           INTEGER DEFAULT 0,\
							SCD_INF_IS_IVLD INTEGER DEFAULT 0,\
							BKNG_TYP        INTEGER DEFAULT 0,\
							HSTRY_ST        INTEGER DEFAULT 0,\
							IS_EBL_GT_USE   INTEGER DEFAULT 1,\
							IS_EFRC_GT_ATO_MDE INTEGER DEFAULT 0, \
							SRGY_CIMP       INTEGER DEFAULT 0, \
							DSK_LBL         VARCHAR(255) DEFAULT '',\
							BKNG_CLNT_ID    INTEGER DEFAULT 0,\
							FILE_NAME       VARCHAR(255) DEFAULT '',\
							SCD_INF_AVL     INTEGER DEFAULT 0,\
							SCD_ST_OST      INTEGER DEFAULT 2147483647,\
							SCD_EN_OST      INTEGER DEFAULT 2147483647,\
							IS_CNCELD       INTEGER DEFAULT 0,\
							IS_MAN_REC      INTEGER DEFAULT 0,\
							SRGY_LINK       INTEGER DEFAULT 0,\
							SRGY_SRS        INTEGER DEFAULT 0,\
							ST_TM_EXND      INTEGER DEFAULT 0,\
							DUR_EXND        INTEGER DEFAULT 0,\
							PRNL_LCK        INTEGER DEFAULT 0,\
							RB_REC_ST_POS   INTEGER DEFAULT 2147483647,\
							REC_ST_RS_OST   INTEGER DEFAULT 2147483647,\
							REC_EN_RS_OST   INTEGER DEFAULT 2147483647,\
							REC_TM          INTEGER DEFAULT 0,\
							EIT_ST_OST      INTEGER DEFAULT 2147483647,\
							EIT_EN_OST      INTEGER DEFAULT 2147483647,\
							ACL_BD_ST_TM    INTEGER DEFAULT 0,\
							REC_ST_GT_OST   INTEGER DEFAULT 2147483647,\
							REC_EN_GT_OST   INTEGER DEFAULT 2147483647,\
							MW_LC_TAG       INTEGER DEFAULT 0,\
							MW_LC_EID       VARCHAR(20) DEFAULT '000000',\
							MW_LC_TL        VARCHAR(255) DEFAULT '000000000000000000',\
							KEEP            INTEGER DEFAULT 0,\
							FG_DEST_ID      INTEGER DEFAULT -1,\
							MAN_REC_FRQ     INTEGER DEFAULT 0,\
							CNT_PRTL_ST     INTEGER DEFAULT 0,\
							IS_FAILED       INTEGER DEFAULT 0,\
							IS_IPPV         INTEGER DEFAULT 0,\
							IS_OPPV         INTEGER DEFAULT 0,\
							UPDT_TEMP       INTEGER DEFAULT 0,\
							IS_IP_PRG_AST   INTEGER DEFAULT 0, \
							IS_DELETED	    INTEGER DEFAULT 0, \
							EXT_ST_TMP      INTEGER DEFAULT 0, \
							EXT_FLG_TMP     INTEGER DEFAULT 0, \
							IS_PLAYIN       INTEGER DEFAULT 0, \
							TMP_RX			INTEGER DEFAULT 0, \
							DLFLAG			INTEGER DEFAULT 0, \
							CP_IND         INTEGER DEFAULT 0,\
							IS_CPD         INTEGER DEFAULT 0,\
							IS_TPNG_ALWD   INTEGER DEFAULT 1,\
							EXT_EV_DSR     VARCHAR(255) DEFAULT '',\
							LGC_CHN        INTEGER DEFAULT 0,\
							INF_NM         VARCHAR(255) DEFAULT '',\
							FECM_ID        INTEGER DEFAULT 65535,\
							VDO_PLS_CDE    VARCHAR(255) DEFAULT '',\
							STR_ENC_TP     INTEGER DEFAULT 0,\
							STR_DEF_TP     INTEGER DEFAULT 0,\
							REC_LED_ON     INTEGER DEFAULT 1,\
							ATN_ON_FNSH_PRCS_FLS  INTEGER DEFAULT 0,\
							GRP_PRG_ID     INTEGER DEFAULT 0,\
							EPG_PRV_DT	    BLOB DEFAULT 0,\
							EXN_EV_INF     BLOB DEFAULT 0,\
							DEL_ON_BTUP    INTEGER DEFAULT 0,\
							EXN_EV_INF_LN  INTEGER DEFAULT 0,\
							IS_EPG_PRS_UPD INTEGER DEFAULT 0,\
							BKNG_TM	       INTEGER DEFAULT 0,\
							LANG_NM	 	   VARCHAR(255) DEFAULT 'eng',\
							NEW		 	   INTEGER DEFAULT 0,\
							CANCEL	       INTEGER DEFAULT 0,\
							LEAD_ID	       INTEGER DEFAULT 0,\
							IS_TMP_BG      INTEGER DEFAULT 0,\
							TMP_CLNT_ID    INTEGER DEFAULT -1,\
							DEL_SRGY       INTEGER DEFAULT 0,\
							IS_TB_RMVD     INTEGER DEFAULT 0,\
							NW_ID_TMP      INTEGER DEFAULT 0,\
							SRV_ID_TMP     INTEGER DEFAULT 0,\
							TNSPT_ID_TMP   INTEGER DEFAULT 0,\
							EXN_EV_INF_ADDN  BLOB DEFAULT 0,\
							CLNT_BITS      INTEGER DEFAULT 0,\
							RADIO_SRV      INTEGER DEFAULT 0,\
							VLD_FM_VER_NUM INTEGER DEFAULT 11,\
							IS_GRP_HDR     INTEGER DEFAULT 0,\
							IS_THMN_EXTS   INTEGER DEFAULT 0,\
							CFLT_MKD_HDN   INTEGER DEFAULT 0,\
							CFLT_INF_AVL   INTEGER DEFAULT 0,\
							CFLT_EXIST     INTEGER DEFAULT 0,\
							CFLT_BIT_TMP   INTEGER DEFAULT 0,\
							COPY           INTEGER DEFAULT 0,\
							IS_DLTD        INTEGER DEFAULT 0,\
							PRN_CHN_KY     INTEGER DEFAULT 0,\
							PLN_FLGS       INTEGER DEFAULT 16,\
							CFN_MKD_DLTD   INTEGER DEFAULT 0,\
							SGP_HDL_ID     INTEGER DEFAULT 0,\
							SGP_HDL_RW     INTEGER DEFAULT 65535,\
							UTC_OST_AT_ST_TM INTEGER DEFAULT 2147483647,\
							PRT_EV_VLD     INTEGER DEFAULT 0,\
							CHN_NM	       VARCHAR(255) DEFAULT '', \
							CA_SR_DT   BLOB DEFAULT 0,\
							RNT_PRD	 INTEGER DEFAULT 0,\
							EXP_TM	 INTEGER DEFAULT 0,\
							BY_WN_ST	 INTEGER DEFAULT 0,\
							BY_WN_EN       INTEGER DEFAULT 0,\
							WN_PRCE	 INTEGER DEFAULT 0,\
							CA_FLGS	 INTEGER DEFAULT 0,\
							CA_VWD   INTEGER DEFAULT 0,\
							IS_CA_VWD	 INTEGER DEFAULT 0,\
							MUL_OFR_MTD	 BLOB DEFAULT 0,\
							CA_CMP_KEY     BLOB DEFAULT 0,\
							OPV_OPCD	 BLOB DEFAULT 0,\
							PRI_STR	 VARCHAR(255) DEFAULT '',\
							PUR_TAG	 INTEGER DEFAULT 0,\
							GP_CORR	 INTEGER DEFAULT 0,\
							DEL_TM_END     INTEGER DEFAULT 0,\
							PPVMAN_ID      INTEGER DEFAULT 0,\
							IS_PED         INTEGER DEFAULT 0,\
							IS_RE_PUR      INTEGER DEFAULT 0,\
							RCL_EXPR_TM    INTEGER DEFAULT 0,\
							PECM_ST        INTEGER DEFAULT 0,\
							RTRY_TIM       INTEGER DEFAULT 0,\
							IS_PRCS_PKT_VAL INTEGER DEFAULT 0,\
							PRCS_PKTS	 BLOB DEFAULT 0,\
							MED            INTEGER DEFAULT 0,\
							FED            INTEGER DEFAULT 0,\
							MUL_PRT        INTEGER DEFAULT 0,\
							EXPN_PLY	 INTEGER DEFAULT 1,\
							REC_RSN	 INTEGER DEFAULT 0,\
						    REC_BK_ST	 INTEGER DEFAULT 0,\
						    REC_WT_FR_RSCD INTEGER DEFAULT 0,\
						    REC_ST	 INTEGER DEFAULT 0,\
						    IS_EIT_ARVD	 INTEGER DEFAULT 0,\
						    SRGY_RSM	 INTEGER DEFAULT 0,\
						    IS_DSAPRD	 INTEGER DEFAULT 0,\
						    INT_REC_ST INTEGER DEFAULT 0,\
						    LST_POS	 INTEGER DEFAULT 0,\
							IS_FUL_VWD	 INTEGER DEFAULT 0,\
							IS_VWD	 INTEGER DEFAULT 0,\
						    SKIP_PNTS	 BLOB DEFAULT 0,\
						    DNL_BK_ST      INTEGER DEFAULT 0,\
							SRC_URL        VARCHAR(255) DEFAULT '',\
							IE_ST_MD       INTEGER DEFAULT 0,\
							IE_ST_CNT      INTEGER DEFAULT 0,\
							MSP_SES_CFG_OP INTEGER DEFAULT 0,\
							MSP_SES_ST     INTEGER DEFAULT 0,\
							MSP_LST_POS	 INTEGER DEFAULT 0,\
							MSP_SES_TYP    INTEGER DEFAULT 0,\
							MSP_IS_SES_TB_RSMD  INTEGER DEFAULT 0,\
							S_AST_ID       BLOB DEFAULT 0,\
							S_AST_ID_LN    INTEGER DEFAULT 0,\
							MSP_SES_SPND_RSN INTEGER DEFAULT 0,\
							PR_EXPT_SZ_KB  INTEGER DEFAULT 0,\
							IS_QTA_RSVD    INTEGER DEFAULT 0,\
							IS_PGS_VW_ALWD INTEGER DEFAULT 0,\
							PRG_FN_DNL_SZ_BYT  INTEGER DEFAULT x'FFFFFFFF',\
							DNL_CMPLN_ST   INTEGER DEFAULT 0,\
							END_TIME       INTEGER DEFAULT 0,\
							CIMP_DUR       INTEGER DEFAULT 0,\
							MSP_SES_RSM_ORD INTEGER DEFAULT 0,\
							MSP_SES_LST_ERR INTEGER DEFAULT 0,\
							MSP_IS_SES_TB_ST INTEGER DEFAULT 0,\
							CNT_OECM_URL    VARCHAR(255) DEFAULT '',\
							IS_MKT_VDO     INTEGER DEFAULT 0,\
							IS_TRAILER     INTEGER DEFAULT 0,\
						    HLP_VDO        INTEGER DEFAULT 0,\
						    SRS_ID        INTEGER DEFAULT 0, \
							LINK_ID	 INTEGER DEFAULT 0,\
							AD_AS_LNKD    INTEGER DEFAULT 0,\
						    IS_EV_TRKD    INTEGER DEFAULT 0,\
						    IS_ATO_TUN INTEGER DEFAULT 0,\
							REM_BK_ST	 INTEGER DEFAULT 0,\
							INT_RM_ST  INTEGER DEFAULT 0,\
						  	IS_RM_SHWN INTEGER DEFAULT 0,\
						  	SCD_CNGD	 INTEGER DEFAULT 0,\
							PROP_FLG	 INTEGER DEFAULT 0,\
							SRGY_SW_DNL    INTEGER DEFAULT 0,\
						  	IS_SRV_INF_AVL INTEGER DEFAULT 0,\
						  	UCRID		 INTEGER DEFAULT 0,\
							PLN_VIS_TM	 INTEGER DEFAULT 0,\
						    PV_EXP_TM	 INTEGER DEFAULT 0,\
						    PV_EXP_WIN_ST_TM INTEGER DEFAULT 0,\
						    XP_BITS	 INTEGER DEFAULT 0,\
						    TRL_DUR        INTEGER DEFAULT 0,\
						    XP_PRI         INTEGER DEFAULT 0,\
						    UCRD_EXP_DT    INTEGER DEFAULT 0,\
						    XP_ST_NFY_SGP  INTEGER DEFAULT 0,\
						    SPL_MSG	 VARCHAR(255) DEFAULT '',\
						    IS_IN_PV_EXP_WIN INTEGER DEFAULT 0,\
						    SV_FRM_RB	  INTEGER DEFAULT 0, \
						    RB_SZ_CNTD	  INTEGER DEFAULT 0, \
						    IS_RB_FAILED_EV INTEGER DEFAULT 0, \
						    LST_SV_PNT	  INTEGER DEFAULT 0,\
						    EN_TM_EV	  INTEGER DEFAULT 0,\
						    TMP_SRB	  INTEGER DEFAULT 0,\
						    RB_ID		  INTEGER DEFAULT 255,\
						    TMP_PLD_RB	  INTEGER DEFAULT 0,\
						    CLNT_BKN_DLTD	  INTEGER DEFAULT 0,\
						    RB_BK_ST	  INTEGER DEFAULT 0,\
						    VOD_CTLG_ID     INTEGER DEFAULT 0, \
							VOD_PRG_ID      INTEGER DEFAULT 0, \
						  	VOD_GRP_PRG_ID  INTEGER DEFAULT 0, \
							THB_NAIL		INTEGER DEFAULT 0,\
							BROD_ST_TM		INTEGER DEFAULT 0,\
							IS_REC_SHARE    INTEGER DEFAULT 1,\
							SER_TYP			INTEGER DEFAULT 0,\
							BOOK_DEV		VARCHAR(32) DEFAULT '',\
							IS_SYS_SHARE    INTEGER DEFAULT 0,\
							OFFER_ID        INTEGER DEFAULT 0,\
							RM_PLY_CNT 		INTEGER DEFAULT 0,\
							LOC_PLY_BK		INTEGER DEFAULT 0,\
							CLNT_PLY_POS	INTEGER DEFAULT 0,\
							HEAD_PUR_VIEWD  INTEGER DEFAULT 0,"
							#ifdef XTVSER_FEATURE_BDL
							"SRGY_BDL		INTEGER DEFAULT 0,"
							"CE_POS_TE  	INTEGER DEFAULT 0, "
							"PRG_EXP_LOW_BYT INTEGER DEFAULT 0, "
							"BDL_MGR_STAT 	INTEGER DEFAULT 0, "
							"LST_TRA_TM     INTEGER DEFAULT 0, "
							"CHK_POLICY 	INTEGER DEFAULT 0, "
							"IS_DAT_CONT 	INTEGER DEFAULT 0, "
							#endif
							"PRIMARY KEY(PRG_ID));";


	if( NULL == sqlite_handle )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createTable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	return X_OK;
}


PRVFUNC XSTATUS CATALOG_CreateSecondaryTable(int *sqlite_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CreateSecondaryTable)
	SYSTEM_STATUS status = 0;
	char createTable[] = "CREATE TABLE IF NOT EXISTS INFO_PRIMARY(\
							PRG_ID 	 	   INTEGER ASC NOT NULL,\
							CP_IND         INTEGER DEFAULT 0,\
							IS_CPD         INTEGER DEFAULT 0,\
							IS_TPNG_ALWD   INTEGER DEFAULT 1,\
							EXT_EV_DSR     VARCHAR(255) DEFAULT '',\
							LGC_CHN        INTEGER DEFAULT 0,\
							INF_NM         VARCHAR(255) DEFAULT '',\
							FECM_ID        INTEGER DEFAULT 65535,\
							VDO_PLS_CDE    VARCHAR(255) DEFAULT '',\
							STR_ENC_TP     INTEGER DEFAULT 0,\
							STR_DEF_TP     INTEGER DEFAULT 0,\
							REC_LED_ON     INTEGER DEFAULT 1,\
							ATN_ON_FNSH_PRCS_FLS  INTEGER DEFAULT 0,\
							GRP_PRG_ID     INTEGER DEFAULT 0,\
							EPG_PRV_DT	    BLOB DEFAULT 0,\
							EXN_EV_INF     BLOB DEFAULT 0,\
							DEL_ON_BTUP    INTEGER DEFAULT 0,\
							EXN_EV_INF_LN  INTEGER DEFAULT 0,\
							IS_EPG_PRS_UPD INTEGER DEFAULT 0,\
							BKNG_TM	       INTEGER DEFAULT 0,\
							LANG_NM	 	   VARCHAR(255) DEFAULT 'eng',\
							NEW		 	   INTEGER DEFAULT 0,\
							CANCEL	       INTEGER DEFAULT 0,\
							LEAD_ID	       INTEGER DEFAULT 0,\
							IS_TMP_BG      INTEGER DEFAULT 0,\
							TMP_CLNT_ID    INTEGER DEFAULT x'ffffffff',\
							DEL_SRGY       INTEGER DEFAULT 0,\
							IS_TB_RMVD     INTEGER DEFAULT 0,\
							NW_ID_TMP      INTEGER DEFAULT 0,\
							SRV_ID_TMP     INTEGER DEFAULT 0,\
							TNSPT_ID_TMP   INTEGER DEFAULT 0,\
							EXN_EV_INF_ADDN  BLOB DEFAULT 0,\
							CLNT_BITS      INTEGER DEFAULT 0,\
							RADIO_SRV      INTEGER DEFAULT 0,\
							VLD_FM_VER_NUM INTEGER DEFAULT 11,\
							IS_GRP_HDR     INTEGER DEFAULT 0,\
							IS_THMN_EXTS   INTEGER DEFAULT 0,\
							CFLT_MKD_HDN   INTEGER DEFAULT 0,\
							CFLT_INF_AVL   INTEGER DEFAULT 0,\
							CFLT_EXIST     INTEGER DEFAULT 0,\
							CFLT_BIT_TMP   INTEGER DEFAULT 0,\
							COPY           INTEGER DEFAULT 0,\
							IS_DLTD        INTEGER DEFAULT 0,\
							PRN_CHN_KY     INTEGER DEFAULT 0,\
							PLN_FLGS       INTEGER DEFAULT 16,\
							CFN_MKD_DLTD   INTEGER DEFAULT 0,\
							SGP_HDL_ID     INTEGER DEFAULT 0,\
							SGP_HDL_RW     INTEGER DEFAULT x'ffff',\
							UTC_OST_AT_ST_TM INTEGER DEFAULT x'7FFFFFFF',\
							PRT_EV_VLD     INTEGER DEFAULT 0,\
							CHN_NM	       VARCHAR(255) DEFAULT '', \
							PRIMARY KEY(PRG_ID), \
							FOREIGN KEY(PRG_ID) REFERENCES INFO_PRIMARY(PRG_ID) ON UPDATE CASCADE ON DELETE CASCADE);";

	char createTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_secondary AFTER INSERT ON INFO_PRIMARY \
							BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";


	if( NULL == sqlite_handle )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createTable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	return X_OK;
}

PRVFUNC XSTATUS CATALOG_CreateCATable(int *sqlite_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CreateCATable)
	SYSTEM_STATUS status = 0;
	char createCATable[] = "CREATE TABLE IF NOT EXISTS INFO_PRIMARY(\
							PRG_ID 	 INTEGER ASC NOT NULL,\
							CA_SR_DT   BLOB DEFAULT 0,\
							RNT_PRD	 INTEGER DEFAULT 0,\
							EXP_TM	 INTEGER DEFAULT 0,\
							BY_WN_ST	 INTEGER DEFAULT 0,\
							BY_WN_EN       INTEGER DEFAULT 0,\
							WN_PRCE	 INTEGER DEFAULT 0,\
							CA_FLGS	 INTEGER DEFAULT 0,\
							CA_VWD   INTEGER DEFAULT 0,\
							IS_CA_VWD	 INTEGER DEFAULT 0,\
							MUL_OFR_MTD	 BLOB DEFAULT 0,\
							CA_CMP_KEY     BLOB DEFAULT 0,\
							OPV_OPCD	 BLOB DEFAULT 0,\
							PRI_STR	 VARCHAR(255) DEFAULT '',\
							PUR_TAG	 INTEGER DEFAULT 0,\
							GP_CORR	 INTEGER DEFAULT 0,\
							DEL_TM_END     INTEGER DEFAULT 0,\
							PPVMAN_ID      INTEGER DEFAULT 0,\
							IS_PED         INTEGER DEFAULT 0,\
							IS_RE_PUR      INTEGER DEFAULT 0,\
							RCL_EXPR_TM    INTEGER DEFAULT 0,\
							PECM_ST        INTEGER DEFAULT 0,\
							RTRY_TIM       INTEGER DEFAULT 0,\
							IS_PRCS_PKT_VAL INTEGER DEFAULT 0,\
							PRCS_PKTS	 BLOB DEFAULT 0,\
							MED            INTEGER DEFAULT 0,\
							FED            INTEGER DEFAULT 0,\
							MUL_PRT        INTEGER DEFAULT 0,\
							EXPN_PLY	 INTEGER DEFAULT 1,\
							PRIMARY KEY(PRG_ID), \
							FOREIGN KEY(PRG_ID) REFERENCES INFO_PRIMARY(PRG_ID) ON UPDATE CASCADE ON DELETE CASCADE);";

	char createTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_CA AFTER INSERT ON INFO_PRIMARY \
							BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";

	if( NULL == sqlite_handle )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createCATable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	return X_OK;
}

PRVFUNC XSTATUS CATALOG_CreateRecordTable(int *sqlite_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CreateRecordTable)
	SYSTEM_STATUS status = 0;
	char createTable[] = "CREATE TABLE IF NOT EXISTS INFO_PRIMARY( \
						  PRG_ID 	 INTEGER ASC NOT NULL,\
						  REC_RSN	 INTEGER DEFAULT 0,\
						  REC_BK_ST	 INTEGER DEFAULT 0,\
						  REC_WT_FR_RSCD INTEGER DEFAULT 0,\
						  REC_ST	 INTEGER DEFAULT 0,\
						  IS_EIT_ARVD	 INTEGER DEFAULT 0,\
						  SRGY_RSM	 INTEGER DEFAULT 0,\
						  IS_DSAPRD	 INTEGER DEFAULT 0,\
						  INT_REC_ST INTEGER DEFAULT 0,\
						  PRIMARY KEY(PRG_ID), \
						  FOREIGN KEY(PRG_ID) REFERENCES INFO_PRIMARY(PRG_ID) ON UPDATE CASCADE ON DELETE CASCADE);";

	/*char createTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_record AFTER UPDATE OF SRGY_REC ON INFO_PRIMARY \
							WHEN OLD.SRGY_REC != NEW.SRGY_REC AND NEW.SRGY_REC = 1 \
							BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";*/
	char createTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_RECORD AFTER INSERT ON INFO_PRIMARY \
							BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";


	/*char createDeleteTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_delete_on_record AFTER UPDATE OF SRGY_REC ON INFO_PRIMARY \
						  		  WHEN OLD.SRGY_REC != NEW.SRGY_REC AND NEW.SRGY_REC = 0 \
						          BEGIN DELETE FROM INFO_PRIMARY WHERE PRG_ID = NEW.PRG_ID; END;";*/

	if( NULL == sqlite_handle )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createTable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	/*status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createDeleteTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}*/

	return X_OK;
}

PRVFUNC XSTATUS CATALOG_CreatePlaybackTable(int *sqlite_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CreatePlaybackTable)
	SYSTEM_STATUS status = 0;
	char createTable[] = "CREATE TABLE IF NOT EXISTS INFO_PRIMARY( \
						  PRG_ID 	 INTEGER ASC NOT NULL,\
						  LST_POS	 INTEGER DEFAULT 0,\
						  IS_FUL_VWD	 INTEGER DEFAULT 0,\
						  IS_VWD	 INTEGER DEFAULT 0,\
						  SKIP_PNTS	 BLOB DEFAULT 0,\
						  PRIMARY KEY(PRG_ID), \
						  FOREIGN KEY(PRG_ID) REFERENCES INFO_PRIMARY(PRG_ID) ON UPDATE CASCADE ON DELETE CASCADE);";

	/*char createTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_playback AFTER UPDATE OF IS_PLAYIN ON INFO_PRIMARY \
							WHEN OLD.IS_PLAYIN != NEW.IS_PLAYIN AND NEW.IS_PLAYIN = 1 \
							BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";*/
	char createTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_PB AFTER INSERT ON INFO_PRIMARY \
							BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";

	if( NULL == sqlite_handle )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createTable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	return X_OK;
}

PRVFUNC XSTATUS CATALOG_CreatePDLTable(int *sqlite_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CreatePDLTable)
	SYSTEM_STATUS status = 0;
	char createTable[] = "CREATE TABLE IF NOT EXISTS INFO_PRIMARY( \
						  PRG_ID 	 INTEGER ASC NOT NULL, \
						  DNL_BK_ST      INTEGER DEFAULT 0,\
						  SRC_URL        VARCHAR(255) DEFAULT '',\
						  IE_ST_MD       INTEGER DEFAULT 0,\
						  IE_ST_CNT      INTEGER DEFAULT 0,\
						  MSP_SES_CFG_OP INTEGER DEFAULT 0,\
						  MSP_SES_ST     INTEGER DEFAULT 0,\
						  MSP_LST_POS	 INTEGER DEFAULT 0,\
						  MSP_SES_TYP    INTEGER DEFAULT 0,\
						  MSP_IS_SES_TB_RSMD  INTEGER DEFAULT 0,\
						  S_AST_ID       BLOB DEFAULT 0,\
						  S_AST_ID_LN    INTEGER DEFAULT 0,\
						  MSP_SES_SPND_RSN INTEGER DEFAULT 0,\
						  PR_EXPT_SZ_KB  INTEGER DEFAULT 0,\
						  IS_QTA_RSVD    INTEGER DEFAULT 0,\
						  IS_PGS_VW_ALWD INTEGER DEFAULT 0,\
						  PRG_FN_DNL_SZ_BYT  INTEGER DEFAULT x'FFFFFFFF',\
						  DNL_CMPLN_ST   INTEGER DEFAULT 0,\
						  END_TIME       INTEGER DEFAULT 0,\
						  CIMP_DUR       INTEGER DEFAULT 0,\
						  MSP_SES_RSM_ORD INTEGER DEFAULT 0,\
						  MSP_SES_LST_ERR INTEGER DEFAULT 0,\
						  MSP_IS_SES_TB_ST INTEGER DEFAULT 0,\
						  CNT_OECM_URL    VARCHAR(255) DEFAULT '',\
						  IS_MKT_VDO     INTEGER DEFAULT 0,\
						  IS_TRAILER     INTEGER DEFAULT 0,\
						  HLP_VDO        INTEGER DEFAULT 0,\
						  PRIMARY KEY(PRG_ID), \
						  FOREIGN KEY(PRG_ID) REFERENCES INFO_PRIMARY(PRG_ID) ON UPDATE CASCADE ON DELETE CASCADE);";

	/*char createInsertTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_pdl AFTER UPDATE OF SRGY_CIMP ON INFO_PRIMARY \
								  WHEN OLD.SRGY_CIMP != NEW.SRGY_CIMP AND NEW.SRGY_CIMP = 1 \
								  BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";*/
	char createInsertTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_PDL AFTER INSERT ON INFO_PRIMARY \
							BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";


	/*char createDeleteTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_delete_on_pdl AFTER UPDATE OF SRGY_CIMP ON INFO_PRIMARY \
								  WHEN OLD.SRGY_CIMP != NEW.SRGY_CIMP AND NEW.SRGY_CIMP = 0 \
							      BEGIN DELETE FROM INFO_PRIMARY WHERE PRG_ID = NEW.PRG_ID; END;";*/

	if( NULL == sqlite_handle )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createTable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createInsertTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	/*status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createDeleteTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}*/


	return X_OK;
}

PRVFUNC XSTATUS CATALOG_CreateSeriesTable(int *sqlite_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CreateSeriesTable)
	SYSTEM_STATUS status = 0;
	char createTable[] = "CREATE TABLE IF NOT EXISTS INFO_PRIMARY( \
						  PRG_ID 	 INTEGER ASC NOT NULL, \
						  SRS_ID        INTEGER DEFAULT 0, \
						  LINK_ID	 INTEGER DEFAULT 0,\
						  AD_AS_LNKD    INTEGER DEFAULT 0,\
						  IS_EV_TRKD    INTEGER DEFAULT 0,\
						  PRIMARY KEY(PRG_ID), \
						  FOREIGN KEY(PRG_ID) REFERENCES INFO_PRIMARY(PRG_ID) ON UPDATE CASCADE ON DELETE CASCADE);";

	if( NULL == sqlite_handle )
	{
		return X_ERROR;
	}

	/*char createInsertTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_series AFTER UPDATE OF BKNG_TYP ON INFO_PRIMARY \
								  WHEN OLD.BKNG_TYP != NEW.BKNG_TYP AND NEW.BKNG_TYP = 160 \
								  BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";*/
	char createInsertTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_SERIES AFTER INSERT ON INFO_PRIMARY \
								  BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";


	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createTable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createInsertTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	/*status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createDeleteTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}*/

	return X_OK;
}


PRVFUNC XSTATUS CATALOG_CreateReminderTable(int *sqlite_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CreateReminderTable)
	SYSTEM_STATUS status = 0;
	char createTable[] = "CREATE TABLE IF NOT EXISTS INFO_PRIMARY(\
						  PRG_ID 	 INTEGER ASC NOT NULL,\
						  IS_ATO_TUN INTEGER DEFAULT 0,\
						  REM_BK_ST	 INTEGER DEFAULT 0,\
						  INT_RM_ST  INTEGER DEFAULT 0,\
						  IS_RM_SHWN INTEGER DEFAULT 0,\
						  PRIMARY KEY(PRG_ID), \
						  FOREIGN KEY(PRG_ID) REFERENCES INFO_PRIMARY(PRG_ID) ON UPDATE CASCADE ON DELETE CASCADE);";

	/*char createInsertTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_reminder AFTER UPDATE OF SRGY_RMD ON INFO_PRIMARY \
							  WHEN OLD.SRGY_RMD != NEW.SRGY_RMD AND NEW.SRGY_RMD = 1 \
							  BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";*/
	char createInsertTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_REM AFTER INSERT ON INFO_PRIMARY \
								  BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";


	if( NULL == sqlite_handle )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createTable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createInsertTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	/*status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createDeleteTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}*/

	return X_OK;
}


PRVFUNC XSTATUS CATALOG_CreateSchedInfoTable(int *sqlite_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CreateSchedInfoTable)
	SYSTEM_STATUS status = 0;
	char createTable[] = "CREATE TABLE IF NOT EXISTS INFO_PRIMARY(\
						  PRG_ID 	 INTEGER ASC NOT NULL,\
						  SCD_CNGD	 INTEGER DEFAULT 0,\
						  PROP_FLG	 INTEGER DEFAULT 0,\
						  SRGY_SW_DNL    INTEGER DEFAULT 0,\
						  IS_SRV_INF_AVL INTEGER DEFAULT 0,\
						  PRIMARY KEY(PRG_ID), \
						  FOREIGN KEY(PRG_ID) REFERENCES INFO_PRIMARY(PRG_ID) ON UPDATE CASCADE ON DELETE CASCADE);";


	/*char createInsertTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_sched AFTER UPDATE OF SCD_INF_AVL ON INFO_PRIMARY \
								  WHEN OLD.SCD_INF_AVL != NEW.SCD_INF_AVL AND NEW.SCD_INF_AVL = 1 \
								  BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";*/
	char createInsertTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_SCHED AFTER INSERT ON INFO_PRIMARY \
								  BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";


	if( NULL == sqlite_handle )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createTable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createInsertTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	/*status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createDeleteTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}*/


	return X_OK;
}


PRVFUNC XSTATUS CATALOG_CreateXpushTable(int *sqlite_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CreateXpushTable)
	SYSTEM_STATUS status = 0;
	char createTable[] = "CREATE TABLE IF NOT EXISTS INFO_PRIMARY( \
						  PRG_ID 	 INTEGER ASC NOT NULL,\
						  UCRID		 INTEGER DEFAULT 0,\
						  PLN_VIS_TM	 INTEGER DEFAULT 0,\
						  PV_EXP_TM	 INTEGER DEFAULT 0,\
						  PV_EXP_WIN_ST_TM INTEGER DEFAULT 0,\
						  XP_BITS	 INTEGER DEFAULT 0,\
						  TRL_DUR        INTEGER DEFAULT 0,\
						  XP_PRI         INTEGER DEFAULT 0,\
						  UCRD_EXP_DT    INTEGER DEFAULT 0,\
						  XP_ST_NFY_SGP  INTEGER DEFAULT 0,\
						  SPL_MSG	 VARCHAR(255) DEFAULT '',\
						  IS_IN_PV_EXP_WIN INTEGER DEFAULT 0,\
						  PRIMARY KEY(PRG_ID), \
						  FOREIGN KEY(PRG_ID) REFERENCES INFO_PRIMARY(PRG_ID) ON UPDATE CASCADE ON DELETE CASCADE);";


	/*char createInsertTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_xpush AFTER UPDATE OF BKNG_TYP ON INFO_PRIMARY \
									  WHEN OLD.BKNG_TYP != NEW.BKNG_TYP AND NEW.BKNG_TYP = 4 \
									  BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";*/
	char createInsertTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_XPUSH AFTER INSERT ON INFO_PRIMARY \
								  BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";


	if( NULL == sqlite_handle )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createTable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createInsertTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	/*status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createDeleteTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}*/

	return X_OK;
}

PRVFUNC XSTATUS CATALOG_CreateRBTable(int *sqlite_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CreateRBTable)
	SYSTEM_STATUS status = 0;
	char createTable[] ="CREATE TABLE IF NOT EXISTS INFO_PRIMARY( \
						 PRG_ID 	  INTEGER ASC, \
						 SV_FRM_RB	  INTEGER DEFAULT 0, \
						 RB_SZ_CNTD	  INTEGER DEFAULT 0, \
					     IS_RB_FAILED_EV INTEGER DEFAULT 0, \
						 LST_SV_PNT	  INTEGER DEFAULT 0,\
					     EN_TM_EV	  INTEGER DEFAULT 0,\
						 TMP_SRB	  INTEGER DEFAULT 0,\
						 RB_ID		  INTEGER DEFAULT x'FFFFFFFF',\
						 TMP_PLD_RB	  INTEGER DEFAULT 0,\
						 CLNT_BKN_DLTD	  INTEGER DEFAULT 0,\
						 RB_BK_ST	  INTEGER DEFAULT 0,\
						 PRIMARY KEY(PRG_ID), \
						 FOREIGN KEY(PRG_ID) REFERENCES INFO_PRIMARY(PRG_ID) ON UPDATE CASCADE ON DELETE CASCADE);";

	/*char createInsertTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_rb AFTER UPDATE OF IS_RB ON INFO_PRIMARY \
								  WHEN OLD.IS_RB != NEW.IS_RB AND NEW.IS_RB > 0 \
								  BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";*/
	char createInsertTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_rb AFTER INSERT ON INFO_PRIMARY \
								  BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";


	if( NULL == sqlite_handle )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createTable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createInsertTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	/*status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createDeleteTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}*/

	return X_OK;
}

PRVFUNC XSTATUS CATALOG_CreateIPVODTable(int *sqlite_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CreateIPVODTable)
	SYSTEM_STATUS status = 0;
	char createTable[] = "CREATE TABLE IF NOT EXISTS INFO_PRIMARY( \
						  PRG_ID 	  INTEGER ASC NOT NULL, \
						  VOD_CTLG_ID     INTEGER DEFAULT 0, \
						  VOD_PRG_ID      INTEGER DEFAULT 0, \
						  VOD_GRP_PRG_ID  INTEGER DEFAULT 0, \
						  PRIMARY KEY(PRG_ID), \
						  FOREIGN KEY(PRG_ID) REFERENCES INFO_PRIMARY(PRG_ID) ON UPDATE CASCADE ON DELETE CASCADE);";

	/*char createInsertTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_ipvod AFTER UPDATE OF IS_IP_PRG_AST ON INFO_PRIMARY \
							WHEN OLD.IS_IP_PRG_AST != NEW.IS_IP_PRG_AST AND NEW.IS_IP_PRG_AST != 0 \
							BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";*/
	char createInsertTrigger[] = "CREATE TRIGGER IF NOT EXISTS new_insert_on_ipvod AFTER INSERT ON INFO_PRIMARY \
								  BEGIN INSERT INTO INFO_PRIMARY(PRG_ID) VALUES(NEW.PRG_ID); END;";


	if( NULL == sqlite_handle )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createTable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createInsertTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}

	/*status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlite_handle,createDeleteTrigger,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}*/

	return X_OK;
}




#define TBL_EOL	0xffff	/* constant used to delimit the end of a list */

struct _freeList
{
	XUSHORT free;
	XUSHORT masterProgHandle[XCATALOG_MAX_SIZE];	/*Global static struct*/
};

struct _freeList sqlProgHndl; /*Head of free list*/

PRVFUNC void addProgHandleToMasterList(int prgHndl)
{
	sqlProgHndl.masterProgHandle[(XUSHORT)prgHndl] = TBL_EOL;
}

PRVFUNC XSTATUS printFreeList(void)
{
XDEBUG_DEFINE_FUNC(printFreeList)

int next_free = 0;
int i;
	next_free = sqlProgHndl.free;
	for (i=XCATALOG_MAX_SIZE; i >= 0; i--) {
		 XDEBUG_LOW_REPORT_1(0u, " *** TARUNN *** Next Free = %d",next_free);
		 next_free = sqlProgHndl.masterProgHandle[next_free];
		 if(next_free == TBL_EOL)
		 {
			break;
		 }
	}
}

PRVFUNC XSTATUS initFreeList(void)
{
	int i;
		sqlProgHndl.free = TBL_EOL;
		for (i=0; i < XCATALOG_MAX_SIZE; i++) {
			if (sqlProgHndl.masterProgHandle[i] != TBL_EOL) {
				sqlProgHndl.masterProgHandle[i] = sqlProgHndl.free;
				sqlProgHndl.free = i;
		}
	}
	/*TODO: return something from here*/
}
PUBFUNC XSTATUS getNextFree(XUSHORT * prgHndl)
{
	XDEBUG_DEFINE_FUNC(getNextFree)

	*prgHndl = sqlProgHndl.free;
	if(sqlProgHndl.free != TBL_EOL){
		sqlProgHndl.free = sqlProgHndl.masterProgHandle[sqlProgHndl.free];
		XDEBUG_LOW_REPORT_1(0u, " *** TARUNN *** getNextFree prog_handle returned is = %d",*prgHndl);
		return XSTATUS_OK;
	}
	return X_ERROR;

}

PUBFUNC XSTATUS setHndlFree(XUSHORT prgHndl)
{
	XDEBUG_DEFINE_FUNC(setHndlFree)

	/*Add checks to see if prgHndl satisfies boundary checks*/
	sqlProgHndl.masterProgHandle[prgHndl] = sqlProgHndl.free;
	sqlProgHndl.free = prgHndl;
	XDEBUG_LOW_REPORT_1(0u, " *** TARUNN *** setHndlFree prog_handle is = %d ",prgHndl);
	/*printFreeList(); */
	return XSTATUS_OK;
}

PRVFUNC XSTATUS CreateRAMTableHere(void)
{
	XDEBUG_DEFINE_FUNC(CreateRAMTableHere)
	SYSTEM_STATUS status = 0;
	int *sqliteRAMhandle = NULL;
	XCHAR *err_msg = NULL;
	DBENGINE_API_Stmt *pStmt = NULL;


	char attachTable[] = "ATTACH DATABASE ':memory:' AS RAMDB";
	char alterTable[] = "ALTER TABLE RAMDB.INFO_TEMP ADD COLUMN DIRTY INTEGER DEFAULT 0;";
	char alterTable1[] = "ALTER TABLE RAMDB.INFO_TEMP ADD COLUMN ISINSERT INTEGER DEFAULT 0;";
	char selectTable[] = "SELECT PRG_ID FROM RAMDB.INFO_TEMP;";

	//char selectTableTest[] = "SELECT PRG_ID FROM RAMDB.INFO_TEMP LIMIT 1 OFFSET ?;";

	int intermediataVal = 0;

	char createTable[] = "CREATE TABLE IF NOT EXISTS RAMDB.INFO_TEMP(\
						  PRG_ID          INTEGER ASC NOT NULL, \
						  ROW_ID          INTEGER DEFAULT 0, \
						  ST_TM           INTEGER DEFAULT 0, \
						  REC_TM          INTEGER DEFAULT 0,\
						  DURATION        INTEGER DEFAULT 2147483647, \
						  DUR_REAL        INTEGER DEFAULT 0,\
						  EV_STS          INTEGER DEFAULT 0,\
						  EXT_ST_TMP      INTEGER DEFAULT 0, \
						  SRGY_REC        INTEGER DEFAULT 0,\
						  SRGY_RMD        INTEGER DEFAULT 0,\
						  SRGY_LINK       INTEGER DEFAULT 0,\
						  SRGY_SRS        INTEGER DEFAULT 0,\
						  EV_NAME         VARCHAR(255) DEFAULT '',\
						  GENRE           INTEGER DEFAULT 0,\
						  RATING          INTEGER DEFAULT 0,\
						  PRG_SZ_KB       INTEGER DEFAULT 0,\
						  MAN_REC_FRQ     INTEGER DEFAULT 0,\
						  EXT_FLG_TMP     INTEGER DEFAULT 0, \
						  PRIORITY        INTEGER DEFAULT 5,\
						  UPDT_TEMP       INTEGER DEFAULT 0,\
						  SHOW_ITEM       INTEGER DEFAULT 1,\
						  EIT_ST_OST      INTEGER DEFAULT 2147483647,\
						  BKNG_CLNT_ID    INTEGER DEFAULT 0,\
						  CLNT_BITS       INTEGER DEFAULT 0,\
			              MW_LC_TAG 	  INTEGER  DEFAULT 0,\
						  MW_LC_EID       VARCHAR(20) DEFAULT '000000',\
						  MW_LC_TL        VARCHAR(255) DEFAULT '000000000000000000',\
						  FILE_NAME       VARCHAR(255) DEFAULT '',\
						  EIT_EN_OST      INTEGER DEFAULT 2147483647,\
						  IS_DELETED	  INTEGER DEFAULT 0, \
						  PPVMAN_ID       INTEGER DEFAULT 0,\
						  RB_REC_ST_POS   INTEGER DEFAULT 2147483647,\
						  LCL_ST_TM       INTEGER DEFAULT 0,\
						  LCL_REC_TM      INTEGER DEFAULT 0,\
						  SCD_ST_OST      INTEGER DEFAULT 2147483647,\
						  SCD_EN_OST      INTEGER DEFAULT 2147483647,\
						  ST_TM_EXND      INTEGER DEFAULT 0,\
						  DUR_EXND        INTEGER DEFAULT 0,\
						  FG_DEST_ID      INTEGER DEFAULT -1,\
						  REC_ST_GT_OST   INTEGER DEFAULT 2147483647,\
						  REC_EN_GT_OST   INTEGER DEFAULT 2147483647,\
						  REC_ST_RS_OST   INTEGER DEFAULT 2147483647,\
						  REC_EN_RS_OST   INTEGER DEFAULT 2147483647,\
						  BKNG_TYP        INTEGER DEFAULT 0,\
						  DSK_QTA_ID      INTEGER DEFAULT 1,\
						  HSTRY_ST        INTEGER DEFAULT 0,\
						  CNT_PRTL_ST     INTEGER DEFAULT 0,\
						  DSK_LBL         VARCHAR(255) DEFAULT '',\
						  ACL_BD_ST_TM    INTEGER DEFAULT 0,\
						  IS_TEMP         INTEGER DEFAULT 0,\
						  IS_RB           INTEGER DEFAULT 0,\
						  SCD_INF_IS_IVLD INTEGER DEFAULT 0,\
						  IS_EBL_GT_USE   INTEGER DEFAULT 1,\
						  IS_EFRC_GT_ATO_MDE INTEGER DEFAULT 0, \
						  SRGY_CIMP       INTEGER DEFAULT 0, \
						  SCD_INF_AVL     INTEGER DEFAULT 0,\
						  IS_CNCELD       INTEGER DEFAULT 0,\
						  IS_MAN_REC      INTEGER DEFAULT 0,\
						  PRNL_LCK        INTEGER DEFAULT 0,\
						  KEEP            INTEGER DEFAULT 0,\
						  IS_FAILED       INTEGER DEFAULT 0,\
						  IS_IPPV         INTEGER DEFAULT 0,\
						  IS_OPPV         INTEGER DEFAULT 0,\
						  IS_IP_PRG_AST   INTEGER DEFAULT 0, \
						  CP_IND          INTEGER DEFAULT 0,\
						  CHN_NM	      VARCHAR(255) DEFAULT '',\
						  FECM_ID         INTEGER DEFAULT 65535,\
						  LANG_NM	 	  VARCHAR(255) DEFAULT 'eng',\
						  CFLT_BIT_TMP    INTEGER DEFAULT 0,\
						  PRN_CHN_KY     INTEGER DEFAULT 0,\
						  SGP_HDL_RW     INTEGER DEFAULT 65535,\
						  STR_ENC_TP     INTEGER DEFAULT 0,\
						  STR_DEF_TP     INTEGER DEFAULT 0,\
						  TMP_CLNT_ID    INTEGER DEFAULT -1,\
						  PLN_FLGS       INTEGER DEFAULT 16,\
						  SGP_HDL_ID     INTEGER DEFAULT 0,\
						  ATN_ON_FNSH_PRCS_FLS  INTEGER DEFAULT 0,\
						  GRP_PRG_ID     INTEGER DEFAULT 0,\
						  VLD_FM_VER_NUM INTEGER DEFAULT 11,\
						  UTC_OST_AT_ST_TM INTEGER DEFAULT 2147483647,\
						  IS_PLAYIN      INTEGER DEFAULT 0, \
						  TMP_RX		 INTEGER DEFAULT 0, \
						  IS_CPD         INTEGER DEFAULT 0,\
						  IS_TPNG_ALWD   INTEGER DEFAULT 1,\
						  LGC_CHN        INTEGER DEFAULT 0,\
						  REC_LED_ON     INTEGER DEFAULT 1,\
						  DEL_ON_BTUP    INTEGER DEFAULT 0,\
						  IS_EPG_PRS_UPD INTEGER DEFAULT 0,\
						  NEW		 	 INTEGER DEFAULT 0,\
						  CANCEL	     INTEGER DEFAULT 0,\
						  IS_TMP_BG      INTEGER DEFAULT 0,\
						  IS_TB_RMVD     INTEGER DEFAULT 0,\
						  NW_ID_TMP      INTEGER DEFAULT 0,\
						  TNSPT_ID_TMP   INTEGER DEFAULT 0,\
						  SRV_ID_TMP     INTEGER DEFAULT 0,\
						  RADIO_SRV      INTEGER DEFAULT 0,\
						  IS_GRP_HDR     INTEGER DEFAULT 0,\
						  CFLT_MKD_HDN   INTEGER DEFAULT 0,\
						  CFLT_INF_AVL   INTEGER DEFAULT 0,\
						  COPY           INTEGER DEFAULT 0,\
						  IS_DLTD        INTEGER DEFAULT 0,\
						  CFN_MKD_DLTD   INTEGER DEFAULT 0,\
						  PRT_EV_VLD     INTEGER DEFAULT 0,\
						  BKNG_TM	     INTEGER DEFAULT 0,\
						  SRGY_SW_DNL    INTEGER DEFAULT 0,\
						  PROP_FLG	     INTEGER DEFAULT 0,\
						  SCD_CNGD	     INTEGER DEFAULT 0,\
						  IS_SRV_INF_AVL INTEGER DEFAULT 0,\
						  IS_FUL_VWD	 INTEGER DEFAULT 0,\
						  IS_VWD	     INTEGER DEFAULT 0,\
						  LST_POS	 	 INTEGER DEFAULT 0,\
						  BY_WN_ST	     INTEGER DEFAULT 0,\
						  BY_WN_EN       INTEGER DEFAULT 0,\
						  CA_FLGS	     INTEGER DEFAULT 0,\
						  RNT_PRD	     INTEGER DEFAULT 0,\
						  EXP_TM	     INTEGER DEFAULT 0,\
						  MED            INTEGER DEFAULT 0,\
						  FED            INTEGER DEFAULT 0,\
						  EXPN_PLY	     INTEGER DEFAULT 1,\
						  PRI_STR	     VARCHAR(255) DEFAULT '',\
						  PUR_TAG	     INTEGER DEFAULT 0,\
						  GP_CORR	     INTEGER DEFAULT 0,\
						  CA_VWD         INTEGER DEFAULT 0,\
						  DEL_TM_END     INTEGER DEFAULT 0,\
						  IS_PED         INTEGER DEFAULT 0,\
						  IS_RE_PUR      INTEGER DEFAULT 0,\
						  RCL_EXPR_TM    INTEGER DEFAULT 0,\
						  PECM_ST        INTEGER DEFAULT 0,\
						  RTRY_TIM       INTEGER DEFAULT 0,\
						  IS_PRCS_PKT_VAL INTEGER DEFAULT 0,\
						  MUL_PRT        INTEGER DEFAULT 0,\
						  PLN_VIS_TM	 INTEGER DEFAULT 0,\
						  UCRID		     INTEGER DEFAULT 0,\
						  XP_BITS	     INTEGER DEFAULT 0,\
						  PV_EXP_TM	     INTEGER DEFAULT 0,\
						  PV_EXP_WIN_ST_TM INTEGER DEFAULT 0,\
						  TRL_DUR        INTEGER DEFAULT 0,\
						  XP_PRI         INTEGER DEFAULT 0,\
						  UCRD_EXP_DT    INTEGER DEFAULT 0,\
						  XP_ST_NFY_SGP  INTEGER DEFAULT 0,\
						  IS_IN_PV_EXP_WIN INTEGER DEFAULT 0,\
						  SRS_ID        INTEGER DEFAULT 0, \
						  IS_EV_TRKD    INTEGER DEFAULT 0,\
						  IS_RM_SHWN    INTEGER DEFAULT 0,\
						  INT_RM_ST     INTEGER DEFAULT 0,\
						  REM_BK_ST	    INTEGER DEFAULT 0,\
						  IS_ATO_TUN    INTEGER DEFAULT 0,\
						  SRGY_RSM	    INTEGER DEFAULT 0,\
						  INT_REC_ST    INTEGER DEFAULT 0,\
						  REC_RSN	    INTEGER DEFAULT 0,\
						  REC_ST	    INTEGER DEFAULT 0,\
						  REC_BK_ST	    INTEGER DEFAULT 0,\
						  REC_WT_FR_RSCD INTEGER DEFAULT 0,\
						  IS_EIT_ARVD	 INTEGER DEFAULT 0,\
						  IS_DSAPRD	    INTEGER DEFAULT 0,\
						  LST_SV_PNT	INTEGER DEFAULT 0,\
						  EN_TM_EV	    INTEGER DEFAULT 0,\
						  RB_ID		    INTEGER DEFAULT 255,\
						  RB_BK_ST	    INTEGER DEFAULT 0,\
						  SV_FRM_RB	    INTEGER DEFAULT 0, \
						  RB_SZ_CNTD	INTEGER DEFAULT 0, \
						  IS_RB_FAILED_EV INTEGER DEFAULT 0, \
						  TMP_SRB	    INTEGER DEFAULT 0,\
						  TMP_PLD_RB	INTEGER DEFAULT 0,\
						  CLNT_BKN_DLTD	  INTEGER DEFAULT 0,\
						  DNL_BK_ST      INTEGER DEFAULT 0,\
						  IE_ST_MD       INTEGER DEFAULT 0,\
						  IE_ST_CNT      INTEGER DEFAULT 0,\
						  END_TIME       INTEGER DEFAULT 0,\
						  MSP_IS_SES_TB_RSMD  INTEGER DEFAULT 0,\
						  IS_QTA_RSVD    INTEGER DEFAULT 0,\
						  IS_PGS_VW_ALWD INTEGER DEFAULT 0,\
						  MSP_IS_SES_TB_ST INTEGER DEFAULT 0,\
						  IS_MKT_VDO     INTEGER DEFAULT 0,\
						  IS_TRAILER     INTEGER DEFAULT 0,\
						  HLP_VDO        INTEGER DEFAULT 0,\
						  VOD_CTLG_ID     INTEGER DEFAULT 0, \
						  VOD_PRG_ID      INTEGER DEFAULT 0, \
						  VOD_GRP_PRG_ID  INTEGER DEFAULT 0,\
                          THB_NAIL		  INTEGER DEFAULT 0,\
                          BROD_ST_TM	  INTEGER DEFAULT 0,\
						  IS_REC_SHARE    INTEGER DEFAULT 1,\
						  SER_TYP		  INTEGER DEFAULT 0,\
						  BOOK_DEV		  VARCHAR(32) DEFAULT '',\
						  IS_SYS_SHARE    INTEGER DEFAULT 0,\
						  OFFER_ID        INTEGER DEFAULT 0,\
						  RM_PLY_CNT 		INTEGER DEFAULT 0,\
						  LOC_PLY_BK		INTEGER DEFAULT 0, \
						  SRC_URL			VARCHAR(255) DEFAULT '',\
						  PRG_FN_DNL_SZ_BYT  INTEGER DEFAULT x'FFFFFFFF',\
						  MSP_SES_TYP    INTEGER DEFAULT 0,\
						  HEAD_PUR_VIEWD  INTEGER DEFAULT 0,"
						 #ifdef XTVSER_FEATURE_BDL
							"SRGY_BDL		INTEGER DEFAULT 0,CE_POS_TE  INTEGER DEFAULT 0, PRG_EXP_LOW_BYT INTEGER DEFAULT 0, "
							"BDL_MGR_STAT 	INTEGER DEFAULT 0,LST_TRA_TM INTEGER DEFAULT 0,CHK_POLICY 	INTEGER DEFAULT 0, IS_DAT_CONT 	INTEGER DEFAULT 0, "
						 #endif
						"PRIMARY KEY(PRG_ID));";

		char createTable1[] = "CREATE TABLE IF NOT EXISTS RAMDB.INFO_TEMP1 AS SELECT INFO_PRIMARY.PRG_ID,INFO_PRIMARY.ROW_ID,INFO_PRIMARY.ST_TM,INFO_PRIMARY.REC_TM,INFO_PRIMARY.DURATION,INFO_PRIMARY.DUR_REAL,INFO_PRIMARY.EV_STS,INFO_PRIMARY.EXT_ST_TMP,INFO_PRIMARY.SRGY_REC,INFO_PRIMARY.SRGY_RMD,\
								INFO_PRIMARY.SRGY_LINK,INFO_PRIMARY.SRGY_SRS,INFO_PRIMARY.EV_NAME,INFO_PRIMARY.GENRE,INFO_PRIMARY.RATING,INFO_PRIMARY.PRG_SZ_KB,INFO_PRIMARY.MAN_REC_FRQ,INFO_PRIMARY.EXT_FLG_TMP,INFO_PRIMARY.PRIORITY,\
								INFO_PRIMARY.UPDT_TEMP,INFO_PRIMARY.SHOW_ITEM,INFO_PRIMARY.EIT_ST_OST,INFO_PRIMARY.BKNG_CLNT_ID,INFO_PRIMARY.CLNT_BITS,INFO_PRIMARY.MW_LC_TAG,INFO_PRIMARY.MW_LC_EID,INFO_PRIMARY.MW_LC_TL,INFO_PRIMARY.FILE_NAME,INFO_PRIMARY.EIT_EN_OST,INFO_PRIMARY.IS_DELETED,\
								INFO_PRIMARY.PPVMAN_ID,INFO_PRIMARY.RB_REC_ST_POS,INFO_PRIMARY.LCL_ST_TM,INFO_PRIMARY.LCL_REC_TM,INFO_PRIMARY.SCD_ST_OST,INFO_PRIMARY.SCD_EN_OST,INFO_PRIMARY.ST_TM_EXND,INFO_PRIMARY.DUR_EXND,INFO_PRIMARY.FG_DEST_ID,\
								INFO_PRIMARY.REC_ST_GT_OST,INFO_PRIMARY.REC_EN_GT_OST,INFO_PRIMARY.REC_ST_RS_OST,INFO_PRIMARY.REC_EN_RS_OST,INFO_PRIMARY.BKNG_TYP,INFO_PRIMARY.DSK_QTA_ID,INFO_PRIMARY.HSTRY_ST,INFO_PRIMARY.CNT_PRTL_ST,INFO_PRIMARY.DSK_LBL,\
								INFO_PRIMARY.ACL_BD_ST_TM,INFO_PRIMARY.IS_TEMP,INFO_PRIMARY.IS_RB,INFO_PRIMARY.SCD_INF_IS_IVLD,INFO_PRIMARY.IS_EBL_GT_USE,INFO_PRIMARY.IS_EFRC_GT_ATO_MDE,INFO_PRIMARY.SRGY_CIMP,INFO_PRIMARY.SCD_INF_AVL,INFO_PRIMARY.IS_CNCELD,\
								INFO_PRIMARY.IS_MAN_REC,INFO_PRIMARY.PRNL_LCK,INFO_PRIMARY.KEEP,INFO_PRIMARY.IS_FAILED,INFO_PRIMARY.IS_IPPV,INFO_PRIMARY.IS_OPPV,INFO_PRIMARY.IS_IP_PRG_AST,\
								INFO_PRIMARY.CP_IND,INFO_PRIMARY.CHN_NM,INFO_PRIMARY.FECM_ID,INFO_PRIMARY.LANG_NM,INFO_PRIMARY.CFLT_BIT_TMP,INFO_PRIMARY.PRN_CHN_KY,INFO_PRIMARY.SGP_HDL_RW,INFO_PRIMARY.STR_ENC_TP,INFO_PRIMARY.STR_DEF_TP,\
								INFO_PRIMARY.TMP_CLNT_ID,INFO_PRIMARY.PLN_FLGS,INFO_PRIMARY.SGP_HDL_ID,INFO_PRIMARY.ATN_ON_FNSH_PRCS_FLS,INFO_PRIMARY.GRP_PRG_ID,INFO_PRIMARY.VLD_FM_VER_NUM,INFO_PRIMARY.UTC_OST_AT_ST_TM,INFO_PRIMARY.IS_PLAYIN,INFO_PRIMARY.TMP_RX,\
								INFO_PRIMARY.IS_CPD,INFO_PRIMARY.IS_TPNG_ALWD,INFO_PRIMARY.LGC_CHN,INFO_PRIMARY.REC_LED_ON,INFO_PRIMARY.DEL_ON_BTUP,INFO_PRIMARY.IS_EPG_PRS_UPD,INFO_PRIMARY.NEW,INFO_PRIMARY.CANCEL,INFO_PRIMARY.IS_TMP_BG,\
								INFO_PRIMARY.IS_TB_RMVD,INFO_PRIMARY.NW_ID_TMP,INFO_PRIMARY.TNSPT_ID_TMP,INFO_PRIMARY.SRV_ID_TMP,INFO_PRIMARY.RADIO_SRV,INFO_PRIMARY.IS_GRP_HDR,INFO_PRIMARY.CFLT_MKD_HDN,INFO_PRIMARY.CFLT_INF_AVL,\
								INFO_PRIMARY.COPY,INFO_PRIMARY.IS_DLTD,INFO_PRIMARY.CFN_MKD_DLTD,INFO_PRIMARY.PRT_EV_VLD,INFO_PRIMARY.BKNG_TM,\
								INFO_PRIMARY.SRGY_SW_DNL,INFO_PRIMARY.PROP_FLG,INFO_PRIMARY.SCD_CNGD,INFO_PRIMARY.IS_SRV_INF_AVL,\
								INFO_PRIMARY.IS_FUL_VWD,INFO_PRIMARY.IS_VWD,INFO_PRIMARY.LST_POS,\
								INFO_PRIMARY.BY_WN_ST,INFO_PRIMARY.BY_WN_EN,INFO_PRIMARY.CA_FLGS,INFO_PRIMARY.RNT_PRD,INFO_PRIMARY.EXP_TM,INFO_PRIMARY.MED,INFO_PRIMARY.FED,INFO_PRIMARY.EXPN_PLY,INFO_PRIMARY.PRI_STR,INFO_PRIMARY.PUR_TAG,INFO_PRIMARY.GP_CORR,INFO_PRIMARY.CA_VWD,INFO_PRIMARY.DEL_TM_END,INFO_PRIMARY.IS_PED,\
								INFO_PRIMARY.IS_RE_PUR,INFO_PRIMARY.RCL_EXPR_TM,INFO_PRIMARY.PECM_ST,INFO_PRIMARY.RTRY_TIM,INFO_PRIMARY.IS_PRCS_PKT_VAL,INFO_PRIMARY.MUL_PRT,\
								INFO_PRIMARY.PLN_VIS_TM,INFO_PRIMARY.UCRID,INFO_PRIMARY.XP_BITS,INFO_PRIMARY.PV_EXP_TM,INFO_PRIMARY.PV_EXP_WIN_ST_TM,INFO_PRIMARY.TRL_DUR,INFO_PRIMARY.XP_PRI,INFO_PRIMARY.UCRD_EXP_DT,INFO_PRIMARY.XP_ST_NFY_SGP,INFO_PRIMARY.IS_IN_PV_EXP_WIN,\
								INFO_PRIMARY.SRS_ID,INFO_PRIMARY.IS_EV_TRKD,\
								INFO_PRIMARY.IS_RM_SHWN,INFO_PRIMARY.INT_RM_ST,INFO_PRIMARY.REM_BK_ST,INFO_PRIMARY.IS_ATO_TUN,\
								INFO_PRIMARY.SRGY_RSM,INFO_PRIMARY.INT_REC_ST,INFO_PRIMARY.REC_RSN,INFO_PRIMARY.REC_ST,INFO_PRIMARY.REC_BK_ST,INFO_PRIMARY.REC_WT_FR_RSCD,INFO_PRIMARY.IS_EIT_ARVD,INFO_PRIMARY.IS_DSAPRD,\
								INFO_PRIMARY.LST_SV_PNT,INFO_PRIMARY.EN_TM_EV,INFO_PRIMARY.RB_ID,INFO_PRIMARY.RB_BK_ST,INFO_PRIMARY.SV_FRM_RB,INFO_PRIMARY.RB_SZ_CNTD,INFO_PRIMARY.IS_RB_FAILED_EV,INFO_PRIMARY.TMP_SRB,INFO_PRIMARY.TMP_PLD_RB,INFO_PRIMARY.CLNT_BKN_DLTD,\
								INFO_PRIMARY.DNL_BK_ST,INFO_PRIMARY.IE_ST_MD,INFO_PRIMARY.IE_ST_CNT,INFO_PRIMARY.END_TIME,INFO_PRIMARY.MSP_IS_SES_TB_RSMD,INFO_PRIMARY.IS_QTA_RSVD,INFO_PRIMARY.IS_PGS_VW_ALWD,INFO_PRIMARY.MSP_IS_SES_TB_ST,INFO_PRIMARY.IS_MKT_VDO,INFO_PRIMARY.IS_TRAILER,INFO_PRIMARY.HLP_VDO,\
								INFO_PRIMARY.VOD_CTLG_ID,INFO_PRIMARY.VOD_PRG_ID,INFO_PRIMARY.VOD_GRP_PRG_ID, \
								INFO_PRIMARY.THB_NAIL,INFO_PRIMARY.BROD_ST_TM,INFO_PRIMARY.IS_REC_SHARE,INFO_PRIMARY.SER_TYP,INFO_PRIMARY.BOOK_DEV,INFO_PRIMARY.IS_SYS_SHARE,INFO_PRIMARY.OFFER_ID ,INFO_PRIMARY.RM_PLY_CNT,INFO_PRIMARY.LOC_PLY_BK,INFO_PRIMARY.SRC_URL,INFO_PRIMARY.PRG_FN_DNL_SZ_BYT,INFO_PRIMARY.MSP_SES_TYP,INFO_PRIMARY.HEAD_PUR_VIEWD "
#ifdef XTVSER_FEATURE_BDL
								",INFO_PRIMARY.SRGY_BDL ,INFO_PRIMARY.CE_POS_TE ,INFO_PRIMARY.PRG_EXP_LOW_BYT ,INFO_PRIMARY.BDL_MGR_STAT ,INFO_PRIMARY.LST_TRA_TM,INFO_PRIMARY.CHK_POLICY,INFO_PRIMARY.IS_DAT_CONT "

#endif
							   "FROM INFO_PRIMARY ORDER BY INFO_PRIMARY.PRG_ID;";

		char copyTable[] = "INSERT INTO RAMDB.INFO_TEMP SELECT * FROM RAMDB.INFO_TEMP1";

		char dropTable[] = "DROP TABLE RAMDB.INFO_TEMP1;";


	status = DBENGINE_API_Open(TEMP_TABLE_SQLITE_CTLG_DB_PATH,
							 (DBENGINE_API_DbContext**)(&sqliteRAMhandle));

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "Failed to open the db in RAM,status=0x%x",status);
		return X_ERROR;
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u, "Opened the db in RAM,sqliteRAMhandle=0x%x",sqliteRAMhandle);
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlitehandle,attachTable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "Failed to attach the db in RAM", status);
		return X_ERROR;
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u, "Successfully attached DB in RAM");
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlitehandle,createTable1,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "Failed to create temp1 in RAM.status=0x%x",status);
		(void) DBENGINE_API_Errmsg((DBENGINE_API_DbContext*) sqlitehandle,(char**)&err_msg);
		XDEBUG_ERROR_1(0u, "failed in  Insert the table in RAM err is %s",err_msg);
		return X_ERROR;
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u, "Successfully created table temp1 in RAM");
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlitehandle,createTable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "Failed to create the table in RAM.status=0x%x",status);
		return X_ERROR;
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u, "Successfully created table in RAM");
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlitehandle,copyTable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "Failed to Insert the table in RAM.status=0x%x",status);
		(void) DBENGINE_API_Errmsg((DBENGINE_API_DbContext*) sqlitehandle,(char**)&err_msg);
		XDEBUG_ERROR_1(0u, "failed in  Insert the table in RAM err is %s",err_msg);
		return X_ERROR;
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u, "Successfully insert table in RAM");
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlitehandle,alterTable,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "Failed to Insert the table in RAM.status=0x%x",status);
		return X_ERROR;
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u, "Successfully insert table in RAM");
	}

	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlitehandle,alterTable1,NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "Failed to Drop the table in RAM.status=0x%x",status);
		return X_ERROR;
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u, "Successfully dropped table in RAM");
	}


	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlitehandle,dropTable,NULL,0,NULL);


	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "Failed to DBENGINE_API_Prepare in RAM,status=0x%x",status);
		return X_ERROR;
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u, "Successfully dropped table in RAM");
	}


	status = DBENGINE_API_Prepare((DBENGINE_API_DbContext*)sqlitehandle,(char *)selectTable,(strlen(selectTable) + 1),&pStmt,(void*) 0);

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "Failed to DBENGINE_API_Prepare in RAM,status=0x%x",status);
		return X_ERROR;
	}

	XDEBUG_LOW_REPORT_0(0u, "Successfully prepared in RAM");


	while(DBENGINE_API_STATUS_ROW == DBENGINE_API_Step(pStmt))
	{
		status = DBENGINE_API_ColumnInt(pStmt,0,&intermediataVal);
		if( DBENGINE_API_STATUS_OK == status )
		{
			XDEBUG_LOW_REPORT_1(0u, "program handle received is %d",intermediataVal);
			addProgHandleToMasterList(intermediataVal);
		}
		else
		{
			XDEBUG_ERROR_0(0u, "Failed to getprogram handle from RAM Table");
		}
	} /* end of While loop */

	status = DBENGINE_API_Finalize(pStmt);

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "Failed to DBENGINE_API_Finalize in RAM,status=0x%x",status);
		return X_ERROR;
	}

	initFreeList();

	CATALOG_PrepareSqliteStatements();
	CATALOG_GetEventRefAndOthers();

	XDEBUG_LOW_REPORT_0(0u, "Completed");
	return X_OK;

}


PRVFUNC XSTATUS CATALOG_InitTablesandTriggers()
{

	XDEBUG_DEFINE_FUNC(CATALOG_InitTablesandTriggers)
	SYSTEM_STATUS status = 0;

	//int number = 0;

	//sqlite_handle = &number;

	status = DBENGINE_API_Open(TEMP_SQLITE_CTLG_DB_PATH,
							  (DBENGINE_API_DbContext**)(&sqlitehandle));

	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "Failed in DBENGINE_API_Open status=0x%x",status);
		return X_ERROR;
	}

	XDEBUG_LOW_REPORT_1(0u, "Sqlite handle received in CATALOG_InitTablesandTriggers is 0x%x\n",sqlitehandle);

	/*Set the journal mode to off*/
	status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlitehandle,"PRAGMA journal_mode=OFF;",NULL,0,NULL);

	/*We need to set few more macros, but it will be later done in MSDB, so won't do it here*/
	status |= DBENGINE_API_Exec((DBENGINE_API_DbContext*)sqlitehandle,"PRAGMA foreign_keys=ON;",NULL,0,NULL);

	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}


	/*To creater collation and custom functions*/
	CATALOG_CreateSqliteCustomFunc();

	/* TODO: replace with a do-while(0) and replace the if nesting with break */
	/*Now let's create tables and triggers*/
	if( X_OK == CATALOG_CreatePrimaryTable(sqlitehandle))
	{

	}
	else
	{
		XDEBUG_ERROR_0(0u, "Failed to create primary table");
		return X_ERROR;
	}

	/*Try RAM table related stuff here*/

	CreateRAMTableHere();

	return X_OK;
}

PRVFUNC XSTATUS CATALOG_SqliteTerm()
{
	XDEBUG_DEFINE_FUNC(CATALOG_SqliteTerm)
	SYSTEM_STATUS status = 0;

	status = DBENGINE_API_Close((DBENGINE_API_DbContext*)sqlitehandle);
	if( DBENGINE_API_STATUS_OK != status )
	{
		return X_ERROR;
	}
	return X_OK;
}

PRVFUNC XSTATUS CATALOG_CreateSqliteCustomFunc(void)
{
		XDEBUG_DEFINE_FUNC(CATALOG_CreateSqliteCustomFunc)
		SYSTEM_STATUS db_status;
		XSTATUS stat;
		int *sqlite_handle;
		int i;

		stat = CATALOG_GetSqliteHandle(&sqlite_handle);

	for (i = 0; i<NUM_CUSTOM_FUNCS; i++)
	{
		XTV_SQLite_Funcs *f = &(funcs[i]);
		switch (f->type) {
			case COLLATION:
				db_status = DBENGINE_API_Collation((DBENGINE_API_DbContext*)sqlitehandle, f->name,
						NULL,f->funcPtr);
				if (db_status != DBENGINE_API_STATUS_OK)
				{
					printf("Collation() creation failed for %s \n",f->name);
					return X_ERROR;
				}
				break;
			case CUSTOM_FUNC:
				db_status = DBENGINE_API_Create_Function((DBENGINE_API_DbContext*)sqlitehandle,
						f->name, f->num_params,DBENGINE_API_ENCODING_UTF8,f->pApp,
						f->funcPtr,NULL,NULL);
				 if (db_status != DBENGINE_API_STATUS_OK)
				 {
					 printf("Func creation failed for %s",f->name);
					 return X_ERROR;
				 }

				break;
			default:
				printf("wrong functon type ?");
				return X_ERROR;
		}
	}
	return X_OK;


#if 0

		/*TODO: Consider putting the below code in a loop that uses array of f ptrs and calls DBENGINE_API_Collation and DBENGINE_API_CreateFunction */
		XDEBUG_LOW_REPORT_0(0u, "Registering the collation function");
		db_status = DBENGINE_API_Collation(sqlitehandle, "TimeCmp",   NULL,Sqlite_sortTimeInternal);

		if( DBENGINE_API_STATUS_OK != db_status )
		{
			XDEBUG_ERROR_1(0u, "Registering the collation TimeCmp failed with status  = %d", db_status);
			stat = X_ERROR;
		}

		db_status = DBENGINE_API_Collation(sqlitehandle, "EvNameAZ",	NULL,Sqlite_sortEventNameAZ);

		if( DBENGINE_API_STATUS_OK != db_status )
		{
			XDEBUG_ERROR_1(0u, "Registering the collation failed with status = %d", db_status);
			stat = X_ERROR;

		}
		db_status = DBENGINE_API_Collation(sqlitehandle, "AlpbhabetCmp",	NULL,Sqlite_sortEventNameAlpbhabetical);

		if( DBENGINE_API_STATUS_OK != db_status )
		{
			XDEBUG_ERROR_1(0u, "Registering the collation failed with status = %d", db_status);
			stat = X_ERROR;

		}
		/*TODO , sqlite does not support collation for BLOB types*/
		db_status = DBENGINE_API_Collation(sqlitehandle, "LocatorCmp", NULL,Sqlite_sortLocator);

		if( DBENGINE_API_STATUS_OK != db_status )
		{
			XDEBUG_ERROR_1(0u, "failed Registering the collation LocatorCmp with status = %d", db_status);
			stat = X_ERROR;
		}
		else
		{
			XDEBUG_LOW_REPORT_0(0u, "Registering the collation LocatorCmp success");
		}

		db_status = DBENGINE_API_CreateFunction(sqlitehandle, "Sqlite_IsEventPast",p,2,Sqlite_IsEventPast);

		if( DBENGINE_API_STATUS_OK != db_status )
		{
			XDEBUG_ERROR_1(0u, "create function  failed with status = %d", db_status);
			stat = X_ERROR;

		}

			db_status = DBENGINE_API_CreateFunction(sqlitehandle, "ValidatRBCutPos",p,2,Sqlite_ValidateRBCutPos);

		if( DBENGINE_API_STATUS_OK != db_status )
		{
			XDEBUG_ERROR_1(0u, "create function  failed with status = %d", db_status);
			stat = X_ERROR;

		}
			db_status = DBENGINE_API_CreateFunction(sqlitehandle, "ValidateRBLoc",p,2,Sqlite_ValidateRBLocator);

		if( DBENGINE_API_STATUS_OK != db_status )
		{
			XDEBUG_ERROR_1(0u, "create function  failed with status = %d", db_status);
			stat = X_ERROR;

		}

		db_status = DBENGINE_API_CreateFunction(sqlitehandle, "ValidateDestLoc",p,2,Sqlite_ValidateDestLocator);

		if( DBENGINE_API_STATUS_OK != db_status )
		{
			XDEBUG_ERROR_1(0u, "create function  failed with status = %d", db_status);
			stat = X_ERROR;

		}

		db_status = DBENGINE_API_CreateFunction(sqlitehandle, "ValidateRB_FG",p,4,Sqlite_ValidateRB_FG);

		if( DBENGINE_API_STATUS_OK != db_status )
		{
			XDEBUG_ERROR_1(0u, "create function  failed with status = %d", db_status);
			stat = X_ERROR;

		}


#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY

		db_status = DBENGINE_API_CreateFunction(sqlitehandle, "ValidateCompatibilityKey",p,1,Sqlite_ValidatePlayabilityCode);

		if( DBENGINE_API_STATUS_OK != db_status )
		{
			XDEBUG_ERROR_1(0u, "create function  failed with status = %d", db_status);
			stat = X_ERROR;

		}
#endif

	db_status = DBENGINE_API_CreateFunction(sqlitehandle, "FileAccessible",p,1,Sqlite_IsFileAvailable_Accessible);

	if( DBENGINE_API_STATUS_OK != db_status )
	{
		XDEBUG_ERROR_1(0u, "create function  failed  with status = %d", db_status);
		stat = X_ERROR;

	}

	db_status = DBENGINE_API_CreateFunction(sqlitehandle, "GetTriggertime",p,9,Sqlite_GetTriggerTime);

	if( DBENGINE_API_STATUS_OK != db_status )
	{
		XDEBUG_ERROR_1(0u, "create function  failed for Sqlite_GetTriggerTime with status = %d", db_status);
		stat = X_ERROR;
        }
#if 0
	db_status = DBENGINE_API_CreateFunction(sqlitehandle, "GetCurrenttime",p,0,Sqlite_GetCurrentTimeAddr);

	if( DBENGINE_API_STATUS_OK != db_status )
	{
		XDEBUG_ERROR_1(0u, "create function  failed  with status = %d", db_status);
		stat = X_ERROR;
	}
#endif
	db_status = DBENGINE_API_CreateFunction(sqlitehandle, "RefMatchLocator",p,4,Sqlite_isEventRefMatchLocator);

	if( DBENGINE_API_STATUS_OK != db_status )
{
			XDEBUG_ERROR_1(0u, "create function  failed  with status = %d", db_status);
			stat = X_ERROR;
	}


	db_status = DBENGINE_API_Collation(sqlitehandle, "TriggerTimeComp",	NULL,Sqlite_sortTriggerTime);

	if( DBENGINE_API_STATUS_OK != db_status )
	{
		XDEBUG_ERROR_1(0u, "Registering the collation failed  with status = %d", db_status);
		stat = X_ERROR;

	}



	return stat;
	#endif

}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS CATALOG_GetSqliteHandle(_out_ int **hdl)
/*!<
  \Description: This function enables other APIS in catalogue comp to get db
  \				handle
  \Parameters:
	   hdl - out param.
  \Returns:
\*---------------------------------------------------------------------------*/
{
	*hdl = sqlitehandle;
	//myprintf("\nIn CATALOG_GetSqliteHandle,hdl=0x%x,sqlite_handle=0x%x\n",*hdl,sqlitehandle);
	if(sqlitehandle == NULL)
		return X_ERROR;
	return X_OK;
}


#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY

PRVFUNC void Sqlite_ValidatePlayabilityCode(DBENGINE_API_DbContext  *ctx, int nargs,char **values)
{

	XDATA *key_buf_data;
	key_buf_data = (XDATA *) sqlite3_value_blob((values[0]));
	XUCHAR out_desc[E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH];
	XULONG out_desc_len = E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH;
	XSTATUS stat;

	if ((key_buf_data->data == XNULL)||(key_buf_data->length == 0))
	{
		sqlite3_result_int(ctx, 1);
	}
	else
	{

		//stat = XCA_CheckPlayabilityCode( key_buf_data, out_desc,( XUSHORT *) &out_desc_len);

		/* the second byte of the out_desc is the result of the validation (see n3t060.h) */
		if ((stat == X_OK) && (out_desc[2] == E_XCA_IS_COMPATIBLE))
		{
			sqlite3_result_int(ctx, 0);
		}

		else
		{

			sqlite3_result_int(ctx, 1);
		}




	}


}
#endif

/* same logic as EVENT_IsPast() from event.c file */
PRVFUNC void Sqlite_IsEventPast(DBENGINE_API_DbContext	*ctx, int nargs,char **values)
{

	XDEBUG_DEFINE_FUNC(Sqlite_IsEventPast)
	XTIME TimeExtd ;
	XDURATION duration;
	XSTATUS stat = X_OK;
	XTIME end_time = XTIME_NULL; ;
	XTIME current_time = XTIME_NULL;
	int32_t extd;

	XDEBUG_APIENTER_0(0u, "(void)");

	/* TODO: What is the handling for less reqd args   */
	if (nargs <2 )
	{
		XDEBUG_ERROR_0(0u, "num of args less than 2");
	}

	extd =  sqlite3_value_int(values[0]);
	XDEBUG_LOW_REPORT_1(0u, "arg 1 is %d",extd);

	duration =   sqlite3_value_int(values[1]);
	XDEBUG_LOW_REPORT_1(0u, "arg 2 is %d",duration);

	TimeExtd.milli = 0;
	TimeExtd.time = extd;

	stat = TDATE_GetCurrent(&current_time);

	/*get program end time*/
	end_time.time = 0;
	end_time.milli = 0;

	if (stat == X_OK)
		end_time = TDATE_Add (TimeExtd, duration);
	/*if program ended before current_time*/

	if ( (TDATE_Diff (end_time, current_time) <= 0))
	{
		sqlite3_result_int(ctx, 1);
		XDEBUG_LOW_REPORT_0(0u, "1 is set after comp\n");
	}
	else
	{
		sqlite3_result_int(ctx, 0);
		XDEBUG_LOW_REPORT_0(0u, "0 is set after comp\n");
	}
}
PRVFUNC void Sqlite_RB_BodyOnlyChk(DBENGINE_API_DbContext	*ctx, int nargs,char **values)
{

	RB_HANDLE		rbHandle;
	XDURATION			real_cut_position = XDURATION_NULL;
	XDURATION  end_offset;
	XSTATUS stat;
	char* file_url;
	XCHAR				playingRbFileName[XFILE_NAME_MAX_LEN];
	XBOOL				IsFirstRB = XFALSE;
	XBOOL				RbIsInSplit=XFALSE;

	//printf("in Sqlite_RB_BodyOnlyChk \n");

	rbHandle=sqlite3_value_int(values[0]);
	end_offset=sqlite3_value_int(values[1]);
	file_url=sqlite3_value_text(values[2]);
	//printf("file url is %s \n",file_url);

	if ((rbHandle!=RB_HANDLE_ILLEGAL) && (rbHandle >= RB_MIN_HANDLE)	&& (rbHandle<RB_MAX_HANDLE))
	{

		/* Get playing file name */
		stat = RbGetPlayFileName ( rbHandle, (XUCHAR *)playingRbFileName );
		if(stat==X_OK)
		{
			stat = RbGetIsInSplit(rbHandle, &RbIsInSplit);

		}

		if(stat==X_OK)
		{
			IsFirstRB = ((RbIsInSplit==XTRUE) && strcmp((char *)playingRbFileName,file_url)==0);

		}

		if(stat==X_OK)
		{
			if(IsFirstRB)
			{
				stat = RbGetLastSplitCutPosition(rbHandle, &real_cut_position);
			}
			else
			{
				stat = RbGetLastCutPosition(rbHandle, &real_cut_position);
			}
		}


		if ( (stat == X_OK) && ( real_cut_position > end_offset))

		{
			sqlite3_result_int(ctx, 0);
		}
		else{

			sqlite3_result_int(ctx, 1);
		}

	}

	else{
		sqlite3_result_int(ctx, 0);
	}



}

PRVFUNC void Sqlite_ValidateRBCutPos(DBENGINE_API_DbContext	*ctx, int nargs,char **values)
{

	XDEBUG_DEFINE_FUNC(Sqlite_ValidateRBCutPos)

	RB_HANDLE		rbHandle;
	XDURATION			real_cut_position = XDURATION_NULL;
	XDURATION  end_offset;
	XSTATUS stat;

	XDEBUG_APIENTER_0(0u, "(void)");

	rbHandle = sqlite3_value_int(values[0]);

	end_offset = sqlite3_value_int(values[1]);


	if ((rbHandle!=RB_HANDLE_ILLEGAL) && (rbHandle >= RB_MIN_HANDLE)	&& (rbHandle<RB_MAX_HANDLE))
	{
		stat = RbGetLastCutPosition(rbHandle, &real_cut_position);

		if ( (stat == X_OK) && ( real_cut_position > end_offset))

		{
			sqlite3_result_int(ctx, 0);
		}
		else{

			sqlite3_result_int(ctx, 1);
		}

	}

	else{
		sqlite3_result_int(ctx, 0);
	}
}

PRVFUNC void Sqlite_ValidateRBLocator (DBENGINE_API_DbContext	*ctx, int nargs,char **values)
{

	XDEBUG_DEFINE_FUNC(Sqlite_ValidateRBLocator)


	XSTATUS stat;
	XPVR_RB_HANDLE xpvr_rb_handle = XPVR_RB_HANDLE_ILLEGAL;
	int result = 0;
	XUCHAR rb_id;
	RB_HANDLE rb_handle = RB_HANDLE_ILLEGAL;
	XLOCATOR dest_locator;
	int num_clients = 0;
	int i;
	XCLIENT_ID destination_clients[XPVR_MAX_DESTINATIONS];
	XCLIENT_ID catalog_client_ID ;

	XDEBUG_APIENTER_0(0u, "(void)");

	rb_id = (XUCHAR)sqlite3_value_int(values[0]);

	catalog_client_ID = sqlite3_value_int(values[1]);

	XDEBUG_HIGH_REPORT_2(0u, "rb id is %d , client id is %d ",rb_id,catalog_client_ID);


	stat = RB_GetPvrRbHandleByRbId(rb_id, &xpvr_rb_handle);


	if (stat == X_OK) {

		XDEBUG_HIGH_REPORT_1(0u, "inside if  stat = %d",stat);

		stat = RB_GetHandleByPvrRbHandle(xpvr_rb_handle, &rb_handle);
	}

	XDEBUG_HIGH_REPORT_1(0u, "outside if  stat = %d",stat);

	if (stat == X_OK) {
		stat = RB_GetDestination (rb_handle, &dest_locator);
	}

	if (stat!=X_OK)  {
		sqlite3_result_int(ctx, 1);
		XDEBUG_HIGH_REPORT_0(0u, " result 1 ");
	}
	else
	{
		stat = XPVR_GetDestinationClients(&dest_locator, &num_clients, destination_clients);
		if (stat!=X_OK)	{
			result = 1;
			//	sqlite3_result_int(ctx, 1);
		}
		else {

			XDEBUG_HIGH_REPORT_1(0u, " num of clients %d",num_clients);
			/* check whether the program is a FG recording belonging to the catalog client */
			for (i = 0; i< num_clients; i++) {
				if (destination_clients[i] == catalog_client_ID) {

					result= 1;

				}
			}

		}

		if (result == 1)
		{
			sqlite3_result_int(ctx, 1);
			XDEBUG_HIGH_REPORT_0(0u, " Sqlite_ValidateRBLocator result 1");
		}
		else
		{
			sqlite3_result_int(ctx, 0);
			XDEBUG_HIGH_REPORT_0(0u, " Sqlite_ValidateRBLocator result 0");
		}
	}
}



PRVFUNC void Sqlite_ValidateDestLocator (DBENGINE_API_DbContext	*ctx, int nargs,char **values)
{
	XDEBUG_DEFINE_FUNC(Sqlite_ValidateDestLocator)
	XSTATUS stat;
	XPVR_DEST_ID destID ;
	XLOCATOR dest_locator;
	XCLIENT_ID destination_clients[XPVR_MAX_DESTINATIONS];
	XCLIENT_ID catalog_client_ID ;
	int i =0;

	int num_clients = 0;
	int result = 0;

	XDEBUG_APIENTER_0(0u, "(void)");

	destID = (XPVR_DEST_ID)sqlite3_value_int(values[0]);
	catalog_client_ID = (XCLIENT_ID)sqlite3_value_int(values[1]);

	stat = XCATALOG_ConvertDestIdToDestLocator(destID, &dest_locator);
	if (stat!=X_OK)  {

		result = 1;
	}

	else{

		stat = XPVR_GetDestinationClients(&dest_locator, &num_clients, destination_clients);
		if (stat!=X_OK)	{
			result = 1;
		}
		else {
			/* check whether the program is a FG recording belonging to the catalog client */
			for (i = 0; i< num_clients; i++) {
				if (destination_clients[i] == catalog_client_ID) {

					result= 1;

				}
			}

		}
	}

	if (result == 1){

		sqlite3_result_int(ctx, 1);
		XDEBUG_HIGH_REPORT_0(0u, " Sqlite_ValidateDestLocator result 1 ");
	}
	else{

		sqlite3_result_int(ctx, 0);

		XDEBUG_HIGH_REPORT_0(0u, " Sqlite_ValidateDestLocator result 0 ");
	}

}
/* Sqlite_ValidateRB_FG is used by APPFUNC_SqlitefilterReviewBufferAndFG*/


PRVFUNC void Sqlite_ValidateRB_FG (DBENGINE_API_DbContext	*ctx, int nargs,char **values)
{

	RB_HANDLE			rbHandle=RB_HANDLE_ILLEGAL;
	XSTATUS stat;
	XPVR_DEST_ID		progDestID = XPVR_DEST_ID_ILLEGAL;
	XLOCATOR			RBdestLocator;
	XPVR_DEST_ID		RbDestID = XPVR_DEST_ID_ILLEGAL;
	XBOOL				isInFilter=XTRUE;

	XBOOL		isRB = XFALSE;
	XULONG chRB_ID ;
	XPVR_RB_HANDLE		filterPvrRbHandle=XPVR_RB_HANDLE_ILLEGAL;
	XPVR_RB_HANDLE		pvrRbHandle=XPVR_RB_HANDLE_ILLEGAL;

	//myprintf("in function Sqlite_ValidateRB_FG\n");

	rbHandle = (RB_HANDLE)sqlite3_value_int(values[0]);

	progDestID = (XPVR_DEST_ID)sqlite3_value_int(values[1]);

	isRB = (XBOOL)sqlite3_value_int(values[2]);

	chRB_ID = (XULONG)sqlite3_value_int(values[3]);
	//myprintf("in function Sqlite_ValidateRB_FG,rbHandle=%d,progDestID=%d,chRB_ID=%d\n",rbHandle,progDestID,isRB,chRB_ID);


	if ( rbHandle!=RB_HANDLE_ILLEGAL
	&& ( (rbHandle == RB_MIN_HANDLE) || (rbHandle > RB_MIN_HANDLE) )
	&& rbHandle<RB_MAX_HANDLE)
	{
		/* Have progDestID already */
		if ( progDestID!=XPVR_DEST_ID_ILLEGAL){
			stat = RB_GetDestination(rbHandle,&RBdestLocator);
			if (stat == X_OK)
				stat = XCATALOG_ConvertDestLocatorToDestId(&RBdestLocator, &RbDestID);
			if (stat == X_OK &&
					(RbDestID!=progDestID && RbDestID!=XPVR_DEST_ID_ILLEGAL ) &&
					progDestID != XPVR_DEST_ID_ANY )
			{
				isInFilter = XFALSE;
			}
		}
	}

	//myprintf("\nSqlite_ValidateRB_FG1");

	if (stat == X_OK && isInFilter == XTRUE && isRB==1 ) {
		stat = RB_GetPvrRbHandle(rbHandle, &filterPvrRbHandle);

		pvrRbHandle = chRB_ID;
		if (stat == X_OK && filterPvrRbHandle!=pvrRbHandle && filterPvrRbHandle!=XPVR_RB_HANDLE_ILLEGAL)
			isInFilter = XFALSE;
	}
	//myprintf("\nSqlite_ValidateRB_FG2");


	if (isInFilter == XTRUE){
		sqlite3_result_int(ctx, 1);
		//myprintf("\nSqlite_ValidateRB_FG3");
	}

	else{

		sqlite3_result_int(ctx, 0);
		//myprintf("\nSqlite_ValidateRB_FG4");

	}



}
PUBFUNC int Sqlite_sortLocator(void *foo, int len, void * data1, int len2, void *data2)
{
	XDEBUG_DEFINE_FUNC(Sqlite_sortLocator)
	XLOCATOR_EVENT	event_locator1;
	XLOCATOR_EVENT	event_locator2;
	XLONG result = 0;

	XSTATUS stat;

	XDEBUG_APIENTER_0(0u, "(void)");

	memcpy((char*)&event_locator1,(char*)data1,len);
	memcpy((char*)&event_locator2,(char*)data2,len2);

	stat = XMW_LOCATOR_EVENT_Compare(&event_locator1, &event_locator2, &result);
	XDEBUG_ASSERT (stat == X_OK);

	XDEBUG_LOW_REPORT_1(0u, "result is %d",result);
	return result;


}


PRVFUNC void Sqlite_GetTriggerTime (DBENGINE_API_DbContext	*ctx, int nargs,char **values)
{
	/*This function takes the following arguments:
	  E_XCATALOG_PROP_START_TIME_EXTENDED
	  E_XCATALOG_PROP_DISAPPEARED
	  E_XCATALOG_PROP_DURATION_EXTENDED
	  E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED
	  E_XCATALOG_PROP_DURATION
	  E_XCATALOG_PROP_INTERNAL_RECORD_STATUS
	  E_XCATALOG_PROP_INTERNAL_REMIND_STATUS
	  E_XCATALOG_PROP_IS_ENABLE_GT_USE
	  E_XSETUP_PROP_START_RECORD_GUARD_TIME
	  E_XSETUP_PROP_TIME_BEFORE_TUNE */

	XULONG start_time_extd=0;
	XDURATION setup_startRecGuardTime=0;
	XBOOL isEnableGtUse=XFALSE;
	XBOOL isManRec = XFALSE;
	XDURATION	duration_extd = XDURATION_NULL;
	XDURATION	duration = XDURATION_NULL;
	XDURATION	temp_duration = XDURATION_NULL;
	XDURATION 	conflictResolutionTime=XDURATION_NULL;
	XSTATUS stat = X_OK;
	XBOOL is_disappeared = XFALSE;
	XBOOL	is_wait_for_resched = XFALSE;

	E_INTERNAL_REC rec_stat;
	E_INTERNAL_REMIND remind_stat;
	XTIME trigger_time;
	XUCHAR time_str[18];
	XUCHAR byte[8];

	//myprintf ("in Sqlite_GetTriggerTime:args %d\n",nargs);

	memset(time_str,'\0',18);

	start_time_extd = sqlite3_value_int(values[0]);   				//E_XCATALOG_PROP_START_TIME_EXTENDED
	is_disappeared = (XBOOL)sqlite3_value_int(values[1]);			// E_XCATALOG_PROP_DISAPPEARED
	duration_extd = (XDURATION)sqlite3_value_int(values[2]);			// E_XCATALOG_PROP_DURATION_EXTENDED
	is_wait_for_resched =(XBOOL) sqlite3_value_int(values[3]); 		// E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED
	duration = (XDURATION)sqlite3_value_int(values[4]);
	rec_stat = (E_INTERNAL_REC)sqlite3_value_int(values[5]); 		//E_XCATALOG_PROP_INTERNAL_RECORD_STATUS
	remind_stat = (E_INTERNAL_REMIND)sqlite3_value_int(values[6]); 	//E_XCATALOG_PROP_INTERNAL_REMIND_STATUS
	isEnableGtUse = (XBOOL) sqlite3_value_int(values[7]);  			//E_XCATALOG_PROP_IS_ENABLE_GT_USE
	isManRec = (XBOOL) sqlite3_value_int(values[8]);


	trigger_time.milli =0;
	trigger_time.time = start_time_extd;

	if (is_disappeared == XTRUE)
	{
		trigger_time = TDATE_Add(trigger_time, duration_extd);

	}
	else
	{
		if (XTRUE == is_wait_for_resched &&  E_INTERNAL_REC_TO_RECORD == rec_stat )
		{
			trigger_time = TDATE_Add(trigger_time, duration);
		}
		else if (remind_stat== E_INTERNAL_REM_REMINDED )
		{
			trigger_time = TDATE_Add(trigger_time, duration_extd);
		}
		else if((rec_stat==E_INTERNAL_REC_TO_RECORD )||
				(rec_stat==E_INTERNAL_REC_START_REQ )||
				(rec_stat==E_INTERNAL_REC_RECORDING )||
				(rec_stat==E_INTERNAL_REC_STOP_REQ ) ||
				(remind_stat== E_INTERNAL_REM_TO_REMIND))
		{

			if (remind_stat== E_INTERNAL_REM_TO_REMIND)
			{

				XSETUP_GetTimeBeforeReminder (&temp_duration);
				trigger_time = TDATE_Add(trigger_time, -1*temp_duration);
				//myprintf("To Remind ,time before reminder %d, trigger time %d\n",temp_duration,trigger_time);

			}
			else {
				//need checking for manul recording also
				stat = XSETUP_GetTimeBeforeRecord(&temp_duration);
				//myprintf("time before record %d\n",temp_duration);
				stat = XSETUP_GetConflictResolutionTime (&conflictResolutionTime);
				//myprintf("conflict reasolutiontime %d\n",conflictResolutionTime);

				if ((isManRec== XFALSE)&&(isEnableGtUse== XTRUE))
				{
					stat = XSETUP_GetStartRecordGuardTime(&setup_startRecGuardTime);


					//myprintf(" XSETUP_GetStartRecordGuardTime %d\n",setup_startRecGuardTime);
				}
				temp_duration = max (temp_duration,setup_startRecGuardTime);
				temp_duration = max (temp_duration, conflictResolutionTime);
				trigger_time=TDATE_Add(trigger_time,( -1) * temp_duration);

			}

		}
		else
		{
			trigger_time = TDATE_Add(trigger_time, duration_extd);
			//myprintf("ghost event : durextd %d, trigger time %d \n",duration_extd,trigger_time);

		}
	}

	//myprintf("progHdl %d, trigger time.time is %ld , milli is %ld\n",progHdl,trigger_time.time,trigger_time.milli);

	//sqlite3_result_blob(ctx,&trigger_time,sizeof(trigger_time) );
#if 0
	time64bit =0;

	time64bit = ((long long int)trigger_time.time) << 32 ;
	time64bit |= (long long int)trigger_time.milli;

	myprintf(" 64 bit time is %lld \n",time64bit);
#endif

	byte[0] = (XUCHAR)((trigger_time.time&0xFF000000)>>24);
	byte[1] = (XUCHAR)((trigger_time.time&0x00FF0000)>>16);
	byte[2] = (XUCHAR)((trigger_time.time&0x0000FF00)>>8);
	byte[3] = (XUCHAR)(trigger_time.time&0x000000FF);

	byte[4] = (XUCHAR)((trigger_time.milli&0xFF000000)>>24);
	byte[5] = (XUCHAR)((trigger_time.milli&0x00FF0000)>>16);
	byte[6] = (XUCHAR)((trigger_time.milli&0x0000FF00)>>8);
	byte[7] = (XUCHAR)(trigger_time.milli&0x000000FF);


	sprintf(time_str,"%02X%02X%02X%02X%02X%02X%02X%02X",byte[0],byte[1],byte[2],byte[3],
			byte[4],byte[5],byte[6],byte[7]);

	sqlite3_result_text(ctx,time_str,strlen((char *)time_str),-1);


}




PRVFUNC void Sqlite_IsFileAvailable_Accessible (DBENGINE_API_DbContext	*ctx, int nargs,char **values)
{


	//myprintf("Sqlite_IsFileAvailable_Accessible is called\n");

#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO	device_search_info;
	XDEVMAN_LOGICAL_DEVICE_HANDLE		device_handle;
	XDEVMAN_LOGICAL_DEVICE_INFO 		device_info;
	XUCHAR	disk_label[XCATALOG_DISK_LABEL_LEN];
	XSTATUS status;
	XUCHAR *pdisk_label;

	#define XCATALOG_INTERNAL_DISK_LABEL	"INTERNAL.DSK"


	/*consider the checking for the property E_XCATALOG_PROP_IS_FILE_AVAILABLE*/

	/*For external disks, E_XCATALOG_PROP_IS_FILE_ACCESSIBLE is not implemented and hence not considered for sqlite DB*/

	pdisk_label = sqlite3_value_text(value[0]);

	memcpy(disk_label,pdisk_label,strlen(pdisk_label));

	if ( (disk_label[0] != '\0')  &&
		 (strcmp(disk_label, XCATALOG_INTERNAL_DISK_LABEL) != 0) )
	{

	device_search_info.key = E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LABEL;

	strcpy(device_search_info.value.diskLabel, disk_label);

	status = XDEVMAN_FindLogicalDeviceHandle(&device_search_info, &device_handle);
	if (status == XSTATUS_OK)
	{
			status = XDEVMAN_GetDeviceInfo(device_handle, &device_info);
			XERR_GO(status == XSTATUS_OK);
			if (device_info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE)
			{
				sqlite3_result_int(ctx, 1);
			}
			else{
					sqlite3_result_int(ctx, 0);

				}
		}
	else
	{
			sqlite3_result_int(ctx, 0);

	}

	}else
		{

		sqlite3_result_int(ctx, 1);

		}

#else

	/*E_XCATALOG_PROP_IS_FILE_AVAILABLE is always true for internal disks.Hence not checked here*/

	/*For internal disks, E_XCATALOG_PROP_IS_FILE_ACCESSIBLE is  implemented */

#ifdef XTVSER_FEATURE_GPM

	XDEVMAN_LOGICAL_DEVICE_INFO		device_info;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT							pReturnedDevicesNum;



	status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL, phLDevices, &pReturnedDevicesNum);
	XERR_GO(status == X_OK);

	status = XDEVMAN_GetDeviceInfo(phLDevices[0], &device_info);
	XERR_GO(status == XSTATUS_OK);

	if (device_info.DeviceStates.DiskStates.PowerState == E_XDEVMAN_POWER_STATE_ON)
	{
		  sqlite3_result_int(ctx, 1);
	}
	else
	{
		sqlite3_result_int(ctx, 0);


	}


#else

    /*in all other projects (excluding Shrek) file is always accessible*/
   sqlite3_result_int(ctx, 1);

#endif /*XTVSER_FEATURE_GPM*/



#endif

}

PUBFUNC void Sqlite_isEventRefMatchLocator (DBENGINE_API_DbContext	*ctx, int nargs,char **values)
{


	/* 4 arguments to this function*/
	/*START TIME, DURATION , time->time, time->milli*/
	XTIME currentTime = XTIME_NULL;
	XTIME eventStartTime = XTIME_NULL;
	XDURATION eventDuration = XDURATION_NULL;
	XULONG diff = 0;
	XTIME	locatorTime;
	XBOOL isMatch = XFALSE;
	XBOOL  is_time_available = XFALSE;
	XSTATUS stat;


	eventStartTime.milli =0;
	eventStartTime.time = sqlite3_value_int(values[0]);
	eventDuration = sqlite3_value_int(values[1]);
	locatorTime.time = sqlite3_value_int(values[2]);
	locatorTime.milli =  sqlite3_value_int(values[3]);

	if (TDATE_Compare(eventStartTime,locatorTime) > 0)
		   diff = eventStartTime.time - (locatorTime).time;
	else
		   diff = (locatorTime).time - eventStartTime.time;

	 isMatch = (diff <= EVENT_TIME_RANGE_IN_SEC) ? XTRUE : XFALSE;

	   /*  SKY says that an event ref which has passed may be used again (e.g. for a */
	   /*  unexpected previously unscheduled event) even within the EVENT_TIME_RANGE_IN_SEC. */
	   /*  This results in an exception. If the found record is in the past then we */
	   /*  only match if it's at the same time exactly. */

	   /*  test for the exception */
	  if (isMatch == XTRUE) {

		   stat = XUTIL_IsTimeAvailable (&is_time_available);

		   if ((stat == X_OK) && (is_time_available == XTRUE)) {
			   stat=TDATE_GetCurrent(&currentTime);
		   }
		   if (stat==X_OK) {
			   /* if there is no time in the system or the event is past - use exact event time */
			   if ((is_time_available == XFALSE) ||
				   (TDATE_Diff(TDATE_Add(eventStartTime, eventDuration), currentTime) < ((-1)*MAX_EIT_LATE_DURATION))) /* past event */
				   isMatch = (eventStartTime.time == locatorTime.time) ? XTRUE:XFALSE;
		   }
	   }


	if (isMatch == XTRUE)
		sqlite3_result_int(ctx, 1);
	else
		sqlite3_result_int(ctx, 0);

}

PUBFUNC int Sqlite_sortTriggerTime(void *foo, int len, void * data1, int len2, void *data2)
{

	char		p1[18],p2[18];
	unsigned int 	buf_i[8];
	XTIME 		time1,time2;
	XSTATUS 	stat=X_OK;
	XTIME		current_time = XTIME_NULL;
	XLONG		time_comp = 0;
	XDURATION	diff = 0;

	//myprintf("In Sqlite_sortTriggerTime \n");
	memset(p1,'\0',18);
	memset(p2,'\0',18);
	memcpy((char*)p1,(char*)data1,len);
	memcpy((char*)p2,(char*)data2,len);

	sscanf((char*)p1, "%02X%02X%02X%02X%02X%02X%02X%02X",
			buf_i, buf_i+1, buf_i+2, buf_i+3, buf_i+4,
			buf_i+5,buf_i+6,buf_i+7);

	/*myprintf("Str received for data1 is %s\n",p1);
	myprintf("Str received for data2 is %s\n",p2);*/

	time1.time  = ((buf_i[0]&0xFF)<<24 |(buf_i[1]&0xFF)<<16|(buf_i[2]&0xFF)<<8|(buf_i[3]&0xFF));
	time1.milli =((buf_i[4]&0xFF)<<24 |(buf_i[5]&0xFF)<<16|(buf_i[6]&0xFF)<<8|(buf_i[7]&0xFF));


	//myprintf("In Sqlite_sortTriggerTime:Time1.time %d , time1.milli %d\n",time1.time , time1.milli);

	sscanf((char*)p2, "%02X%02X%02X%02X%02X%02X%02X%02X",
			buf_i, buf_i+1, buf_i+2, buf_i+3, buf_i+4,
			buf_i+5,buf_i+6,buf_i+7);

	time2.time= ((buf_i[0]&0xFF)<<24 |(buf_i[1]&0xFF)<<16|(buf_i[2]&0xFF)<<8|(buf_i[3]&0xFF));
	time2.milli=((buf_i[4]&0xFF)<<24 |(buf_i[5]&0xFF)<<16|(buf_i[6]&0xFF)<<8|(buf_i[7]&0xFF));

	//myprintf("In Sqlite_sortTriggerTime:Time2.time %d , time2.milli %d\n",time2.time , time2.milli);

	stat = TDATE_GetCurrent(&current_time);
	if (stat != X_OK) {
		current_time.time = 0;
		current_time.milli = 0;
		stat = X_OK;
	}

	time_comp = TDATE_Compare (time1, time2);
	if (time_comp != 0)
	{
		if (time_comp < 0)
		{
			diff = TDATE_Diff (time2, current_time);
		}
		else
		{
			diff = TDATE_Diff (time1, current_time);
		}
		if (diff > 5 * MILI_PER_SEC)
		{
				return time_comp;
		}

	}
	return 0;
}


/* EOF */
