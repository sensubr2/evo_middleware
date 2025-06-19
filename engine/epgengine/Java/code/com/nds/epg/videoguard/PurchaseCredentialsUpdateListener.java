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
 *  Task/Module Name    :  com.nds.epg.videoguard
 *  File Name           :  PurchaseCredentialsUpdateListener.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/
/**
 * <code>PurchaseCredentialsUpdateListener</code> interface is used to handle
 *  purchase credential update event that is triggered to indicate purchase 
 *  credentail update status(QR code response status). 
 *
 */
package com.nds.epg.videoguard;

public interface PurchaseCredentialsUpdateListener {

	/**
	 * This method is invoked to notify JEPG about purchase credential(like
	 * card slot freed or credit update) update status
	 *
	 * @param event
	 */
	public void notifyUpdate(PurchaseCredentialsUpdateEvent event);
}
//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//