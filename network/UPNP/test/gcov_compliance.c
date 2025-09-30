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

#include "test_init.h"

/* aim of this C file = improving the quality
 * of the upnp component by testing the
 * maximum of branches inside non open source functions (COMMON section)
 */

void gcov_compliance(void)
{

	int ret = 0;
	const char test_char[]="testtest";
	const char test_char2[]="test";

	/* test of the ixml api */
	UPNP_TESTS_LOG_FN_ENTRY("gcov_compliance");

/* *************************************************************************************************************************
 * Startup/Shutdown
 * *********************************************************************************************************************** */
	osport_term();
	(void)osport_init();


/* *************************************************************************************************************************
 * Mutexes
 * *********************************************************************************************************************** */

	/* comments because pb with DIAG traces inside osport_mutex_init */

/*	ret = osport_mutex_init(&p_mutex,memory,g_UPNP_TEST_mem_pool);

	ret = osport_mutex_lock(&p_mutex);

	ret = osport_mutex_unlock(&p_mutex);

	ret = osport_mutex_destroy(&p_mutex);*/

	/*MISRA*/
	ret = ret;

/* *************************************************************************************************************************
 * no_posix_subset_functions
 * *********************************************************************************************************************** */
	(void)no_posix_strcasestr(test_char,test_char2);

	(void)no_posix_strrchr(test_char2, 116);
	osport_term();

	/* test of the ixml api */
	UPNP_TESTS_LOG_FN_EXIT(0);

	return;
}
