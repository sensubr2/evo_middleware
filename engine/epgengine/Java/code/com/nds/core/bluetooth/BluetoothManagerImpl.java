/* ****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Bluetooth extension to STB
 *  Task/Module Name    :  Proj.com.nds.core.bluetooth
 *  File Name           :  BluetoothManagerImpl.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Implements BluetoothManager Interface for Bluetooth
 *  						Adapter management
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

import java.util.Vector;
import com.nds.epg.appbase.JNI;
import com.nds.core.pluggable.device.BluetoothDevice;
import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;

public class BluetoothManagerImpl extends BluetoothManager {

	private BluetoothPairingStatusHandler bluetoothPairingStatusHandler = null;
	private BluetoothPairingConfirmationRequestHandler bluetoothPairingConfirmationRequestHandler = null;
	private BluetoothDevice bluetoothDevice = null;
	private BluetoothAdapter bluetoothAdapter = null;

	public BluetoothManagerImpl() {
	}

	public void configureDevice(BluetoothDevice device)
			throws BluetoothException {
		if (device == null) {
			throw new IllegalArgumentException();
		}
		this.bluetoothDevice = device;

		this.bluetoothAdapter = new BluetoothAdapterImpl();

		if (natGetBluetoothAdapterInfo(bluetoothDevice.getHandle(),
				bluetoothAdapter) != JNI.OK) {
			throw new BluetoothException(
					BluetoothException.ADAPTER_INFO_GET_FAILED);
		}
	}

	public BluetoothAdapter getBluetoothAdapter() throws BluetoothException {
		if (this.bluetoothAdapter == null) {
			throw new BluetoothException(
					BluetoothException.ADAPTER_INFO_GET_FAILED);
		}
		return this.bluetoothAdapter;
	}

	public void addBluetoothPairingStatusListener(
			BluetoothPairingStatusListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (bluetoothPairingStatusHandler == null) {
			this.bluetoothPairingStatusHandler = new BluetoothPairingStatusHandler();
		}
		bluetoothPairingStatusHandler
				.registerBluetoothPairingStatusListener(listener);
		System.out
				.println("addBluetoothPairingStatusListener: added listener: "
						+ listener);
	}

	public void removeBluetoothPairingStatusListener(
			BluetoothPairingStatusListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (bluetoothPairingStatusHandler != null) {
			bluetoothPairingStatusHandler
					.deRegisterBluetoothPairingStatusListener(listener);
		}
	}

	public void addBluetoothPairingConfirmationRequestListener(
			BluetoothPairingConfirmationRequestListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (bluetoothPairingConfirmationRequestHandler == null) {
			this.bluetoothPairingConfirmationRequestHandler = new BluetoothPairingConfirmationRequestHandler();
		}
		bluetoothPairingConfirmationRequestHandler
				.registerBluetoothPairingConfirmationRequestListener(listener);
		System.out
				.println("addBluetoothPairingConfirmationRequestListener: added listener: "
						+ listener);
	}

	public void removeBluetoothPairingConfirmationRequestListener(
			BluetoothPairingConfirmationRequestListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (bluetoothPairingConfirmationRequestHandler != null) {
			bluetoothPairingConfirmationRequestHandler
					.deRegisterBluetoothPairingConfirmationRequestListener(listener);
		}
	}

	protected void setAdapterProperty(int adapterProperty,
			Object adapterPropertyDataObject) throws BluetoothException {
		if (natSetBluetoothAdapterInfo(bluetoothAdapter.getId(),
				adapterProperty, adapterPropertyDataObject) != JNI.OK) {
			throw new BluetoothException(
					BluetoothException.ADAPTER_STATE_SET_FAILED);
		}
	}

	private class BluetoothPairingStatusHandler {
		/*
		 * Vector that maintains the Bluetooth pairing status listener objects
		 */
		private Vector bluetoothPairingStatusListenerList = null;

		/*
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/*
		 * Callback method registered with native to get the Bluetooth pairing
		 * status event
		 */
		public void notifyBluetoothPairingStatus(int adapterId,
				int requestHandle, int pairingStatus) {
			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			BluetoothPairingStatusEvent pairingStatusEvent = new BluetoothPairingStatusEventImpl(
					adapterId, requestHandle, pairingStatus);

			if (bluetoothAdapter.getId() == adapterId) {
				System.out
						.println("notifyBluetoothPairingStatus: bluetoothPairingStatusListenerList.size() : "
								+ bluetoothPairingStatusListenerList.size());
				for (int i = 0; i < bluetoothPairingStatusListenerList.size(); i++) {

					if (((AbstractListener) (bluetoothPairingStatusListenerList
							.elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {

						final BluetoothPairingStatusListener listener = (BluetoothPairingStatusListener) ((AbstractListener) (bluetoothPairingStatusListenerList
								.elementAt(i))).getListener();
						/* Notify listeners */
						System.out
								.println("notifyBluetoothPairingStatus: calling notifyPairingStatus for  listener : "
										+ listener);
						listener.notifyPairingStatus(pairingStatusEvent);
					}
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil
						.synchronize(bluetoothPairingStatusListenerList);

				if (bluetoothPairingStatusListenerList.size() == 0) {
					natSetBluetoothPairingStatusCallback(null);
				}
			}

			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/*
		 * Default constructor.
		 */
		public BluetoothPairingStatusHandler() {
			bluetoothPairingStatusListenerList = new Vector(0, 5);
		}

		/*
		 * Method to register Bluetooth status Listener.
		 */
		private void registerBluetoothPairingStatusListener(
				BluetoothPairingStatusListener listener) {
			AbstractListener abstractListenerObj = null;

			if (bluetoothPairingStatusListenerList.size() == 0) {
				natSetBluetoothPairingStatusCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {

				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			/* add abstract listener object to the list of listeners registered */
			if (null == (AbstractListenerUtil.getAbstractListener(
					bluetoothPairingStatusListenerList, listener))) {
				bluetoothPairingStatusListenerList
						.addElement(abstractListenerObj);
			}
		}

		/*
		 * Method to de-register Bluetooth status Listener.
		 */
		private void deRegisterBluetoothPairingStatusListener(
				BluetoothPairingStatusListener listener) {

			if (bluetoothPairingStatusListenerList.size() > 0) {
				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(
								bluetoothPairingStatusListenerList, listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {

						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {

						bluetoothPairingStatusListenerList.removeElement(obj);
					}
				}

				if (bluetoothPairingStatusListenerList.size() == 0) {
					natSetBluetoothPairingStatusCallback(null);
				}
			}
		}
	}

	private class BluetoothPairingConfirmationRequestHandler {
		/*
		 * Vector that maintains the Bluetooth pairing status listener objects
		 */
		private Vector bluetoothPairingConfirmationRequestListenerList = null;

		/*
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/*
		 * Callback method registered with native to get the Bluetooth pairing
		 * status event
		 */
		public void notifyBluetoothPairingConfirmationRequest(int adapterId,
				int requestHandle, String remoteAddress, int pairingRequest,
				int passkey, String pincode) {
			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			BluetoothPairingConfirmationRequestEvent pairingConfirmationRequest = new BluetoothPairingConfirmationRequestEventImpl(
					adapterId, requestHandle, remoteAddress, pairingRequest,
					passkey, pincode);

			if (bluetoothAdapter.getId() == adapterId) {
				System.out
						.println("notifyBluetoothPairingConfirmationRequest: bluetoothPairingConfirmationRequestListenerList.size() : "
								+ bluetoothPairingConfirmationRequestListenerList
										.size());
				for (int i = 0; i < bluetoothPairingConfirmationRequestListenerList
						.size(); i++) {

					if (((AbstractListener) (bluetoothPairingConfirmationRequestListenerList
							.elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {

						final BluetoothPairingConfirmationRequestListener listener = (BluetoothPairingConfirmationRequestListener) ((AbstractListener) (bluetoothPairingConfirmationRequestListenerList
								.elementAt(i))).getListener();
						/* Notify listeners */
						System.out
								.println("notifyBluetoothPairingConfirmationRequest: calling notifyPairingConfirmationRequest for listener: "
										+ listener);
						listener.notifyPairingConfirmationRequest(pairingConfirmationRequest);
					}
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil
						.synchronize(bluetoothPairingConfirmationRequestListenerList);

				if (bluetoothPairingConfirmationRequestListenerList.size() == 0) {
					natSetBluetoothPairingConfirmationRequestCallback(null);
				}
			}

			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/*
		 * Default constructor.
		 */
		public BluetoothPairingConfirmationRequestHandler() {
			bluetoothPairingConfirmationRequestListenerList = new Vector(0, 5);
		}

		/*
		 * Method to register Bluetooth status Listener.
		 */
		private void registerBluetoothPairingConfirmationRequestListener(
				BluetoothPairingConfirmationRequestListener listener) {
			AbstractListener abstractListenerObj = null;

			if (bluetoothPairingConfirmationRequestListenerList.size() == 0) {
				natSetBluetoothPairingConfirmationRequestCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {

				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			if (null == (AbstractListenerUtil.getAbstractListener(
					bluetoothPairingConfirmationRequestListenerList, listener))) {
				bluetoothPairingConfirmationRequestListenerList
						.addElement(abstractListenerObj);
			}
		}

		/*
		 * Method to de-register Bluetooth status Listener.
		 */
		private void deRegisterBluetoothPairingConfirmationRequestListener(
				BluetoothPairingConfirmationRequestListener listener) {

			if (bluetoothPairingConfirmationRequestListenerList.size() > 0) {
				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(
								bluetoothPairingConfirmationRequestListenerList,
								listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {

						bluetoothPairingConfirmationRequestListenerList
								.removeElement(obj);
					}
				}

				if (bluetoothPairingConfirmationRequestListenerList.size() == 0) {
					natSetBluetoothPairingConfirmationRequestCallback(null);
				}
			}
		}
	}

	private static native int natGetBluetoothAdapterInfo(
			int bluetoothAdapterId, BluetoothAdapter adapter);

	private static native int natSetBluetoothAdapterInfo(
			int bluetoothAdapterId, int adapterProperty,
			Object adapterPropertyDataObject);

	private static native void natSetBluetoothPairingStatusCallback(
			BluetoothPairingStatusHandler bluetoothPairingStatushandler);

	private static native void natSetBluetoothPairingConfirmationRequestCallback(
			BluetoothPairingConfirmationRequestHandler bluetoothPairingConfirmationRequestHandler);
}
//[FEATURE_BLUETOOTH_END]//
