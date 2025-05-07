/*****************************************************************************
*  Copyright (c) 2001  : NDS/CISCO
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS/CISCO Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  dld_fg
*  File Name           :  ndldmgw.c
*  Author              :  souravdu
*  Originated          :  16/04/18
*
*  Description         : This file initiates IPC Software Image download
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   souravdu G  $$Date:   April 16 2018 14:48:56  $
*
******************************************************************************/
/************************************ Connection update handling -*********************************************************
        Tuner unavailable   on NULL destroy connection state will be changed to DLD_MGW_CONNECTION_STATE_NOT_AVAILABLE
                            and download state will be changed to DLD_MGW_IPC_DLD_STATE_WAITING_CONNECTION

        Tuner available     on NULL creation connection state will be changed to DLD_MGW_CONNECTION_STATE_AVAILABLE,
                            and download state will be changed to DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_SCHEDULED & timer
                            will be started, on timer expire state will be changed to DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_INPROGRESS
                            and start download will be called with MHC

        manual tune         on manual tune download state will be changed to DLD_MGW_IPC_DLD_STATE_WAITING_SI, once NIT & BAT
                            acquired if any download is pending state will be changed to DLD_MGW_IPC_DLD_STATE_WAITING_CONNECTION
                            and timer will be started & state will be changed to DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_SCHEDULED,
                            on timer expire state will be changed to DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_INPROGRESS and start download
                            will be called with MHC
                            on NIT & BAT acquire if no download is pending state will be changed to MHCDLD_MGW_IPC_DLD_STATE_IDLE

        eit/step scan       once eit/step scan starts the connection state will be changed to DLD_MGW_CONNECTION_STATE_BUSY and
                            download state will be changed to DLD_MGW_IPC_DLD_STATE_WAITING_CONNECTION. once eit/step scan completed
                            connection state will be changed to DLD_MGW_CONNECTION_STATE_AVAILABLE and download state will be changed
                            to DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_SCHEDULED, timer will be stared, on timer expire state will be changed
                            to DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_INPROGRESS and start download will be called with MHC

******************************************** MHC handling -*********************************************************
        MHC Client creation is done while boot up and available always during the lifecycle of STB.
        While bootup it reads the MHC download configuration for application container, download path & linkage descriptor and sets it accordingly.
        The download path is scanned and in case any partial download file is present, that file will be deleted.
        MHC session is created once we have NIT, BAT and valid xconn is available. EMM received are added in the f_dld_mgw_emm_queue and once
        we acquire receive AC acquired the received EMM's will be processed and added in MHC download queue. We can add more than one file
        in the MHC download queue. Once file added in MHC download queue the EMM queue status will be changed to DLD_MGW_EMM_PROCESSING from
        DLD_MGW_EMM_QUEUED. There can be two kind of interrupts
            1. MHC session suspended ->  In this case MHC session is suspended, even module download will be suspended by MHC. And once MHC is resumed,
                the modules download will be also resumed.

            2. Connection lost -> MHC session is destroyed and any pending EMM queue status is changed to DLD_MGW_EMM_QUEUED. Once the connection is
                restored, the MHC session will be created again and pending EMM queue will be processed.

        AC aquired and module download completion notification is recieved from MHC and we don't process this in MHC context, rather we sent this to
        Downloadtask and then do the action on this.

        Module download finished has following scenarios
            1. One of the scheduled MHC module download has finished
                In this case the particular module
                    a. File name is renamed from XXXXXX_VER.bin to XXXXXX.bin
                    b. Module is closed using MHC API's
                    c. NVRAM entry is updated
                    d. XMPP notification is sent to all connected IP client boxes
                    e. The downloaded EMM is deleted from EMM queue
                    f. Process queue will be called to check whether any pending EMM queue is present
            2. Last module download has finished
                In this case we will repeat the steps from a to e and
                    a - e. Same as point 1.
                    f. As this is last module got downloaded, these is no point of calling ProcessQueue
                    g. Session will be closed
                    h. Downloadcomplete will be notified, so that connection can be released.

**************************************************************************************************************************/

/* General includes */
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "xtv1_037.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apirtc.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "apixdbg.h"
#include "api_ffs.h"
#include "apievent.h"

/* MHC includes */
#include "apimhc.h"

/* core internal includes */
#include "tv_core.h"
#include "coretask.h"
#include "rtc.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "svmipcdld.h"
#include "dldevent.h"
#include "dldcore.h"
#include "coredbg.h"
#include "ndldmgw.h"
#include "null_cons_desc.h"

/* Nvram includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#define DLDMGW_SVM_MAX_WAIT_TIME           300
#define DLDMGW_TIMER_EXPIRY_TIME           3000
#define DLDMGW_MAX_IPC_SOFTWARE_IMAGES      (EPGE_NV_MAX_IPC_SW_IMAGES)
#define DLDMGWMHC_ILLIGAL_MEDIA_CONN       0
#define DLDMGWMHC_DOWNLOAD_INCOMPLETE      0
#define DLDMGWMHC_DOWNLOAD_COMPLETE        1
#define DLDMGWMHC_FILE_EXTN                "bin"
#define DLDMGWMHC_FILE_EXTN_STR_LEN        3
#define DLDMGWMHC_INVALID_FILE             "INVALIDFILE"
#define DLDMGWMHC_MAX_FILE_NAME_LEN        255
#define DLDMGWMHC_MAX_PARALLEL_DOWNLOAD    3
#define DLDMGWMHC_OTA_FILE_LEN_WITHOUT_VER 6
#define DLDMGWMHC_INVALID_EMM_INDEX        0xFE
#define DLDMGWMHC_FILE_NOT_PRESENT         2
#define DLDMGWMHC_MAX_NO_OF_RETRIES        4

typedef enum
{
    NV_NO_SLOT,
    NV_FREE_SLOT,
    NV_EXISTING_SLOT
}NVRAM_SLOT_TYPE;

typedef enum
{
    DLD_MGW_IPC_DLD_STATE_WAITING_SI,                   /* Waiting for Manual Tune to complete */
    DLD_MGW_IPC_DLD_STATE_IDLE,                         /* Ready to serve IPC Software Download */
    DLD_MGW_IPC_DLD_STATE_WAITING_CONNECTION,           /* IPC software Download waiting for xconnection */
    DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_SCHEDULED,         /* IPC sofware download is scheduled */
    DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_INPROGRESS         /* IPC software Download is in progress */

}DLD_MGW_IPC_DLD_STATE;


typedef enum
{
    DLD_MGW_CONNECTION_STATE_UNKNOWN,                   /* NULL consumer state unknown */
    DLD_MGW_CONNECTION_STATE_BUSY,                      /* NULL consumer Busy. Like stepscan, eitscan, manualtune etc ongoing*/
    DLD_MGW_CONNECTION_STATE_AVAILABLE,                 /* NULL consumer is available for software download */
    DLD_MGW_CONNECTION_STATE_NOT_AVAILABLE              /* Null consumer is not available */

}DLD_MGW_CONNECTION_STATE;

typedef enum _DLDMGWMHC_SESSION_STATE
{
    DLDMGWMHC_STATE_UNINITIALIZED = 0,
    DLDMGWMHC_STATE_CLIENT_CREATED,
    DLDMGWMHC_STATE_SESSION_CREATED,
    DLDMGWMHC_STATE_SESSION_SUSPENDED,
    DLDMGWMHC_STATE_SESSION_RESUMING,
    DLDMGWMHC_STATE_SESSION_DOWNLOADING
}DLDMGWMHC_SESSION_STATE;

typedef enum
{
    DLD_MGW_EMM_NONE = 0,
    DLD_MGW_EMM_QUEUED,
    DLD_MGW_EMM_PROCESSING
}DLD_MGW_EMM_STATE;

typedef struct
{
    USHORT          nv_slot_index;
    USHORT          image_version;
    NVRAM_SLOT_TYPE nv_slot_type;
}NVRAM_SLOT_INFO;

typedef struct
{
    IPC_SW_DLD_CONNECTION_UPDATE        connection_update;
    IPC_SW_DLD_CONNECTION_UPDATE_REASON update_reason;
}DLD_PL_NULL_CONSUMER_UPDATE;

typedef struct
{
    MHC_API_HANDLE      session_handle;

}DLD_PL_MHC_AC_ACQUIRED;


typedef struct
{
    MHC_API_HANDLE      module_handle;

}DLD_PL_MHC_MODULE_ACQUIRED;

typedef struct _DLDMGWMHC_CLIENT_INFO
{
    char                        *ipc_ota_file_list[DLDMGWMHC_MAX_PARALLEL_DOWNLOAD];
    UBYTE                       emm_index[DLDMGWMHC_MAX_PARALLEL_DOWNLOAD];
    BOOLEAN                     mhc_module_to_be_closed[DLDMGWMHC_MAX_PARALLEL_DOWNLOAD];
    UBYTE                       max_open_files;
    UBYTE                       no_of_active_download;
    UBYTE                       no_of_retries;
    DLDMGWMHC_SESSION_STATE     mhc_session_state;
    MHC_API_HANDLE              mhc_client_handle;
    MHC_API_HANDLE              mhc_session_handle;
    MHC_API_HANDLE              mhc_module_handle[DLDMGWMHC_MAX_PARALLEL_DOWNLOAD];
    MHC_API_APPLICATION_INFO    mhc_app_info;
    DLDMGWMHC_CONFIG            mhc_ac_config;
}DLDMGWMHC_CLIENT_INFO;

typedef struct
{
    DOWNLOAD_EMM        emm;
    DLD_MGW_EMM_STATE   emm_state;
}DLD_MGW_EMM_QUEUE;

/* Global variables */
static DLDMGWMHC_CLIENT_INFO f_dldmgwmhc_client_info;

/*Global veriables required for IP Client software download*/
static BOOLEAN  f_dld_mgw_nit_acquired = FALSE;
static BOOLEAN  f_dld_mgw_bat_acquired = FALSE;
static USHORT   f_dld_mgw_network_id = 0;
static BOOLEAN  f_dld_mgw_emm_process_enabled = TRUE;

static DLD_MGW_IPC_DLD_STATE    f_dld_mgw_ipc_dld_state = DLD_MGW_IPC_DLD_STATE_WAITING_SI;
static DLD_MGW_CONNECTION_STATE f_dld_mgw_connection_state = DLD_MGW_CONNECTION_STATE_UNKNOWN;

static ULONG f_dld_mgw_timer_handle = API_TIMER_ID_INVALID;

static DLD_MGW_EMM_QUEUE f_dld_mgw_emm_queue[DLDMGW_MAX_IPC_SOFTWARE_IMAGES];

/*Static functions prototype*/
static STATUS  DLDMGWGetNvramSlotForIpcSwImageInfo(NVRAM_SLOT_INFO *nv_slot_info, RX_IDENT receiver_id);
static void    DLDMGWSetIpcDldState(DLD_MGW_IPC_DLD_STATE new_state);
static void    DLDMGWSetConnectionState(DLD_MGW_CONNECTION_STATE new_state);
static void    DLDMGWConnectionAcquire(void);
static void    DLDMGWConnectionRelease(void);
static void    DLDMWGConnectionUpdate(IPC_SW_DLD_CONNECTION_UPDATE_REASON update_reason);
static void    DLDMGWConnectionCreated(void);
static void    DLDMGWConnectionDestroyed(void);
static void    DLDMGWHandleManualTune(void);
static STATUS  DLDMGWSwitchNullToIpcDldTs(void);
static void    DLDMGWDownloadComplete(void);
static BOOLEAN DLDMGWGetPendingDownloadRequest(void);
static void    DLDMGWAttemptDownload(void);
static void    DLDMGWStartDownload(void);
static STATUS  DLDMGWUpdateEmmQueue(DOWNLOAD_EMM *emm);
static void    DLDMGWRemoveEmmFromQueue(UBYTE queue_index);
static void    DLDMGWNullConsumerUpdateCB(XCONNECTION xconn,
                                         IPC_SW_DLD_CONNECTION_UPDATE connection_update,
                                         IPC_SW_DLD_CONNECTION_UPDATE_REASON update_reason);
void DLDMGW_ParseIpcDldEmm(DOWNLOAD_EMM *emm);

static STATUS DLDMGWMHCInit(void);
static STATUS DLDMGWMHCStartDownload(ULONG xconn);
static void   DLDMGWMHCDestroy(void);
static STATUS DLDMGWMHCCreateClient(const char *app_name);
static STATUS DLDMGWMHCCreateSession(UBYTE app_id, USHORT app_root_pid, UBYTE max_open_files, ULONG xconn);
extern STATUS APIGetXconnByType (XCONNECTION *xconnection,  XCONNTYPE xconn_type);
static void   DLDMGWMHCSuspendSession(void);
static void   DLDMGWMHCResumeSession(void);
static STATUS DLDMGWMHCDownloadModule(MHC_API_HANDLE  session_handle, char *file, USHORT file_name_len, MHC_API_HANDLE *module_handle);
static STATUS DLDMGWMHCAcquireFile(MHC_API_HANDLE  session_handle, char *file_name, MHC_API_HANDLE *module_handle, char *file_download_dir);
static STATUS DLDMGWMHCAlloc(ULONG size, void **ptr);
static void   DLDMGWMHCFree(void **ptr);
static void   DLDMGWMHCMhclistner(ULONG client_id, MHC_API_HANDLE_TYPE handle_type,
                     MHC_API_HANDLE file_handle, MHC_API_EVENT event,
                     MHC_API_TAG payload);
static void   DLDMGWMHCClientListner(MHC_API_HANDLE client_handle, MHC_API_EVENT event, MHC_API_TAG payload);
static void   DLDMGWMHCSessionListner(MHC_API_HANDLE session_handle, MHC_API_EVENT event, MHC_API_TAG payload);
static void   DLDMGWMHCModuleListner(MHC_API_HANDLE module_handle, MHC_API_EVENT event, MHC_API_TAG payload);
static STATUS DLDMGWMHCDestroyClient(MHC_API_HANDLE mhc_client_handle);
static STATUS DLDMGWMHCDestroySession(MHC_API_HANDLE mhc_session_handle);
static STATUS DLDMGWMHCCloseModule(MHC_API_HANDLE module_handle);
static void   DLDMGWMHCHandleFileCleanup(char *current_filename, bool download_status, char *file_download_dir);
static void   DLDMGWMHCHandleVersionUpdateCleanup(USHORT  module_index);
static void   DLDMGWMHCProcessQueue(void);
static void   DLDMGWMHCUpdateNVRAM(UBYTE emm_index);
static void   DLDMGWMHCDeletePartialDownloadFiles(const char *root_directory);
#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
extern void   MGWTMS_SendXmppNotification(IPC_STB_SW_DOWNLOAD_INFO *sw_download_info);
#endif /* ENABLE_NOTIFICATION_SERVER_SUPPORT */
#ifdef FEATURE_DISK_SPINDOWN
static void DLDMGWCheckHDDPowerState(void);
static void DLDMGWResetHDDPowerUsage(void);
#endif /* FEATURE_DISK_SPINDOWN */

/***************************************************************************
Function Name   : DLDMGW_Init
Description     : Initialize IP Client software download module
Parameters:     : void
Returns         : None
***************************************************************************/
void DLDMGW_Init(void)
{
    RegisterIpcSwDldConnectionCallback(DLDMGWNullConsumerUpdateCB);
    DLDMGWSetIpcDldState(DLD_MGW_IPC_DLD_STATE_WAITING_SI);
    DLDMGWSetConnectionState(DLD_MGW_CONNECTION_STATE_UNKNOWN);
    memset_s ((void *)f_dld_mgw_emm_queue,(sizeof(DLD_MGW_EMM_QUEUE)*DLDMGW_MAX_IPC_SOFTWARE_IMAGES),0,(sizeof(DLD_MGW_EMM_QUEUE)*DLDMGW_MAX_IPC_SOFTWARE_IMAGES));
    DLDMGWMHCInit();
}

/***************************************************************************
Function Name   : DLDMGW_DisableIpcDldOnHddFormat
Description     : Function to disable IP Client Software Image download on HDD Format
Parameters:     : void
Returns         : void
***************************************************************************/
void DLDMGW_DisableIpcDldOnHddFormat(void)
{
    STORAGE_IPC_SW_IMAGE_INFO   ipc_image_info[DLDMGW_MAX_IPC_SOFTWARE_IMAGES] = {{0}};

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_DisableIpcDldOnHddFormat", " Disable IP Client Image download"));

    /*Disable IP Client DLD EMM processing*/
    f_dld_mgw_emm_process_enabled = FALSE;
    /*Clear any pending download in queue*/
    memset_s ((void *)f_dld_mgw_emm_queue,(sizeof(DLD_MGW_EMM_QUEUE)*DLDMGW_MAX_IPC_SOFTWARE_IMAGES),0,(sizeof(DLD_MGW_EMM_QUEUE)*DLDMGW_MAX_IPC_SOFTWARE_IMAGES));
    /*Stop any ongoing MHC download*/
    DLDMGWMHCDestroy();
    /*Reset NVRAM entry of downloaded IP Client images */
    STORAGE_API_PutIpcSwImageInfo(ipc_image_info);
#ifdef FEATURE_TFTP_SERVER_SUPPORT_ENABLE
    /*Stop TFTP server*/
    APIStopTftpService();
#endif
}

/***************************************************************************
Function Name   : DLDMGW_ParseIpcDldEmm
Description     : Handles IPC software download EMM
Parameters:     : DOWNLOAD_EMM *emm (IN)
Returns         : None
***************************************************************************/
void DLDMGW_ParseIpcDldEmm(DOWNLOAD_EMM *emm)
{
    NVRAM_SLOT_INFO nv_slot_info = {0};

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_ParseIpcDldEmm", " New EMM received is:"));
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_ParseIpcDldEmm", " manufacturer_id:0x%x model_id:0x%x hardware_id:0x%x driver_version:0x%x ird_core_version:0x%x",
                    emm->receiver_id.manufacturer_id,
                    emm->receiver_id.model_id,
                    emm->receiver_id.hardware_id,
                    emm->receiver_id.driver_version,
                    emm->receiver_id.ird_core_version));

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_ParseIpcDldEmm", " download_type:0x%x high_priority:0x%x new_ird_core_version:0x%x switch_on_completion:0x%x user_acceptance:0x%x",
                    emm->download_type,
                    emm->high_priority,
                    emm->new_ird_core_version,
                    emm->switch_on_completion,
                    emm->user_acceptance));
    do
    {
        /*By default EMM processing is enabled, some cases like HDD format we should disable EMM processing to prevent HDD access*/
        if(f_dld_mgw_emm_process_enabled == FALSE)
        {
            DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGW_ParseIpcDldEmm", " EMM processing disabled"));
            break;
        }

        if(DLDMGWGetNvramSlotForIpcSwImageInfo(&nv_slot_info, emm->receiver_id) != OK)
        {
            DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGW_ParseIpcDldEmm", " Failed to read NVRAM"));
            break;
        }

        if(nv_slot_info.nv_slot_type == NV_NO_SLOT)
        {
            DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGW_ParseIpcDldEmm", " No existing/free NVRAM slot to handle this EMM"));
            break;
        }

        if((nv_slot_info.nv_slot_type == NV_EXISTING_SLOT) && (nv_slot_info.image_version == emm->new_ird_core_version))
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_ParseIpcDldEmm", " No version update"));
            break;
        }

        if(DLDMGWUpdateEmmQueue(emm) != OK)
        {
            DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"DLDMGW_ParseIpcDldEmm", " Failed to insert in EMM queue"));
            break;
        }
#ifdef FEATURE_DISK_SPINDOWN
        DLDMGWCheckHDDPowerState();
#else
        DLDMGWAttemptDownload();
#endif /* FEATURE_DISK_SPINDOWN */

    }while(0);
}

/*******************************************************************************************
Function Name   : DLDMGW_TableAcquried
Description     : Handle NIT/BAT update from DLD Task
Parameters:     : void
Returns         : None
*********************************************************************************************/
void DLDMGW_TableAcquried(TABLE_TYPE table, void *payload)
{
    USHORT emm_queue_index = 0;

    if(table == NIT)
    {
        f_dld_mgw_nit_acquired = TRUE;
        f_dld_mgw_network_id = ((DLD_PL_NEW_NIT*)payload)->network_id;
    }
    else if(table == BAT)
    {
        f_dld_mgw_bat_acquired = TRUE;
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_TableAcquried", "Acquried Table %d NIT %d BAT %d",
                        table, f_dld_mgw_nit_acquired, f_dld_mgw_bat_acquired));

    /*This Notification required if EMM received before NIT/BAT or case of manual tune*/
    if((f_dld_mgw_nit_acquired == TRUE) && (f_dld_mgw_bat_acquired == TRUE))
    {
        if(f_dld_mgw_ipc_dld_state == DLD_MGW_IPC_DLD_STATE_WAITING_SI)
        {
            DLDMGWSetConnectionState(DLD_MGW_CONNECTION_STATE_AVAILABLE);

            if (DLDMGWGetPendingDownloadRequest() == TRUE)
            {
                /* Move from Waiting for SI to waiting for Connection */
                DLDMGWSetIpcDldState(DLD_MGW_IPC_DLD_STATE_WAITING_CONNECTION);
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_TableAcquried", "DLDMGWConnectionAcquire() called on NIT/BAT available"));
                DLDMGWConnectionAcquire();
            }
            else
            {
                DLDMGWSetIpcDldState(DLD_MGW_IPC_DLD_STATE_IDLE);
            }
        }
        /*In case of NIT update stop and restart the download*/
        else if((table == NIT) &&
                ((f_dld_mgw_ipc_dld_state == DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_SCHEDULED) ||
                 (f_dld_mgw_ipc_dld_state == DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_INPROGRESS)))
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_TableAcquried", " on NIT update stopping and restarting download"));
            for(emm_queue_index = 0; emm_queue_index < DLDMGW_MAX_IPC_SOFTWARE_IMAGES; emm_queue_index++)
            {
                if(f_dld_mgw_emm_queue[emm_queue_index].emm_state == DLD_MGW_EMM_PROCESSING)
                {
                    f_dld_mgw_emm_queue[emm_queue_index].emm_state = DLD_MGW_EMM_QUEUED;
                }
            }
            DLDMGWMHCDestroy();
            SVM_Set_IpcSwDld_EnableStatus(FALSE);
            DLDMGWSetIpcDldState(DLD_MGW_IPC_DLD_STATE_WAITING_CONNECTION);
            DLDMGWConnectionAcquire();
        }
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_TableAcquried", "exit - dld state %d connection state %d",
                                        f_dld_mgw_ipc_dld_state, f_dld_mgw_connection_state));
}

/*******************************************************************************************
Function Name   : DLDMGW_HandleNullConsumerUpdate
Description     : Handle NULL consumer destroy, create, update Like stepscan, eitscan, manualtune etc ongoing
Parameters:     : void
Returns         : None
*********************************************************************************************/
void DLDMGW_HandleNullConsumerUpdate(void *payload)
{
    DLD_PL_NULL_CONSUMER_UPDATE *pl_null = (DLD_PL_NULL_CONSUMER_UPDATE *)payload;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_HandleNullConsumerUpdate", "called - connection update %d update reason %d",
                        pl_null->connection_update, pl_null->update_reason));


    switch(pl_null->connection_update)
    {
        case NULL_UPDATED:
            DLDMWGConnectionUpdate(pl_null->update_reason);
            break;

        case NULL_DESTROYED:
            DLDMGWConnectionDestroyed();
            break;

        case NULL_CREATED:
            DLDMGWConnectionCreated();
            break;

        default:
            break;
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_HandleNullConsumerUpdate", "exit - dld state %d connection state %d",
                                    f_dld_mgw_ipc_dld_state, f_dld_mgw_connection_state));
}


void DLDMGW_AcAcquired(void *payload)
{
    DLD_PL_MHC_AC_ACQUIRED  *pl;

    pl = (DLD_PL_MHC_AC_ACQUIRED *)payload;

    if (f_dldmgwmhc_client_info.mhc_session_handle == pl->session_handle)
    {
        DLD_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "DLDMGW_AcAcquired",
                "Schduling MHC Modules"));

        DLDMGWMHCProcessQueue();
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "DLDMGW_AcAcquired",
                "Unexpected session_handle 0x%X(expected 0x%X)",
                pl->session_handle,
                f_dldmgwmhc_client_info.mhc_session_handle));
    }
}


void DLDMGW_ModuleAcquired(void *payload)
{
    DLD_PL_MHC_MODULE_ACQUIRED  *pl;
    USHORT  module_index = 0;
#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
    IPC_STB_SW_DOWNLOAD_INFO sw_update_info = {0};
#endif

    pl = (DLD_PL_MHC_MODULE_ACQUIRED *)payload;

    if (pl->module_handle != MHC_API_INVALID_HANDLE)
    {
        for (module_index = 0; module_index < DLDMGWMHC_MAX_PARALLEL_DOWNLOAD; module_index++)
        {
            if (f_dldmgwmhc_client_info.mhc_module_handle[module_index] == pl->module_handle)
            {
                DLDMGWMHCHandleFileCleanup(
                                    f_dldmgwmhc_client_info.ipc_ota_file_list[module_index],
                                    DLDMGWMHC_DOWNLOAD_COMPLETE,
                                    f_dldmgwmhc_client_info.mhc_ac_config.file_download_dir);

                DLDMGWMHCCloseModule(f_dldmgwmhc_client_info.mhc_module_handle[module_index]);
                f_dldmgwmhc_client_info.mhc_module_handle[module_index] = MHC_API_INVALID_HANDLE;

                DLDMGWMHCFree((void **)&f_dldmgwmhc_client_info.ipc_ota_file_list[module_index]);

                DLDMGWMHCUpdateNVRAM(f_dldmgwmhc_client_info.emm_index[module_index]);
#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
                sw_update_info.manufacturer_id = f_dld_mgw_emm_queue[f_dldmgwmhc_client_info.emm_index[module_index]].emm.receiver_id.manufacturer_id;
                sw_update_info.model_id = f_dld_mgw_emm_queue[f_dldmgwmhc_client_info.emm_index[module_index]].emm.receiver_id.model_id;
                sw_update_info.hardware_id = f_dld_mgw_emm_queue[f_dldmgwmhc_client_info.emm_index[module_index]].emm.receiver_id.hardware_id;
                sw_update_info.download_mode = f_dld_mgw_emm_queue[f_dldmgwmhc_client_info.emm_index[module_index]].emm.user_acceptance;
                sw_update_info.download_type = f_dld_mgw_emm_queue[f_dldmgwmhc_client_info.emm_index[module_index]].emm.download_type;
                sw_update_info.version = f_dld_mgw_emm_queue[f_dldmgwmhc_client_info.emm_index[module_index]].emm.new_ird_core_version;

                MGWTMS_SendXmppNotification(&sw_update_info);
#endif
                DLDMGWRemoveEmmFromQueue(f_dldmgwmhc_client_info.emm_index[module_index]);
                f_dldmgwmhc_client_info.emm_index[module_index] = DLDMGWMHC_INVALID_EMM_INDEX;

                --f_dldmgwmhc_client_info.no_of_active_download;
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_ModuleAcquired", " Active Downl[%d]", f_dldmgwmhc_client_info.no_of_active_download));
                /* Reset the retrial counter as one of the module download is success. This will get incremented again once the module download fails */
                f_dldmgwmhc_client_info.no_of_retries = 0;

                if (DLDMGWGetPendingDownloadRequest() == TRUE)
                {
                    DLDMGWMHCProcessQueue();
                }
                else
                {
                    DLDMGWMHCDestroy();
                    DLDMGWDownloadComplete();
                }
                break;
            }
        }
    }
}

void DLDMGW_ModuleAcquisitionFailed(void *payload)
{
    DLD_PL_MHC_MODULE_ACQUIRED  *pl;
    USHORT                      module_index = 0;

    pl = (DLD_PL_MHC_MODULE_ACQUIRED *)payload;

    if (pl->module_handle != MHC_API_INVALID_HANDLE)
    {
        for (module_index = 0; module_index < DLDMGWMHC_MAX_PARALLEL_DOWNLOAD; module_index++)
        {
            if (f_dldmgwmhc_client_info.mhc_module_handle[module_index] == pl->module_handle)
            {
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DLDMGW_ModuleAcquisitionFailed",
                                    "module_index [%d], emm_index [%d]",module_index, f_dldmgwmhc_client_info.emm_index[module_index]));
                DLDMGWMHCHandleFileCleanup(
                                    f_dldmgwmhc_client_info.ipc_ota_file_list[module_index],
                                    DLDMGWMHC_DOWNLOAD_INCOMPLETE,
                                    f_dldmgwmhc_client_info.mhc_ac_config.file_download_dir);

                DLDMGWMHCCloseModule(f_dldmgwmhc_client_info.mhc_module_handle[module_index]);
                f_dldmgwmhc_client_info.mhc_module_handle[module_index] = MHC_API_INVALID_HANDLE;

                DLDMGWMHCFree((void **)&f_dldmgwmhc_client_info.ipc_ota_file_list[module_index]);

                --f_dldmgwmhc_client_info.no_of_active_download;
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_ModuleAcquisitionFailed", " Active Downl[%d]", f_dldmgwmhc_client_info.no_of_active_download));

                f_dldmgwmhc_client_info.no_of_retries++;

                /* In case module is not getting downloaded due to acquisition or timed out error, retry as per the configuration number */
                /* and then delete the entry from the EMM queue, only the next EMM will trigger this download again */
                if(f_dldmgwmhc_client_info.no_of_retries < DLDMGWMHC_MAX_NO_OF_RETRIES)
                {
                    f_dld_mgw_emm_queue[f_dldmgwmhc_client_info.emm_index[module_index]].emm_state = DLD_MGW_EMM_QUEUED;
                    DLDMGWMHCProcessQueue();
                }
                else
                {
                    DLDMGWRemoveEmmFromQueue(f_dldmgwmhc_client_info.emm_index[module_index]);
                    f_dldmgwmhc_client_info.emm_index[module_index] = DLDMGWMHC_INVALID_EMM_INDEX;
                    if (DLDMGWGetPendingDownloadRequest() == FALSE)
                    {
                        DLDMGWMHCDestroy();
                        DLDMGWDownloadComplete();
                    }
                }
                break;
            }
        }
    }
}


/***************************************************************************************************
Function Name   : DLDMGW_StartDownload
Description     : On IP client software download timer expire, switch NULL to required TS and start download with MHC
Parameters:     : void
Returns         : None
****************************************************************************************************/
void DLDMGW_StartDownload(void)
{
    STATUS status = NOT_OK;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_StartDownload", "called - dld state %d connection state %d",
                                                f_dld_mgw_ipc_dld_state, f_dld_mgw_connection_state));

    status = DLDMGWSwitchNullToIpcDldTs();
    if(status == STATUS_CONTINUE)   /*NULL switch not required as NULL is on required TS*/
    {
        SVM_Set_IpcSwDld_EnableStatus(TRUE);
        DLDMGWSetIpcDldState(DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_INPROGRESS);
        DLDMGWStartDownload();
    }
    else if(status == OK)    /*NULL switch to required TS requested, will start download on NULL creation*/
    {
        DLDMGWSetIpcDldState(DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_SCHEDULED);
    }
    else if(status != OK)   /*NULL switch failed, try download on next EMM*/
    {
        DLDMGWSetIpcDldState(DLD_MGW_IPC_DLD_STATE_WAITING_CONNECTION);
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_StartDownload", "exit - dld state %d connection state %d",
                                                    f_dld_mgw_ipc_dld_state, f_dld_mgw_connection_state));
}

/*Handle service monitor notification on NULL consumer change*/
static void DLDMGWNullConsumerUpdateCB(XCONNECTION xconn,
                                         IPC_SW_DLD_CONNECTION_UPDATE connection_update,
                                         IPC_SW_DLD_CONNECTION_UPDATE_REASON update_reason)
{
    DLD_PL_NULL_CONSUMER_UPDATE pl_null = {0};
    ULONG ret_ev = 0;
    DLD_PL_SYNC_RETURN  ret_pl;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWNullConsumerUpdateCB", "xconn %d connection_update %d update_reason %d",
                        xconn, connection_update, update_reason));

    pl_null.connection_update = connection_update;
    pl_null.update_reason = update_reason;

    OSQEasyPostSyncTimeout(&pl_null,
                        sizeof (DLD_PL_NULL_CONSUMER_UPDATE),
                        DLD_EV_QUEUE,
                        SVM_TASK,
                        DLD_TASK,
                        DLD_EV_NULL_CONSUMER_UPDATE,
                        &ret_ev,
                        &ret_pl,
                        sizeof(DLD_PL_SYNC_RETURN),
                        DLDMGW_SVM_MAX_WAIT_TIME);
}


/*Used to get NVRAM slot to update/compare IP client software image info*/
static STATUS DLDMGWGetNvramSlotForIpcSwImageInfo(NVRAM_SLOT_INFO *nv_slot_info, RX_IDENT receiver_id)
{
    STATUS  status = ERROR;
    USHORT  nv_index = 0;
    USHORT  nv_free_slot_index = 0;
    BOOLEAN nv_free_slot_found = FALSE;
    STORAGE_IPC_SW_IMAGE_INFO ipc_image_info[DLDMGW_MAX_IPC_SOFTWARE_IMAGES] = {{0}};

    nv_slot_info->nv_slot_type = NV_NO_SLOT;
    nv_slot_info->nv_slot_index = 0;
    nv_slot_info->image_version = 0;

    status = STORAGE_API_GetIpcSwImageInfo(ipc_image_info);

    if(status == OK)
    {
        for(nv_index = 0; nv_index<DLDMGW_MAX_IPC_SOFTWARE_IMAGES; nv_index++)
        {
            if( (ipc_image_info[nv_index].manufacture_id == receiver_id.manufacturer_id) &&
                (ipc_image_info[nv_index].model_id == receiver_id.model_id) &&
                (ipc_image_info[nv_index].hardware_id == receiver_id.hardware_id))
            {
                nv_slot_info->image_version = ipc_image_info[nv_index].version;
                nv_slot_info->nv_slot_index = nv_index;
                nv_slot_info->nv_slot_type = NV_EXISTING_SLOT;
                break;
            }
            else if((ipc_image_info[nv_index].manufacture_id == 0) &&
                    (ipc_image_info[nv_index].model_id == 0) &&
                    (ipc_image_info[nv_index].hardware_id == 0) &&
                    (nv_free_slot_found == FALSE))
            {
                nv_free_slot_index = nv_index;
                nv_free_slot_found = TRUE;
            }
        }

        if((nv_free_slot_found == TRUE) && (nv_slot_info->nv_slot_type != NV_EXISTING_SLOT))
        {
            nv_slot_info->nv_slot_index = nv_free_slot_index;
            nv_slot_info->nv_slot_type = NV_FREE_SLOT;
        }
    }

    return status;
}

/* Handle NULL consumer update Like stepscan, eitscan, manualtune etc ongoing*/
static void DLDMWGConnectionUpdate(IPC_SW_DLD_CONNECTION_UPDATE_REASON update_reason)
{
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMWGConnectionUpdate", "called - dld state %d connection state %d",
                                f_dld_mgw_ipc_dld_state, f_dld_mgw_connection_state));

    if(update_reason == UPDATE_REASON_MANUALTUNE)
    {
        DLDMGWHandleManualTune();
        DLDMGWSetConnectionState(DLD_MGW_CONNECTION_STATE_BUSY);
        DLDMGWMHCSuspendSession();
    }
    else if((update_reason == UPDATE_REASON_STEPSCAN_STARTED)
        || (update_reason == UPDATE_REASON_EITSCAN_STARTED))
    {
        DLDMGWConnectionRelease();
        DLDMGWSetConnectionState(DLD_MGW_CONNECTION_STATE_BUSY);
        DLDMGWMHCSuspendSession();
    }
    else if ((update_reason == UPDATE_REASON_EITSCAN_STOPPED)
        || (update_reason == UPDATE_REASON_STEPSCAN_STOPPED))
    {
        DLDMGWConnectionAcquire();
        DLDMGWSetConnectionState(DLD_MGW_CONNECTION_STATE_AVAILABLE);
    }
    else if(update_reason != UPDATE_REASON_NONE)
    {
        DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"DLDMGWUpdateConnectionState", "update reason %d not supported",update_reason));
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMWGConnectionUpdate", "exit - dld state %d connection state %d",
                                    f_dld_mgw_ipc_dld_state, f_dld_mgw_connection_state));
}

/*Handle NULL consumer update on manual tune*/
static void DLDMGWHandleManualTune(void)
{
    DELIVERY_DESC delivery = {0};

    f_dld_mgw_bat_acquired = FALSE;
    f_dld_mgw_nit_acquired = FALSE;

    /*  In download progress if different transponder is locked through manual tune, while restarting
            download new delivery descriptor shlould be backed up, so reset the the old backup */
    if(f_dld_mgw_ipc_dld_state == DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_INPROGRESS)
    {
        SVM_IpcSwDld_UpdateDeliveryDescriptorBackup(&delivery);
    }

    DLDMGWConnectionRelease();
    DLDMGWSetIpcDldState(DLD_MGW_IPC_DLD_STATE_WAITING_SI);
}

/* Handle NULL consumer create update*/
static void DLDMGWConnectionCreated(void)
{
    /* Null consumer got created. */
    if (DLD_MGW_CONNECTION_STATE_NOT_AVAILABLE == f_dld_mgw_connection_state)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWConnectionCreated", "set connection available"));
        DLDMGWSetConnectionState(DLD_MGW_CONNECTION_STATE_AVAILABLE);
        DLDMGWConnectionAcquire();
    }
    else if ((DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_SCHEDULED == f_dld_mgw_ipc_dld_state)&&
             (SVM_Get_IpcSwDld_EnableStatus() == TRUE))
    {
        /*NULL consumer created on requested TS, start download*/
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWConnectionCreated", "NULL created on linkage service, starting download"));
        DLDMGWSetIpcDldState(DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_INPROGRESS);
        DLDMGWStartDownload();
    }
}

/* Handle NULL consumer destroy update*/
static void DLDMGWConnectionDestroyed(void)
{
    if ((DLD_MGW_CONNECTION_STATE_BUSY != f_dld_mgw_connection_state) &&
        /*Once download is scheduled NULL switch will happen, previous NULL will be destroyed, so ignore the destroy call*/
        !((DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_SCHEDULED == f_dld_mgw_ipc_dld_state)&&
          (SVM_Get_IpcSwDld_EnableStatus() == TRUE)))
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWConnectionDestroyed", "set connection not available"));
        DLDMGWConnectionRelease();
        DLDMGWSetConnectionState(DLD_MGW_CONNECTION_STATE_NOT_AVAILABLE);
    }
}


/*Handle IP Client software download when NULL consumer is available*/
static void DLDMGWConnectionAcquire(void)
{
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWConnectionAcquire", "called - dld state %d connection state %d",
                            f_dld_mgw_ipc_dld_state, f_dld_mgw_connection_state));

    switch(f_dld_mgw_ipc_dld_state)
    {
        case DLD_MGW_IPC_DLD_STATE_IDLE:
        case DLD_MGW_IPC_DLD_STATE_WAITING_SI:
        case DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_SCHEDULED:
        case DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_INPROGRESS:
            /* Do Nothing */
            break;

        case DLD_MGW_IPC_DLD_STATE_WAITING_CONNECTION:
            /*start timer, on timer expiry start download*/
            DLDMGWSetIpcDldState(DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_SCHEDULED);
            if(OK != TimerSetTimerEx(&f_dld_mgw_timer_handle, DLDMGW_TIMER_EXPIRY_TIME,
                                          DLD_EV_QUEUE, DLD_TASK, DLD_TASK, DLD_EV_START_IPC_SOFTWARE_DOWNLOAD))
            {
                DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWConnectionAcquire", " timer creation failed"));
            }
            break;

        default:
            /* Do Nothing */
            break;
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWConnectionAcquire", "exit - dld state %d connection state %d",
                                f_dld_mgw_ipc_dld_state, f_dld_mgw_connection_state));

}

/*Handle IP Client software download when NULL consumer is not available*/
static void DLDMGWConnectionRelease(void)
{
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWConnectionRelease", "called - dld state %d connection state %d",
                                f_dld_mgw_ipc_dld_state, f_dld_mgw_connection_state));

    switch(f_dld_mgw_ipc_dld_state)
    {
        case DLD_MGW_IPC_DLD_STATE_IDLE:
        case DLD_MGW_IPC_DLD_STATE_WAITING_CONNECTION:
        case DLD_MGW_IPC_DLD_STATE_WAITING_SI:
            /* Do Nothing */
            break;

        case DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_SCHEDULED:
             /*Cancel the timer Disable IP Client software download and set state to waiting connection*/
            if(f_dld_mgw_timer_handle != API_TIMER_ID_INVALID)
            {
                TimerClearTimerEx(DLD_TASK, f_dld_mgw_timer_handle);
            }

        case DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_INPROGRESS:
            SVM_Set_IpcSwDld_EnableStatus(FALSE);
            DLDMGWSetIpcDldState(DLD_MGW_IPC_DLD_STATE_WAITING_CONNECTION);
            break;

        default:
            /* Do Nothing */
            break;
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWConnectionRelease", "exit - dld state %d connection state %d",
                                    f_dld_mgw_ipc_dld_state, f_dld_mgw_connection_state));
}


static void DLDMGWSetIpcDldState(DLD_MGW_IPC_DLD_STATE new_state)
{
    f_dld_mgw_ipc_dld_state = new_state;
}

static void DLDMGWSetConnectionState(DLD_MGW_CONNECTION_STATE new_state)
{
    f_dld_mgw_connection_state = new_state;
}

/*Will be called when download is completed*/
static void DLDMGWDownloadComplete(void)
{
    DLDMGWSetIpcDldState(DLD_MGW_IPC_DLD_STATE_IDLE);
    OSQEasyPost(NULL, 0, SVM_EV_QUEUE, DLD_TASK, SVM_TASK, SVM_EV_DISABLE_IPC_DLD);
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWDownloadComplete", " dld state %d connection state %d",
                                    f_dld_mgw_ipc_dld_state, f_dld_mgw_connection_state));
}

/*Handle NULL consumer switch to required TS for IP Client software download*/
static STATUS DLDMGWSwitchNullToIpcDldTs(void)
{
    STATUS status = ERROR;
    SERVICE_REF service_ref = {0};
    UBYTE *linkage_buffer = NULL; /*private data not required*/
    USHORT linkage_length = 0;
    DELIVERY_DESC delivery = {0};

    do{
        if(f_dld_mgw_network_id == 0)
        {
            DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWSwitchNullToIpcDldTs", " Invalid network id"));
            status = ERROR;
            break;
        }

        if( (f_dldmgwmhc_client_info.mhc_ac_config.linkage_desc_type == 0) ||
            (f_dldmgwmhc_client_info.mhc_ac_config.linkage_desc_type == 0xFF))
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWSwitchNullToIpcDldTs", "linkage type not set,considering image on all TS"));
            status = STATUS_CONTINUE;
            break;
        }

        if((status = APIGetNITLinkageDescriptor(f_dld_mgw_network_id,f_dldmgwmhc_client_info.mhc_ac_config.linkage_desc_type,
                                linkage_buffer,&linkage_length,&service_ref))!= OK)
        {
            DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWSwitchNullToIpcDldTs", " Failed to get linkage service"));
            break;
        }
        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWSwitchNullToIpcDldTs", " linkage service [0x%x,0x%x,0x%x]",
                                service_ref.service_id,service_ref.transport_stream_id,service_ref.original_network_id));

        delivery.tag = GetNULLConsumerDescriptorTag();
        if((status = GetDeliveryDescriptor(&service_ref, &delivery)) != OK)
        {
            DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWSwitchNullToIpcDldTs", " Failed to get delivery descriptor for linkage service"));
            break;
        }

        if (TRUE == SVM_IpcSwDld_IsDeliveryEquivalentWithNull(&delivery))
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWSwitchNullToIpcDldTs", " NULL on linkage service, no NULL switch required"));
            status = STATUS_CONTINUE;
            break;
        }

        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWSwitchNullToIpcDldTs", " NULL is switching to linkage service"));
        OSQEasyPost(&service_ref, sizeof(SERVICE_REF), SVM_EV_QUEUE, DLD_TASK, SVM_TASK, SVM_EV_ENABLE_IPC_DLD);
        status = OK;

    }while(0);

    return status;
}

/*This function will check if any IP Client download request EMM pending*/
static BOOLEAN DLDMGWGetPendingDownloadRequest(void)
{
    BOOLEAN status = FALSE;
    USHORT  queue_index = 0;

    for(queue_index = 0; queue_index<DLDMGW_MAX_IPC_SOFTWARE_IMAGES; queue_index++)
    {
        if(f_dld_mgw_emm_queue[queue_index].emm_state != DLD_MGW_EMM_NONE)
        {
            status = TRUE;
            break;
        }
    }

    return status;
}

/*On IP Client download EMM receive, attempt to start download*/
static void DLDMGWAttemptDownload(void)
{
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWAttemptDownload", "called - dld state %d connection state %d",
                                        f_dld_mgw_ipc_dld_state, f_dld_mgw_connection_state));

    if(DLDMGWGetPendingDownloadRequest() == TRUE)
    {
        switch (f_dld_mgw_ipc_dld_state)
        {
            case DLD_MGW_IPC_DLD_STATE_IDLE:
                if (f_dld_mgw_connection_state != DLD_MGW_CONNECTION_STATE_AVAILABLE)
                {
                    DLDMGWSetIpcDldState(DLD_MGW_IPC_DLD_STATE_WAITING_CONNECTION);
                }
                else
                {
                    DLDMGW_StartDownload();
                }
                break;

            case DLD_MGW_IPC_DLD_STATE_WAITING_SI:
                /* NIT and BAT not acquired yet. Do nothing */
            case DLD_MGW_IPC_DLD_STATE_WAITING_CONNECTION:
                /* Already waiting for an connection. Do nothing. */
            case DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_SCHEDULED:
                /* Already download is scheduled. Do nothing */
                break;
            case DLD_MGW_IPC_DLD_STATE_IPC_SW_DLD_INPROGRESS:
                /* Already download is in progress. Check if any new EMM is added in the queue */
                DLDMGWMHCProcessQueue();
                break;
        }
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWAttemptDownload", "exit - dld state %d connection state %d",
                                            f_dld_mgw_ipc_dld_state, f_dld_mgw_connection_state));
}

/*Start IP Client software download on NULL connection available*/
static void DLDMGWStartDownload(void)
{
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWStartDownload", "start download with MHC"));
    DLDMGWMHCStartDownload((XCONNECTION)STARTUP_XCONNECTION);
}

static STATUS DLDMGWMHCInit()
{
    STATUS      status = NOT_OK;
    errno_t     err_status = EINVAL;
    USHORT      indx;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCInit", "Entry"));

    err_status = memset_s((void *)&f_dldmgwmhc_client_info, sizeof(DLDMGWMHC_CLIENT_INFO), 0, sizeof(DLDMGWMHC_CLIENT_INFO));

    for (indx = 0; indx < DLDMGWMHC_MAX_PARALLEL_DOWNLOAD; indx++)
    {
        f_dldmgwmhc_client_info.emm_index[indx] = DLDMGWMHC_INVALID_EMM_INDEX;
        f_dldmgwmhc_client_info.mhc_module_handle[indx] = MHC_API_INVALID_HANDLE;
    }

    if(err_status == EOK)
    {
        status = CLIENT_GetIpcSwDownloadConfig(&f_dldmgwmhc_client_info.mhc_ac_config);
        if(status == OK)
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCInit", "DLDMGWMHCCreateClient Dir [%s]",f_dldmgwmhc_client_info.mhc_ac_config.file_download_dir));
            f_dldmgwmhc_client_info.max_open_files = f_dldmgwmhc_client_info.mhc_ac_config.mhc_ac_info.max_open_files;
            status = DLDMGWMHCCreateClient(f_dldmgwmhc_client_info.mhc_ac_config.mhc_ac_info.app_name);
            if(status != OK)
            {
                DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCInit", "DLDMGWMHCCreateClient status [0x%x]",status));
            }
            /* Check and delete the partial earlier downloaded files  */
            DLDMGWMHCDeletePartialDownloadFiles(f_dldmgwmhc_client_info.mhc_ac_config.file_download_dir);
        }
        else
        {
            f_dldmgwmhc_client_info.max_open_files = 0;
            DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCInit", " CLIENT_GetIpcSwDownloadConfig Failed"));
        }
    }
    return status;
}

static STATUS DLDMGWMHCStartDownload(ULONG xconn)
{
    STATUS              status = NOT_OK;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCStartDownload", "Entry"));

    status = DLDMGWMHCCreateSession(f_dldmgwmhc_client_info.mhc_ac_config.mhc_ac_info.app_id,
                                       f_dldmgwmhc_client_info.mhc_ac_config.mhc_ac_info.app_root_pid,
                                       f_dldmgwmhc_client_info.mhc_ac_config.mhc_ac_info.max_open_files,
                                       xconn);
    if(status != OK)
    {
        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCStartDownload", " DLDMGWMHCCreateSession Failed"));
        /* No point in keeping the client active without the session */
        DLDMGWMHCDestroy();
    }

    return status;
}

static void DLDMGWMHCDestroy(void)
{
    USHORT module_index;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCDestroy", "State [%d]",f_dldmgwmhc_client_info.mhc_session_state));

    switch(f_dldmgwmhc_client_info.mhc_session_state)
    {
        case DLDMGWMHC_STATE_SESSION_DOWNLOADING:
        case DLDMGWMHC_STATE_SESSION_RESUMING:
        case DLDMGWMHC_STATE_SESSION_SUSPENDED:
            /* This is to ensure that we have closed all the opened modules */
            for(module_index = 0; module_index < DLDMGWMHC_MAX_PARALLEL_DOWNLOAD; module_index++)
            {
                if (f_dldmgwmhc_client_info.mhc_module_handle != MHC_API_INVALID_HANDLE)
                {
                    DLDMGWMHCCloseModule(f_dldmgwmhc_client_info.mhc_module_handle[module_index]);
                    f_dldmgwmhc_client_info.mhc_module_handle[module_index] = MHC_API_INVALID_HANDLE;
                }
            }
            /* Fall through */
        case DLDMGWMHC_STATE_SESSION_CREATED:
            DLDMGWMHCDestroySession(f_dldmgwmhc_client_info.mhc_session_handle);
            f_dldmgwmhc_client_info.mhc_session_handle = MHC_API_INVALID_HANDLE;
            break;
        default:
            break;
    }
    f_dldmgwmhc_client_info.mhc_session_state = DLDMGWMHC_STATE_CLIENT_CREATED;
#ifdef FEATURE_DISK_SPINDOWN
    DLDMGWResetHDDPowerUsage();
#endif /* FEATURE_DISK_SPINDOWN */

}

static STATUS DLDMGWMHCCreateClient(const char *app_name)
{
    STATUS              status = NOT_OK;
    MHC_API_TAG         data = NULL;
    MHC_API_CLIENT_INFO client_info = {{0}};
    MHC_API_STATUS      mhc_status = MHC_API_STATUS_NOT_OK;
    errno_t             err_status = EINVAL;

    mhc_status = MHC_API_Init(data);
    if ((mhc_status == MHC_API_STATUS_OK) || (mhc_status == MHC_API_STATUS_MHC_ALREADY_INITIALIZED))
    {
        err_status = strncpy_s((char *)client_info.app_name, DLDMGWMHC_MAX_APP_NAME_LEN,
                               (char*)app_name, (DLDMGWMHC_MAX_APP_NAME_LEN - 1));
        if(err_status == EOK)
        {
            client_info.listener = (MHC_API_CLIENT_LISTENER)DLDMGWMHCMhclistner;
            client_info.user_context = 0; /* Only one client so intialize it */
            mhc_status = MHC_API_CLIENT_CreateClient(&client_info, &(f_dldmgwmhc_client_info.mhc_client_handle));
            if (mhc_status == MHC_API_STATUS_OK)
            {
                f_dldmgwmhc_client_info.mhc_session_state = DLDMGWMHC_STATE_CLIENT_CREATED;
                status = OK;
            }
            else
            {
                DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCCreateClient", "MHC_API_CLIENT_CreateClient Failed"));
            }
        }
        else
        {
            DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCCreateClient", "strncpy_s Failed [0x%x]",err_status));
        }
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCCreateClient", "MHC_API_Init Failed [0x%x]",mhc_status));
    }

    return status;
}

static STATUS DLDMGWMHCCreateSession(UBYTE app_id, USHORT app_root_pid, UBYTE max_open_files, ULONG xconn)
{
    STATUS                  status = NOT_OK;
    MHC_API_STATUS          mhc_status = MHC_API_STATUS_NOT_OK;
    MHC_API_SESSION_INFO    session_info = {0,};

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCCreateSession", "Entry in state [%d]",f_dldmgwmhc_client_info.mhc_session_state));
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCCreateSession", " app_id[%d] app_root_pid [%d] max_open_files [%d] xconn [%d]",
                                                    app_id, app_root_pid, max_open_files, xconn));

    if(f_dldmgwmhc_client_info.mhc_session_state == DLDMGWMHC_STATE_CLIENT_CREATED)
    {
        session_info.app_id =           app_id;
        session_info.app_pid =          app_root_pid;
        session_info.flags =            MHC_API_SESSION_FLAG_ACQUIRE_AC;
        session_info.max_open_files =   max_open_files;
        session_info.media_connection = xconn;
        session_info.extra_data_count = 0;
        session_info.extra_data =       NULL;

        mhc_status = MHC_API_SESSION_CreateSession(f_dldmgwmhc_client_info.mhc_client_handle,
                                                    &f_dldmgwmhc_client_info.mhc_session_handle, &session_info);

        if (mhc_status == MHC_API_STATUS_OK)
        {
            f_dldmgwmhc_client_info.mhc_session_state = DLDMGWMHC_STATE_SESSION_CREATED;
            status = OK;
        }
        else
        {
            DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCCreateSession", "MHC_API_SESSION_CreateSession Failed [0x%x]",mhc_status));
        }
    }
    else if(f_dldmgwmhc_client_info.mhc_session_state >= DLDMGWMHC_STATE_SESSION_CREATED)
    {
        DLDMGWMHCResumeSession();
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCCreateSession", "DLDMGWMHCResumeSession Finished"));
        status = OK; /* As we keep trying to resume, don't destroy while resuming */
    }
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCCreateSession", "Exiting with status [%d]",status));
    return status;
}

static void DLDMGWMHCMhclistner(  ULONG client_id,
                                MHC_API_HANDLE_TYPE handle_type,
                                MHC_API_HANDLE file_handle,
                                MHC_API_EVENT event,
                                MHC_API_TAG payload)
{
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCMhclistner", " Handle Type [0x%x]",handle_type));
    switch(handle_type)
    {
        case MHC_API_HANDLE_TYPE_CLIENT:
            DLDMGWMHCClientListner(file_handle, event, payload);
            break;
        case MHC_API_HANDLE_TYPE_SESSION:
            DLDMGWMHCSessionListner(file_handle, event, payload);
            break;
        case MHC_API_HANDLE_TYPE_MODULE:
            DLDMGWMHCModuleListner(file_handle, event, payload);
            break;
        default:
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCMhclistner", "Invalid Handle Type [0x%x]",handle_type));
            break;
    }
}

static void DLDMGWMHCClientListner( MHC_API_HANDLE client_handle,
                                                MHC_API_EVENT event,
                                                MHC_API_TAG payload)
{
    MHC_API_APPLICATION_INFO *mhc_app_info = (MHC_API_APPLICATION_INFO*)payload;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCClientListner", "event ID [0x%x]",event));

    switch(event)
    {
        case MHC_API_EVENT_CLIENT_APPLICATION_FOUND:
            /* Application is found, create session and initiate download */
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCClientListner",
                                    "AppId =[%d], root_pid=[%d], app_name =[%s]",
                                    mhc_app_info->app_id, mhc_app_info->root_pid, mhc_app_info->app_name));
            break;
        case MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND:
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCClientListner", "MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND"));
            /* Application not found, Do nothing. Wait for the session events for any action */
            break;
        case MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS:
            /* Do Nothing */
            break;
        default:
            break;
        }
}

static void DLDMGWMHCSessionListner(MHC_API_HANDLE session_handle,
                                                  MHC_API_EVENT event,
                                                  MHC_API_TAG payload)
{
    OS_STATUS               status = NOT_OK;
    DLD_PL_MHC_AC_ACQUIRED  ac_acquired;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCSessionListner", "event ID [0x%x]",event));

    switch(event)
    {
        case MHC_API_EVENT_SESSION_AC_ACQUIRED:
            ac_acquired.session_handle = session_handle;

            status = OSQEasyPost(
                        &ac_acquired,
                        sizeof(DLD_PL_MHC_AC_ACQUIRED),
                        DLD_EV_QUEUE,
                        MHC_TASK,
                        DLD_TASK,
                        DLD_EV_MHC_AC_ACQUIRED);

            if (status == OK)
            {
                DLD_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"DLDMGWMHCSessionListner", "AC Acquired notified to DLD Task session_handle 0x%X", session_handle));
            }
            else
            {
                DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"DLDMGWMHCSessionListner", "Notifying Ac Acquired FAILED session_handle 0x%X", session_handle));
            }
            break;

        case MHC_API_EVENT_SESSION_SUSPENDED:
            /* Application Not found. fall-through */
        case MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS:
            f_dldmgwmhc_client_info.mhc_session_state = DLDMGWMHC_STATE_SESSION_SUSPENDED;
            f_dldmgwmhc_client_info.mhc_app_info.media_connection = DLDMGWMHC_ILLIGAL_MEDIA_CONN;
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCSessionListner", "Session Suspended"));
            /* Do nothing, wait for the session again and try to acquire the module again */
            break;

        case MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS:
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCSessionListner", "Resume status [0x%x]",(MHC_API_STATUS)payload));
            if ((MHC_API_STATUS)payload == MHC_API_STATUS_OK)
            {
                f_dldmgwmhc_client_info.mhc_session_state = DLDMGWMHC_STATE_SESSION_DOWNLOADING;
            }
            else
            {
                f_dldmgwmhc_client_info.mhc_session_state = DLDMGWMHC_STATE_SESSION_SUSPENDED;
                f_dldmgwmhc_client_info.mhc_app_info.media_connection = DLDMGWMHC_ILLIGAL_MEDIA_CONN;
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCSessionListner", "Retry Resume"));
                DLDMGWMHCResumeSession();
            }
            break;

        case MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS:
            /* Do Nothing */
            break;

        default:
            break;
    }
}

static void DLDMGWMHCModuleListner( MHC_API_HANDLE module_handle,
                                                 MHC_API_EVENT event,
                                                 MHC_API_TAG payload)
{
    STATUS                      status = NOT_OK;
    DLD_PL_MHC_MODULE_ACQUIRED  mod_acquired;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCModuleListner", "event ID [0x%x] module_handle [0x%x]",event, module_handle));

    switch(event)
    {
        case MHC_API_EVENT_MODULE_OPENED:
            mod_acquired.module_handle = module_handle;

            status = OSQEasyPost(
                        &mod_acquired,
                        sizeof(DLD_PL_MHC_MODULE_ACQUIRED),
                        DLD_EV_QUEUE,
                        MHC_TASK,
                        DLD_TASK,
                        DLD_EV_MHC_MODULE_ACQUIRED);

            if (status == OK)
            {
                DLD_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"DLDMGWMHCSessionListner", "Module Acquired notified to DLD Task module_handle 0x%X", module_handle));
            }
            else
            {
                DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"DLDMGWMHCSessionListner", "Notifying Module Acquired FAILED module_handle 0x%X", module_handle));
            }

            break;

        case MHC_API_EVENT_MODULE_ACQUISITION_FAILED:
        case MHC_API_EVENT_MODULE_TIMED_OUT:
        case MHC_API_EVENT_MODULE_CLIENT_MEMORY_INADEQUATE_STATUS:
            /* Change the processing status of the EMM and restart the acquisitation of the file/module
               don't change or invalidate the MHC session here */
            mod_acquired.module_handle = module_handle;

            status = OSQEasyPost(
                        &mod_acquired,
                        sizeof(DLD_PL_MHC_MODULE_ACQUIRED),
                        DLD_EV_QUEUE,
                        MHC_TASK,
                        DLD_TASK,
                        DLD_EV_MHC_RETRY_MODULE_ACQUISITION);

            if (status == OK)
            {
                DLD_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"DLDMGWMHCSessionListner", "Retrial of Module Acquired notified to DLD Task module_handle 0x%X", module_handle));
            }
            else
            {
                DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"DLDMGWMHCSessionListner", "Retrial of Notifying Module Acquired FAILED module_handle 0x%X", module_handle));
            }
            break;
        case MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS:
            /* Do Nothing */
            break;
        default:
            break;
    }
}

static void DLDMGWMHCSuspendSession(void)
{
    MHC_API_STATUS  mhc_status;

    switch(f_dldmgwmhc_client_info.mhc_session_state)
    {
        case DLDMGWMHC_STATE_SESSION_CREATED:
        case DLDMGWMHC_STATE_SESSION_RESUMING:
        case DLDMGWMHC_STATE_SESSION_DOWNLOADING:
            mhc_status = MHC_API_SESSION_SuspendSession(f_dldmgwmhc_client_info.mhc_session_handle);
            f_dldmgwmhc_client_info.mhc_session_state = DLDMGWMHC_STATE_SESSION_SUSPENDED;
            DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCSuspendSession", " MHC_API_SESSION_SuspendSession Status [0x%x]",mhc_status));
            break;
        default:
            DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCSuspendSession", " MHC Suspend not required in this state [%d]", f_dldmgwmhc_client_info.mhc_session_state));
            break;
    }
}
static void DLDMGWMHCResumeSession(void)
{
    USHORT          module_index;
    MHC_API_STATUS  mhc_status       = MHC_API_STATUS_NOT_OK;

    /* Assign current Xconnection to MHC */
    f_dldmgwmhc_client_info.mhc_app_info.media_connection = (XCONNECTION)STARTUP_XCONNECTION;
    mhc_status = MHC_API_SESSION_AssignConnection(f_dldmgwmhc_client_info.mhc_session_handle,
                                                  f_dldmgwmhc_client_info.mhc_app_info.media_connection);
    if (mhc_status == MHC_API_STATUS_OK)
    {
        mhc_status = MHC_API_SESSION_ResumeSession(f_dldmgwmhc_client_info.mhc_session_handle);
        if (mhc_status == MHC_API_STATUS_OK)
        {
            /* Set the state to running if Resume session is success */
            f_dldmgwmhc_client_info.mhc_session_state = DLDMGWMHC_STATE_SESSION_RESUMING;
            for (module_index = 0; module_index < DLDMGWMHC_MAX_PARALLEL_DOWNLOAD; module_index++)
            {
                if ((f_dldmgwmhc_client_info.mhc_module_to_be_closed[module_index] == TRUE) &&
                    (f_dldmgwmhc_client_info.mhc_module_handle[module_index] != MHC_API_INVALID_HANDLE))
                {
                    DLDMGWMHCHandleVersionUpdateCleanup(module_index);
                    f_dldmgwmhc_client_info.mhc_module_to_be_closed[module_index] = FALSE;
                }
            }
            /* Process the pending EMMs here in case its not picked earlier */
            DLDMGWMHCProcessQueue();
        }
        else
        {
            /* Set the media connection as Illegal if Resume session failed */
            f_dldmgwmhc_client_info.mhc_app_info.media_connection = DLDMGWMHC_ILLIGAL_MEDIA_CONN;
            DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCResumeSession", " MHC_API_SESSION_ResumeSession Failed [0x%x]",mhc_status));
        }
    }
    else
    {
        /* Set the media connection as Illegal if Resume session failed */
        f_dldmgwmhc_client_info.mhc_app_info.media_connection = DLDMGWMHC_ILLIGAL_MEDIA_CONN;
        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCResumeSession", " MHC_API_SESSION_AssignConnection Failed [0x%x]",mhc_status));
    }
}

static STATUS DLDMGWMHCDownloadModule(MHC_API_HANDLE  session_handle, char *file, USHORT file_name_len, MHC_API_HANDLE *module_handle)
{
    STATUS                  status = NOT_OK;
    MHC_API_STATUS          mhc_status = MHC_API_STATUS_NOT_OK;
    USHORT                  module_count = 0;
    USHORT                  total_module_count = 0;
    USHORT                  module_index = 0;
    MHC_API_NM_MODULE_INFO  *module_info = NULL;
    int                     safec_ret_status = EOK;

    if((f_dldmgwmhc_client_info.mhc_session_state == DLDMGWMHC_STATE_SESSION_CREATED) ||
        (f_dldmgwmhc_client_info.mhc_session_state == DLDMGWMHC_STATE_SESSION_RESUMING))
    {
        if (module_handle != NULL)
        {
            mhc_status = MHC_API_ACNM_GetModuleCount(session_handle, &module_count);
            if (mhc_status == MHC_API_STATUS_OK)
            {
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCDownloadModule", " MHC_API_ACNM_GetModuleCount module_count[%d]",module_count));
                status = DLDMGWMHCAlloc((module_count * sizeof(MHC_API_NM_MODULE_INFO)), (void **)&module_info);
                if(status == OK)
                {
                    mhc_status = MHC_API_ACNM_GetModuleInfoByIndex(session_handle, 0,
                                            module_count, module_info, &total_module_count);
                    if(mhc_status == MHC_API_STATUS_OK)
                    {
                        status = DLDMGWMHC_FILE_NOT_PRESENT;
                        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCDownloadModule", " MHC_API_ACNM_GetModuleInfoByIndex total_module_count[%d]",total_module_count));
                        for (module_index = 0; module_index < module_count; module_index++)
                        {
                            /* Check whether any update is there for us or not */
                            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCDownloadModule", " Available Module [%d][%s]",module_index,module_info[module_index].name));

                            if(ERR_IS_OK(strncmp_s((char *)module_info[module_index].name, DLDMGWMHC_MAX_FILE_NAME_LEN, file, file_name_len,&safec_ret_status)) && !(safec_ret_status))
                            {
                                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCDownloadModule", " Filename match [%s] Initiate download",module_info[module_index].name));
                                status = DLDMGWMHCAcquireFile(session_handle,
                                            file,
                                            module_handle,
                                            f_dldmgwmhc_client_info.mhc_ac_config.file_download_dir);
                                break;
                            }
                        }
                    }
                    else
                    {
                        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCDownloadModule", " MHC_API_ACNM_GetModuleInfoByIndex Failed[0x%x]",mhc_status));
                    }
                    DLDMGWMHCFree((void **)&module_info);
                }
                else
                {
                    DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCDownloadModule", " DLDMGWMHCAlloc Failed status [%d]", status));
                }
            }
            else
            {
                DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCDownloadModule", " MHC_API_ACNM_GetModuleCount Failed [0x%x]",mhc_status));
            }
        }
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCDownloadModule", " Session is not created yet! Wait [%d]",f_dldmgwmhc_client_info.mhc_session_state));
    }
    return status;
}

static STATUS DLDMGWMHCAcquireFile(MHC_API_HANDLE  session_handle, char *file_name, MHC_API_HANDLE *module_handle, char *file_download_dir)
{
    STATUS          status = NOT_OK;
    MHC_API_STATUS  mhc_status = MHC_API_STATUS_NOT_OK;
    char            file_path[DLDMGWMHC_MAX_FILE_NAME_LEN];

    snprintf(file_path, DLDMGWMHC_MAX_FILE_NAME_LEN, "%s/%s",file_download_dir, file_name);
    mhc_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                       (MHC_API_HANDLE *)module_handle,
                                       (UBYTE *)file_name,
                                       MHC_API_MODULE_STORAGE_TYPE_POSIX,
                                       (MHC_API_TAG)&file_path);

    if (mhc_status == MHC_API_STATUS_OK)
    {
        f_dldmgwmhc_client_info.no_of_active_download++;
        status = OK;
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCAcquireFile", " MHC_API_ACNM_OpenModuleByName Module Handle [0x%x] Active Downl[%d]", *module_handle, f_dldmgwmhc_client_info.no_of_active_download));
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCAcquireFile", " MHC_API_ACNM_OpenModuleByName FAILED status :[0x%x]",mhc_status));
    }
    return status;
}

static STATUS DLDMGWMHCCloseModule(MHC_API_HANDLE mhc_module_handle)
{
    STATUS          status = NOT_OK;
    MHC_API_STATUS  mhc_status = MHC_API_STATUS_NOT_OK;

    if(mhc_module_handle == MHC_API_INVALID_HANDLE)
    {
        /* Already freed, don't return error for this case */
        return OK;
    }
    mhc_status = MHC_API_MODULE_CloseModule(mhc_module_handle);
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCCloseModule", " MHC_API_MODULE_CloseModule Status [0x%x]",mhc_status));
    /* If the module is partial downloaded, closemodule will fail; so don't check the error status for it. Proceed with Delete the module */
    mhc_status = MHC_API_MODULE_DeleteModule(mhc_module_handle);
    if(mhc_status == MHC_API_STATUS_OK)
    {
        status = OK;
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCCloseModule", " MHC_API_MODULE_DeleteModule Failed[0x%x]",mhc_status));
    }
    return status;
}

static STATUS DLDMGWMHCDestroySession(MHC_API_HANDLE mhc_session_handle)
{
    STATUS          status = NOT_OK;
    MHC_API_STATUS  mhc_status = MHC_API_STATUS_NOT_OK;

    mhc_status = MHC_API_SESSION_DestroySession(mhc_session_handle);
    if(mhc_status == MHC_API_STATUS_OK)
    {
        status = OK;
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCDestroySession", " MHC_API_CLIENT_DestroyClient Failed[0x%x]",mhc_status));
    }
    return status;
}

static STATUS DLDMGWMHCDestroyClient(MHC_API_HANDLE mhc_client_handle)
{
    STATUS status = NOT_OK;
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;

    mhc_status = MHC_API_CLIENT_DestroyClient(mhc_client_handle);
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCDestroyClient", " MHC_API_CLIENT_DestroyClient status :[0x%x]",mhc_status));
    if(mhc_status == MHC_API_STATUS_OK)
    {
        status = OK;
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCDestroyClient", " MHC_API_CLIENT_DestroyClient Failed"));
    }
    return status;
}

static STATUS DLDMGWMHCAlloc(ULONG size, void **ptr)
{
    STATUS status = NOT_OK;
    if((size > 0) && (ptr != NULL))
    {
        *ptr = APIPseudoMalloc(size);

        if(*ptr != NULL)
        {
            memset(*ptr,0x0,size);
            status = OK;
        }
        else
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCAlloc", " Unable to allocate memory of size [%x]",size));
        }
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCAlloc", " Invalid Args"));
    }

    return status;
}

static void DLDMGWMHCFree(void **ptr)
{
    if((ptr != NULL) && (*ptr != NULL))
    {
        APIPseudoFree(*ptr);
        *ptr = NULL;
    }
}

static void DLDMGWMHCHandleVersionUpdateCleanup(USHORT  module_index)
{
    if(f_dldmgwmhc_client_info.mhc_module_handle[module_index] != MHC_API_INVALID_HANDLE)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCHandleVersionUpdateCleanup", " Close and Delete Partial download file"));
        DLDMGWMHCHandleFileCleanup(
                                f_dldmgwmhc_client_info.ipc_ota_file_list[module_index],
                                DLDMGWMHC_DOWNLOAD_INCOMPLETE,
                                f_dldmgwmhc_client_info.mhc_ac_config.file_download_dir);

        DLDMGWMHCCloseModule(f_dldmgwmhc_client_info.mhc_module_handle[module_index]);
        f_dldmgwmhc_client_info.mhc_module_handle[module_index] = MHC_API_INVALID_HANDLE;

        DLDMGWMHCFree((void **)&f_dldmgwmhc_client_info.ipc_ota_file_list[module_index]);
        f_dldmgwmhc_client_info.emm_index[module_index] = DLDMGWMHC_INVALID_EMM_INDEX;
        --f_dldmgwmhc_client_info.no_of_active_download;
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCHandleVersionUpdateCleanup", " Active Downl[%d]", f_dldmgwmhc_client_info.no_of_active_download));
    }
}

static void DLDMGWMHCHandleFileCleanup(char *current_filename, bool download_status, char *file_download_dir)
{
    errno_t         err_status = EINVAL;
    struct stat     mystat;
    char            temp_filename[DLDMGWMHC_MAX_FILE_NAME_LEN] = {0,};
    char            ipc_ota_complete_filename[DLDMGWMHC_MAX_FILE_NAME_LEN] = {0,};

    if(current_filename == NULL || file_download_dir == NULL)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCHandleFileCleanup", " NULL Filename"));
        return;
    }

    snprintf(ipc_ota_complete_filename, DLDMGWMHC_MAX_FILE_NAME_LEN, "%s/%s", file_download_dir, current_filename);

    /*  1. Delete the existing file if any for the same IPC box
            2. Rename the file by removing the version from the filename
            3. Download status will tell that download was successfully completed  or not
                In case download is not completed, delete the file */
    switch(download_status)
    {
        case DLDMGWMHC_DOWNLOAD_COMPLETE:
            /* Check the old update file existance  and delete it if exists */
            err_status = strncpy_s((char *)temp_filename, DLDMGWMHC_MAX_APP_NAME_LEN,
                                   (char*)current_filename, strlen(current_filename));
            if(err_status != EOK)
            {
                DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCHandleFileCleanup", " strncpy_s Failed Errno [%d]",err_status));
                break;
            }
            temp_filename[6] = '\0';
            snprintf(ipc_ota_complete_filename, DLDMGWMHC_MAX_FILE_NAME_LEN, "%s/%s.%s", file_download_dir, temp_filename,DLDMGWMHC_FILE_EXTN);
            /* Fall through */
        case DLDMGWMHC_DOWNLOAD_INCOMPLETE:
            /* Delete the file */
            if (stat(ipc_ota_complete_filename, &mystat) == 0)
            {
               if (S_ISREG(mystat.st_mode))
               {
                  err_status = unlink(ipc_ota_complete_filename);
                  DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCHandleFileCleanup", " File[%s] deleted Status [%d]",ipc_ota_complete_filename, err_status));
                  if(err_status != 0)
                  {
                    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCHandleFileCleanup", " File[%s] deleted Failed with Errno [%d]",ipc_ota_complete_filename, errno));
                  }
               }
            }
            else
            {
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCHandleFileCleanup", " File[%s] Not present",ipc_ota_complete_filename));
            }
            break;
    }
    /*  Rename the new OTA file which is downloaded, from XXXXXX_version.bin to XXXXXX.bin
            Loader doesn't understand the filename which has "_version" */
    if(download_status == DLDMGWMHC_DOWNLOAD_COMPLETE)
    {
        snprintf(temp_filename, DLDMGWMHC_MAX_FILE_NAME_LEN, "%s/%s", file_download_dir, current_filename);
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCHandleFileCleanup", " Rename [%s] To [%s]",temp_filename, ipc_ota_complete_filename));
        err_status = rename(temp_filename, ipc_ota_complete_filename);
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCHandleFileCleanup", " Rename Status [%d]",err_status));
    }
}

static void DLDMGWMHCUpdateNVRAM(UBYTE emm_index)
{
    NVRAM_SLOT_INFO             nvram_slot = {0};
    STORAGE_IPC_SW_IMAGE_INFO   ipc_image_info[DLDMGW_MAX_IPC_SOFTWARE_IMAGES] = {{0,},};
    STATUS                      status = ERROR;
    USHORT                      index = 0;
    DOWNLOAD_EMM                *emm_info;

    if(emm_index == DLDMGWMHC_INVALID_EMM_INDEX)
    {
        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCUpdateNVRAM", " Invalid EMM Queue Index"));
        return;
    }

    emm_info = (DOWNLOAD_EMM *)&f_dld_mgw_emm_queue[emm_index].emm;
    status  = DLDMGWGetNvramSlotForIpcSwImageInfo(&nvram_slot, emm_info->receiver_id);

    if(OK == status)
    {
        index = nvram_slot.nv_slot_index;
        status = STORAGE_API_GetIpcSwImageInfo(ipc_image_info);
        if(OK == status)
        {
            switch(nvram_slot.nv_slot_type)
            {
                case NV_FREE_SLOT:
                    ipc_image_info[index].manufacture_id = emm_info->receiver_id.manufacturer_id;
                    ipc_image_info[index].model_id = emm_info->receiver_id.model_id;
                    ipc_image_info[index].hardware_id = emm_info->receiver_id.hardware_id;
                    ipc_image_info[index].download_mode = emm_info->user_acceptance;
                    ipc_image_info[index].download_type = emm_info->download_type;
                    /*fall through*/
                case NV_EXISTING_SLOT:
                    ipc_image_info[index].version = emm_info->new_ird_core_version;
                    /* Update the NVRAM entry */
                    status = STORAGE_API_PutIpcSwImageInfo(ipc_image_info);
                    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCUpdateNVRAM", " STORAGE_API_PutIpcSwImageInfo [%d] Index[%d]",status, index));
                    break;
                case NV_NO_SLOT:
                    DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCUpdateNVRAM", " FIXME"));
                    break;
            }
        }
        else
        {
            DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCUpdateNVRAM", " STORAGE_API_GetIpcSwImageInfo Failed [%d]",status));
        }
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWMHCUpdateNVRAM", " DLDMGWGetNvramSlotForIpcSwImageInfo Failed [%d]",status));
    }
}

static void DLDMGWMHCProcessQueue(void)
{
    USHORT      emm_index;
    USHORT      free_slot = 0;
    STATUS      status = NOT_OK;
    USHORT      file_name_len = 0;
    int         bytes_written;

    for (emm_index =0; ((emm_index < DLDMGW_MAX_IPC_SOFTWARE_IMAGES) && (f_dldmgwmhc_client_info.no_of_active_download < DLDMGWMHC_MAX_PARALLEL_DOWNLOAD)); emm_index++)
    {
        if (f_dld_mgw_emm_queue[emm_index].emm_state == DLD_MGW_EMM_QUEUED)
        {
            for (;free_slot < DLDMGWMHC_MAX_PARALLEL_DOWNLOAD; free_slot++)
            {
                if (f_dldmgwmhc_client_info.mhc_module_handle[free_slot] == MHC_API_INVALID_HANDLE)
                {
                    status = DLDMGWMHCAlloc(DLDMGWMHC_MAX_FILE_NAME_LEN,
                                            (void **)&f_dldmgwmhc_client_info.ipc_ota_file_list[free_slot]);
                    if (status == OK)
                    {
                        bytes_written = snprintf(f_dldmgwmhc_client_info.ipc_ota_file_list[free_slot],
                                                    DLDMGWMHC_MAX_FILE_NAME_LEN,
                                                    "%02X%02X%02X_%3X.bin",
                                                    f_dld_mgw_emm_queue[emm_index].emm.receiver_id.manufacturer_id,
                                                    f_dld_mgw_emm_queue[emm_index].emm.receiver_id.model_id,
                                                    f_dld_mgw_emm_queue[emm_index].emm.receiver_id.hardware_id,
                                                    f_dld_mgw_emm_queue[emm_index].emm.new_ird_core_version);

                        file_name_len = (USHORT) bytes_written;

                        status = DLDMGWMHCDownloadModule(
                                    f_dldmgwmhc_client_info.mhc_session_handle,
                                    f_dldmgwmhc_client_info.ipc_ota_file_list[free_slot],
                                    file_name_len,
                                    &f_dldmgwmhc_client_info.mhc_module_handle[free_slot]);
                        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DLDMGWMHCProcessQueue",
                                    "free_slot [%d], emm_index [%d]",free_slot, emm_index));
                        if (status == OK)
                        {
                            f_dldmgwmhc_client_info.emm_index[free_slot] = emm_index;
                            f_dld_mgw_emm_queue[emm_index].emm_state = DLD_MGW_EMM_PROCESSING;

                            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "DLDMGWMHCProcessQueue",
                                    "Schedule module %s",
                                    f_dldmgwmhc_client_info.ipc_ota_file_list[free_slot]));
                        }
                        else
                        {
                            DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                    "DLDMGWMHCProcessQueue",
                                    "Failed to schedule module %s",
                                    f_dldmgwmhc_client_info.ipc_ota_file_list[free_slot]));

                            DLDMGWMHCFree((void **)&f_dldmgwmhc_client_info.ipc_ota_file_list[free_slot]);
                            /* Check if the failure reason is because of the file is not getting carouseled, if so then remove the entry from
                                                   EMM queue*/
                            if (status == DLDMGWMHC_FILE_NOT_PRESENT)
                            {
                                DLDMGWRemoveEmmFromQueue(emm_index);
                            }
                        }
                    }
                    break; /* Added in the download queue; process the next EMM */
                }
            }

        }
    }
}

static STATUS DLDMGWUpdateEmmQueue(DOWNLOAD_EMM *emm)
{
    STATUS  status = ERROR;
    USHORT  queue_index = 0;
    USHORT  module_index = 0;
    USHORT  queue_free_slot_index = 0;
    BOOLEAN queue_free_slot_found = FALSE;

    for(queue_index = 0; queue_index < DLDMGW_MAX_IPC_SOFTWARE_IMAGES; queue_index++)
    {
        if( (f_dld_mgw_emm_queue[queue_index].emm.receiver_id.manufacturer_id == emm->receiver_id.manufacturer_id) &&
            (f_dld_mgw_emm_queue[queue_index].emm.receiver_id.model_id == emm->receiver_id.model_id) &&
            (f_dld_mgw_emm_queue[queue_index].emm.receiver_id.hardware_id == emm->receiver_id.hardware_id))
        {
            if(emm->new_ird_core_version == f_dld_mgw_emm_queue[queue_index].emm.new_ird_core_version)
            {
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWUpdateEmmQueue", " EMM with same version already in queue"));
            }
            else
            {
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWUpdateEmmQueue", " version change of queued EMM"));

                if (f_dld_mgw_emm_queue[queue_index].emm_state == DLD_MGW_EMM_PROCESSING)
                {
                    for (module_index = 0; module_index < DLDMGWMHC_MAX_PARALLEL_DOWNLOAD; module_index++)
                    {
                        if (f_dldmgwmhc_client_info.emm_index[module_index] == queue_index)
                        {
                            if(f_dldmgwmhc_client_info.mhc_session_state == DLDMGWMHC_STATE_SESSION_SUSPENDED)
                            {
                            /* Mark the module to be closed as this was already getting downloaded,
                                                Closing of the module doesn't work when the MHC session is suspended, so
                                                close the module when we resume the MHC session */
                                f_dldmgwmhc_client_info.mhc_module_to_be_closed[module_index] = TRUE;
                            }
                            else
                            {
                                DLDMGWMHCHandleVersionUpdateCleanup(module_index);
                            }
                        }
                    }
                }
                memcpy_s((void *)&f_dld_mgw_emm_queue[queue_free_slot_index].emm,sizeof(DOWNLOAD_EMM),(void *)emm, sizeof(DOWNLOAD_EMM));
                f_dld_mgw_emm_queue[queue_index].emm_state = DLD_MGW_EMM_QUEUED;
            }
            queue_free_slot_found = FALSE;
            status = OK;
            break;
        }
        else if((f_dld_mgw_emm_queue[queue_index].emm.receiver_id.manufacturer_id == 0) &&
                (f_dld_mgw_emm_queue[queue_index].emm.receiver_id.model_id == 0) &&
                (f_dld_mgw_emm_queue[queue_index].emm.receiver_id.hardware_id == 0) &&
                (queue_free_slot_found == FALSE))
        {
            queue_free_slot_index = queue_index;
            queue_free_slot_found = TRUE;
        }
    }

    if(queue_free_slot_found == TRUE)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWUpdateEmmQueue", " inserting EMM in queue free slot"));

        memcpy_s((void *)&f_dld_mgw_emm_queue[queue_free_slot_index].emm,sizeof(DOWNLOAD_EMM),(void *)emm, sizeof(DOWNLOAD_EMM));
        f_dld_mgw_emm_queue[queue_free_slot_index].emm_state = DLD_MGW_EMM_QUEUED;
        status = OK;
    }


    return status;
}

/* Remove the processed EMM from EMM queue */
static void DLDMGWRemoveEmmFromQueue(UBYTE queue_index)
{
    if(queue_index >= DLDMGW_MAX_IPC_SOFTWARE_IMAGES)
    {
        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDMGWRemoveEmmFromQueue", " Invalid EMM Queue Index"));
        return;
    }
    memset_s ((void *)(f_dld_mgw_emm_queue + queue_index),sizeof(DLD_MGW_EMM_QUEUE),0,sizeof(DLD_MGW_EMM_QUEUE));
}

static void DLDMGWMHCDeletePartialDownloadFiles(const char *root_directory)
{
    DIR             *root_dir = NULL;
    struct dirent   *dirent_root = NULL;
    struct stat     mystat;
    ULONG           file_delim1 = 0;
    ULONG           file_delim2 = 0;
    USHORT          no_of_read = 0;
    char            file_delim3[DLDMGWMHC_FILE_EXTN_STR_LEN + 1] = {0,};
    char            file_name[DLDMGWMHC_MAX_FILE_NAME_LEN] = {0,};
    int             safec_ret_status = EOK;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCDeletePartialDownloadFiles", " Base Directory [%s]", root_directory));
    if ((root_dir = opendir(root_directory)) != NULL)
    {
        while ((dirent_root = readdir(root_dir)) != NULL)
        {
            snprintf(file_name, DLDMGWMHC_MAX_FILE_NAME_LEN, "%s/%s", root_directory, dirent_root->d_name);
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCDeletePartialDownloadFiles", " File present [%s]", file_name));
            if((stat(file_name, &mystat) == 0) && (S_ISREG(mystat.st_mode)))
            {
                /* Check whether this file is partial download file or not */
                no_of_read = sscanf(dirent_root->d_name,"%6x_%3x.%s",&file_delim1,&file_delim2,&file_delim3);
                //DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCDeletePartialDownloadFiles", " No of scanf Read [%d] Delim1[0x%x] 2[0x%x] 3[%s]", no_of_read, file_delim1,file_delim2,file_delim3));
                if( no_of_read == 3 &&
                    (ERR_IS_OK(strncmp_s((char *)file_delim3, DLDMGWMHC_FILE_EXTN_STR_LEN, DLDMGWMHC_FILE_EXTN, DLDMGWMHC_FILE_EXTN_STR_LEN,&safec_ret_status)) && !(safec_ret_status)))
                {
                    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCDeletePartialDownloadFiles", " Deleting File [%s]", file_name));
                    safec_ret_status = unlink(file_name);
                    if(safec_ret_status != 0)
                    {
                        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGWMHCDeletePartialDownloadFiles", " File delete failed with status [%d]", errno));
                    }
                }
            }
        }
    closedir(root_dir);
    }
}

#ifdef FEATURE_DISK_SPINDOWN
void DLDMGW_ModuleAcquisitionOnHddReady()
{
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDMGW_ModuleAcquisitionOnHddReady", "  HDD Power Callback"));
    DLDMGWAttemptDownload();
}

static void DLDMGWCheckHDDPowerState(void)
{
    STATUS status = NOT_OK;

    /* Send an event to AppEngine to check the HDD Power state */
    status = OSQEasyPost( NULL,
                          0,
                          APP_EV_QUEUE,
                          DLD_TASK,
                          APP_TASK,
                          EV_MGW_SW_DLD_CHECK_HDD_POWER_STATE);

    if (status == OK)
    {
        DLD_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"DLDMGWCheckHDDPowerState", "HDD power state check notification is sent to App task"));
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"DLDMGWCheckHDDPowerState", "Sending HDD power state check notification to App Task FAILED"));
    }
}

static void DLDMGWResetHDDPowerUsage(void)
{
    STATUS status = NOT_OK;

    /* Send an event to AppEngine to check the HDD Power state */
    status = OSQEasyPost( NULL,
                          0,
                          APP_EV_QUEUE,
                          DLD_TASK,
                          APP_TASK,
                          EV_MGW_SW_DLD_RESET_HDD_POWER_USAGE);

    if (status == OK)
    {
        DLD_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"DLDMGWResetHDDPowerUsage", "HDD power state check notification is sent to App task"));
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"DLDMGWResetHDDPowerUsage", "Sending HDD power state check notification to App Task FAILED"));
    }
}

STATUS APIHddReady(void)
{
    STATUS status;

    status = OSQEasyPost(
                        NULL,
                        0,
                        DLD_EV_QUEUE,
                        OSGetTaskID(),
                        DLD_TASK,
                        DLD_EV_HDD_READY);

    if (status == OK)
    {
        DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"APIHddReady", "Initiate download notification sent to DLD task from App task"));
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"APIHddReady", "Sending Initate download notification to DLD task FAILED"));
    }
    return status;
}

#endif /* #ifdef FEATURE_DISK_SPINDOWN */
