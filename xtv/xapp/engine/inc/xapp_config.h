/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  \- Configuration file for xapp

  

  ===========================================================================
  VSS file:    $Workfile: xapp_config.h $    $Revision:  $
  VSS last change:    $Author: $    $Date: $    $Modtime:  $

\*****************************************************************************/

#ifndef __XAPP_CONFIG__
#define __XAPP_CONFIG__

/*****************************************************************************\
  \Include files
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/* General definitions section */



/* NUM_DESTINATIONS  */
#ifdef XAPP_PROJECT_DD
#define NUM_DESTINATIONS 2
#define XAPP_NUM_TUNERS 4
#else
#define NUM_DESTINATIONS 1
#define XAPP_NUM_TUNERS 2
#endif


#endif /* __XAPP_CONFIG__ */