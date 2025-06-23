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
 *  File Name           :  GroupDeliveryListRequest.java						*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent attributes required to form 		*
 *  						asset delivery URI									*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

/**
 * This class holds the attributes that are required to form asset delivery URIs
 * of an asset within a group.
 * 
 * 
 */
public final class GroupDeliveryListRequest extends DeliveryListRequest {

	private int groupProgrammeId;

	/**
	 * This constructs the request object to get the delivery URIs of an asset
	 * whose id is <code>assetId</code> within a group, where group id is
	 * <code>groupId</code>
	 * 
	 * @param assetId
	 *            Asset programme identifier for which delivery URIs are
	 *            required
	 * @param groupId
	 *            The groupId to which the above asset belongs
	 */
	public GroupDeliveryListRequest(int assetId, int groupId, short catalogueID) {
		super(assetId);
		this.groupProgrammeId = groupId;
	}

	public byte[] getBytes() {
		final ByteWriter writer = new ByteWriter();
		// Write catalogue id
		writer.writeShort(getCatalogueID());
		// Write asset programme id
		writer.writeInt(programId);
		// Write group programme id
		writer.writeInt(groupProgrammeId);
		// If uri is not null then write URI len and URI
		final short RFU = (short) (0xFC00);
		if (uri != null) {
			final short uriLen = (short) (RFU | uri.length());
			writer.writeShort(uriLen);
			writer.writeBytes(uri.getBytes(), uri.length());
		} else {
			// Write only RFU (first 6 bits set)
			writer.writeShort(RFU);
		}
		// If location URI is not null then write location URI len and location
		// URI
		if (locatorURI != null) {
			final short uriLen = (short) (RFU | locatorURI.length());
			writer.writeShort(uriLen);
			writer.writeBytes(locatorURI.getBytes(), locatorURI.length());
		} else {
			// Write only RFU (first 6 bits set)
			writer.writeShort(RFU);
		}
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
		return OIGConstants.REQUEST_TYPE_ASSET_DELINFO_EX;
	}

	/**
	 * Returns Group programme identifier.
	 * 
	 * @return Group programme identifier.
	 */
	public int getGroupProgrammeId() {
		return groupProgrammeId;
	}

	/**
	 * Sets the Group programme identifier to which the asset is member of.
	 * 
	 * @param groupProgrammeId
	 *            Group programme identifier
	 */
	public void setGroupProgrammeId(int groupProgrammeId) {
		this.groupProgrammeId = groupProgrammeId;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
