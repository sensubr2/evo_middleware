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
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi							*
 *  File Name           :  iXTVEventListImpl.java           						*
 *  Author              :                                         	*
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
package com.nds.core.iXTV.xtvsi.internal;

//[FEATURE_IXTV_START]//
import java.util.NoSuchElementException;

import com.nds.core.iXTV.xtvsi.IBookingException;
import com.nds.core.iXTV.xtvsi.IDiskEvent;
import com.nds.core.iXTV.xtvsi.IXTVEventList;
import com.nds.core.iXTV.xtvsi.IXTVEventLocator;
import com.nds.core.si.event.IEventFilter;
import com.nds.core.si.event.IEventLocator;
import com.nds.core.si.event.internal.IEventListImpl;
import com.nds.core.util.InvalidLocatorException;
/**
 * <p>
 * <code>IXTVEventListImpl</code> is the implementation class.
 * </p>
 *
 * <p>
 * <code>IXTVEventListImpl</code> will implements the <code>IXTVEventList</code>
 * interface.
 * </p>
 */
public class IXTVEventListImpl extends IEventListImpl implements IXTVEventList {

	/**
	 * Return code of native functions. native function returned with an error.
	 */
	private static final int JNI_ERROR = -1;

	/**
	 * Filter for the event list creation.
	 */
	private IXTVEventFilterImpl filter;

	/**
	 * Constructor of the XTV Event list implementation.
	 *
	 */
	public IXTVEventListImpl() {
		/* Default Constructor */
	}

	/**
	 *
	 * @param filter
	 * @throws IBookingException
	 */

	public IXTVEventListImpl(IEventFilter filter, int sortType)
			throws IBookingException{

		int ret = JNI_ERROR;
		// Event Filter.
			this.filter = new IXTVEventFilterImpl(filter);
			this.filter.setSortType(sortType);

		// Create the Service Cache list.
		ret = natCreateXTVEventListCache(this.filter);
		if (ret > 0) {
			for (int i = 0; i < ret; i++) {
				try {
					this.add(new IXTVEventLocatorImpl());
				} catch (Exception e1) {
					ret = JNI_ERROR;
					break;
				}
			}
			// get the native data.
			ret = natGetXTVEventList(this.filter, this.getListObjectArray(), 0, ret);
			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e2) {
				ret = JNI_ERROR;
			}
		}
		natDestoryXTVEventListCache(this.filter);

		if (ret <= JNI_ERROR) {
			throw new IBookingException(IBookingException.LIST_CREATION_FALIED);
		}

	}


	public Object previous(){
		final IXTVEventLocator loc = (IXTVEventLocator) (super.previous());
		return this.getXTVEvent(loc);
	}


	public Object next(){
		final IXTVEventLocator loc = (IXTVEventLocator) (super.next());
		return this.getXTVEvent(loc);
	}


	public int size() {
		return super.size();
		}


	private IDiskEvent getXTVEvent(IXTVEventLocator loc){
			IDiskEvent evt = null;
			try {
				evt = new IXTVEventImpl((IEventLocator) loc);
			}

			catch (IBookingException e) {
				throw new NoSuchElementException();
			} catch (InvalidLocatorException e) {
				throw new NoSuchElementException();
			}
			return evt;
		}


	// implementation of native Event list methods.
	 private static native int natCreateXTVEventListCache(
			IXTVEventFilterImpl filter);

	 private static native int natGetXTVEventList(
			IXTVEventFilterImpl filter, Object obj[], int startIndex,
			int numItems);

	 private static native int natDestoryXTVEventListCache(
			IXTVEventFilterImpl filter);

}
//[FEATURE_IXTV_END]//

