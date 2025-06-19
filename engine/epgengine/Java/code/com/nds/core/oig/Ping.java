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
 *  File Name           :  ping.java       	             		     	        *
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  Ping respone from OIG server							*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;

import com.nds.core.oig.util.ByteReader;

final class Ping implements Response {

	Ping(byte[] requestBytes) {
		parse(requestBytes);
	}

	private int status;

	/** Ping to check server is alive or not.
	 * 
	 * @param data
	 * @return
	 */
	private void parse(byte[] data) {
		final ByteReader reader = new ByteReader(data, 0);

		final byte[] b = new byte[3];
		reader.read(b);
		byte statusResponce = reader.readByte();
		statusResponce = (byte) (statusResponce & 0x3);
		setStatus(statusResponce);
	}

	private void setStatus(int s) {
		status = s;
	}

	/** Gives status of server.
	 */
	public int getStatus() {
		return status;
	}

	public int getType() {
		return OIGConstants.REQUEST_TYPE_OIG_SERVER_PING;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
