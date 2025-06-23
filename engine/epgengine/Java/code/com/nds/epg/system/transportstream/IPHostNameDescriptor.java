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
 *  Task/Module Name    :  com.nds.epg.system.TransportStream					*
 *  File Name           :  IPHostNameDescriptor.java                     			*
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with IP Delivery descriptor		*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.transportstream;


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

	public IPHostNameDescriptor(byte[] hostName, int port){
		if (hostName == null || hostName.length > MAX_HOST_NAME_SIZE) {
			throw new IllegalArgumentException("invalid host name passed");
		}
		this.hostName = new byte[hostName.length];
		System.arraycopy(hostName, 0, this.hostName, 0, hostName.length);

		this.portNumber = port;
	}

	public IPHostNameDescriptor(IPDescriptor ipDescriptor){
		if ((null == ipDescriptor)
				|| !(ipDescriptor instanceof IPHostNameDescriptor)) {
			throw new IllegalArgumentException("invalid IPDescriptor passed");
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
	 */
	public void setHostName(byte[] hostName){
		if (hostName == null || hostName.length > MAX_HOST_NAME_SIZE) {
			throw new IllegalArgumentException("invalid host name passed");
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
