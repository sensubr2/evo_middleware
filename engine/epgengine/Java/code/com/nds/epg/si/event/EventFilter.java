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
 *  File Name           :  EventFilter.java	            						*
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
 *  $Revision:   1.4  $$Author:   ruchid  $$Date:   May 03 2007 17:06:22  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.event;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * The <code>EventFilter</code> interface allows an Event Filter to be
 * defined, which can be used to retrive the events from the database.
 */
public interface EventFilter {

	/**
	 * Minimum window duration allowed in seconds.
	 */
	public static int MINIMUM_DURATION = 300;

	/**
	 * Method returns the event search start time in the UTC time format(number of
	 * seconds since from 01-JAN-1970))set in the filter.
	 * @return the start time
	 */
	public int getEventFilterStartTime();

	/**
	 * Method sets the event search start time in the UTC time format(number of
	 * seconds since from 01-JAN-1970))set in the filter in the filter
	 *
	 * @param startTime
	 * 				 event search start time
	 */
	public void setEventFilterStartTime(int startTime)
			throws InvalidParameterException;

	/**
	 * Method returns the events duration(milli second)which is set in the filter.
	 *
	 * @return event duration(milli second)
	 */
	public int getEventFilterDuration();

	/**
	 * Method sets the filter to retrieve events whose duration is as given in
	 * the parameter
	 * <p>
	 * Note: This should not be used along with set max number of events. As duration & max
	 * events are mutual exclusive properties.
	 * </p>
	 *
	 * @param duration
	 * 			event duration(milli second) to be set for filtering
	 * @throws InvalidParameterException
	 */
	public void setEventFilterDuration(int duration)
			throws InvalidParameterException;

	/**
	 * Method returns the max events to retrieve, that is set in the filter.
	 *
	 * @return max events to retrieve
	 */
	public int getEventFilterMaxEvent();

	/**
	 * Method sets the maximum number of events to retrieve
	 * <p>
	 * Note: This should not be used along with set duration. As duration & max
	 * events are mutual exclusive properties.
	 * </p>
	 *
	 * @param maxEventNumber
	 * 				The Max event number to be set
	 */
	public void setEventFilterMaxEvent(int maxEventNumber)
			throws InvalidParameterException;

	/**
	 * Method returns the event category on which the events are searched for,
	 * set in the filter.
	 *
	 * @return the event category
	 */
	public EventCategory getEventFilterCategory();

	/**
	 * Method sets the filter to retrieve events with the given event category
	 *
	 * @param evtCategory
	 * 			the event category
	 * @return
	 */
	public void setEventFilterCategory(EventCategory evtCategory)
			throws InvalidParameterException;

    /**
     * Method sets the filter to negate the event category. This method can be
     * used to get all events other than the matching event category.<br>
     * This method should be used in conjunction with method
     * {@link #setEventFilterCategory(EventCategory) } <br>
     * note: Currently it is supported for xtv event list retrival only.
     *
     * @param negationRequired
     *            true - if negation is required. <br>
     *            false - if negation is not required.
     */
    public abstract void negateEventFilterCategory(boolean negationRequired);

    /**
     * Method to get the value set for the event filter category negation.
     *
     * @return boolean value set in the filter.
     *
     * @see #setEventFilterCategoryNegation(boolean)
     */
    public abstract boolean isEventFilterCategoryNegated();
}
