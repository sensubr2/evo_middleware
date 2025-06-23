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
 *  Task/Module Name    :  com.nds.core.epg.si.event							*
 *  File Name           :  DVBEventFilterImpl.java             					*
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
 *  $Revision:   1.7  $$Author:   ramarajb  $$Date:   24 May 2006 09:55:32  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.si.event;

import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.GenericEventCategory;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.core.FeatureNotSupportedException;

/**
 * <p>
 * <code>DVBEventFilterImpl</code> is the implementation class.
 * </p>
 *
 * <p>
 * <code>DVBEventFilterImpl</code> will implements the
 * <code>DVBEventFilter</code> interface.
 * </p>
 *
 */
public class DVBEventFilterImpl extends DVBEventFilter {

	private GenericEventCategory windowEventCategory = null;

	private int windowStartTime = EPGTime.getUTCCurrentTime();

	private int windowDuration = DVBEventFilter.EVT_DEFAULT_DURATION;

	private int windowNumberOfEvents = DVBEventFilter.EVT_DEFAULT_MAX_EVENTS;

	private int windowEventFilterMaskId = DVBEventFilter.EVT_FILTER_NONE_MASK;

	public DVBEventFilterImpl() {
		/* Default Constructor */
	}

	/**
	 *
	 * @param filter
	 */
	public DVBEventFilterImpl(final EventFilter filter)
			throws InvalidEventFilterException {
		this.windowStartTime = ((DVBEventFilterImpl) filter).windowStartTime;
		this.windowDuration = ((DVBEventFilterImpl) filter).windowDuration;
		this.windowNumberOfEvents = ((DVBEventFilterImpl) filter).windowNumberOfEvents;
		this.windowEventFilterMaskId = ((DVBEventFilterImpl) filter).windowEventFilterMaskId;
		this.windowEventCategory = ((DVBEventFilterImpl) filter).windowEventCategory;
	}

	public int getEventFilterStartTime() {
		return this.windowStartTime;
	}

	public void setEventFilterStartTime(final int startTime)
			throws InvalidParameterException {
		this.windowStartTime = startTime;
	}

	public int getEventFilterDuration() {
		return this.windowDuration;
	}

	public void setEventFilterDuration(final int duration)
			throws InvalidParameterException {
		this.windowDuration = duration;
		this.windowEventFilterMaskId &= ~DVBEventFilter.EVT_DEFAULT_MAX_EVENTS;
		this.windowEventFilterMaskId |= DVBEventFilter.EVT_FILTER_DURATION_MASK;
	}

	public int getEventFilterMaxEvent() {
		return this.windowNumberOfEvents;
	}

	public void setEventFilterMaxEvent(final int maxEventNumber)
			throws InvalidParameterException {
		this.windowNumberOfEvents = maxEventNumber;
		this.windowEventFilterMaskId &= ~DVBEventFilter.EVT_FILTER_DURATION_MASK;
		this.windowEventFilterMaskId |= DVBEventFilter.EVT_DEFAULT_MAX_EVENTS;
	}

	public EventCategory getEventFilterCategory() {
		return  (this.windowEventCategory);
	}

	public void setEventFilterCategory(final EventCategory evtCategory)
			throws InvalidParameterException {
		this.windowEventCategory = (GenericEventCategory)evtCategory;
		this.windowEventFilterMaskId |= DVBEventFilter.EVT_FILTER_EVT_CATEGORY_MASK;
	}

    public void negateEventFilterCategory(final boolean negationRequired){
        throw new FeatureNotSupportedException();
    }

    public boolean isEventFilterCategoryNegated(){
        throw new FeatureNotSupportedException();
    }
}

