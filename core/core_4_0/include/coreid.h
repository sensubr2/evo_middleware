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
*  File Name           : coreid.h
*  Author              : David Cox
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   DUPLOCKP  $$Date:   08 Mar 2001 14:48:50  $
*
******************************************************************************/

#ifndef _COREID_H
#define _COREID_H

#ifndef H_N2T008
typedef struct rx_type {                /* Receiver (IRD) Type Record */
        UBYTE   manufacturer_id;
        UBYTE   model_id;
        UBYTE   hardware_id;
#ifdef ENHANCED_BOOTLOADER
        UBYTE   model_id_bl2;
        UBYTE   model_id_bl2cfg;
#endif /*ENHANCED_BOOTLOADER*/
} RX_TYPE;
#endif

typedef struct rx_ident {
        UBYTE   manufacturer_id;
        UBYTE   model_id;
        UBYTE   hardware_id;
        UBYTE   driver_version;
        USHORT  ird_core_version;
} RX_IDENT;


typedef struct rx_stb_info {
        UBYTE  manufacturer_id;
        UBYTE  model_id;
        UBYTE  hardware_id;
        UBYTE  auxiliary_type;          /*reserved*/
        UBYTE  ird_core_version;
        USHORT software_version;
        UBYTE  download_type;
        UBYTE  user_acceptance;
        UBYTE  switch_on_completion;
        UBYTE  priority;
        UBYTE  checksum;
} RX_STB_INFO;

typedef struct flash_header_ex {
    UBYTE download_version_id;
    UBYTE is_valid_bl2; /* validity of second loader, based on flash header validation */
    USHORT software_version_id_bl2;
    USHORT software_version_id_bl2cfg;
} FLASH_HEADER_EX;

extern void GetIrdType(RX_TYPE *rx_type);
extern void GetIrdIdentification(RX_IDENT *receiver_ident);
extern void GetIrdCaNumber(ULONG *ca_number);
#if defined(SERIAL_NUMBER_FROM_SERIAL_PARTITION)
extern void GetSerialNumberArray(UBYTE * serialnumberarray);
#endif
extern void GetCAVersion( USHORT *version_number);
extern void GetStbReleaseNo(ULONG *release_no);
extern void GetFlashHeaderData(FLASH_HEADER_EX *flash_header_ex);
extern void CORE_GetIrdCaNumber(ULONG *ca_number);
extern void CORE_SetReceiverId(ULONG receiver_id);

void GetBL2ModelId(UBYTE *model_id_bl2);
STATUS EnquirySTBIdentity(STB_IDENTITY *identity);

#endif /* #ifndef _COREID_H */
