package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter; 

/* validate setEndYearOfRelease  api of GlobalSearchFilter  by passing  valid value */
public class TestCase24 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private int setEndYearOfRelease;
	private int getEndYearOfRelease;
	private boolean  status;

	public boolean init(String sequenceId, TestCaseParam param) {
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setEndYearOfRelease = ParameterExtractor.getIntParamValue(param,
				"setEndYearOfRelease");
		try {
			gsFilter.setEndYearOfRelease(setEndYearOfRelease);
			 status=true;
		} catch (IllegalArgumentException e) {
            status=false;
		}
		TestLog.debug("EndYearOfRelease is setted");
		return status;
	}

	public void execute() {
		getEndYearOfRelease = gsFilter.getEndYearOfRelease();
		if (setEndYearOfRelease == getEndYearOfRelease) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Fail Excepted behaviour: EndYearOfRelease="
					+ setEndYearOfRelease + " actuall behaviour is"
					+ getEndYearOfRelease);
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;
	}

}
