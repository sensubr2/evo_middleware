/** ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             						*
 *                                                                             									*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              						*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       					*
 * without whose prior written permission its contents must not be published,  					*
 * adapted or reproduced in any form or disclosed or issued to any third party.				*
 ********************************************************************************
 *                                                                             									*
 *  Project Name        		:  VMEngine                                      							*
 *  Task/Module Name    	:  com.nds.epg.si.event										*
 *  File Name           		:  IPEventLocatorImpl.java  										*
 *  Author              		:  Kirti Kitekar                            								*
 *  Originated          		:							                  					*
 *                                                                             									*
 *  Description         		:  Interface to deal with various SI module						*
 *                                                                            									*
 *                                                                             									*
 ********************************************************************************
 *                                                                             									*
 *  Last Modification  (Ref. PVCS for Modification History)                    						*
 *  -------------------------------------------------------                    			*
 *  $Revision:   1.0  $$Author:   KirtiK  $$Date:   Oct 12 2007   $ 							*
 *                                                                             									*
 ****************************************************************************** */

package com.nds.core.epg.si.event;

import com.nds.core.content.ContentOriginType;
import com.nds.epg.appbase.CloneNotSupportedException;
import com.nds.epg.appbase.EPGUtil;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.IPEventLocator;

/**
 * <p>
 * <code>IPEventLocatorImpl</code> is the implementation of
 * <code>IPEventLocator</code>interface.
 * </p>
 *
 * <p>
 * Locator interface for the IPEvent.
 * </p>
 */
public class IPEventLocatorImpl implements IPEventLocator {

	/*
	 * Represents the content id of IP Event - future use
	 */
	private String contentIdentifier;

	/**
	 * representd locator type.
	 */
	private int locType;

	/*
	 * Represent the locator origin type.
	 */
	private int originType;

	/*
	 * IP Event Catalog ID.
	 */
	private int assetCatalogId;

	/*
	 * IP Event Programe ID.
	 */
	private int assetProgId;

	/*
	 * Group Program ID
	 */
	private int groupProgramId;

	/*
	 * Default constructor.
	 */
	public IPEventLocatorImpl() {
		this.locType = Locator.LOCATOR_TYPE_IP_EVENT;
		this.contentIdentifier = null;
		this.originType = ContentOriginType.REMOTE_NETWORK;
	}

	public IPEventLocatorImpl(final int ipEventCatID, final int ipEventProgID) {
		this.assetCatalogId = ipEventCatID;
		this.assetProgId = ipEventProgID;
		this.locType = Locator.LOCATOR_TYPE_IP_EVENT;
		this.contentIdentifier = null;
		this.originType = ContentOriginType.REMOTE_NETWORK;
	}

	public int getType() {
		return this.locType;
	}

	public int getOrigin() {
		return this.originType;
	}

	public boolean equal(final Locator locator) throws InvalidLocatorException {
		return EPGUtil.compareLocators((Locator) this, locator);
	}

	public boolean compareLocator(final Locator locator)
			throws InvalidLocatorException {
		return equal(locator);
	}

	public Object clone() throws CloneNotSupportedException {
		IPEventLocatorImpl obj = null;
		obj = new IPEventLocatorImpl(assetCatalogId, assetProgId);
		return obj;
	}
	/**
	 * Method returns the Catalog ID from NVRAM PPV History.
	 *
	 * @return integer that indicates the Asset Catalog ID of the Asset.
	 */
	public int getCatalogID() {
		return this.assetCatalogId;
	}

	/**
	 * Method returns the Asset Program ID from PPV History.
	 *
	 * @return integer that indicates the Asset Program ID of the Asset.
	 */
	public int getAssetProgramID() {
		return this.assetProgId;
	}

	/**
	 * Method returns the Asset Program ID in long. This method will map the
	 * asset Id in int to the lower 4 byte of the long. Reason : As from OIG
	 * spec, asset Id is a value of 32 bits and in AppEngine we use ULONG for
	 * that but here in EpgEngine(java) there is no concept of unsigned and
	 * hence the value will be misinterpreted for EPG it is an invalid asset
	 * Id.
	 *
	 * Note : Currently it is handled in EpgEngine(java), later on it will be
	 * moved to Native to get in long.
	 *
	 * @return integer that indicates the Asset Program ID of the Asset.
	 */
	public long getAssetProgramIDEx() {
		final int temp = 0x80000000;
		long assetIdInLong = 0;

		for (int i = 0; i < 32; i++) {
			assetIdInLong = assetIdInLong << 1;
			if (((this.assetProgId << i) & temp) == temp) {
				assetIdInLong = assetIdInLong | 0x0000000000000001l;
			}
		}
		return assetIdInLong;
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

	/*
	 * These Methods is added to update the catalog id and program id in the
	 * IPEventLocator object. Application will set Catalog id to IPEvent object
	 * during download so same will be set to Locator obj as well(Locator is a
	 * member of IPEvent object).This could be done by calling constructor but
	 * new IPEventlocator object will override contentidentifier to null, thus
	 * to update only catalog id or programm id and keep content identifier
	 * unaffected these methods are added and not exposed to application. These
	 * are internal to Engine. These are added to maintain compatibility for both
	 * CMDC and OIG assets
	 */
	public void setCatalogId(final int catalogId) {
		this.assetCatalogId = catalogId;
	}

	public void setProgramId(final int progId) {
		this.assetProgId = progId;
	}
}

