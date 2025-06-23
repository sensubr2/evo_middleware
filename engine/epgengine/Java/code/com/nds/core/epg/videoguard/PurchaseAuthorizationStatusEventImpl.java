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
 *  File Name           :  PurchaseAuthorizationStatusEventImpl.java
 *  Author              :  KaruppaiyaK
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.PurchaseAuthorizationStatusEvent;

/*
 * PurchaseAuthorizationStatusEventImpl provides the implementation for
 * PurchaseAuthorizationStatusEvent. This class provides getter for offerid or
 * assetid and its authorization status including expiry date & etc., This
 * interface suppose to be used only for the HE purchase case where verifier not
 * involved.
 */

public class PurchaseAuthorizationStatusEventImpl implements
		PurchaseAuthorizationStatusEvent {

	/*
	 * Expiration date of particular offerid or assetid.
	 */
	private long expiryDate;

	/*
	 * id represent either offerid or assetid.
	 */
	private long authorizeItemId;
	/*
	 * Authorization status of particular offerid or assetid.
	 */
	private int authorizationStatus;

	protected PurchaseAuthorizationStatusEventImpl() {
		this.authorizeItemId = 0;
		this.authorizationStatus = 0;
		this.expiryDate = 0;
	}

	/*
	 * Method returns the value set to setOfferIDs or setAssetIDs methods.
	 * 
	 * @return object for offer id or asset id. get id return value will be one
	 * of {@link AuthorizationAuxiliaryData#getOfferIDs()} or {@link
	 * AuthorizationAuxiliaryData#getAssetIDs()}
	 */
	public Object getId() {
		return new Long(this.authorizeItemId);
	}

	/*
	 * Method returns the authorization status for a particular offer id or
	 * asset id.
	 * 
	 * @return int the authorization Status. authorization status value will be
	 * one of {@link
	 * PurchaseAuthorizationStatusEvent#CONTENT_AUTHORIZATION_STATUS_UNKNOWN} or
	 * {@link
	 * PurchaseAuthorizationStatusEvent#CONTENT_AUTHORIZATION_STATUS_AUTHORIZED}
	 * or {@link
	 * PurchaseAuthorizationStatusEvent#CONTENT_AUTHORIZATION_STATUS_NOT_AUTHORIZED
	 * }
	 */
	public int getAuthorizationStatus() {
		return this.authorizationStatus;
	}

	/*
	 * Method returns the expiration date of particular offer id or asset id.
	 * 
	 * @return long the date and time in terms of seconds. That is, the number
	 * of seconds elapsed from 1980-Jan-6th.
	 */
	public long getExpiryDate() {
		return this.expiryDate;
	}

}
//[FEATURE_ENABLE_HEP_SUPPORT_END]//

