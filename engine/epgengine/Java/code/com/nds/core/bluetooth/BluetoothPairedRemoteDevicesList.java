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
 *  File Name           :  BluetoothPairedRemoteDevicesList.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  interface for paired bluetooth remote devices result list
 *
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

import java.util.NoSuchElementException;

import com.nds.core.util.ListIterator;

/**
 *
 * <code>BluetoothPairedRemoteDevicesList</code> interface provides a list of
 * informations for all the paired remote bluetooth devices currently paired
 * with the bluetooth adapter device in STB.<br>
 *
 * @see {@link AdapterServices#getPairedDevicesList()}
 */
public interface BluetoothPairedRemoteDevicesList extends ListIterator {
	/**
	 * Method will return the object at passed index.
	 */
	public Object elementAt(int index) throws NoSuchElementException;

	/**
	 * Method will return the current element at list Index.
	 */
	public Object getCurrentElement() throws NoSuchElementException;

	/**
	 * Method will return the current index of the List
	 */
	public int getCurrentIndex();

	/**
	 * Method will set the current Index at List.
	 */
	public void setCurrentIndex(int index) throws IndexOutOfBoundsException;

	/**
	 * Method will return the size of the List
	 */
	public int size();

	/**
	 * Method will check for further elements in the List
	 */
	public boolean hasMoreElements();

	/**
	 * Method will check weather List is Empty or Not.
	 */
	public boolean isEmpty();
}
//[FEATURE_BLUETOOTH_END]//
