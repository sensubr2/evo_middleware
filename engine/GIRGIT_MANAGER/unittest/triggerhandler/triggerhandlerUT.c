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
*  Task/Module Name    :  Trigger Handler                                     *
*  File Name           :  TriggerHandlerUT1.c                                 *
*  Author              :  Gokulakrishnan R                                    *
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

#include "gimtypes.h"
#include "gimadapter.h"
#include "nativeunittest.h"
#include "GiMUnitTest.h"

#include "girgitcontrol.h"
#include "triggerhandler.h"
#include "loaderfactory.h"
#include "triggerhandlerUT.h"
#include "girgitmanager.h"

extern STATUS TRIGGERHANDLERUT_TestCase1(void);
extern STATUS TRIGGERHANDLERUT_TestCase2(void);
extern STATUS TRIGGERHANDLERUT_TestCase3(void);
extern STATUS TRIGGERHANDLERUT_TestCase4(void);
extern STATUS TRIGGERHANDLERUT_TestCase5(void);
extern STATUS TRIGGERHANDLERUT_TestCase6(void);
extern STATUS TRIGGERHANDLERUT_TestCase7(void);
extern STATUS TRIGGERHANDLERUT_TestCase8(void);
extern STATUS TRIGGERHANDLERUT_TestCase9(void);
extern STATUS TRIGGERHANDLERUT_TestCase10(void);
extern STATUS TRIGGERHANDLERUT_TestCase11(void);
extern STATUS TRIGGERHANDLERUT_TestCase12(void);
extern STATUS TRIGGERHANDLERUT_TestCase13(void);
extern STATUS TRIGGERHANDLERUT_TestCase14(void);
extern STATUS TRIGGERHANDLERUT_TestCase15(void);
extern STATUS TRIGGERHANDLERUT_TestCase16(void);
extern STATUS TRIGGERHANDLERUT_TestCase17(void);
extern STATUS TRIGGERHANDLERUT_TestCase18(void);
extern STATUS TRIGGERHANDLERUT_TestCase19(void);
extern STATUS TRIGGERHANDLERUT_TestCase20(void);
extern STATUS TRIGGERHANDLERUT_TestCase21(void);
extern STATUS TRIGGERHANDLERUT_TestCase22(void);
extern STATUS TRIGGERHANDLERUT_TestCase23(void);

static BOOLEAN f_suite_init = FALSE;
static ULONG f_current_testcase_id = 0;

/* Dummy Function */
void TestTriggerHandlerCB(_in_ E_GiM_TRIGGER_ACTION trigger_action, _in_ TRIGGER_CONTROL* trigger_control, _in_ ULONG triggerHandle)
{
    return;
}

static GirgitResourcePoolStatusHandler_TestCase(_in_ int resPoolStatus)
{
    f_suite_init = TRUE;

	if(GIRGIT_RP_READY == resPoolStatus)
	{
        GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(NULL);
		TRIGGERHANDLERUT_ExecuteTestCase(f_current_testcase_id);
	}
}

STATUS
	TRIGGERHANDLERUT_ExecuteTestCase(_in_ ULONG testcase_id)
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
			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_1:
			    {
                    status = TRIGGERHANDLERUT_TestCase1();
			    }
			    break;

			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_2:
			    {
                    status = TRIGGERHANDLERUT_TestCase2();
			    }
			    break;

			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_3:
			    {
                    status = TRIGGERHANDLERUT_TestCase3();
			    }
			    break;

			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_4:
			    {
                    status = TRIGGERHANDLERUT_TestCase4();
			    }
			    break;

			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_5:
			    {
                    status = TRIGGERHANDLERUT_TestCase5();
			    }
			    break;

			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_6:
			    {
                    status = TRIGGERHANDLERUT_TestCase6();
			    }
			    break;

			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_7:
			    {
                    status = TRIGGERHANDLERUT_TestCase7();
			    }
			    break;

			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_8:
			    {
                    status = TRIGGERHANDLERUT_TestCase8();
			    }
			    break;

			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_9:
			    {
                    status = TRIGGERHANDLERUT_TestCase9();
			    }
			    break;

			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_10:
			    {
                    status = TRIGGERHANDLERUT_TestCase10();
			    }
			    break;

			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_11:
			    {
                    status = TRIGGERHANDLERUT_TestCase11();

			    }
			    break;

			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_12:
			    {
                    status = TRIGGERHANDLERUT_TestCase12();
			    }
			    break;

                case GiM_TRIGGER_HANDLER_TEST_CASE_ID_13:
                {
                    status = TRIGGERHANDLERUT_TestCase13();
                }
                break;

			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_14:
			    {
                    status = TRIGGERHANDLERUT_TestCase14();
			    }
			    break;

                case GiM_TRIGGER_HANDLER_TEST_CASE_ID_15:
                {
                    status = TRIGGERHANDLERUT_TestCase15();
                }
                break;

                case GiM_TRIGGER_HANDLER_TEST_CASE_ID_16:
                {
                    status = TRIGGERHANDLERUT_TestCase16();
                }
                break;

                case GiM_TRIGGER_HANDLER_TEST_CASE_ID_17:
                {
                    status = TRIGGERHANDLERUT_TestCase17();
                }
                break;

                case GiM_TRIGGER_HANDLER_TEST_CASE_ID_18:
                {
                    status = TRIGGERHANDLERUT_TestCase18();
                }
                break;

                case GiM_TRIGGER_HANDLER_TEST_CASE_ID_19:
                {
                    status = TRIGGERHANDLERUT_TestCase19();
                }
                break;

                case GiM_TRIGGER_HANDLER_TEST_CASE_ID_20:
                {
                    status = TRIGGERHANDLERUT_TestCase20();
                }
                break;

			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_21:
			    {
                    status = TRIGGERHANDLERUT_TestCase21();
			    }
			    break;

			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_22:
			    {
                    status = TRIGGERHANDLERUT_TestCase22();
			    }
			    break;

			    case GiM_TRIGGER_HANDLER_TEST_CASE_ID_23:
			    {
                    status = TRIGGERHANDLERUT_TestCase23();
			    }
			    break;

                default:
                {
                }
                break;
		    }
        }
		return status;
	}
