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
 *  Task/Module Name    :  com.nds.epg.appbase
 *  File Name           :  SortCriteria.java
 *  Author              :  Sunil Kumar R
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.appbase;

/**
 * <p>
 * <code>SortCriteria</code> interface provides the Sort order constants and
 * methods to Application for sorting. </br>
 * </p>
 * 
 */
public interface SortCriteria {

	/**
	 * Sort Order - NONE
	 */
	public static final byte SORT_ORDER_NONE = -1;

	/**
	 * Sort Order - Ascending
	 */
	public static final byte SORT_ORDER_ASCENDING = 1;

	/**
	 * Sort Order - Descending
	 */
	public static final byte SORT_ORDER_DESCENDING = 2;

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
	public void setOrder(int order) throws IllegalArgumentException;

/**
	 * Method to set the sort type.
	 * 
	 * @param sortType
	 * 			  Specifies the sort type on which sorting has to be performed.
	 * 
	 *            <p>
	 *            <b>Note:</b> Instead of defining one more constant for 
	 *            SORT_TYPE, reusing the same constant({@link #SORT_ORDER_NONE) of SORT_ORDER.
	 *            </p>
	 * 
	 * @throws IllegalArgumentException
	 *             if invalid sort type is provided.
	 */
	public void setType(int sortType) throws IllegalArgumentException;

	/**
	 * Method to get the sort order.
	 * 
	 * @return sortOrder. {@link #SORT_ORDER_NONE},
	 *         {@link #SORT_ORDER_ASCENDING} and {@link #SORT_ORDER_DESCENDING}.
	 * 
	 */
	public int getOrder();

	/**
	 * Method to get the sort type.
	 * 
	 * @return sortType.
	 * 			Sort Type set previously using {@link #setType(int)}
	 */
	public int getType();
}

