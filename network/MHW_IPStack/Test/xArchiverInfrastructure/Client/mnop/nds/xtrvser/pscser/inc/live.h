/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Live module API

  ===========================================================================
  VSS file:    $Workfile: live.h $    $Revision: 2 $
  VSS last change:    $Author: Rnimrod $    $Date: 7/26/04 2:54p $    $Modtime: 7/19/04 12:53p $

\*****************************************************************************/


#ifndef _LIVE_H_
#define _LIVE_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* a live handle */
typedef int LIVE_HANDLE;

/* illegal live handle value */
#define LIVE_HANDLE_ILLEGAL (-1)

/* maximum number of live connections */
#define LIVE_MAX_HANDLES_NUM 5

/* live viewing priorities for conflicts */
#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS

#define LIVE_PRE_TUNE_PRIORITY   E_XPRIORITY_IDLE
#define LIVE_GUARD_TIME_PRIORITY  E_XPRIORITY_LOW
#define LIVE_REGULAR_PRIORITY   E_XPRIORITY_MID

#else
#error "Not implemented for this project"
#endif


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#endif /* _LIVE_H_ */
