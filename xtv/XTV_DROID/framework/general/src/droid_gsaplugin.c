/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       	: XTV DROID
*  File Name           	: GSA.c
*  Author              		:Snigdha Das 
*  Description 		       : interface for XTV droid to call PCDB GSA PLUGIN
*
*
*******************************************************************************/
/* Include Files */

#include "gsa.h"
#include "gsa_api.h"
#include "gsa_droid.h"
#include "gsa_int.h"
#include "gsa_plugin.h"
#include "gsa_util.h"


#include "pcdbif_ext.h"
#include "pcdb.h"
#include "pcdbif.h"
#include "xapp.h"
#include "string.h"
#include "scripts_pcdbgsaplugin.h"


XDEBUG_DEFINE_FILE("droid_gsaplugin.c", XTVDROID)



/*Global Variables*/


GSA_PARAMETER_BAG_PARAMETER  	 param_BagTest_array[5][5];
GSA_PLUGIN_CLASS*            	 Gsa_TEST_PCDB_Plugin = 0;
GSA_PLUGIN_HANDLE				 Gsa_TEST_Pcdb_Hndl =   0xFFFFFFFF;
GSA_SEARCH_SOURCE           	 pSources = GSA_SEARCH_SOURCE_DVR;
GSA_PLUGIN_SEARCH_HANDLE     	 pSearch_handle[PCDB_GSA_MAX_SESSIONS];
GSA_PLUGIN_AUTOCOMPLETE_HANDLE	 pAutoCompHandle[PCDB_GSA_MAX_SESSIONS];
GSA_PLUGIN_AUTOCOMPLETE_HANDLE	 pAutoCompstarthandle;

GSA_PLUGIN_USER_CTX           	 user_ctxt = 0xAAAAAAAA;
GSA_PARAMETER_BAG             	 search_param_handle[PCDB_GSA_MAX_SESSIONS];
GSA_PARAMETER_BAG             	 auto_comp_param_handle[PCDB_GSA_MAX_SESSIONS];
GSA_SEARCH_CONFIGURATIONS* 	 	 pConfig = 0;
GSA_PLUGIN_SEARCH_STATUS 		 search_stat[PCDB_GSA_MAX_SESSIONS];
GSA_PLUGIN_SEARCH_STATUS 		 autocomp_stat[4]=
	{GSA_PLUGIN_SEARCH_STATUS_UNDEF,
	GSA_PLUGIN_SEARCH_STATUS_UNDEF,
	GSA_PLUGIN_SEARCH_STATUS_UNDEF,
	GSA_PLUGIN_SEARCH_STATUS_UNDEF,
	GSA_PLUGIN_SEARCH_STATUS_UNDEF
	};

uint32_t 						 tot_num_results[PCDB_GSA_MAX_SESSIONS];
uint32_t  						 tot_num_autocompresults[4]={-1,-1,-1,-1,-1};

static 	int						 createsessioncalled=0;
GSA_RESULT_SYSTEM_DLIST resultlist[5];

									
GSA_STRINGSEARCH_STRUCT 		 gsastringsearchinputs[15]={
/*0 */	{"Home Survival",2,{GSA_RESULT_SORT_FIELD_RESULT_NAME,GSA_RESULT_SORT_FIELD_START_TIME,GSA_RESULT_SORT_FIELD_UNDEF},{GSA_SORT_ORDER_ASCENDING,GSA_SORT_ORDER_ASCENDING,GSA_SORT_ORDER_UNDEF},XTRUE,GSA_SEARCH_STRING_FIELD_RESULT_NAME},
/*1*/	{"Hom",2,{GSA_RESULT_SORT_FIELD_RESULT_NAME,GSA_RESULT_SORT_FIELD_START_TIME,GSA_RESULT_SORT_FIELD_UNDEF},{GSA_SORT_ORDER_ASCENDING,GSA_SORT_ORDER_ASCENDING,GSA_SORT_ORDER_UNDEF},XTRUE,GSA_SEARCH_STRING_FIELD_RESULT_NAME},	
/*2*/	{"Survival",2,{GSA_RESULT_SORT_FIELD_RESULT_NAME,GSA_RESULT_SORT_FIELD_START_TIME,GSA_RESULT_SORT_FIELD_UNDEF},{GSA_SORT_ORDER_ASCENDING,GSA_SORT_ORDER_ASCENDING,GSA_SORT_ORDER_UNDEF},XTRUE,GSA_SEARCH_STRING_FIELD_RESULT_NAME},
/*3*/	{"Survi",2,{GSA_RESULT_SORT_FIELD_RESULT_NAME,GSA_RESULT_SORT_FIELD_START_TIME,GSA_RESULT_SORT_FIELD_UNDEF},{GSA_SORT_ORDER_ASCENDING,GSA_SORT_ORDER_ASCENDING,GSA_SORT_ORDER_UNDEF},XTRUE,GSA_SEARCH_STRING_FIELD_RESULT_NAME},
/*4:Capital letters*/{"HOME SURVIVAL",2,{GSA_RESULT_SORT_FIELD_RESULT_NAME,GSA_RESULT_SORT_FIELD_START_TIME,GSA_RESULT_SORT_FIELD_UNDEF},{GSA_SORT_ORDER_ASCENDING,GSA_SORT_ORDER_ASCENDING,GSA_SORT_ORDER_UNDEF},XTRUE,GSA_SEARCH_STRING_FIELD_RESULT_NAME},
/*5:Small Letters*/{"home survival",2,{GSA_RESULT_SORT_FIELD_RESULT_NAME,GSA_RESULT_SORT_FIELD_START_TIME,GSA_RESULT_SORT_FIELD_UNDEF},{GSA_SORT_ORDER_ASCENDING,GSA_SORT_ORDER_ASCENDING,GSA_SORT_ORDER_UNDEF},XTRUE,GSA_SEARCH_STRING_FIELD_RESULT_NAME},
///*6*/	{"LITTLE AMERICA",2,{GSA_RESULT_SORT_FIELD_RESULT_NAME,GSA_RESULT_SORT_FIELD_START_TIME},XTRUE,GSA_SEARCH_STRING_FIELD_RESULT_NAME},
///*blank*/{" ",2,{GSA_RESULT_SORT_FIELD_RESULT_NAME,GSA_RESULT_SORT_FIELD_START_TIME},XTRUE,GSA_SEARCH_STRING_FIELD_RESULT_NAME},
///*number*/{"105_event",2,{GSA_RESULT_SORT_FIELD_RESULT_NAME,GSA_RESULT_SORT_FIELD_START_TIME},XTRUE,GSA_SEARCH_STRING_FIELD_RESULT_NAME},
//		{"america",2,{GSA_RESULT_SORT_FIELD_RESULT_NAME,GSA_RESULT_SORT_FIELD_START_TIME},XTRUE,GSA_SEARCH_STRING_FIELD_RESULT_NAME},
//		{"tle",2,{GSA_RESULT_SORT_FIELD_RESULT_NAME,GSA_RESULT_SORT_FIELD_START_TIME},XTRUE,GSA_SEARCH_STRING_FIELD_RESULT_NAME}
};

GSA_PARAMSEARCH_STRUCT 			gsaparamsearchinputs[10]={
{1," ",{GSA_PARAM_TYPE_GENRE,0,0},{GSA_PARAMETER_OPERATOR_EQUALS_TO,0,0},{1,0,0}}

};



/*
	GSA_PARAM_TYPE_GENRE;						
	GSA_PARAM_TYPE_SUB_GENRE;					
	GSA_PARAM_TYPE_PARENTAL_RATING_MAX;		
	GSA_PARAM_TYPE_PARENTAL_RATING_MIN;		
	GSA_PARAM_TYPE_SEARCH_CONFIGURATION;																					   
	GSA_PARAM_TYPE_CRITERIA_FLAG;
	GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST
	GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST
	GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER
	GSA_PARAM_TYPE_DVR_KEEP_FLAG
	GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG*/
/*
GSA_RESULT_SORT_FIELD_RESULT_NAME
GSA_RESULT_SORT_FIELD_START_TIME
GSA_RESULT_SORT_FIELD_RELEVANCY
GSA_RESULT_SORT_FIELD_EXPIRATION_TIME
GSA_RESULT_SORT_FIELD_RESULT_SOURCE*/
	typedef struct droid_gsa_sessmgr_autocomplete_session DROID_GSA_SESSMGR_AUTOCOMPLETE_SESSION;

typedef enum droid_gsa_autocomplete_state
{
    GSA_AUTOCOMPLETE_STATE_UNINITIATED,
    GSA_AUTOCOMPLETE_STATE_NOT_RUNNING,
    GSA_AUTOCOMPLETE_STATE_RUNNING,
    GSA_AUTOCOMPLETE_STATE_STOPPING_SELF_INITIATED,
    GSA_AUTOCOMPLETE_STATE_STOPPING_USER_INITIATED,
    GSA_AUTOCOMPLETE_STATE_FAILED
}DROID_GSA_AUTOCOMPLETE_STATE;

typedef struct droid_gsa_sessmgr_autocomplete_start_param_
{
    GSA_STRING_DATA                    autocomplete_str;
    DROID_GSA_SESSMGR_AUTOCOMPLETE_SESSION   *session_handle;
    uint32_t                           num_result_elems;
    GSA_AUTOCOMPLETE_START_CALLBACK_FN autocomplete_start_cb;
    GSA_USER_COOKIE                    user_ctx;
}DROID_GSA_SESSMGR_AUTOCOMPLETE_START_PARAM;

typedef struct droid_gsa_sessmgr_autocomplete_request_buff
{
    bool                              isValid;
    DROID_GSA_SESSMGR_AUTOCOMPLETE_START_PARAM *payload;
    GSA_USER_COOKIE                      user_cntx;
}DROID_GSA_SESSMGR_AC_REQUEST_BUFF;

typedef struct droid_gsa_sessmgr_autocomplete_session
{
    GSA_INT_AVAILABILITY            availability;             /* status of the session */
    DROID_GSA_AUTOCOMPLETE_STATE          state;                    /* State of the session */
    GSA_PARAMETER_BAG               search_criteria;          /* Search criteria for this session */
    GSA_LISTMGR_INSTANCE            listmgr_ac_instance;      /* List mgr instance handle */
    GSA_PLUGIN_AUTOCOMPLETE_HANDLE  pluginmgr_ac_instance;    /* Plugin mgr instance handle */
    DROID_GSA_SESSMGR_AC_REQUEST_BUFF     search_req_queue;         /* Will buffer a search request when session is still in process of resetting */
    GSA_STRING_DATA                 autocomplete_str;         /* Autocomplete string */
    GSA_ALARM_INFO                  alarm_info;               /* Information regarding the alarm*/
    void                            *timeout_payload;         /* Payload for result handler incase of timeout */
};














typedef struct _droidgsa_pluginmgr_autocomplete_instance
{
    GSA_INT_AVAILABILITY            availability;             /* status of the session */
    DROID_GSA_AUTOCOMPLETE_STATE          state;                    /* State of the session */
    GSA_PARAMETER_BAG               search_criteria;          /* Search criteria for this session */
    GSA_LISTMGR_INSTANCE            listmgr_ac_instance;      /* List mgr instance handle */
    GSA_PLUGIN_AUTOCOMPLETE_HANDLE  pluginmgr_ac_instance;    /* Plugin mgr instance handle */
    DROID_GSA_SESSMGR_AC_REQUEST_BUFF     search_req_queue;         /* Will buffer a search request when session is still in process of resetting */
    GSA_STRING_DATA                 autocomplete_str;         /* Autocomplete string */
    GSA_ALARM_INFO                  alarm_info;               /* Information regarding the alarm*/
    void                            *timeout_payload;         /* Payload for result handler incase of timeout */
}DROID_GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE;



	



	




#define INVALID_SRCH_HNDL  		(0xFFFFFFFF)


/* Function Definations*/



GSA_API_STATUS  Droid_GSA_PLUGINMGR_API_Register(GSA_PLUGIN_CLASS* pPlugin_reg_class,GSA_PLUGIN_HANDLE* pPlugin_handle)
	{

   Gsa_TEST_PCDB_Plugin = pPlugin_reg_class;
   Gsa_TEST_Pcdb_Hndl = *pPlugin_handle;
   // SYSTEMSTRING_Init();
   //  ParamBag_Init();
   printf("snigdha Droid_GSA_PLUGINMGR_API_Registe\n");
   return GSA_API_STATUS_OK;
	}


void Droid_SetParams(int session,int testcaseid)
{
	
	

}


GSA_PLUGIN_STATUS GSA_PLUGIN_AutoCompStopNotify(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                    									  GSA_PLUGIN_SEARCH_STATUS autocomplete_status,
                    									  GSA_PLUGIN_USER_CTX user_ctx)
{
	switch(autocomplete_status)  
		{
	  case GSA_PLUGIN_SEARCH_STATUS_INITIATED:		
	  printf("snigdha pcdb GSA_PLUGIN_SEARCH_STATUS_INITIATED: ");
	  break;

	  case GSA_PLUGIN_SEARCH_STATUS_PARTIAL:
	  printf("snigdha pcdb GSA_PLUGIN_SEARCH_STATUS_PARTIAL: ");
	  break;

	  case GSA_PLUGIN_SEARCH_STATUS_COMPLETED:
	  printf("snigdha pcdb GSA_PLUGIN_SEARCH_STATUS_completed: "); // GSA_Test_StopSearch(0);
	  break;
	  
	  case GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED:
	  printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED notify from plugin");
	  break;

	  case GSA_PLUGIN_SEARCH_STATUS_FAILED:
	  printf( "snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_FAILED notify from plugin\n");
	  break;

	  case GSA_PLUGIN_SEARCH_STATUS_CLOSED:
	  printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_CLOSED notify from plugin\n");
	  break;

	  case GSA_PLUGIN_SEARCH_STATUS_LAST_VALUE:
	  printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_LAST_VALUE notify from plugin\n");
	  break;		 

	  default: 
	  printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_UNDEF notify from plugin\n");
	   break;
	  } 
   return GSA_API_STATUS_OK;
}


GSA_PLUGIN_STATUS GSA_PLUGIN_AutoCompStartNotify(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
			                                              GSA_PLUGIN_SEARCH_STATUS autocomplete_status,
            			                                  GSA_RESULT_SYSTEM_DLIST result_list,
                        			                      uint32_t num_ac_result_elements,
                                    			          GSA_SYSTEM_STRING next_char_set,
                                              			  uint32_t max_available_results,
                                              			  GSA_PLUGIN_USER_CTX user_ctx)


{


  XULONG loop = 0;
  SYSTEMUTIL_DLIST_ListNode_t p_result_node;
  GSA_AUTOCOMPLETE_RESULT_ELEMENT *dlist_result_elem = NULL;
   dlist_result_elem =(GSA_AUTOCOMPLETE_RESULT_ELEMENT*)malloc(sizeof(GSA_AUTOCOMPLETE_RESULT_ELEMENT));
 SYSTEMUTIL_DLIST_ListNode_t         Node;
	switch(autocomplete_status)   
	  	{
	case GSA_PLUGIN_SEARCH_STATUS_INITIATED:		
	printf("snigdha pcdb GSA_PLUGIN_SEARCH_STATUS_INITIATED: ");
	break;

	case GSA_PLUGIN_SEARCH_STATUS_PARTIAL:
	printf("snigdha pcdb GSA_PLUGIN_SEARCH_STATUS_PARTIAL: ");
	break;

	case GSA_PLUGIN_SEARCH_STATUS_COMPLETED:
	printf("snigdha pcdb GSA_PLUGIN_SEARCH_STATUS_completed: "); // GSA_Test_StopSearch(0);
	// Node=SYSTEMUTIL_DLIST_First(result_list);
	// SYSTEMUTIL_DLIST_RemoveFirst((SYSTEMUTIL_DLIST_List_t)result_list,                                                          &p_result_node);
    //dlist_result_elem = (GSA_AUTOCOMPLETE_RESULT_ELEMENT*)SYSTEMUTIL_DLIST_NodeGet( p_result_node);                                                       
	printf("GSA_PLUGIN_AutoCompStartNotify resilutlist =%x\n",result_list);    
		printf("GSA_PLUGIN_AutoCompStartNotify num_ac_result_elements =%x\n",num_ac_result_elements);  

	GSA_Test_SetAutoCompTotResultNum(autocomplete_handle,num_ac_result_elements,result_list);
	
	break;

	case GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED:
	printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED notify from plugin");
	break;

	case GSA_PLUGIN_SEARCH_STATUS_FAILED:
	printf( "snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_FAILED notify from plugin\n");
	break;
	
	case GSA_PLUGIN_SEARCH_STATUS_CLOSED:
	printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_CLOSED notify from plugin\n");
	break;

	case GSA_PLUGIN_SEARCH_STATUS_LAST_VALUE:
	printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_LAST_VALUE notify from plugin\n");
	break;		 
	
	default: 
	printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_UNDEF notify from plugin\n");
	break;
	  } 
	GSA_Test_SetAutoCompStatus(autocomplete_handle, autocomplete_status);
	return GSA_API_STATUS_OK;
}



GSA_PLUGIN_STATUS GSA_PLUGIN_SearchStatNotify(GSA_PLUGIN_SEARCH_HANDLE   search_handle,
                                              GSA_PLUGIN_SEARCH_STATUS   search_status,
                                              uint32_t                   num_results,
                                              GSA_PLUGIN_USER_CTX        user_ctxt)
{
    int i=0;

	switch(search_status)   
	{
		  case 	GSA_PLUGIN_SEARCH_STATUS_INITIATED:		
				printf("snigdha pcdb GSA_PLUGIN_SEARCH_STATUS_INITIATED: ");
				break;
		  case GSA_PLUGIN_SEARCH_STATUS_PARTIAL:
			 	printf("snigdha pcdb GSA_PLUGIN_SEARCH_STATUS_PARTIAL: ");
				break;
		  case GSA_PLUGIN_SEARCH_STATUS_COMPLETED:
			  	printf("snigdha pcdb GSA_PLUGIN_SEARCH_STATUS_completed: "); // GSA_Test_StopSearch(0);
				GSA_Test_SetTotResultNum(search_handle,num_results) ; 
				break;
		  case GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED:
				printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED notify from plugin");
				break;
		  case GSA_PLUGIN_SEARCH_STATUS_FAILED:
				printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_FAILED notify from plugin\n");
			    break;
		  case GSA_PLUGIN_SEARCH_STATUS_CLOSED:
				printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_CLOSED notify from plugin\n");
				break;
		 case GSA_PLUGIN_SEARCH_STATUS_LAST_VALUE:
			    printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_LAST_VALUE notify from plugin\n");
				break;		 
		  default: 
		        printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_UNDEF notify from plugin\n");
	    		break;
	  }
	 // XDEBUG_LOW_REPORT_2(0u,"GSA_PLUGIN_SearchStatNotify handle =%x search_status=%d\n", search_handle,search_status);
while(i<PCDB_GSA_MAX_SESSIONS)
	{

if( pSearch_handle[i] == search_handle)
 {
    search_stat[i]=search_status;
	break;
 }
i++;
	}

	  return GSA_API_STATUS_OK;
  
}
  

GSA_PLUGIN_STATUS GSA_PLUGIN_StopSearchNotify(GSA_PLUGIN_SEARCH_HANDLE   search_handle,
                                              GSA_PLUGIN_SEARCH_STATUS   search_status,
                                              GSA_PLUGIN_USER_CTX        user_ctx)
{
  
	//XULONG loop = 0;
    int i=0,j=0;
XBOOL match=XFALSE;
 

     switch(search_status)   {
		  case 	GSA_PLUGIN_SEARCH_STATUS_INITIATED:		
				printf("snigdha pcdb GSA_PLUGIN_SEARCH_STATUS_INITIATED: ");
				break;
		  case GSA_PLUGIN_SEARCH_STATUS_PARTIAL:
			 	printf("snigdha pcdb GSA_PLUGIN_SEARCH_STATUS_PARTIAL: ");
				break;
		  case GSA_PLUGIN_SEARCH_STATUS_COMPLETED:
			  	printf("snigdha pcdb GSA_PLUGIN_SEARCH_STATUS_completed: "); // GSA_Test_StopSearch(0);
				//GSA_Test_SetTotResultNum(search_handle,num_results) ; 
				break;
		  case GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED:
				printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED notify from plugin");
				break;
		  case GSA_PLUGIN_SEARCH_STATUS_FAILED:
				printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_FAILED notify from plugin\n");
			    break;
		  case GSA_PLUGIN_SEARCH_STATUS_CLOSED:
				printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_CLOSED notify from plugin\n");
				break;
		 case GSA_PLUGIN_SEARCH_STATUS_LAST_VALUE:
			    printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_LAST_VALUE notify from plugin\n");
				break;		 
		  default: 
		        printf("snigdha pcdb GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_UNDEF notify from plugin\n");
	    		break;
	  } 
	 /*
while(j<5)
	{	  
XDEBUG_LOW_REPORT_1(0u,"PCDB::Printing values of pSearch_handle[i] %x",pSearch_handle[j] );	
j++;
}
while(i<5)
	{
XDEBUG_LOW_REPORT_2(0u,"PCDB::GSA_Test_SetStatus: comparing handle %x with hadle %x",search_handle,pSearch_handle[i] );
if( pSearch_handle[i] == search_handle)
 {
    match=XTRUE;
	break;
 }
i++;
	}
j=0;

while(j<5)
		{	  
	XDEBUG_LOW_REPORT_1(0u,"PCDB::Printing values of pSearch_handle[i] %x",pSearch_handle[j] ); 
	j++;
	}
if(match)
{
	search_stat[i]= search_status; 
	XDEBUG_LOW_REPORT_3(0u,"PCDB:GSA_Test_SetStatus:Setting status %d for handle %x for session=%d",search_stat[i],search_handle,i);
	 //GSA_Test_SetStatus(search_handle,search_status); 
	//  return GSA_API_STATUS_OK;
  }*/
   return GSA_API_STATUS_OK;
}

void GSA_AutocompCreateSessionCallbck(
                                GSA_OPERATION_HANDLE autocomp_handle,
                                GSA_AUTOCOMPLETE_CREATE_STATUS create_status,
                                GSA_USER_COOKIE user_ctx)
{

	 printf(" GSA_AutocompCreateSessionCallbck\n");
    switch(create_status)
    {
        case GSA_AUTOCOMPLETE_CREATE_STATUS_UNDEF:
        printf("GSA_AUTOCOMPLETE_CREATE_STATUS_UNDEF\n");
        break;

        case GSA_AUTOCOMPLETE_CREATE_FAILED:
        printf("GSA_AUTOCOMPLETE_CREATE_FAILED\n");
		break;
        case GSA_AUTOCOMPLETE_CREATE_SUCCCESS:
        printf("GSA_AUTOCOMPLETE_CREATE_SUCCESS\n");
		break;

        case GSA_AUTOCOMPLETE_CREATE_STATUS_LAST_VALUE:
        printf("GSA_AUTOCOMPLETE_CREATE_STATUS_LAST_VALUE\n");
        break;

        default:
       
        break;
    }

    
}


PUBFUNC GSA_PLUGIN_SEARCH_STATUS GSA_Test_GetStatus(XUSHORT SessionIndex)
{


	if(pSearch_handle[SessionIndex]!=INVALID_SRCH_HNDL)
 		
	{
    if(search_stat[SessionIndex]!= GSA_PLUGIN_SEARCH_STATUS_UNDEF)
	return search_stat[SessionIndex]; 
	else
		{

	return GSA_PLUGIN_SEARCH_STATUS_UNDEF;
		}
	}
	else
	{
 	printf("PCDB:ERROR: GSA_Test_GetStatus:No matched handle found ");
    return -1;
	}
}

PUBFUNC void GSA_Test_SetTotResultNum(GSA_PLUGIN_SEARCH_HANDLE   search_handle,uint32_t num_results)
{
	int i=0;
	XBOOL match=XFALSE;
	while(i<5)
		{
	if(pSearch_handle[i]== search_handle)
	 {
	    match=XTRUE;
		break;
	 }
	i++;
		}
	if(match)
	{
		tot_num_results[i]= num_results; 

	}
	else
	{
		
}

	printf(" GSA_Test_SetTotResultNum num_results=%d\n",num_results);
}


PUBFUNC   uint32_t  GSA_Test_GetTotResultNum(XUSHORT SessionIndex)
{
		
	if(pSearch_handle[SessionIndex]!=INVALID_SRCH_HNDL)
	{
 	printf(" GSA_Test_GetTotResultNum num_results=%d\n",tot_num_results[SessionIndex]);
	return tot_num_results[SessionIndex]; 
	}
	else
	{
	 return -1;
	}
}

PUBFUNC   uint32_t  GSA_Test_GetTotAutoCompResultNum(XUSHORT SessionIndex)
{
		
	if(pAutoCompHandle[SessionIndex]!=INVALID_SRCH_HNDL)
	{
 	printf(" GSA_Test_GetTotResultNum num_results=%d\n",tot_num_results[SessionIndex]);
	return tot_num_autocompresults[SessionIndex]; 
	}
	else
	{
	 return -1;
	}
}



PUBFUNC void GSA_Test_SetAutoCompTotResultNum(GSA_PLUGIN_AUTOCOMPLETE_HANDLE   search_handle,uint32_t num_results, GSA_RESULT_SYSTEM_DLIST result_list)
{
	XDEBUG_DEFINE_FUNC(GSA_Test_SetTotResultNum)

	int i=0,j;
	XBOOL match=XFALSE;
//	for(j=0;j<num_results;j++)
				
	while(i<5)
		{
	if(pAutoCompHandle[i]==search_handle)
	 {
	    match=XTRUE;
		break;
	 }
	i++;
		}
	if(match)
	{
		tot_num_autocompresults[i]= num_results; 
		//resultlist[i]=(GSA_RESULT_SYSTEM_DLIST*)malloc(sizeof(GSA_RESULT_SYSTEM_DLIST));
		resultlist[i]=result_list;
		XDEBUG_LOW_REPORT_2(0u,"PCDB:GSA_Test_SetTotResultNum:No of results %d for handle %d ",tot_num_autocompresults[i],pAutoCompHandle[i]);
	}
	else	{
		XDEBUG_LOW_REPORT_0(0u,"PCDB:ERROR:GSA_Test_SetTotResultNum:No matched handle found ");
	}
// PCDB_AutoCompResult( result_list,3);
}


PUBFUNC void GSA_Test_SetAutoCompStatus(GSA_PLUGIN_AUTOCOMPLETE_HANDLE  search_handle,GSA_PLUGIN_SEARCH_STATUS search_status)

{
	XDEBUG_DEFINE_FUNC(GSA_Test_SetStatus)

int i=0;
XBOOL match=XFALSE;
while(i<5)
	{
if(pAutoCompHandle[i]==search_handle)
 {
    match=XTRUE;
	break;
 }
i++;
	}
if(match)
{
	autocomp_stat[i]= search_status; 
	XDEBUG_LOW_REPORT_2(0u,"PCDB: GSA_Test_SetAutoCompStatus:Setting status %d for handle %d ",search_status,search_handle);
}
else
	{
	XDEBUG_LOW_REPORT_0(0u,"PCDB:ERROR: GSA_Test_SetAutoCompStatus:No matched handle found ");
	}
		 
}



GSA_API_STATUS	Droid_GSA_CreateParamBag_Autocomp(XUSHORT session,int testcaseid)
{
	GSA_AUTOCOMPLETE_CONFIGURATIONS* pAuoCompConf = NULL;
	GSA_PARAMETER_BAG_PARAMETER* 	pTestParamBag = 0;	
	pTestParamBag = &(param_BagTest_array[session][0]);
	pAuoCompConf = (GSA_AUTOCOMPLETE_CONFIGURATIONS*)malloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
	GSA_PARAMETER_BAG   	 		param_bag_handle =-1;
	GSA_API_STATUS		 	 		gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
 	GSA_OPERATION_HANDLE                autocomp_handle = -1;
	DROID_GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *l_ac_session;
		

	pTestParamBag->data.aggr_data.pData = (void*) pAuoCompConf;
	pTestParamBag->data.aggr_data.data_len= sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);


	pAuoCompConf->sort_criteria.criteria[0].field_type	= GSA_RESULT_SORT_FIELD_RESULT_NAME;
			pAuoCompConf->sort_criteria.criteria[0].order_type	= GSA_SORT_ORDER_DESCENDING;
			pAuoCompConf->sort_criteria.num_sort_criterion		= 1;
			pAuoCompConf->next_char_support 					= GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
			pAuoCompConf->available_keywords_display			= GSA_DISPLAY_AVAILABLE_KEYWORDS_ENBALE;
			pAuoCompConf->time_out_limit						= 6000;
			pAuoCompConf->max_results							= 25;
			pAuoCompConf->search_lang							= GSA_SEARCH_ISO639_ENGLISH;
			pAuoCompConf->char_encoding 						= GSA_ENCODING_UTF8;
			pAuoCompConf->string_type							= GSA_STRING_TYPE_SYSTEM_STRING;
			pAuoCompConf->search_type							= GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;
			pAuoCompConf->string_fields 						= GSA_SEARCH_STRING_FIELD_RESULT_NAME;
			/* pAuoCompConf->autocomplete_type */
			
			pTestParamBag->type 					= GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
			pTestParamBag->sources					=  GSA_SEARCH_SOURCE_DVR;
			pTestParamBag->operator 				= GSA_PARAMETER_OPERATOR_UNDEF;
			pTestParamBag->validity 				= GSA_PARAMETER_VALID;
			pTestParamBag->data.aggr_data.pData 	= pAuoCompConf;
			pTestParamBag->data.aggr_data.data_len	= sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);



	gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);

	auto_comp_param_handle[session]=param_bag_handle;
	
	if(gsa_status != GSA_API_STATUS_OK)
	{
	printf("ParamBag creation failed\n");
	}

	gsa_status=GSA_PARAMMGR_API_ParameterBagSetParameter(auto_comp_param_handle[session],pTestParamBag,1);

	
	if(gsa_status != GSA_API_STATUS_OK)
	{
	printf("ParamBag creation failed\n");
	}


	gsa_status = GSA_API_AutocompleteCreateSession(
                        auto_comp_param_handle[session],
                        &autocomp_handle,
                        (GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN) GSA_AutocompCreateSessionCallbck,
                        user_ctxt);

	l_ac_session = (DROID_GSA_SESSMGR_AUTOCOMPLETE_SESSION *)autocomp_handle;

//	pAutoCompHandle[session]=l_ac_session->pluginmgr_ac_instance;
	 printf("l_ac_session autocomp_handle=%x\n",autocomp_handle);

	 printf("l_ac_session=%x\n",l_ac_session->pluginmgr_ac_instance);

	
        if(gsa_status != GSA_API_STATUS_OK)
        {
           printf("ParamBag creation failed\n");
        }

}
GSA_API_STATUS	Droid_GSA_CreateParamBag(XUSHORT session,int testcaseid,int searchcase,XUCHAR *string)
{

	GSA_PARAMETER_BAG   	 		param_bag_handle =-1;
	GSA_API_STATUS		 	 		gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
	GSA_OPERATION_HANDLE 			search_handle;
	GSA_USER_COOKIE             	user_ctx = 0;
	GSA_PARAMETER_BAG_PARAMETER* 	pTestParamBag = 0;		 
	GSA_SYSTEM_STRING 			 	PBagstring = 0;
    XSTATUS 						strstatus;
	int i=0;

	printf("snigdha Droid_GSA_CreateParamBag\n");

	pConfig = (GSA_SEARCH_CONFIGURATIONS*) malloc(sizeof(GSA_SEARCH_CONFIGURATIONS));//memory needs to be freed
	pTestParamBag = &(param_BagTest_array[session][0]);

	/* set some default values*/
	pTestParamBag->type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
	pTestParamBag->sources = 1;
	pTestParamBag->reserved_sourcemask = 0;
	//pTestParamBag->operator =parambag->op;
	pTestParamBag->validity = GSA_PARAMETER_VALID;
	pConfig->source_list.source[0] = GSA_SEARCH_SOURCE_DVR; 
	//pConfig->source_list.source[1] = GSA_SEARCH_SOURCE_GROUP;
	pConfig->source_list.num_sources = 1;
	pConfig->is_collapse_disabled =1;//take from input:done
	pConfig->max_results_req = 50;
	pConfig->partial_threshold = 5;//input
	pConfig->time_out_limit = 50;//input
	pConfig->search_lang = GSA_SEARCH_ISO639_ENGLISH;
	pConfig->char_encoding = GSA_ENCODING_UTF8;

	/* read values from the defines structures as per testcase is */
	
	pConfig->sort_criteria.num_sort_criterion=gsastringsearchinputs[searchcase] .numsort;
	while(i<gsastringsearchinputs[searchcase] .numsort)
		{
	pConfig->sort_criteria.criteria[i].field_type = gsastringsearchinputs[searchcase] .sortfield[i];
    pConfig->sort_criteria.criteria[i].order_type = gsastringsearchinputs[searchcase] .sortorder[i];
	
	printf("snigdha Droid_GSA_CreateParamBag sortfield=%d\n",pConfig->sort_criteria.criteria[i].field_type);
	printf("snigdha Droid_GSA_CreateParamBag ordertype=%d\n",pConfig->sort_criteria.criteria[i].order_type);
	i++;
		}
	printf("snigdha Droid_GSA_CreateParamBag sercah string %s\n",string);
    if(string==NULL)   
	{
	if(gsastringsearchinputs[searchcase] .str!=" ")
	{
    	pConfig->string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    	strstatus = PCDB_Utils_CreateSystemString(
                            gsastringsearchinputs[searchcase].str,
                            GSA_SEARCH_ISO639_ENGLISH,
                            GSA_ENCODING_UTF8,
                            &PBagstring,
                            strlen(gsastringsearchinputs[searchcase].str));
    	printf("value of strstatus=%d \n",strstatus);
    	if(strstatus == XSTATUS_OK)
		{
        	pConfig->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;	 
        	pConfig->search_string_info.string_fields = gsastringsearchinputs[searchcase] .string_fields;
        	pConfig->search_string_info.search_string.string.system_string = PBagstring;
        	//printf("droid ,,,=%d\n",pConfig->search_string_info.string_fields);
		}
        //else
        // return strstatus;
	}
	else  /*NULL string*/
		{
	pConfig->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;	 
	pConfig->search_string_info.string_fields = 0;
	pConfig->search_string_info.search_string.string.system_string = NULL;
		}
	}

	else{
        pConfig->string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        strstatus = PCDB_Utils_CreateSystemString(string,
                                    GSA_SEARCH_ISO639_ENGLISH,
                                    GSA_ENCODING_UTF8,
                                    &PBagstring,
                                    strlen(string));
        printf("set real value of strstatus=%d \n",strstatus);
        if(strstatus == XSTATUS_OK)
        {
            pConfig->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;	 
            pConfig->search_string_info.string_fields =GSA_SEARCH_STRING_FIELD_RESULT_NAME;
            printf("set stringfields=%d \n",pConfig->search_string_info.string_fields );
            pConfig->search_string_info.search_string.string.system_string = PBagstring;
		}
    }
		

	pTestParamBag->data.aggr_data.pData = (void*) pConfig;
	pTestParamBag->data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);
	  
	gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);

	search_param_handle[session]=param_bag_handle;
	
	if(gsa_status != GSA_API_STATUS_OK)
	{
	printf("ParamBag creation failed\n");
	}

	gsa_status=GSA_PARAMMGR_API_ParameterBagSetParameter(search_param_handle[session],pTestParamBag,1);

	
	if(gsa_status != GSA_API_STATUS_OK)
	{
	printf("ParamBag creation failed\n");
	}


return gsa_status;	

}



GSA_PLUGIN_STATUS Droid_GSA_ValidateCrieteria(XUSHORT  SessionIndex,GSA_VALIDATION_TYPE validType)
{
		 printf("snigdha Droid_GSA_CreatevalidateCriteria\n");
	
	if(validType == GSA_VALIDATION_TYPE_SEARCH)
	{
//		ParamBag_Init(str,SessionIndex);
   		return Gsa_TEST_PCDB_Plugin->xCriteria_validationInterface(
   										search_param_handle[SessionIndex],
                                        &pSources,	validType);
	}
	else if(validType == GSA_VALIDATION_TYPE_AUTOCOMPLETE)
	{
		return Gsa_TEST_PCDB_Plugin->xCriteria_validationInterface(
									auto_comp_param_handle[SessionIndex],
		                            &pSources, validType);
	}
}


XSTATUS Droid_GSA_CreateAutoCompleteSession(XUSHORT  SessionIndex)
{

	GSA_PLUGIN_STATUS status;
	
	status=Gsa_TEST_PCDB_Plugin->xCreateAutoCompleteSession(&(pAutoCompHandle[SessionIndex]),auto_comp_param_handle[SessionIndex]);
	

	if(createsessioncalled  == 0)
	{
	printf("Droid_GSA_CreateAutoCompleteSession before subtraction=%x\n",pAutoCompHandle[SessionIndex]);
	pAutoCompHandle[SessionIndex]=pAutoCompHandle[SessionIndex] -0x10000;
	pAutoCompstarthandle= pAutoCompHandle[SessionIndex];
	}
	else
	pAutoCompHandle[SessionIndex]=pAutoCompstarthandle+ createsessioncalled;
	
		
	createsessioncalled++;
	printf("Droid_GSA_CreateAutoCompleteSession =%x\n",pAutoCompHandle[SessionIndex]);
	return status;
}



XSTATUS Droid_GSA_StartAutoComp(XUCHAR* str ,XUSHORT  SessionIndex)
{
 
	GSA_STRING_DATA				strData;
	XSTATUS					stat = X_ERROR;

	stat = PCDB_Utils_CreateSystemString(str,
                                        GSA_SEARCH_ISO639_ENGLISH,
                                        GSA_ENCODING_UTF8,
                                        &(strData.string.system_string),
                                        strlen(str));
	strData.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

	if(stat == X_OK)	{
    	return Gsa_TEST_PCDB_Plugin->xAutoCompleteStartInterface(pAutoCompHandle[SessionIndex],
                                                                &strData,15,
                                                                GSA_PLUGIN_AutoCompStartNotify,
                                                                user_ctxt);
	}
	
}

XSTATUS Droid_GSA_StopAutoComp(XUSHORT  SessionIndex)
{

	return	Gsa_TEST_PCDB_Plugin->xAutoCompleteStopInterface((pAutoCompHandle[SessionIndex]),GSA_PLUGIN_AutoCompStopNotify,user_ctxt);
}

GSA_PLUGIN_STATUS Droid_GSA_StartSearch(XUSHORT session)

{

	printf("pcdb GSA_Test_StartSearch \n");
	return Gsa_TEST_PCDB_Plugin->xSearchStartInterface( search_param_handle[session],pSources,&(pSearch_handle[ session]),GSA_PLUGIN_SearchStatNotify,user_ctxt);


}

GSA_PLUGIN_STATUS Droid_GSA_StopSearch(XUSHORT  SessionIndex)
{

   printf("pcdb GSA_Test_StopSearch searchHandle==%x\n", pSearch_handle[SessionIndex]);

   return Gsa_TEST_PCDB_Plugin->xStopSearchInterface(pSearch_handle[SessionIndex],
                                                     GSA_PLUGIN_StopSearchNotify,
                                                     user_ctxt);
}

GSA_PLUGIN_STATUS Droid_GSA_CloseSearch(XUSHORT  SessionIndex)
{
   return Gsa_TEST_PCDB_Plugin->xCloseSearchInterface(pSearch_handle[SessionIndex]);
}

GSA_PLUGIN_STATUS  Droid_GSA_RetrieveSearchResults(XUSHORT  SessionIndex,uint32_t retrieval_index,uint32_t* pNum_elems,GSA_RESULT_ELEM *gsaresultelem)
	{												
	GSA_PLUGIN_STATUS 				stat=GSA_PLUGIN_STATUS_NOT_OK;
	GSA_RESULT_SYSTEM_DLIST 		output_result_list;
	SYSTEMUTIL_DLIST_ListNode_t		Node;
	
	stat 		  = Gsa_TEST_PCDB_Plugin->xRetrieveResultsInterface(pSearch_handle[SessionIndex],retrieval_index,&pNum_elems,&output_result_list);
	
	if(stat == GSA_PLUGIN_STATUS_OK)
	{
	Node 		  = PCDB_ResultList_FirstNode (output_result_list);
	*gsaresultelem = *((GSA_RESULT_ELEM*) SYSTEMUTIL_DLIST_NodeGet(Node));
	}
	return stat;
	
	}
	
XSTATUS Droid_GSA_PrintSearchResultElement (GSA_RESULT_ELEM *pGsaSearchResult)

{
	GSA_SEARCH_LANGUAGE				   searchLang;		  
    GSA_SEARCH_CHAR_ENCODING 		   charEncoding;
    XUCHAR							   *pInputString=0;
	XSTATUS status;

	printf("Droid_GSA_PrintResultElement \n");	
	printf("Type =%d\n",pGsaSearchResult->type);
	printf("Relevancy Score =%d\n",pGsaSearchResult->relevancy_score);
	printf("Is_Collapsed =%d\n",pGsaSearchResult->is_collapsed);
	printf("Content Identifier =%s\n",pGsaSearchResult->content_identifier);

	if(pGsaSearchResult->type == GSA_RESULT_ELEM_TYPE_DVR_EVENT)
		{
	if(GSA_STRING_TYPE_SYSTEM_STRING == pGsaSearchResult->elem.dvr_info.result_name.string_type)
		{
	status=PCDB_Utils_GetSystemString (pGsaSearchResult->elem.dvr_info.result_name.string.system_string, 
															 (PCDB_STRING_ENCODING*)&charEncoding,
															 (PCDB_STRING_LANGUAGE*)&searchLang,
															 256,&pInputString);
	
	if(status == XSTATUS_OK)														 
	printf("Event Name=%s\n", pInputString);
		}

	printf("Locator Type=%d\n" ,pGsaSearchResult->elem.dvr_info.locator.type);
	printf("Locator int_id=%d\n", pGsaSearchResult->elem.dvr_info.locator.locator.int_id);
	printf("Recorded Time=%d\n", pGsaSearchResult->elem.dvr_info.recorded_time);
	printf("Dvr Flag=%d\n",pGsaSearchResult->elem.dvr_info.dvr_flag);
	printf("Series id =%d\n", pGsaSearchResult->elem.dvr_info.series_id);
	printf("Duration=%d\n", pGsaSearchResult->elem.dvr_info.duration);
	printf("Genre=%d\n",pGsaSearchResult->elem.dvr_info.genre);
	printf("Sub Genre=%d\n", pGsaSearchResult->elem.dvr_info.sub_genre);
	printf("Parental rating=%d\n", pGsaSearchResult->elem.dvr_info.parental_rating);
	printf("Content=%d\n", pGsaSearchResult->elem.dvr_info.content);
	 //printf(" pGsaSearchResult->extendedinfo///to do 
		}
	else
		{
	if(pGsaSearchResult->type == GSA_RESULT_ELEM_TYPE_GROUP_CONTENT)
		{
	if(GSA_STRING_TYPE_SYSTEM_STRING == pGsaSearchResult->elem.group_info.result_name.string_type)
		{
	status=PCDB_Utils_GetSystemString (pGsaSearchResult->elem.group_info.result_name.string.system_string, 
															 (PCDB_STRING_ENCODING*)&charEncoding,
															 (PCDB_STRING_LANGUAGE*)&searchLang,
															 256,
															 &pInputString);
	if(status == XSTATUS_OK)														 
	printf("Event Name=%s\n", pInputString);

	}

	printf("Locator Type=%d\n" ,pGsaSearchResult->elem.group_info.locator.type);
	printf("Locator int_id=%d\n", pGsaSearchResult->elem.group_info.locator.locator.int_id);
	printf("Attrib flags=%d\n",  pGsaSearchResult->elem.group_info.attrib_flags );
	printf("Series id =%d\n", pGsaSearchResult->elem.group_info.series_id);
	printf("Genre=%d\n",pGsaSearchResult->elem.group_info.genre);
	printf("Sub Genre=%d\n", pGsaSearchResult->elem.group_info.sub_genre);
	printf("Parental rating=%d\n", pGsaSearchResult->elem.group_info.parental_rating);
	printf("Content=%d\n", pGsaSearchResult->elem.group_info.content);
	 //printf(" pGsaSearchResult->extendedinfo///to do 


		}
		}
}

XSTATUS Droid_GSA_ValidateDvrFlags(XPROGHANDLE prog_handle,XULONG gsaresultvalue)

{
	XCATHANDLE  	cat_handle ;
	XSTATUS			status=XSTATUS_ERROR; 
	XUSHORT     	num_items;
	XPROP_TYPE		prop_type;
	XULONG       	catalog_val;
	XDATA           data_val;
    XBOOL           bol;
    XUCHAR        	string_val;
    XULONG        	booking_type;
	XUCHAR			*pInputString=0;
	XUCHAR			StreamDef = XSTREAM_DEFINITION_TYPE_UNDEF;
    GSA_RESULT_ATTRIB  expectedval = 0;


	status= XAPP_CTLG_GetProperty(prog_handle,E_XCATALOG_PROP_BOOKING_TYPE,&data_val,&bol,&string_val,&booking_type,&prop_type);
	status= XAPP_CTLG_GetProperty(prog_handle,E_XCATALOG_PROP_STREAM_DEFINITION_TYPE,&data_val,&bol,&string_val,&StreamDef,&prop_type);
	

	expectedval |= 
                  (StreamDef == XSTREAM_DEFINITION_TYPE_VIDEO_3D)? GSA_RESULT_ATTRIB_3D :
                  (StreamDef == XSTREAM_DEFINITION_TYPE_VIDEO_HD)? GSA_RESULT_ATTRIB_HD : 
                                                                  GSA_RESULT_ATTRIB_SD;

	if(booking_type & F_XBOOKING_TYPE_PUSH){		
	expectedval |=  GSA_RESULT_ATTRIB_PUSH;
	}
	else if(booking_type & F_XBOOKING_TYPE_PULL){
	expectedval |=  GSA_RESULT_ATTRIB_PDL;
	}
	else if((booking_type & F_XBOOKING_TYPE_RECURRING) &&(booking_type & F_XBOOKING_TYPE_SERIES)) {
	expectedval |= GSA_RESULT_ATTRIB_SERIES;
	}
   	else    
   	expectedval |=  GSA_RESULT_ATTRIB_USER_RECORED;

   	if(expectedval == gsaresultvalue)
		status=XSTATUS_OK;

	printf("Droid_GSA_ValidateDvrFlags [validation status]=%d [expected]=%d [actual]=%d\n",status,expectedval,gsaresultvalue);	
	return status;	
	
}






XSTATUS Droid_GSA_ValidateNumbers(XULONG prop,XPROGHANDLE		prog_handle,XULONG gsaresultvalue)

{
	XDEBUG_DEFINE_FUNC(Droid_GSA_ValidateNumbers)

	XCATHANDLE  	cat_handle ;
	XSTATUS			status=XSTATUS_ERROR; 
	XUSHORT     	num_items;
	XPROP_TYPE		prop_type;
	XULONG       	catalog_val;
	XDATA           data_val;
    XBOOL           bol=0;
    XUCHAR        	string_val;
    XULONG        	number_val=0;
	XBOOL 			strategy;
	
	

	status= XAPP_CTLG_GetProperty(prog_handle,prop,&data_val,&bol,&string_val,&number_val,&prop_type);
	XERR_GO(status == XSTATUS_OK);

	switch(prop)
		{

	case E_XCATALOG_PROP_RECORD_BOOKING_STATUS:
		
		status= XAPP_CTLG_GetProperty(prog_handle,E_XCATALOG_PROP_IS_FAILED,&data_val,&bol,&string_val,&number_val,&prop_type);
		XERR_GO(status == XSTATUS_OK);

		
		status= XAPP_CTLG_GetProperty(prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD,&data_val,&strategy,&string_val,&number_val,&prop_type);
		XERR_GO(status == XSTATUS_OK);
		
		if((bol == XTRUE) && (strategy ==XTRUE))		
		number_val=E_PCDB_RECORD_STATUS_FAILED;
		XDEBUG_LOW_REPORT_1(0u,"snigdha value=%d \n",number_val);
		status=(number_val == gsaresultvalue)?XSTATUS_OK:X_ERROR;
		XDEBUG_LOW_REPORT_4(0u,"Droid_GSA_ValidateNumbers [prop]=%d [validation status]=%d [expected]=%d [actual]=%d\n",prop,status,number_val,gsaresultvalue);
		return status;
		break;

	case E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS:
		status= XAPP_CTLG_GetProperty(prog_handle,E_XCATALOG_PROP_IS_FAILED,&data_val,&bol,&string_val,&number_val,&prop_type);
		XERR_GO(status == XSTATUS_OK);

		status= XAPP_CTLG_GetProperty(prog_handle,E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,&data_val,&strategy,&string_val,&number_val,&prop_type);
		XERR_GO(status == XSTATUS_OK);
		
		if((bol == XTRUE) && (strategy ==XTRUE))
		number_val=E_PCDB_DOWNLOAD_STATUS_FAILED;
		XDEBUG_LOW_REPORT_1(0u,"snigdha value=%d \n",number_val);
		status=(number_val == gsaresultvalue)?XSTATUS_OK:X_ERROR;
		XDEBUG_LOW_REPORT_4(0u,"Droid_GSA_ValidateNumbers [prop]=%d [validation status]=%d [expected]=%d [actual]=%d\n",prop,status,number_val,gsaresultvalue);
		return status;
		break;

	case E_XCATALOG_PROP_REMINDER_BOOKING_STATUS:
		
		status= XAPP_CTLG_GetProperty(prog_handle,E_XCATALOG_PROP_IS_FAILED,&data_val,&bol,&string_val,&number_val,&prop_type);
		XERR_GO(status == XSTATUS_OK);
		
		status= XAPP_CTLG_GetProperty(prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND,&data_val,&strategy,&string_val,&number_val,&prop_type);
		XERR_GO(status == XSTATUS_OK);
		
		if((bol == XTRUE) && (strategy ==XTRUE))
		number_val=E_PCDB_REMINDER_STATUS_FAILED ;
		XDEBUG_LOW_REPORT_1(0u,"snigdha value=%d \n",number_val);
		status=(number_val == gsaresultvalue)?XSTATUS_OK:X_ERROR;
		XDEBUG_LOW_REPORT_4(0u,"Droid_GSA_ValidateNumbers [prop]=%d [validation status]=%d [expected]=%d [actual]=%d\n",prop,status,number_val,gsaresultvalue);
		return status;
		break;

	default:
		break;
		}
		
		

	
	switch(prop_type)
		{

		case E_XPROP_TYPE_ULONG:
		case E_XPROP_TYPE_LONG:
		case E_XPROP_TYPE_USHORT:
		case E_XPROP_TYPE_CHAR:
		case E_XPROP_TYPE_SHORT:
		case E_XPROP_TYPE_UCHAR:
			status=(number_val == gsaresultvalue)?XSTATUS_OK:X_ERROR;
			XDEBUG_LOW_REPORT_4(0u,"Droid_GSA_ValidateNumbers [prop]=%d [validation status]=%d [expected]=%d [actual]=%d\n",prop,status,number_val,gsaresultvalue);
			break;
	
		case E_XPROP_TYPE_BOOLEAN:			
			status=(bol== gsaresultvalue)?XSTATUS_OK:X_ERROR;
			XDEBUG_LOW_REPORT_4(0u,"Droid_GSA_ValidateNumbers [prop]=%d [validation status]=%d [expected]=%d [actual]=%d\n",prop,status,bol,gsaresultvalue);
			break;

		default:
			status=X_ERROR;			
			break;
		}

	XDEBUG_EXIT_POINT;
	return status;
}

XSTATUS Droid_GSA_MatchIn_Title(int testcaseid,  XUCHAR	 **pGsaSearchResultstring,int *expected_rel_score)

{
	XSTATUS			status=XSTATUS_ERROR; 
 	XUCHAR        	string_val[50];
	XUCHAR        	SearchStr[50];
	int searchstrlen=0,tokenlength=0,i=0;
	char * token;
	XBOOL match=XTRUE;
	//int expected_rel_score;
	

	printf ("Result String %s \n",*pGsaSearchResultstring);
	strcpy(string_val,*pGsaSearchResultstring);//This cpy is for strtok which crashes is XUCHAR* IS PASSED
	printf ("Search String %s\n ",gsastringsearchinputs[testcaseid] .str);
	
    /*Exact match of search string in title  */
	if(strcasecmp(*pGsaSearchResultstring,gsastringsearchinputs[testcaseid] .str) == 0)
	{
	*expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	status= XSTATUS_OK;
	return status;
	}
	else
	 {
	 /*Partial match of search string in title that strats with  */
	token = strtok (string_val," ,.:");//	Got the first word
	printf ("token %s\n ",token);
	tokenlength	=strlen(token);
	searchstrlen=strlen(gsastringsearchinputs[testcaseid] .str);	

	if(tokenlength >= searchstrlen)

	{
	
	while(i<searchstrlen && token!=NULL && *gsastringsearchinputs[testcaseid] .str!=NULL)
	{
		if( *gsastringsearchinputs[testcaseid] .str == *token )
		{
		i++;
		token++;
		gsastringsearchinputs[testcaseid] .str++;
		}
		else
		{
		match=XFALSE;
		break;
		}
	}

	if( match==XTRUE )
	{
		*expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
		status=XSTATUS_OK;
		return status;
	}

		}	
	/*check full word match   */
	match=XFALSE;
	  do{
			token = strtok (NULL," ,.:");//	Got the first word
		if(token!=NULL){
			printf ("token %s \n",token);
			if(strcmp(token,gsastringsearchinputs[testcaseid] .str) == 0)
			match=XTRUE;
			}
		}while(token!=NULL);
	
	 }
   if( match==XTRUE )
   	{
	expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
	status=XSTATUS_OK;
   	}
   else
	status=XSTATUS_ERROR;
   
   	return status;	


}


XSTATUS Droid_GSA_MatchIn_Synopsis(int testcaseid,  XUCHAR	 **pGsaSearchResultstring,int *expected_rel_score)

{
	XSTATUS			status=XSTATUS_ERROR; 
 	XUCHAR        	string_val[50];
	XUCHAR        	SearchStr[50];
	int searchstrlen=0,tokenlength=0,i=0;
	char * token;
	XBOOL match=XTRUE;
//	int expected_rel_score;
	

	printf ("Result String %s \n",*pGsaSearchResultstring);
	strcpy(string_val,*pGsaSearchResultstring);//This cpy is for strtok which crashes is XUCHAR* IS PASSED
	printf ("Search String %s ",gsastringsearchinputs[testcaseid] .str);
	
    /*Exact match of search string in title  */
	if(strcmp(*pGsaSearchResultstring,gsastringsearchinputs[testcaseid] .str) == 0)
	{
	*expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	status= XSTATUS_OK;
	return status;
	}
	else
	 {
	 /*Partial match of search string in title that strats with  */
	token = strtok (string_val," ,.:");//	Got the first word
	printf ("token %s ",token);
	tokenlength	=strlen(token);
	searchstrlen=strlen(gsastringsearchinputs[testcaseid] .str);	

	if(tokenlength < searchstrlen)
	  {
	status=XSTATUS_ERROR;
	return status;
	  }

	while(i<searchstrlen && token!=NULL && *gsastringsearchinputs[testcaseid] .str!=NULL)
	{
		if( *gsastringsearchinputs[testcaseid] .str == *token )
		{
		i++;
		token++;
		gsastringsearchinputs[testcaseid] .str++;
		}
		else
		{
		match=XFALSE;
		break;
		}
	}

	if( match==XTRUE )
	{
		*expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
		status=XSTATUS_OK;
		return status;
	}

		
	else/*check full word match   */
	{
	  do{
			token = strtok (NULL," ,.:");//	Got the first word
		if(token!=NULL){
			if(strcmp(token,gsastringsearchinputs[testcaseid] .str) == 0)
			match=XTRUE;
			}
		}while(token!=NULL);
	}
	 }
   if( match==XTRUE )
   	{
	expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
	status=XSTATUS_OK;
   	}
   else
	status=XSTATUS_ERROR;
   
   	return status;	


}

	
	


XSTATUS Droid_GSA_ValidateStrings(int testcaseid,  XUCHAR	 **pGsaSearchResultstring,int *expected_rel_score)

{
	XSTATUS			status=XSTATUS_ERROR; 
	XUCHAR        	string_val[50];
	XUCHAR        	SearchStr[50];
	int searchstrlen=0,tokenlength=0,i=0;
	char * token;
	XBOOL match=XTRUE;
	
	
	switch(gsastringsearchinputs[testcaseid] .string_fields)
		{
    case GSA_SEARCH_STRING_FIELD_RESULT_NAME:
		status=Droid_GSA_MatchIn_Title(testcaseid,pGsaSearchResultstring,&expected_rel_score);
		break;
		

	case GSA_SEARCH_STRING_FIELD_SYNOPSIS:
		status=Droid_GSA_MatchIn_Synopsis(testcaseid,pGsaSearchResultstring,&expected_rel_score);
		break;

	case GSA_SEARCH_STRING_FIELD_ALL:

		status=Droid_GSA_MatchIn_Title(testcaseid,pGsaSearchResultstring,&expected_rel_score);
		if(status!= XSTATUS_OK)
		status=Droid_GSA_MatchIn_Synopsis(testcaseid,pGsaSearchResultstring,&expected_rel_score);
		
		
	default:
		break;
		
	}
		
#if 0
	printf ("Result String %s \n",*pGsaSearchResultstring);
	strcpy(string_val,*pGsaSearchResultstring);//This cpy is for strtok which crashes is XUCHAR* IS PASSED
	printf ("Search String %s \n",gsastringsearchinputs[testcaseid] .str);
	
    /*Exact match of search string in title  */
	if(strcmp(*pGsaSearchResultstring,gsastringsearchinputs[testcaseid] .str) == 0)
	{
	expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	status= XSTATUS_OK;
	return status;
	}
	else
	 {
	 /*Partial match of search string in title that strats with  */
	token = strtok (string_val," ,.:");//	Got the first word
	printf ("token %s \n",token);
	tokenlength	=strlen(token);
	searchstrlen=strlen(gsastringsearchinputs[testcaseid] .str);	

	if(tokenlength < searchstrlen)
	  {
	status=XSTATUS_ERROR;
	return status;
	  }

	while(i<searchstrlen && token!=NULL && *gsastringsearchinputs[testcaseid] .str!=NULL)
	{
		if( *gsastringsearchinputs[testcaseid] .str == *token )
		{
		i++;
		token++;
		gsastringsearchinputs[testcaseid] .str++;
		}
		else
		{
		match=XFALSE;
		break;
		}
	}

	if( match==XTRUE )
	{
		expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
		status=XSTATUS_OK;
		return status;
	}

		
	else/*check full word match   */
	{
	  do{
			token = strtok (NULL," ,.:");//	Got the first word
		if(token!=NULL){
			printf ("token %s \n",token);
			if(strcmp(token,gsastringsearchinputs[testcaseid] .str) == 0)
			match=XTRUE;
			}
		}while(token!=NULL);
	}
	 }
   if( match==XTRUE )
   	{
	expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
	status=XSTATUS_OK;
   	}
   else
	status=XSTATUS_ERROR;
 #endif  
   	return status;
	
}

XSTATUS Droid_GSA_GenreSubgentre(XPROGHANDLE		prog_handle,XUCHAR genre ,XUCHAR subgenre)

{
	XDEBUG_DEFINE_FUNC(Droid_GSA_GenreSubgentre)

	XCATHANDLE  	cat_handle ;
	XSTATUS			status=XSTATUS_ERROR; 
	XUSHORT     	num_items;
	XPROP_TYPE		prop_type;
	XULONG       	catalog_val;
	XDATA           data_val;
    XBOOL           bol;
    XUCHAR        	string_val;
    XULONG        	number_val;
	XUCHAR 			expected_genre;
	XUCHAR 			expected_subgenre;


	status= XAPP_CTLG_GetProperty(prog_handle,E_XCATALOG_PROP_GENRE,&data_val,&bol,&string_val,&number_val,&prop_type);

	expected_subgenre= PCDB_XCAT_SUB_GENRE_MASK_BITS & number_val;
    expected_genre = number_val & PCDB_XCAT_GENRE_MASK_BITS;
    expected_genre >>= PCDB_XCAT_GENRE_SHIFT;

	if((genre == expected_genre) && (subgenre == expected_subgenre))
		status=XSTATUS_OK;
	
//	XDEBUG_LOW_REPORT_6(0u,"Droid_GSA_GenreSubgentre [validation status]=%d  genre=%d expected_subgenre=%d actualsubgenre=%d expected_genre=%d actualgenre%d\n",status,number_val,expected_subgenre,subgenre,expected_genre,genre);

	XDEBUG_LOW_REPORT_6(0u,"Droid_GSA_GenreSubgentre [validation status]=%d genre=%d expected_subgenre=%d actualsubgenre=%d expected_genre=%d actualgenre%d\n",status,number_val,expected_subgenre,subgenre,expected_genre,genre);

   return status;		
}


XSTATUS Droid_GSA_ValidateSearchResult(int testcaseid,GSA_RESULT_ELEM *pGsaSearchResult)

{
	XSTATUS 					status;
	XCATHANDLE					cat_handle ; 
	XPROGHANDLE 				prog_handle;
	GSA_SEARCH_CHAR_ENCODING 	charEncoding;
    XUCHAR						*pInputString=0;
	GSA_SEARCH_LANGUAGE			searchLang;	
	int 						expected_rel_score;

	printf("Droid_GSA_ValidateSearchResult \n");	
	status = XAPP_GetCatalog ( &cat_handle ) ; 
	status = XCATALOG_FindById ( cat_handle, &prog_handle,  pGsaSearchResult->elem.dvr_info.locator.locator.int_id ) ;
	printf("parental locking=%d\n", pGsaSearchResult->elem.group_info.parental_rating);	

	if(pGsaSearchResult->type == GSA_RESULT_ELEM_TYPE_DVR_EVENT)
		{
	status =Droid_GSA_ValidateNumbers(E_XCATALOG_PROP_SERIES_ID,prog_handle,pGsaSearchResult->elem.group_info.series_id);
	status|=Droid_GSA_ValidateNumbers(E_XCATALOG_PROP_PARENTAL_LOCK,prog_handle,pGsaSearchResult->elem.group_info.parental_rating);
	status|=Droid_GSA_ValidateNumbers(E_XCATALOG_PROP_RECORD_TIME,prog_handle, pGsaSearchResult->elem.dvr_info.recorded_time);
	status|=Droid_GSA_ValidateNumbers(E_XCATALOG_PROP_FLAGS,prog_handle,pGsaSearchResult->elem.dvr_info.content);
	status|=Droid_GSA_ValidateDvrFlags(prog_handle,pGsaSearchResult->elem.dvr_info.dvr_flag);
	status|=Droid_GSA_GenreSubgentre(prog_handle,pGsaSearchResult->elem.dvr_info.genre ,pGsaSearchResult->elem.dvr_info.sub_genre);
	if(GSA_STRING_TYPE_SYSTEM_STRING == pGsaSearchResult->elem.dvr_info.result_name.string_type)
			{
		status=PCDB_Utils_GetSystemString (pGsaSearchResult->elem.dvr_info.result_name.string.system_string, 
																 (PCDB_STRING_ENCODING*)&charEncoding,
																 (PCDB_STRING_LANGUAGE*)&searchLang,
																 256,&pInputString);
		
		if(status == XSTATUS_OK)														 
		printf("-----Event Name=%s\n", pInputString);
			}

  	
	//status|=Droid_GSA_ValidateStrings(E_XCATALOG_PROP_EVENT_NAME,prog_handle,pInputString);*/
	status|=Droid_GSA_ValidateStrings(testcaseid,&pInputString,&expected_rel_score);
	
		}

	//printf("Locator Type=%d\n" ,pGsaSearchResult->elem.dvr_info.locator.type);//GSA_LOCATOR_TYPE_PROGRAM_ID
		
	else
		{
	if(pGsaSearchResult->type == GSA_RESULT_ELEM_TYPE_GROUP_CONTENT)
		{

		}



}
	
	printf("Droid_GSA_ValidateSearchResult :status=%d\n",status);
	return status;
}


XSTATUS  Droid_GSA_RetrieveAutoCompResults(XUSHORT  SessionIndex,uint32_t retrieval_index,GSA_AUTOCOMPLETE_RESULT_ELEMENT *gsaresultelem,SYSTEMUTIL_DLIST_ListNode_t *save_node)

	{												

	XDEBUG_DEFINE_FUNC(Droid_GSA_RetrieveAutoCompResults)

	GSA_PLUGIN_STATUS 				stat=GSA_PLUGIN_STATUS_NOT_OK;
	SYSTEMUTIL_DLIST_ListNode_t		Node;
	static SYSTEMUTIL_DLIST_ListNode_t p_result_node;
	GSA_AUTOCOMPLETE_RESULT_ELEMENT *dlist_result_elem = NULL;

	if(retrieval_index == 0){
	stat=SYSTEMUTIL_DLIST_RemoveFirst((SYSTEMUTIL_DLIST_List_t)resultlist[SessionIndex],&p_result_node);
	//save_node=&p_result_node;
	}
	else{
	p_result_node = SYSTEMUTIL_DLIST_Next((SYSTEMUTIL_DLIST_List_t)resultlist[SessionIndex],p_result_node);
	//save_node=&p_result_node;
	}
	
	*gsaresultelem = *(GSA_AUTOCOMPLETE_RESULT_ELEMENT*)SYSTEMUTIL_DLIST_NodeGet( p_result_node);  
	

	return stat;
	
	}


	XSTATUS Droid_GSA_PrintAutoCompResultElement (GSA_AUTOCOMPLETE_RESULT_ELEMENT *pGsaSearchResult)
	
	{
		GSA_SEARCH_LANGUAGE 			   searchLang;		  
		GSA_SEARCH_CHAR_ENCODING		   charEncoding;
		XUCHAR							   *pInputString=0;
		XSTATUS status=X_ERROR;
	
		printf("Droid_GSA_PrintAutoCompResultElement \n");	
		printf("nb_results =%d\n",pGsaSearchResult->nb_results);
		printf("result_source =%d\n",pGsaSearchResult->result_source);
		printf("result_attributes =%d\n",pGsaSearchResult->result_attributes);

	

		if(GSA_STRING_TYPE_SYSTEM_STRING == pGsaSearchResult->result_name.string_type)
			{
		status=PCDB_Utils_GetSystemString (pGsaSearchResult->result_name.string.system_string, 
																 (PCDB_STRING_ENCODING*)&charEncoding,
																 (PCDB_STRING_LANGUAGE*)&searchLang,
																 256,&pInputString);
																 
		
		if(status == XSTATUS_OK)														 
		printf("Event Name=%s\n", pInputString);
			}
	
		return status;
		
		
		
		
	}



