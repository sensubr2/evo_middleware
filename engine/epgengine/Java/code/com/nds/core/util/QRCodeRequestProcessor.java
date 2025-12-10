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
 *  File Name           :  QRCodeRequestProcessor.java
 *  Author              :  sachpath
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.util;

import com.nds.core.daVinci.Canvas;

import com.nds.epg.appbase.JNI;

import com.nds.core.util.QRCodeEvent;
import com.nds.core.util.QRCodeRequestEvent;
import com.nds.core.util.QRCodeException;
import com.nds.core.util.QRCodeResponseListener;


public class QRCodeRequestProcessor implements QRCodeProcessor{

	/**
	     * Request type for QR Code
	*/
	public static final int QR_CODE_MW_REQ_TYPE_EPG_DATA = 0x03;

	/**
	* Method for generating the QR Code. EPG will pass appropriate string of input data, which will be used to generate the QR code(Image)
	* It will return the event with image information back to EPG.
	*/
	public void requestQRCode(final int requestType, final Object userData,
				final QRCodeResponseListener listener) throws QRCodeException {

			if (listener == null || userData==null){
	                    throw new IllegalArgumentException();
			}
			byte[] userDataArr = ((String)userData).getBytes();
			int len = userDataArr.length;

			if (JNI.ERROR == natRequestQRCode(requestType, userDataArr,len)) {
				throw new QRCodeException(QRCodeException.REQUEST_FAILED);
			}
			new PrivateQRCodeResponseHandler(listener);
		}

		private class PrivateQRCodeResponseHandler {
			private QRCodeResponseListener responseListener;


			 /* QRCodeResponse() should be first method of this class.*/

			private void qrCodeResponse(final int status, final int requestType) {
				QRCodeEvent event = null;
				Canvas qrCodeCanvas = null;
				final int dummyCoordinate = 0;
				final int dummyHightWidth = 10;

				if (status == QRCodeEvent.SUCCESS) {
					qrCodeCanvas = new Canvas("DYNAMIC_MEMORY", dummyCoordinate,
							dummyCoordinate, dummyHightWidth, dummyHightWidth);

					if (JNI.OK == natGetNativeCanvasReference(qrCodeCanvas)) {
						event = new QRCodeRequestEvent(status, requestType,
								qrCodeCanvas);
					} else {
						event = new QRCodeRequestEvent(QRCodeEvent.FAILURE,
								requestType);
					}
				} else {
					event = new QRCodeRequestEvent(status, requestType);
				}

				if(responseListener instanceof QRCodeResponseListener) {
					responseListener.onQRCodeResponse(event);
				}
			}

			protected PrivateQRCodeResponseHandler(final QRCodeResponseListener listener) {
				responseListener = listener;
				natAddQRCodeListener(this);
			}
		}

		static native int natRequestQRCode(int requestType, byte[] userData, int len);

		private static native void natAddQRCodeListener(
				PrivateQRCodeResponseHandler listener);

		private static native int natGetNativeCanvasReference(Canvas qrCodeCanvas);
}

//[FEATURE_GENERIC_QR_CODE_SUPPORT_END]//

