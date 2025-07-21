package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate setMaxStarRating  api of GlobalSearchFilter  by passing  invalid value */
public class TestCase31 extends TestCase {
	private GlobalSearchFilter gsFilter = null;
	private int setMaxStarRating;
	private boolean exceptionRaised;
	private boolean status;
	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			setMaxStarRating = ParameterExtractor.getIntParamValue(param,
					"MaxStarRating");
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception Raised in init()");
			status = false;

		}
		return status;
	}

	public void execute() {
		try {
			gsFilter.setMaxStarRating(setMaxStarRating);
		} catch (IllegalArgumentException e) {
			TestLog.debug("Exception Raised");
			exceptionRaised = true;
		}
		if (exceptionRaised) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog
					.debug("Testcase Fail:IllegalArgumentException should raise");
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;
	}
}
