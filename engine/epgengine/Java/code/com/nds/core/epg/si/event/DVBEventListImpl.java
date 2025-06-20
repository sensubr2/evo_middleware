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
 *  File Name           :  DVBEventListImpl.java           						*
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
 *  $Revision:   1.3  $$Author:   sujaln  $$Date:   May 03 2007 16:01:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.si.event;


import java.util.NoSuchElementException;
import com.nds.core.epg.si.service.DVBServiceImpl;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.EventNotFoundException;
import com.nds.epg.si.event.InvalidEventFilterException;


/**
 * <p>
 * <code>DVBEventListImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>DVBEventListImpl</code> will implements the <code>DVBEventList</code>
 * interface.
 * </p>
 */
public class DVBEventListImpl extends EventListImpl implements DVBEventList {

	/* *
	 * Dvbservice For which Event list is created 
	 */
	private DVBServiceImpl dvbSvc;
	/**
	 * Filter for the event list creation.
	 */
	private DVBEventFilterImpl filter;

	/**
	 * Constructor of the DVB Event list implementation.
	 * 
	 */
	public DVBEventListImpl() {
		/* Default Constructor */
	}

	public DVBEventListImpl(final int size) {
		this.dvbSvc = new DVBServiceImpl();
		for (int i = 0; i < size; i++) {
			try {
				this.add(new DVBEventImpl());
			} catch (Exception e) {
			}
		}
	}

	public DVBEventListImpl(final DVBServiceImpl dvbSvc, final EventFilter filter)
	throws InvalidLocatorException, InvalidEventFilterException {

		int ret = JNI.ERROR;
		// Event Filter.
		this.filter = new DVBEventFilterImpl(filter);
		this.dvbSvc = dvbSvc;

		// Create the Service Cache list.
		ret = natCreateDVBEventListCache((DVBServiceLocatorImpl)this.dvbSvc.getServiceLocator(), this.filter);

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
			ret = natGetDVBEventList((DVBServiceLocatorImpl)this.dvbSvc.getServiceLocator(), this.filter, this
					.getListObjectArray(), 0, ret);
			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e) {
				/*
				 * reduadant block never will execute in this case but it
				 * requied for the java compilation.
				 */
			}
			
		}
		natDestoryDVBEventListCache((DVBServiceLocatorImpl)this.dvbSvc.getServiceLocator(), this.filter);
		
		if (ret <= JNI.ERROR) {
			throw new InvalidLocatorException(0, "List creation exception");
		}

	}

public int findEvent(final EventLocator evtLoc) throws InvalidLocatorException,
			EventNotFoundException {
		int i = 0;
		final int sz = super.size();
		boolean found = false;
		boolean isDVBEvent = false;
		EventLocator indexedEvtloc = null;
		Object object = null;
		
		if (sz > 0) {
			object = super.elementAt(0);
			/*
			  *ULive01147934: findevent() method fails when event list is fetched from asynch Grid method
			  *During asynch grid call,DVBEvent list will be created.Hence the below check
			  */
			if (object instanceof DVBEventImpl) {
				isDVBEvent = true;
				
			}
		}
		try {
			while (i < sz) {
				//If it is instance of DVBEventImpl,get the event locator
				if (isDVBEvent == true) {
					indexedEvtloc = ((DVBEvent) (super.elementAt(i)))
							.getEventLocator();
				} else {
					indexedEvtloc = (EventLocator) (super.elementAt(i));
				}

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

	public Object previous() throws NoSuchElementException {
		final Object obj = (super.previous());
		if (obj instanceof DVBEvent) {
			((DVBEventImpl)obj).setService(this.dvbSvc);
			return obj;
		} else {
			return this.getDVBEvent((DVBEventLocator) obj);
		}
	}

	public Object elementAt(final int index) throws NoSuchElementException {
		final Object obj = (super.elementAt(index));
		if (obj instanceof DVBEvent) {
			((DVBEventImpl)obj).setService(this.dvbSvc);
			return obj;
		} else {
			return this.getDVBEvent((DVBEventLocator) obj);
		}
	}

	public Object getCurrentElement() throws NoSuchElementException {
		final Object obj = (super.getCurrentElement());
		if (obj instanceof DVBEvent) {
			((DVBEventImpl)obj).setService(this.dvbSvc);
			return obj;
		} else {
			return this.getDVBEvent((DVBEventLocator) obj);
		}
	}

	public Object next() throws NoSuchElementException {
		final Object obj = (super.next());
		if (obj instanceof DVBEvent) {
			((DVBEventImpl)obj).setService(this.dvbSvc);
			return obj;
		} else {
			return this.getDVBEvent((DVBEventLocator) obj);
		}
	}

	private DVBEvent getDVBEvent(final DVBEventLocator loc) {
		DVBEventImpl evt = null;
		try {
			evt = new DVBEventImpl((EventLocator) loc ,this.dvbSvc);
		} catch (InvalidLocatorException e) {
			throw new NoSuchElementException("Invalid parmeter");
		} catch (EventNotFoundException e) {
			throw new NoSuchElementException("Invalid Event");
		}
		return evt;
	}

	public Object[] getListObjectArray(){
		return super.getListObjectArray();
	}

    /* ULive00682647 To Fill the Service Object In Event list In Grid Windowing 
            This method is not exposed To EPG */
    public void setService(final DVBServiceImpl svrc){
		this.dvbSvc = (DVBServiceImpl) svrc;
	}

	// implementation of native Event list methods.
	 private static native int natCreateDVBEventListCache(
			DVBServiceLocatorImpl loc, DVBEventFilterImpl filter);

	 private static native int natGetDVBEventList(
			DVBServiceLocatorImpl loc, DVBEventFilterImpl filter, Object obj[],
			int startIndex, int numItems);

	 private static native int natDestoryDVBEventListCache(
			DVBServiceLocatorImpl loc, DVBEventFilterImpl filter);

}
