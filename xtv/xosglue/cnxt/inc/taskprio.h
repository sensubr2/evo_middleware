/******************************************************************************/
/*                   CONEXANT PROPRIETARY AND CONFIDENTIAL                    */
/*                        SOFTWARE FILE/MODULE HEADER                         */
/*                    Copyright Conexant Systems Inc. 2004                    */
/*                            All Rights Reserved                             */
/******************************************************************************/
/*
 * Filename:        taskprio.h
 *
 *
 * Description:     Public header file containing task names and priority definitions
 *
 *
 * Author:          Xin Golden
 *
 ******************************************************************************/
/* $Id: taskprio.h,v 1.31, 2005-10-09 11:41:49Z, Dave Wilson$
 ******************************************************************************/

#ifndef _TASKPRIO_H_
#define _TASKPRIO_H_

/* NDS Reserved Priorities (KAL style, not UCOS style) in uCOS Kernel 2 */
/* Reserved:  UCOS 0-7     = KAL 248-255 */
/* Reserved:  UCOS 24-31   = KAL 224-231 */
/* Reserved:  UCOS 40-47   = KAL 208-215 */
/* Reserved:  UCOS 56-71   = KAL 184-199 */
/* Reserved:  UCOS 88-111  = KAL 144-167 */
/* Reserved:  UCOS 128-175 = KAL 80-127  */
/* Reserved:  UCOS 192-231 = KAL 24-63   */
/* Reserved:  UCOS 240-255 = KAL 0-15    */

/* Available:                KAL 232-246 */
/* Available:                KAL 216-223 */
/* Available:                KAL 200-207 */
/* Available:                KAL 168-183 */
/* Available:                KAL 128-143 */
/* Available:                KAL 64-79   */
/* Available:                KAL 16-23   */


/* Priorities reserved for application use in uCOS */
#define APP_RESERVED_PRIO_10                 243
#define APP_RESERVED_PRIO_9                  242
#define APP_RESERVED_PRIO_8                  241
#define APP_RESERVED_PRIO_7                  238
#define APP_RESERVED_PRIO_6                  234
#define APP_RESERVED_PRIO_5                  201
#define APP_RESERVED_PRIO_4                  177
#define APP_RESERVED_PRIO_3                  172
#define APP_RESERVED_PRIO_2                  138
#define APP_RESERVED_PRIO_1                  137
#define APP_RESERVED_PRIO_0                  136

/* Priority used for uCOS root task */
#define ROOT_THREAD_PRIORITY                 71

/* ************** */
/*    !!NOTE!!    */
/* ************** */
/* Since uCOS requires task priorities to be unique, if any more
 * priority definitions are added, care should be taken that they
 * are unique i.e. no two tasks (that could run at the same time)
 * should have the same priority values for uCOS, including the 
 * values assigned to the APP_RESERVED_PRIO_N constants above.
 *
 * The uCOS priority value is the second parameter of the macro -
 * CNXT_KAL_THREAD_PRIO(non_uCOSPrio, uCOSPrio) used below
 */

/* Priorities used for KalTest threads */
#define PRIO_TASK1_PRIORITY                  CNXT_KAL_THREAD_PRIO(CNXT_KAL_MIN_THREAD_PRIORITY,   \
                                                                  APP_RESERVED_PRIO_1)
#define PRIO_TASK2_PRIORITY                  CNXT_KAL_THREAD_PRIO(CNXT_KAL_MIN_THREAD_PRIORITY+1, \
                                                                  APP_RESERVED_PRIO_2)
#define QU_TASK_PRIORITY                     CNXT_KAL_THREAD_PRIO(CNXT_KAL_MIN_THREAD_PRIORITY,   \
                                                                  APP_RESERVED_PRIO_3)
#define CONF_TASK_PRIORITY                   CNXT_KAL_THREAD_PRIO(CNXT_KAL_MIN_THREAD_PRIORITY,   \
                                                                  APP_RESERVED_PRIO_6)
#define SLEEP_TASK_PRIORITY                  CNXT_KAL_THREAD_PRIO((CNXT_KAL_DEFAULT_PRIORITY+5),  \
                                                                  APP_RESERVED_PRIO_6)

/* Priority used for TestHarness thread */
#define TESTH_TASK_PRIORITY                  CNXT_KAL_THREAD_PRIO((CNXT_KAL_DEFAULT_PRIORITY+5), \
                                                                  (APP_RESERVED_PRIO_4))

/* NDSCore HDI Task (NDSCore only) */
#define HDI_TASK_NAME                        "HDIINT"
#define HDI_TASK_PRIORITY                    CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, \
                                                                  APP_RESERVED_PRIO_9)
#define HDI_TASK_STACK_SIZE                  0x1000

/* SCART controller polling task (NB: Duplicate of NDSCore ID for now!) */
#define SCRT_TASK_NAME                        "SCART"
#define SCRT_TASK_PRIORITY                    CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, \
                                                                   APP_RESERVED_PRIO_9)
#define SCRT_TASK_STACK_SIZE                  0x1000

/*NDS CA Task priorities */
#define NDSC_TASK_PRIORITY                   CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 129)
#define NDSCAM_TASK_PRIORITY                 CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 135)

/* NDSCore OSD Fade Task (NDSCore only) */        
/* Needs to run very timely, but doesn't do much */
#define OSFT_TASK_NAME                       "OSFT"
#define OSFT_TASK_PRIORITY                   CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, APP_RESERVED_PRIO_8)
#define OSFT_TASK_STACK_SIZE                 0x0600

/* The following are for NDS ICAM related tasks (these and the above are NOT used at the same time!!) */ 
/*
 * The priority of the NDS tasks are in the 200+ range going to
 * 218.  The NDS task is the task that feeds these NDS tasks inside
 * the verifier with new ECM and EMM packets.  It *has* to be at
 * at least the priority of the NDS tasks to ensure the latency
 * is kept to a minimum to avoid buffer overflow for both the
 * ECM's and EMM's.  Do not change the priority of this task.  It
 * is a well-formed non-premptive queue driven task.
 */

#define  NDS_ICAM_TASK_NAME                  "NDS"
#define  NDS_ICAM_TASK_PRIORITY              CNXT_KAL_THREAD_PRIO(220, 60)
#define  NDS_ICAM_TASK_STACK_SIZE            0x0800

/* 
 * The NDS Smart Card Task supplies Smart Card events to the other 
 * NDS tasks. This task cannot wait for too long. So this task has to be higher
 * than other system tasks 
 */
#define NSCT_ICAM_TASK_NAME                  "NSCT"
#define NSCT_ICAM_TASK_PRIORITY              CNXT_KAL_THREAD_PRIO((CNXT_KAL_DEFAULT_PRIORITY+11), 56)
#define NSCT_ICAM_TASK_STACK_SIZE            0x0800


#define SATA_THREAD_PRIORITY                 CNXT_KAL_THREAD_PRIO((CNXT_KAL_DEFAULT_PRIORITY+15), 247)
#define SATA_STACK_SIZE                      (1024*6)

#define PATA_THREAD_PRIORITY                 CNXT_KAL_THREAD_PRIO((CNXT_KAL_DEFAULT_PRIORITY+15), 240)
#define PATA_STACK_SIZE                      (1024*6)

/* Callback Thread Priority High Priority, No Block */
#define CBHINB_THREAD_PRIORITY               CNXT_KAL_THREAD_PRIO((CNXT_KAL_DEFAULT_PRIORITY+20), 239)
/* Callback Thread Priority High Priority */
#define CBHI_THREAD_PRIORITY                 CNXT_KAL_THREAD_PRIO((CNXT_KAL_DEFAULT_PRIORITY+20), 237)

#define UI_CONTROLS_NOTIFY_THREAD_PRIORITY   CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 223)
#define UI_CONTROLS_NOTIFY_THREAD_STACK_SIZE (1024*5)

#define DMX_UCODEEVT_THREAD_NAME             "DMX_T"
#define DMX_UCODEEVT_THREAD_PRIORITY         CNXT_KAL_THREAD_PRIO((CNXT_KAL_DEFAULT_PRIORITY+25), 222)
#define DMX_UCODEEVT_THREAD_STACK_SIZE       (1024*5)

#define IOLIB_NOKALCB_THREAD_PRIORITY        CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 221)
#define IOLIB_STACK_SIZE                     (1024*6)

#define UI_CONTROLS_NOKALCB_THREAD_PRIORITY  CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 220)
#define UI_CONTROLS_STACK_SIZE               (1024*6)

#define AUDIO_NOKALCB_THREAD_PRIORITY        CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 219)
#define AUDIO_STACK_SIZE                     (1024*6)

#define DEMOD_NOKALCB_THREAD_PRIORITY        CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 218)
#define DEMOD_STACK_SIZE                     (1024*6)

#define PCM_NOKALCB_THREAD_PRIORITY          CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 217)
#define PCM_STACK_SIZE                       (1024*6)

#define PHANTOM_ACQT_TASK_PRIORITY           CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 181)
#define PHANTOM_ACQT_TASK_STACK_SIZE         CNXT_KAL_DEFAULT_STACK_SIZE

#define MUSTANG_ACQT_TASK_PRIORITY           CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 180)
#define MUSTANG_ACQT_TASK_STACK_SIZE         CNXT_KAL_DEFAULT_STACK_SIZE

/* Callback Thread Priority Low Priority, No Block */
#define CBLONB_THREAD_PRIORITY               CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 179)
/* Callback Thread Priority Low Priority */
#define CBLO_THREAD_PRIORITY                 CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 178)

#define FTIR_THREAD_NAME                     "FTIR"
#define FTIR_THREAD_PRIORITY                 CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 176)
#define FTIR_THREAD_STACK_SIZE               CNXT_KAL_DEFAULT_STACK_SIZE

#define BKIR_THREAD_NAME                     "BKIR"
#define BKIR_THREAD_PRIORITY                 CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 175)
#define BKIR_THREAD_STACK_SIZE               CNXT_KAL_DEFAULT_STACK_SIZE

#define HDCP_THREAD_NAME                     "HDCP"
#define HDCP_THREAD_PRIORITY                 CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 174)
#define HDCP_THREAD_STACK_SIZE               0x0600

#define QDTV_STARTUP_THREAD_NAME             "QDTV"
#define QDTV_STARTUP_THREAD_PRIORITY         CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 173)
#define QDTV_STACK_SIZE                      (1024*8)

/* XCTL share same priority with QDTV */
#define CXTV_CTRL_THREAD_NAME                "XCTL"
#define CXTV_CTRL_THREAD_PRIORITY            CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 173)
#define CXTV_CTRL_THREAD_STACK_SIZE          (12*1024)

#define DVBLIB_THREAD_PRIORITY               CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 171)

#define TRICKMODE_THREAD_PRIORITY            CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 170)
#define TRICKMODE_STACK_SIZE                 CNXT_KAL_DEFAULT_STACK_SIZE

#define SVCLIST_DVB_THREAD_PRIORITY          CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 169)
#define SVCLIST_DVB_STACK_SIZE               (1024*6)

#define ACQT_TASK_PRIORITY                   CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 168)
#define ACQT_TASK_STACK_SIZE                 CNXT_KAL_DEFAULT_STACK_SIZE

#define CXTV_THREAD_STARTUP_NAME             "XTVM"
#define CXTV_THREAD_STARTUP_PRIORITY         CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 143)
#define CXTV_THREAD_STARTUP_STACK_SIZE       CNXT_KAL_DEFAULT_STACK_SIZE

#define CHMD_TASK_NAME                       "CHMD"
#define CHMD_TASK_PRIORITY                   CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 142)
#define CHMD_TASK_STACK_SIZE                 CNXT_KAL_DEFAULT_STACK_SIZE

#define QDTV_THREAD0_PRIORITY                CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 141)
#define QDTV_THREAD1_PRIORITY                CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 140)

#define ISRH_THREAD_NAME                     "ISRH"
#define ISRH_THREAD_PRIORITY                 CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 139)
#define ISRH_THREAD_STACK_SIZE               (1024*5)

/* The following are reserved for a TBD USB Stack */
#define USB_RESERVED_0_THREAD_PRIORITY       CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 133)
#define USB_RESERVED_1_THREAD_PRIORITY       CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 132)
#define USB_RESERVED_2_THREAD_PRIORITY       CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 131)
#define USB_RESERVED_3_THREAD_PRIORITY       CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 130)

#define MIPIDLE_THREAD_NAME                  "MIP "
#define MIPIDLE_THREAD_PRIORITY              CNXT_KAL_THREAD_PRIO(CNXT_KAL_MIN_THREAD_PRIORITY, 1)
#define MIPIDLE_THREAD_STACK_SIZE            0x0400

#define HDMI_THREAD_NAME                     "HDMI"
#define HDMI_THREAD_PRIORITY                 CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 75)
#define HDMI_THREAD_STACK_SIZE               0x0600

#define USBTX_THREAD_NAME                    "USBT"
#define USBTX_THREAD_PRIORITY                 CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 74)
#define USBTX_THREAD_STACK_SIZE               CNXT_KAL_DEFAULT_STACK_SIZE

#define USBRX_THREAD_NAME                    "USBR"
#define USBRX_THREAD_PRIORITY                 CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 73)
#define USBRX_THREAD_STACK_SIZE               CNXT_KAL_DEFAULT_STACK_SIZE

#define REMOTE_THREAD_NAME                    "REMOTE"
#define REMOTE_NOKALCB_THREAD_PRIORITY        CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 72)
#define REMOTE_THREAD_STACK_SIZE              CNXT_KAL_DEFAULT_STACK_SIZE

#define CLEN_THREAD_NAME                     "CLEN"
#define CLEN_THREAD_PRIORITY                 CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 134)
#define CLEN_THREAD_STACK_SIZE               0x0400

#define STCK_THREAD_NAME                     "STCK"
#define STCK_THREAD_PRIORITY                 CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 20)
#define STCK_THREAD_STACK_SIZE               (1024*5)


/********************************************************************** 
   These priorities are used exclusively for the testh,
   they are normally priorities reserved for NDS and 
   SHOULD NEVER be used in production code other than
   the test harness.
   If used, always use the following comment in your
   code:                                                 */
/*The thread priorities TESTH_ONLY_THREAD_PRIOX are for exclusive use by the testh.
  These are NDS reserved priorities. */

#define TESTH_ONLY_THREAD_PRIO0             CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 235)
#define TESTH_ONLY_THREAD_PRIO1             CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 205)
#define TESTH_ONLY_THREAD_PRIO2             CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 204)
#define TESTH_ONLY_THREAD_PRIO3             CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 203)
#define TESTH_ONLY_THREAD_PRIO4             CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 202)
#define TESTH_ONLY_THREAD_PRIO5             CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 244)
#define TESTH_ONLY_THREAD_PRIO6             CNXT_KAL_THREAD_PRIO(CNXT_KAL_DEFAULT_PRIORITY, 245)

/*This macro can be used to get a different priority when spawing threads from inside
  a loop, where a is the loop count.*/
#define TESTH_ONLY_GET_THREAD_PRIO(a) (a == 0) ? TESTH_ONLY_THREAD_PRIO0 : \
                                      (a == 1) ? TESTH_ONLY_THREAD_PRIO1 : \
                                      (a == 2) ? TESTH_ONLY_THREAD_PRIO2 : \
                                      (a == 3) ? TESTH_ONLY_THREAD_PRIO3 : \
                                      (a == 4) ? TESTH_ONLY_THREAD_PRIO4 : \
                                      (a == 5) ? TESTH_ONLY_THREAD_PRIO5 : \
                                                 TESTH_ONLY_THREAD_PRIO6

/* CABLE MODEM */

/* CM_MUX - Cable Modem Packet MUX/DEMUX */
/* (Note: so far, i have not investigated using smaller stack sizes - D.M.)  */

/* Also note the relationship in the CM_MUX priorities (except for the */
/* debug print task) should be maintained.                             */
#define CM_MUX_BASE_PRIORITY        CNXT_KAL_DEFAULT_PRIORITY
#define CM_MUX_DEFAULT_STACK_SIZE   5120

/* This task brings up the Network and initiates a DHCP Boot then exits */
#define CM_MUX_DHCP_TASK_NAME           "DHCP"
#define CM_MUX_DHCP_PRIORITY            (CM_MUX_BASE_PRIORITY+4)
#define CM_MUX_DHCP_STACK_SIZE          CM_MUX_DEFAULT_STACK_SIZE*2 /* yes, needs a big stack */

/* This task prints diagnostics when compiled DEBUG */
#define CM_MUX_PRINT_TASK_NAME          "CMPT"
#define CM_MUX_PRINT_PRIORITY           (CM_MUX_BASE_PRIORITY-1)
#define CM_MUX_PRINT_STACK_SIZE         CM_MUX_DEFAULT_STACK_SIZE / 2

/* This task drives ETHERNET frames upstream (to Headend Server) */
#define CM_MUX_NET_TX_TASK_NAME         "CMTT"
#define CM_MUX_NET_TX_PRIORITY          (CM_MUX_BASE_PRIORITY+3)
#define CM_MUX_NET_TX_STACK_SIZE        CM_MUX_DEFAULT_STACK_SIZE

/* This task drives UDP frames downstream (to IRD IP Stack) */
#define IPSTB_UDP_CLENT_RX_TASK_NAME    "UDPC"
#define IPSTB_UDP_CLENT_RX_PRIORITY     (CM_MUX_BASE_PRIORITY+5)
#define IPSTB_UDP_CLENT_RX_STACK_SIZE   CM_MUX_DEFAULT_STACK_SIZE

/* This task drives ETHERNET frames downstream (to IRD IP Stack) */
#define CM_MUX_NET_RX_TASK_NAME         "CMRT"
#define CM_MUX_NET_RX_PRIORITY          (CM_MUX_BASE_PRIORITY+4)
#define CM_MUX_NET_RX_STACK_SIZE        CM_MUX_DEFAULT_STACK_SIZE / 2 // OFER - till the memory problem will be solved

/* This task drives CONTROL frames downstream (to IRD Control Clients) */
#define CM_MUX_CNTRL_MSG_TASK_NAME      "CMCT"
#define CM_MUX_CNTRL_MSG_PRIORITY       (CM_MUX_BASE_PRIORITY+4)
#define CM_MUX_CNTRL_MSG_STACK_SIZE     CM_MUX_DEFAULT_STACK_SIZE / 2 // OFER - till the memory problem will be solved

/* This task drives OOB frames downstream (to IRD OOB handler) */
#define CM_MUX_OOB_RX_TASK_NAME         "OOBR"
#define CM_MUX_OOB_RX_PRIORITY          (CM_MUX_BASE_PRIORITY+4)
#define CM_MUX_OOB_RX_STACK_SIZE        CM_MUX_DEFAULT_STACK_SIZE / 2 // OFER - till the memory problem will be solved

/* This task drives DSG IP frames downstream (to Host DSG App) */
#define CM_MUX_DSG_OOB_RX_TASK_NAME     "DSGR"
#define CM_MUX_DSG_OOB_RX_PRIORITY      (CM_MUX_BASE_PRIORITY+4)
#define CM_MUX_DSG_OOB_RX_STACK_SIZE    CM_MUX_DEFAULT_STACK_SIZE / 2 // OFER - till the memory problem will be solved

/* CM_END - VxW Ethernet over Cable Modem Enhanced Network Driver  */
/* (Note: so far, i have not investigated using smaller stack sizes - D.M.)  */

/* This task prints diagnostics when compiled DEBUG */
#define CM_END_PRINT_TASK_NAME          "CMEP"
#define CM_END_PRINT_PRIORITY           CM_MUX_BASE_PRIORITY
#define CM_END_PRINT_STACK_SIZE         CM_MUX_DEFAULT_STACK_SIZE

/* END of CABLE MODEM */
#endif /* _TASKPRIO_H_ */

/****************************************************************************
 * Modifications:
 * $Log: 
 *  32   mpeg      1.31        10/9/2005 6:41:49 AM   Dave Wilson     CR(s) 
 *        15911 : Added new definitions for use by the SCART driver monitor 
 *        task.
 *  31   mpeg      1.30        9/28/2005 6:04:42 PM   Tim White       CR(s) 
 *        15841 : Add Video CMD List support.
 *        
 *        
 *  30   mpeg      1.29        9/16/2005 6:56:43 PM   James Minor     CR(s) 
 *        15706 : Added ICAM driver task priorities and related defines.
 *  29   mpeg      1.28        9/1/2005 3:14:49 AM    Ofer Senderovitz CR(s) 
 *        15475 : Added Defines for the CM threads.
 *  28   mpeg      1.27        8/10/2005 2:25:21 PM   Larry Wang      CR(s) 
 *        15218 : move stack checking task 236->20, demod polling task 
 *        182->168.
 *  27   mpeg      1.26        7/18/2005 11:00:30 AM  Chingling Wang  CR(s) 
 *        15000 : add ndsca ucos task priorities
 *  26   mpeg      1.25        7/14/2005 1:17:09 PM   Larry Wang      CR(s) 
 *        14981 : Remove CBUF_NOKALCB_THREAD_PRIORITY and set 
 *        TRICKMODE_VCORE_THREAD_PRIORITY to have its priority value (206) 
 *        because 207 (48 in UCOS) was used by a NDS task.
 *  25   mpeg      1.24        5/31/2005 6:31:59 PM   Adrian Kwong    CR(s) 
 *        14463 : Added Serial ATA references for rev B support.
 *  24   mpeg      1.23        5/19/2005 6:55:32 PM   Xin Golden      CR(s) 
 *        14302 : defined task priority for the remote driver task.
 *  23   mpeg      1.22        4/26/2005 10:19:29 AM  Tim White       CR(s) 
 *        13858 : Add Mip Idle.
 *        
 *        
 *  22   mpeg      1.21        4/15/2005 2:30:57 PM   Dave Wilson     CR(s) 
 *        13473 : Increased the priority of the UI_CONTROLS notification thread
 *         under uCOS. With the previous setting, the thread feeding the queue 
 *        was significantly higher priority and the queue had a tendancy to 
 *        overflow.
 *  21   mpeg      1.20        3/30/2005 1:56:47 PM   Steve Glennon   CR(s) 
 *        13587 : Moved the OSD Fade task to a very high priority. It needs to 
 *        be high as the rapid processing of the simple messages is critical to
 *         the OSD Fade completing on time. It doesn't do much, but it must run
 *         in a very timely manner.
 *        
 *        
 *        
 *        
 *  20   mpeg      1.19        3/29/2005 2:45:59 PM   Veena Gondhalekar CR(s) 
 *        13048 : Added #define for SLEEP_TASK_PRIORITY.
 *  19   mpeg      1.18        3/10/2005 5:49:45 PM   Regina Joiner   CR(s) 
 *        13263 : Added a task priority for trickmode.
 *  18   mpeg      1.17        3/7/2005 1:41:20 PM    Larry Wang      CR(s) 
 *        13250 : Define xtv control task and xtv harmonizer startup task.
 *  17   mpeg      1.16        2/23/2005 4:33:25 PM   Bobby Bradford  CR(s) 
 *        13121 : Add task defintions for HDI Modem Driver.  Also modify the 
 *        kal test threads to use macros rather than hard-coded task 
 *        priorities.
 *  16   mpeg      1.15        2/17/2005 3:31:00 PM   Steve Glennon   CR(s) 
 *        13057 : Modified task priorities to match UCOS Kernel 2 allowed 
 *        values.
 *        
 *        
 *  15   mpeg      1.14        2/14/2005 4:09:59 PM   Lucy Allevato   CR(s) 
 *        12950 : Added task priorities for the exclusive use of testh tests.  
 *        These are normally reserved priorities, but can be used in order to 
 *        obtain a unique priority for threads spawned from the a test case.
 *  14   mpeg      1.13        1/24/2005 5:19:57 PM   Adrian Kwong    CR(s) 
 *        12787 : Moved Priority definitions from pata_prv.h to here for UCOS 
 *        compatibility.
 *  13   mpeg      1.12        1/24/2005 10:06:18 AM  Steven Jones    CR(s) 
 *        12772 12773 : Quick fix for "old" version of demod_cobra.c task 
 *        priority & stack size.
 *  12   mpeg      1.11        1/24/2005 8:46:10 AM   Steven Jones    CR(s) 
 *        12767 12768 : Give Cobra, Mustang and Phantom acquisition tasks their
 *         own separate priority each.
 *  11   mpeg      1.10        1/14/2005 1:32:36 PM   LinLin Gao      CR(s) 
 *        12538 12539 : Moved ACQT task defines from demod driver. Redefined 
 *        its task priority due to clash with NDS task.
 *  10   mpeg      1.9         12/22/2004 6:43:49 PM  Steve Glennon   CR(s) 
 *        12281 12282 : Added task priorities for front and back IR.
 *        
 *        
 *  9    mpeg      1.8         12/15/2004 6:48:11 PM  Veena Gondhalekar CR(s) 
 *        12154 12155 : Replaced the #define values for existing thread 
 *        priorities (XXXXX_THREAD_PRIORITY) with the macro 
 *        CNXT_KAL_THREAD_PRIO() that expands to a different priority value 
 *        based on the underlying RTOS. The priority assignments were made from
 *         the existing values (for non-uCOS RTOS's) and the values defined for
 *         the constants in the now defunct ucosconf.h file.
 *        Added other definitions (for priorities, stack sizes, thread names).
 *        
 *  8    mpeg      1.7         12/9/2004 8:41:40 PM   Dave Wilson     CR(s) 
 *        12052 11775 : Added labels for UI_CONTROLS notification thread.
 *  7    mpeg      1.6         11/30/2004 11:19:50 AM Angela Swartz   CR(s) 
 *        11852 11853 : defined HDMI and HDCP tasks name, stack size and 
 *        priority
 *  6    mpeg      1.5         11/23/2004 9:49:18 AM  Ganesh Banghar  CR(s) 
 *        11646 11647 : increased the demux thread priority. The reason this 
 *        was done was since when increasing the Cbuf driver call back thread 
 *        prioruty this was at the same priority, it is then preffered to have 
 *        the demux thread to be at a higher priority than the Cbuf driver.
 *  5    mpeg      1.4         10/19/2004 3:44:19 PM  Craig Dry       CR(s) 
 *        10327 : Moved QDTV driver priority defines to taskprio.h and 
 *        ucosconf.h.
 *  4    mpeg      1.3         10/14/2004 11:20:47 AM Lucy Allevato   CR(s) 
 *        11053 : Cosmetic changes
 *  3    mpeg      1.2         6/25/2004 6:10:47 AM   Ganesh Banghar  CR(s) 
 *        9139 : Demux driver implementation now only uses a single thread to 
 *        do all processing thus definitions of unused threads have been 
 *        removed.
 *  2    mpeg      1.1         5/10/2004 9:13:32 AM   Ganesh Banghar  CR(s) 
 *        9139 : Added Demux driver Thread definitions.
 *  1    mpeg      1.0         2/16/2004 5:29:26 PM   Xin Golden      CR(s) 
 *        8290 : defined tasks for nucleus user space kal.
 * $
 *
 ****************************************************************************/


