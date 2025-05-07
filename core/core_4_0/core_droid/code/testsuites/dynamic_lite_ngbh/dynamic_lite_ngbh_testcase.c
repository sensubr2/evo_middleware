/****************************Copyright (c) 2013  : NDS********************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name         : NDS Core-Droid
*  Task/Module Name     : dynamic_lite_ngbh
*  File Name            : dynamic_lite_ngbh_testcase.c
*  Author               : Reyna
*  Originated           : 21/05/2013
*
*  Description          : dynamic_lite_ngbh test cases
*
*************************************************************************/
/* ANSI */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>

/* General includes */
#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apigui.h"
#include "api_dvci.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apihdtv.h"

/* dynamic lite includes */
#include "dltypes.h"
#include "dllog.h"
#include "dlutil.h"
#include "dynamiclite.h"
#include "dlparser.h"
#include "dlfile.h"
#include "dljsonconvert.h"
#include "dlpersist.h"
#include "dlevent.h"

/* APP Engine include */
#include "epgads.h"

/* Intramodule includes */
#include "coredbg.h"
#include "dynamic_lite_ngbh_testcase.h"

/* MACRO DECLERATIONS */
#define TEST_DL_SCENARIO_NUM  (5)
#define TEST_DL_ERROR_SCENARIO_NUM  (1)

/*zones used for current test data, which will be used to check the json adv file.*/
#define TEST_DL_ZONE_ID_NUM (7)

#define TEST_DL_INPUT_FFS_CMP_FILE "CMP"
#define TEST_DL_INPUT_FFS_ADT_FILE "ADT"
#define TEST_DL_INPUT_FFS_ADCATALOG_FILE "adcatalog.bin"

/*open this macro when need to test static function*/
//#define TEST_DL_NGBH_STATIC_FUN

/* ENUMS DECLERATIONS */
/* none */

/* STRUCTURE & UNION DECLERATIONS */
/* none */

/* STATIC VARIABLE DECLERATIONS */

/* catalog data */
static DL_PERSISTENCE_CATALOG f_ad_catalog = {0};

/* test data of context ecpression */
static UBYTE f_test_dl_context_exp_data[TEST_DL_SCENARIO_NUM][DL_MAX_EXPRESSION_LENGTH] = 
{
    /*len:48*/ //(zone_id==5000) and (((time>=960)and(time<=1439)) or ((time>=0)and(time<=959)))
    {0x01, 0x00, 0x04, 0x02, 0x13, 0x88, 0x00, 0x01, 0x01, 0x00, 0x01,
    0x02, 0x03, 0xC0, 0x00, 0x05, 0x01, 0x00, 0x01, 0x02, 0x05, 0x9F,
    0x00, 0x04, 0x00, 0x08, 0x01, 0x00, 0x01, 0x02, 0x00, 0x00, 0x00,
    0x05, 0x01, 0x00, 0x01, 0x02, 0x03, 0xBF, 0x00, 0x04, 0x00, 0x08,
    0x00, 0x09, 0x00, 0x08},
    
    /*len:61*/ //(zone_id==5000) and (((time>=960)and(time<=1439)) or ((time>=0)and(time<=959))) and (service:(1, 1, 513))
    {0x01, 0x00, 0x04, 0x02, 0x13, 0x88, 0x00, 0x01, 0x01, 0x00, 0x01,
    0x02, 0x03, 0xC0, 0x00, 0x05, 0x01, 0x00, 0x01, 0x02, 0x05, 0x9F,
    0x00, 0x04, 0x00, 0x08, 0x01, 0x00, 0x01, 0x02, 0x00, 0x00, 0x00,
    0x05, 0x01, 0x00, 0x01, 0x02, 0x03, 0xBF, 0x00, 0x04, 0x00, 0x08,
    0x00, 0x09, 0x01, 0x00, 0x02, 0x06, 0x06, 0x00, 0x01, 0x00, 0x01,
    0x02, 0x01, 0x00, 0x08, 0x00, 0x08},
    
    /*len:43*/ //(zone_id==5000) and ((time>=960)and(time<=1439)) and (event:(1, 1, 303, 5005)) 
    {0x01, 0x00, 0x04, 0x02, 0x13, 0x88, 0x00, 0x01, 0x01, 0x00, 0x01,
    0x02, 0x03, 0xC0, 0x00, 0x05, 0x01, 0x00, 0x01, 0x02, 0x05, 0x9F,
    0x00, 0x04, 0x00, 0x08, 0x01, 0x00, 0x03, 0x06, 0x08, 0x00, 0x01,
    0x00, 0x01, 0x01, 0x2f, 0x13, 0x8d, 0x00, 0x08, 0x00, 0x08},
    
    /*len:48*/ //(zone_id==5000) and ((time>=960)and(time<=1439)) and (genre==3 or genre ==5)
    {0x01, 0x00, 0x04, 0x02, 0x13, 0x88, 0x00, 0x01, 0x01, 0x00, 0x01,
    0x02, 0x03, 0xC0, 0x00, 0x05, 0x01, 0x00, 0x01, 0x02, 0x05, 0x9F,
    0x00, 0x04, 0x00, 0x08, 0x01, 0x00, 0x06, 0x02, 0x00, 0x03, 0x00,
    0x01, 0x01, 0x00, 0x06, 0x02, 0x00, 0x05, 0x00, 0x01, 0x00, 0x09,
    0x00, 0x08, 0x00, 0x08},
    
    /*len:96*/ //(zone_id==5000) and (((time>=960)and(time<=1439)) or ((time>=0)and(time<=959))) and (service:(1, 1, 513)) and (event:(1, 1, 303, 5005)) and (genre==3 or genre ==5)
    {0x01, 0x00, 0x04, 0x02, 0x13, 0x88, 0x00, 0x01, 0x01, 0x00, 0x01,
    0x02, 0x03, 0xC0, 0x00, 0x05, 0x01, 0x00, 0x01, 0x02, 0x05, 0x9F,
    0x00, 0x04, 0x00, 0x08, 0x01, 0x00, 0x01, 0x02, 0x00, 0x00, 0x00,
    0x05, 0x01, 0x00, 0x01, 0x02, 0x03, 0xBF, 0x00, 0x04, 0x00, 0x08,
    0x00, 0x09, 0x01, 0x00, 0x02, 0x06, 0x06, 0x00, 0x01, 0x00, 0x01,
    0x02, 0x01, 0x01, 0x00, 0x03, 0x06, 0x08, 0x00, 0x01, 0x00, 0x01, 
    0x01, 0x2f, 0x13, 0x8d, 0x01, 0x00, 0x06, 0x02, 0x00, 0x03, 0x00, 
    0x01, 0x01, 0x00, 0x06, 0x02, 0x00, 0x05, 0x00, 0x01, 0x00, 0x09, 
    0x00, 0x08, 0x00, 0x08, 0x00, 0x08, 0x00, 0x08} 
};

static DL_CRITERIA* f_test_dl_criteria_ref_data[TEST_DL_SCENARIO_NUM] = {0};

/* length for every item of f_test_dl_context_exp_data */
static int f_test_dl_context_exp_data_len[TEST_DL_SCENARIO_NUM] = 
{
    48, 61, 41, 48, 94
};

/* error test data of context ecpression */
static UBYTE f_test_dl_context_exp_error_data[TEST_DL_ERROR_SCENARIO_NUM][DL_MAX_EXPRESSION_LENGTH] = 
{
    /*len:28*/ //(event=0005) and ((time>02c)and(time<168))
    {0x01, 0x00, 0x03, 0x02, 0x00, 0x05, 0x00, 0x01, 0x01, 0x00,
    0x01, 0x02, 0x01, 0x2C, 0x00, 0x03, 0x01, 0x00, 0x01, 0x02,
    0x01, 0x68, 0x00, 0x04, 0x00, 0x08, 0x00, 0x08}
};

/* length for every item of f_test_dl_context_exp_error_data */
static int f_test_dl_context_exp_error_data_len[TEST_DL_ERROR_SCENARIO_NUM] = 
{
    28
};

/*zone ids for current test data, which will be used to check the json adv file.*/
static int f_test_dl_zone_ids[TEST_DL_ZONE_ID_NUM] = 
{
	5000, 5001, 5002, 5003, 5004, 5005, 5006
};

/* STATIC FUNCTION DECLERATIONS */
static STATUS TEST_DL_CheckInputFFSFile();

static STATUS TEST_DL_InitCriteriaRefData();
static void TEST_DL_FreeCriteriaRefData();

static STATUS TEST_DL_DisplayCriteria(DL_CRITERIA **criteria_list);
static STATUS TEST_DL_CheckCriteria(DL_CRITERIA **criteria_list, DL_CRITERIA **criteria_list_ref);

static void TEST_DL_FreeCriteria(DL_CRITERIA **criteria_list);
static void TEST_DL_FreeContextExp(DL_CAMPAIGN_CONTEXT_NODE **context_node);

static STATUS TEST_DL_VerifyJsonFile(void);


/*lint -e717*/ /* This comment is to eliminate the 'do-while(0)' PCLint warning */
/*******************************************************************************
*
*  Function Name   : TEST_DL_RpnConversionCases()
*
*  Description     : These cases are used to test function: GetCriteriaFromContextExpression.  
*                 [Prerequisites]:
*                 Need some local changes before test:
*                 (1)change function GetCriteriaFromContextExpression from static to global.
*                 (2)make the test cases avaliable by define macro TEST_DL_NGBH_STATIC_FUN.
*
*                 [Steps]:
*                 1. Prepare the input context_node with different test data.
*                 2. Call GetCriteriaFromContextExpression
*                 3. Check the output param criteria.
*
*                 [PASS CRITERIA] :  The output param criteria should be correct.
*
*  Parameters      : [IN] index
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS TEST_DL_RpnConversionCases(USHORT index)
{
    STATUS              ret_status = NOT_OK;
    DL_STATUS           dl_status  = DL_ERROR;
    
    DL_CAMPAIGN_CONTEXT_NODE *context_node;
    DL_CRITERIA *criteria = NULL;
    DL_CRITERIA *criteria_ref = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","test entry, index=%d", index));
    
#ifdef TEST_DL_NGBH_STATIC_FUN  /*These cases is for static function: GetCriteriaFromContextExpression. please change GetCriteriaFromContextExpression(MHC_BUILD\MHC_BuildTree\components\DynamicLite\code\src\dljsonconvert.c) as global before test.*/   
	ret_status = TEST_DL_InitCriteriaRefData();
	if(OK != ret_status)
	{	
		DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","test case failed as init Criteria failed."));
	}
	else
	{
		switch(index)
	    {
	        case 0: /*input single context node with zone_id,time*/ //(zone_id==5000) and (((time>=960)and(time<=1439)) or ((time>=0)and(time<=959)))
	        {
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","test start"));

	            dl_status = DLUTIL_Malloc(sizeof(DL_CAMPAIGN_CONTEXT_NODE), (void**) &context_node);

				if(DL_OK != dl_status)
				{			
	            	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","case fail as DLUTIL_Malloc for context_node failed."));
					ret_status = NOT_OK;
				}
				else
				{                        
		            context_node->exp_length = f_test_dl_context_exp_data_len[0];
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","len:[%d]", context_node->exp_length));
		            
		            DLUTIL_MemCpy(context_node->expression, f_test_dl_context_exp_data[0], context_node->exp_length);
		            
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","before GetCriteriaFromContextExpression"));
		            dl_status = GetCriteriaFromContextExpression(context_node, &criteria);          
		    
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","GetCriteriaFromContextExpression return [%d], criteria_list[%ld]", dl_status, (ULONG)criteria));

		            if (DL_OK != dl_status)
		            {
		            	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","case failed because GetCriteriaFromContextExpression not reruen OK."));
		                ret_status = NOT_OK;
		            }
		            else
		            {
		            	criteria_ref = f_test_dl_criteria_ref_data[0];
		                TEST_DL_DisplayCriteria(&criteria);
		                TEST_DL_DisplayCriteria(&criteria_ref);
		                
		                ret_status = TEST_DL_CheckCriteria(&criteria, &criteria_ref);		                
		            }
		            TEST_DL_FreeCriteria(&criteria);
		            TEST_DL_FreeContextExp(&context_node);
				}           
	        }
	        break;

	        case 1: /*input single context node with zone_id, time, service*/ //(zone_id==5000) and (((time>=960)and(time<=1439)) or ((time>=0)and(time<=959))) and (service:(1, 1, 513))
	        {
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","test start"));
	            
	            DLUTIL_Malloc(sizeof(DL_CAMPAIGN_CONTEXT_NODE), (void**) &context_node);
	            
				if(NULL == context_node)
				{
					DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","case fail as DLUTIL_Malloc for context_node failed."));
					ret_status = NOT_OK;
				}
				else
				{        
		            context_node->exp_length = f_test_dl_context_exp_data_len[1];
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","len:[%d]", context_node->exp_length));
		            
		            DLUTIL_MemCpy(context_node->expression, f_test_dl_context_exp_data[1], context_node->exp_length);
		            
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","before GetCriteriaFromContextExpression"));
		            dl_status = GetCriteriaFromContextExpression(context_node, &criteria);          
		    
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","GetCriteriaFromContextExpression return [%d], criteria_list[%ld]", dl_status, (ULONG)criteria));
		            
		            if (DL_OK != dl_status)
		            {            
						DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","case failed because GetCriteriaFromContextExpression not reruen OK."));
		                ret_status = NOT_OK;
		            }
		            else
		            {
		            	criteria_ref = f_test_dl_criteria_ref_data[1];
		                TEST_DL_DisplayCriteria(&criteria);
		                TEST_DL_DisplayCriteria(&criteria_ref);
		                
		                ret_status = TEST_DL_CheckCriteria(&criteria, &criteria_ref);		                
		            }

		            TEST_DL_FreeCriteria(&criteria);
		            TEST_DL_FreeContextExp(&context_node);
				}
	        } 
	        break;
	        
	        case 2: /*input single context node with zone_id, time, event*/ //(zone_id==5000) and ((time>=960)and(time<=1439)) and (event:(1, 1, 303, 5005)) 
	        {
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","test start"));
	            
	            DLUTIL_Malloc(sizeof(DL_CAMPAIGN_CONTEXT_NODE), (void**) &context_node);
	            
				if(NULL == context_node)
				{
					DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","case fail as DLUTIL_Malloc for context_node failed."));
					ret_status = NOT_OK;
				}
				else
				{        
		            context_node->exp_length = f_test_dl_context_exp_data_len[2];
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","len:[%d]", context_node->exp_length));
		            
		            DLUTIL_MemCpy(context_node->expression, f_test_dl_context_exp_data[2], context_node->exp_length);
		            
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","before GetCriteriaFromContextExpression"));
		            dl_status = GetCriteriaFromContextExpression(context_node, &criteria);          
		    
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","GetCriteriaFromContextExpression return [%d], criteria_list[%ld]", dl_status, (ULONG)criteria));
		            
		            if (DL_OK != dl_status)
		            {
						DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","case failed because GetCriteriaFromContextExpression not reruen OK."));
		                ret_status = NOT_OK;
		            }
		            else
		            {    
		            	criteria_ref = f_test_dl_criteria_ref_data[2];
		        
		                TEST_DL_DisplayCriteria(&criteria);
		                TEST_DL_DisplayCriteria(&criteria_ref);
		                
		                ret_status = TEST_DL_CheckCriteria(&criteria, &criteria_ref);		                
		            }

		            TEST_DL_FreeCriteria(&criteria);
		            TEST_DL_FreeContextExp(&context_node);
				}
	        }
	        break;

	        case 3:/*input single context node with zone_id, time, genre*/ //(zone_id==5000) and ((time>=960)and(time<=1439)) and (genre==3 or genre ==5) 
	        {
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","test start"));
	            
	            DLUTIL_Malloc(sizeof(DL_CAMPAIGN_CONTEXT_NODE), (void**) &context_node);
	            
				if(NULL == context_node)
				{
					DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","case fail as DLUTIL_Malloc for context_node failed."));
					ret_status = NOT_OK;
				}
				else
				{        
		            context_node->exp_length = f_test_dl_context_exp_data_len[3];
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","len:[%d]", context_node->exp_length));
		            
		            DLUTIL_MemCpy(context_node->expression, f_test_dl_context_exp_data[3], context_node->exp_length);
		            
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","before GetCriteriaFromContextExpression"));
		            dl_status = GetCriteriaFromContextExpression(context_node, &criteria);          
		    
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","GetCriteriaFromContextExpression return [%d], criteria_list[%ld]", dl_status, (ULONG)criteria));
		            
		            if (DL_OK != dl_status)
		            {
						DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","case failed because GetCriteriaFromContextExpression not reruen OK."));
		                ret_status = NOT_OK;
		            }
		            else
		            {		                
		            	criteria_ref = f_test_dl_criteria_ref_data[3];
		        
		                TEST_DL_DisplayCriteria(&criteria);
		                TEST_DL_DisplayCriteria(&criteria_ref);
		                
		                ret_status = TEST_DL_CheckCriteria(&criteria, &criteria_ref);		                
		            }

		            TEST_DL_FreeCriteria(&criteria);
		            TEST_DL_FreeContextExp(&context_node);
				}
	        }
			break;

	        case 4:/*input single context node with zone_id, time, service, event, genre*/ //(zone_id==5000) and (((time>=960)and(time<=1439)) or ((time>=0)and(time<=959))) and (service:(1, 1, 513)) and (event:(1, 1, 303, 5005)) and (genre==3 or genre ==5)
	        {
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","test start"));
	            
	            DLUTIL_Malloc(sizeof(DL_CAMPAIGN_CONTEXT_NODE), (void**) &context_node);
	            
				if(NULL == context_node)
				{
					DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","case fail as DLUTIL_Malloc for context_node failed."));
					ret_status = NOT_OK;
				}
				else
				{        
		            context_node->exp_length = f_test_dl_context_exp_data_len[4];
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","len:[%d]", context_node->exp_length));
		            
		            DLUTIL_MemCpy(context_node->expression, f_test_dl_context_exp_data[4], context_node->exp_length);
		            
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","before GetCriteriaFromContextExpression"));
		            dl_status = GetCriteriaFromContextExpression(context_node, &criteria);          
		    
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","GetCriteriaFromContextExpression return [%d], criteria_list[%ld]", dl_status, (ULONG)criteria));
		            
		            if (DL_OK != dl_status)
		            {
						DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","case failed because GetCriteriaFromContextExpression not reruen OK."));
		                ret_status = NOT_OK;
		            }
		            else
		            {  
		            	criteria_ref = f_test_dl_criteria_ref_data[4];
		        
		                TEST_DL_DisplayCriteria(&criteria);
		                TEST_DL_DisplayCriteria(&criteria_ref);
		                
		                ret_status = TEST_DL_CheckCriteria(&criteria, &criteria_ref);
		            }

		            TEST_DL_FreeCriteria(&criteria);
		            TEST_DL_FreeContextExp(&context_node);
				}
	        }
			break;
	        
	        case 5: /* input context node list */
	        {
	            int count = 2;
	            int i=0;
	            DL_CAMPAIGN_CONTEXT_NODE *curContextNode = NULL;
	            DL_CAMPAIGN_CONTEXT_NODE *tempContextNode = NULL;
	            DL_CRITERIA *curDlCriteria = NULL;
	            DL_CRITERIA *tempDlCriteria = NULL;
	                        
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","test start"));

				ret_status = OK;
				
	            //prepare for context_node
	            for (i=0; i<5; i++)
	            {
	                DLUTIL_Malloc(sizeof(DL_CAMPAIGN_CONTEXT_NODE), (void**) &tempContextNode);
					
					if(NULL == tempContextNode)
					{
						DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","DLUTIL_Malloc for tempContextNode failed."));
						ret_status = NOT_OK;
						break;
					}
					else
					{
		                tempContextNode->exp_length = f_test_dl_context_exp_data_len[i];
		                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","len of context[%d]:[%d]", i, tempContextNode->exp_length));
		                
		                DLUTIL_MemCpy(tempContextNode->expression, f_test_dl_context_exp_data[i], tempContextNode->exp_length);

		                if (context_node == NULL)
		                {
		                    context_node = tempContextNode;  
		                } 
		                else
		                {
		                    curContextNode = context_node;
		                    while (curContextNode->next != NULL)
		                    {
		                        curContextNode = curContextNode->next;
		                    }
		                    curContextNode->next = tempContextNode;
		                }
					}
	            } 

				if(OK == ret_status)
				{
		            //print for check
		            curContextNode = context_node;
		            while (curContextNode != NULL)
		            {
		                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","curContextNode:[%ld]", curContextNode));
		                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","curContextNode->exp_length:[%d]", curContextNode->exp_length));
		                curContextNode = curContextNode->next;
		            }
		            
		            //call GetCriteriaFromContextExpression
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","before Call GetCriteriaFromContextExpression"));
		            dl_status = GetCriteriaFromContextExpression(context_node, &criteria);          
		    
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","GetCriteriaFromContextExpression return [%d], criteria_list[%ld]", dl_status, (ULONG)criteria));
		            
		            if (DL_OK != dl_status)
		            {
						DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","case failed because GetCriteriaFromContextExpression not reruen OK."));
		                ret_status = NOT_OK;
		            }
		            else
		            {
		                criteria_ref = f_test_dl_criteria_ref_data[0];
		                curDlCriteria = criteria_ref;
		                
		                curDlCriteria->next = f_test_dl_criteria_ref_data[1];
		                curDlCriteria = curDlCriteria ->next;
		                		                
		                curDlCriteria->next = f_test_dl_criteria_ref_data[2];
		                curDlCriteria = curDlCriteria ->next;
						
		                curDlCriteria->next = f_test_dl_criteria_ref_data[3];
		                curDlCriteria = curDlCriteria ->next;

		                curDlCriteria->next = f_test_dl_criteria_ref_data[4];
		                curDlCriteria = curDlCriteria ->next;

		                //print for check
		                curDlCriteria = criteria_ref;
		                while (curDlCriteria != NULL)
		                {
		                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","criteria_ref:[%ld]", curDlCriteria));
		                    curDlCriteria = curDlCriteria->next;
		                }
		                
		                curDlCriteria = criteria;
		                while (curDlCriteria != NULL)
		                {
		                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","criteria:[%ld]", curDlCriteria));
		                    curDlCriteria = curDlCriteria->next;
		                }

		                TEST_DL_DisplayCriteria(&criteria);
		                TEST_DL_DisplayCriteria(&criteria_ref);

		                ret_status = TEST_DL_CheckCriteria(&criteria, &criteria_ref);
		            }

		            TEST_DL_FreeCriteria(&criteria);
				}
				
	            TEST_DL_FreeContextExp(&context_node);
	        }
	        break;
	        
	        case 6:/* input error data */
	        {
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","test start"));

	            dl_status = DLUTIL_Malloc(sizeof(DL_CAMPAIGN_CONTEXT_NODE), (void**) &context_node);
							
				if(DL_OK != dl_status)
				{
					DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","test case fail as DLUTIL_Malloc for context_node failed."));
					ret_status = NOT_OK;
				}
				else
				{        
		            context_node->exp_length = f_test_dl_context_exp_data_len[0];
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","len:[%d]", context_node->exp_length));
		            
		            DLUTIL_MemCpy(context_node->expression, f_test_dl_context_exp_error_data[0], f_test_dl_context_exp_error_data_len[0]);
		            
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","before GetCriteriaFromContextExpression"));
		            dl_status = GetCriteriaFromContextExpression(context_node, &criteria);  
		            
		            if(DL_ERROR == dl_status)
		            {
		                ret_status = OK;
		            }       
		            else
		            {
		                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","GetCriteriaFromContextExpression should return DL_ERROR when input error data"));
		                ret_status = NOT_OK;
		            }
		            
		            TEST_DL_FreeCriteria(&criteria);
		            TEST_DL_FreeContextExp(&context_node);
				}
	        }
	        break;
	        
	        case 7:/* input NULL */
	        {
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","test start"));
	            
	            dl_status = GetCriteriaFromContextExpression(NULL, NULL);  
	            
	            if(DL_ERROR == dl_status)
	            {
	                ret_status = OK;
	            }       
	            else
	            {
	                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","GetCriteriaFromContextExpression should return DL_ERROR when input NULL"));
	                ret_status = NOT_OK;
	            }            
	        }
	        break;
	               
	        
	        default:
	        {
				DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","Test case id is not correct."));
	            ret_status = NOT_OK;
	        }
	        break;
	    } 
	}
	
	TEST_DL_FreeCriteriaRefData();
#endif  

    return ret_status;
}

/*******************************************************************************
*
*  Function Name   : TEST_DL_JsonConversionCases()
*
*  Description     : no.
*
*                 [Steps]:
*                 1. Call ENGAPIEPGADSInitializeAdManager to generate dl database;
*                 2. Call DLJSONCONVERT_ProcessAdsData.
*                 3. Check generated json files manually in /mnt/flash.
*
*                 [PASS CRITERIA] : DLJSONCONVERT_ProcessAdsData Should return DL_OK.
*
*  Parameters      : [IN] index
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS TEST_DL_JsonConversionCases(USHORT index)
{
    STATUS              ret_status = NOT_OK;
    DL_STATUS           dl_status = DL_ERROR;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_JsonConversionCases","entry, index=%d", index));
    
    switch(index)
    {
        case 0:
        {
			ret_status = TEST_DL_CheckInputFFSFile();
			if(OK != ret_status)
			{			
				DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_JsonConversionCases","test case fail as input file in FFS are not correct."));
			}
			else
			{
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_JsonConversionCases","before call DLJSONCONVERT_ProcessAdsData.")); 
	            dl_status = DLJSONCONVERT_ProcessAdsData();
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_JsonConversionCases","after call DLJSONCONVERT_ProcessAdsData.return [0x%x]", dl_status));
	            if (DL_OK == dl_status)
	            {
	                ret_status = TEST_DL_VerifyJsonFile();
	            }
			}
        }
        break;
        
        default:
        break;
    }

    return ret_status;
}

/*******************************************************************************
*
*  Function Name   : TEST_DL_SplashScreenCases()
*
*  Description     : Test Function:ENGAPIEPGADSDisplaySplashScreen .
*
*                 [Steps]:
*                 1. Call ENGAPIEPGADSInitializeAdManager to generate dl database;
*                 2. Disable videoplane, Enable HDMI_AV_PORT,stillplane to display the bootup screen on HDMI;
*                 3. Call ENGAPIEPGADSDisplaySplashScreen, check the retuen value. (check the spladh display manually.)
*
*                 [PASS CRITERIA] : ENGAPIEPGADSDisplaySplashScreen, should return OK.
*
*  Parameters      : [IN] index
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS TEST_DL_SplashScreenCases(USHORT index)
{
    STATUS              ret_status = NOT_OK; 
    
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_SplashScreenCases","entry."));

    switch(index)
    {
        case 0:
        {
			ret_status = TEST_DL_CheckInputFFSFile();
			if(OK != ret_status)
			{			
				DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_SplashScreenCases","test case fail as input file in FFS are not correct."));
			}
			else
			{
	            /* Enabling HDMI_AV_PORT to display the bootup screen on HDMI */
	            ret_status = APIEnableAVOutputPort(HDMI_AV_PORT, TRUE);
	            if (OK != ret_status)
	            {
	                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_SplashScreenCases: APIEnableAVOutputPort failed, status %u",ret_status));
	            }

	            /* Disabling videoplane.... as we are going to display bootup screen in stillplane */
	            ret_status = APIEnableVideoPlane(FALSE);
	            
	            if(ret_status == OK)
	            {
	                 ret_status  = APIDavinci_NotifyVideoPlaneStatus(FALSE);
	        
	                if(ret_status != ERR_DAVINCI_OK)
	                {
	                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_SplashScreenCases: APIDavinci_NotifyVideoPlaneStatus() failed, status = %u",ret_status));
	                }
	            }
	            else
	            {
	                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_SplashScreenCases: APIEnableVideoPlaneXt() failed, status = %u",ret_status));
	            }

	            /* Enabling stillplane */
	            ret_status = APIEnableStillPlane(TRUE);
	            
	            if (OK != ret_status)
	            {
	                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_SplashScreenCases: APIEnableStillPlane failed, status %u",ret_status));
	            }
	                            
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_SplashScreenCases","before call ENGAPIEPGADSDisplaySplashScreen."));    

	            /*check the return value of ENGAPIEPGADSDisplaySplashScreen. */
	            ret_status = ENGAPIEPGADSDisplaySplashScreen();

	            /*Sleep 10s to wait splash screen show out, check splash display in TV.*/
	            sleep(10);
	            
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_SplashScreenCases","after call ENGAPIEPGADSDisplaySplashScreen.return [0x%x]", ret_status));
			}
        }
        break;
        
        default:
        break;
    }
    
    return ret_status;
}

/*******************************************************************************
*
*  Function Name   : TEST_DL_DisplayCriteria()
*
*  Description     : Display te criteria data.
*
*  Parameters      : [IN] criteria_list - criteria list to display
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS TEST_DL_DisplayCriteria(DL_CRITERIA **criteria_list)
{
    UBYTE						count = 0;
    STATUS						ret_status = OK;
    DL_CRITERIA					*criteria = NULL;
    DL_CRITERIA_TIME_NODE		*times = NULL;
    DL_CRITERIA_SERVICE_NODE	*services = NULL;
    DL_CRITERIA_EVENT_NODE		*events = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "==============TEST_DL_DisplayCriteria==============="));
    
    if (NULL == criteria_list)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "input criteria_list is NULL"));
		ret_status = NOT_OK;
    }
	else
	{        
		criteria = *criteria_list;
	    
	    while(criteria != NULL)
	    {       
	        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "Zone: Number of Zone[%d]", criteria->zones.zone_num));
	        for (count = 0; count < criteria->zones.zone_num; count++)
	        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "Zone: Zone ID[%d]", criteria->zones.zone[count]));

	        times = criteria->times;
	        while(times != NULL)
	        {           
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "Time: start[%d]", times->start));
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "Time: end[%d]", times->end));
	            times = times->next;
	        }

	        services = criteria->services;      
	        while(services != NULL)
	        {
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "Service: onid[%d]", services->onid));
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "Service: tsid[%d]", services->tsid));
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "Service: sid[%d]", services->sid));
	            services = services->next;
	        }

	        events = criteria->events;
	        while(events != NULL)
	        {           
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "Events: onid[%d]", events->onid));
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "Events: tsid[%d]", events->tsid));
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "Events: sid[%d]", events->sid));
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "Events: eid[%d]", events->eid));
	            events = events->next;
	        }
	        
	        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "Genre: Number of Genre[%d]", criteria->genre.genre_num));
	        for (count = 0; count < criteria->genre.genre_num; count++)
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "Genre: Genre ID[%d]", criteria->genre.genre[count]));
	            
	        criteria = criteria->next;
	        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_DisplayCriteria", "criteria:[%ld]", criteria));
	    }  
	}
    return ret_status;
}

/*******************************************************************************
*
*  Function Name   : TEST_DL_CheckInputFFSFile()
*
*  Description     : Init the criteria ref data according to f_test_dl_context_exp_data
*
*  Parameters      : no
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS TEST_DL_InitCriteriaRefData()
{
    DL_CRITERIA 				*criteria_ref = NULL;
    DL_CRITERIA 				*curDlCriteria = NULL;
    DL_CRITERIA 				*tempDlCriteria = NULL;
    DL_CRITERIA_TIME_NODE 		*times = NULL;
    DL_CRITERIA_SERVICE_NODE 	*services = NULL;
    DL_CRITERIA_EVENT_NODE 		*events = NULL;	
    DL_STATUS           		dl_status  = DL_ERROR;
	STATUS						ret_status = OK;
	int 						index = 0;
	
	DLUTIL_MemSet(f_test_dl_criteria_ref_data,0x00,sizeof(f_test_dl_criteria_ref_data));

	//1. (zone_id==5000) and (((time>=960)and(time<=1439)) or ((time>=0)and(time<=959)))
	dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA), (void**) &tempDlCriteria);	
	if(OK != ret_status || DL_OK != dl_status)
	{			
    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc criteria data failed."));
		ret_status = NOT_OK;
	}
	else
	{
		DLUTIL_MemSet(tempDlCriteria,0x00,sizeof(DL_CRITERIA));
		tempDlCriteria->zones.zone_num = 1;
		tempDlCriteria->zones.zone[0] = 5000;

		times = NULL;
		dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA_TIME_NODE), (void**) &times);
		if(OK != ret_status || DL_OK != dl_status)
		{			
	    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc times failed."));
			ret_status = NOT_OK;
		}
		else
		{
			DLUTIL_MemSet(times,0x00,sizeof(DL_CRITERIA_TIME_NODE));
			times->start = 960;
			times->end = 1439;
			tempDlCriteria->times = times;

			times = NULL;
			dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA_TIME_NODE), (void**) &times);
			if(OK != ret_status || DL_OK != dl_status)
			{			
		    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc times failed."));
				ret_status = NOT_OK;
			}
			else
			{
				DLUTIL_MemSet(times,0x00,sizeof(DL_CRITERIA_TIME_NODE));
				times->start = 0;
				times->end = 959;
				tempDlCriteria->times->next = times;
			}
		}
	}
	f_test_dl_criteria_ref_data[0] = tempDlCriteria;

	//2. (zone_id==5000) and (((time>=960)and(time<=1439)) or ((time>=0)and(time<=959))) and (service:(1, 1, 513))
	tempDlCriteria = NULL;
	dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA), (void**) &tempDlCriteria);	
	if(OK != ret_status || DL_OK != dl_status)
	{			
    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc criteria data failed."));
		ret_status = NOT_OK;
	}
	else
	{			
		DLUTIL_MemSet(tempDlCriteria,0x00,sizeof(DL_CRITERIA));
		tempDlCriteria->zones.zone_num = 1;
		tempDlCriteria->zones.zone[0] = 5000;

		times = NULL;
		dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA_TIME_NODE), (void**) &times);
		if(OK != ret_status || DL_OK != dl_status)
		{			
	    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc times failed."));
			ret_status = NOT_OK;
		}
		else
		{
			DLUTIL_MemSet(times,0x00,sizeof(DL_CRITERIA_TIME_NODE));
			times->start = 960;
			times->end = 1439;
			tempDlCriteria->times = times;

			times = NULL;
			dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA_TIME_NODE), (void**) &times);
			if(OK != ret_status || DL_OK != dl_status)
			{			
		    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc times failed."));
				ret_status = NOT_OK;
			}
			else
			{
				DLUTIL_MemSet(times,0x00,sizeof(DL_CRITERIA_TIME_NODE));
				times->start = 0;
				times->end = 959;
				tempDlCriteria->times->next = times;
			}
		}

		services = NULL;
		dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA_SERVICE_NODE), (void**) &services);
		if(OK != ret_status || DL_OK != dl_status)
		{			
	    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc times failed."));
			ret_status = NOT_OK;
		}
		else
		{
			DLUTIL_MemSet(services,0x00,sizeof(DL_CRITERIA_SERVICE_NODE));
			services->onid = 1;
			services->tsid = 1;
			services->sid = 513;
			tempDlCriteria->services = services;
		}
	}
	f_test_dl_criteria_ref_data[1] = tempDlCriteria;

	//3. (zone_id==5000) and ((time>=960)and(time<=1439)) and (event:(1, 1, 303, 5005))	
	tempDlCriteria = NULL;
	dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA), (void**) &tempDlCriteria);	
	if(OK != ret_status || DL_OK != dl_status)
	{			
    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc criteria data failed."));
		ret_status = NOT_OK;
	}
	else
	{			
		DLUTIL_MemSet(tempDlCriteria,0x00,sizeof(DL_CRITERIA));
		tempDlCriteria->zones.zone_num = 1;
		tempDlCriteria->zones.zone[0] = 5000;

		times = NULL;
		dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA_TIME_NODE), (void**) &times);	
		if(OK != ret_status || DL_OK != dl_status)
		{			
	    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc times failed."));
			ret_status = NOT_OK;
		}
		else
		{		
			DLUTIL_MemSet(times,0x00,sizeof(DL_CRITERIA_TIME_NODE));	
			times->start = 960;
			times->end = 1439;
			tempDlCriteria->times = times;
		}

		events = NULL;
		dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA_EVENT_NODE), (void**) &events);	
		if(OK != ret_status || DL_OK != dl_status)
		{			
	    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc events failed."));
			ret_status = NOT_OK;
		}
		else
		{
			DLUTIL_MemSet(events,0x00,sizeof(DL_CRITERIA_EVENT_NODE));		
			events->onid = 1;
			events->tsid = 1;
			events->sid = 303;
			events->eid = 5005;
			tempDlCriteria->events = events;
		}
	}
	f_test_dl_criteria_ref_data[2] = tempDlCriteria;
	
	//4. (zone_id==5000) and ((time>=960)and(time<=1439)) and (genre==3 or genre ==5)
	tempDlCriteria = NULL;
	dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA), (void**) &tempDlCriteria);	
	if(OK != ret_status || DL_OK != dl_status)
	{			
    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc criteria data failed."));
		ret_status = NOT_OK;
	}
	else
	{			
		DLUTIL_MemSet(tempDlCriteria,0x00,sizeof(DL_CRITERIA));
		tempDlCriteria->zones.zone_num = 1;
		tempDlCriteria->zones.zone[0] = 5000;

		times = NULL;
		dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA_TIME_NODE), (void**) &times);	
		if(OK != ret_status || DL_OK != dl_status)
		{			
	    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc times failed."));
			ret_status = NOT_OK;
		}
		else
		{	
			DLUTIL_MemSet(times,0x00,sizeof(DL_CRITERIA_TIME_NODE));		
			times->start = 960;
			times->end = 1439;
			tempDlCriteria->times = times;
		}
		
		tempDlCriteria->genre.genre_num = 2;
		tempDlCriteria->genre.genre[0] = 3;
		tempDlCriteria->genre.genre[1] = 5;
	}
	f_test_dl_criteria_ref_data[3] = tempDlCriteria;
		
	//5. (zone_id==5000) and (((time>=960)and(time<=1439)) or ((time>=0)and(time<=959))) and (service:(1, 1, 513)) and (event:(1, 1, 303, 5005)) and (genre==3 or genre ==5)
	tempDlCriteria = NULL;
	dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA), (void**) &tempDlCriteria);	
	if(OK != ret_status || DL_OK != dl_status)
	{			
    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc criteria data failed."));
		ret_status = NOT_OK;
	}
	else
	{			
		DLUTIL_MemSet(tempDlCriteria,0x00,sizeof(DL_CRITERIA));
		tempDlCriteria->zones.zone_num = 1;
		tempDlCriteria->zones.zone[0] = 5000;

		times = NULL;
		dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA_TIME_NODE), (void**) &times);	
		if(OK != ret_status || DL_OK != dl_status)
		{			
	    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc times failed."));
			ret_status = NOT_OK;
		}
		else
		{		
			DLUTIL_MemSet(times,0x00,sizeof(DL_CRITERIA_TIME_NODE));	
			times->start = 960;
			times->end = 1439;
			tempDlCriteria->times = times;

			times = NULL;
			dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA_TIME_NODE), (void**) &times);	
			if(OK != ret_status || DL_OK != dl_status)
			{			
		    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc times failed."));
				ret_status = NOT_OK;
			}
			else
			{		
				DLUTIL_MemSet(times,0x00,sizeof(DL_CRITERIA_TIME_NODE));	
				times->start = 0;
				times->end = 959;
				tempDlCriteria->times->next = times;
			}
		}

		services = NULL;
		dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA_SERVICE_NODE), (void**) &services);
		if(OK != ret_status || DL_OK != dl_status)
		{			
	    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc services failed."));
			ret_status = NOT_OK;
		}
		else
		{		
			DLUTIL_MemSet(services,0x00,sizeof(DL_CRITERIA_SERVICE_NODE));
			services->onid = 1;
			services->tsid = 1;
			services->sid = 513;
			tempDlCriteria->services = services;
		}

		events = NULL;
		dl_status = DLUTIL_Malloc(sizeof(DL_CRITERIA_EVENT_NODE), (void**) &events);
		if(OK != ret_status || DL_OK != dl_status)
		{			
	    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_InitRpnConversionData","TEST_DL_InitRpnConversionData failes as malloc services failed."));
			ret_status = NOT_OK;
		}
		else
		{		
			DLUTIL_MemSet(events,0x00,sizeof(DL_CRITERIA_EVENT_NODE));
			events->onid = 1;
			events->tsid = 1;
			events->sid = 303;
			events->eid = 5005;
			tempDlCriteria->events = events;
		}
		
		tempDlCriteria->genre.genre_num = 2;
		tempDlCriteria->genre.genre[0] = 3;
		tempDlCriteria->genre.genre[1] = 5;
	}
	f_test_dl_criteria_ref_data[4] = tempDlCriteria;	
	
	return ret_status;
}

/*******************************************************************************
*
*  Function Name   : TEST_DL_FreeCriteriaRefData()
*
*  Description     : free criteria ref data. 
*
*  Parameters      : 
*
*  Returns         : no
*
*******************************************************************************/
static void TEST_DL_FreeCriteriaRefData()
{
	int index = 0;
	
	for(index=0; index<TEST_DL_SCENARIO_NUM; index++)
	{
		DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_RpnConversionCases","f_test_dl_criteria_ref_data[%d]:[%ld]", index, f_test_dl_criteria_ref_data[index]));
		if(NULL != f_test_dl_criteria_ref_data[index])
		{
			TEST_DL_FreeCriteria(&(f_test_dl_criteria_ref_data[index]));
			f_test_dl_criteria_ref_data[index] = NULL;
		}
	}
}

/*******************************************************************************
*
*  Function Name   : TEST_DL_CheckInputFFSFile()
*
*  Description     : Check the whether the input file is in FFS or not.
*                  1. check CMP file
*                  2. check ADT file
*                  3. check adcatalog.bin file
*                  4. check asset files
*
*  Parameters      : no
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS TEST_DL_CheckInputFFSFile()
{
    STATUS 			return_status = OK;
    DL_STATUS 		status = DL_ERROR;
    ULONG 			objtag = 0;
    ULONG 			size = 0;
    ULONG 			catalog_objtag = 0;
    ULONG 			catalog_size = 0;
	UBYTE 			catalog_index = 0;
    UBYTE 			file_path[DL_MAX_FILENAME_LENGTH] = {0};
    UBYTE 			file_name[DL_MAX_FILENAME_LENGTH] = {0};
	
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckInputFFSFile", "TEST_DL_CheckInputFFSFile enter"));

	//1. check CMP file
	if(OK == return_status)
	{
		objtag = 0;
		size = 0;
		
		DLUTIL_MemSet(file_name,0x00,sizeof(file_name));
		DLUTIL_MemSet(file_path,0x00,sizeof(file_path));
		
	    sprintf(file_name, "%s", TEST_DL_INPUT_FFS_CMP_FILE);
	    strcpy((char*)file_path,(char*)DL_FFS_SCHEMA);
	    strcat((char*)file_path,(char*)file_name);	
		
		status = DLFILE_OFSOpen(file_path, &objtag, &size, "r");	
		if (status != DL_OK)
		{	
	    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckInputFFSFile", "open %s failed, status=%d, size=%d", file_path, status, size));
			return_status = NOT_OK;
		}
		else
		{	
			DLFILE_OFSClose(objtag);
	    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckInputFFSFile", "open %s success, status=%d, size=%d", file_name, status, size));
		}
	}

	//2. check ADT file
	if(OK == return_status)
	{
		objtag = 0;
		size = 0;
		
		DLUTIL_MemSet(file_name,0x00,sizeof(file_name));
		DLUTIL_MemSet(file_path,0x00,sizeof(file_path));
		
	    sprintf(file_name, "%s", TEST_DL_INPUT_FFS_ADT_FILE);
	    strcpy((char*)file_path,(char*)DL_FFS_SCHEMA);
	    strcat((char*)file_path,(char*)file_name);
		
		status = DLFILE_OFSOpen(file_path, &objtag, &size, "r");	
		if (status != DL_OK)
		{	
	    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckInputFFSFile", "open %s failed, status=%d, size=%d", file_path, status, size));
			return_status = NOT_OK;
		}
		else
		{	
			DLFILE_OFSClose(objtag);
	    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckInputFFSFile", "open %s success, status=%d, size=%d", file_path, status, size));
		}
	}

	//3. check adcatalog.bin file
	if(OK == return_status)
	{
		catalog_objtag = 0;
		catalog_size = 0;
		
		DLUTIL_MemSet(file_name,0x00,sizeof(file_name));
		DLUTIL_MemSet(file_path,0x00,sizeof(file_path));
		
	    sprintf(file_name, "%s", TEST_DL_INPUT_FFS_ADCATALOG_FILE);
	    strcpy((char*)file_path,(char*)DL_FFS_SCHEMA);
	    strcat((char*)file_path,(char*)file_name);
		
		status = DLFILE_OFSOpen(file_path, &catalog_objtag, &catalog_size, "r");	
		if (status != DL_OK)
		{	
	    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckInputFFSFile", "open %s failed, status=%d, size=%d", file_path, status, catalog_size));
			return_status = NOT_OK;
		}
		else
		{	
	    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckInputFFSFile", "open %s success, status=%d, size=%d", file_path, status, catalog_size));
			DLFILE_OFSRead(catalog_objtag, (UBYTE*)&f_ad_catalog, &catalog_size); 
			DLFILE_OFSClose(catalog_objtag);

			//4. check asset files
		    for(catalog_index = 0; catalog_index < DL_MAX_NUM_PERSISTED_FILES;catalog_index++)
		    {		    	
				DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckInputFFSFile", "catalog_index=%d", catalog_index));
		        if(f_ad_catalog.catalog_data[catalog_index].entry_status == VALID)
		        {
					DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckInputFFSFile", "valid catalog_index=%d", catalog_index));
		            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckInputFFSFile", "catalog_index = %d, entry_status = %d, module_type = %d, module_sub_type = %d, module_id = %d, module_name = %s.",\
		                catalog_index,f_ad_catalog.catalog_data[catalog_index].entry_status,f_ad_catalog.catalog_data[catalog_index].module_type,\
		                f_ad_catalog.catalog_data[catalog_index].module_sub_type,f_ad_catalog.catalog_data[catalog_index].module_id,f_ad_catalog.catalog_data[catalog_index].module_name));
					
					objtag = 0;
					size = 0;
		
					DLUTIL_MemSet(file_name,0x00,sizeof(file_name));
					DLUTIL_MemSet(file_path,0x00,sizeof(file_path));
					
				    sprintf(file_name, "%s", f_ad_catalog.catalog_data[catalog_index].module_name);
				    strcpy((char*)file_path,(char*)DL_FFS_SCHEMA);
				    strcat((char*)file_path,(char*)file_name);
					
					status = DLFILE_OFSOpen(file_path, &objtag, &size, "r");	
					if (status != DL_OK)
					{	
				    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckInputFFSFile", "open %s failed, status=%d, size=%d", file_path, status, size));
						return_status = NOT_OK;
						break;
					}
					else
					{
						DLFILE_OFSClose(objtag);
				    	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckInputFFSFile", "open %s success, status=%d, size=%d", file_path, status, size));
					}
		        }
		    }
		}
	}
	
	DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckInputFFSFile", "TEST_DL_CheckInputFFSFile exit. return_status:%d", return_status));
	return return_status;
}

/*******************************************************************************
*
*  Function Name   : TEST_DL_CheckCriteria()
*
*  Description     : Check the criteria data.
                                         (zone_id==5000) and (((time>=960)and(time<=1439)) or ((time>=0)and(time<=959)))
*
*  Parameters      : [IN] criteria_list - criteria list to check
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS TEST_DL_CheckCriteria(DL_CRITERIA **criteria_list, DL_CRITERIA **criteria_list_ref)
{   
    STATUS return_status = OK;
    UBYTE count = 0;
    DL_CRITERIA *criteria = NULL;
    DL_CRITERIA *criteria_ref = NULL;
    DL_CRITERIA_TIME_NODE *times = NULL;
    DL_CRITERIA_TIME_NODE *times_ref = NULL;
    DL_CRITERIA_SERVICE_NODE *services = NULL;
    DL_CRITERIA_SERVICE_NODE *services_ref = NULL;
    DL_CRITERIA_EVENT_NODE *events = NULL;
    DL_CRITERIA_EVENT_NODE *events_ref = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "==============TEST_DL_CheckCriteria==============="));
    
    if (criteria_list != NULL && criteria_list_ref != NULL)
    {
        criteria = *criteria_list;
        criteria_ref = *criteria_list_ref;
        
        while(criteria != NULL && criteria_list_ref != NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "start one check"));
            if(criteria->zones.zone_num != criteria_ref->zones.zone_num)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->zones.zone_num is different"));
                return_status = NOT_OK;
                break;
            }
            else
            {
                for(count=0; count<criteria->zones.zone_num; count++)
                {
                    if(criteria->zones.zone[count] != criteria_ref->zones.zone[count])
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->zones.zone[%d] is different", count));
                        return_status = NOT_OK;
                        break;
                    }
                }

                if(return_status == NOT_OK)
                {
                    break;
                }
            }
            
            if((criteria->times == NULL && criteria_ref->times != NULL) || (criteria->times != NULL && criteria_ref->times == NULL))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->times is different"));
                return_status = NOT_OK;
                break;
            }
            else if(criteria->times != NULL && criteria_ref->times != NULL)
            {
                times = criteria->times;
                times_ref = criteria_ref->times;
                while(times != NULL && times_ref != NULL)
                {
                    if(times->start != times_ref->start)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->times->start is different"));
                        return_status = NOT_OK;
                        break;
                    }
                    if(times->end != times_ref->end)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->times->end is different"));
                        return_status = NOT_OK;
                        break;
                    }
                    if((times->next == NULL && times_ref->next != NULL) || (times->next != NULL && times_ref->next == NULL))
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->times->next is different"));
                        return_status = NOT_OK;
                        break;
                    }
                    times = times->next;
                    times_ref = times_ref->next;
                }
				
                if(return_status == NOT_OK)
                {
                    break;
                }
            }
            
            if((criteria->services == NULL && criteria_ref->services != NULL) || (criteria->services != NULL && criteria_ref->services == NULL))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->services is different, criteria->services:[%d], criteria_ref->services:[%d]", criteria->services, criteria_ref->services));
                return_status = NOT_OK;
                break;
            }
            else if(criteria->services != NULL && criteria_ref->services != NULL)
            {
                services = criteria->services;
                services_ref = criteria_ref->services;
                while(services != NULL && services_ref != NULL)
                {
                    if(services->onid != services_ref->onid)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->services->onid is different"));
                        return_status = NOT_OK;
            			break;
                    }
                    if(services->tsid != services_ref->tsid)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->services->tsid is different"));
                        return_status = NOT_OK;
            			break;
                    }
                    if(services->sid != services_ref->sid)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->services->sid is different"));
                        return_status = NOT_OK;
            			break;
                    }
                    if((services->next == NULL && services_ref->next != NULL) || (services->next != NULL && services_ref->next == NULL))
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->services->next is different"));
                        return_status = NOT_OK;
            			break;
                    }
                    services = services->next;
                    services_ref = services_ref->next;
                }
				
                if(return_status == NOT_OK)
                {
                    break;
                }
            }
            
            if((criteria->events == NULL && criteria_ref->events != NULL) || (criteria->events != NULL && criteria_ref->events == NULL))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->events is different"));
                return_status = NOT_OK;
            	break;
            }
            else if(criteria->events != NULL && criteria_ref->events != NULL)
        	{
                events= criteria->events;
                events_ref= criteria_ref->events;
                while(events!= NULL && events_ref != NULL)
                {
                    if(events->onid != events_ref->onid)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->events->onid is different"));
                        return_status = NOT_OK;
            			break;
                    }
                    if(events->tsid != events_ref->tsid)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->events->tsid is different"));
                        return_status = NOT_OK;
            			break;
                    }
                    if(events->sid != events_ref->sid)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->events->sid is different"));
                        return_status = NOT_OK;
            			break;
                    }
                    if(events->eid != events_ref->eid)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->events->eid is different"));
                        return_status = NOT_OK;
            			break;
                    }
                    if((events->next == NULL && events_ref->next != NULL) || (events->next != NULL && events_ref->next == NULL))
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->events->next is different"));
                        return_status = NOT_OK;
            			break;
                    }
                    events = events->next;
                    events_ref = events_ref->next;
                }
				
                if(return_status == NOT_OK)
                {
                    break;
                }
        	}
            
            if(criteria->genre.genre_num!= criteria_ref->genre.genre_num)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->genre.genre_num is different"));
                return_status = NOT_OK;
				break;
            }
            else
            {
                for(count=0; count<criteria->genre.genre_num; count++)
                {
                    if(criteria->genre.genre[count] != criteria_ref->genre.genre[count])
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "criteria->genre.genre[%d] is different", count));
                        return_status = NOT_OK;
            			break;
                    }
                }
				
                if(return_status == NOT_OK)
                {
                    break;
                }
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "end one check"));
            criteria = criteria->next;
            criteria_ref = criteria_ref->next;
        }
        
    }
    else if(criteria_list == NULL && criteria_list_ref == NULL)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "input are same and NULL."));
        return_status = OK;
    }
    else 
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "one of the input is NULL"));
        return_status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_CheckCriteria", "check criteria succeed"));
    return return_status;
}

/*******************************************************************************
*
*  Function Name   : TEST_DL_FreeCriteria()
*
*  Description     : free criteria list. 
*
*  Parameters      : criteria_list: criteria list to be free
*
*  Returns         : no
*
*******************************************************************************/
static void TEST_DL_FreeCriteria(DL_CRITERIA **criteria_list)
{
    DL_CRITERIA *curCriteria = NULL;
    DL_CRITERIA *nextCriteria = NULL;

    DL_CRITERIA_TIME_NODE *curTime = NULL;
    DL_CRITERIA_TIME_NODE *nextTime = NULL;

    DL_CRITERIA_SERVICE_NODE *curService = NULL;
    DL_CRITERIA_SERVICE_NODE * nextService = NULL;

    DL_CRITERIA_EVENT_NODE *curEvent = NULL;
    DL_CRITERIA_EVENT_NODE *nextEvent = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_FreeCriteria", "==============TEST_DL_FreeCriteria==============="));
    
    curCriteria = *criteria_list;
    while(curCriteria != NULL)
    {
        nextCriteria = curCriteria->next;
        
        curTime = curCriteria->times;
        while(curTime != NULL)
        {
            nextTime = curTime->next;
            DLUTIL_Free((void**)&curTime);
            curTime = nextTime;
        }
        
        curService= curCriteria->services;
        while(curService != NULL)
        {
            nextService= curService->next;
            DLUTIL_Free((void**)&curService);
            curService = nextService;
        }
        
        curEvent = curCriteria->events;
        while(curEvent != NULL)
        {
            nextEvent = curEvent->next;
            DLUTIL_Free((void**)&curEvent);
            curEvent = nextEvent;
        }
        
        DLUTIL_Free((void**)&curCriteria);
        curCriteria = nextCriteria;
    }   
	criteria_list = NULL;
}

/*******************************************************************************
*
*  Function Name   : TEST_DL_FreeContextExp()
*
*  Description     : free context node. 
*
*  Parameters      : context_node: context node to be free.
*
*  Returns         : no
*
*******************************************************************************/
static void TEST_DL_FreeContextExp(DL_CAMPAIGN_CONTEXT_NODE **context_node)
{
    DL_CAMPAIGN_CONTEXT_NODE *curContextNode = NULL;
    DL_CAMPAIGN_CONTEXT_NODE *nextContextNode = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_FreeContextExp", "==============TEST_DL_FreeContextExp==============="));

	curContextNode = *context_node;
    while(curContextNode != NULL)
    {
        nextContextNode = curContextNode->next;
        DLUTIL_Free((void**)&curContextNode);
        curContextNode = nextContextNode;
    }
	context_node = NULL;
}
 
/*******************************************************************************
*
*  Function Name   : TEST_DL_VerifyJsonFile()
*
*  Description     : verify JSON file generated or not. 
*
*  Parameters      : 
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS TEST_DL_VerifyJsonFile(void)
{
    DL_STATUS dl_status = DL_ERROR;
    STATUS ret_status = OK;
    ULONG objtag = 0;
    ULONG size = 0;
    ULONG zone_id = 0;
    UBYTE file_path[DL_MAX_FILENAME_LENGTH] = {0};
    UBYTE file_name[DL_MAX_FILENAME_LENGTH] = {0};
	int index = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_VerifyJsonFile", "entry"));
    
    for (index=0; index< TEST_DL_ZONE_ID_NUM; index++)
    {
        sprintf(file_name, "%d.adv", f_test_dl_zone_ids[index]);
        strcpy((char*)file_path,(char*)DL_FFS_ADV_SCHEMA);
        strcat((char*)file_path,(char*)file_name);

        dl_status = DLFILE_OFSOpen(file_path, &objtag, &size, "r");
        if (dl_status == DL_OK)
        {        
			DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_VerifyJsonFile: open file %s succeed.",file_path));
            DLFILE_OFSClose(objtag);
        }
        else
        {        	
			DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_VerifyJsonFile: open file %s fialed.",file_path));
            ret_status = NOT_OK;
            break;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TEST_DL_VerifyJsonFile: ret_status=%d",ret_status));
    return ret_status;
}


