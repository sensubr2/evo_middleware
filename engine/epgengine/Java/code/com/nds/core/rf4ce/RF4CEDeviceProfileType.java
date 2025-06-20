package com.nds.core.rf4ce;

/**
 * <p>
 * <code>RF4CEDeviceProfileType</code> Interface gives the RF4CE device Profile.
 * </p>
 */

public interface RF4CEDeviceProfileType {
	
    /**
     * Profile type: All Devices
    */
	public static final int RF4CE_DEVICE_PROFILE_ALL = 0x0;
	
	/**
	 * Profile type: ZRC Device
	 */
	public static final int RF4CE_DEVICE_PROFILE_ZRC = 0x1;
	
	/**
	 * Profile type: HID Device
	 */
	public static final int RF4CE_DEVICE_PROFILE_HID = 0x2;
	
	/**
	 * Profile type: Generic Read Write Device
	 */
	public static final int RF4CE_DEVICE_PROFILE_READ_WRITE = 0xFF00;
	
	/**
	 * Profile type: MSO Device
	 */
	public static final int RF4CE_DEVICE_PROFILE_MSO = 0x00C0;
	
}
