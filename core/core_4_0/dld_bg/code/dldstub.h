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
*  Task/Module Name    : Download Stub Functions
*  File Name           : dldstub.c
*  Author              : N. D. Holt
*  Originated          :
*
*  Description         : This file contains stubbed functions which are relevant
*                      : only to the Download Task Module Test Harness
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   HOLTN  $$Date:   Nov 15 1996 10:45:14  $
*
******************************************************************************/

#ifndef _DLDSTUB_H
#define _DLDSTUB_H

    /* Include Files */
    
    #include "common.h"
    #include "dldflash.h"

/* Flash Ranges */
#define FLASH_SIZE              (sizeof(TTL_FLASH))
#define MAX_SOFTWARE_SIZE       (sizeof(FLASH_CDE))

#define ACTIVE_FLASH_BASE       (&active_flash_area)
#define ACTIVE_FLASH_TOP        ((UBYTE *)((ULONG)(&active_flash_area) + FLASH_SIZE - 1))
#define ACTIVE_HEADER_ADDR      (&active_flash_area.unprot.header)
#define ACTIVE_CODE_ADDR        (&active_flash_area.unprot.code)

/* Flash Write protected version addresses (exist in both flash chips) */

/* ??? Set rx_type to RAM location for testing purposes

#define MANUFACTURER_ID_ADDR    (&active_flash_area.rx_type.manuf_id)
#define MODEL_TYPE_ADDR         (&active_flash_area.rx_type.mdl_type)
#define HARDWARE_TYPE_ADDR      (&active_flash_area.rx_type.hdw_type) */

#define INACTIVE_FLASH_BASE     (&inactive_flash_area)
#define INACTIVE_FLASH_TOP      ((UBYTE *)((ULONG)(&inactive_flash_area) + FLASH_SIZE - 1))
#define INACTIVE_HEADER_ADDR    (&inactive_flash_area.unprot.header)
#define INACTIVE_CODE_ADDR      (&inactive_flash_area.unprot.code)


    typedef struct
    {
            UBYTE   flsh_sctn1[1024];
            UBYTE   flsh_sctn2[2048];
            UBYTE   flsh_sctn3[2048];
            UBYTE   flsh_sctn4[2048];
            UBYTE   flsh_sctn5[2048];
            UBYTE   flsh_sctn6[2048];
            UBYTE   flsh_sctn7[2048];
    } FLASH_CDE;                        /* Flash Code Structure */

    typedef struct
    {
            FLASH_HDR header;
            FLASH_CDE code;
    } RW_FLASH;                         /* Read/Write Flash Structure */

    typedef struct
    {
            UBYTE   manuf_id;
            UBYTE   mdl_type;
            UBYTE   hdw_type;
            UBYTE   padding[13];
    } RXI_FLASH;                        /* Receiver Id Flash */

    typedef struct
    {
            RXI_FLASH   rx_type;            /* Receiver Identity */
            RW_FLASH    unprot;             /* R/W Flash Header and Code */
    }TTL_FLASH;

    typedef struct
    {
        UBYTE           active_flash;
        UBYTE           boot_error;
        UBYTE           dld_status;
        SERVICE_REF     dld_service;
        UBYTE           reserved[3];
        ULONG           dca_crc;
    }DCA_STRUCT;

    extern TTL_FLASH   active_flash_area;
    extern TTL_FLASH   inactive_flash_area;
    
    void FlashLookUp(TTL_FLASH *flash_addr);
    void DCALookUp(USHORT dca_addr);
    void FlashHeaderDel(FLASH_HDR *flash_hdr);

    STATUS SysReadNvram( USHORT addr, int length, void*  data );
    void   SysWriteNvram( USHORT addr, int length, void*  data );

    void FillPMT(char *fname);
    void FillCDT(char *fname);

    #define NOT_SET 0
    #define SET 1

#endif

