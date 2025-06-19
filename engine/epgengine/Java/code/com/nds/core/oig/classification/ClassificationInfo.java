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
 *  File Name           :  ClassificationInfo.java 						       	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent classification information		*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.classification;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.Response;
import com.nds.core.oig.util.ByteReader;

/**
 * 
 * This class represents Classification information.
 * 
 */
public final class ClassificationInfo implements Response {
	// To hold the response state
	private boolean isResponseComplete;

	// 16-bit classification identifier.
	private short classificationId;

	// Identifies the classification category type.
	private byte categoryType;

	// Parental rating level of the event.
	private byte parentalRating;

	// Classification name string.
	private String name;

	// Classification description string.
	private String description;

	// Private data
	private byte[] privateData;

	public ClassificationInfo(byte[] responseBytes) {
		parse(responseBytes);
	}

	private void parse(byte[] data) {
		final ByteReader reader = new ByteReader(data, 0);
		// Get whether response is complete(1) or incomplete(0).
		int response = reader.readByte();
		// Extract the first bit of the response. 0x80 is equivalent to 1000
		// 0000.
		response = (byte) ((response & 0x80) >>> 7);
		// If first bit is set that indicates that request is completed else
		// incomplete.
		isResponseComplete = response == 1 ? true : false;
		// Read classification id and set
		setClassificationID(reader.readShort());
		// Read categoty type and set
		setCategoryType(reader.readByte());
		// Read parental rating and set
		setParentalRating(reader.readByte());
		// Read name length. If it is > 0 then read name and set it
		int len = reader.readByte();
		if (len > 0) {
			final byte b[] = new byte[len];
			reader.read(b);
			setName(new String(b));
		}
		// Read description length. If it is > 0 then read description and set
		// it
		len = reader.readShort();
		if (len > 0) {
			final byte b[] = new byte[len];
			reader.read(b);
			setDescription(new String(b));
		}
		// Read private data length. If it is > 0 then read private data and set
		// it
		len = reader.readByte();
		if (len > 0) {
			final byte b[] = new byte[len];
			reader.read(b);
			setPrivateData(b);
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
		return isResponseComplete;
	}

	/**
	 * Returns category type.
	 * 
	 * @see com.nds.core.oig.classification.CategoryFilter
	 * @return
	 */
	public byte getCategoryType() {
		return categoryType;
	}

	/**
	 * Sets the category type.
	 * 
	 * @see com.nds.core.oig.classification.CategoryFilter
	 * @param categoryType
	 */
	void setCategoryType(byte categoryType) {
		this.categoryType = categoryType;
	}

	/**
	 * Returns classification id.
	 * 
	 * @return
	 */
	public short getClassificationID() {
		return classificationId;
	}

	/**
	 * Sets classification id.
	 * 
	 * @param classificationId
	 */
	void setClassificationID(short classificationId) {
		this.classificationId = classificationId;
	}

	/**
	 * Returns description of the classification.
	 * 
	 * @return
	 */
	public String getDescription() {
		return description;
	}

	/**
	 * Sets description of the classification.
	 * 
	 * @param description
	 */
	private void setDescription(String description) {
		this.description = description;
	}

	/**
	 * Returns name of the classification.
	 * 
	 * @return
	 */
	public String getName() {
		return name;
	}

	/**
	 * Sets the name of the classification.
	 * 
	 * @param name
	 */
	private void setName(String name) {
		this.name = name;
	}

	/**
	 * Returns parental rating value of the classification.
	 * 
	 * @return
	 */
	public byte getParentalRating() {
		return parentalRating;
	}

	/**
	 * Sets parental rating value of the classification.
	 * 
	 * @param parentalRating
	 */
	private void setParentalRating(byte parentalRating) {
		this.parentalRating = parentalRating;
	}

	/**
	 * Returns private data of the classification.
	 * 
	 * @return
	 */
	public byte[] getPrivateData() {
		return privateData;
	}

	/**
	 * Sets private data of the classification.
	 * 
	 * @param privateData
	 */
	private void setPrivateData(byte[] privateData) {
		this.privateData = privateData;
	}

	/**
	 * Return response Type.
	 */
	public int getType() {
		return OIGConstants.REQUEST_TYPE_CLASSIFICATION_INFO;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
