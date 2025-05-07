/*****************************************************************************
*  Copyright (c) 1996-99  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :
*  File Name           : initcore.h
*  Author              : David Cox
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.30  $$Author:   prakashk  $$Date:   Apr 25 2007 15:00:32  $
*
******************************************************************************/

/**************************************************************************/
/* stacks sizes */
/****************************************************************************/
#define ONE_KILOBYTE               (1024)
#define CORE_BASIC_STACK_SIZE      (2048)

#ifdef ENABLE_LONG_URL_SUPPORT
/* ULive01931494: Long URL support to support Youtube playback */
/* Bumping up svm stack size to 28KB */
#define SVM_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 14)
#else /* !ENABLE_LONG_URL_SUPPORT */
#define SVM_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 5)
#endif /* ENABLE_LONG_URL_SUPPORT */

#define PLB_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 5)
#define REC_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 5)

#ifdef ENABLE_USBCAM_SUPPORT
#define USB_CAM_STACK_SIZE     (CORE_BASIC_STACK_SIZE * 5)
#endif

/*
#define APP_STACK_SIZE
This label is not being used. The size of the app stack is
defined from the application using GetApplicationStack
*/
/*
 * CQ 1149738: STB hangs on many random scenarios
 * Increase DBMAN from 6k to 8k for MHSI because of the reason that memory is
 * not enough while creating pseudo pf when MHSI integrated
 */
#define DBM_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 4)
#define DBM_WDG_STACK_SIZE         (CORE_BASIC_STACK_SIZE * 2)
#define MEMFREE_STACK_SIZE         (CORE_BASIC_STACK_SIZE * 2)

#define LSD_STACK_SIZE             (CORE_BASIC_STACK_SIZE + ONE_KILOBYTE + CORE_BASIC_STACK_SIZE)

#define DLD_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 31 + ONE_KILOBYTE)

#define POWER_MGR_STACK_SIZE       (CORE_BASIC_STACK_SIZE * 1)
#ifdef ENABLE_JUNGO_USB_SUPPORT
/* ULive01138663 - CLONE of 1118681: USB 2.0 is not working */
/* In ST 5211 boxes with JUNGO USB support enabled,
   utilTask was corrupted by Task 254 because of 4K stack size
   Actually Task 254 is consuming 5.5 K stack size, so increasing the stack size from 4K to 6K */
#define T254_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 3)
#else
#define T254_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 2)
#endif

#ifdef ENABLE_SUBT_SUPPORT
#define SUB_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 3)
#define SDF_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 2)
#endif /* ENABLE_SUBT_SUPPORT */

#define PES_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 2)

#ifdef ENABLE_STB_TTXT_SUPPORT
#define TTXT_STACK_SIZE            (CORE_BASIC_STACK_SIZE * 3)
#endif /*ENABLE_STB_TTXT_SUPPORT*/

#define RTC_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 2)

#define MDM_STACK_SIZE             (2536 + CORE_BASIC_STACK_SIZE) /* copied from ca_sys.c */

#define HUFF_STACK_SIZE            (CORE_BASIC_STACK_SIZE * 2)

#ifdef GFXTASK_USED
#define GFX_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 2)
#endif

#ifdef GIFTASK_USED
#define GIF_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 2)
#endif /* GIFTASK_USED */

#ifdef CMM_USED
#define CMM_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 2)
#endif

#ifdef OFS_USED
#define OFS_STACK_SIZE             (CORE_BASIC_STACK_SIZE + ONE_KILOBYTE + CORE_BASIC_STACK_SIZE)
#endif

#ifdef FFS_USED
#define FFS_STACK_SIZE             (CORE_BASIC_STACK_SIZE + ONE_KILOBYTE + CORE_BASIC_STACK_SIZE)
#endif

#ifdef DSMCC_USED
#define DSM_STACK_SIZE             (CORE_BASIC_STACK_SIZE + ONE_KILOBYTE + CORE_BASIC_STACK_SIZE)
#endif

#ifdef HTTPC_USED
#define HTT_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 3)
#endif

#ifdef IP_STACK_USED
#define IP_STACK_SIZE              (CORE_BASIC_STACK_SIZE * 3)
#define SNMP_STACK_SIZE            (CORE_BASIC_STACK_SIZE * 3)
#endif

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#define HMC_NWMGR_STACK_SIZE       (CORE_BASIC_STACK_SIZE * 3)
#endif


#define TRG_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 4)
#define CRS_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 6)
#define CRI_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 2)

#ifdef GRAPHICS_DV3_USED
#define OSD_REFRESH_STACK_SIZE     (CORE_BASIC_STACK_SIZE * 2)
#endif

#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)
#define PFM_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 2)
#endif
#define PLAYER_STACK_SIZE          (CORE_BASIC_STACK_SIZE * 16)


#ifdef DEBUG_OVER_IP_USED
#define IPDEBUG_STACK_SIZE         (CORE_BASIC_STACK_SIZE)
#endif

#ifdef ENABLE_MR_DVR_SERVER
#define RCDB_SERVER_STACK_ARRAY_SIZE       (4)
#define RCDB_SERVER_STACK_SIZE            (CORE_BASIC_STACK_SIZE)
#endif

#ifdef ENABLE_SATCR_SUPPORT
#define SATCR_STACK_SIZE           (CORE_BASIC_STACK_SIZE * 2)
#endif /* ENABLE_SATCR_SUPPORT */

#ifdef ENABLE_VOICE_RECOGNITION
#define RDA_STACK_SIZE           (CORE_BASIC_STACK_SIZE * 16)

#ifdef ENABLE_VOICE_INJECTION
#define INJECTOR_STACK_SIZE         (CORE_BASIC_STACK_SIZE * 2)
#endif /* ENABLE_VOICE_INJECTION */

#endif /* ENABLE_VOICE_RECOGNITION */

/* Util task stack size */
#define UTIL_STACK_SIZE            (CORE_BASIC_STACK_SIZE * 2)

#ifdef ENABLE_OOB_SUPPORT
#define OOB_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 16)
#endif

#ifdef CDB_USED
#define CDB_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 3)
#endif

/*CQ:1922315*/
#ifdef ENABLE_FAST_DEBUG_TRACES
#define FDT_STACK_SIZE              (CORE_BASIC_STACK_SIZE)
#define FDT_STACK_ARRAY_SIZE        (4)
#endif


#ifdef ENABLE_EMD_SUPPORT
#define EMDS_STACK_SIZE            (CORE_BASIC_STACK_SIZE * 4)
#endif/*ENABLE_EMD_SUPPORT*/

#ifdef ENABLE_IFCC_SUPPORT
#define IFCC_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 4)
#endif /* ENABLE_IFCC_SUPPORT */

/* CQ 1288593 : UPNP manager is used for multiple feature switches so one common one
   used to enable it */
#ifdef ENABLE_UPNP_MANAGER
#define UPNP_MGR_STACK_SIZE CORE_BASIC_STACK_SIZE
#endif

/* Frequency Translation Module */
#ifdef ENABLE_FTM_SUPPORT
#define FTM_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 2)
#endif

#ifdef ENABLED_WATER_MARKING_SUPPORT
#define WATERMARK_STACK_SIZE        (CORE_BASIC_STACK_SIZE * 4)
#endif /* ENABLED_WATER_MARKING_SUPPORT */
#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
#define QR_CODE_STACK_SIZE             (CORE_BASIC_STACK_SIZE * 2)
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

#ifdef CDI /* CDI PLATFORM */
/*
 * In CDI, the stack array pointer passed to OSAddTask is not used, so by changing array sizes
 * to 4 bytes we can save approximately 300 KB of memory.Since arrays declared are of ULONG data type
 * thats why we choosen 4 bytes to make it word aligned while declaring arrays.
 *
 *
 * Note: Whenever a new task is added please add it in both if & else part(for CDI & HDI).
 *
 */

#define SVM_STACK_ARRAY_SIZE             (4)
#define PLB_STACK_ARRAY_SIZE             (4)
#define REC_STACK_ARRAY_SIZE             (4)

#ifdef ENABLE_USBCAM_SUPPORT
#define USB_CAM_STACK_ARRAY_SIZE     (4)
#endif


#define DBM_STACK_ARRAY_SIZE             (4)
#define DBM_WDG_STACK_ARRAY_SIZE         (4)
#define MEMFREE_STACK_ARRAY_SIZE         (4)

#define LSD_STACK_ARRAY_SIZE             (4)
#define DLD_STACK_ARRAY_SIZE             (4)
#define T254_STACK_ARRAY_SIZE            (4)
#define POWER_MGR_TASK_STACK_SIZE        (4)
#ifdef ENABLE_SUBT_SUPPORT
#define SUB_STACK_ARRAY_SIZE             (4)
#define SDF_STACK_ARRAY_SIZE             (4)
#endif /* ENABLE_SUBT_SUPPORT */

#define PES_STACK_ARRAY_SIZE             (4)

#ifdef ENABLE_STB_TTXT_SUPPORT
#define TTXT_STACK_ARRAY_SIZE            (4)
#endif /*ENABLE_STB_TTXT_SUPPORT*/

#define RTC_STACK_ARRAY_SIZE             (4)
#define MDM_STACK_ARRAY_SIZE             (4)
#define HUFF_STACK_ARRAY_SIZE            (4)

#ifdef GFXTASK_USED
#define GFX_STACK_ARRAY_SIZE             (4)
#endif

#ifdef GIFTASK_USED
#define GIF_STACK_ARRAY_SIZE             (4)
#endif /* GIFTASK_USED */

#ifdef CMM_USED
#define CMM_STACK_ARRAY_SIZE             (4)
#endif

#ifdef OFS_USED
#define OFS_STACK_ARRAY_SIZE             (4)
#endif

#ifdef FFS_USED
#define FFS_STACK_ARRAY_SIZE             (4)
#endif

#ifdef DSMCC_USED
#define DSM_STACK_ARRAY_SIZE             (4)
#endif

#ifdef HTTPC_USED
#define HTT_STACK_ARRAY_SIZE             (4)
#endif

#ifdef IP_STACK_USED
#define IP_STACK_ARRAY_SIZE              (4)
#define SNMP_STACK_ARRAY_SIZE            (4)
#endif

#define TRG_STACK_ARRAY_SIZE             (4)
#define CRS_STACK_ARRAY_SIZE             (4)
#define CRI_STACK_ARRAY_SIZE             (4)

#ifdef GRAPHICS_DV3_USED
#define OSD_REFRESH_STACK_ARRAY_SIZE     (4)
#endif

#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)
#define PFM_STACK_ARRAY_SIZE             (4)
#endif
#define PLAYER_STACK_ARRAY_SIZE          (4)


#ifdef DEBUG_OVER_IP_USED
#define IPDEBUG_STACK_ARRAY_SIZE         (4)
#endif

#ifdef ENABLE_SATCR_SUPPORT
#define SATCR_STACK_ARRAY_SIZE           (4)
#endif /* ENABLE_SATCR_SUPPORT */

#ifdef ENABLE_FTM_SUPPORT
#define FTM_STACK_ARRAY_SIZE             (4)
#endif

/* Util task stack size */
#define UTIL_STACK_ARRAY_SIZE            (4)

#ifdef ENABLE_OOB_SUPPORT
#define OOB_STACK_ARRAY_SIZE             (4)
#endif

#ifdef CDB_USED
#define CDB_STACK_ARRAY_SIZE             (4)
#endif

#ifdef ENABLE_IFCC_SUPPORT
#define IFCC_STACK_ARRAY_SIZE           (4)
#endif /* ENABLE_IFCC_SUPPORT */

/* CQ 1288593 : UPNP manager is used for multiple feature switches so one common one
   used to enable it */
#ifdef ENABLE_UPNP_MANAGER
#define UPNP_MGR_STACK_ARRAY_SIZE        (4)
#endif

#ifdef ENABLE_VOICE_RECOGNITION
#define RDA_STACK_ARRAY_SIZE          (4)

#ifdef ENABLE_VOICE_INJECTION
#define INJECTION_STACK_ARRAY_SIZE       (4)
#endif /* ENABLE_VOICE_INJECTION */

#endif /* ENABLE_VOICE_RECOGNITION */

#ifdef ENABLED_WATER_MARKING_SUPPORT
#define WATERMARK_STACK_ARRAY_SIZE       (4)
#endif /* ENABLED_WATER_MARKING_SUPPORT */

#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
#define QR_CODE_STACK_ARRAY_SIZE           (4)
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

#else  /* HDI PLATFORM */

#define SVM_STACK_ARRAY_SIZE             SVM_STACK_SIZE
#define PLB_STACK_ARRAY_SIZE             PLB_STACK_SIZE
#define REC_STACK_ARRAY_SIZE             REC_STACK_SIZE


#define DBM_STACK_ARRAY_SIZE             DBM_STACK_SIZE
#define DBM_WDG_STACK_ARRAY_SIZE         DBM_WDG_STACK_SIZE
#define MEMFREE_STACK_ARRAY_SIZE         MEMFREE_STACK_SIZE

#define LSD_STACK_ARRAY_SIZE             LSD_STACK_SIZE
#define DLD_STACK_ARRAY_SIZE             DLD_STACK_SIZE
#define T254_STACK_ARRAY_SIZE            T254_STACK_SIZE
#define POWER_MGR_TASK_STACK_SIZE        POWER_MGR_STACK_SIZE
#ifdef ENABLE_SUBT_SUPPORT
#define SUB_STACK_ARRAY_SIZE             SUB_STACK_SIZE
#define SDF_STACK_ARRAY_SIZE             SDF_STACK_SIZE
#endif /* ENABLE_SUBT_SUPPORT */

#define PES_STACK_ARRAY_SIZE             PES_STACK_SIZE

#ifdef ENABLE_STB_TTXT_SUPPORT
#define TTXT_STACK_ARRAY_SIZE            TTXT_STACK_SIZE
#endif /*ENABLE_STB_TTXT_SUPPORT*/

#define RTC_STACK_ARRAY_SIZE             RTC_STACK_SIZE
#define MDM_STACK_ARRAY_SIZE             MDM_STACK_SIZE
#define HUFF_STACK_ARRAY_SIZE            HUFF_STACK_SIZE

#ifdef GFXTASK_USED
#define GFX_STACK_ARRAY_SIZE             GFX_STACK_SIZE
#endif

#ifdef GIFTASK_USED
#define GIF_STACK_ARRAY_SIZE             GIF_STACK_SIZE
#endif /* GIFTASK_USED */

#ifdef CMM_USED
#define CMM_STACK_ARRAY_SIZE             CMM_STACK_SIZE
#endif

#ifdef OFS_USED
#define OFS_STACK_ARRAY_SIZE             OFS_STACK_SIZE
#endif

#ifdef FFS_USED
#define FFS_STACK_ARRAY_SIZE             FFS_STACK_SIZE
#endif

#ifdef DSMCC_USED
#define DSM_STACK_ARRAY_SIZE             DSM_STACK_SIZE
#endif

#ifdef HTTPC_USED
#define HTT_STACK_ARRAY_SIZE             HTT_STACK_SIZE
#endif

#ifdef IP_STACK_USED
#define IP_STACK_ARRAY_SIZE              IP_STACK_SIZE
#define SNMP_STACK_ARRAY_SIZE            SNMP_STACK_SIZE
#endif

#define TRG_STACK_ARRAY_SIZE             TRG_STACK_SIZE
#define CRS_STACK_ARRAY_SIZE             CRS_STACK_SIZE
#define CRI_STACK_ARRAY_SIZE             CRI_STACK_SIZE

#ifdef GRAPHICS_DV3_USED
#define OSD_REFRESH_STACK_ARRAY_SIZE     OSD_REFRESH_STACK_SIZE
#endif

#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)
#define PFM_STACK_ARRAY_SIZE             PFM_STACK_SIZE
#endif
#define PLAYER_STACK_ARRAY_SIZE          PLAYER_STACK_SIZE


#ifdef DEBUG_OVER_IP_USED
#define IPDEBUG_STACK_ARRAY_SIZE         IPDEBUG_STACK_SIZE
#endif

#ifdef ENABLE_SATCR_SUPPORT
#define SATCR_STACK_ARRAY_SIZE           SATCR_STACK_SIZE
#endif /* ENABLE_SATCR_SUPPORT */

#ifdef ENABLE_FTM_SUPPORT
#define FTM_STACK_ARRAY_SIZE             (FTM_STACK_SIZE)
#endif

/* Util task stack size */
#define UTIL_STACK_ARRAY_SIZE            UTIL_STACK_SIZE

#ifdef ENABLE_OOB_SUPPORT
#define OOB_STACK_ARRAY_SIZE             OOB_STACK_SIZE
#endif

#ifdef CDB_USED
#define CDB_STACK_ARRAY_SIZE             CDB_STACK_SIZE
#endif

#ifdef ENABLE_VOICE_RECOGNITION
#define RDA_STACK_ARRAY_SIZE           RDA_STACK_SIZE

#ifdef ENABLE_VOICE_INJECTION
#define INJECTION_STACK_ARRAY_SIZE       INJECTOR_STACK_SIZE
#endif /* ENABLE_VOICE_INJECTION */
#endif /* ENABLE_VOICE_RECOGNITION */

#ifdef ENABLED_WATER_MARKING_SUPPORT
#define WATERMARK_STACK_ARRAY_SIZE       WATERMARK_STACK_SIZE
#endif /* ENABLED_WATER_MARKING_SUPPORT */

#endif  /* PLATFORM SELECTION */
/***************************************************************************/
/* queues sizes */
/***************************************************************************/

/* Service Monitor */
#define SVMQ_SIZE               (100) /* ZZZZZ. XTV: To be reviewed. 10 in basic Core */

/* Playback Task */
#define PLBQ_SIZE               (20)

/* Record Task */
#define RECQ_SIZE               (20)

/* CRID Resolver Interface Task */
#define CRI_Q_SIZE              (20)

/* CRID Resolver Search Task */
/* This must both be larger than the CR Interface task queue, to
 * limit the number of messages which can be acepted and processed,
 * and still leave room for self-posts */
#ifdef DBMAN_SEMS_DECOUPLE
#define CRS_Q_SIZE              (CRI_Q_SIZE + 5 + 100)    /* To accomodate subtable complete
                                                           * events posted from DBMAN */
#else
#define CRS_Q_SIZE              (CRI_Q_SIZE + 5)
#endif /* DBMAN_SEMS_DECOUPLE */

/* Application */
#define APPQ_SIZE               (250) /* ZZZZZ. XTV: To be reviewed. 100 in basic Core */

/* PSI */
#define DBMQ_SIZE               (200) /* ZZZZZ. XTV: To be reviewed. 110 in basic Core */
#define MFRQ_SIZE               (50)  /* ZZZZZ. XTV: To be reviewed. 20 in basic Core */
                    /* Size has been increased to 50 from 40 to accomodate the large
                       number of unwanted EIT sections (from Driver context) to be freed
                       before posting to DBM context.*/

/* LOW SPEED DATA */
#define LSDQ_SIZE               (40)  /* ZZZZZ. XTV: To be reviewed. 20 in basic Core */

/* Download Task */
#define DLDQ_SIZE               (10)

#ifdef ENABLE_SUBT_SUPPORT
/* Subtitle Tasks */
#ifdef CLOSED_CAPTIONS_USED
#define SUBQ_SIZE               (20) /* Increasing from 10 to 20 */
#else
#define SUBQ_SIZE               (10)
#endif
#define SDFQ_SIZE               (20) /* Increasing from 10 to 20 */
#endif /* ENABLE_SUBT_SUPPORT */

#define PESQ_SIZE               (50)

#ifdef ENABLE_STB_TTXT_SUPPORT
/* Teletext Task queue size */
#define TTXTQ_SIZE             (100)
#endif /*ENABLE_STB_TTXT_SUPPORT*/

#ifdef ENABLE_TTML_SUBTITLES
/* TTML Task queue size */
#define TTMLQ_SIZE             (30)
#endif

/* Modem */
#define MDMQ_SIZE               (10)

/* huffman */
#define HUFFQ_SIZE              (50)

#ifdef GFXTASK_USED
/* GFX - SteveT: needs one msg per image decode, so let's make it bigger than 10 */
#define GFXQ_SIZE               (60)    /* ZZZZZ. XTV: To be reviewed. 30 in basic Core */
#endif

#ifdef GIFTASK_USED
#define  GIFQ_SIZE              (50)
#endif  /* GIFTASK_USED */

#ifdef OFS_USED
/* Object File System */
#ifdef HTTP_OPTIMIZATION
#define OFSQ_SIZE               (125)
#else
#define OFSQ_SIZE               (40)
#endif
#endif

#ifdef DSMCC_USED
/* Object Request Broker */
#define DSMQ_SIZE               (40)    /* ZZZZZ. XTV: To be reviewed. 25 in basic Core */
#endif


/********** CQ755370 *********/
/* Queue size of HTTP Client is increased from 5 to 125 as more than 5 HTTP requests
   has to be handled at any instant in case of sushi bar. */
#ifdef HTTPC_USED
/* HTTP client task */
#define HTTQ_SIZE               (125)
#endif

#ifdef GRAPHICS_DV3_USED
#define OSD_SIZE                (20)
#endif

/* CQ CQ770956 : Increased IP Queue size to 125 for PDL on HDI platform */
/* CQ 880624 : packet loss was observed on Wenzhou Huawei HDI platform when used with
   netfront browser so incresed the default IPQ size instead of too many #ifdefs
   as the count isn't going to impact unless a meesage is posted in to the Queue */
#ifdef IP_STACK_USED
/* IP Queue */
#define IPQ_SIZE                (125)
#endif

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
/* IP Queue */
#define HMC_NWMGRQ_SIZE                (20)
#endif

#ifdef IP_VOD_PLAYER_USED
/* Play From Memory */
#define PFMQ_SIZE               (25)
#endif


#ifdef ENABLE_CAL_SUPPORT
#define CAL_STACK_SIZE           (CORE_BASIC_STACK_SIZE * 16)
#elif defined (IP_REF_SI_CLIENT)
#define RAL_STACK_SIZE           (CORE_BASIC_STACK_SIZE * 16)
#endif

#ifdef PLAYER_USED
/* Player Queue */
#define PLAYERQ_SIZE            (30)
#endif

#ifdef CDB_USED
/* compact database queue size */
#define CDBQ_SIZE               (30)
#endif
#ifdef ENABLE_OOB_SUPPORT
/* OOB queue */
#define OOBQ_SIZE                (30)
#elif defined (ENABLE_CAL_SUPPORT)
/* CAL queue */
#define CALQ_SIZE                (30)
#elif defined (IP_REF_SI_CLIENT)
/* RAL queue */
#define RALQ_SIZE                (30)
#endif

/* Util task queue */
#define UTILQ_SIZE              (30)

#define TRGQ_SIZE               (20)

#ifdef FFS_USED
#define FFS_SIZE                (25)
#endif

#ifdef ENABLE_SATCR_SUPPORT
#define SATCR_SIZE                (20)
#endif /* ENABLE_SATCR_SUPPORT */

/*CQ 1128698*/
/* CQ 1288593 : UPNP manager is used for multiple feature switches so one common one
   used to enable it */
#ifdef ENABLE_UPNP_MANAGER
#define UPNP_MGRQ_SIZE            (30)
#endif

#ifdef ENABLE_EMD_SUPPORT
#define EMDSQ_SIZE            (20)
#endif/*ENABLE_EMD_SUPPORT*/

#ifdef ENABLE_IFCC_SUPPORT
#define IFCCQ_SIZE               (80)
#endif /* ENABLE_IFCC_SUPPORT */

#ifdef ENABLE_FTM_SUPPORT
#define FTMQ_SIZE               (16)
#endif

#ifdef ENABLE_VOICE_RECOGNITION
#define VOICEQ_SIZE               (150)
#endif /* ENABLE_VOICE_RECOGNITION */

#ifdef ENABLED_WATER_MARKING_SUPPORT
#define WATERMARKQ_SIZE               (75)
#endif /* ENABLED_WATER_MARKING_SUPPORT */


#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
#define QR_CODEQ_SIZE               (10)
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

/* CQ 1001713 */
#ifdef ENABLE_BREAKPAD
extern void Breakpad_Init(void);
#endif

/* CQ:999926 */
#ifdef FEATURE_MCHAI_DEBUGGER
extern void initJDWPTask(void);
#endif /* FEATURE_MCHAI_DEBUGGER */


#ifdef ENABLE_IP_MULTI_PROCESS_ENV_SUPPORT
extern void IP_Infra_Init(void);
#endif /* ENABLE_IP_MULTI_PROCESS_ENV_SUPPORT */

/****************************************************************************/
/* Function prototypes for initcore.c */
/****************************************************************************/
extern void InitOSSems(void);
extern void InitOSQueues(void);
extern void InitOSVectors(void);
extern void InitOSTasks(void);
/*CQ:1922315*/
#ifdef ENABLE_FAST_DEBUG_TRACES
extern void initfdtTask(void);
#endif



