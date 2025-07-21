package com.nds.droid.app.testcases.RMD;

import com.nds.core.util.PageConfig;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Validate setter and getter in PageConfig.setSize(int) for ALL_RECORD
 * 
 */

public class RMDTestcase30e extends TestCase {

	private TestCaseParam tcp;
	private PageConfig pageConfig;
	private int pageSize;
	private int pgSize;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		try {
			TestLog.debug("Inside Init");
			tcp = param;
			pageConfig = new PageConfig();
			pageConfig.setSize(PageConfig.ALL_RECORD);
			pageConfig.setStartIndex(0);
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
			pgSize = pageConfig.getSize();
			if (pgSize == pageSize) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
		} catch (Exception e) {
			TestLog.debug("Exception " + e.getMessage());
			setResult(FAIL);
		} 
	}

	public void unInit() {

		TestLog.debug("Inside unInit");
		System.gc();
	}
}
