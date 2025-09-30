#include <stdio.h>
#include <string.h>
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

#include "system_common.h"
#include "gsa_types.h"

#include "gsa_test_header.h"

#include "gsa.h"
#include "gsa_api.h"
#include "gsa_plugin.h"
#include "gsa_test_interfaces.h"

#define Num_of_criteria_1       1

#define Num_of_criteria_2       4


TEST_DATA_TBL g_test_data_tbl[] =
{
    {GSA_PARAM_TYPE_RESULT_NAME,                "GSA_PARAM_TYPE_RESULT_NAME_str",           0 },
    {GSA_PARAM_TYPE_RESULT_SYNOPSIS,            "GSA_PARAM_TYPE_RESULT_SYNOPSIS_str",       0 },
    {GSA_PARAM_TYPE_ALL_STRING_FIELDS,          "GSA_PARAM_TYPE_ALL_STRING_FIELDS_str",     0 },
    {GSA_PARAM_TYPE_PERSON_FAMILY_NAME,         "GSA_PARAM_TYPE_PERSON_FAMILY_NAME_str",    0 },
    {GSA_PARAM_TYPE_PERSON_GIVEN_NAME,          "GSA_PARAM_TYPE_PERSON_GIVEN_NAME_str",     0 },
    {GSA_PARAM_TYPE_PERSON_TITLE,               "GSA_PARAM_TYPE_PERSON_TITLE_str",          0 },
    {GSA_PARAM_TYPE_CHARACTER_CREDIT,           "GSA_PARAM_TYPE_CHARACTER_CREDIT_str",      0 },
    {GSA_PARAM_TYPE_ORGANIZATION_CREDIT,        "GSA_PARAM_TYPE_ORGANIZATION_CREDIT_str",   0 },
    {GSA_PARAM_TYPE_KEYWORD,                    "GSA_PARAM_TYPE_KEYWORD_str",               0 },
  	{GSA_PARAM_TYPE_GENRE,                      "",                                         2 },
    //{GSA_PARAM_TYPE_SEARCH_CONFIGURATION,       "",                                         0,  { &f_search_config, sizeof(GSA_SEARCH_CONFIGURATIONS )}}
};

TEST_DATA_TBL g_test_data_tb2[] =
{
    {GSA_PARAM_TYPE_RESULT_NAME,                ":GSA_PARAM_TYPE_RESULT_NAME_str_ow",           0 },
    {GSA_PARAM_TYPE_RESULT_SYNOPSIS,            ":GSA_PARAM_TYPE_RESULT_SYNOPSIS_str_ow",       0 },
    {GSA_PARAM_TYPE_ALL_STRING_FIELDS,          ":GSA_PARAM_TYPE_ALL_STRING_FIELDS_str_ow",     0 },
    {GSA_PARAM_TYPE_PERSON_FAMILY_NAME,         "GSA_PARAM_TYPE_PERSON_FAMILY_NAME_str_ow",    0 },
    {GSA_PARAM_TYPE_PERSON_GIVEN_NAME,          "GSA_PARAM_TYPE_PERSON_GIVEN_NAME_str_ow",     0 },
    {GSA_PARAM_TYPE_PERSON_TITLE,               "GSA_PARAM_TYPE_PERSON_TITLE_str_ow",          0 },
    {GSA_PARAM_TYPE_CHARACTER_CREDIT,           "GSA_PARAM_TYPE_CHARACTER_CREDIT_str_ow",      0 },
    {GSA_PARAM_TYPE_ORGANIZATION_CREDIT,        "GSA_PARAM_TYPE_ORGANIZATION_CREDIT_str_ow",   0 },
    {GSA_PARAM_TYPE_KEYWORD,                    "GSA_PARAM_TYPE_KEYWORD_str_ow",               0 },
  	{GSA_PARAM_TYPE_GENRE,                      "",                                         2 },
   // {GSA_PARAM_TYPE_SEARCH_CONFIGURATION,       "",                                         0,  { &f_search_config, sizeof(GSA_SEARCH_CONFIGURATIONS )}}
};



/************************************************************************

			PARAMETER BAG CREATE/DESTROY TEST CASES

************************************************************************/

/*------------------------------------------------------------------------
 *  TESTCASE: GSA_P001_CreateDestroyParamBag
 *
 *  \Brief --- Tests creation and destruction of the param bag.
 *
 * -----------------------------------------------------------------------
 */
void Test_GSA_PARAMMGR_ParameterBagCreateDestroy()
{

    //GSA_BASIC_STATUS ret_val;
	GSA_PARAMETER_BAG handle;
	SYSTEM_STATUS sys_status;
	GSA_API_STATUS ret_api_val;

    printf("Test_GSA_PARAMMGR_ParameterBagCreateDestroyn");

    ret_api_val = GSA_API_Init();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

	sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&handle);
	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

	sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle);

	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

     ret_api_val = GSA_API_Term();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);
}

void Test_GSA_PARAMMGR_ParameterBagCreateDestroyEx()
{

    //GSA_BASIC_STATUS ret_val;
	GSA_PARAMETER_BAG handle;
	SYSTEM_STATUS sys_status;
	GSA_API_STATUS ret_api_val;

    printf("\n*** Inside Test_GSA_PARAMMGR_ParameterBagCreateDestroyEx: Entry\n");

    ret_api_val = GSA_API_Init();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

	sys_status = GSA_PARAMMGR_API_ParameterBagCreateEx(&handle, GSA_PARAMBAG_TYPE_REQUEST);
	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

	sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle);
	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

     sys_status = GSA_PARAMMGR_API_ParameterBagCreateEx(&handle, GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD);
     CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

     sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle);
     CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

     ret_api_val = GSA_API_Term();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

    printf("\n*** Inside Test_GSA_PARAMMGR_ParameterBagCreateDestroyEx: Exit\n");

}


/*------------------------------------------------------------------------
 *  TESTCASE: GSA_P002_MaxParamBagCreation
 *
 *  \Brief --- Tests the maximum param possible param bags creation.
 *
 * -----------------------------------------------------------------------
 */
void Test_GSA_PARAMMGR_MAX_ParameterBagCreate()
{

		uint32_t l_index;
		uint32_t number_of_bags=0U;
		//GSA_BASIC_STATUS ret_val;
	  	GSA_PARAMETER_BAG handle[GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS + 1U];
		SYSTEM_STATUS sys_status;
		GSA_API_STATUS ret_api_val;

		//GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS = Test_Get_MAX_PARAM_BAG();
        printf("Test_GSA_PARAMMGR_MAX_ParameterBagCreate");
		ret_api_val = GSA_API_Init();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

		for (l_index=0U;l_index<GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS;l_index++)
		{
			sys_status= GSA_PARAMMGR_API_ParameterBagCreate(&handle[l_index]);
			CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

			if(sys_status == GSA_API_STATUS_OK)
			{
				number_of_bags++;
			}
		}

		printf("value of no. of bags:%d\n",number_of_bags);

		sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&handle[l_index]);
		CU_ASSERT_NOT_EQUAL(sys_status, GSA_API_STATUS_OK);

		CU_ASSERT_EQUAL(number_of_bags, GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS);

		for(l_index = 0U;l_index<number_of_bags;l_index++)
		{
			sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle[l_index]);

			CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

		}


		sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(&handle[l_index]);
		CU_ASSERT_NOT_EQUAL(sys_status, GSA_API_STATUS_OK);

		 ret_api_val = GSA_API_Term();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);



}


/*------------------------------------------------------------------------
 *  TESTCASE: GSA_P002_MaxParamBagCreation
 *
 *  \Brief --- Tests the maximum param possible param bags creation.
 *
 * -----------------------------------------------------------------------
 */
void Test_GSA_PARAMMGR_MAX_ParameterBagCreateEx()
{

		uint8_t l_index;
		uint8_t number_of_bags=0;
		//GSA_BASIC_STATUS ret_val;
	  	GSA_PARAMETER_BAG handle[GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS+2];
		SYSTEM_STATUS sys_status;
		GSA_API_STATUS ret_api_val;

		//GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS = Test_Get_MAX_PARAM_BAG();
        printf("\n*** Inside Test_GSA_PARAMMGR_MAX_ParameterBagCreateEx: Entry\n");

		ret_api_val = GSA_API_Init();
	    CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

        // Creation & deletion of Request parambag.. Max request parambag's alloced is GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS

		for (l_index=0;l_index<GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS;l_index++)
		{
			sys_status= GSA_PARAMMGR_API_ParameterBagCreateEx(&handle[l_index],GSA_PARAMBAG_TYPE_REQUEST);
			CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

			if(sys_status == GSA_API_STATUS_OK)
			{
				number_of_bags++;
			}
		}
		printf("Number of request parambags:%d. GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS: %d\n",number_of_bags,GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS);

		sys_status = GSA_PARAMMGR_API_ParameterBagCreateEx(&handle[l_index],GSA_PARAMBAG_TYPE_REQUEST);
        if(sys_status == GSA_API_STATUS_OUT_OF_RESOURCE)
        {
            printf("\nUnable to create \"Request\" parambags.(Expected Behavior)   Max Request Parambag: %ld, Actual request parambags = %ld\n",GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS,number_of_bags);
        }

		CU_ASSERT_NOT_EQUAL(sys_status, GSA_API_STATUS_OUT_OF_RESOURCE);
		CU_ASSERT_EQUAL(number_of_bags, GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS);

		for (l_index=0;l_index<number_of_bags;l_index++)
		{
			sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle[l_index]);

			CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

		}
		sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle[l_index]);
		CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

        // Creation & deletion of Response parambag..
        number_of_bags=0;
         for (l_index=0;l_index<=GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS;l_index++)
         {
             sys_status= GSA_PARAMMGR_API_ParameterBagCreateEx(&handle[l_index],GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD);
             CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

             if(sys_status == GSA_API_STATUS_OK)
             {
                 number_of_bags++;
             }

             if(sys_status == GSA_API_STATUS_OUT_OF_RESOURCE)
             {
                 printf("\nError: Unable to create \"Response\" parambags. No restriction on number of response Parambags. Actual response parambags = %ld\n",number_of_bags);
                 CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OUT_OF_RESOURCE);
             }
         }

         printf("Number of response parambags:%d. GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS: %d\n",number_of_bags,GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS);

         for (l_index=0;l_index<number_of_bags;l_index++)
         {
             sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle[l_index]);

             CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

         }

         sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(&handle[l_index]);
         CU_ASSERT_NOT_EQUAL(sys_status, GSA_API_STATUS_OK);

		 ret_api_val = GSA_API_Term();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

    printf("\n*** Inside Test_GSA_PARAMMGR_MAX_ParameterBagCreateEx: Exit\n");

}


/*------------------------------------------------------------------------
 *  TESTCASE: GSA_P003_FreeAndAllotParamBags
 *
 *  \Brief ---Test case creates maximum param bags, frees some number of bags then
 *                allocates freed bags.
 *
 * -----------------------------------------------------------------------
 */

void Test_GSA_PARAMMGR_MAX_FreeAndAllotParameterBag()

{
		uint8_t l_index;
		uint8_t number_of_bags_to_free=10;
		//GSA_BASIC_STATUS ret_val;
		GSA_PARAMETER_BAG handle[GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS];
		SYSTEM_STATUS sys_status;
		GSA_API_STATUS ret_api_val;

		//GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS = Test_Get_MAX_PARAM_BAG();

        ret_api_val = GSA_API_Init();
		CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

		for (l_index=0;l_index<GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS;l_index++)
		{
				/*Creating all bags*/
			sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&handle[l_index]);
			CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
			if(sys_status != GSA_API_STATUS_OK)
			{
				break;
			}
		}


		for(l_index = 0;l_index<number_of_bags_to_free;l_index++)
		{
				/*Free some bags*/
			sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle[l_index]);
			CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
			if(sys_status != GSA_API_STATUS_OK)
			{
				break;
			}
		}

		for(l_index = 0;l_index<number_of_bags_to_free;l_index++)
		{
				/*Recreating destroyed bags*/
			sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&handle[l_index]);
			CU_ASSERT_EQUAL(sys_status,GSA_API_STATUS_OK);
			if(sys_status != GSA_API_STATUS_OK)
			{
				break;
			}
		}

				//one more bag

		for(l_index = 0;l_index<GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS;l_index++)
		{
				/*Destroying all bags*/
			sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle[l_index]);
			CU_ASSERT_EQUAL(sys_status,GSA_API_STATUS_OK);
			if(sys_status != GSA_API_STATUS_OK)
			{
				break;
			}
		}

         ret_api_val = GSA_API_Term();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

}


/*------------------------------------------------------------------------
 *  TESTCASE: GSA_P003_FreeAndAllotParamBagsEx
 *
 *  \Brief ---Test case creates maximum param bags, frees some number of bags then
 *                allocates freed bags.
 *
 * -----------------------------------------------------------------------
 */

void Test_GSA_PARAMMGR_MAX_FreeAndAllotParameterBagEx()

{
		uint8_t l_index;
		uint8_t number_of_bags_to_free=10;
		//GSA_BASIC_STATUS ret_val;
		GSA_PARAMETER_BAG handle[GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS];
		SYSTEM_STATUS sys_status;
		GSA_API_STATUS ret_api_val;

		//GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS = Test_Get_MAX_PARAM_BAG();

        printf("\n*** Inside Test_GSA_PARAMMGR_MAX_ParameterBagCreateEx: Entry\n");

        ret_api_val = GSA_API_Init();
		CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

		for (l_index=0;l_index<GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS;l_index++)
		{
				/*Creating all bags*/
			sys_status = GSA_PARAMMGR_API_ParameterBagCreateEx(&handle[l_index],GSA_PARAMBAG_TYPE_REQUEST);
			CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
			if(sys_status != GSA_API_STATUS_OK)
			{
				break;
			}
		}


		for(l_index = 0;l_index<number_of_bags_to_free;l_index++)
		{
				/*Free some bags*/
			sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle[l_index]);
			CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
			if(sys_status != GSA_API_STATUS_OK)
			{
				break;
			}
		}

		for(l_index = 0;l_index<number_of_bags_to_free;l_index++)
		{
				/*Recreating destroyed bags*/
			sys_status = GSA_PARAMMGR_API_ParameterBagCreateEx(&handle[l_index],GSA_PARAMBAG_TYPE_REQUEST);
			CU_ASSERT_EQUAL(sys_status,GSA_API_STATUS_OK);
			if(sys_status != GSA_API_STATUS_OK)
			{
				break;
			}
		}

				//one more bag

		for(l_index = 0;l_index<GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS;l_index++)
		{
				/*Destroying all bags*/
			sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle[l_index]);
			CU_ASSERT_EQUAL(sys_status,GSA_API_STATUS_OK);
			if(sys_status != GSA_API_STATUS_OK)
			{
				break;
			}
		}

         for (l_index=0;l_index<GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS;l_index++)
         {
                 /*Creating all bags*/
             sys_status = GSA_PARAMMGR_API_ParameterBagCreateEx(&handle[l_index],GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD);
             CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
             if(sys_status != GSA_API_STATUS_OK)
             {
                 break;
             }
         }


         for(l_index = 0;l_index<number_of_bags_to_free;l_index++)
         {
                 /*Free some bags*/
             sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle[l_index]);
             CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
             if(sys_status != GSA_API_STATUS_OK)
             {
                 break;
             }
         }

         for(l_index = 0;l_index<number_of_bags_to_free;l_index++)
         {
                 /*Recreating destroyed bags*/
             sys_status = GSA_PARAMMGR_API_ParameterBagCreateEx(&handle[l_index],GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD);
             CU_ASSERT_EQUAL(sys_status,GSA_API_STATUS_OK);
             if(sys_status != GSA_API_STATUS_OK)
             {
                 break;
             }
         }

                 //one more bag

         for(l_index = 0;l_index<GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS;l_index++)
         {
                 /*Destroying all bags*/
             sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle[l_index]);
             CU_ASSERT_EQUAL(sys_status,GSA_API_STATUS_OK);
             if(sys_status != GSA_API_STATUS_OK)
             {
                 break;
             }
         }

         ret_api_val = GSA_API_Term();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

    printf("\n*** Inside Test_GSA_PARAMMGR_MAX_ParameterBagCreateEx: Exit\n");

}


/*------------------------------------------------------------------------
 *  TESTCASE: GSA_N005_InvalidParamBagCreateDestroy
 *
 *  \Brief --- Tests creation and destruction of a param bag for invalid handle
 *
 * -----------------------------------------------------------------------
 */
void Test_GSA_PARAMMGR_INVALID_ParameterBagCreateDestroy()
{
	GSA_BASIC_STATUS ret_val;
	SYSTEM_STATUS sys_status;
	GSA_API_STATUS ret_api_val;

    printf("Inside Test_GSA_PARAMMGR_INVALID_ParameterBagCreateDestroy\n");

    ret_api_val = GSA_API_Init();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

   	sys_status = GSA_PARAMMGR_API_ParameterBagCreate(NULL);

    printf("sys_status = 0x%x\n",sys_status);
    printf("GSA_API_STATUS_INVALID_PARAM = 0x%x\n",GSA_API_STATUS_INVALID_PARAM);

	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_INVALID_PARAM);

    printf("Going to call Test_GSA_PARAMMGR_INVALID_ParameterBagCreateDestroy\n");
	sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(NULL);
	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_INVALID_PARAM);

     ret_api_val = GSA_API_Term();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);
}

/*------------------------------------------------------------------------
 *  TESTCASE: GSA_N005_InvalidParamBagCreateDestroy
 *
 *  \Brief --- Tests creation and destruction of a param bag for invalid handle
 *
 * -----------------------------------------------------------------------
 */
void Test_GSA_PARAMMGR_INVALID_ParameterBagCreateDestroyEx()
{
	GSA_BASIC_STATUS ret_val;
	SYSTEM_STATUS sys_status;
	GSA_API_STATUS ret_api_val;

    printf("\n*** Inside Test_GSA_PARAMMGR_INVALID_ParameterBagCreateDestroyEx: Entry\n");

    ret_api_val = GSA_API_Init();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

   	sys_status = GSA_PARAMMGR_API_ParameterBagCreateEx(NULL,GSA_PARAMBAG_TYPE_UNDEF);

    printf("sys_status = 0x%x\n",sys_status);
    printf("GSA_API_STATUS_INVALID_PARAM = 0x%x\n",GSA_API_STATUS_INVALID_PARAM);

	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_INVALID_PARAM);

    printf("Going to call Test_GSA_PARAMMGR_INVALID_ParameterBagCreateDestroy\n");
	sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(NULL);
	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_INVALID_PARAM);


    sys_status = GSA_PARAMMGR_API_ParameterBagCreateEx(NULL,GSA_PARAMBAG_TYPE_REQUEST);

    printf("Request parambag.. sys_status = 0x%x\n",sys_status);
    printf("GSA_API_STATUS_INVALID_PARAM = 0x%x\n",GSA_API_STATUS_INVALID_PARAM);

	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_INVALID_PARAM);

    printf("Going to call Test_GSA_PARAMMGR_INVALID_ParameterBagCreateDestroy\n");
	sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(NULL);
	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_INVALID_PARAM);


     sys_status = GSA_PARAMMGR_API_ParameterBagCreateEx(NULL,GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD);

     printf("Response parambag.. sys_status = 0x%x\n",sys_status);
     printf("GSA_API_STATUS_INVALID_PARAM = 0x%x\n",GSA_API_STATUS_INVALID_PARAM);

     CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_INVALID_PARAM);

     printf("Going to call Test_GSA_PARAMMGR_INVALID_ParameterBagCreateDestroy\n");
     sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(NULL);
     CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_INVALID_PARAM);


     ret_api_val = GSA_API_Term();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

    printf("\n*** Inside Test_GSA_PARAMMGR_INVALID_ParameterBagCreateDestroyEx: Entry\n");
}



/************************************************************************

			PARAMETER BAG SET/GET PARAMETER TEST CASES

************************************************************************/

/*------------------------------------------------------------------------
 *  TESTCASE: GSA_P010_SetGetParameters
 *
 *  \Brief --- This case sets the params to the created param bag then verifies the set params
 *                  by getting params from the corrosponding param bag
 * -----------------------------------------------------------------------
 */


void Test_GSA_PARAMMGR_ParameterBagSetGetParameters()
{

	uint32_t src_mask = 0x01U;
    uint8_t l_index,p_index,num_of_params = 0;
	GSA_BASIC_STATUS ret_val;
    GSA_PARAMETER_BAG handle;
    GSA_PARAMETER_BAG_PARAMETER l_data[GSA_TESTSUITE_MAX_PARAM];
	uint8_t num_crit=0;
	SYSTEM_STATUS sys_status;
	GSA_API_STATUS ret_api_val;


	static GSA_SEARCH_CONFIGURATIONS f_search_config1 ;
	static GSA_SEARCH_CONFIGURATIONS l_search_config2;
	static GSA_SEARCH_CONFIGURATIONS * l_pSearch_config3;
	//static GSA_AUTOCOMPLETE_CONFIGURATIONS f_autocomp_config = {1,GSA_SEARCH_LANGUAGE_START,GSA_SEARCH_CHAR_ENCODING_START,GSA_SEARCH_STRING_TYPE_DVB_STRING};
	static GSA_AUTOCOMPLETE_CONFIGURATIONS f_autocomp_config = {
	                                                                {{1,1},
                                                                      1
                                                                    },
                                                                        1,
                                                                        1,
                                                                        1,
                                                                        1,
                                                                        1,
                                                                        1,
                                                                        1,
                                                                        1
                                                               }
                                                                ;
	static GSA_AUTOCOMPLETE_CONFIGURATIONS f_autocomp_config1 = {{{0,0},0},0,0,0,0,0};

	GSA_AUTOCOMPLETE_CONFIGURATIONS * f_autocomp_config2 = NULL;


	GSA_PARAMETER_BAG_PARAMETER a_data = {0,0};
	GSA_PARAMETER_BAG_PARAMETER b_data = {0,0};
	GSA_PARAMETER_BAG_PARAMETER c_data = {0,0};
	GSA_PARAMETER_BAG_PARAMETER d_data = {0,0};
    GSA_PARAMETER_BAG_PARAMETER e_data = {0,0};
    GSA_PARAMETER_BAG_PARAMETER f_data = {0,0};

    GSA_SEARCH_STRING_INFO string_info1, string_info2;
    SYSTEMLANG_ISO639  language;
    SYSTEMSTRING_Handle string_handle;
    SYSTEMSTRING_CompareResult comp_result = SYSTEMSTRING_COMPARE_RESULT_UNDEF;
    uint8_t test_string[20] = "test_string";

     GSA_ARR_PARAMETER_LIST arr_param_list, arr_param_list2;
     GSA_ARR_PARAMETER   *arr_filters = NULL;

     /******* Call Function to set the data values for SEARCH CONFIG**********/
	setSearchConfig(&f_search_config1);

    ret_api_val = GSA_API_Init();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

    sys_status = SYSTEMLANG_MapIso639("eng",&language);
    if(SYSTEMLANG_STATUS_OK != sys_status)
    {
        printf("SYSTEMLANG_MapIso639 failed in GSA_Auto_Complete_Search_Call_Back\n");
    }

    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&handle);
	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);


#if 1
   	for(l_index = 0; l_index < 5 ;	l_index++)
	{
	      /* set creteria into the Data which we will pass to  GSA_PARAMMGR_ParameterBagSetParameter */

        num_of_params = SetValuesFunc( l_data,
                                       GSA_TESTSUITE_MAX_PARAM,
                                       g_test_data_tbl,
                                       sizeof(g_test_data_tbl)/sizeof(TEST_DATA_TBL),
                                       src_mask );



	    sys_status = GSA_PARAMMGR_API_ParameterBagSetParameter( handle, l_data,num_of_params );
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

		if(sys_status != GSA_API_STATUS_OK)
		{
            CU_ASSERT_FATAL(0);
            break;
		}

        for(p_index = 0; p_index < GSA_TESTSUITE_MAX_PARAM ;  p_index++)
        {
          if( (l_data[p_index].type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
            (l_data[p_index].type < GSA_PARAM_TYPE_STRING_INVLAID_HIGH))
            {
                if((l_data[p_index].data.string_data.string.system_string != SYSTEMSTRING_NULL_HANDLE)
                    && (l_data[p_index].data.string_data.string_type == GSA_STRING_TYPE_SYSTEM_STRING))
                    {
                        SYSTEMSTRING_Destroy(l_data[p_index].data.string_data.string.system_string);
                    }

            }
        }

        src_mask = src_mask <<1;

	}



	/*Resetting the Source values*/
    src_mask = 0x01U;


	for(l_index = 0; l_index < 5 ; l_index++)
	{

    	    /*allocate memory to get data from the bag*/

        num_of_params = InitGetFunc( l_data,
                                     GSA_TESTSUITE_MAX_PARAM,
                                     g_test_data_tbl,
                                     sizeof(g_test_data_tbl)/sizeof(TEST_DATA_TBL),
                                     src_mask );
		printf("\n\n\n\nNum---------Cross verify num_params-------::%d\n\n", num_of_params);
			/*get data from the bag*/

        sys_status = GSA_PARAMMGR_API_ParameterBagGetParameter( handle,
        												 l_data,
        												 num_of_params );
		CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
		printf("Before Calll...to GSA_PARAMMGR_API_GetCriteriaCount \n\n");

		sys_status = GSA_PARAMMGR_API_GetCriteriaCount(handle,src_mask,&num_crit);
		printf("\n\n\n\nNum---------Criteria-------::%d\n\n", num_crit);
		CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    	/* Cross verify if the retrived data is correct*/
		ret_val = GSA_TEST_PARAMMGR_CrossVerify( l_data,
			                                      num_of_params,
			                                      g_test_data_tbl,
			                                      sizeof(g_test_data_tbl)/sizeof(TEST_DATA_TBL),
			                                      src_mask );

        CU_ASSERT_EQUAL(ret_val, GSA_STATUS_OK);


		src_mask = src_mask <<1;
      }
#endif
	/******* Setting the values for aggre datat types*******/

	a_data.type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
	a_data.sources = GSA_SEARCH_SOURCE_SI;
	a_data.validity = GSA_PARAMETER_VALID;

	printf("\n\n\n->>>> Before\n\n\n");

	a_data.data.aggr_data.pData = &f_search_config1;
	a_data.data.aggr_data.data_len = sizeof(f_search_config1);

	printf("\nAddress of f_ser_con:0x%x\n",&f_search_config1);
	printf("\nAddress of f_ser_con:0x%x\n",a_data.data.aggr_data.pData);

	sys_status = GSA_PARAMMGR_API_ParameterBagSetParameter( handle,
												    &a_data,
												    1 );

    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

	b_data.type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
	b_data.sources = GSA_SEARCH_SOURCE_SI;
	b_data.validity = GSA_PARAMETER_INVALID;

	b_data.data.aggr_data.pData = &l_search_config2;
	b_data.data.aggr_data.data_len = sizeof(l_search_config2);

	sys_status = GSA_PARAMMGR_API_ParameterBagGetParameter(handle,
													&b_data,
													1);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

	printf("\n\n----<>b_data.valididty:%d\n\n",b_data.validity);

	printf("\n\nValues of a_data.data.aggr_data.pdata:%d",a_data.data.aggr_data.pData);

	printf("a_data = \n");

	printf("source:%d\n",a_data.sources);
	printf("valididty:%d\n",a_data.validity);
	printf("type:%d\n",a_data.type);
	if(GSA_PARAM_TYPE_SEARCH_CONFIGURATION == a_data.type)
	{

		l_pSearch_config3 = malloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
		l_pSearch_config3 = (GSA_SEARCH_CONFIGURATIONS*)a_data.data.aggr_data.pData;
		printf("\n\nvalues creteria,order:%d,field:%d,Num_sort:%d,encoding:%d\n,max_res:%d,partial:%d,search:%d,srtingtype:%d,num_sources:%d,sources:%d",
				l_pSearch_config3->sort_criteria.criteria->order_type,
				l_pSearch_config3->sort_criteria.criteria->field_type,
				l_pSearch_config3->sort_criteria.num_sort_criterion,
				l_pSearch_config3->char_encoding,
				l_pSearch_config3->max_results_req,
				l_pSearch_config3->partial_threshold,
				l_pSearch_config3->search_lang,
				l_pSearch_config3->string_type,
				l_pSearch_config3->source_list.num_sources,
				l_pSearch_config3->source_list.source[0]);
	}

	printf("\n\nValues of b_data.data.aggr_data.pdata:%d",b_data.data.aggr_data.pData);

	printf("\nb_data = \n");

	printf("Source:%d\n",b_data.sources);
	printf("valididty:%d\n",a_data.validity);
	printf("type:%d\n",a_data.type);


	if(GSA_PARAM_TYPE_SEARCH_CONFIGURATION == b_data.type)
		{

			l_pSearch_config3 = malloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
			l_pSearch_config3 = (GSA_SEARCH_CONFIGURATIONS*)b_data.data.aggr_data.pData;
			printf("\n\nvalues creteria,order:%d,field:%d,Num_sort:%d,encoding:%d\n,max_res:%d,partial:%d,search:%d,srtingtype:%d,num_sources:%d,souerces:%d",
				l_pSearch_config3->sort_criteria.criteria->order_type,
				l_pSearch_config3->sort_criteria.criteria->field_type,
				l_pSearch_config3->sort_criteria.num_sort_criterion,
				l_pSearch_config3->char_encoding,
				l_pSearch_config3->max_results_req,
				l_pSearch_config3->partial_threshold,
				l_pSearch_config3->search_lang,
				l_pSearch_config3->string_type,
				l_pSearch_config3->source_list.num_sources,
				l_pSearch_config3->source_list.source[0]);
		}




	if(!(memcmp(b_data.data.aggr_data.pData,a_data.data.aggr_data.pData,sizeof(GSA_SEARCH_CONFIGURATIONS))))
	{
		printf("\nDAta is equal\n");

	}
	else
	{
		printf("\nData is not equal\n");
		CU_ASSERT(0);
	}

	CU_ASSERT_EQUAL(ret_val, GSA_STATUS_OK);



	c_data.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
	c_data.sources = GSA_SEARCH_SOURCE_SI;
	c_data.validity = GSA_PARAMETER_VALID;



	c_data.data.aggr_data.pData = &f_autocomp_config;
	c_data.data.aggr_data.data_len = sizeof(f_autocomp_config);

	sys_status = GSA_PARAMMGR_API_ParameterBagSetParameter( handle,
												    &c_data,
												    1 );

    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);


	d_data.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
	d_data.sources = GSA_SEARCH_SOURCE_SI;
	d_data.validity = GSA_PARAMETER_INVALID;


	d_data.data.aggr_data.pData = &f_autocomp_config1;
	d_data.data.aggr_data.data_len = sizeof(f_autocomp_config1);


	sys_status= GSA_PARAMMGR_API_ParameterBagGetParameter(handle,
													&d_data,
													1);
	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

	f_autocomp_config2 = malloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
	f_autocomp_config2 = (GSA_AUTOCOMPLETE_CONFIGURATIONS*)c_data.data.aggr_data.pData;
	printf("Values which we set for AutoCommplete:-/\
                                 Char encoding :%d/\
                                    Max_results:%d/\
                                    serach lang:%d/\
                                    srting type:%d/\
                        avilable_keyword_disply:%d/\
                              next_char_support:%d/\
                                    search_type:%d/\
                                  sort_criteria:%d/\
                                  timeout_limit:%d/\
                                    \n\n\n\n",
    			f_autocomp_config2->char_encoding,
    			f_autocomp_config2->max_results,
    			f_autocomp_config2->search_lang,
    			f_autocomp_config2->string_type,
    			f_autocomp_config2->available_keywords_display,
    			f_autocomp_config2->next_char_support,
    			f_autocomp_config2->search_type,
    			f_autocomp_config2->sort_criteria,
    			f_autocomp_config2->time_out_limit);

	/*f_autocomp_config2 = malloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));*/
	f_autocomp_config2 = (GSA_AUTOCOMPLETE_CONFIGURATIONS*)d_data.data.aggr_data.pData;
	printf("Values which we got of AutoCommplete:/\
                                    Char encoding = :%d/\
                                    Max_results:%d/\
                                    serach lang:%d/\
                                    srting type:%d/\
                        avilable_keyword_disply:%d/\
                              next_char_support:%d/\
                                    search_type:%d/\
                                  sort_criteria:%d/\
                                  timeout_limit:%d/\
                                    \n\n\n\n",
        f_autocomp_config2->char_encoding,
        f_autocomp_config2->max_results,
        f_autocomp_config2->search_lang,
        f_autocomp_config2->string_type,
        f_autocomp_config2->available_keywords_display,
        f_autocomp_config2->next_char_support,
        f_autocomp_config2->search_type,
        f_autocomp_config2->sort_criteria,
        f_autocomp_config2->time_out_limit);



    if(!(memcmp(c_data.data.aggr_data.pData,
                d_data.data.aggr_data.pData,
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS))))
    {
    	printf("\nData is equal\n");

    }
    else
    {
    	printf("\nData is not equal\n");
    	CU_ASSERT(0);
    }

    //printf("\n\n\n Value of Aggre:type = %d\n\n\n",a_data.type);

    sys_status = SYSTEMSTRING_Create((uint8_t *)test_string,
                                    strlen(test_string),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    language,
                                    GSA_TEST_TRUE,
                                    &string_handle);

    e_data.type = GSA_PARAM_TYPE_SEARCH_STRING_INFO;
    e_data.sources = GSA_SEARCH_SOURCE_SI;
    e_data.validity = GSA_PARAMETER_VALID;

    string_info1.string_fields = GSA_SEARCH_SOURCE_SI;
    string_info1.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    string_info1.search_string.string.system_string = string_handle;

    e_data.data.aggr_data.pData = &string_info1;
    e_data.data.aggr_data.data_len = sizeof(string_info1);

    printf("\nAddress of f_ser_con:0x%x\n",&string_info1);
    printf("\nAddress of f_ser_con:0x%x\n",e_data.data.aggr_data.pData);

    sys_status = GSA_PARAMMGR_API_ParameterBagSetParameter( handle,
                                                            &e_data,
                                                            1 );
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    f_data.type = GSA_PARAM_TYPE_SEARCH_STRING_INFO;
    f_data.sources = GSA_SEARCH_SOURCE_SI;
    f_data.validity = GSA_PARAMETER_INVALID;

    f_data.data.aggr_data.pData = &string_info2;
    f_data.data.aggr_data.data_len = sizeof(string_info2);

    sys_status = GSA_PARAMMGR_API_ParameterBagGetParameter(handle,
                                                          &f_data,
                                                          1);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
    
    if((string_info1.string_fields == string_info2.string_fields) &&
       (string_info1.search_string.string_type == string_info2.search_string.string_type))
    {
        sys_status = SYSTEMSTRING_Compare(string_info1.search_string.string.system_string,
                             string_info2.search_string.string.system_string,
                             language,
                             &comp_result);
        CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

        if(comp_result != SYSTEMSTRING_COMPARE_RESULT_EQUAL)
        {
            printf("\n The system string handles are different \n");
            CU_ASSERT(0);
        }
    }
    else
    {
        printf("\n The system string info fields are different \n");
        CU_ASSERT(0);
    }

    memset(&e_data, 0 , sizeof(GSA_PARAMETER_BAG_PARAMETER));
    memset(&f_data, 0 , sizeof(GSA_PARAMETER_BAG_PARAMETER));

    arr_param_list.num_filter_parameters = 5U;

    arr_filters = (GSA_ARR_PARAMETER *)malloc(sizeof(GSA_ARR_PARAMETER) * arr_param_list.num_filter_parameters);

    for(l_index = 0; l_index < arr_param_list.num_filter_parameters; l_index++)
    {
        arr_filters[l_index].filter_type = l_index+1;
        arr_filters[l_index].filter_value = 1U;
    }
    arr_param_list.arr_filter_parameter = arr_filters;

    e_data.type = GSA_PARAM_TYPE_ARR_BOOKING_LIST;
    e_data.sources = GSA_SEARCH_SOURCE_DVR;
    e_data.validity = GSA_PARAMETER_VALID;

    e_data.data.aggr_data.pData = &arr_param_list;
    e_data.data.aggr_data.data_len = sizeof(arr_param_list);

    sys_status = GSA_PARAMMGR_API_ParameterBagSetParameter( handle,
                                                            &e_data,
                                                            1 );
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    f_data.type = GSA_PARAM_TYPE_ARR_BOOKING_LIST;
    f_data.sources = GSA_SEARCH_SOURCE_DVR;
    f_data.validity = GSA_PARAMETER_INVALID;

    f_data.data.aggr_data.pData = &arr_param_list2;
    f_data.data.aggr_data.data_len = sizeof(arr_param_list2);
    
    sys_status = GSA_PARAMMGR_API_ParameterBagGetParameter(handle,
                                                          &f_data,
                                                          1);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    if(arr_param_list.num_filter_parameters != arr_param_list2.num_filter_parameters)
    {
        CU_ASSERT(0);
    }
    else
    {
        for(l_index = 0; l_index < arr_param_list.num_filter_parameters; l_index++)
        {
            if((arr_param_list2.arr_filter_parameter[l_index].filter_type
                != arr_param_list.arr_filter_parameter[l_index].filter_type) &&
               (arr_param_list2.arr_filter_parameter[l_index].filter_value
                != arr_param_list.arr_filter_parameter[l_index].filter_value))
            {
                CU_ASSERT(0);
            }
        }
    }

    free(arr_filters);
    arr_filters = NULL;

    sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);


    ret_api_val = GSA_API_Term();
    CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

}


void Test_GSA_PARAMMGR_ParameterBagSetGetParametersEx()
{

	uint32_t src_mask = 0x01U;
    uint8_t l_index,p_index,num_of_params = 0;
	GSA_BASIC_STATUS ret_val;
    GSA_PARAMETER_BAG handle;
    GSA_PARAMETER_BAG_PARAMETER l_data[GSA_TESTSUITE_MAX_PARAM];
	uint8_t num_crit=0;
	SYSTEM_STATUS sys_status;
	GSA_API_STATUS ret_api_val;
    GSA_DVR_BOOKING_INFO     booking_info_list[5];
    GSA_ASSET_MEDIA_URL_INFO     asset_media_info[2];
    uint32_t    nb_values = 5;
    char provider_logo_url[50] = {"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.4.1."};
    char provider_logo_url1[55] = {"urn:nnds:Metro:metadata:MediaTypeCS:2013:4.18.13."};
    SYSTEMSTRING_Handle asset_media_url[2];
    SYSTEMLANG_ISO639 language;
    SYSTEMSTRING_CompareResult result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;

	GSA_DVR_BOOKING_INFO_LIST f_dvr_booking_info ;
	GSA_DVR_BOOKING_INFO_LIST l_dvr_booking_info;
	GSA_DVR_BOOKING_INFO_LIST * l_p_dvr_booking_info;

	GSA_ASSET_MEDIA_URL_INFO_LIST f_asset_media_url_info;
	GSA_ASSET_MEDIA_URL_INFO_LIST l_asset_media_url_info;

	GSA_PARAMETER_BAG_PARAMETER a_data = {0,0};
	GSA_PARAMETER_BAG_PARAMETER b_data = {0,0};
	GSA_PARAMETER_BAG_PARAMETER c_data = {0,0};
	GSA_PARAMETER_BAG_PARAMETER d_data = {0,0};

     printf("\n*** Inside Test_GSA_PARAMMGR_ParameterBagSetGetParametersEx: Entry\n");

    ret_api_val = GSA_API_Init();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

    booking_info_list[0].booking_type=GSA_DVR_BOOKING_TYPE_REMINDER;
    booking_info_list[0].content_status=GSA_DVR_CONTENT_STATUS_NO_CONTENT;
    booking_info_list[0].booking_mode=GSA_DVR_BOOKING_MODE_EVENT_BASE;
    booking_info_list[0].booking_source=GSA_DVR_BOOKING_SOURCE_USER;

    booking_info_list[1].booking_type=GSA_DVR_BOOKING_TYPE_RECORDING;
    booking_info_list[1].content_status=GSA_DVR_CONTENT_STATUS_SUSPENDED_CONTENT;
    booking_info_list[1].booking_mode=GSA_DVR_BOOKING_MODE_TIME_BASE;
    booking_info_list[1].booking_source=GSA_DVR_BOOKING_SOURCE_TIME_BASE_SIGNUP;

    booking_info_list[2].booking_type=GSA_DVR_BOOKING_TYPE_SOFTWARE_DOWNLOAD;
    booking_info_list[2].content_status=GSA_DVR_CONTENT_STATUS_ALL_CONTENT;
    booking_info_list[2].booking_mode=GSA_DVR_BOOKING_MODE_CONTENT_DOWNLOAD;
    booking_info_list[2].booking_source=GSA_DVR_BOOKING_SOURCE_DYNAMIC;

    booking_info_list[3].booking_type=GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD;
    booking_info_list[3].content_status=GSA_DVR_CONTENT_STATUS_ALL_CONTENT;
    booking_info_list[3].booking_mode=GSA_DVR_BOOKING_MODE_CONTENT_DOWNLOAD;
    booking_info_list[3].booking_source=GSA_DVR_BOOKING_SOURCE_BOOKABLE_PROMO;

    booking_info_list[4].booking_type=GSA_DVR_BOOKING_TYPE_RECORDING;
    booking_info_list[4].content_status=GSA_DVR_CONTENT_STATUS_CORRUPTED_CONTENT;
    booking_info_list[4].booking_mode=GSA_DVR_BOOKING_MODE_AUTOTUNE;
    booking_info_list[4].booking_source=GSA_DVR_BOOKING_SOURCE_USER;

	f_dvr_booking_info.nb_values = nb_values;
	f_dvr_booking_info.booking_info_list = booking_info_list;

    /*Create the lang handle*/
    sys_status = SYSTEMLANG_MapIso639("eng",&language);
    if(SYSTEMLANG_STATUS_OK != sys_status)
    {
        printf("SYSTEMLANG_MapIso639 failed\n");
    }

    sys_status = SYSTEMSTRING_Create((uint8_t *)provider_logo_url,
                                    strlen(provider_logo_url),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    language,
                                    GSA_TEST_TRUE,
                                    &asset_media_url[0]);
    if(SYSTEMSTRING_STATUS_OK != sys_status)
    {
        printf("SYSTEMSTRING_Create failed\n");
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
    }

    sys_status = SYSTEMSTRING_Create((uint8_t *)provider_logo_url1,
                                    strlen(provider_logo_url1),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    language,
                                    GSA_TEST_TRUE,
                                    &asset_media_url[1]);
    if(SYSTEMSTRING_STATUS_OK != sys_status)
    {
        printf("SYSTEMSTRING_Create failed\n");
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
    }

    asset_media_info[0].url_type = GSA_ASSET_MEDIA_URL_TYPE_PROVIDER_LOGO;
    asset_media_info[0].url.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    asset_media_info[0].url.string.system_string = asset_media_url[0];

    asset_media_info[1].url_type = GSA_ASSET_MEDIA_URL_TYPE_PROVIDER_LOGO;
    asset_media_info[1].url.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    asset_media_info[1].url.string.system_string = asset_media_url[1];

    f_asset_media_url_info.num_urls = 2;
    f_asset_media_url_info.asset_media_info = asset_media_info;

    /*
    for(l_index = 0; l_index < f_dvr_booking_info.nb_values ;	l_index++)
    {
        printf("\nf_dvr_booking_info.booking_info_list[%d].booking_type : %d, f_dvr_booking_info.booking_info_list[%d].content_status : %d",l_index,f_dvr_booking_info.booking_info_list[l_index].booking_type, l_index,f_dvr_booking_info.booking_info_list[l_index].content_status);
    }
    */

    sys_status = GSA_PARAMMGR_API_ParameterBagCreateEx(&handle, GSA_PARAMBAG_TYPE_REQUEST);
	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);


#if 1
   	for(l_index = 0; l_index < nb_values ;	l_index++)
	{
	      /* set creteria into the Data which we will pass to  GSA_PARAMMGR_ParameterBagSetParameter */

        num_of_params = SetValuesFunc( l_data,
                                       GSA_TESTSUITE_MAX_PARAM,
                                       g_test_data_tbl,
                                       sizeof(g_test_data_tbl)/sizeof(TEST_DATA_TBL),
                                       src_mask );



	    sys_status = GSA_PARAMMGR_API_ParameterBagSetParameter( handle, l_data,num_of_params );
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

		if(sys_status != GSA_API_STATUS_OK)
		{
            CU_ASSERT_FATAL(0);
            break;
		}

        for(p_index = 0; p_index < GSA_TESTSUITE_MAX_PARAM ;  p_index++)
        {
          if( (l_data[p_index].type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
            (l_data[p_index].type < GSA_PARAM_TYPE_STRING_INVLAID_HIGH))
            {
                if((l_data[p_index].data.string_data.string.system_string != SYSTEMSTRING_NULL_HANDLE)
                    && (l_data[p_index].data.string_data.string_type == GSA_STRING_TYPE_SYSTEM_STRING))
                    {
                        SYSTEMSTRING_Destroy(l_data[p_index].data.string_data.string.system_string);
                    }

            }
        }

        src_mask = src_mask <<1;

	}



	/*Resetting the Source values*/
    src_mask = 0x01U;


	for(l_index = 0; l_index < nb_values ; l_index++)
	{

    	    /*allocate memory to get data from the bag*/

        num_of_params = InitGetFunc( l_data,
                                     GSA_TESTSUITE_MAX_PARAM,
                                     g_test_data_tbl,
                                     sizeof(g_test_data_tbl)/sizeof(TEST_DATA_TBL),
                                     src_mask );
			/*get data from the bag*/

        sys_status = GSA_PARAMMGR_API_ParameterBagGetParameter( handle,
        												 l_data,
        												 num_of_params );
		CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
		printf("Before Call...to GSA_PARAMMGR_API_GetCriteriaCount \n\n");

		sys_status = GSA_PARAMMGR_API_GetCriteriaCount(handle,src_mask,&num_crit);
		printf("\n\n\n\nNum---------Criteria-------::%d\n\n", num_crit);
		CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    	/* Cross verify if the retrived data is correct*/
		ret_val = GSA_TEST_PARAMMGR_CrossVerify( l_data,
			                                      num_of_params,
			                                      g_test_data_tbl,
			                                      sizeof(g_test_data_tbl)/sizeof(TEST_DATA_TBL),
			                                      src_mask );

        CU_ASSERT_EQUAL(ret_val, GSA_STATUS_OK);


		src_mask = src_mask <<1;
      }
#endif
	/******* Setting the values for aggregated data type - DVR_BOOKING *******/

	a_data.type = GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST;
	a_data.sources = GSA_SEARCH_SOURCE_DLNA;
	a_data.validity = GSA_PARAMETER_VALID;

	printf("\n\n\n->>>> Before\n\n\n");

	a_data.data.aggr_data.pData = &f_dvr_booking_info;
	a_data.data.aggr_data.data_len = sizeof(f_dvr_booking_info);

	printf("\nAddress of f_dvr_booking_info:0x%x\n",f_dvr_booking_info);
	printf("\nValues of a_data.data.aggr_data.pdata: %d\n",a_data.data.aggr_data.pData);

	sys_status = GSA_PARAMMGR_API_ParameterBagSetParameter( handle,
												    &a_data,
												    1 );

    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

	b_data.type = GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST;
	b_data.sources = GSA_SEARCH_SOURCE_DLNA;
	b_data.validity = GSA_PARAMETER_INVALID;

	b_data.data.aggr_data.pData = &l_dvr_booking_info;
	b_data.data.aggr_data.data_len = sizeof(l_dvr_booking_info);

	sys_status = GSA_PARAMMGR_API_ParameterBagGetParameter(handle,
													&b_data,
													1);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

	printf("\n\n----<>b_data.valididty:%d\n\n",b_data.validity);

	printf("\n\nValues of b_data.data.aggr_data.pdata:%d",b_data.data.aggr_data.pData);

	printf("a_data = \n");

	printf("source:%d\n",a_data.sources);
	printf("valididty:%d\n",a_data.validity);
	printf("type:%d\n",a_data.type);

    for(l_index = 0; l_index < f_dvr_booking_info.nb_values ;	l_index++)
    {
        printf("\nf_dvr_booking_info.booking_info_list[%d].booking_type : %d, f_dvr_booking_info.booking_info_list[%d].content_status : %d",l_index,f_dvr_booking_info.booking_info_list[l_index].booking_type, l_index,f_dvr_booking_info.booking_info_list[l_index].content_status);
    }

    printf("Result:\n");
	printf("Source:%d\n",b_data.sources);
	printf("valididty:%d\n",b_data.validity);
	printf("type:%d\n",b_data.type);

    for(l_index = 0; l_index < l_dvr_booking_info.nb_values ;	l_index++)
    {
        printf("\nl_dvr_booking_info.booking_info_list[%d].booking_type : %d, l_dvr_booking_info.booking_info_list[%d].content_status : %d",l_index,l_dvr_booking_info.booking_info_list[l_index].booking_type, l_index,l_dvr_booking_info.booking_info_list[l_index].content_status);
    }
    printf("\n");


    for(l_index = 0; l_index < f_dvr_booking_info.nb_values ;	l_index++)
	{
        if((f_dvr_booking_info.booking_info_list[l_index].booking_type != l_dvr_booking_info.booking_info_list[l_index].booking_type) || \
            (f_dvr_booking_info.booking_info_list[l_index].content_status != l_dvr_booking_info.booking_info_list[l_index].content_status))
	{
		printf("\nData is not equal\n");
		CU_ASSERT(0);
	}
    }

	CU_ASSERT_EQUAL(ret_val, GSA_STATUS_OK);

    /******* Setting the values for aggregated data type - PROVIDER LOGO *******/

    memset(&a_data,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

    a_data.type = GSA_PARAM_TYPE_ASSET_MEDIA_URL_INFO_LIST;
    a_data.sources = GSA_SEARCH_SOURCE_VOD;
    a_data.validity = GSA_PARAMETER_VALID;

    a_data.data.aggr_data.pData = &f_asset_media_url_info;
    a_data.data.aggr_data.data_len = sizeof(f_asset_media_url_info);

    printf("\nAddress of f_dvr_booking_info:0x%x\n",f_dvr_booking_info);
    printf("\nValues of a_data.data.aggr_data.pdata: %d\n",a_data.data.aggr_data.pData);

    sys_status = GSA_PARAMMGR_API_ParameterBagSetParameter( handle,
                                                            &a_data,
                                                            1 );

    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    memset(&b_data,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

    b_data.type = GSA_PARAM_TYPE_ASSET_MEDIA_URL_INFO_LIST;
    b_data.sources = GSA_SEARCH_SOURCE_VOD;
    b_data.validity = GSA_PARAMETER_INVALID;

    b_data.data.aggr_data.pData = &l_asset_media_url_info;
    b_data.data.aggr_data.data_len = sizeof(l_asset_media_url_info);

    sys_status = GSA_PARAMMGR_API_ParameterBagGetParameter(handle,
                                                           &b_data,
                                                           1);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("\n\n----<>b_data.valididty:%d\n\n",b_data.validity);

    printf("\n\nValues of b_data.data.aggr_data.pdata:%d",b_data.data.aggr_data.pData);

    printf("a_data = \n");

    printf("source:%d\n",a_data.sources);
    printf("valididty:%d\n",a_data.validity);
    printf("type:%d\n",a_data.type);

    for(l_index = 0; l_index < f_asset_media_url_info.num_urls; l_index++)
    {
        printf("\n f_asset_media_url_info.asset_media_info->url_type = %d",f_asset_media_url_info.asset_media_info[l_index].url_type);
        printf("\n f_asset_media_url_info.asset_media_info->url.string_type = %d",f_asset_media_url_info.asset_media_info[l_index].url.string_type);
    }

    printf("\n Result:\n");
    printf("Source:%d\n",b_data.sources);
    printf("valididty:%d\n",b_data.validity);
    printf("type:%d\n",b_data.type);

    for(l_index = 0; l_index < l_asset_media_url_info.num_urls; l_index++)
    {
        printf("\n l_asset_media_url_info.asset_media_info->url_type = %d",l_asset_media_url_info.asset_media_info[l_index].url_type);
        printf("\n l_asset_media_url_info.asset_media_info->url.string_type = %d",l_asset_media_url_info.asset_media_info[l_index].url.string_type);
    }
    printf("\n");


    for(l_index = 0; l_index < f_asset_media_url_info.num_urls; l_index++)
    {

        printf("\n Comparing System String handle 1: %x0x \n",asset_media_url[l_index]);
        printf("\n Comparing System String handle 2:%x0x \n",l_asset_media_url_info.asset_media_info[l_index].url.string.system_string);

        sys_status = SYSTEMSTRING_Compare(asset_media_url[l_index],
                                          (SYSTEMSTRING_Handle *)l_asset_media_url_info.asset_media_info[l_index].url.string.system_string,
                                          language,
                                          &result_comp);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Compare failed\n");
        
        }
        if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp )
        {
            printf("Provider logo's are equal\n");
            if((l_asset_media_url_info.asset_media_info[l_index].url.string_type != f_asset_media_url_info.asset_media_info[l_index].url.string_type) ||
                (l_asset_media_url_info.asset_media_info[l_index].url_type != f_asset_media_url_info.asset_media_info[l_index].url_type) ||
                (l_asset_media_url_info.num_urls != f_asset_media_url_info.num_urls))
            {
                printf("Num_urls, string type or url type didn't match\n");
                CU_ASSERT(0);
            }
        }
        else
        {
            printf("Provider logo's are not equal\n");
            CU_ASSERT(0);
        }
        (void)SYSTEMSTRING_Destroy(asset_media_url[l_index]);
    }

    sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);


    ret_api_val = GSA_API_Term();
    CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

    printf("\n*** Inside Test_GSA_PARAMMGR_ParameterBagSetGetParametersEx: Exit\n");

}

/*------------------------------------------------------------------------
 *  TESTCASE: GSA_P011_SetGetSameTypeParams
 *
 *  \Brief --- This test case sets the same type of params multiple times then verifies
 *                  the params by getting params from the bag.
 * -----------------------------------------------------------------------
 */

void Test_GSA_PARAMMGR_ParameterBagSetOverwriteGetParameters()
{

	uint32_t src_mask = 0x01U;
    uint8_t l_index,num_of_params = 0;
	GSA_BASIC_STATUS ret_val;
    GSA_PARAMETER_BAG handle;
    GSA_PARAMETER_BAG_PARAMETER l_data[GSA_TESTSUITE_MAX_PARAM];
	SYSTEM_STATUS sys_status;
	GSA_API_STATUS ret_api_val;

    ret_api_val = GSA_API_Init();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&handle);
	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /* set creteria into the Data which we will pass to  GSA_PARAMMGR_ParameterBagSetParameter */

	num_of_params = SetValuesFunc( l_data,
                                   GSA_TESTSUITE_MAX_PARAM,
                                   g_test_data_tbl,
                                   sizeof(g_test_data_tbl)/sizeof(TEST_DATA_TBL),
                                   src_mask );

     sys_status = GSA_PARAMMGR_API_ParameterBagSetParameter( handle, l_data,num_of_params );
     CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);


	/* Over writing the parameters.*/

    num_of_params = SetValuesFunc( l_data,
                                   GSA_TESTSUITE_MAX_PARAM,
                                   g_test_data_tb2,
                                   sizeof(g_test_data_tb2)/sizeof(TEST_DATA_TBL),
                                   src_mask );

    sys_status = GSA_PARAMMGR_API_ParameterBagSetParameter( handle, l_data,num_of_params );
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

	/*allocate memory to get data from the bag*/

    num_of_params = InitGetFunc( l_data,
                                 GSA_TESTSUITE_MAX_PARAM,
                                 g_test_data_tb2,
                                 sizeof(g_test_data_tb2)/sizeof(TEST_DATA_TBL),
                                 src_mask );


	/*get data from the bag*/

	sys_status = GSA_PARAMMGR_API_ParameterBagGetParameter(handle,&l_data,num_of_params);
	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /* Cross verify if the retrived data is correct*/

    ret_val = GSA_TEST_PARAMMGR_CrossVerify(l_data,
                                   num_of_params,
                                   g_test_data_tb2,
                                   sizeof(g_test_data_tb2)/sizeof(TEST_DATA_TBL),
                                   src_mask);

    CU_ASSERT_EQUAL(ret_val, GSA_STATUS_OK);

	sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle);
	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

     ret_api_val = GSA_API_Term();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);;

}

/*------------------------------------------------------------------------
 *  TESTCASE: GSA_P011_SetGetSameTypeParams
 *
 *  \Brief --- This test case sets the same type of params multiple times then verifies
 *                  the params by getting params from the bag.
 * -----------------------------------------------------------------------
 */

void Test_GSA_PARAMMGR_ParameterBagSetOverwriteGetParametersEx()
{

	uint32_t src_mask = 0x01U;
    uint8_t l_index,num_of_params = 0;
	GSA_BASIC_STATUS ret_val;
    GSA_PARAMETER_BAG handle;
    GSA_PARAMETER_BAG_PARAMETER l_data[GSA_TESTSUITE_MAX_PARAM];
	SYSTEM_STATUS sys_status;
	GSA_API_STATUS ret_api_val;

    printf("\n*** Inside Test_GSA_PARAMMGR_ParameterBagSetOverwriteGetParametersEx: Entry\n");

    ret_api_val = GSA_API_Init();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);

    sys_status = GSA_PARAMMGR_API_ParameterBagCreateEx(&handle,GSA_PARAMBAG_TYPE_REQUEST);
	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /* set creteria into the Data which we will pass to  GSA_PARAMMGR_ParameterBagSetParameter */

	num_of_params = SetValuesFunc( l_data,
                                   GSA_TESTSUITE_MAX_PARAM,
                                   g_test_data_tbl,
                                   sizeof(g_test_data_tbl)/sizeof(TEST_DATA_TBL),
                                   src_mask );

     sys_status = GSA_PARAMMGR_API_ParameterBagSetParameter( handle, l_data,num_of_params );
     CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);


	/* Over writing the parameters.*/

    num_of_params = SetValuesFunc( l_data,
                                   GSA_TESTSUITE_MAX_PARAM,
                                   g_test_data_tb2,
                                   sizeof(g_test_data_tb2)/sizeof(TEST_DATA_TBL),
                                   src_mask );

    sys_status = GSA_PARAMMGR_API_ParameterBagSetParameter( handle, l_data,num_of_params );
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

	/*allocate memory to get data from the bag*/

    num_of_params = InitGetFunc( l_data,
                                 GSA_TESTSUITE_MAX_PARAM,
                                 g_test_data_tb2,
                                 sizeof(g_test_data_tb2)/sizeof(TEST_DATA_TBL),
                                 src_mask );


	/*get data from the bag*/

	sys_status = GSA_PARAMMGR_API_ParameterBagGetParameter(handle,&l_data,num_of_params);
	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /* Cross verify if the retrived data is correct*/

    ret_val = GSA_TEST_PARAMMGR_CrossVerify(l_data,
                                   num_of_params,
                                   g_test_data_tb2,
                                   sizeof(g_test_data_tb2)/sizeof(TEST_DATA_TBL),
                                   src_mask);

    CU_ASSERT_EQUAL(ret_val, GSA_STATUS_OK);

	sys_status = GSA_PARAMMGR_API_ParameterBagDestroy(handle);
	CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

     ret_api_val = GSA_API_Term();
	CU_ASSERT_EQUAL(ret_api_val, GSA_API_STATUS_OK);;

    printf("\n*** Inside Test_GSA_PARAMMGR_ParameterBagSetOverwriteGetParametersEx: Exit\n");

}


/**************************************************************************************/
void Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator()
{
    GSA_API_STATUS              api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG           parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag,
                                param_bag_to_verify ;
    GSA_LOCATOR                 locator = {0,0},
                                locator_to_verify = {0,0};
    GSA_SYSTEM_LOCATOR          system_locator_hdl;
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string[10] = "test";
    bool                        loc_equal = false;

    printf("Inside Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Init();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Init failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
#endif
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Create(
                                            locator_string,
                                            &system_locator_hdl);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Create failed");
            CU_ASSERT(0);
            break;
        }
        printf("system locator handle created.. Handle = 0X%x\n",system_locator_hdl);
#endif
        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl;


        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl ;

        memset(&param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag.type      = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag.sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag.validity  = GSA_PARAMETER_VALID;
        param_bag.data.aggr_data.pData = &locator;
        param_bag.data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                            parambag_handle,
                                                            &param_bag,
                                                            1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag_to_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_ALL;
        param_bag_to_verify.data.aggr_data.pData =  &locator_to_verify;
        param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
         printf("Printing the retreaved locator values\n");
         printf("Parambag type = %d\n",param_bag_to_verify.type);
         printf("Parambag validity = %d\n",param_bag_to_verify.validity);
         printf("Locator type = %d\n",locator_to_verify.type);
         printf("Locator handle = 0X%X\n",locator_to_verify.locator.locator_handle);

        sys_status = SYSTEMLOCATOR_Compare(
                                            locator.locator.locator_handle,
                                    locator_to_verify.locator.locator_handle,
                                                                &loc_equal);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Compare failed\n");
            CU_ASSERT(0);
        }
        CU_ASSERT(loc_equal);
        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        sys_status = SYSTEMLOCATOR_Term();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }

    }while(0);
}

/**************************************************************************************/
void Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocatorEx()
{
    GSA_API_STATUS              api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG           parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag,
                                param_bag_to_verify ;
    GSA_LOCATOR                 locator = {0,0},
                                locator_to_verify = {0,0};
    GSA_SYSTEM_LOCATOR          system_locator_hdl;
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string[10] = "test";
    bool                        loc_equal = false;

    printf("\n*** Inside Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocatorEx: Entry\n");

    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Init();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Init failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
#endif
        api_status = GSA_PARAMMGR_API_ParameterBagCreateEx(&parambag_handle,GSA_PARAMBAG_TYPE_REQUEST);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreateEx failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Create(
                                            locator_string,
                                            &system_locator_hdl);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Create failed");
            CU_ASSERT(0);
            break;
        }
        printf("system locator handle created.. Handle = 0X%x\n",system_locator_hdl);
#endif
        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl;


        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl ;

        memset(&param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag.type      = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag.sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag.validity  = GSA_PARAMETER_VALID;
        param_bag.data.aggr_data.pData = &locator;
        param_bag.data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                            parambag_handle,
                                                            &param_bag,
                                                            1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag_to_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_ALL;
        param_bag_to_verify.data.aggr_data.pData =  &locator_to_verify;
        param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
         printf("Printing the retreaved locator values\n");
         printf("Parambag type = %d\n",param_bag_to_verify.type);
         printf("Parambag validity = %d\n",param_bag_to_verify.validity);
         printf("Locator type = %d\n",locator_to_verify.type);
         printf("Locator handle = 0X%X\n",locator_to_verify.locator.locator_handle);

        sys_status = SYSTEMLOCATOR_Compare(
                                            locator.locator.locator_handle,
                                    locator_to_verify.locator.locator_handle,
                                                                &loc_equal);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Compare failed\n");
            CU_ASSERT(0);
        }
        CU_ASSERT(loc_equal);
        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        sys_status = SYSTEMLOCATOR_Term();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }

    }while(0);

    printf("\n*** Inside Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocatorEx: Exit\n");

}

void Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria()
{
    GSA_API_STATUS              api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG           parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag,
                                param_bag_to_verify ;
    GSA_LOCATOR                 locator = {0,0},
                                locator_to_verify = {0,0};
    GSA_SYSTEM_LOCATOR          system_locator_hdl;
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string[10] = "test";
    uint32_t                    num_criteria;
    bool                        loc_equal = false;

    printf("Inside Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Init();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Init failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
#endif
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Create(
                                            locator_string,
                                            &system_locator_hdl);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Create failed");
            CU_ASSERT(0);
            break;
        }
        printf("system locator handle created.. Handle = 0X%x\n",system_locator_hdl);
#endif
        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl;


        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl ;

        memset(&param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag.type      = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag.sources   = GSA_SEARCH_SOURCE_DVR;
        param_bag.validity  = GSA_PARAMETER_VALID;
        param_bag.data.aggr_data.pData = &locator;
        param_bag.data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                            parambag_handle,
                                                            &param_bag,
                                                            1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        /*Count the number of criteria set for various sources*/
        api_status = GSA_PARAMMGR_API_GetCriteriaCount(parambag_handle,
                                                      GSA_SEARCH_SOURCE_ALL,
                                                      &num_criteria);

        printf("1)Num of criteria count:%d\n",num_criteria);

        if(Num_of_criteria_1 == num_criteria)
        {
            printf("Expected results\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Happy Debugging\n");
            CU_ASSERT(0);
        }

        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag_to_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_DVR;
        param_bag_to_verify.data.aggr_data.pData =  &locator_to_verify;
        param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
         printf("Printing the retreaved locator values\n");
         printf("Parambag type = %d\n",param_bag_to_verify.type);
         printf("Parambag validity = %d\n",param_bag_to_verify.validity);
         printf("Locator type = %d\n",locator_to_verify.type);
         printf("Locator handle = 0X%X\n",locator_to_verify.locator.locator_handle);

        sys_status = SYSTEMLOCATOR_Compare(
                                            locator.locator.locator_handle,
                                    locator_to_verify.locator.locator_handle,
                                                                &loc_equal);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Compare failed");
            CU_ASSERT(0);
        }
        CU_ASSERT(loc_equal);


        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        sys_status = SYSTEMLOCATOR_Term();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }

    }while(0);
}


void Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_multiple_DVR()
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag,
                                    param_bag_to_verify ;
    GSA_LOCATOR                     locator = {0,0},
                                    locator_to_verify = {0,0};
    GSA_SYSTEM_LOCATOR              system_locator_hdl;
    SYSTEM_STATUS                   sys_status;
    uint8_t                         locator_string[10] = "test";
    uint32_t                        num_criteria;
    GSA_PARAMETER_BAG_PARAMETER     arr_of_param_bag[32] = { 0 };
    uint32_t                        l_index;
    bool                            loc_equal = false;

    printf("Inside Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_multiple" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Init();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Init failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
#endif
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Create(
                                            locator_string,
                                            &system_locator_hdl);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Create failed");
            CU_ASSERT(0);
            break;
        }
        printf("system locator handle created.. Handle = 0X%x\n",system_locator_hdl);
#endif
        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl;


        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl ;

        memset(arr_of_param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        /*Initailize the value of l_index*/
        l_index = 0U;
        arr_of_param_bag[l_index].type      = GSA_PARAM_TYPE_SI_SERVICE;
        arr_of_param_bag[l_index].sources   = GSA_SEARCH_SOURCE_DVR;
        arr_of_param_bag[l_index].validity  = GSA_PARAMETER_VALID;
        arr_of_param_bag[l_index].data.aggr_data.pData = &locator;
        arr_of_param_bag[l_index].data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        l_index++;

        arr_of_param_bag[l_index].type      = GSA_PARAM_TYPE_GENRE;
        arr_of_param_bag[l_index].sources   = GSA_SEARCH_SOURCE_DVR;
        arr_of_param_bag[l_index].validity  = GSA_PARAMETER_VALID;
        arr_of_param_bag[l_index].data.int_value = 5U;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                            parambag_handle,
                                                            arr_of_param_bag,
                                                            2 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        /*Count the number of criteria set for various sources*/
        api_status = GSA_PARAMMGR_API_GetCriteriaCount(parambag_handle,
                                                      GSA_SEARCH_SOURCE_DVR,
                                                      &num_criteria);

        printf("1)Num of criteria count:%d\n",num_criteria);

        if(2 == num_criteria)
        {
            printf("Expected results\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Happy Debugging\n");
            CU_ASSERT(0);
        }

        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag_to_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_DVR;
        param_bag_to_verify.data.aggr_data.pData =  &locator_to_verify;
        param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
         printf("Printing the retreaved locator values\n");
         printf("Parambag type = %d\n",param_bag_to_verify.type);
         printf("Parambag validity = %d\n",param_bag_to_verify.validity);
         printf("Locator type = %d\n",locator_to_verify.type);
         printf("Locator handle = 0X%X\n",locator_to_verify.locator.locator_handle);

        sys_status = SYSTEMLOCATOR_Compare(
                                            locator.locator.locator_handle,
                                    locator_to_verify.locator.locator_handle,
                                                                &loc_equal);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Compare failed");
            CU_ASSERT(0);
        }
        CU_ASSERT(loc_equal);


        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }
        sys_status = SYSTEMLOCATOR_Term();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }

    }while(0);
}

void Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_multiple_SI()
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag,
                                    param_bag_to_verify ;
    GSA_LOCATOR                     locator = {0,0},
                                    locator_to_verify = {0,0};
    GSA_SYSTEM_LOCATOR              system_locator_hdl;
    SYSTEM_STATUS                   sys_status;
    uint8_t                         locator_string[10] = "test";
    uint32_t                        num_criteria;
    GSA_PARAMETER_BAG_PARAMETER     arr_of_param_bag[32] = { 0 };
    uint32_t                        l_index;
    bool                            loc_equal = false;
    uint32_t                        req_int_value = 0U;

    printf("Inside Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_multiple_SI" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Init();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Init failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
#endif
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Create(
                                            locator_string,
                                            &system_locator_hdl);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Create failed");
            CU_ASSERT(0);
            break;
        }
        printf("system locator handle created.. Handle = 0X%x\n",system_locator_hdl);
#endif
        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl;


        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl ;

        memset(arr_of_param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        /*Initailize the value of l_index*/
        l_index = 0U;
        arr_of_param_bag[l_index].type      = GSA_PARAM_TYPE_SI_SERVICE;
        arr_of_param_bag[l_index].sources   = GSA_SEARCH_SOURCE_SI;
        arr_of_param_bag[l_index].validity  = GSA_PARAMETER_VALID;
        arr_of_param_bag[l_index].data.aggr_data.pData = &locator;
        arr_of_param_bag[l_index].data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        l_index++;

        arr_of_param_bag[l_index].type      = GSA_PARAM_TYPE_GENRE;
        arr_of_param_bag[l_index].sources   = GSA_SEARCH_SOURCE_SI;
        arr_of_param_bag[l_index].validity  = GSA_PARAMETER_VALID;
        arr_of_param_bag[l_index].data.int_value = 5U;
        req_int_value = arr_of_param_bag[l_index].data.int_value;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                            parambag_handle,
                                                            arr_of_param_bag,
                                                            2 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        /*Count the number of criteria set for various sources*/
        api_status = GSA_PARAMMGR_API_GetCriteriaCount(parambag_handle,
                                                      GSA_SEARCH_SOURCE_SI,
                                                      &num_criteria);

        printf("1)Num of criteria count:%d\n",num_criteria);

        if(2 == num_criteria)
        {
            printf("Expected results\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Happy Debugging\n");
            CU_ASSERT(0);
        }

        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag_to_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_SI;
        param_bag_to_verify.data.aggr_data.pData =  &locator_to_verify;
        param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
         printf("Printing the retreaved locator values\n");
         printf("Parambag type = %d\n",param_bag_to_verify.type);
         printf("Parambag validity = %d\n",param_bag_to_verify.validity);
         printf("Locator type = %d\n",locator_to_verify.type);
         printf("Locator handle = 0X%X\n",locator_to_verify.locator.locator_handle);

        sys_status = SYSTEMLOCATOR_Compare(
                                            locator.locator.locator_handle,
                                    locator_to_verify.locator.locator_handle,
                                                                &loc_equal);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Compare failed");
            CU_ASSERT(0);
        }
        CU_ASSERT(loc_equal);


        param_bag_to_verify.type = GSA_PARAM_TYPE_GENRE;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_SI;
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
         printf("Printing the GSA_PARAM_TYPE_GENRE\n");
         printf("Parambag type = %d\n",param_bag_to_verify.type);
         printf("Parambag validity = %d\n",param_bag_to_verify.validity);

         if(param_bag_to_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("Congrats...\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Error...Please rectify\n");
            CU_ASSERT(0);
        }

        if( req_int_value == param_bag_to_verify.data.int_value)
        {
            printf("Data passed correctly.\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Error...Please rectify\n");
            CU_ASSERT(0);
        }


        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        sys_status = SYSTEMLOCATOR_Term();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }

    }while(0);
}

void Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_wrong_source()
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag,
                                    param_bag_to_verify ;
    GSA_LOCATOR                     locator = {0,0},
                                    locator_to_verify = {0,0};
    GSA_SYSTEM_LOCATOR              system_locator_hdl;
    SYSTEM_STATUS                   sys_status;
    uint8_t                         locator_string[10] = "test";
    uint32_t                        num_criteria;
    GSA_PARAMETER_BAG_PARAMETER     arr_of_param_bag[32] = { 0 };
    uint32_t                        l_index;
    bool                            loc_equal = false;
    printf("Inside Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_wrong_source" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Init();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Init failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
#endif
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Create(
                                            locator_string,
                                            &system_locator_hdl);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Create failed");
            CU_ASSERT(0);
            break;
        }
        printf("system locator handle created.. Handle = 0X%x\n",system_locator_hdl);
#endif
        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl;


        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl ;

        memset(arr_of_param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        /*Initailize the value of l_index*/
        l_index = 0U;
        arr_of_param_bag[l_index].type      = GSA_PARAM_TYPE_SI_SERVICE;
        arr_of_param_bag[l_index].sources   = GSA_SEARCH_SOURCE_SI;
        arr_of_param_bag[l_index].validity  = GSA_PARAMETER_VALID;
        arr_of_param_bag[l_index].data.aggr_data.pData = &locator;
        arr_of_param_bag[l_index].data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        l_index++;

        arr_of_param_bag[l_index].type      = GSA_PARAM_TYPE_GENRE;
        arr_of_param_bag[l_index].sources   = GSA_SEARCH_SOURCE_SI;
        arr_of_param_bag[l_index].validity  = GSA_PARAMETER_VALID;
        arr_of_param_bag[l_index].data.int_value = 5U;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                            parambag_handle,
                                                            arr_of_param_bag,
                                                            2 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        /*Count the number of criteria set for various sources*/
        api_status = GSA_PARAMMGR_API_GetCriteriaCount(parambag_handle,
                                                      GSA_SEARCH_SOURCE_DVR,
                                                      &num_criteria);

        printf("1)Num of criteria count:%d\n",num_criteria);

        if(0 == num_criteria)
        {
            printf("Expected results\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Happy Debugging\n");
            CU_ASSERT(0);
        }

        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag_to_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_DVR;
        param_bag_to_verify.data.aggr_data.pData =  &locator_to_verify;
        param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter Should ve failed\n");
            CU_ASSERT(0);
        }
         printf("Printing the retreaved locator values\n");
         printf("Parambag type = %d\n",param_bag_to_verify.type);
         printf("Parambag validity = %d\n",param_bag_to_verify.validity);
         printf("Locator type = %d\n",locator_to_verify.type);
         printf("Locator handle = 0X%X\n",locator_to_verify.locator.locator_handle);
#if 0
        sys_status = SYSTEMLOCATOR_Compare(
                                            locator.locator.locator_handle,
                                    locator_to_verify.locator.locator_handle,
                                                                &loc_equal);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Compare failed");
            CU_ASSERT(0);
        }
        CU_ASSERT(loc_equal);
#endif

        if(param_bag_to_verify.validity == GSA_PARAMETER_INVALID)
        {
            printf("Congrats...\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Error...Please rectify\n");
            CU_ASSERT(0);
        }

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        sys_status = SYSTEMLOCATOR_Term();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }

    }while(0);
}





void Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_all_sources()
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag,
                                    param_bag_to_verify ;
    GSA_LOCATOR                     locator = {0,0},
                                    locator_to_verify = {0,0};
    GSA_SYSTEM_LOCATOR              system_locator_hdl;
    SYSTEM_STATUS                   sys_status;
    uint8_t                         locator_string[10] = "test";
    uint32_t                        num_criteria;
    GSA_PARAMETER_BAG_PARAMETER     arr_of_param_bag[32] = { 0 };
    uint32_t                        l_index;
    bool                            loc_equal = false;

    printf("Inside Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_all_sources" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Init();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Init failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
#endif
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Create(
                                            locator_string,
                                            &system_locator_hdl);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Create failed");
            CU_ASSERT(0);
            break;
        }
        printf("system locator handle created.. Handle = 0X%x\n",system_locator_hdl);
#endif
        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl;


        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl ;

        memset(arr_of_param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        /*Initailize the value of l_index*/
        l_index = 0U;
        arr_of_param_bag[l_index].type      = GSA_PARAM_TYPE_SI_SERVICE;
        arr_of_param_bag[l_index].sources   = GSA_SEARCH_SOURCE_VOD;
        arr_of_param_bag[l_index].validity  = GSA_PARAMETER_VALID;
        arr_of_param_bag[l_index].data.aggr_data.pData = &locator;
        arr_of_param_bag[l_index].data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        l_index++;

        arr_of_param_bag[l_index].type      = GSA_PARAM_TYPE_GENRE;
        arr_of_param_bag[l_index].sources   = GSA_SEARCH_SOURCE_SI;
        arr_of_param_bag[l_index].validity  = GSA_PARAMETER_VALID;
        arr_of_param_bag[l_index].data.int_value = 5U;

        l_index++;

        arr_of_param_bag[l_index].type      = GSA_PARAM_TYPE_START_TIME;
        arr_of_param_bag[l_index].sources   = GSA_SEARCH_SOURCE_DVR;
        arr_of_param_bag[l_index].validity  = GSA_PARAMETER_VALID;
        arr_of_param_bag[l_index].data.int_value = 5U;


        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                            parambag_handle,
                                                            arr_of_param_bag,
                                                            3 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        /*Count the number of criteria set for various sources*/
        api_status = GSA_PARAMMGR_API_GetCriteriaCount(parambag_handle,
                                                      GSA_SEARCH_SOURCE_ALL,
                                                      &num_criteria);

        printf("1)Num of criteria count:%d\n",num_criteria);

        if(3 == num_criteria)
        {
            printf("Expected results\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Happy Debugging\n");
            CU_ASSERT(0);
        }

        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag_to_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_DVR;
        param_bag_to_verify.data.aggr_data.pData =  &locator_to_verify;
        param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed Correct behaviour\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter should have failed Worng behaviour\n");
            CU_ASSERT(0);
        }
         printf("Printing the retreaved locator values\n");
         printf("Parambag type = %d\n",param_bag_to_verify.type);
         printf("Parambag validity = %d\n",param_bag_to_verify.validity);
         printf("Locator type = %d\n",locator_to_verify.type);
         printf("Locator handle = 0X%X\n",locator_to_verify.locator.locator_handle);
#if 0
        sys_status = SYSTEMLOCATOR_Compare(
                                            locator.locator.locator_handle,
                                    locator_to_verify.locator.locator_handle,
                                                                &loc_equal);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Compare failed");
            CU_ASSERT(0);
        }
        CU_ASSERT(loc_equal);
#endif
        if(param_bag_to_verify.validity == GSA_PARAMETER_INVALID)
        {
            printf("Congrats...\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Error...Please rectify\n");
            CU_ASSERT(0);
        }

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        sys_status = SYSTEMLOCATOR_Term();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }


        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }

    }while(0);
}

/*----------------------------------------------------------------------------------------------*/
/*This test will set one tye in to the param bag and will request for another type..
It has to fail*/
void Test_GSA_PARAMMGR_RequetInvalidParam(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag,param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;

    printf("Test_GSA_PARAMMGR_RequetInvalidParam\n");

    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }

    do
    {
        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag.type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag.sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag.validity = GSA_PARAMETER_VALID;
        param_bag.data.aggr_data.pData = &search_config;
        param_bag.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    &param_bag,
                                                    1 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_SEARCH_CONFIGURATION\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_ALL;
        param_bag_verify.data.aggr_data.pData = &auto_cmp_config;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);


        printf("Param bag being tried to retreave GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(0);
        }

        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}


/*-------------------------------------------------------------------------------*/



void Test_GSA_PARAMMGR_RequetInvalidParam_TYPE(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag,param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;

    printf("Test_GSA_PARAMMGR_RequetInvalidParam_TYPE\n");

    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag.type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag.sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag.validity = GSA_PARAMETER_VALID;
        param_bag.data.int_value = 5;
        param_bag.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    &param_bag,
                                                    1 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_PARENTAL_RATING_MAX;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_ALL;

        //param_bag_verify.data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);


        printf("Param bag being tried to retreave GSA_PARAM_TYPE_PARENTAL_RATING_MAX\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter Passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is not correct\n");
            CU_ASSERT(0);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(1);
        }
    }while(0);

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}


void Test_GSA_PARAMMGR_PARAM_TYPE_ORDER_CHANGE(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    uint32_t                        l_index;


    printf("Test_GSA_PARAMMGR_PARAM_TYPE_ORDER_CHANGE\n");

    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.int_value = 5;

        printf("Value of GSA_PARAM_TYPE_TIME_RANGE_START_TIME: %d\n",param_bag[0].data.int_value);


        param_bag[1].type      = GSA_PARAM_TYPE_SERIES_ID;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag[1].validity = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = 10;

        printf("Value of GSA_PARAM_TYPE_SERIES_ID: %d\n",param_bag[1].data.int_value);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    2 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("First get Param bag set with GSA_PARAM_TYPE_SERIES_ID\n");

        param_bag_verify.type = GSA_PARAM_TYPE_SERIES_ID;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_ALL;
        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        printf("Param bag being tried to retreave GSA_PARAM_TYPE_SERIES_ID\n");
        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("Value of GSA_PARAM_TYPE_SERIES_ID: %d\n",param_bag[1].data.int_value);
        if(param_bag_verify.data.int_value != param_bag[1].data.int_value)
        {
            printf("Incorrect\n");
            CU_ASSERT(0);
        }
        else
        {
            CU_ASSERT(1);
        }

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_ALL;
        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");
        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("Value of GSA_PARAM_TYPE_TIME_RANGE_START_TIME: %d\n",param_bag[0].data.int_value);
        if(param_bag_verify.data.int_value != param_bag[0].data.int_value)
        {
            printf("Incorrect\n");
            CU_ASSERT(0);
        }
        else
        {
            CU_ASSERT(1);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }

    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}


void Test_GSA_PARAMMGR_Request_Ivalid_Source(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag,param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;

    printf("Test_GSA_PARAMMGR_Request_Ivalid_Source\n");

    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {
        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag.type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag.sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag.validity = GSA_PARAMETER_VALID;
        param_bag.data.int_value = 5;
        param_bag.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    &param_bag,
                                                    1 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_INVALID;

        //param_bag_verify.data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);


        printf("Param bag being tried to retreave GSA_PARAM_TYPE_PARENTAL_RATING_MAX\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is not correct\n");
            CU_ASSERT(0);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(1);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}

void Test_GSA_PARAMMGR_Request_Two_Source(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;

    printf("Test_GSA_PARAMMGR_Request_Two_Source\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.int_value = 5;

        param_bag[1].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_DVR;
        param_bag[1].validity = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = 15;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    2 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        //param_bag_verify.data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);


        printf("Param bag being tried to retreave GSA_PARAM_TYPE_PARENTAL_RATING_MAX\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}


/*----------------------------------------------------------------------------------------------*/
/*This test will set one tye in to the param bag and will request for another type..
It has to fail*/
void Test_GSA_PARAMMGR_New_Filter_param(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag,param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    uint32_t                        comp_value;

    printf("Test_GSA_PARAMMGR_New_Filter_param\n");

    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }

    do
    {

        param_bag.type      = GSA_PARAM_TYPE_AUDIO_TYPE;
        param_bag.sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag.validity = GSA_PARAMETER_VALID;
        comp_value               = (GSA_AUDIO_TYPE_FLAG_STEREO | GSA_AUDIO_TYPE_FLAG_DOLBY_DIGITAL);
        param_bag.data.int_value = comp_value;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    &param_bag,
                                                    1 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_SEARCH_CRITERIA_AUDIO_TYPE\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_AUDIO_TYPE;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_ALL;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_SEARCH_CRITERIA_AUDIO_TYPE\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }

        if(comp_value == param_bag.data.int_value )
        {
            printf("Success \n");
        }
        else
        {
            CU_ASSERT(0);
            printf("Values dont match");
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}


/*----------------------------------------------------------------------------------------------*/
/*This test will set adult flag in param type and try getting it back..
It has to pass*/
void Test_GSA_PARAMMGR_New_Filter_param_ADult_Flag(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag,param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;

    printf("Test_GSA_PARAMMGR_New_Filter_param_ADult_Flag\n");

    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }

    do
    {

        param_bag.type      = GSA_PARAM_TYPE_SEARCH_CRITERIA_ADULT;
        param_bag.sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag.validity = GSA_PARAMETER_VALID;
        param_bag.data.int_value = GSA_CRITERIA_ADULT_TYPE_ALL;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    &param_bag,
                                                    1 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_SEARCH_CRITERIA_ADULT\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_SEARCH_CRITERIA_ADULT;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_ALL;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_SEARCH_CRITERIA_ADULT\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }

        if(GSA_CRITERIA_ADULT_TYPE_ALL == param_bag.data.int_value )
        {
            printf("Success \n");
        }
        else
        {
            CU_ASSERT(0);
            printf("Values dont match");
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }
}

void Test_GSA_PARAMMGR_DRM_Search_Criteria_Flag(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag,param_bag_verify;
    GSA_CONTENT_DRM_FLAG drm_flags = GSA_CONTENT_DRM_FLAG_HEP_PURCHASE | GSA_CONTENT_DRM_FLAG_IPPV | GSA_CONTENT_DRM_FLAG_OPPV;

    printf("Test_GSA_PARAMMGR_DRM_Search_Criteria_Flag\n");

    api_status = GSA_API_Init();

    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }

    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);

    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }

    do
    {
        param_bag.type      = GSA_PARAM_TYPE_SEARCH_CRITERIA_CONTENT_DRM;
        param_bag.sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag.validity = GSA_PARAMETER_VALID;
        param_bag.data.int_value = drm_flags;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    &param_bag,
                                                    1 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_SEARCH_CRITERIA_ADULT\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag_verify.type = GSA_PARAM_TYPE_SEARCH_CRITERIA_CONTENT_DRM;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_ALL;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_SEARCH_CRITERIA_ADULT\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }

        if(drm_flags == param_bag.data.int_value )
        {
            printf("Success \n");
        }
        else
        {
            CU_ASSERT(0);
            printf("Values dont match");
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }
}


void Test_GSA_PARAMMGR_ParameterBagSetGetClassifiction_ID()
{
    GSA_API_STATUS              api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG           parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag,
                                param_bag_to_verify ;
    GSA_LOCATOR                 locator = {0,0},
                                locator_to_verify = {0,0};
    GSA_SYSTEM_LOCATOR          system_locator_hdl;
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string[10] = "test";
    bool                        loc_equal = false;

    printf("Inside Test_GSA_PARAMMGR_ParameterBagSetGetClassifiction_ID" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Init();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Init failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
#endif
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Create(
                                            locator_string,
                                            &system_locator_hdl);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Create failed");
            CU_ASSERT(0);
            break;
        }
        printf("system locator handle created.. Handle = 0X%x\n",system_locator_hdl);
#endif
        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl;


        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl ;

        memset(&param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag.type      = GSA_PARAM_TYPE_CLASSIFICATION_ID_LOCATOR;
        param_bag.sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag.validity  = GSA_PARAMETER_VALID;
        param_bag.data.aggr_data.pData = &locator;
        param_bag.data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                            parambag_handle,
                                                            &param_bag,
                                                            1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag_to_verify.type = GSA_PARAM_TYPE_CLASSIFICATION_ID_LOCATOR;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_ALL;
        param_bag_to_verify.data.aggr_data.pData =  &locator_to_verify;
        param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
         printf("Printing the retreaved locator values\n");
         printf("Parambag type = %d\n",param_bag_to_verify.type);
         printf("Parambag validity = %d\n",param_bag_to_verify.validity);
         printf("Locator type = %d\n",locator_to_verify.type);
         printf("Locator handle = 0X%X\n",locator_to_verify.locator.locator_handle);

        sys_status = SYSTEMLOCATOR_Compare(
                                            locator.locator.locator_handle,
                                    locator_to_verify.locator.locator_handle,
                                                                &loc_equal);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Compare failed\n");
            CU_ASSERT(0);
        }
        CU_ASSERT(loc_equal);
        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }
        sys_status = SYSTEMLOCATOR_Term();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }

    }while(0);
}

void Test_GSA_PARAMMGR_ParameterBagSetGetAudioOrSubtitle()
{
    GSA_API_STATUS              api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG           parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag,
                                param_bag_to_verify;
    SYSTEM_STATUS               sys_status;
    SYSTEMLANG_ISO639           language1 = SYSTEMLANG_NONE,
                                language2= SYSTEMLANG_NONE;

    printf("Inside Test_GSA_PARAMMGR_ParameterBagSetGetAudioOrSubtitle" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }

        memset(&param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        language1 = SYSTEMLANG_TO_NUMBER('e','n','g');

        param_bag.type      = GSA_PARAM_TYPE_AUDIO_OR_SUBTITLE_LANG;
        param_bag.sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag.validity  = GSA_PARAMETER_VALID;
        param_bag.data.aggr_data.pData = &language1;
        param_bag.data.aggr_data.data_len = sizeof(language1);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                            parambag_handle,
                                                            &param_bag,
                                                            1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag_to_verify.type = GSA_PARAM_TYPE_AUDIO_OR_SUBTITLE_LANG;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_ALL;
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;
        param_bag_to_verify.data.aggr_data.pData = &language2;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
         printf("Printing the retreaved locator values\n");

         printf("Parambag type = %d\n",param_bag_to_verify.type);
         printf("Parambag validity = %d\n",param_bag_to_verify.validity);

         if(param_bag_to_verify.validity != GSA_PARAMETER_VALID)
         {
             printf("Wrong paran.validity is GSA_PARAMETER_INVALID\n");
             CU_ASSERT(0);
             break;
         }

         printf("parambag aggr len= %d\n",param_bag_to_verify.data.aggr_data.data_len);

         if( (SYSTEMLANG_NONE == language1) ||
             (SYSTEMLANG_NONE == language2) ||
             (language1 != language2))
         {
             printf("Wrong paran.String is not ENG\n");
             CU_ASSERT(0);
             break;
         }

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }
    }while(0);
}



void Test_GSA_PARAMMGR_ParameterBagSetGetContentIdentifier()
{
    GSA_API_STATUS              api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG           parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag,
                                param_bag_to_verify;
    GSA_CONTENT_IDENTIFIER_LIST content_identifier = {0},
                                content_id_to_verify = {0};
    GSA_PLAIN_STRING            *plain_string = NULL;
    SYSTEM_STATUS               sys_status;
    uint8_t                     nb_identifier =5;
    uint8_t                     hdl_index;
    uint8_t                     length = 0U;
    SYSTEMLOCATOR_Handle        *handlePtr;
    uint8_t                     *temp_string;
    uint8_t                     *string_data[5] =   {
                                                        "identifier1",
                                                        "identifier22",
                                                        "identifier333",
                                                        "identifier4444",
                                                        "identifier55555",
                                                    };

    printf("Inside Test_GSA_PARAMMGR_ParameterBagSetGetContentIdentifier" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
        sys_status = SYSTEMLOCATOR_Init();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Init failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }

        if ( (plain_string = malloc(sizeof(GSA_PLAIN_STRING) * nb_identifier)) == NULL )
        {
            printf("malloc failed size:%d\n",sizeof(GSA_PLAIN_STRING) * nb_identifier);
            CU_ASSERT(0);
            break;
        }


        memset(plain_string,0x0U,(sizeof(GSA_PLAIN_STRING)* nb_identifier));

        for(hdl_index = 0U; hdl_index < nb_identifier; ++ hdl_index)
        {
            length = strlen(string_data[hdl_index]) + 1;

            if( NULL == (temp_string = malloc(length)))
            {
                printf("malloc failed size:%d\n",length);
                CU_ASSERT(0);
                break;
            }

            memset(temp_string,0x00,length);
            memcpy(temp_string,string_data[hdl_index],length);

            plain_string[hdl_index].pString = temp_string;
            plain_string[hdl_index].string_len = length - 1;
        }

        memset(&param_bag,0x0U,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        content_identifier.nb_identifiers = nb_identifier;
        content_identifier.content_identifier = plain_string;

        param_bag.type      = GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST;
        param_bag.sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag.validity  = GSA_PARAMETER_VALID;
        param_bag.data.aggr_data.pData = &content_identifier;
        param_bag.data.aggr_data.data_len = sizeof(GSA_CONTENT_IDENTIFIER_LIST);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                            parambag_handle,
                                                            &param_bag,
                                                            1 );

        /* free list of all alocated memory */
        for(hdl_index = 0U; hdl_index < nb_identifier; ++ hdl_index)
        {
            free(plain_string[hdl_index].pString);
            plain_string[hdl_index].pString = NULL;
        }
        free(plain_string);
        plain_string = NULL;

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }

        memset(&param_bag_to_verify,0x0U,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag_to_verify.type = GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_ALL;
        param_bag_to_verify.data.aggr_data.pData =  &content_id_to_verify;
        param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_CONTENT_IDENTIFIER_LIST);
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
         printf("Printing the retreaved locator values\n");

         printf("Parambag type = %d\n",param_bag_to_verify.type);
         printf("Parambag validity = %d\n",param_bag_to_verify.validity);

         if(param_bag_to_verify.validity != GSA_PARAMETER_VALID)
         {
             printf("Wrong paran.validity is GSA_PARAMETER_INVALID\n");
             CU_ASSERT(0);
             break;
         }

         printf("Locator nb_identifiers  = %d\n",content_id_to_verify.nb_identifiers);

        for(hdl_index = 0U; hdl_index < content_id_to_verify.nb_identifiers; ++ hdl_index)
        {
            printf("string = %s\n",content_id_to_verify.content_identifier[hdl_index].pString);
            printf("string length = %d\n\n",content_id_to_verify.content_identifier[hdl_index].string_len);

            if(strcmp(content_id_to_verify.content_identifier[hdl_index].pString,string_data[hdl_index])!= 0U)
            {
                printf("Org string = %s Avail String:%s\n",string_data[hdl_index],
                                                           content_id_to_verify.content_identifier[hdl_index].pString);
                CU_ASSERT(0);
                break;
            }
        }

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("SetGetContentAndInstanceID comparision failed\n");
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        sys_status = SYSTEMLOCATOR_Term();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }
    }while(0U);
}


void Test_GSA_PARAMMGR_ParameterBagSetGetClassifiction_Keys(void)
{
    GSA_API_STATUS              api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG           parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag,
                                param_bag_to_verify ;
    GSA_CLASSIFICATION_KEY_LIST classification_keys ,
                                classification_keys_to_verify ;
    SYSTEM_STATUS               sys_status;
    uint32_t                    l_index = 0U;

    SYSTEMSTRING_CompareResult result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;

    SYSTEMLANG_ISO639           language;
    SYSTEMSTRING_Handle         keys_handle = SYSTEMSTRING_NULL_HANDLE;
    uint8_t                     keys_str[5][20] = {"abcd", "xxxx", "yyyy", "zzzz", "vvvv"};

    printf("Inside Test_GSA_PARAMMGR_ParameterBagSetGetClassifiction_Keys \n" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }

        sys_status = SYSTEMLOCATOR_Init();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Init failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }

        /*Create the systemlang_handle*/
        sys_status = SYSTEMLANG_MapIso639((uint8_t *)"eng", &language);


        classification_keys.num_of_classification_keys = 5;
        classification_keys.classification_key_list = NULL;
        if ( (classification_keys.classification_key_list = malloc(sizeof(GSA_STRING_DATA) * classification_keys.num_of_classification_keys)) == NULL )
        {
            printf("malloc failed size:%d\n", sizeof(GSA_STRING_DATA) * classification_keys.num_of_classification_keys);
            CU_ASSERT(0);
            break;
        }


        memset(classification_keys.classification_key_list,0x0U,(sizeof(GSA_STRING_DATA)* classification_keys.num_of_classification_keys));
        classification_keys.classification_key_list->string_type = GSA_STRING_TYPE_SYSTEM_STRING;


        classification_keys_to_verify.num_of_classification_keys = 5;

        if(GSA_STRING_TYPE_PLAIN_STRING == classification_keys.classification_key_list->string_type)
        {
            printf("gsa_dummy_plugin_6.c Dont use plain string..!!\n");
        }
        else if(GSA_STRING_TYPE_SYSTEM_STRING == classification_keys.classification_key_list->string_type)
        {
            sys_status = SYSTEMSTRING_STATUS_OK;
            for(l_index = 0; l_index < classification_keys.num_of_classification_keys; l_index++)
            {
                classification_keys.classification_key_list[l_index].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                printf("Test_GSA_PARAMMGR_ParameterBagSetGetClassifiction_Keys SYSTEM_STRING loop [%d]  val %d\n",
                                        l_index, classification_keys.classification_key_list[l_index].string_type);
                sys_status = SYSTEMSTRING_Create((uint8_t *)(&keys_str[l_index]),
                                                strlen(keys_str[l_index]),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &keys_handle );

                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    printf("SYSTEMSTRING_Create failed\n");
                    sys_status = SYSTEMSTRING_STATUS_FAILED;
                    break;
                }
                else
                {
                    printf("keys: systemstring handle created... handle = 0x%X\n", keys_handle);
                    classification_keys.classification_key_list[l_index].string.system_string = keys_handle;
                }
            }
        }

        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create of index %d failed \n", l_index);
            CU_ASSERT(0);
            break;
        }

        memset(&param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag.type      = GSA_PARAM_TYPE_CLASSIFICATION_KEY_LIST;
        param_bag.sources   = GSA_SEARCH_SOURCE_VOD;
        param_bag.validity  = GSA_PARAMETER_VALID;
        param_bag.data.aggr_data.pData = (void *)&classification_keys;
        param_bag.data.aggr_data.data_len = sizeof(GSA_CLASSIFICATION_KEY_LIST);

        printf("GSA_PARAMMGR_API_ParameterBagSSSSSSetParameter   data len %d\n",
                            param_bag.data.aggr_data.data_len);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                            parambag_handle,
                                                            &param_bag,
                                                            1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }


        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag_to_verify.type = GSA_PARAM_TYPE_CLASSIFICATION_KEY_LIST;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_VOD;
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;
        param_bag_to_verify.data.aggr_data.pData =  (void *)&classification_keys_to_verify;
        param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_CLASSIFICATION_KEY_LIST);

        printf("GSA_PARAMMGR_API_ParameterBagGGGGGetParameter   data len %d\n",
                            param_bag_to_verify.data.aggr_data.data_len);

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n\n\n");
            CU_ASSERT(0);
            break;
        }
         printf("Printing the retreaved locator values\n");
         printf("VERIFY: Parambag type = %d\n",param_bag_to_verify.type);
         printf("VERIFY: Parambag sources = %d\n",param_bag_to_verify.sources);
         printf("VERIFY: Parambag validity = %d\n",param_bag_to_verify.validity);
         printf("VERIFY: num_of_classification_keys = %d\n",classification_keys_to_verify.num_of_classification_keys);
         printf("PRINTING SYSTEM str vals of the retrieved strings \n");

        for(l_index = 0; l_index < classification_keys_to_verify.num_of_classification_keys; l_index++)
        {
            printf("   l_index  %d  key str = %d  0x%X\n",  l_index,
                classification_keys_to_verify.classification_key_list[l_index].string.system_string,
                classification_keys_to_verify.classification_key_list[l_index].string.system_string);
        }


        for(l_index = 0; l_index < classification_keys.num_of_classification_keys; l_index++)
        {
            sys_status = SYSTEMSTRING_Compare(classification_keys.classification_key_list[l_index].string.system_string,
                                                    classification_keys_to_verify.classification_key_list[l_index].string.system_string,
                                                    language,
                                                    &result_comp);

            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
                break;
            }
            else
            {
                printf("System string Compare successsfull %X\n",sys_status);
            }

            printf(" Value of Result_comp:%d\n\n",result_comp);

            if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp)
            {
                printf(" Success: The sys str handles are same\n");
            }
            else
            {
                printf(" Failure: Both sys str handles are different\n\n");
                CU_ASSERT(0);
            }

            if(param_bag_to_verify.validity == GSA_PARAMETER_VALID)
            {
                printf("This is  correct\n");
                CU_ASSERT(1);
            }
            else
            {
                printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
                CU_ASSERT(0);
            }
        }

        /* Destroying the system strings created earlier. */
        for(l_index = 0; l_index < classification_keys.num_of_classification_keys; l_index++)
        {
            if((classification_keys.classification_key_list[l_index].string.system_string != SYSTEMSTRING_NULL_HANDLE)
                && (classification_keys.classification_key_list[l_index].string_type == GSA_STRING_TYPE_SYSTEM_STRING))
            {
                SYSTEMSTRING_Destroy(classification_keys.classification_key_list[l_index].string.system_string);
            }
        }


        free(classification_keys.classification_key_list);
        classification_keys.classification_key_list = NULL;

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }
        sys_status = SYSTEMLOCATOR_Term();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }
        printf(" GSA_API_Term EXIT \n\n\n");

    }while(0);
}

void Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_int(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;

    printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_int\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.int_value = 5;

        param_bag[1].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[1].validity = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = 5;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    2 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}


void Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_int_req(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;

    printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_int_req\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {
        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.int_value = 5;

        param_bag[1].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[1].validity = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = 15;

        param_bag[2].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[2].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[2].validity = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value = 5;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    3);

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }



        printf("Param bag set with GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }

        CU_ASSERT_EQUAL(param_bag_verify.data.int_value,5);
        CU_ASSERT_EQUAL(param_bag_verify.validity,GSA_PARAMETER_VALID);


        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}

void Test_GSA_PARAMMGR_Request_same_type_same_source_same_value_str(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    SYSTEM_STATUS sys_status;
    uint8_t test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "abcd";
    uint8_t test_system_string_2[GSA_MAX_RESULT_NAME_LENGTH] = "abcd";
    SYSTEMLANG_ISO639  language;
    GSA_SYSTEM_STRING test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    GSA_SYSTEM_STRING test_system_string_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_CompareResult result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;

    printf("Test_GSA_PARAMMGR_Request_same_type_same_source_same_value_str\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {
        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                strlen(test_system_string_1),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_1);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_1 systemstring handle created... handle = 0x%X\n",test_system_string_handle_1);
        }

#if 0
        sys_status = SYSTEMSTRING_Clone()
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Clone failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_1 systemstring handle created... handle = 0x%X\n",test_system_string_handle_1);
        }
#endif
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_2,
                                                strlen(test_system_string_1),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_2);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_2 systemstring handle created... handle = 0x%X\n",test_system_string_handle_2);
        }

        param_bag[0].type      = GSA_PARAM_TYPE_RESULT_NAME;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        param_bag[0].data.string_data.string.system_string = test_system_string_handle_1;

        param_bag[1].type      = GSA_PARAM_TYPE_RESULT_NAME;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[1].validity = GSA_PARAMETER_VALID;
        param_bag[1].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        param_bag[1].data.string_data.string.system_string = test_system_string_handle_2;


        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    2 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_RESULT_NAME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_RESULT_NAME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_RESULT_NAME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");


        sys_status = SYSTEMSTRING_Compare(test_system_string_handle_2,
                                                        (SYSTEMSTRING_Handle *)param_bag_verify.data.string_data.string.system_string,
                                                        language,
                                                        &result_comp);


        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
            break;
        }
        else
        {
            printf("System string Compare successsfull %X\n",sys_status);
        }

        printf("Test_GSA_PARAMMGR_Request_same_type_same_source_same_value_str Value of Result_comp:%d\n\n",result_comp);

        if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp)
        {
            printf("Test_GSA_PARAMMGR_Request_same_type_same_source_same_value_str Success the hanldes are same\n");
        }
        else
        {
            printf("Test_GSA_PARAMMGR_Request_same_type_same_source_same_value_str Failure both are different\n\n");
            CU_ASSERT(0);
        }

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}

void Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str_req(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    SYSTEM_STATUS sys_status;
    uint8_t test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "abcd";
    uint8_t test_system_string_2[GSA_MAX_RESULT_NAME_LENGTH] = "efgh";
    uint8_t test_system_string_3[GSA_MAX_RESULT_NAME_LENGTH] = "abcd";
    SYSTEMLANG_ISO639  language;
    GSA_SYSTEM_STRING test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    GSA_SYSTEM_STRING test_system_string_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    GSA_SYSTEM_STRING test_system_string_handle_3 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_CompareResult result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;

    printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str_req\n");

    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }


    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {
    /*Create first system_string*/
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                strlen(test_system_string_1),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_1);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
        }
        else
        {
            printf("test_system_string_handle_1 systemstring handle created... handle = 0x%X\n",test_system_string_handle_1);
        }

        /*Create 2nd system_string*/
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_2,
                                                strlen(test_system_string_1),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_2);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
        }
        else
        {
            printf("test_system_string_handle_2 systemstring handle created... handle = 0x%X\n",test_system_string_handle_2);
        }

        /*Create 3rd system_string*/
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_3,
                                        strlen(test_system_string_1),
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        language,
                                        GSA_TEST_TRUE,
                                        &test_system_string_handle_3);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
        }
        else
        {
            printf("test_system_string_handle_2 systemstring handle created... handle = 0x%X\n",test_system_string_handle_2);
        }

        param_bag[0].type      = GSA_PARAM_TYPE_RESULT_NAME;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        param_bag[0].data.string_data.string.system_string = test_system_string_handle_1;

        param_bag[1].type      = GSA_PARAM_TYPE_RESULT_NAME;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[1].validity = GSA_PARAMETER_VALID;
        param_bag[1].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        param_bag[1].data.string_data.string.system_string = test_system_string_handle_2;

        param_bag[2].type      = GSA_PARAM_TYPE_RESULT_NAME;
        param_bag[2].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[2].validity = GSA_PARAMETER_VALID;
        param_bag[2].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        param_bag[2].data.string_data.string.system_string = test_system_string_handle_3;


        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    3 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_RESULT_NAME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_RESULT_NAME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_RESULT_NAME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");


        sys_status = SYSTEMSTRING_Compare(test_system_string_handle_3,
                                                        (SYSTEMSTRING_Handle *)param_bag_verify.data.string_data.string.system_string,
                                                        language,
                                                        &result_comp);


        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
            break;
        }
        else
        {
            printf("System string Compare successsfull %X\n",sys_status);
        }

        printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str_req Value of Result_comp:%d\n\n",result_comp);

        if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp)
        {
            printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str_req Success the hanldes are same\n");
        }
        else
        {
            printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str_req Failure both are different\n\n");
            CU_ASSERT(0);
        }

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}


void Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_aggre(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config,search_config_1,search_config_2;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    GSA_LOCATOR                 locator = {0,0},
                                locator_to_verify = {0,0},
                                locator1 = {0,0};
    GSA_SYSTEM_LOCATOR          system_locator_hdl0,system_locator_hdl1;
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string0[10] = "test_0";
    uint8_t                     locator_string1[10] = "test_1";
    bool loc_equal = false;

    printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_aggre\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData = &search_config;
        param_bag[0].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

        sys_status = SYSTEMLOCATOR_Init();

        sys_status = SYSTEMLOCATOR_Create(locator_string0,
                                            &system_locator_hdl0);

        sys_status |= SYSTEMLOCATOR_Create(locator_string1,
                                            &system_locator_hdl1);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Create failed");
            CU_ASSERT(0);
            break;
        }
        printf("system locator handle created.. Handle0= 0X%x,Handle1 = 0X%x\n",system_locator_hdl0,
            system_locator_hdl1);

        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl0;

        param_bag[1].type      = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag[1].validity  = GSA_PARAMETER_VALID;
        param_bag[1].data.aggr_data.pData = &locator;
        param_bag[1].data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        locator1.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator1.locator.locator_handle = system_locator_hdl1;

        param_bag[2].type      = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag[2].sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag[2].validity  = GSA_PARAMETER_VALID;
        param_bag[2].data.aggr_data.pData = &locator1;
        param_bag[2].data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    3 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_ALL;
        param_bag_verify.data.aggr_data.pData = &locator_to_verify;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_verify.validity = GSA_PARAMETER_INVALID;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_SI_SERVICE\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        sys_status = SYSTEMLOCATOR_Compare(
                                            locator1.locator.locator_handle,
                                    locator_to_verify.locator.locator_handle,
                                                                &loc_equal);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Compare failed\n");
            CU_ASSERT(0);
        }
        CU_ASSERT(loc_equal);


        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }

    sys_status = SYSTEMLOCATOR_Term();
    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
    {
        printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
        CU_ASSERT(0);
    }

    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}


void Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_aggre_req(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;

    printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_aggre_req\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.int_value = 5;

        param_bag[1].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[1].validity = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = 15;

        param_bag[2].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[2].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[2].validity = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value = 5;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    3);

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }



        printf("Param bag set with GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}

void Test_GSA_PARAMMGR_Request_same_type_diff_sources_diff_value_str(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    SYSTEM_STATUS sys_status;
    uint8_t test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "abcd";
    uint8_t test_system_string_2[GSA_MAX_RESULT_NAME_LENGTH] = "efgh";
    uint8_t test_system_string_3[GSA_MAX_RESULT_NAME_LENGTH] = "ijkl";
    SYSTEMLANG_ISO639  language;
    GSA_SYSTEM_STRING test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    GSA_SYSTEM_STRING test_system_string_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    GSA_SYSTEM_STRING test_system_string_handle_3 = SYSTEMSTRING_NULL_HANDLE;
    GSA_SYSTEM_STRING test_system_string_handle_4 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_CompareResult result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;

    printf("Test_GSA_PARAMMGR_Request_same_type_diff_sources_diff_value_str\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                strlen(test_system_string_1),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_1);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_1 systemstring handle created... handle = 0x%X\n",test_system_string_handle_1);
        }

        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_2,
                                                strlen(test_system_string_2),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_2);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_2 systemstring handle created... handle = 0x%X\n",test_system_string_handle_2);
        }

        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_3,
                                                strlen(test_system_string_3),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_3);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_3 systemstring handle created... handle = 0x%X\n",test_system_string_handle_1);
        }

        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                strlen(test_system_string_1),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_4);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_4 systemstring handle created... handle = 0x%X\n",test_system_string_handle_1);
        }
        param_bag[0].type      = GSA_PARAM_TYPE_KEYWORD;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        param_bag[0].data.string_data.string.system_string = test_system_string_handle_1;

        param_bag[1].type      = GSA_PARAM_TYPE_KEYWORD;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_PDL;
        param_bag[1].validity = GSA_PARAMETER_VALID;
        param_bag[1].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        param_bag[1].data.string_data.string.system_string = test_system_string_handle_2;

        param_bag[2].type      = GSA_PARAM_TYPE_KEYWORD;
        param_bag[2].sources   = GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_PDL;
        param_bag[2].validity = GSA_PARAMETER_VALID;
        param_bag[2].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        param_bag[2].data.string_data.string.system_string = test_system_string_handle_3;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    3 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_RESULT_NAME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_KEYWORD;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_KEYWORD\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_KEYWORD;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_PDL;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_KEYWORD\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_KEYWORD;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_DVR;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_KEYWORD\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_KEYWORD;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_KEYWORD\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        sys_status = SYSTEMSTRING_Compare(test_system_string_handle_3,
                                                        (SYSTEMSTRING_Handle *)param_bag_verify.data.string_data.string.system_string,
                                                        language,
                                                        &result_comp);


        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
            break;
        }
        else
        {
            printf("System string Compare successsfull %X\n",sys_status);
        }

        printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str Value of Result_comp:%d\n\n",result_comp);

        if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp)
        {
            printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str Success the hanldes are same\n");
        }
        else
        {
            printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str Failure both are different\n\n");
            CU_ASSERT(0);
        }

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}
void Test_GSA_PARAMMGR_Request_same_type_diff_sources_diff_value_int_req(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;

    printf("Test_GSA_PARAMMGR_Request_same_type_diff_sources_diff_value_int_req\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.int_value = 5;

        param_bag[1].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_PDL;
        param_bag[1].validity = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = 15;

        param_bag[2].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[2].sources   = GSA_SEARCH_SOURCE_VOD;
        param_bag[2].validity = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value = 5;

        param_bag[3].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[3].sources   = GSA_SEARCH_SOURCE_DVR;
        param_bag[3].validity = GSA_PARAMETER_VALID;
        param_bag[3].data.int_value = 28;

        param_bag[4].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[4].sources   = (GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_VOD);
        param_bag[4].validity = GSA_PARAMETER_VALID;
        param_bag[4].data.int_value = 18;

        param_bag[5].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[5].sources   = (GSA_SEARCH_SOURCE_PDL|GSA_SEARCH_SOURCE_SI);
        param_bag[5].validity = GSA_PARAMETER_VALID;
        param_bag[5].data.int_value = 5;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    6);

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }



        printf("Param bag set with GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }

        CU_ASSERT_EQUAL(param_bag_verify.data.int_value,5);
        CU_ASSERT_EQUAL(param_bag_verify.validity,GSA_PARAMETER_VALID);


        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_PDL;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_DVR;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_VOD;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}
void Test_GSA_PARAMMGR_Request_same_type_diff_source_diff_value_aggre(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config,search_config_1,search_config_2;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    GSA_LOCATOR                 locator = {0,0},
                                locator_to_verify = {0,0},
                                locator1 = {0,0};
    GSA_SYSTEM_LOCATOR          system_locator_hdl0,system_locator_hdl1;
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string0[10] = "test_0";
    uint8_t                     locator_string1[10] = "test_1";
    bool loc_equal = false;

    printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_aggre\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData = &search_config;
        param_bag[0].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

        sys_status = SYSTEMLOCATOR_Init();

        sys_status = SYSTEMLOCATOR_Create(locator_string0,
                                            &system_locator_hdl0);

        sys_status = SYSTEMLOCATOR_Create(locator_string1,
                                            &system_locator_hdl1);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Create failed");
            CU_ASSERT(0);
            break;
        }
        printf("system locator handle created.. Handle0= 0X%x,Handle1 = 0X%x\n",system_locator_hdl0,
            system_locator_hdl1);

        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl0;

        param_bag[1].type      = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_PDL;
        param_bag[1].validity  = GSA_PARAMETER_VALID;
        param_bag[1].data.aggr_data.pData = &locator;
        param_bag[1].data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        locator1.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator1.locator.locator_handle = system_locator_hdl1;

        param_bag[2].type      = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag[2].sources   = GSA_SEARCH_SOURCE_DVR;
        param_bag[2].validity  = GSA_PARAMETER_VALID;
        param_bag[2].data.aggr_data.pData = &locator1;
        param_bag[2].data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    3 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;
        param_bag_verify.data.aggr_data.pData = &locator_to_verify;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_verify.validity = GSA_PARAMETER_INVALID;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_PDL;
        param_bag_verify.data.aggr_data.pData = &locator_to_verify;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_verify.validity = GSA_PARAMETER_INVALID;
        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_DVR;
        param_bag_verify.data.aggr_data.pData = &locator_to_verify;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_verify.validity = GSA_PARAMETER_INVALID;
        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        sys_status = SYSTEMLOCATOR_Compare(
                                            locator1.locator.locator_handle,
                                    locator_to_verify.locator.locator_handle,
                                                                &loc_equal);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Compare failed\n");
            CU_ASSERT(0);
        }
        CU_ASSERT(loc_equal);


        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }

    sys_status = SYSTEMLOCATOR_Term();
    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
    {
        printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
        CU_ASSERT(0);
    }

    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}
void Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_diff_value_str(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    SYSTEM_STATUS sys_status;
    uint8_t test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "abcd";
    uint8_t test_system_string_2[GSA_MAX_RESULT_NAME_LENGTH] = "efgh";
    uint8_t test_system_string_3[GSA_MAX_RESULT_NAME_LENGTH] = "ijkl";
    SYSTEMLANG_ISO639  language;
    GSA_SYSTEM_STRING test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    GSA_SYSTEM_STRING test_system_string_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    GSA_SYSTEM_STRING test_system_string_handle_3 = SYSTEMSTRING_NULL_HANDLE;
    GSA_SYSTEM_STRING test_system_string_handle_4 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_CompareResult result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;

    printf("Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_diff_value_str\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                strlen(test_system_string_1),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_1);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_1 systemstring handle created... handle = 0x%X\n",test_system_string_handle_1);
        }

        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_2,
                                                strlen(test_system_string_1),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_2);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_2 systemstring handle created... handle = 0x%X\n",test_system_string_handle_2);
        }

        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_3,
                                                strlen(test_system_string_3),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_3);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_3 systemstring handle created... handle = 0x%X\n",test_system_string_handle_1);
        }

        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                strlen(test_system_string_1),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_4);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_4 systemstring handle created... handle = 0x%X\n",test_system_string_handle_1);
        }
        param_bag[0].type      = GSA_PARAM_TYPE_KEYWORD;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_PDL;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        param_bag[0].data.string_data.string.system_string = test_system_string_handle_1;

        param_bag[1].type      = GSA_PARAM_TYPE_KEYWORD;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_PDL|GSA_SEARCH_SOURCE_VOD;
        param_bag[1].validity = GSA_PARAMETER_VALID;
        param_bag[1].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        param_bag[1].data.string_data.string.system_string = test_system_string_handle_2;


        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    2 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_RESULT_NAME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_KEYWORD;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_KEYWORD\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_KEYWORD;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_PDL;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_KEYWORD\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_KEYWORD;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_VOD;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_KEYWORD\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_KEYWORD;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_KEYWORD\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        sys_status = SYSTEMSTRING_Compare(test_system_string_handle_1,
                                                        (SYSTEMSTRING_Handle *)param_bag_verify.data.string_data.string.system_string,
                                                        language,
                                                        &result_comp);


        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
            break;
        }
        else
        {
            printf("System string Compare successsfull %X\n",sys_status);
        }

        printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str Value of Result_comp:%d\n\n",result_comp);

        if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp)
        {
            printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str Success the hanldes are same\n");
        }
        else
        {
            printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str Failure both are different\n\n");
            CU_ASSERT(0);
        }

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}
void Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_diff_value_int_req(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;

    printf("Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_diff_value_int_req\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.int_value = 5;

        param_bag[1].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_PDL|GSA_SEARCH_SOURCE_DVR;
        param_bag[1].validity = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = 15;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    2);

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }



        printf("Param bag set with GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }

        CU_ASSERT_EQUAL(param_bag_verify.data.int_value,5);
        CU_ASSERT_EQUAL(param_bag_verify.validity,GSA_PARAMETER_VALID);


        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_PDL;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_DVR;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }

    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}
void Test_GSA_PARAMMGR_Request_same_type_diff_two_source_diff_value_aggre(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config,search_config_1,search_config_2;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    GSA_LOCATOR                 locator = {0,0},
                                locator_to_verify = {0,0},
                                locator1 = {0,0};
    GSA_SYSTEM_LOCATOR          system_locator_hdl0,system_locator_hdl1;
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string0[10] = "test_0";
    uint8_t                     locator_string1[10] = "test_1";
    bool loc_equal = false;

    printf("Test_GSA_PARAMMGR_Request_same_type_diff_two_source_diff_value_aggre\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {
        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData = &search_config;
        param_bag[0].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

        sys_status = SYSTEMLOCATOR_Init();

        sys_status = SYSTEMLOCATOR_Create(locator_string0,
                                            &system_locator_hdl0);

        sys_status = SYSTEMLOCATOR_Create(locator_string1,
                                            &system_locator_hdl1);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Create failed");
            CU_ASSERT(0);
            break;
        }
        printf("system locator handle created.. Handle0= 0X%x,Handle1 = 0X%x\n",system_locator_hdl0,
            system_locator_hdl1);

        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl0;

        param_bag[1].type      = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag[1].sources   = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR);
        param_bag[1].validity  = GSA_PARAMETER_VALID;
        param_bag[1].data.aggr_data.pData = &locator;
        param_bag[1].data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        locator1.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator1.locator.locator_handle = system_locator_hdl1;

        param_bag[2].type      = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag[2].sources   = (GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_PDL);
        param_bag[2].validity  = GSA_PARAMETER_VALID;
        param_bag[2].data.aggr_data.pData = &locator1;
        param_bag[2].data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    3 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;
        param_bag_verify.data.aggr_data.pData = &locator_to_verify;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_verify.validity = GSA_PARAMETER_INVALID;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_PDL;
        param_bag_verify.data.aggr_data.pData = &locator_to_verify;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_verify.validity = GSA_PARAMETER_INVALID;
        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_DVR;
        param_bag_verify.data.aggr_data.pData = &locator_to_verify;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_verify.validity = GSA_PARAMETER_INVALID;
        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        sys_status = SYSTEMLOCATOR_Compare(
                                            locator1.locator.locator_handle,
                                    locator_to_verify.locator.locator_handle,
                                                                &loc_equal);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Compare failed\n");
            CU_ASSERT(0);
        }
        CU_ASSERT(loc_equal);


        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }

    sys_status = SYSTEMLOCATOR_Term();
    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
    {
        printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
        CU_ASSERT(0);
    }

    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}
void Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_same_value_str(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    SYSTEM_STATUS sys_status;
    uint8_t test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "abcd";
    uint8_t test_system_string_2[GSA_MAX_RESULT_NAME_LENGTH] = "efgh";
    uint8_t test_system_string_3[GSA_MAX_RESULT_NAME_LENGTH] = "ijkl";
    SYSTEMLANG_ISO639  language;
    GSA_SYSTEM_STRING test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    GSA_SYSTEM_STRING test_system_string_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    GSA_SYSTEM_STRING test_system_string_handle_3 = SYSTEMSTRING_NULL_HANDLE;
    GSA_SYSTEM_STRING test_system_string_handle_4 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_CompareResult result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;

    printf("Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_same_value_str\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                strlen(test_system_string_1),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_1);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_1 systemstring handle created... handle = 0x%X\n",test_system_string_handle_1);
        }

        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_2,
                                                strlen(test_system_string_1),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_2);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_2 systemstring handle created... handle = 0x%X\n",test_system_string_handle_2);
        }

        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_3,
                                                strlen(test_system_string_3),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_3);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_3 systemstring handle created... handle = 0x%X\n",test_system_string_handle_1);
        }

        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                strlen(test_system_string_1),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_4);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_4 systemstring handle created... handle = 0x%X\n",test_system_string_handle_1);
        }
        param_bag[0].type      = GSA_PARAM_TYPE_KEYWORD;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_PDL;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        param_bag[0].data.string_data.string.system_string = test_system_string_handle_1;

        param_bag[1].type      = GSA_PARAM_TYPE_KEYWORD;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_DVR;
        param_bag[1].validity = GSA_PARAMETER_VALID;
        param_bag[1].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        param_bag[1].data.string_data.string.system_string = test_system_string_handle_1;


        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    2 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_RESULT_NAME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_KEYWORD;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_KEYWORD\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_KEYWORD;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_PDL;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_KEYWORD\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);

        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_KEYWORD;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_KEYWORD\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        sys_status = SYSTEMSTRING_Compare(test_system_string_handle_1,
                                                        (SYSTEMSTRING_Handle *)param_bag_verify.data.string_data.string.system_string,
                                                        language,
                                                        &result_comp);


        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
            break;
        }
        else
        {
            printf("System string Compare successsfull %X\n",sys_status);
        }

        printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str Value of Result_comp:%d\n\n",result_comp);

        if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp)
        {
            printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str Success the hanldes are same\n");
        }
        else
        {
            printf("Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str Failure both are different\n\n");
            CU_ASSERT(0);
        }

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}
void Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_same_value_int_req(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;

    printf("Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_same_value_int_req\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.int_value = 5;

        param_bag[1].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_PDL;
        param_bag[1].validity = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = 5;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    2);

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }



        printf("Param bag set with GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }

        CU_ASSERT_EQUAL(param_bag_verify.data.int_value,5);
        CU_ASSERT_EQUAL(param_bag_verify.validity,GSA_PARAMETER_VALID);


        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_PDL;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_DVR;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }

    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}
void Test_GSA_PARAMMGR_Request_same_type_diff_two_source_same_value_aggre(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config,search_config_1,search_config_2;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    GSA_LOCATOR                 locator = {0,0},
                                locator_to_verify = {0,0},
                                locator1 = {0,0};
    GSA_SYSTEM_LOCATOR          system_locator_hdl0,system_locator_hdl1;
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string0[10] = "test_0";
    uint8_t                     locator_string1[10] = "test_0";
    bool loc_equal = false;

    printf("Test_GSA_PARAMMGR_Request_same_type_diff_two_source_same_value_aggre\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData = &search_config;
        param_bag[0].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

        sys_status = SYSTEMLOCATOR_Init();

        sys_status = SYSTEMLOCATOR_Create(locator_string0,
                                            &system_locator_hdl0);

        sys_status = SYSTEMLOCATOR_Create(locator_string1,
                                            &system_locator_hdl1);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Create failed");
            CU_ASSERT(0);
            break;
        }
        printf("system locator handle created.. Handle0= 0X%x,Handle1 = 0X%x\n",system_locator_hdl0,
            system_locator_hdl1);

        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl0;

        param_bag[1].type      = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag[1].sources   = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR);
        param_bag[1].validity  = GSA_PARAMETER_VALID;
        param_bag[1].data.aggr_data.pData = &locator;
        param_bag[1].data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        locator1.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator1.locator.locator_handle = system_locator_hdl1;

        param_bag[2].type      = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag[2].sources   = GSA_SEARCH_SOURCE_PDL;
        param_bag[2].validity  = GSA_PARAMETER_VALID;
        param_bag[2].data.aggr_data.pData = &locator1;
        param_bag[2].data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    3 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;
        param_bag_verify.data.aggr_data.pData = &locator_to_verify;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_verify.validity = GSA_PARAMETER_INVALID;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_PDL;
        param_bag_verify.data.aggr_data.pData = &locator_to_verify;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_verify.validity = GSA_PARAMETER_INVALID;
        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_DVR;
        param_bag_verify.data.aggr_data.pData = &locator_to_verify;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_verify.validity = GSA_PARAMETER_INVALID;
        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        sys_status = SYSTEMLOCATOR_Compare(
                                            locator.locator.locator_handle,
                                    locator_to_verify.locator.locator_handle,
                                                                &loc_equal);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Compare failed\n");
            CU_ASSERT(0);
        }
        CU_ASSERT(loc_equal);


        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }
    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }

    sys_status = SYSTEMLOCATOR_Term();
    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
    {
        printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
        CU_ASSERT(0);
    }

    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}
void Test_GSA_PARAMMGR_Request_same_type_diff_2_source_diff_value_aggre(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config,search_config_1,search_config_2;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    GSA_LOCATOR                 locator = {0,0},
                                locator_to_verify = {0,0},
                                locator1 = {0,0};
    GSA_SYSTEM_LOCATOR          system_locator_hdl0,system_locator_hdl1;
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string0[10] = "test_0";
    uint8_t                     locator_string1[10] = "test_1";
    bool loc_equal = false;

    printf("Test_GSA_PARAMMGR_Request_same_type_diff_2_source_diff_value_aggre\n");

    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));
    memset(&search_config_1,0,sizeof(GSA_SEARCH_CONFIGURATIONS));
    memset(&search_config_2,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_PDL;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData = &search_config;
        param_bag[0].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);


        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    1 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        search_config_1.char_encoding             = GSA_ENCODING_UTF8;
        search_config_1.is_collapse_disabled      = false;
        search_config_1.max_results_req           = 60;
        search_config_1.partial_threshold         = 10;
        search_config_1.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config_1.sort_criteria.num_sort_criterion = 1;
        search_config_1.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config_1.source_list.num_sources   = 0;
        search_config_1.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config_1.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_PDL|GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData = &search_config_1;
        param_bag[0].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);


        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    1 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("Param bag set with GSA_PARAM_TYPE_SEARCH_CONFIGURATION\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;
        param_bag_verify.data.aggr_data.pData = &search_config_1;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
        param_bag_verify.validity = GSA_PARAMETER_INVALID;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }

    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}

void Test_GSA_PARAMMGR_ParameterBagSetGetJumpString(void)
{
    GSA_API_STATUS              api_status = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG           parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag[2];
    GSA_PARAMETER_BAG_PARAMETER param_bag_to_verify;
    uint8_t                     temp = 0;
    bool                        error_occured = false;
    SYSTEM_STATUS               sys_status = 0;
    uint8_t test_system_string[2][GSA_MAX_RESULT_NAME_LENGTH] = {"c","sea"};
    GSA_SYSTEM_STRING test_system_string_handle[2] = {SYSTEMSTRING_NULL_HANDLE, SYSTEMSTRING_NULL_HANDLE};
    SYSTEMLANG_ISO639  language;
    SYSTEMSTRING_CompareResult result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;

    printf("Test_GSA_PARAMMGR_ParameterBagSetGetJumpString Enter\n" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }

        memset(&param_bag,0,sizeof(param_bag));

        param_bag[0].type      = GSA_PARAM_TYPE_JUMP_STRING;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag[0].validity  = GSA_PARAMETER_VALID;
        param_bag[0].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

        param_bag[1].type      = GSA_PARAM_TYPE_JUMP_STRING;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag[1].validity  = GSA_PARAMETER_VALID;
        param_bag[1].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

        sys_status = SYSTEMLANG_MapIso639("eng",&language);
        if(SYSTEMLANG_STATUS_OK != sys_status)
        {
            printf("SYSTEMLANG_MapIso639 failed\n");
        }

        for(temp = 0 ; temp < 2 ; temp++)
        {
            /*Create first system_string*/
            sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string[temp],
                                                    strlen(test_system_string[temp]),
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    language,
                                                    GSA_TEST_TRUE,
                                                    &test_system_string_handle[temp]);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                printf("SYSTEMSTRING_Create failed\n");
            }
            else
            {
                printf("test_system_string_handle systemstring handle created... handle = 0x%X\n",
                    test_system_string_handle[temp]);
            }

            param_bag[temp].data.string_data.string.system_string = test_system_string_handle[temp];

            api_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                                parambag_handle,
                                                                &param_bag[temp],
                                                                1 );
            if(GSA_API_STATUS_OK != api_status)
            {
                printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
                CU_ASSERT(0);
                error_occured = true;
                break;
            }

            memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

            param_bag_to_verify.type = param_bag[temp].type;
            param_bag_to_verify.sources = param_bag[temp].sources;
            param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

            api_status =  GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                        parambag_handle,
                                                        &param_bag_to_verify,
                                                        1 );
            if(GSA_API_STATUS_OK != api_status)
            {
                printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
                CU_ASSERT(0);
                error_occured = true;
                break;
            }

            sys_status = SYSTEMSTRING_Compare(
                (SYSTEMSTRING_Handle *)param_bag[temp].data.string_data.string.system_string,
                (SYSTEMSTRING_Handle *)param_bag_to_verify.data.string_data.string.system_string,
                language,
                &result_comp);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
                CU_ASSERT(0);
                break;
            }
            else
            {
                printf("System string Compare successsfull %X\n",sys_status);
                CU_ASSERT(1);
            }

            printf("Test_GSA_PARAMMGR_ParameterBagSetGetJumpString Printing the retreaved carousel mode value index = %d\n",temp);
            printf("Test_GSA_PARAMMGR_ParameterBagSetGetJumpString Parambag type       (exp : act) = (%d : %d)\n",param_bag[temp].type, param_bag_to_verify.type);
            printf("Test_GSA_PARAMMGR_ParameterBagSetGetJumpString Parambag validity   (exp : act) = (%d : %d)\n",param_bag[temp].validity, param_bag_to_verify.validity);

            printf("Test_GSA_PARAMMGR_ParameterBagSetGetJumpString String compared     (exp : act) = (1 : %d)\n",result_comp);

            if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp)
            {
                printf("Test_GSA_PARAMMGR_ParameterBagSetGetJumpString Success the hanldes are same\n");
                CU_ASSERT(1);
            }
            else
            {
                printf("Failure both are different\n\n");
                CU_ASSERT(0);
            }

            if(param_bag_to_verify.validity == GSA_PARAMETER_VALID)
            {
                printf("Test_GSA_PARAMMGR_ParameterBagSetGetJumpString This is  correct\n");
                CU_ASSERT(1);
            }
            else
            {
                printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
                CU_ASSERT(0);
            }
        }

        if(error_occured == true)
        {
            printf("error_occured\n");
            CU_ASSERT(0);
            break;
        }

        if(SYSTEMSTRING_NULL_HANDLE != test_system_string_handle[0])
        {
            api_status = SYSTEMSTRING_Destroy(test_system_string_handle[0]);
            if(SYSTEMSTRING_STATUS_OK != api_status)
            {
                printf("SYSTEMSTRING_Destroyfailed for sorted comapre string\n");
            }
        }

        if(SYSTEMSTRING_NULL_HANDLE != test_system_string_handle[1])
        {
            api_status = SYSTEMSTRING_Destroy(test_system_string_handle[1]);
            if(SYSTEMSTRING_STATUS_OK != api_status)
            {
                printf("SYSTEMSTRING_Destroyfailed for sorted comapre string\n");
            }
        }

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }

    }while(0);

    printf("Test_GSA_PARAMMGR_ParameterBagSetGetJumpString exit\n" );
}

void Test_GSA_PARAMMGR_ParameterBagSetGetCarouselMode(void)
{
    GSA_API_STATUS              api_status = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG           parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag[2];
    GSA_PARAMETER_BAG_PARAMETER param_bag_to_verify;
    uint8_t                     temp = 0;
    bool                        error_occured = false;

    printf("Test_GSA_PARAMMGR_ParameterBagSetGetCarouselMode Enter\n" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }

        memset(&param_bag,0,sizeof(param_bag));

        param_bag[0].type      = GSA_PARAM_TYPE_CAROUSEL_MODE;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag[0].validity  = GSA_PARAMETER_VALID;
        param_bag[0].data.int_value = GSA_CAROUSEL_MODE_ON;

        param_bag[1].type      = GSA_PARAM_TYPE_CAROUSEL_MODE;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag[1].validity  = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = GSA_CAROUSEL_MODE_OFF;

        for(temp = 0 ; temp < 2 ; temp++)
        {
            api_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                                parambag_handle,
                                                                &param_bag[temp],
                                                                1 );
            if(GSA_API_STATUS_OK != api_status)
            {
                printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
                CU_ASSERT(0);
                error_occured = true;
                break;
            }

            memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

            param_bag_to_verify.type = param_bag[temp].type;
            param_bag_to_verify.sources = param_bag[temp].sources;
            param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

            api_status =  GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                        parambag_handle,
                                                        &param_bag_to_verify,
                                                        1 );
            if(GSA_API_STATUS_OK != api_status)
            {
                printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
                CU_ASSERT(0);
                error_occured = true;
                break;
            }

            printf("Test_GSA_PARAMMGR_ParameterBagSetGetCarouselMode Printing the retreaved carousel mode value index = %d\n",temp);
            printf("Test_GSA_PARAMMGR_ParameterBagSetGetCarouselMode Parambag type       (exp : act) = (%d : %d)\n",param_bag[temp].type, param_bag_to_verify.type);
            printf("Test_GSA_PARAMMGR_ParameterBagSetGetCarouselMode Parambag validity   (exp : act) = (%d : %d)\n",param_bag[temp].validity, param_bag_to_verify.validity);
            printf("Test_GSA_PARAMMGR_ParameterBagSetGetCarouselMode Carousel mode value (exp : act) = (%d : %d)\n",param_bag[temp].data.int_value, param_bag_to_verify.data.int_value);

            if(param_bag_to_verify.validity == GSA_PARAMETER_VALID)
            {
                printf("Test_GSA_PARAMMGR_ParameterBagSetGetCarouselMode This is  correct\n");
                CU_ASSERT(1);
            }
            else
            {
                printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
                CU_ASSERT(0);
                break;
            }

            if(param_bag_to_verify.data.int_value == param_bag[temp].data.int_value)
            {
                printf("Test_GSA_PARAMMGR_ParameterBagSetGetCarouselMode Value matches\n");
                CU_ASSERT(1);
            }
            else
            {
                printf("Value does not match\n");
                CU_ASSERT(0);
                break;
            }
        }

        if(error_occured == true)
        {
            printf("error_occured\n");
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }

    }while(0);

    printf("Test_GSA_PARAMMGR_ParameterBagSetGetCarouselMode exit\n" );
}

void Test_GSA_PARAMMGR_ParameterBagSetGetSkipIndex(void)
{
    GSA_API_STATUS              api_status = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG           parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag[2];
    GSA_PARAMETER_BAG_PARAMETER param_bag_to_verify;
    uint8_t                     temp = 0;
    bool                        error_occured = false;
    int32_t                     skip_index_to_verify = 0;

    printf("Test_GSA_PARAMMGR_ParameterBagSetGetSkipIndex Enter\n" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }

        memset(&param_bag,0,sizeof(param_bag));

        param_bag[0].type      = GSA_PARAM_TYPE_SKIP_INDEX;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_DVR;
        param_bag[0].validity  = GSA_PARAMETER_VALID;
        param_bag[0].data.sign_int_value = 12;

        param_bag[1].type      = GSA_PARAM_TYPE_SKIP_INDEX;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_DVR;
        param_bag[1].validity  = GSA_PARAMETER_VALID;
        param_bag[0].data.sign_int_value = -5;

        printf("Test_GSA_PARAMMGR_ParameterBagSetGetSkipIndex param bag type %d, source %d\n",param_bag[0].type,param_bag[0].sources);

        for(temp = 0 ; temp < 2 ; temp++)
        {
            api_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                                parambag_handle,
                                                                &param_bag[temp],
                                                                1 );
            if(GSA_API_STATUS_OK != api_status)
            {
                printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
                CU_ASSERT(0);
                error_occured = true;
                break;
            }

            memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

            param_bag_to_verify.type = param_bag[temp].type;
            param_bag_to_verify.sources = param_bag[temp].sources;
            param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

            api_status =  GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                        parambag_handle,
                                                        &param_bag_to_verify,
                                                        1 );
            if(GSA_API_STATUS_OK != api_status)
            {
                printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
                CU_ASSERT(0);
                error_occured = true;
                break;
            }

            printf("Test_GSA_PARAMMGR_ParameterBagSetGetSkipIndex Printing the retreaved skip index value index = %d\n",temp);
            printf("Test_GSA_PARAMMGR_ParameterBagSetGetSkipIndex Parambag type       (exp : act) = (%d : %d)\n",param_bag[temp].type, param_bag_to_verify.type);
            printf("Test_GSA_PARAMMGR_ParameterBagSetGetSkipIndex Parambag validity   (exp : act) = (%d : %d)\n",param_bag[temp].validity, param_bag_to_verify.validity);
            printf("Test_GSA_PARAMMGR_ParameterBagSetGetSkipIndex skip index          (exp : act) = (%d : %d)\n",
                param_bag[temp].data.sign_int_value,
                param_bag_to_verify.data.sign_int_value);

            if(param_bag_to_verify.validity == GSA_PARAMETER_VALID)
            {
                printf("Test_GSA_PARAMMGR_ParameterBagSetGetSkipIndex This is  correct\n");
                CU_ASSERT(1);
            }
            else
            {
                printf("Wrong param set so validity is GSA_PARAMETER_INVALID\n");
                CU_ASSERT(0);
                break;
            }

            if(param_bag[temp].data.sign_int_value == param_bag_to_verify.data.sign_int_value)
            {
                printf("Test_GSA_PARAMMGR_ParameterBagSetGetSkipIndex Value matches\n");
                CU_ASSERT(1);
            }
            else
            {
                printf("Value does not match\n");
                CU_ASSERT(0);
                break;
            }
        }

        if(error_occured == true)
        {
            printf("error_occured\n");
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }

    }while(0);

    printf("Test_GSA_PARAMMGR_ParameterBagSetGetSkipIndex exit\n" );
}

void Test_GSA_PARAMMGR_ParameterBagSetGetRecommendationType(void)
{
    GSA_API_STATUS              api_status = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG           parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag[2];
    GSA_PARAMETER_BAG_PARAMETER param_bag_to_verify;
    uint8_t                     temp = 0;
    bool                        error_occured = false;
    GSA_SEARCH_CONFIGURATIONS   search_config[2];
    GSA_SEARCH_CONFIGURATIONS   search_config_to_verify;

    printf("Test_GSA_PARAMMGR_ParameterBagSetGetRecommendationType Enter\n" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }

        memset(&param_bag,0,sizeof(param_bag));
        memset(&search_config,0,sizeof(search_config));

        search_config[0].char_encoding             = GSA_ENCODING_UTF8;
        search_config[0].is_collapse_disabled      = false;
        search_config[0].max_results_req           = 50;
        search_config[0].partial_threshold         = 10;
        search_config[0].search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config[0].sort_criteria.num_sort_criterion = 1;
        search_config[0].sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config[0].source_list.num_sources   = 0;
        search_config[0].string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config[0].time_out_limit            = 0;
        search_config[0].search_type               = GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH;

        search_config[1].char_encoding             = GSA_ENCODING_UTF8;
        search_config[1].is_collapse_disabled      = false;
        search_config[1].max_results_req           = 50;
        search_config[1].partial_threshold         = 10;
        search_config[1].search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config[1].sort_criteria.num_sort_criterion = 1;
        search_config[1].sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config[1].source_list.num_sources   = 0;
        search_config[1].string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config[1].time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_VOD;
        param_bag[0].validity  = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData = &search_config[0];
        param_bag[0].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_DVR;
        param_bag[1].validity  = GSA_PARAMETER_VALID;
        param_bag[1].data.aggr_data.pData = &search_config[1];
        param_bag[1].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

        printf("Test_GSA_PARAMMGR_ParameterBagSetGetRecommendationType param bag type %d, source %d\n",param_bag[0].type,param_bag[0].sources);

        for(temp = 0 ; temp < 2 ; temp++)
        {
            api_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                                parambag_handle,
                                                                &param_bag[temp],
                                                                1 );
            if(GSA_API_STATUS_OK != api_status)
            {
                printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
                CU_ASSERT(0);
                error_occured = true;
                break;
            }

            memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
            memset(&search_config_to_verify,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

            param_bag_to_verify.type = param_bag[temp].type;
            param_bag_to_verify.sources = param_bag[temp].sources;
            param_bag_to_verify.validity = GSA_PARAMETER_INVALID;
            param_bag_to_verify.data.aggr_data.pData = &search_config_to_verify;
            param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

            api_status =  GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                        parambag_handle,
                                                        &param_bag_to_verify,
                                                        1 );
            if(GSA_API_STATUS_OK != api_status)
            {
                printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
                CU_ASSERT(0);
                error_occured = true;
                break;
            }

            printf("Test_GSA_PARAMMGR_ParameterBagSetGetRecommendationType Printing the retreaved search config value index = %d\n",temp);
            printf("Test_GSA_PARAMMGR_ParameterBagSetGetRecommendationType Parambag type       (exp : act) = (%d : %d)\n",param_bag[temp].type, param_bag_to_verify.type);
            printf("Test_GSA_PARAMMGR_ParameterBagSetGetRecommendationType Parambag validity   (exp : act) = (%d : %d)\n",param_bag[temp].validity, param_bag_to_verify.validity);
            printf("Test_GSA_PARAMMGR_ParameterBagSetGetRecommendationType search_type         (exp : act) = (%d : %d)\n",
                ((GSA_SEARCH_CONFIGURATIONS *)param_bag[temp].data.aggr_data.pData)->search_type,
                ((GSA_SEARCH_CONFIGURATIONS *)param_bag_to_verify.data.aggr_data.pData)->search_type);

            if(param_bag_to_verify.validity == GSA_PARAMETER_VALID)
            {
                printf("Test_GSA_PARAMMGR_ParameterBagSetGetRecommendationType This is  correct\n");
                CU_ASSERT(1);
            }
            else
            {
                printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
                CU_ASSERT(0);
                break;
            }

            if(((GSA_SEARCH_CONFIGURATIONS *)param_bag[temp].data.aggr_data.pData)->search_type ==
               ((GSA_SEARCH_CONFIGURATIONS *)param_bag_to_verify.data.aggr_data.pData)->search_type)
            {
                printf("Test_GSA_PARAMMGR_ParameterBagSetGetRecommendationType Value matches\n");
                CU_ASSERT(1);
            }
            else
            {
                printf("Value does not match\n");
                CU_ASSERT(0);
                break;
            }
        }

        if(error_occured == true)
        {
            printf("error_occured\n");
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }

    }while(0);

    printf("Test_GSA_PARAMMGR_ParameterBagSetGetRecommendationType exit\n" );
}

void Test_GSA_PARAMMGR_ParameterBagSetGet_WindowSize(void)
{
    GSA_API_STATUS              api_status = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG           parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag[2];
    GSA_PARAMETER_BAG_PARAMETER param_bag_to_verify;
    uint8_t                     temp = 0;
    bool                        error_occured = false;
    GSA_SEARCH_CONFIGURATIONS   search_config;
    GSA_SEARCH_CONFIGURATIONS   search_config_to_verify;

    printf("Test_GSA_PARAMMGR_ParameterBagSetGetWindowSize Enter\n" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }

        memset(&param_bag,0,sizeof(param_bag));
        memset(&search_config,0,sizeof(search_config));

        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;
        search_config.search_type               = GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH;
        search_config.results_window_size               = 10U;/* Newly added param for Wp2178
                                                        to indicate to the plugins an appropriate window size*/

        param_bag[0].type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_VOD;
        param_bag[0].validity  = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData = &search_config;
        param_bag[0].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

        printf("Test_GSA_PARAMMGR_ParameterBagSetGetWindowSize param bag type %d, source %d\n",param_bag[0].type,param_bag[0].sources);

        for(temp = 0 ; temp < 1 ; temp++)
        {
            api_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                                parambag_handle,
                                                                &param_bag[temp],
                                                                1 );
            if(GSA_API_STATUS_OK != api_status)
            {
                printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
                CU_ASSERT(0);
                error_occured = true;
                break;
            }

            memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
            memset(&search_config_to_verify,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

            param_bag_to_verify.type = param_bag[temp].type;
            param_bag_to_verify.sources = param_bag[temp].sources;
            param_bag_to_verify.validity = GSA_PARAMETER_INVALID;
            param_bag_to_verify.data.aggr_data.pData = &search_config_to_verify;
            param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

            api_status =  GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                        parambag_handle,
                                                        &param_bag_to_verify,
                                                        1 );
            if(GSA_API_STATUS_OK != api_status)
            {
                printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
                CU_ASSERT(0);
                error_occured = true;
                break;
            }

            printf("Test_GSA_PARAMMGR_ParameterBagSetGetWindowSize Printing the retreaved search config value index = %d\n",temp);
            printf("Test_GSA_PARAMMGR_ParameterBagSetGetWindowSize Parambag type       (exp : act) = (%d : %d)\n",param_bag[temp].type, param_bag_to_verify.type);
            printf("Test_GSA_PARAMMGR_ParameterBagSetGetWindowSize Parambag validity   (exp : act) = (%d : %d)\n",param_bag[temp].validity, param_bag_to_verify.validity);
            printf("Test_GSA_PARAMMGR_ParameterBagSetGetWindowSize search_type         (exp : act) = (%d : %d)\n",
                ((GSA_SEARCH_CONFIGURATIONS *)param_bag[temp].data.aggr_data.pData)->results_window_size,
                ((GSA_SEARCH_CONFIGURATIONS *)param_bag_to_verify.data.aggr_data.pData)->results_window_size);

            if(param_bag_to_verify.validity == GSA_PARAMETER_VALID)
            {
                printf("Test_GSA_PARAMMGR_ParameterBagSetGetWindowSize This is  correct\n");
                CU_ASSERT(1);
            }
            else
            {
                printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
                CU_ASSERT(0);
                break;
            }

            if(((GSA_SEARCH_CONFIGURATIONS *)param_bag[temp].data.aggr_data.pData)->results_window_size ==
               ((GSA_SEARCH_CONFIGURATIONS *)param_bag_to_verify.data.aggr_data.pData)->results_window_size)
            {
                printf("Test_GSA_PARAMMGR_ParameterBagSetGetRecommendationType Value matches\n");
                CU_ASSERT(1);
            }
            else
            {
                printf("Value does not match\n");
                CU_ASSERT(0);
                break;
            }
        }

        if(error_occured == true)
        {
            printf("error_occured\n");
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }

    }while(0);

    printf("Test_GSA_PARAMMGR_ParameterBagSetGetRecommendationType exit\n" );
}
void Test_GSA_PARAMMGR_Request_same_type_same_sources_diff_value_int_req_with_plain_string(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[11],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;

    printf("Test_GSA_PARAMMGR_Request_same_type_same_sources_diff_value_int_req_with_plain_string\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_PLAIN_STRING;
        search_config.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.int_value = 5;

        param_bag[1].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_PDL;
        param_bag[1].validity = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = 15;

        param_bag[2].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[2].sources   = GSA_SEARCH_SOURCE_VOD;
        param_bag[2].validity = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value = 20;

        param_bag[3].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[3].sources   = GSA_SEARCH_SOURCE_DVR;
        param_bag[3].validity = GSA_PARAMETER_VALID;
        param_bag[3].data.int_value = 25;

        param_bag[4].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[4].sources   = (GSA_SEARCH_SOURCE_DLNA);
        param_bag[4].validity = GSA_PARAMETER_VALID;
        param_bag[4].data.int_value = 28;

        param_bag[5].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[5].sources   = (GSA_SEARCH_SOURCE_RESTART_TV);
        param_bag[5].validity = GSA_PARAMETER_VALID;
        param_bag[5].data.int_value = 30;

        param_bag[6].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[6].sources   = (GSA_SEARCH_SOURCE_CATCHUP_TV);
        param_bag[6].validity = GSA_PARAMETER_VALID;
        param_bag[6].data.int_value = 35;

        param_bag[7].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[7].sources   = (GSA_SEARCH_SOURCE_VOD_LIBRARY);
        param_bag[7].validity = GSA_PARAMETER_VALID;
        param_bag[7].data.int_value = 40;

        param_bag[8].type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag[8].sources   = (GSA_SEARCH_SOURCE_GROUP);
        param_bag[8].validity = GSA_PARAMETER_VALID;
        param_bag[8].data.int_value = 45;

        param_bag[9].type      = GSA_PARAM_TYPE_TIME_RANGE_END_TIME;
        param_bag[9].sources   = (GSA_SEARCH_SOURCE_SI);
        param_bag[9].validity = GSA_PARAMETER_VALID;
        param_bag[9].data.int_value = 50;

        param_bag[10].type      = GSA_PARAM_TYPE_END_TIME;
        param_bag[10].sources   = (GSA_SEARCH_SOURCE_SI);
        param_bag[10].validity = GSA_PARAMETER_VALID;
        param_bag[10].data.int_value = 55;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    11);

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }



        printf("Param bag set with GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }

    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();

    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }
    printf("\n tanvi 4\n");

}

void Test_GSA_PARAMMGR_Request_same_type_diff_2_source_same_value_aggre_with_plain_string(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config,search_config_1,search_config_2;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    GSA_LOCATOR                 locator = {0,0},
                                locator_to_verify = {0,0},
                                locator1 = {0,0};
    GSA_SYSTEM_LOCATOR          system_locator_hdl0,system_locator_hdl1;
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string0[10] = "test_0";
    uint8_t                     locator_string1[10] = "test_1";
    bool loc_equal = false;

    printf("Test_GSA_PARAMMGR_Request_same_type_diff_2_source_same_value_aggre_with_plain_string\n");

    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));
    memset(&search_config_1,0,sizeof(GSA_SEARCH_CONFIGURATIONS));
    memset(&search_config_2,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {
        search_config_1.char_encoding             = GSA_ENCODING_UTF8;
        search_config_1.is_collapse_disabled      = false;
        search_config_1.max_results_req           = 60;
        search_config_1.partial_threshold         = 10;
        search_config_1.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config_1.sort_criteria.num_sort_criterion = 1;
        search_config_1.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config_1.source_list.num_sources   = 0;
        search_config_1.string_type               = GSA_STRING_TYPE_PLAIN_STRING;
        search_config_1.time_out_limit            = 0;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;

        param_bag[0].type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_PDL|GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData = &search_config_1;
        param_bag[0].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);


        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    1 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("Param bag set with GSA_PARAM_TYPE_SEARCH_CONFIGURATION\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        search_config_1.max_results_req           = 50;
        search_config_1.string_type               = GSA_STRING_TYPE_PLAIN_STRING;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    1 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        param_bag_verify.type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;
        param_bag_verify.data.aggr_data.pData = &search_config_1;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
        param_bag_verify.validity = GSA_PARAMETER_INVALID;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }

    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }

    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }


}

void Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_diff_value_str_with_plain_string(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    SYSTEM_STATUS sys_status;
    uint8_t test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "abcd";
    uint8_t test_system_string_2[GSA_MAX_RESULT_NAME_LENGTH] = "efgh";
    uint8_t test_system_string_3[GSA_MAX_RESULT_NAME_LENGTH] = "ijkl";
    SYSTEMLANG_ISO639  language;
    GSA_PLAIN_STRING test_system_string_handle_1 ;
    GSA_PLAIN_STRING test_system_string_handle_2 ;
    int8_t compare_result = -1;

    printf("Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_diff_value_str_with_plain_string\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {



        test_system_string_handle_1.pString = NULL;
        test_system_string_handle_2.pString = (uint8_t *)malloc(sizeof(uint8_t)*strlen(test_system_string_1));
        if(NULL != test_system_string_handle_2.pString)
        {
            sprintf((char *) test_system_string_handle_2.pString,
                       "%s",
                      test_system_string_1);
            printf("\n the string is %s\n",test_system_string_handle_2.pString);
        }
        else
        {
        printf("\n NULL plain string\n");
            break;
        }

        param_bag[0].type      = GSA_PARAM_TYPE_KEYWORD;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.string_data.string_type = GSA_STRING_TYPE_PLAIN_STRING;
        param_bag[0].data.string_data.string.plain_string.pString = NULL;
        param_bag[0].data.string_data.string.plain_string.string_len = 0U;

        param_bag[1].type      = GSA_PARAM_TYPE_KEYWORD;
        param_bag[1].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[1].validity = GSA_PARAMETER_VALID;
        param_bag[1].data.string_data.string_type = GSA_STRING_TYPE_PLAIN_STRING;
        param_bag[1].data.string_data.string.plain_string.pString = NULL;
        param_bag[1].data.string_data.string.plain_string.string_len = 0U;



        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    2 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_RESULT_NAME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_KEYWORD;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;
        param_bag_verify.validity = GSA_PARAMETER_VALID;
        param_bag_verify.data.string_data.string.plain_string.pString = NULL;
        param_bag_verify.data.string_data.string.plain_string.string_len = 0U;
        param_bag_verify.data.string_data.string_type = GSA_STRING_TYPE_PLAIN_STRING;
        if(NULL == param_bag_verify.data.string_data.string.plain_string.pString)
        {
            printf("\n the null string is der\n");
        }
        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");


        printf("Param bag being tried to retreave GSA_PARAM_TYPE_KEYWORD\n");


        param_bag[0].type      = GSA_PARAM_TYPE_KEYWORD;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_PDL;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.string_data.string_type = GSA_STRING_TYPE_PLAIN_STRING;
        param_bag[0].data.string_data.string.plain_string.pString = test_system_string_handle_2.pString;
        printf("\n the string is %s\n",param_bag[0].data.string_data.string.plain_string.pString);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    1 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        param_bag_verify.type = GSA_PARAM_TYPE_KEYWORD;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_PDL;
        param_bag_verify.validity = GSA_PARAMETER_VALID;
        param_bag_verify.data.string_data.string.plain_string.pString = (uint8_t *)malloc(sizeof(uint8_t)*strlen(test_system_string_1));
        param_bag_verify.data.string_data.string_type = GSA_STRING_TYPE_PLAIN_STRING;
        param_bag_verify.data.string_data.string.plain_string.string_len = sizeof(uint8_t)*strlen(test_system_string_1);

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");
        compare_result = strcmp(param_bag_verify.data.string_data.string.plain_string.pString,param_bag[0].data.string_data.string.plain_string.pString);
        if(0 != compare_result)
        {
            CU_ASSERT(0);
        }

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));

        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_PLAIN_STRING;
        search_config.time_out_limit            = 0;
        param_bag[0].type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_PDL|GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData = NULL;
        param_bag[0].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);


        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                     parambag_handle,
                                                     param_bag,
                                                     1 );

         if(GSA_API_STATUS_OK != api_status)
         {
             printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
             CU_ASSERT(1);
             break;
         }
         else
         {
             printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
             CU_ASSERT(0);
         }

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");
        param_bag_verify.type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_PDL;
        param_bag_verify.data.aggr_data.pData = &search_config;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
        param_bag_verify.validity = GSA_PARAMETER_VALID;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

    }while(0);

    if(NULL != test_system_string_handle_2.pString)
    {
        free(test_system_string_handle_2.pString);
    }

        if(NULL != param_bag_verify.data.string_data.string.plain_string.pString)
    {
        free(param_bag_verify.data.string_data.string.plain_string.pString);
    }

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}
void Test_GSA_PARAMMGR_Request_same_type_diff_two_source_same_value_aggre_with_plain_string(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config,search_config_1,search_config_2;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    GSA_LOCATOR                 locator = {0,0},
                                locator_to_verify = {0,0},
                                locator1 = {0,0};
    GSA_SYSTEM_LOCATOR          system_locator_hdl0,system_locator_hdl1;
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string0[10] = "test_0";
    uint8_t                     locator_string1[10] = "test_0";
    bool loc_equal = false;

    printf("Test_GSA_PARAMMGR_Request_same_type_diff_two_source_same_value_aggre_with_plain_string\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }


    do
    {

        memset(&search_config , 0 , sizeof(GSA_SEARCH_CONFIGURATIONS));
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;

        param_bag[0].type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData = &search_config;
        param_bag[0].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

        locator.type = GSA_LOCATOR_TYPE_DVB_REF;
        locator.locator.aggr_id.pData = (uint8_t*)malloc(sizeof(uint8_t)*strlen("abcd"));
        locator.locator.aggr_id.data_len = strlen("abcd");

        param_bag[1].type      = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag[1].sources   = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR);
        param_bag[1].validity  = GSA_PARAMETER_VALID;
        param_bag[1].data.aggr_data.pData = &locator;
        param_bag[1].data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        sprintf((char *) locator.locator.aggr_id.pData,
                               "%s",
                              "abcd");

        locator1.type = GSA_LOCATOR_TYPE_DVB_REF;
        locator1.locator.aggr_id.pData = (uint8_t*)malloc(sizeof(uint8_t)*strlen("efgh"));
        locator1.locator.aggr_id.data_len = strlen("efgh");


        param_bag[2].type      = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag[2].sources   = GSA_SEARCH_SOURCE_PDL;
        param_bag[2].validity  = GSA_PARAMETER_VALID;
        param_bag[2].data.aggr_data.pData = &locator1;
        param_bag[2].data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        sprintf((char *) locator1.locator.aggr_id.pData,
                               "%s",
                              "efgh");

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    3 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;
        param_bag_verify.data.aggr_data.pData = &locator_to_verify;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_verify.validity = GSA_PARAMETER_INVALID;

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_PDL;
        param_bag_verify.data.aggr_data.pData = &locator_to_verify;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_verify.validity = GSA_PARAMETER_INVALID;
        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        param_bag_verify.type = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_DVR;
        param_bag_verify.data.aggr_data.pData = &locator_to_verify;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_verify.validity = GSA_PARAMETER_INVALID;
        printf("Param bag being tried to retreave GSA_PARAM_TYPE_TIME_RANGE_START_TIME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
        }
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }

        if(NULL != locator1.locator.aggr_id.pData)
        {
            free(locator1.locator.aggr_id.pData);
        }

        if(NULL != locator.locator.aggr_id.pData)
        {
            free(locator.locator.aggr_id.pData);
        }

        locator.type = GSA_LOCATOR_TYPE_ASSET_ID;
        locator.locator.int_id = 8U;

        param_bag[1].type      = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag[1].sources   = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR);
        param_bag[1].validity  = GSA_PARAMETER_VALID;
        param_bag[1].data.aggr_data.pData = &locator;
        param_bag[1].data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        locator1.type = GSA_LOCATOR_TYPE_ASSET_ID;
        locator1.locator.int_id = 8U;


        param_bag[2].type      = GSA_PARAM_TYPE_SI_SERVICE;
        param_bag[2].sources   = GSA_SEARCH_SOURCE_PDL;
        param_bag[2].validity  = GSA_PARAMETER_VALID;
        param_bag[2].data.aggr_data.pData = &locator1;
        param_bag[2].data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    3 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

    }while(0);

    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }

    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}

void Test_GSA_PARAMMGR_ParameterBagSet_VOD_Asset_locator()
{
    GSA_API_STATUS              api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG           parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag,
                                param_bag_to_verify ;
    GSA_LOCATOR                 locator = {0,0},
                                locator_to_verify = {0,0};
    GSA_SYSTEM_LOCATOR          system_locator_hdl;
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string[10] = "test";
    bool                        loc_equal = false;

    printf("Inside Test_GSA_PARAMMGR_ParameterBagSet_VOD_Asset_locator" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Init();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Init failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
#endif
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Create(
                                            locator_string,
                                            &system_locator_hdl);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Create failed");
            CU_ASSERT(0);
            break;
        }
        printf("system locator handle created.. Handle = 0X%x\n",system_locator_hdl);
#endif
        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl;


        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl ;

        memset(&param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag.type      = GSA_PARAM_TYPE_VOD_ASSET;
        param_bag.sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag.validity  = GSA_PARAMETER_VALID;
        param_bag.data.aggr_data.pData = &locator;
        param_bag.data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                            parambag_handle,
                                                            &param_bag,
                                                            1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag_to_verify.type = GSA_PARAM_TYPE_VOD_ASSET;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_ALL;
        param_bag_to_verify.data.aggr_data.pData =  &locator_to_verify;
        param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
         printf("Printing the retreaved locator values\n");
         printf("Parambag type = %d\n",param_bag_to_verify.type);
         printf("Parambag validity = %d\n",param_bag_to_verify.validity);
         printf("Locator type = %d\n",locator_to_verify.type);
         printf("Locator handle = 0X%X\n",locator_to_verify.locator.locator_handle);

        sys_status = SYSTEMLOCATOR_Compare(
                                            locator.locator.locator_handle,
                                    locator_to_verify.locator.locator_handle,
                                                                &loc_equal);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Compare failed\n");
            CU_ASSERT(0);
        }
        CU_ASSERT(loc_equal);
        printf("loc_equal = %d\n",loc_equal);
    }while(0);
    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }

    sys_status = SYSTEMLOCATOR_Term();
    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
    {
        printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
        CU_ASSERT(0);
    }

    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}

void Test_GSA_PARAMMGR_Request_SetGetMultipleTimes(void)
{
    GSA_API_STATUS                  api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag[10],param_bag_verify;
    GSA_SEARCH_CONFIGURATIONS       search_config,search_config1,search_config2;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_cmp_config;
    SYSTEM_STATUS sys_status;
    uint8_t test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "abcd";
    uint8_t test_system_string_2[GSA_MAX_RESULT_NAME_LENGTH] = "efgh";
    SYSTEMLANG_ISO639  language;
    GSA_SYSTEM_STRING test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    GSA_SYSTEM_STRING test_system_string_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_CompareResult result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;

    printf("Test_GSA_PARAMMGR_Request_SetGetMultipleTimes\n");
    api_status = GSA_API_Init();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Init failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));
    memset(&search_config1,0,sizeof(GSA_SEARCH_CONFIGURATIONS));
    memset(&search_config2,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    do
    {
        search_config.char_encoding             = GSA_ENCODING_UTF8;
        search_config.is_collapse_disabled      = false;
        search_config.max_results_req           = 50;
        search_config.partial_threshold         = 10;
        search_config.search_lang               = GSA_SEARCH_ISO639_ENGLISH;
        search_config.sort_criteria.num_sort_criterion = 1;
        search_config.sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.source_list.num_sources   = 0;
        search_config.string_type               = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.time_out_limit            = 0;
        search_config.search_string_info.string_fields   = ( GSA_SEARCH_STRING_FIELD_CREDIT |
                                                             GSA_SEARCH_STRING_FIELD_SYNOPSIS |
                                                             GSA_SEARCH_STRING_FIELD_RESULT_NAME );
        search_config.search_string_info.search_string.string.system_string = NULL;

        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                strlen(test_system_string_1),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_1);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_1 systemstring handle created... handle = 0x%X\n",test_system_string_handle_1);
        }
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_2,
                                                strlen(test_system_string_2),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &test_system_string_handle_2);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            break;
        }
        else
        {
            printf("test_system_string_handle_2 systemstring handle created... handle = 0x%X\n",test_system_string_handle_2);
        }

        param_bag[0].type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources   = GSA_SEARCH_SOURCE_SI;
        param_bag[0].validity = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData = &search_config;
        param_bag[0].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);


        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    param_bag,
                                                    1 );

        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        printf("Param bag set with GSA_PARAM_TYPE_RESULT_NAME\n");

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&auto_cmp_config,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;
        param_bag_verify.data.aggr_data.pData = &search_config1;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

        printf("Param bag being tried to retreave GSA_PARAM_TYPE_RESULT_NAME\n");

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        printf("Value of param_bag_verify.data.int_value:%d\n ",param_bag_verify.data.int_value);
        printf("\nValue of param_bag_verify.validity:%d\n",param_bag_verify.validity);
        printf("After GSA_PARAMMGR_API_ParameterBagGetParameter\n");

        search_config.search_string_info.search_string.string.system_string = test_system_string_handle_1;
        search_config.search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

        param_bag_verify.data.aggr_data.pData = &search_config;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&search_config1,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;
        param_bag_verify.data.aggr_data.pData = &search_config1;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        sys_status = SYSTEMSTRING_Compare(test_system_string_handle_1,
                                                        (SYSTEMSTRING_Handle)search_config1.search_string_info.search_string.string.system_string,
                                                        language,
                                                        &result_comp);


        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
            break;
        }
        else
        {
            printf("System string Compare successsfull %X\n",sys_status);
        }

        printf("Test_GSA_PARAMMGR_Request_SetGetMultipleTimes Value of Result_comp:%d\n\n",result_comp);

        if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp)
        {
            printf("Test_GSA_PARAMMGR_Request_SetGetMultipleTimes Success the hanldes are same\n");
        }
        else
        {
            printf("Test_GSA_PARAMMGR_Request_SetGetMultipleTimes Failure both are different\n\n");
            CU_ASSERT(0);
        }

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }

        search_config.sort_criteria.criteria[0].order_type         = GSA_SORT_ORDER_ASCENDING;
        param_bag_verify.data.aggr_data.pData = &search_config;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&search_config1,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;
        param_bag_verify.data.aggr_data.pData = &search_config1;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }
        sys_status = SYSTEMSTRING_Compare(test_system_string_handle_1,
                                                        (SYSTEMSTRING_Handle)search_config1.search_string_info.search_string.string.system_string,
                                                        language,
                                                        &result_comp);


        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
            break;
        }
        else
        {
            printf("System string Compare successsfull %X\n",sys_status);
        }

        printf("Test_GSA_PARAMMGR_Request_SetGetMultipleTimes Value of Result_comp:%d\n\n",result_comp);

        if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp)
        {
            printf("Test_GSA_PARAMMGR_Request_SetGetMultipleTimes Success the hanldes are same\n");
        }
        else
        {
            printf("Test_GSA_PARAMMGR_Request_SetGetMultipleTimes Failure both are different\n\n");
            CU_ASSERT(0);
        }

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }

        search_config.search_string_info.search_string.string.system_string = test_system_string_handle_2;
        search_config.search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

        param_bag_verify.data.aggr_data.pData = &search_config;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed\n");
            CU_ASSERT(1);
        }

        memset(&param_bag_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&search_config1,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

        param_bag_verify.type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag_verify.sources = GSA_SEARCH_SOURCE_SI;
        param_bag_verify.data.aggr_data.pData = &search_config1;
        param_bag_verify.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_verify,
                                                    1 );
        if(GSA_API_STATUS_OK == api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter passed\n");
            CU_ASSERT(1);
            //break;
        }

        sys_status = SYSTEMSTRING_Compare(test_system_string_handle_2,
                                                        (SYSTEMSTRING_Handle)search_config1.search_string_info.search_string.string.system_string,
                                                        language,
                                                        &result_comp);


        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
            break;
        }
        else
        {
            printf("System string Compare successsfull %X\n",sys_status);
        }

        printf("Test_GSA_PARAMMGR_Request_SetGetMultipleTimes Value of Result_comp:%d\n\n",result_comp);

        if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp)
        {
            printf("Test_GSA_PARAMMGR_Request_SetGetMultipleTimes Success the hanldes are same\n");
        }
        else
        {
            printf("Test_GSA_PARAMMGR_Request_SetGetMultipleTimes Failure both are different\n\n");
            CU_ASSERT(0);
        }

        if(param_bag_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }
        sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Destroy failed\n");
        }

        sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_2);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Destroy failed\n");
        }

    }while(0);


    api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
        CU_ASSERT(0);
    }
    api_status = GSA_API_Term();
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_API_Term failed\n");
        CU_ASSERT(0);
    }

}

void Test_GSA_PARAMMGR_ParameterBagSetGetPDL_VOD_ASSET()
{
    GSA_API_STATUS              api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG           parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag,
                                param_bag_to_verify ;
    GSA_LOCATOR                 locator = {0,0},
                                locator_to_verify = {0,0};
    GSA_SYSTEM_LOCATOR          system_locator_hdl;
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string[10] = "test";
    bool                        loc_equal = false;

    printf("Inside Test_GSA_PARAMMGR_ParameterBagSetGetPDL_VOD_ASSET" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Init();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Init failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
#endif
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }
#if 1
        sys_status = SYSTEMLOCATOR_Create(
                                            locator_string,
                                            &system_locator_hdl);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Create failed");
            CU_ASSERT(0);
            break;
        }
        printf("system locator handle created.. Handle = 0X%x\n",system_locator_hdl);
#endif

        locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        locator.locator.locator_handle = system_locator_hdl ;

        memset(&param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag.type      = GSA_PARAM_TYPE_PDL_VOD_ASSET;
        param_bag.sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag.validity  = GSA_PARAMETER_VALID;
        param_bag.data.aggr_data.pData = &locator;
        param_bag.data.aggr_data.data_len = sizeof(GSA_LOCATOR);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                            parambag_handle,
                                                            &param_bag,
                                                            1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag_to_verify.type = GSA_PARAM_TYPE_PDL_VOD_ASSET;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_ALL;
        param_bag_to_verify.data.aggr_data.pData =  &locator_to_verify;
        param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(0);
            break;
        }
         printf("Printing the retreaved locator values\n");
         printf("Parambag type = %d\n",param_bag_to_verify.type);
         printf("Parambag validity = %d\n",param_bag_to_verify.validity);
         printf("Locator type = %d\n",locator_to_verify.type);
         printf("Locator handle = 0X%X\n",locator_to_verify.locator.locator_handle);

        sys_status = SYSTEMLOCATOR_Compare(
                                            locator.locator.locator_handle,
                                    locator_to_verify.locator.locator_handle,
                                                                &loc_equal);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Compare failed\n");
            CU_ASSERT(0);
        }
        CU_ASSERT(loc_equal);

        sys_status = SYSTEMLOCATOR_Delete(system_locator_hdl);
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Delete failed\n");
            CU_ASSERT(0);
        }

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }
        sys_status = SYSTEMLOCATOR_Term();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Term failed status = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }

    }while(0);
}

void Test_GSA_PARAMMGR_ParameterBagSetGetServiceIDList()
{
    GSA_API_STATUS              api_status = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG           parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag,
                                param_bag_to_verify ;
    GSA_LOCATOR                 service_id_list[2] = {0,0};
    GSA_SYSTEM_LOCATOR          system_locator_hdl[2];
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string[2][12] = {{"service_id1"},{"service_id2"}};
    bool                        loc_equal = false;
    GSA_SERVICE_ID_LOCATOR_LIST l_service_id_locator_list;
    GSA_SERVICE_ID_LOCATOR_LIST f_service_id_locator_list;
    uint32_t index = 0U;

    printf("Inside Test_GSA_PARAMMGR_ParameterBagSetGetServiceIDList" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }
        sys_status = SYSTEMLOCATOR_Init();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Init failed statu = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }

        memset(&l_service_id_locator_list,0,sizeof(GSA_SERVICE_ID_LOCATOR_LIST));

        l_service_id_locator_list.num_service_ids = 2;

        for(index = 0U; index < l_service_id_locator_list.num_service_ids; index++)
        {
            sys_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_CMDC,
                                                   SYSTEMLOCATOR_TYPE_SERVICE,
                                                   &system_locator_hdl[index]);
            if(SYSTEMLOCATOR_STATUS_OK != sys_status)
            {
                printf("SYSTEMLOCATOR_CreateEmpty failed for index = %d", index);
                CU_ASSERT(0);
                break;
            }
            else 
            {
                printf("system locator handle created.. Handle = 0X%x\n",system_locator_hdl[index]);
                if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetStringProperty( system_locator_hdl[index],
                                                                                 SYSTEMLOCATOR_PROPID_S_CMDC_SERVICE_ID,
                                                                                 (uint8_t *)locator_string[index]))
                {
                    printf("SYSTEMLOCATOR_SetStringProperty failed for index = %d", index);
                    CU_ASSERT(0);
                    break;
                }
            }
            service_id_list[index].locator.locator_handle = system_locator_hdl[index];
            service_id_list[index].type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        }

        l_service_id_locator_list.service_id_list = &service_id_list;

        memset(&param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag.type      = GSA_PARAM_TYPE_SERVICE_ID_LIST;
        param_bag.sources   = GSA_SEARCH_SOURCE_ALL;
        param_bag.validity  = GSA_PARAMETER_VALID;
        param_bag.data.aggr_data.pData = &l_service_id_locator_list;
        param_bag.data.aggr_data.data_len = sizeof(GSA_SERVICE_ID_LOCATOR_LIST);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(parambag_handle,
                                                                  &param_bag,
                                                                  1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }

        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        memset(&f_service_id_locator_list,0,sizeof(GSA_SERVICE_ID_LOCATOR_LIST));

        param_bag_to_verify.type = GSA_PARAM_TYPE_SERVICE_ID_LIST;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_ALL;
        param_bag_to_verify.data.aggr_data.pData =  &f_service_id_locator_list;
        param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_SERVICE_ID_LOCATOR_LIST);
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(parambag_handle,
                                                        &param_bag_to_verify,
                                                        1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n");
            CU_ASSERT(0);
            break;
        }

         printf("Num of service id = %d\n",f_service_id_locator_list.num_service_ids);

         for(index = 0; index < l_service_id_locator_list.num_service_ids; index++)
         {
             printf("Locator type for src[%d] = %d\n", index, f_service_id_locator_list.service_id_list[index].type);
             printf("Locator type for dest[%d] = %d\n", index, l_service_id_locator_list.service_id_list[index].type);
             printf("Locator handle for src[%d] = 0X%X\n", index, f_service_id_locator_list.service_id_list[index].locator.locator_handle);
             printf("Locator handle for dest[%d] = 0X%X\n", index, l_service_id_locator_list.service_id_list[index].locator.locator_handle);

             sys_status = SYSTEMLOCATOR_Compare(f_service_id_locator_list.service_id_list[index].locator.locator_handle,
                                                l_service_id_locator_list.service_id_list[index].locator.locator_handle,
                                                                    &loc_equal);
             if(SYSTEMLOCATOR_STATUS_OK != sys_status)
             {
                printf("SYSTEMLOCATOR_Compare failed\n");
                CU_ASSERT(0);
             }
             CU_ASSERT(loc_equal);

             if(loc_equal)
             {
                if((f_service_id_locator_list.service_id_list[index].type != l_service_id_locator_list.service_id_list[index].type) ||
                    (f_service_id_locator_list.num_service_ids != l_service_id_locator_list.num_service_ids))
                {
                    printf("\n Locator type or Num service ID's doesn't match\n");
                    CU_ASSERT(0);
                }
             }
             else
             {
                 printf("\n The locators doesn't match \n");
                 CU_ASSERT(0);
             }

             sys_status = SYSTEMLOCATOR_Delete(system_locator_hdl[index]);
             if(SYSTEMLOCATOR_STATUS_OK != sys_status)
             {
                 printf("SYSTEMLOCATOR_Delete failed\n");
                 CU_ASSERT(0);
             }
         }

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }
        sys_status = SYSTEMLOCATOR_Term();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Term failed status = 0X%X\n",sys_status);
            CU_ASSERT(0);
            break;
        }
        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        } 
    }while(0);
}

void Test_GSA_PARAMMGR_ParameterBagSetGetStringList(void)
{
    GSA_API_STATUS api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag,param_bag_to_verify ;
    SYSTEM_STATUS sys_status;
    uint32_t l_index = 0U;
    SYSTEMLANG_ISO639 language;
    GSA_STRING_LIST string_list;
    GSA_STRING_LIST string_list_to_verify;
    char actor_name_1[20] = "Hrithik";
    char actor_name_2[20] = "Priyanka";
    char director_name[20] = "Rakesh";
    SYSTEMSTRING_Handle string_handle[2];
    SYSTEMSTRING_CompareResult result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;

    printf("Inside Test_GSA_PARAMMGR_ParameterBagSetGetStringList \n" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }

        /*Create the systemlang_handle*/
        sys_status = SYSTEMLANG_MapIso639((uint8_t *)"eng", &language);

        /*****************************To set Actor List************************************/

        sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

        string_list.num_string = 2;
        string_list.string = NULL;

        if ( (string_list.string = malloc(sizeof(GSA_STRING_DATA) * string_list.num_string)) == NULL )
        {
            printf("malloc failed size:%d\n", sizeof(GSA_STRING_DATA) * string_list.num_string);
            CU_ASSERT(0);
            break;
        }

        memset(string_list.string,0x0U,(sizeof(GSA_STRING_DATA)* string_list.num_string));
        string_list.string->string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        string_handle[0] = SYSTEMSTRING_NULL_HANDLE;

        sys_status = SYSTEMSTRING_Create((uint8_t *)actor_name_1,
                                        strlen(actor_name_1),
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        language,
                                        GSA_TEST_TRUE,
                                        &string_handle[0]);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
            break;
        }

        string_handle[1] = SYSTEMSTRING_NULL_HANDLE;
        sys_status = SYSTEMSTRING_Create((uint8_t *)actor_name_2,
                                        strlen(actor_name_2),
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        language,
                                        GSA_TEST_TRUE,
                                        &string_handle[1]);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
            break;
        }

        string_list.string[0].string.system_string = string_handle[0];
        string_list.string[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;

        string_list.string[1].string.system_string = string_handle[1];
        string_list.string[1].string_type = GSA_STRING_TYPE_SYSTEM_STRING;

        memset(&param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag.type      = GSA_PARAM_TYPE_ACTOR_LIST;
        param_bag.sources   = GSA_SEARCH_SOURCE_VOD;
        param_bag.validity  = GSA_PARAMETER_VALID;
        param_bag.data.aggr_data.pData = (void *)&string_list;
        param_bag.data.aggr_data.data_len = sizeof(GSA_STRING_LIST);

        printf("GSA_PARAMMGR_API_ParameterBagSSSSSSetParameter   data len %d\n",
                            param_bag.data.aggr_data.data_len);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                            parambag_handle,
                                                            &param_bag,
                                                            1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }


        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        string_list_to_verify.num_string = 2U;

        param_bag_to_verify.type = GSA_PARAM_TYPE_ACTOR_LIST;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_VOD;
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;
        param_bag_to_verify.data.aggr_data.pData =  (void *)&string_list_to_verify;
        param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_STRING_LIST);

        printf("GSA_PARAMMGR_API_ParameterBagGGGGGetParameter   data len %d\n",
                            param_bag_to_verify.data.aggr_data.data_len);

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n\n\n");
            CU_ASSERT(0);
            break;
        }

         printf("Printing the retreaved locator values\n");
         printf("VERIFY: Parambag type = %d\n",param_bag_to_verify.type);
         printf("VERIFY: Parambag sources = %d\n",param_bag_to_verify.sources);
         printf("VERIFY: Parambag validity = %d\n",param_bag_to_verify.validity);
         printf("VERIFY: num_of_strings in list = %d\n",string_list_to_verify.num_string);
         printf("PRINTING SYSTEM str vals of the retrieved strings \n");

        for(l_index = 0; l_index < string_list.num_string; l_index++)
        {
            printf("   l_index  %d  key str = %d  0x%X\n",  l_index,
            string_list_to_verify.string[l_index].string.system_string,
            string_list_to_verify.string[l_index].string.system_string);
        }


        for(l_index = 0; l_index < string_list.num_string; l_index++)
        {
            sys_status = SYSTEMSTRING_Compare(string_list.string[l_index].string.system_string,
                                              string_list_to_verify.string[l_index].string.system_string,
                                              language,
                                              &result_comp);

            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
                break;
            }
            else
            {
                printf("System string Compare successsfull %X\n",sys_status);
            }

            printf(" Value of Result_comp:%d\n\n",result_comp);

            if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp)
            {
                printf(" Success: The sys str handles are same\n");
            }
            else
            {
                printf(" Failure: Both sys str handles are different\n\n");
                CU_ASSERT(0);
            }

            if(param_bag_to_verify.validity == GSA_PARAMETER_VALID)
            {
                printf("This is  correct\n");
                CU_ASSERT(1);
            }
            else
            {
                printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
                CU_ASSERT(0);
            }
        }


        SYSTEMSTRING_Destroy(string_list.string[0].string.system_string);
        SYSTEMSTRING_Destroy(string_list.string[1].string.system_string);

        free(string_list.string);
        string_list.string = NULL;

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        /*****************************To set Director List************************************/
        api_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
            CU_ASSERT(0);
            break;
        }

        sys_status = SYSTEMSTRING_Create((uint8_t *)director_name,
                                         strlen(director_name),
                                         SYSTEMSTRING_ENCODING_UTF8,
                                         language,
                                         GSA_TEST_TRUE,
                                         &string_handle[3]);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
            break;
        }

        string_list.num_string = 1;
        string_list.string = NULL;
        
        if ( (string_list.string = malloc(sizeof(GSA_STRING_DATA) * string_list.num_string)) == NULL )
        {
            printf("malloc failed size:%d\n", sizeof(GSA_STRING_DATA) * string_list.num_string);
            CU_ASSERT(0);
            break;
        }

        memset(string_list.string,0x0U,(sizeof(GSA_STRING_DATA)* string_list.num_string));
        string_list.string->string_type = GSA_STRING_TYPE_SYSTEM_STRING;

        string_list.string[0].string.system_string = string_handle[0];
        string_list.string[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;

        memset(&param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag.type      = GSA_PARAM_TYPE_DIRECTOR_LIST;
        param_bag.sources   = GSA_SEARCH_SOURCE_VOD;
        param_bag.validity  = GSA_PARAMETER_VALID;
        param_bag.data.aggr_data.pData = (void *)&string_list;
        param_bag.data.aggr_data.data_len = sizeof(GSA_STRING_LIST);

        printf("GSA_PARAMMGR_API_ParameterBagSSSSSSetParameter   data len %d\n",
                            param_bag.data.aggr_data.data_len);

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(parambag_handle,
                                                                  &param_bag,
                                                                  1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }


        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        string_list_to_verify.num_string = 1U;

        param_bag_to_verify.type = GSA_PARAM_TYPE_DIRECTOR_LIST;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_VOD;
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;
        param_bag_to_verify.data.aggr_data.pData =  (void *)&string_list_to_verify;
        param_bag_to_verify.data.aggr_data.data_len = sizeof(GSA_STRING_LIST);

        printf("GSA_PARAMMGR_API_ParameterBagGGGGGetParameter   data len %d\n",
                            param_bag_to_verify.data.aggr_data.data_len);

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n\n\n");
            CU_ASSERT(0);
            break;
        }

         printf("Printing the retreaved locator values\n");
         printf("VERIFY: Parambag type = %d\n",param_bag_to_verify.type);
         printf("VERIFY: Parambag sources = %d\n",param_bag_to_verify.sources);
         printf("VERIFY: Parambag validity = %d\n",param_bag_to_verify.validity);
         printf("VERIFY: num_of_strings in list = %d\n",string_list_to_verify.num_string);
         printf("PRINTING SYSTEM str vals of the retrieved strings \n");

        for(l_index = 0; l_index < string_list.num_string; l_index++)
        {
            printf("   l_index  %d  key str = %d  0x%X\n",  l_index,
            string_list_to_verify.string[l_index].string.system_string,
            string_list_to_verify.string[l_index].string.system_string);
        }


        for(l_index = 0; l_index < string_list.num_string; l_index++)
        {
            sys_status = SYSTEMSTRING_Compare(string_list.string[l_index].string.system_string,
                                              string_list_to_verify.string[l_index].string.system_string,
                                              language,
                                              &result_comp);

            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
                break;
            }
            else
            {
                printf("System string Compare successsfull %X\n",sys_status);
            }

            printf(" Value of Result_comp:%d\n\n",result_comp);

            if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp)
            {
                printf(" Success: The sys str handles are same\n");
            }
            else
            {
                printf(" Failure: Both sys str handles are different\n\n");
                CU_ASSERT(0);
            }

            if(param_bag_to_verify.validity == GSA_PARAMETER_VALID)
            {
                printf("This is  correct\n");
                CU_ASSERT(1);
            }
            else
            {
                printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
                CU_ASSERT(0);
            }
        }


        SYSTEMSTRING_Destroy(string_handle[0]);

        free(string_list.string);
        string_list.string = NULL;

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }
        printf(" GSA_API_Term EXIT \n\n\n");

    }while(0);
}
void Test_GSA_PARAMMGR_ParameterBagSetGetUserWishlist(void)
{
    GSA_API_STATUS api_status      = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag,param_bag_to_verify ;
    SYSTEM_STATUS sys_status;
    uint32_t l_index = 0U;
    SYSTEMLANG_ISO639 language;
    GSA_SYSTEM_STRING test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    GSA_SYSTEM_STRING verify_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_STRING_LIST string_list_to_verify;
    char user_wishlist_id[20] = "TANVI123";
    SYSTEMSTRING_CompareResult result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;

    printf("Inside Test_GSA_PARAMMGR_ParameterBagSetGetUserWishlist \n" );
    do
    {
        api_status = GSA_API_Init();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Init failed\n");
            CU_ASSERT(0);
            break;
        }

        /*Create the systemlang_handle*/
        sys_status = SYSTEMLANG_MapIso639((uint8_t *)"eng", &language);

        /*****************************To set User Wishlist ID************************************/

        sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&parambag_handle);
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

        sys_status = SYSTEMSTRING_Create((uint8_t *)user_wishlist_id,
                                        strlen(user_wishlist_id),
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        language,
                                        GSA_TEST_TRUE,
                                        &test_system_string_handle_1);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING_Create failed\n");
            CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
            break;
        }

        memset(&param_bag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag.type      = GSA_PARAM_TYPE_USER_WISHLIST_ID;
        param_bag.sources   = GSA_SEARCH_SOURCE_VOD;
        param_bag.validity  = GSA_PARAMETER_VALID;
        param_bag.data.string_data.string.system_string = test_system_string_handle_1;
        param_bag.data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

        api_status =    GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                            parambag_handle,
                                                            &param_bag,
                                                            1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
            CU_ASSERT(0);
            break;
        }

        memset(&param_bag_to_verify,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));

        param_bag_to_verify.type = GSA_PARAM_TYPE_USER_WISHLIST_ID;
        param_bag_to_verify.sources = GSA_SEARCH_SOURCE_VOD;
        param_bag_to_verify.validity = GSA_PARAMETER_INVALID;

        api_status =    GSA_PARAMMGR_API_ParameterBagGetParameter(
                                                    parambag_handle,
                                                    &param_bag_to_verify,
                                                    1 );
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed\n\n\n");
            CU_ASSERT(0);
            break;
        }

         printf("PRINTING SYSTEM str val of the retrieved string \n");
         printf("VERIFY: Parambag type = %d\n",param_bag_to_verify.type);
         printf("VERIFY: Parambag sources = %d\n",param_bag_to_verify.sources);
         printf("VERIFY: Parambag validity = %d\n",param_bag_to_verify.validity);


        sys_status = SYSTEMSTRING_Compare(test_system_string_handle_1,
                                          param_bag_to_verify.data.string_data.string.system_string,
                                          language,
                                          &result_comp);

        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
            CU_ASSERT(0);
            break;
        }
        else
        {
            printf("System string Compare successsfull %X\n",sys_status);
        }

        printf(" Value of Result_comp:%d\n\n",result_comp);

        if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp)
        {
            printf(" Success: The sys str handles are same\n");
        }
        else
        {
            printf(" Failure: Both sys str handles are different\n\n");
            CU_ASSERT(0);
        }

        if(param_bag_to_verify.validity == GSA_PARAMETER_VALID)
        {
            printf("This is  correct\n");
            CU_ASSERT(1);
        }
        else
        {
            printf("Wrong paran set so validity is GSA_PARAMETER_INVALID\n");
            CU_ASSERT(0);
        }


        SYSTEMSTRING_Destroy(test_system_string_handle_1);

        api_status = GSA_PARAMMGR_API_ParameterBagDestroy(parambag_handle);
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed\n");
            CU_ASSERT(0);
            break;
        }

        api_status = GSA_API_Term();
        if(GSA_API_STATUS_OK != api_status)
        {
            printf("GSA_API_Term failed\n");
            CU_ASSERT(0);
            break;
        }
        printf(" GSA_API_Term EXIT \n\n\n");

    }while(0);
}


