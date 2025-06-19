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
 *  File Name           :  ClassificationListRequest.java 						*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent classification information request*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.classification;

import com.nds.core.oig.ListRequest;
import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;
import com.nds.core.vod.VODException;

/**
 * This class holds the attributes that are required to form classification list
 * request to OIG server.
 * 
 */
public final class ClassificationListRequest extends ListRequest {
	// Classification Id (Size 16 - bits)
	private int classifId;

	// Category type (Size 7 bits)
	private byte categoryFilter = OIGConstants.CLASSIFICATION_TYPE_ALL;

	// Locator that will be used as seed.
	private Classification locator;

	/**
	 * This constructs the ClassificationList request object that can be used to
	 * get all classifications in a catalogue. Which means classification id is
	 * 0.
	 */
	public ClassificationListRequest() {
		/* Default constructor */
	}

	/**
	 * This constructs the ClassificationList request object that can be used to
	 * get the sub classifications of a classification whose id is <b>classifId<b>.
	 * If the classification id is 0 then it is similar to default constructor.
	 * 
	 * @param classifId
	 *            Id of the classification for which sub classifications are
	 *            required.
	 */
	public ClassificationListRequest(int classifId) {
		this.classifId = classifId;
	}

	/**
	 * This constructs the ClassificationList request object that can be used to
	 * get the sub classifications of a classification whose id is <b>classifId<b>.
	 * Filter indicates what kind of (sub) classifications that are required.
	 * 
	 * @param classifId
	 *            Id of the classification for which (sub) classifications are
	 *            required.
	 * @param categoryFilter
	 *            Filter that will be used to filter the (sub) classifications.
	 */
	public ClassificationListRequest(short classifId, byte categoryType) {
		/* */
	}

	/**
	 * Resets all attributes to initial values.
	 */
	public void reset() {
		classifId = 0;
		direction = OIGConstants.FETCH_DIRECTION_FORWARD;
		categoryFilter = OIGConstants.CLASSIFICATION_TYPE_ALL;
		locator = null;
		skipCount = 0;
		privateData = null;
	}

	/**
	 * Returns the category type to use to filter the response
	 * 
	 * @return category filter
	 */
	public byte getCategoryFilter() {
		return categoryFilter;
	}

	/**
	 * Sets the classification category type to use to filter response
	 * classification data.
	 * 
	 * @see CategoryFilter
	 * 
	 * @param categoryFilter
	 * @throws VODException
	 *             Exception is thrown if the <code>categoryFilter</code> is
	 *             null.
	 */
	public void setCategoryFilter(byte categoryFilter) throws VODException {
		if (categoryFilter == -1) {
			throw new VODException(
					"Supplied parameter (categoryFilter) is null");
		}
		this.categoryFilter = categoryFilter;
	}

	/**
	 * Returns the parent classification id from which to identify child
	 * classifications
	 * 
	 * @return classification id
	 */
	public int getClassificationID() {
		return classifId;
	}

	/**
	 * Sets the parent classification identifier from which to identify child
	 * classifications. If the value 0 (zero) is supplied, then return root
	 * classifications for the supplied catalogue_id.
	 * 
	 * @param classifId
	 */
	public void setClassificationID(int classifId) {
		this.classifId = classifId;
	}

	public byte[] getBytes() {
		final ByteWriter writer = new ByteWriter();
		// writer.writeBytes(getLanguageCode().getBytes(), 3);
		// Write catalogue id
		writer.writeShort(getCatalogueID());
		// writer.writeShort((short)1);
		// System.out.println("Catalog ID =1 ");
		// Write Classification ID
		// System.out.println("ClassificationListRequest.getBytes() classifId =
		// "+classifId);
		writer.writeShort((short) classifId);

		// direction. Should be first bit. So left shift seven bits.
		byte b = (byte) (direction << 7 & 0x80);
		// Add seven bits of category type to direction.
		b |= categoryFilter;
		// Write direction and Category type
		writer.writeByte(b);
		// Write STB parental rating value
		writer.writeByte((byte) getParentalRatingValue());
		// If locator is not null then write locClassifId.
		if (locator != null) {
			// Write locator classification id
			writer.writeShort((short) locator.getID());
			// If locator id is not zero then write
			// locOrderNum,loc_Name_Length and loc_Name
			if (locator.getID() != 0) {
				writer.writeByte((byte) locator.getOrderNumber());
				if (locator.getName() != null && locator.getName().length() > 0) {
					writer.writeByte((byte) locator.getName().length());
					writer.writeBytes(locator.getName().getBytes(), locator
							.getName().length());
				} else {
					writer.writeByte((byte) 0);
				}
			}
		} else {
			// Write locator classification id as 0
			writer.writeShort((short) 0);
		}

		// Write language code
		writer.writeBytes(getLanguageCode().getBytes(), 3);
		// Write skip count
		writer.writeByte((byte) skipCount);
		// Write count (number of classifications to be fetched)
		writer.writeByte((byte) getCount());

		// write private data length and private data
		if (privateData != null && privateData.length > 0) {
			writer.writeByte((byte) privateData.length);
			writer.writeBytes(privateData, privateData.length);
		} else {
			writer.writeByte((byte) 0);
		}
		Util.padIfRequired(writer, OIGConstants.REQUEST_SIZE_MULTIPLIER);
		final byte bytes[] = writer.getBytes();
		// System.out.println("ClassificationListRequest.getBytes() new String =
		// "+new String(bytes));
		writer.close();
		return bytes;
	}

	/*
	 * public byte[] getRequestBytes() {
	 * System.out.println("ClassificationListRequest.getRequestBytes() >>> New" );
	 * ByteWriter writer = new ByteWriter(); // Write catalogue id
	 * writer.writeShort((short)2); // writer.writeShort((short)1); // Write
	 * Classification ID writer.writeShort((short) 17);
	 * 
	 * System.out.println( "MBC :: ClassificationListRequest.getRequestBytes()
	 * ::: Classif id is " +classifId); // direction. Should be first bit. So
	 * left shift seven bits. byte b = (byte) (direction.getValue() << 7 &
	 * 0x80); // Add seven bits of category type to direction. b |=
	 * categoryFilter.getValue(); // Write direction and Category type
	 * writer.writeByte(b); // Write STB parental rating value
	 * writer.writeByte((byte) getParentalRatingValue()); // If locator is not
	 * null then write locClassifId. locator = null; if (locator != null) { //
	 * Write locator classification id writer.writeShort((short)
	 * locator.getId()); // If locator id is not zero then write //
	 * locOrderNum,loc_Name_Length and loc_Name if (locator.getId() != 0) {
	 * writer.writeByte((byte) locator.getOrderNumer()); if (locator.getName() !=
	 * null && locator.getName().length() > 0) { writer.writeByte((byte)
	 * locator.getName().length());
	 * writer.writeBytes(locator.getName().getBytes(), locator
	 * .getName().length()); } else { writer.writeByte((byte) 0); } } } else { //
	 * Write locator classification id as 0 writer.writeShort((short) 0); }
	 * 
	 * System.out.println( "ClassificationListRequest.getRequestBytes()
	 * $$$$$$$$$$$$$$ "); // Write language code
	 * writer.writeBytes("eng".getBytes(), 3); // Write skip count
	 * writer.writeByte((byte) 0); // Write count (number of classifications to
	 * be fetched) writer.writeByte((byte) 100);
	 * 
	 * privateData = null; // write private data length and private data if
	 * (privateData != null && privateData.length > 0) { writer.writeByte((byte)
	 * privateData.length); writer.writeBytes(privateData, privateData.length); }
	 * else { writer.writeByte((byte) 0); } System.out .println("From
	 * ClassificationInfoRequest... Size before padding " + writer.nextIndex());
	 * Util.padIfRequired(writer, REQUEST_SIZE_MULTIPLIER); byte bytes[] =
	 * writer.getBytes(); System.out .println("From ClassificationInfoRequest...
	 * Size after padding " + bytes.length); writer.close();System.out.println(
	 * "ClassificationListRequest.getRequestBytes() >>>>>>> length is "
	 * +bytes.length); for(int i=0; i<bytes.length; i++){
	 * System.out.println("ClassificationListRequest.getRequestBytes() >>>> ["
	 * +i+"] "+bytes[i]); } return bytes; }
	 */

	/**
	 * Returns the locator that will be used as seed.
	 * 
	 * @return locator
	 */
	public Classification getLocator() {
		return locator;
	}

	/**
	 * Sets the locator that will be used as seed.
	 * 
	 * @param locator
	 */
	public void setLocator(Classification locator) {
		this.locator = locator;
	}

	public int getType() {
		return OIGConstants.REQUEST_TYPE_CLASSIFICATION_LIST;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
