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
*  Task/Module Name    : Download
*  File Name           : dld_emm.c
*  Author              : Mike Ertl
*  Originated          :
*
*  Description         : download interface to verifier
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   DuplockP  $$Date:   Jun 13 2002 17:12:14  $
*
******************************************************************************/

#include "type.h"

#include "hditype.h"

#include "apitype.h"

#include "ucos.h"

#include "coretask.h"
#include "coreid.h"

#include "dldtype.h"
#include "dldflash.h"

#include "dld_emm.h"
#include "ca_core.h"

#define FLAG_SET(flags, bit)    (flags & 1 << bit)
#define MASK(num_bits)      ~(-1 << num_bits)
#define VERSION_ID_SIZE_IN_BITS 5
#define GET_VERSION_ID(flags)   (flags & MASK(VERSION_ID_SIZE_IN_BITS))

/***************************************************************************
 Function Name  : CORE_DownloadSoftware
 Description    : Post a message to get the download task started
 Pre            :  A matching EMM to begin download has been received OR
                   Download parameters have changed.
 Post           :  Message posted to download task.
                  
 Parameters:    : download parameters
 Global Effects : 
 Returns:       : OKAY_STATUS or NOT_OKAY_STATUS if error in posting message 
 ***************************************************************************/
int CORE_DownloadSoftware(const DOWNLOAD *download)
{
    DLD_PL_INSTRUCT_DLD payload =
    {
        {
            {0, 0, 0, 0, 0},
            0, 0, 0, 0, 0
        }
    };

    /* the following fields are all used for background download */
    payload.info.new_ird_core_version = (USHORT)download->background.software_version;
    payload.info.download_version_id = (UBYTE)GET_VERSION_ID(download->background.download_flags);
    payload.info.user_acceptance = FLAG_SET(download->background.download_flags, USER_ACCEPTANCE_BIT) ? 1 : 0;
    payload.info.switch_on_completion = FLAG_SET(download->background.download_flags, SWITCH_COMPLETION_BIT) ? 1 : 0;
    payload.info.high_priority = FLAG_SET(download->background.download_flags, HIGH_PRIORITY_BIT) ? 1 : 0;
  
    /* Send until success message to DLD task to start download */
    OSQEasyPostDlyLoop(&payload, sizeof(DLD_PL_INSTRUCT_DLD), 
                     DLD_EV_QUEUE, OSGetTaskID(), DLD_TASK, 
                     DLD_EV_INSTRUCT_DLD, OS_MSG_DELAY, 0);

    return OK;
}

/***************************************************************************
 Function Name  : SwitchCode
 Description    : Pass on the switch code EMM to the download task.
 Pre            : A Switchcode EMM has been received
 Post           : If the receiver is not currently running the new version
                  a message to switch to the new version code is sent to the
                  download task
 Parameters:    : Receiver type and new software version
 Global Effects : 
 Returns:       : OKAY_STATUS     - IRD is running the new version.
                  NOT_OKAY_STATUS - IRD is not running the new version
 ***************************************************************************/

int CORE_SwitchSoftware(ULONG software_version)
{
    DLD_PL_SWITCH_CODE payload =
    {
        {
            {0, 0, 0, 0, 0},
            0
        }
    };
    
    STATUS status;
    RX_IDENT rx_ident;

    GetIrdIdentification(&rx_ident);

    if (rx_ident.ird_core_version != (USHORT)software_version)
    {
        payload.info.new_ird_core_version = (USHORT)software_version;

        /* Send until success message to DLD task to switch code */
        OSQEasyPostDlyLoop(&payload, sizeof(DLD_PL_SWITCH_CODE), 
                           DLD_EV_QUEUE, OSGetTaskID(), DLD_TASK, 
                           DLD_EV_SWITCH_CODE, OS_MSG_DELAY, 0);

        status = NOT_OK; /* not currently running new version */
    }
    else
    {
        status = OK; /* already running new version */
    }

    return (status);
}


/***************************************************************************
 Function Name  : GetIrdIdentification
 Description    : Gets the IRD hardware and software identification
 Pre            : None
 Post           : None                  
 Parameters:    : pointer to receiver information is returned
 Global Effects : 
 Returns:       : None
 ***************************************************************************/

void GetIrdIdentification(RX_IDENT *receiver_ident)
{
  FLASH_HDR flash_hdr;
  UBYTE *active_header_addr;
  RX_TYPE rx_type;
  
  /* Information for IRD type */
  GetIrdType(&rx_type);
  receiver_ident->manufacturer_id  = rx_type.manufacturer_id;
  receiver_ident->model_id         = rx_type.model_id;
  receiver_ident->hardware_id      = rx_type.hardware_id;

  /* Information from current writable flash header */
  GetFlashMainCodeAddr(&active_header_addr);
  ReadFlashHeader(active_header_addr, &flash_hdr);
  receiver_ident->driver_version   = flash_hdr.driver_version;
  receiver_ident->ird_core_version = flash_hdr.software_version_id;
}
