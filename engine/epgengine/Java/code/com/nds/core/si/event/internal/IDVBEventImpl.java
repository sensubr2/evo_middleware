//[FEATURE_IXTV_START]//
/* ******************************************************************************
 *           Copyright (c) 2014       :  CISCO 					            	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  NDS Core EPG Engine                                 	*
 *  Task/Module Name    :  com.nds.core.si.event.internal						*
 *  File Name           :  IDVBEventImpl.java              						*
 *  Author              :  Sunil H                                  			*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.2  $$Author:   raghug  $$Date:   Apr 26 2006 18:35:38  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.si.event.internal;

import com.nds.core.si.event.IDVBEvent;
import com.nds.core.si.event.IDVBEventCategory;
import com.nds.core.si.event.IDVBEventLocator;
import com.nds.core.si.event.IEventCategory;
import com.nds.core.si.event.IEventLocator;
import com.nds.core.si.event.IEventNotFoundException;
import com.nds.core.util.InvalidLocatorException;
import com.nds.core.util.internal.IJNI;

/**
 * <p>
 * <code>IDVBEventImpl</code> is an implementation class.
 * </p>
 *
 * <p>
 * <code>IDVBEventImpl</code>Implements the <code>IDVBEvent</code>interface .
 * </p>
 */
public class IDVBEventImpl implements IDVBEvent {
	/**
	 * IDVB Event locator.
	 */
	private IDVBEventLocator evtLoc;
	/**
	 * IDVB Event Categary.
	 */
	private IDVBEventCategory evtCategory;
	/**
	 * DVB event name, cache
	 */
	private String evtName;
	/**
	 * DVB event description, cache
	 */
	private String evtDesc;
	/**
	 * DVB Event Rating.
	 */
	private int evtRating;
	/**
	 * DVB Event Content.
	 */
	private int evtContent;
	/**
	 * DVB Event start time in Seconds.
	 */
	private int evtStartTime;
	/**
	 * DVB Event duration in seconds.
	 */
	private int evtDuration;
	/**
	 * This field will indicate whether this event is series event or not.
	 **/
	private boolean isSeriesEvent;


	
	public IDVBEventImpl(IEventLocator evtLoc) throws InvalidLocatorException,
			IEventNotFoundException {
		this.evtLoc = new IDVBEventLocatorImpl(evtLoc);
		this.evtCategory = new IDVBEventCategoryImpl(0, 0);
		this.evtName = null;
		this.evtDesc = null;
		this.evtRating = 0;
		this.evtContent = 0;
		this.evtStartTime = 0;
		this.evtDuration = 0;
		this.isSeriesEvent = false;
	   	final int ret= natInitialiseIDVBEvent(this);
	   	if (ret == IJNI.ERROR) {
			throw new IEventNotFoundException(1,"Event not found");
		}
	}

	public IEventLocator getEventLocator() {
		return this.evtLoc;
	}

	public IEventCategory getEventCategory() {
		return this.evtCategory;
	}

	public int getEventRating() {
		return this.evtRating;
	}

	public int getEventContent() {
		return this.evtContent;
	}

	public int getEventStartTime() {
		return this.evtStartTime;
	}

	public int getEventDuration() {
		return this.evtDuration;
	}

	public String getEventName() {
		return (this.evtName != null) ? this.evtName
				: natGetIDvbEventName(this.evtLoc);
	}

	public String getEventDescription() {
		return (this.evtDesc != null) ? this.evtDesc
				: natGetIDvbEventDesc(this.evtLoc);
	}

	public String getEventLongDescription() {
		return (this.evtDesc != null) ? this.evtDesc
				: natGetIDvbLongEventDesc(this.evtLoc);
	}

	public boolean isSeriesEvent() {
		return this.isSeriesEvent;
	}

	private static native int natInitialiseIDVBEvent(IDVBEventImpl dvbEvent);

	private static native String natGetIDvbEventName(IDVBEventLocator dvbEvtLoc);

	private static native String natGetIDvbEventDesc(IDVBEventLocator dvbEvtLoc);

	private static native String natGetIDvbLongEventDesc(
			IDVBEventLocator dvbEvtLoc);
}
//[FEATURE_IXTV_END]//