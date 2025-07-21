package com.nds.droid.app.testcases.MultiProfile;


import com.nds.core.util.OperationNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.User;
import com.nds.epg.user.UserManager;

//Testcase for checking OperationNotSupportedException exception - setParentalRating()
public class testSetParentalRatingException extends TestCase {
	private User userObj = null;
	
	public boolean init(String sequenceId, TestCaseParam param){
		TestLog.info("Inside Init of testSetParentalRatingException");		
		try {
			userObj = UserManager.getInstance().getActiveUser();
		} catch (PersistentStoreException e) {
			TestLog.info("PersistentStoreException "+e);
			setResult(FAIL);
		}
		
		return true;		
	}
	
	public void execute(){
		TestLog.info("Inside execute of testSetParentalRatingException");
		try {
			userObj.setParentalRating(10);
		}		
		catch (OperationNotSupportedException e) 
		{
			TestLog.info("OperationNotSupportedException "+e);
			setResult(PASS);
		}		
	}
	
	public void unInit(){
		TestLog.info("Inside unInit of testSetParentalRatingException");
	}
}
