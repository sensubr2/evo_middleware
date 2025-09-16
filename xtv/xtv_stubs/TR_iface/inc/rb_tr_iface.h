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

#ifndef _rb_tr_iface_h_
#define _rb_tr_iface_h_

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

typedef XULONG	RB_HANDLE;

typedef struct _RB_RES_INFO
{
	RB_HANDLE handle;
	XULONG m_nTotalSize;
	XUCHAR m_pcDisklabel[14];
}RB_RES_INFO;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void RB_RES_TestsInitialize(void);

/*===========================================================================*/
PUBFUNC RB_RES_INFO* RB_RES_FindEntry(RB_HANDLE handle, void** ppPos);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID RB_RES_GetCompID(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID RB_RES_GetTypeID(void);

/*===========================================================================*/
PUBFUNC void RB_RES_TestsFree(void);

#endif /*_rb_tr_iface_h_*/