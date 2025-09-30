/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Novaprova
*  Task/Module Name  : moca_manager
*  File Name         : Mock_moca_task.h
*  Author            : Karthik Puttegowda
*  Originated        :
*
*  Description       :Dependendency for NP test cases for moca_task.c
*

******************************************************************************/


#ifndef __NPM_DEPENDENCIE_H__
#define __NPM_DEPENDENCIE_H__

/*******************************************************************************
 *  Function Name : NPM_MOCA_GetMocaThreadParams
 *  Description   : Mock behaviour for MOCA_GetMocaThreadParams
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_GetMocaThreadParams(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_GetMocaThreadParams",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_OSAddTask
 *  Description   : Mock behaviour for OSAddTask
 ******************************************************************************/

static SYSTEM_STATUS NPM_OSAddTask(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "OSAddTask",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

#endif
