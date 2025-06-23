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
 *  Project Name        :  NDS Core EPG Engine                                            	*
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi				*
 *  File Name           :  IDiskEventImpl.java               			*
 *  Author              :
 *  Originated          :							*
 *                                                                             	*
 *  Description         :  Interface to deal with Disk SI module	        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   KirtiK  $$Date:   Oct 1 2007 $ 		*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi.internal;

//[FEATURE_IXTV_START]//
import com.nds.core.content.ContentOriginType;
import com.nds.core.iXTV.xtvsi.IBookingException;
import com.nds.core.iXTV.xtvsi.IDiskEvent;
import com.nds.core.iXTV.xtvsi.IRecordStatus;
import com.nds.core.iXTV.xtvsi.IResolutionType;
import com.nds.core.si.event.IEventCategory;
import com.nds.core.si.event.IEventLocator;
import com.nds.core.si.event.internal.IDVBEventCategoryImpl;
import com.nds.core.util.InvalidLocatorException;
import com.nds.core.util.internal.IJNI;


/**
 * <p>
 * <code>IDiskEventImpl</code> is an implementation class.
 * </p>
 *
 * <p>
 * <code>IDiskEventImpl</code>Implements the <code>IDiskEvent</code>interface .
 * </p>
 */
public class IDiskEventImpl implements IDiskEvent {

	/* Dont change the values of these constannts..It has a direct mapping in xtv.h*/

	/* Event record time info set/get code */
	private static final int RECORD_TIME_INFO_START_TIME = 0;

	private static final int RECORD_TIME_INFO_DURATION = 1;

	/* Event disk get/set info codes */
	private static final int DISK_RECORD_INFO_ESTIMATED_SIZE = 0;

	private static final int DISK_RECORD_INFO_ACUTAL_SIZE = 1;

	private static final int DISK_RECORD_INFO_PARTION_TYPE = 2;

	private static final int DISK_RECORD_INFO_STORE_TYPE = 3;

	private static final int DISK_RECORD_INFO_SET_PARTION_TYPE = 4;

	private static final int DISK_RECORD_INFO_SET_STORE_TYPE = 5;

	/* Event status get code */
	private static final int EVENT_STATUS_INFO_GENERAL = 0;

	private static final int EVENT_STATUS_INFO_RECORD = 1;

	private static final int EVENT_STATUS_INFO_REMIND = 2;

	private static final int EVENT_STATUS_INFO_RECORD_REASON = 3;

	private static final int EVENT_STATUS_INFO_VIEWING = 4;

	private static final int EVENT_STATUS_INFO_FULLY_VIEWED = 5;

	private static final int EVENT_STATUS_COPY_PROPERTY = 6;

	private static final int EVENT_STATUS_COPIED = 7;

	private static final int EVENT_BOOKING_TYPE = 8;

	private static final int EVENT_LAST_PLAYED_POSITION = 9;

	/**
	 * Return code of native functions. native function returned with an error.
	 */
	private static final int JNI_ERROR = -1;
	/**
	 * Return code of native functions. native function returned true.
	 */
	private static final int JNI_TRUE = 1;

	/**
	 * XTV Event locator.
	 */
	protected IXTVEventLocatorImpl evtLoc;


	/**
	 * XTV Event category.
	 */
	protected IDVBEventCategoryImpl evtCategory;

	/**
	 * XTV Event final expiry date.
	 */
	protected long finalExpirationDate = 0;

    /**
	 * XTV Event expiry date.
	 */
	protected long expirationDate = 0;
	/**
	 * XTV Event Rating.
	 */
	protected int evtRating;

	/**
	 * XTV Event Content.
	 */
	protected int evtContent;

	/**
	 * XTV Event schedule start time in Seconds.
	 */
	protected int evtStratTime;

	/**
	 * XTV Event schedule duration in seconds.
	 */
	protected int evtDuration;

	/**
	 * XTV Event booking type.
	 */
	protected int evtBookingType;


	/**
	 * This field will indicate whether this event resolution type is SD / HD.
	 */
	protected int eventResolutionType;

	/**
	 * XTV event User Nibble
	 */
	private int evtUserNibble;
	
	/**
	 * This field will indicate whether this event is series event or not.
	 * 
	 */
	protected int isSeriesEvent;

	public static final boolean featureEnabled = true;

	protected int getDiskInfo(int propType) throws IBookingException {

		final int propValue = natGetXTVEventDiskInfo(this.evtLoc, propType);
		if (propValue == JNI_ERROR) {
			throw new IBookingException(IBookingException.GET_FAILED,
					"Disk property failed ");
		}
		return propValue;
	}


	protected int getEventStatusInfo(int propType) throws IBookingException {
		final int propValue = natGetXTVEventStatusInfo(this.evtLoc, propType);
		if (propValue == JNI_ERROR) {
			throw new IBookingException(IBookingException.GET_FAILED,
					"Event status property failed ");
		}
		return propValue;
	}

	/**
	 * Create the Disk Event using the locator
	 *
	 * @param loc
	 * @throws IBookingException
	 * @throws InvalidLocatorException
	 */

	public IDiskEventImpl(IEventLocator loc) throws IBookingException,
				InvalidLocatorException {

			this.evtLoc = new IXTVEventLocatorImpl(loc);
			this.isSeriesEvent=IJNI.FALSE;
			this.evtCategory = new IDVBEventCategoryImpl(0, 0);
			this.eventResolutionType = IResolutionType.TYPE_NONE;

		}


	// implementation of event class.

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
		return this.evtStratTime;
	}


	public int getEventDuration() {
		return this.evtDuration;
	}


	public String getEventLongDescription() {
		return natGetXTVEventLongDescription(this.evtLoc);
	}
	// Disk Event

	public int getEventBookingType() throws IBookingException {
		this.evtBookingType = getEventStatusInfo(EVENT_BOOKING_TYPE);
		return this.evtBookingType;
	}



	public boolean getEventViewedStatus() throws IBookingException {
		boolean viewedStatus = false;
		final int jRet = getEventStatusInfo(EVENT_STATUS_INFO_VIEWING);
		if (jRet == JNI_TRUE) {
			viewedStatus = true;
		}
		return viewedStatus;
	}


	public int getEventDiskPartionType() throws IBookingException {
		return getDiskInfo(DISK_RECORD_INFO_PARTION_TYPE);
	}


	public int getEventDiskStoreType() throws IBookingException {
		return getDiskInfo(DISK_RECORD_INFO_STORE_TYPE);

	}



	public int getEventLastPlayedPosition() throws IBookingException {
		final int recordStatus = getEventRecordStatus();
		if (recordStatus == IRecordStatus.SCHEDULED_TO_RECORD
				|| recordStatus == IRecordStatus.FAILED_TO_RECORD) {
			throw new IBookingException(IBookingException.GET_FAILED,
					"Not recorded on to the disk");
		}

		return getEventStatusInfo(EVENT_LAST_PLAYED_POSITION);
	}


	// Methods for IXTVEventImpl


	public int getEventRecordStatus() throws IBookingException {

		return getEventStatusInfo(EVENT_STATUS_INFO_RECORD);
	}

	public int getEventRecordReasonCode() throws IBookingException {

		return getEventStatusInfo(EVENT_STATUS_INFO_RECORD_REASON);
	}

	public int getEventRecordStartTime() throws IBookingException {


		final int startTime = natGetXTVEventRecordTimeInfo(this.evtLoc,
				RECORD_TIME_INFO_START_TIME);
		if (startTime == JNI_ERROR) {
			throw new IBookingException(IBookingException.GET_FAILED,
					"Record start time not available");
		}
		return startTime;
	}

	public int getEventRecordDuration() throws IBookingException {


		final int duration = natGetXTVEventRecordTimeInfo(this.evtLoc,
				RECORD_TIME_INFO_DURATION);
		if (duration == JNI_ERROR) {
			throw new IBookingException(IBookingException.GET_FAILED,
					"wrong duration");
		}
		return duration;
	}

	public int getEventDiskRecordSize() throws IBookingException {
		return getDiskInfo(DISK_RECORD_INFO_ACUTAL_SIZE);
	}

public int getContentStatus() throws IBookingException {

	final int status = natGetDiskEventContentStatus(this.evtLoc);

	if (status == JNI_ERROR) {
		throw new IBookingException(IBookingException.GET_FAILED);
	}
	return status;
}

	public String getEventName() {

		return natGetXTVEventNameLang(this.evtLoc, false);

	}

	public String getEventName(boolean parsingRequired) {
		return natGetXTVEventNameLang(this.evtLoc, parsingRequired);
	}


	public String getEventDescription() {
		return natGetXTVEventDescription(this.evtLoc);
	}

	public int getEventResolutionType() {
		return this.eventResolutionType;
	}


	public long getFinalExpirationDate() {
		return this.finalExpirationDate;
	}
	
	public long getExpirationDate() {
		return this.expirationDate;
	}

	public boolean isContentAvailable() {
		boolean isAvailable = true;
		/*The below API should be called only for the Local origin events, because if the
              request for playback is for a Home Network disk event, this API will fail as
              the content for the event will be available on a remote disk */
		if (this.evtLoc.getOrigin() == ContentOriginType.LOCAL) {
			isAvailable = natIsContentAvailable(this.evtLoc);
		}
		return isAvailable;
	}

	public boolean isSeriesEvent() {
		return this.isSeriesEvent == IJNI.TRUE;
	}


	private static native String natGetXTVEventNameLang(
			IXTVEventLocatorImpl locator, boolean parsingRequuired);

	private static native String natGetXTVEventLongDescription(
			IXTVEventLocatorImpl locator);
	private static native int natGetXTVEventStatusInfo(
			IXTVEventLocatorImpl locator, int eventStatusInfoType);

	private static native int natGetXTVEventRecordTimeInfo(
			IXTVEventLocatorImpl locator, int eventRecordTimeInfoType);

	private static native int natGetDiskEventContentStatus(
			IXTVEventLocatorImpl locator);

	private static native int natGetXTVEventDiskInfo(
			IXTVEventLocatorImpl locator, int IDiskEventInfoType);

	private static native String natGetXTVEventDescription(
			IXTVEventLocatorImpl xtvEventLocator);

	private static native boolean natIsContentAvailable(
			IXTVEventLocatorImpl locator);


}
//[FEATURE_IXTV_END]//

