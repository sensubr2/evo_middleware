package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate setThumbNailMediaClassificationId  api of GlobalSearchFilter  by passing  valid value */
public class TestCase53 extends TestCase {
	private GlobalSearchFilter gsFilter = null;
	private int setThumbNailMediaClassificationId;

	private boolean exceptionRaised;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {

			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			setThumbNailMediaClassificationId = ParameterExtractor
					.getIntParamValue(param, "ThumbNailMediaClassificationId");
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception raised in init()");
			status = false;
		}

		return status;
	}

	public void execute() {
		try {
			gsFilter
					.setThumbNailMediaClassificationId(setThumbNailMediaClassificationId);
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
