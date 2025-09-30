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
*  File Name         : Mock_moca_app_services.h
*  Author            : Karthik Puttegowda
*  Originated        :
*
*  Description       :Dependendency for NP test cases for moca_app_services.c
*

******************************************************************************/

#ifndef __NPM_DEPENDENCIE_H__
#define __NPM_DEPENDENCIE_H__

/*******************************************************************************
 *  Function Name : NPM_MOCA_ReadFIFO
 *  Description   : Mock behaviour for MOCA_ReadFIFO
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_ReadFIFO(MOCA_EV_PAYLOAD * moca_pld)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_ReadFIFO",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }

    if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                "MOCA_ReadFIFO",
                                                1,
                                                moca_pld,
                                                sizeof(uint32_t))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
            npf_status));
    }
    return return_value;
}


/*******************************************************************************
 *  Function Name : NPM_IsHandlerAlreadyRegistered
 *  Description   : Mock behaviour for IsHandlerAlreadyRegistered
 ******************************************************************************/

static SYSTEM_STATUS NPM_IsHandlerAlreadyRegistered(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "IsHandlerAlreadyRegistered",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}


#endif
