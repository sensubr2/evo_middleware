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
 *  File Name           :  UserProfileResponseImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         : Manage User Profile Response information.
 *
 ******************************************************************************/
package com.nds.core.epg.user.upm;

import com.nds.epg.appbase.JNI;
import com.nds.epg.user.upm.UserProfileException;
import com.nds.epg.user.upm.UserProfileProperty;
import com.nds.epg.user.upm.UserProfilePropertyDescription;
import com.nds.epg.user.upm.UserProfileRequest;
import com.nds.epg.user.upm.UserProfileResponse;

/**
 * <code>UserProfileResponseImpl</code> provides implementation for the
 * UserProfileResponse object.
 */
public class UserProfileResponseImpl implements UserProfileResponse {

	private UserProfilePropertyDescription[] propertyDesc;
	private int status;

	/**
	 * Protected constructor
	 * 
	 * @param request
	 * @throws UserProfileException
	 */
	protected UserProfileResponseImpl(final UserProfileRequest request)
			throws UserProfileException {
		final UserProfileProperty[] property = request.getUserProfileProperty();
		this.propertyDesc = new UserProfilePropertyDescription[property.length];

		for (int propLoop = 0; propLoop < property.length; propLoop++) {
			// Create an object and assign to the property to update the value.
			if (UserProfileRequest.REQUEST_TYPE_GET == request.getType()) {
				property[propLoop]
						.setValue(UserProfilePropertyImpl
								.createPropertyValueObject(property[propLoop]
										.getType()));
			}
			this.propertyDesc[propLoop] = new UserProfilePropertyDescriptionImpl(
					property[propLoop]);
		}

		final int ret = natGetUserProfileResponse(request);
		if (ret < JNI.OK) {
			throw new UserProfileException(UserProfileException.FAILED);
		}
	}

	public UserProfilePropertyDescription[] getUserProfilePropertyDescription() {
		return this.propertyDesc;
	}

	public int getStatus() {
		return this.status;
	}

	/* Native functions */
	private native int natGetUserProfileResponse(UserProfileRequest request);
}
//[FEATURE_DUPM_SUPPORT_END]//

