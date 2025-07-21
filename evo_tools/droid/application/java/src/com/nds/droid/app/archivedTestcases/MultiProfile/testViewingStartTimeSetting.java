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
import com.nds.epg.user.ViewingTimeInformation;

//Testcase for setStartTime by setting diff values with NullPointerException also
public class testViewingStartTimeSetting extends TestCase {
	
	private TestCaseParam 		   testCaseParam = null;
	private String 				   startTime 	 = null;	
	private User 				   userObj 		 = null;
	private ViewingTimeInformation vtiObj 		 = null; 
	
	public boolean init(String sequenceId, TestCaseParam param){		
		TestLog.info("Inside Init of testViewingStartTimeSetting");
		this.testCaseParam = param;
		this.startTime = new String();
		
		try {
			userObj = UserManager.getInstance().getActiveUser();
		} catch (PersistentStoreException e) {
			TestLog.info("PersistentStoreException "+e);
			setResult(FAIL);
		}
		/*get the default value of viewing start time */
		try {
			vtiObj = userObj.getViewingTimeInformation();
			TestLog.info("get default value of start time "+vtiObj.getStartTime());
		}		
		catch (OperationNotSupportedException e){
			TestLog.info("OperationNotSupportedException "+e);
			setResult(FAIL);
		}	
		return true;		
	}
	
	public void execute(){
		TestLog.info("Inside execute of testViewingStartTimeSetting");
		startTime = ParameterExtractor.getStringParamValue(testCaseParam, "INPUT_VIEWING_START_TIME");
		
		//setting & committing start time
		try
		{			
			vtiObj.setStartTime(startTime);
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
			if(startTime.equals(vtiObj.getStartTime()))
			{
				TestLog.info("Viewing start time of set & get are equal "+startTime);
				setResult(PASS);
								
			}else{
				setResult(FAIL);
			}
		}catch (NullPointerException e){
			// Comes here when setting the value as null string
			TestLog.info("NullPointerException "+startTime);
			setResult(PASS);
		}
	}
	
	public void unInit(){
		TestLog.info("Inside unInit of akado testViewingStartTimeSetting");
	}
}
