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
#include "fsm.h"

#include "xdat.h"
#include "general.h"
#include "engine.h"
#include "log.h"
#include "tests.h"

#ifdef XTVSER_CONFIG_XDAT_ON

#include "ctlg_xdat.h"

/**********************************************\
\DEFINITIONS
\**********************************************/

XDEBUG_DEFINE_FILE("engine.c", XDAT)

/*for state machine*/
#define E(w,x,y,z) {w,x,y,z,#w,#x}

/**********************************************\
\CONSTANTS
\**********************************************/

/**********************************************\
\VARIABLES
\**********************************************/

/* CHANGEME */
/* The Last line also needs to exist in order to define the final state, even though the transition is defined in the second line */
/* The first three lines should stay (on the third, adjust the new state to the first test) */
static FSM_ENTRY XDAT_FSM[] = {

/* Global States */
	E(FSM_ALL_STATES, XDAT_STATUS_ABORT, E_XDAT_TEST_LAST, (FSM_ACTION) XNULL),
	E(FSM_ALL_STATES, XDAT_STATUS_RESET, E_XDAT_TEST_FIRST, (FSM_ACTION) XNULL),
/* Define the last two states -- note that LOOP cannot be reached */
	E(E_XDAT_TEST_LOOP, XDAT_STATUS_RESET, E_XDAT_TEST_FIRST, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_LAST, XDAT_STATUS_RESET, E_XDAT_TEST_FIRST, (FSM_ACTION) XNULL),

/* Custom Flow */
	E(E_XDAT_TEST_XDAT_REGULAR_TESTS, XDAT_STATUS_PASS, E_XDAT_TEST_XCATALOG_EVENTS_STATUS, (FSM_ACTION) XNULL),

	E(E_XDAT_TEST_XCATALOG_EVENTS_STATUS, XDAT_STATUS_PASS, E_XDAT_TEST_XCATALOG_LEGAL_VALUES, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XCATALOG_EVENTS_STATUS, XDAT_STATUS_WARN, E_XDAT_TEST_XCATALOG_LEGAL_VALUES, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XCATALOG_EVENTS_STATUS, XDAT_STATUS_FAIL, E_XDAT_TEST_XCATALOG_LEGAL_VALUES, (FSM_ACTION) XNULL),

	E(E_XDAT_TEST_XCATALOG_LEGAL_VALUES, XDAT_STATUS_PASS, E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XCATALOG_LEGAL_VALUES, XDAT_STATUS_WARN, E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XCATALOG_LEGAL_VALUES, XDAT_STATUS_FAIL, E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES, (FSM_ACTION) XNULL),

	E(E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES, XDAT_STATUS_PASS, E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES, XDAT_STATUS_WARN, E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES, XDAT_STATUS_FAIL, E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK, (FSM_ACTION) XNULL),

	E(E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK, XDAT_STATUS_PASS, E_XDAT_TEST_XDAT_CHECKMDI, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK, XDAT_STATUS_WARN, E_XDAT_TEST_XDAT_CHECKMDI, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK, XDAT_STATUS_FAIL, E_XDAT_TEST_XDAT_CHECKMDI, (FSM_ACTION) XNULL),

	E(E_XDAT_TEST_XDAT_CHECKMDI, XDAT_STATUS_PASS, E_XDAT_TEST_XTVFS_TEST_2, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XDAT_CHECKMDI, XDAT_STATUS_WARN, E_XDAT_TEST_XTVFS_TEST_2, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XDAT_CHECKMDI, XDAT_STATUS_FAIL, E_XDAT_TEST_XTVFS_TEST_100, (FSM_ACTION) XNULL),

	E(E_XDAT_TEST_XTVFS_TEST_2, XDAT_STATUS_PASS, E_XDAT_TEST_XTVFS_TEST_100, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XTVFS_TEST_2, XDAT_STATUS_WARN, E_XDAT_TEST_XTVFS_TEST_100, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XTVFS_TEST_2, XDAT_STATUS_FAIL, E_XDAT_TEST_XTVFS_TEST_100, (FSM_ACTION) XNULL),

	E(E_XDAT_TEST_XTVFS_TEST_100, XDAT_STATUS_PASS, E_XDAT_TEST_LOOP, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XTVFS_TEST_100, XDAT_STATUS_WARN, E_XDAT_TEST_LOOP, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XTVFS_TEST_100, XDAT_STATUS_FAIL, E_XDAT_TEST_LOOP, (FSM_ACTION) XNULL),

#if 0																						 /* Shuly */
	E(E_XDAT_TEST_XDAT_REGULAR_TESTS, XDAT_STATUS_PASS, E_XDAT_TEST_XTVFS_INIT, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XDAT_REGULAR_TESTS, XDAT_STATUS_WARN, E_XDAT_TEST_XTVFS_INIT, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XDAT_REGULAR_TESTS, XDAT_STATUS_FAIL, E_XDAT_TEST_LAST, (FSM_ACTION) XNULL),

	E(E_XDAT_TEST_XTVFS_INIT, XDAT_STATUS_PASS, E_XDAT_TEST_NEWDB_TEST1, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XTVFS_INIT, XDAT_STATUS_WARN, E_XDAT_TEST_NEWDB_TEST1, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XTVFS_INIT, XDAT_STATUS_FAIL, E_XDAT_TEST_XTVFS_INIT_LOW, (FSM_ACTION) XNULL),

	E(E_XDAT_TEST_XTVFS_INIT_LOW, XDAT_STATUS_PASS, E_XDAT_TEST_XTVFS_TEST_2, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XTVFS_INIT_LOW, XDAT_STATUS_WARN, E_XDAT_TEST_XTVFS_TEST_2, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XTVFS_INIT_LOW, XDAT_STATUS_FAIL, E_XDAT_TEST_LAST, (FSM_ACTION) XNULL),

	E(E_XDAT_TEST_NEWDB_TEST1, XDAT_STATUS_PASS, E_XDAT_TEST_CATALOG_TEST1, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_NEWDB_TEST1, XDAT_STATUS_WARN, E_XDAT_TEST_CATALOG_TEST1, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_NEWDB_TEST1, XDAT_STATUS_FAIL, E_XDAT_TEST_CATALOG_TEST1, (FSM_ACTION) XNULL),

	E(E_XDAT_TEST_CATALOG_TEST1, XDAT_STATUS_PASS, E_XDAT_TEST_CATALOG_TEST2, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_CATALOG_TEST1, XDAT_STATUS_WARN, E_XDAT_TEST_CATALOG_TEST2, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_CATALOG_TEST1, XDAT_STATUS_FAIL, E_XDAT_TEST_CATALOG_TEST2, (FSM_ACTION) XNULL),

	E(E_XDAT_TEST_CATALOG_TEST2, XDAT_STATUS_PASS, E_XDAT_TEST_XTVFS_TEST_32768, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_CATALOG_TEST2, XDAT_STATUS_WARN, E_XDAT_TEST_XTVFS_TEST_32768, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_CATALOG_TEST2, XDAT_STATUS_FAIL, E_XDAT_TEST_XTVFS_TEST_32768, (FSM_ACTION) XNULL),

	E(E_XDAT_TEST_XTVFS_TEST_32768, XDAT_STATUS_PASS, E_XDAT_TEST_XTVFS_TEST_2, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XTVFS_TEST_32768, XDAT_STATUS_WARN, E_XDAT_TEST_XTVFS_TEST_2, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XTVFS_TEST_32768, XDAT_STATUS_FAIL, E_XDAT_TEST_XTVFS_TEST_2, (FSM_ACTION) XNULL),

	E(E_XDAT_TEST_XTVFS_TEST_2, XDAT_STATUS_PASS, E_XDAT_TEST_LAST, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XTVFS_TEST_2, XDAT_STATUS_WARN, E_XDAT_TEST_LAST, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XTVFS_TEST_2, XDAT_STATUS_FAIL, E_XDAT_TEST_LAST, (FSM_ACTION) XNULL),

	E(E_XDAT_TEST_XTVFS_TEST_100, XDAT_STATUS_PASS, E_XDAT_TEST_LAST, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XTVFS_TEST_100, XDAT_STATUS_WARN, E_XDAT_TEST_LAST, (FSM_ACTION) XNULL),
	E(E_XDAT_TEST_XTVFS_TEST_100, XDAT_STATUS_FAIL, E_XDAT_TEST_LAST, (FSM_ACTION) XNULL),
#endif

};

static XHANDLE  Fsm;

/**********************************************\
\FUNCTIONS PROTOTYPES
\**********************************************/
PRVFUNC XSTATUS XDAT_ENGINE_RunTest(_in_ XDAT_TEST test, _out_ XDAT_STATUS * status, XULONG * private_data);
void            XTVFS_perform_disk_surface_scan_2_precent(void);
void            XTVFS_perform_disk_surface_scan(void);

/**********************************************\
\FUNCTIONS BODIES
\**********************************************/
/*============================================================================*/
PUBFUNC XSTATUS XDAT_ENGINE_Init(void)
{
	FSM_INIT        init;			 /* FSM initialization structure */
	XDEBUG_DEFINE_FUNC(XDAT_TEST_Init)

	XDEBUG_LOW_REPORT_0(XDEBUG_NO_STACK_CK_FLAG, "Initializing XDAT_ENGINE\n");

	if (XDAT_ENGINE_Initialized) {
		XDEBUG_WARNING_0(XDEBUG_NO_STACK_CK_FLAG, "XDAT ENGINE Already Initialized!\n");
		return XSTATUS_ERROR;
	}

	memset(&init, 0, sizeof (FSM_INIT));

	init.num_entries = XELEMENTS(XDAT_FSM);
	init.entries = XDAT_FSM;
	init.data = (void *) NULL;
	strcpy((char *) init.name, "");

	Fsm = FSM_Init(&init);
	FSM_SetName(Fsm, "XDAT");
	FSM_Input(Fsm, XDAT_STATUS_RESET);

	XDAT_ENGINE_Initialized = XTRUE;

	XDEBUG_LOW_REPORT_0(XDEBUG_NO_STACK_CK_FLAG, "Initialized\n");
	return XSTATUS_OK;
}

/*============================================================================*/
PUBFUNC XSTATUS XDAT_ENGINE_Run(XDAT_TEST initial)
{
    XDEBUG_DEFINE_FUNC(XDAT_ENGINE_RUN)
	// xdebug_define_func_info ("XDAT_ENGINE_Run");

	XUSHORT         state;
	XSTATUS         stat = XSTATUS_OK;
	XDAT_STATUS     test_status = XDAT_STATUS_PASS;
	XULONG          private_data;

	CHECK_ENGINE_INIT;

	/* Advance to the first test */
	FSM_SetState(Fsm, (XUSHORT) initial);

	/* Run the tests */
	state = initial;
	while (stat == XSTATUS_OK && state != E_XDAT_TEST_LAST) {
		XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, (XDAT_TEST) state, E_XDAT_LOG_LEVEL_TRACE, "Entering State %d (%s)", state, XDAT_test_names[state]);

		XDAT_ENGINE_RunTest((XDAT_TEST) state, &test_status, &private_data);

		XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, (XDAT_TEST) state, E_XDAT_LOG_LEVEL_TRACE, "State %d (%s) returned status %X (private 0x%08X)", state, XDAT_test_names[state], test_status, private_data);

		/* Output the current status -- hopefully this isn't TMI */
		XDAT_LOG_PrintResults();

		/* Proceed to the next test */
		FSM_Input(Fsm, (XUSHORT) test_status);
		stat = FSM_GetState(Fsm, &state);
	}
	/* Test : loop forever */
	while (1) ;
	/* Commented out to remove warning (since we never reach this point) */
	/* return stat; */
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS XDAT_ENGINE_RunTest(_in_ XDAT_TEST test, _out_ XDAT_STATUS * status, XULONG * private_data)
/*!<
  \Description: Run a test, given an ENUM.
  \Parameters:
      \- test : Test to be run
      \- status : Status of the test. The return value is the status of the executer, not the executee
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XDAT_ENGINE_RunTest)
	XDAT_COMPONENT  comp;

	CHECK_ENGINE_INIT;

	XDAT_LOG_Store2(E_XDAT_COMPONENT_XDAT, test, E_XDAT_LOG_LEVEL_TRACE, "Starting Test");

	switch (test) {
		/* CHANGEME */
	case E_XDAT_TEST_XCATALOG_EVENTS_STATUS:
		XCATALOG_EventsStatus();
		break;
	case E_XDAT_TEST_XCATALOG_LEGAL_VALUES:
		XCATALOG_LegalProgramID(status, private_data);
		break;
	case E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES:
		XCATALOG_ConsistentValues(status, private_data);
		break;
	case E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK:
		XCATALOG_DuplicateEntryCheck(status, private_data);
		break;
	case E_XDAT_TEST_XDAT_REGULAR_TESTS:
		XDAT_TEST_RunRegularTests(status, private_data);
		break;
	case E_XDAT_TEST_XDAT_CHECKMDI:
		XDAT_TEST_CheckMDIFiles(status, private_data);
		break;
	case E_XDAT_TEST_XTVFS_TEST_2:
		XTVFS_perform_disk_surface_scan_2_precent();

		break;
	case E_XDAT_TEST_XTVFS_TEST_100:
		XTVFS_perform_disk_surface_scan();
		break;
	case E_XDAT_TEST_LOOP:
		XDAT_TEST_Loop();
		break;
	default:
		XDEBUG_ERROR_1(XDEBUG_NO_STACK_CK_FLAG, "Can't run test %d, case not defined!\n", test);
		break;
	}

	XDAT_LOG_GetTestResult(test, &comp, status, private_data);

	return XSTATUS_OK;
}

PUBFUNC XSTATUS XDAT_ENGINE_IsTestRelevant(XDAT_TEST test, XBOOL * relevant)
{
#ifdef XTVSER_CONFIG_XDAT_ON
	*relevant = XTRUE;
#else
	*releveant = XFALSE;
#endif
	return XSTATUS_OK;
}

PUBFUNC XSTATUS XDAT_ENGINE_IsComponentRelevant(XDAT_COMPONENT component, XBOOL * relevant)
{
#ifdef XTVSER_CONFIG_XDAT_ON
	*relevant = XTRUE;
#else
	*releveant = XFALSE;
#endif
	return XSTATUS_OK;

}
#endif											 /* XTVSER_CONFIG_XDAT_ON */
