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
 *  File Name           :  DVBNvodTsEventLocatorImpl.java  						*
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
 *  $Revision:   1.1  $$Author:   ramarajb  $$Date:   Apr 18 2006 19:29:56  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_NVOD_START]//
package com.nds.core.epg.si.event;

import com.nds.core.content.ContentOriginType;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.appbase.CloneNotSupportedException;
import com.nds.epg.appbase.EPGUtil;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.DVBNvodTsEventLocator;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.ServiceLocator;

/**
 * <p>
 * <code>DVBNvodTsEventLocatorImpl</code> is the interface.
 * </p>
 *
 * <p>
 * Locator interface for the DVBNvodTsEvent.
 * </p>
 */
public class DVBNvodTsEventLocatorImpl implements DVBNvodTsEventLocator {

	/*
	 * Represents content identifier of DVB Nvod TS Event - future use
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
	 * represents the DVB nvod reference event ID.
	 */
	private int nvodRefEvtId;

	/**
	 * member represents the service ID of the DVB nvod reference event triplet.
	 */
	private int nvodRefEvtSvcId;

	/**
	 * member represents the transport stream ID of the DVB nvod reference event
	 * triplet.
	 */
	private int nvodRefEvtTsId;

	/**
	 * member represents the original network ID of the DVB nvod reference event
	 * triplet.
	 */
	private int nvodRefEvtOnId;

	/**
	 * represents the DVB nvod timeshifted event ID.
	 */
	private int nvodTsEvtEvtId;

	/**
	 * member represents the service ID of the DVB nvod timeshifted event
	 * triplet.
	 */
	private int nvodTsEvtSvcId;

	/**
	 * member represents the transport stream ID of the DVB nvod timeshifted
	 * event triplet.
	 */
	private int nvodTsEvtTsId;

	/**
	 * member represents the original network ID of the DVB nvod timeshifted
	 * event triplet.
	 */
	private int nvodTsEvtOnId;

	/**
	 * private default constructor
	 *
	 */
	public DVBNvodTsEventLocatorImpl() {
		// nvod reference event.
		this.nvodRefEvtId = 0;
		this.nvodRefEvtSvcId = 0;
		this.nvodRefEvtTsId = 0;
		this.nvodRefEvtOnId = 0;

		// nvod time shifted event.
		this.nvodTsEvtEvtId = 0;
		this.nvodTsEvtSvcId = 0;
		this.nvodTsEvtTsId = 0;
		this.nvodTsEvtOnId = 0;
		this.originType = ContentOriginType.REMOTE_NETWORK;

		// locator type.
		this.locType = Locator.LOCATOR_TYPE_DVB_TS_EVENT;

		//Content ID.
		this.contentIdentifier = null;
	}

	/**
	 * private default constructor
	 *
	 */
	public DVBNvodTsEventLocatorImpl(final int refEvtId, final int refSvcId, final int refTsId,
			final int refOnId, final int tsEvtId, final int tsSvcId, final int tsTsId, final int tsOnId)
			throws InvalidLocatorException {

		// nvod reference event.
		this.nvodRefEvtId = refEvtId;
		this.nvodRefEvtSvcId = refSvcId;
		this.nvodRefEvtTsId = refTsId;
		this.nvodRefEvtOnId = refOnId;

		// nvod time shifted event.
		this.nvodTsEvtEvtId = tsEvtId;
		this.nvodTsEvtSvcId = tsSvcId;
		this.nvodTsEvtTsId = tsTsId;
		this.nvodTsEvtOnId = tsOnId;
		this.originType = ContentOriginType.REMOTE_NETWORK;

		// locator type.
		this.locType = Locator.LOCATOR_TYPE_DVB_TS_EVENT;

		//Content Identifier.
		this.contentIdentifier = null;
	}

	/**
	 * Constructor will take the locator of type .....
	 *
	 * @param loc
	 */
	public DVBNvodTsEventLocatorImpl(final EventLocator loc)
			throws InvalidLocatorException {
		// validate the locator object not null.
		if (loc == null) {
			throw new InvalidLocatorException(0, "Null Locator object.");
		}

		// validate the locator type.
		final int locatorType = loc.getType();

		if (locatorType != Locator.LOCATOR_TYPE_DVB_TS_EVENT) {
			throw new InvalidLocatorException(0, "Invalid Locator Type.");
		}

		// Populate the objetc data members.
		this.nvodRefEvtId = ((DVBNvodTsEventLocatorImpl) loc).nvodRefEvtId;
		this.nvodRefEvtSvcId = ((DVBNvodTsEventLocatorImpl) loc).nvodRefEvtSvcId;
		this.nvodRefEvtTsId = ((DVBNvodTsEventLocatorImpl) loc).nvodRefEvtTsId;
		this.nvodRefEvtOnId = ((DVBNvodTsEventLocatorImpl) loc).nvodRefEvtOnId;

		this.nvodTsEvtEvtId = ((DVBNvodTsEventLocatorImpl) loc).nvodTsEvtEvtId;
		this.nvodTsEvtSvcId = ((DVBNvodTsEventLocatorImpl) loc).nvodTsEvtSvcId;
		this.nvodTsEvtTsId = ((DVBNvodTsEventLocatorImpl) loc).nvodTsEvtTsId;
		this.nvodTsEvtOnId = ((DVBNvodTsEventLocatorImpl) loc).nvodTsEvtOnId;

		this.locType = locatorType;
		this.originType = ((DVBNvodTsEventLocatorImpl) loc).originType;

		//Content ID.
		this.contentIdentifier = ((DVBNvodTsEventLocatorImpl) loc).contentIdentifier;
	}

	/**
	 * Constructor will take the locator of type .....
	 *
	 * @param loc
	 */
	public DVBNvodTsEventLocatorImpl(final EventLocator refEvtLoc, final ServiceLocator tsSvcLoc,
			final int tsEvtId) throws InvalidLocatorException {
		// validate the locator object not null.
		if (refEvtLoc == null) {
			throw new InvalidLocatorException(0, "Null Locator object.");
		}

		// validate the locator type.
		if (refEvtLoc.getType() != Locator.LOCATOR_TYPE_DVB_REF_EVENT) {
			throw new InvalidLocatorException(0, "Invalid Locator Type.");
		}

		// Populate the objetc data members.
		final DVBServiceLocatorImpl refServiceLoc = (DVBServiceLocatorImpl) (((DVBEventLocatorImpl) refEvtLoc)
				.getServiceLocator());
		this.nvodRefEvtId = ((DVBEventLocatorImpl) refEvtLoc).getEventId();
		this.nvodRefEvtSvcId = refServiceLoc.getServiceId();
		this.nvodRefEvtTsId = refServiceLoc.getTransportStreamId();
		this.nvodRefEvtOnId = refServiceLoc.getOriginalNetworkId();

		final DVBServiceLocatorImpl tsServiceLoc = (DVBServiceLocatorImpl) tsSvcLoc;
		this.nvodTsEvtEvtId = tsEvtId;
		this.nvodTsEvtSvcId = tsServiceLoc.getServiceId();
		this.nvodTsEvtTsId = tsServiceLoc.getTransportStreamId();
		this.nvodTsEvtOnId = tsServiceLoc.getOriginalNetworkId();

		this.locType = Locator.LOCATOR_TYPE_DVB_TS_EVENT;
		this.originType = ContentOriginType.REMOTE_NETWORK;
		this.contentIdentifier     = null;
	}

	// TODO : support all possible constructor for this class.
	public int getEventId() {
		return this.nvodTsEvtEvtId;
	}

	public ServiceLocator getServiceLocator() throws InvalidLocatorException {
		int type = Locator.LOCATOR_TYPE_UNKNOWN;
		if (this.locType == Locator.LOCATOR_TYPE_DVB_TS_EVENT) {
			type = Locator.LOCATOR_TYPE_DVB_TS_SERVICE;
		}
		return new DVBServiceLocatorImpl(type, this.nvodTsEvtSvcId,
				this.nvodTsEvtTsId, this.nvodTsEvtOnId);
	}

	public int getType() {
		return this.locType;
	}

	public int getOrigin() {
		return this.originType;
	}

	public boolean equal(final Locator locator) throws InvalidLocatorException {
		boolean isEqual = false;
		final DVBNvodTsEventLocatorImpl loc = (DVBNvodTsEventLocatorImpl) locator;

		isEqual = EPGUtil.compareLocators(this.getNvodRefEventLocator(),
				loc.getNvodRefEventLocator());

		if (isEqual) {

			isEqual = (this.nvodTsEvtEvtId == loc.nvodTsEvtEvtId)
					&& (this.nvodTsEvtSvcId == loc.nvodTsEvtSvcId)
					&& (this.nvodTsEvtTsId == loc.nvodTsEvtTsId)
					&& (this.nvodTsEvtOnId == loc.nvodTsEvtOnId);
		}
		return isEqual;
	}

	public boolean compareLocator(final Locator locator)
			throws InvalidLocatorException {
		return equal(locator);
	}

	public Object clone() throws CloneNotSupportedException {
		DVBNvodTsEventLocatorImpl obj = null;
		try {
			obj = new DVBNvodTsEventLocatorImpl(this);
		} catch (InvalidLocatorException e) {
			throw new CloneNotSupportedException(0, "Clone Exception");
		}
		return obj;
	}

	public EventLocator getNvodRefEventLocator() throws InvalidLocatorException {
		return new DVBEventLocatorImpl(Locator.LOCATOR_TYPE_DVB_REF_EVENT,
				this.nvodRefEvtId, this.nvodRefEvtSvcId, this.nvodRefEvtTsId,
				this.nvodRefEvtOnId);
	}
}
//[FEATURE_NVOD_END]//

