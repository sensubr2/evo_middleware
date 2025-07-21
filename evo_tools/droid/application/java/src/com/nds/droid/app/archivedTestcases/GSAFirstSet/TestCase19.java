package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate   setContentType  api of GlobalSearchFilter  by passing  invalid value */
public class TestCase19 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private int setContentType;
	boolean exceptionRaised;
	private TestCaseParam tcp;

	public boolean init(String sequenceId, TestCaseParam param) {
		tcp = param;
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setContentType = ParameterExtractor
				.getIntParamValue(tcp, "ContentType");
		return true;
	}

	public void execute() {
		try {
			gsFilter.setContentType(setContentType);
		} catch (IllegalArgumentException e) {
			TestLog.debug("Exception Raised");
			exceptionRaised = true;
		}

		if (exceptionRaised) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog
					.debug("TestCase Fail :IllegalArgumentException exception should raise ");
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;
	}

}
