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
 *  File Name           :  QRCodeProcessor.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.util;

/**
 * <code>QRCodeProcessor</code> interface to generate QR code. 
 */
public interface QRCodeProcessor {
//[FEATURE_ENABLE_QR_CODE_SUPPORT_START]//
	/**
	 * Method to generate the QR(Quick response)code. The generated QR code will
	 * be notified using the listener passed.
	 * 
	 * @param requestType
	 *            Source or/and reason for QR code generation. requestType will
	 *            be specific to class which implements QRCodeProcessor
	 *
	 * @param object
	 *            Depending on request type Object should be passed.
	 *            If it is not required can be ignored.
	 *
	 * @param listener
	 *            QRCodeResponseListener
	 * 
	 * @throws QRCodeException
	 *             with message ID {@link QRCodeException#REQUEST_FAILED} in
	 *             case of request failure.
	 *             
	 * @throws IllegalArgumentException
	 *             in case invalid type is passed or null listener is passed or wrong Object
	 *             is passed.
	 */

	public abstract void requestQRCode(int requestType, Object userData,
			QRCodeResponseListener listener) throws QRCodeException;
//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//	
}
