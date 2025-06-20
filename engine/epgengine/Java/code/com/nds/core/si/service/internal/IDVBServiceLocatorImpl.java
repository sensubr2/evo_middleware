//[FEATURE_IXTV_START]//
/* ******************************************************************************
 *           Copyright (c) 2014       : CISCO 						           	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.si.service.internal								*
 *  File Name           :  IDVBServiceLocatorImpl.java            						*
 *  Author              :  Sunil H                                    			*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  																			*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.si.service.internal;

import com.nds.core.content.ContentOriginType;
import com.nds.core.si.service.IDVBServiceLocator;
import com.nds.core.util.CloneNotSupportedException;
import com.nds.core.util.InvalidLocatorException;
import com.nds.core.util.Locator;

public class IDVBServiceLocatorImpl implements IDVBServiceLocator {

	/**
	 * Represents content identifier of DVB Service - future use
	 */
	private String contentIdentifier;

	/**
	 * member representd locator type.
	 */
	private int locType;

	/*
	 * Represent the locator origin type.
	 */
	private int originType;

	/**
	 * member represents the service ID of the DVB triplet.
	 */
	private int svcId;

	/**
	 * member represents the transport stream ID of the DVB triplet.
	 */
	private int tsId;

	/**
	 * member represents the original network ID of the DVB triplet.
	 */
	private int onId;

	/**
	 * member represents the cache type used in DVBSI/FTA/STORED.
	 */
	private int cacheType;

	/**
	 * member represents the cache index used in DVBSI/FTA/STORED.
	 */
	private int cacheIndex;

	/**
	 * default constructor.
	 *
	 */
	private static final int INVALID_CACHE_INDEX = 0xfffe;

	public IDVBServiceLocatorImpl() {
		svcId = 0;
		tsId = 0;
		onId = 0;
		cacheType = 0;
		cacheIndex = INVALID_CACHE_INDEX;
		locType = Locator.LOCATOR_TYPE_DVB_SERVICE;
		originType = ContentOriginType.LOCAL;
		contentIdentifier = null;
	}

	
	public IDVBServiceLocatorImpl(final Locator loc) throws InvalidLocatorException {
		// validate the locator object not null.
		if (loc == null) {
			throw new InvalidLocatorException(0, "Null Locator object.");
		}

		// validate the locator type.
		this.locType = loc.getType();

		if ((this.locType != Locator.LOCATOR_TYPE_DVB_SERVICE)
				&& (this.locType != Locator.LOCATOR_TYPE_DVB_REF_SERVICE)
				&& (this.locType != Locator.LOCATOR_TYPE_DVB_TS_SERVICE)) {
			throw new InvalidLocatorException(0, "Invalid Locator");
		}

		// Populate the object data members.
		this.svcId = ((IDVBServiceLocatorImpl) loc).svcId;
		this.tsId = ((IDVBServiceLocatorImpl) loc).tsId;
		this.onId = ((IDVBServiceLocatorImpl) loc).onId;
		this.cacheType = ((IDVBServiceLocatorImpl) loc).cacheType;
		this.cacheIndex = ((IDVBServiceLocatorImpl) loc).cacheIndex;
		this.originType = ((IDVBServiceLocatorImpl) loc).originType;
		this.contentIdentifier = ((IDVBServiceLocatorImpl) loc).contentIdentifier;
	}

	public IDVBServiceLocatorImpl(final int locType, final int svId, final int tsId, final int onId)
			throws InvalidLocatorException {
		this.locType = locType;
		this.svcId = svId;
		this.tsId = tsId;
		this.onId = onId;
		cacheType = 0;
		cacheIndex = 0;
		this.originType = ContentOriginType.LOCAL;
		this.contentIdentifier = null;
	}

	public IDVBServiceLocatorImpl(final int locType, final int svId, final int tsId, final int onId, final int locCacheType, final int locCacheIndex)
			throws InvalidLocatorException {

		this.locType = locType;
		this.svcId = svId;
		this.tsId = tsId;
		this.onId = onId;
		this.cacheType = locCacheType;
		this.cacheIndex = locCacheIndex;
		this.originType = ContentOriginType.LOCAL;
		this.contentIdentifier = null;
	}
	public void setCacheType(final int cacheType){
		this.cacheType = cacheType;
	}

	public int getServiceId() {
		return svcId;
	}

	public int getTransportStreamId() {
		return tsId;
	}

	public int getOriginalNetworkId() {
		return onId;
	}

	public int getType() {
		return locType;
	}

	public int getOrigin() {
		return this.originType;
	}

	public boolean equal(final Locator locator) throws InvalidLocatorException {
		if (locator == null){
			throw new InvalidLocatorException(0, "Null Locator object.");
		}

		if (locator.getType() != this.locType) {
			throw new InvalidLocatorException(0, "Invalid Locator type.");
		}
		return natCompareLocators(locator, this);
	}

	public boolean compareLocator(final Locator locator)
			throws InvalidLocatorException {
		return equal(locator);
	}

	public Object clone() throws CloneNotSupportedException {
		IDVBServiceLocatorImpl obj = null;
		try {
			obj = new IDVBServiceLocatorImpl(this);
		} catch (InvalidLocatorException e) {
			throw new CloneNotSupportedException(0, "Clone Exception");
		}
		return obj;
	}
	
	private static native boolean natCompareLocators(Locator locOne,
			Locator locTwo);
}
//[FEATURE_IXTV_END]//