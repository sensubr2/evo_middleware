package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter; 

/* validate  setEndTime  api of GlobalSearchFilter  by passing  invalid value */
public class TestCase23 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private int setEndTime;
	private boolean exceptionRaised;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			setEndTime = ParameterExtractor.getIntParamValue(param, "setEndTime");
			status=true;
		} catch (Exception e) {
			status=false;
		}
		return status;
	}

	public void execute() {
	    try{
		     gsFilter.setEndTime(setEndTime);
	    }
	    catch (IllegalArgumentException e) {
			TestLog.debug("exception Raised");
			exceptionRaised=true;
		}
		
		   if(exceptionRaised)
		   {
			TestLog.debug("Testcase pass");
			   setResult(PASS);   
		   }
		   else
		   {
			   TestLog.debug("TestCase Fail : IllegalArgumentException should raise");
						setResult(FAIL);
		   }
	}
	public void unInit() {
    gsFilter=null;
		
	}

}
