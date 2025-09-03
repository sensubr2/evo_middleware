/*******************************************************************************
*
* Copyright (c) Cisco Systems Inc. 2016
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this material.
*
********************************************************************************
*
* Project Name     : Android
* Task/Module Name :
* File Name        : hdidrive.c
* Author           : ayappanc (aychella@cisco.com)
* Description      : nexus driver init
*
********************************************************************************/
/* uCOS header files */
#include <ucos.h>
#include <stdio.h>

/* HDI header files */
#include "type.h"
#include "hditype.h"
#include "hdicore.h"
#include "hdidrive.h"

/* Nexus header files */
#include "nxclient.h"
#include "nexus_core_priv.h"
#include "nexus_surface_client.h"

/* HDI driver header files */
#include "ntimer.h"

#include "hdiaudio_impl.h"
#include "hdidemux_impl.h"
#include "hdisectn_impl.h"
#include "hdivideo_impl.h"
#include "diagout.h"

BDBG_MODULE(hdidrive);

/****************************************************************************
    Defines and Constants
****************************************************************************/
#define NEXUS_MIDDLEWARE_NAME     "evo_middleware"
#define VERSION_STRING           "4.0.3.1.10355"

#ifdef _DEBUG
#define DBG_MSG_BASE(X)            NEXUS_SHIM_MSG(X)
#define DBG_WRN_BASE(X)         NEXUS_SHIM_WRN(X)
#define DBG_ERR_BASE(X)         NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_BASE(X)
#define DBG_WRN_BASE(X)
#define DBG_ERR_BASE(X)
#endif //_DEBUG

OS_EVENT * STT_EV_QUEUE = NULL;

/****************************************************************************
    Static Functions
****************************************************************************/
static void InitDriverModules(void);

typedef struct
{
    HDI_STATUS  (*HDIInitFunction)(void);
    const char  *psName;

} HDIDRIVE_InitTable;

HDI_STATUS NvramInit(void);
HDI_STATUS FrontEnd_Init(void);

static HDIDRIVE_InitTable stHdiInitTable[] =
{
    {NvramInit,     "NvramInit"},
//    {NTIMER_Init,   "Timer"},
    {FrontEnd_Init, "FrontEnd"},
    {DEMUX_Init,    "Demux"},
    {SECTN_Init,    "Sectn"},
    {VIDEO_Init,    "Video"},
    {AUDIO_Init,    "Audio"},
};

NEXUS_Error Nexus_JoinAsMultiClient(void)
{
    NEXUS_Error              nerror            = NEXUS_SUCCESS;
    NxClient_JoinSettings    joinSettings    = {0};

    NxClient_GetDefaultJoinSettings(&joinSettings);

    snprintf(joinSettings.name, NXCLIENT_MAX_NAME, "%s", NEXUS_MIDDLEWARE_NAME);

    nerror = NxClient_Join(&joinSettings);

    if(NEXUS_SUCCESS != nerror)
    {
        DBG_ERR_BASE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Nxclient Join fail EC[%d]!!", nerror));
        return nerror;
    }
    return NEXUS_SUCCESS;
}

extern UBYTE nexus_shim_compId;

HDI_STATUS HDIInit(ULONG *self_test_result_p)
{
    HDI_STATUS                 hdiStatus         = OK;
    NEXUS_Error              nerror            = NEXUS_SUCCESS;
    NxClient_JoinSettings    joinSettings    = {0};
    int                        ret_value        = 0;

    ret_value = APIRegisterCompXDebug("HDI", &nexus_shim_compId, TRUE, 0xF, NULL, NULL);

    mem_tracer_mutex_init();
    mutex_tracer_mutex_init();

    DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "ret_value %d, nexus_shim_compId %d", ret_value, nexus_shim_compId));

    if(NEXUS_SUCCESS != Nexus_JoinAsMultiClient())
    {
        DBG_ERR_BASE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Nxclient Join fail"));
        return -1;
    }

    {
        NEXUS_TransportCapabilities pCap;

        NEXUS_GetTransportCapabilities(&pCap);

        printf("%d %d %d %d, %d %d %d %d, %d %d %d %d, %d %d %d %d,\n",
                    pCap.numInputBands,
                    pCap.numParserBands,
                    pCap.numPidChannels,
                    pCap.numMessageCapablePidChannels,
                    pCap.numPlaypumps,
                    pCap.numRecpumps,
                    pCap.numTpitPids,
                    pCap.numPacketSubs,
                    pCap.numStcs,
                    pCap.numStcChannels,
                    pCap.numTimebases,
                    pCap.numRemux,
                    pCap.packetizer,
                    pCap.vobRemap,
                    pCap.stcPrescaleMax,
                    pCap.stcIncMax);
    }
    InitDriverModules();

    DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "VERSION_STRING %s", VERSION_STRING));

    /* Inform the core of the current version of the drivers */
    hdiStatus = CORESetDriverInfo(1, VERSION_STRING);

    /* aychella/01Aug2018 - this can be moved to appstate.c under ENABLE_ANDROID_SUPPORT */
    APIRequestSecondTick(TRUE);
    APIRequestMinuteTick(TRUE);

    return 0;
}

/******************************************************************************
* HDI_STATUS HDISetOperatingMode (OPERATING_MODES mode)
*
* INPUTS:   mode = Operating mode to be selected
* OUTPUTS:  None
* RETURNS:  HDI status code
* FUNCTION: This allows control of the STB operating mode.
* TODO:     Power up in the standby mode
******************************************************************************/
HDI_STATUS HDISetOperatingMode(OPERATING_MODES mode)
{
    HDI_STATUS hdiStatus = OK;
#ifndef NEXUS_BCM_HDI_TWEAK
    BDBG_WRN(("HDISetOperatingMode(%d)", mode));

    switch(mode) {
        case NORMAL_MODE:
            DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NORMAL_MODE"));
            BCMVIDEO_SetOperatingMode(mode);
            BCMOSD_SetOperatingMode(mode);
            BCMAUDIO_SetOperatingMode(mode);
            break;
        case STANDBY_MODE:
            DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "STANDBY_MODE"));
            BCMAUDIO_SetOperatingMode(mode);
            BCMOSD_SetOperatingMode(mode);
            BCMVIDEO_SetOperatingMode(mode);
            break;
        case SHUTDOWN_MODE:
            DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "SHUTDOWN_MODE"));
            hdiStatus = HARDWARE_RESTRICTION;
            break;
        case PASSIVE_STANDBY_MODE:
            DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "PASSIVE_STANDBY_MODE"));
            hdiStatus = HARDWARE_RESTRICTION;
            break;
        default:
            DBG_ERR_BASE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "UNKNOWN MODE"));
            hdiStatus = PARAMETER_ERROR;
    }
#endif //!NEXUS_BCM_HDI_TWEAK

    return hdiStatus;
}


/****************************************************************************
****************************************************************************/
HDI_STATUS HDIGetWakeupSource(ULONG  *wake_up_source_p)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

HDI_STATUS HDIConfigurePowerDevice (POWER_DEVICE_CONFIG *configuration_p)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

unsigned int                first_time_init;
unsigned int                connectId = 0xDEADBEAF;
NxClient_ConnectSettings    connectSettings;
NxClient_AllocSettings      allocSettings;
NxClient_AllocResults       allocResults;

void set_audio_decoder(void);
void set_video_decoder(void);

NEXUS_Error connect_client_resource(void)
{
    NEXUS_Error                 nerror = 0;
    NEXUS_SurfaceClientSettings surfaceClientSettings;
    NxClient_DisplaySettings    stDisplaySettings;

    do
    {
        if((first_time_init == 0) && (0xDEADBEAF == connectId))
        {
            NxClient_GetDefaultAllocSettings(&allocSettings);
            allocSettings.simpleVideoDecoder    = 1;
            allocSettings.simpleAudioDecoder    = 1;
            allocSettings.surfaceClient         = 1;

            if(NEXUS_SUCCESS != (nerror = NxClient_Alloc(&allocSettings, &allocResults)))
            {
                DBG_ERR_BASE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nerror %d", nerror));
                break;
            }

            DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "nerror %d, v_dec_id %d, a_dec_id %d, sur_client_id %d",
                            nerror,
                            allocResults.simpleVideoDecoder[0].id,
                            allocResults.simpleAudioDecoder.id,
                            allocResults.surfaceClient[0].id));

            g_BspCfgHandles.hVideoDecoder[0]        = NEXUS_SimpleVideoDecoder_Acquire(allocResults.simpleVideoDecoder[0].id);
            g_BspCfgHandles.hAudioDecoder[0]        = NEXUS_SimpleAudioDecoder_Acquire(allocResults.simpleAudioDecoder.id);
            g_BspCfgHandles.hHdSurfaceClient        = NEXUS_SurfaceClient_Acquire(allocResults.surfaceClient[0].id);
            g_BspCfgHandles.hHdVideoSurfaceClient   = NEXUS_SurfaceClient_AcquireVideoWindow(g_BspCfgHandles.hHdSurfaceClient, 0);

            NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &surfaceClientSettings);

            surfaceClientSettings.composition.contentMode           = NEXUS_VideoWindowContentMode_eFull;
            surfaceClientSettings.composition.virtualDisplay.width  = 1920;
            surfaceClientSettings.composition.virtualDisplay.height = 1080;
            surfaceClientSettings.composition.position.width        = 1920;
            surfaceClientSettings.composition.position.height       = 1080;

            if(NEXUS_SUCCESS != (nerror = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &surfaceClientSettings)))
            {
                DBG_ERR_BASE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nerror %d", nerror));
                break;
            }
            DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "zorder %d, visible %d",
                            surfaceClientSettings.composition.zorder,
                            surfaceClientSettings.composition.visible));

            NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &surfaceClientSettings);

            NxClient_GetDefaultConnectSettings(&connectSettings);
            connectSettings.simpleAudioDecoder.id                                   = allocResults.simpleAudioDecoder.id;
            connectSettings.simpleVideoDecoder[0].id                                = allocResults.simpleVideoDecoder[0].id;
            connectSettings.simpleVideoDecoder[0].surfaceClientId                   = allocResults.surfaceClient[0].id;
            connectSettings.simpleVideoDecoder[0].windowId                          = 0;
            connectSettings.simpleVideoDecoder[0].decoderCapabilities.maxFormat     = NEXUS_VideoFormat_eUnknown;
            connectSettings.simpleVideoDecoder[0].decoderCapabilities.secureVideo   = 1;
            connectSettings.simpleVideoDecoder[0].decoderCapabilities.maxWidth      = 720;
            connectSettings.simpleVideoDecoder[0].decoderCapabilities.maxHeight     = 480;
            connectSettings.simpleVideoDecoder[0].windowCapabilities.type           = NxClient_VideoWindowType_eMain;

            if(NEXUS_SUCCESS != (nerror = NxClient_Connect(&connectSettings, &connectId)))
            {
                DBG_ERR_BASE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nerror %d", nerror));
                break;
            }
            DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "connected - connectId 0x%X", connectId));

            set_audio_decoder();
            set_video_decoder();

            first_time_init = 1;
        }
        else if((first_time_init == 1) && (0xDEADBEAF == connectId))
        {
            if(NEXUS_SUCCESS != (nerror = NxClient_Connect(&connectSettings, &connectId)))
            {
                DBG_ERR_BASE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nerror %d", nerror));
                break;
            }
            else if(NEXUS_SUCCESS != (nerror = NxClient_RefreshConnect(connectId)))
            {
                DBG_ERR_BASE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nerror %d", nerror));
                break;
            }
        }
        else
        {
            DBG_ERR_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "already connected - connectId 0x%X", connectId));
        }

    }while(0);

    return nerror;
}

void disconnect_client_resource(void)
{
    if(0xDEADBEAF != connectId)
    {
        NxClient_Disconnect(connectId);
        DBG_ERR_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "disconnected - connectId 0x%X", connectId));
        connectId = 0xDEADBEAF;
    }
    else
    {
        DBG_ERR_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "already disconnectId connectId 0x%X", connectId));
        printf("%d %s>>%s() - already disconnected - connectId 0x%X\n", __LINE__, __FILE__, __FUNCTION__, connectId);
    }
}

static void InitDriverModules(void)
{
    UBYTE                       err;
    int                         loop;
    HDI_STATUS                  status;
    NEXUS_Error                 nerror = NEXUS_SUCCESS;
    NEXUS_SurfaceClientSettings surfaceClientSettings;

    do
    {
        NxClient_GetDefaultAllocSettings(&allocSettings);

        allocSettings.simpleVideoDecoder    = 1;
        allocSettings.simpleAudioDecoder    = 1;
        allocSettings.surfaceClient         = 1;

        if(NEXUS_SUCCESS != (nerror = NxClient_Alloc(&allocSettings, &allocResults)))
        {
            DBG_ERR_BASE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nerror %d", nerror));
            break;
        }

        DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "nerror %d, v_dec_id %d, a_dec_id %d, sur_client_id %d",
                        nerror,
                        allocResults.simpleVideoDecoder[0].id,
                        allocResults.simpleAudioDecoder.id,
                        allocResults.surfaceClient[0].id));

        g_BspCfgHandles.hVideoDecoder[0]        = NEXUS_SimpleVideoDecoder_Acquire(allocResults.simpleVideoDecoder[0].id);
        g_BspCfgHandles.hAudioDecoder[0]        = NEXUS_SimpleAudioDecoder_Acquire(allocResults.simpleAudioDecoder.id);
        g_BspCfgHandles.hHdSurfaceClient        = NEXUS_SurfaceClient_Acquire(allocResults.surfaceClient[0].id);
        g_BspCfgHandles.hHdVideoSurfaceClient   = NEXUS_SurfaceClient_AcquireVideoWindow(g_BspCfgHandles.hHdSurfaceClient, 0);

        NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &surfaceClientSettings);

        surfaceClientSettings.composition.contentMode           = NEXUS_VideoWindowContentMode_eFull;
        surfaceClientSettings.composition.virtualDisplay.width  = 1920;
        surfaceClientSettings.composition.virtualDisplay.height = 1080;
        surfaceClientSettings.composition.position.width        = 1920;
        surfaceClientSettings.composition.position.height       = 1080;

        if(NEXUS_SUCCESS != (nerror = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &surfaceClientSettings)))
        {
            DBG_ERR_BASE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nerror %d", nerror));
            break;
        }
        DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "zorder %d, visible %d",
                        surfaceClientSettings.composition.zorder,
                        surfaceClientSettings.composition.visible));

        NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &surfaceClientSettings);

        NxClient_GetDefaultConnectSettings(&connectSettings);
        connectSettings.simpleAudioDecoder.id                                   = allocResults.simpleAudioDecoder.id;
        connectSettings.simpleVideoDecoder[0].id                                = allocResults.simpleVideoDecoder[0].id;
        connectSettings.simpleVideoDecoder[0].surfaceClientId                   = allocResults.surfaceClient[0].id;
        connectSettings.simpleVideoDecoder[0].windowId                          = 0;
        connectSettings.simpleVideoDecoder[0].decoderCapabilities.maxFormat     = NEXUS_VideoFormat_eUnknown;
        connectSettings.simpleVideoDecoder[0].decoderCapabilities.secureVideo	= 1;
        connectSettings.simpleVideoDecoder[0].decoderCapabilities.maxWidth      = 720;
        connectSettings.simpleVideoDecoder[0].decoderCapabilities.maxHeight     = 480;
        connectSettings.simpleVideoDecoder[0].windowCapabilities.type           = NxClient_VideoWindowType_eMain;

        DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "connected - connectId 0x%X", connectId));

        //set_audio_decoder();
        //set_video_decoder();

        first_time_init = 1;

        /* Call each HDI module's init function */
        for(loop = 0; loop < sizeof(stHdiInitTable) / sizeof(stHdiInitTable[0]); loop++)
        {
            status = stHdiInitTable[loop].HDIInitFunction();

            if(status != OK)
            {
                DBG_ERR_BASE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Init Error: %s returned %d", stHdiInitTable[loop].psName, status));
                /* Do we stop now or keep going? */
            }
        }
    }while(0);
}

