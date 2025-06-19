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

package com.nds.epg.user;

import com.nds.core.epg.user.BlockedServiceListFilterImpl;
import com.nds.epg.appbase.InvalidParameterException;

/**
 * This filter <code>BlockedServiceListFilter</code> is used to get the
 * blocked service list. The filter can be used to retrieve either only those
 * services that are set as blocked with no empty slots in between, or the
 * entire list including the empty slots (if any) from Engine.
 *
 */
public abstract class BlockedServiceListFilter {

	/**
	 * Filter type used to get only those services that are set as blocked.
	 * The list retrieved by using this filter does not contain any empty slots.
	 */
	public static final int LIST_TYPE_BLOCKED = 1;

	/**
	 * Filter used to get the entire favorite service list. This list may
	 * contain the empty slots based on how the application is using the
	 * favourite service list.
	 */
	public static final int LIST_TYPE_ALL = 2;

	/**
	 * Gets the filter object used to retrieve the blocked service list
	 *
	 * @return	 BlockedServiceListFilter Object
	 */
	static public BlockedServiceListFilter getBlockedServiceListFilter() {
		return new BlockedServiceListFilterImpl();
	}

	/**
	 * Checks if the two filter objects are equal or not
	 *
	 * @param filterObj
	 * @return true if the two filter objects are equal, false otherwise
	 */
	public abstract boolean isEqual(BlockedServiceListFilter filterObj);

	/**
	 * Gets the filter value set
	 *
	 * @return the filterType which can be LIST_TYPE_BLOCKED or LIST_TYPE_ALL
	 */
	public abstract int getFilterType();

	/**
	 * Sets the filter value
	 *
	 * @param filter
	 * 			indicates the value of the filter object which can be LIST_TYPE_BLOCKED or LIST_TYPE_ALL
	 *
	 * @throws InvalidParameterException
	 *			throws this exception if the value of filter is invalid
	 *
	 */
	public abstract void setFilterType(int filter)
			throws InvalidParameterException;

}
