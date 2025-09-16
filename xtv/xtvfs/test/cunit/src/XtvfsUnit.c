/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
 
    Project:		XTV 
	Module:			XTVFS
	File:			XtvfsUnit.c
	Author:			edinur
  
 Description:  XTVFS unit testing main file
 	Expects the name of a group as first parameter on the command line.
 	Special use: to dump the names of all suites,tests called by a given group:
 		xtvfs_process groups/xxx.grp  dump > alltests.txt
		in this case no tests are run, only outputs a list of tests

\*****************************************************************************/
/** @mainpage Introduction

	xxxx. This document lists XTVFS unit tests.  By design, all test functions take no 
	arguments and always return 1 (as required by CUNIT?).  Some test functions come in two
	versions, one that runs on the internal hard disk, and one that runs on the external
	hard disk.  Example: FragmentOrderTestInternal and FragmentOrderTestExternal.  These two
	tests execute the same functionality, just on different disks.
	
	A "zombie" is a file that was open, and then the disk was unmounted, or the power went out
	before the file was closed.  This file should not be visible or accessible when the XTVFS 
	system comes back because it was not closed properly.  The Garbage Collection system 
	should free all resources associated with this file.

	The "Cemetery" is the directory of the files that have been deleted while they are still open.
	These files are moved to the cemetery upon deletion and permanently removed upon close.

	"Singles" are pockets of unused space on the disk of size only one cluster.
*/
/** @defgroup General_Tests  General Tests */
/** @defgroup Garbage_Collection_Tests Garbage Collection Tests
 *  xxx. Tests the system that cleans up after you delete a file or part of a file.
 	The tests with name Huge... write very large files, as big as 12GB. Parts of the file 
 	are deleted with the function XTVFS_FreeRange.  Then we check if the size of the file
 	or extent file is as expected.*/
/** @defgroup EOF_Tests  End-of-File or Disk Tests
 *  xxx. Test edge conditions related to end of file or disk */
/** @defgroup Bad_Sector_or_Corrupt_Data_Tests  Bad Sector/Corrupt Data Tests
    xxx. These tests looked at cases of a bad sector or corrupt data.  Checks if XTVFS
   recovers appropriately.  */
/** @defgroup External_Disk_Tests   External/Expansion Disk Tests
  	xxxx. There is a feature where the Set Top Box user can add an external disk that can
  	be used for the storage of more movies.  Expansion disk feature - records can be copied 
  	to an external disk and played from there. These records are deleted from the internal disk 
  	after the copy.  While you can record movies on the external disk, you can only copy
  	movies to the expansion disk.  */
/** @defgroup Huge_File_Tests  Huge File Tests
	xxxx. Test thst work with very big files larger than 450GB.
	See the Garbage Collection group for more tests that work with Huge files. */
/** @defgroup Power_Failure_Tests Power Failure Tests
	xxx. Make sure that in the event of an unexpected power interuption, the
	file system can recover and proceed with minimal loss of data.  In most
	tests the power failure is simulated by unmounting the hard disk.  This group
	also includes a test for setting different power states.
*/
/*****************************************************************************\
  \Include files
\*****************************************************************************/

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

#include "xtvfs_test_support.h"
#include "TestXtvfs.h"

#ifdef WIN32
#define snprintf _snprintf
#define popen _popen
#define pclose _pclose
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XTVFS_UNIT_XERR_GO(exp) if (!(exp)) { printf("failed in file: %s, in line:%d ",__FILE__,__LINE__);goto XTVFS_UNIT_EXIT_POINT ; }
#define CALLER(a) a##Caller

/* declare tests */
#define DECLARE_TEST(a) int a(void);
#include "xtvfs_tests_all.h"	
int printf(const char *format, ...);

static 	FILE * s_timing_file;

/* define test callers */
#undef DECLARE_TEST
#define DECLARE_TEST(a) void CALLER(a)(void){	\
	int res, dt; time_t t, t1;		\
	char str[50]; 		\
	snprintf(str, 50, "\n <start test %s\n", #a);	\
	printf("%s", str); PRINT_XTVFS(str);	\
	time(&t);					\
	res = a(); CU_ASSERT(res);	\
	time(&t1);					\
	dt = t1 - t;				\
	sprintf(str, "-%d\n", dt);		\
	fwrite(#a, sizeof(#a) -1, 1, s_timing_file);	\
	fwrite(str, strlen(str), 1, s_timing_file); \
	snprintf(str, 50, "\n >end test %s\n", #a);	\
	printf("%s", str); PRINT_XTVFS(str); 	\
	}
#include "xtvfs_tests_all.h"	

/* define test arrays */
#undef DECLARE_TEST
#define DECLARE_TEST(a) { #a, CALLER(a) },

#define NUM_OF_REQUIRED_ARGUMENTS 2 
#define ARG_FUNCTION_NAME 0
#define ARG_REQUESTED_SUITE 1 

#define PARAMETER_DISK_SIZE "-size"
#define PARAMETER_DISK_TYPE "-disk_type"
#define PARAMETER_DISK_SPAN "-span" 
#define PARAMETER_DISK_NAME "-disk_name"
#define PARAMETER_FLAGS "-flags_4K_63_ATA"
#define PARAMETER_DISK_ALLOC_SIZE "-disk_alloc_size"
#define PARAMETER_PLATFORM_EMULATION "-platform_emulation"

#define PARAMETER_DELIMETER "="
#define PARAMETER_EMPTY ""

#define PARAMETER_FLAGS_4K (4)
#define PARAMETER_FLAGS_63 (2)
#define PARAMETER_FLAGS_ATA (1)

#define LEGACY_PLATFORM_EMULATION "legacy"
#define MOR_PLATFORM_EMULATION "MOR"

#define FILE_DISK "file_disk"
#define REAL_DISK "real_disk"
#define PARTITION_DISK "partition_disk"

#define NO_TYPE_VALUE 0
#define FILE_DISK_TYPE 1
#define REAL_DISK_TYPE 2
#define PARTITION_DISK_TYPE 3

#define NO_SIZE_VALUE 0
#define EMPTY_STRING ""
#define XTVFS_UNIT_STRING_BUFFER_SIZE 50

#define MAX_NUM_PHYSICAL_DISKS 10 

typedef struct _XTVFS_UNIT_DISK_PARAMTERS {
	unsigned long disk_type;
	XSECTOR disk_size;
	char disk_name[XTVFS_UNIT_STRING_BUFFER_SIZE];
	/* usually, we won't want to allocate more than 2^32 for an emulated disk
	 * If we do - change disk_allocated_size to XSECTOR
	 */
	unsigned long disk_allocated_size;
	char disk_span[XTVFS_UNIT_STRING_BUFFER_SIZE];
	int is_disk_4k;
	int is_boot_63;
	int is_ATA_supportted;
} XTVFS_UNIT_DISK_PARAMTERS;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static CU_TestInfo test_array[] = {
/*  { "testname2", test_func2 },*/
#include "xtvfs_tests_all.h"
  CU_TEST_INFO_NULL,
};

#define TEST_NAME_MAX_LENGTH 50 
typedef char testNameBuffer[TEST_NAME_MAX_LENGTH] ; 
static testNameBuffer s_test_names[1000]; 
static int s_number_of_tests ; 

static testNameBuffer s_suite_names[100]; 
static int s_number_of_suites; 
char gsz_mount_point[MAX_LEN];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int create_group(const char *FileName) ;
static CU_ErrorCode create_suite(char * suite_name, char test_names[][TEST_NAME_MAX_LENGTH], int number_of_tests ); 
static int get_test_index(char * test_name, CU_TestInfo * l_test_array) ;
static int read_names(char * tests_filenames, char test_names[][TEST_NAME_MAX_LENGTH], int * number_of_tests) ;
static int create_test_setting_from_args(int argc, char *argv[]) ;
static void get_param_value(char * arg, char * param) ;
static int get_disk_size(char * parameter_value, XSECTOR * size);
static XSECTOR str_to_xsector(char *str);
static int get_disk_type(char * parameter_value, unsigned long * type) ;
static int get_disk_span(char * parameter_value,  char * span) ;
static int get_disk_name(char * parameter_value, char * disk_name);
static void get_integer_span(char *text_span, int * int_span, int * span_size);
static void get_string_from_span( char * span, char *filename);
static int get_disk_alloc_size(char * parameter_value,  unsigned long * size);
static void xtvfs_trim(char *dest, char *source) ; 
static XTVFS_PLATFORM_EMULATION get_platform_emulation(char * parameter_value) ; 
static int get_disk_4k(char * parameter_value,  int * p_is_4k);
static int get_boot_at_63(char * parameter_value,  int * p_is_63);
static int get_ATA_support(char * parameter_value,  int * p_is_ATA);
static void set_mount_point_variable();
static int dump_test_name(const char *groupname);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
int main(int argc, char *argv[])
{
	size_t sizeX = sizeof(XSECTOR);
	CU_ErrorCode err;
	int res;
    char output_filename[MAX_LEN];

	if ( NUM_OF_REQUIRED_ARGUMENTS > argc) {
		printf ("Usage: %s [group_name] [optional parameters]\n", argv[ARG_FUNCTION_NAME]);
		return -1;
	}
	if (argc > NUM_OF_REQUIRED_ARGUMENTS) {
		if (0 == strcmp(argv[2], "dump")) {
			dump_test_name(argv[1]);
			return 0;  /* dump test names only  */
		}
	}
	err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		printf ("XtvfsUnit : CU_initialize_registry failed \n");
		return -1;
	}
	printf("XtvfsUnit : sizeof(XSECTOR)=%d ", sizeX);
	if (8 == sizeX) {
		printf("%s compiled with 3TB flag on\n", argv[ARG_FUNCTION_NAME]);
	} else if (4 == sizeX) {
		printf("\n");
	} else {
		printf("Unexpected size of XSECTOR: %d\n", sizeX);
		return -1;
	}
/* Since in the FUSION environment we use both the xtvfs_process image and xtvfs.ko kernel module,
 * we want to make sure that they both were compiled the same way - either with the 3TB flag on 
 * or without.  For xtvfs_process, we can check the size of XSECTOR: 8 - compiled with 3TB flag on,
 * 4 - compiled without 3TB flag.  For xtvfs.ko, we look at the kernel symbols, search for the 
 * function name XTVFS_dummy_3TB, which is included only in the case of 3TB flag on */
#ifdef FUSION
	/* for MOR/PC this check is not necessary, all code compiled at once */
	
	res = system("cat /proc/kallsyms | grep XTVFS_dummy_3TB");
	if ((-1 == res) || (127 == res)) {
		printf("WARNING: system call failed.  Cannot determing xtvfs.ko kernel module compilation type\n");
	} else {
	/* in case of non-3TB compilation, one line will be returned by grep, and the system call 
	 * will return 0.  Return value other than 0 means no string found, and therefore xtvfs.ko  
	 * must have been compiled without the 3TB flag.. */
		printf("XtvfsUnit : system call: cat /proc/kallsyms | grep XTVFS_dummy_3TB -- returned %d\n", res);
		if (0 == res) {
			printf("XtvfsUnit : xtvfs.ko kernel module was compiled with 3TB flag\n");
		}
		/* Check for mismatch in compilation types */
		if ((0 == res) && (4 == sizeX)) {
			printf("XtvfsUnit : MISMATCH ERROR: xtvfs_process was NOT compiled with the 3TB flag\n");
			printf("		    does not match compilation type of xtvfs.ko !!!\n");
			return -1;
		} else if ((res != 0) && (8 == sizeX)) {
			printf("XtvfsUnit : MISMATCH ERROR: xtvfs_process was compiled with the 3TB flag\n");
			printf("            but xtvfs.ko was not!!!\n");
			return -1;
		}
	}
#endif
	if ( 0 != create_group(argv[ARG_REQUESTED_SUITE])) {
		printf ("XtvfsUnit : create_groups failed, err = %d, param = %s \n", err, argv[ARG_REQUESTED_SUITE]);
		return -2;
	}

	if (0 != create_test_setting_from_args(argc, argv)) {
		printf ("XtvfsUnit : create_test_setting_from_args failed\n") ; 
		return -2 ; 
	}
	/* The output_file must be in a subdirectory called "output" because that is what the CI system expects */
#ifndef _MSC_VER
	set_mount_point_variable();
	sprintf(output_filename,"%s/output/xtvfs%.f",gsz_mount_point,(double)time(NULL));
	CU_set_output_filename(output_filename);
#else
	CU_set_output_filename("./output/xtvfs");
#endif
    s_timing_file = fopen("xtvfs.tmg", "w");
	if (!s_timing_file) {
		
		printf("fopen xtvfs.tmg failed. errno=%s", strerror(errno));
		return -3;
	}
	/* in case the subdirectory output does not yet exist, create it */
	if (mkdir("./output", 0776)) { 
		switch (errno) {
			case EEXIST:	break; /* directory already exists */
			
			case EROFS:
			case EACCES:  	printf ("XtvfsUnit : no permission to create output directory\n") ; 
							return -3; 
			
			default:		printf ("XtvfsUnit : failed to create output directory, errno = %d\n", errno) ; 
							return -3;
		}
	}
	
	CU_automated_run_tests();
	err = CU_get_number_of_tests_failed(); 

	CU_cleanup_registry();

	fclose(s_timing_file);

	return err;
}
static XSECTOR str_to_xsector(char *str)
/*!<
  Description: Convert null terminated string to decimal based xsector
  Parameters:
      :: str     : in, null terminated string.

  Returns: 0 converted xsector.
\*---------------------------------------------------------------------------*/
{
  XSECTOR res;

  for (res=0; *str; str++) {
    res = (*str - '0') + (10 * res);
  }
  return res;
}
/*---------------------------------------------------------------------------*/
static int create_group(const char *filename) 
/*!<
   Description: Creates the group of suites to run as written in the filename 
   Parameters: 
      :: filename   : in, the filename that contains the group of suites.

   Returns: 0 if the operation succeeded, 1 if it did not.
\*---------------------------------------------------------------------------*/
{
	int ret ; 
	CU_ErrorCode err;
	int idx; 
	int return_code = 1; 

	ret = read_names(filename,s_suite_names,&s_number_of_suites); 
	XTVFS_UNIT_XERR_GO(0 == ret);

	for (idx = 0 ; idx < s_number_of_suites; ++idx) {

		ret = read_names(s_suite_names[idx],s_test_names,&s_number_of_tests);
		XTVFS_UNIT_XERR_GO(0 == ret);
		err = create_suite(s_suite_names[idx], s_test_names, s_number_of_tests);
		XTVFS_UNIT_XERR_GO(CUE_SUCCESS == err) ;
	}
	return_code = 0 ; 
XTVFS_UNIT_EXIT_POINT:
	return return_code; 

}
/*---------------------------------------------------------------------------*/
static int read_names(char * tests_filename, char test_names[][TEST_NAME_MAX_LENGTH], int * number_of_tests)
/*!<
   Description: reads the test names that are requested to run. 
   Parameters: 
      :: tests_filenames     : in, the filename of the file that holds the list of
								tests to be run.
	  :: test_names			 : out, the array of test names. 
	  :: number_of_tests	 : out, the number of tests to run. 

   Returns: 0 if the operation succeeded. 
  			1 if failed to open the file.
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
				xtvfs_trim(test_names[idx],line);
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
static void xtvfs_trim(char *dest, char *source) 
/*!<
   Description: removes all of the blanks from the beginnig and end of the string.    
   Parameters: 
      :: dest		     : out  the trimmed string
	  :: source			 : in, the string to be trimmed 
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
   Description: checks if a given test name is in the given array of tests.  
   Parameters: 
      :: test_name		     : in, The name of the test to find. 
	  :: l_test_array		 : in, the array of tests. 

   Returns: -1 if the test with the given name was not found, otherwise it returns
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
   Description: creates the suite of tests to be run. It adds the suite to the registery, 
				and then adds the tests that are to be run. 
   Parameters: 
      :: suite_name		     : in, The name of the test to find. 
	  :: test_names			 : in, the array of test names to be run. 
	  :: number_of_tests	 : in, the size of the test names array. 

   Returns: CUE_SUCCESS iff the operation succeeded. 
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
		printf("The total number of tests is :%lu \n", suite->uiNumberOfTests) ;
	} else {
		err = CU_get_error();
	} /* End of if add suite succeeded*/

	idx = 0 ; 
	return err; 
}

/*---------------------------------------------------------------------------*/
static int create_test_setting_from_args(int argc, char *argv[]) 
/*!<
   Description: Creates a test setting from the command line parameters. 
   Parameters: 
      :: argc			     : in, The number of command line arguments
	  :: argv				 : in, the command line arguments 

   Returns: 0 iff the operation succeeded. 
\*---------------------------------------------------------------------------*/
{
	int i ; 
	int found = 1 ; 
	int return_code = 0 ; 
	char parameter_value[XTVFS_UNIT_STRING_BUFFER_SIZE] ; 
	int disk_number = -1 ; 
	XTVFS_UNIT_DISK_PARAMTERS disk_param[MAX_NUM_PHYSICAL_DISKS];

	for (i=0 ; i < MAX_NUM_PHYSICAL_DISKS; ++i) {
		disk_param[i].disk_type = NO_TYPE_VALUE ; 
		disk_param[i].disk_size = NO_SIZE_VALUE ; 
		strcpy (disk_param[i].disk_name,EMPTY_STRING); 
		disk_param[i].disk_allocated_size = NO_SIZE_VALUE ; 
		disk_param[i].is_disk_4k = NO_SIZE_VALUE ; 
		strcpy (disk_param[i].disk_span,EMPTY_STRING); 
	}

	for (i = NUM_OF_REQUIRED_ARGUMENTS; i < argc; ++i) {
		get_param_value(argv[i], parameter_value) ;
		if (0 == strncmp(PARAMETER_PLATFORM_EMULATION, argv[i],strlen(PARAMETER_PLATFORM_EMULATION))) {
#ifdef XTVFS_DISK_EMULATION_ENABLE
			XTVFS_PLATFORM_EMULATION platform_emulation = get_platform_emulation(parameter_value); 
			XTVFS_SetPlatformEmulation(platform_emulation); 
#endif
		} else 
		if (0 == strncmp(PARAMETER_DISK_SIZE,argv[i],strlen(PARAMETER_DISK_SIZE)))  {
			get_disk_size(parameter_value, &disk_param[disk_number].disk_size); 
		} else
		if (0 == strncmp(PARAMETER_DISK_TYPE, argv[i],strlen(PARAMETER_DISK_TYPE))) {
			get_disk_type(parameter_value, &disk_param[disk_number].disk_type); 
		} else
		if (0 == strncmp(PARAMETER_DISK_SPAN, argv[i],strlen(PARAMETER_DISK_SPAN))) {
			get_disk_span(parameter_value, disk_param[disk_number].disk_span); 
		} else
		if (0 == strncmp(PARAMETER_DISK_ALLOC_SIZE, argv[i],strlen(PARAMETER_DISK_ALLOC_SIZE))) {
			get_disk_alloc_size(parameter_value, &disk_param[disk_number].disk_allocated_size); 
		} else 
		if (0 == strncmp(PARAMETER_DISK_NAME, argv[i],strlen(PARAMETER_DISK_NAME))) {
			++disk_number ; 
			get_disk_name(parameter_value, disk_param[disk_number].disk_name); 
		} else 
		if (0 == strncmp(PARAMETER_FLAGS, argv[i],strlen(PARAMETER_FLAGS))) {
			get_disk_4k(parameter_value, &disk_param[disk_number].is_disk_4k); 
				get_boot_at_63(parameter_value, &disk_param[disk_number].is_boot_63); 
				get_ATA_support(parameter_value, &disk_param[disk_number].is_ATA_supportted);
		} else {
			printf("Unknown command line parameter: %s\n", argv[i]); 
			XTVFS_UNIT_XERR_GO (1 == found) ;
		}
	}

#ifdef XTVFS_DISK_EMULATION_ENABLE
	for (i = 0 ; i < MAX_NUM_PHYSICAL_DISKS ; ++i){
		if (REAL_DISK_TYPE == disk_param[i].disk_type) {
			int span[5] ; 
			int span_size; 
			get_integer_span(disk_param[i].disk_span, span, &span_size); 
			XTVFS_SetEmulationRealDisk(disk_param[i].disk_name, span, span_size ,disk_param[i].disk_size);
		}
		if (FILE_DISK_TYPE == disk_param[i].disk_type) {
			char filename[100]; 
			get_string_from_span(disk_param[i].disk_span, filename); 
			XTVFS_SetEmulationFileDisk(disk_param[i].disk_name, filename,
					 disk_param[i].disk_size, disk_param[i].disk_allocated_size,
					 disk_param[i].is_disk_4k, disk_param[i].is_boot_63, disk_param[i].is_ATA_supportted); 
		}
		if (PARTITION_DISK_TYPE == disk_param[i].disk_type) {
			char partition[100]; 
			get_string_from_span(disk_param[i].disk_span, partition); 
			XTVFS_SetEmulationPartitionDisk(disk_param[i].disk_name, partition, disk_param[i].is_disk_4k); 
		}
	}
#endif

XTVFS_UNIT_EXIT_POINT:
	if (0 == found) {
		return_code = 1 ; 
	}
	return return_code ; 
}

/*---------------------------------------------------------------------------*/
static void get_integer_span(char *text_span, int * int_span, int * span_size)
/*!<
   Description: parses the input in the span parameter to an array of integers
   Parameters: 
      :: text_span		     : in, The span parameter value
      :: int_span		     : out, The array of integers
	  :: span_size			 : out, The size of the array
\*---------------------------------------------------------------------------*/
{
	char input_copy[100]; 
	char * temp_string; 

	printf("get_integer_span: The span is :%s\n", text_span) ; 
	strcpy (input_copy, text_span) ;

	int_span[0] = atoi(strtok(input_copy,",")) ;
	*span_size = 1; 
	
	while (1) {
		temp_string = strtok(NULL, ","); 
		if (NULL == temp_string) {
			break; 
		}
		int_span[*span_size] = atoi(temp_string) ; 
		++(*span_size) ; 
	}
}

/*---------------------------------------------------------------------------*/
static void get_string_from_span(char * span, char *str)
/*!<
   Description: parses the input in the span parameter to a string
   Parameters: 
      :: span				 : in, The span parameter value
      :: str				 : out, The string

\*---------------------------------------------------------------------------*/
{
	printf("get_string_from_span : The span is :%s\n", span) ; 
	strcpy(str, span) ; 
	printf("get_string_from_span :The filename is :%s\n", str) ; 
}
/*---------------------------------------------------------------------------*/
static void get_param_value(char * arg, char * param) 
/*!<
   Description: Get the parameter value from the command line argument 
   Parameters: 
      :: arg			     : in, The command line argument
	  :: param				 : out, The parameter
\*---------------------------------------------------------------------------*/
{
	char string_to_tokenize[XTVFS_UNIT_STRING_BUFFER_SIZE] ;
	char * string_for_comparison; 
	strcpy(string_to_tokenize, arg);
	string_for_comparison = strtok(string_to_tokenize,PARAMETER_DELIMETER);
	if ( (0 != strcmp(arg, string_for_comparison)) && 
		(0 != strncmp(arg,string_for_comparison, strlen(arg)-1))) {
		strcpy(param, strtok(NULL, PARAMETER_DELIMETER));  
	} else {
		strcpy(param,PARAMETER_EMPTY);
	}
}

/*---------------------------------------------------------------------------*/
static int get_disk_name(char * parameter_value, char * disk_name)
/*!<
   Description: Parses the command line argument that states the disk number
				to set.
   Parameters: 
      :: parameter_value     : in, The parameter from the command line 
	  :: disk_name			 : out, The disk name
\*---------------------------------------------------------------------------*/
{
	int return_code = 0 ; 
	printf ("XtvfsUnit : get_disk_name, parameter=%s\n",parameter_value);
	if (strlen(disk_name) >= XTVFS_UNIT_STRING_BUFFER_SIZE ) {
		printf("XtvfsUnit : disk name given is too long"); 
		return_code = 1; 
	} else {
		strcpy(disk_name,parameter_value); 
		printf ("XtvfsUnit : get_disk_name, *disk_name=%s\n",disk_name);
	}
	return return_code ; 
}

/*---------------------------------------------------------------------------*/
static int get_disk_size(char * parameter_value, XSECTOR * size)
/*!<
   Description: Gets the emulated disk size for the requested disk.
   Parameters: 
	  :: parameter_value		: in, The disk number to change its configuration
      :: size					: out, The requested emulated size of the disk in blocks
\*---------------------------------------------------------------------------*/
{
	printf ("XtvfsUnit : get_disk_size, parameter=%s\n",parameter_value);
	*size = str_to_xsector(parameter_value);
	printf ("XtvfsUnit : get_disk_size, *size="XSECTOR_FORMAT_STRING"\n",*size);
	return 0; 
}

/*---------------------------------------------------------------------------*/
static int get_disk_type(char * parameter_value, unsigned long * type)
/*!<
   Description: Gets the emulation disk type 
   Parameters: 
	  :: parameter_value		 : in, The disk number to change its configuration
      :: type				     : out, The disk type, file or real.
\*---------------------------------------------------------------------------*/
{
	printf ("XtvfsUnit : get_disk_type, parameter=%s \n",parameter_value);
	if (0 == strcmp(parameter_value, FILE_DISK)) {
		*type = FILE_DISK_TYPE; 
	}
	if (0 == strcmp(parameter_value, REAL_DISK)) {
		*type = REAL_DISK_TYPE;
	}
	if (0 == strcmp(parameter_value, PARTITION_DISK)) {
		*type = PARTITION_DISK_TYPE; 
	}

	printf ("XtvfsUnit : get_disk_type, *type=%lu \n",*type);
	return 0 ; 
}

/*---------------------------------------------------------------------------*/
static int get_disk_span(char * parameter_value,  char * span) 
/*!<
   Description: Gets the emulation disk span  
   Parameters: 
	  :: parameter_value	 : in, The disk number to change its configuration
      :: span			     : out, The span of the disk 
\*---------------------------------------------------------------------------*/
{

	printf ("XtvfsUnit : get_disk_span, parameter=%s \n",parameter_value);
	strcpy(span, parameter_value) ; 
	printf ("XtvfsUnit : get_disk_span, span =%s \n",span);
	return 0 ; 
}

/*---------------------------------------------------------------------------*/
static int get_disk_alloc_size(char * parameter_value,  unsigned long * size) 
/*!<
   Description: Gets the emulation disk actual allocated size  
   Parameters: 
      :: parameter_value     : in, The parameter from the command line 
	  :: size				 : out, The number of sectors to allocate for the disk emulation 
\*---------------------------------------------------------------------------*/
{

	printf ("XtvfsUnit : get_disk_alloc_size, parameter=%s \n",parameter_value);
	*size = strtoul(parameter_value,NULL,10); 
	printf ("XtvfsUnit : get_disk_alloc_size, alloc_size=%lu \n",*size);
	return 0 ; 
}


/*---------------------------------------------------------------------------*/
static int get_disk_4k(char * parameter_value,  int * p_is_4k) 
/*!<
   Description: Gets the emulation disk is of 4k drive  
   Parameters: 
      :: parameter_value     : in, The parameter from the command line 
	  :: p_is_4k				 : out, falg indicating if the disk emulation  is 4k
\*---------------------------------------------------------------------------*/
{

	int flags;

	printf ("XtvfsUnit : get_disk_4k, parameter=%s \n",parameter_value);
	flags = strtoul(parameter_value,NULL,10); 
	*p_is_4k = flags & PARAMETER_FLAGS_4K;

	printf ("XtvfsUnit : get_disk_4k, is_4k=%lu \n",*p_is_4k);
	return 0 ; 
}

static int get_boot_at_63(char * parameter_value,  int * p_is_63) 
/*!<
   Description: Gets the boot sector address  
   Parameters: 
      :: parameter_value     : in, The parameter from the command line 
	  :: p_is_63				 : out, falg indicating if the boot sector at address 63
\*---------------------------------------------------------------------------*/
{

	int flags;

	printf ("XtvfsUnit : get_boot_at_63, parameter=%s \n",parameter_value);
	flags = strtoul(parameter_value,NULL,10); 
	*p_is_63 = flags & PARAMETER_FLAGS_63;

	printf ("XtvfsUnit : get_boot_at_63, is_63=%lu \n",*p_is_63);
	return 0 ; 
}

static int get_ATA_support(char * parameter_value,  int * p_is_ATA) 
/*!<
   Description: Gets the support status of ATA apss through 
   Parameters: 
      :: parameter_value     : in, The parameter from the command line 
	  :: p_is_ATA				 : out, falg indicating if ATA pass through is supportted
\*---------------------------------------------------------------------------*/
{

	int flags;

	printf ("XtvfsUnit : get_ATA_support, parameter=%s \n",parameter_value);
	flags = strtoul(parameter_value,NULL,10); 
	*p_is_ATA = flags & PARAMETER_FLAGS_ATA;

	printf ("XtvfsUnit : get_ATA_support, is_4k=%lu \n",*p_is_ATA);
	return 0 ; 
}

/*---------------------------------------------------------------------------*/
static XTVFS_PLATFORM_EMULATION get_platform_emulation(char * parameter_value) 
/*!<
	 Description: Gets the emulation disk actual allocated size  
	 Parameters: 
		:: parameter_value   : in, The parameter from the command line 

	\Return 
		:: XTVFS_PLATFORM_EMULATION the platform emulation scheme identifier
\*---------------------------------------------------------------------------*/

{
	XTVFS_PLATFORM_EMULATION platform_emulation ; 
	printf("XtvfsUnit : Enter: get_platform_emulation parameter=%s\n", parameter_value);
	if (0 == strncmp(parameter_value,LEGACY_PLATFORM_EMULATION, strlen(LEGACY_PLATFORM_EMULATION))) {
		platform_emulation = XTVFS_PLATFORM_EMULATION_LEGACY; 
	} else if (0 == strncmp(parameter_value,MOR_PLATFORM_EMULATION, strlen(MOR_PLATFORM_EMULATION))) {
		platform_emulation = XTVFS_PLATFORM_EMULATION_MOR; 
	} else {
		printf("XtvfsUnit: Unknown platform emulation requested\n"); 
		exit(1); 
	}
	printf("XtvfsUnit : Exit: get_platform_emulation\n");
	return platform_emulation ; 
}

/*!<
	 Description: Get the mount point and set the global gsz_mount_point 
	
\*---------------------------------------------------------------------------*/
static void set_mount_point_variable()
{
  
    FILE *pipestream;
    int i;

    /* get the mount path*/    
    if((pipestream = popen("mount -t nfs | sed -e 's@.*on \\(.*\\) type nfs.*@\\1@'","r")) == NULL)
    {
        printf("fail to set gsz_mount_point \n");
        /* set the mount point to /host as default*/
        strcpy(gsz_mount_point,"/host");
        return;
    }
 
    fgets(gsz_mount_point,sizeof(gsz_mount_point),pipestream);
   
    /* replace the newline by \0*/
    i = strcspn(gsz_mount_point,"\n\r");
    gsz_mount_point[i]='\0';
             
    pclose(pipestream);
}
/*---------------------------------------------------------------------------*/
static int dump_test_name(const char *group_name) 
/*!<
   Description: Dump a list of group name, suite name, test name
   Parameters: 
      :: filename   : in, the filename that contains the group of suites.
    

   Returns: 0 if the operation succeeded, 1 if it did not.
\*---------------------------------------------------------------------------*/
{
	int ret, glen, slen, tlen; 
	int i, j; 
	int return_code = 1;
	char buff[200+TEST_NAME_MAX_LENGTH]; /* 200 chars for group name/suite name */

	
	glen = strlen(group_name);
	if (glen > (sizeof(buff)-1))
		return -3;
	strncpy(buff, group_name, sizeof(buff));
	buff[sizeof(buff)-1] = '\0';
	strcat(buff, ", ");
	glen += 2;

	ret = read_names(group_name, s_suite_names, &s_number_of_suites); 
	if (1 == ret) {
			printf("Failed to open the file %s\n", group_name);
			XTVFS_UNIT_XERR_GO(0);
	} else {
		XTVFS_UNIT_XERR_GO(0 == ret);
	}

	for (i = 0 ; i < s_number_of_suites; i++) {
		
		slen = strlen(s_suite_names[i]);
		if ((glen + slen + 2) > (sizeof(buff)-1) ) {
			printf("group name + suite name is too long\n");
			XTVFS_UNIT_XERR_GO(0);
		}
		sprintf(buff + glen, "%s, ", s_suite_names[i]);
		slen += 2;
		
		ret = read_names(s_suite_names[i],s_test_names,&s_number_of_tests);
		if (1 == ret) {
			printf("Failed to open the file %s\n", buff);
			XTVFS_UNIT_XERR_GO(0);
		} else {
			XTVFS_UNIT_XERR_GO(0 == ret);
		}

		for (j = 0 ; j < s_number_of_tests; j++) {
			tlen = strlen(s_test_names[j]);
			if ((glen + slen + tlen + 1) > (sizeof(buff)-1)){
				printf("group name + suite name + test name is too long\n");
				XTVFS_UNIT_XERR_GO(0);
			}
			sprintf(buff + glen + slen, "%s\n", s_test_names[j]);
			printf(buff);
		}
	}
	return_code = 0 ; 
XTVFS_UNIT_EXIT_POINT:
	return return_code; 

}


