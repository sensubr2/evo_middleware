package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter; 

/* validate  setEndTime  api of GlobalSearchFilter  by passing  valid value */
public class TestCase22 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private int setEndTime;
	private int getEndTime;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setEndTime = ParameterExtractor.getIntParamValue(param, "setEndTime");
		try {
			
			gsFilter.setEndTime(setEndTime);
			 status=true;
		} catch (IllegalArgumentException e) {
			 TestLog.debug("IllegalArgumentException raised: while setting endtime");
		 status=false;
		}
		
		return status;
	}

	public void execute() {
		   getEndTime=gsFilter.getEndTime();
		   if(setEndTime==getEndTime)
		   {
			TestLog.debug("Testcase pass");
			   setResult(PASS);   
		   }
		   else
		   {
			   TestLog.debug("TestCase Fail Excepted behaviour: EndTime="
						+ setEndTime + " actuall behaviour is"
						+ getEndTime);
				setResult(FAIL);
		   }
	}
	public void unInit() {
    gsFilter=null;
		
	}

}
