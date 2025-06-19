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
*  File Name           :  updatemanager_testcase.c                                 *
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
#include "gimadapter.h"
#include "nativeunittest.h"
#include "GiMUnitTest.h"

#include "girgitcontrol.h"
#include "triggerhandler.h"
#include "loaderfactory.h"
#include "updatemanager_testcase.h"
#include "resourcepool.h"
#include "girgitmanager.h"

extern STATUS UpdateManager_TestCase1(void);
extern STATUS UpdateManager_TestCase2(void);
extern STATUS UpdateManager_TestCase3(void);
extern STATUS UpdateManager_TestCase4(void);
extern STATUS UpdateManager_TestCase5(void);
extern STATUS UpdateManager_TestCase6(void);
extern STATUS UpdateManager_TestCase7(void);
extern STATUS UpdateManager_TestCase8(void);
extern STATUS UpdateManager_TestCase9(void);
extern STATUS UpdateManager_TestCase10(void);
extern STATUS UpdateManager_TestCase11(void);

#if 0
extern STATUS getThemeControlForActionType(UBYTE action, UBYTE project_type, _out_ GIRGIT_CONTROL* girgit_control);
#endif
static BOOLEAN f_suite_init = FALSE;
static ULONG f_current_testcase_id = 0;

static GirgitResourcePoolStatusHandler_TestCase(_in_ int resPoolStatus)
{
    f_suite_init = TRUE;

	if(GIRGIT_RP_READY == resPoolStatus)
	{
        GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(NULL);
		UpdateManager_ExecuteTestCase(f_current_testcase_id);
	}
}

STATUS
	UpdateManager_ExecuteTestCase(_in_ ULONG testcase_id)
	{
	    STATUS  status  = GiM_ERROR;

        f_current_testcase_id = testcase_id;
        
        if(f_suite_init == FALSE)
        {
            GIRGITMANAGER_UnInit();
			status = GIRGITMANAGER_Init();
			GIRGITMANAGER_SetTDTStatus(TDT_PROCESSED_OK);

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
			    case GiM_UPDATE_MANAGER_TEST_CASE_ID_1:
			    {
                    status = UpdateManager_TestCase1();
			    }
			    break;

			    case GiM_UPDATE_MANAGER_TEST_CASE_ID_2:
			    {
					status = UpdateManager_TestCase2();
			    }
			    break;

			    case GiM_UPDATE_MANAGER_TEST_CASE_ID_3:
			    {
					status = UpdateManager_TestCase3();
			    }
			    break;

			    case GiM_UPDATE_MANAGER_TEST_CASE_ID_4:
			    {
					status = UpdateManager_TestCase4();
			    }
			    break;

			    case GiM_UPDATE_MANAGER_TEST_CASE_ID_5:
			    {
					status = UpdateManager_TestCase5();
			    }
			    break;

			    case GiM_UPDATE_MANAGER_TEST_CASE_ID_6:
			    {
                	status = UpdateManager_TestCase6();
			    }
			    break;

			    case GiM_UPDATE_MANAGER_TEST_CASE_ID_7:
			    {
					status = UpdateManager_TestCase7();
			    }
			    break;

			    case GiM_UPDATE_MANAGER_TEST_CASE_ID_8:
			    {
                	status = UpdateManager_TestCase8();
			    }
                break;

                case GiM_UPDATE_MANAGER_TEST_CASE_ID_9:
			    {
                	status = UpdateManager_TestCase9();
			    }
			    break;

                case GiM_UPDATE_MANAGER_TEST_CASE_ID_10:
			    {
                	status = UpdateManager_TestCase10();
			    }
			    break;
                
                case GiM_UPDATE_MANAGER_TEST_CASE_ID_11:
			    {
                	status = UpdateManager_TestCase11();
			    }
			    break;

                default:
          		    break;
		    }
        }
		return status;
	}

GiM_STATUS updateFileversion(_in_ ULONG fv, _out_ GIRGIT_CONTROL* girgit_control)
{
	girgit_control->control.skin_control.cfg_version = fv;
	return GiM_OK;
}

#if 0
GiM_STATUS UpdateManager_TestCase_GetSkinContol(_in_ E_GiM_SKIN_CATEGORY skin_category,_out_ SKIN_CONTROL* skin_control)
{
	GiM_STATUS status = GiM_ERROR;
	USHORT length = 0;
		
	if(skin_control != NULL)
	{		
		switch(skin_category)
	{
			case SKIN_BASE_DU:

				skin_control->girgit_action                      = GIRGIT_ACTION_LOAD_DU;
				skin_control->update_mode                        = GIRGIT_UPDATE_MODE_FORCE;
		
				skin_control->girgit_locator.mode                = GIRGIT_LOCATE_MODE_URI_REF;
				status = GiM_StrCpy((skin_control->girgit_locator.loc.uri.URI),"file://EPGUpdate_base.bin");
				GiM_StrLen(skin_control->girgit_locator.loc.uri.URI,&length);
				skin_control->girgit_locator.loc.uri.uriLen = (UBYTE)length;

				skin_control->project_info.project_type          = SKIN_BASE_DU;
				skin_control->project_info.project_id            = 3;
				skin_control->project_info.project_version       = 4;
				skin_control->project_info.skin_id               = 5;
				skin_control->project_info.resolution_modified   = 6;
				skin_control->project_info.start_date            = 7;
				skin_control->project_info.end_date              = 8;
				break;
				
			case SKIN_DERIVED_THEME:
				skin_control->girgit_action                      = GIRGIT_ACTION_LOAD_THEME;
				skin_control->update_mode                        = GIRGIT_UPDATE_MODE_FORCE;

				skin_control->girgit_locator.mode                = GIRGIT_LOCATE_MODE_URI_REF;
				status = GiM_StrCpy((skin_control->girgit_locator.loc.uri.URI),"file://EPGUpdate_base.bin");
				GiM_StrLen(skin_control->girgit_locator.loc.uri.URI,&length);
				skin_control->girgit_locator.loc.uri.uriLen = (UBYTE)length;

				skin_control->project_info.project_type          = SKIN_DERIVED_THEME;
				skin_control->project_info.project_id            = 3;
				skin_control->project_info.project_version       = 4;
				skin_control->project_info.skin_id               = 10;
				skin_control->project_info.resolution_modified   = 6;
				skin_control->project_info.start_date            = 7;
				skin_control->project_info.end_date              = 8;
				break;

			case SKIN_TARGETED_DU:
				skin_control->girgit_action                      = GIRGIT_ACTION_LOAD_DU;
				skin_control->update_mode                        = GIRGIT_UPDATE_MODE_FORCE;

				skin_control->girgit_locator.mode                = GIRGIT_LOCATE_MODE_URI_REF;
				status = GiM_StrCpy((skin_control->girgit_locator.loc.uri.URI),"file://EPGUpdate_base.bin");
				GiM_StrLen(skin_control->girgit_locator.loc.uri.URI,&length);
				skin_control->girgit_locator.loc.uri.uriLen = (UBYTE)length;

				skin_control->project_info.project_type          = SKIN_TARGETED_DU;
				skin_control->project_info.project_id            = 3;
				skin_control->project_info.project_version       = 4;
				skin_control->project_info.skin_id               = 10;
				skin_control->project_info.resolution_modified   = 6;
				skin_control->project_info.start_date            = 7;
				skin_control->project_info.end_date              = 8;
				break;

			default:
				break;
		}
	}

	return status;
}
#endif


