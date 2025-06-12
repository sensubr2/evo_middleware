/**
 ******************************************************************
 *
 * @file ngi_cablelink.h
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

#ifndef __NDS_NGI_CABLELINK_H__
#define __NDS_NGI_CABLELINK_H__

#ifdef __cplusplus
extern "C"
{
#endif

/**************************/
/*        Include         */
/**************************/

/* NGI headers */
#include <nds/ngi_common.h>

/***************************************************************************
 *			Defines
 ***************************************************************************/


#define NGI_CABLELINK_STATUS		0xFA000000
/* #define NGI_CABLELINK_STATUS_*		(NGI_CABLELINK_STATUS | 0x01) */

#define NGI_CABLELINK_FEATURE_SCANLIST		(0x00000001U)

typedef uint32_t NGICableLinkFrequency;		/* Frequency in Hertz. */

/* Indicates invalid frequency value */
#define NGI_CABLELINK_FREQUENCY_INVALID		(0U) 

typedef uint32_t NGICableLinkSymbolRate;	/* Symbol rate in kilobauds (kBd). */

/* Indicates an invalid Symbol rate. */
#define NGI_CABLELINK_SYMBOL_RATE_INVALID	(0U)

typedef uint32_t NGICableLinkPowerLevel;	/* Power level in units of 0.1 dBmV (decibels referred to 1 millivolt assuming a 75 ohm impedance). For example, 10.5 dBmV is represented by a value of 105)*/

/* Indicates an invalid power level. */
#define NGI_CABLELINK_POWER_LEVEL_INVALID	(0U)

typedef uint32_t NGICableLinkSNR;			/* Signal-to-noise power ratio in units of 0.1 dB. For example, 10.5 dB is represented by a value of 105 */

/* Indicates an invalid Signal to Noise ratio. */
#define NGI_CABLELINK_SNR_INVALID			(0U)

/* Modulation Type */
typedef uint32_t NGICableLinkModulation;

/* Modulation Definitions */

/* The modulation type is invalid. */
#define NGI_CABLELINK_MODULATION_INVALID        (0x00000000U)

/* The modulation is of Quadrature Phase Shift Keying type. */
#define NGI_CABLELINK_MODULATION_QPSK           (0x00000001U)

/* The modulation is of 8 Quadrature amplitude modulation type. */
#define NGI_CABLELINK_MODULATION_8QAM           (0x00000008U)

/* The modulation is of 16 Quadrature amplitude modulation type. */
#define NGI_CABLELINK_MODULATION_16QAM          (0x00000010U)

/* The modulation is of 32 Quadrature amplitude modulation type. */
#define NGI_CABLELINK_MODULATION_32QAM          (0x00000020U)

/* The modulation is of 64 Quadrature amplitude modulation type. */
#define NGI_CABLELINK_MODULATION_64QAM          (0x00000040U)

/* The modulation is of 128 Quadrature amplitude modulation type. */
#define NGI_CABLELINK_MODULATION_128QAM         (0x00000080U)

/* The modulation is of 256 Quadrature amplitude modulation type. */
#define NGI_CABLELINK_MODULATION_256QAM         (0x00000100U)

/* Annex Type */
typedef uint32_t NGICableLinkAnnex;

/* Annex Type Definitions
Definitions for the annex used by the cable link (see ITU-R J.0083 - Transmission of Television, Sound Programme and other Multimedia Signals). */

/* The cable link Annex is invalid. */
#define NGI_CABLELINK_ANNEX_INVALID	(0x00000000U)

/* The cable link uses Annex A. */
#define NGI_CABLELINK_ANNEX_A           (0x00000001U)

/* The cable link uses Annex B. */
#define NGI_CABLELINK_ANNEX_B           (0x00000002U)

/* Indicates the channel ID is invalid */
#define NGI_CABLELINK_CHANNEL_ID_INVALID	(0x00000000U)

/***************************************************************************
 *			Enums
 ***************************************************************************/

typedef enum
{
	NGI_CABLELINK_STATE_UNDEF					= (0U),	/* Not used */
	NGI_CABLELINK_STATE_OTHER					= (1U),	/* The cable link is in a undetermined state. */
	NGI_CABLELINK_STATE_NOT_READY				= (2U),	/* This is the default value and indicates that other variables in the service table are not in a valid state. */
	NGI_CABLELINK_STATE_NOT_SYNCHRONIZED		= (3U),	/* The cable interface of the network gateway is not synchronized. */
	NGI_CABLELINK_STATE_PHY_SYNCHRONIZED		= (4U),	/* The cable interface physical link of the network gateway is synchronized. */
	NGI_CABLELINK_STATE_DS_TOPOLOGY_RESOLUTION_IN_PROGRESS	= (5U),	/* The cable interface of the network gateway in currently locking on to the downstream channel. */
	NGI_CABLELINK_STATE_US_PARAMETERS_ACQUIRED	= (6U),	/* The upstream parameters have been received by the cable interface. */
	NGI_CABLELINK_STATE_RANGING_IN_PROGRESS		= (7U),	/* The cable interface is currently ranging. */
	NGI_CABLELINK_STATE_RANGING_COMPLETE		= (8U),	/* The cable interface has completed ranging and all automatic adjustments. */
	NGI_CABLELINK_STATE_EAE_IN_PROGRESS			= (9U),	/* The cable interface is establishing Early Authentication and Encryption (EAE) policy. */
	NGI_CABLELINK_STATE_DHCPV4_IN_PROGRESS		= (10U),	/* The cable interface is negotiating an IPv4 address with the DHCP server. */
	NGI_CABLELINK_STATE_DHCPV6_IN_PROGRESS		= (11U),	/* The cable interface is negotiating an IPv6 address with the DHCP server. */
	NGI_CABLELINK_STATE_DHCPV4_COMPLETE			= (12U),	/* The cable interface has received its IPv4 address from the DHCP server. */
	NGI_CABLELINK_STATE_DHCPV6_COMPLETE			= (13U),	/* The cable interface has received its IPv6 address from the DHCP server. */
	NGI_CABLELINK_STATE_TOD_ESTABLISHED			= (14U),	/* The cable interface has received the IP address for the TOD server. */
	NGI_CABLELINK_STATE_SECURITY_ESTABLISHED	= (15U),	/* The security policy of the cable interface is established. */
	NGI_CABLELINK_STATE_CONFIG_FILE_DOWNLOAD_COMPLETE	= (16U),	/* The cable interface has downloaded its configuration file. */
	NGI_CABLELINK_STATE_REGISTRATION_IN_PROGRESS		= (17U),	/* The cable interface is currently registering with the CMTS. */
	NGI_CABLELINK_STATE_REGISTRATION_COMPLETE	= (18U),	/* The cable interface has registered with the CMTS. */
	NGI_CABLELINK_STATE_ACCESS_DENIED			= (19U),	/* The cable interface of the Network Gateway has been set in a deny state by the ISP. */
	NGI_CABLELINK_STATE_OPERATIONAL				= (20U),	/* The cable interface is now operational.*/
	NGI_CABLELINK_STATE_BPI_INIT				= (21U),	/* The Baseline Privacy Interface (BPI) is initializing. */
	NGI_CABLELINK_STATE_FORWARDING_DISABLED		= (22U),	/* The forwarding is disabled. */
	NGI_CABLELINK_STATE_RF_MUTE_ALL				= (23U),	/* The cable interface is in RF Mute mode. */
	NGI_CABLELINK_STATE_LASTVALUE				= (24U)	/* Not used */
} NGICableLinkState;


typedef enum
{
	NGI_CABLELINK_SCAN_STATUS_UNDEF				= (0U),	/* Not used */
	NGI_CABLELINK_SCAN_STATUS_RUNNING			= (1U),	/* The frequencies scan is running. */
	NGI_CABLELINK_SCAN_STATUS_COMPLETED_OK		= (2U),	/* The frequencies scan is completed and DOCSIS frequency has been found. */
	NGI_CABLELINK_SCAN_STATUS_COMPLETED_FAILED	= (3U),	/* The frequencies scan is completed but DOCSIS frequency has not been found. */
	NGI_CABLELINK_SCAN_STATUS_RUNNING_LIST		= (4U),	/* The frequencies scan is running on the custom list. */
	NGI_CABLELINK_SCAN_STATUS_COMPLETED_LIST_OK	= (5U),	/* The frequencies scan of the custom list is completed and DOCSIS frequency has been found. */
	NGI_CABLELINK_SCAN_STATUS_LASTVALUE			= (6U)	/* Not used */
} NGICableLinkScanStatus;


/***************************************************************************
 *			Structures
 ***************************************************************************/

typedef struct {
	uint32_t	features;	/* Bitfield where one or more NGI_CABLELINK_FEATURE_* named bits are set to indicate the features supported by this cable link device. */
} NGICableLinkCapabilities;

typedef struct 
{
	NGICableLinkState 			state;		/* This variable represents the current status of the DOCSIS cable connection. */
	NGICableLinkScanStatus 		scanStatus;		/* This variable represents the frequencies scan status. */
	NGICableLinkAnnex			annex;		/* This variable indicates the annex to be used by the modem. */
	NGICableLinkSNR				downstreamSNR;			/* This variable indicates the signal-to-noise ratio. */
	NGICableLinkFrequency		downstreamFrequency;	/* This variable specifies the center frequency for the downstream channel to be used by the modem. */
	NGICableLinkModulation		downstreamModulation;	/* This variable indicates the modulation type associated with the downstream channel. */
	uint32_t					downstreamChannelID;	/* This variable specifies channel ID for the upstream channel to be used by the modem. */
	NGICableLinkSymbolRate		downstreamSymbolRate;	/* The downstream symbol rate used by the modem. */
	NGICableLinkPowerLevel		downstreamPowerLevel;	/* This variable indicates the downstream power level used by the modem. */
	NGICableLinkFrequency		upstreamFrequency;		/* This variable specifies the center frequency for the upstream channel to be used by the modem. */
	NGICableLinkModulation		upstreamModulation;		/* This variable indicates the modulation type associated with the upstream channel. */
	uint32_t					upstreamChannelID;		/* This variable specifies channel ID for the upstream channel to be used by the modem. */
	NGICableLinkSymbolRate		upstreamSymbolRate;		/* The upstream symbol rate used by the modem. */
	NGICableLinkPowerLevel		upstreamPowerLevel;		/* This variable indicates the upstream power level used by the modem. */	
} NGICableLinkInfo;



/***************************************************************************
 *			Functions
 ***************************************************************************/
 
/* Get the Cable Link capabilities. */ 
typedef NGI_STATUS (*ngi_cablelink_get_capabilities) (
					const NGIDevice *dev, 
					NGICableLinkCapabilities * const capabilities);
					
/* Retrieve the Cable Link information. */
typedef NGI_STATUS (*ngi_cablelink_get_info) (
							const NGIDevice *dev, 
							NGICableLinkInfo *const info);
						
/* Set a custom list of frequencies to scan. */
typedef NGI_STATUS (*ngi_cablelink_set_scanlist) (
						const NGIDevice *dev, 
						const NGICableLinkFrequency * frequencies,
						 uint8_t nbFreq);
								
typedef struct
{
	ngi_cablelink_get_capabilities	get_capabilities;
	ngi_cablelink_get_info			get_info;
	ngi_cablelink_set_scanlist		set_scanlist;
} NGICableLinkVTable_v1;

#ifdef __cplusplus
};
#endif

#endif /* __NDS_NGI_CABLELINK_H__ */


