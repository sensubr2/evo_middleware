package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/* validate  setStartTime  api of GlobalSearchFilter  by passing  valid value */
public class TestCase44 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private int setStartTime;
	private int getStartTime;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setStartTime = ParameterExtractor.getIntParamValue(param, "StartTime");
		try {
			gsFilter.setStartTime(setStartTime);
			status=true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException in init()");
			status=false;
		}
		return status;
	}

	public void execute() {
		getStartTime=gsFilter.getStartTime();
		   if(setStartTime==getStartTime)
		   {
			TestLog.debug("Testcase pass");
			   setResult(PASS);   
		   }
		   else
		   {
			   TestLog.debug("TestCase Fail Excepted behaviour: StartTime="
						+ setStartTime + " actuall behaviour is"
						+ getStartTime);
				setResult(FAIL);
		   }
	}
	public void unInit() {
    gsFilter=null;
		
	}

}
