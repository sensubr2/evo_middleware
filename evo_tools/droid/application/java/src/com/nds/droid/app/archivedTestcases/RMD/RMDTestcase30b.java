package com.nds.droid.app.testcases.RMD;

import com.nds.core.util.PageConfig;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Pass invalid input in PageConfig.setSize(int) and should throw exception
 */

public class RMDTestcase30b extends TestCase {

	private TestCaseParam tcp;
	private PageConfig pageConfig;
	private int invalidPageSize;
	private int startIndex;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		try {
			TestLog.debug("Inside Init");
			tcp = param;
			pageConfig = new PageConfig();
			invalidPageSize = ParameterExtractor.getIntParamValue(tcp,
					"INVALID_PAGE_SIZE");
			startIndex = ParameterExtractor
					.getIntParamValue(tcp, "START_INDEX");
			status = true;
		} catch (Exception e) {
			TestLog.debug("Got Exception. Testcase Fail.");
			e.printStackTrace();
		}
		return status;
	}

	public void execute() {

		TestLog.debug("Inside Execute");
		try {
			TestLog.debug("Setting Invalid Page Size and valid Start Index");
			pageConfig.setSize(invalidPageSize);
			pageConfig.setStartIndex(startIndex);
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog.debug("Exception thrown. Testcase passed.");
			setResult(PASS);
		}
	}

	public void unInit() {
		TestLog.debug("Inside unInit");
		System.gc();
	}
}
