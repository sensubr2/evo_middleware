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
*  File Name         : Mock_moca_mgr.h
*  Author            : Karthik Puttegowda
*  Originated        :
*
*  Description       :Dependendency for NP test cases for moca_mgr.c
*

******************************************************************************/


#ifndef __NPM_DEPENDENCIE_H__
#define __NPM_DEPENDENCIE_H__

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
 *  Function Name : NPM_MOCA_L2MEReset
 *  Description   : Mock behaviour for MOCA_L2MEReset
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_L2MEReset(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_L2MEReset",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_GetInterfaceInfo
 *  Description   : Mock behaviour for MOCA_GetInterfaceInfo
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_GetInterfaceInfo(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_GetInterfaceInfo",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_ManagedDeviceQuery
 *  Description   : Mock behaviour for MOCA_ManagedDeviceQuery
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_ManagedDeviceQuery(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_ManagedDeviceQuery",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_GetNodeStats
 *  Description   : Mock behaviour for MOCA_GetNodeStats
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_GetNodeStats(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_GetNodeStats",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_GetInterfaceStatus
 *  Description   : Mock behaviour for MOCA_GetInterfaceStatus
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_GetInterfaceStatus(XMoCAIfName interface,XMoCAStatus *moca_status)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_GetInterfaceStatus",
                                                                &return_value,
                                                                sizeof(return_value))))

    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }

        if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                    "MOCA_GetInterfaceStatus",
                                                    2,
                                                    moca_status,
                                                    sizeof(XMoCAStatus))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
                npf_status));
        }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_CopyEPGConfig2MOCAConfig
 *  Description   : Mock behaviour for MOCA_CopyEPGConfig2MOCAConfig
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_CopyEPGConfig2MOCAConfig(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_CopyEPGConfig2MOCAConfig",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_DisableInterface
 *  Description   : Mock behaviour for MOCA_DisableInterface
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_DisableInterface(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_DisableInterface",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_EnableInterface
 *  Description   : Mock behaviour for MOCA_EnableInterface
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_EnableInterface(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_EnableInterface",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }

	    printf("novaprova entering  in enable  \n\n\n");
    
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_Intialize
 *  Description   : Mock behaviour for MOCA_Intialize
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_Intialize(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_Intialize",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_GetCapabilities
 *  Description   : Mock behaviour for MOCA_GetCapabilities
 ******************************************************************************/



/*******************************************************************************
 *  Function Name : NPM_IsMoCAInitAllowed
 *  Description   : Mock behaviour for IsMoCAInitAllowed
 ******************************************************************************/

static SYSTEM_STATUS NPM_IsMoCAInitAllowed(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "IsMoCAInitAllowed",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MocaMainEventInit
 *  Description   : Mock behaviour for MocaMainEventInit
 ******************************************************************************/

static SYSTEM_STATUS NPM_MocaMainEventInit(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MocaMainEventInit",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_AddMocaFifoFDs
 *  Description   : Mock behaviour for AddMocaFifoFDs
 ******************************************************************************/

static SYSTEM_STATUS NPM_AddMocaFifoFDs(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "AddMocaFifoFDs",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_GetNetworkInfo
 *  Description   : Mock behaviour for MOCA_GetNetworkInfo
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_GetNetworkInfo(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_GetNetworkInfo",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_GetMocaConfig
 *  Description   : Mock behaviour for MOCA_GetMocaConfig
 ******************************************************************************/


/*******************************************************************************
 *  Function Name : NPM_MOCA_ChnlFrequency2CurFrequency
 *  Description   : Mock behaviour for MOCA_ChnlFrequency2CurFrequency
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_ChnlFrequency2CurFrequency(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_ChnlFrequency2CurFrequency",
                                                                &return_value,
                                                                sizeof(uint32_t))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_GetCapabilities
 *  Description   : Mock behaviour for MOCA_GetCapabilities
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_GetCapabilities(MOCA_FD moca_if_name,MOCA_CAPS * f_mocaHWCaps)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_GetCapabilities",
                                                                &return_value,
                                                                sizeof(return_value))))

    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }

        if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                    "MOCA_GetCapabilities",
                                                    2,
                                                    f_mocaHWCaps,
                                                    sizeof(f_mocaHWCaps))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
                npf_status));
        }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_GetMocaConfig
 *  Description   : Mock behaviour for MOCA_GetMocaConfig
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_GetMocaConfig(MOCA_CONFIGURATION * moca_config)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_GetMocaConfig",
                                                                &return_value,
                                                                sizeof(return_value))))

    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }

        if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                    "MOCA_GetMocaConfig",
                                                    1,
                                                    moca_config,
                                                    sizeof(uint32_t))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
                npf_status));
        }
        
    return return_value;
}

#endif
