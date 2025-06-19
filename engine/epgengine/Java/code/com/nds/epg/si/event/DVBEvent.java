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
 *  Task/Module Name    :  com.nds.epg.si.event									*
 *  File Name           :  DVBEvent.java                   						*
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
 *  $Revision:   1.8  $$Author:   ruchid  $$Date:   May 03 2007 16:50:14  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.event;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.search.SearchException;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.RestartInfo;
import com.nds.epg.si.service.Service;

/**
 * <p>
 * <code>DVBEvent</code> is an interface represents the DVB Service event.
 * </p>
 * 
 * <p>
 * <code>DVBEvent</code> interface provides the DVB Service event methods for
 * the DVB Compliant broadcasting service event.
 * </p>
 */
public interface DVBEvent extends Event {

	/**
	 * The value representing the maximum number of bytes that can be fetched as
	 * EPG Info.
	 * 
	 * The MAX_NUM_EPG_INFO_BYTES supported is 2 bytes.
	 * 
	 * @see getEPGInfoBits().
	 */
	public static final int MAX_NUM_EPG_INFO_BYTES = 2;

//[FEATURE_AZ_SEARCH_START]//
	/**
	 * Normal Events are those which appear in the main alphabetical listing
	 * screens. They are either the current or next showing of either ordinary
	 * events or NVOD time-shifted events.
	 */
	public static final int AZ_EVENT_TYPE_NORMAL = 0;

	/**
	 * Collapsed Events are subsequent events after Main Events that match on
	 * event name.
	 */
	public static final int AZ_EVENT_TYPE_COLLAPSED = 1;

	/**
	 * Main Collapsed events are those events that have subsequent collapsed
	 * events after it, that match on event name.
	 */
	public static final int AZ_EVENT_TYPE_MAIN_COLLAPSED = 2;
//[FEATURE_AZ_SEARCH_END]//

	/**
	* Used for fetching Record Control value, from Record Replay Desctitor in EIT.
	*/
	public static final int DESC_TYPE_RECORD_CONTROL = 0;

	/**
	* Used for fetching Replay Control value, from Record Replay Desctitor in EIT.
	*/
	public static final int DESC_TYPE_REPLAY_CONTROL = 1;

    public static final int DESC_TYPE_NPVR_CONTROL   = 2;
		
	public static final int DESC_TYPE_RESTART_CONTROL = 3;
	
	/**
	 * Used for fetching Start_Previous info from Restart_Availability field in
	 * Record_Replay_Desctitor in EIT. Record_Replay_Desctitor is extended to 2
	 * bytes, & as of now used only in DBS-TSTV. This constant is updated for
	 * future use.
	 */
	public static final int DESC_TYPE_START_PREVIOUS_CONTROL = 4;

	/**
	 * Used for fetching Start_Over info from Restart_Availability field in
	 * Record_Replay_Desctitor in EIT. Record_Replay_Desctitor is extended to 2
	 * bytes, & as of now used only in DBS-TSTV.
	 */
	public static final int DESC_TYPE_START_OVER_CONTROL = 5;

	/**
	 * Used for fetching Start_Next info from Restart_Availability field in
	 * Record_Replay_Desctitor in EIT. Record_Replay_Desctitor is extended to 2
	 * bytes, & as of now used only in DBS-TSTV. This constant is updated for
	 * future use.
	 */
	public static final int DESC_TYPE_START_NEXT_CONTROL = 6;

	/**
	 * This constant is used exclusively in ISDB Tb platform for an urgent
	 * change in event schedule . <br>
	 * This value is returned when the event start time or duration of an event
	 * transmitted in ISDB Tb is not defined due to a change in the schedule.
	 * Either "start time" or "duration" of an event can be undefined.
	 */
	public static final int UNDECIDED_TIME = 1;


	/**
	 * Method returns the Service of the event belongings.
	 * 
	 * @return a DVB service of the event.
	 */
	public Service getSerivce();

	/**
	 * Method informs whether FECM is available or not on this event
	 * 
	 * @return boolean value (TRUE/FALSE)
	 */
	public boolean isFECMAvailable();

	/**
	 * Method informs whether the event is of type a PPV (Pay Per View) or not.
	 * 
	 * @return boolean value(TRUE/FALSE).
	 */
	public boolean isPPVEvent();

	/**
	 * Method informs whether event has multiple language support or not.
	 * 
	 * @return boolean value(TRUE/FALSE).
	 */
	public boolean isEventSupportsMultiLang();

	/**
	 * Method informs whether event Blocked or not for the TV viewer.
	 * 
	 * @return boolean value(TRUE/FALSE).
	 */
	public boolean isBlockedEvent();

	/**
	 * Method informs whether event hidden from the viewer or not.
	 * 
	 * @return boolean value(TRUE/FALSE).
	 */
	public boolean isHiddenEvent();
	
	/**
	 * Method informs whether Catchup is supported for the event.
	 * 
	 * @return boolean value TRUE if DVBevent is available as PDL for catchup otherwise FALSE.
	 */
	public boolean isCatchUpAvailable();

	/**
	 * Method returns the Linked locator for the Event.
	 * 
	 * @return Locator with type as LINK_EVENT.
	 * @throws DataNotAvailableException
	 *             If the information could not be fetched from CORE for the
	 *             given event.
	 * @throws FeatureNotSupportedException
	 *             if FEATURE_GLOBAL_SEARCH is not available.
	 */
	public Locator getLinkedEventLocator() throws DataNotAvailableException;

	/**
	 * Method returns NVOD Time shifted event list for the NVOD Reference event
	 * event type.
	 * 
	 * @param nvodTsEvtFilter
	 *            is event filter to get the event list from the nvod reference
	 *            event.
	 * @return event list after applying the filter.
	 * @throws InvalidEventException
	 * @throws InvalidEventFilterException
	 */
	public EventList getNvodTsEventList(EventFilter nvodTsEvtFilter)
			throws InvalidEventException, InvalidEventFilterException;

	/**
	 * Gets the event type of the AZEvent.
	 * 
	 * @return either AZ_EVENT_TYPE_NORMAL, AZ_EVENT_TYPE_COLLAPSED or
	 *         AZ_EVENT_TYPE_MAIN_COLLAPSED
	 */
	public int getAZEventType();

	/**
	 * Gets the collapsed event list, if the Event is a Main collapsed event
	 * (AZ_EVENT_TYPE_MAIN_COLLAPSED)
	 * 
	 * @return AZCollapsedEventList List of collapsed events
	 * @throws SearchException
	 *             When the event is not a main collapsed event
	 */
	public EventList getCollapsedAZEventList() throws SearchException;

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
	public byte[] getEPGInfoBits(int numBytes) throws InvalidParameterException;

	/**
	 * Gets the list of re-telecast information for the  current event. Upto a maximum of seven
	 * re-telecast event details will be sent at a time.  
	 * @return DVBEventRepeatInfo list.
	 * @throws InvalidEventException
	 * 			If there is no re-telecast information for the current event. 
	 */
	public DVBEventRepeatInfoList getDVBEventRepeatInfoList() throws InvalidEventException;


	/**
	* Gets the Record Control information for the event.
	*
	* @deprecated please use new method {@link #getRecordControlInfo(int controlType)}
	*
	* @return         int - Record Control Value for the given event.
	*
	* @throws DataNotAvailableException, 
	* 			if the information could not be fetched from CORE for the given event.
	*/
	public int getRecordControlInfo () throws DataNotAvailableException;

	/**
	* Gets the Replay Control information for the event.
	*                      
	* @return         int - Replay Control Value for the given event.
	*
	* @deprecated please use new method {@link #getReplayControlInfo(int controlType)}
	*
	* @throws DataNotAvailableException, 
	* 			if the information could not be fetched from CORE for the given event.
	*/
	public int getReplayControlInfo () throws DataNotAvailableException;


	/**
	 * Gets the Record Control information for the event.
	 * @param controlType
	 * controlType can be pvr record contorl info OR NPVR record control info
	 * @return		  int - Record Control Value for the given event.
	 *
	 * @throws DataNotAvailableException, 
	 *			if the information could not be fetched from CORE for the given event.
	 */
	 public int getRecordControlInfo (int controlType) throws DataNotAvailableException;
	
       /**
	* Gets the Replay Control information for the event.
	* @param controlType
	* controlType can be pvr replay contorl info.
	*                      
	* @return		  int - Replay Control Value for the given event.
	*
	* @throws DataNotAvailableException, 
	* 			if the information could not be fetched from CORE for the given event.
	*/
	public int getReplayControlInfo (int controlType) throws DataNotAvailableException;


	/**
	 * Method returns the Series Id.
	 * 
	 * @return the seriesId, series to which this event belongs to.
	 */
	public int getSeriesId();

	/**
	 * Method gets Restart event information like informs whether restart
	 * supported for the event or not.
	 * 
	 * @return restart available information object.
	 */
	public RestartInfo getRestartInfo();

	/**
	 * Method gets programId linked to DVBEvent. <b>NOTE:</b> In REPG
	 * implementation, schedule query is populating catchup asset of a programId
	 * in DVBEvent itself. EPG need to create an IPEventLocator with programId
	 * using helper API { @link ContentUtil#getLocator(LocatorCreationParam)}
	 * 
	 * @return programId linked to DVBEvent.
	 */
	public int getProgramIdLinkedToDVBEvent();
	
}
