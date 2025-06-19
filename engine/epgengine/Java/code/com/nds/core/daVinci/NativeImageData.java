/* ***************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iTV Engine
*  Task/Module Name    :  com.nds.core.daVinci.NativeImageData
*  File Name           :  NativeImageData.java
*  Author              :  Surendra Singh
*  Originated          :
*  Description         :  Interface for Native Image data.
*
*****************************************************************************/
package com.nds.core.daVinci;

/**
 * public class to provide an interface to get native image byte array.
 */
public class NativeImageData {

	public static long INVALID_HANDLE = -1;

	/**
	 * Integr to store the Request handle. MDM needs request handle and
	 * dataHandle to free memory.
	 */
	private long requestHandle;

	/**
	 * private handle for image byte array and contains the reference of Native
	 * byte array
	 */
	private long dataHandle;

	/**
	 * Integer to store size of Native byte array
	 */
	private long dataLength;

	/**
	 * Default constructor.
	 */
	public NativeImageData() {
		this.requestHandle = NativeImageData.INVALID_HANDLE;
		this.dataHandle = NativeImageData.INVALID_HANDLE;
		this.dataLength = 0;
	}

	/**
	 * Method to get data handle which is required to create canvas object.
	 */
	public long getHandle() {
		return this.dataHandle;
	}

	/**
	 * Method to dispose Lower layer memory. JEPG shall call dispose() to free
	 * memory.
	 */
	public void dispose() {
		natDispose();
	}

	/* Native methods */
	private native void natDispose();
}
