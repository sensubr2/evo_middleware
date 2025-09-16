/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: signup manager code

  ===========================================================================
  VSS file:    $Workfile: xsignup.c $    $Revision: 73 $
  VSS last change:    $Author: Mfriedma $    $Date: 11/03/04 4:07p $    $Modtime: 11/03/04 4:03p $

  NOTES:
  1-Functions that has internal are called inside of locked sessions.
\*****************************************************************************/



/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xpushcommon_common.h"
#include "xpush_version.h"
#include "xpushoglue.h"
#include "xsignup_p.h"
#include "pscser_common.h"
#include "xclient.h"

/*NA@NDS split the delete of more then XSIGNUP_MAX_DELETE_ITEMS
  this is part of CQ59726 fix*/
#ifdef XPUSH_CONFIG_SPLITTING_DELETE
    #include "xutils_staticlist.h"
#endif /*XPUSH_CONFIG_SPLITTING_DELETE*/
/*End of change*/


#include "xinfo.h"
#include "ctlg.h"

#ifdef XTVSER_FEATURE_EMD_SUPPORT
#include "system_common.h"
#include "type.h"
#include "dp_api.h"
#include "apitype.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"
/* #include "xsignup.h" */
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
#include "mspif.h"
#endif
#endif

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XPSH)

/*types-need to think maybe this should be improved to 0 binary*/
#define DEF_PRIVATE_DATA_RAM	"0"
#define DEF_PRIVATE_DATA_DISK	"0000"
#define DEF_CLIENT_DATA_RAM		"NONE"


/*PSC client name for XSIGNUP*/
#define XSIGNUP_XCLIENT_NAME	"XSIGNUP"

/*default duration*/
#define XSIGNUP_DEF_DURATION 		(MILI_PER_SEC*1235)
/*default channel numebr*/
#define XSIGNUP_DEF_CHANNEL_NUMBER		(1)

#ifdef XPUSH_CONFIG_MIN_SIGNUP_EXPIRATION_ON
/* when to check expiration*/
#define XSIGNUP_DEAMON_DURATION (MILI_PER_MIN)
/*how much time after expiration day, a crid should be expired*/
/*repeat duration of timer*/
#define XSIGNUP_TIMER_REPEAT_DURATION (MILI_PER_MIN)

#else
/* when to check expiration*/
#define XSIGNUP_DEAMON_DURATION (MILI_PER_DAY)

/* [YS@NDS, 04/06/06] CQ 94381, do not add an extra day to CRID expiration. We added the extra
* day as a legacy from Series Link. We did not want to miss the last event in case it was
* broadcasted on the day of expiration and the expiration is set to the beginning of the day.
* The application and CRID Resolver assign the expiration to 23:59 GMT. */

/*how much time after expiration day, a crid should be expired*/
/*#define XSIGNUP_EXPIRE_RANGE (MILI_PER_DAY)*/

/* -- End of Change -- */

/*repeat duration of timer*/
#define XSIGNUP_TIMER_REPEAT_DURATION (MILI_PER_MIN*10)
#endif /*XPUSH_CONFIG_MIN_SIGNUP_EXPIRATION_ON*/

/*How many bookings we can do per one resolution process -i.e. between timers*/
/*#define XSIGNUP_MAX_BOOKING_PER_DOC 12*/


/* [SY@NDS, 30/06/05] Added for SkyLA */
/* -- End of change -- */

#define MAX_OPEN_SIGNUP_LISTS XSIGNUP_DB_MAX_INDEXES

/*NA@NDS split the delete of more then XSIGNUP_MAX_DELETE_ITEMS
  this is part of CQ59726 fix*/
#ifdef XPUSH_CONFIG_SPLITTING_DELETE
#define XSIGNUP_MAX_DELETE_ITEMS 20/*maximum delete item synchronously*/
#define XSIGNUP_NUMBER_DELETE_SLOTS 20/*maximum delete item synchronously*/

typedef struct _XSIGNUP_HANDLE_NODE
{
    STATICLIST_HEADER           header;
	XSIGNUP_HANDLE				signup_handle;
} XSIGNUP_HANDLE_NODE;

/*allocate the list of signup handles*/
static STATICLIST               signup_remain_delete_handle_list;
static XSIGNUP_HANDLE_NODE		signup_remain_delete_handle_list_buffer[XSIGNUP_NUMBER_DELETE_SLOTS + 1];

#endif /*XPUSH_CONFIG_SPLITTING_DELETE*/
/*End of change*/

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
static XBOOL XsignUpQueueEntered=XTRUE;
static XBOOL TimeArrivedEntered =XTRUE;
#endif


/* Storing client handle for each open catalog. */

#define XSIGNUP_LIST_MAX_NAME_SIZE 8
typedef struct _XSIGNUP_ENTRY
{
    XSIGNUP_LIST_HANDLE signup_list_handle;
	XUCHAR name [XSIGNUP_LIST_MAX_NAME_SIZE];
}XSIGNUP_ENTRY;



typedef enum _XSIGNUP_DEBUG_ID{
	XSIGNUP_FIRST_DEBUG_ID=5550,
	XSIGNUP_ADD_DEBUG_ID,
	XSIGNUP_DELETE_DEBUG_ID,
	XSIGNUP_FIND_DEBUG_ID,
	XSIGNUP_FIND_ID_DEBUG_ID,
	XSIGNUP_LAST_DEBUG_ID
} XSIGNUP_DEBUG_ID;
#define XSIGNUP_DEBUG_SIZE 16

typedef enum _E_XSIGNUP_DEL_COND{
		E_XSIGNUP_DELETE_COND_IF_NONE=0,		/*if delete none*/
		E_XSIGNUP_DELETE_COND_IF_ALL,		/*if delete all*/
		E_XSIGNUP_DELETE_COND_IF_TEMP,		/*if signup adding didn't complete transaction*/
		E_XSIGNUP_DELETE_COND_IF_EXPIRED,	/*if signup was expired*/
		E_XSIGNUP_DELETE_COND_IF_MARKED,		/*if was marked to delete-needs to be deleted*/
		/* [SY@NDS, 30/06/05] Added for SkyLA */
		E_XSIGNUP_DELETE_COND_IF_EXPLICIT,	/*if signup is deleted explicitly */
		/* -- End of change -- */
	/*Refer CQ 990281*/
	#ifdef XTVSER_FEATURE_NETWORK_QUOTA_REMOVAL
		E_XSIGNUP_DELETE_COND_IF_NW_QUOTA,		/* if signup is present in network quota*/
	#endif
		E_XSIGNUP_DELETE_COND_IF_LAST
} E_XSIGNUP_DEL_COND;

#define ILLEGAL_INDEX -1

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

#define MAX_TRANSCODE_ITEMS_PER_ITERATION 10

#endif

#ifdef XTVSER_FEATURE_EMD_SUPPORT
#define SQL_QUERY_LEN 1024
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
/*
 * Semaphore used to wait for MSP callback which will be called once
 * all the MSP sessions,associated with the series to be deleted, are cleared.
 */
static void *SeriesDeletionSem = NULL;
#endif
#endif
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XSIGNUP_ENTRY OpenSignupLists[MAX_OPEN_SIGNUP_LISTS];

static XULONG Xsignup_list_indexes[MAX_OPEN_SIGNUP_LISTS];
static XSIGNUP_OBJ xsignup_this;

static int xpush_cridres_pending_messages = 0; /*the number of cridres messages in xpush queue*/

/*signup_instance del_signup_list[XSIGNUP_DEL_LIST_MAX];*/
extern signup_instance signup_dellist[XSIGNUP_DEL_LIST_MAX];



static  XULONG  isSignupSyncInProgress = XFALSE;
/*****************************************************************************\
  \Extern Functions
\*****************************************************************************/
/* TODO: This declaration shall be removed once these functions are exported to
* the XTVSer/inc library */
/*---------------------------------------------------------------------------*/
extern XSTATUS CATALOG_SetChangesLoop (XBOOL is_loop _in_);
/*---------------------------------------------------------------------------*/
extern XSTATUS CATALOG_ChangeLoopCommit (XCATHANDLE cat_handle _in_);
/*---------------------------------------------------------------------------*/
extern XSTATUS XPUSHUTIL_SynchDeleteItem();
/*---------------------------------------------------------------------------*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
SYSTEM_STATUS DBP_UpdateTranscodeData(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ ULONG num_of_contents);
#ifdef XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT
extern XSTATUS DBP_GetTranscodeTransID(_out_ XULONG *id);
#endif
#endif
/*---------------------------------------------------------------------------*/

/*****************************************************************************\
  \Functions Declarations
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
#if 0
PRVFUNC XSTATUS XSIGNUP_getDebugStr (
							_in_  XULONG  info,
							_out_ XUCHAR  *str);
#endif
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_SetFilterId ( _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                      _in_ XULONG val);
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_GetFilterId ( _in_  XSIGNUP_LIST_HANDLE  signup_list_handle,
	_out_ XULONG *pVal );
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_DeletePrograms_CSER ( _in_	XSIGNUP_LIST_HANDLE	signup_list_handle,
                                              _in_  XSIGNUP_HANDLE signup_handle);
/*---------------------------------------------------------------------------*/
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
PRVFUNC XSTATUS XSIGNUP_CleanGhostPTEvents( void );
#endif
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_HandleSems_EventScheduleUpdate( _in_ XCATHANDLE cat_handle,
                                                        _in_ XLOCATOR_EVENT * event_ref);

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_storeNewList(_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										_in_ XUCHAR *name);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_freeClosedList(_in_ XSIGNUP_LIST_HANDLE signup_list_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_findListIndex(_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
	_out_ XLONG *xindex _out_);

/* [SY@NDS, 30/06/05] Added for SkyLA */
/*---------------------------------------------------------------------------*/
#ifdef XPUSH_CONFIG_ARCHIVE_EXPIRED_CRIDS
PRVFUNC XSTATUS XSIGNUP_ArchiveCrid (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									 _in_ XSIGNUP_HANDLE	  signup_handle);
#endif /*XPUSH_CONFIG_ARCHIVE_EXPIRED_CRIDS*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_HashCrid (XPUSH_CRID* p_crid,XULONG *pHashed);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_CommitDeleteItemInternal(_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
												 _in_ XSIGNUP_HANDLE      signup_handle,
											     _in_ E_XSIGNUP_DEL_COND  cond);
/* -- End of change -- */
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_PSCCheckup (XSIGNUP_LIST_HANDLE signup_list_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_ShouldDelete (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									 _in_ XSIGNUP_HANDLE new_handle,
									 _in_ E_XSIGNUP_DEL_COND cond,
									 _out_ XBOOL *pShould_del);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_DeleteByCond (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,_in_ E_XSIGNUP_DEL_COND cond);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_IsCridEqual (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									_in_ XSIGNUP_HANDLE signup_handle,
									_in_ XPUSH_CRID* p_crid,
									_out_ XBOOL *pEqual);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_DBCleanup (_in_ XSIGNUP_LIST_HANDLE signup_list_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_CheckDeleteLoop (_in_ XSIGNUP_LIST_HANDLE signup_list_handle);
/*---------------------------------------------------------------------------*/
XSTATUS XSIGNUP_DeleteProgramByPolicy (_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle,
												 _in_ E_XSIGNUP_DELETION_ACTION del_action,
											   _in_ E_XSIGNUP_DELETION_REASON del_reason);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_FindInternal (
_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
_in_ XPUSH_CRID				*crid,
_out_ XSIGNUP_HANDLE 		*pSignup_handle
);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_FindByIdInternal (
_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
_out_ XSIGNUP_HANDLE 		*pSignup_handle,
_in_ XSIGNUP_ID 			signup_id
);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_InitCridresState (
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle
);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_deletePrograms (
	_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
	_in_ XSIGNUP_HANDLE signup_handle
);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_CompareEventSignup(
    _in_  XSIGNUP_LIST_HANDLE	signup_list_handle,
    _in_  XSIGNUP_HANDLE signup_handle,
	_in_  XCATHANDLE cat_handle,
	_in_  XPROGHANDLE prog_handle,
	_out_ XUCHAR *IsExclusivelyPrime);
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_GetServiceRefFromSignup(
                         _in_ XSIGNUP_LIST_HANDLE   signup_list_handle,
                         _in_ XSIGNUP_HANDLE signup_handle,
                         _in_ XLOCATOR_EVENT * service_ref);

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_countPrograms (
	_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
	_in_ XSIGNUP_HANDLE signup_handle,
	_out_ XULONG *pNum
);
/*---------------------------------------------------------------------------*/
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
#if defined(XTVSER_FEATURE_EMD_SUPPORT) && defined(XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT)
PRVFUNC XSTATUS TRANSSIGNUP_DBCleanup(_in_ XSIGNUP_LIST_HANDLE signup_list_handle, _in_ XSIGNUP_HANDLE signup_handle);
    /*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_UnlinkTranscodePrograms(_in_ XCATHANDLE cat_handle,
                                                _in_ XPROGHANDLE prog_handle,
                                                _in_ XCATHANDLE trans_cat_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_HandleTempTranscodeProcessEx(void);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_HandleTempAddTranscodeEx(_in_ XULONG *src_signup_id, _in_ XULONG *trans_signup_id);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_HandleTempDelTranscodeEx(_in_ XULONG *src_signup_id, _in_ XULONG *trans_signup_id);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_CheckAndResetIsTranscodeFlag(_in_ XSIGNUP_LIST_HANDLE signup_list_handle, _in_ XULONG *src_signup_id);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_CountTranscodePrograms(_in_ XULONG *trans_signup_id, _out_ XULONG *pNum);
#else
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_HandleTempTranscodeProcess(void);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_HandleTempAddTranscode(_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
																	_in_ XSIGNUP_HANDLE signup_handle);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_HandleTempDelTranscode(_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
																	_in_ XSIGNUP_HANDLE signup_handle);
/*---------------------------------------------------------------------------*/
#endif
#ifdef XTVSER_FEATURE_EMD_SUPPORT
PRVFUNC XSTATUS XSIGNUP_RemoveMSPSessionsIfExists(XULONG *to_del_prog_id, XULONG *num_ids,
                            XULONG *to_del_trans_prog_id, XULONG *num_trans_ids);
#endif
#endif
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_SetBaseDate (_out_ XTIME *pTime,XULONG duration_from_now);
/*---------------------------------------------------------------------------
  timer callback
---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_Timer (ALARM_REL* data);
/*-----------------------
  timer callback
-----------------------*/
PRVFUNC XSTATUS XSIGNUP_TimerProcess (
	_in_ XSIGNUP_LIST_HANDLE	signup_list_handle
);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS	XSIGNUP_CheckDelete (XSIGNUP_LIST_HANDLE signup_list_handle,
								 XSIGNUP_HANDLE signup_handle,
								 XSTRING str);
/*---------------------------------------------------------------------------*/
#ifdef XPUSH_CONFIG_SUPPORT_MATERIAL_ID
PRVFUNC XSTATUS XSIGNUP_DeleteCridMID(_in_  XSIGNUP_HANDLE signup_handle,
									  _in_  XUSHORT	       material_id,
									  _in_  XUCHAR         version,
									  _in_  E_XSIGNUP_DELETION_ACTION deletion_action);

#endif /*XPUSH_CONFIG_SUPPORT_MATERIAL_ID*/

/*---------------------------------------------------------------------------*/
#ifdef XTVSER_CONFIG_PROJECT_DBS
PKGFUNC XSTATUS XSIGNUP_ChangeBookingType (  _in_ XSIGNUP_HANDLE signup_handle );

#endif

#if defined (XTVSER_FEATURE_BDL)
PRVFUNC XSTATUS XSIGNUP_CleanupBDL();
#endif

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XSTATUS SIGNUP_GetFromSqliteDB ( _in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
									_in_ XSIGNUP_HANDLE				signup_handle,int prop,
									DBP_XTV_CONTENT_ELEMENT *content_element);
PUBFUNC XSTATUS XPUSHDEF_GetFilterQueryString(_in_  XSIGNUP_LIST_HANDLE	signup_list_handle, XUCHAR* sql_query, XULONG *query_length);
PRVFUNC XSTATUS XSIGNUP_PPVR_FindInternal( _in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
_in_ XPUSH_CRID				*crid,
_out_ XSIGNUP_HANDLE 		*pSignup_handle) ;
PUBFUNC XSTATUS DP_DeleteGroup(_in_ DBP_DB_TYPE db_type, _in_ XULONG num_of_ids, _in_ XULONG *id);
PUBFUNC XSTATUS DP_GroupUpdateInDb(_in_ DBP_DB_TYPE db_type,
    _in_ XULONG filter_prop_num, _in_ XULONG filter_prop_value,
    _in_ XULONG update_prop_num, _in_ XULONG update_prop_value);
#endif
/*****************************************************************************\
  \Functions Bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Init( void ){
	XDEBUG_DEFINE_FUNC(XSIGNUP_Init)

	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;
	XSIGNUP_OBJ* this;
	int i=0;
	this=XSIGNUP_GetThis ();

/*MSCQ628317: [DVRlite] Series link functionality is not working
	this->fatal_error=W_XSIGNUP_NOT_READY_YET;
	this->xsignup_ready=XFALSE;
	this->cridres_ready=XFALSE;
*/
#ifdef XTVSER_FEATURE_XADS
   this->is_booking_cb = XNULL;
    this->end_of_booking_cb = XNULL;
    this->status_cb = XNULL;
    this->removed_signup_cb = XNULL;
#endif
/*NA@NDS split the delete of more then XSIGNUP_MAX_DELETE_ITEMS
  this is part of CQ59726 fix*/
#ifdef XPUSH_CONFIG_SPLITTING_DELETE
    /*Init the static list*/
    signup_remain_delete_handle_list.buf_begin = signup_remain_delete_handle_list_buffer;
    signup_remain_delete_handle_list.element_size = sizeof(XSIGNUP_HANDLE_NODE);
    signup_remain_delete_handle_list.num_elements = XSIGNUP_NUMBER_DELETE_SLOTS;
    STATICLIST_Init(&signup_remain_delete_handle_list, sizeof(signup_remain_delete_handle_list_buffer));
#endif /*XPUSH_CONFIG_SPLITTING_DELETE*/
/*End of change*/


    if (stat==X_OK){
		/* initialize catalog list */
		for (i = 0;i < MAX_OPEN_SIGNUP_LISTS;i++) {
			OpenSignupLists[i].signup_list_handle = XSIGNUP_LIST_ILLEGAL;
		}
		memset (Xsignup_list_indexes, 0, XSIGNUP_DB_MAX_INDEXES * sizeof(XULONG));
	}
	this->dynamic_filter_settings.prop_num=E_XSIGNUP_PROP_LAST;
	memset(this->dynamic_filter_settings.value,0,sizeof(this->dynamic_filter_settings.value));
	this->dynamic_filter_settings.action=XSIGNUP_DYNAMIC_FILTER_COMPARE_EQUAL;




	if (stat==X_OK){
		stat=XPUSHDEF_SetDefFunctions ();
	}
	XDEBUG_LOW_REPORT_1(0u, "0  0x%x\n",stat);

	if (stat == X_OK){
	    stat = XSIGNUP_DB_Init();
	}

	/*create an xsignup db client*/
	if (stat == X_OK) {
		stat = XSIGNUP_DB_ClientAdd(&(this->client));
	}

	XDEBUG_LOW_REPORT_1(0u, "1 0x%x\n",stat);

	/* add xsignup as a psc client*/
	if (stat==X_OK)
	{
		stat=XCLIENT_Add((XUCHAR *)XPUSH_XCLIENT_NAME, &(this->pvr_client_id));
	}
	XDEBUG_LOW_REPORT_2(0u, "2 this->client:%d,0x%x\n",this->pvr_client_id,stat);

	if (stat==X_OK)
	{
		stat=XCLIENT_Open(this->pvr_client_id, E_XCLIENT_NOTIFY_TYPE_FUNCTION, XPUSHEVNFY_PvrNotify);
	}
	XDEBUG_LOW_REPORT_1(0u, "3 0x%x\n",stat);


	if (stat==X_OK){
		stat=XCATALOG_Open (&(this->pvr_cat_all_handle),(XUCHAR *)"XP_ALL");
	}
	XDEBUG_LOW_REPORT_1(0u, "3.2 0x%x\n",stat);

	if (stat==X_OK){
		stat=XCATALOG_Open (&(this->pvr_cat_handle),(XUCHAR *)"XSIGNUP");
	}
	XDEBUG_LOW_REPORT_1(0u, "3.5 0x%x\n",stat);

	if (stat==X_OK){
		stat=XCATALOG_FilterSortType (this->pvr_cat_handle,E_XFILTER_SCHEDULE_EVENTS,E_XSORT_TIME);
	}

	if (stat==X_OK){
		stat=XCATALOG_SetClient (this->pvr_cat_handle,this->pvr_client_id);
	}
	XDEBUG_LOW_REPORT_1(0u, "3.7 0x%x\n",stat);
	if (stat==X_OK){
		stat=XCATALOG_Open (&(this->pvr_xpush_client_handle),(XUCHAR *)"XP_CL");
	}
	XDEBUG_LOW_REPORT_1(0u, "4 0x%x\n",stat);

   	/*must set client before filter incase of filter by client*/
	if (stat==X_OK){
		stat=XCATALOG_SetClient (this->pvr_xpush_client_handle,this->pvr_client_id);
	}
	XDEBUG_LOW_REPORT_1(0u, "4.2 0x%x\n",stat);
	if (stat==X_OK){
		stat=XCATALOG_FilterSortType (this->pvr_xpush_client_handle,E_XFILTER_CLIENT,E_XSORT_TIME);
	}
	XDEBUG_LOW_REPORT_1(0u, "4.5 0x%x\n",stat);

#ifdef XPUSH_CONFIG_SUPPORT_HISTORY
	if (stat==X_OK){
		stat=XCATALOG_Open (&(this->pvr_client_no_cancelled_handle),(XUCHAR *)"XP_CL_NO_CANCELLED");
	}
	XDEBUG_HIGH_REPORT_1(0u, "4.8.1 0x%x\n",stat);

	if (stat==X_OK){
		stat=XCATALOG_SetClient (this->pvr_client_no_cancelled_handle,this->pvr_client_id);
	}
	XDEBUG_HIGH_REPORT_1(0u, "4.8.2 0x%x\n",stat);

	if (stat==X_OK){
		stat=XCATALOG_FilterSortType (this->pvr_client_no_cancelled_handle,E_XFILTER_CLIENT_NOT_CANCELLED,E_XSORT_TIME);
	}
	XDEBUG_HIGH_REPORT_1(0u, "4.8.3 0x%x\n",stat);
#endif /*XPUSH_CONFIG_SUPPORT_HISTORY*/

#ifdef XPUSH_CONFIG_MANREC
	if (stat==X_OK){
		stat=XCATALOG_Open (&(this->pvr_manrec_handle),(XUCHAR *)"MANREC");
	}
	XDEBUG_LOW_REPORT_1(0u, "5 0x%x\n",stat);

	if (stat==X_OK){
		stat=XCATALOG_FilterSortType (this->pvr_manrec_handle,E_XFILTER_MANUAL_RECORD,E_XSORT_TIME);
	}
	XDEBUG_LOW_REPORT_1(0u, "5.5 0x%x\n",stat);

	if (stat==X_OK){
		stat=XCATALOG_SetClient (this->pvr_manrec_handle,this->pvr_client_id);
	}
	XDEBUG_LOW_REPORT_1(0u, "5.7 0x%x\n",stat);
#endif

#ifdef DELETE_PDL_GROUP_WITH_SERIES_ID
	if (stat==X_OK){
		stat=XCATALOG_Open (&(this->pvr_download_handle),(XUCHAR *)"XSIGNUP_IP");
	}
	XDEBUG_LOW_REPORT_1(0u, "5.9.0x%x\n",stat);

	if (stat==X_OK){
		stat=XCATALOG_FilterSortType (this->pvr_download_handle,E_XFILTER_FULLY_DOWNLOADED_AND_FAILED,E_XSORT_TIME);
	}
	XDEBUG_LOW_REPORT_1(0u, "5.9.2x%x\n",stat);

	if (stat==X_OK){
		stat=XCATALOG_SetClient (this->pvr_download_handle,this->pvr_client_id);
	}
	XDEBUG_LOW_REPORT_1(0u, "5.9.2x%x\n",stat);
#endif

#ifdef XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS
	if (stat==X_OK){
		stat=XCATALOG_Open (&(this->pvr_cat_todo_handle),(XUCHAR *)"XP_TODO");
	}
	XDEBUG_LOW_REPORT_1(0u, "6 0x%x\n",stat);

	if (stat==X_OK){
		stat=XCATALOG_FilterSortType(this->pvr_cat_todo_handle,E_XFILTER_TODO,E_XSORT_TIME);
	}

	XDEBUG_LOW_REPORT_1(0u, "6.5 0x%x\n",stat);

	if (stat==X_OK){
		stat=XCATALOG_SetClient (this->pvr_cat_todo_handle,this->pvr_client_id);
	}
	XDEBUG_LOW_REPORT_1(0u, "6.7 0x%x\n",stat);
#endif /* XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS */

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	if (stat==X_OK){
		stat=XCATALOG_Open (&(this->transcode_cat_handle),(XUCHAR *)"XP_TRANSCODE");
	}
	XDEBUG_LOW_REPORT_1(0u, "7 0x%x\n",stat);

	if (stat==X_OK){
		stat=XCATALOG_FilterSortType(this->transcode_cat_handle,E_XFILTER_TRANSCODE,E_XSORT_TIME);
	}

	XDEBUG_LOW_REPORT_1(0u, "7.5 0x%x\n",stat);

	if (stat==X_OK){
		stat=XCATALOG_SetClient (this->transcode_cat_handle,this->pvr_client_id);
	}
	XDEBUG_LOW_REPORT_1(0u, "7.7 0x%x\n",stat);
#ifdef XTVSER_FEATURE_EMD_SUPPORT
    if(stat == X_OK)
    {
        stat = X_NDS_OS_CreateSemaphore ( &SeriesDeletionSem, 1 ); /* non blocking semaphore */
    }
	XDEBUG_LOW_REPORT_1(0u, "7.8 0x%x\n",stat);
#endif
#endif

	/* need to think - do I need to wait to my bookings only, or to all?
	for the mean while listen only to client bookings,
	but for these bookings, to all messages*/
	if (stat==X_OK){
		stat = XCLIENT_SetPropNumber(this->pvr_client_id, E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS,
			F_XCLIENT_MSG_GROUP_ALL);
	}

	XDEBUG_LOW_REPORT_3(0u, "7 min:0x%x,max:0x%x,0x%x\n",XPUSH_MIN_PRIORITY,XPUSH_MAX_PRIORITY,stat);

    if (stat == X_OK)
	{
        stat = XCLIENT_SetPropNumber(this->pvr_client_id,
			E_XCLIENT_PROP_MIN_PRIORITY,XPUSH_MIN_PRIORITY);
	}
    if (stat == X_OK)
	{
        stat = XCLIENT_SetPropNumber(this->pvr_client_id,
			E_XCLIENT_PROP_MAX_PRIORITY, XPUSH_MAX_PRIORITY);
	}
    if (stat == X_OK)
	{
        stat = XCLIENT_SetPropNumber(this->pvr_client_id,
			E_XCLIENT_PROP_BOOKING_PRIORITY,XPUSH_MIN_PRIORITY);
	}
	XDEBUG_LOW_REPORT_1(0u, "8 0x%x\n",stat);

	/*note: no notify function is set,
	because I think XSIGNUP needn't listen to notifications-
	its just need to have a psc handle for deleting cres*/

	/*lock catalog*/
    if (stat == X_OK) {
        lock_stat = XSIGNUP_DB_WriteLock (this->client);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
        stat = lock_stat;
    }
	if (stat==X_OK){
		stat=XSIGNUP_OpenInternal (&(this->internal_signup_handle),(XSTRING)"XSIGNUP",XSIGNUP_FILTER_NONE,XSIGNUP_SORT_NAME);
	}
	if (stat==X_OK){
		stat=XSIGNUP_OpenInternal (&(this->queue_signup_handle),(XSTRING)"XSIGNUP",XSIGNUP_FILTER_NONE,XSIGNUP_SORT_EXPIRATION_TIME);
	}
	XDEBUG_LOW_REPORT_1(0u, "9 0x%x\n",stat);

	/*might need to move this to psc delete message handeling*/
	if (stat==X_OK){
		stat=XSIGNUP_OpenInternal (&(this->psc_signup_handle),(XSTRING)"XSIGNUP",XSIGNUP_FILTER_NONE,XSIGNUP_SORT_EXPIRATION_TIME);
	}
	XDEBUG_LOW_REPORT_1(0u, "10 0x%x\n",stat);
	if (stat==X_OK){
		stat=XSIGNUP_OpenInternal (&(this->cridres_signup_handle),(XSTRING)"CRIDRES",XSIGNUP_FILTER_NONE,XSIGNUP_SORT_EXPIRATION_TIME);
	}

#ifdef XPUSH_CONFIG_MANREC
	if (stat==X_OK){
		stat=MANREC_Init (this->pvr_manrec_handle);
	}
#endif
	XDEBUG_LOW_REPORT_1(0u, "12 0x%x\n",stat);

	/*lock catalog*/
    if (lock_stat == X_OK) {
        lock_stat = XSIGNUP_DB_WriteUnlock (this->client);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
        stat = lock_stat;
    }
#ifdef XPUSH_CONFIG_XPUSHOGLUE
    if (stat==X_OK){
        stat=XPUSHOGLUE_Init();
    }
#endif /* XPUSH_CONFIG_XPUSHOGLUE */
	if ((this->fatal_error==X_OK)||(this->fatal_error==W_XSIGNUP_NOT_READY_YET)){
		this->fatal_error=stat;
	}

	XDEBUG_LOW_REPORT_1(0u, "12.5 0x%x\n",stat);

#ifndef XTVSER_FEATURE_EMD_SUPPORT
	/*init statuses of signups*/
	if (stat==X_OK){
		stat=XSIGNUP_InitCridresState (this->internal_signup_handle);
	}

	XDEBUG_LOW_REPORT_1(0u, "13 0x%x\n",stat);


#endif


	if (stat==X_OK){
		stat=XPUSH_PROJECT_Init ();
	}
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
	MIL_LOG_0(stat, XPUSH_INITIALIZATION__);
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
	XDEBUG_LOW_REPORT_1(0u, "14 0x%x\n",stat);
    memset(signup_dellist,0,sizeof(signup_dellist));

#ifdef XPUSH_CONFIG_MOR_FAMILY
          /* To make the signup DB available without RF( time unavailable)  ULive00887302,ULive 880277 */
	if (stat == X_OK) {
		stat = XSIGNUP_SchemaChange ();
	}
	/*xsignup is ready for requests-lock for cridres cb */
	if (stat==X_OK){
	  this->xsignup_ready=XTRUE;
	}
	XDEBUG_LOW_REPORT_1(0u, "14.5 MOR 0x%x\n",stat);
	if (this->table.ready_func !=XNULL){
		XDEBUG_LOW_REPORT_0(0u, "before calling client ready\n");
		this->table.ready_func();
		XDEBUG_LOW_REPORT_0(0u, "after calling client ready\n");
	}


#endif

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
		XSIGNUP_CleanGhostPTEvents();
#endif

	XSIGNUP_Debug (this->internal_signup_handle);
        XDEBUG_LOW_REPORT_1(0u, "15 0x%x\n",stat);



	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_SetBaseDate (_out_ XTIME *pTime,XULONG duration_from_now){
/*!<
  \Description: set basic time for boot
  \Parameters:
      \- pTime : the time to start with
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XSIGNUP_SetBaseDate)
	XSTATUS stat=X_OK;
	TDATE_GREGORIAN greg;	/*gregorian date*/
#ifdef XPUSH_CONFIG_TIMER_LOCAL_TIME
	XTIME local_time = {0,0};       /*local time*/
#endif /*XPUSH_CONFIG_TIMER_LOCAL_TIME*/

	pTime->time=0;
	pTime->milli=0;

	if (stat == X_OK)
	{
		stat=TDATE_GetCurrent (pTime);
	}
	/*mika changed 15/11/04 to store tomorrows midnight*/
	if (stat == X_OK)
	{
		(*pTime)=TDATE_Add (*pTime,duration_from_now);
	}
#ifdef XPUSH_CONFIG_TIMER_LOCAL_TIME
	/*we want to set it to local time 0,0*/
	if (stat == X_OK)
	{
		stat=XMW_TIME_ConvertToLocal ((*pTime),&local_time);
	}
	if (stat == X_OK)
	{
		pTime->time = local_time.time;
	}
#endif /*XPUSH_CONFIG_TIMER_LOCAL_TIME*/
	if(stat == X_OK)
	{
		stat = TDATE_ToGregorian ((*pTime),&greg);
	}
	if (stat == X_OK)
	{
		greg.hours=0;/*set to midnight*/
		greg.mins=0;/*set to midnight*/
		stat = TDATE_FromGregorian (&greg,pTime);
	}
#ifdef XPUSH_CONFIG_TIMER_LOCAL_TIME
	/*back from local time*/
	if (stat == X_OK)
	{
		local_time.time = pTime->time;
	}
	if (stat == X_OK)
	{
		stat=XMW_TIME_ConvertToUTC (local_time,pTime);
	}
#endif /*XPUSH_CONFIG_TIMER_LOCAL_TIME*/
	/*debug:*/
	if(stat == X_OK)
	{
		stat=TDATE_ToGregorian (*pTime,&greg);
	}
	XDEBUG_LOW_REPORT_6(0u, "[%d,%d,%d][%d,%d]0x%x\n",greg.year,greg.month,greg.day,greg.hours,greg.mins,stat);

	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_TimeArrived ( void ){
	XDEBUG_DEFINE_FUNC(XSIGNUP_TimeArrived)
	XSIGNUP_OBJ* this;
	XULONG handle_to_nothing;		/*incase cridres was already initilized*/
	XSTATUS stat=X_OK;
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
	static XBOOL first =XTRUE;
#endif

	TRACEMSG("");

	this=XSIGNUP_GetThis ();
	stat=XSIGNUP_GetFatalError ();

	XDEBUG_LOW_REPORT_1(0u, "0 0x%x\n",stat);
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
	if (first==XFALSE){
		return stat;
	}
	first=XFALSE;
#endif

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
     if (TimeArrivedEntered==XFALSE)
     {
              return stat;
     }
     TimeArrivedEntered=XFALSE;
#endif

#ifndef XPUSH_CONFIG_MOR_FAMILY
        /* If the hard coded version is greater than the current version, initialize the new schema*/
	if (stat == X_OK) {
		stat = XSIGNUP_SchemaChange ();
	}
#endif	/* XPUSH_CONFIG_MOR_FAMILY  */
	/*delete all the signups which were TEMPORARY*/
	if (stat==X_OK){
		stat=XSIGNUP_Cleanup (this->internal_signup_handle);
	}
	XDEBUG_LOW_REPORT_1(0u, "1 0x%x\n",stat);

	/*delete all expired signups and marked as deleted*/
	if (stat==X_OK){
		stat=XSIGNUP_DBCleanup (this->internal_signup_handle);
	}
	XDEBUG_LOW_REPORT_1(0u, "1.5 0x%x\n",stat);

#ifdef XPUSH_CONFIG_MANREC
	if (stat==X_OK){
		stat=MANREC_Resolve ();
	}
#endif
	XDEBUG_LOW_REPORT_1(0u, "2 0x%x\n",stat);

	if (stat==X_OK){
		this->timer.repeat=XTRUE;
		this->timer.timer_proc=XSIGNUP_Timer;
		this->timer.userdata=XNULL;
		this->timer.milli=XSIGNUP_TIMER_REPEAT_DURATION;
		stat=ALARM_SetREL (&(this->timer));
	}

	if (stat==X_OK){
		stat=XSIGNUP_SetBaseDate (&(this->last_deamon_date),0);
	}
	XDEBUG_LOW_REPORT_1(0u, "3 0x%x\n",stat);

	if (stat==X_OK){
		stat=XSIGNUP_PSCCheckup (this->internal_signup_handle);
	}

	XDEBUG_LOW_REPORT_1(0u, "4 0x%x\n",stat);

#ifndef XPUSH_CONFIG_MOR_FAMILY
	/* ULive00887302,ULive 880277 [IN]:  a). STB fail to list max movie content after boot-up without RF.
	tell client xpush is ready*/

	/*xsignup is ready for requests-lock for cridres cb */
	if (stat==X_OK){
		this->xsignup_ready=XTRUE;
	}
#endif /* XPUSH_CONFIG_MOR_FAMILY */
	/*tell client xpush is ready
	NOTE: do it even if there is a fatal error?*/

	if (this->table.ready_func !=XNULL){
		XDEBUG_LOW_REPORT_0(0u, "before calling client ready\n");
		this->table.ready_func();
		XDEBUG_LOW_REPORT_0(0u, "after calling client ready\n");
	}


    if (this->table.internal_ready_func !=XNULL){
        this->table.internal_ready_func();
	}

	/*if cridres was already initilized*/
	XDEBUG_LOW_REPORT_3(0u, "before cb init:%d,%d,0x%x\n",this->cridres_ready,this->xsignup_ready,stat);

	if (stat==X_OK){
		if (this->cridres_ready==XTRUE){
			XDEBUG_LOW_REPORT_1(0u, "calling cridres:%d",this->xsignup_ready);
			stat=CRIDRES_CB_Initlized (& handle_to_nothing);
		}
	}

#ifdef MOTD_DEMO
	if (stat==X_OK){
		MOTD_DemoInit ();
	}
#endif

	if (stat==X_OK){
		stat = XSIGNUP_Debug (this->internal_signup_handle);
	}
#ifdef XTVSER_CONFIG_SUPPRESS_ON
	if (stat==X_OK){
		stat= SUPPRESS_Debug();
	}
#endif /*XTVSER_CONFIG_SUPPRESS_ON */

	XDEBUG_LOW_REPORT_1(0u, "5 0x%x\n",stat);


	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Term( void )
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_Term)
	XSTATUS stat=X_OK;
    XSIGNUP_OBJ *this;

	XDEBUG_APIENTER_0(0u, "(void)");
    this=XSIGNUP_GetThis ();

    /*if signups aren't closed close them */
    stat = XSIGNUP_Close (this->internal_signup_handle);

/*if signups aren't closed close them */
    if (stat == X_OK) {
        stat = XSIGNUP_Close (this->psc_signup_handle);
    }
    else { /*if stat!=ok it means  was closed*/
        stat = X_OK;
    }
    /*what about crid resolver signup handle list? I think it needs to be closed too*/
    if (stat == X_OK) {
        stat = XSIGNUP_Close (this->cridres_signup_handle);
    }
    else { /*if stat!=ok it means was closed*/
        stat = X_OK;
    }

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	ALARM_ClearREL(&(this->timer)); //added this
#endif
    /*close db infrastructure*/
    if (stat == X_OK){
        stat = XSIGNUP_DB_Term();
    }
	this->fatal_error=W_XSIGNUP_NOT_READY_YET;

	if (stat==W_XSIGNUP_NOT_READY_YET){
		XDEBUG_LOW_REPORT_1(0u, "will ignore:0x%x\n",stat);
		stat=X_OK;
	}
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
    TimeArrivedEntered =XTRUE;
    XsignUpQueueEntered=XTRUE;
#endif

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Open ( _out_ XSIGNUP_LIST_HANDLE *signup_list_handle, _in_ XSTRING app_name)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_Open)
    XSTATUS stat = X_OK;/*function status*/
    XSTATUS lock_stat = X_ERROR; /*function status*/
    XSIGNUP_OBJ *this;/*this object*/

	XDEBUG_APIENTER_1(0u, "(XSTRING:%s)", app_name);

#ifndef XTVSER_CONFIG_XPUSH_ON
	return (W_XSIGNUP_NOT_READY_YET);
#endif
	stat=XSIGNUP_GetFatalError ();
	this=XSIGNUP_GetThis ();
/*MF@NDS added 27/06/2007 to make xsignup_open not ready */

	if ((stat==X_OK)&&(this->xsignup_ready==XFALSE)){
		XDEBUG_LOW_REPORT_0(0u, "db ready, but xsignup_ready==XFALSE Time arrived message has not come !!\n");
		stat=W_XSIGNUP_NOT_READY_YET;
	}
	/*lock catalog*/
    if (stat == X_OK) {
        lock_stat = XSIGNUP_WriteLock  (this->client);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
        stat = lock_stat;
    }
	/*open*/
	if (stat==X_OK){
		stat=XSIGNUP_OpenInternal (signup_list_handle,app_name, XSIGNUP_FILTER_NONE,XSIGNUP_SORT_PRIORITY);
	}
	XDEBUG_LOW_REPORT_3(0u, "0x%x,<%10s>,0x%x\n",*signup_list_handle,app_name,stat);

	/*unlock signup*/
    if (lock_stat == X_OK) {
        lock_stat = XSIGNUP_WriteUnlock  (this->client);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
        stat = lock_stat;
    }

	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_(XSIGNUP_LIST_HANDLE*:0x%x)", stat, *signup_list_handle);
    return  (stat);
}

/*---------------------------------------------------------------------------*/
XSTATUS XSIGNUP_OpenInternal ( _out_ XSIGNUP_LIST_HANDLE *signup_list_handle,
									  _in_ XSTRING app_name,
									  _in_ XSIGNUP_FILTER_FUNC_TYPE filter_type,
									  _in_ XSIGNUP_SORT_FUNC_TYPE sort_type)
/*!<
  \Description: add new cursor to signup db
  \Parameters:
  \signup_list_handle-new cursor
  \app_name-the name
  \filter_type-type of filter
  \sort_type-type of sort
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(XSIGNUP_OpenInternal)
    XSTATUS stat = X_OK;/*function status*/
    XSTATUS open_stat = X_OK;/*function status*/
    XSIGNUP_OBJ *this;/*this object*/
    XUSHORT xindex = (XUSHORT)ILLEGAL_INDEX;
    //XCLIENT_ID client_ID = XCLIENT_ILLEGAL_ID;
    int i=0;
	XSIGNUP_LIST_FILTER_FUNC filter=XNULL;
	XSIGNUP_LIST_SORT_FUNC sort=XNULL;


	this=XSIGNUP_GetThis ();

    /* Open a new XINFO cursor using the catalog xinfo client */
    if (stat == X_OK) {
        open_stat = XSIGNUP_DB_CursorAdd(this->client,(XDB_CURSOR **) signup_list_handle);
    }
    if ((stat == X_OK) && (open_stat != X_OK)) {
        stat = open_stat;
    }

    if (stat == X_OK) {
        stat = XSIGNUP_storeNewList(*signup_list_handle, app_name);
    }

    if (stat == X_OK) {
    	for (i = 0; i < XSIGNUP_DB_MAX_INDEXES; i++) {
        	if (Xsignup_list_indexes[i] == 0) {
            	xindex = i;
            	break;
        	}
    	}
    	if (i >= XSIGNUP_DB_MAX_INDEXES) {
        	stat = E_XSIGNUP_NO_MORE_LISTS;
    	}
	}

    if (stat == X_OK) {
        stat = XSIGNUP_DB_SetIndex (*signup_list_handle, xindex);
    }
    if (stat == X_OK) {
        Xsignup_list_indexes[xindex]++;
    }
	XDEBUG_LOW_REPORT_1(0u, "xpush view:%d\n",xindex);
	/*filter and sort-done internally-not using public function as its in read lock-
	will cause dead lock*/
	if (stat==X_OK){
		stat=this->table.get_filter_func (filter_type,&filter);
	}
	if (stat==X_OK){
		stat=this->table.get_sort_func (sort_type,&sort);
	}
    if (stat == X_OK) {
    	stat = XSIGNUP_DB_Filter_Sort ( *signup_list_handle, filter, sort);
	}

	/* If there was an error after opening the catalog. */
    if ((stat != X_OK) && (open_stat == X_OK)) {
        XSIGNUP_CloseInternal (*signup_list_handle);
        *signup_list_handle = XSIGNUP_LIST_ILLEGAL;
    }
	return  (stat);

}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Close (XSIGNUP_LIST_HANDLE signup_list_handle)
{

    XDEBUG_DEFINE_FUNC(XSIGNUP_Close)
    XSTATUS stat = X_OK; /*function status*/
    XSTATUS lock_stat = X_ERROR;
#ifndef XTVSER_CONFIG_XPUSH_ON
	return (W_XSIGNUP_NOT_READY_YET);
#endif
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		if (signup_list_handle == XSIGNUP_LIST_ILLEGAL){
			stat=E_XSIGNUP_INVALID_LIST;
		}
	}
    /*lock xsignup*/
    if (stat == X_OK){
        lock_stat = XSIGNUP_WriteLock (signup_list_handle);
	}
    if ((lock_stat != X_OK) && (stat == X_OK)){
        stat = lock_stat;
	}
/*close resources*/
    if (stat == X_OK) {
        stat = XSIGNUP_CloseInternal(signup_list_handle);
    }
     /*unlock xsignup*/
    if (lock_stat == X_OK){
        lock_stat = XSIGNUP_WriteUnlock (signup_list_handle);
	}
    if ((lock_stat != X_OK) && (stat == X_OK)){
        stat = lock_stat;
	}

    return stat;
}

/*===========================================================================*/
XSTATUS XSIGNUP_CloseInternal (XSIGNUP_LIST_HANDLE signup_list_handle)
{

    XDEBUG_DEFINE_FUNC(XSIGNUP_CloseInternal)
    XSTATUS stat = X_OK; /*function status*/
    XUSHORT xindex = (XUSHORT)ILLEGAL_INDEX;

	stat=XSIGNUP_GetFatalError ();

/*close resources*/
    if (stat == X_OK) {
        stat = XSIGNUP_freeClosedList(signup_list_handle);
    }
    if (stat == X_OK) {
        stat = XSIGNUP_DB_GetIndex (signup_list_handle, &xindex);
    }

    if (stat == X_OK) {
        Xsignup_list_indexes[xindex]--;
        stat = XSIGNUP_DB_CursorRemove(signup_list_handle);
    }
	XDEBUG_LOW_REPORT_1(0u, "xpush view:%d\n",xindex);
    return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_storeNewList(_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										_in_ XUCHAR *name)
/*!<
  \Description: Store newly openend catalog and connect it to
				the default client.
  \Parameters:
		In:
		  \- context_handle :
		  \- signup_list_handle : Handle of new catalog.
		  \- cat_name : Name of new catalog (for debug purposes).
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(XSIGNUP_storeNewList)
    XLONG xindex = -1;
    XSTATUS stat = X_OK;
    //XCLIENT_ID defaultClient = XCLIENT_ILLEGAL_ID;
    XSTATUS lock_stat = X_ERROR; /*catalog lock*/
	XSIGNUP_OBJ* this;							/*this object*/

	this=XSIGNUP_GetThis ();

    /* SARA_: we should use a semaphore here. */
    /*lock catalog*/
    if (stat == X_OK) {
        lock_stat = XSIGNUP_DB_WriteLock (this->client);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
        stat = lock_stat;
    }

	if (stat == X_OK) {
        for ( xindex = 0; xindex < MAX_OPEN_SIGNUP_LISTS;xindex++) {
            if (OpenSignupLists[xindex].signup_list_handle == XSIGNUP_LIST_ILLEGAL) {
                OpenSignupLists[xindex].signup_list_handle = signup_list_handle;
				strncpy((char *)OpenSignupLists[xindex].name, (char *)name, XSIGNUP_LIST_MAX_NAME_SIZE);
				OpenSignupLists[xindex].name[XSIGNUP_LIST_MAX_NAME_SIZE - 1] = 0;
                break;
            }
        }
    }

    if (xindex >= MAX_OPEN_SIGNUP_LISTS-2) {
        XDEBUG_ERROR_0(0u, "XSIGNUP has reached enf\n");
    }
	XDEBUG_LOW_REPORT_1(0u, "xpush view:%d\n",xindex);
    /*unlock catalog*/
    if (lock_stat == X_OK)
        lock_stat = XSIGNUP_DB_WriteUnlock (this->client);
    if ((lock_stat != X_OK) && (stat == X_OK))
        stat = lock_stat;

    if ((xindex >= MAX_OPEN_SIGNUP_LISTS) && (stat == X_OK)) {
        stat = X_ERROR;
    }

    return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_freeClosedList(_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
/*!<
  \Description: Free entry of closed list.
  \Parameters:
		In:
			signup_list_handle :	Handle of closed signup list.
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(XSIGNUP_freeClosedList)
    XSTATUS stat = X_OK;
    XLONG xindex = -1;
    XSTATUS lock_stat = X_ERROR; /*catalog lock*/
	XSIGNUP_OBJ* this;							/*this object*/


	this=XSIGNUP_GetThis ();
    /*lock signup*/
    if (stat == X_OK){
        lock_stat = XSIGNUP_DB_WriteLock (this->client);
	}
    if ((lock_stat != X_OK) && (stat == X_OK)){
        stat = lock_stat;
	}
    /*find xindex of list*/
    if (stat == X_OK) {
        stat = XSIGNUP_findListIndex(signup_list_handle, &xindex);
    }
/*release list*/
    if (stat == X_OK) {
        OpenSignupLists[xindex].signup_list_handle = XSIGNUP_LIST_ILLEGAL;
    }
	XDEBUG_LOW_REPORT_1(0u, "xpush view:%d\n",xindex);
    /*unlock signup*/
    if (lock_stat == X_OK){
        lock_stat = XSIGNUP_DB_WriteUnlock (this->client);
	}
    if ((lock_stat != X_OK) && (stat == X_OK)){
        stat = lock_stat;
	}

    return stat;
}



/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_findListIndex(_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										 _out_ XLONG *xindex _out_)
/*!<
  \Description: Find xindex of catalog in catalogs array.

  \Parameters:
		In:
			signup_list_handle :	Handle of signup list to find.
		Out:
			xindex :			Index in the array.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_findListIndex)
    XLONG i = -1;
    XSTATUS stat = X_OK;

    if (stat == X_OK) {
        for ( i = 0; i < MAX_OPEN_SIGNUP_LISTS;i++) {
            if (OpenSignupLists[i].signup_list_handle == signup_list_handle) {
                break;
            }
        }
    }

    if ((i >= MAX_OPEN_SIGNUP_LISTS) && (stat == X_OK)) {
        stat = E_XSIGNUP_INVALID_LIST;
    }

    if (stat == X_OK) {
        *xindex = i;
    }
    return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_StartProcess ( _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
									  _in_ XSIGNUP_HANDLE signup_handle){
/*!<
  \Description: Startprocessing changes made to a signup.
                Should be called when an item is changed.
  \Parameters:
      \- signup_list_handle : IN      The handle for the signup list
      \- signup_handle: IN      Handle of the item changed
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
	XDEBUG_DEFINE_FUNC(XSIGNUP_StartProcess)
	XSTATUS stat=X_OK;

	XDEBUG_APIENTER_0(0u, "(-)");
	/*NOT IMPLEMENTED YET !!!! meanwhile just a stub*/

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FinishProcess ( _in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
                                        _in_ XSIGNUP_HANDLE			signup_handle,
										_in_ XBOOL					do_commit)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FinishProcess)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;
	XSTATUS cridres_stat=X_OK;
#ifdef XPUSH_CONFIG_MANREC
	XBOOL is_manrec=XFALSE;
#endif /*#ifdef XPUSH_CONFIG_MANREC*/

	XDEBUG_APIENTER_4(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XSIGNUP_HANDLE:[id:%d, row:%d], XBOOL:%d)",
							signup_list_handle, signup_handle.id, signup_handle.row, do_commit);

	if (stat==X_OK){
		lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
		XDEBUG_LOW_REPORT_1(0u, "after lock:0x%x\n",stat);

	if (stat==X_OK){
		stat=XSIGNUP_DB_SetHandle (signup_list_handle,signup_handle);
	}

	XDEBUG_LOW_REPORT_1(0u, "after set handle:0x%x\n",stat);

	if (stat==X_OK){
	    if (do_commit==XTRUE){

			if (stat==X_OK){
			    stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TEMP,XFALSE);
			}

				XDEBUG_LOW_REPORT_1(0u, "after set temp:0x%x\n",stat);
#ifdef XPUSH_CONFIG_MANREC
			/* check strategy-if manual, call man add */
			if (stat==X_OK){
				stat=MANREC_IsManrec (signup_list_handle,signup_handle,&is_manrec);
			}
			if ((stat==X_OK)&&(is_manrec==XTRUE)){
				stat=MANREC_Add (signup_list_handle,signup_handle);
			}
#endif


			if (stat==X_OK){
				stat=XPUSHCRDFSM_HandleEvent (signup_list_handle,signup_handle,E_XPUSHCRDFSM_EVENT_ADD,(XSTRING)"FinishProcess",&cridres_stat);
			}

			/*commit-clever refresh indexes*/
			if (stat==X_OK){
				stat=XSIGNUP_CommitItem (signup_list_handle,signup_handle);
			}
			if (stat==X_OK){
				stat=XSIGNUP_DebugEntry (signup_list_handle,signup_handle,XSIGNUP_ADD_DEBUG_ID);

			}
            if(stat ==  X_OK)
            {
                stat=XCLIENT_NotifyEvent(E_XPUSH_NOTIFY_ADDED,
								 signup_handle.id,
								 0,
								 XCLIENT_ILLEGAL_ID );
                if(stat != X_OK)
                {
                    XDEBUG_LOW_REPORT_1(0u, "Xclient Notification Failed status = %d\n",stat);
                }

            }
	    }/*do commit=XTRUE*/
	    else {
			stat=XSIGNUP_CommitDeleteItem (signup_list_handle,signup_handle);
	    }
	}
	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
#ifndef XPUSH_CONFIG_UCRIDS_EXPIRATION_ON   	/* [SY@NDS, 30/06/05] Added for SkyLA */
PUBFUNC XSTATUS XSIGNUP_CheckContentConflict (
									_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									_in_ XCATHANDLE cat_handle,
									_in_ XPROGHANDLE new_prog_handle,
			                        _in_ XPUSH_UCRID new_ucrid,
									_out_ XBOOL *is_conf)


/*!<
  \Description: check if there is a content conflict
  \Parameters:
  \cat_handle-catalog handle
  \new_prog_handle-new program to check if conflicting
  \is_conf-return true if there were higher programs which conflicted with this program
  \Returns:
\*---------------------------------------------------------------------------*/
{/*NA@NDS changed in order to support ESPN series 8/8/2005*/
    XDEBUG_DEFINE_FUNC(XSIGNUP_CheckContentConflict)
	XSTATUS  xstatus = X_OK;
    XPUSH_CONTENT_REF content_ref;

	XDEBUG_APIENTER_4(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XCATHANDLE:%d, XPROGHANDLE:%d, XPUSH_UCRID:%d)",
							signup_list_handle, cat_handle, new_prog_handle, new_ucrid);

	if (new_ucrid != XPUSH_NO_UCRID)
	{
		/* create the content ref structure from the given ucrid. */
		xstatus = XPUSHUTIL_MakeContentRefFromUCRID(new_ucrid,&content_ref);
		if (xstatus == X_OK)
		{
			xstatus =  XPUSHBOOKER_CheckContentConflictEx (signup_list_handle,cat_handle,new_prog_handle,&content_ref,is_conf);
		}
	}
	else
	{
		*is_conf=XFALSE;
		XDEBUG_LOW_REPORT_2(0u, "called with invalid ucrid!, new_prog_handle=0x%X, new_ucrid=%d\n",new_prog_handle,new_ucrid);
	}
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", xstatus);
	return xstatus;
}
#endif /*XPUSH_CONFIG_UCRIDS_EXPIRATION_ON*/
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_CheckContentConflictEx (
							_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
							_in_ XCATHANDLE          cat_handle,
							_in_ XPROGHANDLE         new_prog_handle,
							_in_ XPUSH_CONTENT_REF   *new_content_ref,
							_out_ XBOOL              *is_conf)
/*!<
 \Description: check if there is a content conflict
 \Parameters:
   \cat_handle-catalog handle
   \new_prog_handle-new program to check if conflicting
   \is_conf-return true if there were higher programs which conflicted with this program
 \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_CheckContentConflictEx)
	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_3(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XCATHANDLE:%d, XPROGHANDLE:%d, XPUSH_CONTENT_REF*:[-])",
							signup_list_handle, cat_handle, new_prog_handle);
	stat = XPUSHBOOKER_CheckContentConflictEx (signup_list_handle,
												cat_handle,
												new_prog_handle,
												new_content_ref,
												is_conf);

	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(XBOOL*:%d)", stat, *is_conf);
	return stat;
}
/*---------------------------------------------------------------------------*/
#ifndef XPUSH_CONFIG_UCRIDS_EXPIRATION_ON   	/* [SY@NDS, 30/06/05] Added for SkyLA */
PUBFUNC XSTATUS XSIGNUP_DelContentConflict (
									_in_ XCATHANDLE  cat_handle,
									_in_ XPROGHANDLE new_prog_handle,
			                        _in_ XPUSH_UCRID new_ucrid)

/*!<
  \Description: delete lower content
  \Parameters:
  \cat_handle-catalog handle
  \new_prog_handle-new program to check if conflicting
  \Returns:
\*---------------------------------------------------------------------------*/
{/*NA@NDS changed in order to support ESPN series 8/8/2005*/
    XDEBUG_DEFINE_FUNC(XSIGNUP_DelContentConflict)
	XSTATUS  xstatus = X_OK;
	XPUSH_CONTENT_REF content_ref;

	XDEBUG_APIENTER_3(0u, "(XCATHANDLE:%d, XPROGHANDLE:%d, XPUSH_UCRID:%d)", cat_handle, new_prog_handle, new_ucrid);
	if (new_ucrid != XPUSH_NO_UCRID)
	{
		/* create the content ref structure from the given ucrid. */
		xstatus = XPUSHUTIL_MakeContentRefFromUCRID(new_ucrid,&content_ref);
		if (xstatus == X_OK)
		{
			xstatus = XPUSHBOOKER_DelContentConflictEx (cat_handle,new_prog_handle,&content_ref);
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_2(0u, "called with invalid ucrid!, new_prog_handle=0x%X, new_ucrid=%d\n",new_prog_handle,new_ucrid);
	}
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", xstatus);
	return xstatus;
}
#endif /*XPUSH_CONFIG_UCRIDS_EXPIRATION_ON  */
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_DelContentConflictEx (	_in_ XCATHANDLE cat_handle,
											  _in_ XPROGHANDLE new_prog_handle,
											  _in_ XPUSH_CONTENT_REF *new_content_ref)
/*!<
  \Description: delete lower content
     \Parameters:
     \cat_handle-catalog handle
     \new_prog_handle-new program to check if conflicting
  \Returns:
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DelContentConflictEx)
	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_2(0u, "(XCATHANDLE:%d, XPROGHANDLE:%d, XPUSH_CONTENT_REF*:[-])", cat_handle, new_prog_handle);
	stat = XPUSHBOOKER_DelContentConflictEx(cat_handle,
										    new_prog_handle,
											new_content_ref);

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FilterSortType(
            _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
            _in_ XSIGNUP_FILTER_FUNC_TYPE filter_type,
            _in_ XSIGNUP_SORT_FUNC_TYPE   sort_type)
/*!<
  \Description: Filter the items in the PSC to create a smaller
                signup list handle and sort the contents of it.

          NOTE: This function modifies the context of the signup list handle.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- filter_type: IN   How to filter the signup list items
      \- sort_type  : IN   How to sort the signup list items
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FilterSortType)
    XSTATUS stat=X_OK;
    XSTATUS lock_stat=X_ERROR;
	XSIGNUP_LIST_FILTER_FUNC filter=XNULL;
	XSIGNUP_LIST_SORT_FUNC sort=XNULL;
	XSIGNUP_OBJ* this;						/*this object*/

	XDEBUG_APIENTER_3(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XSIGNUP_FILTER_FUNC_TYPE:%d, XSIGNUP_SORT_FUNC_TYPE:%d)",
							signup_list_handle, filter_type, sort_type);

	this=XSIGNUP_GetThis ();
	stat=XSIGNUP_GetFatalError ();

    if (stat==X_OK){
		lock_stat=XSIGNUP_ReadLock (signup_list_handle);
    }
    if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
    }
   	if (stat==X_OK){
	    stat=this->table.get_filter_func (filter_type,&filter);
	}
	if (stat==X_OK){
		stat=this->table.get_sort_func (sort_type,&sort);
	}
	if (stat==X_OK){
	    stat=XSIGNUP_DB_Filter_Sort (signup_list_handle,filter,sort);
	}

    if (lock_stat==X_OK){
		lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
    }
    if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
    }

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
    return stat;
}


/*Added for Yes phase 3 6/5/2006 10:53:56 PM*/
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FilterSortDynamic(
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
	_in_ void* prop,
	_in_ void* sort)
/*!<
 \Description: Filter the signups dynamiclly according to a property and sort.
 \Parameters:
   \- signup_list_handle : IN   The handle for the signup list
   \- prop- IN   the property filtering - should be XSIGNUP_DYNAMIC_FILTER structure
   \- sort- IN   the sort function - should be XSIGNUP_DYNAMIC_SORT structure
 \Returns:
    XSTATUS_OK             upon successful completion
	other XSTATUS value if error occured
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FilterSortDynamic)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;
	XSIGNUP_LIST_FILTER_FUNC filter_cb=XNULL;
	XSIGNUP_LIST_SORT_FUNC sort_cb=XNULL;
	XSIGNUP_OBJ* this;							/*this object*/
	/*Get the data*/
	XSIGNUP_DYNAMIC_FILTER *dynamic_filter=(XSIGNUP_DYNAMIC_FILTER*)prop;
	XSIGNUP_DYNAMIC_SORT *dynamic_sort=(XSIGNUP_DYNAMIC_SORT*)sort;

	XDEBUG_APIENTER_1(0u, "(XSIGNUP_LIST_HANDLE:0x%x, void*:-, void*:-)", signup_list_handle);
	this=XSIGNUP_GetThis ();/*get our signup object*/

	if (stat==X_OK){
		lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=this->table.get_filter_func(XSIGNUP_FILTER_DYNAMIC,&filter_cb);
	}
	if (stat==X_OK){
		stat=this->table.get_sort_func(dynamic_sort->sort_type,&sort_cb);
	}
	/*Save the settings*/
	if (stat==X_OK){
		this->dynamic_filter_settings.prop_num=dynamic_filter->prop_num;
		this->dynamic_filter_settings.action=dynamic_filter->action;
		memcpy(this->dynamic_filter_settings.value,dynamic_filter->value,sizeof(this->dynamic_filter_settings.value));
	}

	if (stat==X_OK){
		stat=XSIGNUP_DB_Filter_Sort (signup_list_handle,filter_cb,sort_cb);
	}

	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}
/*End adding*/
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_IsDel (XSIGNUP_LIST_HANDLE signup_list_handle, XSIGNUP_HANDLE signup_handle,XBOOL *pIsDel){

	XSTATUS stat=X_OK;
	*pIsDel=XFALSE;

	if (stat==X_OK){
		stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_DELETED,pIsDel);
	}
	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Add (_in_  XSIGNUP_LIST_HANDLE	signup_list_handle,
                             _in_  XPUSH_CRID			*crid2,
							 _out_ XSIGNUP_HANDLE		*pSignup_handle
)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_Add)
	XSTATUS stat=X_OK;									 /* function status*/
	XSTATUS lock_stat=X_ERROR;							 /* locking status*/
	XSIGNUP_OBJ* this;									 /* this object*/
	/*XCHAR cridstr [CRID_STR_SIZE];*/					 /* debug crid*/
	XTIME   booking_date = {0,0};						 /* booking date*/
	XTIME   expiry_date  = {0,0};						 /* expiry date*/
	XULONG  hashed_crid;								 /* hashed crid number*/
	XPUSH_CRID crid;									 /* the crid*/
#ifdef XPUSH_CONFIG_DEBUG_ON
	int		len;										 /* length of crid for debug*/
	XUCHAR      partial_crid[XPUSH_PARTIAL_CRID_LENGTH]; /* partial crid for debug   */
#endif /*XPUSH_CONFIG_DEBUG_ON*/
#ifdef XPUSH_CONFIG_MANREC
	XBOOL is_manrec=XFALSE;
#endif
#ifdef XTVSER_FEATURE_EMD_SUPPORT
	XULONG dp_signupId=0;
	/*Get the program id from ppvr db*/
	/*Add the entry to ppvr db*/
	XULONG noOfEntriesAdded = 1;
	DBP_DB_TYPE db_type = PVRDB_DB_TYPE_SIGNUP;
#endif
	XBOOL is_del=XFALSE;

	XDEBUG_APIENTER_1(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XPUSH_CRID*:-)", signup_list_handle);
	TRACEMSG("");
#ifndef XTVSER_CONFIG_XPUSH_ON
	return (W_XSIGNUP_NOT_READY_YET);
#endif
	stat=XSIGNUP_GetFatalError ();
	this=XSIGNUP_GetThis ();

#ifdef XPUSH_CONFIG_DEBUG_ON
	partial_crid[0] = '\0'; /* For debug purposes */
#endif /*XPUSH_CONFIG_DEBUG_ON*/

	if (stat==X_OK){
		if (signup_list_handle == XSIGNUP_LIST_ILLEGAL){
			stat=E_XSIGNUP_INVALID_LIST;
		}
	}
	if (stat==X_OK){
		lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}

	if (stat==X_OK){
		stat=XPUSHUTIL_CridToUpperCase (crid2,&crid);
	}
#ifdef XPUSH_CONFIG_DEBUG_ON
	if (stat==X_OK){
		len=(int)strlen ((const char*)crid.buf);
		XPUSHUTIL_CutCrid(&crid,partial_crid);
		XDEBUG_LOW_REPORT_2(0u, "partial_crid: [%s],crid length: [%d]\n",partial_crid,len);
	}
#endif /*XPUSH_CONFIG_DEBUG_ON*/

	/*find if signup already exist - need to check here if exist with delete flag on, so use find internal*/
	if (stat==X_OK){
		stat=XSIGNUP_FindInternal (this->internal_signup_handle,&crid,pSignup_handle);
	}
	/*if found , check if deleted.
	if not, return an error*/
	if (stat==X_OK){
		stat=XSIGNUP_IsDel (this->internal_signup_handle,*pSignup_handle,&is_del);

		if ((stat==X_OK)&&(is_del==XTRUE)) {
			stat=XSIGNUP_SetPropBoolInternal (this->internal_signup_handle,*pSignup_handle,E_XSIGNUP_PACK_PROP_DELETED,XFALSE);
			XDEBUG_LOW_REPORT_2(0u, "[%d,%d] was deleted-to be reverted\n",pSignup_handle->id, pSignup_handle->row);
		}
		else {
			if (stat==X_OK){
				stat=W_XSIGNUP_SIGNUP_EXIST;
			}
			XDEBUG_LOW_REPORT_2(0u, "[%d,%d] was found-error\n",pSignup_handle->id,pSignup_handle->row);
		}/*else*/
	}
	/*if new entry-create it and set status to none*/
	else if (stat==W_XSIGNUP_NO_ITEM){
		/*Add the entry to sqlite DB here	*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
	/*Get the signup id from the ppvr database*/
        stat =  DBP_GetSignupProgramID(&dp_signupId);

	if (stat == X_OK){


		stat=DBP_AddProgram(db_type,noOfEntriesAdded,&dp_signupId);
	}




#endif
		stat=XSIGNUP_DB_ItemNew (signup_list_handle);

#ifdef XTVSER_FEATURE_EMD_SUPPORT
		stat = XSIGNUP_DB_SetNum ( signup_list_handle, E_XSIGNUP_PROP_ID, dp_signupId );
#endif
		if (stat==X_OK){
			stat=XSIGNUP_DB_GetHandle (signup_list_handle,pSignup_handle);
		}
		if (stat==X_OK){
			stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,*pSignup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,E_XPUSHCRDFSM_STATE_NONE);
		}
	}
	if (stat == X_OK)
	{
		stat = XSIGNUP_DB_SetHandle(signup_list_handle,*pSignup_handle);
	}

	/*set crid*/
	if (stat==X_OK){
		crid.buf[XPUSH_CRID_BUF_SIZE-1] = '\0';
		/* MF@NDS addeed a note: since we copy a smaller string (crid from HE) to a longer string (crid in DB),
		 * we don't need to copy the crid buffer into a seperate string */
		stat=XSIGNUP_DB_SetString (signup_list_handle,E_XSIGNUP_PROP_CRID,(XSTRING)crid.buf);
	}
	if (stat==X_OK){
	    stat=XSIGNUP_HashCrid (&crid,&hashed_crid);
	}
	/*set booking time-we shouldn't allow changing it after adding , so need to call db directlly*/
	if (stat==X_OK){
		stat=TDATE_GetCurrent (&booking_date);
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_SetNum (signup_list_handle,E_XSIGNUP_PROP_BOOKING_TIME,booking_date.time);
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_SetNum (signup_list_handle,E_XSIGNUP_PROP_EPISODE_START_TIME,booking_date.time);
	}
	/*set as temp*/
	if (stat==X_OK){
	    stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,*pSignup_handle,E_XSIGNUP_PACK_PROP_TEMP,XTRUE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,*pSignup_handle,E_XSIGNUP_PACK_PROP_HASHED_CRID,hashed_crid);
	}
	/*set default expiration time*/
	if (stat==X_OK){
		expiry_date.milli=0;
		expiry_date.time  = XPUSH_CRID_EXPIRE_DATE_NEVER;
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,*pSignup_handle,E_XSIGNUP_PROP_EXPIRE_TIME,expiry_date.time);
	}
	/* since we must initilize properties , here we must call def props and then call the project function*/
	if (stat==X_OK){
		stat=this->table.def_props_func (signup_list_handle,*pSignup_handle);
	}

#ifdef XPUSH_CONFIG_MANREC
	is_manrec=XFALSE;
	if (stat==X_OK){
		if (strncmp ((char*)crid.buf,"CRID:///MANUAL/",15)==0){
			is_manrec=XTRUE;
		}
	}
	/*set signup as man rec*/
	if ((stat==X_OK)&&(is_manrec==XTRUE)){
		stat=MANREC_SetManrec (signup_list_handle,*pSignup_handle);
	}
	/*manrec shouldn't be supported in previous versions so we set old expiry date to 1970*/
	if ((stat==X_OK)&&(is_manrec==XTRUE)){
		expiry_date.milli=0;
		expiry_date.time  = 1;//an old expiration to make this signup deleted win rollback
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,*pSignup_handle,E_XSIGNUP_PACK_PROP_EXPIRE_TIME_OLD,expiry_date.time);
	}
	/*set selected days recurrence property for manrec to default value*/
	if ((stat==X_OK)&&(is_manrec==XTRUE)){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,*pSignup_handle,E_XSIGNUP_PROP_MANREC_REOCCUR_SELECT_DAYS, 0);
	}
#endif

#ifdef XPUSH_CONFIG_DEBUG_ON
	XDEBUG_LOW_REPORT_4(0u, "Ended... partial_crid: <%s>,[%d,%d],stat:0x%x\n",
					 partial_crid,pSignup_handle->id,pSignup_handle->row,stat);

#endif /*XPUSH_CONFIG_DEBUG_ON*/

	if (stat==X_OK){
	    stat=XSIGNUP_DebugEntry (signup_list_handle,*pSignup_handle,XSIGNUP_ADD_DEBUG_ID);
	}

	/*commit-should we? transaction hasn't ended here ,
	but we need to have real status*/
	if (stat==X_OK){
		stat=XSIGNUP_CommitItem (signup_list_handle,*pSignup_handle);
	}

	XDEBUG_LOW_REPORT_3(0u, "[%d,%d] was added status:0x%x\n",
		pSignup_handle->id,pSignup_handle->row,stat);
	/*add signup*/
	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
	MIL_LOG_1(stat,XPUSH_ADD_CRID__CRID_s,crid.buf);
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/

#ifdef XTVSER_CONFIG_PROJECT_DBS
	/*
	* CR229 - Need to check the booking type for recorded event. The booking type of recorded events will be modified (to Series)while cancel the
	* signup & retain the episode. So need to revert back to series + recurring.
	*/
		stat = XSIGNUP_ChangeBookingType ( *pSignup_handle);
#endif

	XDEBUG_APIEXIT_3(0u, "(XSTATUS:%d) _out_:(XSIGNUP_HANDLE*:[id:%d, row:%d])", stat, pSignup_handle->id, pSignup_handle->row);
	return stat;
}

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
#if defined(XTVSER_FEATURE_EMD_SUPPORT) && defined(XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT)
PUBFUNC XSTATUS XSIGNUP_PostMsgForTranscodeSignup(_in_ XULONG *src_signup_id,
                                                  _in_ XULONG *trans_signup_id,
                                                  _in_ E_XSIGNUP_MSG_TYPE msg_type)
/*!<
  \Description: Posts internal msg to
                a) transcode the existing planner entries which matches the given source signup (or)
                b) to delete the transcodes matching the transcode_signup.

                In case of add transcode, this function will internally post the msg
                "E_XSIGNUP_MSG_TYPE_ADD_TRANSCODE" to xsignup which will inturn call
                XSIGNUP_HandleTempAddTranscodeEx. XSIGNUP_HandleTempAddTranscodeEx will
                take care of adding the planner entries matching the source signup for transcoding.

                In case of delete transcode, this function will internally post the msg
                "E_XSIGNUP_MSG_TYPE_DELETE_TRANSCODE" to xsignup which will inturn call
                XSIGNUP_HandleTempDelTranscodeEx. XSIGNUP_HandleTempDelTranscodeEx will
                take care of deleting the transcode entries corresponding to the trans-signup.

  \Parameters:
      \- src_signup_id        : IN Source signup ID
      \- trans_signup_id      : IN Transcode signup ID
      \- msg_type             : IN Msg type denoting whether to do
                                E_XSIGNUP_MSG_TYPE_ADD_TRANSCODE or
                                E_XSIGNUP_MSG_TYPE_DELETE_TRANSCODE

  \Returns:
      X_OK                        upon successful msg posting
      XSTATUS_ERROR               when error occurs

 \*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC(XSIGNUP_PostMsgForTranscodeSignup)

    XSTATUS stat=XSTATUS_ERROR;
    XMSG msg;
    XDEBUG_APIENTER_0(0u, "(XSIGNUP_PostMsgForTranscodeSignup:-)");

    XDEBUG_LOW_REPORT_3(0u, "src_signup_id = %lu, trans_signup_id = %lu, msg_type = %d \n",*src_signup_id,*trans_signup_id,msg_type);

    memset(&msg,0,sizeof(msg));
    msg.XCLASS=XSIGNUP_NOTIFY_CLASS;
    msg.XTYPE=msg_type;
    msg.info.l[0]=*src_signup_id;
    msg.info.l[1]=*trans_signup_id;

    stat=XPUSHSEQ_Notify (&msg);

    return stat;
}
/*===========================================================================*/
PRVFUNC XSTATUS TRANSSIGNUP_DBCleanup(_in_ XSIGNUP_LIST_HANDLE signup_list_handle, _in_ XSIGNUP_HANDLE signup_handle)
/*!<
  \Description: Deletes the transcode-signup entry in EVO-DB when it is
                marked for deletion and when there are no transcodes
                associated with that transcode-signup

  \Parameters:
        In:
            signup_list_handle :    Handle of signup list to find.
            signup_handle      :    Source signup handle
  \Returns:
      X_OK                        upon successful cleanup
      XSTATUS_ERROR               when error occurs
\*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC(TRANSSIGNUP_DBCleanup)

    XSTATUS stat=X_OK;
    XULONG trans_signup_count = 0;
    XULONG transcode_count = 0;
    XSIGNUP_ID trans_signup_id = XSIGNUP_ILLEGAL_ID;
    XULONG signupId= signup_handle.id;
    int i = 0;
    XBOOL is_transcode = XFALSE;
    XULONG trans_signup_flags = 0;

    XDEBUG_APIENTER_2(0u, "(XSIGNUP_LIST_HANDLE:0x%x),(XSIGNUP_HANDLE:0x%x)",signup_list_handle,signup_handle);

    XDEBUG_LOW_REPORT_1(0u, "src_signup_id = %lu\n",signupId);

    stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_TRANSCODE,&is_transcode);
    if ((stat==X_OK) && (is_transcode==XTRUE))
    {
        if(stat == X_OK)
        {
            stat = TRANSSIGNUP_GetTranscodeSignupCountForSourceSignup(signupId,&trans_signup_count);
            XDEBUG_LOW_REPORT_2(0u, "TRANSSIGNUP_GetTranscodeSignupCountForSourceSignup returned stat:%d, trans_signup_count:%lu\n",stat,trans_signup_count);
        }
        if(stat == X_OK)
        {
            for(i=trans_signup_count-1;i >= 0;i--)
            {
                XDEBUG_LOW_REPORT_1(0u, "i = %d\n",i);
                stat = TRANSSIGNUP_GetTranscodeSignupFromSourceSignup(signupId,i,&trans_signup_id);
                XDEBUG_LOW_REPORT_2(0u, "trans_signup_id = %lu stat = %d\n",trans_signup_id,stat);
                if((stat == X_OK) && (trans_signup_id != XSIGNUP_ILLEGAL_ID))
                {
                    stat = TRANSSIGNUP_GetPropNumInternal(trans_signup_id,
                        EMD_TRANS_SIGNUP_PROP_FLAGS, &trans_signup_flags);
                    if((stat == X_OK) && (trans_signup_flags & (DBP_SERIES_TRANSCODE_FLAGS_TEMP_DEL|DBP_SERIES_TRANSCODE_FLAGS_PRO_DELETE)))
                    {
                        stat = XSIGNUP_CountTranscodePrograms(&trans_signup_id,&transcode_count);
                        XDEBUG_LOW_REPORT_2(0u, "XSIGNUP_CountTranscodePrograms returned stat:%d, transcode_count:%lu\n",stat,transcode_count);
                        if((stat == X_OK) && (transcode_count == 0))
                        {
                            stat = DBP_DeleteProgram(PVRDB_DB_TYPE_TRANS_SIGNUP,1, &trans_signup_id);
                            XDEBUG_LOW_REPORT_1(0u, "DBP_DeleteProgram returned stat = %d\n",stat);
                        }
                    }
                }
            }
            if(stat == X_OK)
            {
                stat = XSIGNUP_CheckAndResetIsTranscodeFlag(signup_list_handle,&signupId);
            }
        }
    }

    XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
    return stat;
}
/*===========================================================================*/
PRVFUNC XSTATUS XSIGNUP_UnlinkTranscodePrograms(_in_ XCATHANDLE cat_handle,
                                                _in_ XPROGHANDLE prog_handle,
                                                _in_ XCATHANDLE trans_cat_handle)
/*!<
  \Description: This function unlinks all the transcode entries corresponding
                to the planner entry corresponding to the prog_handle passed.
  \Parameters:
        In:
            cat_handle          :   The handle for the catalog
            prog_handle         :   The handle for the item to be deleted
            trans_cat_handle    :   transcode catalog handle
  \Returns:
      X_OK                        upon successful unlinking
      XSTATUS_ERROR               when error occurs
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_UnlinkTranscodePrograms)

    XSTATUS stat=X_OK;
    XDATA data = {0};
    XPROGRAM_ID trans_progIDs[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
    XPROGHANDLE trans_prog_handle = XPROGHANDLE_ILLEGAL;
    XUSHORT j = 0;

    /* Check if the prog_handle is planner entry's prog_handle and proceed */
    if(!((prog_handle>>12) & 0xF))
    {
        data.data = (XUCHAR*)trans_progIDs;
        data.length = XCATALOG_MAX_TRANS_PROFILE_IDS * sizeof(XPROGRAM_ID);
        stat=XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_PROG_IDS,&data);
        for(j=0; (stat == X_OK) && (j<XCATALOG_MAX_TRANS_PROFILE_IDS) ;j++)
        {
            if(trans_progIDs[j] == XPROGRAM_ID_ILLEGAL)
                continue;

            XDEBUG_LOW_REPORT_2(0u, "j = %d, trans_progID = 0x%lx\n",j,trans_progIDs[j]);

            /* Updating the unlink property only in X-DB. EVO_SQLITE DB will be updated later in single shot using DP_GroupUpdateInDb() */
            stat = XCATALOG_FindById(trans_cat_handle,&trans_prog_handle,trans_progIDs[j]);
            if(stat == X_OK)
            {
                CATALOG_SetSignUpDelInProgress(XTRUE);
                stat = XCATALOG_SetPropBool(trans_cat_handle,trans_prog_handle,
                        E_XCATALOG_PROP_TRANSCODE_IS_LINKED_TO_SERIES, XFALSE);
                CATALOG_SetSignUpDelInProgress(XFALSE);
            }
        }
    }
    XDEBUG_LOW_REPORT_1(0u, "stat = %d\n",stat);
    return stat;
}
/*===========================================================================*/
PRVFUNC XSTATUS XSIGNUP_CountTranscodePrograms(_in_ XULONG *trans_signup_id, _out_ XULONG *pNum)
/*!<
  \Description: Returns the number of transcode programs associated with
                the transcode signup
  \Parameters:
        In:
            trans_signup_id :   Transcode signup ID
        Out:
            pNum            :   Number of transcode programs associated with
                                the transcode signup
  \Returns:
      X_OK                        upon successful counting
      XSTATUS_ERROR               when error occurs
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_CountTranscodePrograms)

    XSTATUS stat=X_OK;
    XSTATUS cat_lock_stat=X_ERROR;
    XSIGNUP_OBJ* this;                                   /* this object*/
    XLONG i=0;
    XULONG num=0;
    XSIGNUP_ID ctlg_trans_signup_id = XSIGNUP_ILLEGAL_ID;
    XCATHANDLE  trans_cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE trans_prog_handle = XPROGHANDLE_ILLEGAL;

    XDEBUG_APIENTER_1(0u, "(trans_signup_id:%lu)",*trans_signup_id);

    stat=XSIGNUP_GetFatalError ();
    this=XSIGNUP_GetThis ();
    trans_cat_handle = this->transcode_cat_handle;
    *pNum = 0;

    if (stat==X_OK){
        cat_lock_stat=XCATALOG_Lock (trans_cat_handle);
    }
    if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
        stat=cat_lock_stat;
    }

    if(stat == X_OK)
    {
        stat=XCATALOG_GetNumItems (trans_cat_handle,&num);
        XDEBUG_LOW_REPORT_2(0u, "num = %lu, stat = %d\n",num,stat);
        i = (int)(num - 1);
    }

    while ( (stat == X_OK) && (i >= 0) )
    {
        stat = XCATALOG_GetItem (trans_cat_handle,&trans_prog_handle,i);
        if(stat == X_OK)
        {
            stat = XCATALOG_GetPropNumber(trans_cat_handle,trans_prog_handle,\
                    E_XCATALOG_PROP_TRANSCODE_SIGNUP_ID,&ctlg_trans_signup_id);
        }

        XDEBUG_LOW_REPORT_2(0u, "ctlg_trans_signup_id = %lu, stat = %d\n",ctlg_trans_signup_id,stat);
        if(ctlg_trans_signup_id == *trans_signup_id)
        {
            *pNum=(*pNum)+1;
        }
        --i;
    } /*end of loop*/

    XDEBUG_LOW_REPORT_2(0u, "count = %lu, stat = %d\n",*pNum,stat);

    if (cat_lock_stat==X_OK){
        cat_lock_stat=XCATALOG_Unlock(trans_cat_handle);
    }

    if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
        stat=cat_lock_stat;
    }
    XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
    return stat;
}

/*===========================================================================*/

PRVFUNC XSTATUS XSIGNUP_HandleTempTranscodeProcessEx(void)
/*!<
  \Description: Timer process to handle addition of new transcode items/
                deletion of existing transcode items belonging to series-transcode

  \Parameters:

  \Returns:
     X_OK                        on successful execution
     XSTATUS_ERROR               when error occurs
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_HandleTempTranscodeProcessEx)
    XSTATUS stat=X_OK;
    XSTATUS lock_stat=X_ERROR;
    XSIGNUP_OBJ* this;                      /* this object*/
    XSIGNUP_HANDLE new_handle;              /*for iteration*/
    XSIGNUP_HANDLE old_handle;              /*for iteration*/
    XULONG trans_signup_flags = 0;
    XBOOL is_transcode = XFALSE;
    XUSHORT i=0;
    XBOOL is_del = XFALSE;
    XSIGNUP_LIST_HANDLE internal_signup_handle = XSIGNUP_LIST_ILLEGAL;
    XULONG trans_signup_count = 0;
    XSIGNUP_ID trans_signup_id = XSIGNUP_ILLEGAL_ID;

    XDEBUG_APIENTER_0(0u, "(XSIGNUP_HandleTempTranscodeProcessEx:-)");

    stat=XSIGNUP_GetFatalError ();
    this=XSIGNUP_GetThis ();
    internal_signup_handle = this->internal_signup_handle;

    if (stat==X_OK){
        lock_stat=XSIGNUP_WriteLock (internal_signup_handle);
    }
    if ((lock_stat!=X_OK)&&(stat==X_OK)){
        stat=lock_stat;
    }

    if (stat==X_OK){
        stat=XSIGNUP_FindFirst(internal_signup_handle,&new_handle);
    }

    while(stat==X_OK)
    {
        stat = XSIGNUP_IsDel (internal_signup_handle,new_handle,&is_del);
        if((stat==X_OK) && (is_del==XFALSE))
        {
            stat=XSIGNUP_GetPropBoolInternal (internal_signup_handle,new_handle,E_XSIGNUP_PROP_IS_TRANSCODE,&is_transcode);
            XDEBUG_LOW_REPORT_2(0u, "stat:%d, is_transcode:%d\n",stat,is_transcode);
            if((stat==X_OK) && (is_transcode==XTRUE))
            {
                if(stat == X_OK)
                {
                    stat = TRANSSIGNUP_GetTranscodeSignupCountForSourceSignup(new_handle.id,&trans_signup_count);
                    XDEBUG_LOW_REPORT_2(0u, "TRANSSIGNUP_GetTranscodeSignupCountForSourceSignup returned stat:%d, trans_signup_count:%lu\n",stat,trans_signup_count);
                }
                if(stat == X_OK)
                {
                    for(i=0;(stat == X_OK) && (i<trans_signup_count);i++)
                    {
                        XDEBUG_LOW_REPORT_1(0u, "i = %d\n",i);
                        stat = TRANSSIGNUP_GetTranscodeSignupFromSourceSignup(new_handle.id,i,&trans_signup_id);
                        XDEBUG_LOW_REPORT_2(0u, "trans_signup_id = %lu stat = %d\n",trans_signup_id,stat);
                        if((stat == X_OK) && (trans_signup_id != XSIGNUP_ILLEGAL_ID))
                        {
                            stat = TRANSSIGNUP_GetPropNumInternal(trans_signup_id,
                                EMD_TRANS_SIGNUP_PROP_FLAGS, (XULONG *)(&trans_signup_flags));
                        }
                        if((stat==X_OK) && (trans_signup_flags & DBP_SERIES_TRANSCODE_FLAGS_TEMP_ADD))
                        {
                            if (stat == X_OK)
                            {
                                stat = XSIGNUP_HandleTempAddTranscodeEx(&(new_handle.id),&trans_signup_id);
                            }
                        }
                        if((stat==X_OK) && (trans_signup_flags & DBP_SERIES_TRANSCODE_FLAGS_TEMP_DEL))
                        {
                            if (stat == X_OK)
                            {
                                stat = XSIGNUP_HandleTempDelTranscodeEx(&(new_handle.id), &trans_signup_id);
                            }
                        }
                    }
                }
            }
        }
        if (stat==X_OK)
        {
            old_handle = new_handle;
            stat = XSIGNUP_FindNext(internal_signup_handle,old_handle,&new_handle);
        }
    }

    if(stat == W_XSIGNUP_NO_ITEM)
    {
        stat = X_OK;
    }

    if (lock_stat==X_OK){
        lock_stat=XSIGNUP_WriteUnlock (internal_signup_handle);
    }
    if ((lock_stat!=X_OK)&&(stat==X_OK)){
        stat=lock_stat;
    }
    XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS XSIGNUP_HandleTempAddTranscodeEx(_in_ XULONG *src_signup_id, _in_ XULONG *trans_signup_id)
/*!<
  \Description: Enables transcoding of planner entries which matches
                the source signup id by adding a new entry to EVO-Transcode DB and
                catalog transcode DB.

  \Parameters:
      \- src_signup_id        : IN Source signup ID
      \- trans_signup_id      : IN Transcode signup ID

  \Returns:
      X_OK                        on successful execution
      XSTATUS_ERROR               when error occurs
 \*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC(XSIGNUP_HandleTempAddTranscodeEx)

    XCATALOG_TRANSCODE_EVENT_PROPERTIES trans_event_prop  = {0};
    XCATALOG_TRANSCODE_SERIES_PROPERTIES trans_series_prop  = {0};
    XDATA data = {0};
    XSIGNUP_HANDLE temp_handle = {0};
    XPROGRAM_ID trans_progIDs[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
    /* Check NOTE_FOR_LINKING below */
#if 0
    XUCHAR ctlg_audioLang[MAX_LANG_NAME_LENGTH] = {0};
    XUCHAR ctlg_subtitleLang[MAX_LANG_NAME_LENGTH] = {0};
    XULONG ctlg_profileID = 0;
#endif
    XLONG i = 0;
    XULONG num = 0;
    XSIGNUP_ID ctlg_trans_signup_id = XSIGNUP_ILLEGAL_ID;
    XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGHANDLE trans_prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGHANDLE transode_prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGRAM_ID progId = XPROGRAM_ID_ILLEGAL;
    XPROGRAM_ID transcodeProgId = XPROGRAM_ID_ILLEGAL;
    XULONG trans_signup_flags = 0;
    XSIGNUP_OBJ* this; /* this object*/
    XSTATUS     cat_lock_stat = X_ERROR;
    XSTATUS stat = X_OK;
    XSTATUS signup_lock_stat=X_ERROR;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    int str_operation_ret_status  = 0;
#endif
    XUSHORT j = 0;
    XUSHORT num_of_items =0;

    XDEBUG_APIENTER_2(0u, "(src_signup_id:%lu)(trans_signup_id:%lu)",*src_signup_id,*trans_signup_id);

    this=XSIGNUP_GetThis ();
    cat_handle = this->pvr_xpush_client_handle;

    if (stat==X_OK){
        signup_lock_stat=XSIGNUP_WriteLock (this->internal_signup_handle);
    }

    if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
        stat=signup_lock_stat;
    }

    if (stat==X_OK)
    {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
    }
    if ((cat_lock_stat !=X_OK)&&(stat==X_OK))
    {
        stat=cat_lock_stat;
    }

    /* Get the transcode signup properties */
    if (stat==X_OK)
    {
        trans_series_prop.source_signup_id = *src_signup_id;
        stat = TRANSSIGNUP_GetTranscodePropInternal(*trans_signup_id,&(trans_series_prop.transcode_props));
    }
    XDEBUG_LOW_REPORT_6(0u, "source_signup_id:%lu, transcode_profile_id:%lu, audio:%s, subtitle:%s, trans_signup_id:%lu, series_id:%lu",\
        trans_series_prop.source_signup_id,\
        trans_series_prop.transcode_props.transcode_profile_id,\
        trans_series_prop.transcode_props.audio,\
        trans_series_prop.transcode_props.subtitle,\
        trans_series_prop.transcode_props.trans_signup_id,\
        trans_series_prop.transcode_props.series_id);

    /* Get the total number of catalog entries */
    if(stat == X_OK)
    {
        stat=XCATALOG_GetNumItems (cat_handle,&num);
        XDEBUG_LOW_REPORT_2(0u, "num:%d,0x%x\n",num,stat);
    }

    /* Loop through the catalog and check if transcode is already booked for requested profile. If not, do new booking*/
    while ( (stat == X_OK) && (i < num))
    {
        stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);

        /*check signup ref*/
        if (stat==X_OK){
            stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&temp_handle);
        }

        if ((stat==X_OK)&&(temp_handle.id == trans_series_prop.source_signup_id))
        {
            data.data = (XUCHAR*)trans_progIDs;
            data.length = XCATALOG_MAX_TRANS_PROFILE_IDS * sizeof(XPROGRAM_ID);
            stat=XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_PROG_IDS,&data);

            if(stat == X_OK)
                stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,(XULONG*)&progId);

            for(j=0; (stat == X_OK) && (j<XCATALOG_MAX_TRANS_PROFILE_IDS) ;j++)
            {
                if(trans_progIDs[j] == XPROGRAM_ID_ILLEGAL)
                    continue;

                stat = XCATALOG_FindById(this->transcode_cat_handle,&trans_prog_handle,trans_progIDs[j]);

                if(stat == X_OK)
                    stat = XCATALOG_GetPropNumber(this->transcode_cat_handle,trans_prog_handle,\
                            E_XCATALOG_PROP_TRANSCODE_SIGNUP_ID, &ctlg_trans_signup_id);

                XDEBUG_LOW_REPORT_3(0u, "trans_progIDs:%lu,ctlg_trans_signup_id:%lu,stat:%d\n",\
                            trans_progIDs[j],ctlg_trans_signup_id,stat);

                if((stat == X_OK) && (ctlg_trans_signup_id == trans_series_prop.transcode_props.trans_signup_id))
                {
                    XDEBUG_LOW_REPORT_3(0u, "trans_signup_id:%lu, ctlg_trans_signup_id:%lu, stat:%d \n",\
                                trans_series_prop.transcode_props.trans_signup_id,
                                ctlg_trans_signup_id,stat);

                    if(stat == X_OK)
                    {
                        stat = XCATALOG_SetPropBool(this->transcode_cat_handle,trans_prog_handle,\
                                E_XCATALOG_PROP_TRANSCODE_IS_LINKED_TO_SERIES, XTRUE);
                    }
                    break;
                }
                /*
                 * NOTE_FOR_LINKING:
                 * When transcode starts, and if the requested audio/subtitle is not available, it will pick
                 * default audio/subtitle language. The audio/subtitle fields of transcode DB will also be
                 * updated with the encoded audio/subtitle language.
                 *
                 * Planner DB maintains the details of transcode BOOKINGS (the requested profile,audio,subtitle combination).
                 * So in order to check duplicate transcode booking, we can use the info available in planner DB
                 * since audio/subtitle info in transcode DB may change if the requested audio/subtitle language
                 * is not available.
                 *
                 * Currently we are linking the transcode items only when trans-signup ID matches.
                 *
                 * We are not linking the items that are manually booked for transcode by the user. This is because
                 * if we link it to transcode series and if we do delete transcode series, the manually booked one also
                 * will be deleted. Assuming we are having more priority to manually booked transcode, we are not linking it.
                 *
                 * The below commented code checks for duplicate with respect to the info available in transcode DB.
                 * So changes have to be done to check for duplicate wrt the info available in planner DB
                 * if linking has to be done based on profile, audio and subtitle combination.
                 */
#if 0
                else if (stat == X_OK)
                {
                    if(stat == X_OK)
                        stat = XCATALOG_GetPropNumber(this->transcode_cat_handle,trans_prog_handle,\
                                E_XCATALOG_PROP_TRANSCODE_PROFILE_ID,&ctlg_profileID);

                    if(stat == X_OK)
                    {
                        if(trans_series_prop.transcode_props.transcode_profile_id == ctlg_profileID)
                        {
                            stat = XCATALOG_GetPropString(this->transcode_cat_handle,trans_prog_handle,\
                                    E_XCATALOG_PROP_TRANSCODE_AUDIO_LANGUAGE,ctlg_audioLang);

                            if(stat == X_OK)
                            {
                                stat = XCATALOG_GetPropString(this->transcode_cat_handle,trans_prog_handle,\
                                        E_XCATALOG_PROP_TRANSCODE_SUBTITLE_LANGUAGE,ctlg_subtitleLang);
                            }

                            XDEBUG_LOW_REPORT_5(0u, "trans_progIDs:%lu,ctlg_profileID:%lu,ctlg_audioLang:%s, ctlg_subtitleLang:%s, stat:%d\n",\
                                trans_progIDs[j],ctlg_profileID,ctlg_audioLang,ctlg_subtitleLang,stat);

                            if(stat == X_OK)
                            {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                                if((EOK == strcmp_s((const char*)ctlg_audioLang, MAX_LANG_NAME_LENGTH,\
                                    (const char*)(trans_series_prop.transcode_props.audio),\
                                    &str_operation_ret_status)) && (str_operation_ret_status == 0))
                                {
                                    if((EOK == strcmp_s((const char*) ctlg_subtitleLang, MAX_LANG_NAME_LENGTH,\
                                        (const char*)(trans_series_prop.transcode_props.subtitle),\
                                        &str_operation_ret_status)) && (str_operation_ret_status == 0))
                                    {
#else
                                if(strncmp((const char*)ctlg_audioLang,(const char*)trans_series_prop.transcode_props.audio,MAX_LANG_NAME_LENGTH) == 0)
                                {
                                    if(strncmp((const char*)ctlg_subtitleLang,(const char*)trans_series_prop.transcode_props.subtitle,MAX_LANG_NAME_LENGTH) == 0)
                                    {
#endif
                                        stat = XCATALOG_SetPropNumber(this->transcode_cat_handle,trans_prog_handle,\
                                                E_XCATALOG_PROP_TRANSCODE_SIGNUP_ID, trans_series_prop.transcode_props.trans_signup_id);
                                        if(stat == X_OK)
                                        {
                                            stat = XCATALOG_SetPropNumber(this->transcode_cat_handle,trans_prog_handle,\
                                                    E_XCATALOG_PROP_TRANSCODE_SERIES_ID, trans_series_prop.transcode_props.series_id);
                                        }
                                        if(stat == X_OK)
                                        {
                                            stat = XCATALOG_SetPropBool(this->transcode_cat_handle,trans_prog_handle,\
                                                    E_XCATALOG_PROP_TRANSCODE_IS_LINKED_TO_SERIES, XTRUE);
                                        }
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
#endif
            }

            if((stat == X_OK) && (j == XCATALOG_MAX_TRANS_PROFILE_IDS))
            {
                stat = DBP_GetTranscodeTransID(&transcodeProgId);
                if(stat == X_OK)
                {
                    stat=DBP_AddProgram(PVRDB_DB_TYPE_TRANSCODE,1,&transcodeProgId);

                    XDEBUG_LOW_REPORT_2(0u, "transcodeProgId:%lu,stat:%d\n",transcodeProgId,stat);
                }
                if(stat == X_OK)
                {
                    trans_event_prop.source_progid = progId;
                    trans_event_prop.trans_progid = transcodeProgId;
                    trans_event_prop.transcode_props = trans_series_prop.transcode_props;
                    stat = XCATALOG_AddTranscodeItemEx(cat_handle,
                                                        trans_event_prop,
                                                        &transode_prog_handle);
                    XDEBUG_LOW_REPORT_1(0u, "XCATALOG_AddTranscodeItemEx() returned stat:%d\n",stat);

                    if(stat != X_OK)
                    {
                        if(stat == XCATALOG_WARN_MAX_LIMIT_REACHED)
                        {
                            XDEBUG_LOW_REPORT_0(0u, "XCATALOG_AddTranscodeItemEx() returned \
                                    XCATALOG_WARN_MAX_LIMIT_REACHED. Ignoring this error\n");
                        }
                        else if(stat == XCATALOG_WARN_PROGRAM_ALREADY_EXIST)
                        {
                            XDEBUG_LOW_REPORT_0(0u, "XCATALOG_AddTranscodeItemEx() returned \
                                    XCATALOG_WARN_PROGRAM_ALREADY_EXIST. Ignoring this error\n");
                        }
                        /* Removing the entry added in EVO transcode DB by DBP_AddProgram() */
                        stat = DBP_DeleteProgram(PVRDB_DB_TYPE_TRANSCODE,1,&transcodeProgId);
                        if(stat != X_OK)
                        {
                            XDEBUG_LOW_REPORT_1(0u, "DBP_DeleteProgram() failed with status=%d \n",stat);
                            /* Reset the stat so that the loop can continue */
                            stat = X_OK;
                        }
                    }
                    if(stat == X_OK)
                    {
                        num_of_items++;
                        /*
                         * Max of 10 planner entries will be booked for transcode each time this function is called.
                         * Remaining entries will be booked in batches of 10 for every 10 minutes.
                         * Same function will be called from XSIGNUP_HandleTempTranscodeProcessEx() when 10 minute timer expires.
                         */
                        if(num_of_items == MAX_TRANSCODE_ITEMS_PER_ITERATION)
                        {
                            stat = W_XSIGNUP_OVER_SIZE;
                            XDEBUG_LOW_REPORT_0(0u, " MAX_TRANSCODE_ITEMS_PER_ITERATION reached \n");
                        }
                    }
                }
            }
        }
        i++;
    } /*end of loop*/

    if(stat == W_XSIGNUP_OVER_SIZE)
    {
        stat = X_OK;
    }

    XDEBUG_LOW_REPORT_3(0u, " i = %ld, num = %lu, stat = %d \n",i,num,stat);
    if ((stat == X_OK) && (i >= num))
    {
        stat = TRANSSIGNUP_GetPropNumInternal(trans_series_prop.transcode_props.trans_signup_id,
                EMD_TRANS_SIGNUP_PROP_FLAGS,
                (XULONG *)(&trans_signup_flags));
        if (stat == X_OK)
        {
            trans_signup_flags &= ~DBP_SERIES_TRANSCODE_FLAGS_TEMP_ADD;
            stat = TRANSSIGNUP_UpdateNumProperty(trans_series_prop.transcode_props.trans_signup_id,
                EMD_TRANS_SIGNUP_PROP_FLAGS, trans_signup_flags);
        }
    }

    if (cat_lock_stat==X_OK)
    {
        cat_lock_stat=XCATALOG_Unlock(cat_handle);
    }
    if ((cat_lock_stat !=X_OK)&&(stat==X_OK))
    {
        stat=cat_lock_stat;
    }

    if (signup_lock_stat==X_OK){
        signup_lock_stat=XSIGNUP_WriteUnlock (this->internal_signup_handle);
    }

    if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
        stat=signup_lock_stat;
    }

    XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS XSIGNUP_HandleTempDelTranscodeEx(_in_ XULONG *src_signup_id, _in_ XULONG *trans_signup_id)
/*!<
  \Description: Handles deletion of transcode items associated with trans_signup_id

  \Parameters:
      \- src_signup_id        : IN Source signup ID
      \- trans_signup_id      : IN Transcode signup ID

  \Returns:
      X_OK                        on successful execution
      XSTATUS_ERROR               when error occurs
 \*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC(XSIGNUP_HandleTempDelTranscodeEx)

    XSTATUS stat=X_OK;
    XSTATUS cat_lock_stat=X_ERROR;
    XSIGNUP_OBJ* this;                                   /* this object*/
    XLONG i=0;
    XULONG num=0;
    XSIGNUP_ID ctlg_trans_signup_id = XSIGNUP_ILLEGAL_ID;
    XCATHANDLE  trans_cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE trans_prog_handle = XPROGHANDLE_ILLEGAL;
    XULONG trans_signup_flags = 0;
    E_XSIGNUP_DELETION_ACTION del_action = E_XSIGNUP_DELETION_ACTION_NONE;
    XBOOL should_delete=XFALSE;                         /*should program be deleted*/
    XSTATUS signup_lock_stat=X_ERROR;
    XPROGRAM_ID transcodeProgId = XPROGRAM_ID_ILLEGAL;
    XULONG to_del_trans_prog_id[TRANSCODE_DB_MAX_RECORDS] = {0};
    XULONG num_trans_ids=0;

    XDEBUG_APIENTER_2(0u, "(src_signup_id:%lu)(trans_signup_id:%lu)",*src_signup_id,*trans_signup_id);

    this=XSIGNUP_GetThis ();
    trans_cat_handle = this->transcode_cat_handle;

    if (stat==X_OK){
        signup_lock_stat=XSIGNUP_WriteLock (this->internal_signup_handle);
    }

    if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
        stat=signup_lock_stat;
    }

    if (stat==X_OK){
        cat_lock_stat=XCATALOG_Lock (trans_cat_handle);
    }
    if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
        stat=cat_lock_stat;
    }
    XDEBUG_LOW_REPORT_1(0u, "trans_signup_id = %lu\n",*trans_signup_id);

    stat = TRANSSIGNUP_GetPropNumInternal(*trans_signup_id,
            EMD_TRANS_SIGNUP_PROP_FLAGS,
            (XULONG *)(&trans_signup_flags));

    XDEBUG_LOW_REPORT_1(0u, "trans_signup_flags = %lu\n",trans_signup_flags);

    if(trans_signup_flags & DBP_SERIES_TRANSCODE_FLAGS_DELETE_ALL)
    {
        del_action = E_XSIGNUP_DELETION_ACTION_TRANSCODE_ALL;
    }
    else if(trans_signup_flags & DBP_SERIES_TRANSCODE_FLAGS_DELETE_SIGNUP_RETAIN_TRANSCODED)
    {
        del_action = E_XSIGNUP_DELETION_ACTION_TRANSCODE_BOOKED;
    }

    if(stat == X_OK)
    {
        stat=XCATALOG_GetNumItems (trans_cat_handle,&num);
        XDEBUG_LOW_REPORT_2(0u, "num = %lu, stat = %d\n",num,stat);
        i = (int)(num - 1);
    }

    while ( (stat == X_OK) && (i >= 0) )
    {
        stat = XCATALOG_GetItem (trans_cat_handle,&trans_prog_handle,i);
        /*check if program can be deleted*/
        if(stat == X_OK)
        {
            stat = XCATALOG_GetPropNumber(trans_cat_handle,trans_prog_handle,
                    E_XCATALOG_PROP_TRANSCODE_SIGNUP_ID,&ctlg_trans_signup_id);
        }

        XDEBUG_LOW_REPORT_2(0u, "ctlg_trans_signup_id = 0x%x, stat = %d\n",ctlg_trans_signup_id,stat);
        if(ctlg_trans_signup_id == *trans_signup_id)
        {
            /* Step 1: Unlink the transcodes associated with the transcode signup in X-DB */
            if(stat == X_OK)
            {
                stat = XCATALOG_GetPropNumber(trans_cat_handle,trans_prog_handle,
                        E_XCATALOG_PROP_PROGRAM_ID,&transcodeProgId);
                XDEBUG_LOW_REPORT_2(0u, "Setting E_XCATALOG_PROP_TRANSCODE_IS_LINKED_TO_SERIES to XFALSE for prog_id = 0x%x, stat = %d\n",
                    transcodeProgId,stat);
                if(stat == X_OK)
                {
                    CATALOG_SetSignUpDelInProgress(XTRUE);
                    stat = XCATALOG_SetPropBool(trans_cat_handle,trans_prog_handle,
                            E_XCATALOG_PROP_TRANSCODE_IS_LINKED_TO_SERIES, XFALSE);
                    CATALOG_SetSignUpDelInProgress(XFALSE);
                }
            }

            /* Step 2: Check whether the transcode has to be deleted based on the del_action */
            if(stat == X_OK)
            {
                stat=this->table.should_program_delete_func (trans_cat_handle,trans_prog_handle,del_action,&should_delete);
            }

            /* Step 3: Store the transcode_ids of the transcodes that are to be deleted */
            if ((stat == X_OK)&&(should_delete == XTRUE))
            {
                to_del_trans_prog_id[num_trans_ids++] = transcodeProgId;
            }
        }
        XDEBUG_LOW_REPORT_2(0u, "i:%d,0x%x\n",i,stat);
        --i;
    } /*end of loop*/
    if (cat_lock_stat==X_OK) {
        cat_lock_stat=XCATALOG_Unlock (trans_cat_handle);
    }
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
        stat=cat_lock_stat;
    }

    XDEBUG_LOW_REPORT_2(0u, "num_trans_ids:%lu,stat:%d\n",num_trans_ids,stat);


    /* Step 4: Do group update for unlinking the transcodes in SQLITE_EVO_DB associated with the trans_signup */
    if(stat == X_OK)
    {
        stat = DP_GroupUpdateInDb(PVRDB_DB_TYPE_TRANSCODE,
            EMD_TRANSCODE_PROP_TRANSCODE_SIGNUP_ID, *trans_signup_id,
            EMD_TRANSCODE_PROP_IS_LINKED_TO_SERIES_TRANSCODE, XFALSE);
    }

    /* Step 5: Check and remove the MSP sessions for the transcodes that are to be deleted*/
    if(stat == X_OK)
    {
        stat = XSIGNUP_RemoveMSPSessionsIfExists(NULL, NULL,
                to_del_trans_prog_id, &num_trans_ids);
    }

    if(stat == X_OK)
    {
        /* Step 6: Do group deletion in EVO-SQLITE-DB for all the transcode ids that are to be deleted*/
        if (num_trans_ids > 0)
        {
            stat = DP_DeleteGroup(PVRDB_DB_TYPE_TRANSCODE,num_trans_ids,to_del_trans_prog_id);
        }

        if (cat_lock_stat==X_OK) {
            cat_lock_stat=XCATALOG_Lock (trans_cat_handle);
            }
        if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
            stat=cat_lock_stat;
        }

        /* Step 7: Do deletion of transcodes that are to be deleted in X-DB */
        if(stat == X_OK)
        {
            /* As the entries are already deleted in sqlite db by the previous DP_DeleteGroup call,there is no need to */
            /* propagate the updates during XCATALOG_CommitDeleteItem call */
            /* Mark that deletion from signup is in progress */
            /* xcatalog will not propagate the property updates when signup deletion is on going in this flow */
            for (i = 0; i < num_trans_ids ; i++) {

                CATALOG_SetSignUpDelInProgress(XTRUE);
                stat = XCATALOG_FindById(trans_cat_handle,&trans_prog_handle,to_del_trans_prog_id[i]);
                if (stat == X_OK)
                {
                    stat=this->table.del_prog_by_reason_func (trans_cat_handle,trans_prog_handle,E_XSIGNUP_DELETION_REASON_SIGNUP_DELETED);
                }
                CATALOG_SetSignUpDelInProgress(XFALSE);
            }
        }
    }

    if(stat == X_OK)
    {
        trans_signup_flags = DBP_SERIES_TRANSCODE_FLAGS_PRO_DELETE;
        stat = TRANSSIGNUP_UpdateNumProperty(*trans_signup_id,
            EMD_TRANS_SIGNUP_PROP_FLAGS, trans_signup_flags);
    }

    if (cat_lock_stat==X_OK){
        cat_lock_stat=XCATALOG_Unlock(trans_cat_handle);
    }

    if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
        stat=cat_lock_stat;
    }

    if (signup_lock_stat==X_OK){
        signup_lock_stat=XSIGNUP_WriteUnlock (this->internal_signup_handle);
    }

    if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
        stat=signup_lock_stat;
    }
    XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
    return stat;
}
/*===========================================================================*/
PRVFUNC XSTATUS XSIGNUP_CheckAndResetIsTranscodeFlag(_in_ XSIGNUP_LIST_HANDLE signup_list_handle, _in_ XULONG *src_signup_id)
/*!<
  \Description: Reset IS_TRANSCODE flag in signup DB when there is no transcode-signup associated with it

  \Parameters:
        In:
            signup_list_handle :    Handle of signup list to find.
            src_signup_id      :    Source signup ID

  \Returns:
      X_OK                        on successful execution
      XSTATUS_ERROR               when error occurs
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_CheckAndResetIsTranscodeFlag)

    XSTATUS stat=X_OK;
    XULONG trans_signup_count = 0;
    XSIGNUP_HANDLE signup_handle;

    XDEBUG_APIENTER_2(0u, "(XSIGNUP_LIST_HANDLE:0x%x),(src_signup_id:%lu)",signup_list_handle,*src_signup_id);

    stat = TRANSSIGNUP_GetTranscodeSignupCountForSourceSignup(*src_signup_id,&trans_signup_count);
    XDEBUG_LOW_REPORT_2(0u, "trans_signup_count:%lu, stat:%d\n",trans_signup_count,stat);

    /* Check if any transcode signup exists for the source signup. If no transcode signup exists, reset IS_TRANSCODE flag. */
    if((stat == X_OK) && (trans_signup_count == 0))
    {
        stat = XSIGNUP_FindById(signup_list_handle, &signup_handle,(XSIGNUP_ID)*src_signup_id);
        XDEBUG_LOW_REPORT_2(0u, "signup_handle.id:%lu, stat:%d\n",signup_handle.id,stat);
        if(stat == X_OK)
        {
            stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_TRANSCODE,XFALSE);
        }
    }
    XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
    return stat;
}
#else

/*===========================================================================*/
XSTATUS XSIGNUP_AddTranscode (_in_ XSIGNUP_LIST_HANDLE signup_list_handle, _in_ XSIGNUP_HANDLE signup_handle,
										_in_ XULONG* transcode_profileIDs, _in_ XUSHORT no_of_profiles, _in_ E_XSIGNUP_ADD_ACTION action)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_AddTranscode)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;
	XSIGNUP_OBJ* this;									 /* this object*/
	XBOOL is_del=XFALSE;
	XULONG exst_transcode_profiles[MAX_TRANSCODE_PROFILES];
	XDATA data;
	XUSHORT i=0;
	XUSHORT j=0;
	XULONG profileID = TRANSCODE_PROFILE_ILLEGAL;

	XDEBUG_APIENTER_2(0u, "(XSIGNUP_LIST_HANDLE:0x%x),(XSIGNUP_HANDLE:0x%x)",signup_list_handle,signup_handle);

	stat=XSIGNUP_GetFatalError ();
	this=XSIGNUP_GetThis ();

	if (stat==X_OK){
		if (signup_list_handle == XSIGNUP_LIST_ILLEGAL){
			stat=E_XSIGNUP_INVALID_LIST;
		}
	}
	if (stat==X_OK){
		lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}

	if ( (stat == X_OK) && ((signup_handle.id == XSIGNUP_ILLEGAL_ID) ||
		(signup_handle.row == XSIGNUP_ILLEGAL_ROW)) )
	{
		stat = E_XSIGNUP_INVALID_HANDLE;
		XDEBUG_LOW_REPORT_1(0u, "illegal signup handle:0%x\n",stat);
	}

	if (stat==X_OK){
		stat=XSIGNUP_IsDel (this->internal_signup_handle,signup_handle,&is_del);

		if ((stat==X_OK)&&(is_del==XTRUE)) {
			stat=W_XSIGNUP_ALREADY_DELETED;
		}
	}

	if (stat==X_OK){
		data.data = (XUCHAR*)exst_transcode_profiles;
		data.length = MAX_TRANSCODE_PROFILES * sizeof(XULONG);
	    stat=XSIGNUP_GetPropDataInternal(signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TRANSCODE_PROFILES,&data);
	}

	for(i=0; (stat==X_OK) && (i<no_of_profiles); i++)
	{
		profileID = transcode_profileIDs[i];
		if(TRANSCODE_PROFILE_ILLEGAL == profileID)
		{
			stat = E_XSIGNUP_ILLEGAL_PROFILE;
			break;
		}

		for(j=0;j<MAX_TRANSCODE_PROFILES;j++)
		{
			if(profileID == exst_transcode_profiles[j])
				break;
		}

		if(j == MAX_TRANSCODE_PROFILES)
		{
			for(j=0;j<MAX_TRANSCODE_PROFILES;j++)
			{
				if(TRANSCODE_PROFILE_ILLEGAL == exst_transcode_profiles[j])
				{
					exst_transcode_profiles[j] = profileID;
					break;
				}
			}
			if(j == MAX_TRANSCODE_PROFILES)
			{
				stat = W_XSIGNUP_OVER_SIZE;
				break;
			}
		}
		else
		{
			stat = W_XSIGNUP_SIGNUP_EXIST;
			break;
		}
	}

	for(j=0;j<MAX_TRANSCODE_PROFILES;j++)
	{
		XDEBUG_LOW_REPORT_1(0u, "profile ids:%d\n",exst_transcode_profiles[j]);

	}

	if(stat == X_OK)
	{
		data.data = (XUCHAR*)exst_transcode_profiles;
		data.length = MAX_TRANSCODE_PROFILES * sizeof(XULONG);
	    stat=XSIGNUP_SetPropDataInternal(signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TRANSCODE_PROFILES,&data);
	}

	if (stat==X_OK){
	    stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_TRANSCODE,XTRUE);
	}

	if(action == E_XSIGNUP_ADD_ACTION_TO_BE_REC_N_EXT_SERIES_REC)
	{
		if (stat==X_OK){
		    stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_ADD,XTRUE);
		}

		if(stat == X_OK)
			stat = XSIGNUP_HandleTempAddTranscode(signup_list_handle,signup_handle);
	}

	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*===========================================================================*/
XSTATUS XSIGNUP_DeleteTranscode (_in_ XSIGNUP_LIST_HANDLE signup_list_handle, _in_ XSIGNUP_HANDLE signup_handle,
															_in_ XULONG* transcode_profileIDs, _in_ XUSHORT no_of_profiles)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DeleteTranscode)

	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;
	XSIGNUP_OBJ* this;									 /* this object*/
	XBOOL is_del=XFALSE;
	XULONG exst_transcode_profiles[MAX_TRANSCODE_PROFILES];
	XDATA data;
	XUSHORT i=0;
	XUSHORT j=0;
	XULONG profileID = TRANSCODE_PROFILE_ILLEGAL;
	XMSG msg;

	XDEBUG_APIENTER_2(0u, "(XSIGNUP_LIST_HANDLE:0x%x),(XSIGNUP_HANDLE:0x%x)",signup_list_handle,signup_handle);

	stat=XSIGNUP_GetFatalError ();
	this=XSIGNUP_GetThis ();

	if (stat==X_OK){
		if (signup_list_handle == XSIGNUP_LIST_ILLEGAL){
			stat=E_XSIGNUP_INVALID_LIST;
		}
	}
	if (stat==X_OK){
		lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}

	if ( (stat == X_OK) && ((signup_handle.id == XSIGNUP_ILLEGAL_ID) ||
		(signup_handle.row == XSIGNUP_ILLEGAL_ROW)) )
	{
		stat = E_XSIGNUP_INVALID_HANDLE;
		XDEBUG_LOW_REPORT_1(0u, "illegal signup handle:0%x\n",stat);
	}

	if (stat==X_OK){
		stat=XSIGNUP_IsDel (this->internal_signup_handle,signup_handle,&is_del);

		if ((stat==X_OK)&&(is_del==XTRUE)) {
			stat=W_XSIGNUP_ALREADY_DELETED;
		}
	}

	if (stat==X_OK){
		data.data = (XUCHAR*)exst_transcode_profiles;
		data.length = MAX_TRANSCODE_PROFILES * sizeof(XULONG);
	    stat=XSIGNUP_GetPropDataInternal(signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TRANSCODE_PROFILES,&data);
	}

	for(i=0; (stat==X_OK) && (i<no_of_profiles); i++)
	{
		profileID = transcode_profileIDs[i];
		if(TRANSCODE_PROFILE_ILLEGAL == profileID)
		{
			stat = E_XSIGNUP_ILLEGAL_PROFILE;
			break;
		}

		for(j=0;j<MAX_TRANSCODE_PROFILES;j++)
		{
			if(profileID == exst_transcode_profiles[j])
			{
				exst_transcode_profiles[j] = TRANSCODE_PROFILE_ILLEGAL;
				break;
			}
		}

		if(j == MAX_TRANSCODE_PROFILES)
		{
			stat = W_XSIGNUP_NO_ITEM;
			break;
		}
	}

	for(j=0;j<MAX_TRANSCODE_PROFILES;j++)
	{
		XDEBUG_LOW_REPORT_1(0u, "profile ids:%d\n",exst_transcode_profiles[j]);

	}

	if(stat == X_OK)
	{
		data.data = (XUCHAR*)exst_transcode_profiles;
		data.length = MAX_TRANSCODE_PROFILES * sizeof(XULONG);
	    stat=XSIGNUP_SetPropDataInternal(signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TRANSCODE_PROFILES,&data);
	}

	for(i=0;i<MAX_TRANSCODE_PROFILES;i++)
	{
		if(TRANSCODE_PROFILE_ILLEGAL != exst_transcode_profiles[i])
			break;
	}

	if ((stat==X_OK) && (i == MAX_TRANSCODE_PROFILES))
	{
	    stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_TRANSCODE,XFALSE);
	}

	if (stat==X_OK){
	    stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_DEL,XTRUE);
	}
	if (stat==X_OK){
			   memset(&msg,0,sizeof(msg));
			   msg.XCLASS=XSIGNUP_NOTIFY_CLASS;
			   msg.XTYPE=E_XSIGNUP_MSG_TYPE_DELETE_TRANSCODE;
			   msg.info.l[0]=signup_handle.id;
			   msg.info.l[1]=signup_handle.row;
			   stat=XPUSHSEQ_Notify (&msg);
	}

	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}

	if(stat == X_OK){ stat = XSTATUS_ASYNCHRONOUS ; }
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

	return stat;
}

/*===========================================================================*/
XSTATUS XSIGNUP_GetTranscodeProfiles (_in_ XSIGNUP_LIST_HANDLE signup_list_handle, _in_ XSIGNUP_HANDLE signup_handle,
                                                            _out_ XULONG* transcode_profileIDs, _out_ XUSHORT* no_of_profiles)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_GetTranscodeProfiles)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;
	XULONG exst_transcode_profiles[MAX_TRANSCODE_PROFILES];
	XDATA data;
	XUSHORT i=0;

	XDEBUG_APIENTER_3(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XSIGNUP_HANDLE:[id:%d, row:%d])",
							signup_list_handle, signup_handle.id, signup_handle.row);

	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK)
	{
		lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}

	if ((lock_stat!=X_OK)&&(stat==X_OK))
	{
		stat=lock_stat;
	}

	if (stat==X_OK)
	{
		data.data = (XUCHAR*)exst_transcode_profiles;
		data.length = MAX_TRANSCODE_PROFILES * sizeof(XULONG);
	    stat = XSIGNUP_GetPropDataInternal(signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TRANSCODE_PROFILES,&data);
	}

	if (stat==X_OK)
	{
		*no_of_profiles = 0;

		for(i=0;i<MAX_TRANSCODE_PROFILES;i++)
		{
			if(TRANSCODE_PROFILE_ILLEGAL != exst_transcode_profiles[i])
			{
				transcode_profileIDs[*no_of_profiles] = exst_transcode_profiles[i];
				(*no_of_profiles)++;
			}
		}
	}

	if (lock_stat==X_OK)
	{
		lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}

	if ((lock_stat!=X_OK)&&(stat==X_OK))
	{
		stat=lock_stat;
	}

	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d), (No of profiles:%d)", stat,*no_of_profiles);

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS XSIGNUP_HandleTempTranscodeProcess(void)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_HandleTempTranscodeProcess)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;
	XSIGNUP_OBJ* this;									 /* this object*/
	XSIGNUP_HANDLE new_handle;				/*for iteration*/
	XSIGNUP_HANDLE old_handle;				/*for iteration*/
	XBOOL is_temp_add = XFALSE;
	XBOOL is_temp_del = XFALSE;
	XBOOL is_del = XFALSE;
	XSIGNUP_LIST_HANDLE	internal_signup_handle = XSIGNUP_LIST_ILLEGAL;

	stat=XSIGNUP_GetFatalError ();
	this=XSIGNUP_GetThis ();
	internal_signup_handle = this->internal_signup_handle;

	if (stat==X_OK){
		lock_stat=XSIGNUP_WriteLock (internal_signup_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}

	if (stat==X_OK){
		stat=XSIGNUP_FindFirst(internal_signup_handle,&new_handle);
	}

	while(stat==X_OK)
	{
		stat = XSIGNUP_IsDel (internal_signup_handle,new_handle,&is_del);
		if((stat==X_OK) && (is_del==XFALSE))
		{
			stat = XSIGNUP_GetPropBoolInternal (internal_signup_handle,new_handle,E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_ADD,&is_temp_add);

			if((stat==X_OK) && (is_temp_add==XTRUE))
			{
				stat = XSIGNUP_HandleTempAddTranscode(internal_signup_handle,new_handle);
			}

			if(stat==X_OK)
			{
				stat = XSIGNUP_GetPropBoolInternal (internal_signup_handle,new_handle,E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_DEL,&is_temp_del);

				if((stat==X_OK) && (is_temp_del==XTRUE))
				{
					stat = XSIGNUP_HandleTempDelTranscode(internal_signup_handle,new_handle);
				}
			}
		}
		if (stat==X_OK)
		{
			old_handle = new_handle;
			stat = XSIGNUP_FindNext(internal_signup_handle,old_handle,&new_handle);
		}
	}

	if(stat == W_XSIGNUP_NO_ITEM)
	{
		stat = X_OK;
	}

	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_WriteUnlock (internal_signup_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS XSIGNUP_HandleTempAddTranscode(_in_ XSIGNUP_LIST_HANDLE signup_list_handle, _in_ XSIGNUP_HANDLE signup_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_HandleTempAddTranscode)

	XSTATUS stat=X_OK;
	XSIGNUP_OBJ* this;									 /* this object*/
	XULONG exst_transcode_profiles[MAX_TRANSCODE_PROFILES];
	XPROGRAM_ID trans_progIDs[MAX_TRANSCODE_PROFILES];
	XDATA data;
	XLONG i=0;
	XUSHORT j=0;
	XUSHORT k=0;
	XULONG num=0;
	XUSHORT num_of_items =0;
	XULONG profileID = TRANSCODE_PROFILE_ILLEGAL;
	XUCHAR ctlg_profileID = 0;
	XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XPROGHANDLE trans_prog_handle = XPROGHANDLE_ILLEGAL;
	XPROGRAM_ID progId = XPROGRAM_ID_ILLEGAL;
	XSIGNUP_HANDLE temp_handle;
	XSTATUS		   cat_lock_stat=X_ERROR;
	XCLIENT_ID 	   client_id = XCLIENT_ILLEGAL_ID;

	XDEBUG_APIENTER_2(0u, "(XSIGNUP_LIST_HANDLE:0x%x),(XSIGNUP_HANDLE:0x%x)",signup_list_handle,signup_handle);


	this=XSIGNUP_GetThis ();
	cat_handle = this->pvr_xpush_client_handle;

	if (stat==X_OK){
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}

	if(stat == X_OK)
	{
		data.data = (XUCHAR*)exst_transcode_profiles;
		data.length = MAX_TRANSCODE_PROFILES * sizeof(XULONG);
		stat=XSIGNUP_GetPropDataInternal(signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TRANSCODE_PROFILES,&data);
	}

	if(stat == X_OK)
	{
		stat=XCATALOG_GetNumItems (cat_handle,&num);
		XDEBUG_LOW_REPORT_2(0u, "num:%d,0x%x\n",num,stat);
	}
	i=0;
	while ( (stat == X_OK) && (i < num))
	{
		stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);

		/*check signup ref*/
		if (stat==X_OK){
			stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&temp_handle);
		}

		if ((stat==X_OK)&&(XSIGNUP_HandleCmp (temp_handle,signup_handle)==0))
		{
			data.data = (XUCHAR*)trans_progIDs;
			data.length = MAX_TRANSCODE_PROFILES * sizeof(XPROGRAM_ID);
			stat=XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_PROG_IDS,&data);

			if(stat == X_OK)
				stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,(XULONG*)&progId);

			for(j=0; (stat == X_OK) && (j<MAX_TRANSCODE_PROFILES) ;j++)
			{
				profileID = exst_transcode_profiles[j];
				if(profileID == TRANSCODE_PROFILE_ILLEGAL)
					continue;

				for(k=0; (stat == X_OK) && (k<MAX_TRANSCODE_PROFILES) ;k++)
				{
					if(trans_progIDs[k] == XPROGRAM_ID_ILLEGAL)
						continue;

					stat = XCATALOG_FindById(this->transcode_cat_handle,&trans_prog_handle,trans_progIDs[k]);

					if(stat == X_OK)
						stat = XCATALOG_GetPropNumber(this->transcode_cat_handle,trans_prog_handle,E_XCATALOG_PROP_TRANSCODE_PROFILE_ID,(XULONG*)&ctlg_profileID);

					if(profileID == ctlg_profileID)
						break;
				}

				if((stat == X_OK) && (k == MAX_TRANSCODE_PROFILES))
				{
					stat = XCATALOG_AddTranscodeItem(cat_handle,progId,profileID,&trans_prog_handle);
					XDEBUG_LOW_REPORT_4(0u, "Added Transcode Item for src_progId:%d and profile:%d and trans_prog_handle:%d,stat:0x%x\n",progId,profileID,trans_prog_handle,stat);

					if(stat == X_OK)
					{
						num_of_items++;
						if(num_of_items == MAX_TRANSCODE_ITEMS_PER_ITERATION)
							stat = W_XSIGNUP_OVER_SIZE;

					}
				}
				else if (stat == X_OK)
				{
					stat = XCATALOG_GetPropNumber(this->transcode_cat_handle,trans_prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID,(XULONG*)&client_id);
					if((stat == X_OK) && (client_id != this->pvr_client_id))
					{
						stat = XCATALOG_SetPropNumber(this->transcode_cat_handle,trans_prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID,this->pvr_client_id);
						XDEBUG_LOW_REPORT_3(0u, "Merged Transcode Item for profile:%d and trans_prog_handle:%d,stat:0x%x\n",profileID,trans_prog_handle,stat);
					}
				}
			}
		}
	    i++;
	} /*end of loop*/


	if ((stat == X_OK) && (i >= num))
	{
		stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_ADD,XFALSE);
	}

	if(stat == W_XSIGNUP_OVER_SIZE)
	{
		stat = X_OK;
	}

	if (cat_lock_stat==X_OK){
		cat_lock_stat=XCATALOG_Unlock(cat_handle);
	}
	if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

	return stat;
}

/*===========================================================================*/

PRVFUNC XSTATUS XSIGNUP_HandleTempDelTranscode(_in_ XSIGNUP_LIST_HANDLE signup_list_handle, _in_ XSIGNUP_HANDLE signup_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_HandleTempDelTranscode)

	XSTATUS stat=X_OK;
	XSTATUS		   cat_lock_stat=X_ERROR;
	XSIGNUP_OBJ* this;									 /* this object*/
	XULONG exst_transcode_profiles[MAX_TRANSCODE_PROFILES];
	XDATA data;
	XLONG i=0;
	XUSHORT j=0;
	XULONG num=0;
	XUCHAR ctlg_profileID = 0;
	XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XSIGNUP_HANDLE temp_handle;
	E_XSIGNUP_DELETION_ACTION del_action = E_XSIGNUP_DELETION_ACTION_NONE;
	XCLIENT_ID 	   client_id = XCLIENT_ILLEGAL_ID;


	XDEBUG_APIENTER_2(0u, "(XSIGNUP_LIST_HANDLE:0x%x),(XSIGNUP_HANDLE:0x%x)",signup_list_handle,signup_handle);

	this=XSIGNUP_GetThis ();
	cat_handle = this->transcode_cat_handle;

	if (stat==X_OK){
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	if (stat==X_OK){
    	stat=XPUSHUTIL_InitDelProfileList();
	}
	if(stat == X_OK)
	{
		data.data = (XUCHAR*)exst_transcode_profiles;
		data.length = MAX_TRANSCODE_PROFILES * sizeof(XULONG);
		stat=XSIGNUP_GetPropDataInternal(signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TRANSCODE_PROFILES,&data);
	}

	if(stat == X_OK)
	{
		stat= XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,E_XSIGNUP_PROP_DELETION_ACTION,(XULONG*)&del_action);
	}

	if(stat == X_OK)
	{
		stat=XCATALOG_GetNumItems (cat_handle,&num);
		XDEBUG_LOW_REPORT_2(0u, "num:%d,0x%x\n",num,stat);
		i = (int)(num - 1);
	}
	while ( (stat == X_OK) && (i >= 0) )
	{
		stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);


		if (stat==X_OK){
			stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID,(XULONG*)&client_id);
		}

		if ((stat==X_OK) && (client_id == this->pvr_client_id))
		{
			/*check signup ref*/
			if (stat==X_OK){
				stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&temp_handle);
			}
			if ((stat==X_OK)&&(XSIGNUP_HandleCmp (temp_handle,signup_handle)==0))
			{
				stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_PROFILE_ID,(XULONG*)&ctlg_profileID);

				if(stat == X_OK)
				{
					for(j=0;j<MAX_TRANSCODE_PROFILES;j++)
					{
						if(ctlg_profileID == exst_transcode_profiles[j])
							break;
					}

					if (j == MAX_TRANSCODE_PROFILES)
					{
					    stat = XSIGNUP_DeleteProgramByPolicy (cat_handle,prog_handle,del_action,E_XSIGNUP_DELETION_REASON_SIGNUP_DELETED);
						XDEBUG_LOW_REPORT_3(0u, "Deleted transcode item: prog_handle:%d with profileId:%d,0x%x\n",prog_handle,ctlg_profileID,stat);
						/* Add profile to be notified */
						if (stat == X_OK)
						{
						  stat=XPUSHUTIL_GroupTranscodeProfileDel(ctlg_profileID);
						}

					}
				}
			}
		}
	    --i;
	} /*end of loop*/

	if (stat == X_OK)
	{
		stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_DEL,XFALSE);
	}

	if (stat == X_OK)
	{
	  /* send notification for each deleted profile here*/
      stat = XPUSHUTIL_NotifyDelProfiles(signup_handle);
	}

	if (cat_lock_stat==X_OK){
		cat_lock_stat=XCATALOG_Unlock(cat_handle);
	}
	if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}
/*===========================================================================*/
#endif
#ifdef XTVSER_FEATURE_EMD_SUPPORT
PRVFUNC XSTATUS XSIGNUP_RemoveMSPSessionsIfExists(XULONG *to_del_prog_id, XULONG *num_prog_ids,
                            XULONG *to_del_trans_prog_id, XULONG *num_trans_ids)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_RemoveMSPSessionsIfExists)
    XSTATUS stat=X_OK;
    XDATA data = {0};
    XULONG prgid_index = 0;
    XSIGNUP_OBJ* this;          /*XSIGNUP object*/
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_hdl = XPROGHANDLE_ILLEGAL;
    XUSHORT j = 0;
    XPROGRAM_ID trans_progIDs[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
    MSP_STATUS msp_status = MSP_STATUS_ERR;
    XDEBUG_LOW_REPORT_0(0u, " entry \n");

    if(stat == X_OK)
    {
        this=XSIGNUP_GetThis ();
        if (stat==X_OK){
            cat_handle = this->pvr_xpush_client_handle;
        }
    }
    if(stat == X_OK)
    {
        data.data = (XUCHAR*)trans_progIDs;
        data.length = XCATALOG_MAX_TRANS_PROFILE_IDS * sizeof(XPROGRAM_ID);
    }
    if((stat == X_OK) && num_prog_ids && *num_prog_ids && to_del_prog_id)
    {
        if(num_trans_ids && to_del_trans_prog_id)
        {
            for(prgid_index = 0;prgid_index < *num_prog_ids;prgid_index++)
            {
                if(stat == X_OK)
                {
                    stat = XCATALOG_FindById(cat_handle, &prog_hdl, to_del_prog_id[prgid_index]);
                }
                if(stat == X_OK)
                {
                    stat = XCATALOG_GetPropData(cat_handle,prog_hdl,E_XCATALOG_PROP_TRANSCODE_PROG_IDS,&data);
                }
                for(j=0; (j<XCATALOG_MAX_TRANS_PROFILE_IDS) ;j++)
                {
                    if(trans_progIDs[j] != XPROGRAM_ID_ILLEGAL)
                    {
                        to_del_trans_prog_id[(*num_trans_ids)++] = trans_progIDs[j];
                    }
                }
            }
            XDEBUG_LOW_REPORT_3(0u, "(XSTATUS:%d) _out_:(num_trans_ids:%d) (num_prog_ids:%d) \n",
                stat, *num_trans_ids, *num_prog_ids);
        }
    }
    if((stat == X_OK) && num_trans_ids && *num_trans_ids && to_del_trans_prog_id)
    {
        X_NDS_OS_RequestSemaphore(SeriesDeletionSem);

        msp_status = MSP_DestoryAllSessions(to_del_trans_prog_id, num_trans_ids,
            E_SESSION_DESTROY_ALL_SESSIONS, XSIGNUP_GroupDeletionConfirmationCallback);

        if(msp_status == MSP_STATUS_OK)
        {
            XDEBUG_LOW_REPORT_0(0u, "Blocked on semaphore. Will be released in XSIGNUP_GroupDeletionConfirmationCallback \n");
            X_NDS_OS_RequestSemaphore(SeriesDeletionSem);

            XDEBUG_LOW_REPORT_0(0u, "UnBlocked semaphore \n");
            X_NDS_OS_ReleaseSemaphore(SeriesDeletionSem);

            XDEBUG_LOW_REPORT_2(0u, "(XSTATUS:%d) _out_:(num_trans_ids:%d) \n", stat, *num_trans_ids);
        }
        else
        {
            XDEBUG_LOW_REPORT_1(0u, "MSP returned failure with msp_status = %ld. So releasing the semaphore \n",msp_status);
            X_NDS_OS_ReleaseSemaphore(SeriesDeletionSem);
        }
    }
    XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d) _out_\n", stat);
    return stat;
}

PUBFUNC void XSIGNUP_GroupDeletionConfirmationCallback(void *trans_ids, XULONG num_of_ids, void *handle)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_GroupDeletionConfirmationCallback)
    if(NULL != trans_ids && NULL != handle)
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memcpy_s((void *)handle,TRANSCODE_DB_MAX_RECORDS * sizeof(XULONG),(const void*)trans_ids,num_of_ids * sizeof(XULONG));
#else
        memcpy((void *)handle,(const void*)trans_ids,num_of_ids * sizeof(XULONG));
#endif
    }
    XDEBUG_LOW_REPORT_0(0u, "XST: Releasing the semaphore SeriesDeletionSem \n");
    X_NDS_OS_ReleaseSemaphore(SeriesDeletionSem);
}
#endif
#endif
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetNumItems (_in_  XSIGNUP_LIST_HANDLE	signup_list_handle,
									 _out_ XULONG				*pNum)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_GetNumItems)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;

	*pNum=0;

	XDEBUG_APIENTER_1(0u, "(XSIGNUP_LIST_HANDLE:0x%x)",	signup_list_handle);
	TRACEMSG("");
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=_XSIGNUP_DB_NumItems (signup_list_handle,pNum);
	}
	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}

	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(XULONG*:%d)", stat, *pNum);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FindById ( _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
                                   _out_ XSIGNUP_HANDLE *pSignup_handle,
                                   _in_  XSIGNUP_ID    signup_id)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FindById)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;
#ifndef XTVSER_CONFIG_XPUSH_ON
	return (W_XSIGNUP_NOT_READY_YET);
#endif

	XDEBUG_APIENTER_2(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XSIGNUP_ID:%d)", signup_list_handle, signup_id);
	TRACEMSG("");
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_FindByIdInternal (signup_list_handle,pSignup_handle,signup_id);
	}
	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}

	XDEBUG_APIEXIT_3(0u, "(XSTATUS:%d) _out_:(XSIGNUP_HANDLE*:[id:%d, row:%d])", stat, pSignup_handle->id, pSignup_handle->row);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FindByCrid (_in_  XSIGNUP_LIST_HANDLE	signup_list_handle,
									_out_ XSIGNUP_HANDLE		*pSignup_handle,
									_in_  XPUSH_CRID			*crid2)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FindByCrid)
	XSTATUS stat=X_OK;						/*function status*/
	XSTATUS lock_stat=X_OK;					/*lock status*/
	XPUSH_CRID    crid;						/*after upper case/lower case*/
#ifndef XTVSER_CONFIG_XPUSH_ON
	return (W_XSIGNUP_NOT_READY_YET);
#endif

	XDEBUG_APIENTER_1(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XPUSH_CRID:-)", signup_list_handle);
	stat=XSIGNUP_GetFatalError ();
	stat=XPUSHUTIL_CridToUpperCase (crid2,&crid);

	if (stat == X_OK){
        lock_stat = XSIGNUP_ReadLock (signup_list_handle);
	}
    if ((lock_stat != X_OK) && (stat == X_OK)){
        stat = lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_FindInternal (signup_list_handle,&crid,pSignup_handle);
	}
	if (lock_stat == X_OK){
        lock_stat = XSIGNUP_ReadUnlock (signup_list_handle);
	}
    if ((lock_stat != X_OK) && (stat == X_OK)){
        stat = lock_stat;
	}

	XDEBUG_APIEXIT_3(0u, "(XSTATUS:%d) _out_:(XSIGNUP_HANDLE*:[id:%d, row:%d])", stat, pSignup_handle->id, pSignup_handle->row);
	return stat;
}
/*****************************************************************************/
/* XSIGNUP find functions */
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FindFirst (_in_  XSIGNUP_LIST_HANDLE	signup_list_handle,
								   _out_ XSIGNUP_HANDLE			*pNew_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FindFirst)
	XSTATUS stat=X_OK;						/*function status*/
	XSTATUS lock_stat=X_OK;					/*lock status*/

	XDEBUG_APIENTER_1(0u, "(XSIGNUP_LIST_HANDLE:0x%x)", signup_list_handle);

	stat=XSIGNUP_GetFatalError ();
	if (stat == X_OK){
        lock_stat = XSIGNUP_ReadLock (signup_list_handle);
	}
    if ((lock_stat != X_OK) && (stat == X_OK)){
        stat = lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_FindFirstInternal (signup_list_handle,pNew_handle);
	}
	if (lock_stat == X_OK){
	    lock_stat = XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((lock_stat != X_OK) && (stat == X_OK)){
	    stat = lock_stat;
	}
	XDEBUG_APIEXIT_3(0u, "(XSTATUS:%d) _out_:(XSIGNUP_HANDLE*:[id:%d, row:%d])", stat, pNew_handle->id, pNew_handle->row);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FindNext (_in_  XSIGNUP_LIST_HANDLE	signup_list_handle,
								  _in_  XSIGNUP_HANDLE		old_handle,
								  _out_ XSIGNUP_HANDLE		*pNew_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FindNext)
	XSTATUS stat=X_OK;						/*function status*/
	XSTATUS lock_stat=X_OK;					/*lock status*/

	XDEBUG_APIENTER_3(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XSIGNUP_HANDLE:[id:%d, row:%d])",
		signup_list_handle, old_handle.id, old_handle.row);

	stat=XSIGNUP_GetFatalError ();
	if (stat == X_OK){
        lock_stat = XSIGNUP_ReadLock (signup_list_handle);
	}
    if ((lock_stat != X_OK) && (stat == X_OK)){
        stat = lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_FindNextInternal (signup_list_handle,old_handle,pNew_handle);
	}
	if (lock_stat == X_OK){
        lock_stat = XSIGNUP_ReadUnlock (signup_list_handle);
	}
    if ((lock_stat != X_OK) && (stat == X_OK)){
        stat = lock_stat;
	}

	XDEBUG_APIEXIT_3(0u, "(XSTATUS:%d) _out_:(XSIGNUP_HANDLE*:[id:%d, row:%d])", stat, pNew_handle->id, pNew_handle->row);
	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetFilterId ( _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                      _in_ XULONG val)
{
    XSTATUS stat=X_OK;
    XSTATUS lock_stat=X_ERROR;

   	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		lock_stat=XSIGNUP_WriteLock (signup_list_handle);
    }
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
	    stat=XSIGNUP_DB_SetFilterData (signup_list_handle,val);
	}
	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_WriteUnlock(signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetFilterId ( _in_  XSIGNUP_LIST_HANDLE  signup_list_handle,
	_out_ XULONG *pVal )
{
    XSTATUS stat=X_OK;
    XSTATUS lock_stat=X_ERROR;

   	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		lock_stat=XSIGNUP_WriteLock (signup_list_handle);
    }
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
	    stat=XSIGNUP_DB_GetFilterData (signup_list_handle,pVal);
	}
	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_WriteUnlock(signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}


    return stat;

}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetPropString (
_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,
_in_ E_XSIGNUP_PROP			prop,
_in_ XSTRING					str
)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SetPropString)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;
	XBOOL is_temp=XFALSE;

	TRACEMSG("");
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropStringInternal (signup_list_handle,signup_handle,prop,str);
	}
	/*commit-clever refresh indexes*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TEMP,&is_temp);
	}
	if ((stat==X_OK)&&(is_temp==XFALSE)){
		stat=XSIGNUP_CommitItem (signup_list_handle,signup_handle);
	}

	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_WriteUnlock(signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropString (
_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,
_in_ E_XSIGNUP_PROP				prop,
_out_ XSTRING					str
)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_GetPropString)
    XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;
#ifdef XPUSH_CONFIG_MOR_FAMILY
        XUCHAR       prop_crid[CRID_BUF_DB_SIZE];
#endif

	TRACEMSG("");
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
#ifdef XPUSH_CONFIG_MOR_FAMILY
/* CQ 966070 :Mismatch is crid buffer size exposed to engineby <Nitint(1/08/11)>*/
	if ((stat==X_OK)&&(prop == E_XSIGNUP_PROP_CRID))
    {
	   	memset(prop_crid,'\0',sizeof(prop_crid));
		stat=XSIGNUP_GetPropStringInternal (signup_list_handle,signup_handle,prop,prop_crid);
		if (stat==X_OK)
		{
		   strncpy((char*)str,(char*)prop_crid,XPUSH_CRID_BUF_SIZE);
		   str[XPUSH_CRID_BUF_SIZE-1]='\0';
		}
	 }
	else /* prop != E_XSIGNUP_PROP_CRID OR stat != X_OK*/
	{
#endif

	if (stat==X_OK){
		stat=XSIGNUP_GetPropStringInternal (signup_list_handle,signup_handle,prop,str);
	}
#ifdef XPUSH_CONFIG_MOR_FAMILY
	}	/* else */
#endif
	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}

	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_4(0u, "[%d,%d]prop:%d,stat:0x%x\n",signup_handle.id,signup_handle.row,prop,stat);
	}
	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetPropData (_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
									 _in_ XSIGNUP_HANDLE		signup_handle,
									 _in_ E_XSIGNUP_PROP		prop,
									 _in_ XDATA					*val)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_SetPropData)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;
	XBOOL is_temp=XFALSE;

	XDEBUG_APIENTER_4(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XSIGNUP_HANDLE:[id:%d, row:%d], E_XSIGNUP_PROP:%d, XDATA*:-)",
							signup_list_handle, signup_handle.id, signup_handle.row, prop);
	TRACEMSG("");
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropDataInternal (signup_list_handle,signup_handle,prop,val);
	}
	/*commit-clever refresh indexes*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TEMP,&is_temp);
	}
	if ((stat==X_OK)&&(is_temp==XFALSE)){
		stat=XSIGNUP_CommitItem (signup_list_handle,signup_handle);
	}

	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropData (_in_  XSIGNUP_LIST_HANDLE	signup_list_handle,
									 _in_  XSIGNUP_HANDLE		signup_handle,
									 _in_  E_XSIGNUP_PROP		prop,
									 _out_ XDATA				*pVal)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_GetPropData)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;

	XDEBUG_APIENTER_4(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XSIGNUP_HANDLE:[id:%d, row:%d], E_XSIGNUP_PROP:%d)",
							signup_list_handle, signup_handle.id, signup_handle.row, prop);
	TRACEMSG("");
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropDataInternal (signup_list_handle,signup_handle,prop,pVal);
	}
	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_4(0u, "[%d,%d]prop:%d,stat:0x%x\n",signup_handle.id,signup_handle.row,prop,stat);
	}
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d) _out_:(XDATA*:[-])", stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetPropNumber (_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
									   _in_ XSIGNUP_HANDLE		signup_handle,
									   _in_ E_XSIGNUP_PROP		prop,
									   _in_ XULONG				num)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_SetPropNumber)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;
	XBOOL is_temp=XFALSE;

	XDEBUG_APIENTER_5(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XSIGNUP_HANDLE:[id:%d, row:%d], E_XSIGNUP_PROP:%d, XULONG:%d)",
							signup_list_handle, signup_handle.id, signup_handle.row, prop, num);
	TRACEMSG("");
	stat=XSIGNUP_GetFatalError ();


	if (stat==X_OK){
		lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,prop,num);
	}
	/*commit-clever refresh indexes*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TEMP,&is_temp);
	}
	if ((stat==X_OK)&&(is_temp==XFALSE)){
		stat=XSIGNUP_CommitItem (signup_list_handle,signup_handle);
	}

	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropNumber (_in_  XSIGNUP_LIST_HANDLE	signup_list_handle,
									   _in_  XSIGNUP_HANDLE			signup_handle,
									   _in_  E_XSIGNUP_PROP			prop,
									   _out_ XULONG					*pNum)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_GetPropNumber)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;

	XDEBUG_APIENTER_4(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XSIGNUP_HANDLE:[id:%d, row:%d], E_XSIGNUP_PROP:%d)",
							signup_list_handle, signup_handle.id, signup_handle.row, prop);
	TRACEMSG("");
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,prop,pNum);
	}
	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_4(0u, "[%d,%d]prop:%d,stat:0x%x\n",signup_handle.id,signup_handle.row,prop,stat);
	}
	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(XULONG*:%d)", stat, *pNum);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetPropBool (_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
									 _in_ XSIGNUP_HANDLE		signup_handle,
									 _in_ E_XSIGNUP_PROP		prop,
									 _in_ XBOOL					val)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_SetPropBool)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;
	XBOOL is_temp=XFALSE;

	XDEBUG_APIENTER_5(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XSIGNUP_HANDLE:[id:%d, row:%d], E_XSIGNUP_PROP:%d, XBOOL:%d)",
							signup_list_handle, signup_handle.id, signup_handle.row, prop, val);
	TRACEMSG("");

	stat=XSIGNUP_GetFatalError ();
	if (stat==X_OK){
		lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,prop,val);
	}
	/*commit-clever refresh indexes*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TEMP,&is_temp);
	}
	if ((stat==X_OK)&&(is_temp==XFALSE)){
		stat=XSIGNUP_CommitItem (signup_list_handle,signup_handle);
	}
	if (stat==X_OK){
		lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropBool (_in_  XSIGNUP_LIST_HANDLE	signup_list_handle,
									 _in_  XSIGNUP_HANDLE		signup_handle,
									 _in_  E_XSIGNUP_PROP		prop,
									 _out_ XBOOL				*pVal)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_GetPropBool)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;

	XDEBUG_APIENTER_4(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XSIGNUP_HANDLE:[id:%d, row:%d], E_XSIGNUP_PROP:%d)",
							signup_list_handle, signup_handle.id, signup_handle.row, prop);
	TRACEMSG("");
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,prop,pVal);
	}
	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_4(0u, "[%d,%d]prop:%d,stat:0x%x\n",signup_handle.id,signup_handle.row,prop,stat);
	}
	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(XBOOL*:%d)", stat, *pVal);
	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_IsPropInitilized(_in_  XSIGNUP_LIST_HANDLE	signup_list_handle,
										 _in_  XSIGNUP_HANDLE		signup_handle,
										 _in_  E_XSIGNUP_PROP		prop_num,
										 _out_ XBOOL				*pVal)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_IsPropInitilized)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;

	XDEBUG_APIENTER_4(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XSIGNUP_HANDLE:[id:%d, row:%d], E_XSIGNUP_PROP:%d)",
							signup_list_handle, signup_handle.id, signup_handle.row, prop_num);
	TRACEMSG("");
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_SetHandle (signup_list_handle,signup_handle);
	}
	if (stat==X_OK){
		stat = XSIGNUP_DB_IsInitialized (signup_list_handle,signup_handle,prop_num,pVal);
	}
	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(XBOOL*:%d)", stat, *pVal);
	return stat;
}

/*****************************************************************************/
/* XSIGNUP deletion */

/*===========================================================================*/
/* [SY@NDS, 30/06/05] Added for SkyLA */
PUBFUNC XSTATUS XSIGNUP_CommitDeleteItem(
            _in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
            _in_ XSIGNUP_HANDLE			signup_handle)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_CommitDeleteItem)
	XSTATUS stat = X_OK;
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
	XUCHAR crid_buf [CRID_BUF_DB_SIZE];					/*crid for debug-need to include expiury date*/
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
#ifndef XTVSER_CONFIG_XPUSH_ON
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", W_XSIGNUP_NOT_READY_YET);
	return (W_XSIGNUP_NOT_READY_YET);
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/

	XDEBUG_APIENTER_3(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XSIGNUP_HANDLE:[id:%d, row:%d])",
							signup_list_handle, signup_handle.id, signup_handle.row);
	if (stat==X_OK){
		if (signup_list_handle == XSIGNUP_LIST_ILLEGAL){
			stat=E_XSIGNUP_INVALID_LIST;
		}
	}
	if (stat==X_OK){
		stat = XSIGNUP_CommitDeleteItemInternal(signup_list_handle, signup_handle,
											   E_XSIGNUP_DELETE_COND_IF_EXPLICIT);
	}

	/* deletion is asynchronous so this call will not have any impact and hence commented out*/
	/*if (stat == X_OK)
	{
		stat = XSIGNUP_UpdateScheduleDepthThreshold(XFALSE update only if needed);
	}*/
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
    if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropString (signup_list_handle,signup_handle,E_XSIGNUP_PROP_CRID,crid_buf);
		/* since debug is limited to 256 bytes, only print first 180 bytes of CRID */

#if (CRID_BUF_DB_SIZE > MAX_CRID_SIZE_FOR_DEBUG)
		crid_buf[MAX_CRID_SIZE_FOR_DEBUG-1]='\0';
#else /*(CRID_BUF_DB_SIZE > MAX_CRID_SIZE_FOR_DEBUG)*/
			crid_buf[CRID_BUF_DB_SIZE-1]='\0';
#endif /*(CRID_BUF_DB_SIZE > MAX_CRID_SIZE_FOR_DEBUG)*/
	}

	MIL_LOG_1(stat,XPUSH_DELETE_CRID__CRID_s,crid_buf);
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}
/* -- End of change -- */


/*---------------------------------------------------------------------------*/
/* [SY@NDS, 30/06/05] Added for SkyLA */
PRVFUNC XSTATUS XSIGNUP_CommitDeleteItemInternal(
            _in_ XSIGNUP_LIST_HANDLE      signup_list_handle,
            _in_ XSIGNUP_HANDLE			  signup_handle,
			_in_ E_XSIGNUP_DEL_COND		  cond)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_CommitDeleteItemInternal)
	XSTATUS stat=X_OK;						/*function status*/
	XSTATUS lock_stat=X_ERROR;				/*lock status*/
	XSTATUS cridres_stat=X_OK;				/*cridres status*/
   	XBOOL   is_temp=XFALSE;
	XULONG del_action = E_XSIGNUP_DELETION_ACTION_NONE;
#ifdef XTVSER_FEATURE_XADS
	F_XBOOKING_TYPE type=(F_XBOOKING_TYPE) 0;
	XSIGNUP_OBJ* this;
#endif
	/* [SY@NDS, 30/06/05] Added for SkyLA */

#ifdef XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER
	XULONG	temp_long;
	F_XSIGNUP_DELETION_FLAGS deletion_flags = F_XSIGNUP_DELETION_FLAGS_NONE;
#endif /*XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER*/

	/* -- End of change -- */
#if defined(XTVSER_FEATURE_EMD_SUPPORT) && defined(XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT)
    XULONG trans_signup_flags = 0;
    XULONG trans_signup_count = 0;
    XSIGNUP_ID trans_signup_id = XSIGNUP_ILLEGAL_ID;
    int i = 0;
#endif
	TRACEMSG("");
#ifdef XTVSER_FEATURE_XADS
	this = XSIGNUP_GetThis ();
#endif
	stat=XSIGNUP_GetFatalError ();

	/* [SY@NDS, 30/06/05] Added for SkyLA */

#ifdef XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER
	/* Verify that signup has not been already deleted implicitly due to expiry date.
	If so, and the deletion action was expilcitly invoked, do NOT process deletion action and
	only set the DELETION_FLAG to EXPLICIT*/

	/* Get Deletion flags */
	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropNumber(signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_SIGNUP_DELETION_FLAGS,&temp_long);
	}
	if (stat == X_OK)
	{
		deletion_flags = (F_XSIGNUP_DELETION_FLAGS)temp_long;
	}

	if (stat == X_OK)
	{
		/* Check for deletion reason */
		switch (cond)
		{
	#ifdef XTVSER_FEATURE_NETWORK_QUOTA_REMOVAL	/*Refer CQ 990281*/
		case E_XSIGNUP_DELETE_COND_IF_NW_QUOTA:
			/*Set delection action to delete all the recorded, booked entries in catalog*/
			stat = XSIGNUP_SetPropNumber(signup_list_handle,signup_handle, E_XSIGNUP_PROP_DELETION_ACTION, E_XSIGNUP_DELETION_ACTION_ALL);
	#endif
		/* Set deletion flag to EXPLICIT. If signup has already been deleted - do Not
		   perform deletion process */
		case E_XSIGNUP_DELETE_COND_IF_ALL:
		case E_XSIGNUP_DELETE_COND_IF_TEMP:
		case E_XSIGNUP_DELETE_COND_IF_EXPLICIT:
			if (stat == X_OK) {
				stat = XSIGNUP_SetPropNumber(signup_list_handle,signup_handle,
												  E_XSIGNUP_PACK_PROP_SIGNUP_DELETION_FLAGS,
												  (F_XSIGNUP_DELETION_FLAGS)F_XSIGNUP_DELETION_FLAGS_EXPLICIT);
			}
			if (stat == X_OK)
			{
				if (deletion_flags & F_XSIGNUP_DELETION_FLAGS_IMPLICIT)
			{
				stat = W_XSIGNUP_ALREADY_DELETED;
				XDEBUG_LOW_REPORT_2(0u, "Trying to explicitly delete an expired signup [%d,%d]. Deletion action will not be processed\n",signup_handle.id, signup_handle.row);
			}
			/* We do not assign stat to ALREADY_DELETED in case of explicit deletion since
			 * the deletion action can be performed only once for each explicitly deleted
			 * signup*/
			else
			{
				XDEBUG_LOW_REPORT_2(0u, "signup [%d,%d] is deleted explicitly\n",signup_handle.id,signup_handle.row);
			}
			}
			break;
		/* If signup has not been deleted EXPLICITLY, set the deletion flag to IMPLICIT
		   as signup is deleted due to expiry reason */
		case E_XSIGNUP_DELETE_COND_IF_EXPIRED:
			if (!(deletion_flags | F_XSIGNUP_DELETION_FLAGS_NONE)) /* signup has not been deleted yet (implicitly or explicitly)*/
			{
				stat = XSIGNUP_SetPropNumber(signup_list_handle,signup_handle,
													  E_XSIGNUP_PACK_PROP_SIGNUP_DELETION_FLAGS,
													  (F_XSIGNUP_DELETION_FLAGS)F_XSIGNUP_DELETION_FLAGS_IMPLICIT);
				XDEBUG_LOW_REPORT_2(0u, "signup [%d,%d] is being deleted due to expiry reason\n",signup_handle.id,signup_handle.row);
			}
			else
			{
				stat = W_XSIGNUP_ALREADY_DELETED;
				XDEBUG_LOW_REPORT_2(0u, "signup [%d,%d] was already deleted explicitly\n",signup_list_handle,signup_handle);
			}
			break;
		default:
			break;
		}
	}

#endif /*XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER*/

	/* -- End of change -- */

	if (stat==X_OK){
		lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_DebugEntry (signup_list_handle,signup_handle,XSIGNUP_DELETE_DEBUG_ID);
	}

	#ifdef XTVSER_FEATURE_XADS
	if (stat==X_OK){
	stat=XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,E_XSIGNUP_PROP_TYPE,(XULONG *)&type);
	}
	if( (stat == X_OK)&&(type & F_XBOOKING_TYPE_XADS) ){
	    if(this->removed_signup_cb != XNULL){
	        this->removed_signup_cb(signup_handle);
	    }
	}
	#endif
	if (stat==X_OK){
		stat=XSIGNUP_deletePrograms (signup_list_handle,signup_handle);
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_DELETION_ACTION,(XULONG *)&del_action);
	}
	if((stat == X_OK) && (E_XSIGNUP_DELETION_ACTION_RECORDED_ONLY != del_action) &&
	(E_XSIGNUP_DELETION_ACTION_BOOKED_BUT_SIGNUP!= del_action)){

#if defined(XTVSER_FEATURE_EMD_SUPPORT) && defined(XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT)
    /*
     * In case of delete series, also mark all the associated transcode series to be deleted
     */
    if(stat == X_OK)
    {
        stat = TRANSSIGNUP_GetTranscodeSignupCountForSourceSignup(signup_handle.id,&trans_signup_count);
        XDEBUG_LOW_REPORT_2(0u, "TRANSSIGNUP_GetTranscodeSignupCountForSourceSignup returned stat:%d, trans_signup_count:%lu\n",stat,trans_signup_count);
    }
    if((stat == X_OK) && (trans_signup_count>0))
    {
        for(i=0;(stat == X_OK) && (i<trans_signup_count);i++)
        {
            XDEBUG_LOW_REPORT_1(0u, "i = %d\n",i);
            stat = TRANSSIGNUP_GetTranscodeSignupFromSourceSignup(signup_handle.id,i,&trans_signup_id);
            XDEBUG_LOW_REPORT_2(0u, "trans_signup_id = %lu stat = %d\n",trans_signup_id,stat);
            if((stat == X_OK) && (trans_signup_id != XSIGNUP_ILLEGAL_ID))
            {
                stat = TRANSSIGNUP_GetPropNumInternal(trans_signup_id,
                    EMD_TRANS_SIGNUP_PROP_FLAGS, (XULONG *)(&trans_signup_flags));
            }
            if (stat == X_OK)
            {
                trans_signup_flags = DBP_SERIES_TRANSCODE_FLAGS_PRO_DELETE;
                stat = TRANSSIGNUP_UpdateNumProperty(trans_signup_id,
                EMD_TRANS_SIGNUP_PROP_FLAGS, trans_signup_flags);
                XDEBUG_LOW_REPORT_2(0u, "flag :%lu, stat[%d] \n",
                trans_signup_flags,stat);
            }
        }
    }
#endif
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_DELETED,XTRUE);
	}
	if (stat==X_OK){
		stat=XPUSHCRDFSM_HandleEvent (signup_list_handle,signup_handle,E_XPUSHCRDFSM_EVENT_DEL,(XSTRING)"CommitDeleteItem",&cridres_stat);
	}
	if (stat==X_OK){
		//stat=XSIGNUP_CheckDelete (signup_list_handle,signup_handle,"CommitDeleteItem");
	}

	/* [SY@NDS, 30/06/05] Added for SkyLA */
#ifdef XPUSH_CONFIG_ARCHIVE_EXPIRED_CRIDS
	/* As expired signups must remain in the signup database as far as they still have
	 * events related to them - archive the old crid's value, so that this value will 	be
	 * available for reuse */
	if ( (stat == X_OK) && (cond == E_XSIGNUP_DELETE_COND_IF_EXPIRED) )
	{
		stat = XSIGNUP_ArchiveCrid(signup_list_handle,signup_handle);
	}
#endif /*XPUSH_CONFIG_ARCHIVE_EXPIRED_CRIDS*/
	/* -- End of  sky LA customization -- */

	/*commit-clever refresh indexes*/
	if (stat==X_OK){
		stat=XSIGNUP_CommitItem (signup_list_handle,signup_handle);
	}
	}
	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}

    if(stat == X_OK)
    {
        stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TEMP,&is_temp);
    }

    if((stat ==  X_OK) && (is_temp == XFALSE) &&
       (E_XSIGNUP_DELETION_ACTION_RECORDED_ONLY != del_action) &&
       (E_XSIGNUP_DELETION_ACTION_BOOKED_BUT_SIGNUP!= del_action))
    {
       stat=XCLIENT_NotifyEvent(E_XPUSH_NOTIFY_DELETED,
                                 signup_handle.id,
                                 0,
                                 XCLIENT_ILLEGAL_ID );
       if(stat != X_OK)
       {
         XDEBUG_LOW_REPORT_1(0u, "Xclient Notification Failed status = %d\n",stat);
       }
    }

/* [SY@NDS, 30/06/05] Added for SkyLA */
#ifdef XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER
	if (stat == W_XSIGNUP_ALREADY_DELETED)
	{
		stat = X_OK;
	}
#endif /* XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER */
/* -- End of change -- */

	return stat;
}

/*---------------------------------------------------------------------------*/
/* [SY@NDS, 30/06/05] Added for SkyLA */
#ifdef XPUSH_CONFIG_ARCHIVE_EXPIRED_CRIDS
PRVFUNC XSTATUS XSIGNUP_ArchiveCrid (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									 _in_ XSIGNUP_HANDLE signup_handle)
/*!<
\Description: concatenate signup expiration date to the crid and update this value,
              as the new crid for this signup in the signup database.
\Parameters:
	\- signup_list_handle :
	\- signup_handle :
	\- signup_exp :
\Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(XSIGNUP_ArchiveCrid)
	XSTATUS		xstatus	= X_OK;
	XTIME		signup_exp = {0,0}; /* signup expiration time */
	XUCHAR		signup_exp_str [EXPIRY_DATE_SIZE+1];
	/* MF@NDS 30/08/2005 changed because the property of crid in db is longer then the crid
	 * size as it is retrieved from the headend.
	 * Therefore we have to copy the string from the db, and then truncate it to the size of
	 * crid. It shouldn't be a problem, since ArchiveCrid doesn't relate to already
	 * concatenated crids */
	XUCHAR		crid_buf [CRID_BUF_DB_SIZE];
	XPUSH_CRID  old_crid; /* crid's value before concatenation for debugging */

	/* get signup's expiration time */
	if (xstatus == X_OK)
	{
		xstatus = XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,
												 E_XSIGNUP_PROP_EXPIRE_TIME,
												 (XULONG *)&signup_exp.time);
	}

	/* convert XTIME to STRING */
	signup_exp_str[0]= '\0';
	sprintf((char*)signup_exp_str,"%u",(unsigned int)(signup_exp.time));

	/* concatenate crid and expiration time and set the result as the new crid value */
	if (xstatus == X_OK)
	{
		xstatus = XSIGNUP_GetPropCridInternal(signup_list_handle,signup_handle,	&old_crid);
	}
	if (xstatus == X_OK)
	{
		/*MF@NDS here we have to set the buffer and not a crid,
		since the crid doesn't contain the added bytes for expiry
	*/


		strncpy((char*)crid_buf,(char*)old_crid.buf,XPUSH_CRID_BUF_SIZE);
		strncat((char*)crid_buf, (char*)signup_exp_str,EXPIRY_DATE_SIZE);
		crid_buf[CRID_BUF_DB_SIZE-1] = '\0';
		XSIGNUP_SetPropString(signup_list_handle,signup_handle,E_XSIGNUP_PROP_CRID,crid_buf);
#ifdef XPUSH_CONFIG_DEBUG_ON
		XDEBUG_LOW_REPORT_3(0u, "crid [%s] was concatenated to [%s] 0x%x\n",
							old_crid.buf,crid_buf,xstatus);
#endif
	}
	return xstatus;

}
#endif /*XPUSH_CONFIG_ARCHIVE_EXPIRED_CRIDS*/
/* -- End of change -- */

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_ShouldDelete (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									 _in_ XSIGNUP_HANDLE new_handle,
									 _in_ E_XSIGNUP_DEL_COND cond,
									 _out_ XBOOL *pShould_del){
/*!<
  \Description: check if program should be deleted according to the deletion calling function
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC(XSIGNUP_ShouldDelete)
	XSTATUS stat=X_OK;						/*function status*/
	XBOOL is_temp=XFALSE;						/*is program temporary*/
	XTIME current_time = {0,0};				/*current time            */
	XTIME exp_time     = {0,0};				/*expiration time of crids*/
#ifdef XPUSH_CONFIG_DEBUG_ON
	XCHAR current_str [TIME_STR_SIZE];
	XCHAR exp_str [TIME_STR_SIZE];
#endif /*XPUSH_CONFIG_DEBUG_ON*/

#ifdef XTVSER_FEATURE_NETWORK_QUOTA_REMOVAL
	XULONG quota = XQUOTA_ID_ILLEGAL;		/* quota ID of the signup*/
#endif

	if (stat==X_OK){
		switch (cond){
		case E_XSIGNUP_DELETE_COND_IF_ALL:
			*pShould_del=XTRUE;
		break;
		case E_XSIGNUP_DELETE_COND_IF_TEMP:
		/*if temp, needs to be deleted*/
		stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,new_handle,E_XSIGNUP_PACK_PROP_TEMP,&is_temp);
		if ((stat==X_OK)&&(is_temp==XTRUE)){
			*pShould_del=XTRUE;
		}
		break;
		case E_XSIGNUP_DELETE_COND_IF_EXPIRED:
			/*if current time is after expiration  time,
			 *and expiration time isn't XPUSH_CRID_EXPIRE_DATE_NEVER, then crid expired*/
			/*if expiration loop-reqires time*/
		if (stat==X_OK){
			stat=TDATE_GetCurrent (&current_time);
		}

		if (stat !=X_OK){
			XDEBUG_LOW_REPORT_1(0u, "after get current time:0x%x\n",stat);
		}
		if (stat==X_OK){
			exp_time.milli=0;
			exp_time.time=XPUSH_CRID_EXPIRE_DATE_NEVER;
			stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,new_handle,E_XSIGNUP_PROP_EXPIRE_TIME,(XULONG *)&exp_time.time);
		}

		XDEBUG_LOW_REPORT_5(0u, "[%d,%d],current:0x%x,exp:0x%x,0x%x\n",
			new_handle.id,new_handle.row,
			current_time.time,exp_time.time,stat);

		/* [YS@NDS, 04/06/06] CQ 94381, do not add an extra day to CRID expiration. */
		if ((stat==X_OK)&&
			(TDATE_Diff (current_time,exp_time)>0) &&
			(exp_time.time !=XPUSH_CRID_EXPIRE_DATE_NEVER) )
		{
			/*if crid expired, need to delete signup*/
			*pShould_del=XTRUE;
		}

		XDEBUG_LOW_REPORT_2(0u, "should del:%d:0x%x\n",(*pShould_del),stat);

#ifdef XPUSH_CONFIG_DEBUG_ON

		if ((stat==X_OK)&&(*pShould_del==XTRUE)){
			if (stat==X_OK){
				stat=TYPE2STR_Xtime (current_time,(XUCHAR *)current_str);
			}
			XDEBUG_LOW_REPORT_4(0u, "strings-1:%d:current:0x%x,exp:0x%x,0x%x\n",
				(*pShould_del),current_time.time,exp_time.time,stat);

			if (stat==X_OK){
			   stat= TYPE2STR_Xtime (exp_time,(XUCHAR *)exp_str);
			}

			XDEBUG_LOW_REPORT_4(0u, "strings-2:%d:current:0x%x,exp:0x%x,0x%x\n",
				(*pShould_del),current_time.time,exp_time.time,stat);

			if (stat==X_OK){
				XDEBUG_HIGH_REPORT_4(0u, "EXPIRED:<%d,%d> current<%15s> exp<%15s>\n",
			    new_handle.id,new_handle.row,current_str,exp_str);
			}
			else {
				XDEBUG_LOW_REPORT_2(0u, "%d:ERROR:0x%x\n",(*pShould_del),stat);
				/*set stat to ok because we don't won't debug error to ruin
				box work*/
				stat=X_OK;
			}
		}
#endif /*XPUSH_CONFIG_DEBUG_ON*/
		break;
#ifdef XTVSER_FEATURE_NETWORK_QUOTA_REMOVAL		/*Refer CQ 990281*/
		case E_XSIGNUP_DELETE_COND_IF_NW_QUOTA:
			/*Delete the signup if it is present in network quota*/
			stat = XSIGNUP_GetPropNumberInternal (signup_list_handle,new_handle,E_XSIGNUP_PROP_DISK_QUOTA,&quota);
			if ((stat == X_OK) && (quota == XQUOTA_ID_NETWORK)) {
					*pShould_del = XTRUE;
			}
		break;
#endif
		default:
			*pShould_del=XFALSE;
		break;
		}/*switch */
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_DeleteByCond (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,_in_ E_XSIGNUP_DEL_COND cond){
/*!<
  \Description: delete signups according to condition
  \Parameters:
  \signup_list_handle-signup db
  \cond-condition for delition
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XSIGNUP_DeleteByCond)
	XSTATUS stat=X_OK;						/*function status*/
	XSTATUS lock_stat=X_ERROR;				/*lock status*/
	XSTATUS stat_del=X_OK;					/*deletion status*/
	XBOOL is_del=XFALSE;					/*should entry be deleted*/
	XSIGNUP_HANDLE new_handle;				/*for iteration*/
	XSIGNUP_HANDLE old_handle;				/*for iteration*/

	TRACEMSG("");

	stat=XSIGNUP_GetFatalError ();

	/*first-out of loop -can be locked*/
	if (stat==X_OK){
		stat=XSIGNUP_FindFirst(signup_list_handle,&new_handle);
	}
	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_1(0u, "after first handle:0x%x\n",stat);
	}
	/*loop: each time we do write lock, check if handle is valid,
	and if so, check if needs to be deleted.
	after wards, skip to next handle and delete if needed*/
	while (stat==X_OK){
		is_del=XFALSE;
		/*lock on every iteration*/
		if (stat==X_OK){
			lock_stat=XSIGNUP_WriteLock (signup_list_handle);
		}
		if ((lock_stat!=X_OK)&&(stat==X_OK)){
			stat=lock_stat;
		}
		if (stat==X_OK){
			stat=XSIGNUP_DB_SetHandle (signup_list_handle,new_handle);
		}
		if (stat !=X_OK){
			XDEBUG_LOW_REPORT_1(0u, "after set handle:0x%x\n",stat);
		}
		/*check if needs to be deleted by condition*/
		if (stat==X_OK){
			stat=XSIGNUP_ShouldDelete (signup_list_handle,new_handle,cond,&is_del);
		}/*before switch*/
		if (stat !=X_OK){
			XDEBUG_LOW_REPORT_1(0u, "after should del:0x%x\n",stat);
		}
		/*if handle was invalid- skip, no need to delete*/
		if (stat==E_XSIGNUP_INVALID_HANDLE){
			XDEBUG_LOW_REPORT_3(0u, "signup [%d,%d]-del loop stopped,0x%x\n",new_handle.id,new_handle.row,stat);
		}
		/*find next*/
		if (stat==X_OK){
			old_handle=new_handle;
			stat=XSIGNUP_FindNextInternal (signup_list_handle,old_handle,&new_handle);
		}
		/*if signup should be deleted
		stat del needs to check deletion- if we use stat ,
		then we will never get to the end of the loop as we will override it*/
		if ((is_del==XTRUE)&&((stat==X_OK)|| (stat==W_XSIGNUP_NO_ITEM))){
/* [SY@NDS, 30/06/05] sky LA customization */
			stat_del=XSIGNUP_CommitDeleteItemInternal (signup_list_handle,old_handle,cond);
/* -- End of change -- */
			is_del=XFALSE;
			if (stat_del !=X_OK){
				XDEBUG_ERROR_2(0u, "ERROR:id:%d,stat:0x%x\n",old_handle.id,stat_del);
				stat_del=X_OK;
			}
		}
		/*unlock before loop iteration*/
		if (lock_stat==X_OK){
			lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
		}
		if ((lock_stat!=X_OK)&&(stat==X_OK)){
			stat=lock_stat;
		}
	}/*end of loop*/
	if (stat==W_XSIGNUP_NO_ITEM){
		stat=X_OK;
	}
	return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_CheckDeleteLoop (_in_ XSIGNUP_LIST_HANDLE signup_list_handle){
/*!<
  \Description: delete signups according to condition
  \Parameters:
  \signup_list_handle-signup db
  \cond-condition for delition
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XSIGNUP_CheckDeleteLoop)
	XSTATUS stat=X_OK;						/*function status*/
	XSTATUS lock_stat=X_ERROR;				/*lock status*/
	XSTATUS stat_del=X_OK;					/*deletion status*/
	XSIGNUP_HANDLE new_handle;				/*for iteration*/
	XSIGNUP_HANDLE old_handle;				/*for iteration*/
	int i=0;
	TRACEMSG("");


	stat=XSIGNUP_GetFatalError ();

	/*first-out of loop -can be locked*/
	if (stat==X_OK){
		stat=XSIGNUP_FindFirst(signup_list_handle,&new_handle);
	}
	/*loop: each time we do write lock, check if handle is valid,
	and if so, check if needs to be deleted.
	afterwards, skip to next handle and delete if needed*/
	while (stat==X_OK){
		/*lock on every iteration*/
		if (stat==X_OK){
			lock_stat=XSIGNUP_WriteLock (signup_list_handle);
		}
		if ((lock_stat!=X_OK)&&(stat==X_OK)){
			stat=lock_stat;
		}
		if (stat==X_OK){
			stat=XSIGNUP_DB_SetHandle (signup_list_handle,new_handle);
		}
		/*if handle is wrong , do debug,
		DON'T DO BREAK AS YOU MUST UNLOCK*/
		if (stat==E_XSIGNUP_INVALID_HANDLE){
			XDEBUG_LOW_REPORT_3(0u, "signup [%d,%d]-check del loop stopped,0x%x\n",new_handle.id,new_handle.row,stat);
		}
		/*find next*/
		if (stat==X_OK){
			old_handle=new_handle;
			stat=XSIGNUP_FindNextInternal (signup_list_handle,old_handle,&new_handle);
		}
		/*for every signup , check if needs to be deleted*/
		if ((stat==X_OK)|| (stat==W_XSIGNUP_NO_ITEM)){
			stat_del=XSIGNUP_CheckDelete (signup_list_handle,old_handle,(XSTRING)"CheckDeleteLoop");
			if (stat_del !=X_OK){
				XDEBUG_ERROR_3(0u, "ERROR:[%d,%d]:0x%x\n",old_handle.id,old_handle.row,stat_del);
				stat_del=X_OK;
			}
			i++;
		}
		/*unlock before loop iteration*/
		if (lock_stat==X_OK){
			lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
		}
		if ((lock_stat!=X_OK)&&(stat==X_OK)){
			stat=lock_stat;
		}
	}/*end of loop*/
	if (stat==W_XSIGNUP_NO_ITEM){
		stat=X_OK;
	}

	XDEBUG_LOW_REPORT_2(0u, "num:%d,0x%x\n",i,stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DeleteAll (_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DeleteAll)
	XSTATUS stat=X_OK;

	XDEBUG_APIENTER_1(0u, "(XSIGNUP_LIST_HANDLE:0x%x)",	signup_list_handle);
	TRACEMSG("");

	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		stat=XSIGNUP_DeleteByCond (signup_list_handle,E_XSIGNUP_DELETE_COND_IF_ALL);
	}
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*Refer CQ 990281*/
#ifdef XTVSER_FEATURE_NETWORK_QUOTA_REMOVAL
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_DeleteNetworkQuotaSignups(void) {

	XDEBUG_DEFINE_FUNC(XSIGNUP_DeleteNetworkQuotaSignups)

	XSTATUS stat=X_OK;						/*function status*/
	XSIGNUP_OBJ* this;
	TRACEMSG("");

	this = XSIGNUP_GetThis();

	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		stat=XSIGNUP_DeleteByCond (this->internal_signup_handle,E_XSIGNUP_DELETE_COND_IF_NW_QUOTA);
	}

	return stat;
}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Cleanup(_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_Cleanup)
	XSTATUS stat=X_OK;						/*function status*/

	XDEBUG_APIENTER_1(0u, "(XSIGNUP_LIST_HANDLE:0x%x)",	signup_list_handle);
	TRACEMSG("");

	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		stat=XSIGNUP_DeleteByCond (signup_list_handle,E_XSIGNUP_DELETE_COND_IF_TEMP);
	}

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropertyInfo (
								_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								_in_ E_XSIGNUP_PROP prop_num,
								_out_ XUSHORT *pProp_size,
								_out_ XPROP_TYPE *pProp_type)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_GetPropertyInfo)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;

	XDEBUG_APIENTER_2(0u, "(XSIGNUP_LIST_HANDLE:0x%x, E_XSIGNUP_PROP:%d)", signup_list_handle, prop_num);

    if (stat == X_OK){
        lock_stat = XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((lock_stat != X_OK) && (stat == X_OK)){
        stat = lock_stat;
	}

    if (stat==X_OK){
		stat=XSIGNUP_DB_GetPropertyInfo (signup_list_handle,prop_num,pProp_size,pProp_type);
	}
    /*unlock catalog*/

    if (lock_stat == X_OK){
        lock_stat = XSIGNUP_ReadUnlock (signup_list_handle);
	}
    if ((lock_stat != X_OK) && (stat == X_OK)){
        stat = lock_stat;
	}

	XDEBUG_APIEXIT_3(0u, "(XSTATUS:%d) _out_:(XUSHORT*:%d, XPROP_TYPE*:%d)", stat, *pProp_size, *pProp_type);
	return stat;
}

#ifdef XPUSH_CONFIG_RECORD_EXTENSIONS
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_PropagateRecExtProperty (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										  _in_ XSIGNUP_HANDLE signup_handle,
										   _in_ XCATHANDLE cat_handle,
										   _in_ XPROGHANDLE prog_handle,
										   _in_ E_XSIGNUP_PROP prop){
/*!<
  \Description:
  \Parameters:
      \- signup_list_handle :
      \- signup_handle :
      \- cat_handle :
      \- prog_handle :
      \- prop :
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XSIGNUP_PropagateRecExtProperty)
	XSTATUS stat = X_OK;
	XEVENT_STATUS ev_status;
	XULONG rec_ext	   = 0;
	XULONG old_rec_ext = 0;
	/*check event status*/
	if(stat==X_OK){
	    stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&ev_status);
	}
	if (stat==X_OK){
		switch (prop){
		/*record extenstion-set on all programs*/
			case E_XSIGNUP_PROP_START_EXT:
				if ((ev_status==E_XEVENT_STAT_RECORD)||(ev_status==E_XEVENT_STAT_REMIND)){
					stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_START_EXT,&rec_ext);
					if (stat==X_OK){
						stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME_EXTENSION,&old_rec_ext);
					}
					if ((stat == X_OK) && (rec_ext != old_rec_ext))
					{
						stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME_EXTENSION,rec_ext);
					}
					XDEBUG_LOW_REPORT_5(0u, "%d,[%d,%d]start:%d,0x%x\n",prog_handle,signup_handle.id,signup_handle.row,rec_ext,stat);
				}
			break;
			case E_XSIGNUP_PROP_END_EXT:
				if ((ev_status==E_XEVENT_STAT_RECORD)||(ev_status==E_XEVENT_STAT_REMIND)){
					stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_END_EXT,&rec_ext);
					if (stat==X_OK){
						stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_END_TIME_EXTENSION,&old_rec_ext);
					}
					if ((stat==X_OK) && (rec_ext != old_rec_ext))
					{
						stat = XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_END_TIME_EXTENSION,rec_ext);
					}
					XDEBUG_LOW_REPORT_5(0u, "%d,[%d,%d]end:%d,0x%x\n",prog_handle,signup_handle.id,signup_handle.row,rec_ext,stat);
				}
			break;
		}/*switch*/
	}/*stat*/
	return stat;
}
#endif
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_PropagateSaveProperty (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											_in_ XSIGNUP_HANDLE signup_handle,
											_in_ XCATHANDLE cat_handle,
											_in_ XPROGHANDLE prog_handle
										   ){
/*!<
  \Description:
  \Parameters:
      \- signup_list_handle :
      \- signup_handle :
      \- cat_handle :
      \- prog_handle :
      \-  :
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XSIGNUP_PropagateSaveProperty)

	XSTATUS stat=X_OK;
	XEVENT_STATUS ev_status;
	XULONG temp_long=0;
	XBOOL is_keep=XFALSE;					/*is content is keep*/
	E_XSIGNUP_BOOKING_SAVE save;			/*xsignup booking save*/

	/*check event status*/
	if(stat==X_OK){
	    stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&ev_status);
	}
	/*check event keep status*/
	if (stat==X_OK){
		stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,&is_keep);
	}
	/*check signup save property value*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_SAVE,&temp_long);
		if (stat==X_OK){
			save=(E_XSIGNUP_BOOKING_SAVE)temp_long;
		}
	}
	/*check ev stat and save*/
	/* MSCQ1272745: Locking a series locks only episodes listed in booked tab and not the recorded episode*/
	if (stat==X_OK){
		if ((ev_status==E_XEVENT_STAT_RECORD)||(ev_status==E_XEVENT_STAT_REMIND)
			||(ev_status==E_XEVENT_STAT_RECORDING)||(ev_status==E_XEVENT_STAT_PARTIAL_RECORDING)
			||(ev_status==E_XEVENT_STAT_RECORDED)||(ev_status==E_XEVENT_STAT_PARTIAL_RECORDED)
		   ){
			if (save==E_XSIGNUP_BOOKING_SAVE_TILL_USER_DELETE){
			 stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,XTRUE);
			}
			else if (save==E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL){
			 stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,XFALSE);
			}
		}
		XDEBUG_LOW_REPORT_5(0u, "%d,[%d,%d]save:%d,0x%x\n",prog_handle,signup_handle.id,signup_handle.row,save,stat);
	}
	return stat;
}
/*===========================================================================*/
PRVFUNC XSTATUS XSIGNUP_PropagateSavePropertyEx (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											_in_ XSIGNUP_HANDLE signup_handle,
											_in_ XCATHANDLE cat_handle,
											_in_ XPROGHANDLE prog_handle,
											_in_ XUSHORT typeof_event,
											_in_ XBOOL is_explicit,
											_in_ XBOOL value)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_PropagateSavePropertyEx)
	XSTATUS stat=X_OK;
	XEVENT_STATUS ev_status;
	XULONG temp_long=0;

	E_XSIGNUP_BOOKING_SAVE save;			/*xsignup booking save*/
	XBOOL to_propgate =XFALSE;

	/*check event status*/
	if(stat==X_OK){
	    stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&ev_status);
	}
	/*check event keep status*/

	/*check signup save property value*/
	if ((stat==X_OK)&(is_explicit== XFALSE)){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_SAVE,&temp_long);
		if (stat==X_OK){
			save=(E_XSIGNUP_BOOKING_SAVE)temp_long;
		}
	}

	switch(typeof_event)
	{
	  case F_XSIGNUP_EVENT_TYPE_BOOKED:
	  	if ((ev_status == E_XEVENT_STAT_RECORD)||(ev_status==E_XEVENT_STAT_REMIND))
	  	{
	  	  to_propgate = XTRUE;
	  	}
	  	break;
	  case F_XSIGNUP_EVENT_TYPE_RECORDED:
	  	if ((ev_status==E_XEVENT_STAT_RECORDING)||(ev_status==E_XEVENT_STAT_PARTIAL_RECORDING)
			||(ev_status==E_XEVENT_STAT_RECORDED)||(ev_status==E_XEVENT_STAT_PARTIAL_RECORDED))
	  	{
	  	  to_propgate = XTRUE;
	  	}
	  	break;
      case F_XSIGNUP_EVENT_TYPE_ALL:
        to_propgate = XTRUE;
        break;
	}
	/*check ev stat and save*/

	if((stat==X_OK)&&(to_propgate == XTRUE)){
		 if(is_explicit== XFALSE){
			if (save==E_XSIGNUP_BOOKING_SAVE_TILL_USER_DELETE){
			 stat=XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,XTRUE);
			}
			else if (save==E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL){
			 stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,XFALSE);
			}
		XDEBUG_LOW_REPORT_5(0u, "%d,[%d,%d]save:%d,0x%x\n",prog_handle,signup_handle.id,signup_handle.row,save,stat);
		 }else {
 			 stat=XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,value);
		XDEBUG_LOW_REPORT_3(0u, "Explicit booking %d,save:%d,0x%x\n",prog_handle,value,stat);

		 	}


	}
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_PropagateParentalLockProperty (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											_in_ XSIGNUP_HANDLE signup_handle,
											_in_ XCATHANDLE cat_handle,
											_in_ XPROGHANDLE prog_handle
										   ){
/*!<
  \Description:
  \Parameters:
      \- signup_list_handle :
      \- signup_handle :
      \- cat_handle :
      \- prog_handle :
      \-  :
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XSIGNUP_PropagateParentalLockProperty)

	XSTATUS stat=X_OK;
	XEVENT_STATUS ev_status;
	XBOOL is_parental_lock = XFALSE;/*is parental lock */
	/*check event status*/
	if(stat==X_OK){
	    stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&ev_status);
	}
	/*check event keep status*/

	/*check signup save property value*/

	if (stat==X_OK){
			stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_PARENTAL_LOCK,&is_parental_lock);
		}

	/*check ev stat and save*/
	/* MSCQ1272745: Locking a series locks only episodes listed in booked tab and not the recorded episode*/
	if (stat==X_OK){
		if ((ev_status==E_XEVENT_STAT_RECORD)||(ev_status==E_XEVENT_STAT_REMIND)
			||(ev_status==E_XEVENT_STAT_RECORDING)||(ev_status==E_XEVENT_STAT_PARTIAL_RECORDING)
			||(ev_status==E_XEVENT_STAT_RECORDED)||(ev_status==E_XEVENT_STAT_PARTIAL_RECORDED)
		   ){

			stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_PARENTAL_LOCK,is_parental_lock);
		}
		XDEBUG_LOW_REPORT_5(0u, "%d,[%d,%d]save:%d,0x%x\n",prog_handle,signup_handle.id,signup_handle.row,is_parental_lock,stat);
	}
	return stat;
}
/*===========================================================================*/
PRVFUNC XSTATUS XSIGNUP_PropagateParentalLockPropertyEx(_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											_in_ XSIGNUP_HANDLE signup_handle,
											_in_ XCATHANDLE cat_handle,
											_in_ XPROGHANDLE prog_handle,
											_in_ XUSHORT typeof_event,
											_in_ XBOOL is_explicit,
											_in_ XBOOL value
										   )
{
	/*!<
	  \Description:
	  \Parameters:
		  \- signup_list_handle :
		  \- signup_handle :
		  \- cat_handle :
		  \- prog_handle :
		  \-  :
	  \Returns:
	\*---------------------------------------------------------------------------*/

		XDEBUG_DEFINE_FUNC(XSIGNUP_PropagateParentalLockPropertyEx)

		XSTATUS stat=X_OK;
		XEVENT_STATUS ev_status;
		XBOOL is_parental_lock = XFALSE;/*is parental lock */
		XBOOL to_propgate =XFALSE;
		/*check event status*/
		if(stat==X_OK){
			stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&ev_status);
		}
		/*check event keep status*/

		/*check signup save property value*/
		if ((stat==X_OK)&&((is_explicit== XFALSE))){
			stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_PARENTAL_LOCK,&is_parental_lock);
		}

		if (stat==X_OK){
			switch(typeof_event)
			{
			  case F_XSIGNUP_EVENT_TYPE_BOOKED:
			  	if ((ev_status == E_XEVENT_STAT_RECORD)||(ev_status==E_XEVENT_STAT_REMIND))
			  	{
			  	  to_propgate = XTRUE;
			  	}
			  	break;
			  case F_XSIGNUP_EVENT_TYPE_RECORDED:
			  	if ((ev_status==E_XEVENT_STAT_RECORDING)||(ev_status==E_XEVENT_STAT_PARTIAL_RECORDING)
					||(ev_status==E_XEVENT_STAT_RECORDED)||(ev_status==E_XEVENT_STAT_PARTIAL_RECORDED))
			  	{
			  	  to_propgate = XTRUE;
			  	}
			  	break;
			}
    		 if(to_propgate == XTRUE)
			 {
	              if(is_explicit == XTRUE){
					is_parental_lock = value ;
			    	}
				stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_PARENTAL_LOCK,is_parental_lock);

			 }
			XDEBUG_LOW_REPORT_6(0u, "explicit:[%d] %d,[%d,%d]save:%d,0x%x\n",is_explicit,prog_handle,signup_handle.id,signup_handle.row,is_parental_lock,stat);
		}
		return stat;

}

PUBFUNC XSTATUS XSIGNUP_PropagateProperty (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										   _in_ XCATHANDLE cat_handle,
										   _in_ XSIGNUP_HANDLE signup_handle,
										   _in_ E_XSIGNUP_PROP prop){
	XDEBUG_DEFINE_FUNC(XSIGNUP_PropagateProperty)
	XSTATUS stat=X_OK;
	XSTATUS signup_lock_stat=X_ERROR;
	XSTATUS cat_lock_stat=X_ERROR;
	XPROGHANDLE prog_handle;

	E_XSIGNUP_DELETION_ACTION del_action = E_XSIGNUP_DELETION_ACTION_NONE;		/*what kind of action to do when deletion*/
	XTIME expiry_time  = {0,0};
	XTIME current_time = {0,0};

	XULONG val=0;						/*how many programs needs to be kept*/
	XULONG counter=0;					/*counter to delete programs*/
	XULONG num=0;
	int    i       = 0;
	XSIGNUP_HANDLE temp_handle;
	XEVENT_STATUS ev_status;
	XBOOL to_continue=XTRUE;
	XBOOL is_keep=XFALSE;					/*is content is keep*/
	E_XSIGNUP_BOOKING_SAVE save = E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL;			/*xsignup booking save*/
	XBOOL delete_by_max_content=XFALSE;		/*should contnetn be deleted by max content rules*/
	XULONG temp_long;						/*temp long to get values*/
	XSTATUS change_stat = X_ERROR;
	XBOOL is_playing = XFALSE;
	XSTATUS cridres_stat=X_OK;				/*cridres status*/

/*NA@NDS split the delete of more then XSIGNUP_MAX_DELETE_ITEMS
this is part of CQ59726 fix*/
#ifdef XPUSH_CONFIG_SPLITTING_DELETE
    int number_of_deleted_items=0;
    XSIGNUP_HANDLE_NODE *signup_handle_node;
#endif /*XPUSH_CONFIG_SPLITTING_DELETE*/
/*End of change*/

	XSIGNUP_OBJ* this;

	XDEBUG_APIENTER_5(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XCATHANDLE:%d, XSIGNUP_HANDLE:[id:%d, row:%d], E_XSIGNUP_PROP:%d)",
								signup_list_handle, cat_handle, signup_handle.id, signup_handle.row, prop);
	TRACEMSG("");
	stat=XSIGNUP_GetFatalError ();
	this = XSIGNUP_GetThis ();

	if(prop != E_XSIGNUP_PROP_CRID)
	{
		//stat = X_ERROR;


	/* 4/05/2011:CQ 756476 : KBW -[India] Recent Recordings on TBR are getting deleted when Propertie is set
	incase the property is E_XSIGNUP_PROP_NUM_CONTENT the nuse the internal catalog view instead of the user /EPG given i/p  catalog handle(view)*/
	if(prop==E_XSIGNUP_PROP_NUM_CONTENT)
	{
		cat_handle = this->pvr_xpush_client_handle;
	}


	/*SIGNUP unlock*/
	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	/*lock*/
	if (stat==X_OK){
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}

	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,prop,&val);
	}
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
	MIL_LOG_2(stat,XPUSH_PROPAGATE_PROPERTY__PROPERTY_d_VALUE_d,prop,val);
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
	/*if property is max num and val is maximum , no need to do loop*/
	if ((stat==X_OK)&&(prop==E_XSIGNUP_PROP_NUM_CONTENT)&&(val==MAX_NUM_CONTENT_ALL)){
		to_continue=XFALSE;
	}
	/* [YS@NDS, 07/03/06] Add for CR77 - Remote Editing via CAP */
	else if ((stat == X_OK) && (prop == E_XSIGNUP_PROP_EXPIRE_TIME))
	{
		memset(&expiry_time, '\0', sizeof(XTIME));
		expiry_time.time = val;

		stat = TDATE_GetCurrent(&current_time);
		if (stat == X_OK)
		{
			if ((TDATE_Diff (expiry_time,current_time) > 0 ) ||
				(expiry_time.time == XPUSH_CRID_EXPIRE_DATE_NEVER))
			{
				to_continue = XFALSE;
			}
			else /* signup expiration date is in the past*/
			{
				/*get the deletion action of the signup*/
				stat = XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,
					E_XSIGNUP_PROP_DELETION_ACTION,
					(XULONG *)&temp_long);
				if (stat == X_OK)
				{
					del_action = (E_XSIGNUP_DELETION_ACTION) temp_long;
				}

				XDEBUG_LOW_REPORT_3(0u, "signup [%d,%d] has expired. Delete content according to deletion action %d\n",
					signup_handle.id,signup_handle.row,del_action);
			} /* signup has expired */
		} /* (stat == X_OK) */
	}/*prop is signup expiration date*/
	/* -- End of Change -- */

	/*loop to find all related entries*/
	if (stat==X_OK){
		stat=XCATALOG_GetNumItems (cat_handle,&num);
	}
	if (stat==X_OK){
		counter=0;
		i=(int)num-1;
	}
	XDEBUG_LOW_REPORT_6(0u, "num:%d,[%d,%d],prop:%d,to_cont:%d,0x%x\n",num,signup_handle.id,signup_handle.row,prop,to_continue,stat);

	if (stat ==  X_OK)
		change_stat = CATALOG_SetChangesLoop (XTRUE);
	if ((change_stat != X_OK) && (stat == X_OK))
        stat = change_stat;

	/*loop*/
	while ((stat==X_OK)&&(i>=0)&&(to_continue==XTRUE)){
		stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);
		/*check signup ref*/
		if (stat==X_OK){
			stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&temp_handle);
		}
		if (stat==X_OK){
			stat=XSIGNUP_DB_CheckHandle (signup_handle);
		}
		/*check if event belong to signup*/
		if ((stat==X_OK)&&(XSIGNUP_HandleCmp (temp_handle,signup_handle)==0)){
		/*only few properties are relevant*/
		 	switch (prop){
			/*if change max content, count how many programs we have, if we have more then needed, delete*/

            /* NOTE (currently relevant for DirecTV)
             * Currently Max content does not apply to manuals and this is according to
             * the spec of DTV. Actually this is working due to a chain of bugs in the
             * system (EPGE and XPUSH) and we shall leave it as is, until DTV asks for a CR.
             * In XPUSH code we are using 'scheduled events' filter (which filters our
             * manuals and RB events) when adjusting the max number of events on the disk
             * for a signup, instead of using filter by client, or asking the catalog to
             * provide us a new filter (which filters our only RB).
             * If there is a CR for this, the required change is as follows:
             * 1) Roll forward support: iterate over all manual signups and if the max
             *    content parameter is 5 (currently set by the EPGE) then replace it with
             *    99(all).
             * 2) Change the filter in XSIGNUP_PropagateProparty to 'filter by client'.
             *    (we shall look into it carefully if this does not harm other properties
             *    being taken care in this propagation property...)
             * 3) EPGE set the Max Content Property of manuals as well.
             */
            case E_XSIGNUP_PROP_NUM_CONTENT:
				/*we delete by max num content if:
				save till user delete-every old event
				save till disk full-only if event isn't keep*/
				delete_by_max_content=XFALSE;
				/*check event status*/
				if(stat==X_OK){
					stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&ev_status);
				}
				/*check event keep status*/
				if (stat==X_OK){
					stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,&is_keep);
				}
				/*check signup save property value*/
				if (stat==X_OK){
					stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_SAVE,&temp_long);
					if (stat==X_OK){
						save=(E_XSIGNUP_BOOKING_SAVE)temp_long;
					}
				}
				if (save==E_XSIGNUP_BOOKING_SAVE_TILL_USER_DELETE){
					delete_by_max_content=XTRUE;
				}
				if ((is_keep==XFALSE)&& (save==E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL)){
					delete_by_max_content=XTRUE;
				}
				/*if we need to delete by max num content and event is recording/recorded*/
				if ((delete_by_max_content==XTRUE) &&
				((ev_status==E_XEVENT_STAT_PARTIAL_RECORDED)
                ||(ev_status==E_XEVENT_STAT_PARTIAL_RECORDING)/*Changed by NA@NDS in 11/8/2005 for CQ66042*/
				||(ev_status==E_XEVENT_STAT_RECORDING)
				||(ev_status==E_XEVENT_STAT_RECORDED))){
					if (counter<val){
						counter++;
						XDEBUG_LOW_REPORT_5(0u, "STAY:%d,[%d,%d]%d,0x%x\n",
							prog_handle,signup_handle.id,signup_handle.row,counter,stat);
					}
					else {
						counter++;
						/* workaround to the deletion during playback issue. Currently the catalog
						 * does not support deletion during playback where if in playback then it
						 * shall be deleted only when playback ends. Hence, if the event is in playback,
						 * max content won't delete it. It will get deleted upon end of playback notification.
						 *
						 * Note: there is a known bug with this fix. If we reboot while a program is in playback
						 * and this program was supposed to be deleted when playback ends, it will only be
						 * deleted when next event of the signup starts recording.
						 */
						if(stat==X_OK){
						    stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_PLAYING,&is_playing);
						}
						if(stat==X_OK){
							if (is_playing == XFALSE)
							{
								XDEBUG_LOW_REPORT_5(0u, "DEL:%d,[%d,%d]%d,0x%x\n",
												prog_handle,signup_handle.id,signup_handle.row,counter,stat);
								stat= this->table.del_prog_by_reason_func(cat_handle,prog_handle,E_XSIGNUP_DELETION_REASON_MAX_CONTENT);
							}
							else
							{
									XDEBUG_LOW_REPORT_5(0u, "%d is during playback. Max content deletion will take place at end of playback ends [%d,%d]%d,0x%x\n",
									prog_handle,signup_handle.id,signup_handle.row,counter,stat);
							}
						}
/*NA@NDS split the delete of more then XSIGNUP_MAX_DELETE_ITEMS this is part of CQ59726 fix*/
#ifdef XPUSH_CONFIG_SPLITTING_DELETE
                        number_of_deleted_items++;
                        if(number_of_deleted_items>=XSIGNUP_MAX_DELETE_ITEMS)
                        {
                            to_continue=XFALSE;
                            if (!STATICLIST_IsFull(&signup_remain_delete_handle_list))
	                        {
                                signup_handle_node = STATICLIST_AddLast(&signup_remain_delete_handle_list, 0);
		                        signup_handle_node->signup_handle = signup_handle;
	                        }
                            else
                                XDEBUG_ASSERT_ZERO("THERE IS NO MORE PLACE FOR SIGNUP HANDLES IN signup_remain_delete_handle_list_buffer !");
                        }
#endif /*XPUSH_CONFIG_SPLITTING_DELETE*/
/*End of change*/

					}
				}/*if delete by max is true and status is recording/recorded*/
			break;
#ifdef XPUSH_CONFIG_RECORD_EXTENSIONS
			/*record extenstion-set on all programs*/
			case E_XSIGNUP_PROP_START_EXT:
				stat=XSIGNUP_PropagateRecExtProperty (signup_list_handle,signup_handle,cat_handle,prog_handle,prop);
			break;
			case E_XSIGNUP_PROP_END_EXT:
				stat=XSIGNUP_PropagateRecExtProperty (signup_list_handle,signup_handle,cat_handle,prog_handle,prop);
				break;
#endif /*XPUSH_CONFIG_RECORD_EXTENSIONS*/
			case E_XSIGNUP_PROP_BOOKING_SAVE:
				stat=XSIGNUP_PropagateSaveProperty (signup_list_handle,signup_handle,cat_handle,prog_handle);
			break;
			/* [YS@NDS, 07/03/06] Add for CR77 - Remote Editing via CAP */
			case E_XSIGNUP_PROP_EXPIRE_TIME:
				stat = XSIGNUP_DeleteProgramByPolicy (cat_handle, prog_handle,
					del_action,E_XSIGNUP_DELETION_REASON_VIA_CAP);

			break;
			case E_XSIGNUP_PROP_IS_PARENTAL_LOCK:
				stat = XSIGNUP_PropagateParentalLockProperty(signup_list_handle,signup_handle,cat_handle,prog_handle);
			break;

			/* -- End of Change -- */
			default:
			break;
			}/*end of switch*/
		}/*end of same signup*/
		/*we can't reduce i beneath 0 as its a ulong*/
		if (i==0){
			break;
		}
		else {
			i--;
		}
		if (stat==E_XSIGNUP_INVALID_HANDLE){
			XDEBUG_HIGH_REPORT_1(0u, "not xpush:%d\n",prog_handle);
			stat=X_OK;
		}
	}/*end of loop*/

	if (stat == X_OK)
        stat = CATALOG_ChangeLoopCommit (cat_handle);
    if (change_stat == X_OK)
        change_stat = CATALOG_SetChangesLoop (XFALSE);
    if ((change_stat != X_OK) && (stat == X_OK))
        stat = change_stat;

	/*unlock*/
	if (cat_lock_stat==X_OK){
		cat_lock_stat=XCATALOG_Unlock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}

	/*SIGNUP unlock*/
	if (signup_lock_stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}

		}
	else
	{
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
            stat=XPUSHCRDFSM_HandleEvent (signup_list_handle,signup_handle,E_XPUSHCRDFSM_EVENT_UPDATE,(XSTRING)"CommitDeleteItem",&cridres_stat);
            /**    Handle committing **/

#else
            XDEBUG_HIGH_REPORT_0(0u, "\n CRID string can not be updated\n");
            stat = X_ERROR;
#endif

	}


	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_PropagatePriorities (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										   _in_ XCATHANDLE cat_handle2){

	XDEBUG_DEFINE_FUNC(XSIGNUP_PropagatePriorities)
	XSTATUS stat=X_OK;
	XSIGNUP_HANDLE signup_handle;
	XPROGHANDLE prog_handle;
	XSTATUS signup_lock_stat=X_ERROR;
	XSIGNUP_OBJ* this;
	XCATHANDLE cat_handle;
	XSTATUS cat_lock_stat=X_ERROR;
	XULONG priority     = 0;		/*signup priority*/
	XULONG old_priority = 0;
	XULONG num=0;
	XLONG i=0;
	XBOOL  is_relvant_signup=XFALSE;
#ifdef XPUSH_CONFIG_DEBUG_ON
	XPROGRAM_ID prog_id;
#endif
	XSTATUS change_stat = X_ERROR;

	XDEBUG_APIENTER_2(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XCATHANDLE:%d)", signup_list_handle, cat_handle2);
	TRACEMSG ("");
	this=XSIGNUP_GetThis ();
	stat=XSIGNUP_GetFatalError ();
    /*NA@NDS Changed for CQ62504 5.7.2005 */
	cat_handle=this->pvr_xpush_client_handle;
    /*end of change */

	/*SIGNUP lock*/
	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}

	/*cat lock*/
	if (stat==X_OK){
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	/*loop to find all related entries*/
	if (stat==X_OK){
		i=0;
		stat=XCATALOG_GetNumItems (cat_handle,&num);
	}
	if (stat==X_OK){
		i=(XLONG) num-1;
		XDEBUG_LOW_REPORT_1(0u, "loop from %d to 0\n",i);
	}
	XDEBUG_LOW_REPORT_2(0u, "===num:%d===0x%x\n",num,stat);

	if (stat ==  X_OK)
		change_stat = CATALOG_SetChangesLoop (XTRUE);
	if ((change_stat != X_OK) && (stat == X_OK))
        stat = change_stat;

	/*loop*/
	while ((stat==X_OK)&&(i>=0)){
		signup_handle.id=XSIGNUP_ILLEGAL_ID;
		signup_handle.row=XSIGNUP_ILLEGAL_ROW;
		is_relvant_signup= XTRUE;

		if (stat==X_OK){
			stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);
		}

#ifdef XPUSH_CONFIG_DEBUG_ON
		if (stat==X_OK){
			stat=XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
		}
#endif
		/*check signup ref*/
		if (stat==X_OK){
			stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&signup_handle);
		}
		if (stat==X_OK){
			stat=XSIGNUP_DB_CheckHandle (signup_handle);
		}
#ifdef XPUSH_CONFIG_PRIORITIZER
		/*if signup valid check if in prioritizer*/
		if (stat==X_OK){
			is_relvant_signup=XPUSHFILTER_Prioritizer (signup_list_handle,signup_handle.row);
		}
#else	/*if no prioritizer, should we Propagate?
		MUST THINK !!!!*/
		is_relvant_signup=XFALSE;
#endif /*XPUSH_CONFIG_PRIORITIZER*/

		/*get signup priority and set if , if signup in prioritizer*/
		if ((stat==X_OK)&&(is_relvant_signup==XTRUE)){
			stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_PRIORITY,&priority);
			/*set signup priority in catalog if changed */
#ifdef XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY
			if (stat == X_OK)
			{
                  stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_XPUSH_PRIORITY,&old_priority);
			}
			if( (stat == X_OK) && (priority != old_priority))
			{
			    stat = XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_XPUSH_PRIORITY,priority);
			}
#else /*XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY*/
            if (stat == X_OK)
			{
                   stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PRIORITY,&old_priority);
			}
			if( (stat == X_OK) && (priority != old_priority))
			{
			    stat = XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PRIORITY,priority);
			}
#endif /*XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY*/

#ifdef XPUSH_CONFIG_DEBUG_ON
			XDEBUG_LOW_REPORT_7(0u, "[%d]prog[%d,%d]sign[%d,%d]pri[0x%x]0x%x\n",i,prog_handle,prog_id,signup_handle.id,signup_handle.row,priority,stat);
#endif
		}
		if (stat == E_XSIGNUP_INVALID_HANDLE){
			XDEBUG_HIGH_REPORT_1(0u, "not xpush:%d\n",prog_handle);
			stat=X_OK;
		}
		/*increase i*/
		i--;
	}/*end of loop*/

	if (stat == X_OK)
        stat = CATALOG_ChangeLoopCommit (cat_handle);
    if (change_stat == X_OK)
        change_stat = CATALOG_SetChangesLoop (XFALSE);
    if ((change_stat != X_OK) && (stat == X_OK))
        stat = change_stat;

	/*catalog unlock*/
	if (cat_lock_stat==X_OK){
		cat_lock_stat=XCATALOG_Unlock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	/*SIGNUP lock*/
	if (signup_lock_stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}

	XDEBUG_LOW_REPORT_2(0u, "END:num:%d===0x%x\n",num,stat);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_OverrideBooking (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										   _in_ XCATHANDLE cat_handle2,
										   _in_ XSIGNUP_HANDLE signup_handle,
										   _in_ XPROGHANDLE prog_handle2)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_OverrideBooking)
    XSTATUS stat=X_OK;
	XSIGNUP_OBJ* this;
	XPROGHANDLE prog_handle=XPROGHANDLE_ILLEGAL;
	XPROGRAM_ID prog_id=XPROGRAM_ID_ILLEGAL;
	XCATHANDLE cat_handle;
	XSTATUS signup_lock_stat=X_ERROR;
	XSTATUS cat_lock_stat=X_ERROR;
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	F_XBOOKING_TYPE type=F_XBOOKING_TYPE_UNDEF;
	F_XBOOKING_TYPE signup_type=F_XBOOKING_TYPE_UNDEF;
	XULONG PlannerFlag;
	XULONG signup_PlannerFlag;
#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	XULONG exst_transcode_profiles[MAX_TRANSCODE_PROFILES];
	XULONG profileID = TRANSCODE_PROFILE_ILLEGAL;
	XPROGRAM_ID trans_progIDs[MAX_TRANSCODE_PROFILES];
	XBOOL  is_transcode = XFALSE;
	XDATA data;
	XUSHORT i=0;
	XUSHORT j=0;
	XPROGHANDLE trans_prog_handle = XPROGHANDLE_ILLEGAL;
	XUCHAR ctlg_profileID = 0;
	XCLIENT_ID 	   client_id = XCLIENT_ILLEGAL_ID;
#endif

	XDEBUG_APIENTER_5(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XCATHANDLE:%d, XSIGNUP_HANDLE:[id:%d, row:%d], XPROGHANDLE:%d)",
								signup_list_handle, cat_handle2, signup_handle.id, signup_handle.row, prog_handle2);
	TRACEMSG("");
	this=XSIGNUP_GetThis ();
	stat=XSIGNUP_GetFatalError ();
	cat_handle=this->pvr_cat_handle;

	if (stat==X_OK){
		stat=XCATALOG_GetPropNumber (cat_handle2,prog_handle2,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
	}
	/*read lock db*/
	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	/*lock*/
	if (stat==X_OK){
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	if (stat==X_OK){
		stat=XCATALOG_FindById (cat_handle,&prog_handle,prog_id);
	}
	/*start process*/
	if (stat==X_OK){
		stat=XCATALOG_StartProcess (cat_handle,prog_handle);
	}
	/*copy properties*/
	if (stat==X_OK){
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	/* If the event is already booked as PRIME event , just set the relavant properties like booking type , planner flag etc..*/
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_BOOKING_TYPE,&type);
		if (stat==X_OK){
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_PLANNER_FLAGS,&PlannerFlag);
		}
		XDEBUG_LOW_REPORT_2(0u, "\nXSIGNUP_OverrideBooking : cat entry booking type %x Planner Flag %x \n",type,PlannerFlag);

		if( (stat==X_OK) && ((type & F_XBOOKING_TYPE_CSER)==F_XBOOKING_TYPE_CSER) )
		{
			stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,
				E_XSIGNUP_PROP_TYPE,(XULONG *)&signup_type);
			if (stat==X_OK){
				type = type & (~F_XBOOKING_TYPE_EXPLICIT);
				type = type | signup_type;
				stat = XCATALOG_SetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_BOOKING_TYPE,type);
			}
			if (stat==X_OK){
				stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,
					E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,(XULONG *)&signup_PlannerFlag);
			}
			if (stat==X_OK){
				PlannerFlag = PlannerFlag | signup_PlannerFlag;
				stat = XCATALOG_SetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_PLANNER_FLAGS,PlannerFlag);
			}
			if (stat==X_OK){
				stat=XSIGNUP_SetCatalogSignupHandle (cat_handle,prog_handle,signup_handle);
			}
			XDEBUG_LOW_REPORT_2(0u, "\nXSIGNUP_OverrideBooking : booking type of cat entry modified to %x Planner Flag %x \n",type,PlannerFlag);

		}
		else
#endif
		{
			stat=XPUSHBOOKER_CopyProps (signup_list_handle,signup_handle,cat_handle,prog_handle);
		}
	}
	/*finish process*/
	if (stat==X_OK){
		stat=XCATALOG_FinishProcess (cat_handle,prog_handle,XTRUE);
	}

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	if (stat==X_OK)
	{
		stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_TRANSCODE,&is_transcode);
	}

	if((stat==X_OK) && (XTRUE == is_transcode))
	{
		data.data = (XUCHAR*)exst_transcode_profiles;
		data.length = MAX_TRANSCODE_PROFILES * sizeof(XULONG);
		stat=XSIGNUP_GetPropDataInternal(signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TRANSCODE_PROFILES,&data);

		if(stat == X_OK)
		{
			data.data = (XUCHAR*)trans_progIDs;
			data.length = MAX_TRANSCODE_PROFILES * sizeof(XPROGRAM_ID);
			stat=XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_PROG_IDS,&data);
		}

		for(i=0; (stat == X_OK) && (i<MAX_TRANSCODE_PROFILES) ;i++)
		{
			profileID = exst_transcode_profiles[i];
			if(profileID == TRANSCODE_PROFILE_ILLEGAL)
				continue;

			for(j=0; (stat == X_OK) && (j<MAX_TRANSCODE_PROFILES);j++)
			{
				if(trans_progIDs[j] == XPROGRAM_ID_ILLEGAL)
					continue;

				stat = XCATALOG_FindById(this->transcode_cat_handle,&trans_prog_handle,trans_progIDs[j]);

				if(stat == X_OK)
					stat = XCATALOG_GetPropU8(this->transcode_cat_handle,trans_prog_handle,E_XCATALOG_PROP_TRANSCODE_PROFILE_ID,&ctlg_profileID);

				if(profileID == ctlg_profileID)
					break;
			}

			if ((stat == X_OK) && (j == MAX_TRANSCODE_PROFILES))
			{
				stat = XCATALOG_AddTranscodeItem(this->pvr_xpush_client_handle,prog_id,profileID,&trans_prog_handle);
				XDEBUG_LOW_REPORT_4(0u, "Added Transcode Item for src_progId:%d and profile:%d and trans_prog_handle:%d,stat:0x%x\n",prog_id,profileID,trans_prog_handle,stat);

			}
			else if (stat == X_OK)
			{
				stat = XCATALOG_GetPropNumber(this->transcode_cat_handle,trans_prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID,(XULONG*)&client_id);
				if((stat == X_OK) && (client_id != this->pvr_client_id))
				{
					stat = XCATALOG_SetPropNumber(this->transcode_cat_handle,trans_prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID,this->pvr_client_id);
					XDEBUG_LOW_REPORT_3(0u, "Merged Transcode Item for profile:%d and trans_prog_handle:%d,stat:0x%x\n",profileID,trans_prog_handle,stat);
				}
			}
		}

	}
#endif

	/*unlock*/
	if (cat_lock_stat==X_OK){
		cat_lock_stat=XCATALOG_Unlock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	/*read lock db*/
	if (signup_lock_stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}

	XDEBUG_LOW_REPORT_2(0u, "prog:%d,0x%x\n",prog_handle,stat);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_TrimToDoList(_in_ XULONG max_todo_size)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_TrimToDoList)
	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_1(0u, "(XULONG:%d)", max_todo_size);
#ifdef XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS
	stat = XPUSHBOOKER_MakeSpaceinToDo(max_todo_size);
#endif /* XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS */

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return (stat);
}

/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_ReadLock  (
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_ReadLock)
	XSTATUS stat=X_OK;
	XSIGNUP_OBJ* this;

	TRACEMSG("");
	this=XSIGNUP_GetThis ();
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		stat=XSIGNUP_DB_ReadLock (this->client);
	}
	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_ReadUnlock  (
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle
)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_ReadUnlock)	XSTATUS stat=X_OK;
	XSIGNUP_OBJ* this;

	TRACEMSG("");
	this=XSIGNUP_GetThis ();
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		stat=XSIGNUP_DB_ReadUnlock (this->client);
	}
	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_WriteLock  (_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_WriteLock)
	XSTATUS stat=X_OK;
	XSIGNUP_OBJ* this;

	TRACEMSG("");

	this=XSIGNUP_GetThis ();
	stat=XSIGNUP_GetFatalError ();
	if (stat==X_OK){
		stat=XSIGNUP_DB_WriteLock (this->client);
	}
	return stat;
}
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_WriteUnlock  (
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle
)
{

      XDEBUG_DEFINE_FUNC(XSIGNUP_WriteUnlock)
      XSTATUS stat=X_OK;
	XSIGNUP_OBJ* this;

	TRACEMSG("");

	this=XSIGNUP_GetThis ();
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		stat=XSIGNUP_DB_WriteUnlock (this->client);
	}
	return stat;
}
/*****************************************************************************/
/*Added by NA@NDS 20.6.2005 in order to enable the EPGE to lock and unlock the signup db see CQ1431  */
PUBFUNC XSTATUS XSIGNUP_LockDB (_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_LockDB)
	XSTATUS status;

	XDEBUG_APIENTER_1(0u, "(XSIGNUP_LIST_HANDLE:0x%x)", signup_list_handle);
	status = XSIGNUP_WriteLock(signup_list_handle);

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", status);
    return status;
}
/*****************************************************************************/
/*Added by NA@NDS 20.6.2005 in order to enable the EPGE to lock and unlock the signup db see CQ1431  */
PUBFUNC XSTATUS XSIGNUP_UnlockDB (_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_UnlockDB)
	XSTATUS status;

	XDEBUG_APIENTER_1(0u, "(XSIGNUP_LIST_HANDLE:0x%x)", signup_list_handle);
	status = XSIGNUP_WriteUnlock(signup_list_handle);

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", status);
    return status;
}
/*****************************************************************************/
PUBFUNC XSTATUS XSIGNUP_SetReadyFunc (XSIGNUP_READY_FUNC func)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SetReadyFunc)
    XSTATUS stat=X_OK;
	XSIGNUP_OBJ* this;

	XDEBUG_APIENTER_0(0u, "(XSIGNUP_READY_FUNC:-)");
	this=XSIGNUP_GetThis ();
	stat=XSIGNUP_GetFatalError ();

	if ((stat==X_OK) ||(stat==W_XSIGNUP_NOT_READY_YET)){
		this->table.ready_func=func;
	}
	if ((stat==X_OK)&&(this->xsignup_ready==XTRUE))
	{
		XDEBUG_LOW_REPORT_0(0u, "already ready:call func immidietlly\n");
		stat=this->table.ready_func ();
	}
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}
/*****************************************************************************/
PUBFUNC XSTATUS XSIGNUP_SetResolveFilterFunc (XSIGNUP_RESOLVE_FILTER_FUNC func)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SetResolveFilterFunc)
    XSTATUS stat=X_OK;
	XSIGNUP_OBJ* this;

	XDEBUG_APIENTER_0(0u, "(XSIGNUP_RESOLVE_FILTER_FUNC:-)");
	this=XSIGNUP_GetThis ();
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		this->table.resolve_filter_func=func;
	}
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}
/*****************************************************************************/
PUBFUNC XSTATUS XSIGNUP_SetBestEventFunc (XSIGNUP_BEST_EVENT_FUNC func)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_SetBestEventFunc)
	XSTATUS stat=X_OK;
	XSIGNUP_OBJ* this;

	XDEBUG_APIENTER_0(0u, "(XSIGNUP_BEST_EVENT_FUNC:-)");
	this=XSIGNUP_GetThis ();
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		this->table.best_func=func;
	}
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}
/*****************************************************************************/
PUBFUNC XSTATUS XSIGNUP_SetServiceInfoFunc (XSIGNUP_GET_SERVICE_INFO_FUNC func)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_SetServiceInfoFunc )
	XSTATUS stat=X_OK;
	XSIGNUP_OBJ* this;

	XDEBUG_APIENTER_0(0u, "(XSIGNUP_GET_SERVICE_INFO_FUNC:-)");
	this=XSIGNUP_GetThis ();
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		this->table.get_service_info_func = func;
	}
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}
/*****************************************************************************/
PUBFUNC XSTATUS XSIGNUP_Debug (_in_ XSIGNUP_LIST_HANDLE signup_list_handle){

       XDEBUG_DEFINE_FUNC(XSIGNUP_Debug)
	XSTATUS stat=X_OK;							/*function status*/

#ifdef XPUSH_CONFIG_DEBUG_ON
	XSTATUS signup_lock_stat=X_ERROR;				/*signup db lock status*/
	int i=0;								/*loop counters*/
	XSIGNUP_HANDLE new_handle;
	XSIGNUP_HANDLE old_handle;

	XUCHAR time_str [TIME_STR_SIZE];
	XTIME curr_time = {0,0};
#if 0
	static XUCHAR temp = 0;
	XCHAR del_buffer[40];
	XUCHAR ni,ta;
#endif
	stat=XSIGNUP_GetFatalError ();

	if(stat==X_OK){
		stat=TDATE_GetCurrent (&curr_time);
		if (stat==X_OK){
			stat=TYPE2STR_Xtime (curr_time,time_str);
		}
		else {
			strcpy ((char *)time_str,"no time");
			stat=X_OK;
	}
	}

	XDEBUG_LOW_REPORT_1(0u, "=====XSIGNUP_DB======0x%x\n",stat);

	if (stat==X_OK){
		stat=TYPE2STR_Xtime (curr_time,time_str);
		XDEBUG_LOW_REPORT_1(0u, "%32s\n",time_str);
	}


	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_FindFirstInternal (signup_list_handle,&new_handle);
	}
	while (stat==X_OK){
		if (stat==X_OK){
			i++;
			stat=XSIGNUP_DebugEntry (signup_list_handle,new_handle,i);
		}
		/*get next in loop*/
		if (stat==X_OK){
			old_handle=new_handle;
			stat=XSIGNUP_FindNextInternal (signup_list_handle,old_handle,&new_handle);
		}
	}
	if (stat==W_XSIGNUP_NO_ITEM){
		stat=X_OK;
	}
#ifdef XPUSH_CONFIG_OLD_XDEBUG
	XDEBUG_LOW_REPORT_2(0u, "=====XSIGNUP_DB:%d======0x%x\n",i,stat);
#else
	XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG ,"=====XSIGNUP_DB:%d======0x%x\n",i,stat);
#endif
#if 0
    switch(temp)
    {
     case 3:
	 	ni=3;
		ta=247;

	 sprintf(del_buffer	,"signup_handle:///[%d]//[%d]",ni,ta);
 	 XDEBUG_LOW_REPORT_0(0u," Start test case 3 ");
  	 XDEBUG_LOW_REPORT_1(0u," Signup string %s ",del_buffer);
     stat = XSIGNUP_CommitDeleteItemEx(del_buffer,E_XSIGNUP_DELETION_ACTION_ALL,XTRUE);
   	 XDEBUG_LOW_REPORT_1(0u," END test case3 stat[%d] ",stat);
     break;

	 case 4:
     ni=170;
	 memset(del_buffer,0,sizeof(del_buffer));
	 sprintf(del_buffer ,"series_id:///[%d]",ni);
 	 XDEBUG_LOW_REPORT_0(0u," Start test case 4 ");
  	 XDEBUG_LOW_REPORT_1(0u," Signup string %s ",del_buffer);
	 stat = XSIGNUP_CommitDeleteItemEx(del_buffer,E_XSIGNUP_DELETION_ACTION_BOOKED,XTRUE);
   	 XDEBUG_LOW_REPORT_1(0u," END test case4 stat[%d] ",stat);

     break;
    }
	temp++;
#endif
	if (signup_lock_stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}

#endif /*XPUSH_CONFIG_DEBUG_ON*/
	return stat;
}
/*****************************************************************************/

PUBFUNC XSTATUS XSIGNUP_DebugEntry (XSIGNUP_LIST_HANDLE signup_list_handle,
	XSIGNUP_HANDLE signup_handle,
									XULONG debug_info)
{

    XDEBUG_DEFINE_FUNC(XSIGNUP_DebugEntry)
	XSTATUS stat=X_OK;											/*function status*/

#ifdef XPUSH_CONFIG_DEBUG_ON
	XTIME act_time=TIME_DEFAULT;								/*activation time*/
	XTIME exp_time=TIME_DEFAULT;/*expiray time*/
	XUCHAR act_time_str [TIME_STR_SIZE];						/*time str*/
	XUCHAR exp_time_str [TIME_STR_SIZE];						/*time str*/
	XUCHAR old_exp_time_str [TIME_STR_SIZE];					/*time str*/
	XUCHAR debug_str [XSIGNUP_DEBUG_SIZE];						/*debug info*/
	XUCHAR name [SIGNUP_SHORT_NAME_SIZE];						/*debug info*/
	XUCHAR type_str [10];										/*debug type*/
	XULONG hashed_crid=0;										/*hashed crid*/
	XBOOKING_STRATEGY strategy=0;								/*strategy*/
	XULONG priority=0;											/*priority*/
	XUCHAR crid_buf [CRID_BUF_DB_SIZE];							/*for debug we need full crid including expiry*/
	XULONG max_num_content=0;									/*max num of content*/
	/*XULONG rec_ext=MILI_PER_MIN*2;*/							/*record extenstion*/
	E_XSIGNUP_DELETION_ACTION del_action=0;					    /*what kind of action to do when deletion*/
	F_XSIGNUP_BOOKING_DELETION_CRITERIA del_criteria=0;			/*what kind of action to do when deletion*/
	F_XSIGNUP_DONT_BOOK_CRITERIA_FLAGS dont_book_criteria = 0;

	F_BOOKING_PLAY_FLAGS play_flags;							/*play flags*/
#ifdef XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER
	F_XSIGNUP_DELETION_FLAGS deletion_flags;					/*deletion falgs*/
#endif /*XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER*/
	XULONG quota;												/*quota*/
	XULONG temp_long=0;
	E_XPUSHCRDFSM_STATE state=E_XPUSHCRDFSM_STATE_LAST;
	XUCHAR state_str [20];
	XBOOL is_del=XFALSE;
	XBOOL is_led_on=XFALSE;
	XBOOL is_gt_on=XFALSE;
	XBOOL is_gt_auto_on=XFALSE;
	XULONG features=0;

	if (stat==X_OK){
		stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_DELETED,&is_del);
	}

	/*for debug print entire crid -including expiry date if possible*/
	if (stat == X_OK)
	{
		stat = XSIGNUP_GetPropStringInternal(signup_list_handle,signup_handle,E_XSIGNUP_PROP_CRID,crid_buf);
		/* since debug is limited to 256 bytes, only print first 180 bytes of CRID */
#if (CRID_BUF_DB_SIZE > MAX_CRID_SIZE_FOR_DEBUG)
		crid_buf[MAX_CRID_SIZE_FOR_DEBUG-1]='\0';
#else /*(CRID_BUF_DB_SIZE > MAX_CRID_SIZE_FOR_DEBUG)*/
			crid_buf[CRID_BUF_DB_SIZE-1]='\0';
#endif /*(CRID_BUF_DB_SIZE > MAX_CRID_SIZE_FOR_DEBUG)*/
	}
	/*get cridres state*/
	if (stat==X_OK)
	{
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,&temp_long);
		if (stat==X_OK){
			state=(E_XPUSHCRDFSM_STATE) temp_long;
		}
		if (stat==X_OK){
			stat=XPUSHCRDFSM_GetStateName (state,state_str);
		}
		else {
			strcpy ((char*)state_str,"ERROR");
		}
	}

	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_HASHED_CRID,&hashed_crid);
		if (stat==XSTATUS_NOT_INITIALIZED ){
			hashed_crid=0;
			stat=X_OK;
		}
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropStringInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_SHORT_NAME,name);
		if (stat==XSTATUS_NOT_INITIALIZED ){
			strcpy ((char*)name,"no title");
			stat=X_OK;
		}
	}
	if (stat==X_OK){
	    stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_PRIORITY,(XULONG*)&priority);
	}
	if (stat==X_OK){
	    stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_NUM_CONTENT,(XULONG*)&max_num_content);
	}
	if (stat==X_OK){
	    stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_DISK_QUOTA,&quota);
	}
	if (stat==X_OK){
	    stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_DELETION_ACTION,(XULONG *)&temp_long);
		if (stat==X_OK){
			del_action=(E_XSIGNUP_DELETION_ACTION) temp_long;
		}
		if (stat==XSTATUS_NOT_INITIALIZED ){
			stat=X_OK;
		}
	}
	/*deletion criteria*/
	if (stat==X_OK){
		stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA,(XULONG*)&temp_long);
		if (stat == X_OK)
		{
			del_criteria = (F_XSIGNUP_BOOKING_DELETION_CRITERIA ) temp_long;
		}
		if (stat==XSTATUS_NOT_INITIALIZED ){
			stat=X_OK;
		}
	}
	/*booking strategy*/
		if (stat==X_OK){
	    stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_STRATEGY,(XULONG *)&temp_long);
		if (stat==X_OK)
		{
			strategy=(XBOOKING_STRATEGY) temp_long;
		}
		if (stat==XSTATUS_NOT_INITIALIZED ){
			stat=X_OK;
		}
	}
	/*don't book criteria*/
	if (stat==X_OK)
	{
	    stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,E_XSIGNUP_PROP_DONT_BOOK_CRITERIA,(XULONG*)&temp_long);
		if (stat==X_OK)
		{
			dont_book_criteria = (F_XSIGNUP_DONT_BOOK_CRITERIA_FLAGS)temp_long;
		}
		if (stat==XSTATUS_NOT_INITIALIZED ){
			stat=X_OK;
		}
	}
	/*get play flags*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,&temp_long);
		if (stat==X_OK){
			play_flags=(F_BOOKING_PLAY_FLAGS)temp_long;
		}
	}
	/* [SY@NDS, 30/06/05] Added for SkyLA */
#ifdef XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER
	/*get deletion flags*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_SIGNUP_DELETION_FLAGS,&temp_long);
		if (stat==X_OK){
			deletion_flags=(F_XSIGNUP_DELETION_FLAGS)temp_long;
		}
	}
#endif /*XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER*/


	/*get active time*/
	if (stat==X_OK){
		act_time.milli=0;
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_TIME,(XULONG *)&(act_time.time));
		if (stat==X_OK){
			stat=TYPE2STR_Xtime (act_time,act_time_str);
		}
		else {
			act_time_str[0]= '\0';
		}
		if (stat==XSTATUS_NOT_INITIALIZED ){
			stat=X_OK;
		}
	}
	/*get expiry time*/
	if (stat==X_OK){
	    exp_time.milli=0;
	    stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_EXPIRE_TIME,(XULONG *)&(exp_time.time));
		if (stat==X_OK){
			stat=TYPE2STR_Xtime (exp_time,exp_time_str);
		}
		else {
			exp_time_str[0]= '\0';
		}
		if (stat==XSTATUS_NOT_INITIALIZED ){
			stat=X_OK;
		}
	}
	/*get old expiry time*/
	if (stat==X_OK){
	    exp_time.milli=0;
	    stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_EXPIRE_TIME_OLD,(XULONG *)&(exp_time.time));
		if (stat==X_OK){
			stat=TYPE2STR_Xtime (exp_time,old_exp_time_str);
		}
		else {
			old_exp_time_str[0]= '\0';
		}
		if (stat==XSTATUS_NOT_INITIALIZED ){
			stat=X_OK;
		}
	}

	/*get type str*/
	if (stat==X_OK){
		stat=XSIGNUP_GetBookingTypeName (signup_list_handle,signup_handle,type_str);
		if (stat==XSTATUS_NOT_INITIALIZED ){
			strcpy ((char*)type_str,"no type");
			stat=X_OK;
		}
	}


	if (stat==X_OK){
		stat=XSIGNUP_GetPropBool (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_GUARD_TIME_ON,&is_gt_on);
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropBool (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_GT_AUTOMATIC_MODE_ON,&is_gt_auto_on);
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropBool (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_RECORD_LED_ON,&is_led_on);
	}
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumber (signup_list_handle,signup_handle,E_XSIGNUP_PROP_SUPPORTED_FEATURES,&features);
		if (stat==XSTATUS_NOT_INITIALIZED ){
			stat=X_OK;
		}
	}
	if (stat==X_OK){
		if (debug_info<XSIGNUP_FIRST_DEBUG_ID){
#ifdef XPUSH_CONFIG_OLD_XDEBUG
		    XDEBUG_LOW_REPORT_1(0u, "[%d]:",debug_info);
#else
		    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,"[%d]:",debug_info);
#endif
		}
		else {
#ifdef XPUSH_CONFIG_OLD_XDEBUG
			XDEBUG_LOW_REPORT_1(0u, "[%d]:",debug_info);
#else
			XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,"[%d]:",debug_info);
#endif
	debug_str [0]= '\0';
#if 0
			stat=XSIGNUP_getDebugStr (debug_info,debug_str);
#endif
			if (stat==X_OK){
#ifdef XPUSH_CONFIG_OLD_XDEBUG
			    XDEBUG_LOW_REPORT_1(0u, "<%15s>:",debug_str);
#else
			    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,"<%15s>:",debug_str);
#endif
			}
		}
#ifndef XPUSH_CONFIG_OLD_XDEBUG
		XDEBUG_LOW_REPORT_8(XDEBUG_LABU_MSG_FLAG ,"[%d,%d][%8s][%16s][%16s][%s]0x%x,[%10s]\n",
			signup_handle.id,
			signup_handle.row,
			state_str,
			act_time_str,
			exp_time_str,
			crid_buf,
			hashed_crid,
			name);
#else
		XDEBUG_LOW_REPORT_8(0u, "[%d,%d] state:[%s] booking time:[%s] expiry time:[%s] crid:[%s]0x%x, ui desc:[%s]\n",
			signup_handle.id,
			signup_handle.row,
			state_str,
			act_time_str,
			exp_time_str,
			crid_buf,
			hashed_crid,
			name);
#endif

#ifndef XPUSH_CONFIG_OLD_XDEBUG
		XDEBUG_LOW_REPORT_6(XDEBUG_LABU_MSG_FLAG ,"[del=%d,gt=%d,auto=%d,led=%d]features:0x%x,%s\n",
			is_del,is_gt_on,is_gt_auto_on,is_led_on,features,old_exp_time_str);
#else
		XDEBUG_LOW_REPORT_6(0u, "[del=%d,gt=%d,auto=%d,led=%d]features:0x%x,%s\n",
			is_del,is_gt_on,is_gt_auto_on,is_led_on,features,old_exp_time_str);
#endif

#ifdef XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER

#ifndef XPUSH_CONFIG_OLD_XDEBUG
		XDEBUG_FLD_LOG_10 (XDEBUG_LEVEL_LOW_REPORT |   XDEBUG_LABU_MSG_FLAG ,"\t%d[0x%x,%8s,0x%x,0x%x,0x%x,0x%x,0x%x,0x%x,q:%d]\n",
			(int) max_num_content,
			priority,			type_str,
			strategy,			del_action,
			play_flags,			deletion_flags,
			del_criteria,			dont_book_criteria,
			quota);
#else
		XDEBUG_LOW_REPORT_10(0u, "\t%d[priority: 0x%x,type: %8s,strategy:0x%x,del action: 0x%x,play flags: 0x%x,deletion flags: 0x%x,deletion criteria: 0x%x,dont book criteria: 0x%x,quota: %d]\n",
			(int) max_num_content,
			priority,			type_str,
			strategy,			del_action,
			play_flags,			deletion_flags,
			del_criteria,			dont_book_criteria,
			quota);
#endif

#else

#ifndef XPUSH_CONFIG_OLD_XDEBUG
		XDEBUG_LOW_REPORT_9(XDEBUG_LABU_MSG_FLAG ,"\t%d[0x%x,%8s,0x%x,0x%x,0x%x,0x%x,0x%x,q:%d]\n",
			(int) max_num_content,
			priority,			type_str,
			strategy,			del_action,
			play_flags,			del_criteria,
			dont_book_criteria,			quota
			);
#else
		XDEBUG_LOW_REPORT_9(0u, "\tmax content:%d [priority: 0x%x,type: %s, strategy: 0x%x, del action: 0x%x,play flags: 0x%x, deletion criteria: 0x%x, dont book criteria: 0x%x,quota: %d]\n",
			(int) max_num_content,
			priority,			type_str,
			strategy,			del_action,
			play_flags,			del_criteria,
			dont_book_criteria,			quota);
#endif

#endif /*XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER*/
	}
	else {

#ifndef XPUSH_CONFIG_OLD_XDEBUG
		XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG ,"%d[%d][ERROR::0x%x]\n",
		debug_info,
		hashed_crid,
		stat);
#else
		XDEBUG_LOW_REPORT_3(0u, "%d[%d][ERROR::0x%x]\n",
			debug_info,
			hashed_crid,
			stat);
#endif

		/*if stat was an error should be ignored*/
		stat=X_OK;
	}
	/*if problem is since property not initialized*/
	if (stat==XSTATUS_NOT_INITIALIZED){
		stat=X_OK;
	}
#endif /*XPUSH_CONFIG_DEBUG_ON*/

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_TimerProcess (XSIGNUP_LIST_HANDLE  signup_list_handle)
/*!<
  \Description:process when timer arrives- check expiration etc...
  \Parameters:
	\signup_list_handle-signup db view
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_TimerProcess)	XSTATUS stat=X_OK;							/*function status*/
	XTIME current_time = {0,0};					/*current time*/
	XBOOL need_to_run=XFALSE;					/*does deamon passed arrival time*/

 /*NA@NDS split the delete of more then XSIGNUP_MAX_DELETE_ITEMS
this is part of CQ59726 fix*/
#ifdef XPUSH_CONFIG_SPLITTING_DELETE
    XSTATUS signup_lock_stat=X_ERROR;
    XSIGNUP_HANDLE_NODE *signup_handle_node;
#endif /*XPUSH_CONFIG_SPLITTING_DELETE*/
/*End of change*/

	XSIGNUP_OBJ* this;							/*XSIGNUP object*/
	this=XSIGNUP_GetThis ();

/*NA@NDS split the delete if more then XSIGNUP_MAX_DELETE_ITEMS
  this is part of CQ59726 fix*/
#ifdef XPUSH_CONFIG_SPLITTING_DELETE
    /*use the signup db semaphore for saving the delete list from multi entrance*/
    signup_lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	if(signup_lock_stat==X_OK)
    {	/*get the first item else ignor=go on*/
        signup_handle_node = STATICLIST_GetFirst(&signup_remain_delete_handle_list);
        if(signup_handle_node)
        {/*if we found an item take it out from the list ->
           if we will need it will be added again in the XSIGNUP_PropagateProperty() function*/
            STATICLIST_Remove(&signup_remain_delete_handle_list, signup_handle_node);
            /*Continue the delete*/
            stat=XSIGNUP_PropagateProperty (signup_list_handle,this->pvr_cat_handle,signup_handle_node->signup_handle,E_XSIGNUP_PROP_NUM_CONTENT);
        }
        /*Free the signup db semaphore if locked*/
        signup_lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	    if (signup_lock_stat!=X_OK)
        {
		    XDEBUG_ASSERT_ZERO("WE COULDN'T RELEASE THE XSIGNUP DATABASE SEMAPHORE!!!");
        }
    }
#endif /*XPUSH_CONFIG_SPLITTING_DELETE*/
/*End of change*/

	if (stat==X_OK){
		stat=XSIGNUP_Debug (signup_list_handle);
	}
#ifdef XTVSER_CONFIG_SUPPRESS_ON
	if (stat==X_OK){
		stat=SUPPRESS_Debug();
	}
#endif /*XTVSER_CONFIG_SUPPRESS_ON */
	/*clean catalog from xpush temporary entries every time*/
	if (stat==X_OK){
		XDEBUG_LOW_REPORT_0(0u, "delete xpsuh temp items\n");
		stat=XCATALOG_FinishProcessAll (this->pvr_xpush_client_handle,XFALSE);
	}

/* Storing client handle for each open catalog. */
	/*get current time*/
	if (stat==X_OK){
		stat=TDATE_GetCurrent (&current_time);
	}
	/*check how much time has passed since last time we tested expiration*/
	if (stat==X_OK){
		if (TDATE_Diff (current_time,this->last_deamon_date)>=0){
			need_to_run=XTRUE;
			stat=XSIGNUP_SetBaseDate (&(this->last_deamon_date),(XSIGNUP_DEAMON_DURATION));
			XDEBUG_LOW_REPORT_0(0u, "time to check\n");
		}
		else { /*if less time has passed we don't need yet to check expiration*/
			XDEBUG_LOW_REPORT_0(0u, "not yet time to check\n");
		}/*expiration check isn't needed yet*/
	}
	/*delete all expired*/
	if ((stat==X_OK)&&(need_to_run==XTRUE)){
		stat=XSIGNUP_DBCleanup (signup_list_handle);
		if (stat !=X_OK){
			XDEBUG_LOW_REPORT_1(0u, "db cleanup failed:0x%x\n",stat);
		}

		/*stat=XSIGNUP_SetProgramsVisiblityByDate (this->pvr_cat_handle);*/

#ifdef XTVSER_CONFIG_SUPPRESS_ON
		SUPPRESS_DeleteExpired ();
#endif /*XTVSER_CONFIG_SUPPRESS_ON*/
	}

#ifdef XPUSH_CONFIG_MANREC
	/* Resolve Manual Recurring bookings every 10 minutes */
	if (stat == X_OK)
	{
		stat=MANREC_Resolve ();
	}
#endif /*XPUSH_CONFIG_MANREC */

#ifdef XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS

#ifdef XPUSH_CONFIG_SCHEDDEPTH_SUPPORT
	/* must set schedule depth after booking manual's in order to use the most updated
	* todo list filter */
	if (stat == X_OK)
	{
		XDEBUG_LOW_REPORT_0(0u, "update schedule depth threshold on timer...\n");
		stat = XPUSHBOOKER_UpdateScheduleDepthThreshold(XTRUE /*brute force update*/);
	}
#endif /*XPUSH_CONFIG_SCHEDDEPTH_SUPPORT*/

#endif /*XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS*/

#ifdef XTVSER_FEATURE_BDL
	if (stat == X_OK)
	{
		stat = XSIGNUP_CleanupBDL();
		if (stat !=X_OK){
		XDEBUG_LOW_REPORT_1(0u, "XSIGNUP_CleanupBDL stat:[%d] !!!!! \n",stat);
		}
	}

#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
		if (stat == X_OK)
		{
#if defined(XTVSER_FEATURE_EMD_SUPPORT) && defined(XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT)
			stat = XSIGNUP_HandleTempTranscodeProcessEx();
#else
			stat = XSIGNUP_HandleTempTranscodeProcess();
#endif
			if (stat !=X_OK){
			XDEBUG_LOW_REPORT_1(0u, "XSIGNUP_HandleTempTranscodeProcess stat:[%d] !!!!! \n",stat);
			}
		}

#endif

	return stat;
}

/*===========================================================================*/
PKGFUNC XBOOL XSIGNUP_IsMsg (XMSG *msg){

             XDEBUG_DEFINE_FUNC(XSIGNUP_IsMsg)
	     XBOOL is_msg=XFALSE;
		if (msg->XCLASS==XSIGNUP_NOTIFY_CLASS){
		switch (msg->XTYPE){
			case E_XSIGNUP_MSG_TYPE_DELETE:
				is_msg=XTRUE;
			break;
			case E_XSIGNUP_MSG_TYPE_TIMER:
				is_msg=XTRUE;
			break;
			case E_XSIGNUP_MSG_TYPE_CRIDRES_INIT:
				is_msg=XTRUE;
			break;
			case E_XSIGNUP_MSG_TYPE_CRIDRES_RESOLVE:
				is_msg=XTRUE;
			break;
		#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
			case E_XSIGNUP_MSG_TYPE_DELETE_TRANSCODE:
				is_msg=XTRUE;
			break;
			case E_XSIGNUP_MSG_TYPE_ADD_TRANSCODE:
				is_msg=XTRUE;
			break;
		#endif
		}
	}
	return is_msg;
}
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_ReceiveMsg (XMSG *msg){


         XDEBUG_DEFINE_FUNC(XSIGNUP_ReceiveMsg)
	XSIGNUP_OBJ* this;
	XSTATUS stat=X_OK;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
#if defined(XTVSER_FEATURE_EMD_SUPPORT) && defined(XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT)
	XSIGNUP_ID src_signup_id = 0;
	XSIGNUP_ID trans_signup_id = 0;
#else
	XSIGNUP_HANDLE signup_handle = {0,0};
#endif
#endif

	this=XSIGNUP_GetThis ();

	if (msg->XCLASS==XSIGNUP_NOTIFY_CLASS){
		switch (msg->XTYPE){
			case E_XSIGNUP_MSG_TYPE_TIMER:
				stat=XSIGNUP_TimerProcess (this->internal_signup_handle);
			break;
			case E_XSIGNUP_MSG_TYPE_CRIDRES_RESOLVE:
				stat=XPUSHBOOKER_ProcessCrid (this->internal_signup_handle,this->pvr_cat_handle,msg->XSIGNUP_MSG_INFO_HANDLER);

				XSIGNUP_DecrementPendingCRIDRESMsg();

			break;
			case E_XSIGNUP_MSG_TYPE_CRIDRES_INIT:
				/*do nothing- the message cause queue to addthings into cridres*/
			break;
			case E_XSIGNUP_MSG_TYPE_DELETE:/* Asynchronous delete message recieved */
				stat=XPUSHUTIL_SynchDeleteItem();
			break;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
			case E_XSIGNUP_MSG_TYPE_DELETE_TRANSCODE:
#if defined(XTVSER_FEATURE_EMD_SUPPORT) && defined(XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT)
				if(( msg->info.l[0] != 0) && (msg->info.l[1]!= 0)){
				src_signup_id = (XULONG) msg->info.l[0];
				trans_signup_id = (XULONG) msg->info.l[1];
				XDEBUG_LOW_REPORT_2(0u, "src_signup_id = %lu, trans_signup_id = %lu \n",src_signup_id,trans_signup_id);
				stat=XSIGNUP_HandleTempDelTranscodeEx(&src_signup_id, &trans_signup_id);
#else
				if(( msg->info.l[0] != 0) && (msg->info.l[1]!= 0)){
				signup_handle.id = (XULONG) msg->info.l[0];
				signup_handle.row = (XUSHORT) msg->info.l[1];
				stat=XSIGNUP_HandleTempDelTranscode(this->psc_signup_handle,signup_handle);
#endif
				}
			break;
			case E_XSIGNUP_MSG_TYPE_ADD_TRANSCODE:
#if defined(XTVSER_FEATURE_EMD_SUPPORT) && defined(XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT)
				if(( msg->info.l[0] != 0) && (msg->info.l[1]!= 0)){
				src_signup_id = (XULONG) msg->info.l[0];
				trans_signup_id = (XULONG) msg->info.l[1];
				XDEBUG_LOW_REPORT_2(0u, "src_signup_id = %lu, trans_signup_id = %lu \n",src_signup_id,trans_signup_id);
				stat=XSIGNUP_HandleTempAddTranscodeEx(&src_signup_id, &trans_signup_id);
				}
#endif
			break;
#endif
			default:
			break;
		}
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_GetFatalError (void)
/*!<
  \Description: return fatal error
  \Parameters:
  \Returns: X_OK if no fatal error, error otherwise
\*---------------------------------------------------------------------------*/

{
             XDEBUG_DEFINE_FUNC(XSIGNUP_GetFatalError)	if (xsignup_this.fatal_error !=X_OK){
		XDEBUG_LOW_REPORT_1(0u, "0x%x\n",xsignup_this.fatal_error);
	}

	return (xsignup_this.fatal_error);
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSIGNUP_OBJ* XSIGNUP_GetThis (void)
/*!<
  \Description: return fatal error
  \Parameters:
  \Returns: X_OK if no fatal error, error otherwise
\*---------------------------------------------------------------------------*/
{
             XDEBUG_DEFINE_FUNC(XSIGNUP_GetThis)
	return (&xsignup_this);
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_FindByIdInternal (
_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
_out_ XSIGNUP_HANDLE 		*pSignup_handle,
_in_ XSIGNUP_ID 			signup_id
)
/*!<
  \Description: for a specific crid and type, delete all content_refs related.
  -assuming next one will be deleted on next round?
  \Parameters:
	\signup_list_handle-db view handle
	\signup_ref-signup reference
  \Returns: X_OK if no fatal error, error otherwise
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(XSIGNUP_FindByIdInternal)
	XSIGNUP_HANDLE			new_handle;			/*next iteration*/
	XSIGNUP_HANDLE			old_handle;			/*prev handle*/
	XBOOL 					is_found=XFALSE;	/*if signup found*/
	XSTATUS 				stat=X_OK;			/*function status*/


	/*loop to find first and then all next till crid is found*/
	if (stat==X_OK){
		stat=XSIGNUP_FindFirstInternal (signup_list_handle,&new_handle);
	}
	while (stat==X_OK){
		/*check if id is equal*/
		if (signup_id==new_handle.id){
			is_found=XTRUE;
			//stat=XSIGNUP_DebugEntry (signup_list_handle,new_handle,XSIGNUP_FIND_ID_DEBUG_ID);
			break;
		}/*end of  signup_ref==temp_signup_ref*/
		/*get next*/
		if (stat==X_OK){
			old_handle=new_handle;
			stat=XSIGNUP_FindNextInternal (signup_list_handle,old_handle,&new_handle);
		}
	}/*end of while*/
	/*rest stat*/
	if (stat==W_XSIGNUP_NO_ITEM){
		stat=X_OK;
	}
	/*if no such handle return error*/
	if ((stat==X_OK)&&(is_found==XFALSE)){
		stat=W_XSIGNUP_NO_ITEM;
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_GetHandle (signup_list_handle,pSignup_handle);
	}
	return stat;
}

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PRVFUNC XSTATUS XSIGNUP_PPVR_FindInternal( _in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
_in_ XPUSH_CRID				*crid,
_out_ XSIGNUP_HANDLE 		*pSignup_handle)
{

	XDEBUG_DEFINE_FUNC(XSIGNUP_FindInternal)


		XSTATUS stat=X_OK;					/*function status*/

#ifdef XPUSH_CONFIG_DEBUG_ON
	XUCHAR			partial_crid [XPUSH_PARTIAL_CRID_LENGTH];

	partial_crid[0] = '\0';
	XPUSHUTIL_CutCrid(crid,partial_crid);
#endif /*XPUSH_CONFIG_DEBUG_ON*/

	stat=XSIGNUP_GetFatalError ();

	pSignup_handle->id=XSIGNUP_ILLEGAL_ID;

	/* printf("inside XSIGNUP_FindInternal \n"); */

	/* search for the entry with crid in the database */
	/* Holds the sql query generated */
	XUCHAR sql_query[SQL_QUERY_LEN];
	XULONG hashed_crid  = 0;
	XULONG query_length = 0;
	XULONG result       = XSIGNUP_ILLEGAL_ID;;

	/* This is for SignupGetDataList, need to use the data provider interfaces */
	DBP_XTV_CONTENT_ELEMENT  content_element;
	DBP_XTV_CONTENT_PROPERTY prop_list[1];
	INIT_DBP_XTV_CONTENT_ELEMENT(content_element,prop_list,1);

	/* For xtv to construct the query based on the properties and values */
	/* Construct the query based on 2 properties here */
	XTV_QUERY_CONSTRUCTOR construct;
	XTV_PROPERTY xtv_prop_list[2];

	memset(sql_query,'\0',SQL_QUERY_LEN);

	if (stat==X_OK){
		stat=XSIGNUP_HashCrid (crid,&hashed_crid);
	}
	/* printf("hashed crid is %d \n", hashed_crid); */


	/* Construct the query using SignupConstructQuery */
	INIT_XTV_QUERY_CONSTRUCTOR(construct,xtv_prop_list,2);
	FILL_XTV_QUERY_INT_CONSTRUCTOR(construct,E_XSIGNUP_PACK_PROP_HASHED_CRID,hashed_crid,SIGNUP_NONE,SIGNUP_EQUAL);
	FILL_XTV_QUERY_STRING_CONSTRUCTOR(construct,E_XSIGNUP_PROP_CRID,crid,SIGNUP_AND);
	stat = SignupConstructQuery(signup_list_handle,sql_query,&query_length,&construct);

	/* printf("The query without applying filter is %s, length =%d\n",sql_query,query_length); */

	/* If the signup handle uses a filter function, then we need to add this filter criteria also */
	stat = XPUSHDEF_GetFilterQueryString(signup_list_handle,sql_query,&query_length);

	/* printf("The query after applying filter is %s, length =%d\n",sql_query,query_length); */

	/* Need to read the signup id */
	DBP_ADD_PROP_TO_RETRIEVE_LIST(content_element,E_XSIGNUP_PROP_ID,content_element.num_of_properties);


	/* printf("no of elements to be retreived is %d \n", content_element.num_of_properties); */

	if (stat == X_OK)
		stat = SignupGetDataList(signup_list_handle, XSIGNUP_ILLEGAL_ID ,&content_element,sql_query);

	if (stat == X_OK)
	{
		/* printf("SignupGetDataList is success, trying to get the result\n"); */
		/* Get the singup id from the retrieved list */
		stat = SignupGetIntPropValue(&content_element,E_XSIGNUP_PROP_ID,(XULONG*)&result);
		if (stat !=X_OK  || result==XSIGNUP_ILLEGAL_ID)
			stat =W_XSIGNUP_NO_ITEM;
	}
	else
	{
		stat=W_XSIGNUP_NO_ITEM;
	}
	/* compare with xdb status and value and verify */
	/* TODO */
	/* printf(" new function query, length  =%s ,len  %d \n", sql_query,query_length); */
	/* printf(" DBP_SessionSignupGetContent exit status  %d \n", stat); */
	if (result!=pSignup_handle->id)
		XDEBUG_LOW_REPORT_2(0u,"ERROR in signup id returned by sqlite 0x%x and xdb 0x%x\n",
		                    (unsigned long)result,(unsigned long)pSignup_handle->id);

	pSignup_handle->id = result;

	return stat;
}
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_FindInternal (
_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
_in_ XPUSH_CRID				*crid,
_out_ XSIGNUP_HANDLE 		*pSignup_handle
)
/*!<
  \Description: find a specific signup
  \Parameters:
	\signup_list_handle-db view handle
	\client_ref-client reference to compare
	\crid-crid to compare
	\with delete-include deleted entries
	\signup_ref-signup ref id
  \Returns: X_OK if no fatal error, error otherwise
\*---------------------------------------------------------------------------*/

{
         XDEBUG_DEFINE_FUNC(XSIGNUP_FindInternal)

	XSTATUS stat=X_OK;					/*function status*/
	XBOOL is_found=XFALSE;					/*is crid found*/
	XSIGNUP_HANDLE 	new_handle;				/*for iteration*/
	XSIGNUP_HANDLE	old_handle;				/*for iteration*/

#ifdef XPUSH_CONFIG_DEBUG_ON
	XUCHAR			partial_crid [XPUSH_PARTIAL_CRID_LENGTH];

	partial_crid[0] = '\0';
	XPUSHUTIL_CutCrid(crid,partial_crid);
#endif /*XPUSH_CONFIG_DEBUG_ON*/

	stat=XSIGNUP_GetFatalError ();

	pSignup_handle->id=XSIGNUP_ILLEGAL_ID;
	pSignup_handle->row=XSIGNUP_ILLEGAL_ROW;

	/*loop to find first and then all next till crid is found*/
	if (stat==X_OK){
		stat=XSIGNUP_FindFirstInternal (signup_list_handle,&new_handle);
	}
	while (stat==X_OK){
		/*compare*/
	    stat=XSIGNUP_IsCridEqual (signup_list_handle,new_handle,crid,&is_found);
		if ((stat==X_OK)&& (is_found==XTRUE)){
#ifdef XPUSH_CONFIG_DEBUG_ON
			XDEBUG_LOW_REPORT_1(0u, "crid %s was found!!!",partial_crid);
#endif /*XPUSH_CONFIG_DEBUG_ON*/
			break;
		}/*stat ok-compare*/
		/*get next*/
		if (stat==X_OK){
			old_handle=new_handle;
			stat=XSIGNUP_FindNextInternal (signup_list_handle,old_handle,&new_handle);
		}/*end next*/
	}/*end of while*/
	/*rest stat*/
	if (stat==W_XSIGNUP_NO_ITEM){
		stat=X_OK;
	}
	/*if no such handle return error*/
	if ((stat==X_OK)&&(is_found==XFALSE)){
#ifdef XPUSH_CONFIG_DEBUG_ON
		XDEBUG_LOW_REPORT_1(0u, "crid %s was NOT found!!!",partial_crid);
#endif /*#ifdef XPUSH_CONFIG_DEBUG_ON*/
	    stat=W_XSIGNUP_NO_ITEM;
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_GetHandle (signup_list_handle,pSignup_handle);
	}

#ifdef XTVSER_FEATURE_EMD_SUPPORT
	stat = XSIGNUP_PPVR_FindInternal(signup_list_handle,crid,pSignup_handle);
#endif
	return stat;
}

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_DeletePrograms_CSER (
	XSIGNUP_LIST_HANDLE	signup_list_handle,
	XSIGNUP_HANDLE signup_handle
)

{
	XSTATUS stat=X_ERROR;

    stat = XSIGNUP_deletePrograms(signup_list_handle,signup_handle);

    return 	stat;

}

PUBFUNC XSTATUS XSIGNUP_HandleSems_EventScheduleUpdate(
    _in_ XCATHANDLE cat_handle,
   _in_ XLOCATOR_EVENT * event_ref
)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_HandleSems_EventScheduleUpdate)
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XSIGNUP_HANDLE pSignupHandle = {XSIGNUP_ILLEGAL_ID,XSIGNUP_ILLEGAL_ROW} ;
	F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;
	XSTATUS stat=X_OK;

	stat = XCATALOG_FindByRef(cat_handle,&prog_handle,event_ref,XNULL);
	if(stat == X_OK)
    {

         stat = XSIGNUP_GetCatalogSignupHandle(cat_handle,prog_handle,&pSignupHandle);
		 if(stat == X_OK)
		 {
            stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
                                  	       E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *)&booking_type);

            if((stat == X_OK) &&(booking_type == F_XBOOKING_TYPE_CSER))
            {
               stat = XSIGNUP_DeleteProgramByPolicy(cat_handle,prog_handle,E_XSIGNUP_DELETION_ACTION_BOOKED,E_XSIGNUP_DELETION_REASON_EVENT_UPDATE);
			   if(stat != X_OK)
               		XDEBUG_HIGH_REPORT_1(0u,"\n XSIGNUP_DeleteProgramByPolicy fails with error %d \n",stat);
            }
			else
               XDEBUG_HIGH_REPORT_1(0u,"\n Can t retrieve the booking property or Booking prop is not CSER Prop = %d \n",booking_type);
          }
		  else
              XDEBUG_HIGH_REPORT_0(0u,"\n Signup Handle of the Event not found \n");
    }
	else
		XDEBUG_HIGH_REPORT_0(0u,"\n\n Event not found in catalog\n");

    return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_CleanGhostPTEvents( void ){
/*!<
  \Description: To clean up all the previous PT events while bootup
  \Parameters:No parameters
  \Returns : XSTATUS
\*---------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC(XSIGNUP_CleanGhostPTEvents)

    XSTATUS                                                             stat = X_OK;    /*function status*/
    XSTATUS                                                             cat_lock_stat = X_ERROR; /*catalog lock status*/

    /* TBD: TO BE INITIALIZED BEFORE USING IT */
    XSIGNUP_LIST_HANDLE                                                 signup_list_handle;
    XSIGNUP_HANDLE                                                      signup_handle;
    XSIGNUP_HANDLE                                                      next_signup_handle;
    F_XBOOKING_TYPE                                                     signup_prop_type = F_XBOOKING_TYPE_UNDEF;
    XUCHAR                                                              IsServiceMatched = XFALSE;
    F_XBOOKING_TYPE                                                     event_booking_type = F_XBOOKING_TYPE_UNDEF;
    XSIGNUP_HANDLE                                                      pt_signup_hndl_list[2];
    XUSHORT                                                             pt_signup_list_index = 0;
    long                                                             num = 0;
	XUSHORT i = 0,catalog_entry_no = 0;

    XBOOL                                                               event_to_be_deleted = XTRUE;
    XSIGNUP_OBJ*                                                        this;								/*XSIGNUP object*/
    XCATHANDLE                                                          cat_handle = XCATHANDLE_ILLEGAL;	/*catalog handle*/
    XPROGHANDLE                                                         prog_handle;						/*program handle*/
    XBOOL                                                               is_del = XFALSE;

    this = XSIGNUP_GetThis ();
    cat_handle = this->pvr_cat_all_handle;
    if (cat_handle == XCATHANDLE_ILLEGAL){
        stat = X_ERROR;
        XDEBUG_LOW_REPORT_1(0u,"<Illegal Catalog Handle><cat_handle %d>\n",cat_handle);
        return stat;
    }

    stat = XSIGNUP_Open(&signup_list_handle, (XSTRING)"bootup_PT_cleanup");
    if(stat == X_OK) {
        stat = XSIGNUP_FindFirst(signup_list_handle, &signup_handle);
        if(stat != X_OK) {
            XDEBUG_LOW_REPORT_1(0u,"<No SignUp Fetched><stat %d>\n", stat);
            stat = XSIGNUP_Close(signup_list_handle);
            return stat;
        }
    }
    else {
        XDEBUG_LOW_REPORT_1(0u,"<XSIGNUP_Open FAILED><stat %d>\n", stat);
        return stat;
    }

    while(stat == X_OK) {
        stat = XSIGNUP_GetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_TYPE, (XULONG*)&signup_prop_type);
        if (stat == X_OK && signup_prop_type == F_XBOOKING_TYPE_CSER){
            stat=XSIGNUP_IsDel (signup_list_handle,signup_handle,&is_del);
            if (stat == X_OK && is_del == XTRUE){
                /* the signup not valid */
                stat = X_ERROR;
            }
        }

        if((stat == X_OK) && (signup_prop_type == F_XBOOKING_TYPE_CSER)) {
                pt_signup_hndl_list[pt_signup_list_index++] = signup_handle;
        }

        stat = XSIGNUP_FindNext(signup_list_handle, signup_handle, &next_signup_handle);
        signup_handle = next_signup_handle;
    }

    cat_lock_stat = XCATALOG_Lock (cat_handle);
    if (cat_lock_stat != X_OK) {
        XSIGNUP_Close(signup_list_handle);
        return cat_lock_stat;
    }
    stat=XCATALOG_GetNumItems (cat_handle,(XULONG *)&num);
    if (stat==X_OK){
        catalog_entry_no = (XLONG) num-1;
        XDEBUG_LOW_REPORT_1(0u, "loop from %d to 0\n",catalog_entry_no);
    }

    while ((stat == X_OK) && (catalog_entry_no >= 0) && (catalog_entry_no < num)){

        stat = XCATALOG_GetItem (cat_handle,&prog_handle,(XULONG) catalog_entry_no);
        stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, (XULONG*) &event_booking_type);
        if((stat == X_OK) && (event_booking_type & F_XBOOKING_TYPE_CSER) == F_XBOOKING_TYPE_CSER) {
            for(i = 0; i < pt_signup_list_index; i++) {
                signup_handle = pt_signup_hndl_list[i];
                /*if same signup entry, needs to be deleted-based on status*/
                if((stat == X_OK) && ((event_booking_type & F_XBOOKING_TYPE_CSER) == F_XBOOKING_TYPE_CSER)) {
                    stat = XSIGNUP_CompareEventSignup(signup_list_handle, signup_handle, cat_handle, prog_handle, &IsServiceMatched);
                    if(IsServiceMatched == XTRUE){
                        event_to_be_deleted = XFALSE;
                        break;
                    }
                }
            }

            if(event_to_be_deleted == XTRUE){
                if(event_booking_type == F_XBOOKING_TYPE_CSER) {
                    stat = XCATALOG_CommitDeleteItem(cat_handle, prog_handle);
                    if(stat != X_OK) {
                        XDEBUG_LOW_REPORT_1(0u," XCATALOG_CommitDeleteItem() FAILS ><stat %d>\n",stat);
                    }
                }
                else if((event_booking_type & F_XBOOKING_TYPE_CSER) == F_XBOOKING_TYPE_CSER) {
                    event_booking_type = event_booking_type & (~F_XBOOKING_TYPE_CSER);
                    stat = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, (XULONG)event_booking_type);

                }
                else {
                    XDEBUG_LOW_REPORT_1(0u, "\n <Real Event event_booking_type 0x%x>\n", event_booking_type);
                }
            }
        }
        event_to_be_deleted = XTRUE;
        catalog_entry_no--;
    }

    stat = XSIGNUP_Close(signup_list_handle);
    /*unlock catalog*/
    XCATALOG_Unlock (cat_handle);

    return (stat);
}

#endif
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_deletePrograms (
	XSIGNUP_LIST_HANDLE	signup_list_handle,
	XSIGNUP_HANDLE signup_handle
)
/*!<
  \Description: for a specific crid and type, delete all programs related.
  -assuming next one will be deleted on next round?
  \Parameters:
	\signup_list_handle-db view handle
	\signup_ref-signup reference
  \Returns: X_OK if no fatal error, error otherwise
\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(XSIGNUP_deletePrograms)
	XSIGNUP_OBJ* this;							/*XSIGNUP object*/
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;						/*catalog handle*/
	XPROGHANDLE prog_handle;					/*program handle*/
	XSIGNUP_HANDLE temp_handle;					/*cref signup*/
	E_XSIGNUP_DELETION_ACTION del_action = E_XSIGNUP_DELETION_ACTION_NONE;		/*what kind of action to do when deletion*/
	XLONG i=0;									/*loop counter*/
	XULONG num=0;								/*number of programs*/
	XULONG temp_long;							/*to read properties*/
	XSTATUS stat=X_OK;							/*function status*/
	XSTATUS cat_lock_stat=X_ERROR;				/*catalog lock status*/
	XSTATUS change_stat = X_ERROR;
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	F_XBOOKING_TYPE signup_prop_type = F_XBOOKING_TYPE_UNDEF;
	XUCHAR IsServiceMatched = XFALSE;
	F_XBOOKING_TYPE event_booking_type = F_XBOOKING_TYPE_UNDEF;
	XULONG PlannerFlag = 0;
	XULONG signup_PlannerFlag=0;
    XEVENT_STATUS	event_status = E_XEVENT_STAT_ILLEGAL;
#endif

	XDEBUG_HIGH_REPORT_2(0u, "signup_ref:%d,%d\n",signup_handle.id,signup_handle.row);

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    XULONG to_del_prog_id[XCATALOG_MAX_SIZE] = {0};
    XULONG num_ids=0;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    XULONG to_del_trans_prog_id[TRANSCODE_DB_MAX_RECORDS] = {0};
    XULONG num_trans_ids=0;
    XULONG series_id = 0;
#endif
    XPROGHANDLE prog_hdl = XPROGHANDLE_ILLEGAL;
    XBOOL is_RB = XFALSE;
    XBOOL should_delete=XFALSE;							/*should program be deleted*/
#ifdef XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT
    XBOOL is_transcode = XFALSE;
#endif
#endif
	stat=XSIGNUP_GetFatalError ();
	this=XSIGNUP_GetThis ();
	/*get psc db handle, which needs to include all programs that might be deleted
	including :man rec, and any other xpush bookings */
	/* [YS@NDS, 08/01/06] Move XPUSH future booked events to history. As a result of this
	* CQ, the handle to the catalog has changed to exclude CANCELLED events which are in
	* in HISTORY. */
#ifdef XPUSH_CONFIG_SUPPORT_HISTORY
	if (stat == X_OK){
		cat_handle = this->pvr_client_no_cancelled_handle;
	}
#elif FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    stat = XSIGNUP_GetPropNumberInternal(signup_list_handle, signup_handle, E_XSIGNUP_PROP_TYPE,(XULONG *)&signup_prop_type);

    if(signup_prop_type == F_XBOOKING_TYPE_CSER){
        cat_handle = this->pvr_cat_all_handle;
    }
    else{
        cat_handle=this->pvr_xpush_client_handle;
    }
#else
	if (stat==X_OK){
		cat_handle=this->pvr_xpush_client_handle;
	}
#endif /* XPUSH_CONFIG_SUPPORT_HISTORY*/


	/*get delete action of signup*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_DELETION_ACTION,(XULONG *)&temp_long);
		if (stat==X_OK){
			del_action=(E_XSIGNUP_DELETION_ACTION) temp_long;
		}
	}

	XDEBUG_LOW_REPORT_2(0u, "del_action:%d,0x%x\n",del_action,stat);
	/*lock*/
	if (stat==X_OK){
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	/*loop to find all related entries*/
	if (stat==X_OK){
		stat=XCATALOG_GetNumItems (cat_handle,&num);
		if (stat==X_OK){
			i=(XLONG) num-1;
			XDEBUG_LOW_REPORT_1(0u, "loop from %d to 0\n",i);
		}
	}
		XDEBUG_LOW_REPORT_2(0u, "num:%d,0x%x\n",num,stat);

	if (stat ==  X_OK)
		change_stat = CATALOG_SetChangesLoop (XTRUE);
	if ((change_stat != X_OK) && (stat == X_OK))
        stat = change_stat;

	/*loop*/
	while ((stat==X_OK)&&(i>=0)){
		stat=XCATALOG_GetItem (cat_handle,&prog_handle,(XULONG) i);
		/*check signup ref*/
		if (stat==X_OK){
			stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&temp_handle);

		}
		if (stat==X_OK){
			stat=XSIGNUP_DB_CheckHandle (signup_handle);
		}
		/*if same signup entry, needs to be deleted-based on status*/
		if ((stat==X_OK)&&(XSIGNUP_HandleCmp (temp_handle,signup_handle)==0)){
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
            stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_BOOKING_TYPE,(XULONG *)&event_booking_type);
            if( (stat == X_OK) && ((event_booking_type & F_XBOOKING_TYPE_CSER)==F_XBOOKING_TYPE_CSER)) // series + PRIME case : set booking type as PRIME and reset the series singup ID in catalog entry
            {
                stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
                if ((stat == X_OK) &&
                    ((E_XSIGNUP_DELETION_ACTION_ALL == del_action) ||
                     ((E_XSIGNUP_DELETION_ACTION_BOOKED == del_action) && (E_XEVENT_STAT_RECORD == event_status)) ||
                     ((E_XSIGNUP_DELETION_ACTION_RECORDED_ONLY == del_action) && (E_XEVENT_STAT_RECORD != event_status))))
                {
                    event_booking_type = event_booking_type & (~signup_prop_type);
                    stat = XCATALOG_SetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_BOOKING_TYPE,event_booking_type);
                    if(stat == X_OK){
                        stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PLANNER_FLAGS,&PlannerFlag);
                    }
                    if(stat == X_OK){
                        stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,&signup_PlannerFlag);
                    }
                    PlannerFlag = PlannerFlag &( ~signup_PlannerFlag);
                    stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PLANNER_FLAGS,PlannerFlag);
                    if(stat == X_OK){
                        temp_handle.row = XSIGNUP_ILLEGAL_ROW;
                        temp_handle.id= XSIGNUP_ILLEGAL_ID  ;
                        stat=XSIGNUP_SetCatalogSignupHandle (cat_handle,prog_handle,temp_handle);
                            // To Do : reset series singup id in catalog entry , PLanner flag to be reset
                    }
                }
            }
            else
#endif
                {
                    /* EMD ON: optimization for series deletion */
                   /* Avoid individual deletion of records */
#ifdef XTVSER_FEATURE_EMD_SUPPORT

                    stat = CATALOG_IsReviewBufferItem (cat_handle, prog_handle, &is_RB);

                    /* Exclude review buffer entries from group deletion. RB entries are taken care in */
                    /* XCATALOG_CommitDeleteItem() */

                    if (stat == X_OK && is_RB == XFALSE) {
                        /*check if program can be deleted*/

                        /*
                         * If the program has to be deleted, the associated transcodes will also be deleted.
                         * If the program is not to be deleted, check if it has any associated transcodes, and
                         * set the E_XCATALOG_PROP_TRANSCODE_IS_LINKED_TO_SERIES (which is used to denote
                         * if the transcode is booked as a part of transcode_signup) flag to XFALSE.
                         */
                        stat=this->table.should_program_delete_func (cat_handle,prog_handle,del_action,&should_delete);
                        if ((stat==X_OK)&&(should_delete==XTRUE))
                        {
                                    XCATALOG_GetProgramId(cat_handle,prog_handle,&to_del_prog_id[num_ids++]);
                        }
#ifdef XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT
                        else if (stat==X_OK)
                        {
                            /*
                             * Get the series id of the series that has to be deleted. This series id will be used to do
                             * group unlinking of associated transcodes
                             */
                            if ((stat==X_OK) && (series_id==0))
                            {
                                stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SERIES_ID, (XULONG *)&series_id);
                            }
                            stat = XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_TRANSCODE,&is_transcode);
                            /* Unlink the transcodes associated with the entries booked for series in X_DB */
                            if ((stat==X_OK) && (is_transcode == XTRUE))
                            {
                                stat = XSIGNUP_UnlinkTranscodePrograms(cat_handle,prog_handle,this->transcode_cat_handle);
                            }
                        }
#endif
                    }
                    else if (stat == X_OK)
                    {
                        stat = XSIGNUP_DeleteProgramByPolicy (cat_handle, prog_handle, del_action, E_XSIGNUP_DELETION_REASON_SIGNUP_DELETED);
                    }
#else
                    stat = XSIGNUP_DeleteProgramByPolicy (cat_handle, prog_handle, del_action, E_XSIGNUP_DELETION_REASON_SIGNUP_DELETED);
#endif
				}
				XDEBUG_LOW_REPORT_2(0u, "same signup:i:%d,0x%x\n",i,stat);
		}/*end of same signup*/
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
        else if(signup_prop_type == F_XBOOKING_TYPE_CSER)
        {
            stat = XSIGNUP_CompareEventSignup(signup_list_handle,signup_handle,cat_handle,prog_handle,&IsServiceMatched);
            if(stat == X_OK){
                stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_BOOKING_TYPE,(XULONG *)&event_booking_type);
            }

            if( IsServiceMatched && (event_booking_type == F_XBOOKING_TYPE_CSER))
            {
                stat = XSIGNUP_DeleteProgramByPolicy (cat_handle,
                                                      prog_handle,
                                                      del_action,
                                                      E_XSIGNUP_DELETION_REASON_SIGNUP_DELETED);
                if(stat != X_OK)
                    XDEBUG_LOW_REPORT_1(0u, "XSIGNUP_deletePrograms : XSIGNUP_DeleteProgramByPolicyfails and returns %x\n",stat);
            }
            else if(IsServiceMatched && ((event_booking_type & F_XBOOKING_TYPE_CSER)==F_XBOOKING_TYPE_CSER) )
            {
                stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
                if ((stat == X_OK) &&
                    ((E_XSIGNUP_DELETION_ACTION_ALL == del_action) ||
                     ((E_XSIGNUP_DELETION_ACTION_BOOKED == del_action) && (E_XEVENT_STAT_RECORD == event_status)) ||
                     ((E_XSIGNUP_DELETION_ACTION_RECORDED_ONLY == del_action) && (E_XEVENT_STAT_RECORD != event_status))))
                {
                    event_booking_type = event_booking_type & (~signup_prop_type);
                    stat =XCATALOG_SetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_BOOKING_TYPE,event_booking_type);
                    if(stat != X_OK)
                        XDEBUG_LOW_REPORT_1(0u, "XSIGNUP_deletePrograms : Failed to set Boooking type ,XCATALOG_SetPropNumber returns %x\n",stat);
                }
                else
                {
                    XDEBUG_HIGH_REPORT_0(0u," Event is recorded or recording , hence display in CSER screen \n");
                }
            }
            else
                XDEBUG_LOW_REPORT_2(0u, "\n Failed delete  event IsServiceMatched %d  event_booking_type %x \n",IsServiceMatched,event_booking_type);
        }
#endif
		/*if handle doesn't exist*/
		if (stat==E_XSIGNUP_INVALID_HANDLE){
			XDEBUG_HIGH_REPORT_1(0u, "not xpush:%d\n",prog_handle);
			stat=X_OK;
		}
		XDEBUG_LOW_REPORT_2(0u, "i:%d,0x%x\n",i,stat);
		i--;
	}/*end of loop*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

    /*
     * Doing catalog unlock before calling MSP function since MSP is
     * trying to acquire lock while trying to read catalog property
     * Once MSP returns back, we acuqire the lock back.
     */
    if (cat_lock_stat==X_OK) {
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    }
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
        stat=cat_lock_stat;
    }

    /* Remove the MSP sessions associated with the transcode ids corresponding to program ids that are to be deleted */
    if(stat == X_OK)
    {
        stat = XSIGNUP_RemoveMSPSessionsIfExists(to_del_prog_id, &num_ids,
                                        to_del_trans_prog_id, &num_trans_ids);
    }

    if (cat_lock_stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
    }
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
        stat=cat_lock_stat;
    }
#endif
    if(stat == X_OK)
    {
        XDEBUG_LOW_REPORT_2(0u, "Calling DP_DeleteGroup : num_prog_ids[%d] stat[%lu] \n",num_ids,stat);
    /* Delete the entries booked for series using single sqlite delete */
    if (num_ids > 0)
        {
            DP_DeleteGroup(PVRDB_DB_TYPE_PLANNER,num_ids,to_del_prog_id);
        }

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
        /* Delete the transcode entries associated with the entries booked for series using single sqlite delete */
        if (num_trans_ids > 0)
        {
            DP_DeleteGroup(PVRDB_DB_TYPE_TRANSCODE,num_trans_ids,to_del_trans_prog_id);
        }

        /* Do group unlinking of the transcodes associated with the entries booked for series in sqlite db */
        if((stat == X_OK) && (series_id))
        {
            DP_GroupUpdateInDb(PVRDB_DB_TYPE_TRANSCODE,
                EMD_TRANSCODE_PROP_SERIES_ID, series_id,
                EMD_TRANSCODE_PROP_IS_LINKED_TO_SERIES_TRANSCODE, XFALSE);
        }
#endif
        if(stat == X_OK)
        {
            for (i = 0; i < num_ids ; i++) {
                /* As the entries are already deleted in sqlite db by the previous DP_DeleteGroup call,there is no need to */
                /* propagate the updates during XCATALOG_CommitDeleteItem call */
                /* Mark that deletion from signup is in progress */
                /* xcatalog will not propagate the property updates when signup deletion is on going in this flow */

                CATALOG_SetSignUpDelInProgress(XTRUE);

                stat = XCATALOG_FindById(cat_handle,&prog_hdl,to_del_prog_id[i]);
                if (stat == X_OK) {
                    stat = XSIGNUP_DeleteProgramByPolicy (cat_handle, prog_hdl, del_action, E_XSIGNUP_DELETION_REASON_SIGNUP_DELETED);
                }
                /* Reset the signup deletion progress flag */
                /* xcatalog will propagate the future property updates */
                CATALOG_SetSignUpDelInProgress(XFALSE);
            }
        }
    }
#endif
	if (stat == X_OK)
        stat = CATALOG_ChangeLoopCommit (cat_handle);
	if(stat == E_PSC_TIME_NOT_AVAILABLE) {
		XDEBUG_WARNING_0(0u,"Deleting when time has not yet arrived. Scheduler not updated.");
		stat = X_OK;
	}
    if (change_stat == X_OK)
        change_stat = CATALOG_SetChangesLoop (XFALSE);
    if ((change_stat != X_OK) && (stat == X_OK))
        stat = change_stat;
	/*unlock*/
	if (cat_lock_stat==X_OK){
		cat_lock_stat=XCATALOG_Unlock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}

	return stat;
}

PUBFUNC XSTATUS XSIGNUP_GetServiceRefFromSignup(
                         _in_ XSIGNUP_LIST_HANDLE   signup_list_handle,
                         _in_ XSIGNUP_HANDLE signup_handle,
                         _out_ XLOCATOR_EVENT * service_ref)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_GetServiceRefFromSignup)
    XSTATUS stat=X_OK;
    XUCHAR crid_buf [CRID_BUF_DB_SIZE];

    stat = XSIGNUP_GetPropString(signup_list_handle,signup_handle,E_XSIGNUP_PROP_CRID,crid_buf);
    if(stat == X_OK)
    {
       sscanf((const char *) crid_buf, "CRID:///CSE/%04hX%04hX%04hX",
           &service_ref->service_id,
           &service_ref->original_network_id,
           &service_ref->transport_stream_id);
    }
    else
    {
       XDEBUG_HIGH_REPORT_1(0u, "XSIGNUP_GetServiceRefFromSignup : XSIGNUP_GetPropString fails and returns %d",stat);
    }
    return stat;
}
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
PRVFUNC XSTATUS XSIGNUP_CompareEventSignup(
                         _in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
                         _in_ XSIGNUP_HANDLE signup_handle,
                         _in_ XCATHANDLE cat_handle,
                         _in_ XPROGHANDLE prog_handle,
                         _in_ XUCHAR *IsServiceMatched)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_CompareEventSignup)
    XUCHAR crid_buf [CRID_BUF_DB_SIZE];
    XLOCATOR_EVENT event_ref;
    XSHORT signup_service_id = 0;
    XSHORT signup_transport_stream_id = 0;
    XSHORT signup_original_network_id = 0;
    XSHORT catentry_service_id = 0;
    XSHORT catentry_transport_stream_id = 0;
    XSHORT catentry_original_network_id = 0;
    F_XBOOKING_TYPE event_booking_type;
    XSTATUS stat=X_OK;

    *IsServiceMatched = XFALSE;
    stat = CATALOG_GetEventRef (cat_handle , prog_handle ,&event_ref);
    if(stat == X_OK)
    {
       catentry_service_id = (event_ref.service_id[0] << 8) | (event_ref.service_id[1]);
       catentry_original_network_id = (event_ref.original_network_id[0] << 8) | (event_ref.original_network_id[1]);
       catentry_transport_stream_id = (event_ref.transport_stream_id[0] << 8) | (event_ref.transport_stream_id[1]);
       stat = XSIGNUP_GetPropString(signup_list_handle,signup_handle,E_XSIGNUP_PROP_CRID,crid_buf);
    }
    else
    {
       XDEBUG_HIGH_REPORT_1(0u, "XSIGNUP_CompareEventSignup : CATALOG_GetEventRef fails and returns %d",stat);
    }

    if(stat == X_OK)
    {
        sscanf((const char *) crid_buf, "CRID:///CSE/%04hX%04hX%04hX",
           &signup_service_id,
           &signup_original_network_id,
           &signup_transport_stream_id);

        if( (signup_service_id  == catentry_service_id) && (signup_original_network_id == catentry_original_network_id) && (signup_transport_stream_id == catentry_transport_stream_id))
        {
           *IsServiceMatched = XTRUE;
        }
    }
    else
    {
       XDEBUG_HIGH_REPORT_1(0u, "XSIGNUP_CompareEventSignup : XSIGNUP_GetPropString fails and returns %d",stat);
    }
    return stat;
}
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_countPrograms (
	_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
	_in_ XSIGNUP_HANDLE signup_handle,
	_out_ XULONG *pNum
)
/*!<
  \Description: for a specific crid and type, count all programs related.
  \Parameters:
	\signup_list_handle-db view handle
	\signup_ref-signup reference
	\pNum-amount of programs
  \Returns: X_OK if no fatal error, error otherwise
\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(XSIGNUP_countPrograms)
	XSIGNUP_OBJ* this;							/*XSIGNUP object*/
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;						/*catalog handle*/
	XPROGHANDLE prog_handle;					/*program handle*/
	XSIGNUP_HANDLE temp_handle;					/*cref signup*/
	int i=0;									/*loop counter*/
	XULONG num=0xffffffff;						/*number of programs*/
	XSTATUS stat=X_OK;							/*function status*/
	XSTATUS cat_lock_stat=X_ERROR;				/*catalog lock status*/

	stat=XSIGNUP_GetFatalError ();
	this=XSIGNUP_GetThis ();
	*pNum=0;
	/*get psc db handle*/
	if (stat==X_OK){
		cat_handle=this->pvr_xpush_client_handle;
	}
	/*lock*/
	if (stat==X_OK){
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	/*loop to find all related entries*/
	if (stat==X_OK){
		stat=XCATALOG_GetNumItems (cat_handle,&num);
	}
	if (stat==X_OK){
		i=(int) num-1;
		XDEBUG_LOW_REPORT_1(0u, "loop from %d to 0\n",i);
	}
	/*loop*/
	while ((stat==X_OK)&&(i>=0)){
		stat=XCATALOG_GetItem (cat_handle,&prog_handle,(XULONG) i);
		/*check signup ref*/
		if (stat==X_OK){
			stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&temp_handle);
		}
		if (stat==X_OK){
			stat=XSIGNUP_DB_CheckHandle (signup_handle);
		}
		if ((stat==X_OK)&&(XSIGNUP_HandleCmp (temp_handle,signup_handle)==0)){
			*pNum=(*pNum)+1;
			//XDEBUG_LOW_REPORT_5(0u, "[%d,%d],[%d],%d,0x%x\n",signup_handle.id,signup_handle.row,prog_handle,(*pNum),stat);
		}/*end of same signup*/
		if (stat==E_XSIGNUP_INVALID_HANDLE){
			XDEBUG_HIGH_REPORT_1(0u, "not xpush:%d\n",prog_handle);
			stat=X_OK;
		}
		i--;
	}/*end of loop*/

	/*unlock*/
	if (cat_lock_stat==X_OK){
		cat_lock_stat=XCATALOG_Unlock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
XSTATUS XSIGNUP_DeleteProgramByPolicy (_in_ XCATHANDLE cat_handle,
                                                 _in_ XPROGHANDLE prog_handle,
                                                 _in_ E_XSIGNUP_DELETION_ACTION del_action,
                                               _in_ E_XSIGNUP_DELETION_REASON del_reason)
/*!<
  \Description: delete a cref based on signup policy
  \Parameters:
    \cat_handle-catalog_handle
    \prog_handle-program handle
    \was_deleted-was program deleted
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_DeleteProgramByPolicy)
    XBOOL should_delete=XFALSE;                         /*should program be deleted*/
    XSTATUS stat=X_OK;                                  /*function status*/
    XSIGNUP_OBJ *this;                              /*this object*/

 #if(0)
 #ifdef XTVSER_CONFIG_PROJECT_DBS
    F_XBOOKING_TYPE booking_type;   /* type of new program*/
 #endif
 #endif

    this=XSIGNUP_GetThis ();

    /*check if program can be deleted*/
    stat=this->table.should_program_delete_func (cat_handle,prog_handle,del_action,&should_delete);
    if ((stat==X_OK)&&(should_delete==XTRUE)){
        stat=this->table.del_prog_by_reason_func (cat_handle,prog_handle,del_reason);
    }
#if defined(XTVSER_FEATURE_EMD_SUPPORT) && defined(XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT)
    else if (stat==X_OK)
    {
        stat = XSIGNUP_UnlinkTranscodePrograms(cat_handle,prog_handle,this->transcode_cat_handle);
    }
#endif


#if(0) /* CR229 has been undone to fix the CQ670387 */
#ifdef XTVSER_CONFIG_PROJECT_DBS
    /*
     * CR229
     *Need to change the booking type for recorded event. The booking type of recorded events will be modified (to Series)while cancelling the
     * signup & retain the episode.
    */
    else if ( del_action != E_XSIGNUP_DELETION_ACTION_NONE )
    {
        stat=XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE,(XULONG *)&booking_type );


        if ( (stat == X_OK ) && \
            (booking_type ==  (F_XBOOKING_TYPE_SERIES |F_XBOOKING_TYPE_RECURRING ) ) )
        {
            booking_type = F_XBOOKING_TYPE_SERIES;
            stat=XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, (XULONG )booking_type );
        }
    }
#endif
#endif
    return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_InitCridresState (XSIGNUP_LIST_HANDLE signup_list_handle)
/*!<
  \Description: add crids to crid resolver.
  \Parameters:
	\signup_list_handle-db view handle
  \Returns: X_OK if no fatal error, error otherwise
\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(XSIGNUP_InitCridresState)
	/*XBOOL is_delete=XFALSE;	*/					/*is signup found and deleted*/
	XSIGNUP_HANDLE new_handle;						/*for iteration*/
	XSIGNUP_HANDLE old_handle;						/*for iteration*/
	XBOOL is_del=XFALSE;							/*is signup deleted*/
	XSTATUS stat=X_OK;								/*function status*/
	XSTATUS lock_stat=X_ERROR;						/*signup db lock status*/
	int i=0;										/*for debug*/
	XSIGNUP_OBJ* this;								/*this object*/

	this=XSIGNUP_GetThis ();

	XDEBUG_LOW_REPORT_1(0u, "0x%x\n",stat);

	if (stat==X_OK){
		lock_stat=XSIGNUP_DB_WriteLock (this->client);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	/*start iterating db*/
	if (stat==X_OK){
		stat=XSIGNUP_FindFirstInternal (signup_list_handle,&new_handle);
	}
	while (stat==X_OK){
		is_del=XFALSE;
		/*check if needs to be deleted*/
		stat=XSIGNUP_IsDel (signup_list_handle,new_handle,&is_del);
		if (stat==X_OK){
			if (is_del==XFALSE){
				stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,new_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,E_XPUSHCRDFSM_STATE_TO_ADD);
			}
			else {
				stat=XSIGNUP_SetPropNumberInternal (signup_list_handle,new_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,E_XPUSHCRDFSM_STATE_OUT_CRIDRES);
			}
		}
		/*no deletion is done here- wait for queue to do delete*/
		i++;
		if (stat==X_OK){
			old_handle=new_handle;
			stat=XSIGNUP_FindNextInternal (signup_list_handle,old_handle,&new_handle);
		}
	}/*end of if deleted*/
	/*when finished set stat to true*/
	if (stat==W_XSIGNUP_NO_ITEM){
		stat=X_OK;
	}
	if (lock_stat==X_OK){
		lock_stat=XSIGNUP_DB_WriteUnlock (this->client);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
XSTATUS XSIGNUP_Queue ()
/*!<
  \Description: handle queue.
 \Returns: X_OK if no fatal error, error otherwise
\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(XSIGNUP_Queue)	XSTATUS stat=X_OK;								/*function status*/
	XSTATUS lock_stat=X_ERROR;						/*signup db lock status*/
	XSTATUS cridres_stat=X_OK;						/*cridres status */
	XSIGNUP_LIST_HANDLE signup_list_handle;			/*signup list handle*/
	XSIGNUP_OBJ *this;								/*this object*/
	XSIGNUP_HANDLE new_handle;						/*for iteration*/
	XSIGNUP_HANDLE old_handle;						/*for iteration*/
	int i=0;	/*for debug*/
	static XBOOL first=XTRUE;

	stat=XSIGNUP_GetFatalError ();
	this=XSIGNUP_GetThis ();

	//XDEBUG_LOW_REPORT_3(0u, "signup:%d,cridres:%d,0x%x\n",this->xsignup_ready,this->cridres_ready,stat);

	/*if not ready yet- can''t call cridres*/
	if ((this->xsignup_ready==XFALSE)||(this->cridres_ready==XFALSE)){
		return stat;
	}
//to delete old failed programs

#ifndef   XTVSER_FEATURE_SAFE_REMOVAL
	if (first==XTRUE){
		XDEBUG_LOW_REPORT_0(0u, "do psc checkup again\n");
		stat=XSIGNUP_PSCCheckup (this->internal_signup_handle);
			first=XFALSE;
	}

#endif

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
    if (XsignUpQueueEntered == XTRUE){
        XDEBUG_LOW_REPORT_0(0u, "do psc checkup again\n");
        stat=XSIGNUP_PSCCheckup (this->internal_signup_handle);
        XsignUpQueueEntered=XFALSE;

    }
#endif

	signup_list_handle=this->queue_signup_handle;

	if (stat==X_OK){
		stat=XPUSHCRDFSM_ResetDelayTimer (XFALSE);
	}

	/*start iterating db*/
	if (stat==X_OK){
		stat=XSIGNUP_FindFirst (signup_list_handle,&new_handle);
	}

	while (stat==X_OK){
		if (stat==X_OK){
			lock_stat=XSIGNUP_WriteLock (signup_list_handle);
		}
		if ((lock_stat!=X_OK)&&(stat==X_OK)){
			stat=lock_stat;
		}
		if (stat==X_OK){
			stat=XSIGNUP_DB_SetHandle (signup_list_handle,new_handle);
		}
		if ((stat==X_OK)&&(cridres_stat!=E_CRIDRES_LIST_IS_FULL)){
			stat=XPUSHCRDFSM_HandleEvent (signup_list_handle,new_handle,E_XPUSHCRDFSM_EVENT_CRIDRES,(XSTRING)"queue",&cridres_stat);
		}
		/*if cridres stat isnt a real error -stat should stay ok,
		otherwise it should equal cridres*/
		if (cridres_stat==E_CRIDRES_LIST_IS_FULL){
			XDEBUG_LOW_REPORT_1(0u, "CRIDRES QUEUE IS FULL:0x%x\n",cridres_stat);
		}
		/*if crid is wrong format*/
		if ((stat==X_OK)&&(cridres_stat==E_CRIDRES_WRONG_FORMAT)){
			XDEBUG_LOW_REPORT_1(0u, "CRID FORMAT IS WRONG:0x%x\n",cridres_stat);
			stat=XSIGNUP_CommitDeleteItem (signup_list_handle,new_handle);
			XPUSH_ASSERT (cridres_stat!=E_CRIDRES_WRONG_FORMAT);
			cridres_stat=X_OK;
		}
		if (stat==X_OK){
			old_handle=new_handle;
			stat=XSIGNUP_FindNextInternal (signup_list_handle,old_handle,&new_handle);
		}
		i++;
		if (lock_stat==X_OK){
			lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
		}
		if ((lock_stat!=X_OK)&&(stat==X_OK)){
			stat=lock_stat;
		}
	}
	/*if list is full set timer*/
	if (cridres_stat == E_CRIDRES_LIST_IS_FULL ){
		/*might need to set here a timer */
		stat=XPUSHCRDFSM_ResetDelayTimer (XTRUE);
	}

	/*end of if deleted*/
	/*when finished set stat to true*/
	if (stat==W_XSIGNUP_NO_ITEM){
		stat=X_OK;
	}


	return stat;
}

/*---------------------------------------------------------------------------*/
#if 0
PRVFUNC XSTATUS XSIGNUP_getDebugStr (
	_in_ XULONG		info,
	_out_ XUCHAR* str
)
/*!<
  \Description: return a debug string.
  \Parameters:
	\info-code number
	\str-a debug string
  \Returns: X_OK if no fatal error, error otherwise
\*---------------------------------------------------------------------------*/

{
		XDEBUG_DEFINE_FUNC(XSIGNUP_getDebugStr)
	XSTATUS stat=X_OK;
	switch (info){
		case XSIGNUP_ADD_DEBUG_ID:
			strncpy ((char*)str,(char*)"XSIGNUP_ADD:",XSIGNUP_DEBUG_SIZE);
		break;
		case XSIGNUP_DELETE_DEBUG_ID:
			strncpy ((char*)str,(char*)"XSIGNUP_DEL:",XSIGNUP_DEBUG_SIZE);
		break;
		case XSIGNUP_FIND_DEBUG_ID:
			strncpy ((char*)str,(char*)"XSIGNUP_FIND:",XSIGNUP_DEBUG_SIZE);
		break;
		case XSIGNUP_FIND_ID_DEBUG_ID:
			strncpy ((char*)str,(char*)"XSIGNUP_HANDLE:",XSIGNUP_DEBUG_SIZE);
		break;
		default:
			sprintf ((char*) str,(char*)"XSIGNUP_UN:%ld",info);
		break;
	}
	if ((info<XSIGNUP_FIRST_DEBUG_ID)||(info>XSIGNUP_LAST_DEBUG_ID)){
		XDEBUG_ERROR_1(0u, "XSIGNUP_getDebugStr:ERROR:%d\n",info);
	}
	str [XSIGNUP_DEBUG_SIZE-1]= '\0';
	return stat;
}
#endif

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_GetSeriesFilterFunc (XSIGNUP_RESOLVE_FILTER_FUNC *func){

/*!<
  \Description: return series filter func
  \Parameters:
  \func-filter function
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XSIGNUP_GetSeriesFilterFunc)
	XSTATUS stat=X_OK;
	XSIGNUP_OBJ *this;

	*func=XNULL;
	this=XSIGNUP_GetThis ();
	*func=this->table.resolve_filter_func;

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_DBCleanup (XSIGNUP_LIST_HANDLE signup_list_handle)
/*!<
  \Description: check if signups has expired, and delete them
  \Parameters:
  \signup_list_handle-handle to db
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(XSIGNUP_DBCleanup)
	XSTATUS stat=X_OK;					/*status of function*/
	int counter=0;

	stat=XSIGNUP_GetFatalError ();
	//this=XSIGNUP_GetThis ();

	/*delete all expired*/
	if (stat==X_OK){
		stat=XSIGNUP_DeleteByCond (signup_list_handle,E_XSIGNUP_DELETE_COND_IF_EXPIRED);
	}/*need to run*/
//debug -see status
	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_1(0u, "after delete by cond:0x%x\n",stat);
	}
	/*cleanup all expired signups*/
	if (stat==X_OK){
		stat=XSIGNUP_CheckDeleteLoop (signup_list_handle);
	}
	//debug -see status
	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_1(0u, "after check delete loop:0x%x\n",stat);
	}
	/*if loop failed due invalid handle try few more times*/
	while ((stat==E_XSIGNUP_INVALID_HANDLE)&&(counter<5)){
		XDEBUG_LOW_REPORT_2(0u, "ERROR in deleting from db:%d,0x%x\n",counter,stat);
		stat=XSIGNUP_CheckDeleteLoop (signup_list_handle);
		counter++;
	}
	if (stat==E_XSIGNUP_INVALID_HANDLE){
		XDEBUG_LOW_REPORT_0(0u, "failed to finish deleting signups\n");
		stat=X_OK;
	}
	return (stat);
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_Timer (ALARM_REL* data)
/*!<
  \Description: xsignup manager timer callback function, which sends internal message
  \Parameters:
  \Returns: X_OK if ok, error other wise
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(XSIGNUP_Timer)
	XSTATUS stat=X_OK;
	XMSG msg;

	if (stat==X_OK){
		msg.XCLASS=XSIGNUP_NOTIFY_CLASS;
		msg.XTYPE=E_XSIGNUP_MSG_TYPE_TIMER;
		stat=XPUSHSEQ_Notify (&msg);
	}

	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XLONG XSIGNUP_HandleCmp (
_in_ XSIGNUP_HANDLE 		signup_handle1,
_in_ XSIGNUP_HANDLE 		signup_handle2
)
/*!<
  \Description: compare 2 handles
  \Parameters:
  \signup_handle1-handle to signup entry
  \signup_handle2-handle to signup entry
  \Returns: 0 if equal, other value otherwise
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_HandleCmp)
	XLONG dif;
	dif =(XLONG) signup_handle1.id-signup_handle2.id;
	if (dif ==0){
		dif=(XLONG) signup_handle1.row-signup_handle2.row;
	}
	return dif;
}



/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_IsCridEqual (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									_in_ XSIGNUP_HANDLE signup_handle,
									_in_ XPUSH_CRID* p_crid,
									_out_ XBOOL *pEqual)
/*!<
  \Description: compares stored crid, with new crid
  \Parameters:
  \signup_list_handle-signup db handle
  \signup_handle-handle to entry
  \crid-the crid to compre too
  \pSame-is 2 crids are equal
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_IsCridEqual)
	XSTATUS stat=X_OK;
	XULONG hashed_temp_crid;
	XULONG hashed_crid;
	//XPUSH_CRID temp_crid;
	XUCHAR temp_crid_buf [CRID_BUF_DB_SIZE];
	*pEqual=XFALSE;


	stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,
		E_XSIGNUP_PACK_PROP_HASHED_CRID,(XULONG *)&hashed_temp_crid);

	if (stat==X_OK){
		stat=XSIGNUP_HashCrid (p_crid,&hashed_crid);
	}
	if ((stat==X_OK)&&(hashed_crid==hashed_temp_crid)){
		stat=XSIGNUP_GetPropStringInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_CRID,(XSTRING)temp_crid_buf);

		temp_crid_buf[CRID_BUF_DB_SIZE-1] = '\0';
		/* [SY@NDS, 30/06/05] Added for SkyLA */
		/* reuse of expired crids is allowed. We will not be able to find those expired
		 * crids in the signup database, as they are supposed to be concatenated to their
		 * expiration date. Note that we compare between two crids that may differ in their
		 * size */
		if ( (stat==X_OK)&&(strcmp((const char*)p_crid->buf,(const char*)temp_crid_buf)==0) ){
			*pEqual=XTRUE;
		}
	}
	return stat;
}

/*=============================================================*/
PRVFUNC XSTATUS XSIGNUP_HashCrid (XPUSH_CRID* p_crid,XULONG *pHashed){
	XDEBUG_DEFINE_FUNC(XSIGNUP_HashCrid)
	XSTATUS stat		= X_OK;

#ifdef XPUSH_CONFIG_DEBUG_ON
	XUCHAR  partial_crid [XPUSH_PARTIAL_CRID_LENGTH];
#endif /*XPUSH_CONFIG_DEBUG_ON*/

	int i =0;
	int len=0;
	len=(int)strlen ((char *)p_crid->buf);

	/*MF@NDS: cq136967 note: you must not change the hash function-
	unless you do rollforward and rollback code!*/
	*pHashed=0;
	for (i=0;i<len;i++){
	    *pHashed = ((*pHashed*0xf)+p_crid->buf[i])%0xffffffff;
	}

#ifdef XPUSH_CONFIG_DEBUG_ON
	partial_crid[0] = '\0';
	XPUSHUTIL_CutCrid(p_crid,partial_crid);
	XDEBUG_HIGH_REPORT_3(0u, "partial_crid: %s, len:%d,hash:0x%x\n",partial_crid,len,*pHashed);
#endif /*XPUSH_CONFIG_DEBUG_ON*/
	return stat;
}
/*--------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_PSCCheckup (XSIGNUP_LIST_HANDLE signup_list_handle)
/*!<
  \Description: pass on all psc programs which relate xpush client
  \Parameters:
  \Returns: X_OK if ok, error otherwise
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_PSCCheckup)
	XSIGNUP_OBJ* this;						/*this object*/
	XCATHANDLE cat_handle;					/*catalog handle*/
	XPROGHANDLE prog_handle;				/*program handle*/
	XEVENT_STATUS event_status;				/*event status of program*/
	XPROGRAM_ID prog_id;					/*program id*/
	XLONG i=0;								/*counter*/
	XULONG num=0;							/*num items*/
	XSTATUS stat=X_OK;						/*function status*/
	XSTATUS cat_lock_stat=X_ERROR;			/*program handle status*/
	XSTATUS signup_lock_stat=X_ERROR;			/*criddb lock status*/
	XMSG msg;
	XBOOL is_xpush_notify;


	this=XSIGNUP_GetThis ();


	cat_handle=this->pvr_xpush_client_handle;
	XDEBUG_LOW_REPORT_1(0u, "before loop:0x%x\n",stat);

		/*lock criddb*/
		if (stat==X_OK){
			signup_lock_stat=XSIGNUP_ReadLock (signup_list_handle);
		}
		if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
			stat=signup_lock_stat;
		}
		/*lock catalog */
		if (stat==X_OK){
			cat_lock_stat=XCATALOG_Lock (cat_handle);
		}
		if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
			stat=cat_lock_stat;
		}
		/*num items*/
		if (stat==X_OK){
		stat=XCATALOG_GetNumItems (cat_handle,&num);
		}
		if (stat==X_OK){
		i=(XLONG) num-1;
		XDEBUG_LOW_REPORT_1(0u, "loop from %d to 0\n",i);
		}
		/*current loop*/
	while ((stat==X_OK)&&(i>=0)){
			msg.XCLASS =XSIGNUP_NOTIFY_CLASS;
			/*get catalog item*/
			if (stat==X_OK){
				stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);
			}
			if (stat==X_OK){
				stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
			}
			/*get event status*/
			if (stat==X_OK){
				stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);
			}
		XDEBUG_LOW_REPORT_3(0u, "%d:id=%d,0x%x\n",i,prog_id,stat);
			/*if event failed handle it*/
			if ((stat==X_OK)&&
			((event_status==E_XEVENT_STAT_RECORDING)||
			(event_status==E_XEVENT_STAT_PARTIAL_RECORDING))){
		    /*NOTE !!!!! should we handle this synchronichlly or not?!*/
			msg.XTYPE=E_XCATALOG_NOTIFY_PROGRAM_RECORD_START;
			msg.PVR_MSG_PROGRAM_ID=prog_id;
			stat=XPUSHEVNFY_HandleRecord (&msg,signup_list_handle,cat_handle,prog_handle);
		}
		else if ((stat==X_OK)&&
				((event_status==E_XEVENT_STAT_RECORDED)||
				(event_status==E_XEVENT_STAT_PARTIAL_RECORDED))){
			    /*NOTE !!!!! should we handle this synchronichlly or not?!*/

				stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_XPUSH_STATUS_NOTIFY_SIGNUP, (XBOOL*)&is_xpush_notify);

				if((stat == X_OK) && is_xpush_notify == XFALSE )
				{
					msg.XTYPE=E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP;
					msg.PVR_MSG_PROGRAM_ID=prog_id;
					stat=XPUSHEVNFY_HandleRecord (&msg,signup_list_handle,cat_handle,prog_handle);
				}
			}
			else if ((stat==X_OK)&&
				(event_status==E_XEVENT_STAT_FAILED_RECORDING)){
					/*NOTE !!!!! should we handle this synchronichlly or not?!*/
				stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_XPUSH_STATUS_NOTIFY_SIGNUP, (XBOOL*)&is_xpush_notify);

				if((stat == X_OK) && is_xpush_notify == XFALSE )
				{
					msg.XTYPE=E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL;
					msg.PVR_MSG_PROGRAM_ID=prog_id;
					stat=XPUSHEVNFY_HandleRecord (&msg,signup_list_handle,cat_handle,prog_handle);
				}
			}/*got policy*/
			else if (stat==W_XSIGNUP_NO_ITEM){
				XDEBUG_LOW_REPORT_1(0u, "not found:0x%x\n",stat);
			               stat=X_OK;
			}/*if signup not exist*/
			/* maybe here-think how to treat:E_XSIGNUP_INVALID_HANDLE*/
			else if (stat==E_XSIGNUP_INVALID_HANDLE){
				XDEBUG_LOW_REPORT_1(0u, "signup don't exist:0x%x\n",stat);
			               stat=X_OK;
			}/*if signup don't exist*/
			if (stat !=X_OK){
				XDEBUG_ERROR_2(0u, "PscCheckUp:prog:%d,err:0x%x\n",prog_id,stat);
				stat=X_OK;
			}
		i--;
	}
		/*unlock catalog-after loop*/
		if (cat_lock_stat==X_OK){
			cat_lock_stat=XCATALOG_Unlock (cat_handle);
		}
		if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
			stat=cat_lock_stat;
		}
		/*unlock criddb*/
		if (signup_lock_stat==X_OK){
			signup_lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
		}
		if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
			stat=signup_lock_stat;
		}

	//XDEBUG_HIGH_REPORT_1(0u, "max range in XSIGNUP_PscCheckUp=%d mili\n",max_range*10);



	return stat;
}


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_CommitItem ( _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
									_in_ XSIGNUP_HANDLE signup_handle){
/*!<
  \Description: commit change to db
  \Parameters:
      \- signup_list_handle : db view
      \- signup_handle : signup entry handle
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XSIGNUP_CommitItem)
	XSTATUS stat=X_OK;
	/*XSTATUS lock_stat=X_ERROR;*/

	if (stat==X_OK){
		stat=XSIGNUP_DB_Clever_Refresh (signup_list_handle,signup_handle);
	}
	return stat;

}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_FindFirstInternal (
            _in_  XSIGNUP_LIST_HANDLE       signup_list_handle,
            _out_ XSIGNUP_HANDLE   *pNew_handle)

/*!<
  \Description: find first entry , without locking
  \Parameters:
  \signup_list_handle-signup db handle
  \new_handle-new handle
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FindFirstInternal)
	XSTATUS stat=X_OK;						/*function status*/

	if (stat==X_OK){
		stat=XSIGNUP_DB_First (signup_list_handle);
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_GetHandle (signup_list_handle,pNew_handle);
	}
	return stat;

}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_FindNextInternal (
            _in_  XSIGNUP_LIST_HANDLE       signup_list_handle,
            _in_  XSIGNUP_HANDLE   old_handle,
            _out_ XSIGNUP_HANDLE   *pNew_handle)

/*!<
  \Description: find next entry , without locking
  \Parameters:
  \signup_list_handle-signup db handle
  \old_handle-previous signup handle
  \new_handle-new handle
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FindNextInternal)
	XSTATUS stat=X_OK;						/*function status*/

	if (stat==X_OK){
		stat=XSIGNUP_DB_SetHandle (signup_list_handle,old_handle);
	}
	if(stat==X_OK){
		stat=XSIGNUP_DB_Next (signup_list_handle);
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_GetHandle (signup_list_handle,pNew_handle);
	}

	return stat;

}
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_GetPropCridInternal (
	_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
	_in_ XSIGNUP_HANDLE				signup_handle,
	_out_ XPUSH_CRID				*crid)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_GetPropCridInternal)
	XSTATUS stat=X_OK;
	XUCHAR crid_buf [CRID_BUF_DB_SIZE];

	stat=XSIGNUP_GetPropStringInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_CRID,(XSTRING)crid_buf);
	if (stat==X_OK){
		strncpy ((char*) (crid->buf), (char*)crid_buf, XPUSH_CRID_BUF_SIZE);
		crid->buf [XPUSH_CRID_BUF_SIZE-1]= '\0';
	}
	return stat;
}
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_SetPropStringInternal (
_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,
_in_ E_XSIGNUP_PROP			prop,
_in_ XSTRING					str
)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SetPropStringInternal)	XSTATUS stat=X_OK;
	/*XSTATUS lock_stat=X_ERROR;*/

	stat=XSIGNUP_GetFatalError ();

	switch (prop){
	case E_XSIGNUP_PROP_CRID:
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	    if ((NULL != str) && (strlen((char*)str) > CRID_BUF_DB_SIZE) )
		{
			str[CRID_BUF_DB_SIZE-1] = '\0';
			XDEBUG_LOW_REPORT_1(0u, "CRID String prop is chopped: %s \n",str);
		}
		break;
#else
		stat=E_XSIGNUP_CANT_SET_PROP;
		break;
#endif



		/*[YS@NDS 04/05/06], CQ 77039: Add defensive code */
	case E_XSIGNUP_PROP_SHORT_NAME:
	    if (strlen((char*)str) > SIGNUP_SHORT_NAME_SIZE)
		{
			str[SIGNUP_SHORT_NAME_SIZE-1] = '\0';
			XDEBUG_LOW_REPORT_1(0u, "Short name prop is chopped: %s \n",str);
		}
		break;
	case E_XSIGNUP_PROP_LONG_NAME:
		if (strlen((char*)str) > SIGNUP_LONG_NAME_SIZE)
		{
			str[SIGNUP_LONG_NAME_SIZE-1] = '\0';
			XDEBUG_LOW_REPORT_1(0u, "Long name prop is chopped: %s \n",str);
		}
		break;
		/* -- End if Change -- */
  default:
		break;
	}

	if (stat==X_OK){
		stat=XSIGNUP_DB_SetHandle (signup_list_handle,signup_handle);
	}
	if (stat ==X_OK){
		stat=XSIGNUP_DB_SetString (signup_list_handle,prop,str);
	}

	return stat;
}
/*===========================================================================*/
PKGFUNC  XSTATUS XSIGNUP_GetPropStringInternal (
                            _in_ XSIGNUP_LIST_HANDLE        signup_list_handle,
                            _in_ XSIGNUP_HANDLE             signup_handle,
                            _in_ E_XSIGNUP_PROP             prop,
                            _out_ XSTRING                   str
)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_GetPropStringInternal)   XSTATUS stat=X_OK;

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    XUSHORT pProp_size=0;
    XPROP_TYPE pProp_type=E_XPROP_TYPE_UNDEF;
    DBP_XTV_CONTENT_ELEMENT  content_element;
    DBP_XTV_CONTENT_PROPERTY prop_list[1];
    XDATA   value;

    if (isSignupSyncInProgress == XFALSE)
    {
        /* As of now, retaining the read from xdb. */
        /* The value will be replaced by the value from sqlite db if emd is on */
        INIT_DBP_XTV_CONTENT_ELEMENT(content_element,prop_list,1);

        value.data =str;

        /* For reading the string properties from data provider , we need to pass the length of the required string */
        /* Get the length of the property from xdb */
        stat= XSIGNUP_GetPropertyInfo (signup_list_handle, prop, &pProp_size, &pProp_type);

        if (stat == X_OK && pProp_type == E_XPROP_TYPE_STRING) {
            value.length=pProp_size;
        }

        prop_list[0].property_value.priv_value.priv_value = value.data;
        prop_list[0].property_value.priv_value.size = value.length;
        stat = SIGNUP_GetFromSqliteDB(signup_list_handle,signup_handle,prop,&content_element);
        value.length = prop_list[0].property_value.priv_value.size;
    }
    else
#endif
    {
        if (stat==X_OK){
            stat=XSIGNUP_DB_SetHandle (signup_list_handle,signup_handle);
        }
        if (stat ==X_OK){
            stat=XSIGNUP_DB_GetString (signup_list_handle,prop,str);
        }
    }

    return stat;
}
/*===========================================================================*/

PKGFUNC  XSTATUS XSIGNUP_SetPropDataInternal (
_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,
_in_ E_XSIGNUP_PROP				prop,
_in_ XDATA						*val
)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SetPropDataInternal)	XSTATUS stat=X_OK;

	if (stat==X_OK){
		stat=XSIGNUP_DB_SetHandle (signup_list_handle,signup_handle);
	}
	if (stat ==X_OK){
		stat=XSIGNUP_DB_SetData (signup_list_handle,prop,*val);
	}

	return stat;
}

/*===========================================================================*/
PKGFUNC  XSTATUS XSIGNUP_GetPropDataInternal (
                                _in_ XSIGNUP_LIST_HANDLE        signup_list_handle,
                                _in_ XSIGNUP_HANDLE             signup_handle,
                                _in_ E_XSIGNUP_PROP             prop,
                                _out_ XDATA                     *pVal
                                )
{

    XDEBUG_DEFINE_FUNC(XSIGNUP_GetPropDataInternal) XSTATUS stat=X_OK;

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    DBP_XTV_CONTENT_ELEMENT  content_element;
    DBP_XTV_CONTENT_PROPERTY prop_list[1];
#endif

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    if (isSignupSyncInProgress == XFALSE)
    {
        /* printf ("value of data  prop  %d read \n",prop) ; */
        INIT_DBP_XTV_CONTENT_ELEMENT(content_element,prop_list,1);
        prop_list[0].property_value.priv_value.priv_value = pVal->data;
        prop_list[0].property_value.priv_value.size = pVal->length;
        stat = SIGNUP_GetFromSqliteDB(signup_list_handle,signup_handle,prop,&content_element);
        pVal->length = prop_list[0].property_value.priv_value.size;
    }
    else
#endif
    {
        if (stat==X_OK){
            stat=XSIGNUP_DB_SetHandle (signup_list_handle,signup_handle);
        }
        if (stat ==X_OK){
            stat=XSIGNUP_DB_GetData (signup_list_handle,prop,pVal);
        }
    }

    return stat;
}

/*===========================================================================*/
PKGFUNC  XSTATUS XSIGNUP_SetPropNumberInternal (
_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,
_in_ E_XSIGNUP_PROP				prop,

_in_ XULONG						num
)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SetPropNumberInternal)
	XSTATUS stat=X_OK;
	XBOOL is_manrec=XFALSE;

#ifdef XPUSH_CONFIG_PVOD
	XBOOL is_present=XFALSE;
#endif
	switch (prop){
	case E_XSIGNUP_PROP_AUTO_ID:
		stat=E_XSIGNUP_CANT_SET_PROP;
		break;
	case E_XSIGNUP_PROP_BOOKING_TIME:
		stat=E_XSIGNUP_CANT_SET_PROP;
		break;
	case E_XSIGNUP_PROP_NUM_CONTENT:
		if (num==0){
			stat=E_XSIGNUP_CANT_SET_PROP;
		}
		break;
	/* Remove this ifdef when this function is exported to the 37 API in DTV and YES*/
#ifdef XPUSH_CONFIG_SUPPORT_XQUOTA_IS_PRESENT
	case E_XSIGNUP_PROP_DISK_QUOTA:
		stat=XQUOTA_IsPresent ((XQUOTA_ID) num,&is_present);
		if ((stat==X_OK)&&(is_present==XFALSE)){
			stat=E_XSIGNUP_CANT_SET_PROP;
			XDEBUG_LOW_REPORT_2(0u, "no quota:%d,0x%x\n",num,stat);
		}
#endif /*XPUSH_CONFIG_SUPPORT_XQUOTA_IS_PRESENT*/
  default:
		break;
	}

	if (stat==X_OK){
		stat=XSIGNUP_DB_SetHandle (signup_list_handle,signup_handle);
	}
	if (stat ==X_OK){
		stat=XSIGNUP_DB_SetNum (signup_list_handle,prop,num);
	}
	/*after setting*/
	switch (prop){
		case E_XSIGNUP_PROP_EXPIRE_TIME:
			/*if not a manrec signup expire should equal old expire for rollback*/
			if (stat==X_OK){
				stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,	E_XSIGNUP_PACK_PROP_MANREC,&is_manrec);
			}
			if ((stat==X_OK)&&(is_manrec==XFALSE)){
				stat=XSIGNUP_DB_SetNum (signup_list_handle,E_XSIGNUP_PACK_PROP_EXPIRE_TIME_OLD,num);
			}
		break;
		default:
		break;
	}
	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_3(0u, "ERROR:prop:%d,val:%d,0x%x\n",prop,num,stat);
	}

	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropNumberInternal (
                                _in_ XSIGNUP_LIST_HANDLE        signup_list_handle,
                                _in_ XSIGNUP_HANDLE             signup_handle,
                                _in_ E_XSIGNUP_PROP             prop,
                                _out_ XULONG                    *pNum
                                )
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_GetPropNumberInternal)   XSTATUS stat=X_OK;
#ifdef XTVSER_FEATURE_EMD_SUPPORT
    DBP_XTV_CONTENT_ELEMENT  content_element;
    DBP_XTV_CONTENT_PROPERTY prop_list[1];
    prop_list[0].property_value.integer_value =0;
#endif

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    if (isSignupSyncInProgress == XFALSE)
    {
        /* As of now, retaining the read from xdb. */
        /* The value will be replaced by the value from sqlite db if emd is on */

        INIT_DBP_XTV_CONTENT_ELEMENT(content_element,prop_list,1);
        /* printf ("value of prop  %d read from xdb is 0x%x  \n",prop,*pNum) ; */
        stat = SIGNUP_GetFromSqliteDB(signup_list_handle,signup_handle,prop,&content_element);
        /* printf ("value of prop  %d read from sqlite  is 0x%x  \n",prop,prop_list[0].property_value.integer_value) ; */
        *pNum = (XULONG)prop_list[0].property_value.integer_value;
    }
    else
#endif
    {
        if (stat==X_OK){
            stat=XSIGNUP_DB_SetHandle (signup_list_handle,signup_handle);
        }
        if (stat ==X_OK){
            stat=XSIGNUP_DB_GetNum (signup_list_handle,prop,pNum);
        }
        if (stat !=X_OK){
            XDEBUG_LOW_REPORT_2(0u, "prop:%d,0x%x\n",prop,stat);
        }
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetPropBoolInternal (
_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,
_in_ E_XSIGNUP_PROP			prop,
_in_ XBOOL						val
)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SetPropBoolInternal)
	XSTATUS stat=X_OK;

	if (stat==X_OK){
		stat=XSIGNUP_DB_SetHandle (signup_list_handle,signup_handle);
	}
	if (stat ==X_OK){
		stat=XSIGNUP_DB_SetBool (signup_list_handle,prop,val);
	}

	return stat;
}
/*===========================================================================*/
PKGFUNC  XSTATUS XSIGNUP_GetPropBoolInternal (
                            _in_ XSIGNUP_LIST_HANDLE        signup_list_handle,
                            _in_ XSIGNUP_HANDLE             signup_handle,
                            _in_ E_XSIGNUP_PROP         prop,
                            _out_ XBOOL                     *pVal
                            )
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_GetPropBoolInternal)
    XSTATUS stat=X_OK;

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    DBP_XTV_CONTENT_ELEMENT  content_element;
    DBP_XTV_CONTENT_PROPERTY prop_list[1];
#endif

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    if (isSignupSyncInProgress == XFALSE)
    {
        INIT_DBP_XTV_CONTENT_ELEMENT(content_element,prop_list,1);
        stat = SIGNUP_GetFromSqliteDB(signup_list_handle,signup_handle,prop,&content_element);
        *pVal = (XBOOL)prop_list[0].property_value.integer_value;
    }
    else
#endif
    {
        if (stat==X_OK){
            stat=XSIGNUP_DB_SetHandle (signup_list_handle,signup_handle);
        }
        if (stat ==X_OK){
            stat=XSIGNUP_DB_GetBool (signup_list_handle,prop,pVal);
        }
        if (stat !=X_OK){
            XDEBUG_LOW_REPORT_2(0u, "prop:%d,0x%x\n",prop,stat);
        }
    }

    return stat;


}

/*===========================================================================*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
#ifdef XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT

/*===========================================================================*/
PUBFUNC  XSTATUS TRANSSIGNUP_GetPropNumInternal (
                            _in_ XSIGNUP_ID                 trans_signup_id,
                            _in_ EMD_TRANS_SIGNUP_PROP      prop,
                            _out_ XULONG                    *pVal
                            )
{
    XDEBUG_DEFINE_FUNC(TRANSSIGNUP_GetPropBoolInternal)
    XSTATUS stat=X_OK;

    DBP_XTV_CONTENT_ELEMENT  content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_XTV_CONTENT_PROPERTY prop_list[1]= {INITIALIZE_DBP_CONTENT_PROPERTY};

    /* Fill the properties and place holders in content element */
    INIT_DBP_XTV_CONTENT_ELEMENT(content_element,prop_list,1);

    DBP_ADD_PROP_TO_RETRIEVE_LIST(content_element, prop,content_element.num_of_properties) ;


    stat = TransSignupGetDataList(trans_signup_id,&content_element,NULL);

    /* Retrieve integer values from the content element */
    if(stat == X_OK)
    {
        stat = SignupGetIntPropValue(&content_element,prop,pVal);
    }

    XDEBUG_LOW_REPORT_3(0u,"prop = %d, *pVal = %lu, stat = %d\n",\
        prop,\
        *pVal,\
        stat);

    return stat;


}
/*===========================================================================*/
PUBFUNC  XSTATUS TRANSSIGNUP_GetTranscodePropInternal (
                            _in_ XSIGNUP_ID                 trans_signup_id,
                            _out_ XCATALOG_TRANSCODE_PROPERTIES *transcode_props
                            )
{
    XDEBUG_DEFINE_FUNC(TRANSSIGNUP_GetTranscodePropInternal)
    XSTATUS stat = XSTATUS_ERROR;

    DBP_XTV_CONTENT_ELEMENT  content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_XTV_CONTENT_PROPERTY prop_list[4] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    /* Fill the properties and place holders in content element */
    INIT_DBP_XTV_CONTENT_ELEMENT(content_element,prop_list,4);

    DBP_UPDATE_INT_CONTENT_PROP(prop_list, EMD_TRANS_SIGNUP_PROP_TRANSCODE_PROFILES,
        transcode_props->transcode_profile_id, content_element.num_of_properties);

    DBP_UPDATE_PRIV_CONTENT_PROP(prop_list,EMD_TRANS_SIGNUP_PROP_AUDIO_LANGUAGE,
        transcode_props->audio, sizeof(transcode_props->audio), content_element.num_of_properties);

    DBP_UPDATE_PRIV_CONTENT_PROP(prop_list,EMD_TRANS_SIGNUP_PROP_SUBTITLE_LANGUAGE,
        transcode_props->subtitle, sizeof(transcode_props->subtitle), content_element.num_of_properties);

    DBP_UPDATE_INT_CONTENT_PROP(prop_list, EMD_TRANS_SIGNUP_PROP_SERIES_ID,
        transcode_props->series_id, content_element.num_of_properties);

    transcode_props->trans_signup_id = trans_signup_id;

    stat = TransSignupGetDataList(trans_signup_id,&content_element,NULL);

    /* Retrieve integer values from the content element */
    if(stat == X_OK)
    {
        stat = SignupGetIntPropValue(&content_element,EMD_TRANS_SIGNUP_PROP_TRANSCODE_PROFILES,&(transcode_props->transcode_profile_id));
        stat |= SignupGetIntPropValue(&content_element,EMD_TRANS_SIGNUP_PROP_SERIES_ID,&(transcode_props->series_id));
    }

    XDEBUG_LOW_REPORT_5(0u, "transcode_profile_id = %lu, audio = %s, subtitle = %s, series_id = %lu, stat = %d\n",\
                        transcode_props->transcode_profile_id,\
                        transcode_props->audio,\
                        transcode_props->subtitle,\
                        transcode_props->series_id,\
                        stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSSIGNUP_GetTranscodeSignupFromSourceSignup (
                            _in_ XSIGNUP_ID     src_signup_id,
                            _in_ XULONG         index,
                            _out_ XSIGNUP_ID    *trans_signup_id
                            )
{
    XDEBUG_DEFINE_FUNC(TRANSSIGNUP_GetTranscodeSignupFromSourceSignup)
    XSTATUS stat = XSTATUS_ERROR;
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;

    DBP_SIGNUP_CONTENT_REQUEST content_request = INITIALIZE_DBP_SIGNUP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT content_result = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_RES_PROP_VALUE  content_res_props[1] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    DBP_XTV_CONTENT_PROPERTY content_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    XULONG  prop_id_list[] = {
                                EMD_TRANS_SIGNUP_PROP_TRANS_ID
                             };
    XDEBUG_LOW_REPORT_2(0u, "src_signup_id = %lu, index = %lu\n",src_signup_id,index);

    /* Initialize the request properties */
    content_request.content_req_prop.prop_id_list = &prop_id_list[0];
    content_request.db_type = PVRDB_DB_TYPE_TRANS_SIGNUP;
    content_request.start_index = index;

    /* Initialize the filter properties */
    DBP_UPDATE_INT_CONTENT_PROP(content_property, EMD_TRANS_SIGNUP_PROP_SRC_ID,
        src_signup_id, content_request.filter_content.num_of_properties);
    content_request.filter_content.content_property = &content_property[0];
    content_request.num_of_req_results = 1;

    /* Assign properties memory */
    DBP_UPDATE_INT_CONTENT_RES_PROP(content_res_props, trans_signup_id, content_request.content_req_prop.num_props);

    content_result.content_res_props = &content_res_props[0];

    sstatus = DBP_GetContent(&content_request, &content_result);

    stat = SYSTEM_STATUS_TO_XSTATUS(sstatus);

    if(stat == XSTATUS_OK)
    {
        XDEBUG_LOW_REPORT_3(0u, "src_signup_id = %lu, trans_signup_id = %lu, index = %lu\n",src_signup_id,*trans_signup_id,index);
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u, "DBP_GetContent failed. sstatus = %d\n",sstatus);
    }

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS TRANSSIGNUP_GetTranscodeSignupCountForSourceSignup (
                            _in_ XSIGNUP_ID                 signup_id,
                            _out_ XULONG                    *count
                            )
{
    XDEBUG_DEFINE_FUNC(TRANSSIGNUP_GetTranscodeSignupCountForSourceSignup)

    DBP_XTV_CONTENT_PROPERTY ppvr_property[1]   = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_REQUEST request             = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  result              = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_REQUEST_RESULT req_res      = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;

    if (NULL != count)
    {
        *count = 0;

        /* Request properties to get programIDs for a particular offerID */
        request.db_type = PVRDB_DB_TYPE_TRANS_SIGNUP;
        req_res.request = &request;
        request.filter_content.content_property = &ppvr_property[0];

        /* Response properties */
        req_res.result = &result;

        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_TRANS_SIGNUP_PROP_SRC_ID,
            signup_id, request.filter_content.num_of_properties);

        sstatus = DBP_GetContentCountEx(&req_res);
        if (SYSTEM_STATUS_IS_OK(sstatus))
        {
            *count = result.total_available_results;
        }
    }

    return (SYSTEM_STATUS_TO_XSTATUS(sstatus));
}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS SIGNUP_GetFromSqliteDB ( _in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,int prop,
DBP_XTV_CONTENT_ELEMENT *content_element)
{


	XSTATUS stat          = XSTATUS_OK;

	content_element->num_of_properties =0;
	content_element->content_property[0].pvr_property_id = prop;
	content_element->num_of_properties++;
	stat = SignupGetDataList(signup_list_handle, signup_handle.id,content_element,NULL);

	return stat;

}

#endif
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_GetBookingTypeName  (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											_in_ XSIGNUP_HANDLE signup_handle,
											_out_ XSTRING name){
/*!<
  \Description: get the name of the booking type
  \Parameters:
      \- signup_list_handle: handle to signup list
	  \- signup_handle: handle to a specific signup
      \- name : the name of the signup
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XSIGNUP_GetBookingTypeName)
	XSTATUS stat=X_OK;
	F_XBOOKING_TYPE type=F_XBOOKING_TYPE_UNDEF;	/*content type*/
	XBOOL is_manrec=XFALSE;						/*is manrec*/
	XULONG temp_long=0;							/*temporary long*/

	strcpy ((char*)name,"UNKNOWN");

	stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_TYPE,(XULONG *)&temp_long);
	if (stat==X_OK){
		type=(F_XBOOKING_TYPE)temp_long;
	}
//#ifdef XPUSH_CONFIG_MANREC
	if (stat==X_OK){
		stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_MANREC,&is_manrec);
	}
//#endif
	if (stat==X_OK){
		if (type & F_XBOOKING_TYPE_PUSH){
			strcpy ((char*)name,"PUSH");
		}
		else if (type & F_XBOOKING_TYPE_PULL){
		strcpy ((char*)name,"PULL");
		}
		else if (type & F_XBOOKING_TYPE_SERIES){
			strcpy ((char*)name,"SERIES");
		}
		else if (type & F_XBOOKING_TYPE_FIND){
			strcpy ((char*)name,"FIND");
		}
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
		else if (type & F_XBOOKING_TYPE_CSER){
			strcpy ((char*)name,"CSE");
		}
#endif
		else if (is_manrec==XTRUE){
			strcpy ((char*)name,"MANUAL");
		}
		else {
			XDEBUG_LOW_REPORT_2(0u, "type:0x%x,0x%x\n",type,stat);
			strcpy ((char*)name,"UNKNOWN");
		}
	}
	return stat;
}


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_SetCatalogSignupHandle (_in_ XCATHANDLE cat_handle,
											   _in_ XPROGHANDLE prog_handle,
											   _in_ XSIGNUP_HANDLE signupHandle){
/*!<
  \Description: set signup handle in catalog
  \Parameters:
      \- cat_handle : catalog handle
      \- prog_handle : program handle
      \- signupHandle : signup handle
  \Returns:
\*---------------------------------------------------------------------------*/
	XSTATUS stat=X_OK;
	if (stat==X_OK){
		stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_SIGNUP_HANDLE_ID,signupHandle.id);
	}
	if (stat==X_OK){
		stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_SIGNUP_HANDLE_ROW,signupHandle.row);
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_GetCatalogSignupHandle (_in_ XCATHANDLE cat_handle,
											   _in_ XPROGHANDLE prog_handle,
											   _out_ XSIGNUP_HANDLE *pSignupHandle){
/*!<
  \Description: get signup handle from catalog
  \Parameters:
      \- cat_handle : catalog handle
      \- prog_handle : program handle
      \- pSignupHandle : signup handle
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XSIGNUP_GetCatalogSignupHandle)
	XSTATUS stat=X_OK;

	pSignupHandle->id=XSIGNUP_ILLEGAL_ID;
	pSignupHandle->row=XSIGNUP_ILLEGAL_ROW;

	if (stat==X_OK){
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_SIGNUP_HANDLE_ID,&(pSignupHandle->id));
	}
	if (stat==X_OK){
	    stat=XCATALOG_GetPropShort (cat_handle,prog_handle,E_XCATALOG_PROP_SIGNUP_HANDLE_ROW,&(pSignupHandle->row));
	}
	/*could be that there is no value in psc*/
	if (stat==XSTATUS_NOT_INITIALIZED){
		stat=X_OK;
	}

	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_SetCatalogUcrid (_in_ XCATHANDLE cat_handle,
											   _in_ XPROGHANDLE prog_handle,
											   _in_ XPUSH_UCRID ucrid ){
/*!<
  \Description:
  \Parameters:
      \- cat_handle :
      \- prog_handle :
      \- ucrid :
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XSIGNUP_SetCatalogUcrid)	XSTATUS stat=X_OK;
	stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_UCRID,ucrid);
	return stat;
}


/*---------------------------------------------------------------------------*/

PKGFUNC XSTATUS XSIGNUP_GetCatalogUcrid (_in_ XCATHANDLE cat_handle,
											   _in_ XPROGHANDLE prog_handle,
											   _out_ XPUSH_UCRID *pUcrid ){
/*!<
  \Description:
  \Parameters:
      \- cat_handle :
      \- prog_handle :
      \- pUcrid :
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XSIGNUP_GetCatalogUcrid)	XSTATUS stat=X_OK;
	*pUcrid=0;
	stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_UCRID,pUcrid);
	/*could be that there is no value in psc*/
	if (stat==XSTATUS_NOT_INITIALIZED){
		stat=X_OK;
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS	XSIGNUP_CheckDelete (XSIGNUP_LIST_HANDLE signup_list_handle,
								 XSIGNUP_HANDLE signup_handle,
								 XSTRING str){
/*!<
  \Description: fsm-change state when deleting
  \Parameters:
      \- signup_list_handle :
      \- signup_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC(XSIGNUP_CheckDelete)
    XSTATUS stat=X_OK;
    XULONG num=0;
    E_XPUSHCRDFSM_STATE state;
    XULONG temp_long=0;
    XBOOL is_del;
#ifdef XTVSER_FEATURE_EMD_SUPPORT
    XULONG signupId= signup_handle.id;
#ifdef XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT
    XBOOL is_transcode = XFALSE;
    XULONG trans_signup_count = 0;
    XSIGNUP_ID trans_signup_id = XSIGNUP_ILLEGAL_ID;
    int i = 0;

    stat = TRANSSIGNUP_DBCleanup(signup_list_handle,signup_handle);
#endif
    XDEBUG_LOW_REPORT_1(0u, "TRANSSIGNUP_DBCleanup returned stat = %d\n",stat);
#endif
    if(stat==X_OK)
    {
        stat=XSIGNUP_IsDel (signup_list_handle,signup_handle,&is_del);
    }
    if ((stat==X_OK)&&(is_del==XTRUE)){
        stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_CRIDRES_STATE,&temp_long);
        if (stat==X_OK){
            state=(E_XPUSHCRDFSM_STATE) temp_long;
        }
        if ((stat==X_OK)&&(state==E_XPUSHCRDFSM_STATE_OUT_CRIDRES)){
            stat=XSIGNUP_countPrograms (signup_list_handle,signup_handle,&num);
        }
        XDEBUG_LOW_REPORT_5(0u, "[%d,%d]state:%d,num:%d<%12s>\n",signup_handle.id,signup_handle.row,state,num,str);
        /*if no more programs ,and state is not in cridres, delete signup*/
        if ((stat==X_OK)&&(num==0)&&(state==E_XPUSHCRDFSM_STATE_OUT_CRIDRES)){
            stat=XSIGNUP_DB_SetHandle (signup_list_handle,signup_handle);
            if (stat==X_OK){
#ifdef XTVSER_FEATURE_EMD_SUPPORT
#ifdef XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT
                /* Delete from sqlite db */
                stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_TRANSCODE,&is_transcode);
                if ((stat==X_OK) && (is_transcode==XTRUE))
                {
                    if(stat == X_OK)
                    {
                        stat = TRANSSIGNUP_GetTranscodeSignupCountForSourceSignup(signupId,&trans_signup_count);
                        XDEBUG_LOW_REPORT_2(0u, "TRANSSIGNUP_GetTranscodeSignupCountForSourceSignup returned stat:%d, trans_signup_count:%lu\n",stat,trans_signup_count);
                    }
                    if(stat == X_OK)
                    {
                        for(i=trans_signup_count-1;i >= 0;i--)
                        {
                            XDEBUG_LOW_REPORT_1(0u, "i = %d\n",i);
                            stat = TRANSSIGNUP_GetTranscodeSignupFromSourceSignup(signupId,i,&trans_signup_id);
                            XDEBUG_LOW_REPORT_2(0u, "trans_signup_id = %lu stat = %d\n",trans_signup_id,stat);
                            if((stat == X_OK) && (trans_signup_id != XSIGNUP_ILLEGAL_ID))
                            {
                                stat = DBP_DeleteProgram(PVRDB_DB_TYPE_TRANS_SIGNUP,1, &trans_signup_id);
                                XDEBUG_LOW_REPORT_1(0u, "DBP_DeleteProgram returned stat = %d\n",stat);
                            }
                        }
                    }
                }
#endif
                if(stat==X_OK)
                {
                    stat = DBP_DeleteProgram(PVRDB_DB_TYPE_SIGNUP,1, &signupId);
                }
#endif
                stat=XSIGNUP_DB_ItemRemove (signup_list_handle);
            }
            if (stat==X_OK){
                stat=XSIGNUP_CommitItem (signup_list_handle,signup_handle);
            }
            XDEBUG_LOW_REPORT_3(0u, "was removed:[%d,%d]0x%x\n",signup_handle.id,signup_handle.row,stat);
        }
    }
    return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_SignupRefresh (
									 _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									 _in_ XSIGNUP_HANDLE      signup_handle)
/*!<
 \Description: Refresh signup resolutions. This function applies the signup's
				configuration regarding future related content. It should be called after
				modifying any property that may affect future resolutions.
   \Parameters:
   \signup_list_handle - a handle to the signup database
   \signup_handle - a handle to the signup
   \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SignupRefresh)
	XDEBUG_APIENTER_0(0u, "(-)");
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", X_OK);
	return X_OK;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DeleteProgram	(_in_ XCATHANDLE cat_handle,
											_in_ XPROGHANDLE prog_handle,
									   _in_ E_XSIGNUP_DELETION_MANNER deletion_manner,
									   _in_ E_XSIGNUP_DELETION_REASON deletion_reason)
/*!<
  \Description: delete program by signup conditions
  \Parameters:
      \- cat_handle :	the catalog handle
      \- prog_handle :	the program to delete
	  \- reason_str:	reason of deletion
     \- deletion_manner: if COMPLELTE then the program will be deleted immediately
        and if HISTORY then the program will be removed to HISTORY screen.
     Note: PUSH content is NEVER removed to HISTORY screen.

  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DeleteProgram)
	XSTATUS stat=X_OK;
	XPROGRAM_ID     prog_id;	    /* for debug purposes */
	XEVENT_STATUS   ev_status;
	XBOOL			is_cancelled = XFALSE;
	XBOOL			is_deleted   = XFALSE;
	XBOOL			is_rb = XFALSE;
#if defined (XPUSH_CONFIG_DEBUG_ON) || defined (XPUSH_CONFIG_MILESTONE_DEBUG)
	XUCHAR          reason_str[32]; /* for debug */
#endif /*defined (XPUSH_CONFIG_DEBUG_ON) || defined (XPUSH_CONFIG_MILESTONE_DEBUG)*/


	stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);

	if (stat == X_OK)
	{
		switch (deletion_manner)
		{
		case E_XSIGNUP_DELETION_MANNER_COMPLETE:
			stat = XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_IS_DELETED ,&is_deleted);
			if ( (stat == X_OK) && (is_deleted == XFALSE) )
			{
#ifndef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
				/* Check if the event is part of RB */
				is_rb = CATALOG_IsReviewBufferItemByProgId(prog_id);

				/* If the events is part of RB, then only reset the Booking Status */
				if (is_rb)
				{
					stat = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, F_XBOOKING_TYPE_UNDEF);
					XDEBUG_LOW_REPORT_2(0u, "E_XCATALOG_PROP_BOOKING_TYPE set as F_XBOOKING_TYPE_UNDEF stat=0x%x prog_id=0x%x ",stat,prog_id);
				}
#endif
				stat = XCATALOG_CommitDeleteItem (cat_handle,prog_handle);
			}
			else
			{
				XDEBUG_LOW_REPORT_2(0u, "not deleting as program (id %d) is marked to delete, 0x%x\n",prog_id,stat);
			}

			break;
		case E_XSIGNUP_DELETION_MANNER_HISTORY:
			/* 1) check that the event is not CANCELLED, as these events are already in
			 * history with status CANCELLED
			 * 2) check that the event is not fail, as these are already in history
			 * with status  NOT RECORD
			 */
			stat = XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_CANCELLED ,&is_cancelled);
			if (stat == X_OK)
			{
				stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&ev_status);
			}
			if (stat == X_OK)
			{
				if ((is_cancelled == XFALSE) &&
					(ev_status != E_XEVENT_STAT_FAILED_RECORDING))
				{
					stat = XPUSHBOOKER_RemoveToHistory(cat_handle,prog_handle);
				}
				else
				{
					XDEBUG_LOW_REPORT_1(0u, "program %d was not removed to history. It is already there...",prog_handle);
				}
			}
			break;
		default:
			XDEBUG_ASSERT_ZERO("BAD DELETION MANNER...");
			break;
		} /* switch (deletion_manner) */
	} /* stat == X_OK*/

#if defined (XPUSH_CONFIG_DEBUG_ON) || defined (XPUSH_CONFIG_MILESTONE_DEBUG)
	XPUSHUTIL_GetDelReason(deletion_reason,reason_str);
#endif /*defined (XPUSH_CONFIG_DEBUG_ON) || defined (XPUSH_CONFIG_MILESTONE_DEBUG)*/

#ifdef XPUSH_CONFIG_DEBUG_ON
	XDEBUG_LOW_REPORT_4(0u, "after:prog_id: %d, deletion manner: %d,reason: %s,0x%x\n",prog_id,deletion_manner,reason_str,stat);
#endif /*XPUSH_CONFIG_DEBUG_ON*/

#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
	MIL_LOG_2(stat,XPUSH_DELETE_PROGRAM__PROG_ID_d_REASON_s, prog_id, reason_str);
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
	if (stat == XSTATUS_ASYNCHRONOUS)
	{
		stat=X_OK;
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_SchemaChange(void)
/*!<
 \Description: init relevant properties upon rollback or roll forward
 \Parameters:
 \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(XSIGNUP_SchemaChange)
	XSTATUS     stat     = X_OK;
	XULONG      old_version  = 0;
	XSIGNUP_OBJ *this;		/*this object*/


	this = XSIGNUP_GetThis ();

	/* Get the client's version */
	if (stat == X_OK)
	{
		stat = XCLIENT_GetPropNumber(this->pvr_client_id, E_XCLIENT_PROP_VERSION, &old_version);
	}

	XDEBUG_LOW_REPORT_3(0u, "old:%d,new:%d,0x%x\n",old_version,XSIGNUP_DB_VERSION,stat);

	/* If the hard coded version is greater than the current version, initialize the new schema */
	if ((stat == X_OK) && (old_version != XSIGNUP_DB_VERSION))
	{
	    XDEBUG_LOW_REPORT_2(0u, "change versions from -old:%d to new:%d\n",old_version,XSIGNUP_DB_VERSION);

		XDEBUG_ASSERT(this->table.schema_change_func != XNULL);

		if (this->table.schema_change_func != XNULL )
		{
			stat = this->table.schema_change_func(XSIGNUP_DB_VERSION,old_version);
		}

		/* Just to be on the safe side, if schema number was never set */
		if (stat == XSTATUS_NOT_INITIALIZED)
		{
			stat = X_OK;
		}

		/* Set the DB the new scheme*/
		if (stat == X_OK)
		{
		   stat = XCLIENT_SetPropNumber(this->pvr_client_id, E_XCLIENT_PROP_VERSION, XSIGNUP_DB_VERSION);
		}


	} /*(stat == X_OK) && (version != XSIGNUP_DB_VERSION)*/

	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC void XSIGNUP_IncrementPendingCRIDRESMsg ()
{
	X_NDS_OS_Enter_Critical();

	xpush_cridres_pending_messages++;

	X_NDS_OS_Exit_Critical();
}
/*---------------------------------------------------------------------------*/
PKGFUNC void XSIGNUP_DecrementPendingCRIDRESMsg ()
{
	X_NDS_OS_Enter_Critical();

	xpush_cridres_pending_messages--;

	X_NDS_OS_Exit_Critical();
}
/*---------------------------------------------------------------------------*/
PKGFUNC int XSIGNUP_GetNumOfPendingCRIDRESMsg ()
{
	/*when reading this variable we don't protect it using a semaphore because
	 *the accuracy is not important. It is possible that we will read a value
	 *that is basically larger than needed. This will result in returning an error
	 *to crid resolver, earlier than needed, but it has critical effect */
	return xpush_cridres_pending_messages;
}
#ifdef XPUSH_CONFIG_SUPPORT_MATERIAL_ID
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_FindByMID(
								  _in_   XSIGNUP_HANDLE  signup_handle,
								  _in_   XCATHANDLE      catalog_handle,
								  _in_   XUSHORT         material_id,
								  _in_   XUCHAR		     version,
								  _out_  XPROGHANDLE     *pProgram_handle)
/*!<
 \Description: find the program id of the given signup's material_id.
 \Parameters:
   \- signup_handle  : IN  The handle to the signup
   \- catalog_handle : IN  The handle to the catalog
   \- material_id    : IN  The signup's material_id
   \- version		: IN  The material id version (0 is a wild-card)
   \- pProgram_hansle: OUT The program handle if the material_id in the catalog

 \Returns:
	XSTATUS_OK    upon successful completion
	other         if an error has occurred
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FindByMID)
	XSTATUS		    stat		  = X_OK;
	XSTATUS			cat_lock_stat = X_ERROR;
	XPROGHANDLE     temp_handle   = XPROGHANDLE_ILLEGAL;
	XCATHANDLE		cat_handle;
	XSIGNUP_HANDLE  temp_signup_handle;
	XULONG		    temp_long   = 0;
	XULONG		    cat_size    = 0;
	XUSHORT		    cat_mid     = XPUSH_UNSPECIFIED_MID;
	XUCHAR          cat_version = XPUSH_UNSPECIFIED_VERSION;
	XSIGNUP_OBJ*	this;
	int	i = 0;

	XDEBUG_APIENTER_5(0u, "(XSIGNUP_HANDLE:[id:%d, row:%d], XCATHANDLE:%d, XUSHORT:%d, XUCHAR:%d)",
							signup_handle.id, signup_handle.row, catalog_handle, material_id, version);
	(*pProgram_handle) = XPROGHANDLE_ILLEGAL;

	stat = XSIGNUP_GetFatalError();
	if (stat == X_OK)
	{
		this = XSIGNUP_GetThis ();
		cat_handle = this->pvr_cat_handle;
	}

	/*lock psc*/
	if (stat == X_OK){
		cat_lock_stat = XCATALOG_Lock (cat_handle);
	}
	if ( (cat_lock_stat != X_OK) && (stat == X_OK) )
	{
		stat = cat_lock_stat;
	}
	XDEBUG_LOW_REPORT_1(0u, "catalog lock:%x\n",stat);

	if ( (stat == X_OK) && (signup_handle.id == XSIGNUP_ILLEGAL_ID) ||
		(signup_handle.row == XSIGNUP_ILLEGAL_ROW) )
	{
		stat = E_XSIGNUP_INVALID_HANDLE;
		XDEBUG_LOW_REPORT_1(0u, "illegal signup handle:0%x\n",stat);
	}
	XDEBUG_LOW_REPORT_4(0u, " signup [%d,%d], material_id = %d, version = %d\n",
		signup_handle.id,signup_handle.row,material_id,version);
	if (stat == X_OK)
	{
		stat = XCATALOG_GetNumItems(cat_handle,&cat_size);
	}
	if (stat == X_OK)
	{
		for (i = 0; ((i < cat_size) && ((*pProgram_handle) == XPROGHANDLE_ILLEGAL)) ; ++i)
		{
			stat = XCATALOG_GetItem(cat_handle,&temp_handle,i);
			if (stat == X_OK)
			{
				stat = XCATALOG_GetPropNumber(cat_handle,temp_handle,
					E_XCATALOG_PROP_MATERIAL_ID,&temp_long);
				cat_mid = (XUSHORT)temp_long;
			}
			if ( (stat == X_OK) && ((material_id > XPUSH_UNSPECIFIED_MID) &&
				(cat_mid == material_id)) )
			{
				/* version == 0 is a wild-card */
				if (version > XPUSH_UNSPECIFIED_VERSION)
				{
					stat = XCATALOG_GetPropNumber(cat_handle,temp_handle,
						E_XCATALOG_PROP_MATERIAL_ID_VERSION, &temp_long);
					cat_version = (XUCHAR)temp_long;
				}
				if ((stat == X_OK) && ((cat_version == version) ||
					(version == XPUSH_UNSPECIFIED_VERSION)))
				{
					stat = XSIGNUP_GetCatalogSignupHandle (cat_handle,temp_handle,&temp_signup_handle);
					if ( (stat == X_OK) &&
						(XSIGNUP_HandleCmp (signup_handle,temp_signup_handle) == 0) )
					{
						(*pProgram_handle) = temp_handle;
					}
				} /* (cat_version == version) */
			} /* (cat_mid == material_id) */
		} /* catalog iteration */
		XDEBUG_LOW_REPORT_1(0u, "prog handle %d\n", (*pProgram_handle));
	} /* (stat == X_OK) */

	/*lock psc*/
	if (cat_lock_stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Unlock(cat_handle);
	}
	if ( (cat_lock_stat != X_OK) && (stat == X_OK) )
	{
		stat = cat_lock_stat;
	}
	XDEBUG_LOW_REPORT_3(0u, "cat unlock:[%d,%d]%x\n",signup_handle.id,signup_handle.row,stat);
	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(XPROGHANDLE*:%d)", stat, *pProgram_handle);
	return (stat);
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_DeleteContentByCrid(
	_in_ XSIGNUP_LIST_HANDLE       signup_list_handle,
	_in_ XSIGNUP_HANDLE	           signup_handle,
	_in_ XUSHORT		           material_id,
	_in_ XUCHAR			           version,
	_in_ E_XSIGNUP_DELETION_ACTION deletion_action)
/*!<
 \Description: delete the content of the signup, without deleting the signup from the
		  	   signup database. material_id == 0 is used as a wild-card and all signup's
	           content will be deleted according to the deletion_action.
   \Parameters:
     \-signup_list_handle - handle to the signup database
	 \-signup_handle	   - handle to the signup
	 \-material_id        - event's material_id
	 \-version			   - material_id version
	 \-deletion_action    - delete all signup's content (booked and future) or delete only booked 						 events by this signup.
 \Returns:
	XSTATUS_OK         upon successful completion
	XSTATUS_ERROR      otherwise
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DeleteContentByCrid)
	XSTATUS stat		 = X_OK;		/*function status*/
	XSTATUS lock_stat	 = X_ERROR;		/*lock status*/

	XDEBUG_APIENTER_6(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XSIGNUP_HANDLE:[id:%d, row:%d], XUSHORT:%d, XUCHAR:%d, E_XSIGNUP_DELETION_ACTION:%d)",
							signup_list_handle, signup_handle.id, signup_handle.row, material_id, version, deletion_action);
	stat = XSIGNUP_GetFatalError();

	if (stat == X_OK)
	{
		lock_stat = XSIGNUP_WriteLock (signup_list_handle);
	}
	if ( (lock_stat != X_OK) && (stat == X_OK) )
	{
		stat = lock_stat;
	}
	XDEBUG_LOW_REPORT_1(0u, "signup lock:%x\n",stat);

	if ( (stat == X_OK) && (signup_handle.id == XSIGNUP_ILLEGAL_ID) ||
		(signup_handle.row == XSIGNUP_ILLEGAL_ROW) )
	{
		stat = E_XSIGNUP_INVALID_HANDLE;
		XDEBUG_LOW_REPORT_1(0u, "illegal signup handle:0%x\n",stat);
	}
	if (stat == X_OK)
	{
		XDEBUG_LOW_REPORT_5(0u, " signup [%d,%d], material_id = %d, version = %d, del_action = %d\n",
			signup_handle.id,signup_handle.row,material_id,version, deletion_action);
		stat = XSIGNUP_DeleteCridMID(signup_handle,material_id,version, deletion_action);
	}

	if (lock_stat == X_OK)
	{
		lock_stat = XSIGNUP_WriteUnlock(signup_list_handle);
	}
	if ( (lock_stat != X_OK) && (stat == X_OK) )
	{
		stat = lock_stat;
	}
	XDEBUG_LOW_REPORT_3(0u, "signup unlock:[%d,%d]%x\n",signup_handle.id,signup_handle.row,stat);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSIGNUP_DeleteCridMID(_in_  XSIGNUP_HANDLE signup_handle,
									  _in_  XUSHORT	       material_id,
									  _in_  XUCHAR         version,
									  _in_  E_XSIGNUP_DELETION_ACTION deletion_action)
/*!<
 \Description: Delete Crid material_id's version. If the material_id == 0, then
 			   delete all the material_ids of this CRID. In this case the
		 	   version is disregarded.
   \Parameters:
	  \- signup_handle : a handle to the signup
	  \- material_id : the signup's material_id
	  \- version : the material_id version
 \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DeleteCridMID)
	XSTATUS		   stat			 = X_OK;
	XSTATUS		   cat_lock_stat = X_ERROR;	/*lock status*/
	XSIGNUP_HANDLE temp_signup_handle;		/*catalog program signup handle*/
	XCATHANDLE	   cat_handle;				/*handle to the catalog */
	XPROGHANDLE    temp_handle;				/*handle to the program found in the catalog */
	XULONG		   cat_size;				/*number of programs in Catalog*/
	XUSHORT        cat_material_id = XPUSH_UNSPECIFIED_MID;		/*material_id found in the catalog */
	XUCHAR         cat_version     = XPUSH_UNSPECIFIED_VERSION;		/*the version of the material_id found in the catalog */
	XULONG         temp_long;				/*for reading properties */
	XBOOL		   to_delete	 = XFALSE;
	XSIGNUP_OBJ*   this;
	int            i = 0;					/*counter: entry index in the catalog */

	stat = XSIGNUP_GetFatalError();
	if (stat == X_OK)
	{
		this = XSIGNUP_GetThis ();
		cat_handle = this->pvr_cat_handle;
	}

	/*lock psc*/
	if (stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Lock(cat_handle);
	}
	if ( (cat_lock_stat != X_OK) && (stat == X_OK) )
	{
		stat = cat_lock_stat;
	}

	XDEBUG_LOW_REPORT_1(0u, "catalog lock:%x\n",stat);

	if (stat == X_OK)
	{
		stat = XCATALOG_GetNumItems (cat_handle,&cat_size);
	}
	if (stat == X_OK)
	{
		/* iterate in a descending order, as we delete inside the loop */
		for (i = (int)(cat_size-1); i>=0 ; --i)
		{
			to_delete = XFALSE;
			stat = XCATALOG_GetItem (cat_handle,&temp_handle,i);

			if (stat == X_OK)
			{
				/*Get signup handle*/
				if (stat == X_OK)
				{
					stat = XSIGNUP_GetCatalogSignupHandle (cat_handle,temp_handle,&temp_signup_handle);
				}
				if ((stat == X_OK) &&
					(XSIGNUP_HandleCmp (signup_handle,temp_signup_handle) == 0))
				{
					if (material_id == XPUSH_UNSPECIFIED_MID) /* wild-card */
					{
						to_delete = XTRUE;
					}
					else
					{
						stat = XCATALOG_GetPropNumber (cat_handle,temp_handle,
							E_XCATALOG_PROP_MATERIAL_ID,&temp_long);
						cat_material_id = (XUSHORT)temp_long;
						if ((stat == X_OK) && (cat_material_id == material_id))
						{
							/* version == 0 is a wild-card */
							if (version > XPUSH_UNSPECIFIED_VERSION)
							{
								stat = XCATALOG_GetPropNumber(cat_handle,temp_handle,
									E_XCATALOG_PROP_MATERIAL_ID_VERSION, &temp_long);
								cat_version = (XUCHAR)temp_long;
							}

							if ((stat == X_OK) && ((cat_version == version) ||
								(version == XPUSH_UNSPECIFIED_VERSION)))
							{
								to_delete = XTRUE;
							}
						} /* equal material_id */
					} /* (material_id != 0)*/
					if ( (stat == X_OK) && (to_delete == XTRUE))
					{
						XDEBUG_LOW_REPORT_5(0u, "prog handle: %d, signup: [%d,%d], material_id: %d, version: %d  will be deleted...,\n",
							temp_handle,temp_signup_handle.id,temp_signup_handle.row, cat_material_id,cat_version);

						stat = XSIGNUP_DeleteProgramByPolicy(cat_handle,
							temp_handle,
							deletion_action,
							E_XSIGNUP_DELETION_REASON_VIA_CAP);


					}
				} /* equal signup handles */
			} /* stat */
		} /* loop over the catalog */
	} /* stat */

	/*unlock psc*/
	if (cat_lock_stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	}
	if ( (cat_lock_stat != X_OK) && (stat == X_OK) )
	{
		stat = cat_lock_stat;
	}

	XDEBUG_LOW_REPORT_1(0u, "cat unlock 0%x\n",stat);

	return stat;
}
#endif /*XPUSH_CONFIG_SUPPORT_MATERIAL_ID*/

#ifdef XTVSER_CONFIG_PROJECT_DBS

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_ChangeBookingType (  _in_ XSIGNUP_HANDLE signup_handle )
/*!<
  \Description: check the booking type, if it is S(Series) change it as Series+recurring. This is added to implement the CR229
  \Parameters:
      \- cat_handle :
  \Returns: stat
\*---------------------------------------------------------------------------*/
{
	XSTATUS  stat      = X_OK;
	int    i   = 0;								/*loop counter*/
	XULONG num=0;								/*number of programs*/
	F_XBOOKING_TYPE booking_type;	/* type of new program*/
	XPROGHANDLE prog_handle;
	XSIGNUP_OBJ* this;							/*XSIGNUP object*/
 	XCATHANDLE cat_handle;						 /*catalog handle*/
	XSIGNUP_HANDLE temp_handle;					/*cref signup*/

	XDEBUG_DEFINE_FUNC(XSIGNUP_ChangeBookingType)
	this=XSIGNUP_GetThis ();
	cat_handle = this->pvr_cat_handle;

	stat=XCATALOG_GetNumItems (cat_handle,&num);

	XDEBUG_LOW_REPORT_2(0u, "num:%d,0x%x\n",num,stat);
	/*loop*/
	i = (int)(num - 1);
	while ( (stat == X_OK) && (i >= 0) )
	{
		stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);

		/*check signup ref*/
		if (stat==X_OK){
			stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&temp_handle);
		}

		/*if same signup entry, needs to be deleted-based on status*/
		if ((stat==X_OK)&&(XSIGNUP_HandleCmp (temp_handle,signup_handle)==0))
		{

			stat=XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE,(XULONG *)&booking_type );

			XDEBUG_LOW_REPORT_3(0u, "cat_handle:%d, prog_handle:%d, Booking Type:%d***********\n",cat_handle,prog_handle,booking_type);
			if ( (stat == X_OK ) && \
				(booking_type == F_XBOOKING_TYPE_SERIES) )
			{
				booking_type = F_XBOOKING_TYPE_SERIES | F_XBOOKING_TYPE_RECURRING ;
				stat=XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, (XULONG )booking_type );

			}

		}
	      --i;
	} /*end of loop*/

	return stat;
}

#endif

#ifdef XTVSER_FEATURE_XADS
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XPUSH_DAM_Register  ( _in_ XPUSH_DAM_IsBookingNeededNfy is_booking_cb,
                                      _in_ XPUSH_DAM_EndOfBookingNfy	end_of_booking_cb,
                                      _in_ XPUSH_DAM_StatusNfy			status_cb,
                                      _in_ XPUSH_DAM_SignupRemoved      removed_signup_cb)
{
/*!<
  \Description: fsm-change state when deleting
  \Parameters:
      \- signup_list_handle :
      \- signup_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSH_DAM_Register)

	XSIGNUP_OBJ* this;
	XSTATUS status=XSTATUS_OK;
	TRACEMSG("");

	this = XSIGNUP_GetThis ();
	status = XSIGNUP_GetFatalError ();

	/*We will not let the DAM to register while XPUSH is in fatal error*/
	if(status == XSTATUS_OK)
	{
	    this->is_booking_cb = is_booking_cb;
        this->end_of_booking_cb = end_of_booking_cb;
        this->status_cb = status_cb;
        this->removed_signup_cb = removed_signup_cb;
    }

    return status;
}
#endif /* XTVSER_FEATURE_XADS*/

#ifdef XTVSER_FEATURE_BDL
PRVFUNC XSTATUS XSIGNUP_CleanupBDL()
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_CleanupBDL)

	XSIGNUP_OBJ* this;
	XSTATUS status=XSTATUS_OK;
	XCATHANDLE cat_handle=XCATHANDLE_ILLEGAL;	/*catalog handle*/
	XULONG num=0;								/*number of programs*/
	int    i  =0;								/*loop counter*/
	XPROGHANDLE    temp_handle=XPROGHANDLE_ILLEGAL;				/*handle to the program found in the catalog */
	XBOOL is_strategy_bdl = XFALSE;
	XEVENT_STATUS	event_status = E_XEVENT_STAT_ILLEGAL;
	XTIME current_time = XTIME_NULL ;
	XULONG bdl_last_transmission_time_ce =0;

	this = XSIGNUP_GetThis ();
	status = XSIGNUP_GetFatalError ();

	cat_handle = this->pvr_cat_all_handle;   /* re-using the already available catalog view not opening
												a filtered view for BDL	as its a clean up activity*/

	XDEBUG_APIENTER_0(0u, "Enter >");

	if((status == XSTATUS_OK)&&(cat_handle!=XCATHANDLE_ILLEGAL ))
	{
		status=XCATALOG_GetNumItems (cat_handle,&num);
		i = (int)(num - 1);
		while ( (status == X_OK) && (i >= 0) )
		{
			status=XCATALOG_GetItem (cat_handle,&temp_handle,i);
			if((temp_handle!=XPROGHANDLE_ILLEGAL)&&( status==XSTATUS_OK ))
			{
				status = XCATALOG_GetPropBool(cat_handle,temp_handle,E_XCATALOG_PROP_STRATEGY_BDL,&is_strategy_bdl);
				if((status == X_OK)&&( is_strategy_bdl == XTRUE))
				{
				  status = XCATALOG_GetPropNumber (cat_handle,temp_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);
				  if ( (status == X_OK) && (event_status == E_XEVENT_STAT_SUSPENDED_RECORDING) )
				  {
				  	status = XCATALOG_GetPropNumber(cat_handle, temp_handle,E_XCATALOG_PROP_LAST_TRANMISSION_TIME,&bdl_last_transmission_time_ce);
					if (status==X_OK){
				    	status = TDATE_GetCurrent (&current_time);
						if((status == X_OK)&&(current_time.time > bdl_last_transmission_time_ce) )
						{
							XDEBUG_LOW_REPORT_1(0u, "Ctlg BDL Cleanup DELETING  prog_handle=%d \n", temp_handle);
				            status = CATALOG_CommitDeleteItemInternal(cat_handle, temp_handle,
							E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_CANCEL_SRB | E_DEL_STRATEGY_DELETE_CONTENT);
							XDEBUG_LOW_REPORT_2(0u, "Ctlg BDL Cleanup DELETED  prog_handle=%d status %d\n", temp_handle,status);

						}
						else
						{ /* Last transmission time not elapsed for this suspended event*/}
					}

				  }
				  else
				  {	/* BDL event is not in suspended state or stat != ok*/
				     XDEBUG_HIGH_REPORT_1(0u, "BDL Event check suspended state stat[%d]\n",status);
				  }
				}
				else
				{ /*A Non - BDL event*/ \
 				     XDEBUG_HIGH_REPORT_1(0u, "Is BDL Event check stat[%d]\n",status);
				}
			}
			else
			{ /* error */
			  XDEBUG_HIGH_REPORT_1(0u, "Get Prog Handle stat[%d]\n",status);
			}
			i--;
		}

	}
	else
	{ /* error assert*/ }

XDEBUG_APIEXIT_1(0u, "< Exit %d",status);
return (status);

}
#endif
PUBFUNC XSTATUS XSIGNUP_CommitDeleteItemEx( _in_ XCHAR *handle_buffer,
                            _in_  E_XSIGNUP_DELETION_ACTION signup_deletion_action,
							_in_  XBOOL consider_explicit_bookings,
							_in_ void * contextPtr)
{
  	XDEBUG_DEFINE_FUNC(XSIGNUP_CommitDeleteItemEx)

	XSTATUS status = X_OK;
	XUSHORT k = 0;
	XMSG msg;
	XSIGNUP_OBJ* this;
	signup_info signupInfo ; /* Structure to store signup info recvd from handle_buffer */
	XSTATUS lock_stat=X_ERROR;

	this = XSIGNUP_GetThis();
	status = XSIGNUP_GetFatalError();
 	if( ((status == X_OK)&&
	      (handle_buffer == NULL)
	     ) ||
	     (( signup_deletion_action != E_XSIGNUP_DELETION_ACTION_BOOKED )&&
		  ( signup_deletion_action != E_XSIGNUP_DELETION_ACTION_ALL )&&
		  ( signup_deletion_action != E_XSIGNUP_DELETION_ACTION_RECORDED_ONLY ) &&
	         ( signup_deletion_action != E_XSIGNUP_DELETION_ACTION_BOOKED_BUT_SIGNUP )
	     )
	   )

		{
		 status = XSTATUS_PARAM_ERROR;
		}
     XDEBUG_LOW_REPORT_1(0,"Signup info %s",handle_buffer);
	 XDEBUG_LOW_REPORT_2(0,"DelAction[%d] consider Explicit bkgs[%d]",signup_deletion_action,consider_explicit_bookings);
	 if(status == X_OK)
	 {
        memset(&msg,0,sizeof(msg));
		memset(&signupInfo,0,sizeof(signupInfo));
	   status = XPUSHUTIL_GetSignupInfo(handle_buffer,&signupInfo);
	 }
	 if(status == X_OK)
	 {
        for(k=0;k<XSIGNUP_DEL_LIST_MAX;k++)
	 	{
	 	  if(signup_dellist[k].is_allocated == XFALSE)
	 	  {
	   	   if (status==X_OK){
			lock_stat=XSIGNUP_ReadLock (this->psc_signup_handle);
    	   }
	 	   signup_dellist[k].is_allocated = XTRUE ;
	 	   signup_dellist[k].consider_explicit_booking = consider_explicit_bookings;
	 	   signup_dellist[k].del_action = signup_deletion_action;
		   signup_dellist[k].contextPtr = contextPtr;
		   memset((void *)&signup_dellist[k].signupinfo,0,sizeof(signup_dellist[k].signupinfo));
		   memcpy((void *)&signup_dellist[k].signupinfo,(void *)&signupInfo,sizeof(signupInfo));
     	   if (lock_stat==X_OK){
			lock_stat=XSIGNUP_ReadUnlock (this->psc_signup_handle);
           }
		   if ((lock_stat!=X_OK)&&(status==X_OK)){
		       status=lock_stat;
		   }
		   break;
	 	  }
	 	}
	 }
	 if(k == XSIGNUP_DEL_LIST_MAX)
	 {
	  /* The to be deleted signup array is FULL cant take more asynchronous deletion request */
	  status = XSTATUS_ERROR ;
	 }
     if(status == X_OK)
	 {
	  	if ((status==X_OK)&&(this->xsignup_ready==XTRUE)){
			msg.XCLASS=XSIGNUP_NOTIFY_CLASS;
			msg.XTYPE=E_XSIGNUP_MSG_TYPE_DELETE;
			status=XPUSHSEQ_Notify (&msg);
		}
	 	if(status == X_OK){	status = XSTATUS_ASYNCHRONOUS ; }

         }

	 return (status);
}
PUBFUNC XSTATUS XSIGNUP_PropagatePropertyEx (_in_ XCHAR *handle_buffer,
				                                    _in_  XCHAR *prop_name_value,
						      _in_ XBOOL consider_explicit_bookings,
						      _in_ XUSHORT typeof_events)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_PropagatePropertyEx)
	XSTATUS status = X_OK;
	XSTATUS cat_lock_stat=X_ERROR;
	XUSHORT i=0;
	long num =0;
	signup_info signupInfo ; /* Structure to store signup info recvd from handle_buffer */
	signup_info signup_seriesInfo ; /* Structure to store signup info recvd from handle_buffer */
	XSIGNUP_OBJ* this;
	E_XSIGNUP_PROP prop_num;
	XULONG prop_value = 0;
	XPROGHANDLE prog_handle;
	XSTATUS change_stat = X_ERROR;
	XSIGNUP_HANDLE temp_handle;
	XULONG temp_series_id = 0;
	XULONG series_id = 0;
	XPUSH_CRID signup_crid;
	XUCHAR crid_buf [CRID_BUF_DB_SIZE];

	this = XSIGNUP_GetThis();
	status = XSIGNUP_GetFatalError();
	if( (status == X_OK)&&(
		 (handle_buffer == NULL) ||
		 (prop_name_value == NULL))
	   )
	{
		 status = XSTATUS_PARAM_ERROR;
	}

	XDEBUG_LOW_REPORT_1(0,"Signup info[%s]",handle_buffer);
	XDEBUG_LOW_REPORT_1(0,"Propgate Property & Value[%s]",prop_name_value);
	XDEBUG_LOW_REPORT_2(0,"typeof_events[%d] consider_explicit_bookings[%d]",typeof_events,consider_explicit_bookings);
	signupInfo.signup_info_value.signup_handle.row =XSIGNUP_ILLEGAL_ROW ;
	signupInfo.signup_info_value.signup_handle.id = XSIGNUP_ILLEGAL_ID ;
	if(status == X_OK) {
		/* Get the signup handle /series id */
	  	memset(&signupInfo,0,sizeof(signupInfo));
	   status = XPUSHUTIL_GetSignupInfo(handle_buffer,&signupInfo);
	  	memset(&signup_seriesInfo,0,sizeof(signup_seriesInfo));
	   status = XPUSHUTIL_GetSignupInfo(handle_buffer,&signup_seriesInfo);
	}
	if(status == X_OK) {
		/* Get the property & the value to propgate*/
		status = XPUSHUTIL_GetPropgateProp(prop_name_value,&prop_num,&prop_value);
		XDEBUG_LOW_REPORT_2(0,"prop_num[%d] prop_value[%lu]",prop_num,prop_value);
	}
	if(prop_num == 0){
		 status = XSTATUS_PARAM_ERROR;
	}

	if((status == X_OK) && ( signupInfo.signup_info_type == XSIGNUP_INFOTYPE_SERIES_ID) &&
	   ( signupInfo.signup_info_value.signup_series_id !=0)) 	/* i/p as series id */
	   {
		  XDEBUG_LOW_REPORT_1(0,"Series id[%lu]",signupInfo.signup_info_value.signup_series_id);
		  /* create the signup handle from series id */
		  memset(signup_crid.buf,'\0',XPUSH_CRID_BUF_SIZE);
		  sprintf((char*)signup_crid.buf,"%s%lu",XSIGNUP_CRID_SERIES_START,signupInfo.signup_info_value.signup_series_id);
		  signupInfo.signup_info_value.signup_handle.id = XSIGNUP_ILLEGAL_ID;
		  signupInfo.signup_info_value.signup_handle.row = XSIGNUP_ILLEGAL_ROW;
		   XDEBUG_LOW_REPORT_1(0,"Crid to search[%s]",signup_crid.buf);
		  status =XSIGNUP_FindByCrid (this->psc_signup_handle,
									  &signupInfo.signup_info_value.signup_handle,
									  &signup_crid);
		  XDEBUG_LOW_REPORT_3(0,"Signup handle[%d,%d] status %d",signupInfo.signup_info_value.signup_handle.id,
		   signupInfo.signup_info_value.signup_handle.row,status);

    	}



	if ((status==X_OK) &&
		(signupInfo.signup_info_value.signup_handle.row !=XSIGNUP_ILLEGAL_ROW)&&
		(signupInfo.signup_info_value.signup_handle.id != XSIGNUP_ILLEGAL_ID)) {
			switch(prop_num)
			{
			 case E_XSIGNUP_PROP_NUM_CONTENT:
			 case E_XSIGNUP_PROP_BOOKING_SAVE:
			 case E_XSIGNUP_PROP_EXPIRE_TIME :
#ifdef XPUSH_CONFIG_RECORD_EXTENSIONS
	 		 case E_XSIGNUP_PROP_START_EXT:
			 case E_XSIGNUP_PROP_END_EXT :
#endif
			  status=XSIGNUP_SetPropNumber(this->psc_signup_handle,
										   signupInfo.signup_info_value.signup_handle,
										   prop_num,
										   prop_value);
			 break;
			 case E_XSIGNUP_PROP_IS_PARENTAL_LOCK:
				status=XSIGNUP_SetPropBool (this->psc_signup_handle,
											signupInfo.signup_info_value.signup_handle,
											prop_num,
											prop_value);

			 	break;
			}

			XDEBUG_LOW_REPORT_1(0,"Signup Prop set status %d",status);
			if((status==X_OK) &&( typeof_events == F_XSIGNUP_EVENT_TYPE_ALL ) )
			{
					/* Legacy flow */
				status = XSIGNUP_PropagateProperty (this->psc_signup_handle,this->pvr_cat_handle,
											   signupInfo.signup_info_value.signup_handle,
											   prop_num);
			}
			else{
			/*  At present for signup properties (booking save & parental lock )the consideration
			     of event  status (booked/recorded)  is required */
			if (status==X_OK){
				status=XSIGNUP_DB_CheckHandle (signupInfo.signup_info_value.signup_handle);
			}
			if (status==X_OK){
				cat_lock_stat=XCATALOG_Lock (this->pvr_cat_handle);
			}
			if ((cat_lock_stat!=X_OK)&&(status==X_OK)){
				status=cat_lock_stat;
			}
		   	if (status==X_OK){
			 status=XCATALOG_GetNumItems (this->pvr_cat_handle,(XULONG*)&num);
			 }

			 if (status ==  X_OK)
				 change_stat = CATALOG_SetChangesLoop (XTRUE);
			 if ((change_stat != X_OK) && (status == X_OK))
				 status = change_stat;
			while ((status==X_OK)&&(i<num))
		    {
				status=XCATALOG_GetItem (this->pvr_cat_handle,&prog_handle,i);
				/*check signup ref*/
					if (status==X_OK){
					status=XSIGNUP_GetCatalogSignupHandle (this->pvr_cat_handle,prog_handle,&temp_handle);
					}
					/*check if event belong to signup*/
					if ((status==X_OK)&&(XSIGNUP_HandleCmp (temp_handle,signupInfo.signup_info_value.signup_handle)==0)){
					/*only 2 properties are relevant for the event status classification*/
					 	switch (prop_num){

						case E_XSIGNUP_PROP_BOOKING_SAVE:
							status = XSIGNUP_PropagateSavePropertyEx (this->psc_signup_handle,
												 signupInfo.signup_info_value.signup_handle,
					  		    				 this->pvr_cat_handle,
		 										 prog_handle,typeof_events,XFALSE,prop_value);
						break;
						case E_XSIGNUP_PROP_IS_PARENTAL_LOCK:
							status = XSIGNUP_PropagateParentalLockPropertyEx(this->psc_signup_handle,
												signupInfo.signup_info_value.signup_handle,
												this->pvr_cat_handle,prog_handle,typeof_events,XFALSE,prop_value);
						break;

						/* -- End of Change -- */
						default:
						break;
						}/*end of switch*/
					}/*end of same signup*/
				i++;

				}
				if (status == X_OK)
    		    status = CATALOG_ChangeLoopCommit (this->pvr_cat_handle);
			    if (change_stat == X_OK)
			        change_stat = CATALOG_SetChangesLoop (XFALSE);
			    if ((change_stat != X_OK) && (status == X_OK))
			        status = change_stat;

					/*unlock*/
				if (cat_lock_stat==X_OK){
					cat_lock_stat=XCATALOG_Unlock (this->pvr_cat_handle);
				}
				if ((cat_lock_stat!=X_OK)&&(status==X_OK)){
					status=cat_lock_stat;
				}
			}

			if((status==X_OK)&& (consider_explicit_bookings == XTRUE))
			{

				if(signupInfo.signup_info_type == XSIGNUP_INFOTYPE_SIGNUP_HANDLE)
				{
					memset(crid_buf,'\0',CRID_BUF_DB_SIZE);
		    		status = XSIGNUP_GetPropStringInternal(this->psc_signup_handle,signupInfo.signup_info_value.signup_handle,E_XSIGNUP_PROP_CRID,crid_buf);
		         	XDEBUG_LOW_REPORT_1(0,"Crid buf[%s]",crid_buf);
					if(status == X_OK)
					{
						status = XPUSHUTIL_GetSeriesidFromCrid((XCHAR *)crid_buf,&series_id);
			         	XDEBUG_LOW_REPORT_2(0,"series_id[%d] status %d",series_id,status);
					}
				 }
	     		 else
				 {
				   series_id=signup_seriesInfo.signup_info_value.signup_series_id;
				 }
				  XDEBUG_LOW_REPORT_1(0,"Explicit> Propgate Series Id [%lu]",series_id);
				 if(series_id ==0)
				 {
				    status = XSTATUS_PARAM_ERROR;
				 }
				 if ((status==X_OK)){
					 status=XCATALOG_GetNumItems (this->pvr_cat_handle,(XULONG*)&num);
			       	  XDEBUG_LOW_REPORT_1(0,"Explicit> Total item num[%d]",num);
				 }
	            i=0;
				while((status == X_OK)&& (i < num))
				{
					status=XCATALOG_GetItem (this->pvr_cat_handle,&prog_handle,i);
					if((prog_handle!=XPROGHANDLE_ILLEGAL)&&( status==XSTATUS_OK ))
					{
						status = XCATALOG_GetPropNumber (this->pvr_cat_handle, prog_handle, E_XCATALOG_PROP_SERIES_ID, &temp_series_id);
						if ((status==X_OK)&&(temp_series_id == series_id)){
							switch(prop_num)
							{
							 case E_XSIGNUP_PROP_BOOKING_SAVE :
     						 status = XSIGNUP_PropagateSavePropertyEx (this->psc_signup_handle,
													 signupInfo.signup_info_value.signup_handle,
													 this->pvr_cat_handle,
													 prog_handle,typeof_events,XTRUE,prop_value);
                             break;
							 case E_XSIGNUP_PROP_IS_PARENTAL_LOCK :
							 status = XSIGNUP_PropagateParentalLockPropertyEx(this->psc_signup_handle,
													 signupInfo.signup_info_value.signup_handle,
													 this->pvr_cat_handle,prog_handle,typeof_events,XTRUE,prop_value);

							 break;
							 default :
							 /* Has to be ALL in typeof_events for the other property types*/
							 break;
							 }

						}
					}
					i++ ;
				}


			}
			   if(status ==  X_OK )
			    {
			       status=XCLIENT_NotifyEvent(E_XPUSH_NOTIFY_PROP_PROPAGATED,
			                                  signupInfo.signup_info_value.signup_handle.id,
			                                 prop_num,
			                                 XCLIENT_ILLEGAL_ID );
			       if(status != X_OK)
			       {
			         XDEBUG_LOW_REPORT_1(0u, "Xclient Notification Failed status = %d\n",status);
			       }

			    }
		}
        else if((consider_explicit_bookings == XTRUE) &&
            (signupInfo.signup_info_value.signup_handle.row ==XSIGNUP_ILLEGAL_ROW)&&
		    (signupInfo.signup_info_value.signup_handle.id == XSIGNUP_ILLEGAL_ID))
        {

            if(signupInfo.signup_info_type == XSIGNUP_INFOTYPE_SERIES_ID)
            {
               series_id=signup_seriesInfo.signup_info_value.signup_series_id;
            }
            if(series_id == 0)
            {
               status = XSTATUS_PARAM_ERROR;
            }
            else
            {
                status = X_OK;
            }

            if ((status==X_OK)){
                status=XCATALOG_GetNumItems (this->pvr_cat_handle,(XULONG*)&num);
            }
            i = 0;
            while((status == X_OK)&& (i < num))
            {
                status=XCATALOG_GetItem (this->pvr_cat_handle,&prog_handle,i);
                if ((prog_handle!=XPROGHANDLE_ILLEGAL) && ( status==XSTATUS_OK ))
                {
                    status = XCATALOG_GetPropNumber (this->pvr_cat_handle, prog_handle, E_XCATALOG_PROP_SERIES_ID, &temp_series_id);
                    if ((status==X_OK)&&(temp_series_id == series_id)){
                        switch(prop_num)
                        {
                         case E_XSIGNUP_PROP_BOOKING_SAVE :
                         status = XSIGNUP_PropagateSavePropertyEx (this->psc_signup_handle,
                                                 signupInfo.signup_info_value.signup_handle,
                                                 this->pvr_cat_handle,
                                                 prog_handle,typeof_events,XTRUE,prop_value);
                         break;

                         case E_XSIGNUP_PROP_IS_PARENTAL_LOCK :
                         status = XSIGNUP_PropagateParentalLockPropertyEx(this->psc_signup_handle,
                                                 signupInfo.signup_info_value.signup_handle,
                                                 this->pvr_cat_handle,prog_handle,typeof_events,XTRUE,prop_value);

                         break;
                         default :
                         /* Has to be ALL in typeof_events for the other property types*/
                         break;
                         }
                    }
                }
                i++ ;
            }
        }
		else{
			status = XSTATUS_PARAM_ERROR;
		}

	return ( status);

}

PUBFUNC XSTATUS XSIGNUP_GetGroupLockStatus (_in_ XCHAR *handle_buffer,
                                            _in_ XBOOL if_any_event_locked,
                                            _out_ XBOOL *pNum)
{
    XDEBUG_DEFINE_FUNC(XSIGNUP_GetGroupLockStatus)
    XSTATUS status = X_OK;
    XUSHORT i=0;
    long num =0;
    signup_info signupInfo ; /* Structure to store signup info recvd from handle_buffer */
    XSIGNUP_OBJ* this;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XULONG temp_series_id = 0;
    XULONG series_id = 0;

    this = XSIGNUP_GetThis();
    status = XSIGNUP_GetFatalError();
    if( (status == X_OK)&&
         (handle_buffer == NULL)
       )
    {
        status = XSTATUS_PARAM_ERROR;
    }

    XDEBUG_LOW_REPORT_1(0,"Signup info[%s]",handle_buffer);
    XDEBUG_LOW_REPORT_1(0,"if_any_event_locked[%d]",if_any_event_locked);
    signupInfo.signup_info_value.signup_handle.row = XSIGNUP_ILLEGAL_ROW ;
    signupInfo.signup_info_value.signup_handle.id = XSIGNUP_ILLEGAL_ID ;

    if(status == X_OK)
    {
        /* Get the signup handle /series id */
        memset(&signupInfo,0,sizeof(signupInfo));
        status = XPUSHUTIL_GetSignupInfo(handle_buffer,&signupInfo);
    }

    /* Case 1: Type: XSIGNUP_INFOTYPE_SERIES_ID */
    if ((status == X_OK) && (signupInfo.signup_info_type == XSIGNUP_INFOTYPE_SERIES_ID) &&
            (signupInfo.signup_info_value.signup_series_id !=0))
    {
        status = XCATALOG_GetNumItems (this->pvr_cat_handle, (XULONG*)&num);
        series_id = signupInfo.signup_info_value.signup_series_id;
        XDEBUG_LOW_REPORT_3(0,"Explicit> Total item num[%d] series_id: [%d] status: [%d]",
            num, series_id, status);

        /* Iterate through each catalog entry and check the KEEP property for the matching
           series id. */
        i = 0;
        while ((status == X_OK) && (i < num))
        {
            status = XCATALOG_GetItem (this->pvr_cat_handle, &prog_handle, i);
            if ((prog_handle != XPROGHANDLE_ILLEGAL) && (status == XSTATUS_OK))
            {
                status = XCATALOG_GetPropNumber (this->pvr_cat_handle, prog_handle,
                    E_XCATALOG_PROP_SERIES_ID, &temp_series_id);
                if ((status == X_OK) && (temp_series_id == series_id))
                {
                    /* Matching entry for the requested series id. */
                    XCATALOG_GetPropBool(this->pvr_cat_handle, prog_handle,
                        E_XCATALOG_PROP_KEEP, pNum);

                    if (XTRUE == if_any_event_locked)
                    {
                        /* Application is interested in knowing whether GROUP
                           is locked even if any of its child is locked and hence
                           break even if one of the child is locked else
                           keep iterating. */
                        if (XTRUE == *pNum)
                        {
                            break;
                        }
                    }
                    else
                    {
                        /* Application is interested in knowing whether GROUP
                           is locked if all of its child is locked and hence
                           break even if one of the child is not locked else
                           keep iterating. */
                        if (XFALSE == *pNum)
                        {
                            break;
                        }
                    }
                }
            }
            i++ ;
        }
    }
    /* Case 2: Type: XSIGNUP_INFOTYPE_SIGNUP_HANDLE */
    else if ((status == X_OK) && (signupInfo.signup_info_type == XSIGNUP_INFOTYPE_SIGNUP_HANDLE) &&
        (signupInfo.signup_info_value.signup_handle.row != XSIGNUP_ILLEGAL_ROW)&&
        (signupInfo.signup_info_value.signup_handle.id != XSIGNUP_ILLEGAL_ID))
    {
        /* TODO: Follow the legacy way. */
    }
    else
    {
        status = XSTATUS_PARAM_ERROR;
    }

    return ( status);
}

/* Constructs a query string based on the filter function used by the signup list handle */
/* The newly created query string will be appended to the sql_query */

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XSTATUS XPUSHDEF_GetFilterQueryString(_in_  XSIGNUP_LIST_HANDLE	signup_list_handle, XUCHAR* sql_query, XULONG *query_length)
{
	XTV_QUERY_CONSTRUCTOR construct;
	XTV_PROPERTY xtv_prop_list[10];
	XSIGNUP_LIST_FILTER_FUNC filter= XNULL;
	XSIGNUP_LIST_SORT_FUNC sort= XNULL;
	XSIGNUP_FILTER_FUNC_TYPE filter_type=XSIGNUP_FILTER_NONE;
	XSTATUS stat =X_OK;

	INIT_XTV_QUERY_CONSTRUCTOR(construct,xtv_prop_list,10);

	/* Find the filter type from the singup list handle */
//	printf(" inside XPUSHDEF_GetFilterQueryString\n");

	stat = XSIGNUP_DB_Get_Filter_Sort(signup_list_handle, &filter, &sort);
	if ( (stat==X_OK)&& ( filter != XNULL ))
	{
		stat = XPUSHDEF_GetFilterType(filter,&filter_type);
		/* printf("XPUSHDEF_GetFilterQueryString stat of getfilter type:%d,filter_type %d\n",stat,filter_type); */

	}
	else
	{
		stat = X_ERROR;
	}

	if (stat == X_OK)
	{
		switch(filter_type)
		{

			case XSIGNUP_FILTER_NONE:
			//	printf("filter_none\n");
				stat = XSTATUS_ERROR;
				break;

			case XSIGNUP_FILTER_PRIORITIZER:
			//	printf("filter_prioritizer\n");
				/* Create query based on E_XSIGNUP_PACK_PROP_TEMP,
				   E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS,and E_XSIGNUP_PACK_PROP_DELETED */
				FILL_XTV_QUERY_INT_CONSTRUCTOR(construct,E_XSIGNUP_PACK_PROP_TEMP,0,SIGNUP_AND,SIGNUP_EQUAL);
				FILL_XTV_QUERY_INT_CONSTRUCTOR(construct,E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS,\
						F_XSIGNUP_VISIBILITY_FLAGS_PRIORITIZER,SIGNUP_AND,SIGNUP_AND_VALUE_EQUAL);
				FILL_XTV_QUERY_INT_CONSTRUCTOR(construct,E_XSIGNUP_PACK_PROP_DELETED,0,SIGNUP_AND,SIGNUP_EQUAL);
				break;

			case XSIGNUP_FILTER_MANUAL_REC:
			//	printf("filter manual rec:\n");
				/* Create query based on E_XSIGNUP_PACK_PROP_MANREC */
				FILL_XTV_QUERY_INT_CONSTRUCTOR(construct,E_XSIGNUP_PACK_PROP_MANREC,1,SIGNUP_AND,SIGNUP_EQUAL);
				break;

#ifdef XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER
			case XSIGNUP_FILTER_NON_EXPLICIT_DEL:

				FILL_XTV_QUERY_INT_CONSTRUCTOR(construct,E_XSIGNUP_PACK_PROP_TEMP,0,SIGNUP_AND,SIGNUP_EQUAL);
				FILL_XTV_QUERY_INT_CONSTRUCTOR(construct,E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS,\
						F_XSIGNUP_VISIBILITY_FLAGS_PRIORITIZER,\
						SIGNUP_AND,
						SIGNUP_AND_VALUE_EQUAL);
				FILL_XTV_QUERY_INT_CONSTRUCTOR(construct,E_XSIGNUP_PACK_PROP_SIGNUP_DELETION_FLAGS,\
						F_XSIGNUP_DELETION_FLAGS_EXPLICIT,\
						SIGNUP_AND,\
						SIGNUP_AND_VALUE_EQUAL);
				break;
#endif /*XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER*/

			case XSIGNUP_FILTER_PUSH:
			//	printf("filter push\n");
				/* Create query based on E_XSIGNUP_PACK_PROP_DELETED, and E_XSIGNUP_PROP_TYPE */
				FILL_XTV_QUERY_INT_CONSTRUCTOR(construct,E_XSIGNUP_PACK_PROP_DELETED,\
						0,SIGNUP_AND,SIGNUP_EQUAL);
				FILL_XTV_QUERY_INT_CONSTRUCTOR(construct,E_XSIGNUP_PROP_TYPE,\
						F_XBOOKING_TYPE_PUSH,SIGNUP_AND,SIGNUP_AND_VALUE_EQUAL);
				break;
			case XSIGNUP_FILTER_NON_DEL:
			//	printf("filtre-no del\n");
				/* Create query based on E_XSIGNUP_PACK_PROP_DELETED, and E_XSIGNUP_PACK_PROP_TEMP */
				FILL_XTV_QUERY_INT_CONSTRUCTOR(construct,E_XSIGNUP_PACK_PROP_DELETED,0,SIGNUP_AND,SIGNUP_EQUAL);
				FILL_XTV_QUERY_INT_CONSTRUCTOR(construct,E_XSIGNUP_PACK_PROP_TEMP,0,SIGNUP_AND,SIGNUP_EQUAL);
				break;
			case XSIGNUP_FILTER_ACTIVE_SIGNUPS:
				/* printf("filter acitve signups\n"); */
				/* Create query based on E_XPUSHCRDFSM_STATE_IN_CRIDRES */
				FILL_XTV_QUERY_INT_CONSTRUCTOR(construct,E_XPUSHCRDFSM_STATE_IN_CRIDRES,\
						E_XSIGNUP_PACK_PROP_CRIDRES_STATE,SIGNUP_AND,SIGNUP_EQUAL);
				break;
			case XSIGNUP_FILTER_DYNAMIC:
				printf("filter acitve dynamic\n");
				break;
			default:
				printf("Default case in filter query construction :\n");
				stat = XSTATUS_ERROR;
		}
		if(stat == X_OK){
			//printf("Calling SignupConstructQuery \n");
			stat = SignupConstructQuery(signup_list_handle,sql_query,query_length,&construct);
		}
	}
	return X_OK;
}

PUBFUNC XSTATUS XSIGNUP_SetDPSyncInProgress(XBOOL state)
{
    /* Sets/resets the flag to indicate that a DP-XDB sync is in progress */
    isSignupSyncInProgress = state;
    return X_OK;

}

PUBFUNC XULONG XSIGNUP_GetDPSyncInProgress(void)
{
    /* Returns  the flag that indicates that a DP-XDB sync is in progress */
    return (isSignupSyncInProgress );

}
PUBFUNC XSTATUS XSIGNUP_DeleteCleanup( void ){

	XSIGNUP_OBJ* this;
    XSTATUS stat= X_OK;

	this=XSIGNUP_GetThis ();
    stat=XSIGNUP_InitCridresState (this->internal_signup_handle);
    return stat;
}

PUBFUNC XSTATUS DP_DeleteGroup(_in_ DBP_DB_TYPE db_type, _in_ XULONG num_of_ids, _in_ XULONG *id)
{
    XDEBUG_DEFINE_FUNC(DP_DeleteGroup)

    DBP_CONTENT_REQUEST req = INITIALIZE_DBP_CONTENT_REQUEST;
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    XUSHORT count = 0;
    XUSHORT prop_id = (db_type == PVRDB_DB_TYPE_PLANNER)?(EMD_PLANNER_PROP_PROGRAMID):(EMD_TRANSCODE_PROP_TRANSCODEID);

    XDEBUG_APIENTER_2(0u, "(db_type:%d)(num_of_ids:%lu)",db_type,num_of_ids);

    req.db_type = db_type;
    req.filter_content.num_of_properties = num_of_ids;
    req.filter_content.content_property=(DBP_CONTENT_PROPERTY*)malloc(sizeof(DBP_CONTENT_PROPERTY)*num_of_ids);

    if (req.filter_content.content_property)
    {
        while(count < num_of_ids)
        {
            /* count is incremented by DBP_UPDATE_INT_CONTENT_PROP */
            DBP_UPDATE_INT_CONTENT_PROP(req.filter_content.content_property, prop_id, id[count], count);
        }
        sstatus = DBP_DeleteContentEx(&req);
        free(req.filter_content.content_property);
    }

    XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", ((sstatus==DP_API_STATUS_OK )?X_OK:X_ERROR));

    return ((sstatus==DP_API_STATUS_OK )?X_OK:X_ERROR);
}

PUBFUNC XSTATUS DP_GroupUpdateInDb(_in_ DBP_DB_TYPE db_type,
                                   _in_ XULONG filter_prop_num, _in_ XULONG filter_prop_value,
                                   _in_ XULONG update_prop_num, _in_ XULONG update_prop_value)
{

    XDEBUG_DEFINE_FUNC(DP_GroupUpdateInDb)

    SYSTEM_STATUS   status       = DP_API_STATUS_NOT_OK;
    ULONG           prop_index   = 0;
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_property[1]     = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY    update_prop[1]         = {INITIALIZE_DBP_CONTENT_PROPERTY};

    XDEBUG_APIENTER_5(0u, "(db_type:%d)(filter_prop_num:%lu)(filter_prop_value:%lu)(update_prop_num:%lu)(update_prop_value:%lu)",
        db_type,filter_prop_num,filter_prop_value,update_prop_num,update_prop_value);

    filter_content_element.content_property = &filter_property[0];

    DBP_UPDATE_INT_CONTENT_PROP(filter_property, filter_prop_num,
        filter_prop_value, filter_content_element.num_of_properties);

    update_content_element.num_of_properties = 1;
    update_content_element.content_property  = &update_prop[0];

    DBP_UPDATE_INT_CONTENT_PROP(update_prop, update_prop_num, update_prop_value, prop_index);

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    if(db_type == PVRDB_DB_TYPE_TRANSCODE)
    {
        status = DBP_UpdateTranscodeData(&filter_content_element, &update_content_element, 1);
        XDEBUG_LOW_REPORT_3(0,"status[0x%x] filter_prop_num[%lu] filter_prop_value[%lu] \n",
            status, filter_prop_num,filter_prop_value);
    }
    else
#endif
    {
        /* To avoid compilation warning */
        update_content_element = update_content_element;

        /* Function can be extended for other DBs too */
    }

    XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", ((status==DP_API_STATUS_OK )?X_OK:X_ERROR));

    return ((status==DP_API_STATUS_OK )?X_OK:X_ERROR);
}
#endif

/*==================================================EOF====================================*/

