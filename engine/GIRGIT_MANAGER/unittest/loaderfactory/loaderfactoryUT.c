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
*  Task/Module Name    :  LoaderFactory                                    *
*  File Name           :  LoaderFactoryUT.c                                 *
*  Author              :  Venkata G                                    *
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
#include "triggerhandler.h"

#include "LoaderFactoryUT.h"

extern GiM_STATUS LoaderFactoryUT_TestCase1(void);
extern GiM_STATUS LoaderFactoryUT_TestCase2(void);
extern GiM_STATUS LoaderFactoryUT_TestCase3(void);
extern GiM_STATUS LoaderFactoryUT_TestCase4(void);
extern GiM_STATUS LoaderFactoryUT_TestCase5(void);
extern GiM_STATUS LoaderFactoryUT_TestCase6(void);
extern GiM_STATUS LoaderFactoryUT_TestCase7(void);
extern GiM_STATUS LoaderFactoryUT_TestCase8(void);
extern GiM_STATUS LoaderFactoryUT_TestCase9(void);
extern GiM_STATUS LoaderFactoryUT_TestCase10(void);
extern GiM_STATUS LoaderFactoryUT_TestCase11(void);
extern GiM_STATUS LoaderFactoryUT_TestCase12(void);
extern GiM_STATUS LoaderFactoryUT_TestCase13(void);
extern GiM_STATUS LoaderFactoryUT_TestCase14(void);
extern GiM_STATUS LoaderFactoryUT_TestCase15(void);
extern GiM_STATUS LoaderFactoryUT_TestCase16(void);
extern GiM_STATUS LoaderFactoryUT_TestCase17(void);
extern GiM_STATUS LoaderFactoryUT_TestCase18(void);
extern GiM_STATUS LoaderFactoryUT_TestCase19(void);

STATUS
	LoaderFactoryUT_ExecuteTestCase(_in_ ULONG testcase_id)
	{
	    STATUS  status  = GiM_ERROR;

		switch(testcase_id)
        {
			case GiM_LOADER_FACTORY_TEST_CASE_ID_1:
			{
                status = LoaderFactoryUT_TestCase1();
			}
			break;

			case GiM_LOADER_FACTORY_TEST_CASE_ID_2:
			{
                status = LoaderFactoryUT_TestCase2();
			}
			break;

			case GiM_LOADER_FACTORY_TEST_CASE_ID_3:
			{
                status = LoaderFactoryUT_TestCase3();
			}
			break;

			case GiM_LOADER_FACTORY_TEST_CASE_ID_4:
			{
                status = LoaderFactoryUT_TestCase4();
			}
			break;

			case GiM_LOADER_FACTORY_TEST_CASE_ID_5:
			{
                status = LoaderFactoryUT_TestCase5();
			}
			break;

			case GiM_LOADER_FACTORY_TEST_CASE_ID_6:
			{
                status = LoaderFactoryUT_TestCase6();
			}
			break;

			case GiM_LOADER_FACTORY_TEST_CASE_ID_7:
			{
                status = LoaderFactoryUT_TestCase7();
			}
			break;

			case GiM_LOADER_FACTORY_TEST_CASE_ID_8:
			{
                status = LoaderFactoryUT_TestCase8();
			}
			break;

			case GiM_LOADER_FACTORY_TEST_CASE_ID_9:
			{
                status = LoaderFactoryUT_TestCase9();
			}
			break;

			case GiM_LOADER_FACTORY_TEST_CASE_ID_10:
			{
                status = LoaderFactoryUT_TestCase10();
			}
			break;

			case GiM_LOADER_FACTORY_TEST_CASE_ID_11:
			{
                status = LoaderFactoryUT_TestCase11();

			}
			break;

			case GiM_LOADER_FACTORY_TEST_CASE_ID_12:
			{
                status = LoaderFactoryUT_TestCase12();
			}
			break;

            case GiM_LOADER_FACTORY_TEST_CASE_ID_13:
            {
                status = LoaderFactoryUT_TestCase13();
            }
            break;

			case GiM_LOADER_FACTORY_TEST_CASE_ID_14:
			{
                status = LoaderFactoryUT_TestCase14();
			}
			break;

            case GiM_LOADER_FACTORY_TEST_CASE_ID_15:
            {
                status = LoaderFactoryUT_TestCase15();
            }
            break;

            case GiM_LOADER_FACTORY_TEST_CASE_ID_16:
            {
                status = LoaderFactoryUT_TestCase16();
            }
            break;

            case GiM_LOADER_FACTORY_TEST_CASE_ID_17:
            {
                status = LoaderFactoryUT_TestCase17();
            }
            break;

            case GiM_LOADER_FACTORY_TEST_CASE_ID_18:
            {
                status = LoaderFactoryUT_TestCase18();
            }
            break;

            case GiM_LOADER_FACTORY_TEST_CASE_ID_19:
            {
                status = LoaderFactoryUT_TestCase19();
            }
            break;

            default:
            {
            }
            break;
		}
		return status;
	}

