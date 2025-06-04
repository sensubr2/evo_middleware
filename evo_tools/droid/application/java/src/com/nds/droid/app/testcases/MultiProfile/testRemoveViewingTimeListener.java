package com.nds.droid.app.testcases.MultiProfile;

import com.nds.core.util.OperationNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.user.UserManager;

//Testcase for checking NullPointerException - removeViewingTimeListener
public class testRemoveViewingTimeListener extends TestCase{
	
	private UserManager userMgrObj = null;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Inside Init of testRemoveViewingTimeListener");
		try {
			userMgrObj = UserManager.getInstance();
		} catch (Exception e) {
			TestLog.info("Object not created "+e);
			setResult(FAIL);
		}
		
		return true;
	}
	public void execute(){
		TestLog.info("Inside execute of testRemoveViewingTimeListener");
		//removeViewingTimeListener with null object
		try {
			userMgrObj.removeViewingTimeListener(null);
		}
		catch (OperationNotSupportedException e){
			TestLog.info("OperationNotSupportedException "+e);
			setResult(FAIL);
		}
		catch(NullPointerException e){
			TestLog.info("NullPointerException "+e);
			setResult(PASS);
		}	
	}
	
	public void unInit() {
		TestLog.info("Inside unInit of testRemoveViewingTimeListener");
	}
}


