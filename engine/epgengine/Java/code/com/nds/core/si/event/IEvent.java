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
 *  Project Name        :  NDS Core EPG Engine                                              	*
 *  Task/Module Name    :  com.nds.core.si.event									*
 *  File Name           :  IEvent.java		            						*
 *  Author              :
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

package com.nds.core.si.event;

//[FEATURE_IXTV_START]//
/**
 * <p>
 * <code>IEvent</code> is the basic interface that represents the TV
 * Events
 * </p>
 *
 * <p>
 * <code>IEvent</code> interface provides methods to fetch more
 *  information on the Event.
 * </p>
 */
public interface IEvent {

	/**
	 * Method returns the Event locator of the event.
	 *
	 * @return an event locator
	 */
	public IEventLocator getEventLocator();

	/**
	 * Method returns the category of the event.
	 *
	 * @return a category of the event.
	 */
	public IEventCategory getEventCategory();

	/**
	 * Method returns the parental rating of the event.
	 *
	 * @return a rating of the event.
	 */
	public int getEventRating();

	/**
	 * This method retrieves all the Content information for this IEvent. content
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
	 * Method returns the event start time in the UTC time format(number of
	 * seconds since from 01-JAN-1970).
	 *
	 * @return the event start time.
	 */
	public int getEventStartTime();

	/**
	 * Method returns the event duration in milli seconds
	 *
	 * @return the event duration in milli second.
	 */
	public int getEventDuration();

	/**
	 * Method returns the Event Name of the event
	 *
	 * @return String of the Event Name
	 */
	public String getEventName();


	/**
	 * Method returns the Event Description of the event
	 *
	 * @return string of the Event Description
	 */
	public String getEventDescription();

	/**
	 * Method returns the synopsis description for the event
	 *
	 * @return string of the synopsis description for the event
	 */
	public String getEventLongDescription();
	
	/**
	 * Method returns true if this Event is part of any series, false otherwise.
	 * 
	 * @return true if this event belongs to a series, false otherwise
	 */
	public boolean isSeriesEvent();
}
//[FEATURE_IXTV_END]//
