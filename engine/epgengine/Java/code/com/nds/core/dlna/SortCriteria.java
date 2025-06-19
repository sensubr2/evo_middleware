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
 *  Task/Module Name    :  com.nds.core.dlna									*
 *  File Name           :  SortCriteria.java    								*
 *  Author              :  Vijay Prakash                                        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to provide the sorting criteria for DLNA   *
 *          				device browsing. 									*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   vijayp  $$Date:    12:28:18  $ 				*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * <p>
 * <code>SortCriteria</code> is class to provide the constants and methods for
 * specifying Sort options while browsing for content on a DLNA device.
 * </p>
 */
public class SortCriteria {
	/**
	 * Constant for sort type NONE.
	 */
	public static final int SORT_TYPE_NONE = 0;

	/**
	 * Constant for Alphabetic sorting.
	 */
	public static final int SORT_TYPE_TITLE = 1;

	/**
	 * Constant for Sort Order None.
	 */
	public static final int SORT_ORDER_NONE = 0;

	/**
	 * Constant for Sort Order in Ascending Order.
	 */
	public static final int SORT_ORDER_ASCENDING = 1;

	/**
	 * Constant for Sort Order in Descending Order.
	 */
	public static final int SORT_ORDER_DESCENDING = 2;

	private int sortType;

	private int sortOrder;

	public SortCriteria() {
		this.sortType = SortCriteria.SORT_TYPE_NONE;
		this.sortOrder = SortCriteria.SORT_ORDER_NONE;
	}

	/**
	 * Method to get the sort type.
	 * 
	 * @return sortType. {@link #SORT_TYPE_NONE}, {@link #SORT_TYPE_TITLE}.
	 */
	public int getSortType() {
		return this.sortType;
	}

	/**
	 * Method to set the sort type.
	 * 
	 * @param sortType
	 *            {@link #SORT_TYPE_NONE}, {@link #SORT_TYPE_TITLE}.
	 * 
	 * @exception throws
	 *                IllegalArgumentException if sort type is other than above
	 *                mentioned
	 */
	public void setSortType(int sortType) throws IllegalArgumentException {
		if (sortType < SortCriteria.SORT_TYPE_NONE
				|| sortType > SortCriteria.SORT_TYPE_TITLE) {
			throw new IllegalArgumentException();
		}
		this.sortType = sortType;
	}

	/**
	 * Method to get the sort order.
	 * 
	 * @return sortOrder. {@link #SORT_ORDER_NONE},
	 *         {@link #SORT_ORDER_ASCENDING} and {@link #SORT_ORDER_DESCENDING}.
	 * 
	 */
	public int getSortOrder() {
		return this.sortOrder;
	}

	/**
	 * Method to set the sort order.
	 * 
	 * @param sortOrder
	 *            {@link #SORT_ORDER_NONE}, {@link #SORT_ORDER_ASCENDING} and
	 *            {@link #SORT_ORDER_DESCENDING}.
	 * 
	 * @exception throws
	 *                IllegalArgumentException if sort order is other than above
	 *                mentioned
	 * 
	 */
	public void setSortOrder(int sortOrder) throws IllegalArgumentException {
		if (sortOrder < SortCriteria.SORT_ORDER_NONE
				|| sortOrder > SortCriteria.SORT_ORDER_DESCENDING) {
			throw new IllegalArgumentException();
		}
		this.sortOrder = sortOrder;
	}
}
//[FEATURE_MEDIA_EXTENDER_END]//