/* ******************************************************************************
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
 *  Task/Module Name	:  com.nds.core.oig										*
 *  File Name           :  Request.java       	                  	        	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  Super class for all OIG request classes				*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;

import com.nds.core.vod.VODException;

/**
 * This class is the super class of all <code>Request</code> types.
 * 
 */
public abstract class Request {
	// Private data
	protected byte[] privateData;

	private String languageCode;

	private short catalogueID;

	/**
	 * The constructor gets the language code from VODDatabase and initializes
	 * this object's corresponding attribute.
	 */
	public Request() {
		languageCode = OIGClient.getInstance().getLanguageCode();
		this.catalogueID = (short) OIGClient.getInstance().getCatlogueID();

	}

	/**
	 * This method converts the request into byte array which will be used by
	 * OIGClient to send to OIG server.
	 * 
	 * @return byte array that represents the request to OIG.
	 */
	public abstract byte[] getBytes() throws OIGException;

	/**
	 * This method will return the request type as value.
	 * 
	 * @return request type
	 */
	public abstract int getType();

	/**
	 * Returns the private data
	 * 
	 * @return private data
	 */
	public byte[] getPrivateData() {
		return privateData;
	}

	/**
	 * Sets the private data. This function is internal use and should not be
	 * used by any application.
	 * 
	 * @param privateData
	 * @throws VODException
	 *             Throws exception if the privateData length is greater than
	 *             255.
	 */
	protected void setPrivateData(byte[] privateData) throws VODException {
		if (privateData != null && privateData.length > 255) {
			throw new VODException("Invalid size");
		}
		this.privateData = privateData;
	}

	/**
	 * Returns the ISO 639 language code, thas is set to filter the responses
	 * 
	 * @return ISO 639 language code that will be used for filtering the
	 *         response.
	 */
	public String getLanguageCode() {
		return languageCode;
	}

	/**
	 * Sets ISO 639 language code, used to filter the responses to those that
	 * match with this language. Language code will be used by most of the
	 * requests, so set it before sending any request. If not set then deafult
	 * is include all lanaguages.
	 * 
	 * @param languageCode
	 *            ISO 639 language code for filtering the response.
	 */
	public void setLanguageCode(String languageCode) {
		this.languageCode = languageCode;
	}

	/**
	 * Returns the Catalouge ID, thas is set to filter the responses
	 * 
	 */
	public short getCatalogueID() {
		return catalogueID;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
