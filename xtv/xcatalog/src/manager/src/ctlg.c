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
#include "type.h"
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
#include "transcode.h"
#ifdef XTVSER_REDUCE_NW_QUOTA
#include "xtvfs_config.h"
#endif
#ifdef XTVSER_FEATURE_EMD_SUPPORT
#include "dp_xtvutil.h"
#endif
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif
#include "xmalloc.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_VAR(CTLG)
XDEBUG_DEFINE_FILE(__FILE__, CTLG)

#define MIN_FILE_DURATION (7 * MILI_PER_SEC)
#define XCTLG_ILLEGAL_TASK_HANDLE 			0xFFFF

typedef struct progIdHandlePair{
    XPROGHANDLE progHandle;
    XPROGRAM_ID progId;
} PROGID_HANDLE_PAIR;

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

/*the catalog Time reverse handle*/
static XCATHANDLE Time_RVRS_Catalog_handle = XCATHANDLE_ILLEGAL;


/*the psc catalog handle*/
static XCATHANDLE Psc_catalog_handle = 0;

/*the transocde entry handle*/
static XCATHANDLE Trans_catalog_handle = XCATHANDLE_ILLEGAL;

static XCATHANDLE catalog_handle_trans_jopa_all  = XCATHANDLE_ILLEGAL;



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
#ifdef USE_OSAL_INTERFACE_API
static OSAL_MUTEX      gs_access_mutex;
#else
static void 	*XcatalogLiveSem = XNULL;
#endif

XLONG		Ncounter = 0,
			thread_id = XCTLG_ILLEGAL_TASK_HANDLE;
XBOOL		DB_Locked = XFALSE;

#ifdef XTVSER_FEATURE_EMD_SUPPORT
/*PVRDB session handle*/
XULONG  PPVRDB_SessionHandle = DBP_INVALID_SESSION_HANDLE ;

/* Marks if DP Sync is in progress */
/* If DP synchornonisation is in progress , then do not propagate property updates to DP */
static  XBOOL isDpSyncInProgress = XFALSE;
static  XBOOL isSignupDeletionInprogress = XFALSE;
#endif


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
/* ULive02059861 :[Pvod]- Failed Pvod recording has entries in catalog.*/
PRVFUNC XSTATUS CATALOG_IsLegalPushItem(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XBOOL* is_legal);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_Init(void)
{
    XDEBUG_DEFINE_FUNC(CATALOG_Init)

    XSTATUS stat = X_OK;						/*function status*/
#ifdef USE_OSAL_INTERFACE_API
    OSAL_STATUS osal_status = OSAL_STATUS_ERROR;
#endif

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
#ifdef USE_OSAL_INTERFACE_API
    osal_status = OSAL_CreateMutex(&gs_access_mutex,NULL);

    if(osal_status != OSAL_STATUS_OK)
    {
        stat = X_ERROR;
        XDEBUG_HIGH_REPORT_1(0u, "create access mutex failed! osal_status = %d\n", osal_status);
    }
    XDEBUG_ASSERT(stat == X_OK);
#else
	stat = X_NDS_OS_CreateSemaphore ( &XcatalogLiveSem , 1 );
#endif
	XCatalogIsActive  = XFALSE;


#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	if(stat == X_OK)
		stat = XTRANSCODE_Init();
#endif
	XDEBUG_LOW_REPORT_1(0u, "CATALOG_Init finished stat=%d\n",(XLONG)stat);

	return CATALOG_DEBUG_RETURN (stat);

}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_Prepare (void)
{
	int i = 0;

	XSTATUS stat = X_OK;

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

	/* initiate ctlgFgRecordingDestLocators array with default values */
#ifdef XTVSER_CONFIG_USE_CONTEXT_LOCATOR

        if (stat == X_OK)
            {
            for (i = 0 ; i < XPVR_MAX_CONTEXTS; i++)
                {
                XMW_LOCATOR_MakeNull(&(ctlgFgRecordingDestLocators[i])); /* TODO: should change to illegal value */
				}
                for (i = 0 ; i < (XPVR_MAX_CONTEXTS-1) && !stat; i++)/*Keep at least one ctlgFgRecordingDestLocators[i] of type NULL*/
				{
                stat = XMW_LOCATOR_MakeContext((XULONG)i, &(ctlgFgRecordingDestLocators[i]));
                }
            }
#else
	if (stat == X_OK)
		for (i = 0 ; i < XPVR_MAX_DESTINATIONS ; i++)
			XMW_LOCATOR_MakeNull(&(ctlgFgRecordingDestLocators[i])); /* TODO: should change to illegal value */

	if (stat == X_OK){
		stat = XMW_LOCATOR_MakeDecoder(
		(XULONG)XPVR_DEST_FIRST_DECODER_ID, &(ctlgFgRecordingDestLocators[0]));	/* TODO: should change from XULONG to XRECORD_DECODER_TYPR */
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


#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	if(stat == X_OK)
		stat = XTRANSCODE_EnterMode( mode,action,cb,tag);

#endif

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

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
    /*if psc catalog handle isn't close-close it */
    if (stat == X_OK) {
        stat = XCATALOG_Close (Time_RVRS_Catalog_handle);
		stat = X_OK; /* ignore status in case handle already closed */
    }
#endif
	if (stat == X_OK)
        stat = XINFO_Term();

	XCatalogIsActive  = XFALSE;
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
       Xcatalog_Xinfo_Client = XNULL;

    /*the catalog inner handle*/
    Catalog_internal_handle = XCATHANDLE_ILLEGAL;

    /*the catalog Time reverse handle*/
    Time_RVRS_Catalog_handle = XCATHANDLE_ILLEGAL;

    /*the psc catalog handle*/
   Psc_catalog_handle = XCATHANDLE_ILLEGAL;
#endif

#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
	Trans_catalog_handle = XCATHANDLE_ILLEGAL;
	catalog_handle_trans_jopa_all = XCATHANDLE_ILLEGAL;
#endif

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
	XCATHANDLE src_cat_handle = XNULL;
	sortFUNC timesort = XNULL;
	sortFUNC reverseTimeSort = XNULL;
    filterFUNC defaultfilterFunc= XNULL;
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

	if(stat == X_OK)
		stat = APPFUNC_GetSortByType(E_XSORT_TIME, &timesort);

	if (stat == X_OK) {
        stat = APPFUNC_GetSortByType(E_XSORT_TIME_REVERSE, &reverseTimeSort);
    }

    if ((stat == X_OK) && (sort == XNULL)) {
     	sort = timesort;
    }

    /*All filters functions that are coming in as NULL will use the default
    filter function-This filter will include all the entries from jopa only*/
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    if ((stat == X_OK ) && (filter == XNULL))
    {
        stat = APPFUNC_GetFilterByType(E_XFILTER_NONE, &defaultfilterFunc);
        filter = defaultfilterFunc;


    }
#endif

    if (stat == X_OK) {
        stat = CATALOG_storeNewCatalog(*cat_handle, cat_name);
    }

    if (stat == X_OK) {
		stat = CATALOG_VIEW_GetMaxIndex(&indx, filter);
	}

    if (stat == X_OK) {
        stat = XINFO_SetIndex (*cat_handle, indx);
    }
    if (stat == X_OK) {
        stat = CATALOG_VIEW_SetIndex(indx,XTRUE);
    }


 if (stat == X_OK) {
        stat = XINFO_GetViewByFilterSort(*cat_handle,filter,sort,(XINFOCURSOR*)&src_cat_handle);
    }

	if((stat == X_OK) && (src_cat_handle != XNULL))
	{
	       /*If there is another catalog entry withe same filter and sort, copy the program handles from that view*/
		stat = XINFO_Set_Filter_Sort(*cat_handle, filter, sort);
		if(stat == X_OK)
	    	stat = XINFO_CopyFromView(*cat_handle,src_cat_handle);
	}
	else
	{

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
		if ( CATALOG_IS_PartOfCommonView(filter) == XTRUE) {
			printf("filter is part of common view \n");
			src_cat_handle =catalog_handle_trans_jopa_all;
		}
		else
		{
			src_cat_handle =Catalog_internal_handle ;
		}
#else
		src_cat_handle =Catalog_internal_handle ;

#endif

		if((stat == X_OK) && (sort == timesort) && (src_cat_handle != XCATHANDLE_ILLEGAL))
	    {
			/*if the sort is time sort, then run the filter function on the default catalog view.*/

	   		stat = XINFO_Set_Filter_Sort(*cat_handle, filter, sort);
			if(stat == X_OK)
				stat = XINFO_FilterFromView(*cat_handle,src_cat_handle);
	    }
		/*removing this code, as no views are opening a Reverse time sorted view*/
#if 0
		else if((stat == X_OK) && (sort == reverseTimeSort) && (Time_RVRS_Catalog_handle != XCATHANDLE_ILLEGAL))
	    {
	   		stat = XINFO_Set_Filter_Sort(*cat_handle, filter, sort);
			if(stat == X_OK)
				stat = XINFO_FilterFromView(*cat_handle, Time_RVRS_Catalog_handle);
	    }
#endif
		else if(stat == X_OK)
		{
			stat = XINFO_Filter_Sort (*cat_handle, filter, sort);
		}
	}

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
#if defined (XTVSER_FEATURE_EMD_SUPPORT) && ! defined (ENABLE_SINGLE_XTV_PROPERTY_UPDATE_TO_PVRDB)
	XSTATUS pvrDbSessionStat = X_OK;
#endif

#ifdef USE_OSAL_INTERFACE_API
    OSAL_STATUS osal_status = OSAL_STATUS_ERROR;
#endif

	stat = PSC_GetFatalError();
#ifdef USE_OSAL_INTERFACE_API
    /* IPDAI-807: Some platforms such as aophytb1,hmgtb1 include components such as UMS which do not have unique
     * priority for all threads. This means X_NDS_OS_Get_Task_Handle which returns ucos priority will not return
     * unique values and because of this recursive lock implementation using X_NDS_OS_RequestSemaphore here does
     * not work properly. It leads to thread lockup when multiple threads having same priority access lock and
     * unlock in parallel. So OSAL (OS Abstraction Layer) is needed to avoid issues such as recursive lock
     * implementation in XCATALOG_Lock and XCATALOG_Unlock
     */
    if (stat == X_OK)
    {
        osal_status = OSAL_LOCK_MUTEX(gs_access_mutex);
        if (osal_status != OSAL_STATUS_OK)
        {
            stat = X_ERROR;
            XDEBUG_HIGH_REPORT_1(0u, "Acquire catalog lock failed! osal_status = %d\n", osal_status);
        }
        else
        {
            stat = X_OK;
            if (Xcatalog_Xinfo_Client != XCATHANDLE_ILLEGAL)
            {
                stat = XINFO_Lock (Xcatalog_Xinfo_Client);
                if (stat != X_OK)
                {
                    XDEBUG_HIGH_REPORT_1(0u, "Acquire XINFO lock failed! stat = %d\n", stat);
                }
                XDEBUG_ASSERT(stat == X_OK);
#if defined (XTVSER_FEATURE_EMD_SUPPORT) && ! defined (ENABLE_SINGLE_XTV_PROPERTY_UPDATE_TO_PVRDB)
                /*
                 * Create the session with ppvr for ppvr updation of properties
                 */
                if(Ncounter == 0)
                {
                    pvrDbSessionStat =  DBP_CreateSession(PVRDB_DB_TYPE_PLANNER,&PPVRDB_SessionHandle);
                    XDEBUG_LOW_REPORT_2(0,"DBP_CreateSession status %d ,session handle =%d\n",pvrDbSessionStat,PPVRDB_SessionHandle);
                    if (X_OK != pvrDbSessionStat)
                    {
                        PPVRDB_SessionHandle = DBP_INVALID_SESSION_HANDLE;
                    }
                }
                Ncounter++;
#endif
            }
        }
    }
#else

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

#if defined (XTVSER_FEATURE_EMD_SUPPORT) && ! defined (ENABLE_SINGLE_XTV_PROPERTY_UPDATE_TO_PVRDB)
					/*external client locked the database*/
					/*Create the session with ppvr for ppvr updation of properties*/
					pvrDbSessionStat =	DBP_CreateSession(PVRDB_DB_TYPE_PLANNER,&PPVRDB_SessionHandle);
					XDEBUG_LOW_REPORT_2(0,"DBP_CreateSession status %d ,session handle =%d\n",pvrDbSessionStat,PPVRDB_SessionHandle);
					if ( X_OK != pvrDbSessionStat )
						PPVRDB_SessionHandle = DBP_INVALID_SESSION_HANDLE;
#endif

				}
				else{
					DB_Locked = XFALSE;
				}
			}
		}
		Ncounter ++;
	}
#endif //USE_OSAL_INTERFACE_API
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

#if defined (XTVSER_FEATURE_EMD_SUPPORT) && ! defined (ENABLE_SINGLE_XTV_PROPERTY_UPDATE_TO_PVRDB)
	XSTATUS pvrDbSessionStat = X_OK;
#endif

#ifdef USE_OSAL_INTERFACE_API
    OSAL_STATUS osal_status = OSAL_STATUS_ERROR;
#endif

	stat = PSC_GetFatalError();

#ifdef USE_OSAL_INTERFACE_API
    if (stat == X_OK)
    {
        if (Xcatalog_Xinfo_Client != XCATHANDLE_ILLEGAL)
        {
            stat = XINFO_Unlock (Xcatalog_Xinfo_Client);
            if (stat != X_OK)
            {
                XDEBUG_HIGH_REPORT_1(0u, "Release XINFO lock failed! stat = %d\n", stat);
            }

            XDEBUG_ASSERT(stat == X_OK);
#if defined (XTVSER_FEATURE_EMD_SUPPORT) && ! defined (ENABLE_SINGLE_XTV_PROPERTY_UPDATE_TO_PVRDB)
            /*
             * Create the session with ppvr for ppvr updation of properties
             */
            Ncounter--;
            if(Ncounter == 0)
            {
                /*save the session handle in a local variable*/
                pvrDbSessionStat = DBP_CloseSession(PPVRDB_SessionHandle, XTRUE);
                /*close session return value is ignored*/
                XDEBUG_LOW_REPORT_2(0,"DBP_CloseSession status %d ,session handle =%d\n",pvrDbSessionStat,PPVRDB_SessionHandle);
                PPVRDB_SessionHandle = DBP_INVALID_SESSION_HANDLE ;
            }
#endif
        }
        osal_status = OSAL_UNLOCK_MUTEX(gs_access_mutex);
        if (osal_status != OSAL_STATUS_OK)
        {
            stat = X_ERROR;
            XDEBUG_HIGH_REPORT_1(0u, "Release catalog lock failed! osal_status = %d\n", osal_status);
        }
        else
        {
            stat = X_OK;
        }
    }

#else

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

#if defined (XTVSER_FEATURE_EMD_SUPPORT) && ! defined (ENABLE_SINGLE_XTV_PROPERTY_UPDATE_TO_PVRDB)
						/*save the session handle in a local variable*/
						pvrDbSessionStat = DBP_CloseSession(PPVRDB_SessionHandle, XTRUE);
						/*close session return value is ignored*/
						XDEBUG_LOW_REPORT_2(0,"DBP_CloseSession status %d ,session handle =%d\n",pvrDbSessionStat,PPVRDB_SessionHandle);
						PPVRDB_SessionHandle = DBP_INVALID_SESSION_HANDLE ;
#endif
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

#endif //USE_OSAL_INTERFACE_API

	XDEBUG_ASSERT(stat == X_OK);

	return CATALOG_DEBUG_RETURN (stat);
}

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XSTATUS XCATALOG_GetPVRDBSessionHandle(XULONG *sessionHdl)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_GetPVRDBSessionHandle)
	*sessionHdl = PPVRDB_SessionHandle;
	XDEBUG_LOW_REPORT_1(0,"SEssion handle received is  %d \n",*sessionHdl);

	return X_OK;

}
#endif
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
	sortFUNC reverseTimeSort;
	filterFUNC pscFilter;
	XCATHANDLE catalog_handle;
	XCATHANDLE psc_catalog_handle;
    filterFUNC transFilter;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	XCATHANDLE transcode_catalog_handle;
#endif


	XDEBUG_APIENTER_0(0u, "(void)");

    if (stat == X_OK) {
        stat = APPFUNC_GetSortByType(E_XSORT_TIME_EXTENDED, &timeSort);
    }

	if (stat == X_OK) {
        stat = APPFUNC_GetSortByType(E_XSORT_TIME_REVERSE, &reverseTimeSort);
    }

	if (stat == X_OK) {
/*    In order to fix the XQuota issue in PDL CQ32411, we restored the older filter NONE instead
      of BROADCAST. We will check that it does not cause any problem in XTV.
		stat = APPFUNC_GetFilterByType(E_XFILTER_BROADCAST, &pscFilter);
*/
		stat = APPFUNC_GetFilterByType(E_XFILTER_JOPA_NONE, &pscFilter);
	}

	if (stat == X_OK) {
	    	stat = XINFO_ClientAdd(&Xcatalog_Xinfo_Client);
		/* XCATALOG_Lock () using this variable. so it should be enabled here*/
		XCatalogIsActive  = XTRUE;
    }


   	if (stat == X_OK) {
		stat = APPFUNC_GetFilterByType(E_XFILTER_JOPA_NONE, &pscFilter);
	}
    /* Open internal catalog handle */
	if (stat == X_OK){
		stat = CATALOG_OpenInternalCatalog (&catalog_handle,
		pscFilter, timeSort, (XUCHAR *) CATALOG_INTERNAL_HANDLE_NAME);
	}

	if (stat == X_OK){
		Catalog_internal_handle = catalog_handle;
	}

    /* Open internal time reverse catalog handle */
	if (stat == X_OK){
		stat = CATALOG_OpenInternalCatalog (&catalog_handle,
		pscFilter, reverseTimeSort, (XUCHAR *) "TIME RVRS CTLG");
	}

	if (stat == X_OK){
		Time_RVRS_Catalog_handle = catalog_handle;
	}


	/* Open PSC catalog handle */
	if (stat == X_OK){
        stat = CATALOG_OpenPSCCatalog (&psc_catalog_handle,
			pscFilter, timeSort, (XUCHAR *) "PSC");
	}

	if (stat == X_OK){
		Psc_catalog_handle = psc_catalog_handle;
	}

    /*Open an internal handle to get all the transcoded entries*/

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

	if (stat == X_OK){
         stat = CATALOG_OpenInternalCatalog (&transcode_catalog_handle,
        NULL, XNULL, (XUCHAR *) "TRANS JOPA ALL");
     }

	if (stat == X_OK){
		catalog_handle_trans_jopa_all = transcode_catalog_handle;
	}

    if (stat == X_OK) {

            stat = APPFUNC_GetFilterByType(E_XFILTER_TRANSCODE, &transFilter);
     }

    if (stat == X_OK){
		stat = CATALOG_OpenInternalCatalog (&Trans_catalog_handle,
		transFilter, XNULL, (XUCHAR *) "TRANS PLUGIN CTLG");
    }

#endif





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
		if ((stat == X_OK) && (currentVersion > prevVersion))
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
    XULONG		size;							/* num of items in catalog */
    int			i,j;								/* index in catalog */
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;	/*program handel*/
    XPROGRAM_ID	prog_id; /*prog_id of program*/
	XBOOL		is_legal;						/* is program legal */
	XSTATUS		stat;							/* function status */
	XSTATUS		temp_stat = XSTATUS_OK;
	PROGID_HANDLE_PAIR *progIdHandle=XNULL;
	PROGID_HANDLE_PAIR temp;
	XPROGRAM_ID	prevProgdId;
	XPROGHANDLE	prevProgHandle;
#ifdef XTVSER_REDUCE_NW_QUOTA
    XUCHAR currentVersion;
    XUCHAR prevVersion;
    XBOOL is_changed;
#endif
    XARCHIVE_STATE   archive_state = E_XARCHIVE_STATE_UNDEF;

#ifdef XTVSER_DAI_BDL_DELIVERY
        XBOOL is_bdl     = XFALSE ;
        XQUOTA_ID quota_id = XQUOTA_ID_DEFAULT;
        XEVENT_STATUS bdl_event_status = E_XEVENT_STAT_ILLEGAL;
        XULONG ce_pos_in_te =0;
        XULONG prog_exp_LB = 0;
        XULONG bdl_mngr_sts =0;
        XULONG last_tras_time = 0;
        XULONG partial_chnk =0;
#endif

	XDEBUG_APIENTER_0(0u, "(void)");

	stat = CATALOG_GetInternalHandle(&cat_handle);				XERR_GO(stat == XSTATUS_OK);
	LOCK_XCATALOG(stat, cat_handle, is_lock);					XERR_GO(stat == XSTATUS_OK);

    /* Clear left over review buffer files and catalog items. */
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	stat = Transcode_CleanupInitializedProps();	XERR_GO(stat == XSTATUS_OK);
#endif
	stat = XCATALOG_GetNumItems(cat_handle, (XULONG*)&size);	XERR_GO(stat == XSTATUS_OK);

    if(size>1){
        progIdHandle = xcalloc(sizeof(XCHAR), size*sizeof(PROGID_HANDLE_PAIR));
    }

	for (i = 0; i < size; i++)
	{	/*pass on all programs and do cleanup for each program. */
		stat = XCATALOG_GetItem(cat_handle, &prog_handle, i);				XERR_GO(stat == X_OK);
		stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);	XERR_GO(stat == X_OK);
		stat = CATALOG_IsLegalItem(cat_handle, prog_handle, &is_legal);		XERR_GO(stat == X_OK);

        if(progIdHandle!=XNULL){
            progIdHandle[i].progHandle = prog_handle;
            progIdHandle[i].progId = prog_id;
        }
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

		stat = XCATALOG_GetProp32 (cat_handle, prog_handle, E_XCATALOG_PROP_ARCHIVE_CONTENT, (uint32_t*)&archive_state);
		XERR_GO(stat == X_OK);

		if ((history_state == E_XHISTORY_STATE_SAVING) || (E_XARCHIVE_STATE_SAVING == archive_state))
		{	/* should finish the content deletion process */
			XDEBUG_HIGH_REPORT_1(0u, "[%d] Delete prog because it's E_XHISTORY_STATE_SAVING", prog_id);
			stat = CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle,
													E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_DELETE_CONTENT);
			XERR_GO(stat == X_OK);
		}

#ifdef XTVSER_DAI_BDL_DELIVERY
                /* If Linear DAI and XTVSER_FEATURE_BDL is enabled , then clear off all the BDL entries.with BDL properties not defined properly */
                    stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_BDL,&is_bdl);
                    if ((stat == XSTATUS_OK) && (is_bdl == XTRUE))
                    {
                        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS,(XULONG *) &bdl_event_status);
                        if(bdl_event_status != E_XEVENT_STAT_RECORDED)
                        {
                            stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_CE_POSITION_IN_TE, (XULONG*) &ce_pos_in_te);
                            XERR_GO(stat == X_OK);
                            stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_LOW_BYTE, (XULONG*) &prog_exp_LB);
                            XERR_GO(stat == X_OK);
                            stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BDL_MGR_STATUS, (XULONG*) &bdl_mngr_sts);
                            XERR_GO(stat == X_OK);
                            stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_LAST_TRANMISSION_TIME, (XULONG*) &last_tras_time);
                            XERR_GO(stat == X_OK);
                            stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PARTIAL_CHUNK_POLICY, (XULONG*) &partial_chnk);
                            XERR_GO(stat == X_OK);
                            XDEBUG_HIGH_REPORT_5(0u," ce_pos_in_te:[%d],expctd_low_byte:[%d],bdl_mngr_sts:[%d],last_tras_time:[%d],partial_chnk:[%d] \n",
                                                      ce_pos_in_te, prog_exp_LB, bdl_mngr_sts, last_tras_time,partial_chnk);
                            if (!ce_pos_in_te && !prog_exp_LB && !bdl_mngr_sts && !last_tras_time && !partial_chnk)
                            {
                                stat = CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle,
                                                                E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_DELETE_CONTENT);
                                XDEBUG_HIGH_REPORT_2(0u,"Deleting BDL entry : stat=%d handle:%d \n", stat, prog_handle);
                                XERR_GO(stat == X_OK);
                            }
                        }
                    }
#endif

		if (prog_handle != XPROGHANDLE_ILLEGAL)
		{	/* free program handle if needed */
			stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);	XERR_GO(stat == XSTATUS_OK);
			prog_handle = XPROGHANDLE_ILLEGAL;
		}
	} /*for*/
    if(progIdHandle!=NULL){
        for(i=0;i<(size-1);i++){
            for(j=i+1;j<size;j++){
                if(progIdHandle[i].progId>progIdHandle[j].progId){
                    temp = progIdHandle[i];
                    progIdHandle[i]=progIdHandle[j];
                    progIdHandle[j]=temp;
                }
            }
        }
        prevProgdId = progIdHandle[0].progId;
        prevProgHandle = progIdHandle[0].progHandle;
        for(i=1;i<size;i++){
            if(prevProgdId==progIdHandle[i].progId){
                CATALOG_actualDelete(cat_handle, prevProgHandle, 0);
                CATALOG_actualDelete(cat_handle, progIdHandle[i].progHandle, 0);
            }
            prevProgdId = progIdHandle[i].progId;
            prevProgHandle = progIdHandle[i].progHandle;
        }

        xfree(progIdHandle);
    }

/* For TATASKY CR to delete all NW Quota events if hard disk contains NW QUota events more than 50GB in size.
 * The function has to be called only once on bootup, if XTV version is changed
 * Adding the function here as CATALOG_DeleteCleanup() will handle edge conditions and all NW quota events
 * regardless of playback status will be considered
 */
#ifdef XTVSER_REDUCE_NW_QUOTA
    if (stat == X_OK)
    {
        stat = XSETUP_IsXTVVersionChanged( &currentVersion, &prevVersion, &is_changed );
        if ((prevVersion < XTV_CATALOG_VERSION_NW_QOUTA_REDUCE) && (currentVersion >= XTV_CATALOG_VERSION_NW_QOUTA_REDUCE)){
            stat = CATALOG_ReduceQuotaSize(XQUOTA_ID_NETWORK);
        }
    }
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

#ifdef XTVSER_REDUCE_NW_QUOTA
PUBFUNC XSTATUS CATALOG_ReduceQuotaSize(XQUOTA_ID	quota_id)
{
	XDEBUG_DEFINE_FUNC(CATALOG_ReduceQuotaSize)

	XCATHANDLE	cat_handle;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;	/*program handel*/

	XBOOL is_lock = XFALSE;
    XULONG	size;							/* num of items in catalog */
    int	i;								/* index in catalog */
	XULONG event_size = 0;
	XULONG used_nw_quota_size = 0;
	XSTATUS stat;							/* function status */
	XQUOTA_ID quota_id_check = XQUOTA_ID_ILLEGAL;
    XSTATUS temp_stat = XSTATUS_OK;

	XDEBUG_APIENTER_0(0u, "(void)");

    stat = XCATALOG_OpenInternal ( &cat_handle,	NULL,	NULL,(XUCHAR *) "CATALOG_ReduceQuotaSize");

    if(stat == X_OK)
	    stat = XCATALOG_FilterSortType(cat_handle, E_XFILTER_RECORDED_BY_QUOTA, E_XSORT_NONE);

    if(stat == X_OK)
	    stat = XCATALOG_SetFilterData(cat_handle, quota_id);


    if(stat == X_OK)
	    stat = XCATALOG_GetNumItems(cat_handle, &size);

    for (i = 0; i < size; i++)
    {
        if(stat == X_OK)
		    stat = XCATALOG_GetItem(cat_handle, &prog_handle, i);
        if(stat == X_OK)
		    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_SIZE_KB, (XULONG*)&event_size);

        used_nw_quota_size += event_size;
    }

    if(used_nw_quota_size >= RESERVED_SPACE*1000 )
    {
        if(stat == X_OK)
            stat = XCATALOG_DeleteAll(cat_handle);
    }


	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

	return CATALOG_DEBUG_RETURN (stat);

}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_DeleteFailedAndHideEventsFile (void)
{
    XDEBUG_DEFINE_FUNC(CATALOG_DeleteFailedAndHideEventsFile)

    XULONG size = 0;					/*num of items in catalog*/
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

	XBOOL	b_isExFileInUse=XFALSE;
	XBOOL	isFileExist=XTRUE;
    XBOOL   is_hide=XFALSE;
	XBOOL	is_disappeared=XFALSE;

     XUCHAR            file_name[XFILE_NAME_MAX_LEN];
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    XCATALOG_PROP file_name_prop_num;
    XUCHAR            full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN];
#endif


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
                stat = XCATALOG_GetPropU8 (cat_handle,
					prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, &updates);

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
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
                                stat = XCATALOG_GetPropString (cat_handle, prog_handle, E_XCATALOG_PROP_FULL_FILE_PATH, full_file_name);
                                if(stat == X_OK){
                                    stat = CTLG_WL_DeleteFile(full_file_name);
                                    stat = X_OK;  /* Ignore Deletion error */
                                }
#else
                                stat = CTLG_WL_DeleteFile(file_name);
                                stat = X_OK;  /* Ignore Deletion error */
#endif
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
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
                            stat = XCATALOG_GetPropString (cat_handle, prog_handle, E_XCATALOG_PROP_FULL_FILE_PATH, full_file_name);
                            if(stat == X_OK){
                                 stat = CTLG_WL_DeleteFile(full_file_name);
                                 XDEBUG_HIGH_REPORT_3(0u,"CATALOG_DeleteFailedAndHideEventsFile Delete hide or disappeared entry file %s, ProgId=%d, stat=%d\n", full_file_name, prog_id, stat);
                                 stat = X_OK;  /* Ignore Deletion error */
                             }
#else
                            stat = CTLG_WL_DeleteFile(file_name);
                            XDEBUG_HIGH_REPORT_3(0u,"CATALOG_DeleteFailedAndHideEventsFile Delete hide or disappeared entry file %s, ProgId=%d, stat=%d\n", file_name, prog_id, stat);
                            stat = X_OK;  /* Ignore Deletion error */
#endif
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
PUBFUNC XSTATUS CATALOG_GetTransJopaAllHandle (XCATHANDLE *cat_handle _out_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetInternalHandle)

	XSTATUS stat;

	stat = X_OK;

	if (catalog_handle_trans_jopa_all != XCATHANDLE_ILLEGAL) {

		*cat_handle = catalog_handle_trans_jopa_all;

	}
	else {
		stat = E_CATALOG_NULL_POINTER;
	}

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetTimeReverseCtlgHandle (XCATHANDLE *cat_handle _out_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetTimeReverseCtlgHandle)

	XSTATUS stat;

	stat = X_OK;

	if (Time_RVRS_Catalog_handle != XCATHANDLE_ILLEGAL) {

		*cat_handle = Time_RVRS_Catalog_handle;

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
PUBFUNC XSTATUS CATALOG_GetTranscodeHandle (XCATHANDLE *cat_handle _out_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetTranscodeHandle)

	XSTATUS stat = X_OK;

	if (Trans_catalog_handle != XCATHANDLE_ILLEGAL) {
		*cat_handle = Trans_catalog_handle;
	}
	else {
		stat = E_CATALOG_NULL_POINTER;
	}

	return CATALOG_DEBUG_RETURN (stat);
}



/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_deleteRecordFile (XCATHANDLE cat_handle _in_ ,
                                          XPROGHANDLE prog_handle _in_,
                                          XBOOL         ignoreRB)
{
    XDEBUG_DEFINE_FUNC(CATALOG_deleteRecordFile)

#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    XUCHAR            full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN];
#endif
    XUCHAR          file_name [XFILE_NAME_MAX_LEN];
    XSTATUS         stat = X_OK; /*function status*/
    XBOOL           is_RB = XFALSE;
    XBOOL           b_isFileInUse = XFALSE;
    XPROGRAM_ID     prog_id = XPROGRAM_ID_ILLEGAL;
    XCONNECTION     usedXconn=XCONNECTION_INVALID;
    RB_HANDLE       rbHandle=RB_HANDLE_ILLEGAL;
    PSC_RCM_JOB_HANDLE job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
    XPROGHANDLE prog_handle_arr [ XCATALOG_MAX_SAME_FILE_NAME_ITEMS ] = {XPROGHANDLE_ILLEGAL};
    int         Num_items_found = 0;
    XBOOL       is_fusion_rec = XFALSE;
#endif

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

#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
             stat = XCATALOG_GetPropString (cat_handle, prog_handle, E_XCATALOG_PROP_FULL_FILE_PATH, full_file_name);
             if(stat == X_OK){
                    stat = CTLG_WL_DeleteFile(full_file_name);
             }
#else
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
            /*
             * Back to back event recordings done on fusion stack are stored in same file.
             * So, in case if delete is triggered on one of such recording, delete the file
             * only if all the recordings associated with that are deleted. Else, delete only
             * the entries in JOPA and EVO-PLANNER DB.
             * FYI, The deletion of DB entries will be taken care by the caller of this function
             * i.e., from DBP_DeleteContent()
             */
            stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FUSION_RECORDING, &is_fusion_rec);
            XDEBUG_LOW_REPORT_2(0u,"is_fusion_rec: %d, stat: %d",is_fusion_rec,stat);

            if ((stat == X_OK) && (is_fusion_rec == XTRUE))
            {
                stat = XCATALOG_FindByFileNameAll(cat_handle, file_name,&Num_items_found, prog_handle_arr );
                XDEBUG_LOW_REPORT_2(0u,"Number of items found: %d for file name: %s",Num_items_found,file_name);

            }

            if ((stat == X_OK) && ((is_fusion_rec == XFALSE) || (Num_items_found == 1)))
#endif
            {
                stat = CTLG_WL_DeleteFile(file_name);
            }
#endif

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
                E_XCATALOG_PROP_FILE_NAME,  (XUCHAR *)"", XTRUE);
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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
    if((stat == XCATALOG_ERR_FILE_DOESNT_EXIST) || (stat == XSTATUS_CONTENT_NOT_AVAILABLE))
#else
    if (stat == XCATALOG_ERR_FILE_DOESNT_EXIST)
#endif
    {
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

    XULONG size = 0;						/*num of items in catalog*/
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

                    stat = XCATALOG_GetPropU8 (
						cat_handle, prog_handle, E_XCATALOG_PROP_ADDED_AS_LINKED,
						&is_added_as_linked);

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
            stat = XMW_LOCATOR_CONTEXT_Copy((XLOCATOR_CONTEXT *)pFgDestLocator, (XLOCATOR_CONTEXT *)&(ctlgFgRecordingDestLocators[fgDestId]));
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
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
					if(stat != X_OK)
						stat = X_OK;
#endif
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
	XULONG 			Num_items_found = 0;
	XPROGHANDLE prog_handle [ XCATALOG_MAX_SAME_FILE_NAME_ITEMS ] = {XPROGHANDLE_ILLEGAL};

	*is_file_in_db = XFALSE;

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	if (stat == X_OK) {
		stat = CATALOG_GetTransJopaAllHandle (&cat_handle);
	}
#else
	if (stat == X_OK) {
		stat = CATALOG_GetInternalHandle (&cat_handle);
	}
#endif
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
	XBOOL       is_legal_push = XTRUE;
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

	if ((stat == X_OK) && (*is_legal == XTRUE))
	{
	 stat = CATALOG_IsLegalPushItem(cat_handle, prog_handle,&is_legal_push);
	 if ((stat == X_OK) && (is_legal_push == XFALSE))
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

PRVFUNC XSTATUS CATALOG_IsLegalPushItem(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XBOOL* is_legal)
{
  XDEBUG_DEFINE_FUNC(CATALOG_IsLegalPushItem)

  XSTATUS	stat = X_OK;
  XEVENT_STATUS event_status;				/*event status of program*/
  F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;

  *is_legal = XTRUE;
  /*booking type*/
  stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, (XULONG*)&booking_type);
  if((stat == X_OK)&&
  	 (booking_type == (F_XBOOKING_TYPE_PUSH | F_XBOOKING_TYPE_RECURRING))
 	 )
  {

    /*Nitint:11/4/14 :ULive02059861 :[Pvod]- Failed Pvod recording has entries in catalog.
         Need to Clean up all failed push entries that somehow did not get deleted */
	  stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);
	   if((stat == X_OK)&&( event_status==E_XEVENT_STAT_FAILED_RECORDING))
	   {
	    *is_legal = XFALSE;
		 XDEBUG_WARNING_1(0u,"Push item: %d will be deleted because it Failed",prog_handle);
	   }
  }
  return stat ;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_CleanupInitializedProps(_in_ XCATHANDLE  cat_handle,
												_in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CleanupInitializedProps)

	XSTATUS	stat;
	XBOOL	is_update_init;
    XBOOL   temp_bool;
    XBOOL   is_dirty = XFALSE;
    XULONG  temp_long;
    XULONG  reorder_status= 0;
#ifdef XTVSER_FEATURE_HDD_EXTENDER

    XCATALOG_CONTENT_MOVE_STATE content_move_state = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;
#endif

	stat = XCATALOG_IsPropInitialized(cat_handle, prog_handle, (XUCHAR)E_XCATALOG_PROP_UPDATES_TEMPORARY, &is_update_init);
	XERR_GO(stat == XSTATUS_OK);

	if (is_update_init == XFALSE)
	{
	    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, &temp_bool);
        XERR_GO(stat == XSTATUS_OK);
        if(temp_bool){
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, XFALSE,XFALSE);
		XERR_GO(stat == XSTATUS_OK);
            is_dirty = XTRUE;
        }
        stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP, &temp_bool);
        XERR_GO(stat == XSTATUS_OK);
        if(temp_bool)
        {
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP, XFALSE,  XFALSE);
		XERR_GO(stat == XSTATUS_OK);
            is_dirty = XTRUE;
        }
	}



    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_TEMP_BACKGROUND, &temp_bool);
    XERR_GO(stat == XSTATUS_OK);
    if(temp_bool){
	stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_TEMP_BACKGROUND, XFALSE,  XFALSE);
	XERR_GO(stat == XSTATUS_OK);
        is_dirty = XTRUE;
    }

    /* In case RCM set this property to true, but did not actually delete the file */

    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_CONFLICT_MARKED_DELETED, &temp_bool);
    XERR_GO(stat == XSTATUS_OK);
    if(temp_bool){
    stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,  E_XCATALOG_PROP_CONFLICT_MARKED_DELETED, XFALSE,XFALSE);
	XERR_GO(stat == XSTATUS_OK);
        is_dirty = XTRUE;
    }

    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_CANCEL, &temp_bool);
    XERR_GO(stat == XSTATUS_OK);
    if(temp_bool){
	stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CANCEL, XFALSE,  XFALSE);
	XERR_GO(stat == XSTATUS_OK);
        is_dirty = XTRUE;
    }

    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED, &temp_bool);
    XERR_GO(stat == XSTATUS_OK);
    if(temp_bool){
	stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED, XFALSE,XFALSE);
	XERR_GO(stat == XSTATUS_OK);
        is_dirty = XTRUE;
    }

    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_RB_SIZE_COUNTED, &temp_bool);
    XERR_GO(stat == XSTATUS_OK);
    if(temp_bool){
	stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RB_SIZE_COUNTED, XFALSE,  XFALSE);
	XERR_GO(stat == XSTATUS_OK);
        is_dirty = XTRUE;
    }

    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_RESUME, &temp_bool);
    XERR_GO(stat == XSTATUS_OK);
    if(temp_bool){
	stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_RESUME, XFALSE,  XFALSE);
	XERR_GO(stat == XSTATUS_OK);
        is_dirty = XTRUE;
    }
#ifdef XTVSER_CONFIG_PROJECT_MOR
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT,&temp_long);
    XERR_GO(stat == XSTATUS_OK);
    if(temp_long != 0)
    {
	    stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT,0,XFALSE);
	    XERR_GO(stat == XSTATUS_OK);
        is_dirty = XTRUE;
    }

    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_LOCAL_PLAYBACK, &temp_bool);
	XERR_GO(stat == XSTATUS_OK);
    if(temp_bool){
	stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_LOCAL_PLAYBACK, XFALSE,  XFALSE);
	XERR_GO(stat == XSTATUS_OK);
        is_dirty = XTRUE;
    }

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_ACTIVE_TRANSFER_SESSION_COUNT,&temp_long);
	XERR_GO(stat == XSTATUS_OK);
    if(temp_long != 0)
    {
	    stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_ACTIVE_TRANSFER_SESSION_COUNT,0,XFALSE);
	    XERR_GO(stat == XSTATUS_OK);
        is_dirty = XTRUE;
    }

	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_ACTIVE_TRANSCODE_SESSIONS_COUNT,&temp_long);
	XERR_GO(stat == XSTATUS_OK);
    if(temp_long != 0)
    {
	    stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_ACTIVE_TRANSCODE_SESSIONS_COUNT,0,XFALSE);
	    XERR_GO(stat == XSTATUS_OK);
        is_dirty = XTRUE;
    }
#endif

    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING, &temp_bool);
    XERR_GO(stat == XSTATUS_OK);
    if(temp_bool){
	stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING, XFALSE,  XFALSE);
	XERR_GO(stat == XSTATUS_OK);
        is_dirty = XTRUE;
    }

#endif
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP_CLIENT_ID, &temp_long);
    XERR_GO(stat == XSTATUS_OK);
    if(temp_long != XCLIENT_ILLEGAL_ID){
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP_CLIENT_ID, (XULONG)XCLIENT_ILLEGAL_ID,XFALSE);
        XERR_GO(stat == XSTATUS_OK);
        is_dirty = XTRUE;
     }

#ifdef XTVSER_FEATURE_HDD_EXTENDER

    stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_MOVE_STATE,(XULONG *)&content_move_state);
	XERR_GO(stat == XSTATUS_OK);

    if(content_move_state == E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE){/*if content in not in internal*/

        stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_CONTENT_AVAILABLE, &temp_bool);
	    XERR_GO(stat == XSTATUS_OK);
        /*Check if the content is in external.If yes check whether E_XCATALOG_PROP_IS_CONTENT_AVAILABLE is true before setting*/
        if(temp_bool){
            stat = CATALOG_SetPropBooleanInternal(cat_handle ,prog_handle ,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,XFALSE,XTRUE);
            XERR_GO(stat == XSTATUS_OK);
            is_dirty = XTRUE;
        }
    }
    else{
        if(content_move_state != E_XCATALOG_CONTENT_MOVE_STATE_UNDEF)
        {
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_MOVE_STATE,E_XCATALOG_CONTENT_MOVE_STATE_UNDEF,XFALSE);
	    XERR_GO(stat == XSTATUS_OK);
            is_dirty = XTRUE;
        }
    }
#endif
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_MSP_REORDER_STATUS, &reorder_status);
    XERR_GO(stat == XSTATUS_OK);
    if(reorder_status != (XULONG)E_MSP_REORDER_STATUS_ILLEGAL){
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_MSP_REORDER_STATUS, (XULONG)E_MSP_REORDER_STATUS_ILLEGAL,XFALSE);
        XERR_GO(stat == XSTATUS_OK);
        is_dirty = XTRUE;
    }

    if(is_dirty){
    stat = CATALOG_CommitItem(cat_handle, prog_handle, E_COMMIT_CHANGE_SORT);
    XERR_GO(stat == XSTATUS_OK);
    }

    XDEBUG_EXIT_POINT;
    return (stat);
}

#ifdef XTVSER_FEATURE_EMD_SUPPORT

XBOOL CATALOG_IsDPSyncInProgress(void)
{
    return isDpSyncInProgress;
}


PUBFUNC XSTATUS CATALOG_SetDPSyncInProgress(XBOOL state)
{
    /* Sets/resets the flag to indicate that a DP-XDB sync is in progress */
    isDpSyncInProgress = state;
    return X_OK;

}
XBOOL CATALOG_IsSignUPDelInProgress(void)
{
    return isSignupDeletionInprogress;
}
PUBFUNC XSTATUS CATALOG_SetSignUpDelInProgress(XBOOL state)
{
    /* Sets/resets the flag to indicate that a DP-XDB sync is in progress */
    isSignupDeletionInprogress = state;
    return X_OK;

}
#endif

/* EOF */
