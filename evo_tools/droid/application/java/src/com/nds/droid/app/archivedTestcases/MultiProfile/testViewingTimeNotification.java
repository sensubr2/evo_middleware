package com.nds.droid.app.testcases.MultiProfile;

import java.util.NoSuchElementException;

import com.nds.core.util.OperationNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.SITableIdentifiers;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.ViewingTimeInformation;
import com.nds.epg.user.ViewingTimeListener;
import com.nds.epg.user.ViewingTimeStatusEvent;

//Testcase for viewing time notification and current state is blocked.
/**
 *For example : if current time is 1230 then start time is 1235 and duration is 3 min
 * 
 **/
public class testViewingTimeNotification extends TestCase implements ViewingTimeListener {

	private UserList 	  userList 				= null;
	private String 		  viewingStartTime		= null;
	int 				  viewingDuration		= 0;
	boolean 			  notificationRecieved  = false;
	private int 	      notificationIndex 	= 0;
	private static int    MAX_DURATION 			= 1440;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Inside Init of testViewingTimeNotification");
		
		return true;
	}

	public void execute() {
		TestLog.info("Inside execute of testViewingTimeNotification");
	
  		int localCurrentTime = EPGTime.getLocalCurrentTime();
  		TestLog.info("TDT acquired "
				+ SIManager.getInstance().getSITableLoadStatus(
						SITableIdentifiers.TDT_TABLE_ID));

  		TestLog.info("TOT acquired "
				+ SIManager.getInstance().getSITableLoadStatus(
						SITableIdentifiers.TOT_TABLE_ID));

  		TestLog.info("current time "
				+ EPGTime.getHour(localCurrentTime) + ":"
				+ EPGTime.getMinute(localCurrentTime));
  		
  		//local current time add with 5 minutes to set it as a start time
		localCurrentTime = localCurrentTime + (5 * 60);		 
		int hour   		 = EPGTime.getHour(localCurrentTime);
		int minute 		 = EPGTime.getMinute(localCurrentTime);
		
		if(hour<10 && minute<10){
			viewingStartTime = new String("0" + hour + "0" + minute);
		}
		else if(hour<10 && minute>=10){
			viewingStartTime = new String("0" + hour + "" + minute);
		}
		else if(minute<10 && hour>=10){
			viewingStartTime = new String("" + hour + "0" + minute);
		}
		else{
			viewingStartTime = new String("" + hour + "" + minute);
		}
		//viewing time duration set for 3 minutes 
		viewingDuration = 3; 								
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
			info.setStartTime(viewingStartTime);
			info.setDuration(viewingDuration);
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

			int viewingTimeStatus = UserManager.getInstance().getViewingTimeStatus();
			TestLog.info("viewingTimeStatus " + viewingTimeStatus);
			
			if ((freshUser.getViewingTimeInformation().getDuration() < MAX_DURATION)
					&& viewingTimeStatus == ViewingTimeStatusEvent.VIEWING_BLOCKED) {
				TestLog.info("Viewing time notification - VIEWING_BLOCKED");				
				UserManager.getInstance().addViewingTimeListener(this);
				
				// wait for 6 minutes after register viewing time listener to get allowed status
				stall(1000 * 60 * 6); 									
				 
			} else {
				setResult(FAIL);
			}
		}
	}

	public void unInit() {
		TestLog.info("Inside unInit of testViewingTimeNotification");

		if (!notificationRecieved) {
			TestLog.info("No ViewingTimeStatus notification Received");
			setResult(FAIL);
		}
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
				UserManager.getInstance().setActiveUser(
						(User) userList.elementAt(0));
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

		if (event.getStatus() == ViewingTimeStatusEvent.VIEWING_ALLOWED
			&& (notificationIndex == 0)) {
			notificationIndex++;
			
			// waiting for completing viewing duration to get blocked status
			stall(((1000 * 60 * viewingDuration) + 2000));
		} else if (event.getStatus() == ViewingTimeStatusEvent.VIEWING_BLOCKED
				   && (notificationIndex == 1)) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		notificationRecieved = true;
	}
}
