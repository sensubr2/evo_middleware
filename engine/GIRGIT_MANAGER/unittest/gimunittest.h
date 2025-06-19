/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Girgit Manager                                           *
*  File Name           :  GiMUnitTest.h                                                *
*  Author              :  TusharP                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:    $$Date:                                      $ *
*                                                                             *
******************************************************************************/
#ifdef FEATURE_GiM_UNIT_TEST

#ifndef _GiMUnitTest_H
#define _GiMUnitTest_H

#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_EMMTRIGGER_DBG(params)
#else
    #define GiM_DBG(params)
#endif

typedef enum
	_GiM_TEST_CASE_ID
	{
		GiM_TEST_CASE_ID_START_OFFSET = GIM_TESTCASE_START_ID,

	 GiM_TRIGGER_HANDLER_TEST_CASE_START_ID = GiM_TEST_CASE_ID_START_OFFSET,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_1 = GiM_TRIGGER_HANDLER_TEST_CASE_START_ID,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_2,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_3,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_4,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_5,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_6,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_7,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_8,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_9,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_10,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_11,
		GiM_TRIGGER_HANDLER_TEST_CASE_ID_12,
		GiM_TRIGGER_HANDLER_TEST_CASE_ID_13,
		GiM_TRIGGER_HANDLER_TEST_CASE_ID_14,
		GiM_TRIGGER_HANDLER_TEST_CASE_ID_15,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_16,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_17,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_18,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_19,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_20,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_21,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_22,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_23,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_24,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_25,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_26,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_27,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_28,
        GiM_TRIGGER_HANDLER_TEST_CASE_ID_29,
        GiM_TRIGGER_HANDLER_TEST_CASE_MAX_ID,
        
        GiM_LOADER_FACTORY_TEST_CASE_START_ID = GiM_TEST_CASE_ID_START_OFFSET+100,
        GiM_LOADER_FACTORY_TEST_CASE_ID_1 = GiM_LOADER_FACTORY_TEST_CASE_START_ID,
        GiM_LOADER_FACTORY_TEST_CASE_ID_2,
        GiM_LOADER_FACTORY_TEST_CASE_ID_3,
        GiM_LOADER_FACTORY_TEST_CASE_ID_4,
        GiM_LOADER_FACTORY_TEST_CASE_ID_5,
        GiM_LOADER_FACTORY_TEST_CASE_ID_6,
        GiM_LOADER_FACTORY_TEST_CASE_ID_7,
        GiM_LOADER_FACTORY_TEST_CASE_ID_8,
        GiM_LOADER_FACTORY_TEST_CASE_ID_9,
 	 GiM_LOADER_FACTORY_TEST_CASE_ID_10,
 	 GiM_LOADER_FACTORY_TEST_CASE_ID_11,
  	 GiM_LOADER_FACTORY_TEST_CASE_ID_12,
 	 GiM_LOADER_FACTORY_TEST_CASE_ID_13,
 	 GiM_LOADER_FACTORY_TEST_CASE_ID_14,
 	 GiM_LOADER_FACTORY_TEST_CASE_ID_15,
 	 GiM_LOADER_FACTORY_TEST_CASE_ID_16,
        GiM_LOADER_FACTORY_TEST_CASE_ID_17,
	 GiM_LOADER_FACTORY_TEST_CASE_ID_18,
	 GiM_LOADER_FACTORY_TEST_CASE_ID_19,
	 GiM_LOADER_FACTORY_TEST_CASE_MAX_ID,

	 GiM_UPDATE_MANAGER_TEST_CASE_START_ID = GiM_TEST_CASE_ID_START_OFFSET+200,
	 GiM_UPDATE_MANAGER_TEST_CASE_ID_1 = GiM_UPDATE_MANAGER_TEST_CASE_START_ID,
	 GiM_UPDATE_MANAGER_TEST_CASE_ID_2,
	 GiM_UPDATE_MANAGER_TEST_CASE_ID_3,
	 GiM_UPDATE_MANAGER_TEST_CASE_ID_4,
	 GiM_UPDATE_MANAGER_TEST_CASE_ID_5,
	 GiM_UPDATE_MANAGER_TEST_CASE_ID_6,
	 GiM_UPDATE_MANAGER_TEST_CASE_ID_7,
	 GiM_UPDATE_MANAGER_TEST_CASE_ID_8,
	 GiM_UPDATE_MANAGER_TEST_CASE_ID_9,
     GiM_UPDATE_MANAGER_TEST_CASE_ID_10,
     GiM_UPDATE_MANAGER_TEST_CASE_ID_11,
	 GiM_UPDATE_MANAGER_TEST_CASE_MAX_ID,

	 GiM_SKIN_SCHEDULER_TEST_CASE_START_ID = GiM_TEST_CASE_ID_START_OFFSET+300,
	 GiM_SKIN_SCHEDULER_TEST_CASE_ID_1 = GiM_SKIN_SCHEDULER_TEST_CASE_START_ID,
	 GiM_SKIN_SCHEDULER_TEST_CASE_ID_2,
	 GiM_SKIN_SCHEDULER_TEST_CASE_ID_3,
	 GiM_SKIN_SCHEDULER_TEST_CASE_ID_4,
	 GiM_SKIN_SCHEDULER_TEST_CASE_ID_5,
	 GiM_SKIN_SCHEDULER_TEST_CASE_ID_6,
	 GiM_SKIN_SCHEDULER_TEST_CASE_ID_7,
	 GiM_SKIN_SCHEDULER_TEST_CASE_ID_8,
	 GiM_SKIN_SCHEDULER_TEST_CASE_ID_9,
	 GiM_SKIN_SCHEDULER_TEST_CASE_ID_10,
	 GiM_SKIN_SCHEDULER_TEST_CASE_ID_11,
	 GiM_SKIN_SCHEDULER_TEST_CASE_ID_12,
	 GiM_SKIN_SCHEDULER_TEST_CASE_ID_13,
	 GiM_SKIN_SCHEDULER_TEST_CASE_ID_14,
     GiM_SKIN_SCHEDULER_TEST_CASE_ID_15,
	 GiM_SKIN_SCHEDULER_TEST_CASE_MAX_ID,

	GiM_BINARY_PARSER_TEST_CASE_START_ID = GiM_TEST_CASE_ID_START_OFFSET+400,
	GiM_BINARY_PARSER_TEST_CASE_ID_1 = GiM_BINARY_PARSER_TEST_CASE_START_ID,
     GiM_BINARY_PARSER_TEST_CASE_ID_2,
     GiM_BINARY_PARSER_TEST_CASE_ID_3,
     GiM_BINARY_PARSER_TEST_CASE_ID_4,
     GiM_BINARY_PARSER_TEST_CASE_ID_5,
     GiM_BINARY_PARSER_TEST_CASE_MAX_ID,

     GiM_PERSISTENCE_THEME_TEST_CASE_START_ID = GiM_TEST_CASE_ID_START_OFFSET+500,
     GiM_PERSISTENCE_THEME_TEST_CASE_ID_1 = GiM_PERSISTENCE_THEME_TEST_CASE_START_ID,
     GiM_PERSISTENCE_THEME_TEST_CASE_ID_2,
     GiM_PERSISTENCE_THEME_TEST_CASE_ID_3,
     GiM_PERSISTENCE_THEME_TEST_CASE_ID_4,
     GiM_PERSISTENCE_THEME_TEST_CASE_MAX_ID,

	GiM_THEME_CATALOG_TEST_CASE_START_ID = GiM_TEST_CASE_ID_START_OFFSET+600,
	GiM_THEME_CATALOG_TEST_CASE_ID_1 = GiM_THEME_CATALOG_TEST_CASE_START_ID,
	GiM_THEME_CATALOG_TEST_CASE_MAX_ID,

	GiM_RESOURCE_POOL_TEST_CASE_START_ID = GiM_TEST_CASE_ID_START_OFFSET+1000,
	GiM_RESOURCE_POOL_TEST_CASE_ID_1 = GiM_RESOURCE_POOL_TEST_CASE_START_ID,
	GiM_RESOURCE_POOL_TEST_CASE_ID_2,
	GiM_RESOURCE_POOL_TEST_CASE_ID_3,
	GiM_RESOURCE_POOL_TEST_CASE_ID_4,
	GiM_RESOURCE_POOL_TEST_CASE_ID_5,
	GiM_RESOURCE_POOL_TEST_CASE_ID_6,
	GiM_RESOURCE_POOL_TEST_CASE_ID_7,
	GiM_RESOURCE_POOL_TEST_CASE_ID_8,
	GiM_RESOURCE_POOL_TEST_CASE_ID_9,
	GiM_RESOURCE_POOL_TEST_CASE_ID_10,
	GiM_RESOURCE_POOL_TEST_CASE_ID_11,
	GiM_RESOURCE_POOL_TEST_CASE_ID_12,
	GiM_RESOURCE_POOL_TEST_CASE_ID_13,
	GiM_RESOURCE_POOL_TEST_CASE_ID_14,
	GiM_RESOURCE_POOL_TEST_CASE_ID_15,
	GiM_RESOURCE_POOL_TEST_CASE_ID_16,
	GiM_RESOURCE_POOL_TEST_CASE_ID_17,
	GiM_RESOURCE_POOL_TEST_CASE_ID_18,
	GiM_RESOURCE_POOL_TEST_CASE_ID_19,
	GiM_RESOURCE_POOL_TEST_CASE_ID_20,
	GiM_RESOURCE_POOL_TEST_CASE_ID_21,
	GiM_RESOURCE_POOL_TEST_CASE_MAX_ID,
		
     GiM_TEST_CASE_ID_END_OFFSET
	}GiM_TEST_CASE_ID;

#define GiM_TEST_CASE_PASS (0)
#define GiM_TEST_CASE_FAIL (1)

#define TEST_RESOURCE_ID (0xFFF)

typedef void
    (*GiMTestCaseStatusClBk)(ULONG testcaseID, ULONG testcaseStatus);

void GiMUT_getControlFileData(UBYTE **data, ULONG *size);

GiM_STATUS GiMUT_getEMMData(_in_ UBYTE girgit_action, _in_ UBYTE project_type,
					  _in_ ULONG file_version, _out_ UBYTE *emm_data);
/*************************************************************************
    Function:      Execute_GiM_TestCase

    Description:  Method executes the testcase with id "testcase_id"

    Returns:       OK   if test case executed successfully

    Parameters:  _in_ ULONG testcase_id
/************************************************************************/
STATUS
	Execute_GiM_TestCase(_in_ ULONG testcase_id);

/*************************************************************************
    Function:      Uninit_GiM_TestCase

    Description:  Method stops the testcase with id "testcase_id"

    Returns:

    Parameters:  _in_ ULONG testcase_id
/************************************************************************/
void
	Uninit_GiM_TestCase(_in_ ULONG testcase_id);

/*************************************************************************
    Function:      Notify_GiM_TestCase_Status

    Description:  Method notifies the testcase status to DROID

    Returns:       OK   if test case status notified successfully

    Parameters:  _in_ ULONG testcase_id
/************************************************************************/
GiM_STATUS Notify_GiM_TestCase_Status(_in_ ULONG testcaseID, _in_ USHORT testcaseStatus);

#endif /* _GiMUnitTest_H */

#endif /*FEATURE_GiM_UNIT_TEST*/

