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
*  Project Name      :
*  Task/Module Name  : MOCA HELPER
*  File Name         : moca_lib_interface.c
*  Author            : Kishan Godugu
*  Originated        :
*
*  Description       :This file contains the xmoca library interface definitions.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*system Includes */
#include "type.h"
#include "string.h"
#include <fcntl.h>
#include <sys/stat.h>
#include "errno.h"
#include <unistd.h>

/*CDI Include */
#include "xmoca.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/*ucos headers*/
#include "ucos.h"

/* Intermodule includes */
#include "moca_api.h"
#include "moca_common.h"
#include "moca_lib_interface.h"
#include "moca_cfg.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

static void MocaConfig2XmocaConfig(XMoCAConfig  *xmoca_config,const MOCA_CONFIGURATION    *config);
static void ConvertMocaInterfaceState(const XMoCAStatus *xmoca_status, XMoCAStatus *status);
#ifdef MOCA_DEBUG
static char *MocaInterfaceState2String(uint8_t interface_state);
#endif
static void GetL2MECapabilities(XMoCAIfName interface);

#define MOCA_ENABLE_WAIT_COUNT    10 /* seconds */
/*Every iteration is half a seconf (500ms) hence made loop count as 20 (20*500ms = 10 sec) */
#define MOCA_WAIT_ITERATION_COUNT    (MOCA_ENABLE_WAIT_COUNT*2)

/*******************************************************************************
 *  Function Name : xmocaConvertConfig2xmoca
 *  Description   : This function copy global moca config to local moca structure
 *  Parameters    :xmoca_config: Local moca structure
                  :config: Global moca structure
 *  Returns       : NONE
 ******************************************************************************/

static void MocaConfig2XmocaConfig(
        XMoCAConfig                *xmoca_config,
        const MOCA_CONFIGURATION    *config)
{
    memset_s((void *)xmoca_config, (rsize_t)sizeof(XMoCAConfig), 0, (rsize_t)sizeof(XMoCAConfig));

    xmoca_config->deviceType = (uint32_t)config->xmoca_config.deviceType;
    xmoca_config->isSingleChannel = (uint32_t)config->xmoca_config.isSingleChannel;
    xmoca_config->isPreferredNC = (uint32_t)config->xmoca_config.isPreferredNC;
    xmoca_config->enableBridging = (uint32_t)config->xmoca_config.enableBridging;
    xmoca_config->channelFrequency = config->xmoca_config.channelFrequency;
    xmoca_config->operatingBand = config->xmoca_config.operatingBand;
    xmoca_config->beaconChannel = config->xmoca_config.beaconChannel;
    strncpy((char*)xmoca_config->password, (char*)config->xmoca_config.password, config->xmoca_config.passwordLength);
    xmoca_config->passwordLength = config->xmoca_config.passwordLength;
    xmoca_config->tabooStart = config->xmoca_config.tabooStart;
    xmoca_config->tabooMask = config->xmoca_config.tabooMask;
}

/*******************************************************************************
 *  Function Name : ConvertMocaInterfaceState
 *  Description   : This function to read Actual interface state
 *  Parameters    :status: structure to read actual moca state
                  :xmoca_status: current moca status
 *  Returns       : none
 ******************************************************************************/

static void ConvertMocaInterfaceState(
        const XMoCAStatus       *xmoca_status,
    XMoCAStatus             *interface_status)
{
    interface_status->isNC = xmoca_status->isNC;
    interface_status->failedAdmissions = xmoca_status->failedAdmissions;

    /* Below transition states are handled as a DOWN state . */
    if ((XMOCA_INTERFACE_STATE_LINK_CLOSING == xmoca_status->interfaceState) ||
        (XMOCA_INTERFACE_STATE_LINK_RESETTING == xmoca_status->interfaceState))
    {
        interface_status->interfaceState = XMOCA_INTERFACE_STATE_LINK_DOWN;
    }
    else
    {
        interface_status->interfaceState = xmoca_status->interfaceState;
    }

    /* Do not expect the current frequency value to be valid when link is not up. */
    interface_status->currentFrequency = (XMOCA_INTERFACE_STATE_LINK_UP == xmoca_status->interfaceState) ?
            xmoca_status->currentFrequency : MOCA_CHANNEL_FREQUENCY_UNDEF;
    interface_status->isNC = xmoca_status->isNC;
    interface_status->failedAdmissions = xmoca_status->failedAdmissions;
}


#ifdef MOCA_DEBUG
static char *MocaInterfaceState2String(uint8_t interface_state)
{
    static char temp_str[64];  /* Keep 10+1 char for Hexa value. */
    char *interface_state_str = NULL;

    switch (interface_state)
    {
        case XMOCA_INTERFACE_STATE_LINK_UP:
            interface_state_str = "XMOCA_INTERFACE_STATE_LINK_UP";
            break;
        case XMOCA_INTERFACE_STATE_LINK_DOWN:
            interface_state_str = "XMOCA_INTERFACE_STATE_LINK_DOWN";
            break;
        case XMOCA_INTERFACE_STATE_LINK_SEARCHING:
            interface_state_str = "XMOCA_INTERFACE_STATE_LINK_SEARCHING";
            break;
        case XMOCA_INTERFACE_STATE_LINK_CLOSING:
            interface_state_str = "XMOCA_INTERFACE_STATE_LINK_CLOSING";
            break;
        case XMOCA_INTERFACE_STATE_LINK_IDLE:
            interface_state_str = "XMOCA_INTERFACE_STATE_LINK_IDLE";
            break;
        case XMOCA_INTERFACE_STATE_LINK_RESETTING:
            interface_state_str = "XMOCA_INTERFACE_STATE_LINK_RESETTING";
            break;
        case XMOCA_INTERFACE_STATE_LINK_SLEEP:
            interface_state_str = "XMOCA_INTERFACE_STATE_LINK_SLEEP";
            break;
        case XMOCA_INTERFACE_STATE_LINK_STANDBY:
            interface_state_str = "XMOCA_INTERFACE_STATE_LINK_STANDBY";
            break;
        default:
            snprintf(temp_str, sizeof(temp_str), "<Unknown interface state %#x>", interface_state);
            interface_state_str = temp_str;
            break;
    }
    return interface_state_str;
}

#endif /*#ifdef MOCA_DEBUG*/


MOCA_STATUS MOCA_Intialize(void)
{
    MOCA_STATUS status = MOCA_STATUS_OK;
    int32_t ret = 0;

    MOCA_LOG_FN_ENTRY(("MOCA_Intialize"));

    ret = xmoca_initialise();
    if (ret != 0)
    {
        MOCA_LOG_ERROR(("Initialization of moca_manager failed"));
        MOCA_PRINT_ERRNO();
        status = MOCA_STATUS_XMOCA_INIT_FAILED;
    }
    MOCA_LOG_FN_EXIT(("status:0x%x",status));
    return status;
}

/*******************************************************************************
 *  Function Name : MocaMainEventInit
 *  Description   : This function creates 2 FD's and subscribe for moca events
 *  Parameters    :event_queue_fd: Global structure to hold file FD's
 *  Returns       : MOCA_STATUS_OK: If  Queue and FD creation is passed 
                    MOCA_STATUS_NOT_OK:If Queue and FD creation is failed 
 ******************************************************************************/

MOCA_STATUS MocaMainEventInit(
                    int32_t * event_queue_fd,
                    uint32_t eventMask)
{
    MOCA_STATUS status = MOCA_STATUS_OK;
    int32_t ret = 0;
    int32_t tmp_event_queue_fd = -1;
    MOCA_LOG_FN_ENTRY("MocaMainEventInit");

    tmp_event_queue_fd = xmoca_open_event_queue(XMOCA_EVENT_DEPTH);
    if (tmp_event_queue_fd < 0)
    {
        MOCA_PRINT_ERRNO();
        MOCA_LOG_ERROR(("Error opening the MoCA helper event queue."));
        status = MOCA_STATUS_QUEUE_CREATE_FAILED;
    }
    else
    {
        MOCA_LOG_INFO(("Opened MoCA helper event queue %d.", tmp_event_queue_fd));

        ret = xmoca_subscribe_events(tmp_event_queue_fd, eventMask);
        if (ret != 0)
        {
            MOCA_PRINT_ERRNO();
            MOCA_LOG_ERROR(("Failed to subscribe to event mask %#x on event queue %d: %#x.",
                    eventMask,
                    tmp_event_queue_fd,
                    ret));
            status = MOCA_STATUS_EVENT_SUBSCRIBE_FAILED;
        }
    }

    /* Close the event queue if needed. */
    if ((MOCA_STATUS_OK != status)
        && (tmp_event_queue_fd != -1))
    {
        MOCA_LOG_ERROR(("Closing event queue %d.", tmp_event_queue_fd));
        MOCA_XMoCAUnInit(tmp_event_queue_fd);
    }
    else
    {
        /* Return the event queue. */
        *event_queue_fd = tmp_event_queue_fd;
    }
    MOCA_LOG_FN_EXIT(("status:0x%x",status));
    return status;
}

/*******************************************************************************
 *  Function Name : MOCA_XMoCAUnInit
 *  Description   : This function creates 2 FD's for moca and EPG interaction
 *  Parameters    :event_queue_fd: Global structure to hold file FD's
 *  Returns       : MOCA_STATUS_OK: If Queue and FD creation is passed 
                    MOCA_STATUS_NOT_OK:If Queue and FD creation is failed 
 ******************************************************************************/

void MOCA_XMoCAUnInit(
            int32_t event_queue_fd)
{
    MOCA_LOG_FN_ENTRY(("MOCA_XMoCAUnInit"));

    /* Remove the event queue listener. */
    if (MOCA_INVALID_HANDLE != event_queue_fd)
    {
        xmoca_close_event_queue(event_queue_fd);
        event_queue_fd = MOCA_INVALID_HANDLE;
        xmoca_terminate();
        MOCA_LOG_MILESTONE(("MOCA terminated successfully"));
    }
    MOCA_LOG_FN_EXIT(("Exit"));
}

/*******************************************************************************
 *  Function Name : MocaGetCapabilities
 *  Description   : This function get capabilities of moca interface and updates global structure
 *  Parameters    :ifName: moca0
                  :mocaCaps: Global moca caps structure to hold current HW caps
 *  Returns       : MOCA_STATUS_OK: If xmoca caps read is passes
                    MOCA_STATUS_NOT_OK:If xmoca caps read is failed
 ******************************************************************************/
MOCA_STATUS MOCA_GetCapabilities(
        XMoCAIfName                   ifName,
        MOCA_CAPS                     *mocaCaps)
{
    MOCA_STATUS status = MOCA_STATUS_OK;
    uint32_t version=0;
    int32_t ret=0;
    XMoCACapsV0 moca_capsV0={0};
    XMoCACapsV1 moca_capsV1={0};
    XMoCACapsEx moca_capabilities={0};

    MOCA_LOG_FN_ENTRY(("MocaGetCapabilities"));

    if(NULL != mocaCaps)
    {

        ret = xmoca_get_caps_ex_versions(ifName, &version);
        if (0 != ret)
        {
            MOCA_PRINT_ERRNO();
            MOCA_LOG_INFO(("xmoca_get_caps_ex_version failed on interface \"%s\".", ifName));
            status = MOCA_STATUS_GET_CAPS_FAILED;
        }
        else
        {
            mocaCaps->version = version;
            MOCA_LOG_INFO(("MOCA supported version mask: (%#x)", version));

            if (MOCA_COMMON_BITFIELD_HAS_BIT_SET(version, XMOCA_CAP_V0))
            {
                 /* support for V1.0 */
                moca_capabilities.version = XMOCA_CAP_V0;
                moca_capabilities.capability = &moca_capsV0;
                moca_capabilities.capabilitySize = sizeof(moca_capsV0);

                ret = xmoca_get_caps_ex(ifName, &moca_capabilities);
                if (0 != ret)
                {
                    MOCA_PRINT_ERRNO();
                    MOCA_LOG_ERROR(("xmoca_get_caps_ex for Ver0 failed on interface \"%s\".", ifName));
                    status = MOCA_STATUS_GET_CAPS_EX_FAILED;
                }
                else
                {
                    memcpy_s((void *)&mocaCaps->mocaCapVer.moca_capsV0,
                          (rsize_t)sizeof(XMoCACapsV0),
                          (const void*)&moca_capsV0,
                          (rsize_t)sizeof(XMoCACapsV0));
                }
            }
            else if(MOCA_COMMON_BITFIELD_HAS_BIT_SET(version, XMOCA_CAP_V1))
            {
                /* support for V2.0 */
                moca_capabilities.version = XMOCA_CAP_V1;
                moca_capabilities.capability = &moca_capsV1;
                moca_capabilities.capabilitySize = sizeof(moca_capsV1);

                ret = xmoca_get_caps_ex(ifName, &moca_capabilities);
                if (0 != ret)
                {
                    MOCA_PRINT_ERRNO();
                    MOCA_LOG_ERROR(("xmoca_get_caps_ex for Ver02 failed on interface \"%s\".", ifName));
                    status = MOCA_STATUS_GET_CAPS_EX_FAILED;
                }
                else
                {
                    memcpy_s((void *)&mocaCaps->mocaCapVer.moca_capsV1,
                          (rsize_t)sizeof(XMoCACapsV1),
                          (const void*)&moca_capsV1,
                          (rsize_t)sizeof(XMoCACapsV1));
                }
            }
            else
            {
                /* TO DO: support V1.1*/
                MOCA_LOG_ERROR(("This MOCA Version is not supported !!!"));
                status = MOCA_STATUS_INVALID_CAPS;
            }
        }
    }
    else
    {
        MOCA_LOG_ERROR(("Invalid parameters !!!"));
        status = MOCA_STATUS_INVALID_PARAMS;
    }
    MOCA_LOG_FN_EXIT(("status:%#x",status));
    return status;
}

/*******************************************************************************
 *  Function Name : MOCA_ConfigureInterface
 *  Description   : This function configures moca interface with global moca config
 *  Parameters    :ifName: moca0
                  :config: Global moca structure
 *  Returns       : MOCA_STATUS_OK: If xmoca config is passes
                    MOCA_STATUS_NOT_OK:If xmoca config is fails
 ******************************************************************************/

MOCA_STATUS MOCA_ConfigureInterface(
                    XMoCAIfName                   ifName,
                    const MOCA_CONFIGURATION       *config)
{
    MOCA_STATUS status = MOCA_STATUS_OK;
    XMoCAConfig xmoca_config;
    int32_t ret;

    MOCA_LOG_FN_ENTRY(("MOCA_ConfigureInterface"));

    MocaConfig2XmocaConfig(&xmoca_config,config);

    ret = xmoca_configure(ifName, &xmoca_config);
    if (0 != ret)
    {
        MOCA_PRINT_ERRNO();
        MOCA_LOG_ERROR(("Failed to set MoCA configuration on interface \"%s\":", ifName));
        status = MOCA_STATUS_CONFIGURE_FAILED;
    }
    MOCA_LOG_INFO(("Set MoCA configuration on interface \"%s\":", ifName));
    MOCA_LOG_FN_EXIT(("status:%#x",status));
    return status;
}



/*******************************************************************************
 *  Function Name : MOCA_EnableInterface
 *  Description   : This function Enables moca interface
 *  Parameters    :interface: moca0
 *  Returns       : MOCA_STATUS_OK: If moca Enable is success
                    MOCA_STATUS_NOT_OK: If moca Enable is Fails
 ******************************************************************************/
MOCA_STATUS MOCA_EnableInterface(
        XMoCAIfName   interface)
{
    MOCA_STATUS status = MOCA_STATUS_OK;
    int32_t ret;
    MOCA_CONFIGURATION currentConfig;
    XMoCAStatus moca_status;
    USHORT iterativeCount = MOCA_WAIT_ITERATION_COUNT ;

    MOCA_LOG_FN_ENTRY(("MOCA_EnableInterface"));

    if(MOCA_STATUS_OK != MOCA_GetMocaConfig(&currentConfig))
    {
        MOCA_LOG_ERROR(("Cannot configure and enable the MoCA interface \"%s\" as configuration has not been set.",
                interface));
        status = MOCA_STATUS_NOT_OK;
    }
    else
    {
        /* Check the interface is not already enabled. */
        status = MOCA_GetInterfaceStatus(interface,&moca_status);
        if (MOCA_STATUS_OK != status)
        {
            MOCA_LOG_ERROR(("Failed to get MoCA interface status for \"%s\": %#x.",
                    interface,
                    status));
        } 
        else if (XMOCA_INTERFACE_STATE_LINK_DOWN != moca_status.interfaceState)
        {
            MOCA_LOG_ERROR(("The MoCA interface \"%s\" is already enabled.",
                    interface));
        }

        /* Check the MoCA configuration has been previously set. 
         * Then configure the interface, as it must be done before each enabling.
         */

        else if(MOCA_STATUS_OK != (status = MOCA_ConfigureInterface(interface,&currentConfig)))
        {
            MOCA_LOG_ERROR(("Failed to configure the MoCA interface \"%s\": %#x.",
                    interface,
                    status));
        }
        else
        {
            if(currentConfig.xmoca_config.enableBridging)
            {
                MOCA_LOG_INFO(("Moca Manager trigger BRIDGE INIT\n"));
                MOCA_NotifyAPPBridgeInitEvent();
            }
            /* Now enable the interface. */
            ret = xmoca_enable(interface);
            if (0 != ret)
            {
                status = MOCA_STATUS_ENABLE_FAILED;
                MOCA_PRINT_ERRNO();
                MOCA_LOG_ERROR(("Failed to enable MoCA interface \"%s\": %#x.",
                        interface,
                        status));
            }
            else
            {
                while(iterativeCount)
                {
                    /*
                    This polling mechanisam is added since driver requires some time to 
                    transit from DOWN to SEARCHING/UP state 
                    During this transition no requests are allowed 
                    hence wait till appropritae state is reached
                    Delay in ticks , each tick is 10 milli sec 
                    */
                    OSTimeDly(50);
                    --iterativeCount;
                    status = MOCA_GetInterfaceStatus(interface,&moca_status);
                    if (MOCA_STATUS_OK != status)
                    {
                        MOCA_LOG_ERROR(("Failed to get MoCA interface status after enable request for \"%s\": %#x.",
                                interface,
                                status));
                        continue;
                    } 
                    else if (XMOCA_INTERFACE_STATE_LINK_DOWN != moca_status.interfaceState)
                    {
                        MOCA_LOG_INFO(("The MoCA interface \"%s\" is in state  %d.",
                                interface,moca_status.interfaceState));
                        break;
                    }
                    else 
                    {
                        MOCA_LOG_INFO(("The MoCA interface \"%s\" is in DOWN state ",
                                interface));
                        continue;
                    }
                    
                }
                if ((MOCA_STATUS_OK != status) ||  (XMOCA_INTERFACE_STATE_LINK_DOWN == moca_status.interfaceState))
                {
                    MOCA_LOG_ERROR(("Failed to get MoCA interface status for \"%s\": %#x." 
                    "or STATE is still DOWN moca_status.interfaceState = %d ",
                    interface,status,moca_status.interfaceState));
                }
            }
        }
    }
    MOCA_LOG_MILESTONE(("Enable MoCA interface \"%s\".", interface));

    MOCA_LOG_FN_EXIT(("status:%#x",status));
    return status;
}

/*******************************************************************************
 *  Function Name : MOCA_DisableInterface
 *  Description   : This function disable moca interface
 *  Parameters    :interface: moca0
 *  Returns       : MOCA_STATUS_OK: If moca disable is success
                    MOCA_STATUS_NOT_OK: If moca disable is Fails
 ******************************************************************************/
MOCA_STATUS MOCA_DisableInterface(
        XMoCAIfName interface)
{
    MOCA_STATUS status = MOCA_STATUS_OK;
    int32_t ret;
    XMoCAStatus moca_status;

    MOCA_LOG_FN_ENTRY(("MOCA_DisableInterface"));
    memset_s((void *)&moca_status, (rsize_t)sizeof(XMoCAStatus), 0, (rsize_t)sizeof(XMoCAStatus));

    /* We cannot disable the interface when it's already down.
     * As the state is not cached, get it from helper.
     */
    status = MOCA_GetInterfaceStatus(interface,&moca_status);
    if (MOCA_STATUS_OK != status)
    {
        MOCA_LOG_ERROR(("Failed to get MoCA interface status for \"%s\": %#x.",
                interface,
                status));
        status = MOCA_STATUS_NOT_OK;
    }
    else if (XMOCA_INTERFACE_STATE_LINK_DOWN == moca_status.interfaceState)
    {
        MOCA_LOG_ERROR(("MoCA interface \"%s\" is already down.", interface));
        /* Exit with success. */
    }
    else
    {
        ret = xmoca_disable(interface);
        if (0 != ret)
        {
            MOCA_PRINT_ERRNO();
            MOCA_LOG_ERROR(("Failed to disable MoCA interface \"%s\": %#x.",
                    interface,
                    status));
            status = MOCA_STATUS_DISABLE_FAILED;
        }
    }
    MOCA_LOG_MILESTONE(("Disabled MoCA interface \"%s\".", interface));

    MOCA_LOG_FN_EXIT(("status:%#x",status));
    return status;
}

/*******************************************************************************
 *  Function Name : MOCA_GetInterfaceStatus
 *  Description   : This function gets xmoca interface status
 *  Parameters    :interface: moca0
                  :moca_status: structure to read actual moca state
 *  Returns       : MOCA_STATUS_OK: If xmoca_get_status success
                    MOCA_STATUS_NOT_OK: If xmoca_get_status fails
 ******************************************************************************/
MOCA_STATUS MOCA_GetInterfaceStatus(
        XMoCAIfName    interface,
        XMoCAStatus          *moca_status)
{
    MOCA_STATUS status = MOCA_STATUS_OK;
    int32_t ret;
    XMoCAStatus xmoca_status;

    MOCA_LOG_FN_ENTRY(("MOCA_GetInterfaceStatus"));

    memset_s((void *)(&xmoca_status),(rsize_t)sizeof(XMoCAStatus),
                    0,(rsize_t)sizeof(XMoCAStatus));

    ret = xmoca_get_status(interface, &xmoca_status);
    if (0 != ret)
    {
        MOCA_PRINT_ERRNO();
        MOCA_LOG_ERROR(("xmoca_get_status failed on interface \"%s\". ret =%d", interface,ret));
        status = MOCA_STATUS_GET_STATUS_FAILED;
    }
    else
    {
        MOCA_LOG_INFO(("\n\t------------Interface Status---------------"
                        "\n\tMoCA status of interface \"%s\""
                        "\n\tinterfaceState = \"%s\"(%u)"
                        "\n\tisNC = %u"
                        "\n\tfailedAdmissions = %u"
                        "\n\tcurrentFrequency = %d"
                        "\n\t---------------------------------------------",
                        interface,
                        MocaInterfaceState2String(xmoca_status.interfaceState),
                        xmoca_status.interfaceState,
                        xmoca_status.isNC,
                        xmoca_status.failedAdmissions,
                        xmoca_status.currentFrequency));
    }
    ConvertMocaInterfaceState(&xmoca_status,moca_status);
    MOCA_LOG_FN_EXIT(("status:%#x",status));

    return status;
}

/*******************************************************************************
 *  Function Name : MOCA_GetInterfaceInfo
 *  Description   : This function gets xmoca interface info
 *  Parameters    :interface: moca0
                  :interface_info: structure to read actual moca interface info
 *  Returns       : MOCA_STATUS_OK: If xmoca_get_interface_info success
                    MOCA_STATUS_NOT_OK: If xmoca_get_interface_info fails
 ******************************************************************************/

MOCA_STATUS MOCA_GetInterfaceInfo(
        XMoCAIfName         mocaIFName,
        XMoCAInterfaceInfo  *interface_info)
{
    MOCA_STATUS status = MOCA_STATUS_OK;
    int32_t ret;

    MOCA_LOG_FN_ENTRY(("MOCA_GetInterfaceInfo"));
    memset_s((void *)interface_info,(rsize_t)sizeof(XMoCAInterfaceInfo),
                    0,(rsize_t)sizeof(XMoCAInterfaceInfo));

    ret = xmoca_get_interface_info (mocaIFName, interface_info);
    if (ret != 0)
    {
        MOCA_PRINT_ERRNO();
        MOCA_LOG_ERROR(("xmoca_get_interface_info failed on interface \"%s\".", mocaIFName));
        status = MOCA_STATUS_GET_INTERFACE_INFO_FAILED;
    }
    else
    {
       MOCA_LOG_INFO (("\n\t----------------Interface Info--------------------------"
                 "\n\t MoCA interface information :"
                 "\n\t nodeId                        = %#x"
                 "\n\t txPower                       = %d"
                 "\n\t privacyEnabled                = %d"
                 "\n\t Tx Broadcast Profile      =        \n"
                 "\n\t= %8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x \n"
                 "\n\t= %8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x \n"
                 "\n\t= %8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x \n"
                 "\n\t= %8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x%8.8x \n \n"
                 "\n\t SW Revision =                 %s   "
                 "\n\t----------------------------------------------------------\n",
                 interface_info->nodeId, interface_info->txPower,
                 interface_info->privacyEnabled,
                 interface_info->bcProfile.scMod[0], interface_info->bcProfile.scMod[1],
                 interface_info->bcProfile.scMod[2], interface_info->bcProfile.scMod[3],
                 interface_info->bcProfile.scMod[4], interface_info->bcProfile.scMod[5],
                 interface_info->bcProfile.scMod[6], interface_info->bcProfile.scMod[7],
                 interface_info->bcProfile.scMod[8], interface_info->bcProfile.scMod[9],
                 interface_info->bcProfile.scMod[10], interface_info->bcProfile.scMod[11],
                 interface_info->bcProfile.scMod[12], interface_info->bcProfile.scMod[13],
                 interface_info->bcProfile.scMod[14], interface_info->bcProfile.scMod[15],
                 interface_info->bcProfile.scMod[16], interface_info->bcProfile.scMod[17],
                 interface_info->bcProfile.scMod[18], interface_info->bcProfile.scMod[19],
                 interface_info->bcProfile.scMod[20], interface_info->bcProfile.scMod[21],
                 interface_info->bcProfile.scMod[22], interface_info->bcProfile.scMod[23],
                 interface_info->bcProfile.scMod[24], interface_info->bcProfile.scMod[25],
                 interface_info->bcProfile.scMod[26], interface_info->bcProfile.scMod[27],
                 interface_info->bcProfile.scMod[28], interface_info->bcProfile.scMod[29],
                 interface_info->bcProfile.scMod[30], interface_info->bcProfile.scMod[31], interface_info->swRevision));
    }
    MOCA_LOG_FN_EXIT(("status:%#x",status));

    return status;
}

/*******************************************************************************
 *  Function Name : MOCA_GetInterfaceInfo
 *  Description   : This function gets xmoca network info
 *  Parameters    :mocaIFName: moca0
                  :network_info: structure to read actual moca network info
 *  Returns       : MOCA_STATUS_OK: If xmoca_get_network_info success
                    MOCA_STATUS_NOT_OK: If xmoca_get_network_info fails
 ******************************************************************************/

MOCA_STATUS MOCA_GetNetworkInfo(
        XMoCAIfName         mocaIFName,
        XMoCANetworkInfo   *network_info)

{
    MOCA_STATUS status = MOCA_STATUS_OK;
    int32_t ret;
    MOCA_LOG_FN_ENTRY(("MOCA_GetInterfaceInfo"));

    memset_s((void *)network_info,(rsize_t)sizeof(XMoCANetworkInfo),
                    0,(rsize_t)sizeof(XMoCANetworkInfo));

    ret = xmoca_get_network_info (mocaIFName, network_info);
    if (ret != 0)
    {
        MOCA_PRINT_ERRNO();
        MOCA_LOG_ERROR(("xmoca_get_network_info failed on interface \"%s\".", mocaIFName));
        status = MOCA_STATUS_GET_NETWORK_INFO_FAILED;
    }
    else
    {
        MOCA_LOG_INFO(("\n\t------------Network Info---------------"
                 "\n\t MoCA network information :"
                 "\n\t NC Node Id                    = %#x"
                 "\n\t numConnectedNodes             = %d"
                 "\n\t specVersion                   = %#x "
                 "\n\t---------------------------------------\n",
                 network_info->ncNodeId, network_info->numConnectedNodes, network_info->specVersion));
    }
    
    MOCA_LOG_FN_EXIT(("status:%#x",status));

    return status;
}


/*******************************************************************************
 *  Function Name : MOCA_GetInterfaceInfo
 *  Description   : This function gets xmoca network info
 *  Parameters    :intermocaIFNameface: moca0
                  :node_stats: structure to read actual moca node stats
*  Returns       : MOCA_STATUS_OK: If xmoca_get_node_info success
                    MOCA_STATUS_NOT_OK: If xmoca_get_node_info fails
 ******************************************************************************/

MOCA_STATUS MOCA_GetNodeStats(
        XMoCAIfName         mocaIFName,
        XMoCAMacStats   *node_stats)
{
    MOCA_STATUS status = MOCA_STATUS_OK;
    int32_t ret;
    MOCA_LOG_FN_ENTRY(("MOCA_GetInterfaceInfo"));

    memset_s((void *)node_stats,(rsize_t)sizeof(XMoCAMacStats),
                    0,(rsize_t)sizeof(XMoCAMacStats));

    ret = xmoca_get_node_info (mocaIFName, node_stats);
    if (ret != 0)
    {
        MOCA_PRINT_ERRNO();
        MOCA_LOG_ERROR(("xmoca_get_node_info failed on interface \"%s\".", mocaIFName));
        status = MOCA_STATUS_GET_NODE_STATS_FAILED;
    }
    else
    {
        MOCA_LOG_INFO(("\n\t---------NODE Stats--------------------"
             "\n\t MoCA node information :"
             "\n\t stats.GUID                    = %#x:%#x:%#x:%#x:%#x:%#x:%#x:%#x"
             "\n\t stats.txPkts                  = %d"
             "\n\t stats.rxPkts                  = %d "
             "\n\t-----------------------------------------\n",
             node_stats->nodeGuid[0], node_stats->nodeGuid[1],
             node_stats->nodeGuid[2], node_stats->nodeGuid[3],
             node_stats->nodeGuid[4], node_stats->nodeGuid[5],
             node_stats->nodeGuid[6], node_stats->nodeGuid[7], node_stats->txPktCount, node_stats->rxPktCount));
    }
    
    MOCA_LOG_FN_EXIT(("status:%#x",status));

    return status;
}

/*******************************************************************************
 *  Function Name : MOCA_ResetMOCANetwork
 *  Description   : This function is to reset trigger with NC
 *  Parameters    :NONE
*  Returns       : MOCA_STATUS_OK: If xmoca_get_node_info success
                    MOCA_STATUS_NOT_OK: If xmoca_get_node_info fails
 ******************************************************************************/

MOCA_STATUS MOCA_L2MEReset(XMoCAIfName interface)
{
    MOCA_STATUS status = MOCA_STATUS_OK;
    XMoCAL2meQuery l2me_query;
    int32_t ret;
    
    MOCA_LOG_FN_ENTRY(("MOCA_L2MEReset"));
    memset_s((void *)(&l2me_query),(rsize_t)sizeof(XMoCAL2meQuery),
                    0,(rsize_t)sizeof(XMoCAL2meQuery));

    GetL2MECapabilities(interface);
    l2me_query.operation = XMOCA_L2ME_RESET_REQUEST;
    ret = xmoca_l2me_start (interface, &l2me_query);
    if (ret != 0)
    {
        MOCA_PRINT_ERRNO();
        MOCA_LOG_ERROR(("xmoca_l2me_start() failed on interface \"%s\".", interface));
        status = MOCA_STATUS_L2ME_RESET_COMMAND_FAILED;
    }
    else
    {
        MOCA_LOG_INFO(("xmoca_l2me_start() start returned successfully \n"));
    }
    MOCA_LOG_FN_EXIT(("status:%#x",status));

    return status;}


/*******************************************************************************
 *  Function Name : MOCA_ManagedDeviceQuery
 *  Description   : This function gets Managedd device information 
 *  Parameters    :moca0 as interface 
                  :function: which specifies the type of data requested
                  :managed_info:XMoCAManagedInfo structure
*  Returns       : MOCA_STATUS_OK: If xmoca_get_node_info success
                    MOCA_STATUS_NOT_OK: If xmoca_get_node_info fails
 ******************************************************************************/

MOCA_STATUS MOCA_ManagedDeviceQuery(
                                                XMoCAIfName interface,
                                                uint32_t function,
                                                XMoCAManagedInfo *managedInfo)
{
    uint32_t supportedFunctions;
    MOCA_STATUS status = MOCA_STATUS_OK;
    int32_t ret;

    MOCA_LOG_FN_ENTRY(("MOCA_L2MEReset"));
    ret = xmoca_managed_get_caps (interface, &supportedFunctions);
    if (ret != 0)
    {
        MOCA_PRINT_ERRNO();
        MOCA_LOG_ERROR((" failed on interface \"%s\".", interface));
        status = MOCA_STATUS_MANAGED_GET_CAPS_FAILED;
    }
    else
    {
        MOCA_LOG_INFO(("MoCA Managed Device functions supported = %08x \n", supportedFunctions));
        if(function & supportedFunctions)
        {
            status = xmoca_managed_query(interface,function,managedInfo);
            if (status != 0)
            {
                MOCA_LOG_ERROR (("xmoca_managed_query Failed for function:%d",function));
                status = MOCA_STATUS_MANAGED_DEVICE_QUERY_FAILED;
            }
        }
        else
        {
            MOCA_LOG_ERROR((" Function unsupported on interface \"%s\".", interface));
            status = MOCA_STATUS_MANAGED_GET_CAPS_FAILED;
        }
    }
    MOCA_LOG_FN_EXIT(("status:%#x",status));
    return status;
}


/*******************************************************************************
 *  Function Name : GetL2MECapabilities
 *  Description   : This function is to get the L2ME caps
 *  Parameters    :moca0 as interface 
*  Returns       : NONE
 ******************************************************************************/

static void GetL2MECapabilities(XMoCAIfName interface)
{
    int32_t ret=0;
    uint32_t timeout=0,l2meOperations=0;

    ret = xmoca_l2me_get_caps (interface, &timeout, &l2meOperations);
    if (ret != 0)
    {
        MOCA_PRINT_ERRNO();
        MOCA_LOG_ERROR(("xmoca_l2me_get_caps() failed on interface \"%s\".", interface));
    }
    else
    {
        MOCA_LOG_INFO(("MoCA L2ME Get Caps :"
             "\n\t timeout                       = %d"
             "\n\t l2me operations               = %08x \n", timeout, l2meOperations));
    }
}
