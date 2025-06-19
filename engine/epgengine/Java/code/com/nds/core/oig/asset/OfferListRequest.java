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
 *  File Name           :  OfferListRequest.java								*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent attributes required for aasset 	*
 *  					   offer information									*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.ListRequest;
import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

/**
 * 
 * This class holds the attributes that are required to form asset offers
 * request to OIG server.
 * 
 */
public final class OfferListRequest extends ListRequest {
	// Asset programme identifier
	private int assetId;

	// IPPV filter
	private boolean ippvFilter;

	// OPPV filter
	private boolean oppvFilter;

	/**
	 * subscription filter.
	 */
	private boolean subscriptionFilter;

	// Locator offer number, used to seed response data.
	private int locatorNumber;

	/**
	 * Constructs the Asset Offers request object for the given
	 * <code>assetId</code>
	 */
	public OfferListRequest(int assetId) {
		this.assetId = assetId;
	}

	/**
	 * This method will reset all attributes to default.
	 * 
	 */
	public void reset() {
		assetId = 0;
		ippvFilter = false;
		oppvFilter = false;
		direction = OIGConstants.FETCH_DIRECTION_FORWARD;
		skipCount = 0;
		privateData = null;
		locatorNumber = 0;
		subscriptionFilter = false;
	}

	public byte[] getBytes() {
		final ByteWriter writer = new ByteWriter();
		// Write catalogue id
		writer.writeShort(getCatalogueID());
		// Write asset id
		writer.writeInt(assetId);
		// Write RFU (6 bits) 1 bit IPPV and 1 bit OPPV
		// 0xFC = 1111 1100
		// RenjithA - the fifth bit is now filter for
		// subscription assets
		// byte RFU = (byte) 0xFC;
		final byte RFU = (byte) 0xF8;
		int subscriptionByte = 0;
		if (subscriptionFilter) {
			subscriptionByte = 4;
		} else {
			subscriptionByte = 0;
		}
		// int ppvByte = 0;
		int ppvByte = subscriptionByte;
		if (ippvFilter) {
			ppvByte |= ((1 << 1) & 0x2);
		} else {
			ppvByte |= ((0 << 1) & 0x2);
		}
		if (oppvFilter) {
			ppvByte |= 1;
		} else {
			ppvByte |= 0;
		}
		// Write the above
		writer.writeByte((byte) (RFU | ppvByte));
		// Write laguage code
		writer.writeBytes(getLanguageCode().getBytes(), 3);
		// Write locator offer number
		writer.writeInt(locatorNumber);
		// Write skip count
		writer.writeByte((byte) skipCount);
		// WriteCount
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
		writer.close();
		return bytes;
	}

	public int getType() {
		return OIGConstants.REQUEST_TYPE_ASSET_OFFER_LIST;
	}

	/**
	 * Returns asset programme identifier
	 * 
	 * @return asset programme id
	 */
	public int getID() {
		return assetId;
	}

	/**
	 * Sets asset programme identifier for which asset offers to be fetched.
	 * 
	 * @param assetId
	 */
	public void setID(int assetId) {
		this.assetId = assetId;
	}

	/**
	 * Return IPPV filter state
	 * 
	 * @return true if IPPV filter is set else false
	 */
	public boolean isIPPVFilter() {
		return ippvFilter;
	}

	/**
	 * <p>
	 * Sets Filter for IPPV assets
	 * </p>
	 * false = no IPPV filter<br>
	 * true = filter for IPPV assets<br>
	 * 
	 * @param ippvFilter
	 */
	public void setIPPVFilter(boolean ippvFilter) {
		this.ippvFilter = ippvFilter;
	}

	/**
	 * Returns Locator offer number, used to seed response data.
	 * 
	 * @return locator offer number
	 */
	public int getLocatorNumber() {
		return locatorNumber;
	}

	/**
	 * Sets the Locator offer number that will be used to seed response data.
	 * 
	 * @param locatorNumber
	 */
	public void setLocatorNumber(int locatorNumber) {
		this.locatorNumber = locatorNumber;
	}

	/**
	 * Return OPPV filter state
	 * 
	 * @return true if OPPV filter is set else false
	 */
	public boolean isOPPVFilter() {
		return oppvFilter;
	}

	/**
	 * <p>
	 * Sets Filter for OPPV assets
	 * </p>
	 * false = no OPPV filter<br>
	 * true = filter for OPPV assets<br>
	 * 
	 * @param oppvFilter
	 */
	public void setOPPVFilter(boolean oppvFilter) {
		this.oppvFilter = oppvFilter;
	}

	/**
	 * @return Returns the subscriptionFilter.
	 */
	public boolean isSubscriptionFilter() {
		return subscriptionFilter;
	}

	/**
	 * @param subscriptionFilter
	 *            The subscriptionFilter to set.
	 */
	public void setSubscriptionFilter(boolean subscriptionFilter) {
		this.subscriptionFilter = subscriptionFilter;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
