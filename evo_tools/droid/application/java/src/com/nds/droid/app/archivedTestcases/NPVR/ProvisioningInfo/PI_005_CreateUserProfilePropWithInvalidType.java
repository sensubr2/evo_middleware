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
 *  File Name               :   PI_005_CreateUserProfilePropWithInvalidType
 *  Author                  :   Pratap Singh
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.NPVR.ProvisioningInfo;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.upm.UserProfileProperty;
import com.nds.epg.user.upm.UserProfileProvider;
import com.nds.epg.user.upm.UserProfileRequest;

/* TestCase Description - 
 * [Steps]-
 * 1. Create user profile property using 
 *    createUserProfileProperty(PROPERTY_TYPE_INVALID_TYPE);
 */

public class PI_005_CreateUserProfilePropWithInvalidType extends TestCase {

	// Create user property for subscription info
	UserProfileProperty[] property1 = new UserProfileProperty[1];
	boolean tcStatus;
	String tcName = "PI_005_CreateUserProfilePropWithInvalidType";
	static int PROPERTY_TYPE_INVALID = -1;
	UserManager userManager;
	UserProfileProvider provider;
	UserProfileRequest request;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(tcName + ": init() start");
		userManager = UserManager.getInstance();
		provider = userManager.getUserProfileProvider();
		return true;
	}

	public void execute() {
		TestLog.info(tcName + ": execute() start");

		try {
			property1[0] = provider.createUserProfileProperty(PROPERTY_TYPE_INVALID);
		} catch (IllegalArgumentException e) {
			tcStatus = true;
			TestLog.info(tcName + "IllegalArgumentException:" + e.getMessage());
		}
	}

	public void unInit() {
		TestLog.info(tcName + ": uninit() start");

		if (tcStatus) {
			TestLog.info(tcName + ": PASS");
			setResult(PASS);
		} else {
			TestLog.info(tcName + ": FAIL");
			setResult(FAIL);
		}
	}

}
