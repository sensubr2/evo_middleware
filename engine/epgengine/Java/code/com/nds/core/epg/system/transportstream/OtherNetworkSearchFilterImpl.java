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
 *  Task/Module Name    :  com.nds.core.epg.system.transportstream				*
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
 *  $Revision:   1.0  $$Author:   raghug  $$Date:   Apr 30 2007 12:56:46  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.transportstream.OtherNetworkSearchFilter;

public class OtherNetworkSearchFilterImpl extends OtherNetworkSearchFilter {

	private int searchType;

	private int searchMode;

	/**
	 * Empty constructor
	 */
	public OtherNetworkSearchFilterImpl() {
		this.searchMode = OtherNetworkSearchFilter.SEARCH_MODE_ALL;
		this.searchType = OtherNetworkSearchFilter.SEARCH_TYPE_SINGLE_SCAN;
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

	/**
	 * Sets the search type of the search filter.
	 * 
	 * @param searchType
	 *            SEARCH_TYPE_AUTO_SCAN or SEARCH_TYPE_SINGLE_SCAN
	 * @throws InvalidParameterException
	 *             When an invalid search type was given
	 */
	public void setSearchType(int searchType) throws InvalidParameterException {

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
	public void setSearchMode(int searchMode) throws InvalidParameterException {
		
		if ((searchMode == SEARCH_MODE_ALL)
				|| (searchMode == SEARCH_MODE_CAS_ONLY)
				|| (searchMode == SEARCH_MODE_FTA_ONLY)) {
			this.searchMode = searchMode;
		} else {
			throw new InvalidParameterException(0, "Invalid Search Mode");
		}

	}

}
