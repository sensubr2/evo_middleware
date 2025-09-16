/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Catalog search module
							Implementation of search functions.

  ===========================================================================
  VSS file:    $Workfile: search.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 16/09/07 12:14 $    $Modtime: 16/09/07 12:14 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdlib.h>
#include <ctype.h>

/* project include files */
#include "xdebug_ng.h"
#include "catalog_common.h"
#include "pvr.h"
#include "xutils.h"
#include "type2str.h"
#include "event.h"
#include "ctlg_search.h"
#include "plugin_ipvod.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

/* if events have the same event locator, but time diff is bigger then this value, then they are considered not equal */
#define EVENT_TIME_RANGE_IN_SEC 	((60*SEC_PER_DAY) - SEC_PER_MIN) /* 60 days - 1 min */

#define MAX_EIT_LATE_DURATION (1 * MILI_PER_HOUR)

typedef int (*TCompareFunc)(XCATHANDLE cat_handle, XPROGHANDLE prog_handle,
							XUCHAR* pSearchKey, XLONG* pAnswer);

typedef int (*TEqualFunc)(XCATHANDLE cat_handle, XPROGHANDLE prog_handle,
							XUCHAR* pSearchKey, XBOOL* pIsSame);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define CATALOG_SORT_BY_ID_HANDLE_NAME "CATALOG_SORTED_BY_ID"

#define CATALOG_SORT_BY_LOCATOR_HANDLE_NAME "CATALOG_SORTED_BY_LOCATOR"

#define CATALOG_SORT_BY_FILE_NAME_HANDLE_NAME "CATALOG_SORTED_BY_FILE_NAME"

#define CATALOG_SORT_BY_PPVMAN_ID_HANDLE_NAME "CATALOG_SORTED_BY_PPVMAN_ID"

#define CATALOG_SORT_BY_UPID_HANDLE_NAME "CATALOG_SORTED_BY_UPID"

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XCATHANDLE Sorted_by_id_catalog_handle = XCATHANDLE_ILLEGAL;

static XCATHANDLE Sorted_by_locator_catalog_handle = XCATHANDLE_ILLEGAL;

static XCATHANDLE Sorted_by_file_name_catalog_handle = XCATHANDLE_ILLEGAL;

static XCATHANDLE Sorted_by_ppvman_id_catalog_handle = XCATHANDLE_ILLEGAL;


#ifdef XTVSER_DAI_BDL_DELIVERY
static XCATHANDLE Sorted_by_upid_catalog_handle = XCATHANDLE_ILLEGAL;
#endif
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS CATALOG_CheckStringMatch(char * string,
									   char * match_string,
									   XULONG flags,
									   XCATALOG_STRING_SEARCH_RESULT * match);

PRVFUNC XSTATUS CATALOG_isProgEventRefMatchLocator(
        _in_  XCATHANDLE		cat_handle,
        _in_  XPROGHANDLE		prog_handle,
        _in_  XLOCATOR_EVENT	*locatorEventToFind,
        _in_  XTIME				*locatorTime,
		_out_ XBOOL				*isSame,
        _out_ XBOOL				*isMatch);

PRVFUNC XSTATUS CATALOG_GetSortedByIDHandle (XCATHANDLE *cat_handle _out_);

PRVFUNC XSTATUS CATALOG_GetSortedByLocatorHandle (XCATHANDLE *cat_handle _out_);

PRVFUNC XSTATUS CATALOG_GetSortedByPpvmanIDHandle (XCATHANDLE *cat_handle _out_);

#ifdef XTVSER_DAI_BDL_DELIVERY
PRVFUNC XSTATUS CATALOG_GetSortedByUpidHandle (XCATHANDLE *cat_handle _out_);
#endif

PRVFUNC XSTATUS XCATALOG_CompareLocators(XCATHANDLE cat_handle,
	XPROGHANDLE prog_handle, XUCHAR* pEventRef, XLONG* pAnswer);

PRVFUNC XSTATUS XCATALOG_EqualLocators(XCATHANDLE cat_handle,
	XPROGHANDLE prog_handle, XUCHAR* pEventRef, XBOOL* pIsSame);

PRVFUNC XSTATUS XCATALOG_CompareFileNames(XCATHANDLE cat_handle,
	XPROGHANDLE prog_handle, XUCHAR* pFileName, XLONG* pAnswer);

PRVFUNC XSTATUS XCATALOG_EqualFileNames(XCATHANDLE cat_handle,
	XPROGHANDLE prog_handle, XUCHAR* pFileName, XBOOL* pIsSame);

PRVFUNC XSTATUS XCATALOG_FindByConditionFirst(XCATHANDLE cat_handle,
	XUCHAR* pSearchKey, TCompareFunc pCompareFunc,TEqualFunc pEqualFunc,
	XULONG* pItemPos);

PRVFUNC XSTATUS XCATALOG_EqualPPVID(XCATHANDLE cat_handle,
	XPROGHANDLE prog_handle, XPPVMAN_ID ppvman_id, XBOOL* pIsSame);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC XSTATUS XCATALOG_SEARCH_Run(void)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SEARCH_Run)

    XSTATUS stat = X_OK; /*function status*/
	XCATHANDLE catalog_handle;
    sortFUNC pSortFunc;
	filterFUNC pFilterFunc;
    filterFUNC jopaOnlyFilter;

    /* Open sorted catalog handle for prog_id*/
    if (stat == X_OK)
	{
        stat = APPFUNC_GetSortByType(E_XSORT_PROGRAM_ID, &pSortFunc);
    }

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT


	if (stat == X_OK)
	{
		stat = APPFUNC_GetFilterByType(E_XFILTER_NONE, &pFilterFunc);
	}

	if (stat == X_OK)
	{
		stat = CATALOG_OpenInternalCatalog (&catalog_handle,
			pFilterFunc, pSortFunc, (XUCHAR *) CATALOG_SORT_BY_ID_HANDLE_NAME);
	}
#else
     if (stat == X_OK)
	{
		stat = CATALOG_OpenInternalCatalog (&catalog_handle,
			XNULL, pSortFunc, (XUCHAR *) CATALOG_SORT_BY_ID_HANDLE_NAME);
	}

#endif
	if (stat == X_OK)
	{
		Sorted_by_id_catalog_handle = catalog_handle;
	}

    /* Open sorted catalog handle for Locator*/
    if (stat == X_OK)
	{
        stat = APPFUNC_GetSortByType(E_XSORT_LOCATOR, &pSortFunc);
    }


   	if (stat == X_OK) {
		stat = APPFUNC_GetFilterByType(E_XFILTER_JOPA_NONE, &jopaOnlyFilter);
	}

	if (stat == X_OK)
	{
		stat = CATALOG_OpenInternalCatalog (&catalog_handle,
			jopaOnlyFilter, pSortFunc, (XUCHAR *) CATALOG_SORT_BY_LOCATOR_HANDLE_NAME);
	}

	if (stat == X_OK)
	{
		Sorted_by_locator_catalog_handle = catalog_handle;
	}

    /* Open sorted catalog handle for File name*/
    if (stat == X_OK)
	{
        stat = APPFUNC_GetSortByType(E_XSORT_FILE_NAME, &pSortFunc);
    }


    #ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	if (stat == X_OK)
	{
		stat = APPFUNC_GetFilterByType(E_XFILTER_FILENAME_EXIST_FULL_DB, &pFilterFunc);
	}

    #else

    if (stat == X_OK)
	{
		    stat = APPFUNC_GetFilterByType(E_XFILTER_FILE_NAME_EXIST, &pFilterFunc);
	}

    #endif

	if (stat == X_OK)
	{
		stat = CATALOG_OpenInternalCatalog (&catalog_handle,
			pFilterFunc, pSortFunc, (XUCHAR *) CATALOG_SORT_BY_FILE_NAME_HANDLE_NAME);
	}

	if (stat == X_OK)
	{
		Sorted_by_file_name_catalog_handle = catalog_handle;
	}

    /* Open sorted catalog handle for ppvman ID*/
	if (stat == X_OK)
	{
        	stat = APPFUNC_GetSortByType(E_XSORT_PPVMAN_ID, &pSortFunc);
	}

	if (stat == X_OK)
	{
		stat = APPFUNC_GetFilterByType(E_XFILTER_PPVMAN_ID_EXIST, &pFilterFunc);
	}

	if (stat == X_OK)
	{
		stat = CATALOG_OpenInternalCatalog (&catalog_handle,
			pFilterFunc, pSortFunc, (XUCHAR *) CATALOG_SORT_BY_PPVMAN_ID_HANDLE_NAME);
	}

	if (stat == X_OK)
	{
		Sorted_by_ppvman_id_catalog_handle = catalog_handle;

    }
#ifdef XTVSER_DAI_BDL_DELIVERY

    if (stat == X_OK)
    {
        stat = APPFUNC_GetSortByType(E_XSORT_UPID, &pSortFunc);
    }
    if (stat == X_OK)
    {
        stat = APPFUNC_GetFilterByType(E_XFILTER_AD_ASSET, &pFilterFunc);
    }

    if (stat == X_OK)
    {
        stat = CATALOG_OpenInternalCatalog (&catalog_handle,
                pFilterFunc, pSortFunc, (XUCHAR *) CATALOG_SORT_BY_UPID_HANDLE_NAME);
    }
    if (stat == X_OK)
    {
        Sorted_by_upid_catalog_handle = catalog_handle;
    }
#endif
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetItem (XCATHANDLE cat_handle,
                                  XPROGHANDLE *prog_handle,
                                  XULONG item_index)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_GetItem)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    *prog_handle = XPROGHANDLE_ILLEGAL;

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /*get handle*/
    if (stat == X_OK)
        stat = XINFO_Get_Item(cat_handle, prog_handle, item_index);

    /* fix program handle in case of error. */
    if (stat != X_OK) {
        *prog_handle = XPROGHANDLE_ILLEGAL;
    }

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;
    XDEBUG_HIGH_REPORT_3(0u, "cat_handle%x, prog_handle:%d, index:%d\n", cat_handle, prog_handle, item_index);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindFirstType(XCATHANDLE cat_handle,
                                       XSORT_FUNC_TYPE sort_type,
                                       XPROGHANDLE *prog_handle)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_FindFirstType)

    sortFUNC sort;
    XSTATUS stat = X_OK;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK)
        stat = APPFUNC_GetSortByType(sort_type, &sort);
    if (stat == X_OK) {
    	stat = CATALOG_FindFirst(cat_handle, sort, prog_handle);
    }

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindNextType (XCATHANDLE cat_handle,
                                       XSORT_FUNC_TYPE sort_type,
                                       XPROGHANDLE prog_old,
                                       XINFOPROGHANDLE *prog_new)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_FindNextType)

    sortFUNC sort;
    XSTATUS stat = X_OK;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK)
        stat = APPFUNC_GetSortByType(sort_type, &sort);
    if (stat == X_OK) {
    	stat = CATALOG_FindNext(cat_handle, sort, prog_old, prog_new);
    }

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindPrevType (XCATHANDLE cat_handle,
                                       XSORT_FUNC_TYPE sort_type,
                                       XPROGHANDLE prog_old,
                                       XINFOPROGHANDLE *prog_new)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_FindPrevType )

    sortFUNC sort;
    XSTATUS stat = X_OK;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK)
        stat = APPFUNC_GetSortByType(sort_type, &sort);
    if (stat == X_OK) {
   		stat = CATALOG_FindPrev(cat_handle, sort, prog_old, prog_new);
    }
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindById(XCATHANDLE cat_handle,
                                  XPROGHANDLE *prog_handle,
                                  XPROGRAM_ID id)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_FindById)

    XSTATUS stat = X_OK; /*function status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XULONG nNumItems = 0;
	XULONG nLBoundary = 0;
	XULONG nHBoundary = 0;
	XULONG nProbe = 0;
	XULONG nProbePos = 0;
	XPROGHANDLE prog_handle_search = XPROGHANDLE_ILLEGAL;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
	XBOOL bFound = XFALSE;
	XCATHANDLE sorted_catalog = XCATHANDLE_ILLEGAL;
	filterFUNC filter;
	sortFUNC sort;

	stat = PSC_GetFatalError();

	if(stat == X_OK)
	{
		stat = CATALOG_GetSortedByIDHandle(&sorted_catalog);
	}

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (sorted_catalog);
        stat = cat_lock_stat;
    }

    *prog_handle = XPROGHANDLE_ILLEGAL;

	if (stat ==X_OK)
	{
		stat = XCATALOG_GetNumItems(sorted_catalog, &nNumItems);
	}

	if(stat == X_OK)
	{
		nHBoundary = nNumItems+1;
		nProbe = (nHBoundary-nLBoundary)/2;

		while ((nProbe != 0) && (stat == X_OK) && (bFound == XFALSE))
		{
			nProbePos = nLBoundary+nProbe-1;
			stat = XCATALOG_GetItem(sorted_catalog, &prog_handle_search, nProbePos);

			if(stat == X_OK)
			{
				stat = XCATALOG_GetPropNumber (sorted_catalog, prog_handle_search,
					E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) &prog_id);
			}

			if(stat == X_OK)
			{
				if(prog_id == id)
				{
					bFound = XTRUE;
					*prog_handle = prog_handle_search;
				}
				else if(prog_id < id)
				{
					nLBoundary = nLBoundary+nProbe;
				}
				else
				{
					nHBoundary = nLBoundary+nProbe;
				}

				if(bFound == XFALSE)
				{
					nProbe = (nHBoundary-nLBoundary)/2;
				}
			}
		}
	}

	if(bFound == XFALSE)
	{
		stat = XCATALOG_WARN_DIDNT_FIND_BY_ID;
	}
	else
	{
		stat = CATALOG_GetFilterSort(cat_handle, &filter,&sort);
	}

	/* check if the found program in the filter of the given catalog view */
	if((stat == X_OK) && (filter != NULL))
	{
		if(filter(cat_handle, *prog_handle) == XFALSE)
		{
			stat = XCATALOG_WARN_DIDNT_FIND_BY_ID;
			*prog_handle = XPROGHANDLE_ILLEGAL;
		}
	}

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (sorted_catalog);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /*debug*/
    XDEBUG_HIGH_REPORT_3(0u,"stat:0x%x,cat handle:0x%x,prog_id:%d\n", stat,
		cat_handle, id);

    /*end debug*/
    return CATALOG_DEBUG_RETURN (stat);

}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindByPPVmanIDAll(XCATHANDLE cat_handle,
                                  _in_ XPPVMAN_ID	     id,
                                   _out_ XULONG  *pNum_items_found,
				       _out_ XPROGHANDLE    *pProg_handle)
	{
		XDEBUG_DEFINE_FUNC(XCATALOG_FindByPPVmanIDAll)

		XSTATUS stat = X_OK; /*function status*/
		XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
		XULONG nNumItems = 0;
		XULONG		i = 0;
		XULONG nLBoundary = 0;
		XULONG nHBoundary = 0;
		XULONG nProbe = 0;
		XULONG nProbePos = 0;
		XPROGHANDLE prog_handle_search = XPROGHANDLE_ILLEGAL;
		XPPVMAN_ID Search_ppvID = 0;
		XBOOL bFound = XFALSE;
		XBOOL isSame = XFALSE;
		XCATHANDLE sorted_catalog = XCATHANDLE_ILLEGAL;
		filterFUNC filter;
		sortFUNC sort;

		*pNum_items_found = 0;

		stat = PSC_GetFatalError();

		if(stat == X_OK)
		{
			stat = CATALOG_GetSortedByPpvmanIDHandle(&sorted_catalog);
		}

		if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
			stat = E_CATALOG_NULL_POINTER;
		}

		/*lock catalog*/
		if (stat == X_OK) {
			cat_lock_stat = XCATALOG_Lock (sorted_catalog);
			stat = cat_lock_stat;
		}


		if (stat ==X_OK)
		{
			stat = XCATALOG_GetNumItems(sorted_catalog, &nNumItems);
		}

		if(stat == X_OK)
		{
			nHBoundary = nNumItems+1;
			nProbe = (nHBoundary-nLBoundary)/2;

			while ((nProbe != 0) && (stat == X_OK)&&(bFound == XFALSE))
			{
				nProbePos = nLBoundary+nProbe-1;
				stat = XCATALOG_GetItem(sorted_catalog, &prog_handle_search, nProbePos);

				if(stat == X_OK)
				{
					stat = XCATALOG_GetPropNumber (sorted_catalog, prog_handle_search,
						E_XCATALOG_PROP_PPVMAN_ID, (XULONG *) &Search_ppvID);
				}

				if(stat == X_OK)
				{
					if(Search_ppvID == id)
					{
						isSame = XTRUE;
						for(i=(XLONG)(nProbePos)-1; (i>=0) && (stat == X_OK) && (isSame == XTRUE); i--)
						{
							stat = XCATALOG_GetItem(sorted_catalog, &prog_handle_search, i);

							if(stat == X_OK)
							{
								stat = XCATALOG_EqualPPVID(sorted_catalog, prog_handle_search, id, &isSame);
							}

							if((stat == X_OK)&&(isSame == XTRUE))
							{
								nProbePos = i;
							}
						}
						bFound = XTRUE;
					}
					else if(Search_ppvID < id)
					{
						nLBoundary = nLBoundary+nProbe;
					}
					else
					{
						nHBoundary = nLBoundary+nProbe;
					}

					if(bFound == XFALSE)
					{
						nProbe = (nHBoundary-nLBoundary)/2;
					}
				}
			}
		}

		if(bFound == XFALSE)
		{
			stat = XCATALOG_WARN_DIDNT_FIND_BY_ID;
		}
		else
		{
			stat = CATALOG_GetFilterSort(cat_handle, &filter,&sort);
		}

		/* check if the found program in the filter of the given catalog view */
		if(stat == X_OK)
		{
			isSame = XTRUE;

			stat = XCATALOG_GetNumItems(sorted_catalog, &nNumItems);

			for(i=nProbePos; (i<nNumItems) && (isSame == XTRUE) && (stat == X_OK); i++)
			{
				stat = XCATALOG_GetItem(sorted_catalog, &prog_handle_search, i);

				if(stat == X_OK)
				{
					stat = XCATALOG_EqualPPVID(sorted_catalog, prog_handle_search, id, &isSame);
				}

				if((stat == X_OK) && (isSame == XTRUE))
				{
					if ((filter == NULL) || (filter(cat_handle, prog_handle_search) == XTRUE))
					{
						pProg_handle[*pNum_items_found] = prog_handle_search;
						(*pNum_items_found)++;
						if (*pNum_items_found >= XCATALOG_MAX_SAME_PPVID_PROGRAM_ITEMS) {
							break;
						}
					}
				}
			}
		}

		if (stat != X_OK)
		{
			for (i = 0 ; i < (XULONG)(*pNum_items_found) ; i++)
			{
				pProg_handle[i] = XPROGHANDLE_ILLEGAL;
			}
			*pNum_items_found = 0;
		}

		/* put XPROGHANDLE_ILLEGAL in the array elements that do not contain a valid program handle */
		for (i = (XULONG)(*pNum_items_found); i<XCATALOG_MAX_SAME_PPVID_PROGRAM_ITEMS ; i++) {
			pProg_handle[i] = XPROGHANDLE_ILLEGAL;
		}

		/*unlock catalog*/
		if (cat_lock_stat == X_OK)
			cat_lock_stat = XCATALOG_Unlock (cat_handle);
		if ((cat_lock_stat != X_OK) && (stat == X_OK))
			stat = cat_lock_stat;

		/*debug*/
		XDEBUG_HIGH_REPORT_2(0u,"finished - stat:0x%x, num_items_found:%d\n", stat, *pNum_items_found);

		/*end debug*/
		return CATALOG_DEBUG_RETURN (stat);

	}

#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PUBFUNC	XSTATUS XCATALOG_FindByTime (
							XCATHANDLE 		cat_handle,
							XPROGHANDLE		*prog_handle,
							XLOCATOR_EVENT	*event_locator,
							XTIME			*pTime )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindByTime)

	XSTATUS			stat = PSC_GetFatalError();
	XSTATUS			cat_lock_stat = X_ERROR;
	XULONG			NumOfItems;
	XULONG			i;
	XBOOL			IsSameService = XFALSE;
	XPROGHANDLE		TempProgHandle;
	XLOCATOR_EVENT	TempEventLocator;
	XTIME 			eventStartTime = XTIME_NULL;

	XTIME			eventEndTime = XTIME_NULL;
	XDURATION 		eventDuration = XDURATION_NULL;

	*prog_handle = XPROGHANDLE_ILLEGAL;

    /*lock catalog*/
    if (stat == X_OK)
	{
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if(stat==X_OK)
	{
		stat = XCATALOG_GetNumItems(cat_handle, &NumOfItems);
		XDEBUG_LOW_REPORT_2 (0u, "NoOfItems:%d stat:%d", NumOfItems, stat);
	}

	if(stat==X_OK)
	{
		/*Loop through all catalog entries */
		for(i=0;((i<NumOfItems)&&(stat==X_OK));i++)
		{
			stat = XCATALOG_GetItem(cat_handle, &TempProgHandle, i);

			if(stat==X_OK)
			{
				stat = CATALOG_GetEventRef( cat_handle, TempProgHandle, &TempEventLocator);
			}

			if(stat==X_OK)
			{
				stat = XMW_LOCATOR_IsSameService(event_locator, &TempEventLocator, &IsSameService);
			}

			/* If an entry found on the service given */

			if((stat==X_OK)&&(IsSameService==XTRUE))
			{
				XDEBUG_LOW_REPORT_1 (0u, "prog_handle[%d] found on the same service", TempProgHandle );

				stat = XCATALOG_GetPropNumber(\
										cat_handle, \
										TempProgHandle, \
										E_XCATALOG_PROP_START_TIME, \
										(XULONG*)&(eventStartTime.time));

				if(stat==X_OK)
				{
					stat = XCATALOG_GetPropNumber(\
										cat_handle, \
										TempProgHandle, \
                						E_XCATALOG_PROP_DURATION, \
                						(XULONG*)&(eventDuration));

					if(stat==X_OK)
					{
						eventEndTime = TDATE_Add(eventStartTime, eventDuration);
					}
				}

				XDEBUG_LOW_REPORT_4 ( \
								0u, \
								"prog_handle:%d start_time:%d end_time:%d current_time:%d", \
								prog_handle,
								eventStartTime.time,
								eventEndTime.time,
								pTime->time );

				/* Check the time */
				if(stat==X_OK)
				{
					if((TDATE_Compare(eventStartTime, *pTime) < 0 )&&\
							(TDATE_Compare(eventEndTime, *pTime) > 0))
					{

						XDEBUG_LOW_REPORT_1 ( 0u, "Event by the same time found. prog_handle:%d", TempProgHandle );
						*prog_handle = TempProgHandle;
						break;
					}
				}
			}
		}
	}

	if(*prog_handle==XPROGHANDLE_ILLEGAL)
	{
		stat = XCATALOG_WARN_DIDNT_FIND_BY_ID;
	}

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	}
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
	{
		stat = cat_lock_stat;
	}

	XDEBUG_LOW_REPORT_1 ( 0u, "stat:%d", stat );

	return stat;
}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindByRef(XCATHANDLE cat_handle,
                                   XPROGHANDLE *prog_handle,
                                   XLOCATOR_EVENT *event_ref,
                                   XTIME *pTime)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_FindByRef)

	XULONG		i = 0;
	XULONG		nItemPos = 0;
	XULONG nNumItems = 0;
	XBOOL		isSame = XFALSE;
	XBOOL		isMatch = XFALSE;
	XSTATUS		stat = X_OK;
	XSTATUS		cat_lock_stat = X_ERROR;
	XCATHANDLE sorted_catalog = XCATHANDLE_ILLEGAL;
	filterFUNC filter;
	sortFUNC sort;
	XBOOL bFound = XFALSE;
	XPROGHANDLE prog_handle_search = XPROGHANDLE_ILLEGAL;


	stat = PSC_GetFatalError();

	if(stat == X_OK)
	{
		stat = CATALOG_GetSortedByLocatorHandle(&sorted_catalog);
	}

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL))
	{
		stat = E_CATALOG_NULL_POINTER;
	}

    XUTIL_PrintTimeStamp ((XUCHAR *)"FindByRef", XTRUE);

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (stat == X_OK)
	{
		stat = XCATALOG_FindByConditionFirst(sorted_catalog, (XUCHAR*)event_ref,
			(TCompareFunc)XCATALOG_CompareLocators,(TEqualFunc)XCATALOG_EqualLocators,&nItemPos);

		/*CQ 881246 fix */
		if(stat == XCATALOG_WARN_DIDNT_FIND_BY_ID)
		{
			*prog_handle = XPROGHANDLE_ILLEGAL;
		}
		else if (stat == X_OK)
		{
			stat = CATALOG_GetFilterSort(cat_handle, &filter,&sort);
		}

	}


	/* check if the found program in the filter of the given catalog view */
	if(stat == X_OK)
	{
		bFound = XFALSE;
		isSame = XTRUE;

		stat = XCATALOG_GetNumItems(sorted_catalog, &nNumItems);

		for(i=nItemPos; (i<nNumItems) && (isSame == XTRUE) && (bFound == XFALSE) && (stat == X_OK); i++)
		{
			stat = XCATALOG_GetItem(sorted_catalog, &prog_handle_search, i);

			if(stat == X_OK)
			{
				stat = CATALOG_isProgEventRefMatchLocator(sorted_catalog, prog_handle_search,
					event_ref, pTime, &isSame, &isMatch);
			}

			if((stat == X_OK) && (isMatch == XTRUE) )
			{
				if ((filter == NULL) || (filter(cat_handle, prog_handle_search) == XTRUE))
				{
					*prog_handle = prog_handle_search;
					bFound = XTRUE;
				}
			}
		}

		if(bFound == XFALSE)
		{
			stat = XCATALOG_WARN_DIDNT_FIND_BY_ID;
			*prog_handle = XPROGHANDLE_ILLEGAL;
		}
	}

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /*debug*/
    XDEBUG_HIGH_REPORT_2(0u,"stat:0x%x,prog_handle:%d\n", stat, *prog_handle);

    XUTIL_PrintTimeStamp ((XUCHAR *)"FindByRef", XFALSE);

    /*end debug*/
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindByRefAll (
        _in_  XCATHANDLE     cat_handle,
        _in_  XLOCATOR_EVENT *pEvent_ref,
        _in_  XTIME          *pTime,
        _out_ int            *pNum_items_found,
        _out_ XPROGHANDLE    *pProg_handle)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_FindByRefAll)

	XULONG		i = 0;
	XULONG		nItemPos = 0;
	XULONG		nNumItems = 0;
	XBOOL		isSame = XFALSE;
	XBOOL		isMatch = XFALSE;
	XSTATUS		stat = X_OK;
	XSTATUS		cat_lock_stat = X_ERROR;
	XCATHANDLE sorted_catalog = XCATHANDLE_ILLEGAL;
	filterFUNC filter;
	sortFUNC sort;
	XPROGHANDLE prog_handle_search = XPROGHANDLE_ILLEGAL;

	*pNum_items_found = 0;

	stat = PSC_GetFatalError();

	if(stat == X_OK)
	{
		stat = CATALOG_GetSortedByLocatorHandle(&sorted_catalog);
	}

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL))
	{
		stat = E_CATALOG_NULL_POINTER;
	}

    XUTIL_PrintTimeStamp ((XUCHAR *)"FindByRef", XTRUE);

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (stat == X_OK)
	{
		stat = XCATALOG_FindByConditionFirst(sorted_catalog, (XUCHAR*)pEvent_ref,
			(TCompareFunc)XCATALOG_CompareLocators,(TEqualFunc)XCATALOG_EqualLocators,&nItemPos);
	}

	if (stat == X_OK)
	{
		stat = CATALOG_GetFilterSort(cat_handle, &filter,&sort);
	}

	/* check if the found program in the filter of the given catalog view */
	if(stat == X_OK)
	{
		isSame = XTRUE;

		stat = XCATALOG_GetNumItems(sorted_catalog, &nNumItems);

		for(i=nItemPos; (i<nNumItems) && (isSame == XTRUE) && (stat == X_OK); i++)
		{
			stat = XCATALOG_GetItem(sorted_catalog, &prog_handle_search, i);

			if(stat == X_OK)
			{
				stat = CATALOG_isProgEventRefMatchLocator(sorted_catalog, prog_handle_search,
					pEvent_ref, pTime, &isSame, &isMatch);
			}

			if((stat == X_OK) && (isMatch == XTRUE) )
			{
				if ((filter == NULL) || (filter(cat_handle, prog_handle_search) == XTRUE))
				{
					pProg_handle[*pNum_items_found] = prog_handle_search;
					(*pNum_items_found)++;
					if (*pNum_items_found >= XCATALOG_MAX_SAME_REF_ITEMS) {
						break;
					}
				}
			}
		}
	}

    if (stat != X_OK)
	{
        for (i = 0 ; i < (XULONG)(*pNum_items_found) ; i++)
		{
            pProg_handle[i] = XPROGHANDLE_ILLEGAL;
        }
        *pNum_items_found = 0;
	  stat = X_OK;
    }

    /* put XPROGHANDLE_ILLEGAL in the array elements that do not contain a valid program handle */
    for (i = (XULONG)(*pNum_items_found); i<XCATALOG_MAX_SAME_REF_ITEMS ; i++) {
        pProg_handle[i] = XPROGHANDLE_ILLEGAL;
    }

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /*debug*/
    XDEBUG_HIGH_REPORT_2(0u,"finished - stat:0x%x, num_items_found:%d\n", stat, *pNum_items_found);

    XUTIL_PrintTimeStamp ((XUCHAR *)"FindByRefAll", XFALSE);

    /*end debug*/
    return CATALOG_DEBUG_RETURN (stat);
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindByFileNameAll (_in_  XCATHANDLE     cat_handle,
											_in_  XUCHAR*		 pFileName,
											_out_ XULONG            *pNum_items_found,
											_out_ XPROGHANDLE    *pProg_handle)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_FindByFileNameAll)

	XULONG		i = 0;
	XULONG		nItemPos = 0;
	XULONG		nNumItems = 0;
	XBOOL		isSame = XFALSE;
	XSTATUS		stat = X_OK;
	XSTATUS		cat_lock_stat = X_ERROR;
	XCATHANDLE sorted_catalog = XCATHANDLE_ILLEGAL;
	filterFUNC filter;
	sortFUNC sort;
	XPROGHANDLE prog_handle_search = XPROGHANDLE_ILLEGAL;

	*pNum_items_found = 0;

	stat = PSC_GetFatalError();

    if ((stat == X_OK) && (!strcmp((char *)pFileName, "")))
	{
        stat = XCATALOG_ERR_INVALID_PARAMS;
    }

	if(stat == X_OK)
	{
		stat = CATALOG_GetSortedByFileNameHandle(&sorted_catalog);
	}

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL))
	{
		stat = E_CATALOG_NULL_POINTER;
	}

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (stat == X_OK)
	{
		stat = XCATALOG_FindByConditionFirst(sorted_catalog, (XUCHAR*)pFileName,
			(TCompareFunc)XCATALOG_CompareFileNames,(TEqualFunc)XCATALOG_EqualFileNames,&nItemPos);
	}

	if (stat == X_OK)
	{
		stat = CATALOG_GetFilterSort(cat_handle, &filter,&sort);
	}

	/* check if the found program in the filter of the given catalog view */
	if(stat == X_OK)
	{
		isSame = XTRUE;

		stat = XCATALOG_GetNumItems(sorted_catalog, &nNumItems);

		for(i=nItemPos; (i<nNumItems) && (isSame == XTRUE) && (stat == X_OK); i++)
		{
			stat = XCATALOG_GetItem(sorted_catalog, &prog_handle_search, i);

			if(stat == X_OK)
			{
				stat = XCATALOG_EqualFileNames(sorted_catalog, prog_handle_search, pFileName, &isSame);
			}

			if((stat == X_OK) && (isSame == XTRUE))
			{
				if ((filter == NULL) || (filter(cat_handle, prog_handle_search) == XTRUE))
				{
					pProg_handle[*pNum_items_found] = prog_handle_search;
					(*pNum_items_found)++;
					if (*pNum_items_found >= XCATALOG_MAX_SAME_FILE_NAME_ITEMS) {
						break;
					}
				}
			}
		}
	}

    if (stat != X_OK)
	{
        for (i = 0 ; i < (XULONG)(*pNum_items_found) ; i++)
		{
            pProg_handle[i] = XPROGHANDLE_ILLEGAL;
        }
        *pNum_items_found = 0;
    }

    /* put XPROGHANDLE_ILLEGAL in the array elements that do not contain a valid program handle */
    for (i = (XULONG)(*pNum_items_found); i<XCATALOG_MAX_SAME_FILE_NAME_ITEMS ; i++) {
        pProg_handle[i] = XPROGHANDLE_ILLEGAL;
    }

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /*debug*/
    XDEBUG_HIGH_REPORT_2(0u,"finished - stat:0x%x, num_items_found:%d\n", stat, *pNum_items_found);

    /*end debug*/
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindByPropSubstring(XCATHANDLE  cat_handle,
                                             XPROGHANDLE *prog_handle,
                                             XCATALOG_PROP   prop_num,
                                             XUCHAR  *sub_string,
                                             XPROGHANDLE prev_prog_handle,
                                             XULONG  flags)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_FindByPropSubstring)

    XSTATUS	stat = X_OK;
	XCATALOG_STRING_SEARCH_RESULT match = E_XCATALOG_STRING_SEARCH_RESULT_NO_MATCH; /* match needs to be substring */

	/* Call XCATALOG_FindByPropMatchstring */
	if (stat == X_OK) {
		stat = XCATALOG_FindByPropMatchString(cat_handle, prog_handle, &match, prop_num, sub_string, prev_prog_handle, flags );
	}
	/* Since we want only a substring match, check whether match is E_XCATALOG_STRING_SEARCH_RESULT_SUBSTRING_MATCH */
	if (stat == X_OK) {
		if (match != E_XCATALOG_STRING_SEARCH_RESULT_SUBSTRING_MATCH) {
		       *prog_handle = XPROGHANDLE_ILLEGAL;
                        stat = E_CATALOG_NO_SUCH_HANDLE;
		}
	}

	return CATALOG_DEBUG_RETURN (stat);
}


/*===========================================================================*/

PUBFUNC XSTATUS XCATALOG_FindByPropMatchString(XCATHANDLE	cat_handle,
											   XPROGHANDLE	*prog_handle,
											   XCATALOG_STRING_SEARCH_RESULT *match,
											   XCATALOG_PROP	prop_num,
											   XUCHAR			*match_string,
	                                           XPROGHANDLE	prev_prog_handle,
	                                           XULONG	flags)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindByPropMatchString)

    XSTATUS	stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;/*catalog lock*/
    XULONG 	number_of_items = 0;
    int	match_string_len;
    int	i;
    XBOOL	is_state_active;
    XUCHAR	property[MAX_STRING_PROPERTY_SIZE];
	char match_string_up[MAX_STRING_PROPERTY_SIZE];
	char	*match_string2 = NULL;
    XBOOL	string_found = XFALSE;
	XBOOL	prev_prog_found = XFALSE;


	XDEBUG_EAPIENTER_5(0u, "(XCATHANDLE:0x%x, XCATALOG_PROP:%d, XUCHAR*:%s, XPROGHANDLE:%d, XULONG:%d)",
		cat_handle, prop_num, match_string, prev_prog_handle, flags);

    *prog_handle = XPROGHANDLE_ILLEGAL;
    *match = E_XCATALOG_STRING_SEARCH_RESULT_NO_MATCH;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	if (stat == X_OK){
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (stat == X_OK)
        stat = XCATALOG_GetNumItems (cat_handle, (XULONG *) & number_of_items);

	if (stat == X_OK){
    /* check if we need a case-sensitive match */
    match_string_len = strlen((char *) match_string);
    if (! (flags & F_XCATALOG_SUBSTRING_SEARCH_MATCH_CASE)) {
        /* convert substring to uppercase */
        for (i = 0; i < match_string_len + 1; i ++)
            if (islower(match_string[i]))
                match_string_up[i] = toupper(match_string[i]);
            else
                match_string_up[i] = match_string[i];

        match_string2 = match_string_up;
    }
    else
        match_string2 = (char *) match_string;

    /* if the catalog is not sorted or if the string does not appear
	at the beginning of the property we can not use binary search -
	must do a sequential search */

    /* MEANWHILE we do not do a binary search - only sequential -
	to make the code simpler

    if ( ((flags & F_CATALOG_SUBSTRING_SEARCH_SORTED) == 0) ||
    	((flags & F_CATALOG_SUBSTRING_SEARCH_MATCH_START) == 0) )
    {
    */

	}
	for (i = 0; (i < number_of_items) && (stat == X_OK); i++) {
        /* look for the substring in all the items */

        stat = XCATALOG_GetItem (cat_handle,
			prog_handle, i);

        /* check if we are looking for the next program index */
        if ((prev_prog_handle != XPROGHANDLE_ILLEGAL) && (! prev_prog_found)) {
            if (*prog_handle != prev_prog_handle)
                continue;
            prev_prog_found = XTRUE;
            continue;
        }

		if(stat == X_OK){
        stat = XCATALOG_IsPropInitialized(cat_handle, *prog_handle,
			 prop_num, & is_state_active);
		}

        if ((stat == X_OK) && (! is_state_active))
            stat = X_ERROR; /* not initialized property - ignore */

		if(stat == X_OK){
        stat = XCATALOG_GetPropString (cat_handle,
			*prog_handle, prop_num, property);
		}

		if(stat == X_OK){
			stat = CATALOG_CheckStringMatch((char *) property, match_string2, flags , match);
		}

		/*check type of match */
		if ((stat == X_OK) && ((*match == E_XCATALOG_STRING_SEARCH_RESULT_SUBSTRING_MATCH) || (*match == E_XCATALOG_STRING_SEARCH_RESULT_NEXT_MATCH)))
		{
			string_found = XTRUE;
			break;
		}
		/* if an error occured on this item, move to next item */
		stat = X_OK;

	}/* end for loop*/



    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    if (string_found == XFALSE) {
        *prog_handle = XPROGHANDLE_ILLEGAL;
        *match = E_XCATALOG_STRING_SEARCH_RESULT_NO_MATCH;
    }

	XDEBUG_EAPIEXIT_3(0u, "(XSTATUS:%d, XPROGHANDLE*:%d, XCATALOG_STRING_SEARCH_RESULT:%d)", stat, *prog_handle, *match);

    return CATALOG_DEBUG_RETURN (stat);
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindRecordingByDest(
        _in_  XCATHANDLE     cat_handle,
        _in_  XLOCATOR 		 *pDest,
        _out_ int            *pNum_items_found,
        _out_ XPROGHANDLE    *pProg_handle)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_FindRecordingByDest)

    int 		i = 0;
	XULONG         numItemsInCatalog = 0;
    XPVR_DEST_ID destID = XPVR_DEST_ID_ILLEGAL;
    XPVR_DEST_ID progDestID = XPVR_DEST_ID_ILLEGAL;
	XBOOL		isRecording;

    XSTATUS		cat_lock_stat = X_ERROR;
    XSTATUS		stat = X_OK;

	stat = PSC_GetFatalError();

    if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
}

    *pNum_items_found = 0;

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = XCATALOG_ConvertDestLocatorToDestId(pDest, &destID);
    }

        if (stat == X_OK) {
	    stat = XCATALOG_GetNumItems(cat_handle, (XULONG*)&numItemsInCatalog);
		}

    for (i=0; i<numItemsInCatalog && stat==X_OK; i++) {

        stat = XCATALOG_GetItem(cat_handle, &(pProg_handle[*pNum_items_found]), i);
		if (stat != X_OK) break;

        /* check if the event DEST_ID is the same as the DEST_ID given */
        stat = XCATALOG_GetPropNumber(cat_handle, pProg_handle[*pNum_items_found],
            E_XCATALOG_PROP_FG_DEST_ID, &progDestID);
        if (stat != X_OK) break;

		isRecording = EVENT_IsRecording( cat_handle, pProg_handle[*pNum_items_found] );

        if( ( progDestID != destID ) || !isRecording )
		{
            stat = XCATALOG_FreeProgramHandle(cat_handle, pProg_handle[*pNum_items_found]);
            continue;
                    }

        (*pNum_items_found)++;
        if (*pNum_items_found >= XCATALOG_MAX_SAME_DEST_RECORDINGS) {
            XDEBUG_ASSERT_ZERO("Catalog contain more then XCATALOG_MAX_SAME_DEST_RECORDINGS events with the same destination !!");
                        break;
                    }
                }

    if (stat != X_OK) {
        /* free all the program handles found (ignore errors) */
        for (i = 0 ; i < (*pNum_items_found) ; i++) {
            XCATALOG_FreeProgramHandle(cat_handle, pProg_handle[i]);
            pProg_handle[i] = XPROGHANDLE_ILLEGAL;
            }
        *pNum_items_found = 0;
    }

    /* put XPROGHANDLE_ILLEGAL in the array elements that do not contain a valid program handle */
    for (i = *pNum_items_found; i<XCATALOG_MAX_SAME_DEST_RECORDINGS ; i++) {
        pProg_handle[i] = XPROGHANDLE_ILLEGAL;
    }

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /*debug*/
    XDEBUG_HIGH_REPORT_2(0u,"finished - stat:0x%x, num_items_found:%d\n", stat, *pNum_items_found);

    /*end debug*/
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindByIpProgramLoc(
										_in_  XCATHANDLE		cat_handle,
										_in_  XLOCATOR_IP_PROGRAM	*pIp_vod_loc			/* \XRPC IN */ ,
										_out_ int				*pNum_items_found		/* \XRPC OUT */,
										_out_ XPROGHANDLE		*pProg_handle			/* \XRPC OUT */)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_FindByIpProgramLoc)

	int 		i = 0;
	XULONG  		numItemsInCatalog = 0;
	XBOOL       isMatch = XFALSE;
	XUCHAR		ipvod_loc_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];

	XSTATUS		cat_lock_stat = X_ERROR;
	XSTATUS		stat = X_OK;

	ipvod_loc_str[0] = '\0';

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	XUTIL_PrintTimeStamp ((XSTRING)"XCATALOG_FindByIpProgramLoc", XTRUE);

	*pNum_items_found = 0;

	/*lock catalog*/
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

	if (stat == X_OK) {
		stat = XCATALOG_GetNumItems(cat_handle, (XULONG*)&numItemsInCatalog);
	}

	#ifndef XTVSER_CONFIG_PROJECT_MOR
		TYPE2STR_XlocatorIpProgram( pIp_vod_loc, ipvod_loc_str );
	#endif

	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,
			"Locator %s \n", ipvod_loc_str );

	for (i=0; i<numItemsInCatalog && stat==X_OK; i++) {

		stat = XCATALOG_GetItem(cat_handle, &(pProg_handle[*pNum_items_found]), i);
		if (stat != X_OK) break;

		/* check if entry locator is same as the given locator */
		stat = CATALOG_isIpVodLocMatchLocator
			(cat_handle, pProg_handle[*pNum_items_found], pIp_vod_loc, &isMatch);
		if (stat != X_OK) break;

		if (isMatch == XTRUE){
		(*pNum_items_found)++;
			if (*pNum_items_found >= XCATALOG_MAX_SAME_IP_PROGRAM_LOC_ITEMS)
			break;
		}
	}/* end for loop*/

	if (stat != X_OK) {
		/* sign all the programs as illegal (ignore errors) */
		*pNum_items_found = 0;
	}

	/* put XPROGHANDLE_ILLEGAL in the array elements that do not contain a valid program handle */
	for (i = *pNum_items_found; i<XCATALOG_MAX_SAME_IP_PROGRAM_LOC_ITEMS ; i++) {
		pProg_handle[i] = XPROGHANDLE_ILLEGAL;
	}

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	/*debug*/
	XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG ,
		"finished - stat:0x%x, num_items_found:%d\n", stat, *pNum_items_found);

	XUTIL_PrintTimeStamp ((XUCHAR *)"XCATALOG_FindByIpProgramLoc", XFALSE);

	/*end debug*/
	return CATALOG_DEBUG_RETURN (stat);

}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_FindFirst (XCATHANDLE cat_handle,
								   sortFUNC sort,
								   XPROGHANDLE *prog_handle)
{

    XDEBUG_DEFINE_FUNC(CATALOG_FindFirst)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
#ifdef PSC_DEBUG_ON
	 XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
#endif

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /*if no sort function was given, return the first event in the catalog*/
    if (stat == X_OK) {
        if (sort == XNULL) {

            stat = XCATALOG_GetItem(cat_handle,
				prog_handle, 0);

			if (stat == W_XDB_INVALID_INDEX)
				stat = XINFO_ERR_NO_SUCH_PROG;
        }
        else {
            stat = XINFO_Find_First (cat_handle, sort, prog_handle);
        }
    }
    if (stat != X_OK) {
        *prog_handle = XPROGHANDLE_ILLEGAL;
    }

/*CQ464031*/
#ifdef PSC_DEBUG_ON
    /* Print program id for debug */
    if (stat == X_OK) {

        XCATALOG_GetProgramId(cat_handle,
			*prog_handle, &prog_id);

    }
    XDEBUG_HIGH_REPORT_2(0u,"stat:0x%x,prog_id:%d\n", stat, prog_id);
#endif


    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_FindNext (XCATHANDLE cat_handle,
								  sortFUNC sort,
								  XPROGHANDLE prog_old,
								  XPROGHANDLE *prog_new)
{
    XDEBUG_DEFINE_FUNC(CATALOG_FindNext)

    XSTATUS stat = X_OK; /*function status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
#ifdef PSC_DEBUG_ON
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
#endif
    XPROGRAM_ID id_prog_old;

    /*lock catalog*/
    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /*if no sort function was given,find the next item in the catalog*/
    if (stat == X_OK) {
        if (sort == XNULL)
		{
			stat = XINFO_GetNextItem(cat_handle,prog_old,prog_new);
			if (stat == W_XDB_INVALID_INDEX)
				stat = XINFO_ERR_NO_SUCH_PROG;
        }
        else {
			/* get program id to verify old handle is still valid */
            stat = XCATALOG_GetProgramId(cat_handle, prog_old, &id_prog_old);
            if (stat == X_OK)
                stat = XINFO_Find_Next (cat_handle, sort, prog_old, prog_new);
        }
    }

    if (stat != X_OK) {
        *prog_new = XPROGHANDLE_ILLEGAL;
    }

/*CQ464031*/
#ifdef PSC_DEBUG_ON
    /* Print program id for debug */
    if (stat == X_OK) {
        XCATALOG_GetProgramId(cat_handle, *prog_new, &prog_id);
    }
    XDEBUG_HIGH_REPORT_2(0u,"stat:0x%x,prog_id:%d\n", stat, prog_id);
#endif

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_FindPrev (XCATHANDLE cat_handle,
								  sortFUNC sort,
								  XPROGHANDLE prog_old,
								  XPROGHANDLE *prog_new)
{
    XDEBUG_DEFINE_FUNC(CATALOG_FindPrev)

    XSTATUS stat = X_OK; /*function status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
#ifdef PSC_DEBUG_ON
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
#endif
    XPROGRAM_ID id_prog_old;

    /*lock catalog*/
    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /*if no sort function was given,find the next item in the catalog*/
    if (stat == X_OK) {
        if (sort == XNULL)
		{
			stat = XINFO_GetPrevItem(cat_handle,prog_old,prog_new);
        }
        else {
			/* get program id to verify old handle is still valid */
            stat = XCATALOG_GetProgramId(cat_handle, prog_old, &id_prog_old);
            if (stat == X_OK)
                stat = XINFO_Find_Prev (cat_handle, sort, prog_old, prog_new);
        }
    }

    if (stat != X_OK) {
        *prog_new = XPROGHANDLE_ILLEGAL;
    }

/*CQ464031*/
#ifdef PSC_DEBUG_ON
    /* Print program id for debug */
    if (stat == X_OK) {
        XCATALOG_GetProgramId(cat_handle, *prog_new, &prog_id);
    }
    XDEBUG_HIGH_REPORT_2(0u,"stat:0x%x,prog_id:%d\n", stat, prog_id);
#endif

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetNumOfProgsWithSameRef(
        _in_  XCATHANDLE  cat_handle,
        _in_  XLOCATOR_EVENT *pEventRef,
        _in_  XTIME *pEventTime,
        _out_ int *pNumItemsFound)
{
    XDEBUG_DEFINE_FUNC(CATALOG_GetNumOfProgsWithSameRef)

    XPROGHANDLE progHandleArray[XCATALOG_MAX_SAME_REF_ITEMS];
    int i = 0;
    XSTATUS handle_stat = X_ERROR;
    XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_2(0u, "(XCATHANDLE:0x%x, XLOCATOR_EVENT:[-] XTIME:[time:%d])",
		cat_handle, pEventTime->time);


    stat = XCATALOG_FindByRefAll (cat_handle, pEventRef, pEventTime, pNumItemsFound, progHandleArray);

    /* free all the progs handles, ignore errors */
    for (i=0; i < *pNumItemsFound ; i++) {
        handle_stat = XCATALOG_FreeProgramHandle(cat_handle, progHandleArray[i]);
        if (handle_stat!=X_OK && stat==X_OK)
            stat = handle_stat;
    }

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XULONG*:%d)", stat, *pNumItemsFound);

    return stat;
}

/*============================================================================*/
PUBFUNC XSTATUS CATALOG_IsFileNameInCatalog(_in_ XCATHANDLE cat_handle,
                                            _in_ XPROGRAM_ID prog_id,
                                            _in_ XUCHAR * FileName,
                                            _out_ XBOOL * b_isFileInUse)
{
    XDEBUG_DEFINE_FUNC(CATALOG_IsFileNameInCatalog)

    XSTATUS			stat = X_OK;
    XSTATUS			handle_stat = X_ERROR;
	XSTATUS			cat_lock_stat=X_ERROR;
	XPROGHANDLE	item_prog_handle;
	XPROGRAM_ID		item_prog_id=XPROGRAM_ID_ILLEGAL;
	XULONG 			catalog_size=0;
	int				i =0;
	XLONG			File_Diff=0;
	XBOOL			is_strategy_record = XFALSE;
	XEVENT_STATUS	event_status=E_XEVENT_STAT_ILLEGAL;/*program status*/
    XBOOL           is_review_buffer = XFALSE;
    XUCHAR			item_file_name[XFILE_NAME_MAX_LEN];

	*b_isFileInUse=XFALSE;

	XDEBUG_APIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGRAM_ID:%d, XUCHAR*:%s)",
		cat_handle, prog_id, FileName);

	if (stat==X_OK)
        cat_lock_stat=XCATALOG_Lock (cat_handle);
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
		stat=cat_lock_stat;

	if (stat == X_OK)
	    stat = XCATALOG_GetNumItems (cat_handle, (XULONG*)&catalog_size);


	if (stat == X_OK){	/*  search for next RB event */
		for ( i = 0 ; i < catalog_size && *b_isFileInUse==XFALSE ; i++ ) {
            handle_stat = XCATALOG_GetItem (cat_handle, &item_prog_handle, i);
			stat = handle_stat;

			if(stat == X_OK){
				stat = XCATALOG_GetPropBool (cat_handle,item_prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &is_strategy_record);
			}

			if (stat == X_OK && prog_id != XPROGRAM_ID_ILLEGAL)
                stat=XCATALOG_GetProgramId (cat_handle,item_prog_handle,&item_prog_id);
			if (stat == X_OK && (is_strategy_record == XTRUE )&& (prog_id==XPROGRAM_ID_ILLEGAL || prog_id!=item_prog_id)){
                stat=XCATALOG_GetPropNumber (cat_handle,item_prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);

				if (stat == X_OK)
                stat=XCATALOG_GetPropString (cat_handle,item_prog_handle,E_XCATALOG_PROP_FILE_NAME,item_file_name);

				File_Diff=strcmp((const char *)item_file_name,(const char *)FileName);


				if(stat == X_OK)
					stat = XCATALOG_GetPropBool (cat_handle,item_prog_handle,E_XCATALOG_PROP_REVIEW_BUFFER,&is_review_buffer);

				if ((stat == X_OK) && (File_Diff == 0) && ((event_status != E_XEVENT_STAT_FAILED_RECORDING) || (is_review_buffer))){
						*b_isFileInUse=XTRUE;
				}
			}

			if (handle_stat == X_OK)
                handle_stat = XCATALOG_FreeProgramHandle (cat_handle, item_prog_handle);
			if ((handle_stat != X_OK) && (stat == X_OK))
				stat = handle_stat;
		}
	}

	if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
		stat=cat_lock_stat;

	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d, XBOOL*:%d)", stat, *b_isFileInUse);

    return CATALOG_DEBUG_RETURN (stat);
}

/*============================================================================*/
PUBFUNC XSTATUS CATALOG_IsFileNameInViewedCatalog(_in_ XCATHANDLE cat_handle,
                                                  _in_ XPROGRAM_ID prog_id,
                                                  _in_ XUCHAR * FileName,
                                                  _out_ XBOOL * b_isFileInUse)
{
    XDEBUG_DEFINE_FUNC(CATALOG_IsFileNameInViewedCatalog)

    XSTATUS			stat = X_OK;
    XSTATUS			handle_stat = X_ERROR;
	XSTATUS			cat_lock_stat=X_ERROR;
	XPROGHANDLE	item_prog_handle;
	XPROGRAM_ID		item_prog_id=XPROGRAM_ID_ILLEGAL;
	XULONG 			catalog_size=0;
	int				i =0;
	XLONG			File_Diff=0;
	XUCHAR			item_file_name[XFILE_NAME_MAX_LEN];
	XBOOL			is_strategy_record = XFALSE;
	XEVENT_STATUS	event_status=E_XEVENT_STAT_ILLEGAL;/*program status*/
    XBOOL   is_hide=XFALSE;
	XBOOL	is_disappeared=XFALSE;

	*b_isFileInUse=XFALSE;

	XDEBUG_APIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGRAM_ID:%d, XUCHAR*:%s)",
		cat_handle, prog_id, FileName);

	if (stat==X_OK)
        cat_lock_stat=XCATALOG_Lock (cat_handle);
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
		stat=cat_lock_stat;

	if (stat == X_OK)
	    stat = XCATALOG_GetNumItems (cat_handle, (XULONG*)&catalog_size);


	if (stat == X_OK){	/*  search for next RB event */
		for ( i = 0 ; i < catalog_size && *b_isFileInUse==XFALSE ; i++ ) {
            handle_stat = XCATALOG_GetItem (cat_handle, &item_prog_handle, i);
			stat = handle_stat;

			if(stat == X_OK){
				stat = XCATALOG_GetPropBool (cat_handle,item_prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &is_strategy_record);
			}

			if (stat == X_OK && prog_id != XPROGRAM_ID_ILLEGAL)
                stat=XCATALOG_GetProgramId (cat_handle,item_prog_handle,&item_prog_id);

            if (stat == X_OK)
				stat=CATALOG_IsHiddenItem (cat_handle,item_prog_handle,&is_hide);

            if (stat == X_OK)
				stat=CATALOG_IsDisappearedItem (cat_handle,item_prog_handle,&is_disappeared);


            if (stat == X_OK && (is_strategy_record == XTRUE) && (prog_id==XPROGRAM_ID_ILLEGAL || prog_id!=item_prog_id)
                && (is_hide==XFALSE) && (is_disappeared==XFALSE)) {

                stat=XCATALOG_GetPropNumber (cat_handle,item_prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);

				if (stat == X_OK)
                stat=XCATALOG_GetPropString (cat_handle,item_prog_handle,E_XCATALOG_PROP_FILE_NAME,item_file_name);

				File_Diff=strcmp((const char *)item_file_name,(const char *)FileName);

				if (stat == X_OK && File_Diff==0 && event_status!=E_XEVENT_STAT_FAILED_RECORDING){
						*b_isFileInUse=XTRUE;
				}
			}

			if (handle_stat == X_OK)
                handle_stat = XCATALOG_FreeProgramHandle (cat_handle, item_prog_handle);
			if ((handle_stat != X_OK) && (stat == X_OK))
				stat = handle_stat;
		}
	}

	if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
		stat=cat_lock_stat;

	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d, XBOOL*:%d)", stat, *b_isFileInUse);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================================
                  PRIVATE FUNCTIONS
===========================================================================================*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_CheckStringMatch(char * string,
									   char * match_string,
									   XULONG flags,
									   XCATALOG_STRING_SEARCH_RESULT *match)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_CheckStringMatch)

    int i;
    char search_string[XTVSER_CONFIG_MAX_SYNOPSIS_SIZE];
    int string_start;
    int string_len, match_string_len;
    int compare = 0;

	*match = E_XCATALOG_STRING_SEARCH_RESULT_NO_MATCH;

    /* check if the match-string is not empty. An empty string is a substring match*/
    match_string_len = strlen(match_string);
	if (match_string_len == 0) {
		*match = E_XCATALOG_STRING_SEARCH_RESULT_SUBSTRING_MATCH;
        return X_OK;
	}

	if (flags & F_XCATALOG_SUBSTRING_SEARCH_EMPHASIZE_CHAR)
	{
		/* limit the search to the area marked by emphasize chars
		We need to check the end boundaries of the string and ignore them
		This function works on strings which include '/0' therefore length = strlen(string)+1*/
		APPFUNC_GetDvbSortSubStringBoundaries((XUCHAR*)string, strlen(string)+1, &string_start, &string_len);
	}
	else {
        string_start = 0;
		string_len = strlen(string);
	}

	/* check that the string is not empty .If string is empty - no match */
	if (string_len == 0) {
		*match = E_XCATALOG_STRING_SEARCH_RESULT_NO_MATCH;
        return X_OK;
	}

	strncpy(search_string,&(string[string_start]),string_len);
	search_string[string_len] = '\0';

    /* check if we need a case-sensitive match */
    if (! (flags & F_XCATALOG_SUBSTRING_SEARCH_MATCH_CASE)) {
        /* convert part of the string to uppercase for comparing -
		assume match-string is in uppercase */
        for (i = 0; i < string_len; i ++)
            if (islower(search_string[i]))
                search_string[i] = toupper(search_string[i]);
    }

    /* check if substring needs to match the string start */
    if (flags & F_XCATALOG_SUBSTRING_SEARCH_MATCH_START) {

		compare = strncmp(search_string, match_string, match_string_len);
		/* Search for the closest string is relevant only if:
		 1. This is MATCH_START search.
		 2. The view is sorted alphabetically ascending acording prop_num.
		 3. This implementation suit a serial search and not a binary search. */
		if (compare > 0) {
			*match = E_XCATALOG_STRING_SEARCH_RESULT_NEXT_MATCH;
				return X_OK;
		} else if (compare == 0) {
			*match = E_XCATALOG_STRING_SEARCH_RESULT_SUBSTRING_MATCH;
				return X_OK;
		}
    }

    else /* the sub string can be anywhere in the property */
    {
        if (strstr(search_string, match_string) != NULL)
            *match = E_XCATALOG_STRING_SEARCH_RESULT_SUBSTRING_MATCH;
            return X_OK;
    }
	*match = E_XCATALOG_STRING_SEARCH_RESULT_NO_MATCH;
    return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_isProgEventRefMatchLocator(
        _in_  XCATHANDLE		cat_handle,
        _in_  XPROGHANDLE		prog_handle,
        _in_  XLOCATOR_EVENT	*locatorEventToFind,
        _in_  XTIME				*locatorTime,
        _out_ XBOOL				*isSame,
        _out_ XBOOL				*isMatch)

/*!<
  \Description: checks if program event locator is same to the locator given
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_isProgEventRefMatchLocator)

    XSTATUS stat = X_OK;
    XBOOL isManRec = XFALSE;
    XTIME currentTime = XTIME_NULL;
    XTIME eventStartTime = XTIME_NULL;
    XDURATION eventDuration = XDURATION_NULL;
    XULONG diff = 0;
    XLOCATOR_EVENT progEventRef;
	XBOOL  is_time_available = XFALSE;

    *isMatch = XFALSE;

    stat = CATALOG_GetEventRef(cat_handle, prog_handle, &progEventRef);

    if (stat == X_OK) {
        stat = XMW_LOCATOR_EVENT_IsSame(&progEventRef, locatorEventToFind, isSame);
	}

    if ((stat==X_OK) && (*isSame == XTRUE)) {
        /* check if its a manual record */
        stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_MANUAL_RECORD, &isManRec);
		*isMatch = (isManRec == XFALSE) ? XTRUE : XFALSE;
    }

    if ((stat==X_OK) && (*isMatch==XTRUE) && (locatorTime != XNULL)) {
        /* check event time match locator time */
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
            E_XCATALOG_PROP_START_TIME, (XULONG*)&(eventStartTime.time));

        /* we cant use TDATE_Diff here because the max returned value from it is limited to 15 days in minutes */
        /* so we compare the seconds diff. */
        if (TDATE_Compare(eventStartTime, *locatorTime) > 0)
            diff = eventStartTime.time - (*locatorTime).time;
        else
            diff = (*locatorTime).time - eventStartTime.time;

        *isMatch = (diff <= EVENT_TIME_RANGE_IN_SEC) ? XTRUE : XFALSE;

        /*  SKY says that an event ref which has passed may be used again (e.g. for a */
        /*  unexpected previously unscheduled event) even within the EVENT_TIME_RANGE_IN_SEC. */
		/*  This results in an exception. If the found record is in the past then we */
		/*  only match if it's at the same time exactly. */

		/*  test for the exception */
        if ((stat == X_OK) && *isMatch == XTRUE) {
            stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
                E_XCATALOG_PROP_DURATION, (XULONG*)&(eventDuration));
            if (stat == X_OK) {
				stat = XUTIL_IsTimeAvailable (&is_time_available);
			}
			if ((stat == X_OK) && (is_time_available == XTRUE)) {
                stat=TDATE_GetCurrent(&currentTime);
            }
            if (stat==X_OK) {
				/* if there is no time in the system or the event is past - use exact event time */
                if ((is_time_available == XFALSE) ||
					(TDATE_Diff(TDATE_Add(eventStartTime, eventDuration), currentTime) < ((-1)*MAX_EIT_LATE_DURATION))) /* past event */
                    *isMatch = (eventStartTime.time == locatorTime->time) ? XTRUE:XFALSE;
            }
        }
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_GetSortedByIDHandle (XCATHANDLE *cat_handle _out_)
{
    XDEBUG_DEFINE_FUNC(CATALOG_GetSortedByIDHandle)
    XSTATUS stat = X_OK;

    if (Sorted_by_id_catalog_handle != XCATHANDLE_ILLEGAL)
	{
        *cat_handle = Sorted_by_id_catalog_handle;
    }
    else
	{
        stat = E_CATALOG_NULL_POINTER;
    }
    return CATALOG_DEBUG_RETURN (stat);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_GetSortedByLocatorHandle (XCATHANDLE *cat_handle _out_)
{
    XDEBUG_DEFINE_FUNC(CATALOG_GetSortedByLocatorHandle)
    XSTATUS stat = X_OK;

    if (Sorted_by_locator_catalog_handle != XCATHANDLE_ILLEGAL)
	{
        *cat_handle = Sorted_by_locator_catalog_handle;
    }
    else
	{
        stat = E_CATALOG_NULL_POINTER;
    }
    return CATALOG_DEBUG_RETURN (stat);
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS CATALOG_GetSortedByFileNameHandle (XCATHANDLE *cat_handle _out_)
{
    XDEBUG_DEFINE_FUNC(CATALOG_GetSortedByFileNameHandle)
    XSTATUS stat = X_OK;

    if (Sorted_by_file_name_catalog_handle != XCATHANDLE_ILLEGAL)
	{
        *cat_handle = Sorted_by_file_name_catalog_handle;
    }
    else
	{
        stat = E_CATALOG_NULL_POINTER;
    }
    return CATALOG_DEBUG_RETURN (stat);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_GetSortedByPpvmanIDHandle (XCATHANDLE *cat_handle _out_)
{
    XDEBUG_DEFINE_FUNC(CATALOG_GetSortedByIDHandle)
    XSTATUS stat = X_OK;

    if (Sorted_by_ppvman_id_catalog_handle != XCATHANDLE_ILLEGAL)
    {
        *cat_handle = Sorted_by_ppvman_id_catalog_handle;
    }
    else
    {
        stat = E_CATALOG_NULL_POINTER;
    }
    return CATALOG_DEBUG_RETURN (stat);
}

#ifdef XTVSER_DAI_BDL_DELIVERY
PRVFUNC XSTATUS CATALOG_GetSortedByUpidHandle (XCATHANDLE *cat_handle _out_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_GetSortedByUpidHandle)
    XSTATUS stat = X_OK;

    if (Sorted_by_upid_catalog_handle != XCATHANDLE_ILLEGAL) {
        *cat_handle = Sorted_by_upid_catalog_handle;
    }
    else
    {
        stat = E_CATALOG_NULL_POINTER;
    }
    return CATALOG_DEBUG_RETURN (stat);

}
#endif
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCATALOG_CompareLocators(XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle,
										 XUCHAR* pEventRef,
										 XLONG* pAnswer)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_CompareLocators)
	XSTATUS stat = X_OK;
	XLOCATOR_EVENT search_event_ref;

	stat = CATALOG_GetEventRef(cat_handle, prog_handle, &search_event_ref);

	if(stat == X_OK)
	{
		stat = XMW_LOCATOR_EVENT_Compare(&search_event_ref, (XLOCATOR_EVENT*)pEventRef, pAnswer);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCATALOG_EqualLocators(XCATHANDLE cat_handle,
									   XPROGHANDLE prog_handle,
									   XUCHAR* pEventRef,
									   XBOOL* pIsSame)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_EqualLocators)
	XSTATUS stat = X_OK;
	XLOCATOR_EVENT search_event_ref;

	*pIsSame = XFALSE;

	stat = CATALOG_GetEventRef(cat_handle, prog_handle, &search_event_ref);

	if(stat == X_OK)
	{
		stat = XMW_LOCATOR_EVENT_IsSame(&search_event_ref, (XLOCATOR_EVENT*)pEventRef, pIsSame);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCATALOG_CompareFileNames(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle,
										  XUCHAR* pFileName,
										  XLONG* pAnswer)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_CompareFileNames)
	XSTATUS stat = X_OK;
	XUCHAR pSearchFileName[XFILE_NAME_MAX_LEN];

	stat = CATALOG_GetProgramFileName(cat_handle, prog_handle, pSearchFileName);

	if(stat == X_OK)
	{
		*pAnswer = strncmp((const char*)pSearchFileName, (const char*)pFileName, XFILE_NAME_MAX_LEN);
	}
	else if (stat == XCATALOG_ERR_FILE_DOESNT_EXIST)
	{
		stat = X_OK;
		*pAnswer = -1;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCATALOG_EqualFileNames(XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										XUCHAR* pFileName,
										XBOOL* pIsSame)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_EqualFileNames)
	XSTATUS stat = X_OK;
	XUCHAR pSearchFileName[XFILE_NAME_MAX_LEN];

	*pIsSame = XFALSE;

	stat = CATALOG_GetProgramFileName(cat_handle, prog_handle, pSearchFileName);

	if((stat == X_OK) && (strncmp((const char*)pSearchFileName, (const char*)pFileName, XFILE_NAME_MAX_LEN) == 0))
	{
		*pIsSame = XTRUE;
	}
	else if (stat == XCATALOG_ERR_FILE_DOESNT_EXIST)
	{
		/* not the same, due to empty file name */
		stat = X_OK;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCATALOG_EqualPPVID(XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										XPPVMAN_ID ppvman_id,
										XBOOL* pIsSame)
{
       XDEBUG_DEFINE_FUNC(XCATALOG_EqualFileNames)
	XSTATUS stat = X_OK;
	XPPVMAN_ID	search_ppvid = 0;


	*pIsSame = XFALSE;

	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
		E_XCATALOG_PROP_PPVMAN_ID, (XULONG *) &search_ppvid);

	if((stat == X_OK) && (search_ppvid== ppvman_id))
	{
		*pIsSame = XTRUE;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCATALOG_FindByConditionFirst(XCATHANDLE cat_handle,
											  XUCHAR* pSearchKey,
											  TCompareFunc pCompareFunc,
											  TEqualFunc pEqualFunc,
											  XULONG* pItemPos)
/*!<
  \Description: The function returns the first item in the given sorted catalog,
				which matches supplied serch criterias.
  \Parameters:
  \Returns: X_OK if the program is found, XCATALOG_WARN_DIDNT_FIND_BY_ID otherwise.
\*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC(XCATALOG_FindByConditionFirst)

	XLONG		i = 0; /* have to be signed due to loop, in which it can reach -1 */
	XULONG nNumItems = 0;
	XULONG nLBoundary = 0;
	XULONG nHBoundary = 0;
	XULONG nProbe = 0;
	XULONG nProbePos = 0;
	XBOOL		isSame = XFALSE;
	XSTATUS		stat = X_OK;
	XLONG		nAnswer = 0;
	XPROGHANDLE prog_handle_search= XPROGHANDLE_ILLEGAL;
	XBOOL bFound = XFALSE;


	stat = XCATALOG_GetNumItems(cat_handle, &nNumItems);

	if(stat == X_OK)
	{
		nHBoundary = nNumItems+1;
		nProbe = (nHBoundary-nLBoundary)/2;

		while ((nProbe != 0) && (stat == X_OK) && (bFound == XFALSE))
		{
			nProbePos = nLBoundary+nProbe-1;
			stat = XCATALOG_GetItem(cat_handle, &prog_handle_search, nProbePos);

			if(stat == X_OK)
			{
				stat = pCompareFunc(cat_handle, prog_handle_search, pSearchKey, &nAnswer);
			}

			if(stat == X_OK)
			{
				if(nAnswer == 0)
				{
					isSame = XTRUE;
					for(i=(XLONG)(nProbePos)-1; (i>=0) && (stat == X_OK) && (isSame == XTRUE); i--)
					{
						stat = XCATALOG_GetItem(cat_handle, &prog_handle_search, i);

						if(stat == X_OK)
						{
							stat = pEqualFunc(cat_handle, prog_handle_search, pSearchKey, &isSame);
						}

						if((stat == X_OK)&&(isSame == XTRUE))
						{
							nProbePos = i;
						}
					}
					bFound = XTRUE;
				}
				else if(nAnswer < 0)
				{
					nLBoundary = nLBoundary+nProbe;
				}
				else
				{
					nHBoundary = nLBoundary+nProbe;
				}

				if(bFound == XFALSE)
				{
					nProbe = (nHBoundary-nLBoundary)/2;
				}
			}
		}
	}

	if(bFound == XFALSE)
	{
		stat = XCATALOG_WARN_DIDNT_FIND_BY_ID;
		*pItemPos = nNumItems+1;
	}
	else
	{
		*pItemPos = nProbePos;
	}

	return stat;
}


PUBFUNC XSTATUS XCATALOG_FindAllTranscodeBookings(
                  _in_  XCATHANDLE     cat_handle,
                _in_  XPROGHANDLE Src_prog_handle,
                _out_ int            *pNum_items_found,
                   _out_ XPROGHANDLE    *pProg_handle  )
{


	XTRANSCODE_PROGRAM_ID_LIST src_prog_id;
 	XDATA src_data_id;
	XUSHORT i =0;
	XSTATUS stat = X_OK;
	XPROGHANDLE    transProg_handle;
	filterFUNC filter= XNULL;
    sortFUNC sort= XNULL;
	/*Get the src program handle by using XCATALOG find by id
	  Find the profile  and transcode program ids from the list*/

	/*check if the source is already booked for the profile id, If so, return already booked status*/
	*pNum_items_found =0;


	for(i =0;i<XCATALOG_MAX_TRANS_PROFILE_IDS ;i++)
		src_prog_id.TransProgramId[i] =XPROGRAM_ID_ILLEGAL;


	src_data_id.data = (XUCHAR*)&src_prog_id;
	src_data_id.length = sizeof(src_prog_id);

	if(stat == X_OK)
		stat = XCATALOG_GetPropData(cat_handle,Src_prog_handle,E_XCATALOG_PROP_TRANSCODE_PROG_IDS,&src_data_id);

	if (stat == X_OK)
	{
		stat = CATALOG_GetFilterSort(cat_handle, &filter,&sort);
	}

	for(i =0;i<XCATALOG_MAX_TRANS_PROFILE_IDS ;i++)
	{
		if ((stat == X_OK) && (src_prog_id.TransProgramId[i]!= XPROGRAM_ID_ILLEGAL))
		{

			stat =  XCATALOG_FindById(cat_handle,&transProg_handle,src_prog_id.TransProgramId[i]);
			if (stat == X_OK)
			{


				if ((filter == NULL) || (filter(cat_handle, transProg_handle) == XTRUE))

				{

					if (*pNum_items_found >= XCATALOG_MAX_TRANS_PROFILE_IDS) {
						break;
					}
					pProg_handle[*pNum_items_found]=transProg_handle;
					(*pNum_items_found)++;

				}

			}

		}
	}

	if (stat != X_OK)
	{
		for (i = 0 ; i < (XULONG)(*pNum_items_found) ; i++)
		{
			pProg_handle[i] = XPROGHANDLE_ILLEGAL;
		}
		*pNum_items_found = 0;
		stat = X_OK;
	}

	/* put XPROGHANDLE_ILLEGAL in the array elements that do not contain a valid program handle */
	for (i = (XULONG)(*pNum_items_found); i<XCATALOG_MAX_TRANS_PROFILE_IDS ; i++) {
		pProg_handle[i] = XPROGHANDLE_ILLEGAL;
	}

	return stat;
}


#ifdef XTVSER_DAI_BDL_DELIVERY
PUBFUNC XSTATUS XCATALOG_FindByUpid(XCATHANDLE cat_handle,
                                  XPROGHANDLE *prog_handle,
                                  XULONG upid)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_FindByUpid)

        XSTATUS stat = X_OK; /*function status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XULONG nNumItems = 0;
    XULONG nLBoundary = 0;
    XULONG nHBoundary = 0;
    XULONG nProbe = 0;
    XULONG nProbePos = 0;
    XPROGHANDLE prog_handle_search = XPROGHANDLE_ILLEGAL;
    XULONG ucrid = 0;
    XBOOL bFound = XFALSE;
    XCATHANDLE sorted_catalog = XCATHANDLE_ILLEGAL;
    filterFUNC filter;
    sortFUNC sort;

    stat = PSC_GetFatalError();

    if(stat == X_OK)
    {
        stat = CATALOG_GetSortedByUpidHandle(&sorted_catalog);
    }

    if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
        stat = E_CATALOG_NULL_POINTER;
    }

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (sorted_catalog);
        stat = cat_lock_stat;
    }

    *prog_handle = XPROGHANDLE_ILLEGAL;

    if (stat ==X_OK)
    {
        stat = XCATALOG_GetNumItems(sorted_catalog, &nNumItems);
    }

    if(stat == X_OK)
    {
        nHBoundary = nNumItems+1;
        nProbe = (nHBoundary-nLBoundary)/2;

        while ((nProbe != 0) && (stat == X_OK) && (bFound == XFALSE))
        {
            nProbePos = nLBoundary+nProbe-1;
            stat = XCATALOG_GetItem(sorted_catalog, &prog_handle_search, nProbePos);

            if(stat == X_OK)
            {
                stat = XCATALOG_GetPropNumber (sorted_catalog, prog_handle_search,
                        E_XCATALOG_PROP_UCRID, (XULONG *) &ucrid);
            }

            if(stat == X_OK)
            {
                if(ucrid == upid)
                {
                    bFound = XTRUE;
                    *prog_handle = prog_handle_search;
                }
                else if(ucrid < upid)
                {
                    nLBoundary = nLBoundary+nProbe;
                }
                else
                {
                    nHBoundary = nLBoundary+nProbe;
                }

                if(bFound == XFALSE)
                {
                    nProbe = (nHBoundary-nLBoundary)/2;
                }
            }
        }
    }

    if(bFound == XFALSE)
    {
        stat = XCATALOG_WARN_DIDNT_FIND_BY_ID;
    }
    else
    {
        stat = CATALOG_GetFilterSort(cat_handle, &filter,&sort);
    }

    /* check if the found program in the filter of the given catalog view */
    if((stat == X_OK) && (filter != NULL))
    {
        if(filter(cat_handle, *prog_handle) == XFALSE)
        {
            stat = XCATALOG_WARN_DIDNT_FIND_BY_ID;
            *prog_handle = XPROGHANDLE_ILLEGAL;
        }
    }

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (sorted_catalog);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /*debug*/
    XDEBUG_HIGH_REPORT_3(0u,"stat:0x%x,cat handle:0x%x,prog_handle:%d\n", stat,
            cat_handle, *prog_handle);

    /*end debug*/
    return CATALOG_DEBUG_RETURN (stat);

}

#endif
/* EOF */

