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

#ifndef _xutil_low_tr_iface_h_
#define _xutil_low_tr_iface_h_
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

typedef struct _XUTIL_LOW_RES_INFO
{
	XBOOL m_bTimeIsAvailable;
	XBOOL m_bStreamIsAvailable;
}XUTIL_LOW_RES_INFO;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void XUTIL_LOW_RES_TestsInitialize(void);

/*===========================================================================*/
PUBFUNC void XUTIL_LOW_RES_TestsFree(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID XUTIL_LOW_RES_GetCompID(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XUTIL_LOW_RES_GetTypeID(void);

/*===========================================================================*/
PUBFUNC XUTIL_LOW_RES_INFO* XUTIL_LOW_RES_GetInfo();

#endif /*_xutil_low_tr_iface_h_*/