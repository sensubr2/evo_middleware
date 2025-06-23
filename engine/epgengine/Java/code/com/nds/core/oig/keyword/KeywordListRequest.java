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
 *  File Name           :  KeywordListRequest.java 								*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class represents list of keyword objects .		*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.keyword;

import com.nds.core.oig.ListRequest;
import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.util.ByteWriter;

/**
 * 
 * This class holds the data that is required to form the Keyword list request.
 * 
 * @author : ranjitm
 */
public final class KeywordListRequest extends ListRequest {

	// Locator to seed data
	private Keyword locator;

	/**
	 * This method will reset all attributes to default.
	 * 
	 */
	public void reset() {
		locator = null;
		skipCount = 0;
		privateData = null;
		direction = OIGConstants.FETCH_DIRECTION_FORWARD;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.oig.vod.Request#getRequestBytes()
	 */
	public byte[] getBytes() {
		final ByteWriter writer = new ByteWriter();
		// Write catalogue id
		writer.writeShort(getCatalogueID());
		// Write STB parental rating value
		writer.writeByte((byte) getParentalRatingValue());
		// Write laguage code
		writer.writeBytes(getLanguageCode().getBytes(), 3);
		// direction 1 bit (MSB) , 7 bits locator length
		// So left shift the direction by seven bits.
		byte d = (byte) (direction << 7 & 0x80);
		// If locator is null then write direction
		if (locator == null) {
			writer.writeByte(d);
		} else {
			// If locator is not null then write keyword length and keyword
			final String keyword = locator.getKeyword();
			d |= keyword.length();
			writer.writeByte(d);
			writer.writeBytes(keyword.getBytes(), keyword.length());
		}
		// Write skip count
		writer.writeByte((byte) skipCount);
		// Writer count
		writer.writeByte((byte) getCount());
		// write private data length and private data
		if (privateData != null && privateData.length > 0) {
			writer.writeByte((byte) privateData.length);
			writer.writeBytes(privateData, privateData.length);
		} else {
			writer.writeByte((byte) 0);
		}
		final byte[] bytes = writer.getBytes();
		writer.close();
		return bytes;
	}

	/**
	 * Returns the locator that will be used as seed for search.
	 * 
	 * @return locator
	 */
	public Keyword getLocator() {
		return locator;
	}

	/**
	 * Sets the seed to start search from
	 * 
	 * @param locator
	 */
	public void setLocator(Keyword locator) {
		this.locator = locator;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.oig.vod.Request#getRequestType()
	 */
	public int getType() {
		return OIGConstants.REQUEST_TYPE_KEYWORD_LIST;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
