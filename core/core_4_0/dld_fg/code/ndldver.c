/*****************************************************************************
*  Copyright (c) 1997  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : Forground download version file.
*  File Name        : ndldver.c
*  Author           : Paul Gallienne
*  Originated       :
*
*  Description      : Interface to Core
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   prathimak  $$Date:   Jul 25 2007 10:45:44  $
*
******************************************************************************/
/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"

/* Intermodule includes */
#include "coretask.h"
#include "coreid.h"
#include "ca_core.h"
#include "dldcore.h"


/* Intramodule includes */
#include "ndldfdca.h"
#include "ndldflsh.h"
#include "ndldver.h"

#define FLAG_SET(flags, bit) (flags & 1 << bit)

/***************************************************************************
Function Name   : CORE_DownloadSoftware
Description     : Function send a message to download task with the given
                  version details.
Pre             :
Post            :
Parameters:     :
Global Effects  :
Returns         :
***************************************************************************/
int CORE_DownloadSoftware(const DOWNLOAD *start_download)
{
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
    RX_TYPE rx_type;
#endif
    DLD_PL_INSTRUCT_DLD payload =
    {
        {
            {0, 0, 0, 0, 0},
             0, 0, 0, 0, 0
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
            ,0
#endif
        }
    };

    /* The following fields are used for foreground download */
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
    payload.info.application_id = (UBYTE)(start_download->foreground.download_flags & COMPONENT_ID_MASK);
#endif
    payload.info.new_ird_core_version = (USHORT)start_download->foreground.software_version;
    payload.info.user_acceptance = FLAG_SET(start_download->foreground.download_flags, USER_ACCEPTANCE_BIT) ? 1 : 0;
    payload.info.switch_on_completion = (UBYTE)((start_download->background.download_flags >> SWITCH_COMPLETION_BIT) & LOWER_3_BIT_MASK);
    payload.info.download_type = (UBYTE)((start_download->foreground.download_flags >> DOWNLOAD_TYPE_BIT) & LOWER_8_BIT_MASK);

    /* send to task */
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
    /*Get current box details*/
    GetIrdType(&rx_type);

    /*Check if EMM for current box or IP client box*/
    if( (rx_type.manufacturer_id == start_download->foreground.receiver_id.manufacturer_id) &&
        (rx_type.hardware_id == start_download->foreground.receiver_id.hardware_id) &&
        ((rx_type.model_id == start_download->foreground.receiver_id.model_id)
#ifdef ENHANCED_BOOTLOADER
         || (rx_type.model_id_bl2 == start_download->foreground.receiver_id.model_id)
#endif
         ))
    {
        /*Post event to dld task for current box*/
        OSQPostPayload(DLD_EV_QUEUE, DLD_EV_INSTRUCT_DLD, &payload, sizeof(payload));
    }
    else
    {
        payload.info.receiver_id.manufacturer_id = start_download->foreground.receiver_id.manufacturer_id;
        payload.info.receiver_id.model_id = start_download->foreground.receiver_id.model_id;
        payload.info.receiver_id.hardware_id = start_download->foreground.receiver_id.hardware_id;
        /*Post event to dld task for IP client box*/
        OSQPostPayload(DLD_EV_QUEUE, DLD_EV_INSTRUCT_IPC_SW_DLD, &payload, sizeof(payload));
    }
#else
    OSQPostPayload(DLD_EV_QUEUE, DLD_EV_INSTRUCT_DLD, &payload, sizeof(payload));
#endif

    return(OK);
}

/***************************************************************************
Function Name   : CORE_SwitchSoftware
Description     : Following function is simply a stub for CASM. Not defined
                  for foreground download - only relevant to
                  background download.
Pre             :
Post            :
Parameters:     :
Global Effects  :
Returns         :
***************************************************************************/
int CORE_SwitchSoftware(ULONG software_version)
{
    return NOT_OK;
}

/***************************************************************************
Function Name   : GetIrdIdentification
Description     : Gets the IRD hardware and software identification.
Pre             :
Post            :
Parameters:     : Pointer to receive infomation.
Global Effects  :
Returns         : None.
***************************************************************************/
void GetIrdIdentification(RX_IDENT *receiver_ident)
{
    FLASH_HDR flash_hdr;
    UBYTE *flash_header_addr;
    RX_TYPE rx_type;

    /* Information for IRD type */
    GetIrdType(&rx_type);
    receiver_ident->manufacturer_id  = rx_type.manufacturer_id;
    receiver_ident->model_id         = rx_type.model_id;
    receiver_ident->hardware_id      = rx_type.hardware_id;

    /* Information from current writable flash header */
    GetSoftwareFlashAddr(&flash_header_addr);
    ValidFlashHeader(flash_header_addr, &flash_hdr);

    receiver_ident->ird_core_version = flash_hdr.software_version_id;
}

/***************************************************************************
Function Name   : GetFlashHeaderData
Description     : Gets the Flash header information.
Pre             :
Post            :
Parameters:     : Pointer to flash header.
Global Effects  :
Returns         : None.
***************************************************************************/
void GetFlashHeaderData(FLASH_HEADER_EX *flash_header_ex)
{
    FLASH_HDR flash_hdr;
    UBYTE *flash_header_addr;
    FLASH_HDR bl2_flash_hdr = {0};
    UBYTE *bl2_flash_header_addr;

    /* initializing the bl2 valid flag with TRUE */
    flash_header_ex->is_valid_bl2 = (UBYTE)TRUE;
    
    /* Information from current writable flash header */
    GetSoftwareFlashAddr(&flash_header_addr);
    /* ULive01257183 */
    ValidFlashHeader(flash_header_addr, &flash_hdr);

    flash_header_ex->download_version_id = flash_hdr.download_version_id;

    if(GetBL2FlashAddr(&bl2_flash_header_addr) == OK)
    {
        if(ValidFlashHeader(bl2_flash_header_addr, &bl2_flash_hdr) == TRUE)
        {
            flash_header_ex->software_version_id_bl2 = bl2_flash_hdr.software_version_id;
        }
        else
        {
            /* Either BL2 is not present or , BL2 Flash Header is corrupted */
            flash_header_ex->is_valid_bl2 = (UBYTE)FALSE;
            flash_header_ex->software_version_id_bl2 = 0;
        }
    }
    else
    {
        flash_header_ex->software_version_id_bl2 = flash_hdr.software_version_id_bl2;
        flash_header_ex->software_version_id_bl2cfg = flash_hdr.software_version_id_bl2cfg;
    }
}

