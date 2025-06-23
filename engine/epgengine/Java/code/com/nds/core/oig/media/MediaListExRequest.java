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
 *  Task/Module Name	:  com.nds.core.oig.Media								*
 *  File Name           :  MediaListExRequest.java 								*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class represent the media list extended info.	*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.media;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;


/**
*Class to make the request for media extended information object list.
**/
public final class MediaListExRequest extends MediaListRequest {

	private short catalogueID = -1;

	private short classificationID = -1;

	private byte[] providerID = null;

	private int programmeID = -1;

	/**
	 * Sets Catalogue descriptors data to Request.
	 * 
	 * @param catalogueID
	 */
	public void setCatalogueDescriptorData(short catalogueID) {
		this.catalogueID = catalogueID;
	}

	/**
	 * Sets classification descriptors data to request.
	 * 
	 * @param classificationID
	 */
	public void setClassificationDescriptorData(short classificationID) {
		this.classificationID = classificationID;
	}

	/**
	 * Sets Providers descriptors data to extended media request.
	 * 
	 * @param providerID
	 */
	public void setProviderDescriptorData(byte[] providerID) {
		this.providerID = providerID;
	}

	/**
	 * Sets Asset Descriptor Data to extended media request.
	 * 
	 * @param programmeID
	 */
	public void setAssetDescriptorData(int programmeID) {
		this.programmeID = programmeID;
	}

	private short getCatalogueDescriptorData() {
		return catalogueID;
	}

	private short getClassificationDescriptorData() {
		return classificationID;
	}

	/**
	 * Gives providers descriptor data.
	 * 
	 * @return
	 */
	private byte[] getProviderDescriptorData() {
		return providerID;
	}

	/**
	 * Gives Descriptor Data of asset.
	 * 
	 * @return
	 */
	public int getAssetDescriptorData() {
		return programmeID;
	}

	/**
	 * Gives type of request.
	 * 
	 */
	public byte[] getBytes() {
		initPrivateData();
		final ByteWriter writer = new ByteWriter();
		// Write direction 1 bit and 7 bits RFU
		final int b = direction << 7 & 0x80;

		writer.writeByte((byte) (b | 0x7F));
		// Writing classificationID
		writer.writeShort((short) getClassificationID());
		// Writing Language code
		writer.writeBytes(getLanguageCode().getBytes(), getLanguageCode()
				.getBytes().length);
		// Writing Parental Rating
		writer.writeByte((byte) getParentalRatingValue());
		// Writing Filter type
		writer.writeByte(getFilter());
		// Writing locator data
		if (getLocator() == null) {
			writer.writeByte((byte) 0xE0);
		} else {
			final String locKey = getLocator().getKey();
			writer.writeByte((byte) (locKey.length() | 0xE0));
			writer.writeBytes(locKey.getBytes(), locKey.length());
			if (locKey.length() != 0) {
				writer.writeBytes(getLocator().getLanguageCode().getBytes(), 3);
				writer.writeShort((short) getLocator().getClassificationID());
			}
		}
		// Writing skip count
		writer.writeByte((byte) getSkipCount());
		// Writing count
		writer.writeByte((byte) getCount());
		// write private data length and private data

		if (privateData != null && privateData.length > 0) {
			writer.writeShort((short) privateData.length);
			writer.writeBytes(privateData, privateData.length);
		} else {
			writer.writeShort((short) 0);
		}

		Util.padIfRequired(writer, OIGConstants.REQUEST_SIZE_MULTIPLIER);
		final byte[] bytes = writer.getBytes();
		writer.close();
		return bytes;
	}

	private void initPrivateData() {
		final ByteWriter writer = new ByteWriter();
		if (getClassificationDescriptorData() != -1) {
			writer.writeByte((byte) 0x01);
			writer.writeByte((byte) 0x02);
			writer.writeShort(getClassificationDescriptorData());
		}

		if (getProviderDescriptorData() != null) {
			final byte[] provData = getProviderDescriptorData();
			writer.writeByte((byte) 0x02);
			writer.writeByte((byte) provData.length);
			writer.writeBytes(provData, provData.length);
		}

		if (getCatalogueDescriptorData() != -1) {
			writer.writeByte((byte) 0x03);
			writer.writeByte((byte) 0x02);
			writer.writeShort(getCatalogueDescriptorData());
		}

		if (getAssetDescriptorData() != -1) {
			writer.writeByte((byte) 0x04);
			writer.writeByte((byte) 0x04);
			writer.writeInt(getAssetDescriptorData());
		}
		final byte[] bytes = writer.getBytes();
		writer.close();
		privateData = bytes;
	}

	/**
	 * Gives type of Request.
	 * 
	 */
	public int getType() {
		return OIGConstants.REQUEST_TYPE_MEDIA_EX_LIST;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
