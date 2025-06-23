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
 *  File Name           :  iXTVEventLocatorImpl.java        						*
 *  Author              :                                        	*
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
import com.nds.core.util.CloneNotSupportedException;
import com.nds.core.util.InvalidLocatorException;
import com.nds.core.util.Locator;
import com.nds.core.si.event.IEventLocator;
import com.nds.core.content.ContentOriginType;
import com.nds.core.iXTV.xtvsi.IXTVEventLocator;

/**
 * <p>
 * <code>IXTVEventLocatorImpl</code> is the implementation of
 * <code>IXTVEventLocator</code>interface.
 * </p>
 *
 * <p>
 * Locator interface for the IXTVEvent.
 * </p>
 */
public class IXTVEventLocatorImpl implements IXTVEventLocator {

	/*
	 * Represents content identifier of XTVEvent. Currently used to locate Events on MR
	 * DVR Server.
	 */
	private String contentIdentifier;

	/**
	 * Return code of native functions. native function returned with an error.
	 */
	private static final int JNI_ERROR = -1;

	/**
	 * representd locator type.
	 */
	private int locType;

	/**
	 * The source of the event.
	 */
	private int originType;

	/**
	 * represents the event ID.
	 */
	private int xtvEvtId;

	/**
	 * private default constructor
	 *
	 */
	public IXTVEventLocatorImpl() {
		this.xtvEvtId = 0;
		this.locType = Locator.LOCATOR_TYPE_XTV_EVENT;
		this.contentIdentifier = null;
		this.originType = ContentOriginType.LOCAL;
		natSetXTVEventNativeFinalizer();
	}

	public IXTVEventLocatorImpl(int xtvEventId) {
		this.xtvEvtId = xtvEventId;
		this.locType = Locator.LOCATOR_TYPE_XTV_EVENT;
		this.contentIdentifier = null;
		this.originType = ContentOriginType.LOCAL;
		natSetXTVEventNativeFinalizer();
	}

	/**
	 * Constructor will take the locator of type .....
	 *
	 * @param loc
	 */
	public IXTVEventLocatorImpl(IEventLocator loc) throws InvalidLocatorException {
		// validate the locator object not null.
		if (loc == null) {
			throw new InvalidLocatorException(0, "Null Locator object.");
		}

		// validate the locator type.
		this.locType = loc.getType();

		if (this.locType != Locator.LOCATOR_TYPE_XTV_EVENT) {
			throw new InvalidLocatorException(0, "Invalid Locator Type.");
		}

		// Populate the objetc data members.
		this.xtvEvtId = ((IXTVEventLocatorImpl) loc).xtvEvtId;
		this.contentIdentifier = ((IXTVEventLocatorImpl) loc).contentIdentifier;
		this.originType = ((IXTVEventLocatorImpl) loc).originType;
		natSetXTVEventNativeFinalizer();
	}

	public int getXTVEventId() {
		return this.xtvEvtId;
	}

	public Locator getEventLocator() throws InvalidLocatorException {
		final Locator loc = null;

		final int ret = natGetXTVEventLocator(this, loc);

		if (ret == JNI_ERROR) {
			throw new InvalidLocatorException(0, "Invalid");
		}
		return loc;
	}

	public int getType() {
		return this.locType;
	}

	public int getOrigin() {
		return this.originType;
	}

	public boolean equal(Locator locator) throws InvalidLocatorException {
		boolean isEqual = false;

		// validate the locator object not null.
		if (locator == null) {
			throw new InvalidLocatorException(0, "Null Locator object.");
		}

		// validate the locator type.
		if (locator.getType() != this.locType) {
			throw new InvalidLocatorException(0, "Invalid Locator type.");
		}

		final IXTVEventLocatorImpl loc = (IXTVEventLocatorImpl) locator;

		// validate the locator origin type.
		if (loc.originType == this.originType) {
			isEqual = true;
		}

		if (true == isEqual) {
			// validate the content ID.
			if ((loc.contentIdentifier == null) && (this.contentIdentifier == null)) {
				isEqual = true;
			} else if ((loc.contentIdentifier != null) && (this.contentIdentifier != null)) {
				if (!loc.contentIdentifier.equals(this.contentIdentifier)) {
					isEqual = false;
				}
			} else {
				isEqual = false;
			}

			if (true == isEqual) {
				// Compare the locator.
				if (natIsEqual(loc.xtvEvtId, this.xtvEvtId)) {
					isEqual = true;
				}
				else
				{
					isEqual = false;
				}
			}
		}
		return isEqual;
	}

	public boolean compareLocator(Locator locator)
			throws InvalidLocatorException {
		boolean isEqual = false;

		// validate the locator object not null.
		if (locator == null) {
			throw new InvalidLocatorException(0, "Null Locator object.");
		}

		// compare a same type object.
		if (locator.getType() == this.locType) {
			isEqual = this.equal(locator);
		}

		/*
		 * compare the locaor representing the same entity by using different
		 * locator type
		 */
		// TODO: comapre locator of hetrogenious type.
		return isEqual;
	}

	public Object clone() throws CloneNotSupportedException {
		IXTVEventLocatorImpl obj = null;
		try {
			obj = new IXTVEventLocatorImpl(this);
		} catch (InvalidLocatorException e) {
			throw new CloneNotSupportedException(0, "Clone Exception");
		}
		return obj;
	}


	private static native int natGetXTVEventLocator(
			IXTVEventLocatorImpl locator, Locator schedulerLoc);

	private static native boolean natIsEqual(int xtvEvtIdOne, int xtvEvtIdTwo);

	private native void natSetXTVEventNativeFinalizer();
}
//[FEATURE_IXTV_END]//
