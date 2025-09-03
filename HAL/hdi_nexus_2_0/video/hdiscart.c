/****************************************************************************
 *     Copyright (c) 1998-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdiscart.c $
 * $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/6 $
 * $brcm_Date: 10/21/11 7:56p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/video/hdiscart.c $
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/6   10/21/11 7:56p ksk
 * CSP466592: Supported alternative pinmux setting
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/5   10/21/11 2:19a ksk
 * CSP461824: Called CORESetSDAnalogOutCapabilities in case that SCART is
 * not supported.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/4   10/19/11 10:46p ksk
 * CSP461824: Moved NEXUS_Gpio_Open to NEXUS_Gpio_OpenAux
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3   10/13/11 3:24a ksk
 * CSP463699: Check Scart optional feature.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2   10/10/11 8:18p ksk
 * CSP462945: Redefined BSPCFG_DecoderConfig
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   9/8/11 11:20p ksk
 * CSP454145: Adding apis but it will return FEATURE_NOT_SUPPORTED.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/1   8/18/11 6:43p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/cnovak_NDS_HDI4_M3.1/1   6/15/10 4:05p cnovak
 * CSP321407: Dac configuration has moved from ScartConfig to
 * DisplayConfig. Fix name of ScartConfig structure.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/7   5/10/10 9:40p ksk
 * CSP313975: Check Syncenalbe in BCMSCART_P_ChangeVideoFormat(). Adding
 * Scart function feature
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/6   5/7/10 5:39p ksk
 * CSP313975: Bug fix in capablity of Vformat
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/5   5/7/10 4:41p ksk
 * CSP313975: Adding capability of videoformat
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/4   5/7/10 3:15p ksk
 * CSP313314: comment out debug msg
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/3   5/7/10 1:58p ksk
 * CSP313314: Moving RGB/YC enable from hdivideo to hdiscart
 * 1.BCMSCART_EnableVideo for synenable 2.Adding
 * BCMSCART_P_EnableScartRGB and BCMSCART_P_EnableScartYC
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/2   5/6/10 9:20p ksk
 * CSP313314: Adding NULL gpiohandle
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   5/6/10 8:00p ksk
 * CSP313314: Adding SCART controller 1.HDISetAVRoutingMode(),
 * HDISetScartPin8() and HDISetScartVideoFormat() is supported and it was
 * fully implemented for only half SCART with GPIO control. 2.Init() was
 * updated by HDI4 issue21.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/14   10/30/09 3:56p cnovak
 * CSP263501:
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/13   10/15/09 1:56p cnovak
 * CSP263370: Add function that allow the audio driver to configure the
 * correct audio connection in the RFM. Add a function for mute control.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/M3_NDS_HDI4/9   6/4/09 11:24a agadre
 * CSP234076: Change logic so that audio decoder handle is not exported.
 * Instead the audio driver will add the audio to the RFM output.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_local/3   6/4/09 7:37a ksk
 * CSP234076: To control RFM audio out by RFM audio mute
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/M3_NDS_HDI4/7   6/3/09 1:37p agadre
 * CSP234076: Add audio decoder output as the input to the RFM output.
 * Change in the previous version got wiped out during a code merge.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/M3_NDS_HDI4/5   6/3/09 10:56a agadre
 * CSP234076: Add audio decoder output as the input to the RFM output.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_local/1   6/3/09 10:33a ksk
 * CSP234112: To remove RFM open and get handle from platformConfig
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/10   5/27/09 10:29a cnovak
 * CSP229937: Tweak on the return status logic again in order to pass
 * xscart30.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/9   5/22/09 4:31p cnovak
 * CSP229937: Detab file. No code changes.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/8   5/22/09 4:30p cnovak
 * CSP229937: Add additional parameter checking to satisfy xscart30.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/7   4/29/09 3:57p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/M3_NDS_HDI4/2   4/17/09 3:34p agadre
 * CSP207058: Use BERR_TRACE only for unexpected errors not for simple
 * parameter checking.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/M3_NDS_HDI4/1   1/23/09 2:22p agadre
 * CSP196177: Add support for SCART/Rfm in the HDI4 drivers using the
 * NEXUS Rfn module.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/4   11/14/08 4:08p cnovak
 * CSP174702: Turn down debug.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/3   8/27/08 6:48p cnovak
 * CSP179514: Fix compile warnings for now.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/2   8/27/08 6:37p cnovak
 * CSP179514: Just starting Nexus port. Current changes necessary for
 * qctools to run.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   8/20/08 4:00p cnovak
 * CSP179514: Comment out calls to balvideo. Still need to port to Nexus.
 * 
 * cnovak_97454_NDS_HDI4/5   11/15/07 4:45p cnovak
 * CSP141270: Add BCMRfmSetVideoStandard.
 * 
 * cnovak_97454_NDS_HDI4/4   11/2/07 2:38p cnovak
 * CSP115844: Add BCMRfmAudioSetLevel to allow audio driver to control RF
 * audio level.
 * 
 * cnovak_97454_NDS_HDI4/3   10/26/07 2:55p cnovak
 * CSP115844: Remove unused structure.
 * 
 * cnovak_97454_NDS_HDI4/2   10/26/07 1:37p cnovak
 * CSP115844: Initial implementation of scart.
 * 
 * cnovak_97454_NDS_HDI4/1   10/25/07 7:36p cnovak
 * CSP115844:
 * 
 * cnovak_97454_NDS_HDI4/2   10/17/07 3:55p cnovak
 * CSP115844: In HDISetRFModulatorFrequency, do the parameter range
 * checking so QCTools is happy.
 * 
 * cnovak_97454_NDS_HDI4/1   9/27/07 2:28p cnovak
 * CSP115844: Initial checkin.
 * 
 ***************************************************************************/

#include "ucos.h"
#include "type.h"
#include "hditype.h"

#include "hdiscart.h"

#include "bstd.h"
#include "bdbg.h"
#include "bkni.h"

#if    NEXUS_NUM_RFM_OUTPUTS
#include "nexus_rfm.h"
#endif

#include "nexus_platform.h"
#include "nexus_audio_output.h"

#include "hdiscart_impl.h"
#include "hdiaudio_impl.h"
#include "pinmux.h"


BDBG_MODULE(hdiscart);

/****************************************************************************
    Defines and Constants
****************************************************************************/
#define DEFAULT_VIDEO_STANDARD  CS_PAL_BG
//#define DEFAULT_VIDEO_STANDARD  CS_NTSC_M

#define HDI_MIN_CARRIER_FREQ    3300
#define HDI_MAX_CARRIER_FREQ    91000
#define HDI_CARRIER_FREQ_UNITS  10000   /* 10 KHz */

#define NTSC_CH3_FREQUENCY      6125    /* 61.25 MHz */
#define NTSC_CH4_FREQUENCY      6725
#define PAL_CH3_FREQUENCY       5525
#define PAL_CH4_FREQUENCY       6225

#define MAX_LEVEL               100
#define MIN_LEVEL              -100

#define DEFAULT_RFM_VOLUME      (12 * 100) /* 1/100 dB */

/****************************************************************************
    Structures
****************************************************************************/

/****************************************************************************
    Component Context
****************************************************************************/
typedef struct {
#if    NEXUS_NUM_RFM_OUTPUTS
    NEXUS_RfmHandle   hRfm;
    NEXUS_AudioOutput rfmOutput;
#endif
    AV_ROUTING_MODES         scartRoutingMode;
    AV_ROUTING_MODES         rfRoutingMode;
    SCART_PIN8_LEVELS         vcrScartPin8;
    SCART_PIN8_LEVELS         tvScartPin8;
    SCART_VIDEO_FORMATS     vcrScartformat;
    BOOLEAN                        vcrPresentRGB;            
    SCART_VIDEO_FORMATS     tvScartformat;
    BOOLEAN                        tvPresentRGB;
    BOOLEAN                        scartRGBEnbled;
    BOOLEAN                        scartYCEnabled;
    BOOLEAN                        videoEnabled;
#if    NEXUS_NUM_RFM_OUTPUTS
    ULONG   channelNumber;
    BOOLEAN bRfOutEnabled;
    BOOLEAN bRfAudioMute;
    BOOLEAN bRfmAttached;
#endif

    NEXUS_GpioHandle hGpioVcrArc;
    NEXUS_GpioHandle hGpioVcrInactive;
    NEXUS_GpioHandle hGpioVcrFB;
    NEXUS_GpioHandle hGpioTvArc;
    NEXUS_GpioHandle hGpioTvInactive;
    NEXUS_GpioHandle hGpioTvFB;
    
    SD_ANALOG_OUTPUT_CAPABILITY capabilities;
} BCMSCART_Context;

static BCMSCART_Context gScartCtx;

/****************************************************************************
****************************************************************************/
#if    NEXUS_NUM_RFM_OUTPUTS
static HDI_STATUS BCMSCART_P_EnableRfmOutput(BOOLEAN enabled);
#endif
static void BCMSCART_P_OpenScartGpio(void);
static void BCMSCART_P_ChangeVideoFormat(void);
static void BCMSCART_P_SetScartPin8(void);
static void BCMSCART_P_SetScartPin16(void);
static void BCMSCART_P_EnableScartRGB(BOOLEAN rgbEnable);
static void BCMSCART_P_EnableScartYC(BOOLEAN ycEnable);
/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMSCART_Init(void)
{
    HDI_STATUS hdiStatus = OK;
    const BSPCFG_ScartConfig *scartConfig;
#if    NEXUS_NUM_RFM_OUTPUTS
    NEXUS_RfmSettings rfmSettings;
#endif

    NEXUS_PlatformConfiguration platformConfig;

    if((bool)BSPCFG_FEATURE_SUPPORT(Scart) == FALSE){
        BKNI_Memset(&gScartCtx, 0, sizeof(gScartCtx));
        /*Initialize capability*/
        gScartCtx.capabilities.TV_SCART = AV_OUTPUT_DEVICE_NOT_FITTED;
        gScartCtx.capabilities.VCR_SCART = AV_OUTPUT_DEVICE_NOT_FITTED;
        gScartCtx.capabilities.RF_OUT = AV_OUTPUT_DEVICE_NOT_FITTED;
        hdiStatus = CORESetSDAnalogOutCapabilities(&(gScartCtx.capabilities));
        if (hdiStatus) {
            BDBG_ERR(("Error setting capabilities"));
        }

        return hdiStatus;
    }

    //BDBG_SetModuleLevel("hdiscart", BDBG_eMsg);
    BDBG_MSG(("BCMSCART_Init"));

    BKNI_Memset(&gScartCtx, 0, sizeof(gScartCtx));

    /*Without SCART chip. Half SCART can be supported easily without SCART chip. 
    HDI scart can support Half scart but full scart was not tested yet at both GPIO and SCART chip*/
    BSPCFG_GetScartConfig(&scartConfig);
    NEXUS_Platform_GetConfiguration(&platformConfig);

    /*Initialize capability*/
    gScartCtx.capabilities.TV_SCART = AV_OUTPUT_DEVICE_NOT_FITTED;
    gScartCtx.capabilities.VCR_SCART = AV_OUTPUT_DEVICE_NOT_FITTED;
    gScartCtx.capabilities.RF_OUT = AV_OUTPUT_DEVICE_NOT_FITTED;

    if(scartConfig->AnalogOutput.bVcrScartSupported || scartConfig->AnalogOutput.bTvScartSupported){
        if(scartConfig->bHasScartChip == false){
            BCMSCART_P_OpenScartGpio();
        }
        /*SCART init by HDI4 issue21*/
        BDBG_ERR(("VCR_SCART is %s, TV_SCART is %s", 
                    scartConfig->AnalogOutput.bVcrScartSupported?"supported":"not supported",
                    scartConfig->AnalogOutput.bTvScartSupported?"supported":"not supported"));
        
        gScartCtx.capabilities.TV_SCART |= scartConfig->AnalogOutput.bTvScartSupported?
            AV_SOURCE_MODE_SUPPORTED:AV_OUTPUT_DEVICE_NOT_FITTED;
        gScartCtx.capabilities.VCR_SCART |= scartConfig->AnalogOutput.bVcrScartSupported?
            AV_SOURCE_MODE_SUPPORTED:AV_OUTPUT_DEVICE_NOT_FITTED;

        /* Pin8 is inactive, scartformat is composite only by HDI issue21. Do not enable CVBS sync here*/
        gScartCtx.vcrScartPin8 = PIN_8_INACTIVE;
        gScartCtx.tvScartPin8 = PIN_8_INACTIVE;
        gScartCtx.vcrScartformat = V_COMPOSITE_ONLY;
        gScartCtx.tvScartformat = V_COMPOSITE_ONLY;
        gScartCtx.scartRGBEnbled = false;
        gScartCtx.scartYCEnabled = false;
        gScartCtx.vcrPresentRGB = false;
        gScartCtx.tvPresentRGB = false;
        
        if(scartConfig->AnalogOutput.bScartLoopThruSupported){
            BDBG_MSG(("SCART loopthru is supported"));
            gScartCtx.capabilities.TV_SCART |= scartConfig->AnalogOutput.bTvScartSupported?
                AV_LOOPTHROUGH_MODE_SUPPORTED:AV_OUTPUT_DEVICE_NOT_FITTED;
            gScartCtx.capabilities.VCR_SCART |= scartConfig->AnalogOutput.bVcrScartSupported?
                AV_LOOPTHROUGH_MODE_SUPPORTED:AV_OUTPUT_DEVICE_NOT_FITTED;
            
            /* If we supported VCR SCART->TV loopthrough, enable it here by HDI4 issue21*/
            gScartCtx.scartRoutingMode = AV_LOOPTHROUGH_MODE;
        }
        else    {
            /*NDS issue21 has a problem when AV_LOOPTHROUGH_MODE_SUPPORTED is not supported. In this case,
            init status is AV_SOURCE_MODE_SUPPORTED*/
            gScartCtx.scartRoutingMode = AV_SOURCE_MODE;
            
            BCMSCART_P_SetScartPin8();
            /*FB indicate absentRGB for both VCR/TV SCART in init*/
            BCMSCART_P_SetScartPin16();
        }

        /*TV_SCART vformat capability*/
        gScartCtx.capabilities.TV_SCART |= scartConfig->TvScart.bVandRgb?
            SCART_V_COMPOSITE_AND_RGB_SUPPORTED:AV_OUTPUT_DEVICE_NOT_FITTED;
        gScartCtx.capabilities.TV_SCART |= scartConfig->TvScart.bVonly?
            SCART_V_COMPOSITE_ONLY_SUPPORTED:AV_OUTPUT_DEVICE_NOT_FITTED;
        gScartCtx.capabilities.TV_SCART |= scartConfig->TvScart.bVandYc?
            SCART_V_COMPOSITE_AND_Y_C_SUPPORTED:AV_OUTPUT_DEVICE_NOT_FITTED;
        gScartCtx.capabilities.TV_SCART |= scartConfig->TvScart.bVYC?
            SCART_V_Y_C_SUPPORTED:AV_OUTPUT_DEVICE_NOT_FITTED;
        /*VCR_SCART vformat capability*/
        gScartCtx.capabilities.VCR_SCART |= scartConfig->VcrScart.bVandRgb?
            SCART_V_COMPOSITE_AND_RGB_SUPPORTED:AV_OUTPUT_DEVICE_NOT_FITTED;
        gScartCtx.capabilities.VCR_SCART |= scartConfig->VcrScart.bVonly?
            SCART_V_COMPOSITE_ONLY_SUPPORTED:AV_OUTPUT_DEVICE_NOT_FITTED;
        gScartCtx.capabilities.VCR_SCART |= scartConfig->VcrScart.bVandYc?
            SCART_V_COMPOSITE_AND_Y_C_SUPPORTED:AV_OUTPUT_DEVICE_NOT_FITTED;
        gScartCtx.capabilities.VCR_SCART |= scartConfig->VcrScart.bVYC?
            SCART_V_Y_C_SUPPORTED:AV_OUTPUT_DEVICE_NOT_FITTED;
        
    }

    if(scartConfig->AnalogOutput.bRfSupported){
        /*RF init by HDI4 issue21*/
        BDBG_ERR(("RF is supported"));
        gScartCtx.capabilities.RF_OUT |= AV_SOURCE_MODE_SUPPORTED;
        if(scartConfig->AnalogOutput.bRfLoopThruSupported){
            BDBG_MSG(("RF loopthru is supported"));
            gScartCtx.capabilities.RF_OUT |= AV_LOOPTHROUGH_MODE_SUPPORTED;
        }
        if(scartConfig->AnalogOutput.bRfBothSupported){
            gScartCtx.capabilities.RF_OUT |= AV_BOTH_MODES_SUPPORTED;
        }
#if    NEXUS_NUM_RFM_OUTPUTS
        gScartCtx.channelNumber = 3;
        /* RFM will set the video standard from the video output type for video*/
        gScartCtx.hRfm = platformConfig.outputs.rfm[0];
        /* Grab the RFM output connector */
        gScartCtx.rfmOutput = NEXUS_Rfm_GetAudioConnector(gScartCtx.hRfm);
        /*HDI4 issue21 says that RF audio also shoud be muted at init().*/
        gScartCtx.bRfAudioMute = TRUE;
        NEXUS_Rfm_GetSettings(gScartCtx.hRfm, &rfmSettings);
        rfmSettings.muted = gScartCtx.bRfAudioMute;
        rfmSettings.volume = DEFAULT_RFM_VOLUME;
        NEXUS_Rfm_SetSettings(gScartCtx.hRfm, &rfmSettings);
#endif
    }

    hdiStatus = CORESetSDAnalogOutCapabilities(&(gScartCtx.capabilities));
    if (hdiStatus) {
        BDBG_ERR(("Error setting capabilities"));
    }

    return hdiStatus;
}

/****************************************************************************
    Set the analog routing mode. Spec says we should complete a valid route
    request even if the other route has an error and causes us to return an
    error code. 
    
    If we encounter a parameter error, return immediately
****************************************************************************/
HDI_STATUS 
HDISetAVRoutingMode(AV_ROUTING_MODES scart_routing_mode, AV_ROUTING_MODES rf_routing_mode)
{
    HDI_STATUS hdiStatusRf = OK;
    HDI_STATUS hdiStatusScart = OK;

    BSPCFG_FEATURE_CHECK(Scart);
    BSPCFG_FEATURE_CHECK(HDISetAVRoutingMode);

    BDBG_MSG(("HDISetAVRoutingMode: %d %d", scart_routing_mode, rf_routing_mode));
    
    /*Check if there are any params error*/
    if ((rf_routing_mode < AV_LOOPTHROUGH_MODE) || (rf_routing_mode > AV_BOTH_MODES)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }
    if ((scart_routing_mode < AV_LOOPTHROUGH_MODE) || (scart_routing_mode > AV_BOTH_MODES)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }
#if    NEXUS_NUM_RFM_OUTPUTS
    /* Check if the specified RF routing mode is supported */
    if(gScartCtx.capabilities.RF_OUT != AV_OUTPUT_DEVICE_NOT_FITTED){
        /*RF RoutMode*/
        switch (rf_routing_mode) {
            case AV_BOTH_MODES:
                if (gScartCtx.capabilities.RF_OUT & AV_BOTH_MODES) {
                    /* If we support RF loop through, enable it here */
                } else {
                    hdiStatusRf = FEATURE_NOT_SUPPORTED;
                }

            break;
            case AV_LOOPTHROUGH_MODE:

                if (gScartCtx.bRfOutEnabled == TRUE) {
                    /* If RF out is enabled, turn it off */
                    hdiStatusRf = BCMSCART_P_EnableRfmOutput(FALSE);
                }

                if (gScartCtx.capabilities.RF_OUT & AV_LOOPTHROUGH_MODE) {
                    /* If we support RF loop through, enable it here */
                } else {
                    hdiStatusRf = FEATURE_NOT_SUPPORTED;
                }
            break;
            case AV_SOURCE_MODE:
                if (gScartCtx.capabilities.RF_OUT & AV_SOURCE_MODE_SUPPORTED) {
                    hdiStatusRf = BCMSCART_P_EnableRfmOutput(TRUE);
                } else {
                    hdiStatusRf = FEATURE_NOT_SUPPORTED;
                }
            break;
            default:
            hdiStatusRf = BERR_TRACE(PARAMETER_ERROR);
        }
    }
#endif

    /* Do SCART routing */
    if((gScartCtx.capabilities.TV_SCART != AV_OUTPUT_DEVICE_NOT_FITTED) ||
        (gScartCtx.capabilities.VCR_SCART != AV_OUTPUT_DEVICE_NOT_FITTED))    {
        /*SCART RoutMode*/
        switch (scart_routing_mode) {
            case AV_BOTH_MODES:
            case AV_LOOPTHROUGH_MODE:
                if ((gScartCtx.capabilities.TV_SCART & AV_LOOPTHROUGH_MODE_SUPPORTED) && 
                (gScartCtx.capabilities.VCR_SCART & AV_LOOPTHROUGH_MODE_SUPPORTED)) {
                    /* If we supported VCR SCART->TV loopthrough, enable it here */
                } else {
                    hdiStatusScart = FEATURE_NOT_SUPPORTED;
                }
            break;
            case AV_SOURCE_MODE:
                if ((gScartCtx.capabilities.TV_SCART & AV_SOURCE_MODE_SUPPORTED) || 
                    (gScartCtx.capabilities.VCR_SCART & AV_SOURCE_MODE_SUPPORTED)) {

                    if (gScartCtx.capabilities.TV_SCART & AV_SOURCE_MODE_SUPPORTED) {
                        /* Enable source mode over the TV SCART connector */
                    }

                    if (gScartCtx.capabilities.VCR_SCART & AV_SOURCE_MODE_SUPPORTED) {
                        /* Enable source mode over the VCR SCART connector */
                    }
                    /* Output enable, set scartpin8 and 16 with saved params*/
                    BCMSCART_P_ChangeVideoFormat();
                    BCMSCART_P_SetScartPin8();
                    BCMSCART_P_SetScartPin16();
                    
                } else {
                    hdiStatusScart = FEATURE_NOT_SUPPORTED;
                }
            break;
            default:
            hdiStatusScart = BERR_TRACE(PARAMETER_ERROR);
        }
    }

    /* If RF routing mode isn't okay, return now with status */
    if (hdiStatusRf != OK) {
        return BERR_TRACE(hdiStatusRf);
    }

    /* RF routing mode was okay */
    if (hdiStatusScart != OK) {
        /* Only return status if SCART is fitted */
        if (gScartCtx.capabilities.TV_SCART & ~AV_OUTPUT_DEVICE_NOT_FITTED) {
            return BERR_TRACE(hdiStatusScart);
        }
    }

    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISetRFModulatorFrequency (ULONG vision_carrier)
{
#if    NEXUS_NUM_RFM_OUTPUTS
    uint32_t ch3_freq;
    uint32_t ch4_freq;
    NEXUS_RfmSettings   rfmSettings;
    const BSPCFG_VideoConfig * pVideoConfig;
    uint32_t    Count;
    uint8_t     FoundIt;

    BSPCFG_FEATURE_CHECK(Scart);
    BSPCFG_FEATURE_CHECK(HDISetRFModulatorFrequency);

    BDBG_MSG(("HDISetRFModulatorFrequency: %d", vision_carrier));
    
    if ((vision_carrier < HDI_MIN_CARRIER_FREQ) ||
        (vision_carrier > HDI_MAX_CARRIER_FREQ)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    BSPCFG_GetVideoConfig(&pVideoConfig);
    Count = 0;
    FoundIt = false;
    ch3_freq = 0;
    ch4_freq = 0;

    while ((!FoundIt) && (pVideoConfig->videoStandards[Count] != -1))
    {
        if (pVideoConfig->videoStandards[Count] == CS_PAL_BG)     
        {
            /* PAL B/G */
            ch3_freq = PAL_CH3_FREQUENCY;
            ch4_freq = PAL_CH4_FREQUENCY;
            FoundIt = true;         
        }
        else
        if (pVideoConfig->videoStandards[Count] == CS_NTSC_M)     
        {
            ch3_freq = NTSC_CH3_FREQUENCY;
            ch4_freq = NTSC_CH4_FREQUENCY;
            FoundIt = true;
        }       
        Count++;
    }

    if (!FoundIt) {
        return BERR_TRACE(HARDWARE_RESTRICTION);
    }

    if ((vision_carrier != ch3_freq) && (vision_carrier != ch4_freq)) {
        return BERR_TRACE(HARDWARE_RESTRICTION);
    } 

     /* Set RFM to the specified frequency */
    if (vision_carrier == ch3_freq) {
        gScartCtx.channelNumber = 3;
    } else {
        gScartCtx.channelNumber = 4;
    }

    BDBG_MSG(("Setting output channel: %d", gScartCtx.channelNumber));

    NEXUS_Rfm_GetSettings(gScartCtx.hRfm, &rfmSettings);
    rfmSettings.channel =   gScartCtx.channelNumber;
    NEXUS_Rfm_SetSettings(gScartCtx.hRfm, &rfmSettings);

    return OK;
#else
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
#endif
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISetScartPin8 (SCART_PIN8_LEVELS vcr_pin8_level, SCART_PIN8_LEVELS tv_pin8_level)
{
    BSPCFG_FEATURE_CHECK(Scart);
    BSPCFG_FEATURE_CHECK(HDISetScartPin8);

    BDBG_MSG(("HDISetScartPin8: %d %d", vcr_pin8_level, tv_pin8_level));

    if ((vcr_pin8_level < PIN_8_INACTIVE) || (vcr_pin8_level > ASPECT_RATIO_16_9)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }
    if ((tv_pin8_level < PIN_8_INACTIVE) || (tv_pin8_level > ASPECT_RATIO_16_9)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }
    /*Save pin8 level to be used in HDISetAVRoutingMode*/
    gScartCtx.vcrScartPin8 = vcr_pin8_level;        
    gScartCtx.tvScartPin8 = tv_pin8_level;

    /* Change pin8 only in AV_SOURCE_MODE*/
    if(gScartCtx.scartRoutingMode == AV_SOURCE_MODE){
        BCMSCART_P_SetScartPin8();
    }
    

    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISetScartVideoFormat (SCART_VIDEO_FORMATS vcr_video_format, SCART_VIDEO_FORMATS tv_video_format)
{
    const BSPCFG_ScartConfig *scartConfig;

    BSPCFG_FEATURE_CHECK(Scart);
    BSPCFG_FEATURE_CHECK(HDISetScartVideoFormat);
    
    BDBG_MSG(("HDISetScartVideoFormat: %d %d", vcr_video_format, tv_video_format));
    
    if ((vcr_video_format < V_COMPOSITE_AND_RGB) || (vcr_video_format > V_Y_C)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }
    
    if ((tv_video_format < V_COMPOSITE_AND_RGB) || (tv_video_format > V_Y_C)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    BSPCFG_GetScartConfig(&scartConfig);

    if(gScartCtx.capabilities.VCR_SCART != AV_OUTPUT_DEVICE_NOT_FITTED){
        /*Check if output setting is supported for VCR_SCART*/
        switch(vcr_video_format){
            case V_COMPOSITE_AND_RGB:
                if(scartConfig->VcrScart.bVandRgb == false)
                    return BERR_TRACE(HARDWARE_RESTRICTION);
                gScartCtx.vcrPresentRGB = true;
            break;

            case V_COMPOSITE_ONLY:
                if(scartConfig->VcrScart.bVonly == false)
                    return BERR_TRACE(HARDWARE_RESTRICTION);
                gScartCtx.vcrPresentRGB = false;
            break;

            case V_COMPOSITE_AND_Y_C:
                if(scartConfig->VcrScart.bVandYc == false)
                    return BERR_TRACE(HARDWARE_RESTRICTION);
                gScartCtx.vcrPresentRGB = false;
            break;

            case V_Y_C:
                if(scartConfig->VcrScart.bVYC == false)
                    return BERR_TRACE(HARDWARE_RESTRICTION);
                gScartCtx.vcrPresentRGB = false;
            break;

            default:
                return BERR_TRACE(PARAMETER_ERROR);
            break;
        }
    }    else    {
        /*vcr_video_format is invalid. Not to make any confusion at BCMSCART_P_ChangeVideoFormat*/
        vcr_video_format = tv_video_format;
        gScartCtx.vcrPresentRGB = false;
    }

    if(gScartCtx.capabilities.TV_SCART != AV_OUTPUT_DEVICE_NOT_FITTED){
        /*Check if output setting is supported for TV_SCART*/
        switch(tv_video_format){
            case V_COMPOSITE_AND_RGB:
                if(scartConfig->TvScart.bVandRgb == false)
                    return BERR_TRACE(HARDWARE_RESTRICTION);
                gScartCtx.tvPresentRGB = true;
            break;

            case V_COMPOSITE_ONLY:
                if(scartConfig->TvScart.bVonly == false)
                    return BERR_TRACE(HARDWARE_RESTRICTION);
                gScartCtx.tvPresentRGB = false;
            break;

            case V_COMPOSITE_AND_Y_C:
                if(scartConfig->TvScart.bVandYc == false)
                    return BERR_TRACE(HARDWARE_RESTRICTION);
                gScartCtx.tvPresentRGB = false;
            break;

            case V_Y_C:
                if(scartConfig->TvScart.bVYC == false)
                    return BERR_TRACE(HARDWARE_RESTRICTION);
                gScartCtx.tvPresentRGB = false;
            break;

            default:
                return BERR_TRACE(PARAMETER_ERROR);
            break;
        }
    }    else    {
        /*tv_video_format is invalid. Not to make any confusion at BCMSCART_P_ChangeVideoFormat*/
        tv_video_format = vcr_video_format;
        gScartCtx.tvPresentRGB = false;
    }
    
    /*Save video_format to be used in HDISetAVRoutingMode*/
    gScartCtx.vcrScartformat = vcr_video_format;
    gScartCtx.tvScartformat = tv_video_format;

    /* Change ouput and FB only in AV_SOURCE_MODE*/
    if(gScartCtx.scartRoutingMode == AV_SOURCE_MODE){
        BCMSCART_P_ChangeVideoFormat();
        BCMSCART_P_SetScartPin16();
    }
    

    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISetIRReceiverPower (BOOLEAN state)
{
    BSPCFG_FEATURE_CHECK(Scart);
    BSPCFG_FEATURE_CHECK(HDISetIRReceiverPower);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISelectAnalogueOutput(BOOLEAN enabled)
{
    BSPCFG_FEATURE_CHECK(Scart);
    BSPCFG_FEATURE_CHECK(HDISelectAnalogueOutput);

    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMSCART_AddAudioInput(NEXUS_AudioInput audioInput)
{
#if    NEXUS_NUM_RFM_OUTPUTS
    if(gScartCtx.capabilities.RF_OUT == AV_OUTPUT_DEVICE_NOT_FITTED){
        /*No effect. Just go on without stop*/
        return OK;
    }
    
    if (gScartCtx.bRfmAttached == TRUE) {
        /* No state change */
        return OK;
    }
    
    gScartCtx.bRfmAttached = TRUE;
    NEXUS_AudioOutput_AddInput(gScartCtx.rfmOutput, audioInput);
#endif
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMSCART_RemoveAudioInput(NEXUS_AudioInput audioInput)
{
#if    NEXUS_NUM_RFM_OUTPUTS
    if(gScartCtx.capabilities.RF_OUT == AV_OUTPUT_DEVICE_NOT_FITTED){
        /*No effect. Just go on without stop*/
        return OK;
    }
    
    if (gScartCtx.bRfmAttached == FALSE) {
        /* No state change */
        return OK;
    }
    
    gScartCtx.bRfmAttached = FALSE;
    NEXUS_AudioOutput_RemoveInput(gScartCtx.rfmOutput, audioInput);
#endif
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMSCART_SetAudioMute(BOOLEAN mute)
{
#if    NEXUS_NUM_RFM_OUTPUTS
    NEXUS_Error err;
    HDI_STATUS status = OK;
    NEXUS_RfmSettings rfmSettings;

    if(gScartCtx.capabilities.RF_OUT == AV_OUTPUT_DEVICE_NOT_FITTED){
        /*No effect. Just go on without stop*/
        return OK;
    }

    if ((mute != TRUE) && (mute != FALSE)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }
    
    if (gScartCtx.bRfAudioMute == mute) {
        /* State hasn't changed -- nothing to do */
        return OK;
    }
    
    /* Store the mute state whether or not RFM is enabled */
    gScartCtx.bRfAudioMute = mute;

    /* If the RF output isn't enabled, we don't need to set the mute state. This 
       will happen when RFM is enabled.
    */    
    if (gScartCtx.bRfOutEnabled == FALSE) {
        return OK;
    }
    
    NEXUS_Rfm_GetSettings(gScartCtx.hRfm, &rfmSettings);
    rfmSettings.muted = mute;
    err = NEXUS_Rfm_SetSettings(gScartCtx.hRfm, &rfmSettings);
    if (err != NEXUS_SUCCESS) {
        err = BERR_TRACE(err);
        status = NOT_OK;
    }

    return status;
#else
    return OK;
#endif
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMSCART_EnableVideo(BOOLEAN bEnable)
{

    if(gScartCtx.capabilities.VCR_SCART == AV_OUTPUT_DEVICE_NOT_FITTED &&
        gScartCtx.capabilities.TV_SCART == AV_OUTPUT_DEVICE_NOT_FITTED){
        /*No effect. Just go on without stop*/
        return OK;
    }
     BDBG_MSG(("BCMSCART_EnableVideo (%d)", bEnable));

     if(gScartCtx.videoEnabled == bEnable){
         return OK;
     }
    
    if(bEnable){
        if(gScartCtx.scartRGBEnbled == true){
            BCMSCART_P_EnableScartRGB(true);
        }
        if(gScartCtx.scartYCEnabled == true)    {
            BCMSCART_P_EnableScartYC(true);
        }    
    }else{
        if(gScartCtx.scartRGBEnbled == true){
            BCMSCART_P_EnableScartRGB(false);
        }
        if(gScartCtx.scartYCEnabled == true)    {
            BCMSCART_P_EnableScartYC(false);
        }    
    }
    gScartCtx.videoEnabled = bEnable;
    return OK;
}
/****************************************************************************
    STATIC FUNCTIONS
****************************************************************************/

/****************************************************************************
****************************************************************************/
#if    NEXUS_NUM_RFM_OUTPUTS
static HDI_STATUS 
BCMSCART_P_EnableRfmOutput(BOOLEAN enabled)
{
    NEXUS_RfmSettings rfmSettings;

    if(gScartCtx.capabilities.RF_OUT == AV_OUTPUT_DEVICE_NOT_FITTED){
        /*No effect. Just go on without stop*/
        return OK;
    }

    BDBG_MSG(("BCMSCART_P_EnableRfmOutput (%d)", enabled));

    if (enabled != gScartCtx.bRfOutEnabled){
        NEXUS_Rfm_GetSettings(gScartCtx.hRfm, &rfmSettings);
        if (enabled) {
            /* Adding this connection results in calls to 
            BRFM_EnableRfOutput, BVDC_Display_SetRfmConfiguration */
            NEXUS_Display_AddOutput(g_BspCfgHandles.hSdDisplay, 
                                        NEXUS_Rfm_GetVideoConnector(gScartCtx.hRfm));
            rfmSettings.muted = gScartCtx.bRfAudioMute;
        } else {
            /* Removing this connection results in calls to 
            BRFM_DisableRfOutput BVDC_Display_SetRfmConfiguration */
            NEXUS_Display_RemoveOutput(g_BspCfgHandles.hSdDisplay, 
                                            NEXUS_Rfm_GetVideoConnector(gScartCtx.hRfm));
            rfmSettings.muted = TRUE;
        }
        NEXUS_Rfm_SetSettings(gScartCtx.hRfm, &rfmSettings);
        gScartCtx.bRfOutEnabled = enabled;
    }
    return OK;
}
#endif

/****************************************************************************
****************************************************************************/
static void
BCMSCART_P_OpenScartGpio(void)
{
    const BSPCFG_ScartConfig *scartConfig;
    NEXUS_GpioSettings gpioOpenSettings;

    BSPCFG_GetScartConfig(&scartConfig);

    NEXUS_Gpio_GetDefaultSettings(NEXUS_GpioType_eStandard, &gpioOpenSettings);
    gpioOpenSettings.mode = NEXUS_GpioMode_eOutputPushPull;

    gScartCtx.hGpioVcrArc = NULL;
    gScartCtx.hGpioVcrInactive = NULL;
    gScartCtx.hGpioVcrFB = NULL;
    gScartCtx.hGpioTvArc = NULL;
    gScartCtx.hGpioTvInactive = NULL;
    gScartCtx.hGpioTvFB = NULL;
    
    /*Gpio initial value was set by HDI4 issue21*/
    if(scartConfig->Gpio.vcrArc != BSPCFG_GPIO_NOT_USED){
        /*Don't care*/
        BSPCFG_Pinmux_SetAlternative(scartConfig->Gpio.vcrArc, 0);
        gpioOpenSettings.value = scartConfig->Gpio.arc4_3;
        gScartCtx.hGpioVcrArc = NEXUS_Gpio_OpenAux(scartConfig->Gpio.vcrArc, &gpioOpenSettings);
    }

    if(scartConfig->Gpio.vcrInactive != BSPCFG_GPIO_NOT_USED){
        /*Inactive*/
        BSPCFG_Pinmux_SetAlternative(scartConfig->Gpio.vcrInactive, 0);
        gpioOpenSettings.value = scartConfig->Gpio.inActive;
        gScartCtx.hGpioVcrInactive = NEXUS_Gpio_OpenAux(scartConfig->Gpio.vcrInactive, &gpioOpenSettings);
    }

    if(scartConfig->Gpio.vcrFB != BSPCFG_GPIO_NOT_USED){
        /*AbsentRGB*/
        BSPCFG_Pinmux_SetAlternative(scartConfig->Gpio.vcrFB, 0);
        gpioOpenSettings.value = scartConfig->Gpio.absentRGB;
        gScartCtx.hGpioVcrFB =     NEXUS_Gpio_OpenAux(scartConfig->Gpio.vcrFB, &gpioOpenSettings);
    }

    if(scartConfig->Gpio.tvArc != BSPCFG_GPIO_NOT_USED){
        /*Don't care*/
        BSPCFG_Pinmux_SetAlternative(scartConfig->Gpio.tvArc, 0);
        gpioOpenSettings.value = scartConfig->Gpio.arc4_3;
        gScartCtx.hGpioTvArc =     NEXUS_Gpio_OpenAux(scartConfig->Gpio.tvArc, &gpioOpenSettings);
    }

    if(scartConfig->Gpio.tvInactive != BSPCFG_GPIO_NOT_USED){
        /*Inactive*/
        BSPCFG_Pinmux_SetAlternative(scartConfig->Gpio.tvInactive, 0);
        gpioOpenSettings.value = scartConfig->Gpio.inActive;
        gScartCtx.hGpioTvInactive = NEXUS_Gpio_OpenAux(scartConfig->Gpio.tvInactive, &gpioOpenSettings);
    }

    if(scartConfig->Gpio.tvFB != BSPCFG_GPIO_NOT_USED){
        /*AbsentRGB*/
        BSPCFG_Pinmux_SetAlternative(scartConfig->Gpio.tvFB, 0);
        gpioOpenSettings.value = scartConfig->Gpio.absentRGB;
        gScartCtx.hGpioTvFB = NEXUS_Gpio_OpenAux(scartConfig->Gpio.tvFB, &gpioOpenSettings);
    }
}


/****************************************************************************
****************************************************************************/
static void
BCMSCART_P_ChangeVideoFormat(void)
{
    BDBG_MSG(("BCMSCART_P_ChangeVideoFormat: VCR = %d, TV = %d\n", 
        gScartCtx.vcrScartformat, gScartCtx.tvScartformat));
    /*Dac out from chip is common for both vcr and tv*/
    if(gScartCtx.tvScartformat == V_COMPOSITE_AND_RGB || 
        gScartCtx.vcrScartformat == V_COMPOSITE_AND_RGB){
        /*Enable REG and CVBS*/
        if(gScartCtx.videoEnabled){
            if(gScartCtx.scartRGBEnbled == false){
                BCMSCART_P_EnableScartRGB(true);
            }
            if(gScartCtx.scartYCEnabled == true)    {
                BCMSCART_P_EnableScartYC(false);
            }
        }
        gScartCtx.scartRGBEnbled = true;
        gScartCtx.scartYCEnabled = false;
    }
    else if(gScartCtx.tvScartformat == V_COMPOSITE_ONLY ||
        gScartCtx.vcrScartformat == V_COMPOSITE_ONLY){
        /*Enable only CVBS*/
        if(gScartCtx.videoEnabled){
            if(gScartCtx.scartRGBEnbled == true){
                BCMSCART_P_EnableScartRGB(false);
            }
            if(gScartCtx.scartYCEnabled == true)    {
                BCMSCART_P_EnableScartYC(false);
            }
        }
        gScartCtx.scartRGBEnbled = false;
        gScartCtx.scartYCEnabled = false;
    }
    else if(gScartCtx.tvScartformat == V_COMPOSITE_AND_Y_C ||
        gScartCtx.vcrScartformat == V_COMPOSITE_AND_Y_C){
        /*Enable Y/C and CVBS*/
        if(gScartCtx.videoEnabled){
            if(gScartCtx.scartRGBEnbled == true){
                BCMSCART_P_EnableScartRGB(false);
            }
            if(gScartCtx.scartYCEnabled == false){
                BCMSCART_P_EnableScartYC(true);
            }
        }
        gScartCtx.scartRGBEnbled = false;
        gScartCtx.scartYCEnabled = true;
    }
    else if(gScartCtx.tvScartformat == V_Y_C ||
        gScartCtx.vcrScartformat == V_Y_C){
        /*Enable only Y/C*/
        if(gScartCtx.videoEnabled){
            if(gScartCtx.scartRGBEnbled == true){
                BCMSCART_P_EnableScartRGB(false);
            }
            if(gScartCtx.scartYCEnabled == false){
                BCMSCART_P_EnableScartYC(true);
            }
        }
        gScartCtx.scartRGBEnbled = false;
        gScartCtx.scartYCEnabled = true;
    }
    else
    {
        BERR_TRACE(PARAMETER_ERROR);
    }
}

/****************************************************************************
****************************************************************************/
static void
BCMSCART_P_SetScartPin8(void)
{
    const BSPCFG_ScartConfig *scartConfig;
    NEXUS_GpioSettings acrSettings, inactivSettings;

    BDBG_MSG(("BCMSCART_P_SetScartPin8: VCR= %d, TV = %d",
        gScartCtx.vcrScartPin8, gScartCtx.tvScartPin8));

    BSPCFG_GetScartConfig(&scartConfig);

    if(scartConfig->bHasScartChip){
        /*Nothing implemented*/
    }
    else    {
        /*Gpio controls Scart pin8*/
        if(gScartCtx.capabilities.VCR_SCART != AV_OUTPUT_DEVICE_NOT_FITTED){
            /*If VCR_SCART is supported*/
            if(gScartCtx.hGpioVcrArc){
                NEXUS_Gpio_GetSettings(gScartCtx.hGpioVcrArc, &acrSettings);
            }
            if(gScartCtx.hGpioVcrInactive){
                NEXUS_Gpio_GetSettings(gScartCtx.hGpioVcrInactive, &inactivSettings);
            }
            switch(gScartCtx.vcrScartPin8)
            {
                case PIN_8_INACTIVE:
                    inactivSettings.value = scartConfig->Gpio.inActive;
                    /*Don't care about ARC*/
                break;

                case ASPECT_RATIO_4_3:
                    acrSettings.value = scartConfig->Gpio.arc4_3;
                    inactivSettings.value = scartConfig->Gpio.active;
                break;

                case ASPECT_RATIO_16_9:
                    acrSettings.value = scartConfig->Gpio.arc16_9;
                    inactivSettings.value = scartConfig->Gpio.active;
                break;

                default:
                    acrSettings.value = scartConfig->Gpio.arc4_3;
                    inactivSettings.value = scartConfig->Gpio.active;
                break;
            }
            if(gScartCtx.hGpioVcrArc){
                NEXUS_Gpio_SetSettings(gScartCtx.hGpioVcrArc, &acrSettings);
            }
            if(gScartCtx.hGpioVcrInactive){
                NEXUS_Gpio_SetSettings(gScartCtx.hGpioVcrInactive, &inactivSettings);
            }
        }

        if(gScartCtx.capabilities.TV_SCART != AV_OUTPUT_DEVICE_NOT_FITTED){
            /*If TV_SCART is supported*/
            if(gScartCtx.hGpioTvArc){
                NEXUS_Gpio_GetSettings(gScartCtx.hGpioTvArc, &acrSettings);
            }
            if(gScartCtx.hGpioTvInactive){
                NEXUS_Gpio_GetSettings(gScartCtx.hGpioTvInactive, &inactivSettings);
            }
            switch(gScartCtx.tvScartPin8)
            {
                case PIN_8_INACTIVE:
                    inactivSettings.value = scartConfig->Gpio.inActive;
                    /*Don't care about ARC*/
                break;

                case ASPECT_RATIO_4_3:
                    acrSettings.value = scartConfig->Gpio.arc4_3;
                    inactivSettings.value = scartConfig->Gpio.active;
                break;

                case ASPECT_RATIO_16_9:
                    acrSettings.value = scartConfig->Gpio.arc16_9;
                    inactivSettings.value = scartConfig->Gpio.active;
                break;

                default:
                    acrSettings.value = scartConfig->Gpio.arc4_3;
                    inactivSettings.value = scartConfig->Gpio.active;
                break;
            }
            if(gScartCtx.hGpioTvArc){
                NEXUS_Gpio_SetSettings(gScartCtx.hGpioTvArc, &acrSettings);
            }
            if(gScartCtx.hGpioTvInactive){
                NEXUS_Gpio_SetSettings(gScartCtx.hGpioTvInactive, &inactivSettings);
            }
        }
    }
}

/****************************************************************************
****************************************************************************/
static void
BCMSCART_P_SetScartPin16(void)
{
    const BSPCFG_ScartConfig *scartConfig;
    NEXUS_GpioSettings FBSettings;

    BDBG_MSG(("BCMSCART_P_SetScartPin16: VCR= %d, TV = %d",
        gScartCtx.vcrPresentRGB, gScartCtx.tvPresentRGB));

    BSPCFG_GetScartConfig(&scartConfig);

    if(scartConfig->bHasScartChip){
        /*Nothing implemented*/
    }
    else
    {
        /*Gpio controls Scart pin16*/
        if(gScartCtx.capabilities.VCR_SCART != AV_OUTPUT_DEVICE_NOT_FITTED){
            /*If VCR_SCART is supported*/
            if(gScartCtx.hGpioVcrFB){
                NEXUS_Gpio_GetSettings(gScartCtx.hGpioVcrFB, &FBSettings);
            }
            FBSettings.value = gScartCtx.vcrPresentRGB?scartConfig->Gpio.presentRGB:scartConfig->Gpio.absentRGB;
            if(gScartCtx.hGpioVcrFB){
                NEXUS_Gpio_SetSettings(gScartCtx.hGpioVcrArc, &FBSettings);
            }
        }

        if(gScartCtx.capabilities.TV_SCART != AV_OUTPUT_DEVICE_NOT_FITTED){
            /*If TV_SCART is supported*/
            if(gScartCtx.hGpioTvFB){
                NEXUS_Gpio_GetSettings(gScartCtx.hGpioTvFB, &FBSettings);
            }
            FBSettings.value = gScartCtx.tvPresentRGB?scartConfig->Gpio.presentRGB:scartConfig->Gpio.absentRGB;
            if(gScartCtx.hGpioTvFB){
                NEXUS_Gpio_SetSettings(gScartCtx.hGpioTvFB, &FBSettings);
            }
        }
    }
}

/****************************************************************************
****************************************************************************/
static void
BCMSCART_P_EnableScartRGB(BOOLEAN rgbEnable)
{
    NEXUS_PlatformConfiguration platformConfig;
    const BSPCFG_VideoConfig * pVideoConfig;

    BDBG_MSG(("BCMSCART_P_EnableScartRGB: %x", rgbEnable));
    
    BSPCFG_GetVideoConfig(&pVideoConfig);
    NEXUS_Platform_GetConfiguration(&platformConfig);
    
    if(rgbEnable)
    {
        NEXUS_ComponentOutputSettings componentCfg;
        /*Component setting is first and then add it to display*/
        NEXUS_ComponentOutput_GetSettings(platformConfig.outputs.component[0], &componentCfg);
        componentCfg.type = NEXUS_ComponentOutputType_eRGB;
        componentCfg.dacs.RGB.dacRed = pVideoConfig->Dac.R;
        componentCfg.dacs.RGB.dacGreen = pVideoConfig->Dac.G;
        componentCfg.dacs.RGB.dacBlue = pVideoConfig->Dac.B;
        NEXUS_ComponentOutput_SetSettings(platformConfig.outputs.component[0], &componentCfg);
        
        NEXUS_Display_AddOutput(g_BspCfgHandles.hSdDisplay, 
            NEXUS_ComponentOutput_GetConnector(platformConfig.outputs.component[0]));
    }
    else
    {
        NEXUS_Display_RemoveOutput(g_BspCfgHandles.hSdDisplay, 
            NEXUS_ComponentOutput_GetConnector(platformConfig.outputs.component[0]));
    }
}

/****************************************************************************
****************************************************************************/
static void
BCMSCART_P_EnableScartYC(BOOLEAN ycEnable)
{
#if    NEXUS_NUM_SVIDEO_OUTPUTS

    NEXUS_PlatformConfiguration platformConfig;
    const BSPCFG_VideoConfig * pVideoConfig;

    BDBG_MSG(("BCMVIDEO_EnableScartCVBS: %x", ycEnable));

    BSPCFG_GetVideoConfig(&pVideoConfig);
    NEXUS_Platform_GetConfiguration(&platformConfig);

    if(ycEnable)
    {
        NEXUS_SvideoOutputSettings svideoCfg;
        /*Svideo setting is first and then add it to display*/
        NEXUS_SvideoOutput_GetSettings(platformConfig.outputs.svideo[0],  &svideoCfg);
        svideoCfg.dacY = pVideoConfig->Dac.Y;
        svideoCfg.dacC = pVideoConfig->Dac.C;
        NEXUS_SvideoOutput_SetSettings(platformConfig.outputs.svideo[0],  &svideoCfg);
        NEXUS_Display_AddOutput(g_BspCfgHandles.hSdDisplay, 
            NEXUS_SvideoOutput_GetConnector(platformConfig.outputs.svideo[0]));
    }
    else
    {
        NEXUS_Display_RemoveOutput(g_BspCfgHandles.hSdDisplay, 
            NEXUS_SvideoOutput_GetConnector(platformConfig.outputs.svideo[0]));
    }
#endif
}

