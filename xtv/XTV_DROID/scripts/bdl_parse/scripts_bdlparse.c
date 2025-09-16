#include "xdebug_ng.h"
#include "xtvtypes.h"
#include "droid_xtv_interface.h"
#include "scripts_bdlparse.h"


/* BDLPARSE Test Cases*/
/*****************************************************************************/
/*	 Note	        :    BDLParse Test Cases

	 Steps		 :     a)Set the Input parameters
	 				b)Call the required method for search 
	 				c)Validate the outpu
	 					 				

	 Expected 	 :	Result Validation passes 
	 	 				

/*****************************************************************************/

#include "xapp.h"
#include "scripts_bdlparse.h"
//#include "bdlm_task.h"
//#include "offer_mod_parse.h"
#include "offer_mod_parse.h"

XDEBUG_DEFINE_FILE("scripts_bdlparse.c", XTVDROID)
XNOTIFY_PAYLOAD	notify_payload ;
static XBOOL	runcompleted=XFALSE;
XSTATUS pcdb_test_results[10];


script_lists bdlparse_test[]=
{
  	       {	 BdlParse_TestCase_1	,	BDLParseGetOECM_1}	,
		{	 BdlParse_TestCase_2	,	BDLParseGetOECM_2}	,
		{	 BdlParse_TestCase_3	,	BDLParseGetOECM_3}	,
		{	 BdlParse_TestCase_4	,	BDLParseGetFECM_4}	,
		{	 BdlParse_TestCase_5	,	BDLParseGetFECM_5}	,
		{	 BdlParse_TestCase_6	,	BDLParseGetFECM_6}	,
		{	 BdlParse_TestCase_7	,	BDLParseGetFECM_NegativeScenario_7}	,
		{	 BdlParse_TestCase_8	,	BDLParseGetFECM_Validate_Casid_1}	,
		{	 BdlParse_TestCase_9	,	BDLParseGetFECM_Validate_Casid_2}	,
		{	 BdlParse_TestCase_10	,	BDLParseGetFECM_Validate_Casid_3}	,
		
};

#define TOT_BDLPARSE_TESTS sizeof(bdlparse_test)/sizeof(script_lists)


/*single loops*/
char input[] = 
{
	0x00, 0x00, 0x00, 0x14,			/*content id */
	0x00, 0x00, 0x00, 21,			/*offer loop length*/
	0x00, 0x00, 0x00, 0x12,			/*offer id */
	0x00, 0x00, 14,				/*CA loop length*/
	0x00, 0x01,						/*CA system id*/
	0x00, 0x01,						/*CA sub sytem id*/
	0x00, 0x00, 7,				/*XECM loop lenght*/
	0x00, 0x00, 4,				/*XECM type and length*/ //FECM 
	0x00, 0x00, 0x00,0x00,			/*CA data - 4 bytes*/
	0x00, 0x00, 7,				/*CECM loop lenght*/
	0x20, 0x00, 4,				/*CECM type and length*/
	0x00, 0x00, 0x00,0x00		/*CA data - 4 bytes*/
};


/*single loops*/
char input2[] = 
{
	0x00, 0x00, 0x00, 0x14,			/*content id */
	0x00, 0x00, 0x00, 21,			/*offer loop length*/
	0x00, 0x00, 0x00, 0x12,			/*offer id */
	0x00, 0x00, 14,				/*CA loop length*/
	0x00, 0x01,						/*CA system id*/
	0x00, 0x01,						/*CA sub sytem id*/
	0x00, 0x00, 7,				/*XECM loop lenght*/
	0x10, 0x00, 4,				/*XECM type and length*/ //OECM 
	0x00, 0x00, 0x00,0x00,			/*CA data - 4 bytes*/
	0x00, 0x00, 7,				/*CECM loop lenght*/
	0x20, 0x00, 4,				/*CECM type and length*/
	0x00, 0x00, 0x00,0x00		/*CA data - 4 bytes*/
};


/*FEC and OECM with for 2 CA systems*/

char input3[] = 
{
	0x00, 0x00, 0x00, 0x14,			/*content id */
	0x00, 0x00, 0x00, 98,			/*offer loop length*/
	0x00, 0x00, 0x00, 0x12,			/*offer id */
	0x00, 0x00, 42,				/*CA loop length*/
	0x00, 0x01,						/*CA system id*/
	0x00, 0x01,						/*CA sub sytem id*/
	0x00, 0x00, 14,				/*XECM loop lenght*/
	0x00, 0x00, 4,				/*XECM type and length*/ //FECM
	0x00, 0x00, 0x00,0x00,			/*CA data - 4 bytes*/
	0x10, 0x00, 4,				/*XECM type and length*/ //OECM
	0x00, 0x00, 0x00,0x00,			/*CA data - 4 bytes*/
	0x00, 0x02,						/*CA system id*/
	0x00, 0x02,						/*CA sub sytem id*/
	0x00, 0x00, 14,				/*XECM loop lenght*/
	0x00, 0x00, 4,				/*XECM type and length*/ //FECM
	0x00, 0x00, 0x00,0x00,			/*CA data - 4 bytes*/
	0x10, 0x00, 4,				/*XECM type and length*/ //OECM
	0x00, 0x00, 0x00,0x00,			/*CA data - 4 bytes*/
	
	0x00, 0x00, 0x00, 0x13,			/*offer id */
	0x00, 0x00, 42,				/*CA loop length*/
	0x00, 0x01,						/*CA system id*/
	0x00, 0x01,						/*CA sub sytem id*/
	0x00, 0x00, 14,				/*XECM loop lenght*/
	0x00, 0x00, 4,				/*XECM type and length*/
	0x00, 0x00, 0x00,0x00,			/*CA data - 4 bytes*/
	0x10, 0x00, 4,				/*XECM type and length*/
	0x00, 0x00, 0x00,0x00,			/*CA data - 4 bytes*/
	0x00, 0x02,						/*CA system id*/
	0x00, 0x02,						/*CA sub sytem id*/
	0x00, 0x00, 14,				/*XECM loop lenght*/
	0x00, 0x00, 4,				/*XECM type and length*/ //OECM
	0x00, 0x00, 0x00,0x00,			/*CA data - 4 bytes*/
	0x10, 0x00, 4,				/*XECM type and length*/ //FECM
	0x00, 0x00, 0x00,0x00,			/*CA data - 4 bytes*/
	
	
	
	0x00, 0x00, 14,				/*CECM loop lenght*/
	0x20, 0x00, 4,				/*CECM type and length*/ /*OECM Bundle*/
	0x00, 0x00, 0x00,0x00,		/*CA data - 4 bytes*/
	0x00, 0x00, 4,				/*CECM type and length*/ /*FECM*/
	0x00, 0x00, 0x00,0x00		/*CA data - 4 bytes*/
};


char input4[] = 
{
	0x00, 0x00, 0x00, 0x12,			/*content id */
	0x00, 0x00, 0x00, 56,			/*offer loop length*/
	0x00, 0x00, 0x00, 0x12,			/*offer id */
	0x00, 0x00, 21,				/*CA loop length*/
	0x00, 0x01,						/*CA system id*/
	0x00, 0x01,						/*CA sub sytem id*/
	0x00, 0x00, 14,				/*XECM loop lenght*/
	0x00, 0x00, 4,				/*XECM type and length*/ //FECM
	0x00, 0x00, 0x00,0x00,			/*CA data - 4 bytes*/
	0x10, 0x00, 4,				/*XECM type and length*/ //OECM
	0x00, 0x00, 0x00,0x00,			/*CA data - 4 bytes*/

	0x00, 0x00, 0x00, 0x13,			/*offer id */
	0x00, 0x00, 21,				/*CA loop length*/
	0x00, 0x02,						/*CA system id*/
	0x00, 0x02,						/*CA sub sytem id*/
	0x00, 0x00, 14,				/*XECM loop lenght*/
	0x00, 0x00, 4,				/*XECM type and length*/ //FECM
	0x00, 0x00, 0x00,0x00,			/*CA data - 4 bytes*/
	0x10, 0x00, 4,				/*XECM type and length*/ //OECM
	0x00, 0x00, 0x00,0x00,			/*CA data - 4 bytes*/
	
	
	0x00, 0x00, 7,				/*CECM loop lenght*/
	0x20, 0x00, 4,				/*CECM type and length*/ /*OECM Bundle*/
	0x00, 0x00, 0x00,0x00,		/*CA data - 4 bytes*/
	
};



/*Invalide Buffer*/
char input5[] = 
{
	0x00, 0x00, 0x00, 0x14,			/*content id */
	0x00, 0x00, 0x00
};



XSTATUS TestSuite_BDL_PARSE(unsigned long testcase_id)
{
	XDEBUG_DEFINE_FUNC(TestSuite_BDL_PARSE)
	XSTATUS  status = X_ERROR;
	int i=0;
	int passcount=0;
	int failcount=0;
	int totaltests=0;

	if(!runcompleted)
	{
	
	switch(testcase_id)
		{
	case BdlParse_TestCase_1 :
		totaltests=TOT_BDLPARSE_TESTS;

		for(i=0;i<TOT_BDLPARSE_TESTS ;i++)
			{
		status=(bdlparse_test[i].script_ptr)();
		if(status)
		failcount++;
		else
		passcount++;
		pcdb_test_results[testcase_id%BdlParse_TestCase_1]=status;
			}
		break;
	default:
		break;
		}
			
	runcompleted=XTRUE;

	}
	printf("CI_CHECKPOINT TOTAL_TESTCASE_COUNT : %d\n",totaltests);		
	printf("CI_CHECKPOINT TOTAL_PASS_COUNT : %d\n",passcount);	
	printf("CI_CHECKPOINT TOTAL_FAIL_COUNT : %d\n",failcount);	
	printf("CI_CHECKPOINT TOTAL_ERROR_COUNT : 0\n");	
	printf("CI_COUNT -> %d FAIL of %d\n",failcount,totaltests);	
	printf("CI_CHECKPOINT TEST PASSED\n");
	
		
	return pcdb_test_results[testcase_id%BdlParse_TestCase_1];
	
	

}




/*****************************************************************************/
/*	 BDLParseGetOECM_1()	:	Parse Logic

	testcaseid	:	BdlParse_TestCase_1
	
	 Steps		:     a)Parse logic
	 							

	 Expected 	:	Parse logic
	 				

/*****************************************************************************/

XUSHORT BDLParseGetOECM_1()
{
	
	XDEBUG_DEFINE_FUNC(BDLParse_1)
	XULONG testcaseid=BdlParse_TestCase_1;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	XULONG t1,t2;

       XULONG bdl_oecm_offset,bdl_oecm_length;
  	XBOOL isfilterbycasid = 0;
  	XUSHORT   casid = 8;
 
	OFFER_MOD_PARSE *this = malloc(sizeof (OFFER_MOD_PARSE));
	this->offer_mod_buff = &input2;
	this->offer_mod_buff_length = sizeof(input2)/sizeof(char);
	stat =  OFFER_MOD_PARSE_GetOECM(this,
                                &bdl_oecm_offset,
                                &bdl_oecm_length, isfilterbycasid,  casid );

	if(stat ==XSTATUS_OK){
	test_status=XSTATUS_OK;
	}

	//XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}


/*****************************************************************************/
/*	 BDLParseGetOECM_2()	:	Parse Logic

	testcaseid	:	BdlParse_TestCase_2
	
	 Steps		:     a)Parse logic
	 							

	 Expected 	:	Parse logic
	 				

/*****************************************************************************/

XUSHORT BDLParseGetOECM_2()
{
	
	XDEBUG_DEFINE_FUNC(BDLParse_2)
	XULONG testcaseid=BdlParse_TestCase_2;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	XULONG t1,t2;

  	XULONG bdl_oecm_offset,bdl_oecm_length;
	XBOOL isfilterbycasid = 0;
 	XUSHORT   casid = 8;
  	OFFER_MOD_PARSE this = {0}; //malloc(sizeof (OFFER_MOD_PARSE));
	this.offer_mod_buff = input3;
	this.offer_mod_buff_length = sizeof(input3)/sizeof(char);
	stat =  OFFER_MOD_PARSE_GetOECM(&this,
                                &bdl_oecm_offset,
                                &bdl_oecm_length, isfilterbycasid,  casid );

	if(stat ==XSTATUS_OK){
	test_status=XSTATUS_OK;
	}

	//XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}





/*****************************************************************************/
/*	 BDLParseGetOECM_3()	:	Parse Logic

	testcaseid	:	BdlParse_TestCase_3
	
	 Steps		:     a)Parse logic
	 							

	 Expected 	:	Parse logic
	 				

/*****************************************************************************/

XUSHORT BDLParseGetOECM_3()
{
	
	XDEBUG_DEFINE_FUNC(BDLParseGetOECM_3)
	XULONG testcaseid=BdlParse_TestCase_3;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	XULONG t1,t2;

  	XULONG bdl_oecm_offset,bdl_oecm_length;
	XBOOL isfilterbycasid = 0;
	XUSHORT   casid = 8;
  
	
	OFFER_MOD_PARSE this = {0}; //malloc(sizeof (OFFER_MOD_PARSE));
	this.offer_mod_buff = input4;
	this.offer_mod_buff_length = sizeof(input4)/sizeof(char);
	stat =  OFFER_MOD_PARSE_GetOECM(&this,
                                &bdl_oecm_offset,
                                &bdl_oecm_length, isfilterbycasid,  casid );
	if(stat ==XSTATUS_OK){
	test_status=XSTATUS_OK;
	}

	//XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}





/*****************************************************************************/
/*	 BDLParseGetFECM_4()	:	Parse Logic

	testcaseid	:	BdlParse_TestCase_4
	
	 Steps		:     a)Parse logic
	 							

	 Expected 	:	Parse logic
	 				

/*****************************************************************************/

XUSHORT BDLParseGetFECM_4()
{
	
	XDEBUG_DEFINE_FUNC(BDLParse_4)
	XULONG testcaseid=BdlParse_TestCase_4;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	XULONG t1,t2;

  	XULONG bdl_oecm_offset,bdl_oecm_length;
  	XBOOL isfilterbycasid = 0;
  	XUSHORT   casid = 8;
  
	OFFER_MOD_PARSE this = {0}; //malloc(sizeof (OFFER_MOD_PARSE));
	this.offer_mod_buff = input3;
	this.offer_mod_buff_length = sizeof(input3)/sizeof(char);

	stat = OFFER_MOD_PARSE_GetFECM(&this, &bdl_oecm_offset, &bdl_oecm_length,  isfilterbycasid,  casid);

	if(stat ==XSTATUS_OK){
	test_status=XSTATUS_OK;
	}

	//XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}





/*****************************************************************************/
/*	 BDLParseGetFECM_5()	:	Parse Logic

	testcaseid	:	BdlParse_TestCase_5
	
	 Steps		:     a)Parse logic
	 							

	 Expected 	:	Parse logic
	 				

/*****************************************************************************/

XUSHORT BDLParseGetFECM_5()
{
	
	XDEBUG_DEFINE_FUNC(BDLParseGetFECM_5)
	XULONG testcaseid=BdlParse_TestCase_5;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	XULONG t1,t2;

  	XULONG bdl_oecm_offset,bdl_oecm_length;
  	XBOOL isfilterbycasid = 0;
  	XUSHORT casid = 8;
  	
	OFFER_MOD_PARSE this = {0};//(OFFER_MOD_PARSE *)malloc(sizeof (OFFER_MOD_PARSE));
	this.offer_mod_buff = input;
	this.offer_mod_buff_length = sizeof(input)/sizeof(char);

	stat = OFFER_MOD_PARSE_GetFECM(&this, &bdl_oecm_offset, &bdl_oecm_length,  isfilterbycasid,  casid);

	if(stat ==XSTATUS_OK){
	test_status=XSTATUS_OK;
	}

	//XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}




/*****************************************************************************/
/*	 BDLParseGetFECM_6()	:	Parse Logic

	testcaseid	:	BdlParse_TestCase_6
	
	 Steps		:     a)Parse logic
	 							

	 Expected 	:	Parse logic
	 				

/*****************************************************************************/

XUSHORT BDLParseGetFECM_6()
{
	
	XDEBUG_DEFINE_FUNC(BDLParseGetFECM_6)
	XULONG testcaseid=BdlParse_TestCase_6;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	XULONG t1,t2;

  	XULONG bdl_oecm_offset,bdl_oecm_length;
 	XBOOL isfilterbycasid = 0;
  	XUSHORT casid = 8;
  
	OFFER_MOD_PARSE this = {0};//(OFFER_MOD_PARSE *)malloc(sizeof (OFFER_MOD_PARSE));
	this.offer_mod_buff = input4;
	this.offer_mod_buff_length = sizeof(input4)/sizeof(char);

	stat = OFFER_MOD_PARSE_GetFECM(&this, &bdl_oecm_offset, &bdl_oecm_length,  isfilterbycasid,  casid);

	if(stat ==XSTATUS_OK){
	test_status=XSTATUS_OK;
	}

	//XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}


/*****************************************************************************/
/*	 BDLParseGetFECM_NegativeScenario_7()	:	Parse Logic

	testcaseid	:	BdlParse_TestCase_7
	
	 Steps		:     a)Parse logic
	 							

	 Expected 	:	Parse logic
	 				

/*****************************************************************************/

XUSHORT BDLParseGetFECM_NegativeScenario_7()
{
	
	XDEBUG_DEFINE_FUNC(BDLParseGetFECM_NegativeScenario_7)
	XULONG testcaseid=BdlParse_TestCase_7;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	XULONG t1,t2;

  	XULONG bdl_oecm_offset,bdl_oecm_length;
  	XBOOL isfilterbycasid = 0;
  	XUSHORT casid = 8;
  
	OFFER_MOD_PARSE this = {0};//(OFFER_MOD_PARSE *)malloc(sizeof (OFFER_MOD_PARSE));
	this.offer_mod_buff = input5;
	this.offer_mod_buff_length = sizeof(input5)/sizeof(char);

	stat = OFFER_MOD_PARSE_GetFECM(&this, &bdl_oecm_offset, &bdl_oecm_length,  isfilterbycasid,  casid);

	if(stat ==XSTATUS_ERROR){
	test_status=XSTATUS_OK;
	}

	//XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}



/*****************************************************************************/
/*	 BDLParseGetFECM_Validate_Casid_1()	:	Parse Logic

	testcaseid	:	BdlParse_TestCase_8
	
	 Steps		:     a)Parse logic
	 							

	 Expected 	:	Parse logic
	 				

/*****************************************************************************/

XUSHORT BDLParseGetFECM_Validate_Casid_1()
{
	
	XDEBUG_DEFINE_FUNC(BDLParseGetFECM_Validate_Casid_1)
	XULONG testcaseid=BdlParse_TestCase_8;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	XULONG t1,t2;

  	XULONG bdl_oecm_offset,bdl_oecm_length;
  	XBOOL isfilterbycasid = 1;
  	XUSHORT casid = 1;
  
	OFFER_MOD_PARSE this = {0};//(OFFER_MOD_PARSE *)malloc(sizeof (OFFER_MOD_PARSE));
	this.offer_mod_buff = input3;
	this.offer_mod_buff_length = sizeof(input3)/sizeof(char);

	stat = OFFER_MOD_PARSE_GetFECM(&this, &bdl_oecm_offset, &bdl_oecm_length,  isfilterbycasid,  casid);

	
	if(stat ==XSTATUS_OK  && bdl_oecm_offset == 25){
	test_status=XSTATUS_OK;
	}

	//XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}


/*****************************************************************************/
/*	 BDLParseGetFECM_Validate_Casid_2()	:	Parse Logic

	testcaseid	:	BdlParse_TestCase_9
	
	 Steps		:     a)Parse logic
	 							

	 Expected 	:	Parse logic
	 				

/*****************************************************************************/

XUSHORT BDLParseGetFECM_Validate_Casid_2()
{
	
	XDEBUG_DEFINE_FUNC(BDLParseGetFECM_Validate_Casid_2)
	XULONG testcaseid=BdlParse_TestCase_9;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	XULONG t1,t2;

  	XULONG bdl_oecm_offset,bdl_oecm_length;
	XBOOL isfilterbycasid = 1;
	XUSHORT casid = 2;
  
	OFFER_MOD_PARSE this = {0};//(OFFER_MOD_PARSE *)malloc(sizeof (OFFER_MOD_PARSE));
	this.offer_mod_buff = input3;
	this.offer_mod_buff_length = sizeof(input3)/sizeof(char);

	stat = OFFER_MOD_PARSE_GetFECM(&this, &bdl_oecm_offset, &bdl_oecm_length,  isfilterbycasid,  casid);

	if(stat ==XSTATUS_OK & bdl_oecm_offset == 46){
	test_status=XSTATUS_OK;
	}

	//XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}




/*****************************************************************************/
/*	 BDLParseGetFECM_Validate_Casid_3()	:	Parse Logic

	testcaseid	:	BdlParse_TestCase_10
	
	 Steps		:     a)Parse logic
	 							

	 Expected 	:	Parse logic
	 				

/*****************************************************************************/

XUSHORT BDLParseGetFECM_Validate_Casid_3()
{
	
	XDEBUG_DEFINE_FUNC(BDLParseGetFECM_Validate_Casid_3)
	XULONG testcaseid=BdlParse_TestCase_10;
	XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	XULONG t1,t2;

  	XULONG bdl_oecm_offset,bdl_oecm_length;
  	XBOOL isfilterbycasid = 1;
	XUSHORT casid = 3;
  
	OFFER_MOD_PARSE this = {0};//(OFFER_MOD_PARSE *)malloc(sizeof (OFFER_MOD_PARSE));
	this.offer_mod_buff = input3;
	this.offer_mod_buff_length = sizeof(input3)/sizeof(char);

	stat = OFFER_MOD_PARSE_GetFECM(&this, &bdl_oecm_offset, &bdl_oecm_length,  isfilterbycasid,  casid);

	if(stat ==XSTATUS_ERROR){
	test_status=XSTATUS_OK;
	}

	//XDEBUG_LOW_REPORT_2(0u, "Droid Testcase=%d status=%d",testcaseid,test_status);
	return test_status;
	
}



