/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.xtvsi                                    *
 *  File Name           :  XTVCollectionFilter.java                             *
 *  Author              :  ashishg                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with various filter for XTV        *
 *                         Collection List                                      *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *                                                                              *
 ****************************************************************************** */

package com.nds.epg.xtvsi;

import com.nds.core.epg.xtvsi.XTVCollectionFilterImpl;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.service.ServiceFilter;

/**
 * <code>XTVCollectionFilter</code> provides an interface for the
 * XTVCollectionList Filter that is to be set while retrieving the
 * XTVCollectionList List.
 */
public abstract class XTVCollectionFilter {

	static public XTVCollectionFilter getXTVCollectionFilter() {
		return new XTVCollectionFilterImpl();
	}

	/**
	 * Method returns the Collection type set to the XTVCollectionFilter.
	 *
	 * @return cllectionType {@link XTVCollectionInfo#COLLECTION_TYPE_SERIES },
	 *         {@link XTVCollectionInfo#COLLECTION_TYPE_XPUSH },
	 *         {@link XTVCollectionInfo#COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE },
	 *         {@link XTVCollectionInfo#COLLECTION_TYPE_SERIES_AND_MANUAL_RECORD_RECURRENCE }
	 */
	public abstract int getCollectionType();

	/**
	 * Method sets the Collection type for XTVCollectionFilter.
	 *
	 * @param collectionType
	 *            {@link XTVCollectionInfo#COLLECTION_TYPE_SERIES },
	 *            {@link XTVCollectionInfo#COLLECTION_TYPE_XPUSH },
	 *            {@link XTVCollectionInfo#COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE },
	 *            {@link XTVCollectionInfo#COLLECTION_TYPE_SERIES_AND_MANUAL_RECORD_RECURRENCE }
	 *
	 * @throws IllegalArgumentException
	 *             if invalid cllectionType is passed
	 */
	public abstract void setCollectionType(int collectionType)
			throws IllegalArgumentException;

	/**
	 * Method returns the sort type set in the XTVCollectionFilter.
	 *
	 * @return sortType {@link XTVCollectionInfo#COLLECTION_SORT_TYPE_PRIORITY },
	 *         {@link XTVCollectionInfo#COLLECTION_SORT_TYPE_NAME },
	 *         {@link XTVCollectionInfo#COLLECTION_SORT_TYPE_BOOKING_TIME },
	 *         {@link XTVCollectionInfo#COLLECTION_SORT_TYPE_BOOKING_TIME_REVERSE }
	 */
	public abstract int getSortType();

	/**
	 * Method sets the Sort type for XTVCollectionFilter.
	 *
	 * @param sortType
	 *            {@link XTVCollectionInfo#COLLECTION_SORT_TYPE_PRIORITY },
	 *            {@link XTVCollectionInfo#COLLECTION_SORT_TYPE_NAME },
	 *            {@link XTVCollectionInfo#COLLECTION_SORT_TYPE_BOOKING_TIME },
	 *            {@link XTVCollectionInfo#COLLECTION_SORT_TYPE_BOOKING_TIME_REVERSE }
	 *
	 * @throws IllegalArgumentException
	 *             if invalid sortType is passed
	 */
	public abstract void setSortType(int sortType)
			throws IllegalArgumentException;

	/**
	 * Method returns the minimum Number of recorded episodes set in the
	 * XTVCollectionFilter.
	 *
	 * @return numOfRecordedEpisodes
	 */
	public abstract int getMinimumNumOfRecordedEpisodes();

	/**
	 * Method sets the minimum Number of recorded episodes for
	 * XTVCollectionFilter. Currently it is supported only for collection Type
	 * COLLECTION_TYPE_XPUSH.
	 * {@link XTVCollectionInfo#COLLECTION_TYPE_XPUSH }
	 *
	 * @param numOfRecordedEpisodes
	 *
	 * @throws IllegalArgumentException
	 *             if invalid Number of recordings is passed
	 */
	public abstract void setMinimumNumOfRecordedEpisodes(
			int numOfRecordedEpisodes) throws IllegalArgumentException;

   /**
    * Method sets the filter to retrieve the collection if there are any xtv
    * events(atleast one event) with the given event category. <br>
    * This filtering is applied on the xtv event level for each collection.
    * <br>
    * Note: Currently it is supported only for collection type
    * {@link XTVCollectionInfo#COLLECTION_TYPE_XPUSH }.
    *
    * @param evtCategory
    *            the event category object for which the event filtering is applied
    *
    * @throws IllegalArgumentException
    *             if the evtCategory is null
    * @see #setEventFilterCategoryNegation(boolean)
    */
   public abstract void setEventFilterCategory(EventCategory evtCategory)
                 throws IllegalArgumentException;


   /**
    * Method returns the event category on which the events are searched for,
    * set in the filter.
    *
    * @return the event category
    */
   public abstract EventCategory getEventFilterCategory();

	/**
	 * Method to get the value set for the event filter category negation.
	 * 
	 * Method sets the filter to retrieve the collection if there are any xtv
	 * events(at least one event) with the given event category's negation. <br>
	 * This method should be used in conjunction with method
	 * {@link #setEventFilterCategory(EventCategory) }
	 * 
	 * @param negationRequired
	 *            true - if negation is required. <br>
	 *            false - if negation is not required.
	 */
	public abstract void negateEventFilterCategory(boolean negationRequired);

	/**
	 * Method to get the value set for the event filter category negation.
	 * 
	 * @return boolean value set in the filter.
	 */
	public abstract boolean isEventFilterCategoryNegated();

	/**
	 * Sets the DVB Service filter to support the filtering based on the
	 * properties of service filter.
	 * 
	 * Currently only service type based filtering is supported. i.e. filtering
	 * can be done based on service type through
	 * {@link com.nds.epg.si.service.DVBServiceFilter#setDVBServiceTypeMask(long)}
	 * 
	 * Note: Currently it is supported only for collection type
	 * {@link XTVCollectionInfo#COLLECTION_TYPE_XPUSH}.
	 * 
	 * @param filter
	 *            Service Filter to set. Check all the mask supported by
	 *            {@link com.nds.epg.si.service.DVBServiceFilter}
	 * 
	 * @throws NullPointerException
	 *             if passed filter is NULL
	 * @throws IllegalArgumentException
	 *             if passed filter is other than
	 *             {@link com.nds.epg.si.service.DVBServiceFilter}
	 */
	public abstract void setServiceFilter(ServiceFilter filter);

	/**
	 * Gets the service filter that is being set in the object.
	 * 
	 * @return {@link com.nds.epg.si.service.DVBServiceFilter} Object
	 */
	public abstract ServiceFilter getServiceFilter();

	/**
	 * Method to set the EPG info Bit Mask for every EPG info byte. If the EPG
	 * info mask is set then engine get the stored EPG Info data from XTV and
	 * returns the event if the mask set by EPG matches. The length of the int
	 * array mask depends upon the EPG Info data length. The EPG info Data
	 * length is project specific.
	 * 
	 * Note: Currently it is supported only for collection type
	 * {@link XTVCollectionInfo#COLLECTION_TYPE_XPUSH}.
	 * 
	 * @param epgInfoMask
	 *            the int array of the byte mask. Each element of array should
	 *            give the mask for the entire byte.The length of the int byte
	 *            array mask depends on number of EPG info bytes.The number EPG
	 *            info bytes is project specific configuration.
	 * 
	 * @throws NullPointerException
	 *             if passed epgInfoMask is NULL
	 * 
	 * @throws IllegalArgumentException
	 *             if passed epgInfoMask length is zero
	 */
	public abstract void setEventFilterEPGInfoMask(int[] epgInfoMask);

	/**
	 * Method to get the EPG info bit Mask which is set by the Application
	 * 
	 * @return int [] the int array of the filter mask
	 */
	public abstract int[] getEventFilterEPGInfoMask();
	
	/**
	 * Methods to set the Query type for collection info query
	 * <p>
	 * Note: The default query type is 
	 * {@link XTVCollectionInfo#COLLECTION_QUERY_TYPE_SIGNUP}
	 * </p>
	 * @param collectionType
	 * 	           {@link XTVCollectionInfo#COLLECTION_QUERY_TYPE_SIGNUP},
	 * 	           {@link XTVCollectionInfo#COLLECTION_QUERY_TYPE_SERIES_NAME}
	 * 
	 * @throws IllegalArgumentException
	 *             if invalid queryType is passed
	 */
	public abstract void setCollectionQueryType(int queryType) throws IllegalArgumentException;
	
	/**
	 * Methods to get the Query type for collection info query
	 * <p>
	 * Note: The default query type is 
	 * {@link XTVCollectionInfo#COLLECTION_QUERY_TYPE_SIGNUP}
	 * </p>
	 * @return query type {@link XTVCollectionInfo#COLLECTION_QUERY_TYPE_SIGNUP},
	 *                    {@link XTVCollectionInfo#COLLECTION_QUERY_TYPE_SERIES_NAME}
	 *                    
	 */
	public abstract int getCollectionQueryType();
}

