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
*  Project Name        :  Girgit Manager                                      *
*  Task/Module Name    :                                       *
*  File Name           :  skinscheduler_testcase.c                                 *
*  Author              :  Pranay J                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/
#include "type.h"
#include "apitype.h"

#include "memcfg.h"

#include "gimtypes.h"
#include "nativeunittest.h"
#include "GiMUnitTest.h"

#include "girgitcontrol.h"
#include "girgitconfig.h"
#include "triggerhandler.h"
#include "loaderfactory.h"
#include "skinloader.h"
#include "resourcepool.h"
#include "gimadapter.h"
#include "persistencecontroller.h"
#include "girgitmanager.h"
#include "updatemanager.h"
#include "skinscheduler_testcase.h"


extern GiM_STATUS SkinScheduler_TestCase1(void);
extern GiM_STATUS SkinScheduler_TestCase2(void);
extern GiM_STATUS SkinScheduler_TestCase3(void);
extern GiM_STATUS SkinScheduler_TestCase4(void);
extern GiM_STATUS SkinScheduler_TestCase5(void);
extern GiM_STATUS SkinScheduler_TestCase6(void);
extern GiM_STATUS SkinScheduler_TestCase7(void);
extern GiM_STATUS SkinScheduler_TestCase8(void);
extern GiM_STATUS SkinScheduler_TestCase9(void);
extern GiM_STATUS SkinScheduler_TestCase10(void);
extern GiM_STATUS SkinScheduler_TestCase11(void);
extern GiM_STATUS SkinScheduler_TestCase12(void);
extern GiM_STATUS SkinScheduler_TestCase13(void);
extern GiM_STATUS SkinScheduler_TestCase14(void);
extern GiM_STATUS SkinScheduler_TestCase15(void);

extern RESOURCE_POOL_HANDLE g_resource_pool_handle;

static ULONG f_temp_loader_handles[10] = {0};
static BOOLEAN f_suite_init = FALSE;
static ULONG f_current_testcase_id = 0;

static void GirgitResourcePoolStatusHandler_TestCase(_in_ int resPoolStatus)
{
    f_suite_init = TRUE;

	if(GIRGIT_RP_READY == resPoolStatus)
	{
        GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(NULL);
		SkinScheduler_ExecuteTestCase(f_current_testcase_id);
	}
}

static GiM_STATUS getGirgitControl(_in_ E_GiM_TEST_LOADER_TYPE type, _in_ E_GiM_SKIN_CATEGORY skin_category, _in_ E_GiM_GIRGIT_ACTION action, _out_ GIRGIT_CONTROL* girgit_control);

GiM_STATUS
	SkinScheduler_ExecuteTestCase(_in_ ULONG testcase_id)
	{
	    STATUS  status  = GiM_ERROR;

        f_current_testcase_id = testcase_id;

        if(f_suite_init == FALSE)
        {
            GIRGITMANAGER_UnInit();
			status = GIRGITMANAGER_Init();
			if(status == GiM_ASYNCHRONOUS)
			{
				GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(GirgitResourcePoolStatusHandler_TestCase);
				status = 60000;
			}
        }
        else
        {
			switch(testcase_id)
	        	{
				case GiM_SKIN_SCHEDULER_TEST_CASE_ID_1:
				{
	                		status = SkinScheduler_TestCase1();
				}
				break;

				case GiM_SKIN_SCHEDULER_TEST_CASE_ID_2:
				{
	                		status = SkinScheduler_TestCase2();
				}
				break;

				case GiM_SKIN_SCHEDULER_TEST_CASE_ID_3:
				{
	                		status = SkinScheduler_TestCase3();
				}
				break;

				case GiM_SKIN_SCHEDULER_TEST_CASE_ID_4:
				{
	                		status = SkinScheduler_TestCase4();
				}
				break;

				case GiM_SKIN_SCHEDULER_TEST_CASE_ID_5:
				{
	                		status = SkinScheduler_TestCase5();
				}
				break;

				case GiM_SKIN_SCHEDULER_TEST_CASE_ID_6:
				{
	                		status = SkinScheduler_TestCase6();
				}
				break;

				case GiM_SKIN_SCHEDULER_TEST_CASE_ID_7:
				{
	                		status = SkinScheduler_TestCase7();
				}
				break;

				case GiM_SKIN_SCHEDULER_TEST_CASE_ID_8:
				{
	                		status = SkinScheduler_TestCase8();
				}
				break;

				case GiM_SKIN_SCHEDULER_TEST_CASE_ID_9:
				{
	                		status = SkinScheduler_TestCase9();
				}
				break;

				case GiM_SKIN_SCHEDULER_TEST_CASE_ID_10:
				{
	                		status = SkinScheduler_TestCase10();
				}
				break;

				case GiM_SKIN_SCHEDULER_TEST_CASE_ID_11:
				{
	                		status = SkinScheduler_TestCase11();
				}
				break;

				case GiM_SKIN_SCHEDULER_TEST_CASE_ID_12:
				{
	                		status = SkinScheduler_TestCase12();
				}
				break;

				case GiM_SKIN_SCHEDULER_TEST_CASE_ID_13:
				{
	                		status = SkinScheduler_TestCase13();
				}
				break;

				case GiM_SKIN_SCHEDULER_TEST_CASE_ID_14:
				{
	                		status = SkinScheduler_TestCase14();
				}
				break;

                case GiM_SKIN_SCHEDULER_TEST_CASE_ID_15:
				{
	                		status = SkinScheduler_TestCase15();
				}
				break;
		            default:
		            	break;
			}
         }
		return status;
	}


GiM_STATUS SkinScheduler_TestCase_CreateTempLoader(_in_ E_GiM_TEST_LOADER_TYPE type, _in_ E_GiM_SKIN_CATEGORY skin_category, _in_ E_GiM_GIRGIT_ACTION action, _in_ E_GiM_LOADER_STATE loader_state,_out_ ULONG* loader_handle)
{
	GiM_STATUS status = GiM_ERROR;
	GIRGIT_CONTROL girgit_control = {{0}};
	GiM_LOADER* new_loader = NULL;
	UBYTE i = 0;

	status = getGirgitControl(type, skin_category, action, &girgit_control);

	if(status == GiM_OK)
	{
		status = LOADERFACTORY_CreateLoader(LOADER_SKIN, &girgit_control, &new_loader);
		if((status == GiM_OK) &&(new_loader != NULL))
		{
			new_loader->loader_state = loader_state;
			*loader_handle = new_loader->loader_handle;
			for(i=0;i<10;i++)
			{
				if(f_temp_loader_handles[i] == 0)
				{
					f_temp_loader_handles[i] = new_loader->loader_handle;
					break;
				}
			}
		}
	}

	return status;
}

void SkinScheduler_TestCase_DeleteAllTempLoaders(void)
{
	UBYTE i = 0;

	for(i=0;i<10;i++)
	{
		if(f_temp_loader_handles[i] != 0)
		{
			LOADERFACTORY_RemoveLoaderFromLoaderList(f_temp_loader_handles[i]);
			f_temp_loader_handles[i] = 0;
		}
	}
}

static GiM_STATUS getGirgitControl(_in_ E_GiM_TEST_LOADER_TYPE type, _in_ E_GiM_SKIN_CATEGORY skin_category, _in_ E_GiM_GIRGIT_ACTION action, _out_ GIRGIT_CONTROL* girgit_control)
{
	USHORT length = 0;
	GiM_STATUS status = GiM_OK;
	SKIN_LOADER* skin_loader = NULL;
	GiM_LOADER_LIST_ENTRY* loader_list_entry = NULL;
	static ULONG base_skin_id = 0xFFFFFFFF;

	if(base_skin_id == 0xFFFFFFFF)
	{
		loader_list_entry = LOADERFACTORY_GetLoaderList();
		while(loader_list_entry != NULL)
		{
			if(loader_list_entry->gim_loader->loader_type == LOADER_SKIN)
			{
				skin_loader = (SKIN_LOADER*)loader_list_entry->gim_loader->loader;
				if(skin_loader->skin_category == SKIN_BASE_THEME)
				{
					base_skin_id = skin_loader->skin_control.project_info.skin_id;
				}
			}
			loader_list_entry = (GiM_LOADER_LIST_ENTRY*)loader_list_entry->next;
		}
	}

	if(base_skin_id != 0xFFFFFFFF)
	{
		switch(skin_category)
		{
/*			case SKIN_BASE_THEME:
				girgit_control->type = GIRGIT_CONTROL_SKIN;
				girgit_control->control.skin_control.girgit_action                      = action;
				girgit_control->control.skin_control.project_info.project_type	= SKIN_BASE_THEME;
				girgit_control->control.skin_control.project_info.skin_id               = base_skin_id;
				break;
*/
			case SKIN_BASE_DU:
				girgit_control->type = GIRGIT_CONTROL_SKIN;
				girgit_control->control.skin_control.girgit_action                      = action;
				girgit_control->control.skin_control.project_info.project_type          = SKIN_BASE_DU;
				girgit_control->control.skin_control.project_info.skin_id               = base_skin_id;
				girgit_control->control.skin_control.project_info.resolution_modified = (USHORT)GIRGITMANAGER_GetCurrentResolution();
				break;

			case SKIN_DERIVED_THEME:
				girgit_control->type = GIRGIT_CONTROL_SKIN;
				girgit_control->control.skin_control.girgit_action                      = action;
				girgit_control->control.skin_control.project_info.project_type          = SKIN_DERIVED_THEME;
				if(type == TEST_LOADER_TYPE1)
				{
					girgit_control->control.skin_control.project_info.skin_id               = base_skin_id+1;
				}
				else
				{
					girgit_control->control.skin_control.project_info.skin_id               = base_skin_id+2;
				}
				girgit_control->control.skin_control.project_info.resolution_modified = (USHORT)GIRGITMANAGER_GetCurrentResolution();
				break;

			case SKIN_TARGETED_DU:
				girgit_control->type = GIRGIT_CONTROL_SKIN;
				girgit_control->control.skin_control.girgit_action                      = action;
				girgit_control->control.skin_control.project_info.project_type          = SKIN_TARGETED_DU;
				if(type == TEST_LOADER_TYPE1)
				{
					girgit_control->control.skin_control.project_info.skin_id               = base_skin_id+1;
				}
				else
				{
					girgit_control->control.skin_control.project_info.skin_id               = base_skin_id+2;
				}
				girgit_control->control.skin_control.project_info.resolution_modified = (USHORT)GIRGITMANAGER_GetCurrentResolution();
				break;

			case SKIN_ODU:
				girgit_control->type = GIRGIT_CONTROL_SKIN;
				girgit_control->control.skin_control.girgit_action                      = action;
				girgit_control->control.skin_control.project_info.project_type          = SKIN_ODU;
				girgit_control->control.skin_control.project_info.skin_id               = base_skin_id;
				girgit_control->control.skin_control.project_info.resolution_modified = (USHORT)GIRGITMANAGER_GetCurrentResolution();
				break;

			default:
				status = GiM_ERROR;
				break;
		}
	}
	else
	{
		status = GiM_ERROR;
	}

	return status;

}


