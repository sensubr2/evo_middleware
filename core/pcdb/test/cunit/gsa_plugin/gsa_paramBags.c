#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xdebug_ng.h"
#include "pcdb_GsaPlugin_test.h"
#include "xporting.h"
#include "xtvtypes.h"
#include "system_common.h"
#include "PcdbTestCommon.h"
#include "xtvser_common.h"
#include "xtvtypes.h"
#include "alarm.h"
//#include "conio.h"
#include "x37_client.h"


pcdb_Gsa_test_struct pcdb_Gsa_Test[PCDB_GSA_MAX_TEST_CASES];

static GSA_PARAMETER_BAG_PARAMETER   gParamBagTestArray[25];
XUCHAR* SearchStr[] = {"smartbargains", 
                        "running out", 
                        "106_", 
                        "Tomb", 
                        "Fin", 
                        "Gone",
                        "Best", 
                        "Vic"  };

PRVFUNC XSTATUS InsertParamBagGSRS(GSA_PARAM_TYPE type, XULONG TestValue,
					GSA_PARAMETER_OPERATOR operator, GSA_PARAMETER_BAG_PARAMETER* pTestParamBag);

PRVFUNC XSTATUS ParamBag_SrchConfig(GSA_PARAMETER_OPERATOR operator, 
                                    GSA_SORT_CRITERIA_LIST* pCriteria_List, 
                                    XULONG max_results, 
                                    XULONG timeout, 
                                    GSA_PARAMETER_BAG_PARAMETER* pTestParamBag,
                                    XUCHAR* pU8SearchStr, 
                                    GSA_SEARCH_STRING_FIELDS string_fields, 
                                    XBOOL bIsColapseDis);
PRVFUNC void ParamBag_Init(void);

PUBFUNC void PCDB_TestCase_init(void)
{
    pcdb_Gsa_test_struct* p_struct_Gsa_Test = &pcdb_Gsa_Test[0];
    ParamBag_Init();
    memset(p_struct_Gsa_Test, 0 , 
                    (PCDB_GSA_MAX_TEST_CASES * sizeof(pcdb_Gsa_test_struct)));
    /*Test Case 01*/
    pcdb_Gsa_Test[0].gParamCounts = 1;
    pcdb_Gsa_Test[0].pBagList[0] = &(gParamBagTestArray[0]);
    pcdb_Gsa_Test[0].search_user_ctxt = 0x07;
    pcdb_Gsa_Test[0].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[0].search_param_handle = PARMBAG_01;
    pcdb_Gsa_Test[0].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[0].searchStr = SearchStr[0];

    /*Test Case 02*/
    pcdb_Gsa_Test[1].gParamCounts = 2;
    pcdb_Gsa_Test[1].pBagList[0] = &(gParamBagTestArray[1]);/*CONFIG*/
    pcdb_Gsa_Test[1].pBagList[1] = &(gParamBagTestArray[7]);/*MAX RATING*/
    pcdb_Gsa_Test[1].search_user_ctxt = 0x08;
    pcdb_Gsa_Test[1].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[1].search_param_handle = PARMBAG_02;
    pcdb_Gsa_Test[1].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[1].searchStr = NULL;
    
    /*Test Case 03*/
    pcdb_Gsa_Test[2].gParamCounts = 3;
    pcdb_Gsa_Test[2].pBagList[0] = &(gParamBagTestArray[2]);/*CONFIG*/
    pcdb_Gsa_Test[2].pBagList[1] = &(gParamBagTestArray[15]);/*SD event cri flag*/
    pcdb_Gsa_Test[2].pBagList[2] = &(gParamBagTestArray[8]);/*min rating 4*/
    pcdb_Gsa_Test[2].search_user_ctxt = 0x09;
    pcdb_Gsa_Test[2].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[2].search_param_handle = PARMBAG_03;
    pcdb_Gsa_Test[2].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[2].searchStr = SearchStr[3];
    
    /*Test Case 04*/
    pcdb_Gsa_Test[3].gParamCounts = 1;
    pcdb_Gsa_Test[3].pBagList[0] = &(gParamBagTestArray[6]);/*CONFIG*/
    pcdb_Gsa_Test[3].search_user_ctxt = 0x0A;
    pcdb_Gsa_Test[3].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[3].search_param_handle = PARMBAG_04;
    pcdb_Gsa_Test[3].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[3].searchStr = NULL;

    /*Test Case 05*/
    pcdb_Gsa_Test[4].gParamCounts = 2;
    pcdb_Gsa_Test[4].pBagList[0] = &(gParamBagTestArray[1]);/*CONFIG*/
    pcdb_Gsa_Test[4].pBagList[1] = &(gParamBagTestArray[16]);/*SD/HD/Push*/
    pcdb_Gsa_Test[4].search_user_ctxt = 0x0B;
    pcdb_Gsa_Test[4].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[4].search_param_handle = PARMBAG_05;
    pcdb_Gsa_Test[4].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[4].searchStr = NULL;

    /*Test Case 06*/
    pcdb_Gsa_Test[5].gParamCounts = 4;
    pcdb_Gsa_Test[5].pBagList[0] = &(gParamBagTestArray[1]);/*CONFIG*/
    pcdb_Gsa_Test[5].pBagList[1] = &(gParamBagTestArray[8]);/*min rating 4*/
    pcdb_Gsa_Test[5].pBagList[2] = &(gParamBagTestArray[9]); /*genre 0x30*/
    pcdb_Gsa_Test[5].pBagList[3] = &(gParamBagTestArray[17]); /*SD/HD/REC*/    
    pcdb_Gsa_Test[5].search_user_ctxt = 0x0C;
    pcdb_Gsa_Test[5].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[5].search_param_handle = PARMBAG_06;
    pcdb_Gsa_Test[5].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[5].searchStr = NULL;
    
    /*Test Case 07*/
    pcdb_Gsa_Test[6].gParamCounts = 2;
    pcdb_Gsa_Test[6].pBagList[0] = &(gParamBagTestArray[1]);/*CONFIG*/
    pcdb_Gsa_Test[6].pBagList[1] = &(gParamBagTestArray[19]);/*SD/PUSH/PDL/REC*/    
    pcdb_Gsa_Test[6].search_user_ctxt = 0x0D;
    pcdb_Gsa_Test[6].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[6].search_param_handle = PARMBAG_07;
    pcdb_Gsa_Test[6].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[6].searchStr = NULL;

    /*Test Case 08*/
    pcdb_Gsa_Test[7].gParamCounts = 5;
    pcdb_Gsa_Test[7].pBagList[0] = &(gParamBagTestArray[3]);/*CONFIG*/
    pcdb_Gsa_Test[7].pBagList[1] = &(gParamBagTestArray[7]);/*Parental Max*/
    pcdb_Gsa_Test[7].pBagList[2] = &(gParamBagTestArray[8]);/*Parental min*/
    pcdb_Gsa_Test[7].pBagList[3] = &(gParamBagTestArray[9]);/*Genre 0x30*/
    pcdb_Gsa_Test[7].pBagList[4] = &(gParamBagTestArray[18]);/*SD/PUSH/PDL*/    
    pcdb_Gsa_Test[7].search_user_ctxt = 0x0E;
    pcdb_Gsa_Test[7].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[7].search_param_handle = PARMBAG_08;
    pcdb_Gsa_Test[7].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[7].searchStr = SearchStr[1];

    /*Search Test Case 09*/
    pcdb_Gsa_Test[8].gParamCounts = 1;
    pcdb_Gsa_Test[8].pBagList[0] = &(gParamBagTestArray[4]);/*CONFIG*/
    pcdb_Gsa_Test[8].search_user_ctxt = 0x0F;
    pcdb_Gsa_Test[8].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[8].search_param_handle = PARMBAG_09;
    pcdb_Gsa_Test[8].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[8].searchStr = NULL;

    /*Search Test Case 10*/
    pcdb_Gsa_Test[9].gParamCounts = 3;
    pcdb_Gsa_Test[9].pBagList[0] = &(gParamBagTestArray[5]);/*CONFIG*/
    pcdb_Gsa_Test[9].pBagList[1] = &(gParamBagTestArray[9]);/*Genre 0x30*/    
    pcdb_Gsa_Test[9].pBagList[2] = &(gParamBagTestArray[12]);/*Sub-Genre 0x30*/    
    pcdb_Gsa_Test[9].search_user_ctxt = 0x11;
    pcdb_Gsa_Test[9].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[9].search_param_handle = PARMBAG_10;
    pcdb_Gsa_Test[9].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[9].searchStr = NULL;
    
    /*Search Test Case 11*/
    pcdb_Gsa_Test[10].gParamCounts = 1;
    pcdb_Gsa_Test[10].pBagList[0] = &(gParamBagTestArray[5]);/*CONFIG*/
    pcdb_Gsa_Test[10].search_user_ctxt = 0x12;
    pcdb_Gsa_Test[10].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[10].search_param_handle = PARMBAG_11;
    pcdb_Gsa_Test[10].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[10].searchStr = NULL;

    
    /* Search Droid test case 12*/
    pcdb_Gsa_Test[11].gParamCounts = 7;
    pcdb_Gsa_Test[11].pBagList[0] = &(gParamBagTestArray[22]);/*CONFIG*/
    pcdb_Gsa_Test[11].pBagList[1] = &(gParamBagTestArray[23]);/*SUB-Genre*/
    pcdb_Gsa_Test[11].pBagList[2] = &(gParamBagTestArray[24]);/*Rating Min*/
    pcdb_Gsa_Test[11].pBagList[3] = &(gParamBagTestArray[25]);/*Rating Max*/
    pcdb_Gsa_Test[11].pBagList[4] = &(gParamBagTestArray[26]);/*Criteria*/
    pcdb_Gsa_Test[11].pBagList[5] = &(gParamBagTestArray[27]);/*Catalog ID*/
    pcdb_Gsa_Test[11].pBagList[6] = &(gParamBagTestArray[28]);/*Region ID*/
    
    pcdb_Gsa_Test[11].search_user_ctxt = 0x17;
    pcdb_Gsa_Test[11].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[11].search_param_handle = PARMBAG_12;
    pcdb_Gsa_Test[11].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[11].searchStr = NULL;

    /* Autocomplete test cases*/
    pcdb_Gsa_Test[12].gParamCounts = 1;
    pcdb_Gsa_Test[12].pBagList[0] = &(gParamBagTestArray[20]);/*CONFIG*/
    pcdb_Gsa_Test[12].search_user_ctxt = 0x13;
    pcdb_Gsa_Test[12].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[12].search_param_handle = PARMBAG_13;
    pcdb_Gsa_Test[12].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[12].searchStr = NULL;

    
    /* Autocomplete test cases*/
    pcdb_Gsa_Test[13].gParamCounts = 1;
    pcdb_Gsa_Test[13].pBagList[0] = &(gParamBagTestArray[21]);/*CONFIG*/
    pcdb_Gsa_Test[13].search_user_ctxt = 0x14;
    pcdb_Gsa_Test[13].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[13].search_param_handle = PARMBAG_14;
    pcdb_Gsa_Test[13].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[13].searchStr = NULL;

    /* Autocomplete test cases*/
    pcdb_Gsa_Test[14].gParamCounts = 1;
    pcdb_Gsa_Test[14].pBagList[0] = &(gParamBagTestArray[20]);/*CONFIG*/
    pcdb_Gsa_Test[14].search_user_ctxt = 0x15;
    pcdb_Gsa_Test[14].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[14].search_param_handle = PARMBAG_15;
    pcdb_Gsa_Test[14].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[14].searchStr = NULL;

    /* Autocomplete test cases*/
    pcdb_Gsa_Test[15].gParamCounts = 1;
    pcdb_Gsa_Test[15].pBagList[0] = &(gParamBagTestArray[21]);/*CONFIG*/
    pcdb_Gsa_Test[15].search_user_ctxt = 0x16;
    pcdb_Gsa_Test[15].pSearch_handle = INVALID_SRCH_HNDL;
    pcdb_Gsa_Test[15].search_param_handle = PARMBAG_16;
    pcdb_Gsa_Test[15].bsearchComplete = XFALSE;
    pcdb_Gsa_Test[15].searchStr = NULL;

}

PRVFUNC void ParamBag_Init(void)
{
	GSA_PARAMETER_BAG_PARAMETER* pTestParamBag = &(gParamBagTestArray[0]);
	GSA_SORT_CRITERIA_LIST sort_criteria;
	GSA_SEARCH_STRING_FIELDS string_fields;    
	XULONG					criteria_Flag;
	GSA_SEARCH_CONFIGURATIONS* search_cfg = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS* pAutoConfig = NULL;

	printf("PCDBTest:Create Param Bag start\n");

	/*START: -----------Param Bag (01)----------------*/
    /*config param bag 01: start time and relevancy sort*/
    sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RELEVANCY;
	sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
	sort_criteria.criteria[1].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
	sort_criteria.criteria[1].order_type = GSA_SORT_ORDER_DESCENDING;
	sort_criteria.num_sort_criterion = 2;
	string_fields = GSA_SEARCH_STRING_FIELD_RESULT_NAME | GSA_SEARCH_STRING_FIELD_SYNOPSIS;
	ParamBag_SrchConfig(GSA_PARAMETER_OPERATOR_EQUALS_TO, &sort_criteria, 100, 500, 
						pTestParamBag,SearchStr[0], string_fields,XFALSE);
	/*END: -----------Param Bag (01)----------------*/	

	/*START: -----------Param Bag (02)----------------*/
    pTestParamBag++;
    /*config param bag 02*/
    sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_START_TIME;
	sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_DESCENDING;
	sort_criteria.criteria[1].field_type = GSA_RESULT_SORT_FIELD_VIDEO_TYPE;
	sort_criteria.criteria[1].order_type = GSA_SORT_ORDER_ASCENDING;
	sort_criteria.criteria[2].field_type = GSA_RESULT_SORT_FIELD_RELEVANCY;
	sort_criteria.criteria[2].order_type = GSA_SORT_ORDER_ASCENDING;
	sort_criteria.criteria[3].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
	sort_criteria.criteria[3].order_type = GSA_SORT_ORDER_ASCENDING;
	sort_criteria.criteria[4].field_type = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
	sort_criteria.criteria[4].order_type = GSA_SORT_ORDER_ASCENDING;
	sort_criteria.num_sort_criterion	 = 5;
    string_fields = 0;
	ParamBag_SrchConfig(GSA_PARAMETER_OPERATOR_EQUALS_TO, &sort_criteria, 5, 400,  
										pTestParamBag,NULL, string_fields, XTRUE);
	/*END: -----------Param Bag (02)----------------*/	

	/*START: -----------Param Bag (03)----------------*/
    pTestParamBag++;
    /*config param bag 03: Only event name search*/
    memset(&sort_criteria, 0, sizeof(GSA_SORT_CRITERIA_LIST));
	sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RELEVANCY;
	sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
    sort_criteria.criteria[1].field_type = GSA_RESULT_SORT_FIELD_START_TIME;
	sort_criteria.criteria[1].order_type = GSA_SORT_ORDER_DESCENDING;
	sort_criteria.num_sort_criterion	 = 2;
    string_fields = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
	ParamBag_SrchConfig(GSA_PARAMETER_OPERATOR_EQUALS_TO, &sort_criteria, 15, 3000,  
										pTestParamBag,SearchStr[1], string_fields, XTRUE);
	/*END: -----------Param Bag (03)----------------*/	

	/*START: -----------Param Bag (04)----------------*/
    pTestParamBag++;
    /*config param bag 04: Only Synopsis Search*/
    string_fields = GSA_SEARCH_STRING_FIELD_SYNOPSIS;
	ParamBag_SrchConfig(GSA_PARAMETER_OPERATOR_EQUALS_TO, &sort_criteria, 20, 1000,  
										pTestParamBag,SearchStr[2], string_fields,XTRUE);
    /*END: -----------Param Bag (04)----------------*/	
    
	/*START: -----------Param Bag (05)----------------*/
    pTestParamBag++;
    /*config param bag 05: No sort criteria*/
    memset(&sort_criteria, 0, sizeof(GSA_SORT_CRITERIA_LIST));
    string_fields = GSA_SEARCH_STRING_FIELD_KEYWORD;
	ParamBag_SrchConfig(GSA_PARAMETER_OPERATOR_EQUALS_TO, &sort_criteria, 20, 1000,  
										pTestParamBag,SearchStr[3], string_fields,XTRUE);
    /*END: -----------Param Bag (05)----------------*/	
    
	/*START: -----------Param Bag (06)----------------*/
    pTestParamBag++;
    /*config param bag 06: Relevancy is second sort criteria*/
    memset(&sort_criteria, 0, sizeof(GSA_SORT_CRITERIA_LIST));
	sort_criteria.num_sort_criterion	 = 0;
    string_fields = 0;
	ParamBag_SrchConfig(GSA_PARAMETER_OPERATOR_EQUALS_TO, &sort_criteria, 20, 1000,  
										pTestParamBag, NULL, string_fields,XTRUE);
	
    /*END: -----------Param Bag (06)----------------*/	

	/*START: -----------Param Bag (07)----------------*/
    pTestParamBag++;
    /*config param bag 06: Invalid sort criteria: Validate should fail*/
    memset(&sort_criteria, 0, sizeof(GSA_SORT_CRITERIA_LIST));
	sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_START_TIME;
	sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
	sort_criteria.criteria[1].field_type = GSA_RESULT_SORT_FIELD_GENRE;
	sort_criteria.criteria[1].order_type = GSA_SORT_ORDER_DESCENDING;
	sort_criteria.num_sort_criterion = 2;
	ParamBag_SrchConfig(GSA_PARAMETER_OPERATOR_EQUALS_TO, &sort_criteria, 5, 800,  
										pTestParamBag,SearchStr[5], string_fields,XTRUE);
    /*END: -----------Param Bag (07)----------------*/	

	/*START: -----------Param Bag (08)----------------*/
    pTestParamBag++;
    /*Parental rating 01: MAx value*/
	InsertParamBagGSRS(GSA_PARAM_TYPE_PARENTAL_RATING_MAX, 255,
									GSA_PARAMETER_OPERATOR_LESS_THAN , pTestParamBag);
    /*END: -----------Param Bag (08)----------------*/	

	/*START: -----------Param Bag (09)----------------*/
    pTestParamBag++;
    /*Parental rating 02: Min value*/
	InsertParamBagGSRS(GSA_PARAM_TYPE_PARENTAL_RATING_MIN, 4,
									GSA_PARAMETER_OPERATOR_GREATER_THAN , pTestParamBag);
    /*END: -----------Param Bag (09)----------------*/	

	/*START: -----------Param Bag (10)----------------*/
    pTestParamBag++;
    /*Genre 01: equal to */
    InsertParamBagGSRS(GSA_PARAM_TYPE_GENRE, 0x1,
                        GSA_PARAMETER_OPERATOR_EQUALS_TO, pTestParamBag);
    /*END: -----------Param Bag (10)----------------*/	

	/*START: -----------Param Bag (11)----------------*/
    pTestParamBag++;
    /*Genre 02: Min Val */
    InsertParamBagGSRS(GSA_PARAM_TYPE_GENRE, 0x2,
                        GSA_PARAMETER_OPERATOR_GREATER_THAN, pTestParamBag);
    /*END: -----------Param Bag (11)----------------*/	

	/*START: -----------Param Bag (12)----------------*/
    pTestParamBag++;
    /*Genre 03: Max Val */
    InsertParamBagGSRS(GSA_PARAM_TYPE_GENRE, 0x0F,
                        GSA_PARAMETER_OPERATOR_GREATER_THAN, pTestParamBag);
    /*END: -----------Param Bag (12)----------------*/	

	/*START: -----------Param Bag (13)----------------*/
    pTestParamBag++;
    /*Sub-Genre 01: equal to */
    InsertParamBagGSRS(GSA_PARAM_TYPE_SUB_GENRE, 0x1,
                        GSA_PARAMETER_OPERATOR_EQUALS_TO, pTestParamBag);
    /*END: -----------Param Bag (13)----------------*/	

	/*START: -----------Param Bag (14)----------------*/
    pTestParamBag++;
    /*Sub-enre 02: Min Val */
    InsertParamBagGSRS(GSA_PARAM_TYPE_SUB_GENRE, 0x02,
                        GSA_PARAMETER_OPERATOR_GREATER_THAN, pTestParamBag);
    /*END: -----------Param Bag (14)----------------*/	

	/*START: -----------Param Bag (15)----------------*/
    pTestParamBag++;
    /*Sub-Genre 03: Max Val */
    InsertParamBagGSRS(GSA_PARAM_TYPE_SUB_GENRE, 0x0F,
                        GSA_PARAMETER_OPERATOR_GREATER_THAN, pTestParamBag);
    /*END: -----------Param Bag (15)----------------*/	

	/*START: -----------Param Bag (16)----------------*/
    pTestParamBag++;
    /*Criteria Flag 01: */
    criteria_Flag = GSA_SEARCH_CRITERIA_FLAG_SD_EVENT;
	InsertParamBagGSRS(GSA_PARAM_TYPE_CRITERIA_FLAG, criteria_Flag,
							GSA_PARAMETER_OPERATOR_EQUALS_TO, pTestParamBag);
    /*END: -----------Param Bag (16)----------------*/	

	/*START: -----------Param Bag (17)----------------*/
    pTestParamBag++;
    /*Criteria Flag 02: */
	criteria_Flag = GSA_SEARCH_CRITERIA_FLAG_HD_EVENT|
    				GSA_SEARCH_CRITERIA_FLAG_SD_EVENT|
    				GSA_SEARCH_CRITERIA_FLAG_3D_EVENT|
    				GSA_SEARCH_CRITERIA_FLAG_PUSH;
	InsertParamBagGSRS(GSA_PARAM_TYPE_CRITERIA_FLAG, criteria_Flag, 
						    GSA_PARAMETER_OPERATOR_EQUALS_TO, pTestParamBag);
    /*END: -----------Param Bag (17)----------------*/	

	/*START: -----------Param Bag (18)----------------*/
    pTestParamBag++;
    /*Criteria Flag 03: */	
    criteria_Flag = GSA_SEARCH_CRITERIA_FLAG_HD_EVENT|
    				GSA_SEARCH_CRITERIA_FLAG_SD_EVENT|
    				GSA_SEARCH_CRITERIA_FLAG_RECORDED;
	InsertParamBagGSRS(GSA_PARAM_TYPE_CRITERIA_FLAG, criteria_Flag,
							GSA_PARAMETER_OPERATOR_EQUALS_TO, pTestParamBag);
    /*END: -----------Param Bag (18)----------------*/	

	/*START: -----------Param Bag (19)----------------*/
    pTestParamBag++;
    /*Criteria Flag 04: */	
    criteria_Flag = GSA_SEARCH_CRITERIA_FLAG_SD_EVENT|
                    GSA_SEARCH_CRITERIA_FLAG_3D_EVENT|
    				GSA_SEARCH_CRITERIA_FLAG_PDL|
	    			GSA_SEARCH_CRITERIA_FLAG_PUSH;
	InsertParamBagGSRS(GSA_PARAM_TYPE_CRITERIA_FLAG, criteria_Flag,
		                    GSA_PARAMETER_OPERATOR_EQUALS_TO, pTestParamBag);
    /*END: -----------Param Bag (19)----------------*/	

	/*START: -----------Param Bag (20)----------------*/
    pTestParamBag++;
    /*Criteria Flag 05: */
    criteria_Flag = GSA_SEARCH_CRITERIA_FLAG_SD_EVENT|
    				GSA_SEARCH_CRITERIA_FLAG_PDL|
    				GSA_SEARCH_CRITERIA_FLAG_PUSH|
    				GSA_SEARCH_CRITERIA_FLAG_RECORDED;
	InsertParamBagGSRS(GSA_PARAM_TYPE_CRITERIA_FLAG, criteria_Flag,
	                        GSA_PARAMETER_OPERATOR_EQUALS_TO, pTestParamBag);
    /*END: -----------Param Bag (20)----------------*/	

	/*START: -----------Param Bag (21)----------------*/
    pTestParamBag++;
    /*Autocomplete Param Bag: */
    pAutoConfig = (GSA_AUTOCOMPLETE_CONFIGURATIONS*)malloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
    
    pAutoConfig->sort_criteria.num_sort_criterion = 0;
    
    pAutoConfig->next_char_support = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED; 
    pAutoConfig->available_keywords_display = GSA_DISPLAY_AVAILABLE_KEYWORDS_DISABLE ; 
    pAutoConfig->time_out_limit = 500;                 
    pAutoConfig->max_results = 15;                  
    pAutoConfig->search_lang = GSA_SEARCH_ISO639_ENGLISH;   
    pAutoConfig->char_encoding = GSA_ENCODING_UTF8_10646_1;     
    pAutoConfig->string_type = GSA_STRING_TYPE_SYSTEM_STRING;           
    pAutoConfig->search_type = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;  
    pAutoConfig->string_fields = GSA_SEARCH_STRING_FIELD_RESULT_NAME; 

	pTestParamBag->data.aggr_data.pData     = (void*)pAutoConfig;
	pTestParamBag->data.aggr_data.data_len	= sizeof(GSA_SEARCH_CONFIGURATIONS);	
	pTestParamBag->type						= GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
	pTestParamBag->sources					= GSA_SEARCH_SOURCE_ALL;

	pTestParamBag->reserved_sourcemask      = 0;
	pTestParamBag->operator                 = GSA_PARAMETER_OPERATOR_EQUALS_TO;
	pTestParamBag->validity                 = GSA_PARAMETER_VALID;
    /*END: -----------Param Bag (21)----------------*/	

	/*START: -----------Param Bag (22)----------------*/
    pTestParamBag++;
    /*Autocomplete Param Bag: */
    pAutoConfig = (GSA_AUTOCOMPLETE_CONFIGURATIONS*)malloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
    
    pAutoConfig->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_START_TIME;
    pAutoConfig->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
    pAutoConfig->sort_criteria.criteria[1].field_type = GSA_RESULT_SORT_FIELD_GENRE;
    pAutoConfig->sort_criteria.criteria[1].order_type = GSA_SORT_ORDER_DESCENDING;
    pAutoConfig->sort_criteria.num_sort_criterion = 2;
    
    pAutoConfig->next_char_support = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED; 
    pAutoConfig->available_keywords_display = GSA_DISPLAY_AVAILABLE_KEYWORDS_DISABLE ; 
    pAutoConfig->time_out_limit = 500;                 
    pAutoConfig->max_results = 15;                  
    pAutoConfig->search_lang = GSA_SEARCH_ISO639_ENGLISH;   
    pAutoConfig->char_encoding = GSA_ENCODING_UTF8_10646_1;     
    pAutoConfig->string_type = GSA_STRING_TYPE_SYSTEM_STRING;           
    pAutoConfig->search_type = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;  
    pAutoConfig->string_fields = GSA_SEARCH_STRING_FIELD_RESULT_NAME; 

	pTestParamBag->data.aggr_data.pData     = (void*)pAutoConfig;
	pTestParamBag->data.aggr_data.data_len	= sizeof(GSA_SEARCH_CONFIGURATIONS);	
	pTestParamBag->type						= GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
	pTestParamBag->sources					= GSA_SEARCH_SOURCE_ALL;

	pTestParamBag->reserved_sourcemask      = 0;
	pTestParamBag->operator                 = GSA_PARAMETER_OPERATOR_EQUALS_TO;
	pTestParamBag->validity                 = GSA_PARAMETER_VALID;
    /*END: -----------Param Bag (22)----------------*/	

	/*START: -----------Param Bag (23)----------------*/

    pTestParamBag++;
    
	search_cfg = (GSA_SEARCH_CONFIGURATIONS*)malloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
    search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_DESCENDING;
    search_cfg->sort_criteria.num_sort_criterion    = 1;
    search_cfg->source_list.num_sources             = 4;
    search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
    search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
    search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
    search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
    search_cfg->max_results_req                     = 25;
    search_cfg->partial_threshold                   = 5;
    search_cfg->time_out_limit                      = 500;
    search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
    search_cfg->search_string_info.search_string.string_type  = GSA_STRING_TYPE_PLAIN_STRING;
    search_cfg->search_string_info.search_string.string.plain_string.pString = SearchStr[5];
    search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_ALL;
    search_cfg->is_collapse_disabled                = false;
        
    pTestParamBag->type                 = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    pTestParamBag->sources              = GSA_SEARCH_SOURCE_DVR;
    pTestParamBag->operator             = GSA_PARAMETER_OPERATOR_UNDEF;
    pTestParamBag->validity             = GSA_PARAMETER_VALID;
    pTestParamBag->data.aggr_data.pData   = search_cfg;
    pTestParamBag->data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);
    /*END: -----------Param Bag (23)----------------*/	

	/*START: -----------Param Bag (24)----------------*/

    pTestParamBag++;
    
    pTestParamBag->type                   = GSA_PARAM_TYPE_SUB_GENRE;
    pTestParamBag->sources                = GSA_SEARCH_SOURCE_DVR;
    pTestParamBag->operator               = GSA_PARAMETER_OPERATOR_UNDEF;
    pTestParamBag->validity               = GSA_PARAMETER_VALID;
    pTestParamBag->data.int_value         = 0;

    /*END: -----------Param Bag (24)----------------*/	

	/*START: -----------Param Bag (25)----------------*/
    
    pTestParamBag++;
    pTestParamBag->type                   = GSA_PARAM_TYPE_PARENTAL_RATING_MIN;
    pTestParamBag->sources                = GSA_SEARCH_SOURCE_DVR;
    pTestParamBag->operator               = GSA_PARAMETER_OPERATOR_UNDEF;
    pTestParamBag->validity               = GSA_PARAMETER_VALID;
    pTestParamBag->data.int_value         = 0;
    /*END: -----------Param Bag (25)----------------*/	

	/*START: -----------Param Bag (26)----------------*/
    pTestParamBag++;
    pTestParamBag->type                   = GSA_PARAM_TYPE_PARENTAL_RATING_MAX;
    pTestParamBag->sources                = GSA_SEARCH_SOURCE_DVR;
    pTestParamBag->operator               = GSA_PARAMETER_OPERATOR_UNDEF;
    pTestParamBag->validity               = GSA_PARAMETER_VALID;
    pTestParamBag->data.int_value         = 15;
    
    /*END: -----------Param Bag (26)----------------*/	

	/*START: -----------Param Bag (27)----------------*/
    pTestParamBag++;
    pTestParamBag->type                   = GSA_PARAM_TYPE_CRITERIA_FLAG;
    pTestParamBag->sources                = GSA_SEARCH_SOURCE_DVR;
    pTestParamBag->operator               = GSA_PARAMETER_OPERATOR_UNDEF;
    pTestParamBag->validity               = GSA_PARAMETER_VALID;
    pTestParamBag->data.int_value         = GSA_SEARCH_CRITERIA_FLAG_SD_EVENT;
    
    /*END: -----------Param Bag (27)----------------*/	

	/*START: -----------Param Bag (28)----------------*/
    pTestParamBag++;
    pTestParamBag->type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
    pTestParamBag->sources                = GSA_SEARCH_SOURCE_DVR;
    pTestParamBag->operator               = GSA_PARAMETER_OPERATOR_UNDEF;
    pTestParamBag->validity               = GSA_PARAMETER_VALID;
    pTestParamBag->data.int_value         = 12345;
    
    /*END: -----------Param Bag (28)----------------*/	

	/*START: -----------Param Bag (29)----------------*/
    pTestParamBag++;
    pTestParamBag->type                   = GSA_PARAM_TYPE_REGION_ID;
    pTestParamBag->sources                = GSA_SEARCH_SOURCE_DVR;
    pTestParamBag->operator               = GSA_PARAMETER_OPERATOR_UNDEF;
    pTestParamBag->validity               = GSA_PARAMETER_VALID;
    pTestParamBag->data.string_data.string_type = GSA_STRING_TYPE_PLAIN_STRING;  
    pTestParamBag->data.string_data.string.plain_string.pString = SearchStr[5];        
    /*END: -----------Param Bag (29)----------------*/	


	printf("PCDBTest:Create Param Bag End\n");
}

XSTATUS InsertParamBagGSRS(GSA_PARAM_TYPE type, XULONG criteria_Flag,
					GSA_PARAMETER_OPERATOR operator, GSA_PARAMETER_BAG_PARAMETER* pTestParamBag)
{

	pTestParamBag->type = type;
	pTestParamBag->sources = 1;
	pTestParamBag->reserved_sourcemask = 0;
	pTestParamBag->operator = operator;
	pTestParamBag->validity = GSA_PARAMETER_VALID;
	pTestParamBag->data.int_value = criteria_Flag;
	return X_OK;
}

XSTATUS ParamBag_SrchConfig(GSA_PARAMETER_OPERATOR operator, 
                            GSA_SORT_CRITERIA_LIST* pCriteria_List, 
                            XULONG max_results, 
                            XULONG timeout, 
                            GSA_PARAMETER_BAG_PARAMETER* pTestParamBag,
							XUCHAR* pU8SearchStr, 
							GSA_SEARCH_STRING_FIELDS string_fields, 
							XBOOL bIsColapseDis)
{
	GSA_SYSTEM_STRING 		PBagstring  = NULL;
	GSA_SEARCH_CONFIGURATIONS* pConfig = 
        (GSA_SEARCH_CONFIGURATIONS*)malloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
	if(NULL != pU8SearchStr)	
    {
		PCDB_Utils_CreateSystemString(pU8SearchStr, (PCDB_STRING_ENCODING)GSA_ENCODING_UTF8, 
								(PCDB_STRING_LANGUAGE)GSA_SEARCH_ISO639_ENGLISH, &PBagstring, 64);
		pConfig->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
		pConfig->search_string_info.search_string.string.system_string = PBagstring;           
        pConfig->search_string_info.string_fields = string_fields; 
	}
    else 
    {
    	pConfig->search_string_info.search_string.string_type = GSA_STRING_TYPE_PLAIN_STRING;
	    pConfig->search_string_info.search_string.string.plain_string.pString = NULL;
    	pConfig->search_string_info.search_string.string.plain_string.string_len = 0;
    	pConfig->search_string_info.string_fields     = 0; /* zero as search string not set */
    }
    
	pConfig->source_list.num_sources 			 = 4;
	pConfig->source_list.source[0]				 = GSA_SEARCH_SOURCE_SI;
	pConfig->source_list.source[1]				 = GSA_SEARCH_SOURCE_VOD;
	pConfig->source_list.source[2]				 = GSA_SEARCH_SOURCE_PDL;
	pConfig->source_list.source[3]				 = GSA_SEARCH_SOURCE_DVR;

	memcpy(&(pConfig->sort_criteria), pCriteria_List, sizeof(GSA_SORT_CRITERIA_LIST));
	pConfig->max_results_req   = max_results;
	pConfig->partial_threshold = 5; /* BB: check if used, for proper value */
	pConfig->time_out_limit = timeout;
	pConfig->search_lang    = GSA_SEARCH_ISO639_ENGLISH;
	pConfig->char_encoding  = GSA_ENCODING_UTF8;
	pConfig->string_type    = GSA_STRING_TYPE_SYSTEM_STRING;
	pConfig->lang_handle    = (GSA_SYSTEMLANG_ISO639_HANDLE)SYSTEMLANG_ISO639_ENGLISH;

	pConfig->is_collapse_disabled           = bIsColapseDis;
    
	pTestParamBag->data.aggr_data.pData     = (void*)pConfig;
	pTestParamBag->data.aggr_data.data_len	= sizeof(pConfig);	
	pTestParamBag->type						= GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
	pTestParamBag->sources					= GSA_SEARCH_SOURCE_ALL;

	pTestParamBag->reserved_sourcemask      = 0;
	pTestParamBag->operator                 = operator;
	pTestParamBag->validity                 = GSA_PARAMETER_VALID;
	return X_OK;
}

