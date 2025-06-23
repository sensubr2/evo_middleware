/* **************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Unified planner update
 *  Task/Module Name    :  com.nds.core.epg.xtvsi.plannerupdateproxy
 *  File Name           :  PlannerUpdateEventImpl.java
 *  Author              :  Jatinder Pal
 *  Originated          :  Implementation class for unified interface PlannerUpdateEvent 
 *  
 ******************************************************************************/
package com.nds.core.epg.xtvsi.plannerupdateproxy;

import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.event.EventLocator;

/**
 * The Class PlannerUpdateEventImpl, implementation class for unified planner
 * event update interface <code>PlannerUpdateEvent</code>
 * <p>
 * To avoid having two implementations in EPG for listening planner events
 * through XTVManagaer/PPMManager, unified planner listeners being implemented
 * in XTVSI package. <code>XTVUpdateNotificationHandler</code> makes
 * <code>PlannerUpdateEvent</code> from XTVmanager update listener
 * </p>
 */
public class PlannerUpdateEventImpl implements PlannerUpdateEvent {

	private EventLocator eventLocator;
	private int eventType;
	private int bookingType;
	private int changedProperty;
	private int bookingRecurrence;
	private int bookingStrategy;
	
	PlannerUpdateEventImpl(EventLocator eventLocator, int eventType,
			int bookingType, int changedProperty, int bookingRecurrence, int bookingStrategy) {
		this.eventLocator = eventLocator;
		this.eventType = eventType;
		this.bookingType = bookingType;
		this.changedProperty = changedProperty;
		this.bookingRecurrence = bookingRecurrence;
		this.bookingStrategy = bookingStrategy;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerUpdateEvent#getEventType()
	 */
	public int getEventType() {
		return eventType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerUpdateEvent#getBookingType()
	 */
	public int getBookingType() {
		return bookingType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerUpdateEvent#getChangedProperty()
	 */
	public int getChangedProperty() {
		return changedProperty;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerEvent#getLocator()
	 */
	public Locator getLocator() {
		return eventLocator;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerUpdateEvent#getBookingStrategy()
	 */
	public int getBookingStrategy() {
		return this.bookingStrategy;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerUpdateEvent#getBookingRecurrence()
	 */
	public int getBookingRecurrence() {
		return this.bookingRecurrence;
	}
}
