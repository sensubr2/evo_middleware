package com.nds.core.epg.xtvsi;

import com.nds.core.epg.appbase.DVBStringImpl;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.DiskStoreType;
import com.nds.epg.xtvsi.XTVCollectionInfo;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.BookingOptions;

public class XTVCollectionInfoImpl implements XTVCollectionInfo {

	private ServiceLocator serviceLocator;
	
	private DVBStringImpl collectionNameDvbStr;
		
	private long expirationDate;

	private long startExtension;

	private long endExtension;

	private int recordStartTime;

	private int recordDuration;

	private int signupId;

	private int seriesId;

	private int maxRecordedSeriesEvents;

	private int diskStoringType;

	private int collectionType;

	private int numOfRecordedEvents;

	private int maxParentalRating;
	
	private int collectionQueryType;

	private boolean areSecondaryPropertiesLoaded;

	private boolean isAnyBookingPropertyUpdated;

	public XTVCollectionInfoImpl() {
		signupId = 0;
		serviceLocator = new DVBServiceLocatorImpl();
		maxRecordedSeriesEvents = 0;
		expirationDate = 0;
		startExtension = 0;
		endExtension = 0;
		diskStoringType = DiskStoreType.NON_RESIDENT;
		this.collectionType = XTVCollectionInfo.COLLECTION_TYPE_UNKNOWN;
		numOfRecordedEvents = 0;
		maxParentalRating = 0;
		seriesId = 0;
		recordStartTime = 0;
		recordDuration = 0;
		areSecondaryPropertiesLoaded = false;
		isAnyBookingPropertyUpdated = false;
		collectionNameDvbStr = new DVBStringImpl();
		collectionQueryType = XTVCollectionInfo.COLLECTION_QUERY_TYPE_SIGNUP;
	}

	public XTVCollectionInfoImpl(final int collectionType) {
		signupId = 0;
		serviceLocator = new DVBServiceLocatorImpl();
		maxRecordedSeriesEvents = 0;
		expirationDate = 0;
		startExtension = 0;
		endExtension = 0;
		diskStoringType = DiskStoreType.NON_RESIDENT;
		this.collectionType = collectionType;
		numOfRecordedEvents = 0;
		maxParentalRating = 0;
		seriesId = 0;
		recordStartTime = 0;
		recordDuration = 0;
		areSecondaryPropertiesLoaded = false;
		isAnyBookingPropertyUpdated = false;
		collectionNameDvbStr = new DVBStringImpl();
		collectionQueryType = XTVCollectionInfo.COLLECTION_QUERY_TYPE_SIGNUP;
	}

	public void setMaxRecordedEvents(final int maxRecordedSeriesEvents)
			throws BookingException {
		if (natSetMaxRecordedSeriesEvents(signupId, collectionType,
				maxRecordedSeriesEvents) == JNI.ERROR) {
			throw new BookingException(
					BookingException.UNABLE_TO_SET_COLLECTION_PROPERTY);
		}
		this.maxRecordedSeriesEvents = maxRecordedSeriesEvents;
	}

	public int getMaxRecordedEvents() {
		return maxRecordedSeriesEvents;
	}

	public int getDiskStoringType() {
		return this.diskStoringType;
	}

	public int getNumOfRecordedEvents() {
		int numOfRecordedEvents = -1;

		if (this.collectionType == XTVCollectionInfo.COLLECTION_TYPE_XPUSH) {
			numOfRecordedEvents = this.numOfRecordedEvents;
		}

		return numOfRecordedEvents;
	}

	public int getMaxParentalRating() {
		int maxParentalRating = -1;

		if (this.collectionType == XTVCollectionInfo.COLLECTION_TYPE_XPUSH) {
			maxParentalRating = this.maxParentalRating;
		}

		return maxParentalRating;
	}

	public void setDiskStoringType(final int diskStoreType) throws BookingException {
		if (this.collectionType == XTVCollectionInfo.COLLECTION_TYPE_XPUSH) {
			throw new BookingException(BookingException.UNSUPPORTED_OPERATION);
		}
		if (natSetPinProtectionEnable(signupId, diskStoreType) == JNI.ERROR) {
			throw new BookingException(
					BookingException.UNABLE_TO_SET_COLLECTION_PROPERTY);
		}
		this.diskStoringType = diskStoreType;
	}

	public long getExpirationDate() {
		return expirationDate;
	}

	public void setStartExtension(final long time) throws BookingException {
		if (this.collectionType == XTVCollectionInfo.COLLECTION_TYPE_XPUSH) {
			throw new BookingException(BookingException.UNSUPPORTED_OPERATION);
		}

		if (natSetStartExtension(signupId, time) == JNI.ERROR) {
			throw new BookingException(
					BookingException.UNABLE_TO_SET_COLLECTION_PROPERTY);
		}
		this.startExtension = time;
	}

	public long getStartExtension() {
		return startExtension;
	}

	public void setEndExtension(final long time) throws BookingException {
		if (this.collectionType == XTVCollectionInfo.COLLECTION_TYPE_XPUSH) {
			throw new BookingException(BookingException.UNSUPPORTED_OPERATION);
		}

		if (natSetEndExtension(signupId, time) == JNI.ERROR) {
			throw new BookingException(
					BookingException.UNABLE_TO_SET_COLLECTION_PROPERTY);
		}
		this.endExtension = time;
	}

	public long getEndExtension() {
		return endExtension;
	}

	public EventList getXTVEventList(final EventFilter eventFilter, final int sortType)
			throws InvalidParameterException, BookingException {
		((XTVEventFilterImpl) eventFilter).setSignUpId(signupId);
		if (this.collectionQueryType == XTVCollectionInfo.COLLECTION_QUERY_TYPE_SERIES_NAME){
			((XTVEventFilterImpl) eventFilter).setCollectionName(collectionNameDvbStr);
		}

		return new XTVEventListImpl(eventFilter, sortType);
	}

	public String getCollectionTitle() throws BookingException {
		
		if (this.getCollectionQueryType() == XTVCollectionInfo.COLLECTION_QUERY_TYPE_SERIES_NAME){
			return this.collectionNameDvbStr.getString();
		}else {
			final String title = natGetSeriesTitle(signupId, collectionType);
			if (title == null) {
				throw new BookingException(
						BookingException.UNABLE_TO_GET_COLLECTION_PROPERTY);
			}
			return title;
		}
		
	}

	public DVBString getCollectionTitleWithDVBEncoding() {
		final DVBStringImpl title = new DVBStringImpl();
		natGetSeriesTitleLang(signupId, collectionType, title);
		return title;

	}

	public boolean isGroupNameSignalingUsed() {
		boolean isUsed = false;
		if (this.collectionType == XTVCollectionInfo.COLLECTION_TYPE_SERIES
				|| this.collectionType == XTVCollectionInfo.COLLECTION_TYPE_XPUSH) {
			isUsed = natIsGroupNameSignalingUsed(signupId, collectionType);
		}

		return isUsed;
	}



	public void setCollectionTitle(final String collectionTitle)
			throws BookingException {
		if (collectionTitle == null) {
			throw new BookingException(BookingException.INVALID_PARAMETER);
		}
		if (natSetSeriesTitle(signupId, collectionType, collectionTitle) == JNI.ERROR) {
			throw new BookingException(
					BookingException.UNABLE_TO_SET_COLLECTION_PROPERTY);
		}
	}

	public void delete(final int deleteType) throws BookingException {
		if (this.collectionType == XTVCollectionInfo.COLLECTION_TYPE_XPUSH) {
			throw new BookingException(BookingException.UNSUPPORTED_OPERATION);
		}
		if (natDeleteSeries(signupId, deleteType) == JNI.ERROR) {
			throw new BookingException(
					BookingException.UNABLE_TO_DELETE_COLLECTION);
		}
	}

	public void delete(final EventLocator xtvEventLocator) throws BookingException {
		if (this.collectionType == XTVCollectionInfo.COLLECTION_TYPE_XPUSH) {
			throw new BookingException(BookingException.UNSUPPORTED_OPERATION);
		}
		try {
			XTVManager.getInstance().cancelXTVEvent(xtvEventLocator,
					CancelOption.DELETE);
		} catch (InvalidParameterException e) {
			throw new BookingException(BookingException.INVALID_PARAMETER);
		} catch (BookingException e) {
			throw new BookingException(BookingException.CANCEL_FAILED);
		}
	}

	public int getCollectionType() throws BookingException {

		if (this.collectionType == XTVCollectionInfo.COLLECTION_TYPE_UNKNOWN) {
			throw new BookingException(BookingException.GET_FAILED);
		}
		return this.collectionType;
	}

	public int getManualRecordFrequency() throws BookingException {

		int manualRecordFrequency = 0;
		if (this.collectionType != COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE) {
			throw new BookingException(BookingException.UNSUPPORTED_OPERATION);
		}
		manualRecordFrequency = natGetXTVManualRecordFrequency(signupId);
		if (JNI.ERROR == manualRecordFrequency) {
			throw new BookingException(BookingException.GET_FAILED);
		}
		return manualRecordFrequency;
	}

	public Locator getServiceLocator() throws BookingException {
		int jRet = JNI.ERROR;
		if ((this.collectionType != COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE) && 
			(this.collectionType != COLLECTION_TYPE_PRIME_TIME)) {
			throw new BookingException(BookingException.UNSUPPORTED_OPERATION);
		}

		if (areSecondaryPropertiesLoaded == false) {

			/* ToDo: This is implemented this way not to disturb exisitng code for COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE.
					This temporary code would be removed and generic implementation would be provided for both collection types*/
			if (this.collectionType == COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE) {
				jRet = natGetXTVManualRecordServiceLocator(this.signupId, this.serviceLocator);
				
				if (JNI.ERROR == jRet) {
					throw new BookingException(BookingException.GET_FAILED);
				} else {
					areSecondaryPropertiesLoaded = true;
				}
			} else if (this.collectionType == COLLECTION_TYPE_PRIME_TIME) {
				loadSecondaryProperties();
			}
		}
		return this.serviceLocator;
	}

	public int getRecordStartTime() throws BookingException {
		if ((this.collectionType != XTVCollectionInfo.COLLECTION_TYPE_PRIME_TIME) &&
			(this.collectionType != XTVCollectionInfo.COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE)) {
			throw new BookingException(BookingException.UNSUPPORTED_OPERATION);
		}

		loadSecondaryProperties();
		return recordStartTime;
	}

	public void setRecordStartTime(final int startTime) {
		/* This is supported only for COLLECTION_TYPE_PRIME_TIME*/
		if (this.collectionType != XTVCollectionInfo.COLLECTION_TYPE_PRIME_TIME) {
			throw new UnsupportedOperationException();
		}

		if (startTime < 0) {
			throw new IllegalArgumentException();
		}

		/* 	Ensure to load all secondary properties before updating any value, to avoid property corruption.
			Collection would be rebooked with all the properties of this object, when rebook() is called. */
		try {
			loadSecondaryProperties();
		} catch (BookingException be) {
			// Do nothing.
		}

		if (this.recordStartTime != startTime) {
			this.recordStartTime = startTime;
			isAnyBookingPropertyUpdated = true;
		}
	}

	public int getRecordDuration() throws BookingException {
		if ((this.collectionType != XTVCollectionInfo.COLLECTION_TYPE_PRIME_TIME) &&
			(this.collectionType != XTVCollectionInfo.COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE)) {
			throw new BookingException(BookingException.UNSUPPORTED_OPERATION);
		}
		
		loadSecondaryProperties();
		return recordDuration;
	}

	public void setRecordDuration(final int duration) {
		/* This is supported only for COLLECTION_TYPE_PRIME_TIME*/
		if (this.collectionType != XTVCollectionInfo.COLLECTION_TYPE_PRIME_TIME) {
			throw new UnsupportedOperationException();
		}

		/* ToDo: Read project config for maximum allowed duration. */
		if ((duration <= 0) || (duration > BookingOptions.MAX_PRIMETIME_DURATION)) {
			throw new IllegalArgumentException();
		}

		/* 	Ensure to load all secondary properties before updating any value, to avoid property corruption.
			Collection would be rebooked with all the properties of this object, when rebook() is called. */
		try {
			loadSecondaryProperties();
		} catch (BookingException be) {
			// Do nothing.
		}

		if (this.recordDuration != duration) {
			this.recordDuration = duration;
			isAnyBookingPropertyUpdated = true;
		}
	}

	public void rebook() throws BookingException {
		/* This is supported only for COLLECTION_TYPE_PRIME_TIME*/
		if (this.collectionType != XTVCollectionInfo.COLLECTION_TYPE_PRIME_TIME) {
			throw new UnsupportedOperationException();
		}

		if (isAnyBookingPropertyUpdated == true) {
			if (natRebookCollection() == JNI.ERROR) {
				throw new BookingException(
						BookingException.BOOKING_FAILED);
			}
			/* On successful rebooking, reset update flag for booking properties. */
			isAnyBookingPropertyUpdated = false;
		}
	}

	public boolean equals(final XTVCollectionInfo collectionInfo)
			throws IllegalArgumentException {
		if (collectionInfo == null)
			throw new IllegalArgumentException(
					"Invalid XTVCollectionInfo object");
		return (this.signupId == ((XTVCollectionInfoImpl) collectionInfo).signupId) ? true
				: false;
	}
	
	public int getCollectionQueryType() {
		return this.collectionQueryType;
	}

	/* This method is needed only for COLLECTION_TYPE_PRIME_TIME or COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE.*/
	private void loadSecondaryProperties() throws BookingException {
		if (this.areSecondaryPropertiesLoaded == false) {
			if(JNI.ERROR == natLoadSecondaryPropertiesOfCollection()) {
				throw new BookingException(BookingException.GET_FAILED);
			} else {
				this.areSecondaryPropertiesLoaded = true;
			}
		}
	}
	/************************ Native Decleration ************************************/

	/**
	 * Native method to get the series title
	 *
	 * @param signupId
	 *            - to Identify the Collection
	 * @return Series title as string
	 */
	private static native String natGetSeriesTitle(int signupId,
			int collectionType);

	/**
	 * Native method to get the series title and language
	 *
	 * @param signupId
	 *            - to Identify the Collection
	 * @return Series title as DVB string
	 */
	private static native int natGetSeriesTitleLang(int signupId,
			int collectionType, DVBStringImpl Dvbstr);

	/**
	 * Native method to set the series title
	 *
	 * @param signupId
	 *            - to Identify the Collection
	 * @return JNI.OK if successfull, JNI.ERROR otherwise
	 */
	private static native int natSetSeriesTitle(int signupId,
			int collectionType, String collectionTitle);

	/**
	 * Native method to Delete the entire series
	 *
	 * @param signupId
	 *            - to Identify the Collection
	 * @param deleteType
	 *            - Depending upon this parameter, the delete action will be
	 *            made
	 * @return JNI.OK if successfull, JNI.ERROR otherwise
	 */
	private static native int natDeleteSeries(int signupId, int deleteType);

	/**
	 * Native method to sets the maximum number of events to be booked.
	 *
	 * @param signupId
	 *            - to Identify the Collection
	 * @param maxRecordedSeriesEvents
	 *            max number of events
	 * @return JNI.OK if successfull, JNI.ERROR otherwise
	 */
	private static native int natSetMaxRecordedSeriesEvents(int signupId,
			int collectionType, int maxRecordedSeriesEvents);

	/**
	 * Native method to sets the disk storing type.
	 *
	 * @param signupId
	 *            - to Identify the Collection
	 * @param enable
	 *            true to set the disk storing type to RESIDENT, NON_RESIDENT
	 *            otherwise.
	 * @return JNI.OK if successfull, JNI.ERROR otherwise
	 */
	private static native int natSetPinProtectionEnable(int signupId, int enable);

	/**
	 * Native method to sets the start extension.
	 *
	 * @param signupId
	 *            - to Identify the Collection
	 * @param time
	 *            Start guard time in millisecond
	 * @return JNI.OK if successfull, JNI.ERROR otherwise
	 */
	private static native int natSetStartExtension(int signupId, long time);

	/**
	 * Native method to sets the end extension.
	 *
	 * @param signupId
	 *            - to Identify the Collection
	 * @param time
	 *            End guard time in millisecond
	 * @return JNI.OK if successfull, JNI.ERROR otherwise
	 */
	private static native int natSetEndExtension(int signupId, long time);

	/**
	 * Native Method to get the Manual Record frequency
	 *
	 * @param signupId
	 *            - To identify the collection
	 * @returns- value of manual Record frequency
	 */
	private static native int natGetXTVManualRecordFrequency(int signupId);

	private static native int natGetXTVManualRecordServiceLocator(int signupId,
			ServiceLocator serviceLocator);

	private native int natLoadSecondaryPropertiesOfCollection();

	private native int natRebookCollection();

	private static native boolean natIsGroupNameSignalingUsed(int signupId,
				int collectionType);
}
