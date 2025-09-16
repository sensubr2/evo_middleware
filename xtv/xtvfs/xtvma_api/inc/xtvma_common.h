/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: XTV Media Access : Common header file

  ===========================================================================
  VSS file:    $Workfile: XTVMA_Common.h $    $Revision: 5 $
  VSS last change:    $Author: Obeneliy $    $Date: 30/08/04 4:51p $    $Modtime: 30/08/04 4:51p $
  
\*****************************************************************************/
#ifndef _XTVMA_COMMON_H_
#define _XTVMA_COMMON_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef NEW_DEBUG
#include "xdebug.h"

/* XDEBUG group id - for filtering of debug output for this component */
XDEBUG_DEFINE_GROUP_INFO(1, "XTVFS");

/* XDEBUG file ids - for filtering of debug output for specific source files */
typedef enum XTVMA_FILE_ID_ {
	/* E_XDEBUG_XTVMA_INIT_ID = 1, */ /* XTVMA_Init is defined as file 1 in XTVMA, in order to 
									     simplify it since we send the code to others */
	E_XDEBUG_XTVMA_API_ID  = 2,
	E_XDEBUG_XTVMA_TEST_ID = 3

} XTVMA_FILE_ID;
#endif /* NEW_DEBUG */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#endif  /* _XTVMA_COMMON_H_ */






