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
 *  File Name           :  BluetoothPairedRemoteDevicesListImpl.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Implements BluetoothPairedRemoteDevicesList Interface for Bluetooth
 *  						Paired Remote Devices List
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

import java.util.NoSuchElementException;
import java.util.Vector;

import com.nds.epg.appbase.JNI;

public class BluetoothPairedRemoteDevicesListImpl extends Vector implements
		BluetoothPairedRemoteDevicesList {
	/*
	 * Index pointing to the current element in the list.
	 */
	private int listIndex = 0;

	/**
	 * Index of element returned by most recent call to next or previous. Reset
	 * to -1 if this element is deleted by a call to remove.
	 */
	private int lastRet = 0;

	/*
	 * Default protected constructor
	 */
	protected BluetoothPairedRemoteDevicesListImpl() {
		/* Default constructor */
	}

	/*
	 * Protected constructor that returns the
	 * <code>BluetoothPairedRemoteDevicesList</code> object.
	 *
	 * @throws - BluetoothException - if list creation fails.
	 */
	protected BluetoothPairedRemoteDevicesListImpl(int bluetoothAdapterId)
			throws BluetoothException {

		int retVal = JNI.ERROR;

		final int size = natGetNumOfPairedDevices(bluetoothAdapterId);
		if (size > 0) {

			for (int i = 0; i < size; i++) {
				try {
					this.addElement(new BluetoothPairRemoteDeviceImpl());
				} catch (Exception e) {
					retVal = JNI.ERROR;
					e.printStackTrace();
					break;
				}
			}

			retVal = natGetRemoteDeviceInfoList(bluetoothAdapterId,
					super.elementData, 0, size);
			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e2) {
				retVal = JNI.ERROR;
			}
		}

		if (retVal != JNI.OK) {
			throw new BluetoothException(
					BluetoothException.PAIRED_DEVICES_FETCH_FAILED);
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see java.util.Vector#elementAt(int)
	 */
	public Object elementAt(int index) throws NoSuchElementException {
		BluetoothPairRemoteDevice device = null;
		try {
			device = (BluetoothPairRemoteDevice) (super.elementAt(index));
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		return device;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.core.bluetooth.BluetoothPairedRemoteDevicesList#getCurrentElement
	 * ()
	 */
	public Object getCurrentElement() throws NoSuchElementException {
		BluetoothPairRemoteDevice device = null;
		try {
			device = (BluetoothPairRemoteDevice) (super
					.elementAt(this.listIndex));
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		return device;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.core.bluetooth.BluetoothPairedRemoteDevicesList#getCurrentIndex()
	 */
	public int getCurrentIndex() {
		return this.listIndex;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.core.bluetooth.BluetoothPairedRemoteDevicesList#hasMoreElements()
	 */
	public boolean hasMoreElements() {
		return this.hasNext();
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see java.util.Vector#isEmpty()
	 */
	public boolean isEmpty() {
		boolean isEmpty = false;
		if (this.size() == 0) {
			isEmpty = true;
		}
		return isEmpty;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.core.bluetooth.BluetoothPairedRemoteDevicesList#setCurrentIndex(
	 * int)
	 */
	public void setCurrentIndex(int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= this.size()) {
			throw new IndexOutOfBoundsException();
		}
		this.listIndex = index;
		this.lastRet = index;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see java.util.Vector#size()
	 */
	public int size() {
		return super.size();
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListIterator#hasPrevious()
	 */
	public boolean hasPrevious() {
		boolean isPrevAvaliable = false;
		if (this.listIndex > 0) {
			isPrevAvaliable = true;
		}
		return isPrevAvaliable;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListIterator#nextIndex()
	 */
	public int nextIndex() throws NoSuchElementException {
		if (hasPrevious()) {
			return this.listIndex - 1;
		}
		throw new NoSuchElementException();
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListIterator#previous()
	 */
	public Object previous() throws NoSuchElementException {
		BluetoothPairRemoteDevice device = null;
		try {
			device = (BluetoothPairRemoteDevice) super
					.elementAt(this.listIndex - 1);
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		this.lastRet = this.listIndex;
		this.listIndex--;
		return device;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListIterator#previousIndex()
	 */
	public int previousIndex() throws NoSuchElementException {
		if (hasPrevious()) {
			return listIndex - 1;
		}
		throw new NoSuchElementException();
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.Iterator#hasNext()
	 */
	public boolean hasNext() {
		boolean isNextAvaliable = false;
		if (this.lastRet < this.size()) {
			isNextAvaliable = true;
		}
		return isNextAvaliable;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.Iterator#next()
	 */
	public Object next() {
		BluetoothPairRemoteDevice device = null;
		try {
			device = (BluetoothPairRemoteDevice) super.elementAt(this.lastRet);
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		this.listIndex = this.lastRet;
		this.lastRet++;
		return device;
	}

	private static native int natGetNumOfPairedDevices(int bluetoothAdapterId);

	private static native int natGetRemoteDeviceInfoList(
			int bluetoothAdapterId, Object[] obj, int startIndex, int listSize);
}
//[FEATURE_BLUETOOTH_END]//
