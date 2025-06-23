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
 *  Task/Module Name    :  com.nds.core.pluggable.device                  		*
 *  File Name           :  DeviceManagerImpl.java	     	        			*
 *  Author              :  Rajesh Jain                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Implementation of DeviceManager class     			*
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

import java.util.Vector;
import com.nds.core.ObjectNotCreatedException;
import com.nds.core.STBException;

import com.nds.core.pluggable.device.audiodevice.micdevice.MicDeviceImpl;
import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;

/**
 * <p>
 * <code>DeviceManagerImpl</code> is an implementation of DeviceManager class.
 * </p>
 */

public class DeviceManagerImpl extends DeviceManager {

	private DeviceConnectionHandler deviceHandler = null;
	private DeviceValidationHandler deviceValidationHandler = null;

	/*
	 * DeviceManagerImpl Constructor
	 */
	protected DeviceManagerImpl() {
		this.deviceHandler = new DeviceConnectionHandler();
		this.deviceValidationHandler = new DeviceValidationHandler();
	}

	public void addConnectionListener(final DeviceConnectionListener listener)
			throws IllegalArgumentException {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		deviceHandler.addDeviceEventListener(listener);
	}

	public void removeConnectionListener(final DeviceConnectionListener listener)
			throws IllegalArgumentException {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		deviceHandler.removeDeviceEventListener(listener);
	}

	public DeviceList getDeviceList(final DeviceFilter filter)
			throws ObjectNotCreatedException {
		return new DeviceListImpl(filter);
	}

	public int getValidationMode() throws STBException {
		int validationMode = -1;
		validationMode = natGetValidationMode();
		if (validationMode < 0) {
			throw new STBException(STBException.NVRAM_GET_FAILED);
		}
		return validationMode;
	}

	public void setValidationMode(final int validationMode)
			throws IllegalArgumentException, STBException {
		if ((validationMode < ValidationMode.DISABLE)
				|| (validationMode > ValidationMode.ENABLE)) {
			throw new IllegalArgumentException("Invalid Validation Mode");
		}
		if (natSetValidationMode(validationMode) == -1) {
			throw new STBException(STBException.NVRAM_SET_FAILED);
		}
	}

	public void addDeviceValidationListener(
			final DeviceValidationListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		deviceValidationHandler.addDeviceValidationListener(listener);
	}

	public void removeDeviceValidationListener(
			final DeviceValidationListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		deviceValidationHandler.removeDeviceValidationListener(listener);
	}

	public DeviceValidationReport getValidationReport(final Device device)
			throws STBException {

		if (device == null) {
			throw new IllegalArgumentException();
		}

		if (device.getHandle() == DeviceImpl.ILLEGAL_HANDLE) {
			throw new STBException(STBException.ILLEGAL_ARGUMENT);
		}

		return (DeviceValidationReport) new DeviceValidationReportImpl(device);

	}

	private class DeviceConnectionHandler {

		private Vector deviceConnectionListenerList = null;

		/*
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		public void event(final int actionType, final int deviceHandle,
				final int deviceType) {
			for (int i = 0; i < deviceConnectionListenerList.size(); i++) {

				// Notify the EPG only if the listener state is STATE_ALIVE
				if (((AbstractListener) (deviceConnectionListenerList
						.elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
					Device device = createDeviceObject(deviceHandle, deviceType);

					DeviceConnectionListener listener = (DeviceConnectionListener) ((AbstractListener) (deviceConnectionListenerList
							.elementAt(i))).getListener();					
					listener.deviceStatusChanged(device, actionType);

				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(deviceConnectionListenerList);

				if (deviceConnectionListenerList.size() == 0) {
					natSetDeviceConnectionHandlerCallback(null);
				}
			}

			handlerState = AbstractListenerUtil.STATE_INACTIVE;
			

		}

		/*
		 * Default constructor.
		 */
		public DeviceConnectionHandler() {
			deviceConnectionListenerList = new Vector(0, 5);
		}


		private void addDeviceEventListener(
				DeviceConnectionListener listener) {
			AbstractListener abstractListenerObj = null;

			if (deviceConnectionListenerList.size() == 0) {
				natSetDeviceConnectionHandlerCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				// If a listener is added in same notification callback contest
				// mark the sate as STATE_TO_ADD
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			// add abstract listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					deviceConnectionListenerList, listener))) {
				deviceConnectionListenerList.addElement(abstractListenerObj);
			}
		}

        private void removeDeviceEventListener(
                DeviceConnectionListener listener) {

            if (deviceConnectionListenerList.size() > 0) {

                AbstractListener obj = AbstractListenerUtil
                        .getAbstractListener(deviceConnectionListenerList,
                                listener);
                if (obj != null) {
                    if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
                            || (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
                        // If a should not be removed in same notification
                        // callback contest. It will be removed only after the
                        // notification is over
                        obj.setState(AbstractListener.STATE_TO_REMOVE);
                        this.handlerState = AbstractListenerUtil.STATE_DIRTY;
                    } else {
                        // remove listener object from the list of listeners
                        // registered
                        deviceConnectionListenerList.removeElement(obj);
                    }
                }

                if (deviceConnectionListenerList.size() == 0) {
                    natSetDeviceConnectionHandlerCallback(null);
				}
			}
		}
	}

	private class DeviceValidationHandler {

		/*
		 * Vector that maintains the listener objects
		 */
		private Vector deviceValidationListenerList = null;

		/*
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		public void notifyDeviceValidation(final int deviceHandle,
				final int deviceType) {

			for (int i = 0; i < deviceValidationListenerList.size(); i++) {

				// Notify the EPG only if the listener state is STATE_ALIVE
				if (((AbstractListener) (deviceValidationListenerList
						.elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
					final Device device = createDeviceObject(deviceHandle, deviceType);
					final DeviceValidationReport validationReport = new DeviceValidationReportImpl(
							device);

					final DeviceValidationListener listener = (DeviceValidationListener) ((AbstractListener) (deviceValidationListenerList
							.elementAt(i))).getListener();

					listener.notifyDeviceValidation(validationReport);

				}
			}

			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(deviceValidationListenerList);

				if (deviceValidationListenerList.size() == 0) {
					natSetDeviceValidationHandlerCallback(null);
				}
			}

			handlerState = AbstractListenerUtil.STATE_INACTIVE;

		}

		/*
		 * Default constructor.
		 */
		public DeviceValidationHandler() {
			deviceValidationListenerList = new Vector(0, 5);
		}

		private void addDeviceValidationListener(
				final DeviceValidationListener listener) {
			AbstractListener abstractListenerObj = null;

			if (deviceValidationListenerList.size() == 0) {
				natSetDeviceValidationHandlerCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				// If a listener is added in same notification callback contest
				// mark the sate as STATE_TO_ADD
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			// add abstract listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					deviceValidationListenerList, listener))) {
				deviceValidationListenerList.addElement(abstractListenerObj);
			}
		}

		/*
		 * Method to de-register Wifi status Listener.
		 */
		private void removeDeviceValidationListener(
				final DeviceValidationListener listener) {

			if (deviceValidationListenerList.size() > 0) {

				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(deviceValidationListenerList,
								listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						// If a should not be removed in same notification
						// callback contest. It will be removed only after the
						// notification is over
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						// remove listener object from the list of listeners
						// registered
						deviceValidationListenerList.removeElement(obj);
					}
				}

				if (deviceValidationListenerList.size() == 0) {
					natSetDeviceValidationHandlerCallback(null);
				}
			}
		}
	}

	private Device createDeviceObject(final int deviceHandle,
			final int deviceType) {
		Device device = null;
		switch (deviceType) {
		case DeviceType.MASS_STORAGE:
			final StorageDeviceImpl storageDevice = new StorageDeviceImpl();
			natGetStorageDeviceFromDeviceHandle(deviceHandle,
					(StorageDeviceImpl) storageDevice);
			device = storageDevice;
			break;

		case DeviceType.TUNER:
			final TunerDeviceImpl tunerDevice = new TunerDeviceImpl();
			natGetTunerDeviceFromDeviceHandle(deviceHandle,
					(TunerDeviceImpl) tunerDevice);
			device = tunerDevice;
			break;

		case DeviceType.WIFI:
			// Create WiFi device instance
			final WifiDeviceImpl wifiDevice = new WifiDeviceImpl();
			natGetWifiDeviceCapability(deviceHandle, wifiDevice);
			device = wifiDevice;
			break;

		case DeviceType.AUDIO:
			final MicDeviceImpl micDevice = new MicDeviceImpl();
			natGetDeviceFromDeviceHandle(deviceHandle, (DeviceImpl) micDevice);
			device = micDevice;
			break;
			
		case DeviceType.BLUETOOTH:
			// Create Bluetooth device instance
			final BluetoothDeviceImpl bluetoothDevice = new BluetoothDeviceImpl();
			natGetDeviceFromDeviceHandle(deviceHandle, (DeviceImpl) bluetoothDevice);
			device = bluetoothDevice;
			break;
		//[FEATURE_USB_CAM_START]//		
		case DeviceType.USB_CAM:			
			// Create USBCAM device instance
			USBCAMDeviceImpl usbCAMDevice = new USBCAMDeviceImpl();
			natGetDeviceFromDeviceHandle(deviceHandle, (DeviceImpl) usbCAMDevice);
			device = usbCAMDevice;
			break;
		//[FEATURE_USB_CAM_END]//			
		default:
			final DeviceImpl nonStoragedevice = new DeviceImpl();
			natGetDeviceFromDeviceHandle(deviceHandle,
					(DeviceImpl) nonStoragedevice);
			device = nonStoragedevice;
			break;
		}
		return device;
	}

	/* Native methods */
	private static native void natSetDeviceConnectionHandlerCallback(
			DeviceConnectionHandler deviceHandler);

	private static native int natGetDeviceFromDeviceHandle(int deviceHandle,
			DeviceImpl device);

	private static native int natGetStorageDeviceFromDeviceHandle(
			int deviceHandle, StorageDeviceImpl storageDevice);

	private static native int natGetTunerDeviceFromDeviceHandle(
			int deviceHandle, TunerDeviceImpl tunerDevice);

	/* Native method to get the validation Mode */
	private static native int natGetValidationMode();

	/* Native method to Set the validation Mode */
	private static native int natSetValidationMode(int validationMode);

	/* Native method to get wifi device capabilities */
	public static native int natGetWifiDeviceCapability(int deviceHandle,
			WifiDeviceImpl wifideviceObj);

	private static native int natSetDeviceValidationHandlerCallback(
			DeviceValidationHandler deviceHandler);

}
//[FEATURE_PLUGGABLE_DEVICE_END]//
