package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate setTimeLimit  api of GlobalSearchFilter  by passing  invalid value*/
public class TestCase55 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private int setTimeLimit;

	private boolean exceptionRaised;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {

			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			setTimeLimit = ParameterExtractor.getIntParamValue(param,
					"TimeLimit");
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception raised in init()");
			status = false;
		}
		return status;
	}

	public void execute() {
		try {
			gsFilter.setTimeLimit(setTimeLimit);
		} catch (IllegalArgumentException e) {
			TestLog.debug("Exception raised");
			exceptionRaised = true;
		}
		if (exceptionRaised) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog
					.debug("TestCase Fail: IllegalArgumentException should raise ");
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;
	}

}
