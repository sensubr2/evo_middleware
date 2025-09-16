/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: 

\*****************************************************************************/

#ifdef XARCMAN_CONFIG_DEBUG_ON	/* Disable xarcman_benchmark in nondebug */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h" 
#include "xarcman_common.h"
#include "xarcman_fsm.h"
#include "xarcman_benchmark.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XARC)

#define XARCMAN_TESTS_START_RANGE	1

typedef enum _XARCMAN_TEST_ID
{
	E_XARCMAN_TAST_ID_PRINT_TESTS = XARCMAN_TESTS_START_RANGE,
	E_XARCMAN_TAST_ID_PRINT_XARCMAN_FSM_DEBUG,

	E_XARCMAN_TAST_ID_LAST
} XARCMAN_TEST_ID;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static const char *XarcmanTestNames[] = {
	"E_XARCMAN_TAST_ID_PRINT_TESTS",
	"E_XARCMAN_TAST_ID_PRINT_XARCMAN_FSM_DEBUG"
};

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void PrintTests(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC void XARCMAN_BENCHMARK_RunTest(_in_ int test_id)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_BENCHMARK_RunTest)

	if ( (test_id >= XARCMAN_TESTS_START_RANGE) && (test_id < E_XARCMAN_TAST_ID_LAST) )
	{
		XDEBUG_LOW_REPORT_2(0u, "[%d] %s", test_id, XarcmanTestNames[test_id-XARCMAN_TESTS_START_RANGE]);
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u, "[%d] out of range", test_id);
	}

	switch (test_id)
	{
		case E_XARCMAN_TAST_ID_PRINT_TESTS:
			PrintTests();
			break;

		case E_XARCMAN_TAST_ID_PRINT_XARCMAN_FSM_DEBUG:
			XARCMAN_FSM_PrintDebug(); 
			break;


		default :
			XDEBUG_LOW_REPORT_1(0u, "[%d]Not Implemented - Do Nothing", test_id);
			break;
	}
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief 
    @return None
*/
PRVFUNC void PrintTests(void)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PrintTests)

	int i;

	XDEBUG_LOW_REPORT_0(XDEBUG_RAW_MSG_FLAG, "PrintTests:\n");
	for (i = XARCMAN_TESTS_START_RANGE; i<E_XARCMAN_TAST_ID_LAST; i++)
	{
		XDEBUG_LOW_REPORT_2(XDEBUG_RAW_MSG_FLAG, "\t%2d - %s\n", i, XarcmanTestNames[i-XARCMAN_TESTS_START_RANGE]);
	}
}


#endif /* XARCMAN_CONFIG_DEBUG_ON */



