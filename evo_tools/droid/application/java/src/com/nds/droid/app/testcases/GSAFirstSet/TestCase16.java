package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate   setClassificationId  api of GlobalSearchFilter  by passing  valid value  */
public class TestCase16 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private int setClassificationId;
	private int getClassificationId;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setClassificationId = ParameterExtractor.getIntParamValue(param,
				"setClassificationId");

		try {
			gsFilter.setClassificationId(setClassificationId);
			TestLog.debug("classifificationid seted");
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while setting ClassificationId"
							+ e.getMessage());
			status = false;
		}
		return status;
	}

	public void execute() {

		try {
			getClassificationId = gsFilter.getClassificationId();
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while getting ClassificationId"
							+ e.getMessage());

		}
		if (setClassificationId == getClassificationId) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Fail Excepted behaviour: ClassificationId="
					+ setClassificationId + " actuall behaviour is"
					+ getClassificationId);
			setResult(FAIL);

		}
	}

	public void unInit() {
		gsFilter = null;
	}
}
