/************************************************************************/
/* File Name: ctlgtest.c                                                 */
/*                                                                      */
/* Description: Native COde												*/
/*                                                                      */
/* Author: Daniel Shmaya
/*                                                                      */
/* Date: 1/Jenuary/2007                                                  */
/*                                                                      */
/************************************************************************/



#include "ctlgtest.h"
#include "XOtvCh.h"
#include "NDeclare.h"
#include "ODeclare.h"
#include "bridge_common.h"
#include "xtvser_common.h"
#include "types.h"
#include "xtv1_037.h"
#include "CtlgToolFuncs.h"

//#define  LAST -1;
//#define  MAX_TEST_NUMBER 100;

extern XULONG XDEBUG_API_level_flags_mask;

typedef	enum{MAIN,SORT,FILTER_OLD,FILTER_NEW,RUN_ALL} MENU_STATE;

void PRINT_TESTS_MENU (); 
void PRINT_SORT_MENU ();
void PRINT_OLD_FILTER_MENU ();
void PRINT_NEW_FILTER_MENU ();
void PRINT_START(char *msg);
void PRINT_FINISH(XSTATUS status , char *msg);

XSTATUS call_test_acording_to_selection(int test_select);
XSTATUS call_sort_acording_to_selection(int test_select);
XSTATUS call_filter_old_acording_to_selection(int test_select);
XSTATUS call_filter_new_acording_to_selection(int test_select);
XSTATUS perform_all_tests();
XSTATUS perform_all_sorts();
XSTATUS perform_all_new_filters();
XSTATUS perform_all_old_filters();

static MENU_STATE menu_state = MAIN;


/*===========================================================================*/
/**  @brief this is the main function which get the sent key by the remote control
  *  
*/
int sendKey2Native(int key)
/*===========================================================================*/
{
	XPROGHANDLE  prog_handle;
	XSTATUS		 status;
	static int first_time = 1;
	static int test_select = 0;
	
	if (first_time==1)
	{
		XCtlgTool_Init();
		o_printf("First Time\n");
		PRINT_TESTS_MENU();
		first_time=0;
	}

	switch(key)
	{
	
		case 28: /* RED */
		{
			o_printf("add new vod item!!!\n");
			status = CtlgTool_test_001_simple_add_vod_item();
			break;
		}
		case 29: /*'Green'*/
		{
			o_printf("display the catalog !!!\n");
			status = CtlgTool_test_003_display_catalog();
			break;
		}
		case 30: /*'blue'*/
		{
			PRINT_START("delete_all_catalog");
			status = CtlgTool_test_004_delete_all_catalog();
			PRINT_FINISH(status,"delete_all_catalog");
			break;
		}
		case 31: /*'yellow'*/
		{
			PRINT_START("CtlgTool_test_002_add_single_vod_item");
			status = CtlgTool_test_002_add_single_vod_item(&prog_handle);
			PRINT_FINISH(status,"CtlgTool_test_002_add_single_vod_item");
			break;
		}
		case 19: /* Record key*/
		{
			PRINT_START("perform_all_tests");
			status = perform_all_tests();
			PRINT_FINISH(status,"perform_all_tests");
			break;
		}
		case 48:/*0*/
		{			
			if(test_select>0)
			{
				test_select*=10;				
			}
			o_printf("0");
			break;
		}
	    
	    case 49: /*1*/
		{
			test_select = (10*test_select) + 1;
			o_printf("1");
			break;
		}
	    case 50: /*2 */
		{
			test_select = (10*test_select) + 2;
			o_printf("2");
			break;
		}
			
	    case 51: /*3 */
		{

			test_select = (10*test_select) + 3;
			o_printf("3");
		 	break;
		}
	    case 52: /* 4 */
		{
			test_select = (10*test_select) + 4;	
			o_printf("4");
			break;
		}
		case 53: /* 5 */
		{
			test_select = (10*test_select) + 5;	
			o_printf("5");
		  	break;
		}
		case 54: /* 6 */
		{
			test_select = (10*test_select) + 6;	
			o_printf("6");
			break;
		}
		case 55: /* 7 */
		{
			test_select = (10*test_select) + 7;	
			o_printf("7");
			break;
		}
		case 56: /* 8 */
		{
			test_select = (10*test_select) + 8;	
			o_printf("8");
			break;
		}
		case 57: /* 9 */
		{
			test_select = (10*test_select) + 9;	
			o_printf("9");
			break;
		}
		case 13: /* select */
		{
			o_printf("\nTest selected = %d - ",test_select);
			if(menu_state == MAIN)
			{
				call_test_acording_to_selection(test_select);
			}else
			if(menu_state == SORT)
			{
				call_sort_acording_to_selection(test_select);
				menu_state = MAIN;
			}else
			if(menu_state == FILTER_OLD)
			{
				call_filter_old_acording_to_selection(test_select);
				menu_state = MAIN;
			}else
			if(menu_state == FILTER_NEW)
			{
				call_filter_new_acording_to_selection(test_select);
				menu_state = MAIN;
			}
			test_select=0;
			break;
		}
		default:
			o_printf("sendKey2Native, key=%d!!!\n",key);
	}
	return 0;
}


/*===========================================================================*/
/**  @brief the function get a test number and call the test
   *  @return XSTATUS_OK if completed successfully, other status value if error occurred
*/
XSTATUS call_test_acording_to_selection(int test_select)
/*===========================================================================*/
{
	XSTATUS status = X_OK;
	XPROGHANDLE  prog_handle;
	switch(test_select)
	{
		case 1: 
		{
			PRINT_START("Reset filter and sort to 'E_XFILTER_EPG_ALL' and 'E_XSORT_TIME'\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_EPG_ALL);
			PRINT_FINISH(status,"Reset filter");
			status = CtlgTool_test_109_check_used_sorts(E_XSORT_TIME);
			PRINT_FINISH(status,"Reset sort");
			break;
		}
		case 2: 
		{
			PRINT_START("CtlgTool_test_002_add_single_vod_item");
			status = CtlgTool_test_002_add_single_vod_item(&prog_handle);
			PRINT_FINISH(status,"CtlgTool_test_002_add_single_vod_item");
			break;
		}
		case 3: 
		{
			PRINT_START("CtlgTool_test_003_display_catalog");
			status = CtlgTool_test_003_display_catalog();
			PRINT_FINISH(status,"CtlgTool_test_003_display_catalog");
			break;
		}
		case 4:
		{
			PRINT_START("CtlgTool_test_004_delete_all_catalog");
			status = CtlgTool_test_004_delete_all_catalog();
			PRINT_FINISH(status,"CtlgTool_test_004_delete_all_catalog");
			break;
		}
		case 101: 
		{
			PRINT_START("CtlgTool_test_101_add_vod_item_and_delete");
			status = CtlgTool_test_101_add_vod_item_and_delete();
			PRINT_FINISH(status,"CtlgTool_test_101_add_vod_item_and_delete");
			break;
		}
		case 1012: 
		{
			PRINT_START("CtlgTool_test_1012_CATALOG_SetIpVodLoc_error");
			status = CtlgTool_test_1012_CATALOG_SetIpVodLoc_error();
			PRINT_FINISH(status,"CtlgTool_test_1012_CATALOG_SetIpVodLoc_error");
			break;
		}
		case 102:
		{
			PRINT_START("CtlgTool_test_102_add_vod_item_after_adding_any_item");
			status = CtlgTool_test_102_add_vod_item_after_adding_any_item();
			PRINT_FINISH(status,"CtlgTool_test_102_add_vod_item_after_adding_any_item");
			break;
		}
		case 103:
		{
			PRINT_START("CtlgTool_test_103_add_any_item_after_adding_vod_item");
			status = CtlgTool_test_103_add_any_item_after_adding_vod_item();
			PRINT_FINISH(status,"CtlgTool_test_103_add_any_item_after_adding_vod_item");
			break;
		}
		case 104:
		{
			PRINT_START("CtlgTool_test_104_add_vod_item_and_any_item_alternately");
			status = CtlgTool_test_104_add_vod_item_and_any_item_alternately();
			PRINT_FINISH(status,"CtlgTool_test_104_add_vod_item_and_any_item_alternately");
			break;
		}
		case 105:
		{
			PRINT_START("CtlgTool_test_105_add_vod_items_until_catalog_reach_1000");
			status = CtlgTool_test_105_add_vod_items_until_catalog_reach_1000();
			PRINT_FINISH(status,"CtlgTool_test_105_add_vod_items_until_catalog_reach_1000");
			break;
		}
		case 1051:
		{
			PRINT_START("CtlgTool_test_1051_sort_1000_events");
			status = CtlgTool_test_1051_sort_1000_events();
			PRINT_FINISH(status,"CtlgTool_test_1051_sort_1000_events");
			break;
		}
		case 1052:
		{
			PRINT_START("CtlgTool_test_1052_filter_vod_items_out_of_1000_events_and_delete");
			status = CtlgTool_test_1052_filter_vod_items_out_of_1000_events_and_delete();
			PRINT_FINISH(status,"CtlgTool_test_1052_filter_vod_items_out_of_1000_events_and_delete");
			break;
		}
		case 106: 
		{
			PRINT_START("CtlgTool_test_106_XCATALOG_FindByIpVodLoc_with_non_exist_locator");
			status = CtlgTool_test_106_XCATALOG_FindByIpVodLoc_with_non_exist_locator();
			PRINT_FINISH(status,"CtlgTool_test_106_XCATALOG_FindByIpVodLoc_with_non_exist_locator");
			break;
		}
		case 107: 
		{
			PRINT_START("CtlgTool_test_107_set_other_properties_used_for_vod_item");
			status = CtlgTool_test_107_set_other_properties_used_for_vod_item();
			PRINT_FINISH(status,"CtlgTool_test_107_set_other_properties_used_for_vod_item");
			break;
		}
		case 108: 
		{
			PRINT_START("CtlgTool_test_108_set_other_properties_used_for_vod_item_not_leagle");
			status = CtlgTool_test_108_set_other_properties_used_for_vod_item_not_leagle();
			PRINT_FINISH(status,"CtlgTool_test_108_set_other_properties_used_for_vod_item_not_leagle");
			break;
		}
		case 109:
		{
			menu_state = SORT;
			PRINT_SORT_MENU ();
			break;
		}
		case 1091:
		{
			PRINT_START("perform_all_sorts");
			status = perform_all_sorts();
			PRINT_FINISH(status,"perform_all_sorts");
			break;
		}
		case 110:
		{
			menu_state = FILTER_OLD;
			PRINT_OLD_FILTER_MENU ();
			break;
		}
		case 1101:
		{
			PRINT_START("perform_all_old_filters");
			status = perform_all_old_filters();
			PRINT_FINISH(status,"perform_all_old_filters");
			break;
		}
		case 111:
		{
			menu_state = FILTER_NEW;
			PRINT_NEW_FILTER_MENU ();
			break;
		}
		case 1111:
		{
			PRINT_START("perform_all_new_filters");
			status = perform_all_new_filters();
			PRINT_FINISH(status,"perform_all_new_filters");
			break;
		}
		case 114:
		{
			PRINT_START("CtlgTool_test_114_add_items_with_same_locator");
			status = CtlgTool_test_114_add_items_with_same_locator();
			PRINT_FINISH(status,"CtlgTool_test_114_add_items_with_same_locator");
			break;
		}
		case 115:
		{
			PRINT_START("CtlgTool_test_115_add_items_with_diff_locator_with_same_loc_param");
			status = CtlgTool_test_115_add_items_with_diff_locator_with_same_loc_param();
			PRINT_FINISH(status,"CtlgTool_test_115_add_items_with_diff_locator_with_same_loc_param");
			break;
		}
		case 116:
		{
			PRINT_START("CtlgTool_test_116_change_tag_to_XLOCATOR_TYPE_IP_VOD_URI");
			status = CtlgTool_test_116_change_tag_to_XLOCATOR_TYPE_IP_VOD_URI();
			PRINT_FINISH(status,"CtlgTool_test_116_change_tag_to_XLOCATOR_TYPE_IP_VOD_URI");
			break;
		}
		default :
			o_printf("test doesn't exist!!!\n");

	}
	if (menu_state==MAIN)
		PRINT_TESTS_MENU();

	return status;
}


/*===========================================================================*/
/**  @brief the function call all configured tests to run one after another
  *  @Expected - filtered acording to filter key
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
*/
XSTATUS perform_all_tests()
/*===========================================================================*/
{
	XSTATUS ret_status = X_OK;
	XSTATUS status[100];
	int test_number[100] = {2,3,4,101,1012,102,103,104,105,1051,1052,106,107,108,114,115,116,-1};
	menu_state = RUN_ALL;
	int i=0;
	while (test_number[i] != -1)
	{
		status[i] = call_test_acording_to_selection(test_number[i]);
		i++;
	}
	i=0;
	o_printf("\n\n\n Tests Result\n=============\n");
	while (test_number[i] != -1)
	{
		if (status[i] == XSTATUS_OK)
		{
			o_printf("test [%d] finished with status OK !!!\n",test_number[i]);
		}
		else
		{
			o_printf("test [%d] finished with status FAILED  !!!\n",test_number[i]);
			ret_status = X_ERROR;
		}
		i++;
	}
	menu_state = MAIN;
	call_test_acording_to_selection(0);
	return ret_status;
}


/*===========================================================================*/
/**  @brief the function call all configured tests to run one after another
  *  @Expected - filtered acording to filter key
  *  @return XSTATUS_OK if completed successfully, other status value if error occurred
*/
XSTATUS perform_all_sorts()
/*===========================================================================*/
{
	XSTATUS ret_status = X_OK;
	XSTATUS status[10];
	int sort_number[10] = {E_XSORT_NONE,E_XSORT_ALPHABETICALLY,E_XSORT_COPY_INDEX,E_XSORT_TIME,
						   E_XSORT_TIME_EXTENDED,E_XSORT_VISIBILITY_WINDOW,E_XSORT_BOX_OFFICE_AZ,-1};
			
	menu_state = RUN_ALL;
	int i=0;
	while (sort_number[i] != -1)
	{
		status[i] = call_sort_acording_to_selection(i+1);
		i++;
	}
	i=0;
	o_printf("\n\n\n  Sort status Result\n================\n");
	while (sort_number[i] != -1)
	{
		if (status[i] == XSTATUS_OK)
		{
			o_printf("sort [%d] finished with status OK !!!\n",i+1);
		}
		else
		{
			o_printf("sort [%d] finished with status FAILED  !!!\n",i+1);
			ret_status = X_ERROR;
		}
		i++;
	}
	menu_state = MAIN;
	return ret_status;
		
}

XSTATUS perform_all_old_filters()
/*===========================================================================*/
{
	XSTATUS ret_status = X_OK;
	XSTATUS status[25];
	int filter_number[25] = {E_XFILTER_NONE,E_XFILTER_HIDDEN_ONLY,E_XFILTER_RECORDED,E_XFILTER_BOOKED,
						   E_XFILTER_RECORD,E_XFILTER_REMIND,E_XFILTER_SCHEDULE_EVENTS,E_XFILTER_VIEWED,
						   E_XFILTER_IPPV,E_XFILTER_MANUAL_RECORD,E_XFILTER_NO_FOREGROUND,
						   E_XFILTER_ON_DEMAND_BOX_OFFICE,E_XFILTER_ALL,-1};
			
	menu_state = RUN_ALL;
	int i=0;
	while (filter_number[i] != -1)
	{
		status[i] = call_filter_old_acording_to_selection(i+1);
		i++;
	}
	i=0;
	o_printf("\n\n\n  Old Filters status Result\n===============================\n");
	while (filter_number[i] != -1)
	{
		if (status[i] == XSTATUS_OK)
		{
			o_printf("Filter [%d] finished with status OK !!!\n",i+1);
		}
		else
		{
			o_printf("Filter [%d] finished with status FAILED  !!!\n",i+1);
			ret_status = X_ERROR;
		}
		i++;
	}
	menu_state = MAIN;
	return ret_status;
		
}

XSTATUS perform_all_new_filters()
/*===========================================================================*/
{
	XSTATUS ret_status = X_OK;
	XSTATUS status[25];
	int filter_number[25] = {E_XFILTER_EPG_ALL,0,E_XFILTER_BROADCAST,E_XFILTER_IPVOD,E_XFILTER_HIDDEN_NO_OTHER_FG,E_XFILTER_HIDDEN,-1};
			
	menu_state = RUN_ALL;
	int i=0;
	while (filter_number[i] != -1)
	{
		status[i] = call_filter_new_acording_to_selection(i+1);
		i++;
	}
	i=0;
	o_printf("\n\n\n  New Filters status Result\n===============================\n");
	while (filter_number[i] != -1)
	{
		if (status[i] == XSTATUS_OK)
		{
			o_printf("Filter [%d] finished with status OK !!!\n",i+1);
		}
		else
		{
			o_printf("Filter [%d] finished with status FAILED  !!!\n",i+1);
			ret_status = X_ERROR;
		}
		i++;
	}
	menu_state = MAIN;
	return ret_status;
		
}
/*===========================================================================*/
/**  @brief the function get sort from the user and call sort the right soert function
  *  
*/
XSTATUS  call_sort_acording_to_selection(int test_select)
/*===========================================================================*/
{
    XSTATUS status = X_OK;
	switch(test_select)
	{
		case 1: 
		{
			o_printf("E_XSORT_NONE sort was selected !!!\n");
			status = CtlgTool_test_109_check_used_sorts(E_XSORT_NONE);
			break;
		}
		case 2:
		{
			o_printf("E_XSORT_ALPHABETICALLY sort was selected !!!\n");
			status = CtlgTool_test_109_check_used_sorts(E_XSORT_ALPHABETICALLY);
			break;
		}
		case 3: 
		{
			o_printf("E_XSORT_COPY_INDEX sort was selected !!!\n");
			status = CtlgTool_test_109_check_used_sorts(E_XSORT_COPY_INDEX);
			break;
		}
		case 4: 
		{
			o_printf("E_XSORT_TIME sort was selected !!!\n");
			status = CtlgTool_test_109_check_used_sorts(E_XSORT_TIME);
			break;
		}
		/*case 5:
		{
			o_printf("E_XSORT_TIME_EXTENDED sort was selected !!!\n");
			status = CtlgTool_test_109_check_used_sorts(E_XSORT_TIME_EXTENDED);
			break;
		}*/
		case 5:
		{
			o_printf("E_XSORT_TIME_EXTENDED sort was selected !!!\n");
			status = CtlgTool_test_109_check_used_sorts(E_XSORT_TITLE_AZ);
			break;
		}
		
		case 6:
		{
			o_printf("E_XSORT_VISIBILITY_WINDOW sort was selected !!!\n");
			status = CtlgTool_test_109_check_used_sorts(E_XSORT_VISIBILITY_WINDOW);
			break;
		}
		case 7:
		{
			o_printf("E_XSORT_BOX_OFFICE_AZ sort was selected !!!\n");
			status = CtlgTool_test_109_check_used_sorts(E_XSORT_BOX_OFFICE_AZ);
			break;
		}
		default :
			o_printf("sort doesn't exist!!!\n");

	}
	if(menu_state != RUN_ALL)
	{
		menu_state = MAIN;
		PRINT_TESTS_MENU();
	}
	return status;

}


/*===========================================================================*/
/**  @brief the function get filter from the user and call  the right filter function
*/
XSTATUS call_filter_old_acording_to_selection(int test_select)
/*===========================================================================*/
{
 

	XSTATUS status = X_OK;
	switch(test_select)
	{
		case 1: 
		{
			o_printf("E_XFILTER_NONE filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_NONE);
			break;
		}
		case 2:
		{
			o_printf("E_XFILTER_HIDDEN_ONLY filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_HIDDEN_ONLY);
			break;
		}
		case 3: 
		{
			o_printf("E_XFILTER_RECORDED filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_RECORDED);
			break;
		}
		case 4: 
		{
			o_printf("E_XFILTER_BOOKED filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_BOOKED);
			break;
		}
		case 5:
		{
			o_printf("E_XFILTER_RECORD filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_RECORD);
			break;
		}
		case 6:
		{
			o_printf("E_XFILTER_REMIND filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_REMIND);
			break;
		}
		case 7:
		{
			o_printf("E_XFILTER_SCHEDULE_EVENTS filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_SCHEDULE_EVENTS);
			break;
		}
		case 8:
		{
			o_printf("E_XFILTER_VIEWED filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_VIEWED);
			break;
		}
		case 9:
		{
			o_printf("E_XFILTER_IPPV filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_IPPV);
			break;
		}
		case 10:
		{
			o_printf("E_XFILTER_MANUAL_RECORD filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_MANUAL_RECORD);
			break;
		}
		case 11:
		{
			o_printf("E_XFILTER_NO_FOREGROUND filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_NO_FOREGROUND);
			break;
		}
		case 12:
		{
			o_printf("E_XFILTER_ON_DEMAND_BOX_OFFICE filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_ON_DEMAND_BOX_OFFICE);
			break;
		}
		case 13:
		{
			o_printf("E_XFILTER_ALL filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_ALL);
			break;
		}
		default :
			o_printf("filter doesn't exist!!!\n");

	}
	if(menu_state != RUN_ALL)
	{
		menu_state = MAIN;
		PRINT_TESTS_MENU();
	}
	return status;
	
}



/*===========================================================================*/
/**  @brief the function get filter from the user and call  the right filter function
*/
XSTATUS call_filter_new_acording_to_selection(int test_select)
/*===========================================================================*/
{
	XSTATUS status = X_OK;
	switch(test_select)
	{
		case 1: 
		{
			o_printf("E_XFILTER_EPG_ALL filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_EPG_ALL);
			break;
		}
		case 2:
		{
			o_printf("E_XFILTER_XTV_ALL filter was selected !!!\n");
			//status = CtlgTool_test_110_check_filters(E_XFILTER_XTV_ALL);
			break;
		}
		case 3: 
		{
			o_printf("E_XFILTER_BROADCAST filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_BROADCAST);
			break;
		}
		case 4: 
		{
			o_printf("E_XFILTER_IPVOD filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_IPVOD);
			break;
		}
		case 5: 
		{
			o_printf("E_XFILTER_HIDDEN_NO_OTHER_FG filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_HIDDEN_NO_OTHER_FG);
			break;
		}
		case 6: 
		{
			o_printf("E_XFILTER_HIDDEN filter was selected !!!\n");
			status = CtlgTool_test_110_check_filters(E_XFILTER_HIDDEN);
			break;
		}
		default :
			o_printf("filter doesn't exist!!!\n");

	}
	if(menu_state != RUN_ALL)
	{
		menu_state = MAIN;
		PRINT_TESTS_MENU();
	}
	return status;
	
}



/*===========================================================================*/
/**  @brief display of the main menu
*/
void PRINT_TESTS_MENU ()
/*===========================================================================*/
{ 
   o_printf("\n\n\n   MAIN MENU\n=================\n");
   o_printf("\n\nGreen  - to display the catalog");
   o_printf("\nBlue   - to delete the current catalog");
   o_printf("\nRed    - to add single vod item");
   o_printf("\nYellow - to add single vod item + set properties");
   o_printf("\nRecord - perform all the tests (first set the right filter and sort type)");
   o_printf("\n1	  - Reset sort and filter");
   o_printf("\n\nOr");
   o_printf("\n\nSelect test from list :\n");
   o_printf("\n101 - Add and delete single vod item");
   o_printf("\n1012- Add vod item with bad locator");
   o_printf("\n102 - Add single vod item after adding other events");
   o_printf("\n103 - Add single vod item before adding other events (this test will delete all exist events)");
   o_printf("\n104 - Add  vod items and other events alternatly");
   o_printf("\n105 - Complite to 1000 events by adding vod items");
   o_printf("\n1051- Complite to 1000 events by adding vod items and sort by time and alphabetically");
   o_printf("\n1052- Complite to 1000 events by adding vod items and delete only vod items");
   o_printf("\n106 - Find vod with non exist locator");
   o_printf("\n107 - Add single VOD item and set properties twice ");
   o_printf("\n108 - Add single VOD item and set properties with other values (-1)");
   o_printf("\n114 - Add 2 items with same locator");
   o_printf("\n115 - Add 2 items with similar locator");	
   o_printf("\n116 - Add locator with URI tag");
   o_printf("\n\n  Sub menus\n==============\n");
   o_printf("\n109 - Choose sort catalog options            1091 - Check all sorts together");
   o_printf("\n110 - Choose old filter catalog options      1101 - Check all used filters");	
   o_printf("\n111 - Choose new filter catalog options      1111 - Check all new filters");
   o_printf("\n\n Enter your selection : ");
}

/*===========================================================================*/
/**  @brief display sort menu
*/
void PRINT_SORT_MENU ()
/*===========================================================================*/
{ 
   o_printf("\n\n\n   SORT MENU\n=================\n");
   o_printf("\n\nSelect sort from list :\n");
   o_printf("\n1 - E_XSORT_NONE");
   o_printf("\n2 - E_XSORT_ALPHABETICALLY");
   o_printf("\n3 - E_XSORT_COPY_INDEX");
   o_printf("\n4 - E_XSORT_TIME");
   o_printf("\n5 - E_XSORT_TIME_EXTENDED");
   o_printf("\n6 - E_XSORT_VISIBILITY_WINDOW");
   o_printf("\n7 - E_XSORT_BOX_OFFICE_AZ");
   o_printf("\n\n Enter your selection : ");
}
/*===========================================================================*/
/**  @brief display used filter menu
*/
void PRINT_OLD_FILTER_MENU ()
/*===========================================================================*/
{ 
   o_printf("\n\n\n    OLD FILTER MENU\n=======================\n");
   o_printf("\n\nSelect old filter from list :\n");
   o_printf("\n1  - E_XFILTER_NONE");
   o_printf("\n2  - E_XFILTER_HIDDEN_ONLY");
   o_printf("\n3  - E_XFILTER_RECORDED");
   o_printf("\n4  - E_XFILTER_BOOKED");
   o_printf("\n5  - E_XFILTER_RECORD");
   o_printf("\n6  - E_XFILTER_REMIND");
   o_printf("\n7  - E_XFILTER_SCHEDULE_EVENTS");
   o_printf("\n8  - E_XFILTER_VIEWED");
   o_printf("\n9  - E_XFILTER_IPPV");
   o_printf("\n10 - E_XFILTER_MANUAL_RECORD");
   o_printf("\n11 - E_XFILTER_NO_FOREGROUND");
   o_printf("\n12 - E_XFILTER_ON_DEMAND_BOX_OFFICE");
   o_printf("\n13 - E_XFILTER_ALL");
   o_printf("\n\n Enter your selection : ");
}
/*===========================================================================*/
/**  @brief display new filter menu
*/
void PRINT_NEW_FILTER_MENU ()
/*===========================================================================*/
{ 
   o_printf("\n\n\n    NEW FILTER MENU\n=======================\n");
   o_printf("\n\nSelect old filter from list :\n");
   o_printf("\n1 - E_XFILTER_EPG_ALL");
   o_printf("\n2 - E_XFILTER_XTV_ALL");
   o_printf("\n3 - E_XFILTER_BROADCAST");
   o_printf("\n4 - E_XFILTER_IPVOD");
   o_printf("\n5 - E_XFILTER_HIDDEN_NO_OTHER_FG");
   o_printf("\n6 - E_XFILTER_HIDDEN");
   o_printf("\n\n Enter your selection : ");
}



/*===========================================================================*/
void PRINT_START(char *msg)
/*===========================================================================*/
{ 
   o_printf("\n\n===============%s Start===============\n",msg);
}




/*===========================================================================*/
void PRINT_FINISH(XSTATUS status , char *msg)
/*===========================================================================*/
{ 
	if(status == XSTATUS_OK)
	{
	   o_printf("\n\n===============%s Finish SUCCESFULY :)!!!!===============\n",msg);
	}
	else
	{
	   o_printf("\n\n===========!!!!! %s Finish, test FAILED  !!!!!===========\n",msg);
	}
}

