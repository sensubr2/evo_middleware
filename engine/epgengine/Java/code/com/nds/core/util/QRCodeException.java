//[FEATURE_ENABLE_QR_CODE_SUPPORT_START]//
/****************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.util
 *  File Name           :  QRCodeException.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.util;

import com.nds.buildconfig.BuildConfig;

/**
 * <code>QRCodeException</code> class is used to throw exception if any
 * error occurs generating QR code.
 */
public class QRCodeException extends Exception {
	/**
	 * QR Code generation failed.
	 */
	public static final int REQUEST_FAILED = 1;

	/**
	 * Exception ID
	 */
	private int exceptionID;

	public QRCodeException() {
		super();
	}

	public QRCodeException(final int exceptionID) {
		this.exceptionID = exceptionID;
	}

	/**
	 * Gets the Exception Id of the exception that was thrown
	 *
	 * @return int identifier
	 */
	public int getExceptionId() {
		return this.exceptionID;
	}

	/**
	 * Gets the error message of the id specified
	 *
	 * @param exceptionID
	 *            exception identifier
	 *
	 * @return String message
	 */
	public static String getMessage(final int exceptionID) {

		String errMsg = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case REQUEST_FAILED:
				errMsg = "QR Code Generation Failed";
				break;
			default:
				errMsg = "Incorrect Exception ID";
				break;
			}
		}
		return errMsg;
	}
}
//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//