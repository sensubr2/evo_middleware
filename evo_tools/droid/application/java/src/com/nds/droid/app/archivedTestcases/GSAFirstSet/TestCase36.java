package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate setPosterMediaClassificationId  api of GlobalSearchFilter  by passing  valid value */
public class TestCase36 extends TestCase {
	private GlobalSearchFilter gsFilter = null;
	private int setPosterMediaClassificationId;
	private int getPosterMediaClassificationId;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setPosterMediaClassificationId = ParameterExtractor.getIntParamValue(
				param, "PosterMediaClassificationId");
		try {
			gsFilter
					.setPosterMediaClassificationId(setPosterMediaClassificationId);
			TestLog.debug("setPosterMediaClassificationId  is setted");
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException in init()");
			status = false;
		}
		return status;
	}

	public void execute() {
		getPosterMediaClassificationId = gsFilter
				.getPosterMediaClassificationId();

		if (setPosterMediaClassificationId == getPosterMediaClassificationId) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog
					.debug("TestCase Fail accepted behaviour: PosterMediaClassificationId="
							+ setPosterMediaClassificationId
							+ " actuall behaviour is="
							+ getPosterMediaClassificationId);
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;
	}

}
