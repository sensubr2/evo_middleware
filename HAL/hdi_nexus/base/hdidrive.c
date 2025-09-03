/* uCOS header files */
#include <ucos.h>       /* uC/OS interface */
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
#include "bspcfg.h"
#include "bcmtaskpriority.h"
#include "ntimer.h"

#include "hdiaudio_impl.h"
#include "hdidemux_impl.h"
#include "hdifront_impl.h"
#include "hdisectn_impl.h"
#include "hdivideo_impl.h"
#include "diagout.h"

BDBG_MODULE(hdidrive);

/****************************************************************************
    Defines and Constants
****************************************************************************/
#define NEXUS_MIDDLEWARE_NAME 	"evo_middleware"
#define VERSION_STRING   		"4.0.3.1.10355"

#ifdef _DEBUG
#define DBG_MSG_BASE(X)			NEXUS_SHIM_MSG(X)
#define DBG_WRN_BASE(X) 		NEXUS_SHIM_WRN(X)
#define DBG_ERR_BASE(X) 		NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_BASE(X)
#define DBG_WRN_BASE(X)
#define DBG_ERR_BASE(X)
#endif //_DEBUG

/****************************************************************************
    Static Functions
****************************************************************************/
static void InitDriverModules(void);

typedef struct
{
    HDI_STATUS (* HDIInitFunction)(void);
    const char * psName;
} HDIDRIVE_InitTable;

/* Define the driver initialization functions. This table will allow us to
   customize for board-specific requirements w/o having to move the entire
   module to the board directory.
*/
HDI_STATUS NvramInit(void);
HDI_STATUS init_smartcard(void);

static HDIDRIVE_InitTable stHdiInitTable[] =
{
	{NvramInit,			"NvramInit"},
	{NTIMER_Init,		"Timer"},
	{FRONT_Init,		"FrontEnd"},
	{DEMUX_Init,		"Demux"},
	{SECTN_Init,		"Sectn"},
	{VIDEO_Init,		"Video"},
	{AUDIO_Init,		"Audio"},
	//{init_smartcard,	"smartcard"},
};

NEXUS_Error Nexus_JoinAsMultiClient( void )
{
	NEXUS_Error      		nerror			= NEXUS_SUCCESS;
	NxClient_JoinSettings	joinSettings	= {0};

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

/******************************************************************************
* HDI_STATUS HDIInit (ULONG *self_test_result_p)
*
* INPUTS:   None
* OUTPUTS:  self_test_result_p = Self test result
* RETURNS:  HDI status code
* FUNCTION: This allows the core to control the overall initialization of the
*           driver layer on start up.
******************************************************************************/
HDI_STATUS HDIInit(ULONG *self_test_result_p)
{
    HDI_STATUS 				hdiStatus 		= OK;
    NEXUS_Error      		nerror			= NEXUS_SUCCESS;
	NxClient_JoinSettings	joinSettings	= {0};
	int						ret_value		= 0;

	ret_value = APIRegisterCompXDebug("HDI", &nexus_shim_compId, TRUE, 0xF, NULL, NULL);

	DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "ret_value %d, nexus_shim_compId %d", ret_value, nexus_shim_compId));

	if(NEXUS_SUCCESS != Nexus_JoinAsMultiClient())
    {
		DBG_ERR_BASE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Nxclient Join fail"));
		return -1;
    }

    /* Initialize task management first */
    BCMTaskMgr_Init();

	InitDriverModules();

	DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "VERSION_STRING %s", VERSION_STRING));

    /* Inform the core of the current version of the drivers */
    hdiStatus = CORESetDriverInfo(1, VERSION_STRING);

    APIRequestSecondTick(TRUE);
    APIRequestMinuteTick(TRUE);
    //sleep(7);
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

/****************************************************************************
****************************************************************************/
#define AVD_FW_HEAP 2*1024*1024 /*2M*/
#define AVD_SECURE_HEAP 5*1024*1024 /*5M*/

/*(Mpeg/AVC HD Video) + (Mpeg/AVC SD Still)*/
#define AVD_HD_GENERAL_HEAP	64*512*1024/*31.5M from worksheet*/
#define AVD_HD_CDB_HEAP	3*512*1024 /*1.5M*/
#define AVD_HD_ITB_HEAP 256*1024 /*0.25M*/
/*(Mpeg/AVC SD Video) + (Mpeg/AVC  SD Still)*/
#define AVD_SD_GENERAL_HEAP	24*512*1024/*12M from worksheet. */
#define AVD_SD_CDB_HEAP	605*1024 /*0.59M*/
#define AVD_SD_ITB_HEAP 134*1024 /*0.13M*/

/*SD still decoder*/
#define AVD_STILL_CDB_HEAP 400*1024 /*0.39M(CDB) + 0.04(ITB)*/

static void InitDriverModules(void)
{
    UBYTE						err;
    int 						loop;
    HDI_STATUS					status;
	NEXUS_Error            		nerror       		= NEXUS_SUCCESS;
	NxClient_AllocSettings		allocSettings		= {0};
	NxClient_AllocResults		allocResults		= {0};
	NxClient_DisplaySettings 	stDisplaySettings	= {0};
	NxClient_ConnectSettings	connectSettings		= {0};
	unsigned					connectId;
	NEXUS_SurfaceClientSettings	surfaceClientSettings;

	NxClient_GetDefaultAllocSettings(&allocSettings);
	allocSettings.simpleVideoDecoder	= 1;
	allocSettings.simpleAudioDecoder 	= 1;
	allocSettings.surfaceClient 		= 1;

	nerror = NxClient_Alloc(&allocSettings, &allocResults);

	DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "nerror %d, v_dec_id %d, a_dec_id %d, sur_client_id %d",
					nerror,
					allocResults.simpleVideoDecoder[0].id,
					allocResults.simpleAudioDecoder.id,
					allocResults.surfaceClient[0].id));

	g_BspCfgHandles.hVideoDecoder[0] 		= NEXUS_SimpleVideoDecoder_Acquire(allocResults.simpleVideoDecoder[0].id);
	g_BspCfgHandles.hAudioDecoder[0] 		= NEXUS_SimpleAudioDecoder_Acquire(allocResults.simpleAudioDecoder.id);
	g_BspCfgHandles.hHdSurfaceClient		= NEXUS_SurfaceClient_Acquire(allocResults.surfaceClient[0].id);
	g_BspCfgHandles.hHdVideoSurfaceClient	= NEXUS_SurfaceClient_AcquireVideoWindow(g_BspCfgHandles.hHdSurfaceClient, 0);

	NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &surfaceClientSettings);

	DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "zorder %d, visible %d",
					surfaceClientSettings.composition.zorder,
					surfaceClientSettings.composition.visible));

	surfaceClientSettings.composition.contentMode			= NEXUS_VideoWindowContentMode_eFull;
	surfaceClientSettings.composition.virtualDisplay.width	= 1920;
	surfaceClientSettings.composition.virtualDisplay.height = 1080;
	surfaceClientSettings.composition.position.width		= 1920;
	surfaceClientSettings.composition.position.height	 	= 1080;
	nerror = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &surfaceClientSettings);

	NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &surfaceClientSettings);

	DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "nerror %d, zorder %d, visible %d",
					nerror,
					surfaceClientSettings.composition.zorder,
					surfaceClientSettings.composition.visible));

	NxClient_GetDefaultConnectSettings(&connectSettings);
	connectSettings.simpleAudioDecoder.id									= allocResults.simpleAudioDecoder.id;
	connectSettings.simpleVideoDecoder[0].id								= allocResults.simpleVideoDecoder[0].id;
	connectSettings.simpleVideoDecoder[0].surfaceClientId					= allocResults.surfaceClient[0].id;
	connectSettings.simpleVideoDecoder[0].windowId							= 0;
	//connectSettings.simpleVideoDecoder[0].decoderCapabilities.connectType	= NxClient_VideoDecoderConnectType_eMax;
	connectSettings.simpleVideoDecoder[0].decoderCapabilities.maxFormat		= NEXUS_VideoFormat_eUnknown;
	connectSettings.simpleVideoDecoder[0].decoderCapabilities.maxWidth		= 720;
	connectSettings.simpleVideoDecoder[0].decoderCapabilities.maxHeight 	= 480;
	connectSettings.simpleVideoDecoder[0].windowCapabilities.type			= NxClient_VideoWindowType_eMain;

	nerror = NxClient_Connect(&connectSettings, &connectId);

	/* display settings  TBD */
    //NxClient_GetDisplaySettings(&stDisplaySettings);
    //stDisplaySettings.format = NEXUS_VideoFormat_e1080i50hz;
    //nerror = NxClient_SetDisplaySettings(&stDisplaySettings);

	DBG_MSG_BASE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "rc %d, connectId 0x%X", nerror, connectId));

	/* Open ASTM */
	//BCMASTM_Open();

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
}

