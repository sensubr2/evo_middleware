package com.nds.core.rf4ce;

/**
 * <p>
 * <code>RF4CEDiagnostics</code> is a data class that gives the Diagnostics
 * information about the RF4CE Control Unit on STB.
 * </p>
 *
 * <p>
 * <code>RF4CEDiagnostics</code> will provide the data like <br>
 * 1. RF4CE Network Information <br>
 * 2. RF4CE Agility Information <br>
 * </p>
 *
 */

public class RF4CEDiagnostics {

	/* RF4CE Network Information */
	private RF4CENetworkInfo nwInfo;

	/**
	 * Constructor.
	 * 
	 * @throws RF4CEDeviceException
	 *             If failed to get RF4CE Network Information.
	 */
	public RF4CEDiagnostics() throws RF4CEDeviceException {
		this.nwInfo = new RF4CENetworkInfo();
	}

	/**
	 * Method to get RF4CE Network Information.
	 */
	public RF4CENetworkInfo getNetworkInfo() {
		return this.nwInfo;
	}

	/**
	 * Method to get RF4CE Agility information.
	 */
	public RF4CEAgilityInfo getAgilityInfo() throws RF4CEDeviceException {
		RF4CEAgilityInfo agilityInfo = new RF4CEAgilityInfo();
		return agilityInfo;
	}
}
