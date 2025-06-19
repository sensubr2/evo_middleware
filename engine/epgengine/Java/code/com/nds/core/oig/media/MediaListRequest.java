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
 *  File Name           :  MediaListRequest.java 								*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class represent the media list request.			*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.media;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGException;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

/**
*Class represent the media information list request.
*/

public class MediaListRequest extends MediaDescListRequest {

	private byte filter;

	/**
	 * Returns byte of List Request
	 * 
	 */
	public byte[] getBytes(){
		final ByteWriter writer = new ByteWriter();
		// Write direction 1 bit and 7 bits RFU
		final int b = direction << 7 & 0x80;
		writer.writeByte((byte) (b | 0x7F));
		// Write classification id
		writer.writeShort((short) getClassificationID());
		// Write laguage code
		writer.writeBytes(getLanguageCode().getBytes(), 3);
		// Write media type
		writer.writeByte((byte) filter);
		// Writer locator data
		if (getLocator() == null) {
			writer.writeByte((byte) 0xE0);
		} else {
			final String locKey = getLocator().getKey();
			writer.writeByte((byte) (locKey.length() | 0xE0));
			writer.writeBytes(locKey.getBytes(), locKey.length());
			if (locKey.length() != 0) {
				writer.writeBytes(getLocator().getLanguageCode().getBytes(), 3);
				writer.writeShort((short) getLocator().getClassificationID());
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
	 * Gives type of request.
	 * 
	 */
	public int getType() {
		return OIGConstants.REQUEST_TYPE_MEDIA_LIST;
	}

	/**
	 * Returns media filter that will be used to filter the response
	 * 
	 * @return Media Filter
	 * @see MediaFilter
	 */
	public byte getFilter() {
		return filter;
	}

	/**
	 * Sets the media filter for the response
	 * 
	 * @param filter
	 *            MediaFilter
	 * @throws OIGException
	 *             Exception will be thrown if the parameter <code>filter</code>
	 *             is null
	 * @see MediaFilter
	 */
	public void setFilter(byte filter) throws OIGException {
		if (filter == -1) {
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);
		}
		this.filter = filter;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
