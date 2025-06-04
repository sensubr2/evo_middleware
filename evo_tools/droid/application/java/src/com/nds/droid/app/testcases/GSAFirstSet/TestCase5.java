package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;

/* validate setSearchLanguage   api  of AutoCompleteSearchFilter  by passing valid language */
public class TestCase5 extends TestCase {

	private AutoCompleteSearchFilter acsFilter = null;
	private String setValidSearchLanguage;
	private String getSearchLanguage;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {

		
		acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
		setValidSearchLanguage = ParameterExtractor.getStringParamValue(param,
				"SearchLanguage");

		try {
			acsFilter.setSearchLanguage(setValidSearchLanguage);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException in init()");
			status = false;
		}

		return status;
	}

	public void execute() {
		getSearchLanguage = acsFilter.getSearchLanguage();

		if (setValidSearchLanguage == getSearchLanguage) {
			TestLog.debug("Testcase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Fail: accepted behaviour  MaxSize :"
					+ setValidSearchLanguage + "but actuall is "
					+ getSearchLanguage);
			setResult(FAIL);
		}
	}

	public void unInit() {
		acsFilter = null;
		setValidSearchLanguage = null;
		getSearchLanguage = null;
	}
}
