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
 *  File Name           :  ProviderListRequest.java								*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represen List of aasset Provider info		*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.ListRequest;
import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGException;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

/**
 * This class holds the attributes that are required to form request to get the
 * list of providers based on supplied catalogue identifier data.
 * 
 */
public final class ProviderListRequest extends ListRequest {
	private String locatorName;

	public byte[] getBytes() throws OIGException {
		final ByteWriter writer = new ByteWriter();
		// Write catalogue id
		writer.writeShort(getCatalogueID());
		// Write language code
		writer.writeBytes(getLanguageCode().getBytes(), 3);
		// direction. Should be first bit. So left shift seven bits.
		byte b = (byte) (direction << 7 & 0x80);
		// Set second bit to 1 (rfu)
		// Renjith- second bit is nolonger rfu
		// b |= 0x40;
		if (locatorName != null && locatorName.length() > 0) {
			b |= locatorName.length();
			writer.writeByte(b);
			writer.writeBytes(locatorName.getBytes(), locatorName.length());
		} else {
			writer.writeByte(b);
		}
		writer.writeByte((byte) skipCount);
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

	public int getType() {
		return OIGConstants.REQUEST_TYPE_PROVIDER_LIST;
	}

	/**
	 * Returns locator provider name.
	 * 
	 * @return locator provider name.
	 */
	public String getLocatorName() {
		return locatorName;
	}

	/**
	 * Sets the locator provider name to use to seed response data.
	 * 
	 * @param locatorName
	 *            locator provider name.
	 */
	public void setLocatorName(String locatorName) {
		this.locatorName = locatorName;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
