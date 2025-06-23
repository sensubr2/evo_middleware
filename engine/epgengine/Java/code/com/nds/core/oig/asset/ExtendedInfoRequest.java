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
 *  File Name           :  ExtendedInfoRequest.java		 						*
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
import com.nds.core.oig.Request;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

/**
 * This class holds the attributes that are required to form asset extended info
 * request to OIG server.
 * 
 */
final class ExtendedInfoRequest extends Request {
	// Asset program identifier
	private int assetProgrammeId;

	/**
	 * Constructs the Asset Extended Info request object for the given
	 * <code>assetId</code>
	 * 
	 * @param assetId
	 */
	public ExtendedInfoRequest(int assetProgrammeId) {
		this.assetProgrammeId = assetProgrammeId;
	}

	/**
	 * Returns asset programme id
	 * 
	 * @return asset programme id
	 */
	public int getProgrammeID() {
		return assetProgrammeId;
	}

	/**
	 * Sets the asset id of the request
	 * 
	 * @param assetProgrammeId
	 */
	public void setProgrammeID(int assetProgrammeId) {
		this.assetProgrammeId = assetProgrammeId;
	}

	public byte[] getBytes() {
		final ByteWriter writer = new ByteWriter();
		// Write catalogue id
		writer.writeShort(getCatalogueID());
		// Write asset id
		writer.writeInt(assetProgrammeId);
		// Write laguage code
		writer.writeBytes(getLanguageCode().getBytes(), 3);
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
		return OIGConstants.REQUEST_TYPE_ASSET_EXINFO;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
