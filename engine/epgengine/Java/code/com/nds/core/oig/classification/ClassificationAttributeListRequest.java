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
 *  File Name           :  ClassificationAttributeListRequest.java 		       	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent list of classification attribute	*
 *  						 request.											*	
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
 * This class holds the attributes that are required to form classification
 * attributes request to OIG server.
 * 
 */

public final class ClassificationAttributeListRequest extends Request {
	private String classifKey;

	private byte categoryFilter = OIGConstants.CLASSIFICATION_TYPE_ALL;

	private ClassificationAttribute locator;

	private short count;

	public byte[] getBytes() {
		final ByteWriter writer = new ByteWriter();
		// Write the CatalogueId
		writer.writeShort(getCatalogueID());
		if (classifKey != null) {
			// Write length of clasification key
			writer.writeByte((byte) classifKey.length());
			// Write classification key
			writer.writeBytes(classifKey.getBytes(), classifKey.length());
		} else {
			writer.writeByte((byte) 0);
		}
		// Write category type
		writer.writeByte((byte) categoryFilter);
		// Write locator data if not null else write 0.
		if (locator != null) {
			writer.writeShort((short) locator.getID());
			if (locator.getID() != 0) {
				if (locator.getKey() != null) {
					writer.writeByte((byte) locator.getKey().length());
					writer.writeBytes(locator.getKey().getBytes(), locator
							.getKey().length());
				} else {
					writer.writeByte((byte) 0);
				}
			}
		} else {
			writer.writeShort((short) 0);
		}
		writer.writeByte((byte) count);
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
		return OIGConstants.REQUEST_TYPE_CLASSIFICATION_ATTRIBUTE_LIST;
	}

	/**
	 * Returns attribute classification category type
	 * 
	 * @return Attribute Classification Category
	 */
	public byte getCategoryFilter() {
		return categoryFilter;
	}

	/**
	 * Sets the attribute classification category type to filter response data
	 * for. If null then no filter will be applied. Default is null.
	 * 
	 * @param categoryFilter
	 * @throws OIGException
	 *             Exception is thrown if the <code>categoryFilter</code> is
	 *             null.
	 */
	public void setCategoryFilter(byte categoryFilter) throws OIGException {
		if (categoryFilter == -1) {
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);
		}
		this.categoryFilter = categoryFilter;
	}

	/**
	 * Returns attribute classification key to used to filter response data on
	 * 
	 * @return Attribute Classification key
	 */
	public String getClassificationkey() {
		return classifKey;
	}

	/**
	 * Sets attribute classification key to use to filter response data on. Used
	 * to match on the first characters of a key.
	 * 
	 * @param classifKey
	 */
	public void setClassificationkey(String classifKey) {
		this.classifKey = classifKey;
	}

	/**
	 * Returns the number of items expected in response.
	 * 
	 * @return count
	 */
	public short getCount() {
		return count;
	}

	/**
	 * Sets the number of items expected in response. Count will be used by most
	 * of the requests, so set it before sending any request. If not set then
	 * deafult is 0.<br>
	 * The response may contain fewer items but will not exceed this number. If
	 * set to 0 then the server shall not return more assets than fit in a
	 * single OQTP data block (i.e. maximum returned data shall not exceed the
	 * MTU of the network)
	 * 
	 * @param count
	 *            The number of items expected in response.
	 * @throws OIGException
	 *             Throws exception if the count is greater than 255 or less
	 *             than 0.
	 * 
	 */
	public void setCount(short count) throws OIGException {
		if (count > 255 || count < 0) {
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);
		}
		this.count = count;
	}

	/**
	 * Sets attribute classification to use to seed response data. If null, then
	 * use the lowest lexigraphical attribute_scheme_classif_key as response
	 * locator.
	 * 
	 * @param locator
	 */
	public void setLocator(ClassificationAttribute locator) {
		this.locator = locator;
	}

	/**
	 * Returns attribute classification that will be use to seed response data
	 * 
	 * @return
	 */
	public ClassificationAttribute getLocator() {
		return locator;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
