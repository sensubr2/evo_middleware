package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/* validate  setAudioLanguage  api of GlobalSearchFilter  by passing  valid value   */
public class TestCase71 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private String audioLang;
	
	private String getAudioLanguage;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		audioLang = ParameterExtractor.getStringParamValue(param, "audioLang");

		try {
			gsFilter.setAudioLanguage(audioLang);
			TestLog.debug("audioLang id seted");
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while setting audioLang"
							+ e.getMessage());
			status = false;
		}
		return status;

	}

	public void execute() {

		try {
			getAudioLanguage = gsFilter.getAudioLanguage();
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while getting audioLang"
							+ e.getMessage());
		}
		if (audioLang == getAudioLanguage) {
			setResult(PASS);
			TestLog.debug("TestCase Pass");
		} else {
			setResult(FAIL);
			TestLog.debug("TestCase Fail Excepted behaviour: audioLang="
					+ audioLang + " actuall behaviour is" + getAudioLanguage);

		}
	}

	public void unInit() {
		TestLog.debug("Un init");
		gsFilter = null;
	}
}
