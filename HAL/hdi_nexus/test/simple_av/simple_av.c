/***************************************************************************
*     Copyright (c) 2005-2011, Broadcom Corporation
*     All Rights Reserved
*     Confidential Property of Broadcom Corporation
*
*  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
*  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
*  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
*
* $brcm_Workfile: simple_av.c $
* $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2 $
* $brcm_Date: 10/15/11 3:11a $
*
* Module Description: HDI 4.0 RF Front End for Satellite
*
* Revision History:
*
* $brcm_Log: /HDI/Hdi_4/test/simple_av/simple_av.c $ 
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2   10/15/11 3:11a ksk
* CSP463699: Fix compile warning.
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   10/15/11 3:03a ksk
* CSP463699: HDISetIEC958AudioSourceXt is not HDI function anymore.
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/2   9/26/11 11:55a sureshkn
* CSP447275: Change default tuning params.
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/1   8/18/11 6:43p sureshkn
* CSP447275: Port Nexus based HDI4 for 7358
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3.1/1   6/16/10 11:33a cnovak
* CSP325004: Match changes to BSPCFG_AudioConfig struture.
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/9   10/7/09 4:11p cnovak
* CSP262012: Minor tweaks to some of the test cases.
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/8   6/23/09 11:46a cnovak
* CSP238379: If installed, call HDICiInit() right after HDIInit().
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/7   6/23/09 11:38a cnovak
* CSP238379: Detab
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/5   5/22/09 3:49p agadre
* CSP232011: Get audio levels from bspcfg for testing the
* HDISetAudioLevels API.
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/4   5/8/09 9:24a agadre
* CSP228725: Use the task priority manager to figure out the task
* priority to use.
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/3   5/1/09 10:09a agadre
* CSP227523: Compile the HDI CA driver such the HDI driver library used
* during testing is the same that is used to link with a real
* application.
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/2   4/10/09 10:09a agadre
* CSP208604: Add SVPTEST label to the menu.
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/1   1/16/09 10:15a agadre
* CSP200765: Call HDIEnablePcrRecoveryXt before starting the decoders.
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/1   8/15/08 11:59a cnovak
* CSP174702: Fix simple_av build.
* 
* 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_MX/1   5/16/08 1:01p cnovak
* CSP165877: New audio PID types.
* 
* cnovak_97454_NDS_HDI4/12   1/15/08 11:26a cnovak
* CSP115844: Enable SoundFIlePlayback test.
* 
* cnovak_97454_NDS_HDI4/10   1/11/08 5:02p cnovak
* CSP148001: Add AAC cases to configPid.
* 
* 97454_NDS_HDI4_Integration/yonglu_97454_NDS_HDI4/1   1/10/08 1:12p yonglu
* CSP148863:
* 
* 97454_NDS_HDI4_Integration/songw_97454_NDS_HDI4/1   10/25/07 4:59p songw
* CSP139030: Added tone/voltoage/diseqc test functions
* 
* cnovak_97454_NDS_HDI4/8   10/17/07 3:56p cnovak
* CSP115844: Symbol rate should be in units of 10 not 10000.
* 
* cnovak_97454_NDS_HDI4/7   10/8/07 3:43p cnovak
* CSP115844: Still removing old code.
* 
* cnovak_97454_NDS_HDI4/6   9/28/07 6:14p cnovak
* CSP115844: HDI4 takes sat freq in KHz. Fix FE/Demux pair.
* 
* cnovak_97454_NDS_HDI4/5   9/27/07 5:55p cnovak
* CSP115844: Fixing more build issues.
* 
* cnovak_97454_NDS_HDI4/4   9/26/07 5:50p cnovak
* CSP115844: Fixed build warnings, removed lots of unnecessary code.
* Still lots to do.
* 
* 97454_NDS_HDI4_Integration/minlin_97454_NDS_HDI4/1   9/21/07 11:31a minlin
* CSP112315: Add CA tests.
* 
* cnovak_97454_NDS_HDI4/2   9/24/07 12:14p cnovak
* CSP114980: Check point. Initial HDI 4 development.
* 
***************************************************************************/

#include <stdio.h>
#include <ucos.h>       /* uC/OS interface */
#include <ucosdrv.h>    /* uC/OS interface */
#include "ucospriv.h"   /* OSTaskCreate */
                                           
#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"

#include "hdidrive.h"   /* HDIInit() */
#include "hdicore.h"    /* driver_sync_sem */
#include "hdifront.h"   /* frontend driver header file */
#include "hdiaudio.h"
#include "hdivideo.h"
#include "hdidemux.h"
#include "hdisectn.h"
#include "hdiusrio.h"
#include "hx_vcr.h"     /* HDIEnableDecoderXt */
#include "hdisys.h"
#ifdef HDI4_HAS_CI
#include "hdicicam.h"
#endif

#include "bstd.h"
#include "bdbg.h"
#include "bkni.h"
#include "b_ucos.h"

#include "bcmtaskpriority.h"
#include "nexus_base.h"
#include "bspcfg.h"

#include "mwaudio.h"
#include "atsc.h"
#include "dvb.h"
#include "simple_av.h"

OS_EVENT * driver_sync_sem;

/****************************************************************
 * Define XTV connection
 ****************************************************************/
/* DEVICE_NO for RF Front end */
#define RF_DEV0         0
#define RF_DEV1         1
#define RF_DEV2         2
#define RF_DEV3         3
#define RF_DEV4         4

/* DEVICE_NO for DEMUX */
#define DEMUX_DEV0      0
#define DEMUX_DEV1      1
#define DEMUX_DEV2      2
#define DEMUX_DEV3      3
#define DEMUX_DEV4      4
#define DEMUX_DEV5      5

/* DEVICE_NO for AV */
#define AV_DEV0         0
#define AV_DEV1         1

/* XCONNECTION */
#define XCON0           0xC000
#define XCON1           0xC001
#define XCON2           0xC002
#define XCON3           0xC003
#define XCON4           0xC004

// PUT CA global test variables here, in case CATEST is not defined.
extern unsigned int BICM_unEmmTestNum;
extern unsigned int BICM_unEmm660Count;

SYSTEM_Config gSysConfig;
SYSTEM_Config * pSysConfig = NULL;
TAG acquisition_tag1 = "0x5678";
TAG acquisition_tag2 = "0x8765";

/* Structure to define a function table for our user menu */
typedef struct {
    char * name;
    HDI_STATUS (*fname)(SYSTEM_Config * pSysConfig);
} FUNCTION_TABLE;

HD_RESOLUTION res1080p24 = {1920, 1080, 24};  // 7401 can't support 1080p output at 60Hz, only 24 and 30
HD_RESOLUTION res1080p30 = {1920, 1080, 30};
HD_RESOLUTION res1080i = {1920, 1080, 30};
HD_RESOLUTION res720p  = {1280,  720, 60};
HD_RESOLUTION res480p  = { 720,  480, 60};
HD_RESOLUTION res480i  = { 720,  480, 30};

/* "Borrowed" this from the mvd_vdc test application :) */
/* This one returns if an error is detected */
#define TestError(e, str)   {\
    HDI_STATUS err = e;\
    if (err != OK) {\
        printf(str". %s: %d [%d]\n", __FILE__, __LINE__, err);\
        return err;\
    }\
}
/* This one just prints an error and continues */
#define TestWarning(e, str) {\
    HDI_STATUS err = e;\
    if (err != OK) {\
        printf(str". %s: %d [%d] IGNORED\n", __FILE__, __LINE__, err);\
    }\
}

// Used by the CP0 access macros below
#ifndef __STR
#define __STR(x) #x
#endif
#ifndef STR
#define STR(x) __STR(x)
#endif

// CP0 access macros. "Borrowed" from Linux source.
#define write_32bit_cp0_register(register,value)                \
        __asm__ __volatile__(                                   \
        "mtc0\t%0,"STR(register)"\n\t"                          \
        "nop"                                                   \
        : : "r" (value));

#define read_32bit_cp0_register(source)                         \
({ int __res;                                                   \
        __asm__ __volatile__(                                   \
        ".set\tpush\n\t"                                        \
        ".set\treorder\n\t"                                     \
        "mfc0\t%0,"STR(source)"\n\t"                            \
        ".set\tpop"                                             \
        : "=r" (__res));                                        \
        __res;})

// Fake frontend
#define TS1_IN 0xff

/****************************************************************************
    Externs that I don't feel like putting into a header file
****************************************************************************/
void osd_init(void);
int osd_display(bool bShow);
HDI_STATUS HDIRequestRAWAcquisitionXt(
                DEVICE_NO device_no,
                USHORT scid,
                ULONG packet_count, 
                USHORT event_qualifier,
                TAG request_tag,
                TAG *acquisition_tag_p);

static void getAtscInfo(INPUT_Config *pNewInputConfig);
static void getFreqPidInfo(INPUT_Config *pInputConfig);

extern HDI_STATUS BICM_CLI_main(SYSTEM_Config * pSysConfig);
extern HDI_STATUS FakeCOREGetTunerInfo
    (
    RF_FRONT_ENDS      FrontEnd,      /* In */
  DEVICE_NO          *pUseTunerNum,   /* In RF_DEV0/1/2 */
    DEVICE_NO          *pDemuxDevice  /* Out */
    );

extern BERR_Code balvbi_cgms_disable();

/* Need to find a better place for this one. It is in termio.c */
int chread (int fd, char *pChar);

/****************************************************************************
    prompt - Display a prompt and wait for user response. Ignore input
****************************************************************************/
int prompt(char * string)
{
    static char buffer[80];
    char    ch;
    int     Idx;
    int     DoneFlag;
    int     ReadState;

    printf("%s", string);
    fflush(stdout);

    ch = 0;
    Idx = 0;
    DoneFlag = 0;
    
    buffer[Idx] = '\0';

    while(!DoneFlag)
    {
        /* Read a single character - non blocking */
        ReadState = chread(0/*stdin*/, &ch);

        if (ReadState == -1)
        {
            printf("Error reading character");
            DoneFlag = 1;
        }
        else
        if (ReadState == 0)
        {
            /*printf("ch = MT ");*/
            BKNI_Sleep(100);
        }
        else
        {
            if (ch == '\n')
            {
                /* We are done */
                DoneFlag = 1;
                buffer[Idx] = '\0';
            }
            else
            if (ch == '\b')
            {
                /* Handle backspace. Wipe our previous char. */
                if (Idx > 0)
                {
                    Idx--;
                    buffer[Idx] = '\0';
                    /*printf("\b");
                      fflush(stdout);*/
                    printf(" ");
                    fflush(stdout);
                    printf("\b");
                    fflush(stdout);
                }
            }
            else
            {
                buffer[Idx] = ch;
                Idx++;
            }           
        }
    }


    return 0;
}

/****************************************************************************
 * promptNum - Prompt the user for a number
 ***************************************************************************/
int promptNum(int * response, char * string)
{
    static char buffer[80];
    char    ch;
    int     Idx;
    int     DoneFlag;
    int     ReadState;
    int     Len;
    
    printf("%s", string);
    fflush(stdout);

    ch = 0;
    Idx = 0;
    DoneFlag = 0;
    
    buffer[Idx] = '\0';

    while(!DoneFlag)
    {
        /* Read a single character - non blocking */
        ReadState = chread(0/*stdin*/, &ch);

        if (ReadState == -1)
        {
            printf("Error reading character");
            DoneFlag = 1;
        }
        else
        if (ReadState == 0)
        {
            /*printf("ch = MT ");*/
            BKNI_Sleep(100);
        }
        else
        {
            if (ch == '\n')
            {
                /* We are done */
                DoneFlag = 1;
                buffer[Idx] = '\0';
            }
            else
            if (ch == '\b')
            {
                /* Handle backspace. Wipe our previous char. */
                if (Idx > 0)
                {
                    Idx--;
                    buffer[Idx] = '\0';
                    /*printf("\b");
                      fflush(stdout);*/
                    printf(" ");
                    fflush(stdout);
                    printf("\b");
                    fflush(stdout);
                }
            }
            else
            {
                buffer[Idx] = ch;
                Idx++;
            }           
        }
    }

    if (Idx == 0)
    {
        /* nothing in buffer */
        Len = -1;
    }
    else
    {
        if ((buffer[0] == '0') && (buffer[1] == 'x'))
        {
            Len = sscanf(buffer, "%x", response);
        }
        else
        {
            Len = sscanf(buffer, "%d", response);
        }
    }

    /* -1 - Nothing entered */
    /*  0 - Value entered, but it wasn't a number */
    /*  1 - Entered a valid number */
    return(Len);
}

/****************************************************************************
    initializeSystemConfig - Fill in the system configuration structure. 
                             Load up the configuration for all the inputs,
                             then we'll select one or more inputs dynamically. 

                             The number of input configurations is NOT related
                             to the number of physical inputs on the platform
 ***************************************************************************/
static HDI_STATUS
initializeSystemConfig(SYSTEM_Config * pSysConfig)
{
    int inputNum = 0;
    INPUT_Config * pInputConfig;


    /* INPUT CONFIG 8 - MPEG on DVB-S */
    BDBG_ASSERT(inputNum <= MAX_INPUT_CONFIGS);
    pInputConfig = &(pSysConfig->inputConfig[inputNum++]);
    /* We will use the primary tuner for AVC */

    pInputConfig->prod_device  = RF_DEV0;
    pInputConfig->demux_device = DEMUX_DEV0;

    pInputConfig->eFrontEnd    = SATELLITE;
#ifdef CATEST   /* CA tests need an xconnection number of 1000 */
    pInputConfig->xconnection  = 1000;
#else
    pInputConfig->xconnection  = XCON3;
#endif
    pInputConfig->prod_type    = PDT_SATFRONTEND;
    pInputConfig->description  = "DVB-S Streamer AVC";
    pInputConfig->channelInfo  = &DvbChannelList[19];
    pInputConfig->vpid   = 516;//0x1020;
    pInputConfig->pcrpid = 8190;//0x1020;
    pInputConfig->apid   = 692;//0x1022;
    pInputConfig->captureCwps = false;
    pInputConfig->videoType = ESD_VIDEO;//ESD_VIDEO_MPEG4;
    pInputConfig->audioType = ESD_AUDIO;//ESD_AUDIO_AC3;

    /* INPUT CONFIG 27 - QCTools DVB-S */
    BDBG_ASSERT(inputNum <= MAX_INPUT_CONFIGS);
    pInputConfig = &(pSysConfig->inputConfig[inputNum++]);
    /* We will use the primary tuner for AVC */

    pInputConfig->prod_device = RF_DEV0;
    pInputConfig->demux_device = DEMUX_DEV0;

    pInputConfig->eFrontEnd    = SATELLITE;
#ifdef CATEST /* CA tests need an xconnection number of 1000 */
    pInputConfig->xconnection  = 1000;
#else
    pInputConfig->xconnection  = XCON3;
#endif
    pInputConfig->prod_type    = PDT_SATFRONTEND;
    pInputConfig->description  = "DVB-S Streamer MPEG2";
#if 1
    pInputConfig->channelInfo  = &DvbChannelList[21]; 
#else //tuner pilot testing case
    pInputConfig->channelInfo  = &DvbChannelList[10];
#endif
    pInputConfig->vpid   = 0x203/*515*/;
    pInputConfig->pcrpid = 0x1ffe/*8190*/;
    pInputConfig->apid   = 0x28c/*652*/;
    pInputConfig->captureCwps = false;
    pInputConfig->videoType = ESD_VIDEO;
    pInputConfig->audioType = ESD_AUDIO;

    /* INPUT CONFIG 27 - QCTools DVB-S + AC3 audio stream */
    BDBG_ASSERT(inputNum <= MAX_INPUT_CONFIGS);
    pInputConfig = &(pSysConfig->inputConfig[inputNum++]);
    /* We will use the primary tuner for AVC */

    pInputConfig->prod_device = RF_DEV0;
    pInputConfig->demux_device = DEMUX_DEV0;

    pInputConfig->eFrontEnd    = SATELLITE;
#ifdef CATEST /* CA tests need an xconnection number of 1000 */
    pInputConfig->xconnection  = 1000;
#else
    pInputConfig->xconnection  = XCON3;
#endif
    pInputConfig->prod_type    = PDT_SATFRONTEND;
    pInputConfig->description  = "DVB-S Streamer MPEG2/AC3 Audio";
#if 1
    pInputConfig->channelInfo  = &DvbChannelList[21];
#else //tuner pilot testing case
    pInputConfig->channelInfo  = &DvbChannelList[10];
#endif
    pInputConfig->vpid   = 49;
    pInputConfig->pcrpid = 49;
    pInputConfig->apid   = 52;
    pInputConfig->captureCwps = false;
    pInputConfig->videoType = ESD_VIDEO;
    pInputConfig->audioType = ESD_AUDIO_AC3;


    /* Set the consumer device information. This is the same no matter
         the input configuration
    */
    pSysConfig->cons_device = AV_DEV0;
    pSysConfig->cons_type   = CDT_DECODER;
    pSysConfig->numInputs   = inputNum;

    return OK;  
}

/****************************************************************************
 * configFrontEnd - Configure the Producer Device 
 ***************************************************************************/
static HDI_STATUS
configFrontEnd(SYSTEM_Config * pSysConfig)
{
    HDI_STATUS HdiStatus = OK;
    RATE_PARAMS rate;
    MODULATION_PARAMS_EX  modulation;
    DVB_CHANNEL_T * pDvbChannel;
    INPUT_Config * pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);

    switch (pInputConfig->eFrontEnd) {
        case SATELLITE:
            pDvbChannel = (DVB_CHANNEL_T *)pInputConfig->channelInfo;
            /* Modulation param doesn't matter -- FE detects it 
               automatically
            */
            modulation.modulation = QPSK_SPECT_NON_INV;        
            modulation.frequency = pDvbChannel->freq;

            rate.rate_params_index = 0;
            rate.symbol_rate = pDvbChannel->symbolRate / 10;
            rate.code_rate = pDvbChannel->codeRate;

#if 0
{
            int iSelect = 0;
            printf("Sat Modulation System (DVBS = 0; DVBS-2 = 1) ");
            if (promptNum(&iSelect, " Select Initial Configuration: ") == 1) 
            {
                if(iSelect == 0)
                {
                    printf("DVBS is the Sat Modulation System\n");
                    modulation.mod_sys = SAT_DVB_S;
                }
                else if(iSelect == 1)
                {
                    printf("DVBS-2 is the Sat Modulation System\n");
                    modulation.mod_sys = SAT_DVB_S2;
                }
                else
                {
                    printf("ERROR: Sat Modulation System is Invalid, default is DVBS\n");
                }
            }
    
}
#else
            modulation.mod_sys = pDvbChannel->modSystem;
#endif
            break;
        default:
            printf("Unsupported Producer Type: %d\n", pInputConfig->prod_type);
            return PARAMETER_ERROR;
    }

    printf("HDIActivateRfFrontEndXt(0x%lx, %d, %ld)\n",pInputConfig->xconnection, 
                                        pInputConfig->eFrontEnd, 
                                        pInputConfig->prod_device); 
    HdiStatus = HDIActivateRfFrontEndXt(pInputConfig->xconnection, 
                                        pInputConfig->eFrontEnd, 
                                        pInputConfig->prod_device);
    if (HdiStatus != OK) {
        printf("Error activating RF front end\n");
        /*return HdiStatus;*/
    }

    HdiStatus = HDIRequestSatLockXtEx(pInputConfig->prod_device, &modulation, &rate);
    if (HdiStatus != OK) {
        printf("Error requesting frontend lock (%d)\n", HdiStatus);
        return HdiStatus;
    }

    OSTimeDly(100);

    return HdiStatus;
}

/****************************************************************************
 * configDemux - 
 ***************************************************************************/
HDI_STATUS
configDemux(SYSTEM_Config * pSysConfig)
{
    HDI_STATUS HdiStatus;

    INPUT_Config * pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);
    HdiStatus = HDIDemuxRouteXt(pInputConfig->demux_device,
                                pInputConfig->xconnection,
                                pInputConfig->prod_type,
                                pInputConfig->prod_device,
                                pSysConfig->cons_type,
                                pSysConfig->cons_device);

    return HdiStatus;
}

/****************************************************************************
 * configPid - 
 ***************************************************************************/
static HDI_STATUS
configPid(DEVICE_NO demuxDev, int pidType, int pidValue)
{
    ESDESC pid;
    HDI_STATUS HdiStatus;

    HdiStatus = OK;

    switch (pidType) {
        case ESD_VIDEO:
        case ESD_VIDEO_HD:
        case ESD_VIDEO_MPEG4:
        case ESD_AUDIO:
        case ESD_AUDIO_AC3:
        case ESD_AUDIO_DOLBY_PLUS:
        case ESD_AUDIO_MPEG4:
        case ESD_AUDIO_MPEG4_HE_AAC:
        case ESD_AUDIO_MPEG4_HE_AAC_V2:
        case ESD_AUDIO_MPEG2_AAC:
        case ESD_SUBTITLE:
        case ESD_TELETEXT:
        case ESD_DSMCC_OBJ_CAROUSEL:
        case ESD_PCR:
            break;
        default:
            printf("Unsupported PID type\n");
            return PARAMETER_ERROR;
    }

    pid.type   = pidType;
    pid.es_pid = pidValue;

    TestError(HDISetConsumerPidsXt(demuxDev, 1, &pid),
            "Error setting consumer pids");
    
    return HdiStatus;
}


/****************************************************************************
 * configVideo - 
 ***************************************************************************/
static HDI_STATUS
configVideo(SYSTEM_Config * pSysConfig)
{
    INPUT_Config * pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);

        /* Set the input video window to full */
        TestWarning(HDISetInputVideoWindowXt(pSysConfig->cons_device, 0, 0, MAX_VIDEO_SCALE, MAX_VIDEO_SCALE),
              "Error setting the video window size");
        /* Set the output video window to full screen */
        TestWarning(HDISetOutputVideoWindowXt(pSysConfig->cons_device, 0, 0, 0, 0),
              "Error setting the video window size");

        /* Not enabling the IO windows yet -- video should play full frame */
        //TestError(HDIEnableIOVideoWindowsXt(pDemux->cons_device, FALSE, FALSE),
        //        "Error enabling I/O Video Windows");

        TestWarning(HDIEnableHDLetterPillarboxXt(pSysConfig->cons_device, SD, TRUE, FALSE), 
                "Error enabling letterbox on SD");
        /* The HDMI interface may not be plugged in, so ignore any errors */
        TestWarning(HDIEnableHDLetterPillarboxXt(pSysConfig->cons_device, HDMI, FALSE, TRUE), 
                "Error enabling letterbox on HD");

    TestError(HDIEnablePcrRecoveryXt(pInputConfig->demux_device),
              "Error enabling PCR recovery");

    /* Only start video if there's a video pid */
    if (pInputConfig->vpid != 0) {
        TestError(HDIStartVideoXt(pSysConfig->cons_device),
                  "Error starting video decode");
    }

    //TestError(HDIEnableSyncs(TRUE),
        //  "Error enabling syncs");
    
    HDISetOperatingMode(NORMAL_MODE);
    TestError(HDIEnableVideoPlaneXt(pSysConfig->cons_device, TRUE),
            "Error enabling video plane");
    /* Enable the video display */
    TestError(HDIEnableVideoXt(pSysConfig->cons_device, TRUE), 
              "Error enabling video display");

    HDISetAudioMute (false);

    return OK;
}

/****************************************************************************
 * configAudio - 
 ***************************************************************************/
static HDI_STATUS
configAudio(SYSTEM_Config * pSysConfig)
{
    HDI_STATUS  HdiStatus = OK;

    //HdiStatus = HDISetAudioOutputFormatXt(pSysConfig->cons_device, AUDIO_SPDIF, UNDECODED_AC3);

    //HdiStatus = HDISetAudioLevels(100, 100);

    HdiStatus = HDIStartAudioXt(pSysConfig->cons_device);

    //HdiStatus = HDISetAudioMute(FALSE);
    return HdiStatus;

}

/****************************************************************************
 * configureSystem - Configure the system to play video
 ***************************************************************************/
static HDI_STATUS
configureSystem(SYSTEM_Config * pSysConfig)
{
    HDI_STATUS  HdiStatus;
    INPUT_Config * pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);

    TestError(HDISetOperatingMode(NORMAL_MODE),
        "Error setting operating mode");
    configFrontEnd(pSysConfig);
    configDemux(pSysConfig); 
    configPid(pInputConfig->demux_device, pInputConfig->videoType, pInputConfig->vpid);
    configPid(pInputConfig->demux_device, ESD_PCR,   pInputConfig->pcrpid);
    configPid(pInputConfig->demux_device, pInputConfig->audioType, pInputConfig->apid);
    /* Enable audio/video decoder. Can't do this until we've configured
       the demux route
    */
    TestError(HDIEnableDecoderXt(pInputConfig->xconnection, pSysConfig->cons_device), 
             "Error enabling decoder");

    if (1 /*pInputConfig->prod_device != 0*/) {
        HdiStatus = configVideo(pSysConfig);
        if (HdiStatus != OK) {
            printf("configVideo returned %d\n", HdiStatus);
        }

        HdiStatus = configAudio(pSysConfig);
        if(HdiStatus != OK) {
            printf("configAudio returned %d\n", HdiStatus);
        }
    }
    else
    {
        /* Try capturing raw packets */
        USHORT pid;
        USHORT event_qualifier = 0xabcd;
        TAG request_tag = "0x1234";
        ULONG   ulPacketCount;
        ULONG   ulAcqTime;
        
        pid = pInputConfig->apid;   
        ulPacketCount = 100;
        ulAcqTime = 10;
        printf("Trying to capture raw packets for pid 0x%x on demux %ld\n", pid, pInputConfig->demux_device);
        HdiStatus = HDIRequestRAWAcquisitionXt(pInputConfig->demux_device,
                pid, ulPacketCount, event_qualifier, request_tag,
                &acquisition_tag1);

#if 1
        if(HdiStatus == OK)
        {
            /* sleep for a while to get section */
            BKNI_Sleep(ulAcqTime * 1000);

            /* cancel section acquisition */
            HDICancelSectionAcquisitionXt(pInputConfig->demux_device, acquisition_tag1);
        }
#endif
    }

    return OK;
}

/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS 
test_p_HDIEnablePcrRecoveryXt(SYSTEM_Config * pSysConfig)
{
    HDI_STATUS HdiStatus;

    INPUT_Config * pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);

    HdiStatus = HDIEnablePcrRecoveryXt(pInputConfig->demux_device);
    if(HdiStatus != OK) {
        printf("HDIEnablePcrRecoveryXt returned %d\n", HdiStatus);
    }

    return HdiStatus;
}

/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS 
test_p_HDIGetPcrXt(SYSTEM_Config * pSysConfig)
{
    HDI_STATUS HdiStatus;
    PCR pcr;

    INPUT_Config * pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);

    HdiStatus = HDIGetPcrXt(pInputConfig->demux_device, &pcr);
    if(HdiStatus == OK) {
        printf("Current PCR = %02x %02x %02x %02x %02x\n", pcr.pcr_value[0],
               pcr.pcr_value[1], pcr.pcr_value[2], pcr.pcr_value[3], pcr.pcr_value[4]);
    } else {
        printf("HDIGetPctXt returned %d\n", HdiStatus);
    }

    return HdiStatus;
}

/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS 
test_p_HDIDisablePcrRecoveryXt(SYSTEM_Config * pSysConfig)
{
    HDI_STATUS HdiStatus;

    INPUT_Config * pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);

    HdiStatus = HDIDisablePcrRecoveryXt(pInputConfig->demux_device);
    if(HdiStatus != OK) {
        printf("HDIDisablePcrRecoveryXt returned %d\n", HdiStatus);
    }

    return HdiStatus;
}

/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS 
test_p_HDISetAudioLevels(SYSTEM_Config * pSysConfig)
{
    int iTmp;
    const AudioConfig *pAudioConfig;

    BSPCFG_GetAudioConfig(&pAudioConfig);
 
    if (promptNum(&iTmp, "Hit 1 for max volume") == 1)
        HDISetAudioLevels(pAudioConfig->AudioLevels.maxAudioLevel , pAudioConfig->AudioLevels.maxAudioLevel );
    if (promptNum(&iTmp, "Hit 1 for min volume") == 1)
        HDISetAudioLevels(pAudioConfig->AudioLevels.minAudioLevel, pAudioConfig->AudioLevels.minAudioLevel);
    if (promptNum(&iTmp, "Hit 1 for min left, max right") == 1)
        HDISetAudioLevels(pAudioConfig->AudioLevels.minAudioLevel, pAudioConfig->AudioLevels.maxAudioLevel );
    if (promptNum(&iTmp, "Hit 1 for max left, min right") == 1)
        HDISetAudioLevels(pAudioConfig->AudioLevels.maxAudioLevel , pAudioConfig->AudioLevels.minAudioLevel);
    if (promptNum(&iTmp, "Hit 1 for max volume") == 1)
        HDISetAudioLevels(pAudioConfig->AudioLevels.maxAudioLevel , pAudioConfig->AudioLevels.maxAudioLevel );    

    return OK;
}   


/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS 
test_p_HDIGenerateTone(SYSTEM_Config * pSysConfig)
{
    int iTmp;

    if (promptNum(&iTmp, "Enter duration in ms [0-1000]: ") == 1)
    {
        if(iTmp >= 0 && iTmp <= 1000)
        {
            /* Turn off audio */
            TestError(HDIStopAudioXt(pSysConfig->cons_device),
                                     "Error stopping audio");
            HDIGenerateTone((UBYTE)(iTmp / 10));
        }
        else
            printf("Tone duration out of range. Must be 0-1000ms.\n");
    }   

    return OK;
}

    
/****************************************************************************
 ***************************************************************************/
static HDI_STATUS 
test_p_HDIPlaySoundFileXt(SYSTEM_Config * pSysConfig)
{
    HDI_STATUS hdiStatus = OK;
    int iTmp;
    static char sz[80];

    sprintf(sz, "Enter Audio Format [%d:MPEG1, %d:MPEG2]: ", 
            MPEG1_PES, MPEG2_PES);

    if (promptNum(&iTmp, sz) == 1) {
        UBYTE *audio_sample;
        ULONG number_of_bytes;

        switch (iTmp) {
            case MPEG1_PES:
                audio_sample = (UBYTE*)MPEG1_DATA;
                number_of_bytes = MPEG1_SIZE;
                break;
            case MPEG2_PES:
                audio_sample = (UBYTE*)MPEG2_DATA;
                number_of_bytes = MPEG2_SIZE;
                break;
            default:
                return PARAMETER_ERROR;
        }
        
        hdiStatus = HDIPlaySoundFileXt(pSysConfig->cons_device, iTmp, audio_sample, number_of_bytes, 0xFE);
    #if 0
        // Test two consecutive play sound file
        if (hdiStatus == OK) {
            BKNI_Sleep(200);
            hdiStatus = HDIPlaySoundFileXt(pSysConfig->cons_device, iTmp, audio_sample, number_of_bytes, 0xFF);
        }
    #endif
    }

    return hdiStatus;
}


/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS 
test_p_HDIStopSoundFileXt(SYSTEM_Config * pSysConfig)
{
    return HDIStopSoundFileXt(pSysConfig->cons_device);
}


/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS 
test_p_HDIVideoUserDataXt(SYSTEM_Config * pSysConfig, BOOLEAN enable)
{
    int iTmp;
    HDI_STATUS HdiStatus;
    VIDEO_USER_DATA type;

    if (promptNum(&iTmp, "Which data type [1=seq,2=gop,3=pic] --> ") != 1)
        printf("Valid user data types are 1, 2, and 3.\n");
    else
    {
        if(iTmp==1)
            type = VIDEO_USER_DATA_1;
        else if(iTmp==2)
            type = VIDEO_USER_DATA_2;
        else
            type = VIDEO_USER_DATA_3;
        if(enable)
            HdiStatus = HDIEnableVideoUserDataXt(pSysConfig->cons_device, type, FALSE);
        else
            HdiStatus = HDIDisableVideoUserDataXt(pSysConfig->cons_device, type);
        if(HdiStatus != OK)
            printf("HDIEnable/DisableVideoUserDataXt returned %d\n", HdiStatus);
    }

    return OK;
}


/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS 
test_p_HDIEnableVideoUserDataXt(SYSTEM_Config * pSysConfig)
{
     return test_p_HDIVideoUserDataXt(pSysConfig, TRUE);
}

/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS 
test_p_HDIDisableVideoUserDataXt(SYSTEM_Config * pSysConfig)
{
     return test_p_HDIVideoUserDataXt(pSysConfig, FALSE);
}

/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS 
test_p_HDISetTVAspectRatioXt(SYSTEM_Config * pSysConfig)
{
    int format;
    
    if (promptNum(&format, "4x3=0 16x9=1: ") == -1) {
        return OK;
    }

    TestError(HDISetTVAspectRatioXt(pSysConfig->cons_device, format == 0 ? TV_4_3 : TV_16_9),
            "Error calling HDISetHDTVAspectRatioXt on SD\n");


    return OK;
}


/****************************************************************************
 * Test the Aspect Ratio correction modes
 ***************************************************************************/
static HDI_STATUS 
test_p_TestAspectRatioCorrection(SYSTEM_Config * pSysConfig)
{
    int format;
    
    if (promptNum(&format, "All Off=0; LB=1; PB=2; LB:PB=3 ") == -1) {
        return OK;
    }

    switch (format) {
        case 0:
            HDIEnableLetterboxModeXt(0, FALSE);
            HDIEnablePillarBoxModeXt(0, FALSE);
            break;
        case 1:
            HDIEnableLetterboxModeXt(0, TRUE);
            break;
        case 2:
            HDIEnablePillarBoxModeXt(0, TRUE);
            break;
        case 3:
            HDIEnableLetterboxModeXt(0, TRUE);
            HDIEnablePillarBoxModeXt(0, TRUE);
            break;
        default:
    }

    return OK;
}

    
/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS 
test_p_HDIMoveOutputVideoWindowXt(SYSTEM_Config * pSysConfig)
{
    int steps;
    int outputEnable;

    promptNum(&steps, "Number of steps: ");
    promptNum(&outputEnable, "Enable output window [0/1]: ");

    outputEnable = outputEnable ? TRUE : FALSE;

    TestError(HDIEnableIOVideoWindowsXt(pSysConfig->cons_device, FALSE, outputEnable),
              "Error enabling I/O Video Windows");
    
    prompt("Corner Window ");
    TestError(HDIMoveOutputVideoWindowXt(pSysConfig->cons_device, 720/2, 0, 720/2, 480/2, steps),
              "Error moving video window");

    prompt("Center Window ");
    TestError(HDIMoveOutputVideoWindowXt(pSysConfig->cons_device, 720/4, 480/4, 720/2, 480/2, steps),
              "Error moving video window");

    prompt("Full Screen ");
    TestError(HDIMoveOutputVideoWindowXt(pSysConfig->cons_device, 0, 0, 0, 0, steps),
              "Error moving video window");

    return OK;
}

/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS
test_p_stopstartAudio(SYSTEM_Config * pSysConfig)
{
    static int isAudioStopped = false;

    if (!isAudioStopped) {
        TestError(HDIStopAudioXt(pSysConfig->cons_device),
                  "Error stopping audio");
        isAudioStopped = true;
    } else {
        TestError(HDIStartAudioXt(pSysConfig->cons_device),
                  "Error starting audio");
        isAudioStopped = false;
    }

    return OK;
}



/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS
test_p_ChannelChange(SYSTEM_Config * pSysConfig)
{
    int i;
    int iSelect;
    INPUT_Config * pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);
    INPUT_Config *pNewInputConfig;

    for (i = 0; i < pSysConfig->numInputs; i++) {
        printf("%2d) %s\n", i, pSysConfig->inputConfig[i].description);

    }
    printf("Current Config: (%d) %s\n", pSysConfig->activeInput, pInputConfig->description);

    while (1) {
        if(promptNum(&iSelect, "    New Config: ") != 1)
            continue;
        if (iSelect < pSysConfig->numInputs) {
            /* iSelect now contains the new configuration selection */
            pNewInputConfig = &(pSysConfig->inputConfig[iSelect]);
            if(strcmp(pNewInputConfig->description, "ATSC") == 0)
                getAtscInfo(pNewInputConfig);
            else if(strcmp(pNewInputConfig->description, "AVC DVB-S2 streamer") 
                == 0)
                getFreqPidInfo(pNewInputConfig);
            else if(strcmp(pNewInputConfig->description, "DVB-S Streamer") == 0)
                getFreqPidInfo(pNewInputConfig);
            else 
                getFreqPidInfo(pNewInputConfig);

            break;
        }
    };

    /* TURN THINGS OFF */
    /* Turn off audio */
    TestError(HDIStopAudioXt(pSysConfig->cons_device),
              "Error stopping audio");

    /* Turn off display */
    TestError(HDIEnableVideoXt(pSysConfig->cons_device, FALSE),
              "Error disabling video display");

    /* Stop video */
    TestError(HDIStopVideoXt(pSysConfig->cons_device, FZ_DEFAULT),
              "Error stopping video decode");

    /* Settle time... */
    OSTimeDly(100);

    /* UNDO SYSTEM SETTINGS */
    /* Unroute the existing demux device */
    TestError(HDIDemuxUnrouteXt(pInputConfig->demux_device), 
                "Error unrouting demux");

    TestError(HDIDeactivateRfFrontEndXt(pInputConfig->xconnection,
                                        pInputConfig->eFrontEnd,
                                        pInputConfig->prod_device),
                "Error deactivating front end");

    /* Update the selction */
    pSysConfig->activeInput = iSelect;

    configureSystem(pSysConfig);

    return OK;
}

/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS
test_p_MiscVideoTests(SYSTEM_Config * pSysConfig)
{
////    INPUT_Config * pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);

    {
        VIDEO_STATUS stVideoStatus;
        prompt("Get Video Status");

        TestError(HDIGetVideoStatusXt(pSysConfig->cons_device, &stVideoStatus),
                "Error getting video status");
        printf("     state: %d \n", stVideoStatus.state);
        printf(" horz_size: %d \n", stVideoStatus.horz_size);
        printf(" vert_size: %d \n", stVideoStatus.vert_size);
        printf("    aspect: %d \n", stVideoStatus.pel_aspect_ratio);
        printf("frame_rate: %d \n", stVideoStatus.frame_rate);
    }
    
    prompt("Disable Video Plane");
    TestError(HDIEnableVideoPlaneXt(pSysConfig->cons_device, FALSE),
            "Error disabling video plane");
    prompt("Enable Video Plane");
    TestError(HDIEnableVideoPlaneXt(pSysConfig->cons_device, TRUE),
            "Error enabling video plane");

    /* HDIEnableSyncs is deprecated, use HDISetOperatingMode */
    //prompt("Disable Syncs");
    //TestError(HDIEnableSyncs(FALSE), "Error disabling syncs");
    //prompt("Enable Syncs");
    //TestError(HDIEnableSyncs(TRUE), "Error enabling syncs");
    HDISetOperatingMode(NORMAL_MODE);

    prompt("Stop Video");
    TestError(HDIStopVideoXt(pSysConfig->cons_device, FZ_DEFAULT),
              "Error stopping video decode");

    prompt("Start Video");
    TestError(HDIStartVideoXt(pSysConfig->cons_device),
              "Error starting video decode");

#if 0
    prompt("Request EEDID block - bad port");
    TestWarning(HDIGetEEDIDBlockXt(pSysConfig->cons_device, YPrPb, 1),
            "Error requesting EEDID block");
    prompt("Request EEDID block - block 1");
    TestError(HDIGetEEDIDBlockXt(pSysConfig->cons_device, HDMI, 0),
            "Error requesting EEDID block");
    prompt("Request EEDID block - block 3");
    TestError(HDIGetEEDIDBlockXt(pSysConfig->cons_device, HDMI, 1),
            "Error requesting EEDID block");
    prompt("Request EEDID block - block 3");
    TestError(HDIGetEEDIDBlockXt(pSysConfig->cons_device, HDMI, 2),
            "Error requesting EEDID block");
#endif

    return OK;
}

/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS
test_p_AudioMute(SYSTEM_Config * pSysConfig)
{
    int mute;

    printf(" 0) Unmute\n");
    printf(" 1) Mute\n");
    promptNum(&mute, "Enter choice: ");

    if (mute == 1)
        HDISetAudioMute(TRUE);
    else
        HDISetAudioMute(FALSE);

    return OK;
}

/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS
test_p_ChangeDisplayFormat(SYSTEM_Config * pSysConfig)
{
    int output;
    int res;

    printf(" 1) SD\n");
    printf(" 2) HDMI\n");
    printf(" 3) YPrPb\n");
    promptNum(&output, "Which output: ");
    switch (output) {
        case 1:
            output = SD; break;
        case 2:
            output = HDMI; break;
        case 3:
            output = YPrPb; break;
        default:
            return -1;
    }

    printf(" 1) 720x480i\n");
    printf(" 2) 720x480p\n");
    printf(" 3) 1280x720p\n");
    printf(" 4) 1920x1080i\n");
    printf(" 5) 1920x1080p 24Hz\n");
    printf(" 6) 1920x1080p 30Hz\n");
    promptNum(&res, "Which resolution: ");

    switch (res) {
        case 1:
            /* Set the output resolutions */
            TestError(HDISetHDResolutionXt(pSysConfig->cons_device, output, &res480i, INTERLACED), 
                    "Error setting resolution");
            break;
        case 2:
            TestError(HDISetHDResolutionXt(pSysConfig->cons_device, output, &res480p, PROGRESSIVE), 
                    "Error setting resolution");
            break;
        case 3:
            TestError(HDISetHDResolutionXt(pSysConfig->cons_device, output, &res720p, PROGRESSIVE), 
                    "Error setting resolution");
            break;
        case 4:
            TestError(HDISetHDResolutionXt(pSysConfig->cons_device, output, &res1080i, INTERLACED), 
                    "Error setting resolution");
            break;
        case 5:
            TestError(HDISetHDResolutionXt(pSysConfig->cons_device, output, &res1080p24, PROGRESSIVE),
                    "Error setting resolution");
            break;
        case 6:
            TestError(HDISetHDResolutionXt(pSysConfig->cons_device, output, &res1080p30, PROGRESSIVE),
                    "Error setting resolution");
            break;
        default:
            return -1;
    }

    return OK;
}


/****************************************************************************

****************************************************************************/
static HDI_STATUS 
test_p_HDISetAC3Downmixing(SYSTEM_Config * pSysConfig)
{
    int tmp;
    AC3_DOWNMIX_METHODS downmix;

    printf(" 1) Surround Downmix\n");
    printf(" 2) Stereo Downmix\n");
    promptNum(&tmp, "Enter downmix mode: ");
    switch (tmp) 
    {
        case 1: downmix = SURROUND_STEREO;      break;
        case 2: downmix = CONVENTIONAL_STEREO;  break;
        default: return -1;
    }
    TestError(HDISetAC3Downmixing(downmix),
              "Error setting AC3 downmix mode");

    return OK;
}


/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS 
test_p_HDISetAudioRouting(SYSTEM_Config * pSysConfig)
{
    int tmp;
    AUDIO_ROUTING routing_mode;
            
    printf(" 1) AUDIO_NORMAL\n");
    printf(" 2) AUDIO_MONO\n");
    printf(" 3) AUDIO_LEFT\n");
    printf(" 4) AUDIO_RIGHT\n");
    promptNum(&tmp, "Enter Audio routing mode: ");
    switch (tmp) 
    {
        case 1: routing_mode = AUDIO_NORMAL;        break;
        case 2: routing_mode = AUDIO_MONO;      break;
        case 3: routing_mode = AUDIO_LEFT;      break;
        case 4: routing_mode = AUDIO_RIGHT;         break;
        default: return -1;
    }
    TestError(HDISetAudioRouting(routing_mode),
              "Error setting Audio routing mode");

    return OK;
}


/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS
test_p_CancelRawCapture1(SYSTEM_Config * pSysConfig)
{
    INPUT_Config *pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);

    TestError(HDICancelSectionAcquisitionXt(pInputConfig->demux_device, acquisition_tag1),
              "Error canceling raw packet capture 1");
    
    return OK;
}


/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS
test_p_CancelRawCapture2(SYSTEM_Config * pSysConfig)
{
    INPUT_Config *pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);

    TestError(HDICancelSectionAcquisitionXt(pInputConfig->demux_device, acquisition_tag2),
              "Error canceling raw packet capture 2");
    
    return OK;
}


/****************************************************************************
 * 
 ***************************************************************************/
static HDI_STATUS
test_p_StartRawCapture2(SYSTEM_Config * pSysConfig)
{
#if 0   
    INPUT_Config *pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);
    USHORT pid;
    USHORT event_qualifier = 0xbcde;
    TAG request_tag = "0x2345";
    ULONG   ulPacketCount;
    HDI_STATUS HdiStatus;
    
    pid = pInputConfig->vpid;   
    ulPacketCount = 10;
    printf("Trying to capture raw packets for pid 0x%x\n", pid);
    HdiStatus = HDIRequestRAWAcquisitionXt(pInputConfig->demux_device,
                pid, ulPacketCount, event_qualifier, request_tag,
                &acquisition_tag2);
#endif
    return OK;
}


/****************************************************************************
 
****************************************************************************/
static HDI_STATUS
test_p_ToggleOsdSurface(SYSTEM_Config * pSysConfig)
{
    static bool bDisplay = true;

    osd_display(bDisplay);
    bDisplay ^= 1;

    return OK;
}

/****************************************************************************
 
****************************************************************************/
static HDI_STATUS
test_p_RequestSatStatus(SYSTEM_Config * pSysConfig)
{
    HDI_STATUS rc;
    INPUT_Config *pInputConfig;

    pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);
#if 0 /* HDIRequestSatStatusXt is only for DVB */
    {
        SAT_LOCK_STATUS status;
        TAG lockedRate;

        rc = HDIRequestSatStatusXt(pInputConfig->prod_device, &status, &lockedRate);
        if(rc == OK)
            printf("Sat frontend is %s\n", status == SAT_FRONT_END_LOCKED ? "locked" : "not locked");
    }
#else
    {
        UBYTE strength = 0;

        rc = HDIGetRfSignalStrengthXt(SATELLITE, pInputConfig->prod_device, &strength);
        if(rc == OK)
            printf("Sat frontend signal strength = %d\n", strength);
    }
#endif
         
    return rc;
}

/****************************************************************************
 
****************************************************************************/
static HDI_STATUS
test_p_repeat(SYSTEM_Config * pSysConfig)
{
    uint32_t i = 0;
    HDI_STATUS HdiStatus = OK;
    AUDIO_STATUS audioStatus;

    while (1) {
        BKNI_Sleep(3000);

        i++;
		/*HDISetIEC958AudioSourceXt is not anymore HDI function. We didn't yet implement SPDIF proper as per HDI spec.
		   So just disabled it.*/
        //HdiStatus = HDISetIEC958AudioSourceXt(pSysConfig->cons_device, UNDECODED_AC3);
        //HdiStatus = HDISetIEC958AudioSourceXt(pSysConfig->cons_device, DECODED_PCM);
        HdiStatus = HDIGetAudioStatusXt(0, &audioStatus);
        printf("Iteration: %4d\n", i);
    }
    return HdiStatus;
}

#include "hdievent.h"

extern OS_STATUS _OSQPendFromCoreTimeout(
    ULONG ul_event_id,
    void *pv_event_data,
    ULONG ul_timeout
    );
extern HDI_STATUS CORERetrieveSectionBuffer(
    TAG section_buffer_id_tag,
    USHORT *section_size_p,
    UBYTE **buffer_data_ptr_p
    );
/****************************************************************************
 
****************************************************************************/
#if NOT_NEEDED
static HDI_STATUS
test_p_ATSC_PAT(SYSTEM_Config * pSysConfig)
{
    HDI_STATUS rc;
    INPUT_Config * pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);
    SUB_TABLE_PARAMS table;
    ACQUISITION_PARAMS a_params;
    USHORT  event_qualifier = 0x1234;
    TAG request_tag = "0x1234";
    TAG acquisition_tag = "0x1234"; /* for driver association */
    HDI_PL_SECTION_ACQUIRED_XT  ulPayload;
    USHORT size = 0;
    UBYTE buf[4096];
    UBYTE *pbuf = buf;
    int kk = 0;

    table.table_id = 0;
    table.filter.table_id_extensions.sub_table_id_mask = 0;
    table.filter.table_id_extensions.table_id_extension_1 = 0;
    table.filter.table_id_extensions.table_id_extension_2 = 0;
    table.filter.table_id_extensions.table_id_extension_3 = 0;

    a_params.pid = 0; /* PAT */
    a_params.first_section_number = 0;
    a_params.last_section_number = 0xff;
    a_params.acquisition_mask = ACQUIRE_SECTIONS;
    rc = HDIRequestSectionAcquisitionXt (pInputConfig->demux_device, &table, &a_params,
            event_qualifier, request_tag, &acquisition_tag);
    printf("HDIRequestSectionAcquisitionXt returns %d\n", rc);
#if 1
    //_OSQPendFromCore(HDI_EV_SECTION_ACQUIRED_XT, (void*)&ulPayload);
    _OSQPendFromCoreTimeout(HDI_EV_SECTION_ACQUIRED_XT, (void*)&ulPayload, 5000); ///5 sec  
    HDICancelSectionAcquisitionXt(pInputConfig->demux_device, acquisition_tag);
    rc = CORERetrieveSectionBuffer(ulPayload.section_buffer_id, &size, &pbuf);
    printf("CORERetrieveSectionBuffer: rc = %d,  id %d, size %d\n", rc, (int)ulPayload.section_buffer_id, size);
#else
    bKNI_Sleep(1000);
    HDICancelSectionAcquisitionXt(dmx_device, acquisition_tag);
#endif
    printf("Receive Section:\n");
    for(kk=0; kk<size; kk++)
    {
        printf("%02x ", pbuf[kk]);
        if((kk % 16) == 15) {
            printf("\n");
        }
    }
    printf("\n");
        
    if(size > 6)
    {
        int table_id = pbuf[0];
        int sec_len = ((pbuf[1]<<8)|(pbuf[2])) & 0xfff;
        int tsid = (pbuf[3]<<8)|(pbuf[4]);
        int ver_num = (pbuf[5]>>1) & 0x1f; 
        //int cur_next = pbuf[5]&1;
        int prog_num;
        int prog_pid;
        

        printf("PAT table_id: 0x%02x\n", table_id); 
        printf("PAT  sec_len: 0x%02x\n", sec_len);  
        printf("PAT     tsid: 0x%02x\n", tsid); 
        printf("PAT  ver_num: 0x%02x\n", ver_num);  

        kk = 0;
        while(sec_len>(5+4)) /* 5 bytes are tsid to last_sec_num; 4 bytes are CRC */
        {
            prog_num = ((pbuf[7+kk]<<8)|(pbuf[8+kk]));
            printf("PAT Program[0x%04x]: ", prog_num);
            prog_pid = ((pbuf[9+kk]<<8)|(pbuf[10+kk])) & 0x1fff;
            if(prog_num==0)
            {
                printf("\tNetwork_PID: 0x%02x\n", prog_pid);
            }
            else
            {
                printf("\tPMT_PID: 0x%02x\n", prog_pid);
            }
            
            kk+= 4;
            sec_len-= 4;
        }
    }
    printf("\n");
    return 0;
}
#endif


/****************************************************************************
 
****************************************************************************/
#if NOT_NEEDED
static HDI_STATUS
test_itr02_HDvalidation(SYSTEM_Config * pSysConfig)
{
    HDI_STATUS rc;
    INPUT_Config * pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);
    FRAME_ACQUISITION_PARAMS frame_filter_params;
    USHORT event_qualifier = 0x1234;
    TAG request_tag = "0x1234";
    TAG acquisition_tag = "0x1234"; /* for driver association */
    BYTE data[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    HDI_PL_SECTION_ACQUIRED_XT  ulPayload;
    USHORT size = 0;
    UBYTE buf[4096];
    UBYTE *pbuf = buf;
    int pid;
    int kk = 0;


    //promptNum(&pid, "Enter SCID in decimal [1100~1115]: ");
    //printf("Channel[%d]: SCID %d\n", pid-1000, pid);
    //event_qualifier += pid;
    pid = 1100;
    for(kk=0; kk<16; kk++, pid++)
    {
        printf("Channel[%d], SCID %d\n", kk+100, pid);
        event_qualifier += pid;
        frame_filter_params.filter_type = 0; //MPT_FILTER;
        frame_filter_params.filter_params.mpt_filter_params.filter_bytes_p = data;
        frame_filter_params.filter_params.mpt_filter_params.filter_mask_p = data;
        frame_filter_params.filter_params.mpt_filter_params.filter_depth = 0;
        frame_filter_params.filter_params.mpt_filter_params.frame_type = 4;
        rc = HDIRequestMPTFrameAcquisitionXt(pInputConfig->demux_device, pid, 
                    &frame_filter_params, event_qualifier, request_tag, &acquisition_tag);
        if(rc!=OK)
            printf("HDIRequestMPTFrameAcquisitionXt returns %d\n", rc);

        _OSQPendFromCoreTimeout(HDI_EV_SECTION_ACQUIRED_XT, (void*)&ulPayload, 15000); ///15 sec
        HDICancelSectionAcquisitionXt(pInputConfig->demux_device, acquisition_tag);
        size = 0;
        rc = CORERetrieveSectionBuffer(ulPayload.section_buffer_id, &size, &pbuf);
        //printf("CORERetrieveSectionBuffer: rc = %d,  id %d size %d\n", rc, ulPayload.section_buffer_id, size);

        if(size > 0)
        {
#if 0       
            printf("Receive MPT, size = %d: \n", size);
            for(kk=0; kk<size; kk++)
            {
                printf("%02x ", pbuf[kk]);
                if((kk % 16) == 15) 
                    printf("\n");
            }
#endif          
            printf("\n");   
            COREFreeSectionBuffer(ulPayload.section_buffer_id);
        }
        else
            printf("No MPT acquired\n");
        printf("\n");   
    }   
    return 0;
}
#endif

/****************************************************************************
 * CGMS test  function
 ***************************************************************************/
static HDI_STATUS
test_p_HDISetVBIXt(SYSTEM_Config * pSysConfig)
{
#if 0
    int iSelect;
    HDI_VBI_DATA vbi_data;
    HDI_CGMS_INFO cgms_info;

    vbi_data.vbi_type = HDI_VBI_CGMS;
    vbi_data.vbi_content.cgms_p = &cgms_info;
    if (promptNum(&iSelect, "[Disable = 0, Enable = 1] --> ") != 1)
        printf("Valid values are 0, or 1.\n");
    else
    {
        if(iSelect==0)
            balvbi_cgms_disable();
        else
        {                             
            promptNum(&iSelect, " Enter CGMS value [0 (00), 1 (01), 2 (10), 3 (11)]: ");

            if(iSelect >= 0 && iSelect < 4)
            {
                cgms_info.aps = 0;
                cgms_info.cgms = iSelect;
                printf("cgms value is %d\n", cgms_info.cgms);
////                return HDISetVBIXt(pSysConfig->cons_device, &vbi_data);
                return OK;
            }
            else
                return FEATURE_NOT_SUPPORTED;
        }
    }
#endif
    return OK;
}

/****************************************************************************
 * hdcp enable/disable function
 ***************************************************************************/
static HDI_STATUS
test_p_HDIEnableDisableHDCPXt(SYSTEM_Config* pSysConfig)
{
    int iSelect = 0;
    
    if(promptNum(&iSelect, "[Disable HDCP = 0 , Enable HDCP = 1] --> ") != 1)
        printf("Valid values are 0 or 1.\n");
    else
    {
        if(iSelect == 0)
            return HDIDisableHDCPXt(pSysConfig->cons_device, HDMI);
        else
            return HDIEnableHDCPXt(pSysConfig->cons_device, HDMI);
    }
    return OK;
}

/****************************************************************************
 *  HDISendDiseqcCommandXt function
 ***************************************************************************/
static HDI_STATUS
test_p_HDISendDiseqcCommandXt(SYSTEM_Config* pSysConfig)
{
    UBYTE diseqc_cmd[10];
    USHORT diseqc_cmd_len = 3;
    int iSelect = 0;
    TAG tag = (TAG)0x1;
    
    printf(" 1) 0xE0 0x00 0x00 Reset Diseqc Microcontroller\n");
    printf(" 2) 0xE0 0x00 0x21 Select Vertical/RHCP Polarization\n");
    printf(" 3) 0xE0 0x00 0x25 Select Horizontal/LHCP Polarization\n");
    printf(" 4) 0xE0 0x00 0x28 Select switch S1 input A\n");
    printf(" 5) 0xE0 0x00 0x2C Select switch S1 input B\n");
    printf(" 6) 0xE2 0x00 0x07 Address (Diseqc 2, expecting response 0xe4 0x14)\n");
    promptNum(&iSelect, "Select Diseqc command for Multiswitch: ");
    switch (iSelect) 
    {
        /* First byte:  Framing byte
           Second byte: Address byte
           Third byte:  Command byte
         */
        case 1: diseqc_cmd[0] = 0xE0;
                diseqc_cmd[1] = 0x00;
                diseqc_cmd[2] = 0x00;
                break;
        case 2: diseqc_cmd[0] = 0xE0;
                diseqc_cmd[1] = 0x00;
                diseqc_cmd[2] = 0x21;
                break;
        case 3: diseqc_cmd[0] = 0xE0;
                diseqc_cmd[1] = 0x00;
                diseqc_cmd[2] = 0x25;
                break;
        case 4: diseqc_cmd[0] = 0xE0;
                diseqc_cmd[1] = 0x00;
                diseqc_cmd[2] = 0x28;
                break;
        case 5: diseqc_cmd[0] = 0xE0;
                diseqc_cmd[1] = 0x00;
                diseqc_cmd[2] = 0x2C;
                break;
        case 6: diseqc_cmd[0] = 0xE2;
                diseqc_cmd[1] = 0x00;
                diseqc_cmd[2] = 0x07;
                break;
        default: return -1;
    }

    return HDISendDiseqcCommandXt(pSysConfig->inputConfig->prod_device, diseqc_cmd_len, diseqc_cmd, tag);
}

/****************************************************************************
 *  HDIActivateLnb22KHzToneXt function
 ***************************************************************************/
static HDI_STATUS
test_p_HDIActivateLnb22KHzToneXt(SYSTEM_Config* pSysConfig)
{
    int iSelect = 0;
    BOOLEAN tone;

    printf(" 1) 22khz tone on\n");
    printf(" 2) 22khz tone off\n");
    printf("Use scope to measure\n");
    promptNum(&iSelect, "Select tone: ");
    switch (iSelect) 
    {
        case 1: tone = true;
                break;
        case 2: tone = false;
                break;
        default: return -1;
    }

    return HDIActivateLnb22KHzToneXt(pSysConfig->inputConfig->eFrontEnd, 
                                     pSysConfig->inputConfig->prod_device,
                                     tone);
}

/****************************************************************************
 *  HDISetLnbPolarisationXt function
 ***************************************************************************/
static HDI_STATUS
test_p_HDISetLnbPolarisationXt(SYSTEM_Config* pSysConfig)
{
    int iSelect = 0;
    POLARISATION signal_polarisation;

    printf(" 1) 13V (RHCP)\n");
    printf(" 2) 18V (LHCP)\n");
    printf("Use scope to measure\n");
    promptNum(&iSelect, "Select polarization: ");
    switch (iSelect) 
    {
        case 1: signal_polarisation = RHCP;
                break;
        case 2: signal_polarisation = LHCP;
                break;
        default: return -1;
    }

    return HDISetLnbPolarisationXt(pSysConfig->inputConfig->eFrontEnd, 
                                   pSysConfig->inputConfig->prod_device,
                                   signal_polarisation);
}

/****************************************************************************
 *  HDISetLnbPolarisationXt function
 ***************************************************************************/
static HDI_STATUS
test_p_HDISelectLnbPolarisationControlXt(SYSTEM_Config* pSysConfig)
{
    int iSelect = 0;
    POLARISATION_MODES mode;

    printf(" 1) VOLTAGE\n");
    printf(" 2) CURRENT\n");
    printf(" 3) PULSE\n");
    printf(" 4) NO_POLARISATION_CONTROL\n");
    printf("Use scope to measure\n");
    promptNum(&iSelect, "Select polarization: ");
    switch (iSelect) 
    {
        case 1: mode = VOLTAGE_MODE;
                break;
        case 2: mode = CURRENT_MODE;
                break;
        case 3: mode = PULSE_MODE;
                break;
        case 4: mode = NO_POLARISATION_CONTROL;
                break;
        default: return -1;
    }

    return HDISelectLnbPolarisationControlXt(pSysConfig->inputConfig->eFrontEnd, 
                                             pSysConfig->inputConfig->prod_device,
                                             mode);
}



/****************************************************************************
 * Reset the board
 ***************************************************************************/
static HDI_STATUS
test_p_ResetBoard(SYSTEM_Config* pSysConfig)
{
    return HDIResetSTB();
}

/****************************************************************************
 * simple_av
 ***************************************************************************/
static void 
simple_av(void * data)
{
    const FUNCTION_TABLE functionTable[] = {
        {"HDISetTVAspectRatioXt", test_p_HDISetTVAspectRatioXt}, 
        {"HDIEnablePcrRecoveryXt()", test_p_HDIEnablePcrRecoveryXt}, 
        {"HDIDisablePcrRecoveryXt()", test_p_HDIDisablePcrRecoveryXt}, 
        {"HDIGetPcrXt()", test_p_HDIGetPcrXt}, 
        {"HDIEnableVideoUserDataXt()", test_p_HDIEnableVideoUserDataXt},
        {"HDIDisableVideoUserDataXt()", test_p_HDIDisableVideoUserDataXt}, 
        {"HDIMoveOutputVideoWindowXt", test_p_HDIMoveOutputVideoWindowXt},
        {"Channel Change", test_p_ChannelChange},
        {"Miscellaneous Video Tests", test_p_MiscVideoTests},
        {"Change Display Format", test_p_ChangeDisplayFormat},
        {"Toggle OSD Surfaces", test_p_ToggleOsdSurface},
        {"Query Satellite Lock Status", test_p_RequestSatStatus},
        {"Cancel raw packet capture 1", test_p_CancelRawCapture1},
        {"Start raw packet capture 2", test_p_StartRawCapture2},
        {"Cancel raw packet capture 2", test_p_CancelRawCapture2},
        {"Test aspect ratio correction mode", test_p_TestAspectRatioCorrection},
        {"Repetative Test", test_p_repeat},
//      {"ATSC PAT Test", test_p_ATSC_PAT},
//      {"Video Capture (feature enabling required)", test_p_VideoCapture},
        {"HDISetVBIXt", test_p_HDISetVBIXt},
//      {"HDIEnableManualPanningXt", test_p_HDIEnablePan},
        {"Stop/Start audio decode", test_p_stopstartAudio},
        {"HDIGenerateTone()", test_p_HDIGenerateTone},
        {"HDISetAudioLevels", test_p_HDISetAudioLevels}, 
        {"Audio Mute/Unmute", test_p_AudioMute},
        {"HDISetAC3Downmixing()", test_p_HDISetAC3Downmixing},
        {"HDISetAudioRouting()", test_p_HDISetAudioRouting},
        {"HDIPlaySoundFileXt()", test_p_HDIPlaySoundFileXt},
        {"HDIStopSoundFileXt()", test_p_HDIStopSoundFileXt},
        {"Enable/Disable HDCP", test_p_HDIEnableDisableHDCPXt },
        {"HDISendDiseqcCommandXt", test_p_HDISendDiseqcCommandXt },
        {"HDIActivateLnb22KHzToneXt", test_p_HDIActivateLnb22KHzToneXt },
        {"HDISetLnbPolarisationXt", test_p_HDISetLnbPolarisationXt },
        {"HDISelectLnbPolarisationControlXt", test_p_HDISelectLnbPolarisationControlXt },

#ifdef  DO_SVPTEST
        {"SVPTEST",  BICM_CLI_main},
#else
#ifdef CATEST       
        {"ICAMTEST",  BICM_CLI_main},
#endif
#endif      
        {"Reset", test_p_ResetBoard},
    };

    UBYTE err;
    int i;
    int iSelect;
    int iTableSize = ARRAY_SIZE(functionTable);
    INPUT_Config *pInputConfig;

    //BDBG_SetModuleLevel("BVDC", BDBG_eMsg);
    //BDBG_SetModuleLevel("BVDC_WIN", BDBG_eMsg);
    //BDBG_SetModuleLevel("balvideo", BDBG_eTrace);
    //BDBG_SetModuleLevel("hdivideo", BDBG_eTrace);
    //BDBG_SetModuleLevel("hdiaudio", BDBG_eTrace);
    //BDBG_SetModuleLevel("pcrlib", BDBG_eTrace);
    //BDBG_SetModuleLevel("BALTRANSPORT", BDBG_eTrace);

    //BDBG_SetModuleLevel("BVDC_WIN", BDBG_eMsg);

    //BDBG_SetModuleLevel("BSCD", BDBG_eMsg);
    /*  BDBG_SetModuleLevel("BALSCD", BDBG_eMsg); 
      BDBG_SetModuleLevel("hdica", BDBG_eMsg);*/

    BDBG_SetModuleLevel("nexus_graphics2d", BDBG_eTrace);
    BDBG_SetModuleLevel("nexus_surface", BDBG_eMsg);
    

    /* Enable hidden feature in drivers to support TS_IN */
//  gbBRCMallowTSIN = true;

    /* Allow the HDI Drivers to finish initializtion. This will allow */
    /* higher priority driver initialization tasks to run.            */
    OSSemPost(driver_sync_sem);

    /* Block on global semaphore, which will get posted when driver */
    /* initialization tasks have completed.                         */
    OSSemPend(driver_sync_sem, 0, &err);

    if (pSysConfig == NULL) {
        pSysConfig = &gSysConfig;
        memset(pSysConfig, 0x00, sizeof(*pSysConfig));
    }

    /* Load up the configuration structures */
    initializeSystemConfig(pSysConfig);

    /* Make user select the initial configuration */
    printf("\n\n");
    while (1) 
    {
        for (i = 0; i < pSysConfig->numInputs; i++) 
        {
            printf("%2d) %s\n", i, pSysConfig->inputConfig[i].description);
        }

        if (promptNum(&iSelect, " Select Initial Configuration: ") != 1) 
        {
            printf("\n");
            continue;
        }
        if (iSelect >= pSysConfig->numInputs)
        {
            /* Inalid input */
            printf("Invalid input selected!!\n\n");
        } 
        else 
        {
            pSysConfig->activeInput = iSelect;
            pInputConfig = &(pSysConfig->inputConfig[pSysConfig->activeInput]);
            printf("Input Desc = %s\n",pInputConfig->description);
            if(strcmp(pInputConfig->description, "ATSC") == 0)
                getAtscInfo(pInputConfig);
            else if(strcmp(pInputConfig->description, "AVC DVB-S2 streamer") == 0)
                getFreqPidInfo(pInputConfig);
            else if(strcmp(pInputConfig->description, "DVB-S Streamer") == 0)
                getFreqPidInfo(pInputConfig);
            else
                getFreqPidInfo(pInputConfig);
            
            if (pInputConfig->interactive) {
                (*pInputConfig->interactive)(pInputConfig);
            }
            break;  
        }
    };

    /* Reserve our output ports. HDMI will be reserved when core_faked
       detects a hot-plug event 
    */
//  TestWarning(HDIReserveHDPortXt(pSysConfig->cons_device, HDMI, TRUE), 
//          "Error reserving HDMI port");
    printf(" HDIReserveHDPortXt SD\n");
    TestWarning(HDIReserveHDPortXt(pSysConfig->cons_device, SD, TRUE), 
            "Error reserving SD port");
    printf(" HDIReserveHDPortXt YPrPb\n");
    TestWarning(HDIReserveHDPortXt(pSysConfig->cons_device, YPrPb, TRUE), 
            "Error reserving YPrPb port");
    {
        HDI_STATUS hdiStatus = OK; 
        HD_RESOLUTION * pResolution;
        VIDEO_SCAN_MODE scanMode;
        /* Just doing this to more easily pick an initial format */
        int i = 3;
        /* Set the output resolutions */
            printf(" HDISetHDResolutionXt\n");
            TestWarning(HDISetHDResolutionXt(pSysConfig->cons_device, SD, &res480i, INTERLACED), 
                    "Error setting SD resolution");
            printf("i: %d\n",i);
            switch (i) {
                case 1:
                    pResolution = &res480i;  scanMode = INTERLACED;  break;
                case 2:
                    pResolution = &res480p;  scanMode = PROGRESSIVE; break;
                case 3:
                    pResolution = &res720p;  scanMode = PROGRESSIVE; break;
                case 4:
                    pResolution = &res1080i; scanMode = INTERLACED;  break;
                case 5:
                    pResolution = &res1080p24; scanMode = PROGRESSIVE;  break;
                case 6:
                    pResolution = &res1080p30; scanMode = PROGRESSIVE;  break;
            }
            /* If we failed to set the resolution on the HDMI port, which could happen 
               if there's no HDMI sink, set it on the YPrPb port.
            */
            printf(" HDISetHDResolutionXt\n");
            hdiStatus = HDISetHDResolutionXt(pSysConfig->cons_device, HDMI, pResolution, scanMode);
            if (hdiStatus != OK) {
                printf(" HDISetHDResolutionXt\n");
                hdiStatus = HDISetHDResolutionXt(pSysConfig->cons_device, YPrPb, pResolution, scanMode);
                if (hdiStatus != OK) {
                    /* If we can't setup the HD display path, something went wrong */
                    printf("Unable to set resolution on the HD display path\n");
            }
        }
    }
    printf(" configureSystem\n");
    configureSystem(pSysConfig);

    /* Initialize our OSD surfaces. We'll turn them on/off based on
       user input
    */
    osd_init();

    /* Command interpreter */
    while (1) {
        for (i = 0; i < iTableSize; i++) {
            printf("  %2d)  %s\n", i + 1, functionTable[i].name);
        }
        printf("\n");

        if (promptNum(&iSelect, "Selection --> ") != 1) {
            printf("Invalid Selection\n");
            continue;
        }
        /* Adjust response to match our ordinal array */
        iSelect--;

        ////printf("iSelect is %d, iTableSize is %d\n", iSelect, iTableSize);
        if (iSelect < iTableSize) {
            if (functionTable[iSelect].fname != NULL) {
                functionTable[iSelect].fname(pSysConfig);
            }
        }

    }   /* end of while(1) */


    /* Spin forever -- we never actually get here... */
    while (1) {
        OSTimeDly((unsigned short)0x7FFF);
    }

}

static void getAtscInfo(INPUT_Config *pNewInputConfig)
{
    ATSC_CHANNEL_T *pAtscChannel;
    char promptStr[256];
    int iSelect;


    pAtscChannel = (ATSC_CHANNEL_T *) pNewInputConfig->channelInfo;

    /* add a new one: #70 is SJ Streamer 4 Slot 0, freq 339MHz */
    sprintf(promptStr, " Channel # [2-70] (default = %d) : ",pAtscChannel->channel);
    if (promptNum(&iSelect, promptStr) == 1) 
    {
        if(iSelect < 2 || iSelect > 70)
        {
            printf("Invalid selection, using default\n");
        }
        else
        {
            pNewInputConfig->channelInfo = (CHANNEL_T*) atscGetChannel(iSelect);
        }
    }

    sprintf(promptStr, "Video pid (default = %d): ", pNewInputConfig->vpid);
    if (promptNum(&iSelect, promptStr) == 1) 
    {
        if(iSelect < 0 || iSelect > 0x1FFF)
        {
            printf("Invalid pid, using default\n");
        }
        else
            pNewInputConfig->vpid  = iSelect;
    }
    
    sprintf(promptStr, "Audio pid (default = %d): ", pNewInputConfig->apid);
    if (promptNum(&iSelect, promptStr) == 1) 
    {
        if(iSelect < 0 || iSelect > 0x1FFF)
        {
            printf("Invalid pid, using default\n");
        }
        else
        {
            pNewInputConfig->apid  = iSelect;
        } 
    }
    
    sprintf(promptStr, "PCR pid (default = %d): ", pNewInputConfig->pcrpid);
    if (promptNum(&iSelect, promptStr) == 1) 
    {
        if(iSelect < 0 || iSelect > 0x1FFF)
        {
            printf("Invalid pid, using default\n");
        }
        else
        {
            pNewInputConfig->pcrpid  = iSelect;
        }
    }   
    
}


static void getFreqPidInfo(INPUT_Config *pInputConfig)
{
    char promptStr[256];
    int iSelect;

    sprintf(promptStr, "Video pid (default = %d): ", pInputConfig->vpid);
    if (promptNum(&iSelect, promptStr) == 1) 
    {
        if(iSelect < 0 || iSelect > 0x1FFF)
        {
            printf("Invalid pid, using default\n");
        }
        else
            pInputConfig->vpid  = iSelect;
    }
                
    sprintf(promptStr, "Audio pid (default = %d): ", pInputConfig->apid);
    if (promptNum(&iSelect, promptStr) == 1) 
    {
        if(iSelect < 0 || iSelect > 0x1FFF)
        {
            printf("Invalid pid, using default\n");
        }
        else
        {
            pInputConfig->apid  = iSelect;
        } 
    }
                
    sprintf(promptStr, "PCR pid (default = %d): ", pInputConfig->pcrpid);
    if (promptNum(&iSelect, promptStr) == 1) 
    {
        if(iSelect < 0 || iSelect > 0x1FFF)
        {
            printf("Invalid pid, using default\n");
        }
        else
        {
            pInputConfig->pcrpid  = iSelect;
        }
    }
                
    printf("Video type set to %d\n", pInputConfig->videoType);
    printf("Audio type set to %d\n", pInputConfig->audioType);
}



/****************************************************************************
 * main function
 ***************************************************************************/
int main (int argc, char **argv)
{
    NEXUS_ThreadSettings    ThreadSettings;
    unsigned int            mainTaskPriority;   
    NEXUS_ThreadHandle      mainTaskHandle;     

    /* needed by uC/OS */
    OSInit();

    /* Create the driver synchronization semaphore */
    driver_sync_sem = OSSemCreate(0);

    /* initialize HDI Drivers */
    HDIInit(NULL);
    #ifdef HDI4_HAS_CI
        HDICiInit();
    #endif

    /* Create the main task here */
    NEXUS_Thread_GetDefaultSettings(&ThreadSettings);
    if (!BCMTaskMgr_GetTaskPriority(eTaskPriorityBand_High, &mainTaskPriority))
    {
        BKNI_Printf("Unable to allocate task on priority band %d.\n", eTaskPriorityBand_High);
        BKNI_Fail();
    }
    ThreadSettings.priority = mainTaskPriority;
    mainTaskHandle = NEXUS_Thread_Create("simple_av",
        simple_av, (void *) NULL,  &ThreadSettings); 

    /* start the OS */
    OSStart();

    /* never reached */
    return 0;
}


