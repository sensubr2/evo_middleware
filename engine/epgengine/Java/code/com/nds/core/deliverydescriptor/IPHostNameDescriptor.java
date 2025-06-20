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
 *  File Name           :  IPHostNameDescriptor.java
 *  Author              :  Ajith J
 *  Description         :  Interface to deal with IP Delivery descriptor		*
 *
 *******************************************************************************/
package com.nds.core.deliverydescriptor;

/**
 * <P>
 * <code>IPHostNameDescriptor</code> class deals with the FQDN IP address for
 * front end lock.
 * </p>
 */
public class IPHostNameDescriptor implements IPDescriptor {
	public static final int MAX_HOST_NAME_SIZE;

	private byte[] hostName;

	private int portNumber;

	static {
		MAX_HOST_NAME_SIZE = natGetMaxHostNameSize();
	}

	public IPHostNameDescriptor() {
		this.hostName = new byte[MAX_HOST_NAME_SIZE];
		this.portNumber = 0;
	}

	/**
	 * Constructor
	 * 
	 * @param hostName, port
	 * 
	 * @throws IllegalArgumentException
	 *             If hostName is null or hostName.length is >
	 *             MAX_HOST_NAME_SIZE
	 */
	public IPHostNameDescriptor(byte[] hostName, int port) {
		if (hostName == null || hostName.length > MAX_HOST_NAME_SIZE) {
			throw new IllegalArgumentException();
		}
		this.hostName = new byte[hostName.length];
		System.arraycopy(hostName, 0, this.hostName, 0, hostName.length);

		this.portNumber = port;
	}

	/**
	 * Constructor
	 * 
	 * @param ipDescriptor
	 * 
	 * @throws IllegalArgumentException
	 *             when ipDescriptor is null or ipDescriptor is not instance of
	 *             IPHostNameDescriptor
	 */
	public IPHostNameDescriptor(IPDescriptor ipDescriptor) {
		if ((null == ipDescriptor)
				|| !(ipDescriptor instanceof IPHostNameDescriptor)) {
			throw new IllegalArgumentException();
		}
		this.setHostName(((IPHostNameDescriptor) ipDescriptor).getHostName());
		this.setPort(((IPHostNameDescriptor) ipDescriptor).getPort());
	}

	/**
	 * Get the FQDN as byte array.
	 * 
	 * @return
	 */
	public byte[] getHostName() {
		return this.hostName;
	}

	/**
	 * Set the FQDN
	 * 
	 * @param fqdn
	 * 
	 * @throws IllegalArgumentException
	 *             If hostName is null or hostName.length is >
	 *             MAX_HOST_NAME_SIZE
	 */
	public void setHostName(byte[] hostName) {
		if (hostName == null || hostName.length > MAX_HOST_NAME_SIZE) {
			throw new IllegalArgumentException();
		}
		this.hostName = new byte[hostName.length];
		System.arraycopy(hostName, 0, this.hostName, 0, hostName.length);
	}

	/**
	 * Get the port number
	 * 
	 * @return int
	 */
	public int getPort() {
		return this.portNumber;
	}

	/**
	 * Sets the port number
	 * 
	 * @param port
	 */
	public void setPort(int port) {
		this.portNumber = port;
	}

	private static native int natGetMaxHostNameSize();
}
