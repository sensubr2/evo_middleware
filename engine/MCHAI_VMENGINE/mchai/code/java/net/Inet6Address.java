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
 *  File Name           :  Inet6Address.java
 *  Author              :  Shiv KEDIA
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package java.net;

/**
 * The <code>Inet6Address</code> Interface provides methods to get the IPv6
 * address it extends the InetAddress
 */

public class Inet6Address extends InetAddress{
	/**
	 * Size of the Byte array used for IPv6 version
	 */
	public final static int INADDRESSSIZE = 16;

	/**
	 * Size of the string to hold the IPv6 address in the required format FORMAT
	 * FORMAT (in hex) : FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF
	 */
	final static int IPV6_STRING_SIZE = 39;

	/**
	 * Holds a 128-bit (16 bytes) IPv6 address.
	 * 
	 * @serial
	 */

	public Inet6Address() {
		this.ipAddress = new byte[INADDRESSSIZE];
	}

	/**
	 * Holds a 128-bit (16 bytes) IPv6 address with the specified address.
	 * 
	 * @param addr
	 *            Array of bytes that specifies the IPv6 address.
	 */
	public Inet6Address(byte addr[]) {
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
		if ((obj != null) && (obj instanceof Inet6Address)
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
			for (int i = 0; i < INADDRESSSIZE; i++) {
				addr[i] = this.ipAddress[i];
			}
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

	/*
	 * Utilities
	 */
	private final static int INETADDRESS16SZ = 2;

	/**
	 * Convert IPv6 binary address into presentation
	 * format[xxxx:xxxx:xxxx:xxxx:xxxx:xxxx:xxxx:xxxx].
	 * 
	 * @param sourceString
	 *            a byte array representing the IPv6 numeric address
	 * @return a String representing an IPv6 address in textual representation
	 *         format
	 */

	static String byteArrayToStringFormat(byte[] sourceString) {
		String returnString = null;
		if (sourceString.length == INADDRESSSIZE) {
			StringBuffer stringBuffer = new StringBuffer(IPV6_STRING_SIZE);
			for (int i = 0; i < (INADDRESSSIZE / INETADDRESS16SZ); i++) {
				stringBuffer.append(Integer
						.toHexString(((sourceString[i << 1] << 8) & 0xff00)
								| (sourceString[(i << 1) + 1] & 0xff)));
				if (i < (INADDRESSSIZE / INETADDRESS16SZ) - 1) {
					stringBuffer.append(":");
				}
			}
			returnString = stringBuffer.toString();
		}
		return returnString;
	}
}
