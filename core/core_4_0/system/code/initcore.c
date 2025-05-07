/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : SYSTEM
*  File Name           : initcore.c
*  Author              : David Cox
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.30  $$Author:   balagurur  $$Date:   Mar 30 2007 15:50:16  $
******************************************************************************/
/*Ansi includes*/
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/*General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif
/* CQ1473876 */
#ifdef ENABLE_FAST_DEBUG_TRACES
#include <pthread.h>
#endif /* ENABLE_FAST_DEBUG_TRACES */

/* HDI includes */
#include "device.h"

/*API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apisvm.h"
#ifdef PLAYER_USED
#include "apiprov.h"
#endif


#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif

/* Intermodule includes*/
#include "initcore.h"                           /* task priorities etc */
#include "coretask.h"                           /* tasks info */
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#ifdef SW_WATCHDOG_SUPPORT
#include "sw_wdt.h"
#endif

#ifdef DEBUG_OVER_IP_USED
#include "ipdebug.h"
#endif /* DEBUG_OVER_IP_USED */
#ifdef PLAYER_USED
#include "vcal.h"
#endif

#ifdef EITSC_FAST_LOAD
#include "dbconfig.h"
#endif

#ifdef ENABLE_EVENT_PROPERTY_SUPPORT
#include "event_property.h"
#endif /* ENABLE_EVENT_PROPERTY_SUPPORT */

/*CQ:1922315*/
#ifdef ENABLE_FAST_DEBUG_TRACES
#include "fdttask.h"
#include <system_common.h>
#include <sysinit_common.h>
#include <systemutil_thread.h>

#endif


#ifdef ENABLE_VWS_SUPPORT
#include "vws.h"
#include "vws_evo.h"
#endif

#ifdef ENABLE_MHC_SDLM_CLIENT
#include "apisdlm.h"
#endif

#ifdef ENABLE_DIAL_SERVER
#include "dial_api.h"
#endif

#ifdef ENABLED_WATER_MARKING_SUPPORT
#include "system_common.h"
#include "wm_api.h"
#endif /* ENABLED_WATER_MARKING_SUPPORT */
#ifdef ENABLE_MOCA_SUPPORT
#include "moca_api.h"
#endif

#ifdef ENABLE_REMOTE_QUICKSET
#include "rqs_api.h"
#endif /* ENABLE_REMOTE_QUICKSET */

#ifdef ENABLE_SYSTEM_HISTORY
#include "SH_init.h"
#endif /* ENABLE_SYSTEM_HISTORY */

#ifdef ENABLE_CLOUD_SYNC
#include "systemutil_ctx.h"
#include "cloudsync.h"
#endif

#ifdef FEATURE_DAI_SDK
#include "dai-sdk-api.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_sanity_check_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#ifdef PRODUCT
/* iEngine task startup routine */
extern void InitIEngineTask(void);
#endif

#if (defined (ENABLE_PDL_SUPPORT) || defined(ENABLE_DLNA_NAVIGATOR) || \
     defined(ENABLE_HTTP_PLAYER) || defined(ENABLE_FLM_SUPPORT) || \
    defined (ENABLE_SYNC_AND_GO))
extern void ServiceLayerInit (void);
#endif

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
extern void APPENGSTUB_Task(void *pdata);
static void *mw_ipc_stubStack[1024];
#endif /* ENABLE_MULTI_PROCESS_FRAMEWORK */

/* Semaphores */

#ifdef ENABLE_ANDROID_PROFILE
/*Sempahore to synchronize Evolution Graphics & Surface Flinger Initialization*/
OS_EVENT *android_sync_sem;
#endif

OS_EVENT *task_sync_sem;
OS_EVENT *driver_sync_sem;
OS_EVENT *hmc_nwmgr_task_sync_sem;
OS_EVENT *hmc_nwmgr_sync_sem;

OS_EVENT *run_core_sem;
OS_EVENT *run_test_sem;
/* removed subtitle_reset_sem since it is unused from CORE_4_0 beginning, no CQ. */
OS_EVENT *modem_sem;
OS_EVENT *gui_mem_sem; /* CQ 18374 - shared gui memory semaphore */
OS_EVENT *g_snmp_start_sem;
OS_EVENT *sems_semaphore;
OS_EVENT *g_nvram_sem;
OS_EVENT *g_timer_sem;

#ifdef SHIM_CONFIG_EIT_CANNING_SUPPORT
OS_EVENT *eit_canning_sem;
#endif

#ifdef VG_SESSION_SUPPORT
OS_EVENT *vgv_sync_sem;
#endif

#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
OS_EVENT *bslcomm_sync_sem;
#endif


/* ULive01480904 */
#ifdef OPEN_RG_SUPPORTED
OS_EVENT *g_ofsopenrg_sem;
#endif

#ifdef ENABLE_SUBT_SUPPORT
/*
 * CQ765257, sdf_buffer is accessed by 3 task (PES, SDF & Subtitle) without having any protection
 * So introduced a lock to synchronize it and hence to avoid random subtitle loss.
 */
#ifdef USE_OSAL_INTERFACE_API
OSAL_MUTEX g_sdf_buffer_mutex;
#else
OS_EVENT *g_sdf_buffer_mutex;
#endif
#endif /* ENABLE_SUBT_SUPPORT */

/* CQ1473876 */
#ifdef ENABLE_FAST_DEBUG_TRACES
pthread_mutex_t  fdt_mutex;
#endif /* ENABLE_FAST_DEBUG_TRACES */

/*** CQ762707 ***/
#ifndef AR_BACKWARD_COMPATIBILITY
OS_EVENT *video_plane_ctrl_sem;
#endif /* AR_BACKWARD_COMPATIBILITY */

#ifdef CDB_USED
OS_EVENT *cdb_sync_sem;
OS_EVENT *cdb_task_sync_sem;
#endif

#ifdef HUFF_MAN_NO_QUEUE
OS_EVENT *huff_sync_sem;
#endif

#ifdef PLAYER_USED
OS_EVENT *srm_sync_sem;
OS_EVENT *ticket_md_sync_sem;
OS_EVENT *client_sync_sem;
#endif

OS_EVENT *svm_ip_status_sem;

OS_EVENT *cb_sync_sem;
OS_EVENT *g_lnb22khzflag_mutex;

OS_EVENT *heap_mem_sem;

/* Now Onwards this is used for Xdebug and also Non XDebug */
OS_EVENT *core_xdebug_semaphore;

#ifdef ENABLE_MHSI_SUPPORT
OS_EVENT *mw_mhsi_semaphore;
#endif

#ifdef ENABLE_MHC_SDLM_CLIENT
OS_EVENT *mw_sdlm_semaphore;
#endif

#if defined (DEBUG_OVER_IP_USED)
    OS_EVENT *ipdebug_keylog_sem = NULL;
#if !defined (CDI)
OS_EVENT *ipdebug_eth_sem = NULL;
#endif /* !CDI */
#endif /* DEBUG_OVER_IP_USED */

#ifdef ENABLE_WIFI_SUPPORT
OS_EVENT *wifi_sync_sem;
#endif /* ENABLE_WIFI_SUPPORT */

#ifdef ADVANCE_KEY_EVENT
OS_EVENT *advance_key_handling_sync_sem;
#endif

#ifdef GPRSM_USED
OS_EVENT *f_gprsm_transfer_sem;
#endif /* GPRSM_USED */

OS_EVENT *pdt_subtable_sync_sem;

OS_EVENT *svm_diag_handler_sync_sem;

/***************************************************************************/
/* stack assignment */
/****************************************************************************/

/* changed stacks to ULONGs and size / 4 (note size doubled in header file */

/* System */
static ULONG TaskSvmStack[SVM_STACK_ARRAY_SIZE / 4];

/* XTV */
#ifdef ENABLE_XTV_SUPPORT
static ULONG TaskPlbStack[PLB_STACK_ARRAY_SIZE / 4];
static ULONG TaskRecStack[REC_STACK_ARRAY_SIZE / 4];
#endif
#ifdef ENABLE_USBCAM_SUPPORT
static ULONG TaskUsbCamStack[USB_CAM_STACK_ARRAY_SIZE / 4];
#endif

/* PSI */
static ULONG TaskDbmStack[DBM_STACK_ARRAY_SIZE / 4];

#ifdef ENABLE_IFCC_SUPPORT
static ULONG TaskIfccStack[IFCC_STACK_ARRAY_SIZE / 4];
#endif /* ENABLE_IFCC_SUPPORT */

static ULONG TaskDbmWdgStack[DBM_WDG_STACK_ARRAY_SIZE / 4];

static ULONG TaskMemFreeStack[MEMFREE_STACK_ARRAY_SIZE / 4];

/* LOW SPEED DATA */
static ULONG TaskLsdStack[LSD_STACK_ARRAY_SIZE / 4];

/* DOWNLOAD */
static ULONG TaskDldStack[DLD_STACK_ARRAY_SIZE / 4];

/* TASK 63 */
static ULONG Task254Stack[T254_STACK_ARRAY_SIZE / 4];

static ULONG TaskPowerMgrStack[POWER_MGR_TASK_STACK_SIZE/4];


#ifdef ENABLE_SUBT_SUPPORT
/* SUBTITLE TASKS */
static ULONG TaskSubStack[SUB_STACK_ARRAY_SIZE / 4];

static ULONG TaskSdfStack[SDF_STACK_ARRAY_SIZE / 4];
#endif /* ENABLE_SUBT_SUPPORT */

static ULONG TaskPesStack[PES_STACK_ARRAY_SIZE / 4];

#ifdef ENABLE_STB_TTXT_SUPPORT
static ULONG TaskTeletextStack[TTXT_STACK_ARRAY_SIZE / 4];
#endif /*ENABLE_STB_TTXT_SUPPORT*/

/* RTC TIMER TASK */
static ULONG TaskRtcStack[RTC_STACK_ARRAY_SIZE / 4];

static ULONG TaskModemStack[MDM_STACK_ARRAY_SIZE / 4];

#ifndef CORE_DISABLE_DVBSI
static ULONG TaskHuffStack[HUFF_STACK_ARRAY_SIZE / 4];
#endif /* !CORE_DISABLE_DVBSI */

#ifdef ENABLE_CRID_RESOLVER_SUPPORT
static ULONG TaskCRInterfaceStack[CRI_STACK_ARRAY_SIZE / 4];
static ULONG TaskCRSearchStack[CRS_STACK_ARRAY_SIZE / 4];
#endif /* ENABLE_CRID_RESOLVER_SUPPORT */


#ifdef GFXTASK_USED
/* GFX TASK */
static ULONG TaskGfxStack[GFX_STACK_ARRAY_SIZE / 4];
#endif

#ifdef GIFTASK_USED
static ULONG TaskGifStack[GIF_STACK_ARRAY_SIZE / 4];
OS_EVENT *GIF_EV_QUEUE;
#endif  /* GIFTASK_USED */

#ifdef CMM_USED
/* COMPACTING MEMORY MANAGER TASK */
static ULONG TaskCMMStack[CMM_STACK_ARRAY_SIZE / 4];
#endif

#ifdef OFS_USED
/* OBJECT FILE SYSTEM TASK */
static ULONG TaskOfsStack[OFS_STACK_ARRAY_SIZE / 4];
#endif

#ifdef FFS_USED
/*FLASH FILE SYSTEM TASK*/
static ULONG TaskFFSStack[FFS_STACK_ARRAY_SIZE / 4];
#endif

#ifdef DSMCC_USED
/* DSMCC TASK */
static ULONG TaskDsmStack[DSM_STACK_ARRAY_SIZE / 4];
#endif

#ifdef HTTPC_USED
/* HTTPC TASK */
static ULONG TaskHttStack[HTT_STACK_ARRAY_SIZE / 4];
#endif

#ifdef IP_STACK_USED
/* IP TASKS */
static ULONG TaskIpStack[IP_STACK_ARRAY_SIZE / 4];
static ULONG TaskSnmpStack[SNMP_STACK_ARRAY_SIZE / 4];
#endif

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
static ULONG TaskHMCNWMgrStack[HMC_NWMGR_STACK_SIZE / 4];
#endif

#ifdef CDB_USED
static ULONG CDBStack[CDB_STACK_ARRAY_SIZE / 4];
#endif

#ifdef GRAPHICS_DV3_USED
static ULONG TaskOSDRefreshStack[OSD_REFRESH_STACK_ARRAY_SIZE / 4];
#endif
#ifdef ENABLE_XTV_SUPPORT
static ULONG TaskTrgStack[TRG_STACK_ARRAY_SIZE / 4];
#endif /* ENABLE_XTV_SUPPORT */

#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)
static ULONG PlayFromMemoryStack[PFM_STACK_ARRAY_SIZE / 4];
#endif
#ifdef PLAYER_USED
static ULONG PlayerStack[PLAYER_STACK_ARRAY_SIZE / 4];
#endif/*PLAYER_USED*/

#ifdef DEBUG_OVER_IP_USED
static ULONG TaskIpDebugStack[IPDEBUG_STACK_ARRAY_SIZE/ 4];
#endif

#ifdef ENABLE_SATCR_SUPPORT
  static ULONG SATCRStack[SATCR_STACK_ARRAY_SIZE / 4];
#endif /* ENABLE_SATCR_SUPPORT */

#ifdef IP_STACK_USED
static ULONG TaskUtilStack[UTIL_STACK_ARRAY_SIZE/ 4];
#endif /*IP_STACK_USED*/
/*CQ:1922315*/
#ifdef ENABLE_FAST_DEBUG_TRACES
static ULONG TaskFDTStack[FDT_STACK_ARRAY_SIZE/ 4];
#endif


#ifdef ENABLE_OOB_SUPPORT
static ULONG TaskOobStack[OOB_STACK_ARRAY_SIZE / 4];
extern OS_EVENT *OOB_EV_QUEUE;
#elif defined (ENABLE_CAL_SUPPORT)
static ULONG TaskCalStack[CAL_STACK_SIZE / 4];
extern OS_EVENT *CAL_EV_QUEUE;
#elif defined (IP_REF_SI_CLIENT)
static ULONG TaskRalStack[RAL_STACK_SIZE / 4];
extern OS_EVENT *RAL_EV_QUEUE;
#endif

#ifdef ENABLE_FTM_SUPPORT
static ULONG TaskFtmStack[FTM_STACK_ARRAY_SIZE / 4];
#endif

#ifdef ENABLE_VOICE_RECOGNITION
static ULONG TaskRDAStack[RDA_STACK_ARRAY_SIZE / 4];

#ifdef ENABLE_VOICE_INJECTION
static ULONG InjectorStack[INJECTION_STACK_ARRAY_SIZE / 4];
#endif /* ENABLE_VOICE_INJECTION */

#endif/* ENABLE_VOICE_RECOGNITION */

#ifdef ENABLED_WATER_MARKING_SUPPORT
static ULONG TaskWatermarkStack[WATERMARK_STACK_ARRAY_SIZE / 4];
#endif /* ENABLED_WATER_MARKING_SUPPORT */

#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
static ULONG TaskQRCodeStack[QR_CODE_STACK_ARRAY_SIZE / 4];
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

#ifdef ENABLE_STATISTICSENGINE_SUPPORT
    extern int SE_OS_CreateProcess(void);
#endif

#if defined (ENABLE_EPG_DYNAMIC_ADS_SUPPORT) && defined (BFS_USED)
extern void DLTASK_CreateOSTask(void);
#endif

/***************************************************************************/
/* queue area declaration */
/****************************************************************************/
/* System */
static void *svm_queue[SVMQ_SIZE];

/* XTV */
#ifdef ENABLE_XTV_SUPPORT
static void *plb_queue[PLBQ_SIZE];
static void *rec_queue[RECQ_SIZE];
#endif /* ENABLE_XTV_SUPPORT */

/* USB CAM */
#ifdef ENABLE_USBCAM_SUPPORT
static void *usb_cam_queue[RECQ_SIZE];
#endif /* ENABLE_USBCAM_SUPPORT */


#ifdef ENABLE_CRID_RESOLVER_SUPPORT
static void *cri_queue[CRI_Q_SIZE];
static void *crs_queue[CRS_Q_SIZE];
#endif /* ENABLE_CRID_RESOLVER_SUPPORT */

/* User Interface */
static void *app_queue[APPQ_SIZE];
static void *app_hp_queue[APPQ_SIZE];

/* PSI */
static void *dbm_queue[DBMQ_SIZE];
static void *mfr_queue[MFRQ_SIZE];

/* LOW SPEED DATA */
static void *lsd_queue[LSDQ_SIZE];

/* Download task */
static void *dld_queue[DLDQ_SIZE];

#ifdef ENABLE_SUBT_SUPPORT
/* Subtitle tasks */
static void *sub_queue[SUBQ_SIZE];
static void *sdf_queue[SDFQ_SIZE];
#endif /* ENABLE_SUBT_SUPPORT */

static void *pes_queue[PESQ_SIZE];

#ifdef ENABLE_STB_TTXT_SUPPORT
/* Teletext queue */
static void *ttxt_queue[TTXTQ_SIZE];
#endif /*ENABLE_STB_TTXT_SUPPORT*/

#ifdef ENABLE_TTML_SUBTITLES
/* TTML queue */
static void *ttml_queue[TTMLQ_SIZE];
#endif

/* modem queue */
static void *mdm_queue[MDMQ_SIZE];

/* huffman queue */
#ifndef CORE_DISABLE_DVBSI
static void *huff_queue[HUFFQ_SIZE];
#endif /* !CORE_DISABLE_DVBSI */

#ifdef GFXTASK_USED
/* Gfx queue */
static void *gfx_queue[GFXQ_SIZE];
#endif

#ifdef GIFTASK_USED
static void *gif_queue[GIFQ_SIZE];
#endif  /* GIFTASK_USED */

#ifdef OFS_USED
/* Object File System queue */
static void *ofs_queue[OFSQ_SIZE];
#endif

#ifdef DSMCC_USED
/* DSMCC queue */
static void *dsm_queue[DSMQ_SIZE];
#endif

#ifdef HTTPC_USED
/* HTTPC queue */
static void *htt_queue[HTTQ_SIZE];
#endif

#ifdef IP_STACK_USED
/* IP queue */
static void *ip_queue[IPQ_SIZE];
#endif

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
/* IP queue */
static void *hmc_nwmgr_queue[HMC_NWMGRQ_SIZE];
#endif

#ifdef GRAPHICS_DV3_USED
/* OSD wrapper queue */
static void *f_osd_queue[OSD_SIZE];
#endif

#ifdef ENABLE_XTV_SUPPORT
static void *trg_queue[TRGQ_SIZE];
#endif

#ifdef CDB_USED
/* compact database queue */
static void *cdb_queue[CDBQ_SIZE];
#endif

#ifdef FFS_USED
static void *ffs_queue[FFS_SIZE];
#endif

#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)
/* PFM queue */
static void *pfm_queue[PFMQ_SIZE];
#endif /*IP_VOD_PLAYER_USED*/

#ifdef PLAYER_USED
/* Player Queue */
static void *player_queue[PLAYERQ_SIZE];
#endif /* PLAYER_USED */

#ifdef ENABLE_OOB_SUPPORT
static void *oob_queue[OOBQ_SIZE];
#elif defined (ENABLE_CAL_SUPPORT)
static void *cal_queue[CALQ_SIZE];
#elif defined (IP_REF_SI_CLIENT)
static void *ral_queue[RALQ_SIZE];
#endif

#ifdef IP_STACK_USED
static void *util_queue[UTILQ_SIZE];
#endif /*IP_STACK_USED*/

#if defined ENABLE_OOB_SUPPORT || defined IP_CMDC_SI_CLIENT
extern void AsyncSIInitialise(void);
#endif

#ifdef ENABLE_SATCR_SUPPORT
static void *satcr_queue[SATCR_SIZE];
#endif /* ENABLE_SATCR_SUPPORT */

/*CQ 1128698*/
/* CQ 1288593 : UPNP manager is used for multiple feature switches so one common one
   used to enable it */
#ifdef ENABLE_UPNP_MANAGER
static void *upnp_mgr_queue[UPNP_MGRQ_SIZE];
#endif

#ifdef ENABLE_IFCC_SUPPORT
static void *ifcc_queue[IFCCQ_SIZE];
#endif /* ENABLE_IFCC_SUPPORT */

#ifdef ENABLE_FTM_SUPPORT
static void *ftm_queue[FTMQ_SIZE];
#endif

#ifdef ENABLE_VOICE_RECOGNITION
static void *voice_queue[VOICEQ_SIZE];
#endif /* ENABLE_VOICE_RECOGNITION */

#ifdef ENABLED_WATER_MARKING_SUPPORT
static void *watermark_queue[WATERMARKQ_SIZE];
#endif /* ENABLED_WATER_MARKING_SUPPORT */


#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
static void *qr_code_queue[QR_CODEQ_SIZE];
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

#ifdef OQTP_USED
void OQTPInitialise();
#endif

#ifdef ENABLE_CONTENT_LIST_SUPPORT
extern void CreateAsyncClSemaphore(void);
#endif /* ENABLE_CONTENT_LIST_SUPPORT */

void InitOSQueues(void)
{
  LSD_EV_QUEUE = OSQCreate(lsd_queue, LSDQ_SIZE);
  SVM_EV_QUEUE = OSQCreate(svm_queue, SVMQ_SIZE);
#ifdef ENABLE_XTV_SUPPORT
  PLB_EV_QUEUE = OSQCreate(plb_queue, PLBQ_SIZE);
  REC_EV_QUEUE = OSQCreate(rec_queue, RECQ_SIZE);
#endif /* ENABLE_XTV_SUPPORT */
#ifdef ENABLE_USBCAM_SUPPORT
  USB_CAM_EV_QUEUE = OSQCreate(usb_cam_queue, RECQ_SIZE);
#endif /* ENABLE_USBCAM_SUPPORT */

#ifdef ENABLE_CRID_RESOLVER_SUPPORT
  CRI_EV_QUEUE = OSQCreate(cri_queue, CRI_Q_SIZE);
  CRS_EV_QUEUE = OSQCreate(crs_queue, CRS_Q_SIZE);
#endif /* ENABLE_CRID_RESOLVER_SUPPORT */
  APP_EV_QUEUE = OSQCreate(app_queue, APPQ_SIZE);
  APP_EV_QUEUE_H_PRIORITY = OSQCreate(app_hp_queue, APPQ_SIZE);
  DBM_EV_QUEUE = OSQCreate(dbm_queue, DBMQ_SIZE);
  MFR_EV_QUEUE = OSQCreate(mfr_queue, MFRQ_SIZE);
  DLD_EV_QUEUE = OSQCreate(dld_queue, DLDQ_SIZE);
#ifdef ENABLE_SUBT_SUPPORT
  SUB_EV_QUEUE = OSQCreate(sub_queue, SUBQ_SIZE);
  SDF_EV_QUEUE = OSQCreate(sdf_queue, SDFQ_SIZE);
#endif /* ENABLE_SUBT_SUPPORT */

  PES_EV_QUEUE = OSQCreate(pes_queue, PESQ_SIZE);
  MDM_EV_QUEUE = OSQCreate(mdm_queue, MDMQ_SIZE);
#ifndef CORE_DISABLE_DVBSI
  HUFF_EV_QUEUE = OSQCreate(huff_queue, HUFFQ_SIZE);
#endif /* !CORE_DISABLE_DVBSI */
#ifdef ENABLE_STB_TTXT_SUPPORT
  TTXT_EV_QUEUE = OSQCreate(ttxt_queue, TTXTQ_SIZE);
#endif /*ENABLE_STB_TTXT_SUPPORT*/
#ifdef ENABLE_TTML_SUBTITLES
  TTML_EV_QUEUE = OSQCreate(ttml_queue, TTMLQ_SIZE);
#endif

#ifdef GFXTASK_USED
  GFX_EV_QUEUE = OSQCreate(gfx_queue, GFXQ_SIZE);
#endif

#ifdef GIFTASK_USED
  GIF_EV_QUEUE = OSQCreate(gif_queue, GIFQ_SIZE);
#endif

#ifdef OFS_USED
  OFS_EV_QUEUE = OSQCreate(ofs_queue, OFSQ_SIZE);
#endif

#ifdef DSMCC_USED
  DSM_EV_QUEUE = OSQCreate(dsm_queue, DSMQ_SIZE);
#endif

#ifdef HTTPC_USED
  HTT_EV_QUEUE = OSQCreate(htt_queue, HTTQ_SIZE);
#endif

#ifdef IP_STACK_USED
  IP_EV_QUEUE = OSQCreate(ip_queue, IPQ_SIZE);
#endif

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
  HMC_NWMGR_EV_QUEUE = OSQCreate(hmc_nwmgr_queue, HMC_NWMGRQ_SIZE);
#endif

#ifdef CDB_USED
  CDB_EV_QUEUE = OSQCreate(cdb_queue, CDBQ_SIZE);
#endif

#ifdef GRAPHICS_DV3_USED
  OSD_EV_QUEUE = OSQCreate(f_osd_queue, OSD_SIZE);
#endif

#ifdef ENABLE_XTV_SUPPORT
  TRG_EV_QUEUE = OSQCreate(trg_queue, TRGQ_SIZE);
#endif /* ENABLE_XTV_SUPPORT */

#ifdef FFS_USED
  FFS_EV_QUEUE = OSQCreate(ffs_queue, FFS_SIZE);
#endif

#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)
  PFM_EV_QUEUE = OSQCreate(pfm_queue, PFMQ_SIZE);
#endif
#ifdef PLAYER_USED
  PLAYER_EV_QUEUE = OSQCreate(player_queue, PLAYERQ_SIZE);
#endif /* PLAYER_USED */

#ifdef ENABLE_OOB_SUPPORT
  OOB_EV_QUEUE = OSQCreate(oob_queue, OOBQ_SIZE);
#elif defined (ENABLE_CAL_SUPPORT)
  CAL_EV_QUEUE = OSQCreate(cal_queue, CALQ_SIZE);
#elif defined (IP_REF_SI_CLIENT)
  RAL_EV_QUEUE = OSQCreate(ral_queue, RALQ_SIZE);
#endif


#ifdef IP_STACK_USED
  UTIL_EV_QUEUE = OSQCreate(util_queue, UTILQ_SIZE);
#endif /*IP_STACK_USED*/

#ifdef ENABLE_SATCR_SUPPORT
  SATCR_EV_QUEUE = OSQCreate(satcr_queue, SATCR_SIZE);
#endif /* ENABLE_SATCR_SUPPORT */

/* CQ 1128698*/
/* CQ 1288593 : UPNP manager is used for multiple feature switches so one common one
   used to enable it */
#ifdef ENABLE_UPNP_MANAGER
  UPNP_MGR_EV_QUEUE = OSQCreate(upnp_mgr_queue, UPNP_MGRQ_SIZE);
#endif

#ifdef ENABLE_IFCC_SUPPORT
  IFCC_EV_QUEUE = OSQCreate(ifcc_queue, IFCCQ_SIZE);
#endif /* ENABLE_IFCC_SUPPORT */

#ifdef ENABLE_FTM_SUPPORT
  FTM_EV_QUEUE = OSQCreate(ftm_queue, FTMQ_SIZE);
#endif

#ifdef ENABLE_VOICE_RECOGNITION
  VOICE_EV_QUEUE = OSQCreate(voice_queue, VOICEQ_SIZE);
#endif /* ENABLE_VOICE_RECOGNITION */

#ifdef ENABLED_WATER_MARKING_SUPPORT
  WM_EV_QUEUE = OSQCreate(watermark_queue, WATERMARKQ_SIZE);
#endif /* ENABLED_WATER_MARKING_SUPPORT */


#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
  QR_CODE_EV_QUEUE = OSQCreate(qr_code_queue, QR_CODEQ_SIZE);
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

}

/*CQ:1922315*/
#ifdef ENABLE_FAST_DEBUG_TRACES

void initfdtTask(void)
{

    SYSTEMUTIL_THR_FDT_Thread_t   fdt_sysinit_thread = SYSTEMUTIL_THR_FDT_INITIALIZER_VALUE;
    SYSINIT_STATUS status = NOT_OK;


    status = SYSTEMUTIL_THR_SetDetachState (&fdt_sysinit_thread, SYSTEMUTIL_THR_STATE_DETACHED);

    printf("SYSTEMUTIL_THR_SetDetachState=%d\n",status);
    if (SYSTEM_STATUS_IS_OK (status))
    {
        status = SYSTEMUTIL_THR_Create (&fdt_sysinit_thread, "FDT_THREAD",
                                      fdtTask, (void*) NULL, NULL);
        printf("SYSTEMUTIL_THR_Create is created with status =%d\n",status);
    }

}
#endif

void InitOSSems(void)
{
  task_sync_sem   = OSSemCreate(0);
  driver_sync_sem = OSSemCreate(0);

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
  hmc_nwmgr_task_sync_sem = OSSemCreate(0);
  hmc_nwmgr_sync_sem = OSSemCreate(1);
#endif

#ifdef ENABLE_ANDROID_PROFILE
  android_sync_sem = OSSemCreate(0);
#endif
  run_test_sem = OSSemCreate(0);
  run_core_sem = OSSemCreate(0);

  /* CQ1473876 */
#ifdef ENABLE_FAST_DEBUG_TRACES
  OS_STATUS fdt_os_status;
  fdt_os_status = OSMutexInit(&fdt_mutex,NULL);
#endif /* ENABLE_FAST_DEBUG_TRACES */

#ifdef OPEN_RG_SUPPORTED
/* ULive01480904 */
  g_ofsopenrg_sem = OSSemCreate(0);
#endif

  XCInitXConnSemaphore();    /*  function to initialise the xconnection semaphore  */

#ifdef PLAYER_USED
  srm_sync_sem = OSSemCreate(0);
#endif /* PLAYER_USED */

  cb_sync_sem = OSSemCreate(0);
/* CQ 11879
 * CP 11-09-02
 * The modem semaphore was posted in the modem initialisation, this resulted
 * in the semaphore allowing two things to hold the semaphore at the same
 * time.  Changed the creation to be held on create so first post sets the
 * semaphore to be free, not setting it to allow two clients.
 */
  modem_sem = OSSemCreate(0);

#ifdef ENABLE_SUBT_SUPPORT
/*
 * CQ765257, sdf_buffer is accessed by 3 task (PES, SDF & Subtitle) without having any protection
 * So introduced a lock to synchronize it and hence to avoid random subtitle loss.
 */
#ifdef USE_OSAL_INTERFACE_API
  OSAL_CreateMutex(&g_sdf_buffer_mutex,NULL);
#else
  g_sdf_buffer_mutex = OSSemCreate(1);
#endif
#endif /* ENABLE_SUBT_SUPPORT */

/* CQ18374 - Creation of shared gui heap semaphore */
  gui_mem_sem = OSSemCreate(1);

  /* Used to control when the SNMP task starts running. IP task posts it when
   * it is up and running.
   */
  g_snmp_start_sem = OSSemCreate(0);

 /*Create Semaphore to protect access to SEMS linked list*/
  sems_semaphore = OSSemCreate(1);
  g_nvram_sem = OSSemCreate(1);

  g_timer_sem = OSSemCreate(1);

#ifdef PLAYER_USED
  /* Used to prevent client calls client is closed */
  client_sync_sem = OSSemCreate(1);

  ticket_md_sync_sem = OSSemCreate(0);
#endif

#ifdef CDB_USED
#ifndef ENABLE_EMD_SUPPORT
  cdb_sync_sem = OSSemCreate(1);
#endif
  cdb_task_sync_sem = OSSemCreate(0);
#endif
#ifdef HUFF_MAN_NO_QUEUE
 huff_sync_sem = OSSemCreate(0);
#endif
  g_lnb22khzflag_mutex = OSSemCreate(1);

  core_xdebug_semaphore = OSSemCreate(1);

#ifdef ENABLE_MHSI_SUPPORT
  mw_mhsi_semaphore = OSSemCreate(0);
#endif

#ifdef ENABLE_MHC_SDLM_CLIENT
  mw_sdlm_semaphore = OSSemCreate(0);
#endif

#if defined (DEBUG_OVER_IP_USED)
    ipdebug_keylog_sem = OSSemCreate(1);
#if !defined (CDI)
   ipdebug_eth_sem = OSSemCreate(0);
#endif
#endif /* DEBUG_OVER_IP_USED */

    svm_ip_status_sem = OSSemCreate(0);

    /* CQ754088 - Creating Semaphore to protect access to Heap
        memory as Heap memory APIs are called from different
        context.
     */
    heap_mem_sem = OSSemCreate(1);

    /*** CQ762707 ***/
    /* Video plane semaphore is created to avoid context switching while
       enabling/disabling from different contexts */
#ifndef AR_BACKWARD_COMPATIBILITY
    video_plane_ctrl_sem = OSSemCreate(1);
#endif /* AR_BACKWARD_COMPATIBILITY */

#ifdef ENABLE_WIFI_SUPPORT
    wifi_sync_sem = OSSemCreate(1);
#endif /* ENABLE_WIFI_SUPPORT */

#ifdef ADVANCE_KEY_EVENT
    advance_key_handling_sync_sem = OSSemCreate(1);
#endif

#ifndef CORE_DISABLE_DVBSI
#ifdef ENABLE_CONTENT_LIST_SUPPORT
    CreateAsyncClSemaphore();
#endif /* ENABLE_CONTENT_LIST_SUPPORT */
#endif /* !CORE_DISABLE_DVBSI */

#ifdef ENABLE_EVENT_PROPERTY_SUPPORT
    /* Semaphore for event property sessions */
    CreateAsyncEventPropertySemaphore();
#endif /* ENABLE_EVENT_PROPERTY_SUPPORT */

#ifdef GPRSM_USED
    f_gprsm_transfer_sem = OSSemCreate(0);
#endif /* GPRSM_USED */

    pdt_subtable_sync_sem = OSSemCreate(1);

#ifdef SHIM_CONFIG_EIT_CANNING_SUPPORT
    eit_canning_sem = OSSemCreate(1);
#endif

#ifdef VG_SESSION_SUPPORT
  vgv_sync_sem   = OSSemCreate(0);
#endif

#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
  bslcomm_sync_sem = OSSemCreate(1);
#endif

    svm_diag_handler_sync_sem = OSSemCreate(1);
}

void InitOSTasks(void)
{
  void *TaskAppStack;
  ULONG app_us_size;

#if (defined (NDS_VOD_CLIENT_USED ) || defined(BB_VOD_CLIENT_USED))
  /* VOD Client Initialisation */
  VCALInit();
#endif

  /* ULive00854217 */
#if defined ( SW_WATCHDOG_SUPPORT )
  SW_WDT_Init ( );
#endif  /* SW_WATCHDOG_SUPPORT */

  OSAddTask(DatabaseManagerTask, DBM_PRIORITY,
            TaskDbmStack, DBM_STACK_SIZE);

#ifdef ENABLE_IFCC_SUPPORT
  OSAddTask(IfccTask, IFCC_PRIORITY,
            TaskIfccStack, IFCC_STACK_SIZE);
#endif /* ENABLE_IFCC_SUPPORT */

  OSAddTask(DbmWatchdogTask, DBM_WDG_PRIORITY,
            TaskDbmWdgStack, DBM_WDG_STACK_SIZE);

  OSAddTask(MemFreeTask, MFR_PRIORITY,
            TaskMemFreeStack, MEMFREE_STACK_SIZE);

#ifdef ENABLE_FTM_SUPPORT
	 OSAddTask(FTM_Task, FTM_PRIORITY,
				TaskFtmStack, FTM_STACK_SIZE);
#endif

  OSAddTask(ServiceMonitorTask, SVM_PRIORITY,
            TaskSvmStack, SVM_STACK_SIZE);

#ifdef ENABLE_VOICE_RECOGNITION
    OSAddTask(RemoteDeviceAdapterTask, RDA_TASK_PRIORITY,
              TaskRDAStack, RDA_STACK_SIZE);

#ifdef ENABLE_VOICE_INJECTION
    OSAddTask(InjectorTask, INJECTOR_PRIORITY,
                (ULONG *)InjectorStack, INJECTOR_STACK_SIZE);
#endif /* ENABLE_VOICE_INJECTION */
#endif /* ENABLE_VOICE_RECOGNITION */

#ifdef ENABLE_SATCR_SUPPORT
  OSAddTask(SATCRTask, SATCR_PRIORITY,
            SATCRStack, SATCR_STACK_SIZE);
#endif /* ENABLE_SATCR_SUPPORT */

#ifdef ENABLE_XTV_SUPPORT
  OSAddTask(PlaybackCoreTask, PLB_PRIORITY,
            TaskPlbStack, PLB_STACK_SIZE);

  OSAddTask(RecordCoreTask, REC_PRIORITY,
            TaskRecStack, REC_STACK_SIZE);
#endif /* ENABLE_XTV_SUPPORT */
#ifdef ENABLE_USBCAM_SUPPORT
  OSAddTask(UsbCamCoreTask, USB_CAM_PRIORITY,
            TaskUsbCamStack, USB_CAM_STACK_SIZE);
#endif /* ENABLE_USBCAM_SUPPORT */

  OSAddTask(LowSpeedTask, LSD_PRIORITY,
            TaskLsdStack, LSD_STACK_SIZE);

  OSAddTask(DownloadTask, DLD_PRIORITY,
            TaskDldStack, DLD_STACK_SIZE);

#ifdef ENABLE_SUBT_SUPPORT
  OSAddTask(SubtitleTask, SUB_PRIORITY,
            TaskSubStack, SUB_STACK_SIZE);
#endif /* ENABLE_SUBT_SUPPORT */

#ifdef ENABLE_STB_TTXT_SUPPORT
  OSAddTask(TeletextTask, TTXT_PRIORITY,
            TaskTeletextStack, TTXT_STACK_SIZE);
#endif /*ENABLE_STB_TTXT_SUPPORT*/

#ifdef ENABLE_SUBT_SUPPORT
  OSAddTask(SubDataFilterTask, SDF_PRIORITY,
            TaskSdfStack, SDF_STACK_SIZE);
#endif /* ENABLE_SUBT_SUPPORT */

  OSAddTask(PesProcessTask,PES_PRIORITY,
            TaskPesStack, PES_STACK_SIZE);

  OSAddTask(RtcTask, RTC_PRIORITY,
            TaskRtcStack, RTC_STACK_SIZE);

  OSAddTask(TaskModem, MDM_PRIORITY,
            TaskModemStack, MDM_STACK_SIZE);

#ifndef CORE_DISABLE_DVBSI
  OSAddTask(HuffmanCompTask, HUFF_PRIORITY,
            TaskHuffStack, HUFF_STACK_SIZE);
#endif /* !CORE_DISABLE_DVBSI */

#ifdef ENABLE_CRID_RESOLVER_SUPPORT
  OSAddTask(EventCRSearchTask, CRS_PRIORITY,
            TaskCRSearchStack, CRS_STACK_SIZE);

  OSAddTask(EventCRInterfaceTask, CRI_PRIORITY,
            TaskCRInterfaceStack, CRI_STACK_SIZE);
#endif /* ENABLE_CRID_RESOLVER_SUPPORT */

#if (defined (ENABLE_PDL_SUPPORT) || defined(ENABLE_DLNA_NAVIGATOR) || \
     defined(ENABLE_HTTP_PLAYER) || defined(ENABLE_FLM_SUPPORT)|| \
     defined (ENABLE_SYNC_AND_GO))
  ServiceLayerInit ();
#endif

#ifdef ENABLE_UNIFIED_PLANNER
    PPM_Init();
#endif

#ifdef GFXTASK_USED
  OSAddTask(GfxTask, GFX_PRIORITY,
            TaskGfxStack, GFX_STACK_SIZE);
#endif /* GFXTASK_USED */

#ifdef GIFTASK_USED
  OSAddTask(GifTask, GIF_PRIORITY,
            TaskGifStack, GIF_STACK_SIZE);
#endif  /* GIFTASK_USED */

#ifdef OFS_USED
  OSAddTask(OfsTask, OFS_PRIORITY,
            TaskOfsStack, OFS_STACK_SIZE);
#endif /* OFS_USED */

#ifdef CMM_USED
  OSAddTask(CMMTask, CMM_PRIORITY,
            TaskCMMStack, CMM_STACK_SIZE);
#endif /* CMM_USED */

#ifdef DSMCC_USED
  OSAddTask(DsmccTask, DSM_PRIORITY,
            TaskDsmStack, DSM_STACK_SIZE);
#endif /* END OF DSMCC_USED */

#ifdef HTTPC_USED
  OSAddTask(HttpcTask, HTT_PRIORITY,
            TaskHttStack, HTT_STACK_SIZE);
#endif /* END OF HTTPC_USED */

#ifdef IP_STACK_USED
  OSAddTask(ipTask, IP_PRIORITY,
            TaskIpStack, IP_STACK_SIZE);
  OSAddTask(snmpAgentTask, SNMP_PRIORITY,
            TaskSnmpStack, SNMP_STACK_SIZE);
#endif /* IP_STACK_USED */

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
  OSAddTask(HMCNWMgrTask, HMC_NWMGR_PRIORITY,
            TaskHMCNWMgrStack, HMC_NWMGR_STACK_SIZE);
#endif /* FEATURE_HMC_NWMGR_SUPPORTED */

#ifdef ENABLE_XTV_SUPPORT
  OSAddTask(EventTriggerCoreTask, TRG_PRIORITY,
            TaskTrgStack, TRG_STACK_SIZE);
#endif /* ENABLE_XTV_SUPPORT */

#ifdef CDB_USED
  OSAddTask(CDBTask, CDB_TASK_PRIORITY,
            CDBStack, CDB_STACK_SIZE);
#endif

#ifdef GRAPHICS_DV3_USED
#ifndef ENABLE_NEXUS_DRIVER
  OSAddTask(OSDRefreshTask, OSD_REFRESH_PRIORITY,
            TaskOSDRefreshStack, OSD_REFRESH_STACK_SIZE);
#endif
#endif
#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
OSAddTask(QrCodeTask, QR_CODE_PRIORITY,
        TaskQRCodeStack, QR_CODE_STACK_SIZE);

#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

#ifdef DEBUG_OVER_IP_USED
    OSAddTask(IPDebugTask, IPDEBUG_PRIORITY,
            TaskIpDebugStack, IPDEBUG_STACK_SIZE);
#endif /* DEBUG_OVER_IP_USED */

#if defined ENABLE_OOB_SUPPORT || defined IP_CMDC_SI_CLIENT
AsyncSIInitialise();
#endif

#ifdef OQTP_USED
OQTPInitialise();
#endif

#ifdef FFS_USED
  OSAddTask(FFS_Task,FFS_PRIORITY,TaskFFSStack,FFS_STACK_SIZE);
#endif

#ifdef ENABLE_SYSTEM_HISTORY
    SYSHISTORY_Init();
#endif /* ENABLE_SYSTEM_HISTAORY */

#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)
  OSAddTask(PlayFromMemoryTask, PFM_TASK_PRIORITY,
            PlayFromMemoryStack, PFM_STACK_SIZE);
#endif
#ifdef PLAYER_USED
  OSAddTask(PlayerTask, PLAYER_PRIORITY,
            PlayerStack, PLAYER_STACK_SIZE);
#endif /* PLAYER_USED */
#ifdef ENABLE_OOB_SUPPORT
OSAddTask(OobTask, OOB_PRIORITY,
            TaskOobStack, OOB_STACK_SIZE);
#elif defined (ENABLE_CAL_SUPPORT)
OSAddTask(CalTask, CAL_PRIORITY,
            TaskCalStack, CAL_STACK_SIZE);
#elif defined (IP_REF_SI_CLIENT)
OSAddTask(RalTask, RAL_PRIORITY,
            TaskRalStack, RAL_STACK_SIZE);
#endif

#ifndef ENABLE_SARFT_SUPPORT
 /* Initialise the iEngine task */
  InitIEngineTask();
#endif

  GetApplicationStack(&TaskAppStack, &app_us_size);

  OSAddTask(TaskApp, APP_PRIORITY,
            TaskAppStack, (USHORT)app_us_size);

#ifdef ENABLE_CORE_NEW_SQLITE_VERSION
    DBENGINE_API_Init();
#endif

#ifdef ENABLE_VWS_SUPPORT
/* Initialize VWS client and Server (Evolution) */
    VWSS_Init();
#endif

/* CQ 1268598 Create the SDBM task */
#ifdef ENABLE_SERVICE_DB_MANAGER
    SDBMCORE_CreateOSTask();
#endif /* ENABLE_SERVICE_DB_MANAGER */

#ifdef ENABLE_SECURE_DATA
    MWClientCreateOSTask();
#endif

#ifdef ENABLE_DCSS_REPROGRAMMING
    InitDcssReprogramTask();
#endif

/*STATISTICSENGINE component will create a task for statisticsengine support This
change is done for Auto Favourites feature support*/
#ifdef ENABLE_STATISTICSENGINE_SUPPORT
    (void)SE_OS_CreateProcess();
#endif

/* CQ 892697 - NDS Dynamic Lite Implementation */
#if defined (ENABLE_EPG_DYNAMIC_ADS_SUPPORT)
    (void)DLTASK_CreateOSTask();
#endif

#ifdef ENABLE_MHC_SDLM_CLIENT
    (void)SDLM_API_TaskInit();
#endif

#ifdef IP_STACK_USED
  OSAddTask(UtilTask, UTIL_PRIORITY,
            TaskUtilStack, UTIL_STACK_SIZE);
#endif /*IP_STACK_USED*/

/* CQ:999926*/
#ifdef FEATURE_MCHAI_DEBUGGER
/* adding 2 tasks - JDWPTask (priority:196) and JDWPProcessTask (priority:197)
   for java debugger support */
   initJDWPTask();
#endif /* FEATURE_MCHAI_DEBUGGER */

#ifdef  FEATURE_REMOTE_PREVIEW
RP_Init();
#endif /* FEATURE_REMOTE_PREVIEW */

#ifdef POWER_MGR_SUPPORT
    OSAddTask(PowerManagerTask,
              POWER_MGR_TASK_PRIORITY,
              TaskPowerMgrStack,
              POWER_MGR_TASK_STACK_SIZE);
#endif /*POWER_MGR_SUPPORT*/

#ifdef ENABLE_EMD_SUPPORT
    DBC_Init();
#endif

#if defined (FEATURE_DAI_SDK) && defined(ENABLE_NOTIFICATION_SERVICES_SUPPORT)
/* dai-sdk required sub modules(RNC) only initialized in dai-sdk-evo MPL instaed of init NS component as it's
 * that will save system resources
 */
#ifndef DISABLE_NS_INIT_FOR_DAI_SDK
    NS_Init();
#endif

/* BEGIN_IRIS_DATA_TMS_PAM_DISABLE_IP */
/* PURPOSE: NS_INIT for IRIS based on platform define.*/
#elif defined (IRIS_CLIENT) && defined(ENABLE_NOTIFICATION_SERVICES_SUPPORT)

#ifndef IRIS_DATA_TMS_PAM_DISABLE_IP
    NS_Init();
#endif
/* END_IRIS_DATA_TMS_PAM_DISABLE_IP */

#elif defined(ENABLE_NOTIFICATION_SERVICES_SUPPORT)
    NS_Init();
#endif

#ifdef ENABLED_WATER_MARKING_SUPPORT
    OSAddTask(WaterMarkTask, WATERMARK_PRIORITY,
              TaskWatermarkStack, WATERMARK_STACK_SIZE);
#endif /* ENABLED_WATER_MARKING_SUPPORT */

  OSAddTask(Task254, T254_PRIORITY,
            Task254Stack, T254_STACK_SIZE);

#ifdef ENABLE_IP_MULTI_PROCESS_ENV_SUPPORT
  IP_Infra_Init();
#endif /* ENABLE_IP_MULTI_PROCESS_ENV_SUPPORT */

#ifdef ENABLE_DIAL_SERVER
/* Initialize DIAL Server (Evolution) */
    DIAL_SERVER_Init();
#endif
#ifdef ENABLE_DBUS_RF4CE_ADAPTOR
    DBUS_RF4CE_Adaptor_init();
#endif
#ifdef ENABLE_MOCA_SUPPORT
    MOCA_API_HelperInit();
    MocaHandlerInit();
#endif /* ENABLE_MOCA_SUPPORT */
#ifdef ENABLE_BRIDGE_SUPPORT
    BridgeHandlerInit();
#endif

#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_ANALYTICS_LOGGER))
    LoggerDBusInit();
#endif

#ifdef ENABLE_REMOTE_QUICKSET
    RQS_API_Init();
#endif /* ENABLE_REMOTE_QUICKSET */

#ifdef FEATURE_DAI_SDK
    DAI_SDK_API_RunLevelRequest (E_DAI_SDK_RUN_LEVEL_REQUEST_STATE_INIT);
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_RunLevelRequest(EMS_RUN_LEVEL_INITIALISE);
    EMS_SRV_SET_CompStatusInBootup(EMS_SRV_BOOTUP_INITCORE_COMPLETE);
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

}


