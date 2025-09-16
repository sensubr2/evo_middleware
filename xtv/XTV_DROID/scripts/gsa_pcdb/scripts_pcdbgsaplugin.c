#include "gsa_droid.h"
#include "xtvtypes.h"
XDEBUG_DEFINE_FILE("scripts_pcdbgsaplugin.c", XTVDROID)

#ifdef XTVSER_FEATURE_PCDB
#include "scripts_pcdbgsaplugin.h"

#include "xapp.h"


XNOTIFY_PAYLOAD		notify_payload ;



XULONG channel_set[10]={101,102,110,115,116,117};



XSTATUS TestSuite_Gsaplugin(unsigned long testcase_id)
{
	XDEBUG_DEFINE_FUNC(TestSuite_Gsaplugin)
	XSTATUS status=XSTATUS_ERROR;

	
	switch(testcase_id)
		{
	case Gsaplugin_TestCase_1:
		status=Gsaplugin_20();
		break;
	
	case Gsaplugin_TestCase_2:
		status=Gsaplugin_2();
		break;
	
	case Gsaplugin_TestCase_3:
		status=Gsaplugin_3();
		break;	
	
	case Gsaplugin_TestCase_4:
		status=Gsaplugin_4();
		break;
	
	case Gsaplugin_TestCase_5:		
		status=Gsaplugin_5();
		break;

	case Gsaplugin_TestCase_6:	
		status=Gsaplugin_6();
		break;

	case Gsaplugin_TestCase_7:		
		status=Gsaplugin_7();
		break;
	
	case Gsaplugin_TestCase_8:		
		status=Gsaplugin_8();
		break;

	case Gsaplugin_TestCase_9:
		//status=Recordingtest_2sr_1();
		//Recordingtest_Future1sr_1();
		//XCatalog_addevents();
		
		status=Gsaplugin_21();
		break;

	case Gsaplugin_TestCase_10:
		//status=Gsaplugin_10();
		//status=Gsaplugin_1();
	//	printf("Droid Gsaplugin_TestCase_10 status=%d\n",status);
		status=Gsaplugin_25();
		break;

	case Gsaplugin_TestCase_11:
		status=Gsaplugin_11();
		break;

	case Gsaplugin_TestCase_12:
		status=Gsaplugin_12();
		break;
		
	case Gsaplugin_TestCase_13:
		status=Gsaplugin_13();
		break;
		
	case Gsaplugin_TestCase_14:
		status=Gsaplugin_14();
		break;
		
	case Gsaplugin_TestCase_15:
		status=Gsaplugin_15();
		break;
	#if 0	
	case Gsaplugin_TestCase_16:
		status=Gsaplugin_16();
		break;
		
	case Gsaplugin_TestCase_17:
		status=Gsaplugin_17();
		break;
		
	case Gsaplugin_TestCase_18:
		status=Gsaplugin_18();
		break;
		
	case Gsaplugin_TestCase_19:
		status=Gsaplugin_19();
		break;
		
	case Gsaplugin_TestCase_20:
		status=Gsaplugin_20();
		break;
		
	case Gsaplugin_TestCase_21:
		
	case Gsaplugin_TestCase_22:
	case Gsaplugin_TestCase_23:
	case Gsaplugin_TestCase_24:
	case Gsaplugin_TestCase_25:
	case Gsaplugin_TestCase_26:
	case Gsaplugin_TestCase_27:
	case Gsaplugin_TestCase_28:
	case Gsaplugin_TestCase_29:
	case Gsaplugin_TestCase_30:
	case Gsaplugin_TestCase_31:
	case Gsaplugin_TestCase_32:
	case Gsaplugin_TestCase_33:
	case Gsaplugin_TestCase_34:
	case Gsaplugin_TestCase_35:
	case Gsaplugin_TestCase_36:
	case Gsaplugin_TestCase_37:
	case Gsaplugin_TestCase_38:
#endif
	default:
		break;
		}

XDEBUG_EXIT_POINT;
	return status;

}


/*****************************************************************************/
/*	 Gsaplugin_1() :	Full word search 

	 Note	        :    Catalog entries are NOT deleted before running the script.
	 			      XCatalog_addevents function is run before this script is run so that event are recorded and have specific property values.

	 Steps		 :     a)Create a parambag for event name search "Home Survival"
	 				b)Start search
	 				c)Retrieve results
	 				d)Validate results

	 Expected 	 :	expected total_result=1
	 	 				

/*****************************************************************************/

XUSHORT Gsaplugin_1()

{
	XDEBUG_DEFINE_FUNC(Gsaplugin_1)
	XUSHORT status=1;
	XUSHORT  SessionIndex=0;
	int testcaseid=Gsaplugin_TestCase_1;
	uint32_t retrieval_index=0;
	uint32_t pNum_elems=1;
	GSA_API_STATUS gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_STATUS gsa_pluginstatus=GSA_PLUGIN_STATUS_NOT_OK;
	GSA_PLUGIN_SEARCH_STATUS search_status;
	GSA_RESULT_ELEM gsaresultelem;
	int searchcase=0;
	int tot_results=0;
	
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,testcaseid,searchcase,NULL);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);
	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	
	if (gsa_pluginstatus!=GSA_PLUGIN_STATUS_OK)
	return X_ERROR;
		
	}

	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartSearch(SessionIndex);
	printf("snigdha Droid_GSA_StartSearch =%d\n",gsa_pluginstatus);	
		}
    DroidWait (120);
	search_status=GSA_Test_GetStatus(SessionIndex);
	
	/*if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
		{
	gsa_pluginstatus=Droid_GSA_RetrieveSearchResults(SessionIndex,retrieval_index,&pNum_elems,&gsaresultelem);
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	//Droid_GSA_PrintSearchResultElement (&gsaresultelem);
	//status=Droid_GSA_ValidateSearchResult(testcaseid,&gsaresultelem);
	
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	//Droid_GSA_PrintSearchResultElement (&gsaresultelem);
		
	  }*/
	tot_results=GSA_Test_GetTotResultNum(SessionIndex);
	printf("snigdha Droid_GSA_TotresultNum =%d\n",tot_results);	
	if((search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED) & (tot_results >0))
	{
	gsa_pluginstatus=Droid_GSA_RetrieveSearchResults(SessionIndex,retrieval_index,&pNum_elems,&gsaresultelem);
	
		}
		
	/* return result validation status*/
	XDEBUG_EXIT_POINT;
	return status;
}

XUSHORT Gsaplugin_2()

{
	XDEBUG_DEFINE_FUNC(Gsaplugin_2)
	XUSHORT status=1;
	XUSHORT  SessionIndex=0;
	int testcaseid=Gsaplugin_TestCase_2;
	uint32_t retrieval_index=0;
	uint32_t pNum_elems=1;
	GSA_API_STATUS gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_STATUS gsa_pluginstatus=GSA_PLUGIN_STATUS_NOT_OK;
	GSA_PLUGIN_SEARCH_STATUS search_status;
	GSA_RESULT_ELEM gsaresultelem;
	int searchcase=1;
	

	
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,testcaseid,searchcase,NULL);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);
	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}

	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartSearch(SessionIndex);
	printf("snigdha Droid_GSA_StartSearch =%d\n",gsa_pluginstatus);	
		}
    DroidWait (180);
	search_status=GSA_Test_GetStatus(SessionIndex);
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
		{
	gsa_pluginstatus=Droid_GSA_RetrieveSearchResults(SessionIndex,retrieval_index,&pNum_elems,&gsaresultelem);
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	//Droid_GSA_PrintSearchResultElement (&gsaresultelem);
	status=Droid_GSA_ValidateSearchResult(testcaseid,&gsaresultelem);
	
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	Droid_GSA_PrintSearchResultElement (&gsaresultelem);
		
	  }
	/* return result validation status*/
	XDEBUG_EXIT_POINT;
	return status;
}

XUSHORT Gsaplugin_3()

{
	XDEBUG_DEFINE_FUNC(Gsaplugin_3)

	XUSHORT status=1;
	XUSHORT  SessionIndex=0;
	int testcaseid=Gsaplugin_TestCase_3;
	uint32_t retrieval_index=0;
	uint32_t pNum_elems=1;
	GSA_API_STATUS gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_STATUS gsa_pluginstatus=GSA_PLUGIN_STATUS_NOT_OK;
	GSA_PLUGIN_SEARCH_STATUS search_status;
	GSA_RESULT_ELEM gsaresultelem;
	int searchcase=3;
	

	
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,testcaseid,searchcase,NULL);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);
	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}

	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartSearch(SessionIndex);
	printf("snigdha Droid_GSA_StartSearch =%d\n",gsa_pluginstatus);	
		}
    DroidWait (180);
	search_status=GSA_Test_GetStatus(SessionIndex);
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
		{
	gsa_pluginstatus=Droid_GSA_RetrieveSearchResults(SessionIndex,retrieval_index,&pNum_elems,&gsaresultelem);
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	//Droid_GSA_PrintSearchResultElement (&gsaresultelem);
	status=Droid_GSA_ValidateSearchResult(testcaseid,&gsaresultelem);
	
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	Droid_GSA_PrintSearchResultElement (&gsaresultelem);
		
	  }
	
	XDEBUG_EXIT_POINT;
	return status;
}
/*****************************************************************************/
/*	  Gsaplugin_4() :	Search partial whole word .
					Search String:Survi
	 Expected 	 :	Validation Passes.return status GSA_PLUGIN_STATUS_OK
	 				StartSearch  success.return status GSA_PLUGIN_STATUS_OK
	 				Search status :GSA_PLUGIN_SEARCH_STATUS_COMPLETED
	 				Total results:0

/*****************************************************************************/

XUSHORT Gsaplugin_4()

{
	XDEBUG_DEFINE_FUNC(Gsaplugin_4)
		
	XUSHORT status=1;
	XUSHORT  SessionIndex=0;
	int testcaseid=Gsaplugin_TestCase_4;
	uint32_t retrieval_index=0;
	uint32_t pNum_elems=1;
	GSA_API_STATUS gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_STATUS gsa_pluginstatus=GSA_PLUGIN_STATUS_NOT_OK;
	GSA_PLUGIN_SEARCH_STATUS search_status;
	uint32_t total_result;	
	GSA_RESULT_ELEM gsaresultelem;
	int searchcase=4;

	
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,testcaseid,searchcase,NULL);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);
	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}

	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartSearch(SessionIndex);
	printf("snigdha Droid_GSA_StartSearch =%d\n",gsa_pluginstatus);	
		}
    DroidWait (180);
	search_status=GSA_Test_GetStatus(SessionIndex);
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
	{

	total_result=GSA_Test_GetTotResultNum(SessionIndex);
	status=(total_result == 0)?XSTATUS_OK:X_ERROR;
		
	}
	
	XDEBUG_EXIT_POINT;
	return status;
}


XUSHORT Gsaplugin_5()

{
	XDEBUG_DEFINE_FUNC(Gsaplugin_5)
		
	XUSHORT status=1;
	XUSHORT  SessionIndex=0;
	int testcaseid=Gsaplugin_TestCase_5;
	uint32_t retrieval_index=0;
	uint32_t pNum_elems=1;
	GSA_API_STATUS gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_STATUS gsa_pluginstatus=GSA_PLUGIN_STATUS_NOT_OK;
	GSA_PLUGIN_SEARCH_STATUS search_status;
	GSA_RESULT_ELEM gsaresultelem;
	int searchcase=5;

	
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,testcaseid,searchcase,NULL);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);
	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}

	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartSearch(SessionIndex);
	printf("snigdha Droid_GSA_StartSearch =%d\n",gsa_pluginstatus);	
		}
    DroidWait (180);
	search_status=GSA_Test_GetStatus(SessionIndex);
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
		{
	gsa_pluginstatus=Droid_GSA_RetrieveSearchResults(SessionIndex,retrieval_index,&pNum_elems,&gsaresultelem);
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	//Droid_GSA_PrintSearchResultElement (&gsaresultelem);
	status=Droid_GSA_ValidateSearchResult(testcaseid,&gsaresultelem);
	
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	Droid_GSA_PrintSearchResultElement (&gsaresultelem);
		
	  }
	
	XDEBUG_EXIT_POINT;
	return status;

}


XUSHORT Gsaplugin_6()

{
	XDEBUG_DEFINE_FUNC(Gsaplugin_6)

	XUSHORT status=1;
	XUSHORT  SessionIndex=0;
	int testcaseid=Gsaplugin_TestCase_6;
	uint32_t retrieval_index=0;
	uint32_t pNum_elems=1;
	GSA_API_STATUS gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_STATUS gsa_pluginstatus=GSA_PLUGIN_STATUS_NOT_OK;
	GSA_PLUGIN_SEARCH_STATUS search_status;
	int searchcase=6;
	GSA_RESULT_ELEM gsaresultelem;
	

	
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,testcaseid,searchcase,NULL);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);
	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}

	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartSearch(SessionIndex);
	printf("snigdha Droid_GSA_StartSearch =%d\n",gsa_pluginstatus);	
		}
    DroidWait (180);
	search_status=GSA_Test_GetStatus(SessionIndex);
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
		{
	gsa_pluginstatus=Droid_GSA_RetrieveSearchResults(SessionIndex,retrieval_index,&pNum_elems,&gsaresultelem);
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	//Droid_GSA_PrintSearchResultElement (&gsaresultelem);
	status=Droid_GSA_ValidateSearchResult(testcaseid,&gsaresultelem);
	
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	Droid_GSA_PrintSearchResultElement (&gsaresultelem);
		
	  }
	
	XDEBUG_EXIT_POINT;
	return status;

}
/*****************************************************************************/
/*	
	Gsaplugin_7:Testcase chceks if a failed event is searched
	Expected:SAM_IsInitialised returns XTRUE

*/
/*****************************************************************************/  
XUSHORT Gsaplugin_7()

{
	XDEBUG_DEFINE_FUNC(Gsaplugin_7)
	XUSHORT status=1;
	XUSHORT  SessionIndex=0;
	int testcaseid=Gsaplugin_TestCase_7;
	uint32_t retrieval_index=0;
	uint32_t pNum_elems=1;
	GSA_API_STATUS gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_STATUS gsa_pluginstatus=GSA_PLUGIN_STATUS_NOT_OK;
	GSA_PLUGIN_SEARCH_STATUS search_status;
	GSA_RESULT_ELEM gsaresultelem;
	uint32_t total_result;
	int searchcase=7;

	
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,testcaseid,searchcase,NULL);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);
	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}

	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartSearch(SessionIndex);
	printf("snigdha Droid_GSA_StartSearch =%d\n",gsa_pluginstatus);	
		}
    DroidWait (180);
	search_status=GSA_Test_GetStatus(SessionIndex);
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
		{

	 total_result=GSA_Test_GetTotResultNum(SessionIndex);
	gsa_pluginstatus=Droid_GSA_RetrieveSearchResults(SessionIndex,retrieval_index,&pNum_elems,&gsaresultelem);
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	//Droid_GSA_PrintSearchResultElement (&gsaresultelem);
	status=Droid_GSA_ValidateSearchResult(testcaseid,&gsaresultelem);
	
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	Droid_GSA_PrintSearchResultElement (&gsaresultelem);
		
	  }
	
	XDEBUG_EXIT_POINT;
	return status;

}

/*****************************************************************************/
/*	  Gsaplugin_8() :	Tests validation for NULL string
	 Expected 	 :	Validation should fail.EXpected return status GSA_STATUS_NOT_OK 

/*****************************************************************************/

XUSHORT Gsaplugin_8()

{
	XDEBUG_DEFINE_FUNC(Gsaplugin_8)
	XUSHORT 			status=1;
	XUSHORT  			SessionIndex=0;
	int					testcaseid=Gsaplugin_TestCase_8;
	GSA_PLUGIN_STATUS   gsa_pluginstatus=GSA_PLUGIN_STATUS_OK;
	GSA_API_STATUS 		gsa_status =GSA_STATUS_NOT_OK;
	int searchcase=8;

	
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,testcaseid,searchcase,NULL);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);
	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}

	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK)
		status=X_ERROR;
	else
		status=X_OK;
		
	  	
	XDEBUG_EXIT_POINT;
	return status;
}

/*****************************************************************************/
/*	 Gsaplugin_9() :	Tests if recording event is returned in sercah result

	 Note	        :    Catalog entries are deleted in SCRIPT_InitTest

	 Steps		 :     a)Book a current recording
	 				b)Get the event name
	 				c)Set the parambag for event name search
	 				d)search

	 Expected 	 :	Recording events should not be returned in sercah result .
	 				expected total_results=0
	 	 				

/*****************************************************************************/

XUSHORT Gsaplugin_9()
{
	XDEBUG_DEFINE_FUNC(Gsaplugin_2)
		
	XUSHORT 					status=X_ERROR;
	XUSHORT  					SessionIndex=0;
	int							testcaseid=Gsaplugin_TestCase_9;
	GSA_PLUGIN_STATUS  			gsa_pluginstatus=GSA_PLUGIN_STATUS_OK;
	GSA_API_STATUS 				gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_SEARCH_STATUS 	search_status;
	XBOOL 						do_commit;
	int							i=0;
	int 						delta=0;
	int 						prog_handle=0;
	XCATHANDLE 					cat_handle;
	int 						tot_results;
	uint32_t 					pNum_elems=1;
	uint32_t 					retrieval_index=0;
	XSTATUS 					stat;
	int 						timeout=10000;
	XSTATUS 					notify_stat;
	XBOOL 						* conflict_exists=XFALSE;
	int 						timedepth=2;
	XDURATION 					duration ;
	XUCHAR  					string[PCDB_MAX_EVENT_NAME_LENGTH];
		int searchcase=0;		
			
		
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
	}

	Initialise_Script();
	XAPP_SETUP_SetEndRecordGuardTime(0) ;

	
	/* Book first recording */
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Book for recording event[1] at start_time=T0+[0]min on channel[101] */\">");
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_set[i], delta,	&progs_handles.progs[prog_handle], 0); 
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat|= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	DroidWait (60);

	stat=XAPP_CTLG_GetPropString ( progs_handles.progs[prog_handle],E_XCATALOG_PROP_EVENT_NAME,string);
	
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,testcaseid,searchcase,string);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);
	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}
	
	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartSearch(SessionIndex);
	printf("snigdha Droid_GSA_StartSearch =%d\n",gsa_pluginstatus); 
		}
	//DroidWait (30);
	search_status=GSA_Test_GetStatus(SessionIndex);
	
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
	{

	tot_results=GSA_Test_GetTotResultNum(SessionIndex);
	printf("GSA_Test_GetTotResultNum =%d\n",tot_results);
	if(tot_results == 0)
		status=X_OK;
	else
		status=X_ERROR;
		
		
	}
		
	  	
	XDEBUG_EXIT_POINT;
	return status;
}
/*****************************************************************************/
/*	 Gsaplugin_10() :	Tests  recorded event is returned in sercah result after the recording finishes

        Note	        :    Catalog entries are deleted in SCRIPT_InitTest

	 Steps		 :     a)Book a current recording
	 				b)Set the parambag 
	 				c)search
	 				d)Get the num of results returned [expected total_results=0]
	 				e)Wait till event recording gets over .
	 				f)Search
	 				g)d)Get the num of results returned 
	 				h)Validate the result found
	 				

	 Expected 	 :	Result Validation passes 
	 	 				

/*****************************************************************************/

XUSHORT Gsaplugin_10()
{
	XDEBUG_DEFINE_FUNC(Gsaplugin_10)

	XUSHORT 			status=X_OK;
	XUSHORT  			SessionIndex=0;
	int					testcaseid=Gsaplugin_TestCase_10;
	GSA_PLUGIN_STATUS   gsa_pluginstatus=GSA_PLUGIN_STATUS_OK;
	GSA_API_STATUS 		gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_SEARCH_STATUS search_status;
	XBOOL do_commit;
	int i=1;
	int delta=0;
	int prog_handle=0;
	XCATHANDLE cat_handle;
	int tot_results;
	uint32_t pNum_elems=1;
	uint32_t retrieval_index=0;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	XBOOL * conflict_exists=XFALSE;
	int timedepth=2;
	XDURATION duration ;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	XUCHAR  string[PCDB_MAX_EVENT_NAME_LENGTH];	
	MWARE_TIME current_time;
		int searchcase=0;		
		
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
	}

	Initialise_Script();
	XAPP_SETUP_SetEndRecordGuardTime(0) ;

	
	/* Book first recording */
	GetEventstartEndTime( channel_set[i],delta ,&starttime,&endtime);
	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Book for recording event[1] at start_time=T0+[0]min on channel[102] */\">");
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_set[i], delta,	&progs_handles.progs[prog_handle], 0); 
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	stat=XAPP_CTLG_GetPropString ( progs_handles.progs[prog_handle],E_XCATALOG_PROP_EVENT_NAME,string);
	
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,testcaseid,searchcase,string);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);
	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}
	
	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartSearch(SessionIndex);
	printf("snigdha Droid_GSA_StartSearch =%d\n",gsa_pluginstatus); 
		}
	DroidWait (180);
	search_status=GSA_Test_GetStatus(SessionIndex);
	
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
	{

	tot_results=GSA_Test_GetTotResultNum(SessionIndex);
	printf("GSA_Test_GetTotResultNum =%d\n",tot_results);
	if(tot_results == 0)
		status |=X_OK;
	else
		status |=X_ERROR;
	}
	
	if(status == X_OK)
		{
	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	stat =XAPP_SETUP_GetEndRecordGuardTime ( &duration  );
	waittime=(endtime-current_time.time)+ duration/1000;
		
	if(waittime >0)
	DroidWait(waittime);

	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	if(stat ==X_OK)
		{
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,testcaseid,searchcase,string);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);

	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}
		
	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartSearch(SessionIndex);
	printf("snigdha Droid_GSA_StartSearch =%d\n",gsa_pluginstatus); 
		}

//	DroidWait (180);

	X_NDS_OS_Time_Delay ( 3000 ) ;

	search_status=GSA_Test_GetStatus(SessionIndex);
	
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
	{

	tot_results=GSA_Test_GetTotResultNum(SessionIndex);
	printf("GSA_Test_GetTotResultNum =%d\n",tot_results);
	if(tot_results == 1)
		status |=X_OK;
	else
		status |=X_ERROR;
	}

	}
	

	}
		
		
	XDEBUG_EXIT_POINT;
	return status;
}
/*****************************************************************************/
/*	 Gsaplugin_11() :	Tests if failed event is returned in search result

	 Note	        :    Catalog entries are deleted in SCRIPT_InitTest

	 Steps		 :     a)Book a current recording
	 				b)Get the event name
	 				c)Set the parambag for event name search
	 				d)search

	 Expected 	 :	Recording events should not be returned in sercah result .
	 				expected total_results=0
	 	 				

/*****************************************************************************/

XUSHORT Gsaplugin_11()
{
	XDEBUG_DEFINE_FUNC(Gsaplugin_11)
		
	XUSHORT 			status=X_OK;
	XUSHORT  			SessionIndex=0;
	int					testcaseid=Gsaplugin_TestCase_11;
	GSA_PLUGIN_STATUS   gsa_pluginstatus=GSA_PLUGIN_STATUS_OK;
	GSA_API_STATUS 		gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_SEARCH_STATUS search_status;
	XBOOL do_commit;
	int i=1;
	int delta=0;
	int prog_handle=0;
	XCATHANDLE cat_handle;
	int tot_results;
	uint32_t pNum_elems=1;
	uint32_t retrieval_index=0;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	XBOOL * conflict_exists=XFALSE;
	int timedepth=2;
	XUCHAR  string;		
		int searchcase=0;		
		
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
	}

	Initialise_Script();
	

	
	/* Book a recording in the past so that its failed */

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Book for recording event[1] at start_time=T0+[0]min on channel[102] */\">");
	stat|= XAPP_CTLG_BookRecordingAtDelta (channel_set[i], delta,	&progs_handles.progs[prog_handle], 0); 
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	
//	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_RECORD_FAIL, 0, &notify_payload ) ;
	//stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	stat=XAPP_CTLG_GetPropString ( progs_handles.progs[prog_handle],E_XCATALOG_PROP_EVENT_NAME,&string);
	
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,testcaseid,searchcase,&string);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);
	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}
	
	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartSearch(SessionIndex);
	printf("snigdha Droid_GSA_StartSearch =%d\n",gsa_pluginstatus); 
		}
	DroidWait (180);
	search_status=GSA_Test_GetStatus(SessionIndex);
	
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
	{

	tot_results=GSA_Test_GetTotResultNum(SessionIndex);
	if(tot_results == 0)
		status |=X_OK;
	else
		status |=X_ERROR;
	}
	
	
		
	XDEBUG_EXIT_POINT;
	return status;
}

/*****************************************************************************/
/*	 Gsaplugin_12() :	Tests if a reminder event is returned in search result

	 Note	        :    Catalog entries are deleted in SCRIPT_InitTest

	 Steps		 :     a)Book a reminder 
	 				b)Get the event name
	 				c)Set the parambag for event name search
	 				d)search

	 Expected 	 :	Reminder events should not be returned in search result .
	 				expected total_results=0
	 	 				

/*****************************************************************************/

XUSHORT Gsaplugin_12()
{
	XDEBUG_DEFINE_FUNC(Gsaplugin_12)
		
	XUSHORT 			status=X_OK;
	XUSHORT  			SessionIndex=0;
	int					testcaseid=Gsaplugin_TestCase_12;
	GSA_PLUGIN_STATUS   gsa_pluginstatus=GSA_PLUGIN_STATUS_OK;
	GSA_API_STATUS 		gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_SEARCH_STATUS search_status;
	XBOOL do_commit;
	int i=1;
	int delta=5;
	int prog_handle=0;
	XCATHANDLE cat_handle;
	int tot_results;
	uint32_t pNum_elems=1;
	uint32_t retrieval_index=0;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	XBOOL * conflict_exists=XFALSE;
	int timedepth=2;
	XUCHAR  string;		
			
		int searchcase=0;	
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
	}

	Initialise_Script();


	
	/* Book a recording in the past so that its failed */

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Book for recording event[1] at start_time=T0+[0]min on channel[102] */\">");
	stat|=  XAPP_CTLG_BookReminderAtDelta (channel_set[i], delta,	&progs_handles.progs[prog_handle]); 
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	
//	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_RECORD_FAIL, 0, &notify_payload ) ;
	//stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	stat=XAPP_CTLG_GetPropString ( progs_handles.progs[prog_handle],E_XCATALOG_PROP_EVENT_NAME,&string);
	
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,testcaseid,searchcase,&string);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);
	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}
	
	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartSearch(SessionIndex);
	printf("snigdha Droid_GSA_StartSearch =%d\n",gsa_pluginstatus); 
		}
	DroidWait (180);
	search_status=GSA_Test_GetStatus(SessionIndex);
	
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
	{

	tot_results=GSA_Test_GetTotResultNum(SessionIndex);
	if(tot_results == 0)
		status |=X_OK;
	else
		status |=X_ERROR;
	}
	
	
		
	XDEBUG_EXIT_POINT;
	return status;
}

/*****************************************************************************/
/*	 Gsaplugin_13() :	Tests if a reminded event is returned in search result

	 Note	        :    Catalog entries are deleted in SCRIPT_InitTest

	 Steps		 :     a)Book a reminder .wait until the reminder notification comes
	 				b)Get the event name
	 				c)Set the parambag for event name search
	 				d)search

	 Expected 	 :	Reminded events should not be returned in search result .
	 				expected total_results=0
	 	 				

/*****************************************************************************/

XUSHORT Gsaplugin_13()
{
	XDEBUG_DEFINE_FUNC(Gsaplugin_13)

	XUSHORT 			status=X_OK;
	XUSHORT  			SessionIndex=0;
	int					testcaseid=Gsaplugin_TestCase_13;
	GSA_PLUGIN_STATUS   gsa_pluginstatus=GSA_PLUGIN_STATUS_OK;
	GSA_API_STATUS 		gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_SEARCH_STATUS search_status;
	XBOOL do_commit;
	int i=1;
	int delta=5;
	int prog_handle=0;
	XCATHANDLE cat_handle;
	int tot_results;
	uint32_t pNum_elems=1;
	uint32_t retrieval_index=0;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	XBOOL * conflict_exists=XFALSE;
	int timedepth=2;
	XUCHAR  string;		
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	MWARE_TIME current_time;
	int searchcase=0;	
		
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
	}

	Initialise_Script();
	XAPP_SETUP_SetEndRecordGuardTime(0) ;

	
	/* Book a recording in the past so that its failed */
	GetEventstartEndTime( channel_set[i],delta ,&starttime,&endtime);

	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Book for recording event[1] at start_time=T0+[0]min on channel[102] */\">");
	stat|=  XAPP_CTLG_BookReminderAtDelta (channel_set[i], delta,	&progs_handles.progs[prog_handle]); 
	stat|= XAPP_RCM_DiskBooking (progs_handles.progs[prog_handle], &conflict_exists); 
	stat |= XAPP_RCM_TunerBooking (progs_handles.progs[prog_handle], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	do_commit=XTRUE;   
	stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[prog_handle], do_commit); 
	progs_handles.num_progs++; 
	
	stat = XAPP_SCHED_GetCurrentTime (&current_time);
	waittime=(starttime-current_time.time);
	printf("waittime is =%d\n",waittime);

	if(waittime >0)
	DroidWait(waittime-1);

	SCRIPT_SetNotifyPayload ( 0, E_XCATALOG_NOTIFY_PROGRAM_REMINDER, 0, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

	stat=XAPP_CTLG_GetPropString ( progs_handles.progs[prog_handle],E_XCATALOG_PROP_EVENT_NAME,&string);
	
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,testcaseid,searchcase,&string);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);
	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}
	
	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartSearch(SessionIndex);
	printf("snigdha Droid_GSA_StartSearch =%d\n",gsa_pluginstatus); 
		}
	DroidWait (180);
	search_status=GSA_Test_GetStatus(SessionIndex);
	
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
	{

	tot_results=GSA_Test_GetTotResultNum(SessionIndex);
	if(tot_results == 0)
		status |=X_OK;
	else
		status |=X_ERROR;
	}
	
	
		
	XDEBUG_EXIT_POINT;
	return status;
}

/*****************************************************************************/
/*	 Gsaplugin_14() :	Search when catalog is empty 

	 Note	        :    Catalog entries are deleted in SCRIPT_InitTest

	 Steps		 :    	c)Set the parambag for event name search
	 				d)search

	 Expected 	 :	expected total_results=0
	 	 				

/*****************************************************************************/

XUSHORT Gsaplugin_14()
{
	XDEBUG_DEFINE_FUNC(Gsaplugin_14)

	XUSHORT 			status=X_OK;
	XUSHORT  			SessionIndex=0;
	int					testcaseid=Gsaplugin_TestCase_14;
	GSA_PLUGIN_STATUS   gsa_pluginstatus=GSA_PLUGIN_STATUS_OK;
	GSA_API_STATUS 		gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_SEARCH_STATUS search_status;
	XBOOL do_commit;
	int i=1;
	int delta=5;
	int prog_handle=0;
	XCATHANDLE cat_handle;
	int tot_results;
	uint32_t pNum_elems=1;
	uint32_t retrieval_index=0;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
	XBOOL * conflict_exists=XFALSE;
	int timedepth=2;
	XULONG starttime;
	XULONG endtime;
	XULONG waittime;
	MWARE_TIME current_time;
	int searchcase=0;
		
	stat= SCRIPT_InitTest ( 5,	XTRUE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
	}

	Initialise_Script();
	XAPP_SETUP_SetEndRecordGuardTime(0) ;

	
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,testcaseid,searchcase,NULL);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);
	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}
	
	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartSearch(SessionIndex);
	printf("snigdha Droid_GSA_StartSearch =%d\n",gsa_pluginstatus); 
		}
	DroidWait (180);
	search_status=GSA_Test_GetStatus(SessionIndex);
	
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
	{

	tot_results=GSA_Test_GetTotResultNum(SessionIndex);
	if(tot_results == 0)
		status |=X_OK;
	else
		status |=X_ERROR;
	}
	
	
		
	XDEBUG_EXIT_POINT;
	return status;
}

/*****************************************************************************/
/*	 Gsaplugin_15() :	Search on RB events 

	 Note	        :    Catalog entries are deleted in SCRIPT_InitTest

	 Steps		 :    	c)Set the parambag for event name search
	 				d)search

	 Expected 	 :	expected total_results=0
	 	 				

/*****************************************************************************/

XUSHORT Gsaplugin_15()
{
	XDEBUG_DEFINE_FUNC(Gsaplugin_15)

	XSTATUS test_status=X_ERROR;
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
	int searchcase=0;
	
	
	stat|= XAPP_AUTO_GetTimeCorrection (5, &time_correction);
	printf("time_correction is =%d\n",time_correction);
		
	
	stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
	}
	Initialise_Script();
	XAPP_SETUP_SetEndRecordGuardTime   ( 0 ) ;
	
			
			if(stat == XSTATUS_OK)
				{
			XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live view in channel[101]*/\">");
			stat=XAPP_LIVE_Viewing(101);			
				}
	
			if(stat ==XSTATUS_OK)
				{
			//	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= start review buffer in channel[101]*/\">");
			//	stat = XAPP_RB_Start();  
			//	DroidWait(120);//wait for 2 mins
			//	XAPP_Debug (XAPP_REPORT, "wating over");
			GetEventstartEndTime( 101,delta ,&starttime,&endtime);
			
			XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Book for recording event[1] at start_time=T0+[0]min on channel[101] */\">");
			stat|= XAPP_CTLG_BookRecordingAtDelta (101, delta,	&progs_handles.progs[0], 0); 
			progs_handles.num_progs++; 
		
	
			stat|= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 
			stat |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
			do_commit=XTRUE;   
			stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 
			}
	
			stat = XAPP_SCHED_GetCurrentTime (&current_time);
			stat =XAPP_SETUP_GetEndRecordGuardTime ( &duration	);
			waittime=(endtime-current_time.time)+ duration/1000;
			printf("waittime is =%d\n",waittime);
			
	
			
				
			SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
			stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
	  
			if(waittime >0)
			DroidWait(waittime);
	
			SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD, 0, &notify_payload ) ;
			stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
			
			printf("waittime is =%d\n",waittime);
			printf("waittime is =%d\n",waittime);
			
			//DroidWait(60);
			//if(stat == XSTATUS_OK)
				{
			//XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live view in channel[101]*/\">");
			//stat=XAPP_LIVE_Viewing(101);			
			//printf("live veiw ststua=%d\n",stat);
				}
					
			if(stat ==X_OK)
				test_status =X_OK;
			else
				test_status =X_ERROR;
						
		
			XDEBUG_EXIT_POINT;
			return test_status;

}

XUSHORT Gsaplugin_20()
{
	XDEBUG_DEFINE_FUNC(Gsaplugin_20)
	
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	int testcaseid=Gsaplugin_TestCase_20;
	uint32_t pNum_elems=1;
	GSA_API_STATUS gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_STATUS gsa_pluginstatus=GSA_PLUGIN_STATUS_NOT_OK;
	GSA_PLUGIN_SEARCH_STATUS search_status;
	int searchcase=0;
	uint32_t retrieval_index=0;
	GSA_AUTOCOMPLETE_RESULT_ELEMENT gsaresultelem;
	SYSTEMUTIL_DLIST_ListNode_t *save_node=NULL;
	int tot_res=0;

	
	
	gsa_status=Droid_GSA_CreateParamBag_Autocomp(SessionIndex,testcaseid);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);

	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_AUTOCOMPLETE);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}

	
	gsa_pluginstatus=Droid_GSA_CreateAutoCompleteSession(SessionIndex);
	printf("snigdha Droid_GSA_CreateAutoCompleteSession =%d\n",gsa_pluginstatus);	
	
	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartAutoComp("102",SessionIndex);
	
	printf("snigdha Droid_GSA_StartAutoComp =%d\n",gsa_pluginstatus);	
		}
    DroidWait (60);
	tot_res=GSA_Test_GetTotAutoCompResultNum(SessionIndex);

	while (retrieval_index <tot_res){
	Droid_GSA_RetrieveAutoCompResults(SessionIndex,retrieval_index,&gsaresultelem,save_node);
	status=Droid_GSA_PrintAutoCompResultElement (&gsaresultelem);

	retrieval_index++;
		}
	
	#if 0
	search_status=GSA_Test_GetStatus(SessionIndex);
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
		{
	gsa_pluginstatus=Droid_GSA_RetrieveSearchResults(SessionIndex,retrieval_index,&pNum_elems,&gsaresultelem);
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	//Droid_GSA_PrintSearchResultElement (&gsaresultelem);
	status=Droid_GSA_ValidateSearchResult(testcaseid,&gsaresultelem);
	
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	Droid_GSA_PrintSearchResultElement (&gsaresultelem);
		
	  }
	#endif
	/* return result validation status*/
	XDEBUG_EXIT_POINT; 
	return status;
}

XUSHORT Gsaplugin_21()
{
	XDEBUG_DEFINE_FUNC(Gsaplugin_20)
	
	XUSHORT status=X_ERROR;
	XUSHORT  SessionIndex=0;
	int testcaseid=Gsaplugin_TestCase_20;
	uint32_t retrieval_index=0;
	uint32_t pNum_elems=1;
	GSA_API_STATUS gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_STATUS gsa_pluginstatus=GSA_PLUGIN_STATUS_NOT_OK;
	GSA_PLUGIN_SEARCH_STATUS search_status;
	GSA_RESULT_ELEM gsaresultelem;
	int searchcase=0;
	
	gsa_status=Droid_GSA_CreateParamBag_Autocomp(SessionIndex,testcaseid);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);

	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_AUTOCOMPLETE);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}

	gsa_pluginstatus=Droid_GSA_CreateAutoCompleteSession(SessionIndex);
	printf("snigdha Droid_GSA_CreateAutoCompleteSession =%d\n",gsa_pluginstatus);	

	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartAutoComp("Home Survival",SessionIndex);
	
	printf("snigdha Droid_GSA_StartAutoComp =%d\n",gsa_pluginstatus);	
		}
    DroidWait (120);
	#if 0
	search_status=GSA_Test_GetStatus(SessionIndex);
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
		{
	gsa_pluginstatus=Droid_GSA_RetrieveSearchResults(SessionIndex,retrieval_index,&pNum_elems,&gsaresultelem);
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	//Droid_GSA_PrintSearchResultElement (&gsaresultelem);
	status=Droid_GSA_ValidateSearchResult(testcaseid,&gsaresultelem);
	
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	Droid_GSA_PrintSearchResultElement (&gsaresultelem);
		
	  }
	#endif
	/* return result validation status*/
	XDEBUG_EXIT_POINT; 
	return status;
}

XUSHORT Gsaplugin_25()
{
	XDEBUG_DEFINE_FUNC(Gsaplugin_25)

	XSTATUS 		      test_status=X_ERROR;
	XSTATUS				  stat,status;
	XUSHORT               SessionIndex=0;		
	int 				  timeout=10000;
	XSTATUS 			  notify_stat;
	int 				  delta=0;
	XBOOL 				  * conflict_exists=XFALSE;
	XBOOL 				  do_commit;
	MWARE_TIME 			  current_time;
	XULONG 				  starttime;
	XULONG 				  endtime;
	XULONG 				  waittime;
	XULONG 				  time_correction;
	int 				  timedepth=2;
	XDURATION 			  duration ;
	int					  num_params=1;	
	int 				  testcaseid=0;	
	GSA_API_STATUS 		  gsa_status =GSA_STATUS_NOT_OK;
	GSA_PLUGIN_STATUS     gsa_pluginstatus=GSA_PLUGIN_STATUS_OK;
	uint32_t 			  retrieval_index=0;
	uint32_t 			  pNum_elems=1;
	GSA_PLUGIN_SEARCH_STATUS search_status;
	GSA_RESULT_ELEM gsaresultelem;
	int searchcase=0;
	
	stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
	}
	gsa_status=Droid_GSA_CreateParamBag(SessionIndex,Gsaplugin_TestCase_25,searchcase,NULL);
	printf("snigdha Droid_GSA_CreateParamBag =%d\n",gsa_status);
	
	if(gsa_status == GSA_API_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_ValidateCrieteria(SessionIndex,GSA_VALIDATION_TYPE_SEARCH);
	printf("snigdha Droid_GSA_ValidateCrieteria=%d\n",gsa_pluginstatus);	}

	if(gsa_pluginstatus == GSA_PLUGIN_STATUS_OK){
	gsa_pluginstatus=Droid_GSA_StartSearch(SessionIndex);
	printf("snigdha Droid_GSA_StartSearch =%d\n",gsa_pluginstatus);	
		}
    DroidWait (180);
	search_status=GSA_Test_GetStatus(SessionIndex);
	if(search_status ==  GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
		{
	gsa_pluginstatus=Droid_GSA_RetrieveSearchResults(SessionIndex,retrieval_index,&pNum_elems,&gsaresultelem);
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	//Droid_GSA_PrintSearchResultElement (&gsaresultelem);
	status=Droid_GSA_ValidateSearchResult(testcaseid,&gsaresultelem);
	
	if((gsa_pluginstatus == GSA_PLUGIN_STATUS_OK) & (pNum_elems!=0))
	Droid_GSA_PrintSearchResultElement (&gsaresultelem);
		
					
			if(stat ==X_OK)
				test_status =X_OK;
			else
				test_status =X_ERROR;
						
		
	XDEBUG_EXIT_POINT;
	return test_status;

}
}

XUSHORT Recordingtest_1sr_1()
{	
		XDEBUG_DEFINE_FUNC(Recordingtest_1sr_1)

		XSTATUS test_status=X_ERROR;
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


		stat|= XAPP_AUTO_GetTimeCorrection (5, &time_correction);
		printf("time_correction is =%d\n",time_correction);
	

		stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 
		if (stat != XSTATUS_OK) { 
		XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
		return stat;
			}
		Initialise_Script();
		XAPP_SETUP_SetEndRecordGuardTime   ( 0 ) ;

		
		if(stat == XSTATUS_OK)
			{
		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live view in channel[101]*/\">");
		stat=XAPP_LIVE_Viewing(101);			
			}

		if(stat ==XSTATUS_OK)
			{
		//	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= start review buffer in channel[101]*/\">");
		//	stat = XAPP_RB_Start();  
		//	DroidWait(120);//wait for 2 mins
		//	XAPP_Debug (XAPP_REPORT, "wating over");
		GetEventstartEndTime( 101,delta ,&starttime,&endtime);
		
		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Book for recording event[1] at start_time=T0+[0]min on channel[101] */\">");
 		stat|= XAPP_CTLG_BookRecordingAtDelta (101, delta,  &progs_handles.progs[0], 0); 
		progs_handles.num_progs++; 
    

		stat|= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 
		stat |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
		do_commit=XTRUE;   
		stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 
		}

		stat = XAPP_SCHED_GetCurrentTime (&current_time);
		stat =XAPP_SETUP_GetEndRecordGuardTime ( &duration  );
		waittime=(endtime-current_time.time)+ duration/1000;
		printf("waittime is =%d\n",waittime);
		

		
			
		SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
		stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
  
		if(waittime >0)
		DroidWait(waittime);

		SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD, 0, &notify_payload ) ;
		stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
		
		printf("waittime is =%d\n",waittime);
  		printf("waittime is =%d\n",waittime);
		
		//DroidWait(60);
		//if(stat == XSTATUS_OK)
			{
		//XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live view in channel[101]*/\">");
		//stat=XAPP_LIVE_Viewing(101);			
		//printf("live veiw ststua=%d\n",stat);
			}
				
		if(stat ==X_OK)
			test_status =X_OK;
		else
			test_status =X_ERROR;
					
		XDEBUG_EXIT_POINT;
		return test_status;

}

XUSHORT Recordingtest_2sr_1()
{
		
		XDEBUG_DEFINE_FUNC(Recordingtest_2sr_1)		

		XSTATUS test_status=X_ERROR;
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


		stat|= XAPP_AUTO_GetTimeCorrection (5, &time_correction);
		printf("time_correction is =%d\n",time_correction);
	

		stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 
		if (stat != XSTATUS_OK) { 
		XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
		return stat;
			}
		Initialise_Script();

		
		if(stat == XSTATUS_OK)
			{
		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live view in channel[101]*/\">");
		stat=XAPP_LIVE_Viewing(101);			
			}

		if(stat ==XSTATUS_OK)
			{
		//	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= start review buffer in channel[101]*/\">");
		//	stat = XAPP_RB_Start();  
		//	DroidWait(120);//wait for 2 mins
		//	XAPP_Debug (XAPP_REPORT, "wating over");
		GetEventstartEndTime( 101,delta ,&starttime,&endtime);
		
		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Book for recording event[1] at start_time=T0+[0]min on channel[101] */\">");
 		stat|= XAPP_CTLG_BookRecordingAtDelta (101, delta,  &progs_handles.progs[0], 0); 
		progs_handles.num_progs++; 
    

		stat|= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 
		stat |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
		do_commit=XTRUE;   
		stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 

		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Book for recording event[1] at start_time=T0+[0]min on channel[102] */\">");
 		stat|= XAPP_CTLG_BookRecordingAtDelta (102, delta,  &progs_handles.progs[1], 0); 
		progs_handles.num_progs++; 
    

		stat|= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 
		stat |= XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
		do_commit=XTRUE;   
		stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 
		}

		stat = XAPP_SCHED_GetCurrentTime (&current_time);
		waittime=endtime-current_time.time;
		printf("waittime is =%d\n",waittime);
		

		
			
		SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
		stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

		if(waittime >0)
		DroidWait(waittime);
		DroidWait(60);
		if(stat == XSTATUS_OK)
			{
		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live view in channel[101]*/\">");
		stat=XAPP_LIVE_Viewing(101);			
		printf("live veiw ststua=%d\n",stat);
			}
				
		if(stat ==X_OK)
			test_status =X_OK;
		else
			test_status =X_ERROR;
					
		XDEBUG_EXIT_POINT;
		return test_status;

}

XUSHORT Recordingtest_Future1sr_1()
	{
	
	XDEBUG_DEFINE_FUNC(Recordingtest_Future1sr_1)
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	int timeout=10000;
	XSTATUS notify_stat;
			int delta=10;
			XBOOL * conflict_exists=XFALSE;
			XBOOL do_commit;
			MWARE_TIME current_time;
			XULONG starttime;
			XULONG endtime;
			XULONG waittime;
			XULONG time_correction;
			int timedepth=2;
			XDURATION duration ;
	
	
			stat|= XAPP_AUTO_GetTimeCorrection (5, &time_correction);
			printf("time_correction is =%d\n",time_correction);
		
	
			stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 
			if (stat != XSTATUS_OK) { 
			XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
			return stat;
				}
			Initialise_Script();
			XAPP_SETUP_SetEndRecordGuardTime   ( 0 ) ;
	
			
			if(stat == XSTATUS_OK)
				{
			XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live view in channel[101]*/\">");
			stat=XAPP_LIVE_Viewing(101);			
				}
	
			if(stat ==XSTATUS_OK)
				{
			//	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= start review buffer in channel[101]*/\">");
			//	stat = XAPP_RB_Start();  
			//	DroidWait(120);//wait for 2 mins
			//	XAPP_Debug (XAPP_REPORT, "wating over");
			GetEventstartEndTime( 101,delta ,&starttime,&endtime);
			
			XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Book for recording event[1] at start_time=T0+[0]min on channel[101] */\">");
			stat|= XAPP_CTLG_BookRecordingAtDelta (101, delta,	&progs_handles.progs[0], 0); 
			progs_handles.num_progs++; 
		
	
			stat|= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 
			stat |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
			do_commit=XTRUE;   
			stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 
			}
	
			stat = XAPP_SCHED_GetCurrentTime (&current_time);
			stat =XAPP_SETUP_GetEndRecordGuardTime ( &duration	);
			waittime=(endtime-current_time.time)+ duration/1000;
			printf("waittime is =%d\n",waittime);
			
	
			
				
			SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
			stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
	  
			if(waittime >0)
			DroidWait(waittime);
	
			SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_RECORD, 0, &notify_payload ) ;
			stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
			
			printf("waittime is =%d\n",waittime);
			printf("waittime is =%d\n",waittime);
			
			//DroidWait(60);
			//if(stat == XSTATUS_OK)
				{
			//XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live view in channel[101]\">");
			//stat=XAPP_LIVE_Viewing(101);			
			//printf("live veiw ststua=%d\n",stat);
				}

					
			if(stat ==X_OK)
				test_status =X_OK;
			else
				test_status =X_ERROR;
						
			XDEBUG_EXIT_POINT;
			return test_status;
	
	}



#endif
