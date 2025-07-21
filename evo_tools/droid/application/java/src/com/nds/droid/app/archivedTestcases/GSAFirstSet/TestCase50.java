 package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate setThreshold  api of GlobalSearchFilter  by passing  valid value  */
public class TestCase50 extends TestCase {

	private GlobalSearchFilter gsFilter;
	private int setThreshold;
	private int getThreshold;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setThreshold = ParameterExtractor.getIntParamValue(param, "Threshold");
		try {
			gsFilter.setThreshold(setThreshold);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException in init()");
			status = false;
		}
		return status;
	}

	public void execute() {
		getThreshold = gsFilter.getThreshold();
		if (setThreshold == getThreshold) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Fail: accepted behaviour  Threshold :"
					+ setThreshold + "but actuall is " + getThreshold);
			setResult(FAIL);

		}
	}

	public void unInit() {
		gsFilter = null;

	}

}
