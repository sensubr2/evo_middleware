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
 *  Task/Module Name	:  com.nds.core.oig.asset								*
 *  File Name           :  ExtendedInfoExRequest.java		 					*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent extended information request		* 
 *  						properties.										   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGException;
import com.nds.core.oig.Request;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

/**
 * This class holds the attributes that are required to form asset extended info
 * ex request to OIG server.
 * 
 * @author : ranjitms
 */
public final class ExtendedInfoExRequest extends Request {
	private String providerId;

	private String assetId;

	/** currency code * */
	private short currencyCode = -1;

	/**
	 * Constructs the Asset extended info ex request for the given asset id and
	 * provider id.
	 * 
	 * @param providerId
	 *            Assets' provider identifier
	 * @param assetId
	 *            Assets' identifier
	 * @throws OIGException
	 *             Exception is thrown if <code>providerId</code> or
	 *             <code>assetId</code> is null
	 */
	public ExtendedInfoExRequest(String providerId, String assetId)
			throws OIGException {
		if (assetId == null)
			throw new OIGException(OIGException.INVALID_ASSET_ID);
		if (providerId == null)
			throw new OIGException(OIGException.INVALID_PROVIDER_ID);
		this.assetId = assetId;
		this.providerId = providerId;
	}

	public byte[] getBytes() throws OIGException {
		final ByteWriter writer = new ByteWriter();
		// Write catalogue id
		writer.writeShort(getCatalogueID());
		// Writer provider id length and provider id
		// First 2 bits are RFU and 6 bits are provider len
		writer.writeByte((byte) (0xC0 | providerId.length()));
		writer.writeBytes(providerId.getBytes(), providerId.length());
		// Writer asset id length and asset id
		// First 3 bits are RFU and 5 bits are asset id len
		writer.writeByte((byte) (0xE0 | assetId.length()));
		writer.writeBytes(assetId.getBytes(), assetId.length());
		// Write language code
		writer.writeBytes(getLanguageCode().getBytes(), 3);
		// Write the currency code.
		writer.writeShort(currencyCode);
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
		return OIGConstants.REQUEST_TYPE_ASSET_EXINFO_EX;
	}

	/**
	 * Returns Asset identifier for which asset extended info ex is required
	 * 
	 * @return asset identifier
	 */
	public String getID() {
		return assetId;
	}

	/**
	 * Sets Asset identifier for which asset extended info ex is required
	 * 
	 * @param assetId
	 *            Asset Identifier
	 * @throws OIGException
	 *             Exception is thrown if the parameter <code>assetId</code>
	 *             is null
	 */
	public void setID(String assetId) throws OIGException {
		if (assetId == null) {
			throw new OIGException(OIGException.INVALID_ASSET_ID);
		}
		this.assetId = assetId;
	}

	/**
	 * Returns Provider Identifier
	 * 
	 * @return Assets' Provider Identifier
	 */
	public String getProviderID() {
		return providerId;
	}

	/**
	 * Sets provider id of the asset
	 * 
	 * @param providerId
	 *            Provider Identifier
	 * @throws OIGException
	 *             Exception is thrown if the parameter <code>providerId</code>
	 *             is null
	 */
	public void setProviderID(String providerId) throws OIGException {
		if (providerId == null) {
			throw new OIGException(OIGException.INVALID_PROVIDER_ID);
		}
		this.providerId = providerId;
	}

	/**
	 * Returns the currency code
	 * 
	 * @return currency code.
	 */
	public int getCurrencyCode() {
		return currencyCode;
	}

	/**
	 * Sets the currency code.
	 * 
	 * @param currencyCode
	 */
	public void setCurrencyCode(short currencyCode) {
		this.currencyCode = currencyCode;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
