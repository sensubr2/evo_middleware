/* ****************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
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
 *  File Name           :  ServerInfoType.java
 *  Author              :  SHIV KEDIA
 *  Originated          :
 *  Description         : Contains all the Servers Information Types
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
 * Interface representing the constants for various types of server
 * information.See getServerInfoList of IPManager </br><br>
 * This is used to identify the type of servers Information requested by the
 * user, such as OIG, SI, CA, Software download descriptor etc. <br>
 *
 */
public interface ServerInfoType {

	/**
	 * An unknown provision info request type
	 */
	public static final int UNKNOWN_PROVISION_INFORMATION = 0x00;

	/**
	 * OIG Server
	 */
	public static final int OIG_SERVER_INFO = 0x10;

	/**
	 * SRM Server
	 */
	public static final int SRM_SERVER_INFO = 0x11;

	/**
	 * CAMC Server
	 */
	public static final int CAMC_SERVER_INFO = 0x12;

	/**
	 * iChannel Server
	 */
	public static final int ICHANNEL_SERVER_INFO = 0x13;

	/**
	 * XTV Server
	 */
	public static final int XTV_SERVER_INFORMATION = 0x14;

	/**
	 * OIG OQTP Server
	 */
	public static final int OIG_OQTP_SERVER_INFO = 0x15;

	/**
	 * This gives the FQDN of software download server info, which is the part
	 * of server name descriptor.
	 */
	public static final int SOFTWARE_DOWNLOAD_SERVER_INFO = 0x16;

	/**
	 * This is for getting the source ip address of the software download
	 * server.
	 */
	public static final int SOFTWARE_DOWNLOAD_NAME_SOURCE_INFO = 0x17;

	/**
	 * This is for getting the info for the secure gateway.
	 */
	public static final int SC_GW_INFO = 0x18;

	/**
	 * This is for getting the info for the VGS_PRIMARY_SERVER_INFO VGS
	 * registration server.
	 */
	public static final int VGS_PRIMARY_SERVER_INFO = 0x19;

	/**
	 * This is for getting the info for the VGS_BACKUP_SERVER_INFO VGS
	 * registration backup server.
	 */
	public static final int VGS_BACKUP_SERVER_INFO = 0x1A;

	/**
	 * This is to get SNTP server information
	 */
	public static final int SNTP_SERVER_INFO = 0x1B;

	/**
	 * This is to get CMDC server information
	 */
	public static final int CMDC_SERVER_INFO = 0x1C;

	/**
	 * This is to get UPM server information
	 */
	public static final int UPM_SERVER_INFO = 0x1D;
	
	/**
	 * This is to get PPS server information
	 */
	public static final int PPS_SERVER_INFO = 0x1E;

	/**
	 * This is to get PRM server information
	 */
	public static final int PRM_SERVER_INFO = 0x1F;

	/**
	 * Indicates the specific private table (OCT)
	 */
	public static final int OCT_TABLE_ID_INFO = 0x80;

	/**
	 * Constant for CA IP group descriptor
	 */
	public static final int CA_IP_GROUP_TAG_INFO = 0x81;

	/**
	 * Constant for SI IP group descriptor
	 */
	public static final int SI_IP_GROUP_TAG_INFO = 0x82;

	/**
	 * Constant for CA DSG group descriptor
	 */
	public static final int CA_DSG_GROUP_TAG_INFO = 0xC8;

	/**
	 * Constant for CA DAVIC group descriptor
	 */
	public static final int CA_DAVIC_GROUP_TAG_INFO = 0xC9;

	/**
	 * Constant for SI DSG group descriptor
	 */
	public static final int SI_DSG_GROUP_TAG_INFO = 0xCA;

	/**
	 * Constant for CA DSVIC group descriptor
	 */
	public static final int SI_DAVIC_GROUP_TAG_INFO = 0xCB;

	/**
	 * Constant for software downloads descriptor
	 */
	public static final int SOFTWARE_DOWNLOAD_NAME_TAG_INFO = 0xEA;

	/**
	 * Constant for server status
	 */
	public static final int SERVER_STATUS_INFO = 0xEB;

	/**
	 * Constant for operator(telco) id
	 */
	public static final int OPERATOR_IDENTIFIER = 0xEC;

	/**
	 * Constant for region id
	 */
	public static final int SI_REGION_IDENTIFIER = 0xED;

	/**
	 * Constant for EPG resource package
	 */
	public static final int EPG_RESOURCE_PACKAGE = 0xEE;

	/**
	 * Constant to get the multicast address of the software download stream
	 */
	public static final int SW_DOWNLOAD_MULTICAST_ADDRESS = 0xEF;

	/**
	 * Constant to get the address of the server multicasting the software
	 * download stream
	 */
	public static final int SW_DOWNLOAD_MULTICAST_SRC_ADDRESS = 0xF0;

	/**
	 * Constant for resource server info
	 */
	public static final int RESOURCE_SERVER_INFO = 0xF1;

	/**
	 * This is for getting the EPG dispatch URL from OCT.
	 */
	public static final int EPG_DISPATCH_INFO = 0xF2;

	/**
	 * This is for getting the TSTV dispatch URL from OCT.
	 */
	public static final int TSTV_DISPATCH_INFO = 0xF3;

}
