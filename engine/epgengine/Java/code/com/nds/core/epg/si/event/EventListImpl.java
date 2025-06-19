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
 *  File Name           :  EventListImpl.java          							*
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
 *  $Revision:   1.5  $$Author:   ramarajb  $$Date:   Apr 27 2006 12:47:42  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.si.event;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.EventNotFoundException;

/**
 * <p>
 * <code>EventListImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>EventListImpl</code> will implements the <code>EventList</code>
 * interface.
 * </p>
 */
public class EventListImpl extends ListIteratorImpl implements EventList {
	/**
	 * @see EventList <code>EventList</code> for more information.
	 */
	public int findEvent(final EventLocator evtLoc) throws InvalidLocatorException,
			EventNotFoundException {
		int i = 0;
		final int sz = super.size();
		boolean found = false;
		EventLocator indexedEvtloc = null;

		try {
			while (i < sz) {
				indexedEvtloc = (EventLocator) (super.elementAt(i));
				found = indexedEvtloc.equal(evtLoc);
				if (found == true) {
					break;
				}
				i++;
			}
		} catch (IndexOutOfBoundsException e) {
			throw new EventNotFoundException(0, "Service not found exception");
		}

		if (found == false) {
			throw new EventNotFoundException(0, "Event not found exception");
		}
		return i;
	}

	/**
	 * @see EventList <code>EventList</code> for more information.
	 */
	public EventLocator getEventLocatorAt(final int index)
			throws IndexOutOfBoundsException {
		return ((EventLocator) (super.elementAt(index)));
	}

}
