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
*  Project Name     : CORE
*  Task/Module Name : System
*  File Name        : coreid.c
*  Author           : David Cox
*  Originated       :
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   prathimak  $$Date:   Jul 25 2007 10:52:40  $
*
******************************************************************************/

#include <stdint.h>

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
#include "corejump.h"
#include "coreid.h"
#ifdef ENABLE_FTM_SUPPORT
#include "ftmevent.h"
#include "coretask.h"
#endif /* ENABLE_FTM_SUPPORT */

typedef struct stb_bca {
    UBYTE   manufacturer_id;
    UBYTE   model_id;
    UBYTE   hardware_id;
    UBYTE   version_no;
    ULONG   ca_ident_no;
    ULONG   release_no;
    ULONG   broadcaster;
    UBYTE   model_id_BL2; /* loader 2 model id */
    UBYTE   model_id_BL2CFG;
} STB_BCA;

static void ReadUlong(UBYTE in_byte1, UBYTE in_byte2,
                     UBYTE in_byte3, UBYTE in_byte4,
                     ULONG *out_long);
static void GetStbBca(STB_BCA *stb_bca);

/***************************************************************************
Function Name   : ReadUlong
Description     : Read unsigned long from four bytes.
Pre             :
Post            :
Parameters:     :
Global Effects  :
Returns         : None
***************************************************************************/
static void ReadUlong(UBYTE in_byte1, UBYTE in_byte2,
                     UBYTE in_byte3, UBYTE in_byte4,
                     ULONG *out_long)
{
    *out_long = ((ULONG)in_byte1 << 24) | ((ULONG)in_byte2 << 16) |
                ((ULONG)in_byte3 << 8) | (ULONG)in_byte4;
}

/***************************************************************************
Function Name   : GetStbBca
Description     : Function provides BCA value.
Pre             :
Post            :
Parameters:     :
Global Effects  :
Returns         : None
***************************************************************************/
static void GetStbBca(STB_BCA *stb_bca)
{
    LONG stb_bca_addr;
    UBYTE *ptr_stb_bca_addr;
    USHORT bytes = 0;

    GetWpStbBcaAddr(&stb_bca_addr);
    ptr_stb_bca_addr = (UBYTE *)stb_bca_addr;

    stb_bca->manufacturer_id = ptr_stb_bca_addr[bytes++];
    stb_bca->model_id = ptr_stb_bca_addr[bytes++];
    stb_bca->hardware_id = ptr_stb_bca_addr[bytes++];
    stb_bca->version_no = ptr_stb_bca_addr[bytes++];

    ReadUlong(ptr_stb_bca_addr[bytes], ptr_stb_bca_addr[bytes+1],
              ptr_stb_bca_addr[bytes+2], ptr_stb_bca_addr[bytes+3],
              &stb_bca->ca_ident_no);
    bytes += 4;

    ReadUlong(ptr_stb_bca_addr[bytes], ptr_stb_bca_addr[bytes+1],
              ptr_stb_bca_addr[bytes+2], ptr_stb_bca_addr[bytes+3],
              &stb_bca->release_no);
    bytes += 4;

    ReadUlong(ptr_stb_bca_addr[bytes], ptr_stb_bca_addr[bytes+1],
              ptr_stb_bca_addr[bytes+2], ptr_stb_bca_addr[bytes+3],
              &stb_bca->broadcaster);
    bytes += 4;

#ifdef ENHANCED_BOOTLOADER
#if (BCA_SIZE == 512)
    bytes += 395; /*Skip signature and two reserved fields*/
#else
    bytes += 168; /* skip signature and key in box fields */

    /* Skip download version */
    bytes += 2;
#endif
    stb_bca->model_id_BL2 = ptr_stb_bca_addr[bytes++];
    stb_bca->model_id_BL2CFG = ptr_stb_bca_addr[bytes++];
#endif /* ENHANCED_BOOTLOADER */

}
#if defined(SERIAL_NUMBER_FROM_SERIAL_PARTITION)
/***************************************************************************
Function Name   : GetSerialNumberArray
Description     : Function provides Serial number array.
Pre             :
Post            :
Parameters:     :
Global Effects  :
Returns         : None
***************************************************************************/
void GetSerialNumberArray(UBYTE * serialnumberarray)
{
  UBYTE serial_addr[SERIAL_NUMBER_STRING_SIZE] = {0};
  STATUS rc = NOT_OK;

  rc = HDIGetSerialNumber(serial_addr);
  if(rc== OK)
  {
     memcpy_s(serialnumberarray,SERIAL_NUMBER_STRING_SIZE,serial_addr,SERIAL_NUMBER_STRING_SIZE);
  }
  else
  {
    /* Enable to read data in serial partition. */
    memset_s(serialnumberarray,SERIAL_NUMBER_STRING_SIZE,0,SERIAL_NUMBER_STRING_SIZE);
  }

}
#endif
/***************************************************************************
Function Name   : GetStbReleaseNo
Description     : Function to get STB release number.
Pre             :
Post            :
Parameters:     :
Global Effects  :
Returns         : None
***************************************************************************/
void GetStbReleaseNo(ULONG *release_no)
{
    STB_BCA stb_bca = {0};

    GetStbBca(&stb_bca);
    *release_no = stb_bca.release_no;
}

/***************************************************************************
Function Name   : GetBL2ModelId
Description     : Function to get model id of BL2
Pre             :
Post            :
Parameters:     : [out] : model_id_bl2
Global Effects  :
Returns         : None
***************************************************************************/
void GetBL2ModelId(UBYTE *model_id_bl2)
{
    STB_BCA stb_bca;

    GetStbBca(&stb_bca);
    *model_id_bl2 = stb_bca.model_id_BL2;
}

/***************************************************************************
Function Name   : GetIrdType
Description     : Function to get IRD type.
Pre             :
Post            :
Parameters:     :
Global Effects  :
Returns         : None
***************************************************************************/
void GetIrdType(RX_TYPE *rx_type)
{
    STB_BCA stb_bca;

    GetStbBca(&stb_bca);
    rx_type->manufacturer_id = stb_bca.manufacturer_id;
    rx_type->model_id        = stb_bca.model_id;
    rx_type->hardware_id     = stb_bca.hardware_id;
#ifdef ENHANCED_BOOTLOADER
    rx_type->model_id_bl2    = stb_bca.model_id_BL2;
    rx_type->model_id_bl2cfg    = stb_bca.model_id_BL2CFG;
#endif /*ENHANCED_BOOTLOADER*/
}

/***************************************************************************
Function Name   : GetIrdCaNumber
Description     : Function to get IRD CA number.
Pre             :
Post            :
Parameters:     :
Global Effects  :
Returns         : None
***************************************************************************/
void GetIrdCaNumber(ULONG *ca_number)
{
    STB_BCA stb_bca = {0};

    GetStbBca(&stb_bca);
    *ca_number = stb_bca.ca_ident_no;
}

/***************************************************************************
Function Name   : CORE_GetIrdCaNumber
Description     : Function to get IRD CA number.
Pre             :
Post            :
Parameters:     :ULONG *ca_number
Global Effects  :
Returns         : None
***************************************************************************/
void CORE_GetIrdCaNumber(ULONG *ca_number)
{
     GetIrdCaNumber(ca_number);
}

/*******************************************************************************
 *
 *  Function Name : CORE_SetReceiverId
 *  Description   : This is used by CASM to set the Receiver ID.
 *
 *  Parameters    : ULONG   receiver_id
 *  Changes       : N/A
 *  Returns       : N/A
 *
 ******************************************************************************/
void CORE_SetReceiverId(ULONG receiver_id)
{
#ifdef ENABLE_FTM_SUPPORT
    FTM_PL_RID_AVAILABLE    rid_event;

    rid_event.receivedId = receiver_id;

    (void)OSQEasyPostDlyLoop((void *) &rid_event,
                             (UBYTE)sizeof(rid_event),
                             FTM_EV_QUEUE,
                             OSGetTaskID(),
                             FTM_TASK,
                             FTM_EV_RID_AVAILABLE,
                             10,
                             3);
#endif /* ENABLE_FTM_SUPPORT */
}

