package com.nds.droid.app.testcases.MultiProfile;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;

//Testcase for getting and checking default value of PR & VTI in client.h with XML data

public class testDefaultProfileSettings extends TestCase {

	User		  user 			= null;
	UserList 	  userList 		= null;
	TestCaseParam testCaseParam = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Inside Init of akado testDefaultProfileSettings");
		this.testCaseParam = param;
		
		return true;
	}

	public void execute() {
		TestLog.info("Inside execute of akado testDefaultProfileSettings");
		int parentalRating 	= ParameterExtractor.getIntParamValue(testCaseParam, "INPUT_PARENTAL_RATING_0");
		String startTime	= new String();
		startTime			= ParameterExtractor.getStringParamValue(testCaseParam, "INPUT_VIEWING_START_TIME_0");
		int viewingDuration = ParameterExtractor.getIntParamValue(testCaseParam, "INPUT_VIEWING_DURATION_0");

		TestLog.info("XML data of User 0- ParentalRating "+parentalRating);
		TestLog.info("XML data of User 0- StartTime "+startTime);
		TestLog.info("XML data of User 0- ViewingDuration "+viewingDuration);

		try {
			userList = UserManager.getInstance().getUserList();
			TestLog.info("after getUserList userList.size " + userList.size());

			//For user 0
			user = (User) userList.elementAt(0);

			TestLog.info("Client value of User 0 - Parental raiting:"
					+ user.getParentalRating());

			TestLog.info("Client value of User 0 - Viweing Start time:"
					+ user.getViewingTimeInformation().getStartTime());

			TestLog.info("Client value of User 0 - Viweing Start Duration:"
					+ user.getViewingTimeInformation().getDuration());

			if(parentalRating == user.getParentalRating() && startTime.equals(user.getViewingTimeInformation().getStartTime())
					&& viewingDuration == user.getViewingTimeInformation().getDuration()){

				setResult(PASS);
			}
			else{
				setResult(FAIL);
			}
			int parentalRating1 = ParameterExtractor.getIntParamValue(testCaseParam, "INPUT_PARENTAL_RATING_1");
			String startTime1	= new String();
			startTime1			= ParameterExtractor.getStringParamValue(testCaseParam, "INPUT_VIEWING_START_TIME_1");
			int viewingDuration1 = ParameterExtractor.getIntParamValue(testCaseParam, "INPUT_VIEWING_DURATION_1");

			TestLog.info("XML data of User 1 - ParentalRating "+parentalRating1);
			TestLog.info("XML data of User 1 - StartTime "+startTime1);
			TestLog.info("XML data of User 1 - ViewingDuration "+viewingDuration1);


			//For user 1
			user = (User) userList.elementAt(1);

			TestLog.info("Client value of User 1 - Parental raiting:"
					+ user.getParentalRating());

			TestLog.info("Client value of User 1 - Viweing Start time:"
					+ user.getViewingTimeInformation().getStartTime());

			TestLog.info("Client value of User 1 - Viweing Start Duration:"
					+ user.getViewingTimeInformation().getDuration());


			if(parentalRating1 == user.getParentalRating() && startTime1.equals(user.getViewingTimeInformation().getStartTime())
			   		&& viewingDuration1 == user.getViewingTimeInformation().getDuration()){

				setResult(PASS);
			}
			else{
				setResult(FAIL);
			}

		} catch (PersistentStoreException e) {
			e.printStackTrace();
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog.info("Inside unInit of akado testDefaultProfileSettings");
		if (userList.size() >= 2) {
			try {
				UserManager.getInstance().setActiveUser((User) userList.elementAt(0));
			} catch (NoSuchElementException e) {
				TestLog.info("NoSuchElementException "+e);
				setResult(FAIL);
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException "+e);
				setResult(FAIL);
			} catch (PersistentStoreException e) {
				TestLog.info("PersistentStoreException "+e);
				setResult(FAIL);
			}
		} else {
			setResult(FAIL);
		}
	}

}
