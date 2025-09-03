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
*  File Name            :   shim_dualp.c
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
/*prototypes have to be included in HDI4 Inc headers*/
HDI_STATUS HDIDualPGetNumMailboxes(UBYTE *no_mailboxes);
HDI_STATUS HDIDualPWriteMailbox(UBYTE mailbox_no, UBYTE *message);
HDI_STATUS HDIDualPSharedMemory(UBYTE **shared_mem_start, ULONG *shared_mem_size);
HDI_STATUS HDIDualPGetNumMailboxes(UBYTE *no_mailboxes)
{

#ifndef DUAL_PROCESSOR_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined DUAL_PROCESSOR_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(no_mailboxes == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

HDI_STATUS HDIDualPWriteMailbox(UBYTE mailbox_no, UBYTE *message)
{

#ifndef DUAL_PROCESSOR_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined DUAL_PROCESSOR_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(mailbox_no >= NUM_MAILBOXES)
        return PARAMETER_ERROR;
    if(message == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

HDI_STATUS HDIDualPSharedMemory(UBYTE **shared_mem_start, ULONG *shared_mem_size)
{

#ifndef DUAL_PROCESSOR_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined DUAL_PROCESSOR_ACTIVE
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(shared_mem_start == NULL)
        return PARAMETER_ERROR;
    if(shared_mem_size == NULL)
        return PARAMETER_ERROR;

/* insert CDI stuff here */

    return OK;
#endif /*real driver*/
}

    
