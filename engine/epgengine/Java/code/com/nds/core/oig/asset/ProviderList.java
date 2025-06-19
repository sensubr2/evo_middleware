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
 *  File Name           :  Providerist.java										*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represen List of aasset Provider info		*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import java.util.Vector;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGResponseList;
import com.nds.core.oig.util.ByteReader;

/**
 * This class holds the list of provider objects.
 * 
 */
public final class ProviderList extends OIGResponseList {

	public ProviderList(byte[] responseBytes) {
		parse(responseBytes);
	}

	private void parse(byte[] requestBytes) {
		final ByteReader reader = new ByteReader(requestBytes, 0);
		// Get whether response is complete(1) or incomplete(0).
		int response = reader.readByte();
		// Extract the first bit of the response. 0x80 is equivalent to 1000
		// 0000.
		response = (byte) ((response & 0x80) >>> 7);
		// If first bit is set that indicates that request is completed else
		// incomplete.
		responseComplete = response == 1 ? true : false;
		// Read the number of provider entries that are received
		final int numEntries = reader.readByte();
		if (elements == null) {
			// Initialize the vector
			elements = new Vector(numEntries);
		}
		ProviderInfo info;
		for (int i = 0; i < numEntries; i++) {
			info = new ProviderInfo();
			// Read provider id len and provider id (last 6 bits is len)
			int length = reader.readByte() & 0x3F;
			if (length > 0) {
				final byte[] strData = new byte[length];
				reader.read(strData);
				info.setProviderId(new String(strData));
			}
			// Read provider name len and provider name (last 7 bits is len)
			// length = reader.readByte() & 0x5F;
			length = reader.readByte() & 0x7F;
			if (length > 0) {
				final byte[] strData = new byte[length];
				reader.read(strData);
				info.setProviderName(new String(strData));
			}
			// Read provider description len and provider description
			length = reader.readShort();
			if (length > 0) {
				final byte[] strData = new byte[length];
				reader.read(strData);
				info.setProviderDescription(new String(strData));
			}
			// Read the parivate data length and private data and set the
			// private data
			length = reader.readByte();
			if (length > 0) {
				final byte b[] = new byte[length];
				reader.read(b);
				info.setPrivateData(b);
			}
			elements.addElement(info);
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
		return OIGConstants.REQUEST_TYPE_PROVIDER_LIST;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
