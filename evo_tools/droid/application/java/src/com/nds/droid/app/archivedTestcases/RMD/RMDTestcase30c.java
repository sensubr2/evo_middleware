package com.nds.droid.app.testcases.RMD;

import com.nds.core.util.PageConfig;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Pass invalid input in PageConfig.setStartIndex(int) and should throw
 * exception
 */

public class RMDTestcase30c extends TestCase {

	private TestCaseParam tcp;
	private PageConfig pageConfig;
	private int pageSize;
	private int invalidStartIndex;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		try {
			TestLog.debug("Inside Init");
			tcp = param;
			pageConfig = new PageConfig();
			pageSize = ParameterExtractor.getIntParamValue(tcp, "PAGE_SIZE");
			invalidStartIndex = ParameterExtractor.getIntParamValue(tcp,
					"INVALID_START_INDEX");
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
			TestLog.debug("Setting valid Page Size and invalid Start Index");
			pageConfig.setSize(pageSize);
			pageConfig.setStartIndex(invalidStartIndex);
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog.debug("Exception thrown. Testcase passed.");
			setResult(PASS);
		} catch (Exception e) {
			TestLog.debug("Unknow Exception thrown: "+e.getMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog.debug("Inside unInit");
		System.gc();
	}
}
