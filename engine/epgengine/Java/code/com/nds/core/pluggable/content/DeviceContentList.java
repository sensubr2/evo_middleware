/* ***************************************************************************
 *  Copyright (c) 2017  : CISCO systems.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Core EPG Engine
 *  Task/Module Name    :  com.nds.core.pluggable.device.content
 *  File Name           :  DeviceContentList.java
 *  Author              :  Sairam
 *  Originated          :
 *
 *
 ******************************************************************************/
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_START]//
package com.nds.core.pluggable.content;

import java.util.NoSuchElementException;
import com.nds.core.util.ListIterator;

/**
 *
 * <code>DeviceContentList</code> interface provides a list of media cotents
 * available in the device.<br>
 *
 * @see {@link DeviceContentManager#getDeviceContentList()}
 */
public interface DeviceContentList extends ListIterator {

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
	 * Method will return the size of the device content List
	 */
	public int size();

	/**
	 * Method will check whether List is Empty or Not.
	 */
	public boolean isEmpty();

	/**
	 * Method to destroy the list. Once this function is called then Application
	 * should not use the List object for any further query.
	 */
	public void destroy();

}
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_END]//
