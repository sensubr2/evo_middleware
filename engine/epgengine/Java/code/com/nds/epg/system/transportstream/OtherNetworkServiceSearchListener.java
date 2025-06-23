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
 *  File Name           :  NetworkInfoList.java    	                         	*
 *  Author              :  Ramaraj Bijur                              			*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various other network service *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   ramarajb  $$Date:   Dec 30 2006 13:16:06  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.Locator;

/**
 * Listener to get the Other Netowork Service Scan status information.
 */
public interface OtherNetworkServiceSearchListener {

	/**
	 * Status to indicate the search is started.
	 */
	public static final int SEARCH_STARTED = 1;

	/**
	 * Status to indicate the search is in progress.
	 */
	public static final int SEARCH_PROGRESS = 2;

	/**
	 * Status to indicate the search founds new trasport.
	 */
	public static final int SEARCH_FOUND_NEW_TRANSPORT = 3;

	/**
	 * Status to indicate the search found new service.
	 */
	public static final int SEARCH_FOUND_NEW_SERVICE = 4;

	/**
	 * Status to indicate the search found service on home network.
	 */
	public static final int SEARCH_FOUND_HOME_NW_SERVICE = 5;

	/**
	 * Status to indicate the search is completed
	 */
	 
	public static final int SEARCH_COMPLETED = 6;

	/**
	 * Callback to indicate the service scan status and the services found
	 * 
	 * @param status
	 * @param loc
	 */
	public void notifyServiceSearchStatus(int status, Locator loc);

}
