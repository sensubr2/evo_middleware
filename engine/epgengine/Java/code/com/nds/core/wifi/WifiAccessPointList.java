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
 *  File Name           :  WifiAccessPointList.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  interface for Wifi scan results
 *
 *
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

import java.util.NoSuchElementException;

import com.nds.core.util.ListIterator;

/**
 *
 * <code>WifiAccessPointInfoList</code> interface provides a list of
 * informations for all the scanned access point devices.<br>
 *
 * @see {@link WifiManager#getScanResults()}
 */
public interface WifiAccessPointList extends ListIterator {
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
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//