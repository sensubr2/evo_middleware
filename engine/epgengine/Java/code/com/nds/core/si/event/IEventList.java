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
 *  Project Name        :  NDS Core EPG Engine                                            	*
 *  Task/Module Name    :  com.nds.core.si.event									*
 *  File Name           :  iEventList.java 							*
 *  Author              :                                        	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :interface to handle the list of events           	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*

 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.si.event;

//[FEATURE_IXTV_START]//
import com.nds.core.util.InvalidLocatorException;
import com.nds.core.util.ListIterator;

/**
 * <p>
 * <code>IEventList</code> provides an interface to handle the list of events.
 * </p>
 *
 * <p>
 * Event List also provides methods to navigate through the event list iterator.
 * </p>
 */
public interface IEventList extends ListIterator {
	/**
	 * Method returns the index of the item that holds the given EventLocator
	 *
	 * @param evtLoc
	 *            which will be searched in the list.
	 * @return the index of the element found on the locator search.
	 * @throws InvalidLocatorException
	 *             if the EventLocator passed is invalid
	 * @throws IEventNotFoundException
	 *             if the Locator is not found in the list
	 */
	public int findEvent(IEventLocator evtLoc) throws InvalidLocatorException,
			IEventNotFoundException;

	/**
	 * Get the <code>EventLocator</code> at the given index .
	 *
	 * @param index
	 *            of the iterator at which the Locator is to be retrieved.
	 * @return EventLocator from the current iterator.
	 * @throws IndexOutOfBoundsException.
	 */
	public IEventLocator getEventLocatorAt(int index)
			throws IndexOutOfBoundsException;


}
//[FEATURE_IXTV_END]//

