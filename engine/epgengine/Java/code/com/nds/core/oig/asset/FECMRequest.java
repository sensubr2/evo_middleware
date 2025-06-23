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
 *  File Name           :  FECMRequest.java		 								*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent FECM request data of an asset		*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.Request;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

/**
 * This class holds the attributes that are required to form asset fecm request
 * to OIG server.
 * 
 */
final class FECMRequest extends Request {
	// Asset programme id
	private int assetId;

	// Asset offer number
	private int offerNo;

	// The requested CA System Id for a return FECM.
	private int CASystemID;

	/**
	 * Constructs the Asset FECM request object for the given assetId, CA System
	 * Id and asset offer number.
	 * 
	 * @param assetId
	 * @param CASId
	 * @param offerNo
	 */
	public FECMRequest(int assetId, int CASId, int offerNo) {
		this.assetId = assetId;
		this.offerNo = offerNo;
		this.CASystemID = CASId;
	}

	/**
	 * This method will reset all attributes to default values.
	 */
	public void reset() {
		this.assetId = 0;
		this.offerNo = 0;
		this.CASystemID = 0;
		privateData = null;
	}

	public byte[] getBytes() {
		final ByteWriter writer = new ByteWriter();
		// Write catalogue id
		writer.writeShort(getCatalogueID());
		// Write asset id
		writer.writeInt(assetId);
		// Write offer number
		writer.writeInt(offerNo);
		// Writer CA System id
		writer.writeShort((short) CASystemID);
		// Write private data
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
		return OIGConstants.REQUEST_TYPE_ASSET_FECM;
	}

	/**
	 * Returns asset programme id
	 * 
	 * @return asset program id.
	 */
	public int getId() {
		return assetId;
	}

	/**
	 * Sets the Asset programme identifier. If asset is a collection then set
	 * this to group_programme_id.
	 * 
	 * @param assetId
	 */
	public void setId(int assetId) {
		this.assetId = assetId;
	}

	/**
	 * Returns the requested CA System Id for a return FECM.
	 * 
	 * @return requested CA system id
	 */
	public int getCASystemID() {
		return CASystemID;
	}

	/**
	 * Sets the requested CA System Id for a return FECM.
	 * 
	 * @param id
	 */
	public void setCASystemID(int id) {
		CASystemID = id;
	}

	/**
	 * Returns asset offer number
	 * 
	 * @return group asset id.
	 */
	public int getOfferNumber() {
		return offerNo;
	}

	/**
	 * Sets asset offer number
	 * 
	 * @param offerNo
	 */
	public void setOfferNumber(int offerNo) {
		this.offerNo = offerNo;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
