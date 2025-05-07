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
*  File Name           :  ndldipc.c
*  Author              :  souravdu
*  Originated          :  19/06/18
*
*  Description         : This file initiates Software Image download for IP Client Box
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   souravdu G  $$Date:   June 19 2018 14:48:56  $
*
******************************************************************************/
/* General includes */
#include <stdio.h>
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "api_cmm.h"

/* Intermodule includes */
#include "coretask.h"
#include "coreid.h"
#include "ca_core.h"
#include "dldevent.h"
#include "dldcore.h"
#include "coredbg.h"
#include "cmi_cmm.h"
#include "ndldfdca.h"
#include "ndldipc.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#define DLDIPC_TFTP_IP_ADDRESS_TYPE     (IPV4_ADDRESS_TYPE)
#define DLDIPC_TFTP_PORT_NO             (69)
#define DLDIPC_TFTP_TIME_OUT            (15)
#define DLDIPC_TFTP_RETRIES             (3)


static void DLDIPCUpdateTftpDescInFdca( UBYTE manufacturer_id,
                                                UBYTE model_id,
                                                UBYTE hardware_id,
                                                char *gateway_ip_address);

/*******************************************************************************
Function Name   : DLDIPC_HandleIpcSwDldInfo
Description     : After receiving IP Client's new software Info, switch to dld task to process
Parameters:     : IPC_STB_SW_DOWNLOAD_INFO *ipc_sw_dld_info (IN)
Returns         : None
********************************************************************************/
void DLDIPC_HandleIpcSwDldInfo(IPC_STB_SW_DOWNLOAD_INFO *ipc_sw_dld_info)
{
    OSQEasyPost((void *)ipc_sw_dld_info, sizeof(IPC_STB_SW_DOWNLOAD_INFO), DLD_EV_QUEUE, OSGetTaskID(), DLD_TASK, DLD_EV_NEW_IPC_SOFTWARE_DOWNLOAD);
}

/****************************************************************************************
Function Name   : DLDIPC_InitiateIpcSwDld
Description     : Process IP Client's new SW Info and send DLD_EV_INSTRUCT_DLD to dld task to initiate dld
Parameters:     : void *pl_ipc_sw_dld_info (IN)
Returns         : None
*****************************************************************************************/
void DLDIPC_InitiateIpcSwDld(void *pl_ipc_sw_dld_info)
{
    IPC_STB_SW_DOWNLOAD_INFO *ipc_sw_dld_info = NULL;
    DLD_PL_INSTRUCT_DLD payload =
        {
            {
                {0, 0, 0, 0, 0},
                 0, 0, 0, 0, 0
            }
        };

    if(pl_ipc_sw_dld_info != NULL)
    {
        ipc_sw_dld_info = (IPC_STB_SW_DOWNLOAD_INFO *)pl_ipc_sw_dld_info;

        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDIPC_InitiateIpcSwDld", " New SW update received is:"));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDIPC_InitiateIpcSwDld", " manufacturer id:0x%x model id:0x%x hardware id:0x%x",
                        ipc_sw_dld_info->manufacturer_id,
                        ipc_sw_dld_info->model_id,
                        ipc_sw_dld_info->hardware_id));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDIPC_InitiateIpcSwDld", " sw version:0x%x download type:0x%x download mode 0x%x gateway ip %s",
                        ipc_sw_dld_info->version,
                        ipc_sw_dld_info->download_type,
                        ipc_sw_dld_info->download_mode,
                        ipc_sw_dld_info->gateway_ip_address));

        payload.info.new_ird_core_version = ipc_sw_dld_info->version;
        payload.info.user_acceptance = ipc_sw_dld_info->download_mode;
        payload.info.download_type = ipc_sw_dld_info->download_type;

        DLDIPCUpdateTftpDescInFdca( ipc_sw_dld_info->manufacturer_id,
                                    ipc_sw_dld_info->model_id,
                                    ipc_sw_dld_info->hardware_id,
                                    ipc_sw_dld_info->gateway_ip_address);

        OSQPostPayload(DLD_EV_QUEUE, DLD_EV_INSTRUCT_DLD, &payload, sizeof(payload));
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DLDIPC_InitiateIpcSwDld", " Invalid payload"));
    }
}

/*Update FDCA with TFTP server descriptor*/
static void DLDIPCUpdateTftpDescInFdca( UBYTE manufacturer_id,
                                                UBYTE model_id,
                                                UBYTE hardware_id,
                                                char *gateway_ip_address)
{
    DLD_PL_NEW_DELIVERY_DESC pl_new_delivery_desc;
    DLD_DELIVERY_DESC *new_delivery_desc = NULL;
    MEMORY_TAG new_delivery_desc_tag = NULL;

    if(CMIMemoryRequest(&new_delivery_desc_tag, NO_DISCARD, sizeof(DLD_DELIVERY_DESC)) == OK)
    {
        if(CMIMemoryLock(new_delivery_desc_tag, (void **)&new_delivery_desc) == OK)
        {
            memset_s((void *)new_delivery_desc, sizeof(DLD_DELIVERY_DESC), 0, sizeof(DLD_DELIVERY_DESC));

            snprintf((char*)new_delivery_desc->network.tftp.filename, DLD_TFTP_FILENAME_LEN, "%02X%02X%02X.bin",manufacturer_id, model_id, hardware_id);
            new_delivery_desc->network.tftp.ip_address_type = DLDIPC_TFTP_IP_ADDRESS_TYPE;
            new_delivery_desc->network.tftp.port_no = DLDIPC_TFTP_PORT_NO;
            new_delivery_desc->network.tftp.time_out = DLDIPC_TFTP_TIME_OUT;
            new_delivery_desc->network.tftp.retries = DLDIPC_TFTP_RETRIES;

            sscanf(gateway_ip_address, "%hd.%hd.%hd.%hd",
                        &new_delivery_desc->network.tftp.tftp_server_address.ip_v4_address[0],
                        &new_delivery_desc->network.tftp.tftp_server_address.ip_v4_address[1],
                        &new_delivery_desc->network.tftp.tftp_server_address.ip_v4_address[2],
                        &new_delivery_desc->network.tftp.tftp_server_address.ip_v4_address[3]);

            new_delivery_desc->tag = FD_DELIVERY_TAG_TFTP;

            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDIPCUpdateTftpDescInFdca", " desc->tag %d TFTP IP %d.%d.%d.%d",
                        new_delivery_desc->tag,
                        new_delivery_desc->network.tftp.tftp_server_address.ip_v4_address[0],
                        new_delivery_desc->network.tftp.tftp_server_address.ip_v4_address[1],
                        new_delivery_desc->network.tftp.tftp_server_address.ip_v4_address[2],
                        new_delivery_desc->network.tftp.tftp_server_address.ip_v4_address[3]));

            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DLDIPCUpdateTftpDescInFdca", " file %s address type %d port no %d time out %d retries %d",
                        new_delivery_desc->network.tftp.filename,
                        new_delivery_desc->network.tftp.ip_address_type,
                        new_delivery_desc->network.tftp.port_no,
                        new_delivery_desc->network.tftp.time_out,
                        new_delivery_desc->network.tftp.retries));

            if(CMIMemoryUnlock(new_delivery_desc_tag) == OK)
            {
                pl_new_delivery_desc.new_deliv_desc_tag = new_delivery_desc_tag;

                (void)OSQEasyPost((void *)&pl_new_delivery_desc, sizeof(DLD_PL_NEW_DELIVERY_DESC),
                                    DLD_EV_QUEUE, DLD_TASK, DLD_TASK, DLD_EV_NEW_DELIVERY_DESC);
            }
            else
            {
                DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"DLDIPCUpdateTftpDescInFdca", "CMIMemoryUnlock Failed!!!\n"));
            }
        }
        else
        {
            (void)CMIMemoryRelease(&new_delivery_desc_tag);
            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"DLDIPCUpdateTftpDescInFdca", "CMIMemoryLock Failed!!!\n"));
        }
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"DLDIPCUpdateTftpDescInFdca", "CMIMemoryRequest Failed!!!\n"));
    }

}


