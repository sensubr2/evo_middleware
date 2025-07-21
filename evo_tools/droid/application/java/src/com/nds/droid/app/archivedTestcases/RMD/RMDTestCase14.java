package com.nds.droid.app.testcases.RMD;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

// Validating the MetadataManager.createMetadataRequest() with null parameters.
public class RMDTestCase14 extends TestCase {

	private MetadataManager manager;
	private RequestInfo requestInfo;
	private ParamBag pb;
	int reqType = RequestInfo.CONTENT_DETAIL;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;

		try {
			TestLog.debug("Inside Init");
			manager = MetadataManager.getInstance();
			requestInfo = null;
			pb = null;

			status = true;
		} catch (IllegalArgumentException e1) {
			TestLog.debug("Got IllegalArgumentException. Testcase Fail.");
			e1.printStackTrace();
		} catch (Exception e) {
			TestLog.debug("Got Exception. Testcase Fail.");
			e.printStackTrace();
		}
		return status;
	}

	public void execute() {

		TestLog.debug("Inside Execute");
		try {
			manager.createMetadataRequest(requestInfo, pb);
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
			setResult(PASS);
		} catch (MetadataException e) {
			TestLog.debug("MetadataException " + e.getMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		manager = null;
		requestInfo = null;
		pb = null;
		
		TestLog.debug("Inside unInit");
	}
}
