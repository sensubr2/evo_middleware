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
 *  Task/Module Name    :  com.nds.core.epg.xtvsi				*
 *  File Name           :  DiskEventImpl.java               			*
 *  Author              :  Kirti Kitekar                                       	*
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

package com.nds.core.epg.xtvsi;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.epg.appbase.DVBStringImpl;
import com.nds.core.epg.appbase.LocatorImpl;
import com.nds.core.epg.si.event.DVBEventCategoryImpl;
import com.nds.core.epg.videoguard.PurchaseAuxiliaryDataImpl;
import com.nds.core.epg.videoguard.PurchaseImpl;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.system.DiskException;
import com.nds.epg.videoguard.PPVType;
import com.nds.epg.videoguard.Purchase;
import com.nds.epg.videoguard.PurchaseAuxiliaryData;
import com.nds.epg.videoguard.PurchaseOption;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.VideoFormatType;
//[FEATURE_SYNC_AND_GO_START]//
import com.nds.epg.xtvsi.SideloadInfo;
//[FEATURE_SYNC_AND_GO_END]//
import com.nds.epg.xtvsi.ContentOffsetInfo;
import com.nds.core.epg.xtvsi.ContentOffsetInfoImpl;


/**
 * <p>
 * <code>DiskEventImpl</code> is an implementation class.
 * </p>
 *
 * <p>
 * <code>DiskEventImpl</code>Implements the <code>DiskEvent</code>interface .
 * </p>
 */
public class DiskEventImpl implements DiskEvent {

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

	private static final int DISK_RECORD_INFO_ARCHIVED = 6;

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
	 * XTV Event locator.
	 */
	protected XTVEventLocatorImpl evtLoc;

	/**
	 * XTV Event category.
	 */
	protected DVBEventCategoryImpl evtCategory;

	/*
	 * DVB String Encoded Name of the event.
	 */
	protected DVBString evtNameDvbStr;

	/*
	 * Parent Locator
	 */
	private Locator parentLoc;

	/*
	 * Thumbnail URL associated with the event.
	 * This information will be filled only if the event is fetched as
	 * a result of global search operation.
	 */
	private String thumbnailURL;

	/*
	 * Name of the event.
	 */
	protected String evtName;

	/**
	 * XTV Event booking prority.
	 */
	protected long evtBookingPriority;

	/**
	 * XTV Event final expiry date.
	 */
	protected long finalExpirationDate = 0;

    /**
	 * XTV Event expiry date.
	 */
	protected long expirationDate = 0;

	/**
	 * Exhibition time of an event.
	 */
	protected long exhibitionTime;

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
	 * Event booking time in UTC time.
	 */
	protected int evtBookingTime;

	/**
	 * XTV Event schedule duration in seconds.
	 */
	protected int evtDuration;

	/**
	 * XTV Event type.
	 */
	protected int evtType;

	/**
	 * XTV Event PPV flag.
	 */
	protected int evtPPVFlag;

	/**
	 * FECM for this event is avaliable.
	 */
	protected int evtFECMFlag;

	/**
	 * XTV Event booking type.
	 */
	protected int evtBookingType;

	/**
	 * This field will indicate whether this event is series event or not.
	 * Values can only be JNI.TURE or JNI.FALSE
	 */
	protected int isSeriesEvent;

	/**
	 * This field will indicate whether this event VideoFormatType type is SD/HD/3D/4K/HDR10/HDR10+/HLG.
	 */
	protected int eventResolutionType;

	/*
	 * Status of the event - whether recorded/recording/downloaded/downloading
	 * etc.
	 */
	protected int evtStatus;

	/*
	 * Status of the content - whether ALL/PARTIAL/SUSPENDED etc.
	 */
	protected int contentStatus;

	/*
	 * Indicates the record start time.
	 */
	protected int recordStartTime;

	/*
	 * Indicates the record duration.
	 */
	protected int recordDuration;

	/**
	 *  Event Episode number.
	 */
	protected int episodeNumber;

	/**
	 *  Event Season number.
	 */
	protected int seasonNumber;

	/**
	 * XTV event User Nibble
	 */
	private int evtUserNibble;

	/**
	 * XTV event radio status.
	 */
	private int evtServiceType;
	/*
	 * Disk event offset which can be added in UTC time to get the local time.
	 */

	private int evtUTCOffset;
	/*
	 * Price of the event, if the event is purchasable
	 */
	private int price;

	/*
	 * Star Rating
	 */
	private int starRating;

	/*
	 * Year of Release
	 */
	private int yearOfRelease;

	/*
	 * Source of this event.
	 */
	private int contentSourcetype;

	/*
	 * Indicates if the event is stored permanently (should not be deleted).
	 */
	private int diskStoreType;

	/*
	 * Indicates the disk estimated size in case of PDL events.
	 */
	private int diskEstimatedSize;

	/*
	 * Indicates the disk estimated size in case of PDL events.
	 */
	private int diskRecordSize;

	/*
	 * Indicates the offer type of the event, which was set by application
	 * during booking.
	 */
	private int offerType = BookingOptions.PURCHASED_OFFER_TYPE_NONE;

	/*
	 * Indicates the record reason code.
	 */
	private int recordReasonCode;

	/**
	 * This field will indicate whether this event is compatible with the
	 * present smart card or not.
	 */
	protected boolean isCACompatible;

	/*
	 * Indicates if the event has been viewed or not.
	 */
	private boolean isViewed;

	public static final boolean featureEnabled = true;

	/**
	 * Default constructor.
	 *
	 * <p>
	 * This should be called only for Global Search result elements.
	 * </p>
	 *
	 */
	public DiskEventImpl() {

		this.evtLoc = new XTVEventLocatorImpl();
		this.evtCategory = new DVBEventCategoryImpl(0, 0);
		this.parentLoc = new LocatorImpl();
		this.evtBookingPriority = 0;
		this.evtRating = 0;
		this.evtContent = 0;
		this.evtStratTime = 0;
		this.evtBookingTime = 0;
		this.evtDuration = 0;
		this.evtType = 0;
		this.evtPPVFlag = 0;
		this.evtFECMFlag = 0;
		this.evtBookingType = 0;
		this.isSeriesEvent = 0;
		this.eventResolutionType = 0;
		this.evtUserNibble = 0;
		this.evtServiceType = 0;
		this.price = 0;
		this.thumbnailURL = null;
		this.evtName = null;
		this.starRating = 0;
		this.yearOfRelease = 0;
		this.evtStatus = 0;
		this.diskEstimatedSize = 0;
		this.diskStoreType = 0;
		this.isViewed = false;
		this.contentStatus = 0;
		this.recordStartTime = 0;
		this.recordDuration = 0;
		this.episodeNumber = 0;
		this.seasonNumber = 0;
		this.exhibitionTime = 0;
		this.diskRecordSize = 0;
		this.offerType = BookingOptions.PURCHASED_OFFER_TYPE_NONE;
		this.evtNameDvbStr = new DVBStringImpl();
	}

	protected int getDiskInfo(final int propType) throws BookingException {
		if ((this.evtBookingType == BookingType.REMIND)
				|| (this.evtBookingType == BookingType.AUTO_TUNE_REMIND)) {
			throw new BookingException(BookingException.GET_FAILED,
					"Not Record Type Booking");
		}
		final int propValue = natGetXTVEventDiskInfo(this.evtLoc, propType);
		if (propValue == JNI.ERROR) {
			throw new BookingException(BookingException.GET_FAILED,
					"Disk property failed ");
		}
		return propValue;
	}

	protected int getEventStatusInfo(final int propType) throws BookingException {
		final int propValue = natGetXTVEventStatusInfo(this.evtLoc, propType);
		if (propValue == JNI.ERROR) {
			throw new BookingException(BookingException.GET_FAILED,
					"Event status property failed ");
		}
		return propValue;
	}

	/**
	 * Create the Disk Event using the locator
	 *
	 * @param loc
	 * @throws BookingException
	 * @throws InvalidLocatorException
	 */
	public DiskEventImpl(final EventLocator loc) throws BookingException,
			InvalidLocatorException {

		this.evtLoc = new XTVEventLocatorImpl(loc);
		this.evtCategory = new DVBEventCategoryImpl(0, 0);
		this.isSeriesEvent = JNI.FALSE;
		this.eventResolutionType = VideoFormatType.TYPE_NONE;
		this.evtServiceType = DVBService.SERVICE_TYPE_UNKNOWN;
		this.evtUTCOffset = DiskEvent.INVALID_UTC_BOOKING_TIME_OFFSET;
		this.recordStartTime = 0;
		this.recordDuration = 0;
		this.exhibitionTime = 0;
		this.diskRecordSize = 0;
		//[FEATURE_XTV_TWO_STEP_INIT_START]//
		this.isCACompatible = false;
	//[FEATURE_XTV_TWO_STEP_INIT_END]//
	}

	// implementation of event class.
	public int getEventType() {
		return this.evtType;
	}

	public EventLocator getEventLocator() {
		return this.evtLoc;
	}

	public EventCategory getEventCategory() {
		return this.evtCategory;
	}

	public int getEventRating() {
		return this.evtRating;
	}

	public int getEventContent() {
		return this.evtContent;
	}

	public int getEventUserNibble(final byte requiredNibble)
			throws InvalidParameterException {
		int ret = JNI.ERROR;

		if ((requiredNibble < Event.FIRST_USER_NIBBLE)
				|| (requiredNibble > Event.BOTH_USER_NIBBLES)) {
			throw new InvalidParameterException(0, "Invalid Parameter");
		}
		if (requiredNibble == FIRST_USER_NIBBLE) {
			ret = ((this.evtUserNibble & 0xF0) >> 4);
		} else if (requiredNibble == SECOND_USER_NIBBLE) {
			ret = this.evtUserNibble & 0x0F;
		} else if (requiredNibble == BOTH_USER_NIBBLES) {
			ret = this.evtUserNibble;
		}
		return ret;
	}

	public int getEventStartTime() {
		return this.evtStratTime;
	}

	public int getEventBookingTime() {
		return this.evtBookingTime;
	}

	public int getEventDuration() {
		return this.evtDuration;
	}

	/**
	 * @Deprecated use getName instead of getEventName.
	 */
	public String getEventName() {
		return getName();
	}

	public String getName() {
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			if (this.evtName == null) {
				final String eventName = natGetXTVEventName(this.evtLoc);
				this.evtName = eventName;
			}
		}
		return this.evtName;
	}

	public String getEventDescription() {
		/* For Home Network content, this should be fetched from MDM */
		String desc = null;

		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			desc = natGetXTVEventDescription(this.evtLoc);
		}
		return desc;
	}

	public String getEventLongDescription() {
		/* For Home Network content, this should be fetched from MDM */
		String desc = null;

		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			desc = natGetXTVEventLongDescription(this.evtLoc);
		}
		return desc;
	}

	public byte[] getEventExtendedInformation()
			throws DataNotAvailableException {
	//[FEATURE_EXT_EVENT_INFO_START]//
		if (featureEnabled) {
			byte[] synopsis = null;
			if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
				synopsis = natGetXTVExtendedEventDescription(this.evtLoc);
			}
			if ((synopsis != null) && (synopsis.length > 0)) {
				return synopsis;
			} else {
				throw new DataNotAvailableException(0, "Info not available");
			}
		} else
	//[FEATURE_EXT_EVENT_INFO_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_EXT_EVENT_INFO);
		}
	}

	// Disk Event

	public boolean isPPVEvent() {
		return (this.evtPPVFlag != 0);
	}

	public boolean isFECMAvailable() {
		return (this.evtFECMFlag != 0);
	}

	public long getEventBookingPriority() {
		return this.evtBookingPriority;
	}

	public int getEventBookingType() throws BookingException {
        if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
		    this.evtBookingType = getEventStatusInfo(EVENT_BOOKING_TYPE);
        }
		return this.evtBookingType;
	}

	public void setEventBookingType(final int bookingType) throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.SET_FAILED);
		}

		if (((this.evtBookingType != BookingType.REMIND) && (this.evtBookingType != BookingType.REMOTE_BOOK_REMIND))
				|| (bookingType != BookingType.AUTO_TUNE_REMIND)) {
			throw new BookingException(BookingException.SET_FAILED,
					"Not Remind Type Booking");
		}

		final int jRet = natSetXTVEventBookingType(this.evtLoc, bookingType);
		if (jRet == JNI.ERROR) {
			throw new BookingException(BookingException.SET_FAILED,
					"Change booking type failed");
		}
		this.evtBookingType = bookingType;
	}

	public int getEventBookingStatus() throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.GET_FAILED);
		}
		return getEventStatusInfo(EVENT_STATUS_INFO_GENERAL);
	}

	public boolean getEventViewedStatus() throws BookingException {
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			final int jRet = getEventStatusInfo(EVENT_STATUS_INFO_VIEWING);
			if (jRet == JNI.TRUE) {
				this.isViewed = true;
			}
		}

		return this.isViewed;
	}

	public boolean getEventCopyFlag() throws BookingException {
		if ((this.evtBookingType == BookingType.REMIND)
				|| (this.evtBookingType == BookingType.AUTO_TUNE_REMIND)) {
			throw new BookingException(BookingException.GET_FAILED,
					"Not Record Type Booking");
		}

		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.GET_FAILED);
		}

		boolean copyToDevice = false;
		final int jRet = getEventStatusInfo(EVENT_STATUS_COPY_PROPERTY);
		if (jRet == JNI.TRUE) {
			copyToDevice = true;
		}
		return copyToDevice;
	}

	public void setEventCopyFlag(final boolean copyToDevice) {
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			natSetXTVEventCopyPoperty(this.evtLoc, copyToDevice);
		}
	}

	public boolean getEventCopyStatus() throws BookingException {
		if ((this.evtBookingType == BookingType.REMIND)
				|| (this.evtBookingType == BookingType.AUTO_TUNE_REMIND)) {
			throw new BookingException(BookingException.GET_FAILED,
					"Not Record Type Booking");
		}

		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.GET_FAILED);
		}

		boolean copyStatus = false;
		final int jRet = getEventStatusInfo(EVENT_STATUS_COPIED);
		if (jRet == JNI.TRUE) {
			copyStatus = true;
		}
		return copyStatus;
	}

	public int getEventDiskEstimatedSize() throws BookingException {
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			this.diskEstimatedSize = getDiskInfo(DISK_RECORD_INFO_ESTIMATED_SIZE);
		}
		return this.diskEstimatedSize;
	}

	public int getEventDiskPartionType() throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.GET_FAILED);
		}

		return getDiskInfo(DISK_RECORD_INFO_PARTION_TYPE);
	}

	public void setEventDiskPartionType(final int partionId) {
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			natSetXTVEventDiskInfo(this.evtLoc, partionId,
					DISK_RECORD_INFO_SET_PARTION_TYPE);
		}
	}

	public int getEventDiskStoreType() throws BookingException {
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			this.diskStoreType = getDiskInfo(DISK_RECORD_INFO_STORE_TYPE);
		}
		return this.diskStoreType;
	}

	public void setEventDiskStoreType(final int diskStoreType) {
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			natSetXTVEventDiskInfo(this.evtLoc, diskStoreType,
					DISK_RECORD_INFO_SET_STORE_TYPE);
		}
	}

	public Purchase getPurchaseInfo() throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.GET_FAILED);
		}

		PurchaseImpl ppvData = null;
		try {
			ppvData = new PurchaseImpl(this.evtLoc);
		} catch (VideoGuardException e) {
			throw new BookingException(BookingException.GET_FAILED,
					"Non Ppv Type Booking");
		} catch (InvalidParameterException e) {
			throw new BookingException(BookingException.GET_FAILED,
					"Non Ppv Type Booking");
		}
		return ppvData;
	}

	public void setPurchaseInfo(final int purchaseType, final PurchaseOption purchaseOption)
			throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.SET_FAILED);
		}
		if (purchaseType < PPVType.NONE || purchaseType > PPVType.TPPV) {
			throw new BookingException(BookingException.SET_FAILED,
					"Non Ppv Type Booking");
		}
		/* Here the purchaseOptions can be null, if the FECMs are not available */
		final PurchaseImpl purchaseData = new PurchaseImpl();
		purchaseData.setPPVInfoFromPurchaseOption(purchaseType, purchaseOption);
		setPurchaseInfo(purchaseData);
	}

	public void setPurchaseInfo(final Purchase ppvInfo) throws BookingException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.SET_FAILED);
		}
		if (ppvInfo == null) {
			throw new BookingException(BookingException.SET_FAILED,
					"Non Ppv Type Booking");
		}
		final PurchaseImpl ppvData = (PurchaseImpl) ppvInfo;
		try {
			ppvData.setPurchaseInfo(this.evtLoc);
		} catch (VideoGuardException e) {
			throw new BookingException(BookingException.GET_FAILED,
					"Non Ppv Type Booking");
		}
	}

	public int getEventLastPlayedPosition() throws BookingException {
		/* For non-local events fetch last played position from MDM */
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.GET_FAILED);
		}
		final int recordStatus = getEventRecordStatus();
		if (recordStatus == RecordStatus.SCHEDULED_TO_RECORD
				|| recordStatus == RecordStatus.FAILED_TO_RECORD) {
			throw new BookingException(BookingException.GET_FAILED,
					"Not recorded on to the disk");
		}

		return getEventStatusInfo(EVENT_LAST_PLAYED_POSITION);
	}

	/**
	 * @see Event for more information
	 */
	public boolean isSeriesEvent() {
		return (this.isSeriesEvent == JNI.TRUE);
	}

	public boolean isFullyViewed() {
		boolean isFullyViewed = false;
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			int jRet = JNI.ERROR;
			try {
				jRet = getEventStatusInfo(EVENT_STATUS_INFO_FULLY_VIEWED);
			} catch (BookingException e) {
			}
			if (jRet == JNI.TRUE) {
				isFullyViewed = true;
			}
		}
		return isFullyViewed;
	}

	// Methods for XTVEventImpl

	public int getEventRemindStatus() throws BookingException {
		if ((this.evtBookingType != BookingType.REMIND)
				&& (this.evtBookingType != BookingType.AUTO_TUNE_REMIND)) {
			throw new BookingException(BookingException.GET_FAILED,
					"Not Remind Type Booking");
		}

		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			this.evtStatus = getEventStatusInfo(EVENT_STATUS_INFO_REMIND);
		}
		return this.evtStatus;
	}

	public int getEventRecordStatus() throws BookingException {
		if ((this.evtBookingType == BookingType.REMIND)
				|| (this.evtBookingType == BookingType.AUTO_TUNE_REMIND)) {
			throw new BookingException(BookingException.GET_FAILED,
					"Not Record Type Booking");
		}
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			this.evtStatus = getEventStatusInfo(EVENT_STATUS_INFO_RECORD);
		}
		return this.evtStatus;
	}

	public int getEventRecordReasonCode() throws BookingException {
		if ((this.evtBookingType == BookingType.REMIND)
				|| (this.evtBookingType == BookingType.AUTO_TUNE_REMIND)
				|| (this.evtBookingType == BookingType.REMOTE_BOOK_REMIND)) {
			throw new BookingException(BookingException.GET_FAILED,
					"Not Record/Download Type Booking");
		}
		/* Get from local DB the record reason for local content */
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			return getEventStatusInfo(EVENT_STATUS_INFO_RECORD_REASON);
		} else if (ContentOriginType.REMOTE_NETWORK == this.evtLoc.getOrigin()) {
			/* Reason code is already filled from temp planner DB */
			return this.recordReasonCode;
		} else {
			/* For MRDVR fetch Record reason code from MDM */
			throw new BookingException(BookingException.GET_FAILED);
		}
	}

	public int getEventRecordStartTime() throws BookingException {
		if ((this.evtBookingType == BookingType.REMIND)
				|| (this.evtBookingType == BookingType.AUTO_TUNE_REMIND)
				|| (this.evtBookingType == BookingType.REMOTE_BOOK_REMIND)) {
			throw new BookingException(BookingException.GET_FAILED,
					"Not Record/Download Type Booking");
		}
		int startTime = 0;
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			startTime = natGetXTVEventRecordTimeInfo(this.evtLoc,
					RECORD_TIME_INFO_START_TIME);
			if (startTime == JNI.ERROR) {
				throw new BookingException(BookingException.GET_FAILED,
						"Record start time not available");
			}
		} else {
			startTime = this.recordStartTime;
		}

		return startTime;
	}

	public int getEventRecordDuration() throws BookingException {
		if ((this.evtBookingType == BookingType.REMIND)
				|| (this.evtBookingType == BookingType.AUTO_TUNE_REMIND)
				|| (this.evtBookingType == BookingType.REMOTE_BOOK_REMIND)) {
			throw new BookingException(BookingException.GET_FAILED,
					"Not Record/Download Type Booking");
		}

		int duration = 0;
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			duration = natGetXTVEventRecordTimeInfo(this.evtLoc,
					RECORD_TIME_INFO_DURATION);
			if (duration == JNI.ERROR) {
				throw new BookingException(BookingException.GET_FAILED,
						"wrong duration");
			}
		} else {
			duration = this.recordDuration;
		}
		return duration;
	}

	public int getEpisodeNumber() {
		return this.episodeNumber;
	}

	public int getSeasonNumber() {
		return this.seasonNumber;
	}

	public int getEventDiskRecordSize() throws BookingException {
		/* For non-local events fetch Record reason code from MDM */
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.GET_FAILED);
		}
		diskRecordSize = getDiskInfo(DISK_RECORD_INFO_ACUTAL_SIZE);

		return diskRecordSize;
	}

	public int getContentStatus() throws BookingException {
		if ((this.evtBookingType == BookingType.REMIND)
				|| (this.evtBookingType == BookingType.AUTO_TUNE_REMIND)) {
			throw new BookingException(BookingException.GET_FAILED,
					"Not Record Type Booking");
		}

		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			final int status = natGetDiskEventContentStatus(this.evtLoc);

			if (status == JNI.ERROR) {
				throw new BookingException(BookingException.GET_FAILED);
			}
			this.contentStatus = status;
		}
		return this.contentStatus;
	}

	public DVBString getEventNameWithDVBEncoding() {
		DVBStringImpl ndsStr = null;
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			ndsStr = new DVBStringImpl();
			natGetXTVEventNameLang(this.evtLoc, false, ndsStr);
		}
		return ndsStr;
	}

	public DVBString getEventNameDVBString() {
		DVBString dvbStr = null;

		/* Get the DVBString. */
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			dvbStr = new DVBStringImpl();
			final int retVal = natGetXTVEventNameLang(this.evtLoc, false,
					dvbStr);
			if (retVal == JNI.OK) {
				/* Update the DVB String */
				this.evtNameDvbStr = dvbStr;
			} else {
				/* Fill the cached Event name DVB string */
				dvbStr = this.evtNameDvbStr;
			}
		} else {
			/* Creating DVBString for the remote contents. */
			dvbStr = this.evtNameDvbStr;
		}
		return dvbStr;
	}

	public DVBString getEventNameDVBString(final boolean parsingRequired) {
		/* Get the unparsed DVB String. */
		DVBString dvbStr = getEventNameDVBString();

		if (parsingRequired) {
			try {
				if ((getEventBookingType() == BookingType.SERIES_RECORD)
						|| (getEventBookingType() == BookingType.XPUSH)
						|| (isSeriesEvent())) {

					final DVBString parsedDvbStr = new DVBStringImpl();
					final int retVal = natGetParsedXTVEventName(dvbStr,
							parsedDvbStr);
					if (retVal == JNI.OK) {
						dvbStr = parsedDvbStr;
					}
				}
			} catch (BookingException e) {
				e.printStackTrace();
			}
		}
		return dvbStr;
	}

	public DVBString getEventDescriptionDVBString() {
		DVBStringImpl description = null;
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			description = new DVBStringImpl();
			natPopulateXTVEventDescription(this.evtLoc, description);
		}
		return description;
	}

	public DVBString getEventExtendedInformationDVBString()
			throws DataNotAvailableException {
	//[FEATURE_EXT_EVENT_INFO_START]//
		if (featureEnabled) {
			byte[] ext_info;
			final Integer charSet = new Integer(0);
			if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
				throw new DataNotAvailableException(0);
			}

			ext_info = natGetXTVExtendedEventDescriptionCharset(this.evtLoc,
					charSet);
			if ((ext_info != null) && (ext_info.length > 0)) {
				final DVBStringImpl description = new DVBStringImpl(ext_info, charSet
						.intValue());
				return description;
			} else {
				throw new DataNotAvailableException(0, "Info not available");
			}

		} else
	//[FEATURE_EXT_EVENT_INFO_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_EXT_EVENT_INFO);
		}
	}

	public int getEventResolutionType() {
		return this.eventResolutionType;
	}

	public int getServiceType() {
		return this.evtServiceType;
	}

	public byte[] getFecm() {
		byte[] fecm = natQueryFECM(evtLoc);

		if (fecm == null) {
			// Native Byte array is NULL,SoEPGE should pass byte array of length
			// 0
			fecm = new byte[0];
		}
		return fecm;
	}

	public void setName(final String eventName) throws DiskException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new DiskException(DiskException.SET_FAILED);
		}

		if (eventName == null) {
			throw new IllegalArgumentException("Invalid Event Name Passed");
		}
		final int ret = natSetEventName(this.evtLoc, eventName);

		if (ret == JNI.ERROR) {
			throw new DiskException(DiskException.SET_FAILED);
		}
		this.evtName = eventName;
	}

	public byte[] getEventPrivateData(final int privateCatalogDataType)
			throws DataNotAvailableException, IllegalArgumentException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new DataNotAvailableException(0);
		}

		if (privateCatalogDataType < DiskEvent.XTV_PRIVATE_CATALOG_BISS_CONFIG
				|| privateCatalogDataType > DiskEvent.XTV_PRIVATE_CATALOG_EPG_INFO_BIT) {
			throw new IllegalArgumentException(
					"Invalid... privateCatalogDataType");
		} else {
			final byte[] private_data = natGetEventPrivateData(this.evtLoc,
					privateCatalogDataType);

			if ((private_data != null) && (private_data.length > 0)) {
				return private_data;
			} else {
				throw new DataNotAvailableException(0, "Info not available");
			}
		}
	}

	public boolean isCACompatible() {
		//[FEATURE_XTV_TWO_STEP_INIT_START]//
		if (featureEnabled) {
			return this.isCACompatible;
		} else
		//[FEATURE_XTV_TWO_STEP_INIT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XTV_TWO_STEP_INIT);
		}
	}

	public long getFinalExpirationDate() {
		return this.finalExpirationDate;
	}

	public long getExpirationDate() {
		return this.expirationDate;
	}

	public int getBookingTimeOffset() {
		return this.evtUTCOffset;
	}

	public int getPrice() {
		return this.price;
	}

	public String getThumbnailURL() {
		return this.thumbnailURL;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.si.event.Event#getStarRating()
	 */
	public int getStarRating() {
		return this.starRating;
	}

	public int getYearOfRelease() {
		return this.yearOfRelease;
	}

	public int getSource() {
		return this.contentSourcetype;
	}

	public int getOrigin() {
		return this.evtLoc.getOrigin();
	}

//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]// || //[FEATURE_MR_DVR_SERVER_START]//
	public boolean isPlayingRemotely()
	{
		return (natIsPlayingRemotely(this.evtLoc));
	}
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]// || //[FEATURE_MR_DVR_SERVER_END]//

        /*This will return INTERAL_DISK if appEngine call fails*/
	public int getEventStorageLocation() {
		return natGetXTVEventStorageLocation(this.evtLoc);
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

	public long getExhibitionTime() {
		return this.exhibitionTime;
	}

	/* Currently parent locator support is there for only for IPEvent and DiskEvent*/
	public Locator getParentLocator(){
		return this.parentLoc;
	}

	public int getEventClientBits() throws DataNotAvailableException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new DataNotAvailableException(0);
		}
		final int clientBitMask = natGetClientBits(this.evtLoc);
		if (clientBitMask == JNI.ERROR) {
			throw new DataNotAvailableException(0);
		}
		return clientBitMask;
	}

	public void updateEventClientBits(final int clientBitMask, final boolean set)
			throws DiskException {
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new DiskException(DiskException.SET_FAILED);
		}
		natUpdateClientBits(this.evtLoc, clientBitMask, set);
	}

	public boolean isTempEvent() {
		boolean isTempBooked = false;
		/*
		 * The below API should be called only for the Local origin events,
		 * because if the request for playback is for a Home Network disk event,
		 * this API will fail as the content for the event will be available on
		 * a remote disk
		 */
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			isTempBooked = natIsTempEvent(this.evtLoc);
		}
		return isTempBooked;
	}

	/* Returns the auxiliary (HEP) data for the event. */
	public PurchaseAuxiliaryData getPurchaseAuxiliaryInfo()
			throws BookingException {
		int ret = JNI.ERROR;

		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.GET_FAILED);
		}
		PurchaseAuxiliaryDataImpl ppvAuxData = null;
		ppvAuxData = new PurchaseAuxiliaryDataImpl();

		ret = natGetPurchaseAuxData(this.evtLoc, ppvAuxData);
		if (ret != JNI.OK) {
			throw new BookingException(BookingException.GET_FAILED);
		}

		return ppvAuxData;
	}

	/* Stores the auxiliary data associatde with HEP */
	public void setPurchaseAuxiliaryInfo(PurchaseAuxiliaryData ppvAuxData)
			throws BookingException {
		int ret = JNI.ERROR;

		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new BookingException(BookingException.SET_FAILED);
		}
		if (ppvAuxData == null) {
			throw new BookingException(BookingException.SET_FAILED,
					"Not a HEP Booking");
		}

		PurchaseAuxiliaryDataImpl ppvData = (PurchaseAuxiliaryDataImpl) ppvAuxData;
		ret = natSetPurchaseAuxData(this.evtLoc, ppvData);
		if (ret != JNI.OK) {
			throw new BookingException(BookingException.SET_FAILED);
		}
	}
	
	public int getOfferType() {
		return this.offerType;
	}

	public boolean getESTXpushFlag() {
		boolean isESTEvent = false;
		if (this.evtLoc.getOrigin() == ContentOriginType.LOCAL) {
			isESTEvent = natGetESTEventFlag(this.evtLoc);
		}
		return isESTEvent;
	}

	public void setESTXPushFlag(boolean estEvent) throws DiskException {
		int ret = JNI.ERROR;

		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new DiskException(DiskException.SET_FAILED);
		}

		ret = natSetESTEventFlag(this.evtLoc,estEvent);
		if (ret == JNI.ERROR) {
			throw new DiskException(DiskException.SET_FAILED);
		}
	}

	public void setOfferID(long offerID) throws DiskException {
		int ret = JNI.ERROR;

		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new DiskException(DiskException.SET_FAILED);
		}
		if (offerID == 0) {
			throw new IllegalArgumentException("Invalid Event Name Passed");
		}

		ret = natSetOfferID(this.evtLoc, offerID);
		if (ret == JNI.ERROR) {
			throw new DiskException(DiskException.SET_FAILED);
		}
	}

	public long getOfferID() {
		long offerId = 0;
		if (this.evtLoc.getOrigin() == ContentOriginType.LOCAL) {
			offerId = natGetOfferID(this.evtLoc);
		}
		return offerId;
	}

	public void setFecm(byte[] fecm) throws DiskException {
		int ret = JNI.ERROR;
	
		if (ContentOriginType.LOCAL != this.evtLoc.getOrigin()) {
			throw new DiskException(DiskException.SET_FAILED);
		}
		if (fecm == null) {
			throw new IllegalArgumentException("Invalid Event Name Passed");
		}
	
		ret = natSetFECM(this.evtLoc, fecm);
		if (ret == JNI.ERROR) {
			throw new DiskException(DiskException.SET_FAILED);
		}
	}
	

//[FEATURE_SYNC_AND_GO_START]//
	public SideloadInfo[] getSideloadInfo() throws BookingException {
		SideloadInfoImpl[] sideloadInfoArray = null;

		final int noOfLocators = natGetNoOfTranscodeEventLocators(this.evtLoc);

		if (this.evtLoc.getOrigin() != ContentOriginType.LOCAL) {
			throw new BookingException(BookingException.GET_FAILED);
		}

		if (noOfLocators < 1) {
			throw new BookingException(BookingException.LIST_EMPTY);
		}

		sideloadInfoArray = new SideloadInfoImpl[noOfLocators];

		for (int loopIndex = 0; loopIndex < noOfLocators; loopIndex++) {
			sideloadInfoArray[loopIndex] = new SideloadInfoImpl();
		}

		if (JNI.OK != natGetSideloadInfoList(this.evtLoc, sideloadInfoArray)) {
			throw new BookingException(BookingException.GET_FAILED);
		}
		return sideloadInfoArray;
	}
//[FEATURE_SYNC_AND_GO_END]//

	public void setOffsetInfo(ContentOffsetInfo[] offsetInfo) throws BookingException {

		if((null == offsetInfo) || (0 == offsetInfo.length)){
			throw new IllegalArgumentException();
		}

		for(int count = 0; count < offsetInfo.length; count++) {
			if(null == offsetInfo[count]) {
				throw new IllegalArgumentException();
			}
		}

		natSetOffsetInfo(this.evtLoc, offsetInfo);
	}

	public ContentOffsetInfo[] getOffsetInfo() throws BookingException {
		ContentOffsetInfo[] contentOffsetList = null;

		final int noOfOffsets = natGetNumOfOffsetInfoList(this.evtLoc);

		if(0 >= noOfOffsets) {
			throw new BookingException(BookingException.LIST_EMPTY);
		}

		contentOffsetList = ContentOffsetInfo.getContentOffsetInfo(noOfOffsets);

		if (JNI.OK != natGetOffsetInfo(this.evtLoc, contentOffsetList)) {
			throw new BookingException(BookingException.GET_FAILED);
		}

		return contentOffsetList;
	}

	public boolean getEventArchiveStatus() throws BookingException {
		boolean isArchived = false;

		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			if (JNI.TRUE == getDiskInfo(DISK_RECORD_INFO_ARCHIVED)) {
				isArchived = true;
			}
		}
		return isArchived;
	}

	public void setEventArchiveStatus(final boolean archiveState) {
		if (ContentOriginType.LOCAL == this.evtLoc.getOrigin()) {
			natSetXTVEventDiskInfo(this.evtLoc,archiveState ? 1 : 0,
					DISK_RECORD_INFO_ARCHIVED);
		}
	}

	//Native Functions
	private static native byte[] natGetEventPrivateData(
			XTVEventLocatorImpl locator, int privateCatalogDataType);

	private static native int natGetXTVEventNameLang(
			XTVEventLocatorImpl locator, boolean parsingRequuired,
			DVBString Dvbstr);

	private static native String natGetXTVEventName(XTVEventLocatorImpl locator);

	private static native String natGetXTVEventDescription(
			XTVEventLocatorImpl locator);

	private static native String natGetXTVEventLongDescription(
			XTVEventLocatorImpl locator);

	private static native int natGetXTVEventStatusInfo(
			XTVEventLocatorImpl locator, int eventStatusInfoType);

	private static native int natGetXTVEventDiskInfo(
			XTVEventLocatorImpl locator, int diskEventInfoType);

	private static native int natSetXTVEventDiskInfo(
			XTVEventLocatorImpl locator, int value, int diskEventInfoType);

	private static native void natSetXTVEventCopyPoperty(
			XTVEventLocatorImpl locator, boolean copyToVcr);

	private static native int natSetXTVEventBookingType(
			XTVEventLocatorImpl locator, int bookingType);

	private static native int natGetXTVEventRecordTimeInfo(
			XTVEventLocatorImpl locator, int eventRecordTimeInfoType);

	private static native int natGetDiskEventContentStatus(
			XTVEventLocatorImpl locator);

	private static native byte[] natQueryFECM(XTVEventLocatorImpl xtvLocator);

	//[FEATURE_EXT_EVENT_INFO_START]//
	private static native byte[] natGetXTVExtendedEventDescription(
			XTVEventLocatorImpl xtvEventLocator);

	private static native byte[] natGetXTVExtendedEventDescriptionCharset(
			XTVEventLocatorImpl xtvEventLocator, Integer charSet);

	//[FEATURE_EXT_EVENT_INFO_END]//

	private static native int natPopulateXTVEventDescription(
			XTVEventLocatorImpl xtvEventLocator, DVBStringImpl description);

	/**
	 * Native method to modify the event name
	 *
	 * @param xtvEventLocator
	 *
	 * @param eventName
	 *
	 * @return JNI.OK if successfull, JNI.ERROR otherwise
	 */
	private static native int natSetEventName(
			XTVEventLocatorImpl xtvEventLocator, String eventName);

//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]// || //[FEATURE_MR_DVR_SERVER_START]//
	private static native boolean natIsPlayingRemotely(XTVEventLocatorImpl locator);
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]// || //[FEATURE_MR_DVR_SERVER_END]//
	private static native int natGetXTVEventStorageLocation(
			XTVEventLocatorImpl xtvEventLocator);

	private static native boolean natIsContentAvailable(
			XTVEventLocatorImpl locator);

	private static native int natGetParsedXTVEventName(DVBString Dvbstr,
			DVBString parsedDvbStr);

	private static native int natGetClientBits(
			XTVEventLocatorImpl xtvEventLocator);

	private static native void natUpdateClientBits(
			XTVEventLocatorImpl xtvEventLocator, int bitMask, boolean set);

	private static native boolean natIsTempEvent(
			XTVEventLocatorImpl xtvEventLocator);

	private static native int natGetPurchaseAuxData(
			XTVEventLocatorImpl xtvEventLocator,
			PurchaseAuxiliaryDataImpl ppvAuxData);

	private static native int natSetPurchaseAuxData(
			XTVEventLocatorImpl xtvEventLocator,
			PurchaseAuxiliaryDataImpl ppvAuxData);


	private static native boolean natGetESTEventFlag(
			XTVEventLocatorImpl xtvEventLocator);
	
	private static native int natSetESTEventFlag(
			XTVEventLocatorImpl xtvEventLocator,boolean estEvent);
	
	private static native int natSetOfferID(
			XTVEventLocatorImpl xtvEventLocator,long offerID);

	private static native long natGetOfferID(
			XTVEventLocatorImpl xtvEventLocator);
	
	private static native int natSetFECM(
			XTVEventLocatorImpl xtvEventLocator,byte[] fecm);


//[FEATURE_SYNC_AND_GO_START]//
	private static native int natGetNoOfTranscodeEventLocators(
			XTVEventLocatorImpl xtvEventLocator);

	private static native int natGetSideloadInfoList(
			XTVEventLocatorImpl xtvEventLocator,
			SideloadInfoImpl[] sideloadInfoList);
//[FEATURE_SYNC_AND_GO_END]//

	private static native int natGetNumOfOffsetInfoList(
			XTVEventLocatorImpl xtvEventLocator);

	private static native int natSetOffsetInfo(
			XTVEventLocatorImpl xtvEventLocator,
			ContentOffsetInfo[] offsetInfo);

	private static native int natGetOffsetInfo(
			XTVEventLocatorImpl xtvEventLocator,
			ContentOffsetInfo[] offsetInfoList);
}

