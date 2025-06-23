package com.nds.core.rf4ce;

import com.nds.epg.appbase.JNI;

public class RF4CEDeviceImpl implements RF4CEDevice {

	/**
	 * Status Event: Pairing required notification to the Application
	 */
	public static final int MAX_RF4CE_DEVICE_ADDRESS_LENGTH = 8;

	private byte[] address = null;

	private int deviceHandle = 0;
	
	private int supportedProfile = 0;

	protected RF4CEDeviceImpl() {
		this.deviceHandle = 0;
		this.supportedProfile = 0;
		this.address = new byte[MAX_RF4CE_DEVICE_ADDRESS_LENGTH];
	}
	
	protected RF4CEDeviceImpl(int handle, int supportedProfile, byte[] address) {
		this.deviceHandle = handle;
		this.supportedProfile = supportedProfile;
		this.address = address;
	}

	public int getHandle() {
		return this.deviceHandle;
	}

	public int getSupportedProfile() {
		return this.supportedProfile;
	}

	public byte[] getAddress() {
		return this.address;
	}

	public RF4CEDeviceDiagnostics getDiagnostics() throws RF4CEDeviceException {
		RF4CEDeviceDiagnostics diagnostics = new RF4CEDeviceDiagnostics();
		
		if (natGetRF4CEDeviceDiagnostics(diagnostics) != JNI.OK) {
			throw new RF4CEDeviceException(RF4CEDeviceException.GET_INFO_FAILED);
		}
		return diagnostics;
	}
	
	private native int natGetRF4CEDeviceDiagnostics(RF4CEDeviceDiagnostics diagnostics);
}

