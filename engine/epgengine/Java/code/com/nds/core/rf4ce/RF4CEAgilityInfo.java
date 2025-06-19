package com.nds.core.rf4ce;

import com.nds.epg.appbase.JNI;

/**
 * <p>
 * <code>RF4CEAgilityInfo</code> is a Data class that gives the Diagnostics
 * information about the Agility of the RF4CE Network of STB.
 * </p>
 *
 * <p>
 * <code>RF4CEAgilityInfo</code> will provide the data like <br>
 * 1. Transmit Threshold <br>
 * 2. RF4CE Channels Information <br>
 * </p>
 *
 */

public class RF4CEAgilityInfo {

	public static final int MAX_RF4CE_CHANNELS = 3;

	private RF4CEChannelInfo[] channelInfo;
	private int transmitThreshold;

	public RF4CEAgilityInfo() throws RF4CEDeviceException {
		channelInfo = new RF4CEChannelInfo[MAX_RF4CE_CHANNELS];
		int deviceIndex = 0;
		for (deviceIndex = 0 ; deviceIndex < MAX_RF4CE_CHANNELS; deviceIndex++) {
			channelInfo[deviceIndex] = new RF4CEChannelInfo();
		}
		
		if (natGetRF4CEAgilityInfo() != JNI.OK) {
			throw new RF4CEDeviceException(RF4CEDeviceException.GET_INFO_FAILED);
		}
	}

	/**
	 * Method to get all RF4CE communication Channels' information.
	 */
	public RF4CEChannelInfo[] getChannelInfo() {
		return channelInfo;
	}

	/**
	 * Method to get Transmit Threshold in percentage.
	 */
	public int getTransmitThreshold() {
		return transmitThreshold;
	}

	private native int natGetRF4CEAgilityInfo();
}
