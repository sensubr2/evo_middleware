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
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Aug 11 2006 16:30:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.xtvsi;

import com.nds.core.content.ContentOriginType;
import com.nds.core.epg.si.event.DVBEventLocatorImpl;
//[FEATURE_NVOD_START]// 
import com.nds.core.epg.si.event.DVBNvodTsEventLocatorImpl;
//[FEATURE_NVOD_END]//

//[FEATURE_IP_PDL_START]//
import com.nds.core.epg.si.event.IPEventLocatorImpl;
//[FEATURE_IP_PDL_END]//
import com.nds.epg.appbase.CloneNotSupportedException;
import com.nds.epg.appbase.EPGUtil;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * <p>
 * <code>XTVEventLocatorImpl</code> is the implementation of
 * <code>XTVEventLocator</code>interface.
 * </p>
 *
 * <p>
 * Locator interface for the XTVEvent.
 * </p>
 */
public class XTVEventLocatorImpl implements XTVEventLocator {

	/*
	 * Represents content identifier of XTVEvent. Currently used to locate Events on MR
	 * DVR Server.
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
	private int xtvEvtId;

	/**
	 * private default constructor
	 *
	 */
	public XTVEventLocatorImpl() {
		this.xtvEvtId = 0;
		this.locType = Locator.LOCATOR_TYPE_XTV_EVENT;
		this.contentIdentifier = null;
		this.originType = ContentOriginType.LOCAL;
		natSetXTVEventNativeFinalizer();
	}

	public XTVEventLocatorImpl(final int xtvEventId) {
		this.xtvEvtId = xtvEventId;
		this.locType = Locator.LOCATOR_TYPE_XTV_EVENT;
		this.contentIdentifier = null;
		this.originType = ContentOriginType.LOCAL;
		natSetXTVEventNativeFinalizer();
	}

	/**
	 * Constructor will take the locator of type .....
	 *
	 * @param loc
	 */
	public XTVEventLocatorImpl(final EventLocator loc) throws InvalidLocatorException {
		// validate the locator object not null.
		if (loc == null) {
			throw new InvalidLocatorException(0, "Null Locator object.");
		}

		// validate the locator type.
		this.locType = loc.getType();

		if (this.locType != Locator.LOCATOR_TYPE_XTV_EVENT) {
			throw new InvalidLocatorException(0, "Invalid Locator Type.");
		}

		// Populate the object data members.
		this.xtvEvtId = ((XTVEventLocatorImpl) loc).xtvEvtId;
		this.contentIdentifier = ((XTVEventLocatorImpl) loc).contentIdentifier;
		this.originType = ((XTVEventLocatorImpl) loc).originType;

		natSetXTVEventNativeFinalizer();
	}

	public int getXTVEventId() {
		return this.xtvEvtId;
	}

	public Locator getEventLocator() throws InvalidLocatorException {
		Locator loc = null;

		final int type = natGetXTVEventLocatorType(this);

		if (type == Locator.LOCATOR_TYPE_DVB_EVENT) {
			loc = new DVBEventLocatorImpl();
//[FEATURE_NVOD_START]//
		} else if (this.locType == Locator.LOCATOR_TYPE_DVB_TS_EVENT) {
			loc = new DVBNvodTsEventLocatorImpl();
//[FEATURE_NVOD_END]//
//[FEATURE_IP_PDL_START]//
		}
		else if(type == Locator.LOCATOR_TYPE_IP_EVENT){
			loc = new IPEventLocatorImpl();
//[FEATURE_IP_PDL_END]//
		}
		else {
			throw new InvalidLocatorException(0, "Invalid");
		}
		final int ret = natGetXTVEventLocator(this, loc);

		if (ret == JNI.ERROR) {
			throw new InvalidLocatorException(0, "Invalid");
		}
		return loc;
	}

	public Locator getServiceLocator() throws InvalidLocatorException {
		final Locator loc = this.getEventLocator();
		Locator srvLoc = null;
		if (loc.getType() == Locator.LOCATOR_TYPE_DVB_EVENT) {
			srvLoc = ((DVBEventLocatorImpl) loc).getServiceLocator();
//[FEATURE_NVOD_START]//
		} else if (loc.getType() == Locator.LOCATOR_TYPE_DVB_TS_EVENT) {
			srvLoc = ((DVBNvodTsEventLocatorImpl) loc).getServiceLocator();
//[FEATURE_NVOD_END]//
		}
		return srvLoc;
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
		XTVEventLocatorImpl obj = null;
		try {
			obj = new XTVEventLocatorImpl(this);
		} catch (InvalidLocatorException e) {
			throw new CloneNotSupportedException(0, "Clone Exception");
		}
		return obj;
	}

	protected void finalize()
	{
		natXTVEventFinalizer();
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
	
	private static native int natGetXTVEventLocatorType(
			XTVEventLocatorImpl locator);

	private static native int natGetXTVEventLocator(
			XTVEventLocatorImpl locator, Locator schedulerLoc);

	private native void natSetXTVEventNativeFinalizer();
	private native void natXTVEventFinalizer();
}
