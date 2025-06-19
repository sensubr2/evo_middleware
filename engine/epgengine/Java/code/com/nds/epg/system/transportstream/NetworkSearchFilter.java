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
 *  Task/Module Name    :  com.nds.epg.system.transportstream			*
 *  File Name           :  NetworkSearchFilter.java	            		*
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
 *  $Revision:   1.0  $$Author:   raghug  $$Date:   Apr 30 2007 12:48:50  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

import com.nds.core.epg.system.transportstream.NetworkSearchFilterImpl;
import com.nds.epg.appbase.InvalidParameterException;

public abstract class NetworkSearchFilter {

	/**
	 * Search Type - Auto Scan
	 */
	public static final int SEARCH_TYPE_AUTO_SCAN = 0x00;

	/**
	 * Search Type - Single Scan
	 */
	public static final int SEARCH_TYPE_SINGLE_SCAN = 0x01;

	/**
	 * Search Mode - Search for free services only
	 */
	public static final int SEARCH_MODE_FTA_ONLY = 0x01;

	/**
	 * Search Mode - search for scrambled services only
	 */
	public static final int SEARCH_MODE_CAS_ONLY = 0x02;
	
	/**
	 * Search Mode - search for all kinds of services
	 */
	public static final int SEARCH_MODE_ALL = 0x04;

	/**
	 * Scan Type - Type of scan to perform: home network scan
	 */
	public static final int SCAN_TYPE_HOME_NETWORK = 0x01;

	/**
	 * Scan Type - Type of scan to perform: other network service scan
	 * 
	 */
	public static final int SCAN_TYPE_SERVICE_SCAN = 0x02;

	/**
	 * TS Source - Home TS stored in NVRAM
	 */
	public static final int TS_SOURCE_HOME_TS = 0x00;

	/**
	 * TS Source - entry point stored in NVRAM. 
	 * <p>
	 * Not supported currently. This is for future use. (ULive00964640 postponed).
	 */
	public static final int TS_SOURCE_DEFAULT_ENTRY = 0x01;

	/**
	 * TS Source - TS Scanned & Stored
	 */
	public static final int TS_SOURCE_STORED_SERVICE = 0x02;

	/**
	 * TS Source - client defined TS list
	 */
	public static final int TS_SOURCE_PRE_DEFINED = 0x03;

	/**
	 * TS Source - TS formed with parameters given by application
	 */
	public static final int TS_SOURCE_APPLICATION = 0x04;

	/**
	 * TS Source - TS list from NIT
	 */
	public static final int TS_SOURCE_NIT = 0x05;

	/**
	 * Maximum number of TS source types that is supported for scan. NOTE:
	 * Remember to change this value on changing above TS types.
	 */
	public static final int TS_SOURCE_MAX = 0x06;

	/**
	 * Returns an instance of the OtherNetworkSearchFilter.
	 * 
	 * @return OtherNetworkSearchFilter with the default search mode as
	 *         SEARCH_MODE_ALL and default search type
	 *         asSEARCH_TYPE_SINGLE_SCAN.
	 */
	public static NetworkSearchFilter getOtherNetworkSearchFilter() {
		return new NetworkSearchFilterImpl();
	}

	/**
	 * Returns the type of search to be performed.
	 * 
	 * @return SEARCH_TYPE_AUTO_SCAN or SEARCH_TYPE_SINGLE_SCAN
	 */
	public abstract int getSearchType();

	/**
	 * Returns the mode of search. Free services, scrambled services or all
	 * services.
	 * 
	 * @return SEARCH_MODE_FTA_ONLY, SEARCH_MODE_CAS_ONLY or SEARCH_MODE_ALL
	 */
	public abstract int getSearchMode();

	/**
	 * Returns the list of TS source Types used to form delivery list for
	 * network scan. Delivery descriptor list will be used for scan in the same
	 * order it is listed.
	 * 
	 * @return list might have TS_SOURCE_HOME_TS, TS_SOURCE_STORED_SERVICE or
	 *         TS_SOURCE_PRE_DEFINED
	 */
	public abstract int[] getSearchTSSources();

	/**
	 * Returns the type of network that is to be scanned.
	 * 
	 * @return {@link NetworkSearchFilter#SCAN_TYPE_HOME_NETWORK} if home
	 *         network is to be scanned,
	 *         {@link NetworkSearchFilter#SCAN_TYPE_SERVICE_SCAN} if service
	 *         scan is to be performed
	 */
	public abstract int getScanType();

	/**
	 * Gets the entry point index at which the home network frequency is to be
	 * stored, upon successful lock during Home TS Scan. NOTE: This needs to be
	 * used only when the search type is
	 * NetworkSearchFilter.SEARCH_TYPE_SINGLE_SCAN.
	 * 
	 * @return index at which the home network frequence is to be stored
	 */
	public abstract int getHomeNetworkIndex();

	/**
	 * Gets the flag set by application using setStopScanOnTSFound API
	 * 
	 * @return stopScan value set by application 
	 */
	public abstract boolean getStopScanOnTSFound();

	/**
	 * Sets the search type of the search filter.
	 * 
	 * @param searchType
	 *            SEARCH_TYPE_AUTO_SCAN or SEARCH_TYPE_SINGLE_SCAN.
	 * 
	 *            NOTE: For a TERRESTRIAL box, single scan is performed on a
	 *            range of delivery descriptors. Hence, if EPG needs to perform
	 *            single terrestrial scan, then it needs to set the same start
	 *            and end frequencies with step size equal to 0.
	 * 
	 * @throws InvalidParameterException
	 *             When an invalid search type was given
	 */
	public abstract void setSearchType(int searchType)
			throws InvalidParameterException;

	/**
	 * Sets the mode of search of the search filter
	 * 
	 * @param searchMode
	 *            SEARCH_MODE_FTA_ONLY, SEARCH_MODE_CAS_ONLY or SEARCH_MODE_ALL
	 * @throws InvalidParameterException
	 *             When an invalid search mode was given
	 */
	public abstract void setSearchMode(int searchMode)
			throws InvalidParameterException;

	public abstract void setNetworkType(int networkType)
			throws InvalidParameterException;

	/**
	 * Sets the list of TS sources to be used to get the delivery descriptor
	 * list for network scan.
	 *<p>
	 * NOTE: If TS sources are not set by application, TS_SOURCE_APPLICATION
	 * will be considered as TS source by default.
	 * 
	 * @param tsSources
	 *            It will be a list that can have TS_SOURCE_HOME_TS,
	 *            TS_SOURCE_STORED_SERVICE, TS_SOURCE_PRE_DEFINED. TS will be
	 *            built for scan in the same order as it is provided by
	 *            Application. For Example:<code>
	              int tsSources[] = {TS_SOURCE_HOME_TS, TS_SOURCE_STORED_SERVICE, TS_SOURCE_PRE_DEFINED};
	              filterObj.setSearchTsSourceTypes(tsSources);
	              </code>
	 * 
	 * @throws IllegalArgumentException
	 *             When list of TS source is invalid
	 */
	public abstract void setSearchTSSources(int[] tsSources)
			throws IllegalArgumentException;

	/**
	 * Sets the type of network that is to be scanned.
	 * 
	 * @param scanType
	 *            {@link NetworkSearchFilter#SCAN_TYPE_HOME_NETWORK} if home
	 *            network is to be scanned,
	 *            {@link NetworkSearchFilter#SCAN_TYPE_SERVICE_SCAN} if service
	 *            scan is to be performed
	 * @throws IllegalArgumentException
	 *             When scanType is invalid
	 */
	public abstract void setScanType(int scanType)
			throws IllegalArgumentException;

	/**
	 * Sets the entry point index at which the home network frequency is to be
	 * stored, upon successful lock during Home TS Scan. NOTE: This needs to be
	 * used only when the search type is
	 * NetworkSearchFilter.SEARCH_TYPE_SINGLE_SCAN for Terrestrial Home TS Scan
	 * 
	 * @param index
	 *            at which the home network frequency is to be stored
	 * 
	 * @throws IllegalArgumentException
	 *             When index is invalid
	 */
	public abstract void setHomeNetworkIndex(int index)
			throws IllegalArgumentException;

	/**
	 * Stops the scan on valid TS found.
	 * 
	 * @param stopScan
	 *            If it is True MW will stop TS scan on finding valid TS.
	 *            If it is False MW will continue scanning for all Entry points
	 */
	public abstract void stopScanOnTSFound(boolean stopScan);
	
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
	public abstract void includeSignalMonitoring(
			boolean signalMonitoringRequired);
}
