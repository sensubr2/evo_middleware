/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"
#include "xtvhd.h"
#include "xporting.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define WRITE_VERIFY_DELAY 15 /* mSec */

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int stub_warning_print = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

XSTATUS XHddLowWriteVerify(int driveno, XULONG lba, void *buffer, XUSHORT count)
{
	XDEBUG_DEFINE_FUNC(XHddLowWriteVerify) /* automatically added */ 
	if (!stub_warning_print) {
		XDEBUG_ERROR_1(0u,"XTVFS: XHddLowWriteVerify is stubbed in XTVFS, simulated WRITE_VERIFY_DELAY = %d mSec !!!!!",
			WRITE_VERIFY_DELAY);
		stub_warning_print = 1;
	}

#ifdef DEBUG
	/* Perform delay to simulate the time takes for WriteVerify action */
	X_NDS_OS_Time_Delay ( WRITE_VERIFY_DELAY*X_NDS_OS_Time_Tick_Per_Sec ()/1000 );
#endif
	return ( XHddLowWrite(driveno, lba, buffer, count) );
}

