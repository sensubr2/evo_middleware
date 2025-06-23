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
 *  File Name           :  DeliveryListRequest.java		 				      	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent Delivery request list			   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.ListRequest;
import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

/**
 * This class holds the attributes (data) that are required to form asset delivery list
 * request to OIG server.
 * 
 */
class DeliveryListRequest extends ListRequest {

	// Asset program identifier
	protected int programId;

	// URI filter
	String uri = "rtsp";

	// locator URI
	String locatorURI;

	/**
	 * Constructs the Asset Delivery List request object for the asset whose id
	 * is <code>programId</code>
	 * 
	 * @param programId -
	 *            asset programme identifier
	 */
	public DeliveryListRequest(int programId) {
		super();
		this.programId = programId;
	}

	/**
	 * This method sets all attributes to default.
	 * 
	 * <pre>
	 *         assetId = 0
	 *         uri = null;
	 *         locatorURI = null
	 *         privatedata = null
	 * </pre>
	 */
	public void reset() {
		programId = 0;
		uri = null;
		locatorURI = null;
		privateData = null;
	}

	public byte[] getBytes() {
		final ByteWriter writer = new ByteWriter();
		// Write catalogue id
		writer.writeShort(getCatalogueID());
		// Write asset programme id
		writer.writeInt(programId);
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
		// adding flag
		writer.writeByte((byte) 0);
		Util.padIfRequired(writer, OIGConstants.REQUEST_SIZE_MULTIPLIER);
		final byte bytes[] = writer.getBytes();
		writer.close();
		return bytes;
	}

	public int getType() {
		return OIGConstants.REQUEST_TYPE_ASSET_DELINFO;
	}

	/**
	 * Returns asset programme identitifier
	 * 
	 * @return asset programme identifier
	 */
	public int getId() {
		return programId;
	}

	/**
	 * Sets asset programme identifier
	 * 
	 * @param assetId
	 */
	public void setId(int assetId) {
		this.programId = assetId;
	}

	/**
	 * Returns the URI that will be used as Seed.
	 * 
	 * @return locator URI
	 */
	public String getLocatorURI() {
		return locatorURI;
	}

	/**
	 * Sets the URI that will be used to seed the response data.
	 * 
	 * @param locatorURI
	 */
	public void setLocatorURI(String locatorURI) {
		this.locatorURI = locatorURI;
	}

	/**
	 * Returns the URI filter
	 * 
	 * @return URI filter
	 */
	public String getURIFilter() {
		return uri;
	}

	/**
	 * This filter field may contain the first characters to match on URI. This
	 * could be a delivery method string. Valid delivery methods are: “http”
	 * “ftp” “rtsp”. This is not exhaustive, but can be used to filter on a
	 * specific delivery method. For example if there was such a delivery method
	 * called “xyz”, then response data would be filtered to only include URIs
	 * that start with “xyz”, e.g. “xyz://host/dir/file.ext”.<br>
	 * Default is "rtsp".
	 * 
	 * @param uri
	 *            The uri filter
	 */
	public void setURIFilter(String uri) {
		this.uri = uri;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
