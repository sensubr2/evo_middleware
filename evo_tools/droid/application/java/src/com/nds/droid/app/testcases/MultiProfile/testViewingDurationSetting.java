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

//Testcase for setDuration by setting diff values with NullPointerException also
public class testViewingDurationSetting extends TestCase {
	
	private TestCaseParam 		   testCaseParam	= null;
	private User				   userObj 			= null;	
	private ViewingTimeInformation vtiObj 			= null;
	private int 				   viewingDuration	= 0;
		
	public boolean init(String sequenceId, TestCaseParam param){		
		TestLog.info("Inside Init of testViewingDurationSetting");
		this.testCaseParam = param;
		try {
			userObj = UserManager.getInstance().getActiveUser();
		} catch (PersistentStoreException e) {
			TestLog.info("PersistentStoreException "+e);
			setResult(FAIL);
		}
		/*get the default value of viewing start time */
		try {
			vtiObj = userObj.getViewingTimeInformation();
			TestLog.info("get default value of start time "+vtiObj.getDuration());
		}		
		catch (OperationNotSupportedException e){
			TestLog.info("OperationNotSupportedException "+e);
			setResult(FAIL);
		}	
		return true;		
	}
	
	public void execute(){
		
		TestLog.info("Inside execute of testViewingDurationSetting");
		viewingDuration = ParameterExtractor.getIntParamValue(testCaseParam, "INPUT_VIEWING_DURATION");
		
		//setting & committing duration
		try
		{			
			vtiObj.setDuration(viewingDuration);
			try {
				userObj.commit();
			} catch (InvalidParameterException e) {
				TestLog.info("OperationNotSupportedException "+e);
				setResult(FAIL);
			} catch (PersistentStoreException e) {
				TestLog.info("OperationNotSupportedException "+e);
				setResult(FAIL);
			}
			
			/* below lines for validating positive values */ 
			if(viewingDuration == vtiObj.getDuration())
			{
				TestLog.info("Viewing duration of set & get are equal "+viewingDuration);
				setResult(PASS);
								
			}else{
				setResult(FAIL);
			}
			
		}catch (IllegalArgumentException e){
			// Comes here when setting the value is a -ve or greater than max value
			TestLog.info("IllegalArgumentException "+viewingDuration);
			setResult(PASS);
		}
	}
	
	public void unInit(){		
		TestLog.info("Inside unInit of testViewingDurationSetting");		
	}
}
