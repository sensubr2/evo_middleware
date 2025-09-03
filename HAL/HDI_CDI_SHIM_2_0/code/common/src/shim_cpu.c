/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :   MOR
*  Task/Module Name     :   shim_peripherals
*  File Name            :   shim_cpu.c
*  Author               :   
*  Creation Date        :   
*
*  Description          :   HDI apis to cpu monitor
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.1  $$Author:      $$Date:   Sep 01 2006 17:13:56  $
******************************************************************************/
#include "type.h"
#include "hditype.h"
#include "hdikernl.h"

HDI_STATUS HDISetSoftwareTrap (TRAP_NUMBERS number, void (*trap_routine) (void))
{

#ifndef KERNEL_SUPPORT_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined KERNEL_SUPPORT_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    switch(number){
    case SW_TRAP_0:
    case SW_TRAP_1:
    case SW_TRAP_2:
    case SW_TRAP_3:
    case SW_TRAP_4:
    case SW_TRAP_5:
    case SW_TRAP_6:
    case SW_TRAP_7:
        break;
    default:
        return PARAMETER_ERROR;
    }

    if(trap_routine == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

void HDIInitVectorTable (void)
{


/* insert CDI stuff here */
}
