/* ******************************************************************************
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
 *  Task/Module Name	:  com.nds.core.oig										*
 *  File Name           :  PingRequest.java       	                  	        *
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  Class to deal with OIG ping request creation		   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;

import com.nds.core.oig.util.ByteWriter;
import com.nds.core.oig.util.Util;

final class PingRequest extends Request {
	// Request data
	private byte[] data;

	/**
	 * Creates Ping Request for querying server.
	 * 
	 * @param data
	 * @throws OIGException
	 *             When input string length is greater then 3 byte.
	 */
	public PingRequest(byte[] data) throws OIGException {
		if (data.length > 3) {
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);
		}
		this.data = data;
	}

	/**
	 * Gives byte array set by user.
	 * 
	 */
	public byte[] getBytes() {
		final ByteWriter writer = new ByteWriter();
		// Write data
		writer.writeBytes(data, data.length);
		if ((data.length % 3) != 0) {
			Util.padIfRequired(writer, OIGConstants.REQUEST_SIZE_MULTIPLIER);
		}
		final byte[] bytes = writer.getBytes();
		writer.close();

		return bytes;
	}

	/**
	 * Gives Request type.
	 * 
	 */
	public int getType() {
		return OIGConstants.REQUEST_TYPE_OIG_SERVER_PING;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
