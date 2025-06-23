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
 *  File Name               :  NetworkScanStatusEvent.java                      *
 *  Author                  :  Ravichandranr                                    *
 *  Originated              :                                                   * 
 *  Description             :  Interface that provides Scan result information  *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:       $$Author:        $$Date:       $                           *
 *                                                                              *
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.Locator;

/**
 * This interface is used to notify the scan result information to Application,
 * when scan is initiated.
 */
public interface NetworkScanStatusEvent {

	/**
	 * This Method is used to get the network scan status
	 * 
	 * @see NetworkScanListener
	 */
	public int getScanStatus();

	/**
	 * This Method is used to get the search network type
	 */
	public int getNetworkType();

	/**
	 * This Method is used to get the Locator info
	 */
	public Locator getLocator();

	/**
	 * This Method is used to get the total number of Transport stream to be scanned
	 */
	public int getTotalTSToScan();

	/**
	 * This method is used to get the current transport stream index which is
	 * being scanned
	 */
	public int getCurrentTSScanIndex();
	
	/**
	 * This method is used to get the current transport stream lock status which
	 * is being scanned
	 * @see TunerStatus
	 */
	public int getCurrentTSLockStatus();
	
	/**
	 * This method is used to get the current transport stream signal quality
	 * which is being scanned. This method should not be used for
	 * {@link NetworkInformation#NETWORK_INFO_TYPE_IP}, if called this method
	 * will return null object.
	 * 
	 * @see SignalInformationEvent
	 */
	public SignalInformationEvent getCurrentTSSignalInformationEvent();
	
	/**
	 * This method is used to get the current transport stream delivery descriptor
	 * which is being scanned. This method should not be used for
	 * 
	 * @see SignalInformationEvent
	 */	
	public DeliveryDescriptor getCurrentDelDescriptor();
}