//[FEATURE_IP_OIG_CLIENT_START]//

/*******************************************************************************
 *
 * Copyright (c) 2005 - 2007 : NDS India Ltd
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this document is vested in NDS India Ltd. without whose
 * prior written permission its contents must not be published, adapted or
 * reproduced in any form or disclosed or issued to any third party.
 *
 ******************************************************************************/
package com.nds.core.oig.media;

import java.util.Vector;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGResponseList;
import com.nds.core.oig.util.ByteReader;


/**
*List of media extended information objects.
**/
public final class MediaListEx extends OIGResponseList {
	
	public MediaListEx(byte[] responseBytes){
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
			final MediaInfoEx mediaEx = new MediaInfoEx();
			// Read media key len
			final byte mediaKeyLen = (byte) (reader.readByte() & 0X1F);
			// If media key length is > 0 then read media key and set it
			if (mediaKeyLen > 0) {
				final byte[] b = new byte[mediaKeyLen];
				reader.read(b);
				mediaEx.setKey(new String(b));
			}
			// Read language code
			byte[] b = new byte[3];
			reader.read(b);
			mediaEx.setLanguageCode(new String(b));
			// Read classification id and set it
			mediaEx.setClassificationID(reader.readShort());
			// Read media type and set
			final byte type = reader.readByte();
			// If type is 'R' - related media
			// else presentation media
			if (type == 'R') {
				mediaEx.setType(OIGConstants.MEDIA_FILTER_RELATED);
			} else if (type == 'P') {
				mediaEx.setType(OIGConstants.MEDIA_FILTER_PRESENTATION);
			}
			
			// Read uri length and uri
			
			final byte numOfURI = reader.readByte();
//			String uri[] = new String[numOfURI];
			final Vector uriList = new Vector(numOfURI);
			int uriLen = 0;
			for(int count=0; count<numOfURI; count++){
				uriLen = reader.readShort() & 0x3FF;
				b = new byte[uriLen];
				reader.read(b);
				uriList.addElement(new String(b));
				mediaEx.setURIList(uriList);
			}
			
			// Read media sub type and set it
			final byte subType = (byte) (reader.readByte() & 0x7F);
			mediaEx.setSubType(subType);
			// Read MIME type length and MIME type
			final byte mimeLen = reader.readByte();
			if (mimeLen > 0) {
				b = new byte[mimeLen];
				reader.read(b);
				mediaEx.setMimeType(new String(b));
			}
			//Reading the parental Rating.
			mediaEx.setParentalRating(reader.readByte());
			// Get length of private data
			final int priLen = reader.readShort();
			// if it is > 0 then read bytes and set private data to object.
			if (priLen > 0) {
				b = new byte[priLen];
				reader.read(b);
				mediaEx.setPrivateData(b);
			}
			elements.addElement(mediaEx);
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
		return OIGConstants.REQUEST_TYPE_MEDIA_EX_LIST;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
