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
 *  Task/Module Name    :  com.nds.core.epg.si.event							*
 *  File Name           :  DVBNvodTsEventListImpl.java     						*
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
 *  $Revision:   1.3  $$Author:   ramarajb  $$Date:   Apr 18 2006 13:19:24  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_NVOD_START]//
package com.nds.core.epg.si.event;

import java.util.NoSuchElementException;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.DVBNvodTsEvent;
import com.nds.epg.si.event.DVBNvodTsEventList;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventNotFoundException;
import com.nds.epg.si.event.InvalidEventFilterException;

/**
 * <p>
 * <code>DVBNVODTsEventListImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>DVBNVODTsEventListImpl</code> will implements the
 * <code>DVBNVODTsEventList</code> interface.
 * </p>
 */
public class DVBNvodTsEventListImpl extends EventListImpl implements
		DVBNvodTsEventList {

	/**
	 * From Which nvod reference event we are retreiveing the events.
	 */
	private DVBEventLocatorImpl nvodRefEventtLoc;

	/**
	 * Filter for the event list creation.
	 */
	private DVBEventFilterImpl filter;

	/**
	 * Constructor of the DVB NVOD TimeShifted Event list implementation.
	 * 
	 */
	public DVBNvodTsEventListImpl() {
		/* Default Constructor */
	}

	public DVBNvodTsEventListImpl(final DVBEventLocator nvodRefEventtLoc,
			final EventFilter filter) throws InvalidLocatorException,
			EventNotFoundException, InvalidEventFilterException {

		int ret = JNI.ERROR;

		// Event Filter.
		this.filter = new DVBEventFilterImpl(filter);
		this.nvodRefEventtLoc = new DVBEventLocatorImpl(nvodRefEventtLoc);

		// Create the Service Cache list.
		ret = natCreateDVBNVODTsEventListCache(this.nvodRefEventtLoc,
				this.filter);

		if (ret > 0) {
			for (int i = 0; i < ret; i++) {
				try {
					this.add(new DVBEventLocatorImpl());
				} catch (Exception e) {
					/*
					 * reduadant block never will execute in this case but it
					 * requied for the java compilation.
					 */
				}
			}

			// get the native data.
			ret = natGetDVBNVODTsEventList(this.nvodRefEventtLoc, this.filter,
					this.getListObjectArray(), 0, ret);
			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e) {
				/*
				 * reduadant block never will execute in this case but it
				 * requied for the java compilation.
				 */
			}
			natDestoryDVBNVODTsEventListCache(this.nvodRefEventtLoc,
					this.filter);
		}
		if (ret <= JNI.ERROR) {
			throw new InvalidLocatorException(0, "List creation exception");
		}

	}

	public Object previous() throws NoSuchElementException {
		final DVBEventLocator loc = (DVBEventLocator) (super.previous());
		return this.getDVBNvodTsEvent(loc);
	}

	public Object elementAt(final int index) throws NoSuchElementException {
		final DVBEventLocator loc = (DVBEventLocator) (super.elementAt(index));
		return this.getDVBNvodTsEvent(loc);
	}

	public Object getCurrentElement() throws NoSuchElementException {
		final DVBEventLocator loc = (DVBEventLocator) (super.getCurrentElement());
		return this.getDVBNvodTsEvent(loc);
	}

	public Object next() throws NoSuchElementException {
		final DVBEventLocator loc = (DVBEventLocator) (super.next());
		return this.getDVBNvodTsEvent(loc);
	}

	private DVBNvodTsEvent getDVBNvodTsEvent(final DVBEventLocator loc) {
		DVBNvodTsEventImpl evt = null;
		DVBNvodTsEventLocatorImpl tsLoc = null;
		try {
			tsLoc = new DVBNvodTsEventLocatorImpl(this.nvodRefEventtLoc, loc
					.getServiceLocator(), loc.getEventId());
			evt = new DVBNvodTsEventImpl(tsLoc);
		} catch (InvalidLocatorException e) {
			new NoSuchElementException("Invalid Locator");
		} catch (EventNotFoundException e) {
			new NoSuchElementException("Invalid Event");
		}
		return evt;
	}

	// implementation of native Event list methods. synchronized private
	static native int natCreateDVBNVODTsEventListCache(DVBEventLocatorImpl loc,
			DVBEventFilterImpl filter);

	 private static native int natGetDVBNVODTsEventList(
			DVBEventLocatorImpl loc, DVBEventFilterImpl filter, Object obj[],
			int startIndex, int numItems);

	 private static native int natDestoryDVBNVODTsEventListCache(
			DVBEventLocatorImpl loc, DVBEventFilterImpl filter);

}
//[FEATURE_NVOD_END]//

