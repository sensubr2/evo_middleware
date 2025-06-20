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
 *  File Name           :  AZEventListImpl.java          						*
 *  Author              :  Raghu G					                            *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_AZ_SEARCH_START]//
package com.nds.core.epg.search;

import java.util.NoSuchElementException;

import com.nds.core.epg.si.event.DVBEventImpl;
import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.search.AZEventList;
import com.nds.epg.search.SearchException;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.EventNotFoundException;

/**
 * <p>
 * <code>AZEventListImpl</code> is the implementation class.
 * </p>
 *
 * <p>
 * <code>AZEventListImpl</code> will implements the <code>AZEventList</code>
 * interface.
 * </p>
 */
public class AZEventListImpl implements AZEventList {
	/**
	 * Direction to navigate backward while performing the elementAt function
	 */
	private static final int NAVIGATE_BACKWARD = 0;

	/**
	 * Direction to navigate forward while performing the elementAt function
	 */
	private static final int NAVIGATE_FORWARD = 1;

	/**
	 * Current indexing cursor
	 */
	private int listIndex;

	/**
	 * Current indexing cursor
	 */
	private int currentListIndex;

	/**
	 * Size of the list
	 */
	private int size;

	/**
	 * The main collapsed event locator - this is used only while retrieving the
	 * collapsed event list
	 */
	private boolean isCollapsedEventList;

	/**
	 * To supportmultiple collapsed event list
	 */
	private DVBEventLocatorImpl mainCollapsedEventLocator = null;

	/**
	 * To provide Current EventLocator
	 */
	private DVBEventLocatorImpl currentEventLocator = null;

	/**
	 * constructor for creating the collapsed event list
	 */
	public AZEventListImpl(final DVBEventLocator mainCollapsedEventLocator) {
		listIndex = 0;
		currentListIndex = 0;
		isCollapsedEventList = true;
		// Get the collapsed event list based on the given main collapsed event
		size = natGetCollapsedAZEventListSize((DVBEventLocatorImpl) mainCollapsedEventLocator);
		if (size > 0) {
			setCurrentIndex(0);
			currentEventLocator = (DVBEventLocatorImpl) getEventLocatorAt(0);
			try {
				this.mainCollapsedEventLocator = new DVBEventLocatorImpl(
						mainCollapsedEventLocator);
			} catch (InvalidLocatorException e) {
				e.printStackTrace();
			}
		}

	}

	/**
	 * constructor for creating the main event list
	 */
	public AZEventListImpl() {
		listIndex = 0;
		currentListIndex = 0;
		isCollapsedEventList = false;

		mainCollapsedEventLocator = new DVBEventLocatorImpl();
		// This is not a collapsed event list, hence null event locator is
		// passed
		size = natGetNormalAZEventListSize();
		if (size > 0) {
			setCurrentIndex(0);
			currentEventLocator = (DVBEventLocatorImpl) getEventLocatorAt(0);
		}

	}

	/**
	 * Gets the element at the given index
	 *
	 * @see java.util.Vector#elementAt(int)
	 */
	public Object elementAt(final int index) throws NoSuchElementException {

		int offset = 0;
		int navigate = NAVIGATE_FORWARD;
		DVBEvent event = null;

		if (index < 0 || index >= this.size()) {
			throw new NoSuchElementException();
		}

		if (listIndex > index) {
			offset = (listIndex - index);
			navigate = NAVIGATE_BACKWARD;
		}
		if (listIndex < index) {
			offset = (index - listIndex);
			navigate = NAVIGATE_FORWARD;
		}

		if (offset > 0) {
			// DVBEventLocator Object to be populated in the Native layer
			final DVBEventLocatorImpl loc = new DVBEventLocatorImpl();
			int ret = JNI.ERROR;

			ret = natGetAZEventAt(offset, navigate, loc,
					mainCollapsedEventLocator, isCollapsedEventList);

			if (ret == JNI.ERROR) {
				throw new NoSuchElementException(
						"Unable to get Element at the given index");
			}
			event = this.getAZEvent(loc, ret);
		} else {
			event = (DVBEvent) getCurrentElement();
		}
		return event;

	}

	/**
	 * Gets the element at the current index
	 *
	 * @see com.nds.epg.appbase.ListIterator#getCurrentElement()
	 */
	public Object getCurrentElement() throws NoSuchElementException {

		// DVBEventLocator Object to be populated in the Native layer
		final DVBEventLocatorImpl loc = new DVBEventLocatorImpl();
		int ret = JNI.ERROR;

		ret = natGetAZEvent(0, NAVIGATE_FORWARD, loc,
				mainCollapsedEventLocator, isCollapsedEventList);
		// NOTE: A direct native call is preferred here rather than a call to
		// elementAt, as this will reduce the num of iterations in native layer
		// for a large list
		if (ret == JNI.ERROR) {
			throw new NoSuchElementException("Unable to get Current Element");
		}
		return this.getAZEvent(loc, ret);
	}

	/**
	 * Gets the previous element
	 *
	 * @see com.nds.epg.appbase.ListIterator#previous()
	 */
	public Object previous() throws NoSuchElementException {

		// DVBEventLocator Object to be populated in the Native layer
		final DVBEventLocatorImpl loc = new DVBEventLocatorImpl();
		int ret = JNI.ERROR;

		if (!hasPrevious()) {
			throw new NoSuchElementException("Reached Beginning of List");
		}

		ret = natGetAZEvent(1, NAVIGATE_BACKWARD, loc,
				mainCollapsedEventLocator, isCollapsedEventList);
		if (ret == JNI.ERROR) {
			throw new NoSuchElementException("Unable to get Previous Element");
		}
		if (listIndex <= 0) {
			listIndex = (size - 1);
		} else {
			listIndex--;
		}
		currentListIndex = listIndex;
		currentEventLocator = loc;
		return this.getAZEvent(loc, ret);
	}

	/**
	 * Returns the element after moving previous by given number of elements
	 *
	 * @param elements
	 *            Number of elements to move previous
	 * @return Event after moving previous by the given num of Elements
	 * @throws NoSuchElementException
	 *             when there is no element found
	 * @throws UnsupportedOperationException
	 *             for Box Office.
	 */
	public Object movePrevious(int elements) throws NoSuchElementException,
			UnsupportedOperationException {

		// DVBEventLocator Object to be populated in the Native layer
		final DVBEventLocatorImpl loc = new DVBEventLocatorImpl();
		int ret = JNI.ERROR;

		if (!hasPrevious()) {
			throw new NoSuchElementException("Reached Beginning of List");
		}

		if (elements < 0) {
			throw new NoSuchElementException("Invalid number of elements.");
		}

		if (elements > size) {
			elements = elements - size;
		}

		ret = natGetAZEvent(elements, NAVIGATE_BACKWARD, loc,
				mainCollapsedEventLocator, isCollapsedEventList);

		if (ret == JNI.ERROR) {
			throw new NoSuchElementException("Unable to get Previous Element");
		}

		if ((listIndex - elements) < 0) {

			final int reference = elements - listIndex;
			listIndex = size - reference;

		} else {
			listIndex = listIndex - elements;
		}
		currentListIndex = listIndex;
		currentEventLocator = loc;
		return this.getAZEvent(loc, ret);
	}

	/**
	 * Gets the next element
	 *
	 * @see com.nds.epg.appbase.ListIterator#next()
	 */
	public Object next() throws NoSuchElementException {

		// DVBEventLocator Object to be populated in the Native layer
		final DVBEventLocatorImpl loc = new DVBEventLocatorImpl();
		DVBEvent dvbEvent = null;
		int ret = JNI.ERROR;
		if (!hasNext()) {
			throw new NoSuchElementException("Reached End of List");
		}
		ret = natGetAZEvent(1, NAVIGATE_FORWARD, loc,
				mainCollapsedEventLocator, isCollapsedEventList);
		if (ret == JNI.ERROR) {
			throw new NoSuchElementException("Unable to get Next Element");
		}
		currentListIndex = listIndex;
		if (listIndex >= (size - 1)) {
			listIndex = 0;
		} else {
			listIndex++;
		}
		dvbEvent = this.getAZEvent(currentEventLocator, ret);
		currentEventLocator = loc;
		return dvbEvent;
	}

	/**
	 * Returns the element after moving next by given number of elements
	 *
	 * @param elements
	 *            Number of elements to move forward
	 * @return Event after moving forward by the given num of Elements
	 * @throws NoSuchElementException
	 *             when there is no element found
	 * @throws UnsupportedOperationException
	 *             for Box Office.
	 */
	public Object moveNext(int elements) throws NoSuchElementException,
			UnsupportedOperationException {

		// DVBEventLocator Object to be populated in the Native layer
		final DVBEventLocatorImpl loc = new DVBEventLocatorImpl();
		int ret = JNI.ERROR;

		if (!hasNext()) {
			throw new NoSuchElementException("Reached End of List");
		}

		if (elements < 0) {
			throw new NoSuchElementException("Invalid number of elements.");
		}

		if (elements > size) {
			elements = elements - size;
		}

		ret = natGetAZEvent(elements, NAVIGATE_FORWARD, loc,
				mainCollapsedEventLocator, isCollapsedEventList);

		if (ret == JNI.ERROR) {
			throw new NoSuchElementException("Unable to get next Element");
		}

		if ((listIndex + elements) > (size - 1)) {
			listIndex = (listIndex + elements) % size;

		} else {
			listIndex = listIndex + elements;
		}
		currentListIndex = listIndex;
		currentEventLocator = loc;

		return this.getAZEvent(loc, ret);
	}

	/**
	 *
	 * @see EventList <code>EventList</code> for more information.
	 */
	public int findEvent(final EventLocator evtLoc) throws InvalidLocatorException,
			EventNotFoundException {

		// This search method is currently not supported
		if (evtLoc == null) {
			throw new InvalidLocatorException(0, "Null Locator");
		} else {
			throw new EventNotFoundException(0, "Service not found exception");
		}
	}

	/**
	 * Gets the event locator at the given index
	 *
	 * @see com.nds.epg.si.event.EventList#getEventLocatorAt(int)
	 */
	public EventLocator getEventLocatorAt(final int index)
			throws IndexOutOfBoundsException {

		return ((DVBEvent) elementAt(index)).getEventLocator();
	}

	/**
	 * Returns true if more elements exist.
	 *
	 * @see com.nds.epg.appbase.ListIterator#hasNext()
	 */
	public boolean hasNext() {

		/*
		 * boolean isNextAvaliable = false; if (lastRet < size()) {
		 * isNextAvaliable = true; } return isNextAvaliable;
		 */

		return true;
	}

	/**
	 * Returns true if more elements exist.
	 *
	 * @see com.nds.epg.appbase.ListIterator#hasMoreElements()
	 */
	public boolean hasMoreElements() {
		return hasNext();
	}

	/**
	 * Returns true if previous element exists
	 *
	 * @see com.nds.epg.appbase.ListIterator#hasPrevious()
	 */
	public boolean hasPrevious() {

		/*
		 * boolean isPrevAvaliable = false; if (listIndex > 0) { isPrevAvaliable =
		 * true; } return isPrevAvaliable;
		 */

		return true;
	}

	/**
	 * Sets the current position of the iterator
	 *
	 * @see com.nds.epg.appbase.Iterator#getCurrentIndex()
	 */
	public int getCurrentIndex() {
		return currentListIndex;
	}

	/**
	 * Sets the current position of the iterator to the given index
	 *
	 * @see com.nds.epg.appbase.ListIterator#setCurrentIndex(int)
	 */
	public void setCurrentIndex(final int index) throws IndexOutOfBoundsException {

		int ret = JNI.ERROR;
		int offset = 0;
		int navigate = NAVIGATE_FORWARD;

		if (index < 0 || index >= this.size()) {
			throw new IndexOutOfBoundsException();
		}

		if (listIndex > index) {
			offset = (listIndex - index);
			navigate = NAVIGATE_BACKWARD;
		}
		if (listIndex < index) {
			offset = (index - listIndex);
			navigate = NAVIGATE_FORWARD;
		}
		if (offset > 0) {
			ret = natSetCurrentIndex(offset, navigate, isCollapsedEventList);
			if (ret == JNI.ERROR) {
				throw new IndexOutOfBoundsException();
			}
			currentEventLocator = (DVBEventLocatorImpl) getEventLocatorAt(index);

			listIndex = index;
			currentListIndex = listIndex;
		}
	}

	/**
	 * Gets the size of the AZ Event List
	 *
	 * @see java.util.Vector#size()
	 */
	public int size() {
		return size;
	}

	/**
	 * Is List Empty
	 *
	 * @see java.util.Vector#isEmpty()
	 */
	public boolean isEmpty() {
		boolean isEmpty = false;
		if (size() == 0) {
			isEmpty = true;
		}
		return isEmpty;
	}

	/**
	 * Removes an element from the list. This API is deprecated.
	 *
	 * @see com.nds.core.epg.appbase.ListIteratorImpl#add(java.lang.Object)
	 */
	public void add(final Object obj) throws UnsupportedOperationException,
			IllegalStateException {
		throw new UnsupportedOperationException();
	}

	/**
	 * Removes an element from the list. This API is deprecated.
	 *
	 * @see com.nds.epg.appbase.ListIterator#remove()
	 */
	public void remove() throws UnsupportedOperationException,
			IllegalStateException {
		throw new UnsupportedOperationException();
	}

	/**
	 *
	 */
	public void update(final int noumberOfEvents) throws SearchException,
			UnsupportedOperationException {
		throw new UnsupportedOperationException();
	}

	/**
	 *
	 */
	public boolean isUpdatable() {
		return false;
	}

	/**
	 * Gets the AZ Event
	 *
	 * @param loc
	 * @return
	 */
	private DVBEvent getAZEvent(final DVBEventLocator loc, final int eventType) {
		DVBEventImpl evt = null;

		try {
			evt = new DVBEventImpl((EventLocator) loc);
			evt.setAZEventType(eventType);

		} catch (InvalidLocatorException e) {
			// System.out.println("Invalid Locator");
			throw new NoSuchElementException("Invalid Locator");
		} catch (EventNotFoundException e) {
			// System.out.println("Invalid Locator");
			throw new NoSuchElementException("Invalid Event");
		} catch (InvalidParameterException e) {
			// System.out.println("Invalid Locator");
			throw new NoSuchElementException("Invalid EventType");
		}

		return evt;
	}

	/**
	 * Returns the index of the first event start with the string
	 * from the A-Z event list.
	 * @param jumpString
	 *            Single or multiple character need to be search in the A-Z list
	 * @return index from the A-Z list, which matches with the string
	 * @throws IllegalArgumentException
	 *            when the string is null
	 */
	public int getEventIndexFromList(final String jumpString)
		throws IllegalArgumentException	{
		if (jumpString == null)
		{
			throw new IllegalArgumentException("Search string is null");
		}
		return natGetEvenIndexFromList(jumpString);
	}

	/* ******************** */
	/* Native Methods */
	/* ******************** */

	 private static native int natGetAZEvent(int offset,
			int navigateDir, DVBEventLocatorImpl dvbEventLocator,
			DVBEventLocatorImpl mainCollapsedEventLocator,
			boolean isCollapsedEventList);

	 private static native int natGetAZEventAt(int offset,
			int navigateDir, DVBEventLocatorImpl dvbEventLocator,
			DVBEventLocatorImpl mainCollapsedEventLocator,
			boolean isCollapsedEventList);

	 private static native int natGetNormalAZEventListSize();

	 private static native int natGetCollapsedAZEventListSize(
			DVBEventLocatorImpl parentEventLocator);

	 private static native int natSetCurrentIndex(int offset,
			int navigateDir, boolean isCollapsedEventList);

	 private static native int natGetEvenIndexFromList (String jumpString);
}
//[FEATURE_AZ_SEARCH_END]//

