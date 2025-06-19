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
 *  Task/Module Name    :  com.nds.epg.si.service								*
 *  File Name           :  CompsiteServiceFilter.java    						*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.5  $$Author:   surendras  $$Date:   Apr 30 2007 12:28:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
package com.nds.core.epg.servicequery;

import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.si.service.ServiceFilter;

public class CompositeServiceFilterImpl extends CompositeServiceFilter {

	public EPGServiceListFilterImpl[] compositeFilter = null;

	public int filterCount = 0;

	private static byte MAX_ALLOWED_SERVICE_FILTERS = 5;

	public CompositeServiceFilterImpl() {
		compositeFilter = new EPGServiceListFilterImpl[MAX_ALLOWED_SERVICE_FILTERS];

	}

	public boolean add(final ServiceFilter filter) {
		int index = 0;
		boolean added = false;
		boolean canAdd = true;
		EPGServiceListFilterImpl epgServListFilter = null;

		if (filter instanceof EPGServiceListFilter != true) {
			throw new ClassCastException();
		}

		if (null == filter) {
			throw new IllegalArgumentException("Given object is null");
		}

		epgServListFilter = (EPGServiceListFilterImpl) filter;
		if (epgServListFilter.getNetworkType() == (EPGServiceListFilter.NETWORK_TYPE_BROADCASTER_NETWORK | EPGServiceListFilter.NETWORK_TYPE_OTHER_NETWORK)) {
			throw new IllegalArgumentException(
					"More than one Network Type can not be set");
		}

		/* More than one same network type should not be allow */
		if (filterCount < MAX_ALLOWED_SERVICE_FILTERS) {
			for (index = 0; index < filterCount; ++index) {
				if (this.compositeFilter[index].getNetworkType() == epgServListFilter
						.getNetworkType()
						&& this.compositeFilter[index].getUserID() == epgServListFilter
								.getUserID()) {
					this.compositeFilter[index] = epgServListFilter;
					added = true;
					break;
				}
			}

			if (added == false) {
				for (index = 0; index < filterCount; ++index) {
					if (((this.compositeFilter[index].getUserID() != 0) && (epgServListFilter
							.getUserID() != 0))
							&& (this.compositeFilter[index].getUserID() != epgServListFilter
									.getUserID())) {
						/* Multi user ID query is not supported */
						canAdd = false;
						break;
					} else if ((this.compositeFilter[index].getUserID() != 0)
							&& (this.compositeFilter[index].getUserID() == epgServListFilter
									.getUserID())
							&& (this.compositeFilter[index].getNetworkType() == epgServListFilter
									.getNetworkType())) {
						/* To avoid duplicate favourite filter */
						canAdd = false;
						break;
					} else if ((this.compositeFilter[index].getUserID() != 0)
							&& (epgServListFilter.getBlock() == EPGServiceListFilter.BLOCK)) {
						/* Favourite with Blocked filter is not suported */
						canAdd = false;
						break;
					} else if ((this.compositeFilter[index].getUserID() != 0)
							&& (epgServListFilter.getAutoFavourite() == EPGServiceListFilter.AUTO_FAVORITE)) {
						/* Favourite with Auto Favourite filter is not suported */
						canAdd = false;
						break;
					} else if ((this.compositeFilter[index].getBlock() == EPGServiceListFilter.BLOCK)
							&& (epgServListFilter.getAutoFavourite() == EPGServiceListFilter.AUTO_FAVORITE)) {
						/* Blocked with Auto Favourite filter is not suported */
						canAdd = false;
						break;
					} else if ((this.compositeFilter[index].getAutoFavourite() == EPGServiceListFilter.AUTO_FAVORITE)
							&& ((epgServListFilter.getUserID() != 0) || (epgServListFilter
									.getBlock() == EPGServiceListFilter.BLOCK))) {
						/*
						 * Auto Favourite with Favourite or Blocked filter is
						 * not suported
						 */
						canAdd = false;
						break;
					}  else if (this.compositeFilter[index].getServiceExclusionFilter() != null) {
							       if ((this.compositeFilter[index].getServiceExclusionFilter().getUserListSourceMask() == EPGServiceListFilter.USER_ID_SOURCE_SKIPPED_SERVICE_MASK) 
										&& ((epgServListFilter.getUserID() != 0) || (epgServListFilter.getUserListSource() == EPGServiceListFilter.SKIPPED_SERVICE ))) {
									/*
									 * skipped with service exclusion is not supported
									 */
									canAdd = false;
									break;
								}
						} else if (epgServListFilter.getServiceExclusionFilter() !=null) {
							       if ((this.compositeFilter[index].getUserListSource() == EPGServiceListFilter.SKIPPED_SERVICE) 
										&& ((epgServListFilter.getUserID() != 0) || (epgServListFilter.getServiceExclusionFilter().getUserListSourceMask() == EPGServiceListFilter.USER_ID_SOURCE_SKIPPED_SERVICE_MASK ))) {
									/*
									 * service exclusion with skipped is not supported
									 */
									canAdd = false;
									break;
								}
					} else if ((this.compositeFilter[index].getBlock() == EPGServiceListFilter.BLOCK)
							&& ((epgServListFilter.getUserID() != 0))) {
						/* Blocked with Favourite filter is not suported */
						canAdd = false;
						break;
					} else if ((this.compositeFilter[index].getUserListSource() != 0)
							&& (epgServListFilter.getUserListSource() != 0)
							&& (this.compositeFilter[index].getUserListSource() != epgServListFilter
									.getUserListSource())) {
						canAdd = false;
						break;
					} else if (this.compositeFilter[index].getNetworkType() == EPGServiceListFilter.NETWORK_TYPE_OTHER_NETWORK) {
						if ((this.compositeFilter[index]
								.getOtherNetworkServiceListSource() == EPGServiceListFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_SEARCH)
								|| ((this.compositeFilter[index]
										.getOtherNetworkServiceListSource() != EPGServiceListFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_SEARCH) && (epgServListFilter
										.getOtherNetworkServiceListSource() == EPGServiceListFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_SEARCH))) {
							/*
							 * Multiple filter is not support on other network
							 * search list
							 */
							canAdd = false;
							break;
						}
					}
				}

				if ((epgServListFilter.getUserListSource() != 0)
						&& (epgServListFilter.getUserID() == 0)) {
					/* user id need to set along with user list source */
					canAdd = false;
				}

				if (canAdd == true) {
					this.compositeFilter[filterCount] = (EPGServiceListFilterImpl) filter;
					++filterCount;
					added = true;
				}
			}
		}
		return added;
	}
}
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//

