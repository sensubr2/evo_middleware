package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/* validate setStartYearOfRelease  api of GlobalSearchFilter  by passing  valid value */
public class TestCase46 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private int setStartYearOfRelease;
	private int getStartYearOfRelease;
	
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setStartYearOfRelease = ParameterExtractor.getIntParamValue(param,
				"StartYearOfRelease");
		try {
			gsFilter.setStartYearOfRelease(setStartYearOfRelease);
			TestLog.debug("setStartYearOfRelease is setted");
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException in init()");
			status = false;
		}
		return status;
	}

	public void execute() {
		getStartYearOfRelease = gsFilter.getStartYearOfRelease();
		if (setStartYearOfRelease == getStartYearOfRelease) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog
					.debug("TestCase Fail accepted behaviour: StartYearOfRelease="
							+ setStartYearOfRelease
							+ " actuall behaviour is"
							+ getStartYearOfRelease);
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;
	}

}
