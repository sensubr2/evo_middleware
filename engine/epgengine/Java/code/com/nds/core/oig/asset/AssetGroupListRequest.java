/*******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name		:  VMEngine                         					*
 *  Task/Module Name	:  com.nds.core.oi.asset								*
 *  File Name           :  AssetGroupListRequest.java       	       	        *
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to for OIG asset group list request		   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.ListRequest;
import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

/**
 * 
 * This class holds the attributes that are required to form group asset list
 * request to OIG server.
 * 
 */
public final class AssetGroupListRequest extends ListRequest {
	// Group programme Id
	private int groupProgrammeId;

	// Locator id
	private int locatorId;

	// The currency code to use for asset price information
	private int currencyCode = 1;

	/**
	 * Constructs the Group Asset List request object for the given
	 * <code>groupProgrammeId</code>
	 * 
	 * @param groupProgrammeId
	 */
	public AssetGroupListRequest(int groupProgrammeId) {
		this.groupProgrammeId = groupProgrammeId;
	}

	/**
	 * This method will set all attributes to default.
	 * 
	 * <pre>
	 *      direction = 0 
	 *      groupProgrammeId = 0
	 *      locatorId = 0 
	 *      skipCount = 0 
	 *      count = Sets count to OIGConstants.COUNT
	 *      privatedata = null
	 * <br>
	 * </pre>
	 */
	public void reset() {
		groupProgrammeId = 0;
		locatorId = 0;
		direction = OIGConstants.FETCH_DIRECTION_FORWARD;
		skipCount = 0;
		privateData = null;
	}

	/**
	 * Returns group programme id.
	 * 
	 * @return group programme id
	 */
	public int getProgrammeID() {
		return groupProgrammeId;
	}

	/**
	 * Sets Group programme identifier for which sub assets are required.
	 * 
	 * @param groupProgrammeId
	 */
	public void setProgrammeId(int groupProgrammeId) {
		this.groupProgrammeId = groupProgrammeId;
	}

	/**
	 * Returns locator id that will be used as seed.
	 * 
	 * @return locator id
	 */
	public int getLocatorID() {
		return locatorId;
	}

	/**
	 * Sets the Locator programme identifier – used to seed response data. If 0
	 * then locator is first asset within group. If loc_programme_id is not
	 * found then locator is the first asset within group.
	 * 
	 * @param locatorId
	 */
	public void setLocatorID(int locatorId) {
		this.locatorId = locatorId;
	}

	public byte[] getBytes() {
		final ByteWriter writer = new ByteWriter();
		// Write direction(1 bti MSB) and 7 bits RFU
		// 7F = 0111 1111
		writer.write3ByteInt(getDirection() << 7 | 0x7F);
		// Write group id
		writer.writeInt(groupProgrammeId);
		// Write currency code
		writer.writeShort((short) currencyCode);
		// Write parental rating
		writer.writeByte((byte) getParentalRatingValue());
		// Write language code
		writer.writeBytes(getLanguageCode().getBytes(), 3);
		// Write skip count
		writer.writeByte((byte) getSkipCount());
		// Write count
		writer.writeByte((byte) getCount());
		// write private data length and private data
		final byte[] privateData = getPrivateData();
		if (privateData != null && privateData.length > 0) {
			writer.writeByte((byte) privateData.length);
			writer.writeBytes(privateData, privateData.length);
		} else {
			writer.writeByte((byte) 0);
		}
		Util.padIfRequired(writer, OIGConstants.REQUEST_SIZE_MULTIPLIER);
		final byte bytes[] = writer.getBytes();
		writer.close();
		return bytes;
	}

	/**
	 * Returns the currency code used for asset price information.
	 * 
	 * @return currency code
	 */
	public int getCurrencyCode() {
		return currencyCode;
	}

	/**
	 * Sets the currency code to use for asset price information.
	 * 
	 * @param currencyCode
	 */
	public void setCurrencyCode(int currencyCode) {
		this.currencyCode = currencyCode;
	}

	public int getType() {
		return OIGConstants.REQUEST_TYPE_GROUP_ASSET_LIST;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
