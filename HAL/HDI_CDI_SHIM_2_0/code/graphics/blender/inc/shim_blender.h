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
 *  File Name           :  shim_blender.h
 *  Author              :  
 *  Originated          :  17/11/2008
 *
 *  Description         :  Header file for Blender device component definitions, macros and prototypes
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sitaramm  $$Date:  Nov 17 2008 11:00:00  $
 *
 ******************************************************************************/
/*
CQ=>ULive00796811 -Unable to get the SD and HD resolution because of big endian compatibility issue v1.71
CQ=>ULive00872470-CLONE of 865544: constraining video output on analog ports whenever CIT bit is enabled for an AV service -v1.98
CQ=>ULive01291349 - [Telmex] No OSDs on Component/Composite Port - vCI_228
CQ=>ULive01471055 - HDMI start fails after soft reboot CI_303
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01923314=>CLONE of 1719758: [CompQC][DVRLite] - A/V is not coming out after changing the resolution from 720p to 1080i CI_419
Warning Removal - CI_420
*/

#ifndef SHIM_BLENDER_H
#define SHIM_BLENDER_H

/*Device State model*/
/* BLENDER_STATE defines the Blender device states */

typedef enum
{
  BLENDER_CLOSED,
  BLENDER_OPENED,
  BLENDER_CANVAS_SET,
  BLENDER_CONFIGURED
}BLENDER_STATE;

/*BLENDER_STANDARD defines the Blender types of standard */ 
typedef enum
{
  HD_BLENDER =0,
  SD_BLENDER =1,
  BLENDER_VIDEO_STANDARD_NONE =0xFF
}BLENDER_VIDEO_STANDARD;

typedef struct
{
    USHORT scan_rate;
    VIDEO_SCAN_MODE scan_mode;
}SHIM_SCAN_PARAM;

/*Blender Device data structure */
typedef struct SHIM_BLENDER_s
{
    int                                         fd;                                               /*file descriptor of the Blender device */
    uint8_t allocatedZlistPosition; /* to decide the zlist order for the viewports such as primary video, secondary video and graphics */
    char                                      name[NDS_MAX_DEV_LENGTH];    /* Name of the Blender device*/   
    BLENDER_STATE                    blender_state;                            /* state of the Blender device */
    OS_EVENT                             *blender_sem;                           /* pointer to semaphore to sync blender device operations */
    BlenderCapsEx                       caps;                                          /* capabilities of the blender device*/
    Dimension                              dimension;                                /* canvas dimension set to the blender by client*/
    SHIM_SCAN_PARAM                scan_param;
    BlenderBackgroundColour        bgColour;                                  /* Back ground colour information set by the client -REVISIT MSRAM*/
    BlenderViewportZlistPositions   *pzlistPos;                                /* Pointions of blender Z-list  -REVISIT MSRAM*/
    uint8_t                                   *pzlist;                                      /* Z-list array to set on the blender device*/
    uint8_t                          *pcur_zlist;                                      /* Z-list array to set on the blender device*/
	uint8_t                          *pbackup_zlist;
    BLENDER_VIDEO_STANDARD   VideoStandardType;                /* Whether blender video standard is  HD or SD */     
       USHORT  usBlender_Flags;/*flag for blanking HD/SD blender and constrain operations*/
     UBYTE                                     VideoBlender;/*Blender used for viewing*/ 
    UBYTE                                       IsLiveBlender; /*Blender Used for Transcoder*/
    #define VIDEO_BLANKED             0x0001      /*flag to indifate whether HD/SD blender is blanked */
    #define VIDEO_CONSTRAINED         0x0002      /*flag to indifate whether HD/SD blender is constrained*/
} SHIM_BLENDER_t;


typedef struct _tag_shim_graphics_viewport
{
   int viewportid;
}SHIM_GRAPHICS_VIEWPORT;

/* Blender Function Prototypes */
/* Refer corresponding definitions for more details about the API like description, input parameters and other  */

HDI_STATUS SHIM_BLENDER_Init(void);

HDI_STATUS SHIM_BLENDER_Setup(void);

HDI_STATUS SHIM_BLENDER_Deinit(void);

HDI_STATUS HDI2CDIEnableOSD( int decoder,
        int viewport,
        BOOLEAN enable
        );

HDI_STATUS VoBlenderSetCanvasDimensions( uint8_t blender,
      Dimension *pDimension,
      SHIM_SCAN_PARAM *scan_param
        );

HDI_STATUS VoBlenderSetBGColour(BlenderBackgroundColour *pBackgroundColour);
HDI_STATUS  VoEnableBlenderConnections(uint8_t blender, BOOLEAN enable);

HDI_STATUS setBlenderZLists(int blender,uint8_t *zlist);

HDI_STATUS SHIM_BLENDER_SetBackground(uint8_t uiBlenderId_p, 
                                                                                      YUV_COLOUR Colour_p
                                                                        );

HDI_STATUS SHIM_BLENDER_GetSDBlenderID(uint8_t *pSDBlenderId_p);

HDI_STATUS SHIM_BLENDER_GetHDBlenderID(uint8_t *pHDBlenderId_p);

HDI_STATUS yuv_to_rgb(uint8_t  y,  uint8_t  u,  uint8_t  v,
                             uint8_t *r, uint8_t *g, uint8_t *b);

void SHIM_DENC_GetHDResolution(int32_t *pHeight,int32_t *pWidth, 
                    uint16_t *scan_rate, VIDEO_SCAN_MODE *scan_mode);

void SHIM_DENC_GetSDResolution(int32_t *pHeight,int32_t *pWidth,
                        uint16_t *scan_rate, VIDEO_SCAN_MODE *scan_mode);
                        
void SHIM_GetBlenderDimension(uint8_t blender, Dimension *pDimension,
      SHIM_SCAN_PARAM *scan_param);

#endif /*SHIM_BLENDER_H */


