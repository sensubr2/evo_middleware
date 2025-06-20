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
*  File Name           :  GiMUnitTest.c                                                *
*  Author              :  TusharP                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Module to deal with unit testing of different GiM modules                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:    $$Date:                                      $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include <time.h>
#include <string.h>

#ifdef FEATURE_GiM_UNIT_TEST
#include "type.h"
#include "apitype.h"
#include "apievent.h"

#include "gimtypes.h"
#include "gimadapter.h"
#include "nativeunittest.h"
#include "girgitcontrol.h"
#include "girgitmanager.h"
#include "gimunittest.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   GiM_UNITTEST_DBG(params)
#else
	#define EPGE_DBG(params)
#endif

extern STATUS TRIGGERHANDLERUT_ExecuteTestCase(_in_ ULONG testcase_id);
extern STATUS LoaderFactoryUT_ExecuteTestCase(_in_ ULONG testcase_id);
extern STATUS BinaryParser_ExecuteTestCase(_in_ ULONG testcase_id);
extern STATUS PersistenceTheme_ExecuteTestCase(_in_ ULONG testcase_id);
extern STATUS UpdateManager_ExecuteTestCase(_in_ ULONG testcase_id);
extern STATUS ThemeCatalog_ExecuteTestCase(_in_ ULONG testcase_id);
extern STATUS SkinScheduler_ExecuteTestCase(_in_ ULONG testcase_id);
#ifdef FEATURE_RP_UNITTEST
extern STATUS ResourcePool_ExecuteTestCase(_in_ ULONG testcase_id);
#endif

UBYTE f_control_data[] = {   0x93, 0x2E, 0x00, 0x00,   /* action_type,  size,  type  , syntax_version */
			   			        0x00, 0x00, 0x00, 0x01,   /* fileversion         */
						        0x00, 0x00,               /* girgit_action,  update_mode */
								0x00, 0x00, 0x00, 0x01,   /* cfg version */
								0x00, 0x01,				  /* project_info_syntax,  project_type      */
						        0x4D, 0x80, 0xDC, 0x73,   /* Project ID         */
								0x00, 0x00, 0x00, 0xF0,   /* project Version  */
								0x00, 0x00, 0x00, 0x01,   /* Skin ID         */
						        0x00, 0x03,               /* Resolution modified */
						        0x00, 0x00, 0x00, 0x00,   /* start time */
						        0xFF, 0xFF, 0xFF, 0xFF,   /* end time       */
						        0x00, 0x02,               /* locator syntax, locator mode */
								0x00, 0x00, 0x00, 0x00,   /* linkage_id */
						        0x00, 0x18, 0x00, 0x00,   /* service_id, transport_stream_id */
								0x00, 0xA1          /* original_network_id, urilen */
						     };

STATUS
	Execute_GiM_TestCase(_in_ ULONG testcase_id)
	{
		static BOOLEAN init_done = FALSE;
		GiM_STATUS status = GiM_ERROR;

		EPGE_ENTRY_DBG(("Execute_GiM_TestCase"));
			
		if(GiM_TEST_CASE_ID_START_OFFSET<= testcase_id && GiM_TEST_CASE_ID_END_OFFSET > testcase_id)
		{
			if (GiM_TRIGGER_HANDLER_TEST_CASE_START_ID <= testcase_id && GiM_TRIGGER_HANDLER_TEST_CASE_MAX_ID > testcase_id)
			{
				status = TRIGGERHANDLERUT_ExecuteTestCase(testcase_id);
			}
			else if (GiM_LOADER_FACTORY_TEST_CASE_START_ID <= testcase_id && GiM_LOADER_FACTORY_TEST_CASE_MAX_ID > testcase_id)
			{
				 status = LoaderFactoryUT_ExecuteTestCase(testcase_id);
			}		
			else if (GiM_BINARY_PARSER_TEST_CASE_START_ID <= testcase_id && GiM_BINARY_PARSER_TEST_CASE_MAX_ID > testcase_id)
			{
				status = BinaryParser_ExecuteTestCase(testcase_id); 
			}
			else if (GiM_PERSISTENCE_THEME_TEST_CASE_START_ID <= testcase_id && GiM_PERSISTENCE_THEME_TEST_CASE_MAX_ID > testcase_id)
			{
				status = PersistenceTheme_ExecuteTestCase(testcase_id);
			}
			else if (GiM_UPDATE_MANAGER_TEST_CASE_START_ID <= testcase_id && GiM_UPDATE_MANAGER_TEST_CASE_MAX_ID > testcase_id)
			{
				status = UpdateManager_ExecuteTestCase(testcase_id);
			}
			else if (GiM_SKIN_SCHEDULER_TEST_CASE_START_ID <= testcase_id && GiM_SKIN_SCHEDULER_TEST_CASE_MAX_ID > testcase_id)
			{
				status = SkinScheduler_ExecuteTestCase(testcase_id);
			}
			else if (GiM_THEME_CATALOG_TEST_CASE_START_ID <= testcase_id && GiM_THEME_CATALOG_TEST_CASE_MAX_ID > testcase_id)
			{
			   status = ThemeCatalog_ExecuteTestCase(testcase_id);
			}
#ifdef FEATURE_RP_UNITTEST			
			else if (GiM_RESOURCE_POOL_TEST_CASE_START_ID <= testcase_id && GiM_RESOURCE_POOL_TEST_CASE_MAX_ID > testcase_id)
			{
				status = ResourcePool_ExecuteTestCase(testcase_id);
			}
#endif
		}
		
        EPGE_EXIT_DBG(("Execute_GiM_TestCase"));

		return status;
	}

void
	Uninit_GiM_TestCase(_in_ ULONG testcase_id)
	{
		EPGE_ENTRY_DBG(("Uninit_GiM_TestCase"));

		switch(testcase_id)
		{
			case GiM_TRIGGER_HANDLER_TEST_CASE_ID_1:
				break;

	              default:
	                     break;
		}

		EPGE_EXIT_DBG(("Uninit_GiM_TestCase"));
	}

GiM_STATUS Notify_GiM_TestCase_Status(_in_ ULONG testcaseID, _in_ USHORT testcaseStatus)
{
	GiM_STATUS status = GiM_ERROR; 
	DROID_EVENT event = {0};

	event.testcase_id = testcaseID;
	event.status = testcaseStatus;
	
	status = GiM_SendSelfEvent(GiM_EV_DROID_TEST_RESULT, (void*)(&event), sizeof(DROID_EVENT));

	return status;
}

void GiMUT_getControlFileData(UBYTE **data, ULONG *size)
{
	GiM_STATUS status = GiM_ERROR;

	*size = sizeof(f_control_data);
	status = GiM_Malloc(sizeof(f_control_data), data);
	if(GiM_OK == status)
	{
		GiM_MemCpy(*data, f_control_data, *size);
	}
	
}

GiM_STATUS GiMUT_getEMMData(_in_ UBYTE girgit_action, _in_ UBYTE project_type,
					  _in_ ULONG file_version, _out_ UBYTE *emm_data)
{
	UBYTE offset_file_version  = 4;
	UBYTE offset_girgit_action = 8;
	UBYTE offset_update_mode   = 9;
	UBYTE offset_project_type  = 11;

	if(emm_data != NULL)
	{			
		/* updateing the file version  */
		emm_data[offset_file_version]   = ((file_version >> 24) & 0x000000FF);
		emm_data[offset_file_version+1] = ((file_version >> 16) & 0x000000FF);
		emm_data[offset_file_version+2] = ((file_version >> 8) & 0x000000FF);
		emm_data[offset_file_version+3] = file_version & 0x000000FF;
		/* updateing the girgit action */
		emm_data[offset_girgit_action] = girgit_action;
		/* updating the update mode    */
		/* updating the project type   */
		emm_data[offset_project_type] = project_type;
	}
	return GiM_OK;
}

#endif /*FEATURE_GiM_UNIT_TEST*/

