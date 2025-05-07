/************************************************************
*  Copyright (c) 1995  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 1.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmaudio.c
*  Author              :  John Wood
*  Originated          :  17/01/96 16:07:21
*
*  Description         :  Audio Component control and monitoring
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.31  $$Author:   rameshbabup  $$Date:   Jul 11 2007 19:38:44  $
*
******************************************************************************/
/*ANSI includes */
#include <stdio.h>
#include <string.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif


/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdiscart.h"
#include "hdievent.h"
#include "hdidemux.h"
#include "hdisectn.h"
#include "shim_ip.h"
#include "hdishim_av.h"

/* XTV includes */
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "apiinit.h"
#include "apisienq.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"
#include "apigui.h"
#include "apiprov.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Intermodule includes*/
#include "xt_t048.h"
#include "coretask.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"  /* changed from sienq_ca.h bpw */
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "dvb.h"
#include "plbsvm.h"
#include "coredbg.h"
#include "core_cfg.h"
#include "ed_edid.h"
#include "drv_adapt.h"
#include "hdtv.h"
#include "audiodecoder.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "compctrl.h"
#include "file_hdl.h"
#include "servctrl.h"
#include "svmopctl.h"
#include "svmevent.h"
#include "svmaudio.h"
#include "cmi_cmm.h"
#include "svmcontext.h"

#ifdef ENABLE_DAI_SDK_SESSION
#include "api_dai_sdk.h"
#endif

/* To support service volume adjustment */
typedef enum volume_adjust_mode
{
    NORMAL_VOLUME,  /* No service volume adjustment by bouquet */
    PENDING_NORMAL, /* Will stop volume adjustment on next service change */
    ADJUST_VOLUME   /* If present in bouquet, pass volume adjustment to drivers */
} VOLUME_ADJUST_MODE;

static VOLUME_ADJUST_MODE audio_adjust_mode = NORMAL_VOLUME;

/*CQ 980273:Digital Dolby Plus audio pass through for digital audio ports*/
static DIGITAL_AUDIO_SOURCES f_IEC958_audio_result;

static HDI_STATUS StartAudio(MODULE *self);
static HDI_STATUS StopAudio(MODULE *self);
static HDI_STATUS SetAudioPid(MODULE *self);
static BOOLEAN IsPidValidAudio(MODULE *self);

HDI_STATUS HDIPlaySoundFile(AUDIO_TYPE audio_type, UBYTE *audio_sample,
                             ULONG number_of_bytes, ULONG event_qualifier);
HDI_STATUS HDIStopSoundFile(void);

/*setting the dafualt values */
static DIGITAL_AUDIO_PORT_INFO f_audio_port_info[MAX_AUDIO_OUTPUT_FORMAT]=
{
    { FALSE,
      (DIGITAL_AUDIO_OUTPUT_TYPE)HDMI_OUTPUT,
      DIGITAL_AUDIO_FORMAT_NO_SUPPORT,
      DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF,
      DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF,
      {0,0},
      FALSE
    },
    { FALSE,
      (DIGITAL_AUDIO_OUTPUT_TYPE)IEC958_OUTPUT,
      DIGITAL_AUDIO_FORMAT_NO_SUPPORT,
      DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF,
      DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF,
      { 0,0 },
      FALSE
    }
};

/************************************************
*
*   AC3 Audio
*
************************************************/
/****************************
 * External global variables
 ****************************/
 extern STATUS UpdateAudioPref(LANG_PREF preference,ISO639 *lang);

/* Semaphore to protect data accessed by Service Monitor and Application tasks */
OS_EVENT *ac3_api_sem;


/***************************
 * Local (global) variables
 ***************************/

/* Used to record what audio decoder support is provided by the hardware */
static BOOLEAN          f_dd_decoder_supported = FALSE;
static OPMODE_SUPPORT   f_dd_opmode_switching  = OPMODE_SWITCHABLE_NONE;
static IEC958_SUPPORT   f_iec958SupportProvided = NO_IEC958;

/* Used to record audio preferences. Defaults are HDI defaults */
static DOLBYDIGITAL_STATUS  f_dd_enable_status = DD_PREFERRED;
static DOLBYDIGITAL_OPMODE  f_dd_operational_mode = OPMODE_RF;
static IEC958_OUTPUT_PREF   f_iec958OutputPref = DECODED_PCM_PREF;
BOOLEAN f_audio_interface_status =FALSE;

/* used to store the volume compensation value extracted from the descriptor 0x83 ( BAT / SDT)*/
static BYTE f_vol_adjust = 0;
static struct ComponentControl f_audio_control =
{
   SetAudioPid,
   StartAudio,
   StopAudio,
   IsPidValidAudio
};
static struct DecodeStatus decode_status =
{
    ComponentRunning,
    ComponentNotRunning
};

static struct UpdateMethods f_update_audio_methods[XC_MAX_NUM_CONSUMERS];
static struct ModuleMethods f_audio_methods[XC_MAX_NUM_CONSUMERS];
static LANGUAGE_DATA f_audio_language_data[XC_MAX_NUM_CONSUMERS];
static struct AudioData f_audio_data[XC_MAX_NUM_CONSUMERS];
#ifdef ENABLE_AUTO_EDID_SUPPORT
static EDID_AUDIO_FORMAT GetEdidAudioFormatForClientPref(_in_ USHORT pref);
static STATUS SetDigitalAudioOutputPreference(_in_ DIGITAL_AUDIO_OUTPUT_TYPE audio_output ,_in_ DIGITAL_AUDIO_FORMAT_PREFERNCE audio_preference);
#endif

/* AUDIO DATA MODULE */
static MODULE f_audio_module[XC_MAX_NUM_CONSUMERS];

/*******************************************************************************
 *
 *  Function Name : InitSVMAudioModule
 *  Description   : Used to initialise Audio module in SVM
 *  Arguments     : None
 *  Modifies      : f_audio_module
 *  Returns       : Nothing
 *
 ******************************************************************************/
void InitSVMAudioModule(void)
{
    UBYTE module_indx;

    LANGUAGE_DATA audio_language_data =
    {
        {NULL_LANGUAGE},
        DEFAULT_LANG,
        {STANDARD_NONE,SUBTITLE_TYPE_NONE},
        {NULL_LANGUAGE},
        COMPONENT_OVERRIDE_SELECTION_NONE,
        {INVALID_LANGUAGE_INDEX}
    };

    for (module_indx= 0; module_indx< XC_MAX_NUM_CONSUMERS; module_indx++)
    {
        /*Populate Audio Data structure in Audio module*/
        f_audio_language_data[module_indx]  = audio_language_data;
        f_audio_data[module_indx].ac3_pid   = NOT_PRESENT;
        f_audio_data[module_indx].ac3_type  = NO_AUDIO;
        f_audio_data[module_indx].language_data = &f_audio_language_data[module_indx];
        f_audio_module[module_indx].extra_module_data.audio_data = &f_audio_data[module_indx];

        /*Populate Audio module methods*/
        f_update_audio_methods[module_indx].Pids = UpdatePid;
        f_update_audio_methods[module_indx].pids.GetDefault = GetAudioLanguagePid;
        f_update_audio_methods[module_indx].pids.Get        = GetAudioLanguagePid;
        f_audio_methods[module_indx].Disable   = DisableModule;
        f_audio_methods[module_indx].update    = &f_update_audio_methods[module_indx];
        f_audio_methods[module_indx].control   = &f_audio_control;
        f_audio_methods[module_indx].status    = &decode_status;
        f_audio_module[module_indx].method = &f_audio_methods[module_indx];

        f_audio_module[module_indx].type = CT_AUDIO;
        f_audio_module[module_indx].running_status = CS_NOT_RUNNING;
        f_audio_module[module_indx].pdc = NULL;
        f_audio_module[module_indx].current_es_pid = NOT_PRESENT;
        f_audio_module[module_indx].waiting_running_timeout = AUDIO_RUNNING_MAX_WAIT;
        f_audio_module[module_indx].stream_type = MPEG_2_AUDIO;
        f_audio_module[module_indx].component_tag = 0;
        f_audio_module[module_indx].api_component_enabled = (UBYTE)TRUE;
        f_audio_module[module_indx].timer_id = NULL_TIMER;
    }
}

/*******************************************************************************
 *
 *  Function Name : GetSVMAudioModule
 *  Description   : Returns pointer to Audio module corresponding to module_indx
 *  Arguments     : module_indx
 *  Modifies      : None
 *  Returns       : MODULE *
 *
 ******************************************************************************/
MODULE * GetSVMAudioModule (UBYTE module_indx)
{
    /* This interface shall only be called during svmtask init*/
    MODULE *audio_module = NULL;

    if(module_indx < XC_MAX_NUM_CONSUMERS)
    {
        audio_module = &f_audio_module[module_indx];
    }
    return audio_module;
}

/*******************************************************************************
 *
 *  Function Name : GetPreferedAudioPid
 *  Description   : extracts  pid of the Audio stream if any
 *
 *  Parameters    : In: ptr to section, out ptr to audio_pid & component_tag,
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void GetPreferedAudioPid(XCONNECTION xconnection, UBYTE *section, USHORT *audio_pid)
{
    GetPreferedAudioLanguagePid(xconnection,section,audio_pid);
}

/*******************************************************************************
 *
 *  Function Name : SetDolbyDigitalDecoderSupport
 *  Description   : Used to set the state of the dolby digital decoder
 *                  supported flag
 *  Arguments     : supported, TRUE if DD decoder supported
 *                             FALSE if DD decoder not supported
 *  Modifies      : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/

void SetDolbyDigitalDecoderSupport(BOOLEAN supported)
{
    /* This is set once at initialisation, so no need to protect access with
     * ac3_api_sem semaphore.
     */
    f_dd_decoder_supported = supported;
}


/*******************************************************************************
 *
 *  Function Name : GetDolbyDigitalDecoderSupport
 *  Description   : Used to get the state of the dolby digital decoder
 *                  supported flag
 *  Arguments     : None
 *  Modifies      : None
 *  Returns       : TRUE if DD decoder supported else FALSE
 *
 ******************************************************************************/

BOOLEAN GetDolbyDigitalDecoderSupport(void)
{
    /* This is set once at initialisation, so no need to protect access with
     * ac3_api_sem semaphore.
     */
    return (f_dd_decoder_supported);
}

/*******************************************************************************
 *
 *  Function Name : SetDDOperationalModeSwitchingSupport
 *  Description   : Used to set the state of the dolby digital decoder
 *                  operational mode switching supported flag
 *  Arguments     : TRUE if DD decoder operatiopnal mode switching supported
 *                  FALSE if DD decoder swiching is not supported
 *  Modifies      : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/

void SetDDOperationalModeSwitchingSupport(OPMODE_SUPPORT supported)
{
    /* This is set once at initialisation, so no need to protect access with
     * ac3_api_sem semaphore.
     */
    f_dd_opmode_switching = supported;
}

/*******************************************************************************
 *
 *  Function Name : GetDDOperationalModeSwitchingSupport
 *  Description   : Used to get the state of the dolby digital decoder
 *                  operational mode switching supported flag
 *  Arguments     : None
 *  Modifies      : None
 *  Returns       : TRUE if DD decoder operational mode switching
 *                  is supported else FALSE
 *
 ******************************************************************************/

OPMODE_SUPPORT GetDDOperationalModeSwitchingSupport(void)
{
    /* This is set once at initialisation, so no need to protect access with
     * ac3_api_sem semaphore.
     */
    return (f_dd_opmode_switching);
}
/*******************************************************************************
 *
 *  Function Name : SetAudioPortInfo
 *  Description   : To set the port info details for the selected output(HDMI/SPDIF)
 *  Arguments     : port_info- Other function call with the desired output to set to the global structure.
 *  Modifies      : None
 *  Returns       : None
 *
 ******************************************************************************/
void SetAudioPortInfo(DIGITAL_AUDIO_PORT_INFO port_info)
{
    AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAudioPortInfo", "Settign the audio info port"));
    switch(port_info.output_type)
    {
        case DIGITAL_AUDIO_HDMI_OUTPUT:
            memcpy(&f_audio_port_info[DIGITAL_AUDIO_HDMI_OUTPUT],&port_info,sizeof(DIGITAL_AUDIO_PORT_INFO));
            break;
        case DIGITAL_AUDIO_IEC958_OUTPUT:
            memcpy(&f_audio_port_info[DIGITAL_AUDIO_IEC958_OUTPUT],&port_info,sizeof(DIGITAL_AUDIO_PORT_INFO));
            break;
        default:
            break;
    }
}

/*******************************************************************************
 *
 *  Function Name : GetAudioPortInfo
 *  Description   : To get the port info details for the selected output(HDMI/SPDIF)
 *  Arguments     : port_info- Other function calls with the desired output to get to the global structure.
 *                  output_type- calls with the outputtype(HDMI/SPDIF )to gets its values stored
 *  Modifies      : None
 *  Returns       : None
 *
 ******************************************************************************/
void GetAudioPortInfo(DIGITAL_AUDIO_OUTPUT_TYPE output_type,DIGITAL_AUDIO_PORT_INFO *audio_port_info)
{
    AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetAudioPortInfo", "Getting the audio info port details"));
    if((output_type == DIGITAL_AUDIO_HDMI_OUTPUT) || (output_type == DIGITAL_AUDIO_IEC958_OUTPUT))
    {
        memcpy(audio_port_info,&f_audio_port_info[output_type],sizeof(DIGITAL_AUDIO_PORT_INFO ));
    }

}



/*******************************************************************************
 *
 *  Function Name : SetIEC958Support
 *  Description   : Used to record what IEC 958 support is provided
 *  Arguments     : iec958Support - iec958 output support provided
 *  Modifies      : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/

void SetIEC958Support(IEC958_SUPPORT iec958Support)
{
    /* This is set once at initialisation, so no need to protect access with
     * ac3_api_sem semaphore.
     */
    f_iec958SupportProvided = iec958Support;
}


/*******************************************************************************
 *
 *  Function Name : GetIEC958Support
 *  Description   : Used to get what IEC 958 support is provided
 *  Arguments     : None
 *  Modifies      : None
 *  Returns       : IEC958 supported provided by the hardware
 *
 ******************************************************************************/

IEC958_SUPPORT GetIEC958Support(void)
{
    /* This is set once at initialisation, so no need to protect access with
     * ac3_api_sem semaphore.
     */
    return (f_iec958SupportProvided);
}

/*******************************************************************************
 *
 *  Function Name : GetDolbyDigitalEnableStatus
 *  Description   : Used to get what Dolby Digital selection scheme is in use
 *  Arguments     : None
 *  Modifies      : None
 *  Returns       : Dolby Digital Selection Status
 *                  DD_PREFERRED, DD_NOT_PREFERRED, DD_NEVER, DD_ONLY
 *
 ******************************************************************************/

DOLBYDIGITAL_STATUS GetDolbyDigitalEnableStatus(void)
{
    DOLBYDIGITAL_STATUS dd_status;
    UBYTE err;

    OSSemPend(ac3_api_sem, 0, &err);
    dd_status = f_dd_enable_status;
    OSSemPost(ac3_api_sem);

    return (dd_status);
}


/*******************************************************************************
 *
 *  Function Name : SetDolbyDigitalEnableStatus
 *  Description   : Used to set what Dolby Digital selection scheme is in use
 *  Arguments     : Dolby Digital Selection Status :
 *                  DD_PREFERRED, DD_NOT_PREFERRED, DD_NEVER, DD_ONLY
 *  Modifies      : None
 *  Returns       : None
 *
 ******************************************************************************/

void SetDolbyDigitalEnableStatus(DOLBYDIGITAL_STATUS dd_status)
{
    UBYTE err;

    OSSemPend(ac3_api_sem, 0, &err);
    f_dd_enable_status = dd_status;
    OSSemPost(ac3_api_sem);

    return;
}

/*******************************************************************************
 *
 *  Function Name : GetDigitalAudioInterfaceCapab
 *  Description   : This is to know if new audio interface is supported by HDI or not. If not Old interface is executed.
 *  Arguments     :
 *
 *  Modifies      : None
 *  Returns       : None
 *
 ******************************************************************************/
BOOLEAN GetDigitalAudioInterfaceCapab(void)
{
    UBYTE err;
    BOOLEAN return_value = FALSE;

    OSSemPend(ac3_api_sem, 0, &err);
    return_value = f_audio_interface_status;
    OSSemPost(ac3_api_sem);

    return return_value;

}

/*******************************************************************************
 *
 *  Function Name : SetDigitalAudioInterfaceCapab
 *  Description   : This is set accordingly, TRUE if  New audio interface and FASLE if Old interface.
 *  Arguments     :
 *
 *  Modifies      : None
 *  Returns       : None
 *
 ******************************************************************************/
void SetDigitalAudioInterfaceCapab(BOOLEAN audointerface)
{
    UBYTE err;

    OSSemPend(ac3_api_sem, 0, &err);
    f_audio_interface_status = audointerface;
    OSSemPost(ac3_api_sem);

}

/*******************************************************************************
 *
 *  Function Name : GetDolbyDigitalOperationalMode
 *  Description   : Used to get Dolby Digital operational mode
 *  Arguments     : None
 *  Modifies      : None
 *  Returns       : Dolby Digital Operational mode
 *                          OPMODE_LINE_MONO, OPMODE_LINE_STEREO, OPMODE_RF
 *
 ******************************************************************************/

DOLBYDIGITAL_OPMODE GetDolbyDigitalOperationalMode (void)
{
    DOLBYDIGITAL_OPMODE dd_opmode;
    UBYTE err;

    OSSemPend(ac3_api_sem, 0, &err);
    dd_opmode = f_dd_operational_mode;
    OSSemPost(ac3_api_sem);

    return (dd_opmode);
}


/*******************************************************************************
 *
 *  Function Name : SetDolbyDigitalOperationalMode
 *  Description   : Used to set Dolby Digital Opeational mode
 *  Arguments     : Dolby Digital Operational mode :
 *                          OPMODE_LINE_MONO, OPMODE_LINE_STEREO, OPMODE_RF
 *  Modifies      : None
 *  Returns       : None
 *
 ******************************************************************************/

void SetDolbyDigitalOperationalMode    (DOLBYDIGITAL_OPMODE dd_opmode)
{
    UBYTE err;

    OSSemPend(ac3_api_sem, 0, &err);
    f_dd_operational_mode= dd_opmode;
    OSSemPost(ac3_api_sem);

    return;
}
/*******************************************************************************
 *
 *  Function Name : SetIEC958OutputPref
 *  Description   : Used to set the IEC958 output user preference
 *  Arguments     : iec958Pref - IEC 958 output preference
 *  Modifies      : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/

void SetIEC958OutputPref(IEC958_OUTPUT_PREF iec958Pref)
{
    UBYTE err;

    OSSemPend(ac3_api_sem, 0, &err);
    f_iec958OutputPref= iec958Pref;
    OSSemPost(ac3_api_sem);
}


/*******************************************************************************
 *
 *  Function Name : GetIEC958OutputPref
 *  Description   : Used to get the IEC958 output user preference
 *  Arguments     : None
 *  Modifies      : iec958Pref - IEC 958 output preference
 *  Returns       : None
 *
 ******************************************************************************/

void GetIEC958OutputPref(IEC958_OUTPUT_PREF* iec958Pref)
{
    UBYTE err;

    OSSemPend(ac3_api_sem, 0, &err);
    *iec958Pref = f_iec958OutputPref;
    OSSemPost(ac3_api_sem);
}

/*******************************************************************************
 *
 *  Function Name : DetermineAudioDecoderSupport
 *  Description   : Called by the Service Monitor at initialisation to
 *                  determine if Dolby Digital is supported and
 *                  what IEC 958 support is provided.
 *
 *  Parameters    : None
 *  Changes       : Records if Dolby Digital decoder is present and
 *                  what IEC958 support is provided
 *  Returns       : None
 *
 ******************************************************************************/

void DetermineAudioDecoderSupport(void)
{
    HDI_STATUS status_rf = FEATURE_NOT_SUPPORTED;
    HDI_STATUS status_stereo = FEATURE_NOT_SUPPORTED;
    HDI_STATUS status_mono = FEATURE_NOT_SUPPORTED;
    HDI_STATUS status = NOT_OK;

    DIGITAL_AUDIO_PORT_INFO audio_iec958_info,audio_hdmi_info;
    ac3_api_sem = OSSemCreate(1);

    /*  Determine if a dolby digital decoder is present by attempting to set the downmixing type to ENHANCE_RF,
    *  the HDI default.
    */
    AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DetermineAudioDecoderSupport", "Calling HDISetDolbyDigitalOpMode with ENHANCE_LINE_STEREO"));
    status_stereo = HDISetDolbyDigitalOpMode (ENHANCE_LINE_STEREO);
    if (status_stereo != FEATURE_NOT_SUPPORTED)
    {
        /* Dolby digital decoder is supported */
        SetDolbyDigitalDecoderSupport(TRUE);
        /* Check if operational mode switchable */
       AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DetermineAudioDecoderSupport", "Calling HDISetDolbyDigitalOpMode with ENHANCE_LINE_MONO"));
        status_mono =  HDISetDolbyDigitalOpMode (ENHANCE_LINE_MONO);
       AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DetermineAudioDecoderSupport", "Calling HDISetDolbyDigitalOpMode with ENHANCE_RF"));
        status_rf = HDISetDolbyDigitalOpMode (ENHANCE_RF);
    }
    else
    {
        /* Dolby digital decoder NOT supported */
        SetDolbyDigitalDecoderSupport(FALSE);
    }
    /* If switching is supported, check for options that are supported */
    if ((status_rf == OK) && (status_mono == OK) && (status_stereo == OK))
    {
        SetDDOperationalModeSwitchingSupport(OPMODE_SWITCHABLE_ALL);
    }
    else if ((status_rf == OK) && (status_stereo == OK))
    {
        SetDDOperationalModeSwitchingSupport(OPMODE_SWITCHABLE_STEREO_RF);
    }
    else if ((status_mono == OK) && (status_stereo == OK))
    {
        SetDDOperationalModeSwitchingSupport(OPMODE_SWITCHABLE_STEREO_MONO);
    }
    else if ((status_rf == OK) && (status_mono == OK))
    {
        SetDDOperationalModeSwitchingSupport(OPMODE_SWITCHABLE_MONO_RF);
    }
    else
    {
        SetDDOperationalModeSwitchingSupport(OPMODE_SWITCHABLE_NONE);
    }

    AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DetermineAudioDecoderSupport", "Calling HDISetDigitalAudioSourceXt with UNDECODED_AC3"));

    /* Determine if multiple audio API's are supported  .If it returns FEATURE_NOT_SUPPORTED the old audio API's are called*/
    status = HDISetDigitalAudioSourceXt((DEVICE_NO)0,(DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_IEC958_OUTPUT, UNDECODED_AC3);

    if(status == FEATURE_NOT_SUPPORTED)
    {
        /*set the new interface(multiple audio) support to  false*/
        SetDigitalAudioInterfaceCapab(FALSE);
    }
    else
    {
        /*set the new interface(multiple audio) support to  true*/
        SetDigitalAudioInterfaceCapab(TRUE);

        GetAudioPortInfo(DIGITAL_AUDIO_IEC958_OUTPUT,&audio_iec958_info);

        if ( status == OK )
        {
            /*  Successfully set data source to undecoded AC3. This must mean that the IEC 958 supports
            *  a switchable source. Record this and set it back to the HDI default of decoded PCM
            */
            audio_iec958_info.output_format = DIGITAL_AUDIO_FORMAT_SWITCHABLE;
            SetAudioPortInfo(audio_iec958_info);

            /*Set back to default PCM*/
            AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DetermineAudioDecoderSupport", "Calling HDISetDigitalAudioSourceXt with DECODED_PCM"));
            status = HDISetDigitalAudioSourceXt((DEVICE_NO)0,(DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_IEC958_OUTPUT, DECODED_PCM);
        }
        else if ( status == HARDWARE_RESTRICTION )
        {
            /* This means that the IEC 958 output is fixed to decoded PCM */
            audio_iec958_info.output_format = DIGITAL_AUDIO_FORMAT_FIXED_PCM;
            SetAudioPortInfo(audio_iec958_info);
        }
        else
        {
            /* This means that an IEC 958 output is not supported or there has been an error */
            audio_iec958_info.output_format = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
            SetAudioPortInfo(audio_iec958_info);
        }

         /* Determine what HDMI support is provided i.e. none. fixed to decoded PCM or switchable */
        status = HDISetDigitalAudioSourceXt((DEVICE_NO)0,(DIGITAL_AUDIO_OUTPUT) DIGITAL_AUDIO_HDMI_OUTPUT, UNDECODED_AC3);
        GetAudioPortInfo(DIGITAL_AUDIO_HDMI_OUTPUT,&audio_hdmi_info);

        if ( status == OK )
        {
            /*  Successfully set data source to undecoded AC3. This must mean that the HDMI_OUTPUT supports
            *  a switchable source. Record this and set it back to the HDI default of decoded PCM
            */
            audio_hdmi_info.output_format = DIGITAL_AUDIO_FORMAT_SWITCHABLE;
            SetAudioPortInfo(audio_hdmi_info);

            AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DetermineAudioDecoderSupport", "Calling HDISetDigitalAudioSourceXt with DECODED_PCM"));
            status = HDISetDigitalAudioSourceXt((DEVICE_NO)0,(DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_HDMI_OUTPUT, DECODED_PCM);
        }
        else if ( status == HARDWARE_RESTRICTION )
        {
            /* This means that the HDMI_OUTPUT output is fixed to decoded PCM */
            audio_hdmi_info.output_format = DIGITAL_AUDIO_FORMAT_FIXED_PCM;
            SetAudioPortInfo(audio_hdmi_info);
        }
        else
        {
            /* This means that an HDMI_OUTPUT output is not supported or there has been an error */
            audio_hdmi_info.output_format = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
            SetAudioPortInfo(audio_hdmi_info);
        }
    }

    /* Determine what IEC 958 support is provided i.e. none. fixed to decoded PCM or switchable */
    status = HDISetIEC958AudioSourceXt((DEVICE_NO)0, UNDECODED_AC3);

    if ( status == OK )
    {
        /*  Successfully set data source to undecoded AC3. This must mean that the IEC 958 supports
        *  a switchable source. Record this and set it back to the HDI default of decoded PCM
        */
        SetIEC958Support(SWITCHABLE);

        AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DetermineAudioDecoderSupport", "Calling HDISetIEC958AudioSourceXt with DECODED_PCM"));
        status = HDISetIEC958AudioSourceXt((DEVICE_NO)0, DECODED_PCM);
    }
    else if ( status == HARDWARE_RESTRICTION )
    {
        /* This means that the IEC 958 output is fixed to decoded PCM */
        SetIEC958Support(FIXED_PCM);
    }
    else
    {
        /* This means that an IEC 958 output is not supported or there has been an error */
        SetIEC958Support(NO_IEC958);
    }
}

/*******************************************************************************
 *
 *  Function Name : SetAudioPids
 *  Description   : sets audio pids
 *
 *  Parameters    : In: ptr to MODULE
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
static HDI_STATUS SetAudioPid(MODULE *self)
{
    ESDESC es_desc, ac3_es_desc;
    HDI_STATUS status  = NOT_OK;
    USHORT service_id;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    UBYTE stream_type = MPEG_2_AUDIO;
    UBYTE aac_type = 0;
    UBYTE ac3_type = 0;
    BYTE left_level = 0;
    BYTE right_level= 0;
    SERVICE_REF service_reference;
    BYTE max_level = 0;
    BYTE min_level = 0;
    BOOLEAN balance = FALSE;
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
#endif

    EnquireAudioLimits(&min_level,&max_level, &balance);

    /* This should be 0 if not set */
    f_vol_adjust = 0;

    /*
    * First check to see if the extra bouquet has been set.
    */
    if (audio_adjust_mode == ADJUST_VOLUME)
    {
        /*
         * Need the current service reference
         */
        GetCurrentServiceRef(self->pdc->cons.pcc,&service_reference);


        #ifdef VOLUME_COMPENSATION_SDT
            status = GetSDTVolumeAdjust(&service_reference, &f_vol_adjust);
        #else
            status = GetBatVolumeAdjust(core_config_params.volume_bouquet,
                                        &service_reference,
                                        &f_vol_adjust);
        #endif

        #ifdef CORE_IEX_DBG
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAudioPid","f_vol_adjust=%d,%d", f_vol_adjust, OSTimeGet()));
        #endif

        (void)GetCurrentVolume(&left_level,&right_level);

        AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAudioPid", "SDT_Volume_Adjust[%d] Left[%d] Right[%d]", f_vol_adjust,left_level,right_level));
        f_vol_adjust = f_vol_adjust / 10;


        /* The following two statements introduced as a check to ensure that the  vaolume is always within the range
           even when the adjust value + current volume results in a value that is out of range*/

        left_level =  GetComputedAudioVolumeAdjust(left_level, min_level, max_level);
        right_level = GetComputedAudioVolumeAdjust(right_level, min_level, max_level);

        AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAudioPid", "Audio Levels -> Left[%d] Right[%d]", left_level, right_level));
        (void)HDISetAudioLevels(left_level,right_level);

    }
    else if (audio_adjust_mode == PENDING_NORMAL)
    {
       /*
        * EPG has disabled adjustment, but we wait until the next channel
        * change before updating drivers (this avoids sudden 'jumps'
        * in the audio volume).
        */
        (void)HDISetAudioLevels((BYTE)0,(BYTE)0);
        audio_adjust_mode = NORMAL_VOLUME;
    }

    es_desc.es_pid = self->current_es_pid;

    if (self->pdc)
    {
        if (self->pdc->cons.pcc)
        {
            if (self->pdc->cons.pcc->pprod)
            {

                service_id = XCGetServiceId(self->pdc->cons.pcc);
                xconnection = self->pdc->cons.pcc->xconnection;

                STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetAudioPid",
                                                "for service ID[%x]",
                                                service_id));

                status = ExtractStreamTypeFromPid(service_id, &stream_type, &aac_type, &ac3_type, self->current_es_pid, xconnection);
                AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAudioPid", "Pid %d stat %d", es_desc.es_pid , status));
                if(status == OK)
                {
                    XCGetLock();
                    self->stream_type = stream_type;
                    XCFreeLock();
                }


                STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetAudioPid",
                                                "Stream type[%x] ES PID[%x]",
                                                stream_type, self->current_es_pid));
            }
        }
    }

    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]SetAudioPid", "stream_type 0x%x, aac_type 0x%x", stream_type, aac_type));

    if (stream_type == STREAM_ATSC_AC3)
    {
        es_desc.type = ESD_AUDIO_AC3;
    }
    else if (stream_type == STREAM_ATSC_AC3_PLUS)
    {
        es_desc.type = ESD_AUDIO_DOLBY_PLUS;
    }
    else if(stream_type == STREAM_PRIVATE_DATA)
    {
        if(ac3_type == (UBYTE)DT_AC3_PLUS_DVB_AUDIO_STREAM)
        {
            es_desc.type = ESD_AUDIO_DOLBY_PLUS;
        }
        else if(ac3_type == (UBYTE)DT_AC3_DVB_AUDIO_STREAM)
        {
            es_desc.type = ESD_AUDIO_AC3;
        }
    }
    else if (stream_type == MPEG_4_AUDIO)
    {
        es_desc.type = ESD_AUDIO_MPEG4;
    }
    else if (stream_type == MPEG_4_AAC_AUDIO)
    {
        switch(aac_type)
        {
            case HE_AAC_AUDIO_SINGLE_MONO:
            case HE_AAC_AUDIO_STEREO:
            case HE_AAC_AUDIO_SURROUND:
            case HE_AAC_VISUAL_IMPAIRED:
            case HE_AAC_HARD_OF_HEARING:
            case HE_AAC_MIXED_SUPPLEMENTARY:
            {
                es_desc.type = ESD_AUDIO_MPEG4_HE_AAC;
            }
            break;

            case HE_AAC_V2_STEREO:
            case HE_AAC_V2_VISUAL_IMPAIRED:
            case HE_AAC_V2_HARD_OF_HEARING:
            case HE_AAC_V2_MIXED_SUPPLEMENTARY:
            {
                es_desc.type = ESD_AUDIO_MPEG4_HE_AAC_V2;
            }
            break;

            default:
            {
                es_desc.type = ESD_AUDIO_MPEG4_HE_AAC;
            }
            break;
        }
    }
    else if (stream_type ==  MPEG_2_AAC_AUDIO)
    {
        switch(aac_type)
        {
            case HE_AAC_AUDIO_SINGLE_MONO:
            case HE_AAC_AUDIO_STEREO:
            case HE_AAC_AUDIO_SURROUND:
            case HE_AAC_VISUAL_IMPAIRED:
            case HE_AAC_HARD_OF_HEARING:
            case HE_AAC_MIXED_SUPPLEMENTARY:

            case HE_AAC_V2_STEREO:
            case HE_AAC_V2_VISUAL_IMPAIRED:
            case HE_AAC_V2_HARD_OF_HEARING:
            case HE_AAC_V2_MIXED_SUPPLEMENTARY:

            default:
            {
                es_desc.type = ESD_AUDIO_MPEG2_AAC;
            }
            break;
        }
    }
    else
    {
        es_desc.type = ESD_AUDIO;
    }

    /* If any audio clip file play is going on , stop it*/
    CheckAndStopAudioFilePlay();

    AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAudioPid", "Calling HDISetConsumerPidsXt pid = %d with type %d", es_desc.es_pid, es_desc.type));

    if ( (self->extra_module_data.audio_data->ac3_pid != NOT_PRESENT) && ( self->pdc ) && ( self->pdc->cons.pcc ) )
    {
        ac3_es_desc.es_pid = self->extra_module_data.audio_data->ac3_pid;
        /*CQ 980273:Digital Dolby Plus audio pass through for digital audio ports*/
        if(self->extra_module_data.audio_data->ac3_type==AC3_PLUS_AUDIO)
        {
            ac3_es_desc.type = ESD_AUDIO_DOLBY_PLUS;
        }
        else
        {
            ac3_es_desc.type = ESD_AUDIO_AC3;
        }

#ifdef ENABLE_DAI_SDK_SESSION
        (void)XCONN_GetDAISessionCallback(&callback);
        if((callback != NULL) && (self->pdc->cons.pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
        {
            data.xconn = xconnection;
            data.encoding_type = ac3_es_desc.type;
            data.stream_type = self->stream_type;
            data.es_pid = ac3_es_desc.es_pid;
            data.comp_type = CT_AUDIO;
            callback(E_XCONN_DAI_SESSION_EVENT_ON_COMP_SELECT, data);
        }
#endif

        /* BEGIN_IRIS_LIVE */
        /* PURPOSE: To notify XCONN event with selected component info */
#ifdef IRIS_LIVE
        XCON_IRIS_HandleCompSelect(self->pdc->cons.pcc, self->type,
                                ac3_es_desc.es_pid, ac3_es_desc.type,
                                self->stream_type);
#endif
        /* END_IRIS_LIVE */

#ifdef ENABLE_USBCAM_SUPPORT
       if(self->pdc->cons.pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
       {
            status = HDISetConsumerPidsUsbCamXt(self->pdc->cons.pcc->dev_no_usbcam, 1, &es_desc,USB_CAM_PLAY);
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAudioPid","pcc->dev_no_usbcam=%d status %d",self->pdc->cons.pcc->dev_no_usbcam,status));
       }
       else
#endif
       {
           /* CR 1273069 - IP PVR - Demux Sharing support */
            status = SetConsumerPids (self->pdc->cons.pcc->pdemux->demux_device.dev_no, xconnection, 1, &ac3_es_desc);
       }
    }
    if ( (self->current_es_pid != NOT_PRESENT) && ( self->pdc ) && ( self->pdc->cons.pcc ) )
    {
#ifdef ENABLE_DAI_SDK_SESSION
        (void)XCONN_GetDAISessionCallback(&callback);
        if((callback != NULL) && (self->pdc->cons.pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
        {
            data.xconn = xconnection;
            data.encoding_type = es_desc.type;
            data.stream_type = self->stream_type;
            data.es_pid = es_desc.es_pid;
            data.comp_type = CT_AUDIO;
            callback(E_XCONN_DAI_SESSION_EVENT_ON_COMP_SELECT, data);
        }
#endif

        /* BEGIN_IRIS_LIVE */
        /* PURPOSE: To notify XCONN event with selected component info */
#ifdef IRIS_LIVE
        XCON_IRIS_HandleCompSelect(self->pdc->cons.pcc, self->type,
                                es_desc.es_pid, es_desc.type,
                                self->stream_type);
#endif
        /* END_IRIS_LIVE */

#ifdef ENABLE_USBCAM_SUPPORT
       if(self->pdc->cons.pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
       {
             status = HDISetConsumerPidsUsbCamXt(self->pdc->cons.pcc->dev_no_usbcam, 1, &es_desc,USB_CAM_PLAY);
             XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAudioPid","pcc->dev_no_usbcam=%d status %d",
                     self->pdc->cons.pcc->dev_no_usbcam,status));
       }
       else
#endif
       {
           /* CR 1273069 - IP PVR - Demux Sharing support */
           status = SetConsumerPids (self->pdc->cons.pcc->pdemux->demux_device.dev_no, xconnection, 1, &es_desc);
        }
    }

    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]SetAudioPid", "stream_type 0x%x, aac_type 0x%x, return status %d", stream_type, aac_type, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : StartAudio
 *  Description   : starts audio
 *
 *  Parameters    : ptr to module
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
/*CQ 980273:Digital Dolby Plus audio pass through for digital audio ports*/
static HDI_STATUS StartAudio(MODULE *self)
{
    HDI_STATUS status = NOT_OK;
    DIGITAL_AUDIO_PORT_INFO audio_iec958_info, audio_hdmi_info;
    CONSUMER_DEV_TYPE cons_dev_type;
    CORE_CONNECTION *pcc = self->pdc->cons.pcc;
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
#endif

    /* BEGIN_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */
    /* PURPOSE: For SWESP, Mute AUDIO until FRAME_PRESENTED to avoid audio glitch */
    /* If LIVE via SWESP (memory injection to decoder), then we Mute AUDIO
       before starting decoder and Unmute after VIDEO FRAME_PRESENTED or
       AUDIO Running for Audio-Only services */
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_SWESP_FIX)
    AUDIO_STATUS     audio_status = { 0 };

    if (XCIsLiveSubstitutionAvailable(self->pdc->cons.pcc->xconnection))
    {
        /* In some cases audio decoder start called twise without stop
         * e.g when unblock the channel without stopping the decoder
         * this will mute audio and we don't get frame present event again.
         */
        if ( HDIGetAudioStatusXt( self->pdc->cons.cons_device.dev_no, &audio_status ) == OK)
        {
            if ( audio_status.state !=  AUDIO_RUNNING )
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                  "StartModule",
                                  "Forcing AUDIO Mute before StartDecoding"));

                SetDecoderForcedMute(TRUE);
            }
        }
    }
#endif /* FEATURE_DAI_SDK_SWESP || IRIS_LIVE_SWESP_FIX */
    /* END_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */

    /* If any audio clip file play is going on , stop it*/
    CheckAndStopAudioFilePlay();

    ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
    if (cons_dev_type == CDT_DECODER)
    {
        /* The ac3 pid would be present only for DD_AND_MPEG case and we will call HDISetDigitalAudioSourceXt().
           For all other cases, the es pid will be set in SelectAudioComponent() */
        if(self->extra_module_data.audio_data->ac3_pid != NOT_PRESENT)
        {
            if(TRUE == GetDigitalAudioInterfaceCapab())
            {
                GetAudioPortInfo(DIGITAL_AUDIO_HDMI_OUTPUT,&audio_hdmi_info);
                GetAudioPortInfo(DIGITAL_AUDIO_IEC958_OUTPUT,&audio_iec958_info);

                if((audio_hdmi_info.output_format != DIGITAL_AUDIO_FORMAT_NO_SUPPORT) &&
                   (audio_hdmi_info.output_inuse == TRUE))
                {
                    if ( audio_hdmi_info.user_pref_format == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF )
                    {
                        if(self->extra_module_data.audio_data->ac3_type == AC3_PLUS_AUDIO)
                        {
                            status = HDISetDigitalAudioSourceXt(self->pdc->cons.cons_device.dev_no,
                                                               (DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_HDMI_OUTPUT,
                                                                TRANSCODED_AC3);
                        }
                        else
                        {
                            status = HDISetDigitalAudioSourceXt(self->pdc->cons.cons_device.dev_no,
                                                               (DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_HDMI_OUTPUT,
                                                                PASS_THROUGH_AUDIO);
                        }
                        audio_hdmi_info.current_set_format = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF;
                    }
                    else if( audio_hdmi_info.user_pref_format == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF )
                    {
                        status = HDISetDigitalAudioSourceXt(self->pdc->cons.cons_device.dev_no,
                                                           (DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_HDMI_OUTPUT,
                                                            PASS_THROUGH_AUDIO);
                        if(self->extra_module_data.audio_data->ac3_type==AC3_PLUS_AUDIO)
                        {
                            audio_hdmi_info.current_set_format = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF;
                        }
                        else
                        {
                            audio_hdmi_info.current_set_format = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF;
                        }
                    }
                    SetAudioPortInfo(audio_hdmi_info);

                    status = HDIStartDigitalAudioXt(self->pdc->cons.cons_device.dev_no,
                                                       (DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_HDMI_OUTPUT );
                }

                if((audio_iec958_info.output_format != DIGITAL_AUDIO_FORMAT_NO_SUPPORT) &&
                   (audio_iec958_info.output_inuse == TRUE))
                {
                    if ( audio_iec958_info.user_pref_format == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF )
                    {
                        if(self->extra_module_data.audio_data->ac3_type == AC3_PLUS_AUDIO)
                        {
                            status = HDISetDigitalAudioSourceXt(self->pdc->cons.cons_device.dev_no,
                                            (DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_IEC958_OUTPUT,
                                            TRANSCODED_AC3);
                        }
                        else
                        {
                            status = HDISetDigitalAudioSourceXt(self->pdc->cons.cons_device.dev_no,
                                            (DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_IEC958_OUTPUT,
                                            PASS_THROUGH_AUDIO);
                        }
                    }
                    audio_iec958_info.current_set_format = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF;
                    SetAudioPortInfo(audio_iec958_info);

                    status = HDIStartDigitalAudioXt(self->pdc->cons.cons_device.dev_no,
                                                       (DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_IEC958_OUTPUT );
                }
            }
            else
            {

                /* If ac3 pid found set the audio source to UNDECODE_AC3 */
                if(self->extra_module_data.audio_data->ac3_type == AC3_AUDIO)
                {
                    status = HDISetIEC958AudioSourceXt(self->pdc->cons.cons_device.dev_no, PASS_THROUGH_AUDIO);
                    SetIEC958AudioSource(PASS_THROUGH_AUDIO);
                }
                else
                {
                    status = HDISetIEC958AudioSourceXt(self->pdc->cons.cons_device.dev_no, TRANSCODED_AC3);
                    SetIEC958AudioSource(TRANSCODED_AC3);
                }
                status = HDIStartIEC958AC3AudioXt(self->pdc->cons.cons_device.dev_no);
            }
        }
        /*For cases other than DD_AND_MPEG*/
        else
        {
            SetDigitalAudioPortConguration(self->pdc->cons.cons_device.dev_no);
        }
    }


    AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StartAudio", "Calling HDIStartAudioXt"));

    if(self->current_es_pid != NOT_PRESENT)
    {
        /* BEGIN_IRIS_LIVE_SWESP_FIX_DECODER_START_STOP_ORDER */
        /* PURPOSE: In SWESP, start decoders after ClockPrimed with VIDEO first */
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_SWESP_FIX)
        /* When SWESP enabled, dai-sdk will call HDIStartAudioXt on DAI services */
        if (!(XCIsLiveSubstitutionAvailable(self->pdc->cons.pcc->xconnection)))
        {
            status = HDIStartAudioXt(self->pdc->cons.cons_device.dev_no);
        }
        else
        {
            /* In SWEP platform, For DAI enabled service decoder start will be
             * called from IRIS-SDK. So keep status as OK to proceed further.
             */
            status = OK;
        }
#else
        status = HDIStartAudioXt(self->pdc->cons.cons_device.dev_no);
#endif
        /* END_IRIS_LIVE_SWESP_FIX_DECODER_START_STOP_ORDER */
    }

#ifdef ENABLE_DAI_SDK_SESSION
    if (OK == status)
    {
        (void)XCONN_GetDAISessionCallback(&callback);
        if ((callback != NULL) && (self->pdc->cons.pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
        {
            data.xconn = self->pdc->cons.pcc->xconnection;
            data.xconn_type = XCONNTYPE_LIVE_VIEWING;
            data.comp_type = self->type;
            data.comp_control = E_XCONN_DAI_SESSION_CONTROL_START;
            callback(E_XCONN_DAI_SESSION_EVENT_ON_COMP_CONTROL, data);
        }
    }
#endif /* ENABLE_DAI_SDK_SESSION */

    /* BEGIN_IRIS_LIVE */
    /* PURPOSE: XCONN event needed by IRIS-WRAPPER to start injection in SWESP/SWTSP */
#ifdef IRIS_LIVE
    if (OK == status)
    {
        XCON_IRIS_HandleStartDecoding(self->pdc->cons.pcc, self->type);
    }
#endif
    /* END_IRIS_LIVE */
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StopAudio
 *  Description   : stops audio
 *
 *  Parameters    :ptr to MODULE
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static HDI_STATUS StopAudio(MODULE *self)
{
    HDI_STATUS status = NOT_OK;
    DIGITAL_AUDIO_PORT_INFO audio_iec958_info, audio_hdmi_info;
    CORE_CONNECTION *pcc = self->pdc->cons.pcc;
    CONSUMER_DEV_TYPE cons_dev_type;

    AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StopAudio", "Calling HDIStopAudioXt"));

    ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
    if (cons_dev_type == CDT_DECODER)
    {
        /* If any audio clip file play is going on , stop it*/
        CheckAndStopAudioFilePlay();
    }

    status  = HDIStopAudioXt(self->pdc->cons.cons_device.dev_no);

    if (cons_dev_type == CDT_DECODER)
    {
    /* For DD_AND_MPEG preference case, if the user tunes to a service having both MPEG and AC3 audio for the required
       language, we would have set the digital output ports to UNDECODED_AC3 (in StartAudio()).Then if he tunes
       to a service having only MPEG audio, we need to reset the digital port to DECODED_PCM. This is done below.
       [Note: for all other preference cases, the digital port setting is handled in ConfigAudioOutput().Refer
       SelectAudioComponent(). Only DD_AND_MPEG case has a different flow.]*/
        if (DD_AND_MPEG == GetDolbyDigitalEnableStatus())
        {
            if(TRUE == GetDigitalAudioInterfaceCapab())
            {
                GetAudioPortInfo(DIGITAL_AUDIO_HDMI_OUTPUT,&audio_hdmi_info);
                GetAudioPortInfo(DIGITAL_AUDIO_IEC958_OUTPUT,&audio_iec958_info);

                if(audio_hdmi_info.output_format != DIGITAL_AUDIO_FORMAT_NO_SUPPORT  && audio_hdmi_info.output_inuse == TRUE)
                {
                    status = HDIStopDigitalAudioXt(self->pdc->cons.cons_device.dev_no, (DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_HDMI_OUTPUT);

                    status = HDISetDigitalAudioSourceXt(self->pdc->cons.cons_device.dev_no,
                                        (DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_HDMI_OUTPUT,
                                        DECODED_PCM);
                    audio_hdmi_info.current_set_format = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;
                    SetAudioPortInfo(audio_hdmi_info);
                }

                if(audio_iec958_info.output_format != DIGITAL_AUDIO_FORMAT_NO_SUPPORT && audio_iec958_info.output_inuse == TRUE)
                {
                    status = HDIStopDigitalAudioXt(self->pdc->cons.cons_device.dev_no, (DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_IEC958_OUTPUT);

                    status = HDISetDigitalAudioSourceXt(self->pdc->cons.cons_device.dev_no,
                                        (DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_IEC958_OUTPUT,
                                        DECODED_PCM);
                    audio_iec958_info.current_set_format = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;
                    SetAudioPortInfo(audio_iec958_info);
                }
            }
            else
            {
                status = HDIStopIEC958AC3AudioXt(self->pdc->cons.cons_device.dev_no);

                /* If ac3 audio is stopped then the audio source to UNDECODE_AC3 */
                status = HDISetIEC958AudioSourceXt(self->pdc->cons.cons_device.dev_no, DECODED_PCM);
                SetIEC958AudioSource(DECODED_PCM);

            }
        }
    }

    /* BEGIN_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */
    /* PURPOSE: For SWESP, Mute AUDIO until FRAME_PRESENTED to avoid audio glitch */
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_SWESP_FIX)
    /* For only DAI services which use LIVE via SWESP, AUDIO is Muted
     * before starting decoder. In case AUDIO is STOPPED before VIDEO
     * gets FRAME_PRESENTED, we need to remove the ForceMute flag so
     * that following non-DAI service jobs are not affected. Note that
     * SetDecoderForcedMute is a no-op if already in requested state. */
     if (XCIsLiveSubstitutionAvailable(self->pdc->cons.pcc->xconnection))
     {
         XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                           "StopAudio",
                           "Removing AUDIO ForcedMute flag on StopDecoding"));
         SetDecoderForcedMute(FALSE);
     }
#endif
    /* END_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ActionAudioLang
 *  Description   : A function to handle the audio language event
 *
 *  Parameters    : ptr to payload
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/

STATUS ActionAudioLang(void *payload)
{
    SVM_PL_CHOSEN_AUDIO_LANG *language;
    CORE_CONNECTION          *pcc;
    MODULE                   *audio_mod;
    /*ULive01708188: During FTI xconnection is not created. Store the preference in NVRAM and return OK*/
    STATUS                   status = OK;

    language = payload;
    (void)UpdateAudioPref(language->preference_level, &language->lang_selected);
    if(OK == XCGetDefaultContextPcc(&pcc))
    {
        audio_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_AUDIO];
        status = RequestNewLanguage(audio_mod, language->lang_selected, language->preference_level, INVALID_LANGUAGE_INDEX);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionSetAudioEncodingFormat
 *  Description   : A function to Set/Configure Decoder Encoding Format
 *
 *  Parameters    : ptr to payload
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/

STATUS ActionSetAudioEncodingFormat(void *payload)
{
    SVM_PL_SET_AUDIO_ENCODING_FORMAT *info = (SVM_PL_SET_AUDIO_ENCODING_FORMAT *)payload;
    CORE_CONNECTION            *pcc;
    MODULE                     *audio_mod;
    STATUS                     status = OK;
    DIGITAL_AUDIO_PORT_INFO audio_hdmi_info;
    if(OK == XCGetDefaultContextPcc(&pcc))
    {
        audio_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_AUDIO];
        status = HDISHIM_SetEncodingType(audio_mod->pdc->cons.cons_device.dev_no,info->encoding_format);
        GetAudioPortInfo(DIGITAL_AUDIO_HDMI_OUTPUT,&audio_hdmi_info);
        if(info->encoding_format == AUDIO_DECODER_ENCODED_AC3_PLUS) {
            status = HDISetDigitalAudioSourceXt(audio_mod->pdc->cons.cons_device.dev_no,(DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_HDMI_OUTPUT,
                                                                PASS_THROUGH_AUDIO);
            audio_hdmi_info.current_set_format = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF;
            SetAudioPortInfo(audio_hdmi_info);
            HDISetIEC958AudioSourceXt(audio_mod->pdc->cons.cons_device.dev_no, UNDECODED_AC3);
            SetIEC958AudioSource(UNDECODED_AC3);
        } else if(info->encoding_format == AUDIO_DECODER_ENCODED_AAC_ADTS) {
            status = HDISetDigitalAudioSourceXt(audio_mod->pdc->cons.cons_device.dev_no, (DIGITAL_AUDIO_OUTPUT)DIGITAL_AUDIO_HDMI_OUTPUT,
                                                                DECODED_PCM);
            audio_hdmi_info.current_set_format = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;
            SetAudioPortInfo(audio_hdmi_info);
            HDISetIEC958AudioSourceXt(audio_mod->pdc->cons.cons_device.dev_no, DECODED_PCM);
            SetIEC958AudioSource(DECODED_PCM);
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionOverrideAudioLang
 *  Description   : A function to handle the audio override language event
 *
 *  Parameters    : ptr to payload
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS ActionOverrideAudioLang(void *payload)
{
    SVM_PL_OVERRIDE_AUDIO_LANG *info = (SVM_PL_OVERRIDE_AUDIO_LANG *)payload;
    CORE_CONNECTION            *pcc;
    MODULE                     *audio_mod;
    /*ULive01708188: During FTI xconnection is not created. Store the preference in NVRAM and return OK*/
    STATUS                     status = OK;
    STATUS                     xstatus = OK;

    if (info->xconn != XCONNECTION_INVALID)
    {
        xstatus = XCGetCoreConnection(info->xconn, &pcc);
    }
    else
    {
        xstatus = XCGetDefaultContextPcc(&pcc);
    }

    if(OK == xstatus)
    {
        audio_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_AUDIO];
        if ( info->type == COMPONENT_OVERRIDE_SELECTION_NONE )
        {
            status = RequestNewLanguage(audio_mod, info->lang_selected, OVERRIDE_LANG, INVALID_LANGUAGE_INDEX);
        }
        else if ( info->type == COMPONENT_OVERRIDE_SELECTION_BY_INDEX )
        {
            status = RequestNewLanguage(audio_mod, info->lang_selected, (LANG_PREF)OVERRIDE_LANG_BY_INDEX, info->value.index);
        }
        else if ( info->type == COMPONENT_OVERRIDE_SELECTION_BY_TYPE )
        {
            status = RequestNewLanguage(audio_mod, info->lang_selected, (LANG_PREF)OVERRIDE_LANG_BY_TYPE, (UBYTE)info->value.comp_type);
        }
    }

    return ( status );
}
/*******************************************************************************
 *
 *  Function Name : AudioRunning
 *  Description   :  calls process decode status function
 *
 *  Parameters    : audio_running, ptr to coreconnection
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void AudioRunning(BOOLEAN audio_running, MODULE *audio_mod)
{

    /* this is ultimately called by the drivers. This routine eventually results in EOF/BOF */
    /* being raised to the PSC */

    /* Notify playback task */
    if ((audio_mod->pdc->cons.pcc->conn_type == XCONNTYPE_PLAYBACK)
    || (audio_mod->pdc->cons.pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
    || (audio_mod->pdc->cons.pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    || (XCIsIPCPlayback(audio_mod->pdc->cons.pcc) == TRUE)
#endif /*ENABLE_MEDIA_GATEWAY_CLIENT*/
    )
    {
        if (audio_running)
        {
            PlbNewAudioStatus(audio_mod->pdc->cons.pcc->xconnection, PLAYBACK_ES_RUNNING);
        }
        else
        {
            PlbNewAudioStatus(audio_mod->pdc->cons.pcc->xconnection, PLAYBACK_ES_STOPPED);
        }
    }

    ProcessDecodeStatus(audio_mod, audio_running);
}

/*******************************************************************************
 *
 *  Function Name : XCGetAudioLang
 *  Description   : gets audio language
 *
 *  Parameters    : IN:xconnection
 *                 OUT: ptrs to preference, lang
 *  Changes       :
 *  Returns       :status
 *
 ******************************************************************************/
STATUS XCGetAudioLang(XCONNECTION xconn, LANG_PREF *preference, ISO639 *lang)
{
    CORE_CONNECTION *pcc;
    MODULE *audio_module_loc;
    STATUS status = NOT_OK;

    if (XCGetCoreConnection(xconn, &pcc) == OK)
    {
        /* Allow this only if xconnection has a decoder associated and
        if it is totally configured */
        if (((pcc->conn_type == XCONNTYPE_LIVE_VIEWING) ||
            (pcc->conn_type == XCONNTYPE_PLAYBACK) ||
            (pcc->conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK) ||
            (pcc->conn_type == XCONNTYPE_VOD_PLAYBACK) ||
            (pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)) &&
            (pcc->state > XC_PENDING))
        {
            audio_module_loc = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_AUDIO];
            status = EnquireCurrentLanguage(audio_module_loc, preference, lang);
            status = (status == OK) ? OK : AUDIO_NOT_IN_USE;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCGetAudioIndex
 *  Description   : gets curent audio index
 *
 *  Parameters    : IN:xconn
 *                  OUT: audio index
 *  Changes       :
 *  Returns       :status
 *
 ******************************************************************************/
STATUS XCGetAudioIndex(XCONNECTION xconn, USHORT *audio_index)
{
    CORE_CONNECTION *pcc;
    MODULE *audio_module_loc;
    STATUS status = NOT_OK;
    USHORT service_id = 0;

    if (XCGetCoreConnection(xconn, &pcc) == OK)
    {
        /* Allow this only if xconnection has a decoder associated and
        if it is totally configured */
        if (((pcc->conn_type == XCONNTYPE_LIVE_VIEWING) ||
            (pcc->conn_type == XCONNTYPE_PLAYBACK) ||
            (pcc->conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK) ||
            (pcc->conn_type == XCONNTYPE_VOD_PLAYBACK) ||
            (pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)) &&
            (pcc->state > XC_PENDING))
        {
            if ( pcc->conn_type == XCONNTYPE_LIVE_VIEWING )
            {
                service_id = XCGetServiceId(pcc);
            }

            audio_module_loc = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_AUDIO];
            status = EnquireCurrentAudioIndex(pcc->xconnection, audio_module_loc, audio_index, service_id);
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCGetAudioType
 *  Description   : gets audio type
 *
 *  Parameters    : IN:xconnection
 *                  OUT: ptr to audio_type
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS XCGetAudioType(XCONNECTION xconn, USHORT *audio_type)
{
    CORE_CONNECTION *pcc = NULL;
    MODULE *audio_module_loc = NULL;
    STATUS status = NOT_OK;
    USHORT service_id = 0;
    AUDIO_COMPONENT_TYPE audio_comp_type = NO_AUDIO;
    XC_DECODER_CONSUMER *dec_cons = NULL;

    if ( audio_type != NULL )
    {
        if (XCGetCoreConnection(xconn, &pcc) == OK)
        {
            /* Allow this only if xconnection has a decoder associated and
            if it is totally configured */
            if (((pcc->conn_type == XCONNTYPE_LIVE_VIEWING) ||
                (pcc->conn_type == XCONNTYPE_PLAYBACK) ||
                (pcc->conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK) ||
                (pcc->conn_type == XCONNTYPE_VOD_PLAYBACK) ||
                (pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE) ||
                (pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)) &&
                (pcc->state > XC_PENDING))
            {
                if ( pcc->conn_type == XCONNTYPE_LIVE_VIEWING )
                {
                    service_id = XCGetServiceId(pcc);
                }

                dec_cons = XCGetDecoderConsumer(pcc);
                audio_module_loc = dec_cons->modules[CT_AUDIO];
                status = EnquireCurrentAudioType(xconn, audio_module_loc, &audio_comp_type, service_id);
                *audio_type = (USHORT)audio_comp_type;
                status = (status == OK) ? OK : AUDIO_NOT_IN_USE;
            }
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetAudioOverrideLanguage
 *  Description   : gets audio over ride language
 *
 *  Parameters    : OUT: Over ride language
 *  Changes       :
 *  Returns       :status
 *
 ******************************************************************************/
STATUS GetAudioOverrideLanguage(ISO639 *language)
{

    CORE_CONNECTION          *pcc;
    MODULE                   *audio_mod;
    STATUS                   status = NOT_OK;

/* When Live is just destroyed and new Live XCONN is Pending. During that if box search for override language for
schduled recording is leading to refering PCC structure of Live. Which is NULL.*/
    if(OK == XCGetDefaultContextPcc(&pcc)&& (NULL != pcc->pcons))
    {
        audio_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_AUDIO];
        status = EnquirePreferenceLanguage(audio_mod, OVERRIDE_LANG, language);
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : HDIPlaySoundFile
 *  Description   : wrapper function - iengine to hdi4
 *
 *  Parameters    : IN: all parameters are IN
 *
 *  Changes       :
 *  Returns       : hdi_status
 *
 *****************************************************************************/
HDI_STATUS HDIPlaySoundFile(AUDIO_TYPE audio_type, UBYTE *audio_sample,
                             ULONG number_of_bytes, ULONG event_qualifier)
{
    HDI_STATUS status;
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HDIPlaySoundFile", "Calling HDIPlaySoundFileXt with SINGLE_DECODER_ID"));
    status = HDIPlaySoundFileXt(decoder, audio_type, audio_sample,
                            number_of_bytes, event_qualifier);
    return status;
}


/*******************************************************************************
 *
 *  Function Name : HDIStopSoundFile
 *  Description   : wrapper function - iengine to hdi4
 *
 *  Parameters    : IN:void
 *
 *  Changes       :
 *  Returns       : hdi_status
 *
 ******************************************************************************/
HDI_STATUS HDIStopSoundFile(void)
{
    HDI_STATUS status;
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HDIStopSoundFile", "Calling HDIStopSoundFileXt with SINGLE_DECODER_ID"));
    status = HDIStopSoundFileXt(decoder);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetComputedAudioVolumeAdjust
 *  Description   : This function returns the  audio volume after
 *                    comparing the compensation value with the allowed range
 *                     and sets the compensation value accordingly
 *
 *  Parameters    : audio_level : current left / right volume
 *                     min_level  : minimum value allowed by the h/w
 *                     max_level  : maximum value allowed by the h/w
 *  Changes       : none
 *  Returns       : audio volume compensation value to set
 *
 ******************************************************************************/

BYTE GetComputedAudioVolumeAdjust( BYTE audio_level, BYTE min_level, BYTE max_level)
{

    BYTE vol_level = 0;

        /*The compensation is applied only when audio level is not equal
          to the minimum level set by the driver*/
        if (audio_level != min_level)
        {
                vol_level = (( audio_level + f_vol_adjust ) > max_level ) ? max_level :
                              (( audio_level + f_vol_adjust ) < min_level) ? min_level :( audio_level + f_vol_adjust );
        }
        else
        {
                vol_level = min_level;
        }
    return vol_level;
}
/*******************************************************************************
 *
 *  Function Name : ConfigureAudioModule
 *  Description   : When audio volume compensation is disabled, this routine sets the
 *                        audio_control module back to it's default behaviour.
 *                       When enabled, point to the routine that adjusts the volume first.
 *
 *  Parameters    : mode - NORMAL or ADJUST_VOLUME
 *  Changes       : audio_mode
 *  Returns       : nothing
 *
 ******************************************************************************/

void ConfigureAudioModule(VOLUME_ADJUST mode)
{
    if (mode == VOL_ADJ_ENABLE)
    {
        audio_adjust_mode = ADJUST_VOLUME;
    }
    else
    {
        /*
         * Volume adjustment by bouquet will be inhibited on next service change.
         */
        audio_adjust_mode = PENDING_NORMAL;
    }
}
#if defined(HDTV) && defined(TRUST_EDID_BLOCK_SUPPORT)
#ifdef ENABLE_AUTO_EDID_SUPPORT
/*******************************************************************************
 *
 *  Function Name : SetDigitalAudioOutputPreference
 *  Description   : Sets the SPDIF and HDMI  output preference
 *  Parameters    : IN - IDIGITAL_AUDIO_FORMAT_PREFERNCE
 *                : IN - DIGITAL_AUDIO_OUTPUT
 *  Changes       : None.
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SetDigitalAudioOutputPreference(_in_ DIGITAL_AUDIO_OUTPUT_TYPE audio_output ,_in_ DIGITAL_AUDIO_FORMAT_PREFERNCE audio_preference)
{
    STATUS status = NOT_OK;

    if(TRUE == (GetDigitalAudioInterfaceCapab()))
    {
        DIGITAL_AUDIO_PORT_INFO audio_iec958_info,audio_hdmi_info;

        AUDIO_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SetDigitalAudioOutputPreference", "Called by task=%03lu", CORE_GET_TASK_ID));

        if((audio_preference == DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF) ||
           (audio_preference == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF)||
           (audio_preference == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF))
        {
            if(audio_output == DIGITAL_AUDIO_HDMI_OUTPUT)
            {
                GetAudioPortInfo(audio_output,&audio_hdmi_info);
                audio_hdmi_info.enabled = TRUE;
                audio_hdmi_info.output_type = audio_output;
                audio_hdmi_info.user_pref_format = audio_preference;
                audio_hdmi_info.output_inuse = TRUE;
                SetAudioPortInfo(audio_hdmi_info);
                status = OK;
            }
            else if(audio_output == DIGITAL_AUDIO_IEC958_OUTPUT)
            {
                if(audio_preference == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF)
                {
                    status = ILLEGAL_FEATURE;
                }
                else
                {
                    GetAudioPortInfo(audio_output,&audio_iec958_info);
                    audio_iec958_info.enabled = TRUE;
                    audio_iec958_info.output_type = audio_output;
                    audio_iec958_info.user_pref_format = audio_preference;
                    audio_iec958_info.output_inuse = TRUE;
                    SetAudioPortInfo(audio_iec958_info);
                    status = OK;
                }
            }
        }
        AUDIO_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SetDigitalAudioOutputPreference", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetEdidAudioFormatForClientPref
 *  Description   : Get edid audio preference, using client preference audio as input.
 *  Parameters    : IN - USHORT
 *  Changes       : None.
 *  Returns       : EDID_AUDIO_FORMAT
 *
 ******************************************************************************/
static EDID_AUDIO_FORMAT GetEdidAudioFormatForClientPref(_in_ USHORT pref)
{
    EDID_AUDIO_FORMAT fmt = EDID_AUDIO_LINEAR_PCM;
    switch(pref)
    {
        case DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF:
            fmt = EDID_AUDIO_AC3_PLUS;
            break;
        case DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF:
            fmt = EDID_AUDIO_AC3;
            break;
        default:
            break;
    }
    return fmt;
}

/*******************************************************************************
 *
 *  Function Name : GetEdidAudioPref
 *  Description   : Get preferred audio format, when AUTO mode is selected based upon the clients preference
 *                      list set in client.h. In addition to this dolbe digital status is set if stream supports AC3/AC3 Plus.
 *  Parameters    : OUT - DOLBYDIGITAL_STATUS
 *                       OUT - USHORT
 *  Changes       : None.
 *  Returns       : None
 *
 ******************************************************************************/
void GetEdidAudioPref(_out_ DOLBYDIGITAL_STATUS *dd_status, _out_ USHORT *user_pref_format)
{
     EDID_AUDIO_FORMAT fmt = {0};
     EDID_SAD sad = {0};
     UBYTE *pref_list = NULL;
     USHORT list_index = 0;
     USHORT size = 0;

     *user_pref_format = CLIENT_GetEDIDDefaultAudioPreference();
     *dd_status = CLIENT_GetDefaultDDOutputPreferred();

     size = CLIENT_GetEdidAudioPrefListSize();
     pref_list = (UBYTE *)PseudoMalloc(size*sizeof(UBYTE));
     CLIENT_GetEdidAudioPreference(pref_list);

     for(list_index = 0; list_index < size; list_index++)
     {
         fmt = GetEdidAudioFormatForClientPref(pref_list[list_index]);
         switch(fmt)
         {
             case EDID_AUDIO_AC3_PLUS:
                 if(OK == HDTVGetAudioSupport (EDID_AUDIO_AC3_PLUS, &sad))
                 {
                 *user_pref_format = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF;
                 *dd_status = DD_PREFERRED;
                 }
                 break;
             case EDID_AUDIO_AC3:
                 if(OK == HDTVGetAudioSupport (EDID_AUDIO_AC3, &sad))
                 {
                 *user_pref_format = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF;
                 *dd_status = DD_PREFERRED;
                 }
                 break;
             default:
                 break;
         }
         if(*dd_status == DD_PREFERRED)
         {
             break;
         }
     }
     PseudoFree(pref_list);
}

/*******************************************************************************
 *
 *  Function Name : ResetAudioPreferenceOnHdmiUnplug
 *  Description   : Reset audio preference on HDMI UnPlug to PCM.
 *  Parameters    : None
 *  Changes       : None.
 *  Returns       : None
 *
 ******************************************************************************/
void ResetAudioPreferenceOnHdmiUnplug(void)
{
    if(IsAutoEdidModeEnabled()==TRUE)
    {
        SetDolbyDigitalEnableStatus (DD_NOT_PREFERRED);
        SetDigitalAudioOutputPreference(DIGITAL_AUDIO_HDMI_OUTPUT,(DIGITAL_AUDIO_FORMAT_PREFERNCE)DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF);
        SetDigitalAudioOutputPreference(DIGITAL_AUDIO_IEC958_OUTPUT,(DIGITAL_AUDIO_FORMAT_PREFERNCE)DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF);
        ActionAC3PreferenceChange(NULL);
    }
}

/*******************************************************************************
 *
 *  Function Name : SelectAutoEdidAudioPreference
 *  Description   : Sets the SPDIF and HDMI  output preference based upon the client preference list if
 *                      AUTO mode is selected.
 *  Parameters    : None
 *  Changes       : None.
 *  Returns       : None
 *
 ******************************************************************************/
void SelectAutoEdidAudioPreference(void)
{
    DIGITAL_AUDIO_PORT_INFO audio_hdmi_info;
    USHORT  user_pref_format;
    DOLBYDIGITAL_STATUS dd_status;

    if(IsAutoEdidModeEnabled() == TRUE)
    {
        GetAudioPortInfo(DIGITAL_AUDIO_HDMI_OUTPUT,&audio_hdmi_info);
        /*Default settings*/
        audio_hdmi_info.user_pref_format = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;
        dd_status = DD_NOT_PREFERRED;

        GetEdidAudioPref(&dd_status,&user_pref_format);
        audio_hdmi_info.user_pref_format = user_pref_format;

        /* Set the desired Dolby Digital Selection Scheme */
        SetDolbyDigitalEnableStatus (dd_status);

        audio_hdmi_info.enabled = TRUE;
        audio_hdmi_info.output_inuse = TRUE;
        audio_hdmi_info.output_type = DIGITAL_AUDIO_HDMI_OUTPUT;
        SetAudioPortInfo(audio_hdmi_info);
    }
}
#endif

/***********************************************************************************
 *
 *  Function Name     : SelectAudioComponentOnHDMIHotPlugIn
 *  Description       : When the HDMI cable is plugged in, if the current service audio ,
 *                      type is AC3, then the audio preference for the HDMI output (if active)
 *                      should be selected depending on the EDID data
 *  Parameters        : NONE
 *  Changes           : audio_module
 *  Returns           : NONE
 *
 ***************************************************************************************/
void SelectAudioComponentOnHDMIHotPlugIn(void)
{
    STATUS ret_status;
    MODULE * self;
    XCONNECTION live_xconn;
    USHORT current_audio_type;
    USHORT service_id;
    CORE_CONNECTION *pcc;

    live_xconn = XCGetLiveXconnectionValue();
    if((XCONNECTION_INVALID != live_xconn) && (XCGetCoreConnection(live_xconn, &pcc) == OK))
    {
        ret_status = XCGetAudioType(live_xconn, &current_audio_type);
         /*ULive01490300:Dolby loudness control*/
        if((ret_status == OK) && (pcc->pcons != NULL))
        {
            self = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_AUDIO];

#ifdef ENABLE_AUTO_EDID_SUPPORT
            (void)DisableModule(self);
            if (ServiceControlState(self->pdc->cons.pcc) == RUNNING_ES_PIDS)
            {
                /* Update the module pid to verfier. */
                (void)GetCurrentServiceId(self->pdc->cons.pcc, &service_id);
                UpdatePid(self, service_id);
                UpdateCaSystem(live_xconn);
            }
#else
             /* If the AUDIO_MODULE is RUNNING and the current audio type is of AC3
             * then AUDIO module is disabled and Enabled Again to select the audio preference
             * depending on the EDID data
             */
            if((AC3_AUDIO == current_audio_type) ||( AC3_PLUS_AUDIO == current_audio_type))
            {
                (void)DisableModule(self);
                if (ServiceControlState(self->pdc->cons.pcc) == RUNNING_ES_PIDS)
                {
                    /* Update the module pid to verfier. */
                    (void)GetCurrentServiceId(self->pdc->cons.pcc, &service_id);
                    UpdatePid(self, service_id);
                    UpdateCaSystem(live_xconn);
                }
            }
            /*This part of the code is only under CDI macro as the function is already under
            HDTV and TRUST_EDID_BLOCK_SUPPORT macros. Also in the case of AC3 and AC3+ the audio
            pref will be set in the UpdatePid flow*/
#ifdef CDI
            else
            {
                SetAudioPrefBasedOnHDTVCapabilities(self->pdc->cons.cons_device.dev_no);
            }
#endif /* CDI */
#endif /* ENABLE_AUTO_EDID_SUPPORT */

        }
    }
}
#endif /* #if defined(HDTV) && defined(TRUST_EDID_BLOCK_SUPPORT) */

/* CQ 877839 */
#ifdef VOLUME_COMPENSATION_SDT

/***********************************************************************************
 *
 *  Function Name   : SetVolumeCompensation
 *  Description     : Sets the Audio levels for the given service ref
 *
 *
 *  Parameters      : service reference
 *  Changes         : NONE
 *  Returns         : NONE
 *
 ***************************************************************************************/
void SetVolumeCompensation(const SERVICE_REF service_reference)
{
    BYTE max_level = 0;
    BYTE min_level = 0;
    BOOLEAN balance = FALSE;
    BYTE left_level = 0;
    BYTE right_level= 0;

    EnquireAudioLimits(&min_level,&max_level, &balance);
    /* This should be 0 if not set */
    f_vol_adjust = 0;

    if (audio_adjust_mode == ADJUST_VOLUME)
    {
        (void)GetSDTVolumeAdjust(&service_reference, &f_vol_adjust);
        (void)GetCurrentVolume(&left_level,&right_level);

        #ifdef CORE_IEX_DBG
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetVolumeCompensation","f_vol_adjust=%d, %d", f_vol_adjust, OSTimeGet()));
        #endif
        AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetVolumeCompensation", "SDT_Volume_Adjust[%d] Left[%d] Right[%d]", f_vol_adjust, left_level, right_level));
        f_vol_adjust = f_vol_adjust / 10;


        /* The following two statements introduced as a check to ensure that the  vaolume is always within the range
         even when the adjust value + current volume results in a value that is out of range*/

        left_level  =  GetComputedAudioVolumeAdjust(left_level, min_level, max_level);
        right_level = GetComputedAudioVolumeAdjust(right_level, min_level, max_level);

        AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetVolumeCompensation", "Audio Levels -> Left[%d] Right[%d]", left_level, right_level));
        (void)HDISetAudioLevels(left_level,right_level);
    }
}
#endif /* VOLUME_COMPENSATION_SDT */

/*CQ 980273:Digital Dolby Plus audio pass through for digital audio ports*/
/*******************************************************************************
 *
 *  Function Name : SetIEC958AudioSourceResult
 *  Description   : Stores the audio setting for SPDIF port
 *
 *  Parameters    : [IN]audio_result : digital audio source result
 *
 *  Changes       : None
 *
 *  Returns       : None
 *
 ******************************************************************************/
void SetIEC958AudioSourceResult(DIGITAL_AUDIO_SOURCES audio_result)
{
    f_IEC958_audio_result = audio_result;
}

/*******************************************************************************
 *
 *  Function Name : GetIEC958AudioSourceResult
 *  Description   : Retrieves the audio setting for SPDIF port
 *
 *  Parameters    : [IN]audio_result : digital audio source result
 *
 *  Changes       : None
 *
 *  Returns       : None
 *
 ******************************************************************************/
void GetIEC958AudioSourceResult(DIGITAL_AUDIO_SOURCES *audio_result)
{
    *audio_result = f_IEC958_audio_result;
}

/*******************************************************************************
 *  Function Name : IsPidValidAudio
 *  Description   : Implementation of interface IsPidValid() for
 *                   AUDIO module only:
 *                   Check
 *                    1. if self->current_es_pid equals to NOT_PRESENT
 *                    2. if ac3_pid equals to NOT_PRESENT and if ac3_type
 *                       is extracted from PMT.
 *  Parameters    : IN self: module
 *  Returns       : BOOLEAN: TRUE means current module has valid element stream
 *                            pid.
 *                           FALSE means current module does not have valid
 *                            element stream pid.
 *
 ******************************************************************************/
static BOOLEAN IsPidValidAudio(MODULE *self)
{
    BOOLEAN result = FALSE;

    if ( self != NULL )
    {
        if ( self->current_es_pid != NOT_PRESENT )
        {
            result = TRUE;
        }
        else if ( ( self->extra_module_data.audio_data->ac3_pid != NOT_PRESENT ) &&
                   ( self->extra_module_data.audio_data->ac3_type != NO_AUDIO ) )
        {
            result = TRUE;
        }
        else
        {
            result = FALSE;
        }
    }

    return ( result );
}


