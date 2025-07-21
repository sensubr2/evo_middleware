/* ***************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.NPVR.ProvisioningInfo
 *  File Name               :   PI_006_CreateProfileRequestWithInvalidRequestType
 *  Author                  :   Pratap Singh
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.NPVR.ProvisioningInfo;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.upm.UserProfileException;
import com.nds.epg.user.upm.UserProfileProperty;
import com.nds.epg.user.upm.UserProfilePropertyType;
import com.nds.epg.user.upm.UserProfileProvider;
import com.nds.epg.user.upm.UserProfileRequest;

/* TestCase Description - 
 * [Steps]-
 * 1. Create user profile property using 
 *    createUserProfileProperty(UserProfilePropertyType.PROPERTY_TYPE_SUBSCRIPTION_TYPE);
 * 2. Create request object provider.createUserProfileRequest(
 *    REQUEST_TYPE_INVALID, property);
 */

public class PI_006_CreateProfileRequestWithInvalidRequestType extends TestCase {

	// Create user property for subscription info
	UserProfileProperty[] property1 = new UserProfileProperty[1];
	UserManager userManager;
	UserProfileProvider provider;
	UserProfileRequest request;
	boolean tcStatus;
	String tcName = "PI_006_CreateProfileRequestWithInvalidRequestType";
	static int REQUEST_TYPE_INVALID = -1;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(tcName + ": init() start");

		userManager = UserManager.getInstance();
		provider = userManager.getUserProfileProvider();
		try {
			property1[0] = provider.createUserProfileProperty(UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException:" + e.getMessage());
		}
		return true;
	}

	public void execute() {
		TestLog.info(tcName + ": execute() start");

		try {

			request = provider.createUserProfileRequest(REQUEST_TYPE_INVALID, property1);
		} catch (IllegalArgumentException e) {
			tcStatus = true;
			TestLog.info("IllegalArgumentException:" + e.getMessage());
		}

	}

	public void unInit() {
		TestLog.info(tcName + ": uninit() start");
		try {
			if (request != null)
				request.destroy();
		} catch (UserProfileException e1) {
			TestLog.info(tcName + " UserProfileException " + e1.getMessageId());
		}
		if (tcStatus) {
			TestLog.info(tcName + ": PASS");
			setResult(PASS);
		} else {
			TestLog.info(tcName + ": FAIL");
			setResult(FAIL);
		}
	}

}
