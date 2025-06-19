//[FEATURE_GLOBAL_SEARCH_START]//
/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  DVRFilterImpl.java
 *  Author              :  Enen Lobo
 *  Originated          :  15/05/2012
 *
 ******************************************************************************/
package com.nds.core.epg.globalsearch;

import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;

public class DVRFilterImpl extends DVRFilter {
	/**
	 * A constant used to define max mask value for event status.
	 */
	private static final int EVENT_STATUS_MAX_MASK = 0x0004FFFF;

	/**
	 * A constant to define the max filter mask value for content classification
	 * type.
	 */
	private static final int CONTENT_CLASSIFICATION_MAX_MASK = 0x0F;
	
	int[] originTypes;

	/*
	 * Event Status to be filtered.
	 */
	long eventStatus;

	/*
	 * Booking Type to be filtered.
	 */
	int bookingType;

	/*
	 * Holds the classification type to be filtered on. Currently used for
	 * filtering different types of PDL events such as trailers or marketing
	 * videos etc.
	 */
	int classificationType;

	/*
	 * playable state to be filtered.
	 */
	int playableState;
	
	/*
	 * private constructor with default values. The filters are set to
	 * CONTENT_FILTER_UNDEF.
	 */
	public DVRFilterImpl() {
		this.bookingType = ContentFilterConstants.CONTENT_FILTER_UNDEF;
		this.eventStatus = ContentFilterConstants.CONTENT_FILTER_UNDEF;
		this.classificationType = ContentFilterConstants.CONTENT_FILTER_UNDEF;
		this.playableState = ContentFilterConstants.CONTENT_FILTER_UNDEF;
		this.originTypes = null;
	}

	public DVRFilterImpl(final DVRFilterImpl dvrFilter) {
		this.bookingType = dvrFilter.bookingType;
		this.eventStatus = dvrFilter.eventStatus;
		this.classificationType = dvrFilter.classificationType;
		this.playableState = dvrFilter.playableState;
	}
	
	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.DVRFilter#setBookingType()
	 */
	public void setBookingType(final int bookingType) throws IllegalArgumentException {

		if ((bookingType < ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT)
				|| (bookingType > ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_PRIME)) {
			throw new IllegalArgumentException();
		}
		this.bookingType = bookingType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.DVRFilter#setEventStatus(long)
	 */
	public void setEventStatus(final long eventStatus)
			throws IllegalArgumentException {

		if ((eventStatus < ContentFilterConstants.CONTENT_FILTER_UNDEF)
				|| (eventStatus > EVENT_STATUS_MAX_MASK)) {
			throw new IllegalArgumentException();
		}

		long evtStatus = eventStatus;
		/*
		 * CQ: ULive01747848 Starting recoding filter mask has to be set with
		 * XTV, to get all the items which are starting recording, whenever
		 * application is interested in getting the items, that have been booked
		 * for recording.
		 */
		if ((eventStatus & ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK) == ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK) {
			evtStatus = eventStatus
					| ContentFilterConstants.EVENT_STATUS_STARTING_RECORDING_MASK;
		}
		this.eventStatus = evtStatus;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.DVRFilter#setClassificationType()
	 */
	public void setClassificationType(final int classificationType)
			throws IllegalArgumentException {

		if ((classificationType < ContentFilterConstants.CONTENT_FILTER_UNDEF)||
			(classificationType > CONTENT_CLASSIFICATION_MAX_MASK)) {
			throw new IllegalArgumentException();
		}
		this.classificationType = classificationType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.DVRFilter#setPlayableState(int)
	 */
	public void setPlayableState(final int playableState) {
		if ((playableState < ContentFilterConstants.CONTENT_FILTER_UNDEF)
				|| (playableState > ContentFilterConstants.PLAYABLE_STATE_NOT_PLAYABLE)) {
			throw new IllegalArgumentException();
		}
		this.playableState = playableState;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.DVRFilter#getBookingType()
	 */
	public int getBookingType() {
		return this.bookingType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.DVRFilter#getEventStatus()
	 */
	public long getEventStatus() {
		return this.eventStatus;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.DVRFilter#getClassificationType()
	 */
	public int getClassificationType() {
		return this.classificationType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.DVRFilter#getPlayableState()
	 */
	public int getPlayableState() {
		return this.playableState;
	}

	public void setOrigin(int[] origin) {
		if ((origin == null) || (origin.length == 0)) {
			throw new IllegalArgumentException();
		}
		this.originTypes = origin;
	}

	public int[] getOrigin() {
		return this.originTypes;
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//