/* MoCA Helper Header file.

Copyright NDS Ltd 2012

 *
 * Not generated automatically.
 *
 * For further information, see the  MoCA Supplement API document.
 * This header file goes with NAT version 1.00 of FOS-ICD-121.
 *
 * Assorted corrections/improvements/typos from reviewers and developers.
 *
 * Ian Walker.
 */

#ifndef __XMOCA_H__
#define __XMOCA_H__

/*****************************************************************************\
  Include dependencies.
\*****************************************************************************/
/* Posix headers */
#include <stdint.h>
#include <net/if.h>

#ifdef __cplusplus
extern "C"
{
#endif


/*************             Definitions              *********************/


/*	GUID Length Definition */
/* Indicates the length of a GUID in bytes. */
#define XMOCA_GUID_LENGTH									(8)
/* 1.1.2	XMoCAGuid Definition */
/* Type used to store a node GUID. */
typedef uint8_t XMoCAGuid[XMOCA_GUID_LENGTH];

/* 1.1.3	MoCA Password Length Definition */
/* This is the maximum length of a MoCA password. */
#define XMOCA_PRIVACY_MAX_PASSWORD_LENGTH    				(17)

/* 1.1.4	MoCA Version Definitions */
/* Indicates a MoCA specification version. */
/* MoCA specification version 1.0. */
#define XMOCA_SPEC_VERSION_1_0								(0x00000001U)
/* MoCA specification version 1.1. */
#define XMOCA_SPEC_VERSION_1_1								(0x00000002U)

/* 1.1.5	Maximum number of MoCA nodes */
/* The maximum number of MoCA nodes in a network. */
#define MAX_MOCA_NODES		  						   (0x00000010U)

/* 1.1.51.1.6	MoCA Channel Frequency Definitions */
/* Indicates the centre frequency of the MoCA channel. */
/* MoCA channel frequency is automatically decided by the MoCA interface. */
#define XMOCA_CHANNEL_FREQUENCY_AUTO						(0x00000001U)
/* MoCA channel frequency is 875 MHz, channel A1. */
#define XMOCA_CHANNEL_FREQUENCY_875MHZ					(0x00000002U)
/* MoCA channel frequency is 900 MHz, channel B1. */
#define XMOCA_CHANNEL_FREQUENCY_900MHZ					(0x00000004U)
/* MoCA channel frequency is 925 MHz, channel C1. */
#define XMOCA_CHANNEL_FREQUENCY_925MHZ					(0x00000008U)
/* MoCA channel frequency is 950 MHz, channel C2. */
#define XMOCA_CHANNEL_FREQUENCY_950MHZ					(0x00000010U)
/* MoCA channel frequency is 975 MHz, channel C3. */
#define XMOCA_CHANNEL_FREQUENCY_975MHZ					(0x00000020U)
/* MoCA channel frequency is 1000 MHz, channel C4. */
#define XMOCA_CHANNEL_FREQUENCY_1000MHZ					(0x00000040U)
/* MoCA channel frequency is 1150 MHz, channel D1. */
#define XMOCA_CHANNEL_FREQUENCY_1150MHZ					(0x00000080U)
/* MoCA channel frequency is 1200 MHz, channel D2. */
#define XMOCA_CHANNEL_FREQUENCY_1200MHZ					(0x00000100U)
/* MoCA channel frequency is 1250 MHz, channel D3. */
#define XMOCA_CHANNEL_FREQUENCY_1250MHZ					(0x00000200U)
/* MoCA channel frequency is 1300 MHz, channel D4. */
#define XMOCA_CHANNEL_FREQUENCY_1300MHZ					(0x00000400U)
/* MoCA channel frequency is 1350 MHz, channel D5. */
#define XMOCA_CHANNEL_FREQUENCY_1350MHZ					(0x00000800U)
/* MoCA channel frequency is 1400 MHz, channel D6. */
#define XMOCA_CHANNEL_FREQUENCY_1400MHZ					(0x00001000U)
/* MoCA channel frequency is 1450 MHz, channel D7. */
#define XMOCA_CHANNEL_FREQUENCY_1450MHZ					(0x00002000U)
/* MoCA channel frequency is 1500 MHz, channel D8. */
#define XMOCA_CHANNEL_FREQUENCY_1500MHZ					(0x00004000U)

/* 
 * The following definitions are only used by a MoCA Helper that supports 
 * the MoCA 1.1 Band E extensions.
 */
/* MoCA channel frequency is 500 MHz, channel E1. */
#define XMOCA_CHANNEL_FREQUENCY_500MHZ					(0x00008000U)
/* MoCA channel frequency is 525 MHz, channel E2. */
#define XMOCA_CHANNEL_FREQUENCY_525MHZ					(0x00010000U)
/* MoCA channel frequency is 550 MHz, channel E3. */
#define XMOCA_CHANNEL_FREQUENCY_550MHZ					(0x00020000U)
/* MoCA channel frequency is 575 MHz, channel E4. */
#define XMOCA_CHANNEL_FREQUENCY_575MHZ					(0x00040000U)
/* MoCA channel frequency is 600 MHz, channel E5. */
#define XMOCA_CHANNEL_FREQUENCY_600MHZ					(0x00080000U)

/* 1.1.7	MoCA Band definitions */
/* 
 * Indicates a MoCA operating band as identified in section 4.6 of the MoCA version 1.1 
 * specification. They are also used by the client to specify the required band of 
 * operation in the xmoca_configure() function.
 */
/* The device supports operation in Band A. */
#define XMOCA_FREQUENCY_BAND_A							(0x00000001U)
/* The device supports operation in Band B. */
#define XMOCA_FREQUENCY_BAND_B							(0x00000002U)
/* The device supports operation in Band C1. */
#define XMOCA_FREQUENCY_BAND_C1							(0x00000004U)
/* The device supports operation in Band C2. */
#define XMOCA_FREQUENCY_BAND_C2							(0x00000008U)
/* The device supports operation in Band D. */
#define XMOCA_FREQUENCY_BAND_D							(0x00000010U)
/* The device supports operation in Band E. */
#define XMOCA_FREQUENCY_BAND_E							(0x00000020U)
/* The device supports operation in Band C3. */
#define XMOCA_FREQUENCY_BAND_C3							(0x00000040U)
/* The device supports operation in Band C4. */
#define XMOCA_FREQUENCY_BAND_C4							(0x00000080U)
/* 
 * Note	Devices that support Band E operation must also support the Band E extension 
 * functions described in sections 3.10 and 3.11 of this document.
 */

/* 1.1.61.1.8	Beacon Backoff Definitions */
/* 
 * These definitions are used to set the transmit power level backoff for beacon transmissions, 
 * in the case where the device supports beacon backoff control and the device is the MoCA network controller.
 */
/* No backoff is to be applied to the beacon transmission. */
#define XMOCA_BEACON_BACKOFF_NONE							(0x00000000U)
/* A 3 dB backoff is to be applied to beacon transmissions. */
#define XMOCA_BEACON_BACKOFF_3DB							(0x00000001U)
/* A 6 dB backoff is to be applied to beacon transmissions. */
#define XMOCA_BEACON_BACKOFF_6DB							(0x00000002U)
/* A 9 dB backoff is to be applied to beacon transmissions. */
#define XMOCA_BEACON_BACKOFF_9DB							(0x00000004U)
/* A 12 dB backoff is to be applied to beacon transmissions. */
#define XMOCA_BEACON_BACKOFF_12DB							(0x00000008U)
/* A 15 dB backoff is to be applied to beacon transmissions. */
#define XMOCA_BEACON_BACKOFF_15DB							(0x00000010U)

/* 1.1.71.1.9	XMoCAIfName Definition */
/* The name of a MoCA interface. */
typedef char XMoCAIfName[IF_NAMESIZE];

/* 1.1.81.1.10	MoCA Interface State Definitions */
/* 
 * These definitions are used to identify the current state of a MoCA interface. 
 * See the interface state model in figure 2. The MoCA interface status is 
 * returned by the xmoca_get_status() function.
 */
/* 
 * The MoCA network interface state is 'Up' and connected to a MoCA network. 
 * IP data may be sent and received.
 */
#define XMOCA_INTERFACE_STATE_LINK_UP						(0x00000001U)
/* 
 * The MoCA network interface state is 'Down' and not connected to a MoCA network. 
 * IP data can neither be sent nor received.
 */
#define XMOCA_INTERFACE_STATE_LINK_DOWN					(0x00000002U)
/* 
 * The MoCA interface is searching for an existing MoCA network, 
 * or searching for a node with which to create a network. 
 * IP data can neither be sent nor received.
 */
#define XMOCA_INTERFACE_STATE_LINK_SEARCHING				(0x00000003U)
/* 
 * The MoCA interface is in the process of closing in response to the 
 * function xmoca_disable(). IP data can neither be sent nor received.
 */
#define XMOCA_INTERFACE_STATE_LINK_CLOSING				(0x00000004U)
/* 
 * The interface is in the process of resetting, in response to the function 
 * xmoca_bande_function(RESET). This state is only applicable if the interface 
 * supports MoCA v1.1 Band E extensions. IP data may neither be sent nor received.
 */
#define XMOCA_INTERFACE_STATE_LINK_RESETTING				(0x00000005U)

/* 1.1.8.11.1.10.1	Get MoCA Network Interface Capability Versions */
/* Description */
/* Query the version of capabilities available on this MoCA device. */
/* MoCA device Capability Versions */
/* The versions of capability structures available from the MoCA device. */
#define XMOCA_CAP_V0										(0x00000001)


/* 1.1.8.21.1.10.2	Get MoCA Network Interface Capabilities */

/* MoCA Capability Bit Definitions */
/* 
 * The MoCA interface capability bits definitions cover all the known capabilities 
 * for a MoCA network interface. The values are all defined using a single bit 
 * in a 32-bit cell, to allow combinations to be made.
 */
/* XMOCA_FEATURE_NC_SUPPORTED */
/* If this flag is set, this MoCA network interface supports being configured as a preferred NC node. */
#define XMOCA_FEATURE_NC_SUPPORTED						(0x00000001U)
/* XMOCA_FEATURE_BEACON_POWER_CONTROL */
/* If this flag is set, this MoCA network interface supports manual configuration of the beacon power level. */
#define XMOCA_FEATURE_BEACON_POWER_CONTROL			(0x00000002U)
/* XMOCA_FEATURE_QAM_256_CONSTELLATION */
/* If this flag is set, this MoCA network interface supports using QAM 256 as a subcarrier constellation mapping. */
#define XMOCA_FEATURE_QAM_256_CONSTELLATION			(0x00000004U)

/* Managed Device */
/* 
 * The MoCA device reports the set of operational parameters defined for a 
 * managed device. If this flag is not set, this is an unmanaged device.
 */
#define XMOCA_FEATURE_MANAGED_DEV						(0x00000008U)
/* OSP Device */
/* The MoCA device is capable of operating as an OSP device. */
#define XMOCA_FEATURE_OSP_DEV					        (0x00000010U)
/* The MoCA device is capable of operating as a non-OSP device. */
#define XMOCA_FEATURE_NON_OSP_DEV		    		    (0x00000020U)
/* See section 2.5 of the MoCA v1.1 Specification for the definition of OSP and non-OSP devices. */
/* Selection of OSP or non-OSP operating mode shall be selected by the client. */
/* Intermediate Device */
/* 
 * The MoCA device is capable of operating as an intermediate device. 
 * If this flag is not set, the device is a terminal device.
 */
#define XMOCA_FEATURE_INTERMEDIATE_DEV					(0x00000040U)
/* 
 * See section 2.5 of the MoCA v1.0 specification for the definition of intermediate 
 * and terminal devices. Within the Fusion-OS environment,
 * an intermediate MoCA device includes network bridging functionality 
 * (that is, packet forwarding at a layer below the Fusion-OS).
 */
/* If this feature bit is not set, the device is assumed to be a terminal device only. */
/* Network bridging shall be enabled and disabled by the client. */
/* Auto Reconnect */
/* 
 * The MoCA interface will automatically attempt to reconnect to the same
 * MoCA network in the event of becoming disconnected.
 */
#define XMOCA_FEATURE_AUTO_RECONNECT						(0x00000080U)
/* NC handoff on disable */
/* The MoCA device will perform an NC handoff operation when disabled. */
#define XMOCA_FEATURE_HANDOFF_ON_DISABLE	    		    (0x00000100U) 
/* 
 * If this capability bit is set, the MoCA device transitions to the 'Closing' state on 
 * xmoca_disable(), then issues the event XMOCA_EVENT_NODE_DROPPED 
 * and moves to the state 'Down' once the MoCA device has completed any 
 * handoff or other asynchronous operations.
 */
/* 
 * If this capability bit is not set, the MoCA device moves immediately to the 'Down' 
 * state on xmoca_disable(). No events are generated, the operation is synchronous. 
 * The backup NC is expected to monitor primary NC operation and take over responsibility. 
 */
/* L2ME Supported */
/* The MoCA interface supports Layer 2 Management Entity operations via the xmoca_l2me_* functions. */
#define XMOCA_FEATURE_L2ME_SUPPORTED						(0x00000200U)
/* 
 * The MoCA interface supports multiple concurrent Layer 2 Management Entity operations via
 * the xmoca_l2me_* functions. If this definition is present, 
 * then XMOCA_FEATURE_L2ME_SUPPORTED shall also be present.
 */
/* 
 * A MoCA device supporting L2ME operations is assumed to support only a 
 * single concurrent operation by default.
 */
#define XMOCA_FEATURE_L2ME_MULTIPLE						(0x00000400U)
/* Bad packet count */
/* 
 * The MoCA device is not able to provide a breakdown of received packets with bad CRCs by source node.
 * Only an aggregate count of bad CRC packets received is available.
 */
#define XMOCA_FEATURE_BAD_CRC_TOTAL						(0x00000800U)
/* XMoCACapabilitiesV0 Structure */
/* 
 * The length of the strings that identify vendor, hardware and software. 
 * The length includes the NULL character that terminates the strings.
 */
#define XMOCA_VENDOR_STRING_LENGTH                       (25)
#define XMOCA_HARDWARE_STRING_LENGTH                     (25)

/* 1.2	Event Handling */
/* 1.2.1.1	API Event Definitions */
/* The events that the API library can generate are: */
/* XMOCA_EVENT_NODE_JOINED */
/* 
 * This MoCA node has joined a MoCA network, or has successfully 
 * created a network with another MoCA node.
 */
#define XMOCA_EVENT_NODE_JOINED							(0x00000001U)
/* XMOCA_EVENT_NODE_DROPPED */
/* This MoCA node has lost connection with the MoCA network. */
#define XMOCA_EVENT_NODE_DROPPED		 					(0x00000002U)
/* XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED */
/* The MoCA network topology has changed. */
#define XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED				(0x00000010U)
/* XMOCA_EVENT_NETWORK_NC_HANDOFF */
/* The MoCA NC node has changed. */
#define XMOCA_EVENT_NETWORK_NC_HANDOFF					(0x00000040U)
/* XMOCA_EVENT_NETWORK_RESET */
/* The MoCA network has reset in response to the function xmoca_bande_function(RESET). */
#define XMOCA_EVENT_NETWORK_RESET							(0x00000080U)
/* XMOCA_EVENT_RESET_FAILED */
/* The MoCA network has failed to reset in response to the function xmoca_bande_function(RESET). */
#define XMOCA_EVENT_RESET_FAILED	 					(0x00000100U)
/* XMOCA_EVENT_L2ME_SUCCESS */
/* The pending L2ME transaction has completed successfully. */
#define XMOCA_EVENT_L2ME_SUCCESS                     (0x00000200U)
/* XMOCA_EVENT_L2ME_FAILED */
/* The pending L2ME transaction has completed unsuccessfully. */
#define XMOCA_EVENT_L2ME_FAILED                     (0x00000400U)


/* Device Type Option Definitions */
/* Defines the MoCA device type, and hence behaviour during the network accession protocol. */
/* The device is a conventional MoCA device. */
#define XMOCA_DEVICE_NORMAL								(0x00000001U)
/* The device is an Operator Service Provider (OSP) MoCA device. */
#define XMOCA_DEVICE_OSP									(0x00000002U)
/* 1.2.1.2	Get MoCA Interface Status */
/* Description */
/* Get the current MoCA interface status for this node. */
/* Prerequisites */
/* The API library has been initialised and its capabilities queried. */
/* Definitions and Types */
/* Definitions and Types */
/* 
 * The length of the MoCA software version string. The length includes
 * the NULL character that terminates the strings.
 */
#define XMOCA_SOFTWARE_STRING_LENGTH                     (25) 

/* 1.2.1.3	Managed Data Type Definitions */
/* 
 * This definition identifies the type of data structure to be read from the managed node.
 * PHY layer statistics for 'this' node are to be read - the XMoCAPhyStats structure.
 * This corresponds to Table 7-1 in the MoCA 1.1 Specification.
 */
#define XMOCA_MANAGED_STATS_PHY							(0x00000001U)
/* 
 * The MAC Control parameters for 'this' node are to be read - the XMoCAMacCtrl structure. 
 * This corresponds to Table 7-2 in the MoCA 1.1 Specification.
 */
#define XMOCA_MANAGED_MAC_CTRL					   		    (0x00000002U)
/* 
 * The PHY control parameters for 'this' node are to be read - the XMoCAPhyCtrl_1 structure. 
 * This corresponds to the first part of Table 7-3 in the MoCA 1.1 Specification.
 */
#define XMOCA_MANAGED_PHY_CTRL_1							(0x00000004U)
/* 
 * PHY control parameters are to be read that relate to other nodes - 
 * the XMoCAPhyCtrl_2 structure. This corresponds to the later part of Table 7-3 in the MoCA 1.1 Specification.
 */
#define XMOCA_MANAGED_PHY_CTRL_2							(0x00000008U)



/* 1.3	L2ME Transactions */
/* 1.3.1	Definitions and Types */
/* These definitions identify the L2ME operation. */
/* The Full Mesh Rate information for the network may be read. */
#define XMOCA_L2ME_FMR_QUERY							(0x00000001U)
/* Operation Type Definition */
/* This value identifies the Band E specific function to be performed. */
/* A MAC/PHY layer reset is to be performed, followed by a network search. */
#define XMOCA_BAND_E_RESET									(0x00000001U)

/* 1.3.2	Definitions and Types */
/* Test functions */
/* The MoCA device supports the Continuous Tx Power mode. */
#define XMOCA_TEST_CONTINUOUS_TX                        (0x00000001U)
/* The MoCA device supports the MAC Loopback test mode. */
#define XMOCA_TEST_MAC_LOOPBACK                         (0x00000002U)
/* The MoCA device supports the Bridging test mode. */
#define XMOCA_TEST_BRIDGING_TEST                        (0x00000004U)
/* The MoCA device supports the Receive only test mode. */
#define XMOCA_TEST_RX_ONLY                              (0x00000008U)

/* There are 66 entries in the RLAPM table */
#define XMOCA_RLAPM_ENTRIES							(66)

 
/*************             Structures              *********************/


/* 1.1.2	XMoCABroadcastProfile Structure */
/* 
 * This structure holds the broadcast profile, which is an array of 32 words of subcarrier 
 * modulation information, comprising 256 4-bit QAM types, one per subcarrier. 
 * The meaning of each 4-bit field, 
 * and the allocation of subcarrier index to position in the array, 
 * is defined in table 3.11 of the MoCA v1.1 specification.
 */
typedef struct
{
    uint32_t scMod[32];
} XMoCABroadcastProfile;
/* 1.1.3	XMoCAModulationProfile Structure */
/* 
 * This structure holds the unicast profile of a MoCA node, which is an array of 32
 * words of subcarrier modulation information, comprising 256 4-bit 
 * QAM types, one per subcarrier. The meaning of each 4-bit field, 
 * and the allocation of subcarrier index to position in the array, 
 * is defined in SC_MOD of table 3.11 of the MoCA v1.1 specification.
 */
typedef struct
{
    uint32_t scMod[32];
} XMoCAModulationProfile;
/* Definitions and Types */
/* XMoCACapsEx Structure */
/* An XMoCACapsEx structure is used to retrieve the capabilities of a MoCA device. */
typedef struct
{
    uint32_t    version;// Bitfield where one XMOCA_CAP_* named bit is set to indicate the capabilities structure to retrieve from this MoCA device.
    void        *capability;// Pointer to buffer containing the capability structure denoted by version member.
    uint32_t    capabilitySize;// Size of the buffer pointed to by the capability member.
} XMoCACapsEx;


/* This structure defines the capabilities of the MoCA network interface. */
typedef struct
{
    uint32_t supportedMoCAVersion;// Indicates the MoCA specification version the MoCA interface can support. This shall be one of the XMOCA_SPEC_VERSION_* constants.
    uint32_t supportedBands;// Bitfield where one or more XMOCA_FREQUENCY_BAND_* named bits are set to indicate the channels supported.
    uint32_t features;// Bitfield where one or more XMOCA_FEATURE_* named bits are set to indicate the features supported by this MoCA network device
    uint8_t  vendor[XMOCA_VENDOR_STRING_LENGTH];// A null terminated ASCII string that identifies the vendor of the MoCA interface.
    uint8_t  hwRevision[XMOCA_HARDWARE_STRING_LENGTH];// A null terminated ASCII string that identifies the MoCA interface hardware revision level.
} XMoCACapsV0;

/* XMoCAEvent Structure */
/* This structure is used to report the details of an event. */
typedef struct
{
    uint32_t       event;// The event, identified by one of the XMOCA_EVENT_* constants.
    XMoCAIfName    ifName;// The name of the MoCA network interface that raised the event.
} XMoCAEvent;

/* XMoCAConfig Structure */
/* Defines the configuration parameters for the MoCA network interface. */
typedef struct
{
    uint32_t deviceType;// The MoCA device type. This shall be one of the XMOCA_DEVICE_* constants.
    uint32_t channelFrequency;// The MoCA channel frequency to use. This shall be one of the XMOCA_CHANNEL_FREQUENCY_* constants
    uint32_t isSingleChannel;// 0: The device shall obey the MoCA channel search protocol.
                             // 1: The device shall operate in the OSP single channel mode, as described in section 3.4.3 of the MoCA v1.0 specification. The frequency to use is specified by channelFrequency.

    uint32_t operatingBand;// The MoCA band in which the device shall operate. This shall be one of the XMOCA_FREQUENCY_BAND_* constants. 

    uint32_t beaconChannel;// When operating in Band E, this is the Beacon Channel, as required by section 3.4.3 of the MoCA Specification.
    uint32_t isPreferredNC;// Whether this MoCA interface is to be a preferred NC node:
                           // 0: The MoCA interface is not to be a preferred NC node.
                           // 1: The MoCA interface is to be a preferred NC node.
    uint32_t enableBridging;// Whether to enable or disable bridging (where the MoCA interface can act as an intermediate device):
                            //    0: Disable bridging.
                            //    1: Enable bridging.
    uint32_t passwordLength;// The length of the password to enable encryption on the MoCA interface.
    uint8_t  password[XMOCA_PRIVACY_MAX_PASSWORD_LENGTH];
    int32_t  txBeaconPowerLevel;// The beacon power level. This shall be one of the XMOCA_BEACON_BACKOFF_* constants.
    uint32_t tabooStart;// The RF channel number of the lowest frequency channel covered by the taboo channel mask.
    uint32_t tabooMask;// A bitmask identifying the taboo channels, as defined in section 3.4 of the MoCA v1.1 Specification.
} XMoCAConfig;

/* XMoCAStatus Structure */
/* This structure is used to get the current MoCA interface status. */
typedef struct
{
    uint8_t      interfaceState;// Identifies the current state of the interface. This shall be one of the XMOCA_INTERFACE_STATE_LINK_* constants.
    uint8_t      isNC;// Indicates if the MoCA interface is the NC:
                      //0: The node is not the NC.
                      //1: The node is the NC.
    uint8_t      failedAdmissions;// The number of failed admission attempts made by this node in trying to join an existing network.
    uint32_t     currentFrequency;// Indicates the MoCA channel frequency in use.
} XMoCAStatus;

/* XMoCAInterfaceInfo Structure */
/* This structure defines the MoCA network interface information. */
typedef struct
{
    uint32_t                nodeId; // The MoCA node number of this interface.
    int32_t                 txPower; // Indicates the transmit power of this MoCA interface, in units of 0.1 dBm.
    uint8_t                 privacyEnabled; // Indicates if privacy is enabled on this MoCA interface:
                                           // 0: Privacy is not enabled.
                                           // 1: Privacy is enabled.
    XMoCABroadcastProfile   bcProfile; // The broadcast transmission profile used by this MoCA node.
    uint8_t                 swRevision[XMOCA_SOFTWARE_STRING_LENGTH]; 
} XMoCAInterfaceInfo;

/* XMoCANetworkInfo Structure */
/* This structure defines the MoCA network information. */
typedef struct
{
    uint32_t ncNodeId;// Identifier of the NC node within the MoCA network.
    uint32_t numConnectedNodes;// The total number of MoCA nodes connected in the network. The count includes 'this' node.
    uint32_t specVersion;// The version of the MoCA specification to which the network is operating.
} XMoCANetworkInfo;

/* XMoCAMacStats Structure */
/* This structure carries the MoCA node MAC GUID and statistics. */
typedef struct
{
    uint32_t     txPktCount;// The count of packets transmitted at the MAC layer by this node.
    uint32_t     rxPktCount;// The count of packets received at the MAC layer by this node.
    XMoCAGuid    nodeGuid;// The MAC address of this node,
} XMoCAMacStats;

/* XMoCAPhyStats */
/* 
 * This structure holds the PHY layer statistics for a Managed Device, 
 * as defined in table 7-1 of the MoCA 1.1 Specification.
 */
typedef struct
{
    uint32_t   txPktCount;// The number of PHY layer packets sent by this node.
    uint32_t   rxPktCount;// The number of error free PHY layer packets received by this node.
    uint32_t   totalErrPkts;// If the MoCA device is unable to identify the source of packets with bad CRCs
    uint32_t   errPktCount[MAX_MOCA_NODES];// The number of PHY layer packets in error, or were scheduled to be received but never arrived.
} XMoCAPhyStats;

/* XMoCMacCtrl  */
/* This structure holds the MAC layer control information for a Managed
 * Device, as defined in Table 7-2 of the MoCA 1.1 Specification.
 */
typedef struct
{
    XMoCAGuid    nodeGuid[MAX_MOCA_NODES];// An array of GUIDs, identifying the GUID/MAC address of the nodes on the network.
} XMoCAMacCtrl;

/* XMoCAPhyCtrl_1 */
/* 
 * This structure holds the PHY layer control information, part 1, for a Managed Device, 
 * as defined in the first part of table 7-3 of the MoCA 1.1 Specification.
 */
/* This information relates to the node on which the query is being made. */
typedef struct
{
    uint32_t              qam256Flag;// Flag to indicate if this node is able to transmit a 256 QAM constellation on its subcarriers.
                                     //    0 = QAM 256 cannot be determined.
                                     //    1 = QAM 256 is not available.
                                     //    2 = QAM 256 may be used.
    uint32_t              tabooStart;// The RF channel number of the lowest frequency channel covered by the taboo channel mask
    uint32_t              tabooMask;// A bitmask identifying the taboo channels, as defined in section 3.4 of the MoCA v1.0 specification.
    XMoCABroadcastProfile broadcastProfile;// The PHY layer Tx profile used by this node when broadcasting to all other nodes on the MoCA network.
    uint32_t              beaconBackoff;// The power level reduction applied to beacon transmissions when this node is the NC.
} XMoCAPhyCtrl_1;

/* XMoCAPhyCtrlNodeInfo */
/* 
 * This structure holds the data queried as part of MoCA Specification 1.1 
 * Managed Device Node Management Parameters of 
 * Type PHY Control that vary depending on the destination node.
 */
typedef struct
{
    XMoCAModulationProfile  modulationProfile;// The unicast modulation profile used by the host node when communicating with the destination node.
    int8_t                  estimatedRxLevel;// The estimated receive power level from the destination node.
    uint32_t                txPowerReduction;// The transmit power level reduction applied by the host node when communicating with the destination node.
} XMoCAPhyCtrlNodeInfo;

/* XMoCAPhyCtrl_2 */
/* 
 * This structure holds the PHY layer control information, part 2, for a Managed Device, 
 * as defined in table 7-3 of the MoCA 1.1 Specification.
 */
typedef struct
{
    uint8_t                 nodeId;// Identifies the destination node. Specified by the client when calling the function.
    XMoCAPhyCtrlNodeInfo    phyInfo;// The PHY layer control data from the queried node.
} XMoCAPhyCtrl_2;

/* XMoCAManagedInfo Structure */
/* This structure defines the MoCA managed information required. */
typedef struct
{
    union
    {
        XMoCAPhyStats         phyStats;// The transmitted, received and missing/error packet counts for this node.
        XMoCAMacCtrl          macCtrl;// Information about the MoCA MAC control layer.
        XMoCAPhyCtrl_1        phyCtrl1;// Information about the MoCA PHY layer of the host node that is common to all destination nodes (e.g. beacon backoff level).
        XMoCAPhyCtrl_2        phyCtrl2;// Information about the MoCA PHY that is specific to a destination node (e.g. unicast Tx profile used by the host node to send to the destination node).
    }u;
} XMoCAManagedInfo;


/* XMoCAL2meNodeFmr */
/* This structure is used to hold the Full Mesh Rate data for a single MoCA node. */
typedef struct
{
    uint16_t     ofdmb;// The least significant 11 bits of this field represent the FMR OFDMB field of a node, as defined in section 3.16.3.2 of the MoCA 1.1 Specification.
    uint8_t      gap;// The least significant 5 bits of this field are the inter-symbol gap, as defined in section 3.16.3.2 of the MoCA 1.1 Specification.
} XMoCAL2meNodeFmr;

/* XMoCAL2meFmrResult */
/* This structure is used to obtain the Full Mesh Rate data for the MoCA network. */
typedef struct
{
    XMoCAL2meNodeFmr      nodeFmr[MAX_MOCA_NODES];// An array of FMR data elements, identying the inter-symbol gaps and number of bits per OFDM symbol.
} XMoCAL2meFmrResult;

/* XMoCAL2meQuery Structure */
/* This structure provides parameters for the MoCA L2ME operation required. */
typedef struct
{
    uint32_t            operation;// The L2ME operation to be performed
    union
    {
        XMoCAGuid       node;// The node whose FMR data is being queried.
        uint8_t         reserved[80];// Reserved for future use.
    }u;
} XMoCAL2meQuery;

/* XMoCAL2meResult Structure */
/* This structure receives the result of a MoCA L2ME operation. */
typedef struct
{
    uint32_t operation;// The L2ME operation whose results are being retrieved.
    union
    {
        XMoCAL2meFmrResult  fmr;// The FMR data of the node being queried.
        uint8_t             reserved[80];// Reserved for future use.
    }u;
} XMoCAL2meResult;

/* XMoCARlapm Structure */
/* 
 * This structure is an array of 66 values. Each value is the Receive 
 * Level Added PHY Margin (RLAPM) for one value of 
 * Global Aggregate Received Power Level (GARPL).
 */

typedef struct
{
    uint8_t   rlapmValue[XMOCA_RLAPM_ENTRIES];
} XMoCARlapm;

/* rlapmValue[0] is the added PHY margin for a GARPL value of 0 dBm. */
/* rlapmValue[65] is the added PHY margin for a GARPL value of -65 dBm. */

/* 
 * The rlapmValue[x] represents the added PHY margin in steps of 0.5 dB, in the range 0 to 30 dB. 
 * A value of 0 represents an added PHY margin of 0 dB. 
 * A value of 60 represents an added PHY margin of 30 dB.
 */
/* 
 * The additional receive level PHY margin provides greater protection from interference, 
 * at the expense of reduced data carrying capacity for a particular node. 
 * It is described in section 8.6.2 of the MoCA 1.1 specification.
 */
 
/* XMoCABandEInfo Union */
/* 
 * This structure is used to pass the parameters associated with the function.
 * The member of the union to be accessed is 
 * determined by the requirements of the specific function.
 */
typedef union
{
    void *unused;
    void *reserved;
} XMoCABandEInfo;


/*************      Function prototypes        *********************/


/** Initalise, terminate, capabilities  **/

int32_t xmoca_initialise(void);

void xmoca_terminate(void);

int32_t xmoca_get_caps_ex_versions	(
                      const XMoCAIfName ifName, // The name of the MoCA network interface
                      uint32_t * const version);// Pointer to the bitfield where one XMOCA_CAP_* named bit is set to indicate the available capabilities structure supported by this MoCA device.

int32_t xmoca_get_caps_ex(
         const XMoCAIfName ifName,// The name of the MoCA network interface.
         XMoCACapsEx * const capabilities);// Pointer to the structure containing the capabilities information for this MoCA network interface.

/** Events and queues  **/

int xmoca_open_event_queue(uint8_t queueLength);// The event queue length. This shall be a value greater than 0.

void xmoca_close_event_queue(const int fd);// The event queue file descriptor.

int32_t xmoca_subscribe_events(const int fd,// The event queue file descriptor.
                               const uint32_t events);// A bitmask of the events to be subscribed for.

int32_t xmoca_get_event(const int fd,// The event queue file descriptor.
                        XMoCAEvent * const event);// Pointer to a structure containing the event generated by the API library.

/** Configuration and status  */


int32_t xmoca_configure(const XMoCAIfName ifName,// The name of the MoCA network interface.
                        const XMoCAConfig * config);// The MoCA interface configuration parameters.

int32_t xmoca_get_status(const XMoCAIfName ifName,// The name of the MoCA network interface.
                         XMoCAStatus * const status);// The current MoCA interface status.

/** Enable, disable **/

int32_t xmoca_enable(const XMoCAIfName ifName);// The name of the MoCA network interface.

int32_t xmoca_disable(const XMoCAIfName ifName);// The name of the MoCA network interface.

/** Stats **/

int32_t xmoca_get_interface_info(const XMoCAIfName ifName,// The name of the MoCA network interface.
                                 XMoCAInterfaceInfo * const info);// Pointer to the current MoCA interface information.

int32_t xmoca_get_network_info(const XMoCAIfName ifName,// The name of the MoCA network interface.
                               XMoCANetworkInfo * const info);// Pointer to the MoCA network information.

int32_t xmoca_get_node_info(const XMoCAIfName ifName,// The name of the MoCA network interface.
                            XMoCAMacStats * const info);// Pointer to the node information for the specified MoCA node.


/** Managed info **/

int32_t xmoca_managed_get_caps(const XMoCAIfName ifName,// The name of the MoCA network interface.
                                     uint32_t * const supported);// Pointer to the set of Managed Device functions supported by this device.

 
 int32_t xmoca_managed_query(const XMoCAIfName ifName,// The name of the MoCA network interface.
                                 uint32_t const function,// The Managed Device function to be performed.
                                                         // This field shall be one of the XMOCA_MANAGED_* definitions.

                                 XMoCAManagedInfo *const data);// A pointer to the Managed Device data being retrieved.
/** L2ME **/

int32_t xmoca_l2me_get_caps(const XMoCAIfName ifName,// The name of the MoCA network interface.
                           uint32_t *  const timeout,// Pointer to a value in milliSeconds that the client can use as completion timeout.
                           uint32_t *  const operations);// Pointer to the set of L2ME operations supported by this device.

 
 int32_t xmoca_l2me_start(const XMoCAIfName ifName,// The name of the MoCA network interface.
                         XMoCAL2meQuery  *data);// The data associated with the query.

int32_t xmoca_l2me_get_results(const XMoCAIfName ifName,// The name of the MoCA network interface.
                                 XMoCAL2meResult *  const result);// Pointer to the result of the completed operation.

 
 int32_t xmoca_l2me_cancel(const XMoCAIfName ifName);// The name of the MoCA network interface.

/** Band E stuff **/
 
 int32_t xmoca_get_phy_margin(const XMoCAIfName ifName,// The name of the MoCA network interface.
                              uint8_t * const addMarginArray);// Pointer to the array of added PHY margin values. Each value is an integer in the 0 to 120,

int32_t xmoca_set_phy_margin(const XMoCAIfName ifName,// The name of the MoCA network interface.
                             const uint8_t * addMarginArray);// Pointer to the array of added PHY margin values. Each value is an integer in the 0 to 120,

int32_t xmoca_enable_sapm(const XMoCAIfName ifName,// The name of the MoCA network interface.
                          const uint8_t enable);// Whether to enable or disable SAPM functionality:
                                                // 0: Disable SAPM functionality.
                                                // 1: Enable SAPM functionality.

int32_t xmoca_set_arpl(const XMoCAIfName ifName, // The name of the MoCA network interface.
                       const int8_t arpl); // The threshold for the aggregate receive power level in steps of 1 dBm, in the range 0 to -65 dBm.

int32_t xmoca_get_rlapm(const XMoCAIfName ifName, // The name of the MoCA network interface.
                        XMoCARlapm * const rlapm); // Pointer to the table of RLAPM values used. See section 3.10.3 above.

int32_t xmoca_set_rlapm(const XMoCAIfName ifName, // The name of the MoCA network interface.
                        const XMoCARlapm * rlapm); // Pointer to the table of new RLAPM values.

int32_t xmoca_enable_rlapm(const XMoCAIfName ifName, // The name of the MoCA network interface.
                           const uint8_t enable); // Whether to enable or disable RLAPM functionality:
                                                 // 0: Disable RLAPM functionality.
                                                 // 1: Enable RLAPM functionality.
int32_t xmoca_bande_function(const XMoCAIfName ifName, // The name of the MoCA network interface.
                             const uint32_t function, // The generic function
                             XMoCABandEInfo * info); // The generic data

/** Testing **/


int32_t xmoca_test_get_caps(const XMoCAIfName ifName,// The name of the MoCA network interface.
                            uint32_t * const functions);// A combination of zero or more of the XMOCA_TEST_* defines, identifying the set of test functions supported by this MoCA device.


 
int32_t xmoca_test_function(const XMoCAIfName ifName,// The name of the MoCA network interface.
                             const uint32_t function);// One of the XMOCA_TEST_* definitions, identifying the test mode to be entered.



	
#ifdef __cplusplus
	}
	
#endif
	
#endif   /* __XMOCA_H__  */






