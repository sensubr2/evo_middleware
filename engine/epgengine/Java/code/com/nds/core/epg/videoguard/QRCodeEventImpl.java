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
 *  Task/Module Name    :  com.nds.core.epg.videoguard
 *  File Name           :  QRCodeEventImpl.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.epg.videoguard;

import com.nds.core.daVinci.Canvas;
import com.nds.core.util.QRCodeEvent;
import com.nds.core.util.QRCodeException;

public class QRCodeEventImpl implements QRCodeEvent{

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

	public QRCodeEventImpl(final int status, final int requestType)
	{
		this.status = status;
		this.requestType = requestType;
	}
	public QRCodeEventImpl(final int status, final int requestType, final Canvas canvas) {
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
//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//