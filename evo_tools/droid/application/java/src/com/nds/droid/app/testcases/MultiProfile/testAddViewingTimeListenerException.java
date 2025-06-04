package com.nds.droid.app.testcases.MultiProfile;

import com.nds.core.util.OperationNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.ViewingTimeListener;
import com.nds.epg.user.ViewingTimeStatusEvent;

//Testcase for checking OperationNotSupportedException exception -addViewingTimeListener()
public class testAddViewingTimeListenerException extends TestCase implements ViewingTimeListener{

	private UserManager userMgrObj = null;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Inside Init of testAddViewingTimeListenerException");
		try {
			userMgrObj = UserManager.getInstance();
		} catch (Exception e) {
			TestLog.info("Object not created "+e);
			setResult(FAIL);
		}
		return true;
	}
	public void execute() {
		TestLog.info("Inside execute of testAddViewingTimeListenerException");
		try {
			userMgrObj.addViewingTimeListener(this);
		}		
		catch (OperationNotSupportedException e){
			TestLog.info("OperationNotSupportedException "+e);
			setResult(PASS);
		}
		catch(NullPointerException e){
			TestLog.info("NullPointerException "+e);
			setResult(FAIL);
		}
	}
	public void unInit() {
		TestLog.info("Inside unInit of testAddViewingTimeListenerException");
	}
	
	public void notifyViewingTimeStatus(ViewingTimeStatusEvent event) {
	    TestLog.info("<notifyViewingTimeStatus> Received notification type " + event.getStatus());		
	}
}
