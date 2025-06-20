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
 *  File Name           :  FavouriteFilter.java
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

import com.nds.core.epg.user.FavouriteServiceListFilterImpl;
import com.nds.epg.appbase.InvalidParameterException;

/**
 * This filter <code>FavouriteServiceListFilter</code> is used to get the
 * favourite service list. The filter can be used to retrieve either only those
 * services that are set as favourite with no empty slots in between, or the
 * entire list including the empty slots (if any) from Engine.
 *
 */
public abstract class FavouriteServiceListFilter {

	/**
	 * Filter type used to get only those services that are set as favourite.
	 * The list retrieved by using this filter does not contain any empty slots.
	 */
	public static final int LIST_TYPE_FAVOURITE = 1;

	/**
	 * Filter type used to get only those services that are set as favourite.
	 * The list retrieved by using this filter neither contains any empty slots
	 * nor duplicate services.
	 */
	public static final int LIST_TYPE_FAVOURITE_UNIQUE = 2;
	
	/**
	 * Filter used to get the entire favourite service list. This list may
	 * contain the empty slots based on how the application is using the
	 * favourite service list.
	 */
	public static final int LIST_TYPE_ALL = 3;

	/**
	 * Gets the filter object used to retrieve the favourite service list
	 *
	 * @return FavouriteServiceListFilter Object
	 */
	static public FavouriteServiceListFilter getFavouriteServiceListFilter() {
		return new FavouriteServiceListFilterImpl();
	}

	/**
	 * Gets the filter value set
	 *
	 * @return
	 *		returns the filter type which can be LIST_TYPE_FAVORITE or LIST_TYPE_ALL
	 */
	public abstract int getFilterType();

	/**
	 * Checks if the two filter objects are equal or not
	 *
	 * @param filterObj
	 *
	 * @return true if the two filter objects are equal, false otherwise
	 */
	public abstract boolean isEqual(FavouriteServiceListFilter filterObj);

	/**
	 * Sets the filter value
	 *
	 * @param listType
	 * 			the identifier can have the value of either LIST_TYPE_FAVOURITE or LIST_TYPE_ALL
	 * @throws InvalidParameterException
	 * 			if the value of listType is invalid
	 */
	public abstract void setFilterType(int listType)
			throws InvalidParameterException;

}
