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
 *  File Name           :  DeliveryList.java		 					      	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent DeliveryInfo  response list	   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import java.util.Vector;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGResponseList;
import com.nds.core.oig.util.ByteReader;

/**
 * This class holds the list of delivery info's of an asset.
 * 
 * 
 */
public final class DeliveryList extends OIGResponseList {
	// To hold the response state
	public DeliveryList(byte[] responseBytes) {
		parse(responseBytes);
	}

	private void parse(byte[] requestBytes) {
		final ByteReader reader = new ByteReader(requestBytes, 0);
		// Get whether response is complete(1) or incomplete(0).
		int response = reader.readByte();
		// Extract the first bit of the response. 0x80 is equivalent to 1000
		// 0000.
		response = (response & 0x80) >>> 7;
		// If first bit is set that indicates that request is completed else
		// incomplete.
		responseComplete = response == 1 ? true : false;
		// Number of asset delinvery info in the response
		final int numElements = reader.readByte();
		if (numElements > 0) {
			elements = new Vector(numElements);
		}
		for (int i = 0; i < numElements; i++) {
			// Create asset delivery info object
			final DeliveryInfo info = new DeliveryInfo();
			// Read uri len and uri and set it
			final int uriLen = reader.readShort() & 0x3FF;
			if (uriLen > 0) {
				final byte b[] = new byte[uriLen];
				reader.read(b);
				info.setURI(new String(b));
			}
			final int priLen = reader.readByte();
			if (priLen > 0) {
				final byte b[] = new byte[priLen];
				reader.read(b);
				info.setPrivateData(b);
			}
			elements.addElement(info);
		}
	}

	/**
	 * Returns true if the response of the current request is complete else
	 * returns false. Normally if the response is not complete then you should
	 * send the same request again with the last Credit as the locator.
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
		return OIGConstants.REQUEST_TYPE_ASSET_DELINFO;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
