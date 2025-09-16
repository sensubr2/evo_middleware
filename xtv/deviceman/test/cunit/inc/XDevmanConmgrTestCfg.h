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

#ifndef _XDEVMAN_CONMGR_TEST_H_
#define _XDEVMAN_CONMGR_TEST_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"

/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
#define XDEVMAN_CONNECTION_MANAGER_ON
#endif

typedef enum _XDEVMAN_CONMGR_TEST
{
	E_XDEVMAN_CONMGR_TEST_NONE,

	E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH,
	E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH,

	E_XDEVMAN_CONMGR_TEST_DETECT_INTERNAL_FLASH,
	E_XDEVMAN_CONMGR_TEST_DISCONNECT_INTERNAL_FLASH,


	E_XDEVMAN_CONMGR_TEST_LAST
}XDEVMAN_CONMGR_TEST;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief Sets requested configuration for connection manager
  *
  *  @param[in] eTestCfg defines requested configuration type
  */
PUBFUNC void XDEVMAN_CONMGR_TEST_SetConfig(XDEVMAN_CONMGR_TEST eTestCfg);

#endif /*_XDEVMAN_CONMGR_TEST_H_*/

