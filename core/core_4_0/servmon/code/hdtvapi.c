/*****************************************************************************
*  Copyright (c) 2005  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDTV API interface functions
*  File Name           :  hdtvapi.c
*  Author              :  Rich Meston
*  Originated          :  18/03/2005
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:16:28  $
*
******************************************************************************/
/*lint -e607 */
/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* ANSI includes */
#include <stdarg.h>

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_av.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "appevent.h"

/* Intermodule includes */
#include "ca_core.h"
#include "xt_t048.h"
#include "ucos.h"
#include "ed_edid.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "database.h"
#include "tv_core.h"
#include "xconn.h"
#include "coredbg.h"
#include "sienq.h"
#ifdef HDTV
#include "apicontext.h"

/* Intermodule includes */
#include "hdtv.h"
#include "dldcore.h"

/* Intra modules */
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "svmaudio.h"
#include "svmevent.h"
#include "coretask.h"
#include "res_mang.h"
#include "svmcontext.h"

/*lint +e607 */



/*lint -e525 -e539 -e725  Remove indent warnings from Lint */

/*=============================================================================*/
/*                                                                             */
/* LOCAL CONSTANTS                                                             */
/*                                                                             */
/*=============================================================================*/

/*=============================================================================*/
/*                                                                             */
/* LOCAL ENUMERATIONS                                                          */
/*                                                                             */
/*=============================================================================*/

/*=============================================================================*/
/*                                                                             */
/* LOCAL STRUCTURES / UNION ETC                                                */
/*                                                                             */
/*=============================================================================*/

/*=============================================================================*/
/*                                                                             */
/* LOCAL DATA DEFINITIONS                                                      */
/*                                                                             */
/*=============================================================================*/

#define DECODER_ID_ZERO     0

#ifdef HDTV_DEBUG
static UBYTE f_txt_buff[64];
#endif

BOOLEAN f_ignore_UI_display_format = FALSE;

/*=============================================================================*/
/*                                                                             */
/* PUBLIC FUNCTION PROTOTYPES                                                  */
/*                                                                             */
/*=============================================================================*/
#ifdef HDTV_DEBUG
extern char *GetPortText(char * temp, AV_OUTPUT_PORT port);
extern char *GetResolutionText(char * temp, DISPLAY_RESOLUTION resolution);
#endif

/*=============================================================================*/
/*                                                                             */
/* LOCAL FUNCTION PROTOTYPES                                                   */
/*                                                                             */
/*=============================================================================*/
static STATUS ConvertAPIPortToPort(AV_OUTPUT_PORT api_port, AV_PORT *core_port);

#ifdef AR_BACKWARD_COMPATIBILITY
static void HDTVIgnoreUIDisplayFormat(BOOLEAN ignore);
#endif

/*=============================================================================*/
/*                                                                             */
/* LOCAL MACROS                                                                */
/*                                                                             */
/*=============================================================================*/



/* -------------------------------------------------------------------------------------------------- */


/*******************************************************************************
 *
 *  Function Name : ConvertAPIPortToPort
 *  Description   : Converts an API port enum to a Core port enum
 *
 *  Parameters    : api_port [in] - API port enum value
 *                  core_port [out] - Core port enum value
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
static STATUS ConvertAPIPortToPort(AV_OUTPUT_PORT api_port, AV_PORT *core_port)
{
    STATUS status = OK;

    if (core_port != NULL)
    {
        switch (api_port)
        {
        case DVI_AV_PORT:
            *core_port = DVI;
            break;

        case HDMI_AV_PORT:
            *core_port = HDMI;
            break;

        case RGBHV_AV_PORT:
            *core_port = RGBHV;
            break;

        case YPrPb_AV_PORT:
            *core_port = YPrPb;
            break;

        case SD_AV_PORT:
            *core_port = SD;
            break;

        default:
            status = ERROR;
            break;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : APIGetAVOutputPorts
 *  Description   : Returns bitmap indicates the available ports
 *
 *  Parameters    : av_output_ports [out] - pointer to output port bitmap storage
 *
 *  Returns       : Status indication
 *
 ******************************************************************************/
 STATUS APIGetAVOutputPorts(AVAIL_AV_PORTS *av_output_ports)
{
    USHORT outputs;
    STATUS status = ERROR;  /* Default status */
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAVOutputPorts", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (av_output_ports != NULL)
    {
        /*CQ:1277469:PIP Enabling multiple decoder based component control*/
        status = HDTVGetDecoderOutputs(decoder, &outputs);

        /* Extract the data if the structure is valid */
        if (status == OK)
        {
            /* Map the HDI decoder port bits to the API bits - it cannot be
               assumed that the bit mapping will be the same between HDI and API */
            *av_output_ports = 0;
            *av_output_ports |= (outputs & DVI_PORT_BIT) ? DVI_PORT_BITMASK : 0;
            *av_output_ports |= (outputs & HDMI_PORT_BIT) ? HDMI_PORT_BITMASK : 0;
            *av_output_ports |= (outputs & RGBHV_PORT_BIT) ? RGBHV_PORT_BITMASK : 0;
            *av_output_ports |= (outputs & YPrPb_PORT_BIT) ? YPrPb_PORT_BITMASK : 0;
            *av_output_ports |= (outputs & SD_PORT_BIT) ? SD_PORT_BITMASK : 0;

            status = OK;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

        API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAVOutputPorts", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;

}

/*******************************************************************************
 *
 *  Function Name : APISetEEDIDPreference
 *  Description   : Enable/Disable a EDID  parsing in SHIM
 *
 *  Parameters    : mode   - the EDID to be enabled/disabled
 *
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/

STATUS APISetEEDIDPreference(UBYTE  mode)
{

    STATUS status = ERROR;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "API_SetEEDIDPreference", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = HDISHIM_SetEEDIDPreference(mode);


    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "API_SetEEDIDPreference", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/* BEGIN_IRIS_LIVE_FIX_RESCHANGE */
/* PURPOSE: Reselect Audio only on HDMI hotplug not resolution change */
/*******************************************************************************
 *
 *  Function Name : APIUpdateHDMIHotplugStatus
 *  Description   : Update the HDMI Hotplug status
 *
 *  Parameters    : hotplug_status [in] - TRUE/FALSE
 *
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS APIUpdateHDMIHotplugStatus(BOOLEAN hotplug_status)
{
    HDTV_DBG((MW_LOG_API, "APIUpdateHDMIHotplugStatus", "HotplugStat %d", hotplug_status));

#if defined(FEATURE_DAI_SDK) || defined (IRIS_LIVE_FIX)
    HDTVUpdateHDMIHotplugStatus(hotplug_status);
#endif

    return OK;
}
/* END_IRIS_LIVE_FIX_RESCHANGE */

/*******************************************************************************
 *
 *  Function Name : APIEnableAVOutputPort
 *  Description   : Enable/Disable a specific output port
 *
 *  Parameters    : port [in]   - the port to be enabled/disabled
 *                  enable [in] - TRUE = enable the port, FALSE = disable the port
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS APIEnableAVOutputPort(AV_OUTPUT_PORT port, BOOLEAN enable)
{
    STATUS status = ERROR;
    AV_PORT hdtv_port;
#ifdef CORE_STEREOSCOPIC_3D_SUPPORT
    SVM_PL_3D_SIGNALLING_STATE  payload;
#endif
    HDTV_DBG((MW_LOG_API, "APIEnableAVOutputPort", "port %s, enable %d", GetPortText((char *)f_txt_buff, port), enable));

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnableAVOutputPort", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (ConvertAPIPortToPort(port, &hdtv_port) == OK && HDTVQryPortAvailable(hdtv_port))
    {
        status = HDTVEnablePort(hdtv_port, enable);
    }
    else
    {
        /* The port is not available for this decoder */
        status = ILLEGAL_PARAMETER;
    }
/* changed OSQEasyPostSyncTimeout to OSQEasyPost to avoid deadlock during bootup*/
#ifdef CORE_STEREOSCOPIC_3D_SUPPORT
    if((status == OK) && (port == HDMI_AV_PORT))
    {
        payload.update_cache_data = FALSE;

        (void)OSQEasyPost((void*)&payload,
                    sizeof(SVM_PL_3D_SIGNALLING_STATE),
                    SVM_EV_QUEUE,
                    APP_TASK,
                    SVM_TASK,
                    SVM_EV_3D_SIGNALLING_STATE);
    }
#endif

    HDTV_DBG((MW_LOG_API, "APIEnableAVOutputPort", "status=%d", status));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnableAVOutputPort", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetAVOutputPortStatus
 *  Description   : Gets the status of the specified port
 *
 *  Parameters    : port [in] - the port this function applies to
 *                  enabled [out] - the state of the port
 *
 *  Returns       : OK / ERROR / ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetAVOutputPortStatus(AV_OUTPUT_PORT port, BOOLEAN *enabled)
{
    STATUS status = OK;
    AV_PORT hdtv_port;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAVOutputPortStatus", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (ConvertAPIPortToPort(port, &hdtv_port) == OK && enabled != NULL)
    {
        if (HDTVQryPortAvailable(hdtv_port))
        {
            /* Return the state of the port */
            status =  HDTVGetPortEnabled(hdtv_port, enabled);
        }
        else
        {
            /* Port is not available */
            *enabled = FALSE;
            status = ERROR;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAVOutputPortStatus", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetNumAVPortVideoModes
 *  Description   : Get the number of video modes supported by the device on this port
 *
 *  Parameters    : port [in] - the port this function applies to
 *                  num_video_modes [out] = the number of video modes supported
 *                  ready [out] - indicates if the data is valid or not (for polled E-EDID acquisition)
 *
 *  Returns       : OK / ERROR / ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetNumAVPortVideoModes(AV_OUTPUT_PORT port, USHORT *num_video_modes, BOOLEAN *ready)
{
    STATUS status = ERROR;
    AV_PORT hdtv_port;
    BOOLEAN enabled = FALSE;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetNumAVPortVideoModes", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (ConvertAPIPortToPort(port, &hdtv_port) == OK && num_video_modes != NULL && ready != NULL)
    {
        /* Set the flag and count up for sensible values initially */
        *ready = FALSE;
        *num_video_modes = 0;

        if (HDTVQryPortAvailable(hdtv_port))
        {
            if (HDTVGetPortEnabled(hdtv_port, &enabled) == OK && (enabled == TRUE))
            {
                /* Check that the information is available */
                if (port == RGBHV_AV_PORT || port == YPrPb_AV_PORT || port == SD_AV_PORT)
                {
                    /* A single default mode is available */
                    *num_video_modes = 1;

                    /* For ports with no E-EDID information, the info is ready immediately */
                    *ready = TRUE;

                    status = OK;
                }
                else
                {
                    /* Check if the E-EDID info is valid and start (asynchronous) acquisition if not */
                    if (HDTVCheckAndAcquirePortInfo(hdtv_port))
                    {
                        /* The status return value takes precedence over the ready flag - ready
                           may be set TRUE but a failure will be indicated by the return value */
                        status = HDTVGetVideoModeCount(hdtv_port, num_video_modes);

                        /* The info is only valid if the E-EDID block(s) have been read */
                        *ready = TRUE;
                    }

                    status = OK;
                }
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetNumAVPortVideoModes", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}



/*******************************************************************************
 *
 *  Function Name : APIGetAVPortVideoMode
 *  Description   : Gets a referenced video mode definition structure
 *
 *  Parameters    : port [in] - the port this function applies to
 *                  video_mode_num [in] - the number of the video mode to get (0-num_video_modes-1)
 *                  video_mode [out] - the returned video mode
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS APIGetAVPortVideoMode(AV_OUTPUT_PORT port, USHORT video_mode_num, VIDEO_MODE_EXT *video_mode)
{
    STATUS status = ILLEGAL_PARAMETER;
    AV_PORT hdtv_port;
    USHORT mode_count;
    BOOLEAN port_enabled;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAVPortVideoMode", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (ConvertAPIPortToPort(port, &hdtv_port) == OK && video_mode != NULL)
    {
        if (HDTVQryPortAvailable(hdtv_port))
        {
            if (HDTVGetPortEnabled(hdtv_port, &port_enabled) == OK &&
              port_enabled == TRUE)
            {
                if (HDTVGetVideoModeCount(hdtv_port, &mode_count) == OK && video_mode_num < mode_count)
                {
                    status = HDTVGetVideoMode(hdtv_port, video_mode_num, video_mode);
                }
            }
            else
            {
                status = ERROR;
            }
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAVPortVideoMode", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : APISetAVPortPrefVideoModes
 *  Description   : Sets the preferred video modes for this port
 *
 *  Parameters    : port [in] - the port this function applies to
 *                  num_video_modes [in] - number of preferred video modes
 *                  user_video_modes [in] - an array of video modes (size is num_video_modes)
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS APISetAVPortPrefVideoModes(AV_OUTPUT_PORT port,
                                           USHORT num_video_modes,
                                           const VIDEO_MODE *user_video_modes)
{
    STATUS status = ILLEGAL_PARAMETER;
    AV_PORT hdtv_port;
    BOOLEAN port_enabled;
#ifdef HDTV_DEBUG
    USHORT loop_count;
#endif

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetAVPortPrefVideoModes", "Called by task=%03lu", CORE_GET_TASK_ID));

#ifdef HDTV_DEBUG
    HDTV_DBG((MW_LOG_API, "APISetAVPortPrefVideoModes", "port %s, num_video_modes = %d", GetPortText((char *)f_txt_buff, port), num_video_modes));

    for (loop_count=0; loop_count < num_video_modes; loop_count++)
    {
        HDTV_DBG((MW_LOG_API, "APISetAVPortPrefVideoModes", "mode %d : %s", loop_count, GetVideoModeText((char *)f_txt_buff, user_video_modes[loop_count])));
    }
#endif

    if (ConvertAPIPortToPort(port, &hdtv_port) == OK && user_video_modes != NULL)
    {
        if (HDTVQryPortAvailable(hdtv_port))
        {
            if (HDTVGetPortEnabled(hdtv_port, &port_enabled) == OK &&
                port_enabled == TRUE)
            {
                status = HDTVSetPrefModes(hdtv_port, num_video_modes, user_video_modes);

                if (status != OK)
                {
                    HDTV_DBG((MW_LOG_NOTICE, "APISetAVPortPrefVideoModes", "Pref Mode is not supported by sink\n"));
                }
            }
            else
            {
                status = ERROR;
            }
        }
    }

    HDTV_DBG((MW_LOG_API, "APISetAVPortPrefVideoModes", "return status=%d", status));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetAVPortPrefVideoModes", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : APISetAVPortResolutionPriorities
 *  Description   : Sets the priorities for a list of alternative resolutions if
 *                  a specified resolution is not supported by the hardware.
 *
 *  Parameters    : port [in] - the port this function applies to
 *                  input_resolution [in] - the resolution to which the alternative apply
 *                  res_priorities [in] - an array of alternative resolutions
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS APISetAVPortResolutionPriorities(AV_OUTPUT_PORT port,
                                        DISPLAY_RESOLUTION input_resolution,
                                        const RESOLUTION_PRIORITIES *res_priorities)
{
    STATUS status = ILLEGAL_PARAMETER;
    AV_PORT hdtv_port;
    BOOLEAN port_enabled;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetAVPortResolutionPriorities", "Called by task=%03lu", CORE_GET_TASK_ID));

    HDTV_DBG((MW_LOG_API, "APISetAVPortResolutionPriorities", "port %s", GetPortText((char *)f_txt_buff, port)));
    HDTV_DBG((MW_LOG_API, "APISetAVPortResolutionPriorities", "Input Res %s", GetResolutionText((char *)f_txt_buff, input_resolution)));
    HDTV_DBG((MW_LOG_API, "APISetAVPortResolutionPriorities", "Priority 0 %s",GetResolutionText((char *)f_txt_buff, res_priorities->resolution[0])));
    HDTV_DBG((MW_LOG_API, "APISetAVPortResolutionPriorities", "Priority 1 %s",GetResolutionText((char *)f_txt_buff, res_priorities->resolution[1])));
    HDTV_DBG((MW_LOG_API, "APISetAVPortResolutionPriorities", "Priority 2 %s",GetResolutionText((char *)f_txt_buff, res_priorities->resolution[2])));

    if (ConvertAPIPortToPort(port, &hdtv_port) == OK && res_priorities != NULL)
    {
        if (HDTVQryPortAvailable(hdtv_port))
        {
            if (HDTVGetPortEnabled(hdtv_port, &port_enabled) == OK &&
                port_enabled == TRUE)
            {
                status = HDTVSetResolutionPriorities(hdtv_port, input_resolution, res_priorities);
            }
            else
            {
                status = ERROR;
            }
        }
        else
        {
            status = ERROR;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetAVPortResolutionPriorities", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : APISetAVPortResolution
 *  Description   : Sets the resolution for this port - this function applies a
 *                  set of rules based on supported and preferred modes and alternative
 *                  resolutions to determine the final mode set - NOTE THAT THIS
 *                  MAY NOT BE THE MODE REQUESTED.
 *
 *  Parameters    : port [in] - the port this function applies to
 *                  mode [in] - the mode to attempt to set
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS APISetAVPortResolution(AV_OUTPUT_PORT port, VIDEO_MODE mode)
{
    STATUS status = ILLEGAL_PARAMETER;
    AV_PORT hdtv_port;
    SVM_PL_HD_RESOLUTION_INFO payload;
    ULONG ret_ev = ERROR;
    APP_PL_SYNC_RETURN ret_pl = {NOT_OK};
#ifdef HDTV_DEBUG
    UBYTE txt_port[20];
#endif /* HDTV_DEBUG */
    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetAVPortResolution", "Called by task=%03lu", CORE_GET_TASK_ID));

    HDTV_DBG((MW_LOG_API, "APISetAVPortResolution", "port %s, mode %s",
               GetPortText((char *)txt_port, port),
               GetVideoModeText(f_txt_buff, mode)));

    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]APISetAVPortResolution", "port %d, resolution %d",
               port,
               mode.resolution));


    if (ConvertAPIPortToPort(port, &hdtv_port) == OK)
    {
#ifdef ENABLE_AUTO_EDID_SUPPORT
        if (TRUE == IsAutoResolutionEnabled())
        {
            HDTVGetEDIDPreferedVideoMode(&mode);
        }
        else
        {
            if(mode.refresh_rate == MAX_REFRESH_RATE) /*Refresh rate is set to MAX_REFRESH_RATE in Application if needed to set from EDID*/
            {
                HDTVGetEDIDPreferedRefreshRate(mode.resolution,&mode);
            }
        }
#endif

        /*CQ:1277469:PIP Enabling multiple decoder based component control*/
        payload.av_port = port;
        payload.video_mode = mode;

        status = OSQEasyPostSyncTimeout((void*)&payload,
                               sizeof(SVM_PL_HD_RESOLUTION_INFO),
                               SVM_EV_QUEUE,
                               APP_TASK,
                               SVM_TASK,
                               SVM_EV_SET_HD_RESOLUTION,
                               &ret_ev,
                               &ret_pl,
                               sizeof(ret_pl),
                               OS_NO_TIMEOUT);
    }

    HDTV_DBG((MW_LOG_API, "APISetAVPortResolution", "return status=%d", status));

    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]APISetAVPortResolution", "port %d, resolution %d, return status=%d", port,
               mode.resolution, status));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetAVPortResolution", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : APIGetAVPortResolutions
 *  Description   : Gets the actual resolution set on the port
 *
 *  Parameters    : port [in] - the port this function applies to
 *                  mode [out] - the current video mode applied
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS APIGetAVPortResolution(AV_OUTPUT_PORT port, VIDEO_MODE *mode)
{
    STATUS status = ILLEGAL_PARAMETER;
    AV_PORT hdtv_port;
    BOOLEAN port_enabled;
	/*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();
    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAVPortResolution", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (ConvertAPIPortToPort(port, &hdtv_port) == OK && mode != NULL)
    {
        if (HDTVQryPortAvailable(hdtv_port))
        {
            if ((HDTVGetPortEnabled(hdtv_port, &port_enabled) == OK) &&
                (port_enabled == TRUE))
            {
                /* Get the resolution information */
				/*CQ:1277469:PIP Enabling multiple decoder based component control*/
                status = HDTVGetResolution(decoder, hdtv_port, mode);
            }
            else
            {
                status = ERROR;
            }
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAVPortResolution", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetBslResolution
 *  Description   : Gets the actual resolution set in NVRAM
 *
 *  Parameters    : display_resolution [out] - the current video mode applied
 *
 *  Returns       : OK / NOT_OK
 *
 ******************************************************************************/
STATUS APIGetBslResolution(DISPLAY_RESOLUTION *display_resolution)
{
    STATUS status = ILLEGAL_PARAMETER;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetBslResolution", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (display_resolution != NULL)
    {
        status = HDTVGetFdcaResolution(display_resolution);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetBslResolution", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

#ifdef AR_BACKWARD_COMPATIBILITY

/*******************************************************************************
 *
 *  Function Name : APISetAVPortAspectRatio
 *  Description   : Sets the aspect ratio for the specified port
 *
 *  Parameters    : port [in] - the port this function applies to
 *                  display_type [in] - the aspect ratio to apply to the display
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS APISetAVPortAspectRatio(AV_OUTPUT_PORT port, TV_ASPECT_RATIOS display_type)
{
    STATUS status = ILLEGAL_PARAMETER;
    AV_PORT hdtv_port;
    BOOLEAN port_enabled = FALSE;
	/*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetAVPortAspectRatio", "Called by task=%03lu", CORE_GET_TASK_ID));

    HDTV_DBG((MW_LOG_API, "APISetAVPortAspectRatio", "port %s, ratio %d", GetPortText((char *)f_txt_buff,port), display_type));

    if (ConvertAPIPortToPort(port, &hdtv_port) == OK)
    {
        if (HDTVQryPortAvailable(hdtv_port))
        {
            if (HDTVGetPortEnabled(hdtv_port, &port_enabled) == OK &&
                port_enabled == TRUE)
            {
            	/*CQ:1277469:PIP Enabling multiple decoder based component control*/
                status = HDTVSetAspectRatio(decoder, hdtv_port, display_type);
            }
            else
            {
                status = ERROR;
            }
        }
        else
        {
            status = ERROR;
        }
    }

    HDTV_DBG((MW_LOG_API, "APISetAVPortAspectRatio", "return status=%d", status));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetAVPortAspectRatio", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetAVPortAspectRatio
 *  Description   : Gets the aspect ratio for the specified port
 *
 *  Parameters    : port [in] - the port this function applies to
 *                  display_type [out] - the aspect ratio currently applied to the port
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS APIGetAVPortAspectRatio(AV_OUTPUT_PORT port, TV_ASPECT_RATIOS *display_type)
{
    STATUS status = ILLEGAL_PARAMETER;
    AV_PORT hdtv_port;
    BOOLEAN port_enabled;
	/*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAVPortAspectRatio", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (ConvertAPIPortToPort(port, &hdtv_port) == OK && display_type != NULL)
    {
        if (HDTVQryPortAvailable(hdtv_port))
        {
            if (HDTVGetPortEnabled(hdtv_port, &port_enabled) == OK &&
               port_enabled == TRUE)
            {
                /* Get the aspect ratio information */
				/*CQ:1277469:PIP Enabling multiple decoder based component control*/
                status = HDTVGetAspectRatio(decoder, hdtv_port, display_type);
            }
            else
            {
                status = ERROR;
            }
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAVPortAspectRatio", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVIgnoreUIDisplayFormat
 *  Description   : Overrides UI specified display format to Stretch, makes interacrtive transition
 *                  smoother.
 *                  Puts it back to the previous setting on exit
 *
 *  Parameters    : BOOLEAN ignore - TRUE turns override on.
 *
 *  Returns       : n/a
 *
 ******************************************************************************/

static void HDTVIgnoreUIDisplayFormat(BOOLEAN ignore)
{
    static BOOLEAN bDataValid = FALSE;
    static DISPLAY_MODE eHdmiFormat;
    static DISPLAY_MODE eYprpbFormat;
	/*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();

    if (f_ignore_UI_display_format != ignore)
    {
        f_ignore_UI_display_format = ignore;

        if (ignore == TRUE)
        {
            /* the first time that this function is called with ignore=TRUE i.e.
             * we are entering interactive, we store the current format so that it
             * can be restored when we exit interactive.
             */
            if (bDataValid == FALSE)
            {
                HDTVGetDisplayFormat(decoder, HDMI, &eHdmiFormat);
                HDTVGetDisplayFormat(decoder, YPrPb, &eYprpbFormat);
                bDataValid = TRUE;
            }

            /* when interactive starts it sets the format to stretch. We therefore
             * set the format to strech now before video starts so that we don't see
             * any pillar bars until interactive starts.
             */
            HDTVSetDisplayFormat(decoder, HDMI, HORIZ_EXPANSION);
            HDTVSetDisplayFormat(decoder, YPrPb, HORIZ_EXPANSION);
        }
        else if (bDataValid == TRUE)
        {
            /* interactive is not running so apply the lasr format specified by the UI */
            HDTVSetDisplayFormat(decoder, HDMI, eHdmiFormat);
            HDTVSetDisplayFormat(decoder, YPrPb, eYprpbFormat);
            bDataValid = FALSE;
        }
    HDTV_DBG((MW_LOG_DEBUG, "HDTVIgnoreUIDisplayFormat", "***************************"));
    HDTV_DBG((MW_LOG_DEBUG, "HDTVIgnoreUIDisplayFormat", " MASSIVE STRETCH HACK %s", (ignore==TRUE) ? "ON" : "OFF"));
    HDTV_DBG((MW_LOG_DEBUG, "HDTVIgnoreUIDisplayFormat", "***************************"));
    }
}

/*******************************************************************************
 *
 *  Function Name : APISetAVPortDisplayFormat
 *  Description   : Sets the display mode (letter/pillarbox) for the specified port
 *
 *  Parameters    : port [in] - the port this function applies to
 *                  display_mode [in] - the display mode to apply to the port
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS APISetAVPortDisplayFormat(AV_OUTPUT_PORT port, DISPLAY_MODE display_mode)
{
    STATUS status = ILLEGAL_PARAMETER;
    AV_PORT hdtv_port;
    BOOLEAN port_enabled = FALSE;
    DISPLAY_MODE current_mode;
	/*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetAVPortDisplayFormat", "Called by task=%03lu", CORE_GET_TASK_ID));

    HDTV_DBG((MW_LOG_API, "APISetAVPortDisplayFormat", "port %s, format %d", GetPortText((char *)f_txt_buff, port), display_mode));

    if (ConvertAPIPortToPort(port, &hdtv_port) == OK && HDTVQryPortAvailable(hdtv_port))
    {
        if (HDTVQryPortAvailable(hdtv_port))
        {
            if (HDTVGetPortEnabled(hdtv_port, &port_enabled) == OK &&
                port_enabled == TRUE)
            {
                /* INTERACTIVE HACK - if we are tuning to an interactive channel then
                 * Core sets the display format to stretch. We then need to ensure that
                 * the UI doesn't override this.
                 */
                if (f_ignore_UI_display_format == TRUE)
                {
                    current_mode = HORIZ_EXPANSION;
                    HDTV_DBG((MW_LOG_DEBUG, "APISetAVPortDisplayFormat", "UI specified display format IGNORED."));
                }
                /* has the format changed? */
				/*CQ:1277469:PIP Enabling multiple decoder based component control*/
                if ((HDTVGetDisplayFormat(decoder, hdtv_port, &current_mode) == OK ) &&
                    (current_mode != display_mode))
                {
                    status = HDTVSetDisplayFormat(decoder, hdtv_port, display_mode);
                }
                else
                {
                    /* format hasn't changed so just return OK */
                    status = OK;
                }
            }
            else
            {
                status = ERROR;
            }
        }
    }

    HDTV_DBG((MW_LOG_API, "APISetAVPortDisplayFormat", "return status=%d", status));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetAVPortDisplayFormat", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetAVPortDisplayFormat
 *  Description   : Gets the current display format (Letter / Pillarbox) for the specified port
 *
 *  Parameters    : port [in] - the port this function applies to
 *                  display_format [out] - the currently applied display format
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS APIGetAVPortDisplayFormat(AV_OUTPUT_PORT port, DISPLAY_MODE *display_mode)
{
    STATUS status = ILLEGAL_PARAMETER;
    AV_PORT hdtv_port;
	/*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAVPortDisplayFormat", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (ConvertAPIPortToPort(port, &hdtv_port) == OK && display_mode != NULL)
    {
        if (HDTVQryPortAvailable(hdtv_port))
        {
            /* Get the display format information */
			/*CQ:1277469:PIP Enabling multiple decoder based component control*/
            status = HDTVGetDisplayFormat(decoder, hdtv_port, display_mode);
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAVPortDisplayFormat", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

#endif /* AR_BACKWARD_COMPATIBILITY */
/*******************************************************************************
 *
 *  Function Name : APIGetAVPortHDCPStatus
 *  Description   : Gets the HDCP status of the port
 *
 *  Parameters    : port [in] - the port this function applies to
 *                  cp_status [out] - the HDCP status of the port
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS APIGetAVPortHDCPStatus(AV_OUTPUT_PORT port, HDCP_STATUS *cp_status)
{
    STATUS status = ILLEGAL_PARAMETER;
    AV_PORT hdtv_port;
    BOOLEAN port_enabled;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAVPortHDCPStatus", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (ConvertAPIPortToPort(port, &hdtv_port) == OK && cp_status != NULL)
    {
        if (HDTVQryPortAvailable(hdtv_port))
        {
            if (HDTVGetPortEnabled(hdtv_port, &port_enabled) == OK &&
                port_enabled == TRUE)
            {
                status = HDTVGetAVPortHDCPStatus(hdtv_port, cp_status);
            }
            else
            {
                status = ERROR;
            }
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAVPortHDCPStatus", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetAVPortHotPlugStatus
 *  Description   : Returns the status of the connection
 *
 *  Parameters    : port [in] - the port this function applies to
 *                  connected [out] - state of the connection (TRUE = connected)
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS APIGetAVPortHotPlugStatus(AV_OUTPUT_PORT port, BOOLEAN *connected)
{
    STATUS status = ILLEGAL_PARAMETER;
    AV_PORT hdtv_port;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAVPortHotPlugStatus", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (ConvertAPIPortToPort(port, &hdtv_port) == OK && connected != NULL)
    {
        /* Set to a default value */
        *connected = FALSE;

        if (port == DVI_AV_PORT ||
            port == HDMI_AV_PORT)
        {
            if (HDTVQryPortAvailable(hdtv_port))
            {
                status = HDTVGetPortConnected(hdtv_port, connected);
            }
            else
            {
                status = ERROR;
            }
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAVPortHotPlugStatus", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetAVPortDiagnostics
 *  Description   : Returns diagnostic information about the specified port
 *
 *  Parameters    : port [in] - the port this function applies to
 *                  diagnostics [out] - output diagnostic information structure
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS APIGetAVPortDiagnostics(AV_OUTPUT_PORT port, AV_PORT_DIAGS *diagnostics)
{
    STATUS status = ILLEGAL_PARAMETER;
    AV_PORT hdtv_port;
    BOOLEAN port_enabled;
	/*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAVPortDiagnostics", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (ConvertAPIPortToPort(port, &hdtv_port) == OK && diagnostics != NULL)
    {
        if (HDTVQryPortAvailable(hdtv_port))
        {
            if (HDTVGetPortEnabled(hdtv_port, &port_enabled) == OK
                && port_enabled == TRUE)
            {
                /* Assign the port type here as it's an API port type */
                diagnostics->port_type = port;
				/*CQ:1277469:PIP Enabling multiple decoder based component control*/
                status = HDTVGetAVPortDiagnostics(decoder, hdtv_port, diagnostics);

                if (status != OK)
                {
                    /* can't return HDI error value. */
                    status = ERROR;
                }
            }
            else
            {
                status = ERROR;
            }
        }
        else
        {
            status = ERROR;
        }

    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAVPortDiagnostics", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APISetScreenOffset
 *  Description   : Offsets the complete screen (all layers) position, all ports
 *
 *  Parameters    : horizontal, vertical - screen offset in pixels (signed)
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS APISetScreenOffset(SHORT horizontal, SHORT vertical)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetScreenOffset", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = HDTVSetScreenOffset (horizontal, vertical);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetScreenOffset", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : APISetDigitalAudioDelay()
 *
 *  Description   : Set the audio delay to the given value.
 *
 *  Parameters    :
 *     audio_delay- Delay in millisecond.
 *
 *  Returns       :
 *    OK - If delay set is success.
 *    ILLEGAL_FEATURE - Either max delay is not set or driver does not support the feature.
 *    ILLEGAL_PARAMETER - Requested value is greated than driver supported value.
 *    NOT_OK - If HDI has returned an error.
 *
 ******************************************************************************/
STATUS APISetDigitalAudioDelay(DIGITAL_AUDIO_OUTPUT_TYPE output,USHORT audio_delay)
{
    STATUS status =NOT_OK;

    if(TRUE == (GetDigitalAudioInterfaceCapab()))
    {
        DIGITAL_AUDIO_PORT_INFO audio_port_info;

        API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetDigitalAudioDelay", "Called by task=%03lu", CORE_GET_TASK_ID));

        GetAudioPortInfo(output,&audio_port_info);

        audio_port_info.output_type = output;

        if(audio_port_info.user_pref_format == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF)
        {
            audio_port_info.audio_delay_info.ac3_delay = audio_delay;
        }
        else /*SET PCM*/
        {
            audio_port_info.audio_delay_info.pcm_delay = audio_delay;
        }

        SetAudioPortInfo(audio_port_info);

        status = HDTVSetDigitalAudioDelay(output,audio_delay);

        API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetDigitalAudioDelay", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    }
    else
    {
        if(output == DIGITAL_AUDIO_IEC958_OUTPUT)
        {
            status = APISetAudioDelay(audio_delay);
        }
        else
        {
            status = ILLEGAL_FEATURE;
        }
    }
    return status;

}/* Set audio delay */


/*******************************************************************************
 *
 *  Function Name : APISetAudioDelay()
 *
 *  Description   : Set the audio delay to the given value.
 *
 *  Parameters    :
 *     audio_delay- Delay in millisecond.
 *
 *  Returns       :
 *     OK - If delay set is success.
 *    ILLEGAL_FEATURE - Either max delay is not set or driver does not support the feature.
 *    ILLEGAL_PARAMETER - Requested value is greated than driver supported value.
 *    NOT_OK - If HDI has returned an error.
 *
 ******************************************************************************/
STATUS APISetAudioDelay(USHORT audio_delay)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetAudioDelay", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = HDTVSetAudioDelay(audio_delay);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetAudioDelay", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}/* Set audio delay */


/*******************************************************************************
 *
 *  Function Name : APISetConstrainedImageSize
 *  Description   : To set constrain image size with respect to ports
 *
 *  Parameters    : port - Constrain image size for the port
 *                  horizontal - width of the constrain image size
 *                     vertical - height of the constrain image size
 *
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
STATUS APISetConstrainedImageSize(AV_OUTPUT_PORT port, USHORT horizontal, USHORT vertical)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetConstrainedImageSize", "Called by task %03lu", CORE_GET_TASK_ID));

    /*
     * CQ 866074
     * HDISetHDConstrainedImageSizeXt() is an extended function of HDISetHDConstrainedImageSize() having
     * Decoder ID and port as additional parameter.
     */
    status = HDISetHDConstrainedImageSizeXt(DECODER_ID_ZERO, port, horizontal, vertical);
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetConstrainedImageSize", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : APIGetVideoConfig
 *  Description   : To Get Video Configuration parameters
 *
 *  Parameters    : video_config -Video Configuration parameters
 *
 *
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
STATUS APIGetVideoConfig(VIDEO_CONFIG *video_config)
{
    STATUS status = NOT_OK;
    VIDEO_STATUS video_status = {0};

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetVideoConfig", "Called by task %03lu", CORE_GET_TASK_ID));

    if(video_config != NULL)
    {
#ifdef CDI
        /*
         * HDISHIM_GetOrgVideoStatusXt() gets the video config parameters
         * Decoder ID as additional parameter.
         */
        status = HDISHIM_GetOrgVideoStatusXt(DECODER_ID_ZERO, &video_status);
#endif
        if(status == OK)
        {
            video_config->horiz_res = video_status.horz_size;
            video_config->vert_res = video_status.vert_size;
            video_config->aspect_ratio = video_status.pel_aspect_ratio;
            video_config->fr = video_status.frame_rate;
            video_config->line_std_allowed = video_status.line_std_allowed;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetVideoConfig", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}

STATUS APIGetAVPortEDID (AV_OUTPUT_PORT av_port, UBYTE *edid_buffer, USHORT *pBuffer_len)
{
    SVM_PL_AV_PORT_EDID payload = {0};
    APP_PL_SYNC_RETURN ret_pl = {NOT_OK};
    ULONG ret_ev = ERROR;
    STATUS status = ERROR;
    AV_PORT hdtv_port = 0;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAVPortEDID", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((ConvertAPIPortToPort(av_port, &hdtv_port) != OK) || edid_buffer == NULL || pBuffer_len == NULL)
    {
        HDTV_DBG((MW_LOG_API, "APISetAVPortResolution", "return status=%d", status));

        return ILLEGAL_PARAMETER;
    }

    payload.av_port = hdtv_port;
    payload.edid_buffer = edid_buffer;
    payload.pBuffer_len = pBuffer_len;

    status = OSQEasyPostSyncTimeout(&payload,
                            sizeof(SVM_PL_AV_PORT_EDID),
                            SVM_EV_QUEUE,
                            APP_TASK,
                            SVM_TASK,
                            SVM_EV_GET_EDID,
                            &ret_ev,
                            &ret_pl,
                            sizeof(ret_pl),
                            OS_NO_TIMEOUT);


    HDTV_DBG((MW_LOG_API, "APISetAVPortResolution", "SVM_EV_GET_EDID status: %d", ret_ev));

    if (status == OK)
    {
        status = ret_pl.status;
        HDTV_DBG((MW_LOG_API, "APISetAVPortResolution", "EDID Buffer size: %d", (*pBuffer_len)));
    }
    else
    {
        HDTV_DBG((MW_LOG_API, "APISetAVPortResolution", "OSQEasyPostSync for event SVM_EV_GET_EDID failed with status: %d", status));
    }

    return status;
}

STATUS APIGetAVPortEDIDStatus (AV_OUTPUT_PORT av_port, BOOLEAN *edid_status)
{
    SVM_PL_AV_PORT_EDID_STATUS payload = {0};
    APP_PL_SYNC_RETURN ret_pl = {NOT_OK};
    ULONG ret_ev = ERROR;
    STATUS status = ERROR;
    AV_PORT hdtv_port = 0;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAVPortEDIDStatus", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((ConvertAPIPortToPort(av_port, &hdtv_port) != OK) || edid_status == NULL )
    {
        API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetAVPortEDIDStatus", "return status=%d", status));

        return ILLEGAL_PARAMETER;
    }

    payload.av_port = hdtv_port;
    payload.status = edid_status;

    status = OSQEasyPostSyncTimeout(&payload,
                            sizeof(SVM_PL_AV_PORT_EDID_STATUS),
                            SVM_EV_QUEUE,
                            OSGetTaskID(),
                            SVM_TASK,
                            SVM_EV_GET_EDID_STATUS,
                            &ret_ev,
                            &ret_pl,
                            sizeof(ret_pl),
                            OS_NO_TIMEOUT);

    API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetAVPortEDIDStatus", "SVM_EV_GET_EDID_STATUS status: %d", ret_ev));

    if (status == OK)
    {
        status = ret_pl.status;
        API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetAVPortEDIDStatus", "EDID status: %d", *edid_status));
    }
    else
    {
        API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetAVPortEDIDStatus", "OSQEasyPostSync for event SVM_EV_GET_EDID_STATUS failed with status: %d", status));
    }

    return status;
}

STATUS APIHDMICECControl(HDMI_CEC_CONTROL_TYPE hdmi_cec_control_type,
                         BOOLEAN hdmi_cec_control_state)
{
    STATUS status = ERROR;
    HDTV_DBG((MW_LOG_API, "APIHDMICECControl", "type=%d state=%d",
              hdmi_cec_control_type, hdmi_cec_control_state));

    if (HDISHIM_HDMICEC_Control(hdmi_cec_control_type, hdmi_cec_control_state) == OK)
    {
        status = OK;
    }

    HDTV_DBG((MW_LOG_API, "APIHDMICECControl", "return status=%d", status));
    return status;
}

#else /* ! HDTV */
/*******************************************************************************
 *                             STUBS if HDTV not defined
 ******************************************************************************/
STATUS APIGetAVOutputPorts(AVAIL_AV_PORTS *av_output_ports)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetAVOutputPorts", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APIEnableAVOutputPort(AV_OUTPUT_PORT port, BOOLEAN enable)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIEnableAVOutputPort", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APIGetAVOutputPortStatus(AV_OUTPUT_PORT port, BOOLEAN *enabled)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetAVOutputPortStatus", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APIGetNumAVPortVideoModes(AV_OUTPUT_PORT port, USHORT *num_video_modes, BOOLEAN *ready)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetNumAVPortVideoModes", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APIGetAVPortVideoMode(AV_OUTPUT_PORT port, USHORT video_mode_num, VIDEO_MODE_EXT *video_mode)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetAVPortVideoMode", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APISetAVPortPrefVideoModes(AV_OUTPUT_PORT port, USHORT num_video_modes, const VIDEO_MODE *user_video_modes)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetAVPortPrefVideoModes", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APISetAVPortResolutionPriorities(AV_OUTPUT_PORT port, DISPLAY_RESOLUTION input_resolution, const RESOLUTION_PRIORITIES *res_priorities)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetAVPortResolutionPriorities", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APISetAVPortResolution(AV_OUTPUT_PORT port,  VIDEO_MODE mode)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetAVPortResolution", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APIGetAVPortResolution(AV_OUTPUT_PORT port,  VIDEO_MODE *mode)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetAVPortResolution", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APISetAVPortAspectRatio(AV_OUTPUT_PORT port, TV_ASPECT_RATIOS display_type)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetAVPortAspectRatio", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APIGetAVPortAspectRatio(AV_OUTPUT_PORT port, TV_ASPECT_RATIOS *display_type)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetAVPortAspectRatio", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APISetAVPortDisplayFormat(AV_OUTPUT_PORT port, DISPLAY_MODE display_mode)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetAVPortDisplayFormat", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APIGetAVPortDisplayFormat(AV_OUTPUT_PORT port, DISPLAY_MODE *display_mode)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetAVPortDisplayFormat", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APIGetAVPortHDCPStatus(AV_OUTPUT_PORT port, HDCP_STATUS *cp_status)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetAVPortHDCPStatus", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APIGetAVPortHotPlugStatus(AV_OUTPUT_PORT port, BOOLEAN *connected)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetAVPortHotPlugStatus", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APIGetAVPortDiagnostics(AV_OUTPUT_PORT port, AV_PORT_DIAGS *diagnostics)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetAVPortDiagnostics", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APISetScreenOffset(SHORT horizontal, SHORT vertical)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetScreenOffset", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}
STATUS APIGetBslResolution(DISPLAY_RESOLUTION *display_resolution)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetBslResolution", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}

STATUS APISetAudioDelay(USHORT audio_delay)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetAudioDelay", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}

STATUS APISetDigitalAudioDelay(DIGITAL_AUDIO_OUTPUT_TYPE output,USHORT audio_delay)
{

   API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetDigitalAudioDelay", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}

STATUS APISetConstrainedImageSize(AV_OUTPUT_PORT port, USHORT horizontal, USHORT vertical)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetConstrainedImageSize", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}

STATUS APIGetVideoConfig(VIDEO_CONFIG *video_config)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetVideoConfig", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}

STATUS APIGetAVPortEDID (AV_OUTPUT_PORT av_port, UBYTE *edid_buffer, USHORT *pBuffer_len)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetAVPortEDID", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}

STATUS APIGetAVPortEDIDStatus (AV_OUTPUT_PORT av_port, BOOLEAN *edid_status)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetAVPortEDIDStatus", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}

STATUS APIHDMICECControl(HDMI_CEC_CONTROL_TYPE hdmi_cec_control_type,
                         BOOLEAN hdmi_cec_control_state)
{
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIHDMICECControl", "This ia a Stub: FEATURE_NOT_SUPPORTED: Called by task %03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
}

#endif /* HDTV */
