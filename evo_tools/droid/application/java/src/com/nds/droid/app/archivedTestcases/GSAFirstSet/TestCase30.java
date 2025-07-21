package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate setMaxStarRating  api of GlobalSearchFilter  by passing  valid value */
public class TestCase30 extends TestCase {
	private GlobalSearchFilter gsFilter = null;
	private int setMaxStarRating;
	private int getMaxStarRating;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setMaxStarRating = ParameterExtractor.getIntParamValue(param,
				"MaxStarRating");
		try {
			gsFilter.setMaxStarRating(setMaxStarRating);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException raised :in inti()");
			status = false;
		}
		return status;
	}

	public void execute() {
		getMaxStarRating = gsFilter.getMaxStarRating();
		if (setMaxStarRating == getMaxStarRating) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Fail accepted behaviour: MaxStarRating="
					+ setMaxStarRating + " actuall behaviour is"
					+ getMaxStarRating);
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;
	}
}
