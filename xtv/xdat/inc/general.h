/*****************************************************************************\
 Copyright (C) 2006-7  : NDS Ltd.

 P R O P R I E T A R Y        C O N F I D E N T I A L

 The copyright of this document is vested in NDS Ltd. without whose prior
 written permission its contents must not be published,adapted
 or reproduced in any form or disclosed or issued to any third party.

 ===========================================================================
 \Purpose: General XDAT header for definitions that are not module specific,
           but do not belong in xdat.h (since they're not public)

 ===========================================================================
\*****************************************************************************/


#ifndef _GENERAL_H_
#define _GENERAL_H_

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

#define XDAT_LOG_LINE_SIZE 250

/*public, package and private functions*/
#define PUBFUNC
#define PRVFUNC static

#define CHECK_INIT if(!XDAT_Initialized) { XDAT_Init(); }
#define CHECK_ENGINE_INIT if(!XDAT_ENGINE_Initialized) { XDAT_ENGINE_Init();}

/*****************************************************************************\
  \Global variables
\*****************************************************************************/

/* Defined in xdat.c */
extern char * XDAT_component_names[];
extern char * XDAT_test_names[];
extern XBOOL XDAT_Initialized;
extern XBOOL XDAT_ENGINE_Initialized;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#endif      /* #ifndef _XDAT_H_ */

