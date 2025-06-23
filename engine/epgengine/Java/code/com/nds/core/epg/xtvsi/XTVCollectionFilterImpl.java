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
 *  Task/Module Name    :  com.nds.core.epg.xtvsi                               *
 *  File Name           :  XTVCollectionFilterImpl.java                         *
 *  Author              :  ashishg                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with XTV Collection List filters   *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *

 *                                                                              *
 ****************************************************************************** */

package com.nds.core.epg.xtvsi;

import com.nds.epg.xtvsi.XTVCollectionInfo;
import com.nds.epg.xtvsi.XTVCollectionFilter;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.event.GenericEventCategory;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.core.epg.si.service.DVBServiceFilterImpl;

/*
 * <p> <code>XTVCollectionFilterImpl</code> is the implementation class. </p>
 *
 * <p> <code>XTVCollectionFilterImpl</code> will implements the <code>XTVCollectionFilter</code>
 * interface. </p>
 *
 */
public class XTVCollectionFilterImpl extends XTVCollectionFilter {

	/*
	 * No Collection List Filter Mask
	 */
	private static final int COLLECTION_LIST_FILTER_NONE_MASK = 0x0000;

	/*
	 * Collection List Filter Mask set to Num Of Recorded Episodes
	 */
	private static final int COLLECTION_LIST_FILTER_RECORDED_EPISODE_MASK = 0x0001;

	/*
	 * Collection List Filter Mask set to Event category.
	 */
	private static final int COLLECTION_LIST_FILTER_EVENT_CATEGORY_MASK = 0x0002;

	/*
	 * Collection List Filter Mask set to Negation of Event category.
	 */
	private static final int COLLECTION_LIST_FILTER_NEGATION_CATEGORY_MASK = 0x0004;

	/*
	 * Collection List Filter Mask set to service filter.
	 */
	private static final int COLLECTION_LIST_FILTER_SERVICE_FILTER_MASK = 0x0008;

	/*
	 * Collection List Filter Mask set to EPG Info MASK.
	 */
	private static final int COLLECTION_LIST_FILTER_EVENT_EPG_INFO_MASK = 0x0010;

	private GenericEventCategory eventCategory = null;

	private DVBServiceFilterImpl serviceFilter = null;

	private int[] epgInfoMask = null;

	private int collectionType = XTVCollectionInfo.COLLECTION_TYPE_UNKNOWN;

	private int sortType = XTVCollectionInfo.COLLECTION_SORT_TYPE_NAME;

	private int minimumNumOfRecordedEpisodes = 0;

	private int collectionListFilterMaskId = COLLECTION_LIST_FILTER_NONE_MASK;

	private int negation = JNI.FALSE;
	
	private int collectionQueryType = XTVCollectionInfo.COLLECTION_QUERY_TYPE_SIGNUP;

	public XTVCollectionFilterImpl() {
		collectionType = XTVCollectionInfo.COLLECTION_TYPE_UNKNOWN;
		sortType = XTVCollectionInfo.COLLECTION_SORT_TYPE_NAME;
		minimumNumOfRecordedEpisodes = 0;
		collectionListFilterMaskId = COLLECTION_LIST_FILTER_NONE_MASK;
		serviceFilter = null;
		epgInfoMask = null;
		collectionQueryType = XTVCollectionInfo.COLLECTION_QUERY_TYPE_SIGNUP;
	}

	public int getCollectionType() {
		return this.collectionType;
	}

	public void setCollectionType(final int collectionType)
			throws IllegalArgumentException {
		if ((collectionType < XTVCollectionInfo.COLLECTION_TYPE_SERIES)
				|| (collectionType > XTVCollectionInfo.COLLECTION_TYPE_PRIME_TIME)) {
			throw new IllegalArgumentException();
		}
		this.collectionType = collectionType;
	}

	public int getSortType() {
		return this.sortType;
	}

	public void setSortType(final int sortType) throws IllegalArgumentException {
		if ((sortType < XTVCollectionInfo.COLLECTION_SORT_TYPE_PRIORITY)
				|| (sortType > XTVCollectionInfo.COLLECTION_SORT_TYPE_BOOKING_TIME_REVERSE)) {
			throw new IllegalArgumentException();
		}
		this.sortType = sortType;
	}

	public int getMinimumNumOfRecordedEpisodes() {
		return this.minimumNumOfRecordedEpisodes;
	}

	public void setMinimumNumOfRecordedEpisodes(final int minimumNumOfRecordedEpisodes)
			throws IllegalArgumentException {
		if (minimumNumOfRecordedEpisodes < 0) {
			throw new IllegalArgumentException();
		}
		this.minimumNumOfRecordedEpisodes = minimumNumOfRecordedEpisodes;
		this.collectionListFilterMaskId |= COLLECTION_LIST_FILTER_RECORDED_EPISODE_MASK;
	}

	public void setEventFilterCategory(final EventCategory evtCategory)
			throws IllegalArgumentException {
		if (evtCategory == null){
			throw new IllegalArgumentException();
		}
		this.eventCategory = (GenericEventCategory)evtCategory;
		this.collectionListFilterMaskId |= COLLECTION_LIST_FILTER_EVENT_CATEGORY_MASK;
	}

	public EventCategory getEventFilterCategory(){
		return this.eventCategory;
	}

	public void negateEventFilterCategory(final boolean negationRequired){
		this.negation = (negationRequired == true) ? JNI.TRUE : JNI.FALSE;
		this.collectionListFilterMaskId |= COLLECTION_LIST_FILTER_NEGATION_CATEGORY_MASK;
	}

	public boolean isEventFilterCategoryNegated(){
		return ((this.negation == JNI.TRUE) ? true : false);
	}

	public void setServiceFilter(final ServiceFilter filter) {
		if (filter == null) {
			throw new NullPointerException();
		}
		if ((filter instanceof DVBServiceFilter) != true) {
			throw new IllegalArgumentException();
		}

		try {
			this.serviceFilter = new DVBServiceFilterImpl(filter);
		} catch (InvalidServiceFilterException e) {
			/* Catching the exception internally */
		}
		this.collectionListFilterMaskId |= COLLECTION_LIST_FILTER_SERVICE_FILTER_MASK;
	}

	public ServiceFilter getServiceFilter() {
		return this.serviceFilter;
	}

	public void setEventFilterEPGInfoMask(final int[] epgInfoMask) {
		if (epgInfoMask == null) {
			throw new NullPointerException();
		} else if (epgInfoMask.length == 0) {
			throw new IllegalArgumentException();
		}
		this.epgInfoMask = new int[epgInfoMask.length];
		System.arraycopy(epgInfoMask, 0, this.epgInfoMask, 0,
				this.epgInfoMask.length);
		this.collectionListFilterMaskId |= COLLECTION_LIST_FILTER_EVENT_EPG_INFO_MASK;
	}

	public int[] getEventFilterEPGInfoMask() {
		return this.epgInfoMask;
	}
	
	public void setCollectionQueryType(int queryType) {
		if ((queryType == XTVCollectionInfo.COLLECTION_QUERY_TYPE_SIGNUP) 
				|| (queryType == XTVCollectionInfo.COLLECTION_QUERY_TYPE_SERIES_NAME)){
			this.collectionQueryType = queryType;
		}else {
			throw new IllegalArgumentException();
		}

	}
	
	public int getCollectionQueryType() {
		return this.collectionQueryType;
	}
}

