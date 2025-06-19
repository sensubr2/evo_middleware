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
 *  Project Name        :  WiFi extension to STB
 *  Task/Module Name    :  Proj.com.nds.core.wifi
 *  File Name           :  WifiAccessPointListImpl.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Implements WifiAccessPointList
 *
 *
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

import java.util.NoSuchElementException;
import java.util.Vector;

/**
 *
 * <p>
 * <code>WifiAccessPointInfoListImpl</code> provides implementation for
 * <code>WifiAccessPointInfoList</code>
 * </p>
 *
 */
public class WifiAccessPointListImpl extends Vector implements
		WifiAccessPointList {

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
	protected WifiAccessPointListImpl() {
		/* Default constructor */
	}
	
	/*
	 * Protected constructor that returns the <code>WifiAccessPointList</code>
	 * object.
	 * 
	 * @throws - WifiException - if list creation fails.
	 */
	protected WifiAccessPointListImpl(int deviceHandle,
			WifiAccessPointFilter filter) throws WifiException {
		// get the scan info list size
		int retVal = WifiManager.JNI_ERROR;

		final int size = natGetWifiAccessPointScanCount(deviceHandle, filter);
		if (size > 0) {
			// Adding WifiAccessPointInfo objects to the list
			for (int i = 0; i < size; i++) {
				try {
					this.addElement(new WifiAccessPointImpl(deviceHandle));
				} catch (Exception e) {
					retVal = WifiManager.JNI_ERROR;
					e.printStackTrace();
					break;
				}
			}
			// Get the list from native
			retVal = natGetAccessPointInfoList(deviceHandle, super.elementData,
					0, size);
			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e2) {
				retVal = WifiManager.JNI_ERROR;
			}
		}

		if (retVal != WifiManager.JNI_OK) {
			throw new WifiException(
					WifiException.SCAN_INFO_LIST_CREATION_FAILED);
		}
	}
	/*
	 * (non-Javadoc)
	 *
	 * @see java.util.Vector#elementAt(int)
	 */
	public Object elementAt(int index) throws NoSuchElementException {
		WifiAccessPoint accessPoint = null;
		try {
			accessPoint = (WifiAccessPoint) (super.elementAt(index));
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		return accessPoint;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiAccessPointInfoList#getCurrentElement()
	 */
	public Object getCurrentElement() throws NoSuchElementException {
		WifiAccessPoint accessPoint = null;
		try {
			accessPoint = (WifiAccessPoint) (super.elementAt(this.listIndex));
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		return accessPoint;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiAccessPointInfoList#getCurrentIndex()
	 */
	public int getCurrentIndex() {
		return this.listIndex;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiAccessPointInfoList#hasMoreElements()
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
	 * @see com.nds.core.wifi.WifiAccessPointInfoList#setCurrentIndex(int)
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
		WifiAccessPoint obj = null;
		try {
			obj = (WifiAccessPoint) super.elementAt(this.listIndex - 1);
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		this.lastRet = this.listIndex;
		this.listIndex--;
		return obj;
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
		WifiAccessPoint obj = null;
		try {
			obj = (WifiAccessPoint) super.elementAt(this.lastRet);
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		this.listIndex = this.lastRet;
		this.lastRet++;
		return obj;
	}	

	/* Native Methods */
	private static native int natGetWifiAccessPointScanCount(int deviceHandle,WifiAccessPointFilter filter);

	private static native int natGetAccessPointInfoList(int deviceHandle,
			Object[] obj, int startIndex, int listSize);

}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//
