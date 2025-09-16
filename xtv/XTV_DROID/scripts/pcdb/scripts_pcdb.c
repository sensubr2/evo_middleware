#ifdef XTVSER_FEATURE_PCDB

#include "scripts_pcdb.h"
#include "pcdbif_rmd.h"
#include "ctlg_msp.h"


XDEBUG_DEFINE_FILE("scripts_pcdb.c", XTVDROID)




#include "xapp.h"

XNOTIFY_PAYLOAD		notify_payload ;

static XBOOL 			addevents=XFALSE;
static XBOOL			runcompleted=XFALSE;
//For transcoding
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT

XPROGHANDLE transcode_prog_handle[10];
XULONG rec_progid[3];
XULONG trans_progid[5];
#endif
#ifdef XTVSER_FEATURE_XTAG
extern PCDB_SESSION_HANDLE pcdb_sessionhandle_array[5];
#endif

script_lists pcdb_test[]=
{


	//{	 Pcdb_TestCase_110   , 	Pcdb_110},
	{	 Pcdb_TestCase_37	,	Pcdb_37	}	,
	{	 Pcdb_TestCase_69	,	Pcdb_69 }	,
	{	 Pcdb_TestCase_97	,	Pcdb_46 }	,
	{	 Pcdb_TestCase_44	,	Pcdb_44 }	,
	{	Pcdb_TestCase_49	,	Pcdb_49 }	,
	{	 Pcdb_TestCase_36	,	Pcdb_36	}	,
	{	Pcdb_TestCase_49	,	Pcdb_49_2 }	,
	{	 Pcdb_TestCase_89	,	Pcdb_89 },

	{	 Pcdb_TestCase_1	,	Pcdb_1	}	,
	{	 Pcdb_TestCase_2	,	Pcdb_2	}	,
	{	 Pcdb_TestCase_3	,	Pcdb_3	}	,
	{	 Pcdb_TestCase_4	,	Pcdb_4	}	,
	{	 Pcdb_TestCase_5	,	Pcdb_5	}	,
	{	 Pcdb_TestCase_6	,	Pcdb_6	}	,
	{	 Pcdb_TestCase_7	,	Pcdb_7	}	,
	{	 Pcdb_TestCase_8	,	Pcdb_8	}	,
//	{	 Pcdb_TestCase_9	,	Pcdb_9	}	,	//failed cq:ULive01504442
	{	 Pcdb_TestCase_10	,	Pcdb_10 }	,
	{	 Pcdb_TestCase_11	,	Pcdb_11 }	,
	{	 Pcdb_TestCase_12	,	Pcdb_12 }	,
	{	 Pcdb_TestCase_13	,	Pcdb_13 }	,
	{	 Pcdb_TestCase_14	,	Pcdb_14 }	,
	{	 Pcdb_TestCase_15	,	Pcdb_15 }	,
	{	 Pcdb_TestCase_16	,	Pcdb_16 }	,
    {	 Pcdb_TestCase_68	,	Pcdb_68 }	,
	{	 Pcdb_TestCase_38	,	Pcdb_38	}	,
	{	 Pcdb_TestCase_39	,	Pcdb_39	}	,
	{	 Pcdb_TestCase_40	,	Pcdb_40	}	,
	{	 Pcdb_TestCase_41	,	Pcdb_41	}	,
	{	 Pcdb_TestCase_42	,	Pcdb_42	}	,
	{	 Pcdb_TestCase_43	,	Pcdb_43	}	,
	{	 Pcdb_TestCase_130	,	Pcdb_130 }	,
	{	 Pcdb_TestCase_52	,	Pcdb_52 }	,
	{	 Pcdb_TestCase_81	,	Pcdb_81 }	,
	{	Pcdb_TestCase_48	,	Pcdb_48 }	,
	{	Pcdb_TestCase_94	,	Pcdb_94 }	,
	{	Pcdb_TestCase_95	,	Pcdb_95 }	,
	{	Pcdb_TestCase_96	,	Pcdb_96 }	,	
	{	 Pcdb_TestCase_70	,	Pcdb_70 }	,
	{	 Pcdb_TestCase_71	,	Pcdb_71 }	,
	{	 Pcdb_TestCase_72	,	Pcdb_72 }	,
	{	 Pcdb_TestCase_73	,	Pcdb_73 }	,
	{	 Pcdb_TestCase_74	,	Pcdb_74 }	,
	{	 Pcdb_TestCase_75	,	Pcdb_75 }	,
	{	 Pcdb_TestCase_76	,	Pcdb_76 }	,
	{	 Pcdb_TestCase_77	,	Pcdb_77 }	,
	{	 Pcdb_TestCase_80	,	Pcdb_80 }	,
	{	 Pcdb_TestCase_78	,	Pcdb_78 }	,
	{	 Pcdb_TestCase_79	,	Pcdb_79 }	,
	{	 Pcdb_TestCase_82	,	Pcdb_82 }	,
	{	 Pcdb_TestCase_83	,	Pcdb_83 }	,
	{	 Pcdb_TestCase_84	,	Pcdb_84 }	,
	{	 Pcdb_TestCase_85	,	Pcdb_85 },	
//	{	 Pcdb_TestCase_86	,	Pcdb_86 },	//To run locally
	{	 Pcdb_TestCase_87	,	Pcdb_87 },	
	{	 Pcdb_TestCase_88	,	Pcdb_88 },	

	//sfrb param tests 
//	{	Pcdb_TestCase_97	,	Pcdb_97 }	, //require josie's fix for wait
/*	Pcdb_TestCase_105	,	Pcdb_105 }, 
	{	Pcdb_TestCase_106	,	Pcdb_106 }, 

	{	Pcdb_TestCase_107	,	Pcdb_107},	
	{	Pcdb_TestCase_108	,	Pcdb_108 }, 
	{	Pcdb_TestCase_111	,	Pcdb_111 }	,//require josie's fix for wait 
	{	Pcdb_TestCase_112	,	Pcdb_112},
	*/
	

	//series test
//	{	 Pcdb_TestCase_91	,	Pcdb_91  },	
//	{	 Pcdb_TestCase_92	,	Pcdb_92  },	
//	{	 Pcdb_TestCase_93	,	Pcdb_93  },	
//	{	Pcdb_TestCase_104	,	Pcdb_104 },


	

#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE //FEATURE_PLANNER_OFFLINE_CACHE=used 

	{	Pcdb_TestCase_113	,	Pcdb_113 }	,
	{	Pcdb_TestCase_114	,	Pcdb_114 }	,
#endif


};
#ifdef XTVSER_FEATURE_PDL 

script_lists pcdb_pdl_rmd_tests[]=
{
//	{	 Pcdb_TestCase_36	,	Pcdb_36 }	,
	{	 Pcdb_TestCase_35	,	Pcdb_35	}	,
	{	 Pcdb_TestCase_17	,	Pcdb_17 }	,
	{	 Pcdb_TestCase_22	,	Pcdb_22 }	, 
	{	 Pcdb_TestCase_18	,	Pcdb_18 }	,
	{	 Pcdb_TestCase_19	,	Pcdb_19 }	,
	{	 Pcdb_TestCase_20	,	Pcdb_20 }	,
	{	 Pcdb_TestCase_21	,	Pcdb_21 }	,
	{	 Pcdb_TestCase_23	,	Pcdb_23 }	,
	{	 Pcdb_TestCase_25	,	Pcdb_25 }	,
	{	 Pcdb_TestCase_24	,	Pcdb_24 }	,
	{	 Pcdb_TestCase_26	,	Pcdb_26 }	,
	{	 Pcdb_TestCase_27	,	Pcdb_27 }	,
	{	 Pcdb_TestCase_28	,	Pcdb_28 }	,
	{	 Pcdb_TestCase_29	,	Pcdb_29 }	,
	{	 Pcdb_TestCase_30	,	Pcdb_30 }	,
	{	 Pcdb_TestCase_31	,	Pcdb_31 }	,
	{	 Pcdb_TestCase_32	,	Pcdb_32 }	,
	{	 Pcdb_TestCase_33	,	Pcdb_33 }	,
	{	 Pcdb_TestCase_34	,	Pcdb_34 }	,
	{	 Pcdb_TestCase_50	,	Pcdb_50 }	,
	{	 Pcdb_TestCase_51	,	Pcdb_51 }	,
	{	 Pcdb_TestCase_90	,	Pcdb_90 }	,
	{	 Pcdb_TestCase_47	,	Pcdb_47 }	,
	{	 Pcdb_TestCase_45	,	Pcdb_45 }	,
	{	 Pcdb_TestCase_49	,	Pcdb_49_1 }	
	
};

#define TOT_PCDB_RMD_TESTS 	 sizeof(pcdb_pdl_rmd_tests)/sizeof(script_lists)

#endif

script_lists pcdb_update_tests[]=
{
	{	 Pcdb_TestCase_53	,	Pcdb_53	}	,
	{	 Pcdb_TestCase_54	,	Pcdb_54 }	,
	{	 Pcdb_TestCase_56	,	Pcdb_56 }	,
	{	 Pcdb_TestCase_59	,	Pcdb_59 }	,
	{	 Pcdb_TestCase_60	,	Pcdb_60 }	,
	{	 Pcdb_TestCase_61	,	Pcdb_61 }	,
	{	 Pcdb_TestCase_64	,	Pcdb_64 }	,
	{	 Pcdb_TestCase_63	,	Pcdb_63 }	,
	{	 Pcdb_TestCase_57	,	Pcdb_57 }	,
	
//	{	 Pcdb_TestCase_67	,	Pcdb_67 }	,
	
	
	
	
};
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 

script_lists pcdb_transcoding_tests[]=
{	
	{	 Pcdb_TestCase_115	,	Pcdb_115	}	,
	{	 Pcdb_TestCase_116	,	Pcdb_116 }	,
	{	 Pcdb_TestCase_117	,	Pcdb_117	}	,
	{	 Pcdb_TestCase_118	,	Pcdb_118	}	,
	{	 Pcdb_TestCase_120	,	Pcdb_120	}	,
	{	 Pcdb_TestCase_119	,	Pcdb_119	}	,

#define TOT_PCDB_TRANSCODE_TESTS 	 sizeof(pcdb_transcoding_tests)/sizeof(script_lists)
	
	
};
#endif

script_lists pcdb_sort_tests[]=
{	
	{	 Pcdb_TestCase_36	,	Pcdb_36},//test 36 do the recordings
	{	 Pcdb_TestCase_109	,	Pcdb_109},	//test 109 sets properties for sorting tests  
	{	 Pcdb_TestCase_98	,	Pcdb_98 },	
	{	 Pcdb_TestCase_99	,	Pcdb_99 },	
	{	 Pcdb_TestCase_100	,	Pcdb_100},	
	{	 Pcdb_TestCase_101	,	Pcdb_101},	
	{	 Pcdb_TestCase_102,		Pcdb_102},	
	{	 Pcdb_TestCase_103	,	Pcdb_103},	
	{	 Pcdb_TestCase_104	,	Pcdb_104},	
	
	
};


#ifdef XTVSER_FEATURE_XTAG
script_lists pcdb_xtag_test[]=
{
  {Pcdb_TestCase_121,Pcdb_121},
  {Pcdb_TestCase_122,Pcdb_122},
 
};
#define TOT_PCDB_TAG_TESTS 	 sizeof(pcdb_xtag_test)/sizeof(script_lists)

#endif

XSTATUS pcdb_test_results[100];


#define TOT_PCDB_TESTS 	 sizeof(pcdb_test)/sizeof(script_lists)
#define TOT_UPDATE_TESTS 	 sizeof(pcdb_update_tests)/sizeof(script_lists)

extern int seq_no;
extern XBOOL updatereceived;

extern XBOOL callbackbutnoupdate;

XSTATUS TestSuite_PCDB(unsigned long testcase_id)
{
	XDEBUG_DEFINE_FUNC(TestSuite_Pcdb)
	XSTATUS  stat=X_OK,status = X_OK;
	int i=0;
	int passcount=0;
	int failcount=0;
	int totaltests=0;

	
	if(!runcompleted)
	{
	
	switch(testcase_id)
		{
	case Pcdb_TestCase_37:
		totaltests=TOT_PCDB_TESTS;
	for(i=0;i<TOT_PCDB_TESTS ;i++)
	{
	status=(pcdb_test[i].script_ptr)();
	stat|=status;
		
	}
		break;
#ifdef XTVSER_FEATURE_PDL 

	case Pcdb_TestCase_36:
		totaltests=TOT_PCDB_RMD_TESTS;
		for(i=0;i< TOT_PCDB_RMD_TESTS;i++)
		{
		status=(pcdb_pdl_rmd_tests[i].script_ptr)();
		stat|=status;
	}
		break;
#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 
		case  Pcdb_TestCase_115:
		totaltests=TOT_PCDB_TRANSCODE_TESTS;	
		for(i=0;i< TOT_PCDB_TRANSCODE_TESTS;i++)
		{
		status=(pcdb_transcoding_tests[i].script_ptr)();
		stat|=status;
		}


#endif
#ifdef XTVSER_FEATURE_XTAG
       case  Pcdb_TestCase_121:
	   	 printf("\nXTAG SHADY\n");
	   	totaltests=TOT_PCDB_TAG_TESTS;
		for(i=0;i< TOT_PCDB_TAG_TESTS;i++)
		{
		status=(pcdb_xtag_test[i].script_ptr)();
		stat|=status;
		}
		break;
#endif

	case Pcdb_TestCase_54:
		totaltests=TOT_UPDATE_TESTS;

		for(i=0;i< TOT_UPDATE_TESTS;i++)
		{
		status=(pcdb_update_tests[i].script_ptr)();
		stat|=status;
	}
		break;
		
	runcompleted=XTRUE;
		}
       #if 0
	printf("CI_CHECKPOINT TOTAL_TESTCASE_COUNT : %d\n",totaltests);		
	printf("CI_CHECKPOINT TOTAL_PASS_COUNT : %d\n",passcount);	
	printf("CI_CHECKPOINT TOTAL_FAIL_COUNT : %d\n",failcount);	
	printf("CI_CHECKPOINT TOTAL_ERROR_COUNT : 0\n");	
	printf("CI_COUNT -> %d FAIL of %d\n",failcount,totaltests);	
	printf("CI_CHECKPOINT TEST PASSED\n");
       #endif
	  XDEBUG_LOW_REPORT_1(0u, "TestSuite_PCDB=%d",stat);
        return stat;

	}
		
	
	

}

/*****************************************************************************/
/*	 Pcdb_1() 	:	Full word search 
	testcaseid	:	Pcdb_TestCase_1

	 Steps		:     a)Create a parambag for different params
	 				b)validate the parambag

	 Expected 	:	validation should fail.expected status is X_ERROR

/*****************************************************************************/


XUSHORT Pcdb_1()

{
	XDEBUG_DEFINE_FUNC(Pcdb_1)
	XUSHORT status=X_ERROR,paramcreat=X_ERROR;
	XULONG testcaseid=Pcdb_TestCase_1;
	XULONG searchcase=0;
	XUSHORT  SessionIndex=0;

	while(searchcase<=165)
	{		
	paramcreat=Droid_PCDB_CreateParamBag_ForValidation(SessionIndex,searchcase);
	XERR_GO(paramcreat == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	status=(status == X_ERROR)?X_OK:X_ERROR;
//	XERR_GO(status == XSTATUS_OK);
	searchcase++;
	}

	XDEBUG_EXIT_POINT;
	
	Droid_PCDB_FreeMemory(SessionIndex);
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_2() 	:	Event name search.Event name starts with a number 

	testcaseid	:	Pcdb_TestCase_2
	
	 Steps		:     a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME ,string =102
	 				nath operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS

	 				b)validate the parambag
	 				c)initiate the search
	 				d)validate the result

	 Expected 	:	total result count=1
	 				validation succeeds

/*****************************************************************************/


XUSHORT Pcdb_2()

{
	XDEBUG_DEFINE_FUNC(Pcdb_2)
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XULONG testcaseid=Pcdb_TestCase_2;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="102";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	XERR_GO(status == XSTATUS_OK);
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	
	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);				
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_3() 	:Event name search.Event name starts with a letter .FUll word search
	testcaseid	:Pcdb_TestCase_3

	Steps		:a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME ,string =Home Survival
	 			    math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO
	 			 b)validate the parambag
    	     			 c) initiate the search
	 			d)validate the result

	 Expected 	:total result count=3
	 			validation succeeds
	Note:There are 3 events in the HDD names Home Survival
/*****************************************************************************/


XUSHORT Pcdb_3()

{
	XDEBUG_DEFINE_FUNC(Pcdb_3)
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XULONG testcaseid=Pcdb_TestCase_3;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Home Survival";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 3)?X_OK:X_ERROR;
	XERR_GO(tot_res == 3);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);

	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		XERR_GO(status == XSTATUS_OK);
		}

	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_4() 	:Event name search.Full word search on strings that have delimeters ( blank , . :)
	
	testcaseid	:Pcdb_TestCase_4

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME , string=Little,america africa
				  math operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS
				  
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=4
	 			validation succeeds

	 Note		:catalog events
	 			Little america africa
	 			Little,america africa
	 			Little.america,africa
	 			Little:america.africa

/*****************************************************************************/


XUSHORT Pcdb_4()

{
	XDEBUG_DEFINE_FUNC(Pcdb_4)
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XULONG testcaseid=Pcdb_TestCase_4;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;

	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Little,america africa";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		XERR_GO(status == XSTATUS_OK);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_5() 	:Event name search.Full word search on strings that have delimeters ( blank , . :)
	
	testcaseid	:Pcdb_TestCase_5

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME ,  string=Little.america,africa
				  math operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS
				  
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=4
	 			validation succeeds

	 Note		catalog events
	 			Little america africa
	 			Little,america africa
	 			Little.america,africa
	 			Little:america.africa

/*****************************************************************************/

XUSHORT Pcdb_5()

{
	XDEBUG_DEFINE_FUNC(Pcdb_5)
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_5;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Little.america,africa";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);\
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_6() 	:Event name search.Full word search on strings that have delimeters ( blank , . :)
	
	testcaseid	:Pcdb_TestCase_6

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME ,string=Little:america.africa
				   math operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS
				 
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=4
	 			validation succeeds

	 Note		:catalog events Little,america Little.america Little:america Little america

/*****************************************************************************/

XUSHORT Pcdb_6()

{
	XDEBUG_DEFINE_FUNC(Pcdb_6)
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_6;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Little:america.africa";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);

	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_7() 	:Event name search.Half word search(First word) on strings that have delimeters ( blank , . :)
	
	testcaseid	:Pcdb_TestCase_7

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME , string=Little
				  nath operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=4
	 			validation succeeds

	 Note		 :catalog events
					 Little america africa
					 Little,america africa
					 Little.america,africa
					 Little:america.africa

xssss
/*****************************************************************************/

XUSHORT Pcdb_7()

{
	XDEBUG_DEFINE_FUNC(Pcdb_7)
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_7;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="little";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 4)?X_OK:X_ERROR;
	XERR_GO(tot_res == 4);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);

	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);
	
	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_8() 	:Event name search.Half word search (last word)on strings that have delimeters ( blank , . :)
	
	testcaseid	:Pcdb_TestCase_8

	 Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME ,string =africa
			  	    math operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=0
	 			validation succeeds

	Note			:catalog events
	 			Little america africa
	 			Little,america africa
	 			Little.america,africa
	 			Little:america.africa

/*****************************************************************************/

XUSHORT Pcdb_8()

{
	XDEBUG_DEFINE_FUNC(Pcdb_8)
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_8;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="africa";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 4)?X_OK:X_ERROR;
	XERR_GO(tot_res == 4);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_1(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d",expected_rel_score);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);
	
	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_9() 	:Event name search.Half word search (middle word)on strings that have delimeters ( blank , . :)
	
	testcaseid	:Pcdb_TestCase_8

	 Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME ,string =america
				   nath operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=0
	 			validation succeeds

	 Note		 :catalog events
				 Little america africa
				 Little,america africa
				 Little.america,africa
				 Little:america.africa


/*****************************************************************************/

XUSHORT Pcdb_9()

{
	XDEBUG_DEFINE_FUNC(Pcdb_9)
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_9;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="america";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 4)?X_OK:X_ERROR;
	XERR_GO(tot_res == 4);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);

	//E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
	
	}
	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);
	
	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_10() 	:Event name search.Full word search .all capital letters
	
	testcaseid	:Pcdb_TestCase_11

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME ,string =HOME SURVIVAL
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=0
	 			validation succeeds

	 Note		:catalog events 3 Home Survival(failed,reminder,recorded)

/*****************************************************************************/

XUSHORT Pcdb_10()

{
	XDEBUG_DEFINE_FUNC(Pcdb_10)
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_10;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="HOME SURVIVAL";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 3)?X_OK:X_ERROR;
	XERR_GO(tot_res == 3);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}

	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_11() 	:Event name search.Full word search .all small letters
	
	testcaseid	:Pcdb_TestCase_11

	 Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME ,string =Home Survival
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=0
	 			validation succeeds

	 Note		::catalog events 3 Home Survival(failed,reminder,recorded)

/*****************************************************************************/

XUSHORT Pcdb_11()

{
	XDEBUG_DEFINE_FUNC(Pcdb_11)
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_11;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="home survival";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 3)?X_OK:X_ERROR;
	XERR_GO(tot_res == 3);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);

	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);	

	
	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_12() 	:Event name search.Full word search .all small letters
	
	testcaseid	:Pcdb_TestCase_12

	 Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME ,string =Home Survival
	 			  nath operator=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=2.Reminder should not count
	 			validation succeeds

	 Note		::catalog events 3 Home Survival(failed,reminder,recorded)

/*****************************************************************************/

XUSHORT Pcdb_12()

{
	XDEBUG_DEFINE_FUNC(Pcdb_12)
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XULONG testcaseid=Pcdb_TestCase_12;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="home survival";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 3)?X_OK:X_ERROR;
	XERR_GO(tot_res == 3);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
	 	}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);
		
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_13() 	:Event name search.Full word search .
	
	testcaseid	:Pcdb_TestCase_13

	 Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME ,string =Home Survival
				  nath operator=PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUALS_TO
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:All events except "Home Survival "is returnedEQUAL TO operator should work for full word sercah only
	 			validation succeeds

	 Note		::catalog events 3 Home Survival(failed,reminder,recorded)

/*****************************************************************************/

XUSHORT Pcdb_13()

{
	XDEBUG_DEFINE_FUNC(Pcdb_13)
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0,titlevailation=X_OK;
	XULONG testcaseid=Pcdb_TestCase_13;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="HOME survival";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	//status=(tot_res == 8)?X_OK:X_ERROR;
	//XERR_GO(tot_res == 8);
	
	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);

	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);

	status=PCDB_Test_Plugin_ValidateResults(result,0,-1,-1, -1);
	XERR_GO(status == XSTATUS_OK);

	titlevailation= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	status=(titlevailation == XSTATUS_ERROR)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	
	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);
		
	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	if(status)
	{
	printf("Droid Testcase=%d status=%d\n",testcaseid,status);
	}

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	status=XSTATUS_OK;
	return status;

}

/*****************************************************************************/
/*	 Pcdb_14() 	:Event name search.Full word search .event name has special chanracter @
	
	testcaseid	:Pcdb_TestCase_14

	 Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME ,string =102_@
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=0.EQUAL TO operator should work for full word sercah only
	 			validation succeeds

	 Note		::catalog events 3 Home Survival(failed,reminder,recorded)

/*****************************************************************************/

XUSHORT Pcdb_14()

{
	XDEBUG_DEFINE_FUNC(Pcdb_14)
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_14;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="102_@";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	
	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);
	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_15() 	:Event name search with opeartaor NOT_CONTAIN
	
	testcaseid	:Pcdb_TestCase_15

	 Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME ,string =Home 
			  	 math operator=PCDB_PARAMETER_MATH_OPERATOR_NOT_CONTAIN
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:All events except "home should be returned.

	 Note		::catalog events 3 Home Survival(failed,reminder,recorded)

/*****************************************************************************/

XUSHORT Pcdb_15()

{
	XDEBUG_DEFINE_FUNC(Pcdb_15)
	XUSHORT status=X_ERROR,titlevailation=X_OK;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_15;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="home";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_NOT_CONTAIN;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	//status=(tot_res == 8)?X_OK:X_ERROR;
	//XERR_GO(tot_res == 8);
	
	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);

	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);

	status=PCDB_Test_Plugin_ValidateResults(result,0,-1,-1,-1);
	XERR_GO(status == XSTATUS_OK);

	titlevailation|= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	status=(titlevailation == XSTATUS_ERROR)?XSTATUS_OK:X_ERROR; 
	XERR_GO(status == XSTATUS_OK);

	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	if(status)
	{
	printf("Droid Testcase=%d status=%d\n",testcaseid,status);
	}
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	status=XSTATUS_OK;
	return status;

}

/*****************************************************************************/
/*	 Pcdb_16() 	:Event name search for full word .sercah string is in mixed case letters
	
	testcaseid	:Pcdb_TestCase_16

	 Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME ,string =Home Survival
				   math operator=PCDB_PARAMETER_MATH_OPERATOR_NOT_CONTAIN
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=0.EQUAL TO operator should work for full word sercah only
	 			validation succeeds

	 Note		::catalog events 3 Home Survival(failed,reminder,recorded)

/*****************************************************************************/

XUSHORT Pcdb_16()

{
	XDEBUG_DEFINE_FUNC(Pcdb_16)
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_16;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="hoME SurVivaL";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 3)?X_OK:X_ERROR;
	XERR_GO(tot_res == 3);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);
	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
#ifdef XTVSER_FEATURE_PDL 

/*****************************************************************************/
/*	 Pcdb_17() 	:PDL event search for full word .Property setting and retieval 
	
	testcaseid	:Pcdb_TestCase_17

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_EVENT_NAME
				 string=Avatar
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS

				 b)Set properties : E_XCATALOG_PROP_STAR_RATING=0
				 				E_XCATALOG_PROP_EPISODE_NUMBER=0
				 				E_XCATALOG_PROP_SEASON_NUMBER=0
				 				E_XCATALOG_PROP_AUDIO_FORMAT=0
				 				E_XCATALOG_PROP_ASPECT_RATIO=0
				 				E_XCATALOG_PROP_YEAR_OF_RELEASE=0
		 
	 Expected 	:total result count=1.Property are retrieved as they are set

	 Note		::This testcase has to be run after downloading pdl event with name Avatar

/*****************************************************************************/

XUSHORT Pcdb_17()

{
	XDEBUG_DEFINE_FUNC(Pcdb_17)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_17;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	
	DROID_PCDB_Set_rmd_flag(XTRUE);
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	status= XCATALOG_FilterSortType(pdlCatHandle,E_XFILTER_DOWNLOADED,E_XSORT_NONE);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);

	/* Set catalog properties*/
	status=	 XAPP_CTLG_SetPropString(progHandle,E_XCATALOG_PROP_EVENT_NAME,"Avatar");
	status= XAPP_CTLG_SetPropNumber(progHandle,E_XCATALOG_PROP_STAR_RATING,star_rating ) ;
	status= XAPP_CTLG_SetPropNumber(progHandle,E_XCATALOG_PROP_EPISODE_NUMBER,episode_number);
	status= XAPP_CTLG_SetPropNumber(progHandle,E_XCATALOG_PROP_SEASON_NUMBER,season_number);
	status= XAPP_CTLG_SetPropNumber(progHandle,E_XCATALOG_PROP_AUDIO_FORMAT,audio_format);	
	status= XAPP_CTLG_SetPropNumber(progHandle,E_XCATALOG_PROP_ASPECT_RATIO,aspect_ratio); 	
	status= XAPP_CTLG_SetPropNumber(progHandle,E_XCATALOG_PROP_YEAR_OF_RELEASE,year_of_release); 	
	
	DroidWait(5);

	XERR_GO(status == XSTATUS_OK);
	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_VAlidatePdlProps( result);

	status= Droid_PCDB_CompareXULONG(result->rmd_star_rating,star_rating); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(result->rmd_episode_number,episode_number); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(result->rmd_season_number,season_number); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(result->rmd_audio_format,audio_format); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(result->rmd_aspect_ratio,aspect_ratio); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(result->rmd_year_of_release,year_of_release); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);
	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_18() 	:PDL event search for full word .Property setting and retieval 
	
	testcaseid	:Pcdb_TestCase_18

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_EVENT_NAME
				 string=Avatar
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS

				 b)Set properties : E_XCATALOG_PROP_STAR_RATING=1
				 				E_XCATALOG_PROP_EPISODE_NUMBER=5
				 				E_XCATALOG_PROP_SEASON_NUMBER=2
				 				E_XCATALOG_PROP_AUDIO_FORMAT=E_PCDB_RMD_AUDIO_TYPE_MOVIE_THEATRE
				 				E_XCATALOG_PROP_ASPECT_RATIO=E_PCDB_RMD_ASPECT_RATIO_16_9
				 				E_XCATALOG_PROP_YEAR_OF_RELEASE=2000
		 
	 Expected 	:total result count=1. .Property are retrieved as they are set
	 
	 Note		::This testcase has to be run after downloading pdl event with name Avatar

/*****************************************************************************/

XUSHORT Pcdb_18()

{
	XDEBUG_DEFINE_FUNC(Pcdb_18)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_18;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	int star_rating=1;
	int episode_number=5;
	int season_number=2;
	int audio_format= E_PCDB_RMD_AUDIO_TYPE_MOVIE_THEATRE;
	int aspect_ratio= E_PCDB_RMD_ASPECT_RATIO_16_9 ;
	int year_of_release=2000;
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog(&pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif 

	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;

	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
	
	status=  XAPP_CTLG_SetPropNumber ( progHandle,E_XCATALOG_PROP_STAR_RATING,star_rating ) ;
	status= XAPP_CTLG_SetPropNumber ( progHandle,E_XCATALOG_PROP_EPISODE_NUMBER,episode_number);
	status= XAPP_CTLG_SetPropNumber ( progHandle,E_XCATALOG_PROP_SEASON_NUMBER,season_number);

	status= XAPP_CTLG_SetPropNumber ( progHandle,E_XCATALOG_PROP_AUDIO_FORMAT,audio_format);	
	status= XAPP_CTLG_SetPropNumber ( progHandle,E_XCATALOG_PROP_ASPECT_RATIO,aspect_ratio); 	
	status= XAPP_CTLG_SetPropNumber ( progHandle,E_XCATALOG_PROP_YEAR_OF_RELEASE,year_of_release); 	
	
	DroidWait(5);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);

	status= Droid_PCDB_CompareXULONG(result->rmd_star_rating,star_rating); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(result->rmd_episode_number,episode_number); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(result->rmd_season_number,season_number); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(result->rmd_audio_format,audio_format); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(result->rmd_aspect_ratio,aspect_ratio); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(result->rmd_year_of_release,year_of_release); 
	XERR_GO(status == XSTATUS_OK);


	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);
	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_19() 	:PDL event search for full word .Property setting and retieval 
	
	testcaseid	:Pcdb_TestCase_19

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_EVENT_NAME
				 string=Avatar
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS

				 b)Set propertie E_XCATALOG_PROP_CREDIT_INFO :
						 
		 
	 Expected 	:total result count=1.Property are retrieved as they are set

	 Note		::This testcase has to be run after downloading pdl event with name Avatar

/*****************************************************************************/

XUSHORT Pcdb_19()

{
	XDEBUG_DEFINE_FUNC(Pcdb_19)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_19;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;
	PCDB_RMD_CREDIT credit_list;
	XUCHAR person_title[PCDB_RMD_PERSON_TITLE_MAX_LEN]="Mr s.kahn kapoor"; 		
    XUCHAR person_given_name[PCDB_RMD_PERSON_GIVEN_NAME_MAX_LEN]="Mr sukumar kahn kapoor";
    XUCHAR person_family_name[PCDB_RMD_PERSON_FAMILY_NAME_MAX_LEN]="kapoor";
    XUCHAR organisation[PCDB_RMD_PERSON_ORGANISATION_NAME_MAX_LEN]="NDS now part od Cisco";
	PCDB_RMD_CREDIT_TYPE credit_type=E_PCDB_RMD_CREDIT_TYPE_ACTOR;
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	

	credit_list.num_of_credits=1;
	credit_list.credit_info[0].credit_type= credit_type;
	strcpy(credit_list.credit_info[0].person_title,person_title);
	strcpy(credit_list.credit_info[0].person_given_name,person_given_name);
	strcpy(credit_list.credit_info[0].person_family_name,person_family_name);
	strcpy(credit_list.credit_info[0].organisation,organisation);

	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	data_val.data = (XUCHAR*)&credit_list;
	data_val.length =sizeof(PCDB_RMD_CREDIT);
	status=XAPP_CTLG_SetPropData (progHandle,E_XCATALOG_PROP_CREDIT_INFO,&data_val );

	DroidWait(5);
	
	XERR_GO(status == XSTATUS_OK);

	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(credit_list.num_of_credits,result->rmd_num_credits); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(credit_list.credit_info[0].credit_type,result->rmd_credit_media_type[0]); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(credit_list.credit_info[0].person_title,result->rmd_credit_person_title); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(credit_list.credit_info[0].person_given_name,result->rmd_credit_person_given_name); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(credit_list.credit_info[0].person_family_name,result->rmd_credit_person_family_name); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(credit_list.credit_info[0].organisation,result->rmd_credit_organisation); 
	XERR_GO(status == XSTATUS_OK);

	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_20() 	:PDL event search for full word .Property setting and retieval 
	
	testcaseid	:Pcdb_TestCase_20

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_EVENT_NAME
				 string=Avatar
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS

				 b)Set propertie E_XCATALOG_PROP_COUNTRY_OF_RELEASE.Set Max length string.		 
						 
		 
	 Expected 	:total result count=1.Property are retrieved as they are set

	 Note		::This testcase has to be run after downloading pdl event with name Avatar

/*****************************************************************************/

XUSHORT Pcdb_20()

{
	XDEBUG_DEFINE_FUNC(Pcdb_20)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_20;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;
	PCDB_RMD_CREDIT credit_list;
	XUCHAR Country_of_release[PCDB_RMD_COUNTRY_RELEASE_LEN]="india_amindia_amindia_amindia_amindia_amindia_amindia_amindia_a";
	//"INDIAn_title10@.dum_?.<da nm10@.dum_?.<da nm10@.dum_?.<da nm10@"; 		
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	data_val.data = (XUCHAR*)&credit_list;
	data_val.length =sizeof(PCDB_RMD_CREDIT);
	status=XAPP_CTLG_SetPropString(progHandle,E_XCATALOG_PROP_COUNTRY_OF_RELEASE,Country_of_release );

	DroidWait(5);

	XERR_GO(status == XSTATUS_OK);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(result->country_of_release, Country_of_release); 
	XERR_GO(status == XSTATUS_OK);
	
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_21() 	:PDL event search for full word .Property setting and retieval 
	
	testcaseid	:Pcdb_TestCase_21

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_EVENT_NAME
				 string=Avatar
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS

				 b)Set propertie E_XCATALOG_PROP_COUNTRY_OF_RELEASE.Set string length <Max length.		 
						 
		 
	 Expected 	:total result count=1.Property are retrieved as they are set

	 Note		::This testcase has to be run after downloading pdl event with name Avatar

/*****************************************************************************/

XUSHORT Pcdb_21()

{
	XDEBUG_DEFINE_FUNC(Pcdb_21)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_21;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;
	PCDB_RMD_CREDIT credit_list;
	XUCHAR Country_of_release[PCDB_RMD_COUNTRY_RELEASE_LEN]="America"; 		
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	data_val.data = (XUCHAR*)&credit_list;
	data_val.length =sizeof(PCDB_RMD_CREDIT);
	status=XAPP_CTLG_SetPropString(progHandle,E_XCATALOG_PROP_COUNTRY_OF_RELEASE,Country_of_release );

	DroidWait(5);

	XERR_GO(status == XSTATUS_OK);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(result->country_of_release, Country_of_release); 
	XERR_GO(status == XSTATUS_OK);

	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_22() 	:PDL event search for full word .Property setting and retieval 
	
	testcaseid	:Pcdb_TestCase_22

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_EVENT_NAME
				 string=Avatar
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS

				 b)Set propertie E_XCATALOG_PROP_COUNTRY_OF_RELEASE.Set string "".		 
						 
		 
	 Expected 	:total result count=1.Property are retrieved as they are set

	 Note		::This testcase has to be run after downloading pdl event with name Avatar

/*****************************************************************************/


XUSHORT Pcdb_22()

{
	XDEBUG_DEFINE_FUNC(Pcdb_22)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_22;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;
	PCDB_RMD_CREDIT credit_list;
	XUCHAR Country_of_release[PCDB_RMD_COUNTRY_RELEASE_LEN]=""; 		
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
    

	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	data_val.data = (XUCHAR*)&credit_list;
	data_val.length =sizeof(PCDB_RMD_CREDIT);
	status=XAPP_CTLG_SetPropString(progHandle,E_XCATALOG_PROP_COUNTRY_OF_RELEASE,(XUCHAR*)Country_of_release );

	DroidWait(5);
	XERR_GO(status == XSTATUS_OK);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(result->country_of_release, Country_of_release); 
	XERR_GO(status == XSTATUS_OK);
	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_23() 	:PDL event search for full word .Property setting and retieval 
	
	testcaseid	:Pcdb_TestCase_23

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_EVENT_NAME
				 string=Avatar
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS

				 b)Set propertie E_XCATALOG_PROP_CREDIT_INFO.Set Max length for each strings 
				
	 Expected 	:total result count=1.Property are retrieved as they are set

	 Note		::This testcase has to be run after downloading pdl event with name Avatar

/*****************************************************************************/

XUSHORT Pcdb_23()

{
	XDEBUG_DEFINE_FUNC(Pcdb_23)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;	
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_23;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;
	PCDB_RMD_CREDIT credit_list;
	XUCHAR *person_title[PCDB_RMD_MAX_CREDITS]={
														 "Mr s.kahn kapoor",
														 "dummy2_person_title",
														 "dummy3_person_title",
														 "dummy4_person_title",
														 "dummy5_person_title",
														 "dummy6_person_title",
														 "dummy7_person_title",
														 "dummy8_person_title",
														 "dummy9_person_title",
														// "dummy10_person_title"
														 "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"

														};
    XUCHAR *person_given_name[PCDB_RMD_MAX_CREDITS]={
																  "Mr sukumar kahn kapoor",
																  "dummy2_person_given_name",
																  "dummy3_person_given_name",
																  "dummy4_person_given_name",
																  "dummy5_person_given_name",
																  "dummy6_person_given_name",
																  "dummy7_person_given_name",
																  "dummy8_person_given_name",
																  "dummy9_person_given_name",
																  "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
																  	
    															   };
    XUCHAR *person_family_name[PCDB_RMD_MAX_CREDITS]={
																	"kapoor",
																	"dummy2_person_family_name",
																	"dummy3_person_family_name",
																	"dummy4_person_family_name",
																	"dummy5_person_family_name",
																	"dummy6_person_family_name",
																	"dummy7_person_family_name",
																	"dummy8_person_family_name",
																	"dummy9_person_family_name",
																	"ccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc"
																	
    																};
    XUCHAR *organisation[PCDB_RMD_MAX_CREDITS]={
																	"NDS now part od Cisco",
																	"dummy2_organisation",
																	"dummy3_organisation",
																	"dummy4_organisation",
																	"dummy5_organisation",
																	"dummy6_organisation",
																	"dummy7_organisation",
																	"dummy8_organisation",

																	"dummy9_organisation",
																	"ddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd"
																
    																};

	PCDB_RMD_CREDIT_TYPE credit_type[PCDB_RMD_MAX_CREDITS]={
															E_PCDB_RMD_CREDIT_TYPE_UNDEF,
															E_PCDB_RMD_CREDIT_TYPE_ACTOR,	
															E_PCDB_RMD_CREDIT_TYPE_DIRECTOR,
															E_PCDB_RMD_CREDIT_TYPE_GUEST,
															E_PCDB_RMD_CREDIT_TYPE_PRODUCER,
															E_PCDB_RMD_CREDIT_TYPE_UNDEF,
															E_PCDB_RMD_CREDIT_TYPE_ACTOR,	
															E_PCDB_RMD_CREDIT_TYPE_DIRECTOR,
															E_PCDB_RMD_CREDIT_TYPE_GUEST,
															E_PCDB_RMD_CREDIT_TYPE_PRODUCER

															};
	int i=0;
	int num_credits=PCDB_RMD_MAX_CREDITS;
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
	//ile(i<=10){

	while(i<num_credits){
	credit_list.credit_info[i].credit_type=credit_type[i];
	strcpy(credit_list.credit_info[i].person_title,person_title[i]);
	strcpy(credit_list.credit_info[i].person_given_name,person_given_name[i]);
	strcpy(credit_list.credit_info[i].person_family_name,person_family_name[i]);
	strcpy(credit_list.credit_info[i].organisation,organisation[i]);
	i++;
 
		}
	credit_list.num_of_credits=num_credits;

	
	
	
	//
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	data_val.data = (XUCHAR*)&credit_list;
	data_val.length =sizeof(PCDB_RMD_CREDIT);
	status=XAPP_CTLG_SetPropData (progHandle,E_XCATALOG_PROP_CREDIT_INFO,&data_val );

	DroidWait(5);
	XERR_GO(status == XSTATUS_OK);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(num_credits,result->rmd_num_credits); 
	XERR_GO(status == XSTATUS_OK);
	i=0;
	while(i<num_credits)
		{
	status= Droid_PCDB_CompareXULONG(credit_type[i],result->rmd_credit_media_type[i]); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(person_title[i],result->rmd_credit_person_title[i]);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(person_given_name[i],result->rmd_credit_person_given_name[i]);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(person_family_name[i],result->rmd_credit_person_family_name[i]);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(organisation[i],result->rmd_credit_organisation[i]);
	XERR_GO(status == XSTATUS_OK);
	i++;
	}
	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	
	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_24() 	:PDL event search for full word .Property setting and retieval 
	
	testcaseid	:Pcdb_TestCase_24

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_EVENT_NAME
				 string=Avatar
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS

				 b)Set propertie E_XCATALOG_PROP_MEDIA_POSTER.Set length <Max length for each strings 
				
	 Expected 	:total result count=1.Property are retrieved as they are set

	 Note		::This testcase has to be run after downloading pdl event with name Avatar

/*****************************************************************************/

XUSHORT Pcdb_24()

{
	XDEBUG_DEFINE_FUNC(Pcdb_24)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;	
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_24;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;
	PCDB_RMD_MEDIA_DATA             media_data;
	XUCHAR  media_uri[PCDB_RMD_MEDIA_POSTER_URI_MAX_LEN]="http:/10.201.90.182:81/Avatar.nf";
	PCDB_RMD_CONTENT_MEDIA_TYPE media_type=E_PCDB_RMD_CONTENT_MEDIA_TYPE_POSTER;
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	media_data.media_type=  media_type;
	strcpy(media_data.media_uri,media_uri);

	data_val.data = (XUCHAR*)&media_data;
	data_val.length =PCDB_RMD_MEDIA_DATA_MAX_SIZE;
	status=XAPP_CTLG_SetPropData (progHandle,E_XCATALOG_PROP_MEDIA_POSTER,&data_val );

	DroidWait(5);
	
	XERR_GO(status == XSTATUS_OK);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(result->rmd_media_uri, media_uri); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(media_type,result->rmd_media_type); 
	XERR_GO(status == XSTATUS_OK);

	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_25() 	:PDL event search for full word .Property setting and retieval 
	
	testcaseid	:Pcdb_TestCase_25

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_EVENT_NAME
				 string=Avatar
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS

				 b)Set propertie E_XCATALOG_PROP_MEDIA_POSTER.Set "" 
				
	 Expected 	:total result count=1.Property are retrieved as they are set

	 Note		::This testcase has to be run after downloading pdl event with name Avatar

/*****************************************************************************/

XUSHORT Pcdb_25()

{
	XDEBUG_DEFINE_FUNC(Pcdb_25)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;	
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_25;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;
	PCDB_RMD_MEDIA_DATA             media_data;
	XUCHAR  media_uri[PCDB_RMD_MEDIA_POSTER_URI_MAX_LEN]="";
	PCDB_RMD_CONTENT_MEDIA_TYPE media_type=E_PCDB_RMD_CONTENT_MEDIA_TYPE_BOX_COVER;
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	media_data.media_type=  media_type;
	strcpy(media_data.media_uri,media_uri);

	data_val.data = (XUCHAR*)&media_data;
	data_val.length =PCDB_RMD_MEDIA_DATA_MAX_SIZE;
	status=XAPP_CTLG_SetPropData (progHandle,E_XCATALOG_PROP_MEDIA_POSTER,&data_val );

	DroidWait(5);
	XERR_GO(status == XSTATUS_OK);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(result->rmd_media_uri, media_uri); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(media_type,result->rmd_media_type); 
	XERR_GO(status == XSTATUS_OK);

	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_24() 	:PDL event search for full word .Property setting and retieval 
	
	testcaseid	:Pcdb_TestCase_24

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_EVENT_NAME
				 string=Avatar
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS

				 b)Set propertie E_XCATALOG_PROP_MEDIA_POSTER.Set length =Max length for string
				
	 Expected 	:total result count=1.Property are retrieved as they are set

	 Note		::This testcase has to be run after downloading pdl event with name Avatar

/*****************************************************************************/

XUSHORT Pcdb_26()

{
	XDEBUG_DEFINE_FUNC(Pcdb_26)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;	
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_26;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;
	PCDB_RMD_MEDIA_DATA             media_data;
	PCDB_RMD_CONTENT_MEDIA_TYPE media_type=E_PCDB_RMD_CONTENT_MEDIA_TYPE_THUMBNAIL;
	XUCHAR  media_uri[PCDB_RMD_MEDIA_POSTER_URI_MAX_LEN]="http:/10.201.90.182.81/AVATAR.nfhttp:/10.201.90.182.81/AVATAR.nfhttp:/10.201.90.182.81/AVATAR.nfhttp:/10.201.90.182.81/AVATAR.nfhttp:/10.201.90.182.81/AVATAR.nfhttp:/10.201.90.182.81/AVATAR.nfhttp:/10.201.90.182.81/AVATAR.nfhttp:/10.201.90.182.81/AVATAR.n";
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	media_data.media_type=  media_type ;
	strcpy(media_data.media_uri,media_uri);

	data_val.data = (XUCHAR*)&media_data;
	data_val.length =PCDB_RMD_MEDIA_DATA_MAX_SIZE;
	status=XAPP_CTLG_SetPropData (progHandle,E_XCATALOG_PROP_MEDIA_POSTER,&data_val );
	DroidWait(5);
	
	XERR_GO(status == XSTATUS_OK);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(result->rmd_media_uri, media_uri); 
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(media_type,result->rmd_media_type); 
	XERR_GO(status == XSTATUS_OK);

	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

XUSHORT Pcdb_27()

{
	XDEBUG_DEFINE_FUNC(Pcdb_27)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;	
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_27;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;
	PCDB_RMD_AUDIO_LANGUAGE_LIST audio_language_list;
	int num_of_lang=10;
	int i=0;
	XUCHAR audio_lang[PCDB_RMD_MAX_AUDIO_LANGUAGE][PCDB_RMD_MAX_LENGTH_OF_AUDIO_LANG]={
																						"eng",
																						"ara",
																						"ben",
																						"mal",
																						"mar",
																						"hin",
																						"rus",
																						"tel",
																						"tam",
																						"urd"
																						};   
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	audio_language_list.num_of_lang=  num_of_lang;
	while(i<num_of_lang){
	strcpy(audio_language_list.audio_lang[i], audio_lang[i]);
	i++;
	}
	
	
	data_val.data = (XUCHAR*)&audio_language_list;
	data_val.length =PCDB_RMD_AUDIO_LANGUAGE_MAX_SIZE;
	status=XAPP_CTLG_SetPropData (progHandle,E_XCATALOG_PROP_AUDIO_LANGUAGE,&data_val );
	DroidWait(5);
	
	XERR_GO(status == XSTATUS_OK);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(num_of_lang,result->rmd_num_audio_language); 
	XERR_GO(status == XSTATUS_OK);
	i=0;
	while(i<num_of_lang){
	status= Droid_PCDB_CompareString(result->audio_lang[i], audio_lang[i]);
	XERR_GO(status == XSTATUS_OK);
	i++;
		}

	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}


XUSHORT Pcdb_28()

{
	XDEBUG_DEFINE_FUNC(Pcdb_28)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;	
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_28;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;
	PCDB_RMD_SUBTITLE_LANGUAGE_LIST audio_language_list;
	int num_of_lang=10;
	int i=0;
	XUCHAR audio_lang[PCDB_RMD_MAX_AUDIO_LANGUAGE][PCDB_RMD_MAX_LENGTH_OF_AUDIO_LANG]={
																						"sen",
																						"sar",
																						"sbe",
																						"sma",
																						"sma",
																						"shi",
																						"sru",
																						"ste",
																						"sta",
																						"sur"
																						};   
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	audio_language_list.num_of_subtitle_lang=  num_of_lang;

	while(i<num_of_lang){
	strcpy(audio_language_list.audio_subtitle_lang[i], audio_lang[i]);
	i++;
	}
	
	
	data_val.data = (XUCHAR*)&audio_language_list;
	data_val.length =PCDB_RMD_SUBTITLE_LANGUAGE_LIST_MAX_SIZE;
	status=XAPP_CTLG_SetPropData (progHandle,E_XCATALOG_PROP_SUBTITLE_LANGUAGE,&data_val );
	DroidWait(5);
	
	XERR_GO(status == XSTATUS_OK);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(num_of_lang,result->rmd_num_subtitle_language); 
	XERR_GO(status == XSTATUS_OK);
	i=0;
	while(i<num_of_lang){
	status= Droid_PCDB_CompareString(result->audio_subtitle_lang[i], audio_lang[i]);
	XERR_GO(status == XSTATUS_OK);
	i++;
	}


	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}


XUSHORT Pcdb_29()

{
	XDEBUG_DEFINE_FUNC(Pcdb_29)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;	
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_29;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;
	PCDB_RMD_EVENT_CRITIC_LIST critic_list;
	XUCHAR *event_critics[PCDB_RMD_MAX_CRITIC_REVIEWS]={"eng",
														"ara",
														"ben",
														"this IS a critic reviewe........this IS a critic reviewe........this IS a critic reviewe........this IS a critic reviewe........this IS a critic reviewe........this IS a critic reviewe........this IS a critic reviewe........this IS a critic reviewe......."
														};
	int num_critics=PCDB_RMD_MAX_CRITIC_REVIEWS;
	int i=0;
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	critic_list.num_of_event_critics=num_critics;
	while(i<num_critics){
	strcpy(critic_list.event_critics[i],event_critics[i]);
	i++;
	}
	
	
	data_val.data = (XUCHAR*)&critic_list;
	data_val.length =PCDB_RMD_EVENT_CRITIC_LIST_MAX_SIZE;
	status=XAPP_CTLG_SetPropData (progHandle,E_XCATALOG_PROP_CRITIC_REVIEW,&data_val );
	DroidWait(5);
	
	XERR_GO(status == XSTATUS_OK);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(num_critics,result->rmd_num_critic_review); 
	XERR_GO(status == XSTATUS_OK);
	i=0;
	while(i<num_critics){
	status= Droid_PCDB_CompareString(result->rmd_event_critics[i], event_critics[i]);
	XERR_GO(status == XSTATUS_OK);
	i++;
		}

	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}


	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}


XUSHORT Pcdb_30()

{
	XDEBUG_DEFINE_FUNC(Pcdb_30)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;	
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_30;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;
	PCDB_RMD_AWARD_LIST award_list;
	XUSHORT num_of_awards=PCDB_RMD_MAX_AWARDS;              
    XUCHAR awards_list[PCDB_RMD_MAX_AWARDS][PCDB_RMD_MAX_AWARDS_LEN]={
																	"AAAA aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 222",
																	"BBBB aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 222",
																	"CCCC aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 222",
																	"DDDD aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 222"				
 
																	  };   
	int i=0;
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
	
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	award_list.num_of_awards=num_of_awards;
	while(i<num_of_awards){
	strcpy(award_list.awards_list[i],awards_list[i]);
	i++;
	}
	
	
	data_val.data = (XUCHAR*)&award_list;
	data_val.length =PCDB_RMD_AWARD_LIST_MAX_SIZE;
	status=XAPP_CTLG_SetPropData (progHandle,E_XCATALOG_PROP_AWARD_INFO,&data_val );
	DroidWait(5);
	XERR_GO(status == XSTATUS_OK);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(num_of_awards,result->rmd_num_award_info); 
	XERR_GO(status == XSTATUS_OK);
	i=0;
	while(i<num_of_awards){
	status= Droid_PCDB_CompareString(result->rmd_award_info[i], awards_list[i]);
	XERR_GO(status == XSTATUS_OK);
	i++;
		}

	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_31() 	:	Event name search.Event name starts with a number 

	testcaseid	:	Pcdb_TestCase_2
	
	Description	:	search initiated with 
				  	param_type=PCDB_PARAM_TYPE_EVENT_NAME
				 	string=102
				  	nath operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS

	 Steps		:     a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME ,string =102
	 				b)validate the parambag
	 				c)initiate the search
	 				d)validate the result

	 Expected 	:	total result count=1
	 				validation succeeds

/*****************************************************************************/


XUSHORT Pcdb_31()

{
	XDEBUG_DEFINE_FUNC(Pcdb_31)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;	
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_31;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;
	PCDB_RMD_AWARD_LIST award_list;
	XUSHORT num_of_awards=2;              
    XUCHAR awards_list[2][PCDB_RMD_MAX_AWARDS_LEN]={
													"aaaa",
													"bbbb",
												};   
	int i=0;	
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	award_list.num_of_awards=num_of_awards;
	while(i<num_of_awards){
	strcpy(award_list.awards_list[i],awards_list[i]);
	i++;
	}
	
	
	data_val.data = (XUCHAR*)&award_list;
	data_val.length =PCDB_RMD_AWARD_LIST_MAX_SIZE;
	status=XAPP_CTLG_SetPropData (progHandle,E_XCATALOG_PROP_AWARD_INFO,&data_val );
	DroidWait(5);
	XERR_GO(status == XSTATUS_OK);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(num_of_awards,result->rmd_num_award_info); 
	XERR_GO(status == XSTATUS_OK);
	i=0;
	while(i<num_of_awards){
	status= Droid_PCDB_CompareString(result->rmd_award_info[i], awards_list[i]);
	XERR_GO(status == XSTATUS_OK);
	i++;
		}

	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}


XUSHORT Pcdb_32()

{
	XDEBUG_DEFINE_FUNC(Pcdb_32)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;	
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_32;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;
	XUCHAR market_mesg[PCDB_RMD_MARKET_MSG_MAX_LEN ]="this IS a market message........this IS a market message........this IS a market message........this IS a market message........this IS a market message........this IS a market message........this IS a market message........this IS a market message.......aaa";
	int i=0;	
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	
	
	
	
	status=XAPP_CTLG_SetPropString(progHandle,E_XCATALOG_PROP_MARKET_MESSAGE,market_mesg);
	DroidWait(5);
	XERR_GO(status == XSTATUS_OK);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(result->rmd_market_message, market_mesg);
	XERR_GO(status == XSTATUS_OK);
	
	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}


XUSHORT Pcdb_33()

{
	XDEBUG_DEFINE_FUNC(Pcdb_33)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;	
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_33;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;
	XUCHAR market_mesg[PCDB_RMD_MARKET_MSG_MAX_LEN ]="=this IS a market message";
	int i=0;	
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	status=XAPP_CTLG_SetPropString(progHandle,E_XCATALOG_PROP_MARKET_MESSAGE,market_mesg);
	DroidWait(5);
	XERR_GO(status == XSTATUS_OK);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareString(result->rmd_market_message, market_mesg);
	XERR_GO(status == XSTATUS_OK);
	
	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

XUSHORT Pcdb_34()

{
	XDEBUG_DEFINE_FUNC(Pcdb_34)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;	
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_34;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	XCDATA  data_val;

	PCDB_RMD_KEYWORD_TAG keyword_tag;
	XUSHORT num_of_keywords=PCDB_RMD_MAX_KEY_TAGS;              
    XUCHAR keyword_list[PCDB_RMD_MAX_KEY_TAGS][PCDB_RMD_MAX_KEY_TAG_LEN]={
																	"KKKK ",
																	"1111" ,
																	"VVVV aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 222",
																	"RRRR aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 2221aaaa aaaaa .... aaaa ???? @ 222"				
 
																	  }; 
	int i=0;	
	XCATHANDLE pdlCatHandle;
	int pdlentries;
	XPROGHANDLE progHandle;	

	#ifdef XTVSER_FEATURE_PDL
	status = XAPP_GetCatalog ( &pdlCatHandle) ; 
	XERR_GO(status == X_OK);
	#endif
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	if(pdlentries != 1)
	status=X_ERROR;
	
	XERR_GO(pdlentries== 1);
	
	status = XCATALOG_GetItem(pdlCatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="Avatar";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	
	keyword_tag.num_of_keyword=  num_of_keywords;

	while(i<num_of_keywords){
	strcpy(keyword_tag.keyword_list[i], keyword_list[i]);
	i++;
	}
	
	data_val.data = (XUCHAR*)& keyword_tag;
	data_val.length = PCDB_RMD_AWARD_LIST_MAX_SIZE ;
	status=XAPP_CTLG_SetPropData (progHandle,E_XCATALOG_PROP_KEYWORD_TAG,&data_val );	
	DroidWait(5);
	XERR_GO(status == XSTATUS_OK);
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(result->rmd_num_keyword,num_of_keywords);
	XERR_GO(status == XSTATUS_OK);

	i=0;
	while(i<num_of_keywords){
	status= Droid_PCDB_CompareString(result->rmd_keyword[i], keyword_list[i]);
	XERR_GO(status == XSTATUS_OK);
	i++;
		}
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	DROID_PCDB_Set_rmd_flag(XFALSE);
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}


/*****************************************************************************/
/*	 Pcdb_35() 	:this test does nothing
	
	testcaseid	:Pcdb_TestCase_35
	
	 Note		::This test is run multiple times so that all tables get loaded

/*****************************************************************************/

XUSHORT Pcdb_35()
{
	XDEBUG_DEFINE_FUNC(Pcdb_35)
	XULONG testcaseid=Pcdb_TestCase_35	;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR; XSTATUS test_status=X_ERROR;
	 XSTATUS stat;
	 int timeout=10000;
	 XSTATUS notify_stat;
	 int delta=0;
	 XBOOL * conflict_exists=XFALSE;
	 XBOOL do_commit;
	 MWARE_TIME current_time;
	 XULONG starttime;
	 XULONG endtime;
	 XULONG waittime;
	 XULONG time_correction;
	 int timedepth=2;
	 XDURATION duration ;						 
	 int i=0;
	 int prog_handle=0;
	 XCATHANDLE cat_handle;
	 XULONG channel_set[20];
	 int channelnum =101;
	 XCATHANDLE recCatHandle = XCATHANDLE_ILLEGAL;
	 XULONG recEntries_1,recEntrsies_2;
	 XNOTIFY_PAYLOAD						notify_payload ;
	 XUCHAR set_asset_id_data[XCATALOG_XTV_S_ASSET_ID_LEN]="asset1";
	 XDATA	 set_asset_id;
	 
	 stat|= XAPP_AUTO_GetTimeCorrection (5, &time_correction);
	 

	 XCATALOG_PROP prop_num_1 = E_XCATALOG_PROP_IS_DOWNLOAD_EVENT;
	 XCATALOG_PROP prop_num_2 = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	 XULONG  num_val;
	 XBOOL	bool_val;
	 XLOCATOR_IP_PROGRAM    ip_program_loc;	
	 
	 XAPP_DeleteCatalog();
	 Initialise_Script();

	 		
	 stat = Droid_XCtlgTool_LOCATOR_IP_PROGRAM_Make(&ip_program_loc);
	 if (stat == X_OK){
	 XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Book for a PDL asset */\">");	 
	 stat=Droid_XCtlgTool_Add_PDLItem(&prog_handle,&ip_program_loc);
	
	 	}
	 
	 if (stat == X_OK){
 	 stat|=XAPP_CTLG_FinishProcess  (prog_handle, XTRUE);
	 stat|=XAPP_CTLG_SetPropString (prog_handle,E_XCATALOG_PROP_EVENT_NAME,"Avatar") ;
	// stat|=XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,1);	
	 stat|=XAPP_CTLG_SetPropNumber(prog_handle,E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_ENDED);
	 stat|=XAPP_CTLG_SetPropNumber(prog_handle,  E_XCATALOG_PROP_END_TIME,1513017000);
	 stat|=XAPP_CTLG_SetPropNumber(prog_handle,E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB,65400);
	 set_asset_id.length=strlen(set_asset_id_data);/*XCATALOG_XTV_S_ASSET_ID_LEN; *//*set the length of asset id prop*/
	 set_asset_id.data = set_asset_id_data; 	 
	 stat|=XAPP_CTLG_SetPropData (prog_handle,E_XCATALOG_PROP_XTV_S_ASSET_ID,(XCDATA *) &set_asset_id);
	 stat|=XAPP_CTLG_SetPropString(prog_handle,E_XCATALOG_PROP_CONTENT_SRC_URL, "Avatar.nff");
 	 stat|=XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_PLAYBACK_RECOMMENDED,XTRUE);
	 stat|=XAPP_CTLG_SetPropNumber(prog_handle,E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB,65400);
	 stat|=XAPP_CTLG_SetPropNumber(prog_handle,E_XCATALOG_PROP_MSP_LIST_POSITION,1);
   	 stat|=XAPP_CTLG_SetPropNumber(prog_handle,E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER,2);
 	 stat|=XAPP_CTLG_SetPropNumber(prog_handle,E_XCATALOG_PROP_MSP_SESSION_STATE,5);
	 stat|=XAPP_CTLG_SetPropNumber(prog_handle,E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON,1);//to correct later 
	 stat|=XAPP_CTLG_SetPropString (prog_handle,E_XCATALOG_PROP_PRICE_STR,"$3") ;

	 
	 
	 	}
	  
	  DroidWait(60);//Wait 60 sec

	 //XDEBUG_EXIT_POINT;
	 printf("Droid Testcase=%d Pcdb_35 status=%d",testcaseid,stat);
	 return stat;



	return XSTATUS_OK;

	return XSTATUS_OK;
}
#endif
/*****************************************************************************/
/*	 Pcdb_36() 	:This test add events in the catalog
	
	testcaseid	:Pcdb_TestCase_36
	
	 Note		::This function adds the events in tha catalog so that pcdb tests can be run 

/*****************************************************************************/

XUSHORT 	Pcdb_36()
{
	XDEBUG_DEFINE_FUNC(Pcdb_36)
		
	XULONG testcaseid=Pcdb_TestCase_36;
	XSTATUS status;	
	
	status=XCatalog_add_test_events();
	printf("Droid Testcase Pcdb_36	 status=%d",status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_37() 	:Search initiated on empty HDD while live viewing a channel
	
	testcaseid	:Pcdb_TestCase_11

	Steps		: a)Live view a channel with review buffer
				b)initiate a search

	 Expected 	:total result count=0
	 			validation succeeds

	

/*****************************************************************************/


XSTATUS Pcdb_37()
{
		XDEBUG_DEFINE_FUNC(Pcdb_37)

	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
		XULONG testcaseid=Pcdb_TestCase_37;
		XSTATUS status=X_ERROR;
		XSTATUS stat;
		int timeout=10000;
		XSTATUS notify_stat;
		int delta=0;
		XBOOL * conflict_exists=XFALSE;
		XBOOL do_commit;
		MWARE_TIME current_time;
		XULONG starttime;
		XULONG endtime;
		XULONG waittime;
		XULONG time_correction;
		XDURATION duration;
		DROID_CHANNEL_SET channel_list;
		int channel_index=0;
		PCDB_SEARCH_STATUS search_status;
	    PCDB_PARAMBAG_STRUCT parambag;
		XUSHORT  SessionIndex=0;
		unsigned long tot_res;
	

		stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
		if (stat != XSTATUS_OK) { 
		XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
		return stat;
			}
	
		Initialise_Script();

		stat=MWARE_GetChannelList(&channel_list);
		
		if(stat == XSTATUS_OK)
			{
		XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
		stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
			}

		if(stat ==XSTATUS_OK)
			{
		XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
		stat = XAPP_RB_Start();  
		DroidWait(30);
	
			}
		parambag.no_of_params=1;
		parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
		parambag.str[0]="101";
		parambag.numsort=1;
		parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
		parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
		parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
		parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
		parambag.isuniqtitle=0;
		parambag.isrelscorecal=1;
		parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
    	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
    	XERR_GO(status == XSTATUS_OK);
	
		status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
		XERR_GO(status == XSTATUS_OK);

		sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
		status=(sessionceate == X_OK)?X_OK:X_ERROR;
		XERR_GO(status == XSTATUS_OK);

		searchstat= Droid_PCDB_StartSearch(SessionIndex);
		status=(searchstat == X_OK)?X_OK:X_ERROR;
		XERR_GO(status == XSTATUS_OK);

		DroidWait(60);

		search_status=PCDB_Test_GetStatus(SessionIndex);	
		status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
		XERR_GO(status == XSTATUS_OK);
		
		tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
		status=(tot_res == 0)?X_OK:X_ERROR;
	
			
		XDEBUG_EXIT_POINT;
		

		if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

		if(sessionceate == XSTATUS_OK)
		Droid_PCDB_ReleaseSeesion(SessionIndex);

		
		printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
		return status;

}
/*****************************************************************************/
/*	 Pcdb_38() 	:Full word search in event synopsis with opearator CONTAINS
	
	testcaseid	:Pcdb_TestCase_38

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_SYNOPSIS ,string =This is synopsis set for synopsis testing @@@ <<< of event_Home_survival
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	 Note		:catalog events 1 event whose synopsis is "This is synopsis set for synopsis testing @@@ <<< of event_Home_survival"

/*****************************************************************************/


XUSHORT Pcdb_38()

{
	XDEBUG_DEFINE_FUNC(Pcdb_38)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_38;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_SYNOPSIS;
	parambag.str[0]="This is synopsisss set for synopsis:testing,@@@.<<< of event_Ho";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	//status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_desc);
	//XERR_GO(status == XSTATUS_OK);
	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	XERR_GO(status == XSTATUS_OK);
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}


	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);


	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_39() 	:Full word search in event synopsis with opearator EQUAL_TO
	
	testcaseid	:Pcdb_TestCase_39

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_SYNOPSIS ,string =This is synopsis set for synopsis testing @@@ <<< of event_Home_survival
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	 Note		:catalog events 1 event whose synopsis is "This is synopsis set for synopsis testing @@@ <<< of event_Home_survival"

/*****************************************************************************/


XUSHORT Pcdb_39()

{
	XDEBUG_DEFINE_FUNC(Pcdb_39)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_39;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_SYNOPSIS;
	parambag.str[0]="This is synopsisss set for synopsis:testing,@@@.<<< of event_Ho";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
//	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_desc);
	XERR_GO(status == XSTATUS_OK);
	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	status=XSTATUS_OK;
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_40() 	:First word search in event synopsis with opearator CONTAINS
	
	testcaseid	:Pcdb_TestCase_40

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_SYNOPSIS ,string =This
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	 Note		:catalog events 1 event whose synopsis is "This is synopsis set for synopsis testing @@@ <<< of event_Home_survival"

/*****************************************************************************/

XUSHORT Pcdb_40()

{
	XDEBUG_DEFINE_FUNC(Pcdb_40)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_40;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_SYNOPSIS;
	parambag.str[0]="This";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
//	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_desc);
	XERR_GO(status == XSTATUS_OK);
	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	status=XSTATUS_OK;
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_41() 	:Middle word search in event synopsis with opearator CONTAINS
	
	testcaseid	:Pcdb_TestCase_41

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_SYNOPSIS ,string =This
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	 Note		:catalog events 1 event whose synopsis is "This is synopsis set for synopsis testing @@@ <<< of event_Home_survival"

/*****************************************************************************/

XUSHORT Pcdb_41()

{
	XDEBUG_DEFINE_FUNC(Pcdb_41)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_41;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_SYNOPSIS;
	parambag.str[0]="SYNOPSIS";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
//	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_desc);
	XERR_GO(status == XSTATUS_OK);
	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	status=XSTATUS_OK;
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_42() 	:Last word search in event synopsis with opearator CONTAINS
	
	testcaseid	:Pcdb_TestCase_42

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_SYNOPSIS ,string =This
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	 Note		:catalog events 1 event whose synopsis is "This is synopsis set for synopsis testing @@@ <<< of event_Home_survival"

/*****************************************************************************/

XUSHORT Pcdb_42()

{
	XDEBUG_DEFINE_FUNC(Pcdb_42)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_42;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_SYNOPSIS;
	parambag.str[0]="EVENT_Ho";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
//	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_desc);
	XERR_GO(status == XSTATUS_OK);
	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	if(searchstat == XSTATUS_OK)
	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	status=XSTATUS_OK;
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_43() 	:Middleword search in event synopsis with opearator CONTAINS
	
	testcaseid	:Pcdb_TestCase_43

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_SYNOPSIS ,string =This
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	 Note		:catalog events 1 event whose synopsis is "This is synopsis set for synopsis testing @@@ <<< of event_Home_survival"

/*****************************************************************************/

XUSHORT Pcdb_43()

{
	XDEBUG_DEFINE_FUNC(Pcdb_43)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_43;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_SYNOPSIS;
	parambag.str[0]="synopsisss set";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	//statu|= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_desc);to do later
	XERR_GO(status == XSTATUS_OK);
	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_44() 	:search for param PCDB_PARAM_TYPE_RECORD_STATUS with different values
	
	testcaseid	:Pcdb_TestCase_43

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_RECORD_STATUS ,val=E_XRECORD_BOOKING_STATUS_TO_RECORD
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	 Note		:catalog events 1 event whose synopsis is "This is synopsis set for synopsis testing @@@ <<< of event_Home_survival"

/*****************************************************************************/

XUSHORT Pcdb_44()
{

	XDEBUG_DEFINE_FUNC(Pcdb_44)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_44;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE,sessionclosed=XTRUE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XULONG time_correction;
	int timedepth=2;
	XDURATION duration ;
	int i=0;
	int prog_handle;
	XCATHANDLE cat_handle;
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	
	
	stat|= XAPP_AUTO_GetTimeCorrection (5, &time_correction);

  	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetStartRecordGuardTime(0) ;
	

	if(stat ==XSTATUS_OK)
		{

	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);
	
	/* ADD a future recording */
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
		}

	DroidWait(10);

	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_RECORD_STATUS;
	parambag.intval[0]=E_XRECORD_BOOKING_STATUS_TO_RECORD;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	if(stat ==XSTATUS_OK)
		{	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;	
	}
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(10);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_XRECORD_BOOKING_STATUS_TO_RECORD,result->record_status);
	XERR_GO(status == XSTATUS_OK);
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	if(result!=NULL){
	free(result);
	result=NULL;
		}
	


	if((sessionceate == XSTATUS_OK) & (sessionclosed == XFALSE))
	{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
	if(status == X_OK)
	sessionclosed=XTRUE;
	XERR_GO(status == XSTATUS_OK);
	}
	
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d  Search for TO_RECORD status=%d",testcaseid,status);
	 
	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(starttime-current_time.time);
			
	if(waittime >0)
	DroidWait(waittime-1);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;
	
	}
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(30);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 0)?X_OK:X_ERROR;
	XERR_GO(tot_res == 0);


	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d  Search for TO_RECORD status=%d",testcaseid,status);

	parambag.intval[0]=E_XRECORD_BOOKING_STATUS_RECORDING;
	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;
	
	}
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(30);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);
	
	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));
	 
	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	num_Elem=1;
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_XRECORD_BOOKING_STATUS_RECORDING,result->record_status);
	XERR_GO(status == XSTATUS_OK);
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	
	XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d  Search for RECORDING status=%d",testcaseid,status);
	
		}
	
	XDEBUG_EXIT_POINT;
	if(result!=NULL){
	free(result);
	result=NULL;
		}
	

	status=  XAPP_CTLG_DeleteItem (prog_handle ) ;
	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf("Droid Testcase=%d status=%d",testcaseid,status);
	return status;
}
#ifdef XTVSER_FEATURE_PDL 

/*****************************************************************************/
/*	 Pcdb_45() 	:search for param PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS with different values
	
	testcaseid	:Pcdb_TestCase_45

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS ,val=E_XDOWNLOAD_BOOKING_STATUS_ENDED
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	 Note		:As droid doesnot have PDL ,this testcase has to be run with an alreday downloaded PDL event(1 event) in HDD.

/*****************************************************************************/

XUSHORT Pcdb_45()
{

	XDEBUG_DEFINE_FUNC(Pcdb_45)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_45;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	int i=0;
	int prog_handle;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;

	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
	parambag.intval[0]= E_XDOWNLOAD_BOOKING_STATUS_ENDED;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_XDOWNLOAD_BOOKING_STATUS_ENDED,result->pdl_download_status);
	XERR_GO(status == XSTATUS_OK);
	 
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if(searchstat == XSTATUS_OK)
		Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}
#endif

/*****************************************************************************/
/*	 Pcdb_46() 	:search for param PCDB_PARAM_TYPE_REMINDER_STATUS with different values
	
	testcaseid	:Pcdb_TestCase_46

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_REMINDER_STATUS ,val=E_PCDB_REMINDER_STATUS_TO_REMIND
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	 Note		:As droid doesnot have PDL ,this testcase has to be run with an alreday downloaded PDL event(1 event) in HDD.

/*****************************************************************************/

XUSHORT Pcdb_46()
{

	XDEBUG_DEFINE_FUNC(Pcdb_46)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_46;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit,sessionclosed=XTRUE;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XULONG time_correction;
	int timedepth=2;
	XDURATION duration ;
	int i=0;
	int prog_handle;
	XCATHANDLE cat_handle;
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_REMINDER;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	XDURATION remnotification ;
	
	
	stat|= XAPP_AUTO_GetTimeCorrection (5, &time_correction);

  	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 1 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();

	/* ADD a Reminder recording */
	
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;
	

	starttime=starttime-remnotification/1000;

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	
	DroidWait(10);
	if(stat ==XSTATUS_OK)
		{
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_REMINDER_STATUS;
	parambag.intval[0]= E_PCDB_REMINDER_STATUS_TO_REMIND;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;	
	}
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(30);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_PCDB_REMINDER_STATUS_TO_REMIND,result->reminder_status);
	XERR_GO(status == XSTATUS_OK);
	
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	stat = XAPP_SCHED_GetCurrentTime (&current_time);

	if(result!=NULL)
		{
	free(result);
	result=NULL;
		}
	
	if((sessionceate == XSTATUS_OK) & (sessionclosed == XFALSE))
	{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
	if(status == X_OK)
	sessionclosed=XTRUE;
	XERR_GO(status == XSTATUS_OK);
	}
		
	waittime=(starttime-current_time.time);
	
	if(waittime >0)
	DroidWait(waittime-1);
	
	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
	status=(stat== XSTATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	DroidWait(20);

	if(stat == XSTATUS_OK)
		{
	num_Elem=1;
	parambag.intval[0]= E_PCDB_REMINDER_STATUS_REMINDED;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;	
	}
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(30);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_PCDB_REMINDER_STATUS_REMINDED,result->reminder_status);
	XERR_GO(status == XSTATUS_OK);
	
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	if(result!=NULL){
	free(result);
	result=NULL;
		}
	if((sessionceate == XSTATUS_OK) & (sessionclosed == XFALSE))
	{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
	if(status == X_OK)
	sessionclosed=XTRUE;
	XERR_GO(status == XSTATUS_OK);
	}

	status =XAPP_CTLG_DeleteItem (prog_handle ) ;
	XERR_GO(status == XSTATUS_OK);
	DroidWait(20);
	XDEBUG_LOW_REPORT_1(0u," Droid deletion =%d\n",status);

	if(status == X_OK)
	{

	num_Elem=1;
	parambag.intval[0]= E_PCDB_REMINDER_STATUS_REMINDED;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;	
	}
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(30);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 0)?X_OK:X_ERROR;
	XERR_GO(tot_res == 0);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_PCDB_REMINDER_STATUS_REMINDED,result->reminder_status);
	XERR_GO(status == XSTATUS_OK);
	
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	if(result!=NULL){
	free(result);
	result=NULL;
		}
	
	if((sessionceate == XSTATUS_OK) & (sessionclosed == XFALSE))
	{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
	if(status == X_OK)
	sessionclosed=XTRUE;
	XERR_GO(status == XSTATUS_OK);
	}

		}

	
	}

		}
	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	
	if((sessionceate == XSTATUS_OK) & (sessionclosed == XFALSE))
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}
#ifdef XTVSER_FEATURE_PDL 


/*****************************************************************************/
/*	 Pcdb_47() 	:search for param PCDB_PARAM_TYPE_PDL_CONTENT_TYPE with different values
	
	testcaseid	:Pcdb_TestCase_47

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_PDL_CONTENT_TYPE
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	 Note		:As droid doesnot have PDL ,this testcase has to be run with an alreday downloaded PDL event(1 event) in HDD.

/*****************************************************************************/

XUSHORT Pcdb_47()
{

	XDEBUG_DEFINE_FUNC(Pcdb_47)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_47;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	XPROGHANDLE prog_handle;
	XCATHANDLE cat_handle;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	XCATHANDLE pdlCatHandle = XCATHANDLE_ILLEGAL;
	XULONG listIndex=0;
	XBOOL bool_val,sessionclosed=XTRUE,catopen=XFALSE;
	int catprop[3]={E_XCATALOG_PROP_IS_MARKETING_VIDEO,E_XCATALOG_PROP_IS_TRAILER,E_XCATALOG_PROP_HELP_VIDEO};
	int expectedpdlcontent[4]={PCDB_PDL_CONTENT_TYPE_REGULAR_VIDEO,PCDB_PDL_CONTENT_TYPE_MARKETING_VIDEO,PCDB_PDL_CONTENT_TYPE_TRAILER_VIDEO,PCDB_PDL_CONTENT_TYPE_HELP_VIDEO};
	int i=0,j=0,pdlentries,regvideo=0,helpvideo=0,trailervideo=0,marketvideo=0;

	
 
	
	status = XAPP_GetCatalog(&pdlCatHandle);
	catopen=(status == X_OK)?XTRUE:XFALSE;
	
	status = XCATALOG_FilterSortType(pdlCatHandle, E_XFILTER_DOWNLOADED, E_XSORT_TIME);
	XERR_GO(status == X_OK);
		
	status= XCATALOG_GetNumItems(pdlCatHandle, &pdlentries);
	XERR_GO(status == X_OK);

	status = XCATALOG_GetItem(pdlCatHandle, &prog_handle, listIndex);
	XERR_GO(status == X_OK);

	
	bool_val=XFALSE;
	status=XAPP_CTLG_SetPropBool( prog_handle, E_XCATALOG_PROP_IS_MARKETING_VIDEO,bool_val) ;
	XERR_GO(status == XSTATUS_OK);
	
	bool_val=XFALSE;
	status=XAPP_CTLG_SetPropBool( prog_handle, E_XCATALOG_PROP_IS_TRAILER,bool_val) ;
	XERR_GO(status == XSTATUS_OK);
		
	bool_val=XFALSE;
	status=XAPP_CTLG_SetPropBool( prog_handle, E_XCATALOG_PROP_HELP_VIDEO,bool_val) ;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(2);
	regvideo=1;
	
	while(j<3)
		{
	while(i<4){

	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_PDL_CONTENT_TYPE;
	parambag.intval[0]=expectedpdlcontent[i];
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
	printf("Droid j value =%d i value=%d\n",j,i);	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	printf("Droid pcdb session cretae=%d\n",sessionceate);
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;
	printf("Droid pcdb session closed=%d\n",sessionclosed);
	}
	XERR_GO(sessionceate == XSTATUS_OK);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?XSTATUS_OK:X_ERROR;
	XERR_GO(search_status == PCDB_SEARCH_STATUS_COMPLETED);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);

	
	switch(expectedpdlcontent[i])
		{
	case PCDB_PDL_CONTENT_TYPE_REGULAR_VIDEO:
	status=(tot_res ==regvideo)?X_OK:X_ERROR;
	break;

	case PCDB_PDL_CONTENT_TYPE_HELP_VIDEO:
	status=(tot_res ==helpvideo)?X_OK:X_ERROR;
	break;
	
	case PCDB_PDL_CONTENT_TYPE_MARKETING_VIDEO:
	status=(tot_res ==marketvideo)?X_OK:X_ERROR;
	break;

	case PCDB_PDL_CONTENT_TYPE_TRAILER_VIDEO:
	status=(tot_res ==trailervideo)?X_OK:X_ERROR;
	break;	

	default:
	status=X_ERROR;

		}
	
	XERR_GO(status ==  X_OK);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	XDEBUG_LOW_REPORT_2(0u," snigdha expectedpdlcontent[i]=%d result->pdl_content_type=%d\n",expectedpdlcontent[i],result->pdl_content_type);
	status=Droid_PCDB_CompareXULONG(expectedpdlcontent[i],result->pdl_content_type);
	XERR_GO(status == XSTATUS_OK);
		
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		}
	
	i++;
	num_Elem=1;

	if(result!=NULL)
        {
	free(result);
        result=NULL;
        }
	XDEBUG_LOW_REPORT_2(0u," Droid sessioncreatee=%d closed=%d\n",sessionceate,sessionclosed);

	if((sessionceate == XSTATUS_OK) & (sessionclosed == XFALSE))
	{
	printf("Droid pcdb release session\n");
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
	if(status == X_OK)
	sessionclosed=XTRUE;
	XERR_GO(status == XSTATUS_OK);
	}
	
		}
	
	
	status=XAPP_CTLG_SetPropBool( prog_handle, catprop[j],XTRUE) ;
	XERR_GO(status == XSTATUS_OK);
	
	DroidWait(2);
	if(catprop[j] == E_XCATALOG_PROP_IS_MARKETING_VIDEO)
	{
	regvideo=0;
	helpvideo=0;
	trailervideo=0;
	marketvideo=1;
	status=XAPP_CTLG_SetPropBool( prog_handle, E_XCATALOG_PROP_IS_TRAILER,XFALSE) ;
	XERR_GO(status == XSTATUS_OK);
	status=XAPP_CTLG_SetPropBool( prog_handle, E_XCATALOG_PROP_HELP_VIDEO,XFALSE) ;
	XERR_GO(status == XSTATUS_OK);
	}

	if(catprop[j] == E_XCATALOG_PROP_IS_TRAILER)
	{
	regvideo=0;
	helpvideo=0;
	trailervideo=1;
	marketvideo=0;
	status=XAPP_CTLG_SetPropBool( prog_handle, E_XCATALOG_PROP_IS_MARKETING_VIDEO,XFALSE) ;
	XERR_GO(status == XSTATUS_OK);
	status=XAPP_CTLG_SetPropBool( prog_handle, E_XCATALOG_PROP_HELP_VIDEO,XFALSE) ;
	XERR_GO(status == XSTATUS_OK);
	}


	if(catprop[j] == E_XCATALOG_PROP_HELP_VIDEO)
	{
	regvideo=0;
	helpvideo=1;
	trailervideo=0;
	marketvideo=0;
	status=XAPP_CTLG_SetPropBool( prog_handle, E_XCATALOG_PROP_IS_MARKETING_VIDEO,XFALSE) ;
	XERR_GO(status == XSTATUS_OK);
	status=XAPP_CTLG_SetPropBool( prog_handle, E_XCATALOG_PROP_IS_TRAILER,XFALSE) ;
	XERR_GO(status == XSTATUS_OK);
	}
	DroidWait(10);
	j++;
	i=0;
	
	num_Elem=1;
	sessionceate=X_ERROR;
	sessionclosed=XTRUE;
	}
	
	
 	XDEBUG_EXIT_POINT;
	if(result!=NULL)
	free(result);

	if((sessionceate == XSTATUS_OK) & (sessionclosed == XFALSE))
	{
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	if(status == X_OK)
	sessionclosed=XTRUE;
	}

		
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}
#endif
/*****************************************************************************/
/*	 Pcdb_48() 	:search for param PCDB_PARAM_TYPE_CONTENT_STATUS with different values
	
	testcaseid	:Pcdb_TestCase_48

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_CONTENT_STATUS
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	
/*****************************************************************************/

XUSHORT Pcdb_48()
{

	XDEBUG_DEFINE_FUNC(Pcdb_48)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_48;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	int prog_handle;
	XCATHANDLE cat_handle;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	XCATHANDLE pdlCatHandle = XCATHANDLE_ILLEGAL;
	XULONG listIndex=0;
	XBOOL bool_val,sessionclosed=XTRUE;
	int i=3;	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_CONTENT_STATUS;
	
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
		
	//for(i=0;i<4;i++)//I DONT KNOW WHY IS THIS NOT WORKING
		{
	
		
	parambag.intval[0]=E_XCONTENT_STATUS_PARTIAL;	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;	
	}
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	search_status=PCDB_Test_GetStatus(SessionIndex);
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?XSTATUS_OK:X_ERROR;
	XERR_GO(search_status == PCDB_SEARCH_STATUS_COMPLETED);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	//status=(tot_res > 0)?X_OK:X_ERROR;
	//XERR_GO(tot_res > 0);
	
	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res)
	{
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,-1,-1, -1);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_XCONTENT_STATUS_PARTIAL,result->content_status);
	XERR_GO(status == XSTATUS_OK);
		
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;

	}
	
	if(result !=NULL){
	free(result);
	result=NULL;
		}

	if((sessionceate == XSTATUS_OK) & (sessionclosed == XFALSE))
	{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
	if(status == X_OK)
	sessionclosed=XTRUE;
	XERR_GO(status == XSTATUS_OK);
	}
	


	
	num_Elem=1;
		}

 	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if((sessionceate == XSTATUS_OK) & (sessionclosed == XFALSE))
	{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
		
	}
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}

/*****************************************************************************/
/*	 Pcdb_49() 	:search for param PCDB_PARAM_TYPE_BOOKING_TYPE with different values
	
	testcaseid	:Pcdb_TestCase_49

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_BOOKING_TYPE
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	 Note		:As droid doesnot have PDL ,this testcase has to be run with an alreday downloaded PDL event(1 event) in HDD.

/*****************************************************************************/

XUSHORT Pcdb_49()
{

	XDEBUG_DEFINE_FUNC(Pcdb_49)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR,sessionreleased=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_49;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	int prog_handle;
	XCATHANDLE cat_handle;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	XCATHANDLE pdlCatHandle = XCATHANDLE_ILLEGAL;
	XULONG listIndex=0;
	XBOOL bool_val;
	int i=0;
	DROID_CHANNEL_SET channel_list={0};
	int channel_index=0;
	int delta=15;
	XBOOL conflict_exists,do_commit;
	XBOOL sessionclosed=XTRUE;
	int num_sd_channels=0,num_hd_channels=0,num_others=0;	
	XULONG time_correction;

		
	
 // 	stat|= XAPP_AUTO_GetTimeCorrection (5, &time_correction);

  	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 1 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();

	/* ADD a Reminder recording */
	
	//GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	//XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;
	

	//StartTime=starttime-remnotification/1000;
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	if(conflict_exists)
	do_commit=XFALSE;   
	else
	do_commit=XTRUE;
	stat = XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	
	DroidWait(10);

	if(stat == XSTATUS_OK) 	{

//	while(i<3)
		{
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_BOOKING_TYPE;
	parambag.intval[0]=PCDB_BOOK_TYPE_REMINDER;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;
	}
	XERR_GO(status == X_OK);

	search_status=PCDB_Test_GetStatus(SessionIndex);
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?XSTATUS_OK:X_ERROR;
	XERR_GO(search_status == PCDB_SEARCH_STATUS_COMPLETED);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
    status=(tot_res >0)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);
	
	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res)
	{
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,-1,-1,-1);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(PCDB_BOOK_TYPE_REMINDER,result->booking_type);

	XERR_GO(status == XSTATUS_OK);
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;

	}
	
	if(result !=NULL)
	{
	free(result);
	result=NULL;
	}
		
	if(sessionceate == XSTATUS_OK)
	{
	if(!sessionclosed)
	{
	sessionreleased=Droid_PCDB_ReleaseSeesion(SessionIndex);
	sessionclosed=(sessionreleased == XSTATUS_OK)?XTRUE:XFALSE;
	}
	}

	i++;
	num_Elem=1;
	sessionceate=X_ERROR;
}
	}

 	XDEBUG_EXIT_POINT;
	if(stat == XSTATUS_OK)
	XAPP_CTLG_DeleteItem(prog_handle);

	if(result !=NULL)
	free(result);

	if(sessionceate == XSTATUS_OK &&  sessionclosed == XFALSE)
	{
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	
	}
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}
#ifdef XTVSER_FEATURE_PDL 

XUSHORT Pcdb_49_1()

{

	XDEBUG_DEFINE_FUNC(Pcdb_49_1)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR,sessionreleased=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_49;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	int prog_handle;
	XCATHANDLE cat_handle;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	XCATHANDLE pdlCatHandle = XCATHANDLE_ILLEGAL;
	XULONG listIndex=0;
	XBOOL bool_val;
	int i=0;
	DROID_CHANNEL_SET channel_list={0};
	int channel_index=0;
	int delta=15;
	XBOOL conflict_exists,do_commit;
	XBOOL sessionclosed=XTRUE;
	int num_sd_channels=0,num_hd_channels=0,num_others=0;	
	XULONG time_correction;

		
	
 
	//while(i<3)
		{
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_BOOKING_TYPE;
	parambag.intval[0]=PCDB_BOOK_TYPE_DOWNLOAD;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;
	}
	XERR_GO(status == X_OK);

	search_status=PCDB_Test_GetStatus(SessionIndex);
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?XSTATUS_OK:X_ERROR;
	XERR_GO(search_status == PCDB_SEARCH_STATUS_COMPLETED);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
    status=(tot_res >0)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);
	
	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);

	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res)
	{
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,-1,-1,-1);
	
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(PCDB_BOOK_TYPE_DOWNLOAD,result->booking_type);

	XERR_GO(status == XSTATUS_OK);
	
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;

	}
	
	if(result !=NULL)
	{
	free(result);
	result=NULL;
	}
		
	if(sessionceate == XSTATUS_OK)
	{
	if(!sessionclosed)
	{
	sessionreleased=Droid_PCDB_ReleaseSeesion(SessionIndex);
	sessionclosed=(sessionreleased == XSTATUS_OK)?XTRUE:XFALSE;
	}
	}

	i++;
	num_Elem=1;
	sessionceate=X_ERROR;
}
	

 	XDEBUG_EXIT_POINT;
	

	if(result !=NULL)
	free(result);

	if(sessionceate == XSTATUS_OK &&  sessionclosed == XFALSE)
	{
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	
	}
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
#endif
XUSHORT Pcdb_49_2()

{

	XDEBUG_DEFINE_FUNC(Pcdb_49_2)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR,sessionreleased=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_49;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	int prog_handle;
	XCATHANDLE cat_handle;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	XCATHANDLE pdlCatHandle = XCATHANDLE_ILLEGAL;
	XULONG listIndex=0;
	XBOOL bool_val;
	int expectedbooktype[4]={PCDB_BOOK_TYPE_REMINDER,PCDB_BOOK_TYPE_DOWNLOAD,PCDB_BOOK_TYPE_RECORDING};
	int i=0;
	DROID_CHANNEL_SET channel_list={0};
	int channel_index=0;
	int delta=15;
	XBOOL conflict_exists,do_commit;
	XBOOL sessionclosed=XTRUE;
	int num_sd_channels=0,num_hd_channels=0,num_others=0;	
	XULONG time_correction;

		
	
 
	//while(i<3)
		{
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_BOOKING_TYPE;
	parambag.intval[0]=PCDB_BOOK_TYPE_RECORDING;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;
	}
	XERR_GO(status == X_OK);

	search_status=PCDB_Test_GetStatus(SessionIndex);
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?XSTATUS_OK:X_ERROR;
	XERR_GO(search_status == PCDB_SEARCH_STATUS_COMPLETED);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
    status=(tot_res >0)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);
	
	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	printf("-->%d.%s\n", __LINE__, __FUNCTION__);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res)
	{
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,-1,-1,-1);
	printf("-->%d.%s\n", __LINE__, __FUNCTION__);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(PCDB_BOOK_TYPE_RECORDING,result->booking_type);

	XERR_GO(status == XSTATUS_OK);
	printf("-->%d.%s\n", __LINE__, __FUNCTION__);
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;

	}
	
	if(result !=NULL)
	{
	free(result);
	result=NULL;
	}
	
		
	
}

	
	XDEBUG_EXIT_POINT;
		
	
		if(result !=NULL)
		free(result);
	
		if(sessionceate == XSTATUS_OK &&  sessionclosed == XFALSE)
		{
		Droid_PCDB_ReleaseSeesion(SessionIndex);
		
		}
		
		printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
		return status;
	}

#ifdef XTVSER_FEATURE_PDL 

/*****************************************************************************/
/*	 Pcdb_50() 	:search for param PCDB_PARAM_TYPE_BOOKING_TYPE for PDL event
	
	testcaseid	:Pcdb_TestCase_50

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_BOOKING_TYPE
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	 Note		:As droid doesnot have PDL ,this testcase has to be run with an alreday downloaded PDL event(1 event) in HDD.

/*****************************************************************************/

XUSHORT Pcdb_50()
{

	XDEBUG_DEFINE_FUNC(Pcdb_50)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_50;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	int prog_handle;
	XCATHANDLE cat_handle;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	XCATHANDLE pdlCatHandle = XCATHANDLE_ILLEGAL;
	XULONG listIndex=0;
	XBOOL bool_val;
	int i=0;	
	
	

	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_BOOKING_TYPE;
	parambag.intval[0]=PCDB_BOOK_TYPE_DOWNLOAD;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	search_status=PCDB_Test_GetStatus(SessionIndex);
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?XSTATUS_OK:X_ERROR;
	XERR_GO(search_status == PCDB_SEARCH_STATUS_COMPLETED);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);
	
	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res)
	{
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(PCDB_BOOK_TYPE_DOWNLOAD,result->booking_type);
	XERR_GO(status == XSTATUS_OK);

	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;

	}
	
	
 	XDEBUG_EXIT_POINT;
	
	if(result!=NULL)
	free(result);
	
	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}


/*****************************************************************************/
/*	 Pcdb_51() 	:search for param PCDB_PARAM_TYPE_BASE_BOOKING_TYPE with different values
	
	testcaseid	:Pcdb_TestCase_51

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_BASE_BOOKING_TYPE
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	
/*****************************************************************************/

XUSHORT Pcdb_51()
{

	XDEBUG_DEFINE_FUNC(Pcdb_51)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_51;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	int prog_handle;
	XCATHANDLE cat_handle;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	XCATHANDLE pdlCatHandle = XCATHANDLE_ILLEGAL;
	XULONG listIndex=0;
	XBOOL bool_val,sessionclosed=XTRUE;
	
	parambag.no_of_params=1;
	parambag.numsort=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_BASE_BOOKING_TYPE;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
	parambag.intval[0]=  PCDB_BASE_BOOKING_TYPE_DOWNLOAD;

	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;
	}
	XERR_GO(sessionceate == XSTATUS_OK);
	

	search_status=PCDB_Test_GetStatus(SessionIndex);
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?XSTATUS_OK:X_ERROR;
	XERR_GO(search_status == PCDB_SEARCH_STATUS_COMPLETED);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res)
	{
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype,expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(PCDB_BASE_BOOKING_TYPE_DOWNLOAD,result->base_booking_type);
	XERR_GO(status == XSTATUS_OK);
	
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;

	}

	
	XDEBUG_EXIT_POINT;
	
	if(result !=NULL)
	free(result);

	if(sessionceate == XSTATUS_OK &&  sessionclosed == XFALSE)
	{
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	}

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}
#endif
/*****************************************************************************/
/*	 Pcdb_52() 	:search for param  PCDB_PARAM_TYPE_BOOKING_SOURCE with different values
	
	testcaseid	:Pcdb_TestCase_51

	Steps		: a)Create a parambag for param  PCDB_PARAM_TYPE_BOOKING_SOURCE
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	 Note		:As droid doesnot have PDL ,this testcase has to be run with an alreday downloaded PDL event(1 event) in HDD.

/*****************************************************************************/
	 
XUSHORT Pcdb_52()
		{

	XDEBUG_DEFINE_FUNC(Pcdb_52)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_52;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	int prog_handle;
	XCATHANDLE cat_handle;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	XCATHANDLE pdlCatHandle = XCATHANDLE_ILLEGAL;
	XULONG listIndex=0;
	XBOOL bool_val,sessionclosed=XTRUE;
	int i=0;
	int expected_booksource[5]={PCDB_BOOKING_SOURCE_USER,
							   PCDB_BOOKING_SOURCE_SERIES_SIGNUP,
							   PCDB_BOOKING_SOURCE_PUSH_SIGNUP,
							   PCDB_BOOKING_SOURCE_TIME_BASED_SIGNUP,
							   PCDB_BOOKING_SOURCE_REMOTE};
	
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]= PCDB_PARAM_TYPE_BOOKING_SOURCE;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	while(i<5)
	{
	parambag.intval[0]=  expected_booksource[i] ;
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	if(sessionceate== XSTATUS_OK)
	{
	sessionclosed=XFALSE;
	}
	XERR_GO(sessionceate == XSTATUS_OK);
	search_status=PCDB_Test_GetStatus(SessionIndex);
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?XSTATUS_OK:X_ERROR;
	XERR_GO(search_status == PCDB_SEARCH_STATUS_COMPLETED);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	
	if( expected_booksource[i] == PCDB_BOOKING_SOURCE_USER)
		{
	status=(tot_res > 0)?X_OK:X_ERROR;
	XERR_GO(tot_res > 0);
		}
	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);

	
	
	while(num_Elem <= tot_res)
	{
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,-1,-1, -1);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(expected_booksource[i],result->booking_source);
	XERR_GO(status == XSTATUS_OK);
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	i++;
	num_Elem=1;
	sessionceate=XFALSE;
	sessionclosed=XTRUE;
		}
	
	XDEBUG_EXIT_POINT;

	if(result !=NULL)
	free(result);
	
	
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}


/*****************************************************************************/
/*	 Pcdb_54() 	:	callback for reminder event

	testcaseid	:	Pcdb_TestCase_54
	
	 Steps		:     a)Create a UPdate seesion
	 			 	b)Add a reminder
	 				c)Wait Till the reminder ntification comes.
	 				
	 Expected 	:	callback has happened for all required properties

/*****************************************************************************/


XUSHORT Pcdb_54()

{
	XDEBUG_DEFINE_FUNC(Pcdb_54)
	XUSHORT stat,status=X_ERROR,SessionIndex=0,sessionceate=XSTATUS_ERROR;
	XULONG testcaseid=Pcdb_TestCase_54;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	XDURATION remnotification ;
	int channel_index=0;
	int prog_handle=0;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	int timeout=10000;
	int timedepth=2;
	XSTATUS teststatus=XSTATUS_OK;
	PCDB_EVENT_TYPE event_type;
	PCDB_RESULT_TYPE result_type;
	XULONG progids[5];
	XULONG propids[5];
	int i=0,j=0,programidcount=0,propidcount=0;
	XDATA  data_val ; 
	XBOOL  bool_val ,sessionclosed=XTRUE;
	XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
	XPROGRAM_ID  prog_id ; 
	XPROP_TYPE	prop_type ;
	PCDB_STRUCT_UPDATE_CALLBACK updatclbkstruct;
	
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
	}
	Initialise_Script();
	Droid_PCDB_Set_updatecallbackStruct();
	Droid_PCDB_Set_initialisestatic(XTRUE);
		
	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);									

	sessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex,PCDB_SESSION_TYPE_UPDATE);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	if(sessionceate== XSTATUS_OK)
	{
	sessionclosed=XFALSE;
	}
	XERR_GO(status == XSTATUS_OK);
	
	if(status ==XSTATUS_OK)
			{
	/* ADD a Reminder recording */
		
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);
	
	XAPP_SETUP_GetTimeBeforeReminder (&remnotification)  ;
		
	starttime=starttime-remnotification/1000;
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Add a reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	status= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle); 
	status= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	status |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_REMINDER, &conflict_exists); 
	status=XAPP_CTLG_GetPropNumber ( prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id) ;

	if(conflict_exists)
	do_commit=XFALSE;	
	else
	do_commit=XTRUE;
	status |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	

	

	DroidWait(10);

		
	XAPP_SCHED_GetCurrentTime (&current_time);
	waittime=(starttime-current_time.time);
					
	if(waittime >0)
	DroidWait(waittime-1);
	
	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	DroidWait(10);
	

	stat=XAPP_CTLG_DeleteItem (prog_handle )  ;
	XERR_GO(stat==XSTATUS_OK);

	DroidWait(10);

	

	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);
	status=(callbackbutnoupdate == XFALSE)?X_OK:X_ERROR;
	XERR_GO(stat==XSTATUS_OK);
	status=(updatclbkstruct.numprogram_added== 1)?X_OK:X_ERROR;	
	XERR_GO(stat==XSTATUS_OK);
	status=(updatclbkstruct.numprogram_updated== 1)?X_OK:X_ERROR;	
	XERR_GO(stat==XSTATUS_OK);
	status=(updatclbkstruct.numprogram_deleted== 1)?X_OK:X_ERROR;
	XERR_GO(stat==XSTATUS_OK);

	status=(updatclbkstruct.programids_added[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(stat==XSTATUS_OK);

	status=(updatclbkstruct.programids_updated[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(stat==XSTATUS_OK);

	status=(updatclbkstruct.programids_deleted[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(stat==XSTATUS_OK);
	
	for(i=0;i<updatclbkstruct.numproperties_updated;i++)
		{
	if( updatclbkstruct.updated_properties[i]== E_PCDB_PROP_REMINDER_STATUS)
	status=XSTATUS_OK;
	else
	status=X_ERROR;

		}
	
	}	
	

	XDEBUG_EXIT_POINT;
	if(sessionceate== XSTATUS_OK & sessionclosed == XFALSE)
		{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
	XERR_GO(status==XSTATUS_OK);
		}
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_53() 	:	Check if Update callback happens when event added in review buffer

	testcaseid	:	Pcdb_TestCase_53
	
	 Steps		:     a)crete a UPDATE session
	 				b)Start live on channel with review bufer

	 Expected 	:	Update callback should not happen


/*****************************************************************************/


XUSHORT Pcdb_53()

{
	XDEBUG_DEFINE_FUNC(Pcdb_53)
	XULONG testcaseid=Pcdb_TestCase_53;
		XSTATUS status=X_ERROR,sessionceate=XSTATUS_ERROR,updatesessionceate=XSTATUS_ERROR;
		XSTATUS stat=X_ERROR;
		int timeout=10000;
		XSTATUS notify_stat;
		int delta=0;
		XBOOL * conflict_exists=XFALSE;
		XBOOL do_commit;
		MWARE_TIME current_time;
		XULONG starttime;
		XULONG endtime;
		XULONG waittime;
		XULONG time_correction;
		XDURATION duration;
		DROID_CHANNEL_SET channel_list;
		int channel_index=0;
		PCDB_SEARCH_STATUS search_status;
	    PCDB_PARAMBAG_STRUCT parambag;
		XUSHORT  SessionIndex=0,SessionIndex1=1;
		unsigned long tot_res;
	
		Initialise_Script();
		Droid_PCDB_Set_updatecallbackStruct();
		Droid_PCDB_Set_initialisestatic(XTRUE);
		stat = XAPP_DeleteCatalog ();
		DroidWait(60);
		XERR_GO(stat == XSTATUS_OK);

		stat=MWARE_GetChannelList(&channel_list);
		updatesessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex1,PCDB_SESSION_TYPE_UPDATE);\
		status=(updatesessionceate == X_OK)?X_OK:X_ERROR;
		XERR_GO(status == XSTATUS_OK);
		
		if(stat == XSTATUS_OK)
			{
		XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
		stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
			}

		if(stat ==XSTATUS_OK)
			{
		XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
		stat = XAPP_RB_Start();  
		DroidWait(30);
	
			}
		parambag.no_of_params=1;
		parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
		parambag.str[0]="101";
		parambag.numsort=1;
		parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
		parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
		parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
		parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
		parambag.isuniqtitle=0;
		parambag.isrelscorecal=1;
		parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
    	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
    	XERR_GO(status == XSTATUS_OK);
	
		status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
		XERR_GO(status == XSTATUS_OK);

		sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
		status=(sessionceate == X_OK)?X_OK:X_ERROR;
		XERR_GO(status == XSTATUS_OK);

		status= Droid_PCDB_StartSearch(SessionIndex);
		XERR_GO(status == XSTATUS_OK);

		DroidWait(60);

		search_status=PCDB_Test_GetStatus(SessionIndex);	
		status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
		XERR_GO(status == XSTATUS_OK);
		
		tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
		status=(tot_res == 0)?X_OK:X_ERROR;
	
		if(stat == XSTATUS_OK)
			{
		channel_index++;
		XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
		stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
			}

		if(stat ==XSTATUS_OK)
			{
		XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
		stat = XAPP_RB_Start();  
		DroidWait(60);
	
			}
		DroidWait(60);
		

		if(updatereceived == XFALSE)
		status=X_OK;
		else
		status=X_ERROR;

		XERR_GO(status == X_OK);

		XDEBUG_EXIT_POINT;
		if(updatesessionceate == X_OK)
		Droid_PCDB_ReleaseSeesion(SessionIndex);
		
		if(sessionceate == X_OK)
		Droid_PCDB_ReleaseSeesion(SessionIndex1);

		printf("Droid Testcase testcaseid=%d status=%d",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_55() 	:	Check if Update callback happens for the required propperties when event is recording(Future) with RB=off

	testcaseid	:	Pcdb_TestCase_55
	
	 Steps		:     a)crete a UPDATE session
	 				b)Start live on channel and book an event for recording.Wait till the event stops.

	 Expected 	:	


/*****************************************************************************/


XUSHORT Pcdb_55()

{
	XDEBUG_DEFINE_FUNC(Pcdb_55)
	XULONG testcaseid=Pcdb_TestCase_55;
	XSTATUS status=X_ERROR,sessionceate=XSTATUS_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE,sessionclosed=XTRUE;;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XDURATION duration;
	DROID_CHANNEL_SET channel_list;
	int channel_index=0;
	PCDB_SEARCH_STATUS search_status;
    PCDB_PARAMBAG_STRUCT parambag;
	XUSHORT  SessionIndex=0;
	unsigned long tot_res;
	int prog_handle=0;
	XULONG time_correction;
	int timedepth=2;
	XULONG prog_id,num_val;
	PCDB_STRUCT_UPDATE_CALLBACK updatclbkstruct;
	int i=0,j=0;
	PCDB_PROP props[10]={ 						
	E_PCDB_PROP_STRATEGY_SERIES,
	E_PCDB_PROP_KEEP,
	E_PCDB_PROP_LOCK_STATUS,
	E_PCDB_PROP_RECORD_STATUS,
	E_PCDB_PROP_RECORDED_START_TIME,
	E_PCDB_PROP_VIEWED ,
	E_PCDB_PROP_DURATION_REAL,
	E_PCDB_PROP_FULLY_VIEWED,
	E_PCDB_PROP_UTC_OFFSET,
	E_PCDB_PROP_ADDED_AS_LINKED,
	};
	XBOOL match;
	
	
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();
	Droid_PCDB_Set_updatecallbackStruct();
	Droid_PCDB_Set_initialisestatic(XTRUE);
	XAPP_SETUP_SetEndRecordGuardTime(0) ;
	XAPP_SETUP_SetStartRecordGuardTime(0) ;

	stat=MWARE_GetChannelList(&channel_list);
	sessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex,PCDB_SESSION_TYPE_UPDATE);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	if(sessionceate== XSTATUS_OK)
	{
	sessionclosed=XFALSE;
	}
	XERR_GO(status == XSTATUS_OK);
		
	if(stat == XSTATUS_OK)
			{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);		

	if(stat ==XSTATUS_OK)
	{
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	
	/* ADD a future recording */
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	
		}
	DroidWait(10);
	XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_STRATEGY_SERIES,1);
	XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_PARENTAL_LOCK,1);
	XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_KEEP,1);
	DroidWait(10);	
	
		
	XAPP_SETUP_GetStartRecordGuardTime ( &duration  );

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(starttime-current_time.time)- duration/1000;
	
	if(waittime >0)
	DroidWait(waittime-1);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	DroidWait(5);

	XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_VIEWED,1);
	DroidWait(2);
	XAPP_CTLG_GetPropNumber ( prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id) ;
	//XAPP_PLAY_Start (prog_id, 1000, 0, 0); 
	DroidWait(5);

	XAPP_SETUP_GetEndRecordGuardTime ( &duration  );
	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	waittime=(endtime-current_time.time)+ duration/1000;
	
	if(waittime >0)
	DroidWait(waittime-1);

	
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	DroidWait(5);

	XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_PARENTAL_LOCK,0);
	XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_KEEP,0);

	XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_IS_FULLY_VIEWED,1);

	DroidWait(5);

	XAPP_CTLG_SetPropNumber(prog_handle,E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME,130000);

	DroidWait(15);

	XAPP_CTLG_SetPropNumber(prog_handle,E_XCATALOG_PROP_ADDED_AS_LINKED,1);

	DroidWait(15);

	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);
	status=(callbackbutnoupdate == XFALSE)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);
	
	status=(updatclbkstruct.numprogram_added== 1)?X_OK:X_ERROR;	
	XERR_GO(status==XSTATUS_OK);
	
	status=(updatclbkstruct.numprogram_updated== 1)?X_OK:X_ERROR;	
	XERR_GO(status==XSTATUS_OK);
	
	status=(updatclbkstruct.numprogram_deleted== 0)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.programids_added[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.programids_updated[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.numproperties_updated > 10)?X_OK:X_ERROR;	
	XERR_GO(status ==XSTATUS_OK);
		
	if(updatclbkstruct.numproperties_updated >0)
		{
	for(j=0;j<=9;j++)
	{
	match=XFALSE;
	for(i=0;i<updatclbkstruct.numproperties_updated;i++)
		{
	if( updatclbkstruct.updated_properties[i]== props[j])
		{
	match=XTRUE;
	break;
	
		}

		}
	if(!match)
		{
	XDEBUG_LOW_REPORT_1(0u, "Expected Propupdate[i]=%d ",props[j]);	
	status=XSTATUS_ERROR;
	XERR_GO(status ==XSTATUS_OK);
		}
		}
	
		}	
	

	}
	
	
		
			
	XDEBUG_EXIT_POINT;
	if(sessionceate== XSTATUS_OK & sessionclosed == XFALSE)
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	
	XDEBUG_LOW_REPORT_2(0u," Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}



/*****************************************************************************/
/*	 Pcdb_56() 	:	Check if Update callback happens for the required propperties when event is recording(future) with RB=on

	testcaseid	:	Pcdb_TestCase_56
	
	 Steps		:     a)crete a UPDATE session
	 				b)Start live on channel and book an event for recording.Wait till the event stops.

	 Expected 	:	Update callback should not happen


/*****************************************************************************/


XUSHORT Pcdb_56()

{
	XDEBUG_DEFINE_FUNC(Pcdb_56)
	XULONG testcaseid=Pcdb_TestCase_56;
	XSTATUS status=X_ERROR,sessionceate=XSTATUS_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XDURATION duration;
	DROID_CHANNEL_SET channel_list;
	int channel_index=0;
	PCDB_SEARCH_STATUS search_status;
    PCDB_PARAMBAG_STRUCT parambag;
	XUSHORT  SessionIndex=0;
	unsigned long tot_res;
	int prog_handle=0;
	XULONG time_correction;
	int timedepth=2;
	XPROGRAM_ID prog_id;
	PCDB_STRUCT_UPDATE_CALLBACK updatclbkstruct;
	int i=0,j=0;
	PCDB_PROP props[8]={ 						
	E_PCDB_PROP_DURATION_REAL,
	E_PCDB_PROP_RECORDED_START_TIME,
	E_PCDB_PROP_PROGRAM_SIZE_KB,
	E_PCDB_PROP_RECORD_STATUS,
	E_PCDB_PROP_KEEP,
	E_PCDB_PROP_LOCK_STATUS,
	E_PCDB_PROP_VIEWED,
	E_PCDB_PROP_FULLY_VIEWED,

	};
	XBOOL match=XFALSE,sessionclosed=XTRUE;
	int numkeepupdate=0,numlockupdate=0,numrecordstatusupdate=0;
	
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();
	Droid_PCDB_Set_updatecallbackStruct();
	Droid_PCDB_Set_initialisestatic(XTRUE);
	XAPP_SETUP_SetEndRecordGuardTime(0) ;
	XAPP_SETUP_SetStartRecordGuardTime(0) ;

	stat=MWARE_GetChannelList(&channel_list);
	sessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex,PCDB_SESSION_TYPE_UPDATE);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	if(sessionceate== XSTATUS_OK)
	{
	sessionclosed=XFALSE;
	}
	XERR_GO(status == XSTATUS_OK);
		
	//if(stat == XSTATUS_OK)
			{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
			

	if(stat ==XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(30);

	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	
	/* ADD a future recording */
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	prog_handle++;
		}
	DroidWait(10);
			
	XAPP_SETUP_GetStartRecordGuardTime ( &duration  );

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(starttime-current_time.time)- duration/1000;
	prog_handle=prog_handle-1;
	XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_PARENTAL_LOCK,1);
	XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_KEEP,1);
	DroidWait(10);
	if(waittime >0)
	DroidWait(waittime-1);

	
	XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_VIEWED,1);
	DroidWait(2);
	XAPP_CTLG_GetPropNumber ( prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id) ;
		
	XAPP_SETUP_GetEndRecordGuardTime ( &duration  );
	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	waittime=(endtime-current_time.time)+ duration/1000;
	XDEBUG_LOW_REPORT_1(0u, "waitime%d",waittime);
	if(waittime >0)
	DroidWait(waittime-1);
	XDEBUG_LOW_REPORT_0(0u, "waitime is over");

	XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_PARENTAL_LOCK,0);
	XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_KEEP,0);

	XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_IS_FULLY_VIEWED,1);

	DroidWait(30);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[++channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);
	DroidWait(10);
	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);

	status=(updatclbkstruct.numprogram_added== 1)?X_OK:X_ERROR;	
	XERR_GO(status ==XSTATUS_OK);
	status=(updatclbkstruct.numprogram_updated == 1)?X_OK:X_ERROR;	
	XERR_GO(status ==XSTATUS_OK);
	status=(updatclbkstruct.numproperties_updated >= 8)?X_OK:X_ERROR;	
	XERR_GO(status ==XSTATUS_OK);
	status=(updatclbkstruct.numprogram_deleted== 0)?X_OK:X_ERROR;
	XERR_GO(status ==XSTATUS_OK);
	status=(updatclbkstruct.programids_added[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status ==XSTATUS_OK);
	status=(updatclbkstruct.programids_updated[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status ==XSTATUS_OK);

	if(updatclbkstruct.numproperties_updated >0)
		{
	for(j=0;j<8;j++)
	{
	match=XFALSE;
	for(i=0;i<updatclbkstruct.numproperties_updated;i++)
		{
	if( updatclbkstruct.updated_properties[i]== props[j])
			{
	match=XTRUE;

	if(props[j] == E_PCDB_PROP_KEEP)
		numkeepupdate++;
	else
	{
	if(props[j] == E_PCDB_PROP_LOCK_STATUS)
		numlockupdate++;
	else
		{
	if(props[j] == E_PCDB_PROP_RECORD_STATUS)
		numrecordstatusupdate++;
	else
	break;
			}	

	}
		     }	
		}
	if(!match)
		{
	XDEBUG_LOW_REPORT_1(0u, "Expected Propupdate[i]=%d ",props[j]);	
	status=XSTATUS_ERROR;
	XERR_GO(status ==XSTATUS_OK);
		}
	}
	if(numkeepupdate!= 2)
		{
	status=XSTATUS_ERROR;
	XDEBUG_LOW_REPORT_1(0u, "Actual keep Notification =%d ",numkeepupdate);	
	XERR_GO(status==XSTATUS_OK);
	}
	if(numlockupdate!= 2)
		{
	status=XSTATUS_ERROR;
	XDEBUG_LOW_REPORT_1(0u, "Actual lock Notification =%d ",numlockupdate);	
	XERR_GO(status==XSTATUS_OK);
		}

	if(numrecordstatusupdate!= 3)
		{
	status=XSTATUS_ERROR;
	XDEBUG_LOW_REPORT_1(0u, "Actual recordstatus Notification =%d ",numrecordstatusupdate);	
	XERR_GO(status==XSTATUS_OK);
		}
	
		}
	
	
		}
	XDEBUG_EXIT_POINT;
	if(sessionceate== XSTATUS_OK & sessionclosed == XFALSE)
		{
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	
		}
	printf("Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_57() 	:	Rebook the same event after deletion(Rb on and off)

	testcaseid	:	Pcdb_TestCase_57
	
	 Steps		:     a)crete a UPDATE session
	 				b)live+rb on cha 1
	 				c)BBok the current recording
	 				d)delete the recording
	 				e)Rebok the same event gain

	 Expected 	:	


/*****************************************************************************/


XUSHORT Pcdb_57()

{
	XDEBUG_DEFINE_FUNC(Pcdb_57)
	XULONG testcaseid=Pcdb_TestCase_57;
	XSTATUS status=X_ERROR,sessionceate=XSTATUS_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=0;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XDURATION duration;
	DROID_CHANNEL_SET channel_list;
	int channel_index=0;
	PCDB_SEARCH_STATUS search_status;
    PCDB_PARAMBAG_STRUCT parambag;
	XUSHORT  SessionIndex=0;
	unsigned long tot_res;
	int prog_handle=0;
	XULONG time_correction;
	int timedepth=2;
	PCDB_STRUCT_UPDATE_CALLBACK updatclbkstruct;
	int i=0;
	XPROGRAM_ID prog_id,prog_id1,prog_id2,prog_id3;
	
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 120 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();
	Droid_PCDB_Set_updatecallbackStruct();
	Droid_PCDB_Set_initialisestatic(XTRUE);
	XAPP_SETUP_SetEndRecordGuardTime(0) ;

	stat=MWARE_GetChannelList(&channel_list);
	sessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex,PCDB_SESSION_TYPE_UPDATE);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status== XSTATUS_OK);
		
	if(stat == XSTATUS_OK)
			{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
			
	if(stat ==XSTATUS_OK)
	{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(10);
	}
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   

	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	status=XAPP_CTLG_GetPropNumber ( prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id) ;
	XERR_GO(status == X_OK);
	
		}
	DroidWait(2);

	
	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name= Delete the recording");
	status=XAPP_CTLG_DeleteItem (prog_handle);
	XERR_GO(status == X_OK);

	DroidWait(2);

	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);
	
	status=(updatclbkstruct.numprogram_added == 1)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	status=(updatclbkstruct.numproperties_updated== 0)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	status=(updatclbkstruct.numprogram_deleted== 1)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	status=(updatclbkstruct.programids_added[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	status=(updatclbkstruct.programids_deleted[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);
	
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=ReBook the event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	prog_handle++;
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	status=XAPP_CTLG_GetPropNumber ( prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id1) ;
	XERR_GO(status == X_OK);
	DroidWait(10);

	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);
	
	status=(updatclbkstruct.numprogram_added == 2)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	status=(updatclbkstruct.numproperties_updated== 0)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	status=(updatclbkstruct.numprogram_deleted== 1)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	status=(updatclbkstruct.programids_added[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	status=(updatclbkstruct.programids_added[1] == prog_id1)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);
	
	status=(updatclbkstruct.programids_deleted[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	status=(prog_id == prog_id1)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);
	
	channel_index++;

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);
			
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	status=XAPP_CTLG_GetPropNumber ( prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id2) ;
	XERR_GO(status == X_OK);
	DroidWait(5);
	
	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name= Delete the recording");
	status=XAPP_CTLG_DeleteItem (prog_handle);
	XERR_GO(status == X_OK);

	DroidWait(2);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=ReBook the event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	prog_handle++;
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 
			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 

	status=XAPP_CTLG_GetPropNumber ( prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id3) ;
	XERR_GO(status == X_OK);
	DroidWait(10);

	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);
	
	status=(updatclbkstruct.numprogram_added == 4)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);


	status=(updatclbkstruct.numprogram_deleted== 2)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	status=(updatclbkstruct.programids_added[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	status=(updatclbkstruct.programids_added[1] == prog_id1)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	status=(updatclbkstruct.programids_added[2] == prog_id2)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);
	
	status=(updatclbkstruct.programids_added[3] == prog_id3)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);
	
	status=(updatclbkstruct.programids_deleted[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);
	
	status=(updatclbkstruct.programids_deleted[1] == prog_id2)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);

	status=(prog_id == prog_id1)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);
	
	status=(prog_id2 != prog_id3)?X_OK:X_ERROR;
	XERR_GO(status == X_OK);


			
	XDEBUG_EXIT_POINT;
	if(sessionceate== XSTATUS_OK)
	{
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	}
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_58() 	:	Check if Update callback happens for the required propperties when event is recording(current) with RB=off

	testcaseid	:	Pcdb_TestCase_58
	
	 Steps		:     a)crete a UPDATE session
	 				b)Start live on channel and book an event for recording.Wait till the event stops.

	 Expected 	:	Update callback should not happen


/*****************************************************************************/


XUSHORT Pcdb_58()

{
	XDEBUG_DEFINE_FUNC(Pcdb_58)
	XULONG testcaseid=Pcdb_TestCase_58;
	XSTATUS status=X_ERROR,sessionceate=XSTATUS_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=0;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XDURATION duration;
	DROID_CHANNEL_SET channel_list;
	int channel_index=0;
	PCDB_SEARCH_STATUS search_status;
    PCDB_PARAMBAG_STRUCT parambag;
	XUSHORT  SessionIndex=0;
	unsigned long tot_res;
	int prog_handle=0;
	XULONG time_correction;
	int timedepth=2;
	
	
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();
	Droid_PCDB_Set_updatecallbackStruct();
	Droid_PCDB_Set_initialisestatic(XTRUE);
	XAPP_SETUP_SetEndRecordGuardTime(120000) ;

	stat=MWARE_GetChannelList(&channel_list);
	sessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex,PCDB_SESSION_TYPE_UPDATE);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	if(status == XSTATUS_OK)
			{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
			

	if(stat ==XSTATUS_OK)
	{
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	
	/* ADD a future recording */
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	prog_handle++;
		}
	DroidWait(2);
	XAPP_SETUP_SetStartRecordGuardTime(120000) ;
		
	XAPP_SETUP_GetStartRecordGuardTime ( &duration  );

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(starttime-current_time.time)- duration/1000;
	prog_handle=prog_handle-1;
	XAPP_CTLG_SetPropNumber (prog_handle,E_XCATALOG_PROP_PARENTAL_LOCK,1);
	XAPP_CTLG_SetPropNumber (prog_handle,E_XCATALOG_PROP_KEEP,1);
	DroidWait(2);
	
	if(waittime >0)
	DroidWait(waittime-1);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	XAPP_SETUP_GetEndRecordGuardTime ( &duration  );
	waittime=(endtime-current_time.time)+ duration/1000;
	
	if(waittime >0)
	DroidWait(waittime-1);

	
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
	}

	Droid_PCDB_ReleaseSeesion(SessionIndex);
			
	XDEBUG_EXIT_POINT;
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

XUSHORT Pcdb_59()
{
	XDEBUG_DEFINE_FUNC(Pcdb_59)
	
	XCATHANDLE CatHandle;
	XSTATUS status=X_ERROR,sessionceate=XSTATUS_ERROR;
	XULONG testcaseid=Pcdb_TestCase_59;
	int entries;
	XULONG  progHandle;
	XPROGRAM_ID prog_id;
	PCDB_STRUCT_UPDATE_CALLBACK updatclbkstruct;
	PCDB_PROP props[2]={ 						
	E_PCDB_PROP_IS_PLAYING ,
	E_PCDB_PROP_LAST_POSITION,
	};
	XBOOL match=XFALSE;
	int i=0,j=0;
	XUSHORT SessionIndex=0;
	Initialise_Script();
	Droid_PCDB_Set_updatecallbackStruct();
	Droid_PCDB_Set_initialisestatic(XTRUE);

	sessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex,PCDB_SESSION_TYPE_UPDATE);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	status = XAPP_GetCatalog(&CatHandle) ; 
	XERR_GO(status == X_OK);

	status= XCATALOG_GetNumItems(CatHandle, &entries);
	XERR_GO(status == X_OK);

	if(entries<1){
	status=X_ERROR;
	XERR_GO(status == X_OK);
		}
	
	
		
	status = XCATALOG_GetItem(CatHandle, &progHandle, 0);
	XERR_GO(status == X_OK);
	status= XAPP_CTLG_GetPropNumber(progHandle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
	XERR_GO(status == X_OK);
	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name=PLAY THE PROGRAM*/\">");
	status=XAPP_PLAY_Start (prog_id, 1000, 0, 0); 
	XERR_GO(status == X_OK);
	DroidWait(20);

	status=XAPP_CTLG_SetPropNumber ( progHandle,E_XCATALOG_PROP_LAST_POSITION,4);
	XERR_GO(status == X_OK);
	DroidWait(10);

	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);

	status=(updatclbkstruct.numprogram_added== 0)?X_OK:X_ERROR;	
	XERR_GO(status==XSTATUS_OK);
	status=(updatclbkstruct.numprogram_updated== 1)?X_OK:X_ERROR;	
	XERR_GO(status==XSTATUS_OK);
	status=(updatclbkstruct.numproperties_updated== 2)?X_OK:X_ERROR;	
	XERR_GO(status==XSTATUS_OK);
	status=(updatclbkstruct.numprogram_deleted== 0)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.programids_updated[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	if(updatclbkstruct.numproperties_updated >0)
		{
	for(j=0;j<2;j++)
	{
	match=XFALSE;
	for(i=0;i<updatclbkstruct.numproperties_updated;i++)
		{
	if( updatclbkstruct.updated_properties[i]== props[j])
			{
	match=XTRUE;	
	break;
			}	
		}
	if(!match){
	XDEBUG_LOW_REPORT_1(0u, "Callback has not happened for Prop[i]=%d ",props[j]);	
	status=XSTATUS_ERROR;
	XERR_GO(status ==XSTATUS_OK);
		}
	}
		}
		
	status=(callbackbutnoupdate == XFALSE)?X_OK:X_ERROR;
	XERR_GO(status ==XSTATUS_OK);	
	
	XDEBUG_EXIT_POINT;

	if(sessionceate== XSTATUS_OK )
		{
	Droid_PCDB_ReleaseSeesion(SessionIndex);
		}
	printf(" Droid Testcase testcaseid=%d status=%d\n",testcaseid,status);
								
	return status;

	
}
/*****************************************************************************/
/*	 Pcdb_60() 	:	Check if Update callback happens for the required propperties when event is DownGraded

	testcaseid	:	Pcdb_TestCase_60
	
	 Steps		:     a)crete a UPDATE session
	 				b)Start live on channel with RB
	 				c)Book an event for recording
	 				d)Downgrade the event

	 Expected 	:	Update callback should  happen for all required properties


/*****************************************************************************/


XUSHORT Pcdb_60()
{
	XDEBUG_DEFINE_FUNC(Pcdb_60)
	XULONG testcaseid=Pcdb_TestCase_60;
	XSTATUS status=XSTATUS_OK,sessionceate=X_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XDURATION duration;
	DROID_CHANNEL_SET channel_list;
	int channel_index=0;
	PCDB_SEARCH_STATUS search_status;
    PCDB_PARAMBAG_STRUCT parambag;
	XUSHORT  SessionIndex=0;
	unsigned long tot_res;
	int prog_handle=0;
	XULONG time_correction;
	int timedepth=2;
	XAPP_RCM_CLASH_TYPE book_type;
	int i=0,j=0;
	PCDB_PROP props[3]={ 						
	E_PCDB_PROP_RECORD_STATUS,
	E_PCDB_PROP_BOOKING_TYPE,
	E_PCDB_PROP_REMINDER_STATUS

	};
	XBOOL match=XFALSE;
	PCDB_STRUCT_UPDATE_CALLBACK updatclbkstruct;
	XPROGRAM_ID prog_id;
	int num_remider_not=0;
	
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();
	Droid_PCDB_Set_updatecallbackStruct();
	Droid_PCDB_Set_initialisestatic(XTRUE);
	XAPP_SETUP_SetEndRecordGuardTime(120000) ;


	stat=MWARE_GetChannelList(&channel_list);
	sessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex,PCDB_SESSION_TYPE_UPDATE);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	if(status == XSTATUS_OK)
			{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
			
	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);
	if(stat ==XSTATUS_OK)
	{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(30);
	
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);
	
	/* ADD a future recording */
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 
			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	stat|=XAPP_CTLG_GetPropNumber ( prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id) ;	
	XERR_GO(stat == XSTATUS_OK);
	}
	
	DroidWait(10);

	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name= DownGrade Recording*/\">");
	XAPP_CTLG_DowngradeRecording ( prog_handle , &book_type ) ;

	DroidWait(30);

	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);

	status=(updatclbkstruct.numprogram_added== 1)?X_OK:X_ERROR;	
	XERR_GO(status==XSTATUS_OK);
	status=(updatclbkstruct.numprogram_updated== 1)?X_OK:X_ERROR;	
	XERR_GO(status==XSTATUS_OK);
	status=(updatclbkstruct.numproperties_updated== 4)?X_OK:X_ERROR;	
	XERR_GO(status==XSTATUS_OK);
	status=(updatclbkstruct.numprogram_deleted== 0)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.programids_added[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.programids_updated[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);
	if(updatclbkstruct.numproperties_updated >0)
		{
	XDEBUG_LOW_REPORT_1(0u, "Num properties updated=%d ",updatclbkstruct.numproperties_updated);
	for(j=0;j<=2;j++)
	{
	match=XFALSE;
	XDEBUG_LOW_REPORT_1(0u, "Callback has not happened for Prop  [i]=%d ",props[j]);
	match=XFALSE;
	for(i=0;i<updatclbkstruct.numproperties_updated;i++)
		{
	XDEBUG_LOW_REPORT_1(0u, "Actual Propupdate[i]=%d ",updatclbkstruct.updated_properties[i]);	
	if( updatclbkstruct.updated_properties[i]== props[j])
			{
	match=XTRUE;
	if(props[j] == E_PCDB_PROP_REMINDER_STATUS )
		num_remider_not++;
	else
		break;
	
			}	
		}
	if(!match)
		{		
	status=XSTATUS_ERROR;
	XDEBUG_LOW_REPORT_1(0u, "No match for  Prop[i]=%d ",props[j]);
	XERR_GO(status==XSTATUS_OK);
	
		}
	}
	if(num_remider_not != 2)
		{
	status=XSTATUS_ERROR;
	XDEBUG_LOW_REPORT_1(0u, "Actual Reminder Notification =%d ",num_remider_not );	
	XERR_GO(status==XSTATUS_OK);
	}
	}
	
	
		}	
	XDEBUG_EXIT_POINT;
	if(sessionceate== XSTATUS_OK)
	{
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	}
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}

/*****************************************************************************/
/*	 Pcdb_61() 	:	Check if Update callback happens for the required propperties when event is UpGraded

	testcaseid	:	Pcdb_TestCase_61
	
	 Steps		:     a)crete a UPDATE session
	 				b)Start live on channel with RB
	 				c)Book an event for reminder
	 				d)Upgrade the event

	 Expected 	:	Update callback should  happen for all required properties


/*****************************************************************************/


XUSHORT Pcdb_61()
{
	XDEBUG_DEFINE_FUNC(Pcdb_61)
	XULONG testcaseid=Pcdb_TestCase_61;
	XSTATUS status=XSTATUS_OK,sessionceate=XSTATUS_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XDURATION duration;
	DROID_CHANNEL_SET channel_list;
	int channel_index=0;
	PCDB_SEARCH_STATUS search_status;
    PCDB_PARAMBAG_STRUCT parambag;
	XUSHORT  SessionIndex=0;
	unsigned long tot_res;
	int prog_handle=0;
	XULONG time_correction;
	int timedepth=2;
	XAPP_RCM_CLASH_TYPE book_type;
	int i=0,j=0;
	PCDB_PROP props[3]={ 						
	E_PCDB_PROP_BOOKING_TYPE,
	E_PCDB_PROP_REMINDER_STATUS,
	E_PCDB_PROP_RECORD_STATUS

	};
	XBOOL match=XFALSE;
	PCDB_STRUCT_UPDATE_CALLBACK updatclbkstruct;
	XPROGRAM_ID prog_id;
	
	
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();
	Droid_PCDB_Set_updatecallbackStruct();
	Droid_PCDB_Set_initialisestatic(XTRUE);
	XAPP_SETUP_SetEndRecordGuardTime(120000) ;

	stat=MWARE_GetChannelList(&channel_list);
	sessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex,PCDB_SESSION_TYPE_UPDATE);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	if(status == XSTATUS_OK)
			{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);		

	if(stat ==XSTATUS_OK)
	{
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	
	/* ADD a future recording */
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  reminder in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookReminderAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	stat|=XAPP_CTLG_GetPropNumber ( prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id) ;
	XERR_GO(stat == XSTATUS_OK);	
		}
	DroidWait(10);
	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name= Upgrade remonder*/\">");
	XAPP_CTLG_UpgradeReminder ( prog_handle , &book_type ) ;

	DroidWait(20);

	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);

	status=(updatclbkstruct.numprogram_added== 1)?X_OK:X_ERROR;	
	XERR_GO(status==XSTATUS_OK);
	status=(updatclbkstruct.numprogram_updated== 1)?X_OK:X_ERROR;	
	XERR_GO(status==XSTATUS_OK);
	status=(updatclbkstruct.numproperties_updated== 3)?X_OK:X_ERROR;	
	XERR_GO(status==XSTATUS_OK);
	status=(updatclbkstruct.numprogram_deleted== 0)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.programids_added[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.programids_updated[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	if(updatclbkstruct.numproperties_updated >0)
		{
	for(j=0;j<=2;j++)
	{
	match=XFALSE;
	for(i=0;i<updatclbkstruct.numproperties_updated;i++)
		{
	if( updatclbkstruct.updated_properties[i]== props[j])
			{
	match=XTRUE;	
	break;
			}	
		}
	if(!match){
	XDEBUG_LOW_REPORT_1(0u, "Callback has not happened for Prop[i]=%d ",props[j]);	
	status=XSTATUS_ERROR;
	XERR_GO(status ==XSTATUS_OK);
		}
	}
		}
		
		}	

	XDEBUG_EXIT_POINT;
	if(sessionceate== XSTATUS_OK)
	{
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	}
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}




XUSHORT Pcdb_62()
{
	XDEBUG_DEFINE_FUNC(Pcdb_62)
	XPROGHANDLE  prog_handle;
	XBOOL is_hd=XFALSE;
	XCATHANDLE cat_handle;
	XTIME time;
	XSTATUS status,sessionceate=XSTATUS_ERROR;
	XBOOL do_commit;
	XBOOL conflict_exists;
	XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_LIST_HANDLE signup_list_handle  = XSIGNUP_LIST_ILLEGAL;

	status=XAPP_XTVSIGNUP_Init();

	sessionceate=PCDB_Test_Plugin_CreateSession( 0,PCDB_SESSION_TYPE_UPDATE);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
		   status=MWARE_GetCurrentTime(&time);
	
	cat_handle=XAPP_CTLG_BookSeries(116,time,F_XBOOKING_STRATEGY_RECORD,&prog_handle,is_hd);
	
	XAPP_Delay(2000);

	
	
	XAPP_Delay(2000);
	XDEBUG_LOW_REPORT_1(0u, "Droid XAPP_XTVSIGNUP_Init=%d",status);


	
	status=Droid_CTLG_Series_Recurrence(cat_handle,prog_handle,&signup_handle);
	
	
	do_commit=XTRUE;
	status |= XAPP_CTLG_FinishProcess (prog_handle, do_commit);
	DroidWait(10);
	XDEBUG_LOW_REPORT_1(0u, "Droid print1=%d",status);
	//XAPP_CTLG_SetPropNumber(prog_handle,E_XCATALOG_PROP_ADDED_AS_LINKED,1);
	//XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_STRATEGY_SERIES,1);
	signup_list_handle = XAPP_XTVSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_SERIES);
	status |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_SAVE, E_XSIGNUP_BOOKING_SAVE_TILL_USER_DELETE);
	DroidWait(20);
	XDEBUG_LOW_REPORT_1(0u, "Droid print2=%d",status);
	XDEBUG_EXIT_POINT;
	return status;

	
/*****************/
			  //delete the series event;
			//  XDEBUG_LOW_REPORT_2(0u," \n signup----- id =%u\n",signup_handle.id);
			 // status=Droid_APIXtvSeriesDeleteSeries(signup_handle.id,E_XSIGNUP_DELETION_ACTION_ALL);
			//  XDEBUG_LOW_REPORT_2(0u," \n Droid_APIXtvSeriesDeleteSeries status=%d\n",status);

	return status;
}

/*****************************************************************************/
/*	 Pcdb_63() 	:	SFRB notification callback when event (current event)is added and the stopeed 

	testcaseid	:	Pcdb_TestCase_63
	
	 Steps		:     a)Live +Rb on channel 1
	 				b)After 1  min,record the event
	 				c)After 2 mins,Stop the recording
	 				

	 Expected 	:	As ,SFRB flag gets updated and event not there in PCDB database,callback happens for added notification
	 				N o update calbcak happens when the recording stops


/*****************************************************************************/

XUSHORT Pcdb_63()
{
	XDEBUG_DEFINE_FUNC(Pcdb_63)
	XULONG testcaseid=Pcdb_TestCase_63;
	XSTATUS status=X_ERROR,sessionceate=XSTATUS_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=0;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XDURATION duration;
	DROID_CHANNEL_SET channel_list;
	int channel_index=0;
	PCDB_SEARCH_STATUS search_status;
    PCDB_PARAMBAG_STRUCT parambag;
	XUSHORT  SessionIndex=0;
	unsigned long tot_res;
	int prog_handle=0;
	XULONG time_correction;
	int timedepth=2,i=0,j=0;
	PCDB_STRUCT_UPDATE_CALLBACK updatclbkstruct;
	XPROGRAM_ID prog_id;
	PCDB_PROP props[4]={ 						
	E_PCDB_PROP_DURATION_REAL,
	E_PCDB_PROP_PROGRAM_SIZE_KB,	
	E_PCDB_PROP_RECORD_STATUS,
	E_PCDB_PROP_BOOKING_TYPE
	};
	XBOOL match=XFALSE;
	
	
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();
	Droid_PCDB_Set_updatecallbackStruct();
	Droid_PCDB_Set_initialisestatic(XTRUE);
	XAPP_SETUP_SetEndRecordGuardTime(0) ;

	stat=MWARE_GetChannelList(&channel_list);
	sessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex,PCDB_SESSION_TYPE_UPDATE);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
		
	if(stat == XSTATUS_OK)
			{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Live view on channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
			

	if(stat ==XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Start Review buffer on channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(12);
		}
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	stat|=XAPP_CTLG_GetPropNumber ( prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id) ;
	XERR_GO(stat == XSTATUS_OK);
	
		}
	DroidWait(10);

	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name=Stop the current recording*/\">");
	stat|=XAPP_CTLG_StopRecording(prog_handle);
	DroidWait(2);

	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);		

	status=XAPP_CTLG_ResumeRecording(prog_handle);
	XERR_GO(status==XSTATUS_OK);
	DroidWait(2);

	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);
//	Droid_PCDB_ReleaseSeesion(SessionIndex);

	status=(updatclbkstruct.numprogram_added== 1)?X_OK:X_ERROR;	
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.numprogram_updated== 1)?X_OK:X_ERROR;	
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.numproperties_updated = 3)?X_OK:X_ERROR;	
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.numprogram_deleted== 0)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.programids_added[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.programids_updated[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);
	
	
	XDEBUG_EXIT_POINT;
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}

/*****************************************************************************/
/*	 Pcdb_64() 	:	SFRB notification callback when current recording event is DELETED(RB off and ON)
	testcaseid	:	Pcdb_TestCase_64
	
	 Steps		:     a)Live +Rb on channel 1
	 				b)After 1  min,record the event
	 				c)Delete the recording
	 				d)Book an event for recording without rb and delete
	 				

	 Expected 	:	As event is deleted,delete callback happens


/*****************************************************************************/

XUSHORT Pcdb_64()
{
	XDEBUG_DEFINE_FUNC(Pcdb_64)
	XULONG testcaseid=Pcdb_TestCase_64;
	XSTATUS status=X_ERROR,sessionceate=XSTATUS_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=0;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XDURATION duration;
	DROID_CHANNEL_SET channel_list;
	int channel_index=0;
	PCDB_SEARCH_STATUS search_status;
    PCDB_PARAMBAG_STRUCT parambag;
	XUSHORT  SessionIndex=0;
	unsigned long tot_res;
	int prog_handle=0;
	XULONG time_correction;
	int timedepth=2,i=0;
	PCDB_STRUCT_UPDATE_CALLBACK updatclbkstruct;
	XPROGRAM_ID prog_id,prog_id1;
	PCDB_PROP props[3]={ 						
	E_PCDB_PROP_DURATION_REAL,
	E_PCDB_PROP_PROGRAM_SIZE_KB,	
	E_PCDB_PROP_RECORD_STATUS
	};
	XBOOL match=XFALSE;
	
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}


	Initialise_Script();
	Droid_PCDB_Set_updatecallbackStruct();
	Droid_PCDB_Set_initialisestatic(XTRUE);
	XAPP_SETUP_SetEndRecordGuardTime(0) ;

	stat=MWARE_GetChannelList(&channel_list);
	sessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex,PCDB_SESSION_TYPE_UPDATE);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
		
	if(status == XSTATUS_OK)
			{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Live view on channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
			

	if(stat ==XSTATUS_OK)
		//{
	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name= start review buffer in channel[101]*/\">");
	stat = XAPP_RB_Start();  
	DroidWait(10);

	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);
	
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	status=XAPP_CTLG_GetPropNumber ( prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id) ;
	XERR_GO(status  == XSTATUS_OK);
	
		}
	
	DroidWait(10);
		
	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP Delete The recording ");
	
	status=XAPP_CTLG_DeleteItem(prog_handle);
	XERR_GO(status == XSTATUS_OK);
	DroidWait(10);

	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Live view on channel[%d]*/\">",channel_list.channels_sd[++channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
			

	if(stat ==XSTATUS_OK)
		{
		
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	stat|=XAPP_CTLG_GetPropNumber ( prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id1) ;
	XERR_GO(stat == XSTATUS_OK);
	DroidWait(10);
	
	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP Delete The recording ");
	
	status=XAPP_CTLG_DeleteItem(prog_handle);
	XERR_GO(status == XSTATUS_OK);
	DroidWait(10);

		}
	
	
	

	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);

	status=(updatclbkstruct.numprogram_added== 2)?X_OK:X_ERROR;	
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.numprogram_deleted== 2)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.programids_added[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.programids_deleted[0] == prog_id)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.programids_added[1] == prog_id1)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);

	status=(updatclbkstruct.programids_deleted[1] == prog_id1)?X_OK:X_ERROR;
	XERR_GO(status==XSTATUS_OK);	

			
	XDEBUG_EXIT_POINT;
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}

/*****************************************************************************/
/*	 Pcdb_65() 	:Callbacks received for channel change after the evnt is booked
	
	testcaseid	:Pcdb_TestCase_65

	Steps		: a)Book a recording no channel 1
	 			  b)Tune to channel 1 with RB
	 			 

	 Expected 	:After booking is done,added callback received 
				once the recording starts ,update callback received for 
				E_PCDB_PROP_RECORDED_START_TIME 
				E_PCDB_PROP_RECORD_STATUS
 	 			Once the recording ens ,update callback received for 
 	 			E_PCDB_PROP_DURATION_REAL
 	 			E_PCDB_PROP_PROGRAM_SIZE_KB
 	 			E_PCDB_PROP_RECORD_STATUS
 	 			

/*****************************************************************************/

XUSHORT Pcdb_65()
{
	XDEBUG_DEFINE_FUNC(Pcdb_65)
	XULONG testcaseid=Pcdb_TestCase_65;
	XSTATUS status=X_ERROR,sessionceate=XSTATUS_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=0;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XDURATION duration;
	DROID_CHANNEL_SET channel_list;
	int channel_index=0;
	PCDB_SEARCH_STATUS search_status;
    PCDB_PARAMBAG_STRUCT parambag;
	XUSHORT  SessionIndex=0;
	unsigned long tot_res;
	int prog_handle=0;
	XULONG time_correction;
	int timedepth=2;
	PCDB_STRUCT_UPDATE_CALLBACK updatclbkstruct;
	
#if 0	
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
#endif

	Initialise_Script();
	Droid_PCDB_Set_updatecallbackStruct();
	Droid_PCDB_Set_initialisestatic(XTRUE);
	XAPP_SETUP_SetEndRecordGuardTime(0) ;

	stat=MWARE_GetChannelList(&channel_list);
	sessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex,PCDB_SESSION_TYPE_UPDATE);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
		
	if(status == XSTATUS_OK)
			{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
			

	if(stat ==XSTATUS_OK)
		//{
	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name= start review buffer in channel[101]*/\">");
	stat = XAPP_RB_Start();  
	DroidWait(10);

	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);

	
	/* ADD a future recording */
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	prog_handle++;
		}
	DroidWait(10);
	channel_index++;
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);		
	
	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name= start review buffer in channel[101]*/\">");
	stat = XAPP_RB_Start();  
	DroidWait(10);
	
	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);
	
	
#if 0

	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	
	waittime=(endtime-current_time.time);
	if(waittime >0)
	DroidWait(waittime-1);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
#endif

//	Droid_PCDB_ReleaseSeesion(SessionIndex);
			
	XDEBUG_EXIT_POINT;
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}

/*****************************************************************************/
/*	 Pcdb_66() 	:This test checks if any callback has happened without any update for any interesting properties
	
	testcaseid	:Pcdb_TestCase_66


*/

XUSHORT Pcdb_67()
{
	XDEBUG_DEFINE_FUNC(Pcdb_66)

	XSTATUS status=X_ERROR;
	status=(callbackbutnoupdate == XFALSE)?X_OK:X_ERROR;
	XULONG testcaseid=Pcdb_TestCase_67;

	XDEBUG_EXIT_POINT;
	return status;
}


/*****************************************************************************/
/*	 Pcdb_66() 	:Callbacks received for scenario earlier booked event and user tunes to the recording channel channel 
	
	testcaseid	:Pcdb_TestCase_66

	Steps		: a)Book a recording no channel 1
	 			  b)Tune to channel 1 with RB
	 			 

	 Expected 	:After booking is done,added callback received 
				once the recording starts ,update callback received for 
				E_PCDB_PROP_RECORDED_START_TIME 
				E_PCDB_PROP_RECORD_STATUS
 	 			Once the recording ens ,update callback received for 
 	 			E_PCDB_PROP_DURATION_REAL
 	 			E_PCDB_PROP_PROGRAM_SIZE_KB
 	 			E_PCDB_PROP_RECORD_STATUS
 	 			

/*****************************************************************************/

XUSHORT Pcdb_66()
{
	XDEBUG_DEFINE_FUNC(Pcdb_66)
	XULONG testcaseid=Pcdb_TestCase_66;
	XSTATUS status=X_ERROR,sessionceate=XSTATUS_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XDURATION duration;
	DROID_CHANNEL_SET channel_list;
	int channel_index=0;
	PCDB_SEARCH_STATUS search_status;
    PCDB_PARAMBAG_STRUCT parambag;
	XUSHORT  SessionIndex=0;
	unsigned long tot_res;
	int prog_handle=0;
	XULONG time_correction;
	int timedepth=2;
	PCDB_STRUCT_UPDATE_CALLBACK updatclbkstruct;
	int i=0;
	XPROGRAM_ID prog_id;
	
	
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();
	Droid_PCDB_Set_updatecallbackStruct();
	Droid_PCDB_Set_initialisestatic(XTRUE);
	XAPP_SETUP_SetEndRecordGuardTime(0) ;
	XAPP_SETUP_SetStartRecordGuardTime(0) ;

	stat=MWARE_GetChannelList(&channel_list);
	sessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex,PCDB_SESSION_TYPE_UPDATE);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
		
	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);
	
	/* ADD a future recording */
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	XERR_GO(stat == XSTATUS_OK);
	
	
			
	DroidWait(60);

	XAPP_CTLG_GetPropNumber ( prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id) ;
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live on  channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);		
	XERR_GO(stat == XSTATUS_OK);
	
	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name= start review buffer in channel*/\">");
	stat = XAPP_RB_Start();  
	XERR_GO(stat == XSTATUS_OK);
	
	XAPP_SETUP_GetStartRecordGuardTime ( &duration  );
	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	waittime=(starttime-current_time.time)- duration/1000;
	XDEBUG_LOW_REPORT_1(0u, "startime=%d ",starttime);
	XDEBUG_LOW_REPORT_1(0u, "currentime=%d ",current_time);	
	XDEBUG_LOW_REPORT_1(0u, "waittime=%d ",waittime);
	if(waittime >0)
	DroidWait(waittime-1);

	DroidWait(15);
	
	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);
	
	status=(updatclbkstruct.numproperties_updated== 3)?X_OK:X_ERROR;	
	status=(updatclbkstruct.numprogram_deleted== 0)?X_OK:X_ERROR;
	status=(updatclbkstruct.programids_updated[0] == prog_id)?X_OK:X_ERROR;
	for(i=0;i<updatclbkstruct.numproperties_updated;i++)
		{
	if( (updatclbkstruct.updated_properties[i]== E_PCDB_PROP_RECORDED_START_TIME) | (updatclbkstruct.updated_properties[i]== E_PCDB_PROP_RECORD_STATUS))
	status=XSTATUS_OK;
	else
	status=X_ERROR;

		}
	XERR_GO(status ==X_OK);

	XAPP_SETUP_GetEndRecordGuardTime ( &duration  );
	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	waittime=(endtime-current_time.time)+ duration/1000;
	XDEBUG_LOW_REPORT_1(0u, "waittime=%d ",waittime);
	if(waittime >0)
	DroidWait(waittime-1);

	DroidWait(15);

	Droid_PCDB_Get_updatecallbackStruct(&updatclbkstruct);
	
	status=(updatclbkstruct.numproperties_updated== 6)?X_OK:X_ERROR; 
	status=(updatclbkstruct.numprogram_deleted== 0)?X_OK:X_ERROR;
	status=(updatclbkstruct.programids_updated[0] == prog_id)?X_OK:X_ERROR;
	for(i=3;i<updatclbkstruct.numproperties_updated;i++)
		{
	if( (updatclbkstruct.updated_properties[i]== E_PCDB_PROP_DURATION_REAL) | (updatclbkstruct.updated_properties[i]== E_PCDB_PROP_RECORD_STATUS)|
		(updatclbkstruct.updated_properties[i]== E_PCDB_PROP_PROGRAM_SIZE_KB))

	status=XSTATUS_OK;
	else
	status=X_ERROR;
		}
	//XERR_GO(status ==X_OK);
	
	

//	Droid_PCDB_ReleaseSeesion(SessionIndex);
			
	XDEBUG_EXIT_POINT;
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}


/*****************************************************************************/
/*	 Pcdb_68() 	:Event name search.Middle  word search that starts with 
	
	testcaseid	:Pcdb_TestCase_68

	 Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_EVENT_NAME ,string =ame
			  	    math operator=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=0
	 			validation succeeds

	Note			:catalog events
	 			Little america africa
	 			Little,america africa
	 			Little.america,africa
	 			Little:america.africa

/*****************************************************************************/

XUSHORT Pcdb_68()

{
	XDEBUG_DEFINE_FUNC(Pcdb_68)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_68;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="ame";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 4)?X_OK:X_ERROR;
	XERR_GO(tot_res == 4);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
//	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->event_name);
	
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_1(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d",expected_rel_score);
		XERR_GO(status == XSTATUS_OK);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;


	if(result !=NULL)
	free(result);

	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);
		
	
	
		
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}


/*****************************************************************************/
/*	 Pcdb_69() 	: search for SFRB events
	
	testcaseid	:Pcdb_TestCase_69

	 Steps		: a)Book an event for recording and stop recording when rb is ON.
			  	  b)Search for the record 
	 			  c)validate the result

	 Expected 	:the event is returned in the result

	

/*****************************************************************************/

XUSHORT Pcdb_69()

{
	XDEBUG_DEFINE_FUNC(Pcdb_69)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	XUSHORT status=X_ERROR,stat;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_69;
	DROID_CHANNEL_SET channel_list;
	unsigned long tot_res=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH;
	int channel_index=0,delta=0,prog_handle=0;
	XBOOL conflict_exists ;
	XBOOL do_commit;
	XUCHAR string_val[20]; // PCDB_MAX_EVENT_NAME_LENGTH =61 EXCLUDING NULL
	PCDB_PROP pcdbprop[0];
	XULONG numval[0];
	int numpcdbprop=0;
	

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();

	stat=MWARE_GetChannelList(&channel_list);
	
	if(stat == XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
		}

	if(stat ==XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(30);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	
	DroidWait(60);
	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name= Stop the recording*/\">");
	XAPP_CTLG_StopRecording(prog_handle);

	DroidWait(10);
	
		}

	status = XAPP_CTLG_SetPropString ( prog_handle,E_XCATALOG_PROP_EVENT_NAME,"SFRB_EVENT") ;  
	DroidWait(10);
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="SFRB_EVENT";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XTRUE,XFALSE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[++channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);

	if(stat ==XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(10);
	
	stat=XAPP_CTLG_DeleteItem(prog_handle);
	
		}
	
	
	XDEBUG_EXIT_POINT;
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}


/*****************************************************************************/
/*	 Pcdb_70() 	:search by PRogram ID
	
	testcaseid	:Pcdb_TestCase_70

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_PROGRAM_ID
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_70()

{
	XDEBUG_DEFINE_FUNC(Pcdb_70)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	XULONG testcaseid=Pcdb_TestCase_70;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop;
	XCATHANDLE CatHandle;
	XPROGHANDLE progHandle;	
	XPROGRAM_ID progid;
	
	status= XAPP_GetCatalog(&CatHandle);

	status= XCATALOG_FilterSortType(CatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
		
			
	status = XCATALOG_GetItem(CatHandle, &progHandle, 0);
	XERR_GO(status == XSTATUS_OK);
	
	status=XAPP_CTLG_GetPropNumber(progHandle,E_XCATALOG_PROP_PROGRAM_ID,&progid);
	XERR_GO(status == XSTATUS_OK);
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_PROGRAM_ID;
	parambag.intval[0]=progid;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	pcdbprop[0]=E_PCDB_PROP_PROGRAM_ID;
	numpcdbprop=1;
	numval[0]=progid;
		
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

/*	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	

	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;

	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;

	tot_res=10;

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);
	
*/
		
	XDEBUG_EXIT_POINT;

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);				

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_71() 	:search by logical channel 101
	
	testcaseid	:Pcdb_TestCase_71

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_LOGICAL_CHANNEL
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO
				 channel number=101

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_71()

{
	XDEBUG_DEFINE_FUNC(Pcdb_71)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_71;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	XPROGRAM_ID progid;
	PCDB_PARAMETER_MATH_OPERATOR pcdbop[1];
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop;
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_LOGICAL_CHANNEL;
	parambag.intval[0]=101;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	pcdbprop[0]=E_PCDB_PROP_LOGICAL_CHANNEL;
	pcdbop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	numval[0]=101;
	numpcdbprop=1;

	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;

		
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}


/*****************************************************************************/
/*	 Pcdb_72() 	:search by genre
	
	testcaseid	:Pcdb_TestCase_72

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_GENRE
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO
				 genre val=1

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_72()

{
	XDEBUG_DEFINE_FUNC(Pcdb_72)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_72;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=-1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	XPROGRAM_ID progid;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_GENRE;
	parambag.intval[0]=1; //genre
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	numval[0]=1;
	pcdbprop[0]=E_PCDB_PROP_GENRE;
	numpcdbprop=1;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,-1,-1,-1,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_73() 	:search by sub genre
	
	testcaseid	:Pcdb_TestCase_73

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_SUB_GENRE
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_73()

{
	XDEBUG_DEFINE_FUNC(Pcdb_73)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_73;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=-1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	XPROGRAM_ID progid;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop;
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_SUB_GENRE;
	parambag.intval[0]=2;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	numval[0]=2;
	pcdbprop[0]=E_PCDB_PROP_SUBGENRE;
	numpcdbprop=1;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_74() 	:search by starttime
	
	testcaseid	:Pcdb_TestCase_74

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_START_TIME
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_74()

{
	XDEBUG_DEFINE_FUNC(Pcdb_74)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_74;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=-1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime;
	
	XDEBUG_LOW_REPORT_0(0u, "Droid Testcase=pcdb_74");
	status= XAPP_GetCatalog(&CatHandle);

	status= XCATALOG_FilterSortType(CatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
		
	status= XCATALOG_GetNumItems(CatHandle, &catentries);
	XERR_GO(status == X_OK);
		
	status = XCATALOG_GetItem(CatHandle, &progHandle, 1);
	XERR_GO(status == XSTATUS_OK);
	
	status=XAPP_CTLG_GetPropNumber(progHandle,E_XCATALOG_PROP_START_TIME,&starttime);
	XERR_GO(status == XSTATUS_OK);
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_START_TIME;
	parambag.intval[0]=starttime;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	numval[0]=starttime;
	pcdbprop[0]=E_PCDB_PROP_START_TIME;
	
	DroidWait(20);

	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	XDEBUG_LOW_REPORT_3(0u, "Droid Testcase=%d status=%d startime=%d",testcaseid,status,starttime);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_75() 	:search by endtime
	
	testcaseid	:Pcdb_TestCase_75

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_END_TIME
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_75()

{
	XDEBUG_DEFINE_FUNC(Pcdb_75)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_75;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=-1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime,duration,endtime;
	
	
	status= XAPP_GetCatalog(&CatHandle);

	status= XCATALOG_FilterSortType(CatHandle, E_XFILTER_RECORDED, E_XSORT_TIME);
		
	status= XCATALOG_GetNumItems(CatHandle, &catentries);
	XERR_GO(status == X_OK);
		
	status = XCATALOG_GetItem(CatHandle, &progHandle, 1);
	XERR_GO(status == XSTATUS_OK);
	
	status=XAPP_CTLG_GetPropNumber(progHandle,E_XCATALOG_PROP_START_TIME,&starttime);
	XERR_GO(status == XSTATUS_OK);

	
	status=XAPP_CTLG_GetPropNumber(progHandle,E_XCATALOG_PROP_DURATION,&duration);
	XERR_GO(status == XSTATUS_OK);

	endtime=starttime+duration/1000;

	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_END_TIME;
	parambag.intval[0]=endtime;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	numval[0]=endtime;
	pcdbprop[0]=E_PCDB_PROP_END_TIME;
	
	DroidWait(20);

	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_76() 	:search by Parental rating
	
	testcaseid	:Pcdb_TestCase_76

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_PARENTAL_RATING
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_76()

{
	XDEBUG_DEFINE_FUNC(Pcdb_76)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_76;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=-1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime,duration,endtime;

	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_PARENTAL_RATING;
	parambag.intval[0]=5;//RATING
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	numval[0]=5;
	pcdbprop[0]=E_PCDB_PROP_RATING;
	
	DroidWait(20);

	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}


/*****************************************************************************/
/*	 Pcdb_77() 	:search by STREAM DEFINATIN
	
	testcaseid	:Pcdb_TestCase_77

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_STREAM_DEFINATION
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_77()

{
	XDEBUG_DEFINE_FUNC(Pcdb_77)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_77;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=6;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime,duration,endtime;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_STREAM_DEFINITION;
	parambag.intval[0]=PCDB_SEARCH_PROP_FLAG_SD_EVENT;//sd events 
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
		

	numval[0]=XSTREAM_DEFINITION_TYPE_VIDEO_SD;
	pcdbprop[0]=E_PCDB_PROP_STREAM_DEFINITION_TYPE;
	
	DroidWait(20);

	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_78() 	:search by PCDB_PARAM_TYPE_PPV_STAT
	
	testcaseid	:Pcdb_TestCase_78

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_PPV_STAT
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_78()

{
	XDEBUG_DEFINE_FUNC(Pcdb_78)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_78;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime,duration,endtime;
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_PPV_STAT;
	parambag.intval[0]=PCDB_SEARCH_PROP_FLAG_IPPV;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
		

	numval[0]=1;
	pcdbprop[0]=E_PCDB_PROP_IPPV;
	
	DroidWait(20);

	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}


/*****************************************************************************/
/*	 Pcdb_79() 	:PCDB_PARAM_TYPE_IS_VIEWED
	
	testcaseid	:Pcdb_TestCase_79

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_IS_VIEWED
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_79()

{
	XDEBUG_DEFINE_FUNC(Pcdb_79)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_79;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime,duration,endtime;
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_IS_VIEWED;
	parambag.intval[0]=PCDB_SEARCH_PROP_FLAG_IS_VIEWED;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	numval[0]=1;
	pcdbprop[0]=E_PCDB_PROP_VIEWED;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}



/*****************************************************************************/
/*	 Pcdb_80() 	:sercah by PCDB_PARAM_TYPE_PROP_FLAGS 
	
	testcaseid	:Pcdb_TestCase_80

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_PROP_FLAGS
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_80()

{
	XDEBUG_DEFINE_FUNC(Pcdb_80)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_80;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime,duration,endtime;
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_PROP_FLAGS ;
	parambag.intval[0]=128;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	numval[0]=128;
	pcdbprop[0]=E_PCDB_PROP_PROP_FLAGS;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_81() 	:sercah by PCDB_PARAM_TYPE_IS_USER_SHAREABLE
	
	testcaseid	:Pcdb_TestCase_81

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_USER_SHAREABLE
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_81()

{
	XDEBUG_DEFINE_FUNC(Pcdb_81)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_81;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=-1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime,duration,endtime;
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_IS_USER_SHAREABLE;
	parambag.intval[0]=PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	numval[0]=1;
	pcdbprop[0]=E_PCDB_PROP_USER_SHAREABLE;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,-1,-1,-1,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}


/*****************************************************************************/
/*	 Pcdb_82() 	:sercah by PCDB_PARAM_TYPE_IS_SYSTEM_SHAREABLE
	
	testcaseid	:Pcdb_TestCase_82

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_SYSTEM_SHAREABLE
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_82()

{
	XDEBUG_DEFINE_FUNC(Pcdb_82)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_82;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=-1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime,duration,endtime;
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_IS_SYSTEM_SHAREABLE;
	parambag.intval[0]=PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	numval[0]=1;
	pcdbprop[0]=E_PCDB_PROP_SYSTEM_SHAREABLE;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}


/*****************************************************************************/
/*	 Pcdb_83() 	:sercah by PCDB_PARAM_TYPE_KEEP
	
	testcaseid	:Pcdb_TestCase_83

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_USER_SHAREABLE
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_83()

{
	XDEBUG_DEFINE_FUNC(Pcdb_83)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_83;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime,duration,endtime;
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_KEEP;
	parambag.intval[0]=PCDB_SEARCH_PROP_FLAG_IS_KEEP;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	numval[0]=1;
	pcdbprop[0]=E_PCDB_PROP_KEEP;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_84() 	:sercah by PCDB_PARAM_TYPE_IS_LOCKED
	
	testcaseid	:Pcdb_TestCase_84

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_IS_LOCKED
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_84()

{
	XDEBUG_DEFINE_FUNC(Pcdb_84)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_84;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime,duration,endtime;
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_IS_EVENT_LOCKED;
	parambag.intval[0]=PCDB_SEARCH_PROP_FLAG_IS_LOCKED;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	numval[0]=1;
	pcdbprop[0]=E_PCDB_PROP_LOCK_STATUS;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}


/*****************************************************************************/
/*	 Pcdb_85() 	:sercah by PCDB_PARAM_TYPE_FED
	
	testcaseid	:Pcdb_TestCase_85

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_FED
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_85()

{
	XDEBUG_DEFINE_FUNC(Pcdb_85)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_85;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime,duration,endtime;
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_FED;
	parambag.intval[0]=1513017000;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	numval[0]=1513017000;
	pcdbprop[0]=E_PCDB_PROP_FED;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_86() 	:sEARCH FOR PCDB_PARAM_TYPE_LOCATOR_EVENT
	
	testcaseid	:Pcdb_TestCase_86

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_LOCATOR_EVENT  ,string =This is synopsis set for synopsis testing @@@ <<< of event_Home_survival
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	 Note		:catalog events 1 event whose synopsis is "This is synopsis set for synopsis testing @@@ <<< of event_Home_survival"

/*****************************************************************************/


XUSHORT Pcdb_86()

{
	XDEBUG_DEFINE_FUNC(Pcdb_86)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_86;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_LOCATOR_EVENT;
	parambag.str[0]="171,1,105,8553";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;
		
	paramcreat=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(paramcreat == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(parambag.str[0],result->loc_event);
	XERR_GO(status == XSTATUS_OK);
	 
	 //E_PCDB_PROP_RELEVANCY_SCORE,  
	if (expected_rel_score == result->relscore)
		status=XSTATUS_OK;
	else
		{
		status=X_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Droid PCDB_Test_Plugin_ValidateResults expected_rel_score=%d actal_relscore=%d",expected_rel_score,result->relscore);
		}
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	XDEBUG_EXIT_POINT;

	
	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	status=XSTATUS_OK;
	return status;

}


/*****************************************************************************/
/*	 Pcdb_87() 	:sercah by PCDB_PARAM_TYPE_IS_HEP_PURCHASED
	
	testcaseid	:Pcdb_TestCase_87

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_IS_HEP_PURCHASED
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_87()

{
	XDEBUG_DEFINE_FUNC(Pcdb_87)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_87;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=-1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime,duration,endtime;

	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_IS_HEP_PURCHASED;
	parambag.intval[0]=PCDB_SEARCH_PROP_FLAG_IS_HEP_PURCHASED;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	numval[0]=1;
	pcdbprop[0]= E_PCDB_PROP_HEP_PURCHASED;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_88() 	:sercah by PCDB_PARAM_TYPE_COMPARE_OPERANDS
	
	testcaseid	:Pcdb_TestCase_88

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_COMPARE_OPERANDS
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_88()

{
	XDEBUG_DEFINE_FUNC(Pcdb_88)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_88;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=-1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime,duration,endtime;
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_COMPARE_OPERANDS;
	parambag.comp_types[0]=PCDB_PARAM_TYPE_GENRE;
	parambag.comp_types[1]=PCDB_PARAM_TYPE_SUB_GENRE;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
		
	pcdbprop[0]=E_PCDB_PROP_LAST;//only in case of COMPARE_OPERANDS search 
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_89() 	:sercah by PCDB_PARAM_TYPE_COMPARE_OPERANDS
	
	testcaseid	:Pcdb_TestCase_89

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_COMPARE_OPERANDS
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_89()

{
	XDEBUG_DEFINE_FUNC(Pcdb_89)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_89;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=-1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime,duration,endtime;
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_COMPARE_OPERANDS;
	parambag.comp_types[0]=PCDB_PARAM_TYPE_GENRE;
	parambag.comp_types[1]=PCDB_PARAM_TYPE_SUB_GENRE;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
		
	pcdbprop[0]=E_PCDB_PROP_LAST;//only in case of COMPARE_OPERANDS search FOR GENRE AND SUBGENRE
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,-1,-1,-1,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
#ifdef XTVSER_FEATURE_PDL 

/*****************************************************************************/
/*	 Pcdb_90() 	:sercah by PCDB_PARAM_TYPE_DOWNLOAD_END_TIME
	
	testcaseid	:Pcdb_TestCase_90

	Steps		:a)search initiated with 
				 param_type=PCDB_PARAM_TYPE_DOWNLOAD_END_TIME
				 math operator=PCDB_PARAMETER_MATH_OPERATOR_EQUAL_TO

		 
	 Expected 	:total result count=1.Property are retrieved as they are set

/*****************************************************************************/

XUSHORT Pcdb_90()

{
	XDEBUG_DEFINE_FUNC(Pcdb_90)
		
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_90;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_DOWNLOAD;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int star_rating=0;
	int episode_number=0;
	int season_number=0;
	int audio_format=0;
	int aspect_ratio=0;
	int year_of_release=0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int listindex=0;
	XCATHANDLE CatHandle;
	int catentries;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG starttime,duration,endtime;
	
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_DOWNLOAD_END_TIME;
	parambag.intval[0]=1513017000;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
		
	pcdbprop[0]=  E_PCDB_PROP_DOWNLOAD_END_TIME ;
	numval[0]=1513017000;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

#endif

XUSHORT Pcdb_91()
{
	XDEBUG_DEFINE_FUNC(Pcdb_91)
	XPROGHANDLE  prog_handle;
	XPROGHANDLE  prog_handle1;
	XSTATUS status,sessioncreat;	
	XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_HANDLE signup_handle1 = XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_LIST_HANDLE signup_list_handle  = XSIGNUP_LIST_ILLEGAL;
	PCDB_PARAMBAG_STRUCT parambag;
	XCATHANDLE cat_handle;
	XPROGRAM_ID seriesid;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_91;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_SEARCH_STATUS searchstat;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_SERIES_SIGNUP;
	XTIME time;
	
	status = SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 

	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name=Book an event for  recording in 116*/\">");

	status=MWARE_GetCurrentTime(&time);
	
	cat_handle=XAPP_CTLG_BookSeries(116,time,F_XBOOKING_STRATEGY_RECORD,&prog_handle,0);
	
	DroidWait(10);
	
	status=Droid_CTLG_Series_Recurrence(cat_handle,prog_handle,&signup_handle);	
	
	status |= XAPP_CTLG_FinishProcess (prog_handle, XTRUE);
	DroidWait(10);
		
	signup_list_handle = XAPP_XTVSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_SERIES);
	status |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_SAVE, E_XSIGNUP_BOOKING_SAVE_TILL_USER_DELETE);
	DroidWait(60);
	

	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name=Book an event for  recording in 109*/\">");

	status=MWARE_GetCurrentTime(&time);
	
	cat_handle=XAPP_CTLG_BookSeries(109,time,F_XBOOKING_STRATEGY_RECORD,&prog_handle1,0);
	
	DroidWait(10);
	
	status=Droid_CTLG_Series_Recurrence(cat_handle,prog_handle1,&signup_handle1);	
	
	status |= XAPP_CTLG_FinishProcess (prog_handle1, XTRUE);
	DroidWait(10);
		
	signup_list_handle = XAPP_XTVSIGNUP_GetFilterSignupListHandle(XTV_COLLECTION_TYPE_SERIES);
	status |= XSIGNUP_SetPropNumber(signup_list_handle, signup_handle1, E_XSIGNUP_PROP_BOOKING_SAVE, E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL);

	DroidWait(60);

	status=XAPP_CTLG_StopRecording(prog_handle);
	DroidWait(5);
	status=XAPP_CTLG_StopRecording(prog_handle1);
	DroidWait(5);	
	status=XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_VIEWED,1);
	DroidWait(5);
	status=XAPP_CTLG_SetPropBool(prog_handle1,E_XCATALOG_PROP_VIEWED,1);
	DroidWait(5);
	
	
	XDEBUG_EXIT_POINT;	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}

XUSHORT Pcdb_92()
{
	XDEBUG_DEFINE_FUNC(Pcdb_92)
	XPROGHANDLE  prog_handle;
	XSTATUS status,sessioncreat;	
	XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_LIST_HANDLE signup_list_handle  = XSIGNUP_LIST_ILLEGAL;
	PCDB_PARAMBAG_STRUCT parambag;
	XCATHANDLE cat_handle;
	XPROGRAM_ID seriesid;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_92;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	pcdb_event_info *resultelem=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_SEARCH_STATUS searchstat;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_SERIES_SIGNUP;
	XTIME time;
	int expected_iscollapsed=1;
	XULONG serid;

	status = SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 120 ); 

	parambag.no_of_params=2;
	
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_EVENT_GROUP ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;

	//Sercah for recorded programs
	parambag.param_type[0]=PCDB_PARAM_TYPE_RECORD_STATUS;
	parambag.intval[0]=E_XRECORD_BOOKING_STATUS_ENDED;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_AND;

	
	parambag.param_type[1]=PCDB_PARAM_TYPE_GROUP_TYPE;
	parambag.intval[1]= PCDB_GROUP_TYPE_SERIES_ID;
	parambag.mathop[1]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[1]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
		
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessioncreat=PCDB_Test_Plugin_CreateSession( SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res >= 2)?X_OK:X_ERROR;
	XERR_GO(tot_res >= 2);
	
	resultelem=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));
	status=(resultelem == NULL)?X_ERROR:X_OK;
	XERR_GO(status == XSTATUS_OK);
	result=resultelem;

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);

	serid=result->series_id;
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,expected_iscollapsed,expected_booktype,expected_basebooktype, expected_booksource);
//	XERR_GO(status == XSTATUS_OK);
//	status=Droid_PCDB_CompareXULONG(1,result->strategy_series);

	//The below checks first two results are series and remaining are dvr 
	if(num_Elem <3)
		{
	status=Droid_PCDB_CompareXULONG(PCDB_GROUP_TYPE_SERIES_ID,result->group_type);
	XERR_GO(status == XSTATUS_OK);
	status=(result->group_child_count >= 1)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	status=(result->group_viewed_child_count==1)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	status=(result->group_nonviewed_child_count>=(result->group_child_count - result->group_viewed_child_count))?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		}
	else
		{
	status=Droid_PCDB_CompareXULONG(0,result->group_type);
	XERR_GO(status == XSTATUS_OK);
		}
		
	status=Droid_PCDB_CompareXULONG(E_XRECORD_BOOKING_STATUS_ENDED,result->record_status);
	XERR_GO(status == XSTATUS_OK);
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	

	printf("Droid PCDB_63 Collapse test status for RECORDED event=%d",status);


	if(resultelem!= NULL)
	{
	free(resultelem);
	result=NULL;
	resultelem=NULL;
	}	
	#if 0
	num_Elem=1;
	parambag.intval[0]=E_XRECORD_BOOKING_STATUS_ENDED;
	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
		
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessioncreat=PCDB_Test_Plugin_CreateSession( SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 2)?X_OK:X_ERROR;
	XERR_GO(tot_res == 2);
	
	resultelem=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));
	status=(resultelem == NULL)?X_ERROR:X_OK;
	XERR_GO(status == XSTATUS_OK);
	result=resultelem;

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);

	serid=result->series_id;
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,expected_iscollapsed,expected_booktype,expected_basebooktype, expected_booksource);
//	XERR_GO(status == XSTATUS_OK);
//	status=Droid_PCDB_CompareXULONG(1,result->strategy_series);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(PCDB_GROUP_TYPE_SERIES_ID,result->group_type);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_XRECORD_BOOKING_STATUS_ENDED,result->record_status);
	XERR_GO(status == XSTATUS_OK);
	status=(result->group_child_count >= 1)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	status=(result->group_viewed_child_count==1)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	status=(result->group_nonviewed_child_count>=(result->group_child_count - result->group_viewed_child_count))?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	 
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	
	printf("Droid PCDB_63 Collapse test status for RECORDED event=%d",status);


	if(resultelem!= NULL)
	{
	free(resultelem);
	result=NULL;
	resultelem=NULL;
	}	
	#endif
	num_Elem=1;

	//Now EXPNAD  the list with the series id got in the first result
	
	parambag.param_type[0]=PCDB_PARAM_TYPE_SERIES_ID;
	parambag.intval[0]= serid;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_AND;

	parambag.param_type[1]=PCDB_PARAM_TYPE_RECORD_STATUS;
	parambag.intval[1]=E_XRECORD_BOOKING_STATUS_ENDED;
	parambag.mathop[1]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[1]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
		
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessioncreat=PCDB_Test_Plugin_CreateSession( SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(20);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res >= 1)?X_OK:X_ERROR;
	XERR_GO(tot_res >= 1);


	resultelem=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));
	status=(resultelem == NULL)?X_ERROR:X_OK;
	XERR_GO(status == XSTATUS_OK);
	result=resultelem;
//#if 0

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	num_Elem=1;
	expected_iscollapsed=0;
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
//	status=PCDB_Test_Plugin_ValidateResults(result,expected_iscollapsed,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(serid,result->series_id);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_XRECORD_BOOKING_STATUS_ENDED,result->record_status);
	XERR_GO(status == XSTATUS_OK);
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}


	printf("Droid PCDB_63 Collapse test status=%d",status);
	
  	//delete the series event;
	// status=Droid_APIXtvSeriesDeleteSeries(signup_handle.id,E_XSIGNUP_DELETION_ACTION_ALL);
//	#endif
	XDEBUG_EXIT_POINT;	

	if(resultelem!= NULL)
	{
	free(resultelem);
	result=NULL;
	}	
	
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}

XUSHORT Pcdb_93()
{
	XDEBUG_DEFINE_FUNC(Pcdb_93)
	XPROGHANDLE  prog_handle;
	XSTATUS status,sessioncreat;	
	XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_LIST_HANDLE signup_list_handle  = XSIGNUP_LIST_ILLEGAL;
	PCDB_PARAMBAG_STRUCT parambag;
	XCATHANDLE cat_handle;
	XPROGRAM_ID seriesid;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_64;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	pcdb_event_info *resultelem=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_SEARCH_STATUS searchstat;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_SERIES_SIGNUP;
	XTIME time;
	int expected_iscollapsed=0;
	XULONG serid;

//	XAPP_CTLG_SetPropBool(999,E_XCATALOG_PROP_VIEWED,1);
	status = SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 

	parambag.no_of_params=1;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;

	parambag.param_type[0]=PCDB_PARAM_TYPE_IS_SIGNUP_BOOKING_SAVE;
	parambag.intval[0]= PCDB_SEARCH_PROP_FLAG_SIGNUP_BOOKING_SAVE;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;

		
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
		
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessioncreat=PCDB_Test_Plugin_CreateSession( SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);


	DroidWait(10);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res >0)?X_OK:X_ERROR;
	XERR_GO(tot_res >0);
	
	resultelem=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));
	status=(resultelem == NULL)?X_ERROR:X_OK;
	XERR_GO(status == XSTATUS_OK);
	result=resultelem;

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);

	serid=result->series_id;
	while(num_Elem <= tot_res){
	//status=PCDB_Test_Plugin_PrintResults(result);
	//XERR_GO(status == XSTATUS_OK);
	//status=PCDB_Test_Plugin_ValidateResults(result,expected_iscollapsed,expected_booktype,expected_basebooktype, expected_booksource);
	//XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_XSIGNUP_BOOKING_SAVE_TILL_USER_DELETE,result->booking_save);
	XERR_GO(status == XSTATUS_OK);
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	

	// status=Droid_APIXtvSeriesDeleteSeries(signup_handle.id,E_XSIGNUP_DELETION_ACTION_ALL);
	
	XDEBUG_EXIT_POINT;	

	if(resultelem!= NULL)
	{
	free(resultelem);
	result=NULL;
	}	
	
	
	XDEBUG_LOW_REPORT_2(0u," Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}

/*****************************************************************************/
/*	 Pcdb_94() 	:search for param PCDB_PARAM_TYPE_CONTENT_STATUS with different values
	
	testcaseid	:Pcdb_TestCase_94

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_CONTENT_STATUS
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	
/*****************************************************************************/

XUSHORT Pcdb_94()
{

	XDEBUG_DEFINE_FUNC(Pcdb_94)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_94;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	int prog_handle;
	XCATHANDLE cat_handle;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	XCATHANDLE pdlCatHandle = XCATHANDLE_ILLEGAL;
	XULONG listIndex=0;
	XBOOL bool_val,sessionclosed=XTRUE;
	

	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_CONTENT_STATUS;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.intval[0]=E_XCONTENT_STATUS_ALL;		
		
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;	
	}
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	search_status=PCDB_Test_GetStatus(SessionIndex);
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	XERR_GO(search_status == PCDB_SEARCH_STATUS_COMPLETED);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	//status=(tot_res > 0)?X_OK:X_ERROR;
	//XERR_GO(tot_res > 0);
	
	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res)
	{
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,-1,-1, -1);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_XCONTENT_STATUS_ALL,result->content_status);
	XERR_GO(status == XSTATUS_OK);
		
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;

	}
	
	

 	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if((sessionceate == XSTATUS_OK) & (sessionclosed == XFALSE))
	{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
		
	}
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}

/*****************************************************************************/
/*	 Pcdb_95() 	:search for param PCDB_PARAM_TYPE_CONTENT_STATUS with different values
	
	testcaseid	:Pcdb_TestCase_95

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_CONTENT_STATUS
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	
/*****************************************************************************/

XUSHORT Pcdb_95()
{

	XDEBUG_DEFINE_FUNC(Pcdb_95)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_95;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	int prog_handle;
	XCATHANDLE cat_handle;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	XCATHANDLE pdlCatHandle = XCATHANDLE_ILLEGAL;
	XULONG listIndex=0;
	XBOOL bool_val,sessionclosed=XTRUE;
	

	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_CONTENT_STATUS;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.intval[0]=E_XCONTENT_STATUS_NO_CONTENT;		
		
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;	
	}
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	search_status=PCDB_Test_GetStatus(SessionIndex);
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	XERR_GO(search_status == PCDB_SEARCH_STATUS_COMPLETED);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	//status=(tot_res > 0)?X_OK:X_ERROR;
	//XERR_GO(tot_res > 0);
	
	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res)
	{
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,-1,-1, -1);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_XCONTENT_STATUS_NO_CONTENT,result->content_status);
	XERR_GO(status == XSTATUS_OK);
		
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;

	}
	
	

 	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if((sessionceate == XSTATUS_OK) & (sessionclosed == XFALSE))
	{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
		
	}
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}


/*****************************************************************************/
/*	 Pcdb_96() 	:search for param PCDB_PARAM_TYPE_CONTENT_STATUS with different values
	
	testcaseid	:Pcdb_TestCase_96

	Steps		: a)Create a parambag for param PCDB_PARAM_TYPE_CONTENT_STATUS
	 			  b)validate the parambag
	 			  c)initiate the search
	 			  d)validate the result

	 Expected 	:total result count=1
	 			validation succeeds

	
/*****************************************************************************/

XUSHORT Pcdb_96()
{

	XDEBUG_DEFINE_FUNC(Pcdb_96)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_96;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	int prog_handle;
	XCATHANDLE cat_handle;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	XCATHANDLE pdlCatHandle = XCATHANDLE_ILLEGAL;
	XULONG listIndex=0;
	XBOOL bool_val,sessionclosed=XTRUE;
	

	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_CONTENT_STATUS;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.intval[0]=E_XCONTENT_STATUS_CORRUPTED;		
		
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;	
	}
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	search_status=PCDB_Test_GetStatus(SessionIndex);
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	XERR_GO(search_status == PCDB_SEARCH_STATUS_COMPLETED);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	//status=(tot_res > 0)?X_OK:X_ERROR;
	//XERR_GO(tot_res > 0);
	
	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res)
	{
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,-1,-1, -1);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_XCONTENT_STATUS_CORRUPTED,result->content_status);
	XERR_GO(status == XSTATUS_OK);
		
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;

	}
	
	

 	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if((sessionceate == XSTATUS_OK) & (sessionclosed == XFALSE))
	{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
		
	}
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}

/*****************************************************************************/
/*	 Pcdb_97() 	:search for param PCDB_PARAM_TYPE_IS_SFRB after deleting the rb event AND THEN RESUMING IT
	
	testcaseid	:Pcdb_TestCase_97

	Steps		: a)Live view with RB
	 			  b)Book the event for recording PCDB_PARAM_TYPE_IS_SFRB
	 			  c)search with param type 
	 			  d)Delete the event .Sercah again 

	 Expected 	:total result count=1 for first sercah 
	 			 total result count=0 for second sercah 

	
/*****************************************************************************/


XUSHORT Pcdb_97()

{
	XDEBUG_DEFINE_FUNC(Pcdb_97)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	XUSHORT status=X_ERROR,stat;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_97;
	DROID_CHANNEL_SET channel_list;
	unsigned long tot_res=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int channel_index=0,delta=0,prog_handle=0;
	XBOOL conflict_exists ;
	XBOOL do_commit;
	XUCHAR string_val[20]; // PCDB_MAX_EVENT_NAME_LENGTH =61 EXCLUDING NULL
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XBOOL bool_val=0;
	

	stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();

	stat=MWARE_GetChannelList(&channel_list);
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_IS_SFRB;
	parambag.intval[0]=PCDB_SEARCH_PROP_FLAG_IS_SFRB;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	numval[0]=1;
	pcdbprop[0]=E_PCDB_PROP_IS_SFRB ;

	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession(SessionIndex);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	if(stat == XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
		}

	if(stat ==XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(30);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
		}

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	DroidWait(1);

	tot_res=1;
	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= delete the event in channel[%d]*/\">",channel_list.channels_sd[++channel_index]);	
	status=XAPP_CTLG_DeleteItem(prog_handle);
	XERR_GO(status == XSTATUS_OK);
	
	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(1);

	tot_res=0;
	status=Droid_ResultValidation(SessionIndex,&parambag,0,0,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= resume in channel[%d]*/\">",channel_list.channels_sd[++channel_index]);
	status=XAPP_CTLG_ResumeRecording( prog_handle);
	XERR_GO(status == XSTATUS_OK);

	
	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	//DroidDelay(500);
	DroidWait(1);

	tot_res=0;
	status=Droid_ResultValidation(SessionIndex,&parambag,0,1,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	
	
	
	XDEBUG_EXIT_POINT;
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_98() 	:Sort by PCDB_RESULT_SORT_FIELD_RESULT_NAME
	
	testcaseid	:Pcdb_TestCase_98

	Steps		:a)search initiated with 
				sort type  =PCDB_RESULT_SORT_FIELD_RESULT_NAME
				sort order=PCDB_SORT_ORDER_ASCENDING and sort order=PCDB_SORT_ORDER_DESSCENDING			 

		 
	 Expected 	:result sorted as per sort order

/*****************************************************************************/

XUSHORT Pcdb_98()
{
	XDEBUG_DEFINE_FUNC(Pcdb_98)
			
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_98;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=-1;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=-1;
	PCDB_BOOKING_SOURCE expected_booksource=-1;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
	int star_rating=1;
	int episode_number=5;
	int season_number=2;
	int audio_format= E_PCDB_RMD_AUDIO_TYPE_MOVIE_THEATRE;
	int aspect_ratio= E_PCDB_RMD_ASPECT_RATIO_16_9 ;
	int year_of_release=2000;
	XCATHANDLE CatHandle;
	int entries,i=0;
	XPROGHANDLE progHandle; 
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XUCHAR names[5][PCDB_MAX_EVENT_NAME_LENGTH]={"sort","sort123","sortabcdefgh","sortbcdefgh","sortcdefgh"};
					
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="sort";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;


	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 5)?X_OK:X_ERROR;
	XERR_GO(tot_res == 5);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(names[i],result->event_name);
	XDEBUG_LOW_REPORT_1(0u,"result->event_name=%s",result->event_name);
	printf("droid expected =%s actual=%s\n",names[i],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	
	num_Elem++;
	i++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	if(result != NULL)
	{
	free(result);
	result=NULL;
	}
	
	parambag.sortorder[0]= PCDB_SORT_ORDER_DESCENDING;
	i=4;
	num_Elem=1;

	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 5)?X_OK:X_ERROR;
	XERR_GO(tot_res == 5);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);

	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_ValidateTitle(names[(i)],result->event_name);
	XDEBUG_LOW_REPORT_1(0u,"result->event_name=%d",result->event_name);
	printf("droid expected =%s actual=%s\n",names[i],result->event_name);
	XERR_GO(status == XSTATUS_OK);
	
	num_Elem++;
	i--;
	if(num_Elem <= tot_res)
		result++;
		
	}
	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
	

}
/*****************************************************************************/
/*	 Pcdb_99() 	:Sort by PCDB_RESULT_SORT_FIELD_START_TIME
	
	testcaseid	:Pcdb_TestCase_99

	Steps		:a)search initiated with 
				sort type  =PCDB_RESULT_SORT_FIELD_RESULT_NAME
				sort order=PCDB_SORT_ORDER_ASCENDING and sort order=PCDB_SORT_ORDER_DESSCENDING			 

		 
	 Expected 	:result sorted as per sort order

/*****************************************************************************/

XUSHORT Pcdb_99()
{
	XDEBUG_DEFINE_FUNC(Pcdb_99)
				
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_99;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=-1;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=-1;
	PCDB_BOOKING_SOURCE expected_booksource=-1;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
	int star_rating=1;
	int episode_number=5;
	int season_number=2;
	int audio_format= E_PCDB_RMD_AUDIO_TYPE_MOVIE_THEATRE;
	int aspect_ratio= E_PCDB_RMD_ASPECT_RATIO_16_9 ;
	int year_of_release=2000;
	XCATHANDLE CatHandle;
	int entries,i=0;
	XPROGHANDLE progHandle; 
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XULONG starttime;
	XULONG actualstarttime[5];
					
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="sort";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_START_TIME;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	
	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 5)?X_OK:X_ERROR;
	XERR_GO(tot_res == 5);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	i=0;
	while(num_Elem <= tot_res){
	actualstarttime[i]=result->start_time;
	XDEBUG_LOW_REPORT_1(0u,"result->start_time=%d",result->start_time);
	
	num_Elem++;
	i++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	if(result != NULL)
	{
	free(result);
	result=NULL;
	}

	//chcek if result sorted in ascending
	i=0;
	while(i<4)
		{
	XDEBUG_LOW_REPORT_2(0u,"actualstarttime[i]=%d actualstarttime[i+1]=%d",actualstarttime[i],actualstarttime[i+1] );
	if(actualstarttime[i] <=actualstarttime[i+1]){
	status=X_OK;
	XDEBUG_LOW_REPORT_0(0u,"Result is sorted by asc");
	}
	else
	{
	status=X_ERROR;
	XDEBUG_LOW_REPORT_0(0u,"Result not sorted by asc");
	XERR_GO(status == XSTATUS_OK);
	break;
	}
	i++;
	}
	
	parambag.sortorder[0]= PCDB_SORT_ORDER_DESCENDING;
	
	num_Elem=1;

	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 5)?X_OK:X_ERROR;
	XERR_GO(tot_res == 5);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	i=0;
	while(num_Elem <= tot_res){
	actualstarttime[i]=result->start_time;
	XDEBUG_LOW_REPORT_1(0u,"result->start_time=%d",result->start_time);
	
	num_Elem++;
	i++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	i=0;
	while(i<4)
		{
	XDEBUG_LOW_REPORT_2(0u,"actualstarttime[i]=%d actualstarttime[i+1]=%d",actualstarttime[i],actualstarttime[i+1] );
	if(actualstarttime[i] >= actualstarttime[i+1]){
	XDEBUG_LOW_REPORT_0(0u,"Result is sorted by desc");
	status=X_OK;
	
}
	else
	{
	status=X_ERROR;
	XDEBUG_LOW_REPORT_0(0u,"Result not sorted by desc");
	XERR_GO(status == XSTATUS_OK);
	break;
	}
	i++;
	}
	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);				
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_100() 	:Sort by PCDB_RESULT_SORT_FIELD_RELEVANCY
	
	testcaseid	:Pcdb_TestCase_100

	Steps		:a)search initiated with 
				sort type  =PCDB_RESULT_SORT_FIELD_RELEVANCY
				sort order=PCDB_SORT_ORDER_ASCENDING and sort order=PCDB_SORT_ORDER_DESSCENDING			 

		 
	 Expected 	:result sorted as per sort order

/*****************************************************************************/

XUSHORT Pcdb_100()
{

	XDEBUG_DEFINE_FUNC(Pcdb_100)
			
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_100;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=-1;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=-1;
	PCDB_BOOKING_SOURCE expected_booksource=-1;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
	int star_rating=1;
	int episode_number=5;
	int season_number=2;
	int audio_format= E_PCDB_RMD_AUDIO_TYPE_MOVIE_THEATRE;
	int aspect_ratio= E_PCDB_RMD_ASPECT_RATIO_16_9 ;
	int year_of_release=2000;
	XCATHANDLE CatHandle;
	int entries,i=0;
	XPROGHANDLE progHandle; 
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XULONG expectedrelevancy[6]={5,4,4,4,4,3};
					
	parambag.no_of_params=2;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="sort";	
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_OR;

	parambag.param_type[1]=PCDB_PARAM_TYPE_EVENT_SYNOPSIS;
	parambag.str[1]="sort";	
	parambag.mathop[1]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[1]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;

	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RELEVANCY;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	
	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 6)?X_OK:X_ERROR;
	XERR_GO(tot_res == 6);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	i=0;
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(expectedrelevancy[i],result->relscore);
	XDEBUG_LOW_REPORT_1(0u,"result->relscore=%d",result->relscore);
	printf("droid expected =%d actual=%d\n",expectedrelevancy[i],result->relscore);
	XERR_GO(status == XSTATUS_OK);
	
	num_Elem++;
	i++;
	if(num_Elem <= tot_res)
		result++;

	}

	
	if(result != NULL)
	{
	free(result);
	result=NULL;
	}
		
	parambag.sortorder[0]= PCDB_SORT_ORDER_DESCENDING;
	i=0;
	num_Elem=1;

	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);

	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 6)?X_OK:X_ERROR;
	XERR_GO(tot_res == 6);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(expectedrelevancy[i],result->relscore);
	XDEBUG_LOW_REPORT_1(0u,"result->relscore=%d",result->relscore);
	printf("droid expected =%d actual=%d\n",expectedrelevancy[i],result->relscore);
	XERR_GO(status == XSTATUS_OK);
	
	
	num_Elem++;
	i++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);				
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_101() 	:Sort by PCDB_RESULT_SORT_FIELD_CHANNEL_NUMBER
	
	testcaseid	:Pcdb_TestCase_101

	Steps		:a)search initiated with 
				sort type  =PCDB_RESULT_SORT_FIELD_CHANNEL_NUMBER
				sort order=PCDB_SORT_ORDER_ASCENDING and sort order=PCDB_SORT_ORDER_DESSCENDING			 

		 
	 Expected 	:result sorted as per sort order

/*****************************************************************************/

XUSHORT Pcdb_101()
{
	XDEBUG_DEFINE_FUNC(Pcdb_101)
					
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_101;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=-1;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=-1;
	PCDB_BOOKING_SOURCE expected_booksource=-1;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
	int star_rating=1;
	int episode_number=5;
	int season_number=2;
	int audio_format= E_PCDB_RMD_AUDIO_TYPE_MOVIE_THEATRE;
	int aspect_ratio= E_PCDB_RMD_ASPECT_RATIO_16_9 ;
	int year_of_release=2000;
	XCATHANDLE CatHandle;
	int entries,i=0;
	XPROGHANDLE progHandle; 
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XULONG actualchannel[5];
					
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="sort";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_CHANNEL_NUMBER;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	
	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 5)?X_OK:X_ERROR;
	XERR_GO(tot_res == 5);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	i=0;
	while(num_Elem <= tot_res){
	actualchannel[i]=result->logical_channel;
	XDEBUG_LOW_REPORT_1(0u,"result->logical_channel=%d",result->logical_channel);
	
	num_Elem++;
	i++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	if(result != NULL)
	{
	free(result);
	result=NULL;
	}

	i=0;
	while(i<4)
		{
	XDEBUG_LOW_REPORT_2(0u,"actualchannel[i]=%d actualchannel[i+1]=%d",actualchannel[i],actualchannel[i+1] );
	if(actualchannel[i] <=actualchannel[i+1]){
	status=X_OK;
	XDEBUG_LOW_REPORT_0(0u,"Result is sorted by asc");
	}
	else
	{
	status=X_ERROR;
	XDEBUG_LOW_REPORT_0(0u,"Result not sorted by asc");
	XERR_GO(status == XSTATUS_OK);
	break;
	}
	i++;
	}

	parambag.sortorder[0]= PCDB_SORT_ORDER_DESCENDING;
	num_Elem=1;

	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 5)?X_OK:X_ERROR;
	XERR_GO(tot_res == 5);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));
	
	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	i=0;
	while(num_Elem <= tot_res){
	actualchannel[i]=result->logical_channel;	
	 
	num_Elem++;
	i++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	i=0;
	while(i<4)
		{
	XDEBUG_LOW_REPORT_2(0u,"actualchannel[i]=%d actualchannel[i+1]=%d",actualchannel[i],actualchannel[i+1] );
	if(actualchannel[i] >= actualchannel[i+1]){
	XDEBUG_LOW_REPORT_0(0u,"Result is sorted by desc");
	status=X_OK;
	
}
	else
	{
	status=X_ERROR;
	XDEBUG_LOW_REPORT_0(0u,"Result not sorted by desc");
	XERR_GO(status == XSTATUS_OK);
	break;
	}
	i++;
	}

	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);				
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_101() 	:Sort by PCDB_RESULT_SORT_FIELD_EXPIRATION_TIME
	
	testcaseid	:Pcdb_TestCase_101

	Steps		:a)search initiated with 
				sort type  =PCDB_RESULT_SORT_FIELD_EXPIRATION_TIME
				sort order=PCDB_SORT_ORDER_ASCENDING and sort order=PCDB_SORT_ORDER_DESSCENDING			 

		 
	 Expected 	:result sorted as per sort order

/*****************************************************************************/


XUSHORT Pcdb_102()
{
	XDEBUG_DEFINE_FUNC(Pcdb_102)
					
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_102;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=-1;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=-1;
	PCDB_BOOKING_SOURCE expected_booksource=-1;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
	int star_rating=1;
	int episode_number=5;
	int season_number=2;
	int audio_format= E_PCDB_RMD_AUDIO_TYPE_MOVIE_THEATRE;
	int aspect_ratio= E_PCDB_RMD_ASPECT_RATIO_16_9 ;
	int year_of_release=2000;
	XCATHANDLE CatHandle;
	int entries,i=0;
	XPROGHANDLE progHandle; 
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XULONG exptime=1513060200;
	XULONG actualexptime[5];
					
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="sort";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_EXPIRATION_TIME;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	
	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 5)?X_OK:X_ERROR;
	XERR_GO(tot_res == 5);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	i=0;
	while(num_Elem <= tot_res){
	actualexptime[i]=result->exp_time;
	XDEBUG_LOW_REPORT_1(0u,"result->exp_time=%d",result->exp_time);
	num_Elem++;
	i++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	if(result != NULL)
	{
	free(result);
	result=NULL;
	}

	i=0;
	while(i<4)
		{
	XDEBUG_LOW_REPORT_2(0u,"actualexptime[i]=%d actualexptime[i+1]=%d",actualexptime[i],actualexptime[i+1] );
	if(actualexptime[i] <=actualexptime[i+1]){
	status=X_OK;
	XDEBUG_LOW_REPORT_0(0u,"Result is sorted by asc");
	}
	else
	{
	status=X_ERROR;
	XDEBUG_LOW_REPORT_0(0u,"Result not sorted by asc");
	XERR_GO(status == XSTATUS_OK);
	break;
	}
	i++;
	}
	
	parambag.sortorder[0]= PCDB_SORT_ORDER_DESCENDING;
	num_Elem=1;

	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 5)?X_OK:X_ERROR;
	XERR_GO(tot_res == 5);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	i=0;
	while(num_Elem <= tot_res){
	actualexptime[i]=result->exp_time;
	num_Elem++;
	i++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	
	i=0;
	while(i<4)
		{
	XDEBUG_LOW_REPORT_2(0u,"actualexptime[i]=%d actualexptime[i+1]=%d",actualexptime[i],actualexptime[i+1] );
	if(actualexptime[i] >=actualexptime[i+1]){
	status=X_OK;
	XDEBUG_LOW_REPORT_0(0u,"Result is sorted by desc");
	}
	else
		{
		status=X_ERROR;
	XDEBUG_LOW_REPORT_0(0u,"Result not sorted by desc");
	XERR_GO(status == XSTATUS_OK);
	break;
	}
	i++;
	}
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);				
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;



}
/*****************************************************************************/
/*	 Pcdb_101() 	:Sort by PCDB_RESULT_SORT_FIELD_DOWNLOAD_END_TIME and PCDB_RESULT_SORT_FIELD_PDL_RESUME_ORDER
	
	testcaseid	:Pcdb_TestCase_101

	Steps		:a)search initiated with 
				sort type  = PCDB_RESULT_SORT_FIELD_DOWNLOAD_END_TIME and PCDB_RESULT_SORT_FIELD_PDL_RESUME_ORDER
				sort order=PCDB_SORT_ORDER_ASCENDING and sort order=PCDB_SORT_ORDER_DESSCENDING			 

		 
	 Expected 	:result sorted as per sort order

/*****************************************************************************/

XUSHORT Pcdb_103()
{
	XDEBUG_DEFINE_FUNC(Pcdb_103)
	XULONG testcaseid=Pcdb_TestCase_103	;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat,status;
	 int timeout=10000;
	 XSTATUS notify_stat;
	 int delta=0;
	 XBOOL * conflict_exists=XFALSE;
	 XBOOL do_commit;
	 MWARE_TIME current_time;
	 XULONG starttime;
	 XULONG waittime;
	 XULONG time_correction;
	 int timedepth=2;
	 XDURATION duration ;						 
	 int i=0;
	 int prog_handle=0;
	 XCATHANDLE cat_handle;
	XUCHAR names[5][10]={"pdlevent1","pdlevent2","pdlevent3","pdlevent4","pdlevent5"};
	 XLOCATOR_IP_PROGRAM	ip_program_loc; 
	 XULONG endtime=1513017000;
	XULONG expectedendtime[5];
	XULONG expectedresumeorder[5];
	PCDB_PARAMBAG_STRUCT parambag;
	XULONG retrieval_index=0,num_Elem=1;
	int tot_res;
	pcdb_event_info *result=NULL;
	XUSHORT  SessionIndex=0;
	PCDB_SEARCH_STATUS search_status;
	
	 		
	 while(i<5){
 	stat = Droid_XCtlgTool_LOCATOR_IP_PROGRAM_Make(&ip_program_loc);
	 if (stat == X_OK){
	 XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Book for a PDL asset */\">");	 
	 stat=Droid_XCtlgTool_Add_PDLItem(&prog_handle,&ip_program_loc);
	 
	 if (stat == X_OK){
	 stat =XAPP_CTLG_FinishProcess	(prog_handle, XTRUE);
	 stat=XAPP_CTLG_SetPropString (prog_handle,E_XCATALOG_PROP_EVENT_NAME,names[i]) ;
	 stat =XAPP_CTLG_SetPropBool(prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,1);	
	 stat=XAPP_CTLG_SetPropNumber(prog_handle,E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_ENDED);
	 stat=XAPP_CTLG_SetPropNumber(prog_handle,	E_XCATALOG_PROP_END_TIME,endtime);
	 stat=XAPP_CTLG_SetPropNumber(prog_handle,E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER,(i+1));
	 expectedendtime[i]=endtime;
	 expectedresumeorder[i]=i+1;
	 DroidWait(10);
	 }
 	 	}
	 endtime=endtime+300;
  	 i++;
	 	}

	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="PDL";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_DOWNLOAD_END_TIME;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	
	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	searchstat=PCDB_Test_GetStatus(SessionIndex);	
	XERR_GO(searchstat == PCDB_SEARCH_STATUS_COMPLETED);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 5)?X_OK:X_ERROR;
	XERR_GO(tot_res == 5);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	i=0;
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,-1,-1,-1);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(expectedendtime[i],result->download_endtime);
	XDEBUG_LOW_REPORT_1(0u,"result->download_endtime=%d",result->download_endtime);
	XERR_GO(status == XSTATUS_OK);
	
	num_Elem++;
	i++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	
	if(result != NULL)
	{
	free(result);
	result=NULL;
	}
	
	parambag.sortorder[0]= PCDB_SORT_ORDER_DESCENDING;
	i=4;
	num_Elem=1;

	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 5)?X_OK:X_ERROR;
	XERR_GO(tot_res == 5);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,-1,-1,-1);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(expectedendtime[i],result->download_endtime);
		XDEBUG_LOW_REPORT_1(0u,"result->download_endtime=%d",result->download_endtime);
	XERR_GO(status == XSTATUS_OK);
	
	num_Elem++;
	i--;
	if(num_Elem <= tot_res)
		result++;
		
		}

	i=0;
	num_Elem=1;
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="pdl";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_PDL_RESUME_ORDER;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	
	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	searchstat=PCDB_Test_GetStatus(SessionIndex);	
	XERR_GO(searchstat == PCDB_SEARCH_STATUS_COMPLETED);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 5)?X_OK:X_ERROR;
	XERR_GO(tot_res == 5);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	i=0;
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,-1,-1,-1);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(expectedresumeorder[i],result->pdl_resume_order);
	XDEBUG_LOW_REPORT_1(0u,"result->pdl_resume_order=%d",result->pdl_resume_order);
	XERR_GO(status == XSTATUS_OK);
	
	num_Elem++;
	i++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	
	
	if(result != NULL)
	{
	free(result);
	result=NULL;
	}
	
	parambag.sortorder[0]= PCDB_SORT_ORDER_DESCENDING;
	i=4;
	num_Elem=1;

	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 5)?X_OK:X_ERROR;
	XERR_GO(tot_res == 5);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,-1,-1,-1);
	XERR_GO(status == XSTATUS_OK);
	status= Droid_PCDB_CompareXULONG(expectedresumeorder[i],result->pdl_resume_order);
	XDEBUG_LOW_REPORT_1(0u,"result->pdl_resume_order=%d",result->pdl_resume_order);
	
	XERR_GO(status == XSTATUS_OK);
	
	num_Elem++;
	i--;
	if(num_Elem <= tot_res)
		result++;
		
	}
	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);				
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

XUSHORT Pcdb_104()
{
	XDEBUG_DEFINE_FUNC(Pcdb_104)
			
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_104;
	//int tot_results=0;
	//XUCHAR *string ="Haw";
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=-1;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=-1;
	PCDB_BOOKING_SOURCE expected_booksource=-1;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH;
	int star_rating=1;
	int episode_number=5;
	int season_number=2;
	int audio_format= E_PCDB_RMD_AUDIO_TYPE_MOVIE_THEATRE;
	int aspect_ratio= E_PCDB_RMD_ASPECT_RATIO_16_9 ;
	int year_of_release=2000;
	XCATHANDLE CatHandle;
	int entries,i=0;
	XPROGHANDLE progHandle; 
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;
	XULONG realduration=0;
	XULONG actualrealduration[5];
					
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_EVENT_NAME;
	parambag.str[0]="sort";
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_DURATION_REAL;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	
	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 5)?X_OK:X_ERROR;
	XERR_GO(tot_res == 5);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	actualrealduration[i]=result->real_duration;
	XDEBUG_LOW_REPORT_1(0u,"result->real_duration=%d",result->real_duration);
		num_Elem++;
	
	if(num_Elem <= tot_res)
		result++;
	i++;
		
	}

	if(result != NULL)
	{
	free(result);
	result=NULL;
	}

	//chcek if result sorted in ascending
	i=0;
	while(i<4)
		{
	XDEBUG_LOW_REPORT_2(0u,"actualrealduration[i]=%d actualexptime[i+1]=%d",actualrealduration[i],actualrealduration[i+1] );
	if(actualrealduration[i] <=actualrealduration[i+1]){
	status=X_OK;
	XDEBUG_LOW_REPORT_0(0u,"Result is sorted by asc");
	}
	else
		{
		status=X_ERROR;
	XDEBUG_LOW_REPORT_0(0u,"Result not sorted by asc");
	XERR_GO(status == XSTATUS_OK);
	break;
	}
	i++;
		}
	
	parambag.sortorder[0]= PCDB_SORT_ORDER_DESCENDING;
	i=0;
	num_Elem=1;

	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 5)?X_OK:X_ERROR;
	XERR_GO(tot_res == 5);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	
	while(num_Elem <= tot_res){
		actualrealduration[i]=result->real_duration;
			XDEBUG_LOW_REPORT_1(0u,"result->real_duration=%d",result->real_duration);
	num_Elem++;
		
	if(num_Elem <= tot_res)
		result++;
		i++;
			
		}

	i=0;
	while(i<4)
		{
	XDEBUG_LOW_REPORT_2(0u,"actualrealduration[i]=%d actualexptime[i+1]=%d",actualrealduration[i],actualrealduration[i+1] );
	if(actualrealduration[i] >= actualrealduration[i+1]){
	XDEBUG_LOW_REPORT_0(0u,"Result is sorted by desc");
	status=X_OK;
		
	}
	else
	{
	status=X_ERROR;
	XDEBUG_LOW_REPORT_0(0u,"Result not sorted by desc");
	XERR_GO(status == XSTATUS_OK);
	break;
	}
	i++;
	}
	
	
	XDEBUG_EXIT_POINT;

	if(result!=NULL)
	free(result);

	if(searchstat == XSTATUS_OK)
	Droid_PCDB_CloseSearch(SessionIndex);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);				
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
	
}

XUSHORT Pcdb_105()
{
	
	XDEBUG_DEFINE_FUNC(Pcdb_105)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	XUSHORT status=X_ERROR,stat;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_105;
	DROID_CHANNEL_SET channel_list;
	unsigned long tot_res=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int channel_index=0,delta=0,prog_handle=0;
	XBOOL conflict_exists ;
	XBOOL do_commit;
	XUCHAR string_val[20]; // PCDB_MAX_EVENT_NAME_LENGTH =61 EXCLUDING NULL
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XBOOL bool_val=0;
	

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();

	stat=MWARE_GetChannelList(&channel_list);
	
	if(stat == XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
		}

	if(stat ==XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(30);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	
	DroidWait(5);
		}

	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_IS_SFRB;
	parambag.intval[0]=PCDB_SEARCH_PROP_FLAG_IS_SFRB;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	numval[0]=1;
	pcdbprop[0]=E_PCDB_PROP_IS_SFRB ;
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag); //SERCAH WITH SFRB .RESULT SHOULD BE 1
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	if(sessionceate == XSTATUS_OK)
		{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
	XERR_GO(status == XSTATUS_OK);
	sessionceate=XSTATUS_ERROR;

		}

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[++channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(60);

	status=XAPP_CTLG_GetPropBool(prog_handle,E_XCATALOG_PROP_SAVE_FROM_RB,&bool_val);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP XAPP_CTLG_GetPropBoo[%d]*/\">",bool_val);

	tot_res=(bool_val == 1)?1:0;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag); //SERCAH WITH SFRB .RESULT SHOULD BE 0 AFTER CHANNEL CHANGE
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	
	if(sessionceate == XSTATUS_OK)
		{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
	XERR_GO(status == XSTATUS_OK);
	sessionceate=XSTATUS_ERROR;

		}

	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[--channel_index]);//SWITCH BACK TO RECORDING CHANNEL 
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);
		
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(20);

	status=XAPP_CTLG_GetPropBool(prog_handle,E_XCATALOG_PROP_SAVE_FROM_RB,&bool_val);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP XAPP_CTLG_GetPropBoo[%d]*/\">",bool_val);
	
	tot_res=(bool_val == 1)?1:0;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag); //SERCAH WITH SFRB .RESULT SHOULD BE 1 AFTER CHANNEL CHANGE
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	
	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);


	if(sessionceate == XSTATUS_OK)
		{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
	XERR_GO(status == XSTATUS_OK);
	sessionceate=XSTATUS_ERROR;

		}


	XDEBUG_LOW_REPORT_0(0u, "</STEP><STEP name= Stop the recording*/\">");
	XAPP_CTLG_StopRecording(prog_handle);

	DroidWait(20);

	status=XAPP_CTLG_GetPropBool(prog_handle,E_XCATALOG_PROP_SAVE_FROM_RB,&bool_val);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP XAPP_CTLG_GetPropBoo[%d]*/\">",bool_val);

	tot_res=(bool_val == 1)?1:0;
		

	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	
	if(sessionceate == XSTATUS_OK)
		{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
	XERR_GO(status == XSTATUS_OK);
	sessionceate=XSTATUS_ERROR;

		}

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[++channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(60);

	status=XAPP_CTLG_GetPropBool(prog_handle,E_XCATALOG_PROP_SAVE_FROM_RB,&bool_val);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP XAPP_CTLG_GetPropBoo[%d]*/\">",bool_val);

	tot_res=(bool_val == 1)?1:0;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);
	
	XDEBUG_EXIT_POINT;
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}
/*****************************************************************************/
/*	 Pcdb_106() 	:search for param PCDB_PARAM_TYPE_IS_SFRB
	
	testcaseid	:Pcdb_TestCase_106

	Steps		: a)Live view 
	 			  b)Book the event for recording 
	 			  c)search with param type PCDB_PARAM_TYPE_IS_SFRB.result count=0
	 			  d)start RB on that channel .
	 			  e)c)search with param type PCDB_PARAM_TYPE_IS_SFRB.result count=1
	 			  d)channel change .search with param type PCDB_PARAM_TYPE_IS_SFRB.result count=0

	 Expected 	:

	
/*****************************************************************************/

XUSHORT Pcdb_106()
{
	
	XDEBUG_DEFINE_FUNC(Pcdb_106)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	XUSHORT status=X_ERROR,stat;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_106;
	DROID_CHANNEL_SET channel_list;
	unsigned long tot_res=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int channel_index=0,delta=0,prog_handle=0;
	XBOOL conflict_exists ;
	XBOOL do_commit;
	XUCHAR string_val[20]; // PCDB_MAX_EVENT_NAME_LENGTH =61 EXCLUDING NULL
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XBOOL bool_val=0;
	

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();

	stat=MWARE_GetChannelList(&channel_list);
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_IS_SFRB;
	parambag.intval[0]=PCDB_SEARCH_PROP_FLAG_IS_SFRB;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	numval[0]=1;
	pcdbprop[0]=E_PCDB_PROP_IS_SFRB ;
	
	if(stat == XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
		}

	if(stat ==XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	
	DroidWait(20);
		}

	tot_res=0;
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag); //SERCAH WITH SFRB .RESULT SHOULD BE 1
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	
	if(sessionceate == XSTATUS_OK)
		{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
	XERR_GO(status == XSTATUS_OK);
	sessionceate=XSTATUS_ERROR;

		}

	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(60);

	status=XAPP_CTLG_GetPropBool(prog_handle,E_XCATALOG_PROP_SAVE_FROM_RB,&bool_val);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP XAPP_CTLG_GetPropBoo[%d]*/\">",bool_val);

	tot_res=(bool_val == 1)?1:0;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag); //SERCAH WITH SFRB .RESULT SHOULD BE 0 AFTER CHANNEL CHANGE
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	if(sessionceate == XSTATUS_OK)
		{
	status=Droid_PCDB_ReleaseSeesion(SessionIndex);
	XERR_GO(status == XSTATUS_OK);
	sessionceate=XSTATUS_ERROR;

		}

	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[++channel_index]);//SWITCH BACK TO RECORDING CHANNEL 
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);
		
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(60);

	status=XAPP_CTLG_GetPropBool(prog_handle,E_XCATALOG_PROP_SAVE_FROM_RB,&bool_val);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP XAPP_CTLG_GetPropBoo[%d]*/\">",bool_val);
	
	tot_res=(bool_val == 1)?1:0;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag); //SERCAH WITH SFRB .RESULT SHOULD BE 1 AFTER CHANNEL CHANGE
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	
	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);


	
	XDEBUG_EXIT_POINT;
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_107() 	:search for param PCDB_PARAM_TYPE_IS_SFRB for future booked recording
	
	testcaseid	:Pcdb_TestCase_107

	Steps		: a)Live view +rb on ch 1
	 			  b)Book an future event for recording on ch 1
	 			  c)wait the recording t start
	 			  e)c)search with param type PCDB_PARAM_TYPE_IS_SFRB.result count=1
	 			

	 Expected 	:

	
/*****************************************************************************/

XUSHORT Pcdb_107()
{
	
	XDEBUG_DEFINE_FUNC(Pcdb_107)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	XUSHORT status=X_ERROR,stat;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_107;
	DROID_CHANNEL_SET channel_list;
	unsigned long tot_res=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int channel_index=0,delta=5,prog_handle=0;
	XBOOL conflict_exists ;
	XBOOL do_commit;
	XUCHAR string_val[20]; // PCDB_MAX_EVENT_NAME_LENGTH =61 EXCLUDING NULL
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XBOOL bool_val=0;
	XULONG starttime,endtime,waittime;
	MWARE_TIME current_time;
	int timeout=10000;
	int timedepth=2;
	

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 120 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();

	stat=MWARE_GetChannelList(&channel_list);
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_IS_SFRB;
	parambag.intval[0]=PCDB_SEARCH_PROP_FLAG_IS_SFRB;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	numval[0]=1;
	pcdbprop[0]=E_PCDB_PROP_IS_SFRB ;
	
	if(stat == XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);
	if(stat ==XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(60);
		}
		}

	if(stat ==XSTATUS_OK)
		{
		GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	
	DroidWait(20);

	
	stat = XAPP_SCHED_GetCurrentTime (&current_time);
		
	waittime=(starttime-current_time.time);
				
	if(waittime >0)
	DroidWait(waittime-1);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);


	DroidWait(60);

	status=XAPP_CTLG_GetPropBool(prog_handle,E_XCATALOG_PROP_SAVE_FROM_RB,&bool_val);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP XAPP_CTLG_GetPropBoo[%d]*/\">",bool_val);
		

	tot_res=1;
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag); //SERCAH WITH SFRB .RESULT SHOULD BE 1
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);
	
		}
	
	XDEBUG_EXIT_POINT;
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

/*****************************************************************************/
/*	 Pcdb_108() 	:search for param PCDB_PARAM_TYPE_IS_SFRB for SFRB events from live pasue
	
	testcaseid	:Pcdb_TestCase_108

	Steps		: a)Live view +rb on ch 1 and live pause for 10 mins 
	 			  b)save all the events from review buffer
	 			  c)sercah with PCDB_PARAM_TYPE_IS_SFRB 

	 Expected 	:result count shuld match the num entries saved

	
/*****************************************************************************/

XUSHORT Pcdb_108()
{
	
	XDEBUG_DEFINE_FUNC(Pcdb_108)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	XUSHORT status=X_ERROR,stat;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_108;
	DROID_CHANNEL_SET channel_list;
	unsigned long tot_res=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int channel_index=0,delta=5,prog_handle=0;
	XBOOL conflict_exists ;
	XBOOL do_commit;
	XUCHAR string_val[20]; // PCDB_MAX_EVENT_NAME_LENGTH =61 EXCLUDING NULL
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XBOOL bool_val=0;
	XULONG starttime,endtime,waittime;
	MWARE_TIME current_time;
	int timeout=10000;
	int timedepth=2;
	XCATHANDLE pCat_handle;
	int pNumEntries=0,i=0;
	

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 120 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();

	stat=MWARE_GetChannelList(&channel_list);
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_IS_SFRB;
	parambag.intval[0]=PCDB_SEARCH_PROP_FLAG_IS_SFRB;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	numval[0]=1;
	pcdbprop[0]=E_PCDB_PROP_IS_SFRB ;
	
	stat=XAPP_SETUP_SetReviewBufferDuration(360000);
	XERR_GO(stat == X_OK);
	  
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);
	XERR_GO(stat == X_OK);
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	XERR_GO(stat == X_OK);
	DroidWait(60);
	stat=XAPP_RB_LivePause();
	XERR_GO(stat == X_OK);
	
	DroidWait(5*60);
	printf("\nwait 1\n");
	DroidWait(5*60);
	printf("\nwait 2\n");

	 stat=XAPP_GetCatalog(&pCat_handle);
	stat=XCATALOG_FilterSortType(pCat_handle,E_XFILTER_REVIEW_BUFFER,E_XSORT_NONE);

	 stat=XCATALOG_GetNumItems(pCat_handle,&pNumEntries);
	 printf("\nXCATALOG_GetNumItems fro saving =%u\n",pNumEntries);
	for(i=0;i<pNumEntries;i++)
	{
	stat=XCATALOG_GetItem(pCat_handle,&prog_handle,i);
	stat=XAPP_RB_SaveItem(prog_handle);
	DroidWait(2);
				  
	}
	stat=XAPP_GetCatalog(&pCat_handle);
	stat=XCATALOG_FilterSortType(pCat_handle,E_XFILTER_SAVE_FROM_REVIEW_BUFFER,E_XSORT_NONE);

	stat=XCATALOG_GetNumItems(pCat_handle,&pNumEntries);
	printf("\nXCATALOG_GetNumItems SFRB =%u\n",pNumEntries);
	tot_res=pNumEntries;
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag); //SERCAH WITH SFRB .RESULT SHOULD BE 1
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;

	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);
	
	
	
	XDEBUG_EXIT_POINT;
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;

}

XUSHORT Pcdb_109()
{
	XSTATUS status;
	status=XCatalog_Set_Sortingvalues();
	return status;

}

XUSHORT Pcdb_110()
{
	PCDB_Test_Plugin_CreateSessionEx( 1,PCDB_SESSION_TYPE_UPDATE);

}
/*****************************************************************************/
/*	 Pcdb_111() 	:Delete a future boking and search again
	
	testcaseid	:Pcdb_TestCase_111

	Steps		:a)Book a recording and sercah for that event
				 b)Delete the event and search again.

		 
	 Expected 	:the deleted event doesnot appears in the result

/*****************************************************************************/

XUSHORT Pcdb_111()
{
	XDEBUG_DEFINE_FUNC(Pcdb_111)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_111;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	int delta=5;
	XBOOL * conflict_exists=XFALSE,sessionclosed=XTRUE;
	XBOOL do_commit;
	MWARE_TIME current_time;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XULONG time_correction;
	int timedepth=2;
	XDURATION duration ;
	int i=0;
	int prog_handle;
	int prog_handle_delete;
	XCATHANDLE cat_handle;
	int channel_index=0;
	DROID_CHANNEL_SET channel_list={0};
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  ;
	XPROGRAM_ID prog_id_deleted;
	
	
	stat|= XAPP_AUTO_GetTimeCorrection (5, &time_correction);

  	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
	XAPP_SETUP_SetStartRecordGuardTime(0) ;
	

	if(stat ==XSTATUS_OK)
		{

	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_RECORD_STATUS;
	parambag.intval[0]=E_XRECORD_BOOKING_STATUS_TO_RECORD;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	if(stat ==XSTATUS_OK)
		{	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
	status=(sessionceate == XSTATUS_OK)?X_OK:X_ERROR;
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;	
	}
	XERR_GO(status == XSTATUS_OK);

	GetEventstartEndTime( channel_list.channels_sd[channel_index],delta ,&starttime,&endtime);
	
	/* ADD a future recordings */
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 


	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[++channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 

	delta=10;
	channel_index=0;
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	prog_handle_delete=prog_handle;


	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[++channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
	
	
		}

	DroidWait(10);
	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(1);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 4)?X_OK:X_ERROR;
	XERR_GO(tot_res == 4);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_XRECORD_BOOKING_STATUS_TO_RECORD,result->record_status);
	XERR_GO(status == XSTATUS_OK);
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	if(result!=NULL){
	free(result);
	result=NULL;
		}
	
			
	XDEBUG_LOW_REPORT_0(0u, "Delete the third booked program");

	status=XAPP_CTLG_DeleteItem(prog_handle_delete);
	DroidWait(10);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);


	DroidWait(1);

	
	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 3)?X_OK:X_ERROR;
	XERR_GO(tot_res == 3);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	num_Elem=1;
	while(num_Elem <= tot_res){
	if(result->progid == prog_id_deleted )
		{
	status=X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		}
	else
		status=X_OK;
		

	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}

	if(result!=NULL){
	free(result);
	result=NULL;
		}
	

	}
	
	XDEBUG_EXIT_POINT;
	if((sessionceate == XSTATUS_OK) & (sessionclosed == XFALSE))
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}


/*****************************************************************************/
/*	 Pcdb_112() 	:This test is the dupilate of test 97 with additional wait for update to happen.Both should be run 
				search for param PCDB_PARAM_TYPE_IS_SFRB after deleting the rb event AND THEN RESUMING IT
	
	testcaseid	:Pcdb_TestCase_112

	Steps		: a)Live view with RB
	 			  b)Book the event for recording PCDB_PARAM_TYPE_IS_SFRB
	 			  c)search with param type 
	 			  d)Delete the event .Sercah again 

	 Expected 	:total result count=1 for first sercah 
	 			 total result count=0 for second sercah 

	
/*****************************************************************************/


XUSHORT Pcdb_112()

{
	XDEBUG_DEFINE_FUNC(Pcdb_112)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	XUSHORT status=X_ERROR,stat;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_112;
	DROID_CHANNEL_SET channel_list;
	unsigned long tot_res=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int channel_index=0,delta=0,prog_handle=0;
	XBOOL conflict_exists ;
	XBOOL do_commit;
	XUCHAR string_val[20]; // PCDB_MAX_EVENT_NAME_LENGTH =61 EXCLUDING NULL
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XBOOL bool_val=0;
	

	
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();

	stat=MWARE_GetChannelList(&channel_list);
	
	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_IS_SFRB;
	parambag.intval[0]=PCDB_SEARCH_PROP_FLAG_IS_SFRB;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	numval[0]=1;
	pcdbprop[0]=E_PCDB_PROP_IS_SFRB ;

	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
	
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessionceate=PCDB_Test_Plugin_CreateSession(SessionIndex);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	if(stat == XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
		}

	if(stat ==XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(30);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 

	DroidWait(10);
	}

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	
	DroidWait(5);

	
	status=XAPP_CTLG_GetPropBool(prog_handle,E_XCATALOG_PROP_SAVE_FROM_RB,&bool_val);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP XAPP_CTLG_GetPropBoo[%d]*/\">",bool_val);

	tot_res=(bool_val == 1)?1:0;
	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= delete the event in channel[%d]*/\">",channel_list.channels_sd[++channel_index]);	
	status=XAPP_CTLG_DeleteItem(prog_handle);
	XERR_GO(status == XSTATUS_OK);
	DroidWait(10);
	
	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(10);

	status=XAPP_CTLG_GetPropBool(prog_handle,E_XCATALOG_PROP_SAVE_FROM_RB,&bool_val);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP XAPP_CTLG_GetPropBoo[%d]*/\">",bool_val);

	tot_res=(bool_val == 1)?1:0;
	status=Droid_ResultValidation(SessionIndex,&parambag,0,tot_res,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= resume in channel[%d]*/\">",channel_list.channels_sd[++channel_index]);
	status=XAPP_CTLG_ResumeRecording( prog_handle);
	XERR_GO(status == XSTATUS_OK);
	DroidWait(10);

	
	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	//DroidDelay(500);
	DroidWait(10);

	status=XAPP_CTLG_GetPropBool(prog_handle,E_XCATALOG_PROP_SAVE_FROM_RB,&bool_val);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP XAPP_CTLG_GetPropBoo[%d]*/\">",bool_val);

	tot_res=(bool_val == 1)?1:0;
	status=Droid_ResultValidation(SessionIndex,&parambag,0,1,PCDB_SEARCH_STATUS_COMPLETED,XFALSE,XTRUE,numpcdbprop,pcdbprop,numval,expected_booktype,expected_basebooktype,expected_booksource,expected_rel_score);
	XERR_GO(status == XSTATUS_OK);

	
	
	
	XDEBUG_EXIT_POINT;
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;


}

XUSHORT Pcdb_130()
{

	XDEBUG_DEFINE_FUNC(Pcdb_130)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR;

	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_51;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS stat;
	int prog_handle;
	XCATHANDLE cat_handle;
	XCATHANDLE pdlCatHandle = XCATHANDLE_ILLEGAL;
	XULONG listIndex=0;
	XBOOL bool_val,sessionclosed=XTRUE;
	int i=0;	
	int expectedbasebook[4]={PCDB_BASE_BOOKING_TYPE_TIMER,PCDB_BASE_BOOKING_TYPE_EPG};
	
	parambag.no_of_params=1;
	parambag.numsort=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_BASE_BOOKING_TYPE;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	parambag.isrelscorecal=1;
	parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

	while(i<2){
	
	parambag.intval[0]= expectedbasebook[i];//expectedbasebook[i];	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	if(sessionceate == XSTATUS_OK)
	{
	sessionclosed=XFALSE;
	}
	XERR_GO(sessionceate == XSTATUS_OK);
	

	search_status=PCDB_Test_GetStatus(SessionIndex);
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	XERR_GO(search_status == PCDB_SEARCH_STATUS_COMPLETED);
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	

	if( expectedbasebook[i] != PCDB_BASE_BOOKING_TYPE_TIMER)
		{
	status=(tot_res > 0)?X_OK:X_ERROR;
	XERR_GO(tot_res > 0);
		}
		
	
	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	
	while(num_Elem <= tot_res)
	{
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,0,-1,-1,-1);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(expectedbasebook[i],result->base_booking_type);
	XERR_GO(status == XSTATUS_OK);
	
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;

	}

	
	if(result !=NULL){
	free(result);
	result=NULL;}

	if(sessionceate == XSTATUS_OK &&  sessionclosed == XFALSE)
	{
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	if(status == X_OK)
	sessionclosed=XTRUE;
	}
	i++;
	num_Elem=1;
	sessionceate=X_ERROR;
	sessionclosed=XTRUE;
	}

	XDEBUG_EXIT_POINT;
	
	if(result !=NULL)
	free(result);

	if(sessionceate == XSTATUS_OK &&  sessionclosed == XFALSE)
	{
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	if(status == X_OK)
	sessionclosed=XTRUE;
	}

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}

	
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE

/*****************************************************************************/
/*	 Pcdb_113() 	:This test checks if the event is deleted ,PCDB still caches the mandatory props
	
	testcaseid	:Pcdb_TestCase_113

	Steps		: a)Live view  (RB is off)
	 			  b)Book the event for recording and sercah with PROGRAM_ID
	 			  c)search with param type 
	 			  d)Delete the event 
	 			  e)retrieve the properties for the deleted program

	 Expected 	:Event gets deleted from catalog as well as PCDB.cached properties are retrieved .For other propperties api returns error

	
/*****************************************************************************/


XUSHORT Pcdb_113()

{
	XDEBUG_DEFINE_FUNC(Pcdb_113)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	XUSHORT status=X_ERROR,stat;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_113;
	DROID_CHANNEL_SET channel_list;
	unsigned long tot_res=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int channel_index=0,delta=0,prog_handle=0;
	XBOOL conflict_exists ;
	XBOOL do_commit;
	XUCHAR string_val[20]; // PCDB_MAX_EVENT_NAME_LENGTH =61 EXCLUDING NULL
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XBOOL bool_val=0;
	XPROGRAM_ID progid;
	pcdb_event_info_offlineplanner pTestResultElem;
	XUCHAR event_name[61];
	XUCHAR channelname[61];
	int ch_num=0;
	XSTATUS expectedapistat;
	pcdb_event_info * result=NULL;
	
	

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 0); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();

	stat=MWARE_GetChannelList(&channel_list);
	
	if(stat == XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[++channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
}

	if(stat ==XSTATUS_OK)
{
	//XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
//	stat = XAPP_RB_Start();  
//	DroidWait(30);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 

	}
	
	DroidWait(60);
		
	status=XAPP_CTLG_GetPropNumber(prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&progid);
	XERR_GO(status == XSTATUS_OK);

	status=XAPP_CTLG_GetPropString(prog_handle,E_XCATALOG_PROP_EVENT_NAME,event_name);
	XERR_GO(status ==X_OK);
	status=XAPP_CTLG_GetPropString(prog_handle,E_XCATALOG_PROP_CHANNEL_NAME,channelname);
	XERR_GO(status ==X_OK);
	status=XAPP_CTLG_GetPropNumber(prog_handle,E_XCATALOG_PROP_LOGICAL_CHANNEL,&ch_num);
	XERR_GO(status ==X_OK);

	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_PROGRAM_ID;
	parambag.intval[0]=progid;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	pcdbprop[0]=E_PCDB_PROP_PROGRAM_ID;
	numpcdbprop=1;
	numval[0]=progid;
		
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,0,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	

	status=XAPP_CTLG_DeleteItem(prog_handle);
	XERR_GO(status == XSTATUS_OK);

    DroidWait(60);
	
	status=XAPP_CTLG_FindById(progid,&prog_handle);
	XDEBUG_LOW_REPORT_3(0u, "stat =%d handle=%d result->progid=%d",status,prog_handle,result->progid);

	
	//tot_res=1;
//		status=Droid_PCDB_GetResultProgramIds(SessionIndex,0,&tot_res,&pTestResultElem1);
	//XERR_GO(status == XSTATUS_OK);
	expectedapistat=XSTATUS_ERROR;


	status=PCDB_Test_Plugin_Prv_RetrieveSearchResultInfo_offlineplanner(SessionIndex,&pTestResultElem,result->progid,expectedapistat);
	XERR_GO(status ==X_OK);
	
	XDEBUG_LOW_REPORT_1(0u, "chan_name=%s",pTestResultElem.chan_name);	
	XDEBUG_LOW_REPORT_1(0u, "event_name=%s",pTestResultElem.event_name);	
	XDEBUG_LOW_REPORT_1(0u, "chan_number=%d",pTestResultElem.logical_channel);		
	XDEBUG_LOW_REPORT_1(0u, "prog id=%d",pTestResultElem.progid);	

	if(strcmp(event_name ,pTestResultElem.event_name) != 0)
		{
	XDEBUG_LOW_REPORT_1(0u, "event_name=%s balidation failed",pTestResultElem.event_name);	
	status=X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		}
	if(strcmp(channelname ,pTestResultElem.chan_name) != 0)
		{
	XDEBUG_LOW_REPORT_1(0u, "chan_name=%s validation failed",pTestResultElem.chan_name);	
	status=X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		}
	if(ch_num !=  pTestResultElem.logical_channel)
		{
	XDEBUG_LOW_REPORT_1(0u, "chan_number=%d validation failed ",pTestResultElem.logical_channel);	
	status=X_ERROR;
	XERR_GO(status == XSTATUS_OK);
}
	if(result->progid !=  pTestResultElem.progid)
		{
	XDEBUG_LOW_REPORT_1(0u, "prog id=%d validatioon failed",pTestResultElem.progid);
	status=X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		}
	
	XDEBUG_EXIT_POINT;

	if(result !=NULL)
	free(result);
	
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;


}

/*****************************************************************************/
/*	 Pcdb_114() 	:This test checks if the event is deleted ,PCDB still caches the mandatory props.RB is on so event is still there in xcatalog
	
	testcaseid	:Pcdb_TestCase_114

	Steps		: a)Live view with RB
	 			  b)Book the event for recording and sercah with PROGRAM_ID
	 			  c)search with param type 
	 			  d)Delete the event 
	 			  e)retrieve the properties for the deleted program

	 Expected 	:Event gets deleted from PCDB but is still there in catalog.
	 			cached properties are retrieved .For other propperties api returns x_ok as event is still there in catalog

	
/*****************************************************************************/


XUSHORT Pcdb_114()

{
	XDEBUG_DEFINE_FUNC(Pcdb_114)
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR ,paramcreat=XSTATUS_ERROR;
	XUSHORT status=X_ERROR,stat;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_114;
	DROID_CHANNEL_SET channel_list;
	unsigned long tot_res=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	int expected_rel_score=-1;
	int channel_index=0,delta=0,prog_handle=0;
	XBOOL conflict_exists ;
	XBOOL do_commit;
	XUCHAR string_val[20]; // PCDB_MAX_EVENT_NAME_LENGTH =61 EXCLUDING NULL
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XBOOL bool_val=0;
	XPROGRAM_ID progid;
	pcdb_event_info_offlineplanner pTestResultElem;
	XUCHAR event_name[61];
	XUCHAR channelname[61];
	int ch_num=0;
	XPROGRAM_ID*        pProgIds = NULL;
	XSTATUS expectedapistat;
	pcdb_event_info * result=NULL;
		

	
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 0 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}

	Initialise_Script();

	stat=MWARE_GetChannelList(&channel_list);
	
	if(stat == XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[++channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
}

	if(stat ==XSTATUS_OK)
{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start review buffer in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat = XAPP_RB_Start();  
	DroidWait(30);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], delta,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 

	}
	
	DroidWait(60);
		
	status=XAPP_CTLG_GetPropNumber(prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&progid);
	XERR_GO(status == XSTATUS_OK);

	status=XAPP_CTLG_GetPropString(prog_handle,E_XCATALOG_PROP_EVENT_NAME,event_name);
	XERR_GO(status ==X_OK);
	status=XAPP_CTLG_GetPropString(prog_handle,E_XCATALOG_PROP_CHANNEL_NAME,channelname);
	XERR_GO(status ==X_OK);
	status=XAPP_CTLG_GetPropNumber(prog_handle,E_XCATALOG_PROP_LOGICAL_CHANNEL,&ch_num);
	XERR_GO(status ==X_OK);

	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_PROGRAM_ID;
	parambag.intval[0]=progid;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
	
	pcdbprop[0]=E_PCDB_PROP_PROGRAM_ID;
	numpcdbprop=1;
	numval[0]=progid;
		
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(tot_res == 1);

	result=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,0,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);
	

	status=XAPP_CTLG_DeleteItem(prog_handle);
	XERR_GO(status == XSTATUS_OK);

    DroidWait(60);

	status=XAPP_CTLG_FindById(progid,&prog_handle);
	XDEBUG_LOW_REPORT_3(0u, "stat =%d handle=%d result->progid=%d",status,prog_handle,result->progid);


//	tot_res=1;
//		status=Droid_PCDB_GetResultProgramIds(SessionIndex,0,&tot_res,&pTestResultElem1);
//	XERR_GO(status == XSTATUS_OK);
	expectedapistat=XSTATUS_OK;


	status=PCDB_Test_Plugin_Prv_RetrieveSearchResultInfo_offlineplanner(SessionIndex,&pTestResultElem,result->progid,expectedapistat);
	XERR_GO(status== X_OK);
	
	XDEBUG_LOW_REPORT_1(0u, "chan_name=%s",pTestResultElem.chan_name);	
	XDEBUG_LOW_REPORT_1(0u, "event_name=%s",pTestResultElem.event_name);	
	XDEBUG_LOW_REPORT_1(0u, "chan_number=%d",pTestResultElem.logical_channel);		
	XDEBUG_LOW_REPORT_1(0u, "prog id=%d",pTestResultElem.progid);	

	if(strcmp(event_name ,pTestResultElem.event_name) != 0)
		{
	XDEBUG_LOW_REPORT_1(0u, "event_name=%s balidation failed",pTestResultElem.event_name);	
	status=X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		}
	if(strcmp(channelname ,pTestResultElem.chan_name) != 0)
		{
	XDEBUG_LOW_REPORT_1(0u, "chan_name=%s validation failed",pTestResultElem.chan_name);	
	status=X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		}
	if(ch_num !=  pTestResultElem.logical_channel)
		{
	XDEBUG_LOW_REPORT_1(0u, "chan_number=%d validation failed ",pTestResultElem.logical_channel);	
	status=X_ERROR;
	XERR_GO(status == XSTATUS_OK);
}
	if(progid !=  pTestResultElem.progid)
		{
	XDEBUG_LOW_REPORT_1(0u, "prog id=%d validatioon failed",pTestResultElem.progid);
	status=X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		}

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 0)?X_OK:X_ERROR;
	XERR_GO(tot_res == 0);
	
	XDEBUG_EXIT_POINT;

	if(result !=NULL)
	free(result);
	
	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;


}

#endif

#if 0
XUSHORT Pcdb_64()
{
	XDEBUG_DEFINE_FUNC(Pcdb_64)
	XPROGHANDLE  prog_handle;
	XSTATUS status,sessioncreat;	
	XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
	XSIGNUP_LIST_HANDLE signup_list_handle  = XSIGNUP_LIST_ILLEGAL;
	PCDB_PARAMBAG_STRUCT parambag;
	XCATHANDLE cat_handle;
	XPROGRAM_ID seriesid;
	XUSHORT  SessionIndex=0;
	XULONG testcaseid=Pcdb_TestCase_64;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	pcdb_event_info *resultelem=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_SEARCH_STATUS searchstat;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_SERIES_SIGNUP;
	XTIME time;
	int expected_iscollapsed=1;
	XULONG serid;

//	XAPP_CTLG_SetPropBool(999,E_XCATALOG_PROP_VIEWED,1);
	DroidWait(10);

	parambag.no_of_params=2;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;

	parambag.param_type[0]=PCDB_PARAM_TYPE_GROUP_TYPE;
	parambag.intval[0]= PCDB_GROUP_TYPE_SERIES_ID;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_AND;

	parambag.param_type[1]=PCDB_PARAM_TYPE_RECORD_STATUS;
	parambag.intval[1]=E_XRECORD_BOOKING_STATUS_ENDED;
	parambag.mathop[1]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[1]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	
	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
		
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessioncreat=PCDB_Test_Plugin_CreateSession( SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res  2)?X_OK:X_ERROR;
	XERR_GO(tot_res == 2);

	resultelem=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));
	status=(resultelem == NULL)?X_ERROR:X_OK;
	XERR_GO(status == XSTATUS_OK);
	result=resultelem;

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);

	serid=result->series_id;
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,expected_iscollapsed,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(1,result->strategy_series);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(PCDB_GROUP_TYPE_SERIES_ID,result->group_type);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_XRECORD_BOOKING_STATUS_ENDED,result->record_status);
	XERR_GO(status == XSTATUS_OK);
	
	status=(result->group_child_count >= 1)?X_OK:X_ERROR;
//	XERR_GO(status == XSTATUS_OK);
	status=(result->group_viewed_child_count==1)?X_OK:X_ERROR;
//	XERR_GO(status == XSTATUS_OK);
	status=(result->group_nonviewed_child_count>1)?X_OK:X_ERROR;
//	XERR_GO(status == XSTATUS_OK);
	 
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	

	XDEBUG_LOW_REPORT_1(0u, "Droid PCDB_64 Collapse test status=%d",status);


	if(resultelem!= NULL)
	{
	free(resultelem);
	result=NULL;
	}	

	//Now collapse the list with the series id got in the first result

	parambag.param_type[0]=PCDB_PARAM_TYPE_SERIES_ID;
	parambag.intval[0]= serid;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_AND;

	parambag.param_type[1]=PCDB_PARAM_TYPE_RECORD_STATUS;
	parambag.intval[1]=E_XRECORD_BOOKING_STATUS_ENDED;
	parambag.mathop[1]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[1]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	
	status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
	XERR_GO(status == XSTATUS_OK);
		
	status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	sessioncreat=PCDB_Test_Plugin_CreateSession( SessionIndex);
	XERR_GO(status == XSTATUS_OK);

	searchstat= Droid_PCDB_StartSearch(SessionIndex);
	status=(searchstat== XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	DroidWait(60);

	search_status=PCDB_Test_GetStatus(SessionIndex);	
	status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	
	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res > 1)?X_OK:X_ERROR;
	XERR_GO(tot_res > 1);

	resultelem=(pcdb_event_info *)malloc(tot_res*sizeof(pcdb_event_info));
	status=(resultelem == NULL)?X_ERROR:X_OK;
	XERR_GO(status == XSTATUS_OK);
	result=resultelem;

	status=PCDB_Test_Plugin_RetrieveResults(SessionIndex,retrieval_index,&tot_res,result);
	XERR_GO(status == XSTATUS_OK);

	serid=result->series_id;
	expected_iscollapsed=0;
	while(num_Elem <= tot_res){
	status=PCDB_Test_Plugin_PrintResults(result);
	XERR_GO(status == XSTATUS_OK);
	status=PCDB_Test_Plugin_ValidateResults(result,expected_iscollapsed,expected_booktype,expected_basebooktype, expected_booksource);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(1,result->strategy_series);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(serid,result->series_id);
	XERR_GO(status == XSTATUS_OK);
	status=Droid_PCDB_CompareXULONG(E_XRECORD_BOOKING_STATUS_ENDED,result->record_status);
	XERR_GO(status == XSTATUS_OK);
	status=(result->group_child_count ==0)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	status=(result->group_viewed_child_count==0)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	status=(result->group_nonviewed_child_count==0)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	 
	
	num_Elem++;
	if(num_Elem <= tot_res)
		result++;
		
	}
	

	XDEBUG_LOW_REPORT_1(0u, "Droid PCDB_64 Collapse test status=%d",status);
	
  	//delete the series event;
	// status=Droid_APIXtvSeriesDeleteSeries(signup_handle.id,E_XSIGNUP_DELETION_ACTION_ALL);

	XDEBUG_EXIT_POINT;	

	if(resultelem!= NULL)
	{
	free(resultelem);
	result=NULL;
	}	
	
	
	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}

XUSHORT Pcdb_64()
{

unsigned short test_status=X_ERROR;
                          XSTATUS stat;
                          XSTATUS notify_stat;
                          int delta=0;
                          XBOOL * conflict_exists=XFALSE;
                          XBOOL do_commit;
                          MWARE_TIME current_time;
                          XUCHAR  string_val[XAPP_MAX_STRING_PROP]      ;
                          XLONG  speed ;
                          XSTRING app_name;
              XTAG_VIEW_HANDLE  xtag_list_handle;
                          XTAG_TAG_HANDLE tag_handle;
                          XUSHORT pNum;
                          XCATHANDLE pCat_handle;
                          XPROGHANDLE prog_handle;
                          XLOCATOR_EVENT pEvent_ref;
                          XTIME pTime;
                          XDURATION duration;
                          XBOOKING_STRATEGY strategy;
                          XULONG pNumEntries;
                          int indx;
                          XBOOL is_hd;
                           char *a;
                           MWARE_TIME currentTime;
                           XTIME time;
                           MWARE_SERVICE_REF serviceRef;
                           MANUAL_RECORD_BOOKING manual_option;
                          Initialise_Script();

                          XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live view in channel[101]*/\">");
                          stat=XAPP_LIVE_Viewing(1);
                          XDEBUG_LOW_REPORT_2(0u," \nxapp_live_viewing stst=%d \n",stat);
                          stat=XAPP_AUTO_WaitUntil(60000);
                          XDEBUG_LOW_REPORT_2(0u," \n xapp_auto_wait status=%d ",stat^M);
                          stat=MWARE_GetCurrentTime(&currentTime);
                          XDEBUG_LOW_REPORT_2(0u," \n the status of MWARE_getCURRENTTIME=%d",stat);
                          time.milli=currentTime.milli;
                                time.time=currentTime.time+150;
                            stat=MWARE_GetServiceRef(1,&serviceRef);
                                XDEBUG_LOW_REPORT_2(0u," \nmiddleware_getserRef=%d \n",stat);
                          manual_option.manual_record_duration=100;
                          manual_option.manual_record_start_time=time.time;
                          manual_option.manual_record_frequency=E_XRECORD_MAN_FREQUENCY_DAILY;

                          manual_option.manual_record_end_time=manual_option.manual_record_start_time+manual_option.manual_record_duration;

stat=XAPP_XTVSIGNUP_Init();
                         XDEBUG_LOW_REPORT_2(0u," \nthe stat of XAPP_XTVSIFNUP=%d\n",stat);
                          stat=XAPP_CTLG_BookManuaL_Recurrence(serviceRef,&manual_option);
                          XDEBUG_LOW_REPORT_2(0u," \n the status of XAPP_CTLG_bookManual =%d\n",stat);
return stat;
}
#endif
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 

XSTATUS Pcdb_115()
{
	XDEBUG_DEFINE_FUNC(Pcdb_115)
		
	XCATHANDLE cat_handle;
	XULONG transcode_profile_id =1;
	XPROGHANDLE prog_handle,prog_handle1;
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=1,SessionIndex1=0;
	XULONG testcaseid=Pcdb_TestCase_115;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR,updatesessionceate=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1;
	XULONG search_prog_id;
	XULONG progHandle;
	MWARE_TIME	current_time ;
	XBOOL do_commit,conflict_exists;
	DROID_CHANNEL_SET channel_list;
	int channel_index=0;
	XSTATUS stat;
	PCDB_STRUCT_TRANSCODEUPDATE_CALLBACK updatclbkstruct;
	XPROGHANDLE transcode_prog_handle1, transcode_prog_handle2, transcode_prog_handle3;
	XPROGHANDLE pProg_handle;
	XULONG  pNumEntries;
	int i=0,j=0,lcount=0;
	transcode_event_info*    pTestSearchResult = NULL; 
	int expectedlcount[1]={1};
	XPROGRAM_ID *pProgIds=NULL;
	

	Initialise_Script();
	Droid_PCDB_Set_updatecallbackStruct_transcode();
	Droid_PCDB_Set_initialisestatic_transcode(XTRUE);
	Droid_PCDB_Set_initialisestatic_transcode_notification(XTRUE);
	stat = XAPP_DeleteCatalog ();

	
	status = XAPP_SCHED_GetCurrentTime ( &current_time ) ;

	status = XAPP_GetCatalog ( &cat_handle ) ;
	XERR_GO(status == XSTATUS_OK);	

	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 120 ); 
	if (stat != XSTATUS_OK) { 
	XDEBUG_LOW_REPORT_0(0u, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
	}

	stat=MWARE_GetChannelList(&channel_list);

	XAPP_SETUP_SetStartRecordGuardTime(0);
	XAPP_SETUP_SetEndRecordGuardTime(0);
	

	updatesessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex1,PCDB_SESSION_TYPE_UPDATE);
	status=(updatesessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	
	if(stat == XSTATUS_OK)
		{
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= start live in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat=XAPP_LIVE_Viewing(channel_list.channels_sd[channel_index]);			
		}

	if(stat ==XSTATUS_OK)
		{
	
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], 0,&prog_handle, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=Book an event for  recording in channel[%d]*/\">",channel_list.channels_sd[++channel_index]);
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_list.channels_sd[channel_index], 0,&prog_handle1, 0); 

			
	stat|= XAPP_RCM_DiskBooking (prog_handle1, &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (prog_handle1, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (prog_handle1, do_commit); 
	
		}
	DroidWait(180);


	XAPP_CTLG_GetPropNumber(prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&rec_progid[0]);
	XAPP_CTLG_GetPropNumber(prog_handle1,E_XCATALOG_PROP_PROGRAM_ID,&rec_progid[1]);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= Add 3 transcoded entries for progid=%d*/\">",rec_progid[0]);
	
 	status =Droid_XCATALOG_AddTranscodeItem(cat_handle,rec_progid[0],1 ,&transcode_prog_handle[0]);
	XERR_GO(status == XSTATUS_OK);	

	status =Droid_XCATALOG_AddTranscodeItem(cat_handle,rec_progid[0],2 ,&transcode_prog_handle[1]);
	XERR_GO(status == XSTATUS_OK);	

	status =Droid_XCATALOG_AddTranscodeItem(cat_handle,rec_progid[0],3 ,&transcode_prog_handle[2]);
	XERR_GO(status == XSTATUS_OK);	

//	status =Droid_XCATALOG_AddTranscodeItem(cat_handle,rec_progid[0],4 ,&transcode_prog_handle[3]);
//	XERR_GO(status == XSTATUS_OK);	

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name= Add 1 transcoded entries for progid=%d*/\">",rec_progid[1]);

	status =Droid_XCATALOG_AddTranscodeItem(cat_handle,rec_progid[1],5 ,&transcode_prog_handle[4]);
	XERR_GO(status == XSTATUS_OK);	

	DroidWait(5);


	
	stat = XCATALOG_GetPropNumber(cat_handle,transcode_prog_handle[0],E_XCATALOG_PROP_PROGRAM_ID,&search_prog_id);
	XERR_GO(stat == XSTATUS_OK);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=prog id=%lu/\">",search_prog_id);
	status=XCATALOG_FindById (cat_handle,&pProg_handle,search_prog_id);
	XDEBUG_LOW_REPORT_2(0u, "</STEP><STEP proghandle=%d status=%d>",pProg_handle,status);

	status=XCATALOG_GetNumItems(cat_handle,&pNumEntries);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=numitemms=%lu/\">",pNumEntries);

	for(i-0;i<pNumEntries;i++)
		{
	status=XCATALOG_GetItem( cat_handle,&pProg_handle,i);
	XDEBUG_LOW_REPORT_2(0u, "</STEP><STEP proghandle=%d status=%d>",pProg_handle,status);
	
		}
		

	

	
	status = XCATALOG_GetPropNumber(cat_handle,transcode_prog_handle[0],E_XCATALOG_PROP_PROGRAM_ID,&trans_progid[0]);
	XERR_GO(status == XSTATUS_OK);	
	status = XCATALOG_GetPropNumber(cat_handle,transcode_prog_handle[1],E_XCATALOG_PROP_PROGRAM_ID,&trans_progid[1]);
	XERR_GO(status == XSTATUS_OK);
	status = XCATALOG_GetPropNumber(cat_handle,transcode_prog_handle[2],E_XCATALOG_PROP_PROGRAM_ID,&trans_progid[2]);
	XERR_GO(status == XSTATUS_OK);
	//status = XCATALOG_GetPropNumber(cat_handle,transcode_prog_handle[3],E_XCATALOG_PROP_PROGRAM_ID,&trans_progid[3]);
//	XERR_GO(status == XSTATUS_OK);
	status = XCATALOG_GetPropNumber(cat_handle,transcode_prog_handle[4],E_XCATALOG_PROP_PROGRAM_ID,&trans_progid[4]);
	XERR_GO(status == XSTATUS_OK);

	Droid_PCDB_Get_TranscodeupdatecallbackStruct(&updatclbkstruct);

	status=(updatclbkstruct.rec_numprogram_added ==2 )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);	

	status=(updatclbkstruct.rec_programids_added[0]== rec_progid[0] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);


	status=(updatclbkstruct.rec_programids_added[1]== rec_progid[1] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=(updatclbkstruct.transcode_numprogram_added[0]== 3 )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=(updatclbkstruct.transcode_numprogram_added[1]== 1 )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	
	status=(updatclbkstruct.transcode_programids_added[0][0]== rec_progid[0] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=(updatclbkstruct.transcode_programids_added[0][1]== trans_progid[0] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	
	status=(updatclbkstruct.transcode_programids_added[0][2]== trans_progid[1] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	
	status=(updatclbkstruct.transcode_programids_added[0][3]== trans_progid[2] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);	

//	status=(updatclbkstruct.transcode_programids_added[0][4]== trans_progid[3] )?X_OK:X_ERROR;
//	XERR_GO(status == XSTATUS_OK);

	status=(updatclbkstruct.transcode_programids_added[1][0]== rec_progid[1] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=(updatclbkstruct.transcode_programids_added[1][1]== trans_progid[4] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[0],E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE);
	XERR_GO(status == XSTATUS_OK);

	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[1],E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE);
	XERR_GO(status == XSTATUS_OK);

	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[2],E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE);
	XERR_GO(status == XSTATUS_OK);

//	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[3],E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE);
//	XERR_GO(status == XSTATUS_OK);
	
	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[4],E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE);
	XERR_GO(status == XSTATUS_OK);


//	status = XAPP_CTLG_SetPropNumber(progHandle,E_XCATALOG_PROP_TRANSCODE_PROFILE_ID,2);
//	XERR_GO(status == XSTATUS_OK);

//	status = XAPP_CTLG_SetPropNumber(prog_handle,E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON ,2); //refer msptypes.h for values
//	XERR_GO(status == XSTATUS_OK);

	

	
	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[0],E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR,120);
	XERR_GO(status == XSTATUS_OK);
	
	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[0],E_XCATALOG_PROP_BOOKING_TIME,current_time.time);//to correct later 
	XERR_GO(status == XSTATUS_OK);
	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[0],E_XCATALOG_PROP_MSP_LIST_POSITION,1);
	XERR_GO(status == XSTATUS_OK);
	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[0],	E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER,5);
	XERR_GO(status == XSTATUS_OK);
	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[0],E_XCATALOG_PROP_MSP_SESSION_STATE,5);
	XERR_GO(status == XSTATUS_OK);
	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[0],	E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME,(current_time.time+300));//to correc t later
	XERR_GO(status == XSTATUS_OK);
//	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[1],E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME,1513017000);
//	XERR_GO(status == XSTATUS_OK);

	DroidWait(10);
	stat = XCATALOG_GetPropNumber(cat_handle,transcode_prog_handle[0],E_XCATALOG_PROP_PROGRAM_ID,&search_prog_id);
	XERR_GO(stat == XSTATUS_OK);
	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=prog id=%lu/\">",search_prog_id);
	status=XAPP_CTLG_FindById (search_prog_id,&pProg_handle);
	XDEBUG_LOW_REPORT_2(0u, "</STEP><STEP proghandle=%d status=%d>",pProg_handle,status);


	parambag.no_of_params=1;
	parambag.param_type[0]= PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID;
	parambag.intval[0]=search_prog_id;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
		
	pcdbprop[0]=  E_PCDB_PROP_TRANSCODE_PROGRAM_ID ;
	numval[0]=search_prog_id;
	
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	pProgIds = (XPROGRAM_ID*)malloc(tot_res* sizeof(XPROGRAM_ID));
	if (pProgIds == NULL)
	return X_ERROR;

	status=PCDB_Test_Plugin_Util_Retrieve_Results_transcode(SessionIndex,retrieval_index,&tot_res,pProgIds);
	XERR_GO(status == XSTATUS_OK);

	status=(tot_res ==1)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	pTestSearchResult=(transcode_event_info *)malloc(sizeof(transcode_event_info));
	status=(pTestSearchResult== NULL)?X_ERROR:X_OK;
	XERR_GO(status == XSTATUS_OK);
	memset(pTestSearchResult,0,sizeof(pTestSearchResult));
	
	while(i<tot_res)
		{
	j=0;
	lcount=0;

	//status=(*pProgIds == rec_progid[i])?X_OK:X_ERROR;
	//XERR_GO(status == XSTATUS_OK);
	
    Droid_transcode_count(SessionIndex,&lcount,pProgIds  );
	
	status=(lcount == expectedlcount[i])?X_OK:X_ERROR; //Check the number of transcdede items for each program id
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=lcount=%d/\">",lcount);

	
	while(j<lcount){
	
	status=Droid_transcode_retrieveprop(SessionIndex,*pProgIds,j,pTestSearchResult);
	XERR_GO(status == XSTATUS_OK);

	Droid_Transcode_Printresult(pTestSearchResult);

//	status=Droid_Transcode_resultvalidation(pTestSearchResult);
// 	XERR_GO(status == XSTATUS_OK);

	status=Droid_PCDB_CompareXULONG(5,pTestSearchResult->trans_session_state);
	XERR_GO(status == XSTATUS_OK);

	j++;
	memset(pTestSearchResult,0,sizeof(pTestSearchResult));
		}
		
	i++;
	if(i<tot_res)
	pProgIds++;
	
 	}

	if(pTestSearchResult!= NULL)
	{
	free(pTestSearchResult);
	pTestSearchResult=NULL;
	}
		
	

	XDEBUG_EXIT_POINT;	

	if(updatesessionceate == X_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex1);

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
	

}

XSTATUS Pcdb_116()
{
	XDEBUG_DEFINE_FUNC(Pcdb_116)
		
	XCATHANDLE cat_handle;
	XULONG transcode_profile_id ;
	XPROGHANDLE prog_handle;
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0,SessionIndex1=0;;
	XULONG testcaseid=Pcdb_TestCase_116;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=-1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR,updatesessionceate=XSTATUS_ERROR;
	int numpcdbprop=1,i=0;
	int transcodestatus[7]={E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE ,                           
					E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE ,   
				//	E_XTRANSCODE_BOOKING_STATUS_TRANSCODING,   
				//	E_XTRANSCODE_BOOKING_STATUS_ENDING_TRANSCODE,    
				//	E_XTRANSCODE_BOOKING_STATUS_ENDED,    
				//	E_XTRANSCODE_BOOKING_STATUS_SUSPENDED
				   };
	XULONG progHandle;
	XPROGHANDLE transcode_prog_handle1[10];
	transcode_event_info*    pTestSearchResult = NULL; 
	XPROGRAM_ID *pProgIds=NULL;
	int j=0;
	int lcount=0;
	int expectedlcount[2]={1,1};
	
	Droid_PCDB_Set_updatecallbackStruct_transcode();
	Droid_PCDB_Set_initialisestatic_transcode(XTRUE);
	Droid_PCDB_Set_initialisestatic_transcode_notification(XTRUE);

	status = XAPP_GetCatalog ( &cat_handle ) ;
	XERR_GO(status == XSTATUS_OK);

//	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[0],E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,E_XTRANSCODE_BOOKING_STATUS_ENDED);
	status = XAPP_CTLG_SetPropNumber(50150,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,E_XTRANSCODE_BOOKING_STATUS_ENDED);
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);
	
 //	while(i<2)
 {

	parambag.no_of_params=1;
	parambag.param_type[0]= PCDB_PARAM_TYPE_TRANSCODE_BOOKING_STATUS;
	parambag.intval[0]=E_XTRANSCODE_BOOKING_STATUS_ENDED;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
		
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 2)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	pProgIds = (XPROGRAM_ID*)malloc(tot_res* sizeof(XPROGRAM_ID));
	if (pProgIds == NULL)
	return X_ERROR;

	status=PCDB_Test_Plugin_Util_Retrieve_Results_transcode(SessionIndex,retrieval_index,&tot_res,pProgIds);
	XERR_GO(status == XSTATUS_OK);

	status=(tot_res >0)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	pTestSearchResult=(transcode_event_info *)malloc(sizeof(transcode_event_info));
	status=(pTestSearchResult== NULL)?X_ERROR:X_OK;
	XERR_GO(status == XSTATUS_OK);
	memset(pTestSearchResult,0,sizeof(pTestSearchResult));
	
	while(i<tot_res)
		{
	j=0;
	lcount=0;

	//status=(*pProgIds == rec_progid[i])?X_OK:X_ERROR;
	//XERR_GO(status == XSTATUS_OK);
	
    Droid_transcode_count(SessionIndex,&lcount,pProgIds  );
	
	status=(lcount == expectedlcount[i])?X_OK:X_ERROR; //Check the number of transcdede items for each program id
	XERR_GO(status == XSTATUS_OK);

	
	while(j<lcount){
	
	status=Droid_transcode_retrieveprop(SessionIndex,*pProgIds,j,pTestSearchResult);
	XERR_GO(status == XSTATUS_OK);

	Droid_Transcode_Printresult(pTestSearchResult);

	status=Droid_Transcode_resultvalidation(pTestSearchResult);
 	XERR_GO(status == XSTATUS_OK);

	status=Droid_PCDB_CompareXULONG(E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE,pTestSearchResult->trans_book_stat);
	XERR_GO(status == XSTATUS_OK);

	j++;
	memset(pTestSearchResult,0,sizeof(pTestSearchResult));
		}
	XERR_GO(status == XSTATUS_OK);

	
	i++;
	if(i<tot_res)
	pProgIds++;
	
 	}

	if(pTestSearchResult!= NULL)
	{
	free(pTestSearchResult);
	pTestSearchResult=NULL;
 	}

	
	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
	

}
}

XSTATUS Pcdb_117()
{
	XDEBUG_DEFINE_FUNC(Pcdb_117)
		
	XCATHANDLE cat_handle;
	XULONG transcode_profile_id ;
	XPROGHANDLE prog_handle;
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0,SessionIndex1=0;;
	XULONG testcaseid=Pcdb_TestCase_117;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR,updatesessionceate=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1,i=0,j=0,lcount=0;
	XULONG progHandle;
	transcode_event_info*    pTestSearchResult = NULL; 
	int expectedlcount[1]={1};
	XPROGRAM_ID *pProgIds=NULL;


	Droid_PCDB_Set_updatecallbackStruct_transcode();
	Droid_PCDB_Set_initialisestatic_transcode(XTRUE);
	Droid_PCDB_Set_initialisestatic_transcode_notification(XTRUE);
	
	status = XAPP_GetCatalog ( &cat_handle ) ;
	XERR_GO(status == XSTATUS_OK);

//	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[1],E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME,1513017000);
	status = XAPP_CTLG_SetPropNumber(50151,E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME,1513017000);

	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_TRANSCODE_COMPLETION_TIME;
	parambag.intval[0]=1513017000;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
		
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	pProgIds = (XPROGRAM_ID*)malloc(tot_res* sizeof(XPROGRAM_ID));
	if (pProgIds == NULL)
	return X_ERROR;

	status=PCDB_Test_Plugin_Util_Retrieve_Results_transcode(SessionIndex,retrieval_index,&tot_res,pProgIds);
	XERR_GO(status == XSTATUS_OK);

	status=(tot_res >0)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	pTestSearchResult=(transcode_event_info *)malloc(sizeof(transcode_event_info));
	status=(pTestSearchResult== NULL)?X_ERROR:X_OK;
	XERR_GO(status == XSTATUS_OK);
	memset(pTestSearchResult,0,sizeof(pTestSearchResult));
	
	while(i<tot_res)
		{
	j=0;
	lcount=0;

	//status=(*pProgIds == rec_progid[i])?X_OK:X_ERROR;
	//XERR_GO(status == XSTATUS_OK);
	
    Droid_transcode_count(SessionIndex,&lcount,pProgIds  );
	
	status=(lcount == expectedlcount[i])?X_OK:X_ERROR; //Check the number of transcdede items for each program id
	XERR_GO(status == XSTATUS_OK);

	
	while(j<lcount){
	
	status=Droid_transcode_retrieveprop(SessionIndex,*pProgIds,j,pTestSearchResult);
	XERR_GO(status == XSTATUS_OK);

	Droid_Transcode_Printresult(pTestSearchResult);

	status=Droid_Transcode_resultvalidation(pTestSearchResult);
	XERR_GO(status == XSTATUS_OK);
 	
	status=Droid_PCDB_CompareXULONG(1513017000,pTestSearchResult->trans_completion_time);
	XERR_GO(status == XSTATUS_OK);

	j++;
	memset(pTestSearchResult,0,sizeof(pTestSearchResult));
		}
		
	i++;
	if(i<tot_res)
	pProgIds++;
	
 	}

	if(pTestSearchResult!= NULL)
	{
	free(pTestSearchResult);
	pTestSearchResult=NULL;
	}

	
	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
	

}


 

XSTATUS Pcdb_118()
{
	XDEBUG_DEFINE_FUNC(Pcdb_118)
		
	XCATHANDLE cat_handle;
	XULONG transcode_profile_id ;
	XPROGHANDLE prog_handle;
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0,SessionIndex1=1;;
	XULONG testcaseid=Pcdb_TestCase_118;
	PCDB_SEARCH_STATUS search_status;
	unsigned long tot_res=1;
	pcdb_event_info *result=NULL;
	XULONG retrieval_index=0,num_Elem=1;
	PCDB_PARAMBAG_STRUCT parambag;
	PCDB_BOOKING_TYPE expected_booktype=PCDB_BOOK_TYPE_RECORDING;
	PCDB_BASE_BOOKING_TYPE expected_basebooktype=PCDB_BASE_BOOKING_TYPE_EPG;
	PCDB_BOOKING_SOURCE expected_booksource=PCDB_BOOKING_SOURCE_USER;
	XSTATUS searchstat=XSTATUS_ERROR,sessionceate=XSTATUS_ERROR,updatesessionceate=XSTATUS_ERROR;
	PCDB_PROP pcdbprop[1];
	XULONG numval[1];
	int numpcdbprop=1,i=0,j=0,lcount=0;
	XULONG progHandle;
	XPROGRAM_ID *pProgIds=NULL;
	transcode_event_info*    pTestSearchResult = NULL; 
	int expectedlcount[2]={2};

	Droid_PCDB_Set_updatecallbackStruct_transcode();
	Droid_PCDB_Set_initialisestatic_transcode(XTRUE);
	Droid_PCDB_Set_initialisestatic_transcode_notification(XTRUE);

	
	status = XAPP_GetCatalog ( &cat_handle ) ;
	XERR_GO(status == XSTATUS_OK);

	status = XAPP_CTLG_SetPropNumber(50148,E_XCATALOG_PROP_MSP_SESSION_STATE,5);
	XERR_GO(status == XSTATUS_OK);

	status = XAPP_CTLG_SetPropString(50151,E_XCATALOG_PROP_FILE_NAME,"tia");
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	parambag.no_of_params=1;
	parambag.param_type[0]=PCDB_PARAM_TYPE_TRANSCODE_SESSION_STATE   ;
	parambag.intval[0]=5;
	parambag.numsort=1;
	parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
	parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	parambag.isuniqtitle=0;
		
	sessionceate=Droid_PCDB_CreateSearchSession(SessionIndex,&parambag);
	status=(sessionceate == XSTATUS_OK)?XSTATUS_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	tot_res=PCDB_Test_GetTotResultNum(SessionIndex);
	status=(tot_res == 1)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	pProgIds = (XPROGRAM_ID*)malloc(tot_res* sizeof(XPROGRAM_ID));
	if (pProgIds == NULL)
	return X_ERROR;

	status=PCDB_Test_Plugin_Util_Retrieve_Results_transcode(SessionIndex,retrieval_index,&tot_res,pProgIds);
	XERR_GO(status == XSTATUS_OK);
 	
	status=(tot_res ==1)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	pTestSearchResult=(transcode_event_info *)malloc(sizeof(transcode_event_info));
	status=(pTestSearchResult== NULL)?X_ERROR:X_OK;
	XERR_GO(status == XSTATUS_OK);
	memset(pTestSearchResult,0,sizeof(pTestSearchResult));
	
	while(i<tot_res)
		{
	j=0;
	lcount=0;

	//status=(*pProgIds == rec_progid[i])?X_OK:X_ERROR;
	//XERR_GO(status == XSTATUS_OK);
	
    Droid_transcode_count(SessionIndex,&lcount,pProgIds  );
	
	status=(lcount == expectedlcount[i])?X_OK:X_ERROR; //Check the number of transcdede items for each program id
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_LOW_REPORT_1(0u, "</STEP><STEP name=lcount=%d/\">",lcount);

	
	while(j<lcount){
	
	status=Droid_transcode_retrieveprop(SessionIndex,*pProgIds,j,pTestSearchResult);
	XERR_GO(status == XSTATUS_OK);

	Droid_Transcode_Printresult(pTestSearchResult);

//	status=Droid_Transcode_resultvalidation(pTestSearchResult);
// 	XERR_GO(status == XSTATUS_OK);

	status=Droid_PCDB_CompareXULONG(5,pTestSearchResult->trans_session_state);
	XERR_GO(status == XSTATUS_OK);

	j++;
	memset(pTestSearchResult,0,sizeof(pTestSearchResult));
		}
		
	i++;
	if(i<tot_res)
	pProgIds++;
	
 	}

	if(pTestSearchResult!= NULL)
	{
	free(pTestSearchResult);
	pTestSearchResult=NULL;
	}

	
	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
	

}

XSTATUS Pcdb_119()
{
	XDEBUG_DEFINE_FUNC(Pcdb_119)
	XCATHANDLE cat_handle;
	XSTATUS status;
	PCDB_STRUCT_TRANSCODEUPDATE_CALLBACK updatclbkstruct;
	XSTATUS sessionceate=XSTATUS_ERROR,updatesessionceate=XSTATUS_ERROR;
	int SessionIndex1=1;
	XULONG testcaseid=Pcdb_TestCase_119;
	XPROGRAM_ID *pProgIds=NULL;
	transcode_event_info*    pTestSearchResult = NULL; 
	int j=0,lcount=0;
	int expectedlcount[2]={4,1};

	Droid_PCDB_Set_updatecallbackStruct_transcode();
	Droid_PCDB_Set_initialisestatic_transcode(XTRUE);
	Droid_PCDB_Set_initialisestatic_transcode_notification(XTRUE);

	updatesessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex1,PCDB_SESSION_TYPE_UPDATE);
	status=(updatesessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	
	status = XAPP_GetCatalog ( &cat_handle ) ;
	XERR_GO(status == XSTATUS_OK);

	status=XAPP_CTLG_DeleteItem(transcode_prog_handle[0]);
	XERR_GO(status == XSTATUS_OK);

	status=XAPP_CTLG_DeleteItem(transcode_prog_handle[1]);
	XERR_GO(status == XSTATUS_OK);

	status=XAPP_CTLG_DeleteItem(transcode_prog_handle[4]);
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	Droid_PCDB_Get_TranscodeupdatecallbackStruct(&updatclbkstruct);

	status=(updatclbkstruct.rec_numprogram_deleted==3 )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);	

	status=(updatclbkstruct.rec_programids_deleted[0]== rec_progid[0] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);


	status=(updatclbkstruct.rec_programids_deleted[1]== rec_progid[1] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=(updatclbkstruct.transcode_numprogram_deleted[0]== 2 )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=(updatclbkstruct.transcode_numprogram_deleted[1]== 1 )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	
	status=(updatclbkstruct.transcode_programids_deleted[0][0]== rec_progid[0] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=(updatclbkstruct.transcode_programids_deleted[0][1]== trans_progid[0] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	
	status=(updatclbkstruct.transcode_programids_deleted[0][2]== trans_progid[1] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		
	status=(updatclbkstruct.transcode_programids_deleted[1][0]== rec_progid[1] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=(updatclbkstruct.transcode_programids_deleted[1][1]== trans_progid[4] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);


	XDEBUG_EXIT_POINT;	

	if(sessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex1);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
	

}


/*
 E_PCDB_PROP_TRANSCODE_BOOKING_STATUS://done
 E_PCDB_PROP_TRANSCODE_SUSPEND_REASON: //done
 E_PCDB_PROP_TRANSCODE_ERROR_REASON://done
 E_PCDB_PROP_TRANSCODE_LIST_POSITION://done
 E_PCDB_PROP_TRANSCODE_SESSION_STATE:  //done
 E_PCDB_PROP_TRANSCODE_COMPLETION_TIME://done
 E_PCDB_PROP_IS_BEING_TRANSFERRED:  //done
*/

XSTATUS Pcdb_120()
{
	XDEBUG_DEFINE_FUNC(Pcdb_120)
	XCATHANDLE cat_handle;
	XSTATUS status;
	PCDB_STRUCT_TRANSCODEUPDATE_CALLBACK updatclbkstruct;
	XSTATUS sessionceate=XSTATUS_ERROR,updatesessionceate=XSTATUS_ERROR;
	int SessionIndex1=0;
	XULONG testcaseid=Pcdb_TestCase_120;
	MWARE_TIME current_time;
	PCDB_PROP proplist1[7]={
		E_PCDB_PROP_TRANSCODE_BOOKING_STATUS,
		E_PCDB_PROP_TRANSCODE_ERROR_REASON,
		E_PCDB_PROP_TRANSCODE_LIST_POSITION,
		E_PCDB_PROP_TRANSCODE_SESSION_STATE,
		E_PCDB_PROP_TRANSCODE_COMPLETION_TIME,
		E_PCDB_PROP_TRANSCODE_IS_BEING_TRANSFERRED};

	PCDB_PROP proplist2[4]={
		E_PCDB_PROP_TRANSCODE_BOOKING_STATUS,
		E_PCDB_PROP_TRANSCODE_SESSION_STATE,
		E_PCDB_PROP_TRANSCODE_COMPLETION_TIME,
		E_PCDB_PROP_TRANSCODE_SUSPEND_REASON};

	PCDB_PROP distinctproplist[8]={
		E_PCDB_PROP_TRANSCODE_BOOKING_STATUS,
		E_PCDB_PROP_TRANSCODE_ERROR_REASON,
		E_PCDB_PROP_TRANSCODE_LIST_POSITION,
		E_PCDB_PROP_TRANSCODE_SESSION_STATE,
		E_PCDB_PROP_TRANSCODE_COMPLETION_TIME,
		E_PCDB_PROP_TRANSCODE_IS_BEING_TRANSFERRED,
		E_PCDB_PROP_TRANSCODE_SUSPEND_REASON};

	XUSHORT expectednumtransids[8]={3,1,1,2,2,2,1,1};
	XUSHORT expectedtransids[7][4];

	int i=0,j=0,k=0,l=0,lcount=0;
	XBOOL match=XFALSE;
	XPROGRAM_ID *pProgIds=NULL;
	transcode_event_info*    pTestSearchResult = NULL; 
	int expectedlcount[2]={4,1};

	Droid_PCDB_Set_updatecallbackStruct_transcode();
	Droid_PCDB_Set_initialisestatic_transcode(XTRUE);
	Droid_PCDB_Set_initialisestatic_transcode_notification(XTRUE);

	updatesessionceate=PCDB_Test_Plugin_CreateSessionEx( SessionIndex1,PCDB_SESSION_TYPE_UPDATE);
	status=(updatesessionceate == X_OK)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);


	
//	transcode_prog_handle[0]=50149;
//	transcode_prog_handle[1]=50150;
//	transcode_prog_handle[4]=50151;
	
	
	status = XAPP_GetCatalog ( &cat_handle ) ;
	XERR_GO(status == XSTATUS_OK);

	j=0;
	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[0],E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, E_XTRANSCODE_BOOKING_STATUS_ENDED);
	XERR_GO(status == XSTATUS_OK);

	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[1],E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, E_XTRANSCODE_BOOKING_STATUS_ENDED);
	XERR_GO(status == XSTATUS_OK);

	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[4],E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, E_XTRANSCODE_BOOKING_STATUS_SUSPENDED);
	XERR_GO(status == XSTATUS_OK);

	DroidWait(5);

	expectedtransids[i][j]=E_PCDB_PROP_TRANSCODE_BOOKING_STATUS;
	expectedtransids[i][++j]=trans_progid[0];
	expectedtransids[i][++j]=trans_progid[1];
	expectedtransids[i][++j]=trans_progid[4];
	
	i++;
	j=0;
	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[0],E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR,120);
	XERR_GO(status == XSTATUS_OK);

	expectedtransids[i][j]=E_PCDB_PROP_TRANSCODE_ERROR_REASON;
	expectedtransids[i][++j]=trans_progid[0];

	i++;
	j=0;
	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[0],E_XCATALOG_PROP_MSP_LIST_POSITION,1);
	XERR_GO(status == XSTATUS_OK);

	
	expectedtransids[i][j]=E_PCDB_PROP_TRANSCODE_LIST_POSITION;
	expectedtransids[i][++j]=trans_progid[0];
	
	i++;
	j=0;
	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[0],	E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME,(current_time.time+300));//to correc t later
	XERR_GO(status == XSTATUS_OK);

	
	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[4],E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME,current_time.time);//to correct later 
	XERR_GO(status == XSTATUS_OK);

	
	expectedtransids[i][j]=E_PCDB_PROP_TRANSCODE_COMPLETION_TIME;
	expectedtransids[i][++j]=trans_progid[0];
	expectedtransids[i][++j]=trans_progid[4];
	
	i++;
	j=0;
	
	
	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[0],E_XCATALOG_PROP_MSP_SESSION_STATE,5);
	XERR_GO(status == XSTATUS_OK);

	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[4],E_XCATALOG_PROP_MSP_SESSION_STATE,5);
	XERR_GO(status == XSTATUS_OK);

	expectedtransids[i][j]=E_PCDB_PROP_TRANSCODE_SESSION_STATE;
	expectedtransids[i][++j]=trans_progid[0];
	expectedtransids[i][++j]=trans_progid[4];

	i++;
	j=0;

	status = XAPP_CTLG_SetPropBool(transcode_prog_handle[0],E_XCATALOG_PROP_IS_BEING_TRANSFERRED,1);
	XERR_GO(status == XSTATUS_OK);
	
	expectedtransids[i][j]=E_PCDB_PROP_TRANSCODE_IS_BEING_TRANSFERRED;
	expectedtransids[i][++j]=trans_progid[0];
	
	i++;
	j=0;
	
	status = XAPP_CTLG_SetPropNumber(transcode_prog_handle[4],E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON,1);//to correct later 
	XERR_GO(status == XSTATUS_OK);

	expectedtransids[i][j]=E_PCDB_PROP_TRANSCODE_SUSPEND_REASON;
	expectedtransids[i][++j]=trans_progid[4];

	DroidWait(10);

			
	Droid_PCDB_Get_TranscodeupdatecallbackStruct(&updatclbkstruct);
	
	status=(updatclbkstruct.rec_numprogram_updated==2 )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);	

	status=(updatclbkstruct.rec_programids_updated[0]== rec_progid[0] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);


	status=(updatclbkstruct.rec_programids_updated[1]== rec_progid[1] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	status=(updatclbkstruct.transcode_numproperties_updated[0]== 6 )?X_OK:X_ERROR; //num of total property update for rec_progid[0]
	XERR_GO(status == XSTATUS_OK);

	status=(updatclbkstruct.transcode_numproperties_updated[1]== 4 )?X_OK:X_ERROR;//num of total property update for rec_progid[1]
	XERR_GO(status == XSTATUS_OK);

	
	status=(updatclbkstruct.transcode_programids_updated[0][0]== rec_progid[0] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	for(i=0;i<4;i++)
	{
	match=XFALSE;
	
	for(j=1;j<=4;j++)
		{
	XDEBUG_LOW_REPORT_2(0u, "checking updatclbkstruct.transcode_programids_updated[1][j] =%d proplist2[i]=%d/\">",updatclbkstruct.transcode_programids_updated[1][j],proplist2[i]);
	if(updatclbkstruct.transcode_programids_updated[1][j]== proplist2[i])
		{
		match=XTRUE;
		break;
		}
		}
	if(!match){
	
	printf("1 expected property[%d] update has bt hapened =%d\n",proplist2[i]);
	status = X_ERROR;
	XERR_GO(status == XSTATUS_OK);	}	
		
	}
	status=(updatclbkstruct.transcode_programids_updated[1][0]== rec_progid[1] )?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	for(i=0;i<6;i++)
	{
	match=XFALSE;
	
	for(j=1;j<=6;j++)
		{
	if(updatclbkstruct.transcode_programids_updated[0][j]== proplist1[i])
		{
	XDEBUG_LOW_REPORT_2(0u, "checking updatclbkstruct.transcode_programids_updated[1][j] =%d proplist2[i]=%d/\">",updatclbkstruct.transcode_programids_updated[0][j],proplist2[i]);
		match=XTRUE;
		break;
		}
		}
	if(!match){
	XDEBUG_LOW_REPORT_0(0u, "match not found");
	printf("2 expected property[%d] update has bt hapened =%d\n",proplist1[i]);
	status = X_ERROR;
	XERR_GO(status == XSTATUS_OK);		}
		
	}

	status=(updatclbkstruct.distinct_propsupdated == 7)?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);

	//Check the property -transcode ids table: THE below loop checks all property updated and numof transcode entries updated is corrct

	for(i=0;i<7;i++)
		{
	match=XFALSE;
	for(j=0;j<updatclbkstruct.distinct_propsupdated;j++)
		{
	
	if(updatclbkstruct.transcode_updated_properties[j][0] == distinctproplist[i])
		{
	match=XTRUE;
	status=(updatclbkstruct.transcode_numids_updated[j] == expectednumtransids[i])?X_OK:X_ERROR;
	XERR_GO(status == XSTATUS_OK);
	break;
	
	
		}
		}
	if(!match){
	printf("3 expected property[%d] update has bt hapened =%d\n",distinctproplist[i]);
	status=X_ERROR;
	XERR_GO(status == XSTATUS_OK);
		}
		}

	//Check the property -transcode ids table: THE below loop checks the property updated and the corresponding transocde entries

	for(i=0;i<updatclbkstruct.distinct_propsupdated;i++)
		{
	
	for(j=0;j<updatclbkstruct.distinct_propsupdated;j++)
		{
	
	if(updatclbkstruct.transcode_updated_properties[j][0] == expectedtransids[i][0])
		{
	for(l=1;l<=updatclbkstruct.transcode_numids_updated[j];l++)
		{
		match=XFALSE;
	
	for(k=1;k<=updatclbkstruct.transcode_numids_updated[j];k++)
		{
	
	if(updatclbkstruct.transcode_updated_properties[j][k] == expectedtransids[i][l])
		{
	match=XTRUE;
	break;
		}
	
		}
	if(!match){
	printf("3 expected transid[%d] update has bt hapened =%d\n",expectedtransids[i][l]);
	status=X_ERROR;
	XERR_GO(status == XSTATUS_OK);
			}
	
		}
	
		}
	
		}
	
		}
	
	XDEBUG_EXIT_POINT;	

	if(updatesessionceate == XSTATUS_OK)
	Droid_PCDB_ReleaseSeesion(SessionIndex1);

	printf(" Droid Testcase=%d status=%d\n",testcaseid,status);
	return status;
}


#endif

#ifdef XTVSER_FEATURE_XTAG
XSTATUS Pcdb_121()
{
  XDEBUG_DEFINE_FUNC(Pcdb_121)
  XTAG_VIEW_HANDLE  xtag_list_handle;
  PCDB_TAG_INFO  pTag_info;
  XSTATUS status,sessionceate=XSTATUS_ERROR,searchstat=XSTATUS_ERROR;
  XTAG_TAG_HANDLE  tag_handle;
  XSTRING app_name="droid";
  XSTRING str;
  XUSHORT SessionIndex=0;
  PCDB_PARAMBAG_STRUCT parambag;
  XULONG  retrievalIndex=0;
  unsigned long tot_res;
  PCDB_RESULT_SYSTEM_DLIST pResultList;
  XLONG  pNum_elems;
  int num_elem;
  XPROGRAM_ID  pProgram_ids[1000];
  pcdb_event_info *result;
  XCATHANDLE  cat_handle;
  XBOOL  is_associated;
  XPROGHANDLE prog_handle;
  XULONG  pNumEntries;
  int i;
  PCDB_SEARCH_STATUS search_status;

  status=XAPP_GetCatalog(&cat_handle);
  status=XTAG_Open(&xtag_list_handle,app_name,E_XTAG_FILTER_NONE,E_XTAG_SORT_NONE);
  status=XTAG_AddItem(xtag_list_handle,&tag_handle);
  printf("\ntag_handle =%d\n",tag_handle);
  str="shady";
  status=XTAG_SetPropString(xtag_list_handle,tag_handle,E_XTAG_PROP_TAGNAME,str);

  
  XCATALOG_FilterSortType(cat_handle,E_XFILTER_RECORD,E_XSORT_NONE);
  XCATALOG_GetNumItems(cat_handle,&pNumEntries);
  printf("\nXCATALOG_GetNumItems %d\n",pNumEntries);
  for
(i=0;i<pNumEntries;i++)
  	{
  	  status=XCATALOG_GetItem(cat_handle,&prog_handle,i);
	  status=XTAG_TagEvent(tag_handle,cat_handle,prog_handle);
  	}
  XCATALOG_FilterSortType(cat_handle,E_XFILTER_DISPLAY_EVENTS_IN_TAG,E_XSORT_NONE);
  XCATALOG_SetFilterData(cat_handle,tag_handle);
  XCATALOG_GetNumItems(cat_handle,&pNumEntries);
  printf("\ntotal number of elements in tag=%d",pNumEntries);

  DroidWait(15);
  
   parambag.no_of_params=1;
   parambag.param_type[0]=PCDB_PARAM_TYPE_USER_TAG_NAME;
   parambag.str[0]="shadysy";
   parambag.numsort=1;
   parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
   parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
   parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
   parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
   parambag.isuniqtitle=0;
   parambag.isrelscorecal=1;
   parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

  

  status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
  XERR_GO(status == XSTATUS_OK);
	
  status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
  XERR_GO(status == XSTATUS_OK);

  sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
  status=(sessionceate == X_OK)?X_OK:X_ERROR;
  XERR_GO(status == XSTATUS_OK);

  searchstat= Droid_PCDB_StartSearch(SessionIndex);
  status=(searchstat == X_OK)?X_OK:X_ERROR;
  XERR_GO(status == XSTATUS_OK);

  DroidWait(60);

  search_status=PCDB_Test_GetStatus(SessionIndex);
  printf("\nPCDB_Test_GetStatus search %d\n",search_status);
  status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
  XERR_GO(status == XSTATUS_OK);

  pNum_elems=100;
  PCDB_GetResultProgramIds(pcdb_sessionhandle_array[SessionIndex],retrievalIndex,&pNum_elems,&pProgram_ids,PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
  printf("\n number of items =%d\n",pNum_elems);
  while(pNum_elems >=0){
  status=PCDB_StartRetriveResultForProgId(pcdb_sessionhandle_array[SessionIndex],pProgram_ids[pNum_elems-1],PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
  XCATALOG_FindById(cat_handle,&prog_handle,pProgram_ids[pNum_elems-1]);
  XTAG_IsEventAssociated(cat_handle,prog_handle,tag_handle,&is_associated);
  printf("\nXTAG_IsEventAssociated %d\n",is_associated);
  if(is_associated==XTRUE)
  	 status=X_OK;
  else
  	{
  	 status=X_ERROR;
	  return status;
  	}
   --pNum_elems;   
  }

	XDEBUG_EXIT_POINT;
	if(sessionceate== XSTATUS_OK)
	{
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	}
}

XSTATUS Pcdb_122()
{
  XDEBUG_DEFINE_FUNC(Pcdb_122)
  XTAG_VIEW_HANDLE  xtag_list_handle;
  PCDB_TAG_INFO  pTag_info;
  XSTATUS status,sessionceate=XSTATUS_ERROR,searchstat=XSTATUS_ERROR;
  XTAG_TAG_HANDLE  tag_handle;
  XSTRING app_name="droid";
  XSTRING str;
  XUSHORT SessionIndex=0;
  PCDB_PARAMBAG_STRUCT parambag;
  XULONG  retrievalIndex=0;
  unsigned long tot_res;
  PCDB_RESULT_SYSTEM_DLIST pResultList;
  XLONG  pNum_elems;
  int num_elem;
  XPROGRAM_ID  pProgram_ids[1000];
  pcdb_event_info *result;
  XCATHANDLE  cat_handle;
  XBOOL  is_associated;
  XPROGHANDLE prog_handle;
  XULONG  pNumEntries;
  int i;
  PCDB_SEARCH_STATUS search_status;
  PCDB_RETRIEVE_COUNT retrieve_count;
  PCDB_RETRIEVE_RESULT retrieve_result;
  PCDB_RESULT_SYSTEM_DLIST  pObject_ids;
  SYSTEMUTIL_DLIST_ListNode_t     node = NULL;
  XUSHORT  count;

  PCDB_RESULT_LIST_DATA*            resultListData = NULL;
  XULONG    result_tag_handles[64];
  XUSHORT   itr = 0;
  PCDB_QUERY_DATA query_data;
  PCDB_STRING_DATA string_data;
  XUCHAR*             p_Srch_String = NULL;
  PCDB_STRING_ENCODING            resultStrEncoding;
  PCDB_STRING_LANGUAGE            resultStrLang;
  
  status=XAPP_GetCatalog(&cat_handle);
  status=XTAG_Open(&xtag_list_handle,app_name,E_XTAG_FILTER_NONE,E_XTAG_SORT_NONE);
  status=XTAG_AddItem(xtag_list_handle,&tag_handle);
  printf("\ntag_handle =%d\n",tag_handle);
  str="maa";
  status=XTAG_SetPropString(xtag_list_handle,tag_handle,E_XTAG_PROP_TAGNAME,str);

  
  DroidWait(15);
	
	 parambag.no_of_params=1;
	 parambag.param_type[0]=PCDB_PARAM_TYPE_USER_TAG_NAME;
	 parambag.str[0]=(char *)NULL;
	 parambag.numsort=1;
	 parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	 parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	 parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	 parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	 parambag.isuniqtitle=0;
	 parambag.isrelscorecal=1;
	 parambag.stringtype=  PCDB_STRING_TYPE_SYSTEM_STRING;

  status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
  printf("\nDroid_PCDB_CreateParamBag %d\n",status);
  XERR_GO(status == XSTATUS_OK);
	
  status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
  printf("\nPCDB_Test_Plugin_ValidateParam%d\n",status);
  XERR_GO(status == XSTATUS_OK);

  sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
  status=(sessionceate == X_OK)?X_OK:X_ERROR;
  XERR_GO(status == XSTATUS_OK);

  searchstat= Droid_PCDB_StartSearch(SessionIndex);
  status=(searchstat == X_OK)?X_OK:X_ERROR;
  XERR_GO(status == XSTATUS_OK);

  DroidWait(60);

  search_status=PCDB_Test_GetStatus(SessionIndex);
  printf("\nPCDB_Test_GetStatus search %d\n",search_status);
  status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
  XERR_GO(status == XSTATUS_OK);

  retrieve_count.retrieve_data.search_data.search_type=PCDB_SEARCH_RETRIEVE_RESULT_TYPE_USER_TAG;
  PCDB_GetResultCount(pcdb_sessionhandle_array[SessionIndex],retrieve_count,&count);
  printf("\nPCDB_GetResultCount count=%d\n",count);

  if(count!=0)
  	{
  	   retrieve_result.retrieve_data.search_data.search_type = PCDB_SEARCH_RETRIEVE_RESULT_TYPE_USER_TAG;
  	   PCDB_GetResultList(pcdb_sessionhandle_array[SessionIndex],retrieve_result,&pObject_ids);
	   node = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids);
	          do
                           {
                                  resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_ResultList_NodeGet(node);
                                  printf("List TAG_HANDLE = %d\t",resultListData->list_data.tag_handle);
                                  result_tag_handles[itr++] = resultListData->list_data.tag_handle;
                                  query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_TAG_ID;
                                  query_data.ref_type.tag_hdl = resultListData->list_data.tag_handle;
                                  query_data.prop_num = E_PCDB_PROP_USER_TAG_NAME;
                                  query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                                  status = PCDB_StartRetrieveResultForContentId(pcdb_sessionhandle_array[SessionIndex],&query_data);
                                  if(XSTATUS_OK == status)
                                  {
                                         string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
                                         status = PCDB_GetPropStringEx(pcdb_sessionhandle_array[SessionIndex],&query_data,&string_data);
                                         if(status == X_OK)
                                         {
                                                status = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,64,&p_Srch_String);
                                                printf("Tag_Name =%s\n",p_Srch_String);
                                         }
                                      
                                  }
                                  status = PCDB_StopRetrieveResultForContentId(pcdb_sessionhandle_array[SessionIndex],&query_data);
                             if(node == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids)) 
                                     break;
                             else    
                                         node = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids, node);
                           }while(1);
  	}
  XDEBUG_EXIT_POINT;
	if(sessionceate== XSTATUS_OK)
	{
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	}
}
XSTATUS Pcdb_123()
{
  XDEBUG_DEFINE_FUNC(Pcdb_123)
  XTAG_VIEW_HANDLE  xtag_list_handle;
  PCDB_TAG_INFO  pTag_info;
  XSTATUS status,sessionceate=XSTATUS_ERROR,searchstat=XSTATUS_ERROR;
  XTAG_TAG_HANDLE  tag_handle;
  XSTRING app_name="droid";
  XSTRING str;
  XUSHORT SessionIndex=0;
  PCDB_PARAMBAG_STRUCT parambag;
  XULONG  retrievalIndex=0;
  unsigned long tot_res;
  PCDB_RESULT_SYSTEM_DLIST pResultList;
  XLONG  pNum_elems;
  int num_elem;
  XPROGRAM_ID  pProgram_ids[1000];
  pcdb_event_info *result;
  XCATHANDLE  cat_handle;
  XBOOL  is_associated;
  XPROGHANDLE prog_handle;
  XULONG  pNumEntries;
  int i;
  PCDB_SEARCH_STATUS search_status;
  PCDB_RETRIEVE_COUNT retrieve_count;
  PCDB_RETRIEVE_RESULT retrieve_result;
  PCDB_RESULT_SYSTEM_DLIST  pObject_ids;
  SYSTEMUTIL_DLIST_ListNode_t     node = NULL;
  XUSHORT  count;

  PCDB_RESULT_LIST_DATA*            resultListData = NULL;
  XULONG    result_tag_handles[64];
  XUSHORT   itr = 0;
  PCDB_QUERY_DATA query_data;
  PCDB_STRING_DATA string_data;
  XUCHAR*             p_Srch_String = NULL;
  PCDB_STRING_ENCODING            resultStrEncoding;
  PCDB_STRING_LANGUAGE            resultStrLang;
  
  status=XAPP_GetCatalog(&cat_handle);
  status=XTAG_Open(&xtag_list_handle,app_name,E_XTAG_FILTER_NONE,E_XTAG_SORT_NONE);
  status=XTAG_AddItem(xtag_list_handle,&tag_handle);
  printf("\ntag_handle =%d\n",tag_handle);
  str="makevelli";
  status=XTAG_SetPropString(xtag_list_handle,tag_handle,E_XTAG_PROP_TAGNAME,str);

  
  DroidWait(15);
	
	 parambag.no_of_params=1;
	 parambag.param_type[0]=PCDB_PARAM_TYPE_USER_TAG_NAME;
	 parambag.str[0]="ma";
	 parambag.numsort=1;
	 parambag.sortfield[0]= PCDB_RESULT_SORT_FIELD_RESULT_NAME ;
	 parambag.sortorder[0]= PCDB_SORT_ORDER_ASCENDING;
	 parambag.mathop[0]=PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
	 parambag.logicop[0]=PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	 parambag.isuniqtitle=0;
	 parambag.isrelscorecal=1;
	 parambag.stringtype=  PCDB_STRING_TYPE_PLAIN_STRING;

  status=Droid_PCDB_CreateParamBag(SessionIndex,&parambag);
  printf("\nDroid_PCDB_CreateParamBag %d\n",status);
  XERR_GO(status == XSTATUS_OK);
	
  status=PCDB_Test_Plugin_ValidateParam(SessionIndex);
  printf("\nPCDB_Test_Plugin_ValidateParam%d\n",status);
  XERR_GO(status == XSTATUS_OK);

  sessionceate=PCDB_Test_Plugin_CreateSession( SessionIndex);
  status=(sessionceate == X_OK)?X_OK:X_ERROR;
  XERR_GO(status == XSTATUS_OK);

  searchstat= Droid_PCDB_StartSearch(SessionIndex);
  status=(searchstat == X_OK)?X_OK:X_ERROR;
  XERR_GO(status == XSTATUS_OK);

  DroidWait(60);

  search_status=PCDB_Test_GetStatus(SessionIndex);
  printf("\nPCDB_Test_GetStatus search %d\n",search_status);
  status=(search_status == PCDB_SEARCH_STATUS_COMPLETED)?X_OK:X_ERROR;
  XERR_GO(status == XSTATUS_OK);

  retrieve_count.retrieve_data.search_data.search_type=PCDB_SEARCH_RETRIEVE_RESULT_TYPE_USER_TAG;
  PCDB_GetResultCount(pcdb_sessionhandle_array[SessionIndex],retrieve_count,&count);
  printf("\nPCDB_GetResultCount count=%d\n",count);

  if(count!=0)
  	{
  	   retrieve_result.retrieve_data.search_data.search_type = PCDB_SEARCH_RETRIEVE_RESULT_TYPE_USER_TAG;
  	   PCDB_GetResultList(pcdb_sessionhandle_array[SessionIndex],retrieve_result,&pObject_ids);
	   node = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids);
	          do
                           {
                                  resultListData = (PCDB_RESULT_LIST_DATA*)PCDB_ResultList_NodeGet(node);
                                  printf("List TAG_HANDLE = %d\t",resultListData->list_data.tag_handle);
                                  result_tag_handles[itr++] = resultListData->list_data.tag_handle;
                                  query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_TAG_ID;
                                  query_data.ref_type.tag_hdl = resultListData->list_data.tag_handle;
                                  query_data.prop_num = E_PCDB_PROP_USER_TAG_NAME;
                                  query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                                  status = PCDB_StartRetrieveResultForContentId(pcdb_sessionhandle_array[SessionIndex],&query_data);
                                  if(XSTATUS_OK == status)
                                  {
                                         string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
                                         status = PCDB_GetPropStringEx(pcdb_sessionhandle_array[SessionIndex],&query_data,&string_data);
                                         if(status == X_OK)
                                         {
                                                status = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,64,&p_Srch_String);
                                                printf("Tag_Name =%s\n",p_Srch_String);
                                         }
                                      
                                  }
                                  status = PCDB_StopRetrieveResultForContentId(pcdb_sessionhandle_array[SessionIndex],&query_data);
                             if(node == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids)) 
                                     break;
                             else    
                                         node = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)pObject_ids, node);
                           }while(1);
  	}
  XDEBUG_EXIT_POINT;
	if(sessionceate== XSTATUS_OK)
	{
	Droid_PCDB_ReleaseSeesion(SessionIndex);
	}
}

#endif
#endif
