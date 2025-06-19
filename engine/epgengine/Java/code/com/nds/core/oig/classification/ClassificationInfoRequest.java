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
 *  File Name           :  ClassificationInfoRequest.java 						*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent classification information request*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.classification;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGException;
import com.nds.core.oig.Request;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

/**
 * 
 * This class holds the attributes that are required to form classification info
 * request to OIG server.
 * 
 */
public final class ClassificationInfoRequest extends Request {

	private String classificationKey;

	/**
	 * Constructs the Classification Info Request object for the given
	 * classification <code>key</code>
	 * 
	 * @param key
	 *            Classification key for which info is required.
	 * @throws OIGException
	 *             Exception is thrown if the <code>key</code> is null
	 */
	public ClassificationInfoRequest(String key) throws OIGException {
		if (key == null) {
			throw new OIGException(OIGException.CLASSIFICATION_KEY_INVALID);
		}
		classificationKey = key;
	}

	public byte[] getBytes() throws OIGException {
		if (classificationKey == null || classificationKey.length() == 0) {
			throw new OIGException(OIGException.CLASSIFICATION_KEY_INVALID);
		}
		final ByteWriter writer = new ByteWriter();
		// Write classification key length
		writer.writeByte((byte) classificationKey.length());
		// Write classification key
		writer.writeBytes(classificationKey.getBytes(), classificationKey
				.length());
		// Write laguage code
		writer.writeBytes(getLanguageCode().getBytes(), 3);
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
		return OIGConstants.REQUEST_TYPE_CLASSIFICATION_INFO;
	}

	/**
	 * Returns classification key.
	 * 
	 * @return Classification key
	 */
	public String getClassificationKey() {
		return classificationKey;
	}

	/**
	 * Sets the Classification key, whose information is required.
	 * 
	 * @param classificationKey
	 * @throws OIGException
	 *             Exception is thrown if <code>classificationKey is null</code>
	 */
	public void setClassificationKey(String classificationKey)
			throws OIGException {
		if (classificationKey == null) {
			throw new OIGException(OIGException.CLASSIFICATION_KEY_INVALID);
		}
		this.classificationKey = classificationKey;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
