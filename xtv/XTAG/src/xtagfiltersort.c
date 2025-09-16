/*****************************************************************************\
  Copyright (C) 2012  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Implementation details:

  ===========================================================================

\*****************************************************************************/

/******************************************************************************\
  \Include Files
\******************************************************************************/

#include "xtag.h"
#include "xtagfiltersort.h"

XDEBUG_DEFINE_FILE("xtagfiltersort", XTAG)


PKGFUNC XSTATUS XTAG_GetSortByType (_in_ XTAG_SORT_FUNC_TYPE sort_type,
										_out_ SORTFUNC *pSort)
{
		XDEBUG_DEFINE_FUNC(XTAG_GetSortByType)
		XSTATUS stat = X_OK;
		
		if (stat==X_OK){
		/*switch sort*/
		switch (sort_type){
		case E_XTAG_SORT_NONE:
			//*pSort = (XDB_SORT)XNULL;
			*pSort = (XDB_SORT) XTAG_SortNone;
			break;
		case E_XTAG_SORT_NAME_ASCENDING:
			*pSort=(XDB_SORT)XTAG_SortNameAscending;
			break;
		case E_XTAG_SORT_NAME_DECENDING:
			*pSort=(XDB_SORT)XTAG_SortNameDecending;
			break;	
		case E_XTAG_SORT_CREATION_TIME:
			*pSort=(XDB_SORT)XTAG_SortCreatedTime;
			break;
		case E_XTAG_SORT_TIME_REVERSE:
			*pSort = (XDB_SORT)XTAG_SortCreatedTimeReverse;
			break;
		/* -- End of change -- */
		default:
			*pSort=XNULL;
			break;
		}
	 }
	return stat;
}
PKGFUNC XSTATUS XTAG_GetFilterByType (_in_ XTAG_FILTER_FUNC_TYPE filter_type,
										_out_ FILTERFUNC *pFilter)
{
		XDEBUG_DEFINE_FUNC(XTAG_GetFilterByType)
		XSTATUS stat = X_OK;
		if (stat==X_OK){
		/*switch sort*/
		switch (filter_type){
		case E_XTAG_FILTER_NONE:
			*pFilter=(XDB_FILTER)XTAG_FilterNone;
			break;
		case E_XTAG_FILTER_DEFAULT:
			*pFilter=(XDB_FILTER)XTAG_FilterDefault;
			break;
		case E_XTAG_FILTER_MARKED_DELETED:
			*pFilter=(XDB_FILTER)XTAG_FilterMarkedDeletion;
			break;
		case E_XTAG_FILTER_AUTOTAG_IN_PROGRESS:
			*pFilter=(XDB_FILTER)XTAG_FilterAutotagPrev;
			break;
		case E_XTAG_FILTER_AUTOTAG_ENABLED:
			*pFilter = (XDB_FILTER)XTAG_FilterAutotag;
		/* -- End of change -- */
			break;
		default:
			*pFilter=XNULL;
			break;
		}
	 }
		return stat;
}
PKGFUNC XBOOL XTAG_FilterNone (XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE row)
{
	return XTRUE;	
}
/*Excludes deleted tags*/
PKGFUNC XBOOL XTAG_FilterDefault (XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle)
{
	
	XDEBUG_DEFINE_FUNC(XTAG_FilterDefault)
	XSTATUS stat = X_OK;
	XBOOL is_marked_del = XFALSE;
	if(stat == X_OK){
		stat = XTAG_GetPropBool(tag_list_handle,tag_handle,E_XTAG_PROP_IS_DELETED,&is_marked_del);
	}
	
	if((stat == X_OK)&&(is_marked_del == XTRUE)){
		return XFALSE;	
	}
	else
		return XTRUE;
}
PKGFUNC	XBOOL	XTAG_FilterAutotag(XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_FilterAutotag)
	XSTATUS stat = X_OK;
	XBOOL is_autotag_enabled = XFALSE;
	XBOOL is_marked_del = XFALSE;

	stat = XTAG_GetPropBool(tag_list_handle,tag_handle,E_XTAG_PROP_IS_DELETED,&is_marked_del);
	if((stat == X_OK)&&(is_marked_del == XTRUE)){
		return XFALSE;
	}
	stat = XTAG_GetPropBool(tag_list_handle,tag_handle,E_XTAG_PROP_AUTOTAG_ENABLED,&is_autotag_enabled);
	if((stat == X_OK)&&(is_autotag_enabled == XFALSE)){
		return XFALSE;
	}
	return XTRUE; 
}
PKGFUNC XBOOL XTAG_FilterMarkedDeletion (XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_FilterMarkedDeletion)
	XSTATUS stat = X_OK;
	XUSHORT deletion_stage = E_XTAG_DELETION_NOT_TRIGGERED;
		
	if(stat == X_OK){
		stat = XTAG_GetPropNumberShort(tag_list_handle,tag_handle,E_XTAG_PROP_DELETION_STAGE,&deletion_stage);
	}
		
	if((stat == X_OK)&&(deletion_stage == E_XTAG_DELETION_DELETE_PERMANENT)){
		return XTRUE;	
	}
	else
		return XFALSE;
}
PKGFUNC XBOOL XTAG_FilterAutotagPrev (XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_FilterAutotagPrev)
	XSTATUS stat = X_OK;
	XBOOL is_marked_del = XFALSE;
	XUSHORT autotag_prev_booking = AUTOTAG_PREV_BOOK_NONE;
	XBOOL is_autotag_enabled = XFALSE;

	if(stat == X_OK){
		stat = XTAG_GetPropBool(tag_list_handle,tag_handle,E_XTAG_PROP_IS_DELETED,&is_marked_del);
	}			
	if(stat == X_OK){
		stat = XTAG_GetPropNumberShort(tag_list_handle,tag_handle,E_XTAG_PROP_AUTOTAG_PREV_BOOKINGS,&autotag_prev_booking);
	}
	if(stat == X_OK){
		stat = XTAG_GetPropBool(tag_list_handle,tag_handle,E_XTAG_PROP_AUTOTAG_ENABLED,&is_autotag_enabled);
	}
	if((stat == X_OK)&&(is_marked_del == XFALSE)&&(autotag_prev_booking == AUTOTAG_PREV_BOOK_STARTED)&&(is_autotag_enabled == XTRUE)){
		return XTRUE;
	}
	else 
		return XFALSE;
}
PKGFUNC int XTAG_SortNone(XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle1, XTAG_TAG_HANDLE tag_handle2)
{
	return 0;
}

PKGFUNC int XTAG_SortNameAscending (XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle1, XTAG_TAG_HANDLE tag_handle2)
{	
	XDEBUG_DEFINE_FUNC(XTAG_SortNameAscending)
	XSTATUS stat1 = X_OK;
	XSTATUS stat2 = X_OK;
	XUCHAR name1[XTAG_MAX_TAG_NAME_LENGTH];
	XUCHAR name2[XTAG_MAX_TAG_NAME_LENGTH];
	XULONG	tagId1 = XTAG_TAG_HANDLE_ILLEGAL;		/*tag id's*/
    XULONG	tagId2 = XTAG_TAG_HANDLE_ILLEGAL;		/*tag id's*/
	int i=0,compare =0;
	stat1 = XTAG_GetPropNumberLong (tag_list_handle,tag_handle1, E_XTAG_PROP_AUTO_ID, (XULONG *) & tagId1);
	stat2 = XTAG_GetPropNumberLong (tag_list_handle,tag_handle2, E_XTAG_PROP_AUTO_ID, (XULONG *) & tagId2);
	 XDEBUG_ASSERT ((!stat1) && (!stat2));
	if (tagId1 == tagId2) /*same program*/
       return 0;
	stat1 = XTAG_GetPropString( tag_list_handle, tag_handle1,E_XTAG_PROP_TAGNAME,name1);
	stat2 = XTAG_GetPropString( tag_list_handle, tag_handle2,E_XTAG_PROP_TAGNAME,name2);
	if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;
	while(name1[i]!='\0')
	{
		if (islower(name1[i]))
		name1[i] = (XUCHAR)toupper(name1[i]);
		i++;
	}
	i=0;
	while(name2[i]!='\0')
	{
		if (islower(name2[i]))
		name2[i] = (XUCHAR)toupper(name2[i]);
		i++;
	}
	compare = strcmp(name1,name2);
	if(compare<0){
		return -1;
	}
	else if(compare>0){
		return 1;
	}
	else if(tagId1 < tagId2) {
        return -1;
    }
	else if(tagId1 > tagId2) {
        return 1;
    }
	return 0;
}
PKGFUNC int XTAG_SortNameDecending (XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle1, XTAG_TAG_HANDLE tag_handle2)
{
	XDEBUG_DEFINE_FUNC(XTAG_SortNameDecending)
	 return(-1*(XTAG_SortNameAscending(tag_list_handle,tag_handle1,tag_handle2)));
}
PKGFUNC int XTAG_SortCreatedTimeReverse(XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle1, XTAG_TAG_HANDLE tag_handle2)
{
	XDEBUG_DEFINE_FUNC(XTAG_SortCreatedTimeReverse)
	return(-1*(XTAG_SortCreatedTime(tag_list_handle,tag_handle1,tag_handle2)));
}

PKGFUNC int XTAG_SortCreatedTime(XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle1, XTAG_TAG_HANDLE tag_handle2)
{
	XDEBUG_DEFINE_FUNC(XTAG_SortCreatedTime)
	XSTATUS stat1, stat2 ;
	XTIME	time1 = XTIME_NULL;				/*create time*/
    XTIME	time2 = XTIME_NULL;				/*create time*/
    XULONG	tagId1 = XTAG_TAG_HANDLE_ILLEGAL;		/*tag id's*/
    XULONG	tagId2 = XTAG_TAG_HANDLE_ILLEGAL;		/*tag id's*/
	
	stat1 = XTAG_GetPropNumberLong (tag_list_handle,tag_handle1, E_XTAG_PROP_AUTO_ID, (XULONG *) & tagId1);
	stat2 = XTAG_GetPropNumberLong (tag_list_handle,tag_handle2, E_XTAG_PROP_AUTO_ID, (XULONG *) & tagId2);
	 XDEBUG_ASSERT ((!stat1) && (!stat2));
	if (tagId1 == tagId2) /*same program*/
       return 0;
	  stat1 = XTAG_GetPropNumberLong(tag_list_handle,tag_handle1, E_XTAG_PROP_CREATION_TIME, &(time1.time));
      stat2 = XTAG_GetPropNumberLong(tag_list_handle,tag_handle2, E_XTAG_PROP_CREATION_TIME, &(time2.time));

    XDEBUG_ASSERT ((!stat1) && (!stat2));

	if (TDATE_Compare (time1, time2) != 0){
		return(TDATE_Compare (time1, time2));
	}
	else if (tagId1 < tagId2) {
        return -1;
    }
	else if (tagId1 > tagId2) {
        return 1;
    }
	return 0;
}

