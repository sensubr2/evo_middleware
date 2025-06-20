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
 *  Task/Module Name    :  com.nds.core.epg.user.upm
 *  File Name           :  SubscriptionInfoImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :  
 *
 *  Description         : Manage Subscription information.
 *
 ******************************************************************************/
package com.nds.core.epg.user.upm;

import com.nds.epg.user.upm.SubscriptionInfo;

/**
 * <code>SubscriptionInfoImpl</code> provides implementation for the
 * SubscriptionInfo object.
 */
public class SubscriptionInfoImpl implements SubscriptionInfo {
	private int status;

	protected SubscriptionInfoImpl() {
		this.status = 0;
	}

	public int getStatus() {
		return this.status;
	}
}
//[FEATURE_DUPM_SUPPORT_END]//

