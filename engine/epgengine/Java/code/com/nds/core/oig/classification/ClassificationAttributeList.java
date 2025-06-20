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
 *  Task/Module Name	:  com.nds.core.oig.Classification						*
 *  File Name           :  ClassificationAttributeList.java 			       	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent list of classification attribute.	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.classification;

import java.util.Vector;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGResponseList;
import com.nds.core.oig.util.ByteReader;

/**
 * This class holds the list of Classification Attributes
 * 
 */
public final class ClassificationAttributeList extends OIGResponseList {

	/**
	 * ClassificationAttributes are for future use.
	 * 
	 * @param responseBytes
	 */
	public ClassificationAttributeList(byte[] responseBytes) {
		parse(responseBytes);
	}

	public boolean isResponseComplete() {
		return responseComplete;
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
		// Read the number of attribute classifications
		final int numOfAttributes = reader.readByte();
		elements = new Vector(numOfAttributes);
		ClassificationAttribute attribute;
		for (int i = 0; i < numOfAttributes; i++) {
			attribute = new ClassificationAttribute();
			// Read and set the Classfication attribute type
			attribute.setType(getCategoryType(reader.readByte()));
			// Read and set the Category type
			attribute.setID(reader.readShort());
			// Reading the key length and key and setting the name
			int length = reader.readByte();
			if (length > 0) {
				final byte[] strData = new byte[length];
				reader.read(strData);
				attribute.setKey(new String(strData));
			}
			// Read the value length and value and set the value
			// And (&) with 0x7F because first bit is reserved and set to 1
			length = reader.readByte() & 0x7F;
			if (length > 0) {
				final byte[] strData = new byte[length];
				reader.read(strData);
				attribute.setValue(new String(strData));
			}
			// Read the parivate data length and private data and set the
			// private data
			length = reader.readByte();
			if (length > 0) {
				final byte b[] = new byte[length];
				reader.read(b);
				attribute.setPrivateData(b);
			}
			elements.addElement(attribute);
		}
	}

	private static byte getCategoryType(int val) {
		switch (val) {
		case OIGConstants.CLASSIFICATION_TYPE_GENRE:
		case OIGConstants.CLASSIFICATION_TYPE_ATOZ:
		case OIGConstants.CLASSIFICATION_TYPE_CONTENT_TYPE:
		case OIGConstants.CLASSIFICATION_TYPE_CREDITS:
		case OIGConstants.CLASSIFICATION_TYPE_EDITORIALLY_CONTROLLED:
		case OIGConstants.CLASSIFICATION_TYPE_LABEL:
		case OIGConstants.CLASSIFICATION_TYPE_MEDIA:
		case OIGConstants.CLASSIFICATION_TYPE_PARENTAL_RATING:
		case OIGConstants.CLASSIFICATION_TYPE_RANK:
		case OIGConstants.CLASSIFICATION_TYPE_RANKING:
			return (byte) val;
		default:
			break;
		}
		return -1;
	}

	/**
	 * Returns the type of response.
	 */
	public int getType() {
		return OIGConstants.REQUEST_TYPE_CLASSIFICATION_ATTRIBUTE_LIST;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
