/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

   Module: Media Streamer
   
   File:       mscunit.c
 
  Description:  mediastreamer unit testing file   

\*****************************************************************************/




/*****************************************************************************\
  \Include files
\*****************************************************************************/



#include <fcntl.h>
#include <time.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <assert.h>
#include <unistd.h>

/* CUnit related */
#include "CUnit.h"
#include "Automated.h"

#include "ms.h"
#include "ms_test.h"
#include "mscunit.h"
#include "helpers.h"
#include "interactive.h"
#include "ms_port.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define CALLER(a) a##Caller

/* declare tests */
#define DECLARE_TEST(a) void a(void);

#include "ms_tests_all.h"


/* define test callers */
#undef DECLARE_TEST
#define DECLARE_TEST(a) \
void CALLER(a)(void); \
void CALLER(a)(void){\
printf(MS_TEST_PRINT_HEADER "<start test %s\n", #a);\
a(); \
printf(MS_TEST_PRINT_HEADER ">end test %s\n", #a);\
}
#include "ms_tests_all.h"

/* define test arrays */
#undef DECLARE_TEST
#define DECLARE_TEST(a) { #a, CALLER(a) },

#define NUM_OF_REQUIRED_ARGUMENTS 0
#define MAX_NUM_OF_ARGUMENTS 3
#define ARG_FUNCTION_NAME 0
#define ARG_REQUESTED_GROUP 1 
#define ARG_REQUESTED_NUM_LOOPS 2

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static CU_TestInfo test_array[] = {
/*  { "testname2", test_func2 },*/
#include "ms_tests_all.h"
    CU_TEST_INFO_NULL,
};

#define TEST_NAME_MAX_LENGTH 200 
typedef char testNameBuffer[TEST_NAME_MAX_LENGTH] ; 
static testNameBuffer s_test_names[1000]; 
static int s_number_of_tests = 0; 

static testNameBuffer s_suite_names[100]; 
static int s_number_of_suites = 0; 

static int IsStarted=0;
#ifdef SYSTEM_TYPE_MOR_CDI
static int finishThread=0;
#endif /*SYSTEM_TYPE_MOR_CDI*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int create_group(char *filename) ;
static CU_ErrorCode create_suite(char * suite_name, char test_names[][TEST_NAME_MAX_LENGTH], int number_of_tests ); 
static CU_ErrorCode create_suite_interactively(void);
static int get_test_index(char * test_name, CU_TestInfo * l_test_array) ;
static int read_names(char * tests_filenames, char test_names[][TEST_NAME_MAX_LENGTH], int * number_of_tests) ;
static void remove_white_spaces(char *dest, char *source) ; 
static int create_status_file(char* status_filename, char* status);
#ifdef SYSTEM_TYPE_MOR_CDI
static void* MSCUNIT_Thread(void* var);
#endif /*SYSTEM_TYPE_MOR_CDI*/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
int MSCUNIT_Init(char* group_name, int num_loops)
{
    CU_ErrorCode err;   
    char c;
    char y_n;
    char input[256];
    int i;
    char output_filename[256];
    char status[256];
    int result;
    char* root;

    printf(MS_TEST_PRINT_HEADER "got params: group_name = %s, num_loops = %d, \n",group_name, num_loops );

    helpers_init();


    if ((group_name != XNULL) && (strcmp(group_name, "-i") == 0))
    {
	INTERACTIVE_Init();
	helper_ignore_cu_error(); /* in interactive mode not allowed to call to cu_fail in case of error */
	printf(MS_TEST_PRINT_HEADER "Entering interactive mode. Use GUI to connect.\n");
	/* sleep for a year - this should be enough */
	sleep(60*60*24*365);
	return 0;
    }
    else if (group_name != XNULL)
    {
	if (strlen(group_name) == 0)
	{
	    group_name = getenv("CUNIT");
	    printf("mscunit group name is %s \n", group_name);
	}
	
	root=getenv("ROOT");
	set_root(root);
	printf(MS_TEST_PRINT_HEADER "root directory =%s\n",root);
	strcpy(output_filename,root);
	strcat(output_filename,"/");
	strcat(output_filename,TARGET_RUNNING_OUTPUT_DIR);
	strcat(output_filename, "/mscunit"); 
	printf(MS_TEST_PRINT_HEADER "setting output_filename = %s\n",
	       output_filename);
	
	CU_set_output_filename(output_filename);

	err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
	    printf(MS_TEST_PRINT_HEADER "CU_initialize_registry failed \n");
	    return -1;
	}

	if ( 0 != create_group(group_name)) {
	    printf(MS_TEST_PRINT_HEADER "create_groups failed, err = %d, param = %s \n", err, group_name);
	    return -2;
	}	
	    
	for (i=0 ; i<num_loops && CU_get_number_of_tests_failed()==0 ; i++)
	{
	    IsStarted=1;
	    CU_automated_run_tests();
	    IsStarted=0;
	}
	err = CU_get_number_of_tests_failed(); 
	
	CU_cleanup_registry();
	sleep(10); /* time to flush data */
	if (err == 0)
	{
	    printf(MS_TEST_PRINT_HEADER "SUCCESS \n");
	    sprintf(status, MS_TEST_PRINT_HEADER "SUCCESS \n");
	}
	else
	{
	    if (num_loops > 1)
	    {
		printf(MS_TEST_PRINT_HEADER "FAILURE Loops %d, failures %d\n", num_loops, err);
		sprintf(status, MS_TEST_PRINT_HEADER "FAILURE Loops %d, failures %d\n", num_loops, err);
	    }
	    else
	    {
		printf(MS_TEST_PRINT_HEADER "FAILURE. Num failed tests: %d\n", err);
		sprintf(status,MS_TEST_PRINT_HEADER "FAILURE. Num failed tests: %d\n", err);
	    }
	}
	create_status_file(strcat(output_filename ,".st"), status);
    }
    else /* no args - choose test from command line */
    {
	XBOOL running = XTRUE;
	while (running)
	{
	    err = CU_initialize_registry();
	    if(CUE_SUCCESS != err){
		printf(MS_TEST_PRINT_HEADER "CU_initialize_registry failed \n");
		return -1;
	    }

	    create_suite_interactively();
	    
	    IsStarted=1;
	    CU_automated_run_tests();
	    IsStarted=0;
	    err = CU_get_number_of_tests_failed(); 
	    
	    do 
	    {
		if (err == 0)
		    printf(MS_TEST_PRINT_HEADER "Test Succeeded :-)\n");
		else
		    printf(MS_TEST_PRINT_HEADER "Test Failed!\n");
		printf(MS_TEST_PRINT_HEADER "Continue to run another test? <y/n>\n");
		result = read(0, input, sizeof(input));
	    }
	    while (sscanf(input, "%c%c", &y_n, &c) != 2 ||(y_n != 'y' && y_n != 'n') || (c != '\n' && c != '\0'));
	    if (y_n == 'n')
		running = XFALSE;
	    
	    CU_cleanup_registry();
	}
    }
    printf(MS_TEST_PRINT_HEADER "finished MSCUNIT_Init \n");
    return err;
}

int MSCUNIT_IsStarted(void)
{
    return IsStarted;
}

#ifdef SYSTEM_TYPE_MOR_CDI
void MSCUNIT_InitWithThread(void)
{
    MS_PORT_CreateThread(
	(void*)"MSCUNIT_Thread",
	(void *)MSCUNIT_Thread,
	E_MS_PORT_THREAD_TYPE_MSCUNIT_LLT,
	XFALSE,
	NULL);
 
    while (!finishThread)
    {
	sleep(5);
    }

}

static void* MSCUNIT_Thread(void* var)
{
    MSCUNIT_Init("",1);
    finishThread=1;
    return 0;
}
#endif /*SYSTEM_TYPE_MOR_CDI*/

/*---------------------------------------------------------------------------*/
static int create_status_file(char* status_filename, char* status)
/*!<
{
\Description: Creates status file with the given name, and write in it the given status
  \Parameters: 
      \- status_filename     : in, the filename of the status file
      \- status              : in, the status to write in the file

  \Returns: 0 iff the operation succeeded. 
  \*---------------------------------------------------------------------------*/
{
    int 	 return_code = 0 ; 
    FILE 	*file 	     = fopen ( status_filename, "w" );
    int          result;

    printf(MS_TEST_PRINT_HEADER "status file name is %s\n", status_filename);
    printf(MS_TEST_PRINT_HEADER "file = %p\n", file);

    if ( file != NULL )
    {
	printf(status);
	result=fwrite(status, 1, strlen(status), file);
	fclose ( file );
    } 
    else 
    {
	return_code = 1; 
    }
    
    return return_code ;
}

/*---------------------------------------------------------------------------*/
static int create_group(char *filename) 
/*!<
{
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
    static char suite_name[200];

    ret = read_names(filename,s_suite_names,&s_number_of_suites); 
    MS_CUNIT_XERR_GO(0 == ret);

    for (idx = 0 ; idx < s_number_of_suites; ++idx) {

	ret = read_names(s_suite_names[idx],s_test_names,&s_number_of_tests);
	MS_CUNIT_XERR_GO(0 == ret);

	sprintf(suite_name,"%d_%s",idx,s_suite_names[idx]);
	err = create_suite(suite_name, s_test_names, s_number_of_tests);
	MS_CUNIT_XERR_GO(CUE_SUCCESS == err) ;
    }
    return_code = 0 ; 
MS_UNIT_EXIT_POINT:
    return return_code; 

}

/*---------------------------------------------------------------------------*/
static int read_names(char * tests_filename, char test_names[][TEST_NAME_MAX_LENGTH], int * number_of_tests)
/*!<
  \Description: reads the test names that are requested to run. 
  \Parameters: 
      \- tests_filenames     : in, the filename of the file that holds the list of
      tests to be run.
      \- test_names : out, the array of test names. 
      \- number_of_tests : out, the number of tests to run. 

  \Returns: 0 iff the operation succeeded. 
  \*---------------------------------------------------------------------------*/
{
    char line [ 128 ]; 

    printf(MS_TEST_PRINT_HEADER "test file name is %s\n", tests_filename);

    FILE *file = fopen ( tests_filename, "r" );

    printf(MS_TEST_PRINT_HEADER "file = %p\n", file);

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
		remove_white_spaces(test_names[idx],line);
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
static void remove_white_spaces(char *dest, char *source) 
/*!<
  \Description: removes all of the blanks from the beginnig and end of the string.    
  \Parameters: 
  \- dest     : out  string without white spaces
  \- source : in, the string to change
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
  \- test_name     : in, The name of the test to find. 
  \- l_test_array : in, the array of tests. 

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
  \- suite_name     : in, Suite to be created
  \- test_names     : in, Array containing names of tests to be run.
  \- number_of_tests: in, Size of the test names array.

  \Returns: CUE_SUCCESS iff the operation succeeded. 
  \*---------------------------------------------------------------------------*/
{
    CU_ErrorCode err = CUE_SUCCESS; 
    CU_pSuite suite ; 
    int idx = 0 ; 
    int index_in_test_names_list = 0 ; 
    static char indexed_name[100];
    
    suite = CU_add_suite(suite_name,NULL,NULL) ; 
    if (NULL != suite) {
	for (index_in_test_names_list = 0 ; index_in_test_names_list <number_of_tests; ++index_in_test_names_list) {
	    idx  = get_test_index(test_names[index_in_test_names_list] ,test_array); 
	    if ( -1 != idx) { 
		sprintf(indexed_name, "%d_%s", index_in_test_names_list+1, test_array[idx].pName);
		if (NULL == CU_add_test(suite, indexed_name, test_array[idx].pTestFunc)) {
		    err = CU_get_error(); 
		    break ; 
		} /* end of if CU_add_test succeeded*/
	    } /* end of is test name valid*/
	} /* end of for all loop*/
    } else {
	err = CU_get_error();
    } /* End of if add suite succeeded*/

    idx = 0 ; 
    printf(MS_TEST_PRINT_HEADER "ms tests: The total number of tests is :%u \n", suite->uiNumberOfTests) ;
    return err; 
}

/*---------------------------------------------------------------------------*/
static CU_ErrorCode create_suite_interactively() 
/*!<
  \Description: creates the suite of tests to be run according to user input. 
  It adds the suite to the registery and then adds the tests that are to be run. 

  \Returns: CUE_SUCCESS iff the operation succeeded. 
  \*---------------------------------------------------------------------------*/
{
    CU_ErrorCode err = CUE_SUCCESS; 
    CU_pSuite suite ; 
    int idx = -1 ; 
    char c;
    char y_n;
    char input[256];
    int result;

    sleep(1);

    while (idx == -1)
    {
	printf(MS_TEST_PRINT_HEADER "Please choose a test to run\n");
	for (idx=0 ; idx<(sizeof(test_array)/sizeof(CU_TestInfo)-1) ; idx++)
	{
	    printf(MS_TEST_PRINT_HEADER "%d) %s\n", idx, test_array[idx].pName);
	}
	memset(input, 0, sizeof(input));
	result = read(0, input, sizeof(input));
	if (sscanf(input, "%d%c", &idx, &c) != 2 || (c != '\n' && c != '\0'))
	    idx = -1;
	else
	{
	    do 
	    {
		printf(MS_TEST_PRINT_HEADER "Run test %s? <y/n> \n", test_array[idx].pName);
		result=read(0, input, sizeof(input));
	    }
	    while (sscanf(input, "%c%c", &y_n, &c) != 2 ||(y_n != 'y' && y_n != 'n') || (c != '\n' && c != '\0'));
	    if (y_n == 'n')
		idx=-1;
	}
    }
    
    suite = CU_add_suite("interactive",NULL,NULL) ; 
    if (NULL != suite) {
	if (NULL == CU_add_test(suite, test_array[idx].pName, test_array[idx].pTestFunc)) {
	    err = CU_get_error(); 
	} /* end of if CU_add_test succeeded*/
    } /* end of is test name valid*/
    return err; 
}
