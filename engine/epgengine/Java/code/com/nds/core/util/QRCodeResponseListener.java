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
 *  File Name           :  QRCodeResponseListener.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.util;

/**
 * <code>QRCodeResponseListener</code> interface is used to handle
 *  {@link QRCodeEvent} event that is triggered to indicate QR code 
 *  request status.
 *
 */
public interface QRCodeResponseListener {
	
	/**
	 * QR code response notification
	 * 
	 *  @param event - QRCodeEvent object.
	 */
	public void onQRCodeResponse(QRCodeEvent event);
}
//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//