/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.core.pluggable.device  		 				*
 *  File Name           :  DeviceListimpl.java	     	        				*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Device List implementation                    		*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_PLUGGABLE_DEVICE_START]//
package com.nds.core.pluggable.device;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.util.ListImpl;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.core.pluggable.device.audiodevice.micdevice.MicDeviceImpl;

/**
 * <p>
 * <code>DeviceListImpl</code> is an implementation of DeviceList interface.
 * </p>
 */

public class DeviceListImpl extends ListImpl implements DeviceList {

	private int listSize = 0;

	/*
	 * DeviceListImpl Constructor
	 */
	protected DeviceListImpl(final DeviceFilter filter)
			throws ObjectNotCreatedException {
		int ret = 0;
		ret = natCreateDeviceList(this, filter);
		if (ret != 0) {
			throw new ObjectNotCreatedException(
					ObjectNotCreatedException.NUM_LIST_EXCEED_MAX_DEVICE_LIST_CAPACITY);
		}
	}

	public int findDevice(final int deviceHandle) {
		int listIndex = -1;

		listIndex = natFindDeviceByDeviceHandle(deviceHandle);

		return listIndex;
	}

	public boolean add(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"add operation is not supported on read only list");
	}

	public void add(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"add operation is not supported on read only list");
	}

	public boolean contains(final Object object) {
		int listIndex = -1;
		int deviceHandle = -1;

		if (object == null) {
			try {
				throw new DeviceException(0, "Device object is NULL");
			} catch (DeviceException e) {
				e.printStackTrace();
			}
		}
		deviceHandle = ((DeviceImpl) object).getHandle();
		listIndex = findDevice(deviceHandle);

		return ((listIndex != -1) ? true : false);
	}

	public void destroy() {
		natDestroyDeviceList();
	}

	public Object set(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"set operation is not supported on read only list");
	}

	public Object remove(final int index) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"remove operation is not supported on read only list");
	}

	public boolean remove(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"remove operation is not supported on read only list");
	}

	public boolean removeAll() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"removeAll operation is not supported on read only list");
	}

	public Object get(final int index) throws IndexOutOfBoundsException {
		int deviceType = 0;
		Device device = null;

		if (index < 0 || index >= this.listSize) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}
		deviceType = natGetDeviceType(index);

		if (deviceType == DeviceType.MASS_STORAGE) {
			final StorageDeviceImpl storageDevice = new StorageDeviceImpl();
			natGetStorageDeviceFromIndex(index,
					(StorageDeviceImpl) storageDevice);
			device = storageDevice;

		} else if (deviceType == DeviceType.TUNER) {
			final TunerDeviceImpl tunerDevice = new TunerDeviceImpl();
			natGetTunerDeviceFromIndex(index, (TunerDeviceImpl) tunerDevice);
			device = tunerDevice;

		} else if (deviceType == DeviceType.WIFI) {
			final WifiDeviceImpl wifiDevice = new WifiDeviceImpl();
			natGetWifiDeviceFromIndex(index, wifiDevice);
			device = wifiDevice;
		} else if (deviceType == DeviceType.AUDIO) {
			final MicDeviceImpl micDevice = new MicDeviceImpl();
			natGetDeviceFromIndex(index, (DeviceImpl) micDevice);
			device = micDevice;
		} else if (deviceType == DeviceType.BLUETOOTH) {
			final BluetoothDeviceImpl bluetoothDevice = new BluetoothDeviceImpl();
			natGetDeviceFromIndex(index, (BluetoothDeviceImpl) bluetoothDevice);
			device = bluetoothDevice;
		} else {
			final DeviceImpl nonStoragedevice = new DeviceImpl();
			natGetDeviceFromIndex(index, (DeviceImpl) nonStoragedevice);
			device = nonStoragedevice;
		}
		return device;
	}

	public int size() {
		return this.listSize;
	}

	/* Native methods */

	private static native int natCreateDeviceList(DeviceListImpl deviceList,
			DeviceFilter fliter);

	private static native int natDestroyDeviceList();

	private static native int natGetDeviceType(int index);

	private static native int natGetDeviceFromIndex(int index, DeviceImpl device);

	private static native int natGetStorageDeviceFromIndex(int index,
			StorageDeviceImpl storageDevice);

	private static native int natGetTunerDeviceFromIndex(int index,
			TunerDeviceImpl tunerDevice);

	private static native int natFindDeviceByDeviceHandle(int deviceHandle);

	private static native int natGetWifiDeviceFromIndex(int index,
			WifiDeviceImpl device);

}
//[FEATURE_PLUGGABLE_DEVICE_END]//