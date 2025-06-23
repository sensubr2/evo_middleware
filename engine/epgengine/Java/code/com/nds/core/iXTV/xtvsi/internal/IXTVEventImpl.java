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
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi							*
 *  File Name           :  iXTVEventImpl.java               						*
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
 *  $Revision:   1.10  $$Author:   dipankard  $$Date:   Jul 19 2007 18:06:20  $ *
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi.internal;
//[FEATURE_IXTV_START]//
import com.nds.core.iXTV.xtvsi.IBookingException;
import com.nds.core.iXTV.xtvsi.IXTVEvent;
import com.nds.core.si.event.IEventLocator;
import com.nds.core.util.InvalidLocatorException;

/**
 * <p>
 * <code>IXTVEventImpl</code> is an implementation class.
 * </p>
 *
 * <p>
 * <code>IXTVEventImpl</code>Implements the <code>IXTVEvent</code>interface .
 * </p>
 */
public class IXTVEventImpl extends IDiskEventImpl implements IXTVEvent {

	/**
	 * Return code of native functions. native function returned with an error.
	 */
	private static final int JNI_ERROR = -1;

	/**
	 * XTV Event Multi language flag.
	 */
	private int evtMultiLangFlag;

	/**
	 * XTV Event Channel number.
	 */
	private int evtSvcChannelNumber;

	/**
	 * bookmark enabled stauts.
	 */
	public static final boolean bookmarkFeatureEnabled = true;

	/**
	 * Create the XTV Event using the locator
	 *
	 * @param loc
	 * @throws IBookingException
	 * @throws InvalidLocatorException
	 */
	public IXTVEventImpl(IEventLocator loc) throws IBookingException,
				InvalidLocatorException {
			super(loc);
			final int ret = natIntializeXTVEvent(this);
			if (ret == JNI_ERROR) {
				throw new IBookingException(IBookingException.INVALID_EVENT);
			}
		}



	// Implementation of IXTVEvent Interface.

	public int getEventChannelNumber() {
		return this.evtSvcChannelNumber;
	}

	public String getChannelName() {
		return natGetXTVEventScheduleServiceName(this.evtLoc);
	}


	public boolean isEventSupportsMultiLang() {
		return (this.evtMultiLangFlag != 0);
	}

	public String getChapterNumber() {
		return natGetXTVEventChapterNumber(this.evtLoc);
	}



	public String getOPPVEventIdentifier() throws IBookingException {
		final String OPPVEventID = natGetOPPVEventIdentifier(this.evtLoc);
		if (OPPVEventID == null) {
			throw new IBookingException(
					IBookingException.OPPV_IDENTIFIER_QUERY_FAILED);
		}

		return OPPVEventID;
	}

	// implementation of native Service methods.
	private static native int natIntializeXTVEvent(IXTVEventImpl thisObject);

	private static native String natGetXTVEventScheduleServiceName(
			IXTVEventLocatorImpl locator);

	private static native String natGetXTVEventChapterNumber(
			IXTVEventLocatorImpl locator);

	private static native String natGetOPPVEventIdentifier(
			IXTVEventLocatorImpl Locator);



}

//[FEATURE_IXTV_END]//
