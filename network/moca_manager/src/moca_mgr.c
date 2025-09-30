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
*  File Name         : moca_mgr.c
*  Author            : Kishan Godugu
*  Originated        :
*
*  Description       : This file is responsible for MOCA initialization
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

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/*CDI Include */
#include "xmoca.h"

/*ucos headers*/
#include "ucos.h"

/* Intermodule includes */
#include "moca_api.h"
#include "moca_common.h"
#include "moca_cfg.h"
#include "moca_lib_interface.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

/*Global scope Variables*/
static MOCA_STATUS f_mocaHelperState = MOCA_STATUS_UNDEF;
static MOCA_RECONFIGURE_REQ f_ReConfigReq = MOCA_INVALID_REQ;
/* Static Variables */
static MOCA_CAPS f_mocaHWCaps; /*Cache Capabilities */
static MOCA_FD f_mocaEventFD;

/* Internal Macro defines */
#define MOCA_FIFO_PATH                      "/fifo/mocafifo"

/* Static Function Prototypes*/
static MOCA_STATUS AddMocaFifoFDs(int32_t *event_read_fd,int32_t *event_write_fd);
MOCA_STATUS CloseMocaFifoFDs(int32_t moca_read_fifo_fd,int32_t moca_write_fifo_fd);
static BOOLEAN IsMoCAInitAllowed(void);


static uint32_t eventMask = ( XMOCA_EVENT_NODE_JOINED
                            | XMOCA_EVENT_NODE_DROPPED
                            | XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED
                            | XMOCA_EVENT_NETWORK_NC_HANDOFF
                            | XMOCA_EVENT_NETWORK_RESET
                            | XMOCA_EVENT_RESET_FAILED
                            | XMOCA_EVENT_L2ME_SUCCESS
                            | XMOCA_EVENT_L2ME_FAILED);

/*******************************************************************************
 *  Function Name : AddMocaFifoFDs
 *  Description   : This function creates 2 FD's for moca and EPG interaction
 *  Parameters    :event_queue_fd: Global structure to hold file FD's
 *  Returns       : SYSTEMCONFIG_STATUS_OK: If  FD creation is passed
                    SYSTEMCONFIG_STATUS_NOT_OK:If FD creation is failed
 ******************************************************************************/

static MOCA_STATUS AddMocaFifoFDs(int32_t *event_read_fd,int32_t *event_write_fd)
{
    MOCA_STATUS status = MOCA_STATUS_OK;
    int32_t  rv = MOCA_INVALID_HANDLE;

    MOCA_LOG_FN_ENTRY(("AddMocaFifoFDs"));

    *event_read_fd = MOCA_INVALID_HANDLE;
    *event_write_fd = MOCA_INVALID_HANDLE;

    rv = mkfifo(MOCA_FIFO_PATH, S_IRWXU);
    if (rv != 0)
    {
        MOCA_LOG_ERROR((" Unable to create MOCA fifo %s",MOCA_FIFO_PATH));
        status = MOCA_STATUS_FIFO_CREATE_FAILED;
    }
    else
    {
        *event_read_fd = open(MOCA_FIFO_PATH, O_NONBLOCK|O_RDONLY);
        *event_write_fd = open(MOCA_FIFO_PATH, O_WRONLY);
        if ((*event_read_fd <0 ) || (*event_write_fd < 0))
        {
            MOCA_LOG_ERROR(("Opening %s failed for reading or Writing, ReadFd: %d Write fd : %d ",
                MOCA_FIFO_PATH,*event_read_fd,*event_write_fd));
            status = MOCA_STATUS_FILE_OPEN_FAILED;
        }
    }
    unlink(MOCA_FIFO_PATH);
    MOCA_LOG_FN_EXIT(("status:0x%x",status));
    return status;
}

/*******************************************************************************
 *  Function Name : CloseMocaFifoFDs
 *  Description   : This function closes 2 FD's which are created for moca and EPG interaction
 *  Parameters    : moca_read_fifo_fd: FIFO read FD to be closed
                    moca_write_fifo_fd: FIFO write FD to be closed
 *  Returns       : SYSTEMCONFIG_STATUS_OK: If Queue and FD creation is passed
                    SYSTEMCONFIG_STATUS_NOT_OK:If Queue and FD creation is failed
 ******************************************************************************/

MOCA_STATUS CloseMocaFifoFDs(
                           int32_t moca_read_fifo_fd,
                           int32_t moca_write_fifo_fd)
{
    MOCA_STATUS status = MOCA_STATUS_NOT_OK;

    MOCA_LOG_FN_ENTRY(("CloseMocaFifoFDs"));

    if(moca_read_fifo_fd != MOCA_INVALID_HANDLE &&
        moca_write_fifo_fd != MOCA_INVALID_HANDLE)
    {
        close(moca_read_fifo_fd);
        close(moca_write_fifo_fd);
        moca_read_fifo_fd = MOCA_INVALID_HANDLE;
        moca_write_fifo_fd = MOCA_INVALID_HANDLE;
        unlink(MOCA_FIFO_PATH);
        status = MOCA_STATUS_OK;
    }
    MOCA_LOG_FN_EXIT(("status:0x%x",status));
    return status;
}

/*******************************************************************************
 *  Function Name : IsMoCAInitAllowed
 *  Description   : This function checks if MOCA HW is capable to handle project requirements
 *  Parameters    :none
 *  Returns       : MOCA_STATUS_OK: If Moca Init is allowed
                    MOCA_STATUS_NOT_OK: If Moca init is disallowed
 ******************************************************************************/

static BOOLEAN IsMoCAInitAllowed(void)
{
    MOCA_STATUS m_status = TRUE;
    uint32_t version = f_mocaHWCaps.version;
    uint32_t mocaFeatures = 0;
    MOCA_CONFIGURATION moca_config;

    switch (version)
    {
        case XMOCA_CAP_V1:
        {
            MOCA_GetMocaConfig(&moca_config);
            mocaFeatures = f_mocaHWCaps.mocaCapVer.moca_capsV1.basicFeatures;
            /* If HW does not support Fail MOCA initialization*/
            if(((mocaFeatures & XMOCA_FEATURE_HANDOFF_ON_DISABLE)   == XMOCA_FEATURE_HANDOFF_ON_DISABLE) ||
               ((mocaFeatures & XMOCA_FEATURE_BEACON_POWER_CONTROL) != XMOCA_FEATURE_BEACON_POWER_CONTROL) ||
               ((mocaFeatures & XMOCA_FEATURE_QAM_256_CONSTELLATION)!= XMOCA_FEATURE_QAM_256_CONSTELLATION) ||
               ((mocaFeatures & XMOCA_FEATURE_OSP_DEV)              != XMOCA_FEATURE_OSP_DEV) ||
               ((mocaFeatures & XMOCA_FEATURE_NON_OSP_DEV)          != XMOCA_FEATURE_NON_OSP_DEV) ||
               ((mocaFeatures & XMOCA_FEATURE_INTERMEDIATE_DEV)     != XMOCA_FEATURE_INTERMEDIATE_DEV) ||
               ((mocaFeatures & XMOCA_FEATURE_AUTO_RECONNECT)       != XMOCA_FEATURE_AUTO_RECONNECT) ||
               ((mocaFeatures & XMOCA_FEATURE_L2ME_SUPPORTED)      != XMOCA_FEATURE_L2ME_SUPPORTED) )
            {
                m_status = FALSE;
            }
            /*STB fails MoCA initialization if this capability is enabled. */
            if(mocaFeatures & XMOCA_FEATURE_SEARCH_MAY_HALT)
            {
                MOCA_LOG_ERROR(("XMOCA_FEATURE_SEARCH_MAY_HALT is enabled in HW, which should not be enabled"));
                m_status = FALSE;
            }
            /*XMOCA_FEATURE_NC_SUPPORTED */
            if((mocaFeatures & XMOCA_FEATURE_NC_SUPPORTED) &&
                (moca_config.xmoca_config.isPreferredNC == MOCA_CONFIG_UNDEFINED))
            {
                moca_config.xmoca_config.isPreferredNC = 1;
            }
            else if(((mocaFeatures & XMOCA_FEATURE_NC_SUPPORTED) != XMOCA_FEATURE_NC_SUPPORTED)&&
                moca_config.xmoca_config.isPreferredNC == 1)
            {
                MOCA_LOG_ERROR(("NC is not supported by HW which Config request"));
                m_status = FALSE;
            }
            else if(((mocaFeatures & XMOCA_FEATURE_NC_SUPPORTED) != XMOCA_FEATURE_NC_SUPPORTED)&&
                moca_config.xmoca_config.isPreferredNC == MOCA_CONFIG_UNDEFINED)
            {
                moca_config.xmoca_config.isPreferredNC = 0;
            }
            MOCA_SetMocaConfig(&moca_config);
            break;
        }

        case XMOCA_CAP_V0:
        default:
        {
            MOCA_LOG_ERROR(("MOCA Version not supported "));
            m_status = FALSE;
            break;
        }
    }
    return m_status;
}

/*******************************************************************************
 *  Function Name : MOCA_XMoCAInit
 *  Description   : Intialize xmoca and sets the moca Init flag.
 *  Parameters    : NONE
 *  Returns       : SYSTEMCONFIG_STATUS_OK : If Moca Init is success
 *                  SYSTEMCONFIG_STATUS_NOT_OK : If Moca Init is failed
 ******************************************************************************/

MOCA_STATUS MOCA_XMoCAInit(void)
{
    MOCA_STATUS status = MOCA_STATUS_NOT_OK;
    errno_t err_status = EINVAL;

    MOCA_LOG_FN_ENTRY(("MOCA_XMoCAInit"));

    do
    {
        err_status = memset_s((void *)(&f_mocaHWCaps),(rsize_t)sizeof(MOCA_CAPS),
                                0,(rsize_t)sizeof(MOCA_CAPS));
        if(EOK != err_status)
        {
            MOCA_LOG_ERROR(("MOCA_XMoCAInit Memset failed for f_mocaHWCaps[%d]",
                            err_status));
            break;
        }

        err_status = memset_s((void *)(&f_mocaEventFD),(rsize_t)sizeof(MOCA_FD),
                              0,(rsize_t)sizeof(MOCA_FD));
        if(EOK != err_status)
        {
            MOCA_LOG_ERROR(("MOCA_XMoCAInit Memset failed for f_mocaEventFD[%d]",
                            err_status));
            break;
        }

        //TODO: Implementation to read compatible moca interface from available interfaces
        // Remove below line once done
        if(EOK != (strcpy_s ((char *)f_mocaEventFD.moca_if_name, IF_NAMESIZE,(const char *) DEFAULT_MOCA_INTERFACE)))
        {
            MOCA_LOG_ERROR(("MOCA_XMoCAInit strcpy failed for f_mocaEventFD.moca_if_name[%d]",
                            err_status));
            break;
        }

        if(MOCA_STATUS_CFG_READ_OK == MOCA_GetHelperState())
        {
            MOCA_LOG_INFO(("moca.cfg Parsed Successfully"));

            status = MOCA_Intialize();
            if (MOCA_STATUS_OK != status)
            {
                MOCA_SetHelperState(MOCA_STATUS_INIT_FAILED);
                break;
            }

            if(MOCA_STATUS_OK != (status = MOCA_GetCapabilities(f_mocaEventFD.moca_if_name,&f_mocaHWCaps)))
            {
                MOCA_SetHelperState(status);
                break;
            }

            if(TRUE != IsMoCAInitAllowed())
            {
                MOCA_SetHelperState(MOCA_STATUS_HW_NOT_SUPPORTED);
                status = MOCA_STATUS_HW_NOT_SUPPORTED;
                MOCA_LOG_ERROR(("MOCA HW not compatible on interface \"%s\":", f_mocaEventFD.moca_if_name));
                break;
            }

            status = MocaMainEventInit(&f_mocaEventFD.moca_event_fd,eventMask);
            if (MOCA_STATUS_OK != status)
            {
                MOCA_SetHelperState(status);
                break;
            }

            /* Add MOCA FIFO Read and Write fd's. */
            status = AddMocaFifoFDs(&f_mocaEventFD.moca_read_fifo_fd,&f_mocaEventFD.moca_write_fifo_fd);
            if (MOCA_STATUS_OK != status)
            {
                MOCA_XMoCAUnInit(f_mocaEventFD.moca_event_fd);
                MOCA_SetHelperState(status);
                break;
            }
            else
            {
                MOCA_AppServicesInit();
                MOCA_LOG_INFO(("Moca Init Successful"));
                MOCA_SetHelperState(MOCA_STATUS_INIT_SUCCESS);
            }
        }
        else
        {
            MOCA_LOG_ERROR(("MOCA Init  failed reason: %d",MOCA_GetHelperState()));
        }
    }while(FALSE);

    MOCA_LOG_FN_EXIT((" status : 0x%x",status));
    return status;
}


/*******************************************************************************
 *  Function Name : MOCA_GetPollParams
 *  Description   : Function to get the MOCA poll params .
 *  Parameters    : NONE
 *  Returns       : MOCA_STATUS_OK : If poll params copy is success
 *                  MOCA_STATUS_NOT_OK : If poll params copy is failed
 ******************************************************************************/
MOCA_STATUS MOCA_GetPollParams(MOCA_FD *moca_event_fd)
{
    MOCA_STATUS status = MOCA_STATUS_OK;

    MOCA_LOG_FN_ENTRY("MOCA_GetPollParams");
    memcpy_s((void*)moca_event_fd,(rsize_t)sizeof(MOCA_FD),
            (const void*)&f_mocaEventFD,sizeof(MOCA_FD));
    MOCA_LOG_FN_EXIT((" status : 0x%x",status));
    return status;
}

/*******************************************************************************
 *  Function Name : MOCA_SetConfigParams
 *  Description   : Function to MOCA_SetConfigParams
 *  Parameters    : NONE
 *  Returns       : MOCA_STATUS_OK : If  params copy is success
 *                  MOCA_STATUS_NOT_OK : If params copy is failed
 ******************************************************************************/
MOCA_STATUS MOCA_SetConfigParams(void *payload)
{
    MOCA_STATUS ret_status = MOCA_STATUS_OK;
    MOCA_CONFIG_PARAMS *moca_config = (MOCA_CONFIG_PARAMS*)payload;

    MOCA_LOG_FN_ENTRY(("MOCA_SetConfigParams"));
    ret_status = MOCA_CopyEPGConfig2MOCAConfig(moca_config);
    if(MOCA_STATUS_OK == ret_status)
    {
        XMoCAStatus  moca_status = {0};
        ret_status = MOCA_GetInterfaceStatus( f_mocaEventFD.moca_if_name, &moca_status);
        if ((ret_status == MOCA_STATUS_OK) &&
            (moca_status.interfaceState == XMOCA_INTERFACE_STATE_LINK_UP))
        {
            /* Once MoCA is disabled NODE DROPPED Event will be sent by drivers
            ENable MOCA is handled in DROP event*/
            ret_status = MOCA_DisableInterface(f_mocaEventFD.moca_if_name);
            if( ret_status == MOCA_STATUS_OK)
            {
                MOCA_SetReConfigureReq(MOCA_RE_ACTIVATE_REQ);
                MOCA_LOG_INFO(("MOCA_SetReConfigureReq::MOCA_RE_ACTIVATE_REQ"));
            }
        }
        else if ((ret_status == MOCA_STATUS_OK) &&
            (moca_status.interfaceState == XMOCA_INTERFACE_STATE_LINK_SEARCHING))
        {
            ret_status = MOCA_DisableInterface(f_mocaEventFD.moca_if_name);
            if (ret_status == MOCA_STATUS_OK)
            {
                ret_status = MOCA_EnableInterface(f_mocaEventFD.moca_if_name);
            }
        }
    }
    else
    {
        MOCA_LOG_ERROR(("MOCA_SetConfigParams Failed "));
        ret_status = MOCA_STATUS_CFG_ERROR;
    }
    MOCA_LOG_FN_EXIT((" status : 0x%x",ret_status));
    return ret_status;
}

/*******************************************************************************
 *  Function Name : MOCA_SetReConfigureReq
 *  Description   : Function to read FIFO
 *  Parameters    : Activate or configure
 *  Returns       : NONE
 ******************************************************************************/

void MOCA_SetReConfigureReq(MOCA_RECONFIGURE_REQ val)
{
    f_ReConfigReq = val;
    MOCA_LOG_INFO(("f_ReConfigReq =%d",f_ReConfigReq));
}

/*******************************************************************************
 *  Function Name : MOCA_GetReConfigureReq
 *  Description   : Function to get ReConfigure Request status
 *  Parameters    : NONE
 *  Returns       : current reconfig request value
 ******************************************************************************/

MOCA_RECONFIGURE_REQ MOCA_GetReConfigureReq(void)
{
    MOCA_LOG_INFO(("f_ReConfigReq =%d",f_ReConfigReq));
    return f_ReConfigReq;
}

/*******************************************************************************
 *  Function Name : MOCA_SetHelperState
 *  Description   : Function to set helper status to g_mocaHelperStatus
 *  Parameters    : uint32_t:MOCA_STATUS value
 *  Returns       : NONE
 ******************************************************************************/

void MOCA_SetHelperState(MOCA_STATUS status)
{
    f_mocaHelperState = status;
}

/*******************************************************************************
 *  Function Name : MOCA_GetHelperState
 *  Description   : Function to get helper status
 *  Parameters    : NONE
 *  Returns       : MOCA_STATUS value of g_mocaHelperStatus
 ******************************************************************************/

MOCA_STATUS MOCA_GetHelperState(void)
{
    return f_mocaHelperState;
}

/*******************************************************************************
 *  Function Name : MOCA_Activate
 *  Description   : Function to activate MOCA
 *  Parameters    : NONE
 *  Returns       : MOCA_STATUS_OK : If poll params copy is success
 *                  MOCA_STATUS_NOT_OK : If poll params copy is failed
 ******************************************************************************/
MOCA_STATUS MOCA_Activate(void *payload)
{
    MOCA_STATUS ret_status = MOCA_STATUS_OK;

    MOCA_LOG_FN_ENTRY(("MOCA_Activate"));
    ret_status =MOCA_EnableInterface(f_mocaEventFD.moca_if_name);

    if(MOCA_STATUS_OK != ret_status)
    {
        MOCA_LOG_ERROR(("MOCA_Activate Failed "));
        ret_status = MOCA_STATUS_ACTIVATE_FAILED;
        MOCA_SetHelperState(MOCA_STATUS_ACTIVATE_FAILED);
    }
    else
    {
        MOCA_SetHelperState(MOCA_STATUS_ACTIVATED);
    }
    MOCA_LOG_FN_EXIT((" status : 0x%x",ret_status));
    return ret_status;
}

/*******************************************************************************
 *  Function Name : MOCA_EnableMoca
 *  Description   : Function to Enable MOCA
 *  Parameters    : NONE
 *  Returns       : MOCA_STATUS_OK : If Enable is success
 *                  MOCA_STATUS_NOT_OK : If Enable is failed
 ******************************************************************************/

MOCA_STATUS MOCA_EnableMoca(void *payload)
{
    MOCA_STATUS status = MOCA_STATUS_OK;

    MOCA_LOG_FN_ENTRY(("MOCA_EnableMoca"));
    status = MOCA_EnableInterface(f_mocaEventFD.moca_if_name);
    if(MOCA_STATUS_OK != status)
    {
        MOCA_LOG_FATAL(("MoCA Enable Failed"));
    }

    MOCA_LOG_FN_EXIT((" status : 0x%x",status));
    return status;
}

/*******************************************************************************
 *  Function Name : MOCA_DisableMoca
 *  Description   : Function to Disable MOCA
 *  Parameters    : NONE
 *  Returns       : MOCA_STATUS_OK : If Disble is success
 *                  MOCA_STATUS_NOT_OK : If Disble is failed
 ******************************************************************************/

MOCA_STATUS MOCA_DisableMoca(void *payload)
{
    MOCA_STATUS status = MOCA_STATUS_OK;

    MOCA_LOG_FN_ENTRY(("MOCA_DisableMoca"));

    status = MOCA_DisableInterface(f_mocaEventFD.moca_if_name);
    if(MOCA_STATUS_OK != status)
    {
        MOCA_LOG_FATAL(("MoCA Disable Failed"));
    }
    else
    {
        MOCA_SetHelperState(MOCA_STATUS_DISABLED);
        /* There are scenarios where EPG/Application can request for reconfigure
        moca connection and before setparams req is completeley processed (disable follwed by enable
        with new config params)
        Disable request can come ,Hence mark MOCA_CONFIGURE_TRUE.
        so that only config is done and not activation  */
        if(MOCA_GetReConfigureReq() == MOCA_RE_ACTIVATE_REQ)
        {
            MOCA_SetReConfigureReq(MOCA_CONFIGURE_REQ);
        }
    }

    MOCA_LOG_FN_EXIT((" status : 0x%x",status));
    return status;
}

/*******************************************************************************
 *  Function Name : MOCA_ResetMoca
 *  Description   : Function to Reset MOCA
 *  Parameters    : NONE
 *  Returns       : MOCA_STATUS_OK : If Disble is success
 *                  MOCA_STATUS_NOT_OK : If Disble is failed
 ******************************************************************************/

MOCA_STATUS MOCA_ResetMoca(void *payload)
{
    MOCA_STATUS status = MOCA_STATUS_OK;

    MOCA_LOG_FN_ENTRY(("MOCA_DisableMoca"));
    status = MOCA_L2MEReset(f_mocaEventFD.moca_if_name);
    if(MOCA_STATUS_OK != status)
    {
        MOCA_LOG_FATAL(("MoCA Reset Failed"));
    }

    MOCA_LOG_FN_EXIT((" status : 0x%x",status));
    return status;
}

/*******************************************************************************
 *  Function Name : MOCA_WriteFIFO
 *  Description   : Function to write to FIFO
 *  Parameters    : NONE
 *  Returns       : int32_t: Number of bytes written. else -1
 ******************************************************************************/
int32_t MOCA_WriteFIFO(MOCA_EV_PAYLOAD *moca_pld)
{
    return write(f_mocaEventFD.moca_write_fifo_fd,moca_pld,sizeof(MOCA_EV_PAYLOAD));
}

/*******************************************************************************
 *  Function Name : MOCA_ReadFIFO
 *  Description   : Function to read FIFO
 *  Parameters    : NONE
 *  Returns       : int32_t: Number of bytes read. else -1
 ******************************************************************************/

int32_t MOCA_ReadFIFO(MOCA_EV_PAYLOAD *moca_pld)
{
    return read(f_mocaEventFD.moca_read_fifo_fd,moca_pld,sizeof(MOCA_EV_PAYLOAD));
}

/*******************************************************************************
 *  Function Name : MOCA_CurFrequency2ChnlFrequency
 *  Description   : Function to convert channelFrequency to  FIFO
 *  Parameters    : NONE
 *  Returns       : int32_t: channel frequency else 0 will be sent
 ******************************************************************************/

uint32_t MOCA_CurFrequency2ChnlFrequency(uint32_t currentFrequency)
{
    uint32_t frequency = 0;
    switch(currentFrequency)
    {
        case 525:
            frequency = XMOCA_CHANNEL_FREQUENCY_525MHZ;
            break;
        case 550:
            frequency = XMOCA_CHANNEL_FREQUENCY_550MHZ;
            break;
        case 575:
            frequency = XMOCA_CHANNEL_FREQUENCY_575MHZ;
            break;
        case 600:
            frequency = XMOCA_CHANNEL_FREQUENCY_600MHZ;
            break;
        case 625:
            frequency = XMOCA_CHANNEL_FREQUENCY_625MHZ;
            break;
        case 675:
            frequency = XMOCA_CHANNEL_FREQUENCY_675MHZ;
            break;
        case 700:
            frequency = XMOCA_CHANNEL_FREQUENCY_700MHZ;
            break;
        case 725:
            frequency = XMOCA_CHANNEL_FREQUENCY_725MHZ;
            break;
        case 750:
            frequency = XMOCA_CHANNEL_FREQUENCY_750MHZ;
            break;
        case 775:
            frequency = XMOCA_CHANNEL_FREQUENCY_775MHZ;
            break;
        case 800:
            frequency = XMOCA_CHANNEL_FREQUENCY_800MHZ;
            break;
        case 825:
            frequency = XMOCA_CHANNEL_FREQUENCY_825MHZ;
            break;
        case 850:
            frequency = XMOCA_CHANNEL_FREQUENCY_850MHZ;
            break;
    }
    return frequency;
}

/*******************************************************************************
 *  Function Name : MOCA_ChnlFrequency2CurFrequency
 *  Description   : Function to convert channelFrequency to  FIFO
 *  Parameters    : NONE
 *  Returns       : int32_t: channel frequency else 0 will be sent
 ******************************************************************************/

uint32_t MOCA_ChnlFrequency2CurFrequency(uint32_t currentFrequency)
{
    uint32_t frequency = 0;
    switch(currentFrequency)
    {
        case XMOCA_CHANNEL_FREQUENCY_525MHZ:
            frequency = 525;
            break;
        case XMOCA_CHANNEL_FREQUENCY_550MHZ:
            frequency = 550;
            break;
        case XMOCA_CHANNEL_FREQUENCY_575MHZ:
            frequency = 575;
            break;
        case XMOCA_CHANNEL_FREQUENCY_600MHZ:
            frequency = 600;
            break;
        case XMOCA_CHANNEL_FREQUENCY_625MHZ:
            frequency = 625;
            break;
        case XMOCA_CHANNEL_FREQUENCY_675MHZ:
            frequency = 675;
            break;
        case XMOCA_CHANNEL_FREQUENCY_700MHZ:
            frequency = 700;
            break;
        case XMOCA_CHANNEL_FREQUENCY_725MHZ:
            frequency = 725;
            break;
        case XMOCA_CHANNEL_FREQUENCY_750MHZ:
            frequency = 750;
            break;
        case XMOCA_CHANNEL_FREQUENCY_775MHZ:
            frequency = 775;
            break;
        case XMOCA_CHANNEL_FREQUENCY_800MHZ:
            frequency = 800;
            break;
        case XMOCA_CHANNEL_FREQUENCY_825MHZ:
            frequency = 825;
            break;
        case XMOCA_CHANNEL_FREQUENCY_850MHZ:
            frequency = 850;
            break;
    }
    return frequency;
}

/*******************************************************************************
 *  Function Name : MOCA_DiagnosticsGetDeviceInfo
 *  Description   : Function to get moca device information
 *  Parameters    : dev_info: This data needs to be filled based on device stats.
 *  Returns       : NONE
 ******************************************************************************/
MOCA_STATUS MOCA_DiagnosticsGetDeviceInfo(MOCA_DEVICE_INFO *dev_info)
{
    MOCA_STATUS status = MOCA_STATUS_NOT_OK;
    XMoCAStatus mocaStatus;
    MOCA_CONFIGURATION mocaConfig;

    MOCA_LOG_FN_ENTRY(("MOCA_DiagnosticsGetDeviceInfo"));

    if(NULL == dev_info)
    {
        MOCA_LOG_ERROR(("Invalid Params received"));
        return MOCA_STATUS_INVALID_PARAMS;
    }

    status = MOCA_GetInterfaceStatus(f_mocaEventFD.moca_if_name,&mocaStatus);
    if (MOCA_STATUS_OK != status)
    {
        MOCA_LOG_ERROR(("Failed to get MoCA interface status for \"%s\": %#x.",
             f_mocaEventFD.moca_if_name,
             status));
        status = MOCA_STATUS_GET_STATUS_FAILED;
    }
    else /* DeviceInfo available all the time except Fail case */
    {
        memset_s((void *)dev_info,(rsize_t)sizeof(MOCA_DEVICE_INFO),
                                        0,(rsize_t)sizeof(MOCA_DEVICE_INFO));

        strncpy((char*)dev_info->hwVersion, \
                    (char*)f_mocaHWCaps.mocaCapVer.moca_capsV1.hwRevision,\
                                             XMOCA_HARDWARE_STRING_LENGTH);
        strncpy((char*)dev_info->vendorID, \
                        (char*)f_mocaHWCaps.mocaCapVer.moca_capsV1.vendor,\
                                               XMOCA_VENDOR_STRING_LENGTH);
        dev_info->mocaSupportedVersion = \
                  f_mocaHWCaps.mocaCapVer.moca_capsV1.supportedMoCAVersion;
        if(MOCA_STATUS_OK == MOCA_GetMocaConfig(&mocaConfig))
        {
            dev_info->lof = MOCA_ChnlFrequency2CurFrequency(mocaConfig.xmoca_config.channelFrequency);
        }
        dev_info->linkStatus = mocaStatus.interfaceState;
    }
    MOCA_LOG_FN_EXIT((" status : 0x%x",status));
    return status;
}


/*******************************************************************************
 *  Function Name : MOCA_DiagnosticsGetInterfaceinfo
 *  Description   : Function to get moca Interface information
 *  Parameters    : interface_info: This data needs to be filled based on device stats.
 *  Returns       : NONE
 ******************************************************************************/
MOCA_STATUS MOCA_DiagnosticsGetInterfaceinfo(
                                           MOCA_INTERFACE_INFO *moca_interface)
 {
     MOCA_STATUS status = MOCA_STATUS_NOT_OK;
     XMoCAStatus mocaStatus={0};
     XMoCAInterfaceInfo  interfaceInfo={0};
     XMoCAMacStats nodeStats={0};
     XMoCAManagedInfo managedInfo;
     static uint32_t totalTxPkts = 0;
     static uint32_t totalRxPkts = 0;

     MOCA_LOG_FN_ENTRY(("MOCA_DiagnosticsGetInterfaceinfo"));

     if(NULL == moca_interface)
     {
         MOCA_LOG_ERROR(("Invalid Params received"));
         return MOCA_STATUS_INVALID_PARAMS;
     }

     memset_s((void *)moca_interface,(rsize_t)sizeof(MOCA_INTERFACE_INFO),
                                     0,(rsize_t)sizeof(MOCA_INTERFACE_INFO));
     memset_s((void *)&managedInfo,(rsize_t)sizeof(XMoCAManagedInfo),
                                     0,(rsize_t)sizeof(XMoCAManagedInfo));
     status = MOCA_GetInterfaceStatus(f_mocaEventFD.moca_if_name,&mocaStatus);
     if (MOCA_STATUS_OK != status)
     {
         MOCA_LOG_ERROR(("Failed to get MoCA interface status for \"%s\": %#x.",
              f_mocaEventFD.moca_if_name,
              status));
         status = MOCA_STATUS_GET_STATUS_FAILED;
     }
     else if(XMOCA_INTERFACE_STATE_LINK_UP == mocaStatus.interfaceState)
     {
         if(MOCA_STATUS_OK == MOCA_GetInterfaceInfo(f_mocaEventFD.moca_if_name,\
                                                                &interfaceInfo))
         {
             strncpy((char*)moca_interface->driverVer, \
                 (char*)interfaceInfo.swRevision,XMOCA_SOFTWARE_STRING_LENGTH);
             moca_interface->privacyEnabled = interfaceInfo.privacyEnabled;
         }
         status = MOCA_ManagedDeviceQuery(f_mocaEventFD.moca_if_name,
                                                 XMOCA_MANAGED_STATS_PHY,
                                                 &managedInfo);
         if(MOCA_STATUS_OK == status)
         {
             totalTxPkts+=managedInfo.u.phyStats.txPktCount;
             moca_interface->txPktCnt = totalTxPkts;
             totalRxPkts+=managedInfo.u.phyStats.rxPktCount;
             moca_interface->rxPktCnt = totalRxPkts;
             moca_interface->errPktCnt = \
                     managedInfo.u.phyStats.errPktCount[interfaceInfo.nodeId];
         }
         if(MOCA_STATUS_OK == \
                     MOCA_GetNodeStats(f_mocaEventFD.moca_if_name,&nodeStats))
         {
             moca_interface->guid[0] = nodeStats.nodeGuid[0];
             moca_interface->guid[1] = nodeStats.nodeGuid[1];
             moca_interface->guid[2] = nodeStats.nodeGuid[2];
             moca_interface->guid[3] = nodeStats.nodeGuid[3];
             moca_interface->guid[4] = nodeStats.nodeGuid[4];
             moca_interface->guid[5] = nodeStats.nodeGuid[5];
             moca_interface->guid[6] = nodeStats.nodeGuid[6];
             moca_interface->guid[7] = nodeStats.nodeGuid[7];
         }
         /* If Managed Device is not supported then copy stats
         from MOCA_GetNodeStats, in case MOCA_GetNodeStats fails sends default data*/
         if(MOCA_STATUS_OK != status)
         {
             totalTxPkts+=nodeStats.txPktCount;
             totalRxPkts+=nodeStats.rxPktCount;
             moca_interface->txPktCnt = totalTxPkts;
             moca_interface->rxPktCnt = totalRxPkts;
             moca_interface->errPktCnt = 0;
         }
         moca_interface->isNC = mocaStatus.isNC;
         moca_interface->channelFreq = mocaStatus.currentFrequency;
     }
     else
     {
         MOCA_LOG_ERROR(("The MoCA interface \"%s\" is not UP/SEARCHING ",\
                                                   f_mocaEventFD.moca_if_name));
         status = MOCA_STATUS_NOT_OK;
     }
     MOCA_LOG_FN_EXIT((" status : 0x%x",status));
     return status;
 }

/*******************************************************************************
 *  Function Name : MOCA_DiagnosticsGetNetworkInfo
 *  Description   : Function to get moca network information
 *  Parameters    : networkStats: This data needs to be filled based on device stats.
 *  Returns       : NONE
 ******************************************************************************/
MOCA_STATUS MOCA_DiagnosticsGetNetworkInfo(MOCA_NETWORK_INFO *networkStats)
{
    MOCA_STATUS status = MOCA_STATUS_NOT_OK;
    XMoCANetworkInfo   network_info;
    XMoCAStatus mocaStatus;


    MOCA_LOG_FN_ENTRY(("MOCA_DiagnosticsGetNetworkInfo"));
    if(NULL == networkStats)
    {
        MOCA_LOG_ERROR(("Invalid Params received"));
        return MOCA_STATUS_INVALID_PARAMS;
    }

    status = MOCA_GetInterfaceStatus(f_mocaEventFD.moca_if_name,&mocaStatus);
    if (MOCA_STATUS_OK != status)
    {
        MOCA_LOG_ERROR(("Failed to get MoCA interface status for \"%s\": %#x.",
             f_mocaEventFD.moca_if_name,
             status));
        status = MOCA_STATUS_GET_STATUS_FAILED;
    }
    else if(XMOCA_INTERFACE_STATE_LINK_UP == mocaStatus.interfaceState)
    {
        status = MOCA_GetNetworkInfo(f_mocaEventFD.moca_if_name,&network_info);
        if(status == MOCA_STATUS_OK )
        {
            networkStats->ncNodeID = network_info.ncNodeId;
            networkStats->numConnectedNodes = network_info.numConnectedNodes;
            networkStats->networkVersion = network_info.specVersion;
        }
    }
    else
    {
        MOCA_LOG_ERROR(("The MoCA interface \"%s\" is not UP ",f_mocaEventFD.moca_if_name));
        status = MOCA_STATUS_NOT_OK;
    }
    MOCA_LOG_FN_EXIT((" status : 0x%x",status));
    return status;
}

