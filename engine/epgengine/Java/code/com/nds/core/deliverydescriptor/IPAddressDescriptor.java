/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.core.deliverydescriptor
 *  File Name           :  IPAddressDescriptor.java
 *  Author              :  Ajith J
 *  Description         :  Interface to deal with IP Delivery descriptor		*
 *
 *******************************************************************************/

package com.nds.core.deliverydescriptor;

import java.net.Inet4Address;
import java.net.Inet6Address;
import java.net.InetAddress;
import java.net.UnknownHostException;

/**
 * <P>
 * <code>IPAddressDescriptor</code> class deals with the IP address and the port
 * number for front end lock.
 * </p>
 */
public class IPAddressDescriptor implements IPDescriptor {

	/* PROTOCOL MASK CONSTANT */
	private static final byte INET4 = 0x00;

	private static final byte INET6 = 0x01;

	private byte[] inetAddress;

	private int port;

	private int addProtocol;

	/**
	 * Default constructor
	 *
	 */
	public IPAddressDescriptor() {
		this.inetAddress = null;
		this.addProtocol = 0;
		this.port = 0;
	}

	public IPAddressDescriptor(int addProtocol) {
		if (addProtocol == INET4) {
			this.inetAddress = new byte[Inet4Address.INADDRESSSIZE];
		} else if (addProtocol == INET6) {
			this.inetAddress = new byte[Inet6Address.INADDRESSSIZE];
		} else {
			throw new IllegalArgumentException();
		}
		this.addProtocol = 0;
		this.port = 0;
	}

	public IPAddressDescriptor(IPDescriptor ipDescriptor) {
		if (((null != ipDescriptor) && !(ipDescriptor instanceof IPAddressDescriptor))
				|| (ipDescriptor == null)) {
			throw new IllegalArgumentException();
		}
		this.setIPAddressInfo(
				((IPAddressDescriptor) ipDescriptor).getIPAddress(),
				((IPAddressDescriptor) ipDescriptor).getPort());
	}

	/**
	 * Get the ip address information (e.g. ipaddress ) for Destination. This
	 * API can return null in case of UnknownHost, hence null return value is an
	 * error condition that must be checked by Application.
	 *
	 * @return InetAddress
	 */
	public InetAddress getIPAddress() {
		InetAddress inetAddress = null;
		try {
			inetAddress = InetAddress.getByAddress(this.inetAddress);
		} catch (UnknownHostException e) {
			// Does nothing.
		}
		return inetAddress;
	}

	/**
	 * Set the ip address information (e.g. ipaddress ) for Destination.
	 *
	 * @param InetAddress
	 *
	 * @throws IllegalArgumentException
	 *             If InetAddress not instance of Inet4Address or Inet6Address
	 */
	public void setIPAddressInfo(InetAddress inetAddress, int port) {
		if (inetAddress == null) {
			throw new IllegalArgumentException();
		}
		if (inetAddress instanceof Inet4Address) {
			this.addProtocol = INET4;
		} else if (inetAddress instanceof Inet6Address) {
			this.addProtocol = INET6;
		} else {
			throw new IllegalArgumentException();
		}
		this.inetAddress = inetAddress.getAddress();
		this.port = port;
	}

	/**
	 * Get the destination port number.
	 *
	 * @return port number as int
	 */
	public int getPort() {
		return this.port;
	}
}
