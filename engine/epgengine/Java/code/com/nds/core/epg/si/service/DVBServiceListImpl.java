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
 *  Task/Module Name    :  com.nds.core.epg.si.service							*
 *  File Name           :  DVBServiceListImpl.java             					*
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
 *  $Revision:   1.2  $$Author:   ramarajb  $$Date:   Apr 18 2006 13:20:02  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.si.service;

import java.util.NoSuchElementException;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceList;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;

/**
 * <p>
 * <code>DVBServiceListImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>DVBServiceListImpl</code> will implements the
 * <code>DVBServiceList</code> interface.
 * </p>
 */
public class DVBServiceListImpl extends ServiceListImpl implements
		DVBServiceList {

	private DVBServiceFilterImpl filter = null;

	/**
	 * Private constructor of the DVB Service list implementation.
	 * 
	 */
	public DVBServiceListImpl() {
		filter = null;
	}

	public DVBServiceListImpl(final ServiceFilter filter)
			throws InvalidServiceFilterException {

		// Service Filter.
		this.filter = new DVBServiceFilterImpl(filter);

		// Create the Service Cache list.
		int ret = natCreateDVBServiceListCache(this.filter);
		if (ret > 0) {
			// create the object array.
			for (int i = 0; i < ret; i++) {
				try {
					this.add(new DVBServiceLocatorImpl());
				} catch (Exception e) {
					/*
					 * reduadant block never will execute in this case but it
					 * requied for the java compilation.
					 */
				}
			}
			// fill the object array.
			ret = natGetDVBServiceList(this.filter, this.getListObjectArray(),
					0, ret);
			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e) {
				/*
				 * reduadant block never will execute in this case but it
				 * requied for the java compilation.
				 */
			}
			// destroy the list in the native layer.
			natDestoryDVBServiceListCache(this.filter);
		}
		if (ret <= JNI.ERROR) {
		}

	}

	public Object previous() throws NoSuchElementException {
		final DVBServiceLocatorImpl loc = (DVBServiceLocatorImpl) (super.previous());
		return this.getDVBService(loc);
	}

	public Object elementAt(final int index) throws NoSuchElementException {
		final DVBServiceLocatorImpl loc = (DVBServiceLocatorImpl) (super
				.elementAt(index));
		return this.getDVBService(loc);
	}

	public Object getCurrentElement() throws NoSuchElementException {
		final DVBServiceLocatorImpl loc = (DVBServiceLocatorImpl) (super
				.getCurrentElement());
		return this.getDVBService(loc);
	}

	public Object next() throws NoSuchElementException {
		final DVBServiceLocatorImpl loc = (DVBServiceLocatorImpl) super.next();
		return this.getDVBService(loc);
	}

	private DVBService getDVBService(final DVBServiceLocator loc) {
		DVBServiceImpl svc = null;
		try {
			svc = new DVBServiceImpl((ServiceLocator) loc);
		} catch (ServiceNotFoundException e) {
			throw new NoSuchElementException("Service not found");
		} catch (InvalidLocatorException e) {
			throw new NoSuchElementException("Invalid Locator");
		}
		return svc;
	}

	// implementation of native Service list methods.
	 private static native int natCreateDVBServiceListCache(
			DVBServiceFilterImpl filter);

	 private static native int natGetDVBServiceList(
			DVBServiceFilterImpl filter, Object obj[], int startIndex,
			int numItems);

	 private static native int natDestoryDVBServiceListCache(
			DVBServiceFilterImpl filter);

}
