/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XINIT component common header.

\*****************************************************************************/

#ifndef _XINIT_COMMON_H
#define _XINIT_COMMON_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file ids - for filtering of debug output for specific source files */
typedef enum XINIT_FILE_ID_ {
	E_XDEBUG_XINIT_XMWINIT_FILE_ID = 1,
	E_XDEBUG_XINIT_XINIT_FILE_ID = 2,
	E_XDEBUG_XINIT_PSC_LOCK_FILE_ID = 3,
	E_XDEBUG_XINIT_XTV_DISPATCHER_FILE_ID = 4
} XINIT_FILE_ID;

#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {if (&a) {};}
#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


#endif /*_XINIT_COMMON_H*/
