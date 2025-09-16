/*****************************************************************************\
 Copyright (C) 2006-7  : NDS Ltd.

 P R O P R I E T A R Y        C O N F I D E N T I A L

 The copyright of this document is vested in NDS Ltd. without whose prior
 written permission its contents must not be published,adapted
 or reproduced in any form or disclosed or issued to any third party.

 ===========================================================================
 \Purpose: Public API for XDAT

 ===========================================================================
\*****************************************************************************/


#ifndef _XDAT_H_
#define _XDAT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XDAT_TEST_SUMMARY_TEXT_LENGTH 30

/* The component names are all in the form E_XDAT_COMPONENT_<foo> */
#define XDAT_COMP(c) E_XDAT_COMPONENT_##c,
typedef enum XDAT_COMPONENT_ {
E_XDAT_COMPONENT_FIRST,
#include "xdat_config_components.h"
E_XDAT_COMPONENT_LAST
} XDAT_COMPONENT;

/* The test names are all in the form E_XDAT_TEST_<component>_<test> */
/* We use the component name as a way to prevent multiple components from defining the same test */
#define XDAT_TEST(c,t) E_XDAT_TEST_##c##_##t,
typedef enum XDAT_TEST_ {
E_XDAT_TEST_FIRST,                   /* Nothing is to be logged here, but it may be useful to have a start test */
#include "xdat_config_tests.h"
E_XDAT_TEST_LOOP,                   /* Enter a continous loop. This test never finishes (although it does print the status once per minute) */
E_XDAT_TEST_LAST                    /* We can't log here, but it tells us that we're done if this is the next test scheduled */
} XDAT_TEST;

#define XDAT_RESULT (0x8000) /* Reserved test status start with the MSB set -- for an XUSHORT (limit of FSM) */

typedef enum _XDAT_STATUS {
	XDAT_STATUS_OK = 0,
	/* Reserved test status start with the MSB set */
	XDAT_STATUS_PASS = XDAT_RESULT,
	XDAT_STATUS_WARN,
	XDAT_STATUS_FAIL,
	XDAT_STATUS_ABORT,
	XDAT_STATUS_RESET,
	XDAT_STATUS_NOT_RUN = 0xFFFF
} XDAT_STATUS;

typedef enum XDAT_LOG_LEVEL_ {
    E_XDAT_LOG_LEVEL_TRACE,
    E_XDAT_LOG_LEVEL_WARN,
    E_XDAT_LOG_LEVEL_ERR
} XDAT_LOG_LEVEL;

/*public, package and private functions*/
#define PUBFUNC
#define PRVFUNC static



/*****************************************************************************\
  \Global variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XDAT_Init(void);
/*!<
  \Description: Initialize the XDAT module
  \Parameters:
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/



/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_Store (_out_ XLONG * handle, _out_ XLONG * test_handle, _in_ XDAT_COMPONENT component, _in_ XDAT_TEST test, _in_ XDAT_LOG_LEVEL level, _in_ char * format, ...);
/*!<
  \Description: Stores a debug log.
  \Parameters:
      \- handle : Global handle to this particular message
      \- test_handle : handle within the particular test to this message
      \- component : Component producing the debug
      \- test : Test currently running
      \- level : level of severity of the message
      \- format : printf compatible string
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/




/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_Store2 (_in_ XDAT_COMPONENT component, _in_ XDAT_TEST test, _in_ XDAT_LOG_LEVEL level, _in_ char * format, ...);
/*!<
  \Description: Stores a debug log.
  \Parameters:
      \- component : Component producing the debug
      \- test : Test currently running
      \- level : level of severity of the message
      \- format : printf compatible string
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_SetTestResult (_in_ XDAT_TEST test, _in_ XDAT_STATUS status, _in_ XULONG private_data);
/*!<
  \Description: Store a test status.
  \Parameters:
      \- test : Test currently running
      \- status : One of the pre-defined XDAT statuses that will be used to select the next text
	  \- private_data : 4 bytes that the component can use, if necessary, for additional data
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_SetTestText (_in_ XDAT_TEST test, _in_ char * format, ...);
/*!<
  \Description: Store a free text (limited to XDAT_TEST_SUMMARY_TEXT_LENGTH) for each test.
  \Parameters:
      \- test : Test currently running
      \- format : printf compatible string
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_GetSummary (_out_ XLONG * status, _out_ char * string);
/*!<
  \Description: Computes a (project dependant) status based on all the tests run
  \Parameters:
      \- status : Status. Project Dependant
	  \- string : 6 (+1 NULL) byte string containg the base 36 representation
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*============================================================================*/
PUBFUNC XSTATUS XDAT_LOG_PrintResults (void);
/*!<
  \Description: Print a nice table of results
  \Parameters:
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XDAT_ENGINE_Run (XDAT_TEST initial);
/*!<
  \Description: Run XDAT Tests, starting from the given point in the state machine
  \Parameters:
	  \- initial : Test to start from
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XDAT_ENGINE_IsTestRelevant(XDAT_TEST test, XBOOL * relevant);
/*!<
  \Description: Determine whether or not the given test should be run. XDAT to decide
  \Parameters:
	  \- test : Test in question
	  \- relevant : whether or not (TRUE/FALSE) to run the test
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XDAT_ENGINE_IsComponentRelevant(XDAT_COMPONENT component, XBOOL * relevant);
/*!<
  \Description: Determine whether or not the given test should be run. XDAT to decide
  \Parameters:
	  \- component : Component in question
	  \- relevant : whether or not (TRUE/FALSE) to run the test
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

PUBFUNC XSTATUS XDAT_LOG_GetTestResult(_in_ XDAT_TEST test, _out_ XDAT_COMPONENT * component, _out_ XDAT_STATUS * status, _out_ XULONG * private_data);

#endif      /* #ifndef _XDAT_H_ */

