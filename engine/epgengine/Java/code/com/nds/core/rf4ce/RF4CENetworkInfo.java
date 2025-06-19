package com.nds.core.rf4ce;

import com.nds.epg.appbase.JNI;

/**
 * <p>
 * <code>RF4CENetworkInfo</code> is a Data class that gives the Diagnostics
 * information about the RF4CE Network of STB.
 * </p>
 *
 * <p>
 * <code>RF4CENetworkInfo</code> will provide the data like <br>
 * 1. PAN ID (Personal Area Network ID) <br>
 * 2. IEEE Address of RF4CE control unit of STB<br>
 * 3. Short Address of RF4CE control unit of STB.<br>
 * </p>
 *
 */

public class RF4CENetworkInfo {
	public static final int MAX_RF4CE_NW_ADDRESS_LENGTH = 8;
	
	private byte[] address;
	private int shortAddress;
	private int panID;
	
	/**
	 * Constructor. Fetches RF4CE network information.
	 * 
	 * @throws RF4CEDeviceException
	 *             If fails to fetch network information.
	 */
	public RF4CENetworkInfo() throws RF4CEDeviceException {
		this.address = new byte[MAX_RF4CE_NW_ADDRESS_LENGTH];
		if (natGetRF4CENetworkInfo() != JNI.OK) {
			throw new RF4CEDeviceException(RF4CEDeviceException.GET_INFO_FAILED);
		}
	}

	/**
	 * Method to get PAN ID (Personal Area Network ID).
	 */
	public int getPANID() {
		return panID;
	}

	/**
	 * Method to get IEEE Address of RF4CE control unit of STB.
	 */
	public byte[] getAddress() {
		
		return address;
	}

	/**
	 * Method to get Short Address of RF4CE control unit of STB.
	 */
	public int getShortAddress() {
		return shortAddress;
	}

	private native int natGetRF4CENetworkInfo();
}

