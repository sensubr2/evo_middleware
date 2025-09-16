/*****************************************************************************\
  Copyright (C) 2006  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

\*****************************************************************************/


/**********************************************\
\INCLUDE FILES
\**********************************************/

/* system include files */
#include <stdio.h>
#include <math.h>
#include <string.h>

#include <stdarg.h>

/* project include files */
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "xtvser_common.h"

#include "xdat.h"
#include "general.h"
#include "engine.h"
#include "log.h"
#include "tests.h"

#ifdef XTVSER_CONFIG_XDAT_ON
/**********************************************\
\DEFINITIONS
\**********************************************/

XDEBUG_DEFINE_FILE("log.c",XDAT)

#define MIN(a,b)    ((a)>(b) ? (b) : (a))

/**********************************************\
\CONSTANTS
\**********************************************/

/* Indexes into the XDAT_Results Array */
#define COMPONENT 0
#define RESULT    1
#define PRIVATE   2

#define XTVFS_INIT_TESTS_LOG_SIZE  1000
#define REGULAR_TESTS_LOG_SIZE     2000
#define DISK_SCAN_TEST_LOG_SIZE    2000

/**********************************************\
\VARIABLES
\**********************************************/
/* Removed due to warning. Intended for use in indentifying the "short status code" */
/* static XULONG   XDAT_Version = 2; */

/* Initialize at compile time to not run. Since we don't know the exact size, we'll do it with a clever trick */
#undef XDAT_TEST
#define XDAT_TEST(c,t) {E_XDAT_COMPONENT_##c,(XULONG) XDAT_STATUS_NOT_RUN,0u},
 /* Two columns: test & result */
static XULONG   XDAT_Results[][3] = {
	{E_XDAT_COMPONENT_FIRST, (XULONG) XDAT_STATUS_NOT_RUN, 0u},	/* This row is never used */
#include "xdat_config_tests.h"
	/* Loop */
	{E_XDAT_COMPONENT_FIRST, (XULONG) XDAT_STATUS_NOT_RUN, 0u},
	/* Last */
	{E_XDAT_COMPONENT_FIRST, (XULONG) XDAT_STATUS_NOT_RUN, 0u}
};

#undef XDAT_TEST
#define XDAT_TEST(c,t) {""},

static char     XDAT_Summary[][XDAT_TEST_SUMMARY_TEXT_LENGTH] = {
	{""},																					 /* This row is never used */
#include "xdat_config_tests.h"
	/* Loop */
	{""},
	/* Last */
	{""}
};

/* Debug on Demand (Shuly) */
#if 0
char            XTVFS_INIT_TESTS_LOG[XTVFS_INIT_TESTS_LOG_SIZE][XDAT_LOG_LINE_SIZE];
char            REGULAR_TESTS_LOG[REGULAR_TESTS_LOG_SIZE][XDAT_LOG_LINE_SIZE];
char            DISK_SCAN_TEST_LOG[DISK_SCAN_TEST_LOG_SIZE][XDAT_LOG_LINE_SIZE];

static XULONG   g_XTVFS_Init_Tests_Log_Next = 0;
static XULONG   g_Regular_Tests_Log_Next = 0;
static XULONG   g_Disk_Scan_Test_Log_Next = 0;
#endif

/**********************************************\
\FUNCTIONS PROTOTYPES
\**********************************************/

/**********************************************\
\FUNCTIONS BODIES
\**********************************************/

/*============================================================================*/
PUBFUNC XSTATUS XDAT_LOG_Init(void)
{
    XDEBUG_DEFINE_FUNC(XDAT_LOG_Init)


	// xdebug_define_func_info ("XDAT_LOG_Init");

	XDEBUG_LOW_REPORT_0(XDEBUG_NO_STACK_CK_FLAG, "Initializing XDAT_LOG\n");

	XDEBUG_LOW_REPORT_0(XDEBUG_NO_STACK_CK_FLAG, "Initialized\n");
	return XSTATUS_OK;
}

#if 0
/*============================================================================*/
PUBFUNC XSTATUS XDAT_LOG_GetSummary(_out_ XLONG * status, _out_ char *string)
{
	// xdebug_define_func_info ("XDAT_LOG_GetSummary");

	int             cur_test;
	int             cur_digit = 6;
	int             cur_pos = 0;
	int             ix = 0;
	XLONG           value_temp;

	/* array of digits - up to base 36 */
	char            digits[] = { "0123456789abcdefghijkLmnopqrstuvwxyz" };

	*status = 0;

	/* Header: two bits to indicate version */
	*status |= (XDAT_Version % 4) << 29;

	/* Prepare the remaining 29 bits of data */
	/* Default is 1 bit per status */
	for (cur_test = E_XDAT_TEST_FIRST + 1; cur_test < E_XDAT_TEST_LAST; cur_test++) {
		switch (cur_test) {
		default:
			if ((XDAT_Results[cur_test][RESULT] != XDAT_STATUS_PASS) && (XDAT_Results[cur_test][RESULT] != XDAT_STATUS_NOT_RUN)) {
				*status |= (unsigned int) (0x01 << cur_test);
			}
		}
	}
	XDEBUG_LOW_REPORT_1("Raw Summary is 0x%X\n", *status);

	/* Convert to base 36 */
	value_temp = *status;
	while (cur_digit) {
		ix = (int) pow(36, --cur_digit);
		string[cur_pos++] = (char) digits[value_temp / ix];
		value_temp %= ix;
	}
	string[cur_pos] = '\0';
	XDEBUG_LOW_REPORT_1("In Base 36, we have %s\n", string);

	return XSTATUS_OK;
}

#endif
/*============================================================================*/
PUBFUNC XSTATUS XDAT_LOG_SetTestText(_in_ XDAT_TEST test, _in_ char *format, ...)
{
    XDEBUG_DEFINE_FUNC(XDAT_LOG_SetTestText)
	// xdebug_define_func_info ("XDAT_LOG_SetTestText");

	char            buffer[XDAT_LOG_LINE_SIZE];
	va_list         argp;
	int             bytes_written;

	CHECK_INIT;

	va_start(argp, format);
	bytes_written = vsprintf(buffer, format, argp);
	va_end(argp);

	if (bytes_written >= XDAT_TEST_SUMMARY_TEXT_LENGTH) {
		XDEBUG_WARNING_3(XDEBUG_NO_STACK_CK_FLAG, "Test text for %s was longer than the maximum permitted (%d > %d)!\n", XDAT_test_names[test], bytes_written, XDAT_TEST_SUMMARY_TEXT_LENGTH);
		buffer[XDAT_TEST_SUMMARY_TEXT_LENGTH] = '\0';
	}

	strncpy(XDAT_Summary[test], buffer, XDAT_TEST_SUMMARY_TEXT_LENGTH);

	return XSTATUS_OK;
}

/*============================================================================*/
PUBFUNC XSTATUS XDAT_LOG_GetTestText(_in_ XDAT_TEST test, _out_ char *text)
{
    XDEBUG_DEFINE_FUNC(XDAT_LOG_GetTestText)
	// xdebug_define_func_info ("XDAT_LOG_GetTestText");

	CHECK_INIT;

	strncpy(text, XDAT_Summary[test], XDAT_TEST_SUMMARY_TEXT_LENGTH);

	return XSTATUS_OK;
}

/*============================================================================*/
PUBFUNC XSTATUS XDAT_LOG_SetTestResult(_in_ XDAT_TEST test, _in_ XDAT_STATUS status, _in_ XULONG private_data)
{
    XDEBUG_DEFINE_FUNC(XDAT_LOG_SetTestResult)
	// xdebug_define_func_info ("XDAT_LOG_SetTestResult");

	CHECK_INIT;

//  XDEBUG_LOW_REPORT_4(XDEBUG_NO_STACK_CK_FLAG, "Test %d (%s), Result 0x%X, Private 0x%X\n", test, XDAT_test_names[test], status, private_data);

	XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, test, E_XDAT_LOG_LEVEL_TRACE, "Test %d (%s), Result 0x%X, Private Data 0x%X", test, XDAT_test_names[test], status, private_data);

	XDAT_Results[test][RESULT] = status;
	XDAT_Results[test][PRIVATE] = private_data;

	/* CHANGEME */
	/* Set the system status based on the latest result */
#if 0
case E_XDAT_TEST_XTVFS_TEST_32768:
	XDAT_Set_RECORD_LED();
	break;
case E_XDAT_TEST_XTVFS_TEST_2:
	status = XDAT_Set_SPIN_LEDS(LED_PATTERN_REWIND1);
	break;
case E_XDAT_TEST_XTVFS_TEST_100:
	status = XDAT_Set_SPIN_LEDS(LED_PATTERN_REWIND2);
#endif

	return XSTATUS_OK;
}

/*============================================================================*/
PUBFUNC XSTATUS XDAT_LOG_GetTestResult(_in_ XDAT_TEST test, _out_ XDAT_COMPONENT * component, _out_ XDAT_STATUS * status, _out_ XULONG * private_data)
{
	// xdebug_define_func_info ("XDAT_LOG_GetTestResult");

	CHECK_INIT;

	*status = (XDAT_STATUS) XDAT_Results[test][RESULT];
	*component = (XDAT_COMPONENT) XDAT_Results[test][COMPONENT];
	*private_data = XDAT_Results[test][PRIVATE];
	//Removed b/c it was too much
	// XDEBUG_LOW_REPORT_5("Component %d (%s), Test %d (%s), Result 0x%X\n",*component,XDAT_component_names[*component],test,XDAT_test_names[test],*result);
	return XSTATUS_OK;
}

/*============================================================================*/
PUBFUNC XSTATUS XDAT_LOG_PrintResults(void)
{
    XDEBUG_DEFINE_FUNC(XDAT_LOG_PrintResults)
	// xdebug_define_func_info ("XDAT_LOG_PrintResults");

	int             cur_test;
	XDAT_COMPONENT  component;
	XDAT_STATUS     result;
	char            result_str[11];	/* 0x12345678 = 11 characters */
	XULONG          private_data;
	char            text[XDAT_TEST_SUMMARY_TEXT_LENGTH];
#ifndef XDAT_PRINT_NOT_RUN
	XBOOL           skip;
#endif

	CHECK_INIT;

	XDEBUG_ERROR_0(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "\n\n");
	XDEBUG_ERROR_0(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");
	XDEBUG_ERROR_0(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "@@ Begin XDAT Test Summary @@\n");
	XDEBUG_ERROR_0(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");
	XDEBUG_ERROR_0(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "@@   Test               | Component  |  Result    | Private    | Summary \n");
	XDEBUG_ERROR_0(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "@@======================|============|============|============|==============================\n");

	for (cur_test = E_XDAT_TEST_FIRST + 1; cur_test < E_XDAT_TEST_LAST; cur_test++) {
		skip = XFALSE;
		XDAT_LOG_GetTestResult((XDAT_TEST) cur_test, &component, &result, &private_data);
		XDAT_LOG_GetTestText((XDAT_TEST) cur_test, text);
		switch (result) {
		case XDAT_STATUS_PASS:
			sprintf(result_str, "Pass      ");
			break;
		case XDAT_STATUS_WARN:
			sprintf(result_str, "Warn      ");
			break;
		case XDAT_STATUS_FAIL:
			sprintf(result_str, "Fail      ");
			break;
		case XDAT_STATUS_NOT_RUN:
			sprintf(result_str, "Not Run   ");
#ifndef XDAT_PRINT_NOT_RUN
			skip = XTRUE;
#endif
			break;
		default:
			sprintf(result_str, "0x%08X", (int) result);
		}
#ifndef XDAT_PRINT_NOT_RUN
		if (!skip) {
#endif
			XDEBUG_ERROR_5(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "@@ %-20s | %-10s | %s | 0x%08X | %s\n", XDAT_test_names[cur_test], XDAT_component_names[component], result_str, private_data, text);
#ifndef XDAT_PRINT_NOT_RUN
		}
#endif

	}
	XDEBUG_ERROR_0(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");
	XDEBUG_ERROR_0(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "@@ End XDAT Test Summary   @@\n");
	XDEBUG_ERROR_0(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");
	XDEBUG_ERROR_0(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "\n\n");
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_Store2(_in_ XDAT_COMPONENT component, _in_ XDAT_TEST test, _in_ XDAT_LOG_LEVEL level, _in_ char *format, ...)
{
    XDEBUG_DEFINE_FUNC(XDAT_LOG_Store2)
	// xdebug_define_func_info ("XDAT_LOG_Store2");
	char            buffer[XDAT_LOG_LINE_SIZE];
	va_list         argp;
	int             bytes_written;
	static XBOOL    XDEBUG_Started = XFALSE;

	CHECK_INIT;

	/* For platforms such as Foxtel, we need to manually initilize XDEBUG. In any event, this is a harmless idea, and we can begin to get debug earlier */
	if (!XDEBUG_Started) {
#if defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2)
		/* Foxtel requires a driver initialization before anything can be printed */
		COM_init();
#endif
		XTVServicesMWDebugInit();
		XDEBUG_Start();
		XDEBUG_Started = XTRUE;
	}

	va_start(argp, format);
	bytes_written = vsprintf(buffer, format, argp);
	XDEBUG_ASSERT(bytes_written <= XDAT_LOG_LINE_SIZE);
	va_end(argp);

	// Log should be stored for XTVFS Init test so the XDAT_Store_Debug is always called
#ifdef XDAT_DEBUG_ON_DEMAND
	XDAT_Store_Debug(component, test, buffer);
#endif

#if !defined(XDAT_DEBUG_ON_DEMAND) | defined(XDAT_DEBUG_TO_XDEBUG)
	switch (level) {
	case E_XDAT_LOG_LEVEL_TRACE:
		XDEBUG_ERROR_3(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "@@ - | C:%-10s T:%-20s > %s\n", XDAT_component_names[component], XDAT_test_names[test], buffer);
		break;
	case E_XDAT_LOG_LEVEL_WARN:
		XDEBUG_ERROR_3(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "@@ * | C:%-10s T:%-20s > %s\n", XDAT_component_names[component], XDAT_test_names[test], buffer);
		break;
	case E_XDAT_LOG_LEVEL_ERR:
		XDEBUG_ERROR_3(XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "@@ ! | C:%-10s T:%-20s > %s\n", XDAT_component_names[component], XDAT_test_names[test], buffer);
		break;
	default:
		XDEBUG_ERROR_4(XDEBUG_NO_STACK_CK_FLAG, "Invalid trace level %d: Message: C:%s T:%s\t%s\n", level, XDAT_component_names[component], XDAT_test_names[test], buffer);
		break;
	}

#endif											 /* !defined(XDAT_DEBUG_ON_DEMAND) | defined(XDAT_DEBUG_TO_XDEBUG) */

	return XSTATUS_OK;
}

#if 0

/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_Store(_out_ XLONG * handle, _out_ XLONG * test_handle, _in_ XDAT_COMPONENT component, _in_ XDAT_TEST test, _in_ XDAT_LOG_LEVEL level, _in_ char *format, ...)
{
	// xdebug_define_func_info ("XDAT_LOG_Store");
	char            buffer[XDAT_LOG_LINE_SIZE];
	va_list         argp;
	int             bytes_written;

	CHECK_INIT;

	va_start(argp, format);
	bytes_written = vsprintf(buffer, format, argp);
	XDEBUG_ASSERT(bytes_written <= XDAT_LOG_LINE_SIZE);
	va_end(argp);

	// Log should be stored for XTVFS Init test so the XDAT_Store_Debug is always called
#ifdef XDAT_DEBUG_ON_DEMAND
	XDAT_Store_Debug(component, test, buffer);
#endif

#if !defined(XDAT_DEBUG_ON_DEMAND) | defined(XDAT_DEBUG_TO_XDEBUG)
	switch (level) {
	case E_XDAT_LOG_LEVEL_TRACE:
		XDEBUG_LOW_REPORT_3("C:%s T:%s\t%s\n", XDAT_component_names[component], XDAT_test_names[test], buffer);
		break;
	case E_XDAT_LOG_LEVEL_WARN:
		XDEBUG_WARNING_3("%C:%s T:%s\t%s\n", XDAT_component_names[component], XDAT_test_names[test], buffer);
		break;
	case E_XDAT_LOG_LEVEL_ERR:
		XDEBUG_ERROR_3("%C:%s T:%s\t%s\n", XDAT_component_names[component], XDAT_test_names[test], buffer);
		break;
	default:
		XDEBUG_ERROR_4("Invalid trace level %d: Message: C:%s T:%s\t%s\n", level, XDAT_component_names[component], XDAT_test_names[test], buffer);
		break;
	}

#endif											 /* !defined(XDAT_DEBUG_ON_DEMAND) | defined(XDAT_DEBUG_TO_XDEBUG) */

	/* Not yet supported */
	*handle = -1;
	*test_handle = -1;

	return XSTATUS_OK;
}
#endif
/*FIXME: header */
#ifdef XDAT_DEBUG_ON_DEMAND
PRVFUNC void XDAT_LOG_StoreDebug(_in_ XDAT_COMPONENT component, _in_ XDAT_TEST test, _in_ char *buffer)
{
	return;
	switch (test) {
	case E_XDAT_TEST_XTVFS_INIT_LOW:
	case E_XDAT_TEST_XTVFS_INIT:

		sprintf(XTVFS_INIT_TESTS_LOG[g_XTVFS_Init_Tests_Log_Next], "C:%s T:%s\t%s\n", XDAT_component_names[component], XDAT_test_names[test], buffer);

		g_XTVFS_Init_Tests_Log_Next++;
		if (g_XTVFS_Init_Tests_Log_Next == XTVFS_INIT_TESTS_LOG_SIZE) {
			g_XTVFS_Init_Tests_Log_Next = 0;
		}
		break;
	case E_XDAT_TEST_NEWDB_TEST1:
	case E_XDAT_TEST_XTVFS_TEST_32768:
	case E_XDAT_TEST_XTVFS_TEST_2:
		sprintf(XTVFS_INIT_TESTS_LOG[g_XTVFS_Init_Tests_Log_Next], "C:%s T:%s\t%s\n", XDAT_component_names[component], XDAT_test_names[test], buffer);

		g_XTVFS_Init_Tests_Log_Next++;
		if (g_XTVFS_Init_Tests_Log_Next == XTVFS_INIT_TESTS_LOG_SIZE) {
			g_XTVFS_Init_Tests_Log_Next = 0;
		}
		break;
	case E_XDAT_TEST_XTVFS_TEST_100:

		sprintf(DISK_SCAN_TEST_LOG[g_Disk_Scan_Test_Log_Next], "C:%s T:%s\t%s\n", XDAT_component_names[component], XDAT_test_names[test], buffer);

		g_Disk_Scan_Test_Log_Next++;
		if (g_Disk_Scan_Test_Log_Next == DISK_SCAN_TEST_LOG_SIZE) {
			g_Disk_Scan_Test_Log_Next = 0;
		}
		break;
	default:
		sprintf(REGULAR_TESTS_LOG[g_Regular_Tests_Log_Next], "C:%s T:%s\t%s\n", XDAT_component_names[component], XDAT_test_names[test], buffer);

		g_Regular_Tests_Log_Next++;
		if (g_Regular_Tests_Log_Next == REGULAR_TESTS_LOG_SIZE) {
			g_Regular_Tests_Log_Next = 0;
		}

		break;
	}																							 /* switch */

}
#endif

#ifdef XDAT_DEBUG_ON_DEMAND
/*============================================================================*/
PUBFUNC void XDAT_Empty_Debug(XDAT_LOG_TYPE log_type)
{

	// xdebug_define_func_info ("XDAT_Empty_Debug");
	XULONG          i;
	XDEBUG_LOW_REPORT_1(" XDAT_Empty_Debug for log_type = %d\n  ", log_type);
	switch (log_type) {
	case XDAT_REGULAR_TESTS_LOG:
		for (i = 0; i < MIN(REGULAR_TESTS_LOG_SIZE, g_Regular_Tests_Log_Next); i++) {
			sprintf(DISK_SCAN_TEST_LOG[i], "\0");
		}
		g_Regular_Tests_Log_Next = 0;

		break;
	case XDAT_DISK_SCAN_TEST_LOG:
		for (i = 0; i < MIN(REGULAR_TESTS_LOG_SIZE, g_Disk_Scan_Test_Log_Next); i++) {
			sprintf(DISK_SCAN_TEST_LOG[i], "\0");
		}
		g_Disk_Scan_Test_Log_Next = 0;
		break;
	default:
		break;
	}

}
#endif

#ifdef XDAT_DEBUG_ON_DEMAND
/*============================================================================*/
PUBFUNC void XDAT_Print_Debug(XDAT_LOG_TYPE log_type)
{
	// xdebug_define_func_info ("XDAT_Print_Debug");
	XULONG          i = 0;
	XSTATUS         status = 0;
	int             x = XDAT_REGULAR_TESTS_LOG;

	status = XDAT_LOG_PrintResults();

	XDEBUG_LOW_REPORT_2(" XDAT_Print_Debug for log_type = %d\n  x=%d ", log_type, x);
	switch (log_type) {
	case XDAT_REGULAR_TESTS_LOG:

		/* print the XTVFS INIT Tests Log */

		XDEBUG_LOW_REPORT_1(" g_XTVFS_Init_Tests_Log_Next = %d \n", g_XTVFS_Init_Tests_Log_Next);

		for (i = 0; i < MIN(XTVFS_INIT_TESTS_LOG_SIZE, g_XTVFS_Init_Tests_Log_Next); i++) {
			XDEBUG_LOW_REPORT_1(" %s\n", XTVFS_INIT_TESTS_LOG[i]);
			if (i % 100 == 0) {
				X_NDS_OS_Time_Delay(3 * X_NDS_OS_Time_Tick_Per_Sec());

			}
		}

		/* Print the regular tests log */
		XDEBUG_LOW_REPORT_1(" g_Regular_Tests_Log_Next = %d \n", g_Regular_Tests_Log_Next);
		for (i = 0; i < MIN(REGULAR_TESTS_LOG_SIZE, g_Regular_Tests_Log_Next); i++) {
			XDEBUG_LOW_REPORT_1(" %s\n", REGULAR_TESTS_LOG[i]);
			if (i % 100 == 0) {
				X_NDS_OS_Time_Delay(3 * X_NDS_OS_Time_Tick_Per_Sec());

			}
		}
		break;

	case XDAT_DISK_SCAN_TEST_LOG:

		XDEBUG_LOW_REPORT_1(" g_Disk_Scan_Test_Log_Next = %d \n", g_Disk_Scan_Test_Log_Next);
		for (i = 0; i < MIN(DISK_SCAN_TEST_LOG_SIZE, g_Disk_Scan_Test_Log_Next); i++) {
			XDEBUG_LOW_REPORT_1(" %s\n", DISK_SCAN_TEST_LOG[i]);
			if (i % 100 == 0) {
				X_NDS_OS_Time_Delay(3 * X_NDS_OS_Time_Tick_Per_Sec());

			}
		}
		break;

	default:
		break;
	}

}
#endif
#endif											 /* XTVSER_CONFIG_XDAT_ON */
