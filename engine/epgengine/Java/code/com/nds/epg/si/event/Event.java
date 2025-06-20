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
 *  File Name           :  Event.java		            						*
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
 *  $Revision:   1.6  $$Author:   dipankard  $$Date:   Jun 04 2007 23:10:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.event;

import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.core.content.Content;
import com.nds.epg.si.DataNotAvailableException;
/**
 * <p>
 * <code>Event</code> is the basic interface that represents the TV
 * Events(Programs).
 * </p>
 * 
 * <p>
 * <code>Event</code> interface will define the generic method which was
 * essential to repesent the generic TV Event(Programs).
 * </p>
 */
public interface Event extends Content {
	
	/**
	 * This macro indicates whether first nibble is requested
	 */
	public static final int FIRST_USER_NIBBLE = 01;
	
	/**
	 * This macro indicates whether second nibble is requested
	 */
	public static final int SECOND_USER_NIBBLE = 02;
	
	/**
	 * This macro indicates whether entire byte is requested
	 */
	public static final int BOTH_USER_NIBBLES = 03;
	
	/**
	 * Method Event type value.
	 * 
	 * @return event type value
	 */
	public int getEventType();

	/**
	 * Method returns the Event locator of the event.
	 * 
	 * @return an event locator.
	 */
	public EventLocator getEventLocator();

	/**
	 * Method returns the category of the event.
	 * 
	 * @return a category of the event.
	 */
	public EventCategory getEventCategory();

	/**
	 * Method returns the rating of the event.
	 * 
	 * @return a rating of the event.
	 */
	public int getEventRating();

	/**
	 * This method retrieves all the Content information for this Event. content
	 * combinations are as follows:
	 * <p>
	 * <TABLE BORDER="0" WIDTH="100%" SUMMARY="">
	 * <TR>
	 * <TD NOWRAP>0 None 1 Children 2 Family 3 Family Language 4 Language 5
	 * Language Violence 6 Language Horror 7 Language Adult 8 Language Violence
	 * Adult 9 Language Horror Adult 10 Violence 11 Violence Horror 12 Violence
	 * Adult 13 Horror 14 Horror Adult 15 Adult </TD>
	 * </TR>
	 * </table>
	 * </p>
	 * 
	 * @return the content nibble.
	 */
	public int getEventContent();

	/**
	 * Method returns the event user nibble in the content descriptor(present in EIT)
	 * The return value can be either nibble1 or nibble 2 depending on the parameter.
	 * if requiredNibble=1, first user nibble will be returned
	 * requiredNibble=2, second user nibble will be returned
	 * requiredNibble=3, the whole byte(both nibbles) will be returned.
	 * @param requiredNibble
	 * @return the user nibble*/
	 
	public int getEventUserNibble(byte requiredNibble) throws InvalidParameterException;

	/**
	 * Method returns the event start time in the UTC time format(number of
	 * seconds since from 01-JAN-1970).
	 * <p>
	 * In case of ISDB Tb events, whose start time can be undefined, this method
	 * returns DVBEvent.UNDECIDED_TIME.
	 * 
	 * @return the event start time.
	 */
	public int getEventStartTime();

	/**
	 * Method returns the event duration in milli seconds
	 * <p>
	 * In case of ISDB Tb events, whose event duration can be undefined, this
	 * method returns DVBEvent.UNDECIDED_TIME.
	 * 
	 * @return the event duration in milli second.
	 */
	public int getEventDuration();

	/**
	 * Method returns the Event Name of the event in the TV(DVB) Language which
	 * was configured currently for SI database.
	 * 
	 * @return String of the Event Name in TV Language.
	 * @throws InvalidEventException
	 */
	public String getEventName();

	/**
	 * Method returns the Event Description of the event in the TV(DVB) Language
	 * which was configured currently for SI database.
	 * 
	 * @return string of the Event Description in TV Language.
	 */
	public String getEventDescription();

	/**
	 * Method returns the long Event Description of the event in the TV(DVB)
	 * Language which was configured currently for SI database.
	 * 
	 * @return string of the long Event Description in TV Language.
	 */
	public String getEventLongDescription();

	/**
	 * Method returns true if this Event is part of any series, false otherwise.
	 * 
	 * @return true if this event belongs to a series, false otherwise
	 */
	public boolean isSeriesEvent();

	/**
	 * Method returns the extended information of the event in the TV(DVB)
	 * Language which was configured currently for SI database.
	 * 
	 * @return string of the Event extended information in TV Language.
	 */

	public byte[] getEventExtendedInformation() throws DataNotAvailableException;	 
	/**
	 * Method returns the Event Name as string along with the character set 
	 * of the name string
	 * @return DVBString of the Event name from which 
	 * we can get string and its characterset.
	 */

	public DVBString getEventNameDVBString();

	/**
	 * Method to get the event description as string along with the DVB characterset for 
	 * the description string
	 * 
	 * @return DVBString of the Event Description from which 
	 * we can get string and its characterset.
	 */
	public DVBString getEventDescriptionDVBString();

	/**
	 * Method to get the event extended information as string along with the DVB characterset of
	 * the string
	 * 
	 * @return DVBString of the Event Description from which 
	 * we can get string and its characterset.
	 */

	public DVBString getEventExtendedInformationDVBString() 
		throws DataNotAvailableException ;

	/**
	 * Method returns the price associated with the event.
	 * 
	 * @return the price of event if purchasable or already purchased.
	 */
	public int getPrice();

	/**
	 * Method returns the Thumbnail URL for the given event.
	 * 
	 * @return the thumbnailURL that application can use to display the image.
	 */
	public String getThumbnailURL();

	/**
	 * Method returns the star rating for the associated event/asset.
	 *
	 * @return the star Rating.
	 */
	public int getStarRating();

	/**
	 * Method returns the year of release for the associated event/asset.
	 *
	 * @return the yearOfRelease.
	 */
	public int getYearOfRelease();

	/**
	 * Method to get Exhibition time of an event
	 * <p>
	 * Exhibition time is more of provision for operator to populate this as per
	 * requirement. For Ex: It Could be populated for VOD content with the date
	 * on which that particular asset/Movie was broadcasted .
	 * <p>
	 * 
	 * @return the Exhibition time, time calculated in number of seconds since
	 *         EPOCH i.e. since 1st Jan 1970
	 */
	public long getExhibitionTime();
	
	/**
	 * Method returns the <code>Locator</code> of associated parent group
	 * content, if this event belongs to group.
	 * 
	 * <NOTE:>currently this is supported for IPEvents. i.e., if IPEvents are part
	 * of group then group locator will be valid else it will be null
	 * 
	 * @return Locator {@link Locator}
	 */
	public Locator getParentLocator();
}
