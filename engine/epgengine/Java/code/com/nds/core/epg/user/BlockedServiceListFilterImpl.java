/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Implementation
 *  Task/Module Name    :  com.nds.epg.user
 *  File Name           :  BlockedServiceListFilter.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.user;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.user.BlockedServiceListFilter;

/**
 * This filter <code>BlockedServiceListFilter</code> is used to get the
 * blocked service list. The filter can be used to retrieve either only those
 * services that are set as blocked with no empty slots in between, or the
 * entire list including the empty slots (if any) from Engine.
 * 
 */
public class BlockedServiceListFilterImpl extends BlockedServiceListFilter {

	private int filterType;

	/**
	 * Constructor that initialises the default filter to LIST_ALL
	 */
	public BlockedServiceListFilterImpl() {
		/* Default Constructor */
	}

	/**
	 * Constructor that initialises the default filter to the filter object
	 * passed
	 */
	public BlockedServiceListFilterImpl(final BlockedServiceListFilter filter) {
		this.filterType = filter.getFilterType();
	}

	/**
	 * Checks if two filter objects are equal.
	 * 
	 * @see com.nds.epg.user.FavouriteServiceListFilter#isEqual(com.nds.epg.user.FavouriteServiceListFilter)
	 */
	public boolean isEqual(final BlockedServiceListFilter filterObj) {
		boolean equals = false;
		if (filterObj != null) {
			equals = (boolean) (this.filterType == filterObj.getFilterType());
		}
		return equals;
	}

	/**
	 * Gets the filter value set
	 * 
	 * @return
	 */
	public int getFilterType() {
		return this.filterType;
	}

	/**
	 * Sets the filter value
	 * 
	 * @param filter
	 * @throws InvalidParameterException
	 */
	public void setFilterType(final int filterType) throws InvalidParameterException {
		this.filterType = filterType;
	}
}
