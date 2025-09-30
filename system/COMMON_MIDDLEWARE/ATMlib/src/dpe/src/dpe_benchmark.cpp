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

#ifndef DPE_CONFIG_DEBUG_ON	
#error "DPE benchmark is a debug only module"
#endif /*DPE_CONFIG_DEBUG_ON*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "dpe_common.h"
#include "dpe_benchmark.h"
#include "dpe_mhc_loader.h"

#ifdef DPE_TEST_ADT_SIM
    #include "ADT_sim.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef __cplusplus
extern          "C" {
#endif
ATM_DEFINE_LOGGING_ID
#ifdef __cplusplus
}
#endif


#define DPE_TESTS_START_RANGE	1

typedef enum _DPE_TEST_ID
{
	E_DPE_TAST_ID_PRINT_TESTS = DPE_TESTS_START_RANGE,
	E_DPE_TAST_ID_PRINT_DPE_MHC_LOADER_DEBUG,
	E_DPE_TAST_ID_INIT_ADT_SIM,

	E_DPE_TAST_ID_LAST
} DPE_TEST_ID;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static const char *TestNames[] = {
	"E_DPE_TAST_ID_PRINT_TESTS",
	"E_DPE_TAST_ID_PRINT_DPE_MHC_LOADER_DEBUG",
	"E_DPE_TAST_ID_INIT_ADT_SIM"
};

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void PrintTests(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
 void DPE_BENCHMARK_RunTest( int test_id)
{
	ATM_DEBUG_DEFINE_FUNC(DPE_BENCHMARK_RunTest)
	SYSTEM_STATUS status;

	if ( (test_id >= DPE_TESTS_START_RANGE) && (test_id < E_DPE_TAST_ID_LAST) )
	{
		ATM_LOG_LOW_REPORT_2("[%d] %s", test_id, TestNames[test_id-DPE_TESTS_START_RANGE]);
	}
	else
	{
		ATM_LOG_LOW_REPORT_1("[%d] out of range", test_id);
	}

	switch (test_id)
	{
		case E_DPE_TAST_ID_PRINT_TESTS:
			PrintTests();
			break;

		case E_DPE_TAST_ID_PRINT_DPE_MHC_LOADER_DEBUG:
			DPE_MHC_LOADER_PrintDebug();
			break;

		case E_DPE_TAST_ID_INIT_ADT_SIM:
			#ifdef DPE_TEST_ADT_SIM
				status = ADT_SIM_Init();
				ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);
			#endif
			break;

		default :
			ATM_LOG_LOW_REPORT_1("[%d]Not Implemented - Do Nothing", test_id);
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
static void PrintTests(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(PrintTests)

	int i;

	ATM_LOG_LOW_REPORT_0("PrintTests:\n");
	for (i = DPE_TESTS_START_RANGE; i<E_DPE_TAST_ID_LAST; i++)
	{
		ATM_LOG_LOW_REPORT_2("\t%2d - %s\n", i, TestNames[i-DPE_TESTS_START_RANGE]);
	}
}




