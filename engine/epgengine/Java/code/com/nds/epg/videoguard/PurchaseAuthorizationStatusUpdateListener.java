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
 *  Task/Module Name    :  com.nds.epg.videoguard
 *  File Name           :  PurchaseAuthorizationStatusUpdateListener.java
 *  Author              :  KaruppaiyaK
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.videoguard;

/**
 * 
 * <code>PurchaseAuthorizationStatusUpdateListener</code> interface is used to
 * handle authorization status update event that is triggered to indicate
 * particular offer id or asset id authorization status. This interface suppose
 * to be used only for the HE purchase case where verifier not involved.
 * 
 */

public interface PurchaseAuthorizationStatusUpdateListener {

	/**
	 * status failure.
	 */
	public static final byte FAILURE = 0x00;

	/**
	 * status success
	 */
	public static final byte SUCCESS = 0x01;

	/**
	 * This method is invoked to notify JEPG about whether a particular offer id
	 * or asset id is authorized or not.
	 * 
	 * @param requestTag
	 *            the tag value returned while call requestAuthorization().
	 * @param statusList
	 *            it will be null if the reponseStatus is FAILURE. if the
	 *            reponseStatus is SUCCESS, it will be the list/array of object
	 *            of type {@link PurchaseAuthorizationStatusEvent}
	 */
	public void notifyUpdate(long requestTag, int reponseStatus,
			PurchaseAuthorizationStatusEvent[] statusList);
}
//[FEATURE_ENABLE_HEP_SUPPORT_END]//
