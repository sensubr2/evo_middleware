/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system.transportstream					*
 *  File Name           :  NetworkInformation.java 	                         	*
 *  Author              :  Dipankar Dey                              			*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various other network service *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   satisha  $$Date:   Apr 27 2007 18:24:34  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.transportstream;

public interface NetworkInformation {
	/**
	 * NetworkInfo Invalid
	 */
	public static final int NETWORK_INFO_TYPE_INVALID = -1;

	/**
	 * NetworkInfo for satellite.
	 */
	public static final int NETWORK_INFO_TYPE_SATELLITE = 0;

	/**
	 * NetworkInfo for cable
	 */
	public static final int NETWORK_INFO_TYPE_CABLE = 1;

	/**
	 * Static NetworkInfo for cable
	 */
	public static final int NETWORK_INFO_TYPE_CABLE_PRESET = 2;

	/**
	 * Network Information for Terrestrial
	 * <p>
	 * Represents the Terrestrial Network Spectrum (a range of frequencies)
	 */
	public static final int NETWORK_INFO_TYPE_TERRESTRIAL = 3;

	/**
	 * Network Information for ISDB Terrestrial
	 * <p>
	 * Represents the ISDB Terrestrial Network Spectrum (a range of frequencies)
	 */
	public static final int NETWORK_INFO_TYPE_ISDB_TERRESTRIAL = 4;

//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
	/**
	 * Network Information for ATSC Terrestrial
	 * <p>
	 * Represents the ATSC Terrestrial Network Spectrum (a range of frequencies)
	 */
	public static final int NETWORK_INFO_TYPE_ATSC_TERRESTRIAL = 5;

//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//
	
	/**
	 * Network Information for IP
	 * <p>
	 * Represents the IP network information
	 * @see IPNetworkInformation
	 */
	public static final int NETWORK_INFO_TYPE_IP = 6;

	/**
	 * Method to get the network info type. For different network info type
	 * 
	 * @see NetworkInfo#NETWORK_INFO_TYPE_SATELLITE,
	 * @see NetworkInfo#NETWORK_INFO_TYPE_CABLE_DYNAMIC,
	 * @see NetworkInfo#NETWORK_INFO_TYPE_CABLE_PRESET,
	 * @see NetworkInfo#NETWORK_INFO_TYPE_IP
	 * @return int, network info type
	 */
	public int getNetworkInfoType();

}
