/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _XDEV_CONN_INFO_H_
#define _XDEV_CONN_INFO_H_

#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY || defined XTVSER_FEATURE_TUNER_INFO_FROM_CFG
#define XDEVMAN_CONNECTION_MANAGER_ON
#endif
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

#ifdef XDEVMAN_CONNECTION_MANAGER_ON
#include "xt_t048.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef XDEVMAN_CONNECTION_MANAGER_ON
#define XDEV_DEVICE_NAME_LENGTH XCONMGR_MAX_PATH
#else
#define XDEV_DEVICE_NAME_LENGTH 64
#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#endif /*_XDEV_CONN_INFO_H_*/
