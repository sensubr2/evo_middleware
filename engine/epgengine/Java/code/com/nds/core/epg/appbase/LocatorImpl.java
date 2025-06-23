/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.appbase
 *  File Name           :  LocatorImpl.java
 *  Author              :  Sunil Kumar R
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.appbase;

import com.nds.core.content.ContentOriginType;
import com.nds.epg.appbase.CloneNotSupportedException;
import com.nds.epg.appbase.EPGUtil;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;

public class LocatorImpl implements Locator {

	/*
	 * Represents content identifier
	 */
	private String contentIdentifier;

	/*
	 * Represents locator type.
	 */
	private int locType;

	/**
	 * represent origin type.
	 */
	private int originType;

	/**
	 * Default constructor to get the <code>Locator</code> object.
	 */
	public LocatorImpl() {
		this.contentIdentifier = null;
		this.originType = ContentOriginType.LOCAL;
		this.locType = Locator.LOCATOR_TYPE_GROUP_CONTENT;
	}

	/*
	 * Parameterized constructor to get the <code>Locator</code> object.
	 */
	public LocatorImpl(final String contentIdentifier, final int locType,
			final int originType) {
		this.contentIdentifier = contentIdentifier;
		this.originType = originType;
		this.locType = locType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.epg.appbase.Locator#compareLocator(com.nds.epg.appbase.Locator)
	 */
	public boolean compareLocator(final Locator locator)
			throws InvalidLocatorException {
		return equal(locator);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.appbase.Locator#equal(com.nds.epg.appbase.Locator)
	 */
	public boolean equal(final Locator locator) throws InvalidLocatorException {
		return EPGUtil.compareLocators((Locator)this,locator);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.appbase.Locator#getType()
	 */
	public int getType() {
		return this.locType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see java.lang.Object#clone()
	 */
	public Object clone() throws CloneNotSupportedException {
		return new LocatorImpl(contentIdentifier, locType, originType);
	}

	public int getOrigin() {
		return this.originType;
	}
	
	/*
	 * (non-Javadoc)
	 * @see java.lang.Object#toString()
	 */
	public String toString() {
		return "locType-" + Integer.toString(getType()) + ' ' + "originType-"
				+ Integer.toString(getOrigin()) + ' ' + "contentIdentifier-"
				+ contentIdentifier;
	}


}
