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
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi							*
 *  File Name           :  iXTVEventFilterImpl.java             					*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.2  $$Author:   dipankard  $$Date:   Jun 05 2007 11:34:08  $ 	*
 *                                                                             	*
 ****************************************************************************** */


package com.nds.core.iXTV.xtvsi.internal;

//[FEATURE_IXTV_START]//
import com.nds.core.iXTV.xtvsi.ISortType;
import com.nds.core.iXTV.xtvsi.IXTVEventFilter;
import com.nds.core.iXTV.xtvsi.IXTVFilterType;
import com.nds.core.si.event.IEventCategory;
import com.nds.core.si.event.IEventFilter;
import com.nds.core.si.event.IGenericEventCategory;
/**
 * <p>
 * <code>IXTVEventFilterImpl</code> is the implementation class.
 * </p>
 *
 * <p>
 * <code>IXTVEventFilterImpl</code> will implements the
 * <code>IXTVEventFilter</code> interface.
 * </p>
 *
 */
public class IXTVEventFilterImpl extends IXTVEventFilter {


	/**
	 * No Event Filter Mask.
	 */
	private static final int EVT_FILTER_NONE_MASK = 0x0000;

	/**
	 * Event Filter Mask set to Sort Type.
	 */
	private static final int EVT_FILTER_SORT_MASK = 0x0001;

	/**
	 * Event Filter Mask set to Filter Type.
	 */
	private static final int EVT_FILTER_FILTER_MASK = 0x0002;

	/**
	 * Event Filter Mask set to Event duration.
	 */
	private static final int EVT_FILTER_DURATION_MASK = 0x0004;

	/**
	 * Event Filter Mask set to number of events.
	 */
	private static final int EVT_FILTER_NUM_EVENT_MASK = 0x0008;


	/**
	 * Event Filter Mask set to SI Locator.
	 */
	private static final int EVT_FILTER_SI_LOCATOR_MASK = 0x0020;

	/**
	 * Event Filter Mask set to SI Locator.
	 */
	private static final int EVT_FILTER_EVENT_CATAGORY_MASK = 0x0040;


	/**
	 * Event Filter Mask set to Event duration.
	 */
	private static final int EVT_FILTER_UCRID_MASK = 0x0800;


	/**
	 * Default maximum number of events to retrieve when the mask is
	 * EVT_FILTER_NUM_EVENT_MASK
	 */
	private static final int EVT_DEFAULT_MAX_EVENTS = 10;
	private static final int JNI_FALSE = 0;
	private static final int JNI_TRUE = 1;


	private IGenericEventCategory EventCategory = null;
	private long UCRID = 0;

	private int numberOfEvents = IXTVEventFilterImpl.EVT_DEFAULT_MAX_EVENTS;

	private int xtvFilterType = IXTVFilterType.NONE;

	private int sortType = ISortType.NONE;

	private int filterMaskId = IXTVEventFilterImpl.EVT_FILTER_NONE_MASK;
	private int checkUCRIDExpiry = JNI_FALSE;


	public IXTVEventFilterImpl() {
		this.numberOfEvents = IXTVEventFilterImpl.EVT_DEFAULT_MAX_EVENTS;
		this.xtvFilterType = IXTVFilterType.NONE;
		this.sortType = ISortType.NONE;
		this.filterMaskId = IXTVEventFilterImpl.EVT_FILTER_NONE_MASK;
		this.EventCategory = null;
		this.UCRID = 0;
		this.checkUCRIDExpiry = JNI_FALSE;

	}

	public IXTVEventFilterImpl(IEventFilter filter){
		this.EventCategory = ((IXTVEventFilterImpl) filter).EventCategory;
		this.numberOfEvents = ((IXTVEventFilterImpl) filter).numberOfEvents;
		this.xtvFilterType = ((IXTVEventFilterImpl) filter).xtvFilterType;
		this.sortType = ((IXTVEventFilterImpl) filter).sortType;
		this.filterMaskId = ((IXTVEventFilterImpl) filter).filterMaskId;
		this.UCRID = ((IXTVEventFilterImpl) filter).UCRID;
		this.checkUCRIDExpiry = ((IXTVEventFilterImpl) filter).checkUCRIDExpiry;
		}


	public IEventCategory getEventFilterCategory() {
		return this.EventCategory;
	}

	public void setEventFilterCategory(IEventCategory evtCategory)
	{
		if(evtCategory == null){
			throw new IllegalArgumentException();
			}
		this.EventCategory = (IGenericEventCategory) evtCategory;
		this.filterMaskId |= IXTVEventFilterImpl.EVT_FILTER_EVENT_CATAGORY_MASK;
	}

	public int getEventFilterMaxEvent() {
		return this.numberOfEvents;
	}

	public void setEventFilterMaxEvent(int maxEventNumber)
	{
		if (maxEventNumber <= 0) {
			throw new IllegalArgumentException();
		}
		this.numberOfEvents = maxEventNumber;
		this.filterMaskId &= ~IXTVEventFilterImpl.EVT_FILTER_DURATION_MASK;
		this.filterMaskId |= IXTVEventFilterImpl.EVT_FILTER_NUM_EVENT_MASK;
	}

	public void setXTVFilterType(int xtvFilterType) {
		this.xtvFilterType = xtvFilterType;
		if (xtvFilterType == IXTVFilterType.NONE) {
			this.filterMaskId &= ~IXTVEventFilterImpl.EVT_FILTER_FILTER_MASK;
		} else {
			this.filterMaskId |= IXTVEventFilterImpl.EVT_FILTER_FILTER_MASK;
		}
	}

	public int getXTVFilterType() {
		return this.xtvFilterType;
	}

	public void setSortType(int sortType) {
		this.sortType = sortType;
		if (sortType == ISortType.NONE) {
			this.filterMaskId &= ~IXTVEventFilterImpl.EVT_FILTER_SORT_MASK;
		} else {
			this.filterMaskId |= IXTVEventFilterImpl.EVT_FILTER_SORT_MASK;
		}

	}

	public int getSortType() {
		return this.sortType;
	}

	public void setUCRID(long UCRID, boolean checkUCRIDExpiry){
			if (UCRID == 0) {
				throw new IllegalArgumentException("Invalid UCRID");
			}

			this.filterMaskId |= IXTVEventFilterImpl.EVT_FILTER_UCRID_MASK;

			this.UCRID = UCRID;
			if (checkUCRIDExpiry) {
				this.checkUCRIDExpiry = JNI_TRUE;
			} else {
				this.checkUCRIDExpiry = JNI_FALSE;
			}
		}

		public long getUCRID() {
			return this.UCRID;
		}


}
//[FEATURE_IXTV_END]//
