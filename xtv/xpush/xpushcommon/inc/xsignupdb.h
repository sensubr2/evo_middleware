/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :
*  File Name           :  criddb
*  Author              :
*  Originated          :  01/02/02 5:50p
*
*  Description         : CRID Database API
*					   :
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 15 $$Author: Mfriedma $$Date: 8/10/04 3:12p $
*
******************************************************************************/


#ifndef XSIGNUP_DB_H
#define XSIGNUP_DB_H

#include "xdb.h"

enum _tables {
	TBL_XSIGNUP = 0
};


enum _indexes {
	XSIGNUP_DB_NDX_PRIORITY,
	XSIGNUP_DB_NDX_AUTONUM
};




typedef XDB_CURSOR *XSIGNUP_DB_CURSOR;

#define XSIGNUP_DB_MAX_CLIENTS		1			/*maximum clients of xsignup db*/
#define XSIGNUP_DB_MAX_CURSORS		10			/*maximum cursors of xsignup db*/
#define XSIGNUP_DB_MAX_INDEXES		(XSIGNUP_DB_MAX_CURSORS) /*maximum number of indexes*/
#define XSIGNUP_DB_MAX_LOCK			500			/*maximum time for lock in mili seconds*/
#define XSIGNUP_DB_FLUSH			10000		/*time between flush to disk in mili seconds*/
#define XSIGNUP_DB_MAX_RECORDS		XPUSH_MAX_XSIGNUPS		/*on sl was 1000 , here only 250*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_Init(void);
/*!<
  \Description: initialize the DataBase.
				This function is called, at system initialization time,
				to initialize the DataBase.
  \Parameters:
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_Term(void);
/*!<
  \Description: terminate the Data Base
				This function is called, at termination time.
  \Parameters:
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_Open ( _out_  XSIGNUP_DB_CURSOR *signup_list_cursor);
/*!<
  \Description: open new db
  \Parameters:
	\signup_db_hanlde-signup data-base view
 \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_Close (_in_  XSIGNUP_DB_CURSOR signup_list_cursor);
/*!<
  \Description: open new db
  \Parameters:
	\signup_db_hanlde-signup data-base view
 \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_Simple_Refresh(XSIGNUP_DB_CURSOR cursor);
/*!<
  \Description: refeshes the filter
				this is called only during Open procedures - agreed with Mika
  \Parameters:
      \- cursor :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_Clever_Refresh(XSIGNUP_DB_CURSOR db_cursor,
									 XSIGNUP_HANDLE prog_handle);
/*!<
  \Description:	refeshes the filter actions :
				1 -add 2 - delete 3 - change prop
   \Parameters:
      \- db_cursor :
      \- prog_handle :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_Clean_Filter(XSIGNUP_DB_CURSOR cursor,XBOOL f,XBOOL s);
/*!<
  \Description: cleans the filter or/and sort
  \Parameters:
      \- cursor :
      \- f :
      \- s :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_Filter_Sort(XSIGNUP_DB_CURSOR cursor,
								  XSIGNUP_LIST_FILTER_FUNC filter,
								  XSIGNUP_LIST_SORT_FUNC sort);
/*!<
  \Description: This function does filtering and sorting
  \Parameters:
      \- cursor :
      \- filter :
      \- sort :
  \Returns:		X_OK if successful,
				failure status if not
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_ClientAdd(XSIGNUP_DB_CLIENT *client);
/*!<
  \Description:
  \Parameters:
      \- client :
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_ClientRemove(XSIGNUP_DB_CLIENT client);
/*!<
  \Description:
  \Parameters:
      \- client :
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_CursorAdd(XSIGNUP_DB_CLIENT client, XSIGNUP_DB_CURSOR *cursor);
/*!<
  \Description:
  \Parameters:
      \- client :
      \- cursor :
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_CursorRemove(XSIGNUP_DB_CURSOR cursor);
/*!<
  \Description:
  \Parameters:
      \- cursor :
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_CursorGetClient(XSIGNUP_DB_CURSOR cursor, XSIGNUP_DB_CLIENT *client);
/*!<
  \Description:
  \Parameters:
      \- cursor :
      \- client :
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_SetIndex(XSIGNUP_DB_CURSOR cursor, XUSHORT index_id);
/*!<
  \Description:
  \Parameters:
      \- cursor :
      \- index_id :
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_GetIndex(XSIGNUP_DB_CURSOR cursor, XUSHORT *index_id);
/*!<
  \Description:
  \Parameters:
      \- cursor :
      \- index_id :
  \Returns:
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_SetFilterData(XSIGNUP_DB_CURSOR db_cursor,XULONG num);
/*!<
  \Description:set data to filter by
  \Parameters:
      \- db_cursor :signup db cursor
      \- num :data to store
  \Returns:
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_GetFilterData(XSIGNUP_DB_CURSOR db_cursor,XULONG *num);
/*!<
  \Description:get data to filter by
  \Parameters:
      \- db_cursor :signup db cursor
      \- num :data to store
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_ReadLock (_in_ XSIGNUP_DB_CLIENT client);
/*!<
  \Description: read lock
  \Parameters:
	\signup_db_hanlde-signup data-base view
 \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_ReadUnlock (_in_ XSIGNUP_DB_CLIENT client );
/*!<
  \Description: read unlock
  \Parameters:
	\signup_db_hanlde-signup data-base view
 \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_WriteLock (_in_ XSIGNUP_DB_CLIENT client);
/*!<
  \Description: write lock
  \Parameters:
	\signup_db_hanlde-signup data-base view
 \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_WriteUnlock (_in_ XSIGNUP_DB_CLIENT client );
/*!<
  \Description: write unlock
  \Parameters:
	\signup_db_hanlde-signup data-base view
 \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_SetNum (_in_out_  XSIGNUP_DB_CURSOR signup_list_cursor,
								  _in_ E_XSIGNUP_PROP prop,
								  _in_ XULONG val );
/*!<
  \Description: set property of type number
  \Parameters:
	\signup_db_hanlde-signup data-base view
	\prop-prop name
	\val-prop value
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_GetNum (_in_out_  XSIGNUP_DB_CURSOR signup_list_cursor,
								  _in_ E_XSIGNUP_PROP prop,
								  _out_ XULONG *val );
/*!<
  \Description: get property of type number
  \Parameters:
	\signup_db_hanlde-signup data-base view
	\prop-prop name
	\val-prop value
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_SetBool (_in_out_  XSIGNUP_DB_CURSOR signup_list_cursor,
								  _in_ E_XSIGNUP_PROP prop,
								  _in_ XBOOL val );
/*!<
  \Description: set property of type bool
  \Parameters:
	\signup_db_hanlde-signup data-base view
	\prop-prop name
	\val-prop value
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_GetBool (_in_out_  XSIGNUP_DB_CURSOR signup_list_cursor,
								  _in_ E_XSIGNUP_PROP prop,
								  _out_ XBOOL *val );
/*!<
  \Description: get property of type bool
  \Parameters:
	\signup_db_hanlde-signup data-base view
	\prop-prop name
	\val-prop value
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_SetString (_in_out_  XSIGNUP_DB_CURSOR signup_list_cursor,
								  _in_ E_XSIGNUP_PROP prop,
								  _in_ XSTRING val );
/*!<
  \Description: set property of type string
  \Parameters:
	\signup_db_hanlde-signup data-base view
	\prop-prop name
	\val-prop value
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_GetString (_in_out_  XSIGNUP_DB_CURSOR signup_list_cursor,
								  _in_ E_XSIGNUP_PROP prop,
								  _out_ XSTRING val );
/*!<
  \Description: get property of type string
  \Parameters:
	\signup_db_hanlde-signup data-base view
	\prop-prop name
	\val-prop value
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_SetData (_in_out_  XSIGNUP_DB_CURSOR signup_list_cursor,
								  _in_ E_XSIGNUP_PROP prop,
								  _in_ XDATA val );
/*!<
  \Description: set property of type data
  \Parameters:
	\signup_db_hanlde-signup data-base view
	\prop-prop name
	\val-prop value
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_GetData (_in_out_  XSIGNUP_DB_CURSOR signup_list_cursor,
								  _in_ E_XSIGNUP_PROP prop,
								  _out_ XDATA *val );
/*!<
  \Description: get property of type data
  \Parameters:
	\signup_db_hanlde-signup data-base view
	\prop-prop name
	\val-prop value
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_ItemNew (_in_out_ XSIGNUP_DB_CURSOR signup_list_cursor );
/*!<
  \Description: create new item
  \Parameters:
	\signup_db_hanlde-signup data-base view
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_ItemRemove (_in_out_ XSIGNUP_DB_CURSOR signup_list_cursor );

/*!<
  \Description: delete old item
  \Parameters:
	\signup_db_hanlde-signup data-base view
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_First (_in_out_ XSIGNUP_DB_CURSOR signup_list_cursor );

/*!<
  \Description: set cursor to first entry
  \Parameters:
	\signup_db_hanlde-signup data-base view
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_Next (_in_out_ XSIGNUP_DB_CURSOR signup_list_cursor );

/*!<
  \Description: set cursor to next entry
  \Parameters:
	\signup_db_hanlde-signup data-base view
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_Prev (_in_out_ XSIGNUP_DB_CURSOR signup_list_cursor );

/*!<
  \Description: set cursor to prev entry
  \Parameters:
	\signup_db_hanlde-signup data-base view
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_Last (_in_out_ XSIGNUP_DB_CURSOR signup_list_cursor );

/*!<
  \Description: set cursor to next entry
  \Parameters:
	\signup_db_hanlde-signup data-base view
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_SetSortOrder (_in_out_ XSIGNUP_DB_CURSOR signup_list_cursor);

/*!<
  \Description: set sort on the view
  \Parameters:
	\signup_db_hanlde-signup data-base view
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_SetDescriptor (_in_ XSIGNUP_DB_CURSOR signup_list_cursor,
							  		_in_ XUCHAR desc_tag,
									_in_ XUCHAR *data,
									_in_ XUCHAR data_size
);
/*!<
  \Description: set a descriptor value
  \Parameters:
	\signup_db_hanlde-signup data-base view
	\desc_tag-tag of descriptor
	\data-descriptor value
	\data_size-size of descriptor

  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_GetDescriptor (_in_ XSIGNUP_DB_CURSOR signup_list_cursor,
							  		_in_ XUCHAR desc_tag,
									_out_ XUCHAR *data,
									_in_ XUCHAR data_size
);
/*!<
  \Description: return a descriptor value
  \Parameters:
	\signup_db_hanlde-signup data-base view
	\desc_tag-tag of descriptor
	\data-descriptor value
	\data_size-size of descriptor

  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_RowToHandle (_in_ XSIGNUP_DB_CURSOR signup_list_cursor,
								_in_ XUSHORT row,
								_out_ XSIGNUP_HANDLE *pSignup_handle);
/*!<
  \Description: check if handle to row is valid
  \Parameters:
	\signup_list_cursor-handle to db
	\row-the actual row
	\signup_handle-handle to row
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_SetHandle (XSIGNUP_DB_CURSOR signup_list_cursor,
									  XSIGNUP_HANDLE signup_handle);
/*!<
  \Description:set and  check if handle to row is valid
  \Parameters:
	\signup_list_cursor-handle to db
	\signup_handle-handle to row
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_GetHandle (XSIGNUP_DB_CURSOR signup_list_cursor,
									  XSIGNUP_HANDLE *pSignup_handle);
/*!<
  \Description: get handle for row
  \Parameters:
	\signup_list_cursor-handle to db
	\signup_handle-handle to row
  \Returns:
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_ValidateHandle (XSIGNUP_DB_CURSOR signup_list_cursor,
	XSIGNUP_HANDLE signup_handle);
/*!<
  \Description: check if handle to row is valid
  \Parameters:
	\signup_list_cursor-handle to db
	\signup_handle-handle to row
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_IsInitialized (XSIGNUP_DB_CURSOR signup_list_cursor,
								 XSIGNUP_HANDLE signup_handle,
								 E_XSIGNUP_PROP prop,
								 XBOOL *pVal);
/*!<
  \Description: check if property is initilized
  \Parameters:
	\signup_list_cursor-handle to db
	\signup_handle-handle to row
	\prop_num-property
	\pVal-is property initlized
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_FindFirst  (XSIGNUP_DB_CURSOR signup_list_cursor,
								XSIGNUP_HANDLE *pSignup_handle,
								XSIGNUP_LIST_SORT_FUNC sort);
/*!<
  \Description: find first entry
  \Parameters:
	\signup_list_cursor-handle to db
	\pSignup_handle-handle to row
	\sort-sort function
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_FindNext  (XSIGNUP_DB_CURSOR signup_list_cursor,
							  XSIGNUP_HANDLE prev_signup_handle,
								XSIGNUP_HANDLE *pSignup_handle,
								XSIGNUP_LIST_SORT_FUNC sort);
/*!<
  \Description: find next entry
  \Parameters:
	\signup_list_cursor-handle to db
	\prev_signup_handle-handle to previous row
	\pSignup_handle-handle to row
	\sort-sort function
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_GetPropertyInfo (
								_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								_in_ E_XSIGNUP_PROP ext_prop,
								_out_ XUSHORT *pProp_size,
								_out_ XPROP_TYPE *pProp_type);
/*!<
  \Description: get property info
  \Parameters:
	\signup_list_cursor-handle to db
	\ext_prop-the property
	\pProp_size-size of property
	\pProp_type-type of property
  \Returns:
\*---------------------------------------------------------------------------*/


/*_CINFO_NumItems shoud be used minimally */
PKGFUNC XSTATUS _XSIGNUP_DB_NumItems (_in_out_ XSIGNUP_DB_CURSOR signup_list_cursor ,XULONG *num _out_);


/* The Database will be autorefresh.
If this causes performance problems,
ask Reuven to implement semi-automatic.
*/

/* XSTATUS XSIGNUP_DB_VersionChange (_in_ XSIGNUP_DB_CURSOR signup_list_cursor,
									  CRIDMG_CLIENT_REF client_id,
										XPUSH_SIGNUP_POLICY *signup_policy);
*/
XSTATUS XSIGNUP_DB_VersionChange (_in_ XSIGNUP_DB_CURSOR signup_list_cursor);


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DB_CheckHandle (XSIGNUP_HANDLE signup_handle);
/*!<
  \Description: check handle is legal
  \Parameters:
      \- signup_handle :
  \Returns:
\*---------------------------------------------------------------------------*/

PUBFUNC XSTATUS XSIGNUP_DB_Get_Filter_Sort(XSIGNUP_DB_CURSOR db_cursor,
									  XSIGNUP_LIST_FILTER_FUNC *filter,
									  XSIGNUP_LIST_SORT_FUNC *sort);
#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XSTATUS SignupGetIntPropValue( DBP_XTV_CONTENT_ELEMENT *content_element,int property,XULONG *result);
#endif
#endif /*end of doc*/

