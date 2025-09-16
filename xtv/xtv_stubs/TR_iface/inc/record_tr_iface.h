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

#ifndef _record_tr_iface_h_
#define _record_tr_iface_h_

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

typedef XULONG RECORD_HANDLE;

typedef struct _REC_RES_INFO
{
	RECORD_HANDLE m_hRecord;
	XULONG m_nProgramID;
}REC_RES_INFO;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void REC_RES_TestsInitialize(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID REC_RES_GetCompID(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID REC_RES_GetTypeID(void);

/*===========================================================================*/
PUBFUNC void Rec_RES_TestsFree(void);

/*===========================================================================*/
PUBFUNC REC_RES_INFO* REC_RES_FindEntry(RECORD_HANDLE handle, void** ppPos);

#endif /*_record_tr_iface_h_*/