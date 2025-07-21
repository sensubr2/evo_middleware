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
 *  File Name               :   PI_004_GetResponseWithInvalidRequestInput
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
import com.nds.epg.user.upm.UserProfileResponse;
import com.nds.epg.user.upm.UserProfileResponseStatus;

/* TestCase Description - 
 * [Steps]-
 * 1. Get an object of User Profile Provider
 * 2. Create user profile property using createUserProfileProperty(
 *    UserProfilePropertyType.PROPERTY_TYPE_SUBSCRIPTION_TYPE);
 * 3. Create request object provider.createUserProfileRequest(
 *    UserProfileRequest.REQUEST_TYPE_GET, property);
 * 4. send the request to the user profile manager request.send();
 * 5. if send returns STATUS_ASYNCHRONOUS cancel the request by
 *    request.cancel();
 * 6. Get response object with already canceled request input 
 *    provider.getUserProfileResponse(request);
 */

public class PI_004_GetResponseWithInvalidRequestInput extends TestCase {

	// Create user property for subscription info
	UserProfileProperty[] property1 = new UserProfileProperty[1];
	UserManager userManager;
	UserProfileProvider provider;
	UserProfileRequest request;
	boolean tcStatus;
	String tcName = "PI_004_GetResponseWithInvalidRequestInput";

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
			// Create the request object
			request = provider.createUserProfileRequest(UserProfileRequest.REQUEST_TYPE_GET, property1);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException:" + e.getMessage());
		}
		int status = -1;
		try {
			// Send the request to the user profile manager
			status = request.send();
		} catch (UserProfileException e) {
			TestLog.info("UserProfileException");
		}

		if (UserProfileRequest.STATUS_ASYNCHRONOUS == status || status == UserProfileRequest.STATUS_SYNCHRONOUS) {
			TestLog.info("request sent is handled ASynchronously ");
			try {
				request.cancel();
			} catch (UserProfileException e) {
				TestLog.info("UserProfileException");
			}
			// get response object with invalid request
			UserProfileResponse response = null;
			try {
				response = provider.getUserProfileResponse(request);
			} catch (UserProfileException e) {
				// TODO Auto-generated catch block
				e.printStackTrace();
			}

			if (response != null) {

				int responseStatus = response.getStatus();

				if (UserProfileResponseStatus.SUCCESS == responseStatus) {
					TestLog.info("Subscription status is success");
				} else {
					TestLog.info("Subscription status is - " + responseStatus);
				}
			} else {
				TestLog.info("response object is null");
				tcStatus = true;
			}

		}
	}

	public void unInit() {
		TestLog.info(tcName + ": uninit() start");

		// Clean up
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
