package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/* validate  setStartTime  api of GlobalSearchFilter  by passing  invalid value */
public class TestCase45 extends TestCase {

	private GlobalSearchFilter gsFilter;
	private int setStartTime;
	
	private boolean exceptionRaised;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			setStartTime = ParameterExtractor
					.getIntParamValue(param, "StartTime");
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception  Raised in init()");
			status = false;
		}
		return status;
	}

	public void execute() {
		try {
			gsFilter.setStartTime(setStartTime);
		} catch (IllegalArgumentException e) {
			TestLog.debug("exception Raised");
			exceptionRaised = true;
		}

		if (exceptionRaised) {
			TestLog.debug("Testcase pass");
			setResult(PASS);
		} else {
			TestLog
					.debug("TestCase Fail : IllegalArgumentException should raise");
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;

	}

}
