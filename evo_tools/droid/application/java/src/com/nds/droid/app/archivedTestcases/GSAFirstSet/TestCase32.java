package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/* validate setMinParentalRating  api of GlobalSearchFilter  by passing  valid value */
public class TestCase32 extends TestCase {
	private GlobalSearchFilter gsFilter = null;
	private int setMinParentalRating;
	private int getMinParentalRating;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setMinParentalRating = ParameterExtractor.getIntParamValue(param,
				"MinParentalRating");
		try {
			gsFilter.setMinParentalRating(setMinParentalRating);
			TestLog.debug("MinParentalRating  is setted");
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException in init()");
			status = false;
		}
		return status;

	}

	public void execute() {

		getMinParentalRating = gsFilter.getMinParentalRating();

		if (setMinParentalRating == getMinParentalRating) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog
					.debug("TestCase Fail accepted behaviour: MinParentalRating="
							+ setMinParentalRating
							+ " actuall behaviour is"
							+ getMinParentalRating);
			setResult(FAIL);
		}

	}

	public void unInit() {
		gsFilter = null;
	}

}
