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
 *  File Name           :  ClassificationList.java 								*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent classification information request*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.classification;

import java.util.Vector;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGResponseList;
import com.nds.core.oig.util.ByteReader;

/**
 * This class holds the list of Classifications.
 * 
 */
public final class ClassificationList extends OIGResponseList {
	public ClassificationList(byte[] responseBytes) {
		parse(responseBytes);
	}

	private void parse(byte[] requestBytes) {
		// System.out.println("ClassificationList.parse() requestBytes = "+requestBytes.length);
		final ByteReader reader = new ByteReader(requestBytes, 0);
		// Get whether response is complete(1) or incomplete(0).
		int response = reader.readByte();
		// Extract the first bit of the response. 0x80 is equivalent to 1000
		// 0000.
		response = (byte) ((response & 0x80) >>> 7);
		// If first bit is set that indicates that request is completed else
		// incomplete.
		responseComplete = response == 1 ? true : false;
		// Read the number of classifications
		final int numClassifications = reader.readByte();
		if (elements == null) {
			// Initialize the vector
			elements = new Vector(numClassifications);
		}
		Classification classification;
		//System.out.println("************************ numClassifications=" + numClassifications);
		for (int i = 0; i < numClassifications; i++) {
			classification = new Classification();
			// Read and set the Classfication ID
			classification.setID(reader.readShort());
			//System.out.println("************************ new classification id="+classification.getID());
			// Read and set the Category type
			classification.setType(getCategoryType(reader.readByte()));
			// Read and set the Order number
			classification.setOrderNumber(reader.readByte());
			// Read and set the Parental rating value
			classification.setParentalRating(reader.readByte());
			// Reading the name length and name and setting the name
			int length = reader.readByte();
			if (length > 0) {
				final byte[] strData = new byte[length];
				reader.read(strData);
				classification.setName(new String(strData));
			}
			// Read the description length and descritpion set the description
			length = reader.readShort();
			if (length > 0) {
				final byte[] strData = new byte[length];
				reader.read(strData);
				classification.setDescription(new String(strData));
			}
			//            System.out.println("************************ new classification desc="+classification.getDescription());
			// Read the parivate data length and private data and set the
			// private data
			length = reader.readByte();
			if (length > 0) {
				final byte b[] = new byte[length];
				reader.read(b);
				classification.setPrivateData(b);
			}
			elements.addElement((Classification) classification);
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
		return OIGConstants.REQUEST_TYPE_CLASSIFICATION_LIST;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
