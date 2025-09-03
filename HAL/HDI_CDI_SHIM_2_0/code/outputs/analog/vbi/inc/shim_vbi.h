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
 *  File Name           :  shim_vbi.h
 *  Author              :  
 *  Originated          :  17/11/2008
 *
 *  Description         :  Header file for VBI device component definitions, macros and prototypes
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
CQ =>ULive00680153 - Teletext Stop Start Handling not proper v1.31
CQ=>ULive00886168-CLONE of 871312: STB not entering into active standby mode immediately once user has initiated <STANDBY> (Intermittently) v1.88
CQ=>ULive01131235-Enhance CGMS support for 576p and NTSC standards 2.50
CQ=>ULive01127736-provide closed caption data to CORE and insert the CC data on VBI v2.50
CQ=>ULive01265629 - Compilation breaks seen on STBS platform v2.70 
CQ=>ULive01150354 - Closed caption insertion on VBI v2.76
Increased the number of CC buffers as buffer overrun issues are seen and 200 buffers are getting filled sooner - v2.85
CQ=>ULive01275871 - CC data seen on VBI for 2-3 secs after channel change issue  2.92
CQ=>ULive01277972 - Box will show blank AV with no key response after comming out of standby, When box booted with SCART. v2.93
CQ=>ULive01723945- [CISCO HD ZAPPER]  CGMS-A is not working CI_360
*/

#ifndef SHIM_VBI_PRIV_H
#define SHIM_VBI_PRIV_H

#define NUM_OF_VBI_FDS       (2)
#define POLL_TIMEOUT            (-1)

#define INVALID_WSS_DATA   (0xFF)   /* WSS need not be turned on if its 0xFF */
#define INVALID_CGMS_DATA     (0xFF)   /* CGMS need not be turned on if its 0xFF */

#define MAX_NO_AV_PORTS          5

#define VBI_MODULATION_INVALID   (0)  /* Clear the modulation bitmask */
#define MAX_NO_VBI_LINES_FOR_CONFIGURATION (33)  /* Max Number of VBI lines that can  be configured */

#define SHIM_CC_EVENT_LENGTH     5 /* All the events shall have same length */
#define SHIM_CC_START_INSERTION "START"
#define SHIM_CC_STOP_INSERTION  "STOP*"
#define SHIM_CC_READY_FOR_DISPLAY  "PTSRX"

#define SHIM_VIDEO_USER_DATA_NONE 0x00U  /* default selected user data bitmask */
#define SHIM_PARSE_CC_DATA        0x01U           /* bitmask to enable parsing of userdata for CC */

#define SHIM_CC_DISPLAY_THRESHOLD_PERIOD  500
#define SHIM_MAX_NB_CC_BUFFERS            1000

#define SHIM_MAX_POSSIBLE_CC_LENGTH_PER_USERDATA  32 /* In an userdata, there can be maximum of 32 bytes of CC_data */




/*Device State model*/
/* VBI_STATE defines the VBI device states */
typedef enum
{
  VBI_CLOSED,
  VBI_OPENED,
  VBI_ATTACHED,
  VBI_CONFIGURED
}VBI_STATE;



/* Display resolution last set */
typedef enum
{
   DISP_PASS_THROUGH = 0,
   DISP_720X480I_60Hz,
   DISP_720X480P_60Hz,
   DISP_720X576I_50Hz,
   DISP_720X576P_50Hz,
   DISP_1280X720P_50Hz,
   DISP_1280X720P_60Hz,
   DISP_1920X1080I_50Hz,
   DISP_1920X1080I_60Hz,
   DISP_UNKNOWN_RESOLUTION,
   DISP_MAX_RESOLUTION
}SHIM_DISPLAY_RESOLUTION;


/*VBI Device data structure */
typedef struct SHIM_VBI_s
{
    int             fd;    /* File descriptor of the VBI device */
    char            name[NDS_MAX_DEV_LENGTH];    /*  VBI device name */
    VbiCapsEx       capsEX;   /* VBI device capabilities */
    uint32_t        nb_connections; /* Nb of attachments possible with denc */
    VbiAttachment   *ConIds;  /* List of Denc Inputs the VBI device can be attached to */
    VbiAttachment   VbiAttach;   /* Denc device Input, which VBI device attached */
    OS_EVENT        *vbi_op_Sem;  /*this is to seriale vbi calls between insertion task and vosetopmode*/
    VBI_STATE       state;     /* state of VBI device */
    bool            bIsStandby;  /*To monitor the standby state and handle the VBI flush accordingly*/
}SHIM_VBI_t;



/* Function prototype for the WSS/CGMS calculation routine */
typedef void (*SHIM_CalcVBISignallingData)(uint8_t  cgms,uint8_t wss,uint8_t *vbiline_data);



/* Provides the table for resolution, modulation and the WSS insertion algorithm */
typedef struct
{
    SHIM_DISPLAY_RESOLUTION  disp_resolution;   /* Current resolution of the AV_PORT */
    uint32_t         modulation;                    /* Modulation to be used for the display resolution */
    uint32_t         nb_lines;
    uint32_t         line_nb[2];                         /* Line number where the data can be inserted */
    SHIM_CalcVBISignallingData vbi_calc_fn;    /* Function which calculates the WSS/CGMS for the above said modulation */
}SHIM_VBI_Signalling;

/* Data structure used in the insertion of CC */
typedef struct 
{
    void *buffer_handle;  /* Handle to the buffer manager */
    shim_circular_queue *queue_handle;  /* Handle to the queue where CC data will be pushed */
    int32_t read_fd;            /* Read_fd associated with the queue */
    int32_t write_fd;          /* Write fd associated with the queue */
    bool   enable_insertion;   /* flags that can Enable / Disable the VBI insertion */
}SHIM_VBI_INSERTION;


typedef struct
{
    ClockValue  pts; /* PTS information when userdata is read */
    uint8_t  cc_count;  /* nb of valid CC data */
    uint8_t  reserved[3];
    uint8_t  cc_type[SHIM_MAX_POSSIBLE_CC_LENGTH_PER_USERDATA];  /* 608/708 */
    uint8_t  cc_data1[SHIM_MAX_POSSIBLE_CC_LENGTH_PER_USERDATA];  /* CC data fiield 1*/
    uint8_t  cc_data2[SHIM_MAX_POSSIBLE_CC_LENGTH_PER_USERDATA];  /* CC data fiield 2*/
}shim_cc_data;


typedef struct
{
    uint8_t wss_control;    /* WSS data associated with the AV_PORT */
    uint8_t cgms_control;/* CGMS data associated with the AV_PORT */
}SHIM_WSS_Data;




/* VBI  Function Prototypes */
/* Refer corresponding definitions for more details about the API like description, input parameters and other  */

HDI_STATUS SHIM_VBI_Init(void);

HDI_STATUS SHIM_VBI_Setup(void);

HDI_STATUS VoInsertVBIData(DencVBIDataEx VbiData);

extern HDI_STATUS DemuxStartStopTtxtFilter(BOOLEAN control);

extern HDI_STATUS  initializeFrameBuffers(void);

HDI_STATUS SHIMOperateVBI(OPERATING_MODES  mode);



#endif  /* SHIM_VBI_PRIV_H */


