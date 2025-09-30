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
*  File Name         : Mock_moca_integrate.h
*  Author            : Karthik Puttegowda
*  Originated        :
*
*  Description       :Dependendency for NP test cases for moca_task.c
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
 *  Function Name : NPM_xmoca_managed_get_caps
 *  Description   : Mock behaviour for OSAddTask
 ******************************************************************************/


static SYSTEM_STATUS NPM_xmoca_managed_get_caps( XMoCAIfName interface,uint32_t *supportedFunctions)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_managed_get_caps",
                                                                &return_value,
                                                                sizeof(return_value))))

    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                 "xmoca_managed_get_caps",
                                                 2,
                                                 supportedFunctions,
                                                 sizeof(supportedFunctions))))
     {
         NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
             npf_status));
     }
    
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

static SYSTEM_STATUS NPM_MOCA_GetCapabilities(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_GetCapabilities",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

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
 *  Function Name : NPM_xmoca_get_caps_ex_versions
 *  Description   : Mock behaviour for xmoca_get_caps_ex_versions
 ******************************************************************************/

static SYSTEM_STATUS NPM_xmoca_get_caps_ex_versions(XMoCAIfName ifName, uint32_t *version)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_get_caps_ex_versions",
                                                                &return_value,
                                                                sizeof(return_value))))

    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }

        if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                    "xmoca_get_caps_ex_versions",
                                                    2,
                                                    version,
                                                    sizeof(uint32_t))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
                npf_status));
        }
        
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_xmoca_get_caps_ex
 *  Description   : Mock behaviour for xmoca_get_caps_ex
 ******************************************************************************/

static SYSTEM_STATUS NPM_xmoca_get_caps_ex(XMoCAIfName ifName, XMoCACapsEx * moca_capabilities)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_get_caps_ex",
                                                                &return_value,
                                                                sizeof(return_value))))

    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }

        if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                    "xmoca_get_caps_ex_versions",
                                                    2,
                                                    moca_capabilities,
                                                    sizeof(moca_capabilities))))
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

static SYSTEM_STATUS NPM_MOCA_IsValidChannelFrequency(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_IsValidChannelFrequency",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR MOCA_IsValidChannelFrequency() failed with npf_status: %d",npf_status));
    }
    return return_value;
}


#endif
