//[FEATURE_ENABLE_HEP_SUPPORT_START]//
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
 *  File Name           :  PurchaseAuthorizationStatusEvent.java
 *  Author              :  KaruppaiyaK
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.videoguard;

/**
 * <code>PurchaseAuthorizationStatusEvent</code> provides the authorization
 * status. This event will be notified in
 * {@link PurchaseAuthorizationStatusUpdateListener#notifyUpdate()} This
 * interface suppose to be used only for the HE purchase case where verifier not
 * involved.
 */

public interface PurchaseAuthorizationStatusEvent { 

	/**
	 * This Constant is used by application to differentiate actual values from
	 * object initialization values.
	 */
	public static final byte CONTENT_AUTHORIZATION_STATUS_UNKNOWN = 0x00;

	/**
	 * This Constant is used by application to check whether a particular offer
	 * id or asset id is authorized.
	 */
	public static final byte CONTENT_AUTHORIZATION_STATUS_AUTHORIZED = 0x01;

	/**
	 * This Constant is used by application to check whether a particular offer
	 * id or asset id is unauthorized.
	 */
	public static final byte CONTENT_AUTHORIZATION_STATUS_NOT_AUTHORIZED = 0x02;

	/**
	 * Method returns the value set to setOfferIDs or setAssetIDs methods.
	 * 
	 * @return object for offer id or asset id. get id return value will be one
	 *         of {@link AuthorizationAuxiliaryData#getOfferIDs()} or
	 *         {@link AuthorizationAuxiliaryData#getAssetIDs()}
	 */
	public Object getId();

	/**
	 * Method returns the authorization status for a particular offer id or
	 * asset id.
	 * 
	 * @return int the authorization Status. authorization status value will be
	 *         one of
	 *         {@link PurchaseAuthorizationStatusEvent#CONTENT_AUTHORIZATION_STATUS_UNKNOWN}
	 *         or
	 *         {@link PurchaseAuthorizationStatusEvent#CONTENT_AUTHORIZATION_STATUS_AUTHORIZED}
	 *         or
	 *         {@link PurchaseAuthorizationStatusEvent#CONTENT_AUTHORIZATION_STATUS_NOT_AUTHORIZED}
	 */
	public int getAuthorizationStatus();

	/**
	 * Method returns the expiration date of particular offer id or asset id.
	 * 
	 * @return integer the date and time in terms of seconds.
	 */
	public long getExpiryDate();

}
//[FEATURE_ENABLE_HEP_SUPPORT_END]//

