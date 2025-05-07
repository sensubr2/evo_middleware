/*****************************************************************************
*  Copyright (c) 1999  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE
*  Task/Module Name    :    DLD
*  File Name           :    NDLDAPI.C
*  Author              :    Paul Gallienne
*  Originated          :
*
*  Description         :    Application interface
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   COXD  $$Date:   Sep 27 1999 08:27:08  $
*
******************************************************************************/
/* ANS includes */
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <sys/stat.h>

#ifdef DEBUG
#include "assert.h"
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "device.h"
#include "hdivideo.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apirtc.h"
#include "apidld.h"

/* intermodule includes */
#include "ucos.h"
#include "coretask.h"
#include "dldevent.h"
#include "coredbg.h"
#include "cmi_cmm.h"
#include "dldcore.h"

/* intramodule includes */
#include "ndldfdca.h"
#include "ndlderr.h"
#include "ndldtask.h"
#include "ndldflsh.h"
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
#include "hdievent.h"
#include "dldcore.h"
#include "ndldmgw.h"
#endif

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#define MAX_STRLEN  32

#ifndef CANTATA /* CANTATA cannot handle the ANSI C __DATE__ field */
static const char DownloadRcsId[] =
  "@@NewDownload@ObjectVer@1.0.0@@$PRODUCT@" __DATE__ "@";
#endif /* #ifndef CANTATA */

static STATUS GetDownloadDeliveryDesc(SRC_TYPE_FOR_FDCA_INFO src_type, DELIVERY_DESC *delivery);

/* Software download EMM persistence static functions */
static void DownloadEMMInfoInit(void);
static STATUS SaveDownloadEMMInfo(USHORT sw_dwld_type, USHORT sw_dwld_version);
static STATUS GetDownloadEMMInfo(PERSISTENT_DOWNLOAD_EMM_INFO *emm_info);
static STATUS RemoveDownloadEMMInfo(void);
static STATUS DownloadEMMAvailableStatus(BOOLEAN *emm_available_status);
static STATUS DownloadEMMTimerRunningStatus(BOOLEAN *emm_timer_running_status);
static void EMMExpiryTimerCb(ULONG timer_id, TAG param);
static void EMMSnoozeExpiryTimerCb(ULONG timer_id, TAG param);
static void EMMTimeAvailableCb(const NDS_TIME *nds_time);
static void StartDownloadEMMTimer(ULONG remaining_time);
static void StartSnoozeTimer(ULONG expiry_duration);
static void CancelDownloadEMMTimer(void);
static void CancelSnoozeTimer(void);
static STATUS HandleDownloadEMMExpiry(void);
static STATUS HandleSnoozeTimerExpiry(ULONG snooze_time);
static void NotifyDownloadSnoozeStatus(UBYTE *snooze_status);

#ifdef HYBRID_FDCA_USED
UBYTE f_hybrid_fdca_combination = HYBRID_FDCA_COMBINATION;
#endif /* HYBRID_FDCA_USED */

/* Download EMM related timer globals */
ULONG                               f_emm_expiry_timer_id;
ULONG                               f_emm_snooze_timer_id;
ULONG                               f_emm_snooze_time;
DownloadSnoozeStatusHandler         f_emm_snooze_handler;

/***************************************************************************
 Function Name  : APIDownloadAcceptanceRequired
 Description    : Not supported in FDLD!!!
 Pre            :
 Post           :
 Parameters:    :
 Global Effects :
 Returns:       : ERROR
 ***************************************************************************/
STATUS APIDownloadAcceptanceRequired(BOOLEAN *acceptance)
{
    return (ERROR);
}

/***************************************************************************
 Function Name  : APIDownloadAcceptanceGranted
 Description    : Not supported in FDLD!!!
 Pre            :
 Post           :
 Parameters:    :
 Global Effects :
 Returns:       : ERROR
 ***************************************************************************/
STATUS APIDownloadAcceptanceGranted(void)
{
    return (ERROR);
}


/***************************************************************************
 Function Name  : APIGetDownloadDiagnostic
 Description    : Get a 'snapshot' of the current download diagnostics
 Pre            : Diagnostics have been initialised
 Post           : Snapshot of current download diagnostics returned
 Parameters:    : dld_diagnostic will contain the download diagnostics
                  diag_type will mention the image type (MRS/BL2/BL2CFG)
 Global Effects : None
 Returns:       : OK
 ***************************************************************************/
STATUS APIGetDownloadDiagnostic(DLD_DIAG_TYPE diag_type, DLD_DIAGNOSTIC *dld_diagnostic)
{
  STATUS status;

  status = GetDldDiagnostics(diag_type, dld_diagnostic);

  return (status);
}

/***************************************************************************
 Function Name  : APIGetDownloadMode
 Description    : Determine what download mode is being used below API
 Pre            :
 Post           :
 Parameters:    :
 Global Effects : None
 Returns:       : OK, ERROR
 ***************************************************************************/
STATUS APIGetDownloadMode(BOOLEAN *foreground)
{
    *foreground = ForegroundDownloadMode();

    return (OK);
}

/***************************************************************************
 Function Name  : APISetIPDownloadURL
 Description    : Set the FDCA delivery URL  FDLD delivery descriptor and
                    initiate software download
 Pre            :
 Post           :
 Parameters:    :
 Global Effects : None
 Returns:       : OK
 ***************************************************************************/
STATUS APISetIPDownloadURL(IP_UNICAST_DELIVERY *delivery)
{
    STATUS status = OK;
    DLD_PL_NEW_DELIVERY_DESC pl_new_delivery_desc;
    DLD_DELIVERY_DESC *new_delivery_desc = NULL;
    MEMORY_TAG new_delivery_desc_mem_tag = NULL;
    USHORT  version = 0;
    SW_DWLD_TYPE            swdldtype = 0;
    SW_DWLD_MODE            swdldmode;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    int indicator = -1;
#endif

    if(delivery==NULL)
    {
        status = ERROR;
    }
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    else if ((EOK == strncmp_s(delivery->unicast_dld_url_option,
                                strnlen_s((const char *)delivery->unicast_dld_url_option, DLD_UNICAST_URL_OPTION_LENGTH),
                                "cancel_download=true",
                                strnlen_s("cancel_download=true", MAX_STRLEN), &indicator)) &&\
                (indicator == 0))
#else
    else if ((strncmp(delivery->unicast_dld_url_option, "cancel_download=true", strlen ("cancel_download=true"))) == 0)
#endif
    {
        /* Cancel the download */
        status = APICancelSoftwareDownload();
    }
    else if((status = CMIMemoryRequest(&new_delivery_desc_mem_tag, NO_DISCARD, sizeof(DLD_DELIVERY_DESC))) == OK)
    {
        if((status = CMIMemoryLock(new_delivery_desc_mem_tag, (void *)&new_delivery_desc)) == OK)
        {
            (void)memset(new_delivery_desc, 0,  sizeof(DLD_DELIVERY_DESC));

            new_delivery_desc->tag = FD_DELIVERY_TAG_IPTV;
            new_delivery_desc->network.ip.ip_nw_delivery_type = FD_IP_NETWORK_DELIVERY_TYPE_UNICAST;

            strncpy(
                (char *)new_delivery_desc->network.ip.unicast_delivery.unicast_dld_url,
                (char *)delivery->unicast_dld_url,
                DLD_UNICAST_URL_LENGTH);

            if((status = CMIMemoryUnlock(new_delivery_desc_mem_tag)) == OK)
            {
                pl_new_delivery_desc.new_deliv_desc_tag = new_delivery_desc_mem_tag;
                /* Notify that fdld delivery desc has now changed */
                (void)OSQEasyPost(
                    (void *)&pl_new_delivery_desc,
                    sizeof(DLD_PL_NEW_DELIVERY_DESC),
                    DLD_EV_QUEUE,
                    DLD_TASK,
                    DLD_TASK,
                    DLD_EV_NEW_DELIVERY_DESC);
            }
            else
            {
               DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APISetIPDownloadURL", "CMIMemoryUnlock Failed!!! with status = %d\n",
                    status));
            }
        }
        if(status != OK)
        {
            (void)CMIMemoryRelease(&new_delivery_desc_mem_tag);
            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APISetIPDownloadURL", "CMIMemoryLock Failed!!! with status = %d\n",
                    status));
        }

        sscanf(
            delivery->unicast_dld_url_option,
            "version:%d&type=%d&download_mode=%d",
            &version,
            &swdldtype,
            &swdldmode);

        /* initiate the download */
        if (APIInitiateSoftwareDownload(swdldtype, version, swdldmode) != OK)
        {
            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APISetIPDownloadURL", "APIInitiateManualDownload failed with status = %d\n",
                 status));
        }
    }
    else
    {
         DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APISetIPDownloadURL", "CMIMemoryRequest Failed!!! with status = %d\n",
                 status));
    }

    return status;
}

/***************************************************************************
 Function Name  : APISetDownloadDeliveryDesc
 Description    : Set the FDCA delivery FDLD delivery descriptor
 Pre            :
 Post           :
 Parameters:    :
 Global Effects : None
 Returns:       : OK
 ***************************************************************************/
STATUS APISetDownloadDeliveryDesc(DELIVERY_DESC *delivery)
{
    DLD_PL_NEW_DELIVERY_DESC pl_new_delivery_desc;
    DLD_DELIVERY_DESC *new_delivery_desc = NULL;
    MEMORY_TAG new_delivery_desc_tag = NULL;
    STATUS status = OK;

    if(delivery->tag == IP_DELIVERY_TAG)
    {
        status = FEATURE_NOT_SUPPORTED;
    }
    else
    {
        if((status = CMIMemoryRequest(&new_delivery_desc_tag, NO_DISCARD, sizeof(DLD_DELIVERY_DESC))) == OK)
        {
            if((status = CMIMemoryLock(new_delivery_desc_tag, (void *)&new_delivery_desc)) == OK)
            {
                (void)memset(new_delivery_desc, 0,  sizeof(DLD_DELIVERY_DESC));
                if(IsTerrestrialTag(delivery->tag) == TRUE)
                {
                    /*ULive01280861*/
                    ConvertTerrestrialApiDeliveryToDLDDelivery(new_delivery_desc, delivery);
                }
                else
                {
                    (void)memcpy((void*)new_delivery_desc, (void*)delivery, sizeof(DELIVERY_DESC));
                }

                if((status = CMIMemoryUnlock(new_delivery_desc_tag)) == OK)
                {
                    pl_new_delivery_desc.new_deliv_desc_tag = new_delivery_desc_tag;

                    /* Notify that fdld delivery desc has now changed */
                    (void)OSQEasyPost((void *)&pl_new_delivery_desc, sizeof(DLD_PL_NEW_DELIVERY_DESC),
                        DLD_EV_QUEUE, DLD_TASK, DLD_TASK, DLD_EV_NEW_DELIVERY_DESC);
                }
                else
                {
                    DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APISetDownloadDeliveryDesc", "CMIMemoryUnlock Failed!!! with status = %d\n",
                        status));
                }
            }
            else
            {
                (void)CMIMemoryRelease(&new_delivery_desc_tag);
                DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APISetDownloadDeliveryDesc", "CMIMemoryLock Failed!!! with status = %d\n",
                        status));
            }
        }
        else
        {
             DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APISetDownloadDeliveryDesc", "CMIMemoryRequest Failed!!! with status = %d\n",
                        status));
        }

    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetDownloadDeliveryDesc", "Exit status = %d\n",
            status));

    return (status);
}

/***************************************************************************
 Function Name  : APIGetDownloadDeliveryDesc
 Description    : Get the FDCA delivery FDLD delivery descriptor
 Pre            :
 Post           :
 Parameters:    :
 Global Effects : None
 Returns:       : OK,ERROR
 ***************************************************************************/
STATUS APIGetDownloadDeliveryDesc(DELIVERY_DESC *delivery)
{
    STATUS status = ERROR;

    status = GetDownloadDeliveryDesc(FDCA_INFO_FROM_NVRAM, delivery);

    return status;
}

/***************************************************************************
 Function Name  : APIGetFDCAInfo
 Description    : Get the FDCA info
 Pre            :
 Post           :
 Parameters:    :
 Global Effects : None
 Returns:       : OK,ERROR
 ***************************************************************************/
STATUS APIGetFDCAInfo( FDCA_DATA_IDENTIFIER_TYPE type, SRC_TYPE_FOR_FDCA_INFO src_type, DLD_FDCA_INFO *fdca_info)
{
    STATUS status = ERROR;

    switch (type)
    {
        case FDCA_DELIVERY_DESC:
            status = GetDownloadDeliveryDesc(src_type, &(fdca_info->fdca.delivery_desc));
            break;

        default:
            break;
    }
    return (status);
}

static STATUS GetDownloadDeliveryDesc(SRC_TYPE_FOR_FDCA_INFO src_type, DELIVERY_DESC *delivery_desc)
{
    DLD_FDCA fdca;
    UBYTE *flash_header_addr = NULL;
    FLASH_HDR flash_hdr = {0};
    BOOLEAN flash_header_valid = FALSE;
    STATUS status = OK;

    if (src_type == FDCA_INFO_FROM_NVRAM)
    {
        /* Get current fdca */
#ifdef DEBUG_FDCA
         assert(ReadFdca(&fdca) == OK);
#else
        (void)ReadFdca(&fdca);
#endif

        /* Copy delivery_desc field*/
#ifdef HYBRID_FDCA_USED
        /* Returing multiple descriptor cannot be supported as per current changes,
            hence returning only first descriptor. */
    status = GetApiDeliveryDescriporFromDldDescriptor(&fdca.delivery[0], delivery_desc);
#else /* !HYBRID_FDCA_USED */
    status = GetApiDeliveryDescriporFromDldDescriptor(&fdca.delivery, delivery_desc);

#endif /* HYBRID_FDCA_USED */
        if(OK != status)
        {
            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"GetDownloadDeliveryDesc",
                "GetApiDeliveryDescriporFromDldDescriptor Failed with status = 0x%x\n", status));
        }
    }
    else if (src_type == FDCA_INFO_FROM_FLASH_HEADER)
    {
        GetSoftwareFlashAddr(&flash_header_addr);

        flash_header_valid = ValidFlashHeader(flash_header_addr, &flash_hdr);

        if ( (flash_header_valid) && IsFlashHeaderFdcaValid(&flash_header_addr[FDCA_START_OFFSET_IN_FLASH_HEADER], flash_hdr.last_dld_fdca.crc))
        {
            /* Copy delivery_desc field*/
#ifdef HYBRID_FDCA_USED
            /* Returing multiple descriptor cannot be supported as per current changes,
                hence returning only first descriptor. */
            status = GetApiDeliveryDescriporFromDldDescriptor(&flash_hdr.last_dld_fdca.delivery[0], delivery_desc);
#else /* !HYBRID_FDCA_USED */
            status = GetApiDeliveryDescriporFromDldDescriptor(&flash_hdr.last_dld_fdca.delivery, delivery_desc);
#endif /* HYBRID_FDCA_USED */
        }
        else
        {
            status = ERROR;
        }
    }
    return status;
}

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
/***************************************************************************
 Function Name  : APISetHybridFdcaCombination
 Description    : Set the Hybrid FDCA combination based on the intstallation mode
 Pre            :
 Post           :
 Parameters:    :
 Global Effects : None
 Returns:       : OK
 ***************************************************************************/
STATUS APISetHybridFdcaCombination(USHORT installation_mode)
{
    STATUS status = OK;

    if ((SAT_OTT_MODE == installation_mode) || (IP_MODE == installation_mode))
    {
        f_hybrid_fdca_combination = FDCA_DELIVERY_SATELLITE_BIT_MASK;
    }
    else if(IPMC_OTT_MODE == installation_mode)
    {
        f_hybrid_fdca_combination = FDCA_DELIVERY_IPTV_BIT_MASK;
    }
    else
    {
        status = ERROR;
    }

    return status;
}
#endif/*FEATURE_UNIFIED_PROFILE_SUPPORT*/

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
void APIDisableIpcDldOnHddFormat(void)
{
    DLDMGW_DisableIpcDldOnHddFormat();
}
#endif

STATUS APIGetSoftwareDownloadScheduleInfo(ULONG *time_to_start, BOOLEAN *is_available)
{
    STATUS status = ERROR;

    if ((time_to_start != NULL) && (is_available != NULL))
    {
        status = GetSoftwareDownloadScheduleInfo(time_to_start, is_available);
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APIGetSoftwareDownloadScheduleInfo",
            "Failed due to NULL Params\n"));
    }

    return (status);
}

/***************************************************************************
 Function Name  : APIGetMRSDownloadAvailableStatus
 Description    : Check for MRS download info availability in RAM
 Pre            :
 Post           :
 Parameters:    : out is_available - true if emm info present
 Global Effects : None
 Returns:       : OK, ERROR
 ***************************************************************************/
STATUS APIGetMRSDownloadAvailableStatus(BOOLEAN *is_available)
{
    STATUS          status = OK;
    DLD_DIAGNOSTIC  dld_diagnostic={0};

    if (NULL == is_available)
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"MainSwEMMAvailableStatus", "Passed is_available as NULL"));
        return ERROR;
    }

    *is_available = FALSE;
    /* get MRS download info from diagnostics info */
    status = GetDldDiagnostics(DLD_DIAG_MRS, &dld_diagnostic);

    if(status == OK)
    {
        /* check if MRS type is waiting for download */
        if(dld_diagnostic.current_status == DLD_WAIT_USER)
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MainSwEMMAvailableStatus", "Main software download is available for download"));
            *is_available = TRUE;
        }
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MainSwEMMAvailableStatus", "Failed to get Download Diagnostics"));
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MainSwEMMAvailableStatus", "status 0x%x", status));
    return status;
}

STATUS APIDownloadEMMPerformOperation(DOWNLOAD_EMM_OPERATION emm_operation, DOWNLOAD_EMM_OPERATION_PARAM *emm_param)
{
    STATUS                          ret_status = ERROR;

    if (TRUE != CLIENT_IsSwDownloadEMMFromPersistenceEnabled())
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APIDownloadEMMPerformOperation", "Software Download EMM persistence feature not enabled\n"));
        return ret_status;
    }

    /* INIT and REMOVE operation doesn't need param */
    if (NULL == emm_param && (DOWNLOAD_EMM_INIT != emm_operation && DOWNLOAD_EMM_INFO_REMOVE != emm_operation))
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APIDownloadEMMPerformOperation", "Software Download EMM operation param is NULL\n"));
        return ret_status;
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIDownloadEMMPerformOperation", "Software Download EMM perform operation type = 0x%x\n", emm_operation));
    switch (emm_operation)
    {
        case DOWNLOAD_EMM_INIT:
            DownloadEMMInfoInit();
            ret_status = OK;
            break;

        case DOWNLOAD_EMM_INFO_AVAILABLE_STATUS:
            ret_status = DownloadEMMAvailableStatus(&emm_param->emm_available_status);
            break;

        case DOWNLOAD_EMM_TIMER_RUNNING_STATUS:
            ret_status = DownloadEMMTimerRunningStatus(&emm_param->emm_timer_running_status);
            break;

        case DOWNLOAD_EMM_INFO_SAVE:
            ret_status = SaveDownloadEMMInfo(emm_param->emm_info_save.dl_sw_type, emm_param->emm_info_save.dl_sw_version);
            break;

        case DOWNLOAD_EMM_INFO_GET:
            ret_status = GetDownloadEMMInfo(&emm_param->emm_info_get);
            break;

        case DOWNLOAD_EMM_INFO_REMOVE:
            ret_status = RemoveDownloadEMMInfo();
            break;

        case DOWNLOAD_EMM_HANDLE_SNOOZE_TIMER:
            ret_status = HandleSnoozeTimerExpiry(emm_param->emm_snooze_time);
            break;

        default:
            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APIDownloadEMMPerformOperation", "Invalid Download EMM operation passed\n"));
            ret_status = ERROR;
            break;
    }

    if (ret_status != OK)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIDownloadEMMPerformOperation", "Software Download EMM operation type 0x%x failed\n", emm_operation));
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIDownloadEMMPerformOperation", "Software Download EMM operation type 0x%x completed successfully\n", emm_operation));
    }

    return ret_status;
}

/***************************************************************************
 Function Name  : DownloadEMMInfoInit
 Description    : Init Software download EMM persistence module
 Pre            :
 Post           :
 Parameters:    :
 Global Effects : None
 Returns:       : None
 ***************************************************************************/
static void DownloadEMMInfoInit(void)
{
    char folder_path[DOWNLOAD_EMM_INFO_PERSISTENT_PATH_LENGTH_MAX] = {0};

    sprintf(folder_path, "%s/%s", DOWNLOAD_EMM_INFO_PERSISTENT_BASE_PATH, DOWNLOAD_EMM_INFO_PERSISTENT_FOLDER);
    /* Create software download persistence folder, if not exists */
    if (mkdir((const char*)folder_path, S_IRWXU) < 0)
    {
        if (errno == EEXIST)
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DownloadEMMInfoInit", "Download EMM folder already exists\n"));
        }
        else
        {
            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"DownloadEMMInfoInit", "Failed to create EMM folder\n"));
        }
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DownloadEMMInfoInit", "Download EMM folder created successfully\n"));
    }

    /* Register for system time update to manage software download EMM expiry */
    CORE_RegisterNotifyTimeAvailable(EMMTimeAvailableCb);
}

/***************************************************************************
 Function Name  : SaveDownloadEMMInfo
 Description    : Sava software download EMM under persistence
 Pre            : Module Init
 Post           :
 Parameters:    : out sw_dwld_type - download type, out sw_dwld_version - software version
 Global Effects : EMM expiry timer is updated
 Returns:       : OK, ERROR
 ***************************************************************************/
static STATUS SaveDownloadEMMInfo(USHORT sw_dwld_type, USHORT sw_dwld_version)
{
    STATUS                          status = OK;
    FILE                            *pFile = NULL;
    PERSISTENT_DOWNLOAD_EMM_INFO    emm_info = {
                                                {{INVALID_DOWNLOAD_TYPE, 0},
                                                    {INVALID_DOWNLOAD_TYPE, 0},
                                                    {INVALID_DOWNLOAD_TYPE, 0},
                                                    {INVALID_DOWNLOAD_TYPE, 0}
                                                },
                                                    {0, 0}
                                                };

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SaveDownloadEMMInfo", "Save Software download type = %d", sw_dwld_type));
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SaveDownloadEMMInfo", "Save Software download version = %d", sw_dwld_version));

    /* Get the saved download EMM info and update it with new versions */
    if(OK != GetDownloadEMMInfo(&emm_info))
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SaveDownloadEMMInfo", "No Software download persistence avaialble, creating new one"));
    }

    if (MAIN_RESIDENT_SOFTWARE_DOWNLOAD_TYPE == sw_dwld_type)
    {
        emm_info.dl_emm_info[SW_DWLD_PRIMARY].dl_sw_type = sw_dwld_type;
        emm_info.dl_emm_info[SW_DWLD_PRIMARY].dl_sw_version = sw_dwld_version;
    }
    else if (SECOND_LOADER_DOWNLOAD_TYPE == sw_dwld_type)
    {
        emm_info.dl_emm_info[SW_DWLD_SECONDARY].dl_sw_type = sw_dwld_type;
        emm_info.dl_emm_info[SW_DWLD_SECONDARY].dl_sw_version = sw_dwld_version;
    }
    else if (BL2CFG_DOWNLOAD_TYPE == sw_dwld_type)
    {
        emm_info.dl_emm_info[SW_DWLD_BL2CFG].dl_sw_type = sw_dwld_type;
        emm_info.dl_emm_info[SW_DWLD_BL2CFG].dl_sw_version = sw_dwld_version;
    }
    else if (THIRD_LOADER_DOWNLOAD_TYPE == sw_dwld_type)
    {
        emm_info.dl_emm_info[SW_DWLD_BL3].dl_sw_type = sw_dwld_type;
        emm_info.dl_emm_info[SW_DWLD_BL3].dl_sw_version = sw_dwld_version;
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SaveDownloadEMMInfo", "Not supported Software download type passed", sw_dwld_type));
        return ERROR;
    }

    /* Save the EMM received time to manage expiry */
    APIGetUtcNdsCurrentTime(&emm_info.dl_emm_received_time);

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SaveDownloadEMMInfo", "Software download EMM received date = %ld", emm_info.dl_emm_received_time.mjd));
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SaveDownloadEMMInfo", "Software download EMM received time = %ld", emm_info.dl_emm_received_time.mutc));

    /* Write the EMM info in to persistence */
    if ((NULL == (pFile = fopen (DOWNLOAD_EMM_INFO_PERSISTENT_FILE, "wb")))
            || (1 != fwrite (&emm_info, sizeof(PERSISTENT_DOWNLOAD_EMM_INFO),(size_t)1, pFile)))
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SaveDownloadEMMInfo", "Write Download info error"));
        status = ERROR;
    }

    if (pFile)
    {
        fclose (pFile);
    }

    /* sync file system to avoid any incomplete file write when immediate system reset */
    sync();

    /* Manage EMM expiry timer */
    if (OK != HandleDownloadEMMExpiry())
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SaveDownloadEMMInfo", "Sofware Download EMM info is either not present or expired"));
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SaveDownloadEMMInfo", "status 0x%x", status));
    return status;
}

/***************************************************************************
 Function Name  : GetDownloadEMMInfo
 Description    : Retrieve software download info from persistence area
 Pre            :
 Post           :
 Parameters:    : out PERSISTENT_DOWNLOAD_EMM_INFO
 Global Effects : None
 Returns:       : OK, ERROR
 ***************************************************************************/
static STATUS GetDownloadEMMInfo(PERSISTENT_DOWNLOAD_EMM_INFO *emm_info)
{
    STATUS  status = OK;
    FILE    *pFile = NULL;
    UBYTE   count = 0;

    if (NULL == emm_info)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDownloadEMMInfo", "Passed emm_info as NULL"));
        return ERROR;
    }

    if ((NULL == (pFile = fopen (DOWNLOAD_EMM_INFO_PERSISTENT_FILE, "rb")))
            || (1 != fread (emm_info, sizeof(PERSISTENT_DOWNLOAD_EMM_INFO), (size_t)1, pFile)))
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDownloadEMMInfo", "Read Download info error"));
        return ERROR;
    }

    for(count = 0; count < DOWNLOAD_TYPE_PERSISTENT_SUPPORTED_MAX; ++count)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDownloadEMMInfo", "Software download type = %d", emm_info->dl_emm_info[count].dl_sw_type));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDownloadEMMInfo", "Software download version = %d", emm_info->dl_emm_info[count].dl_sw_version));
    }
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDownloadEMMInfo", "Software download EMM saved date = %d", emm_info->dl_emm_received_time.mjd));
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDownloadEMMInfo", "Software download EMM saved time = %d", emm_info->dl_emm_received_time.mutc));

    if (pFile)
    {
        fclose (pFile);
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDownloadEMMInfo", "status 0x%x", status));
    return status;
}

/***************************************************************************
 Function Name  : RemoveDownloadEMMInfo
 Description    : Remove software download info from persistence area
 Pre            :
 Post           :
 Parameters:    : None
 Global Effects : EMM expiry timer
 Returns:       : OK, ERROR
 ***************************************************************************/
static STATUS RemoveDownloadEMMInfo(void)
{
    STATUS  status = OK;

    if (remove(DOWNLOAD_EMM_INFO_PERSISTENT_FILE) == 0)
    {
         sync();
         DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RemoveDownloadEMMInfo", "Software download EMM info file removed successfully"));
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RemoveDownloadEMMInfo", "Software download EMM info file remove failed!"));
    }

    /* Cancel any active timer running */
    CancelDownloadEMMTimer();
    CancelSnoozeTimer();

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RemoveDownloadEMMInfo", "status 0x%x", status));
    return status;
}

/***************************************************************************
 Function Name  : DownloadEMMAvailableStatus
 Description    : Check for download info availability under persistence
 Pre            :
 Post           :
 Parameters:    : out emm_available_status - true if emm info persisted
 Global Effects : None
 Returns:       : OK, ERROR
 ***************************************************************************/
static STATUS DownloadEMMAvailableStatus(BOOLEAN *emm_available_status)
{
    STATUS          status = OK;
    struct stat     file_status = {0};

    if (NULL == emm_available_status)
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"DownloadEMMAvailableStatus", "Passed emm_available_status as NULL"));
        return ERROR;
    }

    /* Check if file is present with valid size */
    if (stat((const char *)DOWNLOAD_EMM_INFO_PERSISTENT_FILE, &file_status) != 0)
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"DownloadEMMAvailableStatus", "Software download EMM info file not present under flash"));
        *emm_available_status = FALSE;
    }
    else if(file_status.st_size != sizeof(PERSISTENT_DOWNLOAD_EMM_INFO))
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DownloadEMMAvailableStatus", "Software download EMM info file not valid size = %d", file_status.st_size));
        /* Remove the file as size is not valid */
        RemoveDownloadEMMInfo();
        *emm_available_status = FALSE;
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DownloadEMMAvailableStatus", "Software download EMM present under flash"));
        *emm_available_status = TRUE;
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DownloadEMMAvailableStatus", "status 0x%x", status));
    return status;
}

/***************************************************************************
 Function Name  : DownloadEMMTimerRunningStatus
 Description    : Check for download EMM expiry timer running status
 Pre            :
 Post           :
 Parameters:    : out emm_timer_running_status - true if emm expiry timer is running
 Global Effects : None
 Returns:       : OK, ERROR
***************************************************************************/
static STATUS DownloadEMMTimerRunningStatus(BOOLEAN *emm_timer_running_status)
{
    STATUS          status = OK;

    if (NULL == emm_timer_running_status)
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"DownloadEMMTimerRunningStatus", "Passed emm_timer_running_status as NULL"));
        return ERROR;
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DownloadEMMTimerRunningStatus", "Software download EMM timer running = %s", (f_emm_expiry_timer_id != 0) ? "TRUE" : "FALSE"));
    *emm_timer_running_status = (f_emm_expiry_timer_id != 0) ? TRUE : FALSE;
    return status;
}

static STATUS HandleDownloadEMMExpiry(void)
{
    STATUS                          status = OK;
    NDS_TIME                        current_time = {0};
    PERSISTENT_DOWNLOAD_EMM_INFO    emm_info = {0};
    ULONG                           emm_updated_duration = 0;
    ULONG                           emm_expiry_duration = 0;
    ULONG                           rem_duration = 0;
    BOOLEAN                         emm_available_status = FALSE;

    /* Check if EMM info is available under persistence */
    if(DownloadEMMAvailableStatus(&emm_available_status) == OK)
    {
        if(emm_available_status == FALSE)
        {
            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"HandleDownloadEMMExpiry", "No Software download EMM info present in flash"));
            return ERROR;
        }
    }

    /* Get the saved EMM info */
    if(GetDownloadEMMInfo(&emm_info) == ERROR)
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"HandleDownloadEMMExpiry", "No Software download EMM info present in flash"));
        return ERROR;
    }

    APIGetUtcNdsCurrentTime(&current_time);

    /* Compute the duration in seconds since last EMM update */
    emm_updated_duration = (current_time.mjd - emm_info.dl_emm_received_time.mjd) * HOURS_PER_DAY * MINUTES_PER_HOUR * SECONDS_PER_MINUTE;
    if ((current_time.mutc >= emm_info.dl_emm_received_time.mutc))
    {
        emm_updated_duration += (current_time.mutc - emm_info.dl_emm_received_time.mutc);
    }
    else
    {
        emm_updated_duration -= (emm_info.dl_emm_received_time.mutc - current_time.mutc);
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleDownloadEMMExpiry", "Duration since last Software download EMM received = %d sec", emm_updated_duration));

    CLIENT_GetSwDownloadEMMExpiryDuration(&emm_expiry_duration);

    /* If EMM updated duration is within expiry duration start a timer for expiry */
    if (emm_updated_duration >= 0 &&  emm_updated_duration < emm_expiry_duration)
    {
        rem_duration = emm_expiry_duration - emm_updated_duration;
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleDownloadEMMExpiry", "Software download EMM not expired"));
        /* Start a timer for software download EMM expiry */
        StartDownloadEMMTimer(rem_duration * MILLISECS_PER_SEC);
    }/* If EMM updated duration crossed expiry duration, remove EMM info from persistence */
    else if (emm_updated_duration > emm_expiry_duration)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleDownloadEMMExpiry", "Software download EMM expired"));
        if (OK != RemoveDownloadEMMInfo())
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleDownloadEMMExpiry", "Software download EMM persistence is either not present or remove failed"));
        }
        status = ERROR;
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleDownloadEMMExpiry", "Software download EMM system time is not yet updated"));
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleDownloadEMMExpiry", "status = 0x%x", status));
    return status;
}

static STATUS HandleSnoozeTimerExpiry(ULONG snooze_time)
{
    STATUS          status = OK;
    NDS_TIME        current_time = {0};
    ULONG           expiry_duration = 0;
    ULONG           snooze_time_secs = 0;
    ULONG           snooze_time_millis = 0;

    /* snooze time cannot be 0 */
    if (snooze_time == 0)
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"HandleSnoozeTimerExpiry", "EMM snooze time is invalid"));
        return ERROR;
    }

    /* Don't start a new timer if running already and snooze time has not changed */
    if (f_emm_snooze_timer_id != 0 && f_emm_snooze_time == snooze_time)
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"HandleSnoozeTimerExpiry", "EMM snooze timer already running"));
        return ERROR;
    }

    /* Seperate seconds and milliseconds from snooze time */
    snooze_time_secs = snooze_time / MILLISECS_PER_SEC;
    snooze_time_millis = snooze_time % MILLISECS_PER_SEC;

    APIGetUtcNdsCurrentTime(&current_time);
    /* if current time not crossed snooze time, schedule timer on remaining time of the day
        else schedule it on next day */
    if (current_time.mutc < snooze_time_secs)
    {
        expiry_duration = snooze_time_secs - current_time.mutc;
    }
    else
    {
        expiry_duration = snooze_time_secs + (SECONDS_PER_DAY - current_time.mutc);
    }

    /* Add snooze milliseconds to the expiry duration */
    expiry_duration *= MILLISECS_PER_SEC;
    expiry_duration += snooze_time_millis;

    StartSnoozeTimer(expiry_duration);
    f_emm_snooze_time = snooze_time;

    return status;
}

static void StartDownloadEMMTimer(ULONG expiry_duration)
{
    /* Cancel any active timer running */
    CancelDownloadEMMTimer();

    /* Start new timer for expiry duration */
    if (OK != APISetTimerCallback(expiry_duration, NULL, EMMExpiryTimerCb, &f_emm_expiry_timer_id))
    {
        f_emm_expiry_timer_id = 0;
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"StartDownloadEMMTimer", "Failed to start Software download EMM expiry timer"));
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StartDownloadEMMTimer", "Software download EMM expiry timer started for %d millis", expiry_duration));
    }
}

static void StartSnoozeTimer(ULONG expiry_duration)
{
    /* Cancel any active timer running */
    CancelSnoozeTimer();

    /* Start new timer for expiry duration */
    if (OK != APISetTimerCallback(expiry_duration, NULL, EMMSnoozeExpiryTimerCb, &f_emm_snooze_timer_id))
    {
        f_emm_snooze_timer_id = 0;
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"StartSnoozeTimer", "Failed to start EMM snooze expiry timer"));
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StartSnoozeTimer", "EMM snooze timer started for %d millis", expiry_duration));
    }
}

static void CancelDownloadEMMTimer(void)
{
    /* If a valid timer is running, cancel it */
    if (f_emm_expiry_timer_id != 0)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CancelDownloadEMMTimer", "Cancel Software download EMM timer already running"));
        APIClearTimerCallback(f_emm_expiry_timer_id);
        f_emm_expiry_timer_id = 0;
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CancelDownloadEMMTimer", "No Software download EMM timer running to cancel"));
    }
}

static void CancelSnoozeTimer(void)
{
    /* If a valid timer is running, cancel it */
    if (f_emm_snooze_timer_id != 0)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CancelSnoozeTimer", "Cancel EMM Snooze timer already running"));
        APIClearTimerCallback(f_emm_snooze_timer_id);
        f_emm_snooze_timer_id = 0;
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CancelSnoozeTimer", "No EMM snooze timer running to cancel"));
    }
}

static void EMMExpiryTimerCb(ULONG timer_id, TAG param)
{
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EMMExpiryTimerCb", "Entry"));

    /* Software download EMM persistence expired, remove from saved area */
    if (OK != RemoveDownloadEMMInfo())
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EMMExpiryTimerCb", "Software download EMM persistence is either not present or remove failed"));
    }

    /* Mark timer as expired */
    f_emm_expiry_timer_id = 0;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EMMExpiryTimerCb", "Exit"));
}

static void EMMSnoozeExpiryTimerCb(ULONG timer_id, TAG param)
{
    BOOLEAN emm_status = FALSE;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EMMSnoozeExpiryTimerCb", "Entry"));

    /* Notify client about snooze timer expiry */
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EMMSnoozeExpiryTimerCb", "Notify Download snooze timer expired"));
    NotifyDownloadSnoozeStatus((UBYTE *)DOWNLOAD_EMM_INFO_SNOOZE_STATUS_EXPIRED);

    /* Mark timer as expired */
    f_emm_snooze_timer_id = 0;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EMMSnoozeExpiryTimerCb", "Exit"));
}

static void EMMTimeAvailableCb(const NDS_TIME *nds_time)
{
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EMMTimeAvailableCb", "Entry"));

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EMMTimeAvailableCb", "Current date = %d", nds_time->mjd));
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EMMTimeAvailableCb", "Current time = %d", nds_time->mutc));

    /* Check for download EMM expiry and start timer if not expired */
    if (OK != HandleDownloadEMMExpiry())
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EMMTimeAvailableCb", "Sofware Download EMM info is either not present or expired"));
    }

    /* If snooze timer is running with default STB time, restart with updated time */
    if (f_emm_snooze_timer_id != 0)
    {
        CancelSnoozeTimer();
        if (OK != HandleSnoozeTimerExpiry(f_emm_snooze_time))
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EMMTimeAvailableCb", "EMM snooze timer not started"));
        }
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EMMTimeAvailableCb", "Exit"));
}

static void NotifyDownloadSnoozeStatus(UBYTE *snooze_status)
{
    if (NULL != f_emm_snooze_handler)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NotifyDownloadSnoozeStatus", "Send notification to handler 0x%0x", f_emm_snooze_handler));
        f_emm_snooze_handler(snooze_status);
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NotifyDownloadSnoozeStatus", "Handler not registered"));
    }
}

void APIRegisterDownloadSnoozeStatusHandler(DownloadSnoozeStatusHandler handler)
{
    if (TRUE != CLIENT_IsSwDownloadEMMFromPersistenceEnabled())
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIRegisterDownloadSnoozeStatusHandler", "Software Download EMM persistence feature not enabled\n"));
        return;
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIRegisterDownloadSnoozeStatusHandler", "Register handler 0x%0x", handler));
    f_emm_snooze_handler = handler;
}

