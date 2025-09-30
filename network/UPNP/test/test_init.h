/*
	Copyright (c) NDS Limited 2010

	P R O P R I E T A R Y & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

#ifndef TEST_INIT_H
#define TEST_INIT_H

#include <stdio.h>
#include <stdlib.h>


#include <Basic.h>
#include <Automated.h>
#ifdef _BSD_OS
#   include <sys/stat.h>
#   include <sys/types.h>
#   include <nds/xstd.h>
#   include <nds/xstore.h>
#endif /* _BSD_OS */

#include <diag_log.h>
#include "diag.h"

#include "memman_api.h"
#include <system_common.h>
#include "upnp_test_logs.h"
#include "osport.h"
#include "non_posix_subset_functions.h"
#include <pthread.h>


#include "upnp.h"
#include "upnpconfig.h"
#if UPNP_HAVE_TOOLS
#	include "upnptools.h"
#endif

/* thread pool for UPnP tests*/
extern MEMMAN_API_MemoryPoolHandle *g_UPNP_TEST_mem_pool;

/*Fusion SYSTEMUTIL context for the tests*/
extern SYSTEMUTIL_CTX_Context g_UPNP_test_context;


/** @brief add some test status codes */
#define UPNP_TEST_STATUS_OK        0U
#define UPNP_TEST_STATUS_ERROR     1U



/* Alloc and free functions*/
void * upnp_tests_malloc ( size_t size );
void upnp_tests_free ( void * ptr );
char* upnp_tests_strdup( const char* s);


/* UPNP test methods*/
void test_upnp_API(void);
void test_upnp_Bad_Parameter(void);
void test_upnp_Bad_Service(void);
void test_upnp_Out_Of_Memory(void);
void test_upnp_Bad_Xml_Description(void);

/* UPNPTOOLS test methods*/
void test_upnptools_API(void);
void test_upnptools_Error_Code(void);


/* GCOV compliance calls*/
void gcov_compliance(void);

void printmempool(void);

/* UPnP use case entry functions*/
void use_case_main(void);
void upnp_use_case_1_client_1_device(void);
void upnp_use_case_2_clients_1_device(void);
void upnp_use_case_bad_SID(void);
void upnp_use_case_synchronous_API(void);
void upnp_use_case_subscription_storm(void);
void upnp_use_case_subscribe_and_unsubscribe(void);
void upnp_use_case_subscription_autorenewal(void);
void upnp_use_case_bad_action(void);
void upnp_use_case_1_client_2_devices(void);
void upnp_use_case_alias_testing(void);
void upnp_use_case_deprecated_API(void);
void upnp_use_case_obsolete_client(void);

void use_case_w_dummy_server_soap_requests(void);
void use_case_w_dummy_server_gena_requests(void);
void use_case_w_dummy_server_gena_notifications(void);
void use_case_w_dummy_server_chunked_responses(void);

void use_case_w_dummy_client_gena_requests(void);
void use_case_w_dummy_client_soap_actions(void);
void use_case_w_dummy_client_filtering_option_test(void);
void use_case_w_dummy_client_soap_fuzzing(void);
void use_case_w_dummy_server_soap_requests_timeout(void);
void use_case_w_dummy_client_gena_malicious_callback(void);

void use_case_w_dummy_client_stressed_ssdp(void);

/* UPnP Private API */
void test_osport(void);
void test_statcodes(void);
void test_uri(void);
void test_webserver(void);
void test_linkedlist(void);
void test_servicetable(void);
void test_threadpool(void);
void test_gena(void);
void test_ssdp(void);
void test_urlconfig(void);
void test_membuffer(void);
void test_miniserver(void);
void test_http(void);

#endif

