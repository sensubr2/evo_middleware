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
#include "plugin_dsu.h"
#include "plugin_pvod_control.h"
#include "plugin_collapse.h"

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

PRVFUNC XBOOL APPFUNC_filterSearchByParams ( XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterNoRecorded ( XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterHiddenNoFuture ( XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterTemp ( XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle);


PRVFUNC XLONG APPFUNC_sortVisibilityWindow (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortBoxOfficeAZ (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortAlphabeticallyChannel ( XCATHANDLE cat_handle,
									 XPROGHANDLE progHandle1,
									 XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortChannelTime ( XCATHANDLE cat_handle,
									 XPROGHANDLE progHandle1,
									 XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_CompareProgramTime ( XCATHANDLE cat_handle,
										   XPROGHANDLE progHandle1,
										   XPROGHANDLE progHandle2,
										   XCATALOG_PROP time_prop);

PRVFUNC XLONG APPFUNC_CompareLogicalChannel ( XCATHANDLE cat_handle,
										   XPROGHANDLE progHandle1,
										   XPROGHANDLE progHandle2);

PRVFUNC XSTATUS APPFUNC_GetEventNameSearchString( _in_ XCATHANDLE cat_handle,
										 _in_ XPROGHANDLE prog_handle,
										 _out_ XUCHAR* search_str); 

PRVFUNC XSTATUS CATALOG_toUpper(XUCHAR* str);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionPR7(void);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionOrchid155(void);

PRVFUNC XSTATUS APPFUNC_UpdateNewStatuses(void);


/* Mapping of Project Filter-types to Filter functions */
APPFUNC_FILTER project_appfunc_filters[] =
{	
	{E_XFILTER_NO_FOREGROUND,(filterFUNC)APPFUNC_filterNoForeground},
	{E_XFILTER_NO_OTHER_FOREGROUND,(filterFUNC)APPFUNC_filterNoOtherForeground},
	{E_XFILTER_HIDDEN_NO_OTHER_FG,(filterFUNC)APPFUNC_filterHiddenNoOtherFG},
	{E_XFILTER_RECORDED_NO_OTHER_FG,(filterFUNC)APPFUNC_filterRecordedNoOtherFG},
	{E_XFILTER_VIEWED_NO_OTHER_FG,(filterFUNC)APPFUNC_filterViewedNoOtherFG},
	{E_XFILTER_ON_DEMAND_BOX_OFFICE,(filterFUNC)APPFUNC_FilterOnDemandBoxOffice},
	{E_XFILTER_ON_DEMAND,(filterFUNC)APPFUNC_FilterOnDemand},
	{E_XFILTER_SEARCH_BY_PARAMS,(filterFUNC)APPFUNC_filterSearchByParams},
	{E_XFILTER_NO_RECORDED, (filterFUNC)APPFUNC_filterNoRecorded},
	{E_XFILTER_HIDDEN_NO_FUTURE, (filterFUNC)APPFUNC_filterHiddenNoFuture},
	{E_XFILTER_TEMP,(filterFUNC)APPFUNC_filterTemp},
	{E_XFILTER_NONE, (filterFUNC)XNULL} /* dummy, to sign last item */
};

/* Mapping of Project Sort-types to Sort functions */
APPFUNC_SORT project_appfunc_sorts[] =
{	
	{E_XSORT_VISIBILITY_WINDOW,(sortFUNC)APPFUNC_sortVisibilityWindow},
	{E_XSORT_BOX_OFFICE_AZ,(sortFUNC)APPFUNC_sortBoxOfficeAZ},
	{E_XSORT_ALPHABETICALLY_CHANNEL,(sortFUNC)APPFUNC_sortAlphabeticallyChannel},
	{E_XSORT_CHANNEL_TIME, (sortFUNC)APPFUNC_sortChannelTime},
	{E_XSORT_NONE, (sortFUNC)XNULL} /* dummy, to sign last item */
};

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

	XDEBUG_HIGH_REPORT_2(0u, "E_XCATALOG_PROP_STREAM_DEFINITION_TYPE=%d Prog_handle:%d",streamDefinitionType,prog_handle);

    if (stat == X_OK) {
        switch (streamDefinitionType) {
            case XSTREAM_DEFINITION_TYPE_VIDEO_HD:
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
	int i;
	XUCHAR copyIndex = XCATALOG_COPY_INDEX_DEFAULT;
	*LastIndex = XCATALOG_COPY_INDEX_DEFAULT;


	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	if (stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}


	if (stat == X_OK)
		stat = XCATALOG_GetNumItems(cat_handle, &num);

	for (i = 0; i < num; ++i)
	{
		if (stat == X_OK)
			handle_stat = XCATALOG_GetItem (cat_handle,
			&checked_prog_handle, i);
		if ((handle_stat != X_OK) && (stat == X_OK))
			stat = handle_stat;

		if (stat == X_OK)
			stat = XCATALOG_GetPropNumber (cat_handle,
			checked_prog_handle, E_XCATALOG_PROP_COPY_INDEX, (XULONG*)&copyIndex);

		XDEBUG_LOW_REPORT_3(0u, "Looking for last copy index: i: %d, index: %d, lastIndex: %d\n",
			i, copyIndex, *LastIndex);

		if (copyIndex > *LastIndex)
			*LastIndex = copyIndex;
		/*free program handle*/
		if (handle_stat == X_OK)
			handle_stat = XCATALOG_FreeProgramHandle (
			cat_handle, checked_prog_handle);
		if ((handle_stat != X_OK) && (stat == X_OK))
			stat = handle_stat;
	}


	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	XDEBUG_LOW_REPORT_1(0u, "LastIndex = %u  \n", *LastIndex);

	return stat;
}

PRVFUNC XSTATUS APPFUNC_GetFilterByTypeProject(XFILTER_FUNC_TYPE filter_type,
											   filterFUNC* filter)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetFilterByTypeProject)

    XSTATUS stat = X_OK;
    int index = 0;

    *filter = XNULL;

	while(project_appfunc_filters[index].filter_type != E_XFILTER_NONE){

		if(project_appfunc_filters[index].filter_type == filter_type){
			*filter = project_appfunc_filters[index].filter_func;
			break;
		}
		index++;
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
    int index = 0;

    *filter_type = E_XFILTER_NONE;

	while(project_appfunc_filters[index].filter_func != XNULL){

		if(project_appfunc_filters[index].filter_func == filter){
			*filter_type = project_appfunc_filters[index].filter_type;
			break;
		}
		index++;
	}

	/* if didn't find filter type- error */
	if((filter != XNULL) && (*filter_type == E_XFILTER_NONE )){  
		stat = E_APPFUNC_INVALID_PARAMS;
	}

	return stat;
}

PRVFUNC XSTATUS APPFUNC_GetSortByTypeProject(XSORT_FUNC_TYPE sort_type,
											 sortFUNC *sort)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetSortByTypeProject)

    XSTATUS stat = X_OK;
	int index = 0;

    *sort = XNULL;

	while(project_appfunc_sorts[index].sort_type != E_XSORT_NONE){

		if(project_appfunc_sorts[index].sort_type == sort_type){
			*sort = project_appfunc_sorts[index].sort_func;
			break;
		}
		index++;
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
	int index = 0;

    *sort_type = E_XSORT_NONE;

	while(project_appfunc_sorts[index].sort_func != XNULL){

		if(project_appfunc_sorts[index].sort_func == sort){
			*sort_type = project_appfunc_sorts[index].sort_type;
			break;
		}
		index++;
	}

	/* if didn't find sort type- error */
	if((sort != XNULL) && (*sort_type == E_XSORT_NONE )){  
		stat = E_APPFUNC_INVALID_PARAMS;
	}

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortTimeInternal (XCATHANDLE    cat_handle,
										XPROGHANDLE   progHandle1,
										XPROGHANDLE   progHandle2,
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

    XPROGRAM_ID	progId1 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
    XPROGRAM_ID	progId2 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
	XSTATUS stat1, stat2 ;
	XLONG sortOrder = 0;

	/* Compare Program ID's */
	stat1 = XCATALOG_GetPropNumber (cat_handle,
		progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber (cat_handle,
		progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));
	
	/* same program */
	if (progId1 == progId2) 
        return 0;

	/* compare time */
	sortOrder = APPFUNC_CompareProgramTime(cat_handle, progHandle1, progHandle2, time_prop);

	/* compare logical channel */
	if (sortOrder == 0){
 		sortOrder = APPFUNC_CompareLogicalChannel(cat_handle, progHandle1, progHandle2);
	}
	
	if (sortOrder == 0){
		
		/* If we got here this means it's the same event with different entries,
		so we sort by program id, unless we get a different requirement. */
    
		if (progId1 < progId2) {
			sortOrder = -1;
		}
		else if (progId1 > progId2) {
			sortOrder = 1;
		}
	}

	/* In order to remove compilation warning, we check the status here */
	if((stat1 != X_OK) || (stat2 == !X_OK))
		return 0;

	return sortOrder;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_CompareProgramTime(XCATHANDLE    cat_handle,
										 XPROGHANDLE   progHandle1,
										 XPROGHANDLE   progHandle2,
										 XCATALOG_PROP time_prop)
/*!<
  \Description: Sort programs according to their time.
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
	  \- time_prop :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_CompareProgramTime)

    XTIME	time1 = XTIME_NULL;				/* start time */
    XTIME	time2 = XTIME_NULL;				/* start time */
    XSTATUS stat1, stat2 ;
    XCATALOG_PROP time_prop1,time_prop2;    /* time property to sort with, for each program */
    XBOOL isPullVOD1,isPullVOD2;            /* does program have PullVOd strategy */

    /* For PullVOD items, need to compare by booking_time property */
    /* find sort prop_time for prog1 */
    stat1 = XCATALOG_GetPropBool(cat_handle,
	    progHandle1, E_XCATALOG_PROP_STRATEGY_PULL_VOD, &isPullVOD1);

	if(isPullVOD1 == XTRUE){
	    time_prop1 = E_XCATALOG_PROP_BOOKING_TIME;
	}
	else{
	    time_prop1 = time_prop;
	}

	/* find sort prop_time for prog2 */
    stat2 = XCATALOG_GetPropBool(cat_handle,
		progHandle2, E_XCATALOG_PROP_STRATEGY_PULL_VOD, &isPullVOD2);

    if(isPullVOD2 == XTRUE){
		time_prop2 = E_XCATALOG_PROP_BOOKING_TIME;
    }
    else{
    	time_prop2 = time_prop;
    }

    /* compare according to scheduled time */
    stat1 = XCATALOG_GetPropNumber(cat_handle,
		progHandle1, time_prop1, &(time1.time));
    stat2 = XCATALOG_GetPropNumber(cat_handle,
		progHandle2, time_prop2, &(time2.time));

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    /* return the right order if no equality */
    if (TDATE_Compare (time1, time2) != 0)
        return TDATE_Compare (time1, time2);

    /* In order to remove compilation warning, we check the status here */
	if((stat1 != X_OK) || (stat2 == !X_OK))
		return 0;

    return 0;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_CompareLogicalChannel(XCATHANDLE cat_handle,
											XPROGHANDLE progHandle1,
											XPROGHANDLE progHandle2)
/*!<
  \Description: Sort by logical channel ID
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_CompareLogicalChannel)

	XSTATUS stat1, stat2 ;
    XUSHORT lg_id1, lg_id2 ;
   
    /* Compare logical_channel_id*/
    stat1 = XCATALOG_GetPropNumber(cat_handle,
		progHandle1, E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)(&lg_id1));
    stat2 = XCATALOG_GetPropNumber(cat_handle,
		progHandle2, E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)(&lg_id2));

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (lg_id2 < lg_id1) {
        return 1;
    }
    else if (lg_id2 > lg_id1) {
        return -1;
    }
	
	/* In order to remove compilation warning, we check the status here */
	if((stat1 != X_OK) || (stat2 == !X_OK))
		return 0;

    return 0;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortTime ( XCATHANDLE cat_handle,
								XPROGHANDLE progHandle1,
								XPROGHANDLE progHandle2)
/*!<
  \Description: Default sort used by the EPG when displaying programs
				to the user according to their time. 
				Sort by time, channel and prog ID.
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	return APPFUNC_sortTimeInternal(cat_handle, progHandle1, progHandle2, E_XCATALOG_PROP_START_TIME);
}
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortChannelTime ( XCATHANDLE cat_handle,
										XPROGHANDLE progHandle1,
										XPROGHANDLE progHandle2)
/*!<
  \Description: Sort used by the EPG for displaying record/reminder icons in the TV guide grid.
				Sort by channel, time and prog ID.
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortChannelTime)

	XPROGRAM_ID	progId1 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
    XPROGRAM_ID	progId2 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
	XSTATUS stat1, stat2 ;
	XLONG sortOrder = 0;

	/* Compare Program ID's */
	stat1 = XCATALOG_GetPropNumber (cat_handle,
		progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber (cat_handle,
		progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

	 /* same program */
	if (progId1 == progId2)
        return 0;

	/* sort by channel */
	sortOrder = APPFUNC_CompareLogicalChannel(cat_handle, progHandle1, progHandle2);

	/* sort by time */
	if (sortOrder == 0){
 		sortOrder = APPFUNC_CompareProgramTime(cat_handle, progHandle1, progHandle2, E_XCATALOG_PROP_START_TIME);
	}
	
	if (sortOrder == 0){
		
		/* If we got here this means it's the same event with different entries,
		so we sort by program id, unless we get a different requirement. */
		if (progId1 < progId2) {
			sortOrder = -1;
		}
		else if (progId1 > progId2) {
			sortOrder = 1;
		}
	}
	
	/* In order to remove compilation warning, we check the status here */
	if((stat1 != X_OK) || (stat2 == !X_OK))
		return 0;

	return sortOrder;		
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
    XBOOL	is_state_active1 = XFALSE, is_state_active2 = XFALSE; /* to indicate if we are in the specified state */
    int	compare = 0 /* the compare results */;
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


	stat1 = APPFUNC_GetEventNameSearchString(cat_handle,prog_handle1,name1);
	stat2 = APPFUNC_GetEventNameSearchString(cat_handle,prog_handle2,name2);

 	if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

	if(name1[0] == '\0'){
		if(name2[0] == '\0')	/* both are not initialized */
            return APPFUNC_sortTime(cat_handle, prog_handle1, prog_handle2);/* compare time */
        else
            return -1; /* only the first was not initialized */
    }
    else if (name2[0] == '\0')	/* only the second was not initialized */
        return 1;

    compare = strncmp((char *) name1, (char *) name2, MW_MAX_EVENT_NAME);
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
	XBOOL is_in = XTRUE; /* should event be filtered in */
	XBOOL isCollapseMember = XFALSE;
	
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
	/* get E_XCATALOG_PROP_EVENT_BOOKING_STATUS instead of E_XCATALOG_PROP_EVENT_STATUS
	on SkyPlus code in order to catch RB event status as well */
    XCATALOG_GetPropNumber (cat_handle, prog_handle,
		E_XCATALOG_PROP_EVENT_BOOKING_STATUS, (XULONG *)&event_status);

    is_in = (XBOOL)((((event_status == E_XEVENT_STAT_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
              (event_status == E_XEVENT_STAT_RECORDING) ||
              (event_status==E_XEVENT_STAT_FAILED_RECORDING))  ? XTRUE:XFALSE) &&
           (APPFUNC_filterViewed(cat_handle, prog_handle)  ? XFALSE:XTRUE));

	/** filter out Collapse members **/
	if (is_in == XTRUE)
	{
		isCollapseMember=CTLG_PLUGIN_CLPS_IsCollapseMember(cat_handle, prog_handle); 
		if (isCollapseMember == XTRUE)
		is_in = XFALSE;
	}

    return is_in;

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
    XCLIENT_ID catalog_client_ID = XCLIENT_ILLEGAL_ID;
    XCLIENT_ID temp_client_ID = XCLIENT_ILLEGAL_ID;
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

	return XTRUE;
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
	XBOOL isIpvod = XFALSE;

	/* filter out IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if(isIpvod == XTRUE)
		return XFALSE;

	/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
	/* fix to NDSqc00137691- remove next check as it probably incorrect-
	PVOD events should also be filtered in */
	/*
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);
	if ((stat == X_OK) && ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;
	*/
	/* end- fix to NDSqc00137691*/
	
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


/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterOnDemandBoxOffice(_in_ XCATHANDLE cat_handle,
											  _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Filters in events that have ALL of the following conditions:
      1. the F_XPLANNER_FLAGS_ON_DEMAND_PLANNER flag is on in E_XCATALOG_PROP_PLANNER_FLAGS property
	  2. event genre == movie (6)
	  3. event sub-genre == filter data (set by XCATALOG_SetFilterData function)
	  4. either IPPV or OPPV flags are on in E_XCATALOG_PROP_CA_FLAGS
      5. event was NOT removed from anytime e.g prop E_XCATALOG_PROP_REMOVED_FROM_ANYTIME == XFALSE

  \Parameters:
      \- msg :
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_FilterOnDemandBoxOffice)

	XSTATUS	stat = X_OK;
    XULONG planer_flags = 0;
	XUCHAR prog_genre_subgenre = 0;
	XUCHAR ca_flags = 0;
	XULONG filterData = 0;
	XBOOL isIpvod = XFALSE;
    XBOOL isRemoved = XFALSE;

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

	if ((stat != X_OK) || ((ca_flags & (IPPV_FLAG | OPPV_FLAG)) == 0))
		return XFALSE;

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

    /* filter out if removed from anytime */
	isRemoved = CTLG_PLUGIN_PVOD_CONTROL_IsRemovedFromAnytime(cat_handle,prog_handle);
	
	if ((stat != X_OK) || (isRemoved == XTRUE))
        return XFALSE;

	return XTRUE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterOnDemand(_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Filters in events that have ALL of the following conditions:
      1. the F_XPLANNER_FLAGS_ON_DEMAND_PLANNER flag is on in E_XCATALOG_PROP_PLANNER_FLAGS property
	  2. event genre == filter data (set by XCATALOG_SetFilterData function)
      3. event was NOT removed from anytime e.g prop E_XCATALOG_PROP_REMOVED_FROM_ANYTIME == XFALSE
  \Parameters:
      \- msg :
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_FilterOnDemand)

	XSTATUS	stat = X_OK;
    XULONG planer_flags = 0;
	XULONG filterData = 0;
	XUCHAR prog_genre_subgenre = 0;
	XBOOL is_to_del = XFALSE;
	XBOOL isIpvod = XFALSE;
	XBOOL isCollapseMember = XFALSE;
    XBOOL isRemoved = XFALSE;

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
      
    /* filter out if removed from anytime */
    isRemoved = CTLG_PLUGIN_PVOD_CONTROL_IsRemovedFromAnytime(cat_handle,prog_handle);
    
    if ((stat != X_OK) || (isRemoved == XTRUE))
        return XFALSE;

	/** filter out Collapse members **/
	isCollapseMember=CTLG_PLUGIN_CLPS_IsCollapseMember(cat_handle, prog_handle); 
	if ((stat== X_OK) && (isCollapseMember == XTRUE))
		return XFALSE;
	
	return XTRUE;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortVisibilityWindow(XCATHANDLE  cat_handle,
										   XPROGHANDLE progHandle1,
										   XPROGHANDLE progHandle2)
/*!<
  \Description: sort order:
      Sort by E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME (latest is first earliest is last),
      The secondary criteria is alphabetical order )A,,Z)
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortVisibilityWindow)

	XSTATUS stat = X_OK;
	XTIME plannerVisibilityTime1 = XTIME_NULL;
	XTIME plannerVisibilityTime2 = XTIME_NULL;
	int plannerVisibilityTimeCompResult = 0;
    XSTATUS stat1 = X_OK;
    XSTATUS stat2 = X_OK;
    XUCHAR eventName1[MW_MAX_EVENT_NAME + 1];
    XUCHAR eventName2[MW_MAX_EVENT_NAME + 1];
    int strcmpResult = 0;

	/* compare by E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME value */
	stat = XCATALOG_GetPropNumber(cat_handle, progHandle1,
		E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(plannerVisibilityTime1.time));
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) return 0;

	stat = XCATALOG_GetPropNumber(cat_handle, progHandle2,
		E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(plannerVisibilityTime2.time));
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) return 0;

	plannerVisibilityTimeCompResult = TDATE_Compare(plannerVisibilityTime1, plannerVisibilityTime2);

	if (plannerVisibilityTimeCompResult != 0)
		return ((-1) * plannerVisibilityTimeCompResult);

    /* Added sedsecondary criteria compare */
    stat1 = APPFUNC_GetEventNameSearchString(cat_handle,progHandle1,eventName1);
    stat2 = APPFUNC_GetEventNameSearchString(cat_handle,progHandle2,eventName2);

    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    strcmpResult = strncmp( (char*)eventName1, (char*)eventName2, MW_MAX_EVENT_NAME + 1);
    if (strcmpResult < 0)
        return -1;
    if (strcmpResult > 0)
        return 1;

	return 0;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortBoxOfficeAZ(XCATHANDLE cat_handle,
									  XPROGHANDLE progHandle1,
									  XPROGHANDLE progHandle2)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortBoxOfficeAZ)

   	XSTATUS stat1 = X_OK;
   	XSTATUS stat2 = X_OK;
	XUCHAR eventName1[MW_MAX_EVENT_NAME + 1];
	XUCHAR eventName2[MW_MAX_EVENT_NAME + 1];
	int strcmpResult = 0;
	XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL;
	XPROGRAM_ID progId2 = XPROGRAM_ID_ILLEGAL;
	XTIME plannerVisibilityTime1 = XTIME_NULL;
	XTIME plannerVisibilityTime2 = XTIME_NULL;
	int plannerVisibilityTimeCompResult = 0;
 
	stat1 = APPFUNC_GetEventNameSearchString(cat_handle,progHandle1,eventName1);
	stat2 = APPFUNC_GetEventNameSearchString(cat_handle,progHandle2,eventName2);

 	if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

	if(eventName1[0] == '\0'){
		if(eventName2[0] != '\0'){ /* only the first was not initialized */	
            return -1; 
		}
    }
    else if (eventName2[0] == '\0')	/* only the second was not initialized */
        return 1;
 

    strcmpResult = strncmp((char*) &(eventName1),(char*) &(eventName2), MW_MAX_EVENT_NAME);
    if (strcmpResult < 0)
        return -1;
    if (strcmpResult > 0)
        return 1;

	/* the sub-strings are identical, compare by E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME value */
	stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1,
		E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(plannerVisibilityTime1.time));
	stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2,
		E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(plannerVisibilityTime2.time));	
	XDEBUG_ASSERT(stat1 == X_OK && stat2 == X_OK);
	if ((stat1 != X_OK) || (stat2 != X_OK)) return 0;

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

	if (progId1 != progId2)
        return ((progId1 < progId2) ? -1 : 1);

	return 0;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortAlphabeticallyChannel (XCATHANDLE  cat_handle,
												 XPROGHANDLE progHandle1,
												 XPROGHANDLE progHandle2)
/*!<
  \Description: Sort alphabetically by event name & channel name
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortAlphabeticallyChannel)

  	XSTATUS stat1 = X_OK;
   	XSTATUS stat2 = X_OK;
	XUCHAR name1[MW_MAX_EVENT_NAME + 1];
	XUCHAR name2[MW_MAX_EVENT_NAME + 1];
	int compare;

	/* Comapre acording event name search string */
	stat1 = APPFUNC_GetEventNameSearchString(cat_handle,progHandle1,name1);
	stat2 = APPFUNC_GetEventNameSearchString(cat_handle,progHandle2,name2);

	if ( (stat1 != X_OK) || (stat2 != X_OK) ) 
        return 0;

	if((name1[0] == '\0') && (name2[0] != '\0')){ /* only the first was not initialized */
            return -1; 
    }
    else if ((name1[0] != '\0') && (name2[0] == '\0'))	/* only the second was not initialized */
        return 1;

    compare = strncmp((char *) name1, (char *) name2,MW_MAX_EVENT_NAME );
    if (compare < 0)
        return -1;
    if (compare > 0)
        return 1;


	/* Comapre acording channel name. Case sensetive. */		
	stat1 = XCATALOG_GetPropString(cat_handle, progHandle1, E_XCATALOG_PROP_CHANNEL_NAME, name1);
	stat2 = XCATALOG_GetPropString(cat_handle, progHandle2, E_XCATALOG_PROP_CHANNEL_NAME, name2);

	if ( (stat1 != X_OK) || (stat2 != X_OK) )
        return 0;

	stat1 = CATALOG_toUpper(name1);
	stat2 = CATALOG_toUpper(name2);

	if ( (stat1 != X_OK) || (stat2 != X_OK) )
        return 0;
	
    compare = strncmp((char *) name1, (char *) name2, MW_MAX_EVENT_NAME);
    if (compare < 0)
        return -1;
    if (compare > 0)
        return 1;

	return 0;

}

/*---------------------------------------------------------------------------*/
PUBFUNC XLONG APPFUNC_sortCollapseRule ( XCATHANDLE cat_handle,
									 XPROGHANDLE progHandle1,
									 XPROGHANDLE progHandle2)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortCollapseRule)

  	XSTATUS stat1 = X_OK;
   	XSTATUS stat2 = X_OK;
	XUCHAR name1[MW_MAX_EVENT_NAME + 1];
	XUCHAR name2[MW_MAX_EVENT_NAME + 1];
	XUCHAR cleanName1[MW_MAX_EVENT_NAME + 1];
	XUCHAR cleanName2[MW_MAX_EVENT_NAME + 1];
	int compare;

	/* Compare according to event name name. Non case sensitive. */		
	stat1 = XCATALOG_GetPropString(cat_handle, progHandle1, E_XCATALOG_PROP_EVENT_NAME, name1);
	stat2 = XCATALOG_GetPropString(cat_handle, progHandle2, E_XCATALOG_PROP_EVENT_NAME, name2);

	if ( (stat1 != X_OK) || (stat2 != X_OK) ) 
        return 0;

	if((name1[0] == '\0') && (name2[0] != '\0')){ /* only the first was not initialized */
            return -1; 
    }
    else if ((name1[0] != '\0') && (name2[0] == '\0'))	/* only the second was not initialized */
        return 1;

	/* Remove DVB characters and then compare */ 	
	APPFUNC_RemoveDvbCharacters((const XUCHAR*) name1, cleanName1);
	APPFUNC_RemoveDvbCharacters((const XUCHAR*)name2, cleanName2);
	
	stat1 = CATALOG_toUpper(cleanName1);
	stat2 = CATALOG_toUpper(cleanName2);

	if ( (stat1 != X_OK) || (stat2 != X_OK) )
        return 0;

    compare = strncmp((char *) cleanName1, (char *) cleanName2, MW_MAX_EVENT_NAME);
    if (compare < 0)
        return -1;
    if (compare > 0)
        return 1;


	/* Compare according to channel name. Non case sensetive. */		
	stat1 = XCATALOG_GetPropString(cat_handle, progHandle1, E_XCATALOG_PROP_CHANNEL_NAME, name1);
	stat2 = XCATALOG_GetPropString(cat_handle, progHandle2, E_XCATALOG_PROP_CHANNEL_NAME, name2);

	if ( (stat1 != X_OK) || (stat2 != X_OK) )
        return 0;

	stat1 = CATALOG_toUpper(name1);
	stat2 = CATALOG_toUpper(name2);

	if ( (stat1 != X_OK) || (stat2 != X_OK) )
        return 0;
	
    compare = strncmp((char *) name1, (char *) name2, MW_MAX_EVENT_NAME);
    if (compare < 0)
        return -1;
    if (compare > 0)
        return 1;


	return 0;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XLONG APPFUNC_sortCollapseRuleTime ( XCATHANDLE cat_handle,
											 XPROGHANDLE progHandle1,
											 XPROGHANDLE progHandle2)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortCollapseRuleTime)

	XLONG sortOrder = 0;
	
	sortOrder = APPFUNC_sortCollapseRule(cat_handle,progHandle1,progHandle2);

	if(sortOrder == 0){
		sortOrder = APPFUNC_sortTimeReverse(cat_handle,progHandle1,progHandle2);
	}

	return sortOrder;
}

/*===========================================================================*/
PUBFUNC XSTATUS	APPFUNC_UpdateProjectVersion(_in_ XUCHAR currentVersion,
											 _in_ XUCHAR prevVersion)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_UpdateProjectVersion)

	XSTATUS stat=XSTATUS_OK;

    if((prevVersion < (XTV_CATALOG_VERSION_SKY_PLUS_PR7))  && 
	   (currentVersion >= (XTV_CATALOG_VERSION_SKY_PLUS_PR7)))
	 {
        stat = APPFUNC_UpdateNewVersionPR7();
		XERR_GO(stat == XSTATUS_OK);
	 }

	 if((prevVersion < (XTV_CATALOG_VERSION_SKY_PLUS_ORCHID_1_55))  && 
	   (currentVersion >= (XTV_CATALOG_VERSION_SKY_PLUS_ORCHID_1_55)))
	 {
        stat = APPFUNC_UpdateNewVersionOrchid155();
		XERR_GO(stat == XSTATUS_OK);
	 }

     if((prevVersion < XTV_CATALOG_VERSION_SKY_PLUS_NEW_STATUSES) &&
        (currentVersion >= (XTV_CATALOG_VERSION_SKY_PLUS_NEW_STATUSES)))
     {
         stat = APPFUNC_UpdateNewStatuses();
		 XERR_GO(stat == XSTATUS_OK);

     }
         

	 
	XDEBUG_EXIT_POINT;
	return (stat);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterSearchByParams ( XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter acording given parameters, set by XCATALOG_VIEW_AddFilterParam.
  \Parameters:

      \- cat_handle :
      \- prog_handle :
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterSearchByParams)

	XSTATUS stat=X_OK;
	XBOOL is_in=XTRUE;
    XBOOL isEventNameSet = XFALSE;       /*indicates whether event name has been set instead of checking NULL string */
	XUCHAR filter_param_str[MW_MAX_EVENT_NAME+1];
	XUCHAR prop_str[MW_MAX_EVENT_NAME+1];
	XUCHAR clean_prop_str[MW_MAX_EVENT_NAME+1]; /* event name without DVB characters */
	XULONG filter_param_ulong = 0;
	XULONG filter_param_genre = 0;
	XULONG filter_param_sub_genre = 0;
	XULONG prop_ulong = 0;
	XUCHAR prop_uchar = 0;
	XUCHAR prog_genre_subgenre = 0;
	XUCHAR prog_genre = 0;
	XUCHAR prog_sub_genre = 0;
	int string_len = 0;
	XFILTER_FUNC_TYPE filter_param_secFilter; /* secondary filter */
	filterFUNC secFilter = (filterFUNC)XNULL;
	XBOOL isCollapseMember = XFALSE;
		
	/** Search according to event name search string **/

	if ((stat == X_OK) && (is_in == XTRUE)){
		stat = XCATALOG_VIEW_GetFilterParamString(cat_handle, 
			XCATALOG_FILTER_PARAM_EVENT_NAME_SEARCH_STRING, filter_param_str);
	}
	
	/* get event name search string and compare */
	if ((stat == X_OK) && (is_in == XTRUE) && (filter_param_str[0] != '\0')) {
		stat = APPFUNC_GetEventNameSearchString(cat_handle,prog_handle,prop_str);
	}
	
	if ((stat == X_OK) && (is_in == XTRUE) && (filter_param_str[0] != '\0')) {
		/* we only change filter_param_str to upper-case, no other manipulation of the string is done */
		CATALOG_toUpper(filter_param_str);

		string_len = strlen((char *) filter_param_str);
		/*  compare sub-string (filter_param_str), by comparing length of filter_param_str only */

		if(strncmp((char *) prop_str, (char *) filter_param_str,string_len) != 0){
			is_in = XFALSE;
		}
	}

	/** Search according to event name without DVB characters **/

	if ((stat == X_OK) && (is_in == XTRUE)){
		stat = XCATALOG_VIEW_GetFilterParamString(cat_handle, 
			XCATALOG_FILTER_PARAM_EVENT_NAME, filter_param_str);
	}
	
    /* Manual recording event's name is an empty string, therefore need to check whether this filter param was set and not to check NULL string */ 
	isEventNameSet = CATALOG_IsEventNameSet(cat_handle);

	if ((stat == X_OK) && (is_in == XTRUE) && (isEventNameSet == XTRUE)){
	
		prop_str[0] = '\0';
        clean_prop_str[0] = '\0';
		stat = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_NAME, prop_str);
	}
	
	/* When comparing strings, need to remove DVB chars from event name & convert to upper case*/
	if ((stat == X_OK) && (is_in == XTRUE) && (isEventNameSet == XTRUE)) {
		CATALOG_toUpper(filter_param_str);
		APPFUNC_RemoveDvbCharacters((const XUCHAR*) prop_str, clean_prop_str);
		CATALOG_toUpper(clean_prop_str);
		if(strcmp((char*)filter_param_str, (char*)clean_prop_str)!= 0){
			is_in = XFALSE;
		}
	}

	/** Search according channel name **/
	if ((stat == X_OK) && (is_in == XTRUE)) {
		stat = XCATALOG_VIEW_GetFilterParamString(cat_handle, XCATALOG_FILTER_PARAM_CHANNEL_NAME, filter_param_str);
	}
	
	if ((stat == X_OK) && (is_in == XTRUE) && (filter_param_str[0] != '\0')) {
		prop_str[0] = '\0';
		stat = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, prop_str);
	}

	if ((stat == X_OK) && (is_in == XTRUE) && (filter_param_str[0] != '\0')) {
		CATALOG_toUpper(filter_param_str);
		CATALOG_toUpper(prop_str);
		if(strcmp((char*)filter_param_str, (char*)prop_str)!= 0){
			is_in = XFALSE;
		}
	}

	/** Search according planner flags bitmask **/
	if ((stat == X_OK) && (is_in == XTRUE))	{		
		stat = XCATALOG_VIEW_GetFilterParamUlong(cat_handle, XCATALOG_FILTER_PARAM_PLANNER_FLAGS, 
			&filter_param_ulong);
	}
	
	if ((stat == X_OK) && (is_in == XTRUE) && (filter_param_ulong != 0))	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, &prop_ulong);
	}
	
	/* Compare bitmask of planner flags */
	if ((stat == X_OK) && (is_in == XTRUE) && (filter_param_ulong != 0)) {
		if ((filter_param_ulong & prop_ulong) == XFALSE ) {
	      is_in = XFALSE;
		}
	}

	/** Search according Genre & Sub-Genre bitmask **/	
	if ((stat == X_OK) && (is_in == XTRUE))	{
		stat = XCATALOG_VIEW_GetFilterParamUlong(cat_handle, XCATALOG_FILTER_PARAM_GENRE, &filter_param_genre);
	}	
	
	if ((stat == X_OK) && (is_in == XTRUE))	{
		stat = XCATALOG_VIEW_GetFilterParamUlong(cat_handle, 
			XCATALOG_FILTER_PARAM_SUB_GENRE, &filter_param_sub_genre);
	}									
	
	/* Genre and sub-genre are defined in same xuchar property.
		the 3 MSB bits of E_XCATALOG_PROP_GENRE are the genre and the 5 LSB of it are the sub-genre.
		We get the property from DB only if one of the fitler params is on, i.e. not equal zero.*/
	if ((stat == X_OK) && (is_in == XTRUE) && ((filter_param_genre != 0) || (filter_param_sub_genre != 0))){
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_GENRE, (XULONG*)&prog_genre_subgenre);
	}

	/* Comapre genre bit mask with prog_genre */
	if((stat == X_OK) && (is_in == XTRUE) && (filter_param_genre != 0)){
		/*get the genre (the 3 MSB bits) */
		prog_genre = prog_genre_subgenre>>5;
		if(X_IS_BIT_SET(filter_param_genre,prog_genre) == XFALSE){
			is_in = XFALSE;
		}
	}

	/* Comapre sub-genre bit mask with prog_sub_genre */
	if((stat == X_OK) && (is_in == XTRUE) && (filter_param_sub_genre != 0)){
		/*get the sub-genre (the 5 LSB bits), by setting zeros on 3 MSB bits */
		prog_sub_genre = prog_genre_subgenre & 0x1F;
		if(X_IS_BIT_SET(filter_param_sub_genre,prog_sub_genre) == XFALSE){
			is_in = XFALSE;
		}
	}	
	if (prog_genre_subgenre != 0){
		XDEBUG_LOW_REPORT_3(0u, "Filter by GENRE: genre property: %d, genre only: %d, subgenre only: %d\n", prog_genre_subgenre, prog_genre, prog_sub_genre);
	}

	/** Search according CA flags **/
	filter_param_ulong = 0;
	if ((stat == X_OK) && (is_in == XTRUE))	{		
		stat = XCATALOG_VIEW_GetFilterParamUlong(cat_handle, XCATALOG_FILTER_PARAM_CA_FLAGS, 
			&filter_param_ulong);
	}
	
	if ((stat == X_OK) && (is_in == XTRUE) && (filter_param_ulong != 0))	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_CA_FLAGS, (XULONG*)&prop_uchar);
	}
	
	/* Compare bitmask of CA flags */
	if ((stat == X_OK) && (is_in == XTRUE) && (filter_param_ulong != 0)) {
		/* check if one of the flags included by filter_param & property */
		if(
			( ((filter_param_ulong & IPPV_FLAG) && (prop_uchar & IPPV_FLAG)) == 0)
			&&
			( ((filter_param_ulong & OPPV_FLAG) && (prop_uchar & OPPV_FLAG)) == 0)
			)
		{
			is_in = XFALSE;
		}
	}

	/** filter out Collapse members **/
	if (is_in == XTRUE)
	{
		isCollapseMember=CTLG_PLUGIN_CLPS_IsCollapseMember(cat_handle, prog_handle); 
		if (isCollapseMember == XTRUE)
		is_in = XFALSE;
	}

	/** Filter out according secondary **/
	/* get secondary filter type */
	if ((stat == X_OK) && (is_in == XTRUE))	{		
		stat = XCATALOG_VIEW_GetFilterParamUlong(cat_handle, XCATALOG_FILTER_PARAM_SECONDARY_FILTER_FUNC, 
			(XULONG*)&filter_param_secFilter);
	}
	
	/* get filter func */
	if ((stat == X_OK) && (is_in == XTRUE) && (filter_param_secFilter != (XFILTER_FUNC_TYPE)XNULL)) {		
		stat = APPFUNC_GetFilterByType(filter_param_secFilter, &secFilter);
	}

	/* filter acording to the secondery filter */
	if ((stat == X_OK) && (is_in == XTRUE) && (filter_param_secFilter != (XFILTER_FUNC_TYPE)XNULL) 
		&& (secFilter != (filterFUNC)XNULL)) {		
		if(secFilter(cat_handle,prog_handle) == XFALSE){
			is_in = XFALSE;
		}
	}

	return is_in;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterNoRecorded ( XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter out hidden and recorded events i.e. past events.
  \Parameters:

      \- cat_handle :
      \- prog_handle :
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterNoRecorded)

	XSTATUS stat = X_OK;
	XBOOL is_in = XTRUE;
	XEVENT_STATUS	event_status;
	
	is_in = APPFUNC_filterHide(cat_handle, prog_handle);
	
	/* filter out RECORDED events (i.e. past events) */
	if ((stat == X_OK) && (is_in == XTRUE)){
		/* get E_XCATALOG_PROP_EVENT_BOOKING_STATUS instead of E_XCATALOG_PROP_EVENT_STATUS
		on SkyPlus code in order to catch RB event status as well */
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_BOOKING_STATUS, (XULONG *)&event_status);

		is_in = (XBOOL)(((event_status == E_XEVENT_STAT_FAILED_RECORDING)    ||
						(event_status == E_XEVENT_STAT_RECORDED)    ||
						(event_status == E_XEVENT_STAT_PARTIAL_RECORDED))
						? XFALSE:XTRUE);  
    }

	return is_in;
	

}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterHiddenNoFuture ( XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle)
/*!<
  \Description: Filters out hidden and future programs 
  \Parameters:

      \- cat_handle :
      \- prog_handle :
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XBOOL is_in_filter = XFALSE;
	XBOOL is_hidden = XFALSE;
	XBOOL is_future = XFALSE;

	is_hidden = APPFUNC_filterHide (cat_handle, prog_handle);
	is_future = CTLG_PLUGIN_CLPS_IsFutureByStatus(cat_handle, prog_handle);
	
	/* filter in event if not hidden and not future */
	if ((is_hidden == XTRUE) && (is_future == XFALSE))
	{
		is_in_filter = XTRUE;
	}
	return is_in_filter;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterTemp ( XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter in temporary programs.
  \Parameters:

      \- cat_handle :
      \- prog_handle :
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterTemp)

	XSTATUS stat = X_OK;
	XBOOL	is_temp = XFALSE;

	/* if program is temp, it should be filtered in */
	if(stat == X_OK) {
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_TEMP, &is_temp);
	}
	
	return is_temp;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_GetEventNameSearchString(_in_  XCATHANDLE cat_handle,
												 _in_  XPROGHANDLE prog_handle,
												 _out_ XUCHAR* search_str)
/*!<
  \Description: Get the search string of the program name.
  \Parameters:

      \- cat_handle : input catalog handle
      \- prog_handle : input program handle
	  \- search_str : output search string
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetEventNameSearchString)

	XSTATUS stat = X_OK;
	XBOOL is_initialized = XFALSE;
	XUCHAR name[MW_MAX_EVENT_NAME + 1];
	int subStringStartIndex = 0;
	int subStringLen = 0;
	int i = 0;

   /* check if name is initialized */
	if(stat == X_OK){
		stat = XINFO_Is_Initialized(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_NAME,
		&is_initialized);
	}


    if ((stat == X_OK) && (is_initialized == XFALSE)) {
		name[0] = '\0';
	}
 
    if ((stat == X_OK) && (is_initialized == XTRUE)) {
		stat = XCATALOG_GetPropString (cat_handle,
			prog_handle, E_XCATALOG_PROP_EVENT_NAME, name);
	}

	/* get the event name sub-string that we need to sort by */
	if ((stat == X_OK) && (is_initialized == XTRUE)) {
		APPFUNC_GetDvbSortSubStringBoundaries(name, sizeof(name),
			&subStringStartIndex, &subStringLen);
	}

	for (i = subStringStartIndex ; i< subStringStartIndex + subStringLen ; i++)
		if (islower(name[i]))
			name[i] = (XUCHAR)toupper(name[i]); /* convert to uppercase */


    /* put '\0' at the end of the sub-strings (for strcmp to work right) */
	name[subStringStartIndex + subStringLen] = '\0';
	
	strcpy((char*)search_str,(const char*)&(name[subStringStartIndex]));

	return stat;
}


PRVFUNC XSTATUS CATALOG_toUpper(XUCHAR* str)
{
	XDEBUG_DEFINE_FUNC(CATALOG_toUpper)

	int length = strlen((char*)str);
	int i = 0;

	for (i = 0 ; i< length ; i++){
		if (islower(str[i]))
			str[i] = (XUCHAR)toupper(str[i]); /* convert to uppercase */
	}
	
	return X_OK;
}


PRVFUNC XSTATUS APPFUNC_UpdateNewVersionPR7(void)
{
	 XDEBUG_DEFINE_FUNC(CATALOG_UpdateNewVersionPR7)

    XSTATUS     stat          = X_OK;
    XCATHANDLE  cat_handle    = XCATHANDLE_ILLEGAL;
    XSTATUS     cat_lock_stat = X_ERROR;
    XULONG      num           = 0;
    XULONG      i             = 0;
    XSTATUS     handle_stat   = X_ERROR;
    XPROGHANDLE prog_handle   = XPROGHANDLE_ILLEGAL;

    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle(&cat_handle);
    } /* if */

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    } /* if */

    if (stat == X_OK) {
        stat = XCATALOG_GetNumItems(cat_handle, &num);
    } /* if */

    for (i = 0;  (stat == X_OK) && (i < num);  i++) {

        handle_stat = XCATALOG_GetItem( cat_handle,
                                        &prog_handle,
                                        i);
        if ((handle_stat != X_OK) && (stat == X_OK)) {
            stat = handle_stat;
        } /* if */

		
		/* set cgms_a default value */
		if(stat == X_OK)
		{
            stat = CATALOG_SetPropNumberInternal( cat_handle, prog_handle,
                                                   E_XCATALOG_PROP_CGMS_A_DATA,
                                                   (XULONG)CGMS_A_DEFAULT_VALUE, XFALSE);
		} 

		/* Set Dynamic Subscription update default values */
		if (stat == X_OK) 
		{
			stat = CTLG_PLUGIN_DSU_SetDefaultValues(cat_handle, prog_handle);
		}

		/* Set PVOD control defalut values */
		if (stat == X_OK) 
		{
			stat = CTLG_PLUGIN_PVOD_CONTROL_SetDefaultValues(cat_handle, prog_handle);
		}

        /* If handle was received but update failed for some reason, then remove that entry. */
        if ((handle_stat == X_OK) && (stat != X_OK)) {
            XDEBUG_ERROR_3(0u, 
                           "CATALOG_UpdateNewVersionPR7: update failed: prog_handle=%d, index=%d, stat=0x%x\n",
                           prog_handle, i, stat);
            XDEBUG_LOW_REPORT_1(0u, "DeleteInt prog_handle=%d \n", prog_handle);

            stat = CATALOG_CommitDeleteItemInternal( cat_handle, prog_handle,
                                                     E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);
        } /* if */

        /* free program handle */
        if (handle_stat == X_OK) {
            handle_stat = XCATALOG_FreeProgramHandle( cat_handle, prog_handle);
        } /* if */
        
		if ((handle_stat != X_OK) && (stat == X_OK)) {
            stat = handle_stat;
        } /* if */

    } /* for */
    XDEBUG_ERROR_3(0u, "CATALOG_UpdateNewVersionPR7: prog_handle=%d, index=%d, stat=0x%x\n",
                    prog_handle, i, stat);

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;

} /* CATALOG_UpdateNewVersionPR7 */

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionOrchid155 (void)
{
    XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionOrchid155)
	
    XSTATUS stat = X_OK;
	XSTATUS	handle_stat = X_ERROR; /* program handle status */
	XSTATUS item_stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;/* program handle */
	XULONG i = 0, num = 0; /* searching on catalog */

	if (stat == X_OK) {
		stat = CATALOG_GetInternalHandle(&cat_handle);
	}
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	if (stat == X_OK)
		stat = XCATALOG_GetNumItems(cat_handle, &num);

	for (i = 0 ; i < num ; i++) {

		handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
		if ((handle_stat != X_OK) && (stat == X_OK))
			stat = handle_stat; /* keep the error in stat (the function returned value) */

		if (handle_stat != X_OK)
			continue;

		item_stat = X_OK;

		if(stat == X_OK){
			item_stat = CTLG_PLUGIN_CLPS_SetIsMemberRecordingDefaultValues(cat_handle,prog_handle);
		}

		if (item_stat != X_OK) {
			if (stat == X_OK)
				stat = item_stat; /* keep the error in stat (the func returned value) */

			XDEBUG_ERROR_3( XDEBUG_LABU_MSG_FLAG, 
				"Orchid1.55 NEW VERSION: update failed: prog_handle=%d, index=%d, stat=0x%x\n",
				prog_handle, i, stat);

			XDEBUG_ERROR_1( XDEBUG_LABU_MSG_FLAG ,
				           "DeleteInt prog_handle=%d \n", 
                           prog_handle);
			CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle, 
				E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);
		}

		/* free program handle */
		handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
		if ((handle_stat != X_OK) && (stat == X_OK))
			stat = handle_stat; /* keep the error in stat (the func returned value) */
	}

	XDEBUG_ERROR_1( XDEBUG_LABU_MSG_FLAG ,
		"finished: stat=%d\n", stat);

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return CATALOG_DEBUG_RETURN (stat);
}


PRVFUNC XSTATUS APPFUNC_UpdateNewStatuses(void)
{
    XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionOrchid155)
	
    XSTATUS stat = X_OK;
	XSTATUS	handle_stat = X_ERROR; /* program handle status */
	XSTATUS item_stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;/* program handle */
	XULONG i = 0, num = 0; /* searching on catalog */

	if (stat == X_OK) {
		stat = CATALOG_GetInternalHandle(&cat_handle);
	}
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	if (stat == X_OK)
		stat = XCATALOG_GetNumItems(cat_handle, &num);

	for (i = 0 ; i < num ; i++) {

		handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
		if ((handle_stat != X_OK) && (stat == X_OK))
			stat = handle_stat; /* keep the error in stat (the function returned value) */

		if (handle_stat != X_OK)
			continue;

		item_stat = X_OK;

		if(stat == X_OK){
			item_stat = CATALOG_updateBookingStatusProps(cat_handle, prog_handle);
		}

		if (item_stat != X_OK) {
			if (stat == X_OK)
				stat = item_stat; /* keep the error in stat (the func returned value) */

			XDEBUG_ERROR_3( XDEBUG_LABU_MSG_FLAG, 
				"New status NEW VERSION: update failed: prog_handle=%d, index=%d, stat=0x%x\n",
				prog_handle, i, stat);

			XDEBUG_ERROR_1( XDEBUG_LABU_MSG_FLAG ,
				           "DeleteInt prog_handle=%d \n", 
                           prog_handle);
			CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle, 
				E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);
		}

		/* free program handle */
		handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
		if ((handle_stat != X_OK) && (stat == X_OK))
			stat = handle_stat; /* keep the error in stat (the func returned value) */
	}

	XDEBUG_ERROR_1( XDEBUG_LABU_MSG_FLAG ,
		"finished: stat=%d\n", stat);

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return CATALOG_DEBUG_RETURN (stat);

}
#endif /* _APP_FUNC_C_ */

