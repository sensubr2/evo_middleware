/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  SHIM
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_viewport.h
 *  Author              :
 *  Originated          :  17/11/2008
 *
 *  Description         :  Header file for Viewport device component definitions, macros and prototypes
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sitaramm  $$Date:  Nov 17 2008 11:00:00  $
 *
 ******************************************************************************/
/*
CQ=>ULive00621482 - Aspect Ratio Refactoring in Evolution - v1.45
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00863867 -Compatibility of SHIM code for both Little and big endian - v1.76
CQ=>ULive00874053 : Video of the Current tuned service is not properly scaled (Only half Video is seen) in the PIG window of the Menu.-v1.80
CQ=>ULive00872470-CLONE of 865544: constraining video output on analog ports whenever CIT bit is enabled for an AV service -v1.98
CQ=>ULive01123501-Surface and Viewport Capapility V2 has to be used - v2.49
CQ=> ULive01269175 - Unable to see output on CVBS & flicker during channel change due to change of viewport configuration in Issue 18 drivers v2.86
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=> ULive01504469 - Channel  change happening in PiP window CI_315
CQ=>ULive01715865-[PIP] - Audio loss is seen on catch upto live when PIP is in progress CI_344
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
*/

#ifndef SHIM_VIEWPORT_H
#define SHIM_VIEWPORT_H

/* Macro for Conversion width dimension to Scalar form*/
#define X_TO_SCALAR(x,blender)  \
    (uint32_t)((x * WINDOW_100_PERCENT) / g_SHIM_blenders[blender].dimension.width)

    /* Macro Conversionheight  dimension to Scalar form*/
#define Y_TO_SCALAR(y,blender)  \
    (uint32_t)((y * WINDOW_100_PERCENT) / g_SHIM_blenders[blender].dimension.height)

/* Macro to find whether it be true or false */
#define IS_BOOL(x)          ((x == TRUE) || (x == FALSE))


#define AV_PORT_TO_BIT(x)   (1 << x)
#define WINDOW_100_PERCENT      (32767)

/* Macro to provide delay while moving the output window in the specified number of steps */
#define WINDOW_MOVE_DELAY       (8) /* The delay should be '2 frames', so this value should be adjusted for non-60Hz video */


/* The possible values of  APV_API_STATUS  */
#define SHIM_APV_API_STATUS_OK                  0U      /* Success Status */
#define SHIM_APV_API_STATUS_GENERAL_ERROR       1U      /* General Error Status */
#define SHIM_APV_API_STATUS_DATA_NOT_AVAILABLE  2U      /* Specific error case where data is not yet ready/available */
#define SHIM_APV_API_STATUS_NOT_SUPPORTED       3U       /* Functionality not supported */
#define SHIM_APV_API_STATUS_PARAMETER_ERROR     4U      /* Passed Parameter data is not as expected */
#define SHIM_APV_API_STATUS_PLATFORM_ERROR      5U      /* Passed if any IOCTL failure in driver */


/*******************************************************************************
 *                            Typedef enumerations                             *
 ******************************************************************************/
/* APV Data Types */
typedef unsigned long int   SHIM_APV_API_STATUS;

/*Device State model*/
/* VIEWPORT_STATE defines the Viewport device states */
typedef enum
{
   VIEWPORT_CLOSED,
   VIEWPORT_OPENED,
   VIEWPORT_ATTACHED
}VIEWPORT_STATE;

/*VIEWPORT_STANDARD defines the viewport types of standard */
typedef enum
{
  HD_VIDEO_VIEWPORT =0,
  SD_VIDEO_VIEWPORT  =1,
  VIEWPORT_VIDEO_STANDARD_NONE =0xFF
}VIEWPORT_VIDEO_STANDARD;

typedef struct SHIM_VIEWPORT_s
{
    int                         fd;                                                 /* Viewport device opened file descriptor */
    char                        name[NDS_MAX_DEV_LENGTH];    /* viewport device name */
    ViewportCapsEx              caps;                                    /* viewport device capabilities */
    VIEWPORT_STATE              viewport_state;                /* State of the viewport device */
    OS_EVENT                    *viewport_sem;                     /* pointer to semaphore to sync Viewport device operation */
    int                         *surfaceconnectionids;         /* Array of Surface Ids which viewport can be connected -REVISIT for the requirement MSRAM*/
    int                         blender[MAX_NUM_BLENDERS];    /* Array  of blenders that can be connected to viewport -REVISIT for the requirement MSRAM*/
    int                         num_blender;                             /* connected blender Id -REVISIT for the requirement MSRAM*/
    int                         zlist_position;		/* to identify the position of the viewport in the blender's zlist */
    uint8_t                  is_degraded; 		/* TRUE/FALSE for video viewport INVALID(0xFF) for graphics; if TRUE, viewport will be applicable only for small screen video */
    uint8_t                  is_used;			/* TRUE/FALSE for video viewport INVALID(0xFF) for graphics; if TRUE can't use it for surface attachment, if not use it for surface attachment */
    uint8_t                  is_primary;		/* TRUE/FALSE for video viewport INVALID(0xFF) for graphics; primary viewport will be applicable for big screen video, also applicable for small screen video */
    VoViewportType     type;                             /* Type of viewport like Video, IFrame and Graphics */
    int                         index;                           /* viewport Device user identifier and unique for each instance -REVISIT for the requirement MSRAM*/
    ViewportWindowsEx           windows;           /*dimensions of I/O windows*/
    ViewportWindowsEx           CurrentWindows;             /* Present displaying dimensions of I/O windows*/
    VIEWPORT_VIDEO_STANDARD     VideoStandardType;   /* Whether Viewport video standard is HD or SD */
    ASPECT_RATIOS               TV_aspectRatio;              /* TV Aspect ratio for the viewport device */
    int               manual_pan_val;               /* Mannual Pan Scan Value. It is valid only if  VIEWPORT_MAN_PANSCAN_ENABLED flag is set*/
    USHORT      usViewport_Flags;             /*flags for blanking and I/O window operations*/
    int               videoBlankConstrainViewport;/*to store SD/HD viewport blender zlist parameters*/

    #define  VIEWPORT_BLANKED                 0x0001       /* Flag to indicate whether blank enabled */
    #define  VIEWPORT_INPUT_WINDOW_ENABLED    0x0002       /* Flag to indicate whether Input window enabled */
    #define VIEWPORT_INPUT_WINDOW_SET         0x0004      /* Flag to indicate whether Input window set */
    #define VIEWPORT_OUTPUT_WINDOW_ENABLED    0x0008      /* Flag to indicate whether Output window enabled */
    #define VIEWPORT_OUTPUT_WINDOW_SET        0x0010      /* Flag to indicate whether Output window Set */
    #define VIEWPORT_WINDOW_RECONFIGURE       0x0020 /*flag to indicate whether output window need to be reconfigured after resolution change*/

    USHORT     usDisplay_Format_Flags;       /*flags for video display formats*/

    #define VIEWPORT_PILLARBOX_ENABLED        0x0001   /* Flag to indicate whether Pillar box enabled */
    #define VIEWPORT_LETTERBOX_ENABLED        0x0002  /* Flag to indicate whether Letterbox enabled */
    #define VIEWPORT_MAN_PANSCAN_ENABLED      0x0004  /* Flag to indicate whether Mannaul PanScan enabled */

    UBYTE        globalAlphaMax;  /* Stores the max global alpha capable for the viewport */
    UBYTE        numSurfaceConnections; /* Stores the max num of surface connections capable for the viewport */
    int              connected_surface_id; /*Surface connected to viewport*/
} SHIM_VIEWPORT_t;

/* This structure is specific to Tevel, and used to pass the recent current window values to Tevel.*/
typedef struct SHIM_VIEWPORT_sd_s
{
    uint8_t                  viewport;
    uint8_t                  BlenderId;
    ViewportWindowsEx        CurrentWindows;
} SHIM_VIEWPORT_sd_t;

/* Viewport Function Prototypes */
/* Refer corresponding definitions for more details about the API like description, input parameters and other  */
HDI_STATUS VoViewPortEnable( uint8_t viewport,bool enable);
HDI_STATUS VoViewPortVideoBlank( uint8_t viewport,bool blank);
HDI_STATUS VoCheckIfPrimaryStatusOfDecoder(uint8_t decoderPrimaryStatus, int viewportid);

HDI_STATUS VoAttachViewportAndUpdateToSurface( ViewportAttach viewport_attach,int viewportid, int attachViewportIndex);
HDI_STATUS VoAttachViewportToSurface( ViewportAttach viewport_attach,int viewportid);
HDI_STATUS VoReAttachViewportToSurface( ViewportAttach viewport_attach,int viewportid);

void  VoUpdateViewportToSwap( int surfaceId,int viewportid);
void VoUpdateSwappedViewport(int surfaceId);
void VoSetOSDInpuOutPuttwindow(int viewport);

HDI_STATUS SHIM_VIEWPORT_Init(void);

HDI_STATUS SHIM_VIEWPORT_Setup(void);

HDI_STATUS SHIM_VIEWPORT_DeInit(void);
HDI_STATUS SHIM_VIEWPORT_SetWindows(DEVICE_NO decoder, uint8_t viewport);
HDI_STATUS SHIM_VIEWPORT_SetConstrainImageWindow(DEVICE_NO decoder, uint8_t viewport,uint8_t blender,BOOLEAN constrain );

HDI_STATUS SHIM_VIEWPORT_GetSDViewportID(DEVICE_NO decoder, uint8_t *pSDViewportId_p);
HDI_STATUS SHIM_VIEWPORT_GetHDViewportID(DEVICE_NO decoder, uint8_t *pHDViewportId_p);

/* This is specific to Tevel. */
SHIM_APV_API_STATUS SHIM_VIEWPORT_Reset_Windows(uint8_t viewport, uint8_t window_id);
SHIM_APV_API_STATUS SHIM_VIEWPORT_Override_ApplyWindows(ViewportWindowsEx *ConfigWindows, uint8_t viewport);

extern HDI_STATUS SHIM_DENC_GetViewportID(DEVICE_NO decoder, AV_PORT   Port_p,uint8_t *pViewportId_p);

#endif /* SHIM_VIEWPORT_H */


