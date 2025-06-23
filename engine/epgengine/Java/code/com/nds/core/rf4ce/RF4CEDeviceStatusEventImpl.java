package com.nds.core.rf4ce;

public class RF4CEDeviceStatusEventImpl implements RF4CEDeviceStatusEvent {

	private int deviceHandle = 0;
	
	private int deviceStatus = 0;
	
	private Object deviceData = null;
	
	public RF4CEDeviceStatusEventImpl(int handle, int status) {
		this.deviceHandle = handle;
		this.deviceStatus = status;
	}

	public RF4CEDevice getRF4CEDevice() {
		// TODO Auto-generated method stub
		return null;
	}
	
	public int getStatus() {
		return this.deviceStatus;
	}

	public Object getData() {

		switch(this.deviceStatus) {
		case RF4CEDeviceStatusEvent.RF4CE_DEVICE_STATUS_EVENT_INITIATE_PAIRING:
			break;
		
		case RF4CEDeviceStatusEvent.RF4CE_DEVICE_STATUS_EVENT_PAIRING_REQUIRED:
			deviceData = new String();
			deviceData = natGetRF4CEDevicePairingKeys(this.deviceHandle);
			break;
			
		case RF4CEDeviceStatusEvent.RF4CE_DEVICE_STATUS_EVENT_TYPE_PAIRING_STATUS:
			deviceData = new Integer(natGetRF4CEDevicePairingStatus(this.deviceHandle));
			break;

		case RF4CEDeviceStatusEvent.RF4CE_DEVICE_STATUS_EVENT_TYPE_UNPAIRING_STATUS:
			deviceData = new Integer(natGetRF4CEDeviceUnPairingStatus(this.deviceHandle));
			break;

		case RF4CEDeviceStatusEvent.RF4CE_DEVICE_STATUS_EVENT_BATTERY_STATUS:
			deviceData = new Integer(natGetRF4CEBatteryStatus(this.deviceHandle));
			break;

		case RF4CEDeviceStatusEvent.RF4CE_CONTROL_STATUS_EVENT_TYPE_RESET_STATUS:
			deviceData = new Integer(natGetRF4CEResetStatus());
			break;
			
		}
		return deviceData;
	}
	
	private static native String natGetRF4CEDevicePairingKeys(int deviceHandle);
	
	private static native int natGetRF4CEDevicePairingStatus(int deviceHandle);

	private static native int natGetRF4CEBatteryStatus(int deviceHandle);

	private static native int natGetRF4CEDeviceUnPairingStatus(int deviceHandle);

	private static native int natGetRF4CEResetStatus();	
}
