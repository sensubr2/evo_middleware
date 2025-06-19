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
 *  File Name           :  DVBEventLocatorImpl.java        						*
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
 *  $Revision:   1.2  $$Author:   ramarajb  $$Date:   24 Nov 2006 02:12:26  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.si.event;

import com.nds.core.content.ContentOriginType;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.appbase.CloneNotSupportedException;
import com.nds.epg.appbase.EPGUtil;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.ServiceLocator;

/**
 * <p>
 * <code>DVBEventLocator</code> is the interface.
 * </p>
 *
 * <p>
 * Locator interface for the DVBEvent.
 * </p>
 */
public class DVBEventLocatorImpl implements DVBEventLocator {

	/*
	 * Represents content identifier of DVBEvent - future use
	 */
	private String contentIdentifier;

	/**
	 * representd locator type.
	 */
	private int locType;

	/*
	 * Represent the locator origin type.
	 */
	private int originType;

	/**
	 * represents the DVB event ID.
	 */
	private int evtId;

	/**
	 * member represents the service ID of the DVB triplet.
	 */
	private int evtSvcId;

	/**
	 * member represents the transport stream ID of the DVB triplet.
	 */
	private int evtTsId;

	/**
	 * member represents the original network ID of the DVB triplet.
	 */
	private int evtOnId;

	/**
	 * member represents the cache type used in DVBSI/FTA/STORED.
	 */
	private int cacheType;

	/**
	 * member represents the cache index used in DVBSI/FTA/STORED.
	 */
	private int cacheIndex;

	/**
	 * Represent locator cache type is DVB SI.
	 */
	private static final int LOCATOR_CACHE_TYPE_DVB_SI = 0;

	/**
	 * Represent locator cache type is DVB EVENT SEARCHED OOB.
	 */
	private static final int LOCATOR_CACHE_TYPE_DVB_EVENT_SEARCHED_OOB = 3;

	/**
	 * private default constructor
	 *
	 */
	public DVBEventLocatorImpl() {
		this.evtId = 0;
		this.evtSvcId = 0;
		this.evtTsId = 0;
		this.evtOnId = 0;
		this.cacheType = 0;
		this.cacheIndex = 0;
		this.originType = ContentOriginType.LOCAL;
		this.locType = Locator.LOCATOR_TYPE_DVB_EVENT;
		this.contentIdentifier = null;
		natSetDVBEventLocatorNativeFinalizer(this.evtId);
	}

	/**
	 * Constructor will take the locator of type .....
	 *
	 * @param loc
	 */
	public DVBEventLocatorImpl(final EventLocator loc) throws InvalidLocatorException {
		// validate the locator object not null.
		if (loc == null) {
			throw new InvalidLocatorException(0, "Null Locator object.");
		}

		// validate the locator type.
		this.locType = loc.getType();

		if ((this.locType != Locator.LOCATOR_TYPE_DVB_EVENT)
				&& (this.locType != Locator.LOCATOR_TYPE_DVB_REF_EVENT)) {
			throw new InvalidLocatorException(0, "Invalid Locator Type.");
		}

		// Populate the objetc data members.
		this.evtId = ((DVBEventLocatorImpl) loc).evtId;
		this.evtSvcId = ((DVBEventLocatorImpl) loc).evtSvcId;
		this.evtTsId = ((DVBEventLocatorImpl) loc).evtTsId;
		this.evtOnId = ((DVBEventLocatorImpl) loc).evtOnId;
		this.cacheType = ((DVBEventLocatorImpl) loc).cacheType;
		this.cacheIndex = ((DVBEventLocatorImpl) loc).cacheIndex;
		this.contentIdentifier = ((DVBEventLocatorImpl) loc).contentIdentifier;
		this.originType = ((DVBEventLocatorImpl) loc).originType;
		natSetDVBEventLocatorNativeFinalizer(this.evtId);
	}

	/**
	 * Constructor it will take the event id and dvb triplet as a parameter.
	 *
	 * @param evtId
	 * @param svcId
	 * @param tsId
	 * @param onId
	 * @throws InvalidLocatorException
	 */
	public DVBEventLocatorImpl(final int locType, final int evtId, final int svcId, final int tsId,
			final int onId) throws InvalidLocatorException {
		this.evtId = evtId;
		this.evtSvcId = svcId;
		this.evtTsId = tsId;
		this.evtOnId = onId;
		this.cacheType = 0;
		this.cacheIndex = 0;
		this.locType = locType;
		this.contentIdentifier = null;
		this.originType = ContentOriginType.LOCAL;
		natSetDVBEventLocatorNativeFinalizer(this.evtId);
	}

	public int getEventId() {
		return this.evtId;
	}

	public ServiceLocator getServiceLocator() throws InvalidLocatorException {
		int type = Locator.LOCATOR_TYPE_UNKNOWN;
		int cacheType = LOCATOR_CACHE_TYPE_DVB_SI;

		if (this.locType == Locator.LOCATOR_TYPE_DVB_EVENT) {
			type = Locator.LOCATOR_TYPE_DVB_SERVICE;
		} else if (this.locType == Locator.LOCATOR_TYPE_DVB_REF_EVENT) {
			type = Locator.LOCATOR_TYPE_DVB_REF_SERVICE;
		}
		if (this.cacheType == LOCATOR_CACHE_TYPE_DVB_EVENT_SEARCHED_OOB) {
			cacheType = LOCATOR_CACHE_TYPE_DVB_SI;
		} else {
			cacheType = this.cacheType;
		}

		return new DVBServiceLocatorImpl(type, this.evtSvcId, this.evtTsId,
				this.evtOnId, cacheType, this.cacheIndex);
	}

	public int getType() {
		return this.locType;
	}

	public int getOrigin() {
		return this.originType;
	}

	public boolean equal(final Locator locator) throws InvalidLocatorException {
		return EPGUtil.compareLocators((Locator) this, locator);
	}

	public boolean compareLocator(final Locator locator)
			throws InvalidLocatorException {
		return equal(locator);
	}

	public Object clone() throws CloneNotSupportedException {
		DVBEventLocatorImpl obj = null;
		try {
			obj = new DVBEventLocatorImpl(this);
		} catch (InvalidLocatorException e) {
			throw new CloneNotSupportedException(0, "Clone Exception");
		}
		return obj;
	}

	/*
	 * (non-Javadoc)
	 * @see java.lang.Object#toString()
	 */
	public String toString() {
		return "locType-" + Integer.toString(getType()) + ' ' + "originType-"
				+ Integer.toString(getOrigin()) + ' ' + "contentIdentifier-"
				+ contentIdentifier;
	}
	
	// implementation of native event locator methods.
	 private native void natSetDVBEventLocatorNativeFinalizer(int eventHandle);
}

