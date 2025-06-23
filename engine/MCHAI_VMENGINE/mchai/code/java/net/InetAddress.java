/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  java.net
 *  File Name           :  InetAddress.java
 *  Author              :  SHIV KEDIA
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  :
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package java.net;

/**
 * The <code>IPAddress</code> class provides methods to get the IP address.
 */

public class InetAddress {

	/* IP Address array */

	/**
	 * Byte array to hold the IP address.
	 */
	protected byte[] ipAddress;

	/**
	 * Specify the address type.
	 */
	protected int Addresstype;

	/**
	 * Holds the host name.
	 */
	protected String hostName;

	/**
	 * Constructs an instance of <code>InetAddress</code>
	 */
	public InetAddress() {
		// Empty constructor
	}

	/**
	 * Compares this object against the specified object. The result is
	 * <code>true</code> if and only if the argument is not <code>null</code>
	 * and it represents the same IP address as this object.
	 * <p>
	 * Two instances of <code>InetAddress</code> represent the same IP address
	 * if the length of the byte arrays returned by <code>getAddress</code> is
	 * the same for both, and each of the array components is the same for the
	 * byte arrays.
	 * 
	 * @param obj
	 *            the object to compare against.
	 * @return <code>true</code> if the objects are the same;
	 *         <code>false</code> otherwise.
	 * @see java.net.InetAddress#getAddress()
	 */
	public boolean equals(Object obj) {
		return false;
	}

	/**
	 * Returns the IP address of this <code>InetAddress</code> object.
	 * 
	 * @return the IP address of this object.
	 */
	public byte[] getAddress() {
		return this.ipAddress;
	}

	/**
	 * Returns an <code>InetAddress</code> object given the IP address. <br>
	 * IPv4 address byte array must be 4 bytes long and IPv6 byte array must be
	 * 16 bytes long
	 * 
	 * @param address
	 *            IP address in bytearray
	 * @return an InetAddress object created from the byte array IP address.
	 * @exception UnknownHostException
	 *                if IP address is of illegal length
	 */
	public static InetAddress getByAddress(byte[] address)
			throws UnknownHostException {
		InetAddress addressObj = null;
		if (address != null) {
			switch (address.length) {
			case Inet4Address.INADDRESSSIZE:
				addressObj = new Inet4Address(address);
				break;
			case Inet6Address.INADDRESSSIZE:
				addressObj = new Inet6Address(address);
				break;
			default:
				throw new UnknownHostException("Address is of illegal length");
			}
		}
		return addressObj;
	}

	/**
	 * Returns the IP address string in textual presentation.
	 * 
	 * @return the IP address in a string format.
	 */
	public String getHostAddress() {
		return (new String(this.ipAddress));
	}

	/**
	 * Returns the hostname as a string.
	 * 
	 * @return String representation of this address.
	 */
	public String toString() {
		return ((this.hostName != null) ? this.hostName : "") + "/" + getHostAddress();
	}
}
