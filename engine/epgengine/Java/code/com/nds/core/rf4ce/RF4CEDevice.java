package com.nds.core.rf4ce;

/**
 * <p>
 * <code>RF4CEDevice</code> Interface gives the RF4CE device related information.
 * </p>
 */

public interface RF4CEDevice {
	
	/**
	 * Returns the unique handle to corresponding IEEE address
	 * @return IEEE address as byte array
	 * 
	 */
	public int getHandle();
	
	/**
	 * Returns the profile of the RF4CE device 
	 *
	 * @see com.nds.core.rf4ce.RF4CEDeviceProfileType
	 * 
	 */
	public int getSupportedProfile();
	
	/**
	 * Returns the IEEE802 address of the RF4CE device
	 */
	public byte[] getAddress();
	
	/**
	 * Returns the RF4CE device diagnostics
	 */
	public RF4CEDeviceDiagnostics getDiagnostics()
		throws RF4CEDeviceException;
}
