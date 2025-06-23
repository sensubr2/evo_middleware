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
 *  File Name           :  GroupAssetList.java		 							*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent list of aasets for a group asset	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import java.util.Vector;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGResponseList;
import com.nds.core.oig.util.ByteReader;

/**
 * 
 * This class holds the list of assets of a group asset.
 * 
 */
public final class GroupAssetList extends OIGResponseList {

	public GroupAssetList(byte[] responseBytes) {
		parse(responseBytes);
	}

	private void parse(byte[] requestBytes) {
		final ByteReader reader = new ByteReader(requestBytes, 0);
		// Get whether response is complete(1) or incomplete(0).
		int response = reader.readByte();
		// Extract the first bit of the response. 0x80 is equivalent to 1000
		// 0000.
		response = (byte) ((response & 0x80) >>> 7);
		// If first bit is set that indicates that request is completed else
		// incomplete.
		responseComplete = response == 1 ? true : false;
		// Read the number of Assets
		final int numAssets = reader.readByte();
		if (elements == null) {
			// Initialize the vector
			elements = new Vector(numAssets);
		}
		SingleAsset asset = null;
		for (int i = 0; i < numAssets; i++) {
			asset = new SingleAsset();
			// Read asset program id and set it
			asset.setProgrammeID(reader.readInt());
			// Read parental reating of the asset and set it
			asset.setParentalRating(reader.readByte());
			// Read duration of the event and set it
			asset.setDuration(reader.readShort());
			// Read the asset selling price and set it
			asset.setPrice(reader.readShort());
			// Read Telephone ocde to use for OPPV purchase and set it
			asset.setTelephoneCode(reader.readShort());
			// The next byte will have the following
			// has_media - 1 bit (MSB)
			// orderNum - 7 bits
			int tmp = reader.readByte();
			final int hasMedia = (tmp & 0x80) >>> 7;
			if (hasMedia == 1) {
				asset.setHasMedia(true);
			} else {
				asset.setHasMedia(false);
			}
			final int orderNum = tmp & 0x7F;
			asset.setOrderNumber(orderNum);
			// The next byte will have the following
			// RFU - 1 bit (MSB)
			// isIPPV - 1 bit
			// isOPPV - 1 bit
			// isFree - 1 bit
			// epg info length - 4 bits
			tmp = reader.readByte();
			// Get IPPV bit
			int bit = (tmp & 0x40) >>> 6;
			if (bit == 1) {
				asset.setIPPV(true);
			}
			// Get OPPV bit
			bit = (tmp & 0x20) >>> 5;
			if (bit == 1) {
				asset.setOPPV(true);
			}
			// Get Free bit
			bit = (tmp & 0x10) >>> 4;
			if (bit == 1) {
				asset.setFree(true);
			}
			// Get epg info bit length
			bit = (tmp & 0x0F);
			if (bit > 0) {
				final byte b[] = new byte[bit];
				reader.read(b);
				asset.setEPGInfoBits(b);
			}
			// Read and set exhibition date and time
			asset.setExhibitionDateTime(reader.readInt());
			// Read the name length and name and set it
			int len = reader.readShort();
			if (len > 0) {
				byte[] strData = new byte[len];
				for (int k = 0; k < strData.length; k++) {
					strData[k] = reader.readByte();
				}
				asset.setName(new String(strData));
			}
			// Read the brand name length and brand name and set it
			len = (reader.readByte() & 0x7F);
			if (len > 0) {
				byte[] strData = new byte[len];
				for (int k = 0; k < strData.length; k++) {
					strData[k] = reader.readByte();
				}
				asset.setBrandName(new String(strData));
			}
			// Read the episode title length and episode title and set it
			len = reader.readByte();
			if (len > 0) {
				byte[] strData = new byte[len];

				for (int k = 0; k < strData.length; k++) {
					strData[k] = reader.readByte();
				}
				asset.setEpisodeTitle(new String(strData));
			}
			// Read the series info length and series info and set it
			len = (reader.readByte() & 0x1f);
			if (len > 0) {
				byte[] strData = new byte[len];
				for (int k = 0; k < strData.length; k++) {
					strData[k] = reader.readByte();
				}
				asset.setSeriesInfo(new String(strData));
			}

			// Get length of private data
			final int priLen = reader.readByte();
			// if it is > 0 then read bytes and set private data to object.
			if (priLen > 0) {
				final byte b[] = new byte[priLen];
				reader.read(b);
				asset.setPrivateData(b);
			}
			elements.addElement(asset);
		}
	}

	/**
	 * Returns true if the response of the current request is complete else
	 * returns false. Normally if the response is not complete then you should
	 * send the same request again with the last asset as the locator.
	 * 
	 * @return response state
	 */
	public boolean isResponseComplete() {
		return responseComplete;
	}

	/**
	 * Returns the type of response.
	 */
	public int getType() {
		return OIGConstants.REQUEST_TYPE_GROUP_ASSET_LIST;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
