/*****************************************************************************
*  Copyright (c)  : CISCO  Video technologies India Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO  Video technologies India Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  moca_manager
*  Task/Module Name    :  moca_manager: moca api.c
*  File Name           :  moca_api.c
*  Author              :  Kishan Godugu
*  Originated          :  23/02/2018
*
*  Description         :  This module has the API's to be called from core component 
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/* Header definitions */

/* General includes */
#include "type.h"
#include "ucos.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/*CDI Include */
#include "xmoca.h"

/* Intermodule includes */
#include "moca_api.h"
#include "moca_common.h"
#include "moca_cfg.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif



/*******************************************************************************
 *  Function Name : MOCA_API_HelperInit
 *  Description   : MoCA helper initialization will be called from core
 *  Parameters    : NONE
 *  Returns       : MOCA_STATUS_OK : If Moca helper Init is success
 *                  MOCA_STATUS_NOT_OK : If Moca helper Init is failed
 ******************************************************************************/

MOCA_STATUS MOCA_API_HelperInit(void)
{
    MOCA_STATUS retStatus = MOCA_STATUS_NOT_OK;

    MOCA_LOG_FN_ENTRY(("MOCA_API_HelperInit"));

    retStatus = MOCA_ReadConfigValues();
    if(MOCA_STATUS_OK == retStatus)
    {
        retStatus = MOCA_XMoCAInit();
        if(MOCA_STATUS_OK == retStatus)
        {
            retStatus = MOCA_TaskInit();
        }
        else
        {
            retStatus = MOCA_STATUS_INIT_FAILED;
            MOCA_LOG_ERROR(("MOCA_API_HelperInit failed with %#x",retStatus));
        }
    }
    MOCA_LOG_FN_EXIT(("retStatus: 0x%x",retStatus));
    return retStatus;
}

/*******************************************************************************
 *  Function Name : MOCA_API_Activate
 *  Description   : This function is to activate MOCA Network with NVRAM params
 *  Parameters    : NONE
 *  Returns       : MOCA_STATUS_OK : If Moca activation is success
 *                  MOCA_STATUS_NOT_OK : If Moca activation is failed
 ******************************************************************************/

MOCA_STATUS MOCA_API_Activate(void)
{
    MOCA_STATUS retStatus = MOCA_STATUS_NOT_OK;
    MOCA_EV_PAYLOAD mocaPayload ;

    MOCA_LOG_FN_ENTRY(("MOCA_API_Activate"));
    memset_s((void *)(&mocaPayload),(rsize_t)sizeof(MOCA_EV_PAYLOAD),
                                    0,(rsize_t)sizeof(MOCA_EV_PAYLOAD));
    retStatus = MOCA_GetHelperState();
    if(MOCA_STATUS_TASK_INIT_SUCCESS == retStatus ||
       MOCA_STATUS_DISABLED == retStatus)
    {
        mocaPayload.event = MOCA_EV_ACTIVATE;
        mocaPayload.payload = NULL;
        if(-1 != MOCA_WriteFIFO(&mocaPayload))
        {
            retStatus = MOCA_STATUS_OK;
        }
        else
        {
            retStatus = MOCA_STATUS_FIFO_WRITE_FAILED;
        }
    }
    MOCA_LOG_FN_EXIT(("retStatus: 0x%x",retStatus));
    return retStatus;
}


/*******************************************************************************
 *  Function Name : MOCA_API_SetConfigParams
 *  Description   : This function is to configure moca network based on moca settings
 *  Parameters    : moca_config
 *  Returns       : MOCA_STATUS_OK : If Moca reconfigure is success
 *                  MOCA_STATUS_NOT_OK : If Moca reconfigure is failed
 ******************************************************************************/

MOCA_STATUS MOCA_API_SetConfigParams(MOCA_CONFIG_PARAMS *moca_config)
{
    MOCA_STATUS retStatus = MOCA_STATUS_NOT_OK;
    MOCA_EV_PAYLOAD mocaPayload ;

    MOCA_LOG_FN_ENTRY(("MOCA_API_SetConfigParams"));

    retStatus = MOCA_GetHelperState();
    if(MOCA_STATUS_TASK_INIT_SUCCESS == retStatus ||
       MOCA_STATUS_DISABLED == retStatus ||
       MOCA_STATUS_ACTIVATED == retStatus)
    {
        retStatus = MOCA_ValidateConfigParams(moca_config);
        if( retStatus == MOCA_STATUS_OK)
        {
            memset_s((void *)(&mocaPayload),(rsize_t)sizeof(MOCA_EV_PAYLOAD),
                                0,(rsize_t)sizeof(MOCA_EV_PAYLOAD));
            mocaPayload.event = MOCA_EV_SET_PARAMS;
            mocaPayload.payload = (void*)APIPseudoMalloc(sizeof(MOCA_CONFIG_PARAMS));
            if(mocaPayload.payload != NULL)
            {
                memcpy_s((void*)mocaPayload.payload,(rsize_t)sizeof(MOCA_CONFIG_PARAMS),
                            (const void*)moca_config,sizeof(MOCA_CONFIG_PARAMS));
                if(-1 != MOCA_WriteFIFO(&mocaPayload))
                {
                    retStatus = MOCA_STATUS_OK;
                }
                else
                {
                    retStatus = MOCA_STATUS_FIFO_WRITE_FAILED;
                }
            }
            else
            {
                retStatus = MOCA_STATUS_MEMORY_UNAVAILABLE;
            }
        }   
    }
    else
    {
        retStatus = MOCA_STATUS_INIT_FAILED;
        MOCA_LOG_ERROR(("MoCA is not initialized %d",retStatus));
    }
    MOCA_LOG_FN_EXIT(("retStatus: 0x%x",retStatus));
    return retStatus;
}

/*******************************************************************************
 *  Function Name : MOCA_API_Reset
 *  Description   : This function is to reset MOCA Network
 *  Parameters    : NONE
 *  Returns       : MOCA_STATUS_OK : If Moca Reset is success
 *                  MOCA_STATUS_NOT_OK : If Moca Reset is failed
 ******************************************************************************/

MOCA_STATUS MOCA_API_Reset(void)
{
    MOCA_STATUS retStatus = MOCA_STATUS_NOT_OK;
    MOCA_EV_PAYLOAD mocaPayload ;

    MOCA_LOG_FN_ENTRY(("MOCA_API_Reset"));

    retStatus = MOCA_GetHelperState();
    if(MOCA_STATUS_ACTIVATED == retStatus)
    {
        memset_s((void *)(&mocaPayload),(rsize_t)sizeof(MOCA_EV_PAYLOAD),
                                        0,(rsize_t)sizeof(MOCA_EV_PAYLOAD));

        mocaPayload.event = MOCA_EV_RESET;
        mocaPayload.payload = NULL;
        if(-1 != MOCA_WriteFIFO(&mocaPayload))
        {
            retStatus = MOCA_STATUS_OK;
        }
        else
        {
            retStatus = MOCA_STATUS_FIFO_WRITE_FAILED;
        }
    }
    else
    {
        MOCA_LOG_ERROR(("MOCA_API_Reset error %d",retStatus));
    }

    MOCA_LOG_FN_EXIT(("retStatus: 0x%x",retStatus));
    return retStatus;
}

/*******************************************************************************
 *  Function Name : MOCA_API_DisableMOCA
 *  Description   : This function is to Disable MOCA Network
 *  Parameters    : NONE
 *  Returns       : MOCA_STATUS_OK : If Moca Disable is success
 *                  MOCA_STATUS_NOT_OK : If Moca Disable is failed
 ******************************************************************************/

MOCA_STATUS MOCA_API_Disable(void)
{
    MOCA_STATUS retStatus = MOCA_STATUS_NOT_OK;
    MOCA_EV_PAYLOAD mocaPayload ;

    MOCA_LOG_FN_ENTRY(("MOCA_API_DisableMOCA"));
    memset_s((void *)(&mocaPayload),(rsize_t)sizeof(MOCA_EV_PAYLOAD),
                                    0,(rsize_t)sizeof(MOCA_EV_PAYLOAD));
    retStatus = MOCA_GetHelperState();
    if(MOCA_STATUS_ACTIVATED == retStatus)
    {
        mocaPayload.event = MOCA_EV_DISABLE;
        mocaPayload.payload = NULL;
        if(-1 != MOCA_WriteFIFO(&mocaPayload))
        {
            retStatus = MOCA_STATUS_OK;
        }
        else
        {
            retStatus = MOCA_STATUS_FIFO_WRITE_FAILED;
        }
    }
    else
    {
        MOCA_LOG_ERROR(("MOCA_API_Disable error %d",retStatus));
    }

    MOCA_LOG_FN_EXIT(("retStatus: 0x%x",retStatus));
    return retStatus;
}

/*******************************************************************************
 *  Function Name : MOCA_API_RegisterMocaEventHandler
 *  Description   : This function is to Register MOCA event handler Callback
 *  Parameters    : MOCAEventHandler: hanlder to be registered
 *  Returns       : NONE
 ******************************************************************************/

MOCA_HANDLE MOCA_API_RegisterEventHandler(MOCAEventHandler handler, ULONG mask)
{
    MOCA_STATUS retStatus = MOCA_STATUS_NOT_OK;
    MOCA_HANDLE mocaHandle = MOCA_HANDLE_INVALID;

    MOCA_LOG_FN_ENTRY(("MOCA_API_RegisterMocaEventHandler"));
    MOCA_LOG_INFO(("MOCA_API_RegisterMocaEventHandler handler:%#x, mask:%#x",handler,mask));

    retStatus = MOCA_GetHelperState();
    if(MOCA_STATUS_TASK_INIT_SUCCESS == retStatus ||
       MOCA_STATUS_DISABLED == retStatus ||
       MOCA_STATUS_ACTIVATED == retStatus)
    {
        mocaHandle = MOCA_RegisterEventHandler(handler,mask);
        MOCA_LOG_INFO(("MOCA_API_RegisterEventHandler Success mocaHandle:%#x",mocaHandle));
    }
    else
    {
        MOCA_LOG_ERROR(("MOCA_API_RegisterEventHandler Failed",retStatus));
    }
    MOCA_LOG_FN_EXIT(("retStatus: 0x%x and mocaHandle:%#x",retStatus,mocaHandle));
    return mocaHandle;
}

/*******************************************************************************
 *  Function Name : MOCA_API_UpdateEventHandlerMask
 *  Description   : This function is to Register MOCA event handler Callback
 *  Parameters    : MOCAEventHandler: hanlder to be registered
 *  Returns       : NONE
 ******************************************************************************/

MOCA_STATUS MOCA_API_UpdateEventHandlerMask(MOCA_HANDLE handler, ULONG mask)
{
    MOCA_STATUS retStatus = MOCA_STATUS_NOT_OK;

    MOCA_LOG_FN_ENTRY(("MOCA_API_UpdateEventHandlerMask"));
    MOCA_LOG_INFO(("MOCA_API_UpdateEventHandlerMask handler:%#x, mask:%#x",handler,mask));

    retStatus = MOCA_GetHelperState();
    if(MOCA_STATUS_TASK_INIT_SUCCESS == retStatus ||
       MOCA_STATUS_DISABLED == retStatus ||
       MOCA_STATUS_ACTIVATED == retStatus)
    {
        retStatus = MOCA_UpdateEventHandlerMask(handler,mask);
        if(MOCA_STATUS_OK != retStatus)
        {
            MOCA_LOG_ERROR(("MOCA_API_UpdateEventHandlerMask Failed mocaHandle:%#x",retStatus));
        }
    }
    else
    {
        MOCA_LOG_ERROR(("MOCA_API_UpdateEventHandlerMask Failed",retStatus));
    }
    MOCA_LOG_FN_EXIT(("retStatus: 0x%x ",retStatus));
    return retStatus;
}

/*******************************************************************************
 *  Function Name : MOCA_API_GetDeviceInfo
 *  Description   : This function is to get device information
 *  Parameters    : NONE
 *  Returns       : MOCA_STATUS_OK : If MOCA_API_GetDeviceInfo is success
 *                  MOCA_STATUS_NOT_OK : If MOCA_API_GetDeviceInfo is failed
 ******************************************************************************/

MOCA_STATUS MOCA_API_GetDeviceInfo(MOCA_DEVICE_INFO *devInfo)
{
    MOCA_STATUS retStatus = MOCA_STATUS_NOT_OK;

    MOCA_LOG_FN_ENTRY(("MOCA_API_DisableMOCA"));

    retStatus = MOCA_DiagnosticsGetDeviceInfo(devInfo);

    MOCA_LOG_FN_EXIT(("retStatus: 0x%x",retStatus));
    return retStatus;
}


/*******************************************************************************
 *  Function Name : MOCA_API_GetInterfaceInfo
 *  Description   : This function is to get interface information
 *  Parameters    : NONE
 *  Returns       : MOCA_STATUS_OK : If MOCA_API_GetInterfaceInfo is success
 *                  MOCA_STATUS_NOT_OK : If MOCA_API_GetInterfaceInfo is failed
 ******************************************************************************/

MOCA_STATUS MOCA_API_GetInterfaceInfo(MOCA_INTERFACE_INFO *InterfaceInfo)
{
    MOCA_STATUS retStatus = MOCA_STATUS_NOT_OK;

    MOCA_LOG_FN_ENTRY(("MOCA_API_DisableMOCA"));

    retStatus = MOCA_DiagnosticsGetInterfaceinfo(InterfaceInfo);

    MOCA_LOG_FN_EXIT(("retStatus: 0x%x",retStatus));
    return retStatus;
}

/*******************************************************************************
 *  Function Name : MOCA_API_GetNetworkInfo
 *  Description   : This function is to get network information
 *  Parameters    : NONE
 *  Returns       : MOCA_STATUS_OK : If MOCA_API_GetNWInfo is success
 *                  MOCA_STATUS_NOT_OK : If MOCA_API_GetNWInfo is failed
 ******************************************************************************/

MOCA_STATUS MOCA_API_GetNetworkInfo(MOCA_NETWORK_INFO *NWInfo)
{
    MOCA_STATUS retStatus = MOCA_STATUS_NOT_OK;

    MOCA_LOG_FN_ENTRY(("MOCA_API_DisableMOCA"));

    retStatus = MOCA_DiagnosticsGetNetworkInfo(NWInfo);

    MOCA_LOG_FN_EXIT(("retStatus: 0x%x",retStatus));
    return retStatus;
}

/*******************************************************************************
 *  Function Name : MOCA_API_GetDefaultConfig
 *  Description   : This function is to get moca default config values defined in moca.cfg
 *  Parameters    : NONE
 *  Returns       : MOCA_STATUS_OK : If MOCA_API_GetDefaultConfig is success
 *                  MOCA_STATUS_NOT_OK : If MOCA_API_GetDefaultConfig is failed
 ******************************************************************************/

MOCA_STATUS MOCA_API_GetDefaultConfig(MOCA_CONFIG_PARAMS *mocaConfigParams)
{
    MOCA_STATUS retStatus = MOCA_STATUS_NOT_OK;
    MOCA_LOG_FN_ENTRY(("MOCA_API_GetDefaultConfig"));
    retStatus = MOCA_GetHelperState();
    if((MOCA_STATUS_TASK_INIT_SUCCESS == retStatus) ||
       (MOCA_STATUS_DISABLED == retStatus )||
       (MOCA_STATUS_ACTIVATED == retStatus ) ||
       (MOCA_STATUS_CFG_READ_OK == retStatus )||
       (MOCA_STATUS_INIT_SUCCESS == retStatus ))
    {
        retStatus = MOCA_GetMocaDefaultConfig(mocaConfigParams);
    }
    MOCA_LOG_FN_EXIT(("retStatus: 0x%x",retStatus));
    return retStatus;
}

