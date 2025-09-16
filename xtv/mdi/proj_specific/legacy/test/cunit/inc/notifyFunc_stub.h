/*===========================================================================*/
/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/*===========================================================================*/

#ifndef _INC_NOTIFY_STUB
#define _INC_NOTIFY_STUB

#include "meta_def.h"
#include "ndstypes.h"
#include "meta_ext_rasp.h"

/******************** TYPE DEFINITIONS ****************************************/

/******************* GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
int NotifyStubInit();


META_STATUS	RegisterRaspListeners(	XCONNECTION 				xconHandle,
									META_EXT_RASP_USER_COOKIE	cookie,
									META_EXT_RASP_HANDLE		*pRaspHandle);

/** @} 
    * End of group belonging
    */

#endif /* _INC_NOTIFY_STUB */
