package com.nds.droid.app.testcases.MultiProfile;


import com.nds.core.util.OperationNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.User;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.ViewingTimeInformation;

//Testcase for checking OperationNotSupportedException - getViewingTimeInformation()
public class testGetViewingTimeInformationException extends TestCase {
	
	private User 				   userObj = null;
	private ViewingTimeInformation vtiObj  = null;	
	
	public boolean init(String sequenceId, TestCaseParam param){
		TestLog.info("Inside Init of testGetViewingTimeInformationException");
		try {
			userObj = UserManager.getInstance().getActiveUser();
		} catch (PersistentStoreException e) {
			TestLog.info("PersistentStoreException "+e);
			setResult(FAIL);
		}
		
		return true;		
	}
	
	public void execute(){
		TestLog.info("Inside execute of testGetViewingTimeInformationException");
		/*get the default value of viewing time information*/	
		try {
			vtiObj = userObj.getViewingTimeInformation();
			TestLog.info("Start Time "+vtiObj.getStartTime()+" Duration "+vtiObj.getDuration());
		}		
		catch (OperationNotSupportedException e){
			TestLog.info("OperationNotSupportedException "+e);
			setResult(PASS);
		}	
	}
	
	public void unInit(){
		TestLog.info("Inside unInit of akado testGetViewingTimeInformationException");
	}
}
