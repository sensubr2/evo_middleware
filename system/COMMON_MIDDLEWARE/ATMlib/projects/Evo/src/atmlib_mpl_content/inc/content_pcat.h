/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: 
\*****************************************************************************/

#ifndef _CONTENT_PCAT_H
#define _CONTENT_PCAT_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "stdint.h"
#include "stdbool.h"
#include "system_common.h"

/* project include files */
#include "atmlib_mpl_content.h"
#include "x37_ctlg.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
/** @brief   Initializes the content PCAT module
     @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_PCAT_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Terminates this module.  
     @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_PCAT_Term(void);
/*===========================================================================*/

SYSTEM_STATUS ATMLIB_MPL_CONTENT_GetXcatHandle (XCATHANDLE *cat_handle _out_);

SYSTEM_STATUS ATMLIB_MPL_CONTENT_XCATALOG_Lock(void);

SYSTEM_STATUS ATMLIB_MPL_CONTENT_XCATALOG_UnLock(void);

#endif /*_CONTENT_PCAT_H*/

