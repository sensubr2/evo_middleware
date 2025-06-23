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
 *  Task/Module Name    :  com.nds.epg.servicequery								*
 *  File Name           :  SortCriteria.java    								*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to provide the sorting criteria	        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.5  $$Author:   surendras  $$Date:   Apr 30 2007 12:28:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.servicequery;

import com.nds.core.FeatureNotSupportedException;

/**
 * <p>
 * <code>SortCriteria</code> is class to provide the sorting constants and
 * Sorting methods for DVB Service database.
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
	public static final int SORT_TYPE_ALPHABETIC = 1;

	/**
	 * Constant for Channel Number Sorting.
	 */
	public static final int SORT_TYPE_CHANNEL_NUMBER = 2;

	/**
	 * Constant for sorting the auto favourite services 
	 * based on the Rank calculated by Statistics Engine.
	 */
	public static final int SORT_TYPE_RANK = 3;

	/**
	 * Constant for sorting the auto favourite services 
	 * based on the duration they are watched for.
	 */
	public static final int SORT_TYPE_TIME_SPENT = 4;

	/**
	 * Constant for sorting the auto favourite services 
	 * based on the number of times user tuned to it.
	 */
	public static final int SORT_TYPE_NO_OF_HITS = 5;

	/**
	 * Constant for sorting the services based on genre 
	 * in the order configured by broadcaster.The  sort type genre can be supported only if the genre descriptor tag  is 0xf6. 
	 *The tag support depends on the headend and client configuration.
	 */
	public static final int SORT_TYPE_GENRE = 6;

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

	public static final boolean featureEnabled = true;

	private int sortType;

	private int sortOrder;

	public SortCriteria() {
//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			this.sortType = SortCriteria.SORT_TYPE_NONE;
			this.sortOrder = SortCriteria.SORT_ORDER_NONE;
		} else
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method to get the sort type.
	 * 
	 * @return sortType. 
	 *         {@link #SORT_TYPE_NONE},
	 *         {@link #SORT_TYPE_CHANNEL_NUMBER},
	 *         {@link #SORT_TYPE_ALPHABETIC},
	 *         {@link #SORT_TYPE_RANK},
	 *         {@link #SORT_TYPE_TIME_SPENT} and
	 *         {@link #SORT_TYPE_NO_OF_HITS}.
	 */
	public int getSortType() {
//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return this.sortType;
		} else
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method to set the sort type.
	 * 
	 * @param sortType
	 *         {@link #SORT_TYPE_NONE},
	 *         {@link #SORT_TYPE_CHANNEL_NUMBER},
	 *         {@link #SORT_TYPE_ALPHABETIC},
	 *         {@link #SORT_TYPE_RANK},
	 *         {@link #SORT_TYPE_TIME_SPENT}
	 *         {@link #SORT_TYPE_NO_OF_HITS} and
	 *		   {@link #SORT_TYPE_GENRE}.
	 * 
	 * @exception throws IllegalArgumentException if sort type is other than
	 *            above mentioned
	 * 
	 */
	public void setSortType(final int sortType) throws IllegalArgumentException {
//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if (sortType < SortCriteria.SORT_TYPE_NONE
					|| sortType > SortCriteria.SORT_TYPE_GENRE) {
				throw new IllegalArgumentException("Invalid sort type");
			}
			this.sortType = sortType;
		} else
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method to get the sort order.
	 * 
	 * @return sortOrder. {@link #SORT_ORDER_NONE},
	 *         {@link #SORT_ORDER_ASCENDING} and {@link #SORT_ORDER_DESCENDING}.
	 * 
	 */
	public int getSortOrder() {
//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return this.sortOrder;
		} else
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method to set the sort order.
	 * 
	 * @param sortOrder
	 *		   {@link #SORT_ORDER_NONE},
	 *         {@link #SORT_ORDER_ASCENDING} and {@link #SORT_ORDER_DESCENDING}.
	 * 
	 * @exception throws IllegalArgumentException if sort order is other than
	 *            above mentioned
	 * 
	 */
	public void setSortOrder(final int sortOrder) throws IllegalArgumentException {
//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if (sortOrder < SortCriteria.SORT_ORDER_NONE
					|| sortOrder > SortCriteria.SORT_ORDER_DESCENDING) {
				throw new IllegalArgumentException("Invalid sort order");
			}
			this.sortOrder = sortOrder;
		} else
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}
}	
