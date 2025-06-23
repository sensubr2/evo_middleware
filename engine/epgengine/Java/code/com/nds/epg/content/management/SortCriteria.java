/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.content.management
 *  File Name           :  SortCriteria.java
 *  Author              :  Asha Thampi
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     $$Author:     $$Date:   Oct 22 2012 12:00:02  $
 *
 ******************************************************************************/

package com.nds.epg.content.management;

public class SortCriteria {

	/**
	 * Constant for sort order NONE.
	 */

	public static final byte SORT_ORDER_NONE = 0;

	/**
	 * Sort Order - Ascending
	 */
	public static final byte SORT_ORDER_ASCENDING = 1;

	/**
	 * Sort Order - Descending
	 */
	public static final byte SORT_ORDER_DESCENDING = 2;

	/**
	 * Constant for sort type NONE.
	 */
	public static final int SORT_TYPE_NONE = 0;
	/**
	 * Sort Option for a content collection based on the creation date.
	 */
	public static final int SORT_TYPE_CREATION_DATE = 1;

	/**
	 * Sort option for a content collection based on the name.
	 */
	public static final int SORT_TYPE_NAME = 2;

	private int type;
	private int order;

	public SortCriteria() {
		this.order = SortCriteria.SORT_ORDER_NONE;
		this.type = SortCriteria.SORT_TYPE_NONE;
	}

     /**
	 * Method to set the sort type.
	 * 
	 * @param sortType
	 * 			  Specifies the sort type on which sorting has to be performed.
	 * 
	 *  <p>
	 *  <b>Note:</b> Instead of defining one more constant for 
	 *  SORT_TYPE, reusing the same constant({@link #SORT_ORDER_NONE) of SORT_ORDER.
	 *   </p>
	 * 
	 * @throws IllegalArgumentException
	 *             if invalid sort type is provided.
	 */
	public void setType(final int sortType) throws IllegalArgumentException {
		if ((sortType < ContentCollectionSortType.SORT_TYPE_NONE)
				|| (sortType > ContentCollectionSortType.SORT_TYPE_NAME)) {
			throw new IllegalArgumentException("Invalid Sort Type");
		}
		this.type = sortType;
	}

	/**
	 * Method to set the sorting order.
	 * 
	 * @param order
	 *            Sorting Order ({@link #SORT_ORDER_ASCENDING} or
	 *            {@link #SORT_ORDER_DESCENDING})
	 * 
	 * @throws IllegalArgumentException
	 *             if sort order is other than above mentioned
	 */

	public void setOrder(final int order) throws IllegalArgumentException {
		if ((order < SORT_ORDER_NONE) || (order > SORT_ORDER_DESCENDING)) {
			throw new IllegalArgumentException("Invalid Sort Order");
		}
		this.order = order;
	}

	/**
	 * Method to get the sort type.
	 * 
	 * @return sortType. Sort Type set previously using {@link #setType(int)}
	 */

	public int getType() {
		return this.type;
	}

	/**
	 * Method to get the sort order.
	 * 
	 * @return sortOrder. {@link #SORT_ORDER_NONE},
	 *         {@link #SORT_ORDER_ASCENDING} and {@link #SORT_ORDER_DESCENDING}.
	 * 
	 */
	public int getOrder() {
		return this.order;
	}
}
