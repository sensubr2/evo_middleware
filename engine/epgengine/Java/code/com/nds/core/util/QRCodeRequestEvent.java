//[FEATURE_GENERIC_QR_CODE_SUPPORT_START]//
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
 *  Project Name        :  Generic QR Code
 *  Task/Module Name    :  com.nds.core.util
 *  File Name           :  QRCodeRequestEvent.java
 *  Author              :  sachpath
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.util;

import com.nds.core.daVinci.Canvas;

public class QRCodeRequestEvent implements QRCodeEvent{


	/**
	 * QR code canvas object 
	 */
	private Canvas qRCodeCanvas = null;

	/**
	 * QR code request status
	 */
	private int status;

	/**
	 * QR code request type
	 */
	private int requestType;

	public QRCodeRequestEvent(final int status, final int requestType)
	{
		this.status = status;
		this.requestType = requestType;
	}
	public QRCodeRequestEvent(final int status, final int requestType, final Canvas canvas) {
		this.status = status;
		this.requestType = requestType;
		this.qRCodeCanvas = canvas;
	}
	
	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.QRCodeEvent#getCanvas()
	 */
	public Canvas getCanvas() throws QRCodeException {
		if (status == FAILURE){
			throw new QRCodeException(QRCodeException.REQUEST_FAILED);
		}
		return qRCodeCanvas;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.QRCodeEvent#getStatus()
	 */
	public byte getStatus() {
		return (byte) status;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.QRCodeEvent#getRequestType()
	 */
	public int getRequestType() {
		return requestType;
	}
}
//[FEATURE_GENERIC_QR_CODE_SUPPORT_END]//