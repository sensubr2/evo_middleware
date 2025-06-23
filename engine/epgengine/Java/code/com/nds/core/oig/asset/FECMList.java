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
 *  File Name           :  FECMList.java		 								*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent assets FECM list	 			   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import java.util.Vector;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGResponseList;
import com.nds.core.oig.util.ByteReader;

/**
 * This class holds list of AssetFECM objects.
 * 
 */
final class FECMList extends OIGResponseList {

	public FECMList(byte[] responseBytes) {
		parse(responseBytes);
	}

	// location id
	private String location;

	public String getLocation() {
		return location;
	}

	/**
	 * <P>
	 * Parses List from Response
	 * </P>
	 */
	private void parse(byte[] requestBytes) {
		final ByteReader reader = new ByteReader(requestBytes, 0);
		// Get whether response is complete(1) or incomplete(0).
		final int readData = reader.readShort();
		// Extract the first bit of the response. 0x8000 is equivalent to 1000
		// 0000 0000 0000.
		final int response = (byte) ((readData & 0x8000) >>> 15);
		// If first bit is set that indicates that request is completed else
		// incomplete.
		responseComplete = response == 1 ? true : false;
		// the last 10 bits represent Physical content id/location
		final short contentIdLen = (short) (readData & 0x03FF);
		if (contentIdLen > 0) {
			final byte[] b = new byte[contentIdLen];
			reader.read(b);
			location = new String(b);
		}
		/*
		 * // Get location length int len = readData & 0xFF; if (len > 0) { byte
		 * b[] = new byte[len]; reader.read(b); list.setLocation(new String(b)); }
		 */
		int len;
		// Read the number of Assets
		final int numElements = reader.readByte();
		if (elements == null) {
			// Initialize the vector
			elements = new Vector(numElements);
		}
		FECM fecm = null;
		for (int i = 0; i < numElements; i++) {
			fecm = new FECM();
			fecm.setOfferNumber(reader.readInt());
			// Get payload length
			len = reader.readByte();
			if (len > 0) {
				final byte b[] = new byte[len];
				reader.read(b);
				fecm.setPayLoad(b);
			}
			// Read private data len and private data
			final int priLen = reader.readInt();
			if (priLen > 0) {
				final byte b[] = new byte[priLen];
				reader.read(b);
				fecm.setPrivateData(b);
			}
			elements.addElement(fecm);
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
		return OIGConstants.REQUEST_TYPE_ASSET_FECM_EX;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
