/* ****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  GPRS support on  STB 
 *  Task/Module Name    :  com.nds.epg.gprs
 *  File Name           :  RemoteServerInfo.java
 *  Author              :  
 *  Originated          :
 *  Description         :  Interface for setting the Remote Server info
 ******************************************************************************/
package com.nds.epg.gprs;

import java.net.InetAddress;

/**
 * The <code>RemoteServerInfo</code> interface provides Application to Configure
 * the Remote Server IP address <br>
 * and Port Number.
 * <nl>
 * Application should either set the IPAddress or Host name of the Remote Server
 * <br>
 * See {@link GPRSManager#setRemoteServerInfo(RemoteServerInfo)}
 */
public interface RemoteServerInfo {

	/**
	 * Address type is IP Address
	 */
	public static final int TYPE_IP_ADDRESS = 0;

	/**
	 * Address type is domain name
	 */
	public static final int TYPE_DOMAIN_NAME = 1;

	/**
	 * Set the IP address for the Remote Server
	 * 
	 * @param address
	 *            {@link InetAddress}
	 * 
	 * @throws IllegalArgumentException
	 *             If input argument is null or invalid
	 */
	public void setIPAddress(InetAddress address);

	/**
	 * Set the Host name for the Remote Server
	 * 
	 * @param hostName
	 *            Hostname of the Server
	 * 
	 * @throws IllegalArgumentException
	 *             If hostName is null
	 */
	public void setHostName(byte[] hostName);

	/**
	 * Set the port number for Remote Server
	 * 
	 * @param portNumber
	 *            Port number of the Remote Server
	 * @throws IllegalArgumentException
	 *             - If the Port Number Set by Application is invalid
	 */
	public void setPort(int portNumber);

	/**
	 * Get the Remote Server IP address
	 * 
	 * @return InetAddress
	 */
	public InetAddress getIPAddress() throws GPRSException;

	/**
	 * Get the Host name for the Remote Server -
	 * 
	 * @return hostName
	 */
	public byte[] getHostName();

	/**
	 * Get the port number of GPRS Remote Server
	 * 
	 * @return portNumber
	 */
	public int getPort();
}