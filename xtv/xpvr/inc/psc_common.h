/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: PSC common definitions

  ===========================================================================
  VSS file:    $Workfile: PSC_common.h $    $Revision: 64 $
  VSS last change:    $Author: Snovogro $    $Date: 9/26/04 1:42p $    $Modtime: 9/26/04 1:41p $

\*****************************************************************************/


#ifndef _PSC_COMMON_H_
#define _PSC_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "pscser_common.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/

/* XDEBUG group id - for filtering of debug output for this component */
/*XDEBUG_DEFINE_GROUP_INFO(XDEBUG_G_PSC, "PSC");*/

/* XDEBUG file ids - for filtering of debug output for specific source files */
typedef enum PSC_FILE_ID_ {

	E_XDEBUG_PSC_PSCMAIN_FILE_ID = 1,
	E_XDEBUG_PSC_PSCTYPE_FILE_ID

} PSC_FILE_ID;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


#endif /* _PSC_COMMON_H_ */

