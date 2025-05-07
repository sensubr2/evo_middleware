/*****************************************************************************
*  Copyright (c) 2000: NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdicable.h
*  Author              : I.Walker
*  Originated          : 12th May 2000
*
*  Description         : The public header file for all the cable modem stuff
*                        Function declarations,
*                        Structures/typedefs
*                        Hash defines etc.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   OTTAWAN  $$Date:   Apr 30 2003 16:23:24  $
*
******************************************************************************/

#ifndef _HDICABLE_H
#define _HDICABLE_H

/* Driver-specific HDI_STATUS codes */
#define HDI_CM_STATUS_BASE   30 /* (must be >= 16) - make them unique to aid debugging */
#define HDI_CM_SEND_PENDING  (HDI_CM_STATUS_BASE + 0) /* data queued for transmission */
#define HDI_CM_NOT_READY     (HDI_CM_STATUS_BASE + 1)

#define HDI_DATA_SENT  	 (HDI_CM_STATUS_BASE + 2) 
#define HDI_SEND_PENDING (HDI_CM_STATUS_BASE + 3)

/****************
CABLE MODEM TYPES
****************/

typedef unsigned long   CM_BANDWIDTH;

/* Network Error Status Values */
typedef enum cm_network_status
{
	CM_NO_ERROR        = 0, /* no error */
	CM_EINVAL          = 1, /* invalid function call (parameter) */
	CM_ENETDOWN        = 2, /* network is down (send failed) */
	CM_ENETUNREACH     = 3, /* network unreachable (keep alive failed) */
	CM_ENOTINITIALIZED = 4, /* not initialised */
	CM_EOUTPUTFULL     = 5, /* send failed due to output list being full */
	CM_ERENTRANT       = 6, /* non-reentrancy error */
	CM_ERSCINITFAIL    = 7, /* resource initialisation failed */
	CM_ETIMEDOUT       = 8  /* timeout */
}CM_NETWORK_STATUS;

/* cable modem hardware type */
typedef enum cm_type
{
	CMTYPE_DISABLED		= 0, /* cable hardware present but disabled */
	CMTYPE_LICM			= 1, /* Integrated cable modem hardware */
	CMTYPE_LSCM_ETH		= 2, /* Ethernet cable modem hardware */
	CMTYPE_LSCM_USB		= 3	 /* USB cable modem hardware */
} CM_TYPE;


/* Statistics accumulated during operation */
typedef struct cm_device_stats_struc 
{
    ULONG packets_in;
    ULONG packets_out;
    ULONG bytes_in;
    ULONG bytes_out;
    ULONG errors_in;       /* # pkts dropped by driver due to errors */
    ULONG errors_out;
    ULONG packets_lost;   /* input packets lost (alloc fails etc) */
}CM_DEVICE_STATS;

/* Ioctl data */
typedef struct cm_ioctl_data_struct
{
	void *p_input;
	void *p_output;
	USHORT major;
	USHORT minor;
	USHORT input_size;
	USHORT output_size;
}CM_IOCTL_DATA;

typedef enum cm_cable_standard_enum
{
	CM_NONE = 0,
	CM_DVBRC,
	CM_DOCSIS,
	CM_EITHER
}CM_CABLE_STANDARD;

typedef enum cm_fdc_rate_enum
{
	CM_SYM_UNKNOWN = 0,
	CM_SYM_1500,
	CM_SYM_3000,
	CM_SYM_6000
}CM_FDC_RATE;


/* Cable modem access modes */
typedef enum cm_access_mode_enum
{
	CM_FIXED_ACCESS      = 1,
	CM_VARIABLE_ACCESS   = 2,
	CM_CONTENTION_ACCESS = 4
}CM_ACCESS_MODE;

/* DOCSIS */

typedef struct docsis10cos_struct
{
   	UBYTE  	serviceFlowId;
   	UBYTE  	serviceClass;
   	ULONG  	maxDownstreamRate;
   	ULONG  	maxUpstreamRate;
   	UBYTE  	priority;
   	ULONG  	minGuaranteedRate;
   	USHORT 	maxTxBurstSize;
}DOCSIS10COS;

typedef struct docsis11qos_struct 
{
	ULONG  	serviceFlowID;
	UBYTE	serviceClassName[16];
	USHORT	upstreamSchedulingServiceType;
	UBYTE	trafficPriority;
	USHORT	maxConcatenatedBurst;
	ULONG	requestTransmissionPolicy;
	ULONG	maxSustainedTrafficRate;
	ULONG	maxTrafficBurst;
	ULONG	minReservedTrafficRate;
	USHORT	assumedMinimumPacketSize;
	USHORT	unsolicitedGrantSize;
	USHORT	grantsPerInterval;
	ULONG	nominalGrantInterval;
	ULONG	toleratedGrantJitter;
	ULONG	nominalPollingInterval;
	ULONG	toleratedPollJitter;
}DOCSIS11QOS;

typedef enum docsis_qos 
{ 
	DOCSIS10COS_ENUM = 0,
 	DOCSIS11QOS_ENUM = 1 
}DOCSIS_QOS;

typedef struct docsisqos_struct
{
	DOCSIS_QOS	type;
	union 
	{
		DOCSIS10COS	cos;
		DOCSIS11QOS	qos;
	} docsisqos;
}DOCSISQOS;


typedef ULONG SFID;

typedef enum snmp_mode
{
	SNMP_ADD_MODIFY = 0,
	SNMP_DELETE = 1
}SNMP_MODE;

typedef enum snmp_mib
{
	docsIfDownstreamChannelEntry	=	0,/* DOCS-IF-MIB (RFC 2670) */
	docsIfUpstreamChannelEntry		=	1,
	docsIfQosProfileEntry			=	2,
	docsIfSignalQualityEntry		=	3,
	docsIfCmMacEntry				=	4,
	docsIfCmStatusEntry				=	5,
	docsIfCmServiceEntry			=	6,
	interfaces						=	7,/* IF-MIB (RFC 2233) */
	ifMIBObjects					=	8,
	ifEntry							=	9,
	ifStackEntry					=	10,
	ifRcvAddressEntry				=	11,
	dot1dBase						=	12,/* BRIDGE-MIB (RFC1493) */
	dot1dBasePortEntry				=	13,
	dot1dTp							=	14,
	dot1dTpFdbEntry					=	15,
	dot1dTpPortEntry				=	16,
	dot1dTpStaticEntry				=	17,
	docsDevFilter					=	18,/* DOCS-CABLE-DEVICE_MIB (RFC 2669) */
	docsDevFilterLLCEntry			=	19,
	docsDevFilterIpEntry			=	20,
	docsDevFilterPolicyEntry		=	21,
	docsDevFilterTosEntry			=	22,
	dot3StatsEntry					=	23,/* Etherlike-MIB (RFC2665) */
	dot3CollEntry					=	24,
	dot3ControlEntry				=	25,
	dot3PauseEntry					=	26,
	docsQosPktClassEntry			=	27,/* DOCS-QOS-MIB (draft-ietf-ipcdn-qos-mib-04.txt) */
	docsQosParamSetEntry			=	28,
	docsQosServiceFlowEntry			=	29,
	docsQosServiceFlowStatsEntry	=	30,
	docsQosDynamicServiceStatsEntry	=	31,
	docsQosServiceClassPolicyEntry	=	32,
	docsQosPHSEntry					=	33,
	docsBpiCmBaseEntry				=	34,/* DOCS-BPI-MIB (draft-ietf-ipcdn-mcns-bpi-mib-01.txt) */
	docsBpiCmTEKEntry				=	35,
	docsBpi2CmBaseEntry				=	36,/* DOCS-BPI-MIB (draft-ietf-ipcdn-bpiplus-mib-03.txt) */
	docsBpi2CmTEKEntry				=	37,
	docsBpi2CmIpMulticastMapEntry	=	38,
	docsBpi2CmDeviceCertEntry		=	39,
	docsBpi2CmCryptoSuiteEntry		=	40,
	usmDHPublicObjects				=	41,/* SNMP-USM-DH_OBJECTS-MIB (RFC2786) */
	vacmContextEntry				=	42,/* SNMP-VIEW-BASED-ACM-MIB (RFC2575) */
	vacmSecurityToGroupEntry		=	43,
	vacmAccessEntry					=	44,
	vacmMIBViews					=	45,
	vacmViewTreeFamilyEntry			=	46

}SNMP_MIB;


/*************
EVENT PAYLOADS
*************/
/* (Event Numbers are defined in hdiEvent.h) */


/* Payload for HDI_EV_CM_CONNECTION_ESTABLISHED */
typedef struct hdi_pl_cm_connection_established_struct
{
	CM_BANDWIDTH   cable_bandwidth;
	USHORT         MTU_size;
	ULONG          queue_depth;
	TAG            Connection_Tag;
	CM_ACCESS_MODE access_mode;
	HDI_STATUS     Status;
}HDI_PL_CM_CONNECTION_ESTABLISHED;


/* Payload for HDI_EV_CM_DATA_SENT */
typedef struct hdi_pl_cm_data_sent_struct
{
	void           *buffer;
}HDI_PL_CM_DATA_SENT;


/* Payload for HDI_EV_CM_PACKET_RECEIVED */
typedef struct hdi_pl_cm_packet_received_struct
{
	USHORT         length;
	void           *buffer;
}HDI_PL_CM_PACKET_RECEIVED;

/****************************** 
HDI CABLE function declarations
******************************/

extern HDI_STATUS HDICableModemInitialise(	BOOLEAN *cable_modem, 
											BOOLEAN *type_dvbrc, 
											BOOLEAN *type_docsis, 
											UBYTE *mac_address);

extern HDI_STATUS HDICableModemOpen(CM_ACCESS_MODE access_mode, 
									CM_BANDWIDTH cable_bandwidth, 
									TAG *connection_tag);

extern HDI_STATUS HDICableModemClose(TAG connection_tag);

extern HDI_STATUS HDICableModemSend(UBYTE *buffer, USHORT length, 
									TAG connection_tag);

extern HDI_STATUS HDICableModemSendDone(UBYTE *buffer, 
										USHORT length, 
										TAG connection_tag, 
										CM_NETWORK_STATUS *error);

extern HDI_STATUS HDICableModemStatistics(CM_DEVICE_STATS *device_stats);
extern HDI_STATUS HDICableModemSetMulticastList(UBYTE *pIpAddr, USHORT elems);
extern HDI_STATUS HDICableModemIoctl(CM_IOCTL_DATA *ioctl_data);
extern HDI_STATUS HDICableModemDown(void);
extern HDI_STATUS HDICableModemSetForwardChannel(	CM_CABLE_STANDARD cable_standard, 
													ULONG fdc_frequency, 
													CM_FDC_RATE symbol_rate, 
													BOOLEAN spectrum_invert);

extern HDI_STATUS HDICableModemSetAlternateChannels(ULONG *fdc_frequencies, int frequency_count);
extern HDI_STATUS HDICableModemSetSearchRange(	ULONG minlowerfrequency, 
												ULONG maxlowerfrequency, 
												BOOLEAN lowervalid, 
												ULONG minupperfrequency, 
												ULONG maxupperfrequency, 
												BOOLEAN uppervalid, 
												ULONG stepsize);
/*
	Use of Cable Modem HDI version 1 no longer supported.   IPW

  extern HDI_STATUS HDICableModemSetForwardChannel(CM_CABLE_STANDARD cable_standard, ULONG fdc_frequency, CM_FDC_RATE symbol_rate);
  */

extern HDI_STATUS CORERequestCableRxDataBuffer(USHORT length, void **buffer);

/************************************* 
HDI DOCSIS CABLE function declarations
**************************************/

extern HDI_STATUS HDIDocsisCMInitialise(CM_TYPE *cable_modem, UBYTE *mac_address);
extern HDI_STATUS HDIDocsisCMOpen(BOOLEAN euroDOCSIS);
extern HDI_STATUS HDIDocsisCMSend(UBYTE *buffer, USHORT length, SFID serviceFlowID);

extern HDI_STATUS HDIDocsisCMSendDone(	UBYTE *buffer,
										USHORT length,
										SFID serviceFlowID,
										CM_NETWORK_STATUS *error);

extern HDI_STATUS HDIDocsisCMClose(SFID serviceFlowID);
extern HDI_STATUS HDIDocsisCMSetMulticastList(UBYTE *pMACAddr, USHORT elems);
extern HDI_STATUS HDIDocsisCMIoctl(CM_IOCTL_DATA *ioctl_data);
extern HDI_STATUS HDIDocsisCMTLVFile(UBYTE *tlvParams, USHORT length);
extern HDI_STATUS HDIDocsisCMDown(void);
extern HDI_STATUS HDIDocsisCMSnmpGet(SNMP_MIB MibType, USHORT MibSize, void *pMib);

extern HDI_STATUS HDIDocsisCMSnmpSet(	SNMP_MIB MibType,
										USHORT MibSize,
										void *pMib,
										SNMP_MODE rcmode);

extern HDI_STATUS HDIDocsisCMCableMacAddress	(UBYTE *mac_address);
extern HDI_STATUS HDIDocsisCMEthernetMacAddress	(UBYTE *mac_address);
extern HDI_STATUS HDIDocsisCMUSBMacAddress		(UBYTE *mac_address);

/************************************* 
CORE DOCSIS CABLE function declarations
**************************************/

extern HDI_STATUS COREDocsisCMDataReceived(UBYTE *buffer, USHORT length);
extern HDI_STATUS COREDocsisCMDataSent(UBYTE *buffer);

#endif /* _HDICABLE_H */

