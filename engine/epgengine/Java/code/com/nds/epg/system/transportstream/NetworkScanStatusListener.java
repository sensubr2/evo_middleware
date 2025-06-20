/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name            :  EPGEngine                                        *
 *  Task/Module Name        :  com.nds.epg.system.transportstream               *
 *  File Name               :  NetworkScanStatusListener.java                   *
 *  Author                  :  Ravichandranr                                    *
 *  Originated              :                                                   * 
 *  Description             :  Listener to notify Scan result                   *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:       $$Author:        $$Date:       $                           *
 *                                                                              *
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

/**
 * This Network status Listener is used to notify the network Scan status.
 * This interface must be installed using <CODE>TransportStreamManager</CODE>
 * Listener for Network Scan related notification
 */
 
public interface NetworkScanStatusListener {

	/**
	 * Status to indicate the search is started.
	 */
	public static final int SEARCH_STARTED = 1;

	/**
	 * Status to indicate the search is in progress.
	 */
	public static final int SEARCH_PROGRESS = 2;

	/**
	 * Status to indicate the search founds new transport.
	 */
	public static final int SEARCH_FOUND_NEW_TRANSPORT = 3;

	/**
	 * Status to indicate the search found Home TS.
	 */
	public static final int SEARCH_FOUND_HOME_TS = 4;

	/**
	 * Status to indicate the search acquired NIT of Home TS.
	 */
	public static final int SEARCH_ACQUIRED_HOME_TS_NIT = 5;

	/**
	 * Status to indicate the search found new service.
	 */
	public static final int SEARCH_FOUND_NEW_SERVICE = 6;

	/**
	 * Status to indicate the search found service on home network.
	 */
	public static final int SEARCH_FOUND_HOME_NW_SERVICE = 7;

	/**
	 * Status to indicate the search is completed
	 */
	 
	public static final int SEARCH_COMPLETED = 8;

	/**
	 * Status to indicate the search found the signal information for a TS. On
	 * getting this search status Application has to fetch the signal
	 * information from NetworkScanStatusEvent.
	 */
	public static final int SEARCH_TS_SIGNAL_INFORMATION = 9;
	

	/**
	 * 	Search Network type is Home Network
	 */
	public static final int SEARCH_NETWORK_TYPE_HOME = 1;

	/**
	 * 	Search Network type is Other Network
	 */
	public static final int SEARCH_NETWORK_TYPE_OTHER = 2;

	/**
	 * Callback to indicate the network scan information.
	 */
	public void notifyNetworkScanStatus(NetworkScanStatusEvent scaninfo);
}
