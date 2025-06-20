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
 *  Task/Module Name	:  com.nds.core.oig.Media								*
 *  File Name           :  MediaDescListRequest.java 							*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class represent the media list request.			*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.media;

import com.nds.core.oig.ListRequest;
import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

/**
*<p>
*It is the list of media description object for an asset.
*</p>
**/
public class MediaDescListRequest extends ListRequest {
	private int mediaClassificationId;

	private Media locator;

	public Media getLocator() {
		return locator;
	}

	/**
	 * Sets the locator to seed the data.
	 * 
	 * @param locator
	 *            Media locator
	 */
	public void setLocator(Media locator) {
		this.locator = locator;
	}

	/**
	 * Returns Media classification identifier.
	 * 
	 * @return Media classification identifier
	 */
	public int getClassificationID() {
		return mediaClassificationId;
	}

	/**
	 * Sets Media classification identifier, used to filter the media responses
	 * to those that match with this classification. If zero, then match on all
	 * classifications.
	 * 
	 * @param mediaClassificationId
	 */
	public void setClassificationID(int mediaClassificationId) {
		this.mediaClassificationId = mediaClassificationId;
	}

	public byte[] getBytes() {
		final ByteWriter writer = new ByteWriter();
		// Write classification id
		writer.writeShort((short) mediaClassificationId);
		// Write laguage code
		writer.writeBytes(getLanguageCode().getBytes(), 3);
		// Writer locator data
		if (locator == null) {
			writer.writeByte((byte) 0xE0);
		} else {
			final String locKey = locator.getKey();
			writer.writeByte((byte) (locKey.length() | 0xE0));
			writer.writeBytes(locKey.getBytes(), locKey.length());
			if (locKey.length() != 0) {
				writer.writeBytes(locator.getLanguageCode().getBytes(), 3);
				writer.writeShort((short) locator.getClassificationID());
			}
		}
		// Writer skip count
		writer.writeByte((byte) getSkipCount());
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
		final byte[] bytes = writer.getBytes();
		writer.close();
		return bytes;
	}

	/**
	 * Resets all attributes to default.
	 */
	public void reset() {
		mediaClassificationId = 0;
		locator = null;
		privateData = null;
	}

	public int getType() {
		return OIGConstants.REQUEST_TYPE_MEDIA_DESC_LIST;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
