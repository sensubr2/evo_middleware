/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: CATALOG VIEWS definitions

  ===========================================================================
  VSS file:    $Workfile: ctlg_view.h $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 30/05/07 9:10pm $    $Modtime: 30/05/07 9:10pm $

\*****************************************************************************/


#ifndef _CTLG_VIEW_H_
#define _CTLG_VIEW_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* currently catalog == index */
#define MAX_OPEN_CATALOGS MAX_INDEXES
#define ILLEGAL_INDEX (MAX_OPEN_CATALOGS + 1)
#define COMMON_VIEW_INDEX_START 45

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
//TBD- write comments
PUBFUNC XSTATUS CATALOG_VIEW_Init(void);
PUBFUNC XSTATUS CATALOG_VIEW_GetMaxIndex(_out_ XUSHORT* indx,filterFUNC filter);
PUBFUNC XSTATUS CATALOG_VIEW_SetIndex(_in_ XUSHORT indx, _in_ XBOOL val);
PUBFUNC XBOOL CATALOG_IS_PartOfCommonView(filterFUNC filter);

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_VIEW_ResetFilterInfo(_in_ XCATHANDLE cat_handle);
/*!<
  \Description: Set all filter parameter to default value, i.e. no filter by param is active.
  \Parameters: 	
               In:
		  \- cat_handle : Handle of new catalog.
  \Returns:
*//*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_storeNewCatalog(_in_ XCATHANDLE catHandle,
										_in_ const XUCHAR *cat_name);
/*!<
  \Description: Store newly openend catalog and connect it to
				the default client.
  \Parameters:
		In:
		  \- cat_handle : Handle of new catalog.
		  \- cat_name : Name of new catalog (for debug purposes).
  \Returns:
*//*=========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_freeClosedCatalog(_in_ XCATHANDLE catHandle);
/*!<
  \Description: Free entry of closed catalog.
  \Parameters:
		In:
			cat_handle :	Handle of closed catalog.
  \Returns:
  \Returns:
*//*=========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_findCatalogIndex(_in_ XCATHANDLE catHandle,
										 _out_ XLONG *indx );
/*!<
  \Description: Find index of catalog in catalogs array.
  \Parameters:
		In:
			cat_handle :	Handle of catalog to find.
		Out:
			index :			Index in the array.
  \Returns:
*//*=========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetCatalogName(XCATHANDLE cat_handle,XUCHAR* cat_name);
/*!<
  \Description: get the name of a catalog handle
  \Parameters:
  \Returns:
*//*=========================================================================*/

/*===========================================================================*/
/** @brief Return a string filter parameter for a Catalog view.
    @param[in] cat_handle		The handle for the catalog   {HANDLE}
    @param[in] filter_param		Sign which filter parameter to be set. One of the #E_XCATALOG_FILTER_PARAM values 
    @param[out] filter_param_str	The string to be set.  max size = #MW_MAX_EVENT_NAME.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_VIEW_GetFilterParamString( _in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_out_ XUCHAR*  filter_param_str);

/*===========================================================================*/
/** @brief Return a ulong filter parameter for a Catalog view.
    @param[in] cat_handle   The handle for the catalog   {HANDLE}
    @param[in] filter_param  Sign which filter parameter to be set. One of the #E_XCATALOG_FILTER_PARAM values 
    @param[out] pFilter_param_ulong  Pointer of ulong paramter to be return.
    @param[in] is_last			Whether this is the last parameter to be set. For performance reasons,
								the view will be refreshed only	when setting the last parameter.  
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_VIEW_GetFilterParamUlong(	_in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_out_ XULONG*  pFilter_param_ulong);

/*===========================================================================*/
/** @brief Return a Boolean filter parameter for a Catalog view.
    @param[in] cat_handle   The handle for the catalog   {HANDLE}
    @param[in] filter_param  Sign which filter parameter to be set. One of the #E_XCATALOG_FILTER_PARAM values 
    @param[out] pFilter_param bool  Pointer of boolean paramter to be return.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_VIEW_GetFilterParamBool(	_in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_out_ XBOOL* pFilter_param_bool);		 
/*===========================================================================*/

/** @brief Copy Filter param info from one view to another
    @param[in] cat_handle	The handle for the catalog.  {HANDLE} 
    @param[in] cat_handle_dest	The catalog handle destination {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS XCATALOG_CopyFilterParamInfo(_in_ XCATHANDLE cat_handle, _in_ XCATHANDLE cat_handle_dest);
/*===========================================================================*/
/** @brief Return whether the event name filter parameter is set.
    @param[in] cat_handle   The handle for the catalog view  {HANDLE}
    @return #XBOOL          If event name filter parameter has been set returns XTRUE
*/
PUBFUNC XBOOL CATALOG_IsEventNameSet(_in_ XCATHANDLE cat_handle);

/*===========================================================================*/	

/*===========================================================================*/
/** @brief Returns the catalog handles opened by the given client
    @param[in] nClientID   the client id, for which the catalogs are opened
    @param[out] phCatalogs   Catalog handles array, returned by function {SIZENULL SIZECONST(MAX_OPEN_CATALOGS)}
    @param[out] pnCount   Number of opened catalogs for the given client

    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS CATALOG_GetCatalogsPerClient(XCLIENT_ID nClientID, 
											 XCATHANDLE phCatalogs[MAX_OPEN_CATALOGS], 
											 XULONG* pnCount);
/*===========================================================================*/	

#endif /* _CTLG_VIEW_H_ */
