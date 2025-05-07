/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : System
*  File Name           : task254.c
*  Author              : David Cox
*  Originated          :
*
*  Description         : provide synchronisation for the core/app/drivers
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   bharathirajak  $$Date:   Jul 06 2007 12:09:00  $
*
******************************************************************************/

/*General includes */
#ifdef ENABLE_ANDROID_PROFILE
#include <cutils/properties.h>
#endif
#include <stdint.h>
#include "stdio.h"
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "xt_t048.h"

/*HDI Includes */
#include "hdicore.h"
#include "hditype.h"
#include "hdiscart.h"

/*API includes */
#include "apievent.h"
#include "apitype.h"
#include "apisvm.h"
#include "apinvram.h"
#include "apixdbg.h"
#include "apidev.h"

/*Intermodule includes */
#include "coretask.h"
#include "corehdi.h"
#include "ca_core.h"
#include "coredbg.h"
#include "svmdiags.h"

#ifdef ENABLE_BLUETOOTH_SUPPORT
#include "btmanager.h"
#endif
#ifdef ENABLE_VIM_SUPPORT
#include "voiceinputmanager.h"
#endif
#ifdef EXTENDED_NVRAM_SUPPORTED
#include "core_env.h"
#else
#include "core_nv.h"
#endif /* EXTENDED_NVRAM_SUPPORTED */

#include "amsmgr.h"
#ifdef ENABLE_UPNP_MANAGER /* CQ 1288593 */
#include "upnp_mgr.h" /*CQ 1128698*/
#endif

#ifdef ENABLE_PROVISION_SUPPORT
#include "systemitc_api.h"
#include "system_common.h"
#include "xprov_helper.h"
#include "provision_api.h"
#include "provision_init.h"
#endif

#ifdef ENABLE_VC_SUPPORT
#include "vcapi.h"
#endif

extern void CheckAndNotifyPNPDeviceStatusToApp(void);

extern char * MHCore_GetVersion(void);
extern char * GetMHCoreRcsId(void);
extern char * CASM_GetVersion(void);
extern char * GetMHCoreCASMRcsId(void);
extern STATUS SetSTBOpMode (OPERATING_MODES mode, ULONG alarm_duration);
extern void InitializeCoreNvramCache(void);

extern void PnpDeviceInitForPVR(void);

#ifdef ENABLE_ANDROID_PROFILE
static void SetEvoBootCompleteProperty(void);
#endif

#define OS_MAX_TICK_DELAY       (65535)

#ifdef ENABLE_ANDROID_PROFILE
#define BOOT_COMPLETE_PROP      "nds.evo.boot_compeleted"
#define BOOT_COMPLETE_VAL       "1"
#endif

/***************************************************************************
 Function Name  : Task254
 Description    :
 Pre            : None
 Post           : None
 Parameters:    : None
 Global Effects : Unknown
 Returns:       : None
 ***************************************************************************/

void Task254(void *pdata)
{
    UBYTE os_err;
#ifdef TEMPERATURE_CONTROL
    BOOLEAN change_standby;
#endif

    /*Remove warnings as parameter pdata is only required for uniform signature*/
    pdata = pdata;

   OSQEasyPost(NULL, 0, APP_EV_QUEUE, 0x7F, APP_TASK, EV_COMMENCE);
#ifdef ENABLE_BLUETOOTH_SUPPORT
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Task254","calling BTM_Initialise"));
    BTM_Initialise();
#endif
#ifdef ENABLE_VIM_SUPPORT
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Task254","calling VIM_Initialise"));
    VIM_Initialise();
#endif
    OSSemPost(driver_sync_sem);
#if defined(ENABLE_MULTI_PROCESS_FRAMEWORK) || defined(TASK254_DRIVER_SEM_DELAY)
    /*
    * This is temporary workaround, because Task254 is releasing and acquring the semaphore,
    * as a result none of the driver_sync_sem used in SHIM is getting a chance to execute.
    */
    OSTimeDly(10);
#endif
    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);

    if (GetSelfTestStatus() == ST_ENABLED)
    {
        OSSemPost(run_test_sem);
    }
    else
    {
#ifdef NVRAM_MANAGER_SUPPORTED
        /* first init NVRAM device, which may require in other core component inits */
        CORE_InitNvramManager ( );

        /* ULive01471157 - Migrating CORE Area NVRAM Items to ENGINE Area Nvram */
        /* Initialize the cache before it is used by application to read/update */
        InitializeCoreNvramCache();

        /* moved from cmmtask to here */
        {
            /*Initialise the CMM*/
            void Initialise(void);
            Initialise();
        }
#ifdef DOGAN_NVRAM_PATCH
        /**************************************************************************************
         * KBR - 05.07.2007
         * In dogan, we faced a problem as "currently nvram have no free space, but
         * EPG wants to increase 3k more and verifier wants to release 5k from chaining area.
         *  But, nvram manager fails to handle this situation, and returns ERROR to EPG".
         *
         * The reason is EPG request is coming first, all verifier request is coming next. Since
         * NVRAM manager request/resize process is asyncronous, it can only check the free space
         * at the time of request, and thus returns ERROR to EPG.
         *
         * To solve this issue, added chaining area request immediately after nvram manager init,
         * so that it will release 5k before EPG request.
         *
         * NOTE:
         * (1)  Here just 10byte is requested instead of 0 byte for chaining area.
         *      Since, size 0 is assumed as invalid size in nvram manager.
         * (2)  For this release, chaining area request is disabled from verifier lib.
         **************************************************************************************/
        CORE_RequestNvram(CHAINING_AREA_NVRAM, 10) ;
#endif /* DOGAN_NVRAM_PATCH */
        CORE_RemoveNVRAMArea();
#endif /* NVRAM_MANAGER_SUPPORTED */

#ifdef TEMPERATURE_CONTROL
        /* Check if temperature is below threshold before allowing middleware-epg to run */
        change_standby = CheckStartUpTemperature();
#endif /* TEMPERATURE_CONTROL  */

/* CQ 1288593 : Moving UPNP Manager Init Before Task sync sem is posted so that the task would be ready before
                APP Init happens.
                UPNP manager is used for multiple feature switches so one common one
                used to enable it
*/
#ifdef ENABLE_UPNP_MANAGER
        UPNP_MGR_Init(); /*CQ 1128698*/
#endif

        OSSemPost(run_core_sem);
/*
Problem: VG Session Open is called before VG Session Init which resulted in crash.
Reason: Before Task254 calls CA_RunVerifier, engine is starting (after sempost of task_sync_sem in 254) and calling step scan which calls VG Session open for NULL XCONN and VG Session Init is not yet done as it is called in CA_RunVerifier 
Solution: Call CA_RunVerifier before task_sync_sem sem post, and in CA_RunVerifier post the event to CASM task so that run verifier calls are done in CASM task context, so CASM will process RunVerifier event first then only process the Open Session event.
*/

#if defined(FIX_FOR_DELAYED_VGSS_INIT)
        CA_RunVerifier();
#endif
        OSSemPost(task_sync_sem);

       PERF_DBG(("\n>%d:PERF_DBG> Task254 task_sync_sem post1.\n",(int)OSTimeGet()));
#ifdef BOOTUP_PROFILING_ENABLED
        Debug_UpdateBootupTime("task_sync_sem_post1","CORE");
#endif
#ifdef TEMPERATURE_CONTROL
        if (change_standby == TRUE)
        {
            (void)SetSTBOpMode(NORMAL_MODE, 0);
        }
#endif

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Task254","MHCore Version %s",MHCore_GetVersion()));
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Task254","MHCore RCSID %s", GetMHCoreRcsId()));
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Task254","CASM Version %s",CASM_GetVersion()));
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Task254","CASM RCSID %s", GetMHCoreCASMRcsId()));

#if defined(ENABLE_MULTI_PROCESS_FRAMEWORK) && defined(TASK254_TASK_SYNC_SEM_DELAY)
        /*This is temporary workaround for MTK K8 quad core platform, because Task254 is releasing and acquring
            task sync semaphore, as a result some of MW tasks are not getting a chance to execute before Task254*/
        OSTimeDly(3);
#endif
/*Initiazie only for non Mulitprocess for multiprocess it is initialized above */
#if !defined(FIX_FOR_DELAYED_VGSS_INIT)
        /* run the verifier*/
        CA_RunVerifier();
#endif
        /*
            Do AMS init here to ensure it is initialised after everything else.
            Install the version number handler
            We cannot check the ams_enabled flag yet as the EPG probably hasnt set it yet.
        */

        SVM_RegisterDiagnosticHandler(AMSMGR_DiagnosticsHandler);

        OSSemPend(task_sync_sem, 0, &os_err);
        OSSemPost(task_sync_sem);

#ifdef ENABLE_RCE_SUPPORT
        (void)CEB_Init();
        (void)CEBL_API_Init();
#endif

#ifdef BOOTUP_PROFILING_ENABLED
        Debug_UpdateBootupTime("task_sync_sem_post2","CORE");
#endif

        PERF_DBG(("\n>%d:PERF_DBG> Task254 task_sync_sem post2.\n",(int)OSTimeGet()));
        AMSMGR_Start();
        AMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Task254","AMS_Init called"));

#ifdef ENABLE_JUNGO_USB_SUPPORT
        if(COREGetUSBDriverSupportStatus())
        {
            MHCMWIF_InitialiseJungoUSBStack();
        }
#endif

/* if the target platform doesn't have any PnP device handling from
   deviceman then the PnP initalisation needs to be done after all the
   tasks are created.
   projects like Dvrlite, Ext2 partion supported and extended Disk supported
   will get PnP init through XMW_CONMGR_Init() */
#ifdef CORE_CONFIG_HANDLE_PNP_INIT_FOR_PVR
        PnpDeviceInitForPVR();
#endif

        CheckAndNotifyPNPDeviceStatusToApp();
        /*
            OSSemPend(task_sync_sem, OS_NO_TIMEOUT, &os_err);
            do not decommision semaphore because another task may not have used it yet
        */

#ifdef ENABLE_ANDROID_PROFILE
        /*This flag needs to be set for android to resume it's initialization*/
        SetEvoBootCompleteProperty();
#endif

#ifdef ENABLE_CLOUD_SYNC
        CLOUD_SYNC_Init();
#endif
    }
#ifdef ENABLE_BLUETOOTH_SUPPORT
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Task254","calling BTM_Start"));
    BTM_Start();
#endif
#ifdef ENABLE_VIM_SUPPORT
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Task254","calling VIM_Start"));
    VIM_Start();
#endif
#ifdef ENABLE_PROVISION_SUPPORT
    Provision_Init();
#endif

#ifdef ENABLE_VC_SUPPORT
    VC_Init();
#endif

    for (;;)
    {
        OSTimeDly((USHORT)OS_MAX_TICK_DELAY); /* sleep as long as possible */
    }
}

#ifdef ENABLE_ANDROID_PROFILE
/* Set Evolution Boot Complete Property */
static void SetEvoBootCompleteProperty(void)
{
  /* Set Evolution Boot Complete Property to resume Android initialization */
  (void)property_set(BOOT_COMPLETE_PROP, BOOT_COMPLETE_VAL);
}
#endif
