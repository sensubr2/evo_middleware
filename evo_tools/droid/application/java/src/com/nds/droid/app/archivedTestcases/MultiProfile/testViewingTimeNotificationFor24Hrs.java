package com.nds.droid.app.testcases.MultiProfile;

import java.util.NoSuchElementException;

import com.nds.core.util.OperationNotSupportedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.ViewingTimeInformation;
import com.nds.epg.user.ViewingTimeListener;
import com.nds.epg.user.ViewingTimeStatusEvent;

//Testcase for viewing time notification for 24 hrs
public class testViewingTimeNotificationFor24Hrs extends TestCase implements ViewingTimeListener {
	
	private UserList 				userList		 = null;
	private TestCaseParam 			testCaseParam	 = null;
	private String 					viewingStartTime = null;
	private int 					viewingDuration	 = 0;
	private static int 				MAX_DURATION 	 = 1440;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Inside Init of testViewingTimeNotificationFor24Hrs");
		this.testCaseParam = param;
		
		return true;
	}

	public void execute() {
		TestLog.info("Inside execute of testViewingTimeNotificationFor24Hrs");
		
		// read the start time and duration from XML
		viewingStartTime = ParameterExtractor.getStringParamValue(testCaseParam, "INPUT_VIEWING_START_TIME");
		viewingDuration = ParameterExtractor.getIntParamValue(testCaseParam, "INPUT_VIEWING_DURATION");
		TestLog.info("viewingStartTime " + viewingStartTime);
		TestLog.info("viewingDuration " + viewingDuration);

		/* Get user object */
		try {
			userList = UserManager.getInstance().getUserList();
		} catch (PersistentStoreException e) {
			TestLog.info("PersistentStoreException "+e);
			setResult(FAIL);
		}

		if (userList.size() >= 2) {
			// setting & commit viewing time information
			User user = (User) userList.elementAt(1);
			ViewingTimeInformation info = user.getViewingTimeInformation();
			info.setDuration(viewingDuration);
			info.setStartTime(viewingStartTime);
			user.setViewingTimeInformation(info);
			try {
				user.commit();
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException "+e);
				setResult(FAIL);
			} catch (PersistentStoreException e) {
				TestLog.info("PersistentStoreException "+e);
				setResult(FAIL);
			}
			/* getting fresh list after commit */
			try {
				userList = UserManager.getInstance().getUserList();
			} catch (PersistentStoreException e) {
				TestLog.info("PersistentStoreException "+e);
				setResult(FAIL);
			}
			User freshUser = (User) userList.elementAt(1);
			try {
				UserManager.getInstance().setActiveUser(freshUser);
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException "+e);
				setResult(FAIL);
			} catch (PersistentStoreException e) {
				TestLog.info("PersistentStoreException "+e);
				setResult(FAIL);
			}

			int viwingTimeStatus = UserManager.getInstance().getViewingTimeStatus();
			TestLog.info("viwingTimeStatus " + viwingTimeStatus);
			
			if ((freshUser.getViewingTimeInformation().getDuration() == MAX_DURATION)
					&& viwingTimeStatus == ViewingTimeStatusEvent.VIEWING_ALLOWED) {
				TestLog.info("Viewing time notification - VIEWING_ALLOWED");
				setResult(PASS);
			} else {
				UserManager.getInstance().addViewingTimeListener(this);				
			}
		}
	}

	public void unInit() {
		TestLog.info("Inside unInit of testViewingTimeNotificationFor24Hrs");

		try {
			UserManager.getInstance().removeViewingTimeListener(this);
		} catch (OperationNotSupportedException e) {
			TestLog.info("OperationNotSupportedException "+e);
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException "+e);
			setResult(FAIL);
		}
		try {
			userList = UserManager.getInstance().getUserList();
			TestLog.info("after getUserList userList.size " + userList.size());
		} catch (PersistentStoreException e) {
			TestLog.info("PersistentStoreException "+e);
			setResult(FAIL);
		}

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

	public void notifyViewingTimeStatus(ViewingTimeStatusEvent event) {
		TestLog.info("<notifyViewingTimeStatus> Received notification type "+ event.getStatus());

		if (event.getStatus() == ViewingTimeStatusEvent.VIEWING_ALLOWED) {
			setResult(PASS);			
		} else {
			setResult(FAIL);
		}
	}
}
