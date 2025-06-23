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
 *  Task/Module Name    :  com.nds.core.epg.xtvsi								*
 *  File Name           :  PDLEventImpl.java               						*
 *  Author              :  Kirti Kitekar                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with IP module			          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   KirtiK  $$Date:   Oct 1 2007 $ 				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.xtvsi;

import com.nds.core.content.ContentOriginType;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.DiskException;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.IPEventContentType;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * <p>
 * <code>PDLEventImpl</code> is an implementation class .
 * </p>
 *
 * <p>
 * <code>PDLEventImpl</code> extends <code> DiskEventImpl </code> and
 * Implements the <code>PDLEvent</code>interface .
 * </p>
 */

public class PDLEventImpl extends DiskEventImpl implements PDLEvent {

	/**
	 * PDL URL.
	 */
	private String contentURL;

	/**
	 * Catchup Event Start Time.
	 */
	private long catchupEventStartTime;

	/**
	 * PDL Content Type.
	 */
	private int contentType;

	/**
	 * PDL Option.
	 */
	private int progressivePlaybackOption;

	/**
	 * PDL Record reason.
	 */
	private int recordReason;

	private int suspendedReasonCode;

 	/**
	 * Create the PDL Event. Data will be filled in the native layer.
	 * This function will be called only in global search result scenarios.
	 *
	 */
	public PDLEventImpl() {
		super();
		/* Initialisation for PDL Event Data members */
		contentURL = null;
		catchupEventStartTime = 0;
		contentType = 0;
		progressivePlaybackOption = 0;
		evtStatus = 0;
		recordDuration = 0;
		recordReason = 0;
		recordStartTime = 0;
		suspendedReasonCode = 0;
	}

	/**
	 * Create the PDL Event using the locator
	 *
	 * @param loc
	 * @throws BookingException
	 * @throws InvalidLocatorException
	 */
	public PDLEventImpl(final EventLocator loc) throws BookingException,
			InvalidLocatorException {
		super(loc);
		/* Initialisation for PDL Event Data members */
		final int ret = natIntializePDLEvent(this);
		if (ret == JNI.ERROR) {
			throw new BookingException(BookingException.INVALID_EVENT);
		}
	}

	public int getEventDownloadStatus() throws BookingException {
		if ((this.evtBookingType != BookingType.CONTENT_DOWNLOAD) &&
		    (this.evtBookingType != BookingType.REMOTE_BOOK_CONTENT_DOWNLOAD)){
			throw new BookingException(BookingException.GET_FAILED,
					"Not Download Type Booking");
		}

		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			this.evtStatus = natGetDownloadStatus(evtLoc);
		}
		if (this.evtStatus == JNI.ERROR) {
			throw new BookingException(BookingException.GET_FAILED);
		}
		return this.evtStatus;
	}

	public int getEventContentType() {
		return this.contentType;
	}

	public String getEventContentURL() {
		return this.contentURL;
	}

	public boolean getEventProgressivePlaybackOption() {
		return (this.progressivePlaybackOption != 0);
	}

	public int getEventDownloadDuration() throws BookingException {
		if ((this.evtBookingType != BookingType.CONTENT_DOWNLOAD) &&
		    (this.evtBookingType != BookingType.REMOTE_BOOK_CONTENT_DOWNLOAD)){
			throw new BookingException(BookingException.GET_FAILED,
					"Not Download Type Booking");
		}

		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			this.recordDuration = getEventRecordDuration();
		}
		return this.recordDuration;
	}

	public int getEventDownloadReasonCode() throws BookingException {

		if (((this.evtBookingType != BookingType.CONTENT_DOWNLOAD) && (this.evtBookingType != BookingType.REMOTE_BOOK_CONTENT_DOWNLOAD))
				|| (ContentOriginType.LOCAL != this.evtLoc.getOrigin())) {
			throw new BookingException(BookingException.GET_FAILED,
					"Not Content Download Type Booking");
		}
		recordReason = getEventRecordReasonCode();

		return this.recordReason;
	}

	public int getEventDownloadStartTime() throws BookingException {
		if ((this.evtBookingType != BookingType.CONTENT_DOWNLOAD)
				&& (this.evtBookingType != BookingType.REMOTE_BOOK_CONTENT_DOWNLOAD)) {
			throw new BookingException(BookingException.GET_FAILED,
					"Not Content Download Type Booking");
		}
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			this.recordStartTime = getEventRecordStartTime();
		}
		return this.recordStartTime;
	}

	public int getEventDiskDownloadSize() throws BookingException {
		if (((this.evtBookingType != BookingType.CONTENT_DOWNLOAD) && (this.evtBookingType != BookingType.REMOTE_BOOK_CONTENT_DOWNLOAD))
				|| (ContentOriginType.LOCAL != this.evtLoc.getOrigin())) {
			throw new BookingException(BookingException.GET_FAILED,
					"Not Content Download Type Booking");
		}
		return getEventDiskRecordSize();
	}

	public long getCatchupEventStartTime() {
		return this.catchupEventStartTime;
	}

	public long getSuspendedReasonCode() {
		return this.suspendedReasonCode;
	}

	public long getBytesTransferred() {
		return natGetBytesTransferred(this.evtLoc);
	}

	public long getCurrentTransferRate() {
		return natGetTransferRate(this.evtLoc);
	}

	public void setEventContentType(final int contentType)
			throws DiskException {
		switch (contentType) {
		case IPEventContentType.CONTENT_TYPE_MOVIE:
		case IPEventContentType.CONTENT_TYPE_TRAILERS:
		case IPEventContentType.CONTENT_TYPE_MARKETING_VIDEO:
		case IPEventContentType.CONTENT_TYPE_HELP_VIDEO:
			final int ret = natSetEventContentType(this.evtLoc, contentType);
			if (ret == JNI.ERROR) {
				throw new DiskException(DiskException.SET_FAILED);
			}
			break;

		default:
			throw new IllegalArgumentException();
		}
	}
	
	public void setEventOfferType(final int offerType)
		throws DiskException {
		final int ret = natSetEventOfferType(this.evtLoc, offerType);
		if (ret == JNI.ERROR) {
			throw new DiskException(DiskException.SET_FAILED);
		}
	}

	private static native int natIntializePDLEvent(
		PDLEventImpl thisObject);

	private static native int natGetDownloadStatus(
		XTVEventLocator eventLocator);

	private static native int natGetBytesTransferred(
	   XTVEventLocator eventLocator);

	private static native int natGetTransferRate(
	   XTVEventLocator eventLocator);

	private static native int natSetEventContentType(
			XTVEventLocator eventLocator, int contentType);
	
	private static native int natSetEventOfferType(
			XTVEventLocator eventLocator, int offerType);
}

