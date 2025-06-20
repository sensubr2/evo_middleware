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
 *  File Name           :  XTVEventImpl.java               						*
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
 *  $Revision:   1.10  $$Author:   dipankard  $$Date:   Jul 19 2007 18:06:20  $ *
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.xtvsi;

import com.nds.core.epg.si.RestartInfoImpl;
import com.nds.epg.si.RestartInfo;
import com.nds.core.FeatureNotSupportedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.epg.appbase.DVBStringImpl;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingInformation;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.BookmarkList;
import com.nds.epg.xtvsi.XTVEvent;

/**
 * <p>
 * <code>XTVEventImpl</code> is an implementation class.
 * </p>
 *
 * <p>
 * <code>XTVEventImpl</code>Implements the <code>XTVEvent</code>interface .
 * </p>
 */
public class XTVEventImpl extends DiskEventImpl implements XTVEvent {

	/*
	 * DVB service locator associated with the event.
	 */
	private DVBServiceLocatorImpl serviceLocator;

	/*
	 * Channel Name.
	 */
	private String evtChannelName;

	/*
	 * DVB event epg info bits, cache
	 */
	private byte[] epgInfoBits;

	/**
	 * XTV Event hidden flag.
	 */
	private int evtHiddenFlag;

	/**
	 * XTV Event blocking flag.
	 */
	private int evtBlockedFlag;

	/**
	 * XTV Event Multi language flag.
	 */
	private int evtMultiLangFlag;

	/**
	 * XTV Event Channel number.
	 */
	private int evtSvcChannelNumber;

	/*
	 * Series Id, is the event is part of a series.
	 */
	private int seriesId;

	/*
	 * XTV event service type
	 */
	private int dvbServiceType;

	/**
	 * XTV Event catch up flag.
	 */
	private int evtCatchupFlag;

	/**
	 * XTV Event series linked.
	 */
	private int evtSeriesLinked;

	/**
	 * bookmark enabled stauts.
	 */
	public static final boolean bookmarkFeatureEnabled = true;

	/**
	 *
	 */
	public XTVEventImpl() {
		super();
		this.evtChannelName = null;
		this.serviceLocator = new DVBServiceLocatorImpl();
		this.epgInfoBits = null;
		this.evtHiddenFlag = 0;
		this.evtBlockedFlag = 0;
		this.evtMultiLangFlag = 0;
		this.evtMultiLangFlag = 0;
		this.seriesId = 0;
		this.dvbServiceType = 0;
		this.evtCatchupFlag = 0;
		this.evtSeriesLinked = 0;
	}

	/**
	 * Create the XTV Event using the locator
	 *
	 * @param loc
	 * @throws BookingException
	 * @throws InvalidLocatorException
	 */
	public XTVEventImpl(final EventLocator loc) throws BookingException,
			InvalidLocatorException {
		super(loc);
		this.evtChannelName = null;
		this.serviceLocator = new DVBServiceLocatorImpl();
		final int ret = natIntializeXTVEvent(this);
		if (ret == JNI.ERROR) {
			throw new BookingException(BookingException.INVALID_EVENT);
		}
	}

	// Implementation of XTVEvent Interface.

	public int getEventChannelNumber() {
		return this.evtSvcChannelNumber;
	}

	public String getEventChannelName() {
		if ((this.evtChannelName == null)
				&& (ContentOriginType.LOCAL == this.evtLoc.getOrigin())) {
			this.evtChannelName = natGetXTVEventScheduleServiceName(this.evtLoc);
		}
		return this.evtChannelName;
	}

	public DVBString getChannelName() {
		DVBStringImpl channelName = null;
		if ((this.evtChannelName == null)
				&& (ContentOriginType.LOCAL == this.evtLoc.getOrigin())) {
			channelName = new DVBStringImpl();
			natpopulateXTVEventScheduleServiceName(this.evtLoc, channelName);
			this.evtChannelName = channelName.getString();
		} else {
			if (this.evtChannelName != null) {
				channelName = new DVBStringImpl(this.evtChannelName,
						DVBString.DVB_CHARSET_UNICODE);
			}
		}
		return channelName;
	}

	public boolean isEventSupportsMultiLang() {
		return (this.evtMultiLangFlag != 0);
	}

	public boolean isBlockedEvent() {
		return (this.evtBlockedFlag != 0);
	}

	public boolean isHiddenEvent() {
		return (this.evtHiddenFlag != 0);
	}

	public void setEventBookingAccepted() throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.SET_FAILED);
		}
		final int jRet = natSetEventBookingAccepted(this.evtLoc);
		if (jRet == JNI.ERROR) {
			throw new BookingException(BookingException.SET_FAILED,
					"Not current reminded event ");
		}
	}

	public boolean isBookedEventAccepted() throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.GET_FAILED);
		}
		boolean isAccepted = false;
		final int jRet = natIsBookedEventAccepted(this.evtLoc);
		if (jRet == JNI.TRUE) {
			isAccepted = true;
		} else if (jRet == JNI.ERROR) {
			throw new BookingException(BookingException.EVENT_NOT_FOUND,
					"Remind event not found");
		}

		return isAccepted;
	}

	public int getManualRecordFrequency() throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.GET_FAILED);
		}
		final int bookingType = getEventBookingType();

		if (bookingType != BookingType.MANUAL_RECORD) {
			throw new BookingException(BookingException.INVALID_PARAMETER,
					"wrong booking type");
		}

		return natGetManualRecordFrequency(this.evtLoc);
	}

	/**
	 * @see com.nds.epg.xtvsi.XTVEvent for more information
	 */
	public BookmarkList getBookmarks() throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.GET_FAILED);
		}
		//[FEATURE_BOOKMARKS_START]//
		if (bookmarkFeatureEnabled) {
			return new BookmarkListImpl(this.evtLoc);
		} else
		//[FEATURE_BOOKMARKS_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_BOOKMARKS);
		}
	}

	/**
	 * @see com.nds.epg.xtvsi.XTVEvent for more information
	 */
	public void addBookmark(final int bookmarkPos) throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.SET_FAILED);
		}
		//[FEATURE_BOOKMARKS_START]//
		if (bookmarkFeatureEnabled) {
			final int jRet = natAddBookmark(this.evtLoc, bookmarkPos);
			if (jRet <= JNI.ERROR) {
				if (jRet == BookingNativeErrorCode.EXCEEDS_BOOKMARK_LIMIT) {
					throw new BookingException(
							BookingException.EXCEEDS_MAX_BOOKMARKS,
							"bookmark limit exceeds");
				} else {
					throw new BookingException(
							BookingException.BOOKMARK_FAILED,
							"bookmark not set on the disk");
				}
			}
		} else
		//[FEATURE_BOOKMARKS_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_BOOKMARKS);
		}
	}

	/**
	 * @see com.nds.epg.xtvsi.XTVEvent for more information
	 */
	public void deleteBookmark(final int bookmarkPos) throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.SET_FAILED);
		}
		//[FEATURE_BOOKMARKS_START]//
		if (bookmarkFeatureEnabled) {
			final int jRet = natDeleteBookmark(this.evtLoc, bookmarkPos);
			if (jRet <= JNI.ERROR) {
				throw new BookingException(BookingException.BOOKMARK_FAILED,
						"bookmark not removed from the disk");
			}
		} else
		//[FEATURE_BOOKMARKS_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_BOOKMARKS);
		}
	}

	/**
	 * @see com.nds.epg.xtvsi.XTVEvent for more information
	 */
	public int moveToPreviousBookmark() throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.SET_FAILED);
		}
		//[FEATURE_BOOKMARKS_START]//
		if (bookmarkFeatureEnabled) {
			final int bookmarkPos = natMoveToPreviousBookmark(this.evtLoc);
			if (bookmarkPos <= JNI.ERROR) {
				throw new BookingException(BookingException.BOOKING_FAILED,
						"previous bookmark retrieval failed.");
			}
			return bookmarkPos;
		} else
		//[FEATURE_BOOKMARKS_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_BOOKMARKS);
		}
	}

	/**
	 * @see com.nds.epg.xtvsi.XTVEvent for more information
	 */
	public int moveToNextBookmark() throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.SET_FAILED);
		}
		//[FEATURE_BOOKMARKS_START]//
		if (bookmarkFeatureEnabled) {
			final int bookmarkPos = natMoveToNextBookmark(this.evtLoc);
			if (bookmarkPos <= JNI.ERROR) {
				throw new BookingException(BookingException.BOOKING_FAILED,
						"next bookmark retrieval failed.");
			}
			return bookmarkPos;
		} else
		//[FEATURE_BOOKMARKS_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_BOOKMARKS);
		}
	}

	public DVBString getChapterNumber() {
		DVBStringImpl chapterName = null;
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			chapterName = new DVBStringImpl();
			final int jRet = natGetXTVEventChapterNumber(this.evtLoc, chapterName);
			if (jRet <= JNI.ERROR) {
				return null;
			}
		}
		return chapterName;
	}

	/**
	 * @see com.nds.epg.xtvsi.XTVEvent for more information
	 */
	public BookingInformation getBookingInformation() throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.GET_FAILED);
		}
		return new BookingInformationImpl(this.evtLoc);
	}

	public String getOPPVEventIdentifier() throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.GET_FAILED);
		}
		final String OPPVEventID = natGetOPPVEventIdentifier(this.evtLoc);
		if (OPPVEventID == null) {
			throw new BookingException(
					BookingException.OPPV_IDENTIFIER_QUERY_FAILED);
		}

		return OPPVEventID;
	}

	/**
	 * Get the EPG Info bytes. The number of bytes returned may be less than or
	 * equal to the number of bytes requested, depending on the number of bytes
	 * actually fetched.
	 *
	 * @param numBytes
	 *            the number of bytes to be fetched, this should be less than
	 * @return epg-info byte array.
	 * @throws InvalidParameterException
	 */
	public byte[] getEPGInfoBits(final int numBytes) throws IllegalArgumentException {
		if ((numBytes < 0) || (numBytes > 1)) {
			throw new IllegalArgumentException();
		}
		return this.epgInfoBits ;
	}

	public int getSeriesId() {
		return this.seriesId;
	}

	public int getServiceType() {
	    return this.dvbServiceType;
	}

	public Locator getServiceLocator() {
		return this.serviceLocator;
	}

	public boolean isCatchupAvailable(){
		return (this.evtCatchupFlag != 0);
	}
	
	public RestartInfo getRestartInfo() {
		final RestartInfoImpl restartInfo = new RestartInfoImpl();		
		natGetRestartEventInfo(this.evtLoc, restartInfo);

		return restartInfo;
	}

	public boolean isSeriesLinked() {
		if (this.evtLoc.getOrigin() == ContentOriginType.LOCAL) {
			this.evtSeriesLinked = natIsSeriesLinked(this.evtLoc);
		}
		return (this.evtSeriesLinked != 0);
	}

	/**
	 * Update the PrimeTime Event booking type for explicit listing
	 *
	 * @param loc
	 * @throws BookingException
	 */
	public void updatePrimeTimeBookingType() throws BookingException	{
		if(ContentOriginType.LOCAL == this.evtLoc.getOrigin()){
			final int ret = natUpdatePrimeTimeBookingType(this.evtLoc);
			if (ret == JNI.ERROR) {
				throw new BookingException(BookingException.INVALID_EVENT);
			}
		}
	}

	// implementation of native Service methods.
	private static native int natIntializeXTVEvent(XTVEventImpl thisObject);

	private static native String natGetXTVEventScheduleServiceName(
			XTVEventLocatorImpl locator);

	private static native int natpopulateXTVEventScheduleServiceName(
			XTVEventLocatorImpl locator, DVBString channelName);

	private static native int natSetEventBookingAccepted(
			XTVEventLocatorImpl locator);

	private static native int natIsBookedEventAccepted(
			XTVEventLocatorImpl locator);

	private static native int natGetManualRecordFrequency(
			XTVEventLocatorImpl locator);
	
	private static native int natUpdatePrimeTimeBookingType(
			XTVEventLocatorImpl locator);
//[FEATURE_BOOKMARKS_START]//
	/* bookmark-related native functions */
	private static native int natAddBookmark(XTVEventLocatorImpl locator,
			int bookmarkPos);

	private static native int natDeleteBookmark(XTVEventLocatorImpl locator,
			int bookmarkPos);

	private static native int natMoveToPreviousBookmark(
			XTVEventLocatorImpl locator);

	private static native int natMoveToNextBookmark(XTVEventLocatorImpl locator);

//[FEATURE_BOOKMARKS_END]//

	private static native int natGetXTVEventChapterNumber(
			XTVEventLocatorImpl locator, DVBString chapterName);

	private static native String natGetOPPVEventIdentifier(
			XTVEventLocatorImpl Locator);

	private static native int natIsSeriesLinked(EventLocator eventLocator);

	
	private static native void natGetRestartEventInfo(
			XTVEventLocatorImpl locator, RestartInfoImpl restartInfo);


}
