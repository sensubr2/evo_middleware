package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.SourceType;

/* validate setSource    api of AutoCompleteSearchFilter  by passing  valid value*/
public class TestCase8 extends TestCase {

	private AutoCompleteSearchFilter acsFilter = null;
	private int sourceType;
	private boolean result;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
		sourceType = SourceType.RECORDED;
		try {
			acsFilter.setSource(sourceType);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException in init()");
			status = false;
		}

		return status;
	}

	public void execute() {
		int getsourceType = acsFilter.getSource();
		if (sourceType == getsourceType) {
			result = true;
		} else {
			result = false;
		}

		if (result) {
			TestLog.debug("Testcase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Fail: accepted behaviour  sourceType :"
					+ sourceType + "but actuall is " + getsourceType);
			setResult(FAIL);
		}
	}

	public void unInit() {
		acsFilter = null;

	}

}
