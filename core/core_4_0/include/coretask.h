/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : CORE 2.5
*  File Name           : coretask.h
*  Author              : David Cox
*  Originated          :
*
*  Description         : System wide core ids, sems, queus, prios and tasks
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.30  $$Author:   natarajanb  $$Date:   Apr 24 2007 11:30:20  $
*
******************************************************************************/

#ifndef _CORETASK_H
#define _CORETASK_H

/* Task Labels */
#define DBM_TASK    (0x00)
#define APP_TASK    (0x01)
#define SVM_TASK    (0x02)
#define MRX_TASK    (0x03)
#define MTX_TASK    (0x04)
#define ECM_TASK    (0x05)
#define EMM_TASK    (0x06)
#define VER_TASK    (0x07)
#define RMT_TASK    (0x08)
#define DMW_TASK    (0x09)
#define STT_TASK    (0x0A)
#define LSD_TASK    (0x0B)
#define DLD_TASK    (0x0C)
/*#define CASM_TASK (0x0D)      Defined in CASM*/
#define SUB_TASK    (0x0E)
#define SDF_TASK    (0x0F)

#define RTC_TASK    (0x10)
#define MFR_TASK    (0x11)

#ifdef GFXTASK_USED
#define GFX_TASK    (0x12)
#endif

#ifdef CMM_USED
#define CMM_TASK    (0x13)
#endif

#ifdef OFS_USED
#define OFS_TASK    (0x14)
#endif

#ifdef ENABLE_STB_TTXT_SUPPORT
#define TTXT_TASK   (0x15)
#endif /*ENABLE_STB_TTXT_SUPPORT*/

#ifdef DSMCC_USED
#define DSM_TASK    (0x16)
#endif

#ifdef HTTPC_USED
#define HTT_TASK    (0x17)
#endif

#ifdef IP_STACK_USED
#define IP_TASK     (0x18)
#endif

#define PSC_TASK            (0x19) /* Program Scheduler and Catalog (PSC) */
#define PES_TASK            (0x1A) /* PES task */
#define PLB_TASK            (0x1B) /* Playback task */
#define REC_TASK            (0x1C) /* Record task */
#define HUFF_TASK           (0x1D) /* Huffman compressor task */
#define TRG_TASK            (0x1E) /* Event monitor trigger task */
#define VOD_CONTROL_TASK    (0x20)
#define STRMGR_TASK         (0x21)
#define PFM_TASK            (0x22)
#define PLAYER_TASK         (0x23)
#ifdef ENABLE_OOB_SUPPORT
#define OOB_TASK (0x24)
#elif defined (ENABLE_CAL_SUPPORT)
#define CAL_TASK (0x24)
#elif defined (IP_REF_SI_CLIENT)
#define RAL_TASK (0x24)
#endif /* ENABLE_OOB_SUPPORT */

#ifdef GIFTASK_USED
#define GIF_TASK            (0x25)
#endif  /* GIFTASK_USED */

#define CRI_TASK            (0x26) /* CRID Resolver Interface task */
#define CRS_TASK            (0x27) /* CRID Resolver Search task */

#ifdef GRAPHICS_DV3_USED
#define OSD_REFRESH_TASK    (0x31)
#endif

/* CQ 1268598 Below macro is used to post the si table events to sdbm task
to update the service db list */

#ifdef ENABLE_SERVICE_DB_MANAGER
#define SDBM_TASK           (0x32)
#define DESTINATION_TASK    SDBM_TASK
#else
#define DESTINATION_TASK    APP_TASK
#endif /* ENABLE_SERVICE_DB_MANAGER */


#ifdef ENABLE_EMD_SUPPORT
#define EMD_SERVICE_TASK           (0x32)
#endif /* ENABLE_EMD_SUPPORT */

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#define HMC_NWMGR_TASK           (0x33)
#endif /* FEATURE_HMC_NWMGR_SUPPORTED */

#ifdef ENABLE_USBCAM_SUPPORT
#define USB_CAM_TASK             (0x34) /* usb cam task */
#endif /* ENABLE_USBCAM_SUPPORT */


#define SEI_ISR     (0x80)
#define DCI_ISR     (0x81)
#define CAI_ISR     (0x82)
#define VID_ISR     (0x83)
#define OQTP_TASK   (0x84)

#ifdef FFS_USED
#define FFS_TASK    (0x85)
#endif

#ifdef CDB_USED
#define CDB_TASK    (0xFE)
#endif

#ifdef ENABLE_MHC_SUPPORT
#define MHC_TASK (0x86)
#endif /* ENABLE_MHC_SUPPORT */

/* Task Identifier for Util Task */
#define UTIL_TASK   (0x87)
#define SATCR_TASK    (0x88)

/* CQ 1288593 : This macro is not under FD as it is used by components outside Core
   such as UMS_DM which might have not inlcuded core makefile where the FD is enabled */
#define UPNP_MGR_TASK  (0x89)

#ifdef ENABLE_IFCC_SUPPORT
#define IFCC_TASK       (0x8A)
#endif /* ENABLE_IFCC_SUPPORT */

#ifdef ENABLE_SECURE_DATA
#define MW_CLIENT_TASK       (0x8B)
#endif /* ENABLE_SECURE_DATA */

#define FTM_TASK        (0x90)

#ifdef ENABLE_VOICE_RECOGNITION
#define RDA_TASK      (0x91)
#endif /* ENABLE_VOICE_RECOGNITION */

#ifdef ENABLED_WATER_MARKING_SUPPORT
#define WATERMARK_TASK (0x92)
#endif /* ENABLED_WATER_MARKING_SUPPORT */

#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
#define QR_CODE_TASK        (0x93)
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

#define DCSS_REPROGRAM_TASK    (0x94)

/* #define SH_TASK_ID     (0xF2) used by system_history component */

/* Task Priorities for 256 tasks version of uCOS

  0-7       NDS-UK (Core very high priority: RTC, etc)
  8-23      Drivers
  24-31     NDS-TI
  32-39     Drivers
  40-47     NDS-TI
  48-55     Drivers
  56-71     NDS-UK
  72-87     Drivers
  88-95     NDS-UK
  96-111    NDS-TI
  112-127   Drivers
  128-175   NDS-UK (Core high priority)
  176-191   Drivers
  192-215   NDS-UK (Core medium priority)
  216-223   NDS-TI (PSC, etc)
  224-231   NDS-UK (Core low priority & App)
  232-239   Drivers
  240-247   NDS-TI
  248-255   NDS-UK (Core very low priority: CMM, etc)
*/

#define RTC_PRIORITY                        (0)
#define POWER_MGR_TASK_PRIORITY             (5)

/* #define CASM_PRIORITY        Defined in CASM */
#ifdef GRAPHICS_DV3_USED
#define OSD_REFRESH_PRIORITY                (89)
#endif
/*
    defined in config.h in usbware.

#define CONFIG_THREAD_CONTROLLER_PRIORITY   (67)
#define CONFIG_THREAD_DSR_PRIORITY          (68)
#define CONFIG_THREAD_CORE_PRIORITY         (69)
#define CONFIG_THREAD_DRIVER_PRIORITY       (70)
#define CONFIG_THREAD_OTHER_PRIORITY        (71)
*/

#define UTIL_PRIORITY           (131)   /* Utility task */

#ifdef HTTPC_USED
#ifdef HTTP_OPTIMIZATION
#define HTT_PRIORITY            (133)
#else
#define HTT_PRIORITY            (198)
#endif
#endif

#define PES_PRIORITY            (134)

#ifdef ENABLE_SUBT_SUPPORT
#define SUB_PRIORITY            (135)
#define SDF_PRIORITY            (136)
#endif /* ENABLE_SUBT_SUPPORT */

#ifdef ENABLE_STB_TTXT_SUPPORT
#define TTXT_PRIORITY           (137)
#endif /*ENABLE_STB_TTXT_SUPPORT*/

#define FFS_PRIORITY            (138)

#define LSD_PRIORITY            (140)
#define DBM_WDG_PRIORITY        (145)

#ifdef ENABLE_VOICE_RECOGNITION
#define RDA_TASK_PRIORITY     (217)
#ifdef ENABLE_VOICE_INJECTION
#define INJECTOR_PRIORITY     (185)
#endif /* ENABLE_VOICE_INJECTION */
#endif /* ENABLE_VOICE_RECOGNITION */

#ifdef IP_STACK_USED
#define IP_PRIORITY             (150)
#endif

/* FTM and SATCR,DCSS doesn't co-exist.  Assigning same priority to all of these tasks */
#define FTM_PRIORITY            (155)
#define SATCR_PRIORITY          (155)
#define DCSS_REPROGRAM_PRIORITY (155)
#define SVM_PRIORITY            (156)

#define PLB_PRIORITY            (160)
#define REC_PRIORITY            (161)
#ifdef ENABLE_USBCAM_SUPPORT
#define USB_CAM_PRIORITY        (162)
#endif /* ENABLE_USBCAM_SUPPORT */

#define MFR_PRIORITY            (165)   /* One lower numerically than DBManager. */
#define DBM_PRIORITY            (166)

#ifdef ENABLED_WATER_MARKING_SUPPORT
#ifndef WATERMARK_PRIORITY
#define WATERMARK_PRIORITY      (194)
#endif /* WATERMARK_PRIORITY */
#endif /* ENABLED_WATER_MARKING_SUPPORT */

#define MDM_PRIORITY            (195)   /* modem task */

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#define HMC_NWMGR_PRIORITY      (197)
#endif


#ifdef ENABLE_IFCC_SUPPORT
#define IFCC_PRIORITY           (199)
#endif /* ENABLE_IFCC_SUPPORT */

#ifdef DSMCC_USED
#define DSM_PRIORITY            (200)
#endif

#ifdef ENABLE_MHC_SUPPORT
#define MHC_PRIORITY            (201)
#endif /* ENABLE_MHC_SUPPORT */
#ifdef OFS_USED
#define OFS_PRIORITY            (202)
#endif
#define OQTP_PRIORITY           (203)
#define IENGINE_PRIORITY        (209)
#define IPDEBUG_PRIORITY        (210)
/*CQ:1922315*/
#ifdef ENABLE_FAST_DEBUG_TRACES
#define FDT_PRIORITY            (210)
#endif
#define TRG_PRIORITY            (211)
#define IP_PRIORITY_STREAMING   (212)
#define VOD_STREAMING_PRIORITY  (213)
#define PFM_TASK_PRIORITY       (214)
#define VOD_CONTROL_PRIORITY    (215)
#ifdef ENABLE_OOB_SUPPORT
#define OOB_PRIORITY            (216)
#elif defined (ENABLE_CAL_SUPPORT)
#define CAL_PRIORITY            (216)
#elif defined (IP_REF_SI_CLIENT)
#define RAL_PRIORITY            (216)
#endif
#ifdef ENABLE_EMD_SUPPORT
#define EMDS_STACK_PRIORITY     (224)
#endif/*ENABLE_EMD_SUPPORT*/

#define PLAYER_PRIORITY         (163)/* Changed to 163 from 225 as the player priority is very low for NonTS Playback in multiprocess env */
#define APP_PRIORITY            (226)
#define CDB_TASK_PRIORITY       (227)
#define CRS_PRIORITY            (228)
#define CRI_PRIORITY            (229)
#define DLD_PRIORITY            (231)

#define AMS_PRIORITY            (247)   /* For XTV this lies in NDS-TI domain */

#ifdef IP_STACK_USED
#define SNMP_PRIORITY           (248)
/* This task had priority as 230. It is changed due to CQ248539 after CDB_TASK was created. Now CDB_TASK has the priority 230. */
#endif

#ifdef GFXTASK_USED
#define GFX_PRIORITY            (249)
#endif


#ifdef GIFTASK_USED
#define GIF_PRIORITY            (250)
#endif  /* GIFTASK_USED */

#define HUFF_PRIORITY           (252)

#ifdef CMM_USED
#define CMM_PRIORITY            (253)
#endif

/* CQ 1288593 : Changing UPNP managet task priority above APP task so that
   all UPNP components would be initialised before APP comes up */
#ifdef ENABLE_UPNP_MANAGER
#define UPNP_MGR_PRIORITY       (223)
#endif

#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
#define QR_CODE_PRIORITY        (251)
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

#define T254_PRIORITY           (254)


/* Semaphores */
extern OS_EVENT *task_sync_sem;
extern OS_EVENT *driver_sync_sem;
extern OS_EVENT *run_core_sem;
extern OS_EVENT *run_test_sem;

#ifdef VG_SESSION_SUPPORT
extern OS_EVENT *vgv_sync_sem;
#endif

#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
extern OS_EVENT *bslcomm_sync_sem;
#endif


extern OS_EVENT *modem_sem;
extern OS_EVENT *g_snmp_start_sem;
extern OS_EVENT *sems_semaphore;
extern OS_EVENT *g_nvram_sem;
/*** CQ762707 ***/
#ifndef AR_BACKWARD_COMPATIBILITY
extern OS_EVENT *video_plane_ctrl_sem;
#endif /* AR_BACKWARD_COMPATIBILITY */

#ifdef PLAYER_USED
extern OS_EVENT *client_sync_sem;
#endif

extern OS_EVENT *ticket_md_sync_sem;

#if defined (DEBUG_OVER_IP_USED) && !defined (CDI)
extern OS_EVENT *ipdebug_eth_sem;
#endif

extern OS_EVENT *heap_mem_sem;

#ifdef ENABLE_ANDROID_PROFILE
extern OS_EVENT *android_sync_sem;
#endif

extern OS_EVENT *pdt_subtable_sync_sem;

/* Queues */
extern OS_EVENT *LSD_EV_QUEUE;
extern OS_EVENT *APP_EV_QUEUE;
extern OS_EVENT *APP_EV_QUEUE_H_PRIORITY;
extern OS_EVENT *DBM_EV_QUEUE;
#ifdef ENABLE_ANDROID_DROID_SETUP
extern OS_EVENT *DROID_EV_QUEUE;
#endif
extern OS_EVENT *MFR_EV_QUEUE;
extern OS_EVENT *DLD_EV_QUEUE;
extern OS_EVENT *SVM_EV_QUEUE;
#ifdef ENABLE_SATCR_SUPPORT
extern OS_EVENT *SATCR_EV_QUEUE;
#endif /* ENABLE_SATCR_SUPPORT */
#ifdef ENABLE_XTV_SUPPORT
extern OS_EVENT *PLB_EV_QUEUE;
extern OS_EVENT *REC_EV_QUEUE;
#endif /* ENABLE_XTV_SUPPORT */
#ifdef ENABLE_USBCAM_SUPPORT
extern OS_EVENT *USB_CAM_EV_QUEUE;
#endif /* ENABLE_USBCAM_SUPPORT */

#ifdef ENABLE_CRID_RESOLVER_SUPPORT
extern OS_EVENT *CRS_EV_QUEUE;
extern OS_EVENT *CRI_EV_QUEUE;
#endif /* ENABLE_CRID_RESOLVER_SUPPORT */
#ifdef ENABLE_SUBT_SUPPORT
extern OS_EVENT *SUB_EV_QUEUE;
#endif /*ENABLE_SUBT_SUPPORT*/
#ifdef ENABLE_STB_TTXT_SUPPORT
extern OS_EVENT *TTXT_EV_QUEUE;
#endif /*ENABLE_STB_TTXT_SUPPORT*/
#ifdef ENABLE_SUBT_SUPPORT
extern OS_EVENT *SDF_EV_QUEUE;
#endif /*ENABLE_SUBT_SUPPORT*/
#ifdef ENABLE_TTML_SUBTITLES
extern OS_EVENT *TTML_EV_QUEUE;
#endif
extern OS_EVENT *PES_EV_QUEUE;
extern OS_EVENT *MDM_EV_QUEUE;
#ifndef CORE_DISABLE_DVBSI
extern OS_EVENT *HUFF_EV_QUEUE;
#endif /* !CORE_DISABLE_DVBSI */
#ifdef GFXTASK_USED
extern OS_EVENT *GFX_EV_QUEUE;
#endif
#ifdef GIFTASK_USED
extern OS_EVENT *GIF_EV_QUEUE;
#endif  /* GIFTASK_USED */
#ifdef OFS_USED
extern OS_EVENT *OFS_EV_QUEUE;
#endif
#ifdef DSMCC_USED
extern OS_EVENT *DSM_EV_QUEUE;
#endif
#ifdef HTTPC_USED
extern OS_EVENT *HTT_EV_QUEUE;
#endif
#ifdef IP_STACK_USED
extern OS_EVENT *IP_EV_QUEUE;
#endif

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
extern OS_EVENT *HMC_NWMGR_EV_QUEUE;
#endif

/* CQ 1268598 */
#ifdef ENABLE_SERVICE_DB_MANAGER
extern OS_EVENT *SDBM_EV_QUEUE;
#endif/* ENABLE_SERVICE_DB_MANAGER */

#ifdef ENABLE_SECURE_DATA
extern OS_EVENT *MW_CLIENT_EV_QUEUE;
#endif /* ENABLE_SECURE_DATA */

#ifdef ENABLE_EMD_SUPPORT
 extern OS_EVENT *EMDS_EV_QUEUE;
#endif

#ifdef CDB_USED
extern OS_EVENT *CDB_EV_QUEUE;
#endif

#ifdef FFS_USED
extern OS_EVENT *FFS_EV_QUEUE;
#endif /* FFS_USED */

#ifdef GRAPHICS_DV3_USED
extern OS_EVENT * OSD_EV_QUEUE;
#endif

#ifdef ENABLE_XTV_SUPPORT
extern OS_EVENT *TRG_EV_QUEUE;
#endif /* ENABLE_XTV_SUPPORT */

#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)
extern OS_EVENT *PFM_EV_QUEUE;
#endif

extern OS_EVENT *PLAYER_EV_QUEUE;
#ifdef ENABLE_OOB_SUPPORT
extern OS_EVENT *OOB_EV_QUEUE;
#endif

extern OS_EVENT *UTIL_EV_QUEUE;

/* CQ 1288593 : This is not under FD as it is used by components outside Core
   such as UMS_DM which might have not inlcuded core makefile where the FD is enabled */
extern OS_EVENT * UPNP_MGR_EV_QUEUE;
#ifdef ENABLE_FTM_SUPPORT
extern OS_EVENT *FTM_EV_QUEUE;
#endif

#ifdef ENABLE_IFCC_SUPPORT
extern OS_EVENT *IFCC_EV_QUEUE;
#endif /* ENABLE_IFCC_SUPPORT */

#ifdef ENABLE_VOICE_RECOGNITION
extern OS_EVENT *VOICE_EV_QUEUE;
#endif /*  ENABLE_VOICE_RECOGNITION  */

#ifdef ENABLED_WATER_MARKING_SUPPORT
extern OS_EVENT *WM_EV_QUEUE;
#endif /* ENABLED_WATER_MARKING_SUPPORT */

#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
extern OS_EVENT *QR_CODE_EV_QUEUE;
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

#ifdef ENABLE_DCSS_REPROGRAMMING
extern OS_EVENT *DCSS_EV_QUEUE;
#endif /*ENABLE_DCSS_REPROGRAMMING*/

extern OS_EVENT *svm_diag_handler_sync_sem;

/* Tasks */
extern void ServiceMonitorTask (void *pdata);
extern void PlaybackCoreTask (void *pdata);
extern void RecordCoreTask (void *pdata);
#ifdef ENABLE_USBCAM_SUPPORT
extern void UsbCamCoreTask (void *pdata);
#endif /* ENABLE_USBCAM_SUPPORT */

extern void EventCRSearchTask(void *pdata);
extern void EventCRInterfaceTask(void *pdata);
extern void DatabaseManagerTask(void *pdata);
extern void DbmWatchdogTask(void *pdata);
extern void MemFreeTask(void *pdata);
extern void LowSpeedTask(void *pdata);
extern void DownloadTask(void *pdata);
extern void Task254(void *pdata);
#ifdef ENABLE_SUBT_SUPPORT
extern void SubtitleTask(void *pdata);
extern void SubDataFilterTask(void *pdata);
#endif /* ENABLE_SUBT_SUPPORT */
extern void PesProcessTask (void *data);
#ifdef ENABLE_STB_TTXT_SUPPORT
extern void TeletextTask(void *data);
#endif /*ENABLE_STB_TTXT_SUPPORT*/

extern void RtcTask(void *pdata);
extern void TaskModem(void *pdata);
extern void TaskApp(void *pdata);
#ifndef CORE_DISABLE_DVBSI
extern void HuffmanCompTask(void *pdata);
#endif /* !CORE_DISABLE_DVBSI */
#ifdef GFXTASK_USED
extern void GfxTask(void *pdata);
#endif
#ifdef GIFTASK_USED
extern void GifTask(void *pdata);
#endif  /* GIFTASK_USED */
#ifdef CMM_USED
extern void CMMTask (void *pdata);
#endif
#ifdef OFS_USED
extern void OfsTask (void *pdata);
#endif
#ifdef DSMCC_USED
extern void DsmccTask(void *pdata);
#endif
#ifdef HTTPC_USED
extern void HttpcTask(void *pdata);
#endif
#ifdef IP_STACK_USED
extern void ipTask(void *pdata);
extern void snmpAgentTask(void *pdata);
#endif

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
extern void HMCNWMgrTask(void *pdata);
#endif


extern void EventTriggerCoreTask (void *pdata);

extern void PlayFromMemoryTask(void *pdata);
extern void PlayerTask(void *pdata);

#ifdef CDB_USED
extern void CDBTask(void *pdata);
#endif

#ifdef ENABLE_FTM_SUPPORT
extern void FTM_Task(void *pdata);
#endif

#ifdef ENABLE_OOB_SUPPORT
extern void OobTask(void *pdata);
#elif defined (ENABLE_CAL_SUPPORT)
extern void CalTask(void *pdata);
#elif defined (IP_REF_SI_CLIENT)
extern void RalTask(void *pdata);
#endif /*ENABLE_OOB_SUPPORT*/
#ifdef GRAPHICS_DV3_USED
extern void OSDRefreshTask(void *pdata);
#endif

#ifdef FFS_USED
extern void FFS_Task(void *pdata);
#endif /* FFS_USED */

#ifdef DEBUG_OVER_IP_USED
extern void IPDebugTask(void *pdata);
#endif

/*CQ:1922315*/
#ifdef ENABLE_FAST_DEBUG_TRACES
extern void fdtTask(void *pdata);
#endif

/* CQ 1268598 */
#ifdef ENABLE_SERVICE_DB_MANAGER
extern void SDBMCORE_CreateOSTask(void);
#endif /* ENABLE_SERVICE_DB_MANAGER */

#ifdef ENABLE_SECURE_DATA
extern void MWClientCreateOSTask(void);
extern void APPROXY_Init(void);
#endif /* ENABLE_SECURE_DATA */

extern void SATCRTask(void *pdata);

#ifdef ENABLE_DCSS_REPROGRAMMING
extern void InitDcssReprogramTask(void);
#endif

extern void UtilTask(void *pdata);
extern void PowerManagerTask(void *pdata);
extern void RP_Init(void);

#ifdef ENABLE_IFCC_SUPPORT
extern void IfccTask(void* pdata);
#endif /* ENABLE_IFCC_SUPPORT */

#ifdef ENABLE_VOICE_RECOGNITION
extern void RemoteDeviceAdapterTask(void *data);
#ifdef ENABLE_VOICE_INJECTION
extern void InjectorTask(void *pdata);
#endif /* ENABLE_VOICE_INJECTION */
#endif /* ENABLE_VOICE_RECOGNITION */

#ifdef ENABLE_DBUS_RF4CE_ADAPTOR
extern void DBUS_RF4CE_Adaptor_init();
#endif

#ifdef ENABLED_WATER_MARKING_SUPPORT
extern void WaterMarkTask(void *pdata);
#endif /* ENABLED_WATER_MARKING_SUPPORT */

#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
extern void QrCodeTask(void* pdata);
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */
#ifdef ENABLE_MOCA_SUPPORT
extern void MocaHandlerInit(void);
#endif /* ENABLE_MOCA_SUPPORT */
#ifdef ENABLE_BRIDGE_SUPPORT
extern void BridgeHandlerInit(void);
#endif

#endif /* #ifndef _CORETASK_H */
