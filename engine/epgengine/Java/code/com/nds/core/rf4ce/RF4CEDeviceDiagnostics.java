package com.nds.core.rf4ce;

import com.nds.core.FeatureNotSupportedException;

/**
 * <p>
 * <code>RF4CEDeviceDiagnostics</code> is a Data class that gives the
 * Diagnostics information about the RF4CE Control Device such as RF4CE Remote
 * Control.
 * </p>
 *
 * <p>
 * <code>RF4CEDeviceDiagnostics</code> will provide the data like <br>
 * 1. Link Quality <br>
 * 2. Source Network Address in Short Address format<br>
 * 3. Destination Network Address in Short Address format<br>
 * 4. PAN ID (Personal Area Network ID) to which this device is connected. <br>
 * 5. Logical Channel currently being used for RF communication. 6. Node
 * capabilities of the device. 7. List of supported profiles.
 * </p>
 *
 */

public class RF4CEDeviceDiagnostics {

	int[] supportedProfiles;
	int linkQuality;
	int srcNwAddress;
	int destNwAddress;
	int panID;
	int nodeCapabilities;
	int logicalChannel;
	

	/**
	 * Constructor
	 */
	public RF4CEDeviceDiagnostics() {
		this.linkQuality = 0;
		this.srcNwAddress = 0;
		this.destNwAddress = 0;
		this.panID = 0;
		this.logicalChannel = 0;
		this.nodeCapabilities = 0;
		this.supportedProfiles = null;
	}
	
	/**
	 * Method to get Link Quality.
	 */
	public int getLinkQuality() {
		return linkQuality;

	}

	/**
	 * Method to get Source Network Address in Short Address format.
	 */
	public int getSourceNetworkAddress() {
		return srcNwAddress;

	}

	/**
	 * Method to get Destination Network Address in Short Address format.
	 */
	public int getDestinationNetworkAddress() {
		return destNwAddress;

	}

	/**
	 * Method to get PAN ID (Personal Area Network ID) to which this device is
	 * connected.
	 */
	public int getPANID() {
		return panID;

	}

	/**
	 * Method to get Logical Channel currently being used for RF communication.
	 */
	public int getLogicalChannel() {
		return logicalChannel;

	}

	/**
	 * Method to get Node capabilities of the device.
	 */
	public int getNodeCapabilities() {
		return nodeCapabilities;

	}

	/**
	 * Method to get List of supported profiles.
	 */
	public int[] getSupportedProfiles() {
		return supportedProfiles;
	}
}
