//[FEATURE_IP_SUPPORT_START]//
/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.ip										*
 *  File Name           :  ExtendedServerInfoImpl.java                     		*
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with IP provisioning 				*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.ip;

import java.net.InetAddress;
import java.net.UnknownHostException;

/**
 * @see com.nds.core.ip.ExtendedServerInfo for more information
 */
public class ExtendedServerInfoImpl implements ExtendedServerInfo {
	private byte[] ipAddress;

	private int port;

	public ExtendedServerInfoImpl() {
		// Empty constructor
	}

	public InetAddress getAddress() {
		InetAddress inetAddress = null;
		try {
			inetAddress = InetAddress.getByAddress(this.ipAddress);
		} catch (UnknownHostException e) {
			// Do Nothing
		}
		return inetAddress;
	}

	public int getPort() {
		return this.port;
	}

}
//[FEATURE_IP_SUPPORT_END]//
