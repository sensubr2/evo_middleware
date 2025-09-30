#include <CUnit.h>
#ifdef CUNIT_USE_BASIC
#include "Basic.h"
#else   /* CUNIT_USE_BASIC */
#include "Automated.h"
#endif  /* CUNIT_USE_BASIC */

#include "rum_test.h"

#if 0
int32_t Add_TestCases(CU_pSuite pSuite)
{
    int test_status = 0;

    do 
    {
        /* General API Interfaces test */
        if (NULL == CU_add_test(pSuite, "SYSTEMUTIL_XML_Init(): Test Single API Instance", testcase1))
        {
            break;
        }


        test_status = 0;
        
    }while(0);


    if(1 == test_status)
    {
        CU_cleanup_registry();
    }

    return (int32_t) CU_get_error(); 
}


int main()
{
    int cu_error_status = -1;
    CU_pSuite pSuite = NULL;
	do
	{
			if (CUE_SUCCESS != CU_initialize_registry())
			{					 
				cu_error_status = CU_get_error();		   
				break;
			}
			
			/* add a suite to the registry */
			pSuite = CU_add_suite("RUM Test Suite", initRUMSuite, termRUMSuite);
			if (NULL == pSuite)
			{		 
				CU_cleanup_registry();
				cu_error_status = CU_get_error();
				break;
			}
				
			/* add dlist tests to the suite */
			if (CUE_SUCCESS != Add_TestCases(pSuite))
			{
				cu_error_status = CU_get_error();
				break;
			}
			
#ifdef CUNIT_USE_BASIC
			CU_basic_run_tests();
#else   /* CUNIT_USE_BASIC */
	
			CU_automated_run_tests();
			CU_list_tests_to_file();
			CU_cleanup_registry();
	
#endif  /* CUNIT_USE_BASIC */
	
			cu_error_status = CU_get_error();
	
		} while(0);
	
		
		return cu_error_status ;
}

#endif

