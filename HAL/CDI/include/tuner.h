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
CDI Issue 25
*/

/*
CDI header file for the tuner device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_TUNER_H__
#define __NDS_CDI_TUNER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* TunerMode definitions. */
#define TUNER_MODE_SAT_DVB_S       (0x00000001U)
#define TUNER_MODE_SAT_DVB_S2      (0x00000002U)
#define TUNER_MODE_CAB_ANNEX_A     (0x00000004U)
#define TUNER_MODE_CAB_ANNEX_B     (0x00000008U)
#define TUNER_MODE_CAB_ANNEX_C     (0x00000010U)
#define TUNER_MODE_CAB_ANNEX_D     (0x00000020U)
#define TUNER_MODE_TER_DVB_T       (0x00000040U)
#define TUNER_MODE_TER_ATSC        (0x00000080U)
#define TUNER_MODE_TER_ANALOGUE    (0x00000100U)
#define TUNER_MODE_CAB_ANALOGUE    (0x00000200U)
#define TUNER_MODE_TER_DVB_T2      (0x00000400U)
#define TUNER_MODE_CAB_DVB_C2      (0x00000800U)
#define TUNER_MODE_TER_ISDB_T      (0x00001000U)
#define TUNER_MODE_SAT_DVB_S2X     (0x00002000U)
#define TUNER_MODE_RESERVED_1      (0x01000000U)

/* Tuner FEC definitions. */
#define TUNER_FEC_1_4      (0x00000001U)
#define TUNER_FEC_1_3      (0x00000002U)
#define TUNER_FEC_2_5      (0x00000004U)
#define TUNER_FEC_5_11     (0x00000008U)
#define TUNER_FEC_1_2      (0x00000010U)
#define TUNER_FEC_3_5      (0x00000020U)
#define TUNER_FEC_2_3      (0x00000040U)
#define TUNER_FEC_3_4      (0x00000080U)
#define TUNER_FEC_4_5      (0x00000100U)
#define TUNER_FEC_5_6      (0x00000200U)
#define TUNER_FEC_6_7      (0x00000400U)
#define TUNER_FEC_7_8      (0x00000800U)
#define TUNER_FEC_8_9      (0x00001000U)
#define TUNER_FEC_9_10     (0x00002000U)
#define TUNER_FEC_13_45    (0x00004000U)
#define TUNER_FEC_9_20     (0x00008000U)
#define TUNER_FEC_8_15     (0x00010000U)
#define TUNER_FEC_11_20    (0x00020000U)
#define TUNER_FEC_5_9      (0x00040000U)
#define TUNER_FEC_26_45    (0x00080000U)
#define TUNER_FEC_28_45    (0x00100000U)
#define TUNER_FEC_23_36    (0x00200000U)
#define TUNER_FEC_25_36    (0x00400000U)
#define TUNER_FEC_32_45    (0x00800000U)
#define TUNER_FEC_13_18    (0x01000000U)
#define TUNER_FEC_11_15    (0x02000000U)
#define TUNER_FEC_7_9      (0x04000000U)
#define TUNER_FEC_77_90    (0x08000000U)
#define TUNER_FEC_AUTO     (0x80000000U)

/* Tuner Modulation QAM definitions. */
#define TUNER_MODULATION_16_QAM      (0x00000002U)
#define TUNER_MODULATION_32_QAM      (0x00000004U)
#define TUNER_MODULATION_64_QAM      (0x00000008U)
#define TUNER_MODULATION_128_QAM     (0x00000010U)
#define TUNER_MODULATION_256_QAM     (0x00000020U)
#define TUNER_MODULATION_1024_QAM    (0x00000040U)
#define TUNER_MODULATION_4096_QAM    (0x00000080U)
#define TUNER_MODULATION_QAM_AUTO    (0x80000000U)
/* Obsolete:
	The following definition for TUNER_MODULATION_4_QAM is obsolete
	as of CDI [version 2] Issue 20.
	The definition may be removed in a future version 
	of the CDI specification and from this header file.
*/
#define TUNER_MODULATION_4_QAM       (0x00000001U)

/* Tuner Modulation QPSK definitions. */
#define TUNER_MODULATION_QPSK        (0x00000001U)
#define TUNER_MODULATION_8PSK        (0x00000002U)
#define TUNER_MODULATION_OQPSK       (0x00000004U)
#define TUNER_MODULATION_16APSK      (0x00000008U)
#define TUNER_MODULATION_32APSK      (0x00000010U)
#define TUNER_MODULATION_DQPSK       (0x00000020U)
#define TUNER_MODULATION_64APSK      (0x00000040U)
#define TUNER_MODULATION_PSK_AUTO    (0x80000000U)

/* Tuner Modulation Analogue definitions. */
#define TUNER_MODULATION_NTSC_M       (0x00000001U)
#define TUNER_MODULATION_PAL_I        (0x00000002U)
#define TUNER_MODULATION_PAL_D_K      (0x00000004U)
#define TUNER_MODULATION_PAL_B_G_H    (0x00000008U)
#define TUNER_MODULATION_PAL_M        (0x00000010U)
#define TUNER_MODULATION_PAL_N        (0x00000020U)
#define TUNER_MODULATION_PAL_NC       (0x00000040U)
#define TUNER_MODULATION_SECAM_L      (0x00000080U)
#define TUNER_MODULATION_SECAM_D_K    (0x00000100U)
#define TUNER_MODULATION_SECAM_B_G    (0x00000200U)

/* Tuner Modulation VSB definitions. */
#define TUNER_MODULATION_8VSB     (0x00000001U)
#define TUNER_MODULATION_16VSB    (0x00000002U)
#define TUNER_MODULATION_2VSB     (0x00000004U)
#define TUNER_MODULATION_4VSB     (0x00000008U)
#define TUNER_MODULATION_E8VSB    (0x00000010U)

/* Tuner Bandwidth definitions. */
#define TUNER_BANDWIDTH_6_MHZ    (1U)
#define TUNER_BANDWIDTH_7_MHZ    (2U)
#define TUNER_BANDWIDTH_8_MHZ    (3U)
#define TUNER_BANDWIDTH_AUTO     (255U)

/* Tuner Inversion definitions. */
#define TUNER_INVERSION_OFF     (1U)
#define TUNER_INVERSION_ON      (2U)
#define TUNER_INVERSION_AUTO    (255U)

/* Tuner Event definitions. */
#define TUNER_EVENT_CARRIER_LOCKED         (0x00000001U)
#define TUNER_EVENT_CARRIER_UNLOCKED       (0x00000002U)
#define TUNER_EVENT_DEMOD_LOCKED           (0x00000004U)
#define TUNER_EVENT_DEMOD_UNLOCKED         (0x00000008U)
#define TUNER_EVENT_SYNC_LOCKED            (0x00000010U)
#define TUNER_EVENT_SYNC_UNLOCKED          (0x00000020U)
#define TUNER_EVENT_SCAN_LOCKED            (0x00000040U)
#define TUNER_EVENT_SCAN_FAILED            (0x00000080U)
#define TUNER_EVENT_NO_SIGNAL              (0x00000100U)
#define TUNER_EVENT_SMATV_CARRIER_FOUND    (0x01000000U)
#define TUNER_EVENT_SMATV_NO_CARRIER       (0x02000000U)
#define TUNER_EVENT_ISDBT_EAW_RECEIVED     (0x00000200U)
#define TUNER_EVENT_ISDBT_TMCC_CHANGING    (0x00000400U)

/* Tuner Signal Status definitions. */
#define TUNER_SIGNAL_NO_CARRIER    (0x00U)
#define TUNER_SIGNAL_CARRIER       (0x01U)
#define TUNER_SIGNAL_DEMOD         (0x02U)
#define TUNER_SIGNAL_SYNC          (0x04U)
#define TUNER_SCAN_LOCKED          (0x10U)
#define TUNER_SCAN_FAILED          (0x20U)

/* TunerModulation structure */
typedef struct TunerModulation_cdi
{
    uint32_t  qam;
    uint32_t  psk;
    uint32_t  analogue;
    uint32_t  vsb;
} TunerModulation;

/* TunerPerStats structure */
typedef struct TunerPerStats_cdi
{
    uint32_t  pktWindow;
    uint32_t  pktCount;
    uint32_t  pktUncorrected;
} TunerPerStats;

/* Tuner Guard Interval definitions. */
#define TUNER_GUARD_INTERVAL_1_4       (1U)
#define TUNER_GUARD_INTERVAL_1_8       (2U)
#define TUNER_GUARD_INTERVAL_1_16      (3U)
#define TUNER_GUARD_INTERVAL_1_32      (4U)
#define TUNER_GUARD_INTERVAL_1_64      (5U)
#define TUNER_GUARD_INTERVAL_1_128     (6U)
#define TUNER_GUARD_INTERVAL_19_128    (7U)
#define TUNER_GUARD_INTERVAL_19_256    (8U)
#define TUNER_GUARD_INTERVAL_AUTO      (255U)

/* Tuner TransmissionMode definitions. */
#define TUNER_TRANSMISSION_MODE_2K      (1U)
#define TUNER_TRANSMISSION_MODE_8K      (2U)
#define TUNER_TRANSMISSION_MODE_4K      (4U)
#define TUNER_TRANSMISSION_MODE_1K      (8U)
#define TUNER_TRANSMISSION_MODE_16K     (16U)
#define TUNER_TRANSMISSION_MODE_32K     (32U)
#define TUNER_TRANSMISSION_MODE_AUTO    (255U)

/* Tuning Request Type definitions. */
#define TUNER_TUNE_REQUEST_L1      (1U)
#define TUNER_TUNE_REQUEST_PLP     (2U)
#define TUNER_TUNE_REQUEST_FULL    (3U)

/* Tuner Capabilities Version definitions. */
#define TUNER_CAP_V0    (0x00000001U)
#define TUNER_CAP_V1    (0x00000002U)

/* Tuner RollOff definitions. */
#define TUNER_ROLL_OFF_0_20    (0x01U)
#define TUNER_ROLL_OFF_0_25    (0x02U)
#define TUNER_ROLL_OFF_0_35    (0x04U)
#define TUNER_ROLL_OFF_0_05    (0x08U)
#define TUNER_ROLL_OFF_0_10    (0x10U)
#define TUNER_ROLL_OFF_0_15    (0x20U)
#define TUNER_ROLL_OFF_AUTO    (0xFFU)

/* TunerCapsDVBS structure */
typedef struct TunerCapsDVBS_cdi
{
    uint32_t  frequencyMin;
    uint32_t  frequencyMax;
    uint32_t  symbolRateMin;
    uint32_t  symbolRateMax;
    uint32_t  fecs;
    uint32_t  carrierLockTimeMax;
    uint8_t   signalStrengthMin;
    uint8_t   signalStrengthMax;
    uint8_t   numLNBConnections;
} TunerCapsDVBS;

/* TunerCapsDVBS2 structure */
typedef struct TunerCapsDVBS2_cdi
{
    TunerModulation  modulations;
    uint32_t         frequencyMin;
    uint32_t         frequencyMax;
    uint32_t         symbolRateMin;
    uint32_t         symbolRateMax;
    uint32_t         fecs;
    uint32_t         carrierLockTimeMax;
    uint8_t          signalStrengthMin;
    uint8_t          signalStrengthMax;
    uint8_t          rollOff;
    uint8_t          numLNBConnections;
} TunerCapsDVBS2;

/* TunerCapsDVBS2X structure */
typedef struct TunerCapsDVBS2X_cdi
{
    TunerModulation  modulations;
    uint32_t         symbolRateMin;
    uint32_t         symbolRateMax;
    uint32_t         fecs;
    uint32_t         carrierLockTimeMax;
    uint32_t         bondingGroups;
    uint8_t          signalStrengthMin;
    uint8_t          signalStrengthMax;
    uint8_t          rollOff;
} TunerCapsDVBS2X;

/* TunerTuneDVBS structure */
typedef struct TunerTuneDVBS_cdi
{
    uint32_t  frequency;
    uint32_t  symbolRate;
    uint32_t  fec;
    uint8_t   inversion;
} TunerTuneDVBS;

/* TunerTuneDVBS2 structure */
typedef struct TunerTuneDVBS2_cdi
{
    TunerModulation  modulation;
    uint32_t         frequency;
    uint32_t         symbolRate;
    uint32_t         fec;
    uint8_t          inversion;
    uint8_t          rollOff;
} TunerTuneDVBS2;

/* TunerTuneDVBS2X structure */
typedef struct TunerTuneDVBS2X_cdi
{
    uint32_t  pskModulation;
    uint32_t  frequency;
    uint32_t  symbolRate;
    uint32_t  fec;
    uint32_t  plsSequence;
    uint8_t   inversion;
    uint8_t   rollOff;
    uint8_t   inputStream;
} TunerTuneDVBS2X;

/* TunerStatusDVBS structure */
typedef struct TunerStatusDVBS_cdi
{
    uint32_t  frequency;
    uint32_t  symbolRate;
    uint32_t  fec;
    uint32_t  berWindow;
    uint32_t  berCount;
    uint8_t   signalStrength;
    uint8_t   inversion;
    uint8_t   signalStatus;
} TunerStatusDVBS;

/* TunerStatusDVBS2 structure */
typedef struct TunerStatusDVBS2_cdi
{
    TunerModulation  modulation;
    uint32_t         frequency;
    uint32_t         symbolRate;
    uint32_t         fec;
    uint32_t         berWindow;
    uint32_t         berCount;
    uint8_t          signalStrength;
    uint8_t          inversion;
    uint8_t          signalStatus;
    uint8_t          rollOff;
} TunerStatusDVBS2;

/* TunerStatusDVBS2X structure */
typedef struct TunerStatusDVBS2X_cdi
{
    uint32_t  pskModulation;
    uint32_t  frequency;
    uint32_t  symbolRate;
    uint32_t  fec;
    uint32_t  berWindow;
    uint32_t  berCount;
    uint8_t   signalStrength;
    uint8_t   inversion;
    uint8_t   signalStatus;
    uint8_t   rollOff;
} TunerStatusDVBS2X;

/* TunerCapsCable structure */
typedef struct TunerCapsCable_cdi
{
    TunerModulation  modulations;
    uint32_t         frequencyMin;
    uint32_t         frequencyMax;
    uint32_t         symbolRateMin;
    uint32_t         symbolRateMax;
    uint32_t         carrierLockTimeMax;
    uint8_t          signalStrengthMin;
    uint8_t          signalStrengthMax;
} TunerCapsCable;

/* TunerTuneCable structure */
typedef struct TunerTuneCable_cdi
{
    TunerModulation  modulation;
    uint32_t         frequency;
    uint32_t         symbolRate;
    uint8_t          inversion;
} TunerTuneCable;

/* TunerStatusCable structure */
typedef struct TunerStatusCable_cdi
{
    TunerModulation  modulation;
    uint32_t         frequency;
    uint32_t         symbolRate;
    uint32_t         berWindow;
    uint32_t         berCount;
    uint8_t          signalStrength;
    uint8_t          inversion;
    uint8_t          signalStatus;
} TunerStatusCable;

/* Signal Interleave Values definitions. */
#define TUNER_CABLE_INTERLEAVE_UNDEFINED     (0x00U)
#define TUNER_CABLE_INTERLEAVE_L1            (0x01U)
#define TUNER_CABLE_INTERLEAVE_L2_CW_0001    (0x02U)
#define TUNER_CABLE_INTERLEAVE_L2_CW_0011    (0x03U)
#define TUNER_CABLE_INTERLEAVE_L2_CW_0101    (0x04U)
#define TUNER_CABLE_INTERLEAVE_L2_CW_0111    (0x05U)
#define TUNER_CABLE_INTERLEAVE_L2_CW_1001    (0x06U)
#define TUNER_CABLE_INTERLEAVE_L2_CW_0000    (0x07U)
#define TUNER_CABLE_INTERLEAVE_L2_CW_0010    (0x08U)
#define TUNER_CABLE_INTERLEAVE_L2_CW_0100    (0x09U)
#define TUNER_CABLE_INTERLEAVE_L2_CW_0110    (0x0AU)
#define TUNER_CABLE_INTERLEAVE_L2_CW_1000    (0x0BU)
#define TUNER_CABLE_INTERLEAVE_L2_CW_1010    (0x0CU)
#define TUNER_CABLE_INTERLEAVE_L2_CW_1100    (0x0DU)
#define TUNER_CABLE_INTERLEAVE_L2_CW_1110    (0x0EU)

/* TunerStatusCableEx structure */
typedef struct TunerStatusCableEx_cdi
{
    TunerModulation  modulation;
    uint32_t         frequency;
    uint32_t         symbolRate;
    uint32_t         berWindow;
    uint32_t         berCount;
    uint8_t          signalStrength;
    uint8_t          inversion;
    uint8_t          signalStatus;
    uint8_t          interleave;
} TunerStatusCableEx;

/* Tuner Hierarchy definitions. */
#define TUNER_HIERARCHY_NONE    (0U)
#define TUNER_HIERARCHY_1       (1U)
#define TUNER_HIERARCHY_2       (2U)
#define TUNER_HIERARCHY_4       (4U)
#define TUNER_HIERARCHY_AUTO    (255U)

/* TunerCapsDVBT structure */
typedef struct TunerCapsDVBT_cdi
{
    TunerModulation  modulations;
    uint32_t         frequencyMin;
    uint32_t         frequencyMax;
    uint32_t         codeRates;
    uint32_t         carrierLockTimeMax;
    uint8_t          signalStrengthMin;
    uint8_t          signalStrengthMax;
} TunerCapsDVBT;

/* TunerTuneDVBT structure */
typedef struct TunerTuneDVBT_cdi
{
    TunerModulation  modulation;
    uint32_t         frequency;
    uint32_t         codeRateLP;
    uint32_t         codeRateHP;
    uint8_t          bandwidth;
    uint8_t          hierarchy;
    uint8_t          guardInterval;
    uint8_t          transmissionMode;
    uint8_t          inversion;
} TunerTuneDVBT;

/* TunerStatusDVBT structure */
typedef struct TunerStatusDVBT_cdi
{
    TunerModulation  modulation;
    uint32_t         frequency;
    uint32_t         symbolRate;
    uint32_t         codeRateLP;
    uint32_t         codeRateHP;
    uint32_t         berWindow;
    uint32_t         berCount;
    uint8_t          signalStrength;
    uint8_t          inversion;
    uint8_t          signalStatus;
} TunerStatusDVBT;

/* Transmission Parameter Valid Flags definitions. */
#define TUNER_TPS_DVBT_CONSTELLATION_VALID        (0x01U)
#define TUNER_TPS_DVBT_HIERARCHY_VALID            (0x02U)
#define TUNER_TPS_DVBT_GUARD_INTERVAL_VALID       (0x04U)
#define TUNER_TPS_DVBT_HP_CODE_RATE_VALID         (0x08U)
#define TUNER_TPS_DVBT_LP_CODE_RATE_VALID         (0x10U)
#define TUNER_TPS_DVBT_TRANSMISSION_MODE_VALID    (0x20U)
#define TUNER_TPS_DVBT_CELL_IDENT_VALID           (0x40U)

/* TunerTpsDVBT structure */
typedef struct TunerTpsDVBT_cdi
{
    uint8_t          validFlags;
    TunerModulation  constellation;
    uint8_t          hierarchy;
    uint8_t          guardInterval;
    uint32_t         hpCodeRate;
    uint32_t         lpCodeRate;
    uint8_t          transmissionMode;
    uint16_t         cellIdentification;
} TunerTpsDVBT;

/* TunerCapsATSC structure */
typedef struct TunerCapsATSC_cdi
{
    TunerModulation  modulations;
    uint32_t         frequencyMin;
    uint32_t         frequencyMax;
    uint32_t         fecs;
    uint32_t         carrierLockTimeMax;
    uint8_t          signalStrengthMin;
    uint8_t          signalStrengthMax;
} TunerCapsATSC;

/* TunerTuneATSC structure */
typedef struct TunerTuneATSC_cdi
{
    TunerModulation  modulation;
    uint32_t         frequency;
    uint32_t         fec;
    uint8_t          inversion;
} TunerTuneATSC;

/* TunerStatusATSC structure */
typedef struct TunerStatusATSC_cdi
{
    TunerModulation  modulation;
    uint32_t         frequency;
    uint32_t         symbolRate;
    uint32_t         fec;
    uint32_t         berWindow;
    uint32_t         berCount;
    uint8_t          signalStrength;
    uint8_t          inversion;
    uint8_t          signalStatus;
} TunerStatusATSC;

/* Tuner AudioMode definitions. */
#define TUNER_AUDIO_MODE_MONO           (0x01U)
#define TUNER_AUDIO_MODE_BTSC_STEREO    (0x02U)
#define TUNER_AUDIO_MODE_BTSC_SAP       (0x04U)
#define TUNER_AUDIO_MODE_ZWEITON_M      (0x08U)
#define TUNER_AUDIO_MODE_NICAM_728      (0x10U)

/* TunerCapsAnalogue structure */
typedef struct TunerCapsAnalogue_cdi
{
    TunerModulation  modulations;
    uint32_t         frequencyMin;
    uint32_t         frequencyMax;
    uint32_t         audioModes;
    uint32_t         carrierLockTimeMax;
    uint8_t          signalStrengthMin;
    uint8_t          signalStrengthMax;
} TunerCapsAnalogue;

/* TunerTuneAnalogue structure */
typedef struct TunerTuneAnalogue_cdi
{
    TunerModulation  modulation;
    uint32_t         frequency;
} TunerTuneAnalogue;

/* TunerStatusAnalogue structure */
typedef struct TunerStatusAnalogue_cdi
{
    TunerModulation  modulation;
    uint32_t         frequency;
    uint32_t         audioMode;
    uint8_t          signalStrength;
    uint8_t          signalStatus;
} TunerStatusAnalogue;

/* Signal Bandwidth definitions. */
#define TUNER_BW_DVBT2_8_MHZ      (1U)
#define TUNER_BW_DVBT2_7_MHZ      (2U)
#define TUNER_BW_DVBT2_6_MHZ      (4U)
#define TUNER_BW_DVBT2_5_MHZ      (8U)
#define TUNER_BW_DVBT2_10_MHZ     (16U)
#define TUNER_BW_DVBT2_1_7_MHZ    (32U)
#define TUNER_BW_DVBT2_AUTO       (255U)

/* PLP Type definitions. */
#define TUNER_DVBT2_PLP_MODE_A           (0x01U)
#define TUNER_DVBT2_PLP_TYPE_1           (0x02U)
#define TUNER_DVBT2_PLP_TYPE_2           (0x03U)
#define TUNER_DVBT2_PLP_TYPE_1_COMMON    (0x04U)
#define TUNER_DVBT2_PLP_TYPE_2_COMMON    (0x05U)

/* Extended Carrier definitions. */
#define TUNER_DVBT2_CARRIER_NORMAL    (0x01U)
#define TUNER_DVBT2_CARRIER_EXT       (0x02U)

/* Spatial Multiplexing definitions. */
#define TUNER_DVBT2_SPATIAL_SISO    (0x01U)
#define TUNER_DVBT2_SPATIAL_MISO    (0x02U)

/* Constellation Rotation definitions. */
#define TUNER_DVBT2_CONSTELLATION_NORMAL     (0x01U)
#define TUNER_DVBT2_CONSTELLATION_ROTATED    (0x02U)

/* Peak-Average Power Reduction definitions. */
#define TUNER_DVBT2_PAPR_DISABLED    (0x01U)
#define TUNER_DVBT2_PAPR_ACE         (0x02U)
#define TUNER_DVBT2_PAPR_TR          (0x03U)
#define TUNER_DVBT2_PAPR_ACE_TR      (0x04U)

/* Pilot Pattern definitions. */
#define TUNER_DVBT2_PILOT_PP1    (0x01U)
#define TUNER_DVBT2_PILOT_PP2    (0x02U)
#define TUNER_DVBT2_PILOT_PP3    (0x03U)
#define TUNER_DVBT2_PILOT_PP4    (0x04U)
#define TUNER_DVBT2_PILOT_PP5    (0x05U)
#define TUNER_DVBT2_PILOT_PP6    (0x06U)
#define TUNER_DVBT2_PILOT_PP7    (0x07U)
#define TUNER_DVBT2_PILOT_PP8    (0x08U)

/* Valid Flag definitions. */
#define TUNER_DVBT2_VALID_PLP_RATE              (0x0001U)
#define TUNER_DVBT2_VALID_SPATIAL_MUX           (0x0002U)
#define TUNER_DVBT2_VALID_GUARD                 (0x0004U)
#define TUNER_DVBT2_VALID_TMODE                 (0x0008U)
#define TUNER_DVBT2_VALID_PAPR                  (0x0010U)
#define TUNER_DVBT2_VALID_PILOT_PATTERN         (0x0020U)
#define TUNER_DVBT2_VALID_EXT_CARRIER           (0x0040U)
#define TUNER_DVBT2_VALID_CONSTELLATION         (0x0080U)
#define TUNER_DVBT2_VALID_PLP_TYPE              (0x0100U)
#define TUNER_DVBT2_VALID_PLP_ID                (0x0200U)
#define TUNER_DVBT2_VALID_FRAME_LENGTH          (0x0400U)
#define TUNER_DVBT2_VALID_FEF_PRESENT           (0x0800U)
#define TUNER_DVBT2_VALID_FEF_LENGTH            (0x1000U)
#define TUNER_DVBT2_VALID_SPECTRUM_INVERSION    (0x2000U)
#define TUNER_DVBT2_VALID_CELL_ID               (0x4000U)
#define TUNER_DVBT2_VALID_SYSTEM_ID             (0x8000U)

/* TunerCapsDVBT2 structure */
typedef struct TunerCapsDVBT2_cdi
{
    uint32_t  frequencyMin;
    uint32_t  frequencyMax;
    uint32_t  carrierLockTimeMax;
    uint8_t   bandwidths;
    uint8_t   signalStrengthMin;
    uint8_t   signalStrengthMax;
} TunerCapsDVBT2;

/* TunerTuneMandatoryDVBT2 structure */
typedef struct TunerTuneMandatoryDVBT2_cdi
{
    uint32_t  frequency;
    uint8_t   bandwidth;
} TunerTuneMandatoryDVBT2;

/* TunerTuneDiscretionaryDVBT2 structure */
typedef struct TunerTuneDiscretionaryDVBT2_cdi
{
    uint16_t  validFlags;
    uint32_t  plpDataRate;
    uint8_t   spatialMux;
    uint8_t   guardInterval;
    uint8_t   transmissionMode;
    uint8_t   paprMode;
    uint8_t   pilotPattern;
    uint8_t   extCarrier;
    uint8_t   rotatedConstellation;
    uint8_t   plpType;
    uint8_t   frameLength;
    uint8_t   fefPresent;
    uint32_t  fefLength;
    uint8_t   spectrumInversion;
} TunerTuneDiscretionaryDVBT2;

/* TunerTuneDVBT2 structure */
typedef struct TunerTuneDVBT2_cdi
{
    uint8_t                      requestType;
    uint8_t                      plp;
    TunerTuneMandatoryDVBT2      *mandatory;
    TunerTuneDiscretionaryDVBT2  *discretionary;
} TunerTuneDVBT2;

/* Tuner Status Flag definitions. */
#define TUNER_STATUS_DVBT2_FREQUENCY    (0x01U)
#define TUNER_STATUS_DVBT2_BER          (0x02U)
#define TUNER_STATUS_DVBT2_SSI          (0x04U)
#define TUNER_STATUS_DVBT2_INV          (0x08U)

/* TunerStatusDVBT2 structure */
typedef struct TunerStatusDVBT2_cdi
{
    uint32_t  flags;
    uint32_t  frequency;
    uint32_t  berWindow;
    uint32_t  berCount;
    uint8_t   signalStrength;
    uint8_t   spectrumInversion;
    uint8_t   signalStatus;
} TunerStatusDVBT2;

/* TPS Selection definitions. */
#define TUNER_TPS_TYPE_DVBT2_BASIC     (0x01U)
#define TUNER_TPS_TYPE_DVBT2_MODCOD    (0x02U)

/* TunerTpsBasicDVBT2 structure */
typedef struct TunerTpsBasicDVBT2_cdi
{
    uint16_t  validFlags;
    uint32_t  plpDataRate;
    uint8_t   spatialMux;
    uint8_t   guardInterval;
    uint8_t   transmissionMode;
    uint8_t   paprMode;
    uint8_t   pilotPattern;
    uint8_t   extCarrier;
    uint8_t   rotatedConstellation;
    uint8_t   plpType;
    uint8_t   frameLength;
    uint8_t   fefPresent;
    uint32_t  fefLength;
    uint16_t  cellId;
    uint16_t  t2SystemId;
    uint8_t   plpId;
} TunerTpsBasicDVBT2;

/* PLP Combination definitions. */
#define TUNER_TPS_MODCOD_PLP_SINGLE    (0x01U)
#define TUNER_TPS_MODCOD_PLP_DUAL      (0x02U)

/* TunerTpsModcodDVBT2 structure */
typedef struct TunerTpsModcodDVBT2_cdi
{
    uint8_t   plpType;
    uint8_t   dataPlp;
    uint32_t  dataMod;
    uint32_t  dataFec;
    uint8_t   commonPlp;
    uint32_t  commonMod;
    uint32_t  commonFec;
} TunerTpsModcodDVBT2;

/* TunerTpsDVBT2 structure */
typedef struct TunerTpsDVBT2_cdi
{
    uint8_t  tpsType;
    union
    {
        TunerTpsBasicDVBT2   basic;
        TunerTpsModcodDVBT2  modcod;
        uint8_t              reserved[28];
    } u;
} TunerTpsDVBT2;

/* PLP Type definitions. */
#define TUNER_DVBC2_PLP_GROUPED    (0x01U)
#define TUNER_DVBC2_PLP_NORMAL     (0x02U)

/* Active OFDM Symbol Duration definitions. */
#define TUNER_TUNE_DVBC2_OFDM_448US    (0x01U)
#define TUNER_TUNE_DVBC2_OFDM_597US    (0x02U)

/* Data Slice Type definitions. */
#define TUNER_DVBC2_SLICE_TYPE_1    (0x01U)
#define TUNER_DVBC2_SLICE_TYPE_2    (0x02U)

/* Notch Type definitions. */
#define TUNER_DVBC2_NOTCH_NONE      (0x00U)
#define TUNER_DVBC2_NOTCH_NARROW    (0x01U)
#define TUNER_DVBC2_NOTCH_WIDE      (0x02U)
#define TUNER_DVBC2_NOTCH_BOTH      (0x03U)

/* DSLICE Time Interleave definitions. */
#define TUNER_DVBC2_INTERLEAVE_NONE    (0x00U)
#define TUNER_DVBC2_INTERLEAVE_4       (0x01U)
#define TUNER_DVBC2_INTERLEAVE_8       (0x02U)
#define TUNER_DVBC2_INTERLEAVE_16      (0x03U)

/* Mode Adaptation definitions. */
#define TUNER_DVBC2_ADAPTATION_NONE       (0x00U)
#define TUNER_DVBC2_ADAPTATION_ISSY       (0x01U)
#define TUNER_DVBC2_ADAPTATION_HE         (0x02U)
#define TUNER_DVBC2_ADAPTATION_HE_ISSY    (0x03U)

/* Valid Flag definitions. */
#define TUNER_DVBC2_VALID_STARTFREQUENCY            (0x0001U)
#define TUNER_DVBC2_VALID_C2BANDWIDTH               (0x0002U)
#define TUNER_DVBC2_VALID_SLICE_TYPE                (0x0004U)
#define TUNER_DVBC2_VALID_GUARD                     (0x0008U)
#define TUNER_DVBC2_VALID_MODE_ADAPTATION           (0x0010U)
#define TUNER_DVBC2_VALID_DSLICE_NOTCH_TYPE         (0x0020U)
#define TUNER_DVBC2_VALID_DSLICE_TIME_INTERLEAVE    (0x0040U)
#define TUNER_DVBC2_VALID_DSLICE_TUNE_POSITION      (0x0080U)
#define TUNER_DVBC2_VALID_DSLICE_OFFSET_LEFT        (0x0100U)
#define TUNER_DVBC2_VALID_DSLICE_OFFSET_RIGHT       (0x0200U)
#define TUNER_DVBC2_VALID_PLP_TYPE                  (0x0400U)
#define TUNER_DVBC2_VALID_SPECTRUM_INVERSION        (0x0800U)
#define TUNER_DVBC2_VALID_SI_PSI_REPRO_VALID        (0x1000U)
#define TUNER_DVBC2_VALID_NETWORK_ID                (0x2000U)
#define TUNER_DVBC2_VALID_SYSTEM_ID                 (0x4000U)
#define TUNER_DVBC2_VALID_PARAMS_CHANGING           (0x8000U)
#define TUNER_DVBC2_VALID_TIME_INTERLEAVE           (TUNER_DVBC2_VALID_DSLICE_TIME_INTERLEAVE)
#define TUNER_DVBC2_VALID_TUNE_POSITION             (TUNER_DVBC2_VALID_DSLICE_TUNE_POSITION)

/* Tuning Frequency Type definitions. */
#define TUNER_DVBC2_TUNE_FREQ_TYPE_DSLICE          (0x00U)
#define TUNER_DVBC2_TUNE_FREQ_TYPE_C2SYSTEM        (0x01U)
#define TUNER_DVBC2_TUNE_FREQ_TYPE_STATIC_SLICE    (0x02U)

/* TunerCapsDVBC2 structure */
typedef struct TunerCapsDVBC2_cdi
{
    uint32_t  frequencyMin;
    uint32_t  frequencyMax;
    uint32_t  carrierLockTimeMax;
    uint8_t   signalStrengthMin;
    uint8_t   signalStrengthMax;
} TunerCapsDVBC2;

/* TunerTuneMandatoryDVBC2 structure */
typedef struct TunerTuneMandatoryDVBC2_cdi
{
    uint32_t  frequency;
    uint8_t   frequencyType;
    uint8_t   sliceId;
    uint8_t   symbol;
    uint8_t   guardInterval;
} TunerTuneMandatoryDVBC2;

/* TunerTuneDiscretionaryDVBC2 structure */
typedef struct TunerTuneDiscretionaryDVBC2_cdi
{
    uint16_t  validFlags;
    uint32_t  startFrequency;
    uint32_t  c2Bandwidth;
    uint8_t   sliceType;
    uint8_t   modeAdaptation;
    uint8_t   dSliceNotchType;
    uint8_t   dSliceTimeInterleave;
    uint32_t  dSliceTunePosition;
    int32_t   dSliceOffsetLeft;
    int32_t   dSliceOffsetRight;
    uint8_t   plpType;
    uint8_t   spectrumInversion;
} TunerTuneDiscretionaryDVBC2;

/* TunerTuneDVBC2 structure */
typedef struct TunerTuneDVBC2_cdi
{
    uint8_t                      requestType;
    uint8_t                      plp;
    TunerTuneMandatoryDVBC2      *mandatory;
    TunerTuneDiscretionaryDVBC2  *discretionary;
} TunerTuneDVBC2;

/* Tuner Status Flag definitions. */
#define TUNER_STATUS_DVBC2_FREQUENCY    (0x01U)
#define TUNER_STATUS_DVBC2_BER          (0x02U)
#define TUNER_STATUS_DVBC2_SSI          (0x04U)
#define TUNER_STATUS_DVBC2_INV          (0x08U)

/* TunerStatusDVBC2 structure */
typedef struct TunerStatusDVBC2_cdi
{
    uint32_t  flags;
    uint32_t  frequency;
    uint32_t  berWindow;
    uint32_t  berCount;
    uint8_t   signalStrength;
    uint8_t   spectrumInversion;
    uint8_t   signalStatus;
} TunerStatusDVBC2;

/* TPS Selection definitions. */
#define TUNER_TPS_TYPE_DVBC2_BASIC    (0x01U)

/* TunerTpsBasicDVBC2 structure */
typedef struct TunerTpsBasicDVBC2_cdi
{
    uint16_t  validFlags;
    uint32_t  startFrequency;
    uint32_t  c2Bandwidth;
    uint8_t   sliceType;
    uint8_t   guardInterval;
    uint8_t   modeAdaptation;
    uint8_t   dSliceNotchType;
    uint8_t   dSliceTimeInterleave;
    uint32_t  dSliceTunePosition;
    int32_t   dSliceOffsetLeft;
    int32_t   dSliceOffsetRight;
    uint8_t   plpType;
    uint8_t   siPsiReprocessed;
    uint16_t  networkId;
    uint16_t  c2SystemId;
    uint8_t   l1ParamsChanging;
} TunerTpsBasicDVBC2;

/* TunerTpsDVBC2 structure */
typedef struct TunerTpsDVBC2_cdi
{
    uint8_t  tpsType;
    union
    {
        TunerTpsBasicDVBC2  basic;
        uint8_t             reserved[28];
    } u;
} TunerTpsDVBC2;

/* ISDB-T Tuner Feature definitions. */
#define TUNER_ISDBT_FEATURE_AUTO_GUARD     (0x00000001U)
#define TUNER_ISDBT_FEATURE_AUTO_TMODE     (0x00000002U)
#define TUNER_ISDBT_FEATURE_AC1            (0x00000004U)
#define TUNER_ISDBT_FEATURE_AC2            (0x00000008U)
#define TUNER_ISDBT_FEATURE_TMCC_CHANGE    (0x00000010U)
#define TUNER_ISDBT_FEATURE_EAW            (0x00000020U)

/* ISDB-T Transmission Mode definitions. */
#define TUNER_ISDBT_TMODE_1       (1U)
#define TUNER_ISDBT_TMODE_2       (2U)
#define TUNER_ISDBT_TMODE_3       (3U)
#define TUNER_ISDBT_TMODE_AUTO    (255U)

/* Valid Field Flag definitions. */
#define TUNER_ISDBT_VALID_TUNING_DATA    (0x01U)

/* ISDB-T Tuning Data definitions. */
#define TUNER_ISDBT_TUNING_DATA    (12U)

/*  definitions. */
#define TUNER_BW_ISDBT_8_MHZ    (1U)
#define TUNER_BW_ISDBT_7_MHZ    (2U)
#define TUNER_BW_ISDBT_6_MHZ    (4U)
#define TUNER_BW_ISDBT_AUTO     (255U)

/* TunerCapsISDBT structure */
typedef struct TunerCapsISDBT_cdi
{
    uint32_t  frequencyMin;
    uint32_t  frequencyMax;
    uint32_t  carrierLockTimeMax;
    uint32_t  isdbtFeatures;
    uint8_t   bandwidths;
    uint8_t   signalStrengthMin;
    uint8_t   signalStrengthMax;
} TunerCapsISDBT;

/* TunerTuneMandatoryISDBT structure */
typedef struct TunerTuneMandatoryISDBT_cdi
{
    uint32_t  frequency;
    uint8_t   bandwidth;
    uint8_t   guardInterval;
    uint8_t   transmissionMode;
    uint8_t   inversion;
} TunerTuneMandatoryISDBT;

/* TunerTuneDiscretionaryISDBT structure */
typedef struct TunerTuneDiscretionaryISDBT_cdi
{
    uint8_t  validFlags;
    uint8_t  tuningData[TUNER_ISDBT_TUNING_DATA];
} TunerTuneDiscretionaryISDBT;

/* TunerTuneISDBT structure */
typedef struct TunerTuneISDBT_cdi
{
    TunerTuneMandatoryISDBT      mandatory;
    TunerTuneDiscretionaryISDBT  discretionary;
} TunerTuneISDBT;

/* TunerStatusISDBT structure */
typedef struct TunerStatusISDBT_cdi
{
    uint32_t  frequency;
    uint32_t  berWindowA;
    uint32_t  berCountA;
    uint32_t  berWindowB;
    uint32_t  berCountB;
    uint32_t  berWindowC;
    uint32_t  berCountC;
    uint8_t   signalStrength;
    uint8_t   spectrumInversion;
    uint8_t   signalStatus;
} TunerStatusISDBT;

/* TMCC Selection definitions. */
#define TUNER_TMCC_ISDBT_TYPE_SYSTEM        (0x01U)
#define TUNER_TMCC_ISDBT_TYPE_TP_CURRENT    (0x02U)
#define TUNER_TMCC_ISDBT_TYPE_TP_NEXT       (0x03U)

/* TunerTMCCLayerISDBT structure */
typedef struct TunerTMCCLayerISDBT_cdi
{
    TunerModulation  modulation;
    uint32_t         fec;
    uint8_t          segments;
} TunerTMCCLayerISDBT;

/* TunerTMCCSystemISDBT structure */
typedef struct TunerTMCCSystemISDBT_cdi
{
    uint8_t  tmode;
    uint8_t  systemId;
    uint8_t  switching;
    uint8_t  eaws;
    uint8_t  tuningData[TUNER_ISDBT_TUNING_DATA];
} TunerTMCCSystemISDBT;

/* TunerTMCCChannelISDBT structure */
typedef struct TunerTMCCChannelISDBT_cdi
{
    uint8_t              partial;
    TunerTMCCLayerISDBT  layerA;
    TunerTMCCLayerISDBT  layerB;
    TunerTMCCLayerISDBT  layerC;
} TunerTMCCChannelISDBT;

/* TunerTMCCISDBT structure */
typedef struct TunerTMCCISDBT_cdi
{
    uint8_t  tmccType;
    union
    {
        TunerTMCCSystemISDBT   system;
        TunerTMCCChannelISDBT  currentChannelModulation;
        TunerTMCCChannelISDBT  nextChannelModulation;
        uint8_t                reserved[28];
    } u;
} TunerTMCCISDBT;

/* TunerPerStatsISDBT structure */
typedef struct TunerPerStatsISDBT_cdi
{
    TunerPerStats  layerA;
    TunerPerStats  layerB;
    TunerPerStats  layerC;
} TunerPerStatsISDBT;

/* TunerCaps structure */

/* Obsolete:
   The following definition for TunerCaps is obsolete
   as of CDI [version 2] Issue 18
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct TunerCaps_cdi
{
    uint32_t  mode;
    union
    {
        TunerCapsDVBS      DVBS;
        TunerCapsDVBS2     DVBS2;
        TunerCapsCable     cable;
        TunerCapsDVBT      DVBT;
        TunerCapsATSC      ATSC;
        TunerCapsAnalogue  analogue;
    } u;
} TunerCaps;

/* TunerTune structure */
typedef struct TunerTune_cdi
{
    uint32_t  mode;
    union
    {
        TunerTuneDVBS      DVBS;
        TunerTuneDVBS2     DVBS2;
        TunerTuneDVBS2X    DVBS2X;
        TunerTuneCable     cable;
        TunerTuneDVBT      DVBT;
        TunerTuneATSC      ATSC;
        TunerTuneAnalogue  analogue;
        TunerTuneDVBT2     DVBT2;
        TunerTuneDVBC2     DVBC2;
        TunerTuneISDBT     ISDBT;
        void               *reserved;
    } u;
} TunerTune;

/* TunerStatus structure */
typedef struct TunerStatus_cdi
{
    uint32_t  mode;
    union
    {
        TunerStatusDVBS      DVBS;
        TunerStatusDVBS2     DVBS2;
        TunerStatusDVBS2X    DVBS2X;
        TunerStatusCable     cable;
        TunerStatusCableEx   cableEx;
        TunerStatusDVBT      DVBT;
        TunerStatusATSC      ATSC;
        TunerStatusAnalogue  analogue;
        TunerStatusDVBT2     DVBT2;
        TunerStatusDVBC2     DVBC2;
        TunerStatusISDBT     ISDBT;
        void                 *reserved;
    } u;
} TunerStatus;

/* Scan Feature definitions. */
#define TUNER_FEATURE_SCAN_AUTOFEC           (0x00000001U)
#define TUNER_FEATURE_SCAN_AUTOSYMBOLRATE    (0x00000002U)
#define TUNER_FEATURE_SCAN_AUTOMODULATION    (0x00000004U)

/* TunerScanCaps structure */
typedef struct TunerScanCaps_cdi
{
    uint32_t  mode;
    uint32_t  scanFeatures;
    uint32_t  carrierOffsetMax;
} TunerScanCaps;

/* TunerScanConfigure structure */
typedef struct TunerScanConfigure_cdi
{
    uint32_t  mode;
    uint32_t  modulations;
    uint32_t  fecs;
    uint32_t  numSymbolRates;
    uint32_t  *symbolRates;
} TunerScanConfigure;

/* TunerCnrCaps structure */
typedef struct TunerCnrCaps_cdi
{
    uint32_t  cnrMin;
    uint32_t  cnrMax;
    uint32_t  cnrDelay;
    uint8_t   cnrScaleFactor;
} TunerCnrCaps;

/* TunerTps structure */
typedef struct TunerTps_cdi
{
    uint32_t  mode;
    union
    {
        TunerTpsDVBT    dvbt;
        TunerTpsDVBT2   dvbt2;
        TunerTpsDVBC2   dvbc2;
        TunerTMCCISDBT  isdbt;
        uint8_t         reserved[80];
    } u;
} TunerTps;

/* TunerSMATVFindCarrier structure */
typedef struct TunerSMATVFindCarrier_cdi
{
    uint32_t  mode;
    uint32_t  lowerFrequency;
    uint32_t  upperFrequency;
    uint32_t  resolution;
} TunerSMATVFindCarrier;

/* TunerCapsEx structure */
typedef struct TunerCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} TunerCapsEx;

typedef TunerCaps TunerCapsV0;

/* Tuner Feature definitions. */
#define TUNER_FEATURE_MULTIMODE_SCAN     (0x00000001U)
#define TUNER_FEATURE_SCAN_NO_CLOSE      (0x00000002U)
#define TUNER_FEATURE_FAST_LOCK_FAIL     (0x00000004U)
#define TUNER_FEATURE_PER_COUNT          (0x00000008U)
#define TUNER_FEATURE_SNR_ESTIMATE       (0x00000010U)
#define TUNER_FEATURE_REATTACH_LNB       (0x00000020U)
#define TUNER_FEATURE_ENHANCED_STATUS    (0x00000040U)
#define TUNER_FEATURE_PLP_MODCOD         (0x00000080U)
#define TUNER_FEATURE_PID_LIMIT          (0x00000100U)

/* TunerCapsV1 structure */
typedef struct TunerCapsV1_cdi
{
    uint32_t  mode;
    uint32_t  features;
    union
    {
        TunerCapsDVBS      DVBS;
        TunerCapsDVBS2     DVBS2;
        TunerCapsDVBS2X    DVBS2X;
        TunerCapsCable     cable;
        TunerCapsDVBT      DVBT;
        TunerCapsATSC      ATSC;
        TunerCapsAnalogue  analogue;
        TunerCapsDVBT2     DVBT2;
        TunerCapsDVBC2     DVBC2;
        TunerCapsISDBT     ISDBT;
        void               *reserved;
    } u;
} TunerCapsV1;

/* TunerPlpList structure */
typedef struct TunerPlpList_cdi
{
    uint8_t  listSize;
    uint8_t  numPlps;
    uint8_t  numCommonPlps;
    uint8_t  *plpList;
} TunerPlpList;

/* TunerGetPerStats structure */
typedef struct TunerGetPerStats_cdi
{
    uint32_t  mode;
    union
    {
        TunerPerStats       stats;
        TunerPerStatsISDBT  *isdbtStats;
        uint8_t             reserved[16];
    } u;
} TunerGetPerStats;

/*  definitions. */
#define TUNER_ISDBT_SELECT_AC_NONE    (0x00U)
#define TUNER_ISDBT_SELECT_AC1        (0x01U)
#define TUNER_ISDBT_SELECT_AC2        (0x02U)


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == TUNER_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define TUNER_SUBSCRIBE_EVENTS             (int)CDI_IOW_I(CDI_FE_ID, (CDI_DEV_TUNER_BASE+0U))

/* int ioctl(int fd,
             int request == TUNER_GET_EVENTS,
             int *events);
*/
#define TUNER_GET_EVENTS                   (int)CDI_IOR_I(CDI_FE_ID, (CDI_DEV_TUNER_BASE+1U))

/* int ioctl(int fd,
             int request == TUNER_GET_CONNECTION_IDS,
             int *LNBids);
*/
#define TUNER_GET_CONNECTION_IDS           (int)CDI_IOR_I(CDI_FE_ID, (CDI_DEV_TUNER_BASE+2U))

/* int ioctl(int fd,
             int request == TUNER_GET_MODES,
             uint32_t *modes);
*/
#define TUNER_GET_MODES                    (int)CDI_IOR_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+3U), uint32_t)

/* int ioctl(int fd,
             int request == TUNER_GET_CAPS,
             TunerCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl TUNER_GET_CAPS
   is obsolete as of CDI [version 2] Issue 18
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define TUNER_GET_CAPS                     (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+4U), TunerCaps)

/* int ioctl(int fd,
             int request == TUNER_ATTACH_LNB,
             int lnbId);
*/
#define TUNER_ATTACH_LNB                   (int)CDI_IOW_I(CDI_FE_ID, (CDI_DEV_TUNER_BASE+5U))

/* int ioctl(int fd,
             int request == TUNER_TUNE,
             TunerTune *arg);
*/
#define TUNER_TUNE                         (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+6U), TunerTune)

/* int ioctl(int fd,
             int request == TUNER_GET_STATUS,
             TunerStatus *arg);
*/
#define TUNER_GET_STATUS                   (int)CDI_IOR_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+7U), TunerStatus)

/* int ioctl(int fd,
             int request == TUNER_GET_SCAN_CAPS,
             TunerScanCaps *arg);
*/
#define TUNER_GET_SCAN_CAPS                (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+8U), TunerScanCaps)

/* int ioctl(int fd,
             int request == TUNER_SCAN_TUNE,
             uint32_t *frequency);
*/
#define TUNER_SCAN_TUNE                    (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+9U), uint32_t)

/* int ioctl(int fd,
             int request == TUNER_SCAN_CONFIGURE,
             TunerScanConfigure *arg);
*/
#define TUNER_SCAN_CONFIGURE               (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+10U), TunerScanConfigure)

/* int ioctl(int fd,
             int request == TUNER_ABORT_SCAN);
*/
#define TUNER_ABORT_SCAN                   (int)CDI_IO(CDI_FE_ID, (CDI_DEV_TUNER_BASE+11U))

/* int ioctl(int fd,
             int request == TUNER_GET_CNR_CAPS,
             TunerCnrCaps *caps);
*/
#define TUNER_GET_CNR_CAPS                 (int)CDI_IOR_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+12U), TunerCnrCaps)

/* int ioctl(int fd,
             int request == TUNER_GET_CNR,
             uint16_t *cnr);
*/
#define TUNER_GET_CNR                      (int)CDI_IOR_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+13U), uint16_t)

/* int ioctl(int fd,
             int request == TUNER_GET_TPS,
             TunerTps *arg);
*/
#define TUNER_GET_TPS                      (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+14U), TunerTps)

/* int ioctl(int fd,
             int request == TUNER_SMATV_FIND_CARRIER,
             TunerSMATVFindCarrier *arg);
*/
#define TUNER_SMATV_FIND_CARRIER           (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+144U), TunerSMATVFindCarrier)

/* int ioctl(int fd,
             int request == TUNER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define TUNER_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+91U), uint32_t)

/* int ioctl(int fd,
             int request == TUNER_GET_CAPS_EX,
             TunerCapsEx *arg);
*/
#define TUNER_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+92U), TunerCapsEx)

/* int ioctl(int fd,
             int request == TUNER_GET_NUM_PLPS,
             uint8_t *arg);
*/
#define TUNER_GET_NUM_PLPS                 (int)CDI_IOR_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+93U), uint8_t)

/* int ioctl(int fd,
             int request == TUNER_GET_PLP_LIST,
             TunerPlpList *arg);
*/
#define TUNER_GET_PLP_LIST                 (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+94U), TunerPlpList)

/* int ioctl(int fd,
             int request == TUNER_GET_PER_STATS,
             TunerGetPerStats *arg);
*/
#define TUNER_GET_PER_STATS                (int)CDI_IORW_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+95U), TunerGetPerStats)

/* int ioctl(int fd,
             int request == TUNER_SCAN_GET_MODE,
             uint32_t *arg);
*/
#define TUNER_SCAN_GET_MODE                (int)CDI_IOR_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+96U), uint32_t)

/* int ioctl(int fd,
             int request == TUNER_RESET_MODE);
*/
#define TUNER_RESET_MODE                   (int)CDI_IO(CDI_FE_ID, (CDI_DEV_TUNER_BASE+97U))

/* int ioctl(int fd,
             int request == TUNER_ISDBT_AUX_CONTROL,
             uint8_t *acChannel);
*/
#define TUNER_ISDBT_AUX_CONTROL            (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+98U), uint8_t)

/* int ioctl(int fd,
             int request == TUNER_SET_BONDING_GROUP,
             uint32_t group);
*/
#define TUNER_SET_BONDING_GROUP            (int)CDI_IOW_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+99U), uint32_t)

/* int ioctl(int fd,
             int request == TUNER_CANCEL_BONDING_GROUP);
*/
#define TUNER_CANCEL_BONDING_GROUP         (int)CDI_IO(CDI_FE_ID, (CDI_DEV_TUNER_BASE+100U))

/* int ioctl(int fd,
             int request == TUNER_GET_PID_LIMIT,
             uint16_t *limit);
*/
#define TUNER_GET_PID_LIMIT                (int)CDI_IOR_T(CDI_FE_ID, (CDI_DEV_TUNER_BASE+101U), uint16_t)

#endif
/* End of File. */
