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
*  File Name         : Mock_moca_api.h
*  Author            : Karthik Puttegowda
*  Originated        :
*
*  Description       :Dependendency for NP test cases for moca_api.c
*

******************************************************************************/

#ifndef __NPM_DEPENDENCIE_H__
#define __NPM_DEPENDENCIE_H__


/*******************************************************************************
 *  Function Name : NPM_MOCA_ReadConfigValues
 *  Description   : Mock behaviour for MOCA_ReadConfigValues
 ******************************************************************************/


static SYSTEM_STATUS NPM_MOCA_ReadConfigValues(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value= -1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_ReadConfigValues",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_GetHelperState
 *  Description   : Mock behaviour for MOCA_GetHelperState
 ******************************************************************************/


static SYSTEM_STATUS NPM_MOCA_GetHelperState(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_GetHelperState",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_XMoCAInit
 *  Description   : Mock behaviour for MOCA_XMoCAInit
 ******************************************************************************/


static SYSTEM_STATUS NPM_MOCA_XMoCAInit(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = MOCA_STATUS_NOT_OK;
    
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_XMoCAInit",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_WriteFIFO
 *  Description   : Mock behaviour for MOCA_WriteFIFO
 ******************************************************************************/


static SYSTEM_STATUS NPM_MOCA_WriteFIFO(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = MOCA_STATUS_NOT_OK;
    
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_WriteFIFO",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}


/*******************************************************************************
 *  Function Name : NPM_MOCA_ValidateConfigParams
 *  Description   : Mock behaviour for MOCA_ValidateConfigParams
 ******************************************************************************/


static SYSTEM_STATUS NPM_MOCA_ValidateConfigParams(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                               "MOCA_ValidateConfigParams",
                                                               &return_value,
                                                               sizeof(return_value))))
    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_TaskInit
 *  Description   : Mock behaviour for MOCA_TaskInit
 ******************************************************************************/


static SYSTEM_STATUS NPM_MOCA_TaskInit(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_TaskInit",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_UpdateEventHandlerMask
 *  Description   : Mock behaviour for MOCA_UpdateEventHandlerMask
 ******************************************************************************/


static SYSTEM_STATUS NPM_MOCA_UpdateEventHandlerMask(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_UpdateEventHandlerMask",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_GetMocaDefaultConfig
 *  Description   : Mock behaviour for MOCA_GetMocaDefaultConfig
 ******************************************************************************/


static SYSTEM_STATUS NPM_MOCA_GetMocaDefaultConfig(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_GetMocaDefaultConfig",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_DiagnosticsGetDeviceInfo
 *  Description   : Mock behaviour for MOCA_DiagnosticsGetDeviceInfo
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_DiagnosticsGetDeviceInfo(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_DiagnosticsGetDeviceInfo",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;

}

/*******************************************************************************
 *  Function Name : NPM_MOCA_DiagnosticsGetInterfaceinfo
 *  Description   : Mock behaviour for MOCA_DiagnosticsGetInterfaceinfo
 ******************************************************************************/


static SYSTEM_STATUS NPM_MOCA_DiagnosticsGetInterfaceinfo(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_DiagnosticsGetInterfaceinfo",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;

}

/*******************************************************************************
 *  Function Name : NPM_MOCA_DiagnosticsGetNetworkInfo
 *  Description   : Mock behaviour for MOCA_DiagnosticsGetNetworkInfo
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_DiagnosticsGetNetworkInfo(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_DiagnosticsGetNetworkInfo",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;

}
/*******************************************************************************
 *  Function Name : NPM_APIPseudoMalloc
 *  Description   : Mock behaviour for APIPseudoMalloc
 ******************************************************************************/

static SYSTEM_STATUS NPM_APIPseudoMalloc(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "APIPseudoMalloc",
                                                                &return_value,
                                                                4)))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_RegisterEventHandler
 *  Description   : Mock behaviour for MOCA_RegisterEventHandler
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_RegisterEventHandler(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                               "MOCA_RegisterEventHandler",
                                                               &return_value,
                                                               sizeof(return_value))))
    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

#endif
