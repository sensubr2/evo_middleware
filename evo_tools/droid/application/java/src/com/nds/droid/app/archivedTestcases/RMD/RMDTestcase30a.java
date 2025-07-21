package com.nds.droid.app.testcases.RMD;

import com.nds.core.util.PageConfig;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Validate setter and getter in PageConfig.setStartIndex(int)
 * 
 */
public class RMDTestcase30a extends TestCase {

	private TestCaseParam tcp;
	private PageConfig pageConfig;
	private int pageSize;
	private int startIndex;
	private int pgStartIndex;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		try {
			TestLog.debug("Inside Init");
			tcp = param;
			pageConfig = new PageConfig();
			pageSize = ParameterExtractor.getIntParamValue(tcp, "PAGE_SIZE");
			startIndex = ParameterExtractor
					.getIntParamValue(tcp, "START_INDEX");
			pageConfig.setSize(pageSize);
			pageConfig.setStartIndex(startIndex);
			status = true;
		} catch (IllegalArgumentException e1) {
			TestLog.debug("Got IllegalArgumentException. Testcase Fail.");
			e1.printStackTrace();
		} catch (Exception e) {
			TestLog.debug("Got Exception. Testcase Fail.");
			e.printStackTrace();
		}
		return status;
	}

	public void execute() {

		TestLog.debug("Inside Execute");
		try {
			pgStartIndex = pageConfig.getStartIndex();
			if (startIndex == pgStartIndex) {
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
