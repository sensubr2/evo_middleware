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
 *  File Name           :  WifiWpsConnectionInfoImpl.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Contains wifi WPS access point connection info
 *
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

import com.nds.core.util.OperationNotSupportedException;

/**
 * <p>
 * <code>WifiWpsConnectInfoImpl</code> provides implementation for
 * WifiConnectInfo interface.
 * </p>
 */
public class WifiWpsConnectionInfoImpl extends WifiConnectionInfoImpl{

	/*
	 * protected constructor
	 */
	protected WifiWpsConnectionInfoImpl(int deviceHandle)throws WifiException
	{
		if (natGetWpsConnectionInfo(deviceHandle,this) != WifiManager.JNI_OK) {
			throw new WifiException(WifiException.GET_WPS_CONNECT_INFO_FAILED);
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiConnectionInfo#setEncryptionAlg(int)
	 */
	public void setEncryptionAlg(int encryptionAlg)
			throws IllegalArgumentException, OperationNotSupportedException {

		throw new OperationNotSupportedException(
				OperationNotSupportedException.SET_OPERATION_NOT_SUPPORTED);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiConnectionInfo#setEncryptionKey(byte[])
	 */
	public void setEncryptionKey(byte[] key) throws NullPointerException,
			OperationNotSupportedException {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.SET_OPERATION_NOT_SUPPORTED);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiConnectionInfo#setEncryptionType(int)
	 */
	public void setEncryptionType(int encryptionType)
			throws IllegalArgumentException, OperationNotSupportedException {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.SET_OPERATION_NOT_SUPPORTED);
	}
	private static native int natGetWpsConnectionInfo(int deviceHandle,
			WifiConnectionInfo obj);
}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//
