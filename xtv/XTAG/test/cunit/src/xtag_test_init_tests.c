#include <stdio.h>
#include <string.h>
/* project include files */
#include "xdebug_ng.h"
#include "CUnit.h"
#include "gms_common.h"
#include "xtag_test_common.h"
#include "xtag_test_description.h"
#include "xtag_test_init_tests.h"
#include "xdb.h"
#include "xtag.h"
#include "x37_xtag.h"
#include "xtagdb.h"
#include "catalog_common.h"
#include "xpush_common.h"


#define CTLG_TOTAL_ITEM 50
#define XTAG_TOTAL_ITEM 10
#define ALREADY_CREATED_CURSORS 4
#define Total_deleted_item 1 // see XTAG_TAG_PROP_IS_DELETED[]

//===========================Global variables=================================

XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
XPROGHANDLE pProg_handle[CTLG_TOTAL_ITEM];

XTAG_VIEW_HANDLE tag_list_handle = XTAG_VIEW_HANDLE_ILLEGAL;
XTAG_TAG_HANDLE tag_handle[XTAG_TOTAL_ITEM];


char ALL_DB_NAMES[][10] = {"xtag", "supp" ,"signup" , "pman" , "Jopa"};
int TOTAL_DB = 5;

//============================Assigning XTAG properties values =============== 


char XTAG_TAG_NAME[][XTAG_LIST_MAX_NAME_SIZE] = {"Remind","Bollywood","Kollywood","Drama","Sports","Adventures","Entertainment","Comedy","Kids","Food_Program"};
XBOOL XTAG_AUTOTAG_ENALED[] = 	{XTRUE, XTRUE,XFALSE,XFALSE,XTRUE,XTRUE,XFALSE,XTRUE,XFALSE,XTRUE};
int XTAG_AUTOTAG_CRITERIA[] = 	{	
									E_AUTOTAG_CRITERIA_REMINDER,
									E_AUTOTAG_CRITERIA_UNDEF,
									E_AUTOTAG_CRITERIA_UNDEF,
									E_AUTOTAG_CRITERIA_UNDEF,
									E_AUTOTAG_CRITERIA_UNDEF,
									E_AUTOTAG_CRITERIA_UNDEF,
									E_AUTOTAG_CRITERIA_UNDEF,
									E_AUTOTAG_CRITERIA_UNDEF,
									E_AUTOTAG_CRITERIA_UNDEF,
									E_AUTOTAG_CRITERIA_UNDEF
								};

XULONG XTAG_TAG_CREATION_TIME[] = {200, 350, 100, 500, 450, 1200, 1400, 1500 , 300 ,140};
XBOOL XTAG_TAG_PROP_IS_DELETED[] = {XFALSE, XFALSE, XFALSE, XFALSE, XFALSE, XFALSE, XFALSE, XFALSE, XFALSE, XFALSE};


//============================Assigning XCTLG properties values =============== 

int BOOKING_STRATEGY[] = {	F_XBOOKING_STRATEGY_REMIND,
							F_XBOOKING_STRATEGY_REMIND,
							F_XBOOKING_STRATEGY_RECORD,
							F_XBOOKING_STRATEGY_REMIND,
							F_XBOOKING_STRATEGY_REMIND,
							F_XBOOKING_STRATEGY_REMIND,
							F_XBOOKING_STRATEGY_REMIND,
							F_XBOOKING_STRATEGY_RECORD,
							F_XBOOKING_STRATEGY_RECORD,
							F_XBOOKING_STRATEGY_REMIND
						};
//============================Test=============================================

int Auto_tag_total = 6, Default_total = 0, total_tagged_items=0;
int Auto_tag_ASC[]    = {5,1,7,9,0,4},
	Create_time_ASC[] = {2, 9, 0, 8, 1, 4, 3 , 5, 6, 7},
	Default_array[]   = {0,1,2,3,4,5,6,7,9},
	Name_sort_asc[]   = {5, 1, 7, 3, 6, 9, 8, 2, 0, 4};
 
//===========================================================================

int Default_total_value() {
	return 9;
}

//===========================================================================

#if 0

PUBFUNC XSTATUS XPUSHSEQ_EnterMode (
	XSYSTEM_MODE_BITMASK			mode,
	XSYSTEM_MODE_ACTION 			action,
	XINIT_CHANGE_MODE_CALLBACK		cb_func,
	XULONG							compTag);
#endif


//===========================================================================

//PRIVATE FUNCTIONS





int Total_Associated_events();



//===========================Test Case 1======================================

PUBFUNC void TAG_TESTS_InitDebugModule() {
	
	XDEBUG_Init();
	
	XDEBUG_Start();

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*0.5);
}


//===========================Test Case 2======================================

void TAG_TESTS_InitDBModules() {

	XSTATUS stat = X_ERROR;

	stat = XDB_Init();

	if(stat == X_OK) {
		stat = XDB_UseDevice(1, XDB_DEVICE_PRIMARY);
	}
	if(stat == X_OK) {	
		stat = XDB_UseDevice(1, XDB_DEVICE_BACKUP);
	}
	if(stat == X_OK) {
		stat = XDB_UseDevice(1, XDB_DEVICE_TEMP);
	}
	if(stat == X_OK) {
    	stat = XDB_EnterMode(E_XMODE_DB, 	E_XMODE_ACTION_PREPARE, NULL, 0);
	}

	CU_ASSERT(stat == X_OK);
}
//===========================Test Case 3======================================

void TAG_TESTS_CATALOG_Init() {

	XSTATUS stat = X_ERROR;

	stat = CATALOG_Init();
	
	if(stat == X_OK) {
		stat = PPVMAN_Init();
	}
	if(stat == X_OK) {
		stat = CATALOG_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, NULL, 0);
	}
	if(stat == X_OK) {
		stat = CATALOG_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, NULL, 0);
	}

	CU_ASSERT(stat == X_OK);
}


//===========================Test Case 4======================================

void TAG_TESTS_XPUSH_START_TASK() {
	XSTATUS stat = X_OK;
	
	stat = XPUSHSEQ_Init();
	CU_ASSERT(stat == X_OK);
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);
}



//===========================Test Case 5======================================

void TAG_TESTS_SIGNUP_Init() {

	XSTATUS stat = X_ERROR;
	
	stat = XPUSHSEQ_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, NULL, 0);

	if(stat == X_OK) {
		stat = 	XPUSHSEQ_TimeArrived();
	}

	CU_ASSERT(stat == X_OK);
}


//===========================Test Case 6======================================

void TAG_TESTS_XTAG_Init() {

	XSTATUS stat = X_ERROR;
	
	stat = XTAG_Init();

	if(stat == X_OK) {
		stat = XTAG_EnterMode(SYSTEM_MODE_FULL_PVR,E_XMODE_ACTION_PREPARE,NULL,0);
	}
	if(stat == X_OK) {	
		stat = XTAG_EnterMode(SYSTEM_MODE_FULL_PVR,E_XMODE_ACTION_RUN,NULL,0);
	}

	CU_ASSERT(stat == X_OK);
	
}


//===========================Test Case 7======================================


void TAG_TESTS_XTAG_OPEN() {
	XSTATUS stat;

	stat = XTAG_Open (&tag_list_handle,(XSTRING)"XTAG",E_XTAG_FILTER_NONE,E_XTAG_SORT_NONE);
	CU_ASSERT(stat == X_OK);
}


//===========================Test Case 8======================================


void TAG_TESTS_XTAG_ADDITEMS() {

	XSTATUS stat = X_OK;
	XUSHORT i, total = 0;

	for(i=0; i<XTAG_TOTAL_ITEM; i++) {

		if(stat == X_OK) {
			stat = XTAG_AddItem(tag_list_handle, &tag_handle[i]);
		}	
		if(stat == X_OK) {
			stat = XTAG_SetPropString(tag_list_handle,tag_handle[i], E_XTAG_PROP_TAGNAME,XTAG_TAG_NAME[i]);
		}
		if(stat == X_OK) {
			stat = XTAG_SetPropBool(tag_list_handle,tag_handle[i], E_XTAG_PROP_AUTOTAG_ENABLED,XTAG_AUTOTAG_ENALED[i]);
		}
		if(stat == X_OK) {
			stat = XTAG_SetPropNumberLong (tag_list_handle,tag_handle[i], E_XTAG_PROP_CREATION_TIME,XTAG_TAG_CREATION_TIME[i]);
		}
		if(stat == X_OK) {
			stat = XTAG_SetPropBool(tag_list_handle,tag_handle[i], E_XTAG_PROP_IS_DELETED,XTAG_TAG_PROP_IS_DELETED[i]);
		}
		if(stat == X_OK) {
			stat = XTAG_SetPropNumberShort(tag_list_handle,tag_handle[i], E_XTAG_PROP_AUTOTAG_CRITERIA,XTAG_AUTOTAG_CRITERIA[i]);
		}

		if(XTAG_AUTOTAG_CRITERIA[i] == E_AUTOTAG_CRITERIA_GENRE) {
			stat = XTAG_SetPropNumberLong(tag_list_handle,tag_handle,E_XTAG_PROP_AUTOTAG_GENRE,(XULONG)'G');
		}
		
	}

	if(stat == X_OK) {
		stat = XTAG_GetNumItems (tag_list_handle,&total);
		CU_ASSERT(total == XTAG_TOTAL_ITEM);
	}
	CU_ASSERT(stat == X_OK);
}	

//===========================Test Case 9======================================

void TAG_TESTS_CTLG_OPEN() {

XSTATUS stat = X_ERROR;

	stat = XCATALOG_Open (&cat_handle,(XSTRING)"XCTLG_TEST");

	if(stat == X_OK) {
		stat = XCATALOG_SetClient(cat_handle,1);
	}

	CU_ASSERT(stat == X_OK);

}

//===========================Test Case 10======================================

void TAG_TESTS_CTLG_ADDITEMS() {
	XSTATUS stat = X_OK;
	
	XLOCATOR_EVENT pEvent_ref;
	XTIME pTime;
	XDURATION         duration;
	int i; 
	XULONG  total=0;
	XUCHAR cat_genre = 'G';

		
	for(i=0; i < CTLG_TOTAL_ITEM; i++) {

		if(stat == X_OK) {
			stat = XCATALOG_AddItem(cat_handle, &pProg_handle[i],&pEvent_ref,&pTime,duration,BOOKING_STRATEGY[i%10]);
		}
		if(i%10 == 5) {
			stat = XCATALOG_SetPropNumber(cat_handle,pProg_handle[i],E_XCATALOG_PROP_GENRE,(XULONG)cat_genre);
		}
		if(stat == X_OK) {
		 	stat = XCATALOG_FinishProcess (cat_handle,pProg_handle[i],XTRUE);
		}
	}

	if(stat == X_OK) {
		stat = XCATALOG_GetNumItems(cat_handle,&total);
		CU_ASSERT(total == CTLG_TOTAL_ITEM);
		
	}
	CU_ASSERT(stat == X_OK);
}

//===========================Test Case 11======================================

/*
	1. GET THE AUTOTAG ENABLED TAG HANDLES.
	2. GET THE AUTOTAG CRITERIA.
	3. GET THE NUMBER OF EVENTS IN CATALOG.
	4. CHECK IF ASSOCIATED EVENTS ARE GIVING THE SAME NUMBER OF EVENTS.

*/



void TAG_TESTS_CHECK_AUTO_TAGGED_EVENTS() {

XSTATUS stat = X_ERROR;
XTAG_TAG_HANDLE Tag_handle;	
XUSHORT i, total = 0, Auto_tag_Criteria;
XULONG noofitems1=0, noofitems2=0;
XBOOL value = XFALSE;
	
	stat = XTAG_GetNumItems(tag_list_handle,&total);


	if(stat == X_OK) {

	for (i=0; i < total; i++) {
			value = XFALSE;

			if(stat == X_OK) {
				stat = XTAG_GetItem(tag_list_handle,i,&Tag_handle);
			}
			
			if(stat == X_OK) {
				stat = XTAG_GetPropBool(tag_list_handle,Tag_handle, E_XTAG_PROP_AUTOTAG_ENABLED,&value);
			}

			if(stat == X_OK && value == XTRUE) {

				stat = XTAG_GetPropNumberShort(tag_list_handle,Tag_handle,E_XTAG_PROP_AUTOTAG_CRITERIA,&Auto_tag_Criteria);

				
				if( Auto_tag_Criteria == E_AUTOTAG_CRITERIA_REMINDER) {
					
					if(stat == X_OK) {
						stat = XCATALOG_FilterSortType (cat_handle,E_XFILTER_REMIND,E_XSORT_NONE);
					}

					if(stat == X_OK) {
						stat = XCATALOG_GetNumItems(cat_handle, &noofitems1);
					}

					if(stat == X_OK) {
						stat = XCATALOG_FilterSortType (cat_handle,E_XFILTER_NONE,E_XSORT_NONE);
					}
					
					noofitems2 = Total_Associated_events();

					if(stat == X_OK) {
						stat = XCATALOG_FilterSortType (cat_handle,E_XFILTER_NONE,E_XSORT_NONE);
					}

					CU_ASSERT(noofitems1&&noofitems2&&(noofitems1 == noofitems2));

				}

				#if 0
				else if (Auto_tag_Criteria == E_AUTOTAG_CRITERIA_GENRE) {
					
					
					
					if(stat == X_OK) {
						stat = XCATALOG_FilterSortType (cat_handle,E_XFILTER_DISPLAY_EVENTS_IN_TAG,E_XSORT_NONE);
					}

					if(stat == X_OK) {
						stat = XCATALOG_SetFilterData(cat_handle,Tag_handle);
					}

					if(stat == X_OK) {
						stat = XCATALOG_GetNumItems(cat_handle, &noofitems1);
					}

					if(stat == X_OK) {
						stat = XCATALOG_FilterSortType (cat_handle,E_XFILTER_NONE,E_XSORT_NONE);
					}

					CU_ASSERT(noofitems1 == 5);
				}
				#endif
				
			
			}

		}
	}


}


//===========================Test Case 12======================================


void TAG_TESTS_XTAG_FILTER_SORT() {
	XSTATUS stat;
	XTAG_TAG_HANDLE tag_handle;
	int i;
	XUSHORT pNum;
	char tag_name[XTAG_LIST_MAX_NAME_SIZE];

	stat = XTAG_FilterSortType(tag_list_handle, E_XTAG_FILTER_NONE, E_XTAG_SORT_NONE);
	if(stat == X_OK) {
		Check_All_Records();
	}

	stat = XTAG_FilterSortType(tag_list_handle, E_XTAG_FILTER_DEFAULT, E_XTAG_SORT_NONE);
	if(stat == X_OK) {
		Check_Default_Filter();
	}

	stat = XTAG_FilterSortType(tag_list_handle, E_XTAG_FILTER_AUTOTAG_ENABLED, E_XTAG_SORT_NAME_ASCENDING);
	if(stat == X_OK) {
		stat = XTAG_GetNumItems (tag_list_handle,&pNum);
		if(stat == X_OK) {
			Check_Autotag_ASC_DSC(1, 0 ,pNum);
		}
	}

	stat = XTAG_FilterSortType(tag_list_handle, E_XTAG_FILTER_NONE, E_XTAG_SORT_NONE);
	
	if(stat == X_OK) {
		stat = XTAG_FilterSortType(tag_list_handle, E_XTAG_FILTER_AUTOTAG_ENABLED, E_XTAG_SORT_NAME_DECENDING);
	}
	
	if(stat == X_OK) {
		stat = XTAG_GetNumItems (tag_list_handle,&pNum);
		if(stat == X_OK) {
			Check_Autotag_ASC_DSC(2, 0 ,pNum);
		}
	}

	stat = XTAG_FilterSortType(tag_list_handle, E_XTAG_FILTER_NONE, E_XTAG_SORT_NONE);

	if(stat == X_OK) {
		stat = XTAG_FilterSortType(tag_list_handle, E_XTAG_FILTER_NONE, E_XTAG_SORT_CREATION_TIME);
	}
	if(stat == X_OK) {
		stat = XTAG_GetNumItems (tag_list_handle,&pNum);
		if(stat == X_OK) {
			Check_Createtime_ASC_DSC(1, 0, pNum);
		}
	}
	
	if(stat == X_OK) {
		stat = XTAG_FilterSortType(tag_list_handle, E_XTAG_FILTER_NONE, E_XTAG_SORT_TIME_REVERSE);
	}

	if(stat == X_OK) {
		Check_Createtime_ASC_DSC(2, 0, pNum);
	}

	if(stat == X_OK) {
		stat = XTAG_FilterSortType(tag_list_handle, E_XTAG_FILTER_NONE, E_XTAG_SORT_NONE);
	}


	stat = 	XTAG_FilterSortType(tag_list_handle, E_XTAG_FILTER_MARKED_DELETED, E_XTAG_SORT_NONE);
	CU_ASSERT(stat == X_OK);

	stat = XTAG_FilterSortType(tag_list_handle, E_XTAG_FILTER_NONE, E_XTAG_SORT_NONE);
	CU_ASSERT(stat == X_OK);

	stat = 	XTAG_FilterSortType(tag_list_handle, E_XTAG_FILTER_AUTOTAG_IN_PROGRESS, E_XTAG_SORT_NONE);
	CU_ASSERT(stat == X_OK);

	stat = XTAG_FilterSortType(tag_list_handle, E_XTAG_FILTER_NONE, E_XTAG_SORT_NONE);
	CU_ASSERT(stat == X_OK);

}




//===========================Test Case 11======================================


//view should contain marked for deletion events too.

void Check_All_Records() {
	
	XUSHORT pNum,i,j;
	char tag_name[XTAG_LIST_MAX_NAME_SIZE];
	XSTATUS stat;
	XTAG_TAG_HANDLE tag_handle;

	stat = XTAG_GetNumItems (tag_list_handle,&pNum);
	CU_ASSERT(stat == X_OK && pNum == XTAG_TOTAL_ITEM);
}




//==============================================================================

// view should not contain marked for deletion events.
void Check_Default_Filter() {

	XUSHORT pNum,i,j;
	XSTATUS stat;
	char tag_name[XTAG_LIST_MAX_NAME_SIZE];
	XTAG_TAG_HANDLE tag_handle;
	XBOOL is_deleted = XTRUE;

	stat = XTAG_GetNumItems (tag_list_handle,&pNum);
	CU_ASSERT(stat == X_OK);

	for(i = 0; i < pNum ;i++) {
		stat = XTAG_GetItem(tag_list_handle,i,&tag_handle);
		CU_ASSERT(stat == X_OK);

		stat = XTAG_GetPropBool(tag_list_handle,tag_handle, E_XTAG_PROP_IS_DELETED,&is_deleted);
		CU_ASSERT(stat == X_OK && is_deleted == XFALSE);
	}
}


//==============================================================================


void Check_Autotag_ASC_DSC(int value, int count, int total) {

	XTAG_TAG_HANDLE tag_handle;
	XBOOL is_autotag_enabled = XFALSE;
	char tag_name[XTAG_LIST_MAX_NAME_SIZE];
	XSTATUS stat = X_OK;
	if(count < total) {
		
			stat = XTAG_GetItem(tag_list_handle,count,&tag_handle);
			CU_ASSERT(stat == X_OK);	

			stat = XTAG_GetPropBool(tag_list_handle,tag_handle, E_XTAG_PROP_AUTOTAG_ENABLED,&is_autotag_enabled);
			CU_ASSERT(stat == X_OK && is_autotag_enabled == XTRUE);

			if(stat == X_OK) { 
				stat = XTAG_GetPropString(tag_list_handle, tag_handle, E_XTAG_PROP_TAGNAME, tag_name);
			}
			if(stat == X_OK) { 
				if(value == 1) {
					CU_ASSERT(strcmp(XTAG_TAG_NAME[Auto_tag_ASC[count]],tag_name) == 0);
				} else if(value == 2) {
					CU_ASSERT(strcmp(XTAG_TAG_NAME[Auto_tag_ASC[total - 1 - count]],tag_name) == 0);
				}
			}
			Check_Autotag_ASC_DSC(value, count + 1, total);
	}
}


//==============================================================================


void Check_Createtime_ASC_DSC(int value, int count, int total) {
	XTAG_TAG_HANDLE tag_handle;
	XULONG c_time;
	XSTATUS stat = X_OK;
	if(count < total) {
		
			stat = XTAG_GetItem(tag_list_handle,count,&tag_handle);
			CU_ASSERT(stat == X_OK);	
			
			if(stat == X_OK) { 
				stat = XTAG_GetPropNumberLong(tag_list_handle, tag_handle, E_XTAG_PROP_CREATION_TIME, &c_time);
			}
			if(stat == X_OK) { 
				if(value == 1) {
					CU_ASSERT(XTAG_TAG_CREATION_TIME[Create_time_ASC[count]] == c_time);
				} else if(value == 2) {
					CU_ASSERT(XTAG_TAG_CREATION_TIME[Create_time_ASC[total - 1 - count]] == c_time);
				}
			}
			Check_Createtime_ASC_DSC(value, count + 1, total);
	}

}



//==============================================================================


void TAG_TESTS_XTAG_XTAG_UntagEvent() {
XSTATUS stat = X_OK;
int i=0, total=0;
XBOOL is_deleted;
XPROGHANDLE prog_handle;
XULONG pVal = XFALSE;
XULONG noofitems1 = 0, noofitems2 = 0;

printf("\nEntered untag\n");
	noofitems1 = Total_Associated_events();

	while(i < CTLG_TOTAL_ITEM) {

		stat = XCATALOG_GetItem(cat_handle, &prog_handle, (XULONG)i);

		if (stat == X_OK) {
			stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND,&pVal);

		}

		if(stat == X_OK && pVal == XTRUE) {
			stat = XTAG_UntagEvent(tag_handle[0], cat_handle, prog_handle);	
			break;
		}
		i++;
	}

	noofitems2 = Total_Associated_events();

	CU_ASSERT(stat == X_OK && noofitems2 == noofitems1 - 1); 


}


//==============================================================================



int Total_Associated_events() {

XSTATUS stat = X_OK;
XULONG noofitems1 = 0;

	if(stat == X_OK) {
		stat = XCATALOG_FilterSortType (cat_handle,E_XFILTER_DISPLAY_EVENTS_IN_TAG,E_XSORT_NONE);
	}
	
	if(stat == X_OK) {
		stat = XCATALOG_SetFilterData(cat_handle,tag_handle[0]);
	}

	if(stat == X_OK) {
		stat = XCATALOG_GetNumItems(cat_handle, &noofitems1);
	}

	CU_ASSERT(stat == X_OK);

	return stat==X_OK?noofitems1:0;
	
}


//==============================================================================
void TAG_TESTS_Delete_ENTRY () {

	XSTATUS stat = X_OK;
	XUSHORT pNum = 0 ;
	XULONG noofitems1 = 0, noofitems2 = 0, noof_assosiciated_events = 0;

	stat = XCATALOG_GetNumItems(cat_handle,&noofitems1);

	if(stat == X_OK) {
		noof_assosiciated_events = Total_Associated_events();
	}

	if(stat == X_OK) {
		stat = XTAG_DeleteItem(tag_list_handle,tag_handle[0], E_XTAG_DELETION_STRATEGY_ALL);	
	}

	if(stat == X_OK) {
		stat = XTAG_GetNumItems (tag_list_handle,&pNum);
	}
	
	if(stat == X_OK) {
		stat = XCATALOG_GetNumItems(cat_handle,&noofitems2);
	}
	
	CU_ASSERT(stat == X_OK && (noofitems2 == noofitems1 - noof_assosiciated_events));
}
	

//===========================NEGATIVE SCENARIOS====================================



void TAG_TESTS_XTAG_TERM() {

	XSTATUS stat = X_ERROR;	


	stat = XTAG_Close(tag_list_handle);

	if(stat == X_OK) {
		stat = XTAG_EnterMode(SYSTEM_MODE_LIVE_ONLY,E_XMODE_ACTION_RUN,NULL,0);
	}	

	CU_ASSERT(stat == X_OK);

}

//==============================================================================



void TAG_TESTS_CREATE_MORE_ITEMS() {
	int i;
	XTAG_TAG_HANDLE tag_handle;
	XSTATUS stat;
	XUSHORT pNum1 = 0,pNum2 = 0;

	stat = XTAG_FilterSortType(tag_list_handle, E_XTAG_FILTER_NONE, E_XTAG_SORT_NONE);
	CU_ASSERT(stat == X_OK);

	stat = XTAG_GetNumItems (tag_list_handle,&pNum1);
	CU_ASSERT(stat == X_OK);
	
	for(i=pNum1; i < XTAG_LIST_MAX_NAME_SIZE; i++) {
		stat = XTAG_AddItem(tag_list_handle, &tag_handle);
		CU_ASSERT(stat == X_OK);
	}

	stat = XTAG_GetNumItems (tag_list_handle,&pNum2);
	CU_ASSERT(stat == X_OK && pNum2 == XTAG_LIST_MAX_NAME_SIZE);

	stat = XTAG_AddItem(tag_list_handle, &tag_handle);
	CU_ASSERT(stat == XTAG_ERR_DB_FULL);

}

//==============================================================================

void TAG_TESTS_XDB_TERM() {
	XSTATUS stat;
	stat = XDB_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, NULL, 0);
	CU_ASSERT(stat == X_OK);
}

//==============================================================================


void TAG_TEST_DELETE_ALL_DB() {

FILE *fp;
int i;
XSTATUS stat = X_OK;

	for(i=0; i < TOTAL_DB; i++) {
		if(stat == X_OK) {
			stat = XDB_Delete(ALL_DB_NAMES[i]);
		}
	}
CU_ASSERT(stat == X_OK);
}



