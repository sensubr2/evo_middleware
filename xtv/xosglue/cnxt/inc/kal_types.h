/******************************************************************************/
/*                   CONEXANT PROPRIETARY AND CONFIDENTIAL                    */
/*                        SOFTWARE FILE/MODULE HEADER                         */
/*                    Copyright Conexant Systems Inc. 2004                    */
/*                                 Austin, TX                                 */
/*                            All Rights Reserved                             */
/******************************************************************************/
/*
 * Filename:        kal_types.h
 *
 *
 * Description:     Public header file containing type definitions and labels
 *                  shared between the user- and privileged KAL modules.
 *
 *
 * Author:          Dave Wilson
 *
 ******************************************************************************/
/* $Id: kal_types.h,v 1.38, 2005-09-16 14:27:39Z, Ganesh Banghar$
 ******************************************************************************/
 
#ifndef _KAL_TYPES_H_
#define _KAL_TYPES_H_

#include "stbcfg.h"

#ifndef TRUE
#define TRUE   1
#endif

#ifndef FALSE
#define FALSE  0
#endif

/********************/
/* Type definitions */
/********************/
#include <stddef.h>
#include "basetype.h"
#include "status_codes.h"

/*************************/
/* Interrupt identifiers */
/*************************/
#include "int_id.h"

/*******************/
/* Resource Limits */
/*******************/

/* Maximum length of an OS object name string */
#define CNXT_KAL_MAX_OBJ_NAME_LENGTH   16

#define CNXT_KAL_NO_WAIT               0
#define CNXT_KAL_WAIT_FOREVER          ((u_int32)-1)

/* Macro to assign task priority based on RTOS (since UCOS doesn't allow two 
   tasks to have the same priority). */
#define CNXT_KAL_THREAD_PRIO(Prio, UCOS_Prio)                                 \
                                       (((RTOS != UCOS) && (RTOS != UCOS2)) ? \
                                        (Prio) : (UCOS_Prio))

/* Task Priority Limits. The min. value has been set to 1 for uniformity
 * across various RTOS's. Since the uCOS kernel creates an internal idle task 
 * with priority 255 (equivalent to 0 in KAL), and no two threads in uCOS can
 * have the same priority, KAL priority of 0 has been excluded from the valid
 * range of available priorities. All RTOS's that are currently supported
 * theoretically allow thread priorities in the range 0-255 (inclusive).
 */
#define CNXT_KAL_DEFAULT_PRIORITY      64
#define CNXT_KAL_MAX_THREAD_PRIORITY   255
#define CNXT_KAL_MIN_THREAD_PRIORITY   1

/* Note: Default stack size is defined in the software config file */

/* The default pool IDs */
#define CNXT_POOL_ID_DEFAULT_CACHED   (0)
#define CNXT_POOL_ID_DEFAULT_UNCACHED (1)
#define CNXT_POOL_ID_DEFAULT_TILED    (2)

/* Flags indicating memory pool properties */
#define CNXT_POOL_TILED      0x01
#define CNXT_POOL_CONTIGUOUS 0x02
#define CNXT_POOL_UNCACHED   0x04

/* Flags used in memory allocation */
#define CNXT_MEM_ALIGN_4    0x00000002
#define CNXT_MEM_ALIGN_8    0x00000003
#define CNXT_MEM_ALIGN_16   0x00000004
#define CNXT_MEM_ALIGN_32   0x00000005
#define CNXT_MEM_ALIGN_64   0x00000006
#define CNXT_MEM_ALIGN_128  0x00000007
#define CNXT_MEM_ALIGN_256  0x00000008
#define CNXT_MEM_ALIGN_512  0x00000009
#define CNXT_MEM_ALIGN_1024 0x0000000A

/* Default memory allocation alignment */
#define CNXT_MEM_ALIGN_DEFAULT CNXT_MEM_ALIGN_4

/* Default memory allocation flags */
#define CNXT_MEM_DEFAULT CNXT_MEM_ALIGN_DEFAULT

/* Mask used to extract alignment from flags. */
#define CNXT_MEM_ALIGN_MASK 0x0000000F

/****************************************/
/* Assorted object and type definitions */
/****************************************/

/* Object identifiers */
typedef u_int32        CNXT_QUEUE_ID;
typedef u_int32        CNXT_THREAD_ID;
typedef u_int32        CNXT_SEM_ID;
typedef u_int32        CNXT_POOL_ID;
typedef u_int16        CNXT_EVENTS;
typedef u_int32        CNXT_TICK_ID;
typedef u_int32        CNXT_TIMER_ID;
typedef bool           CNXT_CRIT_STATE;

typedef enum
{
  CNXT_CB_LOW_PRIORITY,
  CNXT_CB_LOW_PRIORITY_NO_BLOCK,
  CNXT_CB_HIGH_PRIORITY,
  CNXT_CB_HIGH_PRIORITY_NO_BLOCK,
  CNXT_CB_PRIORITY_LAST = CNXT_CB_HIGH_PRIORITY_NO_BLOCK
} CNXT_KAL_CB_PRIORITY;

/* Function pointer types */
typedef void        (*PFNTHREAD)(int, void **);
typedef CNXT_STATUS (*PFNISR)(u_int32, bool);
typedef void        (*PFNTICKFUNC)(CNXT_TICK_ID, void *);
typedef void        (*PFNTIMERFUNC)(CNXT_TIMER_ID, void *);
typedef void        (*PFNTHREADCALLBACK)(u_int32, u_int32, void *);

typedef struct
{
   bool          bRunning; 
   u_int32       uFlags;
   PFNTICKFUNC   pfnCallback;
   void          *pUserData;
   char          szName[CNXT_KAL_MAX_OBJ_NAME_LENGTH];
} CNXT_TICK_INFO;

/*****************/
/* Useful Macros */
/*****************/

#ifndef max
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif

#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

/*****************************/
/*****************************/
/** Trace and Error Logging **/
/*****************************/
/*****************************/

/* Flag indicating a fatal error - top bit of error_num */
#define CNXT_ERROR_FATAL              0x80000000
#define CNXT_ERROR_WARNING            0x00000000

/* Flags for trace levels */
#define CNXT_TRACE_MASK_MODULE        0x0FFFFFFF
#define CNXT_TRACE_MASK_LEVEL         0x70000000
#define CNXT_TRACE_MASK_TIMESTAMP     0x80000000
        
#define CNXT_TRACE_LEVEL_NEVER        0x00000000
#define CNXT_TRACE_LEVEL_1            0x10000000
#define CNXT_TRACE_LEVEL_2            0x20000000
#define CNXT_TRACE_LEVEL_3            0x30000000
#define CNXT_TRACE_LEVEL_4            0x40000000
#define CNXT_TRACE_LEVEL_5            0x50000000
#define CNXT_TRACE_LEVEL_6            0x60000000
#define CNXT_TRACE_LEVEL_ALWAYS       0x70000000

/* Disable the timestamp */
#define CNXT_TRACE_NO_TIMESTAMP       0x80000000

/* Driver module identifiers */
#define CNXT_TRACE_ANALOG_TV          0x00000001
#define CNXT_TRACE_ATA                0x00000002
#define CNXT_TRACE_AUDIO              0x00000003
#define CNXT_TRACE_CA                 0x00000004
#define CNXT_TRACE_CABLE_MODEM        0x00000005
#define CNXT_TRACE_CBUF               0x00000006
#define CNXT_TRACE_CCHANGE            0x00000007
#define CNXT_TRACE_CLK_REC            0x00000008
#define CNXT_TRACE_CLOSED_CAPTION     0x00000009
#define CNXT_TRACE_COMMON_INTERFACE   0x0000000A
#define CNXT_TRACE_CONFIG_MGR         0x0000000B
#define CNXT_TRACE_DEINTERLACER       0x0000000C
#define CNXT_TRACE_DEMO               0x0000000D
#define CNXT_TRACE_DEMOD              0x0000000E
#define CNXT_TRACE_DEMOD_SATELLITE    0x0000000F
#define CNXT_TRACE_DEMOD_CABLE        0x00000010
#define CNXT_TRACE_DEMOD_TERRESTRIAL  0x00000011
#define CNXT_TRACE_DEMOD_OTHER        0x00000012
#define CNXT_TRACE_DEMUX              0x00000013
#define CNXT_TRACE_DRM                0x00000014
#define CNXT_TRACE_DVBLIB             0x00000015
#define CNXT_TRACE_PVR_SYSTEM         0x00000016
#define CNXT_TRACE_PVR_REC            0x00000017
#define CNXT_TRACE_PVR_PLAY           0x00000018
#define CNXT_TRACE_EEPROM             0x00000019
#define CNXT_TRACE_ENCRYPT            0x0000001A
#define CNXT_TRACE_ETHERNET           0x0000001B
#define CNXT_TRACE_FILE_SYSTEM        0x0000001C
#define CNXT_TRACE_FLASH              0x0000001D
#define CNXT_TRACE_GPIO               0x0000001E
#define CNXT_TRACE_GRAPHICS           0x0000001F
#define CNXT_TRACE_GRAPHICS_HELPER    0x00000020
#define CNXT_TRACE_HANDLE             0x00000021
#define CNXT_TRACE_HSDP               0x00000022
#define CNXT_TRACE_HWLIB              0x00000023
#define CNXT_TRACE_I2C                0x00000024
#define CNXT_TRACE_IMAGE              0x00000025
#define CNXT_TRACE_IOLIB              0x00000026
#define CNXT_TRACE_JPEG               0x00000027
#define CNXT_TRACE_KAL                0x00000028
#define CNXT_TRACE_MEMMOVE            0x00000029
#define CNXT_TRACE_MODEM              0x0000002A
#define CNXT_TRACE_NETWORK            0x0000002B
#define CNXT_TRACE_PCM                0x0000002C
#define CNXT_TRACE_PLL                0x0000002D
#define CNXT_TRACE_PNG                0x0000002E
#define CNXT_TRACE_POWER              0x0000002F
#define CNXT_TRACE_TEMPLATE           0x00000030
#define CNXT_TRACE_PANEL_BUTTONS      0x00000031
#define CNXT_TRACE_PANEL_LCDS         0x00000032
#define CNXT_TRACE_PANEL_LEDS         0x00000033
#define CNXT_TRACE_REMOTE_CTL         0x00000034
#define CNXT_TRACE_RF_MOD             0x00000035
#define CNXT_TRACE_REAL_TIME_CLOCK    0x00000036
#define CNXT_TRACE_SCART              0x00000037
#define CNXT_TRACE_SERIAL             0x00000038
#define CNXT_TRACE_SMARTCARD          0x00000039
#define CNXT_TRACE_SOAR               0x0000003A
#define CNXT_TRACE_STARTUP            0x0000003B
#define CNXT_TRACE_SVCLIST_DTV        0x0000003C
#define CNXT_TRACE_SVCLIST_DVB        0x0000003D
#define CNXT_TRACE_TELETEXT           0x0000003E
#define CNXT_TRACE_TVENC              0x0000003F
#define CNXT_TRACE_VIDEO              0x00000040
#define CNXT_TRACE_TSROUTE            0x00000041
#define CNXT_TRACE_AVS                0x00000042
#define CNXT_TRACE_DEMUX_CLKREC       0x00000043
#define CNXT_TRACE_UI_CONTROLS        0x00000044
#define CNXT_TRACE_DMA                0x00000045
#define CNXT_TRACE_TRICKMODE          0x00000046
#define CNXT_TRACE_CC                 0x00000047
#define CNXT_TRACE_MIPIDLE            0x00000048
#define CNXT_TRACE_CRYPTO             0x00000049
#define CNXT_TRACE_CI                 0x0000004A       /* For CableCard Interface*/
#define CNXT_TRACE_IMGPORT            0x0000004B
#define CNXT_TRACE_EXTXPRT            0x0000004C

/* Additional defines for CM traces */
#define CNXT_TRACE_CABLE_MODEM_MUX    CNXT_TRACE_CABLE_MODEM
#define CNXT_TRACE_TSTHOSTIF          CNXT_TRACE_CABLE_MODEM

/* Additional IDs for application and middleware use */
#define CNXT_TRACE_MIDDLEWARE         0x00000050
#define CNXT_TRACE_CONTROL_TASK       0x00000051
#define CNXT_TRACE_APPLICATION        0x00000052
#define CNXT_TRACE_TEST               0x00000053

/* IDs for middleware adaptation drivers */
#define CNXT_TRACE_MWARE_AUDIO        0x00000060
#define CNXT_TRACE_MWARE_VIDEO        0x00000061
#define CNXT_TRACE_MWARE_DEMOD        0x00000062
#define CNXT_TRACE_MWARE_DEMUX        0x00000063
#define CNXT_TRACE_MWARE_CONTROL      0x00000064
#define CNXT_TRACE_MWARE_NVRAM        0x00000065
#define CNXT_TRACE_MWARE_BUTTONS      0x00000066
#define CNXT_TRACE_MWARE_LEDS         0x00000067
#define CNXT_TRACE_MWARE_REMOTE_CTL   0x00000068
#define CNXT_TRACE_MWARE_IMAGE        0x00000069
#define CNXT_TRACE_MWARE_OSD          0x0000006A
#define CNXT_TRACE_MWARE_MODEM        0x0000006B
#define CNXT_TRACE_MWARE_SERIAL       0x0000006C
#define CNXT_TRACE_MWARE_LOADER       0x0000006D
#define CNXT_TRACE_MWARE_AV_CONTROL   0x0000006E
#define CNXT_TRACE_MWARE_RF_MOD       0x0000006F
#define CNXT_TRACE_MWARE_TVENC        0x00000070
#define CNXT_TRACE_MWARE_CA           0x00000071
#define CNXT_TRACE_MWARE_PVR          0x00000072

/* IDs between CNXT_TRACE_USER and CNXT_TRACE_MAX are free for use by customer 
   applications */
#define CNXT_TRACE_USER               0x00000078

/* The upper supported value of a trace module identifier. Make sure that
   there are no trace IDs defined above this value since it is used to 
   determine the amount of storage required for trace flags! */
#define CNXT_TRACE_MAX                0x0000007F 

/* ID indicating that message should be displayed regardless of the 
   modules which are currently enabled. */
#define CNXT_TRACE_ANY                0x00000000


/* Trace message color codes */

#define CNXT_TRACE_FG_LIGHT_BLUE            "\033[1;34m"
#define CNXT_TRACE_FG_LIGHT_GREEN           "\033[1;32m"
#define CNXT_TRACE_FG_LIGHT_CYAN            "\033[1;36m"
#define CNXT_TRACE_FG_LIGHT_RED             "\033[1;31m"
#define CNXT_TRACE_FG_WHITE                 "\033[1;37m"
#define CNXT_TRACE_FG_NORMAL                CNXT_TRACE_FG_WHITE
#define CNXT_TRACE_BG_GRAY                  "\033[0;47m"
#define CNXT_TRACE_BG_BLACK                 "\033[0;40m"

/* The number of 32bit words needed to store our trace flags */
#define CNXT_TRACE_FLAGS_WORDS ((CNXT_TRACE_MAX+31)/32)

/* Data structure used to store trace flags */
typedef struct 
{
   u_int32 Flags[CNXT_TRACE_FLAGS_WORDS];
} CNXT_TRACE_FLAGS;

#endif /* _KAL_TYPES_H_ */

/******************************************************************************
 * Modifications:
 * $Log: 
 *  39   mpeg      1.38        9/16/2005 9:27:39 AM   Ganesh Banghar  CR(s) 
 *        15347 : added driver trace flag for external transport capture 
 *        driver.
 *  38   mpeg      1.37        8/31/2005 5:27:20 AM   Ofer Senderovitz CR(s) 
 *        15475 : Add twmo more TRACE defines for the CM
 *  37   mpeg      1.36        8/23/2005 11:57:24 AM  Ganesh Banghar  CR(s) 
 *        15347 : added trace definiton required by the image port driver 
 *        module for debug trace.
 *  36   mpeg      1.35        8/16/2005 8:19:24 PM   Moshe Yehushua  CR(s) 
 *        15172 : Added CNXT_TRACE_CI for CableCard
 *  35   mpeg      1.34        7/1/2005 7:13:07 PM    James Minor     CR(s) 
 *        14878 : Added trace type for CRYPTO driver.
 *  34   mpeg      1.33        6/1/2005 11:09:31 AM   Kunal Shah      CR(s) 
 *        14110 : Added definition for Mipidle trace
 *  33   mpeg      1.32        2/17/2005 11:43:16 AM  Veena Gondhalekar CR(s) 
 *        13048 : Changed the value of CNXT_KAL_MIN_THREAD_PRIORITY to 1 (from 
 *        0) for uniformity across RTOS's. uCOS does not allow a thread with 
 *        KAL priority 0 since it is used by the kernel.
 *  32   mpeg      1.31        2/3/2005 11:22:51 AM   LinLin Gao      CR(s) 
 *        12900 : Renamed CNXT_TRACE_MWARE_SCART TO 
 *        CNXT_TRACE_MWARE_AV_CONTROL.
 *  31   mpeg      1.30        1/25/2005 10:41:04 AM  Tina Zhang      CR(s) 
 *        12798 : Added #define CNXT_TRACE_CC
 *  30   mpeg      1.29        1/21/2005 2:03:17 PM   Larry Wang      CR(s) 
 *        12746 : Add definition of CNXT_TRACE_MWARE_PVR.
 *  29   mpeg      1.28        1/19/2005 2:53:06 PM   Dave Wilson     CR(s) 
 *        12657 : Added a block of trace module identifiers for middleware 
 *        drivers.
 *  28   mpeg      1.27        1/5/2005 11:00:30 AM   Tim White       CR(s) 
 *        12390 : Add DMA & TrickMode trace hooks.
 *        
 *  27   mpeg      1.26        12/22/2004 2:13:29 PM  Miles Bintz     CR(s) 
 *        12277 : removed const qualifier from szName member of KAL_TICK 
 *        structure
 *  26   mpeg      1.25        12/15/2004 4:43:51 PM  Veena Gondhalekar CR(s) 
 *        12154 12155 : Added macro CNXT_KAL_THREAD_PRIO that assigns a 
 *        different thread priority based on whether the underlying RTOS is 
 *        uCOS or not.
 *  25   mpeg      1.24        12/9/2004 12:57:47 PM  Veena Gondhalekar CR(s) 
 *        11872 11873 : Changed value of CNXT_KAL_MAX_THREAD_PRIORITY to 255 
 *        (from 239), per change to API.
 *  24   mpeg      1.23        11/22/2004 11:40:06 AM Dave Wilson     CR(s) 
 *        11776 11775 : Added new trace module identifier 
 *        CNXT_TRACE_UI_CONTROLS.
 *  23   mpeg      1.22        10/11/2004 8:07:33 PM  Billy Jackman   CR(s) 
 *        10245 9960 : Use new model of int_register/int_deregister and 
 *        centralized chaining.
 *        
 *        Use CNXT_STATUS instead of CNXT_KAL_STATUS.
 *  22   mpeg      1.21        9/28/2004 11:59:18 AM  Ganesh Banghar  CR(s) 
 *        9860 : added debug module option #define CNXT_TRACE_DEMUX_CLKREC     
 *          0x00000043
 *        
 *  21   mpeg      1.20        8/9/2004 5:53:22 PM    Dave Wilson     CR(s) 
 *        10027 : Added 2 more priority levels to CNXT_KAL_CB_PRIORITY. These 
 *        are intended for non-blocking use within drivers and should help 
 *        reduce the possibility of deadlocks.
 *  20   mpeg      1.19        8/3/2004 11:32:39 AM   Xin Golden      CR(s) 
 *        9809 : added kal trace type for avs driver.
 *  19   mpeg      1.18        8/2/2004 10:01:43 AM   Dave Wilson     CR(s) 
 *        9921 : Changed to use new common return code type CNXT_STATUS.
 *  18   mpeg      1.17        7/26/2004 12:50:39 PM  Joe Kroesche    CR(s) 
 *        9839 : added trace ID for tsroute driver
 *  17   mpeg      1.16        5/28/2004 11:12:15 AM  Dave Wilson     CR(s) 
 *        9277 : Added definition of CNXT_POOL_ID_DEFAULT_TILED
 *  16   mpeg      1.15        5/21/2004 4:09:46 PM   Dave Wilson     CR(s) 
 *        9262 : Reworked memory flags to make cacheability a property of the 
 *        pool rather than the individual allocation.
 *  15   mpeg      1.14        5/20/2004 2:51:29 PM   Dave Wilson     CR(s) 
 *        9220 : Added trace module identifiers for LEDs and LCD panel drivers.
 *  14   mpeg      1.13        5/18/2004 2:30:51 PM   Dave Wilson     CR(s) 
 *        9181 : Updated trace flags to match new definitions.
 *  13   mpeg      1.12        5/14/2004 3:47:05 PM   Dave Wilson     CR(s) 
 *        8694 : Removed return code from PFNTHREADCALLBACK function pointer 
 *        type.
 *  12   mpeg      1.11        4/9/2004 4:45:14 PM    Dave Wilson     CR(s) 
 *        8821 : Removed offlevel ISR function prototype (no longer required).
 *  11   mpeg      1.10        4/8/2004 2:32:36 PM    Dave Wilson     CR(s) 
 *        8810 : Removed CNXT_KAL_DEFAULT_STACK_SIZE since this is found in the
 *         software config file.
 *        Added CNXT_KAL_INT_HANDLED and CNXT_KAL_INT_NOT_HANDLED and changed 
 *        PFNISR to return CNXT_KAL_STATUS.
 *  10   mpeg      1.9         4/7/2004 10:42:21 PM   Joe Kroesche    CR(s) 
 *        8697 : added default stack size
 *  9    mpeg      1.8         3/29/2004 6:56:38 PM   Joe Kroesche    CR(s) 
 *        8697 : added CNXT_TIMER_ID, needed for rtos\nup\kal to build
 *  8    mpeg      1.7         3/29/2004 9:27:11 AM   Dave Wilson     CR(s) 
 *        8694 : Added types related to new centralized callback mechanism.
 *  7    mpeg      1.6         2/27/2004 5:24:28 PM   Xin Golden      CR(s) 
 *        8290 : modified memory pool id types and kal return code.
 *  6    mpeg      1.5         2/17/2004 5:06:07 PM   Xin Golden      CR(s) 
 *        8290 : removed definitions which are now defined in swconfig.cfg.
 *  5    mpeg      1.4         2/17/2004 4:22:29 PM   Dave Wilson     CR(s) 
 *        8260 : Minor corrections as a result of actually running the header 
 *        through a compiler.
 *  4    mpeg      1.3         2/12/2004 3:31:46 PM   Billy Jackman   CR(s) 
 *        8405 : Modified to allow compile to succeed.  Altered names and 
 *        format to match coding standards.
 *  3    mpeg      1.2         2/9/2004 5:19:44 PM    Dave Wilson     CR(s) 
 *        8260 : Removed a self-referencing include line
 *        Corrected the callback function type for tick timers.
 *        
 *  2    mpeg      1.1         1/22/2004 5:18:02 PM   Dave Wilson     CR(s) 
 *        8260 : Modifications as a result of writing VM Driver Design 
 *        Guidelines document.
 *        
 *  1    mpeg      1.0         1/21/2004 3:27:18 PM   Dave Wilson     CR(s) 
 *        8260 : Data types and labels used by the user- and kernel-KAL modules
 * $ 
 ******************************************************************************/


