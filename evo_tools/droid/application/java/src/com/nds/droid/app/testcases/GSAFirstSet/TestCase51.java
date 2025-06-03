package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate setThreshold  api of GlobalSearchFilter  by passing  invalid value  */
public class TestCase51 extends TestCase {
	private GlobalSearchFilter gsFilter = null;
	private int setThreshold;
	private boolean exceptionRaised;
	private boolean satus;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {

			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			setThreshold = ParameterExtractor.getIntParamValue(param,
					"Threshold");
			satus = true;
		} catch (Exception e) {
			TestLog.debug("Exception raised in init();");
			satus = false;
		}
		return satus;
	}

	public void execute() {

		try {
			gsFilter.setThreshold(setThreshold);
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
