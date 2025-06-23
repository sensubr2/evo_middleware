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
 *  File Name           :  Classification.java 			      	            	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to classify the VOD content		 		   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.classification;

/**
 * A Classification is a term used to classify the VOD content.
 * <p>
 * For example, Classification can be one of the following types:
 * <p>
 * 
 * <pre>
 *     Genre e.g. Sport 
 *     Ranking e.g. Top 100
 *     Top Choice Rank e.g. 1, 2, etc.
 *     Media e.g.Trailers
 * </pre>
 * 
 * This class holds the attributes of a Classification.
 * 
 */
public class Classification {
	// Classification id
	private int id;

	// Classification type
	private byte type;

	// Classification order number
	private int orderNumer;

	// Classification parental rating value
	private int parentalRating;

	// Classification name
	private String name;

	// Classification description
	private String description;

	private byte[] privateData;

	Classification() {
		/* Default constructor */
	}

	/**
	 * Returns Classification id.
	 * 
	 * @return id
	 */
	public int getID() {
		return id;
	}

	/**
	 * Sets the id for the Classification.
	 * 
	 * @param id
	 */
	public void setID(int id) {
		this.id = id;
	}

	/**
	 * Returns the classification name
	 * 
	 * @return name
	 */
	public String getName() {
		return name;
	}

	/**
	 * Sets the classification name.
	 * 
	 * @param name
	 */
	void setName(String name) {
		this.name = name;
	}

	/**
	 * Returns the description of the Classification.
	 * 
	 * @return description
	 */
	public String getDescription() {
		return description;
	}

	/**
	 * Sets the description of the Classification.
	 * 
	 * @param description
	 */
	void setDescription(String description) {
		this.description = description;
	}

	/**
	 * Returns the display order number for the classification, or in the case
	 * of a ‘rank’ classification this is the actual rank value.
	 * 
	 * @return order number
	 */
	public int getOrderNumber() {
		return orderNumer;
	}

	/**
	 * Sets the display order number for the classification, or in the case of a
	 * ‘rank’ classification this is the actual rank value.
	 * 
	 * @param orderNumer
	 */
	void setOrderNumber(int orderNumer) {
		this.orderNumer = orderNumer;
	}

	/**
	 * Returns the Parental rating level of the Classification
	 * 
	 * @return parental rating value
	 */
	public int getParentalRating() {
		return parentalRating;
	}

	/**
	 * Sets the Parental rating level of the Classification
	 * 
	 * @param parentalRating
	 */
	void setParentalRating(int parentalRating) {
		this.parentalRating = parentalRating;
	}

	/**
	 * Returns the classification category type.
	 * 
	 * @return classification type
	 */
	public byte getType() {
		return type;
	}

	/**
	 * Sets the classification category type.
	 * 
	 * @param classificationType
	 */
	void setType(byte type) {
		this.type = type;
	}

	/**
	 * Sets the private data
	 * 
	 * @param privateData
	 */
	void setPrivateData(byte[] privateData) {
		this.privateData = privateData;
	}

	/**
	 * Returns the private data
	 * 
	 * @return private data
	 */
	byte[] getPrivateData() {
		return privateData;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
