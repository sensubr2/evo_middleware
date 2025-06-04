package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate setThumbNailMediaClassificationId  api of GlobalSearchFilter  by passing  valid value */
public class TestCase52 extends TestCase {
	private GlobalSearchFilter gsFilter = null;
	private int setThumbNailMediaClassificationId;
	private int getThumbNailMediaClassificationId;
	
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setThumbNailMediaClassificationId = ParameterExtractor
				.getIntParamValue(param, "ThumbNailMediaClassificationId");
		try {
			gsFilter
					.setThumbNailMediaClassificationId(setThumbNailMediaClassificationId);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException in init()");
			status = false;
		}
		return status;
	}

	public void execute() {
		getThumbNailMediaClassificationId = gsFilter
				.getThumbNailMediaClassificationId();

		if (setThumbNailMediaClassificationId == getThumbNailMediaClassificationId) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog
					.debug("TestCase Fail: accepted behaviour  ThumbNailMediaClassificationId :"
							+ setThumbNailMediaClassificationId
							+ "but actuall is "
							+ getThumbNailMediaClassificationId);
			setResult(FAIL);

		}
	}

	public void unInit() {
		gsFilter = null;

	}

}
