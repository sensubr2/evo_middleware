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

#ifndef _xsetup_tr_iface_h_
#define _xsetup_tr_iface_h_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"
#include "TestResource_test_support.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct _XSETUP_RES_INFO
{
	unsigned long m_nDefaultMaxBitrate;
	unsigned long m_nMinimumRecordingSizeLimit;
	unsigned long m_nDefaultAverageBitrate;
	unsigned long m_nDiskSizeLimit;
}XSETUP_RES_INFO;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void XSETUP_RES_TestsInitialize(void);

/*===========================================================================*/
PUBFUNC void XSETUP_RES_TestsFree(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID XSETUP_RES_GetCompID(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XSETUP_RES_GetTypeID(void);

/*===========================================================================*/
PUBFUNC XSETUP_RES_INFO* XSETUP_RES_GetConfiguration();

#endif /*_xsetup_tr_iface_h_*/