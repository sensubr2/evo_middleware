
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
 *  File Name           :  shim_denc.h
 *  Author              :  
 *  Originated          :  17/11/2008
 *
 *  Description         :  Header file for DENC component definitions, macros and prototypes
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sitaramm  $$Date:  Nov 17 2008 11:00:00  $
 *
 ******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00621471 - CIT feature Implementation - v1.23 
CQ=>ULive00796811 -Unable to get the SD and HD resolution because of big endian compatibility issue v1.71
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00880457-DENC Configuration error for one denc input for  SD v1.84 
CQ=>ULive00899271-New DENC configuration DENC_SD_YUV_CVBS and DENC_HD_YUV_SD_CVBS needed in SHIM..v1.92
CQ=>ULive00872470: constraining video output on analog ports whenever CIT bit is enabled for an AV service -v1.98
CQ=>ULive00999159 - SD video loss on standby In/out -v2.19
CQ=>ULive00999159 - The Macrvision effect is lost, after coming out of Standby on a Macrovision enabled service-v2.31
CQ=>ULive01131235-Enhance CGMS support for 576p and NTSC standards 2.50
CQ=> ULive01269175 - Unable to see output on CVBS & flicker during channel change due to change of viewport configuration in Issue 18 drivers v2.86
CQ=>ULive01300518 - SHIM changes to support new denc mode configuration [SHIM_CONFIG_DENC_CONFIG_MODE=DENC_SD_RGB_CVBS] - CI_245
CQ=>ULive01471055 - HDMI start fails after soft reboot CI_303
CQ=>ULive01302682: SD ports need to retain the states in standby in/out scenarios CI_304
*/
#include "denc.h"

#ifndef SHIM_DENC_H
#define SHIM_DENC_H

#define IS_BOOL(x)          ((x == TRUE) || (x == FALSE))

/* Macro to findout whether it is analog AVport or not */

#define IS_ANALOG_PORT(x)   ((x == RGBHV) || (x == YPrPb) || (x == SD))

#define INVALID_DENC_INPUT_INDEX (0xff)


#define SHIM_SD_YUV_COMPONENT  (2)
#define SHIM_HD_YUV_COMPONENT  (1)
#define SHIM_NO_YUV_COMPONENT  (0)

#define SHIM_SD_BLENDER   0
#define SHIM_HD_BLENDER  1

/*Device State model*/
/* DENC_STATE defines the Digital ENCoder device states */
typedef enum
{
  DENC_CLOSED,
  DENC_OPENED,
  DENC_ATTACHED,
  DENC_CONFIGURED
}DENC_STATE;


/* DENC_OUTPUT_MODE defines modes of Digital ENCoder */
typedef enum
{
  DENC_SD_RGB_YC_CVBS  = 0, /* Composite SD video output, RGB SCART (RGB+CVBS ) + S-Video(YC) SCART output */
  DENC_HD_YUV_SD_CVBS_YC = 1, /* HD-YUV=> component HD, Composite SD (CVBS) + S-Video (YC) output */
  DENC_SD_YUV_CVBS_YC =2,  /* SD-YUV=> component SD, Composite SD (CVBS) + S-Video (YC) output */
  DENC_HD_YUV_SD_CVBS = 3, /* HD-YUV=> component SD, Composite SD (CVBS) */
  DENC_SD_YUV_CVBS =4,  /* SD-YUV=> component SD, Composite SD (CVBS) */
  DENC_SD_RGB_CVBS =5,  /*  Composite SD video output, RGB SCART (RGB+CVBS )  */
  DENC_HD_YUV=6,
  DENC_SD_CVBS=7  
} DENC_OUTPUT_MODE;


/*Digital Encoder Device data structure */
typedef struct SHIM_DENC_s
{
    int                       fd;                                               /*File descriptor of the opened  DENC device */
    char                      name[NDS_MAX_DEV_LENGTH];      /*Name of the DENC device */
    DENC_STATE                denc_state;                                 /* State of DENC device */
    /* This array will contain the different blender ids  to which this device can be connected
        and zeroth entry will be used for connection*/

    int                       *connections;                        /* blender connection Arrary */
    Dimension                 sd_resolution;                        /* Resolution dimesions for SD */
   /*There should be three instance of these capablities for each dacs or encoders*/
    DencCapsV3                caps;                                     /* DENC Device capabilities */
    uint32_t			      version;                                /* DENC supported Version */
    DencInputCaps             sd_inputCaps;                        /* DENC device input capabilities for SD*/
    DencInputCaps             hd_inputCaps;                       /*DENC device input capabilities for HD*/
    DencInputConfiguration    sd_inputConfig;                         /* Input Configuration set to the DENC device */
    DencInputConfiguration    hd_inputConfig;                         /* Input Configuration set to the DENC device */
    DACsConfiguration         DacsConfig;                         /* DENC device avilable  DACs configurations */
    Dimension                 hd_resolution;                    /* Resolution dimesions for HD */
    DENC_OUTPUT_MODE          output_mode;                      /* output mode of DENC device */
    uint8_t                   sd_input_index;                  /* SD source  Identifier */
    uint8_t                   hd_input_index;                 /*  HD source Identifier */
    int8_t                    sd_vbi_index;                  /* SD source  Identifier */
    int8_t                    hd_vbi_index;                 /*  HD source Identifier */
	bool                      b_is_cit_set;                                   /* CIT Flag Indicator */
    bool                      bIsMacroVisionSet;                      /*Is MacroVision Set on the denc*/
    ANTI_TAPING_PARAMS        anti_taping_p;                     /* DENC  device Anti Taping Parameters */
} SHIM_DENC_t;

/* DENC  Function Prototypes */
/* Refer corresponding definitions for more details about the API like description, input parameters and other  */

HDI_STATUS SHIM_DENC_Init(void);

HDI_STATUS SHIM_DENC_Setup( char *devName,
		SHIM_DENC_t *pDenc
		);
int32_t  SHIM_GetVBIIndexByPort(AV_PORT  port);
int32_t  SHIM_GetVBIIndexByBlender(uint32_t  blender_con);

HDI_STATUS SHIM_DENC_DeInit(void);

HDI_STATUS setupSuperDencConfig (DENC_OUTPUT_MODE output_mode);


HDI_STATUS setupSuperDencConfig_Ex (DENC_OUTPUT_MODE output_mode);



extern void HDSurface_attach(void);

HDI_STATUS SHIM_DENC_GetViewportID(DEVICE_NO decoder, AV_PORT   Port_p,uint8_t *pViewportId_p);
HDI_STATUS SHIM_DENC_Macrovision_Control ( DEVICE_NO decoder,
      AV_PORT port,
      BOOLEAN taping_prevented);

void SHIM_DENC_GetHDResolution(int32_t *pHeight,int32_t *pWidth, 
                    uint16_t *scan_rate, VIDEO_SCAN_MODE *scan_mode);

void SHIM_DENC_GetSDResolution(int32_t *pHeight,int32_t *pWidth,
                        uint16_t *scan_rate, VIDEO_SCAN_MODE *scan_mode);

extern HDI_STATUS SHIM_BLENDER_GetSDBlenderID(uint8_t *pSDBlenderId_p);

extern HDI_STATUS SHIM_BLENDER_GetHDBlenderID(uint8_t *pHDBlenderId_p);

extern HDI_STATUS SHIM_VIEWPORT_GetSDViewportID(DEVICE_NO decoder, uint8_t *pSDViewportId_p);

extern HDI_STATUS SHIM_VIEWPORT_GetHDViewportID(DEVICE_NO decoder, uint8_t *pHDViewportId_p);

extern HDI_STATUS SHIM_CVBS_Cinch_Open(void);

 extern HDI_STATUS SHIM_YUV_Cinch_Open(void);

 extern HDI_STATUS SHIM_SVIDEO_Cinch_Open(void);
 
 extern HDI_STATUS SHIM_CVBS_Cinch_Close(void);

 extern HDI_STATUS SHIM_YUV_Cinch_Close(void);

 extern HDI_STATUS SHIM_SVIDEO_Cinch_Close(void);
 
HDI_STATUS SHIMOperateDENC(OPERATING_MODES  mode);

HDI_STATUS HDISHIM_ConfigureDencOutput(BOOLEAN enable);

#endif /* SHIM_DENC_H */


