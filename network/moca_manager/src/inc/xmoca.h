/*
Copyright ((c)) NDS Limited 2005-2016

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
FOS Helper Issue 3
*/

/*
FOS header file for the general helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_XMOCA_H__
#define __NDS_XMOCA_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <net/if.h>

/* Definitions and types. */
/*  definitions. */
#define XMOCA_GUID_LENGTH    (8U)

typedef uint8_t XMoCAGuid[XMOCA_GUID_LENGTH];

/* MoCA Version definitions. */
#define XMOCA_SPEC_VERSION_1_0    (0x00000001U)
#define XMOCA_SPEC_VERSION_1_1    (0x00000002U)
#define XMOCA_SPEC_VERSION_2_0    (0x00000003U)

/*  definitions. */
#define MAX_MOCA_NODES    (0x00000010U)

/* MoCA Channel Frequency definitions. */
#define XMOCA_CHANNEL_FREQUENCY_AUTO       (0x00000001U)
#define XMOCA_CHANNEL_FREQUENCY_875MHZ     (0x00000002U)
#define XMOCA_CHANNEL_FREQUENCY_900MHZ     (0x00000004U)
#define XMOCA_CHANNEL_FREQUENCY_925MHZ     (0x00000008U)
#define XMOCA_CHANNEL_FREQUENCY_950MHZ     (0x00000010U)
#define XMOCA_CHANNEL_FREQUENCY_975MHZ     (0x00000020U)
#define XMOCA_CHANNEL_FREQUENCY_1000MHZ    (0x00000040U)
#define XMOCA_CHANNEL_FREQUENCY_1150MHZ    (0x00000080U)
#define XMOCA_CHANNEL_FREQUENCY_1200MHZ    (0x00000100U)
#define XMOCA_CHANNEL_FREQUENCY_1250MHZ    (0x00000200U)
#define XMOCA_CHANNEL_FREQUENCY_1300MHZ    (0x00000400U)
#define XMOCA_CHANNEL_FREQUENCY_1350MHZ    (0x00000800U)
#define XMOCA_CHANNEL_FREQUENCY_1400MHZ    (0x00001000U)
#define XMOCA_CHANNEL_FREQUENCY_1450MHZ    (0x00002000U)
#define XMOCA_CHANNEL_FREQUENCY_1500MHZ    (0x00004000U)
#define XMOCA_CHANNEL_FREQUENCY_500MHZ     (0x00008000U)
#define XMOCA_CHANNEL_FREQUENCY_525MHZ     (0x00010000U)
#define XMOCA_CHANNEL_FREQUENCY_550MHZ     (0x00020000U)
#define XMOCA_CHANNEL_FREQUENCY_575MHZ     (0x00040000U)
#define XMOCA_CHANNEL_FREQUENCY_600MHZ     (0x00080000U)
#define XMOCA_CHANNEL_FREQUENCY_625MHZ     (0x10000000U)
#define XMOCA_CHANNEL_FREQUENCY_675MHZ     (0x00100000U)
#define XMOCA_CHANNEL_FREQUENCY_700MHZ     (0x00200000U)
#define XMOCA_CHANNEL_FREQUENCY_725MHZ     (0x00400000U)
#define XMOCA_CHANNEL_FREQUENCY_750MHZ     (0x00800000U)
#define XMOCA_CHANNEL_FREQUENCY_775MHZ     (0x01000000U)
#define XMOCA_CHANNEL_FREQUENCY_800MHZ     (0x02000000U)
#define XMOCA_CHANNEL_FREQUENCY_825MHZ     (0x04000000U)
#define XMOCA_CHANNEL_FREQUENCY_850MHZ     (0x08000000U)

/* MoCA Operating Band definitions. */
#define XMOCA_FREQUENCY_BAND_A         (0x00000001U)
#define XMOCA_FREQUENCY_BAND_B         (0x00000002U)
#define XMOCA_FREQUENCY_BAND_C1        (0x00000004U)
#define XMOCA_FREQUENCY_BAND_C2        (0x00000008U)
#define XMOCA_FREQUENCY_BAND_D         (0x00000010U)
#define XMOCA_FREQUENCY_BAND_E         (0x00000020U)
#define XMOCA_FREQUENCY_BAND_C3        (0x00000040U)
#define XMOCA_FREQUENCY_BAND_C4        (0x00000080U)
#define XMOCA_FREQUENCY_BAND_F         (0x00000100U)
#define XMOCA_FREQUENCY_BAND_D_LOW     (0x00000200U)
#define XMOCA_FREQUENCY_BAND_D_HIGH    (0x00000400U)
#define XMOCA_FREQUENCY_BAND_D_PLUS    (0x00000800U)
#define XMOCA_FREQUENCY_BAND_E_PLUS    (0x00001000U)

/* Beacon Backoff definitions. */
#define XMOCA_BEACON_BACKOFF_NONE    (0x00000000U)
#define XMOCA_BEACON_BACKOFF_3DB     (0x00000001U)
#define XMOCA_BEACON_BACKOFF_6DB     (0x00000002U)
#define XMOCA_BEACON_BACKOFF_9DB     (0x00000004U)
#define XMOCA_BEACON_BACKOFF_12DB    (0x00000008U)
#define XMOCA_BEACON_BACKOFF_15DB    (0x00000010U)

typedef char XMoCAIfName[IF_NAMESIZE];

/* MoCA Interface State definitions. */
#define XMOCA_INTERFACE_STATE_LINK_UP           (0x00000001U)
#define XMOCA_INTERFACE_STATE_LINK_DOWN         (0x00000002U)
#define XMOCA_INTERFACE_STATE_LINK_SEARCHING    (0x00000003U)
#define XMOCA_INTERFACE_STATE_LINK_CLOSING      (0x00000004U)
#define XMOCA_INTERFACE_STATE_LINK_RESETTING    (0x00000005U)
#define XMOCA_INTERFACE_STATE_LINK_IDLE         (0x00000006U)
#define XMOCA_INTERFACE_STATE_LINK_STANDBY      (0x00000007U)
#define XMOCA_INTERFACE_STATE_LINK_SLEEP        (0x00000008U)

/* Software String Length definitions. */
#define XMOCA_SOFTWARE_STRING_LENGTH    (25U)

/* XMoCA1xProfile structure */
typedef struct XMoCA1xProfile_cdi
{
    uint32_t  scMod[32];
} XMoCA1xProfile;

typedef XMoCA1xProfile XMoCABroadcastProfile;

typedef XMoCA1xProfile XMoCAModulationProfile;

/* XMoCA20Profile structure */
typedef struct XMoCA20Profile_cdi
{
    uint32_t  scMod[64];
} XMoCA20Profile;

typedef XMoCA20Profile XMoCA20BroadcastProfile;

typedef XMoCA20Profile XMoCA20ModulationProfile;

/* XMoCAFlowId structure */
typedef struct XMoCAFlowId_cdi
{
    uint8_t  flowId[6];
} XMoCAFlowId;

/* MoCA Device Capability Version definitions. */
#define XMOCA_CAP_V0    (0x00000001U)
#define XMOCA_CAP_V1    (0x00000002U)

int32_t xmoca_initialise(void);

void xmoca_terminate(void);

int32_t xmoca_get_caps_ex_versions(const XMoCAIfName ifName,
                                   uint32_t * const version);

/* XMoCACapsEx structure */
typedef struct XMoCACapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} XMoCACapsEx;

/* String Length definitions. */
#define XMOCA_VENDOR_STRING_LENGTH      (25U)
#define XMOCA_HARDWARE_STRING_LENGTH    (25U)

/* MoCA Capability Bit definitions. */
#define XMOCA_FEATURE_NC_SUPPORTED              (0x00000001U)
#define XMOCA_FEATURE_BEACON_POWER_CONTROL      (0x00000002U)
#define XMOCA_FEATURE_QAM_256_CONSTELLATION     (0x00000004U)
#define XMOCA_FEATURE_QAM_1024_CONSTELLATION    (0x00100000U)
#define XMOCA_FEATURE_MANAGED_DEV               (0x00000008U)
#define XMOCA_FEATURE_OSP_DEV                   (0x00000010U)
#define XMOCA_FEATURE_NON_OSP_DEV               (0x00000020U)
#define XMOCA_FEATURE_OSP_TURBO_DEV             (0x00008000U)
#define XMOCA_FEATURE_INTERMEDIATE_DEV          (0x00000040U)
#define XMOCA_FEATURE_AUTO_RECONNECT            (0x00000080U)
#define XMOCA_FEATURE_HANDOFF_ON_DISABLE        (0x00000100U)
#define XMOCA_FEATURE_L2ME_SUPPORTED            (0x00000200U)
#define XMOCA_FEATURE_BAD_CRC_TOTAL             (0x00000800U)
#define XMOCA_FEATURE_WAKE_ON_BEACON            (0x00001000U)
#define XMOCA_FEATURE_SEARCH_MAY_HALT           (0x00002000U)
#define XMOCA_FEATURE_ADMISSION_FAILURE         (0x00004000U)
#define XMOCA_FEATURE_PROFILE_A                 (0x00010000U)
#define XMOCA_FEATURE_PROFILE_B                 (0x00020000U)
#define XMOCA_FEATURE_PROFILE_C                 (0x00040000U)
#define XMOCA_FEATURE_CONCATENATED              (0x00080000U)
#define XMOCA_FEATURE_802_1AVB                  (0x00200000U)
/* Obsolete:
	The following definition for XMOCA_FEATURE_L2ME_MULTIPLE is obsolete
	as of Issue 3.
	The definition may be removed in a future version 
	of the specification and from this header file.
*/
#define XMOCA_FEATURE_L2ME_MULTIPLE             (0x00000400U)

/* XMoCACapsV0 structure */
typedef struct XMoCACapsV0_cdi
{
    uint32_t  supportedMoCAVersion;
    uint32_t  supportedBands;
    uint32_t  features;
    uint8_t   vendor[XMOCA_VENDOR_STRING_LENGTH];
    uint8_t   hwRevision[XMOCA_HARDWARE_STRING_LENGTH];
} XMoCACapsV0;

/* XMoCACapsV1 structure */
typedef struct XMoCACapsV1_cdi
{
    uint32_t  supportedMoCAVersion;
    uint32_t  supportedBands;
    uint32_t  basicFeatures;
    uint32_t  managedFeatures;
    uint32_t  pqosFeatures;
    uint8_t   vendor[XMOCA_VENDOR_STRING_LENGTH];
    uint8_t   hwRevision[XMOCA_HARDWARE_STRING_LENGTH];
} XMoCACapsV1;

int32_t xmoca_get_caps_ex(const XMoCAIfName ifName,
                          XMoCACapsEx * const capabilities);

/* API Event definitions. */
#define XMOCA_EVENT_NODE_JOINED                 (0x00000001U)
#define XMOCA_EVENT_NODE_DROPPED                (0x00000002U)
#define XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED    (0x00000010U)
#define XMOCA_EVENT_NETWORK_NC_HANDOFF          (0x00000040U)
#define XMOCA_EVENT_NETWORK_RESET               (0x00000080U)
#define XMOCA_EVENT_RESET_FAILED                (0x00000100U)
#define XMOCA_EVENT_ADMISSION_FAILED_PWD        (0x00000800U)
#define XMOCA_EVENT_ADMISSION_FAILED_TURBO      (0x00001000U)
#define XMOCA_EVENT_SEARCH_FAILED               (0x00002000U)
#define XMOCA_EVENT_L2ME_SUCCESS                (0x00000200U)
#define XMOCA_EVENT_L2ME_FAILED                 (0x00000400U)
#define XMOCA_EVENT_POWER_STATE_UP              (0x00008000U)
#define XMOCA_EVENT_POWER_STATE_DOWN            (0x00010000U)
#define XMOCA_EVENT_POWER_STATE_WAKEUP          (0x00020000U)
#define XMOCA_EVENT_POWER_STATE_FAIL            (0x00040000U)

int xmoca_open_event_queue(uint8_t queueLength);

void xmoca_close_event_queue(const int fd);

int32_t xmoca_subscribe_events(const int fd,
                               const uint32_t events);

/* XMoCAEvent structure */
typedef struct XMoCAEvent_cdi
{
    uint32_t     event;
    XMoCAIfName  ifName;
} XMoCAEvent;

int32_t xmoca_get_event(const int fd,
                        XMoCAEvent * const event);

/* Device Type Option definitions. */
#define XMOCA_DEVICE_NORMAL    (0x00000001U)
#define XMOCA_DEVICE_OSP       (0x00000002U)
#define XMOCA_DEVICE_TURBO     (0x00000003U)

/* MoCA Password Length definitions. */
#define XMOCA_PRIVACY_MAX_PASSWORD_LENGTH    (17U)

/* XMoCAConfig structure */
typedef struct XMoCAConfig_cdi
{
    uint32_t  deviceType;
    uint32_t  channelFrequency;
    uint32_t  isSingleChannel;
    uint32_t  operatingBand;
    uint32_t  beaconChannel;
    uint32_t  isPreferredNC;
    uint32_t  enableBridging;
    uint32_t  passwordLength;
    uint8_t   password[XMOCA_PRIVACY_MAX_PASSWORD_LENGTH];
    uint32_t   txBeaconPowerLevel;
    uint32_t  tabooStart;
    uint32_t  tabooMask;
} XMoCAConfig;

int32_t xmoca_configure(const XMoCAIfName ifName,
                        const XMoCAConfig *config);

/* XMoCAStatus structure */
typedef struct XMoCAStatus_cdi
{
    uint8_t   interfaceState;
    uint8_t   isNC;
    uint8_t   failedAdmissions;
    uint32_t  currentFrequency;
} XMoCAStatus;

int32_t xmoca_get_status(const XMoCAIfName ifName,
                         XMoCAStatus * const status);

int32_t xmoca_enable(const XMoCAIfName ifName);

int32_t xmoca_disable(const XMoCAIfName ifName);

/* Protocol Data Unit Aggregation definitions. */
#define XMOCA_AGGREGATION_BYTES_NONE    (0x00U)
#define XMOCA_AGGREGATION_BYTES_12KB    (0x01U)
#define XMOCA_AGGREGATION_BYTES_16KB    (0x02U)
#define XMOCA_AGGREGATION_BYTES_24KB    (0x03U)
#define XMOCA_AGGREGATION_BYTES_32KB    (0x04U)
#define XMOCA_AGGREGATION_BYTES_48KB    (0x05U)
#define XMOCA_AGGREGATION_BYTES_64KB    (0x06U)

/* Managed Data Type definitions. */
#define XMOCA_MANAGED_STATS_PHY             (0x00000001U)
#define XMOCA_MANAGED_MAC_CTRL              (0x00000002U)
#define XMOCA_MANAGED_PHY_CTRL_1            (0x00000004U)
#define XMOCA_MANAGED_PHY_CTRL_2            (0x00000008U)
#define XMOCA_MANAGED_PHY_CTRL_3            (0x00000010U)
#define XMOCA_MANAGED_PHY_CTRL_4            (0x00000020U)
#define XMOCA_MANAGED_PHY_STATUS            (0x00000040U)
#define XMOCA_MANAGED_TPC_READ              (0x00000080U)
#define XMOCA_MANAGED_TPC_WRITE             (0x00000100U)
#define XMOCA_MANAGED_AVB_ENABLE            (0x00000200U)
#define XMOCA_MANAGED_PRIVACY_READ          (0x00000400U)
#define XMOCA_MANAGED_UPF_RETRANS_READ      (0x00000800U)
#define XMOCA_MANAGED_UPF_RETRANS_WRITE     (0x00001000U)
#define XMOCA_MANAGED_PER_READ              (0x00002000U)
#define XMOCA_MANAGED_PER_WRITE             (0x00004000U)
#define XMOCA_MANAGED_QOS_POLICING_READ     (0x00008000U)
#define XMOCA_MANAGED_QOS_POLICING_WRITE    (0x00010000U)
#define XMOCA_MANAGED_TLP_READ              (0x00020000U)
#define XMOCA_MANAGED_TLP_WRITE             (0x00040000U)
#define XMOCA_MANAGED_MR_SEQUENCE_READ      (0x00080000U)
#define XMOCA_MANAGED_MR_SEQUENCE_WRITE     (0x00100000U)
#define XMOCA_MANAGED_AGGREGATION_READ      (0x00200000U)

/* XMoCAPhyStats structure */
typedef struct XMoCAPhyStats_cdi
{
    uint32_t  txPktCount;
    uint32_t  rxPktCount;
    uint32_t  totalErrPkts;
    uint32_t  errPktCount[MAX_MOCA_NODES];
} XMoCAPhyStats;

/* XMoCAMacCtrl structure */
typedef struct XMoCAMacCtrl_cdi
{
    XMoCAGuid  nodeGuid[MAX_MOCA_NODES];
} XMoCAMacCtrl;

/* XMoCAPhyCtrl_1 structure */
typedef struct XMoCAPhyCtrl_1_cdi
{
    uint32_t               qam256Flag;
    uint32_t               tabooStart;
    uint32_t               tabooMask;
    XMoCABroadcastProfile  broadcastProfile;
    uint32_t               beaconBackoff;
} XMoCAPhyCtrl_1;

/* XMoCAPhyCtrlNodeInfo structure */
typedef struct XMoCAPhyCtrlNodeInfo_cdi
{
    XMoCAModulationProfile  modulationProfile;
    int8_t                  estimatedRxLevel;
    uint32_t                txPowerReduction;
} XMoCAPhyCtrlNodeInfo;

/* XMoCAPhyCtrl_2 structure */
typedef struct XMoCAPhyCtrl_2_cdi
{
    uint8_t               nodeId;
    XMoCAPhyCtrlNodeInfo  phyInfo;
} XMoCAPhyCtrl_2;

/* XMoCAPhyCtrl_3 structure */
typedef struct XMoCAPhyCtrl_3_cdi
{
    uint8_t                  nodeId;
    int32_t                  txPower;
    XMoCA20BroadcastProfile  bcProfile;
    uint8_t                  swRevision[XMOCA_SOFTWARE_STRING_LENGTH];
} XMoCAPhyCtrl_3;

/* XMoCAPhyCtrl_4 structure */
typedef struct XMoCAPhyCtrl_4_cdi
{
    uint8_t                   nodeId;
    int8_t                    rxPower;
    uint8_t                   txBackoff;
    XMoCA20ModulationProfile  txProfile;
    uint8_t                   isRxQam1024;
} XMoCAPhyCtrl_4;

/* XMoCAPhyStatus structure */
typedef struct XMoCAPhyStatus_cdi
{
    uint8_t  channelNumber;
    uint8_t  primaryOffset;
    uint8_t  secondaryOffset;
} XMoCAPhyStatus;

/* XMoCAMacUpfCtrl structure */
typedef struct XMoCAMacUpfCtrl_cdi
{
    uint8_t      flowCount;
    XMoCAFlowId  *flows;
} XMoCAMacUpfCtrl;

/* XMoCAPhyTlp structure */
typedef struct XMoCAPhyTlp_cdi
{
    uint8_t  minTlp;
    uint8_t  maxTlp;
} XMoCAPhyTlp;

/* XMoCAAggregation structure */
typedef struct XMoCAAggregation_cdi
{
    uint8_t  pdu;
    uint8_t  bytes;
} XMoCAAggregation;

/* XMoCAManagedInfo structure */
typedef struct XMoCAManagedInfo_cdi
{
    union
    {
        XMoCAPhyStats     phyStats;
        XMoCAMacCtrl      macCtrl;
        XMoCAPhyCtrl_1    phyCtrl1;
        XMoCAPhyCtrl_2    phyCtrl2;
        XMoCAPhyCtrl_3    phyCtrl3;
        XMoCAPhyCtrl_4    phyCtrl4;
        XMoCAPhyStatus    phyStatus;
        XMoCAGuid         avbDmn;
        uint8_t           privacy;
        XMoCAMacUpfCtrl   retrans;
        uint8_t           perMode;
        uint8_t           tpcCtrl;
        uint8_t           qosPolicing;
        XMoCAPhyTlp       tlpMinMax;
        uint16_t          seqNum;
        XMoCAAggregation  aggregation;
        uint8_t           reserved[100];
    } u;
} XMoCAManagedInfo;

/* Query definitions. */

/* Obsolete:
   The following definitions for Query (XMOCA_L2ME_FMR_QUERY*)
   are obsolete as of Issue 3.
   The definition may be removed in a future version of this specification
   and from this header file.
*/
#define XMOCA_L2ME_FMR_QUERY    (XMOCA_L2ME_FMR_QUERY_1_X)

/* L2ME Transaction definitions. */
#define XMOCA_L2ME_FMR_QUERY_1_X          (0x00000001U)
#define XMOCA_L2ME_FMR_QUERY_2_0          (0x00000002U)
#define XMOCA_L2ME_RESET_REQUEST          (0x00000004U)
#define XMOCA_L2ME_PQOS_CREATE_REQUEST    (0x00000008U)
#define XMOCA_L2ME_PQOS_UPDATE_REQUEST    (0x00000010U)
#define XMOCA_L2ME_PQOS_QUERY_REQUEST     (0x00000020U)

/* XMoCAL2meNodeFmr structure */
typedef struct XMoCAL2meNodeFmr_cdi
{
    uint16_t  ofdmb;
    uint8_t   gap;
} XMoCAL2meNodeFmr;

/* XMoCAL2meFmrResult structure */
typedef struct XMoCAL2meFmrResult_cdi
{
    XMoCAL2meNodeFmr  nodeFmr[MAX_MOCA_NODES];
} XMoCAL2meFmrResult;

/* XMoCAL2meFmrNodeResult structure */
typedef struct XMoCAL2meFmrNodeResult_cdi
{
    struct
    {
        uint8_t   gapNper;
        uint8_t   gapVlper;
        uint16_t  ofdmbNper;
        uint16_t  ofdmbVler;
    } rxNode[MAX_MOCA_NODES];
    uint8_t   gapGcd;
    uint16_t  ofdmbGcd;
} XMoCAL2meFmrNodeResult;

/* XMoCAL2meFmrNodeResult20 structure */
typedef struct XMoCAL2meFmrNodeResult20_cdi
{
    XMoCAL2meFmrNodeResult  txNodeData[MAX_MOCA_NODES];
} XMoCAL2meFmrNodeResult20;

/* PQoS Flow Destination Type definitions. */
#define XMOCA_L2ME_PQOS_DESTINATION_UNICAST      (0x01U)
#define XMOCA_L2ME_PQOS_DESTINATION_MULTICAST    (0x02U)
#define XMOCA_L2ME_PQOS_DESTINATION_BROADCAST    (0x03U)

/* PQoS Flow Protocol Type definitions. */
#define XMOCA_L2ME_PQOS_PROTOCOL_UNSPECIFIED    (0x00U)
#define XMOCA_L2ME_PQOS_PROTOCOL_UDP            (0x01U)
#define XMOCA_L2ME_PQOS_PROTOCOL_TCP            (0x02U)
#define XMOCA_L2ME_PQOS_PROTOCOL_RTP            (0x03U)
#define XMOCA_L2ME_PQOS_PROTOCOL_MPEG2          (0x04U)
#define XMOCA_L2ME_PQOS_PROTOCOL_HTTP           (0x05U)

/* PQoS Flow Ingress Classification Rule Type definitions. */
#define XMOCA_L2ME_PQOS_RULE_ETHERNET_DA    (0x00U)
#define XMOCA_L2ME_PQOS_RULE_DSCP_DA        (0x01U)
#define XMOCA_L2ME_PQOS_RULE_VLAN_DA        (0x02U)
#define XMOCA_L2ME_PQOS_RULE_VLAN_DSCP      (0x03U)

/* PQoS Response Decision definitions. */
#define XMOCA_L2ME_PQOS_DECISION_SUCCESS                (0x01U)
#define XMOCA_L2ME_PQOS_DECISION_EXISTS                 (0x03U)
#define XMOCA_L2ME_PQOS_DECISION_INGRESS_BW             (0x04U)
#define XMOCA_L2ME_PQOS_DECISION_EGRESS_BW              (0x05U)
#define XMOCA_L2ME_PQOS_DECISION_FLOWS                  (0x06U)
#define XMOCA_L2ME_PQOS_DECISION_TSPEC                  (0x08U)
#define XMOCA_L2ME_PQOS_DECISION_INVALID_DA             (0x09U)
#define XMOCA_L2ME_PQOS_DECISION_EXPIRED                (0x0AU)
#define XMOCA_L2ME_PQOS_DECISION_BURST_SIZE             (0x0BU)
#define XMOCA_L2ME_PQOS_DECISION_RETRANSMIT             (0x0CU)
#define XMOCA_L2ME_PQOS_DECISION_MULTICAST_FLOWS        (0x0DU)
#define XMOCA_L2ME_PQOS_DECISION_INGRESS_RULE           (0x0EU)
#define XMOCA_L2ME_PQOS_DECISION_INGRESS_M1             (0x0FU)
#define XMOCA_L2ME_PQOS_DECISION_NOT_FOUND              (0x10U)
#define XMOCA_L2ME_PQOS_DECISION_AGGREGATED_STPS        (0x11U)
#define XMOCA_L2ME_PQOS_DECISION_AGGREGATED_TXPS        (0x12U)
#define XMOCA_L2ME_PQOS_DECISION_AGGREGATED_UNUSABLE    (0x13U)

/* XMoCAL2mePqosFlowCreateRequest structure */
typedef struct XMoCAL2mePqosFlowCreateRequest_cdi
{
    uint8_t      flowType;
    XMoCAFlowId  flowId;
    uint16_t     packetSize;
    uint8_t      maxLatency;
    uint8_t      averageRate;
    uint32_t     flowTag;
    uint8_t      destination[6];
    uint32_t     peakRate;
    uint32_t     leaseTime;
    uint8_t      burstSize;
    uint8_t      retries;
    uint8_t      perType;
    uint8_t      inOrder;
    uint8_t      protocol;
    uint8_t      ingressClass;
    uint8_t      vlanTag;
    uint8_t      dscpTag;
} XMoCAL2mePqosFlowCreateRequest;

/* XMoCAL2mePqosFlowDataResponse structure */
typedef struct XMoCAL2mePqosFlowDataResponse_cdi
{
    uint8_t      responseCode;
    uint32_t     leaseLeft;
    XMoCAFlowId  flowId;
    uint16_t     packetSize;
    uint8_t      maxLatency;
    uint8_t      averageRate;
    uint32_t     flowTag;
    uint8_t      destination[6];
    uint32_t     peakRate;
    uint32_t     leaseTime;
    uint8_t      burstSize;
    uint8_t      ingressClass;
    uint8_t      vlanTag;
    uint8_t      dscpTag;
} XMoCAL2mePqosFlowDataResponse;

/* XMoCAL2mePqosFlowUpdateRequest structure */
typedef struct XMoCAL2mePqosFlowUpdateRequest_cdi
{
    XMoCAFlowId  flowId;
    uint16_t     packetSize;
    uint32_t     flowTag;
    uint8_t      destination[6];
    uint32_t     peakRate;
    uint32_t     leaseTime;
    uint8_t      burstSize;
} XMoCAL2mePqosFlowUpdateRequest;

/* XMoCAL2meQuery structure */
typedef struct XMoCAL2meQuery_cdi
{
    uint32_t  operation;
    union
    {
        XMoCAGuid                       node;
        uint16_t                        nodeMask;
        XMoCAL2mePqosFlowCreateRequest  create;
        XMoCAL2mePqosFlowUpdateRequest  update;
        XMoCAFlowId                     query;
        uint8_t                         reserved[80];
    } u;
} XMoCAL2meQuery;

/* XMoCAL2meResult structure */
typedef struct XMoCAL2meResult_cdi
{
    uint32_t  operation;
    union
    {
        XMoCAL2meFmrResult             fmr;
        XMoCAL2meFmrNodeResult20       fmr20;
        XMoCAL2mePqosFlowDataResponse  create;
        XMoCAL2mePqosFlowDataResponse  update;
        XMoCAL2mePqosFlowDataResponse  query;
    } u;
} XMoCAL2meResult;

/* XMoCARlapm definitions. */
#define XMOCA_RLAPM_ENTRIES    (66U)

/* XMoCARlapm structure */
typedef struct XMoCARlapm_cdi
{
    uint8_t  rlapmValue[XMOCA_RLAPM_ENTRIES];
} XMoCARlapm;

/* XMoCAInterfaceInfo structure */
typedef struct XMoCAInterfaceInfo_cdi
{
    uint32_t               nodeId;
    int32_t                txPower;
    uint8_t                privacyEnabled;
    XMoCABroadcastProfile  bcProfile;
    uint8_t                swRevision[XMOCA_SOFTWARE_STRING_LENGTH];
} XMoCAInterfaceInfo;

int32_t xmoca_get_interface_info(const XMoCAIfName ifName,
                                 XMoCAInterfaceInfo * const info);

/* XMoCANetworkInfo structure */
typedef struct XMoCANetworkInfo_cdi
{
    uint32_t  ncNodeId;
    uint32_t  numConnectedNodes;
    uint32_t  specVersion;
} XMoCANetworkInfo;

int32_t xmoca_get_network_info(const XMoCAIfName ifName,
                               XMoCANetworkInfo * const info);

/* XMoCAMacStats structure */
typedef struct XMoCAMacStats_cdi
{
    uint32_t   txPktCount;
    uint32_t   rxPktCount;
    XMoCAGuid  nodeGuid;
} XMoCAMacStats;

int32_t xmoca_get_node_info(const XMoCAIfName ifName,
                            XMoCAMacStats * const info);

int32_t xmoca_managed_get_caps(const XMoCAIfName ifName,
                               uint32_t * const supported);

int32_t xmoca_managed_query(const XMoCAIfName ifName,
                            const uint32_t function,
                            XMoCAManagedInfo * data);

int32_t xmoca_l2me_get_caps(const XMoCAIfName ifName,
                            uint32_t * const timeout,
                            uint32_t * const operations);

int32_t xmoca_l2me_start(const XMoCAIfName ifName,
                         XMoCAL2meQuery * data);

int32_t xmoca_l2me_get_results(const XMoCAIfName ifName,
                               XMoCAL2meResult * const result);

int32_t xmoca_l2me_cancel(const XMoCAIfName ifName);

int32_t xmoca_get_phy_margin(const XMoCAIfName ifName,
                             uint8_t * const addMarginArray);

int32_t xmoca_set_phy_margin(const XMoCAIfName ifName,
                             const uint8_t *addMarginArray);

int32_t xmoca_enable_sapm(const XMoCAIfName ifName,
                          const uint8_t enable);

int32_t xmoca_set_arpl(const XMoCAIfName ifName,
                       const int8_t arpl);

int32_t xmoca_get_rlapm(const XMoCAIfName ifName,
                        XMoCARlapm * const rlapm);

int32_t xmoca_set_rlapm(const XMoCAIfName ifName,
                        const XMoCARlapm * rlapm);

int32_t xmoca_enable_rlapm(const XMoCAIfName ifName,
                           const uint8_t enable);

/* Operation Type definitions. */

/* Obsolete:
   The following definitions for Operation Type (XMOCA_BAND_E_*)
   are obsolete as of Issue 3.
   The definition may be removed in a future version of this specification
   and from this header file.
*/
#define XMOCA_BAND_E_RESET    (0x00000001U)

/* XMoCABandEInfo union */

/* Obsolete:
   The following definition for XMoCABandEInfo is obsolete
   as of Issue 3.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef union XMoCABandEInfo_cdi
{
    void  *unused;
    void  *reserved;
} XMoCABandEInfo;


/* Obsolete:
   The following definition for function xmoca_bande_function
   is obsolete as of Issue 3.
   The definition may be removed in a future version of the specification
   and from this header file.
*/
int32_t xmoca_bande_function(const XMoCAIfName ifName,
                             const uint32_t function,
                             XMoCABandEInfo * info);

/* Test Functions definitions. */
#define XMOCA_TEST_CONTINUOUS_TX    (0x00000001U)
#define XMOCA_TEST_MAC_LOOPBACK     (0x00000002U)
#define XMOCA_TEST_BRIDGING_TEST    (0x00000004U)
#define XMOCA_TEST_RX_ONLY          (0x00000008U)
#define XMOCA_TEST_SET_CHANNEL      (0x00000010U)

int32_t xmoca_test_get_caps(const XMoCAIfName ifName,
                            uint32_t * const functions);

int32_t xmoca_test_function(const XMoCAIfName ifName,
                            const uint32_t function);

/* PHY Layer Segment Group definitions. */
#define XMOCA_SAPM_PRIMARY_LOW       (0x01U)
#define XMOCA_SAPM_PRIMARY_HIGH      (0x02U)
#define XMOCA_SAPM_SECONDARY_LOW     (0x03U)
#define XMOCA_SAPM_SECONDARY_HIGH    (0x04U)

int32_t xmoca_set_phy_margin_ex(const XMoCAIfName ifName,
                                const uint8_t phySegment,
                                const uint8_t * addMarginArray);

/* Node Wake Up Cause definitions. */
#define XMOCA_POWER_WAKEUP_REASON_UNICAST      (0x00000001U)
#define XMOCA_POWER_WAKEUP_REASON_TOPOLOGY     (0x00000002U)
#define XMOCA_POWER_WAKEUP_REASON_OTHER        (0x00000004U)
#define XMOCA_POWER_WAKEUP_REASON_BROADCAST    (0x00000008U)
#define XMOCA_POWER_WAKEUP_REASON_VERSION      (0x00000010U)
#define XMOCA_POWER_WAKEUP_REASON_MOCA_1X      (0x00000020U)

/* Node Power State definitions. */
#define XMOCA_POWER_STATE_M0    (0x00000001U)
#define XMOCA_POWER_STATE_M1    (0x00000002U)
#define XMOCA_POWER_STATE_M2    (0x00000004U)
#define XMOCA_POWER_STATE_M3    (0x00000008U)

int32_t xmoca_request_power_state(const XMoCAIfName ifName,
                                  uint32_t state);

int32_t xmoca_query_power_state(const XMoCAIfName ifName,
                                uint32_t * state);

int32_t xmoca_power_set_wake_up_mask(const XMoCAIfName ifName,
                                     const uint32_t causes);

int32_t xmoca_power_get_wake_up_cause(const XMoCAIfName ifName,
                                      uint32_t * const cause);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_XMOCA_H__ */
/* End of File. */
