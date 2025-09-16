/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
#ifdef _APP_FUNC_C_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "xpush_types.h" /* Needed for xpush client name in the xpush priority upgrade */
#include "plugin_external_disks.h"
#include "xstring.h"
#include "impexp.h" /* added for reading impexp content status for a PDL item */
#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
#include "xca.h"		 /* included for compatibility key related functionality - DVRLite project  */
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* This file included from appfunc.c
XDEBUG_DEFINE_FILE(__FILE__, CTLG)	*/

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
#include "xstring.h"

#if 0
typedef int (*XDB_SQLITE_FILTER)(char* filterQ);
typedef XDB_SQLITE_FILTER SqlitefilterFUNC;
#endif

#define MAX_FILTER_SORT_QUERY_LEN (1024)
//#define myprintf //printf
//TODO: AFter dev / int complete, Remove all the prints, execept the ones that print the queries. This can be under an addtional ifdef called PRINT_QUERIES or something.

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XBOOL APPFUNC_filterNoForeground (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterNoOtherForeground (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterHiddenNoOtherFG (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordedNoOtherFG (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterViewedNoOtherFG (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle);


PRVFUNC XBOOL APPFUNC_FilterOnDemandBoxOffice(_in_ XCATHANDLE cat_handle,
											  _in_ XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_FilterOnDemand(_in_ XCATHANDLE cat_handle,
									 _in_ XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterToDo	(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_FilterBookedCurrRecording(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_FilterPlannerRecord (XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterPushScreen (XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterManualRecord(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterIPPV(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterToDoSems(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterSeriesLink(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordedAllSeries(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterViewedSeries(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordedNonViewedSeries(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterPush(XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterViewedPush (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterNonViewedPush (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordAndMarkDeleted (XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_FilterRecordedAllNonSeriesLink(XCATHANDLE cat_handle,
								XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_FilterRemBook (XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterAllByQuota (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterDownloadedRegularEvents (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordedDownloaded (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle);
											 
PRVFUNC XBOOL APPFUNC_filterNotHiddenDeletedTemp (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordedAndDownloadedViewed (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordedDownloadedDownloadingandNonFailed (XCATHANDLE cat_handle,
                                  							 XPROGHANDLE prog_handle);
PRVFUNC XBOOL APPFUNC_filterRecordedDownloadedDownloadingNonFailedandViewed(XCATHANDLE cat_handle,
                                  							 XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordedDownloadedNonFailed(XCATHANDLE cat_handle,
                                  							 XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterCaInCompatibleEvents (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle);
PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedDownloadedDownloadingandNonFailed (XCATHANDLE cat_handle,char* filterQ);

PRVFUNC XLONG APPFUNC_sortVisibilityWindow (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);


PRVFUNC XLONG APPFUNC_sortBoxOfficeAZ (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortSignupHandle (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortKoreanAlphabetically(XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle1,
										 		XPROGHANDLE prog_handle2);


XBOOL APPFUNC_SqlitefilterViewed(XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XLONG APPFUNC_SqlitesortAlphabetically(char* sortQ);
#if 0
PRVFUNC XLONG  KoreanCharSort(XUCHAR name1hi, XUCHAR name1lo, XUCHAR name2hi, XUCHAR name2lo );


PRVFUNC XLONG  ASCIIKoreanUNIcodeCharSort(XUCHAR *name1, XUCHAR *name2);
#endif


PRVFUNC XLONG APPFUNC_sortViewedAZ  ( XCATHANDLE cat_handle,
								XPROGHANDLE progHandle1,
								XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortUnViewedAZ  ( XCATHANDLE cat_handle,
								XPROGHANDLE progHandle1,
								XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortExpirationTime(XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortDownloadedFirst(XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortTimeDownloadedByEndTime(XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);
PRVFUNC XLONG APPFUNC_sortTimeDownloadedByDescendingEndTime(XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionPriorityUpdate(void);


PRVFUNC XSTATUS APPFUNC_UpdateNewVersionNewStatuses(void);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionEpgFlagUpdates(void);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionOECMURLUpdates(void);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionXpushNotifyUpdates(void);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionOPPVOPCODEUpdates(void);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionEventBodyStartUpdates(void);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionOffsetStartTimeUpdates(void);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionThumbnail(void);

#ifdef XTVSER_FEATURE_BDL
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionBDL(void);
#endif

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionCompDevices_MRDVR_BroadCastStartTime(void);

PRVFUNC XSTATUS APPFUNC_UpdateServerPlayBack(void);

PRVFUNC XSTATUS APPFUNC_UpdateClientLastViewedPosition(void);

PRVFUNC XSTATUS APPFUNC_UpdateHEPViewed(void);

PRVFUNC XBOOL APPFUNC_SqlitefilterNoForeground (XCATHANDLE cat_handle,XUCHAR* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterNoOtherForeground (XCATHANDLE cat_handle,XUCHAR * filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterHiddenNoOtherFG (XCATHANDLE cat_handle, char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedNoOtherFG (XCATHANDLE cat_handle, char* filterQ);;
PRVFUNC XBOOL APPFUNC_SqlitefilterViewedNoOtherFG (XCATHANDLE cat_handle, char* filterQ);
PRVFUNC XBOOL APPFUNC_SqliteFilterOnDemandBoxOffice(XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqliteFilterOnDemand(XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterToDo (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterToDoSems (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterSeriesLink (XCATHANDLE cat_handle,char * filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterViewedSeries(XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedAllSeries (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedNonViewedSeries (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqliteFilterBookedCurrRecording (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterManualRecord (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterIPPV(XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqliteFilterPlannerRecord (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterPushScreen (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterPush(XCATHANDLE cat_handle,char * filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterViewedPush (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterNonViewedPush (XCATHANDLE cat_handle,char * filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterRecordAndMarkDeleted(XCATHANDLE cat_handle,char* filterQ) ;
PRVFUNC XBOOL APPFUNC_SqliteFilterRecordedAllNonSeriesLink(XCATHANDLE cat_handle,char *filterQ);
PRVFUNC XBOOL APPFUNC_SqliteFilterRemBook (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterAllByQuota (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterCaInCompatibleEvents (XCATHANDLE cat_handle,char *filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterDownloadedRegularEvents (XCATHANDLE cat_handle,char * filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedDownloaded (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedAndDownloadedViewed (XCATHANDLE cat_handle,char* filterQ)     ;
PRVFUNC XBOOL APPFUNC_SqlitefilterDownloadedRegularEvents (XCATHANDLE cat_handle,char * filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedDownloadedDownloadingandNonFailed (XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedDownloadedDownloadingNonFailedandViewed (XCATHANDLE cat_handle,char * filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterCaInCompatibleEvents (XCATHANDLE cat_handle,char *filterQ);

PRVFUNC XSTATUS APPFUNC_SqlitefilterDownloaded(XCATHANDLE cat_handle,char *filterQuery);
PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedDownloadedNonFailed(XCATHANDLE cat_handle,char* filterQ);
PRVFUNC XBOOL APPFUNC_SqlitefilterNotHiddenDeletedTemp(XCATHANDLE cat_handle,char* filterQ);





//PRVFUNC XSTATUS APPFUNC_SqliteFilterRecord(char * filterQuery);
//PRVFUNC XSTATUS APPFUNC_SqlitefilterBooked(char * filterQuery);
/* Mapping of Project Filter-types to Filter functions */
PRVFUNC XLONG APPFUNC_SqlitesortVisibilityWindow (char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortBoxOfficeAZ(char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortSignupHandle(char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortViewedAZ(char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortUnViewedAZ(char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortExpirationTime(char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortDownloadedFirst(char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortTimeDownloadedByEndTime(char* sortQ);
PRVFUNC XLONG APPFUNC_SqlitesortTimeInternal (XUCHAR* sortQ) ;
PRVFUNC XLONG APPFUNC_SqlitesortTimeDownloadedByDescendingEndTime(char* sortQ);

APPFUNC_FILTER project_appfunc_filters[] =
{
	{E_XFILTER_NO_FOREGROUND,(filterFUNC)APPFUNC_filterNoForeground},
	{E_XFILTER_NO_OTHER_FOREGROUND,(filterFUNC)APPFUNC_filterNoOtherForeground},
	{E_XFILTER_HIDDEN_NO_OTHER_FG,(filterFUNC)APPFUNC_filterHiddenNoOtherFG},
	{E_XFILTER_RECORDED_NO_OTHER_FG,(filterFUNC)APPFUNC_filterRecordedNoOtherFG},
	{E_XFILTER_VIEWED_NO_OTHER_FG,(filterFUNC)APPFUNC_filterViewedNoOtherFG},
	{E_XFILTER_ON_DEMAND_BOX_OFFICE,(filterFUNC)APPFUNC_FilterOnDemandBoxOffice},
	{E_XFILTER_ON_DEMAND,(filterFUNC)APPFUNC_FilterOnDemand},
	{E_XFILTER_TODO,(filterFUNC)APPFUNC_filterToDo},
	{E_XFILTER_TODO_SEMS,(filterFUNC)APPFUNC_filterToDoSems},
	{E_XFILTER_SERIES_LINK,(filterFUNC)APPFUNC_filterSeriesLink},
	{E_XFILTER_RECORDED_ALL_SERIES,(filterFUNC)APPFUNC_filterRecordedAllSeries},
	{E_XFILTER_VIEWED_SERIES,(filterFUNC)APPFUNC_filterViewedSeries},
	{E_XFILTER_RECORDED_NON_VIEWED_SERIES,(filterFUNC)APPFUNC_filterRecordedNonViewedSeries},
	{E_XFILTER_BOOKED_CURR_RECORDING,(filterFUNC)APPFUNC_FilterBookedCurrRecording},
	{E_XFILTER_MANUAL_RECORD,(filterFUNC)APPFUNC_filterManualRecord},
	{E_XFILTER_IPPV,(filterFUNC)APPFUNC_filterIPPV},
	{E_XFILTER_PLANNER_RECORD,(filterFUNC)APPFUNC_FilterPlannerRecord},
	{E_XFILTER_PUSH_SCREEN,(filterFUNC)APPFUNC_filterPushScreen},
	{E_XFILTER_ALL_PUSH_EVENT,(filterFUNC)APPFUNC_filterPush},
	{E_XFILTER_VIEWED_PUSH,(filterFUNC)APPFUNC_filterViewedPush},
	{E_XFILTER_NON_VIEWED_PUSH,(filterFUNC)APPFUNC_filterNonViewedPush},
	{E_XFILTER_RECORD_AND_MARKED_DELETED,(filterFUNC)APPFUNC_filterRecordAndMarkDeleted},
	{E_XFILTER_RECORDED_ALL_NON_SERIES,(filterFUNC)APPFUNC_FilterRecordedAllNonSeriesLink},
   	{E_XFILTER_REMBOOK,(filterFUNC)APPFUNC_FilterRemBook},
   	{E_XFILTER_ALL_BY_QUOTA,(filterFUNC)APPFUNC_filterAllByQuota},
   	{E_XFILTER_CA_IN_COMPATIBLE_EVENTS, (filterFUNC)APPFUNC_filterCaInCompatibleEvents},
    {E_XFILTER_DOWNLOADED_REGULAR_EVENTS, (filterFUNC)APPFUNC_filterDownloadedRegularEvents},
	{E_XFILTER_RECORDED_DOWNLOADED, (filterFUNC)APPFUNC_filterRecordedDownloaded},
	{E_XFILTER_RECORDED_AND_DOWNLOADED_VIEWED,(filterFUNC)APPFUNC_filterRecordedAndDownloadedViewed},
    {E_XFILTER_DOWNLOADED_REGULAR_EVENTS, (filterFUNC)APPFUNC_filterDownloadedRegularEvents},
    {E_XFILTER_RECORDED_DOWNLOADED_DOWNLOADING_AND_NONFAILED,(filterFUNC)APPFUNC_filterRecordedDownloadedDownloadingandNonFailed},
	{E_XFILTER_RECORDED_DOWNLOADED_DOWNLOADING_NONFAILED_AND_VIEWED,(filterFUNC)APPFUNC_filterRecordedDownloadedDownloadingNonFailedandViewed},
	{E_XFILTER_RECORDED_DOWNLOADED_NONFAILED,(filterFUNC)APPFUNC_filterRecordedDownloadedNonFailed},
	{E_XFILTER_NOT_HIDDEN_DELETED_TEMP,(filterFUNC)APPFUNC_filterNotHiddenDeletedTemp },
	{E_XFILTER_NONE, (filterFUNC)XNULL} /* dummy, to sign last item */
};


SQLITE_APPFUNC_FILTER project_Sqliteappfunc_filters[] =
{
	{E_XFILTER_NO_FOREGROUND,(SqlitefilterFUNC)APPFUNC_SqlitefilterNoForeground},
	{E_XFILTER_NO_OTHER_FOREGROUND,(SqlitefilterFUNC)APPFUNC_SqlitefilterNoOtherForeground},
	{E_XFILTER_HIDDEN_NO_OTHER_FG,(SqlitefilterFUNC)APPFUNC_SqlitefilterHiddenNoOtherFG},
	{E_XFILTER_RECORDED_NO_OTHER_FG,(SqlitefilterFUNC)APPFUNC_SqlitefilterRecordedNoOtherFG},
	{E_XFILTER_VIEWED_NO_OTHER_FG,(SqlitefilterFUNC)APPFUNC_SqlitefilterViewedNoOtherFG},
	{E_XFILTER_ON_DEMAND_BOX_OFFICE,(SqlitefilterFUNC)APPFUNC_SqliteFilterOnDemandBoxOffice},
	{E_XFILTER_ON_DEMAND,(SqlitefilterFUNC)APPFUNC_SqliteFilterOnDemand},
	{E_XFILTER_TODO,(SqlitefilterFUNC)APPFUNC_SqlitefilterToDo},
	{E_XFILTER_TODO_SEMS,(SqlitefilterFUNC)APPFUNC_SqlitefilterToDoSems},
	{E_XFILTER_SERIES_LINK,(SqlitefilterFUNC)APPFUNC_SqlitefilterSeriesLink},
	{E_XFILTER_RECORDED_ALL_SERIES,(SqlitefilterFUNC)APPFUNC_SqlitefilterRecordedAllSeries},
	{E_XFILTER_VIEWED_SERIES,(SqlitefilterFUNC)APPFUNC_SqlitefilterViewedSeries},
	{E_XFILTER_RECORDED_NON_VIEWED_SERIES,(SqlitefilterFUNC)APPFUNC_SqlitefilterRecordedNonViewedSeries},
	{E_XFILTER_BOOKED_CURR_RECORDING,(SqlitefilterFUNC)APPFUNC_SqliteFilterBookedCurrRecording},
	{E_XFILTER_MANUAL_RECORD,(SqlitefilterFUNC)APPFUNC_SqlitefilterManualRecord},
	{E_XFILTER_IPPV,(SqlitefilterFUNC)APPFUNC_SqlitefilterIPPV},
	{E_XFILTER_PLANNER_RECORD,(SqlitefilterFUNC)APPFUNC_SqliteFilterPlannerRecord},
	{E_XFILTER_PUSH_SCREEN,(SqlitefilterFUNC)APPFUNC_SqlitefilterPushScreen},
	{E_XFILTER_ALL_PUSH_EVENT,(SqlitefilterFUNC)APPFUNC_SqlitefilterPush},
	{E_XFILTER_VIEWED_PUSH,(SqlitefilterFUNC)APPFUNC_SqlitefilterViewedPush},
	{E_XFILTER_NON_VIEWED_PUSH,(SqlitefilterFUNC)APPFUNC_SqlitefilterNonViewedPush},
	{E_XFILTER_RECORD_AND_MARKED_DELETED,(SqlitefilterFUNC)APPFUNC_SqlitefilterRecordAndMarkDeleted},
	{E_XFILTER_RECORDED_ALL_NON_SERIES,(SqlitefilterFUNC)APPFUNC_SqliteFilterRecordedAllNonSeriesLink},
   	{E_XFILTER_REMBOOK,(SqlitefilterFUNC)APPFUNC_SqliteFilterRemBook},
   	{E_XFILTER_ALL_BY_QUOTA,(SqlitefilterFUNC)APPFUNC_SqlitefilterAllByQuota},
   	{E_XFILTER_CA_IN_COMPATIBLE_EVENTS, (SqlitefilterFUNC)APPFUNC_SqlitefilterCaInCompatibleEvents},
    {E_XFILTER_DOWNLOADED_REGULAR_EVENTS, (SqlitefilterFUNC)APPFUNC_SqlitefilterDownloadedRegularEvents},
	{E_XFILTER_RECORDED_DOWNLOADED, (SqlitefilterFUNC)APPFUNC_SqlitefilterRecordedDownloaded},
	{E_XFILTER_RECORDED_AND_DOWNLOADED_VIEWED,(SqlitefilterFUNC)APPFUNC_SqlitefilterRecordedAndDownloadedViewed},
    {E_XFILTER_DOWNLOADED_REGULAR_EVENTS, (SqlitefilterFUNC)APPFUNC_SqlitefilterDownloadedRegularEvents},
    {E_XFILTER_RECORDED_DOWNLOADED_DOWNLOADING_AND_NONFAILED,(SqlitefilterFUNC)APPFUNC_SqlitefilterRecordedDownloadedDownloadingandNonFailed},
	{E_XFILTER_RECORDED_DOWNLOADED_DOWNLOADING_NONFAILED_AND_VIEWED,(SqlitefilterFUNC)APPFUNC_SqlitefilterRecordedDownloadedDownloadingNonFailedandViewed},
	{E_XFILTER_RECORDED_DOWNLOADED_NONFAILED,(SqlitefilterFUNC)APPFUNC_SqlitefilterRecordedDownloadedNonFailed},
	{E_XFILTER_NOT_HIDDEN_DELETED_TEMP,(SqlitefilterFUNC)APPFUNC_SqlitefilterNotHiddenDeletedTemp },
	{E_XFILTER_NONE, (SqlitefilterFUNC)XNULL} /* dummy, to sign last item */
};







/* Mapping of Project Sort-types to Sort functions */
APPFUNC_SORT project_appfunc_sorts[] =
{
	{E_XSORT_VISIBILITY_WINDOW,(sortFUNC)APPFUNC_sortVisibilityWindow},
	{E_XSORT_BOX_OFFICE_AZ,(sortFUNC)APPFUNC_sortBoxOfficeAZ},
	{E_XSORT_SIGNUP_HANDLE,(sortFUNC)APPFUNC_sortSignupHandle},
	{E_XSORT_VIEWED_AZ,(sortFUNC)APPFUNC_sortViewedAZ},
	{E_XSORT_UNVIEWED_AZ,(sortFUNC)APPFUNC_sortUnViewedAZ},
	{E_XSORT_EXPIRATION_TIME, (sortFUNC)APPFUNC_sortExpirationTime},
	{E_XSORT_DOWNLOADED_FIRST, (sortFUNC)APPFUNC_sortDownloadedFirst},
	{E_XSORT_TIME_DOWNLOADED_BY_END_TIME, (sortFUNC)APPFUNC_sortTimeDownloadedByEndTime},
    {E_XSORT_DOWNLOADED_BY_END_TIME_DESCENDING, (sortFUNC)APPFUNC_sortTimeDownloadedByDescendingEndTime},
	{E_XSORT_NONE, (sortFUNC)XNULL} /* dummy, to sign last item */
};


SQLITE_APPFUNC_SORT project_Sqliteappfunc_sorts[] =
{
	{E_XSORT_VISIBILITY_WINDOW,(SqlitesortFUNC)APPFUNC_SqlitesortVisibilityWindow},
	{E_XSORT_BOX_OFFICE_AZ,(SqlitesortFUNC)APPFUNC_SqlitesortBoxOfficeAZ},
	{E_XSORT_SIGNUP_HANDLE,(SqlitesortFUNC)APPFUNC_SqlitesortSignupHandle},
	{E_XSORT_VIEWED_AZ,(SqlitesortFUNC)APPFUNC_SqlitesortViewedAZ},
	{E_XSORT_UNVIEWED_AZ,(SqlitesortFUNC)APPFUNC_SqlitesortUnViewedAZ},
	{E_XSORT_EXPIRATION_TIME, (SqlitesortFUNC)APPFUNC_SqlitesortExpirationTime},
	{E_XSORT_DOWNLOADED_FIRST, (SqlitesortFUNC)APPFUNC_SqlitesortDownloadedFirst},
	{E_XSORT_TIME_DOWNLOADED_BY_END_TIME, (SqlitesortFUNC)APPFUNC_SqlitesortTimeDownloadedByEndTime},
    {E_XSORT_DOWNLOADED_BY_END_TIME_DESCENDING, (SqlitesortFUNC)APPFUNC_SqlitesortTimeDownloadedByDescendingEndTime},
	{E_XSORT_NONE, (SqlitesortFUNC)XNULL} /* dummy, to sign last item */
};

int KoreanFontSortListPivot[] =
	{
		  0x0100,  /*0x3130*/
		  0xAC00,  /*0x3131*/
		  0xAE4C,  /*0x3132*/
		  0xB098,  /*0x3133*/
		  0xB098,  /*0x3134*/
		  0xB2E4,  /*0x3135*/
		  0xB2E4,  /*0x3136*/
		  0xB2E4,  /*0x3137*/
		  0xB530,  /*0x3138*/
		  0xB77C,  /*0x3139*/
		  0xB9C8,  /*0x313A*/
		  0xB9C8,  /*0x313B*/
		  0xB9C8,  /*0x313C*/
		  0xB9C8,  /*0x313D*/
		  0xB9C8,  /*0x313E*/
		  0xB9C8,  /*0x313F*/
		  0xB9C8,  /*0x3140*/
		  0xB9C8,  /*0x3141*/
		  0xBC14,  /*0x3142*/
		  0xBE60,  /*0x3143*/
		  0xC0AC,  /*0x3144*/
		  0xC0AC,  /*0x3145*/
		  0xC2F8,  /*0x3146*/
		  0xC544,  /*0x3147*/
		  0xC790,  /*0x3148*/
		  0xC9DC,  /*0x3149*/
		  0xCC28,  /*0x314A*/
		  0xCE74,  /*0x314B*/
		  0xD0C0,  /*0x314C*/
		  0xD30C,  /*0x314D*/
		  0xD558,  /*0x314E*/
		  0xFFFF   /*0x314F*/
	};

int KoreanFontJamo = 0x31;
int KoreanFontSortListPivotFirst = 0x30;
int KoreanFontSortListPivotLast  = 0x4f;


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_ComputeBitrate (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle,
                                        XULONG *max_bitrate,
                                        XULONG *ave_bitrate)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_ComputeBitrate)

    XSTATUS stat = X_OK; /*function status*/
    XUCHAR streamDefinitionType = XSTREAM_DEFINITION_TYPE_UNDEF;
	/* NOTE: MEANWHILE ignore encoding because it is known only after start of recording:
	Property:	E_XCATALOG_PROP_STREAM_ENCODING_TYPE
	Default:	XSTREAM_ENCODING_TYPE_UNDEF
    Was used in case of XSTREAM_DEFINITION_TYPE_VIDEO_HD:
                if (streamEncodingType == XSTREAM_ENCODING_TYPE_VIDEO_H264) (-AVC MPEG4)
				*max_bitrate = *ave_bitrate = (XULONG) (11 * BYTE_PER_MEGA); // 11 Mbits/Sec
                else (- MPEG2):
                *max_bitrate = *ave_bitrate = (XULONG) (20 * BYTE_PER_MEGA); // 20 Mbits/Sec
	*/

    *max_bitrate = *ave_bitrate = 0;

    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
            E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, (XULONG*) &streamDefinitionType);

	XDEBUG_HIGH_REPORT_2(0u,"E_XCATALOG_PROP_STREAM_DEFINITION_TYPE=%d Prog_handle:%d",streamDefinitionType,prog_handle);

    if (stat == X_OK) {
        switch (streamDefinitionType) {
            case XSTREAM_DEFINITION_TYPE_VIDEO_HD:
			case XSTREAM_DEFINITION_TYPE_VIDEO_3D:
                *max_bitrate = *ave_bitrate = (XULONG) (11 * BYTE_PER_MEGA); // 11 Mbits/Sec
                break;

            case XSTREAM_DEFINITION_TYPE_VIDEO_SD:
                *max_bitrate = *ave_bitrate = (XULONG) (5.5 * BYTE_PER_MEGA); // 5.5 Mbits/Sec
                break;

            default:
                /* undefined */
                stat = XSETUP_GetDefaultAverageBitrate(ave_bitrate);
                if (stat == X_OK)
                    stat = XSETUP_GetDefaultMaxBitrate(max_bitrate);
                break;
        }
    }

    return stat;
}

/*===========================================================================*/

PUBFUNC XSTATUS APPFUNC_GetLastCopyIndex(XCATHANDLE cat_handle,
										  XUCHAR * LastIndex)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetLastCopyIndex)

	XPROGHANDLE checked_prog_handle; /*program handle*/
	XULONG num = 0; /*searching on catalog*/
	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XSTATUS handle_stat = X_ERROR; /*program handle status*/
	filterFUNC filter;
	sortFUNC sort;


	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	if (stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}


	if (stat == X_OK)
		stat = APPFUNC_GetFilterByType(E_XFILTER_COPY, &filter);
	if (stat == X_OK)
		stat = APPFUNC_GetSortByType(E_XSORT_COPY_INDEX, &sort);
	/*do filter*/
	if (stat == X_OK)
		stat = CATALOG_FilterSort(cat_handle, filter, sort);

	if (stat == X_OK)
		stat = XCATALOG_GetNumItems(cat_handle, &num);

	if (num > 0)
	{
		if (stat == X_OK)
			handle_stat = XCATALOG_GetItem (cat_handle,
			&checked_prog_handle, num - 1);
		if ((handle_stat != X_OK) && (stat == X_OK))
			stat = handle_stat;

		if (stat == X_OK)
			stat = XCATALOG_GetPropNumber (cat_handle,
			checked_prog_handle, E_XCATALOG_PROP_COPY_INDEX, (XULONG *) LastIndex);

		/*free program handle*/
		if (handle_stat == X_OK)
			handle_stat = XCATALOG_FreeProgramHandle (
			cat_handle, checked_prog_handle);
		if ((handle_stat != X_OK) && (stat == X_OK))
			stat = handle_stat;
	}
	else
	{
		*LastIndex = XCATALOG_COPY_INDEX_DEFAULT;
	}


	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	XDEBUG_LOW_REPORT_1(0u,"LastIndex = %u  \n", *LastIndex);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS	APPFUNC_UpdateProjectVersion(_in_ XUCHAR currentVersion,
											 _in_ XUCHAR prevVersion)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_UpdateProjectVersion)

	XSTATUS stat=XSTATUS_OK;


    if ( (prevVersion < XTV_CATALOG_VERSION_MOR_PRIORITY_UPDATE) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_PRIORITY_UPDATE) ){
		stat = APPFUNC_UpdateNewVersionPriorityUpdate();
		XERR_GO(stat == XSTATUS_OK);
	}

	if ( (prevVersion < XTV_CATALOG_VERSION_MOR_EXTERNAL_DISK) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_EXTERNAL_DISK) ){
		stat = CTLG_PLUGIN_EXTERNAL_DISKS_UpdateToNewVersion();
		XERR_GO(stat == XSTATUS_OK);
	}

	if ( (prevVersion < XTV_CATALOG_VERSION_MOR_NEW_STATUSES) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_NEW_STATUSES) ){
		stat = APPFUNC_UpdateNewVersionNewStatuses();
		XERR_GO(stat == XSTATUS_OK);

	}
if ( (prevVersion < XTV_CATALOG_VERSION_MOR_EPG_FLAG_UPDATE) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_EPG_FLAG_UPDATE) ){
		stat = APPFUNC_UpdateNewVersionEpgFlagUpdates();
		XERR_GO(stat == XSTATUS_OK);
	}

	if ( (prevVersion < XTV_CATALOG_VERSION_MOR_OECM_URL_UPDATE) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_OECM_URL_UPDATE) ){
		stat = APPFUNC_UpdateNewVersionOECMURLUpdates();
		XERR_GO(stat == XSTATUS_OK);
	}

	if ( (prevVersion < XTV_CATALOG_VERSION_MOR_XPUSH_NOTIFY_UPDATE) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_XPUSH_NOTIFY_UPDATE) ){
		stat = APPFUNC_UpdateNewVersionXpushNotifyUpdates();
		XERR_GO(stat == XSTATUS_OK);
	}

	if ( (prevVersion < XTV_CATALOG_VERSION_MOR_OPPV_OPCODE_UPDATE) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_OPPV_OPCODE_UPDATE) ){
		stat = APPFUNC_UpdateNewVersionOPPVOPCODEUpdates();
		XERR_GO(stat == XSTATUS_OK);
	}

	if ( (prevVersion < XTV_CATALOG_VERSION_MOR_EVENT_BODY_ST_TIME) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_EVENT_BODY_ST_TIME) ){
		stat = APPFUNC_UpdateNewVersionEventBodyStartUpdates();
		XERR_GO(stat == XSTATUS_OK);
	}

	if ( (prevVersion < XTV_CATALOG_VERSION_MOR_OFFSET_START_TIME) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_OFFSET_START_TIME) ){
		stat = APPFUNC_UpdateNewVersionOffsetStartTimeUpdates();
		XERR_GO(stat == XSTATUS_OK);
	}
	
	if ( (prevVersion < XTV_CATALOG_VERSION_THUMBNAIL_EXISTS_UPDATE) &&
			 (currentVersion >= XTV_CATALOG_VERSION_THUMBNAIL_EXISTS_UPDATE) ){
			stat = APPFUNC_UpdateNewVersionThumbnail();
			XERR_GO(stat == XSTATUS_OK);
	}
	#ifdef XTVSER_FEATURE_BDL
	if ( (prevVersion < XTV_CATALOG_BDL_PROPERTIES_UPDATE) &&
			 (currentVersion >= XTV_CATALOG_BDL_PROPERTIES_UPDATE) ){
			stat = APPFUNC_UpdateNewVersionBDL();
			XERR_GO(stat == XSTATUS_OK);
	}
	#endif

    if ( (prevVersion < XTV_CATALOG_VERSION_COMPDEVICE_MRDVR_BROADCASTSTARTTIME) &&
			 (currentVersion >= XTV_CATALOG_VERSION_COMPDEVICE_MRDVR_BROADCASTSTARTTIME) ){
			stat = APPFUNC_UpdateNewVersionCompDevices_MRDVR_BroadCastStartTime();
			XERR_GO(stat == XSTATUS_OK);
	}
	if ( (prevVersion < XTV_CATALOG_VERSION_MRDVR_SERVERPLAYBACK) &&
			 (currentVersion >= XTV_CATALOG_VERSION_MRDVR_SERVERPLAYBACK) ){
			stat = APPFUNC_UpdateServerPlayBack();
			XERR_GO(stat == XSTATUS_OK);
	}
	
	if ( (prevVersion < XTV_CATALOG_VERSION_MRDVR_CLIENTPLAYPOSITION) &&
			 (currentVersion >= XTV_CATALOG_VERSION_MRDVR_CLIENTPLAYPOSITION) ){
			stat = APPFUNC_UpdateClientLastViewedPosition();
			XERR_GO(stat == XSTATUS_OK);
	}
	if ( (prevVersion < XTV_CATALOG_VERSION_MRDVR_HEPVIEWED) &&
			 (currentVersion >= XTV_CATALOG_VERSION_MRDVR_HEPVIEWED) ){
			stat = APPFUNC_UpdateHEPViewed();
			XERR_GO(stat == XSTATUS_OK);
	}
	
	XDEBUG_EXIT_POINT;
	return (stat);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

PRVFUNC XSTATUS APPFUNC_GetSqliteFilterByTypeProject(XFILTER_FUNC_TYPE filter_type, SqlitefilterFUNC* filter)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetFilterByTypeProject)

	XSTATUS stat = X_OK;
	int indx = 0;
	//myprintf("Inside APPFUNC_GetSqliteFilterByTypeProject \n");

	*filter = XNULL;


	while(project_Sqliteappfunc_filters[indx].filter_type != E_XFILTER_NONE){

		if(project_Sqliteappfunc_filters[indx].filter_type == filter_type){
			*filter = project_Sqliteappfunc_filters[indx].filter_func;
			break;
		}
		indx++;
	}

	/* if didn't find filter function- error */
	if((filter_type != E_XFILTER_NONE) && (*filter == XNULL )){
		stat = E_APPFUNC_INVALID_PARAMS;
	}

	return stat;
}
PRVFUNC XSTATUS APPFUNC_GetFilterByTypeProject(XFILTER_FUNC_TYPE filter_type,
											   filterFUNC* filter)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetFilterByTypeProject)

    XSTATUS stat = X_OK;
    int indx = 0;

    *filter = XNULL;

	while(project_appfunc_filters[indx].filter_type != E_XFILTER_NONE){

		if(project_appfunc_filters[indx].filter_type == filter_type){
			*filter = project_appfunc_filters[indx].filter_func;
			break;
		}
		indx++;
	}

	/* if didn't find filter function- error */
	if((filter_type != E_XFILTER_NONE) && (*filter == XNULL )){
		stat = E_APPFUNC_INVALID_PARAMS;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_GetTypeByFilterProject(filterFUNC filter,
												XFILTER_FUNC_TYPE* filter_type)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetTypeByFilterProject)

    XSTATUS stat = X_OK;
    int indx = 0;

    *filter_type = E_XFILTER_NONE;

	while(project_appfunc_filters[indx].filter_func != XNULL){

		if(project_appfunc_filters[indx].filter_func == filter){
			*filter_type = project_appfunc_filters[indx].filter_type;
			break;
		}
		indx++;
	}

	/* if didn't find filter type- error */
	if((filter != XNULL) && (*filter_type == E_XFILTER_NONE )){
			stat = E_APPFUNC_INVALID_PARAMS;
	}

	return stat;
}
PRVFUNC XSTATUS APPFUNC_GetSqliteSortByTypeProject(XSORT_FUNC_TYPE sort_type,
											 SqlitesortFUNC *sort)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetSortByTypeProject)

    XSTATUS stat = X_OK;
	int indx = 0;

    *sort = XNULL;

	while(project_Sqliteappfunc_sorts[indx].sort_type != E_XSORT_NONE){

		if(project_Sqliteappfunc_sorts[indx].sort_type == sort_type){
			*sort = project_Sqliteappfunc_sorts[indx].sort_func;
			break;
		}
		indx++;
	}

	/* if didn't find sort function- error */
	if((sort_type != E_XSORT_NONE) && (*sort == XNULL )){
		stat = E_APPFUNC_INVALID_PARAMS;
	}

	return stat;
}

PRVFUNC XSTATUS APPFUNC_GetSortByTypeProject(XSORT_FUNC_TYPE sort_type,
											 sortFUNC *sort)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetSortByTypeProject)

    XSTATUS stat = X_OK;
	int indx = 0;

    *sort = XNULL;

	while(project_appfunc_sorts[indx].sort_type != E_XSORT_NONE){

		if(project_appfunc_sorts[indx].sort_type == sort_type){
			*sort = project_appfunc_sorts[indx].sort_func;
			break;
		}
		indx++;
	}

	/* if didn't find sort function- error */
	if((sort_type != E_XSORT_NONE) && (*sort == XNULL )){
		stat = E_APPFUNC_INVALID_PARAMS;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_GetTypeBySortProject(sortFUNC sort,
											   XSORT_FUNC_TYPE* sort_type)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetTypeBySortProject)

    XSTATUS stat = X_OK;
	int indx = 0;

    *sort_type = E_XSORT_NONE;

	while(project_appfunc_sorts[indx].sort_func != XNULL){

		if(project_appfunc_sorts[indx].sort_func == sort){
			*sort_type = project_appfunc_sorts[indx].sort_type;
			break;
		}
		indx++;
	}

	/* if didn't find sort type- error */
	if((sort != XNULL) && (*sort_type == E_XSORT_NONE )){
			stat = E_APPFUNC_INVALID_PARAMS;
    }

    return stat;
}


PRVFUNC XLONG APPFUNC_SqlitesortTimeInternal (XUCHAR* sortQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortTimeInternal)
	//myprintf("In APPFUNC_SqlitesortTimeInternal\n");
	strcat((char*)sortQ," case when  IS_IP_PRG_AST=1 then BKNG_TM else ST_TM end,LGC_CHN ,ROW_ID");

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortTimeInternal ( XCATHANDLE cat_handle,
										XPROGHANDLE progHandle1,
										XPROGHANDLE progHandle2,
										XCATALOG_PROP time_prop)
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
	XDEBUG_DEFINE_FUNC(APPFUNC_sortTimeInternal)

		XTIME	time1 = XTIME_NULL;				/*start time*/
	XTIME	time2 = XTIME_NULL;				/*start time*/
	XPROGRAM_ID	progId1 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
	XPROGRAM_ID	progId2 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
	XSTATUS stat1, stat2 ;
	XUSHORT lg_id1, lg_id2 ;
	XCATALOG_PROP time_prop1,time_prop2; /* time property to sort with, for each program */
	XBOOL isIPprog1,isIPprog2; /* IP program */
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/



	cat_lock_stat = XCATALOG_Lock (cat_handle);

	stat1 = XINFO_Read_Prop_Num (cat_handle,
			progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
	stat2 = XINFO_Read_Prop_Num (cat_handle,
			progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

	XDEBUG_ASSERT ((!stat1) && (!stat2));

	if (progId1 == progId2) /*same program*/
	{
		if (cat_lock_stat == X_OK)
			cat_lock_stat = XCATALOG_Unlock (cat_handle);
		return 0;
	}

	/* For IP items, need to compare by booking_time property */
	/* find sort prop_time for prog1*/
	stat1 = XINFO_Read_Prop_Bool(cat_handle,
			progHandle1, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIPprog1);

	if(isIPprog1 == XTRUE){
		time_prop1 = E_XCATALOG_PROP_BOOKING_TIME;
	}
	else{
		time_prop1 = time_prop;
	}

	/* find sort prop_time for prog2 */
	stat2 = XINFO_Read_Prop_Bool(cat_handle,
			progHandle2, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIPprog2);

	if(isIPprog2 == XTRUE){
		time_prop2 = E_XCATALOG_PROP_BOOKING_TIME;
	}
	else{
		time_prop2 = time_prop;
	}

	/*compare according to scheduled time*/
	stat1 = XINFO_Read_Prop_Num(cat_handle,
			progHandle1, time_prop1, &(time1.time));
	stat2 = XINFO_Read_Prop_Num(cat_handle,
			progHandle2, time_prop2, &(time2.time));

	XDEBUG_ASSERT ((!stat1) && (!stat2));

	/* Now ,I'm sure both times acquired normally : */
	/* return the right order if no equality */
	if (TDATE_Compare (time1, time2) != 0)
	{
		if (cat_lock_stat == X_OK)
			cat_lock_stat = XCATALOG_Unlock (cat_handle);
		return TDATE_Compare (time1, time2);
	}

	/*Start time is equal -> compare logical_chnnel_id*/
	stat1 = XINFO_Read_Prop_Num(cat_handle,
			progHandle1, E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)(&lg_id1));
	stat2 = XINFO_Read_Prop_Num(cat_handle,
			progHandle2, E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)(&lg_id2));

	XDEBUG_ASSERT ((!stat1) && (!stat2));

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);

	/* can't be that start time and logical id are equal */
	if (lg_id2 < lg_id1) {
		return 1;
	}
	else if (lg_id2 > lg_id1) {
		return -1;
	}
	/* If we got here this means it's the same event with different entries,
	   so we sort by program id, unless we get a different requirement. */
	if (progId1 < progId2) {
		return -1;
	}
	else if (progId1 > progId2) {
		return 1;
	}
	return 0;

}

PRVFUNC XLONG APPFUNC_SqlitesortTime (char* sortQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitesortTime)


	//myprintf("In APPFUNC_SqlitesortTime\n");
	strcat(sortQ,"case when IS_IP_PRG_AST=1 then BKNG_TM else ST_TM end,LGC_CHN ,ROW_ID");
	return X_OK;


}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortTime ( XCATHANDLE cat_handle,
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

    XDEBUG_DEFINE_FUNC(APPFUNC_sortTime)

	return APPFUNC_sortTimeInternal(cat_handle, progHandle1, progHandle2, E_XCATALOG_PROP_START_TIME);
}

PRVFUNC XLONG APPFUNC_SqlitesortSignupHandle (char* sortQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitesortSignupHandle)

	strcat(sortQ,"SGP_HDL_ID,ROW_ID");

	return X_OK;



}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortSignupHandle ( XCATHANDLE cat_handle,
								XPROGHANDLE progHandle1,
								XPROGHANDLE progHandle2)
/*!<
  \Description: Signup handle sort used by the EPG when displaying SL programs
				to the user.
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(APPFUNC_sortSignupHandle)

		XULONG signup_id1 = 0;				/*signup handle id*/
	XULONG signup_id2 = 0;				/*signup handle id*/
	XPROGRAM_ID	progId1 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
	XPROGRAM_ID	progId2 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
	XSTATUS stat1, stat2 ;

	stat1 = XCATALOG_GetPropNumber (cat_handle,
			progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
	stat2 = XCATALOG_GetPropNumber (cat_handle,
			progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

	XDEBUG_ASSERT ((!stat1) && (!stat2));

	if (progId1 == progId2) /*same program*/
		return 0;

	stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1,
			E_XCATALOG_PROP_SIGNUP_HANDLE_ID, (XULONG *) &signup_id1);
	stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2,
			E_XCATALOG_PROP_SIGNUP_HANDLE_ID, (XULONG *) &signup_id2);

	XDEBUG_ASSERT ((!stat1) && (!stat2));

	if (signup_id1 < signup_id2) {
		return -1;
	}
	else if (signup_id1 > signup_id2) {
		return 1;
	}

	if (progId1 < progId2) {
		return -1;
	}
	else if (progId1 > progId2) {
		return 1;
	}
	return 0;

}

PRVFUNC XLONG APPFUNC_SqlitesortViewedAZ  (char* sortQ)
{


	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitesortViewedAZ)

	char subQuery[MAX_FILTER_SORT_QUERY_LEN] = "\0";
	strcat((char*)sortQ,"IS_VWD desc ,");
	APPFUNC_SqlitesortAlphabetically(subQuery);
	strcat((char*)sortQ,(char*)subQuery);



	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortViewedAZ  ( XCATHANDLE cat_handle,
								      XPROGHANDLE progHandle1,
								      XPROGHANDLE progHandle2)
/*!<
  \Description: Sort used by the EPG when to list the programs viewed first and not viewed next.

		Sort order:
			viewed before non viewed
			A to Z program name

  \Parameters:
      \- cat_handle : The catalog handle to use
      \- progHandle1 : program 1 handle to sort
      \- progHandle2 : program 2 handle to sort
  \Returns:
\*---------------------------------------------------------------------------*/
{

    	XDEBUG_DEFINE_FUNC(APPFUNC_sortViewedAZ)

        XBOOL is_viewed1 = XFALSE, is_viewed2 = XFALSE;
    	XSTATUS stat1, stat2 ;
    	XLONG result = 0;


	stat1 = XCATALOG_GetPropBool(cat_handle, progHandle1, E_XCATALOG_PROP_VIEWED, &is_viewed1);
	stat2 = XCATALOG_GetPropBool(cat_handle, progHandle2, E_XCATALOG_PROP_VIEWED, &is_viewed2);

	/* Include the '&& <N>' to identify the string from debug printouts */
    /* TBD - need an enum for this purpose */
    XDEBUG_ASSERT ((!stat2) && (!stat1) && 3);

	if ((is_viewed1 == XFALSE) && (is_viewed2 == XTRUE)) {
		return 1;
	}

    if ((is_viewed1 == XTRUE) && (is_viewed2 == XFALSE)) {
		return -1;
	}

    /* if both are viewed\non-viewed - sort alphabetically */
    result = APPFUNC_sortAlphabetically(cat_handle, progHandle1, progHandle2);

    return result;
}

PRVFUNC XLONG APPFUNC_SqlitesortUnViewedAZ  (char* sortQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitesortUnViewedAZ)
	//char sortQuery[MAX_FILTER_SORT_QUERY_LEN];
	char subQuery[MAX_FILTER_SORT_QUERY_LEN];
	//memset(sortQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);
	memset(subQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);
	strcpy((char*)sortQ," IS_VWD,");
	APPFUNC_SqlitesortAlphabetically(subQuery);
	strcat((char*)sortQ,(char*)subQuery);
	//strcat(sortQ,sortQuery);
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortUnViewedAZ  ( XCATHANDLE cat_handle,
								        XPROGHANDLE progHandle1,
								        XPROGHANDLE progHandle2)
/*!<
  \Description: Sort used by the EPG when to list the programs not viewed first and viewed next.

		Sort order:
			non viewed before viewed
			A to Z program name

  \Parameters:
      \- cat_handle : The catalog handle to use
      \- progHandle1 : program 1 handle to sort
      \- progHandle2 : program 2 handle to sort
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_sortUnViewedAZ)

	XBOOL is_viewed1 = XFALSE, is_viewed2 = XFALSE;
    XSTATUS stat1, stat2 ;
	XLONG result = 0;


	stat1 = XCATALOG_GetPropBool(cat_handle, progHandle1, E_XCATALOG_PROP_VIEWED, &is_viewed1);
	stat2 = XCATALOG_GetPropBool(cat_handle, progHandle2, E_XCATALOG_PROP_VIEWED, &is_viewed2);

    /* Include the '&& <N>' to identify the string from debug printouts */
    /* TBD - need an enum for this purpose */
	XDEBUG_ASSERT ((!stat2) && (!stat1) && 3);

	if ((is_viewed1 == XFALSE) && (is_viewed2 == XTRUE)) {
		return -1;
	}
	if ((is_viewed1 == XTRUE) && (is_viewed2 == XFALSE)) {
		return 1;
	}

     /* if both are viewed\non-viewed - sort alphabetically */
	result = APPFUNC_sortAlphabetically(cat_handle, progHandle1, progHandle2);

    return result;
}


/* TODO Move this function to the right place */
PUBFUNC int Sqlite_sortTimeInternal(void *foo, int len, void * data1, int len2, void *data2)
{
	XDEBUG_DEFINE_FUNC(Sqlite_sortTimeInternal)
		XTIME date_time1= {0,0};
	XTIME date_time2= {0,0};
	int ret_duration = 0;
	//myprintf("Inside Sqlite_sortTimeInternal collation function\n");
	memcpy((char*)&date_time1,(char*)data1,len);
	memcpy((char*)&date_time2,(char*)data2,len2);

	/* make sure this function doesn't get garbage. we assume times above max duration
	   are invalid since we won't have them before the year 2038 */
	ret_duration= TDATE_Compare(date_time1,date_time2);
	return (ret_duration);
}




PUBFUNC int Sqlite_sortEventNameAlpbhabetical(void *foo, int len, void * data1, int len2, void *data2)
{
	XDEBUG_DEFINE_FUNC(Sqlite_sortEventNameAlpbhabetical)
		int	compare = 0 /* the compare results */;
	int	i = 0;
	XUCHAR	name1[MW_MAX_EVENT_NAME + 1], name2[MW_MAX_EVENT_NAME + 1];	/* programs names */
	int subStringStartIndex1 = 0;
	int subStringStartIndex2 = 0;
	int subStringLen1 = 0;
	int subStringLen2 = 0;

	memcpy((char*)name1,(char*)data1,len);
	memcpy((char*)name2,(char*)data2,len2);



	if ((name1[0] != X_DVB_UNICODE_CONTROL_CHAR) &&
			(name2[0] != X_DVB_UNICODE_CONTROL_CHAR))
	{
		/* get the event name sub-string that we need to sort by */
		APPFUNC_GetDvbSortSubStringBoundaries(name1, sizeof(name1),
				&subStringStartIndex1, &subStringLen1);

		APPFUNC_GetDvbSortSubStringBoundaries(name2, sizeof(name2),
				&subStringStartIndex2, &subStringLen2);
		if ((subStringLen1 < 1) && (subStringLen2 >= 1)) /* check if the sub-string is empty */
			return -1;

		if ((subStringLen2 < 1) && (subStringLen1 >= 1)) /* check if the sub-string is empty */
			return 1;

		for (i = subStringStartIndex1 ; i< subStringStartIndex1 + subStringLen1 ; i++)
			if (islower(name1[i]))
				name1[i] = (XUCHAR)toupper(name1[i]); /* convert to uppercase */

		for (i = subStringStartIndex2 ; i< subStringStartIndex2 + subStringLen2 ; i++)
			if (islower(name2[i]))
				name2[i] = (XUCHAR)toupper(name2[i]); /* convert to uppercase */

		/* put '\0' at the end of the sub-strings (for strcmp to work right) */
		name1[subStringStartIndex1 + subStringLen1] = '\0';
		name2[subStringStartIndex2 + subStringLen2] = '\0';

	} /* end if X_DVB_UNICODE_CONTROL_CHAR */

	if ((name1[0] != X_DVB_UNICODE_CONTROL_CHAR) &&
			(name2[0] != X_DVB_UNICODE_CONTROL_CHAR))
	{
		compare = strcmp((char *) &(name1[subStringStartIndex1]), (char *) &(name2[subStringStartIndex2]));
	}


	else if ((name1[0] == X_DVB_UNICODE_CONTROL_CHAR) &&	   /* Both UNICODE */
		     (name2[0] == X_DVB_UNICODE_CONTROL_CHAR))
	{

				return 0;
                //compare =  ASCIIKoreanUNIcodeCharSort(name1, name2);
	}
	                       /*Only one is UNICODE*/
	else
	{
		if (name1[0] == X_DVB_UNICODE_CONTROL_CHAR)		  /* then name2 is ascii (lower)*/
		{
		   		compare = -1;
		}
		else
		{												  /* then name1 is ascii (lower)*/
		   		compare = 1;
		}

		/*XDEBUG_ERR1_3("UNICODE - ASCII compare: = name1 %x name2 0x%x return %d",name1[0], name2[0], compare  );*/

	}


		//compare = APPFUNC_sortKoreanAlphabetically(cat_handle, prog_handle1, prog_handle2);


	if (compare < 0)
		return -1;
	if (compare > 0)
		return 1;


	return 0;
	/* make sure this function doesn't get garbage. we assume times above max duration
	   are invalid since we won't have them before the year 2038 */
}

PRVFUNC XLONG APPFUNC_SqlitesortAlphabetically(char* sortQ)
{
	/*order by
	  man_rec ,case when man_rec =1 then st_Tm end,
	  ev_name ,
	  viewed desc , case when viewed =1 then st_Tm end,
	  ev_status in (7,8,5,4,6),case when ev_status in (7,8,5,4,6) then st_Tm end,
	  ev_status in (2,9),case when ev_status in (2,9) then st_Tm end;
	 */
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitesortAlphabetically)


	strcat(sortQ,"IS_MAN_REC,case when IS_MAN_REC=1 then ST_TM end,EV_NAME collate AlpbhabetCmp,"
				 " (IS_IP_PRG_AST=0 AND CFN_MKD_DLTD=0 AND IS_DELETED=0 AND SHOW_ITEM=1 AND PLN_FLGS&16 !=0 AND IS_VWD=1 AND HSTRY_ST IN (4,0,1)) desc,"
				 " case when (IS_IP_PRG_AST=0 AND CFN_MKD_DLTD=0 AND IS_DELETED=0 AND SHOW_ITEM=1 AND PLN_FLGS&16 !=0 AND IS_VWD=1 AND HSTRY_ST IN (4,0,1)) then ST_TM end,"
				 " (IS_IP_PRG_AST=0 AND SHOW_ITEM=1 AND IS_DELETED=0 AND HSTRY_ST IN (4,0,1) AND EV_STS IN (7,8,5,4,6) AND CFN_MKD_DLTD=0 AND PLN_FLGS&16 !=0) desc,"
		  	     " case when (IS_IP_PRG_AST=0 AND SHOW_ITEM=1 AND IS_DELETED=0 AND HSTRY_ST IN (4,0,1) AND EV_STS IN (7,8,5,4,6) AND CFN_MKD_DLTD=0 AND PLN_FLGS&16 !=0)then ST_TM end,"
				 "(IS_IP_PRG_AST=0 AND CFN_MKD_DLTD=0 AND SHOW_ITEM=1 AND IS_DELETED=0 AND IS_DSAPRD=0 AND HSTRY_ST IN (4,0,1) AND EV_STS IN (2,9)) desc,"
				 " case when (IS_IP_PRG_AST=0 AND CFN_MKD_DLTD=0 AND SHOW_ITEM=1 AND IS_DELETED=0 AND IS_DSAPRD=0 AND HSTRY_ST IN (4,0,1) AND EV_STS IN (2,9)) then ST_TM end");

	return X_OK;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortAlphabetically( XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle1,
										 XPROGHANDLE prog_handle2)
/*!<
  \Description: Sort the list alphabetically first and in the case of equal
				names - according to the status
  \Parameters:
      \- cat_handle :
      \- prog_handle1 :
      \- prog_handle2 :
  \Returns: -1, 0, or 1 if the first program is less then, equal, or greater
			then second
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_sortAlphabetically)

    XSTATUS	stat1, stat2;
    XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL, progId2 = XPROGRAM_ID_ILLEGAL;
    XUCHAR	name1[MW_MAX_EVENT_NAME + 1], name2[MW_MAX_EVENT_NAME + 1];	/* programs names */
	int subStringStartIndex1 = 0;
	int subStringStartIndex2 = 0;
	int subStringLen1 = 0;
	int subStringLen2 = 0;
    XBOOL	is_state_active1 = XFALSE, is_state_active2 = XFALSE; /* to indicate if we are in the specified state */
    int	compare = 0 /* the compare results */;
    int	i = 0;
    X_EXT_FLAGS ext_flags1, ext_flags2;

    stat1 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    if (progId1 == progId2) /*same program*/
        return 0;


    /* check if any program is manual recording */

    stat1 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle1, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags1);
    stat2 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle2, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    if (EXT_FLAGS_IS_MANUAL_REC(ext_flags1)) {
        if (EXT_FLAGS_IS_MANUAL_REC(ext_flags2))	/* both are manual recording */
            return APPFUNC_sortTime(cat_handle, prog_handle1, prog_handle2);	/* compare time */
        else
            return 1;	/* only first is manual recording */
    }
    else if (EXT_FLAGS_IS_MANUAL_REC(ext_flags2))	/* only second is manual recording */
        return -1;


    /* check if name is initialized */

    stat1 = XINFO_Is_Initialized(cat_handle, prog_handle1, E_XCATALOG_PROP_EVENT_NAME,
		&is_state_active1);
    stat2 = XINFO_Is_Initialized(cat_handle, prog_handle2, E_XCATALOG_PROP_EVENT_NAME,
		&is_state_active2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    if (! is_state_active1) {
        if (! is_state_active2)	/* both are not initialized */
            return APPFUNC_sortTime(cat_handle, prog_handle1, prog_handle2);/* compare time */
        else
            return -1; /* only the first was not initialized */
    }
    else if (! is_state_active2)	/* only the second was not initialized */
        return 1;


    /* check name alphabeticall order */
    stat1 = XCATALOG_GetPropString (cat_handle,
		prog_handle1, E_XCATALOG_PROP_EVENT_NAME, name1);
    stat2 = XCATALOG_GetPropString (cat_handle,
		prog_handle2, E_XCATALOG_PROP_EVENT_NAME, name2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;
	if ((name1[0] != X_DVB_UNICODE_CONTROL_CHAR) &&
			(name2[0] != X_DVB_UNICODE_CONTROL_CHAR))
	{
		/* get the event name sub-string that we need to sort by */
		APPFUNC_GetDvbSortSubStringBoundaries(name1, sizeof(name1),
			&subStringStartIndex1, &subStringLen1);

		APPFUNC_GetDvbSortSubStringBoundaries(name2, sizeof(name2),
			&subStringStartIndex2, &subStringLen2);
		if ((subStringLen1 < 1) && (subStringLen2 >= 1)) /* check if the sub-string is empty */
			return -1;

		if ((subStringLen2 < 1) && (subStringLen1 >= 1)) /* check if the sub-string is empty */
			return 1;

		for (i = subStringStartIndex1 ; i< subStringStartIndex1 + subStringLen1 ; i++)
			if (islower(name1[i]))
				name1[i] = (XUCHAR)toupper(name1[i]); /* convert to uppercase */

		for (i = subStringStartIndex2 ; i< subStringStartIndex2 + subStringLen2 ; i++)
			if (islower(name2[i]))
				name2[i] = (XUCHAR)toupper(name2[i]); /* convert to uppercase */

    	/* put '\0' at the end of the sub-strings (for strcmp to work right) */
		name1[subStringStartIndex1 + subStringLen1] = '\0';
		name2[subStringStartIndex2 + subStringLen2] = '\0';

	} /* end if X_DVB_UNICODE_CONTROL_CHAR */

	if ((name1[0] != X_DVB_UNICODE_CONTROL_CHAR) &&
		(name2[0] != X_DVB_UNICODE_CONTROL_CHAR))
	{
    	compare = strcmp((char *) &(name1[subStringStartIndex1]), (char *) &(name2[subStringStartIndex2]));
	}
	else
	{
		compare = APPFUNC_sortKoreanAlphabetically(cat_handle, prog_handle1, prog_handle2);
	}

    if (compare < 0)
        return -1;
    if (compare > 0)
        return 1;

    /* compare == 0 - same name - sort by viewed, recorded, booked :*/
    /* check if any program was viewed */
    is_state_active1 = APPFUNC_filterViewed(cat_handle, prog_handle1);
    is_state_active2 = APPFUNC_filterViewed(cat_handle, prog_handle2);
    if (is_state_active1) {
        if (is_state_active2)	/* both are viewed */
            return APPFUNC_sortTime(cat_handle, prog_handle1, prog_handle2);/* compare time */
        else	/* only the first was viewed */
            return -1;
    }
    else if (is_state_active2) /* only the second was viewed */
        return 1;

    /* check if any program was recorded */
    is_state_active1 = APPFUNC_filterRecorded(cat_handle, prog_handle1);
    is_state_active2 = APPFUNC_filterRecorded(cat_handle, prog_handle2);
    if (is_state_active1) {
        if (is_state_active2)	/* both are recorded */
            return APPFUNC_sortTime(cat_handle, prog_handle1, prog_handle2);/* compare time */
        else	/* only the first was recorded */
            return -1;
    }
    else if (is_state_active2)	/* only the second was recorded */
        return 1;

    /* check if any program was booked */
    is_state_active1 = APPFUNC_filterBooked (cat_handle, prog_handle1);
    is_state_active2 = APPFUNC_filterBooked(cat_handle, prog_handle2);
    if (is_state_active1) {
        if (is_state_active2)	/* both are booked */
            return APPFUNC_sortTime(cat_handle, prog_handle1, prog_handle2);/* compare time */
        else	/* only the first was booked */
            return -1;
    }
    else if (is_state_active2)	/* only the second was booked */
        return 1;

    return 0;
}

PRVFUNC XLONG APPFUNC_SqlitesortExpirationTime(char* sortQ)
{
/*select * from alphabet order by   exp_time =0,exp_time asc,
                       man_rec ,case when man_rec =1 then st_Tm end,
                       ev_name ,
                       viewed desc , case when viewed =1 then st_Tm end,
                       ev_status in (7,8,5,4,6),case when ev_status in (7,8,5,4,6) then st_Tm end,
                       ev_status in (2,9),case when ev_status in (2,9) then st_Tm end;



 */
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitesortExpirationTime)

	char sortQuery[MAX_FILTER_SORT_QUERY_LEN];
	char subQuery[MAX_FILTER_SORT_QUERY_LEN];
	memset(subQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);
	memset(sortQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);
	strcpy((char*)sortQuery," EXP_TM=0,EXP_TM asc,");
	APPFUNC_SqlitesortAlphabetically(subQuery);
	strcat((char*)sortQuery,(char*)subQuery);

	strcat(sortQ,sortQuery);
	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortExpirationTime(XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle1,
								  XPROGHANDLE prog_handle2)
{

/*!<
  \Description: Sort based on the expiration time of the event, with the earliest to expire appearing first
  				and the events that don't expire coming at last.
                If expiry time is equal then sort based on the event name.
  \Parameters:
      \- cat_handle    : The catalog handle to use
      \- progHandle1 : program 1 handle to sort
      \- progHandle2 : program 2 handle to sort
  \Returns: -1, 0, or 1 if the first program is less then, equal, or greater than the second.

  \*---------------------------------------------------------------------------*/


    XDEBUG_DEFINE_FUNC(APPFUNC_sortExpirationTime)

	XULONG exp_time_1 = 0;				            /*expiry time - prog1*/
    XULONG exp_time_2 = 0;				            /*expiry time - prog2*/
	XPROGRAM_ID	progId1 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
    XPROGRAM_ID	progId2 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
    XSTATUS stat1, stat2 ;

    stat1 = XCATALOG_GetPropNumber (cat_handle,
		prog_handle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber (cat_handle,
		prog_handle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (progId1 == progId2) /*same program*/
        return 0;

	stat1 = XCATALOG_GetPropNumber(cat_handle, prog_handle1,
		E_XCATALOG_PROP_EXPIRATION_TIME, (XULONG *) &exp_time_1);
	stat2 = XCATALOG_GetPropNumber(cat_handle, prog_handle2,
		E_XCATALOG_PROP_EXPIRATION_TIME, (XULONG *) &exp_time_2);

	XDEBUG_ASSERT ((!stat1) && (!stat2));


	/* event1 has no expiry time, but event2 has expiry time -> event1 should appear later than event2 */
	if((exp_time_1 == XCATALOG_EXP_DATE_DEFAULT) && (exp_time_2 != XCATALOG_EXP_DATE_DEFAULT))
	{
        return 1;
	}

    /* event2 has no expiry time, but event1 has expiry time */
	if((exp_time_2 == XCATALOG_EXP_DATE_DEFAULT) && (exp_time_1 != XCATALOG_EXP_DATE_DEFAULT))
	{
		return -1;
	}

	if (exp_time_1< exp_time_2)
	{
			return -1;
	}
	else if (exp_time_1> exp_time_2)
	{
			return 1;
	}
	else
	{
		/* both  have equal expiry time (includes the case of: no expiry time (expiry time == zero)),
		   sort based on event name, then by viewed, recorded, booked and then by event_start_time and by program_id */
		return APPFUNC_sortAlphabetically(cat_handle, prog_handle1,prog_handle2);
	}

}

PRVFUNC XLONG APPFUNC_SqlitesortDownloadedFirst(char* sortQ)
{

	/*   select *   from sort order by  book_stat = 5 , case  when book_stat!=5  then time end desc
	     ,imp_exp != 5,case  when book_stat = 5 and imp_exp =5 then time  end desc
	     ,case when book_stat = 5 and imp_exp!=5 then time end  desc,time desc; */

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitesortDownloadedFirst)

#if 0
	char sortQuery[]= "\
					(case when   DNL_BK_ST=5 and  IE_ST_CNT !=5 then  1  else 0 end ),\
    				 case when  DNL_BK_ST=5 and  IE_ST_CNT !=5 then\
					 	(case\
							when  IS_IP_PRG_AST=1 then   BKNG_TM\
							else  ST_TM  end )\
						end desc,\
				 	case when  DNL_BK_ST=5 and  IE_ST_CNT !=5 then LGC_CHN end,\
					(case when   DNL_BK_ST=5 and  IE_ST_CNT =5 then  1  else 0 end ),\
					case when  DNL_BK_ST=5 and  IE_ST_CNT =5 then\
					(case\
						when  IS_IP_PRG_AST=1 then   BKNG_TM\
						else  ST_TM  end)\
					 end desc,\
					case when  DNL_BK_ST=5 and  IE_ST_CNT =5 then LGC_CHN end,\
					case when  IS_IP_PRG_AST=1 then   BKNG_TM\
															else  ST_TM  end desc\
					,LGC_CHN ";

		#endif

	//memcpy(sortQ,sortQuery,strlen((char*)sortQuery));

	strcat(sortQ,"(case when DNL_BK_ST=5 and IE_ST_CNT !=5 then 1 else 0 end ),"
				  " case when DNL_BK_ST=5 and IE_ST_CNT !=5 then "
				  " (case when IS_IP_PRG_AST=1 then  BKNG_TM else ST_TM end ) end desc,"
				  " case when DNL_BK_ST=5 and IE_ST_CNT !=5 then LGC_CHN end,"
				  " (case when DNL_BK_ST=5 and IE_ST_CNT =5 then 1 else 0 end),"
				  " case when DNL_BK_ST=5 and IE_ST_CNT =5 then "
				  " (case when IS_IP_PRG_AST=1 then  BKNG_TM else ST_TM end) end desc,"
				  " case when DNL_BK_ST=5 and  IE_ST_CNT =5 then LGC_CHN end,"
				  " case when IS_IP_PRG_AST=1 then BKNG_TM else ST_TM end desc,LGC_CHN");

	return X_OK;

}


/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortDownloadedFirst(XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2)
/*!<
  \Description: Sort so that failed PDL assets are at the end of the list and downloaded items are before the
			 failed assets. Other entries are sorted by start time (broadcast) or booking time(PDL).
			 Latest items appear first in the list. When times are equal logical channel IDs are considered.
			 Higher LCN appears first. Implemented for the DBS PDL CR 317.
  \Parameters:
      \- cat_handle    : The catalog handle to use
      \- progHandle1 : program 1 handle to sort
      \- progHandle2 : program 2 handle to sort
  \Returns: -1, 0, or 1 if the first program is less than, equal, or greater than the second.
  \*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_sortDownloadedFirst)
	XPROGRAM_ID	progId1 = XPROGRAM_ID_ILLEGAL;		/*program_1's id*/
    XPROGRAM_ID	progId2 = XPROGRAM_ID_ILLEGAL;		/*program_2's id*/
    XSTATUS stat1, stat2 ;
	XBOOL is_pdl_failed1 = XFALSE;
	XBOOL is_pdl_failed2 = XFALSE;
	XBOOL is_fully_downloaded1 = XFALSE;
	XBOOL is_fully_downloaded2 = XFALSE;
	XULONG download_stat1 = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	XULONG download_stat2 = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	XUCHAR impexp_cont_stat1 = E_IMPEXP_CONT_STATE_LAST;
	XUCHAR impexp_cont_stat2 = E_IMPEXP_CONT_STATE_LAST;

    stat1 = XCATALOG_GetPropNumber (cat_handle,
		progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber (cat_handle,
		progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (progId1 == progId2) /*same program*/
        return 0;

	stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, (XULONG *) &download_stat1);

	stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, (XULONG *) &download_stat2);

	XDEBUG_ASSERT ((!stat1) && (!stat2));

	/* find out whether asset 1 is downloaded or failed PDL */
	if(E_XDOWNLOAD_BOOKING_STATUS_ENDED == download_stat1)
	{
		stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1, E_XCATALOG_PROP_IMPEXP_STATE_CONT, (XULONG *) &impexp_cont_stat1);
		if(E_IMPEXP_CONT_STATE_IMPORT_COMPLETE == impexp_cont_stat1)
		{
			is_fully_downloaded1 = XTRUE;
		}
		else
		{
			is_pdl_failed1 = XTRUE;
		}
	}

	/* find out whether asset 2 is downloaded or failed PDL */
	if(E_XDOWNLOAD_BOOKING_STATUS_ENDED == download_stat2)
	{
		stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2, E_XCATALOG_PROP_IMPEXP_STATE_CONT, (XULONG *) &impexp_cont_stat2);
		if(E_IMPEXP_CONT_STATE_IMPORT_COMPLETE == impexp_cont_stat2)
		{
			is_fully_downloaded2 = XTRUE;
		}
		else
		{
			is_pdl_failed2 = XTRUE;
		}
	}
	XDEBUG_ASSERT ((!stat1) && (!stat2));

	/* both failed PDL compare by booking time - latest failed item should come first in the list*/
	if ((XTRUE == is_pdl_failed1)&&(XTRUE == is_pdl_failed2))
	{
		return APPFUNC_sortTimeReverse(cat_handle, progHandle1, progHandle2);
	}

	/* 1 is failed, 2 is not downloaded - it means 1 > 2*/
	if ((XTRUE == is_pdl_failed1)&&(XFALSE == is_pdl_failed2))
	{
		return 1;
	}

	/* 1 is not failed, 2 is failed means 1 < 2*/
	if ((XFALSE == is_pdl_failed1)&&(XTRUE == is_pdl_failed2))
	{
		return -1;
	}

	/* both are fully downloaded - latest downloaded item should come first in the list */
	if ((XTRUE == is_fully_downloaded1)&&(XTRUE == is_fully_downloaded2))
	{
		return APPFUNC_sortTimeReverse(cat_handle, progHandle1, progHandle2);
	}

	/* 1 is downloaded, 2 is not a downloaded event which  means 1 > 2
		Here, 2 could be either downloading PDL or broadcast item.
	 	The case of 1 is downloaded and 2 is failed is already taken care of previously.
	 */

	if ((XTRUE == is_fully_downloaded1)&&(XFALSE == is_fully_downloaded2))
	{
		return 1;
	}

	/* 2 is downloaded, 1 is not a failed or downloaded event which means 1 < 2
		(1 could be downloading or broadcast)*/
	if ((XFALSE == is_fully_downloaded1)&&(XTRUE == is_fully_downloaded2))
	{
		return -1;
	}

	/* both are not in the downloaded or failed PDL group, therefore
	  * sort like E_XSORT_TIME_REVERSE for latest items first. This is the DBS PDL requirement*/
	return APPFUNC_sortTimeReverse(cat_handle, progHandle1, progHandle2);
}


PRVFUNC XLONG APPFUNC_SqlitesortTimeDownloadedByEndTime(char* sortQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitesortTimeDownloadedByEndTime)

	strcat(sortQ,"(Select case when IS_IP_PRG_AST=1 AND IE_ST_CNT=5 then END_TIME "
				  " else case when IS_IP_PRG_AST=1 then BKNG_TM else ST_TM end end as sort_time),"
				  " LGC_CHN,ROW_ID");

	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortTimeDownloadedByEndTime(XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2)
/*!<
  \Description: Like E_XSORT_TIME but uses end time for comparison of successfully downloaded
			PDL items. Implemented for DBS PDL CR 316.
  \Parameters:
      \- cat_handle    : The catalog handle to use
      \- progHandle1 : program 1 handle to sort
      \- progHandle2 : program 2 handle to sort
  \Returns: -1, 0, or 1 if the first program is less than, equal, or greater than the second.
  \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortTimeDownloadedByEndTime)

		XTIME	time1 = XTIME_NULL; 			/*start time*/
	XTIME	time2 = XTIME_NULL; 			/*start time*/
	XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
	XPROGRAM_ID progId2 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
	XSTATUS stat1, stat2 ;
	XUSHORT lg_id1, lg_id2 ;
	XCATALOG_PROP time_prop1 = XCATALOG_PROP_ILLEGAL; /* time property to sort with, for each program */
	XCATALOG_PROP time_prop2 = XCATALOG_PROP_ILLEGAL; /* time property to sort with, for each program */
	XBOOL isIPprog1,isIPprog2; /* IP program */
	XUCHAR content_stat1 = E_IMPEXP_CONT_STATE_LAST;
	XUCHAR content_stat2 = E_IMPEXP_CONT_STATE_LAST;

	stat1 = XCATALOG_GetPropNumber (cat_handle,
			progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
	stat2 = XCATALOG_GetPropNumber (cat_handle,
			progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

	XDEBUG_ASSERT ((!stat1) && (!stat2));
	if (progId1 == progId2) /*same program*/
		return 0;

	/* For fully downloaded IP items, need to compare by end_time property, and for other PDL
	   assets use booking time property, and use start time for the rest */

	/* find sort prop_time for prog1 */
	stat1 = XCATALOG_GetPropBool(cat_handle,
			progHandle1, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIPprog1);

	if(isIPprog1 == XTRUE){
		stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1, E_XCATALOG_PROP_IMPEXP_STATE_CONT, (XULONG *) &content_stat1);
		if (E_IMPEXP_CONT_STATE_IMPORT_COMPLETE == content_stat1)
		{
			time_prop1 = E_XCATALOG_PROP_END_TIME;
		}
		else
		{
			time_prop1 = E_XCATALOG_PROP_BOOKING_TIME;
		}
	}
	else{
		time_prop1 = E_XCATALOG_PROP_START_TIME;
	}

	/* find sort prop_time for prog2 */
	stat2 = XCATALOG_GetPropBool(cat_handle,
			progHandle2, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIPprog2);

	if(isIPprog2 == XTRUE){
		stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2, E_XCATALOG_PROP_IMPEXP_STATE_CONT, (XULONG *) &content_stat2);
		if (E_IMPEXP_CONT_STATE_IMPORT_COMPLETE == content_stat2)
		{
			time_prop2 = E_XCATALOG_PROP_END_TIME;
		}
		else
		{
			time_prop2 = E_XCATALOG_PROP_BOOKING_TIME;
		}
	}
	else{
		time_prop2 = E_XCATALOG_PROP_START_TIME;
	}

	XDEBUG_ASSERT ((!stat1) && (!stat2));

	/*read the value of selected time properties*/
	stat1 = XCATALOG_GetPropNumber(cat_handle,
			progHandle1, time_prop1, &(time1.time));
	stat2 = XCATALOG_GetPropNumber(cat_handle,
			progHandle2, time_prop2, &(time2.time));

	XDEBUG_ASSERT ((!stat1) && (!stat2));

	/* return the right order if no equality. Latest item should come first in the list*/
	if (TDATE_Compare (time1, time2) != 0)
		return TDATE_Compare (time1, time2);

	/* times are equal -> compare logical_chnnel_id*/
	stat1 = XCATALOG_GetPropNumber(cat_handle,
			progHandle1, E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)(&lg_id1));
	stat2 = XCATALOG_GetPropNumber(cat_handle,
			progHandle2, E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)(&lg_id2));

	XDEBUG_ASSERT ((!stat1) && (!stat2));

	/* can't be that start time and logical id are equal
	 * Events with higher logical channel should come first in the list*/
	if (lg_id2 < lg_id1) {
		return 1;
	}
	else if (lg_id2 > lg_id1) {
		return -1;
	}
	/* If we got here this means it's the same event with different entries,
	   so we sort by program id, unless we get a different requirement. */
	if (progId1 < progId2) {
		return -1;
	}
	else if (progId1 > progId2) {
		return 1;
	}
	return 0;
}

PRVFUNC XLONG APPFUNC_SqlitesortTimeDownloadedByDescendingEndTime(char* sortQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitesortTimeDownloadedByDescendingEndTime)

	strcat(sortQ,"(Select case when IS_IP_PRG_AST=1 AND IE_ST_CNT=5 then END_TIME "
			  " else case when IS_IP_PRG_AST=1 then BKNG_TM else ST_TM end end as sort_time)desc,"
			  " LGC_CHN,ROW_ID");

	return X_OK;
}


PRVFUNC XLONG APPFUNC_sortTimeDownloadedByDescendingEndTime(XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2)
/*!<
  \Description: Like E_XSORT_TIME but uses end time for comparison of successfully downloaded
			PDL items. Implemented for DBS PDL CR 316.
  \Parameters:
      \- cat_handle    : The catalog handle to use
      \- progHandle1 : program 1 handle to sort
      \- progHandle2 : program 2 handle to sort
  \Returns: -1, 0, or 1 if the first program is less than, equal, or greater than the second.
  \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortTimeDownloadedByEndTime)

	XTIME	time1 = XTIME_NULL; 			/*start time*/
	XTIME	time2 = XTIME_NULL; 			/*start time*/
	XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
	XPROGRAM_ID progId2 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
	XSTATUS stat1, stat2 ;
	XUSHORT lg_id1, lg_id2 ;
	XCATALOG_PROP time_prop1 = XCATALOG_PROP_ILLEGAL; /* time property to sort with, for each program */
	XCATALOG_PROP time_prop2 = XCATALOG_PROP_ILLEGAL; /* time property to sort with, for each program */
	XBOOL isIPprog1,isIPprog2; /* IP program */
	XUCHAR content_stat1 = E_IMPEXP_CONT_STATE_LAST;
	XUCHAR content_stat2 = E_IMPEXP_CONT_STATE_LAST;

	stat1 = XCATALOG_GetPropNumber (cat_handle,
		progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
	stat2 = XCATALOG_GetPropNumber (cat_handle,
		progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

	XDEBUG_ASSERT ((!stat1) && (!stat2));
		if (progId1 == progId2) /*same program*/
			return 0;

	/* For fully downloaded IP items, need to compare by end_time property, and for other PDL
		assets use booking time property, and use start time for the rest */

	/* find sort prop_time for prog1 */
	stat1 = XCATALOG_GetPropBool(cat_handle,
		progHandle1, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIPprog1);

	if(isIPprog1 == XTRUE){
		stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1, E_XCATALOG_PROP_IMPEXP_STATE_CONT, (XULONG *) &content_stat1);
		if (E_IMPEXP_CONT_STATE_IMPORT_COMPLETE == content_stat1)
		{
			time_prop1 = E_XCATALOG_PROP_END_TIME;
		}
		else
		{
			time_prop1 = E_XCATALOG_PROP_BOOKING_TIME;
		}
	}
	else{
		time_prop1 = E_XCATALOG_PROP_START_TIME;
	}

	/* find sort prop_time for prog2 */
	stat2 = XCATALOG_GetPropBool(cat_handle,
		progHandle2, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIPprog2);

	if(isIPprog2 == XTRUE){
		stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2, E_XCATALOG_PROP_IMPEXP_STATE_CONT, (XULONG *) &content_stat2);
		if (E_IMPEXP_CONT_STATE_IMPORT_COMPLETE == content_stat2)
		{
			time_prop2 = E_XCATALOG_PROP_END_TIME;
		}
		else
		{
			time_prop2 = E_XCATALOG_PROP_BOOKING_TIME;
		}
	}
	else{
		time_prop2 = E_XCATALOG_PROP_START_TIME;
	}

	XDEBUG_ASSERT ((!stat1) && (!stat2));

	/*read the value of selected time properties*/
	stat1 = XCATALOG_GetPropNumber(cat_handle,
		progHandle1, time_prop1, &(time1.time));
	stat2 = XCATALOG_GetPropNumber(cat_handle,
		progHandle2, time_prop2, &(time2.time));

	XDEBUG_ASSERT ((!stat1) && (!stat2));

	/* return the right order if no equality. Latest item should come first in the list*/
	if (TDATE_Compare (time1, time2) != 0)
		return ( (-1) * TDATE_Compare (time1, time2));/*CQ1278856 puts the latest item on top of the list*/

	/* times are equal -> compare logical_chnnel_id*/
	stat1 = XCATALOG_GetPropNumber(cat_handle,
		progHandle1, E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)(&lg_id1));
	stat2 = XCATALOG_GetPropNumber(cat_handle,
		progHandle2, E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)(&lg_id2));

	XDEBUG_ASSERT ((!stat1) && (!stat2));

	/* can't be that start time and logical id are equal
	  * Events with higher logical channel should come first in the list*/
	if (lg_id2 < lg_id1) {
		return 1;
	}
	else if (lg_id2 > lg_id1) {
		return -1;
	}
	/* If we got here this means it's the same event with different entries,
	so we sort by program id, unless we get a different requirement. */
	if (progId1 < progId2) {
		return -1;
	}
	else if (progId1 > progId2) {
		return 1;
	}
	return 0;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_SqlitefilterPushScreen (XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterPushScreen )


	strcat(filterQ,"IS_IP_PRG_AST=0 AND CFN_MKD_DLTD=0 AND SHOW_ITEM=1 AND "
					" IS_DELETED=0 AND HSTRY_ST IN (4,0,1) AND PLN_FLGS&32 !=0 AND "
					" EV_STS IN	(7,8,5,4,6)");
	//myprintf("query created in APPFUNC_SqlitefilterPushScreen ");

	return X_OK;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterPushScreen (XCATHANDLE cat_handle,    /* NEW DB */
                                      XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in recorded programs (items that
				are on the disk) programs.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterPushScreen)

	XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
	XULONG planner_flags = 0;
    XBOOL	is_hidden = XFALSE , is_marked_deleted;	/*is program hidden*/
    XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if(isIpvod == XTRUE)
		return XFALSE;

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

	/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		    E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);
	if ((stat == X_OK) && ((planner_flags & F_XPLANNER_FLAGS_ON_DEMAND_PLANNER)==0))
		return XFALSE;

	/* check event status */
    XCATALOG_GetPropNumber (cat_handle, prog_handle,
		E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

    return (((event_status == E_XEVENT_STAT_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
              (event_status == E_XEVENT_STAT_RECORDING) ||
              (event_status==E_XEVENT_STAT_FAILED_RECORDING))  ? XTRUE:XFALSE);
}

PRVFUNC XBOOL APPFUNC_SqlitefilterPush(XCATHANDLE cat_handle,char * filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterPush )

	strcat(filterQ,"IS_IP_PRG_AST=0 AND SHOW_ITEM=1 AND IS_DELETED=0 AND "
					" CFN_MKD_DLTD=0 AND IS_DSAPRD=0 AND "
					" HSTRY_ST IN (4,0,1) AND PLN_FLGS&32 !=0  AND IS_TEMP=0 "
					" AND BKNG_TYP & 4 !=0");


	//myprintf("query created in APPFUNC_SqlitefilterPush ");

	return X_OK;


}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterPush(XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in Recorded Push events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterPush)

	XSTATUS	stat = X_OK;
	XBOOL	is_hidden = XFALSE;				/*is program hidden*/
	XBOOL	is_deleted = XFALSE;				/*is program going to be deleted or not*/
	XBOOL	is_Temp = XFALSE;				/*is program temp */
	XBOOL	is_Disappear = XFALSE;				/*did program disappear */
	F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;
	XHISTORY_STATE	history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL is_marked_deleted;
	XBOOL isIpvod = XFALSE;
	XULONG planner_flags = 0;

	/* filter out IPVOD assets */
	if (stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE))
		{
					return XFALSE;
		}
	}

	 /*we don't check hidden programs*/
	 if (stat == X_OK)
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

	/*is program marked as deleted*/
	stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
		E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,&is_marked_deleted);

	if (is_marked_deleted == XTRUE)
		{
			return XFALSE;
		}

	stat = CATALOG_IsDisappearedItem (cat_handle, prog_handle, &is_Disappear); /*is program disappeared*/
	if (is_Disappear == XTRUE)
        return XFALSE;

	/* we don't check history-only events */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG*)&history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			return XFALSE;
		}
	}

	/* check that F_XPLANNER_FLAGS_PLANNER flag is on for ON_DEMAND_PLANNER*/
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);

	if ((stat != X_OK) || ((planner_flags & F_XPLANNER_FLAGS_ON_DEMAND_PLANNER)==0))
	{
		return XFALSE;
	}

	if (stat == X_OK)
       	stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_Temp);

	if ((stat == X_OK) && (is_Temp == XTRUE))
		return XFALSE;

   	if (stat == X_OK)
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *)&booking_type);

	if (stat != X_OK)
		return XFALSE;

	/*We want to show only events that are Push Event*/
	return (booking_type & F_XBOOKING_TYPE_PUSH) ? XTRUE : XFALSE;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterViewedPush (XCATHANDLE cat_handle,char* filterQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterViewedPush)

	strcat(filterQ,"(IS_IP_PRG_AST=0 AND SHOW_ITEM=1 AND IS_DELETED=0 AND "
					" CFN_MKD_DLTD=0 AND IS_DSAPRD=0 AND IS_DSAPRD=0 AND "
					" HSTRY_ST IN (4,0,1) AND PLN_FLGS&32 !=0  AND IS_TEMP=0 "
					" AND BKNG_TYP & 4 = 4) AND (IS_VWD  = 1 OR  CA_VWD = 1)");


	//myprintf("query created in APPFUNC_SqlitefilterViewedPush is");

	return X_OK;


}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterViewedPush (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in Recorded viewed Push events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(APPFUNC_filterViewedPush)

	XBOOL	is_viewed = XFALSE;
	XSTATUS	stat = X_OK;
	XCHAR	event_ext_status = 0;
	XBOOL is_push = XFALSE;

	/*checking for push event */
	is_push = APPFUNC_filterPush(cat_handle, prog_handle);

	/*checking if event is viewed or not */

    	stat = XCATALOG_GetPropNumber (cat_handle,
		prog_handle, E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, (XULONG *) & event_ext_status);

	if (stat != X_OK)
    	{
	 	return XFALSE;
    	}

	if((EXT_STAT_IS_VIEWED(event_ext_status) == XTRUE) ||
	    (EXT_STAT_IS_CA_VIEWED(event_ext_status) == XTRUE))
	{
		is_viewed = XTRUE;
	}
	else
	{
		is_viewed = XFALSE;
	}

	return (is_push && is_viewed);

}

PRVFUNC XBOOL APPFUNC_SqlitefilterNonViewedPush (XCATHANDLE cat_handle,char * filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterNonViewedPush)

	strcat(filterQ,"IS_IP_PRG_AST=0 AND SHOW_ITEM=1 AND IS_DELETED=0 AND "
					" CFN_MKD_DLTD=0 AND IS_DSAPRD=0 AND "
					" HSTRY_ST IN (4,0,1) AND PLN_FLGS&32 !=0 AND IS_TEMP=0 "
					" AND BKNG_TYP&4!=0 AND (IS_VWD=0 AND CA_VWD=0)");


	//myprintf("Filter query created in APPFUNC_SqlitefilterNonViewedPush \n");
	return X_OK;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterNonViewedPush (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in push events that are not viewed .
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterNonViewedPush)

	XSTATUS	stat = X_OK;
	XBOOL is_viewed = XFALSE;
	XBOOL is_push = XFALSE;
	XCHAR	event_ext_status = 0;


	/* checking if the event is a push event */
	is_push = APPFUNC_filterPush(cat_handle, prog_handle);

	/*checking for non viewed*/
	stat = XCATALOG_GetPropNumber (cat_handle,
		prog_handle, E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, (XULONG *) & event_ext_status);
	if (stat != X_OK)
    	{
    		 return XFALSE;
    	}
	if((EXT_STAT_IS_VIEWED(event_ext_status) == XTRUE) ||
	    (EXT_STAT_IS_CA_VIEWED(event_ext_status) == XTRUE))
	{
		is_viewed = XTRUE;
	}
	else
	{
		is_viewed = XFALSE;
	}

    return (is_push && (!is_viewed));
}


PRVFUNC XBOOL APPFUNC_SqlitefilterRecorded (XCATHANDLE cat_handle,char* filterQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterRecorded )

	strcat(filterQ," IS_IP_PRG_AST=0 AND SHOW_ITEM=1 AND IS_DELETED=0 AND HSTRY_ST IN (4,0,1) AND "
				   " EV_STS IN (7,8,5,4,6) AND CFN_MKD_DLTD=0 AND PLN_FLGS&16 !=0");
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecorded (XCATHANDLE cat_handle,    /* NEW DB */
                                      XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in recorded programs (items that
				are on the disk) programs.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
XDEBUG_DEFINE_FUNC(APPFUNC_filterRecorded)

	XEVENT_STATUS	event_status;
	XSTATUS	stat = X_OK;
	XULONG planer_flags = 0;
	XBOOL	is_hidden = XFALSE , is_marked_deleted;	/*is program hidden*/
	XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if(isIpvod == XTRUE)
		return XFALSE;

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

	/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
	if (stat == X_OK)
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
				E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);
	if ((stat == X_OK) && ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;

	/* check event status */
	XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

	return (((event_status == E_XEVENT_STAT_RECORDED)    ||
				(event_status == E_XEVENT_STAT_PARTIAL_RECORDED)    ||
				(event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
				(event_status == E_XEVENT_STAT_RECORDING) ||
				(event_status==E_XEVENT_STAT_FAILED_RECORDING))  ? XTRUE:XFALSE);
}

PRVFUNC XBOOL APPFUNC_SqlitefilterNoForeground (XCATHANDLE cat_handle,XUCHAR* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterNoForeground)

	strcat((char *)filterQ,"IS_IP_PRG_AST=0 AND SHOW_ITEM=1 AND IS_DSAPRD=0 AND IS_DELETED=0 AND "
					" EV_STS !=12 AND FG_DEST_ID=x'FFFFFFFF' AND PLN_FLGS&16 !=0 AND (TMP_CLNT_ID=-1 OR TMP_CLNT_ID=?)");


	//myprintf("The filter query created APPFUNC_SqlitefilterNoForeground \n");
	return X_OK;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterNoForeground (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters out foreground and hidden programs.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_filterNoForeground)

	XSTATUS stat = X_OK;
    XBOOL isToBeFilteredOut = XFALSE;
	XULONG planer_flags = 0;
	XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if(isIpvod == XTRUE)
		return XFALSE;

    CATALOG_IsHiddenItem (cat_handle, prog_handle, &isToBeFilteredOut); /*is program hidden*/
    if (isToBeFilteredOut == XTRUE)
        return XFALSE;
	CATALOG_IsDisappearedItem (cat_handle, prog_handle, &isToBeFilteredOut); /*is program disappeared*/
    if (isToBeFilteredOut == XTRUE)
        return XFALSE;
	CATALOG_IsDeletedItem(cat_handle, prog_handle, &isToBeFilteredOut);
    if (isToBeFilteredOut == XTRUE)
        return XFALSE;
	CATALOG_IsLiveItem(cat_handle, prog_handle, &isToBeFilteredOut);
    if (isToBeFilteredOut == XTRUE)
        return XFALSE;
	XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_FOREGROUND, &isToBeFilteredOut);
    if (isToBeFilteredOut == XTRUE)
        return XFALSE;

	/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);
	if ((stat == X_OK) && ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;


	#if 0

	/* TODO : DANT If the event is BG Temp, Only One client can see it */
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP_CLIENT_ID, &temp_client_ID);
	if (stat!=X_OK)  {
    	return XTRUE;
	}

	if (temp_client_ID == XCLIENT_ILLEGAL_ID) {
		return XTRUE;
	}

	/* get client of the catalog */
    stat = XCATALOG_GetClient(cat_handle, &catalog_client_ID);
	if( stat != X_OK )
	{
		XDEBUG_ASSERT_ZERO( "Error get client ID" );
		return XTRUE;
	}

	if (temp_client_ID != catalog_client_ID) {
		return XFALSE;
	}

#endif
	return XTRUE;
}


PRVFUNC XBOOL APPFUNC_SqlitefilterNoOtherForeground (XCATHANDLE cat_handle,XUCHAR * filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterNoOtherForeground )



	strcat((char *)filterQ,"IS_IP_PRG_AST=0 AND "
					" PLN_FLGS & 16 != 0  AND "
					"( FG_DEST_ID = X'FFFFFFFE' OR "
					" ( FG_DEST_ID = X'FFFFFFFF' AND  RB_ID= -1 AND TMP_CLNT_ID=X'FFFFFFFF' ) OR "
					"  (( TMP_CLNT_ID=X'FFFFFFFF' OR  TMP_CLNT_ID=?) AND "
					" (( FG_DEST_ID != X'FFFFFFFF' AND  ValidateDestLoc ( FG_DEST_ID, TMP_CLNT_ID)=1 ) OR ( RB_ID!=-1 AND ValidateRBLoc(RB_ID,TMP_CLNT_ID)=1) OR "
					" FG_DEST_ID = X'FFFFFFFF' OR  RB_ID= -1 )))");


	//myprintf("query in APPFUNC_SqlitefilterNoOtherForeground ");
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterNoOtherForeground (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters out foreground or RB recordings belonging to other clients.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
XDEBUG_DEFINE_FUNC(APPFUNC_filterNoOtherForeground)

    XPVR_DEST_ID destID = XPVR_DEST_ID_ILLEGAL;
	XSTATUS stat = X_OK;
    XCLIENT_ID catalog_client_ID = XCLIENT_ILLEGAL_ID;
    XCLIENT_ID temp_client_ID = XCLIENT_ILLEGAL_ID;
    XCLIENT_ID destination_clients[XPVR_MAX_DESTINATIONS];
	XLOCATOR dest_locator;
	int num_clients = 0;
	int i = 0;
	XUCHAR rb_id = RB_ID_ILLEGAL;
	XPVR_RB_HANDLE xpvr_rb_handle = XPVR_RB_HANDLE_ILLEGAL;
	RB_HANDLE rb_handle = RB_HANDLE_ILLEGAL;
	XULONG planer_flags = 0;
	XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if(isIpvod == XTRUE)
		return XFALSE;

	/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);
	if ((stat == X_OK) && ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;

 	/* first check if program is FG or RB or temp */
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_FG_DEST_ID, &destID);
	if (stat!=X_OK)  {
    	return XTRUE;
	}

	if(destID == XPVR_DEST_ID_ANY)
		return XTRUE;

	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RB_ID, (XULONG *)&rb_id);
	if (stat!=X_OK)  {
    	return XTRUE;
	}

	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP_CLIENT_ID, &temp_client_ID);
	if (stat!=X_OK)  {
    	return XTRUE;
	}

	if ((destID == XPVR_DEST_ID_ILLEGAL) && (rb_id == RB_ID_ILLEGAL) && (temp_client_ID == XCLIENT_ILLEGAL_ID)) {
    	return XTRUE;
	}

	/* get client of the catalog */
    stat = XCATALOG_GetClient(cat_handle, &catalog_client_ID);
	if( stat != X_OK )
	{
		XDEBUG_ASSERT_ZERO( "Error get client ID" );
		return XTRUE;
	}

	/* check if this is a temp program of another client */
	if ((temp_client_ID != XCLIENT_ILLEGAL_ID) && (temp_client_ID != catalog_client_ID)) {
		return XFALSE;
	}

	/* if this is a FG recording get the destination locator */
	if (destID != XPVR_DEST_ID_ILLEGAL) {
		/* get clients of the FG destination */
    	stat = XCATALOG_ConvertDestIdToDestLocator(destID, &dest_locator);
		if (stat!=X_OK)  {
    		return XTRUE;
		}
	} else if (rb_id != RB_ID_ILLEGAL) {
	/* if this is a RB recording get the RB destination */
		stat = RB_GetPvrRbHandleByRbId(rb_id, &xpvr_rb_handle);

		if (stat == X_OK) {
			stat = RB_GetHandleByPvrRbHandle(xpvr_rb_handle, &rb_handle);
		}

		if (stat == X_OK) {
			stat = RB_GetDestination (rb_handle, &dest_locator);
		}

		if (stat!=X_OK)  {
    		return XTRUE;
		}

	} else { /* BG */
		/* show the BG */
		return XTRUE;
	}

    stat = XPVR_GetDestinationClients(&dest_locator, &num_clients, destination_clients);
	if (stat!=X_OK)  {
    	return XTRUE;
	}
	/* check whether the program is a FG recording belonging to the catalog client */
	for (i = 0; i< num_clients; i++) {
		if (destination_clients[i] == catalog_client_ID) {
			return XTRUE;
		}
	}

	return XFALSE;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterHiddenNoOtherFG (XCATHANDLE cat_handle, char* filterQ)
{

	XUCHAR subQuery1[MAX_FILTER_SORT_QUERY_LEN]="\0";
	XUCHAR subQuery2[MAX_FILTER_SORT_QUERY_LEN]="\0";
	XUCHAR SelectQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";

	memset(subQuery1,'\0',MAX_FILTER_SORT_QUERY_LEN);
	memset(subQuery2,'\0',MAX_FILTER_SORT_QUERY_LEN);
	memset(SelectQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);

	APPFUNC_SqlitefilterHide(cat_handle,(char*)subQuery1);

	strcat((char*)SelectQuery,"(");
	strcat((char*)SelectQuery,(char*)subQuery1);

	strcat((char*)SelectQuery,") AND (");

	APPFUNC_SqlitefilterNoOtherForeground(cat_handle,subQuery2);
	strcat((char*)SelectQuery,(char*)subQuery2);
	strcat((char*)SelectQuery,")");

	//myprintf("The select query created in APPFUNC_SqlitefilterHiddenNoOtherFG is %s \n",SelectQuery);

	strcat(filterQ,(char*)SelectQuery);

	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterHiddenNoOtherFG (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters out hidden programs and FG foreground of
 				other clients.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_filterHiddenNoOtherFG)

	XBOOL is_in_filter = XFALSE;

	is_in_filter = APPFUNC_filterHide (cat_handle, prog_handle);
	if (is_in_filter == XTRUE) {


		is_in_filter = APPFUNC_filterNoOtherForeground (cat_handle, prog_handle);
	}
	return is_in_filter;
}
PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedNoOtherFG (XCATHANDLE cat_handle, char* filterQ)
{

	XUCHAR subQuery1[MAX_FILTER_SORT_QUERY_LEN]="\0";
	XUCHAR subQuery2[MAX_FILTER_SORT_QUERY_LEN]="\0";
	XUCHAR SelectQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";

	memset(subQuery1,'\0',MAX_FILTER_SORT_QUERY_LEN);
	memset(subQuery2,'\0',MAX_FILTER_SORT_QUERY_LEN);
	memset(SelectQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);


	APPFUNC_SqlitefilterRecorded (cat_handle,(char*)subQuery1);
	strcat((char*)SelectQuery,"(");
	strcat((char*)SelectQuery,(char*)subQuery1);
	strcat((char*)SelectQuery,") AND (");
	APPFUNC_SqlitefilterNoOtherForeground (cat_handle,subQuery2);
	strcat((char*)SelectQuery,(char*)subQuery2);
	strcat((char*)SelectQuery,")");

	//myprintf("The select query created in APPFUNC_SqlitefilterHiddenNoOtherFG is %s \n",SelectQuery);


	strcat(filterQ,(char*)SelectQuery);
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordedNoOtherFG (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters out non-recorded programs and FG foreground of
 				other clients.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordedNoOtherFG)

	XBOOL is_in_filter = XFALSE;

	is_in_filter = APPFUNC_filterRecorded (cat_handle, prog_handle);
	if (is_in_filter == XTRUE) {

		is_in_filter = APPFUNC_filterNoOtherForeground (cat_handle, prog_handle);
	}
	return is_in_filter;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterViewedNoOtherFG (XCATHANDLE cat_handle, char* filterQ)
{
	XUCHAR subQuery1[MAX_FILTER_SORT_QUERY_LEN]="\0";
	XUCHAR subQuery2[MAX_FILTER_SORT_QUERY_LEN]="\0";
	XUCHAR SelectQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";

	memset(subQuery1,'\0',MAX_FILTER_SORT_QUERY_LEN);
	memset(subQuery2,'\0',MAX_FILTER_SORT_QUERY_LEN);
	memset(SelectQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);

	strcat((char*)SelectQuery,"(");
	APPFUNC_SqlitefilterViewed(cat_handle,(char*)subQuery1);
	strcat((char*)SelectQuery,(char*)subQuery1);
	strcat((char*)SelectQuery,")");
	strcat((char*)SelectQuery," AND ");
	strcat((char*)SelectQuery,"(");
	APPFUNC_SqlitefilterNoOtherForeground (cat_handle,subQuery2);
	strcat((char*)SelectQuery,(char*)subQuery2);
	strcat((char*)SelectQuery,")");


	//myprintf("in APPFUNC_SqlitefilterRecordedNoOtherFG (), SUBquery1 is %s \n",subQuery1);
	//myprintf("in APPFUNC_SqlitefilterRecordedNoOtherFG (), SUBquery2 is %s \n",subQuery2);
	//myprintf("The select query created in APPFUNC_SqlitefilterHiddenNoOtherFG is %s \n",SelectQuery);

	strcat(filterQ,(char*)SelectQuery);
	return X_OK;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterViewedNoOtherFG (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters out non-viewed programs and FG foreground of
 				other clients.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_filterViewedNoOtherFG)

	XBOOL is_in_filter = XFALSE;

	is_in_filter = APPFUNC_filterViewed (cat_handle, prog_handle);
	if (is_in_filter == XTRUE) {


		is_in_filter = APPFUNC_filterNoOtherForeground (cat_handle, prog_handle);
	}
	return is_in_filter;
}

PRVFUNC XBOOL APPFUNC_SqliteFilterOnDemandBoxOffice(XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqliteFilterOnDemandBoxOffice )

	strcat(filterQ,"IS_IP_PRG_AST=0 AND PLN_FLGS&32 !=0 AND "
				   " GENRE>>5=6  AND (?1 =0 OR GENRE&x'1f'=?1)");

	//myprintf("query created in APPFUNC_SqliteFilterOnDemandBoxOffice\n ");
	return X_OK;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterOnDemandBoxOffice(_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle)
{
/*!<
  \Description: Filters in events that have ALL of the following conditions:
      1. the F_XPLANNER_FLAGS_ON_DEMAND_PLANNER flag is on in E_XCATALOG_PROP_PLANNER_FLAGS property
	  2. event genre == movie (6)
	  3. event sub-genre == filter data (set by XCATALOG_SetFilterData function)
	  4. either IPPV or OPPV flags are on in E_XCATALOG_PROP_CA_FLAGS

  \Parameters:
      \- msg :
  \Returns:
\*----------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(APPFUNC_FilterOnDemandBoxOffice)

	XSTATUS	stat = X_OK;
    XULONG planer_flags = 0;
	XUCHAR prog_genre_subgenre = 0;
	XUCHAR ca_flags = 0;
	XULONG filterData = 0;
	XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if(isIpvod == XTRUE)
		return XFALSE;

	/* check that F_XPLANNER_FLAGS_ON_DEMAND_PLANNER flag is on */
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_FLAGS, (XULONG*) &planer_flags);

	if ((stat != X_OK) || ((planer_flags & F_XPLANNER_FLAGS_ON_DEMAND_PLANNER)==0))
		return XFALSE;

	/* check that IPPV or OPPV flags are on in E_XCATALOG_PROP_CA_FLAGS */
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_CA_FLAGS, (XULONG*) &ca_flags);

#ifndef XTVSER_CONFIG_PROJECT_MOR
	if ((stat != X_OK) || ((ca_flags & (IPPV_FLAG | OPPV_FLAG)) == 0))
		return XFALSE;
#endif

	/* get the genre and the sub-genre of the event */
	/* note: the 3 MSB bits of E_XCATALOG_PROP_GENRE are the genre and the 5 LSB of it are the sub-genre */
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_GENRE, (XULONG*) &prog_genre_subgenre);

	/* check that genre == movies (genre is the 3 MSB bits of prog_genre_subgenre) */
#define EPG_GENRE_MOVIES 6 /* in the EPG files the movies genre is defined as 6 */

	if ((stat != X_OK) || ((prog_genre_subgenre>>5) != EPG_GENRE_MOVIES))
		return XFALSE;

	/* check that sub-genere == filterData (sub-genre is the 5 LSB bits of prog_genre_subgenre)*/
	stat = XCATALOG_GetFilterData(cat_handle, &filterData);

	if ((stat != X_OK) || ( filterData != 0 && (prog_genre_subgenre & 0x1f) != filterData))
		return XFALSE;

	return XTRUE;
}

PRVFUNC XBOOL APPFUNC_SqliteFilterOnDemand(XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqliteFilterOnDemand )

	strcat(filterQ,"IS_IP_PRG_AST=0 AND IS_DLTD=0 AND PLN_FLGS&32 !=0  AND "
					" (?1=0 OR GENRE>>5 = ?1)");

	//myprintf("query created in APPFUNC_SqliteFilterOnDemand ");

	return X_OK;

}
/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterOnDemand(_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle)
{
/*!<
  \Description: Filters in events that have ALL of the following conditions:
      1. the F_XPLANNER_FLAGS_ON_DEMAND_PLANNER flag is on in E_XCATALOG_PROP_PLANNER_FLAGS property
	  2. event genre == filter data (set by XCATALOG_SetFilterData function)

  \Parameters:
      \- msg :
  \Returns:
\*----------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(APPFUNC_FilterOnDemand)

	XSTATUS	stat = X_OK;
    XULONG planer_flags = 0;
	XULONG filterData = 0;
	XUCHAR prog_genre_subgenre = 0;
	XBOOL is_to_del = XFALSE;
	XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if(isIpvod == XTRUE)
		return XFALSE;

	if (stat == X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle,
			prog_handle, E_XCATALOG_PROP_IS_DELETED, &is_to_del);
	}

	if(is_to_del == XTRUE){

		return XFALSE;
	}
	/* check that F_XPLANNER_FLAGS_ON_DEMAND_PLANNER flag is on */
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_FLAGS, (XULONG*) &planer_flags);

	if ((stat != X_OK) || ((planer_flags & F_XPLANNER_FLAGS_ON_DEMAND_PLANNER)==0))
		return XFALSE;

	/* check that E_XCATALOG_PROP_GENRE == filterData */
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_GENRE, (XULONG*) &prog_genre_subgenre);

	if (stat != X_OK)
		return XFALSE;

	/* the 3 MSB bits of E_XCATALOG_PROP_GENRE are the genre and the 5 LSB of it are the sub-genre
	get the genre (the 3 MSB bits) */
    prog_genre_subgenre = prog_genre_subgenre>>5;

	stat = XCATALOG_GetFilterData(cat_handle, &filterData);

	if ((stat != X_OK) || ( filterData != 0 && prog_genre_subgenre != filterData))
		return XFALSE;

	return XTRUE;
}
PRVFUNC XBOOL APPFUNC_SqlitefilterToDoSems (XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterToDoSems )


	strcat(filterQ,"IS_IP_PRG_AST=0 AND (SHOW_ITEM=1 OR SRGY_SW_DNL=1) AND "
					" IS_DELETED=0 AND IS_TEMP=0 AND HSTRY_ST IN (4,0,1) AND "
					" BKNG_TYP&4=0 AND "
					" (SV_FRM_RB !=0 OR LST_SV_PNT <=0)AND  "
					" NOT(SRGY_SW_DNL=1 AND  Sqlite_IsEventPast(ST_TM_EXND,DUR_EXND)=1) AND "
					" (SRGY_SW_DNL=1 OR EV_STS IN (2,4,5))");

	//myprintf("query created in APPFUNC_SqlitefilterToDoSems ");

	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterToDoSems (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in booked for record programs (items that are not
				on the disk) or currently recording Items. Includes Disappeared items.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_filterToDoSems)

    XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
    XBOOL	is_hidden = XFALSE;				/*is program hidden*/
    XBOOL	is_deleted = XFALSE;				/*is program going to be deleted or not*/
	XBOOL	is_Temp = XFALSE;				/*is program temp */
	XBOOL	is_SWdownload = XFALSE;
	XBOOL	is_TunerHolder = XFALSE;
	F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;
	XHISTORY_STATE	history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL	isSaveReq = XFALSE;
	XBOOL	is_section_save_from_RB = XFALSE;
	XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
    if (stat == X_OK){
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
    }
    if ((stat == X_OK)&& (isIpvod == XTRUE)){
		return XFALSE;
    }

    if (stat == X_OK)
	stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
		E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD, &is_SWdownload);

    /*we don't check hidden programs*/
    if (stat == X_OK)
    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE) && (!is_SWdownload)) {
        return XFALSE;
    }

    /*we don't check deleted programs*/
    if (stat == X_OK)
        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
    if ((stat == X_OK) && (is_deleted == XTRUE)) {
        return XFALSE;
    }

    /* Note: This filter includes disappeared programs*/

	/* we don't check history-only events */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG*)&history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			return XFALSE;
		}
	}

	if ((stat == X_OK) && (is_TunerHolder == XTRUE)) {
        return XFALSE;
    }
    if (stat == X_OK)
        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_Temp);

	if ((stat == X_OK) && (is_Temp == XTRUE))
	   return XFALSE;


   	if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *)&booking_type);


    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

	if (stat == X_OK)
	{
		stat = CATALOG_IsSaveRequestFromRBInternal(cat_handle, prog_handle,&isSaveReq);
		if ((stat == X_OK) && (isSaveReq == XFALSE))
		{
			stat = CATALOG_IsSavedOrSaveingItemFromRB (cat_handle, prog_handle,&isSaveReq);
			if ((stat == X_OK) && (isSaveReq == XTRUE))
				is_section_save_from_RB = XTRUE;
		}
		if ((stat == X_OK) && (is_section_save_from_RB))
			return XFALSE;
	}

	if (stat == X_OK)
	{
		XDEBUG_LOW_REPORT_2(0u,"prog_handle = %d,Booking type = %d",prog_handle,booking_type);
	}

	if (stat != X_OK)
		return XFALSE;

	/*DIT-065 We want to show only events that are not pushed*/
	if (booking_type & F_XBOOKING_TYPE_PUSH)
		return XFALSE;
	/*We want to show SWdownload future events*/
	if ((is_SWdownload == XTRUE) && (EVENT_IsPast(cat_handle, prog_handle)))
		return XFALSE;

  return ((event_status == E_XEVENT_STAT_RECORDING) ||
		(event_status == E_XEVENT_STAT_PARTIAL_RECORDING) || (event_status == E_XEVENT_STAT_RECORD) || (is_SWdownload)) ? XTRUE : XFALSE;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterSeriesLink (XCATHANDLE cat_handle,char * filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterSeriesLink )
#ifdef XTVSER_CONFIG_DISPLAY_DISAPPEARED
	XUCHAR filterQuery[] = "SHOW_ITEM=1 AND IS_DELETED=0 AND NOT(IS_DSAPRD=1 AND EV_STS!=6) AND "
						   " HSTRY_ST IN (4,0,1) AND IS_TEMP=0 AND BKNG_TYP&256 !=0";
#else
	XUCHAR filterQuery[] ="SHOW_ITEM=1 AND IS_DELETED=0 AND IS_DSAPRD=0 AND HSTRY_ST IN (4,0,1) AND IS_TEMP=0 AND BKNG_TYP&256 !=0";
#endif


	strcat(filterQ,(char*)filterQuery);
	//myprintf("query created in APPFUNC_SqlitefilterSeriesLink is %s",filterQuery);

	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterSeriesLink (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in booked Series Link events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(APPFUNC_filterSeriesLink)

		XSTATUS	stat = X_OK;
	XBOOL	is_hidden = XFALSE;				/*is program hidden*/
	XBOOL	is_deleted = XFALSE;				/*is program going to be deleted or not*/
	XBOOL	is_Temp = XFALSE;				/*is program temp */
	XBOOL	is_Disappear = XFALSE;				/*did program disappear */
	F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;
	XHISTORY_STATE	history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL   is_Failed = XFALSE;


	/*we don't check hidden programs*/
	if (stat == X_OK)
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

	stat = CATALOG_IsDisappearedItem (cat_handle, prog_handle, &is_Disappear); /*is program disappeared*/
#ifndef XTVSER_CONFIG_DISPLAY_DISAPPEARED
	if ((stat == X_OK) && (is_Disappear == XTRUE)) {
		return XFALSE;
	}
#else
	/* in this case, we'll display disappeared series events that are failed */
	is_Failed = EVENT_IsFailed(cat_handle, prog_handle);
	if ((stat == X_OK) && (is_Disappear == XTRUE) && (is_Failed == XFALSE)){
		return XFALSE;
	}
#endif /* ! XTVSER_CONFIG_DISPLAY_DISAPPEARED */

	/* we don't check history-only events */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
				E_XCATALOG_PROP_HISTORY_STATE, (XULONG*)&history_state);

		if ((stat == X_OK) &&
				(history_state == E_XHISTORY_STATE_SAVED ||
				 history_state == E_XHISTORY_STATE_SAVING))
		{
			return XFALSE;
		}
	}

	if (stat == X_OK)
		stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_Temp);

	if ((stat == X_OK) && (is_Temp == XTRUE))
		return XFALSE;


	if (stat == X_OK)
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
				E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *)&booking_type);


	if (stat == X_OK)
	{
		XDEBUG_LOW_REPORT_2(0u,"prog_handle = %d,Booking type = %d",prog_handle,booking_type);
	}

	if (stat != X_OK)
		return XFALSE;

	/*We want to show only events that are Series link*/
	return (booking_type & F_XBOOKING_TYPE_SERIES) ? XTRUE : XFALSE;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedAllSeries (XCATHANDLE cat_handle,char* filterQ)
{


	XUCHAR subQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";
	memset(subQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);

	//myprintf("in function APPFUNC_SqlitefilterRecordedAllSeries \n");

	APPFUNC_SqlitefilterSeriesLink(cat_handle,(char*)subQuery);
	strcat(filterQ,(char*)subQuery);
	strcat(filterQ," AND (EV_STS IN (4,5,6,7,8))");


	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordedAllSeries (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in booked recorded and recording Series Link events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordedAllSeries)

    XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
    XBOOL	is_series = XFALSE;
	XBOOL	is_recorded = XFALSE;


    if (stat == X_OK)
		is_series = APPFUNC_filterSeriesLink (cat_handle, prog_handle);

	if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

	if (stat == X_OK) {
		if ((event_status == E_XEVENT_STAT_RECORDED)    ||
				(event_status == E_XEVENT_STAT_PARTIAL_RECORDED)    ||
				(event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
				(event_status == E_XEVENT_STAT_RECORDING) ||
				(event_status == E_XEVENT_STAT_FAILED_RECORDING))
					is_recorded = XTRUE;
	}


	if (stat == X_OK)
	{
		XDEBUG_LOW_REPORT_3(0u,"prog_handle = %d,is_recorded = %d,is_series = %d",prog_handle,is_recorded,is_series);
	}

	if (stat != X_OK)
		return XFALSE;

  return (is_series && is_recorded);
}
PRVFUNC XBOOL APPFUNC_SqlitefilterViewedSeries(XCATHANDLE cat_handle,char* filterQ)
{

	XUCHAR subQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";
	XUCHAR SelectQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";

	memset(SelectQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);
	memset(subQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);

	APPFUNC_SqlitefilterSeriesLink(cat_handle,(char*)subQuery);

	strcat((char*)SelectQuery ,(char*)subQuery);
	/* Appending query for APPFUNC_SqlitefilterViewed \n");*/

	strcat((char*)SelectQuery," AND (IS_IP_PRG_AST=0 AND CFN_MKD_DLTD=0 AND IS_DELETED=0 AND "
					" SHOW_ITEM=1 AND PLN_FLGS&16 !=0 AND IS_VWD=1 AND HSTRY_ST IN (4,0,1)) ");



	strcat(filterQ,(char*)SelectQuery);

	//myprintf("Query created in APPFUNC_filterViewedSeriesis %s\n",SelectQuery);
	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterViewedSeries (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in booked viewed Series Link events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_filterViewedSeries)

    XBOOL is_viewed = APPFUNC_filterViewed(cat_handle, prog_handle);
	XBOOL is_series = APPFUNC_filterSeriesLink(cat_handle, prog_handle);

    return (is_series && is_viewed);
}

PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedNonViewedSeries (XCATHANDLE cat_handle,char* filterQ)
{

	XUCHAR subQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";
	XUCHAR SelectQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";

	memset(SelectQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);
	memset(subQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);

	APPFUNC_SqlitefilterViewed(cat_handle,(char*)subQuery);
	strcat((char*)SelectQuery ,"NOT(");
	strcat((char*)SelectQuery,(char*)subQuery);
	strcat((char*)SelectQuery,") AND ( ");
	memset(subQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);

	APPFUNC_SqlitefilterRecordedAllSeries(cat_handle,(char*)subQuery);
	strcat((char*)SelectQuery ,(char*)subQuery);
	strcat((char*)SelectQuery ,")");

	strcat(filterQ,(char*)SelectQuery);
	//myprintf("Query created in APPFUNC_SqlitefilterRecordedNonViewedSeries is %s\n",SelectQuery);
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordedNonViewedSeries (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in booked Series Link events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordedNonViewedSeries)

    XBOOL is_viewed = APPFUNC_filterViewed(cat_handle, prog_handle);
	XBOOL is_recorded_series = APPFUNC_filterRecordedAllSeries(cat_handle, prog_handle);

    return (is_recorded_series && (!is_viewed));
}

PRVFUNC XBOOL APPFUNC_SqlitefilterToDo (XCATHANDLE cat_handle,char* filterQ)
{

	XUCHAR subQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";
  	memset(subQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);
	APPFUNC_SqlitefilterToDoSems(cat_handle,(char*)subQuery);

	strcat(filterQ,(char*)subQuery);
	strcat(filterQ," AND (IS_DSAPRD=0)");

	//myprintf("The select query created in APPFUNC_SqlitefilterToDo is %s \n",filterQ);

	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterToDo (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in booked for record programs (items that are not
				on the disk) or currently recording Items. Does not include Disappeared items.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterToDo)
	XBOOL	is_Disappear = XFALSE;				/*is program disappeared */
	XSTATUS	stat = X_OK;

	if (APPFUNC_filterToDoSems(cat_handle, prog_handle) == XFALSE)
		return XFALSE;

    stat = CATALOG_IsDisappearedItem (cat_handle, prog_handle, &is_Disappear);
    if ((stat == X_OK) && (is_Disappear == XTRUE)) {
        return XFALSE;
    }
	return XTRUE;
}

PRVFUNC XBOOL APPFUNC_SqliteFilterPlannerRecord (XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqliteFilterPlannerRecord )

	XUCHAR subQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";

	memset(subQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);

	APPFUNC_SqliteFilterRecord (cat_handle,(char*)subQuery);

	strcat(filterQ,"(PLN_FLGS&16 !=0) AND ");
	strcat(filterQ,(char*)subQuery);

	//myprintf("query created in APPFUNC_SqliteFilterPlannerRecord is %s",filterQ);

	return X_OK;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterPlannerRecord ( XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters out reminders.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_FilterPlannerRecord)

	XBOOL   result = XFALSE;
	XSTATUS	stat = X_OK;
  	XULONG planner_flags=0;

	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);

	if ((stat == X_OK) && ((planner_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;

	result=APPFUNC_FilterRecord (cat_handle,prog_handle);

	return result;
}

PRVFUNC XBOOL APPFUNC_SqliteFilterBookedCurrRecording (XCATHANDLE cat_handle,char* filterQ)
//sabitha TOOD -Optimise the queries
{


	XDEBUG_DEFINE_FUNC(APPFUNC_SqliteFilterBookedCurrRecording )
	XUCHAR filterQuery[MAX_FILTER_SORT_QUERY_LEN];

	memset(filterQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);


	strcat((char*)filterQuery,"IS_IP_PRG_AST=0 AND PLN_FLGS&16 !=0 AND IS_CNCELD=0 AND IS_DELETED=0 AND  "
							  " (( IS_IP_PRG_AST=0 AND CFN_MKD_DLTD=0 AND SHOW_ITEM=1 AND IS_DELETED=0 AND "
							  " IS_DSAPRD=0 AND HSTRY_ST IN (4,0,1) AND EV_STS IN (2,9))OR "
							  " (SHOW_ITEM=1 AND IS_DELETED=0 AND (EV_STS IN (5,4,10) OR (EV_STS=8 AND INT_REC_ST IN(1,2))) AND "
							  " (IS_RB=0 OR SV_FRM_RB=1)))");



#ifdef XTVSER_CONFIG_PROJECT_DBS

	strcat((char*)filterQuery," AND BKNG_TYP&4 = 0 ");

#endif


	strcat(filterQ,(char*)filterQuery);
	//myprintf("query created in APPFUNC_SqliteFilterBookedCurrRecording is %s",filterQuery);
	return X_OK;

}
/*---------------------------------------------------------------------------*/

PRVFUNC XBOOL APPFUNC_FilterBookedCurrRecording (XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in programs booked and curr recording
				filters out cancelled events
  \Author: Daniella Lebel 16.08.05
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_FilterBookedCurrRecording)

    XBOOL   result = XFALSE;
	XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
    XBOOL	is_hidden = XFALSE;	/*is program hidden*/
    XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XBOOL	is_sfrb_on = XFALSE;
	XBOOL	is_rb = XFALSE;
	XBOOL	is_cancelled=XFALSE;
	E_INTERNAL_REC rec_stat = E_INTERNAL_REC_NONE;	/*record stat*/
	XBOOL isIpvod = XFALSE;
	XULONG planner_flags=0;

#ifdef XTVSER_CONFIG_PROJECT_DBS
	F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;
#endif /* XTVSER_CONFIG_PROJECT_DBS */

	/*filter out programs that there planner flags value isn't  to be in planner*/
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);

	if ((stat == X_OK) && ((planner_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;

	/* filter out IPVOD assets */
    if (stat == X_OK){
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
    }
    if ((stat == X_OK)&& (isIpvod == XTRUE)){
		return XFALSE;
    }

	// filter out canceled events
    if (stat == X_OK)
        stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
					E_XCATALOG_PROP_CANCELLED, &is_cancelled);

	if ((stat == X_OK) && (is_cancelled == XTRUE)) {
		return XFALSE;
	}

#ifdef XTVSER_CONFIG_PROJECT_DBS
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *) &booking_type);
	}

	/* Pushed events should be filtered out*/
	if ((stat == X_OK) && (booking_type & F_XBOOKING_TYPE_PUSH)) {
		return XFALSE;
	}
#endif /* XTVSER_CONFIG_PROJECT_DBS */


	// check if booked program
	result = APPFUNC_filterBooked(cat_handle, prog_handle);

	// if not booked
	if (result == 0){

		// check if current recording program..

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

		if (stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
						E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

			if (stat == X_OK)
			{
				result =(event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
						(event_status == E_XEVENT_STAT_RECORDING)  ||
						(event_status == E_XEVENT_STAT_REMINDED);

				// check the case of partialy recorded program which should resume recording
				// actualy this is booking , and should be checked in APPFUNC_filterBooked
				if (result == XFALSE  &&
					event_status == E_XEVENT_STAT_PARTIAL_RECORDED) {

					stat = XCATALOG_GetPropNumber (cat_handle,
							prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);

					/*natarajan, cq 646871*/
					if (stat == X_OK)
						result = ((rec_stat == E_INTERNAL_REC_TO_RECORD) || (rec_stat == E_INTERNAL_REC_START_REQ));
				}
			}
		}

		// if we are not recording this event or this event is not reminded return
		if (stat == X_OK && result == XFALSE) return XFALSE;

		if (stat == X_OK)
		{

			is_rb =	CATALOG_IsReviewBuffer (cat_handle, prog_handle);

		    stat = XCATALOG_GetPropBool (cat_handle,prog_handle,
						E_XCATALOG_PROP_SAVE_FROM_RB, &is_sfrb_on);

			// if recording of rb, and it is not sfrb, return
			if ((stat == X_OK) && (is_sfrb_on == XFALSE) && (is_rb == XTRUE))
			{
				return XFALSE;
			}
		}

	}
	XDEBUG_LOW_REPORT_2(0u,"prog_handle = %d, result = %d",prog_handle, result);

	return result;
}
PRVFUNC XBOOL APPFUNC_SqlitefilterManualRecord (XCATHANDLE cat_handle,char* filterQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterManualRecord )


	strcat(filterQ,"SHOW_ITEM=1 AND IS_DELETED=0 AND IS_DSAPRD=0 AND "
				   " HSTRY_ST IN (4,0,1) AND IS_TEMP=0 AND IS_MAN_REC=1");

	//myprintf("query created in APPFUNC_SqlitefilterManualRecord\n ");

	return X_OK;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterManualRecord (XCATHANDLE cat_handle,    /* NEW DB */
                                     XPROGHANDLE prog_handle)
/*!<
  \Description: Filter only manual record events
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_filterManualRecord)

    X_EXT_FLAGS ext_flags;
	XBOOL		is_hidden = XFALSE;				/*is program hidden*/
    XBOOL		is_deleted = XFALSE;				/*is program going to be deleted or not*/
	XBOOL		is_Temp = XFALSE;				/*is program temp */
	XBOOL		is_Disappear = XFALSE;				/*did program disappear */
	XHISTORY_STATE	history_state = E_XHISTORY_STATE_UNDEF;
    XSTATUS		stat = X_OK;

	/*we don't check hidden programs*/
    if (stat == X_OK)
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

    CATALOG_IsDisappearedItem (cat_handle, prog_handle, &is_Disappear); /*is program disappeared*/
    if (is_Disappear == XTRUE)
        return XFALSE;

	/* we don't check history-only events */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG*)&history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			return XFALSE;
		}
	}

    if (stat == X_OK)
        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_Temp);

	if ((stat == X_OK) && (is_Temp == XTRUE))
	   return XFALSE;

    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags);

    if (stat == X_OK) {
		if (EXT_FLAGS_IS_MANUAL_REC(ext_flags) == XFALSE) {
            return XFALSE;
        }
    }
    return XTRUE;
}
PRVFUNC XBOOL APPFUNC_SqlitefilterIPPV(XCATHANDLE cat_handle,char *filterQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterIPPV )

	strcat(filterQ,"SHOW_ITEM=1 AND IS_DELETED=0 AND IS_DSAPRD=0 AND HSTRY_ST IN (4,0,1) AND "
					" IS_TEMP=0 AND IS_IPPV=1 ");

	//myprintf("query created in APPFUNC_SqlitefilterIPPV ");

	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterIPPV(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: Filter only IPPV events
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(APPFUNC_filterIPPV)

	XBOOL	is_hidden = XFALSE;				/*is program hidden*/
    XBOOL	is_deleted = XFALSE;				/*is program going to be deleted or not*/
	XBOOL	is_Temp = XFALSE;				/*is program temp */
	XBOOL	is_Disappear = XFALSE;				/*did program disappear */
	XBOOL	is_ippv = 0;
	XHISTORY_STATE	history_state = E_XHISTORY_STATE_UNDEF;
    XSTATUS	stat = X_OK;

	/*we don't check hidden programs*/
    if (stat == X_OK)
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

    CATALOG_IsDisappearedItem (cat_handle, prog_handle, &is_Disappear); /*is program disappeared*/
    if (is_Disappear == XTRUE)
        return XFALSE;

	/* we don't check history-only events */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG*)&history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			return XFALSE;
		}
	}

    if (stat == X_OK)
        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_Temp);

	if ((stat == X_OK) && (is_Temp == XTRUE))
	   return XFALSE;


	/* check that IPPV flag is on in E_XCATALOG_PROP_CA_FLAGS */
    stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
		E_XCATALOG_PROP_IPPV, &is_ippv);

	if ((stat != X_OK) || (is_ippv == XFALSE))
		return XFALSE;

	return XTRUE;
}

PRVFUNC XBOOL APPFUNC_SqliteFilterRemBook (XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqliteFilterRemBook )


	strcat((char*)filterQ,"IS_CNCELD=0 AND SHOW_ITEM=1 AND IS_DELETED=0 AND IS_TEMP=0 AND BKNG_TYP&128=128 ");

#ifndef XTVSER_CONFIG_DISPLAY_DISAPPEARED
	strcat((char*)filterQ," AND IS_DSAPRD=0");

#else

	strcat((char*)filterQ," AND(IS_DSAPRD=0 OR EV_STS=6)");
#endif


	//myprintf("query created in APPFUNC_SqliteFilterRemBook is %s",filterQ);

	return X_OK;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterRemBook (XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in programs booked remotely
  \Author:
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{


    XDEBUG_DEFINE_FUNC(APPFUNC_FilterRemBook)

    XSTATUS	stat = X_OK;
    XBOOL   result = XFALSE;
	XULONG  booking_type = F_XBOOKING_TYPE_UNDEF ;
	XBOOL	is_cancelled=XFALSE;
	XBOOL	is_hidden = XFALSE;				    /*is program hidden*/
    XBOOL	is_deleted = XFALSE;				/*is program going to be deleted or not*/
    XBOOL	is_Disappear = XFALSE;				/*is program disappeared */
	XBOOL	is_Temp = XFALSE;
	XBOOL   is_Failed = XFALSE;

	// filter out canceled events
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_CANCELLED, &is_cancelled );

	if ((stat == X_OK) && (is_cancelled == XTRUE)) {
		return XFALSE;
	}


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

#ifndef XTVSER_CONFIG_DISPLAY_DISAPPEARED
    if ((stat == X_OK) && (is_Disappear == XTRUE)) {
        return XFALSE;
    }
#else
	/* in this case, we'll display disappeared series events that are failed */
    is_Failed = EVENT_IsFailed(cat_handle, prog_handle);
    if ((stat == X_OK) && (is_Disappear == XTRUE) && (is_Failed == XFALSE)) {
		return XFALSE;
	}
#endif


    if (stat == X_OK)
        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_Temp);

	if ((stat == X_OK) && (is_Temp == XTRUE))
	   return XFALSE;

	/* get booking type */
	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,	E_XCATALOG_PROP_BOOKING_TYPE, &booking_type);

	if( stat == X_OK)
	{
		if((booking_type & F_XBOOKING_TYPE_REMBOOK) == F_XBOOKING_TYPE_REMBOOK) {
			result = XTRUE;
		}
	}

	return result;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterAllByQuota (XCATHANDLE cat_handle,char* filterQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterAllByQuota )


	strcat(filterQ,"DSK_QTA_ID=? AND IS_DELETED=0 AND SHOW_ITEM=1 AND IS_DSAPRD=0 AND IS_DLTD=0 AND "
					" HSTRY_ST IN (4,0,1) AND (IS_RB=0 OR SV_FRM_RB=1 OR LST_SV_PNT>0) AND EV_STS !=6 ");

	//myprintf("The filter query created inAPPFUNC_SqlitefilterRecordedDownloaded");
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterAllByQuota (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in only events that have content on the disk and
	belong to a specific quota
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_filterAllByQuota)

    XBOOL is_hidden = XFALSE;					    /*is program hidden*/
    XBOOL is_disappeared = XTRUE;
    XBOOL is_deleted = XFALSE;                      /*is program going to be deleted or not*/
    XBOOL is_to_del = XFALSE;					    /*is program to be deleted (recording,playing)*/
    XBOOL is_conf = XTRUE;					        /*is conflict exist-return value*/
    XSTATUS stat = X_OK;						    /*function status*/
	XQUOTA_ID filter_by_quota_id = XQUOTA_ID_ILLEGAL;
	XQUOTA_ID quota_id = XQUOTA_ID_ILLEGAL;
	XBOOL	  isQuotaExist = XTRUE;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL is_sfrb = XFALSE;

	/* first check whether events is in the same quota */
	/*Get the Quota that we want to filter in*/
	if(stat == X_OK)
	{
        stat = XCATALOG_GetFilterData(cat_handle, (XULONG *) &filter_by_quota_id);

		//myprintf("XINFO filter fun:proghandle : %d filter data is %d \n",prog_handle,filter_by_quota_id);
	}

    /*check if the quota that we got is a valid quota*/
	if (stat == X_OK)
	{
		stat = XQUOTA_IsPresent(filter_by_quota_id, &isQuotaExist);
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

    /*if program is going to be deleted filter it out*/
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
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *)&history_state);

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
        if (CATALOG_IsReviewBuffer(cat_handle, prog_handle) == XTRUE)
		{
			stat = CATALOG_IsSavedOrSaveingItemFromRB(cat_handle, prog_handle, &is_sfrb);

			if(!is_sfrb)
			{
	            is_conf = XFALSE;
			}
        }
    }

    /*if event is failed, it isn't conflicting suppose to be deleted by now*/
    if ((stat == X_OK) && (is_conf == XTRUE))
	{
		//myprintf("sabitha: checking for EVENT_IsFailed  \n ");
        if (EVENT_IsFailed(cat_handle, prog_handle) == XTRUE)
		{
			//myprintf("sabitha: event failed proghandle %d \n ",prog_handle);
            is_conf = XFALSE;
        }
    }

	return is_conf;

}
PRVFUNC XBOOL APPFUNC_SqlitefilterDownloadedRegularEvents (XCATHANDLE cat_handle,char * filterQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterDownloadedRegularEvents)
	XUCHAR Pquery[MAX_FILTER_SORT_QUERY_LEN]="\0";
	XUCHAR filterQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";

	memset(Pquery,'\0',MAX_FILTER_SORT_QUERY_LEN);
	memset(filterQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);

	/* filter out events that are not PDL events and not ready to play yet. */
	APPFUNC_SqlitefilterDownloaded(cat_handle,(char*)filterQuery);
	strcat((char*)Pquery,(char*)filterQuery);
	strcat((char*)Pquery," AND ");
	strcat((char*)Pquery,"(IS_TRAILER=0 AND IS_MKT_VDO=0 AND HLP_VDO=0)");

	strcat(filterQ,(char*)Pquery);
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterDownloadedRegularEvents (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in PDL events that are ready to play and not marked by the EPG
  			as a help video / trailer / marketing video.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterDownloadedRegularEvents)
    XSTATUS stat = X_OK;						    /*function status*/
	XBOOL is_trailer = XFALSE;
	XBOOL is_marketing_video = XFALSE;
	XBOOL is_help_video = XFALSE;
	XBOOL in_filter = XFALSE;

	/* filter out events that are not PDL events and not ready to play yet. */

	in_filter = APPFUNC_filterDownloaded(cat_handle, prog_handle);

	/* return XFALSE if not a PDL event or a PDL event that is not yet ready to be played back */
	if(in_filter == XFALSE)
	{
		return XFALSE;
	}

	/* filter out events that are marked as trailers  */
	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_TRAILER, &is_trailer);

	if((stat == X_OK)&&(is_trailer == XTRUE))
	{
		return XFALSE;
	}

	/* filter out marketing vidoes */
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_MARKETING_VIDEO, &is_marketing_video);
	}
	if((stat == X_OK)&&(is_marketing_video == XTRUE))
	{
		return XFALSE;
	}

	/* filter out help videos */

	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_HELP_VIDEO, &is_help_video);
	}
	if((stat == X_OK)&&(is_help_video == XTRUE))
	{
		return XFALSE;
	}

	/* if control reaches here, it is a regular PDL event, not a trailer / marketing / help video */

	if(stat == X_OK)
	{
		return XTRUE;
	}

	/* if some error happened, return XFALSE*/
	return XFALSE;
}


#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY

PRVFUNC XBOOL APPFUNC_SqlitefilterCaInCompatibleEvents (XCATHANDLE cat_handle , char* filterQ)

{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterCaInCompatibleEvents )


	strcat(filterQ,"IS_DELETED=0 AND IS_TEMP=0 AND (IS_IP_PRG_AST=1 OR "
					"(IS_IP_PRG_AST=0 AND SHOW_ITEM=1 AND HSTRY_ST IN  (4,0,1) AND EV_STS !=2))"
					" AND ValidateCompatibilityKey(CA_CMP_KEY)=1");


//	myprintf("query created in APPFUNC_SqlitefilterCaInCompatibleEvents ");
	return X_OK;

}
/*---------------------------------------------------------------------------*/


PRVFUNC XBOOL APPFUNC_filterCaInCompatibleEvents (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle)
{
/*!<
  \Description: Added for the DVR Lite project.
  			Filter function used to  return a catalog containing events that are not playable
  			with the present STB / usb key combination.
			This makes a call to xca (xpsched), to check the compatibility of each event.
   \Parameters:
   	      \- cat_handle :
      		\- prog_handle :
 	 \Returns:
  		\- XTRUE  : Event is not playable ( it is INcompatible event)
  		\- XFALSE :  Event is playable (Is compatible event, and hence not present in the filter)
\*---------------------------------------------------------------------------*/


	XDEBUG_DEFINE_FUNC(APPFUNC_filterCaInCompatibleEvents)

	XUCHAR  key_buf[E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH]; /* buffer into which the CA compatibility key is read from xinfo db */
	XUSHORT key_len = E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH;
	XDATA key_buf_data;
	XSTATUS stat = X_OK;
	XUCHAR out_desc[E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH];
    XULONG out_desc_len = E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH;
	XBOOL is_incompatible = XFALSE;
	XBOOL is_deleted = XFALSE;
	XBOOL is_temp = XFALSE;
	XBOOL is_ipvod  =XFALSE;
	XBOOL is_hidden  =XFALSE;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XEVENT_STATUS	event_status;


	/*  deleted items, temporary items are not considered for the playability check,
	  *  as they can not come in the in compatible events list.
	  */

	/* filter out deleted items */
    stat = CATALOG_IsDeletedItem (cat_handle, prog_handle, &is_deleted);
    if ((stat == X_OK) && (is_deleted == XTRUE)) {
    	return XFALSE;
    }

     /* filter out temporary items */
    if (stat == X_OK){
        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_temp);
        if ((stat == X_OK) && (is_temp == XTRUE)) {
            return XFALSE;
        }
    }

	/* check whether it is normal recording event or a IP asset*/
	if(stat == X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&is_ipvod);
	}

	if ((stat == X_OK) && (is_ipvod == XFALSE))
	{
		/* this is a normal recording event (not IP). So,
		  * if it is a booked for record or  hidden item or a history only item, then we do not
		  * include it in the list of in-compatible events.
		  */

		/*filter out hidden progs*/
		stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
    	if ((stat == X_OK) && (is_hidden == XTRUE)) {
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

		/* check event status */
		if (stat == X_OK) {
    		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
		}
    	if ((stat == X_OK)&&(event_status == E_XEVENT_STAT_RECORD))
    	{
    		/* not being included in the incompatible events list as it is yet to be recorded*/
			return XFALSE;
       	}

	}

	/* from here we check the playability code by calling the xca function */

	if(stat == X_OK) {
		/* read the compatibility key from the xinfo DB */
		key_buf_data.length = key_len;
		key_buf_data.data = key_buf;
		stat = XCATALOG_GetPropData(cat_handle,prog_handle, E_XCATALOG_PROP_CA_COMPATIBILTY_KEY, &key_buf_data);
	}

	if ((stat != X_OK)||(key_buf_data.data == XNULL)||(key_buf_data.length == 0))
	{
		/* the compatibility key was not properly read from the xinfo DB,
		therefore assume that the event is not compatible */
		is_incompatible = XTRUE ;
		XDEBUG_WARNING_1(0u," error while reading the compatibility key from xinfo DB. Assuming event is not compatible. stat = %d", stat);
	}

	if ((stat == X_OK) && (is_incompatible == XFALSE))
	{
		stat = XCA_CheckPlayabilityCode( key_buf, out_desc,( XUSHORT *) &out_desc_len);

		/* the second byte of the out_desc is the result of the validation (see n3t060.h) */
		if ((stat == X_OK) && (out_desc[2] == E_XCA_IS_COMPATIBLE))
		{
			is_incompatible = XFALSE;
			/* is_INcompatible = XFALSE, meaning event is compatible and not included in the filter.*/
		}

		else
		{
			/* if we come here, it means that:
				 1. Event is not compatible as per the verifier API
			 			OR
			 	2. The call to the verifire API failed
				So we assume that the event is incompatible.
			*/
			is_incompatible = XTRUE;
		}
	}

	XDEBUG_HIGH_REPORT_6(0u, "out_desc_len = %d tag(out_desc[0]) = %d len (out_desc[1])= %d"
		"validation result(out_desc[2])= %d stat = %d ca_api_stat = %d is_incompatible = %d", out_desc_len, out_desc[0], out_desc[1], out_desc[2], stat, is_incompatible);

	return is_incompatible;
}

#else
/* this is the implementation for all projects other than DVR Lite */
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_SqlitefilterCaInCompatibleEvents (XCATHANDLE cat_handle, char* filterQ)
{
	/* no events are in-compatible */
	return XFALSE;
}


PRVFUNC XBOOL APPFUNC_filterCaInCompatibleEvents (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle)
{
	/* no events are in-compatible */
	return XFALSE;
}

#endif /*XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY */

PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedDownloaded (XCATHANDLE cat_handle,char* filterQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterRecordedDownloaded)

	strcat(filterQ,"(IS_IP_PRG_AST=1 AND IS_DLTD=0 AND (DNL_BK_ST=5 OR (DNL_BK_ST!=0 AND IS_FAILED=1)))"
					" OR "
					" (IS_IP_PRG_AST=0 AND CFN_MKD_DLTD=0 AND SHOW_ITEM=1 AND IS_DELETED=0 "
					" AND PLN_FLGS&16 !=0  AND HSTRY_ST IN (4,0,1) AND EV_STS IN (7,8,5,4,6))");
	//myprintf("The filter query created inAPPFUNC_SqlitefilterRecordedDownloaded \n");
	return X_OK;


}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordedDownloaded (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in Recorded programs and PDL events that are completely downloaded as
  				well as failed PDL events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordedDownloaded)

    XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
	XULONG planer_flags = 0;
    XBOOL	is_hidden = XFALSE , is_marked_deleted;	/*is program hidden*/
    XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE;
	XULONG	download_stat = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	XBOOL is_failed = XFALSE ;
	XBOOL	is_in_filter = XTRUE;
	XBOOL   marked_deleted;


	/* check for  IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);

	if(isIpvod == XTRUE && stat == X_OK)
	{
		/* here we want to filter in only completely downloaded and failed PDL assets */

		/* filter out deleted items */
	    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, &marked_deleted);
		is_in_filter = (marked_deleted == XTRUE) ? XFALSE : XTRUE;

		if (is_in_filter == XTRUE && stat == X_OK)
		{	/* filter out events that are not 'Download' events */
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &download_stat);
			is_in_filter = (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL) ? XFALSE : XTRUE;
		}

		if ( (is_in_filter == XTRUE) && (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ENDED) && (stat == X_OK ))
		{
			/* completely downloaded events should come in the filter - failed event are returned in the filter from here only*/
			return XTRUE;
		}

		if(is_in_filter == XTRUE && stat == X_OK)
		{
			/* check for failed PDL item */
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FAILED, &is_failed);
		}

		if (is_failed == XTRUE && stat == X_OK )
		{
			/* failed items are in the filter */
			return XTRUE;
		}

		/* not fully downloaded  and not failed, so excluded */
		return XFALSE;

	}

	/* if not IP Vod item, check for recorded item 'as usual'   */
	if(isIpvod == XFALSE && stat == X_OK)
	{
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

		/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    	if (stat == X_OK)
        	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		    	E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);
		if ((stat == X_OK) && ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
			return XFALSE;

		/* check event status */
    	XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

	    return (((event_status == E_XEVENT_STAT_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
              (event_status == E_XEVENT_STAT_RECORDING) ||
              (event_status==E_XEVENT_STAT_FAILED_RECORDING))  ? XTRUE:XFALSE);
	}
	/*for some reason, stat != X_OK, so return false */
	return XFALSE;
}

PRVFUNC XBOOL APPFUNC_SqlitefilterNotHiddenDeletedTemp(XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterNotHiddenDeletedTemp )

	//myprintf("query created in APPFUNC_SqlitefilterNotHiddenDeletedTemp ");

	strcat(filterQ,"SHOW_ITEM=1 AND IS_DLTD=0 AND IS_DELETED=0 AND IS_TEMP=0 AND HSTRY_ST IN (4,0,1)");
	return X_OK;


}

/*----------------------------------------------------------------------------------- */
PRVFUNC XBOOL APPFUNC_filterNotHiddenDeletedTemp (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle)


{

	XDEBUG_DEFINE_FUNC(APPFUNC_filterNotHiddenDeletedTemp)


    XSTATUS	stat = X_OK;

    XBOOL	is_hidden = XFALSE;	/*is program hidden*/
    XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL	is_temp = XFALSE;				/*is program temp */
	XBOOL is_to_del = XFALSE;					/*is program to be deleted (recording,playing)*/

	/*
	3.	Downloaded PDL events
	4.	Queued PDL events
	8.     Failed PDL
	5.	Downloaded xPush events
	1.	Completed recordings.
	2.	Booked recordings
	6.	Failed recordings
	7.	Partial recordings

	*/


	/* Dont want hidden items*/



		if (stat == X_OK)
			{
					stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
					if ((stat == X_OK) && (is_hidden == XTRUE))
							{
								return XFALSE;
							}
			}


		if (stat == X_OK)
			{
				stat = CATALOG_IsToBeDeletedItem (cat_handle, prog_handle, &is_to_del);
				if ((stat == X_OK) && (is_to_del == XTRUE))
					{
						return XFALSE;
					}
			}
		if (stat == X_OK)
			{

				stat=CATALOG_IsDeletedItem(cat_handle, prog_handle, &is_deleted);
				if ((stat == X_OK) && (is_deleted == XTRUE))
				{
					return XFALSE;
				}
			}


		if (stat == X_OK)
			{
				stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_temp);
				if ((stat == X_OK) && (is_temp == XTRUE) )
						{
							return XFALSE;
						}
			}
					/* we don't check history-only events */
		if (stat == X_OK )
			{
					stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

					if ((stat == X_OK) &&
											(history_state == E_XHISTORY_STATE_SAVED ||
											history_state == E_XHISTORY_STATE_SAVING))
							{
								return XFALSE;
							}
			}

		if(stat == X_OK)
			return XTRUE;
		else
			return XFALSE;

}

PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedDownloadedNonFailed(XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterNotHiddenDeletedTemp )


	strcat(filterQ,"(IS_IP_PRG_AST=1 AND IS_DLTD=0 AND IS_FAILED=0 AND DNL_BK_ST=5) "
					" OR "
					" (IS_IP_PRG_AST=0 AND CFN_MKD_DLTD=0 AND SHOW_ITEM=1 AND IS_DELETED=0 AND HSTRY_ST IN (4,0,1) AND PLN_FLGS&16 !=0 AND EV_STS IN (7,8))");
	return X_OK;


}


/*------------------------------------------------------------------------------------------------------------ */

PRVFUNC XBOOL APPFUNC_filterRecordedDownloadedNonFailed(XCATHANDLE cat_handle,
/*!<
  \Description: Filter function filters in Recorded programs and PDL events that are completely downloaded .Does not
  				include failed PDL events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/										XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordedDownloadedNonFailed)

    XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
	XULONG planer_flags = 0;
    XBOOL	is_hidden = XFALSE , is_marked_deleted;	/*is program hidden*/
    XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE;
	XULONG	download_stat = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	XBOOL is_failed = XFALSE ;
	XBOOL	is_in_filter = XTRUE;
	XBOOL   marked_deleted;


	/* check for  IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);

	if(isIpvod == XTRUE && stat == X_OK)
	{
		/* here we want to filter in only completely downloaded and non-failed PDL assets */

		/* filter out deleted items */
	    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, &marked_deleted);
		is_in_filter = (marked_deleted == XTRUE) ? XFALSE : XTRUE;

		if (is_in_filter == XTRUE && stat == X_OK)
		{	/* filter out events that are not 'Download' events */
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &download_stat);
			is_in_filter = (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL) ? XFALSE : XTRUE;
		}

		if ( (is_in_filter == XTRUE) && (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ENDED) && (stat == X_OK ))
		{
			/* completely downloaded events should come in the filter  */

			/* check for failed PDL item */
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FAILED, &is_failed);
		 	if (stat == X_OK)
		 	{
		 		return((is_failed == XTRUE)?XFALSE:XTRUE);

			}

		}
		/* not fully downloaded .so excluded*/
		return XFALSE;

	}


	/* if not IP Vod item, check for recorded item 'as usual'   */
	if(isIpvod == XFALSE && stat == X_OK)
	{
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

		/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    	if (stat == X_OK)
        	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		    	E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);
		if ((stat == X_OK) && ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
			return XFALSE;

		/* check event status */
    	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

		if ((stat == X_OK)&& ((event_status == E_XEVENT_STAT_RECORDED) ||
              				(event_status == E_XEVENT_STAT_PARTIAL_RECORDED))){
              return XTRUE;

		}

	}
	return XFALSE;


}
PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedAndDownloadedViewed (XCATHANDLE cat_handle,char* filterQ)
{
	XUCHAR Pquery[MAX_FILTER_SORT_QUERY_LEN]="\0";
	XUCHAR subQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";

	memset(Pquery,'\0',MAX_FILTER_SORT_QUERY_LEN);
	memset(subQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);
	strcat((char*)Pquery,"(");
	APPFUNC_SqlitefilterRecordedDownloaded(cat_handle,(char*)subQuery);
	strcat((char*)Pquery,(char*)subQuery);
	strcat((char*)Pquery,")");
	strcat((char*)Pquery," AND (IS_VWD=1 OR CA_VWD=1)");
	strcat(filterQ,(char*)Pquery);

	return X_OK;


}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordedAndDownloadedViewed (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in recorded and downloaded events that are marked as viewed.
			This is like the E_XFILTER_VIEWED filter but viewed PDL assets are included. Downloading events
			that are viewed are not included. Implemented for the DBS PDL CR 316.
  \Parameters:
	  \- cat_handle :
	  \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat;
	XBOOL is_in_filter = XFALSE;
    XCHAR	event_ext_status = 0;

	is_in_filter = APPFUNC_filterRecordedDownloaded(cat_handle, prog_handle);

	/* if recorded or downloaded then check if it is viewed */
	if (XTRUE == is_in_filter)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, (XULONG *) & event_ext_status);

		if (stat != X_OK)
        	return XFALSE;

		if((EXT_STAT_IS_VIEWED(event_ext_status) == XTRUE) ||
			(EXT_STAT_IS_CA_VIEWED(event_ext_status) == XTRUE)){
			is_in_filter = XTRUE;
		}
		else {
			is_in_filter = XFALSE;
		}

	}
    return is_in_filter;
}


PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedDownloadedDownloadingNonFailedandViewed (XCATHANDLE cat_handle,char * filterQ)
{
	XUCHAR Pquery[MAX_FILTER_SORT_QUERY_LEN]="\0";
	XUCHAR subQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";

	memset(Pquery,'\0',MAX_FILTER_SORT_QUERY_LEN);
	memset(subQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);


	strcat((char*)Pquery,"(");
	APPFUNC_SqlitefilterRecordedDownloadedDownloadingandNonFailed(cat_handle,(char*)subQuery);
	strcat((char*)Pquery,(char*)subQuery);
	strcat((char*)Pquery,")");
	strcat((char*)Pquery," AND IS_VWD=1");
	strcat(filterQ,(char*)Pquery);

	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordedDownloadedDownloadingNonFailedandViewed (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle)

{

	XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordedDownloadedDownloadingNonFailedandViewed)

    XSTATUS	stat = X_OK;
    XBOOL   isViewed = XFALSE;
    if( APPFUNC_filterRecordedDownloadedDownloadingandNonFailed(cat_handle,prog_handle) == XTRUE)
    {
    	 stat = XCATALOG_GetPropBool( cat_handle,prog_handle,
		 						E_XCATALOG_PROP_VIEWED,&isViewed);
	  if( isViewed==XFALSE ||stat!=X_OK)
	  {
		return XFALSE;
	  }

    }
	return(isViewed);
}
/*.....................................................................................................................................*/

PRVFUNC XBOOL APPFUNC_SqlitefilterRecordedDownloadedDownloadingandNonFailed (XCATHANDLE cat_handle,char* filterQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterRecordedDownloadedDownloadingandNonFailed )


	strcat(filterQ,"(IS_IP_PRG_AST=1 AND IS_DLTD=0 AND IS_FAILED=0 AND (DNL_BK_ST=5 OR (DNL_BK_ST !=0 AND CNT_PRTL_ST IN (3,2,4)))) "
					" OR "
					" (IS_IP_PRG_AST=0 AND CFN_MKD_DLTD=0 AND SHOW_ITEM=1 AND HSTRY_ST IN (4,0,1) AND PLN_FLGS&16 !=0 AND EV_STS IN (7,8,5,4,6))");


//	myprintf("The filter query created inAPPFUNC_SqlitefilterRecordedDownloaded \n");
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordedDownloadedDownloadingandNonFailed (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle)

/*!<
  \Description: Filter function filters in Recorded programs and PDL events that are playable
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordedDownloadedDownloadingandNonFailed)

    XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
	XULONG planer_flags = 0;
    XBOOL	is_hidden = XFALSE , is_marked_deleted;	/*is program hidden*/
    XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE;
	XULONG	download_stat = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	XBOOL is_failed = XFALSE ;
	XBOOL	is_in_filter = XTRUE;
	XBOOL   marked_deleted;
	XULONG	cont_stat = E_XCONTENT_STATUS_ILLEGAL;


	/* check for  IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);

	if(isIpvod == XTRUE && stat == X_OK)
	{
		/* here we want to filter in only completely downloaded and failed PDL assets */

		/* filter out deleted items */
	    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, &marked_deleted);
		is_in_filter = (marked_deleted == XTRUE) ? XFALSE : XTRUE;

		if (is_in_filter == XTRUE && stat == X_OK)
		{	/* filter out events that are not 'Download' events */
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &download_stat);
			is_in_filter = (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL) ? XFALSE : XTRUE;
		}

		if(is_in_filter == XTRUE && stat == X_OK)
		{
			/* check for failed PDL item */
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FAILED, &is_failed);
			if (is_failed == XTRUE || stat != X_OK )
			{
				/* failed items are NOT in the filter */
				return XFALSE;
			}
			if ( (is_in_filter == XTRUE) && (download_stat != E_XDOWNLOAD_BOOKING_STATUS_ENDED) )
			{	/* filter in only events that have some content */
					stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, &cont_stat);
					if(stat==X_OK)
					{
						is_in_filter = ( (cont_stat == E_XCONTENT_STATUS_ALL)		||
									 (cont_stat == E_XCONTENT_STATUS_PARTIAL)	||
									 (cont_stat == E_XCONTENT_STATUS_CORRUPTED)) ? XTRUE : XFALSE;
					}
					else
					{
					  return  XFALSE;
					}
			}
			return( is_in_filter);

			}

		/* not fully downloaded  and not failed, so excluded */
		return XFALSE;

	}

	/* if not IP Vod item, check for recorded item 'as usual'   */
	if(isIpvod == XFALSE && stat == X_OK)
	{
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

		/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    	if (stat == X_OK)
        	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		    	E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);
		if ((stat == X_OK) && ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
			return XFALSE;

		/* check event status */
    	XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

	    return (((event_status == E_XEVENT_STAT_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
              (event_status == E_XEVENT_STAT_RECORDING) ||
              (event_status==E_XEVENT_STAT_FAILED_RECORDING))  ? XTRUE:XFALSE);
	}
	/*for some reason, stat != X_OK, so return false */
	return XFALSE;
}


PRVFUNC XLONG APPFUNC_SqlitesortVisibilityWindow (char* sortQ)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitesortVisibilityWindow)


	/*Compare in the order
	  E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME,(latest is first,earliest is last)
	  E_XCATALOG_PROP_RECORD_TIME,(latest is first,earliest is last)
	  E_XCATALOG_PROP_PROGRAM_ID,(smaller id first)*/
//	 myprintf("In APPFUNC_SqlitesortVisibilityWindow()\n");

	strcat(sortQ,"PLN_VIS_TM DESC,REC_TM DESC,ROW_ID DESC");
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortVisibilityWindow (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2)
/*!<
  \Description: sort order:
      sort by E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME (latest is first earliest is last), then by
	  E_XCATALOG_PROP_RECORD_TIME (latest is first earliest is last), then by prog_id (smaller id first)

  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortVisibilityWindow)

	XSTATUS stat = X_OK;
	XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL;
	XPROGRAM_ID progId2 = XPROGRAM_ID_ILLEGAL;
	XTIME recordTime1 = XTIME_NULL;
	XTIME recordTime2 = XTIME_NULL;
	XTIME plannerVisibilityTime1 = XTIME_NULL;
	XTIME plannerVisibilityTime2 = XTIME_NULL;
	int plannerVisibilityTimeCompResult = 0;
	int recordTimeCompResult = 0;

	/* compare by E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME value */
	stat = XCATALOG_GetPropNumber(cat_handle, progHandle1,
		E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(plannerVisibilityTime1.time));
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) {

//		myprintf("prog handle %d: cant read visibility time, return 9",progHandle1);
		return 0;

	}

	stat = XCATALOG_GetPropNumber(cat_handle, progHandle2,
		E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(plannerVisibilityTime2.time));
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) {

		//myprintf("prog handle %d: cant read visibility time, return 9",progHandle2);

		return 0;
		}

	plannerVisibilityTimeCompResult = TDATE_Compare(plannerVisibilityTime1, plannerVisibilityTime2);

	if (plannerVisibilityTimeCompResult != 0)
		return ((-1) * plannerVisibilityTimeCompResult);

	/* compare by E_XCATALOG_PROP_RECORD_TIME value */
	stat = XCATALOG_GetPropNumber(cat_handle, progHandle1,
		E_XCATALOG_PROP_RECORD_TIME, &(recordTime1.time));
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK){

//		myprintf("SABITHA :READ ERROR for proghandle %d \n",progHandle1);
		return 0;

		}

	stat = XCATALOG_GetPropNumber(cat_handle, progHandle2,
		E_XCATALOG_PROP_RECORD_TIME, &(recordTime2.time));
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) {

//		myprintf("SABITHA :READ ERROR for proghandle %d \n",progHandle2);

		return 0;
		}

	recordTimeCompResult = TDATE_Compare(recordTime1, recordTime2);
//	myprintf(" SABITHA : pgm handle1:%d ,rectime1 %d,prgmhandle2 :%d ,rectime2 %d result:%d\n", progHandle1,
//		recordTime1.time,progHandle2,recordTime2.time,recordTimeCompResult);

	if (recordTimeCompResult != 0)
		return ((-1) * recordTimeCompResult);

	/* compare by prog_id */
	stat = XCATALOG_GetPropNumber(cat_handle, progHandle1,
		E_XCATALOG_PROP_PROGRAM_ID, &progId1);
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) return 0;

	stat = XCATALOG_GetPropNumber(cat_handle, progHandle2,
		E_XCATALOG_PROP_PROGRAM_ID, &progId2);
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) return 0;

	if (progId1 != progId2)
        return ((progId1 < progId2) ? 1 : -1);

	return 0;
}



PUBFUNC int Sqlite_sortEventNameAZ(void *foo, int len, void * data1, int len2, void *data2)
{


XDEBUG_DEFINE_FUNC(Sqlite_sortEventNameAlpbhabetical)
	int	i = 0;
	XUCHAR	eventName1[MW_MAX_EVENT_NAME + 1] ="\0";
	XUCHAR	eventName2[MW_MAX_EVENT_NAME + 1];	/* programs names */
	int subStringStartIndex1 = 0;
	int subStringStartIndex2 = 0;
	int subStringLen1 = 0;
	int subStringLen2 = 0;
	int strcmpResult;

	int intValueOfChar1 = 0;
	int intValueOfChar2 = 0;


	//myprintf("Inside Sqlite_sortEventNameAZ collation function\n");

	memset(eventName1,'\0',MW_MAX_EVENT_NAME + 1);
	memset(eventName2,'\0',MW_MAX_EVENT_NAME + 1);

	memcpy((char*)eventName1,(char*)data1,len);
	memcpy((char*)eventName2,(char*)data2,len2);



		/* get the event name sub-string that we need to sort by */
		APPFUNC_GetDvbSortSubStringBoundaries(eventName1, sizeof(eventName1),
			&subStringStartIndex1, &subStringLen1);

		APPFUNC_GetDvbSortSubStringBoundaries(eventName2, sizeof(eventName2),
			&subStringStartIndex2, &subStringLen2);

		if ((subStringLen1 < 1) && (subStringLen2 >= 1)) /* check if the sub-string is empty */
			return -1;

		if ((subStringLen2 < 1) && (subStringLen1 >= 1)) /* check if the sub-string is empty */
			return 1;

		/* convert the first char in each sub-string to upper case */
		if (islower(eventName1[subStringStartIndex1]))
			eventName1[subStringStartIndex1] =
				(XUCHAR)toupper(eventName1[subStringStartIndex1]); /* convert to uppercase */

		if (islower(eventName2[subStringStartIndex2]))
			eventName2[subStringStartIndex2] =
				(XUCHAR)toupper(eventName2[subStringStartIndex2]); /* convert to uppercase */

		/* compare the first char of sub-string 1 to the first char of sub-string 2 by this sorting role:PPFUNC_GetDvbSortSubStringBoundaries
		first A-Z (not case sensetive) then-
		all character smaller then A, and last-
		all characters bigger then Z */
		intValueOfChar1 = eventName1[subStringStartIndex1];
		intValueOfChar2 = eventName2[subStringStartIndex2];

		/* if one of the chars is in the values 'A'...'Z', change (remap) the int value of this char to the range (-26)...(-1)
		this way the letter A-Z will be "smaller" then the other character as requested by the sort role above */
		if ((intValueOfChar1 >= (int)'A') && (intValueOfChar1 <= (int)'Z'))
			intValueOfChar1 -= ((int)'Z' + 1);

		if ((intValueOfChar2 >= (int)'A') && (intValueOfChar2 <= (int)'Z'))
			intValueOfChar2 -= ((int)'Z' + 1);

		if (intValueOfChar1 < intValueOfChar2)
			return -1;
		else if (intValueOfChar1 > intValueOfChar2)
			return 1;

		/* the first 2 chars of the sub-string are equal, call strcmp to compare the rest of the sub-strings */

		/* convert all the rest of the letters in the sub-strings to upper case */
		for (i = subStringStartIndex1 + 1 ; i< subStringStartIndex1 + subStringLen1 ; i++)
			if (islower(eventName1[i]))
				eventName1[i] = (XUCHAR)toupper(eventName1[i]); /* convert to uppercase */

		for (i = subStringStartIndex2 + 1 ; i< subStringStartIndex2 + subStringLen2 ; i++)
			if (islower(eventName2[i]))
				eventName2[i] = (XUCHAR)toupper(eventName2[i]); /* convert to uppercase */

		/* put '\0' at the end of the sub-strings (for strcmp to work right) */
		eventName1[subStringStartIndex1 + subStringLen1] = '\0';
		eventName2[subStringStartIndex2 + subStringLen2] = '\0';

		strcmpResult = strcmp((char*) &(eventName1[subStringStartIndex1]),
			(char*) &(eventName2[subStringStartIndex2]));
		if (strcmpResult < 0){

			//myprintf("SABITHA collate stat3 strcmpResult < 0) ");
			return -1;

		}
		if (strcmpResult > 0)
		{
			//myprintf("SABITHA collate stat3 strcmpResult > 0");

			return 1;
		}

		return 0;




}



PRVFUNC XLONG APPFUNC_SqlitesortBoxOfficeAZ (char* sortQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitesortBoxOfficeAZ)

	strcat(sortQ,"EV_NAME COLLATE EvNameAZ,PLN_VIS_TM DESC,ROW_ID" );
	return X_OK;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortBoxOfficeAZ ( XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2)
/*!<
  \Description:
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_sortBoxOfficeAZ)

   	XSTATUS stat1 = X_OK;
   	XSTATUS stat2 = X_OK;
	XBOOL isInitialized1 = XFALSE;
	XBOOL isInitialized2 = XFALSE;
	XUCHAR eventName1[MW_MAX_EVENT_NAME + 1];
	XUCHAR eventName2[MW_MAX_EVENT_NAME + 1];
	int subStringStartIndex1 = 0;
	int subStringStartIndex2 = 0;
	int subStringLen1 = 0;
	int subStringLen2 = 0;
	int intValueOfChar1 = 0;
	int intValueOfChar2 = 0;
	int strcmpResult = 0;
	XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL;
	XPROGRAM_ID progId2 = XPROGRAM_ID_ILLEGAL;
	XTIME plannerVisibilityTime1 = XTIME_NULL;
	XTIME plannerVisibilityTime2 = XTIME_NULL;
	int plannerVisibilityTimeCompResult = 0;
	int i = 0;

//	myprintf("APPFUNC_sortBoxOfficeAZ called \n");

    /* check the event names are initialized */
    stat1 = XINFO_Is_Initialized(cat_handle, progHandle1,
		E_XCATALOG_PROP_EVENT_NAME, &isInitialized1);
    if ((stat1 != X_OK) || (isInitialized1 == XFALSE)){


	    return 1;

    }
    stat2 = XINFO_Is_Initialized(cat_handle, progHandle2,
		E_XCATALOG_PROP_EVENT_NAME, &isInitialized2);
    if ((stat2 != X_OK) || (isInitialized2 == XFALSE)){

	    return -1;
    }

    /* get the event names */
	stat1 = XCATALOG_GetPropString (cat_handle, progHandle1,
		E_XCATALOG_PROP_EVENT_NAME, eventName1);
	if (stat1 != X_OK){

		return 1;

	}
    stat2 = XCATALOG_GetPropString (cat_handle, progHandle2,
		E_XCATALOG_PROP_EVENT_NAME, eventName2);
	if (stat2 != X_OK){

		return -1;
		}
	/* get the event name sub-string that we need to sort by */
	APPFUNC_GetDvbSortSubStringBoundaries(eventName1, sizeof(eventName1),
		&subStringStartIndex1, &subStringLen1);

	APPFUNC_GetDvbSortSubStringBoundaries(eventName2, sizeof(eventName2),
		&subStringStartIndex2, &subStringLen2);

		if ((subStringLen1 < 1) && (subStringLen2 >= 1)) /* check if the sub-string is empty */
		{
			return -1;

		}

		if ((subStringLen2 < 1) && (subStringLen1 >= 1)) /* check if the sub-string is empty */
		{

			return 1;

		}

		/* convert the first char in each sub-string to upper case */
		if (islower(eventName1[subStringStartIndex1]))
			eventName1[subStringStartIndex1] =
				(XUCHAR)toupper(eventName1[subStringStartIndex1]); /* convert to uppercase */

		if (islower(eventName2[subStringStartIndex2]))
			eventName2[subStringStartIndex2] =
				(XUCHAR)toupper(eventName2[subStringStartIndex2]); /* convert to uppercase */

		/* compare the first char of sub-string 1 to the first char of sub-string 2 by this sorting role:PPFUNC_GetDvbSortSubStringBoundaries
		   first A-Z (not case sensetive) then-
		   all character smaller then A, and last-
		   all characters bigger then Z */
		intValueOfChar1 = eventName1[subStringStartIndex1];
		intValueOfChar2 = eventName2[subStringStartIndex2];

		/* if one of the chars is in the values 'A'...'Z', change (remap) the int value of this char to the range (-26)...(-1)
		   this way the letter A-Z will be "smaller" then the other character as requested by the sort role above */
		if ((intValueOfChar1 >= (int)'A') && (intValueOfChar1 <= (int)'Z'))
			intValueOfChar1 -= ((int)'Z' + 1);

		if ((intValueOfChar2 >= (int)'A') && (intValueOfChar2 <= (int)'Z'))
			intValueOfChar2 -= ((int)'Z' + 1);

		if (intValueOfChar1 < intValueOfChar2){
			return -1;
		}
		else if (intValueOfChar1 > intValueOfChar2)
		{

			return 1;

		}

		/* the first 2 chars of the sub-string are equal, call strcmp to compare the rest of the sub-strings */

		/* convert all the rest of the letters in the sub-strings to upper case */
		for (i = subStringStartIndex1 + 1 ; i< subStringStartIndex1 + subStringLen1 ; i++)
			if (islower(eventName1[i]))
				eventName1[i] = (XUCHAR)toupper(eventName1[i]); /* convert to uppercase */

		for (i = subStringStartIndex2 + 1 ; i< subStringStartIndex2 + subStringLen2 ; i++)
			if (islower(eventName2[i]))
				eventName2[i] = (XUCHAR)toupper(eventName2[i]); /* convert to uppercase */

		/* put '\0' at the end of the sub-strings (for strcmp to work right) */
		eventName1[subStringStartIndex1 + subStringLen1] = '\0';
		eventName2[subStringStartIndex2 + subStringLen2] = '\0';

		strcmpResult = strcmp((char*) &(eventName1[subStringStartIndex1]),
				(char*) &(eventName2[subStringStartIndex2]));
		if (strcmpResult < 0){

			return -1;

		}
		if (strcmpResult > 0)
		{

			return 1;
		}

		/* the sub-strings are identical, compare by E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME value */
		stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1,
				E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(plannerVisibilityTime1.time));

		stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2,
				E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(plannerVisibilityTime2.time));
		XDEBUG_ASSERT(stat1 == X_OK && stat2 == X_OK);
		if ((stat1 != X_OK) || (stat2 != X_OK)){
			return 0;

		}

		plannerVisibilityTimeCompResult = TDATE_Compare(plannerVisibilityTime1, plannerVisibilityTime2);

		if (plannerVisibilityTimeCompResult != 0)
			return ((-1)*plannerVisibilityTimeCompResult);

		/* compare by prog_id */
		stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1,
				E_XCATALOG_PROP_PROGRAM_ID, &progId1);
		stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2,
				E_XCATALOG_PROP_PROGRAM_ID, &progId2);
		XDEBUG_ASSERT((stat1 == X_OK) && (stat2 == X_OK));
		if ((stat1 != X_OK) || (stat2 != X_OK)) return 0;

		if (progId1 != progId2){


			return ((progId1 < progId2) ? -1 : 1);

			}

		return 0;
	}

PRVFUNC XBOOL APPFUNC_SqlitefilterRecordAndMarkDeleted(XCATHANDLE cat_handle,char* filterQ)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_SqlitefilterRecordAndMarkDeleted )


	strcat(filterQ,"HSTRY_ST IN (4,0,1) AND ((IS_IP_PRG_AST=1 AND  DNL_BK_ST != 0)"
					"OR ((SHOW_ITEM=1 OR IS_RB=1)	AND SRGY_REC=1 AND INT_REC_ST !=0))" );


//	myprintf("query created in APPFUNC_SqlitefilterRecordAndMarkDeleted ");
	return X_OK;
}
/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordAndMarkDeleted( XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle)
{
/*!<
  \Description: All items that are within the record category (past, present, future) and events
  marked for deletion
  \Parameters:
      \- msg :
  \Returns:
\*----------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordAndMarkDeleted)

	XBOOL is_hidden = XFALSE;				/*is program hidden*/
	XBOOL is_conf = XTRUE;					/*is conflict exist-return value*/
	XSTATUS stat = X_OK;					/*function status*/
	XBOOL is_strategy_record = XFALSE;		/*is record strategy*/
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isReviewBuffer = XFALSE;
	XBOOL isIpvod = XFALSE;
	XULONG   downloadStat=E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;



		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *)&history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			return XFALSE;
		}

              /* filter out events that are not 'Download' events */
		if (stat == X_OK){
		    stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		    if(isIpvod == XTRUE && stat == X_OK) {
			    stat = XCATALOG_GetPropNumber( cat_handle,
			                                   prog_handle,
			                                   E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
			                                   &downloadStat);
			    if ((stat == X_OK) && (downloadStat != E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL)) {
			         return XTRUE;
			    }
		    }
		}


	/*if program is hidden ignore it*/

    if (stat == X_OK)
    	{
			stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
			if ((stat == X_OK) && (is_hidden == XTRUE)) {
		/*RajavelS - 13APR2009 - RB events need to be included in the filter for AMS */
				stat = CATALOG_IsReviewBufferItem(cat_handle, prog_handle, &isReviewBuffer);
				if((stat == X_OK) && (isReviewBuffer == XFALSE))
				{
			    	is_conf = XFALSE;
				}
			}
    	}


    if ((stat == X_OK) && (is_conf == XTRUE))
    {
        stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &is_strategy_record);

        if ((stat == X_OK) && (is_strategy_record == XFALSE))
        {
            is_conf = XFALSE;
        }
    }

	if ((stat == X_OK) && (is_conf == XTRUE)) {
	    if (EVENT_InNoRecordState(cat_handle, prog_handle)) {
	        is_conf = XFALSE;
	    }
	}

      if(stat != X_OK) {
	  	is_conf = XFALSE;
      	}

	return is_conf;

}



PRVFUNC XBOOL APPFUNC_SqliteFilterRecordedAllNonSeriesLink(XCATHANDLE cat_handle,char *filterQ)
{
	XUCHAR Pquery[MAX_FILTER_SORT_QUERY_LEN]="\0";
	XUCHAR subQuery[MAX_FILTER_SORT_QUERY_LEN]="\0";

	memset(Pquery,'\0',MAX_FILTER_SORT_QUERY_LEN);
	memset(subQuery,'\0',MAX_FILTER_SORT_QUERY_LEN);

	APPFUNC_SqliteFilterRecord(cat_handle,(char*)subQuery);
	strcat((char*)Pquery,(char*)subQuery);

	strcat((char*)Pquery," AND (IS_CNCELD=0 AND IS_TEMP=0 AND BKNG_TYP&258 != 258 AND BKNG_TYP&4!=4 AND EV_STS IN(4,5,6,7,8)");

#ifndef XTVSER_CONFIG_DISPLAY_DISAPPEARED
	strcat((char*)Pquery," AND IS_DSAPRD=0)");
#else
	strcat((char*)Pquery," AND (EV_STS=6 OR IS_DSAPRD=0))");

#endif

	strcat(filterQ,(char*)Pquery);
//	myprintf("Filter query created in APPFUNC_SqliteFilterRecordedAllNonSeriesLink is %s \n",Pquery);
	return X_OK;
}
/*----------------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterRecordedAllNonSeriesLink(XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle)
/*!<
  \Description:filter function filters in Non-Series Link events in Recorded Programs.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_FilterRecordedAllNonSeriesLink)

    XEVENT_STATUS	event_status;
    XSTATUS			stat = X_OK;
    XBOOL			is_series = XFALSE;
    XBOOL			is_recorded = XFALSE;
    XBOOL			is_estatus = XFALSE;
    XULONG  		booking_type = F_XBOOKING_TYPE_UNDEF ;
    XBOOL   		is_not_push = XFALSE;
    XBOOL 			is_cancelled=XFALSE;
    XBOOL 			is_Disappear = XFALSE;			/*is program disappeared */
    XBOOL 			is_Temp = XFALSE;
    XBOOL 			is_Failed = XFALSE;

	if (stat == X_OK)
		is_recorded = APPFUNC_FilterRecord (cat_handle, prog_handle);


	/* checking for series link  */
	/*  filter out canceled events */
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_CANCELLED, &is_cancelled );

	if ((stat == X_OK) && (is_cancelled == XTRUE)) {
		return  XFALSE;
	}

    /*we don't check disappeared programs*/
    if (stat == X_OK)
        stat = CATALOG_IsDisappearedItem (cat_handle,
			prog_handle, &is_Disappear);

#ifndef XTVSER_CONFIG_DISPLAY_DISAPPEARED
    if ((stat == X_OK) && (is_Disappear == XTRUE)) {
        return  XFALSE;
    }
#else
	/* in this case, we'll display disappeared series events that are failed */
    is_Failed = EVENT_IsFailed(cat_handle, prog_handle);
    if ((stat == X_OK) && (is_Disappear == XTRUE) && (is_Failed == XFALSE))
	{
		 return  XFALSE;
	}
#endif /*  ! XTVSER_CONFIG_DISPLAY_DISAPPEARED */

    	if (stat == X_OK)

        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_Temp);
	if ( (stat == X_OK) && (is_Temp == XTRUE))
	   return  XFALSE;

	/*get booking type */
	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,	E_XCATALOG_PROP_BOOKING_TYPE, &booking_type);

    if(stat == X_OK)
	{
		if((booking_type & (F_XBOOKING_TYPE_RECURRING | F_XBOOKING_TYPE_SERIES)) == (F_XBOOKING_TYPE_RECURRING | F_XBOOKING_TYPE_SERIES))
		{
			 is_series  = XTRUE;
		}

        /*push events should not be in this filter*/
        if((booking_type & F_XBOOKING_TYPE_PUSH) != F_XBOOKING_TYPE_PUSH)
        {
			is_not_push = XTRUE;

		}
	}

	if (stat == X_OK)
	{
	        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
				E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
	}

	if (stat == X_OK)
	{
		if ((event_status == E_XEVENT_STAT_RECORDED)    ||
			(event_status == E_XEVENT_STAT_PARTIAL_RECORDED)    ||
			(event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
			(event_status == E_XEVENT_STAT_RECORDING) ||
			(event_status == E_XEVENT_STAT_FAILED_RECORDING))
		{
			is_estatus = XTRUE;
		}
	}

	if (stat != X_OK)
		return XFALSE;

  	return ( (is_recorded && is_estatus && !(is_series) && is_not_push ) ? XTRUE : XFALSE );
}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortKoreanAlphabetically(XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle1,
										 XPROGHANDLE prog_handle2)
/*!<
  \Description: Sort the list alphabetically first and in the case of equal
				names - according to the status
  \Parameters:
      \- cat_handle :
      \- prog_handle1 :
      \- prog_handle2 :
  \Returns: -1, 0, or 1 if the first program is less then, equal, or greater
			then second
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_sortKoreanAlphabetically)

    XSTATUS	stat1, stat2;
    XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL, progId2 = XPROGRAM_ID_ILLEGAL;
    XUCHAR	name1[MW_MAX_EVENT_NAME + 1], name2[MW_MAX_EVENT_NAME + 1];	/* programs names */
    XBOOL	is_state_active1 = XFALSE, is_state_active2 = XFALSE; /* to indicate if we are in the specified state */
    int	compare = 0 /* the compare results */;
    int	start1 = 0, start2 = 0;

    stat1 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    if (progId1 == progId2) /*same program*/
        return 0;

    /* check if name is initialized */

    stat1 = XINFO_Is_Initialized(cat_handle, prog_handle1, E_XCATALOG_PROP_EVENT_NAME,
		&is_state_active1);
    stat2 = XINFO_Is_Initialized(cat_handle, prog_handle2, E_XCATALOG_PROP_EVENT_NAME,
		&is_state_active2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    if (! is_state_active1) {
        if (! is_state_active2)	/* both are not initialized */
            return 0;
        else
            return -1; /* only the first was not initialized */
    }
    else if (! is_state_active2)	/* only the second was not initialized */
        return 1;


    /* check name alphabeticall order */

    stat1 = XCATALOG_GetPropString (cat_handle,
		prog_handle1, E_XCATALOG_PROP_EVENT_NAME, name1);
    stat2 = XCATALOG_GetPropString (cat_handle,
		prog_handle2, E_XCATALOG_PROP_EVENT_NAME, name2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    /* look for the sort start/end chars in each name and convert to uppercase -
		sort is not case-sensitive */
									 /* Add Unicode support, In case of unicode string no Delimiter */
	if ((name1[0] != X_DVB_UNICODE_CONTROL_CHAR) &&		   /* Both ASCII */
		(name2[0] != X_DVB_UNICODE_CONTROL_CHAR))
	{
      compare = strcmp((char *) & name1[start1], (char *) & name2[start2]);
	}
	else if ((name1[0] == X_DVB_UNICODE_CONTROL_CHAR) &&	   /* Both UNICODE */
		     (name2[0] == X_DVB_UNICODE_CONTROL_CHAR))
	{

				return 0;
                //compare =  ASCIIKoreanUNIcodeCharSort(name1, name2);
	}
	                       /*Only one is UNICODE*/
	else
	{
		if (name1[0] == X_DVB_UNICODE_CONTROL_CHAR)		  /* then name2 is ascii (lower)*/
		{
		   		compare = -1;
		}
		else
		{												  /* then name1 is ascii (lower)*/
		   		compare = 1;
		}

		/*XDEBUG_ERR1_3("UNICODE - ASCII compare: = name1 %x name2 0x%x return %d",name1[0], name2[0], compare  );*/

	}

    if (compare < 0)
        return -1;
    if (compare > 0)
        return 1;

	return 0;
}

#if 0
/*static function is not called from any where*/
/*Only place that is called in APPFUNC_sortKoreanAlphabetically, but under comment*/
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG  ASCIIKoreanUNIcodeCharSort(XUCHAR *name1, XUCHAR *name2)
/*!<
\Description: Korean UNICODE sort
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC(ASCIIKoreanUNIcodeCharSort)
   int    str_is_ascii;
   XLONG  compare;
   int found;
   int i;
   int str1len;
   compare = 0;
   found = 0;

   i=0;


/*   for (i = 0;  i < XSTRING_StrLenInBytes(name1); i ++)*/
   str1len = XSTRING_StrLenInBytes(name1);
   while (!found)
   {
											  /* Unicode struct is:                                  */
											  /*       0x11, w1h, w1l, w2h, w2l, .... ,wnh , wnl, 0x0, 0x0  */
											  /* byte  0	 1	  2	   3	4		   2n+1	 2n+2 2n+3 2n+4 */

       if (name1[i] != name2[i])		  /* find the first charecter which is different */
	   {

		  found = 1;

          if ((i&1) == 0)	 /* Second byte of the couple -> set the address to the first byte*/
      	  i -= 1;

   		  if (name1[i] == 0 ) 					/* 1 - name1[i] is ascii */
   		     str_is_ascii = 1;
          else
   		     str_is_ascii = 0;

   		  if (name2[i] == 0 ) 					/* 2 - name1[i] is ascii */
   		     str_is_ascii |= 2;


   		  switch (str_is_ascii)
   		  {
   		       case 3:				    /* Both ASCII */
   			         {
   		                int str_is_symbol;

                  		if ((!isalpha(name1[i+1]))&&(!isdigit(name1[i+1])))  					/* 1 - name1[i] is Symbol */
   			   			   str_is_symbol=1;
   					    else
   			   			   str_is_symbol=0;

                		if ((!isalpha(name2[i+1]))&&(!isdigit(name2[i+1]))) 					/* 2 - name2[i] is Symbol */
   			   			   str_is_symbol|=2;

   					    switch (str_is_symbol)
   						{
   							 case 0:			  /* Both not symbols */
   								  if (isalpha (name1[i+1]) && isalpha (name2[i+1]))	  /* Both characters */
   								  {
   									 char ch1, ch2;

   									 if (islower( name1[i+1]))
   									    ch1 = toupper (name1[i+1]);
   								     else
   									    ch1 = name1[i+1];

   							         if (islower( name2[i+1]))
   									    ch2 = toupper (name2[i+1]);
   								     else
   									    ch2 = name2[i+1];

   									 if (ch1 == ch2)
   										compare = name1[i+1] - name2[i+1];
   									 else
   									    compare = ch1 - ch2;

   						          }
   								  else
   									 compare = name1[i+1] - name2[i+1];

   						          break;

   					         case 1:			  /* name1[i] is symbol -> name2 is higher */
   						          compare = 1;
   								  break;

   						     case 2:			  /* name2[i] is symbol -> name1 is higher */
   								  compare = -1;
   						          break;

   						     case 3:			  /* Both Symbols */
   			   			          compare = name1[i+1] - name2[i+1];
   						          break;

   			            } /* switch (str_is_symbol)*/
   		             }  /* case 3: */
   		             break;

   					 case 1:					/* name1 ascii, name2 Korean */
   						    if (isalpha(name1[i+1])||(isdigit(name1[i+1])))
   								compare = -1;
   							else
   								compare = 1;			 /* Ascii symbol is lower */
                		/*	XDEBUG_ERR1_4("ASC-UNI compare: (%d) name1 %x name2 0x%x return %d",i,name1[i+1],  name2[i+1], compare  );*/
   							break;
   					case 2:				    /* name1 Korean, name2 ascii */
   							if (isalpha(name2[i+1])||isdigit(name2[i+1]))
   								compare = 1;
   							else
   								compare = -1;			 /* Ascii symbol is lower */
                			/*XDEBUG_ERR1_4("UNI-ASC compare: (%d) name1 %x name2 0x%x return %d",i,name1[i+1],  name2[i+1], compare  );*/
   							break;

   					case 0:					/* Both Korean */
   							compare = KoreanCharSort(name1[i], name1[i+1], name2[i], name2[i+1] );
   							break;

   		  } /* switch (str_is_ascii)*/
		  break;
	   }
	   i++;
	   if (i>= str1len) found = 1;
   }	/* for */
   if (i == XSTRING_StrLenInBytes(name1))   /* compare until the end of name1 */
   {
   	   if ( XSTRING_StrLenInBytes(name2) == XSTRING_StrLenInBytes(name1))
   			compare = 0;			 /* Same len -> strings are equals */
   	   else
   			compare = -1;			 /* name2 is longer */
   }
   return compare;
}
#endif /*#if 0 */

#if 0
/* static function not called from any where */
/* The one caller function 'ASCIIKoreanUNIcodeCharSort' is also put under if 0'*/
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG  KoreanCharSort(XUCHAR name1hi, XUCHAR name1lo, XUCHAR name2hi, XUCHAR name2lo )
/*!<
\Description: Korean charachter sort
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(KoreanCharSort)
    int unichr1, unichr2;
	int compare = 0;

	if ((name1hi !=KoreanFontJamo) && ( name2hi!=KoreanFontJamo))
	{
		unichr1 = (name1hi<<8)+name1lo;
		unichr2 = (name2hi<<8)+name2lo;
		compare = unichr1 - unichr2;
	}
	else
	{
	    if (name1hi == KoreanFontJamo)
	    {
	    	if ( name2hi == KoreanFontJamo)
		       compare = name1lo - name2lo;
		    else
		    {	   /* char 1 is jamo char 2 is not */

				if (name1lo < KoreanFontSortListPivotFirst) /* Illigal */
					compare = -1;
				else
				{
				   if (name1lo > KoreanFontSortListPivotLast)	/* Illigal */
					  compare = 1;
				   else
				   {
						unichr1 = KoreanFontSortListPivot[name1lo - KoreanFontSortListPivotFirst];
						unichr2 = (name2hi<<8)+name2lo;

						if ( unichr1 == unichr2)
							compare = -1;
						else
							compare = unichr1 - unichr2;
				   }
				}
			}
		}
		else
		{	       /* char 2 is Jamo char 1 is not */
			if (name2lo < KoreanFontSortListPivotFirst) /* Illigal */
				compare = 1;
			else
			{
			   if (name2lo > KoreanFontSortListPivotLast)	/* Illigal */
				  compare = -1;
			   else
			   {
					unichr1 = (name1hi<<8)+name1lo;
					unichr2 = KoreanFontSortListPivot[name2lo - KoreanFontSortListPivotFirst];

					if ( unichr1 == unichr2)
						compare = 1;
					else
						compare = unichr1 - unichr2;
			   }
			}

		}

	}
	return compare;
}
#endif /*#if 0*/


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionPriorityUpdate(void)
/*!<
\Description: Update Catalog entries to mor 1.4.7.1
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/

{
	 XDEBUG_DEFINE_FUNC(CATALOG_UpdateNewVersionMOR1471)

	XSTATUS stat = X_OK;
	XSTATUS	handle_stat = X_ERROR; /* program handle status */
	XSTATUS item_stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;/* program handle */
	XULONG i = 0, num = 0; /* searching on catalog */
	XCLIENT_ID client_id = XCLIENT_ILLEGAL_ID;
    XCLIENT_ID xpush_client_id = XCLIENT_ILLEGAL_ID;
	XCLIENT_ID psc_client_id = XCLIENT_ILLEGAL_ID;


	if (stat == X_OK) {
		stat = CATALOG_GetInternalHandle(&cat_handle);
	}
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	if (stat == X_OK){
		stat = XCATALOG_GetNumItems(cat_handle, &num);
	}
	if (stat == X_OK){
		stat=XCLIENT_FindByName ((XUCHAR *)XPUSH_XCLIENT_NAME, &xpush_client_id);
		if (stat !=X_OK){
			XDEBUG_LOW_REPORT_1(0u,"xpush client name wasn't found stat=0x%x\n",stat);
			stat=X_OK;
		}
	}
	if (stat == X_OK){
		stat=XCLIENT_FindByName ((XUCHAR *)PSC_XCLIENT_NAME, &psc_client_id);
		if (stat !=X_OK){
			XDEBUG_LOW_REPORT_1(0u,"psc client name wasn't found stat=0x%x\n",stat);
			stat=X_OK;
	}
	}
	for (i = 0 ; i < num ; i++) {

		handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
		if ((handle_stat != X_OK) && (stat == X_OK))
			stat = handle_stat; /* keep the error in stat (the function returned value) */

		if (handle_stat != X_OK)
			continue;

		item_stat = X_OK;
		/* reset the new props added in mor 1.4.7.1 version: */

        /* set GP_CORRECTION property in DB, in case date has not yet been initialized
        This will avoid GP to be calculated and given bad expiration date */
        item_stat = XINFO_Write_Prop_Num(cat_handle, prog_handle, E_XCATALOG_PROP_GP_CORRECTION,0);

		if (item_stat != X_OK) {
			if (stat == X_OK)
				stat = item_stat; /* keep the error in stat (the func returned value) */

			XDEBUG_ERROR_3( 0u,
				"PSC NEW VERSION MOR 1471 PROGRAMS: update failed: prog_handle=%d, index=%d, stat=0x%x\n",
				prog_handle, i, stat);

		}

		item_stat = X_OK;
		/* set the priority for explicit booking */
		item_stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID,&client_id );

		if ((item_stat==X_OK) &&(client_id!=xpush_client_id)&&(client_id!=psc_client_id)){
			item_stat = XCATALOG_SetPropNumber (cat_handle, prog_handle,E_XCATALOG_PROP_PRIORITY,E_XPRIORITY_MID );
			   XDEBUG_LOW_REPORT_3(0u,"changed priority for prog_handle=%d, index=%d, stat=0x%x\n",
				prog_handle, i, stat);

		}

		if (item_stat != X_OK) {
			if (stat == X_OK)
				stat = item_stat; /* keep the error in stat (the func returned value) */

			XDEBUG_ERROR_3( 0u,
				"PSC NEW VERSION MOR 1471 PROGRAMS: update failed: prog_handle=%d, index=%d, stat=0x%x\n",
				prog_handle, i, stat);

		}
		/* free program handle */
		handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
		if ((handle_stat != X_OK) && (stat == X_OK)){
			stat = handle_stat; /* keep the error in stat (the func returned value) */
	}
	}

	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,
		"finished: stat=%d\n", stat);

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;


	return CATALOG_DEBUG_RETURN (stat);

}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionNewStatuses(void)
/*!<
\Description: Update non-PDL Catalog entries to mor 1.0.9.5
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

      XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionNewStatuses)
      XCATHANDLE  cat_handle;
      XPROGHANDLE prog_handle;
      XSTATUS           cat_lock_stat;
      XSTATUS           handle_stat;
      XSTATUS           stat;
      XULONG            i;
      XULONG            num;
      XBOOL             is_pull_vod;

      cat_lock_stat = X_ERROR;
      stat = CATALOG_GetInternalHandle(&cat_handle);
      XERR_GO(stat == X_OK);

      cat_lock_stat = XCATALOG_Lock (cat_handle);
      XERR_GO(stat == X_OK);

      stat = XCATALOG_GetNumItems(cat_handle, &num);
      XERR_GO(stat == X_OK);

      for (i = 0 ; i < num ; i++)
      {

            stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
            XERR_GO(stat == X_OK);

            stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_PULL_VOD, &is_pull_vod);
            /* New statuses should be updated only for non-PDL events */
            if ( (stat == X_OK) && (is_pull_vod == XFALSE) )
            {
                  stat = CATALOG_updateBookingStatusProps(cat_handle, prog_handle);
            }

            /* free program handle */

            handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
            stat = (stat == X_OK) ? handle_stat : stat;                       /* keep the error in stat */

            XERR_GO(stat == X_OK);

      }

      XDEBUG_EXIT_POINT;
      /* unlock catalog */
      if (cat_lock_stat == X_OK)
      {
            cat_lock_stat = XCATALOG_Unlock(cat_handle);
            stat = (stat == X_OK) ? cat_lock_stat : stat;               /* keep the error in stat */
      }

     XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
      return (stat);

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionEpgFlagUpdates(void)
/*!<
\Description: Update non-PDL Catalog entries to mor 1.0.9.5
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

      XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionEpgFlagUpdates)
      XCATHANDLE  cat_handle;
      XPROGHANDLE prog_handle;
      XSTATUS           cat_lock_stat;
      XSTATUS           handle_stat;
      XSTATUS           stat;
      XULONG            i;
      XULONG            num;
      XBOOL             is_updated;

      cat_lock_stat = X_ERROR;
      stat = CATALOG_GetInternalHandle(&cat_handle);
      XERR_GO(stat == X_OK);

      cat_lock_stat = XCATALOG_Lock (cat_handle);
      XERR_GO(stat == X_OK);

      stat = XCATALOG_GetNumItems(cat_handle, &num);
      XERR_GO(stat == X_OK);

      for (i = 0 ; i < num ; i++)
      {

            stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
            XERR_GO(stat == X_OK);

	     stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_IS_EPG_PROPS_UPDATED, &is_updated);

	     if (is_updated != XTRUE) {
            	stat = XCATALOG_SetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_IS_EPG_PROPS_UPDATED, XTRUE);
	     }

            handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
            stat = (stat == X_OK) ? handle_stat : stat;                       /* keep the error in stat */

            XERR_GO(stat == X_OK);
      }

      XDEBUG_EXIT_POINT;
      /* unlock catalog */
      if (cat_lock_stat == X_OK)
      {
            cat_lock_stat = XCATALOG_Unlock(cat_handle);
            stat = (stat == X_OK) ? cat_lock_stat : stat;               /* keep the error in stat */
      }

     XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
      return (stat);

}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionOECMURLUpdates(void)
/*!<
\Description: Update non-PDL Catalog entries to mor 1.0.9.5
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

      XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionOECMURLUpdates)
      XCATHANDLE  cat_handle;
      XPROGHANDLE prog_handle;
      XSTATUS           cat_lock_stat;
      XSTATUS           handle_stat;
      XSTATUS           stat;
      XULONG            i;
      XULONG            num;
      XBOOL             is_pdl;

      cat_lock_stat = X_ERROR;
      stat = CATALOG_GetInternalHandle(&cat_handle);
      XERR_GO(stat == X_OK);

      cat_lock_stat = XCATALOG_Lock (cat_handle);
      XERR_GO(stat == X_OK);

      stat = XCATALOG_GetNumItems(cat_handle, &num);
      XERR_GO(stat == X_OK);

      for (i = 0 ; i < num ; i++)
      {

            stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
            XERR_GO(stat == X_OK);

	     stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_IS_DOWNLOAD_EVENT, &is_pdl);

	     if (is_pdl == XTRUE) {
            	stat = XCATALOG_SetPropString(cat_handle, prog_handle,E_XCATALOG_PROP_CONTENT_OECM_URL, (XUCHAR*)"");
	     }

            handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
            stat = (stat == X_OK) ? handle_stat : stat;                       /* keep the error in stat */

            XERR_GO(stat == X_OK);
      }

      XDEBUG_EXIT_POINT;
      /* unlock catalog */
      if (cat_lock_stat == X_OK)
      {
            cat_lock_stat = XCATALOG_Unlock(cat_handle);
            stat = (stat == X_OK) ? cat_lock_stat : stat;               /* keep the error in stat */
      }

     XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
      return (stat);

}


PRVFUNC XSTATUS APPFUNC_UpdateNewVersionXpushNotifyUpdates(void)
/*!<
\Description: Update non-PDL Catalog entries to mor 1.0.9.5
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{
	 XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionXpushNotifyUpdates)
	 XCATHANDLE  cat_handle;
	 XPROGHANDLE prog_handle;
	 XSTATUS	cat_lock_stat;
	 XSTATUS	handle_stat;
	 XSTATUS	stat;
	 XULONG 	i;
	 XULONG 	num;

	 cat_lock_stat = X_ERROR;
	 stat = CATALOG_GetInternalHandle(&cat_handle);
	 XERR_GO(stat == X_OK);

	 cat_lock_stat = XCATALOG_Lock (cat_handle);
	 XERR_GO(stat == X_OK);

	 stat = XCATALOG_GetNumItems(cat_handle, &num);
	 XERR_GO(stat == X_OK);

	 for (i = 0 ; i < num ; i++)
	 {
	   stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
	   XERR_GO(stat == X_OK);

		stat = XCATALOG_SetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_XPUSH_STATUS_NOTIFY_SIGNUP, XFALSE);

	   handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	   stat = (stat == X_OK) ? handle_stat : stat;						 /* keep the error in stat */

	   XERR_GO(stat == X_OK);
	 }

	 XDEBUG_EXIT_POINT;
	 /* unlock catalog */
	 if (cat_lock_stat == X_OK)
	 {
		   cat_lock_stat = XCATALOG_Unlock(cat_handle);
		   stat = (stat == X_OK) ? cat_lock_stat : stat;			   /* keep the error in stat */
	 }

	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
	   "finished: stat=%d\n", stat);
	return (stat);
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionOPPVOPCODEUpdates(void)
/*!<
\Description: Update default values for the existing records.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

      XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionOPPVOPCODEUpdates)
      XCATHANDLE  cat_handle;
      XPROGHANDLE prog_handle;
      XSTATUS           cat_lock_stat;
      XSTATUS           handle_stat;
      XSTATUS           stat;
      XULONG            i;
      XULONG            num;
	XUCHAR* 		   opcode_invalid = (XUCHAR*)"\0\0\0\0\0";
	XDATA	 			oppv_code;

	oppv_code.data = opcode_invalid;
	oppv_code.length = XCATALOG_OPPV_CODE_DATA_MAX_LEN;

      cat_lock_stat = X_ERROR;
      stat = CATALOG_GetInternalHandle(&cat_handle);
      XERR_GO(stat == X_OK);

      cat_lock_stat = XCATALOG_Lock (cat_handle);
      XERR_GO(stat == X_OK);

      stat = XCATALOG_GetNumItems(cat_handle, &num);
      XERR_GO(stat == X_OK);

      for (i = 0 ; i < num ; i++)
      {

            stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
            XERR_GO(stat == X_OK);

            stat = XCATALOG_SetPropData(cat_handle, prog_handle,E_XCATALOG_PROP_OPPV_OPCODE, (XCDATA*)&oppv_code);

            handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
            stat = (stat == X_OK) ? handle_stat : stat;                       /* keep the error in stat */

            XERR_GO(stat == X_OK);
      }

      XDEBUG_EXIT_POINT;
      /* unlock catalog */
      if (cat_lock_stat == X_OK)
      {
            cat_lock_stat = XCATALOG_Unlock(cat_handle);
            stat = (stat == X_OK) ? cat_lock_stat : stat;               /* keep the error in stat */
      }

     XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
      return (stat);

}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionEventBodyStartUpdates(void)
/*!<
\Description: Update default values for the existing records.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionEventBodyStartUpdates)
	  XCATHANDLE  cat_handle;
	  XPROGHANDLE prog_handle;
	  XSTATUS			cat_lock_stat;
	  XSTATUS			handle_stat;
	  XSTATUS			stat;
	  XULONG			i;
	  XULONG			num;

	  cat_lock_stat = X_ERROR;
	  stat = CATALOG_GetInternalHandle(&cat_handle);
	  XERR_GO(stat == X_OK);

	  cat_lock_stat = XCATALOG_Lock (cat_handle);
	  XERR_GO(stat == X_OK);

	  stat = XCATALOG_GetNumItems(cat_handle, &num);
	  XERR_GO(stat == X_OK);

	  for (i = 0 ; i < num ; i++)
	  {

			stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
			XERR_GO(stat == X_OK);

			stat=XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALIOG_PROP_ACTUAL_BODY_START_TIME, (XULONG)0);


			handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
			stat = (stat == X_OK) ? handle_stat : stat; 					  /* keep the error in stat */

			XERR_GO(stat == X_OK);
	  }

	  XDEBUG_EXIT_POINT;
	  /* unlock catalog */
	  if (cat_lock_stat == X_OK)
	  {
			cat_lock_stat = XCATALOG_Unlock(cat_handle);
			stat = (stat == X_OK) ? cat_lock_stat : stat;				/* keep the error in stat */
	  }

	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionOffsetStartTimeUpdates(void)
/*!<
\Description: Update default values for the existing records.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionOffsetStartTimeUpdates)
	  XCATHANDLE  cat_handle;
	  XPROGHANDLE prog_handle;
	  XSTATUS			cat_lock_stat;
	  XSTATUS			handle_stat;
	  XSTATUS			stat;
	  XULONG			i;
	  XULONG			num;
	  XLONG 		    offset_invalid = 0x7FFFFFFF;

	  cat_lock_stat = X_ERROR;
	  stat = CATALOG_GetInternalHandle(&cat_handle);
	  XERR_GO(stat == X_OK);

	  cat_lock_stat = XCATALOG_Lock (cat_handle);
	  XERR_GO(stat == X_OK);

	  stat = XCATALOG_GetNumItems(cat_handle, &num);
	  XERR_GO(stat == X_OK);

	  for (i = 0 ; i < num ; i++)
	  {

			stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
			XERR_GO(stat == X_OK);

			stat=XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME, offset_invalid);

			handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
			stat = (stat == X_OK) ? handle_stat : stat; 					  /* keep the error in stat */

			XERR_GO(stat == X_OK);
	  }

	  XDEBUG_EXIT_POINT;
	  /* unlock catalog */
	  if (cat_lock_stat == X_OK)
	  {
			cat_lock_stat = XCATALOG_Unlock(cat_handle);
			stat = (stat == X_OK) ? cat_lock_stat : stat;				/* keep the error in stat */
	  }

	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);

}
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionThumbnail(void)

/*!<
\Description: Update default values for the existing records.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{
	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionThumbnail)
	  XCATHANDLE  cat_handle;
	  XPROGHANDLE prog_handle;
	  XSTATUS			cat_lock_stat;
	  XSTATUS			handle_stat;
	  XSTATUS			stat;
	  XULONG			i;
	  XULONG			num;


	  cat_lock_stat = X_ERROR;
	  stat = CATALOG_GetInternalHandle(&cat_handle);
	  XERR_GO(stat == X_OK);

	  cat_lock_stat = XCATALOG_Lock (cat_handle);
	  XERR_GO(cat_lock_stat== X_OK);

	  stat = XCATALOG_GetNumItems(cat_handle, &num);
	  XERR_GO(stat == X_OK);

	  for (i = 0 ; i < num ; i++)
	  {

			stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
			XERR_GO(stat == X_OK);

			stat=XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_THUMBNAIL_EXISTS, XFALSE);

			handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
			stat = (stat == X_OK) ? handle_stat : stat; 					  /* keep the error in stat */

			XERR_GO(stat == X_OK);
	  }

	  XDEBUG_EXIT_POINT;
	  /* unlock catalog */
	  if (cat_lock_stat == X_OK)
	  {
			cat_lock_stat = XCATALOG_Unlock(cat_handle);
			stat = (stat == X_OK) ? cat_lock_stat : stat;				/* keep the error in stat */
	  }


	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);

}

#ifdef XTVSER_FEATURE_BDL

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionBDL(void)
{
	/*!<
	\Description: Update default values for the existing records.
	\Parameters:
	\Returns:
	\*---------------------------------------------------------------------------*/
	{
		  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionBDL)
		  XCATHANDLE  cat_handle;
		  XPROGHANDLE prog_handle;
		  XSTATUS			cat_lock_stat;
		  XSTATUS			handle_stat;
		  XSTATUS			stat = X_ERROR;
		  XULONG			i;
		  XULONG			num;


		  cat_lock_stat = X_ERROR;
		  stat = CATALOG_GetInternalHandle(&cat_handle);
		  XERR_GO(stat == X_OK);

		  cat_lock_stat = XCATALOG_Lock (cat_handle);
		  XERR_GO(cat_lock_stat== X_OK);

		  stat = XCATALOG_GetNumItems(cat_handle, &num);
		  XERR_GO(stat == X_OK);

		  for (i = 0 ; i < num ; i++)
		  {

				stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
				XERR_GO(stat == X_OK);

				stat = CATALOG_updateBDLProperties(cat_handle,prog_handle);

				handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
				stat = (stat == X_OK) ? handle_stat : stat; 					  /* keep the error in stat */

				XERR_GO(stat == X_OK);
		  }

		  XDEBUG_EXIT_POINT;
		  /* unlock catalog */
		  if (cat_lock_stat == X_OK)
		  {
				cat_lock_stat = XCATALOG_Unlock(cat_handle);
				stat = (stat == X_OK) ? cat_lock_stat : stat;				/* keep the error in stat */
		  }


		 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
			"finished: stat=%d\n", stat);
		  return (stat);

	}


}
 #endif

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionCompDevices_MRDVR_BroadCastStartTime(void)

/*!<
\Description: Update default values for the existing records.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{
	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionCompDevices_MRDVR_BroadCastStartTime)
	 XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;
	  XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	  XSTATUS			cat_lock_stat = X_ERROR;
	  XSTATUS			handle_stat = X_ERROR;
	  XSTATUS			stat;
	  XULONG			i = 0;
	  XULONG			num = 0;

	  stat = CATALOG_GetInternalHandle(&cat_handle);
	  XERR_GO(stat == X_OK);

	  cat_lock_stat = XCATALOG_Lock (cat_handle);
	  XERR_GO(cat_lock_stat== X_OK);

	  stat = XCATALOG_GetNumItems(cat_handle, &num);
	  XERR_GO(stat == X_OK);

	  for (i = 0 ; i < num ; i++)
	  {

			stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
			XERR_GO(stat == X_OK);


			stat = CATALOG_updateCompDeviceProps(cat_handle,prog_handle);

			handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
			stat = (stat == X_OK) ? handle_stat : stat; 					  /* keep the error in stat */

			XERR_GO(stat == X_OK);
	  }

	  XDEBUG_EXIT_POINT;
	  /* unlock catalog */
	  if (cat_lock_stat == X_OK)
	  {
			cat_lock_stat = XCATALOG_Unlock(cat_handle);
			stat = (stat == X_OK) ? cat_lock_stat : stat;				/* keep the error in stat */
	  }


	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateServerPlayBack(void)
/*!<
\Description: Update default values for the existing records.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateServerPlayBack)
	  XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;
	  XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	  XSTATUS			cat_lock_stat = X_ERROR;
	  XSTATUS			stat = X_ERROR;
	  XULONG			i;
	  XULONG			num;


	  stat = CATALOG_GetInternalHandle(&cat_handle);
	  XERR_GO(stat == X_OK);

	  cat_lock_stat = XCATALOG_Lock (cat_handle);
	  XERR_GO(cat_lock_stat == X_OK);

	  stat = XCATALOG_GetNumItems(cat_handle, &num);
	  XERR_GO(stat == X_OK);

	  for (i = 0 ; i < num ; i++)
	  {

			stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
			XERR_GO(stat == X_OK);
			stat=XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_LOCAL_PLAYBACK, XFALSE);
			XERR_GO(stat == X_OK);
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,  E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT,0,XTRUE);
			XERR_GO(stat == X_OK);
			stat=XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_RECORDING_SHAREABLE, XTRUE);
			XERR_GO(stat == X_OK);
	  }

	  XDEBUG_EXIT_POINT;
	  /* unlock catalog */
	  if (cat_lock_stat == X_OK)
	  {
			cat_lock_stat = XCATALOG_Unlock(cat_handle);
			stat = (stat == X_OK) ? cat_lock_stat : stat;				/* keep the error in stat */
	  }

	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);

}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateClientLastViewedPosition(void)
/*!<
\Description: Update default values for the existing records.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateClientLastViewedPosition)
	  XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;
	  XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	  XSTATUS			cat_lock_stat = X_ERROR;
	  XSTATUS			stat = X_ERROR;
	  XULONG			i;
	  XULONG			num;


	  stat = CATALOG_GetInternalHandle(&cat_handle);
	  XERR_GO(stat == X_OK);

	  cat_lock_stat = XCATALOG_Lock (cat_handle);
	  XERR_GO(cat_lock_stat == X_OK);

	  stat = XCATALOG_GetNumItems(cat_handle, &num);
	  XERR_GO(stat == X_OK);

	  for (i = 0 ; i < num ; i++)
	  {

			stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
			XERR_GO(stat == X_OK);
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,  E_XCATALOG_PROP_CLIENT_PLAY_POSITION,0,XTRUE);
			XERR_GO(stat == X_OK);
	  }

	  XDEBUG_EXIT_POINT;
	  /* unlock catalog */
	  if (cat_lock_stat == X_OK)
	  {
			cat_lock_stat = XCATALOG_Unlock(cat_handle);
			stat = (stat == X_OK) ? cat_lock_stat : stat;				/* keep the error in stat */
	  }

	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);

}

PRVFUNC XSTATUS APPFUNC_UpdateHEPViewed(void)
{
	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateHEPViewed)
	  XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;
	  XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	  XSTATUS			cat_lock_stat = X_ERROR;
	  XSTATUS			stat = X_ERROR;
	  XULONG			i;
	  XULONG			num;

	
	  stat = CATALOG_GetInternalHandle(&cat_handle);
	  XERR_GO(stat == X_OK);

	  cat_lock_stat = XCATALOG_Lock (cat_handle);
	  XERR_GO(cat_lock_stat == X_OK);

	  stat = XCATALOG_GetNumItems(cat_handle, &num);
	  XERR_GO(stat == X_OK);

	  for (i = 0 ; i < num ; i++)
	  {

			stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
			XERR_GO(stat == X_OK);	
			stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_HEP_VIEWED, XFALSE);
			XERR_GO(stat == X_OK);				
	  }

	  XDEBUG_EXIT_POINT;
	  /* unlock catalog */
	  if (cat_lock_stat == X_OK)
	  {
			cat_lock_stat = XCATALOG_Unlock(cat_handle);
			stat = (stat == X_OK) ? cat_lock_stat : stat;				/* keep the error in stat */
	  }

	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);
}

#endif /* _APP_FUNC_C_ */

