package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate setSearchLanguage  api of GlobalSearchFilter  by passing  valid value */
public class TestCase40 extends TestCase {
	private GlobalSearchFilter gsFilter = null;
	private String setSearchLanguage;
	private String getSearchLanguage;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setSearchLanguage = ParameterExtractor.getStringParamValue(param,
				"SearchLanguage");
		try {
			gsFilter.setSearchLanguage(setSearchLanguage);
			TestLog.debug("setSearchLanguage  is setted");
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException in inti()");
			status = false;
		}
		return status;
	}

	public void execute() {
		getSearchLanguage = gsFilter.getSearchLanguage();
		if (setSearchLanguage.equals(getSearchLanguage)) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Fail accepted behaviour: SearchLanguage="
					+ setSearchLanguage + " actuall behaviour is="
					+ getSearchLanguage);
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;
	}

}
