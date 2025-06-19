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
 *  File Name           :  AssetMediaDescListRequest.java 				      	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to create AssetMediaDescListRequest.		   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.media.MediaDescListRequest;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

/**
 * This class holds the attributes that are required to form asset media desc
 * list request to OIG server.
 * 
 */
public class AssetMediaDescListRequest extends MediaDescListRequest {
	// Asset programme identifier
	int assetId;

	/**
	 * Constructs the Asset Media Desc List request object for the given
	 * <code>assetId</code>
	 * 
	 * @param assetId
	 *            Asset Id for which media list is required.
	 */
	public AssetMediaDescListRequest(int assetId) {
		this.assetId = assetId;
	}

	/**
	 * Resets all attributes to default.
	 * 
	 */
	public void reset() {
		super.reset();
		assetId = 0;
	}

	public byte[] getBytes() {
		final ByteWriter writer = new ByteWriter();
		// Write asset id
		writer.writeInt(assetId);
		// Write classification id
		writer.writeShort((short) getClassificationID());
		// Write laguage code
		writer.writeBytes(getLanguageCode().getBytes(), 3);
		// Writer locator data
		if (getLocator() == null) {
			writer.writeByte((byte) 0);
		} else {
			final String locKey = getLocator().getKey();
			writer.writeByte((byte) (locKey.length() | 0x1F));
			writer.writeBytes(locKey.getBytes(), locKey.length());
			writer.writeBytes(getLocator().getLanguageCode().getBytes(), 3);
			writer.writeShort((short) getLocator().getClassificationID());
		}
		// Writer count
		writer.writeByte((byte) getCount());
		// write private data length and private data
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
	 * Returns asset programme identifier
	 * 
	 * @return asset id
	 */
	public int getID() {
		return assetId;
	}

	/**
	 * Sets asset programme identifier
	 * 
	 * @param assetId
	 */
	public void setID(int assetId) {
		this.assetId = assetId;
	}

	public int getType() {
		return OIGConstants.REQUEST_TYPE_ASSET_MEDIA_DESC_LIST;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
