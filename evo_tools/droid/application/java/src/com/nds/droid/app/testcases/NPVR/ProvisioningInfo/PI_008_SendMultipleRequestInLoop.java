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
 *  Task/Module Name        :   com.nds.droid.app.testcases.NPVR.ProvisioningInfo;
 *  File Name               :   PI_008_SendMultipleRequestInLoop
 *  Author                  :   Pratap Singh
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.NPVR.ProvisioningInfo;

import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.upm.UserProfileException;
import com.nds.epg.user.upm.UserProfileProperty;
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
public class PI_008_SendMultipleRequestInLoop extends TestCase implements TimerListener {

	// Create user property for subscription info
	UserProfileProperty[] property1 = new UserProfileProperty[1];
	UserManager userManager;
	UserProfileProvider provider;
	UserProfileRequest request;
	boolean tcStatus;
	String tcName = "PI_008_SendMultipleRequestInLoop";
	private int counter = 0;
	TimerManager timerManager;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(tcName + ": init() start");

		userManager = UserManager.getInstance();
		provider = userManager.getUserProfileProvider();

		boolean returnStatus = true;

		try {
			property1[0] = provider.createUserProfileProperty(UserProfilePropertyType.PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException:" + e.getMessage());
			returnStatus = false;
		}
		timerManager = TimerManager.getInstace();
		try {
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e) {
			TestLog.info(tcName + "InvalidParameterException ");
		}

		return returnStatus;
	}

	public void execute() {
		TestLog.info(tcName + ": execute() start");
		timerManager.setWaitTime(60 * 1000);
		stall(20 * 60 * 1000);
	}

	public void unInit() {
		TestLog.info(tcName + ": uninit() start");
		try {
			if (request != null)
				request.destroy();
		} catch (UserProfileException e1) {
			TestLog.info(tcName + " UserProfileException " + e1.getMessageId());
		}
		// Clean up
		try {
			request.destroy();
		} catch (UserProfileException e) {
			TestLog.info("UserProfileException");
		}
		if (tcStatus) {
			TestLog.info(tcName + ": PASS");
			setResult(PASS);
		} else {
			TestLog.info(tcName + ": FAIL");
			setResult(FAIL);
		}
	}

	public void waitTimeComplete() {

		int status = -1;
		System.out.println(" WAIT TIME :: Counter number " + counter);
		try {
			// Create the request object
			request = provider.createUserProfileRequest(UserProfileRequest.REQUEST_TYPE_GET, property1);
			TestLog.info(tcName + "  Creating request ");
			// Send the request to the user profile manager
			status = request.send();
		} catch (UserProfileException e) {
			TestLog.info("UserProfileException " + e.getMessageId());
			System.out.println("UserProfileException " + e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException:" + e.getMessage());
			System.out.println("IllegalArgumentException:" + e.getMessage());
		}

		if (UserProfileRequest.STATUS_SYNCHRONOUS == status || UserProfileRequest.STATUS_ASYNCHRONOUS == status) {

			TestLog.info("request sent is handled Synchronously ");
			System.out.println("request sent is handled Synchronously ");
			// Application can query the response,
			UserProfileResponse response = null;

			try {
				response = provider.getUserProfileResponse(request);
			} catch (UserProfileException e) {
				TestLog.info(tcName + "  User Profile Exception " + e.getMessageId());
			}

			int responseStatus = response.getStatus();
			if (UserProfileResponseStatus.SUCCESS == responseStatus) {
				TestLog.info("Subscription status is success .  Counter " + counter);
				System.out.println("Subscription status is success");
				tcStatus = true;
			} else {
				TestLog.info("Subscription status is - " + status);
				System.out.println("Subscription status is - " + status);
				tcStatus = false;
			}

		} else {

			TestLog.info(tcName + "  STATUS IS UNKNOWN " + status);
			System.out.println(tcName + "WAIT TIME ::  STATUS IS UNKNOWN " + status);
			tcStatus = false;
		}
		try {
			request.destroy();
		} catch (UserProfileException e) {
			TestLog.info(tcName + " UserProfileException " + e.getMessageId());
		}
		if (counter++ < 10) {
			timerManager.setWaitTime(1000);
			stall(10 * 1000);
			System.out.println("WAIT TIME :: Setting Timer again. counter nmbr " + counter);
		} else {
			stall(0);
			System.out.println("Setting stall to 0");

		}
	}
}