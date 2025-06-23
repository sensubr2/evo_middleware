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
 *  File Name           :  EventList.java            							*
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
 *  $Revision:   1.3  $$Author:   raghug  $$Date:   Apr 26 2006 18:35:40  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.event;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.ListIterator;

/**
 * <p>
 * <code>EventList</code> provides an interface to handle the list of events.
 * </p>
 * 
 * <p>
 * Event List also provides methods to navigate through the event list iterator.
 * </p>
 */
public interface EventList extends ListIterator {
	/**
	 * Method returns the index of the item that holds the given EventLocator
	 * 
	 * @param evtLoc
	 *            which will be searched in the list.
	 * @return the index of the element found on the locator search.
	 * @throws InvalidLocatorException
	 *             if the EventLocator passed is invalid
	 * @throws EventNotFoundException
	 *             if the Locator is not found in the list
	 */
	public int findEvent(EventLocator evtLoc) throws InvalidLocatorException,
			EventNotFoundException;

	/**
	 * Get the <code>EventLocator</code> at the given index .
	 * 
	 * @param index
	 *            of the iterator at which the Locator is to be retrieved.
	 * @return EventLocator from the current iterator.
	 * @throws IndexOutOfBoundsException.
	 */
	public EventLocator getEventLocatorAt(int index)
			throws IndexOutOfBoundsException;

}
