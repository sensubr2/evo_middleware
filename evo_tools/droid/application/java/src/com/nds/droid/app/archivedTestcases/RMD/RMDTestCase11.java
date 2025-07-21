package com.nds.droid.app.testcases.RMD;

import java.util.Hashtable;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.RequestInfo;

// Validating the RequestInfo interface with valid hashtable and invalid request type params.
public class RMDTestCase11 extends TestCase {

	private MetadataManager manager;
	private RequestInfo requestInfo;
	private Hashtable filterTable;
	int reqType = 10;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;

		try {
			TestLog.debug("Inside Init");
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			filterTable = new Hashtable();
		/*	filterTable.put(new Integer(MetadataFilterTypes.CONTENT_ID),
					new String("dvb://FF01.FF00.12.1234"));
			filterTable.put(
					new Integer(MetadataFilterTypes.CONTENT_INSTANCE_ID),
					new String("dvb://FF01.FF00.12.1234"));*/
			
			filterTable.put(new Integer(MetadataFilterTypes.LOCATOR),
					RMDSuite.eventLocator);
			filterTable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					RMDSuite.CATALOGUE_ID_DROID);
			
			filterTable.put(new Integer(MetadataFilterTypes.REGION_ID),
					RMDSuite.REGION_ID_DROID );
			
			filterTable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String("eng"));

			TestLog.debug("RMDTestCase11: requestType: " + reqType
					+ "filterTable: " + filterTable + "Size: "
					+ filterTable.size());
			status = true;
		} catch (IllegalArgumentException e1) {
			TestLog.debug("RMDTestCase11: Exception requestType: " + reqType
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
