/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : DLD
*  File Name        : NDLDFDCA.C
*  Author           : Thangarasu K
*  Originated       :
*
*  Description      : FDCA packing/unpacking
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.18  $$Author:   thangarasuk  $$Date:   Mau 08 2017 15:28:22  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>

#ifdef DEBUG
#include "assert.h"
#endif


/* CDI include */
#include "bslcomm.h"
#include "bslcomm_tables.h"

#include "ucos.h"

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdinvram.h"
#include "hdivideo.h"
#include "hdifront.h"

/* SHIM includes */
#include "hdishim_bslcomm.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apinvram.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "api_cmm.h"

/* Intermodule includes */
#include "coretask.h"
#include "nvmcore.h"
#include "dvb.h"
#include "core_cfg.h"
#include "coredbg.h"
#include "cmi_cmm.h"

/* Intramodule includes */
#include "ndldcrc.h"
#include "ndldend.h"
#include "ndldfdca.h"
#include "dldcore.h"

#define BSLCOMM_FDCA_AREA_LENGTH             0x100 /* 256 bytes */
#define BSLCOMM_FDCA_MW_FLAG_DEVICE_READ     0x1
#define BSLCOMM_CRC_OPERATION_UPDATE         0x01
#define BSLCOMM_CRC_OPERATION_VALIDATE       0x02


typedef struct
{
    BSLCOMM_TABLE_TYPE   type;
    BSLCOMMTableInfo     info;
    uint32_t             flag;
    union
    {
        TableID0011 table_0011;
        TableID000B table_000B;
    } data;
} MW_BSLCOMM_TABLE;


/* Static variable used to avoid frequent read of actual physical device */
static DLD_FDCA f_current_fdca;

static MW_BSLCOMM_TABLE     f_mw_current_bslcomm;
static uint32_t             f_mw_bslcomm_tableInfo_array_sz;
static BSLCOMMTableInfo     *f_mw_bslcomm_tableInfo_array;

/* Function prototypes */
static void BytesToLNB(UBYTE *ptr_fdca, DLD_LNB_CONFIG *dld_lnb, USHORT *bytes);
static void LNBToBytes(DLD_LNB_CONFIG *dld_lnb, UBYTE *ptr_fdca, USHORT *bytes);
static void BytesToDeliveryDesc(UBYTE *ptr_fdca, DLD_DELIVERY_DESC *dld_delivery, USHORT *bytes);
static void DeliveryDescToBytes(DLD_DELIVERY_DESC *dld_delivery, UBYTE *ptr_fdca, USHORT *bytes);
static STATUS TableID000BBytesToFdca(TableID000B *ptr_fdca_tbl, DLD_FDCA *dld_fdca);
static STATUS TableID0011BytesToFdca(TableID0011 *ptr_fdca_tbl, DLD_FDCA *dld_fdca);
static STATUS FdcaBytesToTableID000B(DLD_FDCA *dld_fdca, TableID000B *ptr_fdca_tbl);
static STATUS FdcaBytesToTableID0011(DLD_FDCA *dld_fdca, TableID0011 *ptr_fdca_tbl);
static STATUS WriteDeviceFDCA(DLD_FDCA *fdca);
static STATUS ReadDeviceFDCA(DLD_FDCA *fdca);
static BOOLEAN ValidateBSLCOMMCrc32(UBYTE *addr, uint32_t length, uint8_t *bslcmom_crc, uint8_t operation);



static void DebugBslcommMiddlewareFDCA(DLD_FDCA *fdca);
static void DebugBslcommTableID000B(MW_BSLCOMM_TABLE *bslcommData);
static void DebugBslcommTableID0011(MW_BSLCOMM_TABLE *bslcommData);

/*
**  ----------------------- FDCA Structure in TABLE B of BSLCOMM -------------------------
**  --------------------------------------------------------------------------------------
**       Name                           No of Bits   Description
**  --------------------------------------------------------------------------------------
**   Version Number                         8       FDCA version number. Can be rolled back to BCA Version Number. Should be 0x0b
**   Activation Byte                        8       Activation Byte
**   Activation Byte for Bootloader2        8       Activation Byte for Secondary Foreground Download.
**   Generic Configuration Byte             8       If GHOST_PID_USAGE_MASK 0x01, then support ghost PID Mode (Unused)
**   Region ID                              16      Localised Region ID (Unused)
**   System Op Mode                         8       System Operating Mode
**   Reserved                               8       Reserved
**   Software Version                       16      Software Upgrade Version
**   Bootloader2 Software Version           16      Bootloader2 Software Upgrade Version
**   LNB                                 12 x 8     LNB parameter
**   Tuning                             104 x 8     Tuning Parameters
**   Video Standard                         8       525 or 625 Composite Video Standard
**   Channel Mode                           8       UHF/VHF Channel Mode
**   Channel Number                         8       UHF/VHF Channel Number
**   AV Port                                8       Video Output Port
**   Horizontal Resolution                  16      Horizontal Resolution of the HD Video Output
**   Vertical Resolution                    16      Vertical Resolution of the HD Video Output
**   Scan Rate                              16      Video Scan Rate for HD Video. Output in 0.01Hz
**   Scan Mode                              8       Scan Mode for HD Output
**   Switch Mode                            8       External Switch Mode
**   Switch Command String               32 x 8     String to Control the Switch
**   Reserved                            20 x 8     Reserved for future use
**   Download Status                      6 x 8     The status of the last download
**   Installation Mode                      8       Installation mode
**   Cisco Reserved                      49 x 8     Reserved for future use
**   Next Extension Offset                  32      The offset of the extension field from the end of FDCA byte
**   FDCA CRC                               32      MPEG-2 CRC of FDCA
**  --------------------------------------------------------------------------------------
**   Total                              256 x 8
**  --------------------------------------------------------------------------------------
*/
/*
**  ------------------------------ LNB Structure in FDCA  --------------------------------
**  --------------------------------------------------------------------------------------
**       Name                           No of Bits   Description
**  --------------------------------------------------------------------------------------
**   Local Oscillator 1                     16      Local Oscillator 1
**   Local Oscillator 2                     16      Local Oscillator 2
**   Switch Point                           32      Switch point of band selection
**   Intersion                              8       Inversion
**   Polarisation Mode                      8       Polarisation Mode
**   Reserved                               16      Reserved
**  --------------------------------------------------------------------------------------
**   Total                               10 x 8 + 2 x 8 (reserved) = 12 * 8
**  --------------------------------------------------------------------------------------
*/
/*
**  ----------------------------- LNB EX Structure in FDCA  ------------------------------
**  --------------------------------------------------------------------------------------
**       Name                           No of Bits   Description
**  --------------------------------------------------------------------------------------
**   Local Oscillator 1                     16      Local Oscillator 1
**   Local Oscillator 2                     16      Local Oscillator 2
**   Switch Point                           16      Switch point of band selection
**   Polarisation Mode                      8       Polarisation Mode
**   Tone Mode                              8       Tone control mode
**   Orbital Position                       16      Satellite Orbital Position
**   West East Flag                         8       Satellite West East of the Orbit
**   Reserved                               8       Reserved
**  --------------------------------------------------------------------------------------
**   Total                               12 x 8
**  --------------------------------------------------------------------------------------
*/
/*
**  ---------------------------- Delivery Structure in FDCA  -----------------------------
**  --------------------------------------------------------------------------------------
**       Name                           No of Bits   Description
**  --------------------------------------------------------------------------------------
**   Frequency                              32      Frequency
**   Orbital Position                       16      Satellite Orbital Position
**   West East Flag                         8       Satellite West East of the Orbit
**   Symbol Rate                            32      Symbol Rate
**   Modulation System                      8       Modulation System
**   Modulation                             8       Modulation Scheme
**   Rolloff                                8       Rolloff Factor
**   FEC Rate Inner                         8       Forward Error Correction (FEC)
**   Polarisation Type                      8       Polarisation
**   Reserved                               24      Reserved
**  --------------------------------------------------------------------------------------
**   Total                               19 x 8
**  --------------------------------------------------------------------------------------

**  ----------------------- FDCA Structure in TABLE 11 of BSLCOMM -------------------------
**  --------------------------------------------------------------------------------------
uint8_t   versionNumber;
uint16_t  activationByte;
uint8_t   activationByte2ndLdr;
uint8_t   activationByte2ndLdrConfigurator;
uint8_t   activationByte3rdLdr;
uint8_t   activationBytePrimaryMRS;
uint8_t   activationByteSecondaryMRS;
uint16_t  softwareUpgradeVer2ndLdr;
uint16_t  softwareUpgradeVer2ndLdrConfigurator;
uint16_t  softwareUpgradeVer3rdLdr;
uint16_t  softwareUpgradePrimaryMRSVersion;
uint16_t  softwareUpgradeSecondaryMRSVersion;
uint8_t   status2ndLdrDownload[BSLCOMM_T0011_STATUS_BYTES];
uint8_t   status2ndLdrConfiguratorDownload[BSLCOMM_T0011_STATUS_BYTES];
uint8_t   status3rdLdrDownload[BSLCOMM_T0011_STATUS_BYTES];
uint8_t   statusPrimaryMRSDownload[BSLCOMM_T0011_STATUS_BYTES];
uint8_t   statusSecondaryMRSDownload[BSLCOMM_T0011_STATUS_BYTES];
uint8_t   displayBuffer2ndLdr[BSLCOMM_T0011_DISPLAY_BUFFER_BYTES];
uint8_t   displayBuffer2ndLdrConfigurator[BSLCOMM_T0011_DISPLAY_BUFFER_BYTES];
uint8_t   displayBuffer3rdLdr[BSLCOMM_T0011_DISPLAY_BUFFER_BYTES];
uint8_t   displayBufferPrimaryMRS[BSLCOMM_T0011_DISPLAY_BUFFER_BYTES];
uint8_t   displayBufferSecondaryMRS[BSLCOMM_T0011_DISPLAY_BUFFER_BYTES];
uint8_t   genericConfigurationByte;
uint16_t  regionID;
uint8_t   systemOpMode;
uint8_t   LNB[BSLCOMM_T0011_LNB_BYTES];
uint8_t   downloadConfiguration[BSLCOMM_T0011_DOWNLOAD_CONFIGURATION_BYTES];
uint8_t   videoStandard;
uint8_t   channelMode;
uint8_t   channelNumber;
uint8_t   AVport;
uint16_t  horizontalRes;
uint16_t  verticalRes;
uint16_t  scanRate;
uint8_t   scanMode;
uint8_t   externalSwitchMode;
uint8_t   externalSwitchCmdStr[BSLCOMM_T0011_EXTERNAL_SWITCH_CMD_STR_BYTES];
uint8_t   installationMode;
uint8_t   networkConfiguration[BSLCOMM_T0011_NETWORK_CONFIGURATION_BYTES];
uint8_t   reserved1[1885];
uint8_t   crc32[4];
*/


static void DebugBslcommMiddlewareFDCA(DLD_FDCA *fdca)
{
#ifdef CORE_DLD_DBG
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," ------------- Bslcomm FDCA Print start --------------- "));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," version_number = 0x%x ",
            fdca->version_number));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," activation_byte_loader1 = 0x%x ",
            fdca->activation_byte_loader1));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," activation_byte_loader2 = 0x%x ",
            fdca->activation_byte_loader2));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," activation_byte_loader3 = 0x%x ",
            fdca->activation_byte_loader3));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," activation_byte_loader4 = 0x%x ",
            fdca->activation_byte_loader4));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," region_id = 0x%x ",
            fdca->region_id));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," sys_op_mode = 0x%x ",
            fdca->sys_op_mode));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," sw_upgrade_version_loader1 = 0x%x ",
            fdca->sw_upgrade_version_loader1));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," sw_upgrade_version_loader2 = 0x%x ",
            fdca->sw_upgrade_version_loader2));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," sw_upgrade_version_loader3 = 0x%x ",
            fdca->sw_upgrade_version_loader3));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," sw_upgrade_version_loader4 = 0x%x ",
            fdca->sw_upgrade_version_loader4));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA",""));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," Local_Oscillator_1 = 0x%x (%d)",
            fdca->lnb.lo1,fdca->lnb.lo1));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," Local_Oscillator_2 = 0x%x (%d)",
            fdca->lnb.lo2,fdca->lnb.lo2));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," polarisation_mode = 0x%x ",
            fdca->lnb.polarisation_mode));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," switch_point = 0x%x (%d)",
            fdca->lnb.switch_point,fdca->lnb.switch_point));
#ifdef ENABLE_BSLCOMM_LNB_EX_SUPPORT
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," tone_mode = 0x%x ",
            fdca->lnb.tone_mode));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," orbital_position = 0x%x ",
            fdca->lnb.orbital_position));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," west_east_flag = 0x%x ",
            fdca->lnb.west_east_flag));
#else
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "DebugBslcommMiddlewareFDCA"," invert = 0x%x ",
        fdca->lnb.invert));
#endif
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA",""));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," Delivery_tag = 0x%x ",
            fdca->delivery.tag));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," frequency = 0x%x ",
            fdca->delivery.network.satellite.frequency));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," symbol_rate = 0x%x ",
            fdca->delivery.network.satellite.symbol_rate));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," orbital_position = 0x%x ",
            fdca->delivery.network.satellite.orbital_position));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," modulation = 0x%x ",
            fdca->delivery.network.satellite.modulation));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," FEC_inner = 0x%x ",
            fdca->delivery.network.satellite.FEC_inner));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," west_east_flag = 0x%x ",
            fdca->delivery.network.satellite.west_east_flag));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," polarisation = 0x%x ",
            fdca->delivery.network.satellite.polarisation));

     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA",""));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," video_std = 0x%x ",
            fdca->video_std));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," channel_mode = 0x%x ",
            fdca->channel_mode));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," channel_number = 0x%x ",
            fdca->channel_number));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," av_port = 0x%x ",
            fdca->av_port));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," horz_resolution = 0x%x ",
            fdca->horz_resolution));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," vert_resolution = 0x%x ",
            fdca->vert_resolution));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," installation_mode = 0x%x ",
            fdca->installation_mode));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," next_extension_offset = 0x%x ",
            fdca->next_extension_offset));
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA"," crc  = 0x%x ", fdca->crc));

     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommMiddlewareFDCA","  ------------- Bslcomm FDCA Print end   --------------- "));
#endif
}

static void DebugBslcommTableID000B(MW_BSLCOMM_TABLE *bslcommData)
{
#ifdef CORE_DLD_DBG
    uint32_t i = 0;
    UBYTE    *ptr_fdca = bslcommData->data.table_000B.fdcaData;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommTableID000B"," -------------MW_BSLCOMM_TABLE.data.TableID000B(START)----- "));

    for (i = 0; i < bslcommData->info.size; i++)
    {
        if((i%16 == 0) && (i != 0))
        {
            printf(" | \n");
        }
        else if((i%4 == 0) && (i != 0))
        {
            printf(" | ");
        }

        printf(" %02x ",ptr_fdca[i]);
    }

    printf(" |\n");
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommTableID000B", " -------------MW_BSLCOMM_TABLE.data.TableID000B(END)---- "));
#endif

}

static void DebugBslcommTableID0011(MW_BSLCOMM_TABLE *bslcommData)
{
#ifdef CORE_DLD_DBG
    uint32_t            i = 0;
    USHORT              bytes = 0;
    UBYTE               *ptr_fdca = &(bslcommData->data.table_0011);
    TableID0011         *ptr_fdca_tbl = &(bslcommData->data.table_0011);
    DLD_LNB_CONFIG      dld_lnb = {0};
    DLD_DELIVERY_DESC   *dld_delivery = NULL;
    STATUS status = OK;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DebugBslcommTableID0011"," -------------MW_BSLCOMM_TABLE.data.TableID0011(START)----- "));

    if((status = CMIMemoryRequest(dld_delivery, NO_DISCARD, sizeof(DLD_DELIVERY_DESC))) == OK)
    {
        memset(dld_delivery,0,sizeof(DLD_DELIVERY_DESC));

        for (i = 0; i < bslcommData->info.size; i++)
        {
            if((i%16 == 0) && (i != 0))
            {
                printf(" |\n");
            }
            else if((i%4 == 0) && (i != 0))
            {
                printf("| ");
            }
            printf(" %02x ", ptr_fdca[i]);
        }

        printf(" |\n");

        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->versionNumber = %d",
                ptr_fdca_tbl->versionNumber));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->activationByte = %d",
                ptr_fdca_tbl->activationByte));

        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->activationByte2ndLdr = %d",
                ptr_fdca_tbl->activationByte2ndLdr));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->activationByte2ndLdrConfigurator = %d",
                ptr_fdca_tbl->activationByte2ndLdrConfigurator));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->activationByte3rdLdr = %d",
                ptr_fdca_tbl->activationByte3rdLdr));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->activationBytePrimaryMRS = %d",
                ptr_fdca_tbl->activationBytePrimaryMRS));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->activationByteSecondaryMRS = %d",
                ptr_fdca_tbl->activationByteSecondaryMRS));

        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->softwareUpgradeVer2ndLdr = %d",
                (((ptr_fdca_tbl->softwareUpgradeVer2ndLdr)<<8)|((ptr_fdca_tbl->softwareUpgradeVer2ndLdr)>>8))));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->softwareUpgradeVer2ndLdrConfigurator = %d",
                (((ptr_fdca_tbl->softwareUpgradeVer2ndLdrConfigurator)<<8)|((ptr_fdca_tbl->softwareUpgradeVer2ndLdrConfigurator)>>8))));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->softwareUpgradeVer3rdLdr = %d",
                (((ptr_fdca_tbl->softwareUpgradeVer3rdLdr)<<8)|((ptr_fdca_tbl->softwareUpgradeVer3rdLdr)>>8))));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->softwareUpgradePrimaryMRSVersion = %d",
                (((ptr_fdca_tbl->softwareUpgradePrimaryMRSVersion)<<8)|((ptr_fdca_tbl->softwareUpgradePrimaryMRSVersion)>>8))));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->softwareUpgradeSecondaryMRSVersion = %d",
                (((ptr_fdca_tbl->softwareUpgradeSecondaryMRSVersion)<<8)|((ptr_fdca_tbl->softwareUpgradeSecondaryMRSVersion)>>8))));

        /* Update Download Status bytes */
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->status2ndLdrDownload")) ;

        for (i = 0; i < BSLCOMM_T0011_STATUS_BYTES; ++i)
        {

            if((i%16 == 0) && (i != 0))
            {
                printf(" |\n");
            }
            else if((i%4 == 0) && (i != 0))
            {
               printf("| ");
            }
            printf(" %c", ptr_fdca_tbl->status2ndLdrDownload[i]);
        }

        printf(" |\n");
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->status2ndLdrConfiguratorDownload")) ;
        for (i = 0; i < BSLCOMM_T0011_STATUS_BYTES; ++i)
        {
            if((i%16 == 0) && (i != 0))
            {
               printf(" |\n");
            }
            else if((i%4 == 0) && (i != 0))
            {
               printf("| ");
            }
            printf(" %c", ptr_fdca_tbl->status2ndLdrConfiguratorDownload[i]);
        }

        printf(" |\n");
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->status3rdLdrDownload")) ;

        for (i = 0; i < BSLCOMM_T0011_STATUS_BYTES; ++i)
        {
            if((i%16 == 0) && (i != 0))
            {
               printf(" |\n ");
            }
            else if((i%4 == 0) && (i != 0))
            {
               printf("| ");
            }
            printf(" %c", ptr_fdca_tbl->status3rdLdrDownload[i]);
        }

        printf(" |\n");
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->statusPrimaryMRSDownload")) ;
        for (i = 0; i < BSLCOMM_T0011_STATUS_BYTES; ++i)
        {

            if((i%16 == 0) && (i != 0))
            {
               printf(" |\n ");
            }
            else if((i%4 == 0) && (i != 0))
            {
               printf("| ");
            }
            printf(" %c", ptr_fdca_tbl->statusPrimaryMRSDownload[i]);
        }

        printf(" |\n");
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->statusSecondaryMRSDownload"));

        for (i = 0; i < BSLCOMM_T0011_STATUS_BYTES; ++i)
        {
            if((i%16 == 0) && (i != 0))
            {
               printf(" |\n ");
            }
            else if((i%4 == 0) && (i != 0))
            {
               printf("| ");
            }
            printf(" %c", ptr_fdca_tbl->statusSecondaryMRSDownload[i]);
        }

        printf(" |\n");
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->genericConfigurationByte = %d",
                ptr_fdca_tbl->genericConfigurationByte));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->regionID = %d",
                (((ptr_fdca_tbl->regionID)<<8)|((ptr_fdca_tbl->regionID)>>8))));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->systemOpMode = %d",
                ptr_fdca_tbl->systemOpMode));

        bytes = 0;
        BytesToLNB(&(ptr_fdca_tbl->LNB[0]), &dld_lnb, &bytes);
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->LNB.lo1 = %d",
                dld_lnb.lo1));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->LNB.lo2 = %d",
                dld_lnb.lo2));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->LNB.invert = %d",
                dld_lnb.invert));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->LNB.polarisation_mode = %d",
                dld_lnb.polarisation_mode));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->LNB.switch_point = %d",
                dld_lnb.switch_point));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->LNB.tone_mode = %d",
                dld_lnb.tone_mode));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->LNB.orbital_position = %d",
                dld_lnb.orbital_position));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->LNB.west_east_flag = %d",
                dld_lnb.west_east_flag));

        bytes = 0;
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->downloadConfiguration.tag = %d",
                ptr_fdca_tbl->downloadConfiguration[0]));

        BytesToDeliveryDesc(&(ptr_fdca_tbl->downloadConfiguration[1]),dld_delivery, &bytes);
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->downloadConfiguration.satellite.frequency = %d",
                dld_delivery->network.satellite.frequency));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->downloadConfiguration.satellite.symbol_rate = %d",
                dld_delivery->network.satellite.symbol_rate));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->downloadConfiguration.satellite.orbital_position = %d",
                dld_delivery->network.satellite.orbital_position));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->downloadConfiguration.satellite.modulation = %d",
                dld_delivery->network.satellite.modulation));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->downloadConfiguration.satellite.FEC_inner = %d",
                dld_delivery->network.satellite.FEC_inner));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->downloadConfiguration.satellite.west_east_flag= %d",
                dld_delivery->network.satellite.west_east_flag));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->downloadConfiguration.satellite.polarisation = %d",
                dld_delivery->network.satellite.polarisation));

        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->videoStandard = %d",
                ptr_fdca_tbl->videoStandard));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->channelMode = %d",
                ptr_fdca_tbl->channelMode));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->channelNumber = %d",
                ptr_fdca_tbl->channelNumber));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->AVport = %d",
                ptr_fdca_tbl->AVport));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->horizontalRes = %d",
                (((ptr_fdca_tbl->horizontalRes)<<8)|((ptr_fdca_tbl->horizontalRes)>>8))));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->verticalRes = %d",
                (((ptr_fdca_tbl->verticalRes)<<8)|((ptr_fdca_tbl->verticalRes)>>8))));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->scanRate = %d",
                (((ptr_fdca_tbl->scanRate)<<8)|((ptr_fdca_tbl->scanRate)>>8))));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->scanMode = %d",
                ptr_fdca_tbl->scanMode));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->externalSwitchMode = %d",
                ptr_fdca_tbl->externalSwitchMode));

        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->installationMode = %d", ptr_fdca_tbl->installationMode));

        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->networkConfiguration"));

        for (i = 0; i < BSLCOMM_T0011_NETWORK_CONFIGURATION_BYTES; ++i)
        {
            if((i%16 == 0) && (i != 0))
            {
               printf(" |\n ");
            }
            else if((i%4 == 0) && (i != 0))
            {
               printf("| ");
            }
            printf(" %c", ptr_fdca_tbl->networkConfiguration[i]);
        }

        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011","TableID0011->crc32 = %d %d %d %d",
                ptr_fdca_tbl->crc32[0], ptr_fdca_tbl->crc32[1], ptr_fdca_tbl->crc32[2], ptr_fdca_tbl->crc32[3]));

        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommTableID0011"," -------------MW_BSLCOMM_TABLE.data.TableID0011(END)---- "));

        CMIMemoryRelease(dld_delivery);
        }

    else
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewConfigDoc", "CMIMemoryRequest Failed!!! with status = %d\n",
        status));
    }
#endif
}

static void DebugBslcommDeviceData(void)
{
#ifdef CORE_DLD_DBG
    MW_BSLCOMM_TABLE *ptr_bslcomm_table = NULL;

    ptr_bslcomm_table = malloc(sizeof(MW_BSLCOMM_TABLE));
    if(ptr_bslcomm_table != NULL)
    {
        memcpy(ptr_bslcomm_table, &f_mw_current_bslcomm, sizeof(MW_BSLCOMM_TABLE));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommDeviceData"," ------------------MW_BSLCOMM_TABLE(START)-----------------"));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommDeviceData"," -------------MW_BSLCOMM_TABLE TYPE   = %5d----------- ",
                ptr_bslcomm_table->type));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommDeviceData"," -------------BSLCOMMTableInfo.index  = %5d----------- ",
                ptr_bslcomm_table->info.index));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommDeviceData"," -------------BSLCOMMTableInfo.typeId = %5d----------- ",
                ptr_bslcomm_table->info.typeId));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommDeviceData"," -------------BSLCOMMTableInfo.size   = %5d----------- ",
                ptr_bslcomm_table->info.size));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommDeviceData"," -------------BSLCOMMTableInfo.flags  = %5d----------- ",
                ptr_bslcomm_table->info.flags));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommDeviceData"," -------------MW_BSLCOMM_TABLE.flags  = %5d----------- ",
                ptr_bslcomm_table->flag));
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommDeviceData"," -------------MW_BSLCOMM_TABLE.data(Start)------------ "));

        switch(ptr_bslcomm_table->info.typeId)
        {
            case BSLCOMM_TABLE_TYPE_TABLE_B:
                DebugBslcommTableID000B(ptr_bslcomm_table);
                break;

            case BSLCOMM_TABLE_TYPE_TABLE_11:
                DebugBslcommTableID0011(ptr_bslcomm_table);
                break;
        }

        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DebugBslcommDeviceData"," -------------MW_BSLCOMM_TABLE.data(End)------------ "));
        free(ptr_bslcomm_table);
    }
#endif
}



static BOOLEAN ValidateBSLCOMMCrc32(UBYTE *addr, uint32_t length, uint8_t *bslcmom_crc_array, uint8_t operation)
{
    #define CAL_MCRC(rem, dat) (rem) = ((rem) << 4) ^ mmask_CRC[(((rem) >> 28) ^ ((dat) >> 4)) & 0x0f],\
                                       (rem) = ((rem) << 4) ^ mmask_CRC[(((rem) >> 28) ^ ((dat))) & 0x0f]
    static const uint32_t mmask_CRC[] =
    {
        0x00000000UL,
        0x04c11db7UL,
        0x09823b6eUL,
        0x0d4326d9UL,
        0x130476dcUL,
        0x17c56b6bUL,
        0x1a864db2UL,
        0x1e475005UL,
        0x2608edb8UL,
        0x22c9f00fUL,
        0x2f8ad6d6UL,
        0x2b4bcb61UL,
        0x350c9b64UL,
        0x31cd86d3UL,
        0x3c8ea00aUL,
        0x384fbdbdUL,
    };

    uint32_t offset = 0;
    uint32_t calculated_crc =  0xffffffffUL;
    uint8_t calculated_crc_array[4] = {0};
    BOOLEAN crc_valid = FALSE;

    for (offset = 0; offset < length; offset++)
    {
        CAL_MCRC (calculated_crc, addr[offset]);
    }
    PutUlongIntoFourUbytes(calculated_crc, &(calculated_crc_array[0]), &(calculated_crc_array[1]),
                            &(calculated_crc_array[2]), &(calculated_crc_array[3]));
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "ValidateBSLCOMMCrc32", "ValidateBSLCOMMCrc32(op=%d) : calculated_crc CRC = %x %x %x %x",
            operation, calculated_crc_array[0], calculated_crc_array[1],
            calculated_crc_array[2], calculated_crc_array[3]));
    if(operation == BSLCOMM_CRC_OPERATION_UPDATE)
    {
       memcpy(bslcmom_crc_array, calculated_crc_array, sizeof(calculated_crc_array));
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ValidateBSLCOMMCrc32", "ValidateBSLCOMMCrc32(op=%d) : given_crc CRC = %x %x %x %x",
                operation, bslcmom_crc_array[0], bslcmom_crc_array[1],
                bslcmom_crc_array[2], bslcmom_crc_array[3]));
    }

    if( (calculated_crc_array[0] == bslcmom_crc_array[0])&&
        (calculated_crc_array[1] == bslcmom_crc_array[1])&&
        (calculated_crc_array[2] == bslcmom_crc_array[2])&&
        (calculated_crc_array[3] == bslcmom_crc_array[3])
      )
    {
        crc_valid = TRUE;
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "ValidateBSLCOMMCrc32", "ValidateBSLCOMMCrc32(op=%d) : CRC Valid= %d ",
            operation,crc_valid));
    return (crc_valid);
}



static void BytesToLNB(UBYTE *ptr_fdca, DLD_LNB_CONFIG *dld_lnb, USHORT *bytes_used)
{
#ifndef ENABLE_BSLCOMM_LNB_EX_SUPPORT
    uint32_t    switch_point = 0x0;
    UBYTE       invert = 0;
#endif /* ENABLE_BSLCOMM_LNB_EX_SUPPORT */
    UBYTE       pol_mode = 0;
    USHORT      bytes = *bytes_used;

#ifdef ENABLE_BSLCOMM_LNB_EX_SUPPORT
    /* Since lnb is not part of fdca delivery structure, we update lnb over here */
    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &(dld_lnb->lo1));
    bytes += 2;

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &(dld_lnb->lo2));
    bytes += 2;

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &(dld_lnb->switch_point));
    bytes += 2;

    pol_mode = ptr_fdca[bytes++];
    dld_lnb->polarisation_mode = (POLARISATION_MODES)pol_mode;

    dld_lnb->tone_mode = ptr_fdca[bytes++];

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &(dld_lnb->orbital_position));
    bytes += 2;

    dld_lnb->west_east_flag = ptr_fdca[bytes++];

    dld_lnb->reserved = ptr_fdca[bytes++];
#else
    /* Since lnb is not part of fdca delivery structure, we update lnb over here */
    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &(dld_lnb->lo1));
    bytes += 2;

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &(dld_lnb->lo2));
    bytes += 2;

    GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                           ptr_fdca[bytes+2], ptr_fdca[bytes+3], &switch_point);
    bytes += 4;

    dld_lnb->switch_point = (USHORT)switch_point;

    invert = ptr_fdca[bytes++];
    dld_lnb->invert = (BOOLEAN)invert;

    pol_mode = ptr_fdca[bytes++];
    dld_lnb->polarisation_mode = (POLARISATION_MODES)pol_mode;

    /* 2bytes reserved */
    bytes += 2;
#endif
    *bytes_used = bytes;

}

static void BytesToDeliveryDesc(UBYTE *ptr_fdca, DLD_DELIVERY_DESC *dld_delivery, USHORT *bytes_used)
{
    UBYTE  modulation_system = 0;
    UBYTE  modulation_type = 0;
    UBYTE  roll_off = 0;
    USHORT  i = 0;
    USHORT bytes = *bytes_used;

    if (dld_delivery->tag == FD_DELIVERY_TAG_SATELLITE)
    {
        GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                               ptr_fdca[bytes+2], ptr_fdca[bytes+3],
                               &(dld_delivery->network.satellite.frequency));
        bytes += 4;

        GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                               &(dld_delivery->network.satellite.orbital_position));
        bytes += 2;

        dld_delivery->network.satellite.west_east_flag = ptr_fdca[bytes++];

        GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                               ptr_fdca[bytes+2], ptr_fdca[bytes+3],
                               &(dld_delivery->network.satellite.symbol_rate));
        bytes += 4;

        modulation_system = ptr_fdca[bytes++];
        modulation_type = ptr_fdca[bytes++];
        roll_off = ptr_fdca[bytes++];

        /* |     0      1     |         2           |  3    4  |  5    6  7 | */
        /* | modulation_type| modulation_system| roll_off | others     | */
        /* Modulation system */
        dld_delivery->network.satellite.modulation = ((modulation_type & 0x03) |
                                                     ((modulation_system & 0x20) << 2)|
                                                     ((roll_off & 0x18) << 3));
        dld_delivery->network.satellite.FEC_inner = ptr_fdca[bytes++];
        dld_delivery->network.satellite.polarisation = ptr_fdca[bytes++];
    }
    else if (dld_delivery->tag == FD_DELIVERY_TAG_IPTV)
    {
        if (ptr_fdca[bytes] == FD_IP_NETWORK_DELIVERY_TYPE_MULTICAST)
        {
            dld_delivery->network.ip.ip_nw_delivery_type = FD_IP_NETWORK_DELIVERY_TYPE_MULTICAST;
            /* Skip IP Network Delivery Type */
            ++bytes;

            /* Read delivery network field for IP mulitcast download*/
            dld_delivery->network.ip.multicast_delivery.ip_address_type = ptr_fdca[bytes++];

            if(dld_delivery->network.ip.multicast_delivery.ip_address_type == 0)
            {
                /* Skip 12 bytes for compatibilty with IPv6 */
                bytes += IPV4_PADDING_BYTES;

                /* Copy the Multicast IPv4 address */
                for(i = 0; i < IPV4_ADDR_LENGTH; i++)
                {
                    dld_delivery->network.ip.multicast_delivery.multicast_group_address.ip_v4_address[i] = ptr_fdca[bytes++];
                }

                /* Skip 12 bytes for compatibilty with IPv6 */
                bytes += IPV4_PADDING_BYTES;

                /* Copy the Source IPv4 address */
                for(i = 0; i < IPV4_ADDR_LENGTH; i++)
                {
                    dld_delivery->network.ip.multicast_delivery.source_ip_address.ip_v4_address[i] = ptr_fdca[bytes++];
                }
            }
            else
            {
                /* Copy the Multicast IPv6 address */
                for(i = 0; i < IPV6_ADDR_LENGTH; i++)
                {
                    dld_delivery->network.ip.multicast_delivery.multicast_group_address.ip_v6_address[i] = ptr_fdca[bytes++];
                }

                /* Copy the Source IPv6 address */
                for(i = 0; i < IPV6_ADDR_LENGTH; i++)
                {
                    dld_delivery->network.ip.multicast_delivery.source_ip_address.ip_v6_address[i] = ptr_fdca[bytes++];
                }
            }

            GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &dld_delivery->network.ip.multicast_delivery.port_no);
            bytes += 2;

            /* Timeout */
            dld_delivery->network.ip.multicast_delivery.download_time_out = ptr_fdca[bytes++];
        }
        else if(ptr_fdca[bytes] == FD_IP_NETWORK_DELIVERY_TYPE_UNICAST)
        {
            dld_delivery->network.ip.ip_nw_delivery_type = FD_IP_NETWORK_DELIVERY_TYPE_UNICAST;
            /* Skip IP Network Delivery Type */
            ++bytes;

            /* Copy the unicast HTTP/S URL information */
            for(i = 0; i < DLD_UNICAST_URL_LENGTH; i++)
            {
                dld_delivery->network.ip.unicast_delivery.unicast_dld_url[i] = ptr_fdca[bytes++];
            }
            /* Copy the unicast URL certificate/option in future use.*/
            for(i = 0; i < DLD_UNICAST_URL_OPTION_LENGTH; i++)
            {
                dld_delivery->network.ip.unicast_delivery.unicast_dld_url_option[i]= ptr_fdca[bytes++];
            }
        }
     }

    *bytes_used = bytes;
}

static void LNBToBytes(DLD_LNB_CONFIG *dld_lnb, UBYTE *ptr_fdca, USHORT *bytes_used)
{
    uint32_t switch_point = dld_lnb->switch_point;
    USHORT bytes = *bytes_used;

#ifdef ENABLE_BSLCOMM_LNB_EX_SUPPORT
    /* Since lnb is not part of fdca delivery structure, we update lnb over here */
    PutUshortIntoTwoUbytes(dld_lnb->lo1, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    PutUshortIntoTwoUbytes(dld_lnb->lo2, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    PutUshortIntoTwoUbytes(dld_lnb->switch_point, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    ptr_fdca[bytes++] = (UBYTE)dld_lnb->polarisation_mode;
    ptr_fdca[bytes++] = (UBYTE)dld_lnb->tone_mode;

    PutUshortIntoTwoUbytes(dld_lnb->orbital_position, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    ptr_fdca[bytes++] = (UBYTE)dld_lnb->west_east_flag;
    ptr_fdca[bytes++] = (UBYTE)dld_lnb->reserved;
#else
    /* Since lnb is not part of fdca delivery structure, we update lnb over here */
    PutUshortIntoTwoUbytes(dld_lnb->lo1, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    PutUshortIntoTwoUbytes(dld_lnb->lo2, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    PutUlongIntoFourUbytes(switch_point, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]),
                           &(ptr_fdca[bytes+2]), &(ptr_fdca[bytes+3]));
    bytes += 4;

    ptr_fdca[bytes++] = (UBYTE)dld_lnb->invert;
    ptr_fdca[bytes++] = (UBYTE)dld_lnb->polarisation_mode;

    /* 2bytes reserved */
    bytes += 2;
#endif
    *bytes_used = bytes;
}

static void DeliveryDescToBytes(DLD_DELIVERY_DESC *dld_delivery, UBYTE *ptr_fdca, USHORT *bytes_used)
{
    UBYTE roll_off_factor;
    USHORT bytes = *bytes_used;

    if (dld_delivery->tag == FD_DELIVERY_TAG_SATELLITE)
    {
        PutUlongIntoFourUbytes(dld_delivery->network.satellite.frequency,
                               &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]),
                               &(ptr_fdca[bytes+2]), &(ptr_fdca[bytes+3]));
        bytes += 4;

        PutUshortIntoTwoUbytes(dld_delivery->network.satellite.orbital_position,
                               &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
        bytes += 2;

        ptr_fdca[bytes++] = dld_delivery->network.satellite.west_east_flag;

        PutUlongIntoFourUbytes(dld_delivery->network.satellite.symbol_rate,
                               &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]),
                               &(ptr_fdca[bytes+2]), &(ptr_fdca[bytes+3]));
        bytes += 4;

        /* |     0    1     |        2         |  3    4  |  5  6  7 | */
        /* | modulation_type| modulation_system| roll_off | others   | */
        /* Modulation system is DVB-S */
        ptr_fdca[bytes++] = GET_MODULATION_SYSTEM(dld_delivery->network.satellite.modulation);

        /*  Modulation system*/
        if(GET_MODULATION_SYSTEM(dld_delivery->network.satellite.modulation) == DVB_SYSTEM_DVB_S2)
        {
            /* Get Modualtion Type*/
            switch(GET_MODULATION_TYPE(dld_delivery->network.satellite.modulation))
            {
                case DVB_MODULATION_QPSK:
                    ptr_fdca[bytes] = FD_QPSK;
                    break;

                /* Modulation BPSK for DVB-S and 8PSK for DVB-S2 */
                case DVB_MODULATION_BPSK:
                    ptr_fdca[bytes] = FD_SAT_8PSK;
                    break;
            }
            bytes++;
        }
        else
        {
            ptr_fdca[bytes++] = GET_MODULATION_TYPE(dld_delivery->network.satellite.modulation);
        }

        /* Get Roll-off factor */
        roll_off_factor = (UBYTE)GET_ROLL_OFF_FACTOR(dld_delivery->network.satellite.modulation);

        if(roll_off_factor == ROLL_OFF_AUTO)
        {
            ptr_fdca[bytes++] = DEFAULT_FDCA_BYTE;
        }
        else
        {
            ptr_fdca[bytes++] = roll_off_factor;
        }

        ptr_fdca[bytes++] = dld_delivery->network.satellite.FEC_inner;
        ptr_fdca[bytes++] = dld_delivery->network.satellite.polarisation;
    }
    else if (dld_delivery->tag == FD_DELIVERY_TAG_IPTV)
    {
        if (dld_delivery->network.ip.ip_nw_delivery_type == FD_IP_NETWORK_DELIVERY_TYPE_MULTICAST)
        {
            /* Copy the IP Network Delivery Type */
            ptr_fdca[bytes++] = FD_IP_NETWORK_DELIVERY_TYPE_MULTICAST;

            /* Copy the Multicast delivery IP address type */
            ptr_fdca[bytes++] = dld_delivery->network.ip.multicast_delivery.ip_address_type;

            if(dld_delivery->network.ip.multicast_delivery.ip_address_type == 0)
            {
                /* Skip 12 bytes for compatibilty with IPv6 */
                memset(&ptr_fdca[bytes], 0, IPV4_PADDING_BYTES);
                bytes += IPV4_PADDING_BYTES;

                /* Copy the Multicast IPv4 address */
                memcpy(&ptr_fdca[bytes], &(dld_delivery->network.ip.multicast_delivery.multicast_group_address.ip_v4_address[0]), IPV4_ADDR_LENGTH);
                bytes += IPV4_ADDR_LENGTH;

                /* Skip 12 bytes for compatibilty with IPv6 */
                memset(&ptr_fdca[bytes], 0, IPV4_PADDING_BYTES);
                bytes += IPV4_PADDING_BYTES;

                /* Copy the Source IPv4 address */
                memcpy(&ptr_fdca[bytes], &(dld_delivery->network.ip.multicast_delivery.source_ip_address.ip_v4_address[0]), IPV4_ADDR_LENGTH);
                bytes += IPV4_ADDR_LENGTH;
            }
            else
            {
                /* Copy the Multicast IPv6 address */
                memcpy(&ptr_fdca[bytes], &(dld_delivery->network.ip.multicast_delivery.multicast_group_address.ip_v6_address[0]), IPV6_ADDR_LENGTH);
                bytes += IPV6_ADDR_LENGTH;

                /* Copy the Source IPv6 address */
                memcpy(&ptr_fdca[bytes], &(dld_delivery->network.ip.multicast_delivery.source_ip_address.ip_v6_address[0]), IPV6_ADDR_LENGTH);
                bytes += IPV6_ADDR_LENGTH;
            }

            PutUshortIntoTwoUbytes(dld_delivery->network.ip.multicast_delivery.port_no,
                                   &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
            bytes += 2;

            /* Timeout */
            ptr_fdca[bytes++] = dld_delivery->network.ip.multicast_delivery.download_time_out;
        }
        else
        {
            ptr_fdca[bytes++] = FD_IP_NETWORK_DELIVERY_TYPE_UNICAST;
            /* Copy the unicast HTTP/S URL information */
            memcpy(&ptr_fdca[bytes],&(dld_delivery->network.ip.unicast_delivery.unicast_dld_url [0]), DLD_UNICAST_URL_LENGTH);
            bytes += DLD_UNICAST_URL_LENGTH;

            /* Copy the unicast URL certificate/option in future use.*/
            memcpy(&ptr_fdca[bytes],&(dld_delivery->network.ip.unicast_delivery.unicast_dld_url_option [0]), DLD_UNICAST_URL_OPTION_LENGTH);
            bytes += DLD_UNICAST_URL_OPTION_LENGTH;
        }
    }
    *bytes_used = bytes;
}


static STATUS TableID000BBytesToFdca(TableID000B *ptr_fdca_tbl, DLD_FDCA *dld_fdca)
{
    STATUS      status = OK;
    USHORT      bytes = 0;
    UBYTE       i= 0;
    UBYTE       *ptr_fdca = ptr_fdca_tbl->fdcaData;

    dld_fdca->version_number = ptr_fdca[bytes++];
    dld_fdca->activation_byte_loader1 = ptr_fdca[bytes++];
    dld_fdca->activation_byte_loader2 = ptr_fdca[bytes++];
    dld_fdca->generic_configuration_byte = ptr_fdca[bytes++];

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                           &(dld_fdca->region_id));
    bytes += 2;

    dld_fdca->sys_op_mode = ptr_fdca[bytes++];

    dld_fdca->reserved1 = ptr_fdca[bytes++]; /* Reserved */

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                          &(dld_fdca->sw_upgrade_version_loader1));
    bytes += 2;

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                           &(dld_fdca->sw_upgrade_version_loader2));
    bytes += 2;

    BytesToLNB(ptr_fdca, &dld_fdca->lnb, &bytes);

    dld_fdca->delivery.tag = ptr_fdca[bytes++];

    if (dld_fdca->delivery.tag != FD_DELIVERY_TAG_IPTV)
    {
        dld_fdca->delivery.tag = FD_DELIVERY_TAG_SATELLITE;
    }

    BytesToDeliveryDesc(ptr_fdca, &dld_fdca->delivery, &bytes);
    /* Reserved; Not used as of now */
    bytes += 3;

    /* 84 bytes of tuning extension  */
    for (i = 0; i < FDCA_NDS_TUNING_EXT_LENGTH; ++i)
    {
        dld_fdca->tuning_ext[i] = ptr_fdca[bytes++];
    }

    dld_fdca->video_std = ptr_fdca[bytes++];
    dld_fdca->channel_mode = (CHANNEL_MODE)ptr_fdca[bytes++];
    dld_fdca->channel_number = ptr_fdca[bytes++];
    dld_fdca->av_port = ptr_fdca[bytes++];

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &(dld_fdca->horz_resolution));
    bytes += 2;

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &(dld_fdca->vert_resolution));
    bytes += 2;

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &(dld_fdca->scan_rate));
    bytes += 2;

    dld_fdca->scan_mode = ptr_fdca[bytes++];
    dld_fdca->diseqc_mode = ptr_fdca[bytes++];

    /* Update DiSEqC bytes */
    for (i = 0; i < DISEQC_SIZE; ++i)
    {
        dld_fdca->diseqc_str[i] = ptr_fdca[bytes++];
    }

    /*
    ** Reserve bytes
    ** This required has the value stored in this bytes are used by bootloader
    ** so it must not be lost during the read/write operation from middleware
    ** side. Ref CQ155141.
    */
    for (i = 0; i < FDCA_NDS_RESERVED2_SIZE; ++i)
    {
        dld_fdca->reserved2[i] = ptr_fdca[bytes++];
    }

    dld_fdca->activation_byte_loader3 = ptr_fdca[bytes++];
    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                           &(dld_fdca->sw_upgrade_version_loader3));
    bytes += 2;

    dld_fdca->activation_byte_loader4 = ptr_fdca[bytes++];
    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                           &(dld_fdca->sw_upgrade_version_loader4));
    bytes += 2;

    dld_fdca->activation_byte_loader5 = ptr_fdca[bytes++];
    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                           &(dld_fdca->sw_upgrade_version_loader5));
    bytes += 2;

    dld_fdca->activation_byte_loader6 = ptr_fdca[bytes++];
    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                           &(dld_fdca->sw_upgrade_version_loader6));
    bytes += 2;

    for (i = 0; i < FDCA_DOWNLOAD_STATUS_SIZE; ++i)
    {
        dld_fdca->download_status[i] = ptr_fdca[bytes++];
    }

    dld_fdca->installation_mode = ptr_fdca[bytes++];

    for (i = 0; i < FDCA_NDS_RESERVED3_SIZE; ++i)
    {
        dld_fdca->reserved3[i] = ptr_fdca[bytes++];
    }

    /* This needs to be handled when we take care of extension tag implementation in BSLCOMM FDCA */
    /* GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
    ptr_fdca[bytes+2], ptr_fdca[bytes+3], &dld_fdca->next_extension_offset);
    bytes += 4;
    */

    /* Once above commented code is enabled, this has to be removed. Temporary fix */
    dld_fdca->next_extension_offset = 0xFFFFFFFF;
    bytes += 4;

    GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                           ptr_fdca[bytes+2], ptr_fdca[bytes+3], &(dld_fdca->crc));
    bytes += 4;

    return status;

}

static STATUS TableID0011BytesToFdca(TableID0011 *ptr_fdca_tbl, DLD_FDCA *dld_fdca)
{
    STATUS      status = OK;
    USHORT      bytes = 0;
    UBYTE       i= 0;

    dld_fdca->version_number = ptr_fdca_tbl->versionNumber;
    dld_fdca->activation_byte_loader1 = ptr_fdca_tbl->activationBytePrimaryMRS;
    dld_fdca->activation_byte_loader2 = ptr_fdca_tbl->activationByte2ndLdr;
    dld_fdca->activation_byte_loader3 = ptr_fdca_tbl->activationByte2ndLdrConfigurator;
    dld_fdca->activation_byte_loader4 = ptr_fdca_tbl->activationByte3rdLdr;
    dld_fdca->generic_configuration_byte = ptr_fdca_tbl->genericConfigurationByte;

    /* Loader Stores this data in Big Endian format whereas our platform is Little Endian*/
    GetUshortFromTwoUbytes((ptr_fdca_tbl->regionID)&0xFF, ((ptr_fdca_tbl->regionID)>>8),
                           &(dld_fdca->region_id));

    dld_fdca->sys_op_mode = ptr_fdca_tbl->systemOpMode;

    /* Loader Stores this data in Big Endian format whereas our platform is Little Endian*/
    GetUshortFromTwoUbytes((ptr_fdca_tbl->softwareUpgradePrimaryMRSVersion)&0xFF,
                           ((ptr_fdca_tbl->softwareUpgradePrimaryMRSVersion)>>8),
                           &(dld_fdca->sw_upgrade_version_loader1));

    /* Loader Stores this data in Big Endian format whereas our platform is Little Endian*/
    GetUshortFromTwoUbytes((ptr_fdca_tbl->softwareUpgradeVer2ndLdr)&0xFF,
                           ((ptr_fdca_tbl->softwareUpgradeVer2ndLdr)>>8),
                           &(dld_fdca->sw_upgrade_version_loader2));

    GetUshortFromTwoUbytes((ptr_fdca_tbl->softwareUpgradeVer2ndLdrConfigurator)&0xFF,
                           ((ptr_fdca_tbl->softwareUpgradeVer2ndLdrConfigurator)>>8),
                           &(dld_fdca->sw_upgrade_version_loader3));

    GetUshortFromTwoUbytes((ptr_fdca_tbl->softwareUpgradeVer3rdLdr)&0xFF,
                           ((ptr_fdca_tbl->softwareUpgradeVer3rdLdr)>>8),
                           &(dld_fdca->sw_upgrade_version_loader4));


    bytes = 0;
    BytesToLNB(ptr_fdca_tbl->LNB, &dld_fdca->lnb, &bytes);

    dld_fdca->delivery.tag = ptr_fdca_tbl->downloadConfiguration[0];
    bytes = 0;
    BytesToDeliveryDesc(&(ptr_fdca_tbl->downloadConfiguration[1]),
                        &(dld_fdca->delivery), &bytes);

    dld_fdca->video_std = ptr_fdca_tbl->videoStandard;
    dld_fdca->channel_mode = (CHANNEL_MODE)ptr_fdca_tbl->channelMode;
    dld_fdca->channel_number = ptr_fdca_tbl->channelNumber;
    dld_fdca->av_port = ptr_fdca_tbl->AVport;

    /* Loader Stores this data in Big Endian format whereas our platform is Little Endian*/
    GetUshortFromTwoUbytes((ptr_fdca_tbl->horizontalRes)&0xFF,
                           ((ptr_fdca_tbl->horizontalRes)>>8), &(dld_fdca->horz_resolution));

    /* Loader Stores this data in Big Endian format whereas our platform is Little Endian*/
    GetUshortFromTwoUbytes((ptr_fdca_tbl->verticalRes)&0xFF,
                           ((ptr_fdca_tbl->verticalRes)>>8), &(dld_fdca->vert_resolution));

    /* Loader Stores this data in Big Endian format whereas our platform is Little Endian*/
    GetUshortFromTwoUbytes((ptr_fdca_tbl->scanRate)&0xFF,
                           ((ptr_fdca_tbl->scanRate)>>8), &(dld_fdca->scan_rate));

    dld_fdca->scan_mode = ptr_fdca_tbl->scanMode;
    dld_fdca->diseqc_mode = ptr_fdca_tbl->externalSwitchMode;

    /* Update DiSEqC bytes */
    for (i = 0; i < DISEQC_SIZE; ++i)
    {
        dld_fdca->diseqc_str[i] = ptr_fdca_tbl->externalSwitchCmdStr[i];
    }

    dld_fdca->installation_mode = ptr_fdca_tbl->installationMode;

    for (i=0; i<NETWORK_CONFIGURATION_SIZE; ++i)
    {
        dld_fdca->network_configuration[i] = ptr_fdca_tbl->networkConfiguration[i];
    }

    return status;

}

static STATUS FdcaBytesToTableID000B(DLD_FDCA *dld_fdca, TableID000B *ptr_fdca_tbl)
{
    STATUS      status = OK;
    uint32_t    crc = 0;
    USHORT      bytes = 0;
    UBYTE       i = 0;
    UBYTE       *ptr_fdca = ptr_fdca_tbl->fdcaData;

    ptr_fdca[bytes++] = dld_fdca->version_number;
    ptr_fdca[bytes++] = dld_fdca->activation_byte_loader1;
    ptr_fdca[bytes++] = dld_fdca->activation_byte_loader2;

    ptr_fdca[bytes++] = dld_fdca->generic_configuration_byte;

    PutUshortIntoTwoUbytes(dld_fdca->region_id, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    ptr_fdca[bytes++] = (UBYTE)dld_fdca->sys_op_mode;

    ptr_fdca[bytes++] = dld_fdca->reserved1; /* Reserved */

    PutUshortIntoTwoUbytes(dld_fdca->sw_upgrade_version_loader1, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    PutUshortIntoTwoUbytes(dld_fdca->sw_upgrade_version_loader2, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    LNBToBytes(&dld_fdca->lnb, ptr_fdca, &bytes);

    if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_IPTV)
    {
        ptr_fdca[bytes++] = FD_DELIVERY_TAG_IPTV;
    }
    else
    {
        /* Always SATELLITE */
        ptr_fdca[bytes++] = FD_DELIVERY_TAG_SATELLITE_EX; /* SAT_EX */
    }

    DeliveryDescToBytes(&dld_fdca->delivery, ptr_fdca, &bytes);
    /* Reserved; Not used as of now */
    bytes += 3;

    /* 84 bytes of tuning extension */
    for (i = 0; i < FDCA_NDS_TUNING_EXT_LENGTH; ++i)
    {
        ptr_fdca[bytes++] = dld_fdca->tuning_ext[i];
    }

    ptr_fdca[bytes++] = dld_fdca->video_std;
    ptr_fdca[bytes++] = (UBYTE)dld_fdca->channel_mode;
    ptr_fdca[bytes++] = dld_fdca->channel_number;
    ptr_fdca[bytes++] = dld_fdca->av_port;

    PutUshortIntoTwoUbytes(dld_fdca->horz_resolution, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    PutUshortIntoTwoUbytes(dld_fdca->vert_resolution, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    PutUshortIntoTwoUbytes(dld_fdca->scan_rate, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    ptr_fdca[bytes++] = (UBYTE)dld_fdca->scan_mode;
    ptr_fdca[bytes++] = (UBYTE)dld_fdca->diseqc_mode;

    /* Update DiSEqC bytes */
    for (i = 0; i < DISEQC_SIZE; ++i)
    {
        ptr_fdca[bytes++] = dld_fdca->diseqc_str[i];
    }

    /*
    ** Reserve bytes
    ** This required has the value stored in this bytes are used by bootloader
    ** so it must not be lost during the read/write operation from middleware
    ** side. Ref CQ155141.
    */
    for (i = 0; i < FDCA_NDS_RESERVED2_SIZE; ++i)
    {
        ptr_fdca[bytes++] = dld_fdca->reserved2[i];
    }

    ptr_fdca[bytes++] = dld_fdca->activation_byte_loader3;
    PutUshortIntoTwoUbytes(dld_fdca->sw_upgrade_version_loader3, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    ptr_fdca[bytes++] = dld_fdca->activation_byte_loader4;
    PutUshortIntoTwoUbytes(dld_fdca->sw_upgrade_version_loader4, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    ptr_fdca[bytes++] = dld_fdca->activation_byte_loader5;
    PutUshortIntoTwoUbytes(dld_fdca->sw_upgrade_version_loader5, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    ptr_fdca[bytes++] = dld_fdca->activation_byte_loader6;
    PutUshortIntoTwoUbytes(dld_fdca->sw_upgrade_version_loader6, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]));
    bytes += 2;

    for (i = 0; i < FDCA_DOWNLOAD_STATUS_SIZE; ++i)
    {
        ptr_fdca[bytes++] = dld_fdca->download_status[i];
    }

    ptr_fdca[bytes++] = (UBYTE)dld_fdca->installation_mode;

    for (i = 0; i < FDCA_NDS_RESERVED3_SIZE; ++i)
    {
        ptr_fdca[bytes++] = dld_fdca->reserved3[i];
    }

    PutUlongIntoFourUbytes(dld_fdca->next_extension_offset, &(ptr_fdca[bytes]), &(ptr_fdca[bytes+1]),
                           &(ptr_fdca[bytes+2]), &(ptr_fdca[bytes+3]));

    bytes += 4;

    ValidateBSLCOMMCrc32((UBYTE*)&(ptr_fdca[0]), (uint32_t)(NVM_FDCA_LENGTH-4),
                         &(ptr_fdca[bytes]), BSLCOMM_CRC_OPERATION_UPDATE);
    dld_fdca->crc = crc;

    bytes += 4;

    return status;

}

static STATUS FdcaBytesToTableID0011(DLD_FDCA *dld_fdca, TableID0011 *ptr_fdca_tbl)
{
    STATUS      status = OK;
    uint32_t    crc = 0;
    USHORT bytes = 0;
    UBYTE       i = 0;

    ptr_fdca_tbl->versionNumber = dld_fdca->version_number;

    ptr_fdca_tbl->activationByte = ptr_fdca_tbl->activationByte;

    ptr_fdca_tbl->activationByte2ndLdr = dld_fdca->activation_byte_loader2;

    ptr_fdca_tbl->activationByte2ndLdrConfigurator = dld_fdca->activation_byte_loader3;
    ptr_fdca_tbl->activationByte3rdLdr = dld_fdca->activation_byte_loader4;

    ptr_fdca_tbl->activationBytePrimaryMRS = dld_fdca->activation_byte_loader1;
    ptr_fdca_tbl->activationByteSecondaryMRS = ptr_fdca_tbl->activationByteSecondaryMRS;

    PutUshortIntoTwoUbytes(dld_fdca->sw_upgrade_version_loader2,
                           ((uint8_t *)&(ptr_fdca_tbl->softwareUpgradeVer2ndLdr)),
                           ((uint8_t *)&(ptr_fdca_tbl->softwareUpgradeVer2ndLdr))+1);

    PutUshortIntoTwoUbytes(dld_fdca->sw_upgrade_version_loader4,
                           ((uint8_t *)&(ptr_fdca_tbl->softwareUpgradeVer3rdLdr)),
                           ((uint8_t *)&(ptr_fdca_tbl->softwareUpgradeVer3rdLdr))+1);

    PutUshortIntoTwoUbytes(dld_fdca->sw_upgrade_version_loader1,
                           ((uint8_t *)&(ptr_fdca_tbl->softwareUpgradePrimaryMRSVersion)),
                           ((uint8_t *)&(ptr_fdca_tbl->softwareUpgradePrimaryMRSVersion))+1);

    PutUshortIntoTwoUbytes(dld_fdca->sw_upgrade_version_loader3,
                           ((uint8_t *)&(ptr_fdca_tbl->softwareUpgradeVer2ndLdrConfigurator)),
                           ((uint8_t *)&(ptr_fdca_tbl->softwareUpgradeVer2ndLdrConfigurator))+1);

    ptr_fdca_tbl->softwareUpgradeSecondaryMRSVersion = ptr_fdca_tbl->softwareUpgradeSecondaryMRSVersion;

    ptr_fdca_tbl->genericConfigurationByte = dld_fdca->generic_configuration_byte;

    PutUshortIntoTwoUbytes(dld_fdca->region_id,
                           ((uint8_t *)&(ptr_fdca_tbl->regionID)),
                           ((uint8_t *)&(ptr_fdca_tbl->regionID))+1);

    ptr_fdca_tbl->systemOpMode = dld_fdca->sys_op_mode;

    bytes = 0;
    LNBToBytes(&dld_fdca->lnb, ptr_fdca_tbl->LNB, &bytes);

    bytes = 0;
    ptr_fdca_tbl->downloadConfiguration[0] = dld_fdca->delivery.tag;
    bytes++;
    DeliveryDescToBytes(&dld_fdca->delivery, ptr_fdca_tbl->downloadConfiguration, &bytes);

    if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_SATELLITE)
    {
        /* Reserved; Not used as of now */
        bytes += 4079;
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_IPTV)
    {
        if (dld_fdca->delivery.network.ip.ip_nw_delivery_type == FD_IP_NETWORK_DELIVERY_TYPE_MULTICAST)
        {
            /* Reserved; Not used as of now */
            bytes += 4058;
        }
    }

    ptr_fdca_tbl->videoStandard = dld_fdca->video_std;
    ptr_fdca_tbl->channelMode = dld_fdca->channel_mode;
    ptr_fdca_tbl->channelNumber = dld_fdca->channel_number;
    ptr_fdca_tbl->AVport = dld_fdca->av_port;

    PutUshortIntoTwoUbytes(dld_fdca->horz_resolution,
                           ((uint8_t *)&(ptr_fdca_tbl->horizontalRes)),
                           ((uint8_t *)&(ptr_fdca_tbl->horizontalRes))+1);
    PutUshortIntoTwoUbytes(dld_fdca->vert_resolution,
                           ((uint8_t *)&(ptr_fdca_tbl->verticalRes)),
                           ((uint8_t *)&(ptr_fdca_tbl->verticalRes))+1);

    PutUshortIntoTwoUbytes(dld_fdca->scan_rate,
                           ((uint8_t *)&(ptr_fdca_tbl->scanRate)),
                           ((uint8_t *)&(ptr_fdca_tbl->scanRate))+1);

    ptr_fdca_tbl->scanMode = dld_fdca->scan_mode;
    ptr_fdca_tbl->externalSwitchMode = dld_fdca->diseqc_mode;

    /* Update DiSEqC bytes */
    for (i = 0; i < DISEQC_SIZE; ++i)
    {
        ptr_fdca_tbl->externalSwitchCmdStr[i] = dld_fdca->diseqc_str[i];
    }

    ptr_fdca_tbl->installationMode = (UBYTE)dld_fdca->installation_mode;
    for (i=0; i<NETWORK_CONFIGURATION_SIZE; ++i)
    {
        ptr_fdca_tbl->networkConfiguration[i] = dld_fdca->network_configuration[i];
    }

    ValidateBSLCOMMCrc32((UBYTE*)ptr_fdca_tbl, sizeof(TableID0011)-4, ptr_fdca_tbl->crc32, BSLCOMM_CRC_OPERATION_UPDATE);
    dld_fdca->crc = crc;

    return status;

}

static STATUS WriteDeviceFDCA(DLD_FDCA *fdca)
{
    STATUS status = ERROR;
    USHORT bytes = 0;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"WriteDeviceFDCA","Entry"));
    /* Check if FDCA is modified */
    if (memcmp(&f_current_fdca, fdca, sizeof(DLD_FDCA)) != 0 )
    {
        switch(f_mw_current_bslcomm.type)
        {
            case BSLCOMM_TABLE_TYPE_TABLE_B:
                FdcaBytesToTableID000B(fdca, &(f_mw_current_bslcomm.data.table_000B));
                break;

            case BSLCOMM_TABLE_TYPE_TABLE_11:
                FdcaBytesToTableID0011(fdca, &(f_mw_current_bslcomm.data.table_0011));
                break;
        }

        status = HDISHIM_BslcommTableWrite(f_mw_current_bslcomm.type, (UBYTE *)&(f_mw_current_bslcomm.data),
                                           f_mw_current_bslcomm.info.size);
        if(status == OK)
        {
            ReadDeviceFDCA(fdca);
        }
    }
    else
    {
        /* Return status OK has there is no change in FDCA structure */
        status= OK;
    }
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"WriteDeviceFDCA","Exit"));
    return (status);

}

static STATUS ReadDeviceFDCA(DLD_FDCA *fdca)
{
    STATUS   status = OK;
    BOOLEAN  crc_valid = FALSE;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadDeviceFDCA","Entry"));
    memset(&(f_mw_current_bslcomm.data), 0, sizeof(f_mw_current_bslcomm.data));

    /* Read from BSLCOMM device */
    status = HDISHIM_BslcommTableRead(f_mw_current_bslcomm.type, &(f_mw_current_bslcomm.data), f_mw_current_bslcomm.info.size);
    if (OK == status)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ReadDeviceFDCA","HDISHIM_BlscommTableRead call is success"));
        switch(f_mw_current_bslcomm.type)
        {
            case BSLCOMM_TABLE_TYPE_TABLE_B:
                crc_valid = ValidateBSLCOMMCrc32(&(f_mw_current_bslcomm.data), NVM_FDCA_LENGTH-4,
                                                 &(f_mw_current_bslcomm.data.table_000B.fdcaData[NVM_FDCA_LENGTH-4]),
                                                 BSLCOMM_CRC_OPERATION_VALIDATE);
                break;

            case BSLCOMM_TABLE_TYPE_TABLE_11:
                crc_valid = ValidateBSLCOMMCrc32(&(f_mw_current_bslcomm.data), f_mw_current_bslcomm.info.size-4,
                                                 f_mw_current_bslcomm.data.table_0011.crc32,
                                                 BSLCOMM_CRC_OPERATION_VALIDATE);
                DebugBslcommTableID0011(&f_mw_current_bslcomm);
                break;
        }

        if(crc_valid == FALSE)
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ReadDeviceFDCA","CRC is invalid. Reset FDCA in BSLCOMM to default values"));
            /* If CRC is invalid, Reset FDCA in BSLCOMM to default values */
            status = HDISHIM_BslcommReset();

            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ReadDeviceFDCA"," HDISHIM_BslcommReset status = 0x%x ", status));

            /* Read from  BSLCOMM device */
            status = HDISHIM_BslcommTableRead(f_mw_current_bslcomm.type, &(f_mw_current_bslcomm.data), f_mw_current_bslcomm.info.size);
            if (OK == status)
            {
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "ReadDeviceFDCA","second HDISHIM_BlscommTableRead call is success"));
                switch(f_mw_current_bslcomm.type)
                {
                    case BSLCOMM_TABLE_TYPE_TABLE_B:
                        crc_valid = ValidateBSLCOMMCrc32(&(f_mw_current_bslcomm.data), NVM_FDCA_LENGTH-4,
                                                         &(f_mw_current_bslcomm.data.table_000B.fdcaData[NVM_FDCA_LENGTH-4]),
                                                         BSLCOMM_CRC_OPERATION_VALIDATE);
                        DebugBslcommTableID000B(&f_mw_current_bslcomm);
                        break;

                    case BSLCOMM_TABLE_TYPE_TABLE_11:
                        crc_valid = ValidateBSLCOMMCrc32(&(f_mw_current_bslcomm.data), f_mw_current_bslcomm.info.size-4,
                                                         f_mw_current_bslcomm.data.table_0011.crc32,
                                                         BSLCOMM_CRC_OPERATION_VALIDATE);
                        DebugBslcommTableID0011(&f_mw_current_bslcomm);
                        break;
                }

                if(crc_valid == FALSE)
                {
                    /* If CRC is invalid even after reset, this error cannot be corrected */
                    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "ReadDeviceFDCA","CRC is invalid even after reset, this error cannot be corrected"));
                    status = ERROR;
                }
            }
        }
    }
    if(status == OK)
    {
        switch(f_mw_current_bslcomm.type)
        {
            case BSLCOMM_TABLE_TYPE_TABLE_B:
                status = TableID000BBytesToFdca(&(f_mw_current_bslcomm.data.table_000B), &f_current_fdca);
                DebugBslcommTableID000B(&f_mw_current_bslcomm);
                break;

            case BSLCOMM_TABLE_TYPE_TABLE_11:
                status = TableID0011BytesToFdca(&(f_mw_current_bslcomm.data.table_0011), &f_current_fdca);
                DebugBslcommTableID0011(&f_mw_current_bslcomm);
                break;
        }
        memcpy(fdca, &f_current_fdca, sizeof(DLD_FDCA));
    }

    DebugBslcommMiddlewareFDCA(fdca);
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadDeviceFDCA","Exit"));

    return (status);

}
/***************************************************************************
Function Name  : DebugFdca
Description    : Debug FDCA y
Pre            : Paramter must not be NULL pointer.
Post           :
Parameters     :
Returns        :
OK - For no errors.
Error Code - As returned from HDI or Core call.
****************************************************************************/
STATUS DebugFdca()
{
    return OK;
}

/***************************************************************************
Function Name  : WriteFdca
Description    : Saves FDCA to NV memory
Pre            : Paramter must not be NULL pointer.
Post           :
Parameters     :
(IN) : *fdca - Pointer to FDCA structure which needs to be saved to NV memory.
Global Effects :
Returns        :
OK - For no errors.
Error Code - As returned from HDI or Core call.
****************************************************************************/
STATUS WriteFdca(DLD_FDCA *fdca)
{
    STATUS status = ERROR;
    UBYTE err;
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"WriteFdca","Entry"));

    OSSemPend(bslcomm_sync_sem, 0, &err);
    if(f_mw_current_bslcomm.flag == BSLCOMM_FDCA_MW_FLAG_DEVICE_READ)
    {
        status = WriteDeviceFDCA(fdca);
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "WriteFdca","Failed to write the FDCA"));
    }
    OSSemPost(bslcomm_sync_sem);
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"WriteFdca","Exit"));
    return status;
}

/***************************************************************************
Function Name  : ReadFdca
Description    : Reads the FDCA data from NV memory.
Pre            : Paramter must not be NULL pointer.
Post           :
Parameters     :
(OUT): *fdca - Pointer to the FDCA strcuture which needs to be filled.
Global Effects :
Returns        :
OK - On reading the FDCA successfully.
ERROR - On Read error or CRC failure.
****************************************************************************/
STATUS ReadFdca(DLD_FDCA *fdca)
{
    STATUS status = ERROR;
    UBYTE err;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadFdca","Entry"));
    OSSemPend(bslcomm_sync_sem, 0, &err);
    if(f_mw_current_bslcomm.flag == BSLCOMM_FDCA_MW_FLAG_DEVICE_READ)
    {
        memcpy(fdca, &f_current_fdca, sizeof(DLD_FDCA));
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ReadFdca","Failed to read the FDCA"));
    }
    OSSemPost(bslcomm_sync_sem);
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadFdca","Exit"));
    return (status);
}

/***************************************************************************
Function Name   : IsFlashHeaderFdcaValid
Description     : validate whether flash header fdca is valid.
Parameters      : ptr_fdca, fh_fdca_crc
Returns         : BOOLEAN
***************************************************************************/
BOOLEAN IsFlashHeaderFdcaValid(_in_ UBYTE *ptr_fdca, _in_ uint32_t fh_fdca_crc)
{
    return FALSE;
}

/***************************************************************************
Function Name   : CORESetBSLCOMTableInfo
Description     : Callback function from the HDI SHIM.
Parameters      :
Returns         :
***************************************************************************/
HDI_STATUS CORESetBSLCOMTableInfo(BSLCOMMTableInfo *tableInfo, uint32_t numberOfTableInfo)
{
    HDI_STATUS          status = OK;
    int32_t             index = 0;
    DLD_FDCA            curr_fdca = {0};
    UBYTE               err = 0;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CORESetBSLCOMTableInfo","Entry"));
    OSSemPend(bslcomm_sync_sem, 0, &err);
    if((tableInfo != NULL) && (numberOfTableInfo > 0))
    {
        f_mw_bslcomm_tableInfo_array_sz = numberOfTableInfo;
        f_mw_bslcomm_tableInfo_array = malloc(sizeof(BSLCOMMTableInfo)*f_mw_bslcomm_tableInfo_array_sz);
        memcpy(f_mw_bslcomm_tableInfo_array, tableInfo, (sizeof(BSLCOMMTableInfo)*f_mw_bslcomm_tableInfo_array_sz));
        for(index=0; index < f_mw_bslcomm_tableInfo_array_sz; index++)
        {
            if((f_mw_bslcomm_tableInfo_array[index].typeId == BSLCOMM_TABLE_TYPE_TABLE_B) ||
               (f_mw_bslcomm_tableInfo_array[index].typeId == BSLCOMM_TABLE_TYPE_TABLE_11))
            {
                f_mw_current_bslcomm.type = f_mw_bslcomm_tableInfo_array[index].typeId;
                memcpy(&(f_mw_current_bslcomm.info), &(f_mw_bslcomm_tableInfo_array[index]), sizeof(BSLCOMMTableInfo));
                ReadDeviceFDCA(&curr_fdca);
                f_mw_current_bslcomm.flag = BSLCOMM_FDCA_MW_FLAG_DEVICE_READ;
                break;
            }
        }
    }
    OSSemPost(bslcomm_sync_sem);
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORESetBSLCOMTableInfo","Exit"));
    return status;
}

