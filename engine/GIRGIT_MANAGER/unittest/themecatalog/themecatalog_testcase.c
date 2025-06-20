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
*  Task/Module Name    :  Theme catalog                                     *
*  File Name           :  Themecatalog_testcase.c                                 *
*  Author              :  Praveen P Sabade                                    *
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
#include "nativeunittest.h"
#include "gimtypes.h"
#include "resourcepool.h"
#include "girgitmanager.h"
#include "GiMUnitTest.h"
#include "girgitcontrol.h"
#include "triggerhandler.h"
#include "loaderfactory.h"
#include "themecatalog_testcase.h"



extern STATUS THEMECATALOG_testcase1(void);
extern STATUS THEMECATALOG_testcase2(void);

static BOOLEAN f_suite_init = FALSE;
static ULONG f_current_testcase_id = 0;

static GirgitResourcePoolStatusHandler_TestCase(_in_ int resPoolStatus)
{
    f_suite_init = TRUE;

	if(GIRGIT_RP_READY == resPoolStatus)
	{
        GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(NULL);
		ThemeCatalog_ExecuteTestCase(f_current_testcase_id);
	}
}
STATUS
	ThemeCatalog_ExecuteTestCase(_in_ ULONG testcase_id)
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
			    case GiM_THEME_CATALOG_TEST_CASE_ID_1:
			    {
                    status = THEMECATALOG_testcase1();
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

