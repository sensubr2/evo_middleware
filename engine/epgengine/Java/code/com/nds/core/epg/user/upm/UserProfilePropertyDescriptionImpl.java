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
 *  File Name           :  UserProfilePropertyDescriptionImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         :  Manage User Profile property description information.
 *
 ******************************************************************************/
package com.nds.core.epg.user.upm;

/**
 * <code>UserProfilePropertyDescriptionImpl</code> provides implementation for the
 * UserProfilePropertyDescription interface.
 */
import com.nds.epg.user.upm.UserProfileProperty;
import com.nds.epg.user.upm.UserProfilePropertyDescription;

public class UserProfilePropertyDescriptionImpl implements
		UserProfilePropertyDescription {

	private UserProfileProperty property;
	private int status;

	protected UserProfilePropertyDescriptionImpl(
			final UserProfileProperty property) {
		this.property = property;
	}

	public int getStatus() {
		return this.status;
	}

	public UserProfileProperty getUserProfileProperty() {
		return this.property;
	}
}
//[FEATURE_DUPM_SUPPORT_END]//

