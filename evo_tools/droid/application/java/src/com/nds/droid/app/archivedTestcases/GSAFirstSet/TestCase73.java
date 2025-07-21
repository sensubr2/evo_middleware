package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/* validate  setSubtitleLanguage  api of GlobalSearchFilter  by passing  valid value   */
public class TestCase73 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private String subLang;
	
	private String getSubtitleLangauge;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		subLang = ParameterExtractor.getStringParamValue(param, "subLang");

		try {
			gsFilter.setSubtitleLanguage(subLang);
			TestLog.debug("subLang id seted");
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while setting subLang"
							+ e.getMessage());
			status = false;
		}
		return status;

	}

	public void execute() {

		try {
			getSubtitleLangauge = gsFilter.getSubtitleLangauge();
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while getting subLang"
							+ e.getMessage());
		}
		if (subLang == getSubtitleLangauge) {
			setResult(PASS);
			TestLog.debug("TestCase Pass");
		} else {
			setResult(FAIL);
			TestLog.debug("TestCase Fail Excepted behaviour: subLang="
					+ subLang + " actuall behaviour is" + getSubtitleLangauge);

		}
	}

	public void unInit() {
		TestLog.debug("Un init");
		gsFilter = null;
	}
}
