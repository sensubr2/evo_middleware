package com.nds.droid.app.testcases.MultiProfile;


import com.nds.core.util.OperationNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.User;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.ViewingTimeInformation;

//Testcase for checking OperationNotSupportedException - setViewingTimeInformation()
public class testSetViewingTimeInformationException extends TestCase {
	
	private User userObj = null;	
	
	public boolean init(String sequenceId, TestCaseParam param){
		TestLog.info("Inside Init of testSetViewingTimeInformationException");
		try {
			userObj = UserManager.getInstance().getActiveUser();
		} catch (PersistentStoreException e) {
			TestLog.info("PersistentStoreException "+e);
			setResult(FAIL);
		}
		
		return true;		
	}
	
	public void execute(){
		TestLog.info("Inside execute of testSetViewingTimeInformationException");
		try {
			ViewingTimeInformation sampleVTI = userObj.getViewingTimeInformation();
			sampleVTI.setStartTime("2010");
			sampleVTI.setDuration(5);
			userObj.setViewingTimeInformation(sampleVTI);
		}		
		catch (OperationNotSupportedException e){
			TestLog.info("OperationNotSupportedException "+e);
			setResult(PASS);
		}	
	}
	
	public void unInit(){
		TestLog.info("Inside unInit of testSetViewingTimeInformationException");
	}
}
