
#include <ctype.h>


/* project include files */
#include "xdebug_ng.h" 

#include "pscser_common.h"

#include "transcode_db.h"
#include "transcode.h"
#include "xutils.h"
//#include "view.h"

XDEBUG_DEFINE_VAR(VIEW)
XDEBUG_DEFINE_FILE(__FILE__, CTLG)


/* Storing client handle for each open catalog. */

typedef struct _TRANSCODEVIEW_ENTRY_
{
    TRANSCODEHANDLE TransHandle;
    XCLIENT_ID clientID;
	XUCHAR TransName [ TRANSCODE_MAX_NAME_SIZE ];
}
TRANSCODEVIEW_ENTRY;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define TRANSCPDE_ILLEGAL_INDEX -1
/*****************************************************************************\
  \Variables
\*****************************************************************************/

static TRANSCODEVIEW_ENTRY OpenCatalogs[MAX_OPEN_TRANSCODEVIEWS];

XBOOL TRANSCODE_indexes[MAX_OPEN_TRANSCODEVIEWS];

extern TRANSCODE_DBCLIENT Trans_TransDb_Client;


PRVFUNC XSTATUS TRANSCODE_storeNewCatalog(TRANSCODEHANDLE Trans_handle _in_,
										_in_ const XUCHAR *cat_name);
PRVFUNC XSTATUS TRANSCODE_VIEW_GetMaxIndex(XUSHORT* indx);
PRVFUNC XSTATUS TRANSCODE_VIEW_SetIndex(XUSHORT indx,XBOOL val);

PRVFUNC XSTATUS TRANSCODE_CleanFilterSort (TRANSCODEHANDLE Trans_handle,
										 XBOOL b_filter,
										 XBOOL b_sort);

PRVFUNC XSTATUS TRANSCODE_findCatalogIndex(TRANSCODEHANDLE Trans_handle _in_, XLONG *indx _out_);

PRVFUNC XSTATUS TRANSCODE_freeClosedCatalog(TRANSCODEHANDLE Trans_handle _in_);

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_Open ( _in_out_ TRANSCODEHANDLE *pTrans_handle, _in_ const XUCHAR *Trans_name)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_Open)

	XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_1(0u, "(XUCHAR*:%s)", Trans_name);

	stat = PSC_GetFatalError();

	if (stat == X_OK) {
        stat = TRANSCODEOpenInternal (pTrans_handle, XNULL, XNULL, Trans_name);
	}

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, TRANSCODEHANDLE*:0x%x)", stat, *pTrans_handle);

	return  (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODEOpenInternal ( _out_ TRANSCODEHANDLE *Trans_handle,
									  	_in_ filterFUNC filter,
									  	_in_ sortFUNC sort,
										_in_ const XUCHAR *cat_name)
{
    XDEBUG_DEFINE_FUNC(TRANSCODEOpenInternal)

    XSTATUS stat = X_OK, open_stat = X_ERROR, Trans_lock_stat = X_ERROR; /*function status*/
    XULONG num = 0; /*debug*/
    XUSHORT indx = TRANSCPDE_ILLEGAL_INDEX;

    /*lock catalog*/
    if (stat == X_OK) {
        Trans_lock_stat = TRANSCODE_Lock ();
        stat = Trans_lock_stat;
    }

    /* Open a new XINFO cursor using the catalog xinfo client */
    if (stat == X_OK) {
        open_stat = TRANSCODE_CursorAdd( Trans_handle);
    }
    if ((stat == X_OK) && (open_stat != X_OK)) {
        stat = open_stat;
    }

   // if ((stat == X_OK) && (sort == XNULL)) {
   //     stat = TRANSCODE_GetSortByType(E_XSORT_TIME, &sort);
   // }

    if (stat == X_OK) {
        stat = TRANSCODE_storeNewCatalog(*Trans_handle, cat_name);
    }

    if (stat == X_OK) {
		stat = TRANSCODE_VIEW_GetMaxIndex(&indx);
	}

    if (stat == X_OK) {
        stat = TRANSCODE_DB_SetIndex (*Trans_handle, indx);
    }
    if (stat == X_OK) {
        stat = TRANSCODE_VIEW_SetIndex(indx,XTRUE);
    }

	/* call xinfo function directly to enable calling with XNULL parameter */
  //  if (stat == X_OK) {
   // 	stat = TRANSCODE_DB_Filter_Sort ( *Trans_handle, XNULL, XNULL);
//	}
   // if ((stat == X_OK) && ((filter != XNULL) || (sort != XNULL)))
       if(stat == X_OK)
        stat = TRANSCODE_DB_Filter_Sort (*Trans_handle, filter, sort);
    /*debug*/
    if (stat == X_OK) {
        TRANSCODE_GetNumItems (*Trans_handle, &num);
    }
    XDEBUG_HIGH_REPORT_3(0u,"QC:Catalog Opened:chandle: 0x%x, status: 0x%x, size:%d\n", *Trans_handle, stat, num);

	/* If there was an error after opening the catalog. */
    if ((stat != X_OK) && (open_stat == X_OK)) {
        TRANSCODE_Close(*Trans_handle);
        *Trans_handle = XTRANSCODEHANDLE_ILLEGAL;
    }

    /*unlock catalog*/
    if (Trans_lock_stat == X_OK)
        Trans_lock_stat = TRANSCODE_UnLock ();
    if ((Trans_lock_stat != X_OK) && (stat == X_OK))
        stat = Trans_lock_stat;

    return  (stat);
}

PUBFUNC XSTATUS TRANSCODE_GetSortByType(TRANSCODE_SORT_FUNC_TYPE sort_type,
									  sortFUNC *sort)
{

	return 0;
}
PUBFUNC XSTATUS TRANSCODE_GetFilterByType(TRANSCODE_FILTER_FUNC_TYPE filter_type,
										filterFUNC *filter)
{
	return 0;
}


PUBFUNC XSTATUS TRANSCODE_GetTypeByFilter(filterFUNC filter_func,TRANSCODE_FILTER_FUNC_TYPE* filter_type)
{
	return 0;
}


PUBFUNC XSTATUS TRANSCODE_GetTypeBySort(sortFUNC sort_func,TRANSCODE_SORT_FUNC_TYPE* sort_type)
{
	return 0;

}

/*===========================================================================*/
PRVFUNC XSTATUS TRANSCODE_storeNewCatalog(TRANSCODEHANDLE Trans_handle _in_,
										_in_ const XUCHAR *cat_name)
{

    XDEBUG_DEFINE_FUNC(TRANSCODE_storeNewCatalog)

    XLONG indx = -1;
    XSTATUS stat = X_OK;
    XCLIENT_ID defaultClient = XCLIENT_ILLEGAL_ID;
    XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock*/

    if (stat == X_OK) {
        Trans_lock_stat = TRANSCODE_Lock ();
        stat = Trans_lock_stat;
    }

    if (stat == X_OK)
	{
		stat = XCLIENT_FindByName((XUCHAR*)(XCLIENT_DEFAULT_CLIENT_NAME), &defaultClient);

    }

    if (stat == X_OK) 
	{
		
        for (indx = 0; indx < MAX_OPEN_TRANSCODEVIEWS;indx++) 
		{
            if (OpenCatalogs[indx].TransHandle == XTRANSCODEHANDLE_ILLEGAL)
			{
                OpenCatalogs[indx].clientID = defaultClient;
                OpenCatalogs[indx].TransHandle = Trans_handle;
				strncpy((char *)OpenCatalogs[indx].TransName, (char *)cat_name,  TRANSCODE_MAX_NAME_SIZE );
				OpenCatalogs[indx].TransName[ TRANSCODE_MAX_NAME_SIZE - 1] = 0;
    			XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG, 
     				"Registering new catalog. handle: 0x%x, index=%d, name:%s", Trans_handle, indx, cat_name );  
                break;
            }
        }
    }
	//TRANSCODE_VIEW_ResetFilterInfo(Trans_handle);
	
	/* this assert intends to alert when approaching MAX_OPEN_TRANSCODEVIEWS number */
	XDEBUG_ASSERT(indx < (MAX_OPEN_TRANSCODEVIEWS-5));

    if (indx >= MAX_OPEN_TRANSCODEVIEWS) {
        XDEBUG_ERROR_0(0u,"reached enf\n");
    }
    /*unlock catalog*/
    if (Trans_lock_stat == X_OK)
        Trans_lock_stat = TRANSCODE_UnLock ();
    if ((Trans_lock_stat != X_OK) && (stat == X_OK))
        stat = Trans_lock_stat;

    if ((indx >= MAX_OPEN_TRANSCODEVIEWS) && (stat == X_OK)) {
        stat = X_ERROR;
    }

    return stat;
}
/*===========================================================================*/
PRVFUNC XSTATUS TRANSCODE_VIEW_GetMaxIndex(XUSHORT* indx)
{
	int i;
	XSTATUS stat = X_OK;
	
    for (i = 0; i < MAX_OPEN_TRANSCODEVIEWS; i++) {
       	if (TRANSCODE_indexes[i] == XFALSE) {
           	*indx = i;
           	break;
       	}
    }
	
    if (i >= MAX_OPEN_TRANSCODEVIEWS) {
       	stat = X_ERROR;
    }
		
	return stat;
}
/*===========================================================================*/
PRVFUNC XSTATUS TRANSCODE_VIEW_SetIndex(XUSHORT indx,XBOOL val)
{

	TRANSCODE_indexes[indx] = val;

	return XSTATUS_OK;
}




PUBFUNC XSTATUS TRANSCODE_Close (TRANSCODEHANDLE Trans_handle)
{

    XDEBUG_DEFINE_FUNC(TRANSCODE_Close)

    XSTATUS stat = X_OK; /*function status*/
    XSTATUS Trans_lock_stat = X_ERROR;
    XUSHORT indx = TRANSCPDE_ILLEGAL_INDEX;

	XDEBUG_EAPIENTER_1(0u, "(XCATHANDLE:%d)", Trans_handle);

	stat = PSC_GetFatalError();

    /*lock catalog*/
    if (stat == X_OK) {
        Trans_lock_stat = TRANSCODE_Lock ();
        stat = Trans_lock_stat;
    }
    if (stat == X_OK) {
        stat = TRANSCODE_freeClosedCatalog(Trans_handle);
    }

	if (stat == X_OK){
		
		/* Clean filter & sort before closing catalog 
		   - to avoid xdb filter & sort callbacks to closed views */
		if (stat == X_OK) {
			stat = TRANSCODE_CleanFilterSort(Trans_handle, XTRUE, XTRUE);
		}

		if (stat == X_OK) {
			stat = TRANSCODE_DB_GetIndex (Trans_handle, &indx);
		}
		if (stat == X_OK) {
			 TRANSCODE_VIEW_SetIndex(indx,XFALSE);
			stat = TRANSCODE_DB_CursorRemove(Trans_handle);
		}
		
		XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG, 
		 "Closing catalog. handle: 0x%x, index=%d", Trans_handle, indx);	


	}

    /*unlock catalog*/
    if (Trans_lock_stat == X_OK)
        Trans_lock_stat = TRANSCODE_UnLock ();
    if ((Trans_lock_stat != X_OK) && (stat == X_OK))
        stat = Trans_lock_stat;

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return (stat);
}


PRVFUNC XSTATUS TRANSCODE_CleanFilterSort (TRANSCODEHANDLE Trans_handle,
										 XBOOL b_filter,
										 XBOOL b_sort)
{

    XDEBUG_DEFINE_FUNC(TRANSCODE_CleanFilterSort)

    XSTATUS stat = X_OK;
    XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XBOOL:%d, XBOOL:%d)", Trans_handle, b_filter, b_sort);

    if (stat == X_OK) {
        Trans_lock_stat = TRANSCODE_Lock ();
        stat = Trans_lock_stat;
    }

    if (stat == X_OK)
        stat = TRANSCODE_DB_Clean_Filter (Trans_handle, b_filter, b_sort);

    if (Trans_lock_stat == X_OK)
        Trans_lock_stat = TRANSCODE_UnLock ();
    if ((Trans_lock_stat != X_OK) && (stat == X_OK))
        stat = Trans_lock_stat;

    XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return  (stat);
}
/*===========================================================================*/
PRVFUNC XSTATUS TRANSCODE_freeClosedCatalog(TRANSCODEHANDLE Trans_handle _in_)
{

    XDEBUG_DEFINE_FUNC(TRANSCODE_freeClosedCatalog)

    XSTATUS stat = X_OK;
    XLONG indx = -1;
    XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock*/

    /*lock catalog*/
    if (stat == X_OK) {
        Trans_lock_stat = TRANSCODE_Lock ();
        stat = Trans_lock_stat;
    }

    if (stat == X_OK) {
        stat = TRANSCODE_findCatalogIndex(Trans_handle, &indx);
    }

    if (stat == X_OK) {
        OpenCatalogs[indx].TransHandle = XTRANSCODEHANDLE_ILLEGAL;
    }

    /*unlock catalog*/
    if (Trans_lock_stat == X_OK)
        Trans_lock_stat = TRANSCODE_UnLock ();
    if ((Trans_lock_stat != X_OK) && (stat == X_OK))
        stat = Trans_lock_stat;

    return  (stat);
}
/*===========================================================================*/
PRVFUNC XSTATUS TRANSCODE_findCatalogIndex(TRANSCODEHANDLE Trans_handle _in_,
										 XLONG *indx _out_)
{

    XDEBUG_DEFINE_FUNC(TRANSCODE_findCatalogIndex)

    XLONG i = -1;
    XSTATUS stat = X_OK;

    if (stat == X_OK) {
        for ( i = 0; i < MAX_OPEN_TRANSCODEVIEWS;i++) {
            if (OpenCatalogs[i].TransHandle == Trans_handle) {
                break;
            }
        }
    }

    if ((i >= MAX_OPEN_TRANSCODEVIEWS) && (stat == X_OK)) {
        stat = E_TRANSCODE_NO_SUCH_HANDLE  ;
    }

    if (stat == X_OK) {
        *indx = i;
    }

    return  (stat);
}

PUBFUNC XSTATUS TRANSCODE_GetNumItems (_in_ TRANSCODEHANDLE Trans_handle,
                                      _out_ XULONG *num)
{

    XDEBUG_DEFINE_FUNC(TRANSCODE_GetNumItems)

    XSTATUS stat = X_OK;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
	}

    *num = 0;

    if (stat == X_OK)
        stat = TRANSCODE_DB_Get_Num_Items(Trans_handle, num);
    
	XDEBUG_HIGH_REPORT_3(0u,"Trans_handle:%x,num:%d,stat:%d", Trans_handle, *num, stat);
    
	return  (stat);

}



/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_CloseClientCatalogs(XCLIENT_ID clientID _in_)
{

    XDEBUG_DEFINE_FUNC(TRANSCODE_CloseClientCatalogs)

    XLONG i;
    XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_1(0u, "(XCLIENT_ID:%d)", clientID);

    if (stat == X_OK) {
        for ( i = 0; i < MAX_OPEN_TRANSCODEVIEWS;i++) {

            if ((OpenCatalogs[i].TransHandle != XTRANSCODEHANDLE_ILLEGAL) &&
                    (OpenCatalogs[i].clientID == clientID)) {
            	stat = TRANSCODE_Close(OpenCatalogs[i].TransHandle);
            }
        }
    }

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return  (stat);
}



/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_VIEW_Init(void)
{
   int i;
	/* initialize catalog list */
    for (i = 0;i < MAX_OPEN_TRANSCODEVIEWS;i++) {
        OpenCatalogs[i].TransHandle = XTRANSCODEHANDLE_ILLEGAL;
		TRANSCODE_indexes[i] = XFALSE;
    }
	
	return XSTATUS_OK;
}



/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_FilterSortType(TRANSCODEHANDLE Trans_handle,
                                        XFILTER_FUNC_TYPE filter_type,
                                        XSORT_FUNC_TYPE sort_type)
{

    XDEBUG_DEFINE_FUNC(TRANSCODE_FilterSortType)

    filterFUNC filter = XNULL;
    sortFUNC sort = XNULL;
    XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XFILTER_FUNC_TYPE:%d, XSORT_FUNC_TYPE:%d)", Trans_handle, filter_type, sort_type);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
	}
    /*find functions from type*/
    if (stat == X_OK)
        stat = TRANSCODE_GetFilterByType(filter_type, &filter);
    if (stat == X_OK)
        stat = TRANSCODE_GetSortByType(sort_type, &sort);

    if (stat == X_OK)
        stat = TRANSCODE_FilterSort(Trans_handle, filter, sort);

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return  (stat);


}


/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_SetFilterData ( _in_ TRANSCODEHANDLE Trans_handle,
                                      _in_ XULONG data)
{

    XDEBUG_DEFINE_FUNC(TRANSCODE_SetFilterData)

    XSTATUS stat = X_OK;
    XSTATUS Trans_lock_stat = X_ERROR;

	XDEBUG_EAPIENTER_2(0u, "(TRANSCODEHANDLE:%d, XULONG:%d)", Trans_handle, data);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
	}

    if (stat == X_OK) {
        Trans_lock_stat = TRANSCODE_Lock ();
        stat = Trans_lock_stat;
    }

    if (stat == X_OK)
        stat = TRANSCODE_DB_Set_Id (Trans_handle, data);

    if (stat == X_OK) {
        stat = TRANSCODE_FilterSort (Trans_handle, XNULL, XNULL);
    }

    if (Trans_lock_stat == X_OK) {
        Trans_lock_stat = TRANSCODE_UnLock();
    }

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

	return  (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_GetFilterData ( _in_  TRANSCODEHANDLE  Trans_handle,
                                      _out_ XULONG *pData )
{

    XDEBUG_DEFINE_FUNC(TRANSCODE_GetFilterData)

    XSTATUS stat = X_OK;
    XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_EAPIENTER_1(0u, "(TRANSCODEHANDLE:%d)", Trans_handle);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
	}

    /*lock catalog*/
    if (stat == X_OK) {
        Trans_lock_stat = TRANSCODE_Lock ();
        stat = Trans_lock_stat;
    }

    if (stat == X_OK)
        stat = TRANSCODE_DB_Get_Id (Trans_handle, pData);

    /*unlock*/
    if (Trans_lock_stat == X_OK)
        Trans_lock_stat = TRANSCODE_UnLock ();
    if ((Trans_lock_stat != X_OK) && (stat == X_OK))
        stat = Trans_lock_stat;

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XULONG*:%d)", stat, *pData);

	return  (stat);
}
/*===========================================================================*/

PUBFUNC XSTATUS TRANSCODE_FilterSort (TRANSCODEHANDLE Trans_handle,
									filterFUNC filter,
									sortFUNC sort)
{

    XDEBUG_DEFINE_FUNC(TRANSCODE_FilterSort)

    XSTATUS stat = X_OK;
    XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock*/
    filterFUNC old_filter;
    sortFUNC old_sort;

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, filterFUNC:%d, sortFUNC:%d)", Trans_handle, filter, sort);
    /*lock catalog*/
    if (stat == X_OK) {
        Trans_lock_stat = TRANSCODE_Lock ();
        stat = Trans_lock_stat;
    }
    /* get previous filter and sort in case of null parameters */
    if (stat == X_OK) {

        stat = TRANSCODE_GetFilterSort(Trans_handle,
			&old_filter, &old_sort);

    }

    if (!filter) 
        filter = old_filter;
	
	

    if (!sort) 
        sort = old_sort;
    
    /*filter sort*/
    if (stat == X_OK)
        stat = TRANSCODE_DB_Filter_Sort (Trans_handle, filter, sort);
    /*unlock*/
    if (Trans_lock_stat == X_OK)
        Trans_lock_stat = TRANSCODE_UnLock ();
    if ((Trans_lock_stat != X_OK) && (stat == X_OK))
        stat = Trans_lock_stat;

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);
    return  (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_GetFilterSort (TRANSCODEHANDLE Trans_handle,
									   filterFUNC *filter,
									   sortFUNC *sort)
{

    XDEBUG_DEFINE_FUNC(TRANSCODE_GetFilterSort)

    XSTATUS stat = X_OK;
    XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_EAPIENTER_1(0u, "(XCATHANDLE:0x%x)", Trans_handle);
    /*lock catalog*/
    if (stat == X_OK) {
        Trans_lock_stat = TRANSCODE_Lock ();
        stat = Trans_lock_stat;
    }
    /* get  filter sort*/
    if (stat == X_OK)
        stat = TRANSCODE_DB_Get_Filter_Sort (Trans_handle, filter, sort);
    /*unlock*/
    if (Trans_lock_stat == X_OK)
        Trans_lock_stat = TRANSCODE_UnLock ();
    if ((Trans_lock_stat != X_OK) && (stat == X_OK))
        stat = Trans_lock_stat;

	XDEBUG_EAPIEXIT_3(0u, "(XSTATUS:%d, filterFUNC*:%d, sortFUNC*:%d)", stat, *filter, *sort);
    return  (stat);
}







