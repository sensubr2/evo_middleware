/*
Copyright ((c)) NDS Limited 2005-2020

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
CDI Issue 25 Amendment 1
*/

/*
CDI header file for the environmental control device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_BSLCOMM_TABLES_H__
#define __NDS_CDI_BSLCOMM_TABLES_H__

#include <cdi_stdint.h>

/* Definitions and types. */
/* Installation Type definitions. */
#define BSLCOMM_T0001_INSTALLATION_SINGLE_LNB    (0x01U)
#define BSLCOMM_T0001_INSTALLATION_SMATV         (0x02U)
#define BSLCOMM_T0001_INSTALLATION_SDU           (0x03U)

/* LNB Flags definitions. */
#define BSLCOMM_T0001_LNB_FLAG_EAST    (0x01U)
#define BSLCOMM_T0001_LNB_FLAG_WEST    (0x02U)

/* T0001SingleLnbSystem structure */
typedef struct T0001SingleLnbSystem_cdi
{
    uint8_t   flags;
    uint16_t  orbitalPos;
    uint32_t  lowFreq;
    uint32_t  highFreq;
    uint32_t  switchFreq;
    uint8_t   polVertCmd[4];
    uint8_t   polHorCmd[4];
    uint8_t   bandLowCmd[4];
    uint8_t   bandHighCmd[4];
    uint8_t   posCmd[4];
} T0001SingleLnbSystem;

/* Modulation definitions. */
#define BSLCOMM_T0001_LNB_MOD_AUTO     (0x00U)
#define BSLCOMM_T0001_LNB_MOD_QPSK     (0x01U)
#define BSLCOMM_T0001_LNB_MOD_8PSK     (0x02U)
#define BSLCOMM_T0001_LNB_MOD_16QAM    (0x03U)

/* Framing Structure definitions. */
#define BSLCOMM_T0001_LNB_FRAME_DVB_S     (0x00U)
#define BSLCOMM_T0001_LNB_FRAME_DVB_S2    (0x80U)

/*  definitions. */
#define BSLCOMM_T0001_LNB_SAT_FEC_1_2     (0x01U)
#define BSLCOMM_T0001_LNB_SAT_FEC_2_3     (0x02U)
#define BSLCOMM_T0001_LNB_SAT_FEC_3_4     (0x03U)
#define BSLCOMM_T0001_LNB_SAT_FEC_5_6     (0x04U)
#define BSLCOMM_T0001_LNB_SAT_FEC_7_8     (0x05U)
#define BSLCOMM_T0001_LNB_SAT_FEC_8_9     (0x06U)
#define BSLCOMM_T0001_LNB_SAT_FEC_3_5     (0x07U)
#define BSLCOMM_T0001_LNB_SAT_FEC_4_5     (0x08U)
#define BSLCOMM_T0001_LNB_SAT_FEC_9_10    (0x09U)

/*  definitions. */
#define BSLCOMM_T0001_LNB_POLARISATION_HORIZ    (0x00U)
#define BSLCOMM_T0001_LNB_POLARISATION_VERT     (0x01U)
#define BSLCOMM_T0001_LNB_POLARISATION_LEFT     (0x02U)
#define BSLCOMM_T0001_LNB_POLARISATION_RIGHT    (0x03U)

/*  definitions. */
#define BSLCOMM_T0001_LNB_SAT_ROLL_OFF_035    (0x00U)
#define BSLCOMM_T0001_LNB_SAT_ROLL_OFF_025    (0x01U)
#define BSLCOMM_T0001_LNB_SAT_ROLL_OFF_020    (0x02U)

/* T0001SatelliteDesc structure */
typedef struct T0001SatelliteDesc_cdi
{
    uint32_t  frequency;
    uint32_t  symbolRate;
    uint16_t  orbitalPosition;
    uint8_t   westEast;
    uint8_t   polarisation;
    uint8_t   modulation;
    uint8_t   FECInner;
    uint8_t   rollOff;
} T0001SatelliteDesc;

/* T0001SmatvEntry structure */
typedef struct T0001SmatvEntry_cdi
{
    T0001SatelliteDesc  actualDesc;
    T0001SatelliteDesc  virtualDesc;
} T0001SmatvEntry;

/* T0001SmatvSystem structure */
typedef struct T0001SmatvSystem_cdi
{
    uint16_t         numEntries;
    T0001SmatvEntry  map[31];
} T0001SmatvSystem;

/* T0001SduSystem structure */
typedef struct T0001SduSystem_cdi
{
    uint32_t  slot;
    uint32_t  freq;
    uint32_t  delay;
} T0001SduSystem;

/* TableID0001 structure */
typedef struct TableID0001_cdi
{
    uint8_t  installationType;
    union
    {
        T0001SingleLnbSystem  satelliteA;
        T0001SmatvSystem      smatv;
        T0001SduSystem        sdu;
        uint8_t               reserved[1200];
    } installation;
} TableID0001;

/*  definitions. */
#define BSLCOMM_T0002_DLD_STATUS_RESET          (0x00000000U)
#define BSLCOMM_T0002_DLD_STATUS_ORIGINAL       (0x00000001U)
#define BSLCOMM_T0002_DLD_STATUS_SUCCESS        (0x00000002U)
#define BSLCOMM_T0002_DLD_STATUS_TIMEOUT1       (0x00000003U)
#define BSLCOMM_T0002_DLD_STATUS_TIMEOUT2       (0x00000004U)
#define BSLCOMM_T0002_DLD_STATUS_FAILED_AUTH    (0x00000005U)
#define BSLCOMM_T0002_DLD_STATUS_UNKNOWN        (0x00000006U)

/* TableID0002 structure */
typedef struct TableID0002_cdi
{
    uint32_t  mainImageDldStatus;
} TableID0002;

/*  definitions. */
#define BSLCOMM_T0003_DLD_STATUS_RESET          (0x00000000U)
#define BSLCOMM_T0003_DLD_STATUS_ORIGINAL       (0x00000001U)
#define BSLCOMM_T0003_DLD_STATUS_SUCCESS        (0x00000002U)
#define BSLCOMM_T0003_DLD_STATUS_TIMEOUT1       (0x00000003U)
#define BSLCOMM_T0003_DLD_STATUS_TIMEOUT2       (0x00000004U)
#define BSLCOMM_T0003_DLD_STATUS_FAILED_AUTH    (0x00000005U)
#define BSLCOMM_T0003_DLD_STATUS_UNKNOWN        (0x00000006U)

/* TableID0003 structure */
typedef struct TableID0003_cdi
{
    uint32_t  bl2ImageDldStatus;
} TableID0003;

/* TableID0004 structure */
typedef struct TableID0004_cdi
{
    uint8_t   versionInfoValid;
    uint32_t  mainImageSwVersion;
} TableID0004;

/* TableID0005 structure */
typedef struct TableID0005_cdi
{
    uint8_t   versionInfoValid;
    uint32_t  bl2ImageSwVersion;
} TableID0005;

/* TableID0006 structure */

/* Obsolete:
   The following definition for TableID0006 is obsolete
   as of CDI [version 2] Issue 18
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct TableID0006_cdi
{
    uint8_t   versionNumber;
    uint8_t   activationByte;
    uint8_t   activationByte2ndLdr;
    uint8_t   genericConfigByte;
    uint16_t  regionID;
    uint8_t   systemOpMode;
    uint16_t  softwareUpgradeVer;
    uint16_t  softwareUpgradeVer2ndLdr;
    uint8_t   tuning[20];
    uint8_t   tuningExt[84];
    uint8_t   videoStandard;
    uint8_t   channelMode;
    uint8_t   channelNumber;
    uint8_t   AVport;
    uint16_t  horizontalRes;
    uint16_t  verticalRes;
    uint16_t  scanRate;
    uint8_t   scanMode;
    uint8_t   externalSwitchMode;
    uint8_t   externalSwitchCmdStr[32];
    uint8_t   reserved1[20];
    uint8_t   reserved2[73];
    uint8_t   crc32[4];
} TableID0006;

/* TableID0007 structure */
typedef struct TableID0007_cdi
{
    uint8_t  fdcaData[256];
} TableID0007;

/* TableID0008 structure */
typedef struct TableID0008_cdi
{
    uint8_t  hostName[256];
    uint8_t  updateImage;
} TableID0008;

/* Download Status definitions. */
#define BSLCOMM_T0009_DLD_STATUS_RESET          (0x00U)
#define BSLCOMM_T0009_DLD_STATUS_ORIGINAL       (0x01U)
#define BSLCOMM_T0009_DLD_STATUS_SUCCESS        (0x02U)
#define BSLCOMM_T0009_DLD_STATUS_NO_SERVICE     (0x03U)
#define BSLCOMM_T0009_DLD_STATUS_DLD_FAILURE    (0x04U)
#define BSLCOMM_T0009_DLD_STATUS_INVALID        (0x05U)
#define BSLCOMM_T0009_DLD_STATUS_NETWORK        (0x06U)
#define BSLCOMM_T0009_DLD_STATUS_ADDRESS        (0x07U)
#define BSLCOMM_T0009_DLD_STATUS_UNREACHABLE    (0x08U)
#define BSLCOMM_T0009_DLD_STATUS_FLASH_FAIL     (0x09U)
#define BSLCOMM_T0009_DLD_STATUS_UNKNOWN        (0xFEU)

/* Download Source definitions. */
#define BSLCOMM_T0009_DLD_SOURCE_ORIGINAL      (0x00U)
#define BSLCOMM_T0009_DLD_SOURCE_CORRUPT       (0x01U)
#define BSLCOMM_T0009_DLD_SOURCE_SW_DLD_DEV    (0x02U)
#define BSLCOMM_T0009_DLD_SOURCE_FP_HTTP       (0x03U)
#define BSLCOMM_T0009_DLD_SOURCE_FP_USB        (0x04U)

/* TableID0009 structure */
typedef struct TableID0009_cdi
{
    uint8_t  downloadStatus;
    uint8_t  downloadSource;
} TableID0009;

/* TableID000A structure */
typedef struct TableID000A_cdi
{
    uint32_t  privateDiscriminator;
} TableID000A;

/* TableID000B structure */
typedef struct TableID000B_cdi
{
    uint8_t  fdcaData[4096];
} TableID000B;

/* Image Status Definitions definitions. */
#define BSLCOMM_T000C_STATUS_OK              (0x00U)
#define BSLCOMM_T000C_STATUS_ERR_CRC         (0x01U)
#define BSLCOMM_T000C_STATUS_ERR_WRITE       (0x02U)
#define BSLCOMM_T000C_STATUS_ERR_RESOURCE    (0x03U)
#define BSLCOMM_T000C_STATUS_ERR_OTHERS      (0x04U)

/* TableID000C structure */
typedef struct TableID000C_cdi
{
    uint8_t  imageStatus;
} TableID000C;

/* Satellite LNB Position definitions. */
#define BSLCOMM_T000D_LNB_FLAG_EAST    (0x01U)
#define BSLCOMM_T000D_LNB_FLAG_WEST    (0x02U)

/* Satellite Signal Polarisation definitions. */
#define BSLCOMM_T000D_LNB_POLARISATION_HORIZ    (0x00U)
#define BSLCOMM_T000D_LNB_POLARISATION_VERT     (0x01U)
#define BSLCOMM_T000D_LNB_POLARISATION_LEFT     (0x02U)
#define BSLCOMM_T000D_LNB_POLARISATION_RIGHT    (0x03U)

/* Satellite Signal Modulation Scheme definitions. */
#define BSLCOMM_T000D_LNB_MOD_AUTO     (0x00U)
#define BSLCOMM_T000D_LNB_MOD_QPSK     (0x01U)
#define BSLCOMM_T000D_LNB_MOD_8PSK     (0x02U)
#define BSLCOMM_T000D_LNB_MOD_16QAM    (0x03U)

/* Satellite Signal Framing Structure definitions. */
#define BSLCOMM_T000D_LNB_FRAME_DVB_S     (0x00U)
#define BSLCOMM_T000D_LNB_FRAME_DVB_S2    (0x80U)

/* Satellite Signal Inner FEC Scheme definitions. */
#define BSLCOMM_T000D_LNB_SAT_FEC_1_2     (0x01U)
#define BSLCOMM_T000D_LNB_SAT_FEC_2_3     (0x02U)
#define BSLCOMM_T000D_LNB_SAT_FEC_3_4     (0x03U)
#define BSLCOMM_T000D_LNB_SAT_FEC_5_6     (0x04U)
#define BSLCOMM_T000D_LNB_SAT_FEC_7_8     (0x05U)
#define BSLCOMM_T000D_LNB_SAT_FEC_8_9     (0x06U)
#define BSLCOMM_T000D_LNB_SAT_FEC_3_5     (0x07U)
#define BSLCOMM_T000D_LNB_SAT_FEC_4_5     (0x08U)
#define BSLCOMM_T000D_LNB_SAT_FEC_9_10    (0x09U)

/* Cable Signal Modulation Scheme definitions. */
#define BSLCOMM_T000D_CABLE_MOD_UNDEF      (0x0000U)
#define BSLCOMM_T000D_CABLE_MOD_16_QAM     (0x0001U)
#define BSLCOMM_T000D_CABLE_MOD_32_QAM     (0x0002U)
#define BSLCOMM_T000D_CABLE_MOD_64_QAM     (0x0003U)
#define BSLCOMM_T000D_CABLE_MOD_128_QAM    (0x0004U)
#define BSLCOMM_T000D_CABLE_MOD_256_QAM    (0x0005U)

/* Cable Signal Inner FEC Scheme definitions. */
#define BSLCOMM_T000D_CABLE_FEC_UNDEF    (0x0000U)
#define BSLCOMM_T000D_CABLE_FEC_1_2      (0x0001U)
#define BSLCOMM_T000D_CABLE_FEC_2_3      (0x0002U)
#define BSLCOMM_T000D_CABLE_FEC_3_4      (0x0003U)
#define BSLCOMM_T000D_CABLE_FEC_5_6      (0x0004U)
#define BSLCOMM_T000D_CABLE_FEC_7_8      (0x0005U)
#define BSLCOMM_T000D_CABLE_FEC_8_9      (0x0006U)
#define BSLCOMM_T000D_CABLE_FEC_3_5      (0x0007U)
#define BSLCOMM_T000D_CABLE_FEC_4_5      (0x0008U)
#define BSLCOMM_T000D_CABLE_FEC_9_10     (0x0009U)
#define BSLCOMM_T000D_CABLE_FEC_NONE     (0x000FU)

/* TV Format Flag definitions. */
#define BSLCOMM_T000D_TVSCARTFORMAT_CVBS          (0x01U)
#define BSLCOMM_T000D_TVSCARTFORMAT_YC            (0x02U)
#define BSLCOMM_T000D_TVSCARTFORMAT_RGB           (0x04U)
#define BSLCOMM_T000D_TVSCARTFORMAT_YUV           (0x08U)
#define BSLCOMM_T000D_TVSCARTFORMAT_HDYUV         (0x10U)
#define BSLCOMM_T000D_TVSCARTFORMAT_ASPECT4_3     (0x20U)
#define BSLCOMM_T000D_TVSCARTFORMAT_ASPECT16_9    (0x40U)

/* Demodulator Flag definitions. */
#define BSLCOMM_T000D_DEMODFLAGS_SATELLITE      (0x0100U)
#define BSLCOMM_T000D_DEMODFLAGS_CABLE          (0x0200U)
#define BSLCOMM_T000D_DEMODFLAGS_LNBPOWERON     (0x0010U)
#define BSLCOMM_T000D_DEMODFLAGS_LNBPOWEROFF    (0x0000U)

/* Number of List Entries definitions. */
#define BSLCOMM_T000D_DISASTERRECOVERYLIST_ENTRIES    (32U)
#define BSLCOMM_T000D_LNB_SETTINGSLIST_ENTRIES        (4U)

typedef enum T000DDownloadReason_cdi
{
    BSLCOMM_T000D_DOWNLOAD_BADPARTITION = 0,
    BSLCOMM_T000D_DOWNLOAD_FRONTPANEL = 1,
    BSLCOMM_T000D_DOWNLOAD_EMM = 2,
    BSLCOMM_T000D_DOWNLOAD_USB = 3,
    BSLCOMM_T000D_DOWNLOAD_NOTREQUIRED = 0xFF
} T000DDownloadReason;

/* T000DLdrDVBSatelliteDesc structure */
typedef struct T000DLdrDVBSatelliteDesc_cdi
{
    uint32_t  frequency;
    uint32_t  symbolRate;
    uint16_t  orbitalPosition;
    uint8_t   westEast;
    uint8_t   polarisation;
    uint8_t   modulation;
    uint8_t   fecInner;
    uint8_t   tone;
} T000DLdrDVBSatelliteDesc;

/* T000DLdrDVBCableDesc structure */
typedef struct T000DLdrDVBCableDesc_cdi
{
    uint32_t  frequency;
    uint32_t  symbolRate;
    uint16_t  modulation;
    uint16_t  fec;
} T000DLdrDVBCableDesc;

/* T000DGenericDescriptor union */
typedef union T000DGenericDescriptor_cdi
{
    T000DLdrDVBSatelliteDesc  satellite;
    T000DLdrDVBCableDesc      cable;
} T000DGenericDescriptor;

/* T000DLdrDemodulatorLNB structure */
typedef struct T000DLdrDemodulatorLNB_cdi
{
    uint32_t  lowFreq;
    uint32_t  highFreq;
    uint32_t  switchFreq;
} T000DLdrDemodulatorLNB;

/* TableID000D structure */
typedef struct TableID000D_cdi
{
    uint8_t                 platformActivationByte;
    uint8_t                 platformActivationReason;
    uint16_t                platformDownloadVersion;
    uint8_t                 bootLoader2ActivationByte;
    uint8_t                 bootLoader2ActivationReason;
    uint16_t                bootLoader2DownloadVersion;
    uint16_t                blecaVersion;
    uint8_t                 retryCount;
    uint8_t                 tvSCARTFormat;
    uint16_t                demodFlags;
    T000DGenericDescriptor  lastGoodDownloadDesc;
    T000DLdrDemodulatorLNB  lastGoodDownloadLNB;
    T000DGenericDescriptor  homeTransponderDesc;
    T000DLdrDemodulatorLNB  homeTransponderLNB;
    T000DGenericDescriptor  disasterRecoveryList[BSLCOMM_T000D_DISASTERRECOVERYLIST_ENTRIES];
    T000DLdrDemodulatorLNB  lnbSettingsList[BSLCOMM_T000D_LNB_SETTINGSLIST_ENTRIES];
} TableID000D;

/* Installation Type definitions. */
#define BSLCOMM_T000E_RESCUE_FRONT_END_SAT    (0U)
#define BSLCOMM_T000E_RESCUE_FRONT_END_IP     (1U)

/* TableID000E structure */
typedef struct TableID000E_cdi
{
    uint8_t  installationType;
} TableID000E;

/* TableID000F structure */
typedef struct TableID000F_cdi
{
    uint8_t  usageID;
} TableID000F;

/* LNB Voltage definitions. */
#define BSLCOMM_T0010_LNB_VOLTAGE_18V    (0x02U)
#define BSLCOMM_T0010_LNB_VOLTAGE_13V    (0x08U)

/* Modulation definitions. */
#define BSLCOMM_T0010_LNB_MOD_AUTO     (0x00U)
#define BSLCOMM_T0010_LNB_MOD_QPSK     (0x01U)
#define BSLCOMM_T0010_LNB_MOD_8PSK     (0x02U)
#define BSLCOMM_T0010_LNB_MOD_16QAM    (0x03U)

/* Framing Structure definitions. */
#define BSLCOMM_T0010_LNB_FRAME_DVB_S     (0x00U)
#define BSLCOMM_T0010_LNB_FRAME_DVB_S2    (0x80U)

/* FEC Inner definitions. */
#define BSLCOMM_T0010_LNB_SAT_FEC_1_2     (0x01U)
#define BSLCOMM_T0010_LNB_SAT_FEC_2_3     (0x02U)
#define BSLCOMM_T0010_LNB_SAT_FEC_3_4     (0x03U)
#define BSLCOMM_T0010_LNB_SAT_FEC_5_6     (0x04U)
#define BSLCOMM_T0010_LNB_SAT_FEC_7_8     (0x05U)
#define BSLCOMM_T0010_LNB_SAT_FEC_8_9     (0x06U)
#define BSLCOMM_T0010_LNB_SAT_FEC_3_5     (0x07U)
#define BSLCOMM_T0010_LNB_SAT_FEC_4_5     (0x08U)
#define BSLCOMM_T0010_LNB_SAT_FEC_9_10    (0x09U)

/* Roll Off Factor definitions. */
#define BSLCOMM_T0010_LNB_SAT_ROLL_OFF_035    (0x00U)
#define BSLCOMM_T0010_LNB_SAT_ROLL_OFF_025    (0x01U)
#define BSLCOMM_T0010_LNB_SAT_ROLL_OFF_020    (0x02U)

/* 22 kHz Tone definitions. */
#define BSLCOMM_T0010_LNB_SAT_TONE_NONE          (0x00U)
#define BSLCOMM_T0010_LNB_SAT_TONE_CONTINUOUS    (0x01U)

/* Signal Inversion definitions. */
#define BSLCOMM_T0010_LNB_SAT_SPECTRUM_UNKNOWN    (0x00U)
#define BSLCOMM_T0010_LNB_SAT_SPECTRUM_NORMAL     (0x01U)
#define BSLCOMM_T0010_LNB_SAT_SPECTRUM_INV        (0x02U)

/* TableID0010 structure */
typedef struct TableID0010_cdi
{
    uint32_t  pid;
    uint32_t  frequencyBis;
    uint32_t  symbolRate;
    uint8_t   lnbVoltage;
    uint8_t   modulation;
    uint8_t   fecInner;
    uint8_t   rollOff;
    uint8_t   tone;
    uint8_t   inversion;
} TableID0010;

/* Number of List Entries definitions. */
#define BSLCOMM_T0011_STATUS_BYTES                     (16U)
#define BSLCOMM_T0011_DISPLAY_BUFFER_BYTES             (256U)
#define BSLCOMM_T0011_DOWNLOAD_CONFIGURATION_BYTES     (4096U)
#define BSLCOMM_T0011_NETWORK_CONFIGURATION_BYTES      (768U)
#define BSLCOMM_T0011_EXTERNAL_SWITCH_CMD_STR_BYTES    (32U)
#define BSLCOMM_T0011_LNB_BYTES                        (12U)

/* TableID0011 structure */
typedef struct TableID0011_cdi
{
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
    uint8_t   activationByteThirdMRS;
    uint16_t  softwareUpgradeThirdMRSVersion;
    uint8_t   statusThirdMRSDownload[BSLCOMM_T0011_STATUS_BYTES];
    uint8_t   displayBufferThirdMRS[BSLCOMM_T0011_DISPLAY_BUFFER_BYTES];
    uint8_t   reserved1[1610];
    uint8_t   crc32[4];
}__attribute__((packed))TableID0011;

#endif
/* End of File. */
