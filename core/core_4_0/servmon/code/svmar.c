/**********************************************************************
* Copyright (c) 2010  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
**********************************************************************
*
*  Project Name        : CORE 4.0
*  Task/Module Name    : Aspect Ratio
*  File Name           : svmar.c
*  Author              :
*  Originated          : 03/08/2010
*
*  Description         : Aspect Ratio Module Implementation
*
*********************************************************************/
/* INCLUDES */
/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "hditype.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdifront.h"
#include "hdidemux.h"


/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "device.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apihdtv.h"
#include "apisienq.h"
#include "apicontext.h"
#include "tv_core.h"

/* Intermodule includes */
#include "ca_core.h"
#include "mhcmwif.h"
#include "xt_t048.h"
#include "coredbg.h"
#include "database.h"
#include "xconn.h"
#include "core_cfg.h"
#include "sienq.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "dbmevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "svmcontext.h"

#ifdef HDTV
#include "ed_edid.h"
#include "hdtv.h"
#endif
#include "svmar.h"
#include "gfx_core.h"

/******** Global Variables **************/
static DISP_WINDOW_AND_MODE_SETTINGS f_sd_window_mode_settings = {{0}};
static DISP_WINDOW_AND_MODE_SETTINGS f_hd_window_mode_settings = {{0}};
#ifdef CDI
static USHORT sd_current_height = 0;
#endif

/* Global structure to store all the available video output group details */
AVAILABLE_VIDEO_OUTPUT_GROUPS g_available_video_op_groups = {0};

/* svm aspect ratio semaphore structure */
#ifdef USE_OSAL_INTERFACE_API
static SVMAR_MUTEX svmar_sync = {
    0,
    FALSE
};
#else
static SVMAR_SEMAPHORE svmar_sync = {
    NULL,
    FALSE,
    0,
    0
};
#endif
void SVMARInitialise(void);
static STATUS SVMAR_GetLock(void);
static STATUS SVMAR_FreeLock(void);
STATUS SVMAR_EnableOutputWindow(UBYTE video_op_group_id, UBYTE port);
STATUS SVMAR_DisableOutputWindow(UBYTE video_op_group_id, UBYTE port);
/*899281*/
#ifdef CDI
static STATUS SVMAR_GetSDLineStd(void);
#endif

static void CalculateInputWindowSizeCenterCut12_5(TV_ASPECT_RATIOS disp_aspect_ratio, 
    SVMAR_IO_WINDOW_PARAMS *input_window_params);

static void CalculateInputWindowSizeCenterCut6_25(TV_ASPECT_RATIOS disp_aspect_ratio, 
    SVMAR_IO_WINDOW_PARAMS *input_window_params);

static void CalculateInputWindowSizeCenterCut3_125(TV_ASPECT_RATIOS disp_aspect_ratio, 
    SVMAR_IO_WINDOW_PARAMS *input_window_params);

static void CalculateInputWindowSizeCenterCut14_9_BlackBars(TV_ASPECT_RATIOS disp_aspect_ratio, 
    SVMAR_IO_WINDOW_PARAMS *input_window_params);

extern STATUS GetLineStandard( BOOLEAN *allowed_625, BOOLEAN *allowed_525 );

/*******************************************************************************
 *
 *  Function Name : SVMARInitialise
 *  Description      : Aspect Ratio Initialisation function
 *
 *  Parameters      : None
 *  Return value     : None
 *
 ******************************************************************************/

void SVMARInitialise(void)
{
    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                       "AR : SVMARInitialise", "START"));

    SVMAR_GetLock();

    /* Initialise the SD video output group details */
    g_available_video_op_groups.num_video_out_groups++;
    g_available_video_op_groups.video_out_group[
        SD_VIDEO_OUTPUT_GROUP_OFFSET].video_out_group_id = SD_VIDEO_OUTPUT_GROUP_ID;
    g_available_video_op_groups.video_out_group[
        SD_VIDEO_OUTPUT_GROUP_OFFSET].video_out_group_type = STANDARD_DEFINITION;

    g_available_video_op_groups.video_out_group[
        SD_VIDEO_OUTPUT_GROUP_OFFSET].ports_connected = SD_PORT_BIT;

    SVMAR_FreeLock();

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                       "AR : SVMARInitialise", "END"));

}

/*******************************************************************************
 *
 *  Function Name : SVMAR_GetPortsCapability
 *  Description   : Function to get the ports capabilities
 *                  of SD/HD video op group
 *
 *  Parameters    :
 *      video_op_group_id [in] - video output group id (SD / HD)
 *      pPortsConnected [out] - To get the ports capabilities
 *                              of given video op group
 *  Returns       : none
 *
 ******************************************************************************/
void SVMAR_GetPortsCapability (UBYTE video_op_group_id,
                                    USHORT *pPortsConnected)
{
    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_GetPortsCapability", "START : VOGID : %d",video_op_group_id));

    SVMAR_GetLock();

    if (HD_VIDEO_OUTPUT_GROUP_ID == video_op_group_id)
    {
        /* Get the port informations of hd video output group */
        *pPortsConnected = g_available_video_op_groups.video_out_group[
                             HD_VIDEO_OUTPUT_GROUP_OFFSET].ports_connected;
    }
    else
    {
        /* Get the port informations of sd video output group */
        *pPortsConnected = g_available_video_op_groups.video_out_group[
                             SD_VIDEO_OUTPUT_GROUP_OFFSET].ports_connected;
    } /* end if - else */

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
             "AR : SVMAR_GetPortsCapability", "Ports Connected : 0x%x",*pPortsConnected));

    SVMAR_FreeLock();

    return;
}

/*******************************************************************************
 *
 *  Function Name : SVMAR_GetIOWindowParams
 *  Description   : Function to get the Input/Window parameters based on the given
 *                       video op group id and window type
 *
 *  Parameters    :
 *      video_op_group_id [in] - video output group id (SD / HD)
 *      ewindowtype [in] - Input Window / Output window
 *      pIOWindowParams [out] - Get the Input/Output window parameters based on
 *                                             video op group id and window type
 *  Returns       : none
 *
 ******************************************************************************/
void SVMAR_GetIOWindowParams(UBYTE video_op_group_id,
                                        SVMAR_WINDOW_TYPE eWindowType,
                                        SVMAR_IO_WINDOW_PARAMS *pIOWindowParams)
{
    /* local structure pointer to get the input / output window params */
    SVMAR_IO_WINDOW_PARAMS *pTempIOWindowParams = NULL;

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_GetIOWindowParams",
    "VOGID : %d : Window type : %d",video_op_group_id, eWindowType));

    SVMAR_GetLock();

    /* Validate input parameters */
    if (NULL != pIOWindowParams)
    {
        /* Check the video op group id and window type, based on that return
            Input / Output window parameters */
        if (HD_VIDEO_OUTPUT_GROUP_ID == video_op_group_id)
        {
            if (INPUT_WINDOW == eWindowType)
            {
                /* Get the input window params of hd video output group */
                pTempIOWindowParams = &(f_hd_window_mode_settings.input_window);
            }
            else
            {
                /* Get the output window params of hd video output group */
                pTempIOWindowParams = &(f_hd_window_mode_settings.output_window);
            }/* end if - else */
        }
        else
        {
            if (INPUT_WINDOW == eWindowType)
            {
                /* Get the input window params of hd video output group */
                pTempIOWindowParams = &(f_sd_window_mode_settings.input_window);
            }
            else
            {
                /* Get the output window params of hd video output group */
                pTempIOWindowParams = &(f_sd_window_mode_settings.output_window);
            }/* end if - else */

        } /* end if - else */

        if (NULL != pTempIOWindowParams)
        {
            memcpy(pIOWindowParams, pTempIOWindowParams,
                           sizeof(SVMAR_IO_WINDOW_PARAMS));
        }
    }
    else
    {
        AR_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
        "AR : SVMAR_GetIOWindowParams", "Input Window parameter is NULL"));

    }/* end if - else */

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                       "AR : SVMAR_GetIOWindowParams", "END"));

    SVMAR_FreeLock();

    return;
}


#ifndef CDI
/* CQ 853393 - For this CQ fix, in case of cdi platforms, we should not call
   this function to enable/disable pb/lb instead we should enable/disable
   pb/lb mode using output window set & enable functions to avoid stretch and
   then pb/lb */
/*******************************************************************************
 *
 *  Function Name : SVMAR_EnableLetterBox_PillarBox_Mode
 *  Description   : Function to enable/disable letterbox/pillarbox mode
 *                       of the given port of given video output group
 *
 *  Parameters    :
 *      video_op_group_id [in] - video output group id (SD / HD)
 *      PortId [in] : Port number in which the settings has to be appiled
 *      LBMode [in] - Boolean Flag to indicate whether letter box mode
 *                    has to be enabled or disabled
 *      PBMode [in] - Boolean Flag to indicate whether pillar box mode
 *                    has to be enabled or disabled
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
HDI_STATUS SVMAR_EnableLetterBox_PillarBox_Mode (UBYTE video_op_group_id,
                             UBYTE PortId, BOOLEAN LBMode, BOOLEAN PBMode)
{
    /* Return value */
    HDI_STATUS RetVal = OK;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_EnableLetterBox_PillarBox_Mode",
    "START : Port Index %d : LBMode : %d PBMOde : %d",PortId, LBMode, PBMode));
    RetVal = HDIEnableHDLetterPillarboxXt(decoder,
                        (AV_PORT)PortId, LBMode, PBMode);
    /* If above function returned with FEATURE_NOT_SUPPORTED for sd,
        try with old HDI interfaces */
    if((FEATURE_NOT_SUPPORTED == RetVal) &&
       (SD_VIDEO_OUTPUT_GROUP_ID == video_op_group_id))
    {
        AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
        "AR : SVMAR_EnableLetterBox_PillarBox_Mode", " FEATURE NOT SUPPORTED"));
        RetVal = HDIEnableLetterboxModeXt(decoder, LBMode);
        RetVal = HDIEnablePillarBoxModeXt(decoder, PBMode);
    }/* end if */

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_EnableLetterBox_PillarBox_Mode","END : Return Value : %d",RetVal));

    return RetVal;

}

#else

/*******************************************************************************
 *
 *  Function Name : SVMAR_ConstructOutputWindowForLetterPillarBox
 *  Description   : Function to construct ouput winodw for letter box
 *                  and pillar box mode
 *
 *  Parameters    :
 *      video_op_group_id [in] - video output group id (SD / HD)
 *      PortId [in] : Port number in which the settings has to be appiled
 *      letter_box_mode [in] -  Letter box mode to indicate the size of letter box
 *                              to be enabled
 *      pillar_box_mode [in] - Pillar box mode to indicate whether pillar box mode
 *                    has to be enabled or disabled
 *      bInputWindowEnable [in] - Boolean Flag to indicate whether ip window
 *                                has to be enabled or disabled
 *      bOutputWindowEnable [in] - Boolean Flag to indicate whether op window
 *                                 has to be enabled or disabled
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
HDI_STATUS SVMAR_ConstructOutputWindowForLetterPillarBox (UBYTE video_op_group_id,
             UBYTE PortId, SVMAR_LB_Mode letter_box_mode, SVMAR_PB_Mode pillar_box_mode, BOOLEAN bIpMode, BOOLEAN bOpMode)
{
    /* Return value */
    HDI_STATUS RetVal = OK;
    SVMAR_IO_WINDOW_PARAMS OutputWindowParams = {0,0,FULL_WIDTH,FULL_HEIGHT};
    SVMAR_IO_WINDOW_PARAMS InputWindowParams = {0,0,FULL_WIDTH,FULL_HEIGHT};

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_ConstructOutputWindowForLetterPillarBox",
    "START : Port Index %d : letter_box_mode : %d pillar_box_mode : %d IPWindow : %d OpWindow : %d",PortId, letter_box_mode, pillar_box_mode,bIpMode,bOpMode));


    /* In foutput window is FALSE (FSV) and if pillar box or letter box
       is enabled calculate output window window for that based on
       the current resolution */
    if(FALSE == bOpMode)
    {
        if((PB_NONE != pillar_box_mode) || (LB_NONE != letter_box_mode))
        {
            if(OK != SVMAR_GetVideoResolutionParams(video_op_group_id, PortId, &OutputWindowParams))
            {
                AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "AR : SVMAR_ConstructOutputWindowForLetterPillarBox",
                "SVMAR_GetVideoResolutionParams failed"));
            }
            /* we should not store op window enable state in output winodw state machine,
              here it is made TRUE becoz we have to set the op window for pb/lb mode */
            bOpMode = TRUE;
        }

    }
    else
    {
        /* if outout window is enabled , get the output window parmas */
        SVMAR_GetIOWindowParams(video_op_group_id, OUTPUT_WINDOW, &OutputWindowParams);
    }

        /* If ip window is disabled, calculate the op window params */
    if(PB_12_5_PERCENT == pillar_box_mode)
        {
            OutputWindowParams.x_position += (OutputWindowParams.width)/8;
            OutputWindowParams.width -= (OutputWindowParams.width)/4;
        }
    else if(PB_6_25_PERCENT == pillar_box_mode)
    {
        OutputWindowParams.x_position += (OutputWindowParams.width)/16;      /* 6.25% */
        OutputWindowParams.width      -= (OutputWindowParams.width)/8;       /* (100% - 12.5%) = 87.5%*/
        bIpMode = TRUE;
    }
    else if(LB_12_5_PERCENT == letter_box_mode)
        {
            OutputWindowParams.y_position += (OutputWindowParams.height)/8;
            OutputWindowParams.height -= (OutputWindowParams.height)/4;
        }
    else if(LB_7_14_PERCENT == letter_box_mode)
    {
        OutputWindowParams.y_position   += ((OutputWindowParams.height * 3)/42);        /* 7.14% */
        OutputWindowParams.height       -= (2 * ((OutputWindowParams.height * 3)/42));  /* (100% - 14.28%) = 85.72% */
        bIpMode = TRUE;
    }

    /* If OutPut Mode has to be enabled Set the output window using the
       window params that are set by engine, if output winodw has to be disabled
       and current dispaly format is either pb/lb set output window params based
       on the display mode */
    if(TRUE == bOpMode)
    {
        RetVal = SVMAR_SetInputOutputWindow(video_op_group_id,PortId,OUTPUT_WINDOW,&OutputWindowParams);
    }

    if(TRUE == bIpMode)/* if input window has to be enabled get the ip window params and set it */
    {
        SVMAR_GetIOWindowParams(video_op_group_id, INPUT_WINDOW, &InputWindowParams);
        RetVal = SVMAR_SetInputOutputWindow(video_op_group_id,PortId,INPUT_WINDOW,&InputWindowParams);
    }

    /* enable/disable the input and output window  */
    if(OK == RetVal)
    {
       RetVal = SVMAR_EnableIOWindow(video_op_group_id, PortId, bIpMode , bOpMode);
    }

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_ConstructOutputWindowForLetterPillarBox","END : Return Value : %d",RetVal));

    return RetVal;

}


#endif

/*******************************************************************************
 *
 *  Function Name : SVMAR_SetInputOutputWindow
 *  Description   : Function to set input/output window of the given port
 *                  of given video output group
 *
 *  Parameters    :
 *      video_op_group_id [in] - video output group id (SD / HD)
 *      PortId [in] : Port number in which the settings has to be appiled
 *      ewindowtype [in] - Input Window / Output window
 *      pIOWindowParams [in] - Set the Input/Output window parameters based on
 *                                             video op group id and window type
 *  Returns       : none
 *
 ******************************************************************************/
HDI_STATUS SVMAR_SetInputOutputWindow (
            UBYTE video_op_group_id, UBYTE PortId, SVMAR_WINDOW_TYPE eWindowType,
            SVMAR_IO_WINDOW_PARAMS *pIOWindowParams)
{
    /* Return value */
    HDI_STATUS RetVal = NOT_OK;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_SetInputOutputWindow",
    "START : Port Index : %d Window Type : %d",PortId, eWindowType));

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_SetInputOutputWindow",
    "Window Params : x - %d y - %d width - %d height - %d ",pIOWindowParams->x_position,
    pIOWindowParams->y_position, pIOWindowParams->width, pIOWindowParams->height));

    if (INPUT_WINDOW == eWindowType)
    {
        RetVal = HDISetHDInputVideoWindowXt (decoder, (AV_PORT)PortId,
                                                          pIOWindowParams->x_position,
                                                          pIOWindowParams->y_position,
                                                          pIOWindowParams->width,
                                                          pIOWindowParams->height);
        /* If above function returned with FEATURE_NOT_SUPPORTED for sd,
             try with old HDI interfaces */
        if((FEATURE_NOT_SUPPORTED == RetVal) &&
           (SD_VIDEO_OUTPUT_GROUP_ID == video_op_group_id))
        {
            RetVal = HDISetInputVideoWindowXt (decoder,
                          pIOWindowParams->x_position,
                          pIOWindowParams->y_position,
                          pIOWindowParams->width,
                          pIOWindowParams->height);
        }/* end if */
    }
    else
    {
        RetVal = HDISetHDOutputVideoWindowXt (decoder, (AV_PORT)PortId,
                         pIOWindowParams->x_position,
                         pIOWindowParams->y_position,
                         pIOWindowParams->width,
                         pIOWindowParams->height);
        /* If above function returned with FEATURE_NOT_SUPPORTED for sd,
             try with old HDI interfaces */
        if((FEATURE_NOT_SUPPORTED == RetVal) &&
           (SD_VIDEO_OUTPUT_GROUP_ID == video_op_group_id))
        {
            RetVal = HDISetOutputVideoWindowXt (decoder,
                          pIOWindowParams->x_position,
                          pIOWindowParams->y_position,
                          pIOWindowParams->width,
                          pIOWindowParams->height);
        }/* end if */

      }

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_SetInputOutputWindow","END : Return Value : %d",RetVal));

    return RetVal;

}

/*******************************************************************************
 *
 *  Function Name : SVMAR_EnableIOWindow
 *  Description   : Function to enable input / output window of given port
 *                  of given video output group
 *
 *  Parameters    :
 *      video_op_group_id [in] - video output group id (SD / HD)
 *      PortId [in] : Port number in which the settings has to be appiled
 *      bInputWindowEnable [in] - Boolean Flag to indicate whether ip window
 *                                has to be enabled or disabled
 *      bOutputWindowEnable [in] - Boolean Flag to indicate whether op window
 *                                 has to be enabled or disabled
 *  Returns       : none
 *
 ******************************************************************************/
HDI_STATUS SVMAR_EnableIOWindow (
                    UBYTE video_op_group_id, UBYTE PortId,
                    BOOLEAN bInputWindowEnable, BOOLEAN bOutputWindowEnable)
{
    /* Return value */
    HDI_STATUS RetVal = OK;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_EnableIOWindow", "START : IPW : %d OPW : %d",
    bInputWindowEnable, bOutputWindowEnable));

    RetVal = HDIEnableHDIOVideoWindowsXt (decoder,
                    (AV_PORT)PortId, bInputWindowEnable, bOutputWindowEnable);

    /* If above function returned with FEATURE_NOT_SUPPORTED for sd,
        try with old HDI interfaces */
    if((FEATURE_NOT_SUPPORTED == RetVal) &&
       (SD_VIDEO_OUTPUT_GROUP_ID == video_op_group_id))
    {
        RetVal = HDIEnableIOVideoWindowsXt (decoder,
                       bInputWindowEnable, bOutputWindowEnable);
    }/* end if */

    if (OK == RetVal)
    {
        AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "AR : SVMAR_EnableIOWindow", "IP window state is %d : OP window state is %d",
        bInputWindowEnable, bOutputWindowEnable));

    }/* end if */

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_EnableIOWindow","END : Return Value : %d",RetVal));

    return RetVal;

}

/*******************************************************************************
 *
 *  Function Name : CalculateInputWindowSizeCenterCut12_5
 *  Description   : Calculate input window for DF_CENTER_CUT_12_5_PERCENT
 *
 *  Parameters    :
 *      disp_aspect_ratio   [in]  : display aspect ratio
 *      input_window_params [out] : input window parameter
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CalculateInputWindowSizeCenterCut12_5(TV_ASPECT_RATIOS disp_aspect_ratio, 
    SVMAR_IO_WINDOW_PARAMS *input_window_params)
{
    if(TV_4_3 == disp_aspect_ratio)
    {
        input_window_params->x_position = HORIZ_12_5_PERCENT;
        input_window_params->y_position = Y_POSITION_ZERO;
        input_window_params->width      = WIDTH_75_PERCENT;
        input_window_params->height     = FULL_HEIGHT;
    }
    else
    {
        input_window_params->x_position = X_POSITION_ZERO;
        input_window_params->y_position = VERT_12_5_PERCENT;
        input_window_params->width      = FULL_WIDTH;
        input_window_params->height     = HEIGHT_75_PERCENT;
    }
}

/*******************************************************************************
 *
 *  Function Name : CalculateInputWindowSizeCenterCut6_25
 *  Description   : Calculate input window for DF_CENTER_CUT_6_25_PERCENT
 *
 *  Parameters    :
 *      disp_aspect_ratio   [in]  : display aspect ratio
 *      input_window_params [out] : input window parameter
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CalculateInputWindowSizeCenterCut6_25(TV_ASPECT_RATIOS disp_aspect_ratio, 
    SVMAR_IO_WINDOW_PARAMS *input_window_params)
{
    if(TV_4_3 == disp_aspect_ratio)
    {
        input_window_params->x_position = HORIZ_6_25_PERCENT;
        input_window_params->y_position = Y_POSITION_ZERO;
        input_window_params->width      = WIDTH_87_5_PERCENT;
        input_window_params->height     = FULL_HEIGHT;
    }
    else
    {
        input_window_params->x_position = X_POSITION_ZERO;
        input_window_params->y_position = VERT_6_25_PERCENT;
        input_window_params->width      = FULL_WIDTH;
        input_window_params->height     = HEIGHT_87_5_PERCENT;
    }
}

/*******************************************************************************
 *
 *  Function Name : CalculateInputWindowSizeCenterCut3_125
 *  Description   : Calculate input window for DF_CENTER_CUT_3_125_PERCENT
 *
 *  Parameters    :
 *      disp_aspect_ratio   [in]  : display aspect ratio
 *      input_window_params [out] : input window parameter
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CalculateInputWindowSizeCenterCut3_125(TV_ASPECT_RATIOS disp_aspect_ratio, 
    SVMAR_IO_WINDOW_PARAMS *input_window_params)
{
    if(TV_4_3 == disp_aspect_ratio)
    {
        input_window_params->x_position = HORIZ_3_125_PERCENT;
        input_window_params->y_position = Y_POSITION_ZERO;
        input_window_params->width      = WIDTH_93_75_PERCENT;
        input_window_params->height     = FULL_HEIGHT;
    }
    else
    {
        input_window_params->x_position = X_POSITION_ZERO;
        input_window_params->y_position = VERT_3_125_PERCENT;
        input_window_params->width      = FULL_WIDTH;
        input_window_params->height     = HEIGHT_93_75_PERCENT;
    }
}

/*******************************************************************************
 *
 *  Function Name : CalculateInputWindowSizeCenterCut14_9_BlackBars
 *  Description   : Calculate input window for DF_CENTER_CUT_TO_14_9_AND_BLACK_BARS
 *
 *  Parameters    :
 *      disp_aspect_ratio   [in]  : display aspect ratio
 *      input_window_params [out] : input window parameter
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CalculateInputWindowSizeCenterCut14_9_BlackBars(TV_ASPECT_RATIOS disp_aspect_ratio, 
    SVMAR_IO_WINDOW_PARAMS *input_window_params)
{
    if(TV_4_3 == disp_aspect_ratio)
    {
        input_window_params->x_position    = HORIZ_6_25_PERCENT;
        input_window_params->y_position    = Y_POSITION_ZERO;
        input_window_params->width         = WIDTH_87_5_PERCENT;
        input_window_params->height        = FULL_HEIGHT;
    }
    else
    {
        input_window_params->x_position    = X_POSITION_ZERO;
        input_window_params->y_position    = VERT_7_14_PERCENT;
        input_window_params->width         = FULL_WIDTH;
        input_window_params->height        = HEIGHT_85_72_PERCENT;
    }
}

/*******************************************************************************
 *
 *  Function Name : SVMAR_Apply_AspectRatio_DisplayFormat
 *  Description   : Function to apply the given display settings of given port no given
 *                       video output group
 *
 *  Parameters    :
 *      video_out_group_id [in] - video output group id (SD / HD)
 *      PortId [in] : Port number in which the settings has to be appiled
 *      disp_aspect_ratio [in] : display aspect ratio has to be set
 *      display_format [in] : display format has to be set
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SVMAR_Apply_AspectRatio_DisplayFormat (
             UBYTE video_out_group_id,UBYTE PortId, TV_ASPECT_RATIOS disp_aspect_ratio,
             DISPLAY_FORMAT display_format)
{
    STATUS RetVal = OK;
    HDI_STATUS hdistatus = OK;
    SVMAR_IO_WINDOW_PARAMS InputWindowParams = {0};
    VIDEO_STATUS current_video_status = {VIDEO_RUNNING,0,0,AR16_9,FR_25HZ,FALSE};
    BOOLEAN bLetterBoxMode = FALSE;
    SVMAR_LB_Mode letter_box_type = LB_NONE;
    BOOLEAN bPillarboxMode = FALSE;
    SVMAR_PB_Mode pillar_box_type = PB_NONE;
    BOOLEAN bIPwindowSet = FALSE;
    BOOLEAN bOPwindowEnabledState = FALSE;
    BOOLEAN bWSSMode = FALSE;
    SCART_PIN8_LEVELS eScartPinLevel = ASPECT_RATIO_4_3;
    ASPECT_RATIOS hdi_ar = AR16_9;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_Apply_AspectRatio_DisplayFormat", "VOGID : %d Port : %d AR : %d DF : %d",
    video_out_group_id, PortId, disp_aspect_ratio, display_format));

   do
   {
        ConvertAPIAspectRatioToHDIAspectRatio( disp_aspect_ratio, &hdi_ar);
        hdistatus = HDISetHDTVAspectRatioXt(decoder, (AV_PORT)PortId, hdi_ar);
        if((FEATURE_NOT_SUPPORTED == hdistatus) &&
            (SD_VIDEO_OUTPUT_GROUP_ID == video_out_group_id))
        {
            AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "AR : SVMAR_Apply_AspectRatio_DisplayFormat",
            "HDISetHDTVAspectRatioXt returned FEATURE_NOT_SUPPORTED for SD"));
            hdistatus = HDISetTVAspectRatioXt(decoder, disp_aspect_ratio);
        }

        if(OK != hdistatus)
        {
            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "AR : SVMAR_Apply_AspectRatio_DisplayFormat", "HDI Set Aspect Ratio failed"));

            RetVal = ERROR;
            /* break from the for loop */
            break;
        }

        if (AR16_9 == hdi_ar)
        {
            bWSSMode = TRUE;
            eScartPinLevel = ASPECT_RATIO_16_9;
        }

        /* Get the current video status */
        if(OK != HDIGetVideoStatusXt(decoder,&current_video_status))
        {
            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "AR : SVMAR_Apply_AspectRatio_DisplayFormat", "HDIGetVideoStatusXt failed"));
            RetVal = ERROR;
            /* break from the do-while loop */
            break;
        }

        InputWindowParams.x_position = X_POSITION_ZERO;
        InputWindowParams.y_position = Y_POSITION_ZERO;
        InputWindowParams.width = FULL_WIDTH;
        InputWindowParams.height = FULL_HEIGHT;

        /* if video aspect ratio and display aspect ratio are not same, apply aspect ratio */
        if ((current_video_status.pel_aspect_ratio != hdi_ar) && (disp_aspect_ratio != TV_ALL_RATIOS))
        {
            AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "AR : SVMAR_Apply_AspectRatio_DisplayFormat",
            " Video AR %d mismatches with DAR : %d",
            current_video_status.pel_aspect_ratio, hdi_ar));

            /* Apply display formats */
            switch (display_format)
            {
                case DF_LETTER_BOX:
                {
                    bLetterBoxMode = TRUE;
                    letter_box_type = LB_12_5_PERCENT;
                }
                break;

                case DF_PILLAR_BOX:
                {
                    bPillarboxMode = TRUE;
                    pillar_box_type = PB_12_5_PERCENT;
                }
                break;

                case DF_CENTER_CUT_12_5_PERCENT:
                {
                    CalculateInputWindowSizeCenterCut12_5(disp_aspect_ratio, 
                        &InputWindowParams);
                    bIPwindowSet = TRUE;
                }
                break;

                case DF_CENTER_CUT_6_25_PERCENT:
                {
                    CalculateInputWindowSizeCenterCut6_25(disp_aspect_ratio, 
                        &InputWindowParams);
                    bIPwindowSet = TRUE;
                    }
                break;

                case DF_CENTER_CUT_3_125_PERCENT:
                {
                    CalculateInputWindowSizeCenterCut3_125(disp_aspect_ratio, 
                        &InputWindowParams);
                    bIPwindowSet = TRUE;
                }
                break;

                case DF_CENTER_CUT_TO_14_9_AND_BLACK_BARS:
                {
                    CalculateInputWindowSizeCenterCut14_9_BlackBars(disp_aspect_ratio, 
                        &InputWindowParams);

                    if(TV_4_3 == disp_aspect_ratio) /* 16:9 -> 14:9 -> 4:3 */
                    {
                        bLetterBoxMode  = TRUE;
                        letter_box_type = LB_7_14_PERCENT;
                    }
                    else /* 4:3 -> 14:9 -> 16:9 */
                    {
                        bPillarboxMode  = TRUE;
                        pillar_box_type = PB_6_25_PERCENT;
                    }
                    bIPwindowSet = TRUE;
                }
                break;

                case DF_PASS_THROUGH:
                {
                    /*In case of Pass through, the display aspect ratio
                            must be set to input video's aspect ratio*/
                    hdistatus = HDISetHDTVAspectRatioXt(decoder,
                                                       (AV_PORT)PortId,
                                                       current_video_status.pel_aspect_ratio);
                    if((FEATURE_NOT_SUPPORTED == hdistatus) &&
                       (SD_VIDEO_OUTPUT_GROUP_ID == video_out_group_id))
                    {
                        hdistatus = HDISetTVAspectRatioXt(decoder,
                                              ((current_video_status.pel_aspect_ratio == AR16_9)? TV_16_9: TV_4_3));
                    }

                    if (AR16_9 == current_video_status.pel_aspect_ratio)
                    {
                        bWSSMode = TRUE;
                        eScartPinLevel = ASPECT_RATIO_16_9;
                    }
                    else
                    {
                        bWSSMode = FALSE;
                        eScartPinLevel = ASPECT_RATIO_4_3;
                    }
                }
                break;

                case DF_FIT_TO_SCREEN:
                break;

                default:
                break;

            }/* end switch */
        }
    }while(0);/* end do - while loop */

/* CQ 853393 - Different call sequences made for HDI and CDI because
   SVMAR_EnableLetterBox_PillarBox_Mode shuld not be called on CDI platforms
   instaed output winodw has to set based on display mode pb/lb*/
#ifndef CDI

    /* Enable/Disable letter box / pillar box mode */
    hdistatus = SVMAR_EnableLetterBox_PillarBox_Mode(video_out_group_id,
                                     PortId, bLetterBoxMode, bPillarboxMode);

    if (OK == hdistatus)
    {
        /* Set the input window only if input window has to enabled */
        if(bIPwindowSet)
        {
            hdistatus = SVMAR_SetInputOutputWindow (video_out_group_id, PortId,
                                                INPUT_WINDOW,&InputWindowParams);
        }

        if (OK == hdistatus)
        {
            /* Enable the input window with current output window status */
            bOPwindowEnabledState = SVMAR_IsIOWindowEnabled (video_out_group_id,
                                                             OUTPUT_WINDOW);

            hdistatus = SVMAR_EnableIOWindow(video_out_group_id, PortId,
                                           bIPwindowSet, bOPwindowEnabledState);

        }/* end if */
    }/* end if */

#else

    if(bIPwindowSet)
    {
        /* Set the input window */
        SVMAR_StoreIOWindowParams(video_out_group_id,INPUT_WINDOW,
                                  InputWindowParams.x_position,
                                  InputWindowParams.y_position,
                                  InputWindowParams.width,
                                  InputWindowParams.height);
    }

    if(OK == hdistatus)
    {
        /* Enable the input window with current output window status */
        bOPwindowEnabledState = SVMAR_IsIOWindowEnabled (video_out_group_id,
                                                             OUTPUT_WINDOW);

        /* Enable/Disable letter box / pillar box mode */
        hdistatus = SVMAR_ConstructOutputWindowForLetterPillarBox(video_out_group_id,
                     PortId, letter_box_type, pillar_box_type,bIPwindowSet, bOPwindowEnabledState);
    }

    bLetterBoxMode = bLetterBoxMode; /* For PClint */
    bPillarboxMode = bPillarboxMode; /* For PClint */

#endif /* CDI */

    if(OK != hdistatus)
    {
        AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
        "AR : SVMAR_Apply_AspectRatio_DisplayFormat", "HDI call failed"));
        RetVal = ERROR;
    }/* end if */

    if (OK == RetVal)
    {
        /* Signalling on scart pin should be done only for SD */
        if (SD_VIDEO_OUTPUT_GROUP_ID == video_out_group_id)
        {
            /* Enable or Disable WSS based on the variable state bWSSmode */
            EnableOrDisableWSS (PortId, bWSSMode);
            if(OK != HDISetScartPin8(PIN_8_INACTIVE, eScartPinLevel))
            {
                AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "AR : SVMAR_Apply_AspectRatio_DisplayFormat", "HDI set scart pin call failed"));
            }
        }
    }/* end if */

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
       "AR : SVMAR_Apply_AspectRatio_DisplayFormat", "END : Status : %x",RetVal));

    return RetVal;

}


/*******************************************************************************
 *
 *  Function Name : SVMAR_EnableOutputWindow
 *  Description   : Function used to enable output window
 *
 *  Parameters    :
 *      video_op_group_id [in] - video output group id (SD / HD)
 *      port [in] - port in which output window has to be enabled
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SVMAR_EnableOutputWindow(UBYTE video_op_group_id, UBYTE port)
{
    BOOLEAN InputWindowEnabled = FALSE;
    HDI_STATUS hdistatus = OK;
    STATUS RetVal = OK;
    SVMAR_MODE_OF_DISPLAY_SETTINGS DispSettings = {FALSE, TV_4_3, DF_PASS_THROUGH, OVERRIDE_CURRENT_SERVICE};
    SVMAR_IO_WINDOW_PARAMS OutputWindowParams = {0};
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;

#ifdef CDI
    SVMAR_PB_Mode pillar_box_mode = PB_NONE;
    SVMAR_LB_Mode letter_box_mode = LB_NONE;
#endif
    VIDEO_STATUS current_video_status = {VIDEO_RUNNING,0,0,AR16_9,FR_25HZ,FALSE};
    ASPECT_RATIOS hdi_ar = AR16_9;

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_EnableOutputWindow",
    "START : VOGID : %d Port : %d",video_op_group_id, port));

    decoder=GetDefaultContextDecoder();

    RetVal = SVMAR_Get_Preferred_OverRide_Active_DisplaySettings (
                        video_op_group_id, SVMAR_GET_CURRENT_DF_TYPE, &DispSettings);

    /* Get the Output window parameters that are set for this video op group */
    SVMAR_GetIOWindowParams (video_op_group_id,OUTPUT_WINDOW, &OutputWindowParams);

    /* if input window is not enabled, check the output window settings */
    InputWindowEnabled = SVMAR_IsIOWindowEnabled(video_op_group_id, INPUT_WINDOW);

    if(TRUE == GetARConfigParam())
    {
        /* Get the current video status */
        if(OK != HDIGetVideoStatusXt(decoder,&current_video_status))
        {
            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "AR : SVMAR_EnableOutputWindow", "HDIGetVideoStatusXt failed"));
        }

        ConvertAPIAspectRatioToHDIAspectRatio( DispSettings.aspect_ratio , &hdi_ar);

        if ((current_video_status.pel_aspect_ratio != hdi_ar) && (DispSettings.aspect_ratio != TV_ALL_RATIOS))
        {
            if ((DispSettings.display_format == DF_CENTER_CUT_3_125_PERCENT) ||
            (DispSettings.display_format == DF_CENTER_CUT_6_25_PERCENT) ||
            (DispSettings.display_format == DF_CENTER_CUT_12_5_PERCENT))
            {
                InputWindowEnabled = TRUE;
            }
/* CQ 853393 -Different call sequences made for HDI and CDI because
   SVMAR_EnableLetterBox_PillarBox_Mode shuld not be called on CDI platforms
   instaed output winodw has to set based on display mode pb/lb
   If display format is pb/lb and config param is set we should
   apply pb/lb mode using output window params */
#ifdef CDI
            else if(DispSettings.display_format == DF_LETTER_BOX)
            {
                letter_box_mode = LB_12_5_PERCENT;
            }
            else if(DispSettings.display_format == DF_PILLAR_BOX)
            {
                pillar_box_mode = PB_12_5_PERCENT;
            }
            else if(DispSettings.display_format == DF_CENTER_CUT_TO_14_9_AND_BLACK_BARS)
            {
                InputWindowEnabled = TRUE;

                if(TV_4_3 == DispSettings.aspect_ratio) /* 16:9 -> 14:9 -> 4:3 */
                {
                    letter_box_mode = LB_7_14_PERCENT;
                }
                else /* 4:3 -> 14:9 -> 16:9 */
                {
                    pillar_box_mode = PB_6_25_PERCENT;
                }
            }
#endif
        }
    }

#ifdef CDI
    /* CQ 853393 - Different call sequences made for HDI and CDI because
       SVMAR_EnableLetterBox_PillarBox_Mode shuld not be called on CDI platforms
       instaed output winodw has to set based on display mode pb/lb*/

    /* Output window is enabled successfully, update the global flag */
    SVMAR_StoreIOWindowEnableState(video_op_group_id, OUTPUT_WINDOW, TRUE);

    hdistatus = SVMAR_ConstructOutputWindowForLetterPillarBox(video_op_group_id,
                               port, letter_box_mode, pillar_box_mode,InputWindowEnabled,TRUE);

    /* To suppress pc lint warning */
    if(OK != hdistatus)
    {
        AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "AR : SVMAR_EnableOutputWindow",
        "SVMAR_ConstructOutputWindowForLetterPillarBox failed ,Return Value : %d",hdistatus));
    }


#else

    /* Set the Output Window parameters */
    hdistatus = SVMAR_SetInputOutputWindow (video_op_group_id, port,
                            OUTPUT_WINDOW, &OutputWindowParams);
    /* Enable the output window */
    hdistatus = SVMAR_EnableIOWindow (video_op_group_id, port,
                              InputWindowEnabled, TRUE);

    /* Output window is enabled successfully, update the global flag */
    SVMAR_StoreIOWindowEnableState(video_op_group_id, OUTPUT_WINDOW, TRUE);

    /* To suppress pc lint warning */
    if(OK != hdistatus)
    {
        AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "AR : SVMAR_EnableOutputWindow", "HDI call failed Return Value : %d",hdistatus));
    }

    if (FALSE == InputWindowEnabled)
    {

      /* If core config parameter KEEP_DISPLAY_FORMAT_IN_DOWNSCALED_VIDEO
          is not set, disable the display formats in output window */
      if (FALSE == GetARConfigParam())
      {
          hdistatus = SVMAR_EnableLetterBox_PillarBox_Mode(video_op_group_id,
                                                         port, FALSE, FALSE);
          SVMAR_EnableIOWindow (video_op_group_id, port, FALSE, TRUE);
      }

    }

#endif

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_EnableOutputWindow", "END : Return Value : %d",RetVal));

    return RetVal;
}
/*******************************************************************************
 *
 *  Function Name : SVMAR_DisableOutputWindow
 *  Description   : Function used to disable output window
 *
 *  Parameters    :
 *      video_op_group_id [in] - video output group id (SD / HD)
 *      port [in] - port in which output window has to be disabled
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SVMAR_DisableOutputWindow(UBYTE video_op_group_id, UBYTE port)
{
    STATUS RetVal = NOT_OK;
    SVMAR_MODE_OF_DISPLAY_SETTINGS DispSettings = {FALSE, TV_4_3, DF_PASS_THROUGH, OVERRIDE_CURRENT_SERVICE};
    SVMAR_IO_WINDOW_PARAMS OutputWindowParams = {0};
    BOOLEAN InputWindowEnabled = FALSE;
#ifndef CDI
    HDI_STATUS hdistatus;
#endif

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_DisableOutputWindow",
    "START : VOGID : %d Port : %d",video_op_group_id, port));

    RetVal = SVMAR_Get_Preferred_OverRide_Active_DisplaySettings (
                video_op_group_id, SVMAR_GET_CURRENT_DF_TYPE, &DispSettings);

    /* Get the Output window parameters that are set for this video op group */
    SVMAR_GetIOWindowParams (video_op_group_id,OUTPUT_WINDOW, &OutputWindowParams);

    InputWindowEnabled = SVMAR_IsIOWindowEnabled(video_op_group_id, INPUT_WINDOW);

    if((DispSettings.display_format == DF_CENTER_CUT_3_125_PERCENT) ||
       (DispSettings.display_format == DF_CENTER_CUT_6_25_PERCENT) ||
       (DispSettings.display_format == DF_CENTER_CUT_12_5_PERCENT) ||
       (DispSettings.display_format == DF_CENTER_CUT_TO_14_9_AND_BLACK_BARS))
    {
        InputWindowEnabled = TRUE;
    }

    SVMAR_StoreIOWindowEnableState (video_op_group_id, OUTPUT_WINDOW, FALSE);

    /* If input window is enabled we need not apply display format.
       If Config param is set, display format would have been applied already. So no need to reapply
       Here we need to check whether the state of input window which is
       enabled by engine */

    if (TRUE != SVMAR_IsIOWindowEnabled(video_op_group_id, INPUT_WINDOW))
    {
        /* Apply the display mode settings */
        if(OK != SVMAR_Apply_AspectRatio_DisplayFormat (
                 video_op_group_id, port, DispSettings.aspect_ratio,
                 DispSettings.display_format))
        {
            AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "AR : SVMAR_DisableOutputWindow", "SVMAR_Apply_AspectRatio_DisplayFormatfailed"));
        }
    }
    else
    {
        /* ULive00973154 - Porting the changes from Bharti MNT to main for this CQ
           If we try to disable the output window when input window is enabled, this case was
           not handled earlier . Now the below part of code for that case */
        if(OK != SVMAR_EnableIOWindow(video_op_group_id,port,
                    InputWindowEnabled, FALSE))
        {
            AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "AR : SVMAR_DisableOutputWindow", "SVMAR_EnableIOWindow failed"));
        }
    }

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_DisableOutputWindow", "END : Return Value : %d",RetVal));

    return RetVal;
}


/*******************************************************************************
 *
 *  Function Name : SVMAR_HandleOutputWindow
 *  Description   : Function used to enable or disable the output window
 *
 *  Parameters    :
 *      video_op_group_id [in] - video output group id (SD / HD)
 *      PortsConnected [in] - Available ports for this given video op group
 *      OutputMode [in] - Ouput mode whether it has to enable or disable
 *                                 FALSE - to disable output window
 *                                 TRUE - to enable output window
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SVMAR_HandleOutputWindow(UBYTE video_op_group_id,
                                USHORT PortsConnected,
                                BOOLEAN OutputMode)
{
    /* Return value */
    STATUS RetVal = OK;
    /* Variable to store the port no */
    UBYTE PortNo = 0;
    /* Local variable to travserse inside for loop */
    UBYTE Index_Ports = 0;

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_HandleOutputWindow",
    "START : VOPGID : %d , Ports Connected : 0x%x : OP Mode %d",
    video_op_group_id, PortsConnected, OutputMode));

    for (Index_Ports = 0; Index_Ports < MAX_AV_PORTS; Index_Ports++)
    {
        PortNo = (UBYTE)(1 << Index_Ports);
        RetVal = OK;

        /* find the port no of corresponding video op group */
        if(PortsConnected & PortNo)
        {
            /* If output window has to be enabled */
            if (TRUE == OutputMode)
            {
                RetVal = SVMAR_EnableOutputWindow(video_op_group_id, Index_Ports);
            }
            else             /* If output window has to be disabled */
            {
                RetVal = SVMAR_DisableOutputWindow(video_op_group_id, Index_Ports);
            }
        }
    }


    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_HandleOutputWindow", "END : Status : %x", RetVal));

    return RetVal;
}

/*******************************************************************************
 *
 *  Function Name : SVMAR_HandleInputWindow
 *  Description   : Function used to enable or disable the input window
 *
 *  Parameters    :
 *      video_op_group_id [in] - video output group id (SD / HD)
 *      PortsConnected [in] - Available ports for this given video op group
 *      InputMode [in] - Input mode whether it has to enable or disable
 *                                 FALSE - to disable input window
 *                                 TRUE - to enable input window
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS SVMAR_HandleInputWindow (UBYTE video_op_group_id,
                                                         USHORT PortsConnected, BOOLEAN InputMode)
{
    STATUS RetVal = NOT_OK;
    HDI_STATUS hdistatus = OK;
    UBYTE PortNo = 0;
    UBYTE Index_Ports = 0;
    SVMAR_IO_WINDOW_PARAMS InPutWindowParams = {0};
    SVMAR_MODE_OF_DISPLAY_SETTINGS DispSettings = {FALSE, TV_4_3, DF_PASS_THROUGH, OVERRIDE_CURRENT_SERVICE};
    BOOLEAN OutputWindowEnabled = FALSE;

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_HandleInputWindow",
    "START : VOPGID : %d , Ports Connected : 0x%x : IP Mode %d",
    video_op_group_id, PortsConnected, InputMode));

    /* Check which display mode is set and reapply the changes again once the
        input window is disabled */

    RetVal = SVMAR_Get_Preferred_OverRide_Active_DisplaySettings (
                        video_op_group_id, SVMAR_GET_CURRENT_DF_TYPE, &DispSettings);

    if(OK == RetVal)
    {
        /* Get the Input window parameters that are set for this video op group */
        SVMAR_GetIOWindowParams (video_op_group_id, INPUT_WINDOW,
        &InPutWindowParams);

        OutputWindowEnabled = SVMAR_IsIOWindowEnabled(video_op_group_id, OUTPUT_WINDOW);

        for (Index_Ports = 0; Index_Ports < MAX_AV_PORTS; Index_Ports++)
        {
            PortNo = (UBYTE)(1 << Index_Ports);

            /* find the port no of corresponding video op group */
            if(PortsConnected & PortNo)
            {
                /* If input window has to be enabled */
                if (TRUE == InputMode)
                {

/* CQ 900185 - Clone of 897019 - In case of CDI projects, input/output window was not set if
   dispaly mode is selected as other than PillarBox and LetterBox because of the below condition
   input/output window has to be set regardless of any display format */
#ifndef CDI
/* CQ 853393 - Different call sequences made for HDI and CDI because
   SVMAR_EnableLetterBox_PillarBox_Mode shuld not be called on CDI platforms
   instaed output winodw has to set based on display mode pb/lb*/
                    if ((DF_LETTER_BOX == DispSettings.display_format) ||
                        (DF_PILLAR_BOX == DispSettings.display_format))
                    {

                        hdistatus = SVMAR_EnableLetterBox_PillarBox_Mode(
                                          video_op_group_id, Index_Ports,
                                          FALSE, FALSE);
                    }

                    /* Set the input Window parameters */
                    hdistatus = SVMAR_SetInputOutputWindow (video_op_group_id, Index_Ports,
                    INPUT_WINDOW, &InPutWindowParams);

                    hdistatus = SVMAR_EnableIOWindow(video_op_group_id,Index_Ports,
                                                InputMode, OutputWindowEnabled);

#else

                    hdistatus = SVMAR_ConstructOutputWindowForLetterPillarBox(
                                          video_op_group_id, Index_Ports,
                                          LB_NONE, PB_NONE,InputMode,OutputWindowEnabled);

#endif /* CDI */


                    if(hdistatus == OK)
                    {
                        SVMAR_StoreIOWindowEnableState(video_op_group_id, INPUT_WINDOW, TRUE);
                        RetVal= OK;
                    }

                }
                else /*Disable Input Video Window*/
                {
                    hdistatus = SVMAR_EnableIOWindow(video_op_group_id,Index_Ports,
                                                    FALSE, OutputWindowEnabled);

                    if (OK == hdistatus)
                    {

                        SVMAR_StoreIOWindowEnableState(video_op_group_id, INPUT_WINDOW, FALSE);
                        RetVal = OK;

                        /* Apply the display mode settings if output window is disabled.
                        Or if output window is enabled and config param is TRUE*/
                        if((FALSE == OutputWindowEnabled) || (TRUE == GetARConfigParam()))
                        {
                            (void)SVMAR_Apply_AspectRatio_DisplayFormat (
                                                            video_op_group_id,
                                                            Index_Ports,
                                                            DispSettings.aspect_ratio,
                                                            DispSettings.display_format);
                        }
                    }
                }
            }/* end if */
        }/* end for loop */
    }/* end if */

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_HandleInputWindow", "END : Status : %x", RetVal));

    return RetVal;
}


/*******************************************************************************
 *
 *  Function Name : SVMAR_IsOverrideModeSet
 *  Description   : Function to check whether override display mode of given video
 *                       output group (SD /HD) is set or not
 *
 *  Parameters    :
 *      video_op_group_id [in] - video output group id (SD / HD)
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/

BOOLEAN SVMAR_IsOverrideModeSet (UBYTE video_op_group_id)
{
    /* Variable to store the return status */
    BOOLEAN bRetVal = FALSE;

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                       "AR : SVMAR_IsOverrideModeSet", "START"));

    SVMAR_GetLock();

    if (SD_VIDEO_OUTPUT_GROUP_ID == video_op_group_id)
    {
        bRetVal = f_sd_window_mode_settings.display_settings[OVERRIDE_DISPLAY_MODE_OFFSET].bIsModeSet;
    }
    else if (HD_VIDEO_OUTPUT_GROUP_ID == video_op_group_id)
    {
        bRetVal = f_hd_window_mode_settings.display_settings[OVERRIDE_DISPLAY_MODE_OFFSET].bIsModeSet;
    }
    else
    {
        AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                           "AR : SVMAR_IsOverrideModeSet", "Invalid video group id"));
    }

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_IsOverrideModeSet", "END : Status : %d", bRetVal));

    SVMAR_FreeLock();

    return bRetVal;

}

/*******************************************************************************
 *
 *  Function Name : SVMAR_IsPreferredModeSet
 *  Description   : Function to check whether preferred display mode of given video
 *                       output group (SD /HD) is set or not
 *
 *  Parameters    :
 *      video_op_group_id [in] - video output group id (SD / HD)
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/

BOOLEAN SVMAR_IsPreferredModeSet (UBYTE video_op_group_id)
{
    /* Variable to store the return status */
    BOOLEAN bRetVal = FALSE;

    SVMAR_GetLock();

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                       "AR : SVMAR_IsPreferredModeSet", "START"));

    if (SD_VIDEO_OUTPUT_GROUP_ID == video_op_group_id)
    {
        bRetVal = f_sd_window_mode_settings.display_settings[PREFERRED_DISPLAY_MODE_OFFSET].bIsModeSet;
    }
    else if (HD_VIDEO_OUTPUT_GROUP_ID == video_op_group_id)
    {
        bRetVal = f_hd_window_mode_settings.display_settings[PREFERRED_DISPLAY_MODE_OFFSET].bIsModeSet;
    }
    else
    {
        AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
        "AR : SVMAR_IsPreferredModeSet", "Invalid video group id"));
    }

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_IsPreferredModeSet", "END : Status : %d", bRetVal));

    SVMAR_FreeLock();

    return bRetVal;

}

/*******************************************************************************
 *
 *  Function Name : SVMAR_HandleVideoStateChange
 *  Description   : Function used to handle video state change
 *
 *  Parameters    : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SVMAR_HandleVideoStateChange(void)
{
    /* Variable to store the return status */
    STATUS RetVal = OK;
    /* structure to store display settings */
    SVMAR_MODE_OF_DISPLAY_SETTINGS DispSettings = {FALSE, TV_4_3, DF_PASS_THROUGH, OVERRIDE_CURRENT_SERVICE};
    /* Variable to get the ports capability */
    USHORT PortsConnected = 0;
    /* Variable to traverse inside inner for loop  */
    UBYTE PortIndex = 0;
    /* Variable to traverse inside outer for loop  */
    UBYTE Video_Group_Id = 0;
    /* Variable for storing port no */
    UBYTE PortNo = 0;
    /* Variable to store the OP window enable state */
    BOOLEAN bIsOPWindowEnabled = FALSE;
    /* Variable to store the IP window enable state */
    BOOLEAN bIsIPWindowEnabled = FALSE;

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                       "AR : SVMAR_HandleVideoStateChange", "START"));

    SVMAR_GetLock();

    /* Apply the settings in all available video output groups */
    for (Video_Group_Id = 1; Video_Group_Id < (MAX_VIDEO_OUT_GROUPS + 1); Video_Group_Id++)
    {
        /* Apply the settings to sd or hd if it is avilable */
        if (Video_Group_Id == (g_available_video_op_groups.video_out_group[
                                    Video_Group_Id - 1].video_out_group_id))
        {
            bIsOPWindowEnabled = SVMAR_IsIOWindowEnabled(
                                          Video_Group_Id, OUTPUT_WINDOW);

            bIsIPWindowEnabled = SVMAR_IsIOWindowEnabled(
                                          Video_Group_Id, INPUT_WINDOW);

            /* Check which mode is set for that service, preferred or override.
                Based on that apply the changes */

            RetVal = SVMAR_Get_Preferred_OverRide_Active_DisplaySettings (
                        Video_Group_Id, SVMAR_GET_CURRENT_DF_TYPE, &DispSettings);

            AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "AR : SVMAR_HandleVideoStateChange", "DAR : %d DF : %d : VOGID :%d",
            DispSettings.aspect_ratio, DispSettings.display_format, Video_Group_Id));

            /* Get the ports capability of sd/hd video op group*/
            SVMAR_GetPortsCapability (Video_Group_Id, &PortsConnected);

            if (((FALSE == bIsOPWindowEnabled) && (FALSE == bIsIPWindowEnabled))||
                 ((TRUE == bIsOPWindowEnabled) && (TRUE == GetARConfigParam())))
            {
                /* Apply the display settings to all available port
                   of this video op group */
                for (PortIndex = 0; PortIndex < MAX_AV_PORTS ; PortIndex++)
                {
                    PortNo = (UBYTE)(1 << PortIndex);

                    /* If port is enabled apply the display settings */
                    if (PortsConnected & PortNo)
                    {
                        if (OK != SVMAR_Apply_AspectRatio_DisplayFormat (
                                      Video_Group_Id, PortIndex, DispSettings.aspect_ratio,
                                      DispSettings.display_format))
                        {
                            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "AR : SVMAR_HandleVideoStateChange",
                            "ERROR : Setting Display format failed"));

                        }/* end if */
                    }/* end if */
                }/* end for loop */
            }/* end if */
        }/* end if */
    }/* end for loop */

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_HandleVideoStateChange", "END : RetVal : %x", RetVal));

    SVMAR_FreeLock();

    return RetVal;

}


/*******************************************************************************
 *
 *  Function Name : SVMAR_DisableOverRide_DispSettings
 *  Description   : Function used to erase the override display mode
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void SVMAR_DisableOverRide_DispSettings ()
{
    /* Variable to traverse inside outer for loop  */
    USHORT Video_Group_Id = 0;

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                       "AR : SVMAR_DisableOverRide_DispSettings", "START"));

    SVMAR_GetLock();

    /* Apply the settings in all available video output groups */
    for (Video_Group_Id = 1; Video_Group_Id < (MAX_VIDEO_OUT_GROUPS + 1); Video_Group_Id++)
    {

        /* Disable the override mode settings on all available video output groups */
        if (Video_Group_Id == g_available_video_op_groups.video_out_group[
                                       Video_Group_Id - 1].video_out_group_id)
        {
             /* checking override mode is set or not */
             if (TRUE == SVMAR_IsOverrideModeSet((UBYTE)Video_Group_Id))
             {
                if (SD_VIDEO_OUTPUT_GROUP_ID == Video_Group_Id)
                {
                    f_sd_window_mode_settings.display_settings[
                        OVERRIDE_DISPLAY_MODE_OFFSET].bIsModeSet = FALSE;
                }
                else
                {
                    f_hd_window_mode_settings.display_settings[
                        OVERRIDE_DISPLAY_MODE_OFFSET].bIsModeSet = FALSE;
                }

                AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "AR : SVMAR_DisableOverRide_DispSettings",
                "Override mode disabled"));

             }/* end if */
        }/* end if */
    }/* end for loop */

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                       "AR : SVMAR_DisableOverRide_DispSettings", "END"));

    SVMAR_FreeLock();

    return;

}

/*******************************************************************************
 *
 *  Function Name : EnableOrDisableWSS
 *  Description   : Function to Enable WSS signaling.
 *  Parameters    :
 *        Port [in] - Port number in which the settings has to be appiled
 *        bWssmode [in] - Boolean flag to indicate whether WSS mode to be enabled or diabled
 *  Returns       : void
 *
 ******************************************************************************/
void EnableOrDisableWSS (USHORT Port, BOOLEAN bWSSMode)
{
    HDI_VBI_DATA vbi_data;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
    "EnableOrDisableWSS","START : Port No : %d Mode : %d", Port, bWSSMode));

    vbi_data.vbi_type = HDI_VBI_WSS;
    vbi_data.control = bWSSMode;
    (void)HDISetVBIXt(decoder, (AV_PORT)Port, &vbi_data);

    AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
    "EnableOrDisableWSS","END"));
}

/*******************************************************************************
 *
 *  Function Name : SVMAR_StoreIOWindowParams
 *  Description   :
 *  Parameters    :
 *      video_op_group_id [in] - video output group id (SD / HD)
 *      eWindowType [in] - input / output window
 *      x[in] - horizontal value of top left corner of input/output window
 *      y[in] - vertical value of top left corner of input/output window
 *      width[in] - width of input/output window
 *      height[in] - height of input/output window
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void SVMAR_StoreIOWindowParams(UBYTE video_op_group_id,
         SVMAR_WINDOW_TYPE eWindowType,USHORT x, USHORT y,
         USHORT width, USHORT height)
{
    /* pointer to get the output window parameters */
    SVMAR_IO_WINDOW_PARAMS *pTempIOtParams = NULL;

    SVMAR_GetLock();

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                       "AR : SVMAR_StoreIOWindowParams", "START"));

    if (INPUT_WINDOW == eWindowType)
    {
        if (HD_VIDEO_OUTPUT_GROUP_ID == video_op_group_id)
        {
            /* Get the input window of hd video op group*/
            pTempIOtParams = &(f_hd_window_mode_settings.input_window);
        }
        else
        {
            /* Get the input window of sd video op group*/
            pTempIOtParams = &(f_sd_window_mode_settings.input_window);
        }/* end if -else */
    }
    else
    {
        if (HD_VIDEO_OUTPUT_GROUP_ID == video_op_group_id)
        {
            /* Get the output window of hd video op group*/
            pTempIOtParams = &(f_hd_window_mode_settings.output_window);
        }
        else
        {
            /* Get the output window of sd video op group*/
            pTempIOtParams = &(f_sd_window_mode_settings.output_window);
        }/* end if -else */
    }

    /* save the input/output window parameters in corresponding video op group */
    pTempIOtParams->x_position = x;
    pTempIOtParams->y_position = y;
    pTempIOtParams->width = width;
    pTempIOtParams->height = height;

    SVMAR_StoreIOWindowSetState(video_op_group_id, eWindowType, TRUE);
    SVMAR_StoreIOWindowEnableState(video_op_group_id, eWindowType, FALSE);

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_StoreIOWindowParams",
    "Ip/OP window params are stored successfully : x : %d y : %d width : %d height : %d ",
    pTempIOtParams->x_position, pTempIOtParams->y_position,
    pTempIOtParams->width, pTempIOtParams->height));

    SVMAR_FreeLock();

}

/*******************************************************************************
 *
 *  Function Name : SVMAR_Store_AspectRatio_DisplayFormat
 *  Description   :
 *  Parameters    :
 *      video_out_group_id [in] - video output group id (SD / HD)
 *      df_type [in]  -  Indicates to which slot the aspect ratio and display
 *                            format applies to.
 *      aspect_ratio [in] - Aspect ratio for all the display devices connected to
 *                            the video_output_group.
 *      display_format [in] - Display format to be used in case the decoded video
 *                            aspect ratio does not match the aspect ratio of
 *                            the video_output_group
 *      override type[in] - The type of override to be applied. See data type
 *                            DF_OVERRIDE_TYPE for further details
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void SVMAR_Store_AspectRatio_DisplayFormat(UBYTE video_out_group_id,
              DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS aspect_ratio,
              DISPLAY_FORMAT display_format, DF_OVERRIDE_TYPE override_type)
{
    /* Local Variable to get the display settings */
    SVMAR_MODE_OF_DISPLAY_SETTINGS *pDisplaySettings = NULL;
    UBYTE Mode_Offset = PREFERRED_DISPLAY_MODE_OFFSET;

    SVMAR_GetLock();

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_Store_AspectRatio_DisplayFormat", "START"));

    if (DF_TYPE_OVERRIDE == df_type)
    {
        Mode_Offset = OVERRIDE_DISPLAY_MODE_OFFSET;
    }/* end if */

    if(SD_VIDEO_OUTPUT_GROUP_ID == video_out_group_id)
    {
         /* If settings are applied successfully, save the mode settings  in
            corresponding video output group */
         pDisplaySettings = &(f_sd_window_mode_settings.display_settings[Mode_Offset]);
    }
    else
    {
         /* If settings are applied successfully, save the mode settings  in
            corresponding video output group */
         pDisplaySettings = &(f_hd_window_mode_settings.display_settings[Mode_Offset]);
    }
    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_Store_AspectRatio_DisplayFormat",
    "display mode is stored successfully : df type : %d DAR : %d DF : %d",
    df_type, aspect_ratio, display_format));

    pDisplaySettings->bIsModeSet = TRUE;
    pDisplaySettings->aspect_ratio = aspect_ratio;

   /* If TV_ALL_RATIOS has to be cached , the display frmat should be ignored ,
       it should be treated as Pass Through display format */
    if (TV_ALL_RATIOS == aspect_ratio)
    {
        pDisplaySettings->display_format = DF_PASS_THROUGH;
    }
    else
    {
        pDisplaySettings->display_format = display_format;
    }

    if (DF_TYPE_OVERRIDE == df_type)
    {
        pDisplaySettings->OverrideType = override_type;
    }

    SVMAR_FreeLock();

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_Store_AspectRatio_DisplayFormat", "END"));


}


/*******************************************************************************
 *
 *  Function Name : ConvertAPIAspectRatioToHDIAspectRatio
 *  Description   : Converts an API aspect ratio enum to a Core aspect ratio enum
 *
 *  Parameters    : api_ar [in]   - Input API Aspect Ratio
 *                  hdi_ar [out] - Outoput Core Aspect Ratio
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS ConvertAPIAspectRatioToHDIAspectRatio(TV_ASPECT_RATIOS api_ar,
                                                            ASPECT_RATIOS *hdi_ar)
{
    STATUS status = OK;
    VIDEO_STATUS current_video_status = {VIDEO_RUNNING,0,0,AR16_9,FR_25HZ,FALSE};
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : ConvertAPIAspectRatioToHDIAspectRatio", "START : api_ar : %d",api_ar));

    if (hdi_ar != NULL)
    {
        switch (api_ar)
        {
            case TV_4_3:
                *hdi_ar=AR4_3;
                break;

            case TV_16_9:
                *hdi_ar = AR16_9;
                break;

            case TV_ALL_RATIOS:
                /* If Diplay aspect ratio is TV_ALL_RATIOS, return input video aspect ratio */
                if(OK != HDIGetVideoStatusXt(decoder,&current_video_status))
                {
                    status = ERROR;
                }
                else
                {
                    *hdi_ar = current_video_status.pel_aspect_ratio;
                }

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

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : ConvertAPIAspectRatioToHDIAspectRatio",
    "END : hdi ar : %d Return Value : %d",*hdi_ar, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SVMAR_IsIOWindowEnabled
 *  Description   : Function to know whether input / window is enabled or not
 *                  for the given video output group id
 *
 *  Parameters    :
 *      video_out_group_id [in] - video output group id (SD / HD)
 *      eWindowType [in] - input / output window
 *  Returns       :
 *
 ******************************************************************************/
BOOLEAN SVMAR_IsIOWindowEnabled (UBYTE video_out_group_id,
                                 SVMAR_WINDOW_TYPE eWindowType)
{
    BOOLEAN bRetVal = FALSE;

    SVMAR_GetLock();

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_IsIOWindowEnabled",
    "START : VOPGID : %d window type : %d",video_out_group_id, eWindowType));

    if (SD_VIDEO_OUTPUT_GROUP_ID == video_out_group_id)
    {
        if (INPUT_WINDOW == eWindowType)
        {
            bRetVal = f_sd_window_mode_settings.input_window_enabled;
        }
        else
        {
            bRetVal = f_sd_window_mode_settings.output_window_enabled;
        }
    }
    else
    {
        if (INPUT_WINDOW == eWindowType)
        {
            bRetVal = f_hd_window_mode_settings.input_window_enabled;
        }
        else
        {
            bRetVal = f_hd_window_mode_settings.output_window_enabled;
        }
    }

    SVMAR_FreeLock();

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_IsIOWindowEnabled", "END : Status : %d",bRetVal));

    return bRetVal;

}

/*******************************************************************************
 *
 *  Function Name : SVMAR_IsIOWindowSet
 *  Description   : Function to know whether input / window is set or not
 *                  for the given video output group id
 *
 *  Parameters    :
 *      video_out_group_id [in] - video output group id (SD / HD)
 *      eWindowType [in] - input / output window
 *  Returns       :
 *
 ******************************************************************************/
BOOLEAN SVMAR_IsIOWindowSet (UBYTE video_out_group_id,
                                                         SVMAR_WINDOW_TYPE eWindowType)
{
    BOOLEAN bRetVal = FALSE;

    SVMAR_GetLock();

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_IsIOWindowSet",
    "START : VOPGID : %d window type : %d",video_out_group_id, eWindowType));

    if (SD_VIDEO_OUTPUT_GROUP_ID == video_out_group_id)
    {
        if (INPUT_WINDOW == eWindowType)
        {
            bRetVal = f_sd_window_mode_settings.input_window_set;
        }
        else
        {
            bRetVal = f_sd_window_mode_settings.output_window_set;
        }
    }
    else
    {
        if (INPUT_WINDOW == eWindowType)
        {
            bRetVal = f_hd_window_mode_settings.input_window_set;
        }
        else
        {
            bRetVal = f_hd_window_mode_settings.output_window_set;
        }
    }

    SVMAR_FreeLock();

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_IsIOWindowSet","END : Return Value : %d",bRetVal));

    return bRetVal;

}

/*******************************************************************************
 *
 *  Function Name : SVMAR_StoreIOWindowEnableState
 *  Description   : Function to store the input/output window enable state
 *
 *  Parameters    :
 *      video_out_group_id [in] - video output group id (SD / HD)
 *      eWindowType [in] - input / output window
 *      bState [in] : TRUE - Enables the input/output window enable state
 *                    FALSE - Disbales the input/output window enable state
 *  Returns       :
 *
 ******************************************************************************/
void SVMAR_StoreIOWindowEnableState (UBYTE video_out_group_id,
                                 SVMAR_WINDOW_TYPE eWindowType, BOOLEAN bState)
{
    SVMAR_GetLock();

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_StoreIOWindowEnableState",
    "START : VOPGID : %d window type : %d State : %d",
    video_out_group_id, eWindowType, bState));


    if (SD_VIDEO_OUTPUT_GROUP_ID == video_out_group_id)
    {
        if (INPUT_WINDOW == eWindowType)
        {
            f_sd_window_mode_settings.input_window_enabled = bState;
        }
        else
        {
            f_sd_window_mode_settings.output_window_enabled = bState;
        }
    }
    else
    {
        if (INPUT_WINDOW == eWindowType)
        {
            f_hd_window_mode_settings.input_window_enabled = bState;
        }
        else
        {
            f_hd_window_mode_settings.output_window_enabled = bState;
        }
    }

    SVMAR_FreeLock();

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_StoreIOWindowEnableState","END "));

    return;

}

/*******************************************************************************
 *
 *  Function Name : SVMAR_StoreIOWindowSetAllStates
 *  Description   : Function to store both set and enable state of input/output window
 *
 *  Parameters    :
 *      video_out_group_id [in] - video output group id (SD / HD)
 *      eWindowType [in] - input / output window
 *      bSetState [in] : TRUE - Enables the input/output window set state
 *                    FALSE - Disbales the input/output window set state
 *      bEnableState [in] : TRUE - Enables the input/output window enable state
 *                    FALSE - Disbales the input/output window enable state
 *  Returns       :
 *
 ******************************************************************************/
void SVMAR_StoreIOWindowSetAllStates (UBYTE video_out_group_id,
         SVMAR_WINDOW_TYPE eWindowType, BOOLEAN bSetState, BOOLEAN bEnableState)
{
    SVMAR_GetLock();

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_StoreIOWindowEnableState",
    "START : VOPGID : %d window type : %d Set State : %d Enable State : %d",
    video_out_group_id, eWindowType, bSetState, bEnableState));


    if (SD_VIDEO_OUTPUT_GROUP_ID == video_out_group_id)
    {
        if (INPUT_WINDOW == eWindowType)
        {
            f_sd_window_mode_settings.input_window_set = bSetState;
            f_sd_window_mode_settings.input_window_enabled = bEnableState;
        }
        else
        {
            f_sd_window_mode_settings.output_window_set = bSetState;
            f_sd_window_mode_settings.output_window_enabled = bEnableState;
        }
    }
    else
    {
        if (INPUT_WINDOW == eWindowType)
        {
            f_hd_window_mode_settings.input_window_set = bSetState;
            f_hd_window_mode_settings.input_window_enabled = bEnableState;
        }
        else
        {
            f_hd_window_mode_settings.output_window_set = bSetState;
            f_hd_window_mode_settings.output_window_enabled = bEnableState;
        }
    }

    SVMAR_FreeLock();

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_StoreIOWindowEnableState","END "));

    return;

}

/*******************************************************************************
 *
 *  Function Name : SVMAR_StoreIOWindowSetState
 *  Description   : Function to store set state of input/output window
 *
 *  Parameters    :
 *      video_out_group_id [in] - video output group id (SD / HD)
 *      eWindowType [in] - input / output window
 *      bState [in] : TRUE - Enable input/output window set state
 *                    FALSE - Disbale the input/output window set state
 *  Returns       : NONE
 *
 ******************************************************************************/
void SVMAR_StoreIOWindowSetState (UBYTE video_out_group_id,
                                 SVMAR_WINDOW_TYPE eWindowType, BOOLEAN bState)
{

    SVMAR_GetLock();

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_StoreIOWindowSetState",
    "START : VOPGID : %d window type : %d State : %d",video_out_group_id, eWindowType, bState));


    if (SD_VIDEO_OUTPUT_GROUP_ID == video_out_group_id)
    {
        if (INPUT_WINDOW == eWindowType)
        {
            f_sd_window_mode_settings.input_window_set = bState;
        }
        else
        {
            f_sd_window_mode_settings.output_window_set = bState;
        }
    }
    else
    {
        if (INPUT_WINDOW == eWindowType)
        {
            f_hd_window_mode_settings.input_window_set = bState;
        }
        else
        {
            f_hd_window_mode_settings.output_window_set = bState;
        }
    }

    SVMAR_FreeLock();

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_StoreIOWindowSetState","END "));

    return;
}

/*******************************************************************************
 *
 *  Function Name : SVMAR_Handle_HDMI_DVIHotPlugEvent
 *  Description   : Function to handle the HDMI/DVI hot plug event
 *
 *  Parameters    : PortNo [in] : HDMI/DVI port which one is hot plugged
 *
 *  Returns       : NONE
 *
 ******************************************************************************/
void SVMAR_Handle_HDMI_DVIHotPlugEvent (AV_PORT PortNo)
{
    BOOLEAN IsInputWindowEnabled = FALSE;
    BOOLEAN IsOutputWindowEnabled = FALSE;
    USHORT PortsConnected = (1 << PortNo);
    VIDEO_STATUS current_video_status = {VIDEO_RUNNING,0,0,AR16_9,FR_25HZ,FALSE};
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_Handle_HDMI_DVIHotPlugEvent", "START"));
    if(OK == HDIGetVideoStatusXt(decoder, &current_video_status))
    {
        if(VIDEO_RUNNING == current_video_status.state)
        {

            IsInputWindowEnabled = SVMAR_IsIOWindowEnabled (
                                     HD_VIDEO_OUTPUT_GROUP_ID, INPUT_WINDOW);
            IsOutputWindowEnabled = SVMAR_IsIOWindowEnabled (
                                     HD_VIDEO_OUTPUT_GROUP_ID, OUTPUT_WINDOW);

            /* Handle output window */
            if (OK != SVMAR_HandleOutputWindow (HD_VIDEO_OUTPUT_GROUP_ID,
                                    PortsConnected, IsOutputWindowEnabled))
            {
                AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "AR : SVMAR_Handle_HDMI_DVIHotPlugEvent",
                "ERROR : handling output window failed"));

            }/* end if */

            if (OK != SVMAR_HandleInputWindow (HD_VIDEO_OUTPUT_GROUP_ID,
                                  PortsConnected, IsInputWindowEnabled))
            {
                AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "AR : SVMAR_Handle_HDMI_DVIHotPlugEvent",
                "ERROR : handling Input window failed"));
            }/* end if */
        }
    }

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_Handle_HDMI_DVIHotPlugEvent", "END"));

}

/*******************************************************************************
 *
 *  Function Name : SVMAR_Get_Preferred_OverRide_Active_DisplaySettings
 *  Description   : Function to get the preferred display settings
 *
 *  Parameters    :
 *      video_op_group_id [in] - video output group id (SD / HD)
 *      pDestPrefDispSettings[out] - Preferred Display settings to return
 *  Returns       : none
 *
 ******************************************************************************/

STATUS SVMAR_Get_Preferred_OverRide_Active_DisplaySettings (
               UBYTE video_op_group_id, SVMAR_DF_SETTINGS_TYPE eDF_Settings_Type,
               SVMAR_MODE_OF_DISPLAY_SETTINGS *pDestDispSettings)
{
    /* Variable to store Value to store return value */
    STATUS RetVal = NOT_OK;
    /* Pointer to get the source display settings */
    SVMAR_MODE_OF_DISPLAY_SETTINGS *pSrcPrefDispSettings = NULL;

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : SVMAR_Get_Preferred_OverRide_Active_DisplaySettings",
    "START : VOPGID : %d, df type : %d ",video_op_group_id,eDF_Settings_Type));

    if(NULL != pDestDispSettings)
    {

        /* If input display settings type is not specified ,
           get the current active display settings */
        if (SVMAR_GET_CURRENT_DF_TYPE == eDF_Settings_Type)
        {
            /* If override mode is set, get override display settings */
            if(TRUE == SVMAR_IsOverrideModeSet(video_op_group_id))
            {
                eDF_Settings_Type = SVMAR_DF_TYPE_OVERRIDE;
            }
            else
            {
                /* If preferred mode is set, get preferred display settings */
                eDF_Settings_Type = SVMAR_DF_TYPE_PREFERRED;
            }/* end if - else */
        }/* end if */

        SVMAR_GetLock();


        if (SD_VIDEO_OUTPUT_GROUP_ID == video_op_group_id)
        {
            if (SVMAR_DF_TYPE_PREFERRED == eDF_Settings_Type)
            {
                pSrcPrefDispSettings =  &(f_sd_window_mode_settings.display_settings[
                                                 PREFERRED_DISPLAY_MODE_OFFSET]);
            }
            else if(SVMAR_DF_TYPE_OVERRIDE == eDF_Settings_Type)
            {
                pSrcPrefDispSettings =  &(f_sd_window_mode_settings.display_settings[
                                                 OVERRIDE_DISPLAY_MODE_OFFSET]);
            }
        }
        else
        {
            if (SVMAR_DF_TYPE_PREFERRED == eDF_Settings_Type)
            {
                pSrcPrefDispSettings =  &(f_hd_window_mode_settings.display_settings[
                                                 PREFERRED_DISPLAY_MODE_OFFSET]);
            }
            else if(SVMAR_DF_TYPE_OVERRIDE == eDF_Settings_Type)
            {
                pSrcPrefDispSettings =  &(f_hd_window_mode_settings.display_settings[
                                                 OVERRIDE_DISPLAY_MODE_OFFSET]);
            }
        }

        if (NULL != pSrcPrefDispSettings)
        {
            memcpy(pDestDispSettings, pSrcPrefDispSettings,
                        sizeof(SVMAR_MODE_OF_DISPLAY_SETTINGS));
            RetVal = OK;

            AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "AR : SVMAR_Get_Preferred_OverRide_Active_DisplaySettings", ": DAR : %d DF : %d",
            pDestDispSettings->aspect_ratio, pDestDispSettings->display_format));

        }/* end if */

        SVMAR_FreeLock();

    }/* end if */

    return RetVal;
}

/*******************************************************************************
 *
 *  Function Name : SVMAR_GetVideoOutputGroups
 *  Description   : This API is used to get list of the available video output
 *                  groups and the ports connected to each video output group.
 *
 *  Parameters    : pVideo_output_groups[out] - Pointer to the data structure to which the
 *                         video output group details have to be copied
 *  Returns       : STATUS
 *                      OK
 *                      ILLEGAL_PARAMTER
 ******************************************************************************/
void SVMAR_GetVideoOutputGroups (
             AVAILABLE_VIDEO_OUTPUT_GROUPS* pVideo_output_groups)
{
    SVMAR_GetLock();
    memcpy(pVideo_output_groups, &g_available_video_op_groups,
                                 sizeof(AVAILABLE_VIDEO_OUTPUT_GROUPS));
    SVMAR_FreeLock();
}

#ifdef USE_OSAL_INTERFACE_API
static STATUS SVMAR_GetLock(void)
{
    OSAL_STATUS status;
    if (svmar_sync.initialised == FALSE)
    {
        OSAL_CreateMutex(&svmar_sync.mutex,NULL);
        svmar_sync.initialised = TRUE;
    }
    status = OSAL_LOCK_MUTEX(svmar_sync.mutex);
    return ((status == OSAL_STATUS_OK) ? OK : NOT_OK);
}
static STATUS SVMAR_FreeLock(void)
{
    OSAL_STATUS status;
    status = OSAL_UNLOCK_MUTEX(svmar_sync.mutex);
    return ((status == OSAL_STATUS_OK) ? OK : NOT_OK);
}
#else
/*******************************************************************************
 *
 *  Function Name : SVMAR_GetLock
 *  Description   : Controls the semaphore that protects access to the
 *                   svm aspect ratio management structures.
 *
 *  Parameters    : none
 *  Returns       :
 *        OK: always.
 *
 ******************************************************************************/
static STATUS SVMAR_GetLock(void)
{
    UBYTE task_id;
    UBYTE err;

    /* create and initialise the semaphore only once */
    if (svmar_sync.initialised == FALSE)
    {
        svmar_sync.semaphore = OSSemCreate(1);
        svmar_sync.initialised = TRUE;
    }

    task_id = OSGetTaskID();

    if(svmar_sync.locked)
    {
        if(task_id == svmar_sync.task_id)
        {
            svmar_sync.locked++;
            return(OK);    /* semaphore already locked by this task */
        }
    }

    /* semaphore locked by other task, we have to wait */
    OSSemPend(svmar_sync.semaphore, 0, &err);
    svmar_sync.locked++;
    svmar_sync.task_id = task_id;

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : SVMAR_FreeLock
 *  Description   : releases the semaphore which protects access to the svm
 *                  aspect ratio global structure.
 *
 *  Parameters    : none
 *  Returns       :
 *        OK: always.
 *
 ******************************************************************************/
static STATUS SVMAR_FreeLock(void)
{
    UBYTE task_id;

    task_id = OSGetTaskID();

    if(svmar_sync.locked)
    {
        if(svmar_sync.task_id == task_id)
        {
            svmar_sync.locked--;
            if(svmar_sync.locked == 0)
            {
                svmar_sync.task_id = 0; /* used as an invalid task_id */
                OSSemPost (svmar_sync.semaphore);
            }
        }
    }

    return(OK);
}
#endif
#ifdef CDI
/*******************************************************************************
 *
 *  Function Name : SVMAR_GetVideoResolutionParams
 *  Description   :
 *
 *
 *  Parameters    : none
 *  Returns       :
 *        OK: always.
 *
 ******************************************************************************/

STATUS SVMAR_GetVideoResolutionParams(UBYTE video_op_group_id,
                      UBYTE PortId,SVMAR_IO_WINDOW_PARAMS *pOutputWindowParams)
{
    STATUS eRetVal = OK;
    VIDEO_MODE  hd_vg_resolution = {DR_PASS_THROUGH,RF_PASS_THROUGH};

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_GetVideoResolutionParams", "VOGID : %d Port : %d",
    video_op_group_id, PortId));

    if(SD_VIDEO_OUTPUT_GROUP_ID == video_op_group_id)
    {
        pOutputWindowParams->width = MAXIMUM_SD_RES_WIDTH;
        if(0 == sd_current_height)
        {
            if( OK != SVMAR_GetSDLineStd())
            {
                AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "AR : SVMAR_GetVideoResolutionParams", "SVMAR_GetSDLineStd failed"));
            }
        }
        pOutputWindowParams->height = sd_current_height;
    }
    else
    {
#ifdef HDTV
        if(OK == SVMAR_GetHD_VideoGroup_Resolution(PortId, &hd_vg_resolution))
        {
            switch(hd_vg_resolution.resolution)
            {
                case DR_720X480I:
                case DR_720X480P:
                        pOutputWindowParams->width = 720;
                        pOutputWindowParams->height = 480;
                    break;

                case DR_720X576I:
                case DR_720X576P:
                        pOutputWindowParams->width  = 720;
                        pOutputWindowParams->height = 576;
                    break;

                case DR_1280X720P:
                        pOutputWindowParams->width  = 1280;
                        pOutputWindowParams->height = 720;
                    break;

                case DR_1920X1080I:
                case DR_1920X1080P:
                        pOutputWindowParams->width  = 1920;
                        pOutputWindowParams->height = 1080;
                    break;
                    
                case DR_3840X2160P:
                        pOutputWindowParams->width  = 3840;
                        pOutputWindowParams->height = 2160;
                    break;

                case DR_640X480P:
                default:
                       AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                       "AR : SVMAR_GetVideoResolutionParams", "Unsupported Output resolution %d",
                       hd_vg_resolution.resolution));

                    eRetVal = ERROR;
                    break;
            }
        }
        else
        {
            eRetVal = NOT_OK;
        }
#endif /* HDTV */
    }

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_GetVideoResolutionParams", "resolution : %d status : %d",
    hd_vg_resolution.resolution , eRetVal));

    return eRetVal;

}


/***************************************************************************
Function Name  : SVMAR_GetSDLineStd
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
static STATUS SVMAR_GetSDLineStd(void)
{
    BOOLEAN allowed_625 = FALSE;
    BOOLEAN allowed_525 = FALSE;
    STATUS status = NOT_OK;

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_GetSDLineStd", "START"));

    status = GetLineStandard(&allowed_625,&allowed_525);

    if(status == OK)
    {
        if(allowed_625 == TRUE)
        {
            sd_current_height = SD_PAL_OSD_SCREEN_HEIGHT;

        }
        else if(allowed_525 == TRUE)
        {
            sd_current_height = SD_NTSC_OSD_SCREEN_HEIGHT;
        }
    }

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_GetSDLineStd", "END status : %d sd current height : %d",status,sd_current_height));

    return status;
}


#ifdef HDTV
/*******************************************************************************
 *
 *  Function Name : SVMAR_GetHD_VideoGroup_Resolution
 *  Description   :
 *
 *  Parameters    :
 *
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS SVMAR_GetHD_VideoGroup_Resolution(UBYTE port, VIDEO_MODE *mode)
{
    STATUS status = ILLEGAL_PARAMETER;
    BOOLEAN port_enabled;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder(); 
    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_GetHD_VideoGroup_Resolution", "Port : %d",port));

    if (HDTVQryPortAvailable((AV_PORT)port))
    {
        if ((HDTVGetPortEnabled((AV_PORT)port, &port_enabled) == OK) &&
            (port_enabled == TRUE))
        {
            /* Get the resolution information */
            status = HDTVGetResolution(decoder, (AV_PORT)port, mode);
        }
        else
        {
            status = ERROR;
        }
    }

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : SVMAR_GetHD_VideoGroup_Resolution", "resolution : %d status : %d",
    mode->resolution , status));

    return status;
}
#endif /* HDTV */

#endif /* CDI */
