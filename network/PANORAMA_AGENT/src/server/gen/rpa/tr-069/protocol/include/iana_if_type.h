/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 * 
 *  rg/pkg/include/iana_if_type.h * 
 * 
 * This file is Jungo's confidential and proprietary property. 
 * This file may not be copied, 
 * distributed or otherwise used in any way without 
 * the express prior approval of Jungo Ltd. 
 * For information contact info@jungo.com
 * 
 * 
 */

#ifndef _IANA_IF_TYPE_H_
#define _IANA_IF_TYPE_H_

/* Enumeration taken from IANAifType-MIB */

typedef enum {
	IF_TYPE_OTHER = 1, /* none of the following */
	IF_TYPE_REGULAR1822 = 2,
	IF_TYPE_HDH1822 = 3,
	IF_TYPE_DDN_X25 = 4,
	IF_TYPE_RFC877X25 = 5,
	IF_TYPE_ETHERNET_CSMACD = 6,
	IF_TYPE_ISO88023_CSMACD = 7,
	IF_TYPE_ISO88024_TOKEN_BUS = 8,
	IF_TYPE_ISO88025_TOKEN_RING = 9,
	IF_TYPE_ISO88026_MAN = 10,
	IF_TYPE_STAR_LAN = 11,
	IF_TYPE_PROTEON10_MBIT = 12,
	IF_TYPE_PROTEON80_MBIT = 13,
	IF_TYPE_HYPERCHANNEL = 14,
	IF_TYPE_FDDI = 15,
	IF_TYPE_LAPB = 16,
	IF_TYPE_SDLC = 17,
	IF_TYPE_DS1 = 18, /* DS1-MIB */
	IF_TYPE_E1 = 19, /* Obsolete see DS1-MIB */
	IF_TYPE_BASIC_I_S_D_N = 20,
	IF_TYPE_PRIMARY_I_S_D_N = 21,
	IF_TYPE_PROP_POINT_TO_POINT_SERIAL = 22, /* proprietary serial */
	IF_TYPE_PPP = 23,
	IF_TYPE_SOFTWARE_LOOPBACK = 24,
	IF_TYPE_EON = 25, /* CLNP over IP */
	IF_TYPE_ETHERNET3_MBIT = 26,
	IF_TYPE_NSIP = 27, /* XNS over IP */
	IF_TYPE_SLIP = 28, /* generic SLIP */
	IF_TYPE_ULTRA = 29, /* ULTRA technologies */
	IF_TYPE_DS3 = 30, /* DS3-MIB */
	IF_TYPE_SIP = 31, /* SMDS, coffee */
	IF_TYPE_FRAME_RELAY = 32, /* DTE only */
	IF_TYPE_RS232 = 33,
	IF_TYPE_PARA = 34, /* parallel-port */
	IF_TYPE_ARCNET = 35, /* arcnet */
	IF_TYPE_ARCNET_PLUS = 36, /* arcnet plus */
	IF_TYPE_ATM = 37, /* ATM cells */
	IF_TYPE_MIOX25 = 38,
	IF_TYPE_SONET = 39, /* SONET or SDH */
	IF_TYPE_X25PLE = 40,
	IF_TYPE_ISO88022LLC = 41,
	IF_TYPE_LOCAL_TALK = 42,
	IF_TYPE_SMDS_DXI = 43,
	IF_TYPE_FRAME_RELAY_SERVICE = 44, /* FRNETSERV-MIB */
	IF_TYPE_V35 = 45,
	IF_TYPE_HSSI = 46,
	IF_TYPE_HIPPI = 47,
	IF_TYPE_MODEM = 48, /* Generic modem */
	IF_TYPE_AAL5 = 49, /* AAL5 over ATM */
	IF_TYPE_SONET_PATH = 50,
	IF_TYPE_SONET_V_T = 51,
	IF_TYPE_SMDS_ICIP = 52, /* SMDS InterCarrier Interface */
	IF_TYPE_PROP_VIRTUAL = 53, /* proprietary virtual/internal */
	IF_TYPE_PROP_MULTIPLEXOR = 54, /* proprietary multiplexing */
	IF_TYPE_IEEE80212 = 55, /* 100BaseVG */
	IF_TYPE_FIBRE_CHANNEL = 56, /* Fibre Channel */
	IF_TYPE_HIPPI_INTERFACE = 57, /* HIPPI interfaces */
	IF_TYPE_FRAME_RELAY_INTERCONNECT = 58, /* Obsolete use either
						* frameRelay(32) or
						* frameRelayService(44)
						*/
	IF_TYPE_AFLANE8023 = 59, /* ATM Emulated LAN for 802.3 */
	IF_TYPE_AFLANE8025 = 60, /* ATM Emulated LAN for 802.5 */
	IF_TYPE_CCT_EMUL = 61, /* ATM Emulated circuit */
	IF_TYPE_FAST_ETHER = 62, /* Fast Ethernet (100BaseT) */
	IF_TYPE_ISDN = 63, /* ISDN and X.25 */
	IF_TYPE_V11 = 64, /* CCITT V.11/X.21 */
	IF_TYPE_V36 = 65, /* CCITT V.36 */
	IF_TYPE_G703AT64K = 66, /* CCITT G703 at 64Kbps */
	IF_TYPE_G703AT2MB = 67, /* Obsolete see DS1-MIB */
	IF_TYPE_QLLC = 68, /* SNA QLLC */
	IF_TYPE_FAST_ETHER_F_X = 69, /* Fast Ethernet (100BaseFX)*/
	IF_TYPE_CHANNEL = 70, /* channel */
	IF_TYPE_IEEE80211 = 71, /* radio spread spectrum */
	IF_TYPE_IBM370PAR_CHAN = 72, /* IBM System 360/370 OEMI Channel */
	IF_TYPE_ESCON = 73, /* IBM Enterprise Systems Connection */
	IF_TYPE_DLSW = 74, /* Data Link Switching */
	IF_TYPE_ISDNS = 75, /* ISDN S/T interface */
	IF_TYPE_ISDNU = 76, /* ISDN U interface */
	IF_TYPE_LAPD = 77, /* Link Access Protocol D */
	IF_TYPE_IP_SWITCH = 78, /* IP Switching Objects */
	IF_TYPE_RSRB = 79, /* Remote Source Route Bridging */
	IF_TYPE_ATM_LOGICAL = 80, /* ATM Logical Port */
	IF_TYPE_DS0 = 81, /* Digital Signal Level 0 */
	IF_TYPE_DS0_BUNDLE = 82, /* group of ds0s on the same ds1 */
	IF_TYPE_BSC = 83, /* Bisynchronous Protocol */
	IF_TYPE_ASYNC = 84, /* Asynchronous Protocol */
	IF_TYPE_CNR = 85, /* Combat Net Radio */
	IF_TYPE_ISO88025_DTR = 86, /* ISO 802.5r DTR */
	IF_TYPE_EPLRS = 87, /* Ext Pos Loc Report Sys */
	IF_TYPE_ARAP = 88, /* Appletalk Remote Access Protocol */
	IF_TYPE_PROP_CNLS = 89, /* Proprietary Connectionless Protocol */
	IF_TYPE_HOST_PAD = 90, /* CCITT-ITU X.29 PAD Protocol */
	IF_TYPE_TERM_PAD = 91, /* CCITT-ITU X.3 PAD Facility */
	IF_TYPE_FRAME_RELAY_M_P_I = 92, /* Multiproto Interconnect over FR */
	IF_TYPE_X213 = 93, /* CCITT-ITU X213 */
	IF_TYPE_ADSL = 94, /* Asymmetric Digital Subscriber Loop */
	IF_TYPE_RADSL = 95, /* Rate-Adapt. Digital Subscriber Loop */
	IF_TYPE_SDSL = 96, /* Symmetric Digital Subscriber Loop */
	IF_TYPE_VDSL = 97, /* Very H-Speed Digital Subscrib. Loop */
	IF_TYPE_ISO88025_C_R_F_P_INT = 98, /* ISO 802.5 CRFP */
	IF_TYPE_MYRINET = 99, /* Myricom Myrinet */
	IF_TYPE_VOICE_E_M = 100, /* voice recEive and transMit */
	IF_TYPE_VOICE_F_X_O = 101, /* voice Foreign Exchange Office */
	IF_TYPE_VOICE_F_X_S = 102, /* voice Foreign Exchange Station */
	IF_TYPE_VOICE_ENCAP = 103, /* voice encapsulation */
	IF_TYPE_VOICE_OVER_IP = 104, /* voice over IP encapsulation */
	IF_TYPE_ATM_DXI = 105, /* ATM DXI */
	IF_TYPE_ATM_FUNI = 106, /* ATM FUNI */
	IF_TYPE_ATM_IMA = 107, /* ATM IMA */
	IF_TYPE_PPP_MULTILINK_BUNDLE = 108, /* PPP Multilink Bundle */
	IF_TYPE_IP_OVER_CDLC = 109, /* IBM ipOverCdlc */
	IF_TYPE_IP_OVER_CLAW = 110, /* IBM Common Link Access to Workstn */
	IF_TYPE_STACK_TO_STACK = 111, /* IBM stackToStack */
	IF_TYPE_VIRTUAL_IP_ADDRESS = 112, /* IBM VIPA */
	IF_TYPE_MPC = 113, /* IBM multi-protocol channel support */
	IF_TYPE_IP_OVER_ATM = 114, /* IBM ipOverAtm */
	IF_TYPE_ISO88025_FIBER = 115, /* ISO 802.5j Fiber Token Ring */
	IF_TYPE_TDLC = 116, /* IBM twinaxial data link control */
	IF_TYPE_GIGABIT_ETHERNET = 117, /* Gigabit Ethernet */
	IF_TYPE_HDLC = 118, /* HDLC */
	IF_TYPE_LAPF = 119, /* LAP F */
	IF_TYPE_V37 = 120, /* V.37 */
	IF_TYPE_X25MLP = 121, /* Multi-Link Protocol */
	IF_TYPE_X25HUNT_GROUP = 122, /* X25 Hunt Group */
	IF_TYPE_TRASNP_HDLC = 123, /* Transp HDLC */
	IF_TYPE_INTERLEAVE = 124, /* Interleave channel */
	IF_TYPE_FAST = 125, /* Fast channel */
	IF_TYPE_IP = 126, /* IP (for APPN HPR in IP networks) */
	IF_TYPE_DOCS_CABLE_MACLAYER = 127, /* CATV Mac Layer */
	IF_TYPE_DOCS_CABLE_DOWNSTREAM = 128, /* CATV Downstream interface */
	IF_TYPE_DOCS_CABLE_UPSTREAM = 129, /* CATV Upstream interface */
	IF_TYPE_A12_MPP_SWITCH = 130, /* Avalon Parallel Processor */
	IF_TYPE_TUNNEL = 131, /* Encapsulation interface */
	IF_TYPE_COFFEE = 132, /* coffee pot */
	IF_TYPE_CES = 133, /* Circuit Emulation Service */
	IF_TYPE_ATM_SUB_INTERFACE = 134, /* ATM Sub Interface */
	IF_TYPE_L2VLAN = 135, /* Layer 2 Virtual LAN using 802.1Q */
	IF_TYPE_L3IPVLAN = 136, /* Layer 3 Virtual LAN using IP */
	IF_TYPE_L3IPXVLAN = 137, /* Layer 3 Virtual LAN using IPX */
	IF_TYPE_DIGITAL_POWERLINE = 138, /* IP over Power Lines	 */
	IF_TYPE_MEDIA_MAIL_OVER_IP = 139, /* Multimedia Mail over IP */
	IF_TYPE_DTM = 140, /* Dynamic syncronous Transfer Mode */
	IF_TYPE_DCN = 141, /* Data Communications Network */
	IF_TYPE_IP_FORWARD = 142, /* IP Forwarding Interface */
	IF_TYPE_MSDSL = 143, /* Multi-rate Symmetric DSL */
	IF_TYPE_IEEE1394 = 144, /* IEEE1394 High Performance Serial Bus */
	IF_TYPE_IF_GSN = 145, /* HIPPI-6400 */
	IF_TYPE_DVB_RCC_MAC_LAYER = 146, /* DVB-RCC MAC Layer */
	IF_TYPE_DVB_RCC_DOWNSTREAM = 147, /* DVB-RCC Downstream Channel */
	IF_TYPE_DVB_RCC_UPSTREAM = 148, /* DVB-RCC Upstream Channel */
	IF_TYPE_ATM_VIRTUAL = 149, /* ATM Virtual Interface */
	IF_TYPE_MPLS_TUNNEL = 150, /* MPLS Tunnel Virtual Interface */
	IF_TYPE_SRP = 151, /* Spatial Reuse Protocol	 */
	IF_TYPE_VOICE_OVER_ATM = 152, /* Voice Over ATM */
	IF_TYPE_VOICE_OVER_FRAME_RELAY = 153, /* Voice Over Frame Relay */
	IF_TYPE_IDSL = 154, /* Digital Subscriber Loop over ISDN */
	IF_TYPE_COMPOSITE_LINK = 155, /* Avici Composite Link Interface */
	IF_TYPE_SS7_SIG_LINK = 156, /* SS7 Signaling Link */
	IF_TYPE_PROP_WIRELESS_P2_P = 157, /* Prop. P2P wireless interface */
	IF_TYPE_FR_FORWARD = 158, /* Frame Forward Interface */
	IF_TYPE_RFC1483 = 159, /* Multiprotocol over ATM AAL5 */
	IF_TYPE_USB = 160, /* USB Interface */
	IF_TYPE_IEEE8023AD_LAG = 161, /* IEEE 802.3ad Link Aggregate */
	IF_TYPE_BGPPOLICYACCOUNTING = 162, /* BGP Policy Accounting */
	IF_TYPE_FRF16_MFR_BUNDLE = 163, /* FRF .16 Multilink Frame Relay */
	IF_TYPE_H323_GATEKEEPER = 164, /* H323 Gatekeeper */
	IF_TYPE_H323_PROXY = 165, /* H323 Voice and Video Proxy */
	IF_TYPE_MPLS = 166, /* MPLS */
	IF_TYPE_MF_SIG_LINK = 167, /* Multi-frequency signaling link */
	IF_TYPE_HDSL2 = 168, /* High Bit-Rate DSL - 2nd generation */
	IF_TYPE_SHDSL = 169, /* Multirate HDSL2 */
	IF_TYPE_DS1_F_D_L = 170, /* Facility Data Link 4Kbps on a DS1 */
	IF_TYPE_POS = 171, /* Packet over SONET/SDH Interface */
	IF_TYPE_DVB_ASI_IN = 172, /* DVB-ASI Input */
	IF_TYPE_DVB_ASI_OUT = 173, /* DVB-ASI Output */
	IF_TYPE_PLC = 174, /* Power Line Communtications */
	IF_TYPE_NFAS = 175, /* Non Facility Associated Signaling */
	IF_TYPE_TR008 = 176, /* TR008 */
	IF_TYPE_GR303_R_D_T = 177, /* Remote Digital Terminal */
	IF_TYPE_GR303_I_D_T = 178, /* Integrated Digital Terminal */
	IF_TYPE_ISUP = 179, /* ISUP */
	IF_TYPE_PROP_DOCS_WIRELESS_MACLAYER = 180, /* prop/Maclayer */
	IF_TYPE_PROP_DOCS_WIRELESS_DOWNSTREAM = 181, /* prop/Downstream */
	IF_TYPE_PROP_DOCS_WIRELESS_UPSTREAM = 182, /* prop/Upstream */
	IF_TYPE_HIPERLAN2 = 183, /* HIPERLAN Type 2 Radio Interface */
	IF_TYPE_PROP_B_W_AP2_MP = 184, /* PropBroadbandWirelessAccesspt2multipt */
	IF_TYPE_SONET_OVERHEAD_CHANNEL = 185, /* SONET Overhead Channel */
	IF_TYPE_DIGITAL_WRAPPER_OVERHEAD_CHANNEL = 186, /* Digital Wrapper */
	IF_TYPE_AAL2 = 187, /* ATM adaptation layer 2 */
	IF_TYPE_RADIO_M_A_C = 188, /* MAC layer over radio links */
	IF_TYPE_ATM_RADIO = 189, /* ATM over radio links */
	IF_TYPE_IMT = 190, /* Inter Machine Trunks */
	IF_TYPE_MVL = 191, /* Multiple Virtual Lines DSL */
	IF_TYPE_REACH_D_S_L = 192, /* Long Reach DSL */
	IF_TYPE_FR_DLCI_END_PT = 193, /* Frame Relay DLCI End Point */
	IF_TYPE_ATM_VCI_END_PT = 194, /* ATM VCI End Point */
	IF_TYPE_OPTICAL_CHANNEL = 195, /* Optical Channel */
	IF_TYPE_OPTICAL_TRANSPORT = 196, /* Optical Transport */
	IF_TYPE_PROP_ATM = 197, /* Proprietary ATM */
	IF_TYPE_VOICE_OVER_CABLE = 198, /* Voice Over Cable Interface */
	IF_TYPE_INFINIBAND = 199, /* Infiniband */
	IF_TYPE_TE_LINK = 200, /* TE Link */
	IF_TYPE_Q2931 = 201, /* Q.2931 */
	IF_TYPE_VIRTUAL_TG = 202, /* Virtual Trunk Group */
	IF_TYPE_SIP_TG = 203, /* SIP Trunk Group */
	IF_TYPE_SIP_SIG = 204, /* SIP Signaling */
	IF_TYPE_DOCS_CABLE_UPSTREAM_CHANNEL = 205, /* CATV Upstream Channel */
	IF_TYPE_ECONET = 206, /* Acorn Econet */
	IF_TYPE_PON155 = 207, /* FSAN 155Mb Symetrical PON interface */
	IF_TYPE_PON622 = 208, /* FSAN622Mb Symetrical PON interface */
} iana_if_type_t;

#define IF_TYPE_MIN IF_TYPE_OTHER
#define IF_TYPE_MAX IF_TYPE_PON622

#endif

