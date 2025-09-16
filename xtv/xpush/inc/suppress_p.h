/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: define the XPUSH API FOR APPLICATIONS

  ===========================================================================
  VSS file:    $Workfile: SUPPRESS_P.h $    $Revision: 3 $
  VSS last change:    $Author: Mfriedma $    $Date: 7/16/04 11:40a $    $Modtime: 7/16/04 10:33a $
  
\*****************************************************************************/


#ifndef _SUPRESS_P_H_
#define _SUPRESS_P_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvser_common.h"
#include "xtvtypes.h"
#include "xt_t048.h"
#include "xtv1_037.h"

/* project include files */
#include "xpush_types.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define W_SUPP_NO_ITEM				201
#define W_SUPP_DB_FULL				202
#define W_SUPP_NO_MORE_VIEWS		207

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*package functions*/
/*===========================================================================*/
PKGFUNC XSTATUS SUPPRESS_Init  (void);
/*!<
  \Description: init suppression db
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*package functions*/
/*===========================================================================*/
PKGFUNC XSTATUS SUPPRESS_TimeArrived  (void);
/*!<
  \Description: run suppression db
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS SUPPRESS_DeleteExpired  (void);
/*!<
  \Description: delete expired ucrids from suppression list
				NOTE:function is here to be called by another timer
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS SUPPRESS_FindFirst (void);
/*!<
  \Description: get to first ucrid in suppression
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS SUPPRESS_FindNext (void);
/*!<
  \Description: get to next ucrid in suppression
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS SUPPRESS_GetInfo  (XPUSH_UCRID *pUcrid,XTIME *pExpTime);
/*!<
  \Description: get entry info
  \Parameters: 
      \- pUcrid : the ucird in suppression
      \- pExpTime : the expiration time
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS SUPPRESS_Debug (void);
/*!<
  \Description: debug over suppression list
  \Returns: 
\*===========================================================================*/

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
PKGFUNC XSTATUS SUPPRESS_Term (void);
#endif

#endif  /* _SUPRESS_H_ */




