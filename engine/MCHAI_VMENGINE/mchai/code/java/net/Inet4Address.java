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
 *  Task/Module Name    :  Proj.com.nds.core.ip
 *  File Name           :  Inet4Address.java
 *  Author              :  SHIV KEDIA
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package java.net;

/**
 * The <code>Inet4Address</code> class provides methods to get the IPv4
 * address it extends the InetAddress
 */

public class Inet4Address extends InetAddress{
	public final static int INADDRESSSIZE = 4;

	/**
	 * Constructs a new instance of <code>Inet4Address</code> that holds IPv4
	 * address.
	 * 
	 */
	public Inet4Address() {
		this.ipAddress = new byte[INADDRESSSIZE];
	}

	/**
	 * Constructs a new instance of <code>Inet4Address</code> with the
	 * specified address.
	 * 
	 * @param addr
	 *            Array of bytes that specifies the IPv4 address.
	 */
	public Inet4Address(byte addr[]) {
		if ((addr != null) && (addr.length == INADDRESSSIZE)) {
			this.ipAddress = addr;
		} else {
			this.ipAddress = null;
		}
	}

	/**
	 * Compares this object against the specified object. The result is
	 * <code>true</code> if and only if the argument is not <code>null</code>
	 * and it represents the same IP address as this object.
	 * <p>
	 * Two instances of <code>InetAddress</code> represent the same IP address
	 * if each of the array components is the same for the byte arrays.
	 * 
	 * @param obj
	 *            the object to compare against.
	 * @return <code>true</code> if the objects are the same;
	 *         <code>false</code> otherwise.
	 */
	public boolean equals(Object obj) {
		if ((obj != null) && (obj instanceof Inet4Address)
				&& (this.ipAddress != null)
				&& this.ipAddress.length == INADDRESSSIZE) {
			for (int i = 0; i < INADDRESSSIZE; i++) {
				if ((((InetAddress) obj).ipAddress[i] != ipAddress[i])) {
					return false;
				}

			}
			return true;
		}
		return false;
	}

	/**
	 * Returns the raw IP address of this <code>InetAddress</code> object. The
	 * result is in byte array.</code>.
	 * 
	 * @return the IP address of this object in an byte array.
	 */
	public byte[] getAddress() {
		byte[] addr = null;
		if (this.ipAddress != null) {
			addr = new byte[INADDRESSSIZE];

			addr[0] = this.ipAddress[0];
			addr[1] = this.ipAddress[1];
			addr[2] = this.ipAddress[2];
			addr[3] = this.ipAddress[3];
		}
		return addr;
	}

	/**
	 * Returns the IP address string in textual presentation form.
	 * 
	 * @return the raw IP address in a string format.
	 */
	public String getHostAddress() {
		return byteArrayToStringFormat(this.ipAddress);
	}

	/**
	 * Converts IPv4 binary address into a string presentation[xx.xx.xx.xx].
	 * 
	 * @param source
	 *            a byte array representing an IPv4 numeric address
	 * @return a String representing the IPv4 address in textual representation
	 *         format
	 */    
	static String byteArrayToStringFormat(byte[] source) {
		String returnString = null;
		if (source.length == INADDRESSSIZE) {
			returnString = (source[0] & 0xff) + "." + (source[1] & 0xff) + "."
					+ (source[2] & 0xff) + "." + (source[3] & 0xff);
		}
		return returnString;
	}
}
