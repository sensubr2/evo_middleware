/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VM Engine
 *  Task/Module Name    :  com.nds.core.ip.MulticastInfo implementation
 *  File Name           :  MulticastInfo.java
 *  Author              :  ashishg
 *  Originated          :  ashishg
 *
 *
 ******************************************************************************/

package com.nds.core.ip;

import java.net.InetAddress;

/**
 * MulticastInfo allows applications to get IP address and port for currently
 * active connections. <br>
 * STB can join different Multicast groups for viewing different services. So
 * application can call this method to know the multicast group address for
 * currently active connections.
 * 
 * @see com.nds.core.ip.IPDiagnostics#getMulticastInfo
 */
public class MulticastInfo {

	private InetAddress inet;
	private int port = 0;

	/**
	 * Constructor to create a new instance of a MulticastInfo.
	 */
	public MulticastInfo(InetAddress address, int portNum) {
		inet = address;
		port = portNum;
	}

	/**
	 * Get the IP address for a multicast group address.<br>
	 * 
	 * @throws IPException
	 *             when IP address was not successfully retrieved.
	 * @return {@link java.net.InetAddress}
	 */
	public InetAddress getIPAddress() throws IPException {
		return inet;
	}

	/**
	 * Get the port number for a multicast group address.<br>
	 * 
	 * @throws IPException
	 *             when Port was not successfully retrieved.
	 * @return Port number as an integer.
	 */
	public int getPort() throws IPException {
		return port;
	}
}
