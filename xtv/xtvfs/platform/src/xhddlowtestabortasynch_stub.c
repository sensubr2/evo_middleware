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
#include "xtvfs.h"
#include "xtvtypes.h"
#include "xtvhd.h"
#include "xtvhdtests.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/

const char *xtvfs_xhddlowtestabortasynch_ver_version_str =
  "@(#)XTVFS: XHddLowTestAbortAsynch is stubbed in XTVFS !!!!! stub ver 1.0 " __DATE__" " __TIME__;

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

XSTATUS XHddLowTestAbortAsynch(int driveno, int test_id, int *abortResult, XHddLowTestAbortCallback callback)
{
	if (!stub_warning_print) {
		XDBG_Printf ("%s\n", xtvfs_xhddlowtestabortasynch_ver_version_str);
		stub_warning_print = 1;
	}
	*abortResult = XHDDTEST_ABORT_ERROR;

	return X_ERROR;
}

