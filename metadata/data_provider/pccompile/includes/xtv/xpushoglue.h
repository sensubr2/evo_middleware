/*****************************************************************************\
  Copyright (C) 2006  : NDS Ltd.
  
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

#ifndef _XPUSHOGLUE_H_
#define _XPUSHOGLUE_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "clienttrace.h"

/* project include files */
#include "xsignup.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define XPUSH_NUMBER_OF_TRACED_CLIENTS 1

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XPUSHOGLUE_Init ( void);
/*!<
  \Description: initialize the XPUSHOGLUE module
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XPUSHOGLUE_Open ( _out_ XSIGNUP_LIST_HANDLE *signup_list_handle, _in_ XSTRING app_name);
/*!<
  \Description: just call to XSIGNUP_Open with the same parameters
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XPUSHOGLUE_Close ( _in_ XSIGNUP_LIST_HANDLE signup_list_handle);
/*!<
  \Description: just call to XSIGNUP_Close with the same parameters
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XPUSHOGLUE_LockDB (_in_ XSIGNUP_LIST_HANDLE signup_list_handle);

/*!<
  \Description: just call to XSIGNUP_LockDB with the same parameters
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XPUSHOGLUE_UnlockDB (_in_ XSIGNUP_LIST_HANDLE signup_list_handle);

/*!<
  \Description: just call to XSIGNUP_UnlockDB with the same parameters
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void XPUSHOGLUE_AppExit(void);
/*!<
  \Description: a notification call when application exited/crashed
  \Parameters: 
      \- void : 
  \Returns: 
\*===========================================================================*/
#endif /*_XPUSHOGLUE_H_*/

