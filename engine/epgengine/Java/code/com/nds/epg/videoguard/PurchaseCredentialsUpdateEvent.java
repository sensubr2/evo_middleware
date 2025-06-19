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
 *  File Name           :  PurchaseCredentialsUpdateEvent.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.videoguard;

/**
 * <code>PurchaseCredentialsUpdateEvent</code> class provides the credential 
 * update status. This event will be notified in 
 * {@link PurchaseCredentialsUpdateListener#notifyUpdate()}
 */
public interface PurchaseCredentialsUpdateEvent {
	/**
	 * status failure.
	 */
	public static final byte FAILURE = 0x00;

	/**
	 * status success
	 */
	public static final byte SUCCESS = 0x01;

	/**
	 * Method returns a byte to indicate the purchase Credential update status
	 * in case of IPPV purchase or purchase status in case of OPPV
	 * 
	 * @return byte {@link #SUCCESS} or {@link #FAILURE}
	 */
	public byte getUpdateStatus();

	/**
	 * Method which returns PPV type.
	 * 
	 * @return int {@link #PPVType} 
	 */
	public int getPpvType();
}
//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//