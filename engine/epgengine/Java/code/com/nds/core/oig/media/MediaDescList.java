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
 *  File Name           :  MediaDescList.java 									*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class holds the Asset media objects of	 		* 	
 *  						an asset.											*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.media;

import java.util.Vector;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGResponseList;
import com.nds.core.oig.util.ByteReader;

/**
 * 
 * This class holds list of <code>AssetMediaDesc</code> objects of an Asset.
 * 
 */
public final class MediaDescList extends OIGResponseList {

	public MediaDescList(byte[] responseBytes) {
		parse(responseBytes);
	}

	private void parse(byte[] requestBytes) {
		final ByteReader reader = new ByteReader(requestBytes, 0);
		// Get whether response is complete(1) or incomplete(0).
		byte response = reader.readByte();
		// Extract the first bit of the response. 0x80 is equivalent to 1000
		// 0000.
		response = (byte) ((response & 0x80) >>> 7);
		// If first bit is set that indicates that request is completed else
		// incomplete.
		responseComplete = response == 1 ? true : false;
		// Read the number of media entries
		final byte numOfMedia = reader.readByte();
		if (numOfMedia > 0) {
			elements = new Vector(numOfMedia);
		}
		for (int i = 0; i < numOfMedia; i++) {
			final MediaDesc media = new MediaDesc();
			// Read media key len
			final byte mediaKeyLen = (byte) (reader.readByte() & 0X1F);
			// If media key length is > 0 then read media key and set it
			if (mediaKeyLen > 0) {
				final byte[] b = new byte[mediaKeyLen];
				reader.read(b);
				media.setKey(new String(b));
			}
			// Read language code
			byte[] b = new byte[3];
			reader.read(b);
			media.setLanguageCode(new String(b));
			// Read classification id and set it
			media.setClassificationID(reader.readShort());
			// Get length of promotional text and read promo text also if len >
			// 0
			final int promoTextLen = reader.readShort();
			// if it is > 0 then read bytes and set private data to object.
			if (promoTextLen > 0) {
				b = new byte[promoTextLen];
				reader.read(b);
				media.setPromotionalText(new String(b));
			}

			// Get length of private data
			final int priLen = reader.readByte();
			// if it is > 0 then read bytes and set private data to object.
			if (priLen > 0) {
				b = new byte[priLen];
				reader.read(b);
				media.setPrivateData(b);
			}
			elements.addElement(media);
		}
	}

	/**
	 * Returns true if the response of the current request is complete else
	 * returns false. Normally if the response is not complete then you should
	 * send the same request again with the last classification as the locator.
	 * 
	 * @return response state
	 */
	public boolean isResponseComplete() {
		return responseComplete;
	}

	/**
	 * Returns the type of response.
	 */
	public int getType() {
		return OIGConstants.REQUEST_TYPE_MEDIA_DESC_LIST;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
