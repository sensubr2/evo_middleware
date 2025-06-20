package com.nds.core.rf4ce;

import java.util.Vector;
import com.nds.epg.appbase.JNI;

public class RF4CEDeviceManagerImpl extends RF4CEDeviceManager {

	private RF4CEDeviceStatusHandler deviceHandler;
	
	protected RF4CEDeviceManagerImpl() {
		this.deviceHandler = new RF4CEDeviceStatusHandler();
	}
	
	public void addRF4CEDeviceStatusListener(RF4CEDeviceStatusListener listener)
			throws IllegalArgumentException {
		if(listener == null) {
			throw new IllegalArgumentException();
		}
		deviceHandler.addDeviceStatusListener(listener);
	}

	public void removeRF4CEDeviceStatusListener(RF4CEDeviceStatusListener listener) 
	throws IllegalArgumentException {
		if(listener == null) {
			throw new IllegalArgumentException();
		}
		deviceHandler.removeDeviceStatusListener(listener);

	}
	
	private class RF4CEDeviceStatusHandler  {
		private Vector deviceStatusListenerList = null;

		public void notifyRF4CEDeviceStatusInfo(int handle, int status) {
			for (int i = 0; i < deviceStatusListenerList.size(); i++) {
				((RF4CEDeviceStatusListener) deviceStatusListenerList
						.elementAt(i))
						.handleDeviceStatus(new RF4CEDeviceStatusEventImpl(handle,status));
			}
		}

		public RF4CEDeviceStatusHandler() {
			deviceStatusListenerList = new Vector(0, 1);
		}

		public void addDeviceStatusListener(
				final RF4CEDeviceStatusListener deviceListener) {
			if (deviceStatusListenerList.size() == 0) {
				natSetRF4CEDeviceStatusListener(this);
			}
			if (!deviceStatusListenerList.contains(deviceListener)) {
				deviceStatusListenerList.addElement(deviceListener);
			}
		}

		public void removeDeviceStatusListener(
				final RF4CEDeviceStatusListener deviceListener) {
			if (deviceStatusListenerList.size() > 0) {
				deviceStatusListenerList
						.removeElement(deviceListener);
				if (deviceStatusListenerList.size() == 0) {
					natSetRF4CEDeviceStatusListener(null);
				}
			}
		}
	}
	
	public void startScan(int profileType, int scanTimeout) 
			throws RF4CEDeviceException	{
		int jRet = -1;
		
		jRet = natStartScan(profileType,scanTimeout);
		if(jRet != 0){
			throw new RF4CEDeviceException(RF4CEDeviceException.DEVICE_SCAN_FAILED);
		}

	}
	
	public void setPairingStatus(int profileType, int pairingStatus)
			throws RF4CEDeviceException	{
		int jRet = JNI.ERROR;
		if ((profileType != com.nds.core.rf4ce.RF4CEDeviceProfileType.RF4CE_DEVICE_PROFILE_ZRC)
				&& (profileType != com.nds.core.rf4ce.RF4CEDeviceProfileType.RF4CE_DEVICE_PROFILE_READ_WRITE)
				&& (profileType != com.nds.core.rf4ce.RF4CEDeviceProfileType.RF4CE_DEVICE_PROFILE_HID)
				&& (profileType != com.nds.core.rf4ce.RF4CEDeviceProfileType.RF4CE_DEVICE_PROFILE_MSO)
				&& (profileType != com.nds.core.rf4ce.RF4CEDeviceProfileType.RF4CE_DEVICE_PROFILE_ALL))
		{
			throw new IllegalArgumentException();
		}
		if ((pairingStatus < com.nds.core.rf4ce.RF4CEDeviceStatusEvent.RF4CE_DEVICE_STATUS_PAIRING_SUCCESS)
				|| (pairingStatus > com.nds.core.rf4ce.RF4CEDeviceStatusEvent.RF4CE_DEVICE_STATUS_PAIRING_PENDING))
		{
			throw new IllegalArgumentException();
		}
		jRet = natSetRF4CEDevicePairingStatus(profileType, pairingStatus);
		if(jRet != JNI.OK){
			throw new RF4CEDeviceException(RF4CEDeviceException.DEVICE_SET_PAIRING_STATUS_FAILED);
		}

	}
	
	public int getBatteryLevel(int profileType) throws RF4CEDeviceException {
		int ret = JNI.ERROR;

		if ((profileType != com.nds.core.rf4ce.RF4CEDeviceProfileType.RF4CE_DEVICE_PROFILE_ZRC)
				&& (profileType != com.nds.core.rf4ce.RF4CEDeviceProfileType.RF4CE_DEVICE_PROFILE_READ_WRITE)
				&& (profileType != com.nds.core.rf4ce.RF4CEDeviceProfileType.RF4CE_DEVICE_PROFILE_HID)
				&& (profileType != com.nds.core.rf4ce.RF4CEDeviceProfileType.RF4CE_DEVICE_PROFILE_MSO)
				&& (profileType != com.nds.core.rf4ce.RF4CEDeviceProfileType.RF4CE_DEVICE_PROFILE_ALL))
		{
			throw new IllegalArgumentException();
		}
			ret = natGetBatteryLevel(profileType);
		if (ret < JNI.OK) {
			throw new RF4CEDeviceException(
					RF4CEDeviceException.DEVICE_BATTERY_INFO_UNAVAILABLE);
		}
		return ret;
	}

	public RF4CEDevice[] getPairedDeviceList() throws RF4CEDeviceException {
		int ret = JNI.ERROR;
		RF4CEDevice[] rfDevice = null;
		int deviceIndex = 0;
		int numPairedDevice = natGetNumPairedDevice();
		if (numPairedDevice > 0) {
			rfDevice = new RF4CEDevice[numPairedDevice];
			for (; deviceIndex < numPairedDevice; deviceIndex ++) {
				rfDevice[deviceIndex] = new RF4CEDeviceImpl();
			}
			ret = natGetPairedDeviceList(rfDevice, numPairedDevice);
		}
		if (ret < JNI.OK) {
			throw new RF4CEDeviceException(
					RF4CEDeviceException.DEVICE_GET_PAIRED_LIST_FAILED);
		}
		return rfDevice;
	}

	public void unPairDevice(RF4CEDevice device) throws RF4CEDeviceException {
		int ret = JNI.ERROR;
		if (device == null) {
       		throw new IllegalArgumentException();
		}
		ret = natUnPairDevice(device);
		if (ret < JNI.OK) {
			throw new RF4CEDeviceException(
					RF4CEDeviceException.DEVICE_UNPAIR_FAILED);
		}
	}

	public RF4CEDiagnostics getDiagnostics() throws RF4CEDeviceException {
		RF4CEDiagnostics diagnostics = new RF4CEDiagnostics();
		return diagnostics;
	}

	public void refreshNetwork() throws RF4CEDeviceException {
		if (natResetNetwork(false) != JNI.OK) {
			throw new RF4CEDeviceException(
					RF4CEDeviceException.OPERATION_FAILED);
		}
	}

	public void reset() throws RF4CEDeviceException {
		if (natResetNetwork(true) != JNI.OK) {
			throw new RF4CEDeviceException(
					RF4CEDeviceException.OPERATION_FAILED);
		}
	}

	public static native void natSetRF4CEDeviceStatusListener(
			RF4CEDeviceStatusHandler deviceHandler);

	private static native int natStartScan(int profileType,
			int scanTimeout);

	private static native int natGetBatteryLevel(int profileType);
	
	private static native int natSetRF4CEDevicePairingStatus(int profileType, int pairingStatus);

	private static native int natGetNumPairedDevice();

	private static native int natGetPairedDeviceList(RF4CEDevice rfDevice[], int numPairedDevice);

	private static native int natUnPairDevice(RF4CEDevice device);

	private static native int natResetNetwork(boolean flush);
}
