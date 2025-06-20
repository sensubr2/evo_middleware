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
 *  Task/Module Name	:  com.nds.core.oig.asset								*
 *  File Name           :  ExtendedInfo.java		 				 	     	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent extended info for asset		   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.util.ByteReader;

/**
 * This class holds the extended information of an asset.
 * 
 */
public final class ExtendedInfo extends Info {
	// The asset provider identifier
	private String providerId;

	// The asset asset identifier
	private String assetId;

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	public ExtendedInfo(byte[] requestData) {
		parse(requestData);
	}

	/**
	 * @return asset id
	 */
	public String getId() {
		return assetId;
	}

	/**
	 * Sets the asset id
	 * 
	 * @param assetId
	 */
	void setId(String assetId) {
		this.assetId = assetId;
	}

	/**
	 * Returns asset provider identifier
	 * 
	 * @return
	 */
	public String getProviderId() {
		return providerId;
	}

	/**
	 * Sets asset provider identifier
	 * 
	 * @param providerId
	 */
	void setProviderId(String providerId) {
		this.providerId = providerId;
	}

	private void parse(byte[] data) {
		final ByteReader reader = new ByteReader(data, 0);
		// Get whether response is complete(1) or incomplete(0).
		int response = reader.readByte();
		// Extract the first bit of the response. 0x80 is equivalent to 1000
		// 0000.
		response = (response & 0x80) >>> 7;
		// If first bit is set that indicates that request is completed else
		// incomplete.
		final boolean responseComplete = response == 1 ? true : false;
		setResponseComplete(responseComplete);
		// 2 bits RFU and 6 bits Provider Id length
		final int providerIdLen = reader.readByte() & 0x3F;
		// If provider id length is > 0 then read provider id
		if (providerIdLen > 0) {
			final byte b[] = new byte[providerIdLen];
			reader.read(b);
			setProviderId(new String(b));
		}
		// 3 bits RFU and 5 bits asset id length
		final int assetIdLen = reader.readByte() & 0x1F;
		// If asset id length is > 0 then read asset id
		if (assetIdLen > 0) {
			final byte b[] = new byte[assetIdLen];
			reader.read(b);
			setId(new String(b));
		}
		// Read duration
		setDuration(reader.readInt());
		// Read description length
		final int descLen = reader.readShort();
		// If description length is > 0 then read description
		if (descLen > 0) {
			final byte b[] = new byte[descLen];
			reader.read(b);
			setDescription(new String(b));
		}
		// Read marketing message length
		final int mktMesLen = reader.readShort();
		// If marketing message length is > 0 then read marketing message
		if (mktMesLen > 0) {
			final byte b[] = new byte[mktMesLen];
			reader.read(b);
			setMarketingMessage(new String(b));
		}
		// Get length of private data
		final int priLen = reader.readByte();
		// if it is > 0 then read bytes and set private data to object.
		if (priLen > 0) {
			final byte b[] = new byte[priLen];
			reader.read(b);
			setPrivateData(b);
		}
	}

	/**
	 * Return request Type.
	 */
	public int getType() {
		return OIGConstants.REQUEST_TYPE_ASSET_EXINFO;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
