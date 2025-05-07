/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :Miscellaneous Section API
*  File Name           :
*  Author              :Adam Franks
*  Originated          :
*
*  Description         :Header file for miscellaneous section API
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.101  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:01:56  $
*
******************************************************************************/

/* ANSI includes */
/*lint -e607 */
#include <time.h>
#include <stdarg.h>
#include <string.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif


/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdiaudio.h"
#include "hdiosd.h"
#include "hdievent.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdivideo.h"
#include "hdidrive.h"
#include "hdiusrio.h"
#include "hdifront.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apiinit.h"
#include "apisienq.h"
#ifdef HDTV
#include "apigui.h"
#include "apigfx.h"
#endif
#include "apixdbg.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"


/* Intermodule includes */
#include "coretask.h"
#include "coreid.h"
#include "xt_t048.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "core_cfg.h"
#include "svmdiags.h"
#include "amsmgr.h"
#include "nvmcore.h"
#include "gfx_core.h"
#include "coredbg.h"
#include "svmevent.h"
#include "context.h"


#ifdef HDTV
#include "ed_edid.h"
#include "hdtv.h"
#endif
#include "power_mgr.h"

/* Intramodule includes */

#include "svmnvram.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "svmvideo.h"
#include "svmaudio.h"
#include "svmopctl.h"
#include "dldevent.h"
#include "dldcore.h"
#include "svmar.h"
#include "compctrl.h"
#include "svmcontext.h"
/*lint +e607 */

#ifdef ENABLE_DAI_SDK_SESSION
#include "api_dai_sdk.h"
#endif



#define SHIFT_2_BITS    (2)
#define SHIFT_4_BITS    (4)
#define SHIFT_5_BITS    (5)
#define SHIFT_7_BITS    (7)

/* change mask in HDI_PL_VIDEO_STATUS_CHANGED payload */
/* bit 0 */
#define VIDEO_DECODING_STATE_CHANGED    0x01
/* bit 1 */
#define VIDEO_HORIZONTAL_SIZE_CHANGED   0x02
/* bit 2 */
#define VIDEO_VERTICAL_SIZE_CHANGED     0x04
/* bit 3 */
#define VIDEO_ASPECT_RATIO_CHANGED      0x08
/* bit 4 */
#define VIDEO_FRAME_RATE_CHANGED        0x10
/* bit 5 */
#define VIDEO_LINE_STD_ALLOWED_CHANGED  0x20
/* bit 6 */
#define VIDEO_HDR_PARAMS_CHANGED        0x40

/* bit 0 of change mask in HDI_PL_AUDIO_STATUS_CHANGED payload */
#define AUDIO_STATE_CHANGED      0x01

/* bit 1 of change mask in HDI_PL_AUDIO_STATUS_CHANGED payload */
#define AUDIO_CODING_CHANGED     0x02
/* bit 2 of change mask in HDI_PL_AUDIO_STATUS_CHANGED payload */
#define AUDIO_DECODING_CHANGED     0x04

/* Audio clip to be played in loop inifinitely. */
#define AUDIO_DATA_LOOP_INFINITE             (0)

#define FORTY_MILLISECONDS 40
#define THIRTY_MILLISECONDS 30

/* VIDEO OUTPUT STANDARDS */

typedef enum line_standard
{
    IS_525_LINE_STANDARD,
    IS_625_LINE_STANDARD,
    NOT_RECOGNISED
} LINE_STANDARD;

typedef struct
{
        CHANNEL_MODE channel_mode;
        USHORT  base_freq;
        USHORT  channel_spacing;
        UBYTE    lower_channel;
        UBYTE    upper_channel;
} BAND_PLAN;

#define NUM_OF_ENTRIES 14


static BAND_PLAN band_plan[NUM_OF_ENTRIES]=
{
/*        Band         Base Freq    Channel Spacing,    Valid Channels*/
        {EUR_UHF,     47125,        800,                21,69},
        {CHI_UHF,    47125,        800,                13,24},
        {CHI_UHF,    60725,        800,                25,62},
        {USA_UHF,    47125,        600,                14,83},
        {JAP_UHF,    47125,        600,                13,62},
        {AUS_UHF,    52725,        700,                28,69},

        {JAP_VHF,    9125,        600,                1,3},
        {JAP_VHF,    17125,        600,                4,6},
        {JAP_VHF,    18925,        400,                7,8},
        {JAP_VHF,    19925,        600,                9,12},
        {USA_VHF,    5525,        600,                2,4},
        {USA_VHF,    7725,        600,                5,6},
        {USA_VHF,    17525,        600,                7,13},
        {WEU_VHF,   4125,       700,                1,4}
};

extern DEVICE_NO xc_num_decoders;

/*CQ 1116221: adding the flags indicating the run and loop status for audio file*/
/* Structure giving all audio Parameters  */
typedef struct _AUDIO_INFO
{
    AUDIO_DATA_FORMAT format; /* Format of the audio. Its dependent on the support of the lower layer to play */
    UBYTE *data; /* Audio content */
    USHORT count; /* Number of times the audio clip has to be played */
    ULONG size; /* Size of the audio clip */
    ULONG qualifier; /* Identifier to determine specific clip */
    BOOLEAN audio_run_flag; /*Flag telling the running status */
    BOOLEAN audio_loop_flag; /*Flag used for handling infinite looping*/
}AUDIO_INFO;
static AUDIO_INFO f_audio_info =
{
    AUDIO_DATA_FORMAT_INVALID,
    NULL,
    0,
    0,
    0,
    FALSE,
    FALSE
};
extern STATUS APIGetVideoPlaneEnableStatus(BOOLEAN *video_plane_enabled);
extern STATUS GFX_SetPillarLetterBoxBars(BOOLEAN b_set);
extern STATUS GetCurrentFreezeFrameMode(VIDEO_STOP_MODES *mode, MODULE *video);
extern void GetCurrentServiceRef(CORE_CONNECTION *pcc, SERVICE_REF *present_service);
extern void SetSubtitleResolution (USHORT screen_width, USHORT screen_height);

/*** CQ762707 ***/
#ifndef AR_BACKWARD_COMPATIBILITY
extern STATUS ControlVideoPlane(DEVICE_NO decoder, VIDEO_PLANE_CONTROL video_plane_ctrl);
#endif /* AR_BACKWARD_COMPATIBILITY */

HDI_STATUS CORESetTimeCode(ULONG time_code);
HDI_STATUS CORESetPnPAudioPitchInfo(DEVICE_NO dev_no,ULONG pitch);
HDI_STATUS COREDiseqcResponseXt(DEVICE_NO device_no, USHORT response_len,
                                          const UBYTE *response, TAG tag);


static STATUS ReturnVisionFrequency(CHANNEL_MODE ch_mode, UBYTE channel, ULONG *vision_frequency );
static BOOLEAN IsVideoConfigEqual(VIDEO_CONFIG* x, VIDEO_CONFIG *y);
static STATUS AudioClipConvertHDItoAPIStatus(HDI_STATUS hdi_state);
static STATUS StopAudioData(void);
/*******************************************************************************/
/******************************* HDI REFERENCES  *******************************/
/*******************************************************************************/
/* ANTI-TAPING (MACROVISION SYSTEM) CONTROL */
HDI_STATUS (* const CORE_HDISetAntiTapingParams)(ANTI_TAPING_PARAMS *) = HDISetAntiTapingParams;
HDI_STATUS(* const CORE_HDIPreventTaping)(BOOLEAN) = HDIPreventTaping;
/* FINGERPRINT VIDEO FRAME RATE */
HDI_STATUS RefHDIGetVideoStatus(VIDEO_STATUS *v_status_p);
HDI_STATUS (* const CORE_HDIGetVideoStatus)(VIDEO_STATUS *v_status_p) = RefHDIGetVideoStatus;
/*******************************************************************************/
/*******************************************************************************/


#define BLEEP_TONE_LENGTH 0x04


static AUDIO_ROUTING audio_route = AUDIO_NORMAL;

static SCART_PIN8_LEVELS current_scart_pin_level;

static BOOLEAN mute_status = FALSE;
static BOOLEAN digital_mute_status = FALSE;

/* BEGIN_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */
/* PURPOSE: For SWESP, Mute AUDIO until FRAME_PRESENTED to avoid audio glitch */
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_SWESP_FIX)
/* Set to TRUE when DECODER wants to force MUTE in order to avoid
 * audio disturbance due to AUDIO decoder in transition state.
 * Currently used only for DAI where AUDIO decoder in memory mode.
 */
static BOOLEAN f_decoder_forced_mute = FALSE;
#endif
/* END_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */

/*Frame timecode value*/
static ULONG f_FrameTimeCode=0;

/* used for frame time code event handling */
static BOOLEAN bTimeCodeEventEnabled = FALSE;
static BOOLEAN bAppEventRead = TRUE;

/* local global variables */

static BYTE current_volume_level_left;
static BYTE current_volume_level_right;
static BOOLEAN audio_balance = FALSE;
static BYTE audio_max_level = 0;
static BYTE audio_min_level = 0;


#define CHANNEL_NOT_VALID 0x1111

#define MAX_LEN_DRIVER_VERSION_STRING   255 /* including null-termination */

static const UBYTE default_driver_str[] = "NOT AVAILABLE";
static const UBYTE *driver_version = default_driver_str;


/* function prototypes for functions used to calculate the vision carrier output frequency  */
/* in order to set the UHF/VHF output  */
static LINE_STANDARD Is525or625LineStandard(VIDEO_STANDARDS standard);
static STATUS SetLineStandard( BOOLEAN allow_625, BOOLEAN allow_525 );
static STATUS PreventTapingXt(DEVICE_NO decoder, AV_PORT port, BOOLEAN taping_prevented);
static STATUS ReadMacrovisionDatafromNvram(ANTI_TAPING_PARAMS *anti_taping_params);
static HDI_STATUS ReApplyCopyProtection ( COPY_PROTECTION operation, DEVICE_NO decoder, AV_PORT port, DISPLAY_RESOLUTION new_resolution, BOOLEAN port_enabled );
static STATUS ConfigureAntiTapingParams(DEVICE_NO decoder_id, AV_PORT port, ANTI_TAPING_PARAMS anti_taping_params);
#ifdef VG_SESSION_SUPPORT
static void SetVBIDataForComponentVideo (HDI_VBI_DATA vbi_data_p, CORE_CONNECTION *pcc);
#endif /*VG_SESSION_SUPPORT*/
#if 0
/*function prototype to unpack timecode*/
static ULONG unpackTimecode(ULONG time_code);
#endif /* 0 */

/* OSD screen width and height */
static USHORT osd_screen_width = 0;
static USHORT osd_screen_height = 0;

static SD_ANALOG_OUTPUT_CAPABILITY sd_analog_output_capabilities;
static BOOLEAN sd_analog_output_capabilities_set = FALSE;

static BOOLEAN f_wss_enabled = FALSE;
static void EnableWideScreenSignaling(DEVICE_NO decoder);
void ChangeDigitalAudioSource(BOOLEAN clip_status);
SCART_PIN8_LEVELS GetTvScartPin8Level(void);
SD_ANALOG_OUTPUT_CAPABILITY *GetSDAnalogOutputCapabilities(void);

#ifdef HDTV_DEBUG
static char f_txt_buff[90];
#endif /* HDTV_DEBUG */

typedef struct{
    BOOLEAN mv_anti_taping;
    XCONNECTION xconnection;
}MV_ANTI_TAPING;

MV_ANTI_TAPING f_mv_anti_taping[XC_MAX_NUM_CONSUMERS] = {
                                                            {FALSE,XCONNECTION_INVALID},{FALSE,XCONNECTION_INVALID},
                                                            {FALSE,XCONNECTION_INVALID},{FALSE,XCONNECTION_INVALID}
                                                        };

BOOLEAN mv_enabled_in_component_port = FALSE;

static void SetMVAntiTapingData(XCONNECTION xconn,BOOLEAN anti_taping);

/*******************************************************************************
 *
 *  Function Name : CORE_HDISetVBIXt
 *  Description   : Sets CGMS and APS bits in the VBI
 *
 *  Parameters    : xconnection - used to get decoder to apply values to
 *                  vbi_data_p - VBI data to apply
 *
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
HDI_STATUS SetVBIData(TAG xconnection, AV_PORT port, HDI_VBI_DATA* vbi_data_p)
{
    HDI_STATUS status = NOT_OK;
    CORE_CONNECTION *pcc;
    CONSUMER_DEV_TYPE cons_dev_type;

    if (XCGetCoreConnection((XCONNECTION)xconnection, &pcc) == OK)
    {
        if (pcc->pcons != NULL)
        {
            ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
            if (cons_dev_type == CDT_DECODER)
            {
                status = HDISetVBIXt(pcc->pcons->cons_device.dev_no, port, vbi_data_p);

                CGMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetVBIData","(xconn=%d, vbi_type=%d, control:%d cgms=%d, aps=%d, decoder=%d)->%d",
                        xconnection,
                        vbi_data_p->vbi_type,
                        vbi_data_p->control,
                        vbi_data_p->vbi_info.cgms_p->cgms,
                        vbi_data_p->vbi_info.cgms_p->aps,
                        pcc->pcons->cons_device.dev_no,
                        status));
            }
        }

    }

    return status;
}

#ifdef HDCP

/*******************************************************************************
 *
 *  Function Name : CORE_HDIConstrainHDImageSize
 *  Description   : Enables or disables analogue image constraint
 *
 *  Parameters    : xconnection - used to get decoder to apply value to
 *                  constrain - TRUE to enable constraint
 *
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
HDI_STATUS CORE_HDIConstrainHDImageSize(TAG xconnection, BOOLEAN constrain)
{
    HDI_STATUS status = NOT_OK;
    CORE_CONNECTION   *pcc;
    CONSUMER_DEV_TYPE cons_dev_type;

    if (XCGetCoreConnection((XCONNECTION)xconnection, &pcc) == OK)
    {
        if (pcc->pcons != NULL)
        {
            ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
            if(cons_dev_type == CDT_DECODER)
            {
                status = HDIConstrainHDImageSizeXt (pcc->pcons->cons_device.dev_no, YPrPb, constrain);

                CGMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_HDIConstrainHDImageSize","(xconn=%d, port=YPrPb, constrain=%d, decoder=%d)->%d", xconnection, constrain, cons_dev_no,status));
            }
        }

    }

    return status;
}
#endif /* HDCP */

/*******************************************************************************
 *
 *  Function Name : CORE_SetCopyProtection
 *  Description   : Enables or disables HDCP(High bandwidth Digital Content Protection)
 *                       Enables or disables CIT(Constraint Image Token)
 *  Parameters    : xconnection - used to get decoder
 *                  hdcp_info - HDCP protection details
 *                  image_constrain_info - image constrain info
 *
 *  Returns       : none
 *
 ******************************************************************************/
void CORE_SetCopyProtection(TAG xconnection,
                                  BOOLEAN hdcp_info,
                                  BOOLEAN image_constrain_info)
{
    SetCopyProtection((XCONNECTION)xconnection,
                      (UBYTE)hdcp_info,
                      (UBYTE)image_constrain_info);
    return;
}

/*******************************************************************************
 *
 *  Function Name : SetCopyProtection
 *  Description   : Enables or disables HDCP(High bandwidth Digital Content Protection)
 *                       Enables or disables CIT(Constraint Image Token)
 *  Parameters    : xconnection - used to get decoder
 *                  hdcp_info - HDCP protection details
 *                  image_constrain_info - constrain image info
 *
 *  Returns       : void
 *
 ******************************************************************************/
void SetCopyProtection(ULONG xconnection, UBYTE hdcp_info, UBYTE image_constrain_info)
{
#ifdef HDTV
    SVM_PL_CCI_BLOCK hdcp_payload;
    CORE_CONNECTION *pcc;
    CONSUMER_DEV_TYPE cons_dev_type;

    if (XCGetCoreConnection((XCONNECTION)xconnection, &pcc) == OK)
    {
        if (pcc->pcons != NULL)
        {
            ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
            if(cons_dev_type == CDT_DECODER)
            {
                hdcp_payload.xconn = xconnection;
                hdcp_payload.hdcp_enable = hdcp_info;
                hdcp_payload.image_constrain = image_constrain_info;

                OSQEasyPost(&hdcp_payload, sizeof(SVM_PL_CCI_BLOCK), SVM_EV_QUEUE, SVM_TASK,
                            SVM_TASK, SVM_EV_CCI_COPY_PROTECTION);
            }
        }
    }
#endif /* HDTV */
}

#ifdef VG_SESSION_SUPPORT
/*******************************************************************************
 *
 *  Function Name : SetVBIDataForComponentVideo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void SetVBIDataForComponentVideo (HDI_VBI_DATA vbi_data_p, CORE_CONNECTION *pcc)
{
#ifdef HDTV
    /*CQ 902921:CGMS is not working for Analog video port Y*/
    VIDEO_MODE mode;
    BOOLEAN port_enabled;
    STATUS status = NOT_OK;

    if (HDTVQryPortAvailable(YPrPb) == TRUE)
    {
        if ((HDTVGetPortEnabled(YPrPb, &port_enabled) == OK)
                && (port_enabled == TRUE))
        {
            if((HDTVGetResolution(pcc->pcons->cons_device.dev_no, YPrPb, &mode) == OK)
                && (!IsResolutionHD(mode.resolution)))
            {
                status = SetVBIData((TAG)pcc->xconnection, YPrPb, &vbi_data_p);

                if(status != OK)
                {
                    CGMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "SetVBIDataForComponentVideo",
                                  "SetVBIData port = YPrPb ERROR"));
                }
            }
        }
    }
    else
    {
        CGMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "SetVBIDataForComponentVideo",
                    "YPrPb port unavailable"));
    }
#endif
}

/*******************************************************************************
 *
 *  Function Name : CORE_SetVBIData
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CORE_SetVBIData(TAG xconnection, UBYTE aps, UBYTE cgms)
{
    HDI_VBI_DATA vbi_data_p;
    CORE_CONNECTION *pcc;
    CGMS_INFO cgms_p;
    STATUS status = NOT_OK;
    CONSUMER_DEV_TYPE cons_dev_type;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "CORE_SetVBIData", "aps: %d  cgms: %d", aps, cgms));


    if (XCGetCoreConnection((XCONNECTION)xconnection, &pcc) == OK)
    {

        if (pcc->pcons != NULL)
        {
            ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
            if(cons_dev_type == CDT_DECODER)
            {
                vbi_data_p.vbi_type = HDI_VBI_CGMS;
                cgms_p.aps = (aps & 0x03);

                /* ULive01477160: CLONE of 1467913: Support for CGMS-A enable always for all services */
#ifdef ENABLE_CGMS_ALWAYS
                cgms_p.cgms = 0x03;
#else
                cgms_p.cgms = (cgms) & 0x03;
#endif

                vbi_data_p.vbi_info.cgms_p = &(cgms_p);

                /*We are making the control always TRUE. Whether copying is allowed or not will be
                decided by cgms bits passed to Drivers*/
                vbi_data_p.control = TRUE;

                status = SetVBIData((TAG)xconnection, SD, &vbi_data_p);

                if(status != OK)
                {
                    CGMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "CORE_SetVBIData",
                                "SetVBIData port = SD ERROR"));
                }

                /*CQ 902921:CGMS is not working for Analog video port Y*/

                SetVBIDataForComponentVideo (vbi_data_p, pcc);
            }
        }
    }

}
#endif /*VG_SESSION_SUPPORT*/



/***************************************************************************************************
 *
 *  Function Name : SetNetflixAnalogCopyProtection
 *  Description   : Sets Analog Copy Protection Level
 *
 *  Parameters    : XCONNECTION xconnection, BOOLEAN is_best_effort_analog, BOOLEAN ypbpr_port_enabled
 *  Changes       :
 *  Returns       : None
 *
 ***************************************************************************************************/
void SetNetflixAnalogCopyProtection(XCONNECTION xconnection, BOOLEAN is_best_effort_analog, BOOLEAN ypbpr_port_enabled)
{
    CGMS_INFO cgms_p;   // CGMS-A value that needs to be applied
    CORE_CONNECTION *pcc = NULL;
    HDI_VBI_DATA vbi_data_p;
    VIDEO_MODE mode;
    STATUS status = NOT_OK;

    /* If Best Effort is TRUE, then Set Copy Protection level as Copy Never, else ignore */
    if(TRUE == is_best_effort_analog)
    {
        memset(&(cgms_p), 0 , sizeof(cgms_p));
        memset(&(vbi_data_p), 0 , sizeof(vbi_data_p));
        memset(&(mode), 0, sizeof(mode));

        cgms_p.cgms = 0x03;   //Set as copy never
        cgms_p.aps = 0;       //APS is not used

        if((OK == XCGetCoreConnection(xconnection, &pcc)) &&
           (NULL != pcc->pcons))
        {
            vbi_data_p.vbi_type = HDI_VBI_CGMS;
            vbi_data_p.vbi_info.cgms_p = &(cgms_p);

            /*We are making the control always TRUE. Whether copying is allowed or not will be
              decided by cgms bits passed to Drivers*/
            vbi_data_p.control = TRUE;

            CGMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "SetNetflixAnalogCopyProtection",
                      "Best Effor for Analog Copy Protection [%d] CGMS[%d]",
                      is_best_effort_analog, cgms_p.cgms));

            /*Set CGMS for Analog video port SD*/
            status = SetVBIData((TAG)xconnection, SD, &vbi_data_p);

            if(OK != status)
            {
                CGMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "SetVBIData",
                            "Set VBI Data port = SD ERROR"));
            }

            /*Set CGMS for Analog video port YPbPr*/
            if(TRUE == ypbpr_port_enabled)
            {
#ifdef HDTV
                /* Check if YPbPr Port is in SD Resolution */
                if((OK == HDTVGetResolution(pcc->pcons->cons_device.dev_no, YPrPb, &mode)) &&
                   (!IsResolutionHD(mode.resolution)))
#endif
                {
                    status = SetVBIData((TAG)xconnection, YPrPb, &vbi_data_p);

                    if(OK != status)
                    {
                        CGMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                      "SetVBIData",
                                      "Set VBI Data port = YPrPb ERROR"));
                    }
                }
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : SetCompositeVideoOutput
 *  Description   : Sets the UHF output for the output of the remodulator
 *
 *  Parameters    : UHF_CH_NUM mode, UBYTE channel_number
 *  Changes       :
 *  Returns       : OK, NOT_OK, CHANNEL_NOT_VALID
 *
 ******************************************************************************/
STATUS SetCompositeVideoOutput( CHANNEL_MODE mode, UBYTE channel_number)
{
    STATUS status;
    ULONG vision_carrier;
    USHORT i;

    /*
    Need to set band plan for analogue channel support.
    Always call the HDI function as we do not keep the state of what
    mode the application is calling for. As the application does not
    check error status, no need to return status.
    */

    for (i=0; i< xc_num_decoders; i++)
    {
        (void)HDISetCableBandPlanXt((DEVICE_NO)i, mode);
    }

    status = ReturnVisionFrequency( mode, channel_number, &vision_carrier );

    if( status != OK )
    {
        /* if an invalid parameter sent, default to UK Channel 21 UHF */
        channel_number = 21;
        mode           = EUR_UHF;

            (void)ReturnVisionFrequency( mode, channel_number, &vision_carrier );
    }

    /* HDISetRFModulatorFrequency function calculates sound offset */
    if ((status = (STATUS)HDISetRFModulatorFrequency(vision_carrier)) == OK)
    {
        (void)SetChannelNumber( channel_number );
        (void)SetChannelMode( mode );
    }

    return( status );
}


/*******************************************************************************
 *
 *  Function Name : ReturnVisionFrequency
 *  Description   : Sets the UHF output for the output of the remodulator by going
 *                    through a look-up table to get he correct parameters and then
 *                    calculating the vision frequency.
 *
 *  Parameters    : UHF_CH_NUM mode, UBYTE channel_number ULONG *ReturnVisionFrequency
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

static STATUS ReturnVisionFrequency(CHANNEL_MODE ch_mode, UBYTE channel, ULONG *vision_frequency )
{
    UBYTE count = 0;
    BOOLEAN found = FALSE;

    /* Find correct entry in table */
    while( found != TRUE )
    {
        if(    ch_mode == band_plan[count].channel_mode &&
            channel >= band_plan[count].lower_channel &&
            channel <= band_plan[count].upper_channel )
        {
            found = TRUE;
        }
        else
        {
            count++;
            if( count >= NUM_OF_ENTRIES )
            {
                return CHANNEL_NOT_VALID;
            }
        }
    }

    /* Calculate Band Plan */
    *vision_frequency = band_plan[count].base_freq;
#ifdef ENABLE_LP64_SUPPORT
    *vision_frequency +=(uint32_t)((channel - band_plan[count].lower_channel ) * band_plan[count].channel_spacing);
#else
    *vision_frequency +=(channel - band_plan[count].lower_channel ) * band_plan[count].channel_spacing;
#endif
    return OK;
}


/*******************************************************************************
 *
 *  Function Name : SetCompositeOutputStd
 *  Description   :
 *
 *  Parameters    : DEF_LINE_STD def_standard
 *  Changes       : composite TV output mode if currently NOT decoding video
 *                  NVM setting of 625 or 525 line standard if NVM corrupt
 *  Returns       : HDI status of HDISetVideoStandard call
 *
 ******************************************************************************/

void SetCompositeOutputStd(DEF_LINE_STD def_standard)
{
    VIDEO_STANDARDS get_comp_std;
    HDI_STATUS status = NOT_OK;

    switch(def_standard)
    {
        case dls_525_line:
                        if (Get525LineCompStd( &get_comp_std ) == OK)
                        {
                            if (Is525or625LineStandard(get_comp_std) == IS_525_LINE_STANDARD)
                            {
                                status = HDISetVideoStandard(get_comp_std);
                            }
                        }

                        if (status != OK) /* either NOT_OK or HARDWARE_RESTRICTION */
                        {
                            (void)Update525LineCompStd(CS_NTSC_M);
                            (void)HDISetVideoStandard(CS_NTSC_M);
                        }
                        break;

        case dls_625_line:
                        if (Get625LineCompStd( &get_comp_std ) == OK)
                        {
                            if (Is525or625LineStandard(get_comp_std) == IS_625_LINE_STANDARD)
                            {
                                status = HDISetVideoStandard(get_comp_std);
                            }
                        }

                        if (status != OK) /* either NOT_OK or HARDWARE_RESTRICTION */
                        {
                            (void)Update625LineCompStd(CS_PAL_I);
                            (void)HDISetVideoStandard(CS_PAL_I);
                        }
                        break;
        default:
                        (void)SetDefLineStandard(dls_625_line);
                        if (Get625LineCompStd( &get_comp_std ) == OK)
                        {
                            if (Is525or625LineStandard(get_comp_std) == IS_625_LINE_STANDARD)
                            {
                                status = HDISetVideoStandard(get_comp_std);
                            }
                        }

                        if (status != OK) /* either NOT_OK or HARDWARE_RESTRICTION */
                        {
                            (void)Update625LineCompStd(CS_PAL_I);
                            (void)HDISetVideoStandard(CS_PAL_I);
                        }
                        break;
    }
}
/*CQ:1277469:PIP Enabling multiple decoder based component control*/
/*******************************************************************************
 *
 *  Function Name : InitialiseAVOutputControl
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void InitialiseAVOutputControl(void)
{

    SCART_PIN8_LEVELS scart_pin_level;
    SCART_VIDEO_FORMATS vcr_video_format;
    SCART_VIDEO_FORMATS tv_video_format;
    BOOLEAN audio_mute_status;
    TV_ASPECT_RATIOS get_display_type;


    scart_pin_level = ASPECT_RATIO_4_3;

    if (GetNvDisplayType( &get_display_type ) == OK)
    {
        switch(get_display_type)
        {
            case TV_16_9:
                        scart_pin_level = ASPECT_RATIO_16_9;
                        break;
            case TV_4_3:
            case TV_ALL_RATIOS:
            default:
                        break;
        }
    }

    (void)HDISetScartPin8 (PIN_8_INACTIVE, current_scart_pin_level = scart_pin_level);

    /* now setup the scart output modes */
    if (GetNvScartVideoFormat (&vcr_video_format, &tv_video_format) == OK)
    {
        /* this will try to update NVRam but the values are the same so will not bother */
        ScartSetVideoFormat (vcr_video_format, tv_video_format);
    }

    (void) HDIOSDDisplay(TRUE);


    /************************************************/
    /*                                              */
    /* initialise the volume level                  */
    /*                                              */
    /************************************************/

    GetMuteStatus(&audio_mute_status);
    SetMuteStatus(audio_mute_status);

    /* On every bootup Application will call APISetVolume(), so there is no
     * need to set default volume from core.
     */

}

/*******************************************************************************
 *
 *  Function Name : InitialiseVideo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

void InitialiseVideo(XC_CONSUMER *pcons)
{
    TV_ASPECT_RATIOS display_type;
    TV_ASPECT_RATIOS get_display_type;

    /************************************************/
    /*                                              */
    /* initialise monitor type                      */
    /*                                              */
    /************************************************/
    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    if(pcons != NULL)
    {
        display_type = TV_4_3; /* set default display type */
        if (GetNvDisplayType( &get_display_type ) == OK)
        {
            switch(get_display_type)
            {
                case TV_4_3:
                            break; /* display_type and scart_level already correctly set */
                case TV_16_9:
                            display_type = TV_16_9;
                            break;

                case TV_ALL_RATIOS:    /* for this case core goes with input video's AR
                                          At this point video status cannot be obtained;
                                          This case will eventually be handled on new
                                          video RUNNING status */
#ifdef CDI
                            display_type = TV_ALL_RATIOS;
#endif
                            EnableWideScreenSignaling(pcons->cons_device.dev_no);
                            break;
                default:
                            /* NVRAM either corrupt or not initialised */
                            SetNvDisplayType( display_type );
                            break;
            }
        }
        else /* Incase NVRAM corrupted */
        {
             SetNvDisplayType( display_type );
        }
        /*CQ:1277469:PIP Enabling multiple decoder based component control*/
        (void)HDISetTVAspectRatioXt(pcons->cons_device.dev_no, display_type);

        /************************************************/
        /*                                              */
        /* enable video output and OSD                  */
        /*                                              */
        /************************************************/

        (void) HDIEnableVideoXt(pcons->cons_device.dev_no, TRUE);

    }
}

/*******************************************************************************
 *
 *  Function Name : CheckLineStandard
 *  Description   : Checks the given video standard is 525 line standard or
 *                  625 line standard
 *
 *  Parameters    :video_std{IN],is_525_line_std[OUT]&is_625_line_std[OUT]
 *  Changes       :is_525_line_std & is_625_line_std
 *  Returns       :
 *
 ******************************************************************************/
void CheckLineStandard(UBYTE video_std,BOOLEAN *is_525_line_std,BOOLEAN *is_625_line_std)
{
    LINE_STANDARD standard_is;

    standard_is = Is525or625LineStandard((VIDEO_STANDARDS)video_std);
    if(standard_is == IS_525_LINE_STANDARD)
    {
        *is_525_line_std = TRUE;
    }
    else if(standard_is == IS_625_LINE_STANDARD)
    {
        *is_625_line_std = TRUE;
    }
}

/*******************************************************************************
 *
 *  Function Name : Is525or625LineStandard
 *  Description   : A single function to return the type of video line standard (if
                    recognised) passed in std.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : IS_525_LINE_STANDARD, IS_625_LINE_STANDARD, NOT_RECOGNISED
 *
 ******************************************************************************/

static LINE_STANDARD Is525or625LineStandard(VIDEO_STANDARDS std)
{
    LINE_STANDARD standard_is;

    switch (std)
    {
        case    CS_PAL_M:
        case    CS_PAL_525:
        case    CS_NTSC_M:
        case    CS_SECAM_M:
                        standard_is = IS_525_LINE_STANDARD;
                        break;
        case    CS_PAL_N:
        case    CS_PAL_BG:
        case    CS_PAL_I:
        case    CS_PAL_DK:
        case    CS_PAL_H:
        case    CS_SECAM:
        case    CS_SECAM_BG:
        case    CS_SECAM_DK:
        case    CS_NTSC_625:
                        standard_is = IS_625_LINE_STANDARD;
                        break;
        default:
                        standard_is = NOT_RECOGNISED;
                        break;

    }
    return(standard_is);
}


/*******************************************************************************
 *
 *  Function Name : GetLineStdFromVideoFrameRate
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static DEF_LINE_STD GetLineStdFromVideoFrameRate(FRAME_RATES frame_rate)
{
    DEF_LINE_STD def_disp_std;
    switch(frame_rate)
    {
        case FR_25HZ:
        case FR_50HZ:
        case FR_25PHZ:
        case FR_50PHZ:
        /* 24 frames per second is defaulted as  PAL. This is because the currently
         * existing function:ConvertFrameRateToRefreshRate() treats FR_24 as PAL. */
        case FR_24:
            return( dls_625_line );

        case FR_30HZ:
        case FR_60HZ:
        case FR_29_97HZ:
        case FR_59_94HZ:
        case FR_30PHZ:
        case FR_60PHZ:
        case FR_29_97PHZ:
        case FR_59_94PHZ:
        case FR_23_976PHZ:
            return( dls_525_line );

        default:
            GetDefLineStandard(&def_disp_std);
            return( def_disp_std );
     }
}

/*******************************************************************************
 *
 *  Function Name : CORE_GetFrameTime
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
UBYTE CORE_GetFrameTime( void )
{
    UBYTE frame_time = 0;
    VIDEO_STATUS video_status = { 0 };

    (void)RefHDIGetVideoStatus(&video_status);

    switch( video_status.frame_rate )
    {
        case FR_25HZ:
        case FR_50HZ:
        case FR_24:
        case FR_25PHZ:
        case FR_50PHZ:
            frame_time = FORTY_MILLISECONDS;
            break;

        case FR_30HZ:
        case FR_60HZ:
        case FR_29_97HZ:
        case FR_59_94HZ:
        case FR_30PHZ:
        case FR_60PHZ:
        case FR_29_97PHZ:
        case FR_59_94PHZ:
        case FR_23_976PHZ:
            frame_time = THIRTY_MILLISECONDS;
            break;

        default:
            break;
     }

     return ( frame_time );
}

/*******************************************************************************
 *
 *  Function Name : SendUpdatedVideoStatus
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void SendUpdatedVideoStatus(VIDEO_CONFIG *video_config)
{
    OSQEasyPostDlyLoop((void *)video_config, (UBYTE)sizeof(VIDEO_CONFIG),
                       APP_EV_QUEUE, SVM_TASK, APP_TASK, EV_VIDEO_PARAMETERS,
                       SVM_API_WAIT_TICKS, SVM_API_TRY_TIMES);
}


/*******************************************************************************
 *
 *  Function Name : SetTVAspectRatio
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void SetTVAspectRatio(ASPECT_RATIOS video_pel_aspect_ratio)
{
    TV_ASPECT_RATIOS display_aspect_ratio;
    TV_ASPECT_RATIOS  set_display_to = TV_4_3;
    SCART_PIN8_LEVELS set_scart_pin_level_to = ASPECT_RATIO_4_3;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    /* Lets first check to see of we are able to view both 16:9 and by 4:3 video */
    GetNvDisplayType(&display_aspect_ratio);
    /* Depending upon the Video Signal Aspect Ratio */
    if (display_aspect_ratio == TV_ALL_RATIOS)
    {
        /* ONLY try and change output aspect ratio if 16:9 TV display connected */
        switch(video_pel_aspect_ratio)
        {
            case AR16_9:
                    set_display_to = TV_16_9;
                    set_scart_pin_level_to   = ASPECT_RATIO_16_9;
                    break;
            case AR4_3:
                    set_display_to = TV_4_3;
                    set_scart_pin_level_to   = ASPECT_RATIO_4_3;
                    break;
        }
#ifdef CDI
        set_display_to = TV_ALL_RATIOS;
#endif
        HDISetTVAspectRatioXt(decoder, set_display_to);
        HDISetScartPin8(PIN_8_INACTIVE, current_scart_pin_level = set_scart_pin_level_to);
    }
}

/***************************************************************************
 Name:          ActionNewVideoStatus
 Function:      Acts on the arrival of a new video sequence header.
 Parameters:    Message payload containing the sequence header info.
 Changes:       Video decoding (PAL/NTSC).
 Returns:               None.
 ***************************************************************************/

STATUS ActionNewVideoStatus (void *payload)
{
#ifdef HDTV
    BOOLEAN aspect_ratio_changed = FALSE;
    BOOLEAN resolution_changed_since_last_run = FALSE;
    BOOLEAN frame_rate_changed_since_last_run = FALSE;

#ifndef AR_BACKWARD_COMPATIBILITY
    VIDEO_PLANE_CONTROL video_plane_ctrl;
#endif

#endif
    HDI_PL_VIDEO_STATUS_CHANGED_XT *video;
    CORE_CONNECTION *pcc;
    DEF_LINE_STD line_standard;
    XC_DECODER_CONSUMER *dec_cons;
    MODULE *video_module;
    STATUS status = OK;
#ifndef AR_BACKWARD_COMPATIBILITY
    STATUS RetVal = OK;
#else
    BOOLEAN video_plane_enabled  = FALSE;
#endif /* AR_BACKWARD_COMPATIBILITY */
    CONTEXT *p_context = NULL;
    DEVICE_NO cons_dev_no;
    VIDEO_CONFIG video_config = {
                                    0                   /* horiz_res */,
                                    0                   /* vert_res */,
                                    (ASPECT_RATIOS)0xFF /* aspect_ratio */,
                                    (FRAME_RATES)0xFF   /* fr */,
                                    (BOOLEAN)0          /* line_std_allowed */
                                };

    video = payload;

    XTREAM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewVideoStatus", "New Video Status from driver %d ",video->video_state.state));
    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    if ((XCGetCoreConnection(video->xconnection, &pcc) == OK)&&(pcc->pcons != NULL))
    {
        dec_cons = XCGetDecoderConsumer(pcc);
        video_module = dec_cons->modules[CT_VIDEO];
        cons_dev_no = dec_cons->cons.cons_device.dev_no;
        if (video->change_mask)  /*ONLY act on driver event if change mask indicates a non-zero value */
        {
            video_config = video_module->extra_module_data.video_data->current_video_config;
            NewVideoStatus(video->change_mask, &video->video_state, video_module);

            status = CONTEXT_GetContextByXconnection(video->xconnection, &p_context);

            if(status == OK)
            {
                if(p_context->display_context.b_apply_aspect_ratio == TRUE)
                {
                    if (IsVideoConfigEqual(&video_module->extra_module_data.video_data->current_video_config, &video_config) == FALSE)
                    {
#ifndef IGNORE_LINE_STANDARD_CHECK
                        /* check to see that TV output line standard change is required */
                        if ( (video_module->extra_module_data.video_data->current_video_config.fr != video_config.fr) &&
                             (video_module->extra_module_data.video_data->current_video_config.line_std_allowed) )
                        {
                            line_standard = GetLineStdFromVideoFrameRate(video_module->extra_module_data.video_data->current_video_config.fr);
                            SetCompositeOutputStd(line_standard);
                        }
#endif
                        if (video_module->extra_module_data.video_data->current_video_config.aspect_ratio != video_config.aspect_ratio)
                        {
                            SetTVAspectRatio(video_module->extra_module_data.video_data->current_video_config.aspect_ratio);
                        }

                        /* notify application */
                        video_config = video_module->extra_module_data.video_data->current_video_config;
                        SendUpdatedVideoStatus(&video_config);
                    }

#ifndef AR_BACKWARD_COMPATIBILITY
                    /* core should apply the aspect ratio and display format when we get
                       VIDEO_ASPECT_RATIO_CHANGED or VIDEO_RUNNING event from shim */
                    if (((video->change_mask & VIDEO_ASPECT_RATIO_CHANGED) != 0) ||
                        ((((video->change_mask & VIDEO_DECODING_STATE_CHANGED) != 0) &&
                        (video->video_state.state == VIDEO_RUNNING))))
                    {
                        RetVal = SVMAR_HandleVideoStateChange();
                    }
#endif /* AR_BACKWARD_COMPATIBILITY */


#ifdef HDTV
                    if ((video->change_mask & VIDEO_ASPECT_RATIO_CHANGED) != 0)
                    {
                        aspect_ratio_changed = TRUE;
                    }

                    /* has video started running? If it has then set aspect_ratio_changed to TRUE
                     * to force the display format to be re-applied. If the user changes format
                     * on a channel where there is no video, then drivers will reject calls and so
                     * we reapply the format when video starts running.
                     */
                    if (((video->change_mask & VIDEO_DECODING_STATE_CHANGED) != 0) &&
                        (video->video_state.state == VIDEO_RUNNING))
                    {
                        aspect_ratio_changed = TRUE;
                    }

                    /* Handle Resoultion change incase Native mode is enabled */
                    if ((HDTVIsNativeModeEnabled() == TRUE) || (HDTVIsFilmModeEnabled() == TRUE))
                    {
                        /* Inform HD module that video status has changed */

                        /* has the resolution changed? */
                        if ((video->video_state.state == VIDEO_RUNNING) &&
                            (((video->change_mask & VIDEO_HORIZONTAL_SIZE_CHANGED)  != 0)||
                            ((video->change_mask & VIDEO_VERTICAL_SIZE_CHANGED)  != 0) ||
                            ((video->change_mask & VIDEO_DECODING_STATE_CHANGED) != 0) ))
                        {
                            resolution_changed_since_last_run = TRUE;
                        }

                        /* has the frame rate changed */
                        if ((video->change_mask & VIDEO_FRAME_RATE_CHANGED) != 0)
                        {
                            frame_rate_changed_since_last_run = TRUE;
                        }
                    }

                    /* has the video just started to run? */
                    if (video->video_state.state == VIDEO_RUNNING)
                    {
                        /* Apply resolution changes and frame rate changes only when the
                         * video state is RUNNING.

                         * If native mode is set,
                         *  1. Disable the pillar and letter boxes
                         *  2. Disable video plane
                         *  3. Update the resolution */
                         /*  CQ 2375820 - TCH XH2S - Quick double video flashes after channel change or DCA
                                             *  For Film mode support feature, disable video plane and call HDTVResolutionChanged() only
                                             *  when m/w will apply resolution change because call flow will come here for each channel
                                             *  change and disabling/enabling video plan for each channel change would result in quick
                                             *  video flash.
				                 */
                        if ((HDTVIsNativeModeEnabled() == TRUE) || ((HDTVIsFilmModeEnabled() == TRUE) && (TRUE == HDTVIsResolutionChangeRequired(cons_dev_no))))
                        {
#ifdef AR_BACKWARD_COMPATIBILITY
                            (void)GFX_SetPillarLetterBoxBars(FALSE);
#endif /* AR_BACKWARD_COMPATIBILITY */

        /*** CQ762707 ***/
#ifndef AR_BACKWARD_COMPATIBILITY
                            video_plane_ctrl = VIDEO_PLANE_FORCE_DISABLE;
                            (void)ControlVideoPlane(cons_dev_no, video_plane_ctrl);
#else
                            (void)HDIEnableVideoPlaneXt(cons_dev_no, FALSE);
#endif /* AR_BACKWARD_COMPATIBILITY */

                            HDTVResolutionChanged(cons_dev_no, resolution_changed_since_last_run,
                                                    frame_rate_changed_since_last_run);
                        }

                        resolution_changed_since_last_run = FALSE; /* Reset resolution flag */
                        frame_rate_changed_since_last_run = FALSE; /* Reset frame rate flag */

#ifdef HDTV_DEBUG
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewVideoStatus","Disabling video plane"));
#endif /* HDTV_DEBUG */


                        /* Restore the video plane to the state last set by the UI. */
        /*** CQ762707 ***/
#ifndef AR_BACKWARD_COMPATIBILITY
                        video_plane_ctrl = VIDEO_PLANE_RESTORE;
                        (void)ControlVideoPlane(cons_dev_no, video_plane_ctrl);
#else
                        if (APIGetVideoPlaneEnableStatus(&video_plane_enabled) != OK)
                        {
                            video_plane_enabled = TRUE;
                        }
#ifdef HDTV_DEBUG
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewVideoStatus","Enabling video plane : %s", (video_plane_enabled==TRUE)?"TRUE":"FALSE"));
#endif /* HDTV_DEBUG */
                        (void)HDIEnableVideoPlaneXt(cons_dev_no, video_plane_enabled);
#endif /* AR_BACKWARD_COMPATIBILITY */
                    }

 /* With new asect ratio implementation, old API's should not get call */
#ifdef AR_BACKWARD_COMPATIBILITY
                    if (aspect_ratio_changed == TRUE)
                    {
                        HDTVAspectRatioChanged();
                    }
#endif /* AR_BACKWARD_COMPATIBILITY */

#endif /* HDTV */

                }
                else
                {
                    /* Apply display settings to secondary contexts upon video state RUNNING */
                    if((p_context->b_primary != TRUE) &&
                       (((video->change_mask & VIDEO_DECODING_STATE_CHANGED) != 0) &&
                        (video->video_state.state == VIDEO_RUNNING)))
                    {
                        status = CONTEXT_ApplyDisplaySettings(p_context);
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewVideoStatus","CONTEXT_ApplyDisplaySettings status : %x", status));
                    }
                }
#ifdef ENABLE_HDR_SUPPORT
                if(video->change_mask & VIDEO_HDR_PARAMS_CHANGED)
                {
                    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewVideoStatus"," VIDEO_HDR_PARAMS_CHANGED "));
                    HDTVConfigureHDR(cons_dev_no, video->xconnection);
                }
#endif /* ENABLE_HDR_SUPPORT */
            }
        }
    }
    return(status);
}
/*CQ 1288043:Context implementation in CORE for Picture in Picture*/
/*******************************************************************************
 *  Function Name : ApplyNewVideoStatus
 *  Description   : Applies the new display settings
 *  Parameters    : IN xconn
 *                  IN change_mask
 *  Returns       : OK,NOT_OK
 *
 ******************************************************************************/
STATUS ApplyNewDisplaySettings(XCONNECTION xconn)
{
#ifdef HDTV
    BOOLEAN aspect_ratio_changed = FALSE;
    BOOLEAN resolution_changed_since_last_run = FALSE;
    BOOLEAN frame_rate_changed_since_last_run = FALSE;
#ifndef AR_BACKWARD_COMPATIBILITY
    VIDEO_PLANE_CONTROL video_plane_ctrl;
#endif
#endif
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc = NULL;
    XC_DECODER_CONSUMER* dec_cons = NULL;
    MODULE *video_module = NULL;
    DEVICE_NO cons_dev_no;
#ifndef AR_BACKWARD_COMPATIBILITY
    STATUS RetVal = OK;
#else
    BOOLEAN video_plane_enabled  = FALSE;
#endif /* AR_BACKWARD_COMPATIBILITY */

    if ((XCGetCoreConnection(xconn, &pcc) == OK)&&(pcc->pcons != NULL))
    {
        dec_cons = XCGetDecoderConsumer(pcc);
        video_module = dec_cons->modules[CT_VIDEO];
        cons_dev_no = dec_cons->cons.cons_device.dev_no;
        SetTVAspectRatio(video_module->extra_module_data.video_data->current_video_config.aspect_ratio);

#ifndef AR_BACKWARD_COMPATIBILITY
        /* core should apply the aspect ratio and display format when we get
           VIDEO_ASPECT_RATIO_CHANGED or VIDEO_RUNNING event from shim */
        if (video_module->running_status == CS_RUNNING)
        {
            RetVal = SVMAR_HandleVideoStateChange();
        }
#endif /* AR_BACKWARD_COMPATIBILITY */

#ifdef HDTV
        /* has video started running? If it has then set aspect_ratio_changed to TRUE
         * to force the display format to be re-applied. If the user changes format
         * on a channel where there is no video, then drivers will reject calls and so
         * we reapply the format when video starts running.
         */
        if (video_module->running_status == CS_RUNNING)
        {
            aspect_ratio_changed = TRUE;
        }

        /* Handle Resoultion change incase Native mode is enabled */
        if (HDTVIsNativeModeEnabled() == TRUE)
        {
            if (video_module->running_status == CS_RUNNING)
            {
                resolution_changed_since_last_run = TRUE;
            }
            frame_rate_changed_since_last_run = TRUE;
        }

        /* has the video just started to run? */
        if (video_module->running_status == CS_RUNNING)
        {
            /* Apply resolution changes and frame rate changes only when the
             * video state is RUNNING.

             * If native mode is set,
             *  1. Disable the pillar and letter boxes
             *  2. Disable video plane
             *  3. Update the resolution */
            if (HDTVIsNativeModeEnabled() == TRUE)
            {
#ifdef AR_BACKWARD_COMPATIBILITY
                (void)GFX_SetPillarLetterBoxBars(FALSE);
#endif /* AR_BACKWARD_COMPATIBILITY */

        /*** CQ762707 ***/
#ifndef AR_BACKWARD_COMPATIBILITY
                video_plane_ctrl = VIDEO_PLANE_FORCE_DISABLE;
                (void)ControlVideoPlane(cons_dev_no, video_plane_ctrl);
#else
                (void)HDIEnableVideoPlaneXt(cons_dev_no, FALSE);
#endif /* AR_BACKWARD_COMPATIBILITY */

                HDTVResolutionChanged(cons_dev_no,
                        resolution_changed_since_last_run,
                  frame_rate_changed_since_last_run);
            }

#ifdef HDTV_DEBUG
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ApplyNewVideoStatus","Disabling video plane"));
#endif /* HDTV_DEBUG */


            /* Restore the video plane to the state last set by the UI. */
        /*** CQ762707 ***/
#ifndef AR_BACKWARD_COMPATIBILITY
            video_plane_ctrl = VIDEO_PLANE_RESTORE;
            (void)ControlVideoPlane(cons_dev_no, video_plane_ctrl);
#else
            if (APIGetVideoPlaneEnableStatus(&video_plane_enabled) != OK)
            {
                video_plane_enabled = TRUE;
            }
#ifdef HDTV_DEBUG
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ApplyNewVideoStatus","Enabling video plane : %s", (video_plane_enabled==TRUE)?"TRUE":"FALSE"));
#endif /* HDTV_DEBUG */
                (void)HDIEnableVideoPlaneXt(cons_dev_no, video_plane_enabled);
#endif /* AR_BACKWARD_COMPATIBILITY */
        }

        /* With new asect ratio implementation, old API's should not get call */
#ifdef AR_BACKWARD_COMPATIBILITY
        if (aspect_ratio_changed == TRUE)
        {
            HDTVAspectRatioChanged();
        }
#endif /* AR_BACKWARD_COMPATIBILITY */

#endif /* HDTV */
        status = OK;
    }
    return(status);
}
/******************************************************************************
 *
 * NewVideoStatus() function called by ActionNewVideoStatus() SVM handler function in response to
 * HDI_EV_NEW_VIDEO_STATUS driver event
 * OR
 * in UpdateVideoPids()- svmvideo.c with change_mask set to zero to force display device into default
 * TV line standard
 *
 *******************************************************************************/

void NewVideoStatus(USHORT change_mask, VIDEO_STATUS *video_state, MODULE *video_module)
{
    VIDEO_STATUS current_video_status;
    VIDEO_STOP_MODES video_stop_mode;
    VIDEO_STOP_MODES default_stop_mode;
    ASPECT_RATIOS aspect_ratio;
    COMPONENT_STATUS video_status = CS_NOT_RUNNING;
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    XBOOL isRunning = XFALSE;
    MW_STREAM_COMPONENT_REF pComponent_ref = {0};
    XSTREAM_COMPONENT_INFO pComponent_info = {0};
    STATUS status = OK;
#endif
    /*
     * An initialiser of 0xFF for both pel_aspect_ratio and frame_rate (values that are not defined in
     * ASPECT_RATIOS and FRAME_RATES typedef enum's) are used here to force initialisation of
     * posted_video_config after the first video decoder event.
     */

    /* only if video is running do we want to update the output standard */
    /* the HDI will not decode video that we are not allowed to view. thus */
    /* we don't have to worry here about whether or not the current video is valid or not */

#ifdef HDTV_DEBUG
    f_txt_buff[0] = '\0';

    if (change_mask & VIDEO_DECODING_STATE_CHANGED)
    {
        strcat(f_txt_buff,"decoding : ");

        if (video_state->state == VIDEO_RUNNING)
        {
            strcat(f_txt_buff,"running ");
        }
        else if (video_state->state == VIDEO_STOPPED)
        {
            strcat(f_txt_buff,"stopped ");
        }
        else
        {
            strcat(f_txt_buff,"error ");
        }

    }

    if (change_mask & VIDEO_HORIZONTAL_SIZE_CHANGED)
    {
        strcat(f_txt_buff,"horiz size ");
    }

    if (change_mask & VIDEO_VERTICAL_SIZE_CHANGED)
    {
        strcat(f_txt_buff,"vert size ");
    }

    if (change_mask & VIDEO_ASPECT_RATIO_CHANGED)
    {
        strcat(f_txt_buff,"aspect ");
    }

    if (change_mask & VIDEO_FRAME_RATE_CHANGED)
    {
        strcat(f_txt_buff,"frame ");
    }

    if (change_mask & VIDEO_LINE_STD_ALLOWED_CHANGED)
    {
        strcat(f_txt_buff,"line std ");
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewVideoStatus","%s", f_txt_buff));
#endif /* HDTV_DEBUG */

    if (change_mask & VIDEO_DECODING_STATE_CHANGED)
    {
        switch(video_state->state)
        {
            case VIDEO_RUNNING:
                IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 22", "In NewVideoStatus, VIDEO_RUNNING Xconnection %u", video_module->pdc->cons.pcc->xconnection));
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewVideoStatus","CCA %d RUNNING", OSTimeGet()));
                #if defined (CORE_IEX_DBG)
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewVideoStatus","VIDEO_RUNNING %d", OSTimeGet()));
                #endif /* CORE_IEX_DBG */

#ifdef ENABLE_DAI_SDK_SESSION
                (void)XCONN_GetDAISessionCallback(&callback);
                if((callback != NULL) &&
                   (video_module->pdc->cons.pcc->conn_type == XCONNTYPE_LIVE_VIEWING) &&
                   ((ComponentState(video_module) == CS_WAITING_RUNNING) ||
                    (ComponentState(video_module) == CS_RUNNING_TIMEOUT)))
                {
                    data.xconn = video_module->pdc->cons.pcc->xconnection;
                    data.xconn_type = XCONNTYPE_LIVE_VIEWING;

                    pComponent_ref.stream_type = MW_XSTREAM_DATA_T;
                    pComponent_ref.stream_subtype = MW_XSUBSTREAM_SCTE_SPLICE;
                    status = XMW_CONN_GetStreamComponentInfo(data.xconn, &pComponent_ref,
                                                            &isRunning, &pComponent_info);
                    if((status == OK) && (isRunning == XTRUE) && (pComponent_info.pid != 0))
                    {
                        data.splice_pid = pComponent_info.pid;
                    }
                    else
                    {
                        data.splice_pid = INVALID_PID;
                    }
                    data.es_pid = video_module->current_es_pid;
                    callback(E_XCONN_DAI_SESSION_EVENT_ON_FRAME_PRESENTED, data);
                }
#endif

                /* BEGIN_IRIS_LIVE */
                /* PURPOSE: To notify FRAME_PRESENTED XCONN event */
#ifdef IRIS_LIVE
                XCON_IRIS_HandleVideoRunning(video_module->pdc->cons.pcc,
                                            video_module->current_es_pid,
                                            ComponentState(video_module));
#endif
                /* END_IRIS_LIVE */

                VideoRunning(TRUE, video_module);

                /* BEGIN_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */
                /* PURPOSE: For SWESP, Mute AUDIO until FRAME_PRESENTED to avoid audio glitch */
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_SWESP_FIX)
                /* For LIVE via SWESP, AUDIO is Muted before starting decoder.
                   Since VIDEO FRAME_PRESENTED now, we can unmute AUDIO */
                if (XCIsLiveSubstitutionAvailable(video_module->pdc->cons.pcc->xconnection))
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                     "NewVideoStatus",
                                     "Allowing AUDIO Unmute on FRAME_PRESENTED"));
                    SetDecoderForcedMute(FALSE);
                }
#endif
                /* END_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */

                break;
            case VIDEO_ERROR:
            case VIDEO_DESCRAMBLE_FAILED:
                if(video_state->state == VIDEO_ERROR)
                {
                    #if defined (CORE_IEX_DBG)
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewVideoStatus","VIDEO_ERROR %d", OSTimeGet()));
                    #endif /* CORE_IEX_DBG */
                    video_status = CS_ERROR;
                }
                else if(video_state->state == VIDEO_DESCRAMBLE_FAILED)
                {
                    #if defined (CORE_IEX_DBG)
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewVideoStatus","VIDEO_DESCRAMBLE_FAILED %d", OSTimeGet()));
                    #endif /* CORE_IEX_DBG */
                    video_status = CS_DESCRAMBLE_FAIL;
                }
                NotifyAVErrorStatus(video_module,video_status);
        /* Allow Fall through */
            case VIDEO_STOPPED:
            #if defined (CORE_IEX_DBG)
                if(video_state->state == VIDEO_STOPPED)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewVideoStatus","VIDEO_STOPPED %d", OSTimeGet()));
                }
            #endif /* CORE_IEX_DBG */

            default:
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewVideoStatus","CCA %d NOT RUNNING", OSTimeGet()));
                VideoRunning(FALSE, video_module);
                break;
        }
    }
    /* Update current_video_config with those details flagged as having changed since the last update */
    /* if (change_mask & VIDEO_HORIZONTAL_SIZE_CHANGED)
        video_module->extra_module_data.video_data->current_video_config.horiz_res = video_state->horz_size;
    if (change_mask & VIDEO_VERTICAL_SIZE_CHANGED)
        video_module->extra_module_data.video_data->current_video_config.vert_res = video_state->vert_size;
    if (change_mask & VIDEO_ASPECT_RATIO_CHANGED)
        video_module->extra_module_data.video_data->current_video_config.aspect_ratio = video_state->pel_aspect_ratio;
    if (change_mask & VIDEO_FRAME_RATE_CHANGED)
        video_module->extra_module_data.video_data->current_video_config.fr = video_state->frame_rate;
    if (change_mask & VIDEO_LINE_STD_ALLOWED_CHANGED)
        video_module->extra_module_data.video_data->current_video_config.line_std_allowed = video_state->line_std_allowed;*/

    /* a change_mask of null represents a special condition that identifies the call to ActionNewVideoStatus()
     has originated internally within SVM. The only place that this can occur is is in UpdateVideoPids 'svmvideo.c'.
     Its purpose is to force the video output into the default TV line standard. All other calls to ActionNewVideoStatus()
     will be by the SVM event handler in response to the driver event HDI_EV_NEW_VIDEO_STATUS. The change_mask in such
     instances should ALWAYS be non-zero */

    if (change_mask) /* change_mask is non-zero => this is a driver generated update */
    {
        HDIGetVideoStatusXt(video_module->pdc->cons.cons_device.dev_no, &current_video_status);
        if (current_video_status.state == VIDEO_RUNNING)
        {
             /* Update video_data_struct structure in video module  5 lines below*/
             XCGetLock();
             video_module->extra_module_data.video_data->current_video_config.horiz_res = current_video_status.horz_size;
             video_module->extra_module_data.video_data->current_video_config.vert_res = current_video_status.vert_size;
             video_module->extra_module_data.video_data->current_video_config.aspect_ratio = current_video_status.pel_aspect_ratio;
             video_module->extra_module_data.video_data->current_video_config.fr = current_video_status.frame_rate;
             video_module->extra_module_data.video_data->current_video_config.line_std_allowed = current_video_status.line_std_allowed;
             XCFreeLock();
        }
        else
        {
            GetCurrentFreezeFrameMode(&video_stop_mode, video_module);
            GetFreezeFrameMode(&default_stop_mode);

            /*
             * if video is paused then we will set the current aspect ratio as it is,
             * if it is blanked then we will set 4:3 as aspect ratio.
             */
            if( (video_stop_mode == FZ_FRAME) || ((video_stop_mode == FZ_DEFAULT) && (default_stop_mode == FZ_FRAME)) )
            {
                aspect_ratio = current_video_status.pel_aspect_ratio;
            }
            else
            {
                /* If Video is not running display OSD, Stillframe in Full screen.
                 * so that when we tune out of channels with different Aspect Ratios into a new
                 * service, if we were to display OSD (Ex: Parental Lock Screen) initially it will be consistant
                 */
                aspect_ratio = AR4_3;
            }

            XCGetLock();
            video_module->extra_module_data.video_data->current_video_config.aspect_ratio = aspect_ratio;
            XCFreeLock();
        }
    }
}

/***************************************************************************
 Name:          SetDefaultVideoStatus
 Function:      Called when the selected service does not have video component to
                apply the display settings
 Parameters:    Video Module
 Changes:
 Returns:
 ***************************************************************************/
void SetDefaultVideoStatus(MODULE *video_module)
{
    FRAME_RATES default_frame_rate;
    DEF_LINE_STD line_standard = dls_525_line;
    BOOLEAN send_video_status = FALSE;
    CONSUMER_DEV_TYPE cons_dev_type;
    CONTEXT *p_context = NULL;
    USHORT status = NOT_OK;
    VIDEO_CONFIG posted_video_config =  {
                                            0                   /* horiz_res */,
                                            0                   /* vert_res */,
                                            (ASPECT_RATIOS)0xFF /* aspect_ratio */,
                                            (FRAME_RATES)0xFF   /* fr */,
                                            (BOOLEAN)0          /* line_std_allowed */
                                        };
    send_video_status = FALSE;
    posted_video_config = video_module->extra_module_data.video_data->current_video_config;

    status = CONTEXT_GetContextByXconnection(video_module->pdc->cons.pcc->xconnection, &p_context);
    if(status == OK)
    {
        /* To set the default line standard */
        GetDefLineStandard(&line_standard);

        if (line_standard == dls_525_line)
        {
            default_frame_rate = FR_30HZ;
        }
        else /* default_line_std == dls_625_line */
        {
            default_frame_rate = FR_25HZ;
        }
        /*Apply default video status only on primary context*/
        ConvertDeviceTypeToSpecficConsType(&(video_module->pdc->cons.pcc->pcons->cons_device) , &cons_dev_type);

        if((p_context->b_primary == TRUE) && (cons_dev_type == CDT_DECODER))
        {
            /* No video pid so display OSD, Still Plane in full screen (4:3) */
            if (posted_video_config.aspect_ratio != AR4_3)
            {
#ifndef AR_BACKWARD_COMPATIBILITY
                SetTVAspectRatio(posted_video_config.aspect_ratio = AR4_3);
#endif /* AR_BACKWARD_COMPATIBILITY */
                send_video_status = TRUE;
            }

#ifndef IGNORE_LINE_STANDARD_CHECK
            if (posted_video_config.fr != default_frame_rate)
            {
                SetCompositeOutputStd(line_standard);
                posted_video_config.fr = default_frame_rate;
                send_video_status = TRUE;
            }

            if (send_video_status)
            {
                SendUpdatedVideoStatus(&posted_video_config);
            }
#endif
        }
        /*Update the video module for secondary context*/
        else
        {
            if (posted_video_config.aspect_ratio != AR4_3)
            {
                video_module->extra_module_data.video_data->current_video_config.aspect_ratio = AR4_3;
            }
            if (posted_video_config.fr != default_frame_rate)
            {

                video_module->extra_module_data.video_data->current_video_config.fr = default_frame_rate;
            }
        }
    }
}

/***************************************************************************
 Name:          IsVideoConfigEqual
 Function:      Compares 2 structures
 Parameters:    pointers to structures
 Changes:
 Returns:       True, if equal
 ***************************************************************************/
BOOLEAN IsVideoConfigEqual(VIDEO_CONFIG* x, VIDEO_CONFIG *y)
{
    return ((BOOLEAN)((x->horiz_res == y->horiz_res) &&
            (x->vert_res == y->vert_res) &&
            (x->aspect_ratio == y->aspect_ratio) &&
            (x->fr == y->fr) &&
            (x->line_std_allowed == y->line_std_allowed)));

}

/***************************************************************************
 Name:          ActionNewAudioStatus
 Function:      Acts on the arrival of a new audio sequence header.
 Parameters:    Message payload containing the sequence header info.
 Changes:
 Returns:       None.
 ***************************************************************************/

STATUS ActionNewAudioStatus (void *payload)
{
    HDI_PL_AUDIO_STATUS_CHANGED_XT *audio;
    USHORT change_mask;
    PL_AUDIO_PARAMETERS second_payload;
    CORE_CONNECTION *pcc;
    STATUS status = NOT_OK;
    BOOLEAN notify_application = FALSE;
    MODULE *audio_module;
    XC_DECODER_CONSUMER *dec_cons = NULL;
    COMPONENT_STATUS audio_status  = CS_NOT_RUNNING;
    CONSUMER_DEV_TYPE cons_dev_type;

    audio = payload;
    change_mask = audio->change_mask;
    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    if ((XCGetCoreConnection(audio->xconnection, &pcc) == OK)&&(pcc->pcons != NULL))
    {
        dec_cons = XCGetDecoderConsumer(pcc);

        audio_module = dec_cons->modules[CT_AUDIO];
        /* check to see if audio decoder has succesfully detected an MPEG audio stream */
        /* if an AC-3 stream detected, do not proceed - see else condition */
        if ((audio->audio_state.standard_id == MPEG)  ||
            ((audio->audio_state.standard_id == AC3) && (GetDolbyDigitalDecoderSupport() == TRUE))) /* proceed */
        {
            if ((change_mask & AUDIO_STATE_CHANGED) > 0)  /* audio state change */
            {
                switch(audio->audio_state.state)
                {
                    case AUDIO_RUNNING:

                        #if defined (CORE_IEX_DBG)
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewAudioStatus","AUDIO_RUNNING %d", OSTimeGet()));
                        #endif /* CORE_IEX_DBG */

                        AudioRunning(TRUE, audio_module);

                        /* BEGIN_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */
                        /* PURPOSE: For SWESP, Mute AUDIO until FRAME_PRESENTED to avoid audio glitch */
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_SWESP_FIX)
                        /* For LIVE via SWESP, AUDIO is Muted before starting decoder.
                           If VIDEO not present (AUDIO only service) or VIDEO already
                           running, unmute once we get AUDIO_RUNNING status */
                        if (XCIsLiveSubstitutionAvailable(pcc->xconnection))
                        {
                            MODULE* video_module = dec_cons->modules[CT_VIDEO];

                            if ((video_module->current_es_pid == NOT_PRESENT) ||
                                (ComponentState(video_module) == CS_RUNNING))
                            {
                                XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                                  "ActionNewAudioStatus",
                                                  "Allowing AUDIO Unmute on AUDIO_RUNNING"));
                                SetDecoderForcedMute(FALSE);
                            }
                        }
#endif
                        /* END_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */

                        break;

                    case AUDIO_ERROR:

                        #if defined (CORE_IEX_DBG)
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewAudioStatus","AUDIO_ERROR %d", OSTimeGet()));
                        #endif /* CORE_IEX_DBG */

                    case AUDIO_DESCRAMBLE_FAILED:

                        #if defined (CORE_IEX_DBG)
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewAudioStatus"," AUDIO_DESCRAMBLE_FAILED %d", OSTimeGet()));
                        #endif /* CORE_IEX_DBG */

                        if(audio->audio_state.state == AUDIO_ERROR)
                        {
                            audio_status = CS_ERROR;
                        }
                        else if(audio->audio_state.state == AUDIO_DESCRAMBLE_FAILED)
                        {
                            audio_status = CS_DESCRAMBLE_FAIL;
                        }

                        NotifyAVErrorStatus(audio_module,audio_status);

                    /* Allow Fall through */
                    case AUDIO_STOPPED:

                        #if defined (CORE_IEX_DBG)
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewAudioStatus","AUDIO_STOPPED %d", OSTimeGet()));
                        #endif /* CORE_IEX_DBG */

                        AudioRunning(FALSE, audio_module);
                }

            }

            ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
            if (cons_dev_type == CDT_DECODER)
            {
                /* if the audio decoding parameters have changed */
                if ((audio->audio_state.standard_id == MPEG) &&
                    (change_mask & AUDIO_DECODING_CHANGED)>0)
                {
                    /* inform application of the new audio dedoding parameters */
                    second_payload.audio_config.standard_id                               = MPEG;
                    second_payload.audio_config.parameters.mpeg_status.layer              = audio->audio_state.parameters.mpeg_status.layer;
                    second_payload.audio_config.parameters.mpeg_status.bitrate_index      = audio->audio_state.parameters.mpeg_status.bitrate_index;
                    second_payload.audio_config.parameters.mpeg_status.sampling_frequency = audio->audio_state.parameters.mpeg_status.sampling_frequency;
                    second_payload.audio_config.parameters.mpeg_status.mode               = audio->audio_state.parameters.mpeg_status.mode;
                    second_payload.audio_config.parameters.mpeg_status.emphasis           = audio->audio_state.parameters.mpeg_status.emphasis;

                    notify_application = TRUE;

                }
                else if ((audio->audio_state.standard_id == AC3) &&
                         (change_mask & AUDIO_DECODING_CHANGED)>0)
                {
                    /* inform application of the new audio dedoding parameters */
                    second_payload.audio_config.standard_id                               = AC3;
                    second_payload.audio_config.parameters.ac3_status.sample_rate_code    = audio->audio_state.parameters.ac3_status.sample_rate_code;
                    second_payload.audio_config.parameters.ac3_status.frame_rate_code     = audio->audio_state.parameters.ac3_status.frame_rate_code;
                    second_payload.audio_config.parameters.ac3_status.audio_coding_mode   = audio->audio_state.parameters.ac3_status.audio_coding_mode;
                    second_payload.audio_config.parameters.ac3_status.bit_stream_mode     = audio->audio_state.parameters.ac3_status.bit_stream_mode;

                    notify_application = TRUE;

                }
            }
        }
        else /* the decoders have detected an unsupported type of audio stream - AC-3 */
        {
            /* if we were previously running with an MPEG audio */
            if ((change_mask & AUDIO_CODING_CHANGED)>0)
            {
                /* close down audio
                   this should be done at a higher level,
                   i.e. arrival of a new PMT will diable audio, but for completeness - just in case */
                AudioRunning(FALSE, audio_module);
            }
        }
        status = OK;
    }

    /* Send message to application once the semaphore is free */
    if (notify_application == TRUE)
    {
        OSQEasyPostDlyLoop((void *)&second_payload,
                   (UBYTE)sizeof(second_payload),
                   APP_EV_QUEUE, SVM_TASK, APP_TASK,
                   EV_AUDIO_PARAMETERS,
                   SVM_API_WAIT_TICKS, SVM_API_TRY_TIMES);
    }
    return (status);
}

/***************************************************************************
 Name:          NotifyAVErrorStatus
 Function:      Sends Component Errors to APPLICATION TASK
 Parameters:    Module , Component Error status
 Changes:       none
 Returns:       status
 ***************************************************************************/
STATUS NotifyAVErrorStatus(MODULE *self, COMPONENT_STATUS status)
{
    PL_COMPONENT_STATUS comp_status;
    SERVICE_REF         current_service;
    STATUS              ret_status = OK;
    CONSUMER_DEV_TYPE   cons_dev_type;

    CORE_CONNECTION *pcc = self->pdc->cons.pcc;

    ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device) , &cons_dev_type);
    if (cons_dev_type == CDT_DECODER)
    {
        GetCurrentServiceRef(pcc, &current_service);

    comp_status.service_ref = current_service;
    comp_status.component   = self->type;
    comp_status.status      = status;
    comp_status.xconnection = self->pdc->cons.pcc->xconnection;

    ret_status = OSQEasyPost((void *)&comp_status,
                           sizeof(PL_COMPONENT_STATUS),
                           APP_EV_QUEUE,
                           SVM_TASK,
                           APP_TASK,
                           EV_COMPONENT_STATUS);
    }

    return ret_status;
}

/***************************************************************************
 Name:          ActionAudioFileCompleted
 Function:      Handler routine for HDI_EV_AUDIO_FILE_COMPLETED_XT
 Parameters:    payload HDI_PL_AUDIO_FILE_COMPLETED_XT
 Changes:       none
 Returns:       none
 ***************************************************************************/
/*CQ 1116221: Generation of continous audio beep tone*/
STATUS ActionAudioFileCompleted(void *payload)
{
    HDI_STATUS hdistate;
    PL_AUDIO_FILE_PLAY_STATUS ev_payload;
    STATUS status = OK;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    if (payload != NULL)
    {
        ev_payload.event_qualifier = ((HDI_PL_AUDIO_FILE_COMPLETED_XT *)payload)->event_qualifier;
        if ((f_audio_info.audio_run_flag == TRUE) && (f_audio_info.audio_loop_flag == TRUE))
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioFileCompleted", "format:%d size:%d count:%d qualifier:%d",
                            f_audio_info.format, f_audio_info.size, f_audio_info.count, ((HDI_PL_AUDIO_FILE_COMPLETED_XT *)payload)->event_qualifier));

            if(f_audio_info.qualifier == ((HDI_PL_AUDIO_FILE_COMPLETED_XT *)payload)->event_qualifier)
            {
                hdistate = HDIPlaySoundFileXt(decoder, (AUDIO_TYPE)f_audio_info.format, f_audio_info.data, f_audio_info.size, ev_payload.event_qualifier);
                status = AudioClipConvertHDItoAPIStatus(hdistate);

                if (status != OK)
                {
                    CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionAudioFileCompleted", "hdistate = 0x%X", hdistate));
                    f_audio_info.audio_run_flag = FALSE;
                    ev_payload.file_play_status = AUDIO_FILE_PLAY_COMPLETED;
                    (void)OSQEasyPost((void *)&ev_payload, sizeof(PL_AUDIO_FILE_PLAY_STATUS), APP_EV_QUEUE, \
                            SVM_TASK, APP_TASK, EV_AUDIO_FILE_PLAY_STATUS);
                }
                else
                {
                    if (f_audio_info.count > AUDIO_DATA_LOOP_INFINITE)
                    {
                        f_audio_info.count--;
                        if(f_audio_info.count == 0)
                        {
                            f_audio_info.audio_loop_flag = FALSE;
                        }
                    }
                    ev_payload.file_play_status = AUDIO_FILE_PLAY_IN_PROGRESS;
                    (void) OSQEasyPost((void *)&ev_payload, sizeof(PL_AUDIO_FILE_PLAY_STATUS), APP_EV_QUEUE, \
                            SVM_TASK, APP_TASK, EV_AUDIO_FILE_PLAY_STATUS);
                }
            }
            else
            {
                /* This completed notification is not for the current qualifier; anyways, notify Application */
                CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionAudioFileCompleted", "PLAY COMPLETED - not for the current file"));
                ev_payload.file_play_status = AUDIO_FILE_PLAY_COMPLETED;
                (void)OSQEasyPost((void *)&ev_payload, sizeof(PL_AUDIO_FILE_PLAY_STATUS), APP_EV_QUEUE, \
                        SVM_TASK, APP_TASK, EV_AUDIO_FILE_PLAY_STATUS);
            }
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioFileCompleted", "format:%d size:%d count:%d qualifier:%d",
                            f_audio_info.format, f_audio_info.size, f_audio_info.count, ((HDI_PL_AUDIO_FILE_COMPLETED_XT *)payload)->event_qualifier));
            f_audio_info.audio_run_flag = FALSE;
            /*CQ 786760 */
            ChangeDigitalAudioSource(FALSE);
            ev_payload.file_play_status = AUDIO_FILE_PLAY_COMPLETED;
            (void)OSQEasyPost((void *)&ev_payload, sizeof(PL_AUDIO_FILE_PLAY_STATUS), APP_EV_QUEUE, \
                            SVM_TASK, APP_TASK, EV_AUDIO_FILE_PLAY_STATUS);
        }
    }
    status = OK;
    return (status);
}

/***************************************************************************
 Name:          ActionNewCompositeStd
 Function:      Handler routine for APISet525LineCompStd & APISet625LineCompStd.
 Parameters:    payload SVM_PL_NEW_COMPOSITE_STD
 Changes:       NVM setting of 525 or 625 composite standard
 Returns:       API status.
 ***************************************************************************/

STATUS ActionNewCompositeStd(void *payload)
{

    SVM_PL_NEW_COMPOSITE_STD *new_comp_std;
    STATUS api_status = OK;
    LINE_STANDARD standard_is;
#ifndef IGNORE_LINE_STANDARD_CHECK
    DEF_LINE_STD current_dls;
    VIDEO_STATUS video_status;

    BOOLEAN ok_to_set_525 = FALSE;
    BOOLEAN ok_to_set_625 = FALSE;
    USHORT i;
#endif /* IGNORE_LINE_STANDARD_CHECK */

    new_comp_std = payload;

#ifndef IGNORE_LINE_STANDARD_CHECK
    /* To prevent usage without initialisation */
    video_status.state = VIDEO_ERROR;
    video_status.frame_rate = (FRAME_RATES)0xFF; /* an invalid value */
#endif /* IGNORE_LINE_STANDARD_CHECK */

    standard_is = Is525or625LineStandard(new_comp_std->video_standard);

#ifdef IGNORE_LINE_STANDARD_CHECK
	/*
		Default line standard defined in client.h & same is set to HDISetAllowedLineStandards

		Regarding video standard, for ex, In the videocon project, EPG will set the video standard to NTSC_M if 60hz resolution is chosen
		and EPG will set the video standard to PAL_I if 50hz resolution is chosen. Further, Core will write fdca.video_std to FDCA and also updates its own NVRAM region
	*/

    api_status = (STATUS)HDISetVideoStandard(new_comp_std->video_standard);


	switch(standard_is)
	{
		case IS_525_LINE_STANDARD:
                    if (api_status == OK)
                        api_status = Set525LineCompStd(new_comp_std->video_standard);
			        break;

		case IS_625_LINE_STANDARD:
                    if (api_status == OK)
                        api_status = Set625LineCompStd(new_comp_std->video_standard);
			        break;
		default:
			        break;

	}

#else /* IGNORE_LINE_STANDARD_CHECK */

    for (i=0; i< xc_num_decoders; i++)
    {
        (void) HDIGetVideoStatusXt((DEVICE_NO)i, &video_status);
        if (video_status.state == VIDEO_RUNNING)
            break;
    }

    if (video_status.state == VIDEO_RUNNING)
    {
        switch(video_status.frame_rate)
        {
            case FR_25HZ:
            case FR_50HZ:
            case FR_24:
            case FR_25PHZ:
            case FR_50PHZ:
                ok_to_set_625 = TRUE;
                break;

            case FR_30HZ:
            case FR_60HZ:
            case FR_29_97HZ:
            case FR_59_94HZ:
            case FR_30PHZ:
            case FR_60PHZ:
            case FR_29_97PHZ:
            case FR_59_94PHZ:
            case FR_23_976PHZ:
                ok_to_set_525 = TRUE;
                break;

            default:
                break;

        }
    }
    else if (video_status.state == VIDEO_STOPPED)
    {
        GetDefLineStandard(&current_dls);
        if (current_dls == dls_525_line) ok_to_set_525 = TRUE;
        if (current_dls == dls_625_line) ok_to_set_625 = TRUE;
    }


    switch(new_comp_std->line_standard)
    {
        case(dls_525_line):
            if (standard_is == IS_525_LINE_STANDARD)
            {
                if (ok_to_set_525)
                    api_status = (STATUS)HDISetVideoStandard(new_comp_std->video_standard);

                if (api_status == OK)
                    api_status = Set525LineCompStd(new_comp_std->video_standard);
            }
            else
            {
                api_status = PARAMETER_ERROR;
            }

            break;

        case(dls_625_line):
            if (standard_is == IS_625_LINE_STANDARD)
            {
                if (ok_to_set_625)
                    api_status = (STATUS)HDISetVideoStandard(new_comp_std->video_standard);

                if (api_status == OK)
                    api_status = Set625LineCompStd(new_comp_std->video_standard);
            }
            else
            {
                api_status = PARAMETER_ERROR;
            }
            break;
        default:
            break;
    }
#endif /* IGNORE_LINE_STANDARD_CHECK */

    return(api_status);
}


/***************************************************************************
 Name:          ActionScartPin8Active
 Function:      Handler routine for HDI_EV_VCR_SCART_PIN_8_ACTIVE.
 Parameters:
 Changes:
 Returns:
 ***************************************************************************/

STATUS ActionScartPin8Active(void *payload)
{
    STATUS status = NOT_OK;
    OPERATING_MODES standby;

    payload= payload; /* To prevent PC Lint warning */
    status = GetSTBOpMode(&standby);
    /* only act on this event if in normal mode */
    if ((status == OK) && (standby == NORMAL_MODE))
    {
        /* de assurt pin 8 */
        (void)HDISetScartPin8 (PIN_8_INACTIVE, PIN_8_INACTIVE);

        if(sd_analog_output_capabilities_set == TRUE)
        {
            if(sd_analog_output_capabilities.RF_OUT & AV_BOTH_MODES_SUPPORTED)
            {
                HDISetAVRoutingMode(AV_LOOPTHROUGH_MODE, AV_BOTH_MODES);
            }
            else if(sd_analog_output_capabilities.RF_OUT & AV_SOURCE_MODE_SUPPORTED)
            {
                HDISetAVRoutingMode(AV_LOOPTHROUGH_MODE, AV_SOURCE_MODE);
            }
            else
            {
                HDISetAVRoutingMode(AV_LOOPTHROUGH_MODE, AV_LOOPTHROUGH_MODE);
            }
        }
        else
        {
            /* swith to loop through mode */
            HDISetAVRoutingMode(AV_LOOPTHROUGH_MODE, AV_LOOPTHROUGH_MODE);
        }
    }

    /* no need to return status */
    return(OK);
}

/***************************************************************************
 Name:          ActionScartPin8Inactive
 Function:      Handler routine for HDI_EV_VCR_SCART_PIN_8_INACTIVE.
 Parameters:
 Changes:
 Returns:
 ***************************************************************************/

STATUS ActionScartPin8Inactive(void *payload)
{
    /* setup default */
    STATUS status = NOT_OK;
    OPERATING_MODES standby;

    payload= payload; /* To prevent PC Lint warning */

    status = GetSTBOpMode(&standby);

    /* only act on this event if in normal mode */
    if ((status == OK) && (standby == NORMAL_MODE))
    {
        if(sd_analog_output_capabilities_set == TRUE)
        {
            if(sd_analog_output_capabilities.RF_OUT & AV_BOTH_MODES_SUPPORTED)
            {
                HDISetAVRoutingMode(AV_SOURCE_MODE, AV_BOTH_MODES);
            }
            else if(sd_analog_output_capabilities.RF_OUT & AV_SOURCE_MODE_SUPPORTED)
            {
                HDISetAVRoutingMode(AV_SOURCE_MODE, AV_SOURCE_MODE);
            }
            else
            {
                HDISetAVRoutingMode(AV_SOURCE_MODE, AV_LOOPTHROUGH_MODE);
            }
        }
        else
        {
            /* switch from loop through mode */
            HDISetAVRoutingMode(AV_SOURCE_MODE, AV_SOURCE_MODE);
        }

        /* re assert pin 8 as before */
        (void)HDISetScartPin8 (PIN_8_INACTIVE, current_scart_pin_level);
    }

    /* no need to return status */
    return(OK);
}


/***************************************************************************
 Name:          CORESetAudioLimits
 Function:      Called by drivers to initialise limits of allowed audio output.
 Parameters:    BYTE min_level, BYTE max_level, BOOLEAN balance
 Changes:       audio_max_level, audio_min_level, audio_balance
 Returns:       None.
 ***************************************************************************/

HDI_STATUS CORESetAudioLimits(BYTE min_level, BYTE max_level, BOOLEAN balance)
{
    HDI_STATUS status = OK;

    /* If both max_level and min_level are set to zero then indendent channel control */
    /* cannot be offered */
    if (max_level == 0 && min_level == 0)
    {
        if (balance)
            status = PARAMETER_ERROR;
    }
    else
    {
        if (max_level < 0 || min_level> 0)
            status = PARAMETER_ERROR;
    }
    if (status == OK)
    {
        audio_balance = balance;
        audio_max_level = max_level;
        audio_min_level = min_level;
    }
    else
    {
        audio_balance= FALSE;
        audio_max_level = 0;
        audio_min_level = 0;
    }
    return(status);
}


/***************************************************************************
 Name:          EnquireAudioLimits
 Function:      Enquiry returns maximum and minimum allowed audio and an
                indication of support for independant audio channel level control.
 Parameters:    BYTE *min_level, BYTE *max_level, BOOLEAN *balance
 Changes:
 Returns:       None.
 ***************************************************************************/

void EnquireAudioLimits(BYTE *min_level,BYTE *max_level,BOOLEAN *balance)
{
    *balance = audio_balance;
    *max_level = audio_max_level;
    *min_level = audio_min_level;
}


/*******************************************************************************
 *
 *  Function Name : GetDefaultVolumeLevels
 *  Description   : Function called by APIGetDefaultVolume in apisvm.h
 *
 *  Parameters    : BYTE *left_level, *right_level
 *  Changes       :
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/

STATUS GetDefaultVolumeLevels(BYTE *left_level, BYTE *right_level)
{
    return(GetNvDefaultVolume (left_level, right_level));
}


/*******************************************************************************
 *
 *  Function Name : SetDefaultVolumeLevels
 *  Description   : Function called by APISetDefaultVolume in apisvm.h
 *
 *  Parameters    : BYTE *left_level, *right_level
 *  Changes       :
 *  Returns       : OK, NOT_OK, NVRAM_WRITE_FAIL
 *
 ******************************************************************************/

STATUS SetDefaultVolumeLevels(BYTE left_level,BYTE right_level)
{
    STATUS  status = NOT_OK;

    /* The volume levels will be stored in percentage value in NVRAM */
    status = SetDefaultVolume (left_level, right_level);

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : GetCurrentVolume
 *  Description   : Function called by APIGetVolume in 'apisvm.c' ONLY.
 *
 *  Parameters    : BYTE left_level, BYTE right_level
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS GetCurrentVolume (BYTE *left_level,BYTE *right_level)
{
    /* No semaphore protection required on these current volume globals YET */
    /* There use here and in SetCurrentVolume are the only instances of their use */
    /* outside of initialisation */
    *left_level = current_volume_level_left;
    *right_level = current_volume_level_right;
    return (OK);
}


/*******************************************************************************
 *
 *  Function Name : SetCurrentVolume
 *  Description   : Function called by APISetVolume in 'apisvm.c' ONLY.
 *
 *  Parameters    : BYTE left_level, BYTE right_level
 *  Changes       :
 *  Returns       : OK, NOT_OK, PARAMETER_ERROR
 *
 ******************************************************************************/

STATUS SetCurrentVolume (BYTE left_level,BYTE right_level)
{
    STATUS  status = OK;
    BYTE temp_left_level = 0;
    BYTE temp_right_level = 0;

    if (!audio_balance && (left_level != right_level))
    {
        status = PARAMETER_ERROR;
    }
    else if ((left_level > audio_max_level) || (right_level > audio_max_level))
    {
        status = PARAMETER_ERROR;
    }
    else if ((left_level < audio_min_level) || (right_level < audio_min_level))
    {
        status = PARAMETER_ERROR;
    }

    if(status == OK)
    {
        /* No semaphore protection required on these current volume globals YET */
        /* There use here and in GetCurrentVolume are the only instances of their use */
        /* outside of initialisation */
        current_volume_level_left = left_level;
        current_volume_level_right = right_level;
        temp_left_level = GetComputedAudioVolumeAdjust( left_level, audio_min_level, audio_max_level);
        temp_right_level = GetComputedAudioVolumeAdjust( right_level, audio_min_level, audio_max_level);
        status = (STATUS)HDISetAudioLevels((BYTE)temp_left_level, (BYTE)temp_right_level); /* hdi function */
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : EnquireVideoParameters
 *  Description   :
 *
 *  Parameters    : VIDEO_CONFIG *vc
 *  Changes       :
 *  Returns       : OK, NOT_OK, PARAMETER_ERROR
 ******************************************************************************/

STATUS EnquireVideoParameters (VIDEO_CONFIG *video_config, XCONNECTION xconn)
{
    CORE_CONNECTION *pcc;
    MODULE *video_module;
    STATUS status = NOT_OK;
    XC_DECODER_CONSUMER *dec_cons = NULL;
    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    if ((XCGetCoreConnection(xconn, &pcc) == OK)&&(pcc->pcons != NULL))
    {
        /* Allow this only if xconnection has a decoder associated and
        if it is totally configured */
        if (((pcc->conn_type == XCONNTYPE_LIVE_VIEWING) ||
            (pcc->conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK) ||
            (pcc->conn_type == XCONNTYPE_VOD_PLAYBACK)||
            (pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)||
            (pcc->conn_type == XCONNTYPE_PLAYBACK)) &&
            (pcc->state > XC_PENDING))
        {

            dec_cons = XCGetDecoderConsumer(pcc);

            video_module = dec_cons->modules[CT_VIDEO];
            /*CQ957879 updating video config params is avoided for Radio services to
            avoid displaying aspect ratio icon on synopsis banner*/
            if((video_module->current_es_pid != NOT_PRESENT) && (video_module->running_status == CS_RUNNING))
            {
                video_config->horiz_res         = video_module->extra_module_data.video_data->current_video_config.horiz_res;
                video_config->vert_res          = video_module->extra_module_data.video_data->current_video_config.vert_res;
                video_config->fr                = video_module->extra_module_data.video_data->current_video_config.fr;
                video_config->aspect_ratio      = video_module->extra_module_data.video_data->current_video_config.aspect_ratio;
                video_config->line_std_allowed  = video_module->extra_module_data.video_data->current_video_config.line_std_allowed;
                status = OK;
            }
        }
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : SetAllowedLineStandards
 *  Description   :
 *
 *  Parameters    : BOOLEAN allow_625, BOOLEAN allow_525
 *  Changes       :
 *  Returns       : OK, NOT_OK, PARAMETER_ERROR, NVRAM_WRITE_FAIL
 ******************************************************************************/

STATUS SetAllowedLineStandards (BOOLEAN allow_625, BOOLEAN allow_525)
{
    STATUS status = PARAMETER_ERROR;

    /* return ERROR if both standards are disallowed */
    if( allow_625 == TRUE || allow_525 == TRUE )
    {
        SetLineStandard( allow_625, allow_525 );
        status = (STATUS)HDISetAllowedLineStandards( allow_625, allow_525 );
    }

    return( status ); /* return status either OK, NOT_OK, NVRAM_WRITE_FAIL or PARAMETER_ERROR */
}


/*******************************************************************************
 *
 *  Function Name : SetDisplayType
 *  Description   :
 *
 *  Parameters    : TV_ASPECT_RATIOS display_type
 *  Changes       :
 *  Returns       : OK, NOT_OK, PARAMETER_ERROR, NVRAM_WRITE_FAIL
 *
 *  Modified for CQs :
 *
 *  1) CQ775586 - Bringing back the old core implementation of storing the
 *                aspect ratio in NVRAM to the Aspect ratio refactored code
 *
 ******************************************************************************/
STATUS SetDisplayType (TV_ASPECT_RATIOS display_type)
{
    HDI_STATUS status = OK;
#ifdef AR_BACKWARD_COMPATIBILITY
    VIDEO_STATUS current_video_status;
    SCART_PIN8_LEVELS set_scart_pin_level_to;
    TV_ASPECT_RATIOS set_display_to;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    set_display_to = TV_4_3 ;
    set_scart_pin_level_to = ASPECT_RATIO_4_3;


    switch(display_type)
    {
        case TV_4_3:
            if (IsWideScreenSignalingEnabled() == TRUE)
            {
               DisableWideScreenSignaling(decoder);
            }
            break;

        case TV_16_9:
            if (IsWideScreenSignalingEnabled() == TRUE)
            {
               DisableWideScreenSignaling(decoder);
            }
            set_display_to = TV_16_9;
            set_scart_pin_level_to = ASPECT_RATIO_16_9;
            break;

        case TV_ALL_RATIOS:
            EnableWideScreenSignaling(decoder);
            HDIGetVideoStatusXt((DEVICE_NO)decoder, &current_video_status);
            if (current_video_status.state == VIDEO_RUNNING)
            {
                if (current_video_status.pel_aspect_ratio == AR16_9)
                {
                    set_display_to  = TV_16_9 ;
                    set_scart_pin_level_to = ASPECT_RATIO_16_9;
                }
            }
#ifdef CDI
            set_display_to = TV_ALL_RATIOS;
#endif
            break;

            default:
            status = PARAMETER_ERROR;
            break;
    }
    if (status != PARAMETER_ERROR)
    {
#endif /* AR_BACKWARD_COMPATIBILITY */
        /* CQ775586 - Storing the aspect ratio values in NVRAM on both
           pre aspect ratio refactored and post aspect ratio refactored code */
        status = SetNvDisplayType(display_type);
#ifdef AR_BACKWARD_COMPATIBILITY
        status = HDISetTVAspectRatioXt(decoder, set_display_to);
        /* dis-regard return status from HDISetScartPin8() */
        HDISetScartPin8(PIN_8_INACTIVE, current_scart_pin_level = set_scart_pin_level_to);
    }
#endif  /* AR_BACKWARD_COMPATIBILITY */

    return (status); /* return status either OK, NOT_OK, PARAMETER_ERROR, NVRAM_WRITE_FAIL */
}

/*******************************************************************************
 *
 *  Function Name : SetMuteStatus
 *  Description   : Function called by APISetMuteStatus in 'apisvm.c' ONLY.
 *
 *  Parameters    : BOOLEAN mute - TRUE audio muted, FALSE audio not muted
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS SetMuteStatus (BOOLEAN mute)
{
    STATUS status = OK;
    /* BEGIN_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */
    /* PURPOSE: For SWESP, Mute AUDIO until FRAME_PRESENTED to avoid audio glitch */
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_SWESP_FIX)
    BOOLEAN curr_mute_status = (mute_status || f_decoder_forced_mute);
    BOOLEAN new_mute_status = FALSE;
#endif
    /* END_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */

    mute_status = mute; /* local copy of mute status */

    /* BEGIN_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */
    /* PURPOSE: For SWESP, Mute AUDIO until FRAME_PRESENTED to avoid audio glitch */
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_SWESP_FIX)
    /* When SWESP enabled, SERVMON could internally request decoder mute by
       setting 'f_decoder_forced_mute' during channel change until decoder
       is in good state. So we UNMUTE (overall mute status FALSE) only if
       both App 'mute_status' and 'f_decoder_forced_mute' are FALSE. */
    new_mute_status = (mute_status || f_decoder_forced_mute);
    if (new_mute_status != curr_mute_status)
#endif
    /* END_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */
    {
        status = (STATUS)HDISetAudioMute(mute);
    }

    return( status );
}

/* BEGIN_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */
/* PURPOSE: For SWESP, Mute AUDIO until FRAME_PRESENTED to avoid audio glitch */
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_SWESP_FIX)
/*******************************************************************************
 *
 *  Function Name : SetDecoderForcedMute
 *  Description   : Function called internally by SERVMON to force mute AUDIO
 *                  output until decoder is in good state.
 *
 *  Parameters    : BOOLEAN decoder_forced_mute -
                        TRUE audio mute forced by DECODER,
                        FALSE audio unmute allowed by DECODER
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void SetDecoderForcedMute(BOOLEAN decoder_forced_mute)
{
    BOOLEAN curr_mute_status = (mute_status || f_decoder_forced_mute);
    BOOLEAN new_mute_status = FALSE;

    f_decoder_forced_mute = decoder_forced_mute;

    new_mute_status = (mute_status || f_decoder_forced_mute);
    if (new_mute_status != curr_mute_status)
    {
        STATUS status = (STATUS)HDISetAudioMute(new_mute_status);
        if (OK != status)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                              "SetDecoderForcedMute","HDISetAudioMute() FAILED"));
        }
    }
}
#endif /* FEATURE_DAI_SDK_SWESP || IRIS_LIVE_SWESP_FIX */
/* END_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */

/*******************************************************************************
 *
 *  Function Name : GetMuteStatus
 *  Description   : Function called by APIGetMuteStatus in 'apisvm.c' ONLY.
 *
 *  Parameters    : BOOLEAN mute - TRUE audio muted, FALSE audio not muted
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS GetMuteStatus (BOOLEAN *mute)
{
    *mute = mute_status;
    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : SetDigitalMuteStatus
 *  Description   : Function called by APISetDigitalMuteStatus in 'apisvm.c' ONLY.
 *
 *  Parameters    : BOOLEAN digital_mute - TRUE audio muted, FALSE audio not muted
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS SetDigitalMuteStatus (BOOLEAN digital_mute)
{
    STATUS status = OK;
    if (digital_mute_status != digital_mute)
    {
       digital_mute_status = digital_mute; /* local copy of digital mute status */
       status = (STATUS)HDISetDigitalAudioMute(digital_mute);
    }
    return( status );
}


/*******************************************************************************
 *
 *  Function Name : GetDigitalMuteStatus
 *  Description   : Function called by APIGetDigitalMuteStatus in 'apisvm.c' ONLY.
 *
 *  Parameters    : BOOLEAN *digital_mute - TRUE audio muted, FALSE audio not muted
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS GetDigitalMuteStatus (BOOLEAN *digital_mute)
{
    *digital_mute = digital_mute_status;
    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : GetAudioRouting
 *  Description   :
 *
 *  Parameters    : *ar
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS GetAudioRouting (AUDIO_ROUTING *ar)
{
    *ar = audio_route;
    return (OK);
}


/*******************************************************************************
 *
 *  Function Name : SetAudioRouting
 *  Description   :
 *
 *  Parameters    : ar
 *  Changes       :
 *  Returns       : OK, NOT_OK, PARAMETER_ERROR, FEATURE_NOT_SUPPORTED,
 *                  HARDWARE_RESTRICTION
 *
 ******************************************************************************/

STATUS SetAudioRouting (AUDIO_ROUTING ar)
{

    audio_route = ar;
    return ((STATUS)HDISetAudioRouting(ar));
}


/*******************************************************************************
 *
 *  Function Name : CallBleep
 *  Description   :
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : OK, NOT_OK, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/

STATUS CallBleep(UBYTE duration)
{
    return((STATUS)HDIGenerateTone(duration));
}


/*******************************************************************************
 *
 *  Function Name : EnquirySTBIdentity
 *  Description   : Returns STB Identity information in struct pointed to by
 *                  identity parameter. Called by APIEnquirySTBIdentity only.
 *
 *  Parameters    : STB_IDENTITY *identity
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS EnquirySTBIdentity(STB_IDENTITY *identity)
{
    RX_IDENT rx_identity;
    ULONG serial_number;
    /* USHORT ca_version_number; */
    ULONG release_no;

    /* Currently we are not getting this, so to prevent using the variable
     * without initialising the value, below code is added */
    rx_identity.driver_version = 0xFF;

    GetIrdIdentification(&rx_identity);
    GetIrdCaNumber(&serial_number);
    GetStbReleaseNo(&release_no);
    /* GetCAVersion( &ca_version_number ); */

    identity->manufacturer_id = rx_identity.manufacturer_id;
    identity->model_id = rx_identity.model_id;
    identity->hardware_id = rx_identity.hardware_id;
/*  identity->receiver_software_version = ??? */
    identity->core_version = rx_identity.ird_core_version;
    identity->driver_version = rx_identity.driver_version;
    /* identity->ca_version = ca_version_number; */
    identity->serial_no = serial_number;
    identity->release_no = release_no;

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : EnquirySTBIdentityEx
 *  Description   : Returns STB Identity information in struct pointed to by
 *                  identity parameter. Called by APIEnquireSTBIdentityEx only.
 *
 *  Parameters    : STB_IDENTITY_EX *identity_ex
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS EnquirySTBIdentityEx(STB_IDENTITY_EX *identity_ex)
{
    RX_IDENT rx_identity;
    FLASH_HEADER_EX flash_header_ex;
    ULONG serial_number = 0;
#if defined(SERIAL_NUMBER_FROM_SERIAL_PARTITION)
    UBYTE serialnumArray[SERIAL_NUMBER_STRING_SIZE] = {0};
	USHORT arr_index = 0;
#endif
    /* USHORT ca_version_number; */
    ULONG release_no = 0;
    UBYTE model_id_bl2 = 0;

    /* Currently we are not getting this, so to prevent using the variable
     * without initialising the value, below code is added */
    rx_identity.driver_version = 0xFF;

    GetIrdIdentification(&rx_identity);
    GetFlashHeaderData(&flash_header_ex);
    GetIrdCaNumber(&serial_number);
#if defined(SERIAL_NUMBER_FROM_SERIAL_PARTITION)
    GetSerialNumberArray(serialnumArray);
#endif
    GetStbReleaseNo(&release_no);
    /* GetCAVersion( &ca_version_number ); */

    identity_ex->identity.manufacturer_id = rx_identity.manufacturer_id;
    identity_ex->identity.model_id = rx_identity.model_id;
    identity_ex->identity.hardware_id = rx_identity.hardware_id;
    /*  identity->receiver_software_version = ??? */
    identity_ex->identity.core_version = rx_identity.ird_core_version;
    identity_ex->identity.driver_version = rx_identity.driver_version;
    /* identity->ca_version = ca_version_number; */
    identity_ex->identity.serial_no = serial_number;
#if defined(SERIAL_NUMBER_FROM_SERIAL_PARTITION)
    for ( arr_index=0; arr_index<SERIAL_NUMBER_STRING_SIZE; arr_index++)
    {
       identity_ex->serial_number[arr_index]= serialnumArray[arr_index] ;
    }
#endif
    identity_ex->identity.release_no = release_no;

    identity_ex->is_valid_bl2 = flash_header_ex.is_valid_bl2;
    identity_ex->software_version_id_bl2 = flash_header_ex.software_version_id_bl2;

    /* ULive01256899 - CLONE of 1255423: Display Model ID of BL2 on EPG diagnostics screen*/
    GetBL2ModelId(&model_id_bl2);
    identity_ex->model_id_BL2 = model_id_bl2;

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : EnquireDriverVersion
 *  Description   : Returns driver version string as set with CORESetDriverInfo
 *                  function
 *
 *  Parameters    : UBYTE **driver_version
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS EnquireDriverVersion(const UBYTE **driver_version_str)
{
    *driver_version_str = driver_version;
    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : ScartSetVideoFormat
 *  Description   : store and set the Scart Video Format so that they can be
 *                  restored at power up.
 *
 *  Parameters    : vcr_video_format,tv_video_format
 *  Changes       : NVRam
 *  Returns       : Status of HDI call.
 *
 ******************************************************************************/

STATUS ScartSetVideoFormat (SCART_VIDEO_FORMATS vcr_video_format, SCART_VIDEO_FORMATS tv_video_format)
{
    STATUS status;

    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]ScartSetVideoFormat", "vcr_video_format %d, tv_video_format %d", vcr_video_format, tv_video_format));

    /* tell the drivers */
    status = (STATUS)HDISetScartVideoFormat(vcr_video_format,tv_video_format);

    /* if all is well store in NVRam */
    if (status == OK)
    {
        status = SetNvScartVideoFormat (vcr_video_format, tv_video_format);
    }

    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]ScartSetVideoFormat", "vcr_video_format %d, tv_video_format %d, return status=%d", vcr_video_format, tv_video_format, status));

    return(status);
}


/******************************************************************************
*******************************************************************************
*                                                                             *
* V I D E O   D E C O D I N G   A N D   C O N T R O L                         *
*                                                                             *
******************************************************************************/

/* NVM_LINE_STANDARD:
    this is a bit field with the following definition:

    bit 0 (lsb ) Default Line Standard - 0 = 625 line
                                         1 = 525 line

    bit 1 - allow_626                    0 = not allowed
                                         1 = allowed

    bit 2 - allow_525                    0 = not allowed
                                         1 = allowed
*/

/*******************************************************************************
 *
 *  Function Name : SetLineStandard
 *  Description   : Update the line standard bitmask in cache
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static STATUS SetLineStandard( BOOLEAN allow_625, BOOLEAN allow_525 )
{
    STATUS status = NOT_OK;
    UBYTE mask;

    if (GetAllowedLineStandards(&mask) == OK)
    {
        if( allow_625 == TRUE )
        {
            mask = mask | 0x02; /* 0000 0010 - set bit 1 */
        }
        else
        {
            mask = mask & 0xfd; /* 1111 1101 - clear bit 1 */
        }

        if( allow_525 == TRUE )
        {
            mask = mask | 0x04; /* 0000 0100 - set bit 2 */
        }
        else
        {
            mask = mask & 0xfb; /* 1111 1011 - clear bit 2 */
        }

        status = UpdateAllowedLineStandards(&mask); /* write mask back */
    }

    return( status ); /* return status is either OK, NOT_OK or NVRAM_WRITE_FAIL */
}

/*******************************************************************************
 *
 *  Function Name : GetLineStandard
 *  Description   : Read the cached (from ENGINE NVRAM) line standard bitmask
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetLineStandard( BOOLEAN *allowed_625, BOOLEAN *allowed_525 )
{
    STATUS status;
    UBYTE mask;

    if ((status = GetAllowedLineStandards(&mask)) == OK)
    {
        if( (mask & 0x02) == 0x02 ) /* is bit 1 set? */
        {
            *allowed_625 = TRUE;
        }
        else
        {
            *allowed_625 = FALSE;
        }

        if( (mask & 0x04) == 0x04 ) /* is bit 2 set? */
        {
            *allowed_525 = TRUE;
        }
        else
        {
            *allowed_525 = FALSE;
        }
    }
    return status ;
}

/*******************************************************************************
 *
 *  Function Name : GetNvLineStandard
 *  Description   : Read the line standard bitmask from CORE NVRAM
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetNvLineStandard( BOOLEAN *allowed_625, BOOLEAN *allowed_525 )
{
    STATUS status;
    UBYTE mask;

    if ((status = GetNvAllowedLineStandards(&mask)) == OK)
    {
        if( (mask & 0x02) == 0x02 ) /* is bit 2 set? */
        {
            *allowed_625 = TRUE;
        }
        else
        {
            *allowed_625 = FALSE;
        }

        if( (mask & 0x04) == 0x04 ) /* is bit 3 set? */
        {
            *allowed_525 = TRUE;
        }
        else
        {
            *allowed_525 = FALSE;
        }
    }
    return status ;
}


/*******************************************************************************
 *
 *  Function Name : SetDefLineStandard
 *  Description   : sets the default line standard. It is possible that the
 *                  application can set the default standard and then un-allow
 *                  it afterwards. It is upto the application to ensure that this
 *                  doesn't occur.
 *              NB: see bit mask description for bit field layout
 *
 *  Parameters    : DEF_LINE_STD def_standard
 *  Changes       :
 *  Returns       : OK, NOT_OK, NVRAM_WRITE_FAIL
 *
 ******************************************************************************/

STATUS SetDefLineStandard( DEF_LINE_STD def_standard )
{
    STATUS status;
    UBYTE mask;

    status = GetAllowedLineStandards(&mask);

    if( def_standard == dls_525_line ) /* if we're changing to 525 line */
    {
        mask = mask | 0x01;            /* set the bottom bit in the mask */
    }
    else
    {
        mask = mask & 0xfe;            /* otherwise clear the bottom bit */
    }

    status |= UpdateAllowedLineStandards(&mask); /* write mask back */

    return( status );
}


/*******************************************************************************
 *
 *  Function Name : GetNvDefLineStandard
 *  Description   : Read the default line standard from CORE NVRAM
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/

STATUS GetNvDefLineStandard( DEF_LINE_STD *def_standard )
{
    STATUS status;
    UBYTE mask;

    status = GetNvAllowedLineStandards(&mask);

    if( (mask &0x01) == 0x01 ) /* is bit 0 set? */
    {
        *def_standard = dls_525_line;
    }
    else
    {
        *def_standard = dls_625_line;
    }
    return status ;
}

/*******************************************************************************
 *
 *  Function Name : GetDefLineStandard
 *  Description   : Read the cached (from ENGINE NVRAM) line standard
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/

STATUS GetDefLineStandard( DEF_LINE_STD *def_standard )
{
    STATUS status;
    UBYTE mask;

    status = GetAllowedLineStandards(&mask);

    if( (mask &0x01) == 0x01 ) /* is bit 0 set? */
    {
        *def_standard = dls_525_line;
    }
    else
    {
        *def_standard = dls_625_line;
    }
    return status ;
}

/*****************************************************************************
*
* Function Name : APIEnableTimeCodeEvent
* Description   : Enables video frame timecode events
*
* Arguments     : IN : bEnable - Boolean flag that indicates whether to enable
*                                video frame timecode events. This should be set
*                                to TRUE to enable time code events or FALSE
*                                otherwise.
*
* Modifies      : f_frameTimeCodeEvCount
* Returns       : OK if successful
*                 INVALID_PARAMETER if parameter is wrong
*                 ERROR otherwise
*
*****************************************************************************/
STATUS APIEnableTimeCodeEvent(BOOLEAN bEnable)
{
    STATUS status = OK;
    HDI_STATUS hdistatus;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnableTimeCodeEvent", "Called by task %03lu", CORE_GET_TASK_ID));

    if ((bEnable == TRUE) || (bEnable == FALSE))
    {
        bTimeCodeEventEnabled = bEnable;
        bAppEventRead = bEnable;
        hdistatus = HDIEnableFrameTick(bEnable);

        if (hdistatus != OK)
        {
            status = ERROR;
        }
    }
    else
    {
        status = INVALID_PARAMETER;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnableTimeCodeEvent", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : COREVideoFrameTick
 *  Description   : Called by video driver each time a video frame period has
 *                  elapsed if enabled with HDIEnableFrameTick.
 *
 *  Parameters    : None
 *  Modifies      : None
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/

HDI_STATUS COREVideoFrameTick(void)
{
    /* nothing is currently implemented with this function - yet */
    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : CORESetPnPAudioPitchInfo
 *  Description   : Called by the driver to inform the auido pitch info
 *
 *  Parameters    : ULONG pitch - pitch info
 *                  DEVICE_NO dev_no - Sound device number
 *
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
HDI_STATUS CORESetPnPAudioPitchInfo(DEVICE_NO dev_no,ULONG pitch)
{
    PL_SOUND_PITCH_INFO pl_pitchinfo={0};
    HDI_STATUS hdi_status = NOT_OK;

    pl_pitchinfo.device_num = dev_no;
    pl_pitchinfo.pitch = pitch;
    if(OK == OSQEasyPost(&pl_pitchinfo, sizeof(PL_SOUND_PITCH_INFO), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_SOUND_PITCH_INFO))
    {
        hdi_status = OK;
    }
    return hdi_status;
}

/*******************************************************************************
 *
 *  Function Name : CORESetTimeCode
 *  Description   : Called by video driver as each video frame is
 *                  displayed if enabled with HDIEnableFrameTick.
 *
 *  Parameters    : ULONG time_code - the time code of the current video
 *  Modifies      : f_FrameTimeCode, f_frameTimeCodeEvCount
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
HDI_STATUS CORESetTimeCode(ULONG time_code)
{
    PL_VIDEO_FRAME_TICK payload_timecode;
    STATUS status = ERROR;

    OSEnterCritical();

    f_FrameTimeCode = time_code;
    payload_timecode.timecode = time_code;
    status = OSQEasyPost(&payload_timecode, sizeof(PL_VIDEO_FRAME_TICK), APP_EV_QUEUE, SVM_TASK, APP_TASK, EV_VIDEO_FRAME_TICK);


    OSExitCritical();

    if(OK == status)
    {
        XTREAM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORESetTimeCode", "EV_VIDEO_FRAME_TICK posted successfully"));
    }

    return status;
}

/*****************************************************************************
*
* Function Name : APIGetTimeCode
* Description   : Called by Application to read the latest timecode value.
*
* Arguments     : ULONG *timecode
* Modifies      : f_frameTickEvCount
* Returns       : OK
*                 ERROR
*                 EVENT_NOT_ENABLED
*
*****************************************************************************/
STATUS APIGetTimeCode(ULONG *timecode)
{
    STATUS status = ERROR;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetTimeCode", "Called by task %03lu", CORE_GET_TASK_ID));

    if (bTimeCodeEventEnabled)
    {
        if(!bAppEventRead)
        {

            OSEnterCritical();

            *timecode = f_FrameTimeCode;
            bAppEventRead = TRUE;

            status = OK;

            OSExitCritical();
        }
    }
    else
    {
        status = EVENT_NOT_ENABLED;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetTimeCode", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

#if 0
static ULONG unpackTimecode(ULONG time_code)
{
    ULONG  rawTimeCode;
    USHORT frameNumber = 0;
    USHORT seconds = 0;
    USHORT minutes = 0;
    USHORT hours = 0;
    USHORT dropFrame = 0;

    if ((time_code & 0x00000001) != 0)
    {
        frameNumber += 1;
    }
    if ((time_code & 0x00000002) != 0)
    {
        frameNumber += 2;
    }
    if ((time_code & 0x00000004) != 0)
    {
        frameNumber += 4;
    }
    if ((time_code & 0x00000008) != 0)
    {
        frameNumber += 8;
    }
    if ((time_code & 0x00000010) != 0)
    {
        frameNumber += 16;
    }
    if ((time_code & 0x00000020) != 0)
    {
        frameNumber += 32;
    }

    if ((time_code & 0x00000040) != 0)
    {
        seconds += 1;
    }
    if ((time_code & 0x00000080) != 0)
    {
        seconds += 2;
    }
    if ((time_code & 0x00000100) != 0)
    {
        seconds += 4;
    }
    if ((time_code & 0x00000200) != 0)
    {
        seconds += 8;
    }
    if ((time_code & 0x00000400) != 0)
    {
        seconds += 16;
    }
    if ((time_code & 0x00000800) != 0)
    {
        seconds += 32;
    }

    if ((time_code & 0x00002000) != 0)
    {
        minutes += 1;
    }
    if ((time_code & 0x00004000) != 0)
    {
        minutes += 2;
    }
    if ((time_code & 0x00008000) != 0)
    {
        minutes += 4;
    }
    if ((time_code & 0x00010000) != 0)
    {
        minutes += 8;
    }
    if ((time_code & 0x00020000) != 0)
    {
        minutes += 16;
    }
    if ((time_code & 0x00040000) != 0)
    {
        minutes += 32;
    }

    if ((time_code & 0x00080000) != 0)
    {
        hours += 1;
    }
    if ((time_code & 0x00100000) != 0)
    {
        hours += 2;
    }
    if ((time_code & 0x00200000) != 0)
    {
        hours += 4;
    }
    if ((time_code & 0x00400000) != 0)
    {
        hours += 8;
    }
    if ((time_code & 0x00800000) != 0)
    {
        hours += 16;
    }

    if ((time_code & 0x01000000) != 0)
    {
        dropFrame = 1;
    }

    rawTimeCode = (frameNumber + 30 * seconds + 1800 * minutes + 108000 * hours);

    return rawTimeCode;
}
#endif /* 0 */

/*******************************************************************************
 *
 *  Function Name : CORESetDriverInfo
 *  Description   : This function is optionally called in the driver code to
 *                  inform the CORE of the driver version
 *
 *  Parameters    : num_args contains the number of parameter arguments in the
 *                  calling argument list NOT including the num_args parameter.
 *                  version_str contains a null-terminated character string NOT
 *                  exceeding 19(+1 termination byte) characters in length
 *  Changes       : global copies of the supported arguments for extraction
 *                  over the API
 *  Returns       : OK, PARAMETER_ERROR
 *
 ******************************************************************************/

HDI_STATUS CORESetDriverInfo (const USHORT num_args, const UBYTE *version_str, ...)
{
    HDI_STATUS status = OK;
    va_list argptr;

    va_start(argptr, version_str);

    if (num_args)
    {
        if ( strlen((char *)version_str) >= MAX_LEN_DRIVER_VERSION_STRING )
        {
            status = PARAMETER_ERROR;
        }
        else
        {
            /* strcpy((char *)driver_version, (char *)version_str); */
            driver_version = version_str;
        }

/* here follows suggested way of extracting additional function arguments -
            if (num_args > 1)
            {
                replace new_arg with a meaningful identifier name and ARG_TYPE with its data type i.e. USHORT, ULONG etc.
                declare globally if it is to be visible by an API enquiry function
                ARG_TYPE new_arg;

                new_arg = va_arg(argptr, ARG_TYPE);

                if (num_args > 2)
                {
                    and so on ...
                }
            }
*/
        }
    else
    {
        status = PARAMETER_ERROR;
    }

    va_end(argptr);

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : RefHDIGetVideoStatus
 *  Description   : Function to map CASM CORE_HDIGetVideoStatus in
 *                    HDIGetVideoStatusXt. Like in many other places, although the
 *                    HDI was designed to work with more than one decoder, we
 *                    are using a fixed identifier. Will be sorted out in the
 *                    future.
 *
 *  Parameters    : VIDEO_STATUS *v_status_p
 *  Changes       : None.
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
HDI_STATUS RefHDIGetVideoStatus(VIDEO_STATUS *v_status_p)
{
    DEVICE_NO decoder;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    decoder=GetDefaultContextDecoder();

    return(HDIGetVideoStatusXt(decoder, v_status_p));
}

/*******************************************************************************
 *
 *  Function Name : CORESetDigitalAudioDelayLimit()
 *
 *  Description   : Set the maximum audio delay. This will called from HDI after initialisation.
 *
 *  Parameters    :
 *     max_audio_delay- Maximum Delay in millisecond, 0 means driver does not support audio
 *                  delay.
 *
 *  Returns       :
 *  OK - On success.
 *
 ******************************************************************************/

HDI_STATUS CORESetDigitalAudioDelayLimit(DIGITAL_AUDIO_OUTPUT output,USHORT max_delay)
{

#ifdef HDTV
    /* Set the maximum delay */
    HDTVSetMaxDigitalAudioDelay((DIGITAL_AUDIO_OUTPUT_TYPE)output,max_delay);
#endif

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CORESetIEC958AudioDelayLimit()
 *
 *  Description   : Set the maximum audio delay. This will called from HDI after initialisation.
 *
 *  Parameters    :
 *     max_audio_delay- Maximum Delay in millisecond, 0 means driver does not support audio
 *                  delay.
 *
 *  Returns       :
 *  OK - On success.
 *
 ******************************************************************************/
HDI_STATUS CORESetIEC958AudioDelayLimit(USHORT max_delay)
{

#ifdef HDTV
    /* Set the maximum delay */
    HDTVSetMaxAudioDelay(max_delay);
#endif

    return OK;
}

/***************************************************************************
Function Name  : CORE_SetScreenDimension
Description    : Used to set the current screen width and height.
Pre            : Parameter value should not be '0' (ZERO).
Post           :
Parameters     :
    (IN) : new_width - New value for screen width.
    (IN) : new_height - New value for screen height.

Global Effects : Sets screen_width and screen_height to new value.
Returns        :
    OK - If the new values is set.
    NOT_OK - If any of the parameter is '0' (zero).
****************************************************************************/
STATUS CORE_SetScreenDimension(USHORT new_width, USHORT new_height)
{
    /* Check parameters */
    if ( (new_width == 0) ||
         (new_height == 0) )
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_SetScreenDimension","ERROR: got invalid screen width: %d or screen height: %d",
                        new_width, new_height));
        return (NOT_OK);
    }

    /* Set the current screen dimensions */
    osd_screen_width = new_width;
    osd_screen_height = new_height;

    /* Set subtitle resolution */
    SetSubtitleResolution(osd_screen_width, osd_screen_height);

    return (OK);
}

/***************************************************************************
Function Name  : CORE_GetScreenDimension
Description    : Used to get the current screen width and height.
Pre            : None of the Parameters should be NULL.
Post           :
Parameters     :
    (OUT) : *current_width - Current value for screen width.
    (OUT) : *current_height - Current value for screen height.

Global Effects : None.
Returns        :
    OK - If the current values were set to parameter.
    NOT_OK - If the parameter were NULL.
****************************************************************************/
STATUS CORE_GetScreenDimension(USHORT *current_width, USHORT *current_height)
{
    BOOLEAN allowed_625 = FALSE;
    BOOLEAN allowed_525 = FALSE;
    STATUS status = NOT_OK;

    /* Check the parameter pointers */
    if ( (current_width == NULL) ||
         (current_height == NULL) )
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_GetScreenDimension","ERROR: Invalid or NULL parameter"));
        return (NOT_OK);
    }

    if((osd_screen_width != 0) && (osd_screen_height != 0))
    {
        /* return the current screen dimensions */
        *current_width = osd_screen_width;
        *current_height = osd_screen_height;
    }
    else
    {
        status = GetLineStandard(&allowed_625,&allowed_525);

        if(status == OK)
        {
            if(allowed_625 == TRUE)
            {
                *current_width = SD_PAL_OSD_SCREEN_WIDTH ;
                *current_height = SD_PAL_OSD_SCREEN_HEIGHT;

            }
            else if(allowed_525 == TRUE)
            {
                *current_width = SD_NTSC_OSD_SCREEN_WIDTH;
                *current_height = SD_NTSC_OSD_SCREEN_HEIGHT;
            }
        }
    }

    return status;
}

/******************************************************************************
 *
 *
 *  Function Name : IsResolutionHD
 *  Description   : Returns TRUE if HD resolution else returns FALSE
 *
 *  Parameters    : IN: resolution
 *  Changes       :
 *  Returns       : TRUE, FALSE
 *

******************************************************************************/
BOOLEAN IsResolutionHD( DISPLAY_RESOLUTION resolution )
{
    BOOLEAN IsResHD;

    switch(resolution)
    {

        case DR_1280X720P:
        case DR_1920X1080I:
        case DR_1920X1080P:
        case DR_3840X2160P:
            IsResHD = TRUE;
            break;

        case DR_640X480P:
        case DR_720X480I:
        case DR_720X480P:
        case DR_720X576I:
        case DR_720X576P:
        default:
            IsResHD = FALSE;
            break;

    }
    return IsResHD;
}


/*******************************************************************************
 *
 *  Function Name : ActionAnalogCopyProtection
 *  Description   :
 *
 *  Parameters    :
 *
 *
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
STATUS ActionAnalogCopyProtection(void *payload)
{
    SVM_PL_ANALOG_COPY_PROTECTION *pl_anti_Taping = (SVM_PL_ANALOG_COPY_PROTECTION *)payload;
    STATUS status = NOT_OK;

    status = ReApplyCopyProtection(pl_anti_Taping->mv_operation,
            pl_anti_Taping->decoder,
            pl_anti_Taping->port,
            pl_anti_Taping->resolution,
            pl_anti_Taping->port_enable);

    MACROVISION_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionAnalogCopyProtection", "MV_DBG - mv_operation %d, decoder %d, port %d, resolution %d, port status %d",
                        pl_anti_Taping->mv_operation,
                        pl_anti_Taping->decoder,
                        pl_anti_Taping->port,
                        pl_anti_Taping->resolution,
                        pl_anti_Taping->port_enable));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : ReApplyCopyProtection
 *  Description   :
 *
 *  Parameters    :
 *
 *
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/

static HDI_STATUS ReApplyCopyProtection ( COPY_PROTECTION operation, DEVICE_NO decoder, AV_PORT port, DISPLAY_RESOLUTION new_resolution, BOOLEAN port_enabled )
{

HDI_STATUS status = NOT_OK;
BOOLEAN     b_anti_taping;

#ifdef HDTV

    VIDEO_MODE mode = { DR_PASS_THROUGH, RF_PASS_THROUGH } ;
    BOOLEAN process_resolution_changed = FALSE;

#endif

    b_anti_taping = GetMVAntiTapingData();

    switch(operation)
    {
        /* this case should not have break, it must handle SD and YpbPr ports*/
        case HANDLE_COPY_PROTECTION_STATUS:
        {
            status = PreventTapingXt(decoder, SD, b_anti_taping);

#ifdef HDTV
            if (HDTVQryPortAvailable(YPrPb))
            {
                if ((HDTVGetPortEnabled(YPrPb, &port_enabled) == OK) && (port_enabled == TRUE))
                {
                    /* Get the component resolution information */
                    if(HDTVGetResolution(decoder, YPrPb, &mode) == OK)
                    {
                        process_resolution_changed = TRUE;
                    }
                }
            }
            if(process_resolution_changed)
            {
                new_resolution = mode.resolution;
                port = YPrPb;
            }
            else
            {
                break;
            }
        }

        /*lint -fallthrough*/
        case HANDLE_RESOLUTION_CHANGED:
        {
            if(b_anti_taping == TRUE)
            {
                /* based on resolution enable MV update the variable */
                /*if resolution is SD and MV not enabled*/
                if(!IsResolutionHD(new_resolution) && (mv_enabled_in_component_port == FALSE))
                {
                    status = PreventTapingXt(decoder, port, TRUE);
                    MACROVISION_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReApplyCopyProtection", "MV_DBG - SD res,device_no:%d, avport:%d, taping_prevented:%d", decoder, port, TRUE ));

                    if (status == OK)
                    {
                        mv_enabled_in_component_port = TRUE;
                    }
                }
                else if(IsResolutionHD( new_resolution) && (mv_enabled_in_component_port == TRUE))
                {
                    status = PreventTapingXt(decoder, port, FALSE);
                    MACROVISION_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReApplyCopyProtection", "MV_DBG - HD res,device_no:%d, avport:%d, taping_prevented:%d", decoder, port, FALSE ));

                    if (status == OK)
                    {
                        mv_enabled_in_component_port = FALSE;
                    }
                }
            }
            else
            {
                /* Disable MV */
                if(mv_enabled_in_component_port == TRUE)
                {
                    status = PreventTapingXt(decoder, port, b_anti_taping);
                    MACROVISION_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReApplyCopyProtection", "MV_DBG - device_no:%d, avport:%d, taping_prevented:%d", decoder, port, b_anti_taping ));
                    if (status == OK)
                    {
                        mv_enabled_in_component_port = FALSE;
                    }
                }
             }
        }
        break;

        case HANDLE_PORT_STATUS:
        {
            ANTI_TAPING_PARAMS anti_taping_params;

            if(port_enabled == TRUE)
            {
                status = ReadMacrovisionDatafromNvram(&anti_taping_params);

                if (status == OK )
                {
                    status = PreventTapingXt(decoder, port, FALSE);
                    status = ConfigureAntiTapingParams(decoder, port, anti_taping_params);
                }
            }
            else
            {
                mv_enabled_in_component_port = FALSE;
            }
#endif /* HDTV */
        }
        break;
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : ConfigureAntiTapingParams
 *  Description   : Enables or disables analogue copy protection
 *
 *  Parameters    : xconnection - used to get decoder to apply value to
 *                  taping_prevented - TRUE to enable anti_taping
 *
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
static STATUS ConfigureAntiTapingParams(DEVICE_NO decoder_id, AV_PORT port, ANTI_TAPING_PARAMS anti_taping_params)
{
    STATUS  status = NOT_OK;
#ifdef HDTV
    BOOLEAN port_enabled=FALSE;
#endif

#ifdef HDTV
    if(((port == SD) || (port == YPrPb))&&
       (HDTVQryPortAvailable(port)== TRUE) &&
        (HDTVGetPortEnabled(port, &port_enabled) == OK) &&
       (port_enabled == TRUE))
#else
    if(port == SD)
#endif
    {
        status = HDISetAnalogueCopyProtectionXt(decoder_id,
                                                port,
                                                &anti_taping_params);
        MACROVISION_DEBUG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"ConfigureAntiTapingParams",
                            "MV_DBG - decoder_id:%d,port:%d,anti_taping_params:%d",
                            decoder_id,port,anti_taping_params.anti_taping_id ));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : PreventTapingXt
 *  Description   : Enables or disables analogue copy protection
 *
 *  Parameters    : xconnection - used to get decoder to apply value to
 *                  port - port to apply to
 *                  taping_prevented - TRUE to enable anti_taping
 *
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
static STATUS PreventTapingXt(DEVICE_NO decoder, AV_PORT port, BOOLEAN taping_prevented)
{
    STATUS status = NOT_OK;
#ifdef HDTV
    BOOLEAN port_enabled;
#endif

#ifdef HDTV
    if(((port == SD) || (port == YPrPb))&&
       (HDTVQryPortAvailable(port)== TRUE) &&
       (HDTVGetPortEnabled(port, &port_enabled) == OK) &&
       (port_enabled == TRUE))
#else
    if(port == SD)
#endif
    {
        status = HDIPreventTapingXt(decoder, port, taping_prevented);
        MACROVISION_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PreventTapingXt", "MV_DBG - decoder:%d,port:%d,taping_prevented:%d, status:%d",decoder,port,taping_prevented,status));
    }
    return status;
}


/******************************************************************************
 *
 *
 *  Function Name : ReadMacrovisionDatafromNvram
 *  Description   :
 *
 *  Parameters    : OUT: anti_taping_params
 *  Changes       :
 *  Returns       : OK, NOT_OK
 *

******************************************************************************/
static STATUS ReadMacrovisionDatafromNvram(ANTI_TAPING_PARAMS *anti_taping_params)
{
    STATUS status = NOT_OK;
    UBYTE anti_taping_id;


    /* get the version of macrovision */
    status = (STATUS)CORE_NVMRead(&anti_taping_id, NULL, NVM_ANTI_TAPING_VERSION,
                                  NVM_LEN_ANTI_TAPING_VERSION);


    /* if anti_taping_id is neither MACROVISION_V6 or MACROVISION_V7 */
    if( (anti_taping_id != (UBYTE)MACROVISION_V6) && (anti_taping_id != (UBYTE)MACROVISION_V7) )
    {
        status = NOT_OK;
    }

    /* copy macrovision version 6 or version 7 parameters */
    if (status == OK)
    {
        anti_taping_params->anti_taping_id = (ANTI_TAPING_METHODS)anti_taping_id;

        status = (STATUS)CORE_NVMRead(&anti_taping_params->parameters, NULL, NVM_ANTI_TAPING_PARAMS,
            NVM_LEN_ANTI_TAPING_PARAMS);

        /* copy out the extra macrovision v7 data */
        if (anti_taping_id == (UBYTE)MACROVISION_V7)
        {
            status = (STATUS)CORE_NVMRead(&anti_taping_params->parameters.macrovision_data_version_7[14],
                NULL, NVM_ANTI_TAPING_PARAMS_EXTRA, NVM_LEN_ANTI_TAPING_PARAMS_EXTRA);
        }
    }
    return status;
}


/******************************************************************************
 *
 *
 *  Function Name : CORE_InitialiseAntiTaping
 *  Description   : Gets macrovision anti-taping parameters from NVRAM
 *
 *  Parameters    : OUT: ANTI_TAPING_PARAMS
 *  Changes       :
 *  Returns       : OK, NOT_OK
 *

******************************************************************************/
void CORE_InitialiseAntiTaping(void)
{
    ANTI_TAPING_PARAMS anti_taping_params;
    int status;

    /* Clear Antitaping at startup, incase Drivers enabled by default */
    (void)PreventTapingXt(0, SD, FALSE);
    (void)PreventTapingXt(0, YPrPb, FALSE);

    status = ReadMacrovisionDatafromNvram(&anti_taping_params);

    if (status == OK)
    {
        ConfigureAntiTapingParams (0, SD, anti_taping_params);
        ConfigureAntiTapingParams (0, YPrPb, anti_taping_params);
    }
}

/*******************************************************************************
 *
 *  Function Name : CORE_ConfigureMacrovisionV6
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
void CORE_ConfigureMacrovisionV6(UBYTE length, UBYTE *data)
{
    ANTI_TAPING_PARAMS anti_taping_parameters;

    UBYTE anti_taping_id;

    /* length of 16 indicates that the control mode byte is included in the data stream */
    /* length of 15 indicates that the control mode byte is not included in the data stream */
    if(length < 15 || length > 16)
    {
        /* Data missing */
        return;
    }

    /* Fill in anti taping structure */
    anti_taping_parameters.anti_taping_id = MACROVISION_V6;

    /* Copy the data from the datastream to the Macrovision structure */
    /* copying starts from data+1 since the first byte is Action Type */
    memcpy((anti_taping_parameters.parameters.macrovision_data_version_6),
           data+1,
           length-1);

    /* store the parameters */
    ConfigureAntiTapingParams (0, SD, anti_taping_parameters);
    ConfigureAntiTapingParams (0, YPrPb, anti_taping_parameters);

    /* Now, store them in NVRam if they've changed - this is used for bootup! */
    /* No need to check to see if the parameters have changed as the */
    /* NVRam cache takes care of this for us!*/
    CORE_NVMWrite(NULL,
                  NVM_ANTI_TAPING_PARAMS + 0,
                  NVM_LEN_ANTI_TAPING_PARAMS,
                  anti_taping_parameters.parameters.macrovision_data_version_6);

    anti_taping_id = (UBYTE)(anti_taping_parameters.anti_taping_id);

    CORE_NVMWrite(NULL,
                  NVM_ANTI_TAPING_VERSION + 0,
                  NVM_LEN_ANTI_TAPING_VERSION,
                  &anti_taping_id);
}

/*******************************************************************************
 *
 *  Function Name : CORE_ConfigureMacrovisionV7
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
void CORE_ConfigureMacrovisionV7(UBYTE length, UBYTE *data)
{
    ANTI_TAPING_PARAMS anti_taping_parameters;
    UBYTE anti_taping_id;

    /* length of 19 indicates that the control mode byte is included in the data stream */
    /* length of 18 indicates that the control mode byte is not included in the data stream */
    if(length < 18 || length > 19)
    {
        /* Data missing */
        return;
    }

    /* Fill in anti taping structure */
    anti_taping_parameters.anti_taping_id = MACROVISION_V7;

    /* Copy the data from the datastream to the Macrovision structure */
    /* copying starts from data+1 since the first byte is Action Type */
    memcpy((anti_taping_parameters.parameters.macrovision_data_version_7),
           data+1,
           length-1);

    /* store the parameters */
    ConfigureAntiTapingParams (0, SD, anti_taping_parameters);
    ConfigureAntiTapingParams (0, YPrPb, anti_taping_parameters);

    /* Now, store them in NVRam if they've changed - this is used for bootup! */
    /* No need to check to see if the parameters have changed as the */
    /* NVRam cache takes care of this for us!*/
    CORE_NVMWrite(NULL,
                  NVM_ANTI_TAPING_PARAMS + 0,
                  NVM_LEN_ANTI_TAPING_PARAMS,
                  anti_taping_parameters.parameters.macrovision_data_version_7);

    CORE_NVMWrite(NULL,
                  NVM_ANTI_TAPING_PARAMS_EXTRA + 0,
                  NVM_LEN_ANTI_TAPING_PARAMS_EXTRA,
                  &anti_taping_parameters.parameters.macrovision_data_version_7[14]);

    anti_taping_id = (UBYTE)(anti_taping_parameters.anti_taping_id);

    CORE_NVMWrite(NULL,
                  NVM_ANTI_TAPING_VERSION + 0,
                  NVM_LEN_ANTI_TAPING_VERSION,
                  &anti_taping_id);
}


/*******************************************************************************
 *
 *  Function Name : CORE_SetMacrovisionAntiTaping
 *  Description   : set the anti taping parameters in global variables
 *
 *  Parameters    : xconnection - used to get decoder to apply value to
 *                  taping_prevented - TRUE to enable anti taping
 *
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
HDI_STATUS CORE_SetMacrovisionAntiTaping(TAG xconnection, BOOLEAN taping_prevented)
{
    CORE_CONNECTION                 *pcc;
    SVM_PL_ANALOG_COPY_PROTECTION   mv_payload = { 0 };
    HDI_STATUS                      status = NOT_OK;
    CONSUMER_DEV_TYPE               cons_dev_type;

    if (XCGetCoreConnection((XCONNECTION)xconnection, &pcc) == OK)
    {
        if (pcc->pcons != NULL)
        {
                ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
                if(cons_dev_type == CDT_DECODER)
                {
                    SetMVAntiTapingData((XCONNECTION)xconnection,taping_prevented);

                    mv_payload.decoder = pcc->pcons->cons_device.dev_no;
                    mv_payload.mv_operation = HANDLE_COPY_PROTECTION_STATUS;

                    MACROVISION_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_SetMacrovisionAntiTaping", "MV_DBG - posting SVM_EV_APPLY_ANALOG_COPY_PROTECTION"));
                    status = OSQEasyPost(&mv_payload,
                                        sizeof(SVM_PL_ANALOG_COPY_PROTECTION),
                                        SVM_EV_QUEUE,
                                        SVM_TASK,
                                        SVM_TASK,
                                        SVM_EV_APPLY_ANALOG_COPY_PROTECTION);
                }
            }
        }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : CORESetSDAnalogOutCapabilities
 *  Description   : This function informs the Core of SD analogue output
 *                  capabilities supported by the STB
 *
 *  Parameters    :
 *
 *
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
HDI_STATUS CORESetSDAnalogOutCapabilities(SD_ANALOG_OUTPUT_CAPABILITY *capabilities)
{

    /*  Allowed Values
     *  AV_OUTPUT_DEVICE_NOT_FITTED         0x00
     *  AV_LOOPTHROUGH_MODE_SUPPORTED       0x01
     *  AV_SOURCE_MODE_SUPPORTED            0x02
     *  AV_BOTH_MODES_SUPPORTED             0x04
     */
    sd_analog_output_capabilities.RF_OUT = capabilities->RF_OUT;

    /*  AV_OUTPUT_DEVICE_NOT_FITTED         0x00
     *  AV_LOOPTHROUGH_MODE_SUPPORTED       0x01
     *  AV_SOURCE_MODE_SUPPORTED            0x02
     +
     *  SCART_V_COMPOSITE_AND_RGB_SUPPORTED 0x10
     *  SCART_V_COMPOSITE_ONLY_SUPPORTED    0x20
     *  SCART_V_COMPOSITE_AND_Y_C_SUPPORTED 0x40
     *  SCART_V_Y_C_SUPPORTED               0x80
     */
    sd_analog_output_capabilities.TV_SCART = capabilities->TV_SCART;

    /*  AV_OUTPUT_DEVICE_NOT_FITTED         0x00
     *  AV_LOOPTHROUGH_MODE_SUPPORTED       0x01
     *  AV_SOURCE_MODE_SUPPORTED            0x02
     */
    sd_analog_output_capabilities.VCR_SCART = capabilities->VCR_SCART;

    sd_analog_output_capabilities_set = TRUE;

    return OK;

}

/*lint -e715*/
/*******************************************************************************
 *
 *  Function Name : COREDiseqcResponseXt
 *  Description      : This function is used by the drivers to pass a Diseqc command response
 *                   back to Core
 *
 *  Parameters     : device_no - Identifies the frontend
 *               response_len - Number of bytes in the response string
 *                        response  - Diseqc response
 *                        tag - command that caused the response
 *
 *  Returns       :     OK
 *
 ******************************************************************************/
HDI_STATUS COREDiseqcResponseXt(DEVICE_NO device_no, USHORT response_len,
                                          const UBYTE *response, TAG tag)
{
    return OK;
}

/*lint +e715*/

/* CORERequestVideoUserDataTransferXt() and  COREVideoUserDataTransferredXt() are defined
    in core_4_0\captions\code\coretra.c as part of Closed captions implementation.*/
#ifndef CLOSED_CAPTIONS_USED
/*******************************************************************************
 *
 *  Function Name : CORERequestVideoUserDataTransferXt
 *  Description      : This functionenables the driver to initiate the transfer of a segment of
 *                   embedded video user data to appropriate Core buffer
 *
 *  Parameters     : decoder - Identifies the video decoder
 *               user_field - data fileds
 *                        pict_length  - buffer length
 *                        ud_length - user data buffer length
 *                        buffer_params_p - buffer details structure
 *
 *  Returns       :     OK, NO_SPACE, FILTER_ID_MISMATCH, PARAMETER_ERROR
 *
 ******************************************************************************/
HDI_STATUS CORERequestVideoUserDataTransferXt(DEVICE_NO decoder, VIDEO_USER_DATA user_field,
                                                           USHORT pict_length, USHORT ud_length, VIDEO_USER_DATA_BUFFER *buffer_params_p)
{
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : COREVideoUserDataTransferredXt
 *  Description      : This functionenables the driver to indicate that the transfer of video user data
 *                   has taken place
 *
 *  Parameters     : decoder - Identifies the video decoder
 *               user_field - extracted data fileds
 *
 *  Returns       :     OK, FILTER_ID_MISMATCH, INCOMPLETE_TRANSFER
 *
 ******************************************************************************/
HDI_STATUS COREVideoUserDataTransferredXt(DEVICE_NO decoder, VIDEO_USER_DATA user_field)
{
    return OK;
}

#endif
/*lint -e715*/
HDI_STATUS COREVideoFieldFrameTickXt(const USHORT num_args,
                                            DEVICE_NO device_no,
                                            BOOLEAN frame,
                                            const UBYTE *AVC_string_p,
                                            ...)
{
    return OK;
}
/*lint +e715*/

/*******************************************************************************
 *
 *  Function Name : CORE_SetCciData
 *  Description   : Receiving the CCI byte from X_SetCciData and calling SetCopyProtection.
 *  Parameters    : IN:ULONG x_connection
 *                  IN: UBYTE cci_byte
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void CORE_SetCciData(ULONG x_connection, UBYTE cci_byte)
{
    UBYTE hdcp_info, image_constrain_info;
    HDI_VBI_DATA vbi_data_p;
    CORE_CONNECTION *pcc;
    CGMS_INFO cgms_p;
    HDI_STATUS status = NOT_OK;
    CONSUMER_DEV_TYPE cons_dev_type;

#ifdef ENABLE_MACROVISION_THROUGH_CCI
    BOOLEAN anti_taping_info;
#endif
#ifdef HDTV
    /*CQ 902921:CGMS is not working for Analog video port Y*/
#ifdef ENABLE_MACROVISION_THROUGH_CCI
    VIDEO_MODE mode;
#endif /* ENABLE_MACROVISION_THROUGH_CCI */
    BOOLEAN port_enabled;
#endif

    CGMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_SetCciData","x_connection :%d  cci_byte :0x%X", x_connection, cci_byte));
    if (XCGetCoreConnection((XCONNECTION)x_connection, &pcc) == OK)
    {
        if (pcc->pcons != NULL)
        {
            ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device) , &cons_dev_type);
            if(cons_dev_type == CDT_DECODER)
            {
                /*
                        * CCI byte info
                        * bits 0 & 1 - Digital copy protecttion ( not used )
                        * bits 2 & 3 - APS ( Can be used for MACROVISION through ENABLE_MACROVISION_THROUGH_CCI compiler switch )
                        * bit 4      - Image constrain
                        * bits 5 & 6 - CGMS
                        * bit 7      - HDCP
                        */

#ifdef ENABLE_MACROVISION_THROUGH_CCI
                anti_taping_info = ((cci_byte >> SHIFT_2_BITS ) & 0x03)? TRUE : FALSE;
                CORE_SetMacrovisionAntiTaping((TAG)x_connection, anti_taping_info);
#endif
#ifdef FEATURE_GENIE_SUPPORT
				/* hardcoded for Genie */
                hdcp_info = (cci_byte >> SHIFT_7_BITS ) & 0;
#else
                /* 1 - enable hdcp, 0 - disable hdcp */
                hdcp_info = (cci_byte >> SHIFT_7_BITS ) & 1;
#endif

                /* 1 - enable image constrain when hdcp failed, 0 - disable video when hdcp failed */
                image_constrain_info = (cci_byte >> SHIFT_4_BITS) & 1;

                SetCopyProtection(x_connection, hdcp_info, image_constrain_info);
                vbi_data_p.vbi_type = HDI_VBI_CGMS;
                cgms_p.aps = (cci_byte >> SHIFT_2_BITS) & 0x03;

    /* ULive01477160: CLONE of 1467913: Support for CGMS-A enable always for all services */
#ifdef ENABLE_CGMS_ALWAYS
                    cgms_p.cgms = 0x03;
#else
                cgms_p.cgms = (cci_byte >> SHIFT_5_BITS)& 0x03;
#endif

                vbi_data_p.vbi_info.cgms_p = &(cgms_p);
                /*We are making the control always TRUE. Whether copying is allowed or not will be
                decided by cgms bits passed to Drivers*/
                vbi_data_p.control = TRUE;

#if 0
                if (cgms_p.cgms)
                {
                    /* Non-Zero value means should enable CGMS and inspect the bits. */
                    vbi_data_p.control = TRUE;
                }
                else
                {
                    /* Zero value means should disable CGMS, as 0 is copy all  */
                    vbi_data_p.control = FALSE;
                }
#endif
                status = SetVBIData((TAG)x_connection, SD, &vbi_data_p);
                if(status != OK)
                {
                    CGMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_SetCciData","SetVBIData port = SD ERROR"));
                }
    /*CQ 902921:CGMS is not working for Analog video port Y*/
#ifdef HDTV
                if (HDTVQryPortAvailable(YPrPb) == TRUE)
                {
                    if ((HDTVGetPortEnabled(YPrPb, &port_enabled) == OK) && (port_enabled == TRUE))
                    {
#ifdef ENABLE_MACROVISION_THROUGH_CCI
                        if((HDTVGetResolution(pcc->pcons->cons_device.dev_no , YPrPb , &mode) == OK) && (!IsResolutionHD(mode.resolution)))
#endif
                        {
                            status = SetVBIData((TAG)x_connection, YPrPb, &vbi_data_p);
                            if(status != OK)
                            {
                                CGMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_SetCciData","SetVBIData port = YPrPb ERROR"));
                            }
                        }
                    }
                }
                else
                {
                    CGMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_SetCciData","YPrPb port unavailable"));
                }
#endif

            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : EnableWideScreenSignaling
 *  Description   : Enable WSS signaling.
 *  Parameters    : void
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
static void EnableWideScreenSignaling(DEVICE_NO decoder)
{
    HDI_VBI_DATA vbi_data;

    f_wss_enabled = TRUE;
    vbi_data.vbi_type = HDI_VBI_WSS;
    vbi_data.control = TRUE;
    (void)HDISetVBIXt(decoder, SD, &vbi_data);
    (void)HDISetVBIXt(decoder, YPrPb, &vbi_data);

    InvalidateCurrentDisplyMode(decoder);

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableWideScreenSignaling","Enabled on SD, YPrPb. SET Letterbox, PillarBox to FALSE. f_wss_enabled[%d]", f_wss_enabled));
}


/*******************************************************************************
 *
 *  Function Name : DisableWideScreenSignaling
 *  Description   : Disable WSS signaling.
 *  Parameters    : void
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void DisableWideScreenSignaling(DEVICE_NO decoder)
{
    HDI_VBI_DATA vbi_data;
    f_wss_enabled = FALSE;
    vbi_data.vbi_type = HDI_VBI_WSS;
    vbi_data.control = FALSE;
    (void)HDISetVBIXt(decoder, SD, &vbi_data);
    (void)HDISetVBIXt(decoder, YPrPb, &vbi_data);
    /* No need to set Letterbox and Pillarbox to anything as APISetDisplayMode will be called for other
     * aspect ratios */
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisableWideScreenSignaling","Disabled on SD, YPrPb. f_wss_enabled[%d]", f_wss_enabled));
}


/*******************************************************************************
 *
 *  Function Name : IsWideScreenSignalingEnabled
 *  Description   : Check the current WSS status.
 *  Parameters    : void
 *  Changes       : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN IsWideScreenSignalingEnabled(void)
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsWideScreenSignalingEnabled","f_wss_enabled[%d]", f_wss_enabled));
    return (f_wss_enabled);
}
/*******************************************************************************
 *
 *  Function Name : ChangeDigitalAudioSource
 *  Description   : To set Digital Audio source to DECODED_PCM for playing
 *                  audio clip and reset it to the one which was set before playing
                    the clip.
 *  Parameters    : clip_status - True -> To Play the audio clip
                                - False -> To stop the audio clip
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void ChangeDigitalAudioSource(BOOLEAN clip_status)
{
    DIGITAL_AUDIO_PORT_INFO audio_iec958_info, audio_hdmi_info;
    DIGITAL_AUDIO_SOURCES audio_source ;

    /* Decide on Single/Dual SPDIF formatter */
    if (GetDigitalAudioInterfaceCapab()) /* Dual SPDIF output case */
    {
        /* Get IEC 958 support provided, as this is needed for both cases i.e. with or without an AC3 decoder */
        GetAudioPortInfo(DIGITAL_AUDIO_HDMI_OUTPUT,&audio_hdmi_info);

        GetAudioPortInfo(DIGITAL_AUDIO_IEC958_OUTPUT,&audio_iec958_info);

        /*Set audio Output and its format*/
        /*if(audio_hdmi_info.output_inuse == TRUE)*/
        if(audio_hdmi_info.output_format != DIGITAL_AUDIO_FORMAT_NO_SUPPORT  && audio_hdmi_info.output_inuse == TRUE)
        {
            if(TRUE == clip_status)
            {
                audio_source  = DECODED_PCM;
            }
            else
            {
                audio_source  = (DIGITAL_AUDIO_SOURCES)audio_hdmi_info.current_set_format;
            }
            (void)HDISetDigitalAudioSourceXt((DEVICE_NO)0,
                   (DIGITAL_AUDIO_OUTPUT)HDMI_OUTPUT,
                   audio_source);
        }
        /*if(audio_iec958_info.output_inuse == TRUE)*/
        if(audio_iec958_info.output_format != DIGITAL_AUDIO_FORMAT_NO_SUPPORT && audio_iec958_info.output_inuse == TRUE)
        {
            if(TRUE == clip_status)
            {
                audio_source  = DECODED_PCM;
            }
            else
            {
                audio_source  = (DIGITAL_AUDIO_SOURCES)audio_iec958_info.current_set_format;
            }

            (void)HDISetDigitalAudioSourceXt((DEVICE_NO)0,
                        (DIGITAL_AUDIO_OUTPUT)IEC958_OUTPUT,
                        audio_source);
        }
    }
    else
    {
        if(TRUE == clip_status)
        {
            audio_source  = DECODED_PCM;
        }
        else
        {
            audio_source  = GetIEC958AudioSource();
        }

        (void)HDISetIEC958AudioSourceXt((DEVICE_NO)0, audio_source);
    }
}
/*******************************************************************************
 *  Function Name : APIPlayAudioData
 *  Description       Receiving the audio type, data, size of file, count and qualifier
 *                        from application and calls HDI function to play the audio.
 *  Parameters:   IN format
 *                       IN *data
 *                       IN  size
 *                       IN  play_count
 *                       OUT *qualifier
 *  Returns            OK, ILLEGAL_PARAMETER, ILLEGAL_FEATURE, ERROR
 ******************************************************************************/
STATUS APIPlayAudioData (AUDIO_DATA_FORMAT format, UBYTE *data, ULONG size, USHORT play_count, ULONG *qualifier)
{
    STATUS status = OK;
    BOOLEAN flag = FALSE;
    SVM_PL_PLAY_AUDIO_DATA play_data;
    SVM_PL_STOP_AUDIO_DATA stop_data;
    SVM_PL_SYNC_RETURN return_play_payload;
    SVM_PL_SYNC_RETURN return_stop_payload;
    ULONG ret_ev;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIPlayAudioData", "Called by task=%03lu with format:%d Size:%d play_count:%d Qualifier:%d",
                            CORE_GET_TASK_ID, format, size, play_count, *qualifier));

    /* Currently ignoring bLoop */
    do
    {
        /* Parameter validation */
        if ((data == NULL) || (qualifier == NULL))
        {
            CORE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPlayAudioData", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, ERROR));
            status = ILLEGAL_PARAMETER;
            break;
        }
        else
        {
            /* Check if an audio clip is already playing.If yes,then abort the clip and play the requested clip */
            /*CQ 1116221: Generation of continous audio beep tone*/
            if(f_audio_info.audio_run_flag == TRUE)
            {
                stop_data.qualifier = f_audio_info.qualifier;
                (void)OSQEasyPostSync(&stop_data,
                                sizeof(stop_data),
                                SVM_EV_QUEUE,
                                APP_TASK,
                                SVM_TASK,
                                SVM_EV_STOP_AUDIO_DATA,
                                &ret_ev,
                                &return_stop_payload,
                                sizeof(return_stop_payload));
                status = return_stop_payload.status;
            }
        }
        if (status != OK)
        {
            CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIPlayAudioData", "Stop is not Successful status = 0x%X", status));
            break;
        }
        else
        {
            /* Play the requested audio clip */
            play_data.format = format;
            play_data.data = data;
            play_data.size = size;
            play_data.play_count = play_count;
            play_data.qualifier = qualifier;
            (void)OSQEasyPostSync(&play_data,
                            sizeof(play_data),
                            SVM_EV_QUEUE,
                            APP_TASK,
                            SVM_TASK,
                            SVM_EV_PLAY_AUDIO_DATA,
                            &ret_ev,
                            &return_play_payload,
                            sizeof(return_play_payload));

            status = return_play_payload.status;
        }
    }while(flag);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPlayAudioData", "Called by task=%03lu Status = 0x%X *qualifier=%d audio_info.qualifier:%d", CORE_GET_TASK_ID, status, *qualifier, f_audio_info.qualifier));
    return (status);
}

/*******************************************************************************
 *  Function Name : ActionPlayAudioData
 * \brief               Plays the audio clip .
 *  Parameters     : IN payload
 *  Returns            OK, ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 ******************************************************************************/
STATUS ActionPlayAudioData(void *payload)
{
    HDI_STATUS hdistate;
    AUDIO_TYPE hditype;
    STATUS status = OK;
    SVM_PL_PLAY_AUDIO_DATA *pload = (SVM_PL_PLAY_AUDIO_DATA *)payload;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    /* Update the audio parameters */
    f_audio_info.data = pload->data;
    f_audio_info.size = pload->size;
    f_audio_info.count = pload->play_count;
    /*CQ 1116221*/
    f_audio_info.audio_run_flag = TRUE;
    f_audio_info.audio_loop_flag = TRUE;

    switch(pload->format)
    {
        case AUDIO_DATA_FORMAT_INVALID:
            hditype = (AUDIO_TYPE)-1;
            break;
        case AUDIO_DATA_FORMAT_MPEG1_PES:
            hditype = MPEG1_PES;
            break;
        case AUDIO_DATA_FORMAT_MPEG2_PES:
            hditype = MPEG2_PES;
            break;
#if HDI>=42
        case AUDIO_DATA_FORMAT_LPCM_PES:
            hditype = LPCM_PES;
            break;
        case AUDIO_DATA_FORMAT_PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF:
            hditype = PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF;
            break;
#else
        case AUDIO_DATA_FORMAT_LPCM_PES:
        case AUDIO_DATA_FORMAT_PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF:
#endif
        default:
                /* AUDIO_DATA_FORMAT and AUDIO_TYPE currently have identical values.
                    Assume this will continue for any future types (though adding
                    explicit support here would be preferable to relying on the
                    default). */
            hditype = (AUDIO_TYPE)(pload->format);
            break;
    }
    /* Store the HDI audio type */
    f_audio_info.format = (AUDIO_DATA_FORMAT)hditype;

    /* Increment the qualifier */
    f_audio_info.qualifier++;
    if (f_audio_info.qualifier == 0)
    {
        f_audio_info.qualifier = 1;
    }
    *pload->qualifier = f_audio_info.qualifier;

    /* CQ 786760 */
    ChangeDigitalAudioSource(TRUE);
    /*CQ 1116221: Generation of continous audio beep tone*/
    hdistate = HDIPlaySoundFileInLoop(decoder, (AUDIO_TYPE)f_audio_info.format, f_audio_info.data, f_audio_info.size, f_audio_info.qualifier, f_audio_info.count);
    if(hdistate == FEATURE_NOT_SUPPORTED)
    {
        hdistate = HDIPlaySoundFileXt( decoder, (AUDIO_TYPE)f_audio_info.format, f_audio_info.data, f_audio_info.size, f_audio_info.qualifier);
        /* Convert the error status */
        status = AudioClipConvertHDItoAPIStatus(hdistate);
        if(status != OK)
        {
            CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionPlayAudioData", "Play is not Successful status = 0x%X", status));
            f_audio_info.audio_run_flag = FALSE;
        }
        else
        {
            if(f_audio_info.count > AUDIO_DATA_LOOP_INFINITE)
            {
                f_audio_info.count--;
                if(f_audio_info.count == 0)
                {
                    f_audio_info.audio_loop_flag = FALSE;
                }
            }
        }
    }
    else
    {
        f_audio_info.audio_loop_flag = FALSE;
        status = AudioClipConvertHDItoAPIStatus(hdistate);
        if(status != OK)
        {
            CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionPlayAudioData", "Play in loop is not Successful status = 0x%X", status));
            f_audio_info.audio_run_flag = FALSE;
        }
    }
    return(status);
}

/*******************************************************************************
 *  Function Name : APIStopAudioData
 * Description:      Stops the audio play for given qualifier.
 * Parameters     : IN qualifier
 * Returns             OK, ILLEGAL_PARAMETER, ERROR
 ******************************************************************************/
STATUS APIStopAudioData (ULONG qualifier)
{
    STATUS status;
    SVM_PL_STOP_AUDIO_DATA stop_data;
    SVM_PL_SYNC_RETURN return_stop_payload;
    ULONG ret_ev;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIStopAudioData", "Called by task=%03lu with Qualifier:%d audio_info.qualifier:%d",
                            CORE_GET_TASK_ID, qualifier, f_audio_info.qualifier));
    if (qualifier != f_audio_info.qualifier)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        (void)OSQEasyPostSync(&stop_data,
                        sizeof(stop_data),
                        SVM_EV_QUEUE,
                        APP_TASK,
                        SVM_TASK,
                        SVM_EV_STOP_AUDIO_DATA,
                        &ret_ev,
                        &return_stop_payload,
                        sizeof(return_stop_payload));
        status = return_stop_payload.status;
        if(status != OK)
        {
            CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIStopAudioData", "Stop is not Successful status = 0x%X", status));
        }
    }
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIStopAudioData", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return (status);
}

/*******************************************************************************
 *  Function Name : ActionStopAudioData
 *  Description   : Stops the audio play for given qualifier.
 *  Parameters    : IN payload
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionStopAudioData(void *payload)
{
    STATUS status = OK;

    /* Check if audio file play is going on */
    if(f_audio_info.audio_run_flag)
    {
        payload = payload;

        status = StopAudioData();
        CORE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionStopAudioData", "status = 0x%X", status));
    }

    return (status);
}

/*******************************************************************************
 *  Function Name : CheckAndStopAudioFilePlay
 *  Description   : Checks and Stops the audio file play if any.
 *  Parameters    : none
 *  Returns       : none
 *
 ******************************************************************************/
void CheckAndStopAudioFilePlay(void)
{
    PL_AUDIO_FILE_PLAY_STATUS ev_payload_audio_file_stat;
    STATUS status = OK;

    /* Check if audio file play is going on */
    if(f_audio_info.audio_run_flag)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckAndStopAudioFilePlay", "Stopping the Audio file play"));
        status = StopAudioData();
        if(status == OK)
        {
            /* Notify the Application , that we have stopped the audio file play */
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckAndStopAudioFilePlay", "Notify the Audio file stopped status to Application"));
            ev_payload_audio_file_stat.event_qualifier = f_audio_info.qualifier;
            ev_payload_audio_file_stat.file_play_status = AUDIO_FILE_PLAY_STOPPED;
            (void)OSQEasyPost((void *)&ev_payload_audio_file_stat, sizeof(PL_AUDIO_FILE_PLAY_STATUS), APP_EV_QUEUE, \
                            SVM_TASK, APP_TASK, EV_AUDIO_FILE_PLAY_STATUS);
        }
    }
}

/*******************************************************************************
 *  Function Name : StopAudioData
 *  Description   : Stops the current audio clip file play.
 *  Parameters    : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS StopAudioData(void)
{
    HDI_STATUS hdi_status;
    STATUS status = OK;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;

    decoder=GetDefaultContextDecoder();
    /*CQ 1116221: Generation of continous audio beep tone*/
    f_audio_info.audio_run_flag = FALSE;
    f_audio_info.audio_loop_flag = FALSE;
    hdi_status = HDIStopSoundFileXt(decoder);
    status = AudioClipConvertHDItoAPIStatus(hdi_status);
    CORE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "StopAudioData", "HDIStopSoundFileXt Status = 0x%X", status));

    return (status);
}

/*******************************************************************************
 *  Function Name : AudioClipConvertHDItoAPIStatus
 * Description        Receiving the hdistatus from HDI and sends status to application
 *
 * Parameters        hdi_state
 *  Returns            OK, ILLEGAL_FEATURE, ERROR
 ******************************************************************************/
static STATUS AudioClipConvertHDItoAPIStatus(HDI_STATUS hdi_state)
{
    STATUS status;
    switch (hdi_state)
    {
        case OK:
            status = OK;
            break;
        case FEATURE_NOT_SUPPORTED:
            status = ILLEGAL_FEATURE;
            break;
        case AUDIO_TYPE_NOT_SUPPORTED:
            status = ILLEGAL_FEATURE;
            break;
        default:
            status = ERROR;
            break;
    }
    return (status);
}

/*******************************************************************************
 *  Function Name : GetTvScartPin8Level
 *  Description   : Returns the SCART pin 8 level
 *  Parameters    : None
 *  Returns       : SCART_PIN8_LEVELS
 *
 ******************************************************************************/
SCART_PIN8_LEVELS GetTvScartPin8Level(void)
{
    return current_scart_pin_level;
}

/*******************************************************************************
 *  Function Name : GetSDAnalogOutputCapabilities
 *  Description   : Returns the Analog o/p capability
 *  Parameters    : None
 *  Returns       : SD_ANALOG_OUTPUT_CAPABILITY
 *
 ******************************************************************************/
SD_ANALOG_OUTPUT_CAPABILITY *GetSDAnalogOutputCapabilities(void)
{
    return (&sd_analog_output_capabilities);
}

/*******************************************************************************
 *  Function Name : IsAnalogOutputCapsSet
 *  Description   : Returns whether the Analog o/p capability is set or not
 *  Parameters    : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN IsAnalogOutputCapsSet(void)
{
    return sd_analog_output_capabilities_set;
}

/*******************************************************************************
 *  Function Name : SetMVAntiTapingData
 *  Description   : Sets macro vision anti taping data correspnding to the xconnection
 *  Parameters    : XCONNECTION xconn,BOOLEAN anti_taping
 *  Returns       : None
 *
 ******************************************************************************/
static void SetMVAntiTapingData(XCONNECTION xconn,BOOLEAN anti_taping)
{
    UBYTE idx = 0;
    UBYTE free_slot = XC_MAX_NUM_CONSUMERS;

    /*Check for an entry for the xconn in the store. If not present, add an entry in free slot and store anti_taping data*/
    for(idx=0;idx <XC_MAX_NUM_CONSUMERS;idx++)
    {
        if(xconn == f_mv_anti_taping[idx].xconnection)
        {
            f_mv_anti_taping[idx].mv_anti_taping = anti_taping;
            free_slot = XC_MAX_NUM_CONSUMERS;
            break;
        }
        else if(XCONNECTION_INVALID == f_mv_anti_taping[idx].xconnection)
        {
            free_slot = idx;
        }
    }
    if(free_slot != XC_MAX_NUM_CONSUMERS)
    {
        f_mv_anti_taping[free_slot].mv_anti_taping = anti_taping;
        f_mv_anti_taping[free_slot].xconnection = xconn;
    }
}

/*******************************************************************************
 *  Function Name : GetMVAntiTapingData
 *  Description   : Returns macro vision anti taping data. Since we may have both MAIN & PIP Live
 *               active, we need to return a combination of anti taping data(enabled/disabled)
 *               for all xconnections.
 *  Parameters    : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN GetMVAntiTapingData(void)
{
    UBYTE idx;
    BOOLEAN b_anti_taping = FALSE;

    /*return the stored anti_taping data after oring the data for all valid xconnections*/
    for(idx=0;idx <XC_MAX_NUM_CONSUMERS;idx++)
    {
        if(XCONNECTION_INVALID != f_mv_anti_taping[idx].xconnection)
        {
            b_anti_taping = (b_anti_taping|f_mv_anti_taping[idx].mv_anti_taping);
        }
    }
    return b_anti_taping;
}

/*******************************************************************************
 *  Function Name : ClearMVAntiTapingData
 *  Description   : Clears macro vision anti taping data. Called when live service(MAIN/PIP)
 *               is disabled.
 *  Parameters    : XCONNECTION xconn
 *  Returns       : None
 *
 ******************************************************************************/
void ClearMVAntiTapingData(XCONNECTION xconn)
{
    UBYTE idx;

    for(idx=0;idx <XC_MAX_NUM_CONSUMERS;idx++)
    {
        if(xconn == f_mv_anti_taping[idx].xconnection)
        {
            f_mv_anti_taping[idx].mv_anti_taping = FALSE;
            f_mv_anti_taping[idx].xconnection = XCONNECTION_INVALID;
            break;
        }
    }
}

#if defined(FEATURE_DAI_SDK)
/***************************************************************************
 Name:          ActionClockSyncPrimed
 Function:      Acts on the arrival of Clock primed event
 Parameters:    Message payload containing the Xconection data.
 Returns:       None.
 ***************************************************************************/
void ActionClockSyncPrimed(void *payload)
{

#ifdef ENABLE_DAI_SDK_SESSION
    HDI_PL_CLOCK_PRIMED_XT *clockPrimed = (HDI_PL_CLOCK_PRIMED_XT*)payload;

    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    XCONNTYPE xconn_type      = XCONNTYPE_INVALID;

     if((XCGetXconnType(clockPrimed->xconnection, &xconn_type) == OK))
    {
        (void)XCONN_GetDAISessionCallback(&callback);

        if((callback != NULL) && ( xconn_type == XCONNTYPE_LIVE_VIEWING))
        {
            data.xconn = clockPrimed->xconnection;
            data.xconn_type = XCONNTYPE_LIVE_VIEWING;
            callback(E_XCONN_DAI_SESSION_EVENT_ON_CLOCK_PRIMED, data);
        }
    }
#endif /*ENABLE_DAI_SDK_SESSION*/
}

/***************************************************************************
 Name:          ActionVideoParamsChanged
 Function:      Acts on the arrival of video params changed event
 Parameters:    Message payload containing the Xconection data.
 Returns:       None.
 ***************************************************************************/
void ActionVideoParamsChanged(void *payload)
{

#ifdef ENABLE_DAI_SDK_SESSION
    HDI_PL_VIDEO_PARAMS_UPDATES_XT *pVideoParams = (HDI_PL_VIDEO_PARAMS_UPDATES_XT*)payload;

    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    XCONNTYPE xconn_type      = XCONNTYPE_INVALID;

     if((XCGetXconnType(pVideoParams->xconnection, &xconn_type) == OK))
    {
        (void)XCONN_GetDAISessionCallback(&callback);
        if((callback != NULL) && ( xconn_type == XCONNTYPE_LIVE_VIEWING))
        {
            data.xconn = pVideoParams->xconnection;
            data.xconn_type = XCONNTYPE_LIVE_VIEWING;
            data.fr = pVideoParams->video_state.frame_rate;
            data.vert_size = pVideoParams->video_state.vert_size;
            data.aspect_ratio = pVideoParams->video_state.pel_aspect_ratio;
            data.horiz_size = pVideoParams->video_state.horz_size;

            callback(E_XCONN_DAI_SESSION_EVENT_ON_VIDEO_PARAMS_UPDATE, data);
        }
    }
#endif /*ENABLE_DAI_SDK_SESSION*/
}
#endif

