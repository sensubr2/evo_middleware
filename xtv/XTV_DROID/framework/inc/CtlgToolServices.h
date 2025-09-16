/*****************************************************************************\
 Copyright (C) 2003  : NDS Ltd.

 P R O P R I E T A R Y        C O N F I D E N T I A L

 The copyright of this document is vested in NDS Ltd. without whose prior
 written permission its contents must not be published, adapted
 or reproduced in any form or disclosed or issued to any third party.

 ===========================================================================
 \Purpose:  interface for XCATALOG Services

 ===========================================================================
version: 0.1
\*****************************************************************************/

/************************************************************************/
/* File Name: CtlgToolServices.h                                        */
/*                                                                      */
/* Description: bridge													*/
/*                                                                      */
/* Author: Daniel Shmaya                                                */
/*                                                                      */
/* Date: 1/December/2006                                                */
/*                                                                      */
/************************************************************************/
#ifndef H_CTLGTOOSERVICES_
#define H_CTLGTOOSERVICES_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvser_common.h"
#include "types.h"
#include "xtv1_037.h"
#include "tv_core.h"

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/* General definitions section */





/*===========================================================================================*/
XSTATUS XCtlgTool_Init () ;
/*!<
  \Description Init the catalog test tool and create handle to the catalog test tool.
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
*//*=========================================================================================*/

/*===========================================================================================*/
XSTATUS XCtlgTool_SetCatalog_handle (_in_ XCATHANDLE cat_handle);
/*!<
  \Description Set the catalog test tool handle to a given handle.
  \Parameters
      \in cat_handle The new handle 
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
  \see
  	  XCtlgTool_GetCatalog_handle()
*//*=========================================================================================*/


/*===========================================================================================*/

XSTATUS XCtlgTool_GetCatalog_handle (_out_ XCATHANDLE * cat_handle );
/*!<
  \Description Get the catalog test tool handle.
  \Parameters
	  \out cat_handle  The catalog test tool handle
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
  \see
  	  XCtlgTool_SetCatalog_handle()
*//*=========================================================================================*/


/*===========================================================================================*/

XSTATUS XCtlgTool_add_regular_item_dummy (_out_  XPROGHANDLE	  * prog_handle );
								
/*!<
  \Description Add regular item to the catalog.
  \Parameters
      \out prog_handle  The prog handle that was added
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
 
*//*=========================================================================================*/

/*===========================================================================================*/

XSTATUS XCtlgTool_Add_VodItem (_out_ XPROGHANDLE *prog_handle,
							   _in_  XLOCATOR_IP_VOD *ip_vod_loc);
/*!<
  \Description Add Vod item to the catalog.
  \Parameters
	  \in  ip_vod_loc	locator to add new VodItem
      \out prog_handle  The prog handle that was added
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
  \see
		XCATALOG_AddIpVodItem()
 
*//*=========================================================================================*/


/*===========================================================================================*/
XSTATUS XCtlgTool_BookManual_dummy (_out_ XPROGHANDLE        * prog_handle,
										 _out_ XLOCATOR_EVENT	  * xloc);
/*!<
  \Description Add manual item to the catalog.
  \Parameters
      \out prog_handle  The prog handle that was added
	  \out xloc			locator of the new  manual Item
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
 
*//*=========================================================================================*/							   

/*===========================================================================================*/
XSTATUS XCtlgTool_LOCATOR_IP_VOD_Make(_out_ XLOCATOR_IP_VOD *ip_vod_loc);
/*!<
  \Description Make new IP VOD locator .
  \Parameters
	  \out ip_vod_loc  locator to add new VodItem
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
  \see
		XMW_LOCATOR_MakeIpVod()
 *//*=========================================================================================*/


/*===========================================================================================*/

XSTATUS XCtlgTool_LOCATOR_IP_VOD_Make_copy(_out_ XLOCATOR_IP_VOD *ip_vod_loc);
/*!<
  \Description Make IP VOD locator identical to the last locator made .
  \Parameters
	  \out ip_vod_loc  locator to add new VodItem
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
  \see
		XMW_LOCATOR_MakeIpVod()
 *//*=========================================================================================*/

XSTATUS XCtlgTool_LOCATOR_IP_VOD_Make_bad1(_out_ XLOCATOR_IP_VOD *ip_vod_loc);
XSTATUS XCtlgTool_LOCATOR_IP_VOD_Make_bad2(_out_ XLOCATOR_IP_VOD *ip_vod_loc);

/*===========================================================================================*/

XSTATUS XCtlgTool_FinishProcess (_in_	XPROGHANDLE	prog_handle, 
									  _in_	XBOOL		do_commit);
/*!<
  \Description Finishes processing the changes that have been made to a program since XCATALOG_StartProcess() has been called.
 				This function should be called after an item has been added or after XCATALOG_StartProcess() has been called.
    \Parameters
      \in prog_handle      The handle for the item that was added or changed.
      \in do_commit        Whether changes should be committed (for add - event added) or undone (for add - event removed).
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
  \see
		XCATALOG_FinishProcess()
 *//*=========================================================================================*/




/*===========================================================================================*/
XSTATUS XCtlgTool_set_IpVodItem_properties_leagle_set (_in_  XPROGHANDLE *prog_handle,
													   _out_ XBOOL		 *all_props_were_set);
/*!<
  \Description This function configure ligle set of properties as folow :\n
  	XUCHAR			E_XCATALOG_EVENT_NAME ,\n
					E_XCATALOG_CHANNEL_NAME,\n
	XULONG			E_XCATALOG_FLAGS,\n
					E_XCATALOG_RATING,\n
					E_XCATALOG_DURATION,\n
					E_XCATALOG_DURATION_REAL,\n
					E_XCATALOG_STREAM_DEFINITION_TYPE,\n
					E_XCATALOG_LAST_POSITION;\n
	XBOOL			E_XCATALOG_SCHEDULE_INFO_AVAILABLE,\n
					E_XCATALOG_TAPING_ALLOWED,\n
					E_XCATALOG_OPPV,\n
					E_XCATALOG_PLAYING\n.
    \Parameters
      \in prog_handle      The handle for the item for set properties.
      \out all_props_were_set        Whether all props were set.
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
*//*=========================================================================================*/


/*===========================================================================*/
XSTATUS XCtlgTool_set_IpVodItem_properties_leagle_set2 (_in_  XPROGHANDLE *prog_handle,
													   _out_ XBOOL		 *all_props_were_set);
/*!<
  \Description: set properties of vod item with leagle set of parameters
\*===========================================================================*/


/*===========================================================================================*/
XSTATUS XCtlgTool_CommitDeleteItem (_in_ XPROGHANDLE			* prog_handle);
/*!<
  \Description call function Deletes XCATALOG_CommitDeleteItem to delete given program from the catalog
  \Parameters
      \in prog_handle   The handle for the item to be deleted.
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - #XSTATUS_ASYNCHRONOUS   In case the program is in the midst of a process (e.g. recording) that cannot
  								be stopped immediately,
      - Other #XSTATUS value if an error occurred.
  \see
  		XCATALOG_DeleteAll(), #E_XCATALOG_NOTIFY_PROGRAM_DELETED notification
*//*=========================================================================================*/

/*===========================================================================================*/
XSTATUS XCtlgTool_DeleteAll ( _out_ XBOOL			*is_all_deleted );
/*!<
  \Description Deletes all of the programs in the specified catalog.
  \Parameters
      \out is_all_deleted    Whether all programs were delted.
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
  \see
		XCATALOG_DeleteAll()
	
*//*=========================================================================================*/
XSTATUS XCtlgTool_DeleteAll_once ( _out_ XBOOL			*is_all_deleted )  ;
/*===========================================================================================*/

XSTATUS XCtlgTool_FilterSortType (_in_ XFILTER_FUNC_TYPE	filter_type ,
								  _in_ XSORT_FUNC_TYPE		sort_type);
/*!<
  \Description Filters the items in XTV Services to create a smaller
                catalog, and sorts its contents.
				\NOTE In order to unfilter a filtered catalog, the filter #E_XFILTER_ALL may be used. (This filter is currently
					implemented only in the HOT project).

  \Parameters
      \in filter_type   The criteria used to filter XTV Services items.  #E_XFILTER_NONE if there is no change to the current filter.
      \in sort_type     The criteria to use to sort the catalog items.  #E_XSORT_NONE if there is no change to the current sort.
  \Returns
      - #XSTATUS_OK             Upon successful completion
      - other #XSTATUS value If an error occurred
  \see
		XCATALOG_FilterSortType()
	
*//*=========================================================================================*/

/*===========================================================================================*/
XSTATUS XCtlgTool_Display_catalog_Items (_in_ XCATHANDLE cat_handle);
/*!<
  \Description Display the Catalog items for current view.
  \Parameters
      \in cat_handle   The catalog test tool handle
  \Returns
      - #XSTATUS_OK             Upon successful completion
      - other #XSTATUS value If an error occurred
*//*=========================================================================================*/

/*===========================================================================================*/
XSTATUS XCtlgTool_FindByIpVodLoc (_in_	XPROGHANDLE			* prog_handle,
								  _in_	XLOCATOR_IP_VOD		* ip_vod_loc,
								  _out_ XBOOL				* is_found);
/*!<
	\Description calls XCATALOG_FindByIpVodLoc and check if given program handle is found in the catalog

	\Parameters
		\in prog_handle			to compare to the retrive by XCATALOG_FindByIpVodLoc
		\in Ip_vod_loc			Pointer to the IPVOD locator to find.
		\out is_found			Whether the wanted program handle is found
	\Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value	if an error occurred.
  \see
  	   XCATALOG_FindByIpVodLoc()
*//*=========================================================================================*/

/*===========================================================================================*/
XSTATUS XCtlgTool_GetNumItems(_out_ XULONG *num_items);
/*!<
  \Description Retrieves the number of entries in the given catalog.
  \Parameters
      \out num_items     The number of entries in the given catalog.
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
  \see
		XCATALOG_GetNumItems()
*//*=========================================================================================*/



/*===========================================================================================*/

XSTATUS XCtlgTool_checkFilterType (_in_ XFILTER_FUNC_TYPE	filter_type,
								 _out_ XBOOL				*is_filtered);
/*!<
  \Description not implemented TBD
  \Parameters
	  \in  filter_type
      \out is_filtered     
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
*//*=========================================================================================*/


/*===========================================================================================*/

XSTATUS XCtlgTool_checkSortType (_in_ XSORT_FUNC_TYPE		sort_type,
								 _out_ XBOOL				*is_sorted);
/*!<
  \Description not implemented TBD
  \Parameters
	  \in  sort_type
      \out is_sorted     
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
*//*=========================================================================================*/

/*===========================================================================================*/
XSTATUS XCtlgTool_set_IpVodItem_properties (_in_ XPROGHANDLE *prog_handle,
										   _in_	XUCHAR		*set_EVENT_NAME,
										   _in_	XUCHAR		*set_CHANNEL_NAME,
										   _in_	XULONG		set_FLAGS,
										   _in_	XULONG		set_RATING,
										   _in_	XULONG		set_DURATION,
										   _in_	XULONG		set_DURATION_REAL,
										   _in_	XUCHAR		set_STREAM_DEFINITION_TYPE,
										   _in_	XULONG		set_LAST_POSITION,
										   _in_	XBOOL		set_SCHEDULE_INFO_AVAILABLE,
										   _in_	XBOOL		set_TAPING_ALLOWED,
										   _in_	XBOOL		set_OPPV,
										   _in_	XBOOL		set_PLAYING,
										   _out_ XBOOL		 *all_props_were_set);
/*!<
  \Description set properties of the vod item.
  \Parameters
		\in set_EVENT_NAME
		\in	set_CHANNEL_NAME
		\in	set_FLAGS
		\in	set_RATING
		\in	set_DURATION
		\in	set_DURATION_REAL
		\in	set_STREAM_DEFINITION_TYPE
		\in	set_LAST_POSITION
		\in	set_SCHEDULE_INFO_AVAILABLE
		\in	set_TAPING_ALLOWED
		\in	set_OPPV
		\in	set_PLAYING
		\out all_props_were_set
	    
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
*//*=========================================================================================*/
/*===========================================================================================*/
XSTATUS XCtlgTool_set_IpVodItem_propertie_string(_in_ XCATHANDLE cat_handle,
												 _in_  XPROGHANDLE *prog_handle,
											  _in_  XCATALOG_PROP prop_num,
											  _in_  XUCHAR	*set_string,
											  _out_ XSTATUS *status_set,
											  _out_ XSTATUS *status_get,
											  _out_ XBOOL	*prop_was_set);
/*!<
  \Description set propertie of the vod item.
  \Parameters
		\in prog_handle
		\in	prop_num
		\in	set_string
		\out status_set
		\out status_get
		\out prop_was_set
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
*//*=========================================================================================*/
XSTATUS XCtlgTool_set_IpVodItem_propertie_char(_in_ XCATHANDLE cat_handle,
											   _in_  XPROGHANDLE *prog_handle,
											  _in_  XCATALOG_PROP prop_num,
											  _in_  XUCHAR		set_char,
											  _out_ XSTATUS *status_set,
											  _out_ XSTATUS *status_get,
											  _out_ XBOOL	*prop_was_set);
/*!<
  \Description set propertie of the vod item.
  \Parameters
		\in prog_handle
		\in	prop_num
		\in	set_char
		\out status_set
		\out status_get
		\out prop_was_set
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
*//*=========================================================================================*/
XSTATUS XCtlgTool_set_IpVodItem_propertie_num(_in_ XCATHANDLE cat_handle,
											  _in_  XPROGHANDLE *prog_handle,
											  _in_  XCATALOG_PROP prop_num,
											  _in_  XULONG         set_val,
											  _out_ XSTATUS *status_set,
											  _out_ XSTATUS *status_get,
											  _out_ XBOOL	*prop_was_set);
/*!<
  \Description set propertie of the vod item.
  \Parameters
		\in prog_handle
		\in	prop_num
		\in	set_val
		\out status_set
		\out status_get
		\out prop_was_set
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
*//*=========================================================================================*/
XSTATUS XCtlgTool_set_IpVodItem_propertie_bool(_in_ XCATHANDLE cat_handle,
											   _in_  XPROGHANDLE *prog_handle,
											  _in_  XCATALOG_PROP prop_num,
											  _in_  XBOOL   set_Bool,
											  _out_ XSTATUS *status_set,
											  _out_ XSTATUS *status_get,
											  _out_ XBOOL	*prop_was_set);
/*!<
  \Description set propertie of the vod item.
  \Parameters
		\in prog_handle
		\in	prop_num
		\in	set_Bool
		\out status_set
		\out status_get
		\out prop_was_set
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
/*===========================================================================*/
XSTATUS XCtlgTool_BookPVOD (_out_ XPROGHANDLE  * prog_handle ) ;
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- time
	  \- prog handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/


/*---------------------------------------------------------------------------*/
XSTATUS XCtlgTool_BookRecordingPPV (_out_  XPROGHANDLE	  * prog_handle);
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XSTATUS XCtlgTool_BookReminder (_out_  XPROGHANDLE	  * prog_handle);
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XSTATUS XCtlgTool_BookRecording (_out_  XPROGHANDLE	  * prog_handle);
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/

/*===========================================================================*/

XSTATUS XCtlgTool_BookManual (_out_ XPROGHANDLE        * prog_handle,
										_out_ XLOCATOR_EVENT	 * xloc);
#endif /*H_CTLGTOOLSERVICES_*/

