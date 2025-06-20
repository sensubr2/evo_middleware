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
 *  File Name           :  OtherNetworkSearchFilter.java	            		*
 *  Author              :  Raghu G                                       		*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Filter used when the other network services are		*
 *  					   to be searched. 										*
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

import com.nds.core.epg.system.transportstream.OtherNetworkSearchFilterImpl;
import com.nds.epg.appbase.InvalidParameterException;

public abstract class OtherNetworkSearchFilter {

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
	 * Returns an instance of the OtherNetworkSearchFilter.
	 * 
	 * @return OtherNetworkSearchFilter with the default search mode as
	 *         SEARCH_MODE_ALL and default search type
	 *         asSEARCH_TYPE_SINGLE_SCAN.
	 */
	public static OtherNetworkSearchFilter getOtherNetworkSearchFilter() {
		return (OtherNetworkSearchFilter) (new OtherNetworkSearchFilterImpl());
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
	 * Sets the search type of the search filter.
	 * 
	 * @param searchType
	 *            SEARCH_TYPE_AUTO_SCAN or SEARCH_TYPE_SINGLE_SCAN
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

}
