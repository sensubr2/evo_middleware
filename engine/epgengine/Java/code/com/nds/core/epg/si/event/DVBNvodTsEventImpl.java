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
 *  File Name           :  DVBNvodTsEventImpl.java         						*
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
 *  $Revision:   1.9  $$Author:   dipankard  $$Date:   Jun 04 2007 23:14:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_NVOD_START]//
package com.nds.core.epg.si.event;

import com.nds.core.epg.si.service.DVBServiceImpl;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.search.SearchException;
import com.nds.epg.si.RestartInfo;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.event.DVBEventRepeatInfoList;
import com.nds.epg.si.event.DVBNvodTsEvent;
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

/**
 * <p>
 * <code>DVBNvodTsEventImpl</code> is an implementation class.
 * </p>
 *
 * <p>
 * <code>DVBNvodTsEventImpl</code>Implements the <code>DVBNvodTsEvent</code>interface .
 * </p>
 */
public class DVBNvodTsEventImpl implements DVBNvodTsEvent {
	/**
	 * DVB Nvod Timeshifted Event locator.
	 */
	private DVBNvodTsEventLocatorImpl evtLoc;

	/**
	 *
	 */
	private DVBEventImpl refEvent;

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
	 * DVB Event hidden flag.
	 */
	private int evtHiddenFlag;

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
	 * DVB Event User Nibble
	 */
	private int evtUserNibble;

	/**
	 * Defualt private consructor to avoid the the illegal DVB Event Creation.
	 *
	 */
	
	public DVBNvodTsEventImpl() {
		// TODO: assign the default values.
	}

	/**
	 * Create the DVB Service using the locator
	 *
	 * @param loc
	 * @throws InvalidLocatorException
	 */
	public DVBNvodTsEventImpl(final EventLocator loc) throws InvalidLocatorException,
			EventNotFoundException {
		this.evtLoc = new DVBNvodTsEventLocatorImpl(loc);
		this.refEvent = new DVBEventImpl(this.evtLoc.getNvodRefEventLocator());
		final int ret = natIntializeDVBNvodTsEvent(this);
		if (ret != JNI.OK) {
			throw new EventNotFoundException(0, "Event not found exception");
		}
	}

	// Implementation of Event Interface.
	public int getEventType() {
		return this.refEvent.getEventType();
	}

	public EventLocator getEventLocator() {
		return this.evtLoc;
	}

	public EventCategory getEventCategory() {
		return this.refEvent.getEventCategory();
	}

	public int getEventRating() {
		return this.refEvent.getEventRating();
	}

	public int getEventContent() {
		return this.evtContent;
	}

	public int getProgramIdLinkedToDVBEvent() {
		return 0;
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
		return this.refEvent.getEventName();
	}

	public String getEventDescription() {
		return this.refEvent.getEventDescription();
	}

	public String getEventLongDescription() {
		return this.refEvent.getEventLongDescription();
	}

	public byte[] getEventExtendedInformation()  throws DataNotAvailableException
	{
		return this.refEvent.getEventExtendedInformation();
	}


	public Event getNvodRefEvent() {
		return this.refEvent;
	}

	public DVBString getEventNameDVBString() {
		return this.refEvent.getEventNameDVBString();
	}

	public DVBString getEventDescriptionDVBString(){
		return this.refEvent.getEventDescriptionDVBString();
	}

	public DVBString getEventExtendedInformationDVBString()
		throws DataNotAvailableException {
		return this.refEvent.getEventExtendedInformationDVBString();
	}


	// Implementation of DVBEvent Interface.
	public Service getSerivce() {
		DVBServiceImpl evtService = null;
		try {
			evtService = new DVBServiceImpl(this.evtLoc.getServiceLocator());
		} catch (InvalidLocatorException le) {
		} catch (ServiceNotFoundException e) {
		}
		return evtService;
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

	public boolean isCatchUpAvailable() {
		return (this.evtCatchupFlag != 0);
	}

	public Locator getLinkedEventLocator() throws DataNotAvailableException {
		// This is not supported for Nvod TS events, hence throwing Exception
		throw new DataNotAvailableException(0, "Not supported for Nvod Events.");
	}

	public EventList getNvodTsEventList(final EventFilter nvodTsEvtFilter)
			throws InvalidEventException, InvalidEventFilterException {
		return null;
	}

	public int getAZEventType() {
		return JNI.ERROR;
	}

	public EventList getCollapsedAZEventList() throws SearchException {
		throw new SearchException(SearchException.INVALID_EVENT);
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
		return this.refEvent.getEPGInfoBits(numBytes);
	}

	/**
	 *
	 */
	public boolean isSeriesEvent() {
		// This is not supported for Nvod TS events, hence returns always false.
		return false;
	}

	/*
	* @see com.nds.epg.si.event.DVBEvent for more info.
	* This method is stubbed as it is not relevant to DVBNvodTsEvent.
	*/
	public DVBEventRepeatInfoList getDVBEventRepeatInfoList() throws InvalidEventException {
			throw new InvalidEventException(0,"Invalid Event");
	}


	public int getRecordControlInfo(int controlType) 
		throws DataNotAvailableException 	{
		final int recordControl = JNI.ERROR;

		if(recordControl == JNI.ERROR) {
			throw new DataNotAvailableException(0, "Record-Replay Info is not avaialble for this event.");
		}

		return recordControl;

	}

	public int getReplayControlInfo(int controlType) 
		throws DataNotAvailableException {
		final int replayControl = JNI.ERROR;

		if(replayControl == JNI.ERROR) {
			throw new DataNotAvailableException(0, "Record-Replay Info is not avaialble for this event.");
		}
		return replayControl;
	}
	
	public int getRecordControlInfo()
		throws DataNotAvailableException 	{
		final int recordControl = JNI.ERROR;

		if(recordControl == JNI.ERROR) {
			throw new DataNotAvailableException(0, "Record-Replay Info is not avaialble for this event.");
		}
		return recordControl;
	}

	public int getReplayControlInfo()
		throws DataNotAvailableException {
		final int replayControl = JNI.ERROR;

		if(replayControl == JNI.ERROR) {
			throw new DataNotAvailableException(0, "Record-Replay Info is not avaialble for this event.");
                }
		return replayControl;
        }

	// implementation of native Service methods.
	 private static native int natIntializeDVBNvodTsEvent(
			DVBNvodTsEventImpl thisObject);

	public int getSeriesId() {
		// TODO Auto-generated method stub
		return 0;
	}

	public int getPrice() {
		// TODO Auto-generated method stub
		return 0;
	}

	public String getThumbnailURL() {
		// TODO Auto-generated method stub
		return null;
	}

	public int getSource() {
		// TODO Auto-generated method stub
		return 0;
	}

	public int getStarRating() {
		// TODO Auto-generated method stub
		return 0;
	}

	public int getYearOfRelease() {
		// TODO Auto-generated method stub
		return 0;
	}

	public int getOrigin() {
		return this.evtLoc.getOrigin();
	}

	public long getExhibitionTime() {
		// TODO Auto-generated method stub
		return 0;
	}

	public Locator getParentLocator() {
		// TODO Auto-generated method stub
		return null;
	}

	public RestartInfo getRestartInfo() {
		// TODO Auto-generated method stub
		return null;
	}
}
//[FEATURE_NVOD_END]//

