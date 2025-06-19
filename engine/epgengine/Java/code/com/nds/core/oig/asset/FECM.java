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
 *  File Name           :  FECM.java		 									*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent FECM data of an asset			   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.Response;
import com.nds.core.oig.util.ByteReader;

/**
 * This class holds the FECM data of an Asset.
 * 
 * 
 */
final class FECM implements Response {

	private String physicalContentId;

	private byte[] payLoad;

	private byte[] privateData;

	private int offerNo;

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	public FECM(byte[] requestBytes) {
		parse(requestBytes);
	}

	FECM() {
		/* Default constructor */
	}

	/**
	 * Returns the offer number.
	 * 
	 * @return offer number
	 */
	public int getOfferNumber() {
		return offerNo;
	}

	/**
	 * Sets the offer no
	 * 
	 * @param offerNo
	 */
	void setOfferNumber(int offerNo) {
		this.offerNo = offerNo;
	}

	/**
	 * Returns FECM payload.
	 * 
	 * @return
	 */
	byte[] getPayLoad() {
		return payLoad;
	}

	/**
	 * Sets FECM payload.
	 * 
	 * @param payLoad
	 */
	void setPayLoad(byte[] payLoad) {
		this.payLoad = payLoad;
	}

	/**
	 * Returns private data
	 * 
	 * @return private dataF
	 */
	byte[] getPrivateData() {
		return privateData;
	}

	/**
	 * Sets private data
	 * 
	 * @param privateData
	 */
	void setPrivateData(byte[] privateData) {
		this.privateData = privateData;
	}

	/**
	 * Returns the location/name of asset associated data.
	 * 
	 * @return location physicalContentId
	 */
	public String getPhysicalContentID() {
		return physicalContentId;
	}

	/**
	 * Sets the location/name of asset associated data.
	 * 
	 * @param location
	 *            physicalContentId
	 */
	void setPhysicalContentID(String uri) {
		this.physicalContentId = uri;
	}

	/**
	 * <p>
	 * Parses FECM response.
	 * </p>
	 */
	private void parse(byte response[]) {
		final ByteReader reader = new ByteReader(response, 0);
		// Read payload len
		int len = reader.readByte();
		// If payload length is greater than 0 then read payload and set it.
		if (len > 0) {
			final byte b[] = new byte[len];
			reader.read(b);
			setPayLoad(b);
		}
		// Get physicalContentId length and physicalContentId
		len = reader.readShort() & 0x3FF;
		if (len > 0) {
			final byte b[] = new byte[len];
			reader.read(b);
			setPhysicalContentID(new String(b));
		}
		// Read private data len and private data
		// len = reader.readInt();
		len = reader.readByte();
		if (len > 0) {
			final byte b[] = new byte[len];
			reader.read(b);
			setPrivateData(b);
		}
	}

	public String toString() {
		final StringBuffer s = new StringBuffer();
		s.append("Offer Number:  " + offerNo + "\n").append(
				"Payload:  " + (payLoad != null ? new String(payLoad) : null)
						+ "\n").append(
				"Physical Content ID:  " + physicalContentId + "\n");
		return s.toString();
	}

	public int getType() {
		return OIGConstants.REQUEST_TYPE_ASSET_FECM;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
