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
 *  File Name               :   PI_001_GetSubscriptionStatus
 *  Author                  :   Pratap Singh
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.NPVR.ProvisioningInfo;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.upm.ServerInfo;
import com.nds.epg.user.upm.SubscriptionInfo;
import com.nds.epg.user.upm.UserProfileException;
import com.nds.epg.user.upm.UserProfileProperty;
import com.nds.epg.user.upm.UserProfilePropertyDescription;
import com.nds.epg.user.upm.UserProfilePropertyType;
import com.nds.epg.user.upm.UserProfileProvider;
import com.nds.epg.user.upm.UserProfileRequest;
import com.nds.epg.user.upm.UserProfileResponse;
import com.nds.epg.user.upm.UserProfileResponseStatus;

/* TestCase Description - Get subscription status 
 * [Steps]-
 * 1. Create user profile property using 
 * createUserProfileProperty(UserProfilePropertyType.PROPERTY_TYPE_SUBSCRIPTION_TYPE);
 * 2. Create request object
 * provider.createUserProfileRequest(UserProfileRequest.REQUEST_TYPE_GET, property);
 * 3. send the request to the user profile manager request.send();
 * 4. Query for the response provider.getUserProfileResponse(request);
 * 5. Query status from response object response.getStatus();
 */
public class PI_001_GetSubscriptionStatus extends TestCase {

	// Create user property for subscription info
	UserProfileProperty[] property1 = new UserProfileProperty[1];
	UserManager userManager;
	UserProfileProvider provider;
	UserProfileRequest request;
	boolean tcStatus;
	String tcName = "PI_001_GetSubscriptionStatus";

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(tcName + ": init() start");

		userManager = UserManager.getInstance();
		provider = userManager.getUserProfileProvider();

		try {
			property1[0] = provider.createUserProfileProperty(UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException:" + e.getMessage());
		}

		TestLog.info("!!!!!!!!!!! Waiting for 1 MIN: for initial request !!!!!!!!!");

        // Added for testing
		stall(1 * 10 * 1000);
		TestLog.info("!!!!!!!!!!! Waiting completed for initial request !!!!!!!!!");

		return true;
	}

	public void execute() {
		TestLog.info(tcName + ": execute() start");

		TestLog.info("Create Subscription status request");

		try {
			// Create the request object
			request = provider.createUserProfileRequest(UserProfileRequest.REQUEST_TYPE_GET, property1);
		} catch (IllegalArgumentException e1) {
			TestLog.info("IllegalArgumentException:" + e1.getMessage());
		}

		TestLog.info("Send Subscription status request");

		int status = -1;
		try {
			// Send the request to the user profile manager
			status = request.send();
		} catch (UserProfileException e) {
			TestLog.info("UserProfileException");
		}

		TestLog.info("request sent: status = "+status);

		if (UserProfileRequest.STATUS_SYNCHRONOUS == status || UserProfileRequest.STATUS_ASYNCHRONOUS == status) {

			TestLog.info("request sent is handled Synchronously ");

			// Application can query the response,
			UserProfileResponse response = null;

			try {
				response = provider.getUserProfileResponse(request);
			} catch (UserProfileException e) {
				TestLog.info(tcName + "  User Profile Exception ");
				e.printStackTrace();
			} catch (IllegalArgumentException e1) {
			    TestLog.info(tcName + "  Illegal argument Exception ");
			} catch (NullPointerException e1) {
			    TestLog.info(tcName + "  NullPointerException ");
			}

			int responseStatus = response.getStatus();
			TestLog.info("responseStatus = "+responseStatus);
			if ((UserProfileResponseStatus.SUCCESS == responseStatus) ||
			    (UserProfileResponseStatus.PARTIAL == responseStatus)) {
				UserProfilePropertyDescription[] propDesc = response.getUserProfilePropertyDescription();
				printPropertyDescription(propDesc);
				TestLog.info("Subscription status is success");
				tcStatus = true;
			} else {
				TestLog.info("Subscription status is - " + status);
			}
		}
	}
	
	public void printPropertyDescription(final UserProfilePropertyDescription[] propDesc) {
		TestLog.info("printPropertyDescription: length = "+propDesc.length);
		for (int i = 0; i < propDesc.length; i++) {
			UserProfileProperty prop = propDesc[i]
					.getUserProfileProperty();
			TestLog.info("property type = "+prop.getType());
			switch (prop.getType()) {
			case UserProfilePropertyType.PROPERTY_TYPE_HOUSE_HOLD_ID:
				String houseHoldId = (String) prop.getValue();
				TestLog.info("House hold id string = "
						+ houseHoldId);
				break;
			case UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO:
				SubscriptionInfo subInfo = (SubscriptionInfo) prop
						.getValue();
				TestLog.info("nPVR subscription status = "
						+ subInfo.getStatus());
				break;
			case UserProfilePropertyType.PROPERTY_TYPE_CMDC_SERVER_INFO:
			case UserProfilePropertyType.PROPERTY_TYPE_UPM_SERVER_INFO:
			case UserProfilePropertyType.PROPERTY_TYPE_PPS_SERVER_INFO:
				ServerInfo servInfo = (ServerInfo)prop.getValue();
				TestLog.info("Server Info: type = " + servInfo.getType());
				break;
			}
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
