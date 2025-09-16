/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

 
  ===========================================================================
   File name: CtlgTollFuncs.c    Author: dshmaya  Date: 07/11/06

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "CtlgToolFuncs.h"
#include "xtv1_037.h"
//#include <stdarg.h>

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XSORT_FUNC_TYPE last_sort_type = E_XSORT_NONE;
static E_XFILTER_FUNC_TYPE last_filter_type = E_XFILTER_EPG_ALL;
/*****************************************************************************\
  \Private functions definitions
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/* General definitions section */


/*===========================================================================*/
/* CtlgTool General functions section */

XSTATUS CtlgTool_test_001_simple_add_vod_item()
{
	XSTATUS				finish_status = XSTATUS_OK;
	XPROGHANDLE         prog_handle;
	XLOCATOR_IP_VOD		ip_vod_loc;
	XSTATUS				status = XSTATUS_OK;
	XBOOL				all_props_were_set = XFALSE,
						is_found = XFALSE;
	
	/* make VOD event locator */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_LOCATOR_IP_VOD_Make(&ip_vod_loc);
	}
	/* add VOD event */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_Add_VodItem(&prog_handle,&ip_vod_loc);
	}
	
	/*check if the event was added */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_FindByIpVodLoc (&prog_handle, &ip_vod_loc , &is_found);
	}
	if(status == XSTATUS_OK && is_found == XFALSE )
	{
		o_printf("Test failed : Event was not Found !!!\n");
		finish_status=XSTATUS_ERROR;
	}

	if(status != XSTATUS_OK || finish_status != XSTATUS_OK )
	{
		o_printf("Test failed :   status = [%d]\n",status);
		finish_status=XSTATUS_ERROR;
	}
	return finish_status;
}


/*===========================================================================*/

XSTATUS CtlgTool_test_002_add_single_vod_item(XPROGHANDLE         *prog_handle_ret)
{
	XSTATUS				finish_status = XSTATUS_OK;
	XPROGHANDLE         prog_handle;
	XLOCATOR_IP_VOD		ip_vod_loc;
	XSTATUS				status = XSTATUS_OK;
	XBOOL				all_props_were_set = XFALSE,
						is_found = XFALSE;
	
	/* make VOD event locator */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_LOCATOR_IP_VOD_Make(&ip_vod_loc);
	}
	/* add VOD event */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_Add_VodItem(&prog_handle,&ip_vod_loc);
	}
	
	/*check if the event was added */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_FindByIpVodLoc (&prog_handle, &ip_vod_loc , &is_found);
	}
	if(status == XSTATUS_OK && is_found == XFALSE )
	{
		o_printf("Test failed : Event was not Found !!!\n");
		finish_status=XSTATUS_ERROR;
	}

	/*set leagle properties for event*/
	if(status == XSTATUS_OK && finish_status==XSTATUS_OK)
	{
		//status = 
		XCtlgTool_set_IpVodItem_properties_leagle_set(&prog_handle , &all_props_were_set);
	}
	/*if(status == XSTATUS_OK && finish_status==XSTATUS_OK && all_props_were_set == XFALSE )
	{
		o_printf("Test failed : One of the props was not Set properly !!!\n");
		finish_status=XSTATUS_ERROR;
	}*/
	if(status != XSTATUS_OK || finish_status != XSTATUS_OK )
	{
		o_printf("Test failed :   status = [%d]\n",status);
		finish_status=XSTATUS_ERROR;
	}else
		*prog_handle_ret = prog_handle;

	return finish_status;
}


/*===========================================================================*/
/** @brief this test calls to the service to disply current catalog view
  */
/*===========================================================================*/
XSTATUS CtlgTool_test_003_display_catalog()
{
	XCATHANDLE			cat_handle;
	XSTATUS				status = XSTATUS_OK;
	XSTATUS				finish_status = XSTATUS_OK;
	
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_GetCatalog_handle (&cat_handle);
	}
	
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_Display_catalog_Items (cat_handle);
	}
	if(status != XSTATUS_OK)
	{
		o_printf("Test failed :   status = [%d]\n",status);
		finish_status = XSTATUS_ERROR;
	}


	return finish_status;
}






/*===========================================================================*/
/** @brief this test calls to the service to delete the current catalog view
  */
XSTATUS CtlgTool_test_004_delete_all_catalog()
/*===========================================================================*/
{
	XSTATUS				status = XSTATUS_OK;
	XCATHANDLE			cat_handle;
	XBOOL				is_all_deleted;
	XSTATUS				finish_status = XSTATUS_OK;


	/*call delete all*/
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_DeleteAll_once(&is_all_deleted);
	}
	if(status == XSTATUS_OK && is_all_deleted == XFALSE )
	{
		o_printf("Test failed :   status = [%d] is_all_deleted = [%d]\n",status,is_all_deleted);
		finish_status=XSTATUS_ERROR;
	}
	/*get handle and display catalog*/
	if(status == XSTATUS_OK && finish_status==XSTATUS_OK)
	{
		status = XCtlgTool_GetCatalog_handle (&cat_handle);
	}
	if(status == XSTATUS_OK && finish_status==XSTATUS_OK)
	{
		status = XCtlgTool_Display_catalog_Items (cat_handle);
	}
	if(status == XSTATUS_OK && finish_status==XSTATUS_OK);
	else
	{
		o_printf("Test failed :   status = [%d]\n",status);
		finish_status = XSTATUS_ERROR;
	}
	
	
	return finish_status;
}
/*===========================================================================*/




/*===========================================================================*/
/** @brief this test add vod item to the catalog, check if the vod item was added, 
  *  and delete this item from the cataloge.
  *  this test also check the functionality of:
  */
XSTATUS CtlgTool_test_101_add_vod_item_and_delete()
/*===========================================================================*/
{
	
	XSTATUS				finish_status = XSTATUS_OK;;
	XPROGHANDLE         prog_handle;
	XLOCATOR_IP_VOD		ip_vod_loc;
	XSTATUS				status = XSTATUS_OK;
	XBOOL				all_props_were_set = XFALSE,
						is_found = XFALSE;
	
	
	/* make VOD event locator */
	status = XCtlgTool_LOCATOR_IP_VOD_Make(&ip_vod_loc);
	
	
	/* add VOD event */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_Add_VodItem(&prog_handle,&ip_vod_loc);
	}
	
	/*check if the event was added */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_FindByIpVodLoc (&prog_handle, &ip_vod_loc , &is_found);
	}
	if(status == XSTATUS_OK && is_found == XFALSE )
	{
		o_printf("Test failed : Event was not Found !!!\n");
		finish_status=XSTATUS_ERROR;
	}

	/*set leagle properties for event*/
	if(status == XSTATUS_OK && finish_status==XSTATUS_OK)
	{
		//status = 
		XCtlgTool_set_IpVodItem_properties_leagle_set(&prog_handle , &all_props_were_set);
	}
	/*if(status == XSTATUS_OK &&  finish_status==XSTATUS_OK && all_props_were_set == XFALSE )
	{
		o_printf("Test failed : One of the props was not Set properly !!!\n");
		finish_status=XSTATUS_ERROR;
	}*/
	
	/* delete VOD Item */
	if(status == XSTATUS_OK && finish_status == XSTATUS_OK )
	{
		status = XCtlgTool_CommitDeleteItem (&prog_handle);
	}

	/* XCATALOG_CommitDeleteItem is asynchronous operation */
	X_NDS_OS_Time_Delay(1000);

	/* check that event is no longer exist in the catalog */
	if(status == XSTATUS_OK && finish_status == XSTATUS_OK )
	{
		status = XCtlgTool_FindByIpVodLoc (&prog_handle, &ip_vod_loc , &is_found);
	}
	if(status == XSTATUS_OK && is_found == XTRUE )
	{
		o_printf("Test failed : Event was found (after it was deleted !!!\n");
		finish_status=XSTATUS_ERROR;
	}
	if(status != XSTATUS_OK || finish_status != XSTATUS_OK )
	{
		o_printf("Test failed :   status = [%d]\n",status);
		finish_status=XSTATUS_ERROR;
	}
		
	return finish_status;
	
} 


/*===========================================================================*/
/** @brief this test add 2 vod item to the catalog, with locator supose to be bad
  *  and delete this item from the cataloge.
  *  this test also check the functionality of:
  */
XSTATUS CtlgTool_test_1012_CATALOG_SetIpVodLoc_error()
/*===========================================================================*/
{
	XSTATUS				finish_status = XSTATUS_OK;;
	XPROGHANDLE         prog_handle;
	XLOCATOR_IP_VOD		ip_vod_loc;
	XSTATUS				status = XSTATUS_OK;
	XBOOL				all_props_were_set = XFALSE,
						is_found = XFALSE;
	
	
	/* make VOD event locator */
	status = XCtlgTool_LOCATOR_IP_VOD_Make_bad1(&ip_vod_loc);
	
	
	/* add VOD event */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_Add_VodItem(&prog_handle,&ip_vod_loc);
	}
	
	/*check if the event was added */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_FindByIpVodLoc (&prog_handle, &ip_vod_loc , &is_found);
	}
	if(status == XSTATUS_OK && is_found == XFALSE )
	{
		o_printf("Test failed : Event was not Found !!!\n");
		finish_status=XSTATUS_ERROR;
	}

		/* make VOD event locator */
	status = XCtlgTool_LOCATOR_IP_VOD_Make_bad2(&ip_vod_loc);
	
	
	/* add VOD event */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_Add_VodItem(&prog_handle,&ip_vod_loc);
	}
	
	/*check if the event was added */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_FindByIpVodLoc (&prog_handle, &ip_vod_loc , &is_found);
	}
	if(status == XSTATUS_OK && is_found == XFALSE )
	{
		o_printf("Test failed : Event was not Found !!!\n");
		finish_status=XSTATUS_ERROR;
	}

	if(status == XSTATUS_OK)
	{
		return finish_status;
	}
	else
		return status;
}



/*===========================================================================*/
/**  @brief this test add regular event to the catalaog, than add vod item to the catalog, check if the vod item was added, and delete this items from the cataloge
  *
  */
XSTATUS CtlgTool_test_102_add_vod_item_after_adding_any_item()
/*===========================================================================*/
{
	
	XSTATUS				finish_status = XSTATUS_OK;
	XPROGHANDLE         prog_handle;
	XLOCATOR_IP_VOD		ip_vod_loc;
	XLOCATOR_EVENT		xloc ;
	XSTATUS				status = XSTATUS_OK;
	XBOOL				all_props_were_set = XFALSE,
						is_found = XFALSE;
	

	status = XCtlgTool_BookRecordingPPV (&prog_handle);
	status = XCtlgTool_BookReminder (&prog_handle);
	status = XCtlgTool_BookRecording (&prog_handle);
	status = XCtlgTool_BookManual (&prog_handle,&xloc);
	
	/* make VOD event locator */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_LOCATOR_IP_VOD_Make(&ip_vod_loc);
	}
	/* add VOD event */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_Add_VodItem(&prog_handle,&ip_vod_loc);
	}
	
	/*check if the event was added */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_FindByIpVodLoc (&prog_handle, &ip_vod_loc , &is_found);
	}
	if(status == XSTATUS_OK && is_found == XFALSE )
	{
		o_printf("Test failed : Event was not Found !!!\n");
		finish_status=XSTATUS_ERROR;
	}

	/*set leagle properties for event*/
	if(status == XSTATUS_OK && finish_status==XSTATUS_OK)
	{
		//status = 
		XCtlgTool_set_IpVodItem_properties_leagle_set(&prog_handle , &all_props_were_set);
	}
	/*if(status == XSTATUS_OK && finish_status==XSTATUS_OK && all_props_were_set == XFALSE )
	{
		o_printf("Test failed : One of the props was not Set properly !!!\n");
		finish_status=XSTATUS_ERROR;
	}*/
	if(status != XSTATUS_OK || finish_status != XSTATUS_OK )
	{
		o_printf("Test failed :   status = [%d]\n",status);
		finish_status=XSTATUS_ERROR;
	}
	

	return finish_status;
	
} 
 



/*===========================================================================*/
/**  @brief this test add regular event to the catalaog, than add vod item to the catalog, check if the vod item was added, and delete this items from the cataloge
  *
  */
XSTATUS CtlgTool_test_103_add_any_item_after_adding_vod_item()
/*===========================================================================*/
{
	
	XSTATUS				finish_status = XSTATUS_OK;
	XPROGHANDLE         prog_handle;
	XLOCATOR_IP_VOD		ip_vod_loc;
	XLOCATOR_EVENT		xloc ;
	XSTATUS				status = XSTATUS_OK;
	XBOOL				all_props_were_set = XFALSE,
						is_found = XFALSE,
						is_all_deleted;

	status = XCtlgTool_FilterSortType (E_XFILTER_EPG_ALL,last_sort_type);

	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_DeleteAll_once(&is_all_deleted);
	}
	if(status == XSTATUS_OK && is_all_deleted == XFALSE )
	{
		o_printf("Test failed :   status = [%d] is_all_deleted = [%d]\n",status,is_all_deleted);
		finish_status=XSTATUS_ERROR;
	}
	/* make VOD event locator */
	if(status == XSTATUS_OK && finish_status==XSTATUS_OK)
	{
		status = XCtlgTool_LOCATOR_IP_VOD_Make(&ip_vod_loc);
	}
	/* add VOD event */
	if(status == XSTATUS_OK && finish_status==XSTATUS_OK)
	{
		status = XCtlgTool_Add_VodItem(&prog_handle,&ip_vod_loc);
	}
	
	/*check if the event was added */
	if(status == XSTATUS_OK && finish_status==XSTATUS_OK)
	{
		status = XCtlgTool_FindByIpVodLoc (&prog_handle, &ip_vod_loc , &is_found);
	}
	if(status == XSTATUS_OK && finish_status==XSTATUS_OK && is_found == XFALSE )
	{
		o_printf("Test failed : Event was not Found !!!\n");
		finish_status=XSTATUS_ERROR;
	}

	/*set leagle properties for event*/
	if(status == XSTATUS_OK && finish_status==XSTATUS_OK)
	{
		//status = 
		XCtlgTool_set_IpVodItem_properties_leagle_set(&prog_handle , &all_props_were_set);
	}
	/*
	if(status == XSTATUS_OK && finish_status==XSTATUS_OK && all_props_were_set == XFALSE )
	{
		o_printf("Test failed : One of the props was not Set properly !!!\n");
		finish_status=XSTATUS_ERROR;
	}*/

	status = XCtlgTool_BookRecordingPPV (&prog_handle);
	status = XCtlgTool_BookReminder (&prog_handle);
	status = XCtlgTool_BookRecording (&prog_handle);
	status = XCtlgTool_BookManual (&prog_handle,&xloc);
	
	if(status != XSTATUS_OK || finish_status != XSTATUS_OK )
	{
		o_printf("Test failed :   status = [%d]\n",status);
		finish_status=XSTATUS_ERROR;
	}
	

	return finish_status;
	
} 

/*===========================================================================*/
/**  @
  *
  */
XSTATUS CtlgTool_test_104_add_vod_item_and_any_item_alternately()
/*===========================================================================*/
{

	XSTATUS				status = XSTATUS_OK;
	if(status == XSTATUS_OK)
	{
		status = CtlgTool_test_102_add_vod_item_after_adding_any_item();
	}
	if(status == XSTATUS_OK)
	{
		status = CtlgTool_test_102_add_vod_item_after_adding_any_item();
	}
	if(status == XSTATUS_OK)
	{
		status = CtlgTool_test_102_add_vod_item_after_adding_any_item();
	}
	if(status == XSTATUS_OK)
	{
		return status;
	}
	else
		return X_ERROR;
}

/*===========================================================================*/
/**  @brief this test check how many events there are in the catalog
  *	  than start a loop that complete the catalog to 1000
  *   than check what happen if adding the 1001 event.
  *   dat the end of the test delete all this entries from the catalog.
  */
XSTATUS CtlgTool_test_105_add_vod_items_until_catalog_reach_1000()
/*===========================================================================*/
{
	XULONG num_items = 0;	
	XSTATUS				finish_status = XSTATUS_OK;
	XPROGHANDLE         prog_handle;
	XLOCATOR_IP_VOD		ip_vod_loc;
	XSTATUS				status = XSTATUS_OK;
	XBOOL				all_props_were_set = XFALSE,
						is_found = XFALSE;
	
	
	if (status == XSTATUS_OK)
	{
		status = XCtlgTool_GetNumItems(&num_items);
	}
	while (status == XSTATUS_OK && finish_status==XSTATUS_OK && num_items <= 1001 )
	{
	
		status = XCtlgTool_LOCATOR_IP_VOD_Make(&ip_vod_loc);
		
		if(status == XSTATUS_OK && finish_status == XSTATUS_OK )
		{
			status = XCtlgTool_Add_VodItem(&prog_handle,&ip_vod_loc);
		}
		
		if(status == XSTATUS_OK && finish_status == XSTATUS_OK )
		{
			status = XCtlgTool_FindByIpVodLoc (&prog_handle, &ip_vod_loc , &is_found);
		
		}
		if(status == XSTATUS_OK && finish_status == XSTATUS_OK && is_found==XFALSE)
		{
			o_printf("Test failed : Event was not Found !!!\n");
			finish_status = XSTATUS_ERROR;
		}
		if(status == XSTATUS_OK && finish_status == XSTATUS_OK)
		{
			//status = 
			XCtlgTool_set_IpVodItem_properties_leagle_set(&prog_handle , &all_props_were_set);
		}
		/*if(status == XSTATUS_OK && finish_status == XSTATUS_OK  && all_props_were_set==XFALSE)
		{
			o_printf("Test failed : One of the props was not Set properly !!!\n");
			finish_status = XSTATUS_ERROR;
		}*/
		if(status == XSTATUS_OK && finish_status == XSTATUS_OK)
		{
			num_items++;
			o_printf("\n\nnum_items = %d\n\n",num_items);
		}
		
		if(status == XSTATUS_OK && finish_status == XSTATUS_OK)
		{
			if ((num_items % 15)==0)
			{
				X_NDS_OS_Time_Delay(1500);
				o_printf("\n\ndelay\n\n");
			}

		}
	}
	o_printf("num of items = %d\n",num_items);
	if(num_items == 1000 && status==XCATALOG_ERR_DB_FULL/*error 36661*/)
	{
		finish_status = XSTATUS_OK;
	}
	else
	{
		o_printf("Test failed :   status = [%d]\n",status);
		finish_status = XSTATUS_ERROR;
	}

	return finish_status;

}


/*===========================================================================*/
/**  @brief this test check how many events there are in the catalog
  *	  than start a loop that complete the catalog to 1000
  *   than check what happen sorting 1000 events.
  *   at the end of the test delete all this entries from the catalog.
  */
XSTATUS CtlgTool_test_1051_sort_1000_events()
/*===========================================================================*/
{
	//XULONG num_items = 0;	
	//XSTATUS				finish_status = XSTATUS_OK;
	//XPROGHANDLE         prog_handle;
	//XLOCATOR_IP_VOD		ip_vod_loc;
	XSTATUS				status = XSTATUS_OK;
	//XBOOL				all_props_were_set = XFALSE,
	//					is_found = XFALSE;
	
	status = CtlgTool_test_105_add_vod_items_until_catalog_reach_1000();
	if (status == XSTATUS_OK)
	{
		status = XCtlgTool_FilterSortType (E_XFILTER_EPG_ALL,E_XSORT_TIME);
	}
	if (status == XSTATUS_OK)
	{
		status = XCtlgTool_FilterSortType (E_XFILTER_EPG_ALL,E_XSORT_ALPHABETICALLY);
	}
	return status;
}


/*===========================================================================*/
/**  @ this test add 10 non vod events then complete the catalog to 1000 events by adding vod items
  *   then filter in only the vod items and delete the current catalog.
  * 
  *   at the end return the filter to EPG_ALL and check that there are 10 events left.
  */
XSTATUS CtlgTool_test_1052_filter_vod_items_out_of_1000_events_and_delete()
/*===========================================================================*/
{
	XULONG num_items = 0;	
	XSTATUS				finish_status = XSTATUS_OK;
	XPROGHANDLE         prog_handle;
	XLOCATOR_IP_VOD		ip_vod_loc;
	XLOCATOR_EVENT		xloc ;
	XSTATUS				status = XSTATUS_OK;
	XBOOL				all_props_were_set = XFALSE,
						is_found = XFALSE,
						is_all_deleted;

	status = XCtlgTool_FilterSortType (E_XFILTER_EPG_ALL,last_sort_type);

	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_DeleteAll_once(&is_all_deleted);
	}
	
	if(status == XSTATUS_OK && is_all_deleted == XFALSE )
	{
		finish_status=XSTATUS_ERROR;
	}

	status = XCtlgTool_BookRecordingPPV (&prog_handle);
	status = XCtlgTool_BookRecording (&prog_handle);
	status = XCtlgTool_BookManual (&prog_handle,&xloc);
	status = XCtlgTool_BookRecordingPPV (&prog_handle);
	status = XCtlgTool_BookRecording (&prog_handle);
	status = XCtlgTool_BookManual (&prog_handle,&xloc);
	status = XCtlgTool_BookRecordingPPV (&prog_handle);
	status = XCtlgTool_BookRecording (&prog_handle);
	status = XCtlgTool_BookManual (&prog_handle,&xloc);
	status = XCtlgTool_BookRecording (&prog_handle);

	if(status == XSTATUS_OK && finish_status == XSTATUS_OK)
	{
		status = CtlgTool_test_105_add_vod_items_until_catalog_reach_1000();
	}
	if (status == XSTATUS_OK && finish_status == XSTATUS_OK)
	{
		status = XCtlgTool_FilterSortType (E_XFILTER_IPVOD,E_XSORT_TIME);
	}
	
	if (status == XSTATUS_OK && finish_status == XSTATUS_OK)
	{
		status = XCtlgTool_DeleteAll_once(&is_all_deleted);
	}
	if (status == XSTATUS_OK && finish_status == XSTATUS_OK)
	{
		status = XCtlgTool_FilterSortType (E_XFILTER_EPG_ALL,last_sort_type);
	}
	if (status == XSTATUS_OK && finish_status == XSTATUS_OK)
	{
		status = XCtlgTool_GetNumItems(&num_items);
		o_printf("num of non vod items is %d \n",num_items);
	}
	if (status == XSTATUS_OK && finish_status == XSTATUS_OK && num_items == 10 );
	else
	{
		finish_status=XSTATUS_ERROR;
	}
	return finish_status;
}

/*===========================================================================*/
/** @brief this test calls XCATALOG_FindByIpVodLoc_with_non_exist_locator
  */
XSTATUS CtlgTool_test_106_XCATALOG_FindByIpVodLoc_with_non_exist_locator()
/*===========================================================================*/
{
	XSTATUS				finish_status = XSTATUS_OK;
	XPROGHANDLE         prog_handle;
	XLOCATOR_IP_VOD		ip_vod_loc;
	XSTATUS				status = XSTATUS_OK;
	XBOOL				is_found = XTRUE;
	
	
	/* create new locator */
	if(status == XSTATUS_OK && finish_status == XSTATUS_OK )
	{
		status = XCtlgTool_LOCATOR_IP_VOD_Make(&ip_vod_loc);
	}
	
	/* check if event with the new locator exist in the catalog */
	if(status == XSTATUS_OK && finish_status == XSTATUS_OK )
	{
		status = XCtlgTool_FindByIpVodLoc (&prog_handle, &ip_vod_loc , &is_found);
	}
	if(status == XSTATUS_OK && is_found == XTRUE )
	{
		o_printf("Test failed : Event was found  !!!\n");
		finish_status=XSTATUS_ERROR;
	}

	if(status != XSTATUS_OK || finish_status != XSTATUS_OK )
	{
		o_printf("Test failed :   status = [%d]\n",status);
		finish_status=XSTATUS_ERROR;
	}

	return finish_status;
}



/*===========================================================================*/
/**  @brief this test set_other_properties_used_for_vod_item
  *
  */
XSTATUS CtlgTool_test_107_set_other_properties_used_for_vod_item()
{




	XSTATUS				status = XSTATUS_OK;
	XBOOL				all_props_were_set = XFALSE;
						
	XSTATUS finish_status = XSTATUS_OK;
	XPROGHANDLE         prog_handle;

	status = CtlgTool_test_002_add_single_vod_item(&prog_handle);

	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_set_IpVodItem_properties_leagle_set(&prog_handle , &all_props_were_set);
	}
	if(status == XSTATUS_OK && finish_status==XSTATUS_OK && all_props_were_set == XFALSE )
	{
		o_printf("Test failed : One of the props was not Set properly !!!\n");
		finish_status=XSTATUS_ERROR;
	}
	if(status != XSTATUS_OK || finish_status != XSTATUS_OK )
	{
		o_printf("Test failed :   status = [%d]\n",status);
		finish_status=XSTATUS_ERROR;
	}
	return finish_status;

}


/*===========================================================================*/
/**  @brief this test set_other_properties_used_for_vod_item
  *
  */
XSTATUS CtlgTool_test_108_set_other_properties_used_for_vod_item_not_leagle()
{
	
	XSTATUS				status = XSTATUS_OK;
	XBOOL				all_props_were_set = XFALSE;
						
	XSTATUS finish_status = XSTATUS_OK;
	XPROGHANDLE         prog_handle;

	status = CtlgTool_test_002_add_single_vod_item(&prog_handle);

	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_set_IpVodItem_properties_leagle_set2(&prog_handle , &all_props_were_set);
	}
	if(status == XSTATUS_OK && finish_status==XSTATUS_OK && all_props_were_set == XFALSE )
	{
		o_printf("Test failed : One of the props was not Set properly !!!\n");
		finish_status=XSTATUS_ERROR;
	}
	if(status != XSTATUS_OK || finish_status != XSTATUS_OK )
	{
		o_printf("Test failed :   status = [%d]\n",status);
		finish_status=XSTATUS_ERROR;
	}
	return finish_status;

}

/*===========================================================================*/
/**  @brief this test check all ligle sorts types, and check that the vod assets are sorted acordingly.
*/
XSTATUS CtlgTool_test_109_check_used_sorts(_in_ XSORT_FUNC_TYPE sort_type)
/*===========================================================================*/
{
	 XCATHANDLE		cat_handle;
	 XSTATUS		finish_status = XSTATUS_OK,
		            status = XSTATUS_OK;
	 last_sort_type = sort_type;

	 status = XCtlgTool_FilterSortType (last_filter_type,sort_type);
	 if(status == XSTATUS_OK && finish_status == XSTATUS_OK )
	 {
		status = XCtlgTool_GetCatalog_handle (&cat_handle);
		status = XCtlgTool_Display_catalog_Items (cat_handle);
	 }
	 else
	 {
		 o_printf("Test failed :   status = [%d]\n",status);
		 finish_status = XSTATUS_ERROR;
	 }

	 return finish_status;
}





/*===========================================================================*/
/**  @brief this test check all filter types, and check that the vod assets are filterd\not filterd acordingly.
  *  @Expected - filtered acording to filter key
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
*/
XSTATUS CtlgTool_test_110_check_filters(_in_ E_XFILTER_FUNC_TYPE filter_type)
/*===========================================================================*/
{
	 XCATHANDLE		cat_handle;
	 XSTATUS		finish_status = XSTATUS_OK,
		            status = XSTATUS_OK;
	 last_filter_type = filter_type;

	 status = XCtlgTool_FilterSortType (filter_type,last_sort_type);
	 if(status == XSTATUS_OK && finish_status == XSTATUS_OK )
	 {
		status = XCtlgTool_GetCatalog_handle (&cat_handle);
		status = XCtlgTool_Display_catalog_Items (cat_handle);
	 }
	 else
	 {
		 o_printf("Test failed :   status = [%d]\n",status);
		 finish_status = XSTATUS_ERROR;
	 }

	 return finish_status;
}




/*===========================================================================*/
/**  @brief this test check adding scenario of adding two events that have the same locator
  *  @Expected - return with error
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
*/
XSTATUS CtlgTool_test_114_add_items_with_same_locator()
/*===========================================================================*/
{
	XSTATUS				finish_status = XSTATUS_OK;;
	XPROGHANDLE         prog_handle;
	XLOCATOR_IP_VOD		ip_vod_loc;
	XSTATUS				status = XSTATUS_OK;
	XBOOL				all_props_were_set = XFALSE,
						is_found = XFALSE;
	/*make locator */

	status = XCtlgTool_LOCATOR_IP_VOD_Make(&ip_vod_loc);
	
	/*add the first vod item */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_Add_VodItem(&prog_handle,&ip_vod_loc);
	}
	/*check if vod item was added*/
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_FindByIpVodLoc (&prog_handle, &ip_vod_loc , &is_found);
	}
	/*set vod item properties*/
	if(status == XSTATUS_OK && is_found == XFALSE )
	{
		finish_status=XSTATUS_ERROR;
	}
	if(status == XSTATUS_OK && finish_status == XSTATUS_OK )
	{
		//status = 
		XCtlgTool_set_IpVodItem_properties_leagle_set(&prog_handle , &all_props_were_set);
	}
	/*if(status == XSTATUS_OK && finish_status == XSTATUS_OK && all_props_were_set == XFALSE )
	{
		finish_status=XSTATUS_ERROR;
	}*/
	/*add another vod item with same locator*/
	if(status == XSTATUS_OK && finish_status == XSTATUS_OK )
	{
		status = XCtlgTool_Add_VodItem(&prog_handle,&ip_vod_loc);
	}
	if(status == XSTATUS_OK && finish_status == XSTATUS_OK )
	{
		o_printf("CtlgTool_Add_VodItem added twice with same locator.\n");
		finish_status = XSTATUS_ERROR;
	}
	else
	if(status == XCATALOG_WARN_PROGRAM_ALREADY_EXIST /*error 3870*/ && finish_status == XSTATUS_OK);
	else
	{
		o_printf("Test failed :   status = [%d]\n",status);
		finish_status = XSTATUS_ERROR;
	}
	
	return finish_status;
	
} 


/*===========================================================================*/
/**  @brief this test check adding scenario of adding two events that have the diffren locator but 
  *   the locator created from the same parameters
  *
  *  @expected :   status == XCATALOG_WARN_PROGRAM_ALREADY_EXIST  
  *  @return status  if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_115_add_items_with_diff_locator_with_same_loc_param()
{
	XSTATUS				finish_status = XSTATUS_OK;;
	XPROGHANDLE         prog_handle;
	XLOCATOR_IP_VOD		ip_vod_loc;
	XSTATUS				status = XSTATUS_OK;
	XBOOL				all_props_were_set = XFALSE,
						is_found = XFALSE;
	/*make locator */

	status = XCtlgTool_LOCATOR_IP_VOD_Make(&ip_vod_loc);
	
	/*add the first vod item */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_Add_VodItem(&prog_handle,&ip_vod_loc);
	}
	/*check if vod item was added*/
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_FindByIpVodLoc (&prog_handle, &ip_vod_loc , &is_found);
	}
	/*set vod item properties*/
	if(status == XSTATUS_OK && is_found == XFALSE )
	{
		finish_status=XSTATUS_ERROR;
	}
	if(status == XSTATUS_OK && finish_status == XSTATUS_OK )
	{
		//status = 
		XCtlgTool_set_IpVodItem_properties_leagle_set(&prog_handle , &all_props_were_set);
	}
	/*
	if(status == XSTATUS_OK && finish_status == XSTATUS_OK && all_props_were_set == XFALSE )
	{
		finish_status=XSTATUS_ERROR;
	}*/
	
	/*add another vod item with new locator which is similar to the first one*/
	if(status == XSTATUS_OK && finish_status == XSTATUS_OK )
	{
		status = XCtlgTool_LOCATOR_IP_VOD_Make_copy(&ip_vod_loc);
	}	
	
	if(status == XSTATUS_OK && finish_status == XSTATUS_OK )
	{
		status = XCtlgTool_Add_VodItem(&prog_handle,&ip_vod_loc);
	}
	if(status == XSTATUS_OK && finish_status == XSTATUS_OK )
	{
		o_printf("CtlgTool_Add_VodItem added twice with same locator.\n");
		finish_status = XSTATUS_ERROR;
	}
	else
	if(status == XCATALOG_WARN_PROGRAM_ALREADY_EXIST /*error 3870*/ && finish_status == XSTATUS_OK);
	else
	{
		o_printf("Test failed :   status = [%d]\n",status);
		finish_status = XSTATUS_ERROR;
	}
	
	return finish_status;

	
} 




/*===========================================================================*/
/**  @brief this test change the tag of mw_ip_vod_ref to XLOCATOR_TYPE_IP_VOD_URI
  *   and call all the functions using mw_ip_vod_ref as follow :
  *  @Expected - return with error 
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
  *
  */
XSTATUS CtlgTool_test_116_change_tag_to_XLOCATOR_TYPE_IP_VOD_URI()
/*===========================================================================*/
{
	
	XSTATUS				finish_status = XSTATUS_OK;
	XPROGHANDLE         prog_handle;
	XLOCATOR_IP_VOD		ip_vod_loc;
	XSTATUS				status = XSTATUS_OK;
	
	/* make VOD event locator with tag = URI */
	status = XCtlgTool_LOCATOR_IP_VOD_Make_URI(&ip_vod_loc);
	
	/* add VOD event */
	if(status == XSTATUS_OK)
	{
		status = XCtlgTool_Add_VodItem(&prog_handle,&ip_vod_loc);
	}
	/*check if the event was added */
	if(status == XCATALOG_ERR_INVALID_PARAMS)
	{
		finish_status = XSTATUS_OK;
	}
	else
	{
		o_printf("Test failed :   status = [%d]\n",status);
		finish_status=XSTATUS_ERROR;
	}
	

	return finish_status;
	
} 
