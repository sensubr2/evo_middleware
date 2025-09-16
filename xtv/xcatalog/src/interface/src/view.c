/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	catalog views module
							management of catlaog views (handles).

  ===========================================================================
  VSS file:    $Workfile: ctlg_view.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 30/05/07 9:04pm $    $Modtime: 30/05/07 9:04pm $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "catalog_common.h"
#include "pvr.h"  /* for decoder defintions */
#include "xutils.h"
#include "xinit_int.h"
#include "plugin_collapse.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

/* Storing filter information for each open catalog */
typedef struct _filter_info
{
	XUCHAR	searchStr[MW_MAX_EVENT_NAME+1];
	XUCHAR	eventNameStr[MW_MAX_EVENT_NAME+1];
	XBOOL   isEventNameStrSet;         /* Empty event name strings are legal, indicates whether the event name has been set*/
	XUCHAR	channelNameStr[MW_MAX_EVENT_NAME+1];
	XULONG	plannerFlagULong;
	XULONG	plannerGenreULong;
	XULONG	plannerSubGenreULong;
	XULONG	caFlagsUlong;
	XULONG	secondaryFilter; /* XFILTER_FUNC_TYPE */
	XBOOL	isCollapse;
}
FILTER_INFO;


/* Storing client handle for each open catalog. */
typedef struct _catalog_entry
{
    XCATHANDLE catalogHandle;
    XCLIENT_ID clientID;
	XUCHAR catalogName [CATALOG_MAX_NAME_SIZE];
	FILTER_INFO filter_info;
}
CATALOG_ENTRY;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

CATALOG_ENTRY OpenCatalogs[MAX_OPEN_CATALOGS];

XBOOL Catalog_indexes[MAX_OPEN_CATALOGS];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS CATALOG_VIEW_GetFilterInfoByHandle(_in_ XCATHANDLE cat_handle,_out_ FILTER_INFO** filter_info);

PRVFUNC XSTATUS CATALOG_ChangeViewIndex(XCATHANDLE cat_handle,filterFUNC filter);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_Open ( _in_out_ XCATHANDLE *pCat_handle, _in_ const XUCHAR *cat_name)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_Open)

	XSTATUS stat;

	stat = X_OK;

	XDEBUG_EAPIENTER_1(0u, "(XUCHAR*:%s)", cat_name);

	stat = PSC_GetFatalError();

	if (stat == X_OK) {
        stat = XCATALOG_OpenInternal (pCat_handle, XNULL, XNULL, cat_name);
	}

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XCATHANDLE*:0x%x)", stat, *pCat_handle);

	return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_Close (XCATHANDLE cat_handle)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_Close)

    XSTATUS stat = X_OK; /*function status*/
    XSTATUS cat_lock_stat = X_ERROR;
    XUSHORT indx = ILLEGAL_INDEX;

	XDEBUG_EAPIENTER_1(0u, "(XCATHANDLE:%d)", cat_handle);

	stat = PSC_GetFatalError();

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (XNULL);
        stat = cat_lock_stat;
    }
    if (stat == X_OK) {
        stat = CATALOG_freeClosedCatalog(cat_handle);
    }

	if (stat == X_OK){

		/* Clean filter & sort before closing catalog
		   - to avoid xdb filter & sort callbacks to closed views */
		//if (stat == X_OK) {
			//stat = CATALOG_CleanFilterSort(cat_handle, XTRUE, XTRUE);
		//}

		if (stat == X_OK)
			stat = CATALOG_CloseProgramHandles (cat_handle);

		if (stat == X_OK) {
			stat = XINFO_GetIndex (cat_handle, &indx);
		}
		if (stat == X_OK) {
			CATALOG_VIEW_SetIndex(indx,XFALSE);
			stat = XINFO_CursorRemove(cat_handle);
		}

		CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle, XFALSE);
		XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG,
		 "Closing catalog. handle: 0x%x, index=%d", cat_handle, indx);


	}


    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (
			XCATHANDLE_ILLEGAL);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetNumItems (XCATHANDLE cat_handle _in_,
                                      XULONG *num _out_)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_GetNumItems)

    XSTATUS stat = X_OK;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    *num = 0;

    if (stat == X_OK)
        stat = XINFO_Get_Num_Items(cat_handle, num);

	XDEBUG_HIGH_REPORT_3(0u,"cat_handle:%x,num:%d,stat:%d", cat_handle, *num, stat);

	return CATALOG_DEBUG_RETURN (stat);

}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FilterSortType(XCATHANDLE cat_handle,
                                        XFILTER_FUNC_TYPE filter_type,
                                        XSORT_FUNC_TYPE sort_type)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_FilterSortType)

    filterFUNC filter = XNULL;
    sortFUNC sort = XNULL;
    XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XFILTER_FUNC_TYPE:%d, XSORT_FUNC_TYPE:%d)", cat_handle, filter_type, sort_type);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}
    /*find functions from type*/
    if (stat == X_OK)
        stat = APPFUNC_GetFilterByType(filter_type, &filter);
    if (stat == X_OK)
        stat = APPFUNC_GetSortByType(sort_type, &sort);

    if (stat == X_OK)
        stat = CATALOG_FilterSort(cat_handle, filter, sort);

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetFilterData ( _in_ XCATHANDLE cat_handle,
                                      _in_ XULONG data)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SetFilterData)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR;

	XDEBUG_EAPIENTER_2(0u, "(XCATHANDLE:%d, XULONG:%d)", cat_handle, data);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK)
        stat = XINFO_Set_Id (cat_handle, data);

    if (stat == X_OK) {
        stat = CATALOG_FilterSort (cat_handle, XNULL, XNULL);
    }

    if (cat_lock_stat == X_OK) {
        cat_lock_stat = XCATALOG_Unlock(cat_handle);
    }

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetFilterData ( _in_  XCATHANDLE  cat_handle,
                                      _out_ XULONG *pData )
{

    XDEBUG_DEFINE_FUNC(XCATALOG_GetFilterData)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_EAPIENTER_1(0u, "(XCATHANDLE:%d)", cat_handle);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK)
        stat = XINFO_Get_Id (cat_handle, pData);

    /*unlock*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XULONG*:%d)", stat, *pData);

	return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_FilterSort (XCATHANDLE cat_handle,
									filterFUNC filter,
									sortFUNC sort)
{

    XDEBUG_DEFINE_FUNC(CATALOG_FilterSort)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    filterFUNC old_filter;
    sortFUNC old_sort;
	sortFUNC timesort = XNULL;
	sortFUNC reverseTimeSort = XNULL;
	XCATHANDLE Catalog_internal_handle = XCATHANDLE_ILLEGAL;
    XCATHANDLE TransJopaHandle =  XCATHANDLE_ILLEGAL;
    XCATHANDLE src_cat_handle  =  XCATHANDLE_ILLEGAL;

#ifdef XTVSER_FEATURE_PULLVOD
	XBOOL is_interanl_handle;
#endif /* XTVSER_FEATURE_PULLVOD */



	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, filterFUNC:%d, sortFUNC:%d)", cat_handle, filter, sort);
    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /* get previous filter and sort in case of null parameters */
    if (stat == X_OK) {

        stat = CATALOG_GetFilterSort(cat_handle,
			&old_filter, &old_sort);

    }
    if (!sort) {
         sort = old_sort;
     }

    if (!filter) {
        filter = old_filter;
	}
	else
	{
	/* If setting new filter, reset all filter params */
		CATALOG_VIEW_ResetFilterInfo(cat_handle);

        /*Have to adjust the index sizes if the new filter requires size changes*/
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT


         if(CATALOG_IS_PartOfCommonView(old_filter) !=
            CATALOG_IS_PartOfCommonView(filter))
         {
             CATALOG_ChangeViewIndex(cat_handle,filter);
             XINFO_Set_Filter_Sort(cat_handle,filter,sort);
         }
#endif

    }

#ifdef XTVSER_FEATURE_PULLVOD /* Currently only Sky EPG PullVOD version behave according this policy. */
	/* forbid null parameter as filter for external clients. only catalog private handle can hold unfiltered view */
	CATALOG_IsInternalHandle(cat_handle, &is_interanl_handle);
	if ((!filter) && (is_interanl_handle == XFALSE)) {
		XDEBUG_ASSERT_ZERO("No filter is defined. Use of E_XFILTER_NONE or Null filter is forbidden!");
	}
#endif /* XTVSER_FEATURE_PULLVOD */


	if(stat == X_OK)
		stat = APPFUNC_GetSortByType(E_XSORT_TIME, &timesort);
	if (stat == X_OK)
    	stat = APPFUNC_GetSortByType(E_XSORT_TIME_REVERSE, &reverseTimeSort);

	if(stat == X_OK)
		stat = CATALOG_GetInternalHandle(&Catalog_internal_handle);

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

   if(stat == X_OK)
        CATALOG_GetTransJopaAllHandle(&TransJopaHandle);

    /*filter sort*/

	if ( CATALOG_IS_PartOfCommonView(filter) == XFALSE)
    {
		src_cat_handle =Catalog_internal_handle ;
    }
    else
    {
        /*This filter can take entries from both jopa and transcode*/
        /*If it is possible to copy entries, then copy it from the trans jopa catalog
        handle*/
		src_cat_handle =TransJopaHandle;
    }

#else
    /*If it is possible to copy entries, then copy it from the default catalog
    handle*/
    src_cat_handle =Catalog_internal_handle ;

#endif


    if((stat == X_OK) && (sort == timesort) && (src_cat_handle != XNULL))
    {
   		stat = XINFO_Set_Filter_Sort(cat_handle, filter, sort);
		if(stat == X_OK)
			stat = XINFO_FilterFromView(cat_handle, src_cat_handle);
	}
	else if(stat == X_OK)
    {

		stat = XINFO_Filter_Sort (cat_handle, filter, sort);
	}

    /*unlock*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

PRVFUNC XSTATUS CATALOG_ChangeViewIndex(XCATHANDLE cat_handle,filterFUNC filter)
{
    XUSHORT old_index_id = 0;

    XUSHORT new_index = 0;

    XSTATUS stat = X_OK;

    stat = XINFO_GetIndex(cat_handle,&old_index_id);

    if (stat == X_OK) {
        stat = CATALOG_VIEW_GetMaxIndex(&new_index, filter);
    }
    if (stat == X_OK) {
        stat = XINFO_ResetIndex (cat_handle);
    }

    if (stat == X_OK) {
        stat = XINFO_SetIndex (cat_handle, new_index);
    }
    if (stat == X_OK) {
        stat = CATALOG_VIEW_SetIndex(new_index,XTRUE);
    }
    if (stat == X_OK) {
          stat = CATALOG_VIEW_SetIndex(old_index_id,XFALSE);
    }

    return stat;


}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetFilterSort (XCATHANDLE cat_handle,
									   filterFUNC *filter,
									   sortFUNC *sort)
{

    XDEBUG_DEFINE_FUNC(CATALOG_GetFilterSort)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_EAPIENTER_1(0u, "(XCATHANDLE:0x%x)", cat_handle);
    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }
    /* get  filter sort*/
    if (stat == X_OK)
        stat = XINFO_Get_Filter_Sort (cat_handle, filter, sort);
    /*unlock*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_EAPIEXIT_3(0u, "(XSTATUS:%d, filterFUNC*:%d, sortFUNC*:%d)", stat, *filter, *sort);
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetClient(XCATHANDLE catHandle _in_,
                                   XCLIENT_ID clientID _in_)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SetClient)

    XSTATUS stat = X_OK;
    XCLIENT_ID defaultClient = XCLIENT_ILLEGAL_ID;
    XLONG indx = -1;
	XBOOL isOpened = XFALSE;

	XDEBUG_EAPIENTER_2(0u, "(XCATHANDLE:0x%x, XCLIENT_ID:%d)", catHandle, clientID);

	stat = PSC_GetFatalError();

    if (stat == X_OK)
	{
        stat = XCLIENT_FindByName((XUCHAR*)(XCLIENT_DEFAULT_CLIENT_NAME), &defaultClient);
	}

    if (stat == X_OK)
	{
        stat = CATALOG_findCatalogIndex(catHandle, &indx);
    }
	if (stat == X_OK)
	{
		stat = XCLIENT_IsOpen(clientID, &isOpened);
	}
	if ((stat == X_OK)&&(!isOpened))
	{
		XDEBUG_ERROR_0(0u,"Requested client is closed!");
		stat = XCLIENT_ERR_IS_CLOSED;
	}
    if (stat == X_OK)
	{
		if (OpenCatalogs[indx].clientID != clientID)
		{
			/* If catalog is connected to client other
				than default client, and requesting to set to a client other than the default, return error */
			if ((OpenCatalogs[indx].clientID == defaultClient) || (clientID == defaultClient))
			{
				OpenCatalogs[indx].clientID = clientID;
			}
			else
			{
				stat = E_CATALOG_CLIENT_ALREADY_SET;
			}
		}
    }

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetClient(XCATHANDLE catHandle _in_,
                                   XCLIENT_ID *clientID _out_)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_GetClient)

    XLONG indx = -1;
    XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_1(0u, "(XCATHANDLE:0x%x)", catHandle);

	stat = PSC_GetFatalError();

    if (stat == X_OK) {
        stat = CATALOG_findCatalogIndex(catHandle, &indx);
    }
    if (stat == X_OK) {
        *clientID = OpenCatalogs[indx].clientID;
    }

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XCLIENT_ID*:%d)", stat, *clientID);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_DeleteAll (XCATHANDLE cat_handle)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_DeleteAll)

    XULONG size = 0;					/*num of items in catalog*/
    int i = 0, j = 0;						/*index in catalog*/
    XPROGHANDLE prog_handles[XCATALOG_MAX_SIZE]; /*program handels array*/
    XSTATUS stat = X_OK;			/*function status*/
    XSTATUS handle_stat = X_ERROR; /*program handle status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XSTATUS change_stat = X_ERROR; /*changing in a loop stat*/

	XDEBUG_EAPIENTER_1(0u, "(XCATHANDLE:0x%x)", cat_handle);

	stat = PSC_GetFatalError();

//TBD- set change loop twice. on same group_members deletion example
	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /*find number of items in catalog*/
    if (stat == X_OK)
        stat = XCATALOG_GetNumItems (cat_handle,
			(XULONG *) & size);

	/* store all program handles in array, to avoid index missorder */
	for (i = 0;(i < size) && (stat == X_OK);i++) {
            /*get program handle*/
		handle_stat = XCATALOG_GetItem (cat_handle,&prog_handles[i], i);
		if ((handle_stat != X_OK)){
                stat = handle_stat;
			size = 0; /* if error occur, cancle deletion loop */
			XDEBUG_WARNING_2(0u,"illegal handle_stat=%d,i=%d",handle_stat,i);
		}
	}
	/* set rest of program handles in the array to illegal */
	for (i = size; i<XCATALOG_MAX_SIZE; i++) {
		prog_handles[i] = XPROGHANDLE_ILLEGAL;
	}

    /*set loop of changes to ON */
            if (stat == X_OK) {
                    change_stat = CATALOG_SetChangesLoop (XTRUE);
	}
	if ((change_stat != X_OK) && (stat == X_OK)){
                    stat = change_stat;
                }

	/* delete all programs in the Catalog view */
    for (i = 0;(i < size) && (stat == X_OK);i++) {
                if (stat == X_OK) {
			stat = CATALOG_CommitDeleteItemInternal (cat_handle, prog_handles[i],
													 E_DEL_STRATEGY_CANCEL_SRB);
                    }
         /*might be that program is deleted asynchronously (wait to stop play/record/etc.)*/
         if (stat == XSTATUS_ASYNCHRONOUS) {
			 stat = X_OK;
			 j++; /* count all asynchronously delete programs for debug print */
                }
		 else if(stat == XINFO_ERR_NO_SUCH_PROG){ /* try to delete a program that no longer exists. Not an error. */
			stat = X_OK;
            }
		 /* hermes compiler don't like empty 'if' */
		 else if(stat != X_OK){
			 ;
			 XDEBUG_WARNING_2(0u,"wrong status = %d, stop on deleting the %i program", stat, i);
		 }
	}

    /*free all program handles*/
	for (i = 0;(i < size) && (handle_stat == X_OK);i++) {
        handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handles[i]);
            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;
    }

    /*Commit changes and set loop of changes to OFF */
    if (stat == X_OK)
        stat = CATALOG_ChangeLoopCommit (cat_handle);
    if (change_stat == X_OK)
        change_stat = CATALOG_SetChangesLoop (XFALSE);
    if ((change_stat != X_OK) && (stat == X_OK))
        stat = change_stat;

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_HIGH_REPORT_3(0u,"delete %d items, %j items were deleted asynchronously, stat = %d", size, j, stat);

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
#ifdef XTVSER_FEATURE_HDD_EXTENDER

PUBFUNC XSTATUS XCATALOG_SyncDeleteAllWithoutNotification (XCATHANDLE cat_handle)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_SyncDeleteAll)

    XSTATUS stat = X_OK;
    XULONG size = 0;
    int i = 0;
    XSTATUS handle_stat = X_ERROR; /*program handle status*/
    XPROGHANDLE prog_handles[XCATALOG_MAX_SIZE]; /*program handels array*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XSTATUS change_stat = X_ERROR; /*changing in a loop stat*/
    XDEBUG_EAPIENTER_1(0u, "(XCATHANDLE:0x%x)", cat_handle);

    if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }
    if(stat == X_OK)
    stat = XCLIENT_ActivateMsgGroup(F_XCLIENT_MSG_GROUP_CATALOG_DELETE|F_XCLIENT_MSG_GROUP_CATALOG_UPDATE,XFALSE);

    /*find number of items in catalog*/
    if (stat == X_OK)
        stat = XCATALOG_GetNumItems (cat_handle,
			(XULONG *) & size);

    for (i = 0;(i < size) && (stat == X_OK);i++) {
            /*get program handle*/
		handle_stat = XCATALOG_GetItem (cat_handle,&prog_handles[i], i);
		if ((handle_stat != X_OK)){
                stat = handle_stat;
			size = 0; /* if error occur, cancle deletion loop */
			XDEBUG_WARNING_2(0u,"illegal handle_stat=%d,i=%d",handle_stat,i);
		}
	}
    for (i = size; i<XCATALOG_MAX_SIZE; i++) {
		prog_handles[i] = XPROGHANDLE_ILLEGAL;
	}


    /* delete all programs in the Catalog view */
         for (i = 0;(i < size);i++) {
             if (stat == X_OK) {
                stat = CATALOG_actualRemove(cat_handle, prog_handles[i]);
                XDEBUG_LOW_REPORT_2(0u,"removed the Program Handle = %d stat = %d",prog_handles[i],stat);
                 }

            else{
                     XDEBUG_WARNING_2(0u,"wrong status = %d, stop on deleting the %i program", stat, i);
             }
        }


    if(stat == X_OK)
    stat = XCLIENT_ActivateMsgGroup(F_XCLIENT_MSG_GROUP_CATALOG_DELETE|F_XCLIENT_MSG_GROUP_CATALOG_UPDATE,XTRUE);
    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;
    XDEBUG_HIGH_REPORT_2(0u,"delete %d items, stat = %d", size, stat);

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}
#endif
/*===========================================================================*/
/* Why not do it in EPG? why filter sort catalog */
PUBFUNC XSTATUS XCATALOG_GetLastCopyIndex(XCATHANDLE cat_handle,
												 XUCHAR * LastIndex)/* NEW_COPY_INDEX */
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetLastCopyIndex)

    XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_1(0u, "(XCATHANDLE:0x%x)", cat_handle);

	stat = PSC_GetFatalError();

	if(stat == X_OK){
		stat = APPFUNC_GetLastCopyIndex(cat_handle,LastIndex);
    }

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XUCHAR*:%c)", stat, *LastIndex);

    return CATALOG_DEBUG_RETURN (stat);
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_VIEW_AddFilterParamString( _in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_in_ const XUCHAR*  filter_param_str,
													_in_ XBOOL is_last)
{

	XDEBUG_DEFINE_FUNC(XCATALOG_VIEW_AddFilterParamString)
	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
#ifdef XCATALOG_FILTER_PARAM_EVENT_NAME
	XUCHAR clean_filter_param_str[MW_MAX_EVENT_NAME+1]; /* event name without DVB characters */
#endif
	FILTER_INFO* pFilter_info;

	XDEBUG_EAPIENTER_4(0u, "(XCATHANDLE:0x%x, XCATALOG_FILTER_PARAM:%d, XUCHAR*:%s, XBOOL:%d)",
		cat_handle, filter_param, filter_param_str, is_last);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (stat == X_OK) {
		stat = CATALOG_VIEW_GetFilterInfoByHandle(cat_handle,&pFilter_info);
	}

	if(stat == X_OK){
		switch(filter_param)
		{

#ifdef XCATALOG_FILTER_PARAM_EVENT_NAME_SEARCH_STRING
			case XCATALOG_FILTER_PARAM_EVENT_NAME_SEARCH_STRING:
				strncpy((char *)pFilter_info->searchStr, (const char *)filter_param_str,MW_MAX_EVENT_NAME+1);
				break;
#endif /* XCATALOG_FILTER_PARAM_EVENT_NAME_SEARCH_STRING */

#ifdef XCATALOG_FILTER_PARAM_EVENT_NAME
			case XCATALOG_FILTER_PARAM_EVENT_NAME:
                clean_filter_param_str[0] = '\0';
				APPFUNC_RemoveDvbCharacters(filter_param_str, clean_filter_param_str);
				strncpy((char *)pFilter_info->eventNameStr, (const char *)clean_filter_param_str,MW_MAX_EVENT_NAME+1);
				pFilter_info->isEventNameStrSet = XTRUE;
				break;
#endif /* XCATALOG_FILTER_PARAM_EVENT_NAME */

#ifdef XCATALOG_FILTER_PARAM_CHANNEL_NAME
			case XCATALOG_FILTER_PARAM_CHANNEL_NAME:
				strncpy((char *)pFilter_info->channelNameStr, (const char *)filter_param_str,MW_MAX_EVENT_NAME+1);
				break;
#endif /* XCATALOG_FILTER_PARAM_CHANNEL_NAME */
			default:
				XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
				"Unrecognized FILTER_PARAM_TYPE, number = %d",filter_param);

				XDEBUG_ASSERT_ZERO("Unrecognized FILTER_PARAM_TYPE");
				stat = XCATALOG_ERR_INVALID_PARAMS;
				break;
		}/* switch*/
	}

	/* commit collapse & refresh only when setting the last parameter*/
    if ((stat == X_OK) && (is_last == XTRUE)) {
		if (pFilter_info->isCollapse == XTRUE){
			/* call to update Collapse information for this view */
				stat = CTLG_PLUGIN_CLPS_UpdateCollapseByView(cat_handle);
		}
		if (stat == X_OK) {
        stat = CATALOG_FilterSort (cat_handle, XNULL, XNULL);
        }
    }

    if (cat_lock_stat == X_OK) {
        cat_lock_stat = XCATALOG_Unlock(cat_handle);
    }

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

	return CATALOG_DEBUG_RETURN (stat);

}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_VIEW_AddFilterParamUlong(	_in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_in_ XULONG  filter_param_ulong,
													_in_ XBOOL is_last)
{

	XDEBUG_DEFINE_FUNC(XCATALOG_VIEW_AddFilterParamUlong)
	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	FILTER_INFO* pFilter_info;

	XDEBUG_EAPIENTER_4(0u, "(XCATHANDLE:0x%x, XCATALOG_FILTER_PARAM:%d, XULONG:%d, XBOOL:%d)",
		cat_handle, filter_param, filter_param_ulong, is_last);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (stat == X_OK) {
		stat = CATALOG_VIEW_GetFilterInfoByHandle(cat_handle,&pFilter_info);
	}

	if(stat == X_OK){
		switch(filter_param)
		{
			case XCATALOG_FILTER_PARAM_SECONDARY_FILTER_FUNC:
				pFilter_info->secondaryFilter = filter_param_ulong;
				break;

#ifdef XCATALOG_FILTER_PARAM_PLANNER_FLAGS
			case XCATALOG_FILTER_PARAM_PLANNER_FLAGS:
				pFilter_info->plannerFlagULong = filter_param_ulong;
				break;
#endif /* XCATALOG_FILTER_PARAM_PLANNER_FLAGS */

#ifdef XCATALOG_FILTER_PARAM_GENRE
			case XCATALOG_FILTER_PARAM_GENRE:
				pFilter_info->plannerGenreULong = filter_param_ulong;
				break;
#endif /* XCATALOG_FILTER_PARAM_GENRE */

#ifdef XCATALOG_FILTER_PARAM_SUB_GENRE
			case XCATALOG_FILTER_PARAM_SUB_GENRE:
				pFilter_info->plannerSubGenreULong = filter_param_ulong;
				break;
#endif /* XCATALOG_FILTER_PARAM_SUB_GENRE */

#ifdef XCATALOG_FILTER_PARAM_CA_FLAGS
			case XCATALOG_FILTER_PARAM_CA_FLAGS:
				pFilter_info->caFlagsUlong = filter_param_ulong;
				break;
#endif /* XCATALOG_FILTER_PARAM_CA_FLAGS */

			default:
				XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
				"Unrecognized FILTER_PARAM_TYPE, number = %d",filter_param);

				XDEBUG_ASSERT_ZERO("Unrecognized FILTER_PARAM_TYPE");
				stat = XCATALOG_ERR_INVALID_PARAMS;
				break;
		}/* switch*/
	}

	/* commit collapse & refresh only when setting the last parameter*/
 if ((stat == X_OK) && (is_last == XTRUE)) {
	if (pFilter_info->isCollapse == XTRUE) {
		/* call to update Collapse information for this view */
			stat = CTLG_PLUGIN_CLPS_UpdateCollapseByView(cat_handle);
	}
	if (stat == X_OK) {
       stat = CATALOG_FilterSort (cat_handle, XNULL, XNULL);
    }
}

    if (cat_lock_stat == X_OK) {
        cat_lock_stat = XCATALOG_Unlock(cat_handle);
    }

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

	return CATALOG_DEBUG_RETURN (stat);

}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_VIEW_AddFilterParamBool(	_in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_in_ XBOOL filter_param_bool,
													_in_ XBOOL is_last)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_VIEW_AddFilterParamBool)
	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	FILTER_INFO* pFilter_info;


	XDEBUG_EAPIENTER_4(0u, "(XCATHANDLE:0x%x, XCATALOG_FILTER_PARAM:%d, XBOOL:%d, XBOOL:%d)",
		cat_handle, filter_param, filter_param_bool, is_last);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (stat == X_OK) {
		stat = CATALOG_VIEW_GetFilterInfoByHandle(cat_handle,&pFilter_info);
	}

	if(stat == X_OK){
		switch(filter_param)
		{
#ifdef XCATALOG_FILTER_PARAM_IS_COLLAPSE_ACTIVE
			/* Set here whether collapse is active or not; commit collapse only if is_last == TRUE*/
			case XCATALOG_FILTER_PARAM_IS_COLLAPSE_ACTIVE:
				pFilter_info->isCollapse = filter_param_bool;
				break;
#endif /* XCATALOG_FILTER_PARAM_IS_COLLAPSE_ACTIVE */

			default:
				XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
				"Unrecognized FILTER_PARAM_TYPE, number = %d",filter_param);

				XDEBUG_ASSERT_ZERO("Unrecognized FILTER_PARAM_TYPE");
				stat = XCATALOG_ERR_INVALID_PARAMS;
				break;
		}/* switch*/
	}

	/* commit collapse & refresh only when setting the last parameter*/
    if ((stat == X_OK) && (is_last == XTRUE)) {
		if(pFilter_info->isCollapse == XTRUE) {
			/* call to update Collapse information for this view */
			stat = CTLG_PLUGIN_CLPS_UpdateCollapseByView(cat_handle);
		}
		if (stat == X_OK){
            stat = CATALOG_FilterSort (cat_handle, XNULL, XNULL);
        }
    }

    if (cat_lock_stat == X_OK) {
        cat_lock_stat = XCATALOG_Unlock(cat_handle);
    }

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_VIEW_RemoveFilterParam(_in_ XCATHANDLE cat_handle,
												_in_ XCATALOG_FILTER_PARAM filter_param,
												_in_ XBOOL is_last)
{

	XDEBUG_DEFINE_FUNC(XCATALOG_VIEW_RemoveFilterParam)
	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	FILTER_INFO* pFilter_info;

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XCATALOG_FILTER_PARAM:%d, XBOOL:%d)",
		cat_handle, filter_param, is_last);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (stat == X_OK) {
		stat = CATALOG_VIEW_GetFilterInfoByHandle(cat_handle,&pFilter_info);
	}

	if(stat == X_OK){
		switch(filter_param)
		{
			case XCATALOG_FILTER_PARAM_SECONDARY_FILTER_FUNC:
				pFilter_info->secondaryFilter = 0;
				break;

#ifdef XCATALOG_FILTER_PARAM_EVENT_NAME_SEARCH_STRING
			case XCATALOG_FILTER_PARAM_EVENT_NAME_SEARCH_STRING:
				pFilter_info->searchStr[0] = '\0';
				break;
#endif /* XCATALOG_FILTER_PARAM_EVENT_NAME_SEARCH_STRING */

#ifdef XCATALOG_FILTER_PARAM_EVENT_NAME
			case XCATALOG_FILTER_PARAM_EVENT_NAME:
				pFilter_info->eventNameStr[0] = '\0';
				pFilter_info->isEventNameStrSet = XFALSE;
				break;
#endif /* XCATALOG_FILTER_PARAM_EVENT_NAME */

#ifdef XCATALOG_FILTER_PARAM_CHANNEL_NAME
			case XCATALOG_FILTER_PARAM_CHANNEL_NAME:
				pFilter_info->channelNameStr[0] = '\0';
				break;
#endif /* XCATALOG_FILTER_PARAM_CHANNEL_NAME */

#ifdef XCATALOG_FILTER_PARAM_PLANNER_FLAGS
			case XCATALOG_FILTER_PARAM_PLANNER_FLAGS:
				pFilter_info->plannerFlagULong = 0;
				break;
#endif /* XCATALOG_FILTER_PARAM_PLANNER_FLAGS */

#ifdef XCATALOG_FILTER_PARAM_GENRE
			case XCATALOG_FILTER_PARAM_GENRE:
				pFilter_info->plannerGenreULong = 0;
				break;
#endif /* XCATALOG_FILTER_PARAM_GENRE */

#ifdef XCATALOG_FILTER_PARAM_SUB_GENRE
			case XCATALOG_FILTER_PARAM_SUB_GENRE:
				pFilter_info->plannerSubGenreULong = 0;
				break;
#endif /* XCATALOG_FILTER_PARAM_SUB_GENRE */

#ifdef XCATALOG_FILTER_PARAM_CA_FLAGS
			case XCATALOG_FILTER_PARAM_CA_FLAGS:
				pFilter_info->caFlagsUlong = 0;
				break;
#endif /* XCATALOG_FILTER_PARAM_CA_FLAGS */

#ifdef XCATALOG_FILTER_PARAM_IS_COLLAPSE_ACTIVE
			case XCATALOG_FILTER_PARAM_IS_COLLAPSE_ACTIVE:
				pFilter_info->isCollapse = XFALSE;
				break;
#endif /* XCATALOG_FILTER_PARAM_IS_COLLAPSE_ACTIVE */
			default:
				XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
				"Unrecognized FILTER_PARAM_TYPE, number = %d",filter_param);

				XDEBUG_ASSERT_ZERO("Unrecognized FILTER_PARAM_TYPE");
				stat = XCATALOG_ERR_INVALID_PARAMS;
				break;
		}/* switch*/
	}

	/* commit collapse & refresh only when setting the last parameter*/
    if ((stat == X_OK) && (is_last == XTRUE)) {
		if (pFilter_info->isCollapse == XTRUE) {
			/* call to update Collapse information for this view */
				stat = CTLG_PLUGIN_CLPS_UpdateCollapseByView(cat_handle);
		}
		if (stat == X_OK) {
            stat = CATALOG_FilterSort (cat_handle, XNULL, XNULL);
        }
    }

    if (cat_lock_stat == X_OK) {
        cat_lock_stat = XCATALOG_Unlock(cat_handle);
    }

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

	return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_VIEW_GetFilterParamString( _in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_out_ XUCHAR*  filter_param_str)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_VIEW_GetFilterParamString)
	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	FILTER_INFO* pFilter_info;

	XDEBUG_EAPIENTER_2(0u, "(XCATHANDLE:0x%x, XCATALOG_FILTER_PARAM:%d)",
		cat_handle, filter_param);

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (stat == X_OK) {
		stat = CATALOG_VIEW_GetFilterInfoByHandle(cat_handle,&pFilter_info);
	}

	if(stat == X_OK){
		switch(filter_param)
		{
#ifdef XCATALOG_FILTER_PARAM_EVENT_NAME_SEARCH_STRING
			case XCATALOG_FILTER_PARAM_EVENT_NAME_SEARCH_STRING:
				strcpy((char *)filter_param_str, (char *)pFilter_info->searchStr);
				break;
#endif /* XCATALOG_FILTER_PARAM_EVENT_NAME_SEARCH_STRING */

#ifdef XCATALOG_FILTER_PARAM_EVENT_NAME
			case XCATALOG_FILTER_PARAM_EVENT_NAME:
				strcpy((char *)filter_param_str, (char *)pFilter_info->eventNameStr);
				break;
#endif /* XCATALOG_FILTER_PARAM_EVENT_NAME */


#ifdef XCATALOG_FILTER_PARAM_CHANNEL_NAME
			case XCATALOG_FILTER_PARAM_CHANNEL_NAME:
				strcpy((char *)filter_param_str, (char *)pFilter_info->channelNameStr);
				break;
#endif
			default:
				XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
				"Unrecognized FILTER_PARAM_TYPE, number = %d",filter_param);

				XDEBUG_ASSERT_ZERO("Unrecognized FILTER_PARAM_TYPE");
				stat = XCATALOG_ERR_INVALID_PARAMS;
				break;
		}/* switch*/
	}

    if (cat_lock_stat == X_OK) {
        cat_lock_stat = XCATALOG_Unlock(cat_handle);
    }

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XUCHAR*:%s)", stat, filter_param_str);

	return CATALOG_DEBUG_RETURN (stat);

}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_VIEW_GetFilterParamUlong(	_in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_out_ XULONG*  pFilter_param_ulong)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_VIEW_GetFilterParamUlong)
	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	FILTER_INFO* pFilter_info;

	XDEBUG_EAPIENTER_2(0u, "(XCATHANDLE:0x%x, XCATALOG_FILTER_PARAM:%d)",
		cat_handle, filter_param);

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (stat == X_OK) {
		stat = CATALOG_VIEW_GetFilterInfoByHandle(cat_handle,&pFilter_info);
	}

	if(stat == X_OK){
		switch(filter_param)
		{

			case XCATALOG_FILTER_PARAM_SECONDARY_FILTER_FUNC:
				*pFilter_param_ulong = pFilter_info->secondaryFilter;
				break;

#ifdef XCATALOG_FILTER_PARAM_PLANNER_FLAGS
			case XCATALOG_FILTER_PARAM_PLANNER_FLAGS:
				*pFilter_param_ulong = pFilter_info->plannerFlagULong;
				break;
#endif /* XCATALOG_FILTER_PARAM_PLANNER_FLAGS */

#ifdef XCATALOG_FILTER_PARAM_GENRE
			case XCATALOG_FILTER_PARAM_GENRE:
				*pFilter_param_ulong = pFilter_info->plannerGenreULong;
				break;
#endif /* XCATALOG_FILTER_PARAM_GENRE */

#ifdef XCATALOG_FILTER_PARAM_SUB_GENRE
			case XCATALOG_FILTER_PARAM_SUB_GENRE:
				*pFilter_param_ulong = pFilter_info->plannerSubGenreULong;
				break;
#endif /* XCATALOG_FILTER_PARAM_SUB_GENRE */

#ifdef XCATALOG_FILTER_PARAM_CA_FLAGS
			case XCATALOG_FILTER_PARAM_CA_FLAGS:
				*pFilter_param_ulong = pFilter_info->caFlagsUlong;
				break;
#endif /* XCATALOG_FILTER_PARAM_CA_FLAGS */
			default:
				XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
				"Unrecognized FILTER_PARAM_TYPE, number = %d",filter_param);

				XDEBUG_ASSERT_ZERO("Unrecognized FILTER_PARAM_TYPE");
				stat = XCATALOG_ERR_INVALID_PARAMS;
				break;
		}/* switch*/
	}

    if (cat_lock_stat == X_OK) {
        cat_lock_stat = XCATALOG_Unlock(cat_handle);
    }

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XULONG*:%d)", stat, *pFilter_param_ulong);

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_VIEW_GetFilterParamBool(	_in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_out_ XBOOL* pFilter_param_bool)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_VIEW_GetFilterParamBool)
	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	FILTER_INFO* pFilter_info;

	XDEBUG_EAPIENTER_2(0u, "(XCATHANDLE:0x%x, XCATALOG_FILTER_PARAM:%d)",
		cat_handle, filter_param);

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (stat == X_OK) {
		stat = CATALOG_VIEW_GetFilterInfoByHandle(cat_handle,&pFilter_info);
	}

	if(stat == X_OK){
		switch(filter_param)
		{
#ifdef XCATALOG_FILTER_PARAM_IS_COLLAPSE_ACTIVE
			case XCATALOG_FILTER_PARAM_IS_COLLAPSE_ACTIVE:
				*pFilter_param_bool = pFilter_info->isCollapse;
				break;
#endif /* XCATALOG_FILTER_PARAM_IS_COLLAPSE_ACTIVE */

			default:
				XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
				"Unrecognized FILTER_PARAM_TYPE, number = %d",filter_param);

				XDEBUG_ASSERT_ZERO("Unrecognized FILTER_PARAM_TYPE");
				stat = XCATALOG_ERR_INVALID_PARAMS;
				break;
		}/* switch*/
	}

    if (cat_lock_stat == X_OK) {
        cat_lock_stat = XCATALOG_Unlock(cat_handle);
    }

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XBOOL*:%d)", stat, *pFilter_param_bool);

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_CloseClientCatalogs(XCLIENT_ID clientID _in_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_CloseClientCatalogs)

    XLONG i;
    XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_1(0u, "(XCLIENT_ID:%d)", clientID);

    if (stat == X_OK) {
        for ( i = 0; i < MAX_OPEN_CATALOGS;i++) {

            if ((OpenCatalogs[i].catalogHandle != XCATHANDLE_ILLEGAL) &&
                    (OpenCatalogs[i].clientID == clientID)) {
            	stat = XCATALOG_Close(OpenCatalogs[i].catalogHandle);
            }
        }
    }

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_CleanFilterSort (XCATHANDLE cat_handle,
										 XBOOL b_filter,
										 XBOOL b_sort)
{

    XDEBUG_DEFINE_FUNC(CATALOG_CleanFilterSort)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XBOOL:%d, XBOOL:%d)", cat_handle, b_filter, b_sort);

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	/*This is not setting b_filter to NULL anymore*/
	/*SABITHA changing this*/
	b_filter= XFALSE;//overriding this to false for transcoding.
	/*Dont want this function to change the filters*/

    if (stat == X_OK)
        stat = XINFO_Clean_Filter (cat_handle, b_filter, b_sort);

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_CloseProgramHandles (XCATHANDLE cat_handle)
{

    XDEBUG_DEFINE_FUNC(CATALOG_CloseProgramHandles)

    XSTATUS stat = X_OK; /*function status*/

    if (stat == X_OK)
        stat = XINFO_Close_Program_Handles (cat_handle);

    return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_VIEW_Init(void)
{
   int i;
	/* initialize catalog list */
    for (i = 0;i < MAX_OPEN_CATALOGS;i++) {
        OpenCatalogs[i].catalogHandle = XCATHANDLE_ILLEGAL;
		Catalog_indexes[i] = XFALSE;
    }

	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_VIEW_GetMaxIndex(XUSHORT* indx,filterFUNC filter)
{
	int i= 0;
	XSTATUS stat = X_OK;

	/*Depending on the type of the filter function, we need to choose between
	  index of size 1000 or 2000*/
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

	if( CATALOG_IS_PartOfCommonView(filter) == XTRUE)
	{
		for (i=COMMON_VIEW_INDEX_START; i<MAX_OPEN_CATALOGS; i++)
		{
			if (Catalog_indexes[i] == XFALSE)
			{
				*indx = i;
				break;
			}
		}

		if (i >= MAX_OPEN_CATALOGS)
		{
			stat = X_ERROR;
		}

	}
	else
	{
		for (i = 0; i < COMMON_VIEW_INDEX_START; i++)
		{
			if (Catalog_indexes[i] == XFALSE) {
				*indx = i;
				break;
			}
		}

		if (i >= COMMON_VIEW_INDEX_START)
		{
			stat = X_ERROR;
		}
	}
#else

	for (i = 0; i < MAX_OPEN_CATALOGS; i++) {
		if (Catalog_indexes[i] == XFALSE) {
			*indx = i;
			break;
		}
	}

	if (i >= MAX_OPEN_CATALOGS) {
		stat = X_ERROR;
	}

#endif


	return stat;
}

PUBFUNC XBOOL CATALOG_IS_PartOfCommonView(filterFUNC filter)
{
    XSTATUS stat = X_OK;

	#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    XFILTER_FUNC_TYPE filter_type = E_XFILTER_LAST;

	stat= APPFUNC_GetTypeByFilter(filter,&filter_type);

    if (stat ==  E_APPFUNC_INVALID_PARAMS )
    {
        /*This can happen for a filter function not defined in catalog*/
        stat = X_OK;

        filter_type = E_XFILTER_LAST;

    }

    switch(filter_type)
    {
            case E_XFILTER_NONE:
                 return XTRUE;
           // case E_XFILTER_FULL_CATALOG_AND_TRANSCODE:
            case E_XFILTER_TRANSCODE:
            case E_XFILTER_FILENAME_EXIST_FULL_DB:
            case E_XFILTER_TRANSJOPADB_NOT_HIDDEN_TEMP:
			case E_XFILTER_TRANSCODE_NOT_DELETED:
                    return XTRUE;

            default:
                    return XFALSE;
        }

	#else

		return XFALSE;


	#endif
}


/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_VIEW_SetIndex(XUSHORT indx,XBOOL val)
{

	Catalog_indexes[indx] = val;

	return XSTATUS_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_storeNewCatalog(XCATHANDLE cat_handle _in_,
										_in_ const XUCHAR *cat_name)
{

    XDEBUG_DEFINE_FUNC(CATALOG_storeNewCatalog)

    XLONG indx = -1;
    XSTATUS stat = X_OK;
    XCLIENT_ID defaultClient = XCLIENT_ILLEGAL_ID;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

    /* SARA_: we should use a semaphore here. */
    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK)
	{
		stat = XCLIENT_FindByName((XUCHAR*)(XCLIENT_DEFAULT_CLIENT_NAME), &defaultClient);

    }

    if (stat == X_OK) {
        for (indx = 0; indx < MAX_OPEN_CATALOGS;indx++) {
            if (OpenCatalogs[indx].catalogHandle == XCATHANDLE_ILLEGAL) {
                OpenCatalogs[indx].clientID = defaultClient;
                OpenCatalogs[indx].catalogHandle = cat_handle;
				strncpy((char *)OpenCatalogs[indx].catalogName, (char *)cat_name, CATALOG_MAX_NAME_SIZE);
				OpenCatalogs[indx].catalogName[CATALOG_MAX_NAME_SIZE - 1] = 0;
    XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG,
     "Registering new catalog. handle: 0x%x, index=%d, name:%s", cat_handle, indx, cat_name );
                break;
            }
        }
    }
	CATALOG_VIEW_ResetFilterInfo(cat_handle);
	/* this assert intends to alert when approaching MAX_OPEN_CATALOGS number
	Changing this assert check from MAX_OPEN_CATALOGS-5 to MAX_OPEN_CATALOGS-1 .MSCQ1733827*/
	XDEBUG_ASSERT(indx < (MAX_OPEN_CATALOGS-1));

    if (indx >= MAX_OPEN_CATALOGS) {
        XDEBUG_ERROR_0(0u,"reached enf\n");
    }
    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    if ((indx >= MAX_OPEN_CATALOGS) && (stat == X_OK)) {
        stat = X_ERROR;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_freeClosedCatalog(XCATHANDLE cat_handle _in_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_freeClosedCatalog)

    XSTATUS stat = X_OK;
    XLONG indx = -1;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = CATALOG_findCatalogIndex(cat_handle, &indx);
    }

    if (stat == X_OK) {
        OpenCatalogs[indx].catalogHandle = XCATHANDLE_ILLEGAL;
    }

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_findCatalogIndex(XCATHANDLE catHandle _in_,
										 XLONG *indx _out_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_findCatalogIndex)

    XLONG i = -1;
    XSTATUS stat = X_OK;

    if (stat == X_OK) {
        for ( i = 0; i < MAX_OPEN_CATALOGS;i++) {
            if (OpenCatalogs[i].catalogHandle == catHandle) {
                break;
            }
        }
    }

    if ((i >= MAX_OPEN_CATALOGS) && (stat == X_OK)) {
        stat = E_CATALOG_NO_SUCH_HANDLE;
    }

    if (stat == X_OK) {
        *indx = i;
    }

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetCatalogName(XCATHANDLE cat_handle,XUCHAR* cat_name)
{
	XSTATUS stat = X_OK;
	int indx = 0;

	if((stat == X_OK) && (cat_name == XNULL)){
		stat = XCATALOG_ERR_NULL_POINTER;
	}

	if (stat == X_OK) {
		for ( indx = 0; indx < MAX_OPEN_CATALOGS;indx++) {
			if (OpenCatalogs[indx].catalogHandle == cat_handle) {
				strcpy((char *)cat_name ,(char *)OpenCatalogs[indx].catalogName);
				break;
			}
		}
	}

	if((stat == X_OK) && (indx == MAX_OPEN_CATALOGS)){ /* the cat_handle wasn't find */
		stat = XCATALOG_ERR_INVALID_PARAMS;
	}

	return stat;
}
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS CATALOG_VIEW_ResetFilterInfo(_in_ XCATHANDLE cat_handle)
/*!<
  \Description: Set all filter parameter to default value, i.e. no filter by param is active.
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;

	/* remove all filter params. Set last parameter to XFALSE because
	we don't want to invoke refresh from this function*/

	XCATALOG_VIEW_RemoveFilterParam(cat_handle, XCATALOG_FILTER_PARAM_SECONDARY_FILTER_FUNC,XFALSE);

#ifdef XCATALOG_FILTER_PARAM_EVENT_NAME_SEARCH_STRING
	XCATALOG_VIEW_RemoveFilterParam(cat_handle, XCATALOG_FILTER_PARAM_EVENT_NAME_SEARCH_STRING,XFALSE);
#endif /* XCATALOG_FILTER_PARAM_EVENT_NAME_SEARCH_STRING */

#ifdef XCATALOG_FILTER_PARAM_EVENT_NAME
	XCATALOG_VIEW_RemoveFilterParam(cat_handle, XCATALOG_FILTER_PARAM_EVENT_NAME,XFALSE);
#endif /* XCATALOG_FILTER_PARAM_EVENT_NAME */

#ifdef XCATALOG_FILTER_PARAM_CHANNEL_NAME
	XCATALOG_VIEW_RemoveFilterParam(cat_handle, XCATALOG_FILTER_PARAM_CHANNEL_NAME,XFALSE);
#endif /* XCATALOG_FILTER_PARAM_CHANNEL_NAME */

#ifdef XCATALOG_FILTER_PARAM_PLANNER_FLAGS
	XCATALOG_VIEW_RemoveFilterParam(cat_handle, XCATALOG_FILTER_PARAM_PLANNER_FLAGS,XFALSE);
#endif /* XCATALOG_FILTER_PARAM_PLANNER_FLAGS */

#ifdef XCATALOG_FILTER_PARAM_GENRE
	XCATALOG_VIEW_RemoveFilterParam(cat_handle, XCATALOG_FILTER_PARAM_GENRE,XFALSE);
#endif /* XCATALOG_FILTER_PARAM_GENRE */

#ifdef XCATALOG_FILTER_PARAM_SUB_GENRE
	XCATALOG_VIEW_RemoveFilterParam(cat_handle, XCATALOG_FILTER_PARAM_SUB_GENRE,XFALSE);
#endif /* XCATALOG_FILTER_PARAM_SUB_GENRE */

#ifdef XCATALOG_FILTER_PARAM_CA_FLAGS
	XCATALOG_VIEW_RemoveFilterParam(cat_handle, XCATALOG_FILTER_PARAM_CA_FLAGS,XFALSE);
#endif /* XCATALOG_FILTER_PARAM_CA_FLAGS */

#ifdef XCATALOG_FILTER_PARAM_IS_COLLAPSE_ACTIVE
	XCATALOG_VIEW_RemoveFilterParam(cat_handle, XCATALOG_FILTER_PARAM_IS_COLLAPSE_ACTIVE,XFALSE);
#endif /* XCATALOG_FILTER_PARAM_IS_COLLAPSE_ACTIVE */

	return stat;
}

PUBFUNC XBOOL CATALOG_IsEventNameSet(_in_ XCATHANDLE cat_handle)
{
	XSTATUS stat = X_OK;
    FILTER_INFO* pFilter_info;
    XBOOL isEventNameSet = XFALSE;

    if (cat_handle == XCATHANDLE_ILLEGAL)
    {
		stat = XCATALOG_ERR_NULL_POINTER;
	}

    if (stat == X_OK)
    {
	    stat = CATALOG_VIEW_GetFilterInfoByHandle(cat_handle,&pFilter_info);
    }

    if (stat == X_OK)
    {
        isEventNameSet = pFilter_info->isEventNameStrSet;
    }

	return isEventNameSet;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_OpenInternalCatalog(XCATHANDLE *cat_handle _out_,
										filterFUNC filter _in_,
										sortFUNC sort _in_,
										_in_ XUCHAR *cat_name)
{

	XDEBUG_DEFINE_FUNC(CATALOG_OpenInternalCatalog)

	XSTATUS stat = X_OK;
	XCLIENT_ID clientID;

    filterFUNC modifiedFilter = XNULL;

	/* search on Catalog internal view to find group memebers.
		This action can also be done by opening a view with E_XFILTER_GROUP_MEMBERS filter and XCATALOG_DeleteAll.
		Due to the overhead of opening a new view, it's implemented this way. */
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
     if (filter == XNULL)
     {

        /*Replace the filter with the filter for all jopa entries only);*/

        stat = APPFUNC_GetFilterByType(E_XFILTER_NONE,&modifiedFilter);
        if (stat == X_OK)
        {
           stat = XCATALOG_OpenInternal(cat_handle, modifiedFilter, sort, cat_name);

        }

    }
    else

#endif
    {
		stat = XCATALOG_OpenInternal(cat_handle, filter, sort, cat_name);
    }


	if (stat == X_OK) {
		stat = XINIT_GetClient(&clientID);
	}
	if (stat == X_OK) {

		stat = XCATALOG_SetClient(*cat_handle, clientID);

	}
	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FinishProcessAll(_in_ XCATHANDLE cat_handle,
                                          _in_ XBOOL do_commit)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_FinishProcessAll)

	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XULONG numItemsInCatalog = 0;
    XULONG newSize = 0;
	XULONG i = 0;
    XCLIENT_ID callingClientID = XCLIENT_ILLEGAL_ID; /*  client ID of the client that called this func */
    XCLIENT_ID tempClientID = XCLIENT_ILLEGAL_ID; /*  client ID of the client thet booked the program */

    XSTATUS stat = X_OK;			   /*  function status */
    XSTATUS cat_lock_stat = X_ERROR;   /*  catalog lock status */
    XSTATUS progHandleStat = X_ERROR;  /*  prog handle status */

    XDEBUG_EAPIENTER_2(0u, "(XCATHANDLE:0x%x, XBOOL:%d)", cat_handle, do_commit);

    /* check for errors */
	stat = PSC_GetFatalError();
	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    /* lock the catalog */
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /* get the calling client ID */
    if (stat == X_OK) {
        stat = XCATALOG_GetClient(cat_handle, &callingClientID);
    }

	if (stat == X_OK) {
        stat = XCATALOG_GetNumItems(cat_handle, &numItemsInCatalog);
	}

	for (i=0 ; i<numItemsInCatalog && stat==X_OK ; i++) {

        progHandleStat = XCATALOG_GetItem(cat_handle, &prog_handle, i);
        if (progHandleStat != X_OK) {
            stat = progHandleStat;
            break;
        }

        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP_CLIENT_ID, &tempClientID);
        if (stat==X_OK && tempClientID != callingClientID) {
            stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
            continue;
        }

        if(stat == X_OK) {
            stat = XCATALOG_FinishProcess(cat_handle, prog_handle, do_commit);
        }
        if(stat == X_OK) {
            /* check if the program was deleted, if so decrease the counter */
            stat = XCATALOG_GetNumItems (cat_handle, (XULONG *) &newSize);
        }
        if ((stat == X_OK) && (newSize < numItemsInCatalog)) {
            numItemsInCatalog = newSize;
            i--;
        }

        /* free program handle */
        progHandleStat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
        if ((progHandleStat != X_OK) && (stat == X_OK)) {
            stat = progHandleStat;
        }
	} /*  <--- end of for loop */

    if (cat_lock_stat == X_OK) {
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
	}
    if ((cat_lock_stat != X_OK) && (stat == X_OK)) {
        stat = cat_lock_stat;
	}

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_OpenPSCCatalog (XCATHANDLE *cat_handle _out_,
										filterFUNC filter _in_,
										sortFUNC sort _in_,
										_in_ XUCHAR *cat_name)
{

    XDEBUG_DEFINE_FUNC(CATALOG_OpenPSCCatalog)

    XSTATUS stat = X_OK;
    XCLIENT_ID clientID;

    if (stat == X_OK) {

        stat = XCATALOG_OpenInternal(cat_handle, filter, sort, cat_name);

    }
    if (stat == X_OK) {
        stat = XINIT_GetClient(&clientID);
    }
    if (stat == X_OK) {

        stat = XCATALOG_SetClient(*cat_handle, clientID);

    }
    return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_CopyFilterParamInfo(_in_ XCATHANDLE cat_handle, _in_ XCATHANDLE cat_handle_dest)
{
	XSTATUS stat = X_OK;
	FILTER_INFO  *pFilter_info, *pFilter_info_dest;


	if (stat == X_OK) {
		stat = CATALOG_VIEW_GetFilterInfoByHandle(cat_handle,&pFilter_info);
	}

	if (stat == X_OK) {
		stat = CATALOG_VIEW_GetFilterInfoByHandle(cat_handle_dest,&pFilter_info_dest);
	}

	/* Copy filter info */
	if (stat == X_OK) {
		memcpy(pFilter_info_dest, pFilter_info, sizeof(FILTER_INFO));
	}
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SumPropBool(_in_ 	XCATHANDLE cat_handle,
									 _in_   XCATALOG_PROP prop,
									 _in_   XBOOL val,
 									 _out_ 	XULONG *pNum_items)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SumPropBool)

	XSTATUS stat = X_OK;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XULONG numItems = 0;
	XULONG i = 0;
	XBOOL bool_val = XFALSE;

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XCATALOG_PROP:%d, XBOOL:%d)",
		cat_handle, prop, val);

	/* lock catalog */
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	/* reset counter */
	*pNum_items = 0;

	if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &numItems);

	for (i = 0; (i < numItems) && (stat == X_OK); i++) {

		stat = XCATALOG_GetItem(cat_handle, &prog_handle, i);
		if (stat != X_OK)
			break;

		stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
			prop, &bool_val);

		if ((stat == X_OK) && (bool_val == val))
			(*pNum_items)++;

	} /* end for loop */

	/*XDEBUG_HIGH_REPORT_5("cat_handle:0x%x,prop:%d,val:%d,numItems:%d,stat:0x%x", cat_handle, prop, val, *pNum_items, stat);*/

	/*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XULONG*:%d )", stat, *pNum_items);

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetCatalogsPerClient(XCLIENT_ID nClientID,
											 XCATHANDLE phCatalogs[MAX_OPEN_CATALOGS],
											 XULONG* pnCount)
{
    XDEBUG_DEFINE_FUNC(CATALOG_GetCatalogsPerClient)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XCATHANDLE hCatalog = XCATHANDLE_ILLEGAL;
	XCLIENT_ID nTempClientID = XCLIENT_ILLEGAL_ID;
	int i = 0;

    if ((nClientID == XCLIENT_ILLEGAL_ID) || (phCatalogs == XNULL) || (pnCount == XNULL))
	{
		XERR_RAISE(stat, XCATALOG_ERR_INVALID_PARAMS);
	}

    stat = CATALOG_GetInternalHandle(&hCatalog);
	XERR_OK_GO(stat);

    /*lock catalog*/
    lock_stat = XCATALOG_Lock (hCatalog);
    stat = lock_stat;
	XERR_OK_GO(stat);

	*pnCount = 0;

	for(i=0; i<MAX_OPEN_CATALOGS; i++)
	{
		if(OpenCatalogs[i].catalogHandle != XCATHANDLE_ILLEGAL)
		{
			stat = XCATALOG_GetClient(OpenCatalogs[i].catalogHandle, &nTempClientID);
			XERR_OK_GO(stat);

			if(nTempClientID == nClientID)
			{
				phCatalogs[*pnCount] = OpenCatalogs[i].catalogHandle;
				(*pnCount)++;
			}
		}
	}

	XDEBUG_EXIT_POINT;
    if (lock_stat == X_OK)
        lock_stat = XCATALOG_Unlock(hCatalog);
    if ((lock_stat != X_OK) && (stat == X_OK))
        stat = lock_stat;

	return stat;
}
/*===========================================================================================
                  PRIVATE FUNCTIONS
===========================================================================================*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_VIEW_GetFilterInfoByHandle(_in_ XCATHANDLE cat_handle,_out_ FILTER_INFO** filter_info)
/*!<
  \Description: Return the filter_info of the given catalog handle.
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CATALOG_VIEW_GetFilterInfoByHandle)
	XSTATUS stat = X_OK;
	int indx;

    if (stat == X_OK) {
        for ( indx = 0; indx < MAX_OPEN_CATALOGS;indx++) {
            if (OpenCatalogs[indx].catalogHandle == cat_handle) {
				*filter_info = &(OpenCatalogs[indx].filter_info);
                break;
            }
		}
	}
    if (indx >= MAX_OPEN_CATALOGS) {
        CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,XTRUE);
        XDEBUG_ASSERT_ZERO("Trying to get info about Catalog handle which doesn't exist");
		stat = XCATALOG_ERR_INVALID_PARAMS;
    }

	return stat;
}

/* EOF */

