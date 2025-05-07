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
*  File Name           : svmar.h
*  Author              :
*  Originated          : 03/08/2010
*
*  Description         : Defines data types used to support the CORE
*                             aspect ratio module
*
*********************************************************************/

#ifndef SVMAR_H
#define SVMAR_H

/* DEFINES */
#define SD_VIDEO_OUTPUT_GROUP_ID 1
#define HD_VIDEO_OUTPUT_GROUP_ID 2

#define SD_VIDEO_OUTPUT_GROUP_OFFSET 0
#define HD_VIDEO_OUTPUT_GROUP_OFFSET 1

#define MAX_ASPECT_RATIOS 2
#define MAX_DISPLAY_FORMATS 7

#define PREFERRED_DISPLAY_MODE_OFFSET 0
#define OVERRIDE_DISPLAY_MODE_OFFSET 1

#define VALIDATE_AR_MASK 0x03
#define VALIDATE_VIDEO_GROUP_ID_MASK 0x03
#define VALIDATE_DISPLAY_MODE_MASK 0x07

#define X_POSITION_ZERO 0
/* 12.5 % of full width is (12.5/100) * 32768 = 4096 */
#define HORIZ_12_5_PERCENT 4096
/* 6.25 % of full width is (6.25/100) * 32768 = 2048 */
#define HORIZ_6_25_PERCENT 2048
/* 3.125 % of full width is (3.125/100) * 32768 = 1024 */
#define HORIZ_3_125_PERCENT 1024

#define Y_POSITION_ZERO 0
/* 12.5 % of full width is (12.5/100) * 32768 = 4096 */
#define VERT_12_5_PERCENT 4096
/* 6.25 % of full width is (6.25/100) * 32768 = 2048 */
#define VERT_6_25_PERCENT 2048
/* 3.125 % of full width is (3.125/100) * 32768 = 1024 */
#define VERT_3_125_PERCENT 1024
/* 7.14 % of full width is (7.14/100) * 32768 = 2340 */
#define VERT_7_14_PERCENT 2340

#define FULL_WIDTH 32768
/* 75 % of full width is (75/100) * 32768 = 24576 */
#define WIDTH_75_PERCENT 24576
/* 87.5 % of full width is (87.5/100) * 32768 = 28672 */
#define WIDTH_87_5_PERCENT 28672
/* 93.75 % of full width is (93.75/100) * 32768 = 30720 */
#define WIDTH_93_75_PERCENT 30720

#define FULL_HEIGHT 32768
/* 75 % of full height is (75/100) * 32768 = 24576 */
#define HEIGHT_75_PERCENT 24576
/* 87.5 % of full height is (87.5/100) * 32768 = 28672 */
#define HEIGHT_87_5_PERCENT 28672
/* 93.75 % of full height is (93.75/100) * 32768 = 30720 */
#define HEIGHT_93_75_PERCENT 30720
/* 85.72 % of full height is (85.72/100) * 32768 = 28089 */
#define HEIGHT_85_72_PERCENT 28089

#define INPUT_WINDOW_NOT_SET        (2)     /*!<  Input window not set  */
#define OUTPUT_WINDOW_NOT_SET       (3)     /*!<  Output window not set  */

/* Added 2 for time being Later it will be replaced by the MW capability value */
#define MAX_NUM_DECODERS         2  
/* This MUST be numerically the next in the AV_PORT enum */
#define MAX_AV_PORTS 5
#define MAX_MODE_DISPLAY_SETTINGS 2

#define MAXIMUM_SD_RES_WIDTH 720

/* TYPEDEFS */

typedef enum _ar_av_port
{
    DVI_PORT = 0,
    HDMI_PORT = 1,
    RGBHV_PORT = 2,
    YPrPb_PORT = 3,
    SD_PORT = 4
} AR_AV_PORT;

typedef enum _SVMAR_window_type
{
    INPUT_WINDOW = 0,
    OUTPUT_WINDOW
}SVMAR_WINDOW_TYPE;

typedef enum _SVMAR_io_window_state
{
    ENABLE_INPUT_WINDOW,
    ENABLE_OUTPUT_WINDOW,
    DISABLE_INPUT_WINDOW,
    DISABLE_OUTPUT_WINDOW
}SVMAR_IO_WINDOW_STATE;

typedef enum _SVMAR_lb_mode
{
    LB_NONE,            /* Letter box is not required                                      */
    LB_12_5_PERCENT,    /* 12.5% (each side) Letter box for 16:9 -> 4:3 conversion         */
    LB_7_14_PERCENT     /* 7.14% (each side) Letter box for 16:9 -> 14:9 -> 4:3 conversion */
}SVMAR_LB_Mode;

typedef enum _SVMAR_pb_mode
{
    PB_NONE,            /* Pillar box is not required                                      */
    PB_12_5_PERCENT,    /* 12.5% (each side) Pillar box for 4:3 -> 16:9 conversion         */
    PB_6_25_PERCENT     /* 6.25% (each side) Pillar box for 4:3 -> 14:9 -> 16:9 conversion */
}SVMAR_PB_Mode;

typedef struct _SVMAR_mode_of_display_settings
{
    BOOLEAN bIsModeSet;
    TV_ASPECT_RATIOS aspect_ratio;
    DISPLAY_FORMAT display_format;
    /* Override type is not used in Preferred display mode settings */
    DF_OVERRIDE_TYPE OverrideType;
}SVMAR_MODE_OF_DISPLAY_SETTINGS;

/* Structure to store the coordinates of input window */
typedef struct _SVMAR_input_window_params
{
    USHORT x_position;
    USHORT y_position;
    USHORT width;
    USHORT height;
}SVMAR_IO_WINDOW_PARAMS;

typedef struct _disp_window_and_mode_settings
{
    SVMAR_IO_WINDOW_PARAMS input_window;
    SVMAR_IO_WINDOW_PARAMS output_window;
    SVMAR_MODE_OF_DISPLAY_SETTINGS display_settings[MAX_MODE_DISPLAY_SETTINGS];
    BOOLEAN output_window_enabled;
    /* Global flag to store the state of input window, whether it is enabled or not */
    BOOLEAN input_window_enabled;
    /* Global flag to store the state of output window, whether it is set or not */
    BOOLEAN output_window_set;
    /* Global flag to store the state of input window, whether it is set or not */
    BOOLEAN input_window_set;
}DISP_WINDOW_AND_MODE_SETTINGS;


/* enum to mention the type of mode */
typedef enum _svmar_df_settings_type
{
    SVMAR_DF_TYPE_OVERRIDE = 0,
    SVMAR_DF_TYPE_PREFERRED,
    SVMAR_GET_CURRENT_DF_TYPE
}SVMAR_DF_SETTINGS_TYPE;

/* We are using a common semaphore to protect all the global resources related to 
    aspect ratio, display settings and input window output window params of both 
    SD and HD video output group */
#ifdef USE_OSAL_INTERFACE_API
typedef struct svmar_mutex
{
    OSAL_MUTEX mutex;
    BOOLEAN initialised;
}SVMAR_MUTEX;
#else
typedef struct svmar_semaphore
{
    OS_EVENT *semaphore;
    BOOLEAN initialised;    /* ensures semaphore created only once */
    UBYTE locked;            /* to know if semaphore is already locked */
    UBYTE task_id;            /* to allow the same task calling lock several times */
}SVMAR_SEMAPHORE;
#endif
extern AVAILABLE_VIDEO_OUTPUT_GROUPS g_available_video_op_groups;

/* FUNCTION PROTOTYPES */

void SVMAR_GetPortsCapability (UBYTE video_op_group_id, USHORT *pPortsConnected);

void SVMAR_GetIOWindowParams(UBYTE video_op_group_id,
                            SVMAR_WINDOW_TYPE eWindowType,
                            SVMAR_IO_WINDOW_PARAMS *pIOWindowParams);

HDI_STATUS SVMAR_EnableLetterBox_PillarBox_Mode (
        UBYTE video_op_group_id,UBYTE PortId, BOOLEAN LBMode, BOOLEAN PBMode);

HDI_STATUS SVMAR_SetInputOutputWindow (
        UBYTE video_op_group_id, UBYTE PortId, SVMAR_WINDOW_TYPE eWindowType,
        SVMAR_IO_WINDOW_PARAMS *pIOWindowParams);

HDI_STATUS SVMAR_EnableIOWindow (
        UBYTE video_op_group_id, UBYTE PortId,
        BOOLEAN bInputWindowSet, BOOLEAN bOutputWindowSet);


STATUS SVMAR_Apply_AspectRatio_DisplayFormat (
        UBYTE video_out_group_id,UBYTE PortId,
        TV_ASPECT_RATIOS disp_aspect_ratio, DISPLAY_FORMAT display_format);

STATUS SVMAR_HandleOutputWindow (UBYTE video_op_group_id,
                                 USHORT PortsConnected,
                                 BOOLEAN OutputMode);

STATUS SVMAR_HandleInputWindow (UBYTE video_op_group_id,
                                USHORT PortsConnected, BOOLEAN InputMode);

BOOLEAN SVMAR_IsOverrideModeSet (UBYTE video_op_group_id);

BOOLEAN SVMAR_IsPreferredModeSet (UBYTE video_op_group_id);

STATUS SVMAR_HandleVideoStateChange (void);

void SVMAR_DisableOverRide_DispSettings (void);

void EnableOrDisableWSS (USHORT Port, BOOLEAN bWSSMode);

void SVMAR_StoreIOWindowParams(UBYTE video_op_group_id, 
                                SVMAR_WINDOW_TYPE eWindowType,USHORT x, USHORT y,
                                USHORT width, USHORT height);

void SVMAR_Store_AspectRatio_DisplayFormat (UBYTE video_out_group_id,
              DF_SETTINGS_TYPE slot, TV_ASPECT_RATIOS aspect_ratio,
              DISPLAY_FORMAT display_format, DF_OVERRIDE_TYPE override_type);

STATUS ConvertAPIAspectRatioToHDIAspectRatio(TV_ASPECT_RATIOS api_ar,
                                            ASPECT_RATIOS *hdi_ar);

BOOLEAN SVMAR_IsIOWindowEnabled (UBYTE video_out_group_id,
                                 SVMAR_WINDOW_TYPE eWindowType);

BOOLEAN SVMAR_IsIOWindowSet (UBYTE video_out_group_id,
                             SVMAR_WINDOW_TYPE eWindowType);

void SVMAR_StoreIOWindowEnableState (UBYTE video_out_group_id,
                             SVMAR_WINDOW_TYPE eWindowType, BOOLEAN bState);

void SVMAR_StoreIOWindowSetState (UBYTE video_out_group_id,
                             SVMAR_WINDOW_TYPE eWindowType, BOOLEAN bState);

void SVMAR_StoreIOWindowSetAllStates (UBYTE video_out_group_id,
         SVMAR_WINDOW_TYPE eWindowType, BOOLEAN bSetState, BOOLEAN bEnableState);

void SVMAR_Handle_HDMI_DVIHotPlugEvent (AV_PORT PortNo);

STATUS SVMAR_Get_Preferred_OverRide_Active_DisplaySettings (
               UBYTE video_op_group_id, SVMAR_DF_SETTINGS_TYPE eDF_Settings_Type,
               SVMAR_MODE_OF_DISPLAY_SETTINGS *pDestDispSettings);

void SVMAR_GetVideoOutputGroups (
             AVAILABLE_VIDEO_OUTPUT_GROUPS* pVideo_output_groups);

/* CQ 853393 */
HDI_STATUS SVMAR_ConstructOutputWindowForLetterPillarBox (UBYTE video_op_group_id,
             UBYTE PortId, SVMAR_LB_Mode LBMode, SVMAR_PB_Mode PBMode, BOOLEAN bIpMode, BOOLEAN bOpMode);


STATUS SVMAR_GetVideoResolutionParams(UBYTE video_op_group_id, 
                      UBYTE PortId,SVMAR_IO_WINDOW_PARAMS *pOutputWindowParams);

STATUS SVMAR_GetHD_VideoGroup_Resolution(UBYTE port, VIDEO_MODE *mode);

#endif /* SVMAR_H */

