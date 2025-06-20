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
 *  Project Name        :  NDS Core EPG Engine                                  *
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
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.si.event.internal;

import com.nds.core.util.CloneNotSupportedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.si.event.IDVBEventLocator;
import com.nds.core.si.event.IEventLocator;
import com.nds.core.si.service.IServiceLocator;
import com.nds.core.si.service.internal.IDVBServiceLocatorImpl;
import com.nds.core.util.InvalidLocatorException;
import com.nds.core.util.Locator;

public class IDVBEventLocatorImpl implements IDVBEventLocator {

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
	public IDVBEventLocatorImpl() {
		this.evtId = 0;
		this.evtSvcId = 0;
		this.evtTsId = 0;
		this.evtOnId = 0;
		this.cacheType = 0;
		this.cacheIndex = 0;
		this.originType = ContentOriginType.LOCAL;
		this.locType = Locator.LOCATOR_TYPE_DVB_EVENT;
		this.contentIdentifier = null;
	}

	/**
	 * Constructor which is taking IEventLocator as argument.
	 *
	 * @param IEventLocator
	 */
	public IDVBEventLocatorImpl(final IEventLocator loc) throws InvalidLocatorException {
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
		this.evtId = ((IDVBEventLocatorImpl) loc).evtId;
		this.evtSvcId = ((IDVBEventLocatorImpl) loc).evtSvcId;
		this.evtTsId = ((IDVBEventLocatorImpl) loc).evtTsId;
		this.evtOnId = ((IDVBEventLocatorImpl) loc).evtOnId;
		this.cacheType = ((IDVBEventLocatorImpl) loc).cacheType;
		this.cacheIndex = ((IDVBEventLocatorImpl) loc).cacheIndex;
		this.contentIdentifier = ((IDVBEventLocatorImpl) loc).contentIdentifier;
		this.originType = ((IDVBEventLocatorImpl) loc).originType;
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
	public IDVBEventLocatorImpl(final int locType, final int evtId, final int svcId, final int tsId,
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
	}

	public int getEventId() {
		return this.evtId;
	}

	public IServiceLocator getServiceLocator() throws InvalidLocatorException {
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

		return new IDVBServiceLocatorImpl(type, this.evtSvcId, this.evtTsId,
				this.evtOnId, cacheType, this.cacheIndex);
	}

	public int getType() {
		return this.locType;
	}

	public int getOrigin() {
		return this.originType;
	}

	public boolean equal(final Locator locator) throws InvalidLocatorException {
		boolean isEqual = false;

		// validate the locator object not null.
		if (locator == null) {
			throw new InvalidLocatorException(0, "Null Locator object.");
		}

		// validate the locator type.
		if (locator.getType() != this.locType) {
			throw new InvalidLocatorException(0, "Invalid Locator type.");
		}

		final IDVBEventLocatorImpl loc = (IDVBEventLocatorImpl) locator;

		// validate the locator origin type.
		if (loc.originType == this.originType) {
			isEqual = true;
		}

		if (true == isEqual) {
			// validate the content ID.
			if ((loc.contentIdentifier == null) && (this.contentIdentifier == null)) {
				isEqual = true;
			} else if ((loc.contentIdentifier != null) && (this.contentIdentifier != null)) {
				if (!loc.contentIdentifier.equals(this.contentIdentifier)) {
					isEqual = false;
				}
			} else {
				isEqual = false;
			}
		}
		return isEqual;
	}

	public boolean compareLocator(final Locator locator)
			throws InvalidLocatorException {
		return equal(locator);
	}

	public Object clone() throws CloneNotSupportedException {
		IDVBEventLocatorImpl obj = null;
		try {
			obj = new IDVBEventLocatorImpl(this);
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
}
//[FEATURE_IXTV_END]//
