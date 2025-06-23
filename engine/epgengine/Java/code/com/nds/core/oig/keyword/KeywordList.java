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
 *  Task/Module Name	:  com.nds.core.oig.Keyword								*
 *  File Name           :  KeywordList.java 									*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class represents list of keyword objects .		*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.keyword;

import java.util.Vector;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGResponseList;
import com.nds.core.oig.util.ByteReader;

/**
 * This class holds list of Keyword objects.
 * 
 */
public final class KeywordList extends OIGResponseList {

	public KeywordList(byte[] responseBytes) {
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
		// Number of keywords in the response
		final int numOfKeywords = reader.readByte();
		if (numOfKeywords > 0) {
			elements = new Vector(numOfKeywords);
		}
		for (int i = 0; i < numOfKeywords; i++) {
			// Create keyword object
			final Keyword obj = new Keyword();
			// Get length of keyword
			final int keyLen = reader.readByte() & 0x7F;
			// Read kwyword bytes
			byte[] b = new byte[keyLen];
			reader.read(b);
			// Creating keyword from bytes
			final String keyword = new String(b);
			// Set the keyword to object
			obj.setKeyword(keyword);
			// Get length of private data
			final int priLen = reader.readByte();
			// if it is > 0 then read bytes and set private data to object.
			if (priLen > 0) {
				b = new byte[priLen];
				reader.read(b);
				obj.setPrivateData(b);
			}
			// Add keyword object to list
			elements.addElement(obj);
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
		return OIGConstants.REQUEST_TYPE_KEYWORD_LIST;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
