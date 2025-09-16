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

PRVFUNC XBOOL APPFUNC_filterRecordAndMarkDeleted(XCATHANDLE cat_handle,
                                                 XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_FilterRecordedPVODPromo(_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterManualRecord (XCATHANDLE cat_handle,    
                                   							XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_FilterByQuota (XCATHANDLE cat_handle,
                                  						     XPROGHANDLE prog_handle);

PRVFUNC XLONG APPFUNC_sortVisibilityWindow (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);


PRVFUNC XLONG APPFUNC_sortBoxOfficeAZ (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);


PRVFUNC XBOOL APPFUNC_IsHistoryOnlyEvent(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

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
	{E_XFILTER_MANUAL_RECORD,(filterFUNC)APPFUNC_filterManualRecord},
    {E_XFILTER_RECORD_AND_MARKED_DELETED,(filterFUNC)APPFUNC_filterRecordAndMarkDeleted},
    {E_XFILTER_RECORDED_PVOD_PROMO,(filterFUNC)APPFUNC_FilterRecordedPVODPromo},
	{E_XFILTER_BY_QUOTA, (filterFUNC)APPFUNC_FilterByQuota },       
	{E_XFILTER_NONE, (filterFUNC)XNULL} /* dummy, to sign last item */
};

/* Mapping of Project Sort-types to Sort functions */
APPFUNC_SORT project_appfunc_sorts[] =
{	
	{E_XSORT_VISIBILITY_WINDOW,(sortFUNC)APPFUNC_sortVisibilityWindow},
	{E_XSORT_BOX_OFFICE_AZ,(sortFUNC)APPFUNC_sortBoxOfficeAZ},
	{E_XSORT_NONE, (sortFUNC)XNULL} /* dummy, to sign last item */
};


/* Private functions */
PRVFUNC XLONG APPFUNC_sortTimeStatus( XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle1,
									  XPROGHANDLE prog_handle2);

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
	filterFUNC filter;
	sortFUNC sort;
	int i;
	int copyIndex = XCATALOG_COPY_INDEX_DEFAULT;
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
			checked_prog_handle, E_XCATALOG_PROP_COPY_INDEX, &copyIndex);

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

/*===========================================================================*/
PUBFUNC XSTATUS	APPFUNC_UpdateProjectVersion(_in_ XUCHAR currentVersion,
											 _in_ XUCHAR prevVersion)
{
	return (XSTATUS_OK);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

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

    stat1 = XCATALOG_GetPropNumber (cat_handle,
		progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber (cat_handle,
		progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (progId1 == progId2) /*same program*/
        return 0;

    /*compare according to scheduled time*/
    stat1 = XCATALOG_GetPropNumber(cat_handle,
		progHandle1, time_prop, &(time1.time));
    stat2 = XCATALOG_GetPropNumber(cat_handle,
		progHandle2, time_prop, &(time2.time));

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    /* Now ,I'm sure both times acquired normally : */
    /* return the right order if no equality */
    if (TDATE_Compare (time1, time2) != 0)
        return TDATE_Compare (time1, time2);

    /*Start time is equal -> compare logical_chnnel_id*/
    stat1 = XCATALOG_GetPropNumber(cat_handle,
		progHandle1, E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)(&lg_id1));
    stat2 = XCATALOG_GetPropNumber(cat_handle,
		progHandle2, E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)(&lg_id2));

    XDEBUG_ASSERT ((!stat1) && (!stat2));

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

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortTimeStatus( XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle1,
									  XPROGHANDLE prog_handle2)
/*!<
  \Description: Sort the list according to time first and in the case of equal
				time - according to the status
  \Parameters:
      \- cat_handle :
      \- prog_handle1 :
      \- prog_handle2 :
  \Returns: -1, 0, or 1 if the first program is less then, equal, or greater
			then second
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_sortTimeStatus)

	XSTATUS	stat1, stat2;
	XBOOL	is_state_active1 = XFALSE, is_state_active2 = XFALSE; /* to indicate if we are in the specified state */
	XTIME	time1 = XTIME_NULL;				/*start time*/
    XTIME	time2 = XTIME_NULL;				/*start time*/
	XUSHORT lg_id1, lg_id2 ;

	/* Same name - compare according to scheduled time*/
    stat1 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle1, E_XCATALOG_PROP_START_TIME, &(time1.time));
    stat2 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle2, E_XCATALOG_PROP_START_TIME, &(time2.time));

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    /* SKIT wanted to sort on ascending order if the times are not equal */
    if (TDATE_Compare (time1, time2) != 0)
        return TDATE_Compare (time1, time2);


    /* compare == 0 - same name and time - sort by viewed, recorded, booked :*/
    /* check if any program was viewed */
    is_state_active1 = APPFUNC_filterViewed(cat_handle, prog_handle1);
    is_state_active2 = APPFUNC_filterViewed(cat_handle, prog_handle2);
    if (is_state_active1) {
        if (!is_state_active2)/* only the first was viewed */
            return -1;
    }
    else if (is_state_active2) /* only the second was viewed */
        return 1;

    /* check if any program was recorded */
    is_state_active1 = APPFUNC_filterRecorded(cat_handle, prog_handle1);
    is_state_active2 = APPFUNC_filterRecorded(cat_handle, prog_handle2);
    if (is_state_active1) {
        if (!is_state_active2)	/* only the first was recorded */
            return -1;
    }
    else if (is_state_active2)	/* only the second was recorded */
        return 1;

    /* check if any program was booked */
    is_state_active1 = APPFUNC_filterBooked (cat_handle, prog_handle1);
    is_state_active2 = APPFUNC_filterBooked(cat_handle, prog_handle2);
    if (is_state_active1) {
        if (!is_state_active2)	/* only the first was booked */
            return -1;
    }
    else if (is_state_active2)	/* only the second was booked */
        return 1;

	/* both are viewed or recorded or booked */
	/* compare logical_chnnel_id */
    stat1 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle1, E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)(&lg_id1));
    stat2 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle2, E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)(&lg_id2));

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    /* Compare the logical id */
    if (lg_id2 < lg_id1) {
        return 1;
    }
    else if (lg_id2 > lg_id1) {
        return -1;
	}

	return 0;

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
    XBOOL	is_empty_name1 = XFALSE, is_empty_name2 = XFALSE; /* to indicate if name is null or not init */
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

    /* check if name is initialized */
    stat1 = XINFO_Is_Initialized(cat_handle, prog_handle1, E_XCATALOG_PROP_EVENT_NAME,
		&is_state_active1);
    stat2 = XINFO_Is_Initialized(cat_handle, prog_handle2, E_XCATALOG_PROP_EVENT_NAME,
		&is_state_active2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    /* check name alphabeticall order */
	if (is_state_active1)
	{
    stat1 = XCATALOG_GetPropString (cat_handle,
		prog_handle1, E_XCATALOG_PROP_EVENT_NAME, name1);
	}
	if (is_state_active2)
	{
    stat2 = XCATALOG_GetPropString (cat_handle,
		prog_handle2, E_XCATALOG_PROP_EVENT_NAME, name2);
	}
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

	/* At this point we have 2 names, or the events were sorted by time */
    /* check if any program is manual recording */
    stat1 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle1, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags1);
    stat2 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle2, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

	is_empty_name1 = ((! is_state_active1) || (is_state_active1 && (name1[0] == '\0')));
	is_empty_name2 = ((! is_state_active2) || (is_state_active2 && (name2[0] == '\0')));

	/* KTAL: if event is MR and has no name (not init or init but null), push the 
	event to end of list and sort according to time in between such events */
	if (EXT_FLAGS_IS_MANUAL_REC(ext_flags1) && is_empty_name1) {
        if (EXT_FLAGS_IS_MANUAL_REC(ext_flags2) && is_empty_name2)	
			/* both are manual recordings, with an empty name */
            return APPFUNC_sortTimeStatus(cat_handle, prog_handle1, prog_handle2);	/* compare time */
        else
            return 1;	/* only first is manual recording, with empty name */
    }
    else if (EXT_FLAGS_IS_MANUAL_REC(ext_flags2) && is_empty_name2)
		/* only second is manual recording, with empty name */
        return -1;

	/* If event is not MR, and it's name is not initialized, push the 
	event to the start of list, and internaly sort such events with time sort. */
    if (! is_state_active1) {
        if (! is_state_active2)	/* both are not initialized */
            return APPFUNC_sortTimeStatus(cat_handle, prog_handle1, prog_handle2);/* compare time */
        else
            return -1; /* only the first was not initialized */
    }
    else if (! is_state_active2)	/* only the second was not initialized */
        return 1;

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

    compare = strcmp((char *) &(name1[subStringStartIndex1]), (char *) &(name2[subStringStartIndex2]));
    if (compare < 0)
        return -1;
    if (compare > 0)
        return 1;

     return APPFUNC_sortTimeStatus(cat_handle, prog_handle1, prog_handle2);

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

    return ((((event_status == E_XEVENT_STAT_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
              (event_status == E_XEVENT_STAT_RECORDING) ||
              (event_status==E_XEVENT_STAT_FAILED_RECORDING))  ? XTRUE:XFALSE) &&
           (APPFUNC_filterViewed(cat_handle, prog_handle)  ? XFALSE:XTRUE));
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
	XULONG planer_flags = 0;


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

	XSTATUS	stat = X_OK;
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

	XSTATUS	stat = X_OK;
	XBOOL is_in_filter = XFALSE;
	XULONG planer_flags = 0;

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

	XSTATUS	stat = X_OK;
	XBOOL is_in_filter = XFALSE;
	XULONG planer_flags = 0;

	is_in_filter = APPFUNC_filterViewed (cat_handle, prog_handle);
	if (is_in_filter == XTRUE) {


		is_in_filter = APPFUNC_filterNoOtherForeground (cat_handle, prog_handle);
	}
	return is_in_filter;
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

	return XTRUE;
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
	XUCHAR updates = UPDATE_DEFAULT;	/*program updates*/
	XBOOL is_to_del = XFALSE;

	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber(cat_handle,
			prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, (XULONG *) & updates);
		if (stat == X_OK) {
			is_to_del = UPDATE_IS_DEL(updates);
		}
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

/*---------------------------------------------------------------------------*/
/** @brief Filter function filters in All items that are within the 
				record category (past, present, future) and events marked for deletion.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated.
    @return XTRUE if the event is in this filter  
*/
PRVFUNC XBOOL APPFUNC_filterRecordAndMarkDeleted(XCATHANDLE cat_handle,     
								   XPROGHANDLE prog_handle)
/*---------------------------------------------------------------------------*/
{
	XBOOL				is_in = XFALSE;
	
	/* We don't check history-only events */
	is_in = (APPFUNC_IsHistoryOnlyEvent(cat_handle, prog_handle) == XTRUE) ? XFALSE : XTRUE;

	if (is_in == XTRUE)
	{	/* Filter out event if it is not within the record category */
		is_in = (EVENT_InNoRecordState(cat_handle, prog_handle) == XTRUE) ? XFALSE : XTRUE;
	}

	return (is_in);
}
/*---------------------------------------------------------------------------*/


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
	if (stat != X_OK) return 0;

	stat = XCATALOG_GetPropNumber(cat_handle, progHandle2,
		E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(plannerVisibilityTime2.time));
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) return 0;

	plannerVisibilityTimeCompResult = TDATE_Compare(plannerVisibilityTime1, plannerVisibilityTime2);

	if (plannerVisibilityTimeCompResult != 0)
		return ((-1) * plannerVisibilityTimeCompResult);

	/* compare by E_XCATALOG_PROP_RECORD_TIME value */
	stat = XCATALOG_GetPropNumber(cat_handle, progHandle1,
		E_XCATALOG_PROP_RECORD_TIME, &(recordTime1.time));
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) return 0;

	stat = XCATALOG_GetPropNumber(cat_handle, progHandle2,
		E_XCATALOG_PROP_RECORD_TIME, &(recordTime2.time));
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) return 0;

	recordTimeCompResult = TDATE_Compare(recordTime1, recordTime2);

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

    /* check the event names are initialized */
    stat1 = XINFO_Is_Initialized(cat_handle, progHandle1,
		E_XCATALOG_PROP_EVENT_NAME, &isInitialized1);
	if ((stat1 != X_OK) || (isInitialized1 == XFALSE))
		return 1;

    stat2 = XINFO_Is_Initialized(cat_handle, progHandle2,
		E_XCATALOG_PROP_EVENT_NAME, &isInitialized2);
	if ((stat2 != X_OK) || (isInitialized2 == XFALSE))
		return -1;

    /* get the event names */
	stat1 = XCATALOG_GetPropString (cat_handle, progHandle1,
		E_XCATALOG_PROP_EVENT_NAME, eventName1);
	if (stat1 != X_OK)
		return 1;
    stat2 = XCATALOG_GetPropString (cat_handle, progHandle2,
		E_XCATALOG_PROP_EVENT_NAME, eventName2);
	if (stat2 != X_OK)
		return -1;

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

	/* compare the first char of sub-string 1 to the first char of sub-string 2 by this sorting role:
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
    XBOOL is_in = XTRUE;
    XBOOL is_sfrb = XTRUE;
    XSTATUS stat = X_OK;

    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags);

    if (stat == X_OK) {
		if (EXT_FLAGS_IS_MANUAL_REC(ext_flags) == XFALSE) {
            is_in = XFALSE;
        }
    }
    return is_in;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterRecordedPVODPromo(_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle)
{
/*!<
\Description:  	Filter function will give the recorded PVOD promo events		
\Parameters:
\- msg :
\Returns:
\*----------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(APPFUNC_FilterRecordedPVODPromo)

	XSTATUS		stat = X_OK;
	XUCHAR		updates = UPDATE_DEFAULT;	/*program updates*/
	XBOOL 		is_to_del = XFALSE;
	XBOOL		is_hidden = XFALSE;				/*is program hidden*/	
	XBOOL 		is_conf = XTRUE;					/*is conflict exist-return value*/	
	F_XBOOKING_TYPE  	booking_type = F_XBOOKING_TYPE_UNDEF;	
	XEVENT_STATUS		event_status  = E_XEVENT_STAT_ILLEGAL;	

	
	/*Check Is delete item*/
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, 
										(XULONG *) & updates);
		if (stat == X_OK) {
			is_to_del = UPDATE_IS_DEL(updates);
		}
	}

	if(is_to_del == XTRUE){
		is_conf = XFALSE;
	}

	 /*we don't check hidden programs*/
	 if ((stat == X_OK) && (is_conf == XTRUE))	 {
		stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden );
	 }	
	 if ((stat == X_OK) && (is_hidden == XTRUE)) {
       	is_conf = XFALSE;
	 }

	/*Check is the booking type is promo or not*/
	if ( (stat == X_OK) && (is_conf == XTRUE) ){
		stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, &booking_type);
		if((stat == X_OK)&&( (booking_type & F_XBOOKING_TYPE_PROMO) == F_XBOOKING_TYPE_UNDEF)){
			is_conf = XFALSE;	
		}
	}

	/*Is the the events are recorded or not*/
	if ( (stat == X_OK) && (is_conf == XTRUE) ){
		stat =   XCATALOG_GetPropNumber (cat_handle, prog_handle,
										   E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
		if ((stat == X_OK)&&(event_status != E_XEVENT_STAT_RECORDED) ){
			is_conf = XFALSE;
		}
	}
	return is_conf;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterByQuota (XCATHANDLE cat_handle,
                                  						     XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in all events on the disk belong to a specific quota
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_FilterByQuota)

	XSTATUS  stat = X_OK;				    /*function status*/
	XBOOL 	  is_deleted = XFALSE;                /*is program going to be deleted or not*/
	XBOOL 	  is_to_del = XFALSE;		    /*is program to be deleted (recording,playing)*/
	XBOOL 	  is_conf = XTRUE;			    /*is conflict exist-return value*/
	XBOOL	  isQuotaExist = XTRUE;
	XQUOTA_ID filter_by_quota_id = XQUOTA_ID_ILLEGAL;
	XQUOTA_ID quota_id = XQUOTA_ID_ILLEGAL;

	/*deleted programs are not conflicting*/
	/*we don't need to now since we immediately delete*/
	if (stat == X_OK){		
		stat = CATALOG_IsDeletedItem (cat_handle,prog_handle, &is_deleted);
		if ((stat == X_OK) && (is_deleted == XTRUE) && (is_conf == XTRUE)){
			is_conf = XFALSE;
		}
	}

	/*If program is going to be deleted filter it out*/
	if (stat == X_OK){
		stat = CATALOG_IsToBeDeletedItem (cat_handle,prog_handle, &is_to_del);
		if ((stat == X_OK) && (is_to_del == XTRUE) && (is_conf == XTRUE)){
			is_conf = XFALSE;
		}
	}

	/* check whether events is in the same quota */
	/*Get the Quota that we want to filter in*/
	if(stat == X_OK) {
		stat = XCATALOG_GetFilterData(cat_handle, (XULONG *) &filter_by_quota_id);
		if (stat == X_OK){
			stat = XQUOTA_IsPresent(filter_by_quota_id,&isQuotaExist);
		}
	}

	/*check if the quota that we got is a valid quota*/
	if ((stat == X_OK) && (!isQuotaExist) && (is_conf == XTRUE))	{
		is_conf = XFALSE;
	}

	/*get the event quota*/
	if(stat == X_OK){
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
										E_XCATALOG_PROP_DISK_QUOTA_ID, &quota_id);
	}
	/*compare the event quota and the filter quota*/
	if ((stat == X_OK) && (filter_by_quota_id != quota_id) &&(is_conf == XTRUE)){
		is_conf = XFALSE;
	}

	return is_conf;
}
/*---------------------------------------------------------------------------*/
/** @brief Check if an event is a history-only event.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated.
    @return XTRUE if the event is a history-only event  
*/
PRVFUNC XBOOL APPFUNC_IsHistoryOnlyEvent(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
/*---------------------------------------------------------------------------*/
{
	XSTATUS status = X_OK;
	XHISTORY_STATE history_state;
	
	status = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_HISTORY_STATE, (XULONG*)&history_state);
	if ( (status == XSTATUS_OK) && ((history_state == E_XHISTORY_STATE_SAVED) ||
									(history_state == E_XHISTORY_STATE_SAVING)) )
	{
		return XTRUE;
	}
	else
	{
		return XFALSE;
	}
}

#endif /* _APP_FUNC_C_ */

