/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/**************************************************************************
**
** Copyright (c) 2006 R�mi Turboult <r3mi@users.sourceforge.net>
** All rights reserved.
**
** Redistribution and use in source and binary forms, with or without
** modification, are permitted provided that the following conditions are met:
**
** * Redistributions of source code must retain the above copyright notice,
** this list of conditions and the following disclaimer.
** * Redistributions in binary form must reproduce the above copyright notice,
** this list of conditions and the following disclaimer in the documentation
** and/or other materials provided with the distribution.
** * Neither name of Intel Corporation nor the names of its contributors
** may be used to endorse or promote products derived from this software
** without specific prior written permission.
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
** "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
** LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
** A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL INTEL OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
** EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
** PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
** PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
** OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
** NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
** SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
**
*************************************************************************/


#include "test_init.h"
#include "systemconfig.h"
LINT_ERRORS_ONLY
#include "system_common.h"
LINT_RESTORE

/**
 * \brief		Diag segment for all messages in this component library.
 */
DIAG_LOG_uiSegmentId_t 			g_upnp_diag_tests;

/**
 * \brief		memory pool for the UPnP tests
 */
MEMMAN_API_MemoryPoolHandle *g_UPNP_TEST_mem_pool;

/*Fusion SYSTEMUTIL context for the tests*/
SYSTEMUTIL_CTX_Context g_UPNP_test_context;

#define UPNP_TEST_CONFIG_FILE_NAME "libupnp_test.cfg"
#define UPNP_TEST_MEMORY_POOL_SECTION_NAME "MEMORY_CONFIGURATION"
#define UPNP_TEST_POOL_NAME "POOL_NAME"
#define UPNP_TEST_POOL_SIZE "POOL_SIZE"
#define UPNP_TEST_POOL_FLAGS "POOL_FLAGS"

typedef void (*PtrFctTest_t)(void);

typedef struct ItemTest_Tag {
	PtrFctTest_t PtrFct;
	char *Title;
} ItemTest_t;

ItemTest_t ListUnitPrivateTests[] = {
		{ test_osport, 		"0.0 Test osport"},
		{ test_statcodes, 	"0.1 Test statcodes"},
		{ test_uri, 		"0.2 Test uri"},
		{ test_webserver, 	"0.3 Test webserver"},
		{ test_linkedlist, 	"0.4 Test linkedlist"},
		{ test_servicetable,"0.5 Test servicetable"},
		{ test_threadpool, 	"0.6 Test threadpool"},
		{ test_gena, 		"0.7 Test gena"},
		{ test_ssdp, 		"0.8 Test ssdp"},
		{ test_urlconfig, 	"0.9 Test urlconfig"},
		{ test_membuffer, 	"0.10 Test membuffer"},
		{ test_miniserver, 	"0.11 Test miniserver"},
		{ test_http, 		"0.12 Test http"},
};

ItemTest_t ListUnitTests[] = {
		{ test_upnp_API,				"1.0 Test Upnp API"},
		{ test_upnp_Bad_Parameter, 		"1.1 Test Upnp Error Codes" },
		{ test_upnp_Out_Of_Memory, 		"1.2 Test Upnp Out Of Memory" },
		{ test_upnp_Bad_Service, 		"1.3 Test Upnp Bad Service" },
		{ test_upnp_Bad_Xml_Description,"1.4 Test Upnp Bad XML Description" },
};

ItemTest_t ListUseCasesTests[] = {
		{upnp_use_case_1_client_1_device, "2.0 UPnP nominal use case"},
		{upnp_use_case_2_clients_1_device, "2.1 UPnP nominal 2 clients use case"},
	    {upnp_use_case_1_client_2_devices, "2.2 UPnP nominal 2 devices use case"},
	    {upnp_use_case_obsolete_client, "2.3 UPnP use case testing device compatibility with inferior version client"},
	    {upnp_use_case_deprecated_API, "2.4 UPnP use case using GET_VAR_STATUS deprecated API"},
		{upnp_use_case_synchronous_API, "2.5 UPnP synchronous SOAP API testing use case"},
	    {upnp_use_case_alias_testing, "2.6 UPnP use case testing description buffer aliases"},
		{upnp_use_case_subscription_storm, "3.0 UPnP Subscription storm use case"},
		{upnp_use_case_subscribe_and_unsubscribe, "3.1 UPnP Subscription And Unsubscription sequences use case"},
		{upnp_use_case_subscription_autorenewal, "3.2 UPnP subscription auto renewal use case"},
		{upnp_use_case_bad_action, "4.0 UPnP Non existing action request use case"},
	    {upnp_use_case_bad_SID, "4.1 UPnP Bad SID testing use case"},
		{use_case_w_dummy_server_gena_requests, "5.0 UPnP use case with dummy server : gena requests"},
		{use_case_w_dummy_server_gena_notifications, "5.1 UPnP use case with dummy server : gena notifications"},
		{use_case_w_dummy_server_soap_requests, "5.2 UPnP use case with dummy server : soap requests"},
	    {use_case_w_dummy_server_chunked_responses, "5.3 UPnP use case with dummy server : chunked responses"},
		{use_case_w_dummy_client_gena_requests, "6.0 UPnP use case with dummy client gena requests"},
		{use_case_w_dummy_client_soap_actions, "6.1 UPnP use case with dummy client soap actions"},
		{use_case_w_dummy_client_soap_fuzzing, "6.2 UPnP use case with dummy client soap fuzzing"},
		{use_case_w_dummy_server_soap_requests_timeout, "6.3 UPnP use case with dummy client soap actions timeout"},
		{use_case_w_dummy_client_stressed_ssdp, "6.4 UPnP use case with dummy stressed ssdp client"},
#ifdef SECURITY_TESTING
		{use_case_w_dummy_client_gena_malicious_callback, "7.0 UPnP use case with malicious GENA callback URL"},
#endif
#ifdef BSKYB_USERAGENT_FILTERING_MANUAL_TEST
		{use_case_w_dummy_client_filtering_option_test, "8.0 UPnP use case testing filtering of requests without user agents"},
#endif
};


static SYSTEM_STATUS UPNP_Test_ConfigureDiag(void);

static SYSTEM_STATUS cunit_init(void);
static int upnp_tests_initialise(void);
static int upnp_tests_terminate(void);
static SYSTEM_STATUS upnp_cunit_mount(DIAG_LOG_uiSegmentId_t ulMWPDiagSegment);

void printmempool(void)
{
	uint32_t memsize;

    UPNP_TESTS_LOG_FN_ENTRY("printmempool");
	memsize = MEMMAN_API_GetMemorySizeP(g_UPNP_TEST_mem_pool, MEMMAN_API_MemInfoPoolFreeSize);
	UPNP_TESTS_LOG_INFO((" - memsize = %u\n",memsize));
	UPNP_TESTS_LOG_FN_EXIT(0);
    return;

}

static SYSTEM_STATUS upnp_cunit_mount(DIAG_LOG_uiSegmentId_t ulMWPDiagSegment)
{

    SYSTEM_STATUS l_status = UPNP_TEST_STATUS_OK;

#ifdef _BSD_OS
    XStorePartitionInfo x_partition_info;
    XStoreMountPoint    x_mount_point;
#endif
    DIAG_DECLARE_FUNCTION("upnp_cunit_mount");
    DIAG_LOG_FN_ENTRY(ulMWPDiagSegment);

#ifdef _BSD_OS
    mkdir("/mnt", 0777);
    mkdir("/mnt/plugfs", 0777);

    x_partition_info.device.name = "";
    x_partition_info.device.length = 0;
    x_partition_info.type = XSTORE_FS_MHPLUGFS;
    memset(x_mount_point, 0, _POSIX_PATH_MAX);
    strncpy(x_mount_point,"/mnt/plugfs",strlen("/mnt/plugfs"));

    if (xstore_mount_partition(x_mount_point, &x_partition_info, 0, NULL ) < 0)
    {
        DIAG_LOG_FATAL(ulMWPDiagSegment,
                    ("xstore_mount_partition failed with %#lx.",
                     errno));
        l_status = UPNP_TEST_STATUS_ERROR ;
    }
    else
    {
        DIAG_LOG_INFO(ulMWPDiagSegment,
                    ("xstore_mount_partition succeeds."));
    }
#endif /* _BSD_OS */

    DIAG_LOG_FN_EXIT(ulMWPDiagSegment, l_status);
    return l_status;
}

static int upnp_tests_initialise(void)
{
	int a, b, c;

	/*
	 * Check library version (and formats)
	 */
	printf ("\n");
	
	printf ("UPNP_VERSION_STRING = \"%s\"\n", UPNP_VERSION_STRING);
	printf ("UPNP_VERSION_MAJOR  = %d\n",	  UPNP_VERSION_MAJOR);
	printf ("UPNP_VERSION_MINOR  = %d\n",	  UPNP_VERSION_MINOR);
	printf ("UPNP_VERSION_PATCH  = %d\n",	  UPNP_VERSION_PATCH);
	/*printf ("UPNP_VERSION        = %d\n",	  UPNP_VERSION);*/
	
	if ( (sscanf (UPNP_VERSION_STRING, "%d.%d.%d", &a, &b, &c) != 3) ||
	     (a != UPNP_VERSION_MAJOR) ||
	     (b != UPNP_VERSION_MINOR) ||
	     (c != UPNP_VERSION_PATCH) ) {
		printf ("** ERROR malformed UPNP_VERSION_STRING\n");
        return -1;
	}

	/*
	 * Check library optional features
	 */
	printf ("\n");
	
#ifdef DEBUG
	printf ("UPNP_HAVE_DEBUG \t= yes\n");
#else
	printf ("UPNP_HAVE_DEBUG \t= no\n");
#endif
	
#if UPNP_HAVE_CLIENT
	printf ("UPNP_HAVE_CLIENT\t= yes\n");
#else
	printf ("UPNP_HAVE_CLIENT\t= no\n");
#endif
	
#if UPNP_HAVE_DEVICE
	printf ("UPNP_HAVE_DEVICE\t= yes\n");
#else
	printf ("UPNP_HAVE_DEVICE\t= no\n");
#endif
	
#if UPNP_HAVE_WEBSERVER
	printf ("UPNP_HAVE_WEBSERVER\t= yes\n");
#else
	printf ("UPNP_HAVE_WEBSERVER\t= no\n");
#endif

#if UPNP_HAVE_TOOLS
	printf ("UPNP_HAVE_TOOLS \t= yes\n");
#else
	printf ("UPNP_HAVE_TOOLS \t= no\n");
#endif

	return 0;

}

static int upnp_tests_terminate(void)
{
    return 0;
}

static SYSTEM_STATUS cunit_init(void)
{

	SYSTEM_STATUS l_ret = UPNP_TEST_STATUS_OK;
    CU_pSuite       l_suite = NULL;
    CU_pTest l_test = NULL;
    int i;

	DIAG_DECLARE_FUNCTION("cunit_init");
    DIAG_LOG_FN_ENTRY(g_upnp_diag_tests);

    if (upnp_cunit_mount(g_upnp_diag_tests) != 0U)
    {
    	UPNP_TESTS_LOG_FATAL(("Initialization of mount plug fs."));
        l_ret = UPNP_TEST_STATUS_ERROR;
        goto end;
    }

    if (CU_initialize_registry() != CUE_SUCCESS)
    {
    	UPNP_TESTS_LOG_FATAL(("Initialization of Test Registry fails: %s.", CU_get_error_msg()));
        l_ret = UPNP_TEST_STATUS_ERROR;
        goto end;
    }

    /****************************************************************************************************/
    /* upnp component unitary private tests suite */
    /****************************************************************************************************/

    l_suite = CU_add_suite( "upnp unitary private tests suite", upnp_tests_initialise, upnp_tests_terminate);

    if (!l_suite)
    {
    	UPNP_TESTS_LOG_FATAL(("CU_add_suite(\"UPNP private test suite\") fails: %s.\n", CU_get_error_msg()));
        l_ret = UPNP_TEST_STATUS_ERROR;
        goto end;
    }

	printf("sizeof unit private tests = %d\n", sizeof(ListUnitPrivateTests));

	for (i = 0; i < sizeof(ListUnitPrivateTests) / sizeof(ListUnitPrivateTests[0]); i++)
	{
		printf("add tests : %s\n", ListUnitPrivateTests[i].Title);
		l_test = CU_add_test(l_suite, ListUnitPrivateTests[i].Title, ListUnitPrivateTests[i].PtrFct);
		if (l_test == NULL)
		{
			CU_cleanup_registry();
			return CU_get_error();
		}
	}

    /****************************************************************************************************/
    /* upnp component unitary tests suite */
    /****************************************************************************************************/

    l_suite = CU_add_suite( "upnp unitary tests suite", upnp_tests_initialise, upnp_tests_terminate);

    if (!l_suite)
    {
    	UPNP_TESTS_LOG_FATAL(("CU_add_suite(\"UPNP test suite\") fails: %s.\n", CU_get_error_msg()));
        l_ret = UPNP_TEST_STATUS_ERROR;
        goto end;
    }

	printf("sizeof unit tests = %d\n",sizeof(ListUnitTests));

	for (i = 0; i < sizeof(ListUnitTests) / sizeof(ListUnitTests[0]); i++)
	{
		printf("add tests : %s\n", ListUnitTests[i].Title);
		l_test = CU_add_test(l_suite, ListUnitTests[i].Title, ListUnitTests[i].PtrFct);
		if (l_test == NULL)
		{
			CU_cleanup_registry();
			return CU_get_error();
		}
	}

    /****************************************************************************************************/
    /* use case for UPnP */
    /****************************************************************************************************/

    l_suite = CU_add_suite( "UPnP use case",upnp_tests_initialise,upnp_tests_terminate);
    if (!l_suite)
    {
        UPNP_TESTS_LOG_FATAL(("CU_add_suite(\"UPnP use case\") fails: %s.\n", CU_get_error_msg()));
        l_ret = UPNP_TEST_STATUS_ERROR;
        goto end;
    }

    printf("sizeof use case tests = %d\n",sizeof(ListUseCasesTests));

	for (i = 0; i < sizeof(ListUseCasesTests) / sizeof(ListUseCasesTests[0]); i++)
	{
		printf("add tests : %s\n", ListUseCasesTests[i].Title);
		l_test = CU_add_test(l_suite, ListUseCasesTests[i].Title, ListUseCasesTests[i].PtrFct);
		if (l_test == NULL)
		{
			CU_cleanup_registry();
			return CU_get_error();
		}
	}

#ifdef _BSD_OS
    CU_set_output_filename("/mnt/plugfs/tests_upnp");
#else /* _BSD_OS */
    CU_set_output_filename("/NDS/tests_upnp");
#endif /* _BSD_OS */

end:

    if (l_ret != 0U)
    {
        CU_cleanup_registry();
    }
    UPNP_TESTS_LOG_FN_EXIT(l_ret);
    return l_ret;
}

static SYSTEM_STATUS UPNP_Test_ConfigureMemory(void)
{

	SYSTEM_STATUS status = UPNP_TEST_STATUS_ERROR;
	SYSTEM_STATUS ret_stat;

	uint8_t pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];
	uint32_t pool_name_len = (uint32_t)MEMMAN_API_MAX_POOL_NAME_LEN;
	uint32_t pool_size, l_pool_flags;
	SYSTEMCONFIG_HANDLE config_handle;


	UPNP_TESTS_LOG_FN_ENTRY("UPNP_Test_ConfigureMemory");


	if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile(UPNP_TEST_CONFIG_FILE_NAME,
													   &config_handle))
	{
		UPNP_TESTS_LOG_FATAL(("Could not open config file"));
	}
	else if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
																  UPNP_TEST_MEMORY_POOL_SECTION_NAME,
																  UPNP_TEST_POOL_NAME,
																  &pool_name_len,
																  (char*)pool_name))
	{
		UPNP_TESTS_LOG_FATAL(("Could not get memory pool name"));
	}
	else if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
																   UPNP_TEST_MEMORY_POOL_SECTION_NAME,
																   UPNP_TEST_POOL_SIZE,
																   &pool_size))
	{
		UPNP_TESTS_LOG_FATAL(("Could not get memory pool size"));
	}
	else if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
																   UPNP_TEST_MEMORY_POOL_SECTION_NAME,
																   UPNP_TEST_POOL_FLAGS,
																   &l_pool_flags))
	{
		UPNP_TESTS_LOG_FATAL(("Could not get memory pool flags"));
	}
	else if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
	{
		UPNP_TESTS_LOG_FATAL(("Could not close config file"));
	}
	else if (MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolCreateP(&g_UPNP_TEST_mem_pool,
			 "UPNP_TESTS", 0U, /* Flags not documented */
			 NULL, (uint32_t)(64*1024),
			 MEMMAN_API_MEMORY_POOL_NO_CHUNK, 0U))
	{
		UPNP_TESTS_LOG_FATAL(("Could not create memory pool"));
	}
	else
	{
		ret_stat = SYSTEMUTIL_CTX_ContextCreate(&g_UPNP_test_context,
		   					(SYSTEMUTIL_CTX_AllocMemFunc)upnp_tests_malloc,
		   					(SYSTEMUTIL_CTX_FreeMemFunc)upnp_tests_free,
		   					NULL,
		   					NULL);
		if(ret_stat != SYSTEMUTIL_STATUS_OK )
		{
			status = UPNP_TEST_STATUS_ERROR;
		}
		else
		{
			status = UPNP_TEST_STATUS_OK;
		}

	}

	UPNP_TESTS_LOG_FN_EXIT(status);
	return status;
}

void * upnp_tests_malloc ( size_t size )
{
	void* rc;
	DIAG_DECLARE_FUNCTION("upnp_tests_malloc");

	rc = MEMMAN_API_AllocStaticP(g_UPNP_TEST_mem_pool, (uint32_t)size );

	if ( rc == NULL )
	{
		UPNP_TESTS_LOG_ERROR(( "Failed to malloc the size %u.", size ) );
	}
#ifdef _MEMORY_USAGE_FULL
    else
    {
    	UPNP_TESTS_LOG_INFO(( "malloc( %u ) = %#x.", size, rc ));
    }
#endif /* _MEMORY_USAGE_FULL */
	return rc;

}


char* upnp_tests_strdup( const char* s )
{
	char* rc;
	size_t len = 0U;


	if ( NULL == s )
	{
		rc = NULL;
	}
	else
	{
		len = strlen( s );

		rc = upnp_tests_malloc( len + 1U );
		if ( rc != NULL )
		{
			strncpy( rc, s , len + 1U);
		}
	}
	return rc;
}


void upnp_tests_free ( void * ptr )
{
	SYSTEM_STATUS rc;
	DIAG_DECLARE_FUNCTION("upnp_tests_free");

#ifdef NDS_NO_CODE_SPECIFIC
    if (ptr == NULL)
    {
        /*
         * In order to track the free null pointer.
         * Replace the assert which corrupt the call stack by
         * a "nicer" signal 8, Arithmetic exception.
         */
        ptr = 0/0;
    }
#endif /* DEBUG */

	rc = MEMMAN_API_FreeStaticP( g_UPNP_TEST_mem_pool, ptr );
	if (!SYSTEM_STATUS_IS_OK(rc))
	{
		UPNP_TESTS_LOG_ERROR(( "Failed to free the pointer \"%#x\": %#x.", ptr, rc ));
	}
#ifdef _MEMORY_USAGE_FULL
    else
    {
        UPNP_TESTS_LOG_INFO(( "free( %#x ).", ptr ));
    }
#endif /* _MEMORY_USAGE_FULL */

}


static void UPNP_Test_MemoryPoolShutDown(void)
{
	SYSTEM_STATUS l_ret;

	DIAG_DECLARE_FUNCTION("UPNP_Test_MemoryPoolShutDown");

	l_ret = SYSTEMUTIL_CTX_ContextDestroy(g_UPNP_test_context);
	if ( !SYSTEM_STATUS_IS_OK(l_ret) )
	{
		UPNP_TESTS_LOG_ERROR(("Failed to destroy context: %#x",l_ret));
	}
	l_ret = MEMMAN_API_MemoryPoolDestroyP( g_UPNP_TEST_mem_pool );
	if ( !SYSTEM_STATUS_IS_OK(l_ret) )
	{
		UPNP_TESTS_LOG_ERROR(("Failed to destroy memory pool: %#x",l_ret) );
	}

	l_ret = MEMMAN_API_Term();
	if ( !SYSTEM_STATUS_IS_OK(l_ret) )
	{
		UPNP_TESTS_LOG_ERROR(("Failed to terminate MEMMAN: %#x",l_ret) );
	}

}

static SYSTEM_STATUS UPNP_Test_ConfigureDiag(void)
{
	SYSTEM_STATUS l_status;

#ifndef DIAG_RELEASE
    char SegName[] = "UPNP_TESTS";
    uint32_t str_length = 0U;
#endif

    DIAG_DECLARE_FUNCTION("UPNP_Test_ConfigureDiag");

    /*launch DIAG server */
	l_status = DIAG_Init();
    if (!SYSTEM_STATUS_IS_OK(l_status))
	{
		printf("WARNING: Failed to init DIAG Server for UPNP_TESTS: %#x", (int) l_status);
		return UPNP_TEST_STATUS_ERROR;
	}

    l_status = DIAG_LOG_Init();

    if (!SYSTEM_STATUS_IS_OK(l_status))
	{
		printf("FATAL: Failed to init DIAG for UPNP_TESTS: %#x", (int) l_status);
		return UPNP_TEST_STATUS_ERROR;
	}

    /* MISRA*/
#ifndef DIAG_RELEASE
    str_length = strlen(SegName);
#endif

    l_status = DIAG_LOG_RegisterTraceSegment( SegName,str_length, NULL, &g_upnp_diag_tests );
	if (!SYSTEM_STATUS_IS_OK(l_status))
	{
		DIAG_LOG_FATAL( g_upnp_diag_tests, ("Failed to register the trace segment of UPNP_TESTS: %#x.", l_status));
		return UPNP_TEST_STATUS_ERROR;
	}

	return UPNP_TEST_STATUS_OK;
}



int main (int argc, char* argv[])
{
	SYSTEM_STATUS l_status;
	DIAG_DECLARE_FUNCTION("main");

	/*Mis ra*/
	argv=argv;

	l_status = UPNP_Test_ConfigureDiag();
	if(!SYSTEM_STATUS_IS_OK(l_status))
	{
	   printf("Failed UPNP_Test_ConfigureDiag");
	}

	if( MEMMAN_API_STATUS_OK != MEMMAN_API_Init() )
	{
		UPNP_TESTS_LOG_ERROR(("Failed MEMMAN_Init \n"));
	    return -1;
	}

	l_status = UPNP_Test_ConfigureMemory();
	if( !SYSTEM_STATUS_IS_OK(l_status) )
	{
		UPNP_TESTS_LOG_WARN(("Failed UPNP_Test_ConfigureMemory"));
	}

	l_status = cunit_init();
    if( !SYSTEM_STATUS_IS_OK(l_status) )
    {
		return -1;
    }

    DIAG_LOG_FN_ENTRY(g_upnp_diag_tests);

    if (CU_list_tests_to_file() != CUE_SUCCESS)
    {
    	UPNP_TESTS_LOG_FATAL(("CU_list_tests_to_file() fails: %s.\n",
                CU_get_error_msg()));
    }
    else
    {
        CU_automated_run_tests();
    }

    CU_cleanup_registry();

    UPNP_TESTS_LOG_FN_EXIT(l_status);

    /* shuts down the mem pool */
    UPNP_Test_MemoryPoolShutDown();

    l_status = DIAG_LOG_Term();
    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        printf("DIAG_LOG_Term passed\n");
    }

    l_status = DIAG_Term();
    if(SYSTEM_STATUS_IS_OK(l_status))
    {
    	printf("DIAG_Term passed\n");
    }

    return (0);
}


