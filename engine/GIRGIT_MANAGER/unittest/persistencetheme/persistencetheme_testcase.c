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
*  File Name           :  persistencetheme_testcase.c                                 *
*  Author              :  Prithvi R                                    *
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
#include "gimutil.h"
#include "gimadapter.h"
#include "girgitmanager.h"
#include "girgitconfig.h"
#include "girgitcontrol.h"
#include "girgitparser.h"
#include "nativeunittest.h"
#include "GiMUnitTest.h"


#include "persistencetheme_testcase.h"

/* Need to close file at end of testcase, since this frees memory used by test case */
static GiM_TAG file_handle = FILE_HANDLE_NULL;    

extern STATUS PersistenceTheme_TestCase1(void);
extern STATUS PersistenceTheme_TestCase2(void);
extern STATUS PersistenceTheme_TestCase3(void);
extern STATUS PersistenceTheme_TestCase4(void);

static BOOLEAN f_suite_init = FALSE;
static ULONG f_current_testcase_id = 0;

static GirgitResourcePoolStatusHandler_TestCase(_in_ int resPoolStatus)
{
    f_suite_init = TRUE;

	if(GIRGIT_RP_READY == resPoolStatus)
	{
        GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(NULL);
		PersistenceTheme_ExecuteTestCase(f_current_testcase_id);
	}
}

STATUS
	PersistenceTheme_ExecuteTestCase(_in_ ULONG testcase_id)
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
                case GiM_PERSISTENCE_THEME_TEST_CASE_ID_1:
                    status = PersistenceTheme_TestCase1();
                    break;

                case GiM_PERSISTENCE_THEME_TEST_CASE_ID_2:
                    status = PersistenceTheme_TestCase2();
                    break;

                case GiM_PERSISTENCE_THEME_TEST_CASE_ID_3:
                    status = PersistenceTheme_TestCase3();
                    break;

                case GiM_PERSISTENCE_THEME_TEST_CASE_ID_4:
                    status = PersistenceTheme_TestCase4();
				    break;
                 
                default:
            	    break;
		    }
        }
		return status;
	}





