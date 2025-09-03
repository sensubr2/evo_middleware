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
 *  Project Name        :  Fusion 1 (F1)
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_vbi.c
 *  Author              :  Edd Beale
 *  Originated          :  17/08/2005
 *
 *  Description         :  Implementation of VBI component for Video Output Module
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   vinayv  $$Date:   Oct 11 2006 15:21:58  $
 *
 *   $Revision:   1.3  $$Author:   sitaramm  $$Date:   Nov 17 2008 11:00:00  $
 *
 ******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00645700 - NDS LAB -- HD output seems to be coming in Y Pb Pr port - Version 1.17
CQ=>ULive00650321 - [EVO 850PVR]Box crashes when stressing it by keeping into/outof standby multiple times - v1.18
CQ=>ULive00665799:Feature Diversity in PES-version 1.29
CQ=>ULive00621482 - Aspect Ratio Refactoring in Evolution - v1.45
CQ=>ULive00777491 - CGMS-A Data not retained after tuning to a service which has CGMS-A bits enabled in it - v1.57
CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59
CQ=>ULive00785570 - Correct the debug prints for the error message corruption .. v1.60
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00868874 - CLONE of 796218: Clone of 796196: [LIVE]- Delay in display of EBU subtitles are observed during Live viewing -v1.78
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00886168-CLONE of 871312: STB not entering into active standby mode immediately once user has initiated <STANDBY> (Intermittently)  v1.88
CQ=>ULive00899271-New DENC configuration DENC_SD_YUV_CVBS and DENC_HD_YUV_SD_CVBS needed in SHIM..v1.92
CQ=>ULive00962805-Enhance the Multiple VBI Device configuration support for SD and component (SD or HD) ports v2.03
CQ=>ULive00970294-CCI byte - "Copy once" and "Copy no further" values are reversed(Clone of 739222) v2.05
CQ=>ULive01127736-provide closed caption data to CORE and insert the CC data on VBI v2.50
CQ=>ULive01131235-Enhance CGMS support for 576p and NTSC standards 2.50
CQ=>ULive01148252 - SHIM2.0 changes to support boxes with only HD ports and NO analog ports - v2.53
CQ=>ULive01253668 - Compilation warnings for VBI module when WSS/CGMS is never used v2.60
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01260522 - [India 3.0] Box goes to active standby on rebooting while tuned to any service in the below scenario - v2.69
CQ=>ULive01265629 - Compilation breaks seen on STBS platform v2.70 
CQ=>ULive01265036 - Box getting stuck - on changing the TV setup & resolution screens v2.70
CQ=>ULive01150354 - Closed caption insertion on VBI v2.76
CQ=>ULive01272135 - Closed caption data inserted in VBI is corrupted after long run v2.78
Moved the implementation of HDISetClosedCaptioningModeXt() outside VBI Support - v2.80
CQ=>ULive01275871 - CC data seen on VBI for 2-3 secs after channel change issue v2.85, 2.92
CQ=>ULive01277987 - CC data is displaying with 2-3 sec difference between VBI and HDMI [Intermittent] v2.92
CQ=>ULive01277972 - Box will show blank AV with no key response after comming out of standby, When box booted with SCART. v2.93
Subtract the PTS with a threshold, can lead to subscribing to a clock value reached event which never occurs (due to stream wraparound) v2.97_CI_225
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01711422 - Resolve the compilation errors  vCI_318
CQ=>ULive01723945- [CISCO HD ZAPPER]  CGMS-A is not working CI_360
CQ=>ULive01752575 - [Webkit]: Crash in SHIM while NONTS video playback CI_389
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include <stropts.h>
#include <string.h>
#include <errno.h>
#include <sys/mman.h>
#include <poll.h>
#include <signal.h>
#include <common.h>
#include <denc.h>
#include <vbi.h>
#include <clocksync.h>
#include <ctype.h>
#define PTS   VIDEO_PTS /* CQ-148249 */
#include <videodecoder.h>
#undef PTS
#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdicore.h"
#include "hdievent.h"
#include "swconfig.h"
#include "drvinit.h"
#include "drvvideoout.h"
#include "shim_proc_hndlr.h"
#include "shim_debug.h"
#include "shim_output.h"
#include "shim_decoder.h"
#include "shim_buffer_manager.h"
#include "shim_vbi.h"
#include "shim_denc.h"
#include "shim_video_out.h"
#include "shim_videodecoder.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(VBI_SHIM)
XDEBUG_DEFINE_FILE("shim_vbi.c", VBI_SHIM)
static const char *shim_ver = "VBI_SHIM 2.0";
SHIM_XDebugLog(vbi,VBI_SHIM)
#endif


#ifdef SHIM_VBI_SUPPORT


#define SHIM_WSS_ENABLED           1          /* 16:9 AR is set or WSS is enabled */
#define SHIM_WSS_DISABLED         0         /* 4:3 AR is set or WSS is disabled */
#define SHIM_MAX_NUM_VBI_POLL_FDS    2        /* Number of Poll FDS for VBI */
#define SHIM_NB_VBI_POLL_FDS    (1)
#define SHIM_POLL_INFINITE_TIMEOUT  (-1)
#define SHIM_IMMEDIATE_TIMEOUT        (0)
#define SHIM_CC_FIFO_INDEX_FOR_POLL       0
#define SHIM_CC_QUEUE_INDEX_FOR_POLL   1


#define CGMS_CCI_BYTE_COPY_FREELY                (0x00)  /*  (0,0):(b6,b5) from CCI Byte(0x00): Copy freely */
#define CGMS_CCI_BYTE_COPY_NO_FURTHER            (0x01)  /*  (0,1):(b6,b5) from CCI Byte(0x20): Copy No Further */
#define CGMS_CCI_BYTE_COPY_ONCE                  (0x02)  /*  (1,0):(b6,b5) from CCI Byte(0x40): Copy Once */
#define CGMS_CCI_BYTE_COPY_NEVER                 (0x03)  /* (1,1):(b6,b5) from CCI Byte(0x60): Copy Never */

#define CGMS_EN300294_COPY_FREELY                        (0x00)  /* (0,0) : (b13,b12) from EN300294 : Copy control/not asserted */
#define CGMS_EN300294_COPY_ONCE                             (0x10)  /* (0,1) : (b13,b12)  from EN300294 : Copy Once*/
#define CGMS_EN300294_COPY_NO_FURTHER                  (0x20)  /* (1,0) : (b13,b12)  from EN300294 : Copy No More/No Further */
#define CGMS_EN300294_COPY_NEVER                            (0x30)  /* (1,1) : (b13,b12) from EN300294 : Copy Never*/

#define SHIM_NTSC_FIELD1_CAPTIONS  (0x00)
#define SHIM_NTSC_FIELD2_CAPTIONS  (0x01)

#define SHIM_NULL_BYTE_IN_VBI   (0x80)

#define SHIM_LINE_21      1 /* 1<< 0  indicating line 21*/
#define SHIM_LINE_284     2 /* 1<<1 indicating line 284 */

#define MAX_NUM_DATA_BYTES_IEC61880              (14)    /* 14 data bits for IEC61880 */
static SHIM_VBI_t g_SHIM_VBI[MAX_NO_VBI_DEVICES];
static ULONG vbiInsertTaskStack[VBI_INSERT_STACK_SIZE/4];

static int VbiDummyWriteFifoFd = -1,VbiDummyReadFifoFd = -1;

#ifdef SHIM_TELETEXT_INSERTION_ON_VBI
OS_EVENT *vbiSem;
int VbiReadFifoFd=-1,VbiWriteFifoFd=-1;
int VbiDataReadFifoFd=-1,VbiDataWriteFifoFd=-1;
BOOLEAN vbiTaskBlock=FALSE;

extern unsigned int current_request, out_standing_insert_requests;
extern VbiFrameData VbiFrames[MAX_FRAMES];
extern BOOLEAN processPesPacketBlock;
extern int full[MAX_FRAMES];
extern ULONG    field_count;
extern BOOLEAN  skip_even;
#endif /* SHIM_TELETEXT_INSERTION_ON_VBI */

#ifdef SHIM_CC_INSERTION_ON_VBI
SHIM_VBI_INSERTION   cc_insertion;
static void shim_cancel_cc_insertion(SHIM_VBI_INSERTION *cc_insert_param);
static int32_t shim_clear_cc_display(void);
static int32_t shim_get_cc_data_for_pairing(uint8_t required_cc_field, uint8_t cc_byte[2]);
static void shim_subtract_pts(ClockValue  *clock_value, uint32_t subtract_time_in_ms);
static int32_t shim_calculate_pts_difference(ClockValue  *pts1, ClockValue *pts2, uint32_t *diff);

static void shim_handle_cc_events(SHIM_VBI_INSERTION   *cc_insert_param);
static int32_t shim_get_clock_value(ClockValue *clock_value);
static void shim_handle_cc_data (SHIM_VBI_INSERTION   *cc_insert_param);
static int32_t shim_insert_cc_data(shim_cc_data *cc_data, bool process_null_bytes);
void *shim_get_cc_buffer_handle(void);
shim_circular_queue *shim_get_cc_queue(void);

#ifdef SHIM_DUMP_CC_DATA_FILE
static void shim_dump_cc_queue_to_file(uint8_t *field, uint8_t *cc1, uint8_t *cc2, uint8_t cc_count);
static void shim_dump_cc_insertion_to_file(VbiLineData *cc_line_data, uint8_t num_lines);
#endif

#endif

/* Proc Interface  Registered Handler */
void SHIM_VBI_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist);

/* VBI Private Function prototypes */
static HDI_STATUS SHIM_VBI_Device_Init(int dev_num);

void VBIinsertionTask(void *pdata);

HDI_STATUS setupVBIDevice(int vbi_index, AV_PORT port);

HDI_STATUS SHIM_CloseVBIDevice(int vbi_index);

HDI_STATUS SHIMControlVBIDevice(int vbi_index,AV_PORT port);

void SHIM_Write_VBI_fifo(void);



SHIM_DISPLAY_RESOLUTION g_currentResolution[MAX_NO_AV_PORTS] = {DISP_PASS_THROUGH};
void SHIM_SaveCurrentResolution(AV_PORT port, SHIM_DISPLAY_RESOLUTION disp_resolution);


int H2CAV_GetClockValue(DEVICE_NO decoder,ClockValue *clock_value);
void SHIM_CalcEN300294Data (uint8_t  cgms,uint8_t wss,uint8_t *vbiline_data);
void SHIM_CalculateIEC61880_CRC(uint8_t *vbidata);
void SHIM_CalcIEC61880Data(uint8_t  cgms,uint8_t wss,uint8_t *vbiline_data);
HDI_STATUS SHIM_ConfigureVBIDevices(void);
static HDI_STATUS SHIM_GetVBIDeviceCaps(int vbi_index);
extern int32_t  SHIM_GetVBIIndexByPort(AV_PORT port);
extern int32_t  SHIM_GetVBIIndexByBlender(uint32_t  blender_con);
HDI_STATUS SHIM_InsertVBISignalingData(int32_t vbi_fd, uint32_t modulation, uint16_t nb_lines,uint32_t *line_nb, uint8_t *data);
HDI_STATUS SHIM_UpdateVBIData(HDI_VBI_DATA *vbi_data_p,int32_t  vbi_index);
HDI_STATUS SHIM_DisableVBISignallingData (int32_t vbi_fd, uint32_t modulation);
bool SHIM_IsCCInsertionOnVBIEnabled(void);
extern void SHIM_AssociateVBIWithDenc(uint32_t nb_vbi, uint32_t *nb_conn,uint8_t conn_ids[][2]);
uint8_t  SHIM_GetDencInputIndex(uint32_t vbi_index);
bool shim_is_big_endian(void);
void SHIM_NotifyCCForDisplay(void);
extern HDI_STATUS SHIM_SetClockSyncSetValue(int decoder, ClockValue *clock_value );
extern HDI_STATUS ClockSyncSubscribeEvents(int decoder, int ClockSyncEvents);

#ifdef SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING
extern bool SHIM_IsClockSyncPrimed(DEVICE_NO clkSyncDevice);
#endif /* SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING */

SHIM_WSS_Data g_WSS_CGMS_Data[MAX_NO_VBI_DEVICES] = {{INVALID_WSS_DATA,INVALID_CGMS_DATA}};

#if defined(SHIM_CONFIG_CGMS_SUPPORT) || defined(SHIM_CONFIG_WSS_SUPPORT)

static SHIM_VBI_Signalling  gVBISignalingDataForAllResolutions[DISP_MAX_RESOLUTION-1] =
{
/* .disp_resolution ,    .modulation    .nb_lines         .line_nb     .vbi_calc_fn    */
  { DISP_720X480I_60Hz,  VBI_MODULATION_IEC61880,  2,     {20, 283}, SHIM_CalcIEC61880Data},
  { DISP_720X480P_60Hz,  VBI_MODULATION_INVALID,   0,     {0, 0},    NULL},
  { DISP_720X576I_50Hz,  VBI_MODULATION_EN300294,  1,     {23,0},    SHIM_CalcEN300294Data},
  { DISP_720X576P_50Hz,  VBI_MODULATION_IEC62375,  1,     {43,0},    SHIM_CalcEN300294Data},
  { DISP_1280X720P_50Hz, VBI_MODULATION_INVALID,   0,     {0, 0},    NULL},
  { DISP_1280X720P_60Hz, VBI_MODULATION_INVALID,   0,     {0, 0},    NULL},
  { DISP_1920X1080I_50Hz, VBI_MODULATION_INVALID,  0,     {0, 0},    NULL},
  { DISP_1920X1080I_60Hz, VBI_MODULATION_INVALID,  0,     {0, 0},    NULL},
  { DISP_UNKNOWN_RESOLUTION,VBI_MODULATION_INVALID,0,     {0, 0},    NULL}
};

#endif

 
    
/*                                           S1/
    ----<-----------------------<-------------/  --------------<--|
    |           |                                                 |
    |    ___    v      ___     ___     ___     ___     ___        ^
    |   |   |   |     |   |   |   |   |   |   |   |   |   |       |
    |-->| D |---XOR-->| D |-->| D |-->| D |-->| D |-->| D |--|--->XOR     
        |___|         |___|   |___|   |___|   |___|   |___|  |    |
                                                             |----|------>b     
                                                                  |
                                                                  ^          S2-----> Output
                                                                  |
Input ------------------------>-----------------------------------|------>a


Preset of CRCC in Figure 4 shall be all 1.
The generator polynomial G(X) = X6 + X + 1

The CRCC is generated in successive steps as follows:
1) S1 is closed, and S2 is set to position a;
2) 14 bits data are input from the beginning;
3) S1 is opened, S2 set to position b, and CRCC is output from bit number 15.

*/
/* Calculate the CRC for IEC61880 format data */
void SHIM_CalculateIEC61880_CRC(uint8_t *vbi_data)
{
    unsigned int bitstream = vbi_data[0] | (vbi_data[1]<<8);
    unsigned char crc_data = 0x3F;
    unsigned int idx = 0,input_data_bit,bit5,carry_over;

    for (idx = 0;idx<MAX_NUM_DATA_BYTES_IEC61880;idx++)
    {
        input_data_bit = (bitstream >> idx) & 0x01;
        carry_over = (crc_data & 0x01) ^ input_data_bit;

        bit5 = crc_data >> 5;

        crc_data = crc_data >> 1;
        crc_data = (crc_data & 0x0F) | ((bit5 ^ carry_over) << 4) | (carry_over <<5);
    }
   
    VBI_DBG(FEATURE_VBI_CGMS,LOG_DEBUG_MSG,"Calculated crc for IEC61880 :%#x",crc_data);

    vbi_data[1] = (vbi_data[1]&0x3F) | ((crc_data & 0x03)<<6);
    vbi_data[2] = crc_data >> 2;
    return;
} /* SHIM_CalculateIEC61880_CRC () */




/* calculate the WSS/CGMS data to be inserted . Usable for NTSC outputs */
/*
     ---------------------------------------------------------------------------------
Bit  | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |10 |11 |12 |13 |14 |15 |16 |17 |18 |19 |20 |
     ---------------------------------------------------------------------------------  
Data WORD 0  |      WORD 1   |             WORD 2            |   CRCC - 6 bits       |
     ---------------------------------------------------------------------------------

Word -0 has the definition for aspect ratio
Bit 1 2
    0 0 4:3 Normal
    1 0 16:9 Normal 
    0 1 4:3 Letter box
    1 1 Not defined
    
Word - 1 Shall be 0000 to indicate that Word-2 carries COPY CONTROL INFORMATION (CGMS)


WORD 2 
Bit 7 -> Copyright
Bit 8 -> Copy generation bit

---------------------------------------------------------------------------------------------------
   | 1 Copyright subsists and copyright is being asserted via CGMS-A                               |
7  ------------------------------------------------------------------------------------------------ 
   | 0 No copyright subsists or copying is not being restricted via CGMS-A, or status unknown      |
---------------------------------------------------------------------------------------------------
   | 1 Not to be time shifted or status unknown.If bit number 7 is 1 then no copying is permitted  |
 8 ------------------------------------------------------------------------------------------------
   | 0 To be time-shifted or copying is permitted                                                  |
---------------------------------------------------------------------------------------------------

CRCC - 6 bits , The Generator polynomial is G(X) = X6 + X + 1

*/


void SHIM_CalcIEC61880Data(uint8_t  cgms,uint8_t wss,uint8_t *vbiline_data)
{
#ifndef SHIM_CONFIG_CGMS_SUPPORT
    cgms = INVALID_CGMS_DATA;
#endif
    switch(cgms)
    {
        case CGMS_CCI_BYTE_COPY_FREELY:
            vbiline_data[0] = 0x0;
            break;

        case CGMS_CCI_BYTE_COPY_NO_FURTHER:
            vbiline_data[0] = 0x80;
            break;

        case CGMS_CCI_BYTE_COPY_ONCE:
            vbiline_data[0] = 0x40;
            break;

        case CGMS_CCI_BYTE_COPY_NEVER:
            vbiline_data[0] = 0xC0;
            break;

        default :
            vbiline_data[0] = 0x0;
            break;

    }/* switch(cgms) */

#ifdef SHIM_CONFIG_WSS_SUPPORT
    wss = INVALID_WSS_DATA;
#endif
    if(SHIM_WSS_ENABLED == wss)
    {
        /* Set the WSS Info */
        vbiline_data[0] |= 0x01;
    }
    else
    {
        /* Clear the WSS info */
        vbiline_data[0] = (vbiline_data[0]& 0xCF);
    }
    
    vbiline_data[1] = 0;
    vbiline_data[2] = 0;

    SHIM_CalculateIEC61880_CRC(vbiline_data);
    
    return ;
} /* SHIM_CalcIEC61880Data () */

/* calculate the WSS/CGMS data to be inserted . Usable for PAL outputs

B0 B1 B2 B3 Aspect ratio    Picture placement   Active lines
0   0   0   1   4:3 Full    576
1   0   0   0   14:9    Letterbox Centre    504
0   1   0   0   14:9    Letterbox Top   504
1   1   0   1   16:9    Letterbox Centre    432
0   0   1   0   16:9    Letterbox Top   432
1   0   1   1   >16:9   Letterbox deeper than 16:9  <432
0   1   1   1   14:9    Full-height 4:3, framed to be "14:9-safe"   576
1   1   1   0   16:9    Full-height 16:9 (anamorphic)   576


B12 Mode
0   No copyright asserted or status unknown
1   Copyright asserted

B13 Mode
0   Copying not restricted
1   Copying restricted

*/


void SHIM_CalcEN300294Data (uint8_t  cgms,uint8_t wss,uint8_t *vbiline_data)
{

    uint8_t wss_data = 0,temp = 0,result = 0;
#ifndef SHIM_CONFIG_CGMS_SUPPORT
    cgms = INVALID_CGMS_DATA;
#endif
    switch(cgms)
    {
        case CGMS_CCI_BYTE_COPY_FREELY:
            vbiline_data[1]=CGMS_EN300294_COPY_FREELY;
            break;

        case CGMS_CCI_BYTE_COPY_NO_FURTHER:
            vbiline_data[1]=CGMS_EN300294_COPY_NO_FURTHER;
            break;

        case CGMS_CCI_BYTE_COPY_ONCE:
            vbiline_data[1]=CGMS_EN300294_COPY_ONCE;
            break;

        case CGMS_CCI_BYTE_COPY_NEVER:
            vbiline_data[1]=CGMS_EN300294_COPY_NEVER;
            break;
        default :
            vbiline_data[1] = 0x0;
            break;
    } /* switch(cgms) */
#ifndef  SHIM_CONFIG_WSS_SUPPORT
    wss = INVALID_WSS_DATA;
#endif
    if(SHIM_WSS_ENABLED == wss)
    {
        wss_data = 0x07;
    }
    else
    {
        wss_data = 0x00;
    }

    vbiline_data[0] = wss_data;
    //data[0] = data[0]<<1;/*MSB 8,7,6 Has aspect ratio.5th bit is odd parity bit*/
    /*Calculate the odd parity bit*/
    temp = vbiline_data[0];
    result = temp & 0x1;
    temp = temp>>1;
    result = result + (temp & 0x1);
    temp = temp>>1;
    result = result + (temp & 0x1);
    result= result%2;
    /* NOTE: If the result is 0 then add parity bit to the vbiline_data[0]*/
    if(0 == result)
    {
        vbiline_data[0] = vbiline_data[0]|0x8;
    }

    return;
} /* SHIM_CalcEN300294Data */



/******************************************************************************
 * Function    :  SHIM_VBI_Device_Init
 * Description :  This routine will initialize the specified VBI device data structure instance
 * Inputs      :  dev_num   -> VBI device Identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_VBI_Device_Init(int dev_num)
{
    HDI_STATUS HdiStatus=OK;

    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_INTERNAL_ENTRY," for VBI device %d",dev_num);

    g_SHIM_VBI[dev_num].fd=-1;
    g_SHIM_VBI[dev_num].state=VBI_CLOSED;

#ifdef SHIM_TELETEXT_INSERTION_ON_VBI
    /* REVISIT ->Initialize the FrameBuffers for all devices to insert TTX -MSRAM*/
    if(dev_num == 0)  /*frame buffers and semaphore are only vbi0 for TTX insertion*/
    {
        /* Semaphore should be part of VBI Global Data structure -MSRAM*/
        vbiSem=OSSemCreate(1);
        if(vbiSem == NULL)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"Failed to create vbiSem");
            HdiStatus=NOT_OK;
        }
        if(initializeFrameBuffers()!=OK)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"failed initializeFrameBuffers\n ");
            HdiStatus=NOT_OK;
        }
    } /* if(dev_num == 0) */
#endif  /* #ifdef SHIM_TELETEXT_INSERTION_ON_VBI */

    g_SHIM_VBI[dev_num].vbi_op_Sem=OSSemCreate(1);
    if(g_SHIM_VBI[dev_num].vbi_op_Sem == NULL)
    {
        VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"VBI_SUBSCRIBE_EVENTS failed: Error MSG:%s (error= %d)",strerror(errno),errno);
        HdiStatus = NOT_OK;
    }

    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;

} /* SHIM_VBI_Device_Init () */

/******************************************************************************
 * Function    :  SHIM_VBI_Init
 * Description :  This routine intialize all the available VBI device instances
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_VBI_Init(void)
{
    HDI_STATUS HdiStatus =OK;
    uint8_t ucDevCnt;
    PROC_REGISTRY p = {"VBI", SHIM_VBI_proc_read_handler,DEFAULT_PROC_BUFFER};
    int iRetVal;

    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"");

    /* Register with the proc interface an handler to the VBI device */
    iRetVal = proc_register_hndlr(&p);
    if(iRetVal !=0)
    {
       VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"Failed to Register VBI device Proc Handler ");
    }
    
    for (ucDevCnt = 0; ucDevCnt < MAX_NO_VBI_DEVICES; ucDevCnt++)
    {
        HdiStatus = SHIM_VBI_Device_Init(ucDevCnt);

        if(HdiStatus !=OK)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"Failed to Initialize VBI Device :%u",ucDevCnt);
            break;
        }
    }

    if(HdiStatus == OK)
    {
        VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"Initialized VBI Device successfully");
    }

    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
} /* SHIM_VBI_Init () */


/* TBD - Usage of semaphores */
HDI_STATUS SHIM_ConfigureVBIDevices(void)
{
    int32_t sd_vbi_index = -1,hd_vbi_index = -1;

    HDI_STATUS rv = OK;

    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_INTERNAL_ENTRY," ");
    
    /* Configure the VBI Device capable of attaching to SD Port (sd_input_index) */
    sd_vbi_index = SHIM_GetVBIIndexByBlender(SHIM_SD_BLENDER);
    if (sd_vbi_index != -1 && sd_vbi_index < MAX_NO_VBI_DEVICES )
    {
        if(g_SHIM_VBI[sd_vbi_index].state == VBI_CONFIGURED)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"VBI already opened and configured , fd : %d",g_SHIM_VBI[sd_vbi_index].fd);
            rv = OK;
        }
        else
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"Configuring the VBI Device for SD port");
            if ((rv = setupVBIDevice(sd_vbi_index,SD)) == OK)
            {
                VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"setupVBIDevice success");
            
                /* Setup the CGMS and WSS configuration if applicable */
                rv = SHIMControlVBIDevice(sd_vbi_index,SD);
                if(rv !=OK)
                {
                    VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_ERROR ,"SHIMControlVBIDevice [%d]  failed for SD port , retval= %d ",sd_vbi_index, rv);
                }
            }
            else
            {
                VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"setupVBIDevice failed");
            }
        }
    } /* if (sd_vbi_index != -1 && sd_vbi_index < MAX_NO_VBI_DEVICES ) */

    /* Configure the VBI device attached to HD Input index of Denc */
    hd_vbi_index = SHIM_GetVBIIndexByBlender(SHIM_HD_BLENDER);
    if ((hd_vbi_index != -1) && (sd_vbi_index != hd_vbi_index) && (hd_vbi_index < MAX_NO_VBI_DEVICES ))
    {
        if(g_SHIM_VBI[hd_vbi_index].state == VBI_CONFIGURED)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"VBI already opened and configured , fd : %d",g_SHIM_VBI[hd_vbi_index].fd);
            rv = OK;
        }
        else
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"Configuring the VBI Device for YPrPb port");
            if ((rv = setupVBIDevice(hd_vbi_index,YPrPb)) == OK)
            {
                VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"setupVBIDevice success");
                rv = SHIMControlVBIDevice(hd_vbi_index,YPrPb);
                if(rv !=OK)
                {
                    VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_ERROR ,"SHIMControlVBIDevice [%d]  failed for YPrPb Port,  retval= %d ",hd_vbi_index, rv);
                }
            }
        }
    }
    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_INTERNAL_EXIT,"Status : %s", (rv == OK)?"SUCCESS":"FAILED");
    return rv;
} /* SHIM_ConfigureVBIDevices () */


/******************************************************************************
 * Function    :  SHIM_VBI_Setup
 * Description :  This routine will setup all the supported VBI devices and Create the Task to insert the VBI data.
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_VBI_Setup(void)
{
    HDI_STATUS HdiStatus=NOT_OK;
    OS_STATUS os_err;
    int ucDevCnt;
    uint32_t nb_conn[MAX_NO_VBI_DEVICES];
    uint8_t conn_ids[MAX_NO_VBI_DEVICES][2]; /* Here 2 is the number of possible input index */
    int32_t idx = 0;

    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"");

    for (ucDevCnt = 0; ucDevCnt < MAX_NO_VBI_DEVICES; ucDevCnt++)
    {
        /*update the vbi device name */
        sprintf(g_SHIM_VBI[ucDevCnt].name,"%s%d",VBI_DEVICE,ucDevCnt);
        
        /* Get the capability of VBI Device and identify the possible DENC attachments */
        HdiStatus = SHIM_GetVBIDeviceCaps(ucDevCnt);

        if (HdiStatus != OK)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"SHIM_GetVBIDeviceCaps failed");
        }

        nb_conn[ucDevCnt] =  g_SHIM_VBI[ucDevCnt].nb_connections;
        VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"Nb of connections for VBI[%d] = %d",ucDevCnt,nb_conn[ucDevCnt]);
        for (idx = 0;idx<nb_conn[ucDevCnt];idx++)
        {
            conn_ids[ucDevCnt][idx] = g_SHIM_VBI[ucDevCnt].ConIds[idx].inputIndex;
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"conn_ids[%d][%d] = %d",ucDevCnt,idx,conn_ids[ucDevCnt][idx]);
        }
    } /* for (ucDevCnt = 0; ucDevCnt  .... */
    
    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"Finding the matching of VBI device with appropriate denc input index");
    SHIM_AssociateVBIWithDenc(MAX_NO_VBI_DEVICES, &nb_conn[0],conn_ids);
    
    /* Configure the VBI Devices for both HD (if applicable) and SD */
    HdiStatus = SHIM_ConfigureVBIDevices();
    if (HdiStatus != OK)
    {
        VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"SHIM_GetVBIDeviceCaps failed");
    }


    if(HdiStatus == OK || ucDevCnt > 0)
    {
        if(shim_create_fifo("/fifo/vbififo", &VbiDummyReadFifoFd,&VbiDummyWriteFifoFd)==-1)    
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"create /fifo/vbififo failed");            
            HdiStatus = NOT_OK;
        }
        if ( OK == HdiStatus )  
        {
            /*create a task*/
            if((os_err = (UBYTE)OSAddTask(VBIinsertionTask, VBI_INSERT_PRIORITY, vbiInsertTaskStack, VBI_INSERT_STACK_SIZE)) != OS_NO_ERR)
            {
                VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"can't create VBIinsertionTask os_err = %d", os_err);
            }
            else
            {
                HdiStatus=OK;
                VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"Created VBI task successfully");
            }
        }
    }

    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_GetVBIDeviceCaps
 * Description :  This routine will identify the attaching capability for the VBI Devices
                 (i.e. open the device, retrieve the capabilities and determine the probable attachments)
 * Inputs      :  vbi_index   -> index to the global VBI data structure instance
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_GetVBIDeviceCaps(int vbi_index)
{
    HDI_STATUS HdiStatus= OK;
    uint32_t  CapsVersions = 0x0;
    VbiCapsV0 *capsV0;
    int rv;
    int i;
    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"");

    do
    {
        if(g_SHIM_VBI[vbi_index].fd != -1)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"VBI already opened");
            HdiStatus = NOT_OK;
            break;
        }
        
        if((g_SHIM_VBI[vbi_index].fd = VBI_OPEN(g_SHIM_VBI[vbi_index].name, O_RDWR)) == -1)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"Can't open %s Device,  :Error message :%s (error no = %d)", g_SHIM_VBI[vbi_index].name,strerror(errno),errno);
            HdiStatus = NOT_OK;
            break;
        }
        
        VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"VBI Device opened is %s",g_SHIM_VBI[vbi_index].name);
        g_SHIM_VBI[vbi_index].state=VBI_OPENED;

        rv=VBI_CONFIG_IOCTL(g_SHIM_VBI[vbi_index].fd,VBI_GET_CAPS_EX_VERSIONS,&CapsVersions);
        if(rv != 0 )
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"failed VBI_GET_CAPS_EX_VERSIONS with errno %d ",errno);
            HdiStatus = NOT_OK;
            break;
        }
        
        if(CapsVersions !=  VBI_CAP_V0)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"Invalid capabiliy version %d ",CapsVersions);
            HdiStatus = NOT_OK;
            break;
        }
        
        VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"fd: %d capabiliy version %d ",g_SHIM_VBI[vbi_index].fd, CapsVersions);
        g_SHIM_VBI[vbi_index].capsEX.version=VBI_CAP_V0;
        g_SHIM_VBI[vbi_index].capsEX.capabilitySize=sizeof(VbiCapsV0);
        g_SHIM_VBI[vbi_index].capsEX.capability=malloc(sizeof(VbiCapsV0));
        
        if(g_SHIM_VBI[vbi_index].capsEX.capability == NULL)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"malloc for capabilities failed");
            HdiStatus = NOT_OK;
            break;
        }
        
        rv=VBI_CONFIG_IOCTL(g_SHIM_VBI[vbi_index].fd,VBI_GET_CAPS_EX,&g_SHIM_VBI[vbi_index].capsEX);
        if(rv!=0)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"failed VBI_GET_CAPS_EX with errno %d ",errno);
            HdiStatus = NOT_OK;
            break;
        }
        
        VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"Retrieved VBI Extended capabilities");
        capsV0=(VbiCapsV0 *)(g_SHIM_VBI[vbi_index].capsEX.capability);
        VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"VBI features %d, modulations %d, numConnections %d",capsV0->features,capsV0->modulations,capsV0->numConnections);
        
        g_SHIM_VBI[vbi_index].nb_connections = capsV0->numConnections;
        g_SHIM_VBI[vbi_index].ConIds=malloc(capsV0->numConnections*sizeof(VbiAttachment));
        
        if(g_SHIM_VBI[vbi_index].ConIds == NULL)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"malloc for Connection IDs failed");
            HdiStatus = NOT_OK;
            break;
        }
        
        rv=VBI_CONFIG_IOCTL(g_SHIM_VBI[vbi_index].fd,VBI_GET_CONNECTION_IDS,g_SHIM_VBI[vbi_index].ConIds);
        if(rv!=0)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"failed VBI_GET_CONNECTION_IDS with errno %d",errno);
            HdiStatus = NOT_OK;
            break;
        }
        
        for(i=0;i<capsV0->numConnections;i++)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"attachment Denc ID %d",g_SHIM_VBI[vbi_index].ConIds[i].dencId);
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"attachment Input ID %d",g_SHIM_VBI[vbi_index].ConIds[i].inputIndex);
        }

        /* Set the standby flag to FALSE */
        g_SHIM_VBI[vbi_index].bIsStandby = FALSE;
    }while (0);
    return HdiStatus;
} /* SHIM_GetVBIDeviceCaps */

/******************************************************************************
 * Function    :  setupVBIDevice
 * Description :  This routine will setup the specified VBI device instance (i.e. open the device, retrieve the capabilities, attach it
 *           and configure the VBI lines accordingly.
 * Inputs      :  vbi_index   -> index to the global VBI data structure instance
 *               port   -> To which port the VBI device shall be attached to 
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS setupVBIDevice(int vbi_index, AV_PORT port)
{
    HDI_STATUS HdiStatus= OK;
    VbiCapsV0 *capsV0;
    int rv, iVBILineIndex;
#if defined(SHIM_CONFIG_CGMS_SUPPORT) || defined(SHIM_CONFIG_WSS_SUPPORT)
    SHIM_VBI_Signalling  *vbisignalling = NULL;
#endif
    VbiLineConfigure lineConfig[MAX_NO_VBI_LINES_FOR_CONFIGURATION];
    VbiConfigure vbiConfig;

    UBYTE os_err = OS_SEM_ERR; /* Error Value shall not point to success */

#ifndef  SHIM_CC_INSERTION_ON_VBI
    uint32_t line;
#endif

    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"");
    
    memset (lineConfig, 0, sizeof(lineConfig));

    do
    {
        if(g_SHIM_VBI[vbi_index].state == VBI_CONFIGURED)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"VBI already opened and configured , fd : %d",g_SHIM_VBI[vbi_index].fd);
            HdiStatus = NOT_OK;
            break;
        }

         /*this is to serialize vbi ops between this task and vosetopmode*/
        OSSemPend(g_SHIM_VBI[vbi_index].vbi_op_Sem,OS_NO_TIMEOUT,&os_err);
        if(os_err != OS_NO_ERR)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR," failed to acquire vbi_op_Sem");
            break;
        }

        if(g_SHIM_VBI[vbi_index].state == VBI_CLOSED)
        {
            if((g_SHIM_VBI[vbi_index].fd = VBI_OPEN(g_SHIM_VBI[vbi_index].name, O_RDWR)) == -1)
            {
                VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"Can't open %s Device,  :Error message :%s (error no = %d)", g_SHIM_VBI[vbi_index].name,strerror(errno),errno);
                HdiStatus = NOT_OK;
                break;
            }
             VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"VBI Device opened is %s, fd : %d",g_SHIM_VBI[vbi_index].name, g_SHIM_VBI[vbi_index].fd);
            g_SHIM_VBI[vbi_index].state=VBI_OPENED;
        }
       

        if(g_SHIM_VBI[vbi_index].state == VBI_OPENED)
        {
            /* REVISIT - Connection IDs are not used */
            g_SHIM_VBI[vbi_index].VbiAttach.dencId=0;

            /* Attach the denc input index to the VBI Device. 
                VBI Index need not be verified as its already trusted */
            g_SHIM_VBI[vbi_index].VbiAttach.inputIndex=SHIM_GetDencInputIndex(vbi_index);

            rv=VBI_CONFIG_IOCTL(g_SHIM_VBI[vbi_index].fd,VBI_ATTACH,&g_SHIM_VBI[vbi_index].VbiAttach);
            if(rv!=0)
            {
                VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"failed VBI_ATTACH Error meesage :%s(errno =%d), denc input index : %d",strerror(errno),errno,g_SHIM_VBI[vbi_index].VbiAttach.inputIndex);
                HdiStatus = NOT_OK;
                break;
            }
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"Attached VBI successfully! vbiIndex[%d] fd[%d], Denc input index : %d", vbi_index, g_SHIM_VBI[vbi_index].fd,g_SHIM_VBI[vbi_index].VbiAttach.inputIndex);

            g_SHIM_VBI[vbi_index].state=VBI_ATTACHED;
        }
        /*TBD confgure the required line depening upon vbi_index
        as of now only  we are using only one vbi device so doing it in generic*/

        if (g_SHIM_VBI[vbi_index].state==VBI_ATTACHED)
        {
            iVBILineIndex=0;
            capsV0 = (VbiCapsV0 *)(g_SHIM_VBI[vbi_index].capsEX.capability);

            if (SD == port)
            {
                /* g_currentResolution is defined for all projects. Aspectratio refactoring needs to be defined for all projects.
                   Never Undefine WSS/CGMS support in swconfig.cfg */
#ifdef  SHIM_CC_INSERTION_ON_VBI

                if((g_currentResolution[port] == DISP_720X480I_60Hz) && 
					(capsV0->modulations & VBI_MODULATION_EIA608))
                {
                    lineConfig[iVBILineIndex].line = 21;
                    lineConfig[iVBILineIndex].modulation=VBI_MODULATION_EIA608;

                    iVBILineIndex++;
                    
                    lineConfig[iVBILineIndex].line = 284;
                    lineConfig[iVBILineIndex].modulation=VBI_MODULATION_EIA608;

                    iVBILineIndex++;
                }
                else
                {
                    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"Modulation for inserting Closed caption is not supported for resolution : %d",g_currentResolution[port]);
                }
#else

                /*We use vbi0 for TTX*/
                if((g_currentResolution[port] == DISP_720X576I_50Hz) && (capsV0->modulations & VBI_MODULATION_EN300706))
                {
                    line=FIRST_TTX_ODD_LINE;
                    for(iVBILineIndex=0;iVBILineIndex<NO_TTX_LINES;iVBILineIndex++)
                    {
                        if(line > LAST_TTX_ODD_LINE && line<FIRST_TTX_EVEN_LINE)
                        {
                            line=FIRST_TTX_EVEN_LINE;
                        }
                        
                        lineConfig[iVBILineIndex].line=line;
                        /*  printf("line  %d ",line);  */
                        lineConfig[iVBILineIndex].modulation=VBI_MODULATION_EN300706;/*TTX modulation std*/
                        line++;
                    }
                }
                else
                {
                    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"Modulation for inserting teletext is not supported for resolution : %d",g_currentResolution[port]);
                }
#endif  /* #ifdef  SHIM_CC_INSERTION_ON_VBI */
            } /* if (SD == port) */
        
#if defined(SHIM_CONFIG_WSS_SUPPORT)||defined(SHIM_CONFIG_CGMS_SUPPORT)
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"Port : %d, Resolution : %d",port,g_currentResolution[port]);
            vbisignalling = &gVBISignalingDataForAllResolutions[g_currentResolution[port]- 1];
            
            if ((vbisignalling->modulation != VBI_MODULATION_INVALID)  &&  
                (vbisignalling->modulation & capsV0->modulations ))
            {

                VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"VBI Modulation  %#x is applied on line# %d  %d",vbisignalling->modulation,vbisignalling->line_nb[0],vbisignalling->line_nb[1]);
                
                
                lineConfig[iVBILineIndex].line = vbisignalling->line_nb[0];
                
                lineConfig[iVBILineIndex].modulation=vbisignalling->modulation;/*WSS and CGMS Modulation std */
                iVBILineIndex++;
                
                if (vbisignalling->nb_lines > 1)
                {
                   VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"VBI Modulation 2nd time   %#x is applied on line# %d  %d",vbisignalling->modulation,vbisignalling->line_nb[0],vbisignalling->line_nb[1]);
        
                    lineConfig[iVBILineIndex].line = vbisignalling->line_nb[1];
                    lineConfig[iVBILineIndex].modulation=vbisignalling->modulation;/*WSS and CGMS Modulation std */
                    iVBILineIndex++;
                }
            }
            else
            {
                VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"Modulation for inserting WSS/CGMS is not supported, Caps : %#x, Required Modulation : %#x",
                        capsV0->modulations,vbisignalling->modulation);
            }
#endif
            if (iVBILineIndex == 0)
            {
                VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"There are no interested lines on VBI. So VBI remains unconfigured");
                break;
            }
            vbiConfig.numLines = iVBILineIndex;
            vbiConfig.lines=lineConfig;
            
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"Configuring VBI[%d] for %d number of lines",vbi_index,iVBILineIndex);
            
            rv=VBI_CONFIG_IOCTL(g_SHIM_VBI[vbi_index].fd,VBI_CONFIGURE_LINES,&vbiConfig);
            if(rv != 0)
            {
                VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"VBI_CONFIGURE_LINES failed with errno %d for VBI index : %d",
                                            errno,vbi_index);
                HdiStatus = NOT_OK;
                break;
            }
           
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"VBI Configure lines successfully done for VBI index : %d", vbi_index);
            g_SHIM_VBI[vbi_index].state=VBI_CONFIGURED;

            if (SD == port)
            {
                rv=VBI_CONFIG_IOCTL(g_SHIM_VBI[vbi_index].fd,VBI_SUBSCRIBE_EVENTS,VBI_EVENT_DATA_CONSUMED);
                if(rv!=0)
                {
                    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"VBI_SUBSCRIBE_EVENTS failed: Error MSG:%s (error= %d)",strerror(errno),errno);
                    HdiStatus = NOT_OK;
                    break;
                }
            } /* if (SD == port) */
        }
    }while(FALSE);

    if (os_err == OS_NO_ERR)
    {
        OSSemPost(g_SHIM_VBI[vbi_index].vbi_op_Sem);
    }

    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}


#ifdef SHIM_CC_INSERTION_ON_VBI


#ifdef SHIM_DUMP_CC_DATA_FILE


static void shim_dump_cc_queue_to_file(uint8_t *field, uint8_t *cc1, uint8_t *cc2, uint8_t cc_count)
{
    char buff[200];
    uint32_t i = 0;
    static FILE *f_read1 = NULL, *f_read2 = NULL; 

    if (f_read1 == NULL)
    {
        f_read1 = fopen ("cc_read1.txt","wb");
        f_read2 = fopen ("cc_read2.txt","wb");
    }
    
                    
    for (i=0;i<cc_count;i++)
    {
        if (field[i] == SHIM_NTSC_FIELD1_CAPTIONS)
        {
            sprintf(buff,"%02x %02x\n",cc1[i],cc2[i]);
            fwrite(buff,strlen(buff),1,f_read1);
        }
        else if (field[i] == SHIM_NTSC_FIELD2_CAPTIONS)
        {
            sprintf(buff,"%02x %02x\n",cc1[i],cc2[i]);
            fwrite(buff,strlen(buff),1,f_read2);
        }
    }

    fflush(f_read1);

}

static void shim_dump_cc_insertion_to_file (VbiLineData *cc_line_data, uint8_t num_lines)
{
    static FILE *finsert1 = NULL,*fchar = NULL; 
    static FILE *finsert2 = NULL;
    char buff[200];
    uint32_t i=0;
    
    if (finsert1 == NULL)
    {
        finsert1 = fopen ("cc_insert1.txt","wb");
        finsert2 = fopen ("cc_insert2.txt","wb");
        fchar = fopen ("cc_char.txt","wb");
    }
    
    for (i=0;i<num_lines;i++)
    {
        if (cc_line_data[i].line ==  21)
        {
            sprintf(buff,"%02x %02x\n",cc_line_data[i].data[0],cc_line_data[i].data[1]);
            fwrite(buff,strlen(buff),1,finsert1);
            if (isprint(cc_line_data[i].data[0] & 0x7F))
            {
                sprintf(buff,"%c%c",cc_line_data[i].data[0] & 0x7F,cc_line_data[i].data[1] & 0x7F);
                printf("%s",buff);
                fwrite(buff,strlen(buff),1,fchar);
                
            }
            else
            {
               if ((cc_line_data[i].data[0] != 0x80) && (cc_line_data[i].data[1] != 0x80))
                {
                    printf("\n");
                    fwrite("\n",1,1,fchar);
                    fflush(fchar);
                    fflush(finsert1);
                    continue;
                }
            }

        }
        else if (cc_line_data[i].line ==  284)
        {
            sprintf(buff,"%02x %02x\n",cc_line_data[i].data[0],cc_line_data[i].data[1]);
            fwrite(buff,strlen(buff),1,finsert2);
        }
    }
}

#endif



void *shim_get_cc_buffer_handle(void)
{
    return cc_insertion.buffer_handle;
}

shim_circular_queue *shim_get_cc_queue(void)
{
    return cc_insertion.queue_handle;
}



static void shim_cancel_cc_insertion(SHIM_VBI_INSERTION *cc_insert_param)
{
    struct pollfd pollfds[SHIM_MAX_NUM_VBI_POLL_FDS];   /* At the max only 2 FD's will be required */
    int32_t poll_rval =0;
    shim_cc_data *cc_data; /* Shall point to the read data .... need not allocate memory */

    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_INTERNAL_ENTRY," ");

    pollfds[SHIM_CC_FIFO_INDEX_FOR_POLL].fd = cc_insertion.queue_handle->read_fd;
    pollfds[SHIM_CC_FIFO_INDEX_FOR_POLL].events = POLLIN;
    
    

    while (TRUE)
    {
        poll_rval = poll(pollfds,1,SHIM_IMMEDIATE_TIMEOUT);

        if (poll_rval >0)
        {
            
            /* Get the CC data from queue */
            cc_data = shim_get_data_from_queue(cc_insert_param->queue_handle);
            if (NULL == cc_data)
            {
                VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"Poll waken up unnecessarily");
                break;
            }
            else
            {
                VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_DEBUG_LOW,"Freeing CC Data");

#ifdef SHIM_DUMP_CC_DATA_FILE
                shim_dump_cc_queue_to_file(cc_data->cc_type, cc_data->cc_data1, cc_data->cc_data2, cc_data->cc_count);
#endif
                shim_free_buffer(cc_insert_param->buffer_handle,cc_data);
            }
        }
        else
        {
            break;
        }
    }

    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_INTERNAL_EXIT," ");
}


static void shim_handle_cc_events(SHIM_VBI_INSERTION *cc_insert_param)
{
    char event_string [1 + SHIM_CC_EVENT_LENGTH] = {0}; /* NULL char initialisation is required */
    uint32_t event_len = 0;

    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_INTERNAL_ENTRY," ");
    
    event_len = read (cc_insert_param->read_fd,event_string,SHIM_CC_EVENT_LENGTH);

    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"CC  event_string read : %s ",event_string);
    if (event_len < SHIM_CC_EVENT_LENGTH)
    {
        VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"CC : Reading from the Fifo Failed");
    }
    else if (strcmp(event_string,SHIM_CC_START_INSERTION) == 0)
    {
        cc_insert_param->enable_insertion  = TRUE;
        VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"CC : Enable Insertion");
    }
    else if (strcmp(event_string,SHIM_CC_STOP_INSERTION) == 0)
    {
        /* CC insertion shall be disabled */
        cc_insert_param->enable_insertion  = FALSE;
        VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"CC : Disable Insertion");

        /* cancel all the outstanding CC data from VBI queue */
        shim_cancel_cc_insertion(cc_insert_param);

        /* Send a ERASE DISPLAY MEMORY and END OF CAPTIONS command to the TV, 
            so that the CC display is flushed */
        shim_clear_cc_display();
    }
    else
    {
        VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_LOW,"CC : CLOCK_SYNC_EVENT_VALUE_REACHED");
    }

    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_INTERNAL_EXIT," ");
} /* shim_handle_cc_events () */


static int32_t shim_get_clock_value(ClockValue *clock_value)
{

#ifdef SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING
    if (!SHIM_IsClockSyncPrimed(0)) /* VEDHA: todo change with clockSyncIndex */
    {
        VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"Clock Sync is not primed");
        return -1;
    }
#endif /* SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING */


    /* ClockValue and PTS are type compatible */
    if(H2CAV_GetClockValue(0,(ClockValue *) clock_value) != OK)
    {
        VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR, "Unable to get the PCR value from the clock sync device");
        VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_INTERNAL_EXIT, "Returning -1");
        return -1;
    }

    return 0;
} /* shim_get_clock_value () */

/* Calculates the difference in PTS
    If pts2 < pts1 => rv  = -1
    if *diff is too huge => rv = 1
    if pts2 > pts1 && *diff is less => rv = 0 */



static int32_t shim_calculate_pts_difference(ClockValue  *pts1, ClockValue *pts2, uint32_t *diff)
{
    uint32_t ptsval1 = (pts1->low >> 1) | (pts1->high << 31);
    uint32_t ptsval2 = (pts2->low >> 1) | (pts2->high << 31);

    int32_t rv = 0;

    if (ptsval2 < ptsval1)
    {
        rv = -1;
        *diff = ptsval1 - ptsval2;
    }
    else
    {
        *diff = ptsval2 - ptsval1;
    }

    if (*diff & 0x80000000U)
    {
        
        VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_DEBUG_HIGH,"The PTS differs significantly, *diff = %#x , rv = %d",*diff,rv);
        rv = 1;
    }
    else
    {
        *diff = (*diff << 1) / 90;
        VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_DEBUG_MED,"The PTS difference *diff = %#x , Direction : %d",*diff,rv);
    }

    return rv;
} /* shim_calculate_pts_difference () */

static void shim_subtract_pts(ClockValue  *clock_value, uint32_t subtract_time_in_ms)
{
#ifdef NO_CODE
    uint32_t subtract_value = subtract_time_in_ms * 90;  /* Convert the milliseconds to scale of PTS */
    
    if (clock_value->low > subtract_value)
    {
        clock_value->low -= subtract_value;
    }
    else
    {
        clock_value->low = ((clock_value->low>>1)  |(clock_value->high << 31)) - (subtract_value>>1);
        clock_value->high = clock_value->low >> 31;
        clock_value->low <<=1;
    }
#endif
}

static void shim_handle_cc_data (SHIM_VBI_INSERTION   *cc_insert_param)
{
    shim_cc_data *cc_data; /* Shall point to the read data .... need not allocate memory */
#ifndef SHIM_DISABLE_PTS_BASED_VBI_INSERTION
    struct pollfd pollfds[2];   /* At the max only 2 FD's will be required */
    int32_t poll_rval = 0;
    ClockValue clock_value;
    int32_t rval = 0;
    uint32_t pts_diff = 0;
#endif

#ifdef SHIM_SEND_NULL_CC_BYTES_TILL_THRESHOLD
    uint32_t used_vbi_queue_size = 0;
#endif

    int32_t i=0;
    
    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_INTERNAL_ENTRY," ");
    do
    {
        /* Get the CC data from queue */
        cc_data = shim_get_data_from_queue(cc_insert_param->queue_handle);
        if (NULL == cc_data)
        {
            VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"Poll waken up unnecessarily");
            break;
        }

#ifdef SHIM_DUMP_CC_DATA_FILE
        shim_dump_cc_queue_to_file(cc_data->cc_type, cc_data->cc_data1, cc_data->cc_data2, cc_data->cc_count);
#endif

#ifndef SHIM_DISABLE_VBI_QUEUE_THRESHOLD_HANDLING
        for (i=0;i<cc_data->cc_count;i++)
        {
            if ((cc_data->cc_data1[i] != SHIM_NULL_BYTE_IN_VBI) ||
            (cc_data->cc_data2[i] != SHIM_NULL_BYTE_IN_VBI))
            {
                break;
            }
        }
        
        if (i == cc_data->cc_count)
        {
            /* All the CC data available now are NULL bytes. */
#ifdef SHIM_SEND_NULL_CC_BYTES_TILL_THRESHOLD
            used_vbi_queue_size = shim_get_queue_usage(cc_insert_param->queue_handle);
            
            /* Drop the null bytes if the queue has enough pending data */
            if (used_vbi_queue_size > (SHIM_SEND_NULL_CC_BYTES_TILL_THRESHOLD * SHIM_MAX_NB_CC_BUFFERS / 100))
            {
                VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_DEBUG_LOW,"Removing NULL bytes, used_vbi_queue_size:%d > threshold : %d of Alloted CC buffers %d",
                                                        used_vbi_queue_size,SHIM_SEND_NULL_CC_BYTES_TILL_THRESHOLD,SHIM_MAX_NB_CC_BUFFERS);
                break;
            }
#else
            /* Drop all the Null bytes */
            break;
#endif
        }
#endif  /* SHIM_DISABLE_VBI_QUEUE_THRESHOLD_HANDLING */
        


#ifndef SHIM_DISABLE_PTS_BASED_VBI_INSERTION
        /* Get the Current Clock value */
        if (shim_get_clock_value(&clock_value) == -1)
        {
            VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"Received clock value is not correct, so discarding the CC data");
            /* If the clock value is not correct, then discard the CC data */
            break;
        }

        /* Calculate the time difference between CC data PTS and Clock */
        rval = shim_calculate_pts_difference(&clock_value,&cc_data->pts,&pts_diff);
        if ((rval == 1) ||
           ((rval == -1) && pts_diff > SHIM_CC_DISPLAY_THRESHOLD_PERIOD))
        {
            VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_DEBUG_MED,"PTS difference is too huge or PTS has already expired, rv = %d, diff = %u",rval,pts_diff);
            /* Don't discard the user data now */
            /* break;  */
        }
        else if (pts_diff > SHIM_CC_DISPLAY_THRESHOLD_PERIOD)
        {
            /* Set the clock and wait for clock primed event */

            VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_DEBUG_MED,"PTS difference > SHIM_CC_DISPLAY_THRESHOLD_PERIOD : %d",pts_diff);

            if (ClockSyncSubscribeEvents(DEC_0,CLOCK_SYNC_EVENT_VALUE_REACHED) != OK)
            {
                VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"Unable to subscribe to CLOCK_SYNC_EVENT_VALUE_REACHED");
                break;
            }

            shim_subtract_pts(&clock_value,SHIM_CC_DISPLAY_THRESHOLD_PERIOD);

            if (SHIM_SetClockSyncSetValue(DEC_0,&clock_value) != OK)
            {
                VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"Unable to set  to CLOCK_SYNC_SET_EVENT_VALUE errno: %d",errno);
                break;
            }
            pollfds[0].fd = cc_insertion.read_fd;
            pollfds[0].events = POLLIN;

            poll_rval = poll(pollfds,1,SHIM_POLL_INFINITE_TIMEOUT);
            if (poll_rval > 0)
            {
                /* Process the CC events */
                shim_handle_cc_events(&cc_insertion);
            }
        }
        else
        {
            VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_DEBUG_MED,"PTS difference < SHIM_CC_DISPLAY_THRESHOLD_PERIOD : %d",pts_diff);
        }

#endif  /* SHIM_DISABLE_PTS_BASED_VBI_INSERTION */

        /* If CC Insertion is enabled , then insert CC, else discard */
        if (cc_insertion.enable_insertion == TRUE)
        {
            VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_DEBUG_MED,"Inserting CC Data");
            shim_insert_cc_data(cc_data,FALSE);
        }
    }while (0);

    if (cc_data != NULL)
    {
        VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_DEBUG_LOW,"Freeing CC Data");
        shim_free_buffer(cc_insert_param->buffer_handle,cc_data);
    }

    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_INTERNAL_EXIT," ");
    return;
}/* shim_handle_cc_data () */


static int32_t shim_clear_cc_display(void)
{

    int32_t retval = 0;
    /* Send the EDM (0x942c) , NULL (0x8080), NULL (0x8080), EOC (0x942f) to clear the CC display on VBI */
    shim_cc_data  cc_data = {{0},8,{0,0,0},
                            {0x00,0x01,0x00,0x01,0x00,0x01,0x00,0x01},
                            {0x94,0x94,0x80,0x80,0x80,0x80,0x94,0x94},
                            {0x2c,0x2c,0x80,0x80,0x80,0x80,0x2f,0x2f}
                            };
    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_INTERNAL_ENTRY," ");
    
    /* Insert the above message */
    retval = shim_insert_cc_data(&cc_data, TRUE);

    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_INTERNAL_EXIT,"retval = %d ",retval);
    return retval;
}



static int32_t shim_get_cc_data_for_pairing(uint8_t required_cc_field, uint8_t cc_byte[2])
{
    int32_t  retval = -1;
    int32_t retval_internal = 0;
    shim_cc_data *cc_data;
    uint32_t idx = 0;
    bool found = false;

#ifndef SHIM_DISABLE_PTS_BASED_VBI_INSERTION
    ClockValue clock_value;
    uint32_t pts_diff = 0;
#endif

    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_INTERNAL_ENTRY," ");
    do
    {
        /* Get the CC data from queue */
        cc_data = shim_get_data_from_queue(shim_get_cc_queue());
        if (NULL == cc_data)
        {
            break;
        }
    
#ifndef SHIM_DISABLE_PTS_BASED_VBI_INSERTION
        /* Get the Current Clock value */
        if (shim_get_clock_value(&clock_value) == -1)
        {
            VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"Received clock value is not correct, so discarding the CC data");
            /* If the clock value is not correct, then discard the CC data */
            break;
        }

        /* Calculate the time difference between CC data PTS and Clock */
        retval_internal = shim_calculate_pts_difference(&clock_value,&cc_data->pts,&pts_diff);

        /* Process the CC data unless the PTS difference is large */
        if (!((retval_internal == 0) && (pts_diff > SHIM_CC_DISPLAY_THRESHOLD_PERIOD)))
#endif
        {
            VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_DEBUG_LOW,"ready for display.... ");

            for (idx = 0;idx< cc_data->cc_count;idx++)
            {

                /*   Once the required field is available, remove it from cc_data and give it for insertion.
                       The left over data shall be added to the front of the VBI queue */
                if (found == true)
                {
                    cc_data->cc_type[idx-1]  = cc_data->cc_type[idx]; 
                    cc_data->cc_data1[idx-1] = cc_data->cc_data1[idx];
                    cc_data->cc_data2[idx-1] = cc_data->cc_data2[idx];
                }
                /* Check if the required field is available in the next user data */
                else if (cc_data->cc_type[idx] ==  (required_cc_field >>1))
                {
                     cc_byte[0] = cc_data->cc_data1[idx];
                     cc_byte[1] = cc_data->cc_data2[idx];
                     found = true;
                }
                
            }
            if (found == true)
            {
                cc_data->cc_count--;
                retval = 0;
            }
        }

        /* after extracting the required CC field, if data is still available in the cc_data, then it shall be added to front of the queue .
        Otherwise the cc_data shall be freed */

        if (cc_data->cc_count > 0)
        {
            shim_add_data_to_queue_front(shim_get_cc_queue(), cc_data);
        }
        else
        {
            shim_free_buffer(shim_get_cc_buffer_handle(),cc_data);
        }

    }while(0);

    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_INTERNAL_EXIT,"retval = %d ",retval);
    return retval;
}



static int32_t shim_insert_cc_data(shim_cc_data *cc_data, bool process_null_bytes)
{
    uint8_t vbi_op_err;
    int32_t retval = 0;
    int32_t vbi_index = -1;
    struct pollfd pollfds[2];   /* At the max only 2 FD's will be required */
    int32_t poll_rval =0;
    int events=0;
    uint32_t i=0;
    uint8_t cc_bytes[4];
    uint8_t num_lines = 0;
    uint8_t skipped_bytes = 0;
    VbiLineData cc_line_data[2] ={ 
                                 {.line= 21, .data = &cc_bytes[0]},
                                 {.line= 284, .data = &cc_bytes[2]}
                                };
    VbiFrameData cc_frame_data = {.numLines = 2, .lines = &cc_line_data[0]};
    uint8_t required_cc_field = SHIM_LINE_21 | SHIM_LINE_284;
    uint8_t  cc_consumed[SHIM_MAX_POSSIBLE_CC_LENGTH_PER_USERDATA] = {0};
    bool sem_acquired = false;
    uint32_t byte_offset = 0;

#ifdef  SHIM_ENABLE_VBI_INSERTION_TIME_CALCULATION
    ULONG ulSecs1, ulNSecs1,time1;
    ULONG ulSecs2, ulNSecs2,time2;
#endif

#ifndef SHIM_ALLOW_INVALID_CC_CONTROL_WORDS
    uint8_t first_byte = 0;
    uint8_t second_byte = 0;
#endif


    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_INTERNAL_ENTRY,"Inserting CC data , PTS : %#x%x ",cc_data->pts.high,cc_data->pts.low);
    vbi_index = SHIM_GetVBIIndexByBlender(SHIM_SD_BLENDER);
    if (vbi_index == -1)
    {
        VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"Invalid VBI Index for SD port, Discarding CC insertion");
        return -1;
    }

    /*
    1. Insert CC Data if its out of standby
    2. Wait for Insert complete
    3. Return 
    */
    
    do
    {

#ifdef  SHIM_ENABLE_VBI_INSERTION_TIME_CALCULATION
        OS_GetClockTime(&ulSecs1, &ulNSecs1);
        time1 = (ulSecs1 * 1000) + (ulNSecs1/1000000);
#endif
        skipped_bytes = 0;
        num_lines = 0;
        required_cc_field = SHIM_LINE_21 | SHIM_LINE_284;

        OSSemPend(g_SHIM_VBI[vbi_index].vbi_op_Sem,OS_NO_TIMEOUT,&vbi_op_err);
        if (vbi_op_err != OS_NO_ERR)
        {
            VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"SemPend failed, err : %#x",vbi_op_err);
            return -1;
        }
        sem_acquired = true;
        
        if ( (g_SHIM_VBI[vbi_index].fd != -1 ) && (FALSE == g_SHIM_VBI[vbi_index].bIsStandby))
        {


            /* Identify the CC field 1 and CC Field 2 pairs that can be inserted in one go ... 
                 If a pair could not be completely found then look for the missing field in the next available user data (if available)

                 In any case, send out the C fields available. The unavailable CC fields shall be made as NULL byte (0x80) 

                Ex: Its possible that an userdata shall have Field1-a, field2, Field1-b bytes. In such case we make a pair with Field1-a and Field2.

                Then we look for a making a pair for Field1-b by searching the next userdata available in the VBI queue.

                If we could get a Field2, then we remove it from the next userdata and insert it now (assuming the PTS doesn't differ much)
                and the leftover userdata will be added back to the VBI queue at the read end (front)

                 */
            cc_bytes[0] = cc_bytes[1] = cc_bytes[2] = cc_bytes[3] = 0x80;
            
            for (i=0;i<cc_data->cc_count;i++)
            {
                if (cc_consumed[i] == TRUE)
                {
                    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_DEBUG_LOW,"Data consumed ....  idx: %d , required_cc_field: %x",i,required_cc_field);
                    continue;
                }
           
                if ( (cc_data->cc_type[i] == SHIM_NTSC_FIELD1_CAPTIONS) && (required_cc_field & SHIM_LINE_21)) 
                {
                    cc_bytes[0] = cc_data->cc_data1[i];
                    cc_bytes[1] = cc_data->cc_data2[i];
                    required_cc_field &= (~SHIM_LINE_21);
                    byte_offset = 2;
                }
                else if ( (required_cc_field & SHIM_LINE_284)  &&  (cc_data->cc_type[i] == SHIM_NTSC_FIELD2_CAPTIONS) )// &&)
                {
                     cc_bytes[2] = cc_data->cc_data1[i];
                     cc_bytes[3] = cc_data->cc_data2[i];
                     required_cc_field &= (~SHIM_LINE_284);
                     byte_offset = 0;
                }
                else
                {
                    skipped_bytes ++;
                    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_DEBUG_LOW,"Data skipped ....  skipped_bytes: %x",skipped_bytes);
                    continue;
                }
        
                num_lines++;
                cc_consumed[i] = TRUE;
            }

            if (num_lines == 0)
            {
                VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"No CC data for insertion , this time");
                break;
            }
            
#ifndef SHIM_ALLOW_INVALID_CC_CONTROL_WORDS
            /* The Field1 Shall not have any value whose LSB 7 bits are with 0x00 to 0x0F.  
             These values can confuse the TV which interprets the CC */

            first_byte = cc_bytes[0] & 0x7f;
            second_byte = cc_bytes[1] & 0x7f;

            if (((first_byte  <= 0xf) &&( first_byte >= 0x01) )||
            ((second_byte <=0xf) && (second_byte >= 0x1 )))
            {
                break;
            }
#endif

            /* The below case will be hit when we failed to make a pair of CC fields.

            In which case we attempt to find a possible pair from the next userdata available in queue. */

            if (num_lines < 2)
            {
                if (shim_get_cc_data_for_pairing(required_cc_field,&cc_bytes[byte_offset]) == 0)
                {
                    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_DEBUG_LOW,"Got a CC data to complete the pair, read field  : %d",required_cc_field);
#ifdef SHIM_DUMP_CC_DATA_FILE
                    {
                        uint8_t cc_type = required_cc_field>>1;
                        shim_dump_cc_queue_to_file(&cc_type,&cc_bytes[byte_offset],&cc_bytes[byte_offset +1],1);
                    }
#endif  
                }

            }

#ifndef SHIM_DISABLE_VBI_QUEUE_THRESHOLD_HANDLING

            /* NULL bytes are inserted to fill the bandwidth, so if both the CC fields are NULL we shall stop inserting them */

            if (process_null_bytes == FALSE)
            {
                for (i=0;i<4 ;i++)
                {
                    if (cc_bytes[i] != SHIM_NULL_BYTE_IN_VBI)
                    {
                        break;
                    }
                }

                if (i == 4)
                {
                    /* All the data is NULL bytes */
                    break;
                }
            }
#endif

            num_lines = 2;  /* Irrespective of the num of data bytes available send 2 lines */
            
            cc_frame_data.numLines = num_lines;

            VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_DEBUG_LOW," VBI_INSERT_FRAME called Numlines : %d , Line : %d data :  %x %x    Line : %d  %x %x ",
                cc_frame_data.numLines,cc_frame_data.lines[0].line,cc_bytes[0],cc_bytes[1], cc_frame_data.lines[1].line,cc_bytes[2],cc_bytes[3]);

                
     
#ifdef SHIM_DUMP_CC_DATA_FILE
            shim_dump_cc_insertion_to_file(cc_line_data, num_lines);
#endif /* #ifdef SHIM_DUMP_CC_DATA_FILE */


            retval= VBI_TTX_IOCTL(g_SHIM_VBI[vbi_index].fd,VBI_INSERT_FRAME,&cc_frame_data);
            if(retval < 0)
            {
                VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR," VBI_INSERT_FRAME failed for frame errno %d, fd : %d",errno,g_SHIM_VBI[vbi_index].fd);
                break;
            }
        }
        else
        {
            VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_WARNING,"VBI fd : %d , g_SHIM_VBI[vbi_index].bIsStandby : %#x",g_SHIM_VBI[vbi_index].fd,g_SHIM_VBI[vbi_index].bIsStandby);
            break;
        }

        sem_acquired = false;
        OSSemPost(g_SHIM_VBI[vbi_index].vbi_op_Sem);
        

        
            
        /*poll to check whether frame has been consumed*/
        /*poll for data consumed*/
        pollfds[0].fd = g_SHIM_VBI[vbi_index].fd;
        pollfds[0].events = POLLPRI;
        pollfds[0].revents = 0;

        poll_rval = poll(pollfds, SHIM_NB_VBI_POLL_FDS, -1); /* poll for events */
        if((poll_rval > 0) && ((pollfds[0].revents & POLLPRI)!=0))
        {
            events=0;

            OSSemPend(g_SHIM_VBI[vbi_index].vbi_op_Sem,OS_NO_TIMEOUT,&vbi_op_err);
            
            if (vbi_op_err != OS_NO_ERR)
            {
                VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"SemPend failed, err : %#x",vbi_op_err);
                return -1;
            }
            sem_acquired = true;

            if ( (g_SHIM_VBI[vbi_index].fd != -1 ) && (FALSE == g_SHIM_VBI[vbi_index].bIsStandby))
            {
                if(VBI_TTX_IOCTL(g_SHIM_VBI[vbi_index].fd,VBI_GET_EVENTS,&events)==0)
                {
                    if(events & VBI_EVENT_DATA_CONSUMED)
                    {
                        VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_DEBUG_HIGH," VBI_EVENT_DATA_CONSUMED for CC");
                        /*reinitalilize the frame data*/
                    }
                    else
                    {
                        VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"VBI_EVENT_DATA_CONSUMED not received");
                        break;
                        /* REVISIT to handle the error condition */
                    }
                }
                else
                {
                    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"VBI_GET_EVENTS failed with errno %d",errno);
                    break;
                    /* REVISIT to handle the error condition */
                }
            }
            sem_acquired = false;
            OSSemPost(g_SHIM_VBI[vbi_index].vbi_op_Sem);
        }
        else
        {
            VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"FAILED POLL for VBI_EVENT_DATA_CONSUMED");
            /* REVISIT to handle the error condition */
            break;
        }
   

#ifdef  SHIM_ENABLE_VBI_INSERTION_TIME_CALCULATION

        /* The below log shall check for excess insertion time */
        OS_GetClockTime(&ulSecs2, &ulNSecs2);
        time2 = (ulSecs2 * 1000) + (ulNSecs2/1000000);

        if ((time2-time1) > 40 )
        {
            VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"Excessive insertion time .... time1 : %u time2: %u  diff = %d",time1,time2, time2-time1);      
        }
#endif

    }while (skipped_bytes);

    if (sem_acquired == true)
    {
        OSSemPost(g_SHIM_VBI[vbi_index].vbi_op_Sem);
    }
    

    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_INTERNAL_EXIT," ");
    return 0;
}

/******************************************************************************
 * Function    :  VBIinsertionTask
 * Description :  This routine is VBI task entry function, handles the respective events and insert the VBI data appropriately
 * Inputs      :  pData   -> pointer to Task specific input data
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/


void VBIinsertionTask(void *pdata)
{

    struct pollfd pollfds[SHIM_MAX_NUM_VBI_POLL_FDS];   /* At the max only 2 FD's will be required */
    int32_t poll_rval =0;
    do
    {
        cc_insertion.buffer_handle = create_fixed_size_buffers (SHIM_MAX_NB_CC_BUFFERS + 1,
                                                                    sizeof (shim_cc_data));

        if (NULL == cc_insertion.buffer_handle)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"Buffer creation failed");
            break;
        }

        
        cc_insertion.queue_handle = shim_create_circular_queue (SHIM_MAX_NB_CC_BUFFERS);
        if (NULL == cc_insertion.queue_handle)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"Queue creation failed");
            break;
        }

        
        if (shim_create_fifo("/fifo/closed_caption",&cc_insertion.read_fd,&cc_insertion.write_fd) < 0)
        {
            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_ERROR,"Fifo creation failed");
            break;
        }

        VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_LOW,"VBI Fifo creation succeeded");

        while (TRUE)
        {

            pollfds[SHIM_CC_FIFO_INDEX_FOR_POLL].fd = cc_insertion.read_fd;
            pollfds[SHIM_CC_FIFO_INDEX_FOR_POLL].events = POLLIN;

            pollfds[SHIM_CC_QUEUE_INDEX_FOR_POLL].fd = cc_insertion.queue_handle->read_fd;
            pollfds[SHIM_CC_QUEUE_INDEX_FOR_POLL].events = POLLIN;

            poll_rval = poll(pollfds,2,SHIM_INFINITE_TIMEOUT);

            while (poll_rval > 0)
            {
                /* Check if there is a CC Enable/Disable request from CORE */
                if (pollfds[SHIM_CC_FIFO_INDEX_FOR_POLL].revents)
                {
                    shim_handle_cc_events(&cc_insertion);
                    pollfds[SHIM_CC_FIFO_INDEX_FOR_POLL].revents = 0;
                    poll_rval --;
                }
                else if  (pollfds[SHIM_CC_QUEUE_INDEX_FOR_POLL].revents)   /* Check if there is a CC data available */
                {
                    shim_handle_cc_data(&cc_insertion);
                    pollfds[SHIM_CC_QUEUE_INDEX_FOR_POLL].revents = 0;
                    poll_rval --;
                }

            }
        } /* while (TRUE) */
    }while(0);
    /*

    1. Create the buffers and queues
    2. poll for VBI complete or CC -Queue
    3. if VBI Complete -- Read the next data from queue. calculate the PTS diff, wait for clock expired event. and insert the frame. Wait for VBI Complete Event
    4. if CC VBI insertion Enabled - Poll on queue,  Read the data from queue. calculate the PTS diff, wait for clock expired event. and insert the frame. Wait for VBI Complete Event
    5. if CC VBI Insertion Disabled - Reset the queue
    */
}


#elif defined SHIM_TELETEXT_INSERTION_ON_VBI
/******************************************************************************
 * Function    :  VBIinsertionTask
 * Description :  This routine is VBI task entry function, handles the respective events and insert the VBI data appropriately
 * Inputs      :  pData   -> pointer to Task specific input data
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

void VBIinsertionTask(void *pdata)
{
    int slot_number=0;
    struct pollfd pollfds[NUM_OF_VBI_FDS];
    UBYTE vbi_op_err,vbi_err;
    int retv=0;
    /* REVISIT for the finame MACROS MSRAM */
    char *filename="/fifo/vbidata";
    char *filename1="/fifo/vbidata1";
    char buf[5];
    int events=0;
    int32_t vbi_index = -1;
#ifdef SHIM_VBI_INSERTION_TIME
    ULONG prevTime = 0,CurTime = 0, vbiprevTime = 0,vbiCurTime = 0,prevTimeNsec = 0,CurTimeNsec = 0, vbiprevTimeNSec = 0,vbiCurTimeNSec = 0;
#endif

    VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_INTERNAL_ENTRY,"");
    vbi_index = SHIM_GetVBIIndexByBlender(SHIM_SD_BLENDER);
    if (vbi_index == -1)
    {
        VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"Invalid VBI Index, So skiping Teletext insertion");
        return;
    }
    do
    {

        retv = mkfifo((char *)filename, S_IRWXU);
        if(retv<0)
        {
            VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"mkfifo failed return val= %d Error MSG :%s (error no = %d)",retv,strerror(errno),errno);
            break;
        }
        /* REVISIT Look for Non Blocking option MSRAM*/
        VbiReadFifoFd= open((char*)filename, O_NONBLOCK|O_RDONLY);
        VbiWriteFifoFd= open((char*)filename, O_WRONLY);
        unlink((char*)filename);

        retv= fcntl(VbiReadFifoFd,F_SETFL,0);
        if(retv<0)
        {
            VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"fcntl failed  return val=%d Error MSG :%s (error no = %d)",retv,strerror(errno),errno);
            break;
        }

        retv = mkfifo((char *)filename1, S_IRWXU);
        if(retv<0)
        {
            VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"mkfifo failed  return val=%d Error MSG :%s (error no = %d)",retv,strerror(errno),errno);
            break;
        }

        /* REVISIT Look for Non Blocking option MSRAM*/
        VbiDataReadFifoFd= open((char*)filename1, O_NONBLOCK|O_RDONLY);
        VbiDataWriteFifoFd= open((char*)filename1, O_WRONLY);
        unlink((char*)filename1);

        retv= fcntl(VbiDataReadFifoFd,F_SETFL,0);
        if(retv<0)
        {
            VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"fcntl ret%d errno %d",retv,errno);
            break;
        }

        while(TRUE)
        {
            while(TRUE)
            {
                OSSemPend(vbiSem,OS_NO_TIMEOUT,&vbi_err);
                if(vbi_err!=OS_NO_ERR)
                {
                    VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"OSSemPend vbiSem failed: Error MSG :%s (errno =%d) ",strerror(errno),errno);
                    continue;
                }

                VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_DEBUG_HIGH,"current request %d in the queue %d",current_request,out_standing_insert_requests);
                if(out_standing_insert_requests < 1)
                {
                    VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_DEBUG_HIGH," No Out Standing Insert Requests and So Block for the new requests  ");

                    if(OSSemPost(vbiSem)!=OS_NO_ERR)
                    {
                        VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"OSSemPost vbiSem failed: Error MSG :%s (errno =%d) ",strerror(errno),errno);
                    }
                    break;
                }
                /*read the the first request in the queue*/
                slot_number= current_request;

                vbi_err=OSSemPost(vbiSem);
                if(vbi_err!=OS_NO_ERR)
                {
                    VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"OSSemPost vbiSem failed: Error MSG :%s (errno =%d) ",strerror(errno),errno);
                }
                if(VbiFrames[slot_number].numLines>0)
                {
                    VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_DEBUG_HIGH,"Total number of lines  %d",VbiFrames[slot_number].numLines);

                    OSSemPend(g_SHIM_VBI[vbi_index].vbi_op_Sem,OS_NO_TIMEOUT,&vbi_op_err);
                    if(vbi_op_err !=OS_NO_ERR)
                    {
                        VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"failed to acquire vbi_op_Sem");
                        continue;
                    }
#ifdef SHIM_VBI_INSERTION_TIME       /*Enable this macro in makefile, for calculating VBI insertion time*/
                    OS_GetClockTime(&prevTime,&prevTimeNsec);
                    OS_GetClockTime(&vbiCurTime,&vbiCurTimeNSec);
                    if (vbiprevTime)
                    {
                        VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_DEBUG_HIGH,"Ticks :%d VBI Inserting frame in sec:%lu and msec*10 :%lu from the prev frame \n",OSTimeGet(),(vbiCurTime - vbiprevTime), (vbiCurTimeNSec - vbiprevTimeNSec)/100000);
                    }
                    else
                    {
                        VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_DEBUG_HIGH,"First time VBI frame Insertion in sec:%lu and msec :%lu  \n",vbiCurTime,vbiprevTime);
                    }
#endif
                    if( (g_SHIM_VBI[vbi_index].fd != -1 ) && (FALSE == g_SHIM_VBI[vbi_index].bIsStandby))     /*To handle standby*/
                    {
                        retv= VBI_TTX_IOCTL(g_SHIM_VBI[vbi_index].fd,VBI_INSERT_FRAME,&VbiFrames[slot_number]);
                        if(retv!=0)
                        {
                            VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR," VBI_INSERT_FRAME failed for frame %d errno %d",slot_number,errno);
                            /* REVISIT to handle the error condition */
                            /*exit(0);*/
                        }

                        if(OSSemPost(g_SHIM_VBI[vbi_index].vbi_op_Sem)!=OS_NO_ERR)
                        {
                           VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"failed to post vbi_op_Sem");
                        }

                        if(retv ==0)
                        {
                            /*poll to check whether frame has been consumed*/
                            /*poll for data consumed*/
                           nfds_t                  nfds = 0;

                            pollfds[0].fd       = VbiDummyReadFifoFd;
                            pollfds[0].events   = POLLIN; 
                            pollfds[0].revents = 0;
                            nfds=1;

                            if ( -1 != g_SHIM_VBI[vbi_index].fd )
                            {
                               pollfds[1].fd = g_SHIM_VBI[vbi_index].fd;
                               pollfds[1].events = POLLPRI;
                               pollfds[1].revents = 0;
                               ++nfds;
                            }

                            retv = poll(pollfds, nfds, -1); /* poll for events */
                            if(retv > 0)
                            {
                                if ( (pollfds[0].fd != -1) && ((pollfds[0].revents & POLLIN)!=0)) 
                                {
                                    int read_bytes;
                                    int temp_buffer[4];
                                    int i;

                                    if ( TRUE == g_SHIM_VBI[vbi_index].bIsStandby )
                                    {
                                        field_count = 0;
                                        skip_even   = TRUE;

                                        VBI_DBG(FEATURE_VBI_TTX, LOG_DEBUG_MSG, "VBIinsertionTask: poll waked up for standby");
                                        /*reset the globals*/
                                        OSSemPend(vbiSem,OS_NO_TIMEOUT,&vbi_err);
                                        if(vbi_err!=OS_NO_ERR)
                                        {
                                           VBI_DBG(FEATURE_VBI_TTX, LOG_ERROR, "VBIinsertionTask: OSSemPend vbiSem failed  with err value " , vbi_err);
                                        }

                                        out_standing_insert_requests=0;
                                        current_request=0;
                                        for(i=0;i<MAX_FRAMES;i++)
                                        {         
                                            VbiFrames[i].numLines=0;
                                        }
                                        pollfds[1].fd = -1;  
                                        vbi_err = OSSemPost(vbiSem);
                                        if(vbi_err != OS_NO_ERR)
                                        {
                                            VBI_DBG(FEATURE_VBI_TTX, LOG_ERROR, "PollPesFilter: OSSemPost vbiSem failed  with err value %d ",vbi_err);
                                        }
                                    }

                                    read_bytes=read(pollfds[0].fd, temp_buffer,4);
                                    VBI_DBG(FEATURE_VBI_TTX,LOG_DEBUG_MSG, "Poll awoken for fifo: %d ",read_bytes);                                   

                                    --retv;
                                }
                                
                                if( (retv >0) && (pollfds[1].fd != -1) && ((pollfds[1].revents & POLLPRI)!=0))
                                {
                                    events=0;
                                
                                    OSSemPend(g_SHIM_VBI[vbi_index].vbi_op_Sem,OS_NO_TIMEOUT,&vbi_op_err);
                                    if(vbi_op_err !=OS_NO_ERR)
                                    {
                                        VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"failed to acquire vbi_op_Sem");
                                        continue;
                                    }
                                
                                    /* Check the state of VBI */
                                    if( (g_SHIM_VBI[vbi_index].fd != -1 ) && (FALSE == g_SHIM_VBI[vbi_index].bIsStandby))
                                    {
                                        if(VBI_TTX_IOCTL(g_SHIM_VBI[vbi_index].fd,VBI_GET_EVENTS,&events)==0)
                                        {
                                            if(events & VBI_EVENT_DATA_CONSUMED)
                                            {
                                                VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_DEBUG_HIGH," VBI_EVENT_DATA_CONSUMED");
                                                /*reinitalilize the frame data*/
                                            }
                                            else
                                            {
                                                VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"VBI_EVENT_DATA_CONSUMED not received");
                                                /* REVISIT to handle the error condition */
                                                /* exit(0);*/
                                            }
                                        }
                                        else
                                        {
                                            VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"VBI_GET_EVENTS failed with errno %d",errno);
                                            /* REVISIT to handle the error condition */
                                            /*exit(0);*/
                                        }
                                    }
                                    if(OSSemPost(g_SHIM_VBI[vbi_index].vbi_op_Sem)!=OS_NO_ERR)
                                    {
                                        VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"failed to post vbi_op_Sem");
                                    }
                                }
                            }
                            else
                            {
                                VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"FAILED POLL for VBI_EVENT_DATA_CONSUMED, retv : %d   revents : %#x",retv,pollfds[0].revents);
                                /* REVISIT to handle the error condition */
                                /*exit(0);*/
                            }
                        }
#ifdef SHIM_VBI_INSERTION_TIME      /*Enable this macro in makefile, for calculating VBI insertion time*/
                        OS_GetClockTime(&CurTime,&CurTimeNsec);
                        OS_GetClockTime(&vbiprevTime,&vbiprevTimeNSec);

                        if (CurTime > prevTime)
                        {
                            VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_DEBUG_HIGH,"Ticks :%d VBI Insertion time in sec:%lu and msec*10 :%lu  \n",OSTimeGet(),(CurTime - prevTime), (CurTimeNsec - prevTimeNsec)/100000);
                        }

#endif
                    }
                    else /* if ((g_SHIM_VBI[vbi_index].fd == -1) || (TRUE == g_SHIM_VBI[vbi_index].bIsStandby))
                            If standby is requested in between then the needs to flush the VBI without further insertion */
                    {
                        if( OSSemPost(g_SHIM_VBI[vbi_index].vbi_op_Sem) !=OS_NO_ERR )
                        {
                            VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"failed to post vbi_op_Sem");
                        }
                        
                        OSSemPend(vbiSem,OS_NO_TIMEOUT,&vbi_err);
                        if ( vbi_err== OS_NO_ERR )
                        {
                            out_standing_insert_requests = 0;
                            current_request = 0;
                            VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_DEBUG_HIGH,"STB Standby is in Progress so out_standing_insert_requests made zero ");

#ifndef SHIM_WORKAROUND_SKIP_VBI_INSERTION_ON_VBIFRAME_Q_FULL
                            if(processPesPacketBlock && out_standing_insert_requests<MAX_FRAMES)
                            {
                                /* REVISIT for no of bytes to write Macro  MSRAM*/
                                retv=write(VbiWriteFifoFd,"GO",2);
                                if(retv<0)
                                {
                                    VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_DEBUG_HIGH,"write failed return val= %d Error MSG :%s (error no = %d)",retv,strerror(errno),errno);
                                }
                            }
#endif /* SHIM_WORKAROUND_SKIP_VBI_INSERTION_ON_VBIFRAME_Q_FULL */
                            if ( OSSemPost(vbiSem) !=OS_NO_ERR )
                            {
                                VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"OSSemPost vbiSem failed: Error MSG :%s (errno =%d) ",strerror(errno),errno);
                            }
                        }
                        else
                        {
                            VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"OSSemPend vbiSem failed: Error MSG :%s (errno =%d) ",strerror(errno),errno);
                        }
                        break;
                    }
                }
                else
                {
                    VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"Numberof lines in frame %d is %d",slot_number,VbiFrames[slot_number].numLines);
                }

                OSSemPend(vbiSem,OS_NO_TIMEOUT,&vbi_err);
                if(vbi_err!=OS_NO_ERR)
                {
                    VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"OSSemPend vbiSem failed with errno %d ",errno);
                    continue;
                }

                if(out_standing_insert_requests ==0)
                {
                    VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_DEBUG_HIGH," No Out Standing Insert Requests and So Block for the new requests  ");

                    if(OSSemPost(vbiSem)!=OS_NO_ERR)
                    {
                        VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"OSSemPost vbiSem failed: Error MSG :%s (errno =%d) ",strerror(errno),errno);
                    }
                    break;
                }
                /* REVISIT for the following MSRAM*/
                /*remove the  request from the queue and increment the current req */


                current_request++;

                /* Once it has reached the MAX request then start from the begining. */
                if(current_request >= MAX_FRAMES)
                {
                    current_request=0;
                }
                /*decrement outstanding requests */
                out_standing_insert_requests--;

#ifndef SHIM_WORKAROUND_SKIP_VBI_INSERTION_ON_VBIFRAME_Q_FULL

                if(processPesPacketBlock && out_standing_insert_requests<MAX_FRAMES)
                {
                    /* REVISIT for no of bytes to write Macro  MSRAM*/
                    retv=write(VbiWriteFifoFd,"GO",2);
                    if(retv<0)
                    {
                        VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_DEBUG_HIGH,"write failed return val= %d Error MSG :%s (error no = %d)",retv,strerror(errno),errno);

                    }
                }

#endif /* SHIM_WORKAROUND_SKIP_VBI_INSERTION_ON_VBIFRAME_Q_FULL */

                if(OSSemPost(vbiSem)!=OS_NO_ERR)
                {
                    VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"OSSemPost vbiSem failed with errno %d ",errno);
                }

            }

            vbiTaskBlock=TRUE;
            /* revisit for vbiTaskBlock */
            memset(buf,0,5);
            VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_DEBUG_HIGH,"Block for requests");
            /* REVISIT -VBIDataReadFd is non blocking */
            /* REVISIT for no of bytes to read  MSRAM*/
            retv=read(VbiDataReadFifoFd,buf,2);
            if(retv<0)
            {
                VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_ERROR,"read failed return val= %d Error MSG :%s (error no = %d)",retv,strerror(errno),errno);
            }
            else
            {
                VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_DEBUG_HIGH,"Unblocked %s",buf);
            }
            vbiTaskBlock=FALSE;
        }
    }while(FALSE);

    VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_INTERNAL_EXIT,"");
    return;
}
#endif


/******************************************************************************
 * Function:      SHIMOperateVBI()
 * Inputs:         mode
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API sets closes vbi on standby and reopens and attaches on normal mode
 ******************************************************************************/

HDI_STATUS SHIMOperateVBI(OPERATING_MODES  mode)
{
    HDI_STATUS retval=OK;
    int vbi_index = 0;
    VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"mode :%d",mode);

    do
    {
        if(mode == STANDBY_MODE)
        {
           /*
            * If standby is requested in between then the needs to flush the VBI without further insertion,
            * so setting the standby as TRUE, this will be used in the VBI insertion task
            */

            for  (vbi_index = 0;vbi_index < MAX_NO_VBI_DEVICES;vbi_index++)
            {
                g_SHIM_VBI[vbi_index].bIsStandby = TRUE;
                retval = SHIM_CloseVBIDevice(vbi_index);
                if(retval !=OK)
                {
                    VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_ERROR ,"  SHIM_CloseVBIDevice [%d]  failed retval= %d ",vbi_index, retval);
                    break;
                }
                else
                {
                    g_SHIM_VBI[vbi_index].fd = -1;
                    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"SHIM_CloseVBIDevice success");
                }
            }
        }
        else
        {
            retval = SHIM_ConfigureVBIDevices();
            if(retval !=OK)
            {
                VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_ERROR ,"SHIM_ConfigureVBIDevices [%d]  failed retval= %d ",vbi_index, retval);
                break;
            }

            /*
            * If standby is requested in between then the needs to flush the VBI without further insertion,
            * When entering standby this is set as false as default.
            */
            g_SHIM_VBI[vbi_index].bIsStandby = FALSE;
        }
    }while(0);

    VBI_DBG(FEATURE_VBI_REST_ALL ,SHIM_LOG_INTERNAL_EXIT,"Returned value HdiStatus=%u",retval);

    return retval;
}


HDI_STATUS SHIMControlVBIDevice(int vbi_index,AV_PORT port)
{
    HDI_STATUS retval=OK;
    HDI_STATUS HdiStatus= OK;
#if defined(SHIM_CONFIG_CGMS_SUPPORT) || defined(SHIM_CONFIG_WSS_SUPPORT)
    SHIM_VBI_Signalling *vbisignalling;
    uint8_t      vbi_line_data[3]; /* Max size needed for IEC61880 */
    UBYTE       os_err = OS_NO_ERR;
#endif
    VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"vbi_index :%d, fd : %d",vbi_index,g_SHIM_VBI[vbi_index].fd);

    do
    {
        /*Inserting the CGMS and WSS data*/
        if(g_SHIM_VBI[vbi_index].fd != -1)
        {
            do
            {
                if(g_SHIM_VBI[vbi_index].state != VBI_CONFIGURED)
                {
                    VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"VBI device is not configured VBI Index:%d",vbi_index);
                    HdiStatus = OK;
                    break;
                }
                
#if defined(SHIM_CONFIG_WSS_SUPPORT)||defined(SHIM_CONFIG_CGMS_SUPPORT)

                vbisignalling = &gVBISignalingDataForAllResolutions[g_currentResolution[port] - 1];
                if (vbisignalling->modulation !=VBI_MODULATION_INVALID)
                {
                    if (( INVALID_CGMS_DATA !=g_WSS_CGMS_Data[vbi_index].cgms_control)  ||  
                        (INVALID_WSS_DATA != g_WSS_CGMS_Data[vbi_index].wss_control  ))
                    {
                        VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"Inserting CGMS : %#x WSS %#x", g_WSS_CGMS_Data[vbi_index].cgms_control,g_WSS_CGMS_Data[vbi_index].wss_control );
                        vbisignalling ->vbi_calc_fn(g_WSS_CGMS_Data[vbi_index].cgms_control,
                                                    g_WSS_CGMS_Data[vbi_index].wss_control,vbi_line_data);

                        /*this is to serialize vbi ops between this task and vosetopmode*/
                        OSSemPend(g_SHIM_VBI[vbi_index].vbi_op_Sem,OS_NO_TIMEOUT,&os_err);
                        if(os_err !=OS_NO_ERR)
                        {
                            VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_ERROR," failed to acquire vbi_op_Sem");
                            break;
                        }
                        
                        HdiStatus = SHIM_InsertVBISignalingData(g_SHIM_VBI[vbi_index].fd,vbisignalling->modulation,
                                                                vbisignalling ->nb_lines,
                                                                vbisignalling ->line_nb,vbi_line_data);
                        if (HdiStatus != OK)
                        {
                            VBI_DBG(FEATURE_VBI_CGMS,SHIM_LOG_ERROR,"SHIM_InsertVBISignalingData failed");
                        }

                        OSSemPost(g_SHIM_VBI[vbi_index].vbi_op_Sem);
                    }
                }
                else
                {
                    /* non supported resolution for applying the CGMS/WSS Data */
                }
#endif
            }while(FALSE);

            VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
            return HdiStatus;
        }
        else
        {
            VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_DEBUG_HIGH,"  VBI device[%d] is not opened yet   ",vbi_index);
        }
    }while(0);

    VBI_DBG(FEATURE_VBI_REST_ALL ,SHIM_LOG_INTERNAL_EXIT,"Returned value HdiStatus=%u",retval);

    return retval;
} /* SHIMControlVBIDevice () */



/* Mapping all core supported resolutions*/
/******************************************************************************
 * Function    :  SHIM_SaveCurrentResolution
 * Description :
 * Inputs      :  pResolution -> pointer to the structure contains resolution information like Horizontal and vertical pixels,scan rate.
 *                scan_mode  -> video scan mode (interlaced or progressive)
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

void SHIM_SaveCurrentResolution(AV_PORT port, SHIM_DISPLAY_RESOLUTION disp_resolution)
{
    VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"For disp_resolution :%d",disp_resolution);

    g_currentResolution[port] = disp_resolution;
    
    VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"");
    return;
}



HDI_STATUS SHIM_UpdateVBIData(HDI_VBI_DATA *vbi_data_p,int32_t  vbi_index)
{
    HDI_STATUS  rv = OK;

    if (vbi_data_p->vbi_type == HDI_VBI_WSS)
    {
#if defined SHIM_CONFIG_WSS_SUPPORT
        VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"WSS Data : %d",vbi_data_p->control);
        if (g_WSS_CGMS_Data[vbi_index].wss_control != vbi_data_p->control)
        {
            g_WSS_CGMS_Data[vbi_index].wss_control = vbi_data_p->control; /* 0 or 1 */
        }
        else
        {
            rv = NOT_OK;
        }
#else
        VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"SHIM_CONFIG_WSS_SUPPORT is not enabled "); 
#endif
    }
    else if (vbi_data_p->vbi_type == HDI_VBI_CGMS)
    {
#if defined SHIM_CONFIG_CGMS_SUPPORT
        if (vbi_data_p->control)
        {
            VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"CGMS Data : %d",vbi_data_p->vbi_info.cgms_p->cgms);
            if (g_WSS_CGMS_Data[vbi_index].cgms_control != vbi_data_p->vbi_info.cgms_p->cgms)
            {
                g_WSS_CGMS_Data[vbi_index].cgms_control = vbi_data_p->vbi_info.cgms_p->cgms;
            }
            else
            {
                rv = NOT_OK;
            }
        }
        else
        {
            VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"CGMS Turned off");
            if (g_WSS_CGMS_Data[vbi_index].cgms_control != INVALID_CGMS_DATA)
            {
                g_WSS_CGMS_Data[vbi_index].cgms_control = INVALID_CGMS_DATA;
            }
            else
            {
                rv = NOT_OK;
            }
        }
#else
        VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"SHIM_CONFIG_CGMS_SUPPORT is not enabled "); 
#endif /* #if defined SHIM_CONFIG_CGMS_SUPPORT */
    }
    else
    {
        VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"Invalid VBI Type : %d",vbi_data_p->vbi_type);
        rv= PARAMETER_ERROR;
    }
    return rv;
}  /* SHIM_UpdateVBIData () */


#if  !defined(ASPECT_RATIO_REFACTORING) && defined(SHIM_CONFIG_WSS_SUPPORT)
/******************************************************************************
 * Function:      SHIMUpdateWssData
 * Inputs:        aspectRatio - video aspect ratio.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will insert the WSS data based on the video format
 ******************************************************************************/
void SHIMUpdateWssData(ASPECT_RATIOS aspectRatio)
{

    HDI_STATUS HdiStatus = OK;
    UBYTE os_err;
    uint8_t idx = 0;
    SHIM_VBI_Signalling *vbisignalling;
    uint8_t vbi_line_data[3];
    int32_t vbi_index = -1;
    do
    {
       
        for (idx=0;idx<MAX_NO_AV_PORTS;idx++)
        {
            vbi_index = SHIM_GetVBIIndexByPort(idx);
            
            if (vbi_index == -1)
            {
                continue;
            }
            
            if (g_WSS_CGMS_Data[vbi_index].wss_control != INVALID_WSS_DATA)
            {
                g_WSS_CGMS_Data[vbi_index].wss_control = (AR16_9 == aspectRatio) ?SHIM_WSS_ENABLED:SHIM_WSS_DISABLED;
                vbisignalling = &gVBISignalingDataForAllResolutions[g_currentResolution[idx] - 1];

                
                if ((g_WSS_CGMS_Data[vbi_index].wss_control != INVALID_WSS_DATA || g_WSS_CGMS_Data[vbi_index].cgms_control != INVALID_CGMS_DATA) &&
                                (vbisignalling->modulation != VBI_MODULATION_INVALID))
                {

                    VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"Inserting CGMS : %#x WSS %#x", g_WSS_CGMS_Data[vbi_index].cgms_control,g_WSS_CGMS_Data[vbi_index].wss_control );
                    vbisignalling ->vbi_calc_fn(g_WSS_CGMS_Data[vbi_index].cgms_control, g_WSS_CGMS_Data[vbi_index].wss_control,vbi_line_data);

                    /*this is to serialize vbi ops between this task and vosetopmode*/
                    OSSemPend(g_SHIM_VBI[vbi_index].vbi_op_Sem,OS_NO_TIMEOUT,&os_err);
                    if(os_err !=OS_NO_ERR)
                    {
                        VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_ERROR," failed to acquire vbi_op_Sem");
                        continue;
                    }
                    

                    HdiStatus = SHIM_InsertVBISignalingData(g_SHIM_VBI[vbi_index].fd,vbisignalling->modulation,
                                                                        vbisignalling ->nb_lines,vbisignalling ->line_nb,vbi_line_data);
                    if(HdiStatus != 0)
                    {
                        VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_ERROR,"SHIM_InsertVBISignalingData - Failed");
                    }
                    else
                    {
                        VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"SHIM_InsertVBISignalingData  - Success");
                    }

                    OSSemPost(g_SHIM_VBI[vbi_index].vbi_op_Sem);

                }
            }
        } /* for (idx=0;idx<MAX_NO_AV_PORTS;idx++) */
        

    }while (0);
}
#endif  /* !(ASPECT_RATIO_REFACTORING)  && (SHIM_CONFIG_WSS_SUPPORT) */


HDI_STATUS SHIM_DisableVBISignallingData (int32_t vbi_fd, uint32_t modulation)
{

    VbiControl vbiControl;
    HDI_STATUS HdiStatus =OK;
    int32_t rv1;

    VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_INTERNAL_ENTRY,"Modulation : %#x",modulation);
    vbiControl.modulation = modulation;

    vbiControl.control= 1;
    do
    {
        rv1 = VBI_WSS_IOCTL(vbi_fd,VBI_CONTROL_MODULATION,&vbiControl);
        if(rv1 != 0)
        {
            VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_ERROR,"VBI_CONTROL_MODULATION FAILED  :Error message :%s (error no = %d)",strerror(errno),errno);
            HdiStatus=NOT_OK;
            break;
        }
        else
        {
            VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"VBI_CONTROL_MODULATION PASSED");
        }
    }while (0);

    VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_INTERNAL_EXIT,"");
    return HdiStatus;
}

HDI_STATUS SHIM_InsertVBISignalingData(int32_t vbi_fd, uint32_t modulation, uint16_t nb_lines,uint32_t *line_nb, uint8_t *data)
{
    HDI_STATUS HdiStatus =OK;
    VbiControl vbiControl;

    VbiLineData vbiLineData;
    int32_t rv1;
    int32_t j;

    do
    {
        for (j=0;j<nb_lines;j++)
        {
            vbiLineData.line = line_nb[j];
            vbiLineData.data = data;
 
            VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"VBI WSS Data %#x , %#x , %#x , line_nb : %d, modulation : %#x, fd : %d",data[0],data[1],data[2],line_nb[j],modulation,vbi_fd);
            rv1 = VBI_WSS_IOCTL(vbi_fd,VBI_INSERT_PERSISTENT,&vbiLineData);
            if(rv1 != 0)
            {
                VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_ERROR,"VBI_INSERT_PERSISTENT FAILED  :Error message :%s (error no = %d)",strerror(errno),errno);
                HdiStatus=NOT_OK;
                break;
            }
            else
            {
                VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"VBI_INSERT_PERSISTENT PASSED");
            }

        }
        
        if (HdiStatus==NOT_OK)
        {
            break;
        }
        vbiControl.modulation = modulation;

        vbiControl.control= 1;

        rv1 = VBI_WSS_IOCTL(vbi_fd,VBI_CONTROL_MODULATION,&vbiControl);
        if(rv1 != 0)
        {
            VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_ERROR,"VBI_CONTROL_MODULATION FAILED  :Error message :%s (error no = %d)",strerror(errno),errno);
            HdiStatus=NOT_OK;
            break;
        }
        else
        {
            VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"VBI_CONTROL_MODULATION PASSED");
        }
    }while(0);

    return HdiStatus;
} /* SHIM_InsertVBISignalingData () */


void SHIM_NotifyCCForDisplay(void)
{
#ifdef SHIM_CC_INSERTION_ON_VBI
    int rv;
    rv = write (cc_insertion.write_fd,SHIM_CC_READY_FOR_DISPLAY,SHIM_CC_EVENT_LENGTH);
    if (rv != SHIM_CC_EVENT_LENGTH)
    {
        VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"Writing to the CC fifo failed , errno : %d ",errno);
    }
#endif
    return;
}

bool SHIM_IsCCInsertionOnVBIEnabled(void)
{
#ifdef SHIM_CC_INSERTION_ON_VBI
    return cc_insertion.enable_insertion;
#else
    return FALSE;
#endif
}

/******************************************************************************
 * Function:      SHIM_VBI_proc_read_handler
 * Inputs:         buffer into which the VBI device details have to be copied
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the registered handler with the proc interface provided in SHIM for VBI device.
 *                    This would be invoked when the user is interested in the state of the VBI device.
 ******************************************************************************/
void SHIM_VBI_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist)
{
    int i,buf_len=0;

    for (i=0;i<MAX_NO_VBI_DEVICES;i++)
    {

        buf_len += sprintf(buf+buf_len,"VBI Device: %d \r\n",i);
        buf_len += sprintf(buf+buf_len,"\t State: %d \r\n",g_SHIM_VBI[i].state);
        buf_len += sprintf(buf+buf_len,"\t Name: %s \r\n", g_SHIM_VBI[i].name);

        /* Revisit for Capabilities, Configuration and other */

    }
    return;
}


HDI_STATUS SHIM_CloseVBIDevice(int vbi_index)
{
    HDI_STATUS retval=OK;
    UBYTE os_err;

   /*Wake up only for SD blender */
    if( SHIM_GetVBIIndexByBlender(SHIM_SD_BLENDER) == vbi_index )
    {
      SHIM_Write_VBI_fifo();   
    }

    /*this is to serialize vbi ops between this task and vosetopmode*/
    OSSemPend(g_SHIM_VBI[vbi_index].vbi_op_Sem,OS_NO_TIMEOUT,&os_err);
    if(os_err !=OS_NO_ERR)
    {
        VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_ERROR," failed to acquire vbi_op_Sem");
        retval  = NOT_OK;
    }

    if(g_SHIM_VBI[vbi_index].fd != -1)
    {
        retval=VBI_CLOSE(g_SHIM_VBI[vbi_index].fd);
        if(retval != 0)
        {
            VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_ERROR," failed VBI_CLOSE retval = %d ",retval);
            retval = NOT_OK;
        }
        else
        {
            g_SHIM_VBI[vbi_index].fd=-1;
            g_SHIM_VBI[vbi_index].state = VBI_CLOSED;
        }
    }
    else
    {
        VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_DEBUG_HIGH ," VBI[%d] fd is already  -1 ",vbi_index);
    }
    os_err=OSSemPost(g_SHIM_VBI[vbi_index].vbi_op_Sem);
    if(os_err !=OS_NO_ERR)
    {
        VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_DEBUG_HIGH ,"  failed to post vbi_op_Sem err %d ",os_err);
        retval  = NOT_OK;
    }

    return retval;
}

void SHIM_Write_VBI_fifo(void){
    int ret = 0;
    
    VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"");

    ret = write(VbiDummyWriteFifoFd, "a", 1);

    VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_DEBUG_HIGH,"VbiDummyWriteFifoFd  wrote %d bytes.........", ret);

    VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_INTERNAL_EXIT ,"");

    return;
}


#endif /* SHIM_VBI_SUPPORT  */

/******************************************************************************
 * Function    :  HDISetVBIXt
 * Description :  This allows the core to set the WSS/CGMS DATA and enables core to pass VBI information to the drivers
 *              for insertion into the VBI of the outputs
 * Inputs      :  decoder   -> Decoder identifier
 *           port      -> port identifier
 *           vbi_data_p-> pointer to the structure which contains VBI information
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISetVBIXt( DEVICE_NO decoder,
        AV_PORT port,
        HDI_VBI_DATA *vbi_data_p
        )
{
    HDI_STATUS HdiStatus = NOT_OK;
#if defined(SHIM_CONFIG_CGMS_SUPPORT) || defined(SHIM_CONFIG_WSS_SUPPORT)
    SHIM_VBI_Signalling *vbisignalling;
    uint8_t             vbi_line_data[3];
    int32_t             vbi_index = 0;
    UBYTE              os_err = OS_NO_ERR;

    do
    {
        VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_INTERFACE_ENTRY,"For decoder :%d, port : %d",decoder,port);
        if(!(IS_VALID_VIDEO_DECODER(decoder)))
        {
            VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_ERROR,"Decoder Parameter Error");
            HdiStatus =  PARAMETER_ERROR;
            break;
        }
        if(NULL == vbi_data_p)
        {
            VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_ERROR,"vbi_data_p is a Null Parameter");
            HdiStatus =  PARAMETER_ERROR;
            break;
        }

         /* Note down the ports for which wss is called */
        vbi_index = SHIM_GetVBIIndexByPort(port);
        if (vbi_index == -1)
        {
            HdiStatus = PORT_ERROR;
            VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_ERROR,"No VBI device found for the port");
            break;
        }

        HdiStatus = SHIM_UpdateVBIData(vbi_data_p,vbi_index);
        if (HdiStatus == NOT_OK)
        {
            VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"No change in CGMS/WSS data");
            HdiStatus =  OK;
            break;
        }
        else if (PARAMETER_ERROR == HdiStatus)
        {
            VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_ERROR,"Invalid Parameter");
            break;
        }

        VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"Using VBI Index : %d ",vbi_index);

        vbisignalling = &gVBISignalingDataForAllResolutions[g_currentResolution[port] - 1];
        if (vbisignalling->modulation != VBI_MODULATION_INVALID &&
            (g_WSS_CGMS_Data[vbi_index].wss_control == INVALID_WSS_DATA &&  g_WSS_CGMS_Data[vbi_index].cgms_control == INVALID_CGMS_DATA))
        {

            OSSemPend(g_SHIM_VBI[vbi_index].vbi_op_Sem,OS_NO_TIMEOUT,&os_err);
            if(os_err !=OS_NO_ERR)
            {
                VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_ERROR," failed to acquire vbi_op_Sem");
                break;
            }

            HdiStatus = SHIM_DisableVBISignallingData (g_SHIM_VBI[vbi_index].fd,vbisignalling->modulation);
            if(HdiStatus != 0)
            {
                VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_ERROR,"SHIM_DisableVBISignallingData - Failed");
            }
            else
            {
                VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"SHIM_DisableVBISignallingData  - Success");
            }

            OSSemPost(g_SHIM_VBI[vbi_index].vbi_op_Sem);

        }
        else if ((g_WSS_CGMS_Data[vbi_index].wss_control != INVALID_WSS_DATA || g_WSS_CGMS_Data[vbi_index].cgms_control != INVALID_CGMS_DATA) &&
            (vbisignalling->modulation != VBI_MODULATION_INVALID))
        {
            VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"Inserting CGMS : %#x WSS %#x", g_WSS_CGMS_Data[vbi_index].cgms_control,g_WSS_CGMS_Data[vbi_index].wss_control );
            vbisignalling ->vbi_calc_fn(g_WSS_CGMS_Data[vbi_index].cgms_control, g_WSS_CGMS_Data[vbi_index].wss_control,&vbi_line_data[0]);

            OSSemPend(g_SHIM_VBI[vbi_index].vbi_op_Sem,OS_NO_TIMEOUT,&os_err);
            if(os_err !=OS_NO_ERR)
            {
                VBI_DBG(FEATURE_VBI_REST_ALL,SHIM_LOG_ERROR," failed to acquire vbi_op_Sem");
                break;
            }
            
            HdiStatus = SHIM_InsertVBISignalingData(g_SHIM_VBI[vbi_index].fd,vbisignalling ->modulation,vbisignalling ->nb_lines,vbisignalling ->line_nb,&vbi_line_data[0]);
            if(HdiStatus != 0)
            {
                VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_ERROR,"SHIM_InsertVBISignalingData - Failed");
            }
            else
            {
                VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"SHIM_InsertVBISignalingData  - Success");
            }

            OSSemPost(g_SHIM_VBI[vbi_index].vbi_op_Sem);
        }
        else
        {
            /* Get out of configuration */
        }

    }while(FALSE);
#else
    HdiStatus = FEATURE_NOT_SUPPORTED;
    VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_DEBUG_HIGH,"WSS and CGMS Feature not supported");
#endif

    VBI_DBG(FEATURE_VBI_WSS,SHIM_LOG_INTERFACE_EXIT,"Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}


/******************************************************************************
 * Function    :  HDISetTeletextMode
 * Description :  This allows the core to control the re-insertion of teletext into the VBI.
 * Inputs      :  ttxt_mode -> Indicates the teletext re-insertion mode
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDISetTeletextMode(TTXT_MODES ttxt_mode)
{
    HDI_STATUS HdiStatus=OK;
#ifdef SHIM_DENC_SUPPORT
    BOOLEAN control=FALSE;

    VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_INTERFACE_ENTRY,"For mode =%d",ttxt_mode);

    do
    {
        /* do parameter checking here */
        switch(ttxt_mode)
        {
            case TTXT_MODE_OFF:
                control = false;
                break;
            case TTXT_MODE_ON:
                control = true;
                break;
            default:
                HdiStatus = PARAMETER_ERROR;
                break;
        }
        if(HdiStatus ==OK)
        {
            HdiStatus = DemuxStartStopTtxtFilter(control);
        }
    }while(FALSE);
#else
    HdiStatus = FEATURE_NOT_SUPPORTED;
#endif  /* SHIM_DENC_SUPPORT */

    VBI_DBG(FEATURE_VBI_TTX,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}


/******************************************************************************
 * Function    :  HDISetClosedCaptioningModeXt
 * Description :  This routine enables Core to control whether Digital encoder driver should insert the Closed Captioning information
 *                  into the analogue baseband signal
 * Inputs      :  decoder          -> decoder identifier
 *                captioning_state -> Flag Indicating whether Closed Captioning should be enabled or not
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISetClosedCaptioningModeXt(DEVICE_NO decoder, BOOLEAN captioning_state)
{
    HDI_STATUS hdi_status = OK;
#ifndef SHIM_CC_INSERTION_ON_VBI
    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR," FEATURE_NOT_SUPPORTED");
    hdi_status = FEATURE_NOT_SUPPORTED;
#else
    int32_t rv = -1;

    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_INTERFACE_ENTRY,"For mode =%u",captioning_state);
    do
    {
        if (captioning_state == TRUE)
        {
            rv = write (cc_insertion.write_fd,SHIM_CC_START_INSERTION,SHIM_CC_EVENT_LENGTH);
            H2CAV_EnableUserData(decoder,VIDEO_USER_DATA_3,SHIM_CC_DATA_CONSUMER_VBI);
        }
        else if (captioning_state == FALSE)
        {
            rv = write (cc_insertion.write_fd,SHIM_CC_STOP_INSERTION,SHIM_CC_EVENT_LENGTH);
            H2CAV_DisableUserData(decoder,VIDEO_USER_DATA_3,SHIM_CC_DATA_CONSUMER_VBI);
        }
        else
        {
            VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR," Bad parameter captioning_state : %d",captioning_state);
            hdi_status = PARAMETER_ERROR;
            break;
        }

        if (rv != SHIM_CC_EVENT_LENGTH)
        {
            VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_ERROR,"Writing to the CC fifo failed,captioning_state : %u, errno : %d ",captioning_state,errno);
            hdi_status = NOT_OK;
        }
    }while(0);
    VBI_DBG(FEATURE_VBI_CC,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",hdi_status);
#endif
    return hdi_status;
} /* HDISetClosedCaptioningModeXt */



