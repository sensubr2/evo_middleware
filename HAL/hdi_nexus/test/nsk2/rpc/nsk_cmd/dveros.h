/****************************************************************************
 * DVEROS.H
 * --------
 * Digital Verifier - OS objects definitions header file.
 *
 * (C) Copyright 1997 News Datacom Research Limited - All Rights Reserved.
 *
 ****************************************************************************
 *
 * ABSTRACT
 * --------
 * This header contains definitions of OS objects used by Verifier
 *
 ***************************************************************************/

#ifndef H_DVEROS
#define H_DVEROS

void TaskDverEcm (void *);
void TaskDverEmm (void *);
void TaskDverPecm (void *);
void TaskDverUtil (void *);
void TaskDverCb (void *);
void TaskDverBg (void *);
void TaskIbipProc (void *);
void TaskSynEMM (void *);
void TaskSynECM (void *);
void TaskVVT114Proc (void *);
void TaskVVT116Proc (void *);

extern  unsigned long ecm_process;
extern  unsigned long emm_process;
extern  unsigned long pecm_process;
extern  unsigned long util_process;
extern  unsigned long cb_process;
extern  unsigned long bg_process;
extern  unsigned long ibip_process;
extern  unsigned long synemm_process;
extern  unsigned long synecm_process;
extern  unsigned long vvt114_proc_process;
extern  unsigned long vvt116_proc_process;

extern  void *math_sem_p;
extern  void *email_sem_p;
extern  void *history_sem_p;     /* used with CA1 core only */
extern  void *osd_msg_buf_sem_p; /* used with CA1 core only */
extern  void *ecb_sem_p;

#ifndef OVERRIDE_PRIORITIES
#define NDS_OS_TEMP_HIGH_PRIORITY   NDS_OS_PRIORITY_00
#define NDS_OS_ECM_TASK_PRIORITY    NDS_OS_PRIORITY_01
#define NDS_OS_EMM_TASK_PRIORITY    NDS_OS_PRIORITY_02
#define NDS_OS_PECM_TASK_PRIORITY   NDS_OS_PRIORITY_03
#define NDS_OS_UTIL_TASK_PRIORITY   NDS_OS_PRIORITY_04
#define NDS_OS_CB_TASK_PRIORITY     NDS_OS_PRIORITY_05
#define NDS_OS_BG_TASK_PRIORITY     NDS_OS_PRIORITY_06
#define NDS_OS_GLUE_TASK_PRIORITY   NDS_OS_PRIORITY_07
#define NDS_OS_MDI_TASK1_PRIORITY   NDS_OS_PRIORITY_08   /* This index Reserved for MDI Task */
#define NDS_OS_MDI_TASK2_PRIORITY   NDS_OS_PRIORITY_09   /* This index Reserved for MDI Task */
#define NDS_OS_MDI_TASK3_PRIORITY   NDS_OS_PRIORITY_10   /* This index Reserved for MDI Task */
#define NDS_OS_SVPM_TASK_PRIORITY   NDS_OS_PRIORITY_11   /* This index Reserved for SVP Manager Task */
#define NDS_OS_SYNECM_TASK_PRIORITY	    NDS_OS_PRIORITY_12
#define NDS_OS_SYNEMM_TASK_PRIORITY	    NDS_OS_PRIORITY_13
#define NDS_OS_VGC_VGV_TASK_PRIORITY    NDS_OS_PRIORITY_14   /* VGC - VGV listener thread */
#define NDS_OS_VGC_APP_TASK_PRIORITY    NDS_OS_PRIORITY_15   /* VGC - internal listener thread */
#define NDS_OS_VGV_VGC_TASK_PRIORITY    NDS_OS_PRIORITY_16   /* VGV - VGC listener thread */
#define NDS_OS_VGV_VER_TASK_PRIORITY    NDS_OS_PRIORITY_17   /* VGV - VER listener thread */
#define NDS_OS_VGV_MW_TASK_PRIORITY     NDS_OS_PRIORITY_18   /* VGV - MW listener thread */
#define NDS_OS_CDIGLUE_ECM_TASK_PRIORITY    NDS_OS_PRIORITY_19   /* CDI Glue - ECM thread */
#define NDS_OS_CDIGLUE_EMM_TASK_PRIORITY    NDS_OS_PRIORITY_20   /* CDI Glue - EMM thread */
#define NDS_OS_CDIGLUE_SC_TASK_PRIORITY     NDS_OS_PRIORITY_21   /* CDI Glue - SC thread */
#define NDS_OS_IBIP_TASK_PRIORITY   NDS_OS_PRIORITY_22
#endif /* OVERRIDE_PRIORITIES */
#ifndef OVERRIDE_VGS_PRIORITIES
#define NDS_OS_VVT114_PROC_TASK_PRIORITY    NDS_OS_PRIORITY_23
#define NDS_OS_VVT116_PROC_TASK_PRIORITY    NDS_OS_PRIORITY_24
#define NDS_OS_NSKGLUE_TASK_PRIORITY        NDS_OS_PRIORITY_20   /* NSK Glue */

#endif

#ifndef OVERRIDE_STACK_SIZES
#ifdef MODULE_CARD_KBW_P2_ENABLED
 #define NDS_OS_ECM_STACK_SIZE           10240/*8192 4096*/
 #define NDS_OS_EMM_STACK_SIZE           10240 /*8192 4096*/
#else
 #define NDS_OS_ECM_STACK_SIZE           8192/* 4096*/
 #define NDS_OS_EMM_STACK_SIZE           8192 /* 4096*/
#endif
 #define NDS_OS_PECM_STACK_SIZE          8192 /*4096*/
 #define NDS_OS_UTIL_STACK_SIZE          8192 /*4096*/
 #define NDS_OS_CB_STACK_SIZE            8192 /*4096*/
 #define NDS_OS_BG_STACK_SIZE            8192 /*4096*/
 #define NDS_OS_IBIP_STACK_SIZE          8192 /*4096*/
 #define NDS_OS_SYNEMM_STACK_SIZE        8192 /*4096*/
 #define NDS_OS_SYNECM_STACK_SIZE        8192 /*4096*/
#endif /* OVERRIDE_STACK_SIZES */
#ifndef OVERRIDE_VGS_STACK_SIZES
 #define NDS_OS_VVT114_PROC_STACK_SIZE   8192 /*4096*/
 #define NDS_OS_VVT116_PROC_STACK_SIZE   8192 /*4096*/
#endif

#ifndef OVERRIDE_SIG_QUEUE_SIZES
  #define NDS_OS_ECM_SIG_QUEUE_SIZE           30
  #define NDS_OS_EMM_SIG_QUEUE_SIZE           30
  #define NDS_OS_PECM_SIG_QUEUE_SIZE          30
  #define NDS_OS_UTIL_SIG_QUEUE_SIZE          30
  #define NDS_OS_CB_SIG_QUEUE_SIZE            30
  #define NDS_OS_BG_SIG_QUEUE_SIZE            30
  #define NDS_OS_IBIP_SIG_QUEUE_SIZE          30
  #define NDS_OS_SYNEMM_SIG_QUEUE_SIZE        30
  #define NDS_OS_SYNECM_SIG_QUEUE_SIZE        30
#endif /* OVERRIDE_SIG_QUEUE_SIZES */
#ifndef OVERRIDE_VGS_SIG_QUEUE_SIZES
  #define NDS_OS_VVT114_PROC_SIG_QUEUE_SIZE   30
  #define NDS_OS_VVT116_PROC_SIG_QUEUE_SIZE   30
#endif



#endif    /*  H_DVEROS  */

