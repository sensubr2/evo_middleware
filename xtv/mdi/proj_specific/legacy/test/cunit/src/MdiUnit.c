/*===========================================================================*/
/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/*===========================================================================*/

#include <fcntl.h>
#include <time.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


#define MDI_UNIT_XERR_GO(exp) if (!(exp)) { printf("failed in file: %s, in line:%d ",__FILE__,__LINE__);goto MDI_UNIT_EXIT_POINT ; }
#define CALLER(a) a##Caller

/* declare tests */
#define DECLARE_TEST(a) int a(void);
#include "mdi_tests_all.h"	
int printf(const char *format, ...);

/* define test callers */
#undef DECLARE_TEST
#define DECLARE_TEST(a) void CALLER(a)(void){	\
	int res, dt; time_t t, t1; char buf[16];		\
	printf("\n <start test %s\n", #a);	\
	time(&t);					\
	res = a(); CU_ASSERT(res);	\
	time(&t1);					\
	printf("\n >end test %s", #a);	\
	dt = t1 - t;				\
	sprintf(buf, "-%d\n", dt);	\
}
#include "mdi_tests_all.h"

#undef DECLARE_TEST
#define DECLARE_TEST(a) { #a, CALLER(a) },

#define NUM_OF_REQUIRED_ARGUMENTS 2 
#define ARG_FUNCTION_NAME 0
#define ARG_REQUESTED_SUITE 1 

#define PARAMETER_DELIMETER "="
#define PARAMETER_EMPTY ""

#define EMPTY_STRING ""

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static CU_TestInfo test_array[] = {
#include "mdi_tests_all.h"  
	CU_TEST_INFO_NULL,
};

#define TEST_NAME_MAX_LENGTH 50 
typedef char testNameBuffer[TEST_NAME_MAX_LENGTH]; 
static testNameBuffer s_test_names[1000]; 
static int s_number_of_tests ; 

static testNameBuffer s_suite_names[100]; 
static int s_number_of_suites; 


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int			create_group(char *filename);

static CU_ErrorCode create_suite(
						char   *suite_name, 
						char	test_names[][TEST_NAME_MAX_LENGTH], 
						int		number_of_tests); 

static int			get_test_index(
						char		*test_name, 
						CU_TestInfo *l_test_array) ;

static int			read_names(
						char   *tests_filenames, 
						char	test_names[][TEST_NAME_MAX_LENGTH], 
						int	   *number_of_tests) ;

static void			mdi_trim(char *dest, char *source) ; 

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
int main(int argc, char *argv[])
{
	CU_ErrorCode err;
	int input;

	if ( NUM_OF_REQUIRED_ARGUMENTS > argc) {
		printf ("Usage: %s [suite_name] [optional parameters]\n", argv[ARG_FUNCTION_NAME]);
		return -1;
	}

	err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		printf ("MdiUnit : CU_initialize_registry failed \n");
		return -1;
	}

	if ( 0 != create_group(argv[ARG_REQUESTED_SUITE])) {
		printf ("MdiUnit : create_groups failed, err = %d, param = %s \n", err, argv[ARG_REQUESTED_SUITE]);
		return -2;
	}
	
/*	
	if (0 != create_test_setting_from_args(argc, argv)) {
		printf ("MdiUnit : create_test_setting_from_args failed\n") ; 
		return -2 ; 
	}
*/
	
	CU_set_output_filename("mdi");
	
	CU_automated_run_tests();
	err = CU_get_number_of_tests_failed(); 

	CU_cleanup_registry();

//	printf("\n\nPress any key to continue...");
//	input = getchar();

	return err;
}

/*---------------------------------------------------------------------------*/
static int create_group(char *filename) 
/*!<
  \Description: Creates the group of suites to run as written in the filename 
  \Parameters: 
      \- filename     : in, the filename that contains the group of suites.

  \Returns: 0 iff the operation succeeded. 
\*---------------------------------------------------------------------------*/
{
	int ret ; 
	CU_ErrorCode err;
	int idx; 
	int return_code = 1; 

	ret = read_names(filename,s_suite_names,&s_number_of_suites); 
	MDI_UNIT_XERR_GO(0 == ret);

	for (idx = 0 ; idx < s_number_of_suites; ++idx) {

		ret = read_names(s_suite_names[idx],s_test_names,&s_number_of_tests);
		MDI_UNIT_XERR_GO(0 == ret);

		err = create_suite(s_suite_names[idx], s_test_names, s_number_of_tests);
		MDI_UNIT_XERR_GO(CUE_SUCCESS == err) ;
	}
	return_code = 0 ; 
MDI_UNIT_EXIT_POINT:
	return return_code; 

}
/*---------------------------------------------------------------------------*/
static int read_names(char * tests_filename, char test_names[][TEST_NAME_MAX_LENGTH], int * number_of_tests)
/*!<
  \Description: reads the test names that are requested to run. 
  \Parameters: 
      \- tests_filenames     : in, the filename of the file that holds the list of
								tests to be run.
	  \- test_names			 : out, the array of test names. 
	  \- number_of_tests	 : out, the number of tests to run. 

  \Returns: 0 iff the operation succeeded. 
\*---------------------------------------------------------------------------*/
{
	char line [ 128 ]; 
	FILE *file = fopen ( tests_filename, "r" );
	int idx = 0 ;  
	int return_code = 0 ; 

	if ( file != NULL )
	{
		while ( fgets ( line, sizeof(line), file ) != NULL ) /* read a line */
		{
			if ('^' == line[0]) { /*this marks the end of the file*/
				break ; 
			}
			if ('#' != line[0]) { /* if the test is not commented out */
				mdi_trim(test_names[idx],line);
				++idx; 
			}
		}
		fclose ( file );
	} else {
		return_code = 1; 			
	}
	*number_of_tests = idx ; 
	return return_code ;
}

/*---------------------------------------------------------------------------*/
static void mdi_trim(char *dest, char *source) 
/*!<
  \Description: removes all of the blanks from the beginnig and end of the string.    
  \Parameters: 
      \- dest		     : out  the trimmed string
	  \- source			 : in, the string to be trimmed 
\*---------------------------------------------------------------------------*/
{
	int s_idx = 0 ; 
	int d_idx = 0 ; 
	while (0 != isspace(source[s_idx]))
	{
		++s_idx ; 
	}
	while (0 == isspace(source[s_idx]))
	{
		dest[d_idx] = source[s_idx]; 
		if ('\0' == source[s_idx]) 
		{
			break ; 
		}
		++s_idx ; 
		++d_idx ; 
	}
	dest[d_idx] ='\0' ; 
}

/*---------------------------------------------------------------------------*/
static int get_test_index(char * test_name, CU_TestInfo * l_test_array) 
/*!<
  \Description: checks if a given test name is in the given array of tests.  
  \Parameters: 
      \- test_name		     : in, The name of the test to find. 
	  \- l_test_array		 : in, the array of tests. 

  \Returns: -1 if the test with the given name was not found, otherwise it returns
			the index of the test in the test array.
\*---------------------------------------------------------------------------*/
{
	int return_value = -1 ; 
	int idx = 0 ; 
	while (NULL != l_test_array[idx].pTestFunc) {
		if (0 == strcmp(l_test_array[idx].pName,test_name)) {
			return_value = idx ; 
			break ; 
		}
		++idx ; 
	}

	return return_value;
}

/*---------------------------------------------------------------------------*/
static CU_ErrorCode create_suite(char * suite_name, char test_names[][TEST_NAME_MAX_LENGTH], int number_of_tests ) 
/*!<
  \Description: creates the suite of tests to be run. It adds the suite to the registery, 
				and then adds the tests that are to be run. 
  \Parameters: 
      \- test_name		     : in, The name of the test to find. 
	  \- test_names			 : in, the array of test names to be run. 
	  \- number_of_tests	 : in, the size of the test names array. 

  \Returns: CUE_SUCCESS iff the operation succeeded. 
\*---------------------------------------------------------------------------*/
{
	CU_ErrorCode err = CUE_SUCCESS; 
	CU_pSuite suite ; 
	int idx = 0 ; 
	int index_in_test_names_list = 0 ; 
	
	suite = CU_add_suite(suite_name,NULL,NULL) ; 
	if (NULL != suite) {
		for (index_in_test_names_list = 0 ; index_in_test_names_list <number_of_tests; ++index_in_test_names_list) {
			idx  = get_test_index(test_names[index_in_test_names_list] ,test_array); 
			if ( -1 != idx) { 
				if (NULL == CU_add_test(suite, test_array[idx].pName, test_array[idx].pTestFunc)) {
					err = CU_get_error(); 
					break ; 
				} /* end of if CU_add_test succeeded*/
			} /* end of is test name valid*/
		} /* end of for all loop*/
	} else {
		err = CU_get_error();
	} /* End of if add suite succeeded*/

	idx = 0 ; 
	printf("The total number of tests is :%#x \n", suite->uiNumberOfTests) ;
	return err; 
}

