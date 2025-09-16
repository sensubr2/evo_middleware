/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	functions that can be customer specific
							especially: sort and filters,
										and bitarte functions.

  ===========================================================================
  VSS file:    $Workfile: appfunc.c $    $Revision: 82 $
  VSS last change:    $Author: Rnimrod $    $Date: 7/26/04 3:02p $    $Modtime: 7/25/04 4:53p $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <ctype.h>

/* project include files */
#include "xdebug_ng.h"
#include "catalog_common.h"
#include "event.h"
#include "xquota.h"
#include "pvr.h"
#include "xsetup.h"
#include "plugin_pullvod.h"
#include "plugin_collapse.h"
#include "xutils.h"
#include "record.h"
#include "rb.h"
#include "rb_common.h"

//#define myprintf //printf
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

#define _APP_FUNC_C_
#if 0
typedef int (*XDB_SQLITE_FILTER)(char* filterQ);
typedef XDB_SQLITE_FILTER SqlitefilterFUNC;
#endif


//
typedef struct _APPFUNC_FILTER
{
   XFILTER_FUNC_TYPE	filter_type;
   filterFUNC			filter_func;
} APPFUNC_FILTER;

typedef struct _SQLITE_APPFUNC_FILTER
{
   XFILTER_FUNC_TYPE	filter_type;
  SqlitefilterFUNC filter_func;
} SQLITE_APPFUNC_FILTER ;

typedef struct _APPFUNC_SORT
{
   XSORT_FUNC_TYPE		sort_type;
   sortFUNC			sort_func;
} APPFUNC_SORT;

typedef struct _SQLITE_APPFUNC_SORT
{
   XSORT_FUNC_TYPE	sort_type;
   SqlitesortFUNC sort_func;
} SQLITE_APPFUNC_SORT ;



typedef enum _E_XCTLG_FILTERS
{
	XPUSH_BY_EVENT_STATUS = 0,
	SERIES_BY_EVENT_STATUS,
	EXPLICITLY_BOOKED_EVENT_STATUS,
	MAN_REC_EVENT_STATUS

}E_XCTLG_FILTERS;
//for testing a filter. to be removed after testing
typedef enum E_CONVERT_INT_ST_
{
	E_CONVERT_INT_ST_NULL = 0,
	E_CONVERT_INT_ST_CONV_REQUIRED,			/*An event requires conversion*/
	E_CONVERT_INT_ST_CHECKING,				/*Checking if conversion is possible*/
	E_CONVERT_INT_ST_CONVERTING,			/*Conversion of an event*/
	E_CONVERT_INT_ST_CONV_CANCELLING,		/*Cancelling of a conversion, conversion in future is required*/
	E_CONVERT_INT_ST_RETRY,					/*Conversion failed, but retry in future required*/
	E_CONVERT_INT_ST_STOPPING,				/*Stopping of a conversion, conversion in future is not required*/
	E_CONVERT_INT_ST_CONV_NOT_REQUIRED		/*Conversion for an event is not required*/

}E_CONVERT_INT_ST;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/* Common functions (non-project specific) */
/* filter functions */
PRVFUNC XBOOL APPFUNC_filterHide (XCATHANDLE cat_handle,     /* NEW DB */
                                  XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterHiddenOnly (XCATHANDLE cat_handle,    /* NEW DB */
                                        XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecorded (XCATHANDLE cat_handle,    /* NEW DB */
                                      XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_FilterRemind ( XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle);  /* NEW DB */

PRVFUNC XBOOL APPFUNC_FilterRecord ( XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle);  /* NEW DB */

PRVFUNC XBOOL APPFUNC_filterBooked (XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordedByQuota (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_FilterCopy ( XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle);   /* NEW DB */

PRVFUNC XBOOL APPFUNC_filterClient (XCATHANDLE cat_handle,   /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRegular (XCATHANDLE cat_handle,   /* NEW DB */
                                     XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterViewed(XCATHANDLE cat_handle,
                                   XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterReviewBufferOnly(_in_ XCATHANDLE cat_handle,
							   _in_ XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterSaveFromReviewBuffer(_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle);


PRVFUNC XBOOL APPFUNC_filterEPGAll (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle);


PRVFUNC XBOOL APPFUNC_filterXPVR (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterDownloaded (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterFullyDownloadedNotViewed( XCATHANDLE cat_handle,
                                                      XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterDownloadBooked( XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle);


PRVFUNC XBOOL APPFUNC_filterBroadcast(XCATHANDLE cat_handle,
									   XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterIpVod(XCATHANDLE cat_handle,
									   XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterStrategyCimp(XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterPsched(XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterGroupMembers(XCATHANDLE cat_handle,
								   XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterEPGPdl(XCATHANDLE cat_handle,
                             XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterAllByEventStatus (XCATHANDLE cat_handle,
									                             XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterExplicitlyBookedByEventStatus(XCATHANDLE cat_handle,
											                             XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterXpushByEventStatus (XCATHANDLE cat_handle,
                             XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterSeriesByEventStatus (XCATHANDLE cat_handle,
									                             XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterManualRecordByEventStatus(XCATHANDLE cat_handle,
                             XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterFullyDwnloadedAndFailed (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle);
PRVFUNC XBOOL APPFUNC_filterFileNameExist(XCATHANDLE cat_handle,
                             XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterPpvmanIdExist(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle);



#ifdef CATALOG_TEST
PRVFUNC XBOOL APPFUNC_filterTest2Str (XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle);

#endif /* CATALOG_TEST */
/* sort functions */
PRVFUNC XLONG APPFUNC_sortTimeInternal ( XCATHANDLE cat_handle,
										XPROGHANDLE progHandle1,
										XPROGHANDLE progHandle2,
										XCATALOG_PROP time_prop);

PRVFUNC XLONG APPFUNC_sortTime ( XCATHANDLE cat_handle,
								XPROGHANDLE progHandle1,
								XPROGHANDLE progHandle2);

#ifdef RECORD_EXTENSIONS
PRVFUNC XLONG APPFUNC_sortTimeExtendedInternal( XCATHANDLE cat_handle,
									   XPROGHANDLE progHandle1,
									   XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortTimeExtended (XCATHANDLE cat_handle,
										XPROGHANDLE progHandle1,
										XPROGHANDLE progHandle2);
#endif

PRVFUNC XLONG APPFUNC_sortCopyIndex ( XCATHANDLE cat_handle,
									 XPROGHANDLE progHandle1,
									 XPROGHANDLE progHandle2);


PRVFUNC XLONG APPFUNC_sortAlphabetically(XCATHANDLE cat_handle,
										 XPROGHANDLE progHandle1,
										 XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortTimeReverse ( XCATHANDLE cat_handle,
									   XPROGHANDLE progHandle1,
									   XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortByProgIDInternal (XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle1,
											XPROGHANDLE prog_handle2);

PRVFUNC XLONG APPFUNC_sortByLocator (XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle1,
									 XPROGHANDLE prog_handle2);

PRVFUNC XLONG APPFUNC_sortByFileName (XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle1,
									  XPROGHANDLE prog_handle2);

PRVFUNC XLONG APPFUNC_sortByPpvmanID (XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle1,
									XPROGHANDLE prog_handle2);

PRVFUNC XSTATUS APPFUNC_GetFilterByTypeProject(XFILTER_FUNC_TYPE filter_type,
											   filterFUNC* filter);

PRVFUNC XSTATUS APPFUNC_GetTypeByFilterProject(filterFUNC filter,
											   XFILTER_FUNC_TYPE* filter_type);

PRVFUNC XSTATUS APPFUNC_GetSortByTypeProject(XSORT_FUNC_TYPE sort_type,
											 sortFUNC *sort);

PRVFUNC XSTATUS APPFUNC_GetTypeBySortProject(sortFUNC sort,
											 XSORT_FUNC_TYPE *sort_type);


PUBFUNC XSTATUS APPFUNC_GetSqliteFilterByType(XFILTER_FUNC_TYPE filter_type,
										SqlitefilterFUNC *filter);


PUBFUNC XSTATUS APPFUNC_GetSqliteSortByType(XSORT_FUNC_TYPE sort_type,
									  SqlitesortFUNC *sort);


PRVFUNC XBOOL APPFUNC_filterReviewBufferBodyOnly(_in_ XCATHANDLE cat_handle,
							   _in_ XPROGHANDLE prog_handle);
PRVFUNC XBOOL APPFUNC_filterReviewBufferLivepausefileOnly(_in_ XCATHANDLE  cat_handle,
											 _in_ XPROGHANDLE prog_handle);

PRVFUNC  XBOOL APPFUNC_SqliteFilterRecord (XCATHANDLE cat_handle,char* filterQ) ;
PRVFUNC XBOOL APPFUNC_SqlitefilterRecorded (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterReviewBufferOnly(XCATHANDLE cat_handle,char* qStr);
PRVFUNC XSTATUS APPFUNC_SqlitefilterDownloaded(XCATHANDLE cat_handle,char *filterQ);
PRVFUNC XBOOL APPFUNC_SqliteFilterBooked (XCATHANDLE cat_handle,char* filterQ) ;
PRVFUNC XBOOL APPFUNC_SqliteFilterExplicitlyBookedByEventStatus(XCATHANDLE cat_handle,char* queryString);
PRVFUNC XBOOL APPFUNC_filterXpushByEventStatus (XCATHANDLE cat_handle, XPROGHANDLE prog_handle);
PRVFUNC XBOOL APPFUNC_SqlitefilterSeriesByEventStatus (XCATHANDLE cat_handle,char* queryString);
PRVFUNC XBOOL APPFUNC_SqlitefilterManualRecordByEventStatus(XCATHANDLE cat_handle,char* queryString);
PRVFUNC XBOOL APPFUNC_SqlitefilterFullyDwnloadedAndFailed(XCATHANDLE cat_handle, char* queryString);
PRVFUNC XBOOL APPFUNC_SqlitefilterPpvmanIdExist(XCATHANDLE cat_handle,char* queryString);
PRVFUNC XBOOL APPFUNC_SqlitefilterFileNameExist(XCATHANDLE cat_handle,char* queryString);
PRVFUNC XBOOL APPFUNC_SqlitefilterPsched (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterEPGPdl(XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterDownloadBooked(XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterStrategyCimp (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterFullyDownloadedNotViewed(XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterXPVR (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterGroupMembers(XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterIpVod(XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterBroadcast(XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterEPGAll (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedByQuota (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterSaveFromReviewBuffer(XCATHANDLE cat_handle,char* filterQ);
XBOOL APPFUNC_SqlitefilterViewed(XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterReviewBufferAndFG(XCATHANDLE cat_handle,char* qStr);
PRVFUNC XBOOL APPFUNC_SqlitefilterRegular (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterClient (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqliteFilterCopy (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqliteFilterRemind (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterHide (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterReviewBufferBodyOnly(XCATHANDLE  cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterReviewBufferLivepausefileOnly(XCATHANDLE  cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterXpushByEventStatus (XCATHANDLE cat_handle,char* queryString);

PRVFUNC XBOOL APPFUNC_SqlitefilterHiddenOnly (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XLONG APPFUNC_SqlitesortTimeExtended(char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortCopyIndex (char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortByLocator (char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortByFileName (char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortByPpvmanID (char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortTimeReverse (char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortByProgIDInternal (char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortTime (char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortAlphabetically(char* sortQ);
PRVFUNC XLONG EXPIRY_SqliteSortExpired (char* sortQ);

PRVFUNC XLONG CACONVERT_SqliteSort(char* sortQ);
PRVFUNC XLONG SCHEDULER_SqliteSort(char* sortQ);
PRVFUNC XLONG PscRcmRecordStatesSqliteSort (char* sortQ);
PRVFUNC XLONG XSEMS_SqliteFilterDisappeared (XCATHANDLE cat_handle,char* filterQ);


PRVFUNC XLONG XSEMS_SqlitefilterSems  (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XLONG SCHEDULER_Sqlitefilter   (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XLONG  CACONVERT_SqliteFilter  (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XLONG EXPIRY_SqliteFilterExpired(XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XLONG PscRcmRecordStatesSqliteFilter   (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterAllByEventStatus(XCATHANDLE cat_handle,char* filterQ);

PUBFUNC XSTATUS CACONVERT_GettestConversionRequired(XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle,
												XBOOL* pConversion_required);


/*----------------------------------------------------------------------*/

//for testing only . to be removed after testing

PRVFUNC XBOOL XSEMS_TESTfilterSems (_in_ XCATHANDLE     cat_handle,
								_in_ XPROGHANDLE prog_handle);

PRVFUNC XBOOL SCHEDULER_TESTfilter (XCATHANDLE cat_handle,
								XPROGHANDLE prog_handle);

PRVFUNC XBOOL CACONVERT_TESTFilter(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);
PRVFUNC XBOOL EXPIRY_TESTFilterExpired (XCATHANDLE cat_handle,    /* NEW DB */
                                    XPROGHANDLE prog_handle);
PRVFUNC XBOOL TESTPscRcmRecordStatesFilter (_in_ XCATHANDLE  cat_handle, _in_ XPROGHANDLE prog_handle);
/*----------------------------------------------------------------------*/

/*Dummy sort functions*/
PRVFUNC XLONG EXPIRY_SortExpired_Dummy ( XCATHANDLE cat_handle,
									   XPROGHANDLE progHandle1,
									   XPROGHANDLE progHandle2);
PRVFUNC XLONG PscRcmRecordStatesSort_Dummy ( XCATHANDLE cat_handle,
									   XPROGHANDLE progHandle1,
									   XPROGHANDLE progHandle2);

PRVFUNC XLONG CACONVERT_Sort_Dummy ( XCATHANDLE cat_handle,
									   XPROGHANDLE progHandle1,
									   XPROGHANDLE progHandle2);

PRVFUNC XLONG SCHEDULER_Sort_Dummy ( XCATHANDLE cat_handle,
									   XPROGHANDLE progHandle1,
									   XPROGHANDLE progHandle2);

PRVFUNC XLONG XSEMS_FilterDisappeared_Dummy (XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle1,
									  XPROGHANDLE prog_handle2);

PRVFUNC XLONG APPFUNC_SqliteReviewBufferAndFGDummy(XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle1,
									  XPROGHANDLE prog_handle2);


/*----------------------------------------------------------------------*/


/* Mapping of Filter-types to Filter functions */
APPFUNC_FILTER appfunc_filters[] =
{
	{E_XFILTER_HIDDEN,(filterFUNC)APPFUNC_filterHide},
	{E_XFILTER_HIDDEN_ONLY,(filterFUNC)APPFUNC_filterHiddenOnly},
	{E_XFILTER_RECORDED,(filterFUNC)APPFUNC_filterRecorded},
	{E_XFILTER_BOOKED,(filterFUNC)APPFUNC_filterBooked},
	{E_XFILTER_RECORD,(filterFUNC)APPFUNC_FilterRecord},
	{E_XFILTER_REMIND,(filterFUNC)APPFUNC_FilterRemind},
	{E_XFILTER_COPY,(filterFUNC)APPFUNC_FilterCopy},
	{E_XFILTER_CLIENT,(filterFUNC)APPFUNC_filterClient},
	{E_XFILTER_SCHEDULE_EVENTS,(filterFUNC)APPFUNC_filterRegular},
	{E_XFILTER_VIEWED,(filterFUNC)APPFUNC_filterViewed},
	{E_XFILTER_REVIEW_BUFFER,(filterFUNC)APPFUNC_filterReviewBufferOnly},
	{E_XFILTER_SAVE_FROM_REVIEW_BUFFER,(filterFUNC)APPFUNC_filterSaveFromReviewBuffer},
	{E_XFILTER_RECORDED_BY_QUOTA,(filterFUNC)APPFUNC_filterRecordedByQuota},
	{E_XFILTER_EPG_ALL,(filterFUNC)APPFUNC_filterEPGAll},
	{E_XFILTER_BROADCAST,(filterFUNC)APPFUNC_filterBroadcast},
	{E_XFILTER_IPVOD,(filterFUNC)APPFUNC_filterIpVod},
	{E_XFILTER_GROUP_MEMBERS,(filterFUNC)APPFUNC_filterGroupMembers},
//TBD- move xtv filters to xtvfunc.c file.
#ifdef CATALOG_TEST
	{E_XFILTER_TEST_2STR,(filterFUNC)APPFUNC_filterTest2Str},
#endif /* CATALOG_TEST */
	{E_XFILTER_XPVR, (filterFUNC)APPFUNC_filterXPVR},
	{E_XFILTER_DOWNLOADED,(filterFUNC)APPFUNC_filterDownloaded},
	{E_XFILTER_FULLY_DOWNLOADED_NOT_VIEWED,(filterFUNC)APPFUNC_filterFullyDownloadedNotViewed},
	{E_XFILTER_STRATEGY_CIMP,(filterFUNC)APPFUNC_filterStrategyCimp},
	{E_XFILTER_DOWNLOAD_BOOKED,(filterFUNC)APPFUNC_filterDownloadBooked},
	{E_XFILTER_PSCHED,(filterFUNC)APPFUNC_filterPsched},
	{E_XFILTER_EPG_PDL,(filterFUNC)APPFUNC_filterEPGPdl},
    {E_XFILTER_BY_EVENT_STATUS,(filterFUNC)APPFUNC_filterExplicitlyBookedByEventStatus},
	{E_XFILTER_ALL_BY_EVENT_STATUS, (filterFUNC)APPFUNC_filterAllByEventStatus },
	{ E_XFILTER_XPUSH_BY_EVENT_STATUS, (filterFUNC)APPFUNC_filterXpushByEventStatus },
	{ E_XFILTER_SERIES_BY_EVENT_STATUS, (filterFUNC)APPFUNC_filterSeriesByEventStatus },
	{E_XFILTER_MANUAL_RECORD_BY_EVENT_STATUS,(filterFUNC)APPFUNC_filterManualRecordByEventStatus},
	{E_XFILTER_FULLY_DOWNLOADED_AND_FAILED,(filterFUNC)APPFUNC_filterFullyDwnloadedAndFailed},
	{E_XFILTER_REVIEW_BUFFER_BODY_ONLY,(filterFUNC)APPFUNC_filterReviewBufferBodyOnly},
	{E_XFILTER_REVIEW_BUFFER_LIVE_PAUSE_ONLY,(filterFUNC)APPFUNC_filterReviewBufferLivepausefileOnly},
	{E_XFILTER_FILE_NAME_EXIST,(filterFUNC)APPFUNC_filterFileNameExist},
	{E_XFILTER_PPVMAN_ID_EXIST,(filterFUNC)APPFUNC_filterPpvmanIdExist},
	{E_XFILTER_SEMS,(filterFUNC)XSEMS_TESTfilterSems},
	{E_XFILTER_SCHEDULER,(filterFUNC)SCHEDULER_TESTfilter},
	{E_XFILTER_CACONVERT,(filterFUNC)CACONVERT_TESTFilter},
	{E_XFILTER_EXPIRED,(filterFUNC)EXPIRY_TESTFilterExpired},
	{E_XFILTER_PSCRCM,(filterFUNC)TESTPscRcmRecordStatesFilter},
	{E_XFILTER_SEMS_DISAPPEARED,(filterFUNC)XSEMS_FilterDisappeared_Dummy},
	{E_XFILTER_RB_AND_FG,(filterFUNC)APPFUNC_SqliteReviewBufferAndFGDummy},
    {E_XFILTER_NONE, (filterFUNC)XNULL}
};

SQLITE_APPFUNC_FILTER appfunc_Sqlitefilters[] =
{
	{E_XFILTER_HIDDEN,(SqlitefilterFUNC)APPFUNC_SqlitefilterHide},
	{E_XFILTER_HIDDEN_ONLY,(SqlitefilterFUNC)APPFUNC_SqlitefilterHiddenOnly},
	{E_XFILTER_RECORDED,(SqlitefilterFUNC)APPFUNC_SqlitefilterRecorded},
	{E_XFILTER_BOOKED,(SqlitefilterFUNC)APPFUNC_SqliteFilterBooked},
	{E_XFILTER_RECORD,(SqlitefilterFUNC)APPFUNC_SqliteFilterRecord},
	{E_XFILTER_REMIND,(SqlitefilterFUNC)APPFUNC_SqliteFilterRemind},
	{E_XFILTER_COPY,(SqlitefilterFUNC)APPFUNC_SqliteFilterCopy},
	{E_XFILTER_CLIENT,(SqlitefilterFUNC)APPFUNC_SqlitefilterClient},
	{E_XFILTER_SCHEDULE_EVENTS,(SqlitefilterFUNC)APPFUNC_SqlitefilterRegular},
	{E_XFILTER_VIEWED,(SqlitefilterFUNC)APPFUNC_SqlitefilterViewed},
	{E_XFILTER_REVIEW_BUFFER,(SqlitefilterFUNC)APPFUNC_SqlitefilterReviewBufferOnly},
	{E_XFILTER_SAVE_FROM_REVIEW_BUFFER,(SqlitefilterFUNC)APPFUNC_SqlitefilterSaveFromReviewBuffer},
	{E_XFILTER_RECORDED_BY_QUOTA,(SqlitefilterFUNC)APPFUNC_SqlitefilterRecordedByQuota},
	{E_XFILTER_EPG_ALL,(SqlitefilterFUNC)APPFUNC_SqlitefilterEPGAll},
	{E_XFILTER_BROADCAST,(SqlitefilterFUNC)APPFUNC_SqlitefilterBroadcast},
	{E_XFILTER_IPVOD,(SqlitefilterFUNC)APPFUNC_SqlitefilterIpVod},
	{E_XFILTER_GROUP_MEMBERS,(SqlitefilterFUNC)APPFUNC_SqlitefilterGroupMembers},
//TBD- move xtv filters to xtvfunc.c file.
#ifdef CATALOG_TEST
	{E_XFILTER_TEST_2STR,(SqlitefilterFUNC)APPFUNC_SqlitefilterTest2Str},
#endif /* CATALOG_TEST */
	{E_XFILTER_XPVR, (SqlitefilterFUNC)APPFUNC_SqlitefilterXPVR},
	{E_XFILTER_DOWNLOADED,(SqlitefilterFUNC)APPFUNC_SqlitefilterDownloaded},
	{E_XFILTER_FULLY_DOWNLOADED_NOT_VIEWED,(SqlitefilterFUNC)APPFUNC_SqlitefilterFullyDownloadedNotViewed},
	{E_XFILTER_STRATEGY_CIMP,(SqlitefilterFUNC)APPFUNC_SqlitefilterStrategyCimp},
	{E_XFILTER_DOWNLOAD_BOOKED,(SqlitefilterFUNC)APPFUNC_SqlitefilterDownloadBooked},
	{E_XFILTER_PSCHED,(SqlitefilterFUNC)APPFUNC_SqlitefilterPsched},
	{E_XFILTER_EPG_PDL,(SqlitefilterFUNC)APPFUNC_SqlitefilterEPGPdl},
    {E_XFILTER_BY_EVENT_STATUS,(SqlitefilterFUNC)APPFUNC_SqliteFilterExplicitlyBookedByEventStatus},
	{E_XFILTER_ALL_BY_EVENT_STATUS, (SqlitefilterFUNC)APPFUNC_SqlitefilterAllByEventStatus },
	{E_XFILTER_XPUSH_BY_EVENT_STATUS, (SqlitefilterFUNC)APPFUNC_SqlitefilterXpushByEventStatus },
	{ E_XFILTER_SERIES_BY_EVENT_STATUS, (SqlitefilterFUNC)APPFUNC_SqlitefilterSeriesByEventStatus },
	{E_XFILTER_MANUAL_RECORD_BY_EVENT_STATUS,(SqlitefilterFUNC)APPFUNC_SqlitefilterManualRecordByEventStatus},
	{E_XFILTER_FULLY_DOWNLOADED_AND_FAILED,(SqlitefilterFUNC)APPFUNC_SqlitefilterFullyDwnloadedAndFailed},
	{E_XFILTER_REVIEW_BUFFER_BODY_ONLY,(SqlitefilterFUNC)APPFUNC_SqlitefilterReviewBufferBodyOnly},
	{E_XFILTER_REVIEW_BUFFER_LIVE_PAUSE_ONLY,(SqlitefilterFUNC)APPFUNC_SqlitefilterReviewBufferLivepausefileOnly},
	{E_XFILTER_FILE_NAME_EXIST,(SqlitefilterFUNC)APPFUNC_SqlitefilterFileNameExist},
	{E_XFILTER_PPVMAN_ID_EXIST,(SqlitefilterFUNC)APPFUNC_SqlitefilterPpvmanIdExist},

	{E_XFILTER_SEMS,(SqlitefilterFUNC)XSEMS_SqlitefilterSems},
	{E_XFILTER_SCHEDULER,(SqlitefilterFUNC)SCHEDULER_Sqlitefilter},
	{E_XFILTER_CACONVERT,(SqlitefilterFUNC)CACONVERT_SqliteFilter},
	{E_XFILTER_EXPIRED,(SqlitefilterFUNC)EXPIRY_SqliteFilterExpired},
	{E_XFILTER_PSCRCM,(SqlitefilterFUNC)PscRcmRecordStatesSqliteFilter},
	{E_XFILTER_SEMS_DISAPPEARED,(SqlitefilterFUNC)XSEMS_SqliteFilterDisappeared},
	{E_XFILTER_RB_AND_FG,(SqlitefilterFUNC)APPFUNC_SqlitefilterReviewBufferAndFG},
    {E_XFILTER_NONE, (SqlitefilterFUNC)XNULL}
};



SQLITE_APPFUNC_SORT appfunc_Sqlitesorts[] =
{

 #ifdef RECORD_EXTENSIONS
	{E_XSORT_TIME,(SqlitesortFUNC)APPFUNC_SqlitesortTimeExtended},
	{E_XSORT_TIME_EXTENDED,(SqlitesortFUNC)APPFUNC_SqlitesortTimeExtended},
#else
	{E_XSORT_TIME,(SqlitesortFUNC)APPFUNC_SqlitesortTime},
	{E_XSORT_TIME_EXTENDED,(SqlitesortFUNC)APPFUNC_SqlitesortTime},
#endif

	{E_XSORT_COPY_INDEX,(SqlitesortFUNC)APPFUNC_SqlitesortCopyIndex},
	{E_XSORT_ALPHABETICALLY,(SqlitesortFUNC)APPFUNC_SqlitesortAlphabetically},
    {E_XSORT_TIME_REVERSE,(SqlitesortFUNC)APPFUNC_SqlitesortTimeReverse},
    {E_XSORT_PROGRAM_ID,(SqlitesortFUNC)APPFUNC_SqlitesortByProgIDInternal},
    {E_XSORT_LOCATOR,(SqlitesortFUNC)APPFUNC_SqlitesortByLocator},
    {E_XSORT_FILE_NAME,(SqlitesortFUNC)APPFUNC_SqlitesortByFileName},
    {E_XSORT_PPVMAN_ID,(SqlitesortFUNC)APPFUNC_SqlitesortByPpvmanID},
    {E_XSORT_EXPRIED,(SqlitesortFUNC)EXPIRY_SqliteSortExpired},
    {E_XSORT_PSCRCM_RECORDSTATE ,(SqlitesortFUNC)PscRcmRecordStatesSqliteSort},
	{E_XSORT_CACONVERT ,(SqlitesortFUNC)CACONVERT_SqliteSort},
	{E_XSORT_SCHEDULER ,(SqlitesortFUNC)SCHEDULER_SqliteSort},
	{E_XSORT_NONE,(SqlitesortFUNC)XNULL}
};
/* Mapping of Sort-types to Sort functions */
APPFUNC_SORT appfunc_sorts[] =
{

 #ifdef RECORD_EXTENSIONS
	{E_XSORT_TIME,(sortFUNC)APPFUNC_sortTimeExtended},
	{E_XSORT_TIME_EXTENDED,(sortFUNC)APPFUNC_sortTimeExtended},
#else
	{E_XSORT_TIME,(sortFUNC)APPFUNC_sortTime},
	{E_XSORT_TIME_EXTENDED,(sortFUNC)APPFUNC_sortTime},
#endif

	{E_XSORT_COPY_INDEX,(sortFUNC)APPFUNC_sortCopyIndex},
	{E_XSORT_ALPHABETICALLY,(sortFUNC)APPFUNC_sortAlphabetically},
    {E_XSORT_TIME_REVERSE,(sortFUNC)APPFUNC_sortTimeReverse},
    {E_XSORT_PROGRAM_ID,(sortFUNC)APPFUNC_sortByProgIDInternal},
    {E_XSORT_LOCATOR,(sortFUNC)APPFUNC_sortByLocator},
    {E_XSORT_FILE_NAME,(sortFUNC)APPFUNC_sortByFileName},
    {E_XSORT_PPVMAN_ID,(sortFUNC)APPFUNC_sortByPpvmanID},
    {E_XSORT_EXPRIED,(sortFUNC)EXPIRY_SortExpired_Dummy },
    {E_XSORT_PSCRCM_RECORDSTATE ,(sortFUNC)PscRcmRecordStatesSort_Dummy },
	{E_XSORT_CACONVERT ,(sortFUNC)CACONVERT_Sort_Dummy },
	{E_XSORT_SCHEDULER ,(sortFUNC)SCHEDULER_Sort_Dummy },
	{E_XSORT_NONE,(sortFUNC)XNULL}
};

/* The include of the file is here to insert the declarations of all
project specific functions before definitions, and their definitions
after common functions declarations */

#include "xtv_project_appfunc_msdb.c" /* see what we did here ? ;)  */

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC XSTATUS APPFUNC_GetSqliteFilterByType(XFILTER_FUNC_TYPE filter_type,
										SqlitefilterFUNC *filter)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetSqliteFilterByType)

    XSTATUS stat = X_OK;
	int indx = 0;

    *filter = XNULL;

//	myprintf("in function APPFUNC_GetSqliteFilterByType()\n");

	while(appfunc_Sqlitefilters[indx].filter_type != E_XFILTER_NONE){
		if(appfunc_Sqlitefilters[indx].filter_type == filter_type){
			*filter = appfunc_Sqlitefilters[indx].filter_func;
//				myprintf("found in appfun filters()\n");
			break;
		}
		indx++;
	}

	/* if didn't find filter function, search for it on project function */
	if((filter_type != E_XFILTER_NONE) && (*filter == XNULL )){
//		myprintf("checkin in prj specific filters ()\n");
        stat = APPFUNC_GetSqliteFilterByTypeProject(filter_type, filter);
    }

    if(stat != X_OK){
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
		"No filter function match filter type %d",filter_type);
		XDEBUG_ASSERT_ZERO("No filter functions match filter type");
    }

    return stat;
}





/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetFilterByType(XFILTER_FUNC_TYPE filter_type,
										filterFUNC *filter)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetFilterByType)

    XSTATUS stat = X_OK;
	int indx = 0;

    *filter = XNULL;

	while(appfunc_filters[indx].filter_type != E_XFILTER_NONE){

		if(appfunc_filters[indx].filter_type == filter_type){
			*filter = appfunc_filters[indx].filter_func;
			break;
		}
		indx++;
	}

	/* if didn't find filter function, search for it on project function */
	if((filter_type != E_XFILTER_NONE) && (*filter == XNULL )){
        stat = APPFUNC_GetFilterByTypeProject(filter_type, filter);
    }

    if(stat != X_OK){
		;
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
		"No filter function match filter type %d",filter_type);
		XDEBUG_ASSERT_ZERO("No filter functions match filter type");
    }

    return stat;
}





/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetTypeByFilter(filterFUNC filter_func,
										XFILTER_FUNC_TYPE* filter_type)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetTypeByFilter)

    XSTATUS stat = X_OK;
	int indx = 0;

    *filter_type = E_XFILTER_NONE;

	while(appfunc_filters[indx].filter_func != XNULL){

		if(appfunc_filters[indx].filter_func == filter_func){
			*filter_type = appfunc_filters[indx].filter_type;
		}
		indx++;
	}

	/* if didn't find filter type, search for it on project function */
	if((filter_func != XNULL ) && (*filter_type == E_XFILTER_NONE)){
        stat = APPFUNC_GetTypeByFilterProject(filter_func,filter_type);
    }

    return stat;
}


PUBFUNC XSTATUS APPFUNC_GetSqliteSortByType(XSORT_FUNC_TYPE sort_type,
									  SqlitesortFUNC *sort)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetSortByType)

    XSTATUS stat = X_OK;
	int indx = 0;

    *sort = XNULL;

	while(appfunc_Sqlitesorts[indx].sort_type != E_XSORT_NONE){

		if(appfunc_Sqlitesorts[indx].sort_type == sort_type){
			*sort = appfunc_Sqlitesorts[indx].sort_func;
		}
		indx++;
	}

	/* if didn't find sort function, search for it on project function */
	if((sort_type != E_XSORT_NONE) && (*sort == XNULL )){
	 	stat = APPFUNC_GetSqliteSortByTypeProject(sort_type, sort);
	}

 	if(stat != X_OK){
		;
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
		"No sort function match sort type %d",sort_type);
		XDEBUG_ASSERT_ZERO("No sort function match sort type");
 	}

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetSortByType(XSORT_FUNC_TYPE sort_type,
									  sortFUNC *sort)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetSortByType)

    XSTATUS stat = X_OK;
	int indx = 0;

    *sort = XNULL;

	while(appfunc_sorts[indx].sort_type != E_XSORT_NONE){

		if(appfunc_sorts[indx].sort_type == sort_type){
			*sort = appfunc_sorts[indx].sort_func;
		}
		indx++;
	}

	/* if didn't find sort function, search for it on project function */
	if((sort_type != E_XSORT_NONE) && (*sort == XNULL )){
	 	stat = APPFUNC_GetSortByTypeProject(sort_type, sort);
	}

 	if(stat != X_OK){
		;
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
		"No sort function match sort type %d",sort_type);
		XDEBUG_ASSERT_ZERO("No sort function match sort type");
 	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetTypeBySort(sortFUNC sort_func,
										XSORT_FUNC_TYPE* sort_type)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetTypeBySort)

    XSTATUS stat = X_OK;
	int indx = 0;

    *sort_type = E_XSORT_NONE;

	while(appfunc_sorts[indx].sort_func != XNULL){

		if(appfunc_sorts[indx].sort_func == sort_func){
			*sort_type = appfunc_sorts[indx].sort_type;
		}
		indx++;
	}

	/* if didn't find sort type, search for it on project function */
	if((sort_func != XNULL ) && (*sort_type == E_XSORT_NONE)){
        stat = APPFUNC_GetTypeBySortProject(sort_func,sort_type);
    }

    return stat;
}
/*===========================================================================*/
PUBFUNC void APPFUNC_GetDvbSortSubStringBoundaries(
	_in_  XUCHAR *string,
	_in_  int size,
	_out_ int *subStringStartIndex,
	_out_ int *subStringLength)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetDvbSortSubStringBoundaries)

	int i = 0;

	*subStringStartIndex = 0;
    *subStringLength = size - 1;

	for (i = 0;  i < size; i ++) {
		if ((string[i]==DVB_EMPHASIZE_START) || (string[i]==DVB_EMPHASIZE_START2)){
			*subStringStartIndex = i+1;
			continue;
		}

		if ((string[i]=='\0') || (string[i]==DVB_EMPHASIZE_END)){
			*subStringLength = i - *subStringStartIndex;
			return;
		}
	}

    /* did not found end char */
    *subStringLength = size - *subStringStartIndex - 1;
    return;
}

/*---------------------------------------------------------------------------*/
PUBFUNC void APPFUNC_RemoveDvbCharacters(_in_ const XUCHAR *str, _out_ XUCHAR *cleanStr)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_RemoveDvbCharacters)

	int i=0, j=0;
	int strLength = 0;

	strLength = strlen((char*)str);
	while (i < strLength)
	{
		if ((str[i]==DVB_EMPHASIZE_START) || (str[i]==DVB_EMPHASIZE_START2)
		  ||(str[i]==DVB_EMPHASIZE_END) || (str[i]=='\0')){
			i++;
		} else {
			cleanStr[j] = str[i];
			i++;
			j++;
		}
	}
	cleanStr[j] = '\0';
}
/* */
PRVFUNC XBOOL APPFUNC_SqlitefilterHide (XCATHANDLE cat_handle,char* filterQ)
{


	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterHide )



	strcat(filterQ,"CFN_MKD_DLTD=0 AND "
		 			"SHOW_ITEM=1 AND "
		 			"IS_DSAPRD=0 AND "
		 			"IS_DELETED=0 AND "
		 			"IS_DLTD=0 AND "
		            "EV_STS !=12 AND "
		            "HSTRY_ST IN  (4,0,1) AND "
		            "PLN_FLGS &16 !=0 ");




#ifdef PRINT_QUERIES
		XDEBUG_LOW_REPORT_1(0u, "filter string is %s", filterQ );
#endif

	return XTRUE;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterHide (XCATHANDLE cat_handle,     /* NEW DB */
                                  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters out hidden programs
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterHide)

	XSTATUS stat = X_OK;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XULONG planer_flags = 0;
    XBOOL isHidden, isDisappear, isDeleted, isLive,is_marked_deleted;
	XBOOL is_ipvod_member;
	XBOOL is_to_del = XFALSE;
	XBOOL isCollapseMember = XFALSE;

	stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
		E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,&is_marked_deleted);/*is program marked as deleted*/

	if(is_marked_deleted == XTRUE)
		return XFALSE;

    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle,
		&isHidden); /*is program hidden*/
    if (isHidden == XTRUE)
        return XFALSE;
    CATALOG_IsDisappearedItem (cat_handle, prog_handle,
		&isDisappear); /*is program disappeared*/
    if (isDisappear == XTRUE)
        return XFALSE;
    CATALOG_IsDeletedItem(cat_handle, prog_handle, &isDeleted);
    if (isDeleted == XTRUE) {
        return XFALSE;
    }
	/* if program is going to be deleted filter it out*/
    CATALOG_IsToBeDeletedItem (cat_handle, prog_handle, &is_to_del);
    if (is_to_del == XTRUE) {
	    return XFALSE;
    }

    CATALOG_IsLiveItem(cat_handle, prog_handle, &isLive);
    if (isLive == XTRUE) {
        return XFALSE;
    }
	/* we don't check history-only events */
	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
		E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

	if ((stat == X_OK) &&
		(history_state == E_XHISTORY_STATE_SAVED ||
		history_state == E_XHISTORY_STATE_SAVING))
	{
		return XFALSE;
	}

	if(stat == X_OK){
		stat = CATALOG_IsIpVodMember(cat_handle, prog_handle,&is_ipvod_member);
	}

	if((stat == X_OK) && (is_ipvod_member == XTRUE))
		return XFALSE;

	/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);

	if ((stat != X_OK) || ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;

	/* filter out Collapse members */
	isCollapseMember=CTLG_PLUGIN_CLPS_IsCollapseMember(cat_handle, prog_handle);
	if ((stat== X_OK) && (isCollapseMember == XTRUE))
		return XFALSE;

    return XTRUE;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterHiddenOnly (XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterHiddenOnly )
	strcat(filterQ," IS_IP_PRG_AST=0 AND HSTRY_ST IN (4,0,1) AND SHOW_ITEM=0 ");
	return XTRUE;



}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterHiddenOnly (XCATHANDLE cat_handle,    /* NEW DB */
                                        XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in hidden programs.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterHiddenOnly)

    XBOOL isHidden;
	XSTATUS stat = X_OK;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE;

//	myprintf("in APPFUNC_filterHiddenOnly :%d\n",prog_handle);
	/* filter out IPVOD assets */
	if (stat == X_OK)
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if((stat == X_OK) && (isIpvod == XTRUE)){
		//myprintf("ipvod failed %d \n",prog_handle);

		return XFALSE;
		}

	/* we don't check history-only events */
	if (stat == X_OK)
	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
		E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

	if ((stat == X_OK) &&
		(history_state == E_XHISTORY_STATE_SAVED ||
		history_state == E_XHISTORY_STATE_SAVING))
	{
//		myprintf("history failed %d \n",prog_handle);
		return XFALSE;
	}

    CATALOG_IsHiddenItem (cat_handle, prog_handle, &isHidden); /*is program hidden*/
    if (isHidden == XTRUE){
//		myprintf("pass: %d \n",prog_handle);
        return XTRUE;
    	}

//	myprintf("hidden failed %d \n",prog_handle);

    return XFALSE;
}

PRVFUNC XBOOL APPFUNC_SqliteFilterRemind (XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqliteFilterRemind )


//	myprintf("In fucntion APPFUNC_SqliteFilterRemind\n");

	strcat(filterQ,"IS_IP_PRG_AST=0 AND IS_DLTD=0 AND SHOW_ITEM=1 "
				   "AND IS_TEMP=0 AND HSTRY_ST IN (4,0,1) AND SRGY_RMD=1 ");
	return XTRUE;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterRemind ( XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in reminders.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{   /* NEW DB */
	XDEBUG_DEFINE_FUNC(APPFUNC_FilterRemind)

    XBOOL is_hidden = XFALSE;					/*is program hidden*/
    XBOOL is_to_del = XFALSE;					/*is program to be deleted (recording,playing)*/
    XBOOL is_conf = XTRUE;					/*is conflict exist-return value*/
    XBOOL is_temp = XFALSE;					/*is program temporary*/
    XSTATUS stat = X_OK;						/*function status*/
    XBOOL is_strategy_remind = XFALSE; /* is booking strategy is remind */
    XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
    XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
	if (stat == X_OK)
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if((stat == X_OK) && (isIpvod == XTRUE))
		return XFALSE;

    /*if program is hidden igore it*/
	if (stat == X_OK)
    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE)) {
        is_conf = XFALSE;
    }
    /*mika added  15/04/01 - hope this is ok!!!
		if program is going to be deleted filter it out*/
    if (stat == X_OK) {
        stat = CATALOG_IsToBeDeletedItem (cat_handle, prog_handle, &is_to_del);
        if ((stat == X_OK) && (is_to_del == XTRUE) && (is_conf == XTRUE)) {
            is_conf = XFALSE;
        }
    }

    if (stat == X_OK) {
        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_temp);
        if ((stat == X_OK) && (is_temp == XTRUE) && (is_conf == XTRUE)) {
            is_conf = XFALSE;
        }
    }

	/* we don't check history-only events */
	if (stat == X_OK && is_conf == XTRUE)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
            is_conf = XFALSE;
        }
    }


	stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND, &is_strategy_remind);

    if ((stat == X_OK) && (is_conf == XTRUE)) {
        if (is_strategy_remind == XFALSE) {
            is_conf = XFALSE;
        }
    }

    return is_conf;
}


PRVFUNC  XBOOL APPFUNC_SqliteFilterRecord (XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqliteFilterRecord )


//	myprintf("in function APPFUNC_SqliteFilterRecord \n");

	strcat(filterQ,"IS_IP_PRG_AST=0 AND SHOW_ITEM=1 AND IS_DLTD=0 "
					"AND HSTRY_ST IN  (4,0,1)  AND SRGY_REC=1 AND INT_REC_ST !=0 ");
	return XTRUE;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterRecord ( XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters out reminders.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{   /* NEW DB */
	XDEBUG_DEFINE_FUNC(APPFUNC_FilterRecord)

    XBOOL is_in = XTRUE;					/*is item in filter -return value*/
    XSTATUS stat = X_OK;						/*function status*/
    XBOOL is_hidden = XFALSE;					/*is program hidden*/
    XBOOL is_to_del = XFALSE;					/*is program to be deleted (recording,playing)*/
    XBOOL is_strategy_record = XFALSE; /* is booking strategy is record*/
    XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
    XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
	if ((stat == X_OK) && ((is_in == XTRUE))){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE))
			is_in = XFALSE;
	}

    /*if program is hidden ignore it*/
	if ((stat == X_OK) && (is_in == XTRUE)){
    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE)) {
			is_in = XFALSE;
		}
    }

    /*mika added  15/04/01 - hope this is ok!!!
		if program is going to be deleted filter it out*/
    if ((stat == X_OK)&& (is_in == XTRUE)) {
        stat = CATALOG_IsToBeDeletedItem (cat_handle, prog_handle, &is_to_del);
        if ((stat == X_OK) && (is_to_del == XTRUE)) {

//			myprintf("prog handle %d IS DELETED =%d \n",prog_handle,is_to_del);
            is_in = XFALSE;
        }
		else
			{
//			myprintf("prog handle %d IS DELETED =%d \n",prog_handle,is_to_del);


			}
    }

	/* we don't check history-only events */
	if (stat == X_OK && is_in == XTRUE)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
            is_in = XFALSE;
        }
    }

	if ((stat == X_OK) && (is_in == XTRUE)) {
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &is_strategy_record);
		if ((stat == X_OK)&&(is_strategy_record == XFALSE)) {
            is_in = XFALSE;
        }
    }

    if ((stat == X_OK) && (is_in == XTRUE)) {
        if (EVENT_InNoRecordState(cat_handle, prog_handle)) {
            is_in = XFALSE;
        }
    }

    return is_in;
}

PRVFUNC XBOOL APPFUNC_SqliteFilterBooked (XCATHANDLE cat_handle,char* filterQ)
{


	XDEBUG_DEFINE_FUNC(APPFUNC_SqliteFilterBooked )


	strcat(filterQ,"IS_IP_PRG_AST=0 AND CFN_MKD_DLTD=0 AND SHOW_ITEM=1 AND "
					"IS_DELETED=0 AND IS_DSAPRD=0 AND HSTRY_ST IN (4,0,1) AND "
					"EV_STS IN (2,9)");
	return XTRUE;
}

/*---------------------------------------------------------------------------*/
static XBOOL APPFUNC_filterBooked (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in booked programs (items that are not
				on the disk).
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterBooked)

    XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
    XBOOL	is_hidden = XFALSE;				/*is program hidden*/
    XBOOL	is_deleted = XFALSE;				/*is program going to be deleted or not*/
    XBOOL	is_Disappear = XFALSE,is_marked_deleted;				/*is program disappeared */
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE))
			return XFALSE;
	}

	stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
		E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,&is_marked_deleted);/*is program marked as deleted*/
	if(is_marked_deleted == XTRUE)
		return XFALSE;

    /*we don't check hidden programs*/
    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE)) {
        return XFALSE;
    }

    /*we don't check deleted programs*/
    if (stat == X_OK)
        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
    if ((stat == X_OK) && (is_deleted == XTRUE)) {
        return XFALSE;
    }

    /*we don't check disappeared programs*/
    if (stat == X_OK)
        stat = CATALOG_IsDisappearedItem (cat_handle,
			prog_handle, &is_Disappear);
    if ((stat == X_OK) && (is_Disappear == XTRUE)) {
        return XFALSE;
    }

	/* we don't check history-only events */
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			return XFALSE;
		}
	}

    /* NOTE: this filter includes "to be deleted" items */

    /* NOTE: this filter includes "temp" items */

    if (stat == X_OK)
        XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

    return ((event_status == E_XEVENT_STAT_REMIND) ||
		(event_status == E_XEVENT_STAT_RECORD)) ? XTRUE : XFALSE;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedByQuota (XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterRecordedByQuota )


	strcat(filterQ,"IS_IP_PRG_AST=0 AND DSK_QTA_ID=? AND IS_DELETED=0 AND "
					"SHOW_ITEM=1 AND IS_DSAPRD=0 AND HSTRY_ST IN (4,0,1) AND "
					"IS_DLTD=0 AND INT_REC_ST IN (5,3,4) AND (IS_RB=0 OR SV_FRM_RB=1 OR LST_SV_PNT>0) AND "
					"EV_STS !=6 AND  IS_PLAYIN=0");


//	myprintf("in function APPFUNC_SqlitefilterRecordedByQuota \n");

	return XTRUE;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordedByQuota (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in only events that has contant on the disk and
	belong to a specific quota
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordedByQuota)

    XBOOL is_hidden = XFALSE;					/*is program hidden*/
    XBOOL is_disappeared = XTRUE;
    XBOOL is_deleted = XFALSE;                /*is program going to be deleted or not*/
    XBOOL is_to_del = XFALSE;					/*is program to be deleted (recording,playing)*/
    XBOOL is_conf = XTRUE;					/*is conflict exist-return value*/
    XSTATUS stat = X_OK;						/*function status*/
	XQUOTA_ID filter_by_quota_id = XQUOTA_ID_ILLEGAL;
	XQUOTA_ID quota_id = XQUOTA_ID_ILLEGAL;
	XBOOL	  isQuotaExist = XTRUE;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL is_sfrb = XFALSE;
	XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE))
			return XFALSE;
	}

	/* check whether events is in the same quota */

	/*Get the Quota that we want to filter in*/
	if(stat == X_OK)
	{
        stat = XCATALOG_GetFilterData(cat_handle, (XULONG *) &filter_by_quota_id);
//		myprintf("APPFUNC_filterRecordedByQuota fun:proghandle : %d filter data is %d \n",prog_handle,filter_by_quota_id);


	}
	/*check if the quota that we got is a valid quota*/
	if (stat == X_OK)
	{
		stat = XQUOTA_IsPresent(filter_by_quota_id,&isQuotaExist);
	}

	if ((stat == X_OK) && (!isQuotaExist))
	{
		return XFALSE;
	}
	/*get the event quota*/
	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_DISK_QUOTA_ID, &quota_id);
	}
	/*compare the event quota and the filter quota*/
	if ((stat == X_OK) && (filter_by_quota_id != quota_id))
	{
		return XFALSE;
	}

    /*deleted programs are not conflicting*/
    /*we don't need to now since we immediately delete*/
    if (stat == X_OK)
        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
    if ((stat == X_OK) && (is_deleted == XTRUE) && (is_conf == XTRUE))
	{
        is_conf = XFALSE;
    }
    /*in future phase we need to include live pause program*/
    /*if program is hidden ignore it*/
    if (stat == X_OK)
        stat = CATALOG_IsHiddenItem (cat_handle, prog_handle,
			&is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE))
	{
        is_conf = XFALSE;
    }
    /*disappeared programs are not conflicting (even if we allow future
		estimates when calculating disk conflict. */
    if (stat == X_OK)
        stat = CATALOG_IsDisappearedItem (cat_handle,
		prog_handle, &is_disappeared);

    if ((stat == X_OK) && (is_disappeared == XTRUE))
	{
        is_conf = XFALSE;
    }
    /*mika added  15/04/01 - hope this is ok!!! if program is going
		to be deleted filter it out*/
    if (stat == X_OK)
	{
        stat = CATALOG_IsToBeDeletedItem (cat_handle,
			prog_handle, &is_to_del);
        if ((stat == X_OK) && (is_to_del == XTRUE) && (is_conf == XTRUE))
		{
            is_conf = XFALSE;
        }
    }

	/* we don't check history-only events */
	if (stat == X_OK && is_conf == XTRUE)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			is_conf = XFALSE;
		}
	}


    /*only recorded/recording events are conflicting*/
    if ((stat == X_OK) && (is_conf == XTRUE))
	{
        if ((EVENT_InRecordedState (cat_handle, prog_handle) == XFALSE) &&
                (EVENT_InActualRecordingState (cat_handle, prog_handle) == XFALSE))
		{
//			myprintf("SABITHA EVENT_InActualRecordingState failed \n");
            is_conf = XFALSE;
        }
    }
    if ((stat == X_OK) && (is_conf == XTRUE))
	{
        if (CATALOG_IsReviewBuffer(cat_handle, prog_handle) == XTRUE)
		{
			stat = CATALOG_IsSavedOrSaveingItemFromRB(cat_handle, prog_handle, &is_sfrb);

			if(!is_sfrb)
			{
//				myprintf("SABITHA CATALOG_IsSavedOrSaveingItemFromRB failed \n");
	            is_conf = XFALSE;
			}
        }
    }

    /*if event is failed, it isn't conflicting
    (suppose to be deleted by now*/
    if ((stat == X_OK) && (is_conf == XTRUE))
	{
        if (EVENT_IsFailed(cat_handle, prog_handle) == XTRUE)
		{
//			myprintf("SABITHA EVENT failed \n");
            is_conf = XFALSE;
        }
    }

	/* DirecTV: Filter out Events being played */
	if ((stat == X_OK) && (is_conf == XTRUE)) {
		if (EVENT_InPlayingState(cat_handle, prog_handle) == XTRUE)
		{

//			myprintf("SABITHA EVENT_InPlayingState failed \n");
			is_conf = XFALSE;
		}
	}

	if(is_conf)
	{
		XDEBUG_HIGH_REPORT_1(0u,"The program %d in the filter", prog_handle);
	}
	else
	{
		XDEBUG_HIGH_REPORT_1(0u,"The program %d NOT in the filter", prog_handle);
	}
	return is_conf;
}

PRVFUNC XBOOL APPFUNC_SqliteFilterCopy (XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqliteFilterCopy )


//	myprintf("in fucntion APPFUNC_SqliteFilterCopy\n");

	strcat(filterQ,"IS_IP_PRG_AST=0 AND SHOW_ITEM=1 AND IS_DLTD=0 AND "
				   "IS_TEMP=0 AND HSTRY_ST IN (4,0,1) AND CP_IND>0");
	return XTRUE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterCopy ( XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle)
/*!<
  \Description: function filters in programs to be copied.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{    /* NEW DB */
	XDEBUG_DEFINE_FUNC(APPFUNC_FilterCopy)

    XBOOL is_hidden = XFALSE;					/*is program hidden*/
    XBOOL is_to_del = XFALSE;					/*is program to be deleted (recording,playing)*/
    XBOOL is_conf = XTRUE;					/*is conflict exist-return value*/
    XBOOL is_temp = XFALSE;					/*is program temporary*/
    XSTATUS stat = X_OK;						/*function status*/
    XUCHAR copyIndex = (XUCHAR)-1;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
	if ((stat == X_OK)&& (is_conf == XTRUE)) {
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE))
			is_conf = XFALSE;
	}

    /*if program is hidden igore it*/
	if ((stat == X_OK)&& (is_conf == XTRUE)) {
    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE)) {
        is_conf = XFALSE;
    }
	}
    /*if program is going to be deleted filter it out*/
    if ((stat == X_OK)&& (is_conf == XTRUE)) {
        stat = CATALOG_IsToBeDeletedItem (cat_handle, prog_handle, &is_to_del);
        if ((stat == X_OK) && (is_to_del == XTRUE)) {
            is_conf = XFALSE;
        }
    }

    if ((stat == X_OK)&& (is_conf == XTRUE)) {
        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_temp);
        if ((stat == X_OK) && (is_temp == XTRUE)) {
            is_conf = XFALSE;
        }
    }

 	/* we don't check history-only events */
	if (stat == X_OK && is_conf == XTRUE)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);
		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			is_conf = XFALSE;
		}
	}

    if ((stat == X_OK) && (is_conf == XTRUE)) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_COPY_INDEX, (XULONG *) & copyIndex);
		if ((stat == X_OK)&& (copyIndex <= XCATALOG_COPY_INDEX_DEFAULT)) {
            is_conf = XFALSE;
        }
    }

    return is_conf;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterClient (XCATHANDLE cat_handle,char* filterQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterClient )


	strcat(filterQ,"IS_IP_PRG_AST=0 AND BKNG_CLNT_ID=? AND HSTRY_ST IN (4,0,1)");

//	myprintf("in function APPFUNC_SqlitefilterClient \n");

	return(XTRUE);


}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterClient (XCATHANDLE cat_handle,   /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters by catalog client.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterClient)

    XSTATUS stat = X_OK;
    XCLIENT_ID catalog_client_ID;
    XCLIENT_ID client_id;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
	if (stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE))
			return XFALSE;
	}

    /* get client of program */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber(cat_handle,
			prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &client_id);
    }
    /* get client of catalog */
    if (stat == X_OK) {
        stat = XCATALOG_GetClient(cat_handle, &catalog_client_ID);
    }

    /* compare client ids. */
    if ((stat == X_OK) && (client_id != catalog_client_ID)) {
        return XFALSE;
    }

	/* we don't check history-only events - as per David Fink 29/3/05 */
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			return XFALSE;
		}
	}

    return XTRUE;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterRegular (XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterRegular )


//	myprintf("in function APPFUNC_SqlitefilterRegular \n");

	strcat(filterQ," IS_IP_PRG_AST=0 AND "
					" (IS_MAN_REC=0 AND (IS_RB=0 OR SV_FRM_RB=1 OR LST_SV_PNT>0))  AND "
		 			" HSTRY_ST IN (4,0,1)");

	return(XTRUE);

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRegular (XCATHANDLE cat_handle,    /* NEW DB */
                                     XPROGHANDLE prog_handle)
/*!<
  \Description: Filter out non-regular programs (live programs,
				review buffer,etc.).
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterRegular)

    X_EXT_FLAGS ext_flags;
    XBOOL is_in = XTRUE;
    XBOOL is_sfrb = XTRUE;
    XSTATUS stat = X_OK;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
	if ((stat == X_OK) && (is_in == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE))
			is_in = XFALSE;
	}

    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags);

    if (stat == X_OK) {
		if (EXT_FLAGS_IS_MANUAL_REC(ext_flags) == XTRUE) {
            is_in = XFALSE;
        }
        /*!!! need to do review buffer*/
        else if (EXT_FLAGS_IS_REVIEW_BUFFER(ext_flags) == XTRUE) {
            stat = RB_IsSaveItem(cat_handle, prog_handle, &is_sfrb);
            if ((stat == X_OK) && (is_sfrb == XFALSE)) {
                is_in = XFALSE;
            }
        }
    }
	/* we don't check history-only events */
	if ((stat == X_OK) && (is_in == XTRUE))
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			is_in = XFALSE;
		}
	}

	if(stat != X_OK)
		is_in = XFALSE;

    return is_in;
}

XBOOL APPFUNC_SqlitefilterViewed(XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterViewed )


//	myprintf("in fucntion APPFUNC_SqlitefilterViewed\n");

	strcat(filterQ,"IS_IP_PRG_AST=0 AND CFN_MKD_DLTD=0 AND IS_DELETED=0 AND "
					" SHOW_ITEM=1 AND PLN_FLGS&16 !=0 AND IS_VWD=1 AND HSTRY_ST IN (4,0,1) ");
	return XTRUE;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterViewed(XCATHANDLE cat_handle,
                                   XPROGHANDLE prog_handle)
/*!<
  \Description: Filter in only the programs marked as "viewed"
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterViewed)

    XBOOL	is_in = XTRUE , is_marked_deleted;
    XSTATUS	stat = X_OK;
    XCHAR	event_ext_status = 0;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
    XULONG planer_flags = 0;
	XBOOL isIpvod = XFALSE;
	XBOOL isCollapseMember = XFALSE;

	/* filter out IPVOD assets */
	if (stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE)){
//			myprintf("SABITHA isIpvod is false %d\n",prog_handle);
			return XFALSE;
			}
	}

	stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
		E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,&is_marked_deleted);/*is program marked as deleted*/
	if(is_marked_deleted == XTRUE)
		return XFALSE;

    /* don't check deleted programs */
    stat = CATALOG_IsDeletedItem (cat_handle, prog_handle, & is_in);
    if ((stat != X_OK) || (is_in == XTRUE))
        return XFALSE;

    /* don't check hidden programs */
    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, & is_in);
    if ((stat != X_OK) || (is_in == XTRUE))
        return XFALSE;

	/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);

	if ((stat != X_OK) || ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;

    stat = XCATALOG_GetPropNumber (cat_handle,
		prog_handle, E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, (XULONG *) & event_ext_status);
    if (stat != X_OK){
//		myprintf("read error in E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY\n");
        return XFALSE;
    }
//	myprintf(" E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY is %d\n",event_ext_status);

	if (EXT_STAT_IS_VIEWED(event_ext_status) == XTRUE)
#ifndef XTVSER_CONFIG_PROJECT_MOR
		|| (EXT_STAT_IS_CA_VIEWED(event_ext_status) == XTRUE)
#endif /* XTVSER_CONFIG_PROJECT_MOR */
	{
		is_in = XTRUE;
	}
	else {
//			myprintf("SABITHA viewed is false %d\n",prog_handle);
		is_in = XFALSE;
	}

	/* we don't check history-only events */
	if (stat == X_OK && is_in == XTRUE)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
//			myprintf("SABITHA history is false %d\n",prog_handle);
			is_in = XFALSE;
		}
	}
	if (is_in == XTRUE)
	{
		isCollapseMember=CTLG_PLUGIN_CLPS_IsCollapseMember(cat_handle, prog_handle);
		if (isCollapseMember == XTRUE){
		is_in = XFALSE;
//		myprintf("SABITHA collapse is false %d\n",prog_handle);

			}
	}

    return is_in;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterReviewBufferOnly(XCATHANDLE cat_handle,char* qStr)
{
	if( NULL == qStr )
	{
		return XFALSE;
	}

	APPFUNC_SqlitefilterReviewBufferAndFG(cat_handle,(char *)qStr);

	strcat(qStr, " AND (IS_RB=1)");

	return XTRUE;
}
/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterReviewBufferOnly(_in_ XCATHANDLE  cat_handle,
											 _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Filter only programs marked as review buffer
  \Parameters:
      \- msg :
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterReviewBufferOnly)

    XBOOL				isInFilter=XTRUE;					/*is conflict exist-return value*/
	XSTATUS				stat=X_OK;						/*function status*/

	if (stat==X_OK){
		isInFilter = APPFUNC_filterReviewBufferAndFG(cat_handle,prog_handle);
	}

    if ((stat==X_OK)&& (CATALOG_IsReviewBuffer(cat_handle,prog_handle)==XFALSE)&&(isInFilter==XTRUE)){
			isInFilter=XFALSE;
	}

	return isInFilter;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterReviewBufferBodyOnly(XCATHANDLE  cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterReviewBufferBodyOnly )

	XUCHAR subQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";

	XUCHAR filterQuery[MAX_FILTER_SORT_QUERY_LEN];

	memset(subQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);
	memset(filterQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);


	strcat((char*)filterQuery,"IS_RB=1 AND REC_ST!=2 AND (REC_ST==4 OR  "
			      		" (case when EIT_EN_OST !=X'7FFFFFFF' then RBCheck(?1,EIT_EN_OST,FILE_NAME)=1 "
			      		" else RBCheck(?1,SCD_EN_OST,FILE_NAME)=1 end))");


	strcat ((char*)filterQuery," AND (");

	APPFUNC_SqlitefilterReviewBufferAndFG (cat_handle,(char *)subQuery);
	strcat((char*)filterQuery,(char*)subQuery);
	strcat ((char*)filterQuery," )");

	strcat(filterQ,(char*)filterQuery);
//	myprintf("query created in APPFUNC_SqlitefilterReviewBufferBodyOnly is %s",filterQuery);
	return XTRUE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterReviewBufferBodyOnly(_in_ XCATHANDLE  cat_handle,
											 _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Filter only programs marked as review buffer body only events
  \Parameters:
   cat_handle - IN parameter
   prog_handle - IN Parameter
   rbHandle - set in X37 xcatalog_setFilter interface
      \- msg :
  \Returns: inFilter
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterReviewBufferBodyOnly)

	XSTATUS				stat=X_OK;						/*function status*/
	XUCHAR 				record_state = E_RECORD_STATE_UNDEF;
	XDURATION			end_offset = XDURATION_NULL , end_eit_offset = XDURATION_MAX , end_skevt_offset = XDURATION_MAX;
	XDURATION			real_cut_position = XDURATION_NULL;
	RB_HANDLE			rbHandle = RB_HANDLE_ILLEGAL;
    	XBOOL				inFilter=XTRUE;					/*is conflict exist-return value*/
	XUCHAR				playingRbFileName[XFILE_NAME_MAX_LEN];
	XUCHAR 				file_url[XFILE_NAME_MAX_LEN]; /*8*/
	XBOOL				IsFirstRB = XFALSE;
	XBOOL				RbIsInSplit=XFALSE;


	if (stat==X_OK)
	{
		inFilter = APPFUNC_filterReviewBufferAndFG(cat_handle,prog_handle);
	}

    if ((stat==X_OK)&& (CATALOG_IsReviewBuffer(cat_handle,prog_handle)==XFALSE)&&(inFilter==XTRUE))
     {
			inFilter=XFALSE;
	}
	/* For displaying the RB events only in Body not in GT */

	if ((stat == X_OK) &&(inFilter == XTRUE))
	{
		stat = XCATALOG_GetPropNumber ( cat_handle, prog_handle,
			E_XCATALOG_PROP_RECORD_STATE, (XULONG *) & record_state );

		XDEBUG_LOW_REPORT_2(0u,"The program hdl  %d in the filter and record state %d", prog_handle, record_state);

		if ( record_state == E_RECORD_STATE_SGT)
		{
			XDEBUG_LOW_REPORT_0(0u,"Events in SGT \n");
			/* Event should not be in the filter because of GT*/
			inFilter = XFALSE;
		}
		else if (record_state != E_RECORD_STATE_BODY)
		{
		/* In case of EGT case check whether the event body is chopped off by checking the EIT END OFFSET
		    if the event body is chopped off then no need to include the event in the filter
        	    */
        	    /* Get the offset properties for the event */
			XDEBUG_LOW_REPORT_0(0u,"Inside record state EGT\n");

			stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_END_OFFSET, ( XULONG *)&end_eit_offset);

			if (end_eit_offset != XDURATION_MAX)
				end_offset= end_eit_offset;
			else
			{
				stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_END_OFFSET, (XULONG * )&end_skevt_offset);
				end_offset= end_skevt_offset;
			}
			/* To get the last cut position we need the RB handle so the following patch is added*/
		        stat = XCATALOG_GetFilterData (cat_handle, (XULONG *) &rbHandle);
//			myprintf("RB cut positon read in XINFO %d\n",rbHandle);
			if (stat == X_OK && rbHandle!=RB_HANDLE_ILLEGAL
			&& (rbHandle >= RB_MIN_HANDLE)
			&& rbHandle<RB_MAX_HANDLE)
			{
				/* Get playing file name */
				stat = RbGetPlayFileName ( rbHandle, (XUCHAR *)playingRbFileName );

				if(stat==X_OK)
				{
					stat = XCATALOG_GetPropString (
										cat_handle,
										prog_handle,
										E_XCATALOG_PROP_FILE_NAME,
										file_url);
				}

				if(stat==X_OK)
				{
					stat = RbGetIsInSplit(rbHandle, &RbIsInSplit);
				}

				if(stat==X_OK)
				{
					IsFirstRB = ((RbIsInSplit==XTRUE) && strcmp((const char *)playingRbFileName, (const char *)file_url)==0);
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


				XDEBUG_LOW_REPORT_3(0u,"The program hdl  %d in the filter and lcp %ld and endskevttime %ld", prog_handle, real_cut_position, end_offset);

				if ( real_cut_position > end_offset)
				{
					XDEBUG_LOW_REPORT_0(0u,"Events Body cut off \n");

				/* Then it means the event body is cut off then no need to include in the filter otherwise include it*/
					inFilter=XFALSE;
				}
			}
		}

		XDEBUG_LOW_REPORT_2(0u,"The program hdl  %d in the filter and isinfilter %d", prog_handle, inFilter);

	}
		return inFilter;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterReviewBufferLivepausefileOnly(XCATHANDLE  cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterReviewBufferLivepausefileOnly )

	XUCHAR subQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";
	XUCHAR filterQuery[MAX_FILTER_SORT_QUERY_LEN] ="\0";

	memset(subQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);
		memset(filterQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);


	strcat((char *)filterQuery,"IS_RB=1 AND TMP_PLD_RB=1 AND "
			      	   " (case when EIT_EN_OST !=X'7FFFFFFF' then  ValidatRBCutPos(?1,EIT_EN_OST)=1 else "
				 	   " ValidatRBCutPos(?1,SCD_EN_OST)=1 end )");


	strcat ((char*)filterQuery," AND ( ");

	APPFUNC_SqlitefilterReviewBufferAndFG (cat_handle,(char *)subQuery);
	strcat((char*)filterQuery,(char*)subQuery);
	strcat ((char*)filterQuery," )");


	strcat(filterQ,(char*)filterQuery);
//	myprintf("query created in APPFUNC_SqlitefilterReviewBufferLivepausefileOnly is %s",filterQuery);
	return XTRUE;

}



PRVFUNC XBOOL APPFUNC_filterReviewBufferLivepausefileOnly(_in_ XCATHANDLE  cat_handle,
											 _in_ XPROGHANDLE prog_handle)
/*----------------------------------------------------------------------------*/

/*!<
  \Description: Filter only programs marked as review buffer body only events , in case of split only the file 1 events
  \Parameters:
   cat_handle - IN parameter
   prog_handle - IN Parameter
   rbHandle - set in X37 xcatalog_setFilter interface
      \- msg :
  \Returns: inFilter
\*----------------------------------------------------------------------------*/

{

		XDEBUG_DEFINE_FUNC(APPFUNC_filterReviewBufferLivepausefileOnly)

	XSTATUS				stat=X_OK;						/*function status*/
	RB_HANDLE			RbHandle=RB_HANDLE_ILLEGAL;
	XBOOL				isTempPlayedRb=XFALSE;
    	XBOOL				isFilter=XTRUE;
	XDURATION			end_offset = XDURATION_NULL, end_eit_offset = XDURATION_MAX, end_skevt_offset= XDURATION_MAX;
	XDURATION			real_cut_position = XDURATION_NULL;


	if (stat==X_OK)
	{
		isFilter = APPFUNC_filterReviewBufferAndFG(cat_handle,prog_handle);
	}
    	if ((stat==X_OK)&& (CATALOG_IsReviewBuffer(cat_handle,prog_handle)==XFALSE)&&(isFilter==XTRUE))
     	{
		isFilter=XFALSE;
	}
	if((stat==X_OK)&&(isFilter))
	{

		stat=CATALOG_IsTempPlayedRbItem (cat_handle,prog_handle,&isTempPlayedRb);

		if( stat ==X_OK )
		{
			if(isTempPlayedRb)
			{
				/* Then only the body events should be include in the filter*/
				/* Check whether the event is there in the first RB file, then only it should be included in the filter*/
				XDEBUG_LOW_REPORT_0(0u,"Temp played is TRUE \n");

				stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_END_OFFSET, (XULONG * )&end_eit_offset);

				if (end_eit_offset != XDURATION_MAX)
					end_offset= end_eit_offset;
				else
				{
					stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_END_OFFSET, (XULONG * )&end_skevt_offset);
					end_offset= end_skevt_offset;
				}
				/* To get the last cut position we need the RB handle so the following patch is added*/
		       	 stat = XCATALOG_GetFilterData (cat_handle, (XULONG *) &RbHandle);
				if (stat == X_OK && RbHandle!=RB_HANDLE_ILLEGAL
				&& (RbHandle >= RB_MIN_HANDLE)
				&& RbHandle<RB_MAX_HANDLE)
				{
				stat = RbGetLastCutPosition(RbHandle, &real_cut_position);
				if ((stat==X_OK) && ( real_cut_position > end_offset))
				{
				/* Then it means the event body is cut off then no need to include in the filter otherwise include it*/
					isFilter=XFALSE;
				}

					}
			}
			else
			{
				/* No  split , no need to include in the filter*/
				isFilter = XFALSE;
			}

		}
	}
	XDEBUG_LOW_REPORT_2(0u,"The program hdl  %d in the filter and isinfilter %d", prog_handle, isFilter);

	return isFilter;

}
PRVFUNC XBOOL APPFUNC_SqlitefilterReviewBufferAndFG(XCATHANDLE cat_handle,char* qStr)
{

#if 0
	XUCHAR filterQuery[] ="\
	 IS_IP_PRG_AST = 0 AND \
	 IS_DELETED= 0 AND\
	 IS_DSAPRD = 0  AND \
	 SRGY_REC	!=	0 AND \
	 HSTRY_ST IN  (4,0,1) AND \
	( FG_DEST_ID != X'FFFFFFFF' OR  IS_RB = 1 ) AND \
  	 ValidateRB_FG(?1, FG_DEST_ID, IS_RB, RB_ID )=1";

#endif

	strcat(qStr,"IS_IP_PRG_AST=0 AND IS_DELETED=0 AND IS_DLTD=0 AND SRGY_REC !=0 AND HSTRY_ST IN (4,0,1) AND "
				" ( FG_DEST_ID != X'FFFFFFFF' OR  IS_RB = 1 ) AND "
				" ValidateRB_FG(?1, FG_DEST_ID, IS_RB, RB_ID )=1");
	return X_OK;
}


/*----------------------------------------------------------------------------*/
PUBFUNC XBOOL APPFUNC_filterReviewBufferAndFG(_in_ XCATHANDLE  cat_handle,
											  _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Filter in programs marked as review buffer and had foreground startegy
  \Parameters:
      \- msg :
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterReviewBufferAndFG)

    XBOOL				is_disappeared=XTRUE;
    XBOOL				is_deleted=XFALSE;               /*is program going to be deleted or not*/
	XBOOL				is_to_del=XFALSE;				/*is program to be deleted (recording,playing)*/
	XBOOL				isInFilter=XTRUE;					/*is conflict exist-return value*/
	XSTATUS				stat=X_OK;						/*function status*/
	XBOOL is_strategy_record = XFALSE; /* is booking strategy is record*/
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	RB_HANDLE			rbHandle=RB_HANDLE_ILLEGAL;
	XPVR_RB_HANDLE		filterPvrRbHandle=XPVR_RB_HANDLE_ILLEGAL;
	XPVR_RB_HANDLE		pvrRbHandle=XPVR_RB_HANDLE_ILLEGAL;
	XPVR_DEST_ID		progDestID = XPVR_DEST_ID_ILLEGAL;
	XPVR_DEST_ID		RbDestID = XPVR_DEST_ID_ILLEGAL;
	XLOCATOR			RBdestLocator;
	XUCHAR				chRB_ID = RB_ID_ILLEGAL;
	XBOOL				isIpvod = XFALSE;
	XSTATUS 			cat_lock_stat = X_ERROR;
	XUCHAR                          updates = UPDATE_DEFAULT;
	X_EXT_FLAGS                     ext_flags = 0;

	stat = PSC_GetFatalError();
	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	if (stat == X_OK)
	     stat = cat_lock_stat = XCATALOG_Lock (cat_handle);

	/* filter out IPVOD assets */
	if ((stat == X_OK) && (isInFilter == XTRUE)){
		stat = XINFO_Read_Prop_Bool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE))
			isInFilter = XFALSE;
	}

    /*deleted programs are not in filter*/
    if (stat==X_OK && isInFilter == XTRUE)
   	{
		stat=XINFO_Is_Delete (cat_handle,prog_handle,&is_deleted);
		if ((stat==X_OK)&& (is_deleted==XTRUE))
		{
			isInFilter=XFALSE;
	}
   	}

    /* Read the E_XCATALOG_PROP_UPDATES_TEMPORARY bit field (both
     * is_disappeared and is_to_del fields */
    if (stat == X_OK && isInFilter == XTRUE)
   	{
		 stat = XINFO_Read_Prop_Num (cat_handle, prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, (XULONG *) & updates);

    /*disappeared programs are not in filter*/
    if (stat==X_OK)
        is_disappeared = (XBOOL)UPDATE_IS_DISAPP(updates);

    if ((stat==X_OK)&& (is_disappeared==XTRUE)){
			isInFilter=XFALSE;
	}
	/*to be deleted programs are not in filter*/
		if ((stat==X_OK)&&(isInFilter==XTRUE)){
            is_to_del = (XBOOL)UPDATE_IS_DEL(updates);
			if ((stat==X_OK)&& (is_to_del==XTRUE)){
				isInFilter=XFALSE;
		}
	}
    }

	if (stat==X_OK && isInFilter == XTRUE){
        stat = XINFO_Read_Prop_Bool (cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &is_strategy_record);

		if ((stat==X_OK)&& (is_strategy_record==XFALSE)){
				isInFilter=XFALSE;
		}
	}

	/* we don't check history-only events */
	if (stat == X_OK && isInFilter == XTRUE)
	{
		stat = XINFO_Read_Prop_Num (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			isInFilter = XFALSE;
		}
	}

	if (stat==X_OK && isInFilter==XTRUE){
	     stat = XINFO_Read_Prop_Num (cat_handle, prog_handle,
					 E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags);

 	        if (stat == X_OK)
 	        stat = XINFO_Read_Prop_Num(cat_handle,prog_handle,E_XCATALOG_PROP_FG_DEST_ID, &progDestID);

		if (stat == X_OK)
		{
                    if( !(progDestID != XPVR_DEST_ID_ILLEGAL ||  (EXT_FLAGS_IS_REVIEW_BUFFER(ext_flags)) == XTRUE))
                    {
			isInFilter=XFALSE;
	}
		}

	}

    if (stat == X_OK && isInFilter == XTRUE) {
	 stat = XINFO_Get_Id (cat_handle, (XULONG*)&rbHandle);
		/* TODO DANT Patch for Filter FG */
		/*if (stat == X_OK && rbHandle!=RB_HANDLE_ILLEGAL){*/
		if (stat == X_OK && rbHandle!=RB_HANDLE_ILLEGAL
			&& ( (rbHandle == RB_MIN_HANDLE) || (rbHandle > RB_MIN_HANDLE) )
			&& rbHandle<RB_MAX_HANDLE){
			if (stat == X_OK) {
                                /* Have progDestID already */
				if (stat == X_OK && progDestID!=XPVR_DEST_ID_ILLEGAL){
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

			/* ext_flags is already available for 'prog_handle' */
			if (stat == X_OK && isInFilter == XTRUE && (EXT_FLAGS_IS_REVIEW_BUFFER(ext_flags))) {
				stat = RB_GetPvrRbHandle(rbHandle, &filterPvrRbHandle);
				if (stat == X_OK){
					stat = XINFO_Read_Prop_Num(cat_handle, prog_handle, E_XCATALOG_PROP_RB_ID, (XULONG*) &chRB_ID);
					pvrRbHandle = chRB_ID;
				}
				if (stat == X_OK && filterPvrRbHandle!=pvrRbHandle && filterPvrRbHandle!=XPVR_RB_HANDLE_ILLEGAL)
					isInFilter = XFALSE;
			}
		}
    }

    if (cat_lock_stat == X_OK)
	 XCATALOG_Unlock(cat_handle);

	return isInFilter;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterSaveFromReviewBuffer(XCATHANDLE cat_handle,char* filterQ)
{



	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterSaveFromReviewBuffer )

//	myprintf("in fucntion APPFUNC_SqlitefilterSaveFromReviewBuffer\n");

	strcat(filterQ,"IS_IP_PRG_AST=0 AND IS_DLTD=0 AND IS_DSAPRD=0 AND IS_DELETED=0 AND "
					" SRGY_REC=1 AND IS_RB=1 AND (SV_FRM_RB=1 OR LST_SV_PNT > 0) AND "
					" HSTRY_ST IN (4,0,1)");
	return XTRUE;



}
/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterSaveFromReviewBuffer(_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Filter only programs marked as review buffer
  \Parameters:
      \- msg :
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterSaveFromReviewBuffer)

    XBOOL				is_disappeared=XTRUE;
    XBOOL				is_deleted=XFALSE;               /*is program going to be deleted or not*/
	XBOOL				is_to_del=XFALSE;				/*is program to be deleted (recording,playing)*/
	XBOOL				isInFilter=XTRUE;					/*is conflict exist-return value*/
	XSTATUS				stat=X_OK;						/*function status*/
	XBOOL				is_strategy_record = XFALSE; /* is booking strategy is record*/
    XBOOL				saveFromRB=XFALSE;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL				isIpvod = XFALSE;

	/* filter out IPVOD assets */
	if ((stat == X_OK) && (isInFilter == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE))
			isInFilter = XFALSE;
	}

    /*deleted programs are not in filter*/
    if (stat==X_OK)
        stat=CATALOG_IsDeletedItem (cat_handle,prog_handle,&is_deleted);
	if ((stat==X_OK)&& (is_deleted==XTRUE)&& (isInFilter==XTRUE)){
			isInFilter=XFALSE;
	}
    /*disappeared programs are not in filter*/
    if (stat==X_OK)
        stat=CATALOG_IsDisappearedItem (cat_handle,prog_handle,&is_disappeared);
    if ((stat==X_OK)&& (is_disappeared==XTRUE)){
			isInFilter=XFALSE;
	}
	/*to be deleted programs are not in filter*/
	if (stat==X_OK){
            stat=CATALOG_IsToBeDeletedItem (cat_handle,prog_handle,&is_to_del);
			if ((stat==X_OK)&& (is_to_del==XTRUE)&&(isInFilter==XTRUE)){
				isInFilter=XFALSE;
		}
	}
	if (stat==X_OK){
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &is_strategy_record);

		if ((stat==X_OK)&& (is_strategy_record==XFALSE)&&(isInFilter==XTRUE)){
				isInFilter=XFALSE;
		}
	}

    if ((stat==X_OK)&& (CATALOG_IsReviewBuffer(cat_handle,prog_handle)==XFALSE)&&(isInFilter==XTRUE)){
			isInFilter=XFALSE;
	}

	if ((stat == X_OK)&&(isInFilter == XTRUE))
	{
		stat = CATALOG_IsSavedOrSaveingItemFromRB(cat_handle, prog_handle, &saveFromRB);
		if(stat == X_OK)
		{
			isInFilter=saveFromRB;
		}
	}
	/* we don't check history-only events */
	if (stat == X_OK && isInFilter == XTRUE)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			isInFilter = XFALSE;
		}
	}
	return isInFilter;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_SqlitefilterEPGAll (XCATHANDLE cat_handle,char* filterQ)
{


	return XTRUE;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterEPGAll (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in all programs that are relevant to EPG
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	return XTRUE;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterXPVR (XCATHANDLE cat_handle,char* filterQ)
{
	return XTRUE;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterXPVR (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in all programs that are relevant to XPVR module
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	return XTRUE;
}

PRVFUNC XSTATUS APPFUNC_SqlitefilterDownloaded(XCATHANDLE cat_handle,char *filterQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterDownloaded)

	strcat(filterQ,"IS_DLTD=0 AND DNL_BK_ST !=0 AND ( DNL_BK_ST=5 OR  CNT_PRTL_ST IN (3,2,4))");
//	myprintf("The filter query created in APPFUNC_SqlitefilterDownloaded \n");
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterDownloaded (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in Download events that are ready to play
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterDownloaded)

	XSTATUS	stat;				/* function status */
	XBOOL	is_in_filter = XTRUE;		/* is event should be filtered in */
	XULONG	download_stat = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	XULONG	cont_stat = E_XCONTENT_STATUS_ILLEGAL;
	XBOOL   marked_deleted;

	/* filter out deleted items */
    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, &marked_deleted);
	XERR_GO(stat == XSTATUS_OK);
	is_in_filter = (marked_deleted == XTRUE) ? XFALSE : XTRUE;

	if (is_in_filter == XTRUE)
	{	/* filter out events that are not 'Download' events */
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &download_stat);
		XERR_GO(stat == XSTATUS_OK);
		is_in_filter = (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL) ? XFALSE : XTRUE;
	}

	/* Ignore content stat if event has fully downloaded */
	if ( (is_in_filter == XTRUE) && (download_stat != E_XDOWNLOAD_BOOKING_STATUS_ENDED) )
	{	/* filter in only events that have some content */
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, &cont_stat);
		XERR_GO(stat == XSTATUS_OK);
		is_in_filter = ( (cont_stat == E_XCONTENT_STATUS_ALL)		||
						 (cont_stat == E_XCONTENT_STATUS_PARTIAL)	||
						 (cont_stat == E_XCONTENT_STATUS_CORRUPTED)) ? XTRUE : XFALSE;
	}

	XDEBUG_EXIT_POINT;
	is_in_filter = (stat == XSTATUS_OK) ? is_in_filter : XFALSE;
	return (is_in_filter);
}

PRVFUNC XBOOL APPFUNC_SqlitefilterFullyDwnloadedAndFailed(XCATHANDLE cat_handle, char* queryString)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterFullyDwnloadedAndFailed)

	strcat(queryString,"IS_DLTD=0 AND DNL_BK_ST= 5");

	return XTRUE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterFullyDwnloadedAndFailed (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in Fully downloaded and faild events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterFullyDwnloadedAndFailed)

	XSTATUS	stat;				/* function status */
	XBOOL	is_in_filter = XTRUE;		/* is event should be filtered in */
	XULONG	download_stat = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	XBOOL   marked_deleted;

	/* filter out deleted items */
    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, &marked_deleted);
	XERR_GO(stat == XSTATUS_OK);
	is_in_filter = (marked_deleted == XTRUE) ? XFALSE : XTRUE;

	if (is_in_filter == XTRUE)
	{	/* filter out events that are not 'Download' events */
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &download_stat);
		XERR_GO(stat == XSTATUS_OK);
		is_in_filter = (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL) ? XFALSE : XTRUE;
	}

	/* Return true if booking status is ended - it will be either fully downloaded or failed*/
	if ( (is_in_filter == XTRUE) && (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ENDED) )
	{
		return XTRUE;
	}
	/* for all other cases, return false */
	XDEBUG_EXIT_POINT;
	return XFALSE;
}
PRVFUNC XBOOL APPFUNC_SqlitefilterFullyDownloadedNotViewed(XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterFullyDownloadedNotViewed)

	XUCHAR subQuery[1024];

	memset(subQuery,'\0',1024);

	APPFUNC_SqlitefilterDownloaded(cat_handle,(char *)subQuery);
	strcat(filterQ,(char*)subQuery);

	strcat(filterQ," AND (IS_VWD=0 AND CNT_PRTL_ST=3)");

//	myprintf("The filter query created in APPFUNC_SqlitefilterDownloaded \n");
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterFullyDownloadedNotViewed(XCATHANDLE cat_handle,
													 XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in Download events that are ready to play,
				and were not viewed yet.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterFullyDownloadedNotViewed)

    XSTATUS stat;
    XBOOL   isInFilter;
    XBOOL   isViewed;
	XULONG  contentPartialStatus;

    /* check of event is on filter Downloaded
     NOTE: the result already filteres out the deleted items */
    isInFilter = APPFUNC_filterDownloaded( cat_handle,
                                           prog_handle);
    if (isInFilter == XFALSE) {
        return XFALSE;
    } /* if */

    contentPartialStatus = E_XCONTENT_STATUS_ILLEGAL;
    stat = XCATALOG_GetPropNumber( cat_handle,
                                 prog_handle,
                                 E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,
                                 &contentPartialStatus);
    if (stat != X_OK) {
        return XFALSE;
    } /* if */
    if (contentPartialStatus != E_XCONTENT_STATUS_ALL) {
        return XFALSE;
    } /* if */

	/* filter out viewed events */
    isViewed = XFALSE;
    stat = XCATALOG_GetPropBool( cat_handle,
                                 prog_handle,
                                 E_XCATALOG_PROP_VIEWED,
                                 &isViewed);
    if (stat != X_OK) {
        return XFALSE;
    } /* if */
    if (isViewed == XTRUE) {
        return XFALSE;
    } /* if */

    return XTRUE;

} /* APPFUNC_filterFullyDownloadedNotViewed */

PRVFUNC XBOOL APPFUNC_SqlitefilterDownloadBooked(XCATHANDLE cat_handle,char* filterQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterDownloadBooked)

	strcat(filterQ,"IS_DLTD=0 AND DNL_BK_ST=1");
//	myprintf("The filter query created in APPFUNC_SqlitefilterDownloadBooked \n");
	return XTRUE;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterDownloadBooked( XCATHANDLE cat_handle,
                                            XPROGHANDLE prog_handle)
/*!<
  \Description: This is the complete filter to XFILTER_DOWNLOADED
                Filter in events with E_XDOWNLOAD_BOOKING_STATUS_TO_DOWNLOAD.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterDownloadBooked)

    XSTATUS stat;
    XBOOL   markedDeleted;
    XULONG   downloadStat;

    /* filter out deleted items */
    markedDeleted = XFALSE;
    stat = XCATALOG_GetPropBool( cat_handle,
                                 prog_handle,
                                 E_XCATALOG_PROP_IS_DELETED,
                                 &markedDeleted);
    if (stat != X_OK) {
        return XFALSE;
    } /* if */
    if (markedDeleted == XTRUE) {
        return XFALSE;
    } /* if */

    /* filter out events that are not 'Download' events */
    downloadStat = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
    stat = XCATALOG_GetPropNumber( cat_handle,
                                   prog_handle,
                                   E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
                                   &downloadStat);
    if (stat != X_OK) {
        return XFALSE;
    } /* if */
    if (downloadStat != E_XDOWNLOAD_BOOKING_STATUS_TO_DOWNLOAD) {
        return XFALSE;
    } /* if */

    return XTRUE;

} /* APPFUNC_filterDownloadBooked */


PRVFUNC XBOOL APPFUNC_SqlitefilterBroadcast(XCATHANDLE cat_handle,char* filterQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterBroadcast)

	strcat(filterQ,"IS_IP_PRG_AST=0");

//	myprintf("The filter query created in APPFUNC_SqlitefilterBroadcast \n");
	return XTRUE;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterBroadcast(XCATHANDLE cat_handle,
                                      XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in all broadcasted programs.
				Filter out ipvod items.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterBroadcast)

	XSTATUS stat = X_OK;
	XBOOL is_in = XTRUE;
	XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
	if((stat == X_OK) && (is_in == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE)){
				is_in = XFALSE;
		}
	}

	return is_in;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterIpVod(XCATHANDLE cat_handle,char* filterQ)
{


	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterIpVod)

	strcat(filterQ,"IS_IP_PRG_AST=1");

//	myprintf("The filter query created in APPFUNC_SqlitefilterIpVod \n");
	return XTRUE;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterIpVod(XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in only ipvod items.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterIpVod)

	XSTATUS stat = X_OK;
	XBOOL is_in = XTRUE;
	XBOOL isIpvod = XFALSE;

	/* filter out non IPVOD assets */
	if((stat == X_OK) && (is_in == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod != XTRUE)){
				is_in = XFALSE;
		}
	}

	return is_in;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterStrategyCimp (XCATHANDLE cat_handle,char* filterQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterStrategyCimp)

	strcat(filterQ,"SRGY_CIMP=1");

//	myprintf(" query created in APPFUNC_SqlitefilterStrategyCimp \n");
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterStrategyCimp (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in events with strategy CIMP
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterStrategyCimp)

	XSTATUS stat = X_OK;
	XBOOL is_in = XTRUE;
	XBOOL isCIMP = XFALSE;

	/* filter out non CIMP events */
	if((stat == X_OK) && (is_in == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_CIMP,&isCIMP);
		if((stat == X_OK) && (isCIMP != XTRUE)){
				is_in = XFALSE;
		}
	}

	return is_in;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterPsched (XCATHANDLE cat_handle,char* filterQ)
{


	return XTRUE;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterPsched (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filter in all programs that are relevant to PSCHED module
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	return XTRUE;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterGroupMembers(XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterGroupMembers)

	strcat(filterQ,"?1 != 0 AND GRP_PRG_ID = ?1");

//	myprintf("The filter query created in APPFUNC_SqlitefilterGroupMembers is \n");
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterGroupMembers(XCATHANDLE cat_handle,
                                         XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in only members of a specific group.
				The specific group id is given by filter data.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterGroupMembers)

	XSTATUS stat = X_OK;
	XBOOL is_in = XTRUE;
	XULONG group_id_filter_data = XPROGRAM_ID_ILLEGAL;
	XULONG group_program_id;

	if(stat == X_OK)
	{
		stat = XCATALOG_GetFilterData(cat_handle, (XULONG *) &group_id_filter_data);
	}

	/* if no group_id was set as filter data, no event is filtered in */
	if((stat == X_OK) && (group_id_filter_data == XPROGRAM_ID_ILLEGAL)){
		is_in = XFALSE;
	}

	if((stat == X_OK) && (is_in == XTRUE))
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_GROUP_PROGRAM_ID,&group_program_id);
	}

	if((stat == X_OK) && (is_in == XTRUE))
	{
		if(group_program_id != group_id_filter_data)
			is_in = XFALSE;
	}

	if(stat != X_OK){ /* if any error occurred, don't include event in the filter*/
		is_in = XFALSE;
	}

	return is_in;
}
PRVFUNC XBOOL APPFUNC_SqlitefilterEPGPdl(XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterEPGPdl)

	strcat(filterQ,"IS_IP_PRG_AST=1 AND IS_DELETED=0 AND IS_TEMP=0");

//	myprintf("The filter query created in APPFUNC_SqlitefilterEPGPdl is \n");

	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterEPGPdl(XCATHANDLE cat_handle,
								   XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in all IP Programs.
				excluding temporary & deleted items.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterEPGPdl)

    XSTATUS stat = X_OK;
	XBOOL is_in = XTRUE;
	XBOOL isIpvod = XFALSE;
    XBOOL is_deleted = XFALSE;
    XBOOL is_temp = XFALSE;

	/* filter out non IPVOD assets */
	if((stat == X_OK) && (is_in == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod != XTRUE)){
				is_in = XFALSE;
		}
	}

    /* filter out deleted items */
    if((stat == X_OK) && (is_in == XTRUE)){
          stat = CATALOG_IsDeletedItem (cat_handle, prog_handle, &is_deleted);
          if ((stat == X_OK) && (is_deleted == XTRUE)) {
                is_in = XFALSE;
        }
    }

     /* filter out temporary items */
    if ((stat == X_OK) && (is_in == XTRUE)){
        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_temp);
        if ((stat == X_OK) && (is_temp == XTRUE)) {
            is_in = XFALSE;
        }
    }

	return is_in;

}

PRVFUNC XBOOL APPFUNC_SqlitefilterAllByEventStatus(XCATHANDLE cat_handle,char* filterQ)
{


	strcat(filterQ,"IS_IP_PRG_AST=0 and CFN_MKD_DLTD=0 and SHOW_ITEM=1 and IS_DELETED=0 and "
					" HSTRY_ST IN (4,0,1) and "
					" (( (?1&x'0010'!=0) or (?1&x'20')!=0 ) and (?1&x'80000000')!=0 and "
					" INT_REC_ST in(3,4)) and ((1<<EV_STS)&?1)!=0 ");
}


/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterAllByEventStatus (XCATHANDLE cat_handle,
								   XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in programs based on the event status which
				was requested by the EPG. This filters out IPVOD, deleted, hidded and marked to be deleted.
				This takes a combination of events statuses as input
				through XCATALOG_SetFilterData() / XCATALOG_GetFilterData
				See the F_XEVENT_STATUS_FILTER_DATA bitmasks in x37_ctlg.h
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  	\- XTRUE if in the filter, XFALSE otherwise
\*---------------------------------------------------------------------------*/

{
	XEVENT_STATUS	event_status;
	XSTATUS stat = X_OK;
	XBOOL	is_hidden = XFALSE , is_marked_deleted; /*is program hidden*/
	XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE,
		     is_in =XTRUE;

	XULONG event_stat_combination ; /* this is set by EPG/EPGE */

	/* filter out IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if( (isIpvod == XTRUE) && ( is_in == XTRUE ) )
		is_in =  XFALSE;

	if ( ( stat == X_OK) && ( is_in == XTRUE ) ) {
	stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
		E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,&is_marked_deleted);/*is program marked as deleted*/
	if(is_marked_deleted == XTRUE)
			is_in =  XFALSE;
	}

	if ( ( stat == X_OK) && ( is_in == XTRUE ) ) {
	/*we don't check hidden programs*/
	stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
	if ((stat == X_OK) && (is_hidden == XTRUE)) {
			is_in =  XFALSE;
		}
	}

	/*we don't check deleted programs*/
	if ( (stat == X_OK) && ( is_in == XTRUE ) ) {
		stat = CATALOG_IsDeletedItem (cat_handle, prog_handle, &is_deleted);
	if ((stat == X_OK) && (is_deleted == XTRUE)) {
			is_in = XFALSE;
		}
	}

	/* we don't check history-only events */
	if ( (stat == X_OK) && ( is_in == XTRUE ) )
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
				E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
				history_state == E_XHISTORY_STATE_SAVING))
			{
				is_in =  XFALSE;
			}
	}

	if ( ( stat == X_OK)&& ( is_in == XTRUE ) ) {
	/* check event status */
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

		stat = XCATALOG_GetFilterData(cat_handle, (XULONG *)&event_stat_combination);

		/* CQ ULive00664124(Passive Stand-by):If the event is in E_INTERNAL_REC_START_REQ state
		 * it will not be in XSCHED_GetNextRecordingInfo () and recording filter also. So user EPGE
		 * will get this event, so will invoke the passive stand-by and set the timer for next event.
		 * So added new filter data to get those events.
		 */
		if ( ( is_in == XTRUE ) && ( ( event_stat_combination & F_XEVENT_STAT_FILTER_DATA_RECORDING) || \
		 ( event_stat_combination & F_XEVENT_STAT_FILTER_DATA_PARTIAL_RECORDING) ) &&
		 (event_stat_combination & F_XEVENT_STAT_FILTER_DATA_RECORDING_IN_START_REQ) )
		{
			if ( EVENT_InRecordingState(cat_handle , prog_handle ) == XTRUE)	{
				is_in = XTRUE;
			} else {
				is_in = XFALSE;
			}
		} else {
			is_in = XFALSE;
		}

	/* the logic here is that left-shifting 0x1 by event_status value,
	  * (1u << event_status) will generate
	  * one of the values  from F_XEVENT_STATUS_FILTER_DATA.
	  * Then we bit-wise AND it with the combination wanted by EPG/EPGE
	  * to see if it is in the filter.
	  */
	if((1u << event_status) & event_stat_combination)
	{
		/* the event status is one of the combinations wanted by EPGE. */
			is_in =  XTRUE;
		}
	}

	return is_in;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterXpushByEventStatus (XCATHANDLE cat_handle,char* queryString)
{


    strcat(queryString,"BKNG_TYP&4 !=0 AND ");

    APPFUNC_SqlitefilterAllByEventStatus(cat_handle,queryString);
    printf("In APPFUNC_SqlitefilterXpushByEventStatus query is  %s \n",queryString);
    return X_OK;

}








/*--------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterXpushByEventStatus (XCATHANDLE cat_handle,
									                             XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters XPUSH events based on the event status which
				was requested by the EPG. This takes a combination of events statuses as input
				through XCATALOG_SetFilterData() / XCATALOG_GetFilterData
				See the F_XEVENT_STATUS_FILTER_DATA bitmasks in x37_ctlg.h

  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
  	\- XTRUE if in the filter, XFALSE otherwise
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;
	XBOOL	is_flag = XFALSE;
	F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;

	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
				E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *)&booking_type);

	if ( (stat == X_OK) && (booking_type & F_XBOOKING_TYPE_PUSH) )
	{
		is_flag = APPFUNC_filterAllByEventStatus ( cat_handle, prog_handle );

		if ( is_flag == XTRUE )
		{
				return XTRUE;
		}
	}
	return XFALSE;
}


PRVFUNC XBOOL APPFUNC_GetGenericStringEventStatus(E_XCTLG_FILTERS filters,
												  char *qString)
{
	XCATALOG_PROP propNum = -1;
	XCHAR tblName[MAX_SQLITE_TBL_NAME_LEN] = "\0";
	XCHAR propName[MAX_SQLITE_PROP_NAME_LEN] = "\0";
	XCHAR queryString[255] = "\0";
	int value = 0;
	if( NULL == queryString )
	{
		return XFALSE;
	}

	memset(queryString,'\0',MAX_SQLITE_QUERY_LEN);
	memset(tblName,'\0',MAX_SQLITE_TBL_NAME_LEN);
	memset(propName,'\0',MAX_SQLITE_PROP_NAME_LEN);

	switch(filters)
	{
		case XPUSH_BY_EVENT_STATUS:
		{
			propNum = E_XCATALOG_PROP_BOOKING_TYPE;
			value = F_XBOOKING_TYPE_PUSH;
		}
		break;

		case SERIES_BY_EVENT_STATUS:
		{
			propNum = E_XCATALOG_PROP_BOOKING_TYPE;
			value = F_XBOOKING_TYPE_SERIES;
		}
		break;

		case EXPLICITLY_BOOKED_EVENT_STATUS:
		{
			propNum = E_XCATALOG_PROP_PLANNER_FLAGS;
			value = F_XPLANNER_FLAGS_PLANNER;
		}
		break;

		case MAN_REC_EVENT_STATUS:
		{
		}
		break;

		default:
		{
			return XFALSE;
		}
	}

	if( X_OK != CATALOG_GetSqlPropertyandTableName(propNum,propName,tblName))
	{
//		myprintf("\n****Error in getting prop and table name\n");
		return XFALSE;
	}

	sprintf((char *)queryString,"%s & %d > 1 AND ",propName,value);
	strcat(qString,(char*)queryString);
	memset(tblName,'\0',MAX_SQLITE_TBL_NAME_LEN);
	memset(propName,'\0',MAX_SQLITE_PROP_NAME_LEN);
	memset(queryString,'\0',255);

	if( X_OK != CATALOG_GetSqlPropertyandTableName(E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,propName,tblName))
	{
//		myprintf("\n****Error in getting prop and table name\n");
		return XFALSE;
	}
	sprintf((char *)queryString,"%s = 0 AND ",propName);
	memset(tblName,'\0',MAX_SQLITE_TBL_NAME_LEN);
	memset(propName,'\0',MAX_SQLITE_PROP_NAME_LEN);
	strcat(qString,(char*)queryString);
	memset(queryString,'\0',255);

	if( X_OK != CATALOG_GetSqlPropertyandTableName(E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,propName,tblName))
	{
//		myprintf("\n****Error in getting prop and table name\n");
		return XFALSE;
	}
	sprintf((char *)queryString,"%s = 0 AND ",propName);
	memset(tblName,'\0',MAX_SQLITE_TBL_NAME_LEN);
	memset(propName,'\0',MAX_SQLITE_PROP_NAME_LEN);
	strcat(qString,(char*)queryString);
	memset(queryString,'\0',255);

	if( X_OK != CATALOG_GetSqlPropertyandTableName(E_XCATALOG_PROP_SHOW_ITEM,propName,tblName))
	{
//		myprintf("\n****Error in getting prop and table name\n");
		return XFALSE;
	}
	sprintf((char *)queryString,"%s > 0 AND ",propName);
	memset(tblName,'\0',MAX_SQLITE_TBL_NAME_LEN);
	memset(propName,'\0',MAX_SQLITE_PROP_NAME_LEN);
	strcat(qString,(char*)queryString);
	memset(queryString,'\0',255);

#if 0
 SABITHA todo
	if( X_OK != CATALOG_GetSqlPropertyandTableName(E_XCATALOG_PROP_INFO_DELETED,propName,tblName))
	{
		myprintf("\n****Error in getting prop and table name\n");
		return XFALSE;
	}
	sprintf((char *)queryString,"%s.%s = 0 AND ",tblName,propName);
	memset(tblName,'\0',MAX_SQLITE_TBL_NAME_LEN);
	memset(propName,'\0',MAX_SQLITE_PROP_NAME_LEN);
	strcat(qString,queryString);
	memset(queryString,'\0',255);
#endif

	if( X_OK != CATALOG_GetSqlPropertyandTableName(E_XCATALOG_PROP_HISTORY_STATE,propName,tblName))
	{
//		myprintf("\n****Error in getting prop and table name\n");
		return XFALSE;
	}
	sprintf((char *)queryString,"%s IN (%d,%d) AND ",propName,E_XHISTORY_STATE_SAVED,E_XHISTORY_STATE_SAVING);
	memset(tblName,'\0',MAX_SQLITE_TBL_NAME_LEN);
	memset(propName,'\0',MAX_SQLITE_PROP_NAME_LEN);
	strcat(qString,(char*)queryString);
	memset(queryString,'\0',255);

	if( X_OK != CATALOG_GetSqlPropertyandTableName(E_XCATALOG_PROP_EVENT_STATUS,propName,tblName))
	{
//		myprintf("\n****Error in getting prop and table name\n");
		return XFALSE;
	}
	sprintf((char *)queryString,"%s IN (%d,%d,%d) AND ",propName,(int)F_XEVENT_STAT_FILTER_DATA_RECORDING,
		   (int)F_XEVENT_STAT_FILTER_DATA_RECORDING_IN_START_REQ,(int)F_XEVENT_STAT_FILTER_DATA_PARTIAL_RECORDING);
	memset(tblName,'\0',MAX_SQLITE_TBL_NAME_LEN);
	memset(propName,'\0',MAX_SQLITE_PROP_NAME_LEN);
	strcat(qString,(char*)queryString);
	memset(queryString,'\0',255);

	if( X_OK != CATALOG_GetSqlPropertyandTableName(E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,propName,tblName))
	{
//		myprintf("\n****Error in getting prop and table name\n");
		return XFALSE;
	}
	sprintf((char *)queryString,"%s = 1",propName);
	//myprintf("\nFinally the query string from APPFUNC_GetGenericStringEventStatus is %s\n",queryString);
	strcat(qString,(char*)queryString);
	return XTRUE;
}


PRVFUNC XBOOL APPFUNC_SqlitefilterSeriesByEventStatus (XCATHANDLE cat_handle,char* queryString)
{

    strcat(queryString,"BKNG_TYP&256 !=0 AND ");

    APPFUNC_SqlitefilterAllByEventStatus(cat_handle,queryString);
    printf("In APPFUNC_SqlitefilterSeriesByEventStatus query is  %s \n",queryString);
	return XTRUE;
}

/*--------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterSeriesByEventStatus (XCATHANDLE cat_handle,
									                             XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters series events based on the event status which
				was requested by the EPG. This takes a combination of events statuses as input
				through XCATALOG_SetFilterData() / XCATALOG_GetFilterData
				See the F_XEVENT_STATUS_FILTER_DATA bitmasks in x37_ctlg.h

  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
  	\- XTRUE if in the filter, XFALSE otherwise
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;
	XBOOL	is_flag = XFALSE;
	F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;

	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
				E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *)&booking_type);

	if ( (stat == X_OK) && (booking_type & F_XBOOKING_TYPE_SERIES) )
	{
		is_flag = APPFUNC_filterAllByEventStatus ( cat_handle, prog_handle );

		if ( is_flag == XTRUE )
		{
				return XTRUE;
		}
	}
	return XFALSE;
}

PRVFUNC XBOOL APPFUNC_SqliteFilterExplicitlyBookedByEventStatus(XCATHANDLE cat_handle,char* queryString)
{
    strcat(queryString,"PLN_FLGS &16 !=0 AND ");

    APPFUNC_SqlitefilterAllByEventStatus(cat_handle,queryString);
    printf("In APPFUNC_SqliteFilterExplicitlyBookedByEventStatus query is  %s \n",queryString);
    return XTRUE;


}

/*--------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterExplicitlyBookedByEventStatus(XCATHANDLE cat_handle,
                             XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in  programs in the user quota based on the event status which
			was requested by the EPG. This takes a combination of events statuses as input
			through XCATALOG_SetFilterData() / XCATALOG_GetFilterData
			See the F_XEVENT_STATUS_FILTER_DATA bitmasks in x37_ctlg.h

  \Parameters:
	  \- cat_handle :
	  \- prog_handle :
  \Returns:
		\- XTRUE if in the filter, XFALSE otherwise
	\*---------------------------------------------------------------------------*/
{
	XULONG	planer_flags = 0;
	XSTATUS stat = X_OK;
	XBOOL	is_flag = XFALSE;

	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
					E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);

	if ((stat == X_OK) && ((planer_flags & F_XPLANNER_FLAGS_PLANNER)))
	{
		is_flag = APPFUNC_filterAllByEventStatus ( cat_handle, prog_handle );

		if ( is_flag == XTRUE )
		{
			return XTRUE;
		}
	}

			return XFALSE;
	}

PRVFUNC XBOOL APPFUNC_SqlitefilterManualRecordByEventStatus(XCATHANDLE cat_handle,char* queryString)
{

    strcat(queryString,"IS_MAN_REC=1  AND IS_TEMP=0 AND ");

    APPFUNC_SqliteFilterExplicitlyBookedByEventStatus(cat_handle,queryString);
    printf("In APPFUNC_SqlitefilterManualRecordByEventStatus query is  %s \n",queryString);
    return XTRUE;
}


/*--------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterManualRecordByEventStatus(XCATHANDLE cat_handle,
                             XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in	manual recording events based on the event status which
			was requested by the EPG. This takes a combination of events statuses as input
			through XCATALOG_SetFilterData() / XCATALOG_GetFilterData
			See the F_XEVENT_STATUS_FILTER_DATA bitmasks in x37_ctlg.h
			(CQ 458158)

  \Parameters:
	  \- cat_handle :
	  \- prog_handle :
  \Returns:
		\- XTRUE if in the filter, XFALSE otherwise
	\*---------------------------------------------------------------------------*/
			{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterManualRecordByEventStatus)

	XSTATUS stat = X_OK;
	XBOOL is_in = XTRUE;
	XBOOL is_man_rec = XFALSE;
	XBOOL is_Temp = XTRUE;

	/* filter out non manual recordings */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_MANUAL_RECORD,&is_man_rec);
	if ((stat == X_OK) && (is_man_rec == XFALSE))
	{
		is_in = XFALSE;
	}

	/*filter out temp events*/
	if (is_in == XTRUE)
	{
		stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_Temp);
		if ((stat == X_OK) && (is_Temp == XTRUE))
		{
			 is_in = XFALSE;
		  }
	  }

	if (is_in == XTRUE)
	{
		is_in = APPFUNC_filterExplicitlyBookedByEventStatus(cat_handle, prog_handle);
	}

	return is_in;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterFileNameExist(XCATHANDLE cat_handle,char* queryString)

{
	/* TODO :optimize*/
//	myprintf("in APPFUNC_SqlitefilterFileNameExist()\n");
	strcat(queryString,"length( FILE_NAME) !=0");
	return XTRUE;
}

/*--------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterFileNameExist(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle)
/*!<
  \Description: Filters in events with non-empty file name property
	  \Parameters:
	  \- cat_handle :
	  \- prog_handle :
  \Returns:
		\- XTRUE if in the filter, XFALSE otherwise
	\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterFileNameExist)

    XSTATUS stat = X_OK;
    XUCHAR file_name[XFILE_NAME_MAX_LEN];

	stat = CATALOG_GetProgramFileName(cat_handle, prog_handle, file_name);
	if(stat == X_OK)
	{
		return XTRUE;
	}
	else
	{
		return XFALSE;
	}
}

PRVFUNC XBOOL APPFUNC_SqlitefilterPpvmanIdExist(XCATHANDLE cat_handle,char* queryString)
{

	strcat(queryString,"PPVMAN_ID!=0");
	return XTRUE;
}
/*--------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterPpvmanIdExist(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter in programs which have not PPVMAN_ILLEGAL_ID
	  \Parameters:
	  \- cat_handle :
	  \- prog_handle :
  \Returns:
		\- XTRUE if in the filter, XFALSE otherwise
	\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterPpvmanIdExist)

	XSTATUS stat = X_OK;
	XPPVMAN_ID	ppv_Id = XPROGRAM_ID_ILLEGAL;

	stat = XCATALOG_GetPropNumber (cat_handle,
										prog_handle, E_XCATALOG_PROP_PPVMAN_ID, (XULONG *) &ppv_Id);
	if((stat == X_OK) && (ppv_Id != XPROGRAM_ID_ILLEGAL) )
	{
		return XTRUE;
	}
	else
	{
		return XFALSE;
	}
}

/*--------------------------------------------------------------------------*/

#ifdef CATALOG_TEST
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterTest2Str (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in only items which 2 of their properties
  match specific strings.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterTest2Str)

	XSTATUS stat = X_OK;
	XBOOL is_in = XTRUE;
	unsigned char string_data1[MW_MAX_EVENT_SYNOPSIS+1];
	unsigned char string_data2[MW_MAX_EVENT_SYNOPSIS+1];

	if((stat == X_OK) && (is_in == XTRUE)){
		stat = XCATALOG_GetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_CHANNEL_NAME,string_data1);
		if((stat == X_OK) && (strcmp((char*)string_data1, "Dummy Service" )  != 0) )
		{
				is_in = XFALSE;
		}
	}

	if((stat == X_OK) && (is_in == XTRUE)){
		stat = XCATALOG_GetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_EXT_EVENT_DESCR,string_data2);
		if((stat == X_OK) && (strcmp((char*)string_data2, "Dummy Event for Testing" )  != 0) )
		{
			is_in = XFALSE;
		}
	}

	return is_in;
}

#endif /* CATALOG_TEST */
/*---------------------------------------------------------------------------*/
#ifdef RECORD_EXTENSIONS
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortTimeExtendedInternal( XCATHANDLE cat_handle,
									   XPROGHANDLE progHandle1,
									   XPROGHANDLE progHandle2)
/*!<
  \Description: Default sort used by the EPG when displaying programs
				to the user according to their time.
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	return APPFUNC_sortTimeInternal(cat_handle, progHandle1, progHandle2, E_XCATALOG_PROP_START_TIME_EXTENDED);
}

PRVFUNC XLONG APPFUNC_SqlitesortTimeExtended(char* sortQ)
{


	XDEBUG_DEFINE_FUNC(APPFUNC_sortTimeInternal)
	strcat(sortQ,"case when IS_IP_PRG_AST=1 then BKNG_TM else ST_TM_EXND end,LGC_CHN ,ROW_ID");
	return XTRUE;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortTimeExtended(XCATHANDLE  cat_handle,
									   XPROGHANDLE progHandle1,
									   XPROGHANDLE progHandle2)
/*!<
  \Description: Default sort used by the EPG when displaying programs
				to the user according to their time.
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortTimeExtended)

	XLONG result = 0;
	XLONG prog_result = 0;

	/* first check if the programs are exist and they are not the same */
	prog_result = APPFUNC_sortByProgIDInternal(cat_handle, progHandle1, progHandle2);
	if(prog_result == 0)
	{
		/* the programs are the same */
		return prog_result;
	}

	result = APPFUNC_sortTimeExtendedInternal(cat_handle, progHandle1, progHandle2);
	if (result != 0)
	{
		return result;
	}

	return prog_result;

}
#endif

PRVFUNC XLONG APPFUNC_SqlitesortCopyIndex (char* sortQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitesortCopyIndex)

	strcat(sortQ,"CP_IND=0 ");
	return XTRUE;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortCopyIndex ( XCATHANDLE cat_handle,
									 XPROGHANDLE progHandle1,
									 XPROGHANDLE progHandle2)
/*!<
  \Description: Sort by Copy Index
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortCopyIndex)

    XPROGRAM_ID	progId1, progId2;		/*programs id's*/
    XSTATUS	stat1, stat2 ;
    XUCHAR	copyIndex1 , copyIndex2;

    stat1 = XCATALOG_GetPropNumber (cat_handle,
		progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber (cat_handle,
		progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (progId1 == progId2) /*same program*/
        return 0;

    stat1 = XCATALOG_GetPropNumber (cat_handle,
		progHandle1, E_XCATALOG_PROP_COPY_INDEX, (XULONG *)(&copyIndex1));
    stat2 = XCATALOG_GetPropNumber (cat_handle,
		progHandle2, E_XCATALOG_PROP_COPY_INDEX, (XULONG *)(&copyIndex2));

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if ( (copyIndex1 > XCATALOG_COPY_INDEX_DEFAULT) && (copyIndex2 <= XCATALOG_COPY_INDEX_DEFAULT))
        return 1;
    if ( (copyIndex2 > XCATALOG_COPY_INDEX_DEFAULT) && (copyIndex1 <= XCATALOG_COPY_INDEX_DEFAULT))
        return -1;

    if (copyIndex1 > copyIndex2)
        return 1;
    if (copyIndex2 > copyIndex1)
        return -1;

	/* In order to remove compilation warning, we check the status here */
	if((stat1 != X_OK) || (stat2 == !X_OK))
		return 0;

    return 0;
}
PRVFUNC XLONG APPFUNC_SqlitesortByProgIDInternal (char* sortQ)
{


	strcat(sortQ," ROW_ID ");
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortByProgIDInternal (XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle1,
											XPROGHANDLE prog_handle2)
/*!<
  \Description:
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortByProgIDInternal)

    XSTATUS stat1 = X_OK;
    XSTATUS stat2 = X_OK;
    XPROGRAM_ID	progId1 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
    XPROGRAM_ID	progId2 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/

    stat1 = XCATALOG_GetPropNumber (cat_handle,
		prog_handle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber (cat_handle,
		prog_handle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (progId1 < progId2) {
        return -1;
    }
    else if (progId1 > progId2) {
        return 1;
    }

    /* In order to remove compilation warning, we check the status here */
	if((stat1 != X_OK) || (stat2 == !X_OK))
		return 0;

    return 0;
}







PRVFUNC XLONG APPFUNC_SqlitesortByLocator (char* sortQ)
{
  	strcat(sortQ," MW_LC_TAG,MW_LC_EID,MW_LC_Tl");
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortByLocator (XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle1,
									 XPROGHANDLE prog_handle2)
/*!<
  \Description:
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortByLocator)

    XSTATUS stat1 = X_OK;
    XSTATUS stat2 = X_OK;
	XLOCATOR_EVENT	event_locator1;
	XLOCATOR_EVENT	event_locator2;
	XLONG result = 0;

	stat1 = CATALOG_GetEventRef (cat_handle, prog_handle1, &event_locator1);
	stat2 = CATALOG_GetEventRef (cat_handle, prog_handle2, &event_locator2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));
	XERR_GO((stat1 == XSTATUS_OK) && (stat2 == XSTATUS_OK));

	stat1 = XMW_LOCATOR_EVENT_Compare(&event_locator1, &event_locator2, &result);
    XDEBUG_ASSERT (stat1 == X_OK);
	XERR_GO(stat1 == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return result;
}
PRVFUNC XLONG APPFUNC_SqlitesortByFileName (char* sortQ)

{

	strcat(sortQ," FILE_NAME ");

	return X_OK;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortByFileName (XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle1,
									  XPROGHANDLE prog_handle2)
/*!<
  \Description:
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortByFileName)

    XSTATUS stat1 = X_OK;
    XSTATUS stat2 = X_OK;
    XUCHAR file_name1[XFILE_NAME_MAX_LEN];
    XUCHAR file_name2[XFILE_NAME_MAX_LEN];

	stat1 = CATALOG_GetProgramFileName(cat_handle, prog_handle1, file_name1);
	stat2 = CATALOG_GetProgramFileName(cat_handle, prog_handle2, file_name2);

	if((stat1 != X_OK) && (stat2 != X_OK))
	{
		return 0;
	}

	if(stat1 != X_OK)
	{
		return -1;
	}

	if(stat2 != X_OK)
	{
		return 1;
	}

	return strncmp((char *)file_name1, (char *)file_name2, XFILE_NAME_MAX_LEN);
}
PRVFUNC XLONG APPFUNC_SqlitesortByPpvmanID (char* sortQ)

{

	strcat(sortQ,"PPVMAN_ID");
	return X_OK;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortByPpvmanID (XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle1,
											XPROGHANDLE prog_handle2)
/*!<
  \Description: Sort the programs by ppvman ID (E_XCATALOG_PROP_PPVMAN_ID)
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortByPpvmanID)

    XSTATUS stat1 = X_OK;
    XSTATUS stat2 = X_OK;
    XPPVMAN_ID	progId1 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
    XPPVMAN_ID 	progId2 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/

    stat1 = XCATALOG_GetPropNumber (cat_handle,
		prog_handle1, E_XCATALOG_PROP_PPVMAN_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber (cat_handle,
		prog_handle2, E_XCATALOG_PROP_PPVMAN_ID, (XULONG *) & progId2);

	if((stat1 != X_OK) || (stat2 == !X_OK))
	{
		return 0;
	}

	if (progId1 < progId2)
	{
		return -1;
	}
	else if (progId1 > progId2)
	{
		return 1;
	}

    return 0;
}

PRVFUNC XLONG APPFUNC_SqlitesortTimeReverse (char* sortQ)
{

	strcat(sortQ,"case when IS_IP_PRG_AST=1 then BKNG_TM else ST_TM end DESC,LGC_CHN DESC,ROW_ID DESC ");
	return XTRUE;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortTimeReverse ( XCATHANDLE cat_handle,
									   XPROGHANDLE progHandle1,
									   XPROGHANDLE progHandle2)
/*!<
  \Description:		Sort by time. Latest events first.
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_sortTimeReverse)

	return ((-1) * APPFUNC_sortTimeInternal(cat_handle, progHandle1, progHandle2, E_XCATALOG_PROP_START_TIME));
}

PRVFUNC XLONG EXPIRY_SqliteSortExpired (char* sortQ)
{

	strcat(sortQ,"case when (EXP_TM!=1 and PECM_ST in(1,3,5)) then FED else EXP_TM end,ROW_ID ");
	return 0;
}


PRVFUNC XLONG PscRcmRecordStatesSqliteSort (char* sortQ)
{

	strcat(sortQ,"ST_TM_EXND");
	return 0;

}


PRVFUNC XLONG CACONVERT_SqliteSort(char* sortQ)
{

	/*conversion time used is  CONVERSION_GUARD_TIME	(2*MILI_PER_DAY) = 2*1000*60*60*24 */
	/*Division by 1000 done, hence 1000 is igonred*/

	strcat(sortQ,"case when PECM_ST=5 then RTRY_TIM else(IS_PED-(2*60*60*24)) end");
	return 0;
}

PRVFUNC XLONG SCHEDULER_SqliteSort(char* sortQ)
{

	/*GetTriggertime should get
	E_XCATALOG_PROP_START_TIME_EXTENDED
	E_XCATALOG_PROP_DISAPPEARED
	E_XCATALOG_PROP_DURATION_EXTENDED
	E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED
	E_XCATALOG_PROP_DURATION
	E_XCATALOG_PROP_INTERNAL_RECORD_STATUS
	E_XCATALOG_PROP_INTERNAL_REMIND_STATUS
	E_XCATALOG_PROP_IS_ENABLE_GT_USE
	E_XCATALOG_PROP_MANUAL_RECORD,

	XSETUP properties are not passed now. But instead read in GetTriggertime().


	strcat(sortQ,"GetTriggertime( ST_TM_EXND,IS_DSAPRD,DUR_EXND,REC_WT_FR_RSCD,DURATION,"
				 "INT_REC_ST,INT_RM_ST,IS_EBL_GT_USE,IS_MAN_REC) collate TriggerTimeComp, "
				 "case when INT_RM_ST=2 then LGC_CHN end, "
				 "case when INT_RM_ST=1 then LGC_CHN end, "
				  "(INT_REC_ST = 1 and INT_RM_ST!=1),ROW_ID");
*/

strcat(sortQ,"GetTriggertime(ST_TM_EXND,IS_DSAPRD,DUR_EXND,REC_WT_FR_RSCD,DURATION,"
			 "INT_REC_ST,INT_RM_ST,IS_EBL_GT_USE,IS_MAN_REC) collate TriggerTimeComp,"
			 "case when INT_RM_ST=1 then 0 else 1 end,case when INT_RM_ST=2 then 0 else 1 end,"
			 "case when INT_RM_ST=1 then LGC_CHN end, "
			 "case when INT_RM_ST=2 then LGC_CHN end, "
			 "(INT_REC_ST=1 and INT_RM_ST!=1),"
			 "ROW_ID");

}


PRVFUNC XLONG EXPIRY_SqliteFilterExpired(XCATHANDLE cat_handle,char* filterQ)
{
   strcat(filterQ,"((EXP_TM !=1 AND PECM_ST in (1,3,5) and FED !=0) OR (PECM_ST NOT in (1,3,5) and  EXP_TM!=0)) AND "
				  " IS_PLAYIN=0 AND IS_DLTD=0 AND IS_TEMP=0 AND IS_RB=0 AND HSTRY_ST IN (4,0,1) AND FileAccessible(DSK_LBL)=1 ");

   return 0;

}


PRVFUNC XLONG XSEMS_SqliteFilterDisappeared (XCATHANDLE cat_handle,char* filterQ)
{

	strcat(filterQ,"IS_DSAPRD=1 ");
	return 0;
}


PRVFUNC XLONG XSEMS_SqlitefilterSems  (XCATHANDLE cat_handle,char* filterQ)
{

	strcat(filterQ," IS_IP_PRG_AST=0 AND IS_DELETED=0 AND IS_MAN_REC=0 AND "
					" IS_TEMP=0 AND IS_CNCELD=0 AND HSTRY_ST IN (4,0,1) AND "
					" (INT_REC_ST !=5 and INT_RM_ST!=2)");
	return 0;

}

PRVFUNC XLONG SCHEDULER_Sqlitefilter   (XCATHANDLE cat_handle,char* filterQ)
{

	strcat(filterQ," IS_IP_PRG_AST=0 AND IS_DELETED=0 AND IS_TEMP=0 AND "
					   "(IS_RB=0 OR INT_REC_ST=1) AND "
					   "(INT_REC_ST = 1 OR INT_RM_ST in (1,2) OR (INT_REC_ST =0 and INT_RM_ST=0)) AND "
					   "IS_CNCELD=0 AND SRGY_SW_DNL=0 AND HSTRY_ST IN (4,0,1)");

		return 0;

}

PRVFUNC XLONG PscRcmRecordStatesSqliteFilter   (XCATHANDLE cat_handle,char* filterQ)
{
	strcat(filterQ,"IS_IP_PRG_AST=0 AND INT_REC_ST in(1,2,3,4)");
	return 0;
}

PRVFUNC XLONG  CACONVERT_SqliteFilter  (XCATHANDLE cat_handle,char* filterQ)
{
	strcat(filterQ," PECM_ST IN (1,5,3) AND IS_PRCS_PKT_VAL=1 AND "
					" IS_PED!=0 AND EV_STS IN (7,8) AND IS_PLAYIN=0 AND "
					" IS_RB=0 AND IS_DLTD=0 AND HSTRY_ST IN (4,0,1)");

	return 0;
}

PRVFUNC XLONG XSEMS_FilterDisappeared_Dummy (XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle1,
									  XPROGHANDLE prog_handle2)
{
	return 0;

}
PRVFUNC XLONG APPFUNC_SqliteReviewBufferAndFGDummy(XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle1,
									  XPROGHANDLE prog_handle2)
{

return 0;
}


//FOR TESTING ONLY. TO BE REMOVED
PRVFUNC XBOOL XSEMS_TESTfilterSems (_in_ XCATHANDLE     cat_handle,
								_in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Filter in all programs which needs to be in SEMS
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_filterSems)

	XSTATUS     stat       = X_OK;   /* function status*/
    XBOOL       is_deleted = XFALSE; /* is program deleted*/
    XBOOL       is_temp    = XFALSE; /* filter out temporary programs*/
    XBOOL       res        = XTRUE;  /* return value*/
    XBOOL       is_manual_rec = XFALSE;
	XBOOL		is_cancelled = XFALSE;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;

    XBOOL isIp = XFALSE;


	// myprintf("in XSEMS_TESTfilterSems\n");
	 /* filter out IP assets */
	if ((stat == X_OK) && (res == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIp);
		if((stat == X_OK) && (isIp == XTRUE))
			res = XFALSE;
	}

	/* question - should we record marked to delete programs-
       I think we at least don't need to count them */
    if (stat == X_OK) {

        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);

	}
    if (stat == X_OK) {
        if (is_deleted == XTRUE)
            res = XFALSE;
    }

    /* No use for sems for manual record events */
    if ((stat == X_OK) && (res == XTRUE)) {

        is_manual_rec = CATALOG_IsManualRecordItem(
			cat_handle, prog_handle);

        if (is_manual_rec == XTRUE)
            res = XFALSE;
    }

    /* if program is temporary -ignore it */
    if (stat == X_OK)

        stat = CATALOG_IsTempItem (cat_handle,
			prog_handle, &is_temp);

    if ((stat == X_OK) && (is_temp == XTRUE))
        res = XFALSE;

	if ((stat == X_OK) && (res == XTRUE))
	{
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_CANCELLED, &is_cancelled);
	}

	if((stat == X_OK)&&(is_cancelled == XTRUE))
	{
		res = XFALSE;
	}

	/* if the program is the history only entry - filter out it */
    if ((stat == X_OK) && (res == XTRUE))
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			res = XFALSE;
		}
	}

    /* If event is recorded / reminded then we don't need to monitor time changes. */

    if ((stat == X_OK) && (res == XTRUE) &&
        ((EVENT_InRecordedState(cat_handle, prog_handle)) ||
        (EVENT_InViewedState(cat_handle, prog_handle)))) {
        res = XFALSE;
    }
    return res;
}

// For testing only.To be removed
PRVFUNC XBOOL SCHEDULER_TESTfilter (XCATHANDLE cat_handle,
								XPROGHANDLE prog_handle)
/*!<
  \Description: Filter Function to get next programs
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{    /* NEW DB */
    XDEBUG_DEFINE_FUNC(SCHEDULER_filter)

    XSTATUS			stat = X_OK;
    XBOOL res = XTRUE;
    XBOOL			is_deleted = XFALSE;
    XBOOL			is_temp = XFALSE;
    E_INTERNAL_REC rec_stat;
    XBOOL is_SaveRB = XFALSE;
	XBOOL isCanceled = XFALSE;
    XBOOL is_SWdownload = XFALSE;
 	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIp = XFALSE;
#ifdef RECORD_EXTENSIONS
	XBOOL is_temp_rex = XFALSE;
#endif

	 /* filter out IP assets */
	if ((stat == X_OK) && (res == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIp);
		if((stat == X_OK) && (isIp == XTRUE))
			res = XFALSE;
	}

    if ((stat == X_OK) && (res == XTRUE)) {
        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
        if ((stat == X_OK) && (is_deleted == XTRUE)) {
            res = XFALSE;
        }
    }
    /*if program is temporary -ignore it*/
    if ((stat == X_OK) && (res == XTRUE)) {
        stat = CATALOG_IsTempItem (cat_handle,
			prog_handle, &is_temp);
        if ((stat == X_OK) && (is_temp == XTRUE)) {
            res = XFALSE;
        }
    }
    /* if program is RB - ignore it */
    if ((stat == X_OK) && (res == XTRUE)) {
        if (CATALOG_IsReviewBuffer(cat_handle, prog_handle) == XTRUE)  {   //NEW_RB

            CATALOG_IsSaveRequestFromRB (cat_handle,
				prog_handle, &is_SaveRB); //Shlomi changes with reuven
            stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);

            if ((is_SaveRB == XTRUE) && (rec_stat == E_INTERNAL_REC_TO_RECORD))
                res = XTRUE;
            else{
                res = XFALSE;
//						myprintf("SABITHA rb false for proghandle %d \n",prog_handle);

            	}
			}

     }

    /*in future-check if defered then change it to false*/
    if ((stat == X_OK) && (res == XTRUE)) {
        if (EVENT_IsDeffered (cat_handle, prog_handle) == XTRUE)
            res = XFALSE;
		}


	if ((stat == X_OK) && (res == XTRUE)
            && (!EVENT_InToRecordState (cat_handle, prog_handle))
            && (!EVENT_InToRemindState (cat_handle, prog_handle))
            && (! EVENT_InViewedState(cat_handle, prog_handle)) /* viewed reminder */
            &&  /* ghost */ (!((EVENT_InNoRecordState (cat_handle,
            prog_handle)) && (EVENT_InNoRemindState (cat_handle,
			prog_handle))))) {

        res = XFALSE;
//		myprintf("SABITHA ghost false for proghandle %d \n",prog_handle);
    }

	if((stat == X_OK)&& (res==XTRUE))
	{
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_CANCELLED, &isCanceled);
	}

	if((stat == X_OK)&&(res==XTRUE)&&(isCanceled))



	{
//	myprintf("SABITHA isCanceledfor proghandle %d \n",prog_handle);
		res = XFALSE;
	}
	if((stat == X_OK)&&(res==XTRUE))
	{
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD, &is_SWdownload);

		if ((stat == X_OK)&&(res==XTRUE) && (is_SWdownload)){
			res = XFALSE;
//			myprintf("SABITHA E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD for proghandle %d \n",prog_handle);

			}
	}

#ifdef RECORD_EXTENSIONS
	/*if the program marked as temp recording extension is */
	if ((stat == X_OK) && (res == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_TEMP_REX,&is_temp_rex);

		if ((stat == X_OK) && (is_temp_rex == XTRUE))

			res = XFALSE;


//			myprintf("TEMP_REX CHECKED \N");
	}
#endif
	/* if the program is the history only entry - filter out it */
    if ((stat == X_OK) && (res == XTRUE))
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,	E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED || history_state == E_XHISTORY_STATE_SAVING))
		{
			res = XFALSE;
		}
	}


//	myprintf("SABITHA proghandle %d, res %d \n",prog_handle,res);
    return res;
}

PRVFUNC XBOOL CACONVERT_TESTFilter(XCATHANDLE cat_handle,
							   XPROGHANDLE prog_handle)
/*!<
  \Description:	Filters events that needs conversion
  \Parameters:
      \- cat_handle :	catalog handle
      \- prog_handle :	program handle
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_Filter)

	int pecm_state = E_CONVERT_INT_ST_NULL;
	XBOOL isDeleted = XFALSE;
	XBOOL pip_is_valid = XFALSE;
	XUCHAR state = 0;
	XULONG ped = 0;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;

	XDEBUG_ASSERT(cat_handle!=XCATHANDLE_ILLEGAL && prog_handle!=XPROGHANDLE_ILLEGAL);

	XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PECM_STATE, (XULONG*)&state);
	pecm_state = (E_CONVERT_INT_ST)state;

	if((pecm_state != E_CONVERT_INT_ST_CONV_REQUIRED) &&
		(pecm_state != E_CONVERT_INT_ST_RETRY) &&
		(pecm_state != E_CONVERT_INT_ST_CONVERTING))
	{
		return XFALSE;
	}

	XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_PURCHASE_PACKET_VALID, &pip_is_valid);

	if(!pip_is_valid)
	{
		return XFALSE;
	}

	XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PED, &ped);
	if(ped == 0)
	{
		return XFALSE;
	}

	if(!EVENT_IsRecorded(cat_handle, prog_handle))
	{
		return XFALSE;
	}

	if(EVENT_IsFailed(cat_handle, prog_handle))
	{
		return XFALSE;
	}

	if(EVENT_InPlayingState(cat_handle, prog_handle))
	{
		return XFALSE;
	}

	if(CATALOG_IsReviewBuffer(cat_handle, prog_handle))
	{
		return XFALSE;
	}

	CATALOG_IsToBeDeletedItem(cat_handle, prog_handle, &isDeleted);
	if(isDeleted)
	{
		return XFALSE;
	}

	XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_HISTORY_STATE,
		(XULONG*)&history_state);

	if ((history_state == E_XHISTORY_STATE_SAVED)  ||
		(history_state == E_XHISTORY_STATE_SAVING))
	{
		return XFALSE;
	}

	return XTRUE;
}

PUBFUNC XSTATUS CACONVERT_GettestConversionRequired(XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle,
												XBOOL* pConversion_required)
{
	XDEBUG_DEFINE_FUNC(CACONVERT_GetConversionRequired)
	XSTATUS stat = X_OK;
	XUCHAR state = 0;

	XDEBUG_APIENTER_2(0u, "Catalog handle = 0x%x, Program handle = %d", cat_handle, prog_handle);

	*pConversion_required = XFALSE;

	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PECM_STATE, (XULONG*)&state);
	}

	if(stat == X_OK)
	{
		switch((E_CONVERT_INT_ST)(state))
		{
			/* if there is coversio required, retry or converting now flag, then return true */
			case E_CONVERT_INT_ST_CONV_REQUIRED:
			case E_CONVERT_INT_ST_RETRY:
			case E_CONVERT_INT_ST_CONVERTING:
				*pConversion_required = XTRUE;
				break;
			/* otherwise - false */
			case E_CONVERT_INT_ST_NULL:
			case E_CONVERT_INT_ST_CONV_NOT_REQUIRED:
				*pConversion_required = XFALSE;
				break;
			default:
				XDEBUG_ASSERT_ZERO("Unknown PECM state!");
				break;
		}
	}

	XDEBUG_APIEXIT_2(0u, "Finished with status = %d, Conversion is required = %d", (XLONG)stat, *pConversion_required);

	return stat;
}

PRVFUNC XSTATUS EXPIRY_GetTESTtExpirationTime( XCATHANDLE cat_handle,
									   XPROGHANDLE prog_handle,
									   XTIME* pExpirationTime)
/*!<
  \Description: Get expiration time for the given event.
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- pExpirationTime :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(EXPIRY_GetExpirationTime)

	XSTATUS stat = X_OK;
	XBOOL conversion_required = XFALSE;

	pExpirationTime->milli = 0;
	pExpirationTime->time = 0;

	if(stat == X_OK)
	{
	    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_EXPIRATION_TIME, &(pExpirationTime->time));
	}

	if(pExpirationTime->time != 1)
	{
		if(stat == X_OK)
		{
			stat = CACONVERT_GettestConversionRequired(cat_handle, prog_handle, &conversion_required);
		}
		if((stat == X_OK) && (conversion_required == XTRUE))
		{
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
				E_XCATALOG_PROP_FED, &(pExpirationTime->time));
		}
	}


	return stat;
}

//TO BE REMOVED; added only for testing
PRVFUNC XBOOL EXPIRY_TESTFilterExpired (XCATHANDLE cat_handle,    /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: Filter all events with valid expiration date.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(EXPIRY_FilterExpired)

    XBOOL is_playing, is_del, is_temp, is_available, is_accessible;
    XTIME expiration_date;
    XUCHAR updates;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;

    expiration_date.time = XCATALOG_EXP_DATE_DEFAULT;
	EXPIRY_GetTESTtExpirationTime(cat_handle, prog_handle, &expiration_date);
    /* programs with non-valid expiration date are removed. */
    if (expiration_date.time == XCATALOG_EXP_DATE_DEFAULT)
        return XFALSE;
    /* program currently playing are not included -
		to handle cases of expired programs currently playing -
		avoid attempting to delete them in a loop. */
    is_playing = EVENT_InPlayingState(cat_handle, prog_handle);
    if (is_playing == XTRUE)
        return XFALSE;
    /*mika added 12/06/01 - if program is going to be deleted ,
		don't put it in filter*/
    XCATALOG_GetPropNumber (cat_handle, prog_handle,
		E_XCATALOG_PROP_UPDATES_TEMPORARY, (XULONG *)&updates);
    is_del = (UPDATE_IS_DEL (updates)) ? XTRUE : XFALSE;
    if (is_del == XTRUE)
        return XFALSE;

	/* don't update temp programs */
	is_temp = (UPDATE_IS_TEMP (updates)) ? XTRUE : XFALSE;
	if (is_temp == XTRUE)
		return XFALSE;

	if(CATALOG_IsReviewBuffer(cat_handle, prog_handle) ==XTRUE)
	{
		return XFALSE;
	}
	XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_HISTORY_STATE,
	   	(XULONG *) &history_state);
	if (history_state == E_XHISTORY_STATE_SAVED || history_state == E_XHISTORY_STATE_SAVING)
	{
		return XFALSE;
	}

	XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_FILE_AVAILABLE, &is_available);

	XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_FILE_ACCESSIBLE, &is_accessible);

	if(is_available != XTRUE || is_accessible != XTRUE)
	{
		return XFALSE;
	}
    return XTRUE;
}

PRVFUNC XBOOL TESTPscRcmRecordStatesFilter (_in_ XCATHANDLE  cat_handle, _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Filter for the record states catalog.
  \Parameters:
		cat_handle - the catalog handle for the filter
		prog_handle - the program handle to filter
  \Returns: XTRUE if program is in the filter, XFALSE otherwise
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmRecordStatesFilter")

	XBOOL finished		= XFALSE;

	XBOOL filter_result = XFALSE;

#ifdef XTVSER_FEATURE_PDL
	XBOOL isIp = XFALSE;
	XSTATUS stat = X_OK;


	if (finished == XFALSE)
	{
		/* Filter out IP assets. */
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIp);
		if((stat == X_OK) && (isIp == XTRUE))
		{
			finished = XTRUE;
		}
	}
#endif

	/* Otherwise, check if events are to be recorded or currently recording, to include them. */
	if ((finished == XFALSE) && (EVENT_InToRecordState (cat_handle, prog_handle) == XTRUE)) {
		filter_result = XTRUE;
		finished = XTRUE;
	}

	if ((finished == XFALSE) && (EVENT_InRecordingState (cat_handle, prog_handle) == XTRUE)) {
		filter_result = XTRUE;
		finished = XTRUE;
	}

	return filter_result;
}

PRVFUNC XLONG EXPIRY_SortExpired_Dummy ( XCATHANDLE cat_handle,
									   XPROGHANDLE progHandle1,
									   XPROGHANDLE progHandle2)
{



}


PRVFUNC XLONG PscRcmRecordStatesSort_Dummy ( XCATHANDLE cat_handle,
									   XPROGHANDLE progHandle1,
									   XPROGHANDLE progHandle2)
{

XDEBUG_DEFINE_FUNC("PscRcmRecordStatesSort")

XSTATUS 		stat1 = X_OK;
XSTATUS 		stat2 = X_OK;
XTIME			time1 = XTIME_NULL; 			/*start time*/
	XTIME			time2 = XTIME_NULL; 			/*start time*/

if (progHandle1 == progHandle2) {
	return 0;
}

time1 .milli = 0;
time2 .milli = 0;
stat1 = XCATALOG_GetPropNumber (cat_handle, progHandle1, E_XCATALOG_PROP_START_TIME_EXTENDED,
									(XULONG *)(&(time1 .time)));
stat2 = XCATALOG_GetPropNumber (cat_handle, progHandle2, E_XCATALOG_PROP_START_TIME_EXTENDED,
									(XULONG *)(&(time2 .time)));

/* If I can't read one's time ,it is to be last and if I can't read both the order should be preserved*/
if (stat2 != X_OK) {
	return -1;
}

if (stat1 != X_OK) {
	return 1;
}

	return TDATE_Compare (time1, time2);


}


PRVFUNC XLONG CACONVERT_Sort_Dummy ( XCATHANDLE cat_handle,
									   XPROGHANDLE progHandle1,
									   XPROGHANDLE progHandle2)
{



}
PRVFUNC XLONG SCHEDULER_Sort_Dummy ( XCATHANDLE cat_handle,
									   XPROGHANDLE progHandle1,
									   XPROGHANDLE progHandle2)
{


}

/*0....25     to    'A' .....'Z'
  26.....51    to    'a'.......'z'
  52......61   to    '0'......'9'
  62		    to     '+'
  63		    to	     '/'
  */

#if 0

XUCHAR EncodedChar(XUCHAR c)
{

	if (c<26)
		return 'A'+c;

	if (c<52)
			return 'a'+(c-26);

	if (c<61)
			return '0'+(c-52);
	if  (c==62)
			return '+';

	if (c== 63)
			return '/';


}

void Locator_Base64Encoding(XLOCATOR_EVENT *locator,char* str)
{

	XUCHAR byte1,byte2,byte3,byte4,byte5,byte6,byte7;

	XUCHAR byte[9];

	int i;
	int Strindex=0;

	byte[0] = locator->tag;
	byte[1] = locator->event_id[0];
	byte[2] = locator->event_id[1];

	byte[3] =locator->service_id[0];
	byte[4] =locator->service_id[1];
	byte[5] =locator->transport_stream_id[0];

	byte[6] =locator->transport_stream_id[1];
	byte[7] =locator->original_network_id[0];
	byte[8] =locator->original_network_id[1];


	byte1 = locator->tag;
	byte2 = locator->event_id[0];
	byte3 = locator->event_id[1];


	for (i=0;i<9;i+=3)
	{

		byte4 = byte[i]>>2;
		byte5 = ((byte[i]&0x03)<<4)| (byte[i+1]>>4);
		byte6 = (byte[i+1]&0xf)<<4|(byte[i+2]>>6);
		byte7 = (byte[i+2]&0x3f);

		str[Strindex++]=EncodedChar(byte4);
		str[Strindex++]=EncodedChar(byte5);
		str[Strindex++]=EncodedChar(byte6);
		str[Strindex++]=EncodedChar(byte7);



	}
	str[Strindex]='\0';


	myprintf("Encoded string is %s \n",str);


}
#endif
