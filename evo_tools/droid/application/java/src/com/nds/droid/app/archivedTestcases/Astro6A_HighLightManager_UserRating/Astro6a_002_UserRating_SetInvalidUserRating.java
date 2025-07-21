package com.nds.droid.app.testcases.Astro6A_HighLightManager_UserRating;

/* Test case to check if User profile exception is thrown when value for invalid rating value */

import java.util.Hashtable;

import com.nds.core.util.InvalidLocatorException;
import com.nds.core.util.Locator;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.upm.*;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.*;

public class Astro6a_002_UserRating_SetInvalidUserRating extends TestCase
		implements UserProfileRequestListener {

	private TestCaseParam tcp = null;
	UserManager usermanager = UserManager.getInstance();
	UserProfileProvider provider = usermanager.getUserProfileProvider();
	UserProfileRequest request;
	UserProfileResponse response;
	// UserProfileResponseStatus profilestatus;
	private int profilestatus;
	private int status;
	private boolean isPassed;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(" inside init");

		// user property data
		Hashtable reqData = new Hashtable();

		if (Astro6A_HighLightManager_UserRatingSuite.eventLocator == null) {
			TestLog.debug("Event locator is null");
			return false;
		} else {
			
			TestLog.debug("event locator type "
					+ Astro6A_HighLightManager_UserRatingSuite.eventLocator
							.getType());
			reqData.put(new Integer(UserProfilePropertyFilterTypes.LOCATOR),
					Astro6A_HighLightManager_UserRatingSuite.eventLocator);
			reqData.put(new Integer(UserProfilePropertyFilterTypes.PROFILE_ID),
					new Integer(10));
			reqData.put(new Integer(UserProfilePropertyFilterTypes.PANEL_ID),
					new Integer(100));
		}
		// User rating value
			TestLog.debug("user rating being set :"
					+ ParameterExtractor.getIntParamValue(tcp, "value"));
			Integer userRatingValue = new Integer(ParameterExtractor
					.getIntParamValue(tcp, "value"));

			if (userRatingValue == null) {
				isPassed = true;
			}
			// Create user property for set user rating
			TestLog.debug("Property being set for user");
			UserProfileProperty[] property = new UserProfileProperty[1];
			property[0] = provider
					.createUserProfileProperty(UserProfilePropertyType.PROPERTY_TYPE_USER_RATING);
			property[0].setInputData(reqData);
			property[0].setValue(userRatingValue);

			if (property == null) {
				TestLog.debug("Property is null");
				return false;
			}

			// Create request
			TestLog.debug("creating request");
			request = provider.createUserProfileRequest(
					UserProfileRequest.REQUEST_TYPE_SET, property);

			TestLog.debug("registering listener");
			request.registerUserProfileRequestListener(this);

		
		return true;
	}

	public void notifyResponse(UserProfileResponseEvent responseEvent) {

		try {
			response = provider.getUserProfileResponse(responseEvent
					.getRequest());
		} catch (UserProfileException e) {
			TestLog.debug("User profile exception");
		}

		profilestatus = response.getStatus();

		TestLog.debug("Got Asynchronus callback " + profilestatus);

		TestLog.debug("test Case failed");

		setResult(FAIL);

	}

	public void execute() {
		TestLog.debug("inside execute");

		try {
			status = request.send();
			TestLog.debug("request sent");
		} catch (UserProfileException e) {
			TestLog.debug("Got User profile exception : " + e.getMessageId());

		}
		if (status == UserProfileRequest.STATUS_ASYNCHRONOUS) {
			TestLog.debug("Asynchronus callback Test case Failed");
			setResult(FAIL);

		}
		if (status == UserProfileRequest.STATUS_SYNCHRONOUS) {

			try {
				response = provider.getUserProfileResponse(request);
			} catch (UserProfileException e) {
				TestLog.debug("User profile exception");
			}
			profilestatus = response.getStatus();
			TestLog.debug("Got Synchronus callback " + profilestatus);
			TestLog.debug("Testcase failed");
			setResult(FAIL);

		}

	}

	public void unInit() {
		TestLog.debug("inside uninit");

		try {
			request.destroy();
		} catch (UserProfileException e) {
			TestLog.debug("userprofile exception");
		}
		usermanager = null;
		provider = null;
		request = null;
		response = null;
	}

}