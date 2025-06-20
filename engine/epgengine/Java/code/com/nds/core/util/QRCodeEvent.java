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
 *  File Name           :  QRCodeEvent.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.util;

import com.nds.core.daVinci.Canvas;

/**
 * <code>QRCodeEvent</code> interface provides the QR code generate
 * update status. This event will be notified in
 * {@link QRCodeResponseListener#onQRCodeResponse()}
 */
public interface QRCodeEvent {
	/**
	 * Status success.
	 */
	public static final byte SUCCESS = 0x00;

	/**
	 * Status failure.
	 */
	public static final byte FAILURE = 0x01;

	/** This method returns QR code canvas object.
	 *
	 * @return Canvas
	 *
	 * @throws QRCodeException
	 * 		if QR code generation was failed.
	 */
	public Canvas getCanvas() throws QRCodeException;

	/**
	 * This return QR code generation status.
	 *
	 * @return byte {@link #SUCCESS} generate QR code success. {@link #FAILURE}
	 *         generate QR code failed.
	 */
	public byte getStatus();

    /**
     * This returns requestType, which was set during {@link QRCodeProcessor#requestQRCode}
     *
     */
    public int getRequestType();
}
//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//