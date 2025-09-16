/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/************************************************************************/
/* File Name: CtlgToolFuncs.h                                           */
/*                                                                      */
/* Description: bridge													*/
/*                                                                      */
/* Author: Daniel Shmaya                                                */
/*                                                                      */
/* Date: 27/April/2006                                                  */
/*                                                                      */
/************************************************************************/
#ifndef H_CTLGTOOLFUNCS_
#define H_CTLGTOOLFUNCS_

/**
 *
 * Catalog_test_tool Functions
 *
 *
 * @author Daniel Shmaya
 * @version 0.0.1 Draft A
 * @date 30/11/2006
 *
 * This file defines the functions which represent the tests for the Catalog in pull VOD
 *
 */

/** @addtogroup TESTS 
  * 
  *  @{
  */


/*****************************************************************************\
  Include files
\*****************************************************************************/

#include "CtlgToolServices.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/


/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief this test add menual recording item to the catalog, check if the item was added.
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_001_add_regular_item();


/*===========================================================================*/
/**  @brief this test add regular item to the catalog, check if the item was added and delete it.
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_002_add_single_vod_item(XPROGHANDLE         *prog_handle_ret);


/*===========================================================================*/
/**  @brief display the catalog
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_003_display_catalog();

/*===========================================================================*/
/**  @brief delete all the catalog
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_004_delete_all_catalog();


/*===========================================================================*/
/**  @brief display the catalog by ALPHABTICLY sort
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_005_sort_A_Z_catalog();

/*===========================================================================*/
/** @brief this test add vod item to the catalog, check if the vod item was added, and delete this item from the cataloge.\n
  *  this test also check the functionality of:\n
  *  Functions for adding IPVOD items to XCATALOG:\n
  *  1.	XCATALOG_AddIpVodItem, calls functions :\n
  *		1.1.	CATALOG_actualAddIpVodItem\n
  *			1.1.1.	CATALOG_SetIpVodDefaultValues\n
  *			1.1.2	CATALOG_SetIpVodLoc\n
  *
  *	 
  *	Functions dealing with IPVOD XLOCATOR:\n
  *	 2.	XCATALOG_FindByIpVodLoc , calls functions :\n
  *		2.1 CATALOG_isIpVodLocMatchLocator\n
  *			2.1.1	CATALOG_GetIpVodLoc\n
  *		
  *	 delete item from catalog use funcitons:\n
  *	 1.	CATALOG_GetInternalHandle()\n
  *	 2.	XCATALOG_CommitDeleteItem()\n
  *	 3.	XCATALOG_FindByIpVodLoc()\n
  *
  *  -Expected item was added successfuly and deleted successfuly\n
  *	 -verification that item was added done by XCATALOG_FindByIpVodLoc\n
  *	 -verification that item was deleted done by XCATALOG_FindByIpVodLoc\n  	
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_101_add_vod_item_and_delete(); 



/*===========================================================================*/
/** @brief this test check the CATALOG_SetIpVodLoc function.\n
  *	 calls CATALOG_SetIpVodLoc each time with diffren error as follow :\n
  * - wrong cat_handle\n
  *	- wrong prog_handle\n
  *	- ip_vod_loc, with wrong values\n
  *
  *  @Expected - function return with status error for each call.
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_1012_CATALOG_SetIpVodLoc_error();

/*===========================================================================*/
/**  @brief this test add regular event to the catalaog, than add vod item to the catalog, check if the vod item was added, and delete this items from the cataloge\n
  *	 do the same for PPV event\n
  *  do the same for MR event\n
  *  do the same for pvod\n
  *  do the same with reminder\n
  *  at the end of the test delete all this entries from the catalog.\n 	
  *
  *  @Expected - item was added successfuly\n
  *  @verification that item was added done by XCATALOG_FindByIpVodLoc\n
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred\n
  *
  */
XSTATUS CtlgTool_test_102_add_vod_item_after_adding_any_item(); 



/*===========================================================================*/
/**  @brief this test add vod item to the catalaog, than add regular item to the catalog, check if the vod item was added, and delete this items from the cataloge\n
  *	  do the same for PPV event\n
  *   do the same for MR event\n
  *   do the same for pvod\n
  *   do the same with reminder\n
  *   at the end of the test delete all this entries from the catalog. 	\n
  *
  *  @Expected - item was added successfuly\n
  *  @verification that item was added done by XCATALOG_FindByIpVodLoc\n
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_103_add_any_item_after_adding_vod_item();


/*===========================================================================*/
/**  @brief this test add vod item and any item alternately\n
  *	  do the same for PPV event\n
  *   do the same for MR event\n
  *   do the same for pvod\n
  *   do the same with reminder\n
  *   at the end of the test delete all this entries from the catalog. 	\n
  *
  *  @Expected - item was added successfuly\n
  *  @verification that item was added done by XCATALOG_FindByIpVodLoc \n
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_104_add_vod_item_and_any_item_alternately();



/*===========================================================================*/
/**  @brief this test check how many events there are in the catalog\n
  *	  than start a loop that complete the catalog to 1000\n
  *   than check what happen if adding the 1001 event.\n
  *   dat the end of the test delete all this entries from the catalog.\n
  *
  *  @Expected - item was added successfuly (some othe item get deleted)\n
  *  @verification that item was added done by XCATALOG_FindByIpVodLoc\n
  *  @verification of the number of items curently in the catalog done by XCATALOG_GetNumItems \n
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_105_add_vod_items_until_catalog_reach_1000();



/*===========================================================================*/
/**  @brief this test check how many events there are in the catalog\n
  *	  than start a loop that complete the catalog to 1000\n
  *   than check what happen sorting 1000 events.\n
  *   at the end of the test delete all this entries from the catalog.\n
  */
XSTATUS CtlgTool_test_1051_sort_1000_events();
/*===========================================================================*/


/*===========================================================================*/
/**  @ this test add 10 non vod events then complete the catalog to 1000 events by adding vod items\n
  *   then filter in only the vod items and delete the current catalog.\n
  * 
  *   at the end return the filter to EPG_ALL and check that there are 10 events left.\n
  */
XSTATUS CtlgTool_test_1052_filter_vod_items_out_of_1000_events_and_delete();
/*===========================================================================*/


/** @brief this test calls XCATALOG_FindByIpVodLoc_with_non_exist_locator\n
  *
  *  @Expected -	pNum_items_found  == 0\n
  *			  
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_106_XCATALOG_FindByIpVodLoc_with_non_exist_locator();

/*===========================================================================*/
/**  @brief this test check the general properties used for vod item\n
  *	  E_XCATALOG_PROP_EVENT_NAME\n
  *	  E_XCATALOG_PROP_CHANNEL_NAME\n
  *	  E_XCATALOG_PROP_FLAGS\n
  *	  E_XCATALOG_PROP_RATING\n
  *	  E_XCATALOG_PROP_DURATION\n
  *	  E_XCATALOG_PROP_DURATION_REAL\n
  *	  E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE\n
  *	  E_XCATALOG_PROP_STREAM_DEFINITION_TYPE - \n
  *	  E_XCATALOG_PROP_TAPING_ALLOWED - FALSE\n
  *	  E_XCATALOG_PROP_OPPV - FALSE\n
  *
  *  @Expected - item was set successfuly with new values\n
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_107_set_other_properties_used_for_vod_item();


/*===========================================================================*/
/**  @brief this test check the general properties used for vod item\n
  *	  E_XCATALOG_PROP_EVENT_NAME\n
  *	  E_XCATALOG_PROP_CHANNEL_NAME\n
  *	  E_XCATALOG_PROP_FLAGS\n
  *	  E_XCATALOG_PROP_RATING\n
  *	  E_XCATALOG_PROP_DURATION\n
  *	  E_XCATALOG_PROP_DURATION_REAL\n
  *	  E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE\n
  *	  E_XCATALOG_PROP_STREAM_DEFINITION_TYPE - \n
  *	  E_XCATALOG_PROP_TAPING_ALLOWED - FALSE\n
  *	  E_XCATALOG_PROP_OPPV - FALSE\n
  *
  *  @Expected - item was set successfuly with new values\n
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_108_set_other_properties_used_for_vod_item_not_leagle();


/*===========================================================================*/
/**  @brief this test check all ligle sorts types, and check that the vod assets are sorted acordingly.
  *   
  *	   E_XSORT_NONE=0,  -  No sort is supplied. 
  *	   E_XSORT_ALPHABETICALLY -  Sort alphabetically by event name.
  *	   E_XSORT_COPY_INDEX - 
  *	   E_XSORT_TIME - 
  *	   E_XSORT_TIME_EXTENDED - 
  *	   E_XSORT_VISIBILITY_WINDOW:
  *	   E_XSORT_BOX_OFFICE_AZ:
  *
  *
  *  @Expected - sorted acording to sort key
  *  @verification by algorithem to check each sort functionality.
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_109_check_used_sorts(_in_ XSORT_FUNC_TYPE sort_type);

/*===========================================================================*/
/**  @brief this test check not ligle  sorts types, and check that assert occured.
  *
  *  @Expected - sorted acording to sort key
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_1091_check_not_used_sorts();
/*===========================================================================*/
/**  @brief this test check all filter types, and check that the vod assets are filterd\not filterd acordingly.
  *	  
  *    enum XFILTER_FUNC_TYPE :
  *	   E_XFILTER_NONE = 0 - Do not filter the catalog.
  *	   
  *	   E_XFILTER_HIDDEN_ONLY - Filter only programs that are marked as hidden (the opposite of #E_XFILTER_HIDDEN) 
  *	   E_XFILTER_RECORDED - Filter only programs that are on the disk. 
  *	   E_XFILTER_BOOKED - Filter only programs in XTV Services that are not on the disk. 
  *	   E_XFILTER_RECORD - Filter all programs that are within the record category (past, present, future).
  *	   E_XFILTER_REMIND - Filter all programs that are within the remind category (past, present, future). 
  *	   E_XFILTER_SCHEDULE_EVENTS-  Filter all programs that were booked by clients and come from the schedule. Note that this excludes review buffer and manual recording programs. 
  *	   E_XFILTER_VIEWED -Filter all viewed programs 
  *	   E_XFILTER_IPPV - Filter all IPPV programs. 
  *	   E_XFILTER_MANUAL_RECORD - Filter all programs that are marked as manual recordings.
  *	   E_XFILTER_NO_FOREGROUND - Filter only background recording programs that are not marked as hidden.
  *	   E_XFILTER_ON_DEMAND_BOX_OFFICE - Contain ON_DEMAND events to be shown in box office screens.
  *	   								 In order to filter according to specific subgenre, set the subgenre by calling XCATALOG_SetFilterData().
  *	   								 (0 = all subgenres) 
  *	   E_XFILTER_ON_DEMAND - Contain events to be shown in ON_DEMAND planner.
  *	   					  In order to filter according to specific genre, set the by calling XCATALOG_SetFilterData(). (0 = all genres) 
  *	   E_XFILTER_ALL - Filter nothing, all programs are included.
  *   also check the new filters added :
  *   E_XFILTER_EPG_ALL - Filters in all programs which are relevant to the EPG.
  *   E_XFILTER_XTV_ALL:
  *   E_XFILTER_BROADCAST - Filters in all broadcasted programs - programs that reach the STB via satellite cable.
  *   E_XFILTER_IPVOD - Filter in IP-VOD programs.
  *
  *  @Expected - filtered acording to filter key
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_110_check_filters(_in_ E_XFILTER_FUNC_TYPE filter_type);



/*===========================================================================*/
/**  @brief Some of the filters used by EPG only were change to include PullVOD items:
  *   E_XFILTER_HIDDEN - Filter only programs that are not marked as hidden. 
  *   E_XFILTER_HIDDEN_NO_OTHER_FG
  *
  *  @Expected - filtered acording to filter key
  * 
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_112_check_changed_filters();




/*===========================================================================*/
/**  @brief this test check adding scenario of adding two events that have the same locator
  *
  *  @Expected - return with error
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_114_add_items_with_same_locator();


/*===========================================================================*/
/**  @brief this test check adding scenario of adding two events that have the diffren locator but 
  *   the locator created from the same parameters
  *
  *  @expected :   ??????
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_115_add_items_with_diff_locator_with_same_loc_param();

/*===========================================================================*/
/**  @brief this test change the tag of mw_ip_vod_ref to XLOCATOR_TYPE_IP_VOD_URI
  *   and call all the functions using mw_ip_vod_ref as follow :
  *
  *   - CATALOG_GetIpVodLoc
  *   - CATALOG_SetIpVodLoc
  * 
  *
  *  @Expected - return with error 
  *
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_116_change_tag_to_XLOCATOR_TYPE_IP_VOD_URI();

/** @} 
    * End of group belonging
    */
#endif /*H_CTLGTOOLFUNCS_*/


	
