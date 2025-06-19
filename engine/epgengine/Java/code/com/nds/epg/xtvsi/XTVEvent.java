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
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  XTVEvent.java                   						*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various XTV SI module	       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.9  $$Author:   barathirajab  $$Date:   Jun 12 2007 22:07:08  *
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.RestartInfo;

/**
 * <p>
 * <code>XTVEvent</code> is an interface represents the XTV Service event.
 * </p>
 * 
 * <p>
 * <code>XTVEvent</code> interface provides the XTV Service event methods for
 * the events stored in xtv pvr database.
 * </p>
 * 
 * <p>
 * The list of API's that are supported for HOME_NETWORK / REMOTE_NETWORK events:
 * <ol>
 * <li> {@link #getEventChannelNumber()}</li>
 * <li> {@link #getEventChannelName()}</li>
 * <li> {@link #getChannelName()}</li>
 * <li> {@link #isEventSupportsMultiLang()}</li>
 * <li> {@link #getEPGInfoBits(int)}</li>
 * <li> {@link #getSeriesId()}</li>
 * <li> {@link #getServiceLocator()}</li>
 * <li> {@link #updatePrimeTimeBookingType()}</li>
 * </ol>
 * </p>
 */
public interface XTVEvent extends DiskEvent {

	/**
	 * Method returns events scheduler channel number.
	 * 
	 * @return XTVEventChannel Number
	 */
	public int getEventChannelNumber();

	/**
	 * Method returns events scheduler channel name.
	 * 
	 * @return Event Channel Name
	 */
	public String getEventChannelName();

	/**
	 * Method returns the event channel name as a DVBString object.The EPG can
	 * get the short name, long name and emphasis string information in Language
	 * which was configured currently for SI database.
	 * 
	 * @return Event Channel Name as DVBString.
	 * @see com.nds.epg.xtvsi.XTVEvent#getEventChannelName().
	 */
	public DVBString getChannelName();

	/**
	 * Method informs whether event has multiple language support or not.
	 * 
	 * @return True if Event supports Multiple Languages otherwise False.
	 */
	public boolean isEventSupportsMultiLang();

	/**
	 * Method informs whether event is Blocked for viewing or not.
	 * 
	 * @return True if blocked False otherwise
	 */
	public boolean isBlockedEvent();

	/**
	 * Method informs whether event hidden from the viewer or not.
	 * 
	 * @return True if hidden false otherwise
	 */
	public boolean isHiddenEvent();

	/**
	 * * Method marks the current booked event to accepted state.
	 * <p>
	 * This method should be called to accept the booked event, which is
	 * currently notified, so that engine will not notify the reminder for this
	 * event on bootup or on exiting from the interactive.
	 * </p>
	 * 
	 * @param no
	 *            values
	 * 
	 * @throws BookingException
	 */

	public void setEventBookingAccepted() throws BookingException;

	/**
	 * * Method returns whether the current event booked for REMIND is accepted
	 * or not.
	 * <p>
	 * This method should be called to event booked for REMIND, to know its
	 * accepted state
	 * </p>
	 * 
	 * @param no
	 *            values
	 * @return True if viewed false otherwise.
	 * @throws BookingException
	 *             If Reimnd event not found
	 * 
	 */
	public boolean isBookedEventAccepted() throws BookingException;

	/**
	 * Method returns the event status like reminded, to be remind, etc.
	 * 
	 * @return the values of com.nds.epg.xtvsi.RemindStatus
	 * @throws BookingException
	 */
	public int getEventRemindStatus() throws BookingException;

	/**
	 * Method returns the event status like recording, recorded, etc.
	 * 
	 * @return the values of com.nds.epg.xtvsi.RecordStatus
	 * @throws BookingException
	 *             If booking type is REMIND or AUTO_TUNE_REMIND
	 * @see XTVEvent#getBookingInformation()
	 */
	public int getEventRecordStatus() throws BookingException;

	/**
	 * Get the Manual Record frequency. This is applicable only for
	 * BookingType.MANUAL_RECORD
	 * 
	 * @return the manual record frequency values
	 * 
	 *         see com.nds.epg.xtvsi.ManualRecordFrequency.
	 * 
	 * @throws BookingException
	 *             If this functionc called for event whose booking type is
	 *             other than BookingType.MANUAL_RECORD
	 */
	public int getManualRecordFrequency() throws BookingException;

	/**
	 * Gets the list of bookmarks(duration from the start offset) placed for
	 * this event.
	 * 
	 * @return list of bookmark positions.
	 * @throws BookingException
	 *             if bookmark positions could not be retrieved successfully.
	 */
	public BookmarkList getBookmarks() throws BookingException;

	/**
	 * Adds new bookmark point at the given duration.
	 * 
	 * @param position
	 *            the duration from start offset(in milliseconds).
	 * @throws BookingException
	 *             if bookmark position could not be fixed or bookmark-limit
	 *             exceeds.
	 */
	public void addBookmark(int position) throws BookingException;

	/**
	 * removes bookmark for the given duration.
	 * 
	 * @param position
	 *            bookmark position to be deleted(in milliseconds).
	 * @throws BookingException
	 *             if bookmark position could not be fixed.
	 */
	public void deleteBookmark(int position) throws BookingException;

	/**
	 * gives the previous bookmark position closest to the current play
	 * position.
	 * 
	 * @return gives the previously selected bookmark position available from
	 *         the current play position
	 * @throws BookingException
	 *             if no previous bookmark could be found.
	 */
	public int moveToPreviousBookmark() throws BookingException;

	/**
	 * gives the next bookmark position closest to the current play position.
	 * 
	 * @return gives the next bookmark position available from the current play
	 *         position.
	 * @throws BookingException
	 *             if event cannot be skipped any further in the front.
	 */
	public int moveToNextBookmark() throws BookingException;

	/**
	 * Gives the Composite Data (BookingInformation) like booking type, record
	 * status, viewing status & record reason code for the xtv event. <br>
	 * The data for this object is fetched when the object is created. So this
	 * object should not be cached in any case. <br>
	 * EPG can use this API when it uses the composite information.
	 * 
	 * @return gives the BookingInformation object.
	 * @throws BookingException
	 * <br>
	 *             If booking type is
	 *             {@link com.nds.epg.xtvsi.BookingType#REMIND REMIND} or
	 *             {@link com.nds.epg.xtvsi.BookingType#AUTO_TUNE_REMIND
	 *             AUTO_TUNE_REMIND} then throws
	 *             {@link BookingException#INCORRECT_BOOKING_TYPE}<br>
	 *             OR if xtv middleware services failed to retrieve the data
	 *             throws {@link BookingException#XTV_FAILED}.
	 * 
	 * @see XTVEvent#getEventRecordStatus()
	 * @see XTVEvent#getEventRecordReasonCode()
	 * @see DiskEvent#getEventBookingType()
	 * @see DiskEvent#getEventViewedStatus()
	 */
	public BookingInformation getBookingInformation() throws BookingException;

	/**
	 * Method returns the Event Chapter Number (Episode Number) of the event in
	 * the TV(DVB) Language which was configured currently for SI database.
	 * 
	 * @return DVBString of the Chapter Number in TV Language if available <br>
	 *         Else returns null if not available.
	 * 
	 */
	public DVBString getChapterNumber();

	/**
	 * Method to Get the OPPV ID from the Catalog. Engine reads the OPPV ID from
	 * EIT Schedule Table and set in Catalog when program is added in to the
	 * catalog. <br>
	 * Note:If this property is not set in catalog then method returns empty
	 * string with length zero.
	 * 
	 * @return the OPPV id string
	 * @throws BookingException
	 *             If Engine fails to retrieve value from catalog throws
	 *             {@link BookingException#OPPV_IDENTIFIER_QUERY_FAILED}
	 */
	public String getOPPVEventIdentifier() throws BookingException;

	/**
	 * Get the EPG Info bytes. The number of bytes returned may be less than or
	 * equal to the number of bytes requested, depending on the number of bytes
	 * actually fetched.
	 * 
	 * @param numBytes
	 *            the number of bytes to be fetched, this should be less than or
	 *            equal to the number of bytes requested, depending on the
	 *            number of bytes actually fetched.
	 * 
	 * @return epg-info byte array.
	 * @throws IllegalArgumentException
	 *             If input is less than 0 or greater than 1
	 */
	public byte[] getEPGInfoBits(int numBytes) throws IllegalArgumentException;

	/**
	 * Method returns the Series Id to which this event belongs to.
	 * 
	 * @return the seriesId
	 */
	public int getSeriesId();

	/**
	 * Method to get the event service type.
	 * 
	 * @return It will return event service type.
	 * 
	 * @see DVBService for more information about the <code>DVBService</code>
	 *      type.
	 */
	public int getServiceType();

	/**
	 * Gets the Service Locator associated with the event. The service info will
	 * be available only for the content which is user recorded or part of a
	 * series or TBR; else it will be NULL.
	 * 
	 * @return srvcLoc - Event's service locator.
	 * 
	 */
	public Locator getServiceLocator();

	/**
	 * Method to know the catch up availability/support for the XTV event.
	 * Engine will read complete record replay descriptor and will find catch-up
	 * information from record replay descriptor and will provide to JEPG.
	 * 
	 * @return boolean value TRUE if XTVEvent is available as PDL for catchup
	 *         otherwise FALSE.
	 */
	public boolean isCatchupAvailable();

	/**
	 * This method returns whether the current content is series linked or not.
	 *
	 * @return boolean value TRUE if XTVEvent is part of active series.
	 * 			 otherwise FALSE.
	 */
	public boolean isSeriesLinked();

	/**
	 * Method gets Restart event information like informs whether restart
	 * supported for the event or not.
	 *
	 * @return restart available information object.
	 */
	public RestartInfo getRestartInfo();

	/**
	 * Method to update the PrimeTime booking type with explicit booking for
	 * listing in regular planner also. This will not reset PrimeTime booking
	 * properties.
	 * This may result in disk immediate conflict as additional disk space
	 * is calculated based on new properties set.
	 * 
	 * @throws BookingException
	 *             If called for non-primetime events or if set failed in xtv.
	 */
	public void updatePrimeTimeBookingType() throws BookingException;	
}
