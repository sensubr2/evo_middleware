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


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

#define _APP_FUNC_C_

typedef struct _APPFUNC_FILTER
{
   XFILTER_FUNC_TYPE	filter_type;
   filterFUNC			filter_func;
} APPFUNC_FILTER;

typedef struct _APPFUNC_SORT
{
   XSORT_FUNC_TYPE		sort_type;
   sortFUNC			sort_func;
} APPFUNC_SORT;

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
PRVFUNC XBOOL APPFUNC_filterByOfferId(XCATHANDLE cat_handle,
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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
PRVFUNC XBOOL APPFUNC_filterSpecificExternalDevice(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle);
#endif
PRVFUNC XBOOL APPFUNC_filterOnlyCatalogEntries(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle);
#ifdef XTVSER_DAI_BDL_DELIVERY
PRVFUNC XBOOL APPFUNC_filterOnlyAdEntries(XCATHANDLE cat_handle,
                                            XPROGHANDLE prog_handle);
PRVFUNC XBOOL APPFUNC_filter_Keep_DynamicAds(XCATHANDLE cat_handle,
                                            XPROGHANDLE prog_handle);
PRVFUNC XBOOL APPFUNC_filterOnlyRecordedAdEntries(XCATHANDLE cat_handle,
                                            XPROGHANDLE prog_handle);
#endif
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

#ifdef XTVSER_DAI_BDL_DELIVERY
PRVFUNC XLONG APPFUNC_sortByUpid (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle1,
                                        XPROGHANDLE prog_handle2);
#endif
PRVFUNC XSTATUS APPFUNC_GetFilterByTypeProject(XFILTER_FUNC_TYPE filter_type,
											   filterFUNC* filter);

PRVFUNC XSTATUS APPFUNC_GetTypeByFilterProject(filterFUNC filter,
											   XFILTER_FUNC_TYPE* filter_type);

PRVFUNC XSTATUS APPFUNC_GetSortByTypeProject(XSORT_FUNC_TYPE sort_type,
											 sortFUNC *sort);

PRVFUNC XSTATUS APPFUNC_GetTypeBySortProject(sortFUNC sort,
											 XSORT_FUNC_TYPE *sort_type);

PRVFUNC XBOOL APPFUNC_filterReviewBufferBodyOnly(_in_ XCATHANDLE cat_handle,
							   _in_ XPROGHANDLE prog_handle);
PRVFUNC XBOOL APPFUNC_filterReviewBufferLivepausefileOnly(_in_ XCATHANDLE  cat_handle,
											 _in_ XPROGHANDLE prog_handle);
PRVFUNC XBOOL APPFUNC_filterCommonViewEntries(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle);


PRVFUNC XBOOL APPFUNC_filterFileNameExistCommonView(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle);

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
    {E_XFILTER_BY_OFFER_ID, APPFUNC_filterByOfferId},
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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
    {E_XFILTER_EXTERNAL_DEVICE_SPECIFIC_RECORD,(filterFUNC)APPFUNC_filterSpecificExternalDevice},
#endif
    {E_XFILTER_NONE, (filterFUNC)APPFUNC_filterCommonViewEntries},//Gives only catalog entries
  //  {E_XFILTER_FULL_CATALOG_AND_TRANSCODE ,(filterFUNC)APPFUNC_filterCommonViewEntries},//Gives entries from both transcode and catalog
	{E_XFILTER_FILENAME_EXIST_FULL_DB,(filterFUNC)APPFUNC_filterFileNameExistCommonView},
    {E_XFILTER_JOPA_NONE, (filterFUNC)APPFUNC_filterOnlyCatalogEntries},
#ifdef XTVSER_DAI_BDL_DELIVERY
    {E_XFILTER_AD_ASSET, (filterFUNC)APPFUNC_filterOnlyAdEntries},
    {E_XFILTER_AD_ASSET_KEEP, (filterFUNC)APPFUNC_filter_Keep_DynamicAds},
    {E_XFILTER_AD_ASSET_RECORDED, (filterFUNC)APPFUNC_filterOnlyRecordedAdEntries},
#endif
    {E_XFILTER_LAST, (filterFUNC)XNULL}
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
#ifdef XTVSER_DAI_BDL_DELIVERY
    {E_XSORT_UPID,(sortFUNC)APPFUNC_sortByUpid},
#endif
	{E_XSORT_NONE,(sortFUNC)XNULL}
};

/* The include of the file is here to insert the declarations of all
project specific functions before definitions, and their definitions
after common functions declarations */
#include "xtv_project_appfunc.c"

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetFilterByType(XFILTER_FUNC_TYPE filter_type,
										filterFUNC *filter)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetFilterByType)

    XSTATUS stat = X_OK;
	int indx = 0;

    *filter = XNULL;

	while(appfunc_filters[indx].filter_type != E_XFILTER_LAST){

		if(appfunc_filters[indx].filter_type == filter_type){
			*filter = appfunc_filters[indx].filter_func;
			break;
		}
		indx++;
	}

	/* if didn't find filter function, search for it on project function */
	if((filter_type != E_XFILTER_LAST) && (*filter == XNULL )){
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

    *filter_type = E_XFILTER_LAST;

	while(appfunc_filters[indx].filter_func != XNULL){

		if(appfunc_filters[indx].filter_func == filter_func){
			*filter_type = appfunc_filters[indx].filter_type;
		}
		indx++;
	}

	/* if didn't find filter type, search for it on project function */
	if((filter_func != XNULL ) && (*filter_type == E_XFILTER_LAST)){
        stat = APPFUNC_GetTypeByFilterProject(filter_func,filter_type);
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


    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);
#ifdef XTVSER_FEATURE_HDD_EXTENDER
    XBOOL isAvailable = XTRUE;
    stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
    if(!isAvailable)
        return XFALSE;
#endif
    if(stat == X_OK){
	stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
		E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,&is_marked_deleted);/*is program marked as deleted*/

	if(is_marked_deleted == XTRUE)
		return XFALSE;
     }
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
	{
		if((planer_flags & F_XPLANNER_FLAGS_CSER) == 0)
		{
			return XFALSE;
		}
	}

	/* filter out Collapse members */
	isCollapseMember=CTLG_PLUGIN_CLPS_IsCollapseMember(cat_handle, prog_handle);
	if ((stat== X_OK) && (isCollapseMember == XTRUE))
		return XFALSE;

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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
    XBOOL isAvailable = XTRUE;
    stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
    if(!isAvailable)
        return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* filter out IPVOD assets */
	if (stat == X_OK)
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if((stat == X_OK) && (isIpvod == XTRUE))
		return XFALSE;

	/* we don't check history-only events */
	if (stat == X_OK)
	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
		E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

	if ((stat == X_OK) &&
		(history_state == E_XHISTORY_STATE_SAVED ||
		history_state == E_XHISTORY_STATE_SAVING))
	{
		return XFALSE;
	}

    CATALOG_IsHiddenItem (cat_handle, prog_handle, &isHidden); /*is program hidden*/
    if (isHidden == XTRUE)
        return XTRUE;

    return XFALSE;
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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
            return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
            return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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
            is_in = XFALSE;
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

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterBooked (XCATHANDLE cat_handle,      /* NEW DB */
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
	XBOOL is_marked_del = XFALSE;

#ifdef XTVSER_FEATURE_HDD_EXTENDER
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
            return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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

	if(stat == X_OK){
		is_marked_del =  APPFUNC_filterMarkedForDeletionEvent(cat_handle,prog_handle);
		if(is_marked_del == XFALSE)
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

#ifdef XTVSER_FEATURE_HDD_EXTENDER
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
            return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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
            is_conf = XFALSE;
        }
    }

	/* DirecTV: Filter out Events being played */
	if ((stat == X_OK) && (is_conf == XTRUE)) {
		if (EVENT_InPlayingState(cat_handle, prog_handle) == XTRUE)
		{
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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
            return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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
		stat = XCATALOG_GetPropU8 (cat_handle, prog_handle,
			E_XCATALOG_PROP_COPY_INDEX, & copyIndex);
		if ((stat == X_OK)&& (copyIndex <= XCATALOG_COPY_INDEX_DEFAULT)) {
            is_conf = XFALSE;
        }
    }

    return is_conf;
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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
            return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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
#ifdef XTVSER_DAI_BDL_DELIVERY
    XBOOL is_bdl = XFALSE;
    XBOOL is_deleted = XFALSE;
#endif

#ifdef XTVSER_FEATURE_HDD_EXTENDER
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
            return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* filter out IPVOD assets */
	if ((stat == X_OK) && (is_in == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE))
			is_in = XFALSE;
	}

    if (stat == X_OK)
        stat = XCATALOG_GetPropU8 (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, &ext_flags);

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


#ifdef XTVSER_DAI_BDL_DELIVERY
    if (stat == X_OK)
        stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &is_bdl);

	if (stat == X_OK)
        stat=CATALOG_IsDeletedItem(cat_handle, prog_handle, &is_deleted);

	if ((stat == X_OK) && (is_bdl == XTRUE && is_deleted == XTRUE))
            is_in = XFALSE;
#endif



	if(stat != X_OK)
		is_in = XFALSE;

    return is_in;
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
	XBOOL is_marked_del = XFALSE;

#if 0
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
            return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* filter out IPVOD assets */
	if (stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE))
			return XFALSE;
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

	if(stat == X_OK){
		is_marked_del =  APPFUNC_filterMarkedForDeletionEvent(cat_handle,prog_handle);
		if(is_marked_del == XFALSE)
			return XFALSE;
	}

	/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);

	if ((stat != X_OK) || ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;

    stat = XCATALOG_GetPropI8 (cat_handle,
		prog_handle, E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, & event_ext_status);
    if (stat != X_OK)
        return XFALSE;

	if (EXT_STAT_IS_VIEWED(event_ext_status) == XTRUE)
#ifndef XTVSER_CONFIG_PROJECT_MOR
		|| (EXT_STAT_IS_CA_VIEWED(event_ext_status) == XTRUE)
#endif /* XTVSER_CONFIG_PROJECT_MOR */
	{
		is_in = XTRUE;
	}
	else {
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
			is_in = XFALSE;
		}
	}
	if (is_in == XTRUE)
	{
		isCollapseMember=CTLG_PLUGIN_CLPS_IsCollapseMember(cat_handle, prog_handle);
		if (isCollapseMember == XTRUE)
		is_in = XFALSE;
	}

    return is_in;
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
	XSTATUS				stat=X_OK;

    /*function status*/

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);


#ifdef XTVSER_FEATURE_HDD_EXTENDER
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
            return XFALSE;
#endif

	if (stat==X_OK){
		isInFilter = APPFUNC_filterReviewBufferAndFG(cat_handle,prog_handle);
	}

    if ((stat==X_OK)&& (CATALOG_IsReviewBuffer(cat_handle,prog_handle)==XFALSE)&&(isInFilter==XTRUE)){
			isInFilter=XFALSE;
	}

	return isInFilter;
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

#ifdef XTVSER_FEATURE_HDD_EXTENDER
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
            return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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
		stat = XCATALOG_GetPropU8 ( cat_handle, prog_handle,
			E_XCATALOG_PROP_RECORD_STATE, & record_state );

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
			if (stat == X_OK && rbHandle!=RB_HANDLE_ILLEGAL
			&& (rbHandle >= RB_MIN_HANDLE)
			&& rbHandle<RB_MAX_HANDLE)
			{
				/* Get playing file name */
				stat = RbGetPlayFileName ( rbHandle, playingRbFileName );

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
					IsFirstRB = ((RbIsInSplit==XTRUE) && strcmp((char *)playingRbFileName,(char *) file_url)==0);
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

#ifdef XTVSER_FEATURE_HDD_EXTENDER
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
            return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
    XBOOL isAvailable = XTRUE;
#endif
	stat = PSC_GetFatalError();
	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	if (stat == X_OK)
	     stat = cat_lock_stat = XCATALOG_Lock (cat_handle);
#ifdef XTVSER_FEATURE_HDD_EXTENDER

        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(stat==X_OK && isAvailable != XTRUE)
            isInFilter = XFALSE;
#endif

	/* filter out IPVOD assets */
	if ((stat == X_OK) && (isInFilter == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE))
			isInFilter = XFALSE;
	}

    /*deleted programs are not in filter*/
    if (stat==X_OK && isInFilter == XTRUE)
   	{
		//stat=XINFO_Is_Delete (cat_handle,prog_handle,&is_deleted); SABITHA commented


		stat=CATALOG_IsDeletedItem(cat_handle, prog_handle, &is_deleted);


		if ((stat==X_OK)&& (is_deleted==XTRUE))
		{
			isInFilter=XFALSE;
	}
   	}

    /* Read the E_XCATALOG_PROP_UPDATES_TEMPORARY bit field (both
     * is_disappeared and is_to_del fields */
    if (stat == X_OK && isInFilter == XTRUE)
   	{
		 stat = XCATALOG_GetPropU8 (cat_handle, prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, & updates);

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
        stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &is_strategy_record);

		if ((stat==X_OK)&& (is_strategy_record==XFALSE)){
				isInFilter=XFALSE;
		}
	}

	/* we don't check history-only events */
	if (stat == X_OK && isInFilter == XTRUE)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG  *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			isInFilter = XFALSE;
		}
	}

	if (stat==X_OK && isInFilter==XTRUE){
	     stat = XCATALOG_GetPropU8 (cat_handle, prog_handle,
					 E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, & ext_flags);

 	        if (stat == X_OK)
 	        stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_FG_DEST_ID, &progDestID);

		if (stat == X_OK)
		{
                    if( !(progDestID != XPVR_DEST_ID_ILLEGAL ||  (EXT_FLAGS_IS_REVIEW_BUFFER(ext_flags)) == XTRUE))
                    {
			isInFilter=XFALSE;
	}
		}

	}

       if (stat == X_OK && isInFilter == XTRUE)
    {
        stat = XINFO_Get_Id (cat_handle, (XULONG*)&rbHandle);
        /* TODO DANT Patch for Filter FG */
        /*
        * Following code is different for MGW and other projects
        * In MGW, the RB handle is different. Upper 16 bits will contain index of RB entry
        * In Other projects lower index will contain the index of the RB
        * So comparision of RB handle with RB_MIN_HANDLE and MAX_HANDLE is not applicable
        * for MGW
        */
#if defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT)
        if (stat == X_OK && rbHandle!=RB_HANDLE_ILLEGAL )
        {
            if (EXT_FLAGS_IS_REVIEW_BUFFER(ext_flags))
            {
                stat = RbGetRecordingPvrRbHandle(rbHandle, &filterPvrRbHandle);

                if (stat == X_OK)
                {
                    stat = XCATALOG_GetPropU8(cat_handle, prog_handle, E_XCATALOG_PROP_RB_ID, &chRB_ID);
                    pvrRbHandle = chRB_ID;
                }
                if (stat == X_OK &&
                    filterPvrRbHandle!=pvrRbHandle &&
                    filterPvrRbHandle!=XPVR_RB_HANDLE_ILLEGAL)
                {
                    isInFilter = XFALSE;
                }
            }
        }
#else
        /*if (stat == X_OK && rbHandle!=RB_HANDLE_ILLEGAL){*/
        if (stat == X_OK && rbHandle!=RB_HANDLE_ILLEGAL
            && ( (rbHandle == RB_MIN_HANDLE) || (rbHandle > RB_MIN_HANDLE) )
            && rbHandle<RB_MAX_HANDLE)
        {
            if (stat == X_OK)
            {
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
                    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RB_ID, (XULONG*) &chRB_ID);
                    pvrRbHandle = chRB_ID;
                }

                if (stat == X_OK && filterPvrRbHandle!=pvrRbHandle && filterPvrRbHandle!=XPVR_RB_HANDLE_ILLEGAL)
                    isInFilter = XFALSE;
            }
        }
#endif

    }

    if (cat_lock_stat == X_OK)
	 XCATALOG_Unlock(cat_handle);

	return isInFilter;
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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
    XBOOL isAvailable = XTRUE;
    stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
    if(!isAvailable)
       return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG  *) &history_state);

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

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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
#if 0
    XBOOL isAvailable = XTRUE;
	XSTATUS stat;

    stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
    if(!isAvailable)
       return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	return XTRUE;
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
#if 0
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
           return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
           return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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


    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);
#if 0
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
           return XFALSE;
#endif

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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
           return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
        XBOOL isAvailable = XTRUE;
#endif


    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);
#ifdef XTVSER_FEATURE_HDD_EXTENDER

        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
           return XFALSE;
#endif

	/* filter out IPVOD assets */
	if((stat == X_OK) && (is_in == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE)){
				is_in = XFALSE;
		}
	}

	return is_in;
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
#if 0
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
           return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);


	/* filter out non IPVOD assets */
	if((stat == X_OK) && (is_in == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod != XTRUE)){
				is_in = XFALSE;
		}
	}

	return is_in;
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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
        XBOOL isAvailable = XTRUE;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
           return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* filter out non CIMP events */
	if((stat == X_OK) && (is_in == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_CIMP,&isCIMP);
		if((stat == X_OK) && (isCIMP != XTRUE)){
				is_in = XFALSE;
		}
	}

	return is_in;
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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
        XBOOL isAvailable = XTRUE;
        XSTATUS stat = X_OK;
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
        if(!isAvailable)
           return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	return XTRUE;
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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
    XBOOL isAvailable = XTRUE;
    stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
    if(!isAvailable)
       return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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


/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterByOfferId(XCATHANDLE cat_handle,
                                         XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters the members based on offer id.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterByOfferId)

	XSTATUS stat = X_OK;
	XBOOL is_in = XTRUE;
	XULONG offer_id_filter_data = 0;
	XULONG offer_id = 0;
#ifdef XTVSER_FEATURE_HDD_EXTENDER
	XBOOL isAvailable = XTRUE;
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
	if(!isAvailable)
	   return XFALSE;
#endif

	APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

		if(stat == X_OK)
		{
			stat = XCATALOG_GetFilterData(cat_handle, &offer_id_filter_data);
		}

		/* if no offer id was set as filter data, no event is filtered in */
		if((stat == X_OK) && (offer_id_filter_data == 0)){
			is_in = XFALSE;
		}

		if((stat == X_OK) && (is_in == XTRUE))
		{
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_OFFER_ID,&offer_id);
		}

		if((stat == X_OK) && (is_in == XTRUE))
		{
			if(offer_id_filter_data != offer_id)
				is_in = XFALSE;
		}

		if(stat != X_OK){ /* if any error occurred, don't include event in the filter*/
			is_in = XFALSE;
		}

	return is_in;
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
	XBOOL is_marked_del = XFALSE;
#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif


    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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

	if(stat == X_OK){
		is_marked_del =  APPFUNC_filterMarkedForDeletionEvent(cat_handle,prog_handle);
		if(is_marked_del == XFALSE)
			return XFALSE;
	}

	return is_in;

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
	XBOOL is_marked_del = XFALSE;
	XULONG event_stat_combination ; /* this is set by EPG/EPGE */
#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);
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


	if(stat == X_OK){
		is_marked_del =  APPFUNC_filterMarkedForDeletionEvent(cat_handle,prog_handle);
		if(is_marked_del == XFALSE)
			return XFALSE;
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

PUBFUNC XBOOL APPFUNC_filterMarkedForDeletionEvent(XCATHANDLE cat_handle,XPROGHANDLE prog_handle)
/*!<
  \Description: filter function Filter in all Events currently recording and scheduler triggered to start but not yet recording.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(APPFUNC_filterMarkedForDeletionEvent)
#ifdef	XTVSER_CONFIG_HIDE_MARKED_FOR_DELETION
    XSTATUS	stat = X_OK;
    XBOOL	is_to_del = XFALSE; /*is program going to be deleted or not*/


	stat = CATALOG_IsToBeDeletedItem(cat_handle,prog_handle,&is_to_del);
	if((stat == X_OK)&&(is_to_del == XTRUE))
		return XFALSE;
	else
#endif
		return XTRUE;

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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
				E_XCATALOG_PROP_BOOKING_TYPE, (XULONG*)&booking_type);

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
#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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
#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);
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
#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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
#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);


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

PRVFUNC XBOOL APPFUNC_filterFileNameExistCommonView(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle)
{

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
#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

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
#ifdef XTVSER_FEATURE_HDD_EXTENDER
PRVFUNC XBOOL APPFUNC_filterSpecificExternalDevice(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter in programs which belong to specific Hard disk.The device Handle is set by XCatalog_SetFilterData()
	  \Parameters:
	  \- cat_handle :
	  \- prog_handle :
  \Returns:
		\- XTRUE if in the filter, XFALSE otherwise
	\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_filterSpecificDevice)
    XSTATUS stat = X_OK;
    XBOOL isAvailable = XTRUE;
    XDEVMAN_LOGICAL_DEVICE_HANDLE logical_device_handle = XDEVMAN_ILLEGAL_HANDLE;
    XDATA dev_val;
    XUCHAR disk_id1[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
    XUCHAR disk_id2[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
    XBOOL is_In_EHDD = XFALSE;

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

    is_In_EHDD = APPFUNC_filterRecordInExternalHardDisk(cat_handle,prog_handle);
    if(!is_In_EHDD)
         return XFALSE;
    if(stat == X_OK)
        stat = XCATALOG_GetFilterData(cat_handle,&logical_device_handle);
    if(stat == X_OK){
        dev_val.data = disk_id1;
	    dev_val.length = XDEVMAN_MAX_UNIQUE_DISK_ID_LEN;
	    stat = XDEVMAN_GetLogicalDeviceProp(logical_device_handle,XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID,&dev_val);
    }
    if(stat == X_OK){
        stat = XCATALOG_GetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_UNIQUE_DISK_ID,disk_id2);
    }
    if( (stat == X_OK) && (!strncmp((const char *)disk_id1, (const char *)disk_id2, XDEVMAN_MAX_UNIQUE_DISK_ID_LEN))){
        return XTRUE;
    }
    return XFALSE;

}
#endif

PRVFUNC XBOOL APPFUNC_filterOnlyCatalogEntries(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle)
{

    XSTATUS stat = XTRUE;
	XDEBUG_DEFINE_FUNC(APPFUNC_filterOnlyCatalogEntries)

	/*Includes entries from only  jopa database. All transcode entries are excluded*/
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	return stat;

}
#ifdef XTVSER_DAI_BDL_DELIVERY
PRVFUNC XBOOL APPFUNC_filterOnlyAdEntries(XCATHANDLE cat_handle,
                                            XPROGHANDLE prog_handle)
{

    XDEBUG_DEFINE_FUNC(APPFUNC_filterOnlyAdEntries)

    XSTATUS stat = XTRUE;
    XBOOL is_bdl     = XFALSE ;

    /*Includes entries from only  jopa database. All transcode entries are excluded*/
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

    /* includes all bdl assets */
    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &is_bdl);
    if ((stat == XSTATUS_OK) && (is_bdl == XTRUE))
    {
        return XTRUE;
    }
    return XFALSE;

}
PRVFUNC XBOOL APPFUNC_filter_Keep_DynamicAds(XCATHANDLE cat_handle,
                                            XPROGHANDLE prog_handle)
{
    XSTATUS stat  = XTRUE;
    XBOOL is_bdl  = XFALSE;
    XBOOL is_keep = XFALSE;

    XDEBUG_DEFINE_FUNC(APPFUNC_filter_Keep_DynamicAds)

    /*Includes entries from only  jopa database. All transcode entries are excluded*/
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &is_bdl);

    if (stat == X_OK){
        stat= XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,&is_keep);
    }

    /* include bdl assets with keep flag true only */
    if ((stat == X_OK) && (is_bdl == XTRUE)&& (is_keep == XTRUE))
    {
        return XTRUE;
    }
    return XFALSE;
}

PRVFUNC XBOOL APPFUNC_filterOnlyRecordedAdEntries(XCATHANDLE cat_handle,
                                            XPROGHANDLE prog_handle)
{
    XSTATUS stat  = XTRUE;
    XBOOL is_bdl  = XFALSE;
    XEVENT_STATUS event_status = E_XEVENT_STAT_ILLEGAL;

    XDEBUG_DEFINE_FUNC(APPFUNC_filterOnlyRecordedAdEntries)

    /*Includes entries from only  jopa database. All transcode entries are excluded*/
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &is_bdl);

    if (stat == X_OK){
        stat= XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
    }

    /* include recorded bdl assets only */
    if ((stat == X_OK) && (is_bdl == XTRUE)&& (event_status == E_XEVENT_STAT_RECORDED))
    {
        return XTRUE;
    }
    return XFALSE;
}

#endif
PRVFUNC XBOOL APPFUNC_filterCommonViewEntries(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle)
{

	/*This filter will include all the entries from jopa and transcode databases*/

    return XTRUE;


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

    stat1 = XCATALOG_GetPropU8 (cat_handle,
		progHandle1, E_XCATALOG_PROP_COPY_INDEX, &copyIndex1);
    stat2 = XCATALOG_GetPropU8 (cat_handle,
		progHandle2, E_XCATALOG_PROP_COPY_INDEX, &copyIndex2);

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

#ifdef XTVSER_DAI_BDL_DELIVERY
PRVFUNC XLONG APPFUNC_sortByUpid (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle1,
                                  XPROGHANDLE prog_handle2)
/*!<
  \Description: Sort the programs by upid ID (E_XCATALOG_PROP_UCRID)
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_sortByUpid)

    XSTATUS stat1 = X_OK;
    XSTATUS stat2 = X_OK;
    XULONG  upid1 = 0;  /*upid */
    XULONG  upid2 = 0;  /*upid */

    stat1 = XCATALOG_GetPropNumber (cat_handle,
            prog_handle1, E_XCATALOG_PROP_UCRID, (XULONG *) & upid1);
    stat2 = XCATALOG_GetPropNumber (cat_handle,
            prog_handle2, E_XCATALOG_PROP_UCRID, (XULONG *) & upid2);

    if((stat1 != X_OK) || (stat2 == !X_OK))
    {
        return 0;
    }

    if (upid1 < upid2)
    {
        return -1;
    }
    else if (upid1 > upid2)
    {
        return 1;
    }

    return 0;
}
#endif
