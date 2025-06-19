//[FEATURE_DUPM_SUPPORT_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.user.upm
 *  File Name           :  SubscriptionInfo.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         :  Interface to provide subscription info.
 *
 ******************************************************************************/
package com.nds.epg.user.upm;

/**
 * <code>SubscriptionInfo</code> provides interface for the subscription status.
 */
public interface SubscriptionInfo {
	/**
	 * Subscription enabled
	 */
	public static final int SUBSCRIPTION_DISABLED = 0;

	/**
	 * Subscription disabled
	 */
	public static final int SUBSCRIPTION_ENABLED = 1;

	/**
	 * Method to get the status of the subscription info.<br>
	 * It will tell whether the subscription is enabled or not.
	 * 
	 * @return int <br>
	 *         can be any of the below, {@link #SUBSCRIPTION_DISABLED},
	 *         {@link #SUBSCRIPTION_ENABLED}
	 */
	public int getStatus();
}
//[FEATURE_DUPM_SUPPORT_END]//

