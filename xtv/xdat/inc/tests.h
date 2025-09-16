/*****************************************************************************\
 Copyright (C) 2006-7  : NDS Ltd.

 P R O P R I E T A R Y        C O N F I D E N T I A L

 The copyright of this document is vested in NDS Ltd. without whose prior
 written permission its contents must not be published,adapted
 or reproduced in any form or disclosed or issued to any third party.

 ===========================================================================
 \Purpose: XDAT Tests -- both simple wrappers and complex tests

 ===========================================================================
\*****************************************************************************/


#ifndef _TESTS_H_
#define _TESTS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"
#include "xdat.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* Parameter values for APISetLedPlaybackPattern(); see apiled.h */
typedef enum LED_PATTERN_
  {
    LED_PATTERN_NONE,
    LED_PATTERN_STOP,
    LED_PATTERN_PAUSE,
    LED_PATTERN_PLAY,
    LED_PATTERN_SLOW_FWD,
    LED_PATTERN_SLOW_RWD,
    LED_PATTERN_FAST_FWD1,
    LED_PATTERN_FAST_FWD2,
    LED_PATTERN_FAST_FWD3,
    LED_PATTERN_FAST_FWD4,
    LED_PATTERN_REWIND1,
    LED_PATTERN_REWIND2,
    LED_PATTERN_REWIND3,
    LED_PATTERN_REWIND4
}   LED_PATTERN;


/*****************************************************************************\
  \Global variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*============================================================================*/
PUBFUNC XSTATUS XDAT_TESTS_Format (void);
/*!<
  \Description: Format the disk
  \Parameters:
  \Returns:
	  Nothing, since it reboots automatically!
\*===========================================================================*/

PUBFUNC XSTATUS XDAT_TEST_Loop(void);
PUBFUNC XSTATUS XDAT_TEST_CheckMDIFiles (_out_ XDAT_STATUS * test_status, _out_ XULONG * private_data);
PUBFUNC XSTATUS XDAT_TEST_RunRegularTests(_out_ XDAT_STATUS * test_status, _out_ XULONG * private_data);

#endif      /* #ifndef _XDAT_H_ */













































