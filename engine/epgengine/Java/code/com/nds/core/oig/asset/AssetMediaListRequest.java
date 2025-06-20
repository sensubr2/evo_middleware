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
 *  File Name           :  AssetMediaListRequest.java 					      	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to create AssetMediaListRequest			   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

/**
 * This class holds the attributes that are required to form asset media list
 * request to OIG server.
 * 
 */
public final class AssetMediaListRequest extends AssetMediaDescListRequest {
	private byte mediaType;

	/**
	 * Constructs the Asset Media List request object for the given
	 * <code>assetId</code>
	 * 
	 * @param assetId
	 *            Asset Id for which media list is required.
	 */
	public AssetMediaListRequest(int assetId) {
		super(assetId);
	}

	/**
	 * Resets all attributes to default.
	 */
	public void reset() {
		super.reset();
		mediaType = OIGConstants.MEDIA_FILTER_ALL;
	}

	public byte[] getBytes() {
		final ByteWriter writer = new ByteWriter();
		// Write asset id
		writer.writeInt(assetId);
		// Write classification id
		writer.writeShort((short) getClassificationID());
		// Write media type filter
		writer.writeByte((byte) mediaType);
		// Write laguage code
		writer.writeBytes(getLanguageCode().getBytes(), 3);
		// Writer locator data
		if (getLocator() == null) {
			writer.writeByte((byte) 0);
		} else {
			final String locKey = getLocator().getKey();
			writer.writeByte((byte) (locKey.length() & 0x1F));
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
	 * <p>
	 * Gets the media type filter.
	 * </p>
	 * 
	 * <pre>
	 *                 ALL - no filter
	 *                 RELATED - Related media
	 *                 PRESENTATION - Presentation media
	 * </pre>
	 * 
	 * @see MediaFilter
	 * @return Media type filter
	 */
	public byte getMediaType() {
		return mediaType;
	}

	/**
	 * <p>
	 * Sets the media type filter
	 * <p>
	 * 
	 * 0 - no filter<br>
	 * 1 - Related media<br>
	 * 2 - Presentation media<br>
	 * 
	 * @param mediaType
	 */
	public void setMediaType(byte mediaType) {
		this.mediaType = mediaType;
	}

	public int getType() {
		return OIGConstants.REQUEST_TYPE_ASSET_MEDIA_LIST;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
