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
 *  Task/Module Name    :  com.nds.core.epg.system.transportstream		*
 *  File Name           :  NetworkSearchFilterImpl.java	            		*
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :							*
 *                                                                             	*
 *  Description         :  Filter used when the other network services are	*
 *  					   to be searched. 			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   raghug  $$Date:   Apr 30 2007 12:56:46  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.NetworkSearchFilter;

public class NetworkSearchFilterImpl extends NetworkSearchFilter {

	private int[] tsSources;

	private int searchType;

	private int searchMode;

	private int networkType;

	private int scanType;

	private int homeNetworkEntryPointIndex;
	
	private boolean stopScanOnTSFound;
	
	/**
	 * Application can enable signal monitoring during scan.
	 */
	private boolean signalMonitoringRequired = false;

	/**
	 * Empty constructor
	 */
	public NetworkSearchFilterImpl() {
		this.searchMode = NetworkSearchFilter.SEARCH_MODE_ALL;
		this.searchType = NetworkSearchFilter.SEARCH_TYPE_SINGLE_SCAN;
		this.networkType = NetworkInformation.NETWORK_INFO_TYPE_INVALID;
		this.scanType = NetworkSearchFilter.SCAN_TYPE_SERVICE_SCAN;
		this.homeNetworkEntryPointIndex = 0;
		this.tsSources = null;
		this.stopScanOnTSFound = true;
	}

	/**
	 * Returns the type of search to be performed.
	 * 
	 * @return SEARCH_TYPE_AUTO_SCAN or SEARCH_TYPE_SINGLE_SCAN
	 */
	public int getSearchType() {
		return searchType;
	}

	/**
	 * Returns the mode of search. Free services, scrambled services or all
	 * services.
	 * 
	 * @return SEARCH_MODE_FTA_ONLY, SEARCH_MODE_CAS_ONLY or SEARCH_MODE_ALL
	 */
	public int getSearchMode() {
		return searchMode;
	}
    
    public int[] getSearchTSSources() {
        return tsSources;
    }

	/**
	 * Returns the type of network that is to be scanned.
	 * 
	 * @return SCAN_TYPE_HOME_NETWORK if home network is to be scanned, SCAN_TYPE_SERVICE_SCAN
	 *         if service scan is to be performed
	 */
	public int getScanType() {
		return this.scanType;
	}

	/**
	 * Gets the index at which the home network frequency is to be stored, upon
	 * successful lock during Home TS Scan. NOTE: This needs to be used only
	 * when the search type is SEARCH_TYPE_SINGLE_SCAN.
	 * 
	 * @return index at which the home network frequence is to be stored
	 */
	public int getHomeNetworkIndex() {
		return this.homeNetworkEntryPointIndex;
	}

	/**
	 * Sets the search type of the search filter.
	 * 
	 * @param searchType
	 *            SEARCH_TYPE_AUTO_SCAN or SEARCH_TYPE_SINGLE_SCAN
	 * @throws InvalidParameterException
	 *             When an invalid search type was given
	 */
	public void setSearchType(final int searchType) throws InvalidParameterException {

		if (searchType == SEARCH_TYPE_AUTO_SCAN
				|| searchType == SEARCH_TYPE_SINGLE_SCAN) {
			this.searchType = searchType;
		} else {
			throw new InvalidParameterException(
					0,
					"Invalid Search Type. Should be SEARCH_TYPE_AUTO_SCAN or SEARCH_TYPE_SINGLE_SCAN");
		}
	}

	/**
	 * Sets the mode of search of the search filter
	 * 
	 * @param searchMode
	 *            SEARCH_MODE_FTA_ONLY, SEARCH_MODE_CAS_ONLY or SEARCH_MODE_ALL
	 * @throws InvalidParameterException
	 *             When an invalid search mode was given
	 */
	public void setSearchMode(final int searchMode) throws InvalidParameterException {

		if ((searchMode == SEARCH_MODE_ALL)
				|| (searchMode == SEARCH_MODE_CAS_ONLY)
				|| (searchMode == SEARCH_MODE_FTA_ONLY)) {
			this.searchMode = searchMode;
		} else {
			throw new InvalidParameterException(0, "Invalid Search Mode");
		}

	}

	public void setNetworkType(final int networkType)
			throws InvalidParameterException {

		if (networkType == NetworkInformation.NETWORK_INFO_TYPE_SATELLITE
				|| networkType == NetworkInformation.NETWORK_INFO_TYPE_CABLE
				|| networkType == NetworkInformation.NETWORK_INFO_TYPE_CABLE_PRESET
				|| networkType == NetworkInformation.NETWORK_INFO_TYPE_TERRESTRIAL
				|| networkType == NetworkInformation.NETWORK_INFO_TYPE_ISDB_TERRESTRIAL
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
				|| networkType == NetworkInformation.NETWORK_INFO_TYPE_ATSC_TERRESTRIAL
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//
				||networkType == NetworkInformation.NETWORK_INFO_TYPE_IP
				){
			this.networkType = networkType;
		} else {
			throw new InvalidParameterException(0, "Invalid Network Type");
		}
	}

    public void setSearchTSSources(final int[] tsSources)
        throws IllegalArgumentException {
        if ((tsSources == null) || (tsSources.length <= 0) || (tsSources.length > this.TS_SOURCE_MAX)) {
            throw new IllegalArgumentException("Invalid TS source value");
        }
        else {
            this.tsSources = new int[tsSources.length];
            System.arraycopy(tsSources, 0, this.tsSources,0, tsSources.length);
        }
    }

	/**
	 * Sets the type of network that is to be scanned.
	 * 
	 * @param scanType
	 *            SCAN_TYPE_HOME_NETWORK if home network is to be scanned,
	 *            SCAN_TYPE_SERVICE_SCAN if service scan is to be performed
	 * @throws IllegalArgumentException
	 *             When scanType is invalid
	 */
	public void setScanType(final int scanType) throws IllegalArgumentException {

		if ((scanType < NetworkSearchFilter.SCAN_TYPE_HOME_NETWORK)
				|| (scanType > NetworkSearchFilter.SCAN_TYPE_SERVICE_SCAN)) {
			throw new IllegalArgumentException("Invalid Scan Type");
		}
		this.scanType = scanType;
	}

	/**
	 * Sets the entry point index at which the home network frequency is to be stored, upon
	 * successful lock during Home TS Scan. NOTE: This needs to be used only
	 * when the search type is SEARCH_TYPE_SINGLE_SCAN
	 * 
	 * @param index
	 *            at which the home network frequency is to be stored
	 * 
	 * @throws IllegalArgumentException
	 *             When index is invalid
	 */
	public void setHomeNetworkIndex(final int index) throws IllegalArgumentException {

		if (index < 0) {
			throw new IllegalArgumentException("Invalid home network index");
		} 
		this.homeNetworkEntryPointIndex = index;
	}

	/**
	 * Gets the flag set by application using setStopScanOnTSFound API
	 * 
	 * @return stopScan value set by application 
	 */
	public boolean getStopScanOnTSFound() {
		return this.stopScanOnTSFound;
	}

	/**
	 * Stops the scan on valid TS found.
	 * 
	 * @param stopScan
	 *            If it is True MW will stop TS scan on finding valid TS.
	 *            If it is False MW will continue scanning for all Entry points
	 */
	public void stopScanOnTSFound(boolean stopScan) {
		this.stopScanOnTSFound = stopScan;
	}
	
	/**
	 * During scan signal strength & quality monitoring is performed based on
	 * signalMonitoringRequired flag.
	 * 
	 * @param signalMonitoringRequired
	 *            If it is True MW timer logic will monitor for Signal strength
	 *            & Quality before notifying to app. If it is False MW timer
	 *            logic will not be hit and Signal strength & Quality will not
	 *            be notified.
	 */
	public void includeSignalMonitoring(boolean signalMonitoringRequired) {
		this.signalMonitoringRequired = signalMonitoringRequired;
	}
}

