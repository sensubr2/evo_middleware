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
 *  Task/Module Name    :  com.nds.core.epg.si.service							*
 *  File Name           :  DVBServiceLocatorImpl.java          					*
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
 *  $Revision:   1.4  $$Author:   baskara  $$Date:   Jul 02 2007 14:25:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.si.service;

import java.net.MalformedURLException;
import java.net.URL;

import com.nds.core.content.ContentOriginType;
import com.nds.epg.appbase.CloneNotSupportedException;
import com.nds.epg.appbase.EPGUtil;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.service.DVBServiceLocator;
/**
 * <p>
 * <code>DVBServiceLocatorImpl</code> is the interface.
 * </p>
 *
 * <p>
 * Locator interface for the DVB Service.
 * </p>
 */
public class DVBServiceLocatorImpl implements DVBServiceLocator {

	/*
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

	public DVBServiceLocatorImpl() {
		svcId = 0;
		tsId = 0;
		onId = 0;
		cacheType = 0;
		cacheIndex = INVALID_CACHE_INDEX;
		locType = Locator.LOCATOR_TYPE_DVB_SERVICE;
		originType = ContentOriginType.LOCAL;
		contentIdentifier = null;
	}

	/**
	 *
	 * @param loc
	 */
	public DVBServiceLocatorImpl(final Locator loc) throws InvalidLocatorException {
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

		// Populate the objetc data members.
		this.svcId = ((DVBServiceLocatorImpl) loc).svcId;
		this.tsId = ((DVBServiceLocatorImpl) loc).tsId;
		this.onId = ((DVBServiceLocatorImpl) loc).onId;
		this.cacheType = ((DVBServiceLocatorImpl) loc).cacheType;
		this.cacheIndex = ((DVBServiceLocatorImpl) loc).cacheIndex;
		this.originType = ((DVBServiceLocatorImpl) loc).originType;
		this.contentIdentifier = ((DVBServiceLocatorImpl) loc).contentIdentifier;
	}

	public DVBServiceLocatorImpl(final int locType, final int svId, final int tsId, final int onId)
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

	public DVBServiceLocatorImpl(final int locType, final int svId, final int tsId, final int onId, final int locCacheType, final int locCacheIndex)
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
		return EPGUtil.compareLocators((Locator) this, locator);
	}

	public boolean compareLocator(final Locator locator)
			throws InvalidLocatorException {
		return equal(locator);
	}

	public Object clone() throws CloneNotSupportedException {
		DVBServiceLocatorImpl obj = null;
		try {
			obj = new DVBServiceLocatorImpl(this);
		} catch (InvalidLocatorException e) {
			throw new CloneNotSupportedException(0, "Clone Exception");
		}
		return obj;
	}

	/*Below method will return dvb service locator in DVB URL format*/
	public URL toURL() {
		URL url = null;
		try {
			/* create URL with "dvb://NID.TSID.SrvID" */
        url = new URL("dvb://" + Integer.toHexString(this.onId) + "." +
            Integer.toHexString(this.tsId) + "." + Integer.toHexString(this.svcId));
		} catch (MalformedURLException e) {
			e.printStackTrace();
		}
		return url;
	}
}
