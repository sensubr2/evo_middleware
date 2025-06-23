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
 *  File Name           :  UserProfileResponseEventImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :  
 *
 *  Description         : Interface to deal with User Profile Manager
 *                        Response Event
 *
 ******************************************************************************/
package com.nds.core.epg.user.upm;

import com.nds.epg.user.upm.UserProfileRequest;
import com.nds.epg.user.upm.UserProfileResponseEvent;

/**
 * <code>UserProfileResponseEventImpl</code> provides implementation for the
 * UserProfileResponseEvent object.
 */
public class UserProfileResponseEventImpl implements UserProfileResponseEvent {

	private UserProfileRequest request;

	/**
	 * Protected constructor
	 */
	protected UserProfileResponseEventImpl(final UserProfileRequest request) {
		this.request = request;
	}

	public UserProfileRequest getRequest() {
		return this.request;
	}
}
//[FEATURE_DUPM_SUPPORT_END]//
