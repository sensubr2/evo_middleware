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
 *  File Name           :  XTVEventListImpl.java           						*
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
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Aug 11 2006 16:30:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.xtvsi;

import java.util.NoSuchElementException;

import com.nds.core.epg.si.event.EventListImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;

/**
 * <p>
 * <code>XTVEventListImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>XTVEventListImpl</code> will implements the <code>XTVEventList</code>
 * interface.
 * </p>
 */
public class XTVEventListImpl extends EventListImpl implements XTVEventList {

	/**
	 * Filter for the event list creation.
	 */
	private XTVEventFilterImpl filter;

	/**
	 * Constructor of the XTV Event list implementation.
	 * 
	 */
	public XTVEventListImpl() {
		/* Default Constructor */
	}

	/**
	 * 
	 * @param filter
	 * @throws InvalidParameterException
	 * @throws BookingException
	 */
	public XTVEventListImpl(final EventFilter filter, final int sortType)
			throws BookingException, InvalidParameterException {

		int ret = JNI.ERROR;
		// Event Filter.
		try {
			this.filter = new XTVEventFilterImpl(filter);
			this.filter.setSortType(sortType);
		} catch (InvalidEventFilterException e) {
			throw new InvalidParameterException(0, "Invalid filter");
		}

		// Create the Service Cache list.
		ret = natCreateXTVEventListCache(this.filter);

		if (ret > 0) {
			for (int i = 0; i < ret; i++) {
				try {
					this.add(new XTVEventLocatorImpl());
				} catch (Exception e1) {
					ret = JNI.ERROR;
					break;
				}
			}
			// get the native data.
			ret = natGetXTVEventList(this.filter, this.getListObjectArray(), 0,
					ret);
			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e2) {
				ret = JNI.ERROR;
			}
		}
		natDestoryXTVEventListCache(this.filter);

		if (ret <= JNI.ERROR) {
			throw new BookingException(BookingException.LIST_CREATION_FALIED);
		}

	}

	public Object previous() throws NoSuchElementException {
		final XTVEventLocator loc = (XTVEventLocator) (super.previous());
		return this.getXTVEvent(loc);
	}

	public Object elementAt(final int index) throws NoSuchElementException {
		final XTVEventLocator loc = (XTVEventLocator) (super.elementAt(index));
		return this.getXTVEvent(loc);
	}

	public Object getCurrentElement() throws NoSuchElementException {
		final XTVEventLocator loc = (XTVEventLocator) (super.getCurrentElement());
		return this.getXTVEvent(loc);
	}

	public Object next() throws NoSuchElementException {
		final XTVEventLocator loc = (XTVEventLocator) (super.next());
		return this.getXTVEvent(loc);
	}

	public int getActualEventListSize() throws BookingException {
		final int ret = natGetActualEventListSize(this.filter);
		if (ret < 0) {
			throw new BookingException(BookingException.GET_FAILED);
		}
		return ret;
	}

	private DiskEvent getXTVEvent(final XTVEventLocator loc)
			throws NoSuchElementException {
		DiskEvent evt = null;
		try {
			final boolean isDownload = ((XTVManagerImpl) (XTVManager.getInstance()))
					.isDownloadEvent(loc);
			if (isDownload == true) {
				evt = new PDLEventImpl((EventLocator) loc);
			} else {
				evt = new XTVEventImpl((EventLocator) loc);
			}

		} catch (BookingException e) {
			throw new NoSuchElementException();
		} catch (InvalidLocatorException e) {
			throw new NoSuchElementException();
		}
		return evt;
	}

	// implementation of native Event list methods.
	 private static native int natCreateXTVEventListCache(
			XTVEventFilterImpl filter);

	 private static native int natGetXTVEventList(
			XTVEventFilterImpl filter, Object obj[], int startIndex,
			int numItems);

	 private static native int natDestoryXTVEventListCache(
			XTVEventFilterImpl filter);

	 private static native int natGetActualEventListSize(
	 		XTVEventFilterImpl filter);

}

