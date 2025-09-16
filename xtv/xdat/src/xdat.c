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
#include <string.h>

/* project include files */
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "xtvser_common.h"
#ifdef XDAT_TASK
#include "xporting.h"
#endif

#include "xdat.h"
#include "xdat_version.h"
#include "general.h"
#include "engine.h"
#include "log.h"

#ifdef XTVSER_CONFIG_XDAT_ON

/**********************************************\
\DEFINITIONS
\**********************************************/

#ifdef XDAT_TASK
typedef enum XDAT_MSG_ {
	E_XDAT_NOTIFY_INTERNAL_RUN_REGULAR_TESTS,
	E_XDAT_NOTIFY_INTERNAL_RUN_DISK_SCAN_TEST,
	E_XDAT_NOTIFY_INTERNAL_PRINT_REGULAR_TESTS_LOG,
	E_XDAT_NOTIFY_INTERNAL_PRINT_DISK_SCAN_TEST_LOG
} XDAT_MSG;
#endif

XDEBUG_DEFINE_VAR(XDAT)
    XDEBUG_DEFINE_FILE("xdat.c",XDAT)
/**********************************************\
\CONSTANTS
\**********************************************/

/**********************************************\
\VARIABLES
\**********************************************/
const char *XDAT_version_str = XTVSER_VERSION_STRING("XDAT", XDAT_VERSION);

XBOOL           XDAT_Initialized = XFALSE;

XBOOL           XDAT_ENGINE_Initialized = XFALSE;

#ifdef XDAT_TASK
static unsigned long XDATProcessHandle;
#endif

/* Arrays with the names of the tests / components */
#define STRINGIFY(x) #x

#undef XDAT_COMP
#define XDAT_COMP(c) STRINGIFY(c),
char           *XDAT_component_names[] = {
	"FIRST",
#include "xdat_config_components.h"
	"LAST"
};

#undef XDAT_TEST
//#define XDAT_TEST(c,t) STRINGIFY(c##_##t),
/* Since this is always printed with the component name, we'll only print the actual test name */
#define XDAT_TEST(c,t) STRINGIFY(t),
char           *XDAT_test_names[] = {
	"FIRST",
#include "xdat_config_tests.h"
	"LOOP",
	"LAST"
};

/**********************************************\
\FUNCTIONS PROTOTYPES
\**********************************************/
#ifdef XDAT_TASK
void            XDAT_Task(void *data);
#endif

void            XDAT_PRINT_REGULAR_LOG_INTERNAL(void);
void            XDAT_PRINT_DISK_SCAN_LOG_INTERNAL(void);
void            XtvfsWriteProtectEnable(int enable);

/**********************************************\
\FUNCTIONS BODIES
\**********************************************/

/*============================================================================*/
PUBFUNC XSTATUS XDAT_Init(void)
{
    XDEBUG_DEFINE_FUNC(XDAT_Init)
	int             iii;

	XDEBUG_LOW_REPORT_1(XDEBUG_NO_STACK_CK_FLAG, "Initializing XDAT version %s\n", XDAT_version_str);

	if (XDAT_Initialized) {
		XDEBUG_WARNING_0(XDEBUG_NO_STACK_CK_FLAG, "XDAT Already Initialized!\n");
		return XSTATUS_ERROR;
	}
    (void) XDEBUG_REGISTER(XDAT,XTRUE,EXTRA_DEBUG,XDAT_version_str,XDEBUG_UNIT_TEST_NONE);
#ifdef XDAT_TASK
	X_NDS_OS_CreateProcess("XDAT", XDAT_Task, X_NDS_OS_PRIORITY_81, 8192, 30, sizeof (XMSG), &XDATProcessHandle);
#endif
	/* Can't be done until the OSGLUE is ready (aka not during the FS) */
	// XDAT_ENGINE_Init ();

	for (iii = E_XDAT_TEST_FIRST; iii < E_XDAT_TEST_LAST; iii++) {
		if (strlen(XDAT_test_names[iii]) >= 20) {
			XDAT_test_names[iii][20] = '\0';
		}
	}

	XDAT_LOG_Init();

	/*Set this before enabling write protect, since they check if we're initialized, etc. */
	XDAT_Initialized = XTRUE;

	/* Replaced with a new API */
//  XTVFS_Set_Write_protect(XTRUE);
	XtvfsWriteProtectEnable(XTRUE);

	XDEBUG_LOW_REPORT_0(XDEBUG_NO_STACK_CK_FLAG, "Initialized\n");

	return XSTATUS_OK;
}

#ifdef XDAT_TASK
/*============================================================================*/
void XDAT_Task(void *data)
/*!<
  \Description: Main Entry point for XTV Task
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	// xdebug_define_func_info("XDAT_Task");
	int             os_stat;
	XMSG            Message;

	/* Forever task loop */
	do {
		os_stat = X_NDS_OS_Get_MessageEx(XDATProcessHandle, (void *) &Message, sizeof (Message));

		if (0 == os_stat) {
			switch (Message.type) {
			case E_XDAT_NOTIFY_INTERNAL_RUN_REGULAR_TESTS:
				XDAT_ENGINE_Run(E_XDAT_TEST_XDAT_REGULAR_TESTS);
				break;
			case E_XDAT_NOTIFY_INTERNAL_RUN_DISK_SCAN_TEST:
				XDAT_ENGINE_Run(E_XDAT_TEST_XTVFS_TEST_100);
				break;
			case E_XDAT_NOTIFY_INTERNAL_PRINT_REGULAR_TESTS_LOG:
				XDEBUG_LOW_REPORT_0("E_XDAT_NOTIFY_INTERNAL_PRINT_REGULAR_TESTS_LOG received ! \n");
				XDAT_PRINT_REGULAR_LOG_INTERNAL();
				break;
			case E_XDAT_NOTIFY_INTERNAL_PRINT_DISK_SCAN_TEST_LOG:
				XDAT_PRINT_DISK_SCAN_LOG_INTERNAL();
				break;
			default:
				break;
			}
		} else
			XDEBUG_WARNING_0("XDAT_Task::X_NDS_OS_Get_MessageEx Failed ! \n");

	} while (1);
}

/*============================================================================*/
PUBFUNC XSTATUS XDAT_RUN_REGULAR_TESTS()
{

	// xdebug_define_func_info("XDAT_RUN_REGULAR_TESTS");
	XMSG            msg;
	XSTATUS         status;

	XDEBUG_LOW_REPORT_0(" was called \n");

	msg.XTYPE = E_XDAT_NOTIFY_INTERNAL_RUN_REGULAR_TESTS;
	status = X_NDS_OS_Send_MessageEx(XDATProcessHandle, (void *) &msg, sizeof (msg));

	return (status);

}

/*============================================================================*/
PUBFUNC XSTATUS XDAT_RUN_DISK_SCAN()
{
	// xdebug_define_func_info("XDAT_RUN_DISK_SCAN");
	XMSG            msg;
	XSTATUS         status;

	XDEBUG_LOW_REPORT_0(" was called \n");
	msg.XTYPE = E_XDAT_NOTIFY_INTERNAL_RUN_DISK_SCAN_TEST;
	status = X_NDS_OS_Send_MessageEx(XDATProcessHandle, (void *) &msg, sizeof (msg));
	return (status);
}

/*============================================================================*/
PUBFUNC XSTATUS XDAT_PRINT_REGULAR_LOG()
{
	// xdebug_define_func_info("XDAT_PRINT_REGULAR_LOG");
	XMSG            msg;
	XSTATUS         status;

	XDEBUG_LOW_REPORT_0(" was called \n");

	msg.XTYPE = E_XDAT_NOTIFY_INTERNAL_PRINT_REGULAR_TESTS_LOG;
	status = X_NDS_OS_Send_MessageEx(XDATProcessHandle, (void *) &msg, sizeof (msg));

	return (status);
}

/*============================================================================*/
PUBFUNC XSTATUS XDAT_PRINT_DISK_SCAN_LOG()
{
	// xdebug_define_func_info("XDAT_PRINT_DISK_SCAN_LOG");
	XMSG            msg;
	XSTATUS         status;

	XDEBUG_LOW_REPORT_0(" was called \n");

	msg.XTYPE = E_XDAT_NOTIFY_INTERNAL_PRINT_DISK_SCAN_TEST_LOG;
	status = X_NDS_OS_Send_MessageEx(XDATProcessHandle, (void *) &msg, sizeof (msg));

	return (status);
}

PUBFUNC void XDAT_PRINT_REGULAR_LOG_INTERNAL(void)
{
	// xdebug_define_func_info("XDAT_PRINT_REGULAR_LOG_INTERNAL");
	XDEBUG_LOW_REPORT_0("E_XDAT_NOTIFY_INTERNAL_PRINT_REGULAR_TESTS_LOG received ! \n");

#ifdef XDAT_DEBUG_ON_DEMAND
	XDAT_Print_Debug(XDAT_REGULAR_TESTS_LOG);
#endif
}

PUBFUNC void XDAT_PRINT_DISK_SCAN_LOG_INTERNAL(void)
{
#ifdef XDAT_DEBUG_ON_DEMAND

	XDAT_Print_Debug(XDAT_DISK_SCAN_TEST_LOG);

#endif
}

#endif											 /* XDAT_TASK */

#endif											 /* XTVSER_CONFIG_XDAT_ON */
