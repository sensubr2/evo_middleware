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
 *  File Name           :  EpgInfoEventListImpl.java      						*
 *  Author              :  Dipankar D					                        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Extended event list          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.search;

import java.util.NoSuchElementException;

import com.nds.core.epg.si.event.DVBEventImpl;
import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.search.SearchException;
import com.nds.epg.search.SearchList;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.EventNotFoundException;

public class SearchListImpl implements SearchList {

	private int size = 0;

	/**
	 * Current indexing cursor
	 */
	private int listIndex = 0;

	/**
	 * Index of element returned by most recent call to next or previous. Reset
	 * to -1 if this element is deleted by a call to remove.
	 */
	private int lastRet = 0;

	/**
	 * Constructor. Creates the event list.
	 * 
	 * @param azSearchFilter
	 */
	public SearchListImpl() throws SearchException {
		int ret = JNI.ERROR;
		// Create the event Cache list.
		ret = natGetExtendedEventListCacheSize();

		if (ret <= JNI.ERROR) {
			throw new SearchException(SearchException.SEARCH_FAILED,
					"List creation exception");
		}
		size = ret;
	}

	/**
	 * Gets the next element
	 * 
	 * @see com.nds.epg.appbase.ListIterator#next()
	 */
	public Object next() throws NoSuchElementException {
		int ret = JNI.ERROR;
		if (!hasNext()) {
			throw new NoSuchElementException("Reached End of List");
		}

		final DVBEventLocatorImpl loc = new DVBEventLocatorImpl();
		ret = natGetExtendedEvent(this.lastRet, loc);
		if (ret == JNI.ERROR) {
			throw new NoSuchElementException("Unable to get Next Element");
		}

		listIndex = lastRet++;

		return this.getDVBEvent(loc);
	}

	/**
	 * Gets the previous element
	 * 
	 * @see com.nds.epg.appbase.ListIterator#previous()
	 */
	public Object previous() throws NoSuchElementException {
		int ret = JNI.ERROR;
		if (!hasPrevious()) {
			throw new NoSuchElementException("Reached Beginning of List");
		}

		final DVBEventLocatorImpl loc = new DVBEventLocatorImpl();

		ret = natGetExtendedEvent((this.listIndex - 1), loc);
		if (ret == JNI.ERROR) {
			throw new NoSuchElementException("Unable to get Previous Element");
		}

		this.lastRet = this.listIndex;
		this.listIndex--;

		return this.getDVBEvent(loc);
	}

	/**
	 * Gets the element at the current index
	 * 
	 * @see com.nds.epg.appbase.ListIterator#getCurrentElement()
	 */
	public Object elementAt(final int index) throws NoSuchElementException {

		DVBEventLocatorImpl loc = null;
		try
		{
			loc = (DVBEventLocatorImpl)getEventLocatorAt(index);
		}
		catch (IndexOutOfBoundsException e){
			throw new NoSuchElementException("Event Not Found");
		}
		return this.getDVBEvent(loc);
	}

	/**
	 * Gets the current element
	 * 
	 * @see com.nds.epg.appbase.ListIterator#getCurrentElement()
	 */
	public Object getCurrentElement() throws NoSuchElementException {
		return this.elementAt(this.listIndex);
	}

	/**
	 * 
	 * @see EventList <code>EventList</code> for more information.
	 */
	public int findEvent(final EventLocator evtLoc) throws InvalidLocatorException,
			EventNotFoundException {
		if (evtLoc == null) {
			throw new InvalidLocatorException(0, "Null Locator");
		}
		int i = 0;
		final int sz = size;
		boolean found = false;
		EventLocator indexedEvtloc = null;

		try {
			while (i < sz) {
				indexedEvtloc = getEventLocatorAt(i);
				found = indexedEvtloc.equal(evtLoc);
				if (found == true) {
					break;
				}
				i++;
			}
		} catch (IndexOutOfBoundsException e) {
			throw new EventNotFoundException(0, "Event not found exception");
		}

		if (found == false) {
			throw new EventNotFoundException(0, "Event not found exception");
		}

		return i;
	}

	/**
	 * Gets the event locator at the given index
	 * 
	 * @see com.nds.epg.si.event.EventList#getEventLocatorAt(int)
	 */
	public EventLocator getEventLocatorAt(final int index)
			throws IndexOutOfBoundsException {
		int ret = JNI.ERROR;
		final DVBEventLocatorImpl loc = new DVBEventLocatorImpl();

		if (index < size && index >= 0) {
			ret = natGetExtendedEvent(index, loc);
		}

		if (ret == JNI.ERROR) {
			throw new IndexOutOfBoundsException();
		}

		return (EventLocator)loc;
	}

	public boolean hasMoreElements() {
		return this.hasNext();
	}

	public boolean hasPrevious() {
		return (this.listIndex > 0);
	}

	public boolean hasNext() {
		return (this.lastRet < this.size);
	}

	public void remove() throws UnsupportedOperationException,
			IllegalStateException {
		throw new UnsupportedOperationException();
	}

	public void setCurrentIndex(final int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= size) {
			throw new IndexOutOfBoundsException();
		}
		this.listIndex = index;
		this.lastRet = index;
	}

	public boolean isEmpty() {
		return (this.size == 0);
	}

	public int size() {
		return size;
	}

	public int getCurrentIndex() {
		return this.listIndex;
	}

	public boolean isUpdatable() {
		return natIsUpdatable();
	}

	public void update(final int numberOfEvents) throws SearchException,
			UnsupportedOperationException {
		int ret = JNI.ERROR;

		if (numberOfEvents < 1) {
			throw new SearchException(SearchException.INVALID_NUMBER_OF_EVENTS);
		}
		// Create next event Cache list.
		ret = natUpdateExtendedEventList(numberOfEvents);

		if (ret <= JNI.ERROR) {
			throw new SearchException(SearchException.SEARCH_FAILED,
					"List Updation exception");
		}
		size = ret;
	}

	private DVBEvent getDVBEvent(final DVBEventLocator loc) {
		DVBEventImpl evt = null;
		try {
			evt = new DVBEventImpl((EventLocator) loc);
		} catch (InvalidLocatorException e) {
			throw new NoSuchElementException("Invalid parmeter");
		} catch (EventNotFoundException e) {
			throw new NoSuchElementException("Invalid Event");
		}
		return evt;
	}

	/**
	 * @see com.nds.epg.search.SearchList#moveNext(int)
	 */
	public Object moveNext(final int elements) throws NoSuchElementException,
			UnsupportedOperationException {
		throw new UnsupportedOperationException();

	}

	/**
	 * @see com.nds.epg.search.SearchList#movePrevious(int)
	 */
	public Object movePrevious(final int elements) throws NoSuchElementException,
			UnsupportedOperationException {
		throw new UnsupportedOperationException();
	}

	/**
	 * This API will gets the Extended Events list size.
	 * 
	 * @return -- number of event listed.
	 */
	private static native  int natGetExtendedEventListCacheSize();

	/**
	 * Retrive the event
	 * 
	 * @param index
	 * @param loc
	 * @return
	 */
	 private static native int natGetExtendedEvent(int index,
			DVBEventLocatorImpl loc);

	/**
	 * 
	 * @return
	 */
	 private static native int natUpdateExtendedEventList(
			int noumberOfEvents);

	 private static native boolean natIsUpdatable();

}
