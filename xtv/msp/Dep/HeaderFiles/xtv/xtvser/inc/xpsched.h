/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: API for DAM (Dynamic)

  ==========================================================================
  
\*****************************************************************************/


#ifndef _XPSCHED_H_
#define _XPSCHED_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "x37_psched.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*gets the cb used size per quota_id*/
typedef XSTATUS (*XPSCHED_XQUOTA_GetUsedSizeNfy)(_in_  XQUOTA_ID quota_id, _out_ XULONG *used_size_in_kb);

typedef XULONG XQUOTA_USER_HANDLE; /*!< @brief unique user handle */

#define XQUOTA_ILLEGAL_HANDLE 0xFFFFFFFF /*!< @brief illegal yser handle value */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XPSCHED_XQUOTA_Register  (_in_ XPSCHED_XQUOTA_GetUsedSizeNfy get_used_size_cb,
										  _out_ XQUOTA_USER_HANDLE *handle);
/*!<
  \Description: register for a quota notification callbacks
  \Parameters:
    \- get_used_size_cb: callback function that gets the cb used size per quota_id
	\- handle: the cb handle that was allocated
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

PUBFUNC XSTATUS XPSCHED_XQUOTA_UnRegister  (_in_ XQUOTA_USER_HANDLE handle);

#endif  /* _XPSCHED_H_ */




