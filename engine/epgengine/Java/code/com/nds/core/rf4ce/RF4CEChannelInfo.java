package com.nds.core.rf4ce;

/**
 * <p>
 * <code>RF4CEChannelInfo</code> is a Data class that gives the Diagnostics
 * information about the Agility of the RF4CE Network of STB.
 * </p>
 *
 * <p>
 * <code>RF4CEChannelInfo</code> will provide the data like <br>
 * 1. Channel Number <br>
 * 2. Transmit Failure <br>
 * </p>
 *
 */

public class RF4CEChannelInfo {
	
	private int channelNumber;
	private int transmitFailure;

	/**
	 * Method to get Channel Number.
	 */
	public int getChannelNumber() {
		return channelNumber;
	}

	/**
	 * Method to get Transmit Failure (in percentage).
	 */
	public int getTransmitFailure() {
		return transmitFailure;
	}
}
