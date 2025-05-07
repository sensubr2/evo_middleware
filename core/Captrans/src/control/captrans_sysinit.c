/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
 * CAPTRANS functions - sysinit and version string
 */
#include "systemlang.h"

#include "captrans_private_common.h"
#include "captrans_utils.h"
#include "captrans_itc.h"
#include "captrans_control.h"

#include "diag_log.h"
#include "diag_config.h"

/*===========================================================================*/
/**
 * @brief Initialise the CAPTRANS internal modules
 *
 * @params[in] newstate  - Desired new state
 * @params[in] handle    - Handle to identify the component
 */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_Initialise(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;

    if (CAPTRANS_Init() == CAPTRANS_STATUS_OK)
    {
        status = CAPTRANS_InitModules();
    }
    return(status);
}



