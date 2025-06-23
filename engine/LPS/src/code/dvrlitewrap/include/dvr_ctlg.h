/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file dvr_ctlg.h
 *  \brief DVR Catalog.
 *
 *  Interfaces to catalog for DVR lite.
 *
 *  \author pranayj
*  $Revision:   1.0  $$Date:   Aug 13 2009 16:01:58  $
 *
 */

#ifndef _DVR_CTLG_H_
#define _DVR_CTLG_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/
 /* system include files */


/* project include files */
#include "tv_core.h"  /*  The middleware vendor provides tv_core.h to define the structures used for storing private data. */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */


/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */



/*****************************************************************************/
/* DVR_CATALOG functions section */
/** @addtogroup x37_catalog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Opens a new catalog.
    @param[out] pCat_handle  The handle for the new catalog.
    @param[in] cat_name  The name for the new catalog (used for debug purposes only). {SIZENULL SIZECONST(256)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_Close()
*/
XSTATUS DVR_CATALOG_Open ( _in_out_ XCATHANDLE *pCat_handle                 /* \XRPC IN OUT*/,
			        _in_ const XUCHAR *cat_name                            /* \XRPC IN SIZENULL SIZECONST(XCATALOG_MAX_HANDLE_DESC_NAME) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Closes a catalog .
    @param[in] cat_handle       The handle for the catalog. {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_Open()
*/
XSTATUS DVR_CATALOG_Close ( _in_ XCATHANDLE cat_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Associates a catalog with a client.
    @param[in] catHandle           The handle for the catalog to be connected. {HANDLE}
    @param[in] clientId         The ID of the client to connect to the catalog.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see DVR_CATALOG_GetClient()
*/
XSTATUS DVR_CATALOG_SetClient(_in_ XCATHANDLE catHandle, _in_ XCLIENT_ID clientId);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the client associated with the specified catalog.
    @param[in] catHandle           The handle for the catalog to be connected.  {HANDLE}
    @param[out] pClientId       The ID for the client connected to the  catalog specified.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_SetClient()
*/
XSTATUS DVR_CATALOG_GetClient(_in_ XCATHANDLE catHandle                           /* \XRPC IN */ ,
                                   _out_ XCLIENT_ID *pClientId                          /* \XRPC OUT*/ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Locks the entire catalog, preventing other tasks from accessing the catalog.
    @param[in] cat_handle      The handle for the catalog. {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_Unlock()
*/
XSTATUS DVR_CATALOG_Lock ( _in_ XCATHANDLE cat_handle);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Unlocks the entire catalog, allowing other tasks to access the catalog.
    @param[in] cat_handle      The handle for the catalog  {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_Lock()
*/
XSTATUS DVR_CATALOG_Unlock (_in_ XCATHANDLE cat_handle);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrieves the number of entries in the given catalog.
    @param[in] cat_handle       The handle for the catalog  {HANDLE}
    @param[out] pNumEntries     The number of entries in the given catalog.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_GetNumItems( _in_  XCATHANDLE cat_handle,
                                     _out_ XULONG     *pNumEntries                 /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_search_operations */
/* @{ */
/*===========================================================================*/
/** @brief Retrieves an item at a given index in the catalog handle.
    @param[in] cat_handle        The handle for the catalog. {HANDLE}
    @param[out] pProg_handle     The handle for the item at the given 'index'.
    @param[in] item_index             The index of the item in this catalog handle.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_GetIndex()
*/
XSTATUS DVR_CATALOG_GetItem( _in_  XCATHANDLE     cat_handle,
                                 _out_ XPROGHANDLE *pProg_handle                 /* \XRPC OUT */ ,
                                 _in_  XULONG         item_index);
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_prog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Retrieves the index of a given item within the catalog.
    @param[in] cat_handle       The handle for the catalog in which the index is requested. {HANDLE}
    @param[in] prog_handle      The handle for the item at the 'index'.
    @param[out] pIndex          The index of the item in this catalog handle.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 	DVR_CATALOG_GetItem()
*/
XSTATUS DVR_CATALOG_GetIndex( _in_  XCATHANDLE     cat_handle,
                                  _in_  XPROGHANDLE prog_handle,
                                  _out_ XULONG         *pIndex                  /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Adds a new item to the supplied catalog handle.
    @param[in] cat_handle     The handle for the catalog. {HANDLE}
    @param[out] pProg_handle  Pointer to the handle for the new item.
    @param[in] pEvent_ref     Pointer to an identifier for the event within the schedule.
    @param[in] pTime          Pointer to the scheduled start time for the event.
    @param[in] duration       The duration of the event.
    @param[in] strategy       The booking strategy.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_FinishProcess(), DVR_CATALOG_FinishProcessAll()

 	The new item is added as a temporary item until DVR_CATALOG_FinishProcess() is called.

   @note These function parameters are mandatory for XTV Services functionality, and the EPG may call DVR_CATALOG_FinishProcess()
 		  immediately after this call. However, we recommend that any properties set by the booking client at booking time
 		  be set prior to calling DVR_CATALOG_FinishProcess().
*/
XSTATUS DVR_CATALOG_AddItem(_in_ XCATHANDLE cat_handle,
								_out_ XPROGHANDLE* pProg_handle,
								_in_ XLOCATOR_EVENT* pEvent_ref,
								_in_ XTIME* pTime,
								_in_  XDURATION duration,
								_in_ XBOOKING_STRATEGY strategy,
								_in_ UBYTE ppv_nvram_slot_num);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Adds a new transcode entry item to the catalog handle.
    @param[in]  cat_handle      The handle for the catalog. {HANDLE}
    @param[in]  source_prog_id  program id of the event.
    @param[in]  transcode_profile_id  Required profile id value for transcode.
    @param[out] pProg_handle  Pointer to the handle for the new item.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_AddTranscodeItem(_in_ XCATHANDLE cat_handle,
                                            _in_ XULONG  source_prog_id,
                                            _in_ XULONG transcode_profile_id,
                                            _out_ XPROGHANDLE* pProg_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Adds a new manual recording item to the current catalog.
    @param[in] cat_handle        The handle for the catalog. {HANDLE}
    @param[out] pProg_handle     The handle for the new item.
    @param[in] pEvent_ref        An identifier for the service of the event.
    @param[in] pTime             The scheduled start time for the event.
    @param[in] duration          The duration of the event.
    @param[in] strategy          The booking strategy.
    @param[in] Frequency         The manual recording frequencies.

    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_FinishProcess(), DVR_CATALOG_FinishProcessAll()

	The new item is added as a temporary item until DVR_CATALOG_FinishProcess() is called.

	@note See note in DVR_CATALOG_AddItem().

*/
XSTATUS DVR_CATALOG_AddManualItem (
            _in_  XCATHANDLE        cat_handle,
            _out_ XPROGHANDLE    *pProg_handle                                  /* \XRPC OUT */ ,
            _in_  XLOCATOR_EVENT    *pEvent_ref                                 /* \XRPC IN */ ,
            _in_  XTIME             *pTime                                      /* \XRPC IN */ ,
            _in_  XDURATION         duration,
            _in_  XBOOKING_STRATEGY strategy,
            _in_  XRECORD_MAN_FREQUENCY Frequency);
/*==========================================================================*/

/*============================================================================*/
/** @brief Adds an item from existing review buffer content.
    @param[in] cat_handle    The handle for the catalog. {HANDLE}
    @param[in] prog_handle   The handle for the review buffer program whose content needs to be added.
    @param[out] pNew_prog_handle     Pointer to the handle for the newly added item.
			@note In the current implementation, the new program handle and the review buffer program handles are equal.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_FinishProcess(), DVR_CATALOG_FinishProcessAll()

    The new item is added as a temporary item until DVR_CATALOG_FinishProcess() is called.

    @note See note in DVR_CATALOG_AddItem().
*/
XSTATUS DVR_CATALOG_AddItemFromRB (
		_in_ XCATHANDLE cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_out_ XPROGHANDLE *pNew_prog_handle                                   /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Adds a new IP_PROGRAM item to the supplied catalog handle.
    @param[in] cat_handle			The handle for the catalog. {HANDLE}
    @param[out] pProg_handle			Pointer to the handle for the new item.
    @param[in] pIp_program			Pointer to an identifier for the event within the IP_PROGRAM server.
    @param[in] pBooking_params		Pointer to IP_PROGRAM booking parameters.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value	if an error occurred.
    @see DVR_CATALOG_FinishProcess(), DVR_CATALOG_FinishProcessAll()

 	The new item is added as a temporary item until DVR_CATALOG_FinishProcess() is called.

    @note These function parameters are mandatory for XTV Services functionality, and the EPG may call DVR_CATALOG_FinishProcess()
 		  immediately after this call. However, we recommend that any properties set by the booking client at booking time
 		  be set prior to calling DVR_CATALOG_FinishProcess().
*/
XSTATUS DVR_CATALOG_AddIpProgramItem (
	   _in_  XCATHANDLE			cat_handle,
	   _out_ XPROGHANDLE		*pProg_handle		/* \XRPC OUT */,
	   _in_  XLOCATOR_IP_PROGRAM    *pIp_program		/* \XRPC IN */ ,
	   _in_  XIP_PROGRAM_BOOKING_PARAMS *pBooking_params /* \XRPC IN */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Initiates a process of changing a program.
    @param[in] cat_handle       The handle for the catalog.  {HANDLE}
    @param[in] prog_handle      The handle for the item that is about to be changed.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_FinishProcess(), DVR_CATALOG_FinishProcessAll()

 	Some of the changes made to the program after this function has been called do not affect the
 	XTV Services internal processing until DVR_CATALOG_FinishProcess() is called for the program. See @ref change_process
*/
XSTATUS DVR_CATALOG_StartProcess ( _in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Finishes processing the changes that have been made to a program since DVR_CATALOG_StartProcess() has been called.
    @param[in] cat_handle       The handle for the catalog. {HANDLE}
    @param[in] prog_handle      The handle for the item that was added or changed.
    @param[in] do_commit        Whether changes should be committed (for add - event added) or undone (for add - event removed).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_StartProcess(), DVR_CATALOG_FinishProcessAll()

 	This function should be called after an item has been added or after DVR_CATALOG_StartProcess() has been called.
	If an event with the same event reference or IP program reference is already booked, for the same destination,
	then the function will fail.
*/
XSTATUS DVR_CATALOG_FinishProcess (_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XBOOL do_commit);
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Finishes processing the changes that have been made to programs in a catalog that has been newly added, or
 	DVR_CATALOG_StartProcess() has been called for them.
    @param[in] cat_handle    The handle for the catalog. {HANDLE}
    @param[in] do_commit   Whether changes should be committed (for a new event - event added) or undone (for a new event - event removed).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  DVR_CATALOG_StartProcess(), DVR_CATALOG_FinishProcess()

    @note This function should be called for a catalog that contains
	  	  only bookings that belong to the calling client; otherwise it may
		  interfere with another client's catalog operations.
*/
XSTATUS DVR_CATALOG_FinishProcessAll (_in_ XCATHANDLE cat_handle, _in_ XBOOL do_commit);
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_prog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Frees a program handle.
    @param[in] cat_handle       The handle for the catalog.  {HANDLE}
    @param[in] prog_handle      The handle to free.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	This function should be called when finishing working with the current program handle.
*/
XSTATUS DVR_CATALOG_FreeProgramHandle (
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle );
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Filters the items in XTV Services to create a smaller catalog, and sorts its contents.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] filter_type   The criteria used to filter XTV Services items.  #E_XFILTER_NONE if there is no change to the current filter.
    @param[in] sort_type     The criteria to use to sort the catalog items.  #E_XSORT_NONE if there is no change to the current sort.
    @return #XSTATUS_OK             Upon successful completion
    @return other #XSTATUS value If an error occurred
    @see DVR_CATALOG_SetFilterData(), DVR_CATALOG_GetFilterData()
	@note In order to unfilter a filtered catalog, the filter #E_XFILTER_ALL may be used. (This filter is currently
	 	  implemented only in the HOT project).
*/
XSTATUS DVR_CATALOG_FilterSortType(
            _in_ XCATHANDLE         cat_handle,
            _in_ XFILTER_FUNC_TYPE filter_type,
            _in_ XSORT_FUNC_TYPE   sort_type);
/*==========================================================================*/
/* @} */

/*****************************************************************************/
/* CATALOG find functions */

/** @addtogroup x37_catalog_search_operations */
/* @{ */
/*===========================================================================*/
/** @brief Searches the items in the catalog and finds the first item that would appear if the catalog was sorted according
  		   to the given sort.
    @param[in] cat_handle     The handle for the catalog. {HANDLE}
    @param[in] sort_type      The criteria used to sort the catalog items, #E_XSORT_NONE in order to use the
  						 catalog sort.
    @param[in] pProg_handle  Pointer to the first item in the catalog according to the sort type given.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XINFO_ERR_NO_SUCH_PROG	if no item found
    @return Other #XSTATUS value if an error occurred.
    @see  DVR_CATALOG_FindNextType(), DVR_CATALOG_FindPrevType()
*/
XSTATUS DVR_CATALOG_FindFirstType (
            _in_  XCATHANDLE       cat_handle,
            _in_  XSORT_FUNC_TYPE sort_type,
            _out_ XPROGHANDLE   *pProg_handle                                     /* \XRPC OUT */ ) ;
/*==========================================================================*/

/*===========================================================================*/
/** @brief Searches through the items in the catalog and finds the
                next item that would appear if the catalog was sorted according
  				to the given sort.
    @param[in] cat_handle   The handle for the catalog.  {HANDLE}
    @param[in] sort_type    How to sort the catalog items, #E_XSORT_NONE in order to use the
  						catalog sort.
    @param[in] prog_old     The previous item in the sort order.
    @param[out] pProg_new   The next item in the sort order.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XINFO_ERR_NO_SUCH_PROG	if next item doesn't exist.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_FindFirstType(), DVR_CATALOG_FindPrevType()
*/
XSTATUS DVR_CATALOG_FindNextType (
            _in_  XCATHANDLE       cat_handle,
            _in_  XSORT_FUNC_TYPE sort_type,
            _in_  XPROGHANDLE   prog_old,
            _out_ XPROGHANDLE   *pProg_new                                      /* \XRPC OUT */ ) ;
/*==========================================================================*/

/*===========================================================================*/
/** @brief Searches through the items in the catalog and finds the
                previous item that would appear if the catalog was sorted according
  				to the given sort.
    @param[in] cat_handle   The handle for the catalog.  {HANDLE}
    @param[in] sort_type    How to sort the catalog items, #E_XSORT_NONE in order to use the
  						catalog sort.
    @param[in] prog_old     The previous item in the sort order.
    @param[out] pProg_new   The next item in the sort order.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XINFO_ERR_NO_SUCH_PROG	if previous item doesn't exist.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_FindFirstType(), DVR_CATALOG_FindNextType()
*/
XSTATUS DVR_CATALOG_FindPrevType (XCATHANDLE cat_handle,
                                       XSORT_FUNC_TYPE sort_type,
                                       XPROGHANDLE prog_old,
                                       XPROGHANDLE *pProg_new                   /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Sets extra data to which filtering will be applied.
    @param[in] cat_handle   The handle for the catalog.  {HANDLE}
    @param[in] data      The extra data to use for filtering.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  DVR_CATALOG_GetFilterData(), DVR_CATALOG_FilterSortType()

	Filter is refreshed automatically after changing the data.
*/
XSTATUS DVR_CATALOG_SetFilterData ( _in_ XCATHANDLE cat_handle,
                                      _in_ XULONG data);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the extra data to which filtering of the catalog is currently applied.
    @param[in] cat_handle   The handle for the catalog. {HANDLE}
    @param[out] pData    Pointer to the extra data used for filtering. {SIZECONST(XCLIENT_APP_DATA_EXTENDED_LEN)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  DVR_CATALOG_SetFilterData(), DVR_CATALOG_FilterSortType()
*/
XSTATUS DVR_CATALOG_GetFilterData ( _in_  XCATHANDLE  cat_handle,
                                      _out_ XULONG *pData                     /* \XRPC IN OUT SIZECONST(XCLIENT_APP_DATA_EXTENDED_LEN) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Add a string filter parameter to a Catalog view.
    @param[in] cat_handle		The handle for the catalog   {HANDLE}
    @param[in] filter_param		Sign which filter parameter to be set.
    @param[in] filter_param_str	The string to be set.
    @param[in] is_last			Whether this ihs the last parameter to be set. For performance reasons,
								the view will be refreshed only	when setting the last parameter.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_VIEW_AddFilterParamString( _in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_in_ const XUCHAR*  filter_param_str /* \XRPC IN SIZENULL SIZECONST(256) */,
													_in_ XBOOL is_last);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Add a ulong filter parameter to a Catalog view.
    @param[in] cat_handle   The handle for the catalog   {HANDLE}
    @param[in] filter_param  Sign which filter parameter to be set.
    @param[in] filter_param_ulong  The ulong value to be set.
    @param[in] is_last			Whether this is the last parameter to be set. For performance reasons,
								the view will be refreshed only	when setting the last parameter.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_VIEW_AddFilterParamUlong(	_in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_in_ XULONG  filter_param_ulong,
													_in_ XBOOL is_last);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Add a Boolean filter parameter to a Catalog view.
    @param[in] cat_handle   The handle for the catalog   {HANDLE}
    @param[in] filter_param  Sign which filter parameter to be set.
    @param[in] filter_param_bool  The Boolean value to be set.
    @param[in] is_last			Whether this is the last parameter to be set. For performance reasons,
								the view will be refreshed only	when setting the last parameter.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_VIEW_AddFilterParamBool(	_in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_in_ XBOOL filter_param_bool,
													_in_ XBOOL is_last);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Remove a filter parameter. Events will not be filtered according this parameter.
    @param[in] cat_handle   The handle for the catalog   {HANDLE}
    @param[in] filter_param  Sign which filter parameter to be removed.
    @param[in] is_last			Whether this is the last parameter to be set. For performance reasons,
								the view will be refreshed only	when setting the last parameter.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_VIEW_RemoveFilterParam(_in_ XCATHANDLE cat_handle,
												_in_ XCATALOG_FILTER_PARAM filter_param,
												_in_ XBOOL is_last);
/*==========================================================================*/

/* @} */

/** @addtogroup x37_catalog_search_operations */
/* @{ */
/*===========================================================================*/
/** @brief Returns the handle associated with the ProgramID specified.
    @param[in] cat_handle     The handle for the catalog. {HANDLE}
    @param[out] pProg_handle  Pointer to the handle for the item specified.
    @param[in] id             The ProgramID to find.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XCATALOG_WARN_DIDNT_FIND_BY_ID	if program id not found in the catalog.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_FindById ( _in_  XCATHANDLE     cat_handle,
                                   _out_ XPROGHANDLE *pProg_handle               /* \XRPC OUT */ ,
                                   _in_  XPROGRAM_ID    id);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the handle of the first event found with the specified pEvent_ref.
    @param[in] cat_handle     The handle for the catalog. {HANDLE}
    @param[out] pProg_handle  Pointer to the handle for the specified item.
    @param[in] pEvent_ref     Pointer to the reference of the event to find.
    @param[in] pTime          Pointer to the approximate broadcast time for the event.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XCATALOG_WARN_DIDNT_FIND_BY_REF	if program with the specified event reference not found in the catalog.
    @return Other #XSTATUS value if an error occurred.
    @see  DVR_CATALOG_FindByRefAll()

    @note The #XTIME* parameter is used as an extra event identifier in case
          the event described by the #XLOCATOR_EVENT is a past event.
*/
XSTATUS DVR_CATALOG_FindByRef (
        _in_  XCATHANDLE     cat_handle,
        _out_ XPROGHANDLE *pProg_handle                                         /* \XRPC OUT */ ,
        _in_  XLOCATOR_EVENT *pEvent_ref                                        /* \XRPC IN */,
        _in_  XTIME          *pTime                                             /* \XRPC IN */ );

/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves an array of program handles whose event reference matches the event locator given.
	 @param[in] cat_handle   The handle for the catalog. {HANDLE}
	 @param[in] pEvent_ref  Pointer to the event reference to find.
     @param[in] pTime       Pointer to the approximate broadcast time for the event.
	 @param[out] pNum_items_found Number of handles found, which shall not exceed #XCATALOG_MAX_SAME_REF_ITEMS.
	 @param[out] pProg_handle   Pointer to the search results array, which contains program handles of events that matches the criteria. {SIZEPARAM(pNum_items_found) SIZECONST(XCATALOG_MAX_SAME_REF_ITEMS)}
								@note The array is allocated by the caller, and its size must be at least #XCATALOG_MAX_SAME_REF_ITEMS.
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
     @see  DVR_CATALOG_FindByRef()

     @note The #XTIME* parameter is used as an extra event identifier in case
          the event described by the #XLOCATOR_EVENT is a past event.
*/
XSTATUS DVR_CATALOG_FindByRefAll(
        _in_  XCATHANDLE     cat_handle,
        _in_  XLOCATOR_EVENT *pEvent_ref                                          /* \XRPC IN */ ,
        _in_  XTIME          *pTime                                               /* \XRPC IN */ ,
        _out_ int            *pNum_items_found                                    /* \XRPC OUT */ ,
        _out_ XPROGHANDLE    *pProg_handle                                        /* \XRPC OUT */  );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves an array of program handles whose IP_PROGRAM locator matches the given IP_PROGRAM locator.
  	 @param[in] cat_handle			The handle for the catalog. {HANDLE}
	 @param[in] pIp_program			Pointer to the IP_PROGRAM locator to find.
	 @param[out] pNum_items_found	Number of handles found, which shall not exceed #XCATALOG_MAX_SAME_IP_PROGRAM_LOC_ITEMS.
	 @param[out] pProg_handle		Pointer to the search results array, which contains program handles of entries that matches the criteria. {SIZEPARAM(pNum_items_found) SIZECONST(XCATALOG_MAX_SAME_IP_PROGRAM_LOC_ITEMS)}
	 								@note The array is allocated by the caller, and its size must be at least #XCATALOG_MAX_SAME_IP_PROGRAM_LOC_ITEMS.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value	if an error occurred.
    @see  DVR_CATALOG_FindByRefAll()
*/
XSTATUS DVR_CATALOG_FindByIpProgramLoc(
	_in_  XCATHANDLE		cat_handle,
	_in_  XLOCATOR_IP_PROGRAM	*pIp_program			/* \XRPC IN */ ,
	_out_ int				*pNum_items_found		/* \XRPC OUT */,
	_out_ XPROGHANDLE		*pProg_handle			/* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Searches the catalog for the first or the next program that contains a
  		   substring in the property prop_num.
    @param[in] cat_handle       The handle for the catalog  {HANDLE}
    @param[out] pProg_handle    The returned program handle
    @param[in] prop_num         The property to test if it matches the substring
    @param[in] pSub_string       The substring to search
    @param[in] prev_prog_handle   #XPROGHANDLE_ILLEGAL if need to search for the first
									matching program, or the handle for the previous found program
									if need to search for the next matching program
    @param[in] flags      a bitwise OR of #F_XCATALOG_SUBSTRING_SEARCH_FLAGS values
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	The substring is tested to match part of the
    string property prop_num according to the specified flags.
*/
XSTATUS DVR_CATALOG_FindByPropSubstring(_in_ XCATHANDLE		cat_handle,
	_out_ XPROGHANDLE	*pProg_handle                                            /* \XRPC OUT */ ,
	 _in_ XCATALOG_PROP	prop_num,
	_in_ XUCHAR			*pSub_string                                             /* \XRPC IN */ ,
	 _in_ XPROGHANDLE	prev_prog_handle,
	 _in_ XCATALOG_SUBSTRING_SEARCH_FLAGS	flags);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Searches the catalog for the first or next program that contains a
  		    match string in the property prop_num according to the specified flags and returns whether the match is exact
			(i.e. substring) or next event in catalog.
    @param[in] cat_handle       The handle for the catalog  {HANDLE}
	@param[out] pProg_handle    The returned program handle
	@param[out] match      one of the #XCATALOG_STRING_SEARCH_RESULT values
    @param[in] prop_num         The property to test if it matches the match-string
    @param[in] pMatch_string       The match-string to search
    @param[in] prev_prog_handle   #XPROGHANDLE_ILLEGAL if need to search for the first
									matching program, or the handle for the previous found program
									if need to search for the next matching program
    @param[in] flags      a bitwise OR of #F_XCATALOG_SUBSTRING_SEARCH_FLAGS values
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

*/
XSTATUS DVR_CATALOG_FindByPropMatchString(_in_ XCATHANDLE		cat_handle,
	_out_ XPROGHANDLE	*pProg_handle /* \XRPC OUT */,
	_out_ XCATALOG_STRING_SEARCH_RESULT *match /* \XRPC OUT */,
	_in_ XCATALOG_PROP	prop_num,
	_in_ XUCHAR			*pMatch_string  /* \XRPC IN */ ,
	 _in_ XPROGHANDLE	prev_prog_handle,
	 _in_ XCATALOG_SUBSTRING_SEARCH_FLAGS	flags);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves an array of program handles that are related to the specified destination
 	(currently implemented for foreground recordings).
    @param[in] cat_handle   The handle for the catalog. {HANDLE}
    @param[in] pDest	       The destination of the programs being searched.
    @param[out] pNum_items_found The number of handles found. This number shall not exceed #XCATALOG_MAX_SAME_DEST_RECORDINGS.
    @param[out] pProg_handle:    The pointer to the search results array containing program handles of events that match the criteria. {SIZEPARAM(pNum_items_found) SIZECONST(XCATALOG_MAX_SAME_DEST_RECORDINGS)}
                            @note The array is allocated by the caller, and its size must be at least #XCATALOG_MAX_SAME_DEST_RECORDINGS
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_FindRecordingByDest(
        _in_  XCATHANDLE     cat_handle,
        _in_  XLOCATOR 		 *pDest                                                    /* \XRPC IN */ ,
        _out_ int            *pNum_items_found                                         /* \XRPC OUT */ ,
        _out_ XPROGHANDLE    *pProg_handle                                             /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves an array of program handles that are related to the specified filename
    @param[in] cat_handle: The handle for the catalog. {HANDLE}
    @param[in] pFileName: The file name for which search need to be initiated.
    @param[out] pNum_items_found: The number of handles found.
    @param[out] pProg_handle:    The pointer to the search results array
             containing program handles of events that match the filename
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_FindByFileNameAll(
        _in_  XCATHANDLE     cat_handle,
        _in_  XUCHAR*        pFileName,
        _out_ XULONG         *pNum_items_found,
        _out_ XPROGHANDLE    *pProg_handle);
/*==========================================================================*/


/* @} */


/*****************************************************************************/
/* CATALOG Get and Set properties */

/*===========================================================================*/
/** @addtogroup x37_catalog_operations  */
/* @{ */
/** @brief Returns the size and type of a specific property.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prop_num       The property for which information is requested
    @param[out] pNum_items    The number of items contained by the property.@n
				For regular numeric properties: pNum_items is 1.@n
				For array properties: pNum_items is the array size and the type is numeric.@n
				For string properties: pNum_items is the maximum number of characters in the string.@n
    @param[out] pProp_type    The type of the property requested.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_GetPropertyInfo (
            _in_  XCATHANDLE             cat_handle,
			_in_ XCATALOG_PROP prop_num,
			_out_ XUSHORT *pNum_items                            /* \XRPC OUT */ ,
			_out_ XPROP_TYPE *pProp_type                         /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_data_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Sets a data property for the specified program handle.
    @param[in] cat_handle    The handle for the catalog.   {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated.
    @param[in] prop_num      The property to set.
    @param[in,out] pData     The new data for that property.
         				The length field of the XDATA* parameter that is passed in is the length of pData -> data,
 						it should not exceed maximum length of the property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  	DVR_CATALOG_GetPropData(), DVR_CATALOG_SetPropBool(),DVR_CATALOG_SetPropNumber(),
  		DVR_CATALOG_SetPropString()
*/
XSTATUS DVR_CATALOG_SetPropData(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _in_out_ XCDATA         *pData                                            /* \XRPC IN */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a null-terminated string property for the specified program handle.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated.
    @param[in] prop_num      The property to set.
    @param[in] str           The new data for that property (the maximum length  depends on the property). {SIZENULL SIZECONST(256)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 	DVR_CATALOG_GetPropString(), DVR_CATALOG_SetPropBool(),DVR_CATALOG_SetPropData(),
  		DVR_CATALOG_SetPropNumber(),DVR_CATALOG_SetPropLong(),
		DVR_CATALOG_SetPropShort(),DVR_CATALOG_SetPropChar(),DVR_CATALOG_SetPropXI64()
*/
XSTATUS DVR_CATALOG_SetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP  prop_num,
            _in_ XUCHAR         *str                                             /* \XRPC IN SIZENULL SIZECONST(256) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a numeric property for the specified program handle.
    @param[in] cat_handle    The handle for the catalog.   {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated.
    @param[in] prop_num      The property to set.
    @param[in] val           The new data for that property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  	DVR_CATALOG_GetPropNumber(), DVR_CATALOG_SetPropBool(),DVR_CATALOG_SetPropData(),
	DVR_CATALOG_SetPropString(),DVR_CATALOG_SetPropLong(),
	DVR_CATALOG_SetPropShort(),DVR_CATALOG_SetPropChar(),DVR_CATALOG_SetPropXI64()

	@note The data referred by val should be in the actual size of the numeric property to be set. For example, if setting a property of
  	size #XUSHORT, then the type of val should also be #XUSHORT.
*/
XSTATUS DVR_CATALOG_SetPropNumber(
        _in_ XCATHANDLE     cat_handle,
        _in_ XPROGHANDLE prog_handle,
        _in_ XCATALOG_PROP prop_num,
        _in_ XULONG         val);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a Boolean property for the program handle specified.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated.
    @param[in] prop_num      The property to set.
    @param[in] val           The new data for that property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  	DVR_CATALOG_GetPropBool(), DVR_CATALOG_SetPropData(),DVR_CATALOG_SetPropNumber(),
	DVR_CATALOG_SetPropString(),DVR_CATALOG_SetPropLong(),
	DVR_CATALOG_SetPropShort(),DVR_CATALOG_SetPropChar(),DVR_CATALOG_SetPropXI64()
*/
XSTATUS DVR_CATALOG_SetPropBool (
	   		_in_  XCATHANDLE     cat_handle,
			_in_  XPROGHANDLE prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_in_  XBOOL          val);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a char property for the specified program handle.
@param[in] cat_handle    The handle for the catalog.   {HANDLE}
@param[in] prog_handle   The handle for the item to be updated.
@param[in] prop_num      The property to set.
@param[in] val           The new data for that property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	DVR_CATALOG_GetPropChar(), DVR_CATALOG_SetPropBool(),DVR_CATALOG_SetPropData(),
DVR_CATALOG_SetPropNumber(),DVR_CATALOG_SetPropString(),
DVR_CATALOG_SetPropShort(),DVR_CATALOG_SetPropXI64(),
DVR_CATALOG_SetPropLong()
*/
XSTATUS DVR_CATALOG_SetPropChar(
									 _in_ XCATHANDLE     cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _in_ XCATALOG_PROP prop_num,
									 _in_ XUCHAR         val);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a short property for the specified program handle.
@param[in] cat_handle    The handle for the catalog.   {HANDLE}
@param[in] prog_handle   The handle for the item to be updated.
@param[in] prop_num      The property to set.
@param[in] val           The new data for that property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	DVR_CATALOG_GetPropShort(), DVR_CATALOG_SetPropBool(),DVR_CATALOG_SetPropData(),
DVR_CATALOG_SetPropNumber(),DVR_CATALOG_SetPropString(),
DVR_CATALOG_SetPropChar(),DVR_CATALOG_SetPropXI64(),
DVR_CATALOG_SetPropLong()
*/
XSTATUS DVR_CATALOG_SetPropShort(
									  _in_ XCATHANDLE     cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _in_ XUSHORT         val);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a long property for the specified program handle.
@param[in] cat_handle    The handle for the catalog.   {HANDLE}
@param[in] prog_handle   The handle for the item to be updated.
@param[in] prop_num      The property to set.
@param[in] val           The new data for that property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	DVR_CATALOG_GetPropLong(),DVR_CATALOG_SetPropShort(), DVR_CATALOG_SetPropBool(),DVR_CATALOG_SetPropData(),
DVR_CATALOG_SetPropNumber(),DVR_CATALOG_SetPropString(),
DVR_CATALOG_SetPropChar(),DVR_CATALOG_SetPropXI64(),
DVR_CATALOG_SetPropLong()
*/
XSTATUS DVR_CATALOG_SetPropLong(
									  _in_ XCATHANDLE     cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _in_ XULONG         val);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a XI64 property for the specified program handle.
@param[in] cat_handle    The handle for the catalog.  {HANDLE}
@param[in] prog_handle   The handle for the item to be updated.
@param[in] prop_num      The property to set.
@param[in] pVal          The new data for that property .
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see 	DVR_CATALOG_GetPropXI64(),DVR_CATALOG_SetPropBool(),DVR_CATALOG_SetPropData(),
DVR_CATALOG_SetPropNumber(),DVR_CATALOG_SetPropString(),
DVR_CATALOG_SetPropChar(),DVR_CATALOG_SetPropShort(),
DVR_CATALOG_SetPropLong()
*/
XSTATUS DVR_CATALOG_SetPropXI64(
									 _in_ XCATHANDLE     cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _in_ XCATALOG_PROP  prop_num,
									 _in_ XI64* pVal	 /* \XRPC IN */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a data property for the specified program.
    @param[in] cat_handle    The handle for the catalog   {HANDLE}
    @param[in] prog_handle   The handle for the program
    @param[in] prop_num      The property to get.
    @param[in,out] pData     The current data for that property.
          				The length field of the XDATA* parameter that is passed in by the caller is the available space for data as
 						allocated by the caller and should not exceed the maximum length of the property.
  						The value returned is the maximum length of the property and not the length of the actual content.
						DVR_CATALOG is responsible for not using more than the available
						space as specified by that field.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  	DVR_CATALOG_SetPropData(), DVR_CATALOG_GetPropBool(),DVR_CATALOG_GetPropData(),
  		DVR_CATALOG_GetPropString()
*/
XSTATUS DVR_CATALOG_GetPropData(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _in_out_ XDATA          *pData                                         /* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a null-terminated string property for the specified program.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prog_handle   The handle for the program
    @param[in] prop_num      The property to get.
    @param[in] str           The string contained in the property (max length depends on the property) {SIZENULL SIZECONST(XCLIENT_APP_DATA_EXTENDED_LEN)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  DVR_CATALOG_SetPropString(), DVR_CATALOG_GetPropBool(),DVR_CATALOG_GetPropData(),
  		DVR_CATALOG_GetPropNumber(),DVR_CATALOG_GetPropLong(),
		DVR_CATALOG_GetPropShort(),DVR_CATALOG_GetPropChar(),
		DVR_CATALOG_GetPropXI64()
*/
XSTATUS DVR_CATALOG_GetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _out_ XUCHAR         *str                                          /* \XRPC OUT SIZENULL SIZECONST(XCLIENT_APP_DATA_EXTENDED_LEN) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a numeric property for the specified program.
    @param[in] cat_handle    The handle for the catalog. {HANDLE}
    @param[in] prog_handle   The handle for the program.
    @param[in] prop_num      The property to get.
    @param[out] pVal         The value of the given property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  	DVR_CATALOG_SetPropNumber(), DVR_CATALOG_GetPropBool(),DVR_CATALOG_GetPropData(),
	DVR_CATALOG_GetPropString(),,DVR_CATALOG_GetPropLong(),
	DVR_CATALOG_GetPropShort(),DVR_CATALOG_GetPropChar(),
	DVR_CATALOG_GetPropXI64()

    @note The size of the memory referred to by *pVal should be the same as the actual size of the property. For example, if the property
  	is of size #XUSHORT, then the pVal should actually point to an #XUSHORT variable and not to an #XULONG variable.
*/
XSTATUS DVR_CATALOG_GetPropNumber(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XULONG         *pVal                                       /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a Boolean property for the specified program.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prog_handle   The handle for the program
    @param[in] prop_num      The property to get.
    @param[out] pVal         The value of the given property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  DVR_CATALOG_SetPropBool(), DVR_CATALOG_GetPropData(), DVR_CATALOG_GetPropNumber(),
	DVR_CATALOG_GetPropString(),,DVR_CATALOG_GetPropLong(),
	DVR_CATALOG_GetPropShort(),DVR_CATALOG_GetPropChar(),
	DVR_CATALOG_GetPropXI64()
*/
XSTATUS DVR_CATALOG_GetPropBool (
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XBOOL          *pVal                                          /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a char property for the specified program.
@param[in] cat_handle    The handle for the catalog. {HANDLE}
@param[in] prog_handle   The handle for the program.
@param[in] prop_num      The property to get.
@param[out] pVal         The value of the given property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	DVR_CATALOG_SetPropChar(), DVR_CATALOG_GetPropBool(),DVR_CATALOG_GetPropData(),
DVR_CATALOG_GetPropNumber(),DVR_CATALOG_GetPropString(),
DVR_CATALOG_GetPropShort(),DVR_CATALOG_GetPropXI64(),
DVR_CATALOG_GetPropLong()
*/
XSTATUS DVR_CATALOG_GetPropChar(
									 _in_  XCATHANDLE     cat_handle,
									 _in_  XPROGHANDLE prog_handle,
									 _in_  XCATALOG_PROP prop_num,
									 _out_ XUCHAR         *pVal /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a short property for the specified program.
@param[in] cat_handle    The handle for the catalog. {HANDLE}
@param[in] prog_handle   The handle for the program.
@param[in] prop_num      The property to get.
@param[out] pVal         The value of the given property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	DVR_CATALOG_SetPropShort(), DVR_CATALOG_GetPropBool(),DVR_CATALOG_GetPropData(),
DVR_CATALOG_GetPropNumber(),DVR_CATALOG_GetPropString(),
DVR_CATALOG_GetPropChar(),DVR_CATALOG_GetPropXI64(),
DVR_CATALOG_GetPropLong()
*/
XSTATUS DVR_CATALOG_GetPropShort(
									  _in_  XCATHANDLE     cat_handle,
									  _in_  XPROGHANDLE prog_handle,
									  _in_  XCATALOG_PROP prop_num,
									  _out_ XUSHORT         *pVal /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a long property for the specified program.
@param[in] cat_handle    The handle for the catalog. {HANDLE}
@param[in] prog_handle   The handle for the program.
@param[in] prop_num      The property to get.
@param[out] pVal         The value of the given property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	DVR_CATALOG_SetPropLong(), DVR_CATALOG_GetPropShort(),DVR_CATALOG_GetPropBool(),DVR_CATALOG_GetPropData(),
DVR_CATALOG_GetPropNumber(),DVR_CATALOG_GetPropString(),
DVR_CATALOG_GetPropChar(),DVR_CATALOG_GetPropXI64(),
DVR_CATALOG_GetPropLong()
*/
XSTATUS DVR_CATALOG_GetPropLong(
									  _in_  XCATHANDLE		cat_handle,
									  _in_  XPROGHANDLE		prog_handle,
									  _in_  XCATALOG_PROP	prop_num,
									  _out_ XULONG			*pVal /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a XI64 property for the specified program.
@param[in] cat_handle    The handle for the catalog. {HANDLE}
@param[in] prog_handle   The handle for the program.
@param[in] prop_num      The property to get.
@param[out] pVal         The value of the given property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	DVR_CATALOG_SetPropXI64(), DVR_CATALOG_GetPropBool(),DVR_CATALOG_GetPropData(),
DVR_CATALOG_GetPropNumber(),DVR_CATALOG_GetPropString(),
DVR_CATALOG_GetPropChar(),DVR_CATALOG_GetPropShort(),
DVR_CATALOG_GetPropLong()
*/
XSTATUS DVR_CATALOG_GetPropXI64 (
									  _in_ XCATHANDLE cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _out_ XI64 *pVal		/* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Determines if a property has been set for a given program.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated
    @param[in] prop_num      The property to check.
    @param[out] pVal         XTRUE if the property has been set.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_IsPropInitialized(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XBOOL          *pVal                                      /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_prog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Copies properties from one program to another.
    @param[in] cat_handle   The handle for the catalog   {HANDLE}
    @param[in] from_prog_handle  The handle for the item the properties to be copied from
    @param[in] to_prog_handle  The handle for the item the properties to be copied to
    @param[in] options	Copy options
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	@note This function should be used only for the actions specified in the options.

*/
XSTATUS DVR_CATALOG_CopyProperties(XCATHANDLE cat_handle,
										XPROGHANDLE from_prog_handle,
										XPROGHANDLE to_prog_handle,
										XCATALOG_COPY_PROP_OPTIONS options);
/*==========================================================================*/

/*****************************************************************************/
/* DVR_CATALOG deletion functions */

/*===========================================================================*/
/** @brief Deletes a program from XTV Services. This function
 			removes the catalog entry and deletes the video file.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item to be deleted.
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS   In case the program is in the midst of a process (e.g. recording) that cannot
  								be stopped immediately,
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_DeleteAll(), #E_XCATALOG_NOTIFY_PROGRAM_DELETED notification

    @note The deletion process may take 2 -3 seconds if the file is very large.
    @note After calling this function, the item in XTV Services stays with a "deleted" status for a very
  		short interval, until it is fully removed.
	@note In case the program is part of an active Review Buffer (RB event), the event and its content remain a part of
 			the review buffer (if required according to the review buffer rules), but it is no longer considered as booked by the user.

*/
XSTATUS DVR_CATALOG_CommitDeleteItem(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle);
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Deletes all of the programs in the specified catalog.
    @param[in] cat_handle    The handle for the catalog.   {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_CommitDeleteItem()
*/
XSTATUS DVR_CATALOG_DeleteAll (_in_ XCATHANDLE cat_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Register a callback function which will be called before actual deletion
    @param[in] callback callback function requested by client who wants to confirm deletion before actual deletion
	@param[in] cb_name callback function name (for debug purposes, max length: XCATALOG_MAX_HANDLE_DESC_NAME)
	@param[out] cb_handle   The handle for the callback function.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_ContinueDeletion, DVR_CATALOG_CommitDeleteItem, DVR_CATALOG_UnregisterConfirmDeletion
*/
XSTATUS DVR_CATALOG_RegisterConfirmDeletion(_in_ XCATALOG_CONFIRM_DELETION_FUNCTION  callback,  _in_ const XUCHAR * cb_name   /* \XRPC IN SIZENULL SIZECONST(XCATALOG_MAX_HANDLE_DESC_NAME) */, _out_ DELETE_CONFIRMATION_CB_HANDLE * cb_handle   /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Unregister a confirm-deletion callback function
    @param[in] cb_handle   The handle for the callback function.
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_ContinueDeletion, DVR_CATALOG_CommitDeleteItem, DVR_CATALOG_RegisterConfirmDeletion
*/
XSTATUS DVR_CATALOG_UnregisterConfirmDeletion(_in_ DELETE_CONFIRMATION_CB_HANDLE cb_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Called by client that requested E_XCATALOG_CONFIRM_DELETION_STATUS_WAIT before actual deletion of event in order to complete deletion
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
	@param[in] prog_handle   The handle for the program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
XSTATUS DVR_CATALOG_ContinueDeletion(_in_ XCATHANDLE  cat_handle,
							              _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/
/* @} */

/** @addtogroup x37_catalog_data_operations  */
/* @{ */
/*****************************************************************************/
/** DVR_CATALOG disk size functions */
/*!
  @note The sizes returned by these functions depends on the state of the program:
    Recorded          - Actual disk space.
    Booked for record - Estimated disk space.
    Failed to record  - 0.
*/

/*===========================================================================*/
/** @brief Retrieves the percentage of disk space used by the given program.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prog_handle   The handle for the program.
    @param[out] pSize        The % size of the program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see   DVR_CATALOG_GetProgramSize(), DVR_CATALOG_GetRealDuration(), #E_XCATALOG_PROP_PROGRAM_SIZE_KB
*/
XSTATUS DVR_CATALOG_GetProgramSizeInPercentage (
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XUCHAR         *pSize                                         /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the amount of disk space used by the given program.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prog_handle   The handle for the program.
    @param[out] pSize        The size of the program (in KB).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see   DVR_CATALOG_GetProgramSizeInPercentage(), DVR_CATALOG_GetRealDuration(), #E_XCATALOG_PROP_PROGRAM_SIZE_KB

    @note For programs that were actually recorded, the size returned is accurate.
 			For currently recording and booked programs, an estimated size is returned.
	@note In case the program is part of an active Review Buffer (RB event), the size returned is an estimation of the content
 			size after the cut and save operation. Estimation is based on event duration, without including  EITs, guard timse,
 			or the priorites of back-to-back events.
*/
XSTATUS DVR_CATALOG_GetProgramSize (_in_  XCATHANDLE     cat_handle,
                                        _in_  XPROGHANDLE prog_handle,
                                        _out_ XULONG         *pSize               /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the real time recording duration during the recording process.
    @param[in] cat_handle       The handle for the catalog.  {HANDLE}
    @param[in] prog_handle      The handle for the program.
    @param[out] pReal_duration  The real duration of the program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see   DVR_CATALOG_GetProgramSizeInPercentage(), DVR_CATALOG_GetProgramSize(), #E_XCATALOG_PROP_DURATION_REAL

    @note The #E_XCATALOG_PROP_DURATION_REAL property is updated only at
                the end of a recording. Therefore this function is
                the only means for obtaining this information while a recording is in progress.
 	@note In case the event is a part of a file that contains multiple events (e.g. review buffer)
				the total duration of the file that contains the event is returned. The total duration is
				calculated from the time the file started recording.
*/
XSTATUS DVR_CATALOG_GetRealDuration(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XDURATION      *pReal_duration                                 /* \XRPC OUT */);
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_prog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Retrieves the number of PPV items with the same CA Service ID that currently exist in XTV Services.
    @param[in] cat_handle    	   The handle for the catalog. {HANDLE}
    @param[in] prog_handle   	   The handle for the program.
    @param[out] pNum_items		  The pointer to the number of items in XTV Services with the same CA Service ID (including the item in the query).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_GetNumSamePPVItems (
					_in_ 	XCATHANDLE cat_handle,
 					_in_ 	XPROGHANDLE prog_handle,
					_out_ 	XULONG *pNum_items                                 /* \XRPC OUT */ );
/*==========================================================================*/
                                                                                                                                /* \XRPC_OFF */
/*===========================================================================*/
/** @brief Marks a PPV event as a multi-event one, and sets its GMT midnight corrected grace period (NCU only).
    @param[in] cat_handle    	   The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   	   The handle for the PPV program.
    @param[out] corrected_grace_period GMT midnight corrected grace period - in milliseconds.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @note This function is assumed to be called after CATALOG_SetPropData(#E_XCATALOG_PROP_CA_SERV_DATA) is already called.
*/
XSTATUS DVR_CATALOG_SetMultiEventPPV (XCATHANDLE cat_handle _in_,
										   XPROGHANDLE prog_handle _in_,
										   XDURATION corrected_grace_period _in_);
/*==========================================================================*/
                                                                                                                                /* \XRPC_ON */
/* @} */

/** @addtogroup x37_catalog_data_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Returns whether a recording is currently in guard time.
    @param[in] cat_handle    		    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   		    The handle for the program.
    @param[out] pProgram_guard_time   Guard time status of the program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_GetGuardTimeState (
					_in_ XCATHANDLE cat_handle,
					_in_ XPROGHANDLE prog_handle,
					_out_ XCATALOG_GUARD_TIME *pProgram_guard_time                /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_prog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Returns the subtotal of disk space occupied by programs in
  				the catalog, starting from the first item in the catalog
  				until the given item.
    @param[in] cat_handle            The handle for the catalog.  {HANDLE}
    @param[in] prog_handle           The handle for the item in which aggregation should stop.
    @param[out] pAggregate_capacity  The subtotal of disk space occupied (in KB).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_GetSubtotalSizeinKB (
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _out_ XULONG        *pAggregate_capacity                              /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Retrieves the free disk space according to options given.
    @param[in] cat_handle     The handle for the catalog.   {HANDLE}
    @param[in] addDeleted     Adds space marked as deleted to the total free space.
    @param[in] removeBooked   Removes space marked as booked from the total free disk space.
    @param[out] pSize         The free disk space (in KB).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_ApproxedFreeDisk (
            _in_  XCATHANDLE cat_handle,
            _in_  XBOOL      addDeleted,
            _in_  XBOOL      removeBooked,
            _out_ XULONG     *pSize                                              /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the copy index of the last event from a list of selected events to be copied to an external device (e.g, VCR).
    @param[in] cat_handle     The handle for the catalog.  {HANDLE}
    @param[out] pLastIndex    The copy index of the last event.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see #E_XSORT_COPY_INDEX, #E_XCATALOG_PROP_COPY_INDEX

 	This value is used to enable the application to assign a value to the next event that the viewer selects to
 	be copied to the device.
*/
XSTATUS DVR_CATALOG_GetLastCopyIndex (
                _in_  XCATHANDLE cat_handle,
                _out_ XUCHAR     *pLastIndex                                     /* \XRPC OUT */ );
/*==========================================================================*/
                                                                                                            /* \XRPC_OFF */

/*===========================================================================*/
/** @brief Creates files on disk and events in catalog for testing purposes.
    @param[in]    cat_handle       catalog handle   {HANDLE}
    @param[in]    event_prefix   Prefix of event names (only two letters allowed)
             The PSC will add incremental index to each event. e.g. AE1,AE2
    @param[in]    file_prefix   Prefix of filenames(only two letters allowed)
             The PSC will add incremental index to each file. e.g. AF1,AF2
    @param[in,out] num_records   Number of Recording files. Returns the number of actually done.
    @param[in,out] recording_size  Amount of recoding for each file in MB. Returns the last file size.
    @param[in]    quota_type  Where to record - user / system quota. Currently has no affect.
    @param[in]    file_type   fragmented files or normal. @n
             FRAGMENTATION_NORMAL    (XULONG)0 - write the files one after another.  @n
             FRAGMENTATION_REQUIRED  (XULONG)1 - write files intermittently.    @n

    @param[in]    event_status  status of recording (recoded ,part recorded, etc.)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_CreateTestRecordings(XCATHANDLE cat_handle,
                                              XUCHAR *event_prefix                     /* \XRPC IN OUT */ ,
                                              XUCHAR *file_prefix                      /* \XRPC IN OUT */ ,
                                              XULONG *num_records                      /* \XRPC IN OUT */,
                                              XULONG *recording_size                   /* \XRPC IN OUT */,
                                              XULONG quota_type,
                                              XULONG file_type,
                                              XEVENT_STATUS event_status);
/*==========================================================================*/
/* @} */
                                                                                                            /* \XRPC_ON */

/*****************************************************************************/
/* DVR_CATALOG skip points functions */

/** @addtogroup x37_skip_points  */
/* @{ */
/*===========================================================================*/
/** @brief Retrieves the number of skip points set by the viewer for a specified event.
    @param[in] cat_handle    The handle for the catalog. {HANDLE}
    @param[in] prog_handle   The handle for the item.
    @param[out] pNumPoints   The number of skip points set.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_SkipPointGetNum(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XULONG         *pNumPoints                                   /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the offset in the file in milliseconds of the skip point specified.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prog_handle   The handle for the item.
    @param[in] item_index         The index of the skip point.
    @param[out] pDuration    The offset of the skip point in the file
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CATALOG_SkipPointGet(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XULONG         item_index,
            _out_ XDURATION     *pDuration                                     /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Removes a skip point for the specified program.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item.
    @param[in] item_index         The index of the skip point to remove.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  DVR_CATALOG_SkipPointAdd()
*/
XSTATUS DVR_CATALOG_SkipPointRemove(_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XULONG         item_index);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Adds a skip point for the specified program.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item.
    @param[in] current       The offset of the skip point.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_SkipPointRemove()
*/
XSTATUS DVR_CATALOG_SkipPointAdd(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XDURATION      current);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the first skip point whose file offset is more than the given offset.
    @param[in] cat_handle      The handle for the catalog. {HANDLE}
    @param[in] prog_handle     The handle for the item.
    @param[in] current         The current file offset to search from.
    @param[out] pOffset        The offset of the next skip point.
    @param[out] pPoint_index   The index of the above skip point.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_SkipPointGetPrevious()

    Can be used by the EPG for accessing the nearest skip point during playback.
*/
XSTATUS DVR_CATALOG_SkipPointGetNext(
            _in_ XCATHANDLE      cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XDURATION      current,
            _out_ XDURATION      *pOffset                                         /* \XRPC OUT */ ,
            _out_ XLONG          *pPoint_index                                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the last skip point whose file offset is less than the given offset.
    @param[in] cat_handle     The handle for the catalog.  {HANDLE}
    @param[in] prog_handle    The handle for the item.
    @param[in] current        The given offset.
    @param[out] pOffset       The offset of the previous skip point
    @param[out] pPoint_index  The index of this skip point.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_CATALOG_SkipPointGetNext()

    Can be used by the application for accessing the nearest skip point during playback.
*/
XSTATUS DVR_CATALOG_SkipPointGetPrevious(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XDURATION      current,
            _out_ XDURATION      *pOffset                                         /* \XRPC OUT */ ,
            _out_ XLONG          *pPoint_index                                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Checks if the given program is compatible with the present smart card.
    @param[in] cat_handle     The handle for the catalog.  {HANDLE}
    @param[in] prog_handle    The handle for the item.
    @param[out] pResult Result of the compatibility check: XTRUE or XFALSE
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    Can be used by the application for checking if the program is compatible with the present smart card.
    This depends on the  feature XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY. If it is not enabled
    Then the result of the check is always true.
*/
XSTATUS DVR_CATALOG_IsCACompatible(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XBOOL          *is_compatible                                    /* \XRPC OUT */ );
/*==========================================================================*/


/**************************FUNCTIONS INTERNAL TO DVRWRAPPER*****************************/

XSTATUS DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog(void);

XSTATUS DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog(void);

#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
XSTATUS DVRWRAP_CATALOG_SynchroniseRemindersOfPCatalogWithXCatalog(void);
#endif

XSTATUS DVRWRAP_DeleteJobFromPCatalog(XPROGRAM_ID job_prog_id);


#endif /* _DVR_CTLG_H_ */

