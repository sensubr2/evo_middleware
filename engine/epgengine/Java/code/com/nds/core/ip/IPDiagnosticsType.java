/* ****************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L 
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  
 *  Task/Module Name    :  Proj.com.nds.epg.ip
 *  File Name           :  IPDiagnosticsType.java
 *  Author              :  SHIV KEDIA
 *  Originated          :
 *  Description         : Contains all the IPDiagnostics Information Types
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Modification History)
 *  -------------------------------------------------------
 *  
 ******************************************************************************/
package com.nds.core.ip;

/**
 * <br>
 * Interface representing the constants for various IP Diagnostics information.
 */
public interface IPDiagnosticsType {

	/* The below Constants are Dirctly Mapped to CORE enum exposed to Engine */

	/**
	 * STB MAC address
	 */
	public static final int STB_MAC_ADDRESS = 1;

	/**
	 * Cable modem termination system MAC address
	 */
	public static final int STB_CM_CMTS_MAC_ADDRESS = 75;
	
	/**
	 * Cable modem MAC address
	 */
	public static final int STB_CM_MAC_ADDRESS = 86;

	/**
	 * DOCSIS MAC address
	 */
	public static final int DOCSIS_MAC_ADDRESS = 10;

	/**
	 * Constats for the IP Address Type
	 */
	/**
	 * STB IP address
	 */
	public static final int STB_IP_ADDRESS = 0;

	/**
	 * STB NI[network information] IP address
	 */
	public static final int STB_NI_IP_ADDRESS = 54;

	/**
	 * STB CM [cable modem]IP address
	 */
	public static final int STB_CM_IP_ADDRESS = 66;

	/**
	 * Constats for the Subnet mask
	 */
	/**
	 * DOCSIS IP subnet mask
	 */
	public static final int DOCSIS_IP_SUBNET_MASK = 50;

	/**
	 * STB NI[network information] subnet mask
	 */
	public static final int STB_NI_SUB_NET_MASK = 55;

	/**
	 * STB cable Modem subnet mask
	 */
	public static final int STB_CM_SUB_NET_MASK = 67;

	/**
	 * Constats for the DHCP Address
	 */
	/**
	 * DOCSIS IP DHCP server
	 */
	public static final int DOCSIS_IP_DHCP_SERVER = 48;

	/**
	 * STB NI[network information] DHCP server
	 */
	public static final int STB_NI_DHCP_SERVER = 58;

	/**
	 * STB CM[cable modem] DHCP server
	 */
	public static final int STB_CM_DHCP_SERVER = 70;

	/**
	 * Constats for the Default gateway Address
	 */
	/**
	 * DOCSSIS IP default gateway address
	 */
	public static final int DOCSIS_IP_DEFAULT_GATEWAY = 49;

	/**
	 * STB NI[network information]default gateway address
	 */
	public static final int STB_NI_DEFAULT_GATEWAY = 56;

	/**
	 * STB CM default gateway address
	 */
	public static final int STB_CM_DEFAULT_GATEWAY = 68;

	/**
	 * Constats for the DNS Server Addresss
	 */
	/**
	 * DOCSIS IP DNS server addresses
	 */
	public static final int DOCSIS_IP_DNS_SERVER = 47;

	/**
	 * STB NI[network information] DNS server addresses
	 */
	public static final int STB_NI_DNS_SERVER = 57;

	/**
	 * Consatnts for the Multicast Address
	 */
	/**
	 * STB NI[network information] multicast addresses
	 */
	public static final int STB_NI_MULTICAST = 63;

	/**
	 * Constats for the unicast and multicast packets sent and recive
	 */
	/**
	 * DOCSIS IP unicast transmit packet count
	 */
	public static final int DOCSIS_IP_UNI_TX_COUNT = 51;

	/**
	 * DOCSIS IP unicast recive packet count
	 */
	public static final int DOCSIS_IP_UNI_RX_COUNT = 52;

	/**
	 * STB NI unicast transmit packet count
	 */
	public static final int STB_NI_UNI_TX_COUNT = 59;

	/**
	 * STB NI unicast recive packet count
	 */
	public static final int STB_NI_UNI_RX_COUNT = 60;

	/**
	 * STB NI multicast transmit packet count
	 */
	public static final int STB_NI_MCAST_TX_COUNT = 61;

	/**
	 * STB NI multicast recive packet count
	 */
	public static final int STB_NI_MCAST_RX_COUNT = 62;

	/**
	 * STB CM[cable modem] unicast transmit packet count
	 */
	public static final int STB_CM_UNI_TX_COUNT = 71;

	/**
	 * STB CM[cable modem] unicast recive packet count
	 */
	public static final int STB_CM_UNI_RX_COUNT = 72;

	/**
	 * STB CM[cable modem] multicast transmit packet count
	 */
	public static final int STB_CM_MCAST_TX_COUNT = 73;

	/**
	 * STB CM[cable modem] multicast recive packet count
	 */
	public static final int STB_CM_MCAST_RX_COUNT = 74;

	/**
	 * Constants for the NMS Address List [Local information of out of band
	 * network management system]
	 */
	public static final int LI_OOB_NMS_TABLE = 18;

	/**
	 * DOCSIS configuration file name - truncated at 64 bytes. STB cable network
	 * configuration file.
	 */
	public static final int STB_CM_CONFIG_FILE = 69;

}

