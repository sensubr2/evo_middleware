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
 *  File Name           :  OfferList.java										*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent list of aasset offer information	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import java.util.Vector;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGResponseList;
import com.nds.core.oig.util.ByteReader;

/**
 * This class holds the list of offers of an Asset.
 * 
 */
public final class OfferList extends OIGResponseList {

	public OfferList(byte[] responseBytes) {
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
		// Read the number of Assets
		final int numElements = reader.readByte();
		if (elements == null) {
			// Initialize the vector
			elements = new Vector(numElements);
		}
		Offer offer = null;
		for (int i = 0; i < numElements; i++) {
			offer = new Offer();
			// Read offer number and set
			int dataRead = reader.readInt();
			offer.setOfferNo(dataRead);
			// Read start time and date
			dataRead = reader.readInt();
			offer.setOfferStartDateTime(dataRead);
			// Read expiry time and date
			dataRead = reader.readInt();
			offer.setOfferExpiryDateTime(dataRead);
			// Read byte that contains IPPV(1 bit), OPPV(1 bit), Free (1) and
			// RFU(4 bits)
			dataRead = reader.readByte();
			final int ippv = (dataRead & 0x80) >>> 7;
			if (ippv == 1) {
				offer.setIPPV(true);
			}
			final int oppv = (dataRead & 0x40) >>> 6;
			if (oppv == 1) {
				offer.setOPPV(true);
			}
			final int free = (dataRead & 0x20) >>> 5;
			if (free == 1) {
				offer.setFree(true);
			}
			final int isSubscribable = (dataRead & 0x10) >>> 4;
			if (isSubscribable == 1) {
				offer.setSubscribable(true);
			}
			// Read description len and decsription
			final int descLen = reader.readInt();
			if (descLen > 0) {
				final byte b[] = new byte[descLen];
				reader.read(b);
				offer.setDescription(new String(b));
			}
			// Read private data len and private data
			final int priLen = reader.readByte();
			if (priLen > 0) {
				final byte b[] = new byte[priLen];
				reader.read(b);
				offer.setPrivateData(b);
			}
			elements.addElement(offer);
		}
	}

	/**
	 * Returns true if the response of the current request is complete else
	 * returns false. Normally if the response is not complete then you should
	 * send the same request again with the last asset as the locator.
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
		return OIGConstants.REQUEST_TYPE_ASSET_OFFER_LIST;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
