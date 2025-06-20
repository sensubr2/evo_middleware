/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  MetadataSortCriteria.java
 *  Author              :  Sunil Kumar R
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.metadata;

import com.nds.epg.appbase.SortCriteria;

/**
 * <p>
 * <code>MetadataSortCriteria</code> provide the application with Metadata
 * results sorted based on sort type. This also provides the different sorting
 * type constants using which application can get the sorted metadata results.
 * </p>
 * 
 */
public class MetadataSortCriteria implements SortCriteria {

	/* NOTE: THESE CONSTANTS NEEDS TO HAVE THE SAME VALUE AS DEFINED IN APIMDM.h */
	/**
	 * Constant to indicate that the sort type is Priority.
	 */
	public static final int SORT_TYPE_PRIORITY = 0;

	/**
	 * Constant to indicate that the sort type is Expiration date/time.
	 */
	public static final int SORT_TYPE_EXPIRY_DATE_TIME = 1;

	/*
	 * Variable to store the order in which the result list should be provided
	 * to the Application.<br> Sort order can be any one from {@link
	 * #SORT_ORDER_NONE}/ {@link #SORT_ORDER_ASCENDING}/ {@link
	 * #SORT_ORDER_DESCENDING}
	 */
	private int order;

	/*
	 * Variable to store the sort type in which the result list should be
	 * provided to the Application.<br> Sort order can be any one from {@link
	 * #SORT_TYPE_NONE}/ {@link #SORT_TYPE_PRIORITY}/ {@link
	 * #SORT_TYPE_EXPIRY_DATE_TIME}
	 */
	private int type;
	
	/*
	 * In APIMdm.h, the value configured for SORT_ORDER_ASCENDING = 0,
	 * So this private constant is added to map the value with MDM.
	 */
	private static final int ASCENDING = 0;

	/*
	 * In APIMdm.h, the value configured for SORT_ORDER_DESCENDING = 1,
	 * So this private constant is added to map the value with MDM.
	 */
	private static final int DESCENDING = 1;

	/**
	 * Default constructor to get the <code>MetadataSortCriteria</code> object.
	 */
	public MetadataSortCriteria() {
		this.order = SortCriteria.SORT_ORDER_NONE;
		this.type = SortCriteria.SORT_ORDER_NONE;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.SortCriteria#setOrder(int)
	 */
	public void setOrder(final int order) throws IllegalArgumentException {
		if (order < SortCriteria.SORT_ORDER_NONE
				|| order > SortCriteria.SORT_ORDER_DESCENDING) {
			throw new IllegalArgumentException();
		}
		// Since in APIMdm.h, the value configured for SORT_ORDER_DESCENDING = 1
		// and SORT_ORDER_ASCENDING = 0, so the mapping is done as per the
		// values defined in APIMdm.h;
		if (order == SortCriteria.SORT_ORDER_DESCENDING) {
			this.order = DESCENDING;
		} else if (order == SortCriteria.SORT_ORDER_ASCENDING) {
			this.order = ASCENDING;
		} else {
			this.order = SortCriteria.SORT_ORDER_NONE;
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.SortCriteria#setType(int)
	 */
	public void setType(final int sortType) throws IllegalArgumentException {
		if (type < SortCriteria.SORT_ORDER_NONE
				|| type > SORT_TYPE_EXPIRY_DATE_TIME) {
			throw new IllegalArgumentException();
		}
		this.type = sortType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.SortCriteria#getOrder()
	 */
	public int getOrder() {
		if (this.order == DESCENDING) {
			this.order = SortCriteria.SORT_ORDER_DESCENDING;
		} else if (this.order == ASCENDING) {
			this.order = SortCriteria.SORT_ORDER_ASCENDING;
		} else {
			this.order = SortCriteria.SORT_ORDER_NONE;
		}
		return this.order;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.SortCriteria#getType()
	 */
	public int getType() {
		return this.type;
	}
}
