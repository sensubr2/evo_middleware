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
 *  File Name           :  ContentCollectionFilter.java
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
//[FEATURE_FOLDER_SUPPORT_START]//
import com.nds.core.epg.content.management.ContentCollectionFilterImpl;
//[FEATURE_FOLDER_SUPPORT_END]//
import com.nds.core.FeatureNotSupportedException;

/**
 * <p>
 * <code>ContentCollectionFilter</code> is the Filter interface for the
 * ContentCollection list.
 * </p>
 * 
 * <p>
 * ContentCollectionFilter will provide the various types of filtering
 * functionality to query the content collections available to the user.
 * Application can set the different filter types, sort types and sort criteria
 * using this class.If application wants to iterate through list of collections
 * by name in ascending order, the sortType should be set to
 * {@link ContentCollectionSortType#SORT_TYPE_NAME} using the
 * {@link com.nds.epg.content.management.SortCriteria#setType(int)}and sort
 * order value should be set to
 * {@link com.nds.epg.content.management.SortCriteria#SORT_ORDER_ASCENDING}
 * using the {@link com.nds.epg.content.management.SortCriteria#setOrder(int)}. if
 * application wants to get the collection based on creation time in
 * chronological order, the sortType should be set to
 * {@link ContentCollectionSortType#SORT_TYPE_CREATION_DATE} and sortCriteria
 * value should be set to {@link SortCriteria#SORT_ORDER_ASCENDING}.
 * 
 * </p
 * 
 * @see com.nds.epg.content.management.SortCriteria
 */
public abstract class ContentCollectionFilter {

	protected ContentCollectionFilter() {
		/*
		 * Protected constructor
		 */
	}

	/**
	 * Method to get the <code>ContentCollectionFilter</code> object with
	 * default values.
	 * 
	 * @return <code>ContentCollectionFilter</code> object.
	 * 
	 */
	public static ContentCollectionFilter getContentCollectionFilter() {
	//[FEATURE_FOLDER_SUPPORT_START]//
		if (FeatureNotSupportedException.featureEnabled){
			return new ContentCollectionFilterImpl();		
		}
		else
	//[FEATURE_FOLDER_SUPPORT_END]//
		{
		throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_FOLDER_SUPPORT);
		}	
	}

	/**
	 * Method to set the filter type for the content collection. The filter
	 * types are specified in the {@link ContentCollectionFilterType} class.
	 * 
	 * @param filterType
	 *            - the type of filter for querying the content collections list
	 * 
	 * @throws IllegalArgumentException
	 *             if the filter type is not valid.
	 */
	public abstract void setFilter(int filterType);

	/**
	 * Method to get the filter type set for the content collection. The filter
	 * types are specified in the {@link ContentCollectionFilterType} class.
	 * 
	 * @return filterType - the type of filter set for querying the content
	 *         collections list. If no filter is set, the default filter type
	 *         returned will be {@link ContentCollectionFilterType#FILTER_NONE}.
	 * 
	 * 
	 */
	public abstract int getFilter();

	/**
	 * Method to set the Sort Criteria for the content collection.
	 * 
	 * 
	 * @param sortCriteria
	 *            - this object holds the sort order and sort type for the
	 *            filter
	 * @see com.nds.epg.content.management.SortCriteria
	 * 
	 * @throws IllegalArgumentException
	 *             if the sort criteria is not valid.
	 */
	public abstract void setSortCriteria(SortCriteria sortCriteria);

	/**
	 * Method to get the Sort Criteria for the content collection.
	 * 
	 * 
	 * @return sortCriteria - this object holds the sort order and sort types
	 *         for the filter. The defualt value for sort type is
	 *         {@link ContentCollectionSortType#SORT_TYPE_NONE} and order is
	 *         {@link com.nds.epg.content.management.SortCriteria#SORT_ORDER_NONE}
	 * @see com.nds.epg.content.management.SortCriteria
	 * 
	 * 
	 */
	public abstract SortCriteria getSortCriteria();

}
