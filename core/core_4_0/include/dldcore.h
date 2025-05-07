/*****************************************************************************
*  Copyright (c) 2004  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : Forground Download
*  File Name        : dldcore.h
*  Author           : Umesh Naidu
*  Originated       : 10/05/2007
*
*  Description      : prototypes for the Core <---> Foreground Downloader
*                     interface
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   umeshns  $$Date:   May 15 2007 21:58:36  $
*
******************************************************************************/

#ifndef _DLDCORE_H
#define _DLDCORE_H

#define DLD_EV_INSTRUCT_DLD             (0x58000091UL)

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
#define DLD_EV_INSTRUCT_IPC_SW_DLD      (0x58000096UL)
#endif

#ifndef _COREID_H
#include "coreid.h"
#endif /* #ifndef _COREID_H */

/*Definitions*/
#define OS_TICK                    (100)
#define DLD_RESET_TIME             (5)
#define DLD_FDCA_RESET_TIME		   (200) /*2 sec*/

#define MAIN_RESIDENT_SOFTWARE_DOWNLOAD_TYPE     (0x00)
#define RESIDENT_APPLICATION_SOFTWARE_DOWNLOAD   (0x01)
#define SECOND_LOADER_DOWNLOAD_TYPE              (0xFE)
#define BL2CFG_DOWNLOAD_TYPE                     (0xFC)
#define THIRD_LOADER_DOWNLOAD_TYPE               (0xFD)
#define DISASTER_MAIN_SOFTWARE_DOWNLOAD_TYPE     (0xFF)

/* Default values, meaning targets all irrespective of ID's */
#define DEFAULT_MANUFACTURER_ID     (0xFF)  /* 0xFF targets all STB vendors */
#define DEFAULT_MODEL_ID            (0xFF)  /* 0xFF targets all hardware models */
#define DEFAULT_HARDWARE_ID         (0xFF)  /* 0xFF targets all hardware types */

#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) || defined(ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT)
#define IP_ADDRESS_STRING_LENGTH    (16)
#endif

/*Data structures*/
typedef enum
{
    NORMAL_DLD_NOT_AVAILABLE,
    NORMAL_DLD_AVAILABLE,
    NORMAL_DLD_AWAITING_START_EVENT

}FDLD_INIT_STATE;

typedef enum
{
    IMMEDIATE_COMMENCEMENT = 0x00,
    GET_USER_PERMISSION = 0x01

} DLD_USER_ACCEPTANCE;

typedef enum
{
    LOW_PRIORITY_DLD = 0x00,
    HIGH_PRIORITY_DLD = 0x01

} DLD_PRIORITY_VALUE;

typedef enum
{
    SWITCH_ON_COMPLETION_FALSE = 0x00,
    SWITCH_ON_COMPLETION_TRUE = 0x01
} DLD_SWITCH_ON_COMPLETION;

/* end definitions */


/* Structure to store FDCA resolution */
typedef struct _FDCA_RESOLUTION_ {
    AV_PORT         av_port;
    USHORT          horz_resolution;
    USHORT          vert_resolution;
    REFRESH_RATE    scan_rate;
    VIDEO_SCAN_MODE scan_mode;
} FDCA_RESOLUTION;

typedef struct download_emm {
    RX_IDENT receiver_id;
    USHORT   new_ird_core_version;  /* The new software version
                                       to be downloaded */

    USHORT   download_type;         /* 0x00 - Run time download
                                       0x01 - Residiant software download
                                       0xff - Loader one
                                       0xfe - Loader two
                                       reference doc : N3T008G */

    UBYTE    user_acceptance;       /* 0 = immediate commencement
                                       1 = get user permission */

    UBYTE    switch_on_completion;  /* 0 = wait for switch EMM
                                       1 = switch once dowload completed */

    UBYTE    high_priority;         /* 0 = no
                                       1 = yes */
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
    UBYTE    application_id;        /*CQ1299961: Required by PACE BL to download OTA images
                                                 on NDS MRS*/
#endif
} DOWNLOAD_EMM;

#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) || defined(ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT)
typedef struct _IPC_STB_SW_DOWNLOAD_INFO
{
    UBYTE   manufacturer_id;
    UBYTE   model_id;
    UBYTE   hardware_id;
    UBYTE   download_mode;
    UBYTE   download_type;
    USHORT  version;
    char    gateway_ip_address[IP_ADDRESS_STRING_LENGTH];
}IPC_STB_SW_DOWNLOAD_INFO;
#endif

typedef struct
{
    DOWNLOAD_EMM info;
} DLD_PL_INSTRUCT_DLD;


typedef struct download_tuning_table
{
    BOOLEAN used;
    SERVICE_REF linkage_service;
    DELIVERY_DESC delivery;
}DLD_TUNING_TABLE_ENTRY;

typedef struct tag_software_version
{
    USHORT main_software_version;
#ifdef ENHANCED_BOOTLOADER
    USHORT bl2_software_version;
    USHORT bl2cfg_software_version;
#endif /*ENHANCED_BOOTLOADER*/
}SOFTWARE_VERSION;

/*This enum is added for mrsr 3-1 requirement in HDI-DSN-172*/
typedef enum
{
    BL2_FLASH_HEADER_NOT_PRESENT,
    BL2_FLASH_HEADER_PRESENT_VALID,
    BL2_FLASH_HEADER_PRESENT_INVALID
}BL2_FLASH_HEADER_STATUS;

typedef enum
{
    BL2CFG_FLASH_HEADER_NOT_PRESENT,
    BL2CFG_FLASH_HEADER_PRESENT_VALID,
    BL2CFG_FLASH_HEADER_PRESENT_INVALID
}BL2CFG_FLASH_HEADER_STATUS;

#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
BOOLEAN GetSoftwareVersionNumber(SOFTWARE_VERSION *psoftware_version,BL2_FLASH_HEADER_STATUS *bl2_flash_header_status,BL2CFG_FLASH_HEADER_STATUS *bl2cfg_flash_header_status);
#else
BOOLEAN GetSoftwareVersionNumber(SOFTWARE_VERSION *psoftware_version,BL2_FLASH_HEADER_STATUS *bl2_flash_header_status);
#endif
/* Function prototype to determine dld mode, it is a stub that always returns TRUE */
extern BOOLEAN ForegroundDownloadMode(void);

extern STATUS GetFdcaResolution(FDCA_RESOLUTION *resolution);
extern STATUS SetFdcaResolution(FDCA_RESOLUTION *resolution);

void FGDLNewConfigDoc(void);

HDI_STATUS DldRequestCableLock(const DELIVERY_DESC *delivery);

BOOLEAN IsDownloadTuningTableScanRunning(void);

STATUS NitProcessSsuLinkageDescriptor (UBYTE *section, ULONG oui, RX_TYPE stb_bca,
                                    SERVICE_REF *linkage_service, USHORT *section_bits_processed);

void CheckLineStandard(UBYTE video_std,BOOLEAN *is_525_line_std,BOOLEAN *is_625_line_std);

#ifdef ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT
void DLDIPC_HandleIpcSwDldInfo(IPC_STB_SW_DOWNLOAD_INFO *ipc_sw_dld_info);
#endif

#endif /* ! _DLDCORE_H */

