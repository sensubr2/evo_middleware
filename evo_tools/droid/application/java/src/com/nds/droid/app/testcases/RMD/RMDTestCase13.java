package com.nds.droid.app.testcases.RMD;

import java.util.Hashtable;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.RequestInfo;

// Validating the RequestInfo interface with non-null hashtable but no data
public class RMDTestCase13 extends TestCase {

	private MetadataManager manager;
	private RequestInfo requestInfo;
	private Hashtable filterTable;
	int reqType = RequestInfo.CONTENT_DETAIL;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;

		try {
			TestLog.debug("Inside Init");
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			filterTable = new Hashtable();

			TestLog.debug("RMDTestCase13: requestType: " + reqType
					+ "filterTable: " + filterTable + "Size: "
					+ filterTable.size());
			status = true;
		} catch (IllegalArgumentException e1) {
			TestLog.debug("RMDTestCase13: Exception requestType: " + reqType
					+ "filterTable: " + filterTable);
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
			requestInfo.setRequestData(reqType, filterTable);
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
			setResult(PASS);
		}
	}

	public void unInit() {
		manager = null;
		requestInfo = null;
		TestLog.debug("Inside unInit");
	}
}
