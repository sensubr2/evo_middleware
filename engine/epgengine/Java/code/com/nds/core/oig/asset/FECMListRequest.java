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
 *  File Name           :  FECMListREquest.java									*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent FECM request structure		   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.ListRequest;
import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

/**
 * This class holds the attributes that are required to form asset fecm list
 * request to OIG server.
 * 
 * 
 */
final class FECMListRequest extends ListRequest {
	// Asset programme id
	private int assetId;

	// Collection group asset programme identifier.
	private int groupId;

	// The requested CA System Id for a return FECM.
	private int CASystemID;

	/**
	 * Constructor. Initializes the attributes with the given parameters.
	 * 
	 * @param assetId
	 * @param groupId
	 * @param CASId
	 */
	public FECMListRequest(int assetId, int groupId, int CASId) {
		this.assetId = assetId;
		this.groupId = groupId;
		this.CASystemID = CASId;
	}

	/**
	 * This method resets all attributes to default.
	 */
	public void reset() {
		this.assetId = 0;
		this.groupId = 0;
		this.CASystemID = 0;
		privateData = null;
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
		// Write group id
		writer.writeInt(groupId);
		// Write asset id
		writer.writeInt(assetId);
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

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.oig.vod.Request#getRequestType()
	 */
	public int getType() {
		return OIGConstants.REQUEST_TYPE_ASSET_FECM_EX;
	}

	/**
	 * Returns asset programme id
	 * 
	 * @return asset program id.
	 */
	public int getID() {
		return assetId;
	}

	/**
	 * Sets the Asset programme identifier. If asset is a collection then set
	 * this to group_programme_id.
	 * 
	 * @param assetId
	 */
	public void setID(int assetId) {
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
	 * Returns group asset id.
	 * 
	 * @return group asset id.
	 */
	public int getGroupID() {
		return groupId;
	}

	/**
	 * Collection group asset programme identifier. If asset is not a member of
	 * a collection group then set this to programme_id.
	 * 
	 * @param groupId
	 */
	public void setGroupID(int groupId) {
		this.groupId = groupId;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
