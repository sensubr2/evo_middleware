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
 *  Task/Module Name	:  com.nds.core.oi.catalogue							*
 *  File Name           :  CatalogueIDRequest.java 			      	            *
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to create catalogue id				 		   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.catalogue;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.Request;
import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

public class CatalogueIDRequest extends Request {

	// bouquetId - required to send catalogue id request to OIGClient
	private short bouquetId;

	// subBouquet Id - required to send catalogue id request to OIGClient
	private short subBouquetId;

	// STBVersion - required to send catalogue id request to OIGClient
	private String STBVersion = "1.1.0";

	public CatalogueIDRequest() {
		/* Default constructor */
	}

	public CatalogueIDRequest(short bouquetID, short subBouquetID,
			String stbVersion) {
		this.bouquetId = bouquetID;
		this.subBouquetId = subBouquetID;
		this.STBVersion = stbVersion;
	}

	public void setBouquetID(short bouquetID) {
		this.bouquetId = bouquetID;
	}

	public void setSubBouquetID(short subBouquetID) {
		this.subBouquetId = subBouquetID;
	}

	public void setSTBVersion(String stbVersion) {
		this.STBVersion = stbVersion;
	}

	public int getType() {
		return OIGConstants.REQUEST_TYPE_CATALOGUE_ID;
	}

	public byte[] getBytes() {
		final ByteWriter writer = new ByteWriter();
		//add the bouquet id.
		writer.writeShort(bouquetId);
		//add the sub-bouquet id.
		writer.writeShort(subBouquetId);

		byte[] stbversion;
		if (STBVersion != null) {
			stbversion = STBVersion.getBytes();
		} else {
			stbversion = "1.1.0".getBytes();
		}

		//write the STB software version length as the lower 4 bits.
		writer.writeByte((byte) (0xF0 | (stbversion.length & 0x0F)));
		//write the STB software version.
		writer.writeBytes(stbversion, stbversion.length);
		//write private data.
		if (privateData != null && privateData.length != 0) {
			writer.writeByte((byte) privateData.length);
			writer.writeBytes(privateData, privateData.length);
		} else {
			writer.writeByte((byte) 0);
		}
		Util.padIfRequired(writer, OIGConstants.REQUEST_SIZE_MULTIPLIER);

		return writer.getBytes();
	}
}

//[FEATURE_IP_OIG_CLIENT_END]//
