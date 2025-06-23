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
 *  File Name           :  DVBEventImpl.java               						*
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
 *  $Revision:   1.9  $$Author:   dipankard  $$Date:   Jun 04 2007 23:11:48  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.si.event;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.content.ContentSourceType;
import com.nds.core.epg.appbase.DVBStringImpl;
//[FEATURE_AZ_SEARCH_START]//
import com.nds.core.epg.search.AZEventListImpl;
//[FEATURE_AZ_SEARCH_END]//
import com.nds.core.epg.si.RestartInfoImpl;
import com.nds.core.epg.si.service.DVBServiceImpl;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.RestartInfo;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventRepeatInfoList;
import com.nds.epg.si.event.DVBNvodTsEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.EventNotFoundException;
import com.nds.epg.si.event.InvalidEventException;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceNotFoundException;
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
import com.nds.core.epg.appbase.ContentUtilImpl;
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//

/**
 * <p>
 * <code>DVBEventImpl</code> is an implementation class.
 * </p>
 *
 * <p>
 * <code>DVBEventImpl</code>Implements the <code>DVBEvent</code>interface .
 * </p>
 */
public class DVBEventImpl implements DVBEvent {

    /**
    * DVB Service.
    */
	private DVBServiceImpl dvbSvc;
	/**
	 * DVB Event locator.
	 */
	private DVBEventLocatorImpl evtLoc;

	/**
	 * DVB Event category.
	 */
	private DVBEventCategoryImpl evtCategory;

	/**
	 * DVB event name, cache
	 */
	private String evtName;

	/**
	 * DVB event description, cache
	 */
	private String evtDesc;

	/*
	 * Thumbnail URL associated with the event
	 */
	private String thumbnailURL;

	/**
	 * DVB event epg info bits, cache
	 */
	private byte[] epgInfoBits;

	/**
	 * Exhibition time.
	 */
	private long exhibitionTime;
	
	/**
	 * DVB Event Rating.
	 */
	private int evtRating;

	/**
	 * DVB Event Content.
	 */
	private int evtContent;

	/**
	 * DVB Event start time in Seconds.
	 */
	private int evtStratTime;

	/**
	 * DVB Event duration in seconds.
	 */
	private int evtDuration;

	/**
	 * DVB Event type.
	 */
	private int evtType;

	/**
	 * DVB Event hidden flag.
	 */
	private int evtHiddenFlag;

	/**
	 * DVB Event restart flag.
	 */
	private int evtRestartFlag;

	/**
	 * DVB Event catchup flag.
	 */
	private int evtCatchupFlag;

	/**
	 * DVB Event hidden flag.
	 */
	private int evtBlockedFlag;

	/**
	 * DVB Event PPV flag.
	 */
	private int evtPPVFlag;

	/**
	 * FECM for this event is avaliable.
	 */
	private int evtFECMFlag;

	/**
	 * DVB Event Multi language flag.
	 */
	private int evtMultiLangFlag;

	/**
	 * AZ Event Type, could be either EVENT_TYPE_NORMAL,
	 * EVENT_TYPE_MAIN_COLLAPSED or EVENT_TYPE_COLLAPSED
	 */
	private int evtAzEventType;

	/**
	 * This field will indicate whether this event is series event or not.
	 * Values can only be JNI.TURE or JNI.FALSE
	 */
	private int isSeriesEvent;

	/**
	 * DVB Event User Nibble
	 */
	private int evtUserNibble;

	/*
	 * Series Id, is the event is part of a series.
	 */
	private int seriesId;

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

	/**
	 * Indicates Event CMDC Program ID.
	 */
	private int programIdLinkedToDVBEvent;

	
	public static final boolean featureEnabled = true;

	private static final int DATA_NOT_UPDATED = 0xFFFFFFFF;
	
	private static final int SERVICE_UNAVAILABLE = 0;

	/**
	 * Defualt private consructor to avoid the the illegal DVB Event Creation.
	 *
	 */
	public DVBEventImpl() {
		this.evtLoc = new DVBEventLocatorImpl();
		this.evtAzEventType = JNI.ERROR;
		this.isSeriesEvent = JNI.FALSE;
		this.evtAzEventType = JNI.ERROR;
		this.evtAzEventType = JNI.ERROR;
		this.evtName = null;
		this.dvbSvc = null;
		this.evtCategory = new DVBEventCategoryImpl(0, 0);
		this.exhibitionTime = 0;
		this.seriesId = 0;
		this.price = 0;
		this.thumbnailURL = null;
		this.contentSourcetype = ContentSourceType.TYPE_BROADCAST;
		this.starRating = 0;
		this.yearOfRelease = 0;
		this.evtCatchupFlag = DATA_NOT_UPDATED;
		this.evtRestartFlag = DATA_NOT_UPDATED;
		this.programIdLinkedToDVBEvent = 0;
		natSetDVBEventNativeFinalizer(this.evtLoc.getEventId());
	}

	/**
	 * Create the DVB Event using the locator
	 *
	 * @param loc
	 * @throws InvalidLocatorException
	 */
	public DVBEventImpl(final EventLocator loc) throws InvalidLocatorException,
			EventNotFoundException {
		this.evtLoc = new DVBEventLocatorImpl(loc);
		this.evtCategory = new DVBEventCategoryImpl(0, 0);
		this.evtAzEventType = JNI.ERROR;
		this.isSeriesEvent = JNI.FALSE;
		this.evtName = null;
		this.dvbSvc = null;
		this.exhibitionTime = 0;
		this.seriesId = 0;
		this.price = 0;
		this.thumbnailURL = null;
		this.contentSourcetype = ContentSourceType.TYPE_BROADCAST;
		this.starRating = 0;
		this.yearOfRelease = 0;
		this.evtCatchupFlag = DATA_NOT_UPDATED;
		this.evtRestartFlag = DATA_NOT_UPDATED;
		this.programIdLinkedToDVBEvent = 0;
		natIntializeDVBEvent(this);
		natSetDVBEventNativeFinalizer(this.evtLoc.getEventId());
	}

	/**
	 * Create the DVB Event  using the locator and DVB Service
	 *
	 * @param loc
	 * @throws InvalidLocatorException
	 */
	public DVBEventImpl(final EventLocator loc ,final DVBServiceImpl service) throws InvalidLocatorException,
			EventNotFoundException {
		this.evtLoc = new DVBEventLocatorImpl(loc);
		this.evtCategory = new DVBEventCategoryImpl(0, 0);
		this.evtAzEventType = JNI.ERROR;
		this.isSeriesEvent = JNI.FALSE;
		this.evtName = null;
		this.dvbSvc = service;
		this.exhibitionTime = 0;
		this.seriesId = 0;
		this.price = 0;
		this.thumbnailURL = null;
		this.contentSourcetype = ContentSourceType.TYPE_BROADCAST;
		this.starRating = 0;
		this.yearOfRelease = 0;
		this.evtCatchupFlag = DATA_NOT_UPDATED;
		this.evtRestartFlag = DATA_NOT_UPDATED;
		this.programIdLinkedToDVBEvent = 0;
		natIntializeDVBEvent(this);
		natSetDVBEventNativeFinalizer(this.evtLoc.getEventId());
	}
	/**
	 * @see Event for more information
	 */
	public boolean isSeriesEvent() {
		return (this.isSeriesEvent == JNI.TRUE);
	}

	/**
	 *
	 */
	public int getEventType() {
		return this.evtType;
	}

	public EventLocator getEventLocator() {
		return this.evtLoc;
	}

	public Locator getLinkedEventLocator() throws DataNotAvailableException {
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
		if (featureEnabled) {
			if (isCatchUpAvailable()) {
				final String linkedContentIdentifier = natGetLinkedContentIdentifier(this.evtLoc);

				if (linkedContentIdentifier != null) {
					return ContentUtilImpl.getLocator(linkedContentIdentifier);
				} else {
					throw new DataNotAvailableException(0,
							"Linked Info not available");
				}
			} else {
				throw new DataNotAvailableException(0, "Is not a catchup event");
			}
		} else
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_GLOBAL_SEARCH);
		}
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

		if ((requiredNibble < Event.FIRST_USER_NIBBLE) || (requiredNibble > Event.BOTH_USER_NIBBLES)) {
			throw new InvalidParameterException(0, "Invalid Parameter");
		}
		if (requiredNibble == FIRST_USER_NIBBLE) {
			ret = ((this.evtUserNibble & 0xF0)>>4);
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

	public int getEventDuration() {
		return this.evtDuration;
	}

	public String getEventName() {
		return (null != evtName) ? evtName : natGetDVBEventName(this.evtLoc);
	}

	public String getEventDescription() {
		return (null != this.evtDesc) ? this.evtDesc
				: natGetDVBEventDescription(this.evtLoc);
	}

	public String getEventLongDescription() {
		return (null != this.evtDesc) ? this.evtDesc
				: natGetDVBEventLongDescription(this.evtLoc);
	}

	public byte[] getEventExtendedInformation()
		throws DataNotAvailableException {
//[FEATURE_EXT_EVENT_INFO_START]//
	if(featureEnabled)
		{
			byte[] synopsis ;

			synopsis = natGetDVBExtendedEventDescription(this);
			if((synopsis!=null) && (synopsis.length > 0))
			{
				return synopsis;
			}
			else
			{
				throw new DataNotAvailableException(0,"Info not available");
			}

		}
	else
//[FEATURE_EXT_EVENT_INFO_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_EXT_EVENT_INFO);
		}
	}


	// Implementation of DVBEvent Interface.
	public Service getSerivce() {
		if (this.dvbSvc == null) {
			try {
				this.dvbSvc = new DVBServiceImpl(
						this.evtLoc.getServiceLocator());
			} catch (InvalidLocatorException le) {
				le.printStackTrace();
			} catch (ServiceNotFoundException e) {
				try {
					this.dvbSvc = new DVBServiceImpl(
							this.evtLoc.getServiceLocator(),
							SERVICE_UNAVAILABLE);
				} catch (InvalidLocatorException e1) {
					e1.printStackTrace();
				}
			}
		}
		return this.dvbSvc;
	}

/* ULive00682647 To Fill the Service Object In Event during Grid Windowing
        This method is not exposed To EPG */
	public void setService(final Service svc){
		this.dvbSvc = (DVBServiceImpl) svc;
	}
	public boolean isFECMAvailable() {
		return (this.evtFECMFlag != 0);
	}

	public boolean isPPVEvent() {
		return (this.evtPPVFlag != 0);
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

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.si.event.DVBEvent#isCatchUpAvailable()
	 */
	public boolean isCatchUpAvailable() {
		if (this.evtCatchupFlag == DATA_NOT_UPDATED) {
			this.evtCatchupFlag = natGetEventCatchUpProperty(this.evtLoc);
		}
		return this.evtCatchupFlag != 0;
	}

	public EventList getNvodTsEventList(final EventFilter nvodTsEvtFilter)
			throws InvalidEventException, InvalidEventFilterException {
//[FEATURE_NVOD_START]//
	  if(featureEnabled)
	  {
		DVBNvodTsEventList evtList = null;
		if (this.evtLoc.getType() != Locator.LOCATOR_TYPE_DVB_REF_EVENT) {
			throw new InvalidEventException(0,
					"Invalid Nvod Ref Locator Exception");
		}
		try {
			evtList = new DVBNvodTsEventListImpl(evtLoc, nvodTsEvtFilter);
		} catch (InvalidLocatorException e) {
			throw new InvalidEventException(0, "Invalid Locator Exception");
		} catch (EventNotFoundException e) {
			throw new InvalidEventException(0, "Invalid Locator Exception");
		}
		return evtList;
	  }else
//[FEATURE_NVOD_END]//
	   {
		throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_NVOD);
	   }
	}

	/**
	 * Gets the collapsed event list, if the AZEvent is a Main collapsed event
	 * (EVENT_TYPE_MAIN_COLLAPSED)
	 * 
	 * @return AZCollapsedEventList
	 */
	public EventList getCollapsedAZEventList() {
		//[FEATURE_AZ_SEARCH_START]//
		if (featureEnabled) {
			return new AZEventListImpl(evtLoc);
		} else
		//[FEATURE_AZ_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_AZ_SEARCH);
		}
	}

	/**
	 * Gets the type of AZEvent, normal, main collapsed or collapsed.
	 * 
	 * @see com.nds.epg.si.event.DVBEvent#getAZEventType()
	 */
	public int getAZEventType() {
		//[FEATURE_AZ_SEARCH_START]//
		if (featureEnabled) {
			return evtAzEventType;
		} else
		//[FEATURE_AZ_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_AZ_SEARCH);
		}
	}

	/**
	 * Sets the type of AZEvent. NOTE: This is an internal function and is used
	 * only while populating the DVBEvent Object, if the object is being created
	 * as a result of the AZ Event search.
	 * 
	 * @param azEventType
	 * @throws InvalidParameterException
	 */
	public void setAZEventType(final int azEventType)
			throws InvalidParameterException {
		//[FEATURE_AZ_SEARCH_START]//
		if (featureEnabled) {
			if ((azEventType < DVBEvent.AZ_EVENT_TYPE_NORMAL)
					|| (azEventType > DVBEvent.AZ_EVENT_TYPE_MAIN_COLLAPSED)) {
				throw new InvalidParameterException(0, "Invalid event Type");
			}
			this.evtAzEventType = azEventType;
		} else
		//[FEATURE_AZ_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_AZ_SEARCH);
		}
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
	public byte[] getEPGInfoBits(final int numBytes) throws InvalidParameterException {
		if ((numBytes < 0) || (numBytes > MAX_NUM_EPG_INFO_BYTES)) {
			throw new InvalidParameterException(0);
		}
		return (null != this.epgInfoBits) ? this.epgInfoBits : natGetEPGInfoBits(
				this.evtLoc, numBytes);
	}

	/**
	 * Gets the time at which current event will again be telecasted.
	 * 
	 * @see com.nds.epg.si.event.DVBEvent#getDVBEventRepeatInfo()
	 */
	public DVBEventRepeatInfoList getDVBEventRepeatInfoList()
			throws InvalidEventException {
		//[FEATURE_EVENT_REPEAT_INFO_START]//
		if (featureEnabled) {
			try {
				return new DVBEventRepeatInfoListImpl(this.evtLoc);
			} catch (InvalidLocatorException e) {
				throw new InvalidEventException(0, "Invalid Locator Exception");
			}
		} else
		//[FEATURE_EVENT_REPEAT_INFO_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_EVENT_REPEAT_INFO);
		}
	}

	public int getRecordControlInfo() throws DataNotAvailableException {
		int recordControl = 0;

		recordControl = natGetDVBEventRecordReplayControlInfo(this.evtLoc,
				DVBEvent.DESC_TYPE_RECORD_CONTROL);

		if (recordControl == JNI.ERROR) {
			throw new DataNotAvailableException(0,
					"Record-Replay Info is not avaialble for this event.");
		}
		return recordControl;
	}

	public int getReplayControlInfo() throws DataNotAvailableException {
		int replayControl = 0;

		replayControl = natGetDVBEventRecordReplayControlInfo(this.evtLoc,
				DVBEvent.DESC_TYPE_REPLAY_CONTROL);

		if (replayControl == JNI.ERROR) {
			throw new DataNotAvailableException(0,
					"Record-Replay Info is not avaialble for this event.");
		}
		return replayControl;
	}

	public int getRecordControlInfo(int controlType) throws DataNotAvailableException {
		int recordControl = 0;

		recordControl = natGetDVBEventRecordReplayControlInfo(this.evtLoc,
				controlType);

		if (recordControl == JNI.ERROR) {
			throw new DataNotAvailableException(0,
					"Record-Replay Info is not avaialble for this event.");
	        }
		return recordControl;
	}

	public int getReplayControlInfo(int controlType) throws DataNotAvailableException {
		int replayControl = 0;

		replayControl = natGetDVBEventRecordReplayControlInfo(this.evtLoc,
				controlType);

		if (replayControl == JNI.ERROR) {
			throw new DataNotAvailableException(0,
					"Record-Replay Info is not avaialble for this event.");
		}

		return replayControl;
	}

	public DVBString getEventNameDVBString() {
		final DVBStringImpl name = new DVBStringImpl();
		natPopulateDVBEventName(this.evtLoc, name);
		return name;
	}

	public DVBString getEventDescriptionDVBString() {
		final DVBStringImpl description = new DVBStringImpl();
		natPopulateDVBEventDescription(this.evtLoc, description);
		return description;
	}

	public DVBString getEventExtendedInformationDVBString()
			throws DataNotAvailableException {
		//[FEATURE_EXT_EVENT_INFO_START]//
		if (featureEnabled) {
			byte[] ext_info;
			final Integer charSet = new Integer(0);

			ext_info = natGetDVBExtendedEventDescriptionCharset(this, charSet);
			if ((ext_info != null) && (ext_info.length > 0)) {
				return new DVBStringImpl(ext_info, charSet.intValue());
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

	public int getSeriesId() {
		return this.seriesId;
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

	protected void finalize()
	{
		natDVBEventFinalizer();
	}
	
	public long getExhibitionTime() {
		return this.exhibitionTime;
	}
	
	public Locator getParentLocator() {
		return null;
	}
  
	public RestartInfo getRestartInfo() {
		RestartInfoImpl restartInfo;
		if (this.evtRestartFlag == DATA_NOT_UPDATED) {
			restartInfo = new RestartInfoImpl();
			natGetRestartEventInfo(this.evtLoc, restartInfo);
		} else {
			restartInfo = new RestartInfoImpl(this.evtRestartFlag);
		}
		return restartInfo;
	}   
	
	public int getProgramIdLinkedToDVBEvent() {
		return this.programIdLinkedToDVBEvent;
	}
	// implementation of native Service methods.
	 private native void natSetDVBEventNativeFinalizer(int eventHandle);
	 private native void natDVBEventFinalizer();

	 private static native int natIntializeDVBEvent(
			DVBEventImpl thisObject);

	 private static native String natGetDVBEventName(
			DVBEventLocatorImpl locator);

	 private static native String natGetDVBEventDescription(
			DVBEventLocatorImpl locator);

	 private static native String natGetDVBEventLongDescription(
			DVBEventLocatorImpl locator);
//[FEATURE_EXT_EVENT_INFO_START]//
	private static native byte[] natGetDVBExtendedEventDescription(
			DVBEventImpl thisObject);

	private static native byte[] natGetDVBExtendedEventDescriptionCharset(
			DVBEventImpl thisObject,Integer charset);

//[FEATURE_EXT_EVENT_INFO_END]//

	 private static native byte[] natGetEPGInfoBits(
			DVBEventLocatorImpl locator, int numBytes);

	private static native int natGetDVBEventRecordReplayControlInfo(
			DVBEventLocatorImpl locator, int controlType);

	private static native int natPopulateDVBEventName(
		DVBEventLocatorImpl locator,DVBStringImpl name);

	private static native int natPopulateDVBEventDescription(
		DVBEventLocatorImpl locator,DVBStringImpl description);

	private static native int natGetEventCatchUpProperty(DVBEventLocatorImpl locator);	
	
	private static native void natGetRestartEventInfo(
			DVBEventLocatorImpl locator, RestartInfoImpl restartInfo);

//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
	private static native String natGetLinkedContentIdentifier(DVBEventLocatorImpl locator);
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//

}
