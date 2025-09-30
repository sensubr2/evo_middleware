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
*  File Name         : Mock_moca_lib_interface.c
*  Author            : Karthik Puttegowda
*  Originated        :
*
*  Description       :Dependendency for NP test cases for moca_lib_interface.c
*

******************************************************************************/


#ifndef __NPM_DEPENDENCIE_H__
#define __NPM_DEPENDENCIE_H__

/*******************************************************************************
 *  Function Name : NPM_xmoca_initialise
 *  Description   : Mock behaviour for xmoca_initialise
 ******************************************************************************/

static SYSTEM_STATUS NPM_xmoca_initialise(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_initialise",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_xmoca_configure
 *  Description   : Mock behaviour for xmoca_configure
 ******************************************************************************/

static SYSTEM_STATUS NPM_xmoca_configure(void)
{
    XMoCAConfig *xmoca_config;

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_configure",
                                                                &return_value,
                                                                sizeof(return_value))))

    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_xmoca_l2me_start
 *  Description   : Mock behaviour for xmoca_l2me_start
 ******************************************************************************/

static SYSTEM_STATUS NPM_xmoca_l2me_start(void)
{
    XMoCAL2meQuery l2me_query;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_l2me_start",
                                                                &return_value,
                                                                sizeof(return_value))))

    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_xmoca_open_event_queue
 *  Description   : Mock behaviour for xmoca_open_event_queue
 ******************************************************************************/
static SYSTEM_STATUS NPM_xmoca_open_event_queue(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_open_event_queue",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_xmoca_subscribe_events
 *  Description   : Mock behaviour for xmoca_subscribe_events
 ******************************************************************************/

static SYSTEM_STATUS NPM_xmoca_subscribe_events(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_subscribe_events",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_xmoca_get_status
 *  Description   : Mock behaviour for xmoca_get_status
 ******************************************************************************/

static SYSTEM_STATUS NPM_xmoca_get_status(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_get_status",
                                                                &return_value,
                                                                sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }

    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_xmoca_get_interface_info
 *  Description   : Mock behaviour for xmoca_get_interface_info
 ******************************************************************************/

static SYSTEM_STATUS NPM_xmoca_get_interface_info(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;

    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_get_interface_info",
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

static SYSTEM_STATUS NPM_xmoca_get_caps_ex(void)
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
    return return_value;
}


/*******************************************************************************
 *  Function Name : NPM_xmoca_enable
 *  Description   : Mock behaviour for xmoca_enable
 ******************************************************************************/

static SYSTEM_STATUS NPM_xmoca_enable(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_enable",
                                                                &return_value,
                                                                sizeof(return_value))))

    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_ConfigureInterface
 *  Description   : Mock behaviour for MOCA_ConfigureInterface
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_ConfigureInterface(void)
{

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_ConfigureInterface",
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

static SYSTEM_STATUS NPM_MOCA_GetMocaConfig(void)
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
 *  Function Name : NPM_xmoca_disable
 *  Description   : Mock behaviour for xmoca_disable
 ******************************************************************************/

static SYSTEM_STATUS NPM_xmoca_disable(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_disable",
                                                                &return_value,
                                                                sizeof(return_value))))

    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_xmoca_get_network_info
 *  Description   : Mock behaviour for xmoca_get_network_info
 ******************************************************************************/

static SYSTEM_STATUS NPM_xmoca_get_network_info(void)
{
    XMoCAL2meQuery l2me_query;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_get_network_info",
                                                                &return_value,
                                                                sizeof(return_value))))

    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_xmoca_get_node_info
 *  Description   : Mock behaviour for xmoca_get_node_info
 ******************************************************************************/

static SYSTEM_STATUS NPM_xmoca_get_node_info(void)
{
    XMoCAL2meQuery l2me_query;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_get_node_info",
                                                                &return_value,
                                                                sizeof(return_value))))

    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_xmoca_managed_get_caps
 *  Description   : Mock behaviour for xmoca_managed_get_caps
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
 *  Function Name : NPM_xmoca_managed_query
 *  Description   : Mock behaviour for xmoca_managed_query
 ******************************************************************************/

static SYSTEM_STATUS NPM_xmoca_managed_query(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "xmoca_managed_query",
                                                                &return_value,
                                                                sizeof(return_value))))

    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}

/*******************************************************************************
 *  Function Name : NPM_MOCA_NotifyAPPBridgeInitEvent
 *  Description   : Mock behaviour for MOCA_NotifyAPPBridgeInitEvent
 ******************************************************************************/

static SYSTEM_STATUS NPM_MOCA_NotifyAPPBridgeInitEvent(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value =-1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MOCA_NotifyAPPBridgeInitEvent",
                                                                &return_value,
                                                                sizeof(return_value))))

    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
    }
    return return_value;
}


#endif
