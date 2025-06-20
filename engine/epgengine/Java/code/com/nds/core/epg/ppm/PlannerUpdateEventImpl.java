/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.ppm
 *  File Name           :  PlannerUpdateEventImpl.java
 *  Author              :  ShrinivasK
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.ppm;

import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerUpdateEvent;

public class PlannerUpdateEventImpl implements PlannerUpdateEvent {
	private Locator loc;
	private int eventType;
	private int bookingType;
	private int changedProp;
	private int bookingRecurrence;
	private int bookingStrategy;
	
	protected PlannerUpdateEventImpl() {
		// default constructor
	}

	protected PlannerUpdateEventImpl(final Locator loc, final int eventType,
			final int property, final int bookingRecurrence, final int bookingStrategy) {
		this.loc = loc;
		this.eventType = eventType;
		if (PLANNER_UPDATE_EVENT_TYPE_UPDATED == eventType) {
			this.changedProp = property;
		} else {
			this.bookingType = property;
			this.bookingRecurrence = bookingRecurrence;
			this.bookingStrategy = bookingStrategy;			
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerUpdateEvent#getEventType()
	 */
	public int getEventType() {
		return this.eventType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerUpdateEvent#getLocator()
	 */
	public Locator getLocator() {
		return this.loc;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerUpdateEvent#getBookingType()
	 */
	public int getBookingType() {
		return this.bookingType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerUpdateEvent#getChangedProperty()
	 */
	public int getChangedProperty() {
		return this.changedProp;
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