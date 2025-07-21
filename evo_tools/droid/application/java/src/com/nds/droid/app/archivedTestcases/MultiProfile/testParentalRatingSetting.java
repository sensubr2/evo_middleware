package com.nds.droid.app.testcases.MultiProfile;

import com.nds.core.util.OperationNotSupportedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.User;
import com.nds.epg.user.UserManager;

//Testcase for setParentalRating by setting diff values with IllegalArgumentException also
public class testParentalRatingSetting extends TestCase {

	private TestCaseParam testCaseParam  = null;
	private int 		  parentalRating = 0;
	private User 		  userObj		 = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Inside Init of akado testParentalRatingSetting");
		this.testCaseParam = param;
		try {
			userObj = UserManager.getInstance().getActiveUser();
		} catch (PersistentStoreException e) {
			e.printStackTrace();
			setResult(FAIL);
		}
		/* get the default value of parental rating */
		try {
			TestLog.info("get default value of parental rating "+ userObj.getParentalRating());
		} catch (OperationNotSupportedException e) {
			TestLog.info("OperationNotSupportedException "+e);
			setResult(FAIL);
		}
		return true;
	}

	public void execute() {

		TestLog.info("Inside execute of akado testParentalRatingSetting");
		parentalRating = ParameterExtractor.getIntParamValue(testCaseParam, "INPUT_PARENTAL_RATING");
		
		//setting & committing parental rating
		try {
			userObj.setParentalRating(parentalRating);
			try {
				userObj.commit();
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException "+e);
				setResult(FAIL);
			} catch (PersistentStoreException e) {
				TestLog.info("PersistentStoreException "+e);
				setResult(FAIL);
			}
			/* below lines for validating positive values */
			if (parentalRating == userObj.getParentalRating()) {
				TestLog.info("Parental rating values of set & get are equal "+ parentalRating);
				setResult(PASS);

			} else {
				setResult(FAIL);
			}

		} catch (IllegalArgumentException e) {
			// Comes here when setting the value is a -ve or greater than max value
			TestLog.info("IllegalArgumentException "+ parentalRating);
			setResult(PASS);
		} catch (OperationNotSupportedException e) {
			TestLog.info("OperationNotSupportedException "+e);
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog.info("Inside unInit of akado testParentalRatingSetting");
	}

}
