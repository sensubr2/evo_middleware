/*
Copyright ((c)) NDS Limited 2005-2017

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 7
*/

/*
FOS header file for the usb tuner helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XUSBTUNER_H__
#define __NDS_OSI_XUSBTUNER_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>

/* Definitions and types. */
/*  definitions. */
#define XUSB_TUNER_MAX_DEV_LENGTH    (64U)

/* XUSBTunerDeviceName structure */
typedef struct XUSBTunerDeviceName_cdi
{
    char      *name;
    uint32_t  length;
} XUSBTunerDeviceName;

/* Tuner Mode definitions. */
#define XUSB_TUNER_MODE_TER_DVB_T     (0x40000000U)
#define XUSB_TUNER_MODE_TER_DVB_T2    (0x20000000U)

/* Tuner FEC definitions. */
#define XUSB_TUNER_FEC_1_2     (0x00000010U)
#define XUSB_TUNER_FEC_3_5     (0x00000020U)
#define XUSB_TUNER_FEC_2_3     (0x00000040U)
#define XUSB_TUNER_FEC_3_4     (0x00000080U)
#define XUSB_TUNER_FEC_4_5     (0x00000100U)
#define XUSB_TUNER_FEC_5_6     (0x00000200U)
#define XUSB_TUNER_FEC_7_8     (0x00000800U)
#define XUSB_TUNER_FEC_AUTO    (0x80000000U)

/* Tuner Modulation definitions. */
#define XUSB_TUNER_MODULATION_16_QAM      (0x00000002U)
#define XUSB_TUNER_MODULATION_64_QAM      (0x00000008U)
#define XUSB_TUNER_MODULATION_256_QAM     (0x00000020U)
#define XUSB_TUNER_MODULATION_QAM_AUTO    (0x80000000U)

/* Tuner Modulation definitions. */
#define XUSB_TUNER_MODULATION_QPSK         (0x00000001U)
#define XUSB_TUNER_MODULATION_QPSK_AUTO    (0x80000000U)

/* USB Tuner Signal Status definitions. */
#define XUSB_TUNER_SIGNAL_NO_CARRIER    (0x00U)
#define XUSB_TUNER_SIGNAL_CARRIER       (0x01U)
#define XUSB_TUNER_SIGNAL_DEMOD         (0x02U)
#define XUSB_TUNER_SIGNAL_SYNC          (0x04U)

/* XUSBTunerModulation structure */
typedef struct XUSBTunerModulation_cdi
{
    uint32_t  qam;
    uint32_t  psk;
    uint32_t  res1;
    uint32_t  res2;
} XUSBTunerModulation;

/* Tuner Guard Interval definitions. */
#define XUSB_TUNER_GUARD_INTERVAL_1_4       (1U)
#define XUSB_TUNER_GUARD_INTERVAL_1_8       (2U)
#define XUSB_TUNER_GUARD_INTERVAL_1_16      (3U)
#define XUSB_TUNER_GUARD_INTERVAL_1_32      (4U)
#define XUSB_TUNER_GUARD_INTERVAL_1_128     (6U)
#define XUSB_TUNER_GUARD_INTERVAL_19_128    (7U)
#define XUSB_TUNER_GUARD_INTERVAL_19_256    (8U)
#define XUSB_TUNER_GUARD_INTERVAL_AUTO      (255U)

/* Tuner Transmission Mode definitions. */
#define XUSB_TUNER_TRANSMISSION_MODE_2K      (1U)
#define XUSB_TUNER_TRANSMISSION_MODE_8K      (2U)
#define XUSB_TUNER_TRANSMISSION_MODE_4K      (4U)
#define XUSB_TUNER_TRANSMISSION_MODE_1K      (8U)
#define XUSB_TUNER_TRANSMISSION_MODE_16K     (16U)
#define XUSB_TUNER_TRANSMISSION_MODE_32K     (32U)
#define XUSB_TUNER_TRANSMISSION_MODE_AUTO    (255U)

/* Tuner Bandwidth definitions. */
#define XUSB_TUNER_BANDWIDTH_6_MHZ    (1U)
#define XUSB_TUNER_BANDWIDTH_7_MHZ    (2U)
#define XUSB_TUNER_BANDWIDTH_8_MHZ    (3U)

/* Tuner Hierarchy definitions. */
#define XUSB_TUNER_HIERARCHY_NONE    (0U)
#define XUSB_TUNER_HIERARCHY_1       (1U)
#define XUSB_TUNER_HIERARCHY_2       (2U)
#define XUSB_TUNER_HIERARCHY_4       (4U)
#define XUSB_TUNER_HIERARCHY_AUTO    (255U)

/* XUSBTunerCapsDVBT structure */
typedef struct XUSBTunerCapsDVBT_cdi
{
    XUSBTunerModulation  modulations;
    uint32_t             frequencyMin;
    uint32_t             frequencyMax;
    uint32_t             codeRates;
    uint32_t             carrierLockTimeMax;
    uint8_t              signalStrengthMin;
    uint8_t              signalStrengthMax;
} XUSBTunerCapsDVBT;

/* XUSBTunerTuneDVBT structure */
typedef struct XUSBTunerTuneDVBT_cdi
{
    XUSBTunerModulation  modulation;
    uint32_t             frequency;
    uint32_t             codeRate;
    uint8_t              bandwidth;
    uint8_t              hierarchy;
    uint8_t              guardInterval;
    uint8_t              transmissionMode;
} XUSBTunerTuneDVBT;

/* XUSBTunerStatusDVBT structure */
typedef struct XUSBTunerStatusDVBT_cdi
{
    XUSBTunerModulation  modulation;
    uint32_t             frequency;
    uint32_t             symbolRate;
    uint32_t             codeRate;
    uint32_t             berWindow;
    uint32_t             berCount;
    uint8_t              signalStrength;
    uint8_t              signalStatus;
} XUSBTunerStatusDVBT;

/* Transmission Parameter Valid Flag definitions. */
#define XUSB_TUNER_TPS_DVBT_CONSTELLATION_VALID        (0x01U)
#define XUSB_TUNER_TPS_DVBT_HIERARCHY_VALID            (0x02U)
#define XUSB_TUNER_TPS_DVBT_GUARD_INTERVAL_VALID       (0x04U)
#define XUSB_TUNER_TPS_DVBT_HP_CODE_RATE_VALID         (0x08U)
#define XUSB_TUNER_TPS_DVBT_LP_CODE_RATE_VALID         (0x10U)
#define XUSB_TUNER_TPS_DVBT_TRANSMISSION_MODE_VALID    (0x20U)
#define XUSB_TUNER_TPS_DVBT_CELL_IDENT_VALID           (0x40U)

/* XUSBTunerTpsDVBT structure */
typedef struct XUSBTunerTpsDVBT_cdi
{
    uint8_t              validFlags;
    XUSBTunerModulation  constellation;
    uint8_t              hierarchy;
    uint8_t              guardInterval;
    uint32_t             hpCodeRate;
    uint32_t             lpCodeRate;
    uint8_t              transmissionMode;
    uint16_t             cellIdentification;
} XUSBTunerTpsDVBT;

/* Signal Bandwidth definitions. */
#define XUSB_TUNER_BW_DVBT2_8_MHZ      (1U)
#define XUSB_TUNER_BW_DVBT2_7_MHZ      (2U)
#define XUSB_TUNER_BW_DVBT2_6_MHZ      (4U)
#define XUSB_TUNER_BW_DVBT2_5_MHZ      (8U)
#define XUSB_TUNER_BW_DVBT2_10_MHZ     (16U)
#define XUSB_TUNER_BW_DVBT2_1_7_MHZ    (32U)
#define XUSB_TUNER_BW_DVBT2_AUTO       (255U)

/* Valid Flag definitions. */
#define XUSB_TUNER_DVBT2_VALID_PLP_RATE              (0x0001U)
#define XUSB_TUNER_DVBT2_VALID_SPATIAL_MUX           (0x0002U)
#define XUSB_TUNER_DVBT2_VALID_GUARD                 (0x0004U)
#define XUSB_TUNER_DVBT2_VALID_TMODE                 (0x0008U)
#define XUSB_TUNER_DVBT2_VALID_PAPR                  (0x0010U)
#define XUSB_TUNER_DVBT2_VALID_PILOT_PATTERN         (0x0020U)
#define XUSB_TUNER_DVBT2_VALID_EXT_CARRIER           (0x0040U)
#define XUSB_TUNER_DVBT2_VALID_CONSTELLATION         (0x0080U)
#define XUSB_TUNER_DVBT2_VALID_PLP_TYPE              (0x0100U)
#define XUSB_TUNER_DVBT2_VALID_PLP_ID                (0x0200U)
#define XUSB_TUNER_DVBT2_VALID_FRAME_LENGTH          (0x0400U)
#define XUSB_TUNER_DVBT2_VALID_FEF_PRESENT           (0x0800U)
#define XUSB_TUNER_DVBT2_VALID_FEF_LENGTH            (0x1000U)
#define XUSB_TUNER_DVBT2_VALID_SPECTRUM_INVERSION    (0x2000U)
#define XUSB_TUNER_DVBT2_VALID_CELL_ID               (0x4000U)
#define XUSB_TUNER_DVBT2_VALID_SYSTEM_ID             (0x8000U)

/* Spatial Multiplexing definitions. */
#define XUSB_TUNER_DVBT2_SPATIAL_SISO    (0x01U)
#define XUSB_TUNER_DVBT2_SPATIAL_MISO    (0x02U)

/* Peak Average Power Reduction definitions. */
#define XUSB_TUNER_DVBT2_PAPR_DISABLED    (0x01U)
#define XUSB_TUNER_DVBT2_PAPR_ACE         (0x02U)
#define XUSB_TUNER_DVBT2_PAPR_TR          (0x03U)
#define XUSB_TUNER_DVBT2_PAPR_ACE_TR      (0x04U)

/* Pilot Pattern definitions. */
#define XUSB_TUNER_DVBT2_PILOT_PP1    (0x01U)
#define XUSB_TUNER_DVBT2_PILOT_PP2    (0x02U)
#define XUSB_TUNER_DVBT2_PILOT_PP3    (0x03U)
#define XUSB_TUNER_DVBT2_PILOT_PP4    (0x04U)
#define XUSB_TUNER_DVBT2_PILOT_PP5    (0x05U)
#define XUSB_TUNER_DVBT2_PILOT_PP6    (0x06U)
#define XUSB_TUNER_DVBT2_PILOT_PP7    (0x07U)
#define XUSB_TUNER_DVBT2_PILOT_PP8    (0x08U)

/*  definitions. */
#define XUSB_TUNER_DVBT2_CARRIER_NORMAL    (0x01U)
#define XUSB_TUNER_DVBT2_CARRIER_EXT       (0x02U)

/* Constellation Rotation definitions. */
#define XUSB_TUNER_DVBT2_CONSTELLATION_NORMAL     (0x01U)
#define XUSB_TUNER_DVBT2_CONSTELLATION_ROTATED    (0x02U)

/* PLP Type definitions. */
#define XUSB_TUNER_DVBT2_PLP_MODE_A           (0x01U)
#define XUSB_TUNER_DVBT2_PLP_TYPE_1           (0x02U)
#define XUSB_TUNER_DVBT2_PLP_TYPE_2           (0x03U)
#define XUSB_TUNER_DVBT2_PLP_TYPE_1_COMMON    (0x04U)
#define XUSB_TUNER_DVBT2_PLP_TYPE_2_COMMON    (0x05U)

/* Spectrum Inversion definitions. */
#define XUSB_TUNER_INVERSION_OFF     (1U)
#define XUSB_TUNER_INVERSION_ON      (2U)
#define XUSB_TUNER_INVERSION_AUTO    (255U)

/* XUSBTunerCapsDVBT2 structure */
typedef struct XUSBTunerCapsDVBT2_cdi
{
    uint32_t  frequencyMin;
    uint32_t  frequencyMax;
    uint32_t  carrierLockTimeMax;
    uint8_t   bandwidths;
    uint8_t   signalStrengthMin;
    uint8_t   signalStrengthMax;
} XUSBTunerCapsDVBT2;

/* XUSBTunerTuneMandatoryDVBT2 structure */
typedef struct XUSBTunerTuneMandatoryDVBT2_cdi
{
    uint32_t  frequency;
    uint8_t   bandwidth;
} XUSBTunerTuneMandatoryDVBT2;

/* XUSBTunerTuneDiscretionaryDVBT2 structure */
typedef struct XUSBTunerTuneDiscretionaryDVBT2_cdi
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
} XUSBTunerTuneDiscretionaryDVBT2;

/* Tuning Request Type definitions. */
#define XUSB_TUNER_TUNE_REQUEST_L1      (1U)
#define XUSB_TUNER_TUNE_REQUEST_PLP     (2U)
#define XUSB_TUNER_TUNE_REQUEST_FULL    (3U)

/* XUSBTunerTuneDVBT2 structure */
typedef struct XUSBTunerTuneDVBT2_cdi
{
    uint8_t                          requestType;
    uint8_t                          plp;
    XUSBTunerTuneMandatoryDVBT2      *mandatory;
    XUSBTunerTuneDiscretionaryDVBT2  *discretionary;
} XUSBTunerTuneDVBT2;

/* Tuner Status Flag definitions. */
#define XUSB_TUNER_STATUS_DVBT2_FREQUENCY    (0x01U)
#define XUSB_TUNER_STATUS_DVBT2_BER          (0x02U)
#define XUSB_TUNER_STATUS_DVBT2_SSI          (0x04U)
#define XUSB_TUNER_STATUS_DVBT2_INV          (0x08U)

/* XUSBTunerStatusDVBT2 structure */
typedef struct XUSBTunerStatusDVBT2_cdi
{
    uint32_t  flags;
    uint32_t  frequency;
    uint32_t  berWindow;
    uint32_t  berCount;
    uint8_t   signalStrength;
    uint8_t   spectrumInversion;
    uint8_t   signalStatus;
} XUSBTunerStatusDVBT2;

/* TPS Selection definitions. */
#define XUSB_TUNER_TPS_TYPE_DVBT2_BASIC    (0x01U)

/* XUSBTunerTpsBasicDVBT2 structure */
typedef struct XUSBTunerTpsBasicDVBT2_cdi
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
} XUSBTunerTpsBasicDVBT2;

/* XUSBTunerTpsDVBT2 structure */
typedef struct XUSBTunerTpsDVBT2_cdi
{
    uint8_t  tpsType;
    union
    {
        XUSBTunerTpsBasicDVBT2  basic;
        uint8_t                 reserved[28];
    } u;
} XUSBTunerTpsDVBT2;

int32_t xusb_tuner_initialise(const int priority);

void xusb_tuner_terminate(void);

/* Packet Alignment Feature definitions. */
#define XUSB_TUNER_FEATURE_PACKET_NON_ALIGN    (0x00000001U)

void xusb_tuner_get_features(uint32_t *features);

/* USB Tuner Event definitions. */
#define XUSB_TUNER_EVENT_CARRIER_LOCKED      (0x00000001U)
#define XUSB_TUNER_EVENT_CARRIER_UNLOCKED    (0x00000002U)
#define XUSB_TUNER_EVENT_DEMOD_LOCKED        (0x00000004U)
#define XUSB_TUNER_EVENT_DEMOD_UNLOCKED      (0x00000008U)
#define XUSB_TUNER_EVENT_SYNC_LOCKED         (0x00000010U)
#define XUSB_TUNER_EVENT_SYNC_UNLOCKED       (0x00000020U)
#define XUSB_TUNER_EVENT_NO_SIGNAL           (0x00000100U)

int xusb_tuner_subscribe_events(int fd,
                                int eventMask);

int xusb_tuner_get_events(int fd,
                          int *events);

int xusb_tuner_open(XUSBTunerDeviceName device);

int xusb_tuner_close(int fd);

int xusb_tuner_get_modes(int fd,
                         uint32_t *modes);

/* Capabilities Versions definitions. */
#define XUSB_TUNER_CAP_V0    (0x00000001U)

int xusb_tuner_get_caps_ex_versions(int fd,
                                    uint32_t *versions);

/* XUSBTunerCapsEx structure */
typedef struct XUSBTunerCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} XUSBTunerCapsEx;

/* XUSBTunerCapsV0 structure */
typedef struct XUSBTunerCapsV0_cdi
{
    uint32_t  mode;
    union
    {
        XUSBTunerCapsDVBT   dvbt;
        XUSBTunerCapsDVBT2  dvbt2;
        uint8_t             reserved[128];
    } u;
} XUSBTunerCapsV0;

int xusb_tuner_get_caps_ex(int fd,
                           XUSBTunerCapsEx *capability);

/* XUSBTunerTune structure */
typedef struct XUSBTunerTune_cdi
{
    uint32_t  mode;
    union
    {
        XUSBTunerTuneDVBT   dvbt;
        XUSBTunerTuneDVBT2  dvbt2;
        uint8_t             reserved[128];
    } u;
} XUSBTunerTune;

int xusb_tuner_tune(int fd,
                    XUSBTunerTune *arg);

/* XUSBTunerStatus structure */
typedef struct XUSBTunerStatus_cdi
{
    uint32_t  mode;
    union
    {
        XUSBTunerStatusDVBT   dvbt;
        XUSBTunerStatusDVBT2  dvbt2;
        uint8_t               reserved[128];
    } u;
} XUSBTunerStatus;

int xusb_tuner_get_status(int fd,
                          XUSBTunerStatus *arg);

/* XUSBTunerCnrCaps structure */
typedef struct XUSBTunerCnrCaps_cdi
{
    uint32_t  cnrMin;
    uint32_t  cnrMax;
    uint32_t  cnrDelay;
    uint8_t   cnrSteps;
} XUSBTunerCnrCaps;

int xusb_tuner_get_cnr_caps(int fd,
                            XUSBTunerCnrCaps *caps);

int xusb_tuner_get_cnr(int fd,
                       uint16_t *cnr);

/* XUSBTunerTps structure */
typedef struct XUSBTunerTps_cdi
{
    uint32_t  mode;
    union
    {
        XUSBTunerTpsDVBT   dvbt;
        XUSBTunerTpsDVBT2  dvbt2;
        uint8_t            reserved[80];
    } u;
} XUSBTunerTps;

int xusb_tuner_get_tps(int fd,
                       XUSBTunerTps *tps);

int xusb_tuner_get_num_plps(int fd,
                            uint8_t *plpCount);

/* XUSBTunerPlpList structure */
typedef struct XUSBTunerPlpList_cdi
{
    uint8_t  listSize;
    uint8_t  numPlps;
    uint8_t  numCommonPlps;
    uint8_t  *plpList;
} XUSBTunerPlpList;

int xusb_tuner_get_plp_list(int fd,
                            XUSBTunerPlpList *arg);

/* XUSBTunerChunkDescriptor structure */
typedef struct XUSBTunerChunkDescriptor_cdi
{
    uint32_t  length;
    uint8_t   *buffer;
} XUSBTunerChunkDescriptor;

int xusb_tuner_get_buffer_size(int fd,
                               uint32_t *tsBufferSize);

typedef void (*USB_TUNER_DATA_XFER_FN)(int, uint32_t, uint32_t, XUSBTunerChunkDescriptor *);

int xusb_tuner_configure(int fd,
                         uint32_t alignment,
                         void *tsBuffer,
                         USB_TUNER_DATA_XFER_FN fn,
                         uint32_t *jitter);

void xusb_tuner_transfer_complete(int fd,
                                  uint32_t chunkListID);

void xusb_tuner_transfer_stop(int fd);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XUSBTUNER_H__ */
/* End of File. */
