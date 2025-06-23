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
 *  Task/Module Name    :  com.nds.core.epg.gprs
 *  File Name           :  RemoteServerInfoImpl.java
 *  Author              :  
 *  Originated          :
 *  Description         :  Interface for Setting the Remote Server info
 ******************************************************************************/
package com.nds.core.epg.gprs;

import java.net.Inet4Address;
import java.net.Inet6Address;
import java.net.InetAddress;
import java.net.UnknownHostException;

import com.nds.epg.gprs.GPRSException;
import com.nds.epg.gprs.RemoteServerInfo;

/**
 * The <code>RemoteServerInfo</code> interface provides Application to Configure
 * the Remote Server IP address <br>
 * and Port Number.
 * <nl>
 * Application should either set the IPAddress or Host name of the Remote Server
 * Also @see {@link GPRSManager#setRemoteServerInfo(RemoteServerInfo)}
 */
public class RemoteServerInfoImpl implements RemoteServerInfo {

	static final int IP_VERSION_IPV4 = 1;

	static final int IP_VERSION_IPV6 = 2;

	static final int MAX_HOST_NAME_SIZE = 48;

	static final int INVALID_PORT_NUMBER = 0xFFFF;

	private byte[] address;

	private byte[] hostName;

	private int portNo;

	private int addressType;

	/*
	 * IP_VERSION_IPV4 or IP_VERSION_IPV6
	 */
	private int ipVersion;

	protected RemoteServerInfoImpl() {
		this.address = null;
		this.hostName = null;
		this.portNo = 0;
		this.addressType = TYPE_IP_ADDRESS;
		this.ipVersion = IP_VERSION_IPV4;
	}

	public void setIPAddress(final InetAddress address) {
		if (address == null) {
			throw new IllegalArgumentException();
		}
		if ((address instanceof Inet4Address) == true) {
			this.ipVersion = IP_VERSION_IPV4;
		} else if ((address instanceof Inet6Address) == true) {
			this.ipVersion = IP_VERSION_IPV6;
		} else {
			throw new IllegalArgumentException();
		}
		this.address = address.getAddress();
		this.addressType = TYPE_IP_ADDRESS;
	}

	public void setHostName(final byte[] hostName) {
		if (hostName == null || hostName.length > MAX_HOST_NAME_SIZE
				|| hostName.length == 0) {
			throw new IllegalArgumentException();
		}
		this.hostName = new byte[hostName.length];
		System.arraycopy(hostName, 0, this.hostName, 0, hostName.length);
		this.addressType = TYPE_DOMAIN_NAME;
	}

	public void setPort(final int portNumber) {
		if (portNumber == 0 || portNumber == INVALID_PORT_NUMBER) {
			throw new IllegalArgumentException();
		}
		this.portNo = portNumber;
	}

	public InetAddress getIPAddress() throws GPRSException {

		InetAddress inet = null;
		try {
			inet = InetAddress.getByAddress(this.address);
		} catch (UnknownHostException e) {
			e.getMessage();
		}
		return inet;
	}

	/**
	 * Get the Host name for the Remote Server
	 * 
	 * @return hostName
	 * 
	 */
	public byte[] getHostName() {
		return new byte[hostName.length];
	}

	/**
	 * Get the port number
	 * 
	 * @return portNumber
	 */
	public int getPort() {
		return this.portNo;
	}

	public int getAddressType() {
		return this.addressType;
	}

	public int getIPVersion() {
		return this.ipVersion;
	}
}