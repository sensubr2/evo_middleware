package com.nds.droid.app.testcases.MultiProfile;


import com.nds.core.util.OperationNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.User;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.ViewingTimeInformation;

//Testcase for setViewingTimeInformation by setting diff values with NullPointerException also
public class testViewingTimeInformationSetting extends TestCase {	
	private User 				   userObj = null;	
	private ViewingTimeInformation vtiObj  = null;
	
	public boolean init(String sequenceId, TestCaseParam param){		
		TestLog.info("Inside Init of testViewingTimeInformationSetting");
		try {
			userObj = UserManager.getInstance().getActiveUser();
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException "+e);
			setResult(FAIL);
		}
		/*get the default value of viewing time information*/	
		try {
			vtiObj = userObj.getViewingTimeInformation();
			TestLog.info("get default value of start time "+vtiObj.getStartTime());
			TestLog.info("get default value of duration "+vtiObj.getDuration());
		}		
		catch (OperationNotSupportedException e){
			TestLog.debug("OperationNotSupportedException "+e);
			setResult(FAIL);
		}	
		return true;		
	}
	
	public void execute(){
		TestLog.info("Inside execute of testViewingTimeInformationSetting");
		/*set and commit viewing time information */
		try {
			vtiObj.setStartTime("1505");
			vtiObj.setDuration(60);
			userObj.setViewingTimeInformation(vtiObj);
			try {
				userObj.commit();
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException "+e);
				setResult(FAIL);
			} catch (PersistentStoreException e) {
				TestLog.debug("PersistentStoreException "+e);
				setResult(FAIL);
			}
			if(userObj.getViewingTimeInformation().equals(vtiObj))
			{	
				TestLog.info("Viewing start time of set & get are equal "+vtiObj.getStartTime());
				TestLog.info("Viewing duration of set & get are equal "+vtiObj.getDuration());
			}	
		}		
		catch (OperationNotSupportedException e){
			TestLog.info("OperationNotSupportedException "+e);
			setResult(FAIL);
		}				
	}
	
	public void unInit(){
		TestLog.info("Inside unInit of testViewingTimeInformationSetting");					
		try {
			userObj.setViewingTimeInformation(null);
		}
		catch (NullPointerException e) {
			// Comes here when setting null object			
			TestLog.info("NullPointerException "+e);
			setResult(PASS);			
		}
		catch(OperationNotSupportedException e){
			TestLog.info("OperationNotSupportedException "+e);
			setResult(FAIL);			
		}
	}
}
